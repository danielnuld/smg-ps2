/* camera_area_at: shapes, rotation, last match wins. */
#include <assert.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "../src/camera.h"

/* a hollow sphere of radius SP_R at the origin, its gravity out to the shell (the map's faces inside it) */
#define SP_R 1500.0f
static int sp_gravity(V3 p, V3 *g) { float l = vlen(p); *g = l > 0 ? vmul(p, 1.0f / l) : v3(0, 0, 0); return l > 0; }
static int sp_poly(V3 a, V3 d, V3 *hp)
{
    float A = vdot(d, d), B = 2 * vdot(a, d), C = vdot(a, a) - SP_R * SP_R, D = B * B - 4 * A * C;
    if (A <= 0 || D < 0) return 0;
    float t = (-B + sqrtf(D)) / (2 * A); /* leaving the inside: the face met from its front */
    if (t < 0 || t > 1 || vdot(vadd(a, vmul(d, t)), d) <= 0) return 0;
    *hp = vadd(a, vmul(d, t));
    return 1;
}
static int no_map(V3 a, V3 b) { (void)a; (void)b; return 0; }
static int sp_ball(V3 c, float r, V3 *n, float *depth, int max)
{
    float l = vlen(c);
    if (max < 1 || l + r <= SP_R || l <= 0) return 0;
    *n = vmul(c, -1.0f / l); *depth = l + r - SP_R;
    return 1;
}
/* TripodBoss joint 5: turned 90 degrees about X (its Y the world's Z), at the origin; no other joint */
static int tb_joint(int id, float *m)
{
    static const float r[16] = {1, 0, 0, 0, 0, 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1};
    if (id != 5) return 0;
    memcpy(m, r, sizeof r);
    return 1;
}
static int near_v(V3 a, V3 b, float tol) { return vlen(vsub(a, b)) < tol; }
/* one camera (flags 12: the watch offsets at once, no smoothing) over an area covering everything, n frames at t */
static void cam_run(CamParam *c, CamTarget *t, int init, int n, V3 *e, V3 *w, V3 *u)
{
    static CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
    float fov;
    if (init) { camera_reset(); camera_init(c, 1, &all, 1, NULL, t); }
    for (int f = 0; f < n; f++) camera_update(t);
    camera_pose(e, w, u, &fov);
}

/* a "Camera" rail along X, a register vector at (0, 0, 3000), a matrix register turned 90 degrees about Y, gravity -Y */
#define PI_2 1.5707963f
static const float fk_pts[9] = {-5000, 0, 0, 0, 0, 0, 5000, 0, 0};
static const float *fk_rail(int zone, int id, int *n, int *closed) { (void)zone; *n = 3; *closed = 0; return id == 0 ? fk_pts : NULL; }
static int fk_vecreg(unsigned reg, V3 *v) { (void)reg; *v = v3(0, 0, 3000); return 1; }
static int fk_braking(void) { return 1; }
static int fk_mtxreg(unsigned reg, float m[16])
{
    static const float r[16] = {0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1};
    (void)reg; memcpy(m, r, sizeof r);
    return 1;
}
static int fk_gravity(V3 p, V3 *g) { (void)p; *g = v3(0, -1, 0); return 1; }

static V3 fake_ground_at;
static V3 fake_ground(void) { return fake_ground_at; }
static int fake_reg(unsigned h, V3 *v) /* one register vector, "reg-0" at (0, 0, 2000) */
{
    if (h != camera_class_hash("reg-0")) return 0;
    *v = v3(0, 0, 2000);
    return 1;
}
static const float *line_rail(int zone, int id, int *n, int *closed) /* a rail from the origin 10000 along X */
{
    static const float r[6] = {0, 0, 0, 10000, 0, 0};
    (void)zone; (void)id;
    *n = 2; *closed = 0;
    return r;
}

int main(void)
{
    CamArea a[3] = {
        {0, 1, 0, {0, 0, 0}, {0, 0, 0}, {2, 2, 2}},      /* box: |x|, |y|, |z| < 1000 */
        {1, 1, 1, {0, 0, 0}, {0, 0, 90}, {1, 4, 1}},     /* cylinder rotated 90 about Z: axis -X, 0..2000 long, r 500 */
        {2, 1, 2, {5000, 0, 0}, {0, 0, 0}, {1, 1, 1}},   /* sphere r 500 at x 5000 */
    };
    assert(camera_area_at(a, 3, v3(900, 0, 0)) == 0);
    assert(camera_area_at(a, 3, v3(-900, 0, 0)) == 1);   /* inside both: the last one wins */
    assert(camera_area_at(a, 3, v3(-1500, 100, 0)) == 1);
    assert(camera_area_at(a, 3, v3(1500, 0, 0)) == -1);
    assert(camera_area_at(a, 3, v3(5300, 0, 300)) == 2);
    assert(camera_area_at(a, 3, v3(0, 0, 0)) == 1);       /* cylinder base on the origin: h = 0 is inside */
    /* every ported camera type, active through one area covering everything, with Mario walking a circle: the pose
     * stays finite, the eye apart from the watch point once settled (the 0.3 smoothing lags) and the up unit */
    for (int type = 0; type <= CAM_CUBE_PLANET; type++) {
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = type; c.dist = 1200; c.angle_a = 0.3f; c.angle_b = 0.2f; c.fovy = 45; c.camint = 30; c.vpanuse = 1;
        c.wpoint[0] = 0; c.wpoint[1] = 0; c.wpoint[2] = 2000;
        c.axis[0] = 0.2f; c.axis[1] = 1; c.axis[2] = 0; c.up[0] = 1500; c.up[1] = 1; c.woffset[1] = 100;
        c.vpanaxis[1] = 1; c.uplay = 300; c.lplay = 800;
        if (type == CAM_CHARMED_FIX) { c.axis[0] = 0; c.axis[1] = 3000; c.axis[2] = 0; c.up[0] = 0; c.up[1] = 1;
                                       c.wpoint[2] = -800; }
        CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(1000, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        camera_init(&c, 1, &all, 1, NULL, &t);
        for (int f = 0; f < 240; f++) {
            float a = f * 0.02f;
            t.pos = v3(1000 * cosf(a), 50 * sinf(3 * a), 1000 * sinf(a));
            t.front = v3(-sinf(a), 0, cosf(a));
            t.jumping = (f / 40) & 1;
            camera_update(&t);
            V3 e, w, u;
            float fov;
            camera_pose(&e, &w, &u, &fov);
            float d = vlen(vsub(e, w));
            if (!(isfinite(e.x) && isfinite(e.y) && isfinite(e.z) && isfinite(w.x) && (f < 30 || d > 100.0f) && fabsf(vlen(u) - 1) < 0.01f)) {
                printf("camera type %d (%s) frame %d: eye %g %g %g watch %g %g %g up len %g\n", type,
                       camera_type_name(), f, e.x, e.y, e.z, w.x, w.y, w.z, vlen(u));
                return 1;
            }
        }
    }
    { /* a shake: 24 frames of offsets (CameraShakePatternSingly), none at the 25th; not restarted while it runs */
        CamTarget t = {v3(1000, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        float most = 0;
        camera_shake(SHAKE_NORMAL);
        for (int f = 1; f <= 25; f++) {
            if (f == 10) camera_shake(SHAKE_NORMAL);
            camera_update(&t);
            most = fmaxf(most, fabsf(camera_shake_y()));
            assert(f < 25 || camera_shake_y() == 0.0f);
        }
        assert(most > 0.03f && most < 30.0f / 456.0f);
        camera_update(&t);
        assert(camera_shake_y() == 0.0f);
    }
    { /* CAM_INWARD_SPHERE (HeavensDoorInsideZone's c:003c: angleA 1400, dist 1400, angleB 300) inside a hollow sphere of
       * radius R with gravity out to its shell: Mario walks half round its inside; the eye stays inside, off the shell,
       * near him */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = CAM_INWARD_SPHERE; c.dist = 1400; c.angle_a = 1400; c.angle_b = 300; c.camint = 120; c.fovy = 45;
        camera_gravity = sp_gravity; camera_map_poly = sp_poly; camera_map_ball = sp_ball;
        CamArea all = {2, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(0, SP_R, 0), v3(0, 0, 1), v3(0, -1, 0), 0};
        camera_init(&c, 1, &all, 1, NULL, &t);
        for (int f = 0; f < 600; f++) {
            float a = fminf(f * 15.0f / SP_R, 3.1f);
            t.pos = v3(0, SP_R * cosf(a), SP_R * sinf(a));
            t.up = vmul(t.pos, -1.0f / SP_R);
            t.front = v3(0, -sinf(a), cosf(a));
            camera_update(&t);
            V3 e, w, u;
            float fov;
            camera_pose(&e, &w, &u, &fov);
            if (f > 120 && !(vlen(e) < SP_R - 100 && vlen(vsub(e, t.pos)) < 2500 && fabsf(vlen(u) - 1) < 0.01f)) {
                printf("inward sphere frame %d: eye %g %g %g (r %g) mario %g %g %g\n", f, e.x, e.y, e.z, vlen(e),
                       t.pos.x, t.pos.y, t.pos.z);
                return 1;
            }
        }
        camera_gravity = NULL; camera_map_poly = NULL; camera_map_ball = NULL;
    }
    camera_tripod_joint = tb_joint;
    { /* CAM_TRIPOD_BOSS_JOINT: the eye polar(dist, angleB, angleA - 90 degrees) turned by the joint, the watch point
       * Mario + the axis turned by it, its Y the up; a round left: the round's radians added to the degrees; C held:
       * the round fades back */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = CAM_TRIPOD_BOSS_JOINT; c.dist = 1000; c.angle_a = 0.5f; c.angle_b = 0.3f; c.num1 = 5; c.flags = 12;
        c.axis[1] = 100; c.fovy = 45;
        CamTarget t = {v3(100, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        V3 e, w, u, R[3] = {v3(1, 0, 0), v3(0, 0, 1), v3(0, -1, 0)};
#define TB_R(v) vadd(vadd(vmul(R[0], (v).x), vmul(R[1], (v).y)), vmul(R[2], (v).z))
#define TB_P(yaw) v3(1000 * cosf(0.3f) * sinf(yaw), 1000 * sinf(0.3f), 1000 * cosf(0.3f) * cosf(yaw))
        cam_run(&c, &t, 1, 3, &e, &w, &u);
        /* (the view's up: the joint's Y square to the view) */
        assert(near_v(w, v3(100, 0, 100), 0.5f) && near_v(u, vnorm(vtangent(v3(0, 0, 1), vnorm(vsub(w, e)))), 1e-3f));
        assert(near_v(e, vadd(w, TB_R(TB_P(0.5f - 1.5707963f))), 0.5f));
        assert(camera_input(1, 0, 0) == CAMIN_NG && camera_input(0, 0, 1) == (CAMIN_RESET | CAMIN_MOVE));
        camera_input(1, 0, 0);
        cam_run(&c, &t, 0, 15, &e, &w, &u);
        assert(near_v(e, vadd(w, TB_R(TB_P(0.5f - 1.5707963f - 0.78539816f * 3.14159265f / 180.0f))), 0.5f));
        camera_reset_held = 1;
        cam_run(&c, &t, 0, 40, &e, &w, &u);
        camera_reset_held = 0;
        assert(near_v(e, vadd(w, TB_R(TB_P(0.5f - 1.5707963f))), 0.5f));
    }
    { /* CAM_TRIPOD_PLANET: Mario on top of a planet at the origin, the axis Z: the eye on the -Z side, angleA up */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = CAM_TRIPOD_PLANET; c.dist = 1500; c.angle_a = 0.3f; c.flags = 12; c.axis[2] = 2; c.fovy = 45;
        CamTarget t = {v3(0, 1000, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        V3 e, w, u;
        cam_run(&c, &t, 1, 3, &e, &w, &u);
        assert(near_v(w, t.pos, 0.5f));
        assert(near_v(e, vadd(t.pos, v3(0, 1500 * sinf(0.3f), -1500 * cosf(0.3f))), 0.5f));
        assert(near_v(u, v3(0, cosf(0.3f), sinf(0.3f)), 1e-3f));
    }
    { /* CAM_CHARMED_TRIPOD_BOSS: from joint 5 (its up the world's Z) to Mario on X: wpoint in (side Y, up Z, front X) */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = CAM_CHARMED_TRIPOD_BOSS; c.num1 = 5; c.up[1] = 1; c.wpoint[1] = 200; c.wpoint[2] = -800; c.flags = 12;
        c.fovy = 45;
        CamTarget t = {v3(1000, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        V3 e, w, u;
        cam_run(&c, &t, 1, 3, &e, &w, &u);
        assert(near_v(e, v3(200, 0, 200), 0.5f) && near_v(w, v3(1000, 0, 200), 0.5f) && near_v(u, v3(0, 0, 1), 1e-3f));
        c.axis[1] = 1.5707963f; /* a quarter turn about Y: the eye's front from the side */
        cam_run(&c, &t, 1, 3, &e, &w, &u);
        assert(near_v(e, v3(1000, -800, 200), 0.5f) && near_v(w, v3(1000, 0, 200), 0.5f));
    }
    camera_tripod_joint = NULL;
    { /* the water types, Mario swimming along +Z (gravity -Y, no map): WATER_FOLLOW turned by the reset (C) to his
       * side over 60 frames (then looking along his front); WATER_PLANET lifted to angleA, in its distances;
       * WATER_PLANET_BOSS as WATER_FOLLOW, its front pulled to 0.5 below level (Mario halfway between the dots, once he stops) */
        for (int type = CAM_WATER_FOLLOW; type <= CAM_WATER_PLANET_BOSS; type++) {
            static CamParam c;
            memset(&c, 0, sizeof c);
            c.type = type; c.fovy = 45;
            if (type == CAM_WATER_PLANET) { c.axis[0] = 500; c.axis[1] = 2000; c.angle_a = 0.785f; }
            else { c.axis[0] = 1200; c.axis[1] = 300; c.dist = 0.01f; }
            if (type == CAM_WATER_PLANET_BOSS) { c.num1 = 1; c.axis[2] = -500; c.up[0] = 500; c.up[1] = c.up[2] = 0.5f; }
            CamArea all = {2, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
            CamTarget t = {v3(0, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
            t.side = v3(1, 0, 0); t.map_line = no_map;
            camera_reset();
            camera_init(&c, 1, &all, 1, NULL, &t);
            V3 e, w, u;
            float fov;
            for (int f = 0; f < 600; f++) {
                if (f == 100 && type != CAM_WATER_PLANET) assert(camera_input(0, 0, 1) & CAMIN_RESET);
                if (f < 400) t.pos = v3(400 * sinf(f * 0.01f), 0, f * 8.0f);
                camera_update(&t);
                camera_pose(&e, &w, &u, &fov);
                float d = vlen(vsub(e, w));
                if (!(isfinite(e.x) && isfinite(e.y) && isfinite(e.z) && d > 250 && d < 2100 && fabsf(vlen(u) - 1) < 0.01f)) {
                    printf("%s frame %d: eye %g %g %g watch %g %g %g up len %g\n", camera_type_name(), f, e.x, e.y,
                           e.z, w.x, w.y, w.z, vlen(u));
                    return 1;
                }
            }
            V3 v = vnorm(vsub(w, e));
            printf("%s: view %g %g %g\n", camera_type_name(), v.x, v.y, v.z);
            if (type == CAM_WATER_PLANET) assert(-v.y > sinf(0.7f));          /* looking down at least ~angleA */
            else assert(vdot(vnorm(v3(v.x, 0, v.z)), t.front) > 0.9f); /* behind him */
            if (type == CAM_WATER_PLANET_BOSS) assert(fabsf(asinf(-v.y) - 0.5f) < 0.05f);
        }
    }
    /* the types of round 2 (RAIL_WATCH .. FOO_FIGHTER_PLANET) over a rail along X, a register vector at (0, 0, 3000)
     * and a register matrix turned 90 degrees about Y: Mario walking a circle, the pose stays finite and apart */
    camera_rail = fk_rail; camera_vecreg = fk_vecreg; camera_mtxreg = fk_mtxreg; camera_gravity = fk_gravity;
    for (int type = CAM_RAIL_WATCH; type <= CAM_SPIRAL_DEMO; type++) {
        if (type == CAM_MEDIAN_TOWER || type == CAM_TWISTED_PASSAGE) continue; /* their own tests below (mt/cam-tower) */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = type; c.dist = 1200; c.angle_a = 0.3f; c.angle_b = 0.2f; c.fovy = 45; c.camint = 30; c.woffset[1] = 100;
        c.axis[0] = 0.2f; c.axis[1] = 1; c.up[1] = 1; c.vpanaxis[1] = 1;
        if (type == CAM_RAIL_WATCH) c.axis[0] = 800;
        if (type == CAM_MEDIAN_PLANET) { c.axis[0] = 1500; c.axis[1] = 2500; c.axis[2] = 0.5f; c.dist = 800; c.wpoint[0] = 0.3f; }
        if (type == CAM_CHARMED_VECREG) { c.axis[0] = 0.5f; c.axis[1] = 0.6f; c.axis[2] = 0.4f; c.angle_a = 0.5f; c.angle_b = 0.02f; }
        if (type == CAM_CHARMED_VECREG_TOWER) c.num1 = 1;
        if (type == CAM_2D_SLIDE_) { c.axis[0] = 1; c.axis[1] = 0; }
        if (type == CAM_RACE_FOLLOW) { c.wpoint[0] = 800; c.wpoint[1] = 1300; c.wpoint[2] = 0.05f; c.angle_a = 10; }
        if (type == CAM_FOO_FIGHTER) { c.axis[0] = 1000; c.axis[1] = 300; c.dist = 0.03f; }
        if (type == CAM_FOO_FIGHTER_PLANET) { c.axis[0] = 500; c.axis[1] = 1600; c.angle_a = 0.5f; }
        CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(1000, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        camera_init(&c, 1, &all, 1, NULL, &t);
        for (int f = 0; f < 240; f++) {
            float a = f * 0.02f;
            t.pos = v3(1000 * cosf(a), 50 * sinf(3 * a), 1000 * sinf(a));
            t.front = v3(-sinf(a), 0, cosf(a));
            camera_update(&t);
            V3 e, w, u;
            float fov;
            camera_pose(&e, &w, &u, &fov);
            if (!(isfinite(e.x) && isfinite(e.y) && isfinite(e.z) && isfinite(w.x) && (f < 30 || vlen(vsub(e, w)) > 100.0f) &&
                  fabsf(vlen(u) - 1) < 0.01f)) {
                printf("camera type %d (%s) frame %d: eye %g %g %g watch %g %g %g up len %g\n", type, camera_type_name(),
                       f, e.x, e.y, e.z, w.x, w.y, w.z, vlen(u));
                return 1;
            }
        }
    }
    /* isPlayerNeedBrakingCamera (Mario's _1C._9) held: both FOO_FIGHTER types slerp 0.05 a frame to the target's
     * (side, -front, up), so after 300 frames with Mario still the view is his up and the camera's up his back (the
     * planet one: goRoundBehind against its pitch easing each frame, short of it but looking up) */
    camera_braking = fk_braking;
    for (int type = CAM_FOO_FIGHTER; type <= CAM_FOO_FIGHTER_PLANET; type++) {
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = type; c.fovy = 45; c.angle_a = 0.3f; c.up[1] = 1;
        if (type == CAM_FOO_FIGHTER) { c.axis[0] = 1000; c.axis[1] = 300; c.dist = 0.03f; }
        else { c.axis[0] = 500; c.axis[1] = 1600; c.angle_a = 0.5f; }
        CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(1000, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        camera_init(&c, 1, &all, 1, NULL, &t);
        V3 e, w, u;
        float fov;
        for (int f = 0; f < 300; f++) { camera_update(&t); camera_pose(&e, &w, &u, &fov); }
        V3 v = vnorm(vsub(w, e));
        printf("%s braking: view %g %g %g up %g %g %g\n", camera_type_name(), v.x, v.y, v.z, u.x, u.y, u.z);
        if (type == CAM_FOO_FIGHTER) assert(vdot(v, t.up) > 0.99f && vdot(u, t.front) < -0.99f);
        else assert(vdot(v, t.up) > 0.3f); /* the pitch eased to angleA (from above) holds it short: looking up */
    }
    camera_braking = NULL;
    { /* exact poses, no blend nor smoothing (camint 0, antibluroff, lofserpoff), Mario still */
        static CamParam c;
        CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(500, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        V3 e, w, u;
        float fov;
#define POSE(ty, ...) do { memset(&c, 0, sizeof c); c.type = ty; c.flags = 8 | 4; c.fovy = 45; __VA_ARGS__; \
                           camera_init(&c, 1, &all, 1, NULL, &t); camera_update(&t); camera_pose(&e, &w, &u, &fov); } while (0)
#define NEAR(a, X, Y, Z) (fabsf((a).x - (X)) < 1 && fabsf((a).y - (Y)) < 1 && fabsf((a).z - (Z)) < 1)
        /* 2D slide along X, up Y: front X x Y = Z; the watch point Mario's along the axis, the eye dist along the front */
        POSE(CAM_2D_SLIDE_, c.axis[0] = 1; c.up[1] = 1; c.dist = 2000);
        assert(NEAR(w, 500, 0, 0) && NEAR(e, 500, 0, 2000) && NEAR(u, 0, 1, 0));
        /* the register matrix 90 degrees about Y (its Z the world's X): yaw pi / 2, pitch 0: the eye dist along its Z */
        POSE(CAM_MTXREG_PARALLEL, c.dist = 1000; c.angle_a = PI_2);
        assert(NEAR(w, 500, 0, 0) && NEAR(e, 1500, 0, 0));
        /* the register at (0, 0, 3000): the eye beyond Mario on its line from the register, no yaw nor pitch */
        POSE(CAM_CHARMED_VECREG, c.dist = 1000; c.angle_b = 1);
        V3 dir = vnorm(v3(500, 0, -3000));
        assert(NEAR(w, 500, 0, 0) && NEAR(e, 500 + 1000 * dir.x, 0, 1000 * dir.z));
        /* the rail along X, direction +1, looking 1000 ahead: the eye dist behind on it */
        POSE(CAM_RAIL_WATCH, c.num2 = 1; c.axis[0] = 1000; c.dist = 1000);
        assert(NEAR(w, 500, 0, 0) && NEAR(e, -500, 0, 0) && NEAR(u, 0, 1, 0));
        /* the spiral demo from angle 0 to pi / 2 over frames 0..60 (linear), 100 up, 1000 out: first in front of him
         * (his front Z; the init's pose ran timer 0, so a 60th of the turn in), at the end on his side (Y x Z = X);
         * its up his turned as the horizontal way to the eye is to it (leaning away from the eye) */
        POSE(CAM_SPIRAL_DEMO, c.num1 = 60 << 16; c.wpoint[1] = 100; c.wpoint[2] = 1000; c.axis[0] = PI_2; c.axis[1] = 100;
             c.axis[2] = 1000);
        float a1 = PI_2 / 60;
        assert(NEAR(w, 500, 0, 0) && NEAR(e, 500 + 1000 * sinf(a1), 100, 1000 * cosf(a1)) && u.z < -0.09f && u.y > 0.99f);
        for (int f = 0; f < 70; f++) camera_update(&t);
        camera_pose(&e, &w, &u, &fov);
        printf("SPIRAL DEMO end: eye %g %g %g up %g %g %g\n", e.x, e.y, e.z, u.x, u.y, u.z);
        assert(NEAR(w, 500, 0, 0) && NEAR(e, 1500, 100, 0) && u.x < -0.09f && u.y > 0.99f);
    }
    camera_rail = NULL; camera_vecreg = NULL; camera_mtxreg = NULL; camera_gravity = NULL;
    { /* CAM_INWARD_TOWER (AstroGalaxy's c:000a: dist 1310, angleA 0.672, angleB 0.254, axis Y): Mario walks round the
       * inside of a tower of radius 3000; the eye stays inside him (nearer the axis), its yaw off his out line within
       * angleA; the pad's reset brings it back to 0 */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = CAM_INWARD_TOWER; c.dist = 1310; c.angle_a = 0.672f; c.angle_b = 0.254f; c.axis[1] = 1; c.camint = 0;
        c.fovy = 45; c.vpanuse = 1; c.vpanaxis[1] = 1; c.uplay = 300; c.lplay = 800; c.upper = 0.3f; c.lower = 0.1f;
        CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(3000, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        camera_reset();
        camera_init(&c, 1, &all, 1, NULL, &t);
        for (int f = 0; f < 400; f++) {
            float a = (f < 290 ? f : 290) * 0.004f; /* he stops at 290: no move, no yaw change */
            t.pos = v3(3000 * cosf(a), 0, 3000 * sinf(a));
            t.front = v3(-sinf(a), 0, cosf(a));
            if (f == 300) camera_input(0, 0, 1);
            camera_update(&t);
            V3 e, w, u;
            float fov;
            camera_pose(&e, &w, &u, &fov);
            float re = sqrtf(e.x * e.x + e.z * e.z);
            V3 out = vmul(t.pos, 1.0f / 3000), toe = vnorm(vtangent(vsub(t.pos, e), v3(0, 1, 0)));
            float off = acosf(fminf(1.0f, vdot(out, toe)));
            if (f > 60 && !(re < 3000 - 600 && off < 0.672f + 0.05f && fabsf(vlen(u) - 1) < 0.01f)) {
                printf("inward tower frame %d: eye %g %g %g (r %g) off %g\n", f, e.x, e.y, e.z, re, off);
                return 1;
            }
            if (f == 250 && off < 0.2f) { printf("inward tower: no yaw while walking round (%g)\n", off); return 1; }
            if (f == 399 && off > 0.2f) { printf("inward tower: reset left yaw %g\n", off); return 1; }
        }
    }
    { /* CAM_GROUND (PhantomGalaxy's: dist 1700, angles 0, up Y): Mario walks and jumps 300 over flat ground y 0; the
       * watch point stays on the ground's height (+ woffset 100), the eye dist along +Z from it */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = CAM_GROUND; c.dist = 1700; c.up[1] = 1; c.woffset[1] = 100; c.camint = 0; c.fovy = 45;
        CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(0, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        camera_ground = fake_ground;
        camera_reset(); /* a camera change (the same CAMS index as the last test's): its reset */
        camera_init(&c, 1, &all, 1, NULL, &t);
        for (int f = 0; f < 200; f++) {
            t.pos = v3(f * 5.0f, f >= 100 && f < 140 ? 300.0f : 0.0f, 0);
            fake_ground_at = v3(t.pos.x, 0, 0);
            camera_update(&t);
            V3 e, w, u;
            float fov;
            camera_pose(&e, &w, &u, &fov);
            if (f > 30 && !(fabsf(w.y - 100) < 20 && fabsf(e.z - w.z - 1700) < 30 && fabsf(e.y - w.y) < 30)) {
                printf("ground frame %d: eye %g %g %g watch %g %g %g\n", f, e.x, e.y, e.z, w.x, w.y, w.z);
                return 1;
            }
        }
        camera_ground = NULL;
    }
    { /* CAM_INNER_CYLINDER (HeavenlyBeachGalaxy's c:0385: dist 3000, angleA 0.796, axis -X, up.x 1): Mario walks round
       * the inside of a tube of radius 2000 along X, his up inward; once its watch height has settled the eye stays
       * dist from the watch point, which stays near him */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = CAM_INNER_CYLINDER; c.dist = 3000; c.angle_a = 0.796f; c.axis[0] = -1; c.up[0] = 1; c.woffset[1] = 100;
        c.camint = 0; c.fovy = 45;
        CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(0, -2000, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        camera_ground = fake_ground;
        camera_reset();
        camera_init(&c, 1, &all, 1, NULL, &t);
        for (int f = 0; f < 300; f++) {
            float a = f * 0.005f;
            t.pos = v3(f * 3.0f, -2000 * cosf(a), 2000 * sinf(a));
            t.up = vmul(vnorm(v3(0, t.pos.y, t.pos.z)), -1.0f);
            t.front = v3(0, sinf(a), cosf(a));
            fake_ground_at = t.pos;
            camera_update(&t);
            V3 e, w, u;
            float fov;
            camera_pose(&e, &w, &u, &fov);
            if (f > 150 && !(fabsf(vlen(vsub(e, w)) - 3000) < 100 && vlen(vsub(w, t.pos)) < 400 && fabsf(vlen(u) - 1) < 0.01f)) {
                printf("inner cylinder frame %d: eye %g %g %g watch %g %g %g mario %g %g %g\n", f, e.x, e.y, e.z, w.x, w.y,
                       w.z, t.pos.x, t.pos.y, t.pos.z);
                return 1;
            }
        }
        camera_ground = NULL;
    }
    { /* CAM_TWISTED_PASSAGE (TeresaHouseZone's c:0579: axis.x 800, axis.y 1000): a straight rail along X, Mario walks
       * along it away from the camera man's eye; the eye stays on the rail 800..1000 behind him */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = CAM_TWISTED_PASSAGE; c.num1 = 0; c.axis[0] = 800; c.axis[1] = 1000; c.woffset[1] = 100; c.camint = 0;
        c.fovy = 45;
        camera_rail = line_rail;
        CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(3000, 0, 300), v3(1, 0, 0), v3(0, 1, 0), 0};
        camera_reset();
        camera_init(&c, 1, &all, 1, NULL, &t);
        for (int f = 0; f < 300; f++) {
            t.pos = v3(3000 + f * 15.0f, 0, 300);
            camera_update(&t);
            V3 e, w, u;
            float fov;
            camera_pose(&e, &w, &u, &fov);
            float back = t.pos.x - e.x;
            if (f > 60 && !(back > 780 && back < 1060 /* (the 0.3 smoothing lags 35 at 15 a frame) */ && fabsf(e.y) < 5 && fabsf(e.z) < 5 && fabsf(vlen(u) - 1) < 0.01f)) {
                printf("twisted passage frame %d: eye %g %g %g mario x %g\n", f, e.x, e.y, e.z, t.pos.x);
                return 1;
            }
        }
        camera_rail = NULL;
    }
    { /* CAM_MEDIAN_TOWER (DandelionHillZone's c:0005: angleA -0.899, axis Y, up 2800 / 0 / 0.5, "ドドリュウ-0"): the
       * register vector at (0, 0, 2000), Mario walks round the axis at 1500; the eye stays at least dist from the
       * watch point, half way between them */
        static CamParam c;
        memset(&c, 0, sizeof c);
        c.type = CAM_MEDIAN_TOWER; c.angle_a = -0.899f; c.axis[1] = 1; c.up[0] = 2800; c.up[2] = 0.5f;
        c.reg = camera_class_hash("reg-0"); c.camint = 0; c.fovy = 45;
        camera_vecreg = fake_reg;
        CamArea all = {0, 0, 0, {0, 0, 0}, {0, 0, 0}, {100, 100, 100}};
        CamTarget t = {v3(1500, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
        camera_reset();
        camera_init(&c, 1, &all, 1, NULL, &t);
        for (int f = 0; f < 300; f++) {
            float a = f * 0.004f;
            t.pos = v3(1500 * cosf(a), 0, 1500 * sinf(a));
            camera_update(&t);
            V3 e, w, u;
            float fov;
            camera_pose(&e, &w, &u, &fov);
            V3 mid = vmul(vadd(t.pos, v3(0, 0, 2000)), 0.5f);
            if (!(isfinite(e.x) && isfinite(e.y) && isfinite(e.z)) ||
                (f > 60 && !(vlen(vsub(e, w)) > 2700 && vlen(vsub(w, mid)) < 200 && fabsf(vlen(u) - 1) < 0.01f))) {
                printf("median tower frame %d: eye %g %g %g watch %g %g %g\n", f, e.x, e.y, e.z, w.x, w.y, w.z);
                return 1;
            }
        }
        camera_vecreg = NULL;
    }
    printf("test_camera ok\n");
    return 0;
}
