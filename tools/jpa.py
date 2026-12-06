"""JParticle (JPAC2-10) reader: ParticleData/Effect.arc -> particle resources, their blocks and textures.

Layouts from Petari: JPAResourceLoader.cpp (container), JPADynamicsBlock.hpp (BEM1), JPABaseShape.hpp (BSP1),
JPAExtraShape.hpp (ESP1), JPAFieldBlock (FLD1), TDB1 (texture ids). Effect names (AutoEffectList EffectName) are
the particlenames.bcsv rows "<name>NN".

usage: python tools/jpa.py data/fs/files [EffectName...]   (dump)
       python tools/jpa.py --selftest
"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import budget as B  # noqa: E402


def blocks_of(j, o, nblk):
    out = []
    for _ in range(nblk):
        magic, size = j[o:o + 4].decode("latin-1"), struct.unpack_from(">I", j, o + 4)[0]
        out.append((magic, j[o:o + size]))
        o += size
    return out, o


def read_jpc(j):
    """-> ({usr idx: [(magic, block bytes)]}, [(texture name, BTI bytes)])"""
    assert j[:8] == b"JPAC2-10", j[:8]
    nres, ntex, texo = struct.unpack_from(">HHI", j, 8)
    res, o = {}, 0x10
    for _ in range(nres):
        usr, nblk = struct.unpack_from(">HH", j, o)
        res[usr], o = blocks_of(j, o + 8, nblk)
    texs, o = [], texo
    for _ in range(ntex):
        size = struct.unpack_from(">I", j, o + 4)[0]
        texs.append((j[o + 0x0C:o + 0x20].split(b"\0")[0].decode("latin-1"), j[o + 0x20:o + size]))
        o += size
    return res, texs


def load(fs):
    d = {n.lower(): b for n, b in B.rarc_files((Path(fs) / "ParticleData" / "Effect.arc").read_bytes())}
    res, texs = read_jpc(d["particles.jpc"])
    names = dict(zip(B.bcsv_column(d["particlenames.bcsv"], "name"), B.bcsv_column(d["particlenames.bcsv"], "id")))
    return res, texs, names, d["autoeffectlist.bcsv"]


def effect_ids(names, effect):
    """Resource ids of an effect: its "<effect>NN" particle names (several space-separated effects allowed)."""
    out = []
    for e in effect.split():
        out += [i for n, i in names.items() if n[:-2] == e and n[-2:].isdigit()]
    return sorted(out)


def bem1(b):
    f = struct.unpack_from(">I", b, 8)[0]
    v = struct.unpack_from(">3f3f3f13f", b, 0x10)
    rot = struct.unpack_from(">3h", b, 0x68)
    maxf, startf, life, vsize, div = struct.unpack_from(">hhhHH", b, 0x6E)
    return dict(flags=f, vol=f >> 8 & 7, scl=v[0:3], trs=v[3:6], dir=v[6:9], vel_omni=v[9], vel_axis=v[10],
                vel_rndm=v[11], vel_dir=v[12], spread=v[13], vel_ratio=v[14], rate=v[15], rate_rndm=v[16],
                life_rndm=v[17], sweep=v[18], min_rad=v[19], air=v[20], moment=v[21], rot=rot, max_frame=maxf,
                start_frame=startf, life=life, vol_size=vsize, div=div, rate_step=b[0x78])


def bsp1(b):
    f, prm_off, env_off, sx, sy, blend = struct.unpack_from(">IhhffH", b, 8)
    tex_flg, tex_anm_num, tex_idx, clr_flg, prm_keys, env_keys, clr_max = struct.unpack_from(">BBBBBBh", b, 0x1E)
    return dict(flags=f, type=f & 0xF, size=(sx, sy), blend=blend, ztest=b[0x1D], tex_idx=tex_idx, tex_flg=tex_flg,
                clr_flg=clr_flg, prm=tuple(b[0x26:0x2A]), env=tuple(b[0x2A:0x2E]), clr_max=clr_max,
                prm_anm=[(struct.unpack_from(">h", b, prm_off + 6 * k)[0], tuple(b[prm_off + 6 * k + 2:prm_off + 6 * k + 6]))
                         for k in range(prm_keys)] if clr_flg & 2 else [],
                tex_anm=list(b[0x34:0x34 + tex_anm_num]) if tex_flg & 1 else [])


def esp1(b):
    f = struct.unpack_from(">I", b, 8)[0]
    v = struct.unpack_from(">7f2h13f", b, 0x0C)
    return dict(flags=f, scale_in_t=v[0], scale_out_t=v[1], scale_in_x=v[2], scale_out_x=v[3], scale_in_y=v[4],
                scale_out_y=v[5], scale_rndm=v[6], alpha_in_t=v[9], alpha_out_t=v[10], alpha_in=v[11],
                alpha_base=v[12], alpha_out=v[13], rot_angle=v[17], rot_speed=v[19])


def describe(blocks):
    out = {}
    for magic, b in blocks:
        if magic == "BEM1":
            out["bem"] = bem1(b)
        elif magic == "BSP1":
            out["bsp"] = bsp1(b)
        elif magic == "ESP1":
            out["esp"] = esp1(b)
        elif magic == "TDB1":
            out["tdb"] = list(struct.unpack_from(f">{(len(b) - 8) // 2}H", b, 8))
        else:
            out.setdefault("other", []).append((magic, len(b)))
    return out


def fld1(b):
    f = struct.unpack_from(">I", b, 8)[0]
    v = struct.unpack_from(">3f3ff", b, 0x0C)
    return dict(type=f & 0xF, add=f >> 8 & 3, local=not (f >> 16 & 2), dir=v[3:6], mag=v[6])


# Effects the engine plays (fx.c FX_* in this order): (AutoEffectList GroupName, UniqueName)
FX = [("Coin", "CoinGet"), ("PurpleCoin", "CoinGet"), ("StarPiece", "StarPieceLight"), ("StarPiece", "StarPieceGet"),
      ("PowerStar", "Light"), ("SpinDriver", "SpinDriverLight"), ("SuperSpinDriver", "SuperSpinDriverLight"),
      ("PunchBox", "Break"), ("CrystalCageS", "Break"), ("CrystalCageM", "Break"), ("SpaceMine", "Explosion"),
      ("Kuribo", "DeathSmokeKuribo"), ("TakoHei", "Death"), ("QuestionCoin", "Get"), ("BlueChip", "Get"),
      ("YellowChip", "Get"), ("BlueChip", "Wait"), ("YellowChip", "Wait"), ("QuestionCoin", "Light"),
      ("LavaSteam", "Sign"), ("LavaSteam", "Steam"), ("Mario", "SpinLight"), ("Mario", "HipDropFlower"),
      ("Mario", "Damage"), ("LavaGeyser", "Sign"), ("PhantomCandlestand", "Fire"), ("PhantomCandlestand", "Extinguish"),
      ("TeresaMansionCandlestand", "Fire01"), ("TeresaMansionCandlestand", "Fire02"),
      ("TeresaMansionCandlestand", "Extinguish01"), ("CandlestandIceVolcano", "Fire"), ("CandlestandIceVolcano", "Ignition"),
      ("FountainBig", "FountainBig"), ("FountainBig", "FountainBigSign"), ("MarioFireBall", "Fire"), ("MarioFireBall", "Break"),
      ("KuriboMini", "Death"), ("Takobo", "TakoboDeath"), ("Takobo", "Hit"),
      ("Karipon", "Death"), ("Karipon", "SmokeLand"), ("Karipon", "Hit"), ("Karipon", "Touch"),
      ("PackunPetit", "Death"), ("PackunPetit", "DeathPress"), ("PackunPetitHead", "Death"),
      ("Birikyu", "Hit"), ("Birikyu", "Clash"),
      ("HomingKiller", "Explosion"), ("HomingKiller", "Shoot"), ("HomingKiller", "SandColumn"),
      ("CocoNut", "CocoNutBreak"), ("CocoNut", "SpinHitMark"),
      ("Rock", "LandAttrDefault"), ("Rock", "Touch"), ("WanwanRolling", "Land"), ("WanwanRolling", "Touch"),
      ("WanwanRolling", "MiniBreak"), ("NeedlePlant", "Break"), ("CollapsePlane", "Vanish"), ("WoodBoxBreak", "Break"),
      # MarioActor::initCommonEffect's smoke effects (cSmokeTable: registerEffectWithoutSRT by effect name): "JPA" rows
      # are particle effect names, not AutoEffectList rows
      ("JPA", "SmokeCircle"), ("JPA", "SmokeCircleFollow"), ("JPA", "SmokeSphereLoop"), ("JPA", "SmokeSphereFollow1Time"),
      ("JPA", "SandCircle"), ("JPA", "SandSphereLoop"), ("JPA", "WaterCircle"), ("JPA", "WaterSphereLoop"),
      ("JPA", "SmokeSphere"), ("JPA", "WaterSphere"),  # (variant 0: 共通ひこうきブースト)
      # the rest of initCommonEffect's materials (smoke / follow / water / flower / sand / snow / mud / honey x 4 variants)
      ("JPA", "SmokeCircleLoop"), ("JPA", "SmokeSphereFollow"), ("JPA", "SmokeCircleLoopFollow"), ("JPA", "WaterCircleLoop"),
      ("JPA", "FlowerCircle"), ("JPA", "FlowerSphereLoop"), ("JPA", "SnowSphere"), ("JPA", "SnowSphereLoop"),
      ("JPA", "SnowCircle"), ("JPA", "SnowCircleLoop"), ("JPA", "MudSphere"), ("JPA", "MudSphereLoop"), ("JPA", "MudCircle"),
      ("JPA", "MudCircleLoop"), ("JPA", "HoneySphere"), ("JPA", "HoneySphereLoop"), ("JPA", "HoneyCircle"),
      ("JPA", "HoneyCircleLoop")]
# Placed effect objects (NameObjFactory's *EffectObj* classes: SnowS, LavaSparksS...): each plays its AutoEffectList group
# (the first row of GroupName = its name); FX_AMBIENT_FIRST + k in fx_tab.h, names in fx_ambient (game.c ambient_fx)
AMBIENT = ("AstroTorchLightBlue", "AstroTorchLightRed", "BattleShipExplosionMetal", "BattleShipExplosionRock",
           "BirdLouseL", "BirdLouseS", "DrainPipeBubbleA", "DrainPipeBubbleB", "EffectObjSample", "EffectTeresa",
           "EffectTicoL", "EffectTicoS", "FallGreenLeaf", "FallRedLeaf", "FireworksA", "ForestWaterfallL",
           "ForestWaterfallS", "GravityDust", "IceLayerBreak", "IcePlanetLight", "IcicleRockLight",
           "LavaHomeVolcanoFallingRock", "LavaSparksL", "LavaSparksS", "SandBreezeL", "SandBreezeS",
           "SandUpDownKGBaseEffect", "SandUpDownTowerTopEffect", "ShootingStarArea", "SnowS", "SpaceDustL",
           "SpaceDustS", "StarPieceClusterBreak", "Steam", "TwinFallLakeWaterFall", "UFOKinokoLandingBlackSmoke",
           "UFOSandObstacleAEffect", "UFOSandObstacleBEffect", "UFOSandObstacleCEffect", "WaterDropBottom",
           "WaterDropMiddle", "WaterDropTop", "WaterLayerBreak", "WaterfallL", "WaterfallS")
FX += [(n, None) for n in AMBIENT]
FX_RES = 7  # resources per effect at most (fx.c FxDef)


def colour_mode(bsp):
    """BSP1 colour / alpha TEV inputs (JPABaseShape st_ca, st_aa): flags >> 15 & 7, flags >> 18 & 1."""
    return bsp["flags"] >> 15 & 7, bsp["flags"] >> 18 & 1


def bake_texture(rgba, bsp):
    """The particle texture with its TEV colour inputs baked where they are constant (modes 2-4: prm / env mixes);
    modes 0, 1, 5 keep the texture (the engine's vertex colour carries prm for 1 and 5). -> (rgba, vertex rgb
    from prm: True / white: False)."""
    import numpy as np
    cm, am = colour_mode(bsp)
    t = rgba[..., :3].astype(np.float32) / 255
    prm, env = np.array(bsp["prm"][:3], np.float32) / 255, np.array(bsp["env"][:3], np.float32) / 255
    if cm == 2:
        c = prm * (1 - t) + t
    elif cm == 3:
        c = env * (1 - t) + prm * t
    elif cm == 4:
        c = np.minimum(t * prm + env, 1)
    elif cm == 5:
        c = np.ones_like(t)
    else:
        c = t
    out = rgba.copy()
    out[..., :3] = (c * 255 + 0.5).astype(np.uint8)
    if am == 1:
        out[..., 3] = 255
    return out, cm in (1, 5)


def decode_bti(bti):
    """JPA texture (BTI header: format, width, height, data offset at 0x1C) -> RGBA; I4 / I8 read their intensity
    as alpha too (GX TEXA)."""
    import tex
    fmt, w, h = bti[0], struct.unpack_from(">H", bti, 2)[0], struct.unpack_from(">H", bti, 4)[0]
    rgba = tex.decode(bti[struct.unpack_from(">I", bti, 0x1C)[0]:], fmt, w, h).copy()
    if fmt in (0, 1):
        rgba[..., 3] = rgba[..., 0]
    return rgba


def tile_texture(rgba, bti, bsp):
    """JPABaseShape getTilingS / T (BSP1 flags bits 25 / 26): the quad's coordinates run 0..2 on that axis (jpa_crd),
    wrapped by the BTI's mode (0x06 / 0x07: 0 clamp, 1 repeat, 2 mirror). The sprites here run 0..1 over a clamped
    texture, so the texture is laid out twice along each tiled axis."""
    import numpy as np
    for axis, bit, wrap in ((1, 25, bti[6]), (0, 26, bti[7])):
        if bsp["flags"] >> bit & 1:
            second = np.flip(rgba, axis) if wrap == 2 else rgba if wrap == 1 else np.repeat(
                np.take(rgba, [-1], axis), rgba.shape[axis], axis)
            rgba = np.concatenate((rgba, second), axis)
    return rgba


def pack(fs):
    """-> (PTCL payload, [tex.to_ps2 dicts]): the FX effects' resources (fx.c PtRes, FxDef) and their textures.
    PTCL: u32 nres, u32 nfx, s32 first WaterPlant texture (-1 none), u32 nauto; nfx x FxDef {u16 n, u16 res[7], f32 off[3],
    f32 pad}; nres x PtRes; nauto x the animation effects (anim_effects)."""
    import numpy as np
    import tex
    res, texs, names, auto = load(fs)
    rows = list(zip(B.bcsv_column(auto, "GroupName"), B.bcsv_column(auto, "UniqueName"),
                    B.bcsv_column(auto, "EffectName")))
    used, defs, out_tex, tex_key = [], [], [], {}

    def add_def(e):
        ids = [names[n] for n in e.split() if n in names] or effect_ids(names, e)
        idx = []
        for i in ids[:FX_RES]:
            if i not in used:
                used.append(i)
            idx.append(used.index(i))
        defs.append(struct.pack("<H7H4f", len(idx), *(idx + [0] * (FX_RES - len(idx))), 0, 0, 0, 0))
        return len(defs) - 1
    for g, u in FX:
        add_def(u if g == "JPA" else next((r[2] for r in rows if r[0] == g and (u is None or r[1] == u)), ""))
    autos = anim_effects(fs, auto, add_def)
    recs = []
    for i in used:
        d = describe(res[i])
        bem, bsp, esp = d["bem"], d["bsp"], d.get("esp")
        grav = [0.0, 0.0, 0.0]
        for magic, b in res[i]:
            if magic == "FLD1":
                f = fld1(b)
                if f["type"] == 0:  # gravity only (ponytail: air, vortex, ... ignored)
                    grav = [g + f["mag"] * c for g, c in zip(grav, f["dir"])]
        t, vprm = 0xFFFF, True
        tdb = d.get("tdb", [])
        if bsp["tex_idx"] < len(tdb):
            from PIL import Image
            ti = tdb[bsp["tex_idx"]]
            img = tile_texture(decode_bti(texs[ti][1]), texs[ti][1], bsp)
            if bsp["prm_anm"] and colour_mode(bsp)[0] in (2, 3, 4):
                # an animated prm mixed in (MarioSpinLight's cyan stripes): the texture times the keys' colour.
                # ponytail: env x (1 - t) and the like left out
                baked, vprm = img, True
                if colour_mode(bsp)[1] == 1:
                    baked = img.copy()
                    baked[..., 3] = 255
            else:
                baked, vprm = bake_texture(img, bsp)
            sec = None
            for magic, b in res[i]:  # ETX1 second texture: TEV stage 1 multiplies colour and alpha by it
                if magic == "ETX1" and struct.unpack_from(">I", b, 8)[0] & 0x100 and b[0x26] < len(tdb):
                    sec = tdb[b[0x26]]
            side = min(32, baked.shape[1]), min(32, baked.shape[0])  # particles are small on screen: 32 texels
            baked = np.asarray(Image.fromarray(baked, "RGBA").resize(side, Image.Resampling.BOX)).copy()
            if sec is not None:
                s2 = np.asarray(Image.fromarray(tile_texture(decode_bti(texs[sec][1]), texs[sec][1], bsp), "RGBA")
                                .resize(side, Image.Resampling.BOX))
                baked = (baked.astype(np.uint16) * s2 // 255).astype(np.uint8)
            key = (ti, sec, colour_mode(bsp), bsp["prm"], bsp["env"]) if not vprm else (ti, sec, colour_mode(bsp)[1])
            if key not in tex_key:
                tex_key[key] = len(out_tex)
                out_tex.append(tex.to_ps2(baked, 0, 0))  # clamped: bilinear never wraps to the other edge
            t = tex_key[key]
        keys = bsp["prm_anm"][:8] if vprm else []
        blend = 1 if (bsp["blend"] >> 6 & 15) == 1 else 0  # destination factor ONE: additive
        e = esp or dict(scale_in_t=0, scale_out_t=1, scale_in_x=1, scale_out_x=1, scale_in_y=1, scale_out_y=1,
                        scale_rndm=0, alpha_in_t=0, alpha_out_t=1, alpha_in=1, alpha_base=1, alpha_out=1, flags=0)
        ef = (e["flags"] & 1) | (e["flags"] >> 16 & 1) << 1 | (e["flags"] >> 1 & 1) << 2
        d2 = [c / 32767 for c in bem["dir"]]
        recs.append(struct.pack("<6f8f12f2f7f5f4hHBBBBBB4B8h32B4B",
                                bem["rate"], bem["rate_rndm"], bem["life_rndm"], bem["vol_size"], bem["min_rad"],
                                bem["sweep"], bem["vel_omni"], bem["vel_axis"], bem["vel_dir"], bem["vel_rndm"],
                                bem["spread"], bem["vel_ratio"], bem["air"], bem["moment"], *bem["trs"], *d2,
                                *bem["scl"], *grav, *bsp["size"], e["scale_in_t"], e["scale_out_t"], e["scale_in_x"],
                                e["scale_out_x"], e["scale_in_y"], e["scale_out_y"], e["scale_rndm"],
                                e["alpha_in_t"], e["alpha_out_t"], e["alpha_in"], e["alpha_base"], e["alpha_out"],
                                bem["life"], bem["max_frame"], bem["start_frame"], bsp["clr_max"], t, bem["vol"], blend,
                                bem["rate_step"], ef, 1 if bem["flags"] & 8 else 0, len(keys),
                                *(bsp["prm"] if vprm else (255, 255, 255, bsp["prm"][3])),
                                *[k[0] for k in keys] + [0] * (8 - len(keys)),
                                *[c for k in keys for c in k[1]] + [0] * 4 * (8 - len(keys)),
                                bsp["type"], 0, 0, 0))  # JPABaseShape type (5 Stripe, 6 StripeCross: fx_draw's strips)
    # WaterPlant.cpp's loose textures (WaterPlantDrawInit: WaterPlantA-D.bti, one per type), after the effects' ones:
    # header word 2 = the first one's index (-1 none), halved to 32 x 128
    from PIL import Image
    first = -1
    wp = fs if isinstance(fs, Path) else Path(fs)
    arc = wp / "ObjectData" / "WaterPlant.arc"
    if arc.exists():
        files = {k.lower(): v for k, v in B.rarc_files(arc.read_bytes())}
        first = len(out_tex)
        for c in "abcd":
            img = decode_bti(files[f"waterplant{c}.bti"])
            img = np.asarray(Image.fromarray(img, "RGBA").resize((img.shape[1] // 2, img.shape[0] // 2), Image.Resampling.BOX)).copy()
            out_tex.append(tex.to_ps2(img, 0, 0))
        # PlantStalkDrawInit: Plant.arc's PlantStalk.bti right after them (fx_plantstalk_tex)
        img = decode_bti({k.lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "Plant.arc").read_bytes())}["plantstalk.bti"])
        out_tex.append(tex.to_ps2(np.ascontiguousarray(img), 0, 0))
        # DinoPackun's FootPrint texture (getTexFromArc DinoPackunFootprint.bti) after it (fx_dinofoot_tex)
        img = decode_bti({k.lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "DinoPackun.arc").read_bytes())}["dinopackunfootprint.bti"])
        out_tex.append(tex.to_ps2(np.ascontiguousarray(img), 0, 0))
        # OceanSphere (WaterWave.arc) after it (fx_ocean_tex 0, 1): its face TEV baked with one sample of OceanSphere.bti
        # for both scrolled stages, lerp(C1 00 51 70, C2 white, clamp(2 x K0 78 FF FF x T x T)), alpha A1 6F; its back
        # lerp(C0 00 69 B8, C1 black, OceanSphereEnvRef.bti), the env map mirrored twice over (its wrap 2)
        ww = {k.lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "WaterWave.arc").read_bytes())}
        t = decode_bti(ww["oceansphere.bti"]).astype(np.float32) / 255
        t = np.asarray(Image.fromarray((t * 255).astype(np.uint8), "RGBA").resize((64, 64), Image.Resampling.BOX)).astype(np.float32) / 255
        k0 = np.array([0x78, 0xFF, 0xFF], np.float32) / 255
        c1 = np.array([0x00, 0x51, 0x70], np.float32) / 255
        v = np.clip(2 * k0 * t[..., :3] * t[..., :3], 0, 1)
        face = np.zeros((64, 64, 4), np.uint8)
        face[..., :3] = ((c1 + (1 - c1) * v) * 255 + 0.5).astype(np.uint8)
        face[..., 3] = 0x6F
        out_tex.append(tex.to_ps2(face, 1, 1))
        e = decode_bti(ww["oceansphereenvref.bti"]).astype(np.float32) / 255
        e = np.concatenate((e[:, ::-1], e), 1)
        e = np.concatenate((e[::-1], e), 0)
        e = np.asarray(Image.fromarray((e * 255).astype(np.uint8), "RGBA").resize((64, 64), Image.Resampling.BOX)).astype(np.float32) / 255
        c0 = np.array([0x00, 0x69, 0xB8], np.float32) / 255
        back = np.zeros((64, 64, 4), np.uint8)
        back[..., :3] = ((c0 * (1 - e[..., :3])) * 255 + 0.5).astype(np.uint8)
        back[..., 3] = 255
        out_tex.append(tex.to_ps2(back, 0, 0))
        # WhirlPoolAccelerator (Whirlpool.arc) after them (fx_whirl_tex): its TEV lerp(C0 00 34 52, C1 7C A9 BD, T)
        # baked, alpha 255 (the points' vertex alpha comes in the strip colour)
        wl = decode_bti({k.lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "Whirlpool.arc").read_bytes())}["whirlpool.bti"]).astype(np.float32) / 255
        c0 = np.array([0x00, 0x34, 0x52], np.float32) / 255
        c1 = np.array([0x7C, 0xA9, 0xBD], np.float32) / 255
        wt = np.zeros(wl.shape[:2] + (4,), np.uint8)
        wt[..., :3] = ((c0 + (c1 - c0) * wl[..., :3]) * 255 + 0.5).astype(np.uint8)
        wt[..., 3] = 255
        out_tex.append(tex.to_ps2(wt, 1, 1))
        # Trapeze's rope (TrapezeRopeDrawInit: Trapeze.arc TrapezeRope.bti) after it (fx_rope_tex)
        img = decode_bti({k.lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "Trapeze.arc").read_bytes())}["trapezerope.bti"])
        out_tex.append(tex.to_ps2(np.ascontiguousarray(img), 1, 1))
        # MarioFoo::draw3D's FooLine.bti (Mario.arc) after it, through its TEV lerp(C0, C1, TEXA), alpha TEXA (the
        # additive strips carry the A0 x 2): the trail (fx_fooline_tex 0: C0 FF 00 00, C1 FF 40 40) and the braking beam
        # (1: C0 FF 20 20; its quads map U 0..0.5 along them, so the left half). V carries nothing (8 rows)
        fl = decode_bti({k.rsplit("/", 1)[-1].lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "Mario.arc").read_bytes())}["fooline.bti"])
        a = fl[: 8, :, 3:4].astype(np.float32) / 255
        for c0, half in (((255, 0, 0), False), ((255, 32, 32), True)):
            c0 = np.array(c0, np.float32)
            t = np.zeros(a.shape[:2] + (4,), np.uint8)
            t[..., :3] = (c0 + (np.array([255, 64, 64], np.float32) - c0) * a + 0.5).astype(np.uint8)
            t[..., 3] = fl[: 8, :, 3]
            out_tex.append(tex.to_ps2(np.ascontiguousarray(t[:, : t.shape[1] // 2] if half else t), 0, 1))
        # MarineSnow (MarineSnow.arc's MarineSnow.bti) after them (fx_marinesnow_tex): its TEV colour TEXC, alpha
        # A0 x TEXA (A0 in the sprites' colour)
        img = decode_bti({k.rsplit("/", 1)[-1].lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "MarineSnow.arc").read_bytes())}["marinesnow.bti"])
        out_tex.append(tex.to_ps2(np.ascontiguousarray(img), 0, 0))
        # Creeper::init's Stalk.bti (Creeper.arc) after it (fx_creeper_tex): its TEV colour TEXC x RASC, alpha TEXA
        img = decode_bti({k.rsplit("/", 1)[-1].lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "Creeper.arc").read_bytes())}["stalk.bti"])
        out_tex.append(tex.to_ps2(np.ascontiguousarray(img), 0, 0))
        # BigBubbleDrawer (BigBubble.arc) after it (fx_bigbubble_tex 0, 1). Its TEV: colour Rainbow.bti (ST) + C0 E0 x
        # TEXA of Bubble.bti (an I8 env map on the normals), alpha that TEXA, blended. One texture a pass here: 0 the
        # env map as C0 x A, alpha A (blended: E0 A A + dst (1 - A)), 1 the rainbow halved, alpha the env map's mean
        # (added: its share rainbow x A taken at the mean A)
        bb = {k.rsplit("/", 1)[-1].lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "BigBubble.arc").read_bytes())}
        env = decode_bti(bb["bubble.bti"]).astype(np.float32)
        t = np.zeros(env.shape[:2] + (4,), np.uint8)
        t[..., :3] = (env[..., 3:4] * 0xE0 / 255 + 0.5).astype(np.uint8)
        t[..., 3] = env[..., 3].astype(np.uint8)
        out_tex.append(tex.to_ps2(t, 1, 1))
        rb = decode_bti(bb["rainbow.bti"])
        rb = np.asarray(Image.fromarray(rb, "RGBA").resize((rb.shape[1] // 2, rb.shape[0] // 2), Image.Resampling.BOX)).copy()
        rb[..., 3] = int(env[..., 3].mean() + 0.5)
        out_tex.append(tex.to_ps2(rb, 1, 1))
        # OceanRingDrawer::loadMaterial (WaterWave.arc Water.bti) after them (fx_ocean_ring_tex): its stages 0 and 1
        # T0 x T1 / 2 baked with one sample for both scrolled coordinates (the engine adds the frame behind through C1)
        w = decode_bti(ww["water.bti"]).astype(np.float32) / 255
        wt = np.zeros(w.shape[:2] + (4,), np.uint8)
        wt[..., :3] = (w[..., :3] * w[..., :3] / 2 * 255 + 0.5).astype(np.uint8)
        wt[..., 3] = 255
        out_tex.append(tex.to_ps2(wt, 1, 1))
        # SpaceCocoon::init's SpaceCocoon.bti (SpaceCocoon.arc) after it (fx_cocoon_tex): its stalk, TEXC x RASC
        img = decode_bti({k.rsplit("/", 1)[-1].lower(): v for k, v in B.rarc_files((wp / "ObjectData" / "SpaceCocoon.arc").read_bytes())}["spacecocoon.bti"])
        out_tex.append(tex.to_ps2(np.ascontiguousarray(img), 1, 1))
    flr = flare(wp, out_tex)
    head = struct.pack("<IIiI", len(used), len(defs), first, len(autos))
    return head + b"".join(defs) + b"".join(recs) + b"".join(autos) + flr, out_tex


FLARE = ("LensFlare", "GlareGlow", "GlareLine")  # LensFlareRing / Glow / Line's archives (LensFlare.cpp)


def flare(fs, out_tex):
    """LensFlareDirector's three models as flat meshes (their 2D model space: x right, y up, z dropped) after the effects'
    textures: b"FLR1", u32 nmodel; each model u16 nshape, u16 njoint, njoint x {f32 y_end, f32 scale} (LensFlare.bck:
    a joint slides from 0 to y_end along -y and shrinks from scale to 0, linear in the frame 0..99), then each shape
    {u16 tex (PTCL-relative), u16 nvert, u16 ntri, u16 pad, f32 alpha[9] (the BRK's konst alpha at frames end x i / 8),
    f32 btk_turn (texture turn a frame, GlareGlow.btk's stage 0), nvert x {f32 x, y, u, v, joint}, ntri x 3 u16 (padded
    to 4 bytes)}. Two-stage materials (GlareGlow, GlareLine) are baked as their stages' product. ponytail: no TEV beyond that;
    additive, white"""
    import numpy as np
    import geom
    import skin
    import tex
    out = [b"FLR1", struct.pack("<I", 0)]
    n, seen = 0, {}
    for name in FLARE:
        arc = Path(fs) / "ObjectData" / f"{name}.arc"
        if not arc.exists():
            break
        f = {k.lower(): v for k, v in B.rarc_files(arc.read_bytes())}
        b = f[name.lower() + ".bdl"]
        bl = tex.blocks(b)
        js = skin.joints(b, bl)
        drw = skin.draw_entries(b, bl)
        tables = skin.group_tables(b, bl)
        joints = []
        if name.lower() + ".bck" in f:
            import slice as S
            clip = S.anim_clip(f[name.lower() + ".bck"])
            bind = [(j["scale"], j["rot"], j["trans"]) for j in js]
            fmax = struct.unpack_from("<H", clip, 0)[0]
            p0, p1 = skin.clip_pose(clip, 0, bind), skin.clip_pose(clip, fmax, bind)
            joints = [(p1[k][2][1], p0[k][0][0]) for k in range(len(js))]
        brk = f.get(name.lower() + ".brk", b"")
        t = brk.find(b"TRK1")
        end = struct.unpack_from(">H", brk, t + 0x0A)[0] if t >= 0 else 0
        alpha_at = [tex.brk(brk, end * i / 8) for i in range(9)]
        btk = tex.btk(f[name.lower() + ".btk"]) if name.lower() + ".btk" in f else None
        texs = tex.textures(b, bl[b"TEX1"])
        shapes = tex.shape_materials(b, bl[b"INF1"])
        col = []
        geom.model(b, collect=col)
        recs = []
        for pos, tri, info in col:
            mat = shapes.get(info["shape"])
            mt = tex.material_tex(b, bl[b"MAT3"], mat, bl.get(b"TEX1"))
            mname = tex.material_name(b, bl[b"MAT3"], mat)
            get = geom.vtx1_attr(b, bl[b"VTX1"], mt["attr"])
            o, w = info["at"][mt["attr"]]
            stages = tex.material_stages(b, bl[b"MAT3"], mat)
            raw = None
            if len(stages) >= 2:
                # two stages multiplied (GlareGlow: the starburst x the falloff; GlareLine: the streak x its colour
                # ramp), baked in the mesh's own UV space
                uv0 = [get(info["keys"][v][o] if w == 1 else info["keys"][v][o] << 8 | info["keys"][v][o + 1]) for v in sorted(set(tri))]
                lo, hi = np.min(uv0, 0), np.max(uv0, 0)
                raw = (lo, hi)
                g = np.mgrid[0:128, 0:128].astype(np.float64)
                uu = lo[0] + (g[1] + 0.5) / 128 * (hi[0] - lo[0])
                vv = lo[1] + (g[0] + 0.5) / 128 * (hi[1] - lo[1])
                img = np.ones((128, 128, 4), np.float64)
                for txi, m2 in stages[:2]:
                    xt = texs[txi]
                    su_ = m2[0][0] * uu + m2[0][1] * vv + m2[0][2] if m2 else uu
                    sv_ = m2[1][0] * uu + m2[1][1] * vv + m2[1][2] if m2 else vv
                    def wrap(c, mode):
                        return np.clip(c, 0, 1) if mode == 0 else c % 1.0 if mode == 1 else 1 - np.abs((c % 2.0) - 1)
                    sx_ = (wrap(su_, xt["wrap_s"]) * (xt["w"] - 1) + 0.5).astype(int)
                    sy_ = (wrap(sv_, xt["wrap_t"]) * (xt["h"] - 1) + 0.5).astype(int)
                    img *= xt["rgba"][sy_, sx_].astype(np.float64) / 255
                x = dict(rgba=(img * 255 + 0.5).astype(np.uint8), wrap_s=0, wrap_t=0)
                key = (name, "baked", mat)
            else:
                x = texs[mt["tex"]]
                key = (name, mt["tex"])
            t2 = tex.to_ps2(x["rgba"], x["wrap_s"], x["wrap_t"], True)
            if key not in seen:
                seen[key] = len(out_tex)
                out_tex.append(t2)
            ti = seen[key]
            tab = tables.get((info["shape"], info["group"]), [])
            at0 = info["at"].get(0)
            used = sorted(set(tri))
            remap = {v: i for i, v in enumerate(used)}
            vs = []
            for v in used:
                k = info["keys"][v]
                su, sv = get(k[o] if w == 1 else k[o] << 8 | k[o + 1])
                if raw is not None:  # the baked product's own space
                    su, sv = (su - raw[0][0]) / (raw[1][0] - raw[0][0]), (sv - raw[0][1]) / (raw[1][1] - raw[0][1])
                elif mt["mtx"]:
                    (a0, a1, a2), (b0, b1, b2) = mt["mtx"]
                    su, sv = a0 * su + a1 * sv + a2, b0 * su + b1 * sv + b2
                j = drw[tab[min(k[at0[0]] // 3, len(tab) - 1)]][0] if tab and at0 else 0
                vs.append(struct.pack("<5f", pos[3 * v], pos[3 * v + 1], su * t2["u_scale"], sv * t2["v_scale"], float(j)))
            al = [a.get(mname, {}).get("konst", {}).get(0, [1, 1, 1, 1])[3] for a in alpha_at]
            turn = 0.0
            if btk:
                for m_, slot, _c, tr in btk["mats"]:
                    if m_ == mname and slot == 0 and tr[2][0] == 2:
                        turn = tr[2][2][5] / tr[2][2][4] * np.pi / 180  # degrees at the last key / its frame
            idx = b"".join(struct.pack("<3H", *(remap[v] for v in tri[i:i + 3])) for i in range(0, len(tri), 3))
            idx += b"\0" * (-len(idx) % 4)
            recs.append(struct.pack("<4H9ff", ti, len(vs), len(tri) // 3, 0, *al, turn) + b"".join(vs) + idx)
        out.append(struct.pack("<HH", len(recs), len(joints)) + b"".join(struct.pack("<2f", *jt) for jt in joints) + b"".join(recs))
        n += 1
    out[1] = struct.pack("<I", n)
    return b"".join(out)


# classes whose emitEffect calls game.c makes by name (fx_named), besides the skinned ones (their joints: -1)
NAMED = ("LavaHomeFloaterB", "LavaFloatingStepA", "LavaFloatingStepB", "LavaFloatingStepC", "LavaFloatingStepD", "FloaterOtakingFloaterA", "IceVolcanoFloaterA", "IceVolcanoFloaterB", "OceanPierFloaterA", "OceanHexagonFloater", "PhantomShipBoxFloaterA", "PhantomShipBoxFloaterB", "PhantomShipBoxFloaterC", "IceMountainFloaterA",  # the floaters' LavaBubble / Ripple (statics.inc st_float)
         "DharmaSamboParts", "Kiraira", "BreakableFixation", "TeresaMansionCandlestand", "CandlestandIceVolcano", "EarthenPipe", "OceanFloaterTypeU", "SurfRay", "ClipAreaDropLaser", "KillerGunnerSingle", "SpinningBox", "FlexibleSandPlanetPartsA", "MagnumKiller", "TripodBoss", "TripodBossCore", "ItemBubble", "DinoPackunBall", "DinoPackunTailBall", "DinoPackunFireBall", "DinoPackunTrackFire", "MarblePlanet", "MarblePlanetCore", "Mario", "Dossun", "Onimasu", "LavaStrangeRock",
         "LavaStrangeRockL", "LavaStrangeRockTable", "MogucchiHill", "PalmIsland", "KabokuriFire", "LotusLeaf", "ElectricBall",
         "MorphItemObj", "WaterColumn", "PhantomTorch", "PhantomBonfire", "ShockWaveGenerator", "DriftWood", "BossKameckBeam", "BossKameckFireBall",
         "ShootingStar", "SandCapsulePressGround", "SandUpDownColumnAEffect", "SandUpDownKGBaseEffect", "SandUpDownTowerTopEffect", "UFOSandObstacleAEffect", "UFOSandObstacleBEffect", "UFOSandObstacleCEffect", "AirBubble", "PackunFlower", "Bush", "Coin", "StarPiece", "FireBarBall", "KoopaJrShipCannonShell", "IronCannonLauncherPoint", "TreasureSpot", "CoinFlower", "CocoNut", "SpiderThreadAttachPoint", "TombSpider", "TombSpiderGland", "TombSpiderPlanet", "BigBubble", "MeteorStrike", "KoopaPlateDamage", "KoopaPlateCoin", "KoopaPlate", "IceManIce", "FallingSmallRock", "SubmarineSteam", "SubmarineVolcano", "PoltaRock", "PoltaGroundRock", "DodoryuHill", "Fluff", "FluffWind", "Fountain", "SpringJetWater", "LargeChain", "BombBirdBomb", "Bell", "HeavenlyBeachTimerStepA", "HeavenlyBeachTimerStepB", "WaterRoad", "LavaProminenceTriple", "LavaProminenceEnvironment", "KinokoOneUp", "BenefitItemObj")  # (KinokoOneUp / BenefitItemObj: BenefitItemObj::runEfx, game.c bi_fx)  # (WaterColumn: MarioActor::emitEffectWaterColumn)  # MorphItemObjNeo's effect group (initEffectKeeper "MorphItemObj")
NAMED += ("MechaKoopaPartsHead",)  # its Explosion effects (statics.inc st_mkhead; its own line: the tuple above is edited by many)
NAMED += ("AstroDomeEntrance",)  # AstroMapObj's Open and KitchenSmoke (setupEffect(_CC): the object name's rows; game.c update_doors)
NAMED += ("",)  # the common rows (no GroupName): PointerTouch, WalkerStateBindStarPointer's addEffect where the class has no Touch (game.c b2p_core)
NAMED += ("AstroCountDownPlate",)  # its Light (game.c update_astro_objs)
NAMED += ("MiniatureGalaxyUnknown", "MiniatureGalaxyUnknownKoopa", "MiniHatenaGalaxy", "MiniKoopaGalaxy")  # MiniatureGalaxy's parts: Select, MiniatureGalaxyNewOpen(Sign), EyeLight (game.c dm_galaxy_update)
NAMED_ONLY = {"": ("PointerTouch",), "TeresaMansionCandlestand": ("Extinguish02",), "CandlestandIceVolcano": ("Extinguish",),  # Candlestand::emitEffectExtinguishFire / exeFlicker (game.c update_candles)
              "Mario": ("SpinLight", "SpinLightBurst", "DieBuryBody", "DieBuryHand", "DieDeathMudBody", "DieDeathMudHand", "Invincible", "Ice", "Metamorphosis", "MetamorphosisEnd", "GetAgain", "WaterBound",
                        "SkateL", "SkateR", "IceJumpLand", "IceMarioSpinLight", "FooMarioHandGlowL", "FooMarioHandGlowR",
                        "FooMarioBrakeLampL", "FooMarioBrakeLampR", "FooMarioEndL", "FooMarioEndR",
                        "ElectricDamage", "FireDamageSmoke", "BlueFireDamageSmoke", "WallHit",
                        "SwimSpinLight", "SwimWaitRipple", "DiveBubble", "WaterColumnS", "SurfaceWave", "BodyBubble",
                        "MouthBubble", "SeaSmoke", "SpinRing", "StepOn", "BarrierBound", "AirRecover",
                        # cMaterialEffectTable's rows (属性尻ドロップ / ハチ風 / スピン / ステージイン) and 水波紋
                        "HipDropSand", "HipDropSnow", "Hovering", "HoveringWater", "WaterSpin", "FlowerSpin", "SandSpin",
                        "SnowSpin", "StageStartGroundSmoke", "StageStartGroundSand", "WaterRipple",
                        # decide(Squat)WalkAnimation: 水はね右 / 左 / 右弱 / 左弱
                        "WaterSplashRight", "WaterSplashLeft", "WaterSplashSRight", "WaterSplashSLeft", "SlipUp",
                        "SpaceCocoonBlur", "PunchHit",
                        # Mario::doSpinWallEffect 壁スパーク, MarioRecovery 引き戻し泡 / 引き戻し泡破裂 (MarioEffect.cpp setEffectName)
                        "WallSpark", "BringBubble", "BringBubbleBreak"),
              "Bush": ("HintShakeLeaf",),  # PlantGroup::emitHintEffect (initEffectKeeper "Bush")
              "Coin": ("LavaFall",),  # Coin::exeMove on a DamageFire ground (game.c update_pops)
              "StarPiece": ("StarPieceFlyingBlur", "StarPieceGetBlur")}  # SlingShooter::tryRelease  # 無敵中 アイス中 変身 変身解除 アイテム再ゲット  # of a big group only the rows the engine plays
# MarioActor::initEffect's registerEffect groups: a particle by its own name (not an AutoEffectList row) on a host
# matrix, as fx_named rows (group, particle, joint: its getRealMtx host, "" the actor)
REGISTERED = {"Mario": (("雪煙レベル", "CrestGetFlyC", "FootR"),),
              "TamakoroTutorial": (("hitmarknormal", "HitMarkNormal", None),),  # TamakoroTutorial::init: addEffectHitNormal
              "Bell": (("starwandhitmark", "StarWandHitMark", None),),  # MagicBell::init: addEffect StarWandHitMark (statics.inc st_bell_ring)
              **{c: (("hitmarknormal", "HitMarkNormal", None),) for c in ("Gesso", "BasaBasa", "BasaBasaIce", "Metbo", "PackunPetit", "Kanina",
                 "KaninaRed", "Jellyfish", "JellyfishElectric", "NokonokoLand", "BossKameck", "StinkBugSmall", "StinkBugParent",
                 "NeedlePlant", "NeedlePlantFly", "Shellfish", "ShellfishCoin", "ShellfishYellowChip")},  # their init's addEffectHitNormal (game.c w_hit_mark, hit_mark_between, bk_*)
              # SlingShooter::init: addEffectHitNormal, addEffect InvalidHitMark (game.c sls_fx_hit)
              "SpiderThreadAttachPoint": (("hitmarknormal", "HitMarkNormal", None), ("invalidhitmark", "InvalidHitMark", None)),
              # addEffectHitNormal(this, "Hit"): KoopaBattleMap(Coin / Damage)Plate, KoopaFireStairs (koopa.inc)
              **{c: (("hit", "HitMarkNormal", None),) for c in ("KoopaPlate", "KoopaPlateCoin", "KoopaPlateDamage", "KoopaFireStairs")}}
# and its animation rows for these clips (game.c draw_skin: Mario's clips as "mario/<clip>")
NAMED_ANIMS = {"Mario": ("spaceflystart", "spaceflyloop", "spaceflyend", "spaceflyshort", "spaceflyshortstart",
                         "landscenariostart", "powerstarget", "sleep", "sleeplie", "spinlow", "foospin", "skatel", "skater",
                         "icespinair", "iceskatespin")}


def anim_effects(fs, auto, add_def):
    """EffectKeeper's AutoEffectList rows of the skinned placed classes (slice.py SKINNED_OBJ) and NAMED: each
    {char class[24], char clip[24], u16 start, u16 end, u16 effect (FxDef index, added after FX's), s16 joint (the
    model's JNT1 index, -1 its base), f32 offset[3] (joint space), f32 scale}. Animation-driven rows (AnimName set):
    clip its lower-case clip ("<class>/<clip>"), start its StartFrame, end 0xFFFF (one shot at start) or its EndFrame
    (kept from start to end). The others (emitEffect by name: fx_named): clip their UniqueName in lower case, start
    0xFFFF. ponytail: no PrmColor / EnvColor, no Follow (a one-shot stays where it was emitted)."""
    import slice as S
    import skin
    import tex
    col = lambda c: B.bcsv_column(auto, c)
    g, u, e, an, jn = col("GroupName"), col("UniqueName"), col("EffectName"), col("AnimName"), col("JointName")
    num = lambda c: S.float_column(auto, c) or [0.0] * len(g)
    ox, oy, oz, sv = num("OffsetX"), num("OffsetY"), num("OffsetZ"), num("ScaleValue")
    st, en = B.bcsv_column(auto, "StartFrame"), B.bcsv_column(auto, "EndFrame")
    out, def_of, joints_of = [], {}, {}
    for c in tuple(S.SKINNED_OBJ) + NAMED:
        arcname = S.ANIM_ARC.get(c, c)
        if c not in joints_of:
            arc = Path(fs) / "ObjectData" / f"{arcname}.arc"
            names_ = []
            if arc.exists():
                mb = next((v for k, v in B.rarc_files(arc.read_bytes()) if k.lower().endswith((".bdl", ".bmd"))), None)
                if mb:
                    names_ = [j["name"] for j in skin.joints(mb, tex.blocks(mb))]
            joints_of[c] = names_
        for i in range(len(g)):
            if g[i] not in (c, arcname) or not e[i]:
                continue
            if c in NAMED_ONLY and (not any(x in NAMED_ANIMS.get(c, ()) for x in an[i].lower().split()) if an[i]
                                    else u[i] not in NAMED_ONLY[c]):
                continue
            if e[i] not in def_of:
                def_of[e[i]] = add_def(e[i])
            j = joints_of[c].index(jn[i]) if jn[i] in joints_of[c] else -1
            if not an[i]:  # emitEffect(<UniqueName>)
                out.append(struct.pack("<24s24sHHHh4f", c.lower().encode()[:23], u[i].lower().encode()[:23], 0xFFFF,
                                       0xFFFF, def_of[e[i]], j, ox[i], oy[i], oz[i], sv[i] or 1.0))
                continue
            end = 0xFFFF if en[i] in (None, -1, 0xFFFFFFFF) or en[i] >= 0xFFFF else en[i]
            for clip in an[i].lower().split():  # "Eat2 Excite2 Joy2": each of them
                kc, _, kk = S.clip_key(c, clip).partition("/")  # (its ANIM key: a long one shortened)
                out.append(struct.pack("<24s24sHHHh4f", kc.encode()[:23], kk.encode()[:23],
                                       min(int(st[i] or 0), 0xFFFE), end, def_of[e[i]], j, ox[i], oy[i], oz[i], sv[i] or 1.0))
    for c, rows in REGISTERED.items():
        for name, eff, jname in rows:
            if eff not in def_of:
                def_of[eff] = add_def(eff)
            j = joints_of[c].index(jname) if jname in joints_of.get(c, ()) else -1
            out.append(struct.pack("<24s24sHHHh4f", c.lower().encode()[:23], name.encode()[:23], 0xFFFF, 0xFFFF,
                                   def_of[eff], j, 0.0, 0.0, 0.0, 1.0))
    return out


def header(path):
    """engine/src/fx_tab.h: FX_* ids in FX order."""
    ids = [f"FX_{(g + '_' + u).upper()}" for g, u in FX if u is not None]
    amb = ", ".join(f'"{n}"' for n in AMBIENT)
    Path(path).write_text("/* written by tools/jpa.py --header: effect ids (tools/jpa.py FX) */\n"
                          "enum { " + ", ".join(ids) + ", FX_AMBIENT_FIRST };\n"
                          f"#define FX_AMBIENT_N {len(AMBIENT)}\n"
                          "#define FX_COUNT (FX_AMBIENT_FIRST + FX_AMBIENT_N)\n"
                          f"static const char *const fx_ambient[FX_AMBIENT_N] = {{{amb}}};\n", newline="\n")


def selftest():
    bem = bytearray(0x7C)
    bem[0:4] = b"BEM1"
    struct.pack_into(">II", bem, 4, 0x7C, 0x0100)
    struct.pack_into(">f", bem, 0x4C, 2.5)
    struct.pack_into(">hhhHH", bem, 0x6E, 30, 0, 20, 50, 0)
    j = b"JPAC2-10" + struct.pack(">HHI", 1, 0, 0x10 + 8 + len(bem)) + struct.pack(">HHBBBx", 7, 1, 0, 0, 0) + bem
    res, texs = read_jpc(j)
    d = describe(res[7])["bem"]
    assert d["rate"] == 2.5 and d["vol"] == 1 and d["life"] == 20 and d["max_frame"] == 30 and texs == []
    import numpy as np
    t = np.zeros((1, 2, 4), np.uint8)
    t[0, 1] = 255  # texel 0 black, texel 1 white
    bsp = dict(flags=3 << 15, prm=(255, 0, 0, 255), env=(0, 0, 255, 255))  # mode 3: lerp(env, prm, T)
    out, vprm = bake_texture(t, bsp)
    assert out[0, 0, :3].tolist() == [0, 0, 255] and out[0, 1, :3].tolist() == [255, 0, 0] and not vprm
    assert bake_texture(t, dict(flags=1 << 15, prm=(1, 2, 3, 4), env=(0, 0, 0, 0)))[1]  # mode 1: prm in vertices
    bti = bytes(6) + bytes([2, 0])  # S mirror, T clamp
    m = tile_texture(t, bti, dict(flags=1 << 25 | 1 << 26))
    assert m.shape == (2, 4, 4) and m[0, :, 0].tolist() == [0, 255, 255, 0] and m[1].tolist() == m[0].tolist()
    print("selftest ok")


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        selftest()
    elif sys.argv[1] == "--header":
        header(sys.argv[2])
    elif sys.argv[1] == "--pack":
        payload, tx = pack(sys.argv[2])
        print(len(payload), "B,", struct.unpack_from("<II", payload)[0], "resources,", len(tx), "textures",
              [(t["w"], t["h"]) for t in tx])
    else:
        res, texs, names, _ = load(sys.argv[1])
        for e in sys.argv[2:]:
            for i in effect_ids(names, e):
                d = describe(res[i])
                print(e, i, {k: v for k, v in d.items()}, [texs[t][0] for t in d.get("tdb", [])])
