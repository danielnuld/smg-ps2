#ifndef RENDER_H
#define RENDER_H

#include "blob.h"

typedef struct { float m[16]; } Mat4; /* column-major, v' = M v */

void render_init(void);
/* Vertical field of view in degrees (SMG's camera default is 45). */
void render_set_fovy(float deg);
/* the projection translated by (x, y) in normalized device units, y up (camera shakes) */
void render_set_shake(float x, float y);
/* the environment-mapped groups' VU1Env matrices for this frame's projection (after render_set_fovy / shake) */
void render_env(const Scene *s);
void render_proj(const Scene *s); /* VU1AirProj: the projected groups' texgen through their BTK (after anim_btk) */
/* Upload the scene's textures from index first_tex on to VRAM (their GS state packets too) and build the prebuilt
 * chains of the models from first_model on. Call after blob_load / blob_add (0, 0 the first time). */
void render_load_textures(const Scene *s, u32 first_tex, u32 first_model);
/* Undo render_load_textures from these indices: frees those models' chains and rewinds the texture VRAM. Waits for
 * the GS and the VIF first, so nothing in flight still reads them. */
void render_release(Scene *s, u32 first_tex, u32 first_model);
/* scene texture t's pixels from `base` as `e` says from now on (its cache entry dropped): menu.c's on-demand picture */
void render_set_texture(u32 t, const TexEntry *e, const u8 *base);
void render_begin(const float eye[3], const float target[3], const float up[3]);
/* Draw a model with world matrix `world` (column-major 4x4), flat-shaded with a base colour. */
void render_model(const Model *md, const float world[16], u8 r, u8 g, u8 b);
/* render_model with its blended groups' constant alpha x a / 255 (16 steps: a BRK's alpha fade on a static model) */
void render_model_fade(const Model *md, const float world[16], u8 a);
/* Draw a skinned model with its draw matrices (anim.c Anim.drw). */
void render_skinned(const Model *md, const float world[16], const float (*drw)[16]);
/* render_model / render_skinned would draw it: not wholly outside the view (their culling; a skinned draw can skip
 * making its draw matrices) */
int render_model_visible(const Model *md, const float world[16]);
/* render_skinned for a draw render_model_visible just passed (same model and world): its culling not done twice */
void render_skinned_visible(const Model *md, const float world[16], const float (*drw)[16]);
void render_group_tint(const Model *md, u8 r, u8 g, u8 b);
/* the next skinned draws' colour streams from cols[g] a group (anim_brks_set's: an instance's BRK sample), NULL
 * their own; the buffers stay until the frame is drawn */
void render_skin_colours(const u8 *const *cols);
/* the light lit materials are drawn with from here on (LightFunction::loadActorLightInfo): two lights at world
 * positions (each draw takes its direction from the instance), their colours and the ambient, 0..1; the ambient's
 * alpha and Alpha2 (GX_LIGHT2's at the camera: camera-lit alpha groups, VU1Air) */
typedef struct { float pos[2][3], col[2][3], amb[3], amb_a, alpha2; } RenderLight;
void render_light(const RenderLight *l);
/* blended groups drawn where they are drawn (on), not with the frame's blended instances at its end (off):
 * SceneFunction's Sky / Air draw before the planets when a PriorDrawAir draws */
void render_xlu_now(int on);
/* a camera-lit alpha model's table (Air::exeIn / exeOut): kind 0 at rest, 1 Appear, 2 Disappear at `frame` (every
 * model's instance takes the last one set before the frame's chain is sent) */
void render_air_fade(const Model *md, int kind, int frame);
/* BloomEffect (Petari): the frame's bloom models (DrawBufferType_BloomModel) and its strength this frame (BloomArea:
 * intensity 0 off, blur intensities 1 / 2), drawn at render_end */
void render_bloom_model(const Model *md, const float world[16]);
void render_bloom_fn(void (*fn)(void)); /* a function drawing immediate meshes (render_mesh_c) into this frame's bloom */
void render_bloom(u8 intensity, u8 intensity1, u8 intensity2);
/* a textured triangle list projected on the EE (OceanSphere): world positions, texture coordinates (0..1 over the
 * texture, repeating if it does), ntri x 3 indices; blend: 0 opaque writing depth, 1 alpha blended without depth
 * writes; triangles with a corner behind the camera are left out */
void render_mesh(const float (*pos)[3], const float (*uv)[2], int nvert, const u16 *idx, int ntri, u16 tex, int blend);
/* the same in a colour 0xAABBGGRR (0x80 = 1.0) modulating the texture; blend 2 additive (Cs x As + Cd) */
/* the next render_mesh / render_mesh_c draws the same vertices as the last one: their projection is kept */
void render_mesh_same(void);
void render_mesh_c(const float (*pos)[3], const float (*uv)[2], int nvert, const u16 *idx, int ntri, u16 tex, int blend, u32 rgba);
/* the same with a colour a vertex (Gouraud, 0xAABBGGRR, 0x80 = 1.0); blend 3: alpha blended writing depth;
 * 0x200 | FIX: the colour x FIX (0x80 = 1.0) taken off the frame, depth kept (OceanRing's screen tint) */
void render_mesh_vc(const float (*pos)[3], const float (*uv)[2], const u32 *rgba, int nvert, const u16 *idx, int ntri, u16 tex, int blend);
/* a 128 x 128 8-bit intensity texture the EE rewrites each frame (SnowFloor's GX_TF_I8): render_i8_pixels flips the
 * slot's buffer and returns it to fill, render_i8_upload sends it (the frame's chain, in order); then render_grid with
 * tex I8_TEX draws it as colour x 1, alpha I / 255, alpha-tested I / 2 > render_i8_aref's a (GS units) */
#define I8_TEX 0xFFFE
#define I8_SLOTS 2
u8 *render_i8_pixels(int slot);
void render_i8_upload(int slot);
void render_i8_aref(int a);
/* GalaxyMapController::capture for AstroMapBoard: reserve (at a scene's start, 1 when the board shows), then after
 * render_begin and the 2D queued, render_target_capture puts that frame into the scene's dummy texture (MapDummy) */
void render_target_reserve(int on);
void render_target_capture(void);
/* GameScene::drawMirror: after render_begin with the reflected camera and the mirror's models, the picture taken
 * (render_mirror_capture); in the frame that follows, render_mirror_surface draws a mirror's surface model textured
 * by it (0: no picture this frame). render_mirror_plane: a mirror model's plane (first vertex, first triangle's normal) */
void render_mirror_capture(void);
/* SystemWipeHolder's game screen capture (closeSystemWipeCircleWithCaptureScreen): the frame put in the target blocks
 * (reserved first) at half size, then drawn back over the whole screen each frame. ponytail: 320 x 224 (the blocks
 * hold no more), bilinear back up */
void render_screen_capture(void);
void render_screen_captured(void);
/* MarioActor::drawRasterScroll: the frame so far, rows shifted (needs render_target_reserve(1)) */
void render_raster_scroll(float amplitude, int period, float wavelength, int t);
int render_mirror_surface(const Model *md, const float world[16]);
/* render_mirror_surface's / render_grid's buffers from the arena for this scene (game_init; 0: none, they draw nothing) */
void render_scene_scratch(int mirror, int grid);
int render_mirror_plane(const Model *md, const float world[16], float n[3], float p[3]);
/* a grid of ncols x nrows world vertices (vertex c x nrows + k, uv 0..1 over tex), each moved by k_shift x shift[c],
 * drawn as strips between columns c and c + 1 where col_on[c]; blended, depth written, colour 0xAABBGGRR (0x80 = 1.0)
 * modulating the texture. pos's view-space places are kept while pos and the view stay: one grid drawn shifted */
void render_grid(const float (*pos)[3], const float (*shift)[3], float k_shift, const float (*uv)[2], int ncols, int nrows,
                 const u8 *col_on, u16 tex, u32 rgba);
/* render_mesh on the screen: x 0..640, y 0..448 (HUD units), over everything; colour 0xAABBGGRR (0x80 = 1.0)
 * modulating the texture, additive (Cs x As + Cd) or blended */
void render_mesh2d(const float (*xy)[2], const float (*uv)[2], int nvert, const u16 *idx, int ntri, u16 tex, u32 rgba, int add);
/* a screen filter's material over the frame: tex an intensity (PSMT8, index I), lerp(c0, c1, I) multiplying it (mode
 * 2) or weighing it by its alpha (mode 3: Cs (1 - As) + Cd As) */
void render_mesh2d_filter(const float (*xy)[2], const float (*uv)[2], int nvert, const u16 *idx, int ntri, u16 tex,
                          const u8 c0[4], const u8 c1[4], int mode);
/* ClipArea / FallOutFieldDraw (render.c): begin (every pixel outside), each volume's front then back faces (world
 * triangles, outward winding: its front then back faces; inside: the camera in it), nearest volume first, then the
 * fill (black, far depth) */
void render_clip_begin(void);
void render_clip_volume(const float (*pos)[3], int nvert, const u16 *idx, int ntri, int inside);
void render_clip_fill(void);
/* VolumeModelDrawer: a closed volume (world triangles wound outward; inside: the eye in it) lighting the scene's
 * surfaces within it by c0.rgb x (c0.a / 255)^2, added (the frame's alpha bit: after ClipArea's pass) */
void render_light_volume(const float (*pos)[3], int nvert, const u16 *idx, int ntri, int inside, const u8 c0[4]);
void render_text(float x, float y, const char *s);
/* a fatal error printed and shown on screen for good (printf format); it does not return */
void render_fatal(const char *fmt, ...) __attribute__((noreturn, format(printf, 1, 2)));
/* A filled rectangle over everything, in the HUD's units (x 0..640, y 0..448) */
void render_rect(float x, float y, float w, float h, u8 r, u8 g, u8 b);
/* Camera-facing textured squares (particles): centre, half size in world units, colour 0xAABBGGRR (0x80 = 1.0),
 * scene texture, additive (else alpha) blending. Depth tested, not written; draw them after the models. */
typedef struct { float pos[3], half; u32 rgba; u16 tex; u8 add, pad; } Sprite;
void render_sprites(const Sprite *sp, int n);
/* a sprite's screen place (out: x, y, half width, half height in GS units, view depth; NULL: none) or 0 when
 * render_sprites leaves it out (behind the camera, past the far plane, wider than the screen, off it) */
int render_sprite_place(const float pos[3], float half, float out[5]);
/* a vertical textured strip: 4 levels of 2 points (left, right; bottom first), v 1 at the bottom, 0 at the top */
typedef struct { float p[4][2][3]; u32 rgba; u16 tex; u16 pad; } Strip;
void render_strips(const Strip *st, int n);
/* 2D quads over the frame, drawn after everything else in the chain (before the HUD text): x 0..640, y 0..448,
 * u / v / uw / vh in texels, colour 0xAABBGGRR (0x80 = 1.0) modulating the texture, tex NO_TEX for flat; vw / uh
 * (v along the width, u down the height) skew the texture (a rotated texture SRT): drawn as two triangles with
 * float coordinates (clamped off the texture), as is a quad with pad bit 0; pad bit 1: added (Cs x As + Cd) */
typedef struct { float x, y, w, h, u, v, uw, vh; u32 rgba; u16 tex, pad; float vw, uh; } Quad;
void render_quads(const Quad *q, int n);
/* the quads queued so far drawn now (in the chain's order: what comes after covers them) */
void render_quads_flush(void);
/* the world finished now (its blended groups, the bloom, the queued 2D): the menus are drawn over it */
void render_world_done(void);
/* a drop shadow: a half-dark disc of radius 1 in the matrix's XZ plane (drawn with the blended instances) */
void render_shadow(const float world[16]);
/* Finish the frame (VIF chain, HUD, wait for the GS) and flip; returns EE cycles spent before the vsync wait. */
u32 render_end(void);
void render_cover(int frames); /* MR::overlayWithPreviousScreen (CameraDirector::cover): the next frames drawn are not shown */
/* Depth reset to far over the screen (after the sky): later draws always cover what is there */
void render_clear_depth(void);
u32 render_tris_drawn(void);
u32 render_free_block(void); /* movie.c: the texture cache's first VRAM block (64 words), free with no scene loaded */
/* a movie picture (upload: its GIF chain), letterboxed; overlay (if any) queues 2D over it (render_quads, flushed),
 * under the fade */
void render_picture(const void *upload, int w, int h, u32 fade, void (*overlay)(void));
void render_reserve_blocks(u32 n); /* movie.c: the cache's first n blocks kept for the picture (textures after them) */
void render_show(void);      /* the frame drawn shown (movie.c's pacing) */
void render_movie_mode(int on); /* movie.c: 32-bit frames over the Z buffer and the cache's start (no scene loaded) */
/* a world-space sphere within the camera's view (the test draw_model culls by) */
int render_clip_judge(const float p[3], float rad, float far); /* off ClippingJudge's volume (near 500, far: 10000 level 6, 20000 level 5) */
int render_visible(const float p[3], float rad);
void render_flip_wait(void); /* until the last render_end's frame is on screen (asynchronous flip) */
u32 render_wait_cycles(void); /* EE cycles blocked on the VIF chain since the last call (profiling) */
/* Texture cache counters since boot: uploads (misses), textures that found no GS memory, chains waited on for room. */
void render_tex_stats(u32 *misses, u32 *overflow, u32 *syncs);

void mat_identity(float m[16]);
void mat_translate_rot_scale(float m[16], const float pos[3], const float rot_deg[3], const float scale[3]);
void mat_mul(float out[16], const float a[16], const float b[16]);   /* on VU0 */
void mat_mul_c(float out[16], const float a[16], const float b[16]); /* in C (its check) */

#endif
