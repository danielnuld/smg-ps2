#ifndef BLOB_H
#define BLOB_H

#include <tamtypes.h>

/* Read-only views into the slice blob (format: tools/slice.py header). Nothing is copied. */
typedef struct {
    u16 type, zone;
    s32 l_id, path;
    float pos[3], rot[3], scale[3];
    s32 arg[8];
    s16 sw[5];  /* stage switches (SW_APPEAR, SW_A, SW_B, SW_DEAD, SW_SLEEP), -1 none: < 1000 the row's zone's */
    s16 group;  /* GroupId (joinToGroupArray), -1 none */
} Row; /* 92 bytes, matches slice.py ROW */
enum { SW_APPEAR, SW_A, SW_B, SW_DEAD, SW_SLEEP };

typedef struct {
    u32 nverts;          /* 3 per triangle */
    u16 tex;             /* TEXT index, NO_TEX for untextured */
    u16 nbatch;
    u8 blend, zwrite, alpha; /* material: 0 opaque, 1 blended, 2 additive, 4 the frame buffer x alpha + the vertex colour, 5 the frame buffer x (1 + alpha), 3 the frame buffer x alpha (a screen copy
                              * seen through a tint); depth written; constant alpha 0..255 */
    u8 lit;              /* 1 lit material: per-vertex normals, lit on VU1 (render_light); 2 environment-mapped: per-vertex
                          * normals, UVs from them on VU1 (VU1Env, env); 3 camera-lit alpha: per-vertex normals, the alpha
                          * channel lit by GX_LIGHT2 at the camera on VU1 (VU1Air, air) */
    u8 strip;            /* triangle strips (tools/slice.py strip_batches; 4 VU1RimStrip: as 2 without matrices, static, the
                          * camera rim in the vertex alpha, rim): 1 VU1Strip (static unlit): per batch s16
                          * pos[n][4] (w = -32768 starts a strip), s16 uv[n][2] if textured, u8 rgba[n][4]; 2 VU1SkinLit
                          * (skinned lit): w = 7 x slot with bit 15 for a start, s8 normal[n][4] before the colours */
    u8 share;            /* a layer pass (tools/slice.py layers) on the strips of the group this many back (a VU1Strip
                          * one): per batch only its s16 uv[n][2] (strip 1) or s8 normal[n][4] (strip 3), positions and
                          * colours read from that group's batch */
    u8 cull;             /* 1: GX_CULL_BACK (VU1Tex only: clockwise on screen kept; tools/slice.py, render.c add_cull) */
    u8 vproj;            /* lit 3, header byte 14 = 2: proj is on the view (GX ViewProjmap: the texture on the screen),
                          * columns X, Y, Z of render.c vproj_matrix; projm made per draw */
    u8 nodither;         /* header byte 14 bit 4: another pass of its material draws over it (tools/slice.py sky_passes):
                          * not dithered (render.c add_nodither) */
    const u16 *batch;    /* nbatch x {emitted, unique} ({n, 0} for strips) */
    const u8 *data;      /* per batch: s16 pos[unique][4] (x, y, z in steps of Model.qscale, w = 7 * matrix slot),
                          * s16 uv[unique][2] (12 fraction bits) if textured, s8 normal[unique][4] (x 127) if lit,
                          * u8 rgbi[emitted][4] (colour + unique index), each padded to 16 (tools/slice.py
                          * index_batches) */
    const u8 *btk;       /* its BTK chunk entry (tools/slice.py btk_entry: after the size word), NULL if none */
    float *uvm;          /* with btk: the UV matrix the chain uploads (3 qwords: columns s, t, 1; anim_btk); env: 4
                          * qwords (VU mem 8..10 and 15, render_env) */
    const float *env;    /* lit 2: rows s, t, q of the texgen on the view normal, columns n.x, n.y, n.z, 1 (tex.env_mtx) */
    float *air;          /* lit 3 (camera-lit alpha, VU1Air): 16 qwords for VU mem 1008..1023, from air_src (render_air_fade) */
    const float *air_src; /* its tables (tools/slice.py air_table): at rest, then [62] Appear's, [63] Disappear's */
    const float *proj;   /* lit 3 with header byte 14 (VU1AirProj, ProjectionMapAir): the texgen's columns x, y, z (in
                          * position steps) and its constant, 3 floats each: s, t, q of the projected texture */
    float *projm;        /* with proj: those through the BTK's UV matrix (render_proj), VU mem 8..10 and 15 */
    const float *amb;    /* lit 1 with header byte 14 bit 2: its material's ambient (tools/slice.py: x 2 / 255, w the vertex
                          * colour's factor for ambSrc GX_SRC_VTX), VU mem 13 (render.c send_amb) */
    const float *rim;    /* strip 4 (VU1RimStrip, a camera rim: tools/slice.py rim_fit): (ambient alpha, cap, ., s); lit 1
                          * (VU1LitRim / VU1SkinLitRim: lit_rim_fit): (Q, P', S0', S1'); VU mem 15 */
    u16 swap[8];         /* its swappable textures (SWAP chunk; [0] its own), scene indices */
    u8 nswap, swap_kind; /* how many; 0 Mario's eyelids (the blink), 1 his ColorChange body / cap (calcAnim) */
    u8 hide;             /* skinned: left out of the draw (its shape hidden by a BVA at its frame: game.c bva_apply) */
} VuGroup;

#define NO_TEX 0xFFFF

typedef struct {
    u16 w, h;
    u8 psm, clamp_s, clamp_t, alpha; /* alpha: 0 opaque, 1 cut-out, 2 blended */
    u32 pix_off, pix_size, clut_off; /* from the TEXT payload; CLUT = 16 x u32 */
    u8 tw, th;                       /* log2 of w, h */
    u8 nmip, dummy;                  /* PSMT4 mip levels after the base in pix (w >> k by h >> k, each padded to 16); dummy 1: a
                                      * MapDummy texture (slice.py DUMMY_TEX) render_target_capture retargets */
    s16 lod_k;                       /* GS TEX1 K (1/16): LOD = log2(depth) + K */
    u8 tfx;                          /* TEX0 TFX: 0 MODULATE, 3 HIGHLIGHT2 (a camera rim's group, VU1RimStrip) */
    u8 pad[5];
} TexEntry; /* 32 bytes, matches slice.py TEXT */

/* SKIN chunk (tools/slice.py skin_entry): bind pose, draw matrices, matrix table per VUMD group. */
typedef struct { s16 parent; u16 pad; float scale[3], rot[3], trans[3]; } SkJoint;   /* rot in radians */
typedef struct { u16 first, count; } SkDrw;  /* count 0: rigid, first = joint; else mix[first .. first+count) */
typedef struct { u16 joint, pad; float weight; float invbind[12]; } SkMix;          /* invbind: 3x4 rows */
typedef struct { u8 nmat, drw[11]; } SkGroup;
typedef struct {
    u16 njoints, ndrw, ngroups, nmix;
    const SkJoint *joints;
    const SkDrw *drw;
    const SkMix *mix;
    const SkGroup *groups;
} Skin;

/* ANIM chunk: zlib-compressed little-endian clips (tools/slice.py anim_clip). */
typedef struct { const char *name; u32 raw, zsize; const u8 *z; } Clip;

typedef struct {
    const char *name;
    const Skin *skin;    /* NULL for static models */
    u32 vu_ngroups;
    VuGroup *vu;
    float radius; /* bounding sphere around the origin, for culling */
    float qscale; /* position quantisation step, folded into the matrices */
    int lit;      /* some group is lit (VuGroup.lit, bit 0) or camera-lit (bit 1): its matrices carry light matrices;
                   * bits 2, 3: GX_LIGHT0 / 1 out of every lit group's light mask (header byte 14, render.c light_matrix) */
    void *chain;  /* static models: prebuilt VIF chain of the opaque batches, ends with RET (render.c) */
    void *chain_xlu; /* the same for the alpha-blended batches, drawn after the opaque ones */
    int btp;      /* some group has BTP images (SWAP kind 0x80 | slot): game.c btp_apply */
    const u8 *bvas; /* its BVAS entries (tools/slice.py bvas_entries: MR::startBva's visibility by frame), nbvas of them */
    u32 nbvas;
    const u8 *brkv; /* its BRKV entry after the name (tools/slice.py brkv_table: u16 frames, u8 samples, u8 groups, u8
                     * k[groups][samples][3]): a BRK as colour scales on its groups (anim_brkv), or NULL */
    u8 vproj;       /* some group is view-projected (VuGroup.vproj: render.c vproj_matrix per draw) */
} Model;

#define SCENE_MAX_MODELS 512
#define SCENE_MAX_TEX 2048 /* AstroGalaxy 1 needs 1291 at ratio 0.99 with every layer pass (slice_all ROOM 11.8e6) and menus.bin */
#define SCENE_MAX_PACKS 64
typedef struct { const TexEntry *e; const u8 *base; } TexRef;

typedef struct {
    u32 ntypes;
    const char *types; /* ntypes * 32 */
    const u8 *type_light; /* TLGT: per type its actor light type (0 Player .. 3 Planet, 255 unknown), or NULL */
    u32 nobjs, nstarts, nmodels;
    const Row *objs, *starts;
    Model *models;
    u32 nkcl;
    const u8 *kcl_chunk[SCENE_MAX_PACKS]; /* KCL chunks: {u32 n}, n x {char[32] model, u32 size, bytes, pad 4} */
    u32 nclips;
    Clip *clips;
    u32 ncanm;           /* CANM chunk: camera animations, per frame pos xyz, watch xyz, twist, fovy */
    const u8 *canm;      /* n x {char[32] name, u32 frames, f32[8 x frames]} */
    u32 ngpos;           /* GPOS chunk: the GeneralPos by name (MR::findNamePos) */
    const u8 *gpos;      /* n x {char[48] name (UTF-8), f32 pos[3], rot[3]} */
    const u8 *ghst;      /* GHST chunk: {u32 mario size, luigi size}, the .gst files (big-endian packets), or NULL */
    u32 ntex;
    TexRef *tex;        /* scene-wide texture index -> entry and its TEXT payload (offsets are from there) */
    const u8 *ptcl;     /* PTCL chunk (particle effects, tools/jpa.py pack) of the blob that had one, or NULL */
    u32 ptcl_tex0;      /* that blob's first scene texture: PTCL texture indices are relative to it */
    const u8 *eyep;     /* EYEP chunk (Mario's eye patterns, tools/slice.py eye_chunk) after its count, or NULL */
    u32 neyep;
    const u8 *btps;     /* BTPS chunk (tools/slice.py btp_chunk: the skinned classes' texture patterns by clip) after its count */
    u32 nbtps;
    const u8 *brkc;     /* BRKC chunk (tools/slice.py brkc_chunk: the BRK C0 tracks of the models with blend 4 groups) after its count */
    u32 nbrkc;
    const u8 *brks;     /* BRKS chunk (tools/slice.py BRKS_SKINNED: a skinned model's BRKs as BRKV's per-group colour
                         * scales, by "<model>/<brk>", frames' bit 15 its loop) after its count */
    u32 nbrks;
    const u8 *font;     /* FONT chunk (tools/msg.py: the talk font's glyphs) of the blob that had one, or NULL */
    u32 font_tex0;      /* that blob's first scene texture */
    const u8 *font2;    /* FNT2 (subs.bin: CinemaFont26, layouts' font 3), its tex indices from font_tex0 too; or NULL */
    const u8 *talk;     /* TALK chunk (tools/msg.py: the scenario's talk messages), or NULL */
    const u8 *lytr[4];  /* LYTR chunks (tools/lyt.py: runtime layouts) of the blobs that had one */
    u32 lytr_tex0[4];   /* each one's blob's first scene texture */
    u32 nlytr;
    const u8 *msgs;     /* MSGS chunk (tools/lyt.py: the menus' messages by label), or NULL */
    const u8 *msgs2;    /* a later pack's MSGS (picturebook.bin), looked up after msgs, or NULL */
    const u8 *gdat;     /* GDAT chunk (tools/lyt.py: story, galaxy and scenario tables), or NULL */
} Scene;

/* Placement chunks (TYPE OBJS STRT) and the blob's assets. The scene must start zeroed. */
int blob_load(Scene *s, const u8 *blob);
/* Assets of one more pack (MODL VUMD SKIN ANIM TEXT KCL): models appended, texture indices made scene-wide. */
int blob_add(Scene *s, const u8 *blob);
/* Payload of a chunk by tag (NULL if absent). */
const u8 *blob_chunk(const u8 *blob, const char *tag, u32 *size);
int scene_type(const Scene *s, const char *name);
/* Mario's start row: MarioNo 0 of zone 0 (Petari cInitializeStartIdInfo), else the first MarioNo 0, else the first. */
const Row *scene_start(const Scene *s);
const Model *scene_model(const Scene *s, const char *name);
extern u32 scene_models_gen; /* blob_add counts its adds (scene_model keeps its answers until then) */
/* Little-endian KCL of a model (planets), NULL if it has none. */
const u8 *scene_kcl(const Scene *s, const char *name);

#endif
