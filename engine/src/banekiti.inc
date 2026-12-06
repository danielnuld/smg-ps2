/* banekiti.inc: MapObj/Banekiti.cpp after Petari (#included by game.c; update_banekiti): the spring bumper of
 * TeresaMario2DGalaxy (four placed, on their rails: MapPartsRailMover is the port's railer). Wait: its Wait clip,
 * SE_OJ_LV_BANEKITI_MOVE. Boo Mario touching one of its three sensors (body, right, left: 80, 100 apart along its
 * X) is reflected (MarioActor::attackOrPushSensor as Teresa: doTeresaReflection) and sends it ACTMES_TERESA_PLAYER_
 * TOUCH: Repel unless it is in it (a weak rumble and shake, its Repel clip, SE_OJ_BANEKITI_REPEL), Wait again at the
 * clip's end. Its nerve and step are its row's row_turn / row_step.
 * A thrown star piece on one of its sensors is taken (receiveMsgPlayerAttack: isMsgStarPieceAttack; bnk_shot) and starts
 * its mAnimScaleCtrl's hit reaction (the default param: asc_def; updateNerve in control, setBaseScale(_C x mScale) in
 * calcAndSetBaseMtx: bnk_mtx). The 2P pointer's A on it (120) out of DPDSwoon: DPDSwoon (row_turn 2; control:
 * b2p_core, its mAnimScaleCtrl's DpdVibration, its rail mover stopped), then Wait. ponytail: the rail mover held as a
 * stop at a point (row_rhold), its clip not stopped */
typedef struct { int row, n, t, b2pn; float y, v; u32 b2plv; } BnkAsc; /* a Banekiti's mAnimScaleCtrl: nerve, step, _C.y, _18 */
static BnkAsc *bnks; /* the scene's (row_table), nbnks taken by row */
static int nbnks, bnk_cap;
static void bnk_alloc(void) /* (game_init) */
{
    int n = count_type("Banekiti", 0);
    bnk_cap = n < 8 ? n : 8;
    bnks = row_table("Banekiti", 8, sizeof *bnks);
    nbnks = 0;
}
static BnkAsc *bnk_of(int row)
{
    for (int i = 0; i < nbnks; i++) if (bnks[i].row == row) return &bnks[i];
    if (!bnks || nbnks >= bnk_cap) return NULL;
    memset(&bnks[nbnks], 0, sizeof bnks[0]);
    bnks[nbnks].row = row;
    return &bnks[nbnks++];
}
static int bnk_mtx(const Inst *in, float m[16]) /* its base matrix scaled by _C while the controller runs: 1, else 0 */
{
    for (int i = 0; i < nbnks; i++) {
        const BnkAsc *a = &bnks[i];
        if (a->row != in->row || a->n == ASC_STOP || a->y <= 0.0f) continue;
        float sx = sqrtf(1.0f / a->y);
        memcpy(m, in->m, 64);
        for (int j = 0; j < 12; j++) m[j] *= j / 4 == 1 ? a->y : sx;
        return 1;
    }
    return 0;
}
static int bnk_shot(V3 p)
{
    int t = scene_type(sc, "Banekiti");
    for (int i = 0; t >= 0 && i < ninsts; i++) {
        const Inst *in = &insts[i];
        if (in->row < 0 || (int)sc->objs[in->row].type != t || !row_shown(in->row)) continue;
        for (int s = -1; s <= 1; s++) /* body, right, left: 80, 100 apart along its X */
            if (vlen(vsub(p, v3(in->m[12] + in->m[0] * 100.0f * s, in->m[13] + in->m[1] * 100.0f * s, in->m[14] + in->m[2] * 100.0f * s))) <= 80.0f + 30.0f) {
                BnkAsc *a = bnk_of(in->row);
                if (a) { a->n = ASC_HIT; a->t = -1; } /* mAnimScaleCtrl->startHitReaction */
                return 1;
            }
    }
    return 0;
}
static void update_banekiti(void)
{
    int t = scene_type(sc, "Banekiti");
    if (t < 0) return;
    for (int i = 0; i < ninsts; i++) {
        Inst *in = &insts[i];
        int row = in->row;
        if (row < 0 || (int)sc->objs[row].type != t || !row_shown(row)) continue;
        BnkAsc *a = bnk_of(row);
        if (a) asc_core(&a->n, &a->t, &a->y, &a->v, asc_def); /* control: mAnimScaleCtrl->updateNerve */
        V3 bp = v3(in->m[12], in->m[13], in->m[14]);
        if (a && row_turn[row] != 2 && p2_press(bp, 120.0f)) { row_turn[row] = 2; row_step[row] = 0; } /* control: tryStartPointBind */
        if (row_turn[row] == 2) { /* exeDPDSwoon */
            int first = row_step[row]++ == 0;
            if (first) { if (a->n == ASC_STOP) { a->y = 1.0f; a->v = 0.0f; } a->n = ASC_DPD; a->t = -1; } /* startDpdHitVibration */
            row_rhold[row] = 2; /* mRailMover->mIsActive false */
            if (b2p_core(first, &a->b2pn, bp, 120.0f, bp, "Banekiti", a, &a->b2plv)) { row_turn[row] = 0; row_step[row] = 0; a->n = ASC_ANIM; a->t = -1; }
        } else if (!row_turn[row]) { /* exeWait */
            if (in->anim && (in->anim->clip_id < 0 || row_step[row] == 0)) obj_play(in, "wait", 1, 0);
            row_step[row] = 1;
            in->lv[0] = se_level(SE_OJ_LV_BANEKITI_MOVE, &in->m[12], in->lv[0]);
        } else if (row_step[row]++ == 0) { /* exeRepel */
            pad_rumble(RUMBLE_WEAK); camera_shake(SHAKE_WEAK);
            obj_play(in, "repel", 0, 0);
            se_start(SE_OJ_BANEKITI_REPEL, &in->m[12]);
#ifdef BANEKITI_TEST
            printf("banekiti test f %u: row %d repels%c", game_frame, row, 10);
#endif
        } else if (!in->anim || in->anim->done) { row_turn[row] = 0; row_step[row] = 0; } /* isBckStopped */
        if (player_mode != PM_TERESA) continue;
        for (int s = -1; s <= 1; s++) { /* its sensors against Boo Mario's body */
            V3 c = v3(in->m[12] + in->m[0] * 100.0f * s, in->m[13] + in->m[1] * 100.0f * s, in->m[14] + in->m[2] * 100.0f * s);
            V3 off = vsub(mw.c, c);
            float sep = vlen(off), r = 80.0f + MC.mTeresaBodyRadius;
            if (sep >= r || sep < 1e-4f) continue;
            teresa_reflect(mario, vmul(vnorm(off), r - sep), 0);
            if (!row_turn[row]) { row_turn[row] = 1; row_step[row] = 0; } /* receiveOtherMsg */
            break;
        }
    }
#ifdef BANEKITI_TEST /* plain build XF=-DBANEKITI_TEST (TeresaMario2DGalaxy/1): Boo Mario from frame 1000, put by the first shown Banekiti at 1100 and every 400 frames after */
    for (int i = 0; game_frame == 1000 && i < ninsts; i++)
        if (insts[i].row >= 0 && (int)sc->objs[insts[i].row].type == t)
            printf("banekiti test: inst %d row %d at (%d %d %d) shown %d anim %d zone %d, row pos (%d %d %d)%c", i, insts[i].row, (int)insts[i].m[12], (int)insts[i].m[13], (int)insts[i].m[14],
                   row_shown(insts[i].row), insts[i].anim != NULL, sc->objs[insts[i].row].zone, (int)sc->objs[insts[i].row].pos[0], (int)sc->objs[insts[i].row].pos[1], (int)sc->objs[insts[i].row].pos[2], 10);
    if (game_frame >= 1000)
        for (int i = 0; i < ninsts; i++)
            if (insts[i].row >= 0 && (int)sc->objs[insts[i].row].type == t && row_shown(insts[i].row)) {
                V3 at = v3(insts[i].m[12], insts[i].m[13], insts[i].m[14]);
                test_nolost = 1;
                if (game_frame == 1000 && player_mode != PM_TERESA) set_player_mode(PM_TERESA, 1);
                pad_force = game_frame >= 1060 && game_frame < 1450 && game_frame % 60 < 3 ? PAD_CROSS : 0; /* A (every second until 1450) closes the first Boo Mario's InformationObserver window (it stops Mario: no centre, no touch) */
                if (game_frame % 400 >= 300 && game_frame % 400 < 303) { /* his centre 60 off its body sensor, held three frames */
                    mario->pos = vsub(vadd(at, v3(60.0f, 0.0f, 0.0f)), vmul(mario->up, HIT_BODY_H));
                    mario->hvel = v3(0, 0, 0); mario->vup = 0;
                }
                if (game_frame % 30 == 0 || (game_frame % 400 >= 299 && game_frame % 400 < 320))
                    printf("banekiti test f %u: mode %d Mario (%d %d %d) centre (%d %d %d) %.0f off row %d at (%d %d %d), nerve %d, hurt %d grounded %d zone wait %d%c", game_frame, player_mode,
                           (int)mario->pos.x, (int)mario->pos.y, (int)mario->pos.z, (int)mw.c.x, (int)mw.c.y, (int)mw.c.z, vlen(vsub(mw.c, at)), insts[i].row,
                           (int)at.x, (int)at.y, (int)at.z, row_turn[insts[i].row], mario->hurt_timer, mario->grounded, zone_wait, 10);
                break;
            }
#endif
}
