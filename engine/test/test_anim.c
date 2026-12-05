/* anim.c against tools/skin.py: Mario's draw matrices for the player's clips (fixture from tools/anim_fixture.py),
 * evaluated from the blob's zlib clips. */
// SRCS: ../src/blob.c ../src/mem.c -Ifake -lz
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/anim.h"
#include "../src/render.h"

int seq_start_id(int *zone) { (void)zone; return -1; } /* blob.c scene_start: the default start */

/* render.c's matrix helpers (that file needs ps2sdk) */
void mat_identity(float m[16])
{
    memset(m, 0, 64);
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}
void mat_mul(float out[16], const float a[16], const float b[16])
{
    float r[16];
    for (int c = 0; c < 4; c++)
        for (int rr = 0; rr < 4; rr++)
            r[c * 4 + rr] = a[0 * 4 + rr] * b[c * 4 + 0] + a[1 * 4 + rr] * b[c * 4 + 1] +
                            a[2 * 4 + rr] * b[c * 4 + 2] + a[3 * 4 + rr] * b[c * 4 + 3];
    memcpy(out, r, 64);
}
void mat_translate_rot_scale(float m[16], const float pos[3], const float rot[3], const float scale[3])
{
    const float d = 3.14159265f / 180.0f;
    float cx = cosf(rot[0] * d), sx = sinf(rot[0] * d), cy = cosf(rot[1] * d), sy = sinf(rot[1] * d);
    float cz = cosf(rot[2] * d), sz = sinf(rot[2] * d);
    mat_identity(m);
    m[0] = cz * cy * scale[0]; m[1] = sz * cy * scale[0]; m[2] = -sy * scale[0];
    m[4] = (cz * sy * sx - sz * cx) * scale[1]; m[5] = (sz * sy * sx + cz * cx) * scale[1]; m[6] = cy * sx * scale[1];
    m[8] = (cz * sy * cx + sz * sx) * scale[2]; m[9] = (sz * sy * cx - cz * sx) * scale[2]; m[10] = cy * cx * scale[2];
    m[12] = pos[0]; m[13] = pos[1]; m[14] = pos[2];
}

static unsigned char *load(const char *path, long *n)
{
    FILE *f = fopen(path, "rb");
    if (!f) { printf("missing %s\n", path); exit(1); }
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *b = malloc(*n + 64);
    unsigned char *a = (unsigned char *)(((size_t)b + 63) & ~(size_t)63);
    if (fread(a, 1, *n, f) != (size_t)*n) exit(1);
    fclose(f);
    return a;
}

/* anim_brkv on a blob made here (blob_add's BRKV and VUMD walk): a strip group, an indexed lit one, a layer pass on
 * the first; the scales lerped between samples as tools/slice.py brkv_table lays them out (0x80 = 1.0) */
static unsigned char *chunk_put(unsigned char *p, const char *tag, const void *pay, unsigned n)
{
    memcpy(p, tag, 4);
    unsigned m = (n + 15) & ~15u;
    memset(p + 4, 0, 12);
    memcpy(p + 4, &m, 4);
    memset(p + 16, 0, m);
    memcpy(p + 16, pay, n);
    return p + 16 + m;
}
static int test_brkv(void)
{
    static unsigned char blob[2048] __attribute__((aligned(64)));
    unsigned char modl[40] = {0}, vumd[512] = {0}, brkv[128] = {0}, *q = vumd;
    unsigned u = 1;
    memcpy(modl, &u, 4); strcpy((char *)modl + 4, "AstroTest");
    memcpy(q, &u, 4); q += 16;
    strcpy((char *)q, "AstroTest"); u = 3; memcpy(q + 32, &u, 4); q += 48;
    /* A: strip 1, textured, one batch of 3: pos 32, uv 16, colours 16 */
    unsigned short h16[2];
    u = 3; memcpy(q, &u, 4); h16[0] = 0; h16[1] = 1; memcpy(q + 4, h16, 4); q[12] = 1; q += 16;
    h16[0] = 3; h16[1] = 0; memcpy(q, h16, 4); q += 16;
    unsigned char *ca = q + 48;
    for (int v = 0; v < 3; v++) { ca[4 * v] = 100; ca[4 * v + 1] = 200; ca[4 * v + 2] = 50; ca[4 * v + 3] = 0x80; }
    q += 64;
    /* B: indexed, lit, untextured, 3 emitted of 2 unique: pos 16, normals 16, colours 16 */
    u = 3; memcpy(q, &u, 4); h16[0] = 0xFFFF; h16[1] = 1; memcpy(q + 4, h16, 4); q[11] = 1; q += 16;
    h16[0] = 3; h16[1] = 2; memcpy(q, h16, 4); q += 16;
    unsigned char *cb = q + 32;
    for (int v = 0; v < 3; v++) { cb[4 * v] = 100; cb[4 * v + 1] = 10; cb[4 * v + 2] = 255; cb[4 * v + 3] = (unsigned char)v; }
    q += 48;
    /* C: a layer pass on A (share 1): its UVs only */
    u = 3; memcpy(q, &u, 4); h16[0] = 1; h16[1] = 1; memcpy(q + 4, h16, 4); q[8] = 2; q[12] = 1; q[13] = 1; q += 16;
    h16[0] = 3; h16[1] = 0; memcpy(q, h16, 4); q += 16;
    memset(q, 0xAB, 16); q += 16;
    /* BRKV: 120 frames, samples at 0, 60, 120 */
    u = 1; memcpy(brkv, &u, 4);
    strcpy((char *)brkv + 4, "AstroTest");
    unsigned short fr = 120; memcpy(brkv + 36, &fr, 2); brkv[38] = 3; brkv[39] = 3;
    static const unsigned char k[3][9] = {{0, 64, 128, 64, 128, 128, 128, 128, 128}, {32, 32, 32, 255, 255, 255, 128, 128, 128},
                                          {0, 0, 0, 0, 0, 0, 0, 0, 0}};
    memcpy(brkv + 40, k, 27);
    unsigned char *p = blob;
    memcpy(p, "SMGS", 4); u = 5; memcpy(p + 4, &u, 4); u = 3; memcpy(p + 8, &u, 4); p += 16;
    p = chunk_put(p, "MODL", modl, 40);
    p = chunk_put(p, "VUMD", vumd, (unsigned)(q - vumd));
    p = chunk_put(p, "BRKV", brkv, 40 + 27 + 1);
    static Scene s;
    if (blob_add(&s, blob) != 0) { printf("test_brkv: bad blob\n"); return 1; }
    const Model *md = &s.models[0];
    int bad = 0;
#define WANT(cond) do { if (!(cond)) { printf("test_brkv: %s\n", #cond); bad++; } } while (0)
    WANT(md->brkv != NULL);
    WANT(anim_brkv_save(md, NULL) == 24); /* A's and B's 3 colours; C has none */
    unsigned char save[24];
    anim_brkv_save(md, save);
    const unsigned char *a = md->vu[0].data + 48, *b = md->vu[1].data + 32; /* (the blob's copy: blob_add points into it) */
    anim_brkv(md, 0, save);
    WANT(a[0] == 0 && a[1] == 100 && a[2] == 50 && a[3] == 0x80);
    WANT(b[0] == 25 && b[1] == 3 && b[2] == 64 && b[3] == 0 && b[7] == 1); /* the unique index kept */
    anim_brkv(md, 30, save); /* halfway to sample 1: A (32, 96, 128), B 143.5 -> 144 */
    WANT(a[0] == 25 && a[1] == 150 && a[2] == 50);
    WANT(b[0] == 113 && b[1] == 11 && b[2] == 255);
    anim_brkv(md, 90, save); /* B's scale from 255 back to 128: 191.5 -> 192, 255 x 1.5 clamped */
    WANT(b[0] == 150 && b[1] == 15 && b[2] == 255);
    anim_brkv(md, 500, save); /* past the end: its last sample */
    WANT(a[0] == 100 && a[1] == 200 && a[2] == 50 && b[0] == 100 && b[1] == 10 && b[2] == 255);
    anim_brkv(md, 0, NULL); /* in place */
    WANT(a[0] == 0 && a[1] == 100 && b[0] == 25);
    anim_brkv(md, -1, save); /* back to the saved colours */
    WANT(a[0] == 100 && a[1] == 200 && b[0] == 100 && b[2] == 255);
    WANT(md->vu[2].data[0] == 0xAB); /* the layer pass untouched */
#undef WANT
    printf("test_brkv: %s\n", bad ? "FAILED" : "ok");
    return bad;
}

/* blob_add's lit group constants (tools/slice.py assets, header byte 14): bit 2 the material's ambient, bit 3 then a
 * camera rim (VU1LitRim), each 4 floats after the header, before the batch table; bits 0, 1 the lights left out */
static int test_lit_consts(void)
{
    static unsigned char blob[1024] __attribute__((aligned(64)));
    unsigned char modl[40] = {0}, vumd[512] = {0}, *q = vumd;
    unsigned u = 1;
    unsigned short h16[2];
    memcpy(modl, &u, 4); strcpy((char *)modl + 4, "LitTest");
    memcpy(q, &u, 4); q += 16;
    strcpy((char *)q, "LitTest"); u = 2; memcpy(q + 32, &u, 4); q += 48;
    for (int g = 0; g < 2; g++) { /* indexed, lit, untextured, 3 emitted of 2 unique: pos 16, normals 16, colours 16 */
        u = 3; memcpy(q, &u, 4); h16[0] = 0xFFFF; h16[1] = 1; memcpy(q + 4, h16, 4); q[11] = 1;
        q[14] = g ? 4 : 1 | 4 | 8; q += 16;
        for (int k = 0; k < (g ? 4 : 8); k++) { float f = (float)(1 + k + 8 * g); memcpy(q + 4 * k, &f, 4); }
        q += g ? 16 : 32;
        h16[0] = 3; h16[1] = 2; memcpy(q, h16, 4); q += 16;
        q[32] = (unsigned char)(0x40 + g); q += 48;
    }
    unsigned char *p = blob;
    memcpy(p, "SMGS", 4); u = 5; memcpy(p + 4, &u, 4); u = 2; memcpy(p + 8, &u, 4); p += 16;
    p = chunk_put(p, "MODL", modl, 40);
    p = chunk_put(p, "VUMD", vumd, (unsigned)(q - vumd));
    static Scene s;
    if (blob_add(&s, blob) != 0) { printf("test_lit_consts: bad blob\n"); return 1; }
    const Model *md = &s.models[0];
    int bad = 0;
#define WANT(cond) do { if (!(cond)) { printf("test_lit_consts: %s\n", #cond); bad++; } } while (0)
    WANT(md->vu[0].amb && md->vu[0].amb[0] == 1.0f && md->vu[0].amb[3] == 4.0f);
    WANT(md->vu[0].rim && md->vu[0].rim[0] == 5.0f && md->vu[0].rim[3] == 8.0f);
    WANT(md->vu[1].amb && md->vu[1].amb[0] == 9.0f && !md->vu[1].rim);
    WANT(md->vu[0].data[32] == 0x40 && md->vu[1].data[32] == 0x41); /* each group's colours where they were */
    WANT((md->lit & 1) && (md->lit & 16) && !(md->lit & 2)); /* lit, the camera's column (light_matrix), no VU1Air */
    WANT((md->lit >> 2 & 3) == 0); /* light 0 left out by group 0 only: kept */
#undef WANT
    printf("test_lit_consts: %s\n", bad ? "FAILED" : "ok");
    return bad;
}

int main(void)
{
    long nb, nf;
    if (test_brkv()) return 1;
    if (test_lit_consts()) return 1;
    unsigned char *blob = load("/mnt/d/smg-ps2/out/slice/hd2.bin", &nb);
    unsigned char *fx = load("fixtures/anim_expected.bin", &nf);
    Scene s;
    memset(&s, 0, sizeof s);
    if (blob_load(&s, blob) != 0) { printf("bad blob\n"); return 1; }
    const Model *m = scene_model(&s, "Mario");
    if (!m || !m->skin) { printf("no skinned Mario\n"); return 1; }
    anim_init(&s);
    static Anim a;
    anim_bind(&a, m->skin);
    unsigned n = *(unsigned *)fx, bad = 0;
    unsigned char *p = fx + 4;
    float worst = 0;
    for (unsigned i = 0; i < n; i++) {
        const char *clip = (const char *)p;
        float frame = *(float *)(p + 32);
        unsigned nd = *(unsigned *)(p + 36);
        const float *want = (const float *)(p + 40);
        p += 40 + nd * 64;
        if (!anim_play(&a, clip, 1.0f, 0, 0)) { printf("clip %s missing\n", clip); return 1; }
        a.frame = frame - 1.0f; /* anim_update advances one frame, then poses */
        a.done = 0;
        anim_update(&a);
        const float (*drw)[16] = anim_drw(&a);
        float e = 0;
        for (unsigned d = 0; d < nd; d++)
            for (int k = 0; k < 16; k++) {
                float tol = k >= 12 ? 0.05f : 1e-3f; /* translation in units, rotation part unitless */
                float diff = fabsf(drw[d][k] - want[d * 16 + k]);
                if (diff / tol > e) e = diff / tol;
            }
        if (e > worst) worst = e;
        if (e > 1.0f) {
            if (bad++ < 12) printf("  %-14s frame %5.1f: off by %.1f x tolerance\n", clip, frame, e);
        }
    }
    printf("test_anim: %u poses, %u differ (worst %.2f x tolerance)\n", n, bad, worst);
    return bad ? 1 : 0;
}
