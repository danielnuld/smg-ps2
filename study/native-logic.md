# Study: smg-native's real logic driving smg-ps2's renderer (2026-11-28)

Static study from logs and notes already recorded; no new emulator run. Units: PCSX2 EE ms unless "console"
(smg-ps2 `docs/history.md` l.2115 / l.3163: the console's EE is ~1.5-2x slower than PCSX2 says; smg-ps2's own logic
5.1 ms in PCSX2 -> ~8 ms on the console, l.1567 vs l.2124). smg-native has never run on a console.
Tools here: `study/chunks.py` (bytes per pack chunk), `study/budget.py` (frame budget).

## 1. Cost split

smg-ps2, Good Egg (EggStar 1), `docs/history.md`:
- #494 (l.3159-3170, 2026-11-07): logic / EE draw = EggStar 1 3.5 / 5.3; heavy: KoopaBattleVs3 4.4 / 6.4,
  PhantomGalaxy 4.9 / 6.5, HoneyBeeKingdom 4.4 / 8.9, OceanPhantomCave 5.4 / 6.8, AstroGalaxy 3/5 6.6 / 5.4.
- VU1 timed (vu1Instant off) Good Egg bench frame 22.1 ms = 43.6 fps (l.2846): VU1/GS is not the limit at 30.
- Console (l.2124): Good Egg 26-33 fps heavy, 43-58 light; logic ~8 ms a step, draw build ~10 ms (before the
  later 30-37 % EE cuts, not yet measured on hardware).
- What the EE draw holds (l.3812, older): pose 1.6, draw_model 3.7 (219 calls), fx 1.5, ocean spheres 2.8, 2D.
  Model submission alone (draw_model_ + insts) is ~2-4 ms today.

smg-native, Good Egg (`C:\Users\danie\AppData\Local\smg-native\out\ee-struct.md`):
- Logic step (update + calcAnim) 12.66 -> 11.44 ms (Round 37, l.1890-1902); hub 15.2 ms.
- "Ceiling" (l.3409): lock-step 54.25 ms/frame (draw 39.4); display lists skipped 30.41 (draw 17.1); fixed step
  23.66 ms/step (draw 10.9/step = 43.6 a drawn frame, 1 in 4); fixed step, lists skipped 17.78 ms/step (draw 5.4/step
  = 21.6 a drawn frame). So a step without drawing is ~12.4 ms (logic + audio + kernel).
- Without lists the draw still costs 17-22 ms: GX API + Aurora decode 6.3, gx_core 1.5, mem* 1.1, J3D calc/build 1.9
  (l.3421): layouts, particles, GX state, effects.

smg-ps2 renders a frame in ~5.3 EE ms vs native's ~43.6 ms per drawn frame: ~8x.

## 2. Budget (`python study/budget.py`)

| case | PCSX2 fps at full speed | console (x1.5) |
|---|---|---|
| native today (step 12.4, draw 43.6) | 5.9 | 0 (steps alone overrun) |
| any model renderer, native's 2D/fx kept (draw 21.6: t2 ceiling) | 11.9 | 0 |
| bridge for models (21.6 + ~4) | 10.0 | 0 |
| bridge for models + 2D + particles (whole draw ~6) | 42.7 | 0 |
| same with logic at 10 ms | 60 | 11 |

- smg-ps2's renderer fits the 13 ms draw (5-7 PCSX2, ~10 console).
- The logic does not fit: 60 steps x 12.4 = 744 ms/s in PCSX2, ~1.1 s/s on the console. 30 fps at full speed on
  the console needs a step <= 8.1 ms (PCSX2 time) with a 6 ms draw, 20 fps <= 9.1 ms. Today 11.4-12.4 (hub 15.2).
- Replacing only the J3D model draws keeps native's 17-22 ms of 2D / particle / state drawing: ~10-12 fps even in
  PCSX2.

## 3. Memory

native (flow image, `out/ee-integ/p1-fl24lto2/pcsx2.log`): image 0x100000-0xB5F380 (10.4 MB: text 3.6 + stage
region 1.31 + bss incl. GX arena `ARENA=0x3B4000` 3.7 MiB), C heap 1.47 MB, MEM1 9.06 MB (StationedNapa 3.5,
AudSystem 1.28, FileCache 1.56, JpaLazy 0.63, SceneNapa the rest), store 6.16 MB, MEM2 4.09 MB (StationedGDDR 1.13),
unused 3 KB. GX cache region in play: 3.88 MB + up to 3.36 MB lent (packets 2.1-3.8, textures 1.2-2.1, lists 0.2-0.4).
Good Egg-only images use `ARENA=0x654000` (6.3 MiB).

smg-ps2 render data (`study/chunks.py` on out/packs):
- EggStarGalaxy/1, every zone full: 12.0 MB = VUMD 5.43 + TEXT 2.10 + KCL 3.42 + ANIM 0.49 + rest; zone lows
  1.41 MB (VUMD 1.16 + TEXT 0.25). AstroGalaxy/1: VUMD 5.43 + TEXT 1.81.
- resident.bin 4.33 MB: ANIM 1.49, TEXT 1.26, VUMD 0.80, PTCL 0.74.
- The bridge needs VUMD + TEXT + SKIN only (native has its own KCL, BCK, JPA): ~7.5 MB scene + ~2.1 MB resident.

What could be freed in native: the GX arena's model part (~2.5 of 3.7 MiB; 2D / particles keep ~1.2) and the original
models' texture and display-list bytes if the archives were stripped offline (J3D calc needs JNT1 / EVP1 / DRW1 /
MAT3, not TEX1 images or SHP1 lists): Wii tex + geometry of EggStarGalaxy is 12.8 MB over all scenarios
(`out/budget.csv`), per scenario estimated 2-3 MB of the store / SceneNapa. ~4.5-5.5 MB against ~9.6 MB: only with
smg-ps2's zone streaming of render packs from the disc (its region already streams them), resident.bin cut to its
render chunks, and lower simplification ratios. Code: render.c + vu1_tex.vsm into an image with 3-24 KB unused
means removing native's list path (gx_core) for models, i.e. no GX fallback for unbaked models.

## 4. Bridge

- Real game: `DrawBufferShapeDrawer::draw` (src/Game/System/DrawBuffer.cpp, native hook PortNgxBegin / PortNgxDraw
  under SMG_NATIVE_GX bit 1, port/lean/gx_core.cpp l.7507-7593): one material, the shape packets of every actor of
  one model, each packet -> J3DModel (draw matrices from calcAnim, vertex buffer, material anim state, ActorLightCtrl).
- smg-ps2: `scene_model(s, name)` (blob.c l.380) by archive name plus variant names (`#Open`, BRK_ARG / BTK frame
  copies, colour copies); `render_model(md, world)` for static, `render_skinned(md, world, drw)` with draw matrices
  in J3D DRW1 order (slice.py skin_entry keeps rigid / envelope entries), groups per (shape, material) with
  hide / swap / uvm / brkc fields.
- Mapping: per J3DModelData the archive name (ModelManager init) -> Model; per frame the entered J3DModels'
  draw-matrix buffers -> drw; base matrix -> world; lights -> render_light. Feasible, with converter work:
  a material index per VuGroup (not in VUMD today) for BTK / BTP / BVA / hideMaterial, every archive the real game
  loads baked (smg-ps2 bakes only what its logic uses), animated static models made skinned, BRK / variant choice
  by the real material state (smg-ps2 bakes one look).
- Stays on native GX: nw4r layouts (HUD, menus, talk), JPA particles, code-drawn classes (OceanRing / OceanSphere,
  water, shadows, star pointer), EFB effects (bloom, indirect screen, mirror, captures). Two GS owners (render.c's
  VRAM cache + 640x448 16-bit frames, gs_fast's chain and VRAM) must share one VIF1 chain and VRAM.

## 5. Verdict

No: the bridge alone does not give ~30 fps. Measured ceiling with models free is ~12 fps at full speed in PCSX2, and
the real logic alone overruns 60 Hz on a console (~1.1 s/s). It fits 32 MB only with zone streaming of the baked
render packs and stripped archives (gap ~4-5 MB, uncertain). Phased plan:
1. (2-3 days) Measure on PCSX2 with the existing native switches: SMG_P1_CEIL 2 in fixed step on the hub and
   Good Egg, and run native's play ELF once on the console for its real logic ms (the factor is the whole question).
2. (2-4 weeks) Logic to <= 8 ms PCSX2 a step (today 11.4): without it nothing below helps on the console.
3. (3-5 weeks) Model bridge: converter tables (material ids, all archives, skinned statics), J3D hook ->
   render_skinned, shared GS / VRAM, archive stripping, render pack streaming. Risks: memory gap, exact-logic
   reads of drawn state (GXPeek, EFB), variants, visual mismatch with real material anims.
4. (3-6 weeks) 2D / particles via smg-ps2's lyt.c / fx.c fed by nw4r / JPA state: needed for the 6 ms draw.
