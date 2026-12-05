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
    printf("test_camera ok\n");
    return 0;
}
