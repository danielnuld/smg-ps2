"""Launch-star flights against the disc: can the landing zones stream in during the flight? (offline, main.c target_set)

usage: python tools/flight_stream.py out/packs [rate_kb_s] [Galaxy ...]
For each SuperSpinDriver / SpinDriver / ScenarioStarter row with a rail: its landing point (the rail's end), the zones
game.c game_zone_sets calls `soon` there (within 1500 of a zone's sphere: its rows' box centre, farthest row + 500; the
models' reach is not counted, so the engine's spheres are a little larger), their chains (ZPAR) and the bytes of the
full packs not already in at take-off (the main stage's chain, the star's own zone's, the zones within 1000 of the
star). Read time at rate_kb_s (default 830: the console's udpfs link, resume 2026-11-08) against the flight's frames
(arg0 or 300, plus ShootStart 45 / 20; 60 Hz steps, real time under CATCHUP). Lists those that do not make it: since
game.c's ARRIVE_FRAMES rule the engine stops for the rest of the read before he is let go (a pause in the air), not a
landing on a missing collision.
"""
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from zone_fit import alloc, chunk

ROW = struct.Struct("<HHii3f3f3f8i5hh")  # blob.h Row, 92 bytes
LAUNCH = {"SuperSpinDriver": 45, "SuperSpinDriverPink": 45, "SuperSpinDriverGreen": 45, "SpinDriver": 20,
          "ScenarioStarter": 0}
SKIES = ("BrightSun", "VROrbit", "VRDarkSpace", "VRSandwichSun", "SummerSky", "GalaxySky", "MilkyWaySky", "HalfGalaxySky",
         "GreenPlanetOrbitSky", "PhantomSky", "KoopaVS1Sky", "KoopaVS2Sky", "FamicomMarioSky", "DesertSky", "ChildRoomSky",
         "AuroraSky", "CloudSky", "RockPlanetOrbitSky", "StarrySky", "AstroDomeSkyA")  # game.c zone_free_row / sky_class


def rails(scene):
    p = chunk(scene, b"PATH")
    n, o, out = struct.unpack_from("<I", p)[0], 4, {}
    for _ in range(n):
        zone, closed, rid, np_, nr = struct.unpack_from("<HHiII", p, o)
        pts = [struct.unpack_from("<3f", p, o + 24 + 12 * i) for i in range(np_)]
        out[(zone, rid)] = (pts, nr)
        o += 24 + 12 * np_ + 32 * nr
    return out


def scenario(d, rate):
    scene = (d / "scene.bin").read_bytes()
    ty, zn, zp, ob = (chunk(scene, t) for t in (b"TYPE", b"ZONE", b"ZPAR", b"OBJS"))
    types = [ty[4 + 32 * i:36 + 32 * i].split(b"\0")[0].decode() for i in range(struct.unpack_from("<I", ty)[0])]
    nz = struct.unpack_from("<I", zn)[0]
    names = [zn[4 + 56 * z:36 + 56 * z].split(b"\0")[0].decode() for z in range(nz)]
    parent = struct.unpack_from(f"<{nz}i", zp, 4)
    rows = [ROW.unpack_from(ob, 4 + ROW.size * i) for i in range(struct.unpack_from("<I", ob)[0])]
    sky = set(SKIES)
    lo, hi = {}, {}
    for r in rows:  # game.c zone_spheres
        if types[r[0]] in sky or r[1] >= nz:
            continue
        p = r[4:7]
        lo[r[1]] = [min(a, b) for a, b in zip(lo.get(r[1], p), p)]
        hi[r[1]] = [max(a, b) for a, b in zip(hi.get(r[1], p), p)]
    cen = {z: [(a + b) / 2 for a, b in zip(lo[z], hi[z])] for z in lo}
    rad = {z: 0.0 for z in lo}
    for r in rows:
        if r[1] in cen and types[r[0]] not in sky:
            rad[r[1]] = max(rad[r[1]], math.dist(r[4:7], cen[r[1]]) + 500)

    def chain(z):
        s = {0}
        while 0 <= z < nz:
            s.add(z)
            z = parent[z]
        return s

    def near(p, m):
        return {z for z in cen if math.dist(p, cen[z]) - rad[z] < m}

    full = [alloc(d / f"{n}.bin") for n in names]
    rl = rails(scene)
    for i, r in enumerate(rows):
        kind = types[r[0]]
        if kind not in LAUNCH or r[3] < 0 or (r[1], r[3]) not in rl:
            continue
        pts, nraw = rl[(r[1], r[3])]
        if len(pts) < 2:
            continue
        land = pts[-1]
        have = chain(0) | chain(r[1])
        for z in near(r[4:7], 1000):
            have |= chain(z)
        want = set()
        for z in near(land, 1500):
            want |= chain(z)
        need = sum(full[z] for z in want - have)
        frames = (r[13] if r[13] > 0 else 300) + LAUNCH[kind]
        secs = need / 1024 / rate
        yield i, kind, names[r[1]], sorted(names[z] for z in want - have), need, frames / 60, secs


if __name__ == "__main__":
    out = Path(sys.argv[1])
    rate = float(sys.argv[2]) if len(sys.argv) > 2 else 830.0
    pick = set(sys.argv[3:])
    late = 0
    for d in sorted(out.glob("*/*/")):
        if not (d / "scene.bin").exists() or (pick and d.parent.name not in pick):
            continue
        for row, kind, frm, zones, need, fly, secs in scenario(d, rate):
            if secs > fly:
                late += 1
                print(f"{d.parent.name}/{d.name} row {row} {kind} from {frm}: {need >> 10} KB ({', '.join(zones)}) "
                      f"{secs:.1f} s to read, flight {fly:.1f} s: a {secs - fly:.1f} s stop before the landing")
    print(f"{late} flights longer to read than to fly at {rate:.0f} KB/s")
