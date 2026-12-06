/* statics.inc: placed classes the port drew still, after Petari (#included by game.c; st_*). st_update from
 * game_update, st_draw from game_draw's world pass. */

/* ---- Flag.cpp after Petari (Flag, FlagKoopaA / B, FlagRaceA, FlagKoopaCastle, FlagPeachCastleA / B / C,
 * FlagTamakoro): a cloth of nv x nu SwingRopePoints hung from nv fix points up its pole (arg1 mStickLength along its
 * up, mPointIntervalV apart), each row a chain of nu points mPointIntervalU apart. Each frame (movement): SE_OJ_FLAG
 * every 36..65 frames (but FlagPeachCastleA / FlagRaceA), mWavePhase += 5, updateFlag: gravity (LiveActor's mGravity:
 * Flag never calculates its own, (0, -1, 0)) x mGravityScale and a side wind |sin(phase + 10 u + 10 v)| x
 * mWindAccelRate + mWindAccelMin along its Z on every point; random wind (a vertical flag: one random point every 0..1
 * frames, else every row's first point), the rows' columns restricted to mPointIntervalV (with the point above's
 * velocity), the rows to mPointIntervalU from the fix point, updatePos with the column's friction, the light colour
 * by the point's up on its front. Drawn (DrawType_Flag) as strips with <name>.bti (slice.py TEX_ONLY) x the vertex
 * colours, blended, and its green stick (5 x 2 off along world X / Z) when mStickLength > 0. Clipped by its sphere
 * (FlagKoopaCastle 800 at 500 up; with a stick stick / 2 + 300 at its middle; else LiveActor's 300 about it, far
 * 10000): no movement, not drawn. ponytail: the stick taken as the texture's (0, 0) texel x its green (the GS
 * modulates one texture a draw: a texel of the cloth's); no fog (GX_FOG_NONE: the port has none either);
 * FlagSurfing (OceanRingPipe's createMapFlag) is not made here */
#define ST_FLAG_MAX 64
#define ST_FLAG_PTS 2560
typedef struct { V3 pos, vel, up; } StFlagPt;
typedef struct {
    int row, nu, nv, vert, nosnd, wait, se, clip;
    float iu, iv, stick, phase, grav, fmin, fmax, wrate, wmin, rmin, rmax, lmin;
    V3 pos, up, side, front, ccen;
    float crad, cfar;
    u16 tex;
    StFlagPt *p;      /* nv x nu: p[v * nu + u] */
    V3 fix[10];
    u8 col[10 * 10]; /* mColors of the points (the fix points' stay white) */
} StFlag;
static StFlag *st_flags;      /* [st_flag_cap] */
static StFlagPt *st_flag_pts; /* [st_flag_pts_cap]: both from the arena (st_flag_alloc) */
static int st_flag_cap, st_flag_pts_cap;
static int st_nflags;
static const Scene *st_flag_sc;
static int st_flag_class(const char *n)
{
    static const char *const k[] = {"Flag", "FlagKoopaA", "FlagKoopaB", "FlagRaceA", "FlagKoopaCastle", "FlagPeachCastleA",
                                    "FlagPeachCastleB", "FlagPeachCastleC", "FlagTamakoro"};
    for (u32 i = 0; i < sizeof k / sizeof *k; i++) if (!strcmp(n, k[i])) return 1;
    return 0;
}
/* from game_init (st_flag_init waits for the first update: the zones' models; an allocation there a zone swap would
 * release): a StFlag a placed Flag, at most ST_FLAG_MAX, and their points, 10 x 10 each at most, ST_FLAG_PTS in all */
static void st_flag_alloc(void)
{
    int n = 0;
    for (u32 i = 0; i < sc->nobjs; i++) n += st_flag_class(sc->types + 32 * sc->objs[i].type);
    st_flag_cap = n < ST_FLAG_MAX ? n : ST_FLAG_MAX;
    st_flag_pts_cap = n * 100 < ST_FLAG_PTS ? n * 100 : ST_FLAG_PTS;
    st_flags = n ? mem_alloc(MEM_OBJECTS, (u32)st_flag_cap * sizeof *st_flags) : NULL;
    st_flag_pts = n ? mem_alloc(MEM_OBJECTS, (u32)st_flag_pts_cap * sizeof *st_flag_pts) : NULL;
}
static void st_flag_init(void) /* Flag::init + appear, every placed Flag of the scene */
{
    st_flag_sc = sc; st_nflags = 0;
    int used = 0;
    for (u32 i = 0; i < sc->nobjs; i++) {
        const Row *r = &sc->objs[i];
        const char *n = sc->types + 32 * r->type;
        if (!st_flag_class(n)) continue;
        const Model *md = scene_model(sc, n);
        if (!md || !md->vu_ngroups || st_nflags == st_flag_cap) continue;
        StFlag *f = &st_flags[st_nflags];
        memset(f, 0, sizeof *f);
        f->row = (int)i; f->tex = md->vu[0].tex;
        f->nv = 10; f->nu = 10; f->iu = 40.0f; f->iv = 40.0f; /* sDefaultPointIntervalU / V */
        f->grav = 0.1f; f->fmin = 0.6f; f->fmax = 1.0f; f->wrate = 10.0f; f->wmin = 0.1f; f->rmin = 1.0f; f->rmax = 4.0f;
        f->lmin = 120.0f; /* sLightColorMinFar */
        f->stick = r->arg[1] != -1 ? (float)r->arg[1] : 0.0f; /* getJMapInfoArg1NoInit */
        if (!strcmp(n, "FlagKoopaCastle")) { f->iu = 1000.0f / f->nu; f->iv = 500.0f / (f->nv - 1); }
        else if (!strcmp(n, "FlagKoopaA")) { f->iu = 450.0f / f->nu; f->iv = 275.0f / (f->nv - 1); }
        else if (!strcmp(n, "FlagKoopaB")) { f->iu = 450.0f / f->nu; f->iv = 112.5f / (f->nv - 1); }
        else if (!strcmp(n, "FlagPeachCastleA")) {
            f->nv = 5; f->nu = 6; f->iu = 170.0f / f->nu; f->iv = 145.0f / (f->nv - 1);
            f->vert = 1; f->grav = 0.5f; f->fmin = 0.85f; f->fmax = 1.0f; f->wrate = 0.0f; f->wmin = 0.01f;
            f->rmin = 0.5f; f->rmax = 1.5f; f->nosnd = 1; /* (mAlphaDistanceNear / Far: mUseAlpha is FlagSurfing's) */
        } else if (!strcmp(n, "FlagPeachCastleB") || !strcmp(n, "FlagPeachCastleC")) {
            f->nv = 5; f->nu = 5; f->iu = 500.0f / f->nu; f->iv = 400.0f / (f->nv - 1);
        } else if (!strcmp(n, "FlagRaceA")) f->nosnd = 1;
        if (used + f->nu * f->nv > st_flag_pts_cap) { printf("flag %u: no room for its points%c", i, 10); continue; } /* ponytail: ST_FLAG_PTS a scene */
        f->p = &st_flag_pts[used]; used += f->nu * f->nv;
        float m[16], one[3] = {1, 1, 1};
        mat_translate_rot_scale(m, r->pos, r->rot, one);
        f->pos = row_pos(r); f->up = v3(m[4], m[5], m[6]); f->side = v3(m[8], m[9], m[10]); /* calcActorAxis(&front, &mUp, &mSide) */
        for (int v = 0; v < f->nv; v++) {
            f->fix[v] = vadd(f->pos, vmul(f->up, f->stick + f->iv * ((f->nv - 1) - v)));
            for (int u = 0; u < f->nu; u++) {
                StFlagPt *q = &f->p[v * f->nu + u];
                q->vel = v3(0, 0, 0); q->up = v3(0, 1, 0);
                q->pos = f->fix[v]; /* appear: setPosAndAxis(mFixPoints[v].mPos) (over the init's place, mGravity x
                                     * mPointIntervalU (u + 1) below it for a vertical flag) */
            }
        }
        memset(f->col, 0xFF, sizeof f->col);
        if (!strcmp(n, "FlagKoopaCastle")) { f->ccen = vadd(vmul(f->up, 500.0f), f->pos); f->crad = 500.0f + 300.0f; }
        else if (f->stick > 0.0f) { f->ccen = vadd(vmul(f->up, f->stick * 0.5f), f->pos); f->crad = f->stick / 2 + 300.0f; }
        else { f->ccen = f->pos; f->crad = 300.0f; } /* LiveActor's ClippingActorInfo */
        f->cfar = 10000.0f;
        se_start(SE_OJ_FLAG_APPEAR, &f->pos.x); /* appear */
        st_nflags++;
    }
    if (st_nflags) printf("flags: %d (%d points)%c", st_nflags, used, 10);
}
static float st_rnd(float a, float b) { return mr_random_f(a, b); } /* MR::getRandom(f32, f32) */
static int st_rndi(int a, int b) { return mr_random_i(a, b); } /* MR::getRandom(s32, s32) */
static int st_restrict(StFlagPt *q, V3 anchor, float len, const V3 *vel) /* SwingRopePoint::restrict */
{
    V3 d = vsub(vadd(q->pos, q->vel), anchor);
    if (vel) d = vsub(d, *vel);
    V3 n;
    if (vlen(d) < 1e-6f) n = vmul(q->up, -1.0f);
    else { n = vnorm(d); q->up = vmul(n, -1.0f); }
    if (vdot(d, d) >= len * len) { q->vel = vsub(q->vel, vsub(d, vmul(n, len))); return 1; }
    return 0;
}
static void st_flag_update(StFlag *f) /* Flag::movement, updateFlag */
{
    if (!f->nosnd) {
        if (f->se <= 0) { se_start(SE_OJ_FLAG, &f->pos.x); f->se = st_rndi(36, 66); }
        else f->se--;
    }
    f->phase += 5.0f; /* sWindTimeSpeed */
    f->front = vcross(f->side, f->up);
    f->front = vlen(f->front) < 1e-6f ? f->side : vnorm(f->front);
    V3 eye, watch, cup; float fovy;
    camera_pose(&eye, &watch, &cup, &fovy);
    float cd = vlen(vsub(f->pos, eye));
    if (cd < 500.0f) f->lmin = 200.0f; /* sLightDistanceNear: sLightColorMinNear */
    else if (cd >= 1000.0f) f->lmin = 120.0f;
    else { float d = (cd - 500.0f) / 500.0f; f->lmin = d * 120.0f + (1.0f - d) * 200.0f; }
    V3 g = vmul(v3(0, -1, 0), f->grav);
    for (int v = 0; v < f->nv; v++)
        for (int u = 0; u < f->nu; u++) {
            StFlagPt *q = &f->p[v * f->nu + u];
            q->vel = vadd(q->vel, g);
            float w = fabsf(sinf((f->phase + 10.0f * u + 10.0f * v) * 0.017453292f)); /* sWindPosRateU / V */
            q->vel = vadd(q->vel, vmul(f->side, f->wmin + w * f->wrate));
        }
    if (f->vert) {
        if (f->wait <= 0) {
            int pv = st_rndi(0, f->nv), pu = st_rndi(0, f->nu);
            V3 w = v3(st_rnd(-1.0f, 1.0f), 0.0f, st_rnd(-1.0f, 1.0f));
            w = vtangent(w, f->up); /* vecKillElement */
            w = vmul(w, st_rnd(f->rmin, f->rmax));
            f->p[pv * f->nu + pu].vel = vadd(f->p[pv * f->nu + pu].vel, w);
            f->wait = st_rndi(0, 2); /* sRandomWaitTimeMin / Max */
        } else f->wait--;
    } else
        for (int v = 0; v < f->nv; v++) {
            V3 w = vmul(v3(st_rnd(-1.0f, 1.0f), 0.0f, st_rnd(-1.0f, 1.0f)), st_rnd(f->rmin, f->rmax));
            f->p[v * f->nu].vel = vadd(f->p[v * f->nu].vel, w);
        }
    for (int u = 0; u < f->nu; u++) { /* restrict in the horizontal direction */
        V3 a = f->p[u].pos, av = f->p[u].vel;
        for (int v = 1; v < f->nv; v++) {
            StFlagPt *q = &f->p[v * f->nu + u];
            st_restrict(q, a, f->iv, &av);
            a = q->pos; av = q->vel;
        }
    }
    for (int v = 0; v < f->nv; v++) { /* and in the vertical one */
        V3 a = f->fix[v];
        for (int u = 0; u < f->nu; u++) { StFlagPt *q = &f->p[v * f->nu + u]; st_restrict(q, a, f->iu, NULL); a = q->pos; }
    }
    for (int u = 0; u < f->nu; u++) {
        float fr = f->fmin + (1.0f - (float)u / (float)(f->nu - 1)) * (f->fmax - f->fmin);
        for (int v = 0; v < f->nv; v++) {
            StFlagPt *q = &f->p[v * f->nu + u];
            q->pos = vadd(q->pos, q->vel); q->vel = vmul(q->vel, fr); /* updatePos */
            float lc = 255.0f * ((vdot(q->up, f->front) + 1.0f) / 1.5f); /* sLightBorderMin -1, Max 0.5 */
            lc = lc < f->lmin ? f->lmin : lc > 255.0f ? 255.0f : lc;
            f->col[v * f->nu + u] = (u8)lc;
        }
    }
}
static void st_flags_update(void)
{
    if (st_flag_sc != sc) st_flag_init();
    for (int k = 0; k < st_nflags; k++) {
        StFlag *f = &st_flags[k];
        f->clip = !row_shown(f->row) || render_clip_judge(&f->ccen.x, f->crad, f->cfar);
        if (!f->clip) st_flag_update(f);
    }
}
static u32 st_grey(int c) { u32 k = (u32)(c * 128 + 127) / 255; return 0x80000000u | k << 16 | k << 8 | k; } /* 0..255 -> GS 0..0x80 */
static void st_flags_draw(void)
{
    static float pos[10 * 11][3], uv[10 * 11][2];
    static u32 col[10 * 11];
    static u16 idx[9 * 10 * 6];
    for (int k = 0; k < st_nflags; k++) {
        StFlag *f = &st_flags[k];
        if (f->clip) continue;
        int w = f->nu + 1, nt = 0;
        for (int v = 0; v < f->nv; v++) {
            float tv = (float)v / (float)(f->nv - 1);
            for (int c = 0; c < w; c++) {
                int i = v * w + c;
                V3 p = c ? f->p[v * f->nu + c - 1].pos : f->fix[v];
                pos[i][0] = p.x; pos[i][1] = p.y; pos[i][2] = p.z;
                uv[i][0] = (float)c / (float)f->nu; uv[i][1] = tv; /* mTexST */
                col[i] = st_grey(c ? f->col[v * f->nu + c - 1] : 255);
            }
        }
        for (int v = 0; v + 1 < f->nv; v++)
            for (int c = 0; c + 1 < w; c++) {
                u16 a = (u16)(v * w + c), b = (u16)((v + 1) * w + c);
                idx[nt * 3] = b; idx[nt * 3 + 1] = a; idx[nt * 3 + 2] = (u16)(b + 1); nt++;
                idx[nt * 3] = a; idx[nt * 3 + 1] = (u16)(b + 1); idx[nt * 3 + 2] = (u16)(a + 1); nt++;
            }
        render_mesh_vc((const float (*)[3])pos, (const float (*)[2])uv, col, f->nv * w, idx, nt, f->tex, 3);
        if (f->stick > 0.0f) { /* the stick: sStickColors, 8 vertices up its length */
            static const float sc2[4][2] = {{1.0f, 0.0f}, {0.0f, 1.0f}, {-1.0f, 0.0f}, {1.0f, 0.0f}};
            static const u8 green[4] = {0xC8, 0xDC, 0xB4, 0xC8};
            float len = f->stick + f->iv * (f->nv - 1);
            int nv = 0; nt = 0;
            for (int j = 0; j < 4; j++) {
                V3 o = v3(sc2[j][0] * 5.0f * 2.0f, 0.0f, sc2[j][1] * 5.0f * 2.0f); /* v1 + v2, sStickWidth each */
                V3 a = vadd(vadd(vmul(f->up, len), o), f->pos), b = vadd(f->pos, o);
                u32 c = 0x80000000u | (u32)(green[j] * 128 / 255) << 8;
                pos[nv][0] = a.x; pos[nv][1] = a.y; pos[nv][2] = a.z; uv[nv][0] = uv[nv][1] = 0.0f; col[nv++] = c;
                pos[nv][0] = b.x; pos[nv][1] = b.y; pos[nv][2] = b.z; uv[nv][0] = uv[nv][1] = 0.0f; col[nv++] = c;
            }
            for (int s = 0; s + 2 < nv; s++) { idx[nt * 3] = (u16)s; idx[nt * 3 + 1] = (u16)(s + 1); idx[nt * 3 + 2] = (u16)(s + 2); nt++; }
            render_mesh_vc((const float (*)[3])pos, (const float (*)[2])uv, col, nv, idx, nt, f->tex, 3);
        }
    }
}

#ifdef ST_FLAG_TEST /* plain build XF=-DST_FLAG_TEST=k: from frame 60 the camera looks at flag k from its front */
static void st_flag_test(void)
{
    if (!st_nflags || game_frame < 60) return;
    StFlag *f = &st_flags[ST_FLAG_TEST % st_nflags];
    V3 front = vlen(f->front) > 0.5f ? f->front : vnorm(vcross(f->side, f->up));
    V3 c = vadd(f->fix[f->nv / 2], vmul(f->side, 0.0f));
    camera_set_override(1, vadd(vadd(c, vmul(front, f->iu * f->nu * 2.5f + 300.0f)), vmul(f->side, f->iu * f->nu * 0.5f)), c, f->up, 45.0f);
    if (game_frame % 120 == 60) {
        const StFlagPt *q = &f->p[f->nv * f->nu - 1];
        printf("flag test f %u: flag %d row %d clip %d, last point (%d %d %d), colour %d%c", game_frame, ST_FLAG_TEST % st_nflags, f->row,
               f->clip, (int)q->pos.x, (int)q->pos.y, (int)q->pos.z, f->col[f->nv * f->nu - 1], 10);
    }
}
#endif
/* ---- MapObj classes by placed type: their per-row state (StSt, kept across rebinds) ---- */
enum { ST_NONE = 1, ST_MARBLE, ST_HDSTEP, ST_TURTLE, ST_SWFLOAT, ST_TWALL, ST_MIRRORMODEL, ST_MIRROR, ST_UFOKC, ST_SHELLTOWER, ST_DOMEGALAXY, ST_STILL, ST_SURP, ST_LAVABALL, ST_TMWALL, ST_MANHOLE, ST_CHAIN, ST_BIGCOL, ST_FLEX, ST_TEXSW, ST_TRIPROP, ST_WTOWER, ST_TIMER, ST_WCC, ST_CFSTEP, ST_IASTONE, ST_FLOATERU, ST_QRARROW, ST_SCPRESS, ST_CCM }; enum { FU_WAIT = 1, FU_MOVE, FU_DONE }; /* st_floater nerves */
enum { ST_QBOX = 100 }; /* QuestionBoxGalleryObj (its own line: the list above is edited by every new class) */
/* Placed classes whose Petari behaviour is the model drawn with its animations and collision (the engine's generic
 * instance does that): LavaGalaxyParts.cpp (LavaShellTowerStep, LavaStepA / B / C: startBtk / Brk / Bpk / Btp of its
 * name, collision, clipping; ponytail: the steps' DLMakerProjmapEffectMtxSetter lava glow is baked at slice time and
 * LodCtrlPlanet's low models are the zones' low packs), GlaringLight (TeresaRoomGlaringLight: SimpleMapObj in
 * DrawBufferType_GlaringLight; ponytail: drawn with the map objects, not in that buffer's order), CoconutTree.cpp (its
 * model, collision, a clipping sphere of 2000) */
static struct { const Scene *at; int inst, ok; V3 n, p; } st_mir = {NULL, -1, 0, {0, 0, 0}, {0, 0, 0}}; /* SimpleMirrorObj (st_mirror_*) */
static const char *const st_still[] = {"LavaShellTowerStep", "LavaStepA", "LavaStepB", "LavaStepC", "TeresaRoomGlaringLight",
                                       "CoconutTree"};
static signed char st_kinds[1024];
static const Scene *st_kinds_sc;
static int st_float_class(const char *n); /* the floaters (below) */
static int st_kind_name(const char *n)
{
    if (st_float_class(n)) return st_float_class(n); /* LavaFloater, OceanWaveFloater, PhantomShipBoxFloater */
    if (!strcmp(n, "InvisibleWaterfallTwinFallLake") || !strcmp(n, "StatusFloor")) return ST_TWALL; /* TransparentWall */
    if (!strcmp(n, "OceanSmallTurtle")) return ST_TURTLE;
    if (!strcmp(n, "HeavensDoorAppearStepA")) return ST_HDSTEP; /* HeavensDoorDemoObj */
    if (!strcmp(n, "MarblePlanet")) return ST_MARBLE;
    if (!strcmp(n, "SpringWaterFloaterA") || !strcmp(n, "SpringWaterFloaterB")) return ST_SWFLOAT; /* SpringWaterFloaterSpot */
    if (!strcmp(n, "MirrorModelTwinFallLake")) return ST_MIRRORMODEL; /* SimpleMirrorReflectionObj */
    if (!strcmp(n, "MirrorReflectionTwinFallLake")) return ST_MIRROR; /* SimpleMirrorObj */
    if (!strcmp(n, "UFOKinokoUnderConstruction")) return ST_UFOKC;
    if (!strcmp(n, "LavaShellTower")) return ST_SHELLTOWER;
    if (!strcmp(n, "AstroDomeDemoAstroGalaxy")) return ST_DOMEGALAXY;
    if (!strcmp(n, "LavaBallRisingPlanetLava")) return ST_LAVABALL;
    if (!strcmp(n, "KoopaShipManholeCover")) return ST_MANHOLE; /* ManholeCover */
    if (!strcmp(n, "LargeChain")) return ST_CHAIN;
    if (!strcmp(n, "SubmarineVolcanoBigColumn")) return ST_BIGCOL;
    if (!strcmp(n, "FlexibleSandPlanetPartsA")) return ST_FLEX; /* FlexibleSphere */
    if (!strcmp(n, "TrialBubbleTimerMoveWallA")) return ST_TMWALL; /* TimerMoveWall */
    if (!strcmp(n, "TeresaPicture") || !strcmp(n, "KinokoOneUpPicture")) return ST_TEXSW; /* SimpleTextureSwitchChangeObj */
    if (!strcmp(n, "SeaBottomTriplePropeller")) return ST_TRIPROP;
    if (!strcmp(n, "WatchTowerRotateStep")) return ST_WTOWER;
    if (!strcmp(n, "HeavenlyBeachTimerStepA") || !strcmp(n, "HeavenlyBeachTimerStepB")) return ST_TIMER; /* SimpleTimerObj */
    if (!strcmp(n, "WaterfallCaveCover")) return ST_WCC;
    if (!strcmp(n, "CannonFortressBreakStepA") || !strncmp(n, "CannonFortressRotateBreakStep", 29)) return ST_CFSTEP; /* CannonFortressBreakStep */
    if (!strcmp(n, "ItemAppearStoneSpinDriver")) return ST_IASTONE; /* ItemAppearStone */
    if (!strcmp(n, "OceanFloaterTypeU")) return ST_FLOATERU; /* OceanFloaterLandParts */
    if (!strcmp(n, "QuarterRollGravityRoomArrow")) return ST_QRARROW;
    if (!strcmp(n, "SandCapsulePressGround")) return ST_SCPRESS;
    if (!strcmp(n, "CrystalCageMoving")) return ST_CCM;
    if (!strcmp(n, "SpaceShipStep")) return 110; /* ST_SSTEP */
    if (!strcmp(n, "HatchWaterPlanet")) return 125; /* ST_HATCH */
    if (!strncmp(n, "MechaKoopaParts", 15)) return !strcmp(n + 15, "Head") ? 113 : !strncmp(n + 15, "Arm", 3) ? 112 : ST_NONE; /* ST_MKHEAD, ST_MKARM */
    if (!strcmp(n, "DangerSignBoard")) return 115; /* ST_PUSH: SimpleMapObjPush */
    if (!strcmp(n, "TeresaMansionLightA") || !strcmp(n, "TeresaMansionLightB") || !strcmp(n, "SandRiverLightA")) return 118; /* ST_SWLIGHT: SwingLight */
    if (!strcmp(n, "GravityLightA")) return 117; /* GravityLight (st_floater_rail: its rail mover always runs) */
    if (!strcmp(n, "UFONormalB") || !strcmp(n, "UFONormalD") || !strcmp(n, "UFOStrongA") || !strncmp(n, "UFOBattleStage", 14)) return 116; /* ST_UFO: UFOBase */
    if (!strncmp(n, "QuestionBoxMoveStep", 19)) return ST_QBOX; /* QuestionBoxGalleryObj */
    if (!strcmp(n, "SurprisedGalaxy") || (!strncmp(n, "Surp", 4) && strlen(n) > 10 && !strcmp(n + strlen(n) - 6, "Galaxy"))) return ST_SURP;
    for (u32 k = 0; k < sizeof st_still / sizeof *st_still; k++) if (!strcmp(n, st_still[k])) return ST_STILL;
    return ST_NONE;
}
static int st_kind(int type)
{
    if (st_kinds_sc != sc) { memset(st_kinds, 0, sizeof st_kinds); st_kinds_sc = sc; }
    if (type >= 1024) return st_kind_name(sc->types + 32 * type);
    if (!st_kinds[type]) st_kinds[type] = (signed char)st_kind_name(sc->types + 32 * type);
    return st_kinds[type];
}
typedef struct { int row, n, st, on, t2, t3; const unsigned char *kcl; u32 lv[3]; V3 off; float k; } StSt; /* n its nerve, st its step */
static StSt st_st[128];
static void st_column(Inst *in, StSt *g); /* SubmarineVolcanoBigColumn (below) */
static void st_flex(Inst *in, StSt *g, int i); /* FlexibleSphere (below) */
static int st_ccm(Inst *in, StSt *g), st_ccm_rail(int row); static void st_ccm_action(int row); /* CrystalCageMoving (below) */
static void st_sstep(Inst *in, StSt *g, int i); static int st_sstep_rail(int row); /* SpaceShipStep (below) */
static int st_mkarm(Inst *in, StSt *g, int i), st_mkarm_rail(int row), st_mkhead_star(int row); static void st_mkhead(Inst *in, StSt *g), st_mkhead_action(int row, int part); /* MechaKoopaParts (below) */
static int st_ufo(Inst *in, StSt *g, int i); /* UFOBase (below) */
static void st_qbox(Inst *in, StSt *g); /* QuestionBoxGalleryObj (below) */
enum { ST_FLOAT = 101, ST_WFLOAT, ST_BFLOAT, ST_SFLOAT }; /* (their own line: the list above is edited by every new class) */
static void st_float(Inst *in, int i, int kind), st_float_alloc(const Scene *s); /* the floaters (below) */
static int nst_st;
static const Scene *st_st_sc;
static StSt *st_get(int row)
{
    if (st_st_sc != sc) { nst_st = 0; st_st_sc = sc; }
    for (int k = 0; k < nst_st; k++) if (st_st[k].row == row) return &st_st[k];
    if (nst_st == 128) return &st_st[127]; /* ponytail: 128 rows of these classes a scene */
    memset(&st_st[nst_st], 0, sizeof st_st[0]); st_st[nst_st].row = row;
    return &st_st[nst_st++];
}
static int st_grand(int n) { char f[24]; snprintf(f, sizeof f, "SpecialStarGrand%d", n); return gd_flag_is_on(f); } /* hasGrandStar */
/* SurprisedGalaxy.cpp after Petari (SurprisedGalaxy, Surp<galaxy>: the observatory's surprise galaxies): mGalaxyName
 * SurfingLv1Galaxy for "SurprisedGalaxy", else its name after "Surp"; the MiniSurprisedGalaxy model (slice.py
 * MODEL_ARC) playing MiniSurprisedGalaxy (its BTK); far clipping 200 m; its appear switch (useStageSwitchReadAppear),
 * else out only once SpecialStarGreenAll is on for a galaxy whose Appear<galaxy> flag depends on it
 * (isGalaxyAppearGreenDriver), for the rest once the complete ending was seen with both (ViewCompleteMarioAndLuigi).
 * Its body (a map object sensor of its model's bounding radius) touched by Mario (attackSensor): Exit: submitTrigSE,
 * closeSystemWipeWhiteFade, stopStageBGM / stopSubBGM(90), ギャラクシー移動 demo; once the wipe is closed its
 * galaxy's flag on (onGameEventFlagGalaxyOpen), endDemo, permitTrigSE, requestStartScenarioSelect(galaxy).
 * ponytail: ACTMES_IS_RUSH_TAKEOVER (a ride carrying Mario in) is not sent by the port's rides */
static const char *st_surp_galaxy(const char *n) { return !strcmp(n, "SurprisedGalaxy") ? "SurfingLv1Galaxy" : n + 4; }
static void st_surp(Inst *in, StSt *g)
{
    const char *gal = st_surp_galaxy(sc->types + 32 * sc->objs[in->row].type);
    if (g->n == 0) { /* Wait */
        float c[3] = {in->m[12], in->m[13], in->m[14]};
        if (!dx_busy() && mario_touch(v3(c[0], c[1], c[2]), in->md->radius * in->s)) {
            g->n = 1; g->st = 0;
            printf("surprised galaxy %d (%s): exit%c", in->row, gal, 10);
        }
        return;
    }
    if (g->n == 1) {
        if (g->st == 0) {
            menu_wipe(1, -1, 0xFFFFFF); /* closeSystemWipeWhiteFade */
            bgm_stop(90);               /* stopStageBGM(90), stopSubBGM(90) */
            dx_request("ギャラクシー移動", 0); /* tryStartDemo */
        }
        if (menu_wipe_active()) return; /* isSystemWipeActive */
        gd_flag_try_on(gal);            /* onGameEventFlagGalaxyOpen */
        if (dx.on && !strcmp(demos[dx.cur].h->name, "ギャラクシー移動")) dx_end(); /* endDemo */
        seq_galaxy_move(SEQ_SCENARIO_SELECT, gal, -1, -1, 0); /* requestStartScenarioSelect */
        menu_wipe(0, -1, 0xFFFFFF);
        g->n = 2;
        printf("surprised galaxy %d: to %s's scenario select%c", in->row, gal, 10);
    }
}
/* the scene's start (game_init): the classes dead from their init */
static int st_nbtk; /* (st_btk's count, below) */
static void st_init(const Scene *s)
{
    st_mapboard = 0;
    st_nbtk = 0;
    st_float_alloc(s);
    for (u32 i = 0; i < s->nobjs; i++) {
        const char *n = s->types + 32 * s->objs[i].type;
        if (st_kind_name(n) == ST_SURP && s->objs[i].sw[SW_APPEAR] < 0) { /* SurprisedGalaxy::init */
            char f[48];
            snprintf(f, sizeof f, "Appear%s", st_surp_galaxy(n));
            if (gd_flag_depends(f, "SpecialStarGreenAll")) row_dead[i] = !gd_flag_is_on("SpecialStarGreenAll"); /* isGalaxyAppearGreenDriver */
            else row_dead[i] = !gd_flag_is_on("ViewCompleteMarioAndLuigi"); /* isOnGameEventFlagViewCompleteEndingMarioAndLuigi */
#ifdef ST_SURP_TEST
            row_dead[i] = 0;
#endif
        }
        /* AstroMapBoard.cpp: makeActorDead unless isButlerMapAppear (hasGrandStar(2)); initAfterPlacement's
         * changeModelDataTexAll(MapDummy, getGalaxyMapResTIMG): the galaxy map captured at the first frame (game_draw) */
        if (!strcmp(n, "AstroMapBoard")) { row_dead[i] = !st_grand(2); if (!row_dead[i]) st_mapboard = 1; }
#ifdef ST_MAPBOARD_TEST /* XF=-DST_MAPBOARD_TEST (AstroGalaxy): the board shown without the grand star */
        if (!strcmp(n, "AstroMapBoard")) { row_dead[i] = 0; st_mapboard = 1; }
#endif
        /* AstroChildRoom (AstroMapObj.cpp: moreInlines' AstroDomeEntrance / AstroLibrary / AstroChildRoom / AstroParking):
         * drawn as the generic instance; ponytail: its Dead / Alive / Revival / Open looks are update_astro_objs' ponytail
         * (one model per object fits the Observatory's pack) */
        /* UFOKinokoUnderConstruction::init: isUFOKinokoBeforeConstruction (EventKinopioExplorerRescued off): dead */
        if (!strcmp(n, "UFOKinokoUnderConstruction") && !gd_flag_is_on("EventKinopioExplorerRescued")) row_dead[i] = 1;
    }
}
/* HeavensDoorDemoObj.cpp after Petari, HeavensDoorAppearStepA (the Gateway's tower step: its SW_APPEAR,
 * syncStageSwitchAppear): Appear from its appear (startAllAnim Appear: its BTK, 299 frames once, the light wiping up
 * AppearLightMat_v; StageEffect SE_OJ_HD_STEP_APPEAR; startStageBGM MBGM_GALAXY_24, startSubBGM BGM_APPEAR_HD_TOWER)
 * until the BTK stops, then Wait (the BTK at its end). n: 0 not out yet, 1 Appear, 2 Wait */
/* the models whose BTK runs at their actor's own frame, not the game's (game_draw; slice.py BTK_NAME); reset by st_init */
static struct { const Model *md; float fr; } st_btk[12];
static int st_nbtk;
static void st_btk_set(const Model *md, float fr)
{
    int i = 0;
    while (i < st_nbtk && st_btk[i].md != md) i++;
    if (i == (int)(sizeof st_btk / sizeof st_btk[0])) return;
    if (i == st_nbtk) st_nbtk++;
    st_btk[i].md = md; st_btk[i].fr = fr;
}
static float st_btk_frame(const Model *md, float fr)
{
    for (int i = 0; i < st_nbtk; i++) if (st_btk[i].md == md) return st_btk[i].fr;
    return fr;
}
static void st_hdstep(Inst *in, StSt *g)
{
    if (!row_shown(in->row) || row_dead[in->row]) { g->n = 0; return; }
    if (g->n == 0) {
        g->n = 1; g->st = 0;
        se_start(SE_OJ_HD_STEP_APPEAR, &in->m[12]); /* tryStageEffectStart */
        bgm_start("MBGM_GALAXY_24");
        bgm_sub("BGM_APPEAR_HD_TOWER");
        printf("heavens door appear step %d: appear%c", in->row, 10);
    }
    st_btk_set(in->md, g->n == 1 ? (float)g->st : 299.0f);
    if (g->n == 1 && g->st >= 299) { g->n = 2; printf("heavens door appear step %d: wait%c", in->row, 10); } /* isBtkStopped */
}
/* MarblePlanet.cpp after Petari (OceanPhantomCaveGalaxy 2): a glass planet with its core (MarblePlanetCore at its
 * matrix, its BCK / BTK stopped at frame 0) and arg0 (3) electrons (MarblePlanetElectron, 1000 out along its front
 * turned 360 / n about its up each, their gravity the field's reversed: they roll on the glass's inside, 13 at least
 * along their direction kept on the ground, x 0.99, at most 30; their shadows MarblePlanetElectronShadow from its
 * centre towards them). Two electrons within 440 crash (crashElectron: 5 apart, x 1.2, HIT_EACH) and the pusher's
 * velocity towards the other is killed (HitMarkNormal, a very weak rumble). Mario's hip drop on one (its body 500):
 * Attack (FLIP, 40 a frame at the planet's centre); reaching the core (its sensor 50) it is gone and the core grows
 * (ScaleUpCore: middle rumble, normal shake, the core's BCK / BTK at (n - left) / n of 9, scale 1.3 -> 1 over 30 with
 * the reaction curve, Smoke3f / Smoke6f, HIT_CORE_1 / 2 SEs); the last one breaks it (BreakCore: the core at its end,
 * Break, HIT_CORE_3, then a strong rumble and shake, startAfterBossBGM, its star, the planet hidden with its
 * collision swapped for the WaterMelon one, its SW_DEAD). ponytail: the electron's binder as the engine's sphere push
 * (collide_n, 200) */
#define ST_MP_E 8
static struct {
    const Scene *at; int row, n, left, nrv, st, broke;
    V3 c, up, front; float m[16];
    Anim *core, *ea; const Model *mcore, *mel, *msh;
    struct { V3 pos, vel, dir, g; int alive, nrv, st; u32 lv; } e[ST_MP_E];
} st_mpl;
static int st_star_out(int row) { return (st_mpl.at == sc && st_mpl.row == row && st_mpl.broke) || st_mkhead_star(row); }
static float st_reaction(float t, float a, float b) /* MR::getScaleWithReactionValueZeroToOne(t, a, b) */
{
    if (t < a) return t / a;
    float k = (t - a) / (1.0f - a);
    return 1.0f + b * sinf(k * 3.14159265f) * (1.0f - k);
}
static void st_mp(Inst *in, int i)
{
    const Row *r = &sc->objs[in->row];
    if (st_mpl.at != sc || st_mpl.row != in->row) { /* init, initCoreAndElectron */
        Anim *core = st_mpl.core, *ea = st_mpl.ea;
        memset(&st_mpl, 0, sizeof st_mpl);
        st_mpl.at = sc; st_mpl.row = in->row; st_mpl.core = core; st_mpl.ea = ea;
        st_mpl.n = r->arg[0] != -1 ? r->arg[0] : 3; /* getJMapInfoArg0NoInit */
        if (st_mpl.n > ST_MP_E) st_mpl.n = ST_MP_E;
        st_mpl.left = st_mpl.n;
        memcpy(st_mpl.m, in->m, 64);
        st_mpl.c = v3(in->m[12], in->m[13], in->m[14]);
        st_mpl.up = vnorm(v3(in->m[4], in->m[5], in->m[6])); st_mpl.front = vnorm(v3(in->m[8], in->m[9], in->m[10]));
        st_mpl.mcore = scene_model(sc, "MarblePlanetCore"); st_mpl.mel = scene_model(sc, "MarblePlanetElectron");
        st_mpl.msh = scene_model(sc, "MarblePlanetElectronShadow");
        if (!st_mpl.core) { st_mpl.core = mem_alloc(MEM_PLAYER, sizeof(Anim)); st_mpl.ea = mem_alloc(MEM_PLAYER, sizeof(Anim)); }
        memset(st_mpl.core, 0, sizeof(Anim)); memset(st_mpl.ea, 0, sizeof(Anim));
        V3 f = st_mpl.front;
        for (int k = 0; k < st_mpl.n; k++) {
            if (k) f = rot_axis(f, st_mpl.up, 360.0f / st_mpl.n * 0.0174533f); /* rotateVecDegree */
            st_mpl.e[k].pos = vadd(st_mpl.c, vmul(f, 1000.0f));
            st_mpl.e[k].g = up_at(st_mpl.e[k].pos, st_mpl.up); /* calcGravity, negated */
            V3 d = vtangent(v3(0, 0, 1), st_mpl.e[k].g); /* makeMtxUpNoSupportPos: its front */
            st_mpl.e[k].dir = vlen(d) > 1e-3f ? vnorm(d) : vnorm(vtangent(v3(1, 0, 0), st_mpl.e[k].g));
            st_mpl.e[k].alive = 1;
        }
        printf("marble planet %d: %d electrons%c", in->row, st_mpl.n, 10);
    }
    if (r->zone < 64 && !zone_kcl[r->zone]) return; /* its zone still low: no collision for the electrons yet */
    if (!st_mpl.mcore) st_mpl.mcore = scene_model(sc, "MarblePlanetCore"); /* (the zone's full pack: its parts) */
    if (!st_mpl.mel) st_mpl.mel = scene_model(sc, "MarblePlanetElectron");
    if (!st_mpl.msh) st_mpl.msh = scene_model(sc, "MarblePlanetElectronShadow");
    if (st_mpl.broke) { in->invisible = 1; in->kcl = scene_kcl(sc, "MarblePlanet#WaterMelon"); } /* (kept over rebinds) */
    int st = st_mpl.st++;
    if (st_mpl.nrv == 1) { /* ScaleUpCore */
        if (st == 0) {
            pad_rumble(RUMBLE_MIDDLE); camera_shake(SHAKE_NORMAL);
            st_mpl.left--;
            float fm[16];
            memcpy(fm, st_mpl.m, 64);
            if (st_mpl.left <= 0) { fx_named("MarblePlanet", "Break", fm, NULL, NULL); se_start(SE_OJ_MARBLE_HIT_CORE_3, &st_mpl.c.x); se_start(SE_SY_MARBLE_HIT_CORE_3, NULL); }
            else if (st_mpl.left == 1) { fx_named("MarblePlanetCore", "Smoke6f", fm, NULL, NULL); se_start(SE_OJ_MARBLE_HIT_CORE_2, &st_mpl.c.x); se_start(SE_SY_MARBLE_HIT_CORE_2, NULL); }
            else { fx_named("MarblePlanetCore", "Smoke3f", fm, NULL, NULL); se_start(SE_OJ_MARBLE_HIT_CORE_1, &st_mpl.c.x); se_start(SE_SY_MARBLE_HIT_CORE_1, NULL); }
            printf("marble planet: core hit, %d left%c", st_mpl.left, 10);
            if (st_mpl.left <= 0) { st_mpl.nrv = 2; st_mpl.st = 0; st = -1; }
        }
        if (st_mpl.nrv == 1 && st == 30) { st_mpl.nrv = 0; st_mpl.st = 0; }
    }
    if (st_mpl.nrv == 2 && st == 1) { /* BreakCore */
        pad_rumble(RUMBLE_STRONG); camera_shake(SHAKE_STRONG);
        bgm_after_boss();
        st_mpl.broke = 1; /* requestAppearPowerStar */
        in->invisible = 1; /* hideModel */
        in->kcl = scene_kcl(sc, "MarblePlanet#WaterMelon"); /* invalidateCollisionParts, validateCollisionParts(WaterMelon) */
        sw_set(r, SW_DEAD, 1); /* onSwitchDead */
        printf("marble planet: core broken, its star%c", 10);
    }
    /* the electrons */
    V3 mc = mario->pos;
    int hip = mario->hip == HIP_LAND && mario->hip_t == 0;
    for (int k = 0; k < st_mpl.n; k++) {
        typeof(st_mpl.e[0]) *e = &st_mpl.e[k];
        if (!e->alive) continue;
        int est = e->st++;
        e->g = up_at(e->pos, e->g); /* control: calcGravity, negated */
        if (e->nrv == 0 && hip && vlen(vsub(mc, e->pos)) < 500.0f + HIT_BODY_R) { e->nrv = 1; e->st = 0; est = 0; } /* isMsgPlayerHipDrop */
        V3 c = vadd(e->pos, e->vel), gn = e->g, wn = e->g, dn = vmul(e->g, -1.0f);
        int wall = 0, gr = e->nrv == 0 && collide_n(&c, dn, 200.0f, &gn, &wn, &wall);
        if (e->nrv == 0 && wall) { float into = vdot(e->vel, wn); if (into < 0) e->vel = vsub(e->vel, vmul(wn, into)); }
        e->pos = c;
        if (e->nrv == 0) { /* exeMove */
            e->dir = vnorm(vtangent(e->dir, gr ? vmul(gn, -1.0f) : e->g)); /* turnDirectionToGround */
            float sp = vlen(e->vel) * 0.99f;
            e->vel = vmul(e->dir, sp >= 13.0f ? sp : 13.0f);
            e->lv = se_level(SE_OJ_LV_MARBLE_ROTATE, &e->pos.x, e->lv);
            if (vlen(e->vel) > 30.0f) e->vel = vmul(vnorm(e->vel), 30.0f); /* restrictVelocity */
        } else { /* exeAttack */
            if (est == 0) se_start(SE_OJ_MARBLE_FLIP, &e->pos.x);
            e->vel = vmul(vnorm(vsub(st_mpl.c, e->pos)), 40.0f);
        }
        /* attackSensor: the core (an enemy sensor, 50), the other electrons (500 each) */
        if (vlen(vsub(e->pos, st_mpl.c)) < 500.0f + 50.0f && st_mpl.nrv == 0) {
            st_mpl.nrv = 1; st_mpl.st = 0; e->alive = 0; continue; /* receiveMsgEnemyAttack: ScaleUpCore; kill (and its shadow) */
        }
        for (int q = 0; q < st_mpl.n; q++) {
            if (q == k || !st_mpl.e[q].alive) continue;
            typeof(st_mpl.e[0]) *o = &st_mpl.e[q];
            V3 d = vsub(o->pos, e->pos);
            float l = vlen(d);
            if (l >= 440.0f || l < 1e-3f) continue; /* (sendMsgEnemyAttack fails; within 440: sendMsgPush) */
            d = vmul(d, 1.0f / l);
            pad_rumble(RUMBLE_VERY_WEAK);
            float hm[16];
            basis_matrix(hm, vmul(vadd(e->pos, o->pos), 0.5f), e->g, d, 0);
            fx_named("Common", "HitMarkNormal", hm, NULL, NULL);
            float into = vdot(e->vel, d); if (into > 0) e->vel = vsub(e->vel, vmul(d, into)); /* killVelocityToTarget */
            o->vel = vmul(vadd(o->vel, vmul(d, 5.0f)), 1.2f); /* crashElectron: -5 x (sender - it) */
            if (vlen(o->vel) > 1e-3f) o->dir = vnorm(o->vel);
            se_start(SE_OJ_MARBLE_HIT_EACH, &o->pos.x);
        }
    }
    (void)i;
}
static void st_mp_draw(void)
{
    if (st_mpl.at != sc || st_mpl.row < 0 || !row_shown(st_mpl.row)) return;
    float m[16];
    if (st_mpl.mcore && st_mpl.mcore->skin) { /* the core: its BCK / BTK frame, its scale */
        Anim *a = st_mpl.core;
        if (a->skin != st_mpl.mcore->skin) anim_bind(a, st_mpl.mcore->skin);
        float fr = st_mpl.nrv == 2 || st_mpl.broke ? 9.0f : (float)(st_mpl.n - st_mpl.left) * 9.0f / st_mpl.n;
        anim_play(a, "marbleplanetcore/marbleplanetcore", 0.0f, 0, 0);
        a->frame = fr; anim_update(a);
        st_btk_set(st_mpl.mcore, fr);
        float s = 1.0f;
        if (st_mpl.nrv == 1) s = 1.3f + (1.0f - 1.3f) * st_reaction(fminf(st_mpl.st / 30.0f, 1.0f), 0.5f, -0.5f);
        memcpy(m, st_mpl.m, 64);
        for (int k = 0; k < 12; k++) if (k % 4 != 3) m[k] *= s;
        draw_skin(st_mpl.mcore, m, a);
    }
    for (int k = 0; k < st_mpl.n; k++) {
        if (!st_mpl.e[k].alive) continue;
        V3 p = st_mpl.e[k].pos, g = st_mpl.e[k].g;
        basis_matrix(m, p, g, st_mpl.e[k].dir, 0); /* (makeMtxUpNoSupportPos(mGravity)) */
        if (st_mpl.mel && st_mpl.mel->skin) {
            Anim *a = st_mpl.ea;
            if (a->skin != st_mpl.mel->skin) anim_bind(a, st_mpl.mel->skin);
            if (k == 0) { anim_play(a, "marbleplanetelectron/marbleplanetelectron", 1.0f, 1, 0); anim_update(a); }
            draw_skin(st_mpl.mel, m, a);
        } else if (st_mpl.mel) render_model(st_mpl.mel, m, 0x80, 0x80, 0x80);
        if (st_mpl.msh) { /* MarblePlanetElectronShadow: at the centre, up towards it */
            basis_matrix(m, st_mpl.c, vnorm(vsub(p, st_mpl.c)), st_mpl.front, 0);
            render_model(st_mpl.msh, m, 0x80, 0x80, 0x80);
        }
    }
}
#ifdef ST_MP_TEST /* XF=-DST_MP_TEST (OceanPhantomCaveGalaxy 2): Mario over each electron in turn, hip dropping on it */
static void st_mp_test(void)
{
    static u32 tf, hip;
    tf++;
    if (hip && tf == hip + 1) mario->hip = 0; /* the landing one frame only */
    if (st_mpl.at != sc) { if (tf >= 60 && tf < 90) for (u32 i = 0; i < sc->nobjs; i++) if (!strcmp(sc->types + 32 * sc->objs[i].type, "MarblePlanet")) { mario->pos = vadd(row_pos(&sc->objs[i]), v3(0, 2000.0f, 0)); mario->hvel = v3(0, 0, 0); mario->vup = 0; } return; }
    for (int k = 0; k < st_mpl.n; k++) {
        if (!st_mpl.e[k].alive || st_mpl.e[k].nrv) continue;
        if (tf % 240 == 0) { /* above it, outside the glass, then down onto it (the hip drop's landing) */
            V3 g = st_mpl.e[k].g;
            mario->pos = vadd(st_mpl.e[k].pos, vmul(g, 250.0f)); mario->hvel = v3(0, 0, 0); mario->vup = 0;
            mario->hip = HIP_LAND; mario->hip_t = 0; hip = tf;
            printf("mp test f %u: electron %d at %.0f %.0f %.0f%c", tf, k, st_mpl.e[k].pos.x, st_mpl.e[k].pos.y, st_mpl.e[k].pos.z, 10);
        }
        break;
    }
    camera_set_override(1, vadd(st_mpl.c, vadd(vmul(st_mpl.up, 2500.0f), vmul(st_mpl.front, 3500.0f))), st_mpl.c, st_mpl.up, 45.0f);
}
#endif
/* MercatorTransformCube.cpp after Petari (MercatorCube, the scene's first; arg0 the sphere's radius, 3000 unset): a
 * place in its box (calcCubeLocalPos: its base-origin box, 1000 x scale) is a point of the plane wrapped on a sphere:
 * u = pi x local x / half its X size, v = pi / 2 x -local z / half its Z size, the sphere (radius cos v sin u, radius sin
 * v, radius cos v cos u) raised by the local y along its normal, its frame makeMtxUpFront(that normal, the front
 * towards the pole), both in its zone's frame (getZonePlacementMtx: the zone's rotation undone first with applyInverse) */
static struct { const Scene *at; int ok; V3 t, x, y, z; float hx, hz, rad, zr[9]; V3 zt; } st_merc;
static int st_merc_init(void)
{
    if (st_merc.at == sc) return st_merc.ok;
    st_merc.at = sc; st_merc.ok = 0;
    int t = scene_type(sc, "MercatorCube");
    for (u32 i = 0; t >= 0 && i < sc->nobjs; i++) {
        const Row *r = &sc->objs[i];
        if (r->type != t) continue;
        row_axes(r, &st_merc.x, &st_merc.z);
        st_merc.y = vcross(st_merc.z, st_merc.x);
        st_merc.t = row_pos(r);
        st_merc.hx = 500.0f * r->scale[0]; st_merc.hz = 500.0f * r->scale[2]; /* calcLocalBoxSize x 0.5 */
        st_merc.rad = r->arg[0] == -1 ? 3000.0f : (float)r->arg[0]; /* getSphereRadius */
        u32 sz;
        const u8 *zn = scene_blob_g ? blob_chunk(scene_blob_g, "ZONE", &sz) : NULL;
        float zm[16], one[3] = {1, 1, 1}, zero[3] = {0, 0, 0};
        if (zn && r->zone < *(const u32 *)zn) { const float *f = (const float *)(zn + 4 + 56 * r->zone + 32); mat_translate_rot_scale(zm, f, f + 3, one); }
        else mat_translate_rot_scale(zm, zero, zero, one);
        for (int k = 0; k < 9; k++) st_merc.zr[k] = zm[(k / 3) * 4 + k % 3]; /* its columns */
        st_merc.zt = v3(zm[12], zm[13], zm[14]);
        st_merc.ok = 1;
        break;
    }
    return st_merc.ok;
}
static V3 st_mz(V3 v) { const float *z = st_merc.zr; return v3(z[0] * v.x + z[3] * v.y + z[6] * v.z, z[1] * v.x + z[4] * v.y + z[7] * v.z, z[2] * v.x + z[5] * v.y + z[8] * v.z); }
/* convertTransAndRotate: p in the plane -> *pos on the sphere, ax its frame (columns X, Y, Z) */
static void st_merc_conv(V3 p, int inv, V3 *pos, V3 ax[3])
{
    V3 d = vsub(p, st_merc.t);
    float lx = vdot(d, st_merc.x), ly = vdot(d, st_merc.y), lz = vdot(d, st_merc.z);
    float u = 3.14159265f * lx / st_merc.hx, v = 1.57079633f * -lz / st_merc.hz, rr = st_merc.rad * cosf(v);
    V3 q = v3(rr * sinf(u), st_merc.rad * sinf(v), rr * cosf(u));
    q = vadd(q, vmul(vnorm(q), ly)); /* calcLocalHeight */
    V3 Y = vnorm(q), fr;
    if (vlen(vcross(Y, v3(0, 1, 0))) < 0.01f && vdot(Y, v3(0, 1, 0)) > 0) fr = v3(0, 0, q.y < 0 ? -1.0f : 1.0f); /* isSameDirection */
    else fr = vcross(q, vcross(q, v3(0, 1, 0)));
    V3 Z = vnorm(vtangent(fr, Y)), X = vcross(Y, Z); /* makeMtxUpFront */
    if (inv) { /* [X Y Z] x the zone rotation's inverse (its transpose): column j = sum_k col_k x zr[j][k] */
        const float *z = st_merc.zr;
        V3 c[3];
        for (int j = 0; j < 3; j++) c[j] = vadd(vadd(vmul(X, z[j]), vmul(Y, z[3 + j])), vmul(Z, z[6 + j]));
        X = c[0]; Y = c[1]; Z = c[2];
    }
    ax[0] = st_mz(X); ax[1] = st_mz(Y); ax[2] = st_mz(Z);
    *pos = vadd(st_mz(q), st_merc.zt);
}

/* SpringWaterFloaterSpot.cpp (SpringWaterFloaterA / B) and OceanSmallTurtle.cpp after Petari: Wait until it has been
 * in the water (isInWater at arg1 up its gravity) 90 frames (the turtle 150: mFloatDelayTimer), FloatSignal 120
 * (3 along its side each way by 4 frames, its X rocked 1 degree each way by 6 (the floater only when its model is
 * longer than high: isModelLongSide), from 60 rising 0.5; SIGN level SE), FloatUp (FLOAT_ST, FLOAT level SE: in the
 * water up 1 + its speed, the speed growing arg0 / 100 (20 unset) a frame to 40; out of it, once: the Ripple effect
 * and a bound, its rotation back, stopped) until stopped and not bounding: the floater FloatEnd (FLOAT_ED, its RIPPLE
 * SE every 60..120 frames), the turtle CatchRail (FLOAT_ED; 2 a frame to the nearest point of its rail in the sphere,
 * calcNearestRailPosForMercator by 100, until within 10) then RailMove (createMapPartsRailMoverForMercator: the rail
 * mover on its plane rail, the place and frame converted, x its placement's rotation; MOVE level SE). A bound (Mario
 * landing on it, or jumping off it): 150 frames of (20 - step / 7.5) x sin(9.6 step) up its gravity, BOUND / RIPPLE SE
 * first. The turtle starts in the Mercator plane (initDefaultPosForMercator). Mario on it is carried.
 * ponytail: the jump off it as Mario rising off it (isPlayerJumpRising && checkPlayerActionTrigger); clipping */
typedef struct { int row, n, st, bound, bstep, started, onp, timer; float h, spd, rate, a1, bsize, ax; V3 pos, vel, near; V3 ax0[3]; } StFl;
#define ST_FL_MAX 8
static StFl st_fls[ST_FL_MAX];
static int st_nfls;
static const Scene *st_fl_sc;
static StFl *st_fl(int row)
{
    if (st_fl_sc != sc) { st_fl_sc = sc; st_nfls = 0; }
    for (int k = 0; k < st_nfls; k++) if (st_fls[k].row == row) return &st_fls[k];
    return NULL;
}
static void st_rot_x(V3 ax[3], float deg) /* x Rx(deg): mRotation.x + deg on its Euler XYZ */
{
    float c = cosf(deg * 0.0174533f), s = sinf(deg * 0.0174533f);
    V3 y = ax[1], z = ax[2];
    ax[1] = vadd(vmul(y, c), vmul(z, s)); ax[2] = vsub(vmul(z, c), vmul(y, s));
}
static void st_fl_place(Inst *in, StFl *f, V3 pos, const V3 ax[3])
{
    V3 a[3] = {ax[0], ax[1], ax[2]}, up = up_at(pos, a[1]);
    st_rot_x(a, f->ax);
    if (f->bound) pos = vadd(pos, vmul(up, f->bsize));
    float s = in->s;
    for (int k = 0; k < 3; k++) { in->m[4 * k] = a[k].x * s; in->m[4 * k + 1] = a[k].y * s; in->m[4 * k + 2] = a[k].z * s; }
    in->m[12] = pos.x; in->m[13] = pos.y; in->m[14] = pos.z;
}
static const unsigned char *st_fl_rail(const Inst *in, u32 *np, float *len)
{
    const unsigned char *e = in->railer;
    if (!e) return NULL;
    u32 nr = *(const u32 *)(e + 12);
    *np = *(const u32 *)(e + 8);
    *len = *(const float *)(e + 24 + 12 * *np + 12 * nr + 12 * (nr - 1));
    return e;
}
static int st_turtle_moving(int row) /* update_railers: -1 not a turtle, else its rail mover runs (RailMove) */
{
    StFl *f = st_fl(row);
    if (!f || strcmp(sc->types + 32 * sc->objs[row].type, "OceanSmallTurtle")) return -1;
    return f->n == 5;
}
static int st_turtle_rail(Inst *in, V3 p) /* railer_place: exeRailMove's convertMercatorPlaneToSphereTransAndRotate */
{
    StFl *f = st_fl(in->row);
    if (!f || st_turtle_moving(in->row) != 1 || !st_merc_init()) return 0;
    V3 ax[3], one[3];
    st_merc_conv(p, 1, &f->pos, ax);
    const Row *r = &sc->objs[in->row];
    float rm[16], s1[3] = {1, 1, 1}, z0[3] = {0, 0, 0};
    mat_translate_rot_scale(rm, z0, r->rot, s1); /* x makeMtxRotate(mInfoRotate) */
    for (int k = 0; k < 3; k++) one[k] = vadd(vadd(vmul(ax[0], rm[4 * k]), vmul(ax[1], rm[4 * k + 1])), vmul(ax[2], rm[4 * k + 2]));
    st_fl_place(in, f, f->pos, one);
    return 1;
}
static void st_floater(Inst *in, int i, int turtle)
{
    const Row *r = &sc->objs[in->row];
    StFl *f = st_fl(in->row);
    if (!f) { /* init */
        if (st_fl_sc != sc) { st_fl_sc = sc; st_nfls = 0; }
        if (st_nfls == ST_FL_MAX) return;
        f = &st_fls[st_nfls++];
        memset(f, 0, sizeof *f);
        f->row = in->row;
        f->rate = (r->arg[0] != -1 ? (float)r->arg[0] : 20.0f) / 100.0f; /* getJMapInfoArg0NoInit / 100 */
        f->a1 = r->arg[1] != -1 ? (float)r->arg[1] : 0.0f;
        f->pos = row_pos(r);
        for (int k = 0; k < 3; k++) f->ax0[k] = vnorm(v3(in->m[4 * k], in->m[4 * k + 1], in->m[4 * k + 2]));
        if (turtle) { /* initDefaultPosForMercator(true): sphere frame x its rotation */
            if (!st_merc_init()) { f->n = -1; return; }
            V3 ax[3], one[3];
            st_merc_conv(row_pos(r), 1, &f->pos, ax);
            for (int k = 0; k < 3; k++) one[k] = vadd(vadd(vmul(ax[0], f->ax0[k].x), vmul(ax[1], f->ax0[k].y)), vmul(ax[2], f->ax0[k].z));
            memcpy(f->ax0, one, sizeof one);
            u32 np; float len; /* calcNearestRailPosForMercator(100) */
            const unsigned char *e = st_fl_rail(in, &np, &len);
            float best = 3.4e38f;
            for (float c = 0; e && c <= len; c += 100.0f) {
                V3 q, a[3];
                st_merc_conv(rail_at((const float *)(e + 24), np, c), 1, &q, a);
                if (vlen(vsub(q, f->pos)) < best) { best = vlen(vsub(q, f->pos)); f->near = q; }
            }
        }
        printf("%s %d: placed%c", turtle ? "small turtle" : "spring floater", in->row, 10);
    }
    if (f->n < 0) return;
    float old[16];
    memcpy(old, in->m, 64);
    V3 up = up_at(f->pos, f->ax0[1]), side = f->ax0[0];
    int now = mario_ground == i, st = f->st++;
    /* isNeedsForBound: Mario jumping off it, or landing on it */
    int need = (f->onp && !now && mario->vup > 0) || (!f->onp && now);
    float wait = turtle ? 150.0f : 90.0f;
    float dep;
    V3 m12 = v3(in->m[12], in->m[13], in->m[14]);
    switch (f->n) {
    case 0: /* Wait */
        if (in_water(vadd(f->pos, vmul(up, f->a1)), up, &dep)) { if (f->h >= wait) { f->n = 1; f->st = 0; } else f->h += 1.0f; }
        break;
    case 1: /* FloatSignal */
        f->vel = vmul(side, 3.0f * (st % 8 < 4 ? 1.0f : -1.0f));
        if (turtle || !strcmp(sc->types + 32 * r->type, "SpringWaterFloaterB")) /* isModelLongSide: joint 0's box (B: max x 335.8, z 158.6 over y 102.7; A: 598.5, 269.4 over 578.0) */
            f->ax += st % 12 < 6 ? 1.0f : -1.0f;
        if (st > 60) f->vel = vmul(up, 0.5f);
        f->timer = (int)se_level(turtle ? SE_OJ_LV_O_SML_TURTLE_SIGN : SE_OJ_LV_SPR_FLOATER_SIGN, &m12.x, (u32)f->timer);
        if (st == 120) { f->n = 2; f->st = 0; f->timer = 0; }
        break;
    case 2: /* FloatUp */
        if (st == 0) se_start(turtle ? SE_OJ_O_SML_TURTLE_FLOAT_ST : SE_OJ_SPR_FLOATER_FLOAT_ST, &m12.x);
        f->timer = (int)se_level(turtle ? SE_OJ_LV_O_SML_TURTLE_FLOAT : SE_OJ_LV_SPR_FLOATER_FLOAT, &m12.x, (u32)f->timer);
        if (turtle && vlen(f->vel) == 0.0f && f->started && !f->bound) { /* isEndSpringWater */
            se_start(SE_OJ_O_SML_TURTLE_FLOAT_ED, &m12.x); f->n = 4; f->st = 0; break;
        }
        if (need) { f->bstep = 0; f->bound = 1; }
        if (!turtle && vlen(f->vel) < 1e-3f && !f->bound) { f->n = 3; f->st = 0; }
        break;
    case 3: /* FloatEnd */
        if (st == 0) { f->vel = v3(0, 0, 0); se_start(SE_OJ_SPR_FLOATER_FLOAT_ED, &m12.x); f->timer = st_rndi(60, 120); }
        if (--f->timer <= 0) { se_start(SE_OJ_SPR_FLOATER_RIPPLE, &m12.x); f->timer = st_rndi(60, 120); }
        if (need) { f->bstep = 0; f->bound = 1; }
        break;
    case 4: /* CatchRail */
        if (vdot(vsub(f->near, f->pos), vsub(f->near, f->pos)) < 100.0f) {
            f->vel = v3(0, 0, 0); f->n = 5; f->st = 0; /* mRailMover->start(): update_railers from its coord */
            printf("small turtle %d: on its rail%c", in->row, 10);
        } else f->vel = vmul(vnorm(vsub(f->near, f->pos)), 2.0f);
        break;
    case 5: /* RailMove: update_railers moves and places it (st_turtle_rail) */
        f->timer = (int)se_level(SE_OJ_LV_O_SML_TURTLE_MOVE, &m12.x, (u32)f->timer);
        if (need) { f->bstep = 0; f->bound = 1; }
        break;
    }
    /* control */
    f->onp = now;
    if (f->n == 2) { /* floatFloater */
        if (in_water(vadd(f->pos, vmul(up, f->a1)), up, &dep)) {
            if (f->h >= wait) { f->vel = vmul(up, 1.0f + f->spd); f->h = wait; if (f->spd < 40.0f) f->spd += f->rate; }
            else f->h += 1.0f;
        } else {
            if (!f->started) {
                float m[16];
                basis_matrix(m, f->pos, up, vcross(side, up), 0);
                fx_named(sc->types + 32 * r->type, "Ripple", m, NULL, NULL); /* (setEffectHostMtx: its _CC) */
                f->bstep = 0; f->bound = 1;
            }
            f->started = 1; f->spd = 0; f->ax = 0; f->vel = v3(0, 0, 0);
        }
    }
    if (f->bound) { /* boundFloater */
        if (f->bstep == 0) se_start(turtle ? SE_OJ_O_SML_TURTLE_RIPPLE : SE_OJ_SPR_FLOATER_BOUND, &m12.x);
        if (f->bstep == 150) { f->bound = 0; f->bsize = 0; f->bstep = 0; }
        else { f->bsize = (20.0f - f->bstep * (2.0f / 15.0f)) * sinf(9.6f * f->bstep * 0.0174533f); f->bstep++; }
    }
    f->pos = vadd(f->pos, f->vel);
    if (f->n == 5) return; /* placed by update_railers */
    st_fl_place(in, f, f->pos, f->ax0);
    if (now) carry(old, in);
}
#ifdef ST_FL_TEST /* XF=-DST_FL_TEST (with ST_VISIT): the floaters' states every 100 frames; from frame 1500 Mario dropped on each in turn (300 frames) */
static void st_fl_test(void)
{
    if (game_frame == 300) printf("fl test: demo %d%c", dx_request("湧き水上昇", 0) != 0, 10); /* 湧き水上昇 */
    for (int k = 0; game_frame % 100 == 0 && k < st_nfls; k++) {
        StFl *f = &st_fls[k];
        printf("fl test f %u row %d: n %d st %d h %.0f bound %d pos %.0f %.0f %.0f%c", game_frame, f->row, f->n, f->st, f->h, f->bound, f->pos.x, f->pos.y, f->pos.z, 10);
    }
    if (game_frame >= 60 && game_frame < 90) /* to SpringWaterFloaterA's zone (its row) */
        for (u32 i = 0; i < sc->nobjs; i++) if (!strcmp(sc->types + 32 * sc->objs[i].type, "SpringWaterFloaterA")) { mario->pos = vadd(row_pos(&sc->objs[i]), v3(0, 300.0f, 0)); mario->hvel = v3(0, 0, 0); mario->vup = 0; }
    if (game_frame >= 1500 && st_nfls) { /* the last one (the turtle) watched, Mario dropped on it each 300 */
        StFl *f = &st_fls[st_nfls - 1];
        V3 up = up_at(f->pos, f->ax0[1]);
        camera_set_override(1, vadd(f->pos, vadd(vmul(up, 1200.0f), vmul(f->ax0[2], 1600.0f))), f->pos, up, 45.0f);
    }
    if (game_frame >= 1500 && st_nfls && (game_frame - 1500) % 300 == 0) {
        StFl *f = &st_fls[st_nfls - 1];
        V3 up = up_at(f->pos, f->ax0[1]);
        mario->pos = vadd(f->pos, vmul(up, 500.0f)); mario->hvel = v3(0, 0, 0); mario->vup = 0;
    }
}
#endif
/* TransparentWall.cpp after Petari (InvisibleWaterfallTwinFallLake, StatusFloor: InvisiblePolygonObj, never drawn):
 * its collision off from init, on while Mario is in a mode of arg4's bits 0..9 (isPlayerElementMode), skating (bit
 * 10) or, with bit 11, while not in Teresa Mario's disappearing (isPlayerTeresaDisappear); off again when none holds
 * (with bit 11: as soon as he disappears). Its body sensor's ATYPE_ICEJUMP_WALL: m_wall_icejump (isEnableStickWall) */
static void st_twall(Inst *in, StSt *g)
{
    int bits = sc->objs[in->row].arg[4] == -1 ? 0 : sc->objs[in->row].arg[4];
    if (in->kcl) { g->kcl = in->kcl; if (!g->on) in->kcl = NULL; } /* (a rebind brings it back: kept and taken again) */
    int mode = 0;
    for (int b = 0; b < 10; b++) if ((bits >> b & 1) && player_mode == b) mode = 1;
    if ((bits & 1024) && skate_active()) mode = 1;
    if (!g->on) {
        if ((bits & 2048) && !teresa_through()) mode = 1;
        if (mode) { g->on = 1; in->kcl = g->kcl; printf("transparent wall %d: collision on%c", in->row, 10); }
    } else {
        int off = !mode;
        if (bits & 2048) off = teresa_through();
        if (off) { g->on = 0; in->kcl = NULL; printf("transparent wall %d: collision off%c", in->row, 10); }
    }
}
/* LavaShellTower.cpp after Petari: Wait until its 開始 demo's action (registerDemoActionNerve: st_cast_hook), Demo
 * (shakeCameraInfinity 0.1 / 2.2, overlayWithPreviousScreen(2), SE_DM_LV_SHELL_TOWER and a strong rumble each frame;
 * past step 1 at the demo's last step stopShakingCamera) -> Done */
enum { LST_WAIT, LST_DEMO, LST_DONE };
static void st_shelltower(Inst *in, StSt *g)
{
    static u32 lv;
    if (g->n != LST_DEMO) return;
    if (g->st == 0) { camera_shake_infinity(g, 0.1f, 2.2f); render_cover(2); }
    lv = se_level(SE_DM_LV_SHELL_TOWER, NULL, lv); /* startSystemLevelSE */
    pad_rumble(RUMBLE_STRONG);
    const Demo *d = dx.on ? &demos[dx.cur] : NULL;
    if (g->st > 1 && (!d || (dx.part == d->h->nparts - 1 && dx.step >= d->parts[dx.part].total - 1))) { /* isDemoLastStep */
        camera_shake_stop(g); g->n = LST_DONE; g->st = 0;
        printf("lava shell tower %d: done%c", in->row, 10);
    }
}
/* LavaBallRisingPlanetLava.cpp after Petari: WaitSmall 120 -> ScaleUp (1 -> 1.1 over 240) -> WaitBig 120 -> ScaleDown
 * (1.1 -> 1 over 240) -> WaitSmall; SE_AT_LV_MAGMA_WIND_RISING always, SE_OJ_LV_LAVA_MOVE_RISING while it scales.
 * n: 0 WaitSmall, 1 ScaleUp, 2 WaitBig, 3 ScaleDown */
static void st_lavaball(Inst *in, StSt *g)
{
    const Row *r = &sc->objs[in->row];
    g->lv[0] = se_level(SE_AT_LV_MAGMA_WIND_RISING, &in->m[12], g->lv[0]);
    float k = g->n == 0 ? 1.0f : g->n == 2 ? 1.1f : 0.0f;
    if (g->n == 1 || g->n == 3) {
        g->lv[1] = se_level(SE_OJ_LV_LAVA_MOVE_RISING, &in->m[12], g->lv[1]);
        float t = (float)g->st / 240.0f; /* calcNerveValue(240, a, b) */
        k = g->n == 1 ? 1.0f + 0.1f * t : 1.1f - 0.1f * t;
        if (g->st >= 240) { g->n = (g->n + 1) & 3; g->st = -1; }
    } else if (g->st >= 120) { g->n++; g->st = -1; } /* !isLessStep(120) */
    float s[3] = {r->scale[0] * k, r->scale[1] * k, r->scale[2] * k};
    mat_translate_rot_scale(in->m, r->pos, r->rot, s);
    in->s = s[0];
}
/* QuarterRollGravityRoomArrow.cpp after Petari: Wait (no clip: its bind pose); its SW_A coming on RollOnA (the
 * RollGravityA clip, kept at its end), going off RollOffA (RollGravityAReverse, then Wait); its SW_B the same with
 * RollOnB / RollOffB (RollGravityB / RollGravityBReverse; RollOffB is not left). n: 0 Wait, 1 RollOnA, 2 RollOffA,
 * 3 RollOnB, 4 RollOffB; on: the switches as last seen (1 SW_A, 2 SW_B) */
static void st_qrarrow(Inst *in, StSt *g)
{
    static const char *const clip[5] = {"", "rollgravitya", "rollgravityareverse", "rollgravityb", "rollgravitybreverse"};
    const Row *r = &sc->objs[in->row];
    int a = r->sw[SW_A] >= 0 && sw_on(r, SW_A), b = r->sw[SW_B] >= 0 && sw_on(r, SW_B);
    if (a != (g->on & 1)) { g->n = a ? 1 : 2; g->st = 0; }      /* listenStageSwitchOnOffA: onRollA / offRollA */
    if (b != (g->on >> 1 & 1)) { g->n = b ? 3 : 4; g->st = 0; } /* listenStageSwitchOnOffB */
    g->on = a | b << 1;
    if (g->n && g->st == 0) { obj_play(in, clip[g->n], 0, 0); printf("gravity room arrow %d: %s%c", in->row, clip[g->n], 10); }
    else if (g->n == 2 && in->anim && in->anim->done) g->n = 0; /* isBckStopped */
}
/* SandCapsulePressGround.cpp after Petari: a press floor between its place (_C4) and 3600 up its Y (_D0). WaitBottom /
 * WaitTop: its SW_B on -> MoveStartUp / MoveStartDown (first step: SW_A on, shakeCameraInfinity 0.15 / 1.5, the
 * FallSand effect at its place, upright to gravity; sStepForMoveStart 120 frames of a weak rumble and
 * SE_OJ_LV_DESERT_LAND_SIGN, then the shake stopped) -> MoveUp / MoveDown (SE_OJ_DESERT_LAND_MOVE_ST, a strong rumble,
 * 3 a frame along its up, SE_OJ_LV_DESERT_LAND_MOVE; Mario pressed (isPlayerOnPress): Stop, its velocity kept
 * sStepToStop 30 frames; at sStepForMove 1200 put on its end, FallSand deleted, SE_OJ_DESERT_LAND_MOVE_ED) ->
 * MoveUpEnd / MoveDownEnd (SW_A off, sStepForMoveEnd 180) -> WaitTop / WaitBottom. Its demo's action nerve
 * (st_cast_hook): DisappearDemo (overlayWithPreviousScreen 5, SW_A off, put halfway, the MoveAway clip,
 * shakeCameraNormal, the move SEs, a weak rumble; killed at the clip's end). It carries Mario.
 * n: 0 WaitBottom, 1 WaitTop, 2 MoveStartUp, 3 MoveStartDown, 4 MoveUp, 5 MoveDown, 6 MoveUpEnd, 7 MoveDownEnd,
 * 8 DisappearDemo, 9 Stop; off its place along its up, k its velocity */
enum { SCP_WAITBOTTOM, SCP_WAITTOP, SCP_STARTUP, SCP_STARTDOWN, SCP_UP, SCP_DOWN, SCP_UPEND, SCP_DOWNEND, SCP_DEMO, SCP_STOP };
static int st_scpress(Inst *in, StSt *g, int i)
{
    const Row *r = &sc->objs[in->row];
    float one[16], old[16];
    V3 x, z;
    row_axes(r, &x, &z);
    V3 up = vnorm(vcross(z, x));
    memcpy(old, in->m, 64);
    int st = g->st, n = g->n, next = -1;
    if (n == SCP_WAITBOTTOM || n == SCP_WAITTOP) { /* exeWait */
        if (r->sw[SW_B] >= 0 && sw_on(r, SW_B)) next = n == SCP_WAITBOTTOM ? SCP_STARTUP : SCP_STARTDOWN;
    } else if (n == SCP_STARTUP || n == SCP_STARTDOWN) { /* exeMoveStart */
        if (st == 0) { if (r->sw[SW_A] >= 0) sw_set(r, SW_A, 1); camera_shake_infinity(g, 0.15f, 1.5f); }
        if (st < 120) { pad_rumble(RUMBLE_WEAK); g->lv[0] = se_level(SE_OJ_LV_DESERT_LAND_SIGN, &in->m[12], g->lv[0]); }
        else if (st == 120) { camera_shake_stop(g); next = n == SCP_STARTUP ? SCP_UP : SCP_DOWN; }
    } else if (n == SCP_UP || n == SCP_DOWN) { /* exeMove */
        if (st == 0) { se_start(SE_OJ_DESERT_LAND_MOVE_ST, &in->m[12]); pad_rumble(RUMBLE_STRONG); g->k = n == SCP_UP ? 3.0f : -3.0f; } /* calcMoveVelocity */
        if (mario->press) next = SCP_STOP; /* tryStop */
        else {
            g->lv[1] = se_level(SE_OJ_LV_DESERT_LAND_MOVE, &in->m[12], g->lv[1]);
            if (st == 1200) {
                g->k = 0.0f; se_start(SE_OJ_DESERT_LAND_MOVE_ED, &in->m[12]);
                g->off = vmul(up, n == SCP_UP ? 3600.0f : 0.0f);
                next = n == SCP_UP ? SCP_UPEND : SCP_DOWNEND;
            }
        }
    } else if (n == SCP_UPEND || n == SCP_DOWNEND) { /* exeMoveEnd */
        if (st == 0 && r->sw[SW_A] >= 0) sw_set(r, SW_A, 0);
        if (st == 180) next = n == SCP_UPEND ? SCP_WAITTOP : SCP_WAITBOTTOM;
    } else if (n == SCP_DEMO) { /* exeDisappearDemo */
        if (st == 0) {
            render_cover(5);
            if (r->sw[SW_A] >= 0) sw_set(r, SW_A, 0);
            g->off = vmul(up, 1800.0f); g->k = 0.0f;
            obj_play(in, "moveaway", 0, 0);
            camera_shake_stop(g); camera_shake(SHAKE_NORMAL);
            se_start(SE_OJ_DESERT_LAND_MOVE_ST, &in->m[12]);
        }
        pad_rumble(RUMBLE_WEAK);
        g->lv[1] = se_level(SE_OJ_LV_DESERT_LAND_MOVE, &in->m[12], g->lv[1]);
        if (st > 0 && (!in->anim || in->anim->done)) {
            se_start(SE_OJ_DESERT_LAND_MOVE_ED, &in->m[12]);
            printf("sand capsule press ground %d: gone%c", in->row, 10);
            row_kill(in->row); game_rebind();
            return 1;
        }
    } else if (st == 30) g->k = 0.0f; /* exeStop */
    g->off = vadd(g->off, vmul(up, g->k)); /* mPosition += mVelocity */
    if (n >= SCP_STARTUP && n <= SCP_DOWN && next != SCP_UPEND && next != SCP_DOWNEND && next != SCP_STOP) { /* FallSand at _DC (makeMtxUpNoSupport, its place) */
        V3 p = vadd(row_pos(r), g->off), gu = up_at(p, up);
        basis_matrix(one, p, gu, vlen(vcross(gu, v3(0, 0, 1))) > 0.01f ? vcross(vcross(gu, v3(0, 0, 1)), gu) : v3(1, 0, 0), 0);
        fx_named("SandCapsulePressGround", "FallSand", one, NULL, g);
    }
    mat_translate_rot_scale(in->m, r->pos, r->rot, r->scale);
    in->m[12] += g->off.x; in->m[13] += g->off.y; in->m[14] += g->off.z;
    if (mario_ground == i) carry(old, in);
    if (next >= 0) { g->n = next; g->st = -1; printf("sand capsule press ground %d: nerve %d%c", in->row, next, 10); }
    return 0;
}
/* TimerMoveWall.cpp after Petari (TrialBubbleTimerMoveWallA): Wait; its SW_B coming on (listenStageSwitchOnB) ->
 * MoveFront: arg0 frames (300) at arg1 / arg0 (1000 / 300) a frame along its front (TRIBBL_T_MVWALL_ST, LV_..MV) ->
 * MoveBack the same way back -> TRIBBL_T_MVWALL_ED, Wait. n: 0 Wait, 1 front, 2 back; off its place's offset */
static void st_tmwall(Inst *in, StSt *g)
{
    const Row *r = &sc->objs[in->row];
    int timer = r->arg[0] != -1 ? r->arg[0] : 300;
    float len = r->arg[1] != -1 ? (float)r->arg[1] : 1000.0f;
    int swb = r->sw[SW_B] >= 0 && sw_on(r, SW_B);
    if (g->n == 0 && swb && !g->on) { g->n = 1; g->st = 0; printf("timer move wall %d: move%c", in->row, 10); }
    g->on = swb;
    if (g->n) {
        V3 x, z;
        row_axes(r, &x, &z);
        if (g->st == 0) se_start(SE_OJ_TRIBBL_T_MVWALL_ST, &in->m[12]);
        g->lv[0] = se_level(SE_OJ_LV_TRIBBL_T_MVWALL_MV, &in->m[12], g->lv[0]);
        g->off = vadd(g->off, vmul(vnorm(z), (g->n == 1 ? 1.0f : -1.0f) * len / timer));
        if (g->st + 1 >= timer) { /* isStep(mTimer): the velocity zeroed */
            if (g->n == 1) { g->n = 2; g->st = -1; }
            else { se_start(SE_OJ_TRIBBL_T_MVWALL_ED, &in->m[12]); g->n = 0; g->off = v3(0, 0, 0); }
        }
    }
    mat_translate_rot_scale(in->m, r->pos, r->rot, r->scale);
    in->m[12] += g->off.x; in->m[13] += g->off.y; in->m[14] += g->off.z;
}
/* RailMoveObj.cpp after Petari, its objinfo placements (DeathPromenadeMovePartsSpuareA; RailDemoMoveObj:
 * SeaBottomBigDoorA / B): MapPartsRailMover on its rail (game.c update_railers: the rail points' speeds and stops,
 * StageEffect's start / moving / stop SEs), MoveConditionType unconditional (no mappartsinfo columns), its SW_B the
 * start (initCaseUseSwitchB: Wait until listenStageSwitchOnB; mp_running). RailDemoMoveObj::tryStartMove: its
 * DemoCtrlBase first (tryStartDemo(its name), startActorCameraNoTarget, Demo's camera shaking: DemoParamCommonDataTable
 * 0.1 / 2.2, pad rumble 中 each frame; at its camera's last frame end: endDemo, endActorCamera, stopShakingCamera).
 * ponytail: tryStartDemo's scene pause for the actors not cast (no demo named after an object in the port's demo
 * executor: Mario keeps control while its camera runs) */
static const char *const st_rail_objs[] = {"DeathPromenadeMovePartsSpuareA", "SeaBottomBigDoorA", "SeaBottomBigDoorB"};
static int st_rail_obj(const char *n)
{
    for (u32 k = 0; k < sizeof st_rail_objs / sizeof *st_rail_objs; k++) if (!strcmp(n, st_rail_objs[k])) return 1 + (k > 0);
    return 0;
}
static int st_rail_go(const Inst *in) /* update_railers: may its rail mover run (RailDemoMoveObj: its demo's camera) */
{
    const char *n = sc->types + 32 * sc->objs[in->row].type;
    if (st_kind(sc->objs[in->row].type) == ST_CCM) return st_ccm_rail(in->row); /* CrystalCageMoving::control */
    if (!strcmp(n, "SpaceShipStep")) return st_sstep_rail(in->row); /* SpaceShipStep::exeMove: startAllMapPartsFunctions */
    if (!strncmp(n, "MechaKoopaPartsArm", 18)) return st_mkarm_rail(in->row); /* MechaKoopaPartsArm::exeBreak: startRailMover */
    if (st_rail_obj(n) != 2) return 1;
    StSt *g = st_get(in->row);
    if (g->n == 0) { /* tryStartMove: DemoCtrlBase::tryStart */
        g->n = 1; g->st = 0; g->on = 0;
        if (row_camset[in->row] != -1) {
            V3 up = vnorm(v3(in->m[4], in->m[5], in->m[6])), front = vnorm(v3(in->m[8], in->m[9], in->m[10]));
            g->on = camera_actor_frames(n, "", (unsigned short)row_camset[in->row]);
            camera_actor_start(n, "", (unsigned short)row_camset[in->row], up, front, v3(in->m[12], in->m[13], in->m[14]));
        }
        camera_shake_infinity(g, 0.1f, 2.2f); /* MR::Demo::isExistCameraShaking */
        printf("rail demo move obj %d: demo (%d frames)%c", in->row, g->on, 10);
    }
    if (g->n == 1) { /* DemoCtrlBase::update: the rumble, its end at the camera's frames */
        pad_rumble(RUMBLE_MIDDLE);
        if (g->st >= g->on) { camera_event_stop(); camera_shake_stop(g); g->n = 2; printf("rail demo move obj %d: demo end%c", in->row, 10); }
        g->st++;
    }
    return 1;
}
/* ManholeCover.cpp after Petari (KoopaShipManholeCover): Wait; a hip drop on it (isMsgPlayerHipDropFloor) in Wait or
 * Rattle: Open (Rotation clip, its collision off until the clip stops, then Wait); Mario's spin storm range (his spin
 * within its sensor 150 + 600, the spin's first 15 frames: isMsgSpinStormRange) in Wait: Rattle (Vibration clip,
 * SE_OJ_MANHOLE_RATTLE; past sRattleTime 45 with the clip stopped, Wait). n: 0 Wait, 1 Open, 2 Rattle.
 * Mario's upper punch (isMsgPlayerUpperPunch) in Wait or Rattle opens it too (st_manhole_upper) */
static int st_manhole_upper(int i)
{
    Inst *in = &insts[i];
    StSt *g = st_get(in->row);
    if (g->n != 0 && g->n != 2) return 0;
    if (in->kcl) g->kcl = in->kcl;
    g->n = 1; g->st = 0; obj_play(in, "rotation", 0, 0); in->kcl = NULL; /* invalidateCollisionParts */
    printf("manhole cover %d: open (upper punch)%c", in->row, 10);
    return 1;
}
static void st_manhole(Inst *in, StSt *g, int i)
{
    if (in->kcl) g->kcl = in->kcl;
    V3 p = v3(in->m[12], in->m[13], in->m[14]), mc = msens.c;
    if ((g->n == 0 || g->n == 2) && hip_hit && hip_inst == i) {
        g->n = 1; g->st = 0; obj_play(in, "rotation", 0, 0); in->kcl = NULL; /* invalidateCollisionParts */
        printf("manhole cover %d: open%c", in->row, 10);
    } else if (g->n == 0 && mario->spin_timer > 0 && mario->spin_t < 15 && vlen(vsub(mc, p)) < 150.0f + 600.0f) {
        g->n = 2; g->st = 0; obj_play(in, "vibration", 0, 0); se_start(SE_OJ_MANHOLE_RATTLE, &in->m[12]);
        printf("manhole cover %d: rattle%c", in->row, 10);
    }
    int stopped = !in->anim || in->anim->done;
    if (g->n == 1) {
        in->kcl = NULL;
        if (g->st > 0 && stopped) { in->kcl = g->kcl; g->n = 0; } /* validateCollisionParts */
    } else if (g->n == 2 && g->st > 45 && stopped) g->n = 0;
}
/* LargeChain.cpp / LargeChainParts.cpp after Petari: arg0 / sPartsLength 200 parts (LargeChain, its collision), part i
 * at its place + (0, 200 i, 0) with its rotation (the row's own instance is part 0), a LargeChainFixPoint (slice.py
 * EXTRA) on part 0 (固定鎖 下) and one 200 over the last with its rotation + (180, 90, 0) (固定鎖 上); useStageSwitchSleep.
 * Its demo's action (registerDemoActionNerve: st_cast_hook): Break: every sBreakInterval 5 frames the next part
 * breaks (the lower fixed point with the first, the upper with the last: LargeChainParts::kill: its Break effect,
 * SE_OJ_LARGE_CHAIN_BREAK), at the last the chain is killed. StSt: n 1 Break, on the parts broken */
/* WatchTowerRotateStep.cpp after Petari: its model turned about its front (mRotateVec, its up, rotateVecDegree'd:
 * makeMtxFrontUpPos), its four WatchTowerRotateStepLift PartsModels (slice.py EXTRA, their collision) at its joints
 * WindmillLift01-04 (the model's JNT1: (1300, 0, 0), (-1300, 0, 0), (0, 1300, 0), (0, -1300, 0)) with its placed
 * rotation (mIsCalcOwnMtx off: LiveActor::calcAndSetBaseMtx). A demo cast waits (Wait) until its demo's MoveStart
 * (registerDemoActionNerve: st_cast_hook): SE_SY_READ_RIDDLE_S, SE_OJ_WATCH_TOWER_START, 180 frames turning
 * getEaseInValue(step, 0, sRotateSpeed 0.3, 180) a frame; then Move: 0.3 a frame. SE_OJ_LV_WATCH_TOWER_ROTATE while
 * it turns. Mario on it or a lift is carried. StSt: n 0 Wait, 1 MoveStart, 2 Move; k its angle (degrees).
 * ponytail: the lifts' shadow volumes (initShadowVolumeBox 600 x 200 x 400) not drawn */
static const float st_wt_joint[4][3] = {{1300.0f, 0, 0}, {-1300.0f, 0, 0}, {0, 1300.0f, 0}, {0, -1300.0f, 0}};
static void st_wt_matrix(const Row *r, float ang, float m[16]) /* calcAndSetBaseMtx */
{
    float base[16], rz[16];
    mat_translate_rot_scale(base, r->pos, r->rot, r->scale);
    float t = ang * 0.0174533f, c = cosf(t), s = sinf(t);
    mat_identity(rz); /* about its own Z (its front) */
    rz[0] = c; rz[1] = s; rz[4] = -s; rz[5] = c;
    mat_mul(m, base, rz);
}
static void st_wt_lift(const Row *r, const float tm[16], int k, float m[16]) /* attachLift: the joint's place, its rotation */
{
    mat_translate_rot_scale(m, r->pos, r->rot, r->scale); /* (PartsModel: the host's rotation and scale) */
    const float *j = st_wt_joint[k];
    m[12] = tm[0] * j[0] + tm[4] * j[1] + tm[8] * j[2] + tm[12];
    m[13] = tm[1] * j[0] + tm[5] * j[1] + tm[9] * j[2] + tm[13];
    m[14] = tm[2] * j[0] + tm[6] * j[1] + tm[10] * j[2] + tm[14];
}
static void st_wt_rebind(const Scene *s) /* game_rebind_: the lifts as instances */
{
    for (u32 q = 0; q < s->nobjs && ninsts + 4 < insts_cap; q++) {
        const Row *r = &s->objs[q];
        if (strcmp(s->types + 32 * r->type, "WatchTowerRotateStep") || !row_shown((int)q)) continue;
        const Model *md = scene_model(s, "WatchTowerRotateStepLift");
        if (!md) continue;
        float tm[16];
        st_wt_matrix(r, st_get((int)q)->k, tm);
        for (int k = 0; k < 4; k++) {
            Inst *in = &insts[ninsts++];
            memset(in, 0, sizeof *in);
            in->md = md; in->row = (int)q; in->zone = r->zone; in->kmove = in->kparent = -1;
            in->kcl = scene_kcl(s, "WatchTowerRotateStepLift");
            st_wt_lift(r, tm, k, in->m);
            in->s = r->scale[0]; in->reach = md->radius * in->s;
        }
    }
}
/* HatchWaterPlanet.cpp (smg-native MapObj; OceanFloaterLandGalaxy's WaterShellZone): Wait until its demo
 * (水殻惑星開く, its cast's action nerve: st_cast_hook) sets Open: at its first step its BCK HatchWaterPlanet once and
 * its BTK (looping), SE_OJ_HATCH_WATER_PNT_ST; SE_OJ_LV_HATCH_WATER_PNT_OP while the BCK plays; at its end
 * SE_OJ_HATCH_WATER_PNT_ED and SE_SY_READ_RIDDLE_S, then WaitAfterOpen: its collision HatchWaterPlanetBefore swapped
 * for HatchWaterPlanetAfter (slice.py KCL_MAIN / KCL_PARTS "HatchWaterPlanet#After"). g->n 0 Wait, 1 Open, 2 after;
 * g->t2 the BTK's frame. ponytail: its LodCtrlPlanet's low model (HatchWaterPlanetLow at BCK frame 1) not switched */
static void st_hatch(Inst *in, StSt *g)
{
    if (!in->md || in->kparent >= 0) return;
    if (g->n == 0) { st_btk_set(in->md, 0.0f); return; }
    if (g->n == 1 && g->st == 0) {
        obj_start(in, "HatchWaterPlanet");
        se_start(SE_OJ_HATCH_WATER_PNT_ST, &in->m[12]);
    }
    st_btk_set(in->md, (float)(g->t2++ % 1000)); /* its BTK: 1000 frames, repeating */
    if (g->n == 1) {
        g->lv[0] = se_level(SE_OJ_LV_HATCH_WATER_PNT_OP, &in->m[12], g->lv[0]);
        if (g->st++ > 0 && (!in->anim || in->anim->done)) { /* isBckStopped */
            se_start(SE_OJ_HATCH_WATER_PNT_ED, &in->m[12]);
            se_start(SE_SY_READ_RIDDLE_S, NULL);
            g->n = 2;
            printf("hatch water planet %d: open%c", in->row, 10);
        }
    }
    if (g->n == 2) { /* invalidateCollisionParts(this), validateCollisionParts(After): set each frame (a rebind remakes
                      * the instance with its own KCL and clip) */
        if (!g->kcl) g->kcl = scene_kcl(sc, "HatchWaterPlanet#After");
        if (g->kcl) in->kcl = g->kcl;
        if (in->anim && !in->anim->done) { obj_start(in, "HatchWaterPlanet"); in->anim->frame = (float)anim_length(in->anim); }
    }
}
static void st_wtower(Inst *in, StSt *g, int i)
{
    const Row *r = &sc->objs[in->row];
    if (in->md != scene_model(sc, "WatchTowerRotateStep")) return; /* (its lifts: placed by the tower's instance) */
    if (!g->on) { /* init: Move unless a demo cast (tryRegisterDemoCast) */
        g->on = 1; g->n = 2;
        for (int d = 0; d < ndemos; d++) for (int c = 0; c < demos[d].h->ncast; c++) if (demos[d].cast[c] == in->row) g->n = 0;
        printf("watch tower %d: %s%c", in->row, g->n ? "Move" : "Wait (demo cast)", 10);
    }
    if (g->n == 0) return;
    float d = 0.3f; /* sRotateSpeed */
    if (g->n == 1) {
        if (g->t2 == 0) { se_start(SE_SY_READ_RIDDLE_S, NULL); se_start(SE_OJ_WATCH_TOWER_START, &in->m[12]); }
        d = 0.3f * (1.0f - cosf(g->t2 / 180.0f * 1.5707963f)); /* getEaseInValue(step, 0, 0.3, 180) */
        if (++g->t2 >= 180) { g->n = 2; printf("watch tower %d: Move, %.1f turned%c", in->row, g->k + d, 10); } /* isStep(sStepForMoveStart) */
    }
    g->lv[0] = se_level(SE_OJ_LV_WATCH_TOWER_ROTATE, &in->m[12], g->lv[0]);
    g->k = fmodf(g->k + d, 360.0f);
    float old[16], tm[16];
    memcpy(old, in->m, 64);
    st_wt_matrix(r, g->k, tm);
    memcpy(in->m, tm, 64);
    if (mario_ground == i) carry(old, in);
    for (int j = 0, k = 0; j < ninsts && k < 4; j++) { /* attachLift */
        Inst *l = &insts[j];
        if (l->row != in->row || l == in) continue;
        memcpy(old, l->m, 64);
        st_wt_lift(r, tm, k++, l->m);
        if (mario_ground == j) carry(old, l);
    }
}
static void st_chain_rebind(const Scene *s) /* game_rebind_: its parts as instances (the unbroken ones) */
{
    for (u32 q = 0; q < s->nobjs && ninsts + 32 < insts_cap; q++) {
        const Row *r = &s->objs[q];
        if (strcmp(s->types + 32 * r->type, "LargeChain") || !row_shown((int)q)) continue;
        const Model *ml = scene_model(s, "LargeChain"), *mf = scene_model(s, "LargeChainFixPoint");
        int n = r->arg[0] > 0 ? (int)(r->arg[0] / 200.0f) : 0, broken = st_get((int)q)->on;
        for (int k = 0; k <= n; k++) { /* k 0: the lower fixed point, 1 .. n - 1 parts, n: the upper fixed point */
            const Model *md = k == 0 || k == n ? mf : ml;
            if (!md || (k < n ? k : n - 1) < broken || (k == 0 && broken > 0)) continue;
            float pos[3] = {r->pos[0], r->pos[1] + 200.0f * (k == n ? n - 1 : k), r->pos[2]}, rot[3] = {r->rot[0], r->rot[1], r->rot[2]};
            if (k == n) { pos[1] += 200.0f; rot[1] += 90.0f; rot[0] += 180.0f; }
            Inst *in = &insts[ninsts++];
            memset(in, 0, sizeof *in);
            in->md = md; in->row = (int)q; in->zone = r->zone; in->kmove = in->kparent = -1;
            in->kcl = scene_kcl(s, md == mf ? "LargeChainFixPoint" : "LargeChain");
            mat_translate_rot_scale(in->m, pos, rot, r->scale);
            in->s = r->scale[0]; in->reach = md->radius * in->s;
        }
    }
}
static int st_chain(Inst *in, StSt *g) /* 1: rebound */
{
    if (in->md != scene_model(sc, "LargeChain") || in->m[13] != sc->objs[in->row].pos[1]) return 0; /* part 0 (the row's own) runs it */
    if (g->on > 0) { in->invisible = 1; in->kcl = NULL; }
    if (g->n != 1 || g->st % 5) return 0;
    int n = sc->objs[in->row].arg[0] > 0 ? (int)(sc->objs[in->row].arg[0] / 200.0f) : 0, step = g->st / 5;
    float m[16];
    memcpy(m, in->m, 64);
    m[13] += 200.0f * step;
    fx_named("LargeChain", "Break", m, NULL, g); /* LargeChainParts::kill */
    se_start(SE_OJ_LARGE_CHAIN_BREAK, &m[12]);
    if (step == 0 || step == n - 1) { /* exeBreak: the lower fixed point goes with part 0, else the upper one (200 over the last part) with the last: each its own kill */
        if (step) m[13] += 200.0f;
        fx_named("LargeChain", "Break", m, NULL, NULL);
        se_start(SE_OJ_LARGE_CHAIN_BREAK, &m[12]);
    }
    g->on = step + 1;
    printf("large chain %d: part %d broken%c", in->row, step, 10);
    if (step >= n - 1) { g->n = 2; row_kill(in->row); }
    g->st++;
    game_rebind();
    return 1;
}
static int st_cast_hook(int row, int type, int part) /* dx_cast_hook: the demo actions of these classes */
{
    (void)part;
    if (type == 2 && !strcmp(sc->types + 32 * sc->objs[row].type, "SunkenShip")) { /* SimpleBreakableObj: isDemoCast:
        * tryRegisterDemoActionFunctor(setStateBreak) */
        const Inst *in = row_inst(row);
        if (in && !row_dead[row]) { /* startBreak: the riddle SE (arg4 1, a riddle type stop), tryStartBreak: its StageEffect stop SE */
            printf("sunken ship %d: break (demo)%c", row, 10);
            if (sc->objs[row].arg[4] == 1) se_start(SE_SY_READ_RIDDLE_S, NULL);
            se_start(SE_OJ_SUNKEN_SHIP_BREAK, &in->m[12]);
            break_inst(in, 1); game_rebind();
        }
        return 1;
    }
    if (type == 3 && st_kind(sc->objs[row].type) == ST_FLOATERU) { /* registerDemoActionNerve: HostTypeMove */
        StSt *g = st_get(row);
        if (g->n != FU_MOVE) { g->n = FU_MOVE; g->st = 0; }
        return 1;
    }
    if (type == 3 && st_kind(sc->objs[row].type) == 125) { /* ST_HATCH: registerDemoActionNerve Open */
        StSt *g = st_get(row);
        if (g->n == 0) { g->n = 1; g->st = 0; printf("hatch water planet %d: Open (demo)%c", row, 10); }
        return 1;
    }
    if (type == 3 && st_kind(sc->objs[row].type) == ST_WTOWER) { /* registerDemoActionNerve: MoveStart */
        StSt *g = st_get(row);
        if (g->n == 0) { g->n = 1; g->t2 = 0; printf("watch tower %d: MoveStart (demo)%c", row, 10); }
        return 1;
    }
    if (type == 3 && st_kind(sc->objs[row].type) == ST_CCM) { /* registerDemoActionNerve: DemoTicoMove */
        st_ccm_action(row);
        return 1;
    }
    if (type == 3 && st_kind(sc->objs[row].type) == 113) { st_mkhead_action(row, part); return 1; } /* MechaKoopaPartsHead */
    if (type == 3 && st_kind(sc->objs[row].type) == ST_SCPRESS) { /* tryRegisterDemoActionNerve: DisappearDemo */
        StSt *g = st_get(row);
        if (g->n != SCP_DEMO) { g->n = SCP_DEMO; g->st = 0; }
        return 1;
    }
    if (type == 3 && st_kind(sc->objs[row].type) == ST_CHAIN) { st_get(row)->n = 1; st_get(row)->st = 0; printf("large chain %d: break%c", row, 10); return 1; }
    if (type == 3 && st_kind(sc->objs[row].type) == ST_SHELLTOWER) {
        StSt *g = st_get(row);
        g->n = LST_DEMO; g->st = 0;
        printf("lava shell tower %d: demo%c", row, 10);
        return 1;
    }
    if (type == 0 && st_kind(sc->objs[row].type) == ST_TIMER) { /* the demo's appear: SimpleTimerObj::appear */
        StSt *g = st_get(row);
        g->n = 1; g->st = 0; g->on = 1; g->t2 = sc->objs[row].arg[7] != -1 ? sc->objs[row].arg[7] : 600; /* mTimeLimit (arg7) */
        printf("timer obj %d: appear, %d frames%c", row, g->t2, 10);
        return 0; /* (dx_cast_hook's own appear cases go on) */
    }
    return 0;
}
/* SimpleTimerObj.cpp after Petari (HeavenlyBeachTimerStepA / B: casts their HipDropTimerSwitch's demo makes appear):
 * appear (MapObjActor::appear: its Appear effect, the StageEffect start SE SE_OJ_O_APPEAR_BRDG_APPEAR), Timer: arg7
 * (sDefaultTimeLimit 600) frames left; at sBlinkTime (120) left FlashingCtrl::start(120): not drawn on the even
 * intervals (10 frames, 5 under 90) of its timer, drawn in demos; at 0 kill: the Appear effect, dead (its collision
 * with it). g->n 1 Timer, g->on its appear to do, g->t2 mTimeLeft. ponytail: its shadow (validateShadow) not drawn */
static int st_timer(Inst *in, StSt *g)
{
    const char *n = sc->types + 32 * sc->objs[in->row].type;
    if (g->n != 1) return 0;
    if (g->on) { /* appear */
        g->on = 0;
        fx_named(n, "Appear", in->m, NULL, NULL);
        se_start(SE_OJ_O_APPEAR_BRDG_APPEAR, &in->m[12]);
    }
    g->t2--; /* control */
    int ft = g->t2 - 1; /* FlashingCtrl::movement after it: started at 120, one less each frame */
    in->invisible = g->t2 <= 120 && ft > 0 && !dx.on && !((ft / (ft < 90 ? 5 : 10)) & 1); /* isNowOn: offEntryDrawBuffer */
    if (g->t2 > 0) return 0;
    fx_named(n, "Appear", in->m, NULL, NULL); /* kill */
    g->n = 0;
    row_kill(in->row);
    printf("timer obj %d: time up, killed%c", in->row, 10);
    game_rebind();
    return 1;
}
/* WaterfallCaveCover.cpp after Petari: Wait; a thrown shell in its body sensor (500 about it, the shell's 50:
 * isMsgJetTurtleAttack) -> Break: its sensor and collision off, MapObjActorUtil::startBreak (its ModelObj
 * WaterfallCaveCoverBreak plays Break, its own model hidden), startRumbleWithShakeCameraStrong(中, 弱, 1000, far),
 * SE_OJ_WATERFALL_COVER_BREAK; at step 90 SE_SY_READ_RIDDLE_S; at the break clip's end kill (its SW_DEAD).
 * g->n 0 Wait, 1 Break, 2 gone */
static void st_wcc_break(Inst *in, StSt *g)
{
    g->n = 1; g->st = 0;
    V3 p = v3(in->m[12], in->m[13], in->m[14]);
    float d = vlen(vsub(mario->pos, p));
    if (d <= 1000.0f) { pad_rumble(RUMBLE_MIDDLE); camera_shake(SHAKE_STRONG); }
    else { pad_rumble(RUMBLE_WEAK); camera_shake(SHAKE_NORMAL); }
    se_start(SE_OJ_WATERFALL_COVER_BREAK, &p.x);
    const Model *bm = scene_model(sc, "WaterfallCaveCoverBreak");
    if (bm && nwrecks < MAX_WRECKS) { /* startBreak: the ModelObj's Break */
        typeof(&wrecks[0]) w = &wrecks[nwrecks++];
        memcpy(w->m, in->m, 64);
        w->bname = "WaterfallCaveCoverBreak"; w->brk = bm; w->left = NULL; w->hide = 0;
        w->t = 0; w->row = in->row; w->p = p; w->up = up_at(p, mario->up); w->coins = w->pieces = 0;
    }
    printf("waterfall cave cover %d: break (wreck %d)%c", in->row, bm != NULL, 10);
}
static int st_wcc(Inst *in, StSt *g)
{
    if (in->kcl) g->kcl = in->kcl;
    if (g->n == 0) return 0;
    in->kcl = NULL; in->invisible = 1; /* invalidateCollisionParts, hideModel */
    if (g->st == 90) se_start(SE_SY_READ_RIDDLE_S, NULL);
    if (g->n == 1 && g->st > 0 && !wreck_on(in->row)) { /* isBreakStopped (no ModelObj: killed at once) */
        g->n = 2;
        row_kill(in->row);
        printf("waterfall cave cover %d: killed, dead switch %d%c", in->row, sc->objs[in->row].sw[SW_DEAD], 10);
        game_rebind();
        return 1;
    }
    return 0;
}
static int st_bf_jet(V3 p);
static int st_jet_hit(V3 p) /* a thrown JetTurtle at p (receiveMsgPlayerAttack isMsgJetTurtleAttack): 1 taken */
{
    if (st_bf_jet(p)) return 1; /* Balloonfish */
    for (int i = 0; i < ninsts; i++) {
        Inst *in = &insts[i];
        if (st_kind(sc->objs[in->row].type) != ST_WCC || !row_shown(in->row)) continue;
        StSt *g = st_get(in->row);
        if (g->n == 0 && vlen(vsub(p, v3(in->m[12], in->m[13], in->m[14]))) < 500.0f + 50.0f) { st_wcc_break(in, g); return 1; }
    }
    return 0;
}
/* CannonFortressBreakStep.cpp after Petari (CannonFortressBreakStepA, CannonFortressRotateBreakStepA / B / C: their
 * MapPartsRotator is update_rotors'): Wait (but the class "CannonFortressBreakStep": SE_OJ_LV_CNFORT_BKSTEP_ROT); its
 * SW_B coming on (listenStageSwitchOnB: startFall) -> FallStart (SE_OJ_CNFORT_BKSTEP_FALL_ST) -> Fall: sFallSpeed 15
 * a frame down its up (SE_OJ_LV_CNFORT_BKSTEP_FALL) for sStepForFall 350 frames -> Break (SE_OJ_CNFORT_BKSTEP_FALL_ED),
 * kill. g->n 0 Wait, 1 Fall, g->k the way down, g->on the switch seen */
static int st_cfstep(Inst *in, StSt *g, int i)
{
    const Row *r = &sc->objs[in->row];
    int swb = r->sw[SW_B] >= 0 && sw_on(r, SW_B);
    if (g->n == 0) {
        g->lv[0] = se_level(SE_OJ_LV_CNFORT_BKSTEP_ROT, &in->m[12], g->lv[0]); /* (no name is "CannonFortressBreakStep") */
        if (swb && !g->on) {
            g->n = 1; g->st = 0; g->k = 0.0f;
            se_start(SE_OJ_CNFORT_BKSTEP_FALL_ST, &in->m[12]);
            printf("cannon fortress break step %d: fall%c", in->row, 10);
        }
        g->on = swb;
        if (g->n == 0) return 0;
    }
    float old[16];
    memcpy(old, in->m, 64);
    if (!in->rotor) mat_translate_rot_scale(in->m, r->pos, r->rot, r->scale); /* (update_rotors places the rotating ones) */
    g->k += 15.0f; /* mVelocity: -sFallSpeed x its up */
    V3 up = vnorm(v3(in->m[4], in->m[5], in->m[6]));
    in->m[12] -= up.x * g->k; in->m[13] -= up.y * g->k; in->m[14] -= up.z * g->k;
    if (mario_ground == i) carry(old, in);
    g->lv[1] = se_level(SE_OJ_LV_CNFORT_BKSTEP_FALL, &in->m[12], g->lv[1]);
    if (g->st < 350) return 0; /* isStep(sStepForFall) */
    se_start(SE_OJ_CNFORT_BKSTEP_FALL_ED, &in->m[12]);
    row_kill(in->row);
    printf("cannon fortress break step %d: broken, %d down%c", in->row, (int)g->k, 10);
    game_rebind();
    return 1;
}
/* ItemAppearStone.cpp after Petari (ItemAppearStoneSpinDriver: its own BCK and its collision on joint Move, the
 * generic skinned instance): Wait: SE_OJ_LV_ITEM_APR_STONE_MV; its SW_B on: SE_OJ_ITEM_APR_STONE_BREAK, kill */
static int st_iastone(Inst *in, StSt *g)
{
    const Row *r = &sc->objs[in->row];
    g->lv[0] = se_level(SE_OJ_LV_ITEM_APR_STONE_MV, &in->m[12], g->lv[0]);
    if (r->sw[SW_B] < 0 || !sw_on(r, SW_B)) return 0;
    se_start(SE_OJ_ITEM_APR_STONE_BREAK, &in->m[12]);
    row_kill(in->row);
    printf("item appear stone %d: broken%c", in->row, 10);
    game_rebind();
    return 1;
}
/* OceanFloaterLandParts.cpp after Petari (OceanFloaterTypeU, the one class NameObjFactory makes of it): its model with
 * its anims and collision; off a rail Done, on one Wait with its MapPartsRailMover started; a demo cast
 * (tryRegisterDemoCast, g->on) gets Move from its demo's action (registerDemoActionNerve, no part). Move:
 * SE_OJ_HUGE_FLOATER_MOVE_ST and RiseBubble at its first step, SE_OJ_LV_HUGE_FLOATER_MOVE while the rail mover works
 * (game.c update_railers runs it only in Move: st_floater_rail), at the rail's end ..._MOVE_ED and RiseBubble off
 * (g->t3 mIsMoving); not a cast: SE_SY_READ_RIDDLE_S, Done; a cast: at the demo's last step SE_SY_READ_RIDDLE_S,
 * endFloatUpDemo (updateAlreadyDoneFlag フローター浮上, its SW_A on), Done. The flag already set at init
 * (setupAlreadyDoneFlag): at the rail's end (moveCoordToEndPos), its SW_A on, Done. g->n its nerve, g->t2 the flag.
 * ponytail: no LodCtrlPlanet (the zones' low packs); its ACTMES_MAPPARTS_DISAPPEAR_WITH_BLINK kill (receiveOtherMsg in
 * Move) has no sender in the port */
static int st_floater_rail(const Inst *in) /* update_railers: -1 not a floater, else may its rail mover run */
{
    if (st_kind(sc->objs[in->row].type) == 116) return st_get(in->row)->n == 2; /* ST_UFO: its mover started by exeMove */
    if (st_kind(sc->objs[in->row].type) == 117) return 1; /* GravityLight::init: mMapPartsRailMover->start(), no switch read (its rows' SW_B is not the class's) */
    if (st_kind(sc->objs[in->row].type) != ST_FLOATERU) return -1;
    return st_get(in->row)->n == FU_MOVE;
}
static void st_floater_u(Inst *in, StSt *g)
{
    const Row *r = &sc->objs[in->row];
#ifdef FU_TEST /* XF=-DFU_TEST (OceanFloaterLandGalaxy/1): 200 frames in, the BreakableFixation with a dead switch broken
                * (フローター固定具１ starts); 300 frames after the floater's Done a miss: again, risen from the start */
    { static int t, d; int ct = scene_type(sc, "BreakableFixation");
      if (!seq_is_retry() && ++t == 200)
          for (u32 i = 0; ct >= 0 && i < sc->nobjs; i++)
              if ((int)sc->objs[i].type == ct && sc->objs[i].sw[SW_DEAD] >= 0 && !row_dead[i]) { row_kill((int)i); printf("fu test: fixation row %u broken%c", i, 10); }
      if (!seq_is_retry() && g->n == FU_DONE && ++d == 300) game_test_miss(0);
      { static int c; if (c++ % 120 == 0) printf("fu test: floater %d nerve %d at %.0f %.0f %.0f%c", in->row, g->n, in->m[12], in->m[13], in->m[14], 10); } }
#endif
    if (!g->n) { /* init */
        g->n = in->railer ? FU_WAIT : FU_DONE; /* isConnectedWithRail: initMoveType, else Done */
        g->t2 = -1;
        for (int d = 0; d < ndemos && in->railer; d++) /* tryRegisterDemoCast: mIsRegisteredDemo */
            for (int c = 0; c < demos[d].h->ncast; c++) if (demos[d].cast[c] == in->row) g->on = 1;
        int was = 0;
        g->t2 = seq_done_setup("フローター浮上", r->zone, r->l_id, &was);
        if (was) {
            if (in->railer) { /* moveCoordToEndPos, moveTransToCurrentRailPos */
                const unsigned char *e = in->railer;
                u32 np = *(const u32 *)(e + 8), nr = *(const u32 *)(e + 12);
                row_coord[in->row] = *(const float *)(e + 24 + 12 * np + 12 * nr + 12 * (nr - 1));
                row_rdir[in->row] = 2;
                railer_place(in);
            }
            if (r->sw[SW_A] >= 0) sw_set(r, SW_A, 1);
            g->n = FU_DONE;
            printf("ocean floater %d: フローター浮上 already done%c", in->row, 10);
        }
        g->st = 0;
        return;
    }
    if (g->n != FU_MOVE) return;
    if (g->st++ == 0) {
        se_start(SE_OJ_HUGE_FLOATER_MOVE_ST, &in->m[12]);
        g->t3 = 0;
        printf("ocean floater %d: move%c", in->row, 10);
    }
    if (!g->t3) {
        g->lv[0] = se_level(SE_OJ_LV_HUGE_FLOATER_MOVE, &in->m[12], g->lv[0]);
        fx_named("OceanFloaterTypeU", "RiseBubble", in->m, NULL, g); /* emitEffect .. deleteEffect */
    }
    if (row_rdir[in->row] == 2 && !g->t3) { /* !isWorking: the rail's end */
        se_start(SE_OJ_HUGE_FLOATER_MOVE_ED, &in->m[12]);
        g->t3 = 1;
        printf("ocean floater %d: risen%c", in->row, 10);
        if (!g->on) { se_start(SE_SY_READ_RIDDLE_S, NULL); g->n = FU_DONE; return; }
    }
    const Demo *d = dx.on ? &demos[dx.cur] : NULL;
    if (g->on && (!d || (dx.part == d->h->nparts - 1 && dx.step >= d->parts[dx.part].total - 1))) { /* isDemoLastStep (or the demo over) */
        se_start(SE_SY_READ_RIDDLE_S, NULL);
        if (g->t2 >= 0) { /* endFloatUpDemo */
            seq_done_update(g->t2, 1);
            if (r->sw[SW_A] >= 0) sw_set(r, SW_A, 1);
        }
        g->n = FU_DONE;
        printf("ocean floater %d: done, フローター浮上 set%c", in->row, 10);
    }
}
static void st_objs_update(void)
{
    static int organize = -1;
    static const Scene *seen;
    if (seen != sc) { seen = sc; organize = gd_flag_is_on("EventKinopioExplorerOrganize"); }
    for (int i = 0; i < ninsts; i++) {
        Inst *in = &insts[i];
        int k = st_kind(sc->objs[in->row].type);
        if (k == ST_NONE || k == ST_STILL) continue;
        StSt *g = st_get(in->row);
#ifdef ST_TWALL_TEST
        if (!g->st) printf("st kind %d row %d kcl %p%c", k, in->row, (const void *)in->kcl, 10);
#endif
        switch (k) {
        case ST_TWALL: st_twall(in, g); break;
        case ST_HDSTEP: st_hdstep(in, g); break;
        case ST_MARBLE: st_mp(in, i); break;
        case ST_TURTLE: case ST_SWFLOAT: st_floater(in, i, k == ST_TURTLE); break;
        case ST_MIRRORMODEL: in->invisible = 1; break; /* connectToSceneMirrorMapObjNoMovement: drawn in the mirror only
                                                         * (st_mirror_pass) */
        case ST_MIRROR: /* SimpleMirrorObj: its MirrorCamera's plane (setMirrorMapInfo); drawn by st_mirror_draw */
            in->invisible = 1;
            if (st_mir.at != sc || st_mir.inst != i) {
                float n[3], p[3];
                st_mir.at = sc; st_mir.inst = i;
                st_mir.ok = render_mirror_plane(in->md, in->m, n, p);
                st_mir.n = v3(n[0], n[1], n[2]); st_mir.p = v3(p[0], p[1], p[2]);
                printf("mirror: row %d plane %d (%.2f %.2f %.2f) at %.0f %.0f %.0f" "\n", in->row, st_mir.ok, n[0], n[1], n[2], p[0], p[1], p[2]);
            }
            break;
        case ST_UFOKC: /* UFOKinokoUnderConstruction::init: UFOKinokoLandingAstro's model (and collision) once
                        * isUFOKinokoUnderConstruction is over (EventKinopioExplorerOrganize on) */
            if (organize) {
                const Model *md = scene_model(sc, "UFOKinokoLandingAstro");
                if (md && in->md != md) { in->md = md; in->kcl = scene_kcl(sc, "UFOKinokoLandingAstro"); in->reach = md->radius * in->s; }
            }
            break;
        case ST_SHELLTOWER: st_shelltower(in, g); break;
        case ST_SURP: st_surp(in, g); break;
        case ST_LAVABALL: st_lavaball(in, g); break;
        case ST_TMWALL: st_tmwall(in, g); break;
        case ST_MANHOLE: st_manhole(in, g, i); break;
        case ST_CHAIN: if (st_chain(in, g)) return; break;
        case ST_BIGCOL: st_column(in, g); break;
        case ST_FLEX: st_flex(in, g, i); break;
        case ST_WTOWER: st_wtower(in, g, i); break;
        case ST_TIMER: if (st_timer(in, g)) return; break;
        case ST_WCC: if (st_wcc(in, g)) return; break;
        case ST_CFSTEP: if (st_cfstep(in, g, i)) return; break;
        case ST_IASTONE: if (st_iastone(in, g)) return; break;
        case ST_FLOATERU: st_floater_u(in, g); break;
        case ST_QRARROW: st_qrarrow(in, g); break;
        case ST_SCPRESS: if (st_scpress(in, g, i)) return; break;
        case ST_CCM: if (st_ccm(in, g)) return; break;
        case 110: st_sstep(in, g, i); break; /* ST_SSTEP */
        case 112: if (st_mkarm(in, g, i)) return; break; /* ST_MKARM */
        case 113: st_mkhead(in, g); break; /* ST_MKHEAD */
        case 115: /* ST_PUSH: SimpleMapObjPush::attackSensor (DangerSignBoard: MapObjActorUtil::setupInitInfoTypical's
                   * body sensor, 200 at 200 up its own Y, not scaled): sendMsgPush to the player */
            if (row_shown(in->row)) {
                V3 up = vnorm(v3(in->m[4], in->m[5], in->m[6]));
                mario_push_out(vadd(v3(in->m[12], in->m[13], in->m[14]), vmul(up, 200.0f)), 200.0f);
            }
            break;
        case 116: if (st_ufo(in, g, i)) return; break; /* ST_UFO */
        case 125: st_hatch(in, g); break; /* ST_HATCH */
        case 118: { /* ST_SWLIGHT: SwingLight::initCaseNoUseSwitchA: appearLight at once; initCaseUseSwitchA:
                     * listenStageSwitchOnA: appearLight when its SW_A comes on (for good). g->on: the light is out */
            const Row *r = &sc->objs[in->row];
            if (!g->on && (r->sw[SW_A] < 0 || sw_on(r, SW_A))) { g->on = 1; printf("swing light %d: its light appears%c", in->row, 10); }
            break;
        }
        case ST_QBOX: st_qbox(in, g); break;
        case ST_FLOAT: case ST_WFLOAT: case ST_BFLOAT: case ST_SFLOAT: st_float(in, i, k); break;
        case ST_TEXSW: { /* SimpleMapObj::init: TexChange (BTK) at arg1 (setupInitInfoTextureChangeArg1; -1 none),
                          * SimpleTextureSwitchChangeObj::changeTexture on its SW_A's rise: frame 1 for good (slice.py
                          * BRK_STEPS: "<class>~<frame>") */
            const Row *r = &sc->objs[in->row];
#ifdef ST_TEXSW_TEST /* (with ST_VISIT): every picture's SW_A on at frame 300 */
            if (game_frame == 300 && r->sw[SW_A] >= 0) { sw_set(r, SW_A, 1); printf("texsw: row %d SW_A on%c", in->row, 10); }
#endif
            if (r->sw[SW_A] >= 0 && !sw_on(r, SW_A)) g->on = 0;
            if (r->sw[SW_A] >= 0 && sw_on(r, SW_A) && !g->on) { g->on = 1; g->t2 = 1; }
            int fr = g->t2 ? 1 : r->arg[1];
            if (fr >= 0) {
                char n[40];
                snprintf(n, sizeof n, "%s~%d", sc->types + 32 * r->type, fr);
                const Model *md = scene_model(sc, n);
                if (md) in->md = md;
            }
            break;
        }
        case ST_TRIPROP: /* SeaBottomTriplePropeller::exeWait: its BCK (the class's clip), the level SE at each propeller
                          * joint (AudSeKeeper); its PropellerCap / Propeller collisions on the root and Propeller1-3
                          * (slice.py KCL_PARTS, JOINT_KCL_ONLY). ponytail: its demo's Break (kill) not registered */
            if (in->anim && in->anim->skin == in->md->skin && !in->invisible)
                for (int j = 1; j < 4 && j < (int)in->md->skin->njoints; j++) {
                    float jm[16];
                    mat_mul(jm, in->m, in->anim->world[j]);
                    g->lv[j - 1] = se_level(SE_OJ_LV_O_TRIPLE_PROP_MOVE, &jm[12], g->lv[j - 1]);
                }
            break;
        case ST_DOMEGALAXY: { /* AstroDomeDemoAstroGalaxy::init: setBrkFrameAndStop 2 with grand star 5, 1 with 3, else 0
                               * (slice.py BRK_STEPS: "<class>~<frame>") */
            char n[40];
            snprintf(n, sizeof n, "AstroDomeDemoAstroGalaxy~%d", st_grand(5) ? 2 : st_grand(3) ? 1 : 0);
            const Model *md = scene_model(sc, n);
            if (md) in->md = md;
            break;
        }
        }
        if (g->st < 0x7FFF) g->st++;
    }
}

/* BallBeamer.cpp after Petari (with RingBeam.cpp's rings, mFollowGravity _9c on): placed 50 under its row along world
 * Y; Wait (Wait clip) until Mario is within 3000 (isNearPlayer), then setupAttack (no SW_A, or SW_A on): Attack 360
 * frames: each 120 the charge level SE from 75 to 118, the Charge effect at 75, at 119 Sign, SE_EM_BALLBEAMER_ROT_HEAD
 * and the first of its 12 rings not out appears; Inter 120, then Attack again while SW_A is on (syncSwitchOnA's _90),
 * else Wait. Its SW_B: Vanish, killed with its rings. A ring (JumpBeamerBeam, its Spread clip at radius / 2000) starts
 * 75 up its Y along its Z; each frame its point _c0 goes arg0 (12) along the front kept square to the gravity ahead
 * (makeMtxUpFront), the ring's centre the foot of _c0 on the beamer's Y axis, its radius their distance (2000 at
 * most), arg1 (530) frames; Mario's sensor 5 off its circle (square to its Y) is shocked (EnemyAttackElectric); its
 * move SE at the circle's point nearest the camera. The beamer's body (120, 20 down its Y) pushes Mario, star pieces
 * bounce off it (isMsgStarPieceReflect); its collision the Head KCL at the Head joint's init pose (slice.py KCL_JOINT).
 * ponytail: no Erase BRK fade, no bloom model, no ring shadows (JumpBeamerBeamShadow / RingBeamShadowDrawer), no
 * shadow volume, no light control (the engine's shared lighting) */
#define ST_BB_MAX 8
#define ST_BB_RINGS 12
enum { BBM_WAIT, BBM_ATTACK, BBM_INTER };
typedef struct { int on, st; float rad; V3 a8, c0, ec; u32 lv; } StBbRing;
typedef struct { int row, nrv, st, on90, swa, swb; u32 lv; StBbRing b[ST_BB_RINGS]; } StBb;
static StBb st_bbs[ST_BB_MAX];
static int st_nbbs;
static const Scene *st_bb_sc;
static StBb *st_bb(int row)
{
    if (st_bb_sc != sc) { st_nbbs = 0; st_bb_sc = sc; }
    for (int k = 0; k < st_nbbs; k++) if (st_bbs[k].row == row) return &st_bbs[k];
    if (st_nbbs == ST_BB_MAX) return NULL;
    StBb *o = &st_bbs[st_nbbs++];
    memset(o, 0, sizeof *o);
    o->row = row; o->nrv = BBM_WAIT; o->st = -1;
    return o;
}
static void st_bb_nrv(StBb *o, int n) { o->nrv = n; o->st = -1; }
static void st_bb_setup_attack(StBb *o, const Row *r) /* setupAttack */
{
    if (r->sw[SW_A] < 0 || sw_on(r, SW_A)) { if (o->nrv != BBM_ATTACK) st_bb_nrv(o, BBM_ATTACK); }
}
static void st_bb_place(Inst *in) /* its matrix: the row's, 50 down world Y */
{
    const Row *r = &sc->objs[in->row];
    float p[3] = {r->pos[0], r->pos[1] - 50.0f, r->pos[2]};
    mat_translate_rot_scale(in->m, p, r->rot, r->scale);
}
static void st_bb_ring(Inst *in, StBb *o, StBbRing *b) /* RingBeam::exeSpread, attackSensor */
{
    const Row *r = &sc->objs[in->row];
    V3 bp = v3(in->m[12], in->m[13], in->m[14]), y = vnorm(v3(in->m[4], in->m[5], in->m[6]));
    float speed = r->arg[0] != -1 ? (float)r->arg[0] : 12.0f;
    int life = r->arg[1] != -1 ? r->arg[1] : 530;
    if (b->st == 0) {
        if (!star_demo) se_start(SE_EM_JUMPRING_APPEAR, &b->c0.x);
        b->a8 = vnorm(v3(in->m[8], in->m[9], in->m[10])); /* extractMtxZDir */
        b->c0 = vadd(bp, vmul(y, 75.0f));
    }
    V3 up = up_at(vadd(b->c0, vmul(b->a8, speed)), y); /* -_b4 */
    V3 f = vtangent(b->a8, up);
    if (vlen(f) > 1e-6f) b->a8 = vnorm(f); /* makeMtxUpFront(-_b4, _a8): its Z */
    b->ec = vadd(bp, vmul(y, vdot(vsub(b->c0, bp), y))); /* calcPerpendicFootToLine */
    b->c0 = vadd(b->c0, vmul(b->a8, speed));
    b->rad = vlen(vsub(b->c0, b->ec));
    if (b->rad > 2000.0f) b->rad = 2000.0f; /* setRadius */
    if (!star_demo) {
        V3 ce = vsub(cam_pos, b->ec), sp = b->ec;
        if (vlen(ce) > 1e-3f) {
            V3 h = vtangent(ce, y);
            float k = 1.0f - fabsf(vdot(y, vnorm(ce)));
            if (vlen(h) > 1e-6f) sp = vadd(b->ec, vmul(vnorm(h), b->rad * k));
        }
        b->lv = se_level(SE_EM_LV_RINGBEAM_MOVE, &sp.x, b->lv);
    }
    V3 mc = msens.c, d = vsub(mc, b->ec);
    if (vlen(d) < b->rad + HIT_BODY_R && !mario->hurt_timer && !mario_hidden) { /* the sensors meet */
        V3 h = vtangent(d, y);
        if (vlen(h) > 1e-6f && vlen(vsub(vmul(vnorm(h), b->rad), d)) <= 5.0f + HIT_BODY_R) {
            if (mario_attack(ATK_ELECTRIC, b->ec)) printf("ball beamer %d: ring shocks Mario%c", o->row, 10);
        }
    }
    if (++b->st > life) b->on = 0; /* isGreaterEqualStep(mLife): kill */
}
static void st_bbeamers_update(void)
{
    for (int i = 0; i < ninsts; i++) {
        Inst *in = &insts[i];
        const Row *r = &sc->objs[in->row];
        if (row_dead[in->row] || strcmp(sc->types + 32 * r->type, "BallBeamer")) continue;
        StBb *o = st_bb(in->row);
        if (!o) continue;
        st_bb_place(in);
        int swa = r->sw[SW_A] >= 0 && sw_on(r, SW_A), swb = r->sw[SW_B] >= 0 && sw_on(r, SW_B);
        if (swa && !o->swa) { o->on90 = 1; st_bb_setup_attack(o, r); } /* syncSwitchOnA */
        if (!swa && o->swa) o->on90 = 0;                                /* syncSwitchOffA */
        o->swa = swa;
        if (swb && !o->swb) { /* syncSwitchOnB: Vanish, kill (and its rings) */
            fx_named("BallBeamer", "Vanish", in->m, in->anim ? (const float (*)[16])in->anim->world : NULL, NULL);
            for (int b = 0; b < ST_BB_RINGS; b++) o->b[b].on = 0;
            o->swb = 1;
            printf("ball beamer %d: vanish%c", in->row, 10);
            row_kill(in->row);
            continue;
        }
        o->swb = swb;
        int st = ++o->st;
        switch (o->nrv) {
        case BBM_WAIT:
            if (st == 0) obj_play(in, "Wait", 1, 0);
            if (vlen(vsub(mario->pos, v3(in->m[12], in->m[13], in->m[14]))) < 3000.0f) st_bb_setup_attack(o, r);
            break;
        case BBM_ATTACK:
            if (st >= 360) { st_bb_nrv(o, BBM_INTER); break; }
            if (st % 120 >= 75 && st % 120 < 119) o->lv = se_level(SE_EM_LV_RINGBEAM_CHARGE, &in->m[12], o->lv);
            if (st % 120 == 75) fx_named("BallBeamer", "Charge", in->m, in->anim ? (const float (*)[16])in->anim->world : NULL, NULL);
            if (st % 120 == 119) {
                obj_play(in, "Sign", 0, 0);
                se_start(SE_EM_BALLBEAMER_ROT_HEAD, &in->m[12]);
                for (int b = 0; b < ST_BB_RINGS; b++) /* tryAttack */
                    if (!o->b[b].on) { memset(&o->b[b], 0, sizeof o->b[b]); o->b[b].on = 1; printf("ball beamer %d: ring %d%c", in->row, b, 10); break; }
            }
            break;
        case BBM_INTER:
            if (st >= 120) st_bb_nrv(o, o->on90 ? BBM_ATTACK : BBM_WAIT);
            break;
        }
        for (int b = 0; b < ST_BB_RINGS; b++) if (o->b[b].on) st_bb_ring(in, o, &o->b[b]);
        /* attackSensor: its body pushes Mario (sendMsgPush) */
        V3 y = vnorm(v3(in->m[4], in->m[5], in->m[6])), body = vsub(v3(in->m[12], in->m[13], in->m[14]), vmul(y, 20.0f));
        V3 mc = msens.c, out = vtangent(vsub(mc, body), mario->up);
        float l = vlen(out), want = 120.0f + 35.0f;
        if (vlen(vsub(mc, body)) < 120.0f + HIT_BODY_R && l > 1e-3f && l < want) mario->pos = vadd(mario->pos, vmul(out, (want - l) / l));
    }
}
static int st_bf_shot(V3 p);
static int st_shot(V3 p) /* a star piece: BallBeamer's body reflects it (receiveMsgPlayerAttack) */
{
    if (st_bf_shot(p)) return 1; /* Balloonfish */
    for (int k = 0; k < st_nbbs && st_bb_sc == sc; k++) {
        const Inst *in = row_inst(st_bbs[k].row);
        if (!in || row_dead[in->row]) continue;
        V3 body = vsub(v3(in->m[12], in->m[13], in->m[14]), vmul(vnorm(v3(in->m[4], in->m[5], in->m[6])), 20.0f));
        if (vlen(vsub(p, body)) < 120.0f + 30.0f) return 1;
    }
    return 0;
}
static void st_bbeamers_draw(void)
{
    if (!m_rbeam || !m_rbeam->skin || st_bb_sc != sc) return;
    for (int k = 0; k < st_nbbs; k++) {
        StBb *o = &st_bbs[k];
        const Row *r = &sc->objs[o->row];
        if (!row_shown(o->row)) continue;
        Anim *a = NULL;
        for (int b = 0; b < ST_BB_RINGS; b++) {
            const StBbRing *q = &o->b[b];
            if (!q->on) continue;
            if (!a && !(a = obj_anim(16 * (int)sc->nobjs + o->row, m_rbeam, "JumpBeamerBeam"))) return; /* (one pose drawn for each ring in turn) */
            if (a->clip_id < 0 || strcmp(sc->clips[a->clip_id].name, "jumpbeamerbeam/spread")) anim_start(a, "jumpbeamerbeam/spread", 0);
            a->speed = 0.0f; a->frame = q->rad / 2000.0f * (float)anim_length(a); /* setBckFrameAndStop */
            anim_update(a);
            float m[16];
            mat_translate_rot_scale(m, r->pos, r->rot, r->scale);
            m[12] = q->ec.x; m[13] = q->ec.y; m[14] = q->ec.z;
            draw_skin(m_rbeam, m, a);
        }
    }
}

/* SubmarineVolcanoBigColumn.cpp after Petari (SubmarineVolcanoBigColumn; SubmarineVolcanoSmallColumn is placed
 * nowhere): Wait; SkeletalFishBossBattleDirector::tryColumnCollision: the boss head's body sensor (400) striking its
 * collision (checkStrikeBall) sends it an enemy attack: Break: startRumbleWithShakeCameraWeak 強 / 弱 within 800 / any,
 * its model hidden, its collision off, its break model (<name>Break, slice.py EXTRA) out playing Break,
 * SE_OJ_SMN_VOLC_COL_L_BREAK; killed once that clip stops. StSt n: 0 Wait, 1 Break */
static const Model *st_col_break(void) { return scene_model(sc, "SubmarineVolcanoBigColumnBreak"); }
static void st_column_strike(V3 c, float r) /* tryColumnCollision */
{
    Hit h[8];
    int n = kcl_query(c, r, h, 8);
    for (int j = 0; j < n; j++) {
        if (h[j].inst < 0) continue;
        Inst *in = &insts[h[j].inst];
        if (strcmp(sc->types + 32 * sc->objs[in->row].type, "SubmarineVolcanoBigColumn")) continue;
        StSt *g = st_get(in->row);
        if (g->n) continue; /* receiveMsgEnemyAttack: Wait only */
        g->n = 1; g->st = 0;
        rumble_shake_weak(v3(in->m[12], in->m[13], in->m[14]), RUMBLE_STRONG, RUMBLE_WEAK, 800.0f, 3.4e38f);
        in->invisible = 1; in->kcl = NULL; /* hideModel, invalidateHitSensors, invalidateCollisionParts */
        se_start(SE_OJ_SMN_VOLC_COL_L_BREAK, &in->m[12]);
        printf("submarine volcano big column %d: break%c", in->row, 10);
        return; /* (one a frame) */
    }
}
static void st_column(Inst *in, StSt *g)
{
    if (g->n != 1) return;
    in->invisible = 1; in->kcl = NULL; /* (kept over a rebind) */
    const Model *md = st_col_break();
    Anim *a = md && md->skin ? obj_anim(16 * (int)sc->nobjs + in->row, md, "SubmarineVolcanoBigColumnBreak") : NULL;
    if (a && g->st == 0) anim_play(a, "submarinevolcanobigcolumnbreak/break", 1.0f, 0, 0); /* startBck(mBreakModel, Break) */
    else if (a) anim_update(a);
    if (!a || (g->st > 0 && a->done)) { g->n = 2; row_kill(in->row); printf("submarine volcano big column %d: gone%c", in->row, 10); }
}
static void st_columns_draw(void)
{
    const Model *md = st_col_break();
    if (!md || !md->skin) return;
    for (int i = 0; i < ninsts; i++) {
        Inst *in = &insts[i];
        if (st_kind(sc->objs[in->row].type) != ST_BIGCOL || st_get(in->row)->n != 1) continue;
        Anim *a = obj_anim(16 * (int)sc->nobjs + in->row, md, "SubmarineVolcanoBigColumnBreak");
        if (a) draw_skin(md, in->m, a); /* (its base matrix, the column's) */
    }
}

/* CrystalCageMoving.cpp after Petari (1 placed: MarioLancherLecture3Zone, BattleShipGalaxy): a MapObjActor on its
 * rail (setupRailMover only: update_railers, stopped while isNerveTypeEnd; no rotator though its row has a
 * RotateSpeed), Wait clip, a Tico inside (ModelObj "Tico", scale 3) on its joint 0 moved by sDummyModelOffset
 * (0, -150, 0). Its Body (350 at its place; once the outside is broken 30 at the foot of Mario's place on its joint's
 * Y within 450 - 30 either way) touched by Mario bound in a rush (MarioActor::attackOrPushSensorInRush:
 * ACTMES_RUSH_PLAYER_TOUCH; here the MarioLauncher's flight) is crashMario: a very strong rumble and shake; the
 * outside broken (_108): BreakSmall; else the sensors under 30 apart and Mario under 450 from it: BreakAll; else
 * BreakBig (CoreWait, its actor camera for the nerve, the sensor 30, _108, BreakOutside, ..._BREAK_EDG; step 10:
 * WaitSmall). BreakSmall / BreakAll: startBreakDemo (..._TICO_APR, 脱出スピドラ出現 from its part クリスタル破壊 (1),
 * hidden, the Tico's scale 1), BreakInside (BreakAll: both effects), ..._BREAK_CNT / _ALL. The demo's action nerve
 * (チコ出現): DemoTicoMove (Fly, SE_SM_TICO_SPIN, the Tico from its place to the cage's first place _FC over 30),
 * DemoTicoStop (its base matrix at _FC, the clip at 1.5, 30), DemoTicoChange (Metamorphosis at 1.5,
 * SE_SM_TICO_METAMORPHOSE; at its end killed, the Tico with it). StSt: n its nerve, st its step, on _108.
 * ponytail: one a scene (st_ccm_s); the Tico yellow (ColorChange's frame 0 is not set: the pack's default), playing
 * its Wait until the demo (obj_anim's: a ModelObj without a clip of its own name stays in its bind pose) and drawn
 * after the map objects, not in DrawBufferType_CrystalItem's order; no star pointer target */
enum { CCM_WAITBIG, CCM_BREAKBIG, CCM_WAITSMALL, CCM_BREAKSMALL, CCM_BREAKALL, CCM_TICOMOVE, CCM_TICOSTOP, CCM_TICOCHANGE, CCM_DEAD };
static struct { const Scene *at; int row, demo; float m[16], scale; V3 fc; } st_ccm_s = {NULL, -1, -1, {0}, 3.0f, {0, 0, 0}}; /* _C8, the Tico's scale, _FC */
static int st_ccm_end(int n) { return n == CCM_BREAKBIG || (n >= CCM_BREAKSMALL && n <= CCM_TICOCHANGE); } /* isNerveTypeEnd */
static Anim *st_ccm_anim(int row)
{
    const Model *md = scene_model(sc, "Tico");
    return md && md->skin ? obj_anim(23 * (int)sc->nobjs + row, md, "Tico") : NULL;
}
static void st_ccm_set(StSt *g, int n) { g->n = n; g->st = -1; printf("crystal cage moving %d: nerve %d%c", g->row, n, 10); }
static int st_ccm_rail(int row) { return !st_ccm_end(st_get(row)->n); } /* update_railers: MapObjActor::control runs */
static void st_ccm_action(int row) { StSt *g = st_get(row); if (g->n == CCM_BREAKSMALL || g->n == CCM_BREAKALL) st_ccm_set(g, CCM_TICOMOVE); }
static void st_ccm_fx(const Inst *in, const char *name) { fx_named("CrystalCageMoving", name, in->m, NULL, NULL); }
static void st_ccm_break_demo(Inst *in) /* startBreakDemo */
{
    se_start(SE_OJ_CRY_CAGE_MV_TICO_APR, &in->m[12]);
    if (st_ccm_s.demo >= 0) dx_request_at(st_ccm_s.demo, 1); /* requestStartTimeKeepDemo(脱出スピドラ出現, クリスタル破壊) */
    in->invisible = 1; /* hideModel */
    st_ccm_s.scale = 1.0f;
}
static int st_ccm(Inst *in, StSt *g) /* 1: the instances were bound again */
{
    V3 pos = v3(in->m[12], in->m[13], in->m[14]);
    float jm[16]; /* getJointMtx(this, 0) */
    if (in->anim && in->anim->skin) mat_mul(jm, in->m, in->anim->world[0]); else memcpy(jm, in->m, 64);
    if (st_ccm_s.at != sc || st_ccm_s.row != in->row) { /* init */
        st_ccm_s.at = sc; st_ccm_s.row = in->row; st_ccm_s.fc = pos; st_ccm_s.scale = 3.0f; st_ccm_s.demo = -1;
        for (int d = 0; d < ndemos; d++) if (!strcmp(demos[d].h->name, "脱出スピドラ出現")) st_ccm_s.demo = d;
        in->rotor = 0; /* (setupRailMover only) */
        obj_play(in, "wait", 1, 0);
        g->n = CCM_WAITBIG; g->st = 0; g->on = 0;
        printf("crystal cage moving %d: demo %d, clips %d, tico %d%c", in->row, st_ccm_s.demo, in->anim != NULL, scene_model(sc, "Tico") != NULL, 10);
    }
    if (g->n == CCM_DEAD) return 0;
    Anim *a = st_ccm_anim(in->row);
    if (g->st < 0) g->st = 0; /* a nerve set outside this update (st_ccm_action); st_objs_update steps it */
    int st = g->st, played = 0;
    if (g->n >= CCM_BREAKSMALL) in->invisible = 1; /* (kept over a rebind) */
    switch (g->n) {
    case CCM_BREAKBIG:
        if (st == 0) {
            obj_play(in, "corewait", 1, 0);
            if (row_camset[in->row] != -1) /* startActorCameraNoTarget */
                camera_actor_start("CrystalCageMoving", "", (unsigned short)row_camset[in->row], vnorm(v3(in->m[4], in->m[5], in->m[6])), vnorm(v3(in->m[8], in->m[9], in->m[10])), pos);
            g->on = 1; /* setSensorRadius(body, 30), _108 */
            st_ccm_fx(in, "BreakOutside");
            se_start(SE_OJ_CRY_CAGE_MV_BREAK_EDG, &in->m[12]);
        }
        if (st == 10) {
            if (row_camset[in->row] != -1) camera_event_end_now(-1); /* endBreakBig: endActorCamera(…, true) */
            st_ccm_set(g, CCM_WAITSMALL);
        }
        break;
    case CCM_BREAKSMALL:
        if (st == 0) { st_ccm_break_demo(in); st_ccm_fx(in, "BreakInside"); se_start(SE_OJ_CRY_CAGE_MV_BREAK_CNT, &in->m[12]); }
        break;
    case CCM_BREAKALL:
        if (st == 0) { st_ccm_break_demo(in); st_ccm_fx(in, "BreakOutside"); st_ccm_fx(in, "BreakInside"); se_start(SE_OJ_CRY_CAGE_MV_BREAK_ALL, &in->m[12]); }
        break;
    case CCM_TICOMOVE: {
        if (st == 0) { if (a) played = anim_play(a, "tico/fly", 1.0f, 1, 0); se_start(SE_SM_TICO_SPIN, &st_ccm_s.m[12]); }
        float rate = st < 30 ? st / 30.0f : 1.0f; /* calcNerveRate(this, 30) */
        V3 p = vadd(pos, vmul(vsub(st_ccm_s.fc, pos), rate));
        st_ccm_s.m[12] = p.x; st_ccm_s.m[13] = p.y; st_ccm_s.m[14] = p.z;
        if (st == 30) st_ccm_set(g, CCM_TICOSTOP);
        break;
    }
    case CCM_TICOSTOP:
        if (st == 0) { /* _C8 its base matrix at _FC, setBckRate 1.5 */
            memcpy(st_ccm_s.m, in->m, 64);
            st_ccm_s.m[12] = st_ccm_s.fc.x; st_ccm_s.m[13] = st_ccm_s.fc.y; st_ccm_s.m[14] = st_ccm_s.fc.z;
            if (a) a->speed = 1.5f;
        }
        if (st == 30) st_ccm_set(g, CCM_TICOCHANGE);
        break;
    case CCM_TICOCHANGE:
        if (st == 0) { if (a) played = anim_play(a, "tico/metamorphosis", 1.5f, 0, 0); se_start(SE_SM_TICO_METAMORPHOSE, &st_ccm_s.m[12]); }
        if (st > 0 && (!a || a->done)) { /* isBckStopped: kill, the Tico with it */
            g->n = CCM_DEAD;
            row_kill(in->row); game_rebind();
            printf("crystal cage moving %d: gone%c", g->row, 10);
            return 1;
        }
        break;
    }
    if (a && !played) anim_update(a);
    if (!st_ccm_end(g->n)) { /* control: _C8 its joint 0, moved by sDummyModelOffset in it */
        memcpy(st_ccm_s.m, jm, 64);
        st_ccm_s.m[12] = jm[12] - 150.0f * jm[4]; st_ccm_s.m[13] = jm[13] - 150.0f * jm[5]; st_ccm_s.m[14] = jm[14] - 150.0f * jm[6];
    }
    int rush = ml_flying();
#ifdef ST_CCM_TEST
    rush = game_frame >= 400;
#endif
    if (!st_ccm_end(g->n) && rush) { /* receiveOtherMsg ACTMES_RUSH_PLAYER_TOUCH: crashMario */
        V3 mc = msens.c, sp = pos; /* updateHitSensor */
        float rad = 350.0f;
        if (g->on) {
            rad = 30.0f;
            V3 up = vnorm(v3(jm[4], jm[5], jm[6]));
            float t = vdot(vsub(mario->pos, pos), up), lim = 450.0f - rad; /* calcPerpendicFootToLineInside */
            sp = vadd(pos, vmul(up, t > lim ? lim : t < -lim ? -lim : t));
        }
        if (!mario_touch(sp, rad)) return 0;
        pad_rumble(RUMBLE_VERY_STRONG); camera_shake(SHAKE_VERY_STRONG);
        if (g->on) st_ccm_set(g, CCM_BREAKSMALL);
        else if (vlen(vsub(sp, mc)) < 30.0f && vlen(vsub(pos, mc)) < 450.0f) st_ccm_set(g, CCM_BREAKALL);
        else st_ccm_set(g, CCM_BREAKBIG);
    }
    return 0;
}
static void st_ccm_draw(void) /* the Tico (mTicoModel) on _C8 */
{
    if (st_ccm_s.at != sc || st_ccm_s.row < 0 || row_dead[st_ccm_s.row] || !row_shown(st_ccm_s.row) || st_get(st_ccm_s.row)->n == CCM_DEAD) return;
    const Model *md = scene_model(sc, "Tico");
    Anim *a = st_ccm_anim(st_ccm_s.row);
    if (!md || !a) return;
    float m[16];
    memcpy(m, st_ccm_s.m, 64);
    for (int j = 0; j < 12; j++) if (j % 4 != 3) m[j] *= st_ccm_s.scale;
    draw_skin(md, m, a);
}
#ifdef ST_CCM_TEST /* plain build XF=-DST_CCM_TEST, BattleShipGalaxy: from frame 300 the camera on the CrystalCageMoving,
                    * from 400 Mario held at its place as if in a rush (BreakBig, WaitSmall, BreakSmall, the demo) */
static void st_ccm_test(void)
{
    if (game_frame < 300) return;
    for (int i = 0; i < ninsts; i++) {
        const Inst *in = &insts[i];
        if (strcmp(sc->types + 32 * sc->objs[in->row].type, "CrystalCageMoving")) continue;
        V3 p = v3(in->m[12], in->m[13], in->m[14]);
        StSt *g = st_get(in->row);
        if (!dx.on) camera_set_override(1, vadd(p, v3(1800.0f, 600.0f, 0.0f)), p, v3(0, 1, 0), 45.0f);
        else camera_set_override(0, p, p, v3(0, 1, 0), 45.0f);
        if (game_frame >= 400 && g->n < CCM_BREAKSMALL) { mario->pos = vsub(p, vmul(mario->up, HIT_BODY_H)); mario->hvel = v3(0, 0, 0); mario->vup = 0; }
        if (game_frame % 30 == 0) printf("ccm test f %u: row %d n %d st %d on %d dead %d demo %d part %d%c", game_frame, in->row, g->n, g->st, g->on, row_dead[in->row], dx.on, dx.on ? dx.part : -1, 10);
        return;
    }
    if (game_frame % 300 == 0) printf("ccm test f %u: no CrystalCageMoving instance%c", game_frame, 10);
}
#endif

/* SpaceShipStep.cpp after Petari (6 placed: VsHugeBattleShipLv2Zone; it was a still model on a rail that ran from the
 * start). Wait (its Wait clip) until Mario stands on it: MoveSign (OnMario, SE_OJ_SPACE_SHIP_STEP_ST) until that clip
 * stops: Move (Wait again, startAllMapPartsFunctions: its rail mover from here on, SE_OJ_LV_SPACE_SHIP_STEP_MV). An
 * explosion on it: Break (its Break clip, SE_OJ_SPACE_SHIP_STEP_BREAK and ..._ED; the mover goes on).
 * updateResetToInitPosCheck: once it has been in view (700), out of Wait and out of the view for 240 frames:
 * resetRailMoverToInitPos; back in view there with Mario within 3000 the Appear effect and SE_OJ_SPACE_SHIP_STEP_RESET;
 * Wait with Mario within 1000, else Move. StSt: n 0 Wait / 1 MoveSign / 2 Move / 3 Break, st its step, on _D4 (seen),
 * t2 _D0, t3 its map parts started. Its clips need the class skinned (slice.py SKINNED_OBJ).
 * ponytail: an explosion reaches it within its model's radius (it has no sensor of its own here) */
enum { ST_SSTEP = 110 }; /* (its own line: the list above is edited by every new class) */
static int st_sstep_rail(int row) { return st_get(row)->t3; } /* update_railers: its mover runs once Move started it */
static void st_sstep(Inst *in, StSt *g, int i)
{
    int st = g->st; /* (st_objs_update steps it) */
    switch (g->n) {
    case 0: /* exeWait */
        if (st == 0) obj_play(in, "wait", 1, 0);
        if (mario_ground == i) { g->n = 1; g->st = -1; }
        break;
    case 1: /* exeMoveSign */
        if (st == 0) { obj_play(in, "onmario", 0, 0); se_start(SE_OJ_SPACE_SHIP_STEP_ST, &in->m[12]); }
        else if (!in->anim || in->anim->done) { g->n = 2; g->st = -1; }
        break;
    case 2: /* exeMove */
        if (st == 0) { obj_play(in, "wait", 1, 0); g->t3 = 1; }
        g->lv[0] = se_level(SE_OJ_LV_SPACE_SHIP_STEP_MV, &in->m[12], g->lv[0]);
        break;
    case 3: /* exeBreak */
        if (st == 0) { obj_play(in, "break", 0, 0); se_start(SE_OJ_SPACE_SHIP_STEP_BREAK, &in->m[12]); se_start(SE_OJ_SPACE_SHIP_STEP_ED, &in->m[12]); }
        break;
    }
    int clipped = render_clip_judge(&in->m[12], 700.0f, 1e9f); /* updateResetToInitPosCheck */
    if (!g->on) g->on = !clipped;
    else if (g->n == 0 || !clipped) g->t2 = 0;
    else if (g->t2 < 240) g->t2++;
    else {
        int row = in->row;
        row_coord[row] = 0.0f; row_rdir[row] = 0; row_rstep[row] = 0; row_rhold[row] = 0; row_mp_a[row] &= 1; /* resetRailMoverToInitPos */
        if (in->railer) railer_place(in);
        float d = vlen(vsub(mario->pos, v3(in->m[12], in->m[13], in->m[14])));
        if (!render_clip_judge(&in->m[12], 700.0f, 1e9f) && d < 3000.0f) { fx_named("SpaceShipStep", "Appear", in->m, NULL, NULL); se_start(SE_OJ_SPACE_SHIP_STEP_RESET, &in->m[12]); }
        g->n = d < 1000.0f ? 0 : 2; g->st = -1;
        g->t2 = 0; g->on = 0; g->t3 = 0;
        printf("space ship step %d: back at its first place, nerve %d%c", row, g->n, 10);
    }
#ifdef ST_SSTEP_TEST /* plain XF="-DPUT_TEST=SpaceShipStep -DST_SSTEP_TEST" (CannonFleetGalaxy): the step Mario was put on,
                      * 300 frames into Move: an explosion at it (Break); 120 later the camera turned away from it (its
                      * reset after 240 frames out of the view); a line every 60 frames */
    {
        static int row = -1, t;
        if (row < 0 && g->n == 2) row = in->row;
        if (in->row == row) {
            V3 p = v3(in->m[12], in->m[13], in->m[14]);
            if (++t == 300) { st_sstep_blast(p, 0.0f); g->st = -1; }
            if (t == 420) camera_set_override(1, vadd(p, v3(0, 1000, 3000)), vadd(p, v3(0, 1000, 6000)), v3(0, 1, 0), 45.0f);
            if (t % 60 == 0) printf("sstep test t %d: row %d nerve %d step %d, coord %.0f, mover %d, clipped %d, out %d, mario on %d%c", t, row, g->n, g->st,
                                    row_coord[row], g->t3, clipped, g->t2, mario_ground == i, 10);
        }
    }
#endif
}
static void st_sstep_blast(V3 at, float rad) /* receiveMsgEnemyAttack: isMsgExplosionAttack: Break */
{
    for (int i = 0; i < ninsts; i++) {
        Inst *in = &insts[i];
        if (st_kind(sc->objs[in->row].type) != ST_SSTEP || !row_shown(in->row)) continue;
        StSt *g = st_get(in->row);
        if (g->n == 3 || vlen(vsub(at, v3(in->m[12], in->m[13], in->m[14]))) > rad + in->reach) continue;
        g->n = 3; g->st = 0;
        printf("space ship step %d: break%c", in->row, 10);
    }
}

/* MechaKoopaPartsArm.cpp / MechaKoopaPartsHead.cpp after Petari (FactoryGalaxy's MechanicKoopaZone; still models:
 * the right arm's rail mover ran from the start).
 * The arms (ST_MKARM): their rotator swings them (update_rotors). WaitRear / WaitFront until the rotator turns:
 * MoveStartFront / Rear (the rotator paused, its Front / Rear clip, SE_OJ_M_KOOPA_ARM_START; with Mario on it
 * shakeCameraNormal and a middle rumble) until the clip stops, then MoveFront / Rear (the rotator again,
 * SE_OJ_LV_M_KOOPA_ARM_MOVE) until it rests: SE_OJ_M_KOOPA_ARM_END, WaitFront / Rear. The right arm's SW_B:
 * BreakStart (its BreakStart clip, SE_OJ_M_KOOPA_ARM_FALL_ST, the rotator paused) until the clip stops, then Break
 * (Spark, BlackSmoke, its rail mover started, SE_OJ_LV_M_KOOPA_ARM_FALL) until the mover reaches its rail's end:
 * SE_OJ_M_KOOPA_ARM_BREAK, killed. StSt: n its nerve, st its step, k its rotator's angle a frame ago, on: k set.
 * The head (ST_MKHEAD): its SW_A on at init; it declares the star. The demo メカクッパ爆発's action nerves by part:
 * 壊れ開始 (0) DemoBreak (SE_BM_MECHA_KOOPA_DOWN, the stage BGM's volume to 0 over 30, shakeCameraInfinity 0.2 / 2;
 * every step a middle rumble and SE_BM_LV_MECHA_KOOPA_PRE_BREAK; at 120 Explosion1 / 2, ExplosionEye1 / 2,
 * SE_OJ_M_KOOPA_EYE_BREAK; at 300 Explosion and SE_BM_MECHA_KOOPA_BREAK_FIRE_ST, then SE_BM_LV_MECHA_KOOPA_BREAK_FIRE),
 * フェードアウト (2) DemoWhiteFadeOut (the shake stopped, a strong rumble and shake, SE_BM_MECHA_KOOPA_EXPLODE,
 * closeWipeWhiteFade 60), 白画面 (3) DemoWhiteWait (hidden, SW_A off, Mario at 爆破デモ後マリオ), フェードイン (4)
 * DemoWhiteFadeIn (openWipeWhiteFade 60; at the part's last step DemoAppearStar: startAfterBossBGM, its star; killed
 * at the star's appear demo's end). StSt: n 0 Wait .. 5 DemoAppearStar, 6 dead; on: its star asked for (1), its
 * appear demo seen (2); t3: set up.
 * ponytail: isRotatorMoving is the rotator's angle changing; isRailMoverReachedEnd its coordinate at the rail's
 * length; setPlayerStateWait is the demo's own wait */
enum { ST_MKARM = 112, ST_MKHEAD }; /* (their own line: the list above is edited by every new class) */
enum { MKA_WAITREAR, MKA_WAITFRONT, MKA_STARTFRONT, MKA_STARTREAR, MKA_MOVEFRONT, MKA_MOVEREAR, MKA_BREAKSTART, MKA_BREAK, MKA_DEAD };
static int st_mkarm_rotor(int row) { int n = st_get(row)->n; return n != MKA_STARTFRONT && n != MKA_STARTREAR && n < MKA_BREAKSTART; } /* pauseRotator */
static int st_mkarm_rail(int row) { return st_get(row)->n == MKA_BREAK; } /* startRailMover */
static int st_rotor_go(const Inst *in) /* update_rotors: may its rotator run */
{
    return st_kind(sc->objs[in->row].type) != ST_MKARM || st_mkarm_rotor(in->row);
}
static int st_mkarm(Inst *in, StSt *g, int i)
{
    const Row *r = &sc->objs[in->row];
    int right = !strcmp(sc->types + 32 * r->type, "MechaKoopaPartsArmRight");
    float ang = row_angle[in->row];
    int moving = g->on && ang != g->k; /* isRotatorMoving */
    g->k = ang; g->on = 1;
    if (g->n == MKA_DEAD) return 0;
#ifdef ST_MK_TEST /* plain XF="-DST_MK_TEST=900 -DPUT_TEST=MechaKoopaPartsArmRight" FactoryGalaxy/1: the right arm's SW_B on that many
                   * frames after it is first updated; 1900 later the HipDropRock's dead switch (65: the head's demo); Mario held where he was put; a line every 60 frames */
    {
        static int t;
        if (right && ++t == ST_MK_TEST && r->sw[SW_B] >= 0) { sw_set(r, SW_B, 1); printf("mk test: row %d SW_B %d on%c", in->row, r->sw[SW_B], 10); }
        if (game_frame % 60 == 0) printf("mk test f %u: arm %d (%s) nerve %d step %d, angle %.2f, coord %.0f, rotor %d railer %d, anim %d done %d, args %d %d %d %x%c", game_frame, in->row, right ? "right" : "left", g->n, g->st, ang, row_coord[in->row], in->rotor, in->railer != NULL, in->anim != NULL, in->anim ? in->anim->done : -1, (int)r->arg[4], (int)r->arg[5], (int)r->arg[6], (unsigned)r->arg[7], 10);
    }
#endif
    if (right && g->n < MKA_BREAKSTART && r->sw[SW_B] >= 0 && sw_on(r, SW_B)) { g->n = MKA_BREAKSTART; g->st = 0; printf("mecha koopa arm %d: break%c", in->row, 10); } /* startBreak */
    int st = g->st, front = g->n == MKA_STARTFRONT || g->n == MKA_MOVEFRONT;
    switch (g->n) {
    case MKA_WAITREAR: case MKA_WAITFRONT: /* exeWait */
        if (moving) { g->n = g->n == MKA_WAITFRONT ? MKA_STARTREAR : MKA_STARTFRONT; g->st = -1; }
        break;
    case MKA_STARTFRONT: case MKA_STARTREAR: /* exeMoveStart */
        if (st == 0) {
            obj_play(in, front ? "front" : "rear", 0, 0);
            se_start(SE_OJ_M_KOOPA_ARM_START, &in->m[12]);
            if (mario_ground == i) { camera_shake(SHAKE_NORMAL); pad_rumble(RUMBLE_MIDDLE); }
        } else if (!in->anim || in->anim->done) { g->n = front ? MKA_MOVEFRONT : MKA_MOVEREAR; g->st = -1; } /* endMoveStart: resumeAllMapPartsFunctions */
        break;
    case MKA_MOVEFRONT: case MKA_MOVEREAR: /* exeMove */
        g->lv[0] = se_level(SE_OJ_LV_M_KOOPA_ARM_MOVE, &in->m[12], g->lv[0]);
        if (st > 1 && !moving) { se_start(SE_OJ_M_KOOPA_ARM_END, &in->m[12]); g->n = front ? MKA_WAITFRONT : MKA_WAITREAR; g->st = -1; }
        break;
    case MKA_BREAKSTART:
        if (st == 0) { obj_play(in, "breakstart", 0, 0); se_start(SE_OJ_M_KOOPA_ARM_FALL_ST, &in->m[12]); }
        else if (!in->anim || in->anim->done) { g->n = MKA_BREAK; g->st = -1; }
        break;
    case MKA_BREAK:
        fx_named("MechaKoopaPartsArmRight", "Spark", in->m, NULL, g);
        fx_named("MechaKoopaPartsArmRight", "BlackSmoke", in->m, NULL, &g->st);
        g->lv[0] = se_level(SE_OJ_LV_M_KOOPA_ARM_FALL, &in->m[12], g->lv[0]);
        if (!in->railer || row_coord[in->row] >= railer_len(in->railer) - 0.5f) { /* isRailMoverReachedEnd */
            se_start(SE_OJ_M_KOOPA_ARM_BREAK, &in->m[12]);
            g->n = MKA_DEAD;
            row_dead[in->row] = 1; game_rebind(); /* kill */
            printf("mecha koopa arm %d: gone%c", g->row, 10);
            return 1;
        }
        break;
    }
    return 0;
}
static int st_mkhead_star(int row) { return st_kind(sc->objs[row].type) == ST_MKHEAD && st_get(row)->on; } /* requestAppearPowerStar */
static void st_mkhead_action(int row, int part) /* registerDemoActionNerve by the part's name */
{
    StSt *g = st_get(row);
    int n = part == 0 ? 1 : part == 2 ? 2 : part == 3 ? 3 : part == 4 ? 4 : 0;
    if (n) { g->n = n; g->st = 0; printf("mecha koopa head %d: demo nerve %d%c", row, n, 10); }
}
static void st_mkhead(Inst *in, StSt *g)
{
    const Row *r = &sc->objs[in->row];
    if (!g->t3) { g->t3 = 1; if (r->sw[SW_A] >= 0) sw_set(r, SW_A, 1); } /* init: onSwitchA */
    if (g->n >= 3) in->invisible = 1; /* hideModel (kept over a rebind) */
#ifdef ST_MK_TEST
    {
        static int t; static V3 at;
        if (++t == 1) at = mario->pos; else if (g->n < 3) { mario->pos = at; mario->hvel = v3(0, 0, 0); mario->vup = 0; } /* (until the demo moves him) */
        test_nolost = 1;
        if (t == ST_MK_TEST + 1900)
            for (u32 j = 0; j < sc->nobjs; j++)
                if (!strcmp(sc->types + 32 * sc->objs[j].type, "HipDropRock") && sc->objs[j].sw[SW_DEAD] >= 0) { sw_set(&sc->objs[j], SW_DEAD, 1); printf("mk test: HipDropRock row %u SW_DEAD %d on%c", j, sc->objs[j].sw[SW_DEAD], 10); }
        if (t % 60 == 0) printf("mk test t %d: head %d nerve %d step %d, SW_A %d, star asked %d, mario %.0f %.0f %.0f%c", t, in->row, g->n, g->st, r->sw[SW_A] >= 0 && sw_on(r, SW_A), g->on, mario->pos.x, mario->pos.y, mario->pos.z, 10);
    }
#endif
    int st = g->st;
    switch (g->n) {
    case 1: /* exeDemoBreak */
        if (st == 0) { se_start(SE_BM_MECHA_KOOPA_DOWN, &in->m[12]); audio_move_volume(0.0f, 30); camera_shake_infinity(g, 0.2f, 2.0f); }
        pad_rumble(RUMBLE_MIDDLE);
        g->lv[0] = se_level(SE_BM_LV_MECHA_KOOPA_PRE_BREAK, &in->m[12], g->lv[0]);
        if (st == 120) { /* sStepToBreakFaceEffect */
            static const char *const fx[4] = {"Explosion1", "Explosion2", "ExplosionEye1", "ExplosionEye2"};
            for (int k = 0; k < 4; k++) fx_named("MechaKoopaPartsHead", fx[k], in->m, NULL, NULL);
            se_start(SE_OJ_M_KOOPA_EYE_BREAK, &in->m[12]);
        }
        if (st == 300) { fx_named("MechaKoopaPartsHead", "Explosion", in->m, NULL, NULL); se_start(SE_BM_MECHA_KOOPA_BREAK_FIRE_ST, &in->m[12]); } /* sStepToExplosionEffect */
        if (st > 300) g->lv[1] = se_level(SE_BM_LV_MECHA_KOOPA_BREAK_FIRE, &in->m[12], g->lv[1]);
        break;
    case 2: /* exeDemoWhiteFadeOut */
        if (st == 0) {
            camera_shake_stop(g);
            pad_rumble(RUMBLE_STRONG); camera_shake(SHAKE_STRONG);
            se_start(SE_BM_MECHA_KOOPA_EXPLODE, &in->m[12]);
            menu_wipe(1, 60, 0xFFFFFF); /* closeWipeWhiteFade(sStepForWhiteFadeOut) */
        }
        break;
    case 3: /* exeDemoWhiteWait */
        if (st == 0) {
            const float *gp = scene_gpos("爆破デモ後マリオ"); /* setPlayerPos */
            if (r->sw[SW_A] >= 0) sw_set(r, SW_A, 0);
            if (gp) {
                float m[16], one[3] = {1, 1, 1};
                mat_translate_rot_scale(m, gp, gp + 3, one);
                m_set_trans(v3(m[12], m[13], m[14])); mario->up = vnorm(v3(m[4], m[5], m[6])); mario->face = vnorm(v3(m[8], m[9], m[10]));
                mario->hvel = v3(0, 0, 0); mario->vup = 0;
            }
        }
        break;
    case 4: /* exeDemoWhiteFadeIn */
        if (st == 0) menu_wipe(0, 60, 0xFFFFFF); /* openWipeWhiteFade(sStepForWhiteFadeIn) */
        if (dx_last(4)) { g->n = 5; g->st = -1; } /* isDemoPartLastStep(フェードイン) */
        break;
    case 5: /* exeDemoAppearStar */
        if (st == 0) { bgm_after_boss(); g->on = 1; sw_changed = 1; printf("mecha koopa head %d: its star%c", in->row, 10); }
        if (g->on == 1 && pd.name && !strcmp(pd.name, "パワースター出現")) g->on = 2;
        if (g->on == 2 && !pd.name) { g->n = 6; printf("mecha koopa head %d: gone%c", in->row, 10); } /* isEndPowerStarAppearDemo: kill (hidden already) */
        break;
    }
}

/* UFOBase.cpp after Petari (UFOSolid: UFOStrongA, UFOBattleStageC / D / E; UFOBreakable: UFONormalB / D). They were
 * generic map parts: a MapPartsRotator about RotateAxis and a rail mover gated by SW_A / SW_B. Here: Wait until its
 * SW_B is on (or it has none), or with a MoveConditionType WaitForPlayerOn until Mario stands on it too; then Move for
 * good: its rail mover started (UFOBattleStageC: SE_OJ_UFO_BTL_C_START) and its front _9C turned RotateSpeed x 0.01
 * degrees a frame about its gravity (a LiveActor's default, world -Y). calcAndSetBaseMtx: makeMtxUpFrontPos of its
 * placed up, that front and its place. control: UFONormalB's and UFOBattleStageD's level sounds; the mover's
 * (st_ufo_move_se: update_railers plays it while it works, the stop SE, the rumble and the shake at isDone).
 * UFOBreakable: an explosion at its body sensor (100 at its origin, not scaled): Break: kill (its dead switch on).
 * StSt: n 0 Wait / 1 WaitForPlayerOn / 2 Move / 3 Break, st its step, on 1 once set up, off _9C.
 * (Its Bloom model and its MoveLimit collision are the instance's: md_bloom, "<class>#ML".)
 * ponytail: no LodCtrl (createLodCtrlMapObj); isDone only for MoveStopType 0 (3, the vanish, is the rail mover's kill) */
enum { ST_PUSH = 115, ST_UFO = 116 }; /* (their own line: the list above is edited by every new class) */
static u32 st_ufo_move_se(const char *n) /* UFOBase::control: the level SE while its rail mover works; 0 not a UFOBase */
{
    if (!strcmp(n, "UFOBattleStageC")) return SE_OJ_LV_UFO_BTL_C_MOVE;
    return !strcmp(n, "UFONormalB") || !strcmp(n, "UFONormalD") || !strcmp(n, "UFOStrongA") || !strncmp(n, "UFOBattleStage", 14) ? SE_OJ_LV_UFO_MOVE : 0;
}
static int st_ufo(Inst *in, StSt *g, int i) /* 1: it was killed (the instances rebound) */
{
    const Row *r = &sc->objs[in->row];
    const char *n = sc->types + 32 * r->type;
    int row = in->row, mp = r->arg[7] > 0 && (r->arg[7] >> 30 & 1);
    if (!row_shown(row)) return 0;
    if (!g->on) { /* init: calcFrontVec, the nerve by isMoveStartTypeUnconditional */
        float b[16];
        mat_translate_rot_scale(b, r->pos, r->rot, r->scale);
        g->off = vnorm(v3(b[8], b[9], b[10]));
        g->on = 1; g->n = mp && (r->arg[7] >> 8 & 15) ? 1 : 0; g->st = 0;
    }
    in->rotor = 0; /* not a MapPartsRotator: exeMove turns it */
    int st = g->st, swb = r->sw[SW_B] < 0 || sw_on(r, SW_B); /* (st_objs_update steps g->st after the switch: a nerve change leaves -1) */
#ifdef UFO_TEST /* plain build XF=-DUFO_TEST: its state every 120 frames; at frame 600 an explosion at each UFOBreakable */
    if (game_frame % 120 == 0) printf("ufo %d (%s): nerve %d step %d, front x1000 (%d %d %d), rail %d dir %d%c", row, n, g->n, st, (int)(g->off.x * 1000), (int)(g->off.y * 1000), (int)(g->off.z * 1000), in->railer != NULL, row_rdir[row], 10);
    if (game_frame == 600 && !strncmp(n, "UFONormal", 9)) st_ufo_blast(v3(in->m[12], in->m[13], in->m[14]), 50.0f);
#endif
    switch (g->n) {
    case 0: if (swb) { g->n = 2; g->st = -1; } break; /* exeWait */
    case 1: if (mario_ground == i && swb) { g->n = 2; g->st = -1; } break; /* exeWaitForPlayerOn */
    case 2: /* exeMove */
        if (st == 0 && in->railer) { /* mRailMover->start() */
            if (!row_rdir[row]) {
                int sign = mp ? r->arg[7] >> 26 & 7 : 0;
                row_rdir[row] = 1;
                if (sign == 1 || sign == 2 || sign == 4 || sign == 5) { row_mp_a[row] |= 64; row_rstep[row] = 0; } /* HostTypeMoveStart */
            }
            if (!strcmp(n, "UFOBattleStageC")) se_start(SE_OJ_UFO_BTL_C_START, &in->m[12]);
        }
        if (mp && r->arg[4] != -1) g->off = rot_axis(g->off, v3(0.0f, -1.0f, 0.0f), (float)r->arg[4] * 0.01f * 0.0174533f);
        break;
    case 3: /* exeBreak: kill */
        printf("ufo %d (%s): broken%c", row, n, 10);
        row_kill(row); game_rebind();
        return 1;
    }
    if (!strcmp(n, "UFONormalB")) g->lv[0] = se_level(SE_OJ_LV_UFO_NORM_B_WORK, &in->m[12], g->lv[0]); /* control */
    else if (!strcmp(n, "UFOBattleStageD")) g->lv[0] = se_level(SE_OJ_LV_UFO_BTL_D_ROTATE, &in->m[12], g->lv[0]);
    { /* calcAndSetBaseMtx */
        float b[16], old[16];
        mat_translate_rot_scale(b, r->pos, r->rot, r->scale);
        V3 up = vnorm(v3(b[4], b[5], b[6])), side = vcross(up, g->off);
        if (vlen(side) < 1e-4f) return 0;
        side = vnorm(side);
        V3 front = vcross(side, up);
        memcpy(old, in->m, 64);
        in->m[0] = side.x * r->scale[0]; in->m[1] = side.y * r->scale[0]; in->m[2] = side.z * r->scale[0];
        in->m[4] = up.x * r->scale[1]; in->m[5] = up.y * r->scale[1]; in->m[6] = up.z * r->scale[1];
        in->m[8] = front.x * r->scale[2]; in->m[9] = front.y * r->scale[2]; in->m[10] = front.z * r->scale[2];
        if (mario_ground == i && memcmp(old, in->m, 64)) carry(old, in);
    }
    return 0;
}
static void st_ufo_blast(V3 at, float rad) /* UFOBreakable::receiveMsgEnemyAttack: isMsgExplosionAttack: Break */
{
    for (int i = 0; i < ninsts; i++) {
        Inst *in = &insts[i];
        if (st_kind(sc->objs[in->row].type) != ST_UFO || !row_shown(in->row)) continue;
        if (strncmp(sc->types + 32 * sc->objs[in->row].type, "UFONormal", 9)) continue; /* UFOSolid takes none */
        StSt *g = st_get(in->row);
        if (g->n == 3 || vlen(vsub(at, v3(in->m[12], in->m[13], in->m[14]))) > rad + 100.0f) continue;
        g->n = 3; g->st = 0;
    }
}

/* QuestionBoxGalleryObj.cpp after Petari (QuestionBoxMoveStepA / B / C): OnWait (arg0 set) or OffWait at first, its On
 * / Off clip held at its end; its SW_A coming on: SE_OJ_Q_BOX_LIGHT_ON, OnStart (On played, then OnWait); its SW_B
 * coming on: SE_OJ_Q_BOX_LIGHT_OFF, OffStart (Off played, then OffWait). Its rail mover / rotator and their stage
 * effects are the generic ones (update_railers, stage_se). StSt: n 1 OnWait, 2 OffWait, 3 OnStart, 4 OffStart (0 not
 * set up), on its SW_A / SW_B a frame ago (bits 1 / 2). The clips need the classes skinned (slice.py SKINNED_OBJ) */
static void st_qbox_hold(Inst *in, const char *clip) /* startAllAnim, setBckFrameAndStop(getBckFrameMax) */
{
    if (!in->anim || !obj_play(in, clip, 0, 0)) return;
    in->anim->frame = (float)anim_length(in->anim); in->anim->speed = 0; in->anim->loop = 0;
}
static void st_qbox(Inst *in, StSt *g)
{
    const Row *r = &sc->objs[in->row];
    int a = r->sw[SW_A] >= 0 && sw_on(r, SW_A), b = r->sw[SW_B] >= 0 && sw_on(r, SW_B);
    if (!g->n) { /* init: getJMapInfoArg0NoInit as a bool */
        g->n = r->arg[0] != -1 && r->arg[0] != 0 ? 1 : 2; g->st = 0;
        g->on = a | b << 1;
    }
    if (a && !(g->on & 1)) { se_start(SE_OJ_Q_BOX_LIGHT_ON, &in->m[12]); g->n = 3; g->st = 0; printf("question box %d: on%c", in->row, 10); } /* startSwitchOn */
    if (b && !(g->on & 2)) { se_start(SE_OJ_Q_BOX_LIGHT_OFF, &in->m[12]); g->n = 4; g->st = 0; printf("question box %d: off%c", in->row, 10); } /* startSwitchOff */
    g->on = a | b << 1;
    int st = g->st; /* (st_objs_update steps it) */
    if (g->n == 1 || g->n == 2) { if (st == 0 || (in->anim && in->anim->speed != 0)) st_qbox_hold(in, g->n == 1 ? "on" : "off"); return; } /* (again after a rebind) */
    if (st == 0) { if (in->anim) { obj_play(in, g->n == 3 ? "on" : "off", 0, 0); in->anim->speed = 1.0f; } }
    else if (!in->anim || in->anim->done) { g->n = g->n == 3 ? 1 : 2; g->st = -1; } /* isBckStopped */
}

/* The floaters after Petari. They were map parts the generic rotator turned (their RotateSpeed / RotateAngle /
 * RotateAxis / MoveConditionType columns are the floating force's numbers, not a rotator's).
 * LavaFloater.cpp (ST_FLOAT: LavaHomeFloaterB, LavaFloatingStepA .. D, FloaterOtakingFloaterA, IceVolcanoFloaterA /
 * B) on FloaterFloatingForceTypeNormal: _40 the depth sunk along its first Y (_28) from its first place (_1C), up to
 * mMoveConditionType; _44 its speed: with Mario on it and its SW_A off + RotateSpeed x 0.0001 a frame (at the bottom
 * it converges to 0 by 0.05), else - RotateAngle x 0.0001 (at the top to 0); x 0.98, within 50. Stepped on at the
 * top: MoveFirst for 8 steps (its ground-on sound; the lava ones shake the camera weakly and go 10 down for 6 steps
 * then 10 up: isExistImpactOnRide); FloaterOtakingFloaterA instead sinks (7 - step) x 0.8 faster in MoveOnPlayer's
 * first 7 steps (isExistSpeedUpLanding). Its level sounds going down / up past 0.1. The host: Float / Sink by its
 * depth against _A8 (its first place's signed distance to the map along its gravity within 1000: _9C), LavaBubble
 * at _9C while in Sink.
 * OceanWaveFloater.cpp (ST_WFLOAT: OceanPierFloaterA 30 / 300 / 140 / 120, OceanHexagonFloater 50 / 330 / 150 / 100:
 * amplitude, steps, sink depth, ripple height) and PhantomShipBoxFloater.cpp (ST_BFLOAT: A / B / C) on
 * FloaterFloatingForceTypeSpring: a SpringValue (accel RotateSpeed x 0.001, damping RotateAngle x 0.001) whose
 * velocity moves the host along _28 (x 3 with its SW_A on): Wait; Mario on it (SW_A off): Move, the spring's rest
 * -mMoveConditionType, its value 0, kicked by -RotateAxis x 0.1; Mario off (or SW_A on): MoveReturn, the rest its
 * distance from _1C, until it is back and still (Wait). The pier also rides WaveFloatingForce (drawn amplitude x
 * sin(step) against its gravity; with Mario on it the step runs to 3 pi / 2, the trough, and stays), its Ripple at
 * its first place off while it is deeper than its sink depth, SE_OJ_PIER_FLOATER_WAVE every 60 .. 120 frames. The
 * box: Wait until the force moves over 0.1, Move (SE_OJ_BOX_FLOATER_BOUND, Ripple, SE_OJ_BOX_FLOATER_RIPPLE every
 * 20 .. 90 frames; with Mario on it deeper than 580 / 380 / 180: MoveUnderWater, the Ripple off, back under 575 /
 * 375 / 175 once he is off; still without him: Wait).
 * mMoveConditionType comes whole in arg 3 (slice.py map_parts: its four bits in arg 7 do not hold it); a pack cut
 * before that has -1 there: the floater stays put.
 * SimpleFloaterObj.cpp (ST_SFLOAT: IceMountainFloaterA) on MapPartsFloatingForce: RotateAccelType 1 the spring motion
 * as above (still once its velocity is zero; SE_OJ_LV_ICE_M_FLOATER_UP all through MoveReturn), else the normal one
 * from the start (no MoveFirst, no SW_A); its Ripple at its first place while it moves 0.3 or more a frame.
 * ponytail: _9C's second way (calcMapGroundUpper, when no map lies under it within 1000) is its own place; no
 * DLMakerProjmapEffectMtxSetter (the lava glow is baked), no LodCtrlPlanet */
enum { FFN_MOVEFIRST = 1, FFN_MOVEOFF, FFN_MOVEON };
enum { FFS_WAIT, FFS_MOVE, FFS_RETURN };
typedef struct {
    int row, set;
    int fn, fstep;         /* the force's nerve, its step */
    int n, st;             /* the host's nerve (0 Float / Wait, 1 Sink / Move, 2 MoveUnderWater), its step */
    float d40, v44;        /* FloaterFloatingForceTypeNormal _40, _44 */
    float sval, svel, srest; /* SpringValue mSpringValue, mVelocity, mRestValue */
    float wave, a8;        /* WaveFloatingForce mStep; LavaFloater _A8 */
    int se_t, ripple_off;  /* mSoundDelay / mRippleSeCounter; mCanRipple */
    u32 lv;
    V3 base, up, surf, pos; /* _1C, _28, _9C / mRipplePos / mFloaterOffset, mPosition */
} StFloat;
static StFloat *st_floats; /* [st_floats_cap], from the arena (st_float_alloc) */
static int st_nfloats, st_floats_cap;
static int st_float_class(const char *n) /* its ST_ kind, 0 not a floater */
{
    static const char *const lava[] = {"LavaHomeFloaterB", "LavaFloatingStepA", "LavaFloatingStepB", "LavaFloatingStepC", "LavaFloatingStepD",
                                       "FloaterOtakingFloaterA", "IceVolcanoFloaterA", "IceVolcanoFloaterB"};
    for (u32 k = 0; k < sizeof lava / sizeof *lava; k++) if (!strcmp(n, lava[k])) return ST_FLOAT;
    if (!strcmp(n, "OceanPierFloaterA") || !strcmp(n, "OceanHexagonFloater")) return ST_WFLOAT;
    if (!strncmp(n, "PhantomShipBoxFloater", 21) && n[21] >= 'A' && n[21] <= 'C' && !n[22]) return ST_BFLOAT;
    if (!strcmp(n, "IceMountainFloaterA")) return ST_SFLOAT; /* SimpleFloaterObj */
    return 0;
}
static void st_float_alloc(const Scene *s) /* from st_init (game_init) */
{
    int n = 0;
    for (u32 i = 0; i < s->nobjs; i++) n += st_float_class(s->types + 32 * s->objs[i].type) != 0;
    st_nfloats = 0; st_floats_cap = n;
    st_floats = n ? mem_alloc(MEM_OBJECTS, (u32)n * sizeof *st_floats) : NULL;
}
static StFloat *st_float_get(int row)
{
    for (int k = 0; k < st_nfloats; k++) if (st_floats[k].row == row) return &st_floats[k];
    if (st_nfloats >= st_floats_cap) return NULL;
    memset(&st_floats[st_nfloats], 0, sizeof st_floats[0]); st_floats[st_nfloats].row = row;
    return &st_floats[st_nfloats++];
}
static float st_float_depth(const StFloat *f, V3 at) /* getCurrentSinkDepth: how far `at` is under f->surf along its Y */
{
    V3 d = vsub(f->surf, at);
    return (vdot(f->up, d) < 0.0f ? -1.0f : 1.0f) * vlen(d);
}
static void st_float_normal(Inst *in, StFloat *f, const Row *r, const char *name, int on) /* FloaterFloatingForceTypeNormal::movement */
{
    /* FloaterFunction: its sounds, isExistImpactOnRide, isExistSpeedUpLanding */
    int ice = !strncmp(name, "IceVolcanoFloater", 17), otaking = !strcmp(name, "FloaterOtakingFloaterA");
    int impact = !otaking && !ice, sw = r->sw[SW_A] >= 0 && sw_on(r, SW_A);
    u32 se_on = ice ? SE_OJ_LAVA_FLOATER_ON : SE_OJ_LAVA_FLOATER_ON_METAL;
    float maxd = r->arg[3] > 0 ? (float)r->arg[3] : 0.0f; /* mMoveConditionType */
    int st = ++f->fstep, exe = f->fn;
    if (exe == FFN_MOVEFIRST) {
        if (st == 0) { se_start(se_on, &in->m[12]); if (impact) camera_shake(SHAKE_WEAK); }
    } else if (on && fabsf(f->d40) < 0.001f && !otaking) { f->fn = FFN_MOVEFIRST; f->fstep = -1; st = -1; } /* exeMove */
    /* updateVelocity */
    if (on && !sw) {
        if (maxd <= f->d40) f->v44 = converge(f->v44, 0.0f, 0.05f); else f->v44 += (float)r->arg[4] * 0.0001f; /* mRotateSpeed */
    } else if (f->d40 <= 0.0f) f->v44 = converge(f->v44, 0.0f, 0.05f);
    else f->v44 -= (float)r->arg[5] * 0.0001f; /* mRotateAngle */
    f->v44 *= 0.98f;
    f->v44 = f->v44 < -50.0f ? -50.0f : f->v44 > 50.0f ? 50.0f : f->v44;
    float v = f->v44;
    if (impact && f->fn == FFN_MOVEFIRST) v = st > 5 ? -10.0f : 10.0f;
    if (otaking && !sw && f->fn == FFN_MOVEON && st < 7) v += (float)(7 - st) * 0.8f;
    f->d40 += v;
    f->d40 = f->d40 < 0.0f ? 0.0f : f->d40 > maxd ? maxd : f->d40;
    /* soundMoveSE */
    if (f->v44 > 0.1f) f->lv = se_level(SE_OJ_LV_LAVA_FLOATER_DOWN, &in->m[12], f->lv);
    else if (f->v44 < -0.1f) f->lv = se_level(SE_OJ_LV_LAVA_FLOATER_UP, &in->m[12], f->lv);
    if (exe == FFN_MOVEFIRST ? st == 8 : f->fn != FFN_MOVEFIRST && ((!on && exe == FFN_MOVEON && st >= 7) || (on && exe == FFN_MOVEOFF))) {
        f->fn = on ? FFN_MOVEON : FFN_MOVEOFF; f->fstep = -1; /* setStateMove */
    }
    f->pos = vsub(f->base, vmul(f->up, f->d40)); /* updateHostTrans */
}
static float st_float_spring(StFloat *f, const Row *r, int on, int simple) /* FloaterFloatingForceTypeSpring::movement (simple: MapPartsFloatingForce's spring motion): the host's speed along _28 */
{
    int sw = r->sw[SW_A] >= 0 && sw_on(r, SW_A), st = ++f->fstep, exe = f->fn;
    float maxd = r->arg[3] > 0 ? (float)r->arg[3] : 0.0f, speed = 0.0f;
    if (exe == FFS_MOVE && st == 0) { f->srest = -maxd; f->sval = 0.0f; f->svel = -(float)(r->arg[6] > 0 ? r->arg[6] : 0) * 0.1f; } /* setSpringBaseValue, addSpringVelocity(-_48) */
    if (exe == FFS_RETURN && st == 0) { f->srest = vlen(vsub(f->pos, f->base)); f->sval = 0.0f; f->svel = 0.0f; }
    if (exe != FFS_WAIT) { /* updateVelocity */
        speed = f->svel * (sw ? 3.0f : 1.0f);
        if (fabsf(speed) < 0.001f) speed = 0.0f;
        f->sval += f->svel; /* SpringValue::update */
        f->svel += (float)r->arg[4] * 0.001f * (f->srest - f->sval);
        f->svel *= (float)r->arg[5] * 0.001f;
    }
    if (exe == FFS_RETURN && vlen(vsub(f->base, f->pos)) < 0.001f && (simple ? speed == 0.0f : fabsf(f->svel) < 0.1f)) { /* back and still: Wait */
        f->pos = f->base; f->fn = FFS_WAIT; f->fstep = -1;
        return 0.0f;
    }
    if (exe == FFS_MOVE) { if (sw || !on) { f->fn = FFS_RETURN; f->fstep = -1; } } /* tryReturn */
    else if (!sw && on) { f->fn = FFS_MOVE; f->fstep = -1; } /* tryOn (Wait, MoveReturn) */
    return speed;
}
static void st_float_fx(const StFloat *f, const Row *r, const char *cls, const char *name, const void *key) /* its effect at _9C (setEffectHostSRT: the place, its rotation) */
{
    float m[16], at[3] = {f->surf.x, f->surf.y, f->surf.z}, one[3] = {1, 1, 1};
    mat_translate_rot_scale(m, at, r->rot, one);
    fx_named(cls, name, m, NULL, key);
}
static void st_float(Inst *in, int i, int kind)
{
    const Row *r = &sc->objs[in->row];
    const char *name = sc->types + 32 * r->type;
    StFloat *f = st_float_get(in->row);
    if (!f) return;
    int on = mario_ground == i; /* isOnPlayer */
    float old[16];
    memcpy(old, in->m, 64);
    if (!f->set) { /* FloaterFloatingForce::start; the hosts' init / initAfterPlacement */
        f->set = 1;
        f->base = f->pos = v3(in->m[12], in->m[13], in->m[14]);
        f->up = vnorm(v3(in->m[4], in->m[5], in->m[6]));
        f->surf = f->base;
        if (kind == ST_FLOAT) {
            V3 g = vmul(up_at(f->base, f->up), -1.0f), hp;
            int keep = kcl_off_row;
            kcl_off_row = in->row;
            if (map_poly(f->base, vmul(g, 1000.0f), &hp, NULL)) f->surf = hp;
            kcl_off_row = keep;
            f->a8 = vlen(vsub(f->base, f->surf));
            if (vdot(vsub(f->base, f->surf), g) < 0.0f) f->a8 = -f->a8;
            f->fn = on ? FFN_MOVEON : FFN_MOVEOFF; f->fstep = -1; /* start: setStateMove */
        } else {
            f->fn = FFS_WAIT; f->fstep = -1;
            f->wave = 6.2831853f * mr_random(); /* WaveFloatingForce: 2 pi x getRandom() */
            f->se_t = kind == ST_WFLOAT ? mr_random_i(60, 120) : mr_random_i(20, 90);
        }
        f->n = 0; f->st = 0;
        printf("floater row %d (%s): depth %d, speed %d / %d, axis %d, a8 %.0f%c", in->row, name, (int)r->arg[3], (int)r->arg[4], (int)r->arg[5], (int)r->arg[6], f->a8, 10);
    }
    int st = f->st++;
    V3 draw_at;
    if (kind == ST_FLOAT) {
        st_float_normal(in, f, r, name, on);
        draw_at = f->pos;
        float depth = st_float_depth(f, f->pos);
        if (f->n == 0) { if (f->a8 < depth) { f->n = 1; f->st = 0; } } /* exeFloat */
        else { /* exeSink */
            st_float_fx(f, r, name, "LavaBubble", f);
            if (fabsf(depth - f->a8) < 1.0f) { f->n = 0; f->st = 0; }
        }
    } else {
        int accel = r->arg[7] > 0 ? r->arg[7] >> 4 & 15 : 0; /* mRotateAccelType: 1 the spring motion */
        float speed = 0.0f;
        if (kind == ST_SFLOAT && accel != 1) { /* MapPartsFloatingForce::exeMove (its normal motion: from start on) */
            float maxd = r->arg[3] > 0 ? (float)r->arg[3] : 0.0f;
            if (on) { if (maxd <= f->d40) f->v44 = converge(f->v44, 0.0f, 0.05f); else f->v44 += (float)r->arg[4] * 0.0001f; }
            else if (f->d40 <= 0.0f) f->v44 = converge(f->v44, 0.0f, 0.05f);
            else f->v44 -= (float)r->arg[5] * 0.0001f;
            f->v44 *= 0.98f;
            f->v44 = f->v44 < -50.0f ? -50.0f : f->v44 > 50.0f ? 50.0f : f->v44;
            f->d40 += f->v44;
            f->d40 = f->d40 < 0.0f ? 0.0f : f->d40 > maxd ? maxd : f->d40;
            f->pos = vsub(f->base, vmul(f->up, f->d40));
            if (f->v44 > 0.1f) f->lv = se_level(SE_OJ_LV_ICE_M_FLOATER_DOWN, &in->m[12], f->lv);
            else if (f->v44 < -0.1f) f->lv = se_level(SE_OJ_LV_ICE_M_FLOATER_UP, &in->m[12], f->lv);
            speed = -f->v44; /* _50 */
        } else {
            if (kind == ST_SFLOAT && f->fn == FFS_RETURN) f->lv = se_level(SE_OJ_LV_ICE_M_FLOATER_UP, &in->m[12], f->lv); /* exeMoveReturn: 0.1 != _4C */
            speed = st_float_spring(f, r, on, kind == ST_SFLOAT);
        }
        if (kind == ST_SFLOAT && fabsf(speed) >= 0.3f) st_float_fx(f, r, name, "Ripple", f); /* SimpleFloaterObj::exeWait: !isVelocityClose */
        if (!(kind == ST_SFLOAT && accel != 1)) f->pos = vadd(f->pos, vmul(f->up, speed)); /* updateHostVelocity: mVelocity (the normal motion set its place) */
        draw_at = f->pos;
        if (kind == ST_WFLOAT) {
            int pier = !strcmp(name, "OceanPierFloaterA");
            float steps = pier ? 300.0f : 330.0f, amp = pier ? 30.0f : 50.0f, d = 6.2831853f / steps;
            if (on) { /* WaveFloatingForce::updateOnPlayer */
                f->wave += f->wave > 1.5707963f && f->wave < 4.712389f ? d : -d;
                f->wave = f->wave < 0.0f ? f->wave + 6.2831853f : f->wave >= 6.2831853f ? f->wave - 6.2831853f : f->wave;
                if (fabsf(fabsf(f->wave) - 4.712389f) < 2.0f * d) f->wave = 4.712389f;
            } else { f->wave += d; if (f->wave >= 6.2831853f) f->wave -= 6.2831853f; } /* updateNormal */
            draw_at = vadd(f->pos, vmul(up_at(f->pos, f->up), amp * sinf(f->wave))); /* calcAndSetBaseMtx: mPosition - mGravity x getCurrentValue */
            float depth = st_float_depth(f, draw_at); /* controlEffect */
            if ((pier ? 140.0f : 150.0f) < depth && !f->ripple_off) f->ripple_off = 1;
            else if (depth < (pier ? 120.0f : 100.0f) && f->ripple_off) f->ripple_off = 0;
            if (!f->ripple_off) st_float_fx(f, r, name, "Ripple", f);
            if (--f->se_t <= 0) { se_start(SE_OJ_PIER_FLOATER_WAVE, &in->m[12]); f->se_t = mr_random_i(60, 120); } /* sWaveSeStepsMin / Max */
        } else { /* PhantomShipBoxFloater's nerves */
            float depth = st_float_depth(f, f->pos), deep = name[21] == 'A' ? 580.0f : name[21] == 'B' ? 380.0f : 180.0f;
            int moving = fabsf(speed) > 0.1f; /* floaterIsMoving */
            if (f->n == 0) { if (moving) { f->n = 1; f->st = 0; } } /* exeWait */
            else if (f->n == 1) { /* exeMove */
                if (st == 0) se_start(SE_OJ_BOX_FLOATER_BOUND, &in->m[12]);
                st_float_fx(f, r, name, "Ripple", f);
                if (--f->se_t <= 0) { se_start(SE_OJ_BOX_FLOATER_RIPPLE, &in->m[12]); f->se_t = mr_random_i(20, 90); } /* playRippleSe */
                if (on) { if (deep < depth) { f->n = 2; f->st = 0; } }
                else if (!moving) { f->n = 0; f->st = 0; }
            } else if (!on && depth < deep - 5.0f) { f->n = 1; f->st = 0; } /* exeMoveUnderWater: back in Move */
        }
    }
    in->m[12] = draw_at.x; in->m[13] = draw_at.y; in->m[14] = draw_at.z;
    if (on) carry(old, in);
}

#ifdef ST_FLOAT_TEST /* plain build XF=-DST_FLOAT_TEST[=k]: once Mario is free he is dropped onto the k-th floater row
                      * (1 the first; again every 600 frames: he may slip off; its zone streams in meanwhile); a line every 30 frames */
static void st_float_test(void)
{
    static int t;
    if (!game_test_free() && !t) return;
    int row = -1, k = ST_FLOAT_TEST - 1;
    for (u32 i = 0; row < 0 && i < sc->nobjs; i++) if (st_float_class(sc->types + 32 * sc->objs[i].type) && k-- == 0) row = (int)i;
    for (u32 i = 0; row < 0 && i < sc->nobjs; i++) if (st_float_class(sc->types + 32 * sc->objs[i].type)) row = (int)i; /* fewer than k: the first */
    if (row < 0) { if (!t++) printf("float test: no floater row%c", 10); return; }
    const StFloat *f = NULL;
    for (int j = 0; j < st_nfloats; j++) if (st_floats[j].row == row) f = &st_floats[j];
    V3 x, z, p = f ? f->base : row_pos(&sc->objs[row]);
    row_axes(&sc->objs[row], &x, &z);
    V3 up = f ? f->up : vnorm(vcross(z, x));
    if (t % 600 == 0 || !f) { mario->pos = vadd(p, vmul(up, row_inst(row) ? row_inst(row)->reach + 100.0f : 250.0f)); /* over its model (LavaFloatingStepD's top is 750 over its origin) */ mario->hvel = v3(0, 0, 0); mario->vup = 0; test_nolost = 1; }
    if (f && t % 30 == 0)
        printf("float test t %d: row %d force %d/%d host %d, sunk %.1f (v44 %.2f, spring %.1f %.2f), mario on %d (ground row %d, %.0f over it)%c", t, row, f->fn, f->fstep, f->n,
               vdot(vsub(f->base, f->pos), f->up), f->v44, f->sval, f->svel, mario_ground >= 0 && insts[mario_ground].row == row,
               mario_ground >= 0 ? insts[mario_ground].row : -1, vdot(vsub(mario->pos, f->pos), f->up), 10);
    t++;
}
#endif

/* FlexibleSphere.cpp after Petari (FlexibleSandPlanetPartsA): idle until its SW_A is on (Wind effect), or without
 * one until Mario stands on it; then it grows by arg2 / 10000 (0.002) a frame up to arg0 / 10000 (1) and shrinks to
 * arg1 / 10000 (0.1), its collision scaled with it, its move level SE; at either end a quake: 60 frames of
 * shakeCameraInfinity(0.2, 3) and the earthquake level SE within 4000, a numb rumble with Mario on it. arg3 1: it
 * starts shrinking with a countdown (the timer SEs every 60 frames by what is left: 0..120 QUASI_0, ..600 _1, else
 * _2) and at its end vanishes (TIMER_A_0, VANISH, its dead switch). StSt: k its scale, n 0 grow / 1 shrink, on
 * enabled, t2 the shake timer, t3 mTimer. ponytail: its texture scaled 0.05 / scale + 0.95 (the shape callback's
 * texture matrix), the move SE's level parameter */
static void st_flex(Inst *in, StSt *g, int i)
{
    const Row *r = &sc->objs[in->row];
    float mx = r->arg[0] != -1 ? r->arg[0] / 10000.0f : 1.0f, mn = r->arg[1] != -1 ? r->arg[1] / 10000.0f : 0.1f;
    float rate = r->arg[2] != -1 ? r->arg[2] / 10000.0f : 0.002f;
    int vanish = r->arg[3] == 1;
    if (g->k == 0.0f) { /* init: mScale (the row's) */
        g->k = r->scale[0];
        if (vanish) { g->n = 1; g->t3 = (int)((g->k - mn) / rate); }
    }
    V3 p = v3(in->m[12], in->m[13], in->m[14]);
    float d = vlen(vsub(mario->pos, p));
    if (g->t2) {
        if (d < 4000.0f) g->lv[1] = se_level(SE_AT_LV_EARTHQUAKE, NULL, g->lv[1]);
        if (--g->t2 == 0) camera_shake_stop(g);
        goto place;
    }
    if (!g->on) {
        if (r->sw[SW_A] >= 0) {
            if (!sw_on(r, SW_A)) goto place;
            g->on = 1;
            fx_named("FlexibleSandPlanetPartsA", "Wind", in->m, NULL, NULL);
        } else if (mario_ground == i) g->on = 1; /* isActorOnPlayer */
        else goto place;
        printf("flexible sphere %d: on%c", in->row, 10);
    }
    g->lv[0] = se_level(SE_OJ_LV_FLEX_SPHERE_MOVE, &in->m[12], g->lv[0]);
    int quake = 0;
    if (g->n == 0) {
        if (g->k < mx) g->k += rate;
        else { g->n = 1; quake = 1; }
    } else if (g->k > mn) {
        g->k -= rate;
        if (vanish && g->t3 > 0) {
            if (!miss_running() && !star_demo && g->t3 % 60 == 0)
                se_start(g->t3 <= 120 ? SE_SY_TIMER_A_QUASI_0 : g->t3 <= 600 ? SE_SY_TIMER_A_1 : SE_SY_TIMER_A_2, NULL);
            g->t3--;
        }
    } else if (vanish) { /* kill: its dead switch, Vanish */
        se_start(SE_SY_TIMER_A_0, NULL);
        se_start(SE_OJ_FLEX_SPHERE_VANISH, &in->m[12]);
        fx_named("FlexibleSandPlanetPartsA", "Vanish", in->m, NULL, NULL);
        if (r->sw[SW_DEAD] >= 0) sw_set((Row *)r, SW_DEAD, 1);
        printf("flexible sphere %d: vanish%c", in->row, 10);
        row_kill(in->row);
        return;
    } else { g->n = 0; quake = 1; }
    if (quake && !g->t2) {
        g->t2 = 60;
        if (d < 4000.0f) camera_shake_infinity(g, 0.2f, 3.0f);
        if (mario_ground == i) pad_rumble(RUMBLE_NUMB); /* マリオ[しびれ] */
        printf("flexible sphere %d: quake at scale %d / 1000%c", in->row, (int)(g->k * 1000.0f), 10);
    }
place: {
        float old[16], s[3] = {g->k, g->k, g->k};
        memcpy(old, in->m, sizeof old);
        mat_translate_rot_scale(in->m, r->pos, r->rot, s);
        in->s = g->k; in->reach = in->md ? in->md->radius * g->k : in->reach;
        if (mario_ground == i) carry(old, in); /* (Mario on it moves with its surface) */
    }
}

/* SpinningBox.cpp after Petari (SpinningBox; IceBox is Mario's freeze's, not placed): its own body (binder 140 at 80
 * up, gravity at its place, its collision the instance's KCL moved with it and left out of its own binding), the
 * quaternion mRotate as its axes (its up turned 0.125 a frame to the ground's normal, then about it by -mRotateSpeed).
 * Fall (step > 30 on the ground: Wait), Wait (on the ground its gravity the ground's for the damping), Sliding (a kick
 * from Mario's side: Mario's front at 17, -0.08 a frame, rotate 0.02; walls / slopes over cos 0.4 bounce it at half
 * speed, BOUND SE), Spinning (a spin: Mario's front at 25, -0.01 a frame, rotate 0.5 -> 0.1, the SPIN SE each 2 of
 * turn, Blur; a wall or slope breaks it); both bind to the ground below within 65 (forceBindOnGround) and Wait under
 * 0.1. Spinning into Mario on the ground from its side: strong (over 10) / flip weak attack and its reflection
 * (mSlideSpeed = 0.5: Petari's bug kept), else a push; Sliding pushes him; both blow the walkers they touch
 * (sendMsgToEnemyAttackBlow) and break on one. Mario standing on it: Wait. A hip drop, a death area, water: kill:
 * BREAK, STAR_PIECE_BURST, its 3 star pieces 50 up (10 / 40), Break.
 * The 2P pointer's A on it (110 at 80 up) waiting, sliding or spinning: Pointed (still, its turn x 0.8 a frame, Touch,
 * SE_EM_LV_DPD_POINT; Wait once let go).
 * ponytail: no box-against-box reflection (AttributeGroupReflectSpinningBox), no electric
 * floor (isBindedDamageElectric), no shadow volume, no black hole, the slide SE's level parameter, no map object
 * sensors (only walkers) hit */
#define ST_SBOX_MAX 8
enum { SB_FALL, SB_WAIT, SB_SLIDING, SB_SPINNING, SB_POINTED };
typedef struct { int row, nrv, st, ground, onground, wall; float rot, slide, spin; V3 pos, vel, grav, gn, wn, slidedir, qy, qz; u32 lv; } StSb;
static StSb st_sbs[ST_SBOX_MAX];
static int st_nsbs;
static const Scene *st_sb_sc;
static StSb *st_sb(const Inst *in)
{
    if (st_sb_sc != sc) { st_nsbs = 0; st_sb_sc = sc; }
    for (int k = 0; k < st_nsbs; k++) if (st_sbs[k].row == in->row) return &st_sbs[k];
    if (st_nsbs == ST_SBOX_MAX) return NULL;
    StSb *b = &st_sbs[st_nsbs++];
    memset(b, 0, sizeof *b);
    const Row *r = &sc->objs[in->row];
    b->row = in->row; b->pos = row_pos(r); b->nrv = SB_FALL; b->st = -1;
    b->qy = vnorm(v3(in->m[4], in->m[5], in->m[6])); b->qz = vnorm(v3(in->m[8], in->m[9], in->m[10]));
    b->slidedir = v3(1, 0, 0);
    b->grav = vmul(up_at(b->pos, b->qy), -1.0f);
    return b;
}
static void st_sb_nrv(StSb *b, int n) { b->nrv = n; b->st = -1; }
static void st_sb_rebound(StSb *b) /* reboundVelocityFromCollision(0, 0, 1) */
{
    if (b->ground && vdot(b->vel, b->gn) < 0) b->vel = vsub(b->vel, vmul(b->gn, vdot(b->vel, b->gn)));
    if (b->wall && vdot(b->vel, b->wn) < 0) b->vel = vsub(b->vel, vmul(b->wn, vdot(b->vel, b->wn)));
}
static void st_sb_damp(StSb *b, V3 grav, float g, float gd, float ad, float vd, float hmin) /* applyVelocityDampAndGravity (as js_damp) */
{
    if (!b->ground) b->vel = vadd(b->vel, vmul(grav, g));
    V3 v = vmul(grav, vdot(grav, b->vel)), h = vsub(b->vel, v);
    h = vmul(h, b->ground ? gd : ad);
    if (vdot(v, grav) < 0) v = vmul(v, vd);
    b->vel = vadd(h, v);
    if (b->ground && vlen(vtangent(b->vel, b->gn)) < hmin) b->vel = vmul(b->gn, vdot(b->gn, b->vel));
}
static void st_sb_force_bind(StSb *b) /* forceBindOnGround(65, 0.5): the ground below within 65, half the way */
{
    V3 hp, n;
    int inst;
    if (kcl_line(b->pos, vadd(b->pos, vmul(b->grav, 65.0f)), &hp, &n, &inst) && insts[inst].row != b->row)
        b->pos = vadd(b->pos, vmul(vsub(hp, b->pos), 0.5f));
}
static int st_sb_wall_or_slope(const StSb *b, V3 *n) /* isBindedWallOrSlopeGround(cos 0.4) */
{
    if (b->wall) { *n = b->wn; return 1; }
    if (b->ground && vdot(b->gn, vmul(b->grav, -1.0f)) < 0.4f) { *n = b->gn; return 1; }
    return 0;
}
static void st_sb_kill(Inst *in, StSb *b) /* SpinningBox::kill */
{
    se_start(SE_OJ_SPIN_BOX_BREAK, &b->pos.x);
    se_start(SE_OJ_STAR_PIECE_BURST, &b->pos.x);
    launch_pieces(vsub(b->pos, vmul(b->grav, 50.0f)), vmul(b->grav, -1.0f), 3, 10.0f, 40.0f);
    fx_named("SpinningBox", "Break", in->m, NULL, NULL);
    printf("spinning box %d: break%c", in->row, 10);
    row_kill(in->row);
}
static int st_sb_side(const StSb *b, V3 *up) /* isPlayerExistSide(0, 0.25) */
{
    *up = vmul(b->grav, -1.0f);
    V3 d = vsub(mario->pos, b->pos);
    return vlen(d) < 1e-3f || fabsf(vdot(*up, vnorm(d))) < 0.25f;
}
static void st_sboxes_update(void)
{
    for (int i = 0; i < ninsts; i++) {
        Inst *in = &insts[i];
        const Row *r = &sc->objs[in->row];
        if (row_dead[in->row] || strcmp(sc->types + 32 * r->type, "SpinningBox")) continue;
        StSb *b = st_sb(in);
        if (!b) continue;
        int st = ++b->st, onp = mario_ground == i;
        float s = r->scale[0], dep;
        V3 up = vmul(b->grav, -1.0f), body = vadd(b->pos, vmul(b->qy, -40.0f * s)), mc = msens.c, side;
        /* control */
        if (in_death(b->pos) || in_water(b->pos, up, &dep)) { st_sb_kill(in, b); continue; }
        V3 sd = b->slidedir, norm;
        if (b->ground) { norm = b->gn; float k = vdot(norm, b->grav); if (fabsf(k) > 1e-6f) sd = vadd(sd, vmul(b->grav, -vdot(norm, sd) / k)); } /* calcPlanarProjectedVec */
        else { norm = up; sd = vtangent(sd, norm); }
        if (vlen(sd) > 1e-6f) b->slidedir = vnorm(sd);
        V3 ax = vcross(b->qy, norm); /* rotY.setRotate(up, norm, 0.125) */
        if (vlen(ax) > 1e-6f) {
            float c = vdot(b->qy, norm), a = acosf(c > 1 ? 1 : c < -1 ? -1 : c) * 0.125f;
            ax = vnorm(ax); b->qy = vnorm(rot_axis(b->qy, ax, a)); b->qz = vnorm(rot_axis(b->qz, ax, a));
        }
        b->qz = vnorm(vtangent(rot_axis(b->qz, b->qy, -b->rot), b->qy)); /* setRotate(up, -mRotateSpeed) */
        if (onp && b->nrv != SB_WAIT) st_sb_nrv(b, SB_WAIT), st = ++b->st;
        /* Mario's messages: receiveMsgPlayerAttack, receiveOtherMsg (kick) */
        if (hip_hit && hip_inst == i) { st_sb_kill(in, b); continue; } /* isMsgPlayerHipDrop */
        int msg = mario_offence(b, body, 160.0f * s, b->grav);
        if (msg == MSG_HITALL && b->nrv != SB_FALL && !onp) { /* isMsgPlayerHitAll: Spinning */
            b->slidedir = vtangent(mario->face, b->grav);
            if (vlen(b->slidedir) > 1e-6f) b->slidedir = vnorm(b->slidedir);
            b->rot = 0.5f; b->slide = 25.0f;
            se_start(SE_PM_SPIN_HIT, &b->pos.x); /* startSpinHitSound (CS), startBlowHitSound */
            m_punch(b, body, 0);
            st_sb_nrv(b, SB_SPINNING); st = ++b->st;
            printf("spinning box %d: spinning%c", in->row, 10);
        } else if (b->nrv != SB_SPINNING && !(b->nrv == SB_SLIDING && st < 30) && !onp && st_sb_side(b, &side) && mario_kick(body, 160.0f * s)) {
            b->slidedir = mario->face; b->slide = 17.0f; /* isMsgPlayerKick: Sliding */
            mario_kicked();
            st_sb_nrv(b, SB_SLIDING); st = ++b->st;
            printf("spinning box %d: kicked%c", in->row, 10);
        }
        /* its nerve */
        V3 n;
        V3 sbt = vsub(b->pos, vmul(b->grav, 80.0f)); /* initStarPointerTarget(110, (0, 80, 0)) */
        if (b->nrv != SB_FALL && b->nrv != SB_POINTED && p2_press(sbt, 110.0f)) { st_sb_nrv(b, SB_POINTED); st = ++b->st; }
        switch (b->nrv) {
        case SB_POINTED:
            if (st == 0) { b->vel = v3(0, 0, 0); dpd_hit_sound(); pad2_rumble(RUMBLE_WEAK); }
            fx_named("SpinningBox", "Touch", in->m, NULL, &b->wall);
            b->rot *= 0.8f; /* hPointedRotDamp */
            b->lv = se_level(SE_EM_LV_DPD_POINT, &b->pos.x, b->lv);
            if (!p2_press(sbt, 110.0f)) st_sb_nrv(b, SB_WAIT);
            break;
        case SB_FALL:
            st_sb_rebound(b);
            st_sb_damp(b, b->grav, 3.0f, 0.6f, 0.6f, 0.6f, 10.0f);
            if (b->ground && st > 30) st_sb_nrv(b, SB_WAIT);
            break;
        case SB_WAIT: {
            if (st == 0) { b->onground = 0; b->rot = 0.0f; }
            V3 g = b->grav;
            if (b->ground) { b->onground = 1; g = vmul(b->gn, -1.0f); }
            st_sb_rebound(b);
            if (b->onground) st_sb_damp(b, g, 3.0f, 0.0f, 0.0f, 0.6f, 10.0f);
            else st_sb_damp(b, g, 3.0f, 0.6f, 0.6f, 0.6f, 10.0f);
            break;
        }
        case SB_SLIDING: case SB_SPINNING: {
            int spin = b->nrv == SB_SPINNING;
            if (spin) {
                fx_named("SpinningBox", "Blur", in->m, NULL, b); /* emitEffect Blur, deleted at its end */
                if (st == 0) b->spin = 0.0f;
                b->rot = fminf(fmaxf(b->rot - 0.001f, 0.1f), 0.5f);
                b->slide = fminf(fmaxf(b->slide - 0.01f, 0.0f), 25.0f);
                b->spin += b->rot;
                if (b->spin > 2.0f) { while (b->spin > 2.0f) b->spin -= 2.0f; se_start(SE_OJ_SPIN_BOX_SPIN, &b->pos.x); }
            } else {
                if (st == 0) b->rot = 0.02f;
                b->rot = 0.02f; /* clamp(rot - 0.01, 0.02, 0.02) */
                b->slide = fminf(fmaxf(b->slide - 0.08f, 0.0f), 17.0f);
            }
            b->lv = se_level(SE_OJ_LV_SPIN_BOX_SLIDE, &b->pos.x, b->lv);
            if (b->slide <= 0.1f) { st_sb_nrv(b, SB_WAIT); break; }
            st_sb_rebound(b);
            b->vel = vmul(b->slidedir, b->slide);
            if (!b->ground) st_sb_force_bind(b);
            if (st_sb_wall_or_slope(b, &n)) {
                if (spin) { st_sb_kill(in, b); goto next; }
                se_start(SE_OJ_SPIN_BOX_BOUND, &b->pos.x);
                b->slidedir = vsub(b->slidedir, vmul(n, 2.0f * vdot(b->slidedir, n))); /* calcReflectionVector(1, 0) */
                b->slide *= 0.5f;
                if (vlen(b->slidedir) > 1e-6f) b->slidedir = vnorm(b->slidedir);
            }
            /* attackSensor: Mario from its side, walkers */
            if (!onp && st_sb_side(b, &side) && vlen(vsub(mc, body)) < 160.0f * s + HIT_BODY_R) {
                if (spin) {
                    if (mario->spin_timer <= 0 && mario->grounded) {
                        int hit = !mario->hurt_timer && mario_attack(b->slide > 10.0f ? ATK_STRONG : ATK_FLIP_WEAK, body);
                        if (hit) { /* hitReflection */
                            V3 d = vsub(body, mc);
                            if (vlen(d) > 1e-6f) { d = vnorm(d); b->slidedir = vsub(b->slidedir, vmul(d, 2.0f * vdot(b->slidedir, d))); b->slide = 0.5f; if (vlen(b->slidedir) > 1e-6f) b->slidedir = vnorm(b->slidedir); }
                        } else mario_push_out(body, 160.0f * s);
                    }
                } else mario_push_out(body, 160.0f * s);
            }
            for (int w = 0; w < nkuribo; w++) { /* sendMsgToEnemyAttackBlow */
                Kuribo *e = &kuribo[w];
                if (e->state == KURIBO_DEAD || !row_shown(e->row) || vlen(vsub(vadd(e->pos, vmul(e->up, 50.0f)), body)) > 160.0f * s + 60.0f) continue;
                if (walker_blow(e, body) == 1) { st_sb_kill(in, b); goto next; }
            }
            break;
        }
        }
        { /* the binder (its own collision left out), its base matrix, Mario carried */
            float old[16];
            memcpy(old, in->m, sizeof old);
            V3 c = vadd(b->pos, vadd(b->vel, vmul(up, 80.0f)));
            int keep = kcl_off_row;
            kcl_off_row = in->row;
            b->ground = collide_n(&c, up, 140.0f, &b->gn, &b->wn, &b->wall);
            kcl_off_row = keep;
            if (!b->ground) b->gn = up;
            b->pos = vsub(c, vmul(up, 80.0f));
            b->grav = vmul(up_at(b->pos, up), -1.0f);
            V3 x = vcross(b->qy, b->qz);
            float m[16] = {x.x * s, x.y * s, x.z * s, 0, b->qy.x * s, b->qy.y * s, b->qy.z * s, 0, b->qz.x * s, b->qz.y * s, b->qz.z * s, 0, b->pos.x, b->pos.y, b->pos.z, 1};
            memcpy(in->m, m, sizeof m);
            if (onp) carry(old, in);
        }
    next:;
    }
}

#ifdef ST_TWALL_TEST /* plain build XF=-DST_TWALL_TEST, HeavenlyBeachGalaxy/1: Mario Ice from frame 300 to 400 */
static void st_twall_test(void)
{
    if (game_frame == 100)
        for (u32 i = 0; i < sc->nobjs; i++)
            if (st_kind(sc->objs[i].type) == ST_TWALL) {
                mario->pos = vadd(row_pos(&sc->objs[i]), v3(0, 600.0f, 0)); mario->hvel = v3(0, 0, 0); mario->vup = 0;
                printf("twall test: Mario over row %u (%d %d %d)%c", i, (int)mario->pos.x, (int)mario->pos.y, (int)mario->pos.z, 10);
                break;
            }
    if (game_frame == 900) { player_mode = PM_ICE; printf("twall test: ice, Mario (%d %d %d)%c", (int)mario->pos.x, (int)mario->pos.y, (int)mario->pos.z, 10); }
    if (game_frame == 1000) { player_mode = PM_NORMAL; printf("twall test: normal%c", 10); }
}
#endif
#ifdef ST_VISIT /* plain build XF='-DST_VISIT=Class [-DST_VISIT_K=k] [-DST_VISIT_D=d]': from frame 60 Mario held 300
                * (and from 400 to 430) over its k-th row, the camera looking at it from d (1500) along its Z and 600 up */
#ifndef ST_VISIT_K
#define ST_VISIT_K 0
#endif
#ifndef ST_VISIT_D
#define ST_VISIT_D 1500.0f
#endif
#define ST_STR_(x) #x
#define ST_STR(x) ST_STR_(x)
static void st_visit(void)
{
    const char *cls = ST_STR(ST_VISIT);
    if (game_frame < 60) return;
    int k = 0;
    for (u32 i = 0; i < sc->nobjs; i++) {
        const Row *r = &sc->objs[i];
        if (strcmp(sc->types + 32 * r->type, cls) || k++ != ST_VISIT_K) continue;
        V3 x, z, p = row_pos(r);
        row_axes(r, &x, &z);
        V3 up = vnorm(vcross(z, x));
        if (game_frame < 90 || (game_frame >= 400 && game_frame < 430)) { mario->pos = vadd(p, vadd(vmul(up, 300.0f), vmul(z, 400.0f))); mario->hvel = v3(0, 0, 0); mario->vup = 0; } /* (again after a launch star's start) */
        camera_set_override(1, vadd(p, vadd(vmul(vnorm(z), ST_VISIT_D), vmul(up, 600.0f))), p, up, 45.0f);
        if (game_frame % 120 == 60) printf("visit f %u: %s row %u shown %d dead %d%c", game_frame, cls, i, row_shown((int)i), row_dead[i], 10);
#ifdef ST_VISIT_SLEEP /* -DST_VISIT_SLEEP: its SW_SLEEP on at frame 100 */
        if (game_frame == 100 && r->sw[SW_SLEEP] >= 0) { sw_set(r, SW_SLEEP, 1); printf("visit: row %u SW_SLEEP on%c", i, 10); }
#endif
#ifdef ST_VISIT_APPEAR /* -DST_VISIT_APPEAR: its SW_APPEAR on at frame 300 */
        if (game_frame == 300 && r->sw[SW_APPEAR] >= 0) { sw_set(r, SW_APPEAR, 1); printf("visit: row %u SW_APPEAR on%c", i, 10); }
#endif
#ifdef ST_VISIT_SWB /* -DST_VISIT_SWB: its SW_B on at frame 300 */
        if (game_frame == 300 && r->sw[SW_B] >= 0) { sw_set(r, SW_B, 1); printf("visit: row %u SW_B on%c", i, 10); }
#endif
#ifdef ST_VISIT_JET /* -DST_VISIT_JET: a thrown shell's attack at its place at frame 300 (st_jet_hit) */
        if (game_frame == 300) printf("visit: shell at row %u taken %d%c", i, st_jet_hit(v3(row_inst((int)i) ? row_inst((int)i)->m[12] : p.x, row_inst((int)i) ? row_inst((int)i)->m[13] : p.y, row_inst((int)i) ? row_inst((int)i)->m[14] : p.z)), 10);
#endif
#ifdef ST_VISIT_SWA_OF /* -DST_VISIT_SWA_OF=Class [-DST_VISIT_SWA_K=k]: that class's k-th row's SW_A on at frame 300 (a switch) */
#ifndef ST_VISIT_SWA_K
#define ST_VISIT_SWA_K 0
#endif
        if (game_frame == 300)
            for (u32 j = 0, n = 0; j < sc->nobjs; j++)
                if (!strcmp(sc->types + 32 * sc->objs[j].type, ST_STR(ST_VISIT_SWA_OF)) && n++ == ST_VISIT_SWA_K) { sw_set(&sc->objs[j], SW_A, 1); printf("visit: %s row %u SW_A on%c", ST_STR(ST_VISIT_SWA_OF), j, 10); break; }
#endif
        return;
    }
}
#endif
#ifdef ST_SB_TEST /* plain build XF=-DST_SB_TEST, ReverseKingdomGalaxy/1: from 400 Mario 190 off the first SpinningBox
                    * facing it, at 460 a spin (Spinning), the camera on it; its nerve and place logged */
static void st_sb_test(void)
{
    if (game_frame < 400) return;
    for (int k = 0; k < st_nsbs && st_sb_sc == sc; k++) {
        StSb *b = &st_sbs[k];
        V3 up = vmul(b->grav, -1.0f), f = vnorm(vtangent(v3(1, 0, 0), up));
        static int t0;
        if (!t0) t0 = (int)game_frame;
        if ((int)game_frame < t0 + 40) { mario->pos = vadd(vadd(b->pos, vmul(f, 190.0f)), vmul(up, 50.0f)); mario->hvel = v3(0, 0, 0); mario->vup = 0; mario->face = vmul(f, -1.0f); }
        if ((int)game_frame == t0 + 60) mario->spin_timer = SPIN_TIME;
        camera_set_override(1, vadd(b->pos, vadd(vmul(up, 1200.0f), vmul(f, 2500.0f))), b->pos, up, 45.0f);
        if (game_frame % 30 == 0) printf("sb test f %u: row %d nrv %d slide %d at (%d %d %d) ground %d%c", game_frame, b->row, b->nrv, (int)b->slide, (int)b->pos.x, (int)b->pos.y, (int)b->pos.z, b->ground, 10);
        return;
    }
    for (u32 i = 0; i < sc->nobjs; i++) /* none bound yet: Mario to the first one's row (its zone streams in) */
        if (!strcmp(sc->types + 32 * sc->objs[i].type, "SpinningBox")) {
            if (game_frame % 60 == 0) printf("sb test f %u: to row %u shown %d%c", game_frame, i, row_shown((int)i), 10);
            mario->pos = vadd(row_pos(&sc->objs[i]), v3(0, 400.0f, 0)); mario->hvel = v3(0, 0, 0); mario->vup = 0;
            break;
        }
}
#endif
#ifdef ST_BB_TEST /* plain build XF=-DST_BB_TEST, OceanFloaterLandGalaxy/1: from frame 60 Mario dropped 800 along the
                    * first BallBeamer's Z and 300 up (then left there), the camera behind him on the beamer */
static void st_bb_test(void)
{
    static int put;
    if (game_frame < 60) return;
    for (u32 i = 0; i < sc->nobjs; i++) {
        const Row *r = &sc->objs[i];
        if (strcmp(sc->types + 32 * r->type, "BallBeamer")) continue;
        V3 x, z, p = row_pos(r);
        row_axes(r, &x, &z);
        z = vnorm(z);
        V3 y = vnorm(vcross(z, x));
        if (game_frame >= 400 && vlen(vsub(mario->pos, p)) > 1500.0f && put++ < 20) { mario->pos = vadd(p, vadd(vmul(z, 800.0f), vmul(y, 300.0f))); mario->hvel = v3(0, 0, 0); mario->vup = 0; }
        camera_set_override(1, vadd(p, vadd(vmul(z, 2200.0f), vmul(y, 900.0f))), p, y, 45.0f);
        if (game_frame % 60 == 0) {
            StBb *o = st_bb((int)i);
            printf("bb test f %u: Mario %d off, nrv %d st %d, rings%c", game_frame, (int)vlen(vsub(mario->pos, p)), o ? o->nrv : -1, o ? o->st : -1, 10);
            for (int b = 0; o && b < ST_BB_RINGS; b++) if (o->b[b].on) printf("  ring %d st %d rad %d%c", b, o->b[b].st, (int)o->b[b].rad, 10);
        }
        return;
    }
}
#endif
#ifdef ST_COL_TEST /* plain build XF=-DST_COL_TEST, SkullSharkGalaxy/1: from frame 300 the camera on the first
                     * SubmarineVolcanoBigColumn, at 400 a 400 sphere struck at its place (tryColumnCollision's) */
static void st_col_test(void)
{
    if (game_frame < 300) return;
    for (u32 i = 0; i < sc->nobjs; i++) {
        const Row *r = &sc->objs[i];
        if (strcmp(sc->types + 32 * r->type, "SubmarineVolcanoBigColumn")) continue;
        V3 p = row_pos(r);
        camera_set_override(1, vadd(p, v3(3000.0f, 1500.0f, 0.0f)), vadd(p, v3(0, 1000.0f, 0)), v3(0, 1, 0), 45.0f);
        if (game_frame == 400) { printf("col test: strike row %u (%d %d %d)%c", i, (int)p.x, (int)p.y, (int)p.z, 10); for (int h = 0; h <= 3000; h += 300) for (int x = 0; x <= 2000; x += 200) st_column_strike(vadd(p, v3((float)x, (float)h, 0)), 400.0f); }
        if (game_frame % 30 == 0) printf("col test f %u: row %u dead %d n %d%c", game_frame, i, row_dead[i], st_get((int)i)->n, 10);
        return;
    }
}
#endif
/* MagicBell.cpp / Swinger.cpp after Petari (ReverseKingdomGalaxy's bell): its Bell model's polySurface2 (the bell,
 * mBellSwinger: length 100, gravity 0.6, damping 0.99) and polySurface1 (the clapper, mBellRodSwinger: 50, 0.3, 0.95)
 * hang from mPosition along its gravity. Wait: tryRing; Ring: on the first step its SW_A on (SE_OJ_HAPPY_BELL_SWITCH_ON)
 * if valid and off, SE_OJ_HAPPY_BELL_RING; both swingers updated, the clapper pushed out of the bell when they meet
 * (their directions' dot under 0.95), the hit mark there; past step 10 tryRing again; back to Wait (Ring effect off)
 * once the bell hangs (y under -0.99) and is still (acceleration under 0.1). A player attack on its body (70 at
 * (0, -80, 0) of the bell) in Wait or past step 10 of Ring: startRing from Mario 100 down, the hit 200 off; tryRing:
 * the star pointer on its target (100 at (0, -80, 0)) moving over 8 a frame on screen: startRing along the pointer's
 * world motion at its pointed place. startRing: the bell's acceleration set to that direction x (5 + its speed),
 * StarWandHitMark at the hit, Ring. Its body pushes Mario. ponytail: star pieces / 2P attacks (only Mario's
 * mario_offence), the shadow sphere (100), isExecScenarioStarter left out */
typedef struct { V3 p8, acc, d, x, y, z; float len, g, damp; } StSwing; /* Swinger: _8, mAcceleration, _20, _3C / _48 / _54 */
typedef struct { int row, nrv, st; V3 pos, grav, hit; StSwing b, r; } StBell;
#define ST_BELLS 4
static StBell st_bells[ST_BELLS];
static int st_nbells;
static const Scene *st_bell_sc;
static void st_swing_init(StSwing *s, V3 pos, const float m[16], float len, float g, float damp)
{
    memset(s, 0, sizeof *s);
    s->len = len; s->g = g; s->damp = damp; s->d = v3(0, -1.0f, 0);
    s->x = vnorm(v3(m[0], m[1], m[2])); s->y = vnorm(v3(m[4], m[5], m[6])); s->z = vnorm(v3(m[8], m[9], m[10]));
    s->p8 = v3(pos.x, pos.y - len, pos.z);
}
static void st_swing_update(StSwing *s, V3 pos, V3 grav) /* Swinger::update, updateSwingMtx */
{
    s->acc = vadd(vmul(s->acc, s->damp), vmul(grav, s->g));
    s->p8 = vadd(s->p8, s->acc);
    s->d = vsub(s->p8, pos);
    s->d = vlen(s->d) < 1e-6f ? v3(0, -1.0f, 0) : vnorm(s->d);
    s->p8 = vadd(vmul(s->d, s->len), pos);
    s->acc = vsub(s->acc, vmul(s->d, vdot(s->d, s->acc)));
    s->y = vmul(s->d, -1.0f);
    V3 old = s->x;
    s->x = vcross(s->y, s->z);
    if (vlen(s->x) < 1e-6f) s->x = old;
    s->x = vnorm(s->x);
    s->z = vnorm(vcross(s->x, s->y));
}
static StBell *st_bell(int row)
{
    if (st_bell_sc != sc) { st_nbells = 0; st_bell_sc = sc; }
    for (int k = 0; k < st_nbells; k++) if (st_bells[k].row == row) return &st_bells[k];
    if (st_nbells == ST_BELLS) return NULL;
    StBell *o = &st_bells[st_nbells++];
    const Row *r = &sc->objs[row];
    float m[16];
    memset(o, 0, sizeof *o);
    o->row = row; o->pos = row_pos(r); o->grav = vmul(up_at(o->pos, v3(0, 1, 0)), -1.0f); /* calcGravity */
    mat_translate_rot_scale(m, r->pos, r->rot, r->scale); /* makeMtxTR */
    st_swing_init(&o->b, o->pos, m, 100.0f, 0.6f, 0.99f);
    st_swing_init(&o->r, o->pos, m, 50.0f, 0.3f, 0.95f);
    return o;
}
static void st_bell_mtx(const StSwing *s, V3 pos, float sc3, float m[16]) /* its joint: the swing axes x its scale at mPosition */
{
    mat_identity(m);
    m[0] = s->x.x * sc3; m[1] = s->x.y * sc3; m[2] = s->x.z * sc3;
    m[4] = s->y.x * sc3; m[5] = s->y.y * sc3; m[6] = s->y.z * sc3;
    m[8] = s->z.x * sc3; m[9] = s->z.y * sc3; m[10] = s->z.z * sc3;
    m[12] = pos.x; m[13] = pos.y; m[14] = pos.z;
}
static V3 st_bell_body(const StBell *o) /* its sensor: (0, -80, 0) in the bell's frame (getBaseMtx: mSurface2Mtx) */
{
    return vadd(o->pos, vmul(o->b.y, -80.0f));
}
static void st_bell_ring(StBell *o, V3 dir, V3 hit) /* startRing */
{
    float v = vlen(o->b.acc);
    o->b.acc = vmul(dir, 5.0f + v);
    o->hit = hit;
    float m[16];
    mat_identity(m); m[12] = hit.x; m[13] = hit.y; m[14] = hit.z;
    fx_named("Bell", "starwandhitmark", m, NULL, NULL);
    o->nrv = 1; o->st = -1;
}
static int st_bell_try_ring(StBell *o) /* tryRing: isStarPointerPointing (100 at the body) and its screen speed over 8 */
{
    if (cur_vx * cur_vx + cur_vy * cur_vy <= 64.0f || !sth_pointing(st_bell_body(o), 100.0f)) return 0;
    V3 eo, ed, ce, cw, cu;
    float fovy;
    cursor_ray(&eo, &ed);
    camera_pose(&ce, &cw, &cu, &fovy);
    V3 fw = vnorm(vsub(cw, ce)), sd = vnorm(vcross(fw, cu)), up = vcross(sd, fw);
    V3 dir = vadd(vmul(sd, cur_vx), vmul(up, -cur_vy)); /* getStarPointerWorldVelocityDirection */
    dir = vlen(dir) < 1e-6f ? v3(1, 0, 0) : vnorm(dir);
    V3 hit = vadd(eo, vmul(ed, vdot(vsub(o->pos, eo), ed))); /* calcStarPointerWorldPointingPos at its depth */
    st_bell_ring(o, dir, hit);
    return 1;
}
static void st_bells_update(void)
{
    for (int i = 0; i < ninsts; i++) {
        Inst *in = &insts[i];
        if (!in->bell || !row_shown(in->row)) continue;
        StBell *o = st_bell(in->row);
        if (!o) continue;
        const Row *r = &sc->objs[in->row];
        int st = ++o->st;
        V3 body = st_bell_body(o);
        int hit = mario_offence(o, body, 70.0f, o->grav) != MSG_NONE; /* receiveMsgPlayerAttack */
#ifdef ST_BELL_TEST /* plain XF=-DST_BELL_TEST, ReverseKingdomGalaxy/2: from 60 the camera on the bell, Mario held 600 off,
                     * at 300 and 700 a hit as Mario's spin from there; its state every 30 frames */
        if (game_frame >= 60) {
            V3 side = vnorm(vcross(o->grav, v3(0, 0, 1)));
            if (game_frame < 900) { mario->pos = vadd(o->pos, vadd(vmul(side, 600.0f), vmul(o->grav, 150.0f))); mario->hvel = v3(0, 0, 0); mario->vup = 0; }
            camera_set_override(1, vadd(o->pos, vadd(v3(0, 0, 900.0f), vmul(o->grav, -200.0f))), vadd(o->pos, vmul(o->grav, 80.0f)), vmul(o->grav, -1.0f), 45.0f);
            if (game_frame == 300 || game_frame == 700) hit = 1;
            if (game_frame % 30 == 0) printf("bell test f %u: nrv %d st %d bell (%.2f %.2f %.2f) clapper (%.2f %.2f %.2f) sw_a %d%c", game_frame, o->nrv, o->st,
                                           o->b.d.x, o->b.d.y, o->b.d.z, o->r.d.x, o->r.d.y, o->r.d.z, r->sw[SW_A] >= 0 && sw_on(r, SW_A), 10);
        }
#endif
        if (hit && (o->nrv == 0 || st > 10)) {
            V3 d = vsub(o->pos, mario->pos);
            d.y += 100.0f;
            d = vlen(d) < 1e-6f ? d : vnorm(d);
            st_bell_ring(o, d, vadd(vmul(d, -200.0f), o->pos));
            st = ++o->st;
            printf("magic bell %d: hit%c", in->row, 10);
        }
        if (o->nrv == 0) { /* exeWait */
            if (st_bell_try_ring(o)) { st = ++o->st; printf("magic bell %d: pointer%c", in->row, 10); }
        }
        if (o->nrv == 1) { /* exeRing */
            if (st == 0) {
                if (r->sw[SW_A] >= 0 && !sw_on(r, SW_A)) { sw_set(r, SW_A, 1); se_start(SE_OJ_HAPPY_BELL_SWITCH_ON, &o->pos.x); }
                se_start(SE_OJ_HAPPY_BELL_RING, &o->pos.x);
            }
            st_swing_update(&o->b, o->pos, o->grav);
            st_swing_update(&o->r, o->pos, o->grav);
            if (vdot(o->b.d, o->r.d) < 0.95f) { /* the clapper meets the bell */
                V3 v = vsub(o->b.d, o->r.d);
                v = vsub(v, vmul(o->r.d, vdot(o->r.d, v)));
                v = vlen(v) < 1e-6f ? v3(0, 0, 0) : vnorm(v);
                float a = vdot(o->b.acc, v), b = vdot(o->r.acc, v), b0 = b >= 0.0f ? 0.0f : b;
                if (a - b0 > 0.0f) {
                    o->r.acc = vadd(o->r.acc, vsub(vmul(v, a - b0), o->r.acc)); /* accel(v x (a - b0) - its acceleration) */
                    o->hit = o->r.p8;
                }
            }
            float m[16];
            st_bell_mtx(&o->r, o->pos, r->scale[0], m);
            fx_named("Bell", "Ring", m, NULL, o); /* (kept while it rings: deleteEffect at Wait) */
            if (!(st > 10 && st_bell_try_ring(o)) && o->b.d.y < -0.99f && vdot(o->b.acc, o->b.acc) < 0.1f * 0.1f) {
                o->nrv = 0; o->st = -1;
                printf("magic bell %d: still%c", in->row, 10);
            }
        }
        mario_push_out(body, 70.0f); /* attackSensor: sendMsgPush */
    }
}
static void st_bell_joints(Inst *in) /* polySurface2 (the bell, also its base) and polySurface1 (the clapper): the
                                       * swing matrices, the instance at its place */
{
    StBell *o = st_bell(in->row);
    Anim *a = in->anim;
    if (!o || !a || !a->skin || a->skin->njoints < 3) return;
    float inv[16], m[16];
    const Row *r = &sc->objs[in->row];
    mat_identity(in->m); in->m[12] = o->pos.x; in->m[13] = o->pos.y; in->m[14] = o->pos.z;
    mat_identity(inv); inv[12] = -o->pos.x; inv[13] = -o->pos.y; inv[14] = -o->pos.z;
    st_bell_mtx(&o->b, o->pos, r->scale[0], m); mat_mul(a->world[2], inv, m); memcpy(a->world[0], a->world[2], 64);
    st_bell_mtx(&o->r, o->pos, r->scale[0], m); mat_mul(a->world[1], inv, m);
}
/* Balloonfish.cpp after Petari (TearDropGalaxy): dead until its SW_APPEAR (listenStageSwitchOnAppear: AppearFromBox,
 * SE_EM_BLNFISH_APPEAR). Wait: appearance clip, PRE_DASH SE; its scale 1 -> hWaitMaxScale 1.5 over hWaitTime 120 while
 * blendQuatFrontUp turns its Z 0.1 toward Mario's centre + 10 x his velocity and its Y 0.02 toward its gravity's up;
 * past 120 Dash: Attack clip, SwimBubble, hDashVel 10 along its Z, scale 1.5 -> 0.5 over hDashTime 180, then
 * DashEnd (AttackEnd, 95 frames), killed (Death, EXPLOSION SE) at its end or out of water (its body: 100 at 60 up,
 * x its scale). Its body pushes Mario in Wait's first 82 frames, else hurts him (sendMsgEnemyAttackMaximum, a push if
 * not taken); a thrown shell kills it, a star piece starts its AnimScaleController's hit reaction (default
 * AnimScaleParam). The 2P pointer's A on it (110 at 80 up) waiting or dashing binds it (StarPointerBind: still, its clip
 * held, its AnimScaleController's DpdVibration, Touch, SE_EM_LV_DPD_POINT), then back to that nerve where it was
 * (mNerveBeforeBind). ponytail: its binder (100) does not stop it on the map, no light control */
enum { BF_DEAD, BF_WAIT, BF_DASH, BF_DASHEND, BF_GONE, BF_BIND };
typedef struct { int row, nrv, st, nbs, ascn, asct, prevn; float s, ascy, ascv; V3 pos, vel, x, y, z, g; u32 lv; } StBf; /* prevn: mNerveBeforeBind */
#define ST_BFS 8
static StBf st_bfs[ST_BFS];
static int st_nbfs;
static const Scene *st_bf_sc;
static const float st_bf_asc[7] = {0.2f, 0.91f, 0.2f, 1.8f, 0.06f, 0.12f, 0.91f}; /* AnimScaleParam's defaults (AnimScaleController(nullptr)) */
static void st_bf_init(void)
{
    if (st_bf_sc == sc) return;
    st_bf_sc = sc; st_nbfs = 0;
    int t = scene_type(sc, "Balloonfish");
    for (u32 i = 0; t >= 0 && i < sc->nobjs && st_nbfs < ST_BFS; i++) {
        const Row *r = &sc->objs[i];
        if ((int)r->type != t) continue;
        StBf *o = &st_bfs[st_nbfs++];
        float m[16];
        memset(o, 0, sizeof *o);
        o->row = (int)i; o->nrv = BF_DEAD; o->pos = row_pos(r); o->s = 1.0f; o->ascy = 1.0f;
        mat_translate_rot_scale(m, r->pos, r->rot, r->scale); /* mQuat.setEuler(mRotation) */
        o->x = vnorm(v3(m[0], m[1], m[2])); o->y = vnorm(v3(m[4], m[5], m[6])); o->z = vnorm(v3(m[8], m[9], m[10]));
    }
}
static void st_bf_frame_turn(StBf *o, V3 from, V3 to, float rate) /* q.mult(setRotate(from, to, rate)) on its axes */
{
    V3 ax = vcross(from, to);
    float l = vlen(ax), c = vdot(from, to);
    if (l < 1e-6f) return; /* (same direction; opposite: turnRandomVector's nudge left out) */
    float a = atan2f(l, c) * rate;
    ax = vmul(ax, 1.0f / l);
    o->x = vnorm(rot_axis(o->x, ax, a)); o->y = vnorm(rot_axis(o->y, ax, a)); o->z = vnorm(rot_axis(o->z, ax, a));
}
static V3 st_bf_body(const StBf *o) { return vadd(o->pos, vmul(o->y, 60.0f * o->s)); } /* its body sensor (0, 60 x scale, 0) */
static void st_bf_kill(StBf *o)
{
    float m[16];
    basis_matrix(m, o->pos, o->y, o->z, 0);
    fx_named("Balloonfish", "Death", m, NULL, NULL);
    se_start(SE_EM_BLNFISH_EXPLOSION, &o->pos.x);
    o->nrv = BF_GONE;
    row_kill(o->row);
    printf("balloonfish %d: killed%c", o->row, 10);
    game_rebind();
}
static int st_bf_jet(V3 p)
{
    for (int k = 0; k < st_nbfs && st_bf_sc == sc; k++) {
        StBf *o = &st_bfs[k];
        if (o->nrv == BF_DEAD || o->nrv == BF_GONE) continue;
        if (vlen(vsub(p, st_bf_body(o))) < 100.0f * o->s + 50.0f) { st_bf_kill(o); return 1; }
    }
    return 0;
}
static int st_bf_shot(V3 p)
{
    for (int k = 0; k < st_nbfs && st_bf_sc == sc; k++) {
        StBf *o = &st_bfs[k];
        if (o->nrv == BF_DEAD || o->nrv == BF_GONE) continue;
        if (vlen(vsub(p, st_bf_body(o))) < 100.0f * o->s + 30.0f) { o->ascn = ASC_HIT; o->asct = -1; return 1; } /* startHitReaction */
    }
    return 0;
}
static void st_bfs_update(void)
{
    st_bf_init();
    for (int k = 0; k < st_nbfs; k++) {
        StBf *o = &st_bfs[k];
        if (o->nrv == BF_GONE) continue;
        Inst *in = (Inst *)row_inst(o->row);
        if (o->nrv == BF_DEAD) {
            if (!row_shown(o->row)) continue;
            o->nrv = BF_WAIT; o->st = -1; /* appear */
            float m[16];
            basis_matrix(m, o->pos, o->y, o->z, 0);
            fx_named("Balloonfish", "AppearFromBox", m, NULL, NULL);
            se_start(SE_EM_BLNFISH_APPEAR, &o->pos.x);
            printf("balloonfish %d: appear%c", o->row, 10);
        }
        if (!dx_row_moves(o->row)) continue;
        asc_core(&o->ascn, &o->asct, &o->ascy, &o->ascv, st_bf_asc); /* control */
        int st = ++o->st;
        o->g = vmul(up_at(o->pos, o->y), -1.0f);
        V3 bft = vadd(o->pos, vmul(o->y, 80.0f)); /* initStarPointerTarget(110, (0, 80, 0)) */
        if (o->nrv != BF_BIND && p2_press(bft, 110.0f)) { o->prevn = o->nrv; o->nrv = BF_BIND; o->st = st = 0; } /* (exeWait / exeDash's end) */
        if (o->nrv == BF_BIND) { /* exeStarPointerBind */
            if (st == 0) { dpd_hit_sound(); pad2_rumble(RUMBLE_WEAK); if (o->ascn == ASC_STOP) { o->ascy = 1.0f; o->ascv = 0.0f; } o->ascn = ASC_DPD; o->asct = -1; }
            if (in) { fx_named("Balloonfish", "Touch", in->m, NULL, &o->prevn); if (in->anim) in->anim->speed = 0.0f; }
            o->lv = se_level(SE_EM_LV_DPD_POINT, &o->pos.x, o->lv);
            o->vel = v3(0, 0, 0);
            if (!p2_press(bft, 110.0f)) { o->nrv = o->prevn; o->st = 1; o->ascn = ASC_ANIM; o->asct = -1; if (in && in->anim) in->anim->speed = 1.0f; } /* setNerve(mNerveBeforeBind): not its first step again */
        } else if (o->nrv == BF_WAIT) {
            if (st == 0) { o->vel = v3(0, 0, 0); o->nbs = 0; if (in) obj_play(in, "appearance", 0, 0); se_start(SE_EM_BLNFISH_PRE_DASH, &o->pos.x); }
            V3 t = vsub(vadd(msens.c, vmul(vadd(mario->hvel, vmul(mario->up, mario->vup)), 10.0f)), o->pos);
            float ratio = (float)o->nbs / 120.0f;
            o->s = (1.0f - ratio) * 1.0f + ratio * 1.5f;
            if (vlen(t) > 1e-3f) st_bf_frame_turn(o, o->z, vnorm(t), 0.1f); /* blendQuatFrontUp: its Z toward the target */
            V3 ty = vsub(vmul(o->g, -1.0f), vmul(o->z, vdot(vmul(o->g, -1.0f), o->z)));
            if (vlen(ty) > 1e-3f) st_bf_frame_turn(o, o->y, vnorm(ty), 0.02f); /* its Y toward the gravity's up */
            if (o->nbs > 120) { o->nrv = BF_DASH; o->st = -1; continue; }
            o->nbs++;
        } else { /* exeDash (Dash, DashEnd) */
            if (st == 0) { o->nbs = 0; if (in) obj_play(in, o->nrv == BF_DASH ? "attack" : "attackend", 0, 0); o->vel = vmul(o->z, 10.0f); } /* hDashVel */
            if (in) fx_named("Balloonfish", "SwimBubble", in->m, in->anim && in->anim->skin ? (const float (*)[16])in->anim->world : NULL, o);
            o->lv = se_level(SE_EM_LV_BLNFISH_DASH, &o->pos.x, o->lv);
            int max = o->nrv == BF_DASH ? 180 : 95;
            if (o->nrv == BF_DASH) { float r = (float)o->nbs / 180.0f; o->s = 1.5f * (1.0f - r) + 0.5f * r; }
            if (max < o->nbs) {
                if (o->nrv == BF_DASH) { o->nrv = BF_DASHEND; o->st = -1; continue; }
                st_bf_kill(o); return;
            }
            float dep;
            if (!in_water(st_bf_body(o), vmul(o->g, -1.0f), &dep)) { st_bf_kill(o); return; }
            o->nbs++;
        }
        o->pos = vadd(o->pos, o->vel);
        V3 b = st_bf_body(o), mc = msens.c;
        if (vlen(vsub(mc, b)) < 100.0f * o->s + HIT_BODY_R) { /* attackSensor */
            if (o->nrv == BF_WAIT && st < 82) mario_push_out(b, 100.0f * o->s);
            else if (!mario_attack(ATK_MAXIMUM, b)) mario_push_out(b, 100.0f * o->s);
        }
        if (in) { /* calcAndSetBaseMtx: its quaternion at its place, scale x the controller's _C */
            float sy = o->ascy, sx = sqrtf(1.0f / sy), s = o->s;
            mat_identity(in->m);
            in->m[0] = o->x.x * sx * s; in->m[1] = o->x.y * sx * s; in->m[2] = o->x.z * sx * s;
            in->m[4] = o->y.x * sy * s; in->m[5] = o->y.y * sy * s; in->m[6] = o->y.z * sy * s;
            in->m[8] = o->z.x * sx * s; in->m[9] = o->z.y * sx * s; in->m[10] = o->z.z * sx * s;
            in->m[12] = o->pos.x; in->m[13] = o->pos.y; in->m[14] = o->pos.z;
            in->s = s;
        }
#ifdef ST_BF_TEST
        if (game_frame % 30 == 0) printf("balloonfish %d: nrv %d nbs %d scale %.2f at (%d %d %d)%c", o->row, o->nrv, o->nbs, o->s, (int)o->pos.x, (int)o->pos.y, (int)o->pos.z, 10);
#endif
    }
}
static void st_bfs_draw(void) /* initShadowVolumeSphere(80 x its scale) */
{
    for (int k = 0; k < st_nbfs && st_bf_sc == sc; k++) {
        const StBf *o = &st_bfs[k];
        if (o->nrv == BF_DEAD || o->nrv == BF_GONE) continue;
        draw_shadow(o->pos, vmul(o->g, -1.0f), o->z, 80.0f * o->s, 80.0f * o->s, 0.0f, 50.0f, 1000.0f);
    }
}
static void st_update(void)
{
#ifdef ST_MAPBOARD_TEST /* the camera on the board, 2500 in front of it */
    {
        int t = scene_type(sc, "AstroMapBoard");
        for (u32 i = 0; t >= 0 && i < sc->nobjs; i++)
            if ((int)sc->objs[i].type == t) {
                V3 x, z, p = row_pos(&sc->objs[i]);
                row_axes(&sc->objs[i], &x, &z);
                camera_set_override(1, vadd(p, vmul(z, 2500.0f)), p, vcross(z, x), 45.0f);
                break;
            }
    }
#endif
#ifdef ST_COL_TEST
    st_col_test();
#endif
#ifdef ST_CCM_TEST
    st_ccm_test();
#endif
#ifdef ST_FLOAT_TEST
    st_float_test();
#endif
#ifdef ST_BB_TEST
    st_bb_test();
#endif
#ifdef ST_SB_TEST
    st_sb_test();
#endif
#ifdef ST_VISIT
    st_visit();
#endif
#ifdef ST_TWALL_TEST
    st_twall_test();
#endif
    st_flags_update();
    st_objs_update();
#ifdef ST_FL_TEST
    st_fl_test();
#endif
#ifdef ST_MP_TEST
    st_mp_test();
#endif
    st_bfs_update();
    st_bells_update();
    st_bbeamers_update();
    st_sboxes_update();
#ifdef ST_FLAG_TEST
    st_flag_test();
#endif
}
/* SimpleMirrorObj (MirrorReflectionTwinFallLake) and MirrorCamera / GameScene::drawMirror after Petari: while the
 * player is in a MirrorArea, the frame first drawn by the mirror camera (the camera's eye, target and up reflected in
 * the mirror's plane, re-squared as MirrorCamera::updateViewMtx) with the MirrorMapObj models (SimpleMirrorReflectionObj:
 * MirrorModelTwinFallLake; a Sky with arg0 0: its MirrorReflectionModel, at the reflected eye), captured
 * (CaptureScreenIndirect), the depth cleared by the frame's own render_begin; the mirror's surface then textured with
 * it through the mirror camera (MirrorReflectionMtxSetter), its material's alpha. Outside the area: its own model.
 * ponytail: the picture at 320 x 224 (16-bit); fillScreen's blue left to the frame's clear */
static int st_mirror_on(void)
{
#ifdef MIRROR_OFF /* test builds: the surface's own model, for a comparison */
    return 0;
#endif
    return st_mir.at == sc && st_mir.ok && st_mir.inst < ninsts && area_obj("MirrorAreaCube", mario->pos) >= 0; /* isPlayerInAreaObj("MirrorArea") */
}
static void st_mirror_pass(V3 ce, V3 cw, V3 cu)
{
    if (!st_mirror_on()) return;
    V3 n = st_mir.n;
    V3 e = vsub(ce, vmul(n, 2.0f * vdot(n, vsub(ce, st_mir.p)))), t = vsub(cw, vmul(n, 2.0f * vdot(n, vsub(cw, st_mir.p))));
    V3 u = vsub(cu, vmul(n, 2.0f * vdot(n, cu)));
    float eye[3] = {e.x, e.y, e.z}, target[3] = {t.x, t.y, t.z}, up[3] = {u.x, u.y, u.z};
    render_begin(eye, target, up);
    int sky = 0;
    for (int i = 0; i < ninsts; i++) { /* Sky::init: arg0 0 makes its 鏡内モデル (the same model, the sky's matrix) */
        const Inst *in = &insts[i];
        if (!in->sky || in->md->radius <= 0 || sc->objs[in->row].arg[0] != 0) continue;
        float cm[16], k = 108000.0f / (in->md->radius * in->s);
        memcpy(cm, in->m, 64);
        for (int j = 0; j < 12; j++) if (j % 4 != 3) cm[j] *= k;
        cm[12] = e.x; cm[13] = e.y; cm[14] = e.z;
        inst_draw(in, in->md, cm);
        sky = 1;
    }
    if (sky) render_clear_depth();
    for (int i = 0; i < ninsts; i++)
        if (st_kind(sc->objs[insts[i].row].type) == ST_MIRRORMODEL && row_shown(insts[i].row)) inst_draw(&insts[i], insts[i].md, insts[i].m);
    render_mirror_capture();
}
static void st_mirror_draw(void)
{
    if (st_mir.at != sc || st_mir.inst < 0 || st_mir.inst >= ninsts) return;
    const Inst *in = &insts[st_mir.inst];
    if (!row_shown(in->row)) return;
    if (!render_mirror_surface(in->md, in->m)) inst_draw(in, in->md, in->m);
}
/* SwingLight.cpp after Petari (TeresaMansionLightA / B, SandRiverLightA): a MapObjActor with a rotator and a rail
 * mover (the instance's) whose SW_A does not hold them back (mp_running); its LightCylinder, the
 * "<...>GlaringLight<...>" model (getGlaringLightModelName; slice.py EXTRA) on the lamp's matrix (mHostMtx), dead
 * until appearLight (st_objs_update: g->on), then drawn with its own animations (tryStartAllAnim: the model's);
 * TeresaMansionGlaringLightB's bloom model ("<model>Bloom", slice.py EXTRA) in the bloom pass; its light volume:
 * st_light_volumes. ponytail: drawn with the map objects */
static void st_swlights_draw(void)
{
    for (int i = 0; i < ninsts; i++) {
        const Inst *in = &insts[i];
        if (st_kind(sc->objs[in->row].type) != 118 || in->invisible || !row_shown(in->row) || !st_get(in->row)->on) continue;
        const char *n = sc->types + 32 * sc->objs[in->row].type;
        const Model *md = scene_model(sc, !strcmp(n, "TeresaMansionLightA") ? "TeresaMansionGlaringLightA" :
                                          !strcmp(n, "TeresaMansionLightB") ? "TeresaMansionGlaringLightB" : "SandRiverGlaringLightA");
        if (!md || render_clip_judge(&in->m[12], 2000.0f, 1e9f)) continue; /* setupClippingRadius(2000) */
        render_model(md, in->m, 0x80, 0x80, 0x80);
        const Model *bm = !strcmp(n, "TeresaMansionLightB") ? scene_model(sc, "TeresaMansionGlaringLightBBloom") : NULL;
        if (bm) render_bloom_model(bm, in->m);
    }
}
/* LightCylinder::draw (DrawType_VolumeModel): its VolumeModelDrawer, "<class>LightVolume" (slice.py VOLM) on the
 * host's matrix (its base matrix: the instance's, its scale taken out), a SwingLight's once its light appeared
 * (colour Color8(0): 255 218 100 160), a GravityLight's always (170 170 255 140); the eye counts as inside within 100
 * of every face (the near plane). Drawn after the opaque scene (game.c), ClipArea's pass long done (render.c
 * render_light_volume). LIGHT_VOLUME_OFF: none (a box over the volume's screen extent set, then filled, a light) */
static void st_light_volumes(V3 eye)
{
#ifndef LIGHT_VOLUME_OFF
    u32 sz = 0;
    const u8 *vb = scene_blob_g ? blob_chunk(scene_blob_g, "VOLM", &sz) : NULL;
    if (!vb || sz < 4 || !*(const u32 *)vb) return;
    static float w[320][3];
    for (int i = 0; i < ninsts; i++) {
        const Inst *in = &insts[i];
        int k = st_kind(sc->objs[in->row].type);
        if ((k != 118 && k != 117) || in->invisible || !row_shown(in->row) || (k == 118 && !st_get(in->row)->on)) continue;
        char key[40];
        snprintf(key, sizeof key, "%sLightVolume", sc->types + 32 * sc->objs[in->row].type);
        const u8 *e = vb + 4, *hit = NULL;
        for (u32 j = 0; j < *(const u32 *)vb && !hit; j++) {
            u32 nv = *(const u16 *)(e + 32), nt = *(const u16 *)(e + 34), len = 36 + 12 * nv + 6 * nt;
            if (!strcmp((const char *)e, key)) hit = e;
            else e += len + (-len & 3);
        }
        if (!hit) continue;
        u32 nv = *(const u16 *)(hit + 32), nt = *(const u16 *)(hit + 34);
        if (nv > 320) nv = 320;
        const float *p = (const float *)(hit + 36);
        const u16 *ix = (const u16 *)(hit + 36 + 12 * nv);
        V3 ax[3];
        for (int c = 0; c < 3; c++) ax[c] = vnorm(v3(in->m[4 * c], in->m[4 * c + 1], in->m[4 * c + 2]));
        V3 cen = v3(0, 0, 0);
        for (u32 v = 0; v < nv; v++) {
            V3 q = vadd(v3(in->m[12], in->m[13], in->m[14]), vadd(vmul(ax[0], p[3 * v]), vadd(vmul(ax[1], p[3 * v + 1]), vmul(ax[2], p[3 * v + 2]))));
            w[v][0] = q.x; w[v][1] = q.y; w[v][2] = q.z;
            cen = vadd(cen, q);
        }
        cen = vmul(cen, 1.0f / (float)nv);
        float rad = 0.0f;
        for (u32 v = 0; v < nv; v++) { float d = vlen(vsub(v3(w[v][0], w[v][1], w[v][2]), cen)); if (d > rad) rad = d; }
        if (!render_visible(&cen.x, rad)) continue;
        int inside = 1;
        for (u32 t = 0; t < nt && inside; t++) {
            V3 a = v3(w[ix[3 * t]][0], w[ix[3 * t]][1], w[ix[3 * t]][2]), b = v3(w[ix[3 * t + 1]][0], w[ix[3 * t + 1]][1], w[ix[3 * t + 1]][2]),
               c = v3(w[ix[3 * t + 2]][0], w[ix[3 * t + 2]][1], w[ix[3 * t + 2]][2]);
            V3 n = vcross(vsub(b, a), vsub(c, a));
            float l = vlen(n);
            if (l > 1e-6f && vdot(vmul(n, 1.0f / l), vsub(eye, a)) > 100.0f) inside = 0;
        }
        static const u8 swing[4] = {255, 218, 100, 160}, grav[4] = {170, 170, 255, 140};
        render_light_volume((const float (*)[3])w, (int)nv, ix, (int)nt, inside, k == 117 ? grav : swing);
    }
#else
    (void)eye;
#endif
}
static void st_draw(void)
{
    st_swlights_draw();
    st_mirror_draw();
    st_flags_draw();
    st_bbeamers_draw();
    st_columns_draw();
    st_ccm_draw();
    st_bfs_draw();
    st_mp_draw();
}
