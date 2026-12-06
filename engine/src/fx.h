#ifndef FX_H
#define FX_H

#include "blob.h"
#include "fx_tab.h"

/* Particle effects (JParticle, tools/jpa.py): a lean port of Petari's JPA emitters and particles. */
void fx_init(const Scene *s);
/* One-shot effect at a world matrix (an instance's: rotation, scale, position). */
void fx_emit(int fx, const float m[16]);
/* setGlobalPrmColor and setRate for the emitters the next fx_emit / fx_keep / fx_named create (255 255 255 1: as they
 * are; it stays until set again) */
void fx_tint(u8 r, u8 g, u8 b, float rate);
/* the emitters made next carry tag (0 none) until set again; fx_tag_live: one of them still runs or has particles
 * (MR::isEffectValid of a one-shot) */
void fx_set_tag(u16 tag);
int fx_tag_live(u16 tag);
/* Looping effect owned by `key` (e.g. an instance): call every frame it should run; its emitters stop emitting the
 * first frame it is not kept, and go once their particles are gone. */
void fx_keep(int fx, const void *key, const float m[16]);
/* A skinned instance's clip ("<class>/<clip>") went from frame `from` (-1: it just started) to `to`: the effects its
 * AutoEffectList ties to that clip (EffectKeeper: AnimName, StartFrame / EndFrame, JointName, Offset, ScaleValue) at
 * m * world[joint]; key: the instance (kept effects) */
int fx_anim(const char *clip, float from, float to, const float m[16], const float (*world)[16], const void *key);
/* emitEffect(actor, name): the AutoEffectList row of class `cls` (any case) with that UniqueName, at m * world[its joint]
 * (world NULL: m) and its offset / scale; key NULL a one-shot, else kept while called each frame (deleteEffect: stop
 * calling). 0 if the pack has no such row (tools/jpa.py anim_effects: skinned classes and NAMED) */
int fx_named(const char *cls, const char *name, const float m[16], const float (*world)[16], const void *key);
/* Step every emitter and particle one frame (60 Hz), then draw them (after the models). */
void fx_update(void);
void fx_draw(void);
void fx_set_eye(const float e[3]); /* the camera, for the strips (fx_draw) */
u32 fx_count(void); /* live particles */

/* LensFlareDirector's models (tools/jpa.py flare) and the scene texture their tex indices start at; NULL none */
const u8 *fx_flare(u32 *first_tex);
/* the scene texture of WaterPlant type k (0-3, packed with the effects' textures), -1 none */
int fx_waterplant_tex(int k);
/* Plant's stalk texture (PlantStalk.bti, after the WaterPlant ones), -1 none */
int fx_plantstalk_tex(void);
/* DinoPackun's footprint texture (DinoPackunFootprint.bti, after PlantStalk's), -1 none */
int fx_dinofoot_tex(void);
int fx_ocean_tex(int k); /* OceanSphere's face (0) and back (1) textures (tools/jpa.py) */
int fx_ocean_ring_tex(void); /* OceanRingDrawer's Water.bti, its two stages baked (tools/jpa.py) */
int fx_whirl_tex(void); /* WhirlPoolAccelerator's texture (Whirlpool.bti, its TEV baked), -1 none */
int fx_rope_tex(void);  /* Trapeze's rope (TrapezeRope.bti), -1 none */
int fx_cocoon_tex(void); /* SpaceCocoon's stalk (SpaceCocoon.bti), -1 none */
int fx_marinesnow_tex(void); /* MarineSnow.bti (tools/jpa.py), -1 none */
int fx_bigbubble_tex(int k); /* BigBubble.arc's env map (0) and rainbow (1) passes (tools/jpa.py), -1 none */
int fx_creeper_tex(void);    /* Creeper.arc's Stalk.bti (tools/jpa.py), -1 none */
int fx_fooline_tex(int k); /* MarioFoo's FooLine.bti baked: 0 its trail, 1 its braking beam (tools/jpa.py), -1 none */

#endif
