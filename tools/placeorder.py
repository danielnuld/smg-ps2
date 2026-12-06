"""The order the original creates a scenario's placed objects: StageDataHolder::initPlacement.

usage: python tools/placeorder.py <fs files> <Galaxy> <scenario>     print the creation order (stage layer file index name)
       python tools/placeorder.py --selftest <fs files>             Good Egg 1's draw order against smg-native's
       python tools/placeorder.py --extract <smg-native src/Game>   rebuild tools/placeorder.json from smg-native's sources

StageDataHolder (main stage, zone 0) reads its Common layer's jmp files (initLayerJmpInfo: per layer bit, the
Placement/<layer> files then the MapParts/<layer> ones, each directory in archive order) and makes a holder for every
zone of a StageObjInfo there; after the scenario is chosen, its scenario layers' files and a holder for every zone they
place (those read their Common layer too). attachJmpInfoToPlacementInfoOrdered puts every row of AreaObjInfo /
PlanetObjInfo / DemoObjInfo / CameraCubeInfo in the priority list, the rest in the normal one; a planet of
PlanetMapDataTable with a ForceLowScenarioName not "Low" (isLoadArchiveAfterScenarioSelected) waits in the deferred
list (common phase only). PlacementInfoOrdered::insert groups the rows by (name, ShapeModelNo) in the order the names
first appear; sort() gives each group a priority (0 a player archive loader, 1 its archives all resident, 2 one read
from DVD: NameObjFactory::isReadResourceFromDVD against StationedFileInfo) and shell-sorts the groups (gap 13 * 3 + 1
.., / 9, / 3) by priority, then the bigger group first: not stable. initPlacement: Mario, then common priority,
scenario priority, common normal, scenario normal, deferred; in each, group by group, its rows in order, only names
with a creator (NameObjFactory / PlanetMapCreator / ModelChangableObjFactory).
ponytail: the makeArchiveList functions are read as below (mk_list); one not listed there adds the class's own name
(the usual case). A nested zone's rows (a zone placed by a zone) are not placed by the main holder: none is returned
for them.
"""
import json
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import budget as B

TABLE = Path(__file__).with_name("placeorder.json")
PRIO_INFOS = {"areaobjinfo", "planetobjinfo", "demoobjinfo", "cameracubeinfo"}  # isPrioPlacementObjInfo


def extract(src):
    """NameObjFactory.cpp's tables, ModelChangableObjFactory's names, StationedFileInfo's resident archives."""
    src = Path(src)
    f = (src / "NameObj/NameObjFactory.cpp").read_text()
    flat = lambda a, b: re.sub(r"\s+", "", f[f.index(a):f.index(b, f.index(a))])
    create = {}
    for name, func, arc in re.findall(r'\{"([^"]*)",([^,]*),(nullptr|"[^"]*"),\}', flat("cCreateTable[] = {", "};")):
        create.setdefault(name.lower(), [name, func != "nullptr", None if arc == "nullptr" else arc.strip('"')])
    n2a = re.findall(r'\{"([^"]*)","([^"]*)",\}', flat("cName2ArchiveNamesTable[] = {", "};"))
    funcs = re.findall(r'\{"([^"]*)",([^,}]*),\}', flat("cName2MakeArchiveListFuncTable[] = {", "};"))
    player = re.findall(r'"([^"]*)"', f[f.index("cPlayerArchiveLoaderObjTable[] = {"):f.index("};", f.index("cPlayerArchiveLoaderObjTable[] = {"))])
    m = (src / "NameObj/ModelChangableObjFactory.cpp").read_text()
    mc = re.findall(r'\{\s*(nullptr|"[^"]*"),\s*"([^"]*)",', m)
    st = (src / "System/StationedFileInfo.cpp").read_text()
    res = sorted({p[:-4] for p in re.findall(r'"/(?:ObjectData|LayoutData)/([^"/]*\.arc)"', st)})
    TABLE.write_bytes(json.dumps(dict(create=create, n2a=n2a, funcs=funcs, player=player,
                                      changable=[[None if p == "nullptr" else p.strip('"'), a] for p, a in mc],
                                      stationed=res), indent=0, sort_keys=True).encode() + b"\n")


def tables():
    return json.loads(TABLE.read_text())


def mk_list(func, name, row):
    """The archives a makeArchiveList function adds (NameObjFactory's cName2MakeArchiveListFuncTable)."""
    if func == "Tico::makeArchiveList":
        return ["TicoBaby"] if name == "TicoBaby" else ["Tico", "TicoMiddle", "TicoLow"]
    if func == "LuigiNPC::makeArchiveList":
        return ["LuigiNPC", "LuigiNPCMiddle", "LuigiNPCLow"]
    if func in ("Coin::makeArchiveList", "ChipBase::makeArchiveList"):  # isNeedBubble: placed in water (ponytail: never)
        return []
    if func in ("PowerStar::makeArchiveList", "MR::makeArchiveListDummyDisplayModel"):  # Luigi's star demo; the arg's model
        return []
    return [name]


def sval(v):
    return v - 0x10000 if 0x8000 <= v < 0x10000 else v - 2**32 if v >= 0x80000000 else v


class Factory:
    def __init__(self, fs, galaxy, scenario):
        t = tables()
        self.t = t
        self.stationed = set(t["stationed"])
        self.player = {p.lower() for p in t["player"]}
        self.n2a = {}
        for o, a in t["n2a"]:
            self.n2a.setdefault(o, []).append(a)
        self.funcs = {}
        for n, fn in t["funcs"]:
            self.funcs.setdefault(n, []).append(fn)
        b = {n.lower(): d for n, d in B.rarc_files((fs / "ObjectData/PlanetMapDataTable.arc").read_bytes())}["planetmapdatatable.bcsv"]
        names = B.bcsv_column(b, "PlanetName")
        force = [B.bcsv_column(b, f"ForceLowScenarioName{i}") or [""] * len(names) for i in range(8)]
        exists = lambda n: (fs / "ObjectData" / f"{n}.arc").exists()
        self.planets = {}
        for i, n in enumerate(names):
            if n in self.planets:  # getTableData: the first row of that name
                continue
            data = [n + s if (B.bcsv_column(b, s + "Flag") or [0] * len(names))[i] and exists(n + s) else None
                    for s in ("Low", "Middle", "Bloom")]
            fl = [force[k][i] for k in range(8)]
            dforce = any(v != "Low" for v in fl)  # isDataForceLow (as the original: any name not "Low")
            sforce = False  # isScenarioForceLow
            if dforce:
                for v in fl:
                    if v == "Low":
                        break
                    if v == f"{galaxy}_{scenario}":
                        sforce = True
                        break
            self.planets[n] = dict(data=data, deferred=dforce, low=sforce)

    def creator(self, name, shape):
        if name in self.planets:
            return True
        if shape != -1:
            return any((name.startswith(p) if p else name == a) for p, a in self.t["changable"])
        e = self.t["create"].get(name.lower())
        return bool(e and e[1])

    def archives(self, name, row):  # getMountObjectArchiveList
        if name in self.planets:
            p = self.planets[name]
            if p["low"]:
                return [p["data"][0]]
            return [name] + [d for d in p["data"] if d]
        out = []
        e = self.t["create"].get(name.lower())
        if e and e[2]:
            out.append(e[2])
        out += self.n2a.get(name, [])
        for fn in self.funcs.get(name, []):
            out += mk_list(fn, name, row)
        return out

    def priority(self, name, shape, row):
        if name.lower() in self.player:
            return 0
        if shape != -1:
            return 2 if f"{name}{shape:02d}" not in self.stationed else 1
        return 2 if any(a not in self.stationed for a in self.archives(name, row)) else 1


class PIO:
    """PlacementInfoOrdered: groups by (name, shape) in first-seen order; sort(); initPlacement's order."""
    def __init__(self):
        self.sets = []

    def insert(self, ident, key):
        for s in self.sets:
            if s["id"] == ident:
                s["rows"].append(key)
                return
        self.sets.append(dict(id=ident, rows=[key]))

    def sort(self, fac):
        arr = self.sets
        for s in arr:
            s["prio"] = fac.priority(s["id"][0], s["id"][1], s["rows"][0])
        lt = lambda a, b: len(b["rows"]) < len(a["rows"]) if a["prio"] == b["prio"] else a["prio"] < b["prio"]
        n, gap = len(arr), 13
        while gap < n:
            gap = gap * 3 + 1
        gap //= 9
        while gap > 0:
            for i in range(gap, n):
                p, j = arr[i], i - gap
                while j >= 0 and lt(p, arr[j]):
                    arr[j + gap] = arr[j]
                    j -= gap
                arr[j + gap] = p
            gap //= 3

    def created(self, fac):
        return [k for s in self.sets if fac.creator(*s["id"]) for k in s["rows"]]


def layer_infos(files, root, mask):
    """initLayerJmpInfo: [(info name, layer, category, file, bytes)] for the layers of the mask."""
    out = []
    for i, layer in enumerate(B.LAYERS):
        if mask >> i & 1:
            for cat in ("placement", "mapparts"):
                pre = f"{root}/jmp/{cat}/{layer}/"
                out += [(p[len(pre):], layer, cat, d) for p, d in files if p.lower().startswith(pre) and "/" not in p[len(pre):]]
    return out


def order(fs, galaxy, scenario):
    """[(stage, category, layer, file, index)] of the created rows, in creation order (keys lower case but the stage)."""
    fs = Path(fs)
    st = fs / "StageData"
    sd = {n.lower(): d for n, d in B.rarc_files((st / galaxy / f"{galaxy}Scenario.arc").read_bytes())}["scenariodata.bcsv"]
    mask = B.scenario_masks(sd, galaxy)[scenario]
    fac = Factory(fs, galaxy, scenario)
    arcs = {}

    def files(s):
        if s not in arcs:
            p = st / f"{s}.arc"
            fl = [(n.lower(), d) for n, d in B.rarc_files(p.read_bytes(), paths=True)] if p.exists() else []
            arcs[s] = (fl, fl[0][0].split("/")[0] if fl else "")
        return arcs[s]

    def infos(s, m):
        fl, root = files(s)
        return [(s, nm, ly, cat, d) for nm, ly, cat, d in layer_infos(fl, root, m)]

    def zones_of(inf):  # createLocalStageDataHolder: StageObjInfo rows whose stage exists
        return [z for s, nm, ly, cat, d in inf if nm == "stageobjinfo" for z in B.bcsv_column(d, "name") if (st / f"{z}.arc").exists()]

    def attach(prio, normal, deferred, inf):
        for s, nm, ly, cat, d in inf:
            names = B.bcsv_column(d, "name")
            shapes = [sval(v) for v in B.bcsv_column(d, "ShapeModelNo")] or [-1] * len(names)
            for i, n in enumerate(names):
                ident, key = (n, shapes[i]), (s, cat, ly, nm, i)
                if nm in PRIO_INFOS:
                    prio.insert(ident, key)
                elif deferred is not None and shapes[i] == -1 and n in fac.planets and fac.planets[n]["deferred"]:
                    deferred.insert(ident, key)
                else:
                    normal.insert(ident, key)

    ec = infos(galaxy, 1)
    common_z = zones_of(ec)
    fc, f100, d10c = PIO(), PIO(), PIO()
    attach(fc, f100, d10c, ec)
    for z in common_z:
        attach(fc, f100, d10c, infos(z, 1))
    fc.sort(fac)
    f100.sort(fac)
    f4 = infos(galaxy, mask(galaxy) & ~1)
    holders = [(z, mask(z) & ~1) for z in common_z] + [(z, mask(z) | 1) for z in zones_of(f4)]
    f104, f108 = PIO(), PIO()
    attach(f104, f108, None, f4)
    for z, m in holders:
        attach(f104, f108, None, infos(z, m))
    f104.sort(fac)
    f108.sort(fac)
    d10c.sort(fac)
    return [k for p in (fc, f104, f100, f108, d10c) for k in p.created(fac)]


def port_draws(fs, galaxy, scenario):
    """[(name, n)]: the draws game.c's place_draws makes per created row, in creation order (n None: a Plant, its
    2 + leaves by its rail's length)."""
    fs, out, cache = Path(fs), [], {}
    for k in order(fs, galaxy, scenario):
        if k[0] not in cache:
            fl = {n.lower(): d for n, d in B.rarc_files((fs / "StageData" / f"{k[0]}.arc").read_bytes(), paths=True)}
            cache[k[0]] = (fl, next(iter(fl)).split("/")[0])
        fl, root = cache[k[0]]
        b = fl[f"{root}/jmp/{k[1]}/{k[2]}/{k[3]}"]
        n = B.bcsv_column(b, "name")[k[4]]
        a = [sval((B.bcsv_column(b, f"Obj_arg{j}") or [0xFFFFFFFF] * (k[4] + 1))[k[4]]) for j in range(8)]
        no3 = not 0 <= a[3] < 6
        c = {"StarPiece": int(no3), "StarPieceGroup": (a[0] if a[0] > 0 else 6) * no3, "Butterfly": 1, "Tico": 1, "TicoBaby": 1,
             "StarPieceFollowGroup": a[0] if a[0] != -1 else 6, "DinoPackunBattlePlanet": 7344, "Plant": None}.get(n, 0)
        if n in ("CutBushGroup", "FlowerGroup", "FlowerBlueGroup"):
            c = (a[0] if a[0] > 0 else 7) + 1  # initMember's shuffle, mHintTimer
        if c != 0:
            out.append((n, c))
    return out


def selftest(fs):
    """Good Egg 1 against smg-native's draws before g 0 (logicref ew/native.log, 2026-11-29: the LCG's steps between
    its frames, MarioActor's 176 first): 94 (StarPiece::init ...), 30, 68 (PlantGroup), Plant 2 + 32, 21 (PlantGroup),
    7344 (FurDrawer). A Plant's count is its own (rail), so the two Plants are checked as one 34."""
    d = port_draws(fs, "EggStarGalaxy", 1)
    segs, run, i = [], 0, 0
    want = [94, 30, 68, 34, 21, 7344]
    for w in want:
        run = 0
        while run < w and i < len(d):
            n, c = d[i]
            run += 34 // 2 if c is None else c  # (each Plant as half of the 34)
            i += 1
        segs.append(run)
    assert segs == want and i == len(d), (segs, d)
    assert [n for n, c in d if c is None] == ["Plant", "Plant"]
    print("placeorder selftest ok:", segs)


if __name__ == "__main__":
    if sys.argv[1] == "--extract":
        extract(sys.argv[2])
    elif sys.argv[1] == "--selftest":
        selftest(sys.argv[2])
    else:
        fsp, g, sc = Path(sys.argv[1]), sys.argv[2], int(sys.argv[3])
        for k in order(fsp, g, sc):
            fl = {n.lower(): d for n, d in B.rarc_files((fsp / "StageData" / f"{k[0]}.arc").read_bytes(), paths=True)}
            root = next(iter(fl)).split("/")[0]
            print(*k, B.bcsv_column(fl[f"{root}/jmp/{k[1]}/{k[2]}/{k[3]}"], "name")[k[4]])
