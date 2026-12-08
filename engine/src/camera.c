#include "camera.h"

#include <stdio.h>
#include <string.h>

/* Petari AreaForm.cpp: cube 45-54 + 104-125 (centre origin, 1000 x scale), cylinder 241-313 (base origin, radius
 * 500 x scale_x, height 500 x scale_y along R * Y), sphere 160-166 + 277-285 (radius 500 x scale_x). Rotation order
 * as every placement: R = Rz * Ry * Rx (degrees). */
int camera_big_bubble;
int (*camera_switch)(int zone, int id);
const float *(*camera_rail)(int zone, int id, int *n, int *closed);
int (*camera_gravity)(V3 p, V3 *g);
int (*camera_map_poly)(V3 a, V3 d, V3 *hp);
int (*camera_map_ball)(V3 c, float r, V3 *n, float *depth, int max);
int (*camera_map_bind)(V3 c, V3 move, float r, V3 *res);
int (*camera_repulsion)(V3 pos, V3 *rep);
int (*camera_tripod_joint)(int id, float *m);
int camera_reset_held;
int (*camera_vecreg)(unsigned reg, V3 *v);
int (*camera_mtxreg)(unsigned reg, float m[16]);
int (*camera_braking)(void);
V3 (*camera_ground)(void);
static int inside(const CamArea *a, V3 p)
{
    if (a->shape == 3 && !camera_big_bubble) return 0; /* BigBubbleCameraArea::isInVolume: a box while he is in a bubble */
    V3 d = v3(p.x - a->pos[0], p.y - a->pos[1], p.z - a->pos[2]);
    if (a->shape == 2)
        return vlen(d) < 500.0f * a->scale[0];
    /* its axes kept by the rotation (its bits): every area is asked every frame, six sines / cosines each */
    static struct { unsigned int k[3]; int ok; V3 x, y, z; } c[64];
    unsigned int key[3];
    memcpy(key, a->rot, 12);
    typeof(&c[0]) e = &c[(key[0] * 2654435761u ^ key[1] * 2246822519u ^ key[2] * 3266489917u) >> 26];
    if (!e->ok || e->k[0] != key[0] || e->k[1] != key[1] || e->k[2] != key[2]) {
        const float k = 3.14159265f / 180.0f;
        float cx = cosf(a->rot[0] * k), sx = sinf(a->rot[0] * k), cy = cosf(a->rot[1] * k), sy = sinf(a->rot[1] * k);
        float cz = cosf(a->rot[2] * k), sz = sinf(a->rot[2] * k);
        e->x = v3(cz * cy, sz * cy, -sy);                                    /* columns of Rz * Ry * Rx */
        e->y = v3(cz * sy * sx - sz * cx, sz * sy * sx + cz * cx, cy * sx);
        e->z = v3(cz * sy * cx + sz * sx, sz * sy * cx - cz * sx, cy * cx);
        memcpy(e->k, key, 12); e->ok = 1;
    }
    V3 x = e->x, y = e->y, z = e->z;
    if (a->shape == 1) {
        float h = vdot(d, y);
        return h >= 0.0f && h <= 500.0f * a->scale[1] && vlen(vtangent(d, y)) < 500.0f * a->scale[0];
    }
    float lx = vdot(d, x), ly = vdot(d, y), lz = vdot(d, z);
    float hx = 500.0f * a->scale[0], hy = 500.0f * a->scale[1], hz = 500.0f * a->scale[2];
    return lx >= -hx && lx < hx && ly >= -hy && ly < hy && lz >= -hz && lz < hz;
}

int camera_area_at(const CamArea *a, int n, V3 p)
{
    for (int i = n - 1; i >= 0; i--)
        if (inside(&a[i], p))
            return i;
    return -1;
}

/* --- runtime (Petari CameraManGame, Camera*, CameraLocalUtil, CameraHeightArrange, CameraViewInterpolator) --- */

static const CamParam *cams;
static const CamArea *areas;
static int ncams, nareas;
static const float (*zones)[16];
static int cur = -2;                  /* active CAMS index, -1 = default (null) camera, -2 = none yet */
static CamParam null_cam;             /* CameraHolder default: XZ_PARA with CameraParamChunk defaults */
static V3 look_off, last_target;      /* smoothed loffset / loffsetv (makeWatchPoint) */
static V3 type_eye, type_up;          /* the type camera's own previous output (Tower, WonderPlanet read it) */
static V3 type_watch;                 /* the camera man's watch point at a camera change (CameraFollow::reset) */
static const CamTarget *world_t;      /* the target in the world (map checks) */
static int fresh;                     /* first frame of a camera (its reset()) */
static V3 cube_up;                    /* CameraCubePlanet::mUp */
static V3 i_eye, i_watch, i_up;       /* interpolated towards the type camera over camint frames */
static int timer, camint;
static V3 f_eye, f_watch, f_up;       /* final, after the 0.3 per-frame smoothing */
static V3 pose_up;                    /* the camera man's up (CameraPoseParam::mUpVec: before the roll), what a reset reads */
static float f_fovy = 45.0f;
static const float *pose_m;           /* the zone frame type_pose runs in (zone_pose), NULL: the world */
#define AREA_MAX 1024
static unsigned char area_off[AREA_MAX]; /* CubeCameraArea::mIsValid, inverted (areas past AREA_MAX keep their start) */

#define PI 3.14159265f
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static float wrap_pi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
static V3 vec(const float *f) { return v3(f[0], f[1], f[2]); }
static V3 polar(float len, float pitch, float yaw) /* CameraCalc.cpp:25-29 */
{
    return v3(len * cosf(pitch) * sinf(yaw), len * sinf(pitch), len * cosf(pitch) * cosf(yaw));
}
static const CamParam *param(void) { return cur >= 0 ? &cams[cur] : &null_cam; }
static CamParam bh_cam; /* the black hole's event chunk (camera_event_black_hole); its roll moves (CameraBlackHole::calc) */

/* rotate v about unit axis k by angle a (TQuat4f::setRotate(axis, angle) + transform), Rodrigues */
static V3 rot_axis(V3 v, V3 k, float a)
{
    float c = cosf(a), s = sinf(a);
    return vadd(vadd(vmul(v, c), vmul(vcross(k, v), s)), vmul(k, vdot(k, v) * (1.0f - c)));
}

/* rotate v by `rate` of the shortest arc taking unit a to unit b (TQuat4f::setRotate(a, b, rate)) */
static V3 rotate_part(V3 a, V3 b, V3 v, float rate)
{
    V3 ax = vcross(a, b);
    float s = vlen(ax);
    if (s < 1e-6f) return v;
    return rot_axis(v, vmul(ax, 1.0f / s), atan2f(s, vdot(a, b)) * rate);
}

/* rotate v by the rotation that takes unit a to unit b (TQuat4f::setRotate + transform), Rodrigues */
static V3 rotate_between(V3 a, V3 b, V3 v)
{
    V3 ax = vcross(a, b);
    float s = vlen(ax), c = vdot(a, b);
    if (s < 1e-6f) return v;
    ax = vmul(ax, 1.0f / s);
    return vadd(vadd(vmul(v, c), vmul(vcross(ax, v), s)), vmul(ax, vdot(ax, v) * (1.0f - c)));
}

/* zone frame: rotation columns m[0..2], m[4..6], m[8..10] (orthonormal), translation m[12..14] */
static V3 to_local(const float *m, V3 v, int point)
{
    if (point) v = vsub(v, v3(m[12], m[13], m[14]));
    return v3(vdot(v, vec(m)), vdot(v, vec(m + 4)), vdot(v, vec(m + 8)));
}
static V3 to_world(const float *m, V3 v, int point)
{
    V3 w = vadd(vadd(vmul(vec(m), v.x), vmul(vec(m + 4), v.y)), vmul(vec(m + 8), v.z));
    return point ? vadd(w, v3(m[12], m[13], m[14])) : w;
}

static void type_pose(const CamParam *p, const CamTarget *t, V3 move, V3 *eye, V3 *watch, V3 *up);

/* type_pose in the camera's zone frame: target and the type's previous output in, the pose back out */
static void zone_pose(const CamParam *p, const CamTarget *t, V3 move, V3 *eye, V3 *watch, V3 *up)
{
    world_t = t;
    pose_m = NULL;
    if (!zones || p->zone == 0) {
        type_pose(p, t, move, eye, watch, up);
        return;
    }
    const float *m = pose_m = zones[p->zone];
    CamTarget l = *t;
    l.pos = to_local(m, t->pos, 1); l.front = to_local(m, t->front, 0); l.up = to_local(m, t->up, 0);
    l.fly_dir = to_local(m, t->fly_dir, 0); l.side = to_local(m, t->side, 0);
    V3 se = type_eye, su = type_up, sw = type_watch;
    type_eye = to_local(m, se, 1);
    type_up = to_local(m, su, 0);
    type_watch = to_local(m, sw, 1);
    type_pose(p, &l, to_local(m, move, 0), eye, watch, up);
    type_eye = se;
    type_up = su;
    type_watch = sw;
    *eye = to_world(m, *eye, 1);
    *watch = to_world(m, *watch, 1);
    *up = to_world(m, *up, 0);
}

void camera_init(const CamParam *c, int nc, const CamArea *a, int na, const float (*z)[16], const CamTarget *t)
{
    cams = c; ncams = nc; areas = a; nareas = na; zones = z;
    for (int i = 0; i < na && i < AREA_MAX; i++) area_off[i] = a[i].off;
    null_cam.type = CAM_XZ_PARA; null_cam.dist = 1200.0f; null_cam.angle_b = 0.3f; null_cam.fovy = 45.0f;
    null_cam.camint = 0; null_cam.vpanuse = 1; null_cam.vpanaxis[1] = 1.0f; /* setNullCamera: resetParameter */
    null_cam.upper = 0.3f; null_cam.lower = 0.1f; null_cam.uplay = 500.0f; null_cam.lplay = 800.0f;
    last_target = t->pos;
    camera_update(t);
}

/* CameraLocalUtil::makeWatchPoint (CameraLocalUtil.cpp:219-242): woffset in the zone frame, loffset / loffsetv in
 * the target frame, eased by how far the target moved. */
static V3 watch_point(const CamParam *p, const CamTarget *t, V3 move)
{
    float k = p->flags & 4 ? 1.0f : clampf(vlen(move) * (0.1f / 15.0f), 0.0f, 1.0f);
    V3 want = vadd(vmul(t->front, p->loffset), vmul(t->up, p->loffsetv));
    look_off = vadd(look_off, vmul(vsub(want, look_off), k));
    return vadd(vadd(t->pos, vec(p->woffset)), look_off);
}

/* CameraHeightArrange (CameraHeightArrange.cpp), the mVPan of the types that createVPanObj (Parallel, Tower, Follow).
 * Run in the zone frame, its global axis there vpanaxis (getGlobalAxis: the zone x vpanaxis in the world); the up
 * vectors pass through (arrangeHeight's blendRate 1). Params as CameraManGame::applyParameter (upper, lower, uplay,
 * lplay, vpanuse, vpanaxis). ponytail: gndint / pushdelay / pushdelaylow / udown are not in CAMS: their chunk defaults
 * (ExParam::init 160 / 120 / 120 / 120); isFastRise / isFastDrop (MarioActor) are not decompiled: false; one state for
 * every camera (each Petari camera keeps its own mRiseEaseTime over a reset) */
enum { JUMP_NOMOVE, JUMP_RISE, JUMP_FALL };
#define VP_GNDINT 160
#define VP_RISE_DELAY 120
#define VP_DROP_DELAY 120
#define VP_MAX_RISE_EASE 120
static struct {
    int jumping, start_jump, end_jump;
    V3 next_watch, next_pos, cur_watch, cur_pos; /* mNextParam, mCurrParam */
    float base_h, target_h, watch_h, pos_h, watch_off, pos_off;
    int state, state_time, catchup, chase_time, rise_time, drop_time, rise_ease_time;
} vp;

static int near_zero(V3 v) /* MR::isNearZero (0.001) */
{
    return fabsf(v.x) <= 0.001f && fabsf(v.y) <= 0.001f && fabsf(v.z) <= 0.001f;
}
static V3 at_height(V3 v, V3 g, float h) { return vadd(vsub(v, vmul(g, vdot(g, v))), vmul(g, h)); }

static void vp_reset_jump(void) { vp.jumping = vp.start_jump = vp.end_jump = 0; } /* resetJump */

static void vp_update_jump(const CamTarget *t) /* updateJump */
{
    vp.start_jump = !vp.jumping && t->jumping;
    vp.end_jump = vp.jumping && !t->jumping;
    vp.jumping = t->jumping;
}

static V3 vp_watch_pos(const CamParam *p, V3 w) /* calcWatchPos: the watch height along the axis kept while jumping */
{
    V3 g = vec(p->vpanaxis);
    if (!(p->vpanuse && vp.jumping)) vp.base_h = vdot(g, w);
    return at_height(w, g, vp.base_h);
}

static void vp_reset(const CamParam *p, const CamTarget *t, V3 move, V3 eye, V3 watch) /* reset */
{
    V3 g = vec(p->vpanaxis);
    vp.base_h = vdot(g, watch);
    vp.target_h = vdot(g, t->pos);
    vp.pos_h = vdot(g, eye);
    vp.watch_h = vp.base_h;
    vp.watch_off = vp.pos_off = 0.0f;
    vp.state = JUMP_NOMOVE;
    vp.state_time = vp.catchup = vp.chase_time = vp.rise_time = vp.drop_time = 0;
    vp.next_watch = vp.cur_watch = watch;
    vp.next_pos = vp.cur_pos = eye;
    if (t->jumping) vp.state = vdot(g, move) >= 0.0f ? JUMP_RISE : JUMP_FALL;
}

static void vp_calc_pose(V3 g) /* calcPose */
{
    vp.cur_watch = at_height(vp.next_watch, g, vp.watch_h + vp.watch_off);
    vp.cur_pos = at_height(vp.next_pos, g, vp.pos_h + vp.pos_off);
}

static void vp_height_and_offset(V3 g) /* updateHeightAndOffset: sLocalOffsetRateScale 0.05 (vpanuse) */
{
    vp.watch_off += -vp.watch_off * 0.05f;
    vp.pos_off += -vp.pos_off * 0.05f;
    vp.watch_h += 0.05f * (vdot(g, vp.next_watch) - vp.watch_h);
    vp.pos_h += 0.05f * (vdot(g, vp.next_pos) - vp.pos_h);
}

/* calcOffset: how far along the axis the target is past the screen line at focal scale s (+ above, - below) */
static float vp_offset(const CamParam *p, const CamTarget *t, V3 g, float s)
{
    float fovy = p->flags & 2 ? p->fovy : 45.0f;
    float ang = atan2f(tanf(fovy * PI * 0.5f / 180.0f) * s, 1.0f);
    V3 front = vsub(vp.cur_watch, vp.cur_pos);
    if (near_zero(front)) return 0.0f;
    front = vnorm(front);
    V3 up = vnorm(g), side = vcross(up, front);
    if (near_zero(side)) return 0.0f;
    side = vnorm(side);
    up = vcross(front, side);
    float c = vdot(up, g);
    if (fabsf(c) < 0.1f) return 0.0f;
    V3 to = vsub(t->pos, vp.cur_pos);
    return (vdot(up, to) - vdot(front, to) * tanf(ang)) / c;
}

static void vp_upper(const CamParam *p, const CamTarget *t, V3 g) /* updateUpper */
{
    float k = (float)vp.rise_ease_time / VP_MAX_RISE_EASE;
    if (k > 1.0f) k = 1.0f;
    k = clampf((sinf(k * PI + PI / 2) + 1.0f) * 0.5f, 0.0f, 1.0f);
    float off = vp_offset(p, t, g, p->upper * k);
    if (off > 0.0f) {
        float rate = VP_RISE_DELAY > 0 ? (float)vp.rise_time / VP_RISE_DELAY : 1.0f;
        float wo = vp.watch_off + off * rate, lag = wo - vp.pos_off;
        vp.watch_off = wo;
        if (lag > p->uplay) vp.pos_off += lag - p->uplay;
        vp_calc_pose(g);
        vp.catchup = 1;
        if (++vp.rise_time > VP_RISE_DELAY) vp.rise_time = VP_RISE_DELAY;
    } else if (--vp.rise_time < 0) {
        vp.rise_time = 0;
        vp.rise_ease_time = 0;
    }
    if (vp.rise_time > 0) vp.rise_ease_time++;
    if (vp.rise_ease_time > VP_MAX_RISE_EASE) vp.rise_ease_time = VP_MAX_RISE_EASE;
}

static void vp_lower(const CamParam *p, const CamTarget *t, V3 g) /* updateLower */
{
    float off = vp_offset(p, t, g, -p->lower);
    if (off < 0.0f) {
        if (vp.catchup || vp.target_h > vdot(g, t->pos)) {
            float rate = VP_DROP_DELAY > 0 ? (float)vp.drop_time / VP_DROP_DELAY : 1.0f;
            float wo = vp.watch_off + off * rate, lag = vp.pos_off - wo;
            vp.watch_off = wo;
            if (lag > p->lplay) vp.pos_off -= lag - p->lplay;
            vp_calc_pose(g);
            if (++vp.drop_time > VP_DROP_DELAY) vp.drop_time = VP_DROP_DELAY;
        }
    } else if (--vp.drop_time < 0) {
        vp.drop_time = 0;
    }
}

/* arrange: checkState, arrangeHeight (the type's pose in mNextParam), arrangeVPan; the pose out of mCurrParam */
static void vp_arrange(const CamParam *p, const CamTarget *t, V3 move, V3 *eye, V3 *watch)
{
    if (!p->vpanuse) return;
    V3 g = vec(p->vpanaxis);
    float lm = vdot(g, move); /* getLastMove */
    switch (vp.state) {
    case JUMP_NOMOVE:
        if (vp.start_jump) { vp.state = JUMP_RISE; vp.state_time = 0; }
        break;
    case JUMP_RISE:
        if (!vp.jumping) { vp.state = JUMP_NOMOVE; vp.state_time = 0; }
        else if (lm < 0.0f) { vp.state = JUMP_FALL; vp.state_time = 0; }
        break;
    case JUMP_FALL:
        if (!vp.jumping) { vp.state = JUMP_NOMOVE; vp.state_time = 0; }
        else if (lm > 0.0f) { vp.state = JUMP_RISE; vp.state_time = 0; }
        break;
    }
    vp.next_watch = *watch;
    vp.next_pos = *eye;
    if (vp.state == JUMP_NOMOVE) {
        if (vp.state_time == 0) vp.chase_time = 0;
        vp.catchup = 0;
        if ((float)vp.chase_time / VP_GNDINT > 0.5f) vp.rise_ease_time = 0; /* chase */
        vp_height_and_offset(g);
        vp.target_h = vdot(g, t->pos);
    } else {
        vp_height_and_offset(g);
    }
    vp_calc_pose(g);
    vp_upper(p, t, g);
    vp_lower(p, t, g);
    vp.state_time++;
    vp.chase_time++;
    *watch = vp.cur_watch;
    *eye = vp.cur_pos;
}

/* CameraFollow's own state: mPos / mWatchPos (zone frame, before the arrange), mAngleXSpeed */
static V3 fl_pos, fl_watch;
static float fl_pitch_speed;
/* The pad's rounds and reset (CameraLocalUtil testCameraPadTriggerRoundLeft / Right / Reset: the Wii D-pad and C;
 * camera_input sets them for the next camera_update). CameraFollow: startRound towards a yaw at sRoundAddition 0.08
 * (0.2 for a reset, behind Mario), sRoundInterval pi / 4, each side valid while the line to its eye is clear
 * (checkValidityOfRound). CameraTower: whole intervals off its ideal yaw, as many as its yaw speed allows.
 * CameraParallel (num1 1): 8 intervals round, 0.08 a frame (twice that back to 0 on a reset). */
#define ROUND_INTERVAL (PI / 4.0f)
static int in_left, in_right, in_reset;
static int sj_on, sj_frame; /* the subjective camera (camera_fp) */
static int fl_rounding, fl_valid_l, fl_valid_r;
static float fl_yaw_target, fl_yaw_speed;
static int tw_n, tw_rounding, tw_max;
static int pa_rounding;
static float pa_angle, pa_target, pa_add = 0.08f;
#define LOOK_DOWN (75.0f * PI / 180.0f) /* sLookDownAngle */

static int map_line(V3 from, V3 dir) /* Collision::checkStrikeLineToMap (world); none given: a hit */
{
    return !world_t->map_line || world_t->map_line(from, vadd(from, dir));
}

/* CameraFollow::arrangeHeight (CameraFollow.cpp:248-325): reflectRotOffset, then mAngleXSpeed eased towards looking
 * down 75 degrees while no wall is ahead (isWallForward) and no ground 500 ahead (checkDescent); else it fades 0.99.
 * ponytail: polar angles in the zone frame (Petari: the world's; the same in zone 0) */
static void follow_height(const CamParam *p, const CamTarget *t, V3 w, V3 *eye)
{
    V3 d = vsub(*eye, w);
    float len = vlen(d), ax = atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)) + fl_pitch_speed, ay = atan2f(d.x, d.z);
    if (ax > LOOK_DOWN) ax = LOOK_DOWN;
    *eye = vadd(w, polar(len, ax, ay));
    const CamTarget *wt = world_t;
    if (p->num1 <= 0 || vdot(vsub(w, *eye), t->front) < 0.0f ||
        map_line(vadd(wt->pos, vmul(wt->up, 100.0f)), vmul(wt->front, 500.0f)) || /* sColCheckHeight, sSlopeFrontDist */
        map_line(vadd(wt->pos, vadd(vmul(wt->front, 500.0f), vmul(wt->up, 100.0f))), vmul(wt->up, -500.0f)) ||
        ax > LOOK_DOWN)
        fl_pitch_speed *= 0.99f;
    else
        fl_pitch_speed += (LOOK_DOWN - ax - fl_pitch_speed) * 0.02f;
}

/* a rail's polyline (closed: back to its first point) by length (RailRider over its BezierRail) */
static float rl_len(const float *r, int n, int cl)
{
    float l = 0;
    for (int i = 0; i < (cl ? n : n - 1); i++) l += vlen(vsub(vec(r + 3 * ((i + 1) % n)), vec(r + 3 * i)));
    return l;
}
static V3 rl_at(const float *r, int n, int cl, float d)
{
    for (int i = 0; i < (cl ? n : n - 1); i++) {
        V3 a = vec(r + 3 * i), b = vec(r + 3 * ((i + 1) % n));
        float l = vlen(vsub(b, a));
        if (d <= l || i == (cl ? n : n - 1) - 1) return vadd(a, vmul(vsub(b, a), l > 0 ? clampf(d, 0, l) / l : 0));
        d -= l;
    }
    return vec(r);
}
static float rl_nearest(const float *r, int n, int cl, V3 q) /* calcNearestPos */
{
    float best = 1e30f, at = 0, run = 0;
    for (int i = 0; i < (cl ? n : n - 1); i++) {
        V3 a = vec(r + 3 * i), ab = vsub(vec(r + 3 * ((i + 1) % n)), a);
        float l = vlen(ab), s = l > 0 ? clampf(vdot(vsub(q, a), ab) / (l * l), 0, 1) : 0;
        float d = vlen(vsub(q, vadd(a, vmul(ab, s))));
        if (d < best) { best = d; at = run + s * l; }
        run += l;
    }
    return at;
}
static float rf_coord, rf_speed; /* CameraRailFollow::mRailCoord, mRailSpeed */
static V3 is_pos, is_vel;        /* CameraInwardSphere::mPos, mVelocity (world) */
static int bj_rounding;          /* CameraTripodBossJoint::mIsRounding, mRoundTarget, mRoundAngle */
static float bj_target, bj_angle;

/* the water types' own watch point (CameraLocalUtil::getWatchPos(this)); CameraWaterFollow's mSideBlendRate,
 * mCollideCount, mLastMoveDir, mIsRounding, mRoundingFrame, mSide (reset() sets all but the last two, which a round
 * sets before it reads them) */
static V3 wa_watch, wf_last_dir, wf_side;
static float wf_blend;
static int wf_collide, wf_rounding, wf_round_t;
static V3 t_side(const CamTarget *t) { return near_zero(t->side) ? vcross(t->up, t->front) : t->side; } /* getSideVec */
static float vangle(V3 a, V3 b) { return fabsf(atan2f(vlen(vcross(a, b)), vdot(a, b))); } /* TVec3f::angle */

/* CameraWaterFollow.cpp (CamTranslatorWaterFollow: axis.y the least distance, axis.x the most, dist mSideBlendRateMin):
 * the eye kept at its distance behind the watch point, the view turned from the last one's, its side pulled level
 * with the gravity and towards Mario's side by mSideBlendRate (decaying x 0.005 to at least mSideBlendRateMin x how
 * much the view looks along the gravity); the reset (C) turns it to his side over sRoundingFrame 60 ((frame / 60)^2);
 * while he moves (getLastMove over sLastMoveLen 5) and the line eye-watch strikes the map, mCollideCount (to
 * sCollideCountMax 60) turns the view towards his move by count x sCollideRate 0.03 / 60.
 * boss: CameraWaterPlanetBoss.cpp, the same with the side turned along (no side = up x front after the up), the
 * round's angle in degrees, and (CamTranslatorWaterPlanetBoss: num1 mIsBlendUpEnabled, wpoint mWPoint, axis.z / up.x
 * mDotFrontMin / Max, up.y / up.z mAngleXMin / Max) while nothing collides, the front turned sAngleRate 0.02 a frame
 * towards the gravity's up pitched about the side by angleXMin + pi / 2 .. angleXMax + pi / 2, by how far Mario is
 * along the gravity's up from mWPoint (zone frame) between dotFrontMin and dotFrontMax */
static void water_follow(const CamParam *p, const CamTarget *t, V3 w, V3 move, int boss, V3 *eye, V3 *watch, V3 *up)
{
    float dmin = p->axis[1], dmax = p->axis[0], bmin = p->dist;
    if (fresh) { wf_rounding = 0; wf_blend = bmin; wf_collide = 0; wf_last_dir = v3(0, 0, 0); wa_watch = type_watch; }
    V3 g = t->up, ts = t_side(t); /* -getGravityVector */
    V3 wf = vsub(w, type_eye);
    float dist = vlen(wf);
    if (near_zero(wf)) wf = vcross(ts, g);
    else dist = clampf(dist, dmin, dmax);
    wf = vnorm(wf);
    V3 f = wf, u = rotate_part(vnorm(vsub(wa_watch, type_eye)), wf, type_up, 1.0f), s = vcross(u, f);
    s = vnorm(vsub(s, vmul(g, vdot(g, s))));
    u = vcross(f, s);
    if (!boss) s = vcross(u, f);
    if (vdot(g, u) < 0.0f) { /* upside down: the front turned onto the gravity's axis */
        V3 to = vdot(f, g) < 0.0f ? vmul(g, -1.0f) : g;
        s = rotate_part(f, to, s, 1.0f); u = rotate_part(f, to, u, 1.0f); f = rotate_part(f, to, f, 1.0f);
    }
    V3 gs = vnorm(vsub(ts, vmul(g, vdot(g, ts))));
    if (wf_rounding) {
        gs = wf_side;
        wf_round_t++;
        float r = (float)wf_round_t / 60.0f;
        if (r > 1.0f) r = 1.0f;
        r *= r;
        float a = vangle(gs, s) * (boss ? 180.0f / PI : 10000.0f), a2 = a - a * r; /* (as decompiled; a ratio either way) */
        wf_blend = fabsf(a) <= 0.001f ? 1.0f : 1.0f - a2 / a;
        if (wf_round_t >= 60) wf_rounding = 0;
    } else {
        if (in_reset) { wf_rounding = 1; wf_round_t = 0; wf_side = gs; } /* tryCameraResetTrigger */
        float r = bmin * fabsf(vdot(g, f));
        wf_blend *= 0.005f;
        if (wf_blend < r) wf_blend = r;
    }
    V3 a = s;
    f = rotate_part(a, gs, f, wf_blend); u = rotate_part(a, gs, u, wf_blend);
    if (boss) s = rotate_part(a, gs, s, wf_blend);
    V3 pos = vsub(w, vmul(f, dist)), d = vmul(f, dist);
    float lm = vlen(move);
    if (lm > 5.0f) wf_last_dir = vnorm(move);
    if (lm > 5.0f && map_line(pose_m ? to_world(pose_m, pos, 1) : pos, pose_m ? to_world(pose_m, d, 0) : d)) {
        if (++wf_collide > 60) wf_collide = 60;
    } else if (--wf_collide < 0) wf_collide = 0;
    if (wf_collide > 0) {
        float k = wf_collide * 0.03f / 60.0f;
        a = f;
        f = rotate_part(a, wf_last_dir, f, k); u = rotate_part(a, wf_last_dir, u, k);
        if (boss) s = rotate_part(a, wf_last_dir, s, k);
    }
    if (boss && p->num1 != 0 && wf_collide == 0) {
        float r = (vdot(g, vsub(t->pos, vec(p->wpoint))) - p->axis[2]) / (p->up[0] - p->axis[2]);
        if (r > 1.0f) r = 1.0f;
        else if (r < 0.0f) r = 0.0f;
        V3 rmin = rot_axis(g, s, p->up[1] + PI / 2), rmax = rot_axis(g, s, p->up[2] + PI / 2);
        V3 ub = rotate_part(rmin, rmax, rmin, r);
        a = f;
        f = rotate_part(a, ub, f, 0.02f); s = rotate_part(a, ub, s, 0.02f); u = rotate_part(a, ub, u, 0.02f);
    }
    wa_watch = *watch = w;
    *eye = vsub(w, vmul(f, dist));
    *up = u;
}

/* CameraWaterPlanet.cpp (CamTranslatorWaterPlanet: axis.x the least distance, axis.y the most, angleA the least
 * pitch): reset: the camera man's eye, looking at the watch point, its up rolled by the man's roll and turned with the
 * view. calc: the eye in the frame of Mario's side, the gravity's up and side x up (at the watch point) lifted 0.05 a
 * frame towards angleA when under it, the up turned with the view, the distance clamped; any zero direction: the
 * camera keeps its pose */
static float man_roll; /* CameraLocalUtil::getRoll(mCameraMan): the last game camera's roll */
static void water_planet(const CamParam *p, const CamTarget *t, V3 w, V3 *eye, V3 *watch, V3 *up)
{
    V3 pos = type_eye, u = type_up;
    if (fresh) {
        wa_watch = type_watch;
        V3 f = vsub(type_watch, pos), wf = vsub(w, pos);
        if (!near_zero(f) && !near_zero(wf)) {
            f = vnorm(f);
            u = rotate_part(f, vnorm(wf), rot_axis(u, f, man_roll), 1.0f);
            wa_watch = w;
        }
    }
    *eye = pos; *watch = wa_watch; *up = u;
    V3 f = vsub(wa_watch, pos), a = t_side(t), b = t->up, c = vcross(a, b);
    if (near_zero(f) || near_zero(c)) return;
    f = vnorm(f); c = vnorm(c);
    /* the inverse of the matrix (a, b, c) at w by its cofactors (a need not be square to b) */
    V3 bc = vcross(b, c), ca = vcross(c, a), ab = vcross(a, b), d = vsub(pos, w);
    float det = vdot(a, bc);
    V3 l = v3(vdot(bc, d) / det, vdot(ca, d) / det, vdot(ab, d) / det);
    float len = vlen(l), ax = atan2f(l.y, sqrtf(l.x * l.x + l.z * l.z)), ay = atan2f(l.x, l.z); /* crossToPolar */
    if (ax < p->angle_a) {
        ax += (p->angle_a - ax) * 0.05f;
        l = polar(len, ax, ay);
    }
    pos = vadd(w, vadd(vadd(vmul(a, l.x), vmul(b, l.y)), vmul(c, l.z)));
    V3 wf = vsub(w, pos);
    if (near_zero(wf)) return;
    u = rotate_part(f, vnorm(wf), u, 1.0f);
    V3 off = vsub(pos, w);
    float dd = vlen(off);
    if (dd < p->axis[0]) off = vmul(vnorm(off), p->axis[0]);
    else if (dd > p->axis[1]) off = vmul(vnorm(off), p->axis[1]);
    wa_watch = *watch = w;
    *eye = vadd(w, off);
    *up = u;
}
static float rl_norm(const float *r, int n, int cl, float d) /* BezierRail::normalizePos */
{
    float len = rl_len(r, n, cl);
    if (!cl) return clampf(d, 0, len);
    d = fmodf(d, len);
    return d < 0 ? d + len : d;
}
static V3 rl_dir(const float *r, int n, int cl, float d) /* RailRider::mCurDirection at d: its segment's */
{
    int segs = cl ? n : n - 1;
    for (int i = 0; i < segs; i++) {
        V3 ab = vsub(vec(r + 3 * ((i + 1) % n)), vec(r + 3 * i));
        if (d <= vlen(ab) || i == segs - 1) return vnorm(ab);
        d -= vlen(ab);
    }
    return v3(0, 0, 1);
}
static V3 w2l(V3 v, int point) { return pose_m ? to_local(pose_m, v, point) : v; } /* the world into the zone frame */
static V3 l2w(V3 v, int point) { return pose_m ? to_world(pose_m, v, point) : v; }
static V3 set_len(V3 v, float l) { float s = vdot(v, v); return s <= 1e-7f ? v : vmul(v, l / sqrtf(s)); } /* setLength */
static V3 basis(V3 x, V3 y, V3 z, V3 l) { return vadd(vadd(vmul(x, l.x), vmul(y, l.y)), vmul(z, l.z)); }
static V3 reg_vec(const CamParam *p) /* CameraLocalUtil::getVecReg(mString) */
{
    V3 v = v3(0, 0, 0);
    if (camera_vecreg) camera_vecreg(p->reg, &v);
    return w2l(v, 1);
}
static void arrange_fovy(V3 *eye, V3 watch, V3 pos, float off) /* CameraLocalUtil::arrangeDistanceByFovy */
{
    V3 vd = vsub(*eye, watch);
    if (near_zero(vd)) return;
    float vl = vlen(vd);
    vd = vnorm(vd);
    V3 pd = vsub(pos, watch);
    float pj = vdot(pd, vd), d = pj + (off + vlen(vsub(pd, vmul(vd, pj)))) / tanf(f_fovy * 0.5f * PI / 180.0f);
    if (d > vl) *eye = vadd(vmul(vd, d), watch);
}
static void frame_slerp(V3 *x, V3 *y, V3 *z, V3 tx, V3 ty, V3 tz, float rate);
static int rw_dir = 1;        /* CameraRailWatch::mDirection */
static V3 ow_watch;           /* the own watch point of CameraRaceFollow / CameraFooFighter(Planet) (zone frame) */
static int ff_count;          /* CameraFooFighter::mCollideCount, mTargetLastMoveDir (mAngleXRate is never read) */
static V3 ff_dir;
static int sd_timer;           /* CameraSpiral::mTimer */
static V3 it_pos;                /* CameraInwardTower::mPos (the last watch point; the eye at a reset) */
static float it_angle_y;         /* CameraInwardTower::mAngleY */
static int it_resetting;         /* CameraInwardTower::mIsResetting */
static V3 gr_last;               /* CameraGround::mLastWatchPoint (zone frame) */
static V3 ic_last;               /* CameraInnerCylinder::mLastWatchPoint (world) */
static float tp_coord;           /* CameraTwistedPassage: its RailRider's mCoord */
static int tp_rev;               /* CameraTwistedPassage::mIsReversed */
static V3 mt_front = {0, 0, 1};  /* CameraMedianTower::mBaseFront (zone frame) */
static int mt_resetting = 1, mt_interp = 120; /* mIsResetting, mInterpolateTime (sInterpolate) */

/* RailRider::calcPosAtCoord on a rail's polyline: a loop's coord wrapped, else clamped */
static V3 rl_at_coord(const float *r, int n, int cl, float len, float c)
{
    if (cl) c = fmodf(c, len) + (c < 0.0f ? len : 0.0f);
    return rl_at(r, n, cl, c);
}
/* CameraTwistedPassage::calcNearestCoordBetweenTwoRailCoord: the coord of q's foot on the chord a-b. 0: a zero chord
 * (0 / 0 in the original: a NaN, failing both of calcNearestCoord's tests) */
static int tp_between(const float *r, int n, int cl, float len, float a, float b, V3 q, float *out)
{
    V3 pa = rl_at_coord(r, n, cl, len, a), d = vsub(rl_at_coord(r, n, cl, len, b), pa);
    float l = vlen(d);
    if (l <= 0.0f) return 0;
    *out = a + (b - a) * (vdot(vmul(d, 1.0f / l), vsub(q, pa)) / l);
    return 1;
}

/* CameraLocalUtil::makeWatchPoint moved onto the target's ground pos (CameraGround, CameraInnerCylinder), in the zone
 * frame */
static V3 ground_watch(const CamTarget *t, V3 w)
{
    V3 g = camera_ground ? camera_ground() : world_t->pos;
    return vadd(vsub(w, t->pos), pose_m ? to_local(pose_m, g, 1) : g);
}

static void type_pose(const CamParam *p, const CamTarget *t, V3 move, V3 *eye, V3 *watch, V3 *up)
{
    V3 Y = v3(0, 1, 0);
    V3 w = watch_point(p, t, move);
    int type = p->type == 255 ? CAM_XZ_PARA : p->type;
    int vpan = type == CAM_XZ_PARA || type == CAM_TOWER || type == CAM_FOLLOW || type == CAM_INWARD_TOWER; /* the types with createVPanObj */
    if (fresh) { fl_rounding = fl_valid_l = fl_valid_r = 0; tw_n = tw_rounding = 0; pa_rounding = 0; pa_angle = pa_target = 0.0f; }
    if (vpan && fresh) { /* reset (CameraParallel / CameraTower: resetJump, calcWatchPos; CameraFollow.cpp:45-64) */
        vp_reset_jump();
        if (type == CAM_FOLLOW) {
            fl_pitch_speed = 0.0f;
            fl_pos = type_eye;
            fl_watch = type_watch;
            vp_reset(p, t, move, type_eye, type_watch);
        } else if (type == CAM_INWARD_TOWER) { /* CameraInwardTower::reset: calcWatchPos, the camera man's eye */
            vp_reset(p, t, move, type_eye, vp_watch_pos(p, w));
            it_pos = type_eye;
            it_resetting = 0;
            it_angle_y = 0.0f;
        } else {
            vp_watch_pos(p, w);
        }
    }
    if (vpan) { /* calc: updateJump, calcWatchPos */
        vp_update_jump(t);
        w = vp_watch_pos(p, w);
    }
    *watch = w;
    *up = Y;
    switch (type) {
    case CAM_TOWER: { /* CameraTower.cpp:63-237 (no C-stick rounding) */
        V3 axis = vnorm(vec(p->axis));
        if (vlen(axis) < 0.5f) axis = Y;
        V3 f = vtangent(vsub(w, vec(p->wpoint)), axis);
        if (vlen(f) < 1e-3f) { *eye = type_eye; break; }
        f = vnorm(f);
        f = vadd(vmul(f, cosf(p->angle_b)), vmul(Y, sinf(p->angle_b)));
        V3 ideal = vadd(w, vmul(f, p->dist));
        V3 ri = vsub(ideal, w), rp = vsub(type_eye, w);
        ri.y = rp.y = 0.0f;
        float lag = PI * (1.0f - p->angle_a) * 0.5f;     /* the camera keeps its yaw until it lags more than this */
        tw_max = (int)((lag + ROUND_INTERVAL / 2) / ROUND_INTERVAL); /* arrangeHorizontalPose's maxDivNum */
        if (in_reset) { tw_n = 0; tw_rounding = 1; }
        else if (in_left && tw_n > -tw_max) { tw_n--; tw_rounding = 1; }
        else if (in_right && tw_n < tw_max) { tw_n++; tw_rounding = 1; }
        float yi = atan2f(ri.x, ri.z) + tw_n * ROUND_INTERVAL, yp = atan2f(rp.x, rp.z);
        float yaw;
        if (tw_rounding) { /* arrangeRoundingPose: towards the interval at sRoundAddition a frame */
            float dy = wrap_pi(yi - yp);
            yaw = yp + clampf(dy, -0.08f, 0.08f);
            if (fabsf(dy) <= 0.08f) tw_rounding = 0;
        } else {
            yaw = yi + clampf(wrap_pi(yp - yi), -lag, lag);
        }
        float hl = 0.95f * vlen(rp) + 0.05f * vlen(ri);  /* sAttenuation 0.05 */
        *eye = v3(w.x + sinf(yaw) * hl, ideal.y, w.z + cosf(yaw) * hl);
        break;
    }
    case CAM_FOLLOW: { /* CameraFollow.cpp:66-130, 179-227 from mPos (no C-stick rounding: calcRotPos), arrangeHeight */
        float dmax = p->axis[0], dmin = p->axis[1];
        V3 r = vsub(fl_pos, w); /* constrainDistance */
        float d = vlen(r);
        if (fl_rounding) { /* calcRotPos: the yaw converges on the round's target, the rest kept */
            float rpitch = atan2f(r.y, sqrtf(r.x * r.x + r.z * r.z)), ryaw = atan2f(r.x, r.z);
            float dy = wrap_pi(fl_yaw_target - ryaw);
            ryaw += clampf(dy, -fl_yaw_speed, fl_yaw_speed);
            if (fabsf(dy) <= fl_yaw_speed) fl_rounding = 0;
            fl_pos = *eye = vadd(w, polar(d, rpitch, ryaw));
            fl_watch = w;
            follow_height(p, t, w, eye);
            goto follow_valid;
        }
        if (d < dmin) r = vmul(vnorm(near_zero(r) ? vsub(fl_pos, fl_watch) : r), dmin);
        else if (d >= dmax) r = vmul(vnorm(r), dmax + (d - dmax) * 0.5f);
        d = vlen(r);
        float pitch = atan2f(r.y, sqrtf(r.x * r.x + r.z * r.z)), yaw = atan2f(r.x, r.z);
        float top = p->angle_a + p->angle_b;
        if (pitch > top) pitch += (top - pitch) * 0.5f;
        if (pitch < p->angle_a) pitch += (p->angle_a - pitch) * 0.5f;
        V3 back = vmul(t->front, -1.0f);
        float behind = atan2f(back.x, back.z);
        V3 hm = vsub(move, vmul(t->up, vdot(move, t->up))); /* CameraFollow.cpp:221: the move off the target's up */
        float speed = t->jumping ? 0.0f : p->dist * (PI / 180.0f) * clampf(vlen(hm) / 15.0f, 0.0f, 1.0f);
        if (in_reset) { fl_yaw_target = behind; fl_yaw_speed = 0.2f; fl_rounding = 1; } /* constrainAngleY: startRound */
        else yaw += clampf(wrap_pi(behind - yaw), -speed, speed);
        fl_pos = *eye = vadd(w, polar(d, pitch, yaw));
        if ((in_left && fl_valid_l) || (in_right && fl_valid_r)) { /* checkShiftStateToRound */
            fl_yaw_target = yaw + (in_left ? -ROUND_INTERVAL : ROUND_INTERVAL);
            fl_yaw_speed = 0.08f;
            fl_rounding = 1;
        }
        fl_watch = w;
        follow_height(p, t, w, eye);
    follow_valid: { /* checkValidityOfRound: the eye an interval round either way, its line clear of the map */
            V3 rr = vsub(*eye, w);
            float rd = vlen(rr), rpt = atan2f(rr.y, sqrtf(rr.x * rr.x + rr.z * rr.z)), ry = atan2f(rr.x, rr.z);
            fl_valid_l = !map_line(*eye, vsub(vadd(w, polar(rd, rpt, ry - ROUND_INTERVAL)), *eye));
            fl_valid_r = !map_line(*eye, vsub(vadd(w, polar(rd, rpt, ry + ROUND_INTERVAL)), *eye));
        }
        break;
    }
    case CAM_WONDER_PLANET: { /* CameraWonderPlanet.cpp:52-109: dragged along in the target frame */
        float dmin = p->axis[0], dmax = p->axis[1];
        V3 z = vnorm(vtangent(t->front, t->up)), x = vcross(t->up, z);
        V3 r = vsub(type_eye, w);
        V3 l = v3(vdot(r, x), vdot(r, t->up), vdot(r, z));
        float len = vlen(l), pitch = atan2f(l.y, sqrtf(l.x * l.x + l.z * l.z)), yaw = atan2f(l.x, l.z);
        if (pitch < p->angle_a) pitch += (p->angle_a - pitch) * 0.05f;
        len = clampf(len, dmin, dmax);
        l = polar(len, pitch, yaw);
        *eye = vadd(w, vadd(vadd(vmul(x, l.x), vmul(t->up, l.y)), vmul(z, l.z)));
        V3 pf = vnorm(vsub(w, type_eye)), nf = vnorm(vsub(w, *eye));
        *up = vnorm(rotate_between(pf, nf, type_up));
        if (vlen(*up) < 0.5f) *up = t->up;
        break;
    }
    case CAM_RAIL_FOLLOW: { /* CameraRailFollow.cpp (CamTranslatorRailFollow: num1 the rail (its l_id: camera.py),
                             * dist the stop margin, wpoint.x the top speed, wpoint.y the acceleration, num2 the
                             * margin scale); the rail is in the world, the pose in the zone frame */
        int n = 0, cl = 0;
        const float *r = camera_rail && p->num1 >= 0 ? camera_rail(p->zone, p->num1, &n, &cl) : NULL;
        if (!r || n < 2) { *eye = type_eye; break; } /* no rider: calc does nothing */
        float len = rl_len(r, n, cl), acc = p->wpoint[1], top = p->wpoint[0];
        if (fresh) { /* reset: the nearest point to the camera's eye */
            rf_coord = rl_nearest(r, n, cl, pose_m ? to_world(pose_m, type_eye, 1) : type_eye);
            rf_speed = 0.0f;
        }
        float tc = rl_nearest(r, n, cl, world_t->pos);
        if (cl) {
            if (rf_coord - tc > len / 2) tc += len;
            else if (tc - rf_coord > len / 2) tc -= len;
        }
        if (p->num2 == 0) tc += rf_coord < tc ? -p->dist : p->dist;
        else tc += p->dist * p->num2;
        if (fabsf(tc - rf_coord) > rf_speed * rf_speed / (acc * 2.0f)) { /* getStopLength */
            if (rf_coord < tc) { rf_speed += acc; if (rf_speed > top) rf_speed = top; }
            else { rf_speed -= acc; if (rf_speed < -top) rf_speed = -top; }
        } else if (rf_coord < tc) { rf_speed -= acc; if (rf_speed < 0.0f) rf_speed = 0.0f; }
        else { rf_speed += acc; if (rf_speed > 0.0f) rf_speed = 0.0f; }
        rf_coord += rf_speed;
        if (cl) {
            if (rf_coord < 0.0f) rf_coord += len;
            else if (rf_coord > len) rf_coord -= len;
        } else if (rf_coord < 0.0f) { rf_coord = 0.0f; rf_speed = 0.0f; }
        else if (rf_coord > len) { rf_coord = len; rf_speed = 0.0f; }
        V3 e = rl_at(r, n, cl, rf_coord);
        *eye = pose_m ? to_local(pose_m, e, 1) : e;
        break;
    }
    case CAM_WATER_FOLLOW:
    case CAM_WATER_PLANET_BOSS:
        water_follow(p, t, w, move, type == CAM_WATER_PLANET_BOSS, eye, watch, up);
        break;
    case CAM_WATER_PLANET:
        water_planet(p, t, w, eye, watch, up);
        break;
    case CAM_EYEPOS_FIX: /* CameraFixedPoint.cpp:20-60 */
        *eye = vec(p->wpoint);
        if (p->num1 == 2) *up = t->up;
        break;
    case CAM_POINT_FIX: { /* CameraFix.cpp + CamTranslatorFix: all fixed; eye = wpoint + polar(dist, axis.x, axis.y) */
        *watch = vadd(vec(p->wpoint), vec(p->woffset));
        *eye = vadd(vec(p->wpoint), polar(p->dist, p->axis[0], p->axis[1]));
        V3 u = vnorm(vec(p->up)), f = vnorm(vsub(*watch, *eye));
        if (vlen(u) < 0.5f) u = Y;
        if (fabsf(vdot(f, u)) > 0.98f) u = v3(u.y, u.z, u.x);
        *up = u;
        break;
    }
    case CAM_OBJ_PARALLEL: { /* CameraObjParallel.cpp: mtx = target (side, up, front) x RotY(angleB) x RotX(angleA);
                              * the eye dist along its Z from the watch point, its Y the up (dist, angleA, angleB) */
        V3 y = t->up, z = t->front, x = vcross(y, z);
        float sa = sinf(p->angle_a), ca = cosf(p->angle_a), sb = sinf(p->angle_b), cb = cosf(p->angle_b);
        V3 zc = vadd(vadd(vmul(x, ca * sb), vmul(y, -sa)), vmul(z, ca * cb));
        *eye = vadd(w, vmul(zc, p->dist));
        *up = vnorm(vadd(vadd(vmul(x, sa * sb), vmul(y, ca)), vmul(z, sa * cb)));
        break;
    }
    case CAM_DEAD: { /* CameraDead.cpp: the eye stays; for num1 frames the watch point goes to the target's (the offsets
                      * at once: makeWatchPointImm) by (frame / num1)^4 of what is left each frame (num2 0: at once)
                      * and the fovy to atan2(the target's radius 150 / dist, its distance) (not over the fovy: the
                      * radians against the degrees, as decompiled), in degrees, the same way.
                      * ponytail: the camera man's roll is not taken off its up */
        static int frame;
        static float fov;
        static V3 dw, du;
        if (fresh) { frame = 0; fov = f_fovy; dw = type_watch; du = type_up; }
        if (frame <= p->num1) {
            float k = p->num1 ? (float)frame / p->num1 : 1.0f;
            k *= k; k *= k;
            V3 wi = vadd(vadd(t->pos, vec(p->woffset)), vadd(vmul(t->front, p->loffset), vmul(t->up, p->loffsetv)));
            dw = p->num2 ? vadd(dw, vmul(vsub(wi, dw), k)) : wi;
            float ang = atan2f(150.0f / p->dist, vlen(vsub(type_eye, t->pos)));
            if (ang > fov) ang = fov;
            ang *= 180.0f / PI;
            fov = p->num1 ? fov + k * (ang - fov) : ang;
        }
        f_fovy = fov; /* setFovy */
        frame++;
        *eye = type_eye; *watch = dw; *up = du;
        break;
    }
    case CAM_BLACK_HOLE: { /* CameraBlackHole.cpp: reset: the watch point the hole (WPoint); the eye on the line from
                           * it through Mario (BasePos), at his distance + 0.7 of what the last eye's is past it, the
                           * up turned as the view turns there (setRotate(watchDir, camWatchDir)); either way zero:
                           * the eye and up kept. calc: the fovy and roll kept, the roll + 0.002 a frame */
        static V3 be, bw, bu;
        if (fresh) {
            V3 wp = vec(p->wpoint), d = vsub(vec(p->axis), wp), wd = vsub(type_eye, type_watch);
            bw = wp; be = type_eye; bu = type_up;
            if (vlen(d) > 1e-6f && vlen(wd) > 1e-6f) {
                float cd = vlen(d), td = vlen(vsub(type_eye, wp));
                bu = rotate_between(vnorm(wd), vnorm(d), type_up);
                be = vadd(wp, vmul(vnorm(d), cd + (td - cd) * 0.7f));
            }
        }
        if (p == &bh_cam) bh_cam.roll += 0.002f;
        *eye = be; *watch = bw; *up = bu;
        break;
    }
    case CAM_EYEPOS_FIX_THERE: { /* CameraFixedThere.cpp: the eye stays where the last camera left it */
        *eye = type_eye;
        V3 f = vnorm(vsub(w, type_eye));
        /* num1 0 (CameraType_GravityUp): up against gravity unless looking within 30 degrees of it */
        *up = p->num1 == 0 && fabsf(vdot(f, t->up)) <= 0.866f ? t->up : type_up;
        break;
    }
    case CAM_CHARMED_FIX: { /* CameraCharmedFix.cpp: base point = axis, offset wpoint in the frame looking at Mario */
        V3 f = vsub(t->pos, vec(p->axis));
        V3 u = vnorm(vec(p->up));
        if (vlen(u) < 0.5f) u = Y;
        if (vlen(f) < 1e-3f) { *eye = type_eye; break; }
        f = vnorm(f);
        V3 side = vcross(u, f);
        if (vlen(side) < 1e-3f) { *eye = type_eye; break; }
        side = vnorm(side);
        u = vcross(f, side);
        *eye = vadd(t->pos, vadd(vadd(vmul(side, p->wpoint[0]), vmul(u, p->wpoint[1])), vmul(f, p->wpoint[2])));
        *watch = vsub(*eye, vmul(f, p->wpoint[2]));
        *up = u;
        break;
    }
    case CAM_TOWER_POS: { /* CameraTowerPos.cpp: dist = up.x, pitch angleB, yaw speed pi (1 - angleA) / 2 */
        V3 axis = vnorm(vec(p->axis));
        if (vlen(axis) < 0.5f) axis = Y;
        V3 f = vtangent(vsub(w, vec(p->wpoint)), axis);
        if (vlen(f) < 1e-3f) { *eye = type_eye; break; }
        f = vnorm(f);
        f = rot_axis(f, vnorm(vcross(f, Y)), p->angle_b);
        V3 ideal = vadd(w, vmul(f, p->up[0]));
        if (fresh) { *eye = ideal; break; }
        /* arrangeHorizontalPose: yaw towards the ideal at most the speed per frame, pitch blended at 0.05 */
        V3 ri = vsub(ideal, w), rp = vsub(type_eye, w);
        float yi = atan2f(ri.x, ri.z), yp = atan2f(rp.x, rp.z), sp = PI * (1.0f - p->angle_a) * 0.5f;
        float yaw = yp + clampf(wrap_pi(yi - yp), -sp, sp);
        float pi_ = atan2f(ri.y, sqrtf(ri.x * ri.x + ri.z * ri.z)), pp = atan2f(rp.y, sqrtf(rp.x * rp.x + rp.z * rp.z));
        *eye = vadd(w, polar(p->up[0], pp + 0.05f * wrap_pi(pi_ - pp), yaw));
        break;
    }
    case CAM_FRONT_AND_BACK: { /* CameraFrontAndBack.cpp: zone Z turned so X lies on the axis, spun by angleA
                                * degrees about it, dipped towards Mario by at most angleB degrees */
        V3 axis = vnorm(vec(p->axis));
        if (vlen(axis) < 0.5f) axis = v3(1, 0, 0);
        V3 dir = vtangent(vsub(t->pos, vec(p->wpoint)), axis);
        if (vlen(dir) < 1e-3f) { *eye = type_eye; *up = type_up; break; }
        V3 f = rotate_between(v3(1, 0, 0), axis, v3(0, 0, 1)), u = rotate_between(v3(1, 0, 0), axis, Y);
        float spin = PI * p->angle_a / 180.0f, dip = PI * p->angle_b / 180.0f;
        f = rot_axis(f, axis, spin);
        u = rot_axis(u, axis, spin);
        V3 d = vnorm(dir);
        float ang = acosf(clampf(vdot(d, f), -1.0f, 1.0f)), rate = ang > dip ? dip / ang : 1.0f;
        V3 nf = rotate_part(f, d, f, rate);
        u = rotate_part(f, d, u, rate);
        *eye = vadd(t->pos, vmul(nf, p->dist));
        *up = u;
        break;
    }
    case CAM_TRUNDLE: { /* CameraTrundle.cpp: rolls around the axis through wpoint; dist, angleA / angleB, up.x */
        V3 side = vnorm(vec(p->axis));
        if (vlen(side) < 0.5f) { *eye = type_eye; break; }
        V3 rel = vsub(t->pos, vec(p->wpoint));
        V3 u = vsub(rel, vmul(side, vdot(side, rel)));
        V3 z = vcross(u, side);
        if (vlen(z) < 1e-3f) { *eye = type_eye; *up = type_up; break; }
        z = rot_axis(vnorm(z), side, -p->angle_a);
        u = vcross(side, z);
        if (fabsf(p->up[0]) > 1e-6f) {
            float rate = clampf(vdot(rel, side) / p->up[0], -1.0f, 1.0f);
            z = rot_axis(z, vnorm(u), p->angle_b * rate);
        }
        *eye = vsub(w, vmul(z, p->dist));
        *up = vnorm(u);
        break;
    }
    case CAM_CUBE_PLANET: { /* CameraCubePlanet.cpp: up eased to the gravity's (angleB per frame), angleA pitch */
        if (fresh) cube_up = t->up;
        cube_up = vnorm(rotate_part(cube_up, t->up, cube_up, p->angle_b));
        V3 u = cube_up, f = vtangent(vsub(w, type_eye), u);
        if (vlen(f) < 1e-3f) { *eye = type_eye; *up = u; break; }
        f = vnorm(f);
        V3 side = vnorm(vcross(u, f));
        u = rot_axis(u, side, p->angle_a);
        f = rot_axis(f, side, p->angle_a);
        *eye = vsub(w, vmul(f, p->dist));
        *up = u;
        break;
    }
    case CAM_INWARD_TOWER: { /* CameraInwardTower.cpp calcIdealPose (CamTranslatorInwardTower: axis normalized, (0, 1, 0)
                              * when zero; angleB the pitch mAngleX, angleA the most yaw mAngleMax, dist): the eye
                              * dist inside the watch point on the line out from the axis, that line yawed about the
                              * up by mAngleY (eased up to angleA while the watch point moves round the axis: the
                              * cross of its out line and its move, over sRoundThreshold 0.3, at angleA |rate| /
                              * sAttenuation 20; the pad's reset back to 0 at sResetRotSpeed 0.2) and pitched by
                              * angleB about its side. Its early returns keep the eye and up */
        V3 axis = vec(p->axis);
        axis = near_zero(axis) ? Y : vnorm(axis);
        V3 out = vtangent(vsub(w, vec(p->wpoint)), axis);
        *eye = type_eye;
        *up = type_up;
        if (!near_zero(out)) {
            out = vnorm(out);
            V3 u = t->up, cf = vsub(w, it_pos);
            if (vlen(cf) > 0.0f) cf = vnorm(cf); /* normalizeOrZero */
            V3 cu = vcross(out, cf);
            float rate = vlen(cu);
            if (vdot(cu, u) < 0.0f) rate = -rate;
            float ang = it_angle_y, speed = p->angle_a * fabsf(rate) / 20.0f;
            if (in_reset) it_resetting = 1; /* tryCameraResetTrigger */
            if (it_resetting) {
                if (it_angle_y >= 0.0f) {
                    it_angle_y -= 0.2f;
                    if (it_angle_y < 0.0f) { it_angle_y = 0.0f; it_resetting = 0; }
                } else {
                    it_angle_y += 0.2f;
                    if (it_angle_y > 0.0f) { it_angle_y = 0.0f; it_resetting = 0; }
                }
            } else if (rate > 0.3f) {
                ang += speed;
                if (ang > p->angle_a) ang = p->angle_a;
                it_angle_y = it_angle_y * 0.9f + ang * 0.1f;
            } else if (rate < -0.3f) {
                ang -= speed;
                if (ang < -p->angle_a) ang = -p->angle_a;
                it_angle_y = it_angle_y * 0.9f + ang * 0.1f;
            }
            V3 f = rot_axis(out, u, it_angle_y), side = vcross(u, f);
            if (!near_zero(side)) {
                f = rot_axis(f, vnorm(side), p->angle_b);
                *eye = vsub(w, vmul(f, p->dist));
                *up = u;
            }
        }
        it_pos = w; /* calc: mPos = the watch point, before the arrange */
        break;
    }
    case CAM_GROUND: { /* CameraGround.cpp (CamTranslatorGround: angleA, angleB, dist, up): the watch point on the target's
                        * ground pos, its height along the target's up eased 0.05 a frame from the last one (not on the
                        * first frame after a reset); the eye polarToCross(dist, angleA, angleB) from it and the up the
                        * chunk's, both on the world's axes (no zone matrix) */
        w = ground_watch(t, w);
        if (!fresh) {
            float prev = vdot(t->up, vsub(gr_last, t->pos)), now = vdot(t->up, vsub(w, t->pos));
            w = vadd(t->pos, vmul(t->up, now * 0.05f + prev * 0.95f));
        }
        gr_last = w;
        V3 e = vadd(pose_m ? to_world(pose_m, w, 1) : w, polar(p->dist, p->angle_a, p->angle_b));
        *watch = w;
        *eye = pose_m ? to_local(pose_m, e, 1) : e;
        *up = pose_m ? to_local(pose_m, vec(p->up), 0) : vec(p->up);
        break;
    }
    case CAM_INNER_CYLINDER: { /* CameraInnerCylinder.cpp (CamTranslatorInnerCylinder: axis normalized, Z when zero;
                                * angleA, angleB, dist, up.x the side rate), in the zone frame as its calc (the
                                * inverted zone matrix). The watch point on the ground pos, its height along the
                                * target's up eased 0.05 a frame from the last one: always, its reset clearing
                                * mIsNotInitialized as the constructor does (as decompiled), the last one kept from
                                * its last use. Its part along the side (Y x axis) scaled by up.x; the eye dist along
                                * the frame (side, axis x side, axis) at the watch point turned about its Y by
                                * -angleB (side . the ground's out line) and about its X by angleA (up . it); the up
                                * the zone's Y. Its early returns (calc's nullptr) keep the eye and up */
        V3 wt_up = world_t->up, wt_pos = world_t->pos;
        w = ground_watch(t, w);
        V3 ww = pose_m ? to_world(pose_m, w, 1) : w;
        float prev = vdot(wt_up, vsub(ic_last, wt_pos)), now = vdot(wt_up, vsub(ww, wt_pos));
        ww = vadd(wt_pos, vmul(wt_up, now * 0.05f + prev * 0.95f));
        ic_last = ww;
        w = pose_m ? to_local(pose_m, ww, 1) : ww;
        *eye = type_eye;
        *up = type_up;
        V3 axis = vec(p->axis), gl = ground_watch(t, t->pos);
        axis = near_zero(axis) ? v3(0, 0, 1) : vnorm(axis);
        V3 front = vtangent(vsub(gl, vec(p->wpoint)), axis), side = vcross(Y, axis);
        if (near_zero(front) || near_zero(side)) break;
        front = vnorm(front);
        side = vnorm(side);
        V3 cu = vcross(axis, side), wd = vsub(w, gl), ws = vmul(side, vdot(side, wd));
        w = vadd(vadd(vmul(ws, p->up[0]), vsub(wd, ws)), gl);
        float a = p->angle_a * vdot(cu, front), b = -p->angle_b * vdot(side, front);
        V3 l = polar(p->dist, -a, b); /* rotY(b) rotX(a) (0, 0, dist) */
        *eye = vadd(w, vadd(vadd(vmul(side, l.x), vmul(cu, l.y)), vmul(axis, l.z)));
        *up = Y;
        break;
    }
    case CAM_TWISTED_PASSAGE: { /* CameraTwistedPassage.cpp (CamTranslatorTwistedPassage: num1 the rail (its l_id:
                                 * camera.py), axis.x / axis.y the least / most rail length between the eye and the
                                 * target, sUpVecBlend 0.97); the rail in the world. reset (initStartPos): the rider at
                                 * the target's nearest coord, reversed when the camera man's eye is nearer the rail's
                                 * end. calc: the target's coord (calcNearestCoord: the chord to 110 before its nearest
                                 * point; its tests always pass, as decompiled), the rider kept within the lengths
                                 * behind (ahead when reversed), a loop's coord wrapped, else clamped; the eye there,
                                 * the up 0.97 the last one's + 0.03 against gravity (not normalized) */
        int n = 0, cl = 0;
        const float *r = camera_rail && p->num1 >= 0 ? camera_rail(p->zone, p->num1, &n, &cl) : NULL;
        float len = r && n >= 2 ? rl_len(r, n, cl) : 0.0f;
        if (len <= 0.0f) { *eye = type_eye; *up = type_up; break; } /* no rider: calc returns at once */
        V3 tw = world_t->pos, u0 = type_up;
        if (fresh) {
            tp_coord = rl_nearest(r, n, cl, tw);
            tp_rev = tp_coord < rl_nearest(r, n, cl, pose_m ? to_world(pose_m, type_eye, 1) : type_eye);
            u0 = t->up; /* reset: setUpVecAndWatchUpVec(-gravity) */
        }
        float nr = rl_nearest(r, n, cl, tw), nc, c = tp_coord;
        if (!tp_between(r, n, cl, len, nr, nr - 110.0f, tw, &nc) && !tp_between(r, n, cl, len, nr, nr + 110.0f, tw, &nc))
            nc = nr;
        float dmin = p->axis[0], dmax = p->axis[1];
        if (tp_rev) {
            if (c - nc < dmin) c = nc + dmin;
            else if (c - nc > dmax) c = nc + dmax;
        } else {
            if (nc - c < dmin) c = nc - dmin;
            else if (nc - c > dmax) c = nc - dmax;
        }
        if (cl) {
            while (c >= len) c -= len;
            while (c < 0.0f) c += len;
        } else c = clampf(c, 0.0f, len);
        tp_coord = c; /* setSpeed / move (reversed for a negative speed): the rider at c */
        V3 e = rl_at(r, n, cl, c);
        *eye = pose_m ? to_local(pose_m, e, 1) : e;
        *up = vadd(vmul(u0, 0.97f), vmul(t->up, 0.03f));
        break;
    }
    case CAM_MEDIAN_TOWER: { /* CameraMedianTower.cpp (CamTranslatorMedianTower: the string a register vector (its hash in
                              * reg), wpoint, axis, angleA, up.x the dist, up.y the most focus dist, up.z the
                              * partial rate). The watch point partial rate of the way from the target to the
                              * register vector, + the watch offset; the eye dist from it along the tower frame's
                              * front (the watch point out from the axis: makeTowerCameraMtx) turned by -angleA
                              * about its side; limitAngularVelocity: its turn round the axis at most sAngularVel
                              * 0.5 degrees a frame (the first frame after a reset takes it as is); calcDistance:
                              * pushed back to keep the target or the register vector (the nearer, as decompiled)
                              * on screen 200 inside the fovy, up to the most focus dist; updateReset: once the eye
                              * is over 140 degrees round the axis from the target and sInterpolate 120 frames have
                              * passed, startCameraInterpolation(120) and reset (the camera man's pose this frame) */
        float rate = p->up[2], d = p->up[0], fmax = p->up[1];
        V3 reg = reg_vec(p), axis = vec(p->axis), wp = vec(p->wpoint);
        if (fresh) mt_resetting = 1; /* reset */
        V3 pos = vadd(vadd(vmul(t->pos, 1.0f - rate), vmul(reg, rate)), vsub(w, t->pos)); /* + makeWatchOffset */
        *watch = pos;
        V3 front = vtangent(vsub(pos, wp), axis);
        if (near_zero(front)) { *eye = type_eye; *up = type_up; break; } /* makeTowerCameraMtx fails: nullptr */
        front = vnorm(front);
        /* towerMtx (axis x front, axis, front, pos) x rotX(-angleA) x trans(0, 0, dist): its trans and Y */
        V3 u = vsub(vmul(axis, cosf(p->angle_a)), vmul(front, sinf(p->angle_a)));
        V3 np = vadd(pos, vadd(vmul(axis, d * sinf(p->angle_a)), vmul(front, d * cosf(p->angle_a))));
        { /* limitAngularVelocity */
            V3 out = vtangent(vsub(np, wp), axis);
            out = near_zero(out) ? mt_front : vnorm(out);
            if (mt_resetting) { mt_front = out; mt_resetting = 0; }
            else {
                float ang = fabsf(atan2f(vlen(vcross(out, mt_front)), vdot(out, mt_front))), amax = 0.5f * PI / 180.0f;
                float r = ang > amax ? 1.0f - amax / ang : 0.0f;
                np = vadd(pos, rotate_part(out, mt_front, vsub(np, pos), r));
                u = rotate_part(out, mt_front, u, r);
                mt_front = rotate_part(out, mt_front, out, r);
            }
        }
        { /* calcDistance (calcFovyPos with MR::getFovy) */
            V3 dir = vnorm(vsub(pos, np)), rd = vsub(reg, np), pd = vsub(t->pos, np);
            V3 v = vdot(rd, rd) > vdot(pd, pd) ? pd : rd, pz = vmul(dir, vdot(v, dir));
            float half = f_fovy * 0.5f * PI / 180.0f;
            V3 fp = vadd(np, vsub(pz, vmul(dir, vlen(vsub(v, pz)) / tanf(half))));
            fp = vadd(fp, vmul(dir, -200.0f / sinf(half)));
            V3 fd = vsub(fp, pos);
            float fl = vlen(fd);
            if (fl > d) {
                if (d <= fmax && fl > fmax) fd = vmul(fd, fmax / fl); /* setLength */
                np = vadd(pos, fd);
            }
        }
        *eye = np;
        *up = u;
        { /* updateReset */
            if (--mt_interp < 0) mt_interp = 0;
            V3 o = vtangent(vsub(np, wp), axis), td = vtangent(vsub(t->pos, wp), axis);
            if (vlen(o) > 0.0f) o = vnorm(o);
            if (vlen(td) > 0.0f) td = vnorm(td);
            if (vdot(o, td) < cosf(140.0f * PI / 180.0f) && mt_interp == 0) {
                mt_interp = 120;
                timer = 0; camint = 120; /* MR::startCameraInterpolation */
                mt_resetting = 1;        /* reset: the camera man's pose */
                *eye = pose_m ? to_local(pose_m, f_eye, 1) : f_eye;
                *watch = pose_m ? to_local(pose_m, f_watch, 1) : f_watch;
                *up = pose_m ? to_local(pose_m, pose_up, 0) : pose_up;
            }
        }
        break;
    }
    case CAM_INWARD_SPHERE: { /* CameraInwardSphere.cpp (CamTranslatorInwardSphere: angleA the least distance, dist
                               * the most, angleB the base distance off the map); it reads no zone matrix: in the world */
        if (!camera_gravity || !camera_map_poly || !camera_map_ball) { *eye = type_eye; break; } /* no map given */
        const CamTarget *wt = world_t;
        float dmin = p->angle_a, dmax = p->dist, base = p->angle_b;
        V3 ww = pose_m ? to_world(pose_m, w, 1) : w, pos = pose_m ? to_world(pose_m, type_eye, 1) : type_eye;
        V3 pup = pose_m ? to_world(pose_m, type_up, 0) : type_up, g = v3(0, 0, 0);
        if (fresh) { /* reset: calcGravityCenter, the camera man's position at the target's distance less the base */
            V3 up1, up2 = v3(0, 0, 0), p1 = wt->pos;
            camera_gravity(p1, &up1);
            up1 = vmul(up1, -1.0f);
            V3 p2 = vsub(wt->front, vmul(up1, vdot(up1, wt->front)));
            if (near_zero(p2)) { p2 = vcross(wt->up, wt->front); p2 = vsub(p2, vmul(up1, vdot(up1, p2))); }
            if (vdot(p2, p2) > 1e-6f) p2 = vmul(vnorm(p2), 1000.0f);
            p2 = vadd(p2, p1);
            camera_gravity(p2, &up2);
            up2 = vmul(up2, -1.0f);
            float sq1 = vdot(up1, up1), sq2 = vdot(up2, up2), dt = vdot(up1, up2);
            float pr1 = vdot(vsub(p1, p2), up2), pr2 = vdot(vsub(p2, p1), up1), cd = sq1 * sq2 - dt * dt;
            V3 center = cd < 0.001f ? p1 : vadd(p1, vmul(up1, 1.0f / cd * (sq2 * pr2 + dt * pr1)));
            V3 off = vsub(pos, center);
            if (vdot(off, off) > 1e-6f) off = vmul(vnorm(off), vlen(vsub(wt->pos, center)) - base);
            pos = vadd(center, off);
            is_vel = v3(0, 0, 0);
            is_pos = pos;
        }
        V3 co = vsub(is_pos, ww);
        float cdist = vlen(co), d;
        if (cdist < 1.0f) { co = vmul(wt->front, -1.0f); d = dmin; }
        else { co = vmul(co, 1.0f / cdist); d = clampf(cdist, dmin, dmax); }
        V3 cp = vadd(vmul(co, d), ww), np, hp;
        camera_gravity(cp, &g);
        np = camera_map_poly(vsub(cp, vmul(g, 1000.0f)), vmul(g, 2000.0f), &hp) ? vsub(hp, vmul(g, base)) : cp;
        is_vel = vadd(is_vel, vmul(g, 0.7f));
        if (vlen(is_vel) > 35.0f) is_vel = vmul(vnorm(is_vel), 35.0f);
        np = vadd(np, is_vel);
        V3 hn[32];
        float hd[32], push = 0.0f;
        int nh = camera_map_ball(np, base, hn, hd, 32);
        for (int i = 0; i < nh; i++) {
            float dot = vdot(g, vmul(hn[i], hd[i]));
            if (push < -dot) push = -dot;
        }
        if (push > 0.0f) is_vel = v3(0, 0, 0);
        np = vsub(np, vmul(g, push));
        is_pos = np;
        V3 upos = vsub(np, vmul(g, 1000.0f));
        float nd = vlen(vsub(pos, upos)) * 0.9f + vlen(vsub(np, upos)) * 0.1f;
        V3 e = vadd(upos, vmul(g, nd)), u = vsub(vmul(pup, 0.9f), vmul(g, 0.1f));
        if (vdot(u, u) > 1e-12f) u = vnorm(u);
        *eye = pose_m ? to_local(pose_m, e, 1) : e;
        *up = pose_m ? to_local(pose_m, u, 0) : u;
        break;
    }
    case CAM_TRIPOD_BOSS_JOINT: { /* CameraTripodBossJoint.cpp calcIdealPose (CamTranslatorTripodBossJoint: angleB /
                                   * angleA in degrees its mAngleX / mAngleY, dist (at least sDistance 300), num1 the joint,
                                   * axis the watch offset in the joint's frame); the joint in the world. reset: the
                                   * round cleared (its calcIdealPose there is overwritten by calc's) */
        if (fresh) { bj_rounding = 0; bj_target = bj_angle = 0.0f; }
        float dist = p->dist < 300.0f ? 300.0f : p->dist, iv = PI / 4.0f; /* toRadian(360 / sRoundDiv 8) */
        if (bj_rounding) { /* sRoundAddition 0.08 a frame */
            if (bj_target > bj_angle) {
                bj_angle += 0.08f;
                if (bj_angle >= bj_target) { bj_angle = bj_target; bj_rounding = 0; }
            } else {
                bj_angle -= 0.08f;
                if (bj_angle <= bj_target) { bj_angle = bj_target; bj_rounding = 0; }
            }
        } else if (camera_reset_held) { /* tryCameraReset: sAtternuation 0.7 a frame while held */
            bj_angle *= 0.7f;
            bj_target = bj_angle;
        } else if (in_left) {
            int n = (bj_angle < 0.0f ? -1 : 1) * (int)((iv / 2 + fabsf(bj_angle)) / iv) - 1;
            if (n < -4) { n += 8; bj_angle += 2 * PI; }
            bj_target = n * iv; bj_rounding = 1;
        } else if (in_right) {
            int n = (bj_angle < 0.0f ? -1 : 1) * (int)((iv / 2 + fabsf(bj_angle)) / iv) + 1;
            if (n > 4) { n -= 8; bj_angle -= 2 * PI; }
            bj_target = n * iv; bj_rounding = 1;
        }
        /* polarToCrossDegree(dist, mAngleX, mAngleY - 90 + mRoundAngle): the round's radians added to the degrees,
         * as the original does (the class matches) */
        V3 o = polar(dist, p->angle_b, p->angle_a - PI * 0.5f + bj_angle * (PI / 180.0f)), u = Y;
        V3 ww = pose_m ? to_world(pose_m, w, 1) : w;
        float m[16];
        if (camera_tripod_joint && camera_tripod_joint(p->num1, m)) {
            o = to_world(m, o, 0);
            u = vec(m + 4);
            ww = vadd(ww, to_world(m, vec(p->axis), 0));
        }
        V3 e = vadd(o, ww);
        *eye = pose_m ? to_local(pose_m, e, 1) : e;
        *watch = pose_m ? to_local(pose_m, ww, 1) : ww;
        *up = pose_m ? to_local(pose_m, u, 0) : u;
        break;
    }
    case CAM_TRIPOD_PLANET: { /* CameraTripodPlanet.cpp calc, in the zone frame (CamTranslatorTripodPlanet: wpoint the
                               * planet's centre, axis (unit; zero: Y) the side the camera looks from, angleA / angleB
                               * the turn about X / Y, dist). The frame (side, up from the centre to Mario, front against
                               * the axis) at the watch point x RotY(angleB) x RotX(-angleA): the eye dist along its Z */
        V3 ru = vsub(t->pos, vec(p->wpoint));
        if (near_zero(ru)) { *eye = type_eye; *up = type_up; break; } /* returns nullptr: the pose kept */
        ru = vnorm(ru);
        V3 rf = vmul(near_zero(vec(p->axis)) ? Y : vnorm(vec(p->axis)), -1.0f);
        V3 rs = vnorm(vcross(ru, rf));
        rf = vcross(rs, ru);
        V3 z = rot_axis(rot_axis(v3(0, 0, 1), v3(1, 0, 0), -p->angle_a), Y, p->angle_b);
        V3 y = rot_axis(rot_axis(Y, v3(1, 0, 0), -p->angle_a), Y, p->angle_b);
        *eye = vadd(w, vmul(vadd(vadd(vmul(rs, z.x), vmul(ru, z.y)), vmul(rf, z.z)), p->dist));
        *up = vadd(vadd(vmul(rs, y.x), vmul(ru, y.y)), vmul(rf, y.z));
        break;
    }
    case CAM_CHARMED_TRIPOD_BOSS: { /* CameraCharmedTripodBoss.cpp calc (CamTranslatorCharmedTripodBoss: num1 the joint,
                                     * up (unit; zero: Y) turned by the joint, wpoint the eye and axis.x / .y the turn
                                     * about -X / Y in the frame at Mario looking away from the joint); in the world */
        V3 u = near_zero(vec(p->up)) ? Y : vnorm(vec(p->up)), jp = v3(0, 0, 0);
        float m[16];
        if (p->num1 >= 0 && camera_tripod_joint && camera_tripod_joint(p->num1, m)) {
            jp = v3(m[12], m[13], m[14]);
            u = to_world(m, u, 0);
        }
        V3 tp = world_t->pos, f = vsub(tp, jp);
        if (near_zero(f)) { *eye = type_eye; *up = type_up; break; } /* the pose kept */
        f = vnorm(f);
        V3 s = vcross(u, f);
        if (near_zero(s)) { *eye = type_eye; *up = type_up; break; }
        s = vnorm(s);
        u = vcross(f, s);
        /* mtx = (side, up, front | Mario) x RotY(axis.y) x Rot(-X, axis.x) */
        V3 mx = v3(-1, 0, 0), wp = vec(p->wpoint);
        V3 lz = rot_axis(rot_axis(v3(0, 0, 1), mx, p->axis[0]), Y, p->axis[1]);
        V3 ly = rot_axis(rot_axis(Y, mx, p->axis[0]), Y, p->axis[1]);
        V3 lp = rot_axis(rot_axis(wp, mx, p->axis[0]), Y, p->axis[1]);
        V3 nf = vadd(vadd(vmul(s, lz.x), vmul(u, lz.y)), vmul(f, lz.z));
        V3 nu = vadd(vadd(vmul(s, ly.x), vmul(u, ly.y)), vmul(f, ly.z));
        V3 e = vadd(tp, vadd(vadd(vmul(s, lp.x), vmul(u, lp.y)), vmul(f, lp.z)));
        V3 ww = vsub(e, vmul(nf, wp.z));
        *eye = pose_m ? to_local(pose_m, e, 1) : e;
        *watch = pose_m ? to_local(pose_m, ww, 1) : ww;
        *up = pose_m ? to_local(pose_m, nu, 0) : nu;
        break;
    }
    case CAM_RAIL_WATCH: { /* CameraRailWatch.cpp (CamTranslatorRailWatch: num1 the rail (its l_id: camera.py), num2 the
                            * direction (0: reset takes it from where the camera starts against the target), axis.x
                            * the coord ahead looked at, dist, angleA the pitch); the rail in the world */
        int n = 0, cl = 0;
        const float *r = camera_rail && p->num1 >= 0 ? camera_rail(p->zone, p->num1, &n, &cl) : NULL;
        if (!r || n < 2) { *eye = type_eye; *up = type_up; break; } /* no rider: calc returns null, the pose kept */
        V3 ww = l2w(w, 1);
        if (fresh && p->num2 == 0)
            rw_dir = rl_nearest(r, n, cl, l2w(type_eye, 1)) <= rl_nearest(r, n, cl, world_t->pos) ? 1 : -1;
        if (p->num2 != 0) rw_dir = p->num2;
        float wc = rl_nearest(r, n, cl, ww);
        V3 u = world_t->up, f = vmul(rl_dir(r, n, cl, wc), (float)rw_dir), s = vcross(u, f);
        u = vcross(f, s);
        V3 wf = vsub(rl_at(r, n, cl, rl_norm(r, n, cl, wc + rw_dir * p->axis[0])), ww);
        if (near_zero(wf)) { *eye = type_eye; *up = type_up; break; }
        wf = vnorm(wf);
        /* (side, up, front) x rotX(angleA), then turned as the front to the coord ahead (setRotate(front, watchFront)) */
        float c = cosf(p->angle_a), sn = sinf(p->angle_a);
        V3 f2 = rotate_between(f, wf, vsub(vmul(f, c), vmul(u, sn)));
        *eye = w2l(vsub(ww, vmul(f2, p->dist)), 1);
        *up = w2l(rotate_between(f, wf, vadd(vmul(u, c), vmul(f, sn))), 0);
        break;
    }
    case CAM_MEDIAN_PLANET: { /* CameraMedianPlanet.cpp (CamTranslatorMedianPlanet: the register, axis.x / axis.y the least
                               * / most distance (by how far the register's up is turned from the target's), angleA the
                               * least pitch over the target, axis.z its rate, angleB the peep angle within dist of the
                               * register, wpoint.x the watch point's share of the register); from the last view */
        V3 reg = reg_vec(p), vpos = w2l(f_eye, 1), vup = w2l(f_up, 0), vf = vnorm(w2l(vsub(f_watch, f_eye), 0));
        V3 x = vcross(t->up, t->front), y = t->up, z = t->front, pf = vsub(t->pos, reg); /* makeTargetMtx, peepMtx */
        float pd = vlen(pf);
        if (!near_zero(pf) && pd < p->dist && !near_zero(vcross(y, pf))) {
            V3 ps = vnorm(vcross(y, pf));
            float a = p->angle_b * (p->dist - pd) / p->dist;
            x = rot_axis(x, ps, a); y = rot_axis(y, ps, a); z = rot_axis(z, ps, a);
        }
        V3 d = vsub(vpos, t->pos), l = v3(vdot(d, x), vdot(d, y), vdot(d, z)); /* constrainDipAngle */
        float ax = atan2f(l.y, sqrtf(l.x * l.x + l.z * l.z));
        if (ax < p->angle_a) /* isForceCameraChange (a change with no blend): at once */
            l = polar(vlen(l), ax + (p->angle_a - ax) * (fresh && camint == 0 ? 1.0f : p->axis[2]), atan2f(l.x, l.z));
        V3 pos = vadd(t->pos, basis(x, y, z, l)), gu = v3(0, 0, 0);
        if (camera_gravity) camera_gravity(l2w(reg, 1), &gu); /* constrainLength: getRegisterUpVec, getMaxRate */
        gu = vmul(w2l(gu, 0), -1.0f);
        if (near_zero(gu)) gu = t->up;
        float rate = clampf(vangle(gu, t->up) / PI, 0.0f, 1.0f);
        pos = vadd(t->pos, set_len(vsub(pos, t->pos), p->axis[0] * (1.0f - rate) + p->axis[1] * rate));
        *watch = vadd(vadd(vmul(t->pos, 1.0f - p->wpoint[0]), vmul(reg, p->wpoint[0])), vsub(w, t->pos));
        V3 nf = vsub(*watch, pos); /* calcUpVec: the view's up turned as its front */
        if (near_zero(nf)) { *eye = type_eye; *up = type_up; break; }
        *eye = pos;
        *up = rotate_between(vf, vnorm(nf), vup);
        break;
    }
    case CAM_CHARMED_VECREG: { /* CameraCharmedVecReg.cpp (CamTranslatorCharmedVecReg: the register, dist (300 at least),
                                * axis.x the pitch, axis.y / axis.z the most / least yaw off the line from the register
                                * through the target, angleA the watch base's share of the register, angleB the clamp's
                                * rate): the eye beyond the target from the register */
        V3 reg = reg_vec(p), u = t->up, f = vtangent(vsub(t->pos, reg), u), s = vcross(u, vnorm(f));
        V3 cd = vtangent(vsub(type_eye, t->pos), u);
        if (near_zero(f) || near_zero(s) || near_zero(cd)) { *eye = type_eye; *up = type_up; break; } /* null */
        f = vnorm(f); s = vnorm(s); cd = vnorm(cd);
        float diff = vangle(cd, f), a = diff < p->axis[2] ? p->axis[2] : diff > p->axis[1] ? p->axis[1] : diff;
        if (vdot(vcross(f, cd), u) < 0.0f) { a = -a; diff = -diff; }
        a = diff * (1.0f - p->angle_b) + a * p->angle_b;
        /* (side, up, front) x rotY(a) x rotX(-axis.x) on (0, 0, dist) */
        *eye = vadd(t->pos, basis(s, u, f, polar(p->dist < 300.0f ? 300.0f : p->dist, p->axis[0], a)));
        *watch = vadd(vadd(vmul(t->pos, 1.0f - p->angle_a), vmul(reg, p->angle_a)), vsub(w, t->pos));
        *up = u;
        break;
    }
    case CAM_CHARMED_VECREG_TOWER: { /* CameraCharmedVecRegTower.cpp (CamTranslatorCharmedVecRegTower: the register, wpoint
                                      * and axis (unit, zero: Y) the tower, angleA the pitch, angleB the most yaw towards
                                      * the register, dist, num1: arrangeDistanceByFovy keeps the register 200 in view) */
        V3 axis = vnorm(vec(p->axis)), reg = reg_vec(p), wd = vsub(t->pos, vec(p->wpoint));
        if (near_zero(axis)) axis = Y;
        V3 f = vtangent(vnorm(wd), axis);
        if (near_zero(wd) || near_zero(f)) { *eye = type_eye; *up = type_up; break; }
        f = vnorm(f);
        V3 s = vcross(axis, f), nf = vmul(f, -1.0f);
        V3 rd = vnorm(vtangent(vsub(reg, vadd(t->pos, vmul(f, p->dist))), axis));
        float a = vangle(rd, nf);
        if (a > p->angle_b) a = p->angle_b;
        if (vdot(vcross(axis, nf), rd) < 0.0f) a = -a; /* orientation */
        *eye = vadd(t->pos, basis(s, axis, f, polar(p->dist, p->angle_a, a))); /* mtx x rotY x rotX(-angleA) x trans */
        *up = axis;
        if (p->num1) arrange_fovy(eye, *watch, reg, 200.0f);
        break;
    }
    case CAM_2D_SLIDE_: { /* CameraSlide.cpp + CamTranslatorSlide (axis the slide, unit, zero: X; up, along the axis: Y
                           * turned as X to the axis; wpoint; angleA degrees the slide turned about the front; dist):
                           * the watch point slides with the target along the axis through wpoint */
        V3 axis = vec(p->axis), u = vec(p->up);
        if (near_zero(axis)) axis = v3(1, 0, 0);
        axis = vnorm(axis);
        if (near_zero(axis) || (fabsf(axis.y * u.z - axis.z * u.y) <= 0.01f && fabsf(axis.z * u.x - axis.x * u.z) <= 0.01f &&
                                fabsf(axis.x * u.y - axis.y * u.x) <= 0.01f)) /* isSameDirection */
            u = rotate_between(v3(1, 0, 0), axis, Y);
        V3 f = vcross(axis, vnorm(u));
        if (near_zero(f)) { *eye = type_eye; *up = type_up; break; }
        f = vnorm(f);
        V3 s = rot_axis(axis, f, p->angle_a * PI / 180.0f), wp = vec(p->wpoint);
        *watch = vadd(vadd(vmul(s, vdot(s, vsub(t->pos, wp))), wp), vsub(w, t->pos));
        *eye = vadd(*watch, vmul(f, p->dist));
        *up = vnorm(vcross(f, axis));
        break;
    }
    case CAM_RACE_FOLLOW: { /* CameraRaceFollow.cpp (CamTranslatorRaceFollow: wpoint.x / wpoint.y the least / most
                             * distance, angleA degrees the least pitch (num1: always pulled to it), wpoint.z the round
                             * speed behind the target); its own pose, from the camera man's at reset */
        if (fresh) ow_watch = type_watch;
        V3 pos = type_eye, u = type_up, prev = vsub(pos, ow_watch), vd = vsub(pos, w);
        float vl = vlen(vd), lim = PI / 2 - p->angle_a * PI / 180.0f;
        if (vl < p->wpoint[0]) /* arrangeDistanceByPushAndPull; none: the view's front */
            vd = set_len(near_zero(vd) ? w2l(vsub(f_watch, f_eye), 0) : vd, p->wpoint[0]);
        else if (vl > p->wpoint[1])
            vd = set_len(vd, p->wpoint[1]);
        pos = vadd(w, vd);
        V3 od = vnorm(vd);
        float a = vangle(t->up, od);
        if ((p->num1 || a > lim) && a > 0.0f) pos = vadd(vmul(rotate_part(od, t->up, od, (a - lim) / a), vlen(vd)), w);
        V3 f = vsub(pos, w);
        if (!near_zero(prev) && !near_zero(f)) u = rotate_between(vnorm(prev), vnorm(f), u);
        f = vnorm(f);
        u = vcross(f, vcross(u, f));
        u = rotate_part(u, vtangent(t->up, f), u, 0.05f);
        V3 off = vsub(pos, w), s = vcross(off, u); /* goRound: the side turned towards the target's */
        if (!near_zero(off) && !near_zero(s))
            pos = vadd(w, rotate_part(vnorm(s), vcross(t->up, t->front), off, p->wpoint[2]));
        ow_watch = w;
        *eye = pos; *up = u;
        break;
    }
    case CAM_MTXREG_PARALLEL: { /* CameraMtxRegParallel.cpp (CamTranslatorMtxRegParallel: the register, dist (300 at
                                 * least), angleB the pitch, angleA the yaw (less pi / 2), wpoint the watch offset), in
                                 * the register matrix's frame */
        float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        if (camera_mtxreg) camera_mtxreg(p->reg, m);
        V3 x = w2l(vec(m), 0), y = w2l(vec(m + 4), 0), z = w2l(vec(m + 8), 0);
        *eye = vadd(w, basis(x, y, z, polar(p->dist < 300.0f ? 300.0f : p->dist, p->angle_b, p->angle_a - PI / 2)));
        *watch = vadd(w, basis(x, y, z, vec(p->wpoint)));
        *up = y;
        break;
    }
    case CAM_FOO_FIGHTER: { /* CameraFooFighter.cpp (CamTranslatorFooFighter: axis.y / axis.x the least / most distance,
                             * dist the turn rate behind the target): flying Mario; its own pose from the camera man's */
        if (fresh) { ff_count = 0; ff_dir = v3(0, 0, 0); ow_watch = type_watch; }
        V3 gu = t->up, s = t_side(t), wf = vsub(w, type_eye);
        float d = vlen(wf);
        if (near_zero(wf)) wf = vcross(s, gu);
        else d = clampf(d, p->axis[1], p->axis[0]);
        wf = vnorm(wf);
        V3 nf = wf, nu = rotate_between(vnorm(vsub(ow_watch, type_eye)), wf, type_up), ns = vcross(nu, nf);
        ns = vnorm(vsub(ns, vmul(gu, vdot(gu, ns))));
        nu = vcross(nf, ns);
        ns = vcross(nu, nf);
        if (vdot(gu, nu) < 0.0f) { /* upside down: the front turned onto the up (or down) */
            V3 f0 = nf, to = vdot(nf, gu) < 0.0f ? vmul(gu, -1.0f) : gu;
            nf = rotate_between(f0, to, nf); ns = rotate_between(f0, to, ns); nu = rotate_between(f0, to, nu);
        }
        if (camera_braking && camera_braking()) { /* slerped sRateWhenBraking 0.05 to (side, -front, up) */
            frame_slerp(&ns, &nu, &nf, s, vmul(t->front, -1.0f), t->up, 0.05f);
        } else {
            V3 ts = vnorm(vtangent(s, gu)), n0 = ns;
            float rate = p->dist * fabsf(vdot(gu, nf)), lm = vlen(move);
            nf = rotate_part(n0, ts, nf, rate); nu = rotate_part(n0, ts, nu, rate);
            if (lm > 5.0f) ff_dir = vnorm(move); /* sLastMoveLen */
            if (lm > 5.0f && map_line(l2w(vsub(w, vmul(nf, d)), 1), l2w(vmul(nf, d), 0))) {
                if (++ff_count > 60) ff_count = 60; /* sCollideCountMax */
            } else if (--ff_count < 0) ff_count = 0;
            if (ff_count > 0) { /* turned towards the move, sCollideRate 0.03 at the most */
                V3 f0 = nf;
                float k = ff_count * 0.03f / 60;
                nf = rotate_part(f0, ff_dir, nf, k); nu = rotate_part(f0, ff_dir, nu, k);
            }
        }
        ow_watch = w;
        *eye = vsub(w, vmul(nf, d)); *up = nu;
        break;
    }
    case CAM_FOO_FIGHTER_PLANET: { /* CameraFooFighterPlanet.cpp (CamTranslatorFooFighterPlanet: axis.x / axis.y the least
                                    * / most distance, angleA the least pitch, eased 0.05 a frame); its own pose. reset:
                                    * the camera man's turned to the watch point. ponytail: the camera man's roll as 0 */
        V3 pos = type_eye, u = type_up;
        if (fresh) {
            V3 f0 = vsub(type_watch, pos), nf = vsub(w, pos);
            ow_watch = type_watch;
            if (!near_zero(f0) && !near_zero(nf)) { u = rotate_between(vnorm(f0), vnorm(nf), u); ow_watch = w; }
        }
        V3 s = t_side(t), f = vsub(ow_watch, pos), f2 = vcross(s, t->up);
        *watch = ow_watch; *eye = pos; *up = u;
        if (near_zero(f) || near_zero(f2)) break;
        f = vnorm(f); f2 = vnorm(f2);
        V3 d = vsub(pos, w), l = v3(vdot(d, s), vdot(d, t->up), vdot(d, f2));
        float ax = atan2f(l.y, sqrtf(l.x * l.x + l.z * l.z));
        if (ax < p->angle_a) ax += (p->angle_a - ax) * 0.05f;
        pos = vadd(w, basis(s, t->up, f2, polar(vlen(l), ax, atan2f(l.x, l.z))));
        V3 nf = vsub(w, pos);
        if (near_zero(nf)) break;
        u = rotate_between(f, vnorm(nf), u);
        V3 co = vsub(pos, w);
        float cd = vlen(co);
        if (cd < p->axis[0]) co = set_len(co, p->axis[0]);
        else if (cd > p->axis[1]) co = set_len(co, p->axis[1]);
        pos = vadd(w, co);
        if (camera_braking && camera_braking()) { /* goRoundBehind: slerped 0.05 to (side, -front, up) */
            V3 gf = vsub(w, pos);
            float gd = vlen(gf);
            if (!near_zero(gf)) {
                gf = vnorm(gf);
                u = vtangent(u, gf);
                if (!near_zero(u)) {
                    u = vnorm(u);
                    V3 gs = vcross(u, gf);
                    frame_slerp(&gs, &u, &gf, s, vmul(t->front, -1.0f), t->up, 0.05f);
                    pos = vsub(w, vmul(gf, gd));
                }
            }
        }
        ow_watch = w;
        *watch = w; *eye = pos; *up = u;
        break;
    }
    case CAM_SPIRAL_DEMO: { /* CameraSpiral.cpp (CamTranslatorSpiral: num1's high half mEndTime, its low half mStartTime,
                             * num2 the ease (0 linear, 1 in-out), wpoint / axis the start / end of the angle (x),
                             * height (y) and distance (z)): from the start time to the end the eye turns round the
                             * target in its (side, up, front) frame, eased; the up turned with it */
        int end = (short)((unsigned)p->num1 >> 16), start = (short)(p->num1 & 0xFFFF);
        if (fresh) sd_timer = 0; /* reset */
        float et = sd_timer < start ? 0.0f : (float)(sd_timer - start), r = end != start ? et / (float)(end - start) : 1.0f;
        if (p->num2 == 1) r = r * r * r * (r * (r * 6.0f - 15.0f) + 10.0f); /* EaseType_InOut */
        float ir = 1.0f - r, oy = p->axis[1] * r + p->wpoint[1] * ir, a = p->axis[0] * r + p->wpoint[0] * ir,
              d = p->axis[2] * r + p->wpoint[2] * ir;
        V3 sd = v3(sinf(a), 0.0f, cosf(a)), off = v3(sd.x * d, oy, sd.z * d), s = t_side(t);
        off = basis(s, t->up, t->front, off); sd = basis(s, t->up, t->front, sd);
        *eye = vadd(w, off);
        *up = near_zero(off) ? t->up : rotate_between(sd, vnorm(off), t->up);
        if (++sd_timer > end) sd_timer = end;
        break;
    }
    default: /* CAM_XZ_PARA, CameraParallel.cpp:61-87, CamTranslatorParallel.cpp:12 */
        if (p->num1 == 1) { /* calcRound (mIsEnableValid) */
            if (pa_rounding) {
                pa_angle += clampf(pa_target - pa_angle, -pa_add, pa_add);
                if (pa_angle == pa_target) pa_rounding = 0;
            } else if (in_reset) {
                pa_target = 0.0f; pa_rounding = 1; pa_add = 0.16f;
            } else if (in_left || in_right) {
                int n = (pa_angle < 0.0f ? -1 : 1) * (int)((ROUND_INTERVAL / 2 + fabsf(pa_angle)) / ROUND_INTERVAL) + (in_left ? -1 : 1);
                if (n < -4) { n += 8; pa_angle += 2 * PI; }
                if (n > 4) { n -= 8; pa_angle -= 2 * PI; }
                pa_target = n * ROUND_INTERVAL; pa_rounding = 1; pa_add = 0.08f;
            }
        }
        *eye = vadd(w, polar(p->dist < 300.0f ? 300.0f : p->dist, p->angle_b, p->angle_a - PI * 0.5f + pa_angle));
        break;
    }
    if (vpan) { /* mVPan->arrange (CameraParallel / CameraTower reset it from their first pose) */
        if (fresh && type != CAM_FOLLOW && type != CAM_INWARD_TOWER) vp_reset(p, t, move, *eye, *watch);
        vp_arrange(p, t, move, eye, watch);
    }
    if (vlen(vsub(*eye, *watch)) < 300.0f) /* OnlyCamera.cpp:80-95: keep the watch point 300 away */
        *eye = vadd(*watch, vmul(vnorm(vsub(*eye, *watch)), 300.0f));
}

/* MultiEventCamera (SpinDriverCamera, the actor cameras): the event cameras of a set one after another; the launch
 * stars' flights start theirs with the flight's first pose, move the target with the flight and end it at landing
 * (endForceAtLanding); a star without a camera set keeps the area camera. */
static int ev_on, ev_ending, ev_first, ev_n, ev_i, ev_t; /* the event cameras running (cams[ev_first + i]) */
static const CamParam *ev_code; /* the one running is a chunk declared in code (camera_event_death), not of CAMS */
static const CamParam *ev_cam(void) { return ev_code ? ev_code : &cams[ev_first + ev_i]; }
static int ev_player; /* startEventCameraNoTarget / startGlobalEventCameraNoTarget: the player its target */
static V3 ev_up, ev_front, ev_pos;                         /* their target matrix (CameraTargetMtx) */

unsigned camera_class_hash(const char *name)
{
    unsigned h = 0;
    while (*name) h = h * 31 + (unsigned char)*name++;
    return h;
}

/* the event cameras of class cls whose num, shifted right by `shift`, is set: one after another from the first */
static int ev_begin(unsigned cls, int set, int shift, V3 up, V3 front, V3 pos)
{
    ev_first = -1; ev_n = 0; ev_code = NULL;
    for (int i = 0; i < ncams; i++)
        if (cams[i].kind == 'e' && cams[i].evclass == cls && (cams[i].num >> shift) == set) {
            if (ev_first < 0) ev_first = i;
            ev_n++;
        }
    if (ev_first < 0) return 0;
    ev_on = 1; ev_ending = 0; ev_i = 0; ev_t = 0; ev_player = 0;
    ev_up = vnorm(up); ev_front = vnorm(vsub(front, vmul(ev_up, vdot(front, ev_up)))); ev_pos = pos;
    cur = -3; /* the camera change: blend over the event camera's camint */
    timer = 0; camint = cams[ev_first].camint; fresh = 1;
    type_eye = f_eye; type_watch = f_watch; type_up = pose_up;
    return 1;
}

void camera_event_target(V3 dir, V3 pos) /* SpinDriverCamera::updateTargetMatrix */
{
    if (!ev_on || vlen(dir) < 1e-6f) return;
    V3 d = vnorm(dir);
    ev_front = rotate_between(ev_up, d, ev_front);
    ev_up = d;
    ev_pos = pos;
}

int camera_event_start(unsigned cls, int set, V3 up, V3 front, V3 pos) { return ev_begin(cls, set, 4, up, front, pos); }
/* MultiEventCamera::start with an empty CameraTargetArg (the player its target), isActive(i), nextForce */
int camera_event_start_player(unsigned cls, int set)
{
    if (!ev_begin(cls, set, 4, v3(0, 1, 0), v3(0, 0, 1), v3(0, 0, 0))) return 0;
    ev_player = 1;
    return 1;
}
int camera_event_index(void) { return ev_on && !ev_ending ? ev_i : -1; }
void camera_event_next(void) /* nextForce: the next of the set, after the last endCamera (Soon) */
{
    if (!ev_on) return;
    if (ev_i < ev_n - 1) {
        ev_i++; ev_t = 0;
        timer = 0; camint = cams[ev_first + ev_i].camint; fresh = 1;
        type_eye = f_eye; type_watch = f_watch; type_up = pose_up;
    } else camera_event_end_now(-1);
}

/* a named event camera ("e:<name>", camera.py: its class the name's hash, num 0) of that zone (else the first of the
 * name), started with no target: the player's (MR::startEventCameraNoTarget, startGlobalEventCameraNoTarget) */
int camera_event_named(const char *name, int zone)
{
    unsigned h = camera_class_hash(name);
    int k = -1;
    for (int i = 0; i < ncams; i++)
        if (cams[i].kind == 'e' && cams[i].evclass == h && cams[i].num == 0) {
            if (cams[i].zone == zone) { k = i; break; }
            if (k < 0) k = i;
        }
    if (k < 0) return 0;
    ev_on = 1; ev_ending = 0; ev_i = 0; ev_t = 0; ev_player = 1;
    ev_first = k; ev_n = 1; ev_code = NULL;
    cur = -3;
    timer = 0; camint = cams[k].camint; fresh = 1;
    type_eye = f_eye; type_watch = f_watch; type_up = pose_up;
    return 1;
}

/* MarioActor::init (MarioActor.cpp:388): 奈落カメラ is declareGlobalEventCameraAbyss (CAM_TYPE_EYEPOS_FIX_THERE, num1 1)
 * and 昇天カメラ declareGlobalEventCameraDead(0.35, 0x78, 0x3C) (CAM_TYPE_DEAD: dist, num1 its time, num2 its type;
 * lofserpoff, wOffset 0, LOffsetV 100); neither is read from the stage's cameras (_64). The rest a chunk's defaults
 * (camera.py). MarioActor's game over nerves start them with no target (startGlobalEventCameraNoTarget) */
void camera_event_death(int abyss)
{
    static CamParam c[2];
    for (int i = 0; i < 2; i++) {
        memset(&c[i], 0, sizeof c[i]);
        c[i].kind = 'e'; c[i].camint = 60; c[i].evfrm = -1; /* (CameraManEvent's sDefaultBlendFrame: no enableErpFrame) */ c[i].fovy = 45.0f; c[i].dist = 1200.0f;
        c[i].axis[1] = c[i].up[1] = 1.0f;
    }
    c[0].type = CAM_DEAD; c[0].dist = 0.35f; c[0].num1 = 0x78; c[0].num2 = 0x3C; c[0].flags = 4; c[0].loffsetv = 100.0f;
    c[1].type = CAM_EYEPOS_FIX_THERE; c[1].num1 = 1; c[1].woffset[1] = 100.0f;
    ev_code = &c[abyss ? 1 : 0];
    ev_on = 1; ev_ending = 0; ev_i = 0; ev_t = 0; ev_player = 1;
    ev_first = 0; ev_n = 1;
    cur = -3;
    timer = 0; camint = ev_code->camint; fresh = 1;
    type_eye = f_eye; type_watch = f_watch; type_up = pose_up;
}

void camera_event_black_hole(V3 hole, V3 pos)
{
    float roll = ev_on ? ev_cam()->roll : param()->roll; /* CameraLocalUtil::getRoll(mCameraMan) */
    memset(&bh_cam, 0, sizeof bh_cam);
    bh_cam.kind = 'e'; bh_cam.type = CAM_BLACK_HOLE; bh_cam.camint = 240; bh_cam.evfrm = -1; bh_cam.fovy = 45.0f;
    bh_cam.flags = 16 | 64; /* collisionoff, enableErpFrame */
    bh_cam.wpoint[0] = hole.x; bh_cam.wpoint[1] = hole.y; bh_cam.wpoint[2] = hole.z;
    bh_cam.axis[0] = pos.x; bh_cam.axis[1] = pos.y; bh_cam.axis[2] = pos.z;
    bh_cam.roll = roll;
    ev_code = &bh_cam;
    ev_on = 1; ev_ending = 0; ev_i = 0; ev_t = 0; ev_player = 1;
    ev_first = 0; ev_n = 1;
    cur = -3;
    timer = 0; camint = bh_cam.camint; fresh = 1;
    type_eye = f_eye; type_watch = f_watch; type_up = pose_up;
}

int camera_actor_start(const char *cls, const char *event, int set, V3 up, V3 front, V3 pos)
{
    char name[96];
    snprintf(name, sizeof name, "%s%s%s", cls, set & 0x8000 ? "共通" : "固有", event);
    return ev_begin(camera_class_hash(name), set, 0, up, front, pos);
}

/* MR::getMultiActorCameraFrames: the actor camera's EventFrame (evfrm), 0 if it has none */
int camera_actor_frames(const char *cls, const char *event, int set)
{
    char name[96];
    snprintf(name, sizeof name, "%s%s%s", cls, set & 0x8000 ? "共通" : "固有", event);
    unsigned h = camera_class_hash(name);
    for (int i = 0; i < ncams; i++)
        if (cams[i].kind == 'e' && cams[i].evclass == h && cams[i].num == set) return cams[i].evfrm > 0 ? cams[i].evfrm : 0;
    return 0;
}

void camera_event_end(void) { if (ev_on) ev_ending = 1; }

void camera_event_stop(void) { if (ev_on) { ev_on = 0; cur = -3; } }

static int tk_on;
static V3 tk_pos, tk_up, tk_eye;
static float tk_h, tk_d;

void camera_talk_start(V3 pos, V3 up, float height, float dist)
{
    tk_pos = pos; tk_up = vnorm(up); tk_h = height; tk_d = dist;
    if (tk_on) return;
    tk_on = 1; tk_eye = f_eye; /* reset: from the camera man's position */
    cur = -3; timer = 0; camint = 120; fresh = 1; /* CameraParamChunkExParam's camint */
    type_eye = f_eye; type_watch = f_watch; type_up = pose_up;
}

void camera_talk_end(void) { if (tk_on) { tk_on = 0; cur = -3; } }

/* MR::startGlobalEventCamera on a programmable event camera (declareEventCameraProgrammable, setProgrammableCameraParam:
 * its watch point, the eye's direction and distance from it, the up): that fixed pose blended in over `frames`;
 * endGlobalEventCamera(frames): back to the area camera over those frames */
static int pr_on, back_camint = -1;
static V3 pr_eye, pr_watch, pr_up;
static float pr_fovy = 45.0f;
void camera_prog_fovy(float fovy) { pr_fovy = fovy; } /* setProgrammableCameraParamFovy */
void camera_prog_start(V3 watch, V3 eye, V3 up, int frames)
{
    pr_eye = eye; pr_watch = watch; pr_up = vnorm(up);
    if (pr_on) return;
    pr_on = 1; pr_fovy = 45.0f;
    cur = -3; timer = 0; camint = frames; fresh = 1;
    type_eye = f_eye; type_watch = f_watch; type_up = pose_up;
}
void camera_prog_end(int frames) { if (pr_on) { pr_on = 0; cur = -3; back_camint = frames; } }
/* CameraDirector::endEvent: the event camera popped at once, the view interpolated back to the game camera (reset from
 * the view) over CameraManEvent::sendFinishInterpolateFrame's frames: the chunk's camendint (eflag.enableEndErpFrame),
 * its camint (eflag.enableErpFrame), else frame, else sDefaultBlendFrame 60 */
void camera_event_end_now(int frame)
{
    if (!ev_on) return;
    const CamParam *p = ev_cam();
    ev_on = 0; cur = -3;
    back_camint = p->flags >> 7 ? (p->flags >> 7) - 1 : p->flags & 64 ? p->camint : frame >= 0 ? frame : 60;
    printf("camera: event end, back over %d\n", back_camint);
}

static int talk_pose(const CamTarget *t, V3 *eye, V3 *watch, V3 *up) /* CameraTalk::calc */
{
    V3 u = rotate_part(tk_up, t->up, tk_up, 0.5f);
    V3 pos = vadd(vmul(t->pos, 0.5f), vmul(tk_pos, 0.5f)), front = vsub(t->pos, tk_pos);
    front = vlen(front) > 1e-6f ? vnorm(front) : v3(0, 0, 1);
    V3 side = vcross(u, front);
    if (vlen(side) < 1e-6f) return 0;
    side = vnorm(side);
    front = vcross(side, u);
    V3 diff = vsub(tk_eye, t->pos);
    float orient = vdot(vcross(diff, front), u);
    float b = vdot(front, diff) >= 0.0f ? (orient >= 0.0f ? -0.7f : 0.7f) : (orient >= 0.0f ? -PI / 2 : PI / 2);
    /* mtx (side, up, front, pos) x rotY(b) x rotX(-x axis, 0.12) x trans(0, 0, dist) */
    V3 v = v3(tk_d * cosf(0.12f) * sinf(b), tk_d * sinf(0.12f), tk_d * cosf(0.12f) * cosf(b));
    V3 base = vadd(pos, vadd(vadd(vmul(side, v.x), vmul(u, v.y)), vmul(front, v.z)));
    *watch = vadd(pos, vmul(u, tk_h));
    *eye = vadd(base, vmul(u, tk_h));
    *up = u;
    tk_eye = *eye;
    return 1;
}

/* CameraViewInterpolator on the camera's matrix (CameraDirector::calcViewMtxFromPoseParam: X -side, Y up, Z -front,
 * turned about Z by the roll), kept here as eye / watch / up (the up already rolled and square to the view) */
typedef struct { float x, y, z, w; } Q4;
static Q4 q_axes(V3 X, V3 Y, V3 Z) /* TPos3f::getQuat */
{
    Q4 q;
    float tr = X.x + Y.y + Z.z;
    if (tr > 0.0f) {
        float s = sqrtf(tr + 1.0f) * 2.0f;
        q.w = 0.25f * s; q.x = (Y.z - Z.y) / s; q.y = (Z.x - X.z) / s; q.z = (X.y - Y.x) / s;
    } else if (X.x > Y.y && X.x > Z.z) {
        float s = sqrtf(1.0f + X.x - Y.y - Z.z) * 2.0f;
        q.w = (Y.z - Z.y) / s; q.x = 0.25f * s; q.y = (Y.x + X.y) / s; q.z = (Z.x + X.z) / s;
    } else if (Y.y > Z.z) {
        float s = sqrtf(1.0f + Y.y - X.x - Z.z) * 2.0f;
        q.w = (Z.x - X.z) / s; q.x = (Y.x + X.y) / s; q.y = 0.25f * s; q.z = (Z.y + Y.z) / s;
    } else {
        float s = sqrtf(1.0f + Z.z - X.x - Y.y) * 2.0f;
        q.w = (X.y - Y.x) / s; q.x = (Z.x + X.z) / s; q.y = (Z.y + Y.z) / s; q.z = 0.25f * s;
    }
    return q;
}
static V3 q_ydir(Q4 q) { return v3(2 * (q.x * q.y - q.w * q.z), 1 - 2 * (q.x * q.x + q.z * q.z), 2 * (q.y * q.z + q.w * q.x)); }
static V3 q_zdir(Q4 q) { return v3(2 * (q.x * q.z + q.w * q.y), 2 * (q.y * q.z - q.w * q.x), 1 - 2 * (q.x * q.x + q.y * q.y)); }
static Q4 q_unit(Q4 q)
{
    float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (l < 1e-6f) { Q4 one = {0, 0, 0, 1}; return one; }
    Q4 r = {q.x / l, q.y / l, q.z / l, q.w / l};
    return r;
}
static Q4 q_slerp(Q4 a, Q4 b, float ratio) /* CameraLocalUtil::slerpCamera (not reversed), normalized */
{
    a = q_unit(a); b = q_unit(b);
    float c = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w, sr;
    int neg = c < 0.0f;
    if (neg) c = -c;
    if (1.0f - c <= 0.00001f) sr = 1.0f - ratio;
    else {
        float ang = acosf(c), sn = sinf(ang);
        sr = sinf((1.0f - ratio) * ang) / sn;
        ratio = sinf(ratio * ang) / sn;
    }
    if (neg) ratio = -ratio;
    Q4 q = {sr * a.x + ratio * b.x, sr * a.y + ratio * b.y, sr * a.z + ratio * b.z, sr * a.w + ratio * b.w};
    return q_unit(q);
}
/* the frame (x, y, z) slerped by rate to (tx, ty, tz): TPos3f::getQuat of each, TQuat4f::slerp, makeQuat */
static void frame_slerp(V3 *x, V3 *y, V3 *z, V3 tx, V3 ty, V3 tz, float rate)
{
    Q4 q = q_slerp(q_axes(*x, *y, *z), q_axes(tx, ty, tz), rate);
    *x = v3(1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y + q.w * q.z), 2 * (q.x * q.z - q.w * q.y));
    *y = q_ydir(q);
    *z = q_zdir(q);
}
static Q4 pose_quat(V3 e, V3 w, V3 u, float roll)
{
    V3 f = vnorm(vsub(w, e)), s = vcross(u, f);
    if (near_zero(s)) s = vcross(i_up, f); /* (CameraManGame::calcSafeUpVec: the up along the view, the last one stands in) */
    if (near_zero(s)) s = vcross(fabsf(f.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0), f);
    s = vnorm(s);
    V3 X = vmul(s, -1.0f), Y = vcross(f, s);
    if (roll != 0.0f) { /* concat(mtx, rotZ(roll)) */
        float c = cosf(roll), sn = sinf(roll);
        V3 x2 = vadd(vmul(X, c), vmul(Y, sn));
        Y = vsub(vmul(Y, c), vmul(X, sn));
        X = x2;
    }
    return q_axes(X, Y, vmul(f, -1.0f));
}
/* interpolateCameraSwitching at rate r (1: the pose as it is): the turn slerped, the watch point and the eye's distance
 * from it eased; then reduceOscillation (mRate 0.7) unless smooth is off (isInterpolationOff: antibluroff) */
static int vi_coll_off; /* the current camera's collisionoff (CameraManGame::isCollisionOff: its chunk's flag) */
static void view_interp(V3 e, V3 w, V3 u, float roll, float r, int smooth)
{
    V3 pe = i_eye; /* calcCollision's rMtx: last frame's target pose */
    pose_up = u;
    Q4 qn = pose_quat(e, w, u, roll);
    if (r >= 1.0f) { i_eye = e; i_watch = w; i_up = q_ydir(qn); }
    else {
        Q4 q = q_slerp(pose_quat(i_eye, i_watch, i_up, 0.0f), qn, r);
        float d0 = vlen(vsub(i_watch, i_eye)), d1 = vlen(vsub(w, e));
        i_watch = vadd(i_watch, vmul(vsub(w, i_watch), r));
        i_eye = vadd(i_watch, vmul(q_zdir(q), d0 + r * (d1 - d0)));
        i_up = q_ydir(q);
    }
    { /* translateByRepulsion, then lookAtCenter: in a CameraRepulsiveArea the eye is pushed out and the view turned
       * back on the watch point (mIsRepulsionOff is never set) */
        V3 rep;
        if (camera_repulsion && camera_repulsion(i_eye, &rep)) {
            V3 z0 = vsub(i_eye, i_watch), z1 = vsub(vadd(i_eye, rep), i_watch);
            i_eye = vadd(i_eye, rep);
            if (!near_zero(z0) && !near_zero(z1)) { /* setRotate(front, targetDir) on the matrix: its up with it */
                z0 = vnorm(z0); z1 = vnorm(z1);
                V3 ax = vcross(z0, z1);
                float c = vdot(z0, z1);
                if (!near_zero(ax)) i_up = rot_axis(i_up, vnorm(ax), acosf(c > 1.0f ? 1.0f : c < -1.0f ? -1.0f : c));
            }
        }
    }
    /* CameraViewInterpolator::calcCollision (not while interpolating a switch, nor with collisionoff): a ball (radius
     * sqrt(sCollisionBallRadius 10000 + the near plane's half height^2 + half width^2 at sNearZ 100, 16:9), the
     * Camera_through faces passed) bound from last frame's eye along the move to this one's (calcBinder; none past
     * sCollisionThroughDistance 3400); when it meets the map the eye goes a quarter of the bound move from last
     * frame's, the view turned back on the watch point (its up kept square to it) */
    if (camera_map_bind && r >= 1.0f && !vi_coll_off && !near_zero(vsub(pe, i_watch))) {
        V3 diff = vsub(i_eye, pe), res;
        float nh = tanf(f_fovy * 0.5f * PI / 180.0f) * 100.0f, nw = nh * 16.0f / 9.0f;
        if (vlen(diff) < 3400.0f && camera_map_bind(pe, diff, sqrtf(10000.0f + nh * nh + nw * nw), &res)) {
            V3 np = vadd(pe, vmul(res, 0.25f)), f = vsub(i_watch, np);
            if (!near_zero(f)) {
                f = vnorm(f);
                i_eye = np;
                if (fabsf(vdot(i_up, f)) < 0.98f) i_up = vnorm(vcross(vcross(f, i_up), f)); /* ponytail: the up along
                                                       * the view keeps the old one (Petari falls back on rMtx's up) */
            }
        }
    }
    if (!smooth) { f_eye = i_eye; f_watch = i_watch; f_up = i_up; return; }
    Q4 qf = q_slerp(pose_quat(f_eye, f_watch, f_up, 0.0f), pose_quat(i_eye, i_watch, i_up, 0.0f), 0.3f);
    f_eye = vadd(vmul(f_eye, 0.7f), vmul(i_eye, 0.3f));
    f_up = q_ydir(qf);
    f_watch = vsub(f_eye, vmul(q_zdir(qf), vlen(vsub(i_watch, i_eye))));
}

static void blend_to(V3 e, V3 w, V3 u, float roll) /* (timer / camint)^2, then the 0.3 smoothing */
{
    float r = 1.0f;
    if (camint > 0 && timer < camint) { timer++; r = (float)timer / camint; r *= r; }
    view_interp(e, w, u, roll, r, 1);
}


static int shake_frame[7] = {25, 25, 25, 25, 25, 25, 25}; /* sSinglyMaxFrame 25: ended */
static float shake_off;
static struct { const void *who; float in, speed; int frame, on; } shake_inf[4]; /* NR_INFINITY_TASKS */

void camera_shake_infinity(const void *who, float intensity, float speed) /* MR::shakeCameraInfinity: CameraShaker::
                                                                           * shakeInfinity, a free task, 15 / speed */
{
    for (int i = 0; i < 4; i++)
        if (!shake_inf[i].on) {
            shake_inf[i].on = 1; shake_inf[i].who = who; shake_inf[i].in = intensity; shake_inf[i].speed = 15.0f / speed;
            shake_inf[i].frame = 0;
            return;
        }
}

void camera_shake_stop(const void *who) /* MR::stopShakingCamera: stopShakingInfinity */
{
    for (int i = 0; i < 4; i++)
        if (shake_inf[i].who == who) { shake_inf[i].on = 0; shake_inf[i].who = NULL; return; }
}

void camera_shake(int power) { if (shake_frame[power] >= 25) shake_frame[power] = 0; }

float camera_shake_y(void) { return shake_off; }

static void shake_update(void) /* CameraShaker::movement: CameraShakeTask::movement, CameraShakePatternSingly::update */
{
    static const float intensity[7] = {0.08f, 0.2f, 0.5f, 1.0f, 3.0f, 6.0f, 9.0f};
    float y = 0.0f;
    for (int i = 0; i < 7; i++) {
        if (shake_frame[i] >= 25) continue;
        int left = 25 - ++shake_frame[i]; /* at 25 the task ends: no offset */
        if (left > 0)
            y += intensity[i] * sinf(3.1415927f * 4.0f * left / 25) * sinf(3.1415927f * 0.5f * left / 25);
    }
    for (int i = 0; i < 4; i++) { /* updateInfinityTask: CameraShakePatternVerticalSin, restarted at its end (delay 0) */
        if (!shake_inf[i].on || shake_inf[i].speed < 0.01f) continue;
        if (++shake_inf[i].frame >= shake_inf[i].speed) { shake_inf[i].frame = 0; continue; } /* isEnd: no offset */
        y += shake_inf[i].in * -sinf(2.0f * 3.1415927f * shake_inf[i].frame / shake_inf[i].speed);
    }
    shake_off = y * 30.0f / 456.0f;
}

static int start_cam = -1; /* tryStartPosCamera: its CAMS index while on */
void camera_start_pos(int zone, int id)
{
    start_cam = -1;
    for (int i = 0; i < ncams; i++)
        if (cams[i].kind == 's' && cams[i].zone == zone && cams[i].num == (unsigned)(id & 0xFFFF)) start_cam = i;
}
void camera_start_pos_end(void) { start_cam = -1; }
void camera_reset(void) { cur = -2; } /* CameraDirector::resetCameraMan: the camera made again at the target */
static void update(const CamTarget *t);
void camera_update(const CamTarget *t)
{
    update(t);
    in_left = in_right = in_reset = 0;
    sj_frame = sj_on ? (sj_frame < 20 ? sj_frame + 1 : 20) : (sj_frame > 0 ? sj_frame - 1 : 0);
}

/* CameraDirector::controlCameraSE: the pad's round / reset this frame, if the current camera allows it (CAMIN_*
 * bits: the sound to play); taken by the next camera_update */
int camera_input(int left, int right, int reset)
{
    if (ev_on || tk_on || cur < -1) return 0;
    const CamParam *p = param();
    int type = p->type == 255 ? CAM_XZ_PARA : p->type;
    int el = 0, er = 0, ereset = 0;
    if (type == CAM_FOLLOW || type == CAM_TOWER) { /* isUpsideDownByRoll (MR::isOppositeDirectionRadian(roll, -pi)): the
                                                    * round triggers change sides */
        float v = -PI + fmodf(p->roll + 3.0f * PI, 2.0f * PI);
        if (v < -PI / 2 || v > PI / 2) { int s = left; left = right; right = s; }
    }
    if (type == CAM_FOLLOW) { el = fl_valid_l; er = fl_valid_r; ereset = 1; }
    else if (type == CAM_TOWER) { el = tw_n > -tw_max; er = tw_n < tw_max; ereset = 1; }
    else if (type == CAM_XZ_PARA) el = er = ereset = p->num1 == 1;
    else if (type == CAM_TRIPOD_BOSS_JOINT) ereset = 1; /* isEnableToReset (no isEnableToRoundLeft / Right) */
    else if (type == CAM_WATER_FOLLOW || type == CAM_WATER_PLANET_BOSS) ereset = 1; /* isEnableToReset, no rounds */
    else if (type == CAM_INWARD_TOWER) ereset = 1; /* CameraInwardTower::isEnableToReset */
    int se = 0;
    if (left) { se |= el ? CAMIN_MOVE : CAMIN_NG; in_left = el; }
    if (right) { se |= er ? CAMIN_MOVE : CAMIN_NG; in_right = er; }
    if (reset) { se |= ereset ? CAMIN_RESET | CAMIN_MOVE : CAMIN_NG; in_reset = ereset; }
    if (type == CAM_TRIPOD_BOSS_JOINT) { in_left = left; in_right = right; } /* reads the triggers itself (the sound NG) */
    return se;
}

int camera_area_arg1(V3 p)
{
    for (int i = nareas - 1; i >= 0; i--)
        if (areas[i].shape != 3 && !(i < AREA_MAX ? area_off[i] : areas[i].off) && inside(&areas[i], p)) return areas[i].arg1;
    return 0;
}

static void update(const CamTarget *t)
{
    shake_update();
    for (int i = 0; i < nareas && i < AREA_MAX && camera_switch; i++) { /* CubeCameraArea::movement */
        const CamArea *c = &areas[i];
        if (area_off[i]) { if (c->sw_a >= 0 && camera_switch(c->zone, c->sw_a)) area_off[i] = 0; }
        else if (c->sw_b >= 0 && camera_switch(c->zone, c->sw_b)) area_off[i] = 1;
    }
    int a = -1;
    for (int i = nareas - 1; i >= 0; i--)
        if (!(i < AREA_MAX ? area_off[i] : areas[i].off) && inside(&areas[i], t->pos)) { a = i; break; }
    /* no area: CameraManGame::updateNormal's ground triangle, "g:<host>:<camera_id>:0" if MR::getCameraID(tri) < 0xFF,
       never taken in SMG1: all 1015 .pa files of the game hold camera_id 0xFF / 0xFFFFFFFF (NeoStarManFort 0x5F00),
       so GameCameraCreator registers no "g:" chunk and the bcams' "g:" rows ("g:tripodplanet:Ice1:0", not "%s:%d:%d")
       are unreachable. So: keep the current camera, the default one at first */
    int want = start_cam >= 0 ? start_cam : a >= 0 && areas[a].cam != 0xFFFF ? areas[a].cam : (cur == -2 || cur == -3 ? -1 : cur);
    V3 move = vsub(t->pos, last_target);
    last_target = t->pos;
    if (pr_on) { /* (its fovy as any camera's: 0.1 a frame) */
        blend_to(pr_eye, pr_watch, pr_up, 0.0f); type_eye = pr_eye; type_up = pr_up; fresh = 0;
        f_fovy = 0.9f * f_fovy + 0.1f * pr_fovy;
        return;
    }
    if (tk_on) {
        V3 e, w, u;
        if (talk_pose(t, &e, &w, &u)) { type_eye = e; type_up = u; fresh = 0; }
        else { e = i_eye; w = i_watch; u = i_up; }
        blend_to(e, w, u, 0.0f);
        return;
    }
    if (ev_on) { /* MultiEventCamera::update: the next one after its evfrm frames; endForceAtLanding */
        if (ev_ending && !t->jumping && !t->flying) { ev_on = 0; cur = -3; }
        else {
            const CamParam *p = ev_cam();
            if (p->evfrm >= 0 && ev_t >= p->evfrm && ev_i < ev_n - 1) {
                ev_i++; ev_t = 0;
                timer = 0; camint = cams[ev_first + ev_i].camint; fresh = 1;
                type_eye = f_eye; type_watch = f_watch; type_up = pose_up;
            }
            ev_t++;
            CamTarget et = *t;
            if (!ev_player) { et.pos = ev_pos; et.up = ev_up; et.front = ev_front; }
            et.flying = 0;
            V3 e, w, u;
            zone_pose(ev_cam(), &et, move, &e, &w, &u);
            fresh = 0;
            type_eye = e; type_up = u;
            blend_to(e, w, u, ev_cam()->roll); /* CameraManEvent::applyParameter: setRoll */
            return;
        }
    }
    if (want != cur) { /* CameraManGame.cpp:250-285: reset the new camera from the current pose, blend camint */
        int first = cur == -2;
        cur = want;
        timer = 0;
        camint = first ? 0 : back_camint >= 0 ? back_camint : param()->camint;
        back_camint = -1;
        fresh = 1;
#if defined(BENCH) || defined(CAMWALK_TEST)
        printf("camera %d %s\n", cur, camera_type_name());
#endif
        if (first) {
            V3 e, w, u;
            type_eye = vadd(t->pos, vadd(vmul(t->up, 600.0f), vmul(t->front, -1200.0f)));
            type_up = t->up;
            type_watch = t->pos;
            zone_pose(param(), t, move, &e, &w, &u);
            i_up = u;
            view_interp(e, w, u, param()->roll, 1.0f, 0);
            type_eye = e; type_up = u;
        } else {
            type_eye = f_eye; type_watch = f_watch;
            type_up = pose_up;
        }
    }
    const CamParam *p = param();
    V3 e, w, u;
    zone_pose(p, t, move, &e, &w, &u);
    fresh = 0;
    type_eye = e;
    type_up = u;
    /* CameraViewInterpolator.cpp:275-327, on positions: r = (timer / camint)^2 */
    float r = 1.0f;
    if (camint > 0 && timer < camint) { timer++; r = (float)timer / camint; r *= r; }
    float fovy = p->flags & 2 ? p->fovy : 45.0f;
    vi_coll_off = (p->flags & 16) != 0;
    view_interp(e, w, u, p->roll, r, !(p->flags & 8)); /* CameraManGame::applyParameter: setRoll(mExParam.mRoll) */
    man_roll = p->roll;
    if (p->flags & 8) { f_fovy = fovy; return; } /* antibluroff */
    f_fovy = 0.9f * f_fovy + 0.1f * fovy; /* CameraViewInterpolator.cpp:214-241: 0.1 for fovy */
}

/* CameraSubjective (MarioFpView's first-person view): 120 up from Mario's feet, his frame turned by the stick (sPadStickPlay
 * 0.3; the angles' speeds fade 0.9 a frame, gain a tenth of the stick, x 3: pitch -45..90, yaw -80..80 degrees), the
 * watch point 200 ahead; CameraDirector::calcSubjective blends it in and out over sSubjectiveInterpolateFrame 20
 * (half a cosine). ponytail: one blend for position and turn (Petari starts the turn 10 frames later) */
static V3 sj_pos, sj_x, sj_y, sj_z;
static float sj_ax, sj_ay, sj_vx, sj_vy, sj_sx, sj_sy;
void camera_fp(int on, V3 pos, V3 up, V3 front, int at_once)
{
    if (on && !sj_on) { /* CameraSubjective::reset */
        sj_pos = vadd(pos, vmul(up, 120.0f));
        sj_y = up; sj_z = front; sj_x = vnorm(vcross(up, front));
        sj_ax = sj_ay = sj_vx = sj_vy = 0.0f;
    }
    sj_on = on;
    if (!on && at_once) sj_frame = 0;
}
void camera_fp_look(float sx, float sy) { sj_sx = sx; sj_sy = sy; }
static float stick_play(float v) { return v < -0.3f ? clampf((v + 0.3f) / 0.7f, -1, 1) : v > 0.3f ? clampf((v - 0.3f) / 0.7f, -1, 1) : 0.0f; }
static void fp_calc(V3 *eye, V3 *watch, V3 *up)
{
    float ax = -stick_play(sj_sy), ay = -stick_play(sj_sx); /* the stick up looks up, right looks right */
    sj_ax = clampf(sj_ax + sj_vx * 3.0f, -45.0f, 90.0f);
    sj_ay = clampf(sj_ay + sj_vy * 3.0f, -80.0f, 80.0f);
    sj_vx = clampf(sj_vx * 0.9f + ax / 10.0f, -1.0f, 2.0f);
    sj_vy = clampf(sj_vy * 0.9f + ay / 10.0f, -1.0f, 2.0f);
    float a = sj_ax * PI / 180.0f, b = sj_ay * PI / 180.0f;
    V3 z = v3(cosf(a) * sinf(b), -sinf(a), cosf(a) * cosf(b)), y = v3(sinf(a) * sinf(b), cosf(a), sinf(a) * cosf(b));
    V3 zw = vadd(vadd(vmul(sj_x, z.x), vmul(sj_y, z.y)), vmul(sj_z, z.z));
    V3 yw = vadd(vadd(vmul(sj_x, y.x), vmul(sj_y, y.y)), vmul(sj_z, y.z));
    *eye = sj_pos; *watch = vadd(sj_pos, vmul(zw, 200.0f)); *up = vnorm(yw);
}

static int ovr;
static V3 o_eye, o_watch, o_up;
static float o_fovy;
void camera_set_override(int on, V3 eye, V3 watch, V3 up, float fovy)
{
    ovr = on; o_eye = eye; o_watch = watch; o_up = up; o_fovy = fovy;
    if (!on) return;
    f_eye = eye; f_watch = watch; f_up = up; f_fovy = fovy; /* the follow camera starts from there afterwards */
}
/* endAnimCamera(frame): from the anim camera's last pose back to the game camera (reset from it) over frame (its event
 * has no chunk: sendFinishInterpolateFrame takes the frame, -1 sDefaultBlendFrame 60) */
void camera_override_end(int frame)
{
    if (!ovr) return;
    ovr = 0;
    i_eye = f_eye = o_eye; i_watch = f_watch = o_watch; i_up = f_up = o_up; f_fovy = o_fovy;
    cur = -3; back_camint = frame >= 0 ? frame : 60;
    printf("camera: anim end, back over %d\n", back_camint);
}

void camera_pose(V3 *eye, V3 *watch, V3 *up, float *fovy)
{
    if (ovr) { *eye = o_eye; *watch = o_watch; *up = o_up; *fovy = o_fovy; return; }
    *eye = f_eye; *watch = f_watch; *up = f_up; *fovy = f_fovy;
    if (sj_frame > 0) {
        static V3 se, sw, su;
        static int calced = -1;
        if (calced != sj_frame || sj_on) { fp_calc(&se, &sw, &su); calced = sj_frame; }
        float r = 0.5f - 0.5f * cosf(PI * sj_frame / 20.0f);
        *eye = vadd(f_eye, vmul(vsub(se, f_eye), r));
        *watch = vadd(f_watch, vmul(vsub(sw, f_watch), r));
        *up = vnorm(vadd(f_up, vmul(vsub(su, f_up), r)));
    }
}

int camera_current(void) { return cur < ncams ? cur : -1; }
int camera_game_current(void) { return !ovr && !ev_on && !tk_on && !pr_on; } /* getCurrentCameraMan() == mCameraManGame */

const char *camera_type_name(void)
{
    static const char *n[] = {"XZ PARA", "TOWER", "FOLLOW", "WONDER PLANET", "EYEPOS FIX", "POINT FIX",
                              "EYEPOS FIX THERE", "CHARMED FIX", "TOWER POS", "FRONT AND BACK", "TRUNDLE", "CUBE PLANET", "OBJ PARALLEL",
                              "RAIL FOLLOW", "INWARD SPHERE", "TRIPOD BOSS JOINT", "TRIPOD PLANET", "CHARMED TRIPOD BOSS",
                              "WATER FOLLOW", "WATER PLANET", "WATER PLANET BOSS", "INWARD TOWER", "GROUND", "INNER CYLINDER",
                              "RAIL WATCH", "MEDIAN PLANET", "CHARMED VECREG", "CHARMED VECREG TOWER", "2D SLIDE",
                              "RACE FOLLOW", "MTXREG PARALLEL", "MEDIAN TOWER", "TWISTED PASSAGE", "FOO FIGHTER",
                              "FOO FIGHTER PLANET", "SPIRAL DEMO"};
    const CamParam *p = param();
    return p->type < sizeof n / sizeof *n ? n[p->type] : "OTHER";
}
