"""Frame-by-frame Mario diff: smg-native's SMG_ORACLE_MARIO log (the original logic) against the port's MLOG lines
(tools/logicref.sh). Both: "m <g> <pos> <vel> <grav> <status> <nerve> <bck> <xanime> <frame> <ground> <jumping> <wall>
<walling> ... <seed>" (the seed last), g counted from each side's "Mario free".

  python tools/logicdiff.py native.log ps2.log [--offset k] [--auto] [--from g] [--to g]
    --offset k   the port's frame g + k is compared with native's g (k > 0: the port is k frames late)
    --auto       pick the offset in -90..90 that makes the first 200 compared frames' positions closest
    --align EV   the offset from an event: the first frame each side matches EV, compared from there. EV is
                 status=Hang (a name or number), rush / held (any host / object: the names differ by side),
                 rush=Name / held=Name, anim=Clip (the BCK or the Xanime name), jk=1, pm=2
  python tools/logicdiff.py --selftest

Prints the first frame and field where they part, then per field its first divergence and the share of frames that
differ, the position drift over time, the animation pairs that differ most, and the random calls a frame (MR::getRandom
steps between two seeds) on both sides.
"""
import math
import sys
from collections import Counter

LIM = {"pos": 1.0, "vel": 0.5, "grav": 1.0, "frame": 1.5}  # units, units / frame, degrees, frames
STATUS = dict(enumerate(  # MarioStatus (MarioState.hpp)
    "None Wall Damage Faint Blown Hang Swim Slider FireDamage FireDance FireRun Paralyze AbyssDamage Freeze Stun Crush "
    "Step Magic FpView Warp/Recovery Flip SideStep Stick Rabbit Foo Flow Sukekiyo Bury Wait Climb Bump Skate FrontStep "
    "Teresa Talk DarkDamage".split()))
# the "key value" fields of the line's tail both sides print (an older log without one: not compared). Rush host and
# held object by presence only: the original names them by mName, the port by class.
KEYS = {"pm": "mode", "jk": "jkind", "rh": "rush", "ho": "held"}


def parse(path, enc):
    return parse_lines(open(path, encoding=enc, errors="replace"))


def parse_lines(lines):
    out = {}
    for line in lines:
        t = line.split()
        if len(t) < 20 or t[0] != "m":
            continue
        try:
            f = [float(x) for x in t[2:11]]
            out[int(t[1])] = {"pos": f[0:3], "vel": f[3:6], "grav": f[6:9], "status": int(t[11]), "nerve": t[12],
                              "anim": t[13], "xanime": t[14], "frame": float(t[15]), "ground": int(t[16]),
                              "jumping": int(t[17]), "wall": int(t[18]), "walling": int(t[19]), "seed": int(t[-1], 16),
                              "extra": " ".join(t[20:-1])}
            out[int(t[1])].update({v: t[i + 1] for i, k in enumerate(t[20:-2], 20) for kk, v in KEYS.items() if k == kk})
        except ValueError:
            continue
    return out


def dist(a, b):
    return math.sqrt(sum((x - y) ** 2 for x, y in zip(a, b)))


def angle(a, b):
    la, lb = math.sqrt(sum(x * x for x in a)), math.sqrt(sum(x * x for x in b))
    if la < 1e-6 or lb < 1e-6:
        return 0.0 if la < 1e-6 and lb < 1e-6 else 180.0
    c = sum(x * y for x, y in zip(a, b)) / (la * lb)
    return math.degrees(math.acos(max(-1.0, min(1.0, c))))


def fields(n, p):
    """field -> (differs, how much / what)"""
    d = {"pos": dist(n["pos"], p["pos"]), "vel": dist(n["vel"], p["vel"]), "grav": angle(n["grav"], p["grav"]),
         "frame": abs(n["frame"] - p["frame"])}
    r = {k: (v > LIM[k], f"{v:.2f}") for k, v in d.items()}
    for k in ("ground", "jumping", "wall", "walling"):
        r[k] = (n[k] != p[k], f"{n[k]} vs {p[k]}")
    for k in KEYS.values():
        if k in n and k in p:
            a, b = (n[k] != "-", p[k] != "-") if k in ("rush", "held") else (n[k], p[k])
            r[k] = (a != b, f"{n[k]} vs {p[k]}")
    r["status"] = (n["status"] != p["status"], f"{STATUS.get(n['status'], n['status'])} vs {STATUS.get(p['status'], p['status'])}")
    # the same animation: the Xanime name (a blend group: its name, 基本) or the BCK (a group's BCK says nothing)
    same = n["xanime"] == p["xanime"] or (n["anim"].lower() == p["anim"].lower() and p["xanime"] == p["anim"])
    r["anim"] = (not same, f"{n['xanime']}/{n['anim']} vs {p['xanime']}/{p['anim']}")
    return r


def lcg_steps(a, b, cap=4096):
    for k in range(cap + 1):
        if a == b:
            return k
        a = (0x19660D * a + 0x3C6EF35F) & 0xFFFFFFFF
    return None


def rand_calls(log):
    gs = sorted(log)
    steps = [lcg_steps(log[a]["seed"], log[b]["seed"]) for a, b in zip(gs, gs[1:]) if b == a + 1]
    ok = [s for s in steps if s is not None]
    return (sum(ok) / len(ok) if ok else 0.0), len(steps) - len(ok)


def best_offset(nat, ps2):
    best = None
    for k in range(-90, 91):
        gs = [g for g in sorted(nat) if g + k in ps2][:200]
        if len(gs) < 50:
            continue
        m = sum(dist(nat[g]["pos"], ps2[g + k]["pos"]) for g in gs) / len(gs)
        if best is None or m < best[1]:
            best = (k, m)
    return best[0] if best else 0


def matches(r, ev):
    k, _, v = ev.partition("=")
    k = {"jk": "jkind", "pm": "mode"}.get(k, k)
    if k == "status":
        return str(r["status"]) == v or STATUS.get(r["status"], "").lower() == v.lower()
    if k == "anim":
        return v.lower() in (r["anim"].lower(), r["xanime"].lower())
    if k not in r:
        return False
    return r[k] != "-" if not v else r[k] == v


def align(nat, ps2, ev):
    """(offset, native g) from the first frame each side matches ev; None when a side never does"""
    gn = next((g for g in sorted(nat) if matches(nat[g], ev)), None)
    gp = next((g for g in sorted(ps2) if matches(ps2[g], ev)), None)
    return None if gn is None or gp is None else (gp - gn, gn)


def report(nat, ps2, off=0, g0=0, g1=None):
    gs = [g for g in sorted(nat) if g >= g0 and (g1 is None or g <= g1) and g + off in ps2]
    if not gs:
        return "no common frames"
    lines = [f"frames compared: {len(gs)} (native g {gs[0]}..{gs[-1]}, port offset {off:+d})"]
    first, share, pairs = {}, Counter(), Counter()
    for g in gs:
        for k, (bad, how) in fields(nat[g], ps2[g + off]).items():
            if bad:
                share[k] += 1
                first.setdefault(k, (g, how))
                if k == "anim":
                    pairs[how] += 1
    if first:
        g, k = min((v[0], k) for k, v in first.items())
        n, p = nat[g], ps2[g + off]
        lines.append(f"FIRST DIVERGENCE: g {g}, field {k} ({first[k][1]})")
        lines.append(f"  native: pos {n['pos']} vel {n['vel']} {STATUS.get(n['status'], n['status'])} nerve {n['nerve']} "
                     f"bck {n['anim']} xanime {n['xanime']} f {n['frame']} ground {n['ground']} jump {n['jumping']}")
        lines.append(f"  port:   pos {p['pos']} vel {p['vel']} {STATUS.get(p['status'], p['status'])} clip {p['anim']} "
                     f"f {p['frame']} ground {p['ground']} jump {p['jumping']} ({p['extra']})")
    else:
        lines.append("no divergence over the thresholds")
    lines.append("per field: first divergence (native g), frames differing")
    for k in ("pos", "vel", "grav", "status", "anim", "frame", "ground", "jumping", "wall", "walling") + tuple(KEYS.values()):
        if k in KEYS.values() and not (k in nat[gs[0]] and k in ps2[gs[0] + off]):
            continue
        f = first.get(k)
        lines.append(f"  {k:8} {('g %d: %s' % f) if f else '-':40} {100.0 * share[k] / len(gs):5.1f} %")
    lines.append("position drift (native g: distance)")
    step = max(1, len(gs) // 12)
    lines.append("  " + "  ".join(f"{g}: {dist(nat[g]['pos'], ps2[g + off]['pos']):.1f}" for g in gs[::step]))
    mx = max(gs, key=lambda g: dist(nat[g]["pos"], ps2[g + off]["pos"]))
    lines.append(f"  max {dist(nat[mx]['pos'], ps2[mx + off]['pos']):.1f} at g {mx}")
    if pairs:
        lines.append("animations differing most (native vs port: frames)")
        lines += [f"  {how}: {c}" for how, c in pairs.most_common(8)]
    for name, log in (("native", nat), ("port", ps2)):
        avg, lost = rand_calls(log)
        lines.append(f"random calls a frame, {name}: {avg:.2f} (frames past 4096 calls or reseeded: {lost})")
    sn, sp = nat[gs[0]]["seed"], ps2[gs[0] + off]["seed"]
    lines.append(f"seed at g {gs[0]}: native {sn:08x} port {sp:08x}" + (" (same)" if sn == sp else ""))
    return "\n".join(lines)


def _selftest():
    def rec(g, x, seed, clip="Wait"):
        return {"pos": [x, 0, 0], "vel": [0, 0, 0], "grav": [0, -1, 0], "status": 0, "nerve": "-", "anim": clip,
                "xanime": clip, "frame": 0.0, "ground": 1, "jumping": 0, "wall": 0, "walling": 0, "seed": seed, "extra": ""}
    s = [0x1234]
    for _ in range(300):
        s.append((0x19660D * s[-1] + 0x3C6EF35F) & 0xFFFFFFFF)
    nat = {g: rec(g, g * 2.0, s[g * 2]) for g in range(100)}
    ps2 = {g: rec(g, g * 2.0 + (5 if g >= 40 else 0), s[g], "Run" if g >= 60 else "Wait") for g in range(100)}
    r = report(nat, ps2)
    assert "FIRST DIVERGENCE: g 40, field pos" in r, r
    assert "native: 2.00" in r and "port: 1.00" in r, r
    assert "Wait/Wait vs Run/Run: 40" in r, r
    # the tail's fields: parsed by key, the rush host by presence (names differ), the jump kind by value
    head = "m 3 0 0 0 0 0 0 0 -1 0 2 - Wait Wait 0 1 0 0 0"
    a = parse_lines([head + " pm 0 jk 1 rh スピンドライバー ho - 0000abcd"])
    b = parse_lines([head + " pm 0 jk 2 rh SpinDriver ho - 0000abcd"])
    assert a[3]["status"] == 2 and a[3]["rush"] == "スピンドライバー" and a[3]["jkind"] == "1", a
    f = fields(a[3], b[3])
    assert not f["rush"][0] and f["jkind"][0] and not f["mode"][0] and f["status"][1] == "Damage vs Damage", f
    assert "rush" not in fields(a[3], parse_lines([head + " 0000abcd"])[3])
    shifted = {g + 7: v for g, v in nat.items()}
    assert best_offset(nat, shifted) == 7
    # --align: native enters Hang at g 30, the port at g 34 (offset 4, compared from native's g 30)
    nat2 = {g: dict(rec(g, 0.0, s[0]), status=5 if g >= 30 else 0) for g in range(60)}
    ps22 = {g: dict(rec(g, 0.0, s[0]), status=5 if g >= 34 else 0, rush="Pole" if g >= 50 else "-") for g in range(60)}
    assert align(nat2, ps22, "status=Hang") == (4, 30) and align(nat2, ps22, "status=5") == (4, 30)
    assert align(nat2, ps22, "rush") is None and align({3: a[3]}, {9: b[3]}, "rush") == (6, 3)
    assert align({3: a[3]}, {9: b[3]}, "anim=wait") == (6, 3) and align({3: a[3]}, {9: b[3]}, "jk=2") is None
    assert "native g 30..55, port offset +4" in report(nat2, ps22, *align(nat2, ps22, "status=hang"))
    print("ok")


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    a = sys.argv[1:]
    if not a or a[0] == "--selftest":
        _selftest()
        sys.exit(0)
    nat, ps2 = parse(a[0], "shift_jis"), parse(a[1], "utf-8")  # the original's names are SJIS
    opt = {k: int(a[a.index(k) + 1]) for k in ("--offset", "--from", "--to") if k in a}
    off = best_offset(nat, ps2) if "--auto" in a else opt.get("--offset", 0)
    if "--align" in a:
        al = align(nat, ps2, a[a.index("--align") + 1])
        if al is None:
            sys.exit(f"--align {a[a.index('--align') + 1]}: not reached on both sides")
        off, opt["--from"] = al[0], max(al[1], opt.get("--from", 0))
    print(report(nat, ps2, off, opt.get("--from", 0), opt.get("--to")))
