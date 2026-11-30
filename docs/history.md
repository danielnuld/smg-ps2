# History: what was done and how (the notes of each fix and feature)

The current state and what is next: `docs/resume.md`. This file is the log it was cut from on 2026-11-16: one entry per
fix / feature with its cause, its test mode and what was left out. New entries go in the first list below (newest
first). Search it by PR number, class name or test mode; do not read it whole.
Detail and numbers of phase 2: `docs/phase2-report.md`.

## Parallel agents (2026-10-28 / 29): read this first

Four agents in worktrees D:/smg-ps2-wt/{perf,release,goodegg,gaps} (branches agent-*; D: is exFAT, no junctions: they
build with their own build.sh, run ELFs copied to D:/smg-ps2/out/wt-<name>-<mode>.elf, take PCSX2 in turns through
`mkdir D:/smg-ps2-wt/pcsx2.lock`; only the release agent writes out/packs). From Git Bash call WSL as
`MSYS_NO_PATHCONV=1 wsl.exe -e bash /mnt/d/...` (else the /mnt path is rewritten: E_INVALIDARG). Merged:
- Mario's movement, section 4 of mario-todo.md (2026-11-30, branches mt/s4-{jumps,ledge,shell,transport,suits}, PR
  from mt/s4-all; build, memcheck (_end -759680 B against the baseline), host tests; **not run in PCSX2 nor against
  smg-native**). One commit per item: B10 / H14 the forced power jump's second argument, every bind's own end
  (endBindAndPlayerJump / ForceJump / the WeakGravity variants) for about 30 hosts, forceJumpPlayer / jumpPlayer queued
  to the next update, the Begoman hip drop's push 1 (was 15), the away-jump message as the original's 飛びすさりジャンプ
  (left: the spin lock after a bind, the roll-landing bit, blend timers); B13 the slide jump's 30-frame stick lock; B16
  KoopaJrShip shells in the stomp combo; E3 NoModel poles invisible with unscaled collision, isMsgRushCancel for Pole
  / Plant / Creeper (demo senders not wired); E4 / E5 Plant and Creeper points sized per rail in the arena (the cap of
  four Plants lifted); E7 every item taken by the ride's sensor; E8 the branch jump's 16 on world Y; D3 / B8 sendPunch
  to the wall's owner; F4 / M1 the red / golden shell's homing (jet_cand: the targets ported; others pass, ponytail),
  the swim attack into walls / ceilings (m_jet_attack) and its damage; H1 / H2 SuperSpinDriver's SW_A NonActive /
  Appear, green stars until SpecialStarGreenAll, bind only in Wait; H8 JumpStand turned to the stick; H10 the push's
  not-safe timer _96A; H12 enemy attacks burst the bubble (goal / switch areas placed nowhere); H17 Screw / Valve
  collisions on their joints (slice.py: needs the repack); J3 _41C held on a bee wall; J6 teresa_touch for the enemies
  Boo Mario meets; J8 / J10 Ice skate and Spring through checkGround and the 60 binder; K12 BlackHoleCamera for holes
  without one; K15 the retry wipe and the pointer's death mode at the hole's first frame; L3 _628 read nowhere
  (comment). What to run later: the end of docs/mario-todo.md.
- Mario's movement, the code-only batch of 2026-11-29 (mario-todo sections 1-4; branches mt/*, PR from mt/transport;
  build, memcheck (_end -773120 B against the baseline), host tests, logicdiff --selftest; **not run in PCSX2 nor
  against smg-native**). One commit per item, its message names the Petari functions: MLOG_FIND (suit items, rush
  hosts, ledge candidates, floor codes) and logicdiff.py --align EV (1.2 / 1.3); H21 the dome blue star's 45-frame
  slerp; B9 slip-up off a wall; H3 GCapture's bind, fillGapBindTrans and pose spin; A6 _4C8 / MarioActor _3E5; A14
  checkHeadPoint's Fur flag _15; A5 forceSetHeadVecKeepSide / isNonFixHeadVec; A12 addVelocityFromArea skips every
  rush (_934); A11 previous matrices for Move joints and CoconutTreeLeaf; C1 the wall-slope push (_17, _2C4); A16 / G1
  the body sensor r 100 at _2A0 (60 at Spine1 hanging) and every use switched to it, auto rushes at
  getNearestRushTarget's reach; G2 the spin hip drop's homing sensor; C2 mDrawStates._A; G5 landing type 1 off a
  SuperSpinDriver; D1 CubeCamera arg1 (camera.py CARE: a pad byte, 0 in older packs); A2 / A10 _34 has no setter in
  Petari (its ice branches dead); C5 hip / jump drop slide; D2 Ice Mario's ice wall; A9 checkGround's WKFALL nudges and
  _414; E9 MarioClimb 0x1D; E2 tryDrop's carried-frame skip; E1 Teresa's wall balls, ThroughWall, checkStrikePointToMap
  (_400 has no setter); J13 _544 has no countdown; H15 Sandstorm's camera and startTornadoCentering; L5 gravity / area
  followers (slice.py FOLT, game.c fol_*). J5 MarioStick, A7 MarioBump, A8 MarioFrontStep: never reached in the US
  main.dol (left out, comments say why). Needs the repack for L5 (slice.py) and D1 (camera.py); the rest is engine
  only. What to run later: the end of docs/mario-todo.md.
- MLOG: every MarioStatus, the jump kind, the rush host and the held object (mario-todo 1, 2026-11-29; code only, not
  run). game.c mlog_status: the status on top of the original's stack from the port's flags (talk: TalkDirector _59,
  td.demo; dark damage; dmg.st's Damage .. Flow; recovery / warp / point warp 0x13; step; sukekiyo / bury; first
  person; wait; then the ten logged before). mlog_rush: MarioActor _924 as update_mario_'s bind chain holds him (its
  class; JumpStand's 5-step hold not told); mlog_held: _424 / getCarrySensor (BombHei, Kameck's and the JetTurtle
  shell). The line's tail: `pm <mode> jk <_430> rh <host> ho <held>` before the seed; smg-native's SMG_ORACLE_MARIO
  prints the same keys (ref-wt port/lean/oracle_mario.cpp: the hosts' mName, spaces as _). tools/logicdiff.py: the
  full MarioStatus names; pm / jk compared by value, rh / ho by presence, when both logs carry them. engine/test
  test_me links again (mr_random_i stubbed: me.c draws since #830).
- Mario against the original with the #830 reference (#832, fix/832-mario-reference, 2026-11-29; run in PCSX2 and
  smg-native, EggStarGalaxy/1 egg-walk replay; fix/bee-pullstar-anim merged first). Fixed, each rerun:
  (1) ScenarioStarter's end carries the path's last step into the power jump (endRush mode 3; the zeroed step and
  100-up restart were from a Dolphin reading). The binder offset _2C4 as updateGravityVec has it: on the ground 70 x
  mHeadVec blended to the ground's normal _368 by the bind ratio _984 (updateBindRatio: last frame's asked move against
  his place's change), or by half of it to _380 when last frame's checkAllWall set mDrawStates._F (the strikes' spread
  of slopes 5-60 degrees, or a walkable face ahead); endRush's -gravity x 70 kept for its frame. mHeadVec is the
  flight pose's up at a rush's end, eased back by Mario.cpp's rates. Result: _2C4 / _380 / mHeadVec within 0.1 /
  0.0001 / 0.003 of the original's at g 1-3, the original's wall push at g 2 (1.28 vs 1.19), Mario 1.0 off from g 2
  to g 200 (was 3.0), the first landing on g 125 as the original's (was 126). Left at g 0: the original's (1.42, 0.53)
  move (the binder's answer to the carried step, not matched).
  (2) The g 89 `run` was the log: animations are compared by their Xanime name (基本 on both from g 89).
  (3) A jump clip of play mode 0 that runs out in the air stays current at frame 0 to the landing, its default 落下
  not taken (the original's ジャンプ from g 114; the port played fall): animations match to g 261.
  (5) tryJump's front part square to mHeadVec: the walk jump 21.83 up (original 21.69, 22.0 before); the head eases
  a little fast late (1.3 vs 1.5 degrees at g 200): Mario.cpp's _60D branch and fix margin as decompiled froze it at
  7.8 degrees (the native head moves 0.006 degrees a frame, under the margin): not kept, the cause not found.
  (6) g ~245: the port, 20-30 behind from a 1.5-degree difference of the walk's direction (z speed -1.45 vs -1.09 at
  g 200), meets the planet's edge the original passes; open. (7) Random draws (MLOG_RND, callers by symbol): the
  original 14 in 480 frames (g 91 one, g 127 / 197 / 202 three, g 391-400 one a frame), the port 2-5 (ws_wander's
  three at g 116, game_update's one at g 125 / 245); open.
  Second pass (same day, run): (6) the turn after a stick change came a frame late: setFrontVecKeepUp keeps mFrontVec
  square to mHeadVec, not the gravity (the cross of the front's and the stick's shadows then has the original's sign and
  mWeakTurnTime starts at once); the 20-degree slope from g 176: checkForceGrounding ported (the move along the gravity
  given back up to last frame's shadow); at the edge (g 241) the air's jump vector stays a world vector for any gravity
  turn (under 2.6 degrees a frame it rotated with it). (2b) MR::diffAngleAbs is acosEx (JMAAcosRadian's 1024 table,
  gAcosTable's 256 rows over 0.98): any dot under 1 reads 0.0125 or more, so mHeadAngleFixMargin (0.01) holds only once
  the step's dot rounds to 1: the head stops at 2.9 degrees on the port, 2.27 on smg-native (its build is IEEE-exact
  through ee-exact/cc, the port's EE floats round otherwise: not matched). updateBindRatio: isNearZero is 0.001 a
  component, the rush's end folds smg-native's two frames (+0.1, -0.01): _984 0.29 at g 0 on both. vecBlendSphere's slerp
  by JMASinRadian's table. Egg walk: drift 0.6 to g 117, 1.7 at g 216, 4.6 at g 239 (were 1.0 / 22.7 / 27.1); ground,
  jumping, animations match to g 255; at g 256 the port (4 / 7 behind in x / z, from the head's 0.6 degrees and the
  0.4-degree slower turn of g 172-200) still lands on the edge. (7) smg-native's callers: SMG_ORACLE_MARIO prints
  "rc n ra,.." (MR::getRandom* / getRandomDegree / getRandomVector / setBckFrameAtRandom wrapped at the link, ref-wt
  5d0fea496; SMG_ORACLE_MARIO_PRE=1 logs the frames before g 0 as p lines): MarioActor::updateBlink (g 91, a blink g
  391-400), TerritoryMover::decideNextTargetPos (g 127), StarPiece::launch (g 197 / 202). The port: the blink's waits
  now from the game's stream (g 89, a blink g 322-331); RandomEffectObj (four ShootingStarAreas 50000 off) not run while
  clipped (sphere 1500, far level 3): its draws at g 125 / 245 / 316 / 321 are gone. Left: the Kuribo's wander decides
  at g 116 (smg-native 127; not its frustum clipping: tried), no StarPiece::launch at g 197 / 202 (their source not
  found), ShootingStar bursts at g 452 (none in smg-native's 480). D: tools/logicref/egg-slope.json (jumps down and up
  the 20-degree slope): ground / jumping identical, one animation frame off, max drift 2.6 in 330 frames. A-C not run.
  Hooks: SMG_ORACLE_PUT="g:x,y,z:mode;..." (smg-native struct-ref) and XF -DMLOG_PUT_G / _POS / _MODE, -DMLOG_PUT2_G /
  _POS (the port); MLOG_FIND prints Fur faces, GCaptureTargets, morph items, BeeWallClimbPlanetA rows. setPlayerMode(4)
  from the hook ends the original in TLB misses (Good Egg and HoneyBeeEx): Bee is given by putting Mario on the
  stage's bee mushroom. Places: HoneyBeeExGalaxy/1 (WallClimbEXAZone) bee mushroom (-15750, 12400, -1050), Fur faces
  of BeeWallClimbPartsA e.g. (-16729.8, 48483.3, -16923.8) n (-0.707, 0, -0.707); StarDustGalaxy/1 first
  GCaptureTarget (-1603, -20936, -19707). Fur is in BeeWallClimbPlanetA-C / PartsA, HoneyQueen(Planet),
  ForestBossPlanet; none in HoneyBeeKingdomGalaxy/1's loaded zones. Scenario A not reached: put on the mushroom's row (50 up)
  neither side turns Bee (pm 0: it sits in its box), and there the grounds differ (the original slides 174, the port
  stays); put by a Fur face as normal Mario both fall within 6.2 of each other for 60 frames, then part at the parts'
  wall (the original touches it from g 103). B-D not run.
- The original's random stream and a frame-by-frame Mario reference against smg-native (#830,
  feat/830-logic-reference, 2026-11-29; run in PCSX2). RNG: game.c `mr_random*` is GameSystemObjHolder's
  JMath::TRandom_fast_ (seed x 0x19660d + 0x3c6ef35f, MR::getRandom = bits 9+ as a float in [0, 1)), seeded at every
  game_init with the stage name's x31 hash (setRandomSeedFromStageName); mr_random_f / _i (truncating, b exclusive) /
  mr_half / mr_random_vec (x, y, z in that order). Every libc rand() / frand / per-class helper in game.c and the
  .inc files (~150 sites) now draws from it once where it drew once before; where the port's comment named the
  original's getRandom(a, b) and its `% (b - a + 1)` made b inclusive, b is exclusive again; setBckFrameAtRandom is
  (int)(length x getRandom()). Not checked against Petari site by site: the sites without a named original call
  keep the port's range. The port makes fewer calls than the original (0.05 vs 0.04 a frame in the Good Egg walk, at
  different moments), so the sequences part at the first one; the seed is in both logs.
  Reference: `tools/logicref.sh native|ps2|diff <name> ...` (one play.json for both: tools/replay.py `native` writes
  smg-native's SMG_INPUT_SCRIPT_FREE). smg-native side: branch struct-ref (~/smg-native/ref-wt, port/lean/
  oracle_mario.cpp, SMG_ORACLE_MARIO=host:mario.log), ELF ~/smg-native/build-ref-ee (full platform, 128 MB, warp).
  Port side: `build.sh replay` with XF="-DMLOG -DREPLAY_NAME=wt-logicref": g 0 is native's "Mario free" (the
  ScenarioStarter landing, its clip still on, not the first frame the stick answers), the replay's record g read at
  frame g (it came a frame late: the first jump at g + 1). Both write per frame pos, mVelocity, gravity, MarioStatus,
  clip and frame, ground (_1), jumping, wall, walling, the seed; tools/logicdiff.py prints the first frame and field
  that part, per field its first divergence and share, the drift, the clip pairs, random calls a frame.
  First result, EggStarGalaxy/1, tools/logicref/egg-walk.json (walk, jump, turn, held jump, triple attempt; 480 f):
  the landing point is 2.6 / 1.5 off in x / z at g 0 (y 6 higher); the landing clip lasts 89 frames on both; at g 89
  the port shows `run` one frame where the original goes straight to WalkSoft; jumps leave on the same frame with the
  same speeds (22, 21.1, 20.2 ...); past the peak the original keeps the Jump BCK (frame 0) while the port plays
  `fall` (g 114 on); the first landing is a frame late in the port (g 126 vs 125: the original grounds 5 under, at
  -13046, the port falls through to the next frame); a jump from walking leaves at 21.694 in the original, 22.0 in
  the port (0.306 higher every frame of that jump: the walk's part along gravity not taken off); from g ~245 the
  port meets ground / a wall the original passes (x speed 5.2 vs 9.9) and lands at g ~258 where the original falls
  on: 450-1150 apart for the rest. Bee Mario on HoneyBeeKingdom's honeycomb wall: not reached by a warp + input
  from the landing (the bee mushroom first); needs a put / player-mode hook on both sides (next).
- Bee wall walk, Pull Stars, jump clips against Petari (fix/bee-pullstar-anim, 2026-11-29; **not run in PCSX2**: build
  and host tests only). From the user's console report (Bee Mario's climb, Pull Stars "not fully", the clips).
  Bee (MarioActorGravity.cpp, Mario.cpp:1622): updateBeeStickMode read the ground he stood on and a 160 probe for
  mVerticalSpeed, so a jump on a Fur wall dropped him after 5 frames; now _45C (the shadow's face) and m_vspeed. A
  jump into a Fur face sticks (entryWallWalkMode: it was left out). Wall / floor / ceiling sticks by checkWallCode,
  getWallPos, mGroundPolygon, isCeiling + _4C8's code (collide_ceil_attr). On the wall: speed index <= 4, the creep
  tracks with sFootStepBeeWallWalk. Pull Star (GCapture.cpp): up / downTractPower (+0.97 / -0.12), the binder 75 ->
  130, Recapture (15) and Break (6, SE_OJ_GCAPTURE_RELEASE) nerves, the swing breaks, the capture cancelled out of
  range, Mario's SpaceStruggle / SpaceWait / GCaptureBreak / Spin2nd / Fall, SE_OJ_LV_GCAPTURE_CAPTURE. tryJump
  (MarioJump.cpp:138-420): Bee and Boo only the first jump; no squat / back / turn jump as Bee or on code 0x20; the
  slip-face jump (腹ばいジャンプ, _430 3) and the slide jump (尻滑りジャンプ, carrying _16C); Rainbow Mario's
  ダッシュジャンプ (_42A); decideWalkSpeed's caps (underwater 6, code 32 3). Left: the GCapture pose spin / gap fill,
  _428 of the slide jump, スカイラブジャンプ (2P), the clips listed in the PR. To run: the replays in the PR.
- Mario sinking into a point of BlueStarZone's star planet (#828, fix/star-tip, 2026-11-20; run in PCSX2). The
  console (ISO of main c790638), the end of EggStarGalaxy/2: walking on a point of the star he "glitched": its log has
  him grounded on the point's round wall (280 from its axis), "gravity turned 90 (grounded 1)", "89 (grounded 0)",
  then a turn of 160-179 degrees every 16 frames with his place by the axis, between the planet's two faces: inside,
  swinging about the axis the wall's SegmentGravity pulls to. Cause: m_gravity_turn's push by the head's turn
  (updateGravityVec's _334 / _30C / push2) took his up for mHeadVec, so a turn was pushed whole in one frame (80 for
  a quarter, 160 for a half) and through a face. Fix: `m_headv`, the head eased to the new up as Mario.cpp:662-768
  does (mRotateHeadVecSpeedByGravityL against it, M to L over _334's 15 frames, S within 0.99); the push reads it.
  Test: plain with `XF=-DSTARTIP_TEST=k` EggStarGalaxy/2 (Mario put by the point at frames 1000 and 1300; 1 wall to
  face, 2 round the point, 3 face to wall): k 3 put 48 over the face after a swing inside went through it ("turned
  91", x 14575 to 14435, INSIDE for good) before, lands and walks over the edge onto the wall after; k 1 fine
  before; k 2 not run; the console's own steps (a drop off the edge, a turn in the air) not replayed. Route EggStar 1
  star at f 4281 as before, no TLB miss. Engine only.
- The console's freeze in EggStarGalaxy/2 after launch 13 (#825, fix/825-cd-stuck-read, 2026-11-20; run in PCSX2).
  Reported from the PS2 with the ISO of 2026-11-19: the hungry Luma's mission, the flight to the third planet, a
  still picture and the sound looping, every time. The console's log (out/console/udptty-2026-11-20.log) ends just
  after Mario lands (a flight's time is in 60 Hz steps: 500 is 250 frames), after the swap that brings
  ReverseGravityTowerZone in full. Cause: TicoFat's goods (TicoFatGoodsStarPiece, an Anim from keep_anim) stayed
  bound to the Skin of the scene's models before the swap; pend_commit makes the zone models and their Skins anew,
  and anim_skin_ read `drw` through freed memory: NULL. PCSX2 logs "TLB Miss, pc anim_skin_" and goes on, the
  console stops there. Fix: game.c `fat_models` (the goods' and the star ring's model and skin again once a rebind,
  by class_seq) and `keep_rebind` for the other kept Anims with the same life (the Creeper's leaf, HoneyQueen's
  wing, the leak pipe's ice step); anim.c anim_skin leaves out and logs a skin with no tables ("anim: stale skin")
  instead of reading through it. With it, main.c `cd_wait`: the blocking disc reads and the zone prefetch break a
  read that never ends and ask again (2 s and 1 s more every 256 KB), as the movies' reads did (not this freeze's
  cause; not run on the console). Test: plain with `XF=-DLAUNCH_N_TEST=13` EggStarGalaxy/2 (Mario shot from launch
  star 13 at frame 1200): 50 TLB misses at the swap before, "stale: 0, TLB: 0" after (out/console/emu-825-*.log).
  Not audited: the other Anims bound outside game_rebind_ (anim_bind has 75 callers). Engine only, no repack.
- Kiraira's BCKs, part of #691 (feat/691-kiraira-clips, 2026-11-20; **not run in PCSX2, not sliced yet**). slice.py
  SKINNED_OBJ gains Kiraira; game.c ki_bck plays its archive's clips where Kiraira.cpp does (Stop at the stare,
  Down / RailDown at Dead, RevivalStart / RailRevivalStart at RecoverSign, Revival for a rail one and RailRevival
  for the others at Recover, as Petari has them), a down one is drawn once it has its pose (it was hidden), and
  Recover lasts the Revival clip's 18 frames (it was 60). obj_anim starts it with no clip. With the packs as they
  are (the model unskinned) only the 18 frames change. To check at the slice: that a KirairaRail row's model is
  skinned too and finds `kiraira/<clip>` (its class has no archive of its own). Left of #691: the eye BTPs, the
  BRKs, SearchLight, KirairaChain, the shadow. **Release: slice_all.py OceanPhantomCaveGalaxy** (its only galaxy:
  15 placed).
- SurfingGuidance with the pad's pictures, part of #820 (feat/820-surf-guidance, 2026-11-20; **not run in PCSX2**,
  menus.bin not repacked yet). menu.c sfg_*: SurfingGuidance's eleven nerves on the TiltGuidanceReplace layout
  (Appear / End on channel 0, the lesson's clip on channel 1; SE_SY_CTRL_GUIDE_APPEAR, _CHANGE / _CHANGE2 at the
  Ready clips' frames 0 and 85 / 35); surf.inc's SurfRayTutorial calls it where Petari does (activate at AllStart's
  end, Ready at a lesson's start and at a Keep's failure, Hold, Success, deactivate at AllEnd). lyt.py COMMON gains
  TiltGuidanceReplace. **Release: lyt.py (menus.bin), then its size.**
- PlayerActionGuidance with the pad's pictures, part of #820 (feat/guidance-pad, 2026-11-20; **not run in PCSX2**,
  menus.bin not repacked yet: without the layouts in it nothing shows). The user's decision: the control guidance
  redrawn for the PS2 pad. tools/padart.py draws the 15 pictures of SpinGuidance / BallGuidance / TiltGuidance
  (128 x 128: a DualShock with SQUARE for the swing, the left stick for the ball's and the ray's tilt, CROSS for
  the ball's jump) and lyt.py takes them in place of the TPLs; COMMON gains SpinGuidanceReplace and
  BallGuidanceReplace (RMGE01's archive names). menu.c pag_*: PlayerActionGuidance's nerves (WaitFocusIn, Suspend
  60, Fadein, Display, Fadeout) and its sounds (SE_SY_CS_NOTICE_USE_DPD, SE_SY_CTRL_GUIDE_APPEAR / _CHANGE /
  _CHANGE2); game.c action_guidance: isInVolumePlayer on SpinGuidanceCube (SW_A off) and the Tamakoro cubes (SW_A
  on, never with SW_B on); tamakoro.inc's tutorial sets mGuidanceState 0..3. Left: SurfingGuidance (TiltGuidance),
  the raise pictures stand for a gesture the pad does not have (the stick let go). **Release: lyt.py (menus.bin),
  then check its size.** Preview: `python tools/padart.py sheet.png`.
- AudEffector's special effect, part of #15 (feat/15-audio-special-fx, 2026-11-20; **not run in PCSX2**: build,
  memcheck, host tests). AudioEffectArea / AudEffectDirector were already in (update_audio_effect: the types, the
  priorities, the BGM volume, the two atmosphere sounds). Added: setSpecialFx (1 for type 1, 2 for type 3) as
  se_seq.c se_special_fx and AudSeStrategy::calc's volumes: the waterfalls and the seagull at half volume at once
  under 2 (never moved back, as Petari), the fountain and the rabbit maze's wind to half over 5 frames under 1 and
  back without. ponytail: no reverb send (types 1, 3, 4: needs the SPU2 effect unit through sndvoice.irx, its work
  area in SPU RAM, and the sound table's isUseFxMix flag in sound.bin: a repack) and no cutoff (type 2 and those
  sounds' 10 / 20: the SPU2 voices have no filter). To hear: PhantomGalaxy's fountain inside a type 1 area. No
  repack.
- Bowser's fanfare under the appear demo's muted BGM (fix/15-koopa-fanfare-volume, 2026-11-20; **not run in
  PCSX2**). The note below was wrong about the volume: audio_move_volume (moveVolumeStageBGM / SubBGM) is ported
  and star_demo_update sets it to 0 for the appear demo's 290 frames, so the fanfare of #817, on the same one
  stream, would have been silent until then. koopa.inc sets the volume back to 1 as the fanfare starts (in Petari
  a sub BGM started after the move is a new sound at its own volume). docs/sound-gaps.md's hand-written BGM lines
  (tools/sndgaps.py) and plan-complete-game.md's BGM box rewritten from the audit: nothing left by id.
- Bowser's grand star fanfares, part of #15 (feat/15-koopa-grand-star-bgm, 2026-11-20; **not run in PCSX2**: build,
  memcheck, host tests). An audit of Petari's BGM calls by id against engine/src: every boss's startBossBGM /
  stopStageBGM / startAfterBossBGM / setStageBGMState is in (the 'Left' line of docs/sound-gaps.md is stale); the
  only ids the engine never named were PowerStar::exeAppearDemoKoopa's. koopa.inc (the kp_star_demo count that
  times the plate's GrandStarAppear): BGM_KOOPA_GRAND_STAR_1 as a sub BGM at step 90 (Vs1 / Vs2), in Vs3
  BGM_KOOPA_GRAND_STAR_3 at 152 with MBGM_STAR_EXIST_2 as the stage BGM under it. ponytail: Petari starts
  STAR_EXIST_2 30 frames before DemoKoopaGrandStarVs3's end (1119) and mutes the stage BGM through the demo
  (moveVolumeStageBGM 0 / 1): the port's appear demo is the plain star's and has no BGM volume. To hear: a Bowser
  fight's end. No repack (the streams are in out/music).
- JetTurtle's trample and Drop clip, part of #649 (feat/649-jet-trample, 2026-11-20; **not run in PCSX2**: build,
  memcheck, host tests). update_jets: Mario falling on a waiting shell (mario_offence's trample on its body sensor)
  plays SE_EM_TURTLE_SHELL_TRAMPLE, bounces (doTrampleJump) and takes it (tryTrampleAttack's tryGetItem); a rush
  drop starts its Drop clip (if the pack has it). Left of #649: the homing, JET_TURTLE_ATTACK to the binded faces'
  map objects, the pull by a spin, the enemy attack's and ACTMES_FOO_ATTACK's reset, GoldenTurtle's BTK, CocoNut's
  WaitOnBind / reviseFrontVec / water test point / Watermelon. To run: `build.sh jet` FishTunnelGalaxy/1, a jump onto
  a shell on land. No repack.
- The Observatory's revival and count down plate sounds, part of #650 and #15 (feat/650-astro-revival-se,
  2026-11-20; **not run in PCSX2**: build, memcheck, host tests). AstroMapObj::startDemo as a cast functor
  (dx_cast_hook type 2 -> astro_cast_hook): an AstroStarPlate of the dome being opened, AstroRotateStepA / B when
  their grand star count is the opened domes + 1, run exeRevival's sounds in update_astro_objs:
  SE_OJ_ASTRO_PLATE_REVIVAL / SE_OJ_ASTRO_STEP_REVIVAL at its start, the steps' engine level SE, the plate's
  SE_AT_LV_ASTRO_PATH_APPEAR after step 90, until isEndRevival. AstroCountDownPlate: SE_OJ_LV_CDN_PLATE_LIGHT while
  lit (Alive: 5 domes; or from ロゼッタカウントダウン開始デモ's Revival), SE_OJ_CDN_PLATE_ONE_TO_ZERO at ロゼッタ最終決戦デモ.
  ponytail: sounds alone (no Revival clips, Light effect or digits); isEndRevival is the Revival BCK's frame count
  read off the disc (plates by dome 209, 419, 269, 269, 389, 599; steps 179). Not checked: that the plates and steps
  are casts with a functor action in the grand star return sheets (AstroCore's works the same way). To run: a
  grand star's return to the Observatory with XF=-DSE_LOG. docs/sound-gaps.md not regenerated. No repack.
- BigFan's clipping (fix/811-bigfan-clip, 2026-11-20; **not run in PCSX2**: build, memcheck, host tests). The
  same cause as Banekiti's (#809): TeresaMario2DGalaxy's seven BigFanNoLeg are 10000 from its camera, beyond
  update_obj_anims' 8000, so their Wait / Appear never played (the wind model, posed by draw_bigfan_winds, did).
  BigFan::init's sphere (400 + mWindLength about mPosition + front x mWindLength / 2, far level 6) is `clipcls` 4.
  MorphItemObjNeo too (that galaxy's MorphItemNeoTeresa: its Appear clip): `clipcls` 5, LiveActor's sphere of 300,
  ponytail: never clipped within 8000 (its invalidateClipping nerves and the 2000 sphere of shadow types 3 / 4 are
  not followed). The galaxy's other placed classes were looked over by name only (TeresaRacer has race.inc's own
  pose; SignBoard, EarthenPipe, QuestionCoin, the 1-up not checked). To see: the blades turning and the Boo
  mushroom's Appear in TeresaMario2DGalaxy/1. No repack.
- Banekiti never left Repel (fix/809-banekiti-clip, 2026-11-20; **not run in PCSX2**: build, memcheck, host tests).
  verify-1 saw it stay in Repel (isBckStopped never true): update_obj_anims poses a generic skinned instance only
  within 8000 of the camera and TeresaMario2DGalaxy's 2D camera is 10000 from the play plane, so neither Repel nor
  Wait advanced. Banekiti::init sets no clipping: LiveActor's default ClippingActorInfo (sphere 300, far level 6 =
  10000), now `clipcls` 3 (as the NPCs' 1 without their LodCtrl); a class with its clipping ported also asks for a
  pose and keeps it while not clipped, beyond 8000. The same question on verify-1's list is answered: Mario does not
  fall from that scenario's start on a plain build. ponytail: every other generic skinned class there still stops
  at 8000 (its clipping not ported: one `clipcls` each as it is read). To run: plain XF=-DBANEKITI_TEST
  TeresaMario2DGalaxy/1: 'row N repels', nerve back to 0 after the clip. No repack.
- Sound gaps 7, part of #15 (fix/15-sound-gaps-7, 2026-11-19; **not run in PCSX2**: build, memcheck, host tests).
  CocoNut on a water floor (isBindedGroundWater: the ground's code WaterBottomH / M / L / Wet, collide_n's
  ground_attr): SE_OJ_COCONUT_BOUND_WATER and SE_OJ_LV_COCONUT_ROLL_WATER (pitch t / 4 + 0.75) instead of the dry
  ones, and the LandAttrWater / RollingSmokeAttrWater effects when the pack has them (update_coconuts).
  docs/sound-gaps.md regenerated: 9 class names left (the Observatory's revival three and the count down plate's
  two: #650; FileSelector's copy reject / broken file / manual windows, not ported; SlingShooter's Toad lines);
  two more names Petari never plays (CrystalCage's S_DAMAGE, Sandstorm's BIND_END).
- Enemy audit, fifth batch (feat/enemy-audit-5, #773, 2026-11-19, agent moves, finished by the lead; **not run in
  PCSX2** beyond what its PR says): the placed FireBubble after FireBubble.cpp (`update_fbubs`: Appear / Wait / Chase /
  Down / WaitToAppear, burns Mario, a star piece gives a coin; only OtaKing's six existed; drawn as the still model,
  no Reflect nerves); OtaRock's `orock_hit` (a star piece reflected, a thrown shell or any enemy attack: Down) and
  its push when the strong attack is refused; isMsgPlayerHitAll from thrown shells, fire balls and rainbow Mario for
  Pukupuku (`pk_blow`, BlownOff), BegomanSpike / Spring / Baby (`bg_hitall`), SamboHead (`sh_blow`), Mogucchi
  (`mc_hitall`: only down, Scatter) and BombBird (`bbd_hitall`); star pieces reflected by RingBeamer / JumpBeamer /
  JumpGuarder (`rb_shot`; a shell breaks on a RingBeamer), SearchBeamer (`sbm_shot`: CloseWaitNear), StinkBugParent
  (`sbp_shot`: SpinReaction) and Pukupuku; Petari's StartSmoke / WalkSmoke / RunSmoke / LeaveAppearanceSmoke; the
  Begomans killed by a fire floor (Fall) and their AttackBlur in Pursue; Pukupuku's Land / WaterColumn / SpinDamage
  effects; EyeBeamer's BeamSurface only with arg1 over 0. No pack change.
- SoundEmitter after Petari, part of #15 (feat/15-sound-emitter, 2026-11-19; written without the emulator: **not
  run in PCSX2** until its PR says so): the actor SoundEmitter (116 rows on the disc, all in the stages' `soundinfo`
  tables: rivers, waterfalls, forest insects, winds, the ships' propellers and siren, the Observatory's engine and
  loft wind, the Toads' cheers ...) had no code and tools/slice.py did not read `soundinfo` at all. Now slice.py
  reads it with objinfo (LOGIC SoundEmitter: **repack**, every galaxy), `update_sound_emitters` plays sSeTable[arg0]
  as a level sound (kind 5: StandBy until its appear switch, its place or its rail's place nearest the camera, the
  three insects hushed within 1000 of Mario, 22 / 23 not in ロゼッタ状況説明デモ, 30 the riddle chime once, SW_A
  kills it), and tools/sfxcut.py keeps the table's 33 names for a scenario that places one (`TABLE_SE`: the class
  plays by id, its source has no SE_ string: **sound packs**, every scenario). Check at the repack: the sound packs'
  sizes (ambient loops) and that soundinfo's l_ids (their own numbering, as areaobjinfo's) upset no link by l_id.
  Left out: 26's fifth startLevelSound argument, its clipping sphere.
- CrystalCageMoving after Petari (feat/728-crystal-cage-moving, #728, 2026-11-19): the class had no code (1 placed:
  MarioLancherLecture3Zone, BattleShipGalaxy; a mappartsinfo row, so it rode its rail and, wrongly, turned with the
  generic rotator). statics.inc `st_ccm` (ST_CCM): WaitBig / BreakBig / WaitSmall / BreakSmall / BreakAll and the
  demo's DemoTicoMove / Stop / Change; Mario in the MarioLauncher's flight (`ml_flying`) touching its Body (350, then
  30 on its axis) is crashMario; the rail mover stops while isNerveTypeEnd (`st_rail_go`), no rotator; the Tico
  inside (`st_ccm_draw`, scale 3 then 1) flies to the cage's first place and changes; the demo 脱出スピドラ出現 from
  its part 1 (クリスタル破壊), its action nerve at チコ出現 (`st_cast_hook`). tools/slice.py: SKINNED_OBJ
  CrystalCageMoving (Wait / CoreWait, the BreakOutside / BreakInside effects), EXTRA Tico (**repack**
  BattleShipGalaxy). Test: plain with `XF=-DST_CCM_TEST` ("crystal cage moving", "ccm test" lines). Left out: the
  Tico's ColorChange frame and draw order, the star pointer.
- UnizoLauncher after Petari (feat/768-unizo-launcher, #768, 2026-11-19): the class had no code and its row was not
  packed (1 placed: VolcanoPlanetZone, IceVolcanoGalaxy / SkullSharkGalaxy). `update_unizo_launchers`: Wait until its
  step passes 300, then the first dead one of its four UnizoLand (hosted WALK_UNIZO walkers, `host` -3, dead at
  first; `walker_cls` UnizoLand) is put at its place (z + its index) and appears; a hosted Unizo's death leaves the
  row alive. tools/slice.py: LOGIC UnizoLauncher, EXTRA UnizoLand / UnizoLandBreak (**repack** IceVolcanoGalaxy,
  SkullSharkGalaxy). Test: `walker` with `XF=-DUZL_TEST` ("unizo launcher row", "uzl test" lines). Left out: its
  Body sensor (100, it attacks nothing).
- Mario's doPointWarpRecovery (feat/mario-marks-6, #772, 2026-11-19): Mario::doRecovery without a PullBackCylinder
  met (`rec.s12` clear: a PullBackCube, a PullBackCylinder with arg0 1, the PullBack floor code 16) returned without
  doing anything. Now MarioWarp's mode 3 (`m_point_warp_recovery` / `pwr_update`): 引き戻し in the bubble for 40
  frames, calcAxis' arc of 0.4 pi each side (max(radius / 25, 120) frames, sine eased) blended into the straight way
  to 160 up the last safe place's normal (`m_last_safety_n`: getLastSafetyTrans' pNormal), the burst and 落下 at
  close, the 引き戻し event camera. tools/slice.py packs PullBackCube rows (they were dropped: **repack**, every
  galaxy). Test: `pullback` with `XF=-DPWR_TEST` (HeavensDoorGalaxy/1: he is put 1500 up and 1000 ahead and
  doRecovery called; "pwr test" lines, "point warp recovery: done"). Left out: 引き戻し浮遊's volume by the flight's
  middle (full volume), MarioActor::_A6E and the binder off (_F44), _934 / _EA4.
- SpaceShipStep after Petari, part of #15 (feat/15-space-ship-step, 2026-11-19; written without the emulator: **not
  run in PCSX2** until its PR says so): the six steps of VsHugeBattleShipLv2Zone were still models whose rail mover
  ran from the start. statics.inc `st_sstep` (ST_SSTEP): Wait until Mario stands on it, MoveSign (OnMario,
  SE_OJ_SPACE_SHIP_STEP_ST), Move (its rail mover from here: `st_sstep_rail` in st_rail_go;
  SE_OJ_LV_SPACE_SHIP_STEP_MV), Break at an explosion (`st_sstep_blast` from explosion_breaks: its Break clip,
  ..._BREAK, ..._ED), and updateResetToInitPosCheck (out of the view 240 frames: back to its first place, Appear and
  ..._RESET when seen with Mario within 3000). tools/slice.py SKINNED_OBJ SpaceShipStep (**repack** the galaxy with
  VsHugeBattleShipLv2Zone: CannonFleetGalaxy). Its five sounds were the class's whole line in docs/sound-gaps.md.
  Run in PCSX2 (2026-11-19 evening, overlay CannonFleetGalaxy/2, plain `XF="-DPUT_TEST=SpaceShipStep -DST_SSTEP_TEST
  -DSE_LOG"`): it stayed in MoveSign for ever: st_objs_update steps `g->st` itself, so `int st = g->st++` stepped twice
  and a nerve set inside the class never showed step 0 (no clip, no SE). Now `int st = g->st` and `g->st = -1` at a
  change, as the older classes. After that: Wait, Mario on it: SE_OJ_SPACE_SHIP_STEP_ST, Move (its rail coordinate
  grows 5 a frame, the level SE), the test's explosion at step 300 of Move: `space ship step 153: break` with ..._BREAK
  and ..._ED, the camera turned away: `back at its first place, nerve 2` 240 frames later. The SEs log as `se?` (not
  in the scenario's sound pack until the repack). Not seen: the Appear effect of a reset in view.
- Mecha-Bowser's arms and head after Petari, part of #15 (feat/15-mecha-koopa-parts, 2026-11-19; written without
  the emulator: **not run in PCSX2** until its PR says so): MechaKoopaPartsArmLeft / Right and MechaKoopaPartsHead
  (FactoryGalaxy's MechanicKoopaZone) were still models; the right arm's rail mover ran from the start. statics.inc
  `st_mkarm` (ST_MKARM): the arm's nerves round its rotator (Wait / MoveStart with its Front / Rear clip and the
  rotator paused: `st_rotor_go` in update_rotors / Move), the right arm's break on its SW_B (BreakStart, then Break:
  Spark, BlackSmoke, its rail mover only from here: st_rail_go, killed at the rail's end); `st_mkhead` (ST_MKHEAD):
  SW_A on at init, the demo メカクッパ爆発's action nerves by part (`st_cast_hook`: DemoBreak with its explosions and
  the camera's shake, DemoWhiteFadeOut, DemoWhiteWait: hidden, SW_A off, Mario at 爆破デモ後マリオ, DemoWhiteFadeIn),
  then DemoAppearStar: the head declares the scenario's star (`st_star_out`). tools/slice.py: the arms skinned
  (Front / Rear / BreakStart), the head a star declarer; tools/jpa.py NAMED MechaKoopaPartsHead (**repack**
  FactoryGalaxy, resident.bin). Its twelve sounds were three lines of docs/sound-gaps.md. Not done: the demo's
  other casts' actions (MechaKoopaPartsCaterpillar's nerve at 白画面, ClockworkHandle's functor at 耳飛び).
  Run in PCSX2 (2026-11-19 evening, overlay FactoryGalaxy/1, plain `XF="-DST_MK_TEST=900 -DPUT_TEST=MechaKoopaPartsArmRight
  -DPUT_FILE -DSE_LOG"`, Mario held over the right arm). Two defects fixed: the classes read `int st = g->st++` though
  st_objs_update steps `g->st` itself (a nerve set inside the class never showed step 0: MoveStart played no clip and
  lasted a few frames, then the arms stuck in MoveStartRear), now `int st = g->st` and `g->st = -1` at a change; and
  the right arm never swung: game.c `mp_running` runs a map part only while its SW_B is on, but its SW_B (6) is
  startBreak alone (initCaseUseSwitchB): the arms are excepted there. After that: both arms MoveStart / Move / Wait in
  turn (`se? 0005028f`, the 00050290 level, 00050291); SW_B on: `mecha koopa arm 689: break`, 00050292, the fall
  along its rail (1710 frames, the 00050293 level), `gone`; the HipDropRock's dead switch 65 on: the demo starts,
  `mecha koopa head 690: demo nerve 1` (360 frames) `2`, `3`, `4`, `its star`, the star's appear demo with the head
  as its declarer, `gone`; SW_A 61 off from 白画面. Not seen: the explosions and the white wipe in a picture, the
  head's SEs (the test's listener is over the arm, past the 5000 of a placed sound), ..._ARM_BREAK (the rail's end is
  as far). To check by hand: Mario fell and missed 15 s after the demo in this run (he stood at 爆破デモ後マリオ with
  the test's hold over).
- The walkers left with the generic fire ball / shell kill (fix/799-generic-hitall, #799, 2026-11-19, agent verify-1):
  the verification pass of #688 / #693 found `fireball_hit_walkers` and the thrown shell's loop still ending in the
  generic kill (Kuribo's smoke and a coin) for the kinds no audit batch gave a case. Petari has no default. Now
  `walker_hitall_rest`: Kabokuri requestHitAttacked (`kabo_break`, shared with its spin / hip drop: its break sound and
  dead switch were skipped), NokonokoLand receivePunch (walking or rattling: ShellStartPunch), KuriboChief
  requestBlowDown once it can be kicked, else requestStagger (ponytail: its Punch sensor not told from its body),
  Kameck requestDown from a fire ball too, BossBegoman Blow unless its head's edge is out; BombTeresa,
  JellyfishElectric, DharmaSambo and BegomanBabyLauncher answer neither. The generic end stays for the kinds of #775
  until it is merged (then it is dead code: delete it). The shell's per-walker answers are `jet_hit_walker` now
  (update_jets calls it; the test too).
  Test added: plain `XF="-DATK_TEST -DASC_TEST"` (game_test_atk; a galaxy through out/boot.txt): each walker kind of
  the scene in turn, 600 frames a kind: Mario held 600 before its first, the camera on it, a star piece on it at 100
  and 160, a fire ball's hit at 260, a thrown shell's at 420, its nerve logged. Seen in PCSX2 before / after:
  PhantomGalaxy/1 Kabokuri ("fire ball burns walker row 210", "jet turtle row 0 blows walker row 454" -> taken by
  kabo_break, no generic line), FishTunnelGalaxy/1 NokonokoLand (burned -> nerve 17 ShellStartPunch) and
  JellyfishElectric (fire ball not taken, shell: knockOut). Not run: KuriboChief, Kameck, BossBegoman, BombTeresa,
  DharmaSambo. Tests touched for the pass: BANEKITI_TEST (A closes Boo Mario's first-time window: it froze Mario, so
  no touch: that was the "fall" of #724's note; the Banekitis are placed 319000 under the start planet), KIRAIRA_TEST
  in steps from Mario's first free frame (the start camera kept the sounds' listener 27000 away), DINO_STAR on Vs2,
  KP_TEST's camera on the first stairs meteor, BH_TEST's camera on Mario's hand, TORNADO_TEST's held stick,
  JUMPSTAND_TEST's spin hip drop beside the stand, XF=-DARV_LOG (who stands on an AreaMove / RailMove floor), a
  jump in WADE_TEST. No repack.
- The floaters after Petari (feat/floaters, #783, 2026-11-19; written without the emulator: **not run in PCSX2**
  until its PR says so): LavaFloater (LavaHomeFloaterB, LavaFloatingStepA .. D, FloaterOtakingFloaterA,
  IceVolcanoFloaterA / B), OceanWaveFloater (OceanPierFloaterA, OceanHexagonFloater) PhantomShipBoxFloater
  (A / B / C) and SimpleFloaterObj (IceMountainFloaterA, on MapPartsFloatingForce) had no code, and the generic rotator read their floating force's columns as its own: it turned the
  platform once Mario stood on it (100 rows: HellProminenceGalaxy, KoopaBattleVs3Galaxy, FloaterOtakingGalaxy,
  IceVolcanoGalaxy, HeavenlyBeachGalaxy, OceanFloaterLandGalaxy, OceanPhantomCaveGalaxy). statics.inc `st_float`
  (ST_FLOAT / ST_WFLOAT / ST_BFLOAT, `StFloat` from the arena): FloaterFloatingForceTypeNormal (`st_float_normal`:
  the depth and speed, MoveFirst's dip, its sounds) under the lava ones with their Float / Sink nerves and
  LavaBubble; FloaterFloatingForceTypeSpring (`st_float_spring`) under the pier (with WaveFloatingForce, its Ripple
  and SE_OJ_PIER_FLOATER_WAVE) and the box (Wait / Move / MoveUnderWater, SE_OJ_BOX_FLOATER_BOUND / RIPPLE); Mario
  carried; `in->rotor` off for them. tools/slice.py: mMoveConditionType whole in arg 3 (`FLOATERS`; a pack without
  it leaves the floater still), tools/jpa.py NAMED: their effects (**repack** those seven galaxies and
  resident.bin). Test: plain with `XF=-DST_FLOAT_TEST` ("floater row", "float test" lines). Left out:
  calcMapGroundUpper for _9C, the lava glow's matrix, LodCtrlPlanet.
  Run in PCSX2 (2026-11-19 evening, overlays sliced with this branch's tools, plain `XF="-DST_FLOAT_TEST[=k] -DSE_LOG"`;
  the class code ran as written, only the test hook changed: Mario dropped once he is free, onto the k-th row, from
  over its model). HeavenlyBeachGalaxy/1 OceanPierFloaterA (depth 50): Move under Mario, sunk 49.7 after 480 frames;
  each new landing before it is back adds its depth again (the spring restarts from where it is: as Petari).
  OceanPhantomCaveGalaxy/1 PhantomShipBoxFloaterC (depth 100): Wait / Move / MoveUnderWater past 180 / Move and Wait
  again once he is off. FloaterOtakingGalaxy/1 (depth 400): no MoveFirst, 0.5 a frame down under him, up again.
  HellProminenceGalaxy/1 LavaFloatingStepD (depth 600; its top is 750 over its origin): MoveFirst (60 down in 6
  frames), then down under him to 431 in 120 frames, where the lava burns him; up again when he is off. A pack cut
  before this PR (arg 3 -1): the boxes move 0.1 a landing. Their level and wave SEs log as `se?` (not in the sound
  packs until the repack). Not seen: SE_OJ_LAVA_FLOATER_ON(_METAL) at MoveFirst's first step (no log line: to find),
  the LavaBubble (`a8 0` on every lava row: no map face under them within 1000, the ponytail above), the pier's wave
  by eye, IceVolcano's and IceMountain's floaters, LavaHomeFloaterB (a column: the test cannot stand on it).
- The far camera's audience (fix/803-far-camera-mic, #803, 2026-11-19, agent verify-1): in the 2D sections the camera
  is 10000 from Mario (TeresaMario2DGalaxy 1: `cam -2561 -319913 10003`) and se_seq.c's listener is its eye with a
  fixed silence at 5000 (se_start's cull, place's fall-off): no positioned sound was started there (seen with
  XF=-DSE_LOG: nothing after the Boo Mario window's SE_SY_TALK_OK, not SE_OJ_BANEKITI_REPEL at a Repel). Petari:
  AudCameraWatcher::movement sets the mic at the camera and setFarCamera(getFovy() < 20), and
  AudAudience_withSetting::calcVolume_ / calcDeltaPriority_ take three times the far distance with mFarCamera.
  se_listener takes the fovy: under 20 the far distance is 15000 (the cull and the fall-off). ponytail: JAIAudience's
  curves stay the linear fall-off (the mark in place()). No repack.
- TrickRabbitFreeRunCollect, part of #732 (feat/trick-rabbit-collect-class, 2026-11-19): SnowCapsuleGalaxy's only
  star had no class. trick.inc `snc_*` (NPC/TrickRabbitSnowCollect.cpp: Wait, the start wipe and talk, WaitHideSnow,
  Start with the timer and its counter sounds, the failed and the success demos, TakeOutStar, AppearPowerStar) and
  `snr_*` (NPC/TrickRabbitSnow.cpp, its three TrickRabbitFreeRunChild rows: WaitSnow, StartHideSnow, Vanish to its
  隠れ位置, HideSnow until its SW_A or the SnowFloor uncovers it (snow_floor.inc: ACTMES_ASK_HIDDEN_BY_SNOW /
  NOTIFY_DISCOVER_SNOW), AppearFromSnow with its AppearSmoke, Runaway, BlowDamage, Caught, GiveUp). The timer is
  BombTimerLayout (menu.c `menu_bomb_timer_*`; new `menu_bomb_timer_danger`: mDangerTransFrame, 20 s here), moved by
  `snc_nerve` outside demos (a demo moves only its own actors). Test: plain with `XF=-DTRICK_TEST`
  SnowCapsuleGalaxy/1 (`snc_test`; a digit in out/tv.txt picks the variant at run time: 2 = nothing caught, the time
  up after 10 s): "snow rabbit collect: nerve n", "snow rabbit row n: nerve k", "trick test" lines. Left out
  (ponytail): SpotMarkLight, the foot prints (SW_B), the Light effect, the star's demo continued from the success
  demo (the port's own star demo follows it).
- MeteorStrike's effects, part of #653 (fix/653-meteor, 2026-11-19): update_meteor emitted nothing. Now, on the
  model's group for the three classes (initEffectKeeper(0, nullptr): MeteorStrike), `MeteorStrike` kept from
  showModel to the break, `MeteorStrikeBreak` at exeBreak, emitEffectColumn's LavaColumn at the ground
  (`LavaColumnAttrDamageFire` on a fire floor, else `LavaColumnAttrDefault`, the ground's normal up); a shown
  MeteorStrikeEnvironment out of the screen is killed (exeMove). ElectricRail's demo Disappear plays
  SE_OJ_ELEC_RAIL_VANISH (still gone at once: no 20-frame shrink). Test: `meteor`. Left of #653: the broken model
  (MeteorStrikeBreak's Break clip), the shadow's growth, ArrowSwitch's lock and push.
- The placed BenefitItemObjs after Petari, #652 (feat/652-benefit-item, 2026-11-19): `benefit_update` gains what
  the audit listed: appear() by arg1 & 15 (0 with arg2: PreEscape; 2 / 3: appearThrowUp, the new Shoot nerve, row_turn
  5; SE_SY_ITEM_APPEAR; arg1 & 0x80 AppearPicture), SE_OJ_KINOKO_1UP_GROW, Escape's RUN_START / the RUN level sound /
  Move effect, arg2 2 fleeing Mario, an item on a rail following it, the fire floor / death area kill (Vanish), the
  600-frame vanish as makeActorDead (no dead switch; the item also came back into view until the next rebind), the
  Wait turn only with _DF (arg0, or out by its switch) and Escape's with arg6 & 4, LifeUp / Invincible dead under
  the Dark comet, BenefitItemInvincible's own bouncing Escape and appearThrowUp, the Glow effect while out (`bi_fx`:
  runEfx's names). tools/jpa.py NAMED KinokoOneUp / BenefitItemObj: the Get / Vanish / Glow / Move effects were asked
  for by those names and never packed (**repack** resident.bin). The step counter no longer wraps to 0 after 18
  minutes (appear() ran again). No new test: `item` (BattleShipGalaxy/2) for the Glow and the take; the rows by
  args: 1-ups that run are in MysteryGravityRoomZone / SnowCapsuleZone / VolcanoPlanetZone, thrown-up LifeUps in
  HellMeteoZone / KoopaBattleVs2Galaxy, the Invincible's bounce in TeresaHouseZone. Left out: arg5 1's appear camera
  demo (出現, a dozen rows), the rail's arg0 speed, an item with arg0 shown before its appear switch, ExplainOneUp is
  there already (io_entry).
- What the cages hold, part of #648 (feat/648-cage-items, 2026-11-19): DummyDisplayModel was not ported, so a
  CrystalCageS / M or a BreakableCage looked empty (the disc places coins, star pieces, Kinopios, Ticos, 1-ups,
  chips, SuperSpinDrivers... in them: Good Egg's DinoPackunBattleZone among them). tools/slice.py: `ddm_arcs` (in
  `morph_arcs`) packs the row's item by its arg7 as a static model "Ddm..." (`DDM`, MODEL_ARC), at its mAnim's pose
  with the new variant "<archive>#=<BCK>" (the whole model at that BCK's last frame: Kinopio / SuperSpinDriver /
  StarPieceDummy Freeze; Kinopio at its arg6 ColorChange frame) (**repack**, every galaxy with cages: all). game.c:
  `ddm_model` / `ddm_draw` (Inst.ddm) draw it on the cage's base matrix at its fixed position less the table's
  offset; no coin (shown or popped) under the Dark comet; the coin pops from where it showed; the S / M stump goes
  to _F8 (the map within 300 x scale, wreck `lo`); SW_DEAD waits 10 steps with a SuperSpinDriver inside
  (`cage_dead_row`); CrystalCageS's body follows Mario's foot on its Y from -40 to 140. Left of #648's CrystalCage
  list: arg2's binder and fall. BreakableCage / Rotate / L are no longer broken by a spin or a hip drop
  (`breakable` 5, as BreakableTrash / BreakableFixation): a thrown shell (`cage_jet_hit`, isMsgJetTurtleAttack) or
  any enemy attack but fire (`explosion_breaks`) breaks them; their star piece (arg7 4) is StarPieceDummy at its
  Rotation pose (DdmStarPieceR, the clip not played). Left of the BreakableCage list: SW_DEAD's timing, the break
  camera demo.
- SwingLight, part of #790 (feat/790-swing-light, 2026-11-19, on top of feat/ufo-base; **not run in PCSX2**,
  syntax check only). TeresaMansionLightA / B (PhantomGalaxy: six, SW_A 9 / 104) and SandRiverLightA
  (TransformationExGalaxy: five) were generic map parts whose rotator waited for SW_A; SwingLight overrides
  initCaseUseSwitchA (its SW_A only brings the light): mp_running does not hold kind 118 back, so the lamps swing
  from the start. Its LightCylinder: the GlaringLight model (slice.py EXTRA: TeresaMansionGlaringLightA / B,
  SandRiverGlaringLightA) drawn on the lamp's matrix once the light is out (statics.inc case 118, `st_swlights_draw`:
  at once without SW_A, for good once it comes on). **Repack PhantomGalaxy, TransformationExGalaxy** (three small
  models more: check PACK_ROOM). Left for #790: the light volume (VolumeModelDrawer), the bloom model.
- UFOBase and SimpleMapObjPush after Petari (feat/ufo-base, #788, 2026-11-19; **not run in PCSX2**, syntax check
  only). The UFOs (UFOStrongA, UFOBattleStageC / D / E: UFOSolid; UFONormalB / D: UFOBreakable; BattleShipGalaxy,
  CannonFleetGalaxy) were generic map parts: a MapPartsRotator about RotateAxis and a rail mover gated by SW_A / SW_B.
  statics.inc `st_ufo`: Wait until SW_B (or none), WaitForPlayerOn with a MoveConditionType, then Move for good (the
  mover started: `st_floater_rail` lets update_railers run it only then), the front turned RotateSpeed x 0.01 degrees
  a frame about world -Y (the other way round than the rotator turned an upright one), the matrix from the placed up
  and that front; UFONormalB's and UFOBattleStageD's level sounds, UFOBattleStageC's start / move / stop SEs, the
  mover's level SE for all of them (`st_ufo_move_se`; it was UFOStrongA's only) and the end SE / rumble / shake for
  them only (it was every class named UFO*: UFOKinoko has its own). UFOBreakable: an explosion within 100 of its
  origin kills it (dead switch; `st_ufo_blast` from explosion_breaks). slice.py packs the MoveLimit collision
  ("<class>#ML") for the six classes (it was UFOStrongA's): **repack BattleShipGalaxy, CannonFleetGalaxy**. No
  LodCtrl. DangerSignBoard (SimpleMapObjPush): its body sensor, 200 at 200 up, pushes Mario (kind 115). Test: plain
  with `XF=-DUFO_TEST` (BattleShipGalaxy/1 or /2): "ufo n (class): nerve .. front .." every 120 frames, at frame 600
  an explosion at each UFONormal*: "ufo n: broken".
  GravityLightA (GravityLight.cpp; KoopaBattleVs3Galaxy's six, each on a rail with SW_B 2 in its row): its rail
  mover starts at init and reads no switch: it no longer waits for SW_B (kind 117 in st_floater_rail). Its
  LightCylinder / light volume: #790.
- SeesawMoveNut after Petari (feat/seesaw-move-nut, #791, 2026-11-19; **not run in PCSX2**, syntax check only).
  SeesawMoveNutB ran as a generic rail mover. game.c `seesaw_nut` (seesaw kind 5, before its rotator in
  update_seesaws): the one axis seesaw rotator (the port's, now with mAngularAccel: `accel`, forceRotateSeesaw1Axis,
  and its Wait nerve: `off`) on a rail; Edge at init (the rail's coordinate 0 though it is drawn at the rail's point
  nearest to its row: `coord` apart from row_coord until it moves), isEnableStart (Mario on the side that turns it
  along the rail): Halfway: the coordinate moved |angular speed x arg0 x 0.01| a frame by the speed's sign,
  SE_OJ_SEESAW_NUT_START, the level sounds ROT_L / M / H (0.001 / 0.1 / 0.2), at an end the rotator ended, a strong
  rumble, the shake, SE_OJ_SEESAW_NUT_STOP; autoBackHome after 180 frames without Mario. update_railers skips it.
  slice.py writes its inertia (RotateAccelType) whole to arg 3: **repack its galaxy**. Test: plain with
  `XF=-DNUT_TEST`: "seesaw nut n: nerve .. coord .." every 60 frames.
- Pole's marks, part of #684 (feat/684-pole, 2026-11-19; **not run in PCSX2**, syntax check only). Pole.cpp's
  DemoAppear (a demo cast's appear action, dx_cast_hook -> `pole_demo_appear`: 60 frames not held, its top rising,
  SE_OJ_LV_POLE_APPEAR while a demo runs; the instance scaled along its up, not its top joint), its push sensor (30
  at its point, Mario on the ground, not in FreeInvalid: update_poles), receiveMsgEnemyAttack with a rider
  (`pole_hit` from mario_attack: he lets go, FreeInvalid, and takes the attack), its ride sensor's tryGetItem
  (`pole_reach` / `pole_body` in collect: 100 at 50 up its point). Left: the top joint (PoleTop) moved instead of
  the model scaled, the NoModel ones' collision (Pole.arc / PoleSquare.arc at its base), isMsgRushCancel. Test: plain
  with `XF=-DPOLE_APPEAR_TEST` (every pole appears at frame 300: "pole n: demo appear", "pole n: appeared").
  The same tryGetItem for Plant (100 where he is on the stalk), Trapeze (130, 70 under him) and Fluff (300 at its
  place): `ride_reach` in collect; SpaceCocoon's is not made.
- NutShipFleetBridge as a PhantomShipBridge (feat/nut-ship-bridge, #794, 2026-11-19; **not run in PCSX2**, syntax
  check only). CannonFleetGalaxy 2's bridge (SW_A 30) was a slice.py POSE class: drawn and collided at MoveA's last
  frame from the start. Now skinned with its Move collision on its joint (slice.py SKINNED_OBJ, KCL_PARTS; POSE is
  empty) and run by update_bridges (ci->bridge for both classes, the table sized by both, "<class>#Move", the clips
  "nutshipfleetbridge/movea", the Move joint the one slice.py marks): its bind pose until SW_A, MoveA with
  SE_OJ_LV_NUT_SHIP_BRIDGE_MV for 55 frames, SE_OJ_NUT_SHIP_BRIDGE_ED and the shake at 55 (..._ST for MoveB: it has
  no MoveB clip nor SW_B). PhantomShipBridge's riddle SE no longer plays with Mario dead (isPlayerDead). **Repack
  CannonFleetGalaxy**; with the old pack the bridge stays as it was (not skinned: update_bridges skips it).
- Small gaps of the class audit, 2, part of #653 (fix/653-small-gaps-2, 2026-11-19; **not run in PCSX2**, syntax
  check only). IronCannonLauncher no longer waits for its SW_A (update_shells: IronCannonLauncher::exeWait does not
  test it and its Relax nerve is never set; CannonFleetGalaxy 1's four have SW_A 10: they fire from the start now);
  the shot cadence as the nerves give it (the Point every interval + 3 frames, the Launcher interval + 2; it was
  interval + 1). FirePressureRadiate's cannon sensor (70 at Cannon1's (40, 0, 0)) pushes Mario (update_fpressures).
  Checked and not gaps: SpaceMine's Appear SEs (the nerve is never set), Rabbit's HOP / CHANGE SEs (no placed row
  has the rail behaviour, arg1 0), SE_OJ_SMN_VOLC_COL_S_BREAK (SubmarineVolcanoSmallColumn is placed nowhere),
  SE_OJ_PLANT_MARIO_UP_START (only stopped), SE_SY_PLAYER_LEFT_DEC (menu.c plays it).
- Sound gaps, a batch of map objects, part of #15 (feat/15-sound-gaps-6, 2026-11-19; written without the emulator:
  **not run in PCSX2** until its PR says so; docs/sound-gaps.md after `tools/sndgaps.py`: 67 names left before it).
  Each with the piece of its class that was missing: TreasureBoxCracked's gold box (`tbox_open(in, how)`: a thrown
  shell is refused with Shock, SE_OJ_TERAS_BOX_GOLD_REFUSE and SE_SY_FAILURE_1; the GoldenTurtle, ATYPE_SPECIAL_WEAPON,
  opens it: it never opened); WarpPod's SE_OJ_WARP_POD_ACTIVE when its delay runs out (a shown one);
  PunchingKinoko's requestEnemyBlow (another one's swinging head on a waiting one: 25 away,
  SE_OJ_PNC_KINOKO_HIT_SELF; its Hitted nerve is never set in Petari); PhantomTorch / PhantomBonfire's burn level
  sounds (SE_OJ_LV_PHANTOM_TOACH_BURN / SE_OJ_LV_BONFIRE_BURN: update_torches played neither);
  LavaBreakColumn::control (`lbc_control`: the LavaColumn effect and SE_OJ_LAVA_COLUMN_FALL_ED once its foot is
  under the map); UFOBlueStarCupsule's SE_OJ_LV_UFO_BLUE_STAR_MOVE while its rail mover works;
  QuestionBoxGalleryObj (statics.inc `st_qbox`, ST_QBOX: QuestionBoxMoveStepA / B / C were still models: OnWait /
  OffWait by arg0, SW_A: SE_OJ_Q_BOX_LIGHT_ON and On, SW_B: SE_OJ_Q_BOX_LIGHT_OFF and Off; tools/slice.py
  SKINNED_OBJ for their On / Off clips: **repack** the galaxy with QuestionBoxZone). Not gaps: SE_OJ_SANDSTORM_BIND_END
  (Petari's ptmf test always plays the S one), SE_OJ_PLANT_MARIO_UP_START (only stopped), SE_OJ_CRYSTAL_CAGE_S_DAMAGE
  (the two-hit path is the L cage's), SE_OJ_SMN_VOLC_COL_S_BREAK (SubmarineVolcanoSmallColumn is not placed).
- Caretaker's talk and its tidy-up mission, part of #732 (feat/732-caretaker-mission, 2026-11-19; written without the
  emulator; its one run is at the note's end): a Caretaker had no talk at all (no talk class). Now talk
  class 14: every Caretaker talks (its balloon 150 up), with branchFuncComet / eventFuncComet (`care_branch` /
  `care_event`: the purple coins had; its TakeOutStar, forceKillPlayerByGroundRace, setMessageArg). The ones with
  arg0 neither -1 nor 1 (BombTimeAttackZone in BattleShipGalaxy, BombTimeAttack2Zone in CannonFleetGalaxy: 30 s,
  SW_A 30, SW_B 22) run the mission (`care_update`, CareTaker.cpp:344-546): Wait, PreTalk (Yes: the demo
  ゴミ掃除タイムアタック), PreWipeOut / PreWipeIn (Mario at バトルシップ・タイムアタック前位置, the BombTimerLayout out),
  PreWait, CountDown, Tidy (the timer, its counter sounds; SW_A on or the time up), Runaway, PstWipeOut (the
  BreakableTrash of its group killed or out again: `care_group`), PstWipeIn, PstWait, PstTalk (branchFuncStar on
  SW_A; its TakeOutStar by the talk's event: `care_takeout`, `care_took` lets its star out), AppearedStar;
  offPlayerControl (`care_ctrl_off`) and Mario's Watch (`care_puppet`). tools/slice.py: the mission Caretaker's
  PStar (morph_arcs) and its star's declarer (declare_stars) (**repack** BattleShipGalaxy, CannonFleetGalaxy). Test:
  plain with `XF=-DCARE_TEST` (the talk skipped as Yes, a trash made dead every 30 frames; `=2`: none, the time runs
  out): "caretaker row n: nerve k", "care test" lines. Left out: the talk camera's own calls, its rail, the clipping
  calls, the emitters' forced delete; who turns SW_A on (the zone's switch logic on the trash's dead switches) was
  not checked.
- PUT_SCRIPT, a test hook (test/put-script, 2026-11-19): with builds at 30 minutes, one ELF for many checks. A plain
  build with `XF="-DPUT_TEST=X -DPUT_FILE -DPUT_SCRIPT"` reads the other lines of host:put.txt (out/put.txt; line 1
  the class as before), frames counted from the put: `nth K` (the K-th row of the class), `up N`, `hold N` (held
  there N frames), `again N` (put there again every N frames), `sw ID [T]` (the stage switch ID of the row's zone
  on), `pad T MASK [LEN]` (s square, x cross, r R1, l L1, z R2), `stick T X Y LEN`. Test code only (game.c
  put_test). Seen in PCSX2: OceanRingGalaxy/2 with FireworksA / up 600 / hold 3000 / sw 17 30 (`put script f 30:
  switch 17 of zone 1 on`).
  plain with `XF=-DCARE_TEST` (Mario put before it once he is free: its zone sleeps on SW 1011 until he is in it;
  the talk skipped as Yes, an explosion at one trash every 30 frames; a digit in out/tv.txt picks the variant at
  run time: 2 none, the time runs out; 3 the real talk answered Yes by the pointer; 4 No; a scene with only plain
  Caretakers: Mario before the first, A tapped): "caretaker row n: nerve k", "care test" lines. Left out: its
  rail, the clipping calls, the emitters' forced delete. SW_A (30) is the zone's GroupSwitchWatcher (arg0 15, SW_B
  1: the 15 trash's dead switches 1 .. 15), already ported. Run of 2026-11-19 evening (one, before the last fix):
  nerves 0 -> 2 -> 3 -> 4 -> 5, the timer at its limit, SW_B on; then "no GeneralPos": the names
  バトルシップ・タイムアタック前位置 / ...後位置 are 51 bytes, the GPOS field keeps 47, so Mario stayed where the test
  put him, missed and the scene began again. Fixed after it, **not run**: `scene_gpos` compares the 47 bytes kept;
  also added after Petari and **not run**: startNPCTalkCamera's 1.3 distance at the talk's start and after the
  mission (`tk_npc_camera`), endNPCTalkCamera at the first wipe, the timer still while a demo runs. Tidy, the trash,
  SW_A, the talk after the mission, the TakeOutStar and the star, the Yes / No talk, a plain Caretaker's talk:
  **not seen yet**.
- Per-class tables out of bss, 4 (perf/tables-arena-4, #729, 2026-11-19; the rule: the note of #630 below):
  ocean_ring.inc's tube buffers (`or_alloc`: `or_pos` with an OceanRing / OceanRingAndFlag / WaterRoad / TrampleStar
  placed, `or_uv`, `or_tri` and or_mesh's `or_c1` / `or_c2` with one of the first three; 66 KB), snow_move's `xs` /
  `ys` / `ws` (32 KB; `snow_xs` ..., snow_init with a SnowFloor), SeaGullGroup's `ggs` (20 KB; `gg_alloc`), Onimasu /
  OnimasuPivot's `onis` (16 KB; `oni_alloc`), Mogucchi's `mhills` (15 KB; `mhill_alloc`: the whole table, it is keyed
  by the walker) and NoteFairy's `notes` (12 KB; notes_spawn). memcheck: 163640 B of bss gone (_end 11815040, 112512 B
  before the region loses a step, the region 19456 KB; main's code had grown 71 KB meanwhile); route EggStarGalaxy/1
  (NoteFairy) f 4281. Arena at boot: OceanRingGalaxy/1 3202 KB, SnowCapsuleGalaxy/1 3033 KB, HeavenlyBeachGalaxy/3
  (gulls, Onimasu) 3156 KB, ReverseKingdomGalaxy/1 (Mogucchi) 2999 KB, PhantomGalaxy/3 (TrampleStar) 4613 KB of
  5376 KB; each ran 45 s, the objects not driven. Left: plant_pose / stone_pose's shared `Anim a` (24 KB each: plants
  are in most galaxies, the arena would pay nearly everywhere), `wp_done` (8 KB, its sizeof is read), `rbms`.
- Small gaps of the class audit, part of #653 (fix/653-small-gaps, 2026-11-19, agent audit-a; **not run in PCSX2**):
  ElectricBall::attackSensor's sendMsgPush (update_eballs: a ball touching Mario pushes him whenever the electric
  attack is not sent: before SW_A, during the 90 frames of Attack, or refused); BallRail's onCalcGravity (tamakoro.inc:
  its gravity where it is, each frame); CoconutTreeLeaf's first wind at once (mWindStartStep 0); FlipPanel's
  checkPlayerOnTop: Mario rising in a jump after one frame on a panel flips it (update_flips). The rest of #653 stays
  open (MeteorStrike's cadence and effects, ElectricRail's demo vanish, ArrowSwitch's lock and push, the placed
  KeySwitch's appear, LavaBreakColumn's SE, MapObjConnector, the chips' cannot-get time).
- UI audit, second pass (fix/ui-audit-pass2, #767, 2026-11-19): every SE / BGM, animation and message name the
  remaining Screen classes spell, checked against the port (docs/ui-audit.md: "ok by names"; ScenarioSelectStar, the
  save sequence and PowerStarList's nerves read line by line). Missing and added: InformationObserver's Type_LifeUp
  and Type_OneUp (game.c io_*: the information window after the first life-up mushroom's demo and at the first 1-up
  mushroom, their flags; Luigi's life-up text), FileSelectItem's SE_SY_LV_FILE_SEL_MORPHBLUR (the first 40 frames
  of its change nerves); the placed 1-up mushroom now goes through request_one_up (the 1UP board: #685 had only the
  run-time ones). The rest the check found is Wii-only (the manual, the Mii windows, NAND errors, the capture) or
  layout effects. Test: `item` (X pressed every 150 frames: log `information: InformationObserverOneUp`).
- Mario's ponytail marks, batch 3 (feat/750-mario-marks-3, #750, 2026-11-19): doLanding (MarioJump.cpp:2485 / 2605 /
  2626): no quick landing out of 水上ダメージ中, 中ダメージ着地 for it in the default case, ショート着地 on ground over 8
  degrees (isBlendWaitGround); checkRetain's !isAnimationRun(nullptr) in a jump (MarioMove.cpp:942); isEnableStickWall
  carrying something (MarioActor _468, MarioWall.cpp:366): no wall slide, A at the wall is the triangle jump at once;
  Mario::isCurrentShadowFloorDangerAction (MarioCollision.cpp:1239) with Mario::update's pull (Mario.cpp:1758): the
  face under his shadow of another code than his ground's that acts on him (the damages, the jump floors, the sinks,
  Needle, RailMove, AreaMove), 5 or more under his ground's place and ahead: 5 a frame towards it. The stale claims
  of the movement's header (no squat uppercut, 2D, sand, slider, side step) removed. The marks left, by the engine
  piece each needs, are in the PR. Not run in PCSX2 but for the route (star at f 4281) and the fire floor's dance (XF=-DSINK_TEST=10 HellProminenceGalaxy 1: as before).
- TrickRabbitFreeRunCollect, the pack side (feat/751-trick-rabbit-collect-pack, #751, 2026-11-19, agent npc3):
  SnowCapsuleGalaxy's collector (Petari TrickRabbitSnowCollect) has no model; its three rabbits are the
  TrickRabbitFreeRunChild rows of childobjinfo (TrickRabbitSnow: the TrickRabbit archive). slice.py drew a rabbit at the
  collector (the factory's archive list) and dropped the children (no archive of that name), and name32 cut the
  collector's clips to `trickrabbitfreeruncollect/caugh` (Caught / CaughtLand / CaughtWait met). Now: MODEL_ARC /
  WAIT_SKINNED / WAIT_ARC TrickRabbitFreeRunChild -> TrickRabbit, clip_key `trfc/<clip>` for its clips over 31
  characters (the engine's gw_play does the same), the collector NO_DRAW + LOGIC with EXTRA PStar
  (createPowerStarDemoModel) and its star declarer (declarePowerStar), TALK_NAME SnowRabbit (children) /
  SnowRabbitCollect. An old pack loads as before (the engine has no code on these rows yet; the class: the next
  note). **Repack: slice_all.py SnowCapsuleGalaxy** (no sound pack: sfxcut already keeps the class's sounds from
  TrickRabbitSnowCollect.cpp / TrickRabbitSnow.cpp). Checked: an overlay slice of SnowCapsuleGalaxy 1 (TYPE has both
  classes, ANIM the 34 rabbit clips and PStar's TakeOutStarTrickRabbit, TALK 432 -> 1872 bytes).
- The comets' layouts (feat/662-sudden-death-comet, #660 #662, 2026-11-19): SuddenDeathMeter (menu.c hm.sudden:
  MarioMeter::initLifeCount with a life of 1 swaps the layout; no Danger / Damage1 / Recover / WaitStart, mAlpha 0.3
  until requestForceAppear's Appear, BreakMeter / ZeroMeter as MeterLayout's), with MarioActor::init's life of 1 in a
  Dark comet's scenario (game.c cur_comet: the current scenario's comet, as CometEventKeeper) and MR::
  executeOnWelcomeAndRetry's requestForceAppearHPMeter; GalaxyCometScreenFilter (csf_*: CometScreenFilter's Color
  at the comet's frame, drawn before the HUD, off at endCometEvent); CometRetryButton (crb_*: after a miss in a
  comet's scenario its PlayerMissLeft, then Yes: the stage again / No: back to the dome; game.c miss_after_wipe);
  BombTimerLayout (bt_*, menu_bomb_timer_*: no host yet, #732). NoteCounter has no layout in RMGE01. tools/lyt.py
  COMMON: SuddenDeathMeter, BombTimer, RetryButton (menus.bin +71 KB). **Repack: lyt.py** (menus.bin). The filter
  is in the code but off and out of the packs (#661 open): it multiplies the frame, lyt.c has no such blend and
  drew an opaque blob (seen in CosmosGardenGalaxy 4). Seen in PCSX2: the retry button in EggStarGalaxy 4 and
  CosmosGardenGalaxy 4 (`comet retry: yes`, the stage again), a life of 1 under the Dark comet. Test: `miss`
  with BOOT=EggStarGalaxy/4 (the retry button: XF=-DMISS_RETRY_YES=0 answers No) or a Dark comet's scenario.
- CollisionArea's AreaPolygon (feat/717-area-polygon, #717, 2026-11-19, agent areas2): the 118 CollisionAreas with
  arg3 not 0 put a DynamicCollisionObj of two triangles on one face of their box (#713 had the push alone). `cpoly_set`
  (AreaPolygon::setSurface, DynamicCollisionObj::createCollision / updateTriangle / updateCollisionHeader): the
  face's quad, 10 wider and farther out unless he is Teresa Mario, as a 236-byte KCL in world space: a prism a
  triangle (its first vertex, the face normal and the three edge normals, its height), thickness 40, one octree
  leaf listing prisms 2 and 1. It starts on face 0 (+X); update_collision_areas moves it to the face hitCheck finds
  Mario nearest when arg3 has its bit (setSurfaceAndSync), and turns it off with the area and while a vanished
  Teresa Mario passes (_58). The parts that are no instance's (Hit.inst -1) are now of two kinds by their sub:
  IceStep's (under ICE_STEPS) and the areas' polygons (ICE_STEPS + the area): `xpart_kcl` gives their KCL to every
  Tri made from a hit, tri_part their matrix (identity), kcl_query_ and kcl_line ask them (`cpoly_at`) after the
  instances: Mario's binder, the walkers, the camera's lines and the shadows meet them as any face. ColPoly: 256
  bytes an area from the scene arena. ponytail: the prisms' attribute (their index, of no table) is 0, a plain
  face; the header's block shift is 30 (one leaf either way). Tests: plain with `-DPUT_TEST=... -DPUT_FILE` and
  CollisionArea in out/put.txt (Mario put 30 before the +X face of the first shown area with a polygon there;
  the first KCL built is asked as the engine asks: "polygon self check row N: sphere hits 2 (prism 2 flag 1 depth
  30), segment prism 1 at 49 / 100"): EggStarGalaxy/2, a plate of the gravity room: one push of 20, then he rests
  against it, "polygon hits 180" a second; HellProminenceGalaxy/1: 81 hits before he falls (three scene restarts
  without trouble). XF=-DGROOM_TEST=1 (EggStarGalaxy/2) walks the corner bridge as before (`ok` from f 1220, the
  same places); the route test (EggStarGalaxy/1, the overlay's CollisionArea rows) gets its star at f 4281.
  Memory: _end +4736 B (memcheck against the tree before it). No repack of its own (the rows are #713's).
- Coin::exeMove for the popped coins, CoinGroup's appear (feat/646-coin-move, #646, 2026-11-19): game.c update_pops
  rewritten after Coin.cpp: the nerve first, with the binder's faces of the last frame (a DamageFire ground past the
  cannot time 30: LavaFall, SE_OJ_FALL_IN_MAGMA_S, kill; a death area: kill; calcRebouond: roof and wall 0.6 / 0.5, the
  ground against -gravity 0.75 from an impact of 2 (else 0) with the horizontal part x 0.5 each grounded frame, the
  port only damped 0.9; gravity x 0.3 and attenuation 0.8 in water, mIsInWater taken at the appear), then the move
  through its binder (m_bind: 55 at 70 along -gravity; it was a sphere of 30 at the coin). pop_add (appearMove): the
  coin starts at the place given (pop_coins put it 50 up), its gravity against its velocity where the place has
  none. FlashingCtrl: flashing from 180 left (it was 120), interval 10, 5 under 90, hidden while (left / interval) is
  even, not in a demo. CoinGroup (CircleCoinGroup, RailCoin, the purple ones) with an appear switch
  (update_coin_groups, PICK_WAIT until then): Appear (step 3: SE_SY_COIN_APPEAR / SE_SY_PURPLE_COIN_APPEAR, the coins
  out) or DemoAppear with an actor camera (出現, 90 frames); arg1 >= 0 the time limit (appearFixTimer: not taken for
  30 frames, flashing, gone after arg1). ponytail: isPressedRoofAndGround (m_bind has no moving parts' reaction),
  CoinSpinBlur (no ItemPull), the demo cast's コイン出現 action. jpa.py NAMED: Coin's LavaFall.
  PCSX2: `box` FlipPanelExGalaxy/1 with XF=-DPOP_LOG: the box's two coins thrown 25 up, falling 1 a frame, each
  landing answering 0.75 (57 down, 42 up), 10 `se+ 00050017` (SE_OJ_COIN_BOUND); `route` EggStarGalaxy/1: star got, f
  4281 (built with #652's branch merged in); XF=-DCGROUP_TEST IceVolcanoGalaxy/1: its eight timed groups (arg1 900)
  out 3 frames after their switch, each with `se? 00000001` (SE_SY_COIN_APPEAR: a new name, in no pack yet). Not
  run: a lava floor, water, a death area under a coin; the groups' 900 frames to their end. **Release: slice_all.py**
  (jpa.py NAMED Coin: every scene.bin's PTCL) **+ sound.py --pack** (the global sound.bin and the galaxies': the three
  new SE names): covered by the full repack.
- JetTurtle's Throwing, a first batch of #649 (feat/649-jet-turtle-throw, 2026-11-19): game.c update_jets after
  JetTurtle.cpp receiveMsgThrow / exeThrowing: _9C the throw vector and the speed _8C + sThrowSpdStraight along it
  (_8C Mario's speed for the plain type, _92 0), its binder 35 at 20 through m_bind (it was a sphere of 60), a wall
  or roof resets it unless its wall code is Rebound (bound(): 0.9 off a wall, 0.8 off a roof or the ground), _9C bent
  to the gravity by sGravityLevel (0.017 / 0.01 / 0.0055) where it changes, no gravity: reset, its pose its velocity
  ahead and -gravity up, the 5000 / 10000 limits from the throw's place (_C0: they were measured from its home); its
  first step's Ignition, Bullet / BulletWater clips and Blur / BlurRed / BlurGold / WaterBlur; held (exeThrowWait):
  CarryWait / SwimFlutterboard and SwimBubble / SwimBubbleRed; Wait's clip at its revival; a hip drop resets the
  waiting shell; the swim type from its colour (arg0: the red one fast, green and gold ATYPE_JET_TURTLE_SLOW; it was
  read from arg1). CocoNut: stopScene(4) at Move's step 1 after a spin. Left of #649, not done: the homing (the eye
  sensor's SearchTurtle target, BulletSearch), JET_TURTLE_ATTACK to the binded faces' map objects, the pull by a spin
  (TakenReserve, SpinBlur*, YRotation), the trample's SE_EM_TURTLE_SHELL_TRAMPLE, the enemy attack's reset, Drop's
  clip, GoldenTurtle's special weapon type and BTK, Mario's speed for _92 from appear()'s gravity test; CocoNut's
  WaitOnBind, reviseFrontVec, the water test point, Watermelon. Test: `build.sh jet` FishTunnelGalaxy/1.
  PCSX2: taken, thrown, reset 0 at a wall 72 frames on, revived (the ELF was built before the last commit: the
  hip drop's reset and CocoNut's stopScene were not run). No repack; memory: about 1 KB.
- Mario's ponytail marks, batch 2 (feat/749-mario-marks-2, #749, 2026-11-19): Mario::damagePolygonCheck on the
  ceiling within 160 of him (Mario.cpp:1728; m_damage_polygon on calcDistToCeil's face: fire, needle, electric,
  PullBack, Death; DamageNormal is MarioSwim::addDamage); checkPressDamage's push off a faced front wall (its
  distance _4E4 x (200 / _72C - 1)) and a side wall (60 x that) with the ceiling under 200 (MarioPress.cpp:43); the
  wade's rings at mGroundPos (the steps) and mShadowPos (standing) and not his place (MarioWalk.cpp:182);
  Mario::playSoundJ's water companion while he wades (kind & 0xC: 水跳ねジャンプ / 水跳ね着地 with ジャンプ踏切 / 着地 /
  尻ドロップ着地: the table and the packs had them); exeGameOverSink's 砂埋まり体 / 手 and 泥埋まり体 / 手 (jpa.py NAMED
  Mario: DieBuryBody / DieBuryHand / DieDeathMudBody / DieDeathMudHand: resident.bin has to be packed again to show
  them). Not run in PCSX2 but for the route (star at f 4281): no test puts him under a damage ceiling, between a
  wall and a low ceiling, or wading.
- CrystalCage / BreakableCage, part of #648 (fix/648-cages, 2026-11-19, agent audit-a; **not run in PCSX2**): CrystalCage:
  arg0 is a bool (mIsBreakObjVisible: only unset leaves the stump; the port tested == 1), an explosion breaks an S / M
  cage in Wait (receiveMsgEnemyAttack; explosion_breaks, its body 130 x scale). BreakableCage.cpp: BreakableCage /
  Rotate / L break like BreakableTrash did (break_inst: SE_OJ_IRON_CAGE_BREAK, the BreakableCageBreak model's Break
  clip once their packs carry it, stopScene 16 with a power star inside (arg7 7), else 6 within 1500, SW_B put off);
  BreakableFixation (CAGE_FIX, 2 placed, had no code): an explosion breaks it (SE_OJ_BREAK_FIXATION_BREAK, its Break
  effect, the dead switch); BreakableCageRotate turns arg0 x 0.01 degrees a frame about its Y (break_boxes); a
  Breakable kind whose SW_B is on is no longer broken by it (they write SW_B; SimpleBreakableObj's rule stays for
  the others). Left in #648: the item drawn inside a cage (DummyDisplayModel by arg7), SW_DEAD's delays, the 破壊
  camera demo, the binder of arg2, and what breaks a BreakableCage (still Mario's spin: Petari wants the thrown shell
  or an enemy attack, #649's shell does not reach map objects yet). **Release: slice_all.py for the galaxies with a
  BreakableCage / Rotate / L (slice.py: BreakableCageBreak with them) or a BreakableFixation (jpa.py NAMED): covered
  by the full repack.**
- GCaptureTarget's own nerves (feat/647-gcapture-target, #647, 2026-11-19, agent audit-a): game.c update_gcap_targets
  after GCaptureTarget.cpp: Wait (the Wait clip's rate, mStarAnimSpeed, down 0.05 a frame to 0; no effect), Pointable
  with Mario within arg1 / 2500 (the TouchAble burst, TargetLight kept, the rate up to 0.5), HitPointer while GCapture
  holds its request (TargetLight + Touch, SE_OJ_LV_MAGIC_PNT_G_POINT, the rate up to 1), Active (React, TargetLight +
  Active), releasedTarget back to the Wait clip. GCapture's request (gcap_req: mTarget, asked with A not held, dropped
  30 frames after the last pointing) is what A's trigger captures. SW_B kills a target. appear() (gcap_appear: its
  SW_APPEAR at its first shown frame, or its demo's appear action): SE_SY_GCAPTURE_APPEAR, hidden, the 出現 demo and its
  actor camera when it has one, step 30 shown with the Appear clip and SE_OJ_GCAPTURE_APPEAR, past 150 Wait. GCapture:
  no release in Hold while its binder touches an InvisibleWallGCapture (ACTMES_IS_NO_BREAK_G_CAPTURE: gcap_nobreak);
  off an AnmModelBindMove (TeresaRacePartsB) 25 along the collision's normal (tryAddVelocityReflectJumpCollision), and
  that object starts its Move (isOnStartAnmTrigger) and sets its SW_B. Left, marked ponytail: the Switch BRK's far /
  near colours (one baked model), the target's rail, the group's movement request. Test: plain with
  `XF="-DPUT_TEST=GCaptureTarget -DSE_LOG"` (EggStarGalaxy/1: frame 300 the targets' appear switches put on, "gcap
  test: ...", "gcap target row n: nerve k"). No repack.
- Mario's ponytail marks, batch 1 (feat/742-mario-marks-1, #742, 2026-11-19): damageFloorCheck / damageWallCheck as
  MarioDamage.cpp:243 / 301 (m_damage_floor / m_damage_wall): the ground's fire and needle codes only when
  checkCurrentFloorCodeSevere holds, DamageNormal off the ground's normal (it was his up), PullBack (16) doRecovery,
  the Death code as forceKill(3); the wall check every frame (it ran only on the ground, on the body sweep's wall)
  on checkAllWall's walls, the Rebound wall code (6) first: doFlipJump off its normal, and with mDrawStates._10 on:
  MarioFireDance::start / impact go off the wall only then (they did whenever a wall was touched). tryDrop
  (MarioJump.cpp:994): the carried move (_184) across the gravity goes into the jump (a tenth when it points at his
  ground place), _428 15 after the slope slides' clips, the Bee's timers, ショート着地 keeps the slide; _340 is read
  nowhere. doFlipJump sets the jump kind 3. PCSX2: a plain build XF=-DSINK_TEST=10 HellProminenceGalaxy 1 (put on a
  DamageFire floor): the dance takes a life at each landing on it, at the last `mario down (non stop)` and he dances
  on under the layout and the wipe, then the stage again. The route's star at f 4281.
- BumpAppearPlanet (feat/703-bump-appear-planet, #703, 2026-11-18): MapObj/BumpAppearPlanet.cpp in
  `engine/src/bump_appear_planet.inc` (update_bump_planet): RabbitMoonZone's planet (ReverseKingdomGalaxy). Its SW_A
  on: BumpOut (BumpAppearPlanetPush, SE_OJ_BUMP_APPEAR_PLN_OUT, its B collision on); off: BumpIn (BumpAppearPlanetPull,
  SE_OJ_BUMP_APPEAR_PLN_IN), Wait at the clip's end (B off). Its B / C collisions on the joints of those names:
  `tools/slice.py` SKINNED_OBJ, KCL_PARTS, JOINT_KCL_INDEXED. Its nerve in row_turn / row_step. Its clips' keys cut to bumpappearplanet/push and /pull (slice.py clip_key: the full names met at 31 characters). Test: plain
  `XF=-DBUMP_TEST` (ReverseKingdomGalaxy/1: Mario over it at 900, its SW_A on / off every 300 frames): in PCSX2 the nerves follow the switch with the skin's pose in; **the clip's end, the B collision and the skinned planet's look were not seen** (the first runs left Mario away from its zone). ponytail: the switch is read each frame, not listened to. Cost: under 1 KB of the ELF (update_bump_planet, no state of its own); memcheck on a plain build of main with the six classes of this batch: no FAIL, region 19200 KB, 102784 B left before it loses 256 KB; route test with them: star got. **Release: slice_all.py
  ReverseKingdomGalaxy + sound.py --pack ReverseKingdomGalaxy.**
- Mario's death cameras and the forced jump floors (feat/726-death-cameras, #726, 2026-11-19): the stage cameras
  carry neither 昇天カメラ nor 奈落カメラ (only e:引き戻し is in the bcams): MarioActor declares them in code
  (MarioActor.cpp:388: declareGlobalEventCameraDead(0.35, 0x78, 0x3C), declareGlobalEventCameraAbyss). camera.c:
  camera_event_death starts a chunk declared in code (ev_code beside the CAMS event cameras; blend 60,
  CameraManEvent's default), CAM_DEAD is CameraDead.cpp (the eye stays, the watch point and the fovy go to Mario by
  (frame / 120)^4 of what is left a frame: the fovy to atan2(150 / 0.35, his distance)), 奈落カメラ is
  CAM_EYEPOS_FIX_THERE with num1 1. miss() starts them as the nerves do: 昇天カメラ in exeGameOver and with no lives
  left, 奈落カメラ in the Abyss nerve and, with lives left, in the NonStop and Sink ones; a black hole keeps its own.
  Mario::checkAndTryForceJump (MarioJump.cpp:2219, m_check_force_jump): on a floor of code 6 / 0x22 / 7 / 8 (up his
  ground's normal at mCodeJumpPower 30 / 30 / 60 / 100) or 0xB (his last velocity across the gravity at 10, 30 up) a
  free jump is kept and made the frame after (tryFreeJump: m_free_jump), with フリージャンプ and its sounds; hurt, the
  damage status closes, with no life left as a NonStop game over. Code 0x22 is BeachParasol (OceanPhantomCave) and
  ForceJumpPlanetA, 6 BossKameckBarrier (floors.py over ObjectData's .pa). PCSX2 (plain builds): DOWN_TEST 2: the eye
  stays 1681 from him while the fovy goes 45 -> 14.3 in 90 frames (the log; no picture caught it); DOWN_TEST 0: in
  the NonStop and Abyss nerves the camera stays and turns after him (pictures); XF=-DSINK_TEST=34
  OceanPhantomCaveGalaxy 1: set on the BeachParasol he is thrown up (フリージャンプ) and lands 80 frames later. The
  route's star at f 4281.
  The fast build: scratchpad mariostatus/fb.sh (areas2's idea; a mirror per tag, its seed's objects deleted: with them
  a build kept the first build's flags).
- Enemy audit, fourth batch (feat/725-enemy-audit-4, #725, PR #730, 2026-11-19): Kanina's receiveFireBall from a fire
  ball and a thrown shell (kan_fire: doDamageFireBall, not while its sensors are off); Gesso without clipping in Wait
  from step 2 (exeWait). `docs/class-audit-enemy.md`: the rows of the classes compared by clips, sounds, step tests
  and constants (KoteBug, Poihana, Gesso, Snakehead, Mogu, Metbo: equal) and the PCSX2 runs: #693's BombHei carry
  (BH_TEST: taken, thrown, Physics) and #637's AnimScaleController kinds (way 2 starts none of them: see the table).
  Test: built plain, host tests, the route test, memcheck. No repack.
- The domes' room, part of #650 (feat/650-astro-dome, 2026-11-19, agent audit-a; **not run in PCSX2**): AstroDome.cpp
  (game.c update_astro_dome, from dm_msg): the placed AstroDome (its row named after its dome's model) disappears at
  SelectStart (collision off at once, hidden after the Disappear BRK's 59 frames) and appears again at SelectEnd (a
  rebind: shown, collision on); the BRK's fade is not drawn. AstroDomeGalaxySelector's SW_A: on at init, off at the
  select's start, on at its end (adome_selector_sw). AstroDomeBlueStar's BindTraction plays
  SE_OJ_LV_MAGIC_PNT_G_PULL / POINT. Open in #650: AstroMapObj's Revival / Open nerves, the blue star's Appear nerve,
  clips and ribbon, MiniatureGalaxy's effects and plates.
- MapPartsRotator's RotateAccelType 1 (feat/735-rotator-accel, #735, 2026-11-19): DarkHopperRotateStepA / PlanetA
  (DarkRoomGalaxy), TeresaMansionLightA / B (PhantomGalaxy), SandRiverLightA (TransformationExGalaxy) turned at
  constant speed. rotor_step now eases them as updateVelocity: the speed grows by _18 x _18 / RotateAngle a frame up
  to the half way and falls back after it, StopAtEnd when it is back to 0 (RotateStopTime frames), then restartAtEnd
  (RotateType 1: the other way; 0: stopped). mIsOnReverse (the speed's sign changing, as Petari compares it: at the
  first and last step of a swing the negative way) plays the StageEffect start SE from MapObjActor::control, on a
  name with the TYPE flag of #734 (none in an older pack). State: RotAcc, a table of the scene's rows from the
  arena. Test: `XF=-DROTACC_TEST` (their switches on at frame 600, angle and speed logged).
- StarPiece's ToTarget (feat/736-starpiece-totarget, #736, 2026-11-19): a piece the pointer is on within 15000 of
  Mario was counted at once. Now goToPlayer: PICK_FLY (shown, not taken by touch) and a PieceFly slot (32, from the
  arena): SE_OJ_STAR_PIECE_FLY (_W in water), _98 0.02 + 0.01 and _9C + 0.03 a frame, _8C turned towards his centre
  by _98 of the angle, its velocity _8C x (_9C x 85 + 1) plus Mario's along it, StarPieceGetBlur; touchPlayer within
  160 (the count, StarPieceGet, the rumble), ToPlayerEnd (to his centre over 10 frames). jpa.py: StarPieceGetBlur
  named for StarPiece. Test: `XF=-DPIECEFLY_TEST` (the nearest piece sent every 240 frames). ponytail: no
  StarPieceTouchLight / GetAble, no spin or shrink of the model, isResetChasingStarPiece; SpinDrained (Mario's
  tryTornadoPull / tryCoinPull: ACTMES_ITEM_PULL while swimming or in his mode 7) is not ported. **Release:
  resident.bin + resident_luigi.bin** (jpa.py NAMED StarPiece: StarPieceGetBlur) **+ sound.py --pack** every galaxy
  (SE_OJ_STAR_PIECE_FLY / _W are new in game.c).
- MapObjActor::appear (feat/734-appear-se, #734, 2026-11-19): a map object shown by its SW_APPEAR (also when it is on
  at the start: syncStageSwitchAppear) or by its demo's appear action emits its Appear effect, plays its StageEffect
  start SE (not DarkHopperRotateStepA) and, with mIsAppearRiddleSE, SE_SY_READ_RIDDLE_S (update_appears; a byte a
  row from the arena). Which names: tools/mapobj_flags.py reads Petari (the factory's class, its base chain up to
  MapObjActor with no appear() of its own unless it calls up; an init with setupInitInfoSimpleMapObj / setupSeAppear
  not undone later, nor by setupInitInfoTypical's cNoAppearRiddleSENameList): 428 names, 309 with the chime
  (SimpleMapObj, RotateMoveObj, RailMoveObj, SimpleEnvironmentObj, SimpleBreakableObj, SimpleSeesawObj ...).
  slice.py writes the two bits to the last byte of the name's TYPE entry (names up to 30 characters); a pack sliced
  before has 0 there and plays nothing, as before. SimpleTimerObj keeps its own effect and SE (st_timer). Test:
  `XF="-DAPPEAR_TEST -DSE_LOG"` (three hidden rows' switches on at frame 900: "appear: ..." lines). ponytail: a
  setup made in a helper the init calls is not followed. **Release: slice_all.py every galaxy** (the TYPE flags).
- RainCloud (feat/692-raincloud, #692, 2026-11-18): 69 placed (OceanRingZone layers C / D, ReverseForestHomeZone),
  generic rail parts before. update_rainclouds after RainCloud.cpp: Wait / Appear / Disappear / End / SoftTouch /
  HardTouch (Mario falls through a cloud for 60 frames unless he is a bee; OnBee under a bee; Disappear at its rail's
  end, End back at the start until its whole group is there, Appear with THUNDER at 140), the rain (its length from
  the ground under it up to arg0, the Splash and Line10 / Line20 effects, SE_OJ_LV_FOREST_RAIN; the
  RainCloudCylinder model on the Shadow joint is written (rc_draw) but off, `XF=-DRAINCLOUD_CYLINDER`: it came out an
  opaque dark column in ReverseKingdomGalaxy 3), the drop_water sensor (a bee's form washed away). Its state
  (RainCloud, 60 B a cloud) comes from the arena at game_init (row_table), no static table and no Inst field.
  Its end is read from the rail mover's coord (main's MapPartsRailMover stops at the end, then starts over). slice.py: RainCloud
  skinned (its four clips, its AutoEffectList rows), RainCloudCylinder its EXTRA model. Test:
  `XF=-DRAINCLOUD_TEST=k` on a plain build (Mario dropped on the k-th cloud; nerve changes logged). Seen: HardTouch
  (OceanRingGalaxy 5, ReverseKingdomGalaxy 3), the rail clouds' Disappear / End / Appear and the rain's length
  (ReverseKingdomGalaxy 3); not seen: a bee (SoftTouch, the wash), the effects, a posed cloud's Appear. ponytail: no BPK
  colours, no LOD model, no shadow volume, ACTMES_PUDDLE_TOUCH_GROUND not sent, the projection read every 8th frame
  and (with the effects and the rain's sound) only in view. **Release: slice_all.py** OceanRingGalaxy and
  ReverseKingdomGalaxy **+ sound.py --pack** for them (the four RainCloud SEs are new in game.c).
- ViewGroupCtrlCube (feat/718-view-group, #718, 2026-11-19, agent areas2): the last placed manager of
  AreaObjContainer's table the engine did not read (624 cubes in 97 stage archives; 9365 rows carry a ViewGroupId:
  coins, star pieces, enemies, NPCs, map parts; no planet does). Pack format: a new chunk **VGRP** in scene.bin
  (u32 n, n x {u16 row, s16 ViewGroupId; bit 14 a planetobjinfo row}), and the cubes' rows through slice.py LOGIC; a
  pack without the chunk (every pack before this repack) has no groups and plays as before (vg_init). `vg_update`
  (ViewGroupCtrl::update, keep_effects): each cube holding Mario turns its group (arg0) on: _0 in view, arg1 1 / 2 /
  3 the LodCtrl's high / middle / low model forced, arg1 4 not in view and hidden. `vg_of(row)`: obj_clipped and
  the walkers' ClippingJudge call take far level 0 (no far clipping) for a row whose group is in view
  (ClippingActorInfo::isJudgedToClip); `vg_hidden`: an instance of a hidden group is not drawn when its class has
  a LodCtrl (LodCtrl::hideAllModel): the NPCs (clipcls 1), BeeFlowerHover, planets. ponytail: the port has no
  LodCtrl, so the forced high / middle / low models do nothing and the other LodCtrl holders (UFOBase,
  LavaStrangeRock, MapObjActor's planet LOD...) are not hidden; far level 0 reaches only what the port clips by
  ClippingJudge (NPCs, walkers, SuperSpinDrivers: the rest is drawn by the port's own distances). Test: route with
  `XF="-DVG_TEST -DPACKS_OVERLAY=<overlay>"` ("view groups: n on id:flags" when the count changes): EggStarGalaxy/1 on
  the old packs, the star at f 4281; with its scene sliced anew (163 VGRP rows) the groups go on and off along the
  flight ("2 on 1:3 13:3" ... "0 on") and the star is at f 4281 again. Not seen: a hidden group (arg1 4: 42 cubes).
  Memory: about 1.5 KB of code, 2 bytes a row from the scene arena with the chunk. Repack: every galaxy.
- UI audit, SysInfoWindow and the sub meter (fix/679-sysinfo-abutton, #679 #707, 2026-11-19): menu.c si_* gets
  SysInfoWindow's mIconAButton (an IconAButton at AButtonPosition: openWithoutMessage when a Type_Key window appears,
  term at Disappear's first step, killed, moved and drawn with the window: the save's done / error windows had no
  A button; Iab's type moved above SysInfo). SubMeterLayout::control places FlyMeter / AirMeter from getPlayerPos:
  game.c gave menu_submeter_update Mario's centre (MeterLayout's point), so it sat higher. Test: `miss` (the game
  over's save, its done window). Three more IconAButton instances a scene (arena).
- Per-class tables out of bss, 3 (perf/tables-arena-3, #709, 2026-11-19; the rule: the note of #630 below):
  CoconutTreeLeaf's `lfs` (52 KB; `lf_alloc`, row_table), the FishGroups' `fgs` (29 KB; `fg_alloc`: a group a
  FishGroupA..F row), the WaterPlants' `wplants` (44 KB; game_init: arg0 or 16 plants a row, `wplants_cap`, at most
  MAX_WPLANTS) and sth_draw's vertex / index buffers (36 KB; `sth.dpos` / `.didx`, sth_init). memcheck: about 160 KB
  of bss gone (_end 11907328, 20224 B before the region loses a step, the region 19456 KB: three steps over the
  11:50 baseline with #630 and #657); route EggStarGalaxy/1 f 4281. Arena at boot: HeavenlyBeachGalaxy/1 (leaves,
  fish, water plants) 3121 KB, StarDustGalaxy/3 below. Left in bss on purpose (always in use or not a class's):
  mem.c `arena`, fx.c `pt` / `spr` / `em` (particles), se_seq.c `tr` / `ch`, se.c `upbuf`, render.c `i8_buf` / `quads` /
  `dcache`, gravity.c `wch` / `g_pool` / `bound_c`, mc.c `buf`, gamedata.c `files`, me.c `tpool`, audio.c `rhy`,
  game.c `tkq` (the talk's quads), walker_push_pass's `sen`, `hs_buf`. Still per-class and worth a look when memory
  is short again: `ggs` (20 KB), `onis` (16), `mhills` (15), ocean_ring.inc `or_pos` / `or_uv` / `or_tri` (50),
  snow_floor.inc `ws` / `xs` / `ys` (32), `notes` (12), and the many under 8 KB.
- Banekiti (feat/701-banekiti, #701, 2026-11-18): MapObj/Banekiti.cpp in `engine/src/banekiti.inc`
  (update_banekiti): TeresaMario2DGalaxy's four spring bumpers on their rails. Wait (its Wait clip,
  SE_OJ_LV_BANEKITI_MOVE); Boo Mario touching one of its three sensors (80, 100 apart along its X) is reflected and
  it goes to Repel (a weak rumble and shake, Repel, SE_OJ_BANEKITI_REPEL), Wait at the clip's end. Its nerve in
  row_turn / row_step. `tools/slice.py` SKINNED_OBJ Banekiti (its clips). Test: plain `XF=-DBANEKITI_TEST`,
  TeresaMario2DGalaxy/1: its Wait path runs with its clips in the overlay pack, but **the Repel was not seen in PCSX2** (the test's Mario falls out of that scenario's start and its placement by the bumper did not take). ponytail: no DPDSwoon (the 2P pointer), no star piece hit reaction (AnimScaleController).
  Cost: about 1.0 KB of the ELF (nm update_banekiti), no state of its own; memcheck on a plain build of main with the six classes of this batch: no FAIL, region 19200 KB, 102784 B left before it loses 256 KB; route test with them: star got. **Release: slice_all.py TeresaMario2DGalaxy + sound.py --pack TeresaMario2DGalaxy.**
- LavaProminenceTriple / LavaProminenceEnvironment (feat/705-lava-prominence-triple, #705, 2026-11-18):
  MapObj/LavaProminenceTriple.cpp in `engine/src/lava_prominence_triple.inc` (lpt_*): HellPoolAZone's three wheels
  of fire and HellProminenceGalaxy's seven Environment ones. The appear time (arg1), the turn arg0 / 100 degrees a
  frame about its Y, SE_OJ_LV_PROMINENCE_T_MOVE, the Drop effects on its Head joints (off while out of the view),
  the Triple's attack sensor (80 x scale y on the ring of 1900 at Mario's angle, clamped into a head's arc:
  sNoSensorTable; sendMsgEnemyAttackFireStrong). State in MEM_OBJECTS. `tools/jpa.py` NAMED (the Drop effects).
  Test: plain `XF=-DLPT_TEST`, HellProminenceGalaxy/3: in PCSX2 the three Triples appear on their switch, turn 0.4 degrees a frame, their Drops go on and off with the view, their sensor follows Mario's angle; **the fire hit and the look of the effects were not seen** (Mario was not on a sensor in the run); its level sound answers `se?` (a sound pack to cut again). ponytail: the Head joints' places read offline from the BDLs; no bloom model. Cost:
  about 2.2 KB of the ELF (nm lpt_*), its state in MEM_OBJECTS; memcheck on a plain build of main with the six classes of this batch: no FAIL, region 19200 KB, 102784 B left before it loses 256 KB; route test with them: star got. **Release: slice_all.py resident.bin + resident_luigi.bin** (the effects).
- UI and flow audit, first pass (feat/ui-audit-miss-left, #640 #641 #658 #659, 2026-11-18): Petari's Screen/ classes
  against menu.c / game.c, the table in `docs/ui-audit.md` (ok / fixed / issue / Wii-only / not re-read yet). Fixed:
  PlayerMissLeft (menu.c pms_*: after a miss's wipe the PlayerLeft layout's CenterPlayerLeft over the black screen,
  the lives + 1, at Wait's step 15 the lives with the rumbler and SE_SY_PLAYER_LEFT_DEC, End past 90; not in a
  comet's scenario; game.c miss_event_update asks the stage again once it is dead); GameSequenceProgress's
  SE_SY_TICO_WAKE_PLAYER from the garden to the Gateway (main.c scene_switch: after the load, then 120 frames);
  OneUpBoard (menu.c oub_*: "OneUp" over Mario, game.c request_one_up = MR::requestOneUp with SE_SY_1UP: the 50
  coins' 1-up was silent) and ScenePlayingResult::incStarPiece's 1-up every 50 star pieces; StageResultInformer's
  ShowGalaxyComplete (System_Result009, BGM_GALAXY_COMPLETE: gamedata.c gd_just_complete_galaxy) and
  ShowGetPictureBook (System_Result005 / 008: gd_just_book), its IconAButton and the information window's, the Coin
  pane; game_init keeps the scene start's game data holder over a stage clear (seq_after_clear: the star is set at
  its touch here, so the Observatory's snapshot held it and no "just" check of the result window or the map's
  discover mode could fire); MarioLauncherLayout's Sight (menu.c sgt_*); CounterLayoutController::isPlayerMoving
  (the spring / the Boo / swimming) and isWaitToDisappearCounter; PauseMenu's lower button SE_SY_PAUSE_OFF and its
  failed save. tools/lyt.py COMMON gets PlayerLeft, InformationWindow (it was the ending's only: the result's
  information windows never showed in the Observatory), OneUp, Sight: menus.bin 1031 -> 1067 KB in every scene.
  Test modes: `miss` (log `miss left: 4 -> 3`), `result` (XF=-DRESULT_COMPLETE: the galaxy's other stars first,
  log `result: information System_Result009`). **Repack: lyt.py** (menus.bin; the engine runs on the old one, the
  new layouts then stay off). Not ported, issues: CometRetryButton #660, GalaxyCometScreenFilter #661,
  BombTimerLayout / NoteCounter / SuddenDeathMeter #662, the map in the domes #663, SysInfoWindow's A button #679.
  Seen in PCSX2 (menus.bin from an overlay): `miss` (the wipe, Mario's icon x 3 on the black screen, `miss left:
  4 -> 3`, the stage again, then the game over to the title), `result` with RESULT_COMPLETE (BGM_ASTRO_RETURN,
  BGM_GALAXY_COMPLETE + System_Result009, BGM_HIGH_SCORE, the star pieces, System_Result001 with its A button in
  the dome, System_Result007, the save), `route` EggStar 1 (its star). Not run: the 1UP board and the star
  pieces' 1-up, the Tico's voice (the opening), the Sight (`launcher`), the pause menu's changes.
  ponytail: the load after PlayerMissLeft and before the Tico's voice is not concurrent; no layout effects.
- Enemy audit, third batch (feat/708-enemy-audit-3, #708, PR #710, 2026-11-18): Dossun: update_dossuns raised its
  step before the nerve ran, so a nerve's first frame was step 1 and no `*t == 0` block ever ran: no
  SE_OJ_DOSSUN_FALL_SIGN, no SE_OJ_DOSSUN_LAND, no Land effect, no shake; the step now counts from 0 (raised after
  the nerve), and the landing rumbles / shakes as startRumbleWithShakeCameraNormalWeak (中 within 2000, 弱 within
  3500). BombHeiLauncher: its SW_A listened as on / off edges (onSwitchA: countdown 0, LauncherWait: the bomb at once;
  offSwitchA: Stop). Jellyfish: knockOut (jf_knock) from fire balls, shells, the rainbow attack and explosions.
  Test: built plain, host tests, the route test, memcheck; NOT run in PCSX2 (unverified-2026-11-18.md). No repack.
- TrickRabbit run, Kinopio's Appear (fix/trick-rabbit-run, 2026-11-19): TrickRabbit (CosmosGardenGalaxy 1) seen in PCSX2
  past WaitStart: its talk, the demo run along the arg7 -2 edges with the chase BGM, DemoEnd, Wait, Runaway /
  JumpStart / Jump over two dozen nodes, the catch, "power star appear demo: row 207 (declarer 206 TrickRabbit)",
  GiveUp (Tumble / FallDown / BrakeTurn did not come up in the run). slice.py's SMG_RGPH switch is gone: RGPH, the
  declarer and PStar are always made. trk_test: Mario held by the rabbit until its zone's collision is loaded, put
  toward the nearest graph node (its front pointed off its platform), then kept on the node behind it. Kinopio's
  Appear nerve (kinopio_nerve n 4; appear switch, arg4 not 0): its Change action, the fall by sFallGravity 0.6 /
  sFallFrictionRate 0.98 as a line to the map under its feet (ponytail: no binder, no faceToPlayer), over at the
  BCK's end; not run in PCSX2. **Release: slice_all.py CosmosGardenGalaxy** (RGPH, TrickRabbit's declarer, PStar).
- Trick rabbits (feat/632-trick-rabbits, #632, 2026-11-18): TrickRabbitFreeRun (ReverseKingdomGalaxy 1) and
  TrickRabbit (CosmosGardenGalaxy 1) had no gameplay (a still model, the star out from the start). engine/src/trick.inc,
  on the Gateway rabbits' kit (GwRabbit, rr_state = WalkerStateRunaway, RunawayRabbit's WalkerStateBlowDamage):
  RabbitStateWaitStart (Wait / SmallTurn / HitReaction / Trample / Spin / Pointing / Talk and their sounds) and
  RabbitStateCaught (the 捕まり demo: Caught, CaughtLand, CaughtEvent; Mario's Catch clips, the PStar model's
  TrickRabbitLand / Wait) shared; TrickRabbitFreeRun's nerves (WaitStart, the 逃走 demo, RunawayStart with
  MBGM_GALAXY_02_CHASE, Runaway at 0.7 / 1.5 by Mario's distance, BlowDamage from a star piece, Caught,
  PowerStarDemo, GiveUp); TrickRabbit's (its rail graph: slice.py rgph_chunk bakes the rail and its Path_ID links
  as nodes and edges with their point args, chunk RGPH; DemoRunaway / DemoJump along the arg7 -2 edges, Wait,
  Runaway with selectEdgeRunnaway and the route level, BrakeTurn, JumpStart / Jump on a ParabolicPath, Tumble /
  FallDown / ComebackRoute, Caught with SE_SY_TOTAL_COMPLETE, WaitPowerStarDemo, GiveUp). Both declare their star
  (slice.py declare_stars; trk_star_out lets it out 200 over the rabbit) and wait for their zone's collision
  (w_zone_ground: active from the scene's start they fell through their planet while its zone was loaded low).
  Left: MultiEventCamera (TrickRabbit's demo camera), SpotMarkLight, foot prints, the ThicketJump effect,
  isBindedGroundBrake, the blow from other actors; TrickRabbitFreeRunCollect (SnowCapsuleGalaxy: TrickRabbitSnow /
  TrickRabbitSnowCollect, its clip names are cut at 31 characters by slice.name32) is not ported. Test: plain with
  XF="-DTRICK_TEST -DPACKS_OVERLAY=<overlay>" on ReverseKingdomGalaxy/1 or CosmosGardenGalaxy/1 (Mario put before
  the rabbit, A through its talk, a star piece / a drop onto it, then the catch). Seen in PCSX2: TrickRabbitFreeRun end to end (its talk, the demo and the chase BGM, the star piece's BlowDamage, the catch, the power star appear demo with it as declarer, GiveUp); TrickRabbit only to
  its WaitStart (97 nodes, 109 edges read, it stands on its ground; the test's Mario, put 170 before it, fell off its
  platform, so its talk and what follows were not run). Until they are, slice.py makes TrickRabbit's RGPH, declarer
  and PStar only with SMG_RGPH set in the environment: the release packs leave it as it was. Next: fix the test's
  Mario placement in trk_test, slice CosmosGardenGalaxy with SMG_RGPH=1 into an overlay, run it, then drop the
  switch. **Release: slice_all.py ReverseKingdomGalaxy** (TrickRabbitFreeRun's declarer and PStar).
  the rabbit, A through its talk, a star piece / a drop onto it, then the catch). Seen in PCSX2: TrickRabbitFreeRun end to end (its talk, the demo and the chase BGM, the star piece's BlowDamage, the catch, the power star appear demo with it as declarer, GiveUp). **Release: slice_all.py
  ReverseKingdomGalaxy, CosmosGardenGalaxy** (the declarers, PStar, RGPH).
- Class audit B's own issues, the night of 2026-11-19 (nine stacked branches feat/683 .. feat/669, their PRs in that
  order; `docs/class-audit-b.md` updated). **Treasure boxes** (#683): TreasureBoxBlueChip / YellowChip hold a chip of
  the group arg0 (initBlueChip: counted in the group's total, chip_box_type: SandClockGalaxy's two groups completed
  with four chips of five), TreasureBoxCrackedAirBubble a bubble; the item comes out as exeOpen / exeItemBound move it
  (tbox_item_pos) and is taken once it rests (update_tbox_items, draw_tbox_items). **WaterLeakPipe** (#681): Ice Mario
  trampling its top: Freeze, its IceStepNoSlip (an instance with the step's collision on the Top joint, its Start /
  End clips on a kept Anim, four at once), back to Wait sLifeTime 15 after he steps off. **SandUpDownEffectObj**
  (#665): its six nerves on SW_A / SW_B, checkSandHit against the NoStampSand faces (floor code 30), FallingRock /
  BurySmoke by name (jpa.py NAMED; still in AMBIENT so the effect ids do not move: game.c takes them out of the ambient
  ones). **StarPieceGroup / CoinGroup** (#672, #677, update_pickup_groups): a star piece group's arg5 time limit
  (pieces killed, SE_OJ_STAR_PIECE_BREAK, its dead switch), SW_B drops its pieces (pickup_on hid them, as a coin
  group's), SW_A off keeps them from the pointer, the appear switch going off kills them; a coin group's
  SE_SY_COIN_APPEAR 3 frames after its switch and arg1's time limit (the coins flash their last 180 frames and go).
  **SnowMan** (#666): its seven nerves, the Melt / Down clips, SE, shake, switches as Petari (MeltBody: SW_A and SW_B),
  HeadCol / BodyCol on their joints (it had no collision), the bucket's joint scaled away with the head.
  **SandCapsulePressGround** (#667, statics.inc st_scpress): up and down 3600 on SW_B, its sign, SW_A while it moves,
  Stop when Mario is pressed, DisappearDemo's MoveAway. **Tsukidashikun** (#668): the Sign clip and the four face BVAs.
  **PunchBox** (#680): the order of the two messages settled (MarioActor::attackOrPushPolygons: ACTMES_FLOOR_TOUCH
  then ACTMES_PLAYER_HIP_DROP_FLOOR: the hip drop that lands on it breaks it); explosions sent to the sensor of its
  collision (BombTeresa, the bound SpaceMine) break it. **ShootingStar** (#669): ShootingStarAppear / Blur / Break by
  name. Test hooks: XF=-DTBOX_TEST (SandClockGalaxy/2, /3), XF=-DLEAK_TEST (IceVolcanoGalaxy/1 with IceStepNoSlip in
  the packs). Builds from a mirror on the WSL disk (D:/smg-ps2-wt/auditb-fb.sh), overlay slices from the FAT image
  (auditb-slice.sh). What was run in PCSX2 and what was not: each PR's body and
  D:/smg-ps2-wt/unverified-2026-11-18.md. Left: SpinDriverStart / EndGlow (#669), the Ride classes' marks (#684).
- Mario's miss events (feat/674-miss-events, #674, 2026-11-18): EventAbyss and EventFireDown have their own timelines
  now (PlayerEventAbyss.cpp / PlayerEventFireDown.cpp: the MissLayout at init, the HUD out at 25 / 100, the wipe once
  the layout's Appear is over and 15 frames in, a life at 120), EventDown keeps its own. MarioActorNrvGameOverNonStop
  (forceGameOverNonStop: the last life at a fire dance's or a needle's start, on a fire floor in the dance, frozen or
  paralysed off the ground) no longer holds Mario: the dance goes on under the layout and the wipe, and joins the fire
  run whatever his life (connectToFireRun). MarioActorNrvGameOverAbyss: 奈落ダウン and he drifts on, his last move x
  0.99 + the camera's z x 0.35 a frame. MarioActor::drawPreWipe (startPlayerDownWipe: EventDown / FireDown / RaceDown,
  not sinking, not frozen): a black box over the world, alpha _A6C x 1.75 (224 past 128) of 255, and Mario's model
  once more over it (game_draw: his draw block run again after the effects). menu_miss_anim_end (isMissAnimEnd).
  Test: a plain build XF=-DDOWN_TEST=<k> (1 his last life at a needle's prick, 2 a plain miss, 3 the Abyss nerve, 0 one
  of them by the lives left on each try of the stage); in a route build (XF="-DMISS_EVENTS=1 -DDOWN_TEST=0") off the
  route's stage. PCSX2 (a plain build, DOWN_TEST 0, EggStarGalaxy 1, three
  tries): EventDown: the layout at 45, the wipe at 100, a life at 120, the stage again at 220; the world darkens round
  him (pictures: Mario bright behind the TooBad text). NonStop (doNeedleWithInitialDamage with one life): `mario down
  (non stop)`, the layout at once, he is thrown 660 up by the dance while the world darkens, the wipe at 61 (the
  layout's Appear over), a life at 120, the stage again at 182. Abyss: the layout at once, no darkening, the wipe at
  61, he drifts into the screen (900 in 100 frames). A black hole's miss ran the same timeline.
  ponytail: the death cameras (昇天カメラ / 奈落カメラ) are not started, the game camera follows him through the
  Abyss drift; the blended instances are drawn after the box (not darkened); the freeze model and the water column step
  twice in the pass; setSoundVolumeSetting, startDownWipe's _390 test; doLanding's forced jump with no life left
  (MarioJump.cpp:2294) is not a NonStop game over.
- Class audit B, first pass (feat/654-rail-mover, #654 / #664 / #671 / #680, 2026-11-18): `docs/class-audit-b.md` is the
  table (MapObj N to Z, Map, Ride, Gravity: 174 classes with behaviour, 142 static ones), with what was read line by
  line and what was only checked by its names. **The rail mover** (game.c update_railers, MapPartsRailMover.cpp): its
  speed is worked out when Move starts (the start, a point passed, an end left) from its current point, the one it
  passed last going either way (railer_point: BezierRail::getCurrentCtrlPointIndex), point_arg0 kept where a point
  sets none (a part came back at the speed of the point ahead); point_arg1 eases to it over that many frames
  (updateAccel: 54 placements); point_arg7 1 makes point_arg0 the frames to the next point (calcMoveSpeedTime:
  KoopaVS2's 2D steps); a stop lasts both StopAtPoint nerves (2 x point_arg5 + 2 frames, where it passed the point,
  not on it); closed rails go round (45 placements rode to the last point and back: QuestionBoxMoveStepB,
  AsteroidMoveA, KoopaVS2's square steps); restartAtEnd after the end's stop (MoveStopType 2 jumped first, 3 killed
  first); MoveConditionType 1 waits at each end for Mario to step off and on again (reachedEndPlayerOn);
  SignMotionType 1: MoveStart's 50 frames of shake; RailInitPosType: the rail's place nearest to the placement
  (railer_init; the port started every part at its rail's start). Two arena arrays more a scene (row_rstep,
  row_racc: 6 B a row). slice.py: point_arg7 and path_arg4 folded into the points' arg5 word (rail_arg5),
  SignMotionType in the map part's packed word (bits 26-28): older packs read as before (no sign, no time, the
  nearest place). XF=-DRAILER_LOG prints a part's coordinate, speed and nerve bits every 20 frames. Left: the rail
  rotator (MapPartsRailRotator), the collision shaking with the model in MoveStart, GeneralMapParts' own sign
  motions. **SpaceMine** turns a degree a frame, rides its rail (22 placements stood still), is blown up by a star
  piece shot, by invincible Mario and (arg1 set) by the ground, and pushes Mario when he does not take its attack;
  **NeedlePlant** shaken by a shot, killed by invincible Mario; **PomponPlant** swung by a shot;
  **QuarterRollGravityRoomArrow** (statics.inc st_qrarrow) was drawn still: its RollGravityA / B (Reverse) clips on
  SW_A / SW_B (slice.py SKINNED_OBJ); **StarPieceFlow** rides its closed rail's last part (all 28 are closed: the
  pieces jumped from the last point to the first); **SpiderCoin**'s Touch (it turns), rub and TouchAndApart (the
  pointer back on it within 30 frames) free the coin, not only A; a hip drop that lands on a **PunchBox** breaks it
  (_8C is set by Mario's ACTMES_FLOOR_TOUCH: the port said never); **SimpleBreakableObj**: nothing while its SW_A is
  off (SandUpDownTowerBreakableWallB), IcicleRock and the walls not broken by a hip drop. Run in PCSX2
  (XF=-DRAILER_LOG): PhantomGalaxy 1 (three AsteroidMoveA apart on their closed rail), IceVolcanoGalaxy 1 (the
  IceLavaIsland steps: stops of 62 frames, the ends), BattleShipGalaxy 1 (UFOStrongA's ease 0 to 1, a closed rail).
  Not run in PCSX2: the mines' rails and shots, the arrow, the flows, SpiderCoin, the hip drop on a PunchBox, the
  packs' new bits (D:/smg-ps2-wt/unverified-2026-11-18.md). Issues written: #665 SandUpDownEffectObj, #666 SnowMan, #667
  SandCapsulePressGround, #668 Tsukidashikun's clips, #669 effects never spelled, #672 StarPieceGroup's time limit and
  switches, #677 CoinGroup's time limit, #680 PunchBox's other attacks, #681 WaterLeakPipe's Freeze, #683 the chip
  treasure boxes, #684 the Ride classes' marks.
- CollisionArea (feat/638-areas-named-nowhere, #656, 2026-11-18, agent areas2): 163 placed in 29 stage archives (20
  galaxies), its rows were not in the packs. `update_collision_areas` (CollisionArea::movement, keep_effects) and
  `col_area_hit` (hitCheck): Mario's centre against the centre origin box by a radius (arg2: 50 in 20 of them, else
  his hit radius 60, 100 as Teresa); hit, MR::pushPlayerFromArea (Mario::push, `s350`): from inside along the nearest
  face by the radius and his depth (_40), from outside to the radius off the face's or edge's point when that goes
  along the normal. A vanished Teresa Mario passes (arg1 -1: _58, 5 more of radius until he is out). The corner
  region measures from the corner without the box's centre, as Petari does (it hits only by the world's origin).
  col_areas: the rows in MEM_SCENE (2 bytes an area). ponytail: AreaPolygon (arg3 not 0, 118 of them: the nearest
  face's two triangles, 10 out, as a DynamicCollisionObj: a wall for his binder, the camera and the other actors) is
  not ported, the push alone holds him; addVelocityFromArea's _EA4 and rush hosts but a launch star and the Tamakoro
  not checked. None follows an object (Obj_ID -1 in all). The put test takes its class from host:put.txt
  (-DPUT_FILE: one ELF, a class a run; Mario put PUT_UP along the row's own up).
  Tests of the four notes (#638, #639, #655, #656; one PR), plain with `XF="-DPACKS_OVERLAY=<overlay> -DPUT_TEST=HazeCube
  -DPUT_FILE -DPUT_UP=100 -DPUT_NOCAM -DPUT_HOLD"` and the class in out/put.txt: KoopaBattleVs2Galaxy/1
  DarkMatterCylinder "dark matter 1" (he lives: only the cube kills him) and PlaneCollisionCube "plane col 1";
  HoneyBeeKingdomGalaxy/1 BeeWallShortDistAreaCube "bee short 1", and there "wall shade: row 114 cyl 1 ... dist 201"
  (the ExtraWallCheckCylinder's face found, _208 eased to it); PhantomGalaxy/1 GlaringLightAreaCylinder "glaring 1";
  HellProminenceGalaxy/1 HazeCube "haze: on" at 60 fps, CollisionArea "collision area: row 56 count 0 push 227 349
  242" then count 1 at its face; EggStarGalaxy/2 CollisionArea (a plate of MysteryGravityRoomZone, 0.01 x 0.5 x 0.5:
  the rails of its corner bridges) "count 0 push 50 0 0". With the overlay's CollisionArea rows: the route test
  (EggStarGalaxy/1) still gets its star at f 4281, and XF=-DGROOM_TEST=1 (EggStarGalaxy/2, #557) still walks the
  corner bridge onto the wall (`groom ... ok`, no push on the way). Not seen: SandClockGalaxy/1's ExtraWallCheckArea
  (the area found, "no face within 1000" from the place Mario was put: the cubes there are 6000 wide), the shade's
  fan in a picture (a quarter dark at its centre: not told apart in the still), the haze's wobble (a still), the
  items got through plane_get, Teresa Mario turned back, SE_OJ_RAY_START, Karon / Metbo in the cylinder (no pad, no
  such enemy there in the test). Memory: _end +7936 B (memcheck against the same tree without them). Repack:
  slice_all.py (slice.py LOGIC) for AstroDome, BattleShipGalaxy, CannonFleetGalaxy, EggStarGalaxy, FactoryGalaxy,
  FloaterOtakingGalaxy, HeavenlyBeachGalaxy, HeavensDoorGalaxy, HellProminenceGalaxy, HoneyBeeExGalaxy,
  HoneyBeeKingdomGalaxy, IceVolcanoGalaxy, KoopaBattleVs1Galaxy, KoopaBattleVs2Galaxy, KoopaBattleVs3Galaxy,
  KoopaJrShipLV1Galaxy, OceanFloaterLandGalaxy, OceanPhantomCaveGalaxy, OceanRingGalaxy, PhantomGalaxy,
  ReverseKingdomGalaxy, SandClockGalaxy, TeresaMario2DGalaxy, TransformationExGalaxy; sound.py --pack for
  OceanPhantomCaveGalaxy and PhantomGalaxy (SE_OJ_RAY_START once GlaringLightAreaCylinder is in their TYPE).
- HazeCube's heat haze (feat/638-areas-named-nowhere, #655, 2026-11-18, agent areas2): `haze_update` (HeatHazeDirector::movement,
  Screen/HeatHazeEffect.cpp): with Mario in a HazeCube (9 placed: HellProminenceGalaxy and its zones,
  FloaterOtakingGalaxy, IceVolcanoGalaxy's IceRingB / VolcanoPlanet, KoopaBattleVs3D) the effect appears, its
  ShimmerBoard's BTK from 0; out of it it is killed. ponytail (`haze_draw`): the ShimmerBoard (1600 x 900 at 1000
  before the camera: the whole view) bends the frame behind it by an indirect texture, which the GS has not;
  render_raster_scroll (#492) shifts the frame's rows instead, with the board's numbers: amplitude 1.625 (the map's
  swing 84..136 times the indirect matrix's 0.5 x 2^-3 texels), period 120 (the BTK scrolls the map once down),
  wavelength 216 rows (the map's tile, 400 at 1000, at fovy 45). The cube's distance arg0 (what stands nearer than
  the board is not bent) unused. Such a scene reserves the target blocks (render_target_reserve: less texture
  cache).
- Mario's wall shade (feat/638-areas-named-nowhere, #639, 2026-11-18, agent areas2): ExtraWallCheckArea (8: SandTowerZone,
  WallClimbEX A / B / C) and ExtraWallCheckCylinder (1: HoneyQueenZone), all arg0 1000. `wall_shade_calc`
  (MarioActor::calcViewWallShadowModel, each frame in keep_effects): from his centre along the cube's Z, or towards
  the cylinder's axis (calcCylinderToCenter), arg0 far, the first face of the map (map_line); _208 follows its
  distance (0.9 / 0.1), out of the area it grows 10 a frame to 1000 along the last area's line;
  updateRandomTexture(_208): the two 8 x 8 masks in turn, a texel up 4 with the chance 1 - _208 / 1000, else down 1.
  `wall_shade_draw` (drawWallShade, after his shadow): a fan of radius 100 on that face, black, alpha 128 at the
  centre to 1 at the rim, times the mask. Not on a bee's wall. ponytail: the mask as its mean (no grain), drawn 3
  before the face with the usual depth test (GX: 5 behind it, GX_GREATER); the silhouette of his simple model
  flattened on the wall (viewCalcRef(3)) not drawn; _A08 & 2 (the glass floors' reflection) not in the port.
- Four areas named nowhere (feat/638-areas-named-nowhere, #638, 2026-11-18, agent areas2): PlaneCollisionCube (14 placed;
  Mario::updateCubeCode's _10._6 `m_plane_col`: MarioActor::attackOrPushSensor's else branch, `plane_get` in
  `collect`: a coin / purple coin / star piece out of his reach is got when, flattened along the camera's Z, it is
  within 250 of his depth and on his cylinder), BeeWallShortDistAreaCube (4; updateBeeStickMode's cancel radius
  mBeeWallWalkCancelRadiusShort 300 inside: the comment said it was placed nowhere), GlaringLightAreaCylinder (24;
  `in_glaring_light`: valid by its SW_A, as teresa.inc's ascension asked already of rows that were not in the packs;
  Teresa Mario turned back inside, MarioCollision.cpp:2269; `update_glaring_lights`: SE_OJ_RAY_START when the SW_A
  comes on), DarkMatterCylinder (2, KoopaBattleVs2Galaxy; MR::isInDarkMatter `in_dark_matter`, the cube or the
  cylinder, kills Karon and Metbo: Mario asks only for the cube). area_obj_x(cls, p, sw_a); area_obj's class cache
  40 -> 48. Placed in no stage (every info file of every archive read), nothing ported: ShadeCube, RaceJudgeCube,
  CameraRepulsiveSphere / Cylinder, SunLightArea, PipeModeCube, NinForceWindCube, NinAbyssCube, BigBubbleGoalArea,
  WarpCube, BindEndCube, OnimasuCube. Still unnamed of AreaObjContainer's table: ViewGroupCtrlCube (624 placed:
  ViewGroupCtrl's far clip level 0 and forced LOD for the actors of its ViewGroupId, which the packs' rows do not
  carry) and the guidance cubes (Wii controls).
- LavaJamboSunPlanet (feat/704-lava-jambo-sun, #704, 2026-11-18): MapObj/LavaJamboSunPlanet.cpp in
  `engine/src/lava_jambo_sun.inc` (ljs_*): HellShellZone's sun on its rail (HellProminenceGalaxy). Wait (SW_A on:
  Move), Pause (SW_B on: Move), Move (the current rail point's arg0 x 0.1 a frame, SE_AT_LV_JUMBO_SUN_MOVE; the
  point's arg1 1: Pause; the goal: Wait). Test: plain `XF=-DLJS_TEST`, HellProminenceGalaxy/1 (its SW_A on at frame 1000): in PCSX2 it leaves Wait and moves down its rail at its points' 0.6 .. 0.8 a frame (the Pause at a point's arg1 and its sound's log line were not seen in the run). ponytail: no bloom model, no LodCtrl. Cost:
  about 0.9 KB of the ELF (nm ljs_*, one 56 B state); memcheck on a plain build of main with the six classes of this batch: no FAIL, region 19200 KB, 102784 B left before it loses 256 KB. **Release: sound.py --pack HellProminenceGalaxy** (SE_AT_LV_JUMBO_SUN_MOVE was cut).
- DharmaSambo after Petari (feat/dharma-sambo, #524, 2026-11-19): engine/src/dharma.inc (ds_*), SandClockGalaxy's
  stack of four parts (one placed, SandStormJumpZone, scenarios 2 / 4 / 7, behind SW_APPEAR): WaitUnderGround /
  Appear / AppearImmediately / Pursue / Attack / Hide / HideAppear, SpinHitted (a part blown off), Killed by the
  head, the escape with the head alone, TrampleDeath; slice.py DharmaSamboPartsHead / Body looks, jpa.py NAMED
  DharmaSamboParts. ponytail: the 2P pointer's bind, the parts' BTKs, their shadows. Test
  XF='-DDS_TEST -DTEST_SHOWN=\"DharmaSambo\"' (SandClockGalaxy/2, packs sliced again: overlay): PCSX2, the nerves
  cycle HideAppear -> WaitUnderGround -> Appear -> Pursue -> Hide with 4 parts, no missing clip or effect; Mario's
  spin beside it: "part blown, 3 left", "2 left", then its attack downs Mario. Not seen: the head blown or
  trampled, the escape. Needs SandClockGalaxy and resident.bin repacked (slice_all.py).
- Sound packs: the classes made by plain create functions (fix/sfxcut-create-functions, #698, 2026-11-18):
  tools/sfxcut.py create_classes took a placement's class from the template argument of its create function; 44 of
  the 47 placements made by a plain function (KoopaFunction::createKoopaVs1 / 2 / 3, MR::createDinoPackunVs1 / Vs2,
  createBossKameck1 / 2, createTripodBoss / createTripod2Boss, createExterminationPowerStar / KeySwitch, the
  SuperSpinDrivers, the coins, TamakoroWithTutorial, the Kameck beams, BigBubbleGenerator...) got no class, so
  sound.py's scenario_keep dropped every SE only their class names where the placed name starts no file's name:
  the whole Koopa fight in KoopaBattleVs1 / Vs2 / Vs3Galaxy (31 SE ids answered `se?` in a KP_TEST run of Vs3:
  SE_BM_KOOPA_*, SE_BV_KOOPA_*, SE_OJ_KOOPA_FIRE_EXPLODE...), DinoPackunVs2's battle files, BossKameck2, Tripod2Boss.
  code_index now reads each plain function's body (the class of its `return new X`) and create_classes maps the
  placement to it (selftest: KoopaVs3 -> Koopa, DinoPackunVs2 -> DinoPackun, Tripod2Boss -> TripodBoss, BossKameck2
  -> BossKameck). tools/sndgaps.py: SE_OJ_TSPIDER_COCOON_BOUND is never played (TombSpiderActionCocoon plays it for
  a sender that is no ATYPE_SPRING_ATTACKER; SlingShooter's attack sensor, that type, is the only sender);
  docs/sound-gaps.md regenerated (727 placement names with sound calls, 1482 SE names, 99 not in the port; none of a
  class under src/Game/Boss; new rows outside the bosses: Coin / PurpleCoin). With the rule every boss scenario of
  out/packs keeps all the SE names of its boss's files. PCSX2: KoopaBattleVs3Galaxy/1 with its sound.bin packed by
  this rule into an overlay (XF="-DKP_TEST -DSE_LOG -DPACKS_OVERLAY=wt-seboss"): no `se?` line left in the fight up
  to Lv3 (31 ids before), `se+ 00040174` / `se+ 000501fe` for the stairs' meteors. Its price: 639 SEs for 493 in the
  same SPU budget, caps x 0.40 (4379 Hz) for x 0.49. **Release: sound.py --pack** every galaxy (the full repack).
- TrampleStar (feat/702-trample-star, #702, 2026-11-18): MapObj/TrampleStar.cpp in `engine/src/trample_star.inc`
  (trs_*): the rubber ball of PhantomNestZone (PhantomGalaxy 3; PoyoPoyoPlanetZone's two are in no galaxy). The
  shared mesh as Petari makes it (the cube divided three times: 486 vertices, 768 faces, the LOD's 192, the
  overlaps), the bind on its body sensor (the rate his speed in 30 .. 50, the nearest vertex, not while he moves out
  of it), BindingCapture (10 / 15 frames: the rate on the vertices within 400, x 0.85), BindingShoot (the springs 0.1
  / 0.2, the jump at the capture vertex's zero crossing, x 1.5 with A, its sounds, Jump2; step 120), his matrix at
  the capture vertex, the LOD past 5000. Everything in MEM_OBJECTS (about 24 KB of the scene's arena). Its texture:
  `tools/slice.py` TEX_ONLY TrampleStar. Test: plain `XF=-DTRAMPLE_TEST`, PhantomGalaxy/3: in PCSX2 (overlay pack) the bind, the capture, the shot (he leaves at 26 up), again on each landing, the ball drawn with its texture; its three sounds answer `se?` until the sound pack is cut again. ponytail: drawn unlit
  (texture x its material colour; no actor light, no Mario shadow stage); the divide's edge lookup is a list, not
  Petari's check flag table. Cost: about 6.0 KB of the ELF (nm trs_*); its mesh and state, about 24 KB, in MEM_OBJECTS only where one is placed; memcheck on a plain build of main with the six classes of this batch: no FAIL, region 19200 KB, 102784 B left before it loses 256 KB. **Release: slice_all.py PhantomGalaxy + sound.py --pack PhantomGalaxy**
  (SE_OJ_TRAMPOLINE_LAND_L / BOUND_S / BOUND_L answer `se?`).
- GravityLightRoad (feat/651-gravity-light-road, #651, 2026-11-18): MapObj/GravityLightRoad.cpp in
  `engine/src/gravity_light_road.inc` (glr_*): KoopaBattleVs3Galaxy's five beams. Its body sensor (250 at the foot of
  Mario's centre on the beam's line, 2500 x scale y long) binds him inside its cylinder (390 round the axis): Fall,
  Draw (SE_PM_GRAV_LIGHT_DRAWN_ST, + 2 a frame along its up to 20, 2 a frame towards the axis, his up turned to -up by
  0.2), until its SW_A (the SwitchCube at its top) or 1800 frames: endBindAndPlayerForceJump(up x 2), Disappear, kill
  after 59. State in MEM_OBJECTS. Test: plain `XF=-DGLR_TEST`, KoopaBattleVs3Galaxy/1: bound at once, drawn 20 a
  frame onto the axis, its switch at the top, Disappear, dead (seen in PCSX2; no log line seen for its SE). ponytail:
  the pack carries no joint box (the BDL's read offline) and one BRK track a model: Wait.brk / Disappear.brk are not
  played; the matrix blend is of his up vector. Cost: about 2.8 KB of the ELF (nm glr_*), its state in MEM_OBJECTS; memcheck on a plain build of main with this and the five classes after it: no FAIL, region 19200 KB, 102784 B left before it loses 256 KB. No repack.
- HipDropMoveObj / HipDropDemoMoveObj (feat/621-hipdrop-move, #621, 2026-11-18): LavaObstacleRockShell,
  LavaObstacleRockHomeA and ForestObstacleWoodA (one placed each; still models before) as gap classes (GAP_HIPMOVE /
  GAP_HIPDEMO, update_hipmove): Wait (no clip: Move's first frame held) until Mario's hip drop lands on its collision
  within 225 of its Switch joint (each model's last joint), Move (the Move clip, StageEffectDataTable's start SE, the
  moving shake, its registered demo started, the moving SE up to the stop steps, the stop SE and the riddle chime
  there), Done at the clip's end with its SW_A on. HipDropDemoMoveObj holds Mario (Wait clip) on the Move joint
  while the demo runs. slice.py: the three models skinned (SKINNED_OBJ: the Move clip, the collision on the Move
  joint). GapSt has a third vector (u). Test: `XF=-DHIPMOVE_TEST=k` on a plain build (Mario held over the k-th row,
  a hip drop at frame 900, then the next row). In the test LavaObstacleRockShell's Move was cut short: the drop
  lands Mario in a SwitchCylinder that starts the zone's own demo, and the rock is not its cast. ponytail: no Move
  BRK (the Shell's cracks); a rock whose zone streams out in Move does not finish it. **Release: slice_all.py**
  HellProminenceGalaxy, HoneyBeeKingdomGalaxy **+ sound.py --pack** for them (SE_OJ_LAVA_OB_ROCK_A / S _ON, _MV,
  _STOP and SE_OJ_FOREST_OBS_WOOD_* answer `se?` until then).
- Enemy audit, second batch, and Kiraira (feat/689-enemy-audit-2, #689 / #690, PR #693, 2026-11-18): the table is
  `docs/class-audit-enemy.md`. PackunPetit: a fire ball / the rainbow attack punchDown (packun_hit), a shell with the
  scene stop, the stop only for the spin / kick / shell, a failed attack pushes. Unizo: enemy attacks not from a Unizo
  doBreak (walker_blow), no rainbow kill, doAttack only when taken, UnizoLand's SearchSmoke. KoteBug / Poihana / Gesso /
  Mogu: their own answers to fire balls, shells, the rainbow attack and explosions (kb_hitall, ge_hitall, mg_hitall).
  BombHei (#600's leftovers): held at Mario's HandR (MarioActor::updateTakingPosition: _49C, the FixedPosition (1.8,
  52.51, 39.58) at HandR, + his velocity) with カブ抜き then カブウエイト over his body and 両手投げ at the throw; Thrown
  rebounds off the enemies it touches (calcReflectionVector 0.8, in walker_push_pass); taken, it has no body sensor.
  BegomanSpringHide: its BegomanBaby (one hosted walker a Hide row) out in Shake's first step when dead (50 up, 10
  aside, SE_EM_BEGOMAN_LAUNCH_BABY), only when the pack has the BegomanBaby model (slice.py EXTRA).
  Kiraira (it was an early stand-in: touch, 480 frames down): update_kiraira after Kiraira.cpp, its nerve in
  row_turn's low bits with mEyesOpen / mIsForceDetonated above, mFront its matrix's Z: Wait, FaceToMario (2.8 degrees a
  frame), FaceToMarioAndStare (SE_OJ_KIRAIRA_STARE at step 5), Explode from Mario's touch or spin (an explosion attack
  he takes), a star piece, a thrown shell (force-detonated: the explosion to Mario within its eye's 600, the walkers,
  the other Kirairas: BeExploded, 10 frames), the strong rumble / shake within 3000, Dead 300 with the group's alarm
  (they turn 20 degrees a frame and stare), RecoverSign 120, Recover (60 frames: no clips); down, its body pushes.
  Its Explosion effect once jpa.py names Kiraira (SpaceMine's until then). Left (#691): the model with its clips.
  Test: built plain (EggStarGalaxy/1), host tests, the route test, memcheck; NOT run in PCSX2
  (D:/smg-ps2-wt/unverified-2026-11-18.md). **Release: slice_all.py** the galaxies with a BegomanSpringHide
  (CannonFleetGalaxy: BegomanBaby) and with a Kiraira / KirairaRail (jpa.py NAMED Kiraira: its effects).
- Enemy audit against Petari, first batch (feat/676-enemy-audit-1, #676 / PR #688, 2026-11-18): the enemies read class by class
  against vendor/Petari/src/Game/Enemy (the table: `docs/class-audit-enemy.md`, one row a class with what was fixed and
  what is left). The cause shared by most: `fireball_hit_walkers`, the thrown shell's loop and `walker_blow`'s callers
  ended in a generic kill (Kuribo's smoke and a coin) for every walker kind without a case; Petari has no default, and
  isMsgPlayerHitAll is the spin, the shell, the fire ball, the freeze and the rainbow attack. Now each class read has
  its own case: Kuribo / KuriboMini requestBlowDown, TakoHei requestPunch, JumpSpider HitBlow (js_blow), Takobo
  HitPunch (tk_punch), Karikari tryBlowOut (kari_hitall), BasaBasa PunchDown (bb_punch), Karon Broken from a shell
  (kr_jet) and kill + three pieces from an explosion; Teresa, StinkBugSmall, Meramera, MechanicKoopaMini,
  IceMerameraKing no longer die from messages they do not answer. Beside that: Kuribo / KuriboMini die on a fire floor
  (isBindedGroundDamageFire: the walker's ground code 10); JumpSpider's and Takobo's kick while stunned; JumpSpider's
  EyeLight; Takobo's body pushes Mario (isPlayerExistUp as a direction); Karikari's hip drop release (the landing
  zeroed kari_cling before kari_director ran, so nothing was thrown off), BlowOutStarPiece's sounds, Touch on every
  DPDAttacked; Teresa's filterBind was inverted (GhostThrough walls pass only while it drifts) and its appear nerves'
  endAppear was skipped; StinkBugSmall's step counted so a nerve set by a message starts at its first step (a hip
  drop in DashSignEnd killed it with no Death clip), Panic from a hip drop in Shake; Karon without clipping in
  Pursue, dark matter, SinkDown's attackSensor; BasaBasa without clipping out of Wait / AirWait (it froze out of
  view), Ice Mario against BasaBasaIce; Meramera's and MechanicKoopaMini's push between two done twice, IgnitionForce's
  setVelocityJump; Onimasu's landing rumble / shake distances and FactoryGalaxy's WaitForStamp before SW_A;
  SpinHitController's star pieces with SE_OJ_STAR_PIECE_BURST (spin_hit_exec). Test: built plain (EggStarGalaxy/1),
  host tests, the route test, memcheck; NOT run in PCSX2 class by class (D:/smg-ps2-wt/unverified-2026-11-18.md).
  No repack.
- Per-class tables out of bss, 2 (perf/tables-arena-2, #657, 2026-11-18; the rule: the note of #630 below):
  SpiderThread's `sth.pt` / `.mp` / `.part` (117 KB; sth_init, from game_init's spider_thread_scene with a TombSpider
  placed; the small header and the hang table stay in bss, so `sth.on` reads as before), the ring Syati's `sy_rings`
  (121 KB; `sy_alloc`: a scene with a Syati, the rings' loops skip a NULL table as five dead rings, a TalkSyati has
  none), the Flags' `st_flags` / `st_flag_pts` (113 KB; `st_flag_alloc`: a StFlag and 100 points a placed Flag, the old
  maxima on top) and draw_oceanspheres' `keep` (72 KB; `os_keep`, os_init with a sphere placed). sy_init and
  st_flag_init wait for the first update (the zones' models), where an allocation would go with the next zone swap:
  their `*_alloc` are called from game_init. memcheck: 434048 B of bss gone (_end 12065664, 124032 B before the region loses a step, the region 19200 KB); route EggStarGalaxy/1 f 4281. Arena at boot: StarDustGalaxy/3
  (`SpiderThread: ... 1101 points`) 3526 KB, OceanRingGalaxy/1 (Syati 8 rings, Flags) 3090 KB, KoopaBattleVs3Galaxy/1
  (OceanSphere, FlagKoopaCastle) 4615 KB of 5376 KB. Not driven in PCSX2: the web's battle, a ring pass, the flags
  seen (boots and the "mem:" lines only).
- Mario leftovers (feat/675-mario-leftovers, #675, 2026-11-18), from the plan's "Mario statuses not ported":
  Mario::calcTornadoTilt (MarioSpin.cpp; update_tornado_mario: _54C, TornadoMario's up, eased mTornadoTiltSpeed to his
  head leaning mTornadoTiltAngle to the pad's direction with the stick on in a tornado, back at mTornadoTiltSpeed /
  mTornadoTiltOffSpeed; _548 is read nowhere); procHipDrop's homing in a spin hip drop (m_hip_homing,
  MarioJump.cpp:1880: the map faces within his height of his shadow whose host has auto_efx_bitmap's SHD homing bit:
  PicketSwitch / Big, StinkBugSmall / Parent, Kabokuri, SurfRay, MagnumKiller, SnowMan, PunchBox, JumpStand,
  SpinningBox, HipDropRock by ObjNameTable; his jump turned to it; a front, side or back wall ends it); the dive's
  hard landing slides on (startSlidingTask(8, 5, 0x19): his front x 5 for 25 frames); tryWallPunch's 壁ヒット and
  _EF6 30. Checked, nothing to port: doCubeWarp (no scenario of the 136 places a WarpCube), bodyClap (the star pieces
  within 100 of him in a bind: collect() takes them within 120, bind or not), forceStopTornado's _40A (set, read
  nowhere). Left: the homing's other target, MarioActor::_4A8 (the sensor under him his body sensor met: there is no
  sensor list, each class tests Mario itself); MarioSearchLight (the jet shell's light: SearchLightCone is not in
  resident.bin, its draw is a light volume through destination alpha (front faces added, back faces subtracted, a box
  blended by it), its sensor sweeps 2000 ahead for TeresaWater / the SearchTurtle group); MarioStick. Not run in
  PCSX2 (no test puts him in these); the route's star frame unchanged.
- MarioStep seen working (fix/673-mario-step, #673, 2026-11-18): #571's step never started. m_check_step asked
  m_front_wall_norm(), zero unless the front wall is faced (_8), and at a step the floor on the wall turns _8 off
  (checkAllWall); Mario::checkStep reads mFrontWallTriangle's normal bare: m_front_tri_n, the triangle as checkAllWall
  last left it. startStep's _4C8 press test added (calcDistToCeil's face). Test: a plain build XF=-DSTEP_TEST=<k>
  (game_test_step_input: the collision searched for an upright face with a level floor on it 10 to 48 over the level
  floor before it; Mario put 150 before the k-th and walked at it). PCSX2, HeavensDoorGalaxy 2 (row 39's step of 26;
  none found in EggStar 1, BattleShip 2, Factory 1, Phantom 1). Before: _15 / _39 on, the place 26 up, no step: his
  body's collision pushed him up the edge in 12 frames. After: `step: up 24, 10 frames, walk 0.64` when his centre's
  ball meets the riser, set on the step, the status 14 frames (_14 from 10 down by his walk speed) while his drawn
  matrix eases, then he walks on.
- Koopa Vs3's stair meteors (feat/se-koopa-vs3-meteor, #644, 2026-11-18): KoopaParts::initVs3 makes its
  KoopaFireStairs with mIsKoopaJr (createFireStairs(true)) and the port flew them as Vs1's (a straight line timed to
  the break, SE_OJ_KOOPA_FIRE_SHOT). koopa.inc kp_fire_stairs / kp_fire_stairs_update (kpfst.jr): no velocity, each
  Fly frame at the stair's calcTimeRate ((step - mFireAttackStep) / (mTimeToBreak - mFireAttackStep)) between its
  start (クッパ階段戦の砲弾出現) and the target plus sin(180 x rate) x 1500 along _AC, its front the way it moved;
  _AC is (0, 1, 0) turned at each launch about Koopa's front by getRandom(0, 45) or (-45, 0) degrees (the side of
  the stair's gravity the start-to-stair x start-to-target cross points to) and never reset, as the pool's actor
  keeps it; SE_BM_KOOPAJR_SHIP_METEORSHOT_F at appear, SE_BM_LV_KOOPAJR_SHIP_METEOR every Fly frame. Vs1's are
  unchanged. Test: `XF=-DKP_TEST` KoopaBattleVs3Galaxy/1 ("koopa: stairs meteor" lines).
  PCSX2 (SE_LOG): 20 stairs registered, five meteors (157-191 frames, arcs -20 to 34 degrees), `se? 00040174` every
  frame once one is within the listener's 5000, the breaks' `se? 000501fe`, the fight on to Lv3 as before. No line
  for SE_BM_KOOPAJR_SHIP_METEORSHOT_F (launched beyond 5000: se_start drops it before the log); the arc not looked at
  in a picture. **Release: sound.py --pack** KoopaBattleVs3Galaxy (the two names, and SE_OJ_KOOPA_FIRE_EXPLODE which
  answers `se?` there too). Memory: about 1 KB (320 bytes of it the pool's state).
- OtaKing's star pieces' burst sound (feat/se-otaking-burst, #643, 2026-11-18): OtaKing::appearStarPiece plays
  SE_OJ_STAR_PIECE_BURST on its sound object with the pieces of exeDamage / exePowerUp's first step; game.c launched
  them silent (ota_se now, as its crown's SE_BM_OTAKING_CROWN_FALL). Test: `build.sh ota` (EggStarGalaxy/3).
  PCSX2 (SE_LOG): `se+ 00050089` after "ota king: hit 1" and "hit 2", the fight still ends with its star. Its
  other sound calls compared site by site with OtaKing.cpp / OtaKingMagma.cpp: all made. No repack.
- DinoPackun's star piece reaction (feat/se-dinopackun-star-piece, #642, 2026-11-18): no star piece reached it
  (dino.react was never set). game.c dino_shot (update_shots): in a battle its head (270) / body (200) take the piece
  (Vs1: isMsgStarPieceAttack, Vs2Lv1: isMsgStarPieceReflect) and start DinoPackun::startHitReaction:
  SE_OJ_STAR_PIECE_HIT_STOP, its AnimScaleController's HitReaction (asc_core with DinoPackunParam 0.1 / 0.91 / 0.2 /
  1.8 / 0.07 / 0.12 / 0.92) scaling Spine1 and its children (dino_scale_joint: hitScaleJoint's (_C.y, _C.z, _C.x) on
  joints 21-45), the chase held while isHitReaction(15); the egg's sensor (400) in the egg's battle, the tail's parts
  (1.25 + sJointRadius) and its ball (135) reflect it. appearStarPiece plays SE_OJ_STAR_PIECE_BURST with its 8
  pieces. Test: `build.sh dino` with `XF=-DDINO_STAR` (a piece on its body 30 frames into each chase).
  PCSX2 (EggStarGalaxy/1, SE_LOG): `se+ 00050376`, "dino packun: star piece hit reaction", `se+ 00050089` at each
  battle's start, the fight still ends with its star. Not looked at in a picture: the Spine1 wobble; not run: Vs2
  (the reflect), a piece on the egg / tail. Memory: about 1.2 KB of code (estimated). No repack.
- RandomEffectObj (feat/631-random-effect, #631, 2026-11-18): FireworksA (10 placed) and ShootingStarArea (56) played
  as steady SimpleEffectObj ambient effects. Now in ambient_effects (amb_once 2 / 3; row_step mStep + 2, row_turn
  mSeStep + 1): the first emit |repeat(x + y + z, 0, arg1)| frames after its placement (0: never, as Petari), then
  one every arg0 (600) +- arg1 (180) frames while in Move (no SW_A, or it on); FireworksA's
  SE_OJ_FIREWORK_SEA_SHOOT at the emit and _EXPLODE 40 frames on. Seen in the log of a plain build with
  `XF=-DSE_LOG` (StarDustGalaxy 1: its ShootingStarArea rows emit in turn); FireworksA not run (its rows wait for
  SW_A 17 in OceanRingGalaxy). ponytail: no clipping (far 400, radius 1500), appear()'s new first time. **Release:
  sound.py --pack** OceanRingGalaxy (the two firework SEs are new in game.c).
- WaterRoad (feat/567-water-road, #567, 2026-11-18): Map/WaterRoad.cpp in `engine/src/water_road.inc` (wrd_*): the
  tube of water of OceanRingGalaxy (one placement; its demo ウォーターロード出現デモ[ブッシュポンプ], sheet
  WaterRoadAppear, starts on SW 1003, the ValveSwitch of scenarios 3 and 6). A demo cast, dead until the sheet's
  appear (dx_cast_hook): SW_A on, DemoStart (SE_OJ_LV_WATER_ROAD_APPEAR, SE_AT_LV_EARTHQUAKE through part 0),
  DemoGrowUp (the Top effect, SE_OJ_WATER_ROAD_GROW_START, a strong shake and rumble, the rail coord eased out over
  part 1 with SE_OJ_LV_WATER_ROAD_GROW, the part's camera on its tip), the End effect and DemoWaitEnd, Wait. The bind
  on its Binder sensor (its radius 500 at the rail's nearest place to Mario, not under 300 above the rail's start;
  mode_rush), its バインド中 camera on the player, RideStart (WaterRoadIn, SE_OJ_WATER_ROAD_BIND_IN) / RideWait
  (SwimFlutter) / RideSpin (a swing: SwimSpin, SE_PM_TORNADE_IN_WATER_ST, SE_PM_LV_TORNADE_IN_WATER, + 50 for 30
  frames), the speed x 0.99 within 100 .. 150, SE_OJ_LV_WATER_ROAD_BIND, Mario's matrix up the rail; at the goal
  SE_OJ_WATER_ROAD_BIND_END, SE_PV_JUMP_M, endBindAndPlayerJump(0), Disappear (alpha to 0 over 30, kill).
  SE_AT_LV_WATER_ROAD at the rail's nearest place to the camera. WaterRoadModelInfo: the high and low models' line
  points as Petari makes them (a ring where the rail's direction left the last by 0.998 / 0.99, tested every 100),
  u 0.05 a loop point and v the coord x 0.0001, the low one past 10000 of its box, drawn up to the rail coord while
  it grows. `tools/jpa.py` NAMED WaterRoad (Top, End). Test: plain `XF=-DWATERROAD_TEST` in OceanRingGalaxy/3 (the
  demo's switch on at frame 1000, Mario put in its foot 120 frames after it waits, a swing 60 frames into the ride).
  ponytail: a line point keeps its rail place and axes (40 B, MEM_OBJECTS), the 12 loop points are made at the draw;
  the water as OceanRing's (ocean_ring.inc or_mesh: Water.bti's two stages one sample scrolled as stage 0, the
  screen term C1 55 96 BE as the frame less 1 - C1), no indirect warp, no EnvMap.bti stage, no R8_EQ stage; its box
  from the rail's polyline; the rail is the pack's polyline (15 points: both models get 15 rings; Petari's Bezier turns all along). In PCSX2 (overlay
  packs): the demo, the growth under its camera with Top, End, the ride, the spin, the jump out, Disappear; `se+` for
  GROW, BIND, BIND_END, EARTHQUAKE, AT_LV_WATER_ROAD, TORNADE, JUMP_M once the sound pack was cut again (`se?`
  before); no log line seen for APPEAR, GROW_START and BIND_IN. Route test: star got. Cost: about 8 KB of the ELF
  (nm wrd_*; the line points, 2 x 15 x 40 B, in MEM_OBJECTS); memcheck after it: 36864 B left before the packs'
  region loses 256 KB. **Release: slice_all.py resident.bin + resident_luigi.bin** (its two effects, +5 KB) **and
  sound.py --pack OceanRingGalaxy** (its SEs).
- Class audit A, MapObj/ A-M (fix/645-audit-a-small, #645 / PR #670, 2026-11-18, agent audit-a): every placed class of
  `src/Game/MapObj/[A-M]*.cpp` read against the port, the table in `docs/class-audit-a.md` (102 classes: 67 ok, 12
  fixed here, 23 in issues #646-#653). Fixed, all read from Petari and **not run in PCSX2**: DeadLeaves (update_givers:
  every spin sets Spin: the Spin clip, SE_OJ_LEAVES_SWING, the pieces' SE_OJ_STAR_PIECE_BURST; the item once, dsinit
  bit 1); Candlestand (update_candles: SE_OJ_FIRE_STAND_IGNIT, SE_OJ_LV_PHANTOM_TOACH_BURN through Fire / Burn / Attack,
  SE_OJ_PHANTOM_TOACH_OFF, the Attack nerve of 30 frames after a burn (row_turn 6), the burn within 50 x scale, the
  Flicker's Extinguish and TeresaMansion's Extinguish02 (fx_named: jpa.py NAMED_ONLY), offSwitchA and the item at
  Extinguish's step 15, the item 220 up the world's y and the coin turned -5 degrees for TeresaMansion); LavaSteam
  (SW_A only starts it: a later Wait is row_turn 4; the Sign effect shrunk from step 82); LavaStrangeRock (the break
  SEs' fall-through S + L + M, the hit point Mario's centre); DesertMovingLand (DesertMovingLandSmall run too,
  SE_OJ_LV_DESERT_LAND_SIGN); DesertLandMoveSwitch (no timer SE with Mario dead / the star get demo); the placed
  KeySwitch (SE_OJ_KEY_SWITCH_GET, SE_SY_READ_RIDDLE_S, Get), the placed 1-up / life mushroom (Get / GetLifeUp,
  SE_SY_1UP); MiniatureGalaxy (SE_SY_KOOPA_LAUGH at Open's step 150 for a grand star's galaxy); HeavensDoorDemoObj
  (Vanish's tryStageEffectStart / Stop: SE_OJ_HD_INSIDE_CAGE_BREAK, SE_OJ_HD_INSIDE_SUN_OFF); LargeChain (the fixed
  points' own Break + SE). One sub-audit claim was false and is noted in the table (ClipFieldSwitch's margin: Petari's
  shapes ignore it). **Release: slice_all.py for the galaxies with DeadLeaves / DesertMovingLandSmall (slice.py
  SKINNED_OBJ: their Spin / Vibration clips) and jpa for TeresaMansionCandlestand / CandlestandIceVolcano (NAMED_ONLY
  Extinguish02 / Extinguish): covered by the full repack**; until then the clips and those two effects do not show,
  the rest works on the old packs.
- SwingRope (feat/568-swing-rope, #568, 2026-11-18): Ride/SwingRope.cpp and SledRopePoint.cpp in
  `engine/src/swing_rope.inc` (swr_*): the vine of HeavenlyBeachZone (one placement, scale y 14: 28 points). Its
  nerves Stop / Free / FreeInvalid / BindSlideDownStart / BindSlideDown / BindStretch / BindLoose with Petari's
  constants (gravity 1, frictions 0.8 .. 0.92 free and 0.7 .. 0.8 bound, the hang point's 0.995, its gravity 0.8 /
  0.6 and stick 0.5 / 0.8, the slack's 5 / 1, the slide 0.5 a frame to 10 between 100 and length - 200), the bind on
  its binder sensor (200 at the foot of Mario's place on the rope's line; not on the ground, not swimming, Stop /
  Free only; SE_PV_CATCH, SE_PM_GRAB_OBJ, its actor camera, mode_rush), the SledRopePoint's binder (50) and its 0.7
  rebound off the map, Mario's matrix the hang point's, the upper points loose or laid straight (eased over 10), the
  lower ones from his FootL joint, tryJump (25 .. 50 along the gravity, at most 35 across it, the stick x 5 under 5;
  SwingRopeSpin, SE_PV_JUMP_S, SE_PM_JUMP_M), its clips (SwingRopeSlideDownStart / SlideDown / Accel / SwingWait /
  Wait), SE_OJ_LV_ROPE_SWING_WIND_1 and SE_OJ_ROPE_CREAK_H, its ride sensor's items (150), its shadow (50), its
  three strips (30 / 40 wide, v 0.13 a point) with SwingRope.bti: `tools/slice.py` TEX_ONLY (the texture comes in the
  galaxy's own pack as an empty model's, not in the effects' textures: no cost outside HeavenlyBeachGalaxy).
  As Petari: mAccelTime is not cleared by a bind, so a grab after a jump made with the stick held plays
  SwingRopeWait over SwingRopeSlideDownStart. Test: plain `XF=-DSWINGROPE_TEST` (=2: the camera on the rope from its
  side; `-DSWR_TEST_A=1500`: a long ride) in HeavenlyBeachGalaxy/1: Mario dropped by the rope, the stick from 200
  frames, A at 500, again after each jump. ponytail: one SwingRope a scene; the binder is one push out of the faces
  met, not Binder::bind's stepped move; the wind's level parameter is not passed (se_level has none); no RushCancel
  (the port's binds have none). Cost: about 12 KB of the ELF (nm: 9.8 KB of swr_* code, 2.2 KB of state; memcheck after it: 76416 B left before the packs' region loses 256 KB). **Release: slice_all.py HeavenlyBeachGalaxy** (the texture; until
  then the rope works and is not drawn).
- NPC demo sounds (feat/620-npc-demo-sounds, #620, 2026-11-18): the Gateway's spin demo and Kinopio. gw_update:
  TicoDemoGetPower::exeDemo's sounds on the baby Luma by the demo's part steps (デモ3: SE_SM_TICO_OP_APPEAR 110, _END
  140, SE_SV_TICO_OP_APPEAR 180; デモ4: SE_SM_LV_TICO_WAIT to 65, SE_SM_TICO_FLASH_SPIN 72, _FLASH_LIGHT 170,
  SE_SM_TICO_FUSION 255, SE_PV_POWER_STAR_GET 420); ro_update: RosettaDemoHeavensDoor1::exeDemo's (デモ3:
  SE_SV_ROSETTA_SWING 70, SE_SM_ROSETTA_OP_SWING 80; SE_SM_LV_TICO_OP_WAIT through 会話1 .. 4, デモ1 .. 5 and デモ6's
  first 10 steps, then SE_SM_LV_ROSETTA_OP_HIDE). Kinopio (kinopio_nerve, from update_npc_turn): its Escape nerve (a
  Kinopio that reads an appear switch with arg4 0: its Escape action once, SE_SV_KINOPIO_PUHA, SE_SM_NPC_FLY_OUT) and
  its power star mode (arg2 8: StarWait's MBGM_KINOPIO_TANKEN_B at its first talk, its eventFunc the TakeOutStar, then
  startLastStageBGM unless in FishTunnelGalaxy; kino_took lets its star out, slice.py declares it and gives it the
  PStar model). The star was shown from the start before (no declarer). Not ported: Kinopio's Appear nerve (arg4 not
  0: the fall to the ground, the NPCs have no binder), Caretaker's BGM calls (BGM_MINIGAME_START, MBGM_RACE_01: its
  tidy-up mission CareTaker.cpp:113-546 is not ported); "Penguin's turtle jet sounds" are JetTurtle's (SE_OJ_ /
  SE_SY_GET_TURTLE_JET: on main since #608), TalkBalloon's volume on main since #597. Test: `talk` with
  XF=-DTALK_CLS=3 on FishTunnelGalaxy/1 (the Kinopio appears: Escape, the talk, the BGM, TakeOutStar, "its star
  out"); `gateway` for the spin demo. **Release: slice_all.py FishTunnelGalaxy, HoneyBeeKingdomGalaxy** (the declarer
  and PStar of the two arg2 8 Kinopios).
- NPC reactions run (verify/npc-react, #619, 2026-11-18): what #604 / #615 merged without a run. `talk` with
  XF="-DTALK_CLS=0 -DREACT_TEST" picks an NPC of npc_reaction's classes by name (PenguinCoach, Penguin, Caretaker,
  HoneyBee, a Kinopio with its body sensor, Rabbit: the first of that order with one shown), so one ELF runs every
  galaxy through out/boot.txt. Seen in PCSX2, each with its four reaction lines (trampled, spun, pointed, star piece)
  and its SE lines (`se?` for the voices the packs lack until the repack): Rabbit (HeavenlyBeachGalaxy/1), HoneyBee
  (HoneyBeeKingdomGalaxy/1), Caretaker (FactoryGalaxy/1), Kinopio (BeltConveyerExGalaxy/1), Penguin
  (OceanRingGalaxy/1); PenguinCoach (HeavenlyBeachGalaxy/1) pointed and star piece only (his talk opens with Mario
  before him and holds Mario through the test's drop and spin); the Gateway rabbits' hop (SE_SM_RABBIT_JUMP each Run loop,
  `gateway` with XF=-DSE_LOG). Nothing to fix in the engine.
- Per-class tables out of bss, 1 (perf/tables-arena-1, #630, 2026-11-18): the ELF reserved every class's worst-case
  table in every galaxy. `creepers` (128 KB), `vines` (120 KB), `bridges` (96 KB) and CocoSambo's heads (96 KB, the
  function static of update_sambos, now `sambo_heads`) are pointers filled by game.c `row_table(class, max, size)`:
  from the arena, one entry a row the scene places (at most the old maximum), NULL where it places none (the count
  stays 0, nothing reads the table). The rule for the next ones: allocate only from game_init (what it allocates lies
  under main.c's base_mark: a zone swap keeps it; scene_switch releases the arena to boot_mark and clears .gamebss, so
  the pointer is NULL again and game_init fills it again); a table whose init waits for the first update needs its
  allocation called from game_init. memcheck: _end -366208 B against the 11:50 baseline (which main had passed by
  about 78 KB: 440 KB of tables gone), 251904 B left before the region loses a step, the region one step up
  (18688 KB). Arena at boot: HoneyBeeKingdomGalaxy/1 (2 Creepers, Plants) 3409 KB, EggStarGalaxy/3 (bridge,
  CocoSambo) 3602 KB of 5376 KB. The sambos and the bridge were not driven in PCSX2 (their zones not reached at
  boot); route EggStarGalaxy/1 as before.
- Enemies on AreaMove / RailMove floors (feat/611-area-move-walkers, #611, 2026-11-18):
  MR::calcVelocityAreaOrRailMoveOnGround as game.c area_rail_vel (an AreaMove floor, code 28: MR::calcAreaMoveVelocity,
  the AreaMoveSphere holding the place: its up less the part towards its centre x arg0 (10); a RailMove floor, 27: the
  ground's rail direction nearest it x 10). The walkers keep their ground's codes and instance from w_bind (gattr /
  ginst). Kuribo::control adds 0.05 of it; Karon::control addVelocityLimit (not Broken / StepBroken, which are
  carried with hNoMoveNoTurnParam instead of standing on their ground's normal); BombBird's SwoonStart / Swoon /
  SwoonEnd take it as their velocity (hShiftingSandVel 1); BombBirdBomb's Wait takes it (sGroundFric 1) with
  SE_EM_BOMBBIRDBOMB_LAND_SAND from 5.5, no rebound; CocoNut's _14C / _150 (calcVelocityAreaMoveOnGround x 0.75 while it
  rolls on such a floor, fading x 0.925 off it, added to its velocity; it does not stop on the floor). Mario's side is
  #581 (m_power_moves), which also puts AreaMoveSphere into slice.py's LOGIC areas: until those packs exist an AreaMove
  floor gives zero (no area found), as Petari does outside every sphere. ponytail: the rail's path_arg3 speed (10).
  Test: built plain (SandClockGalaxy/1), host tests, memcheck; NOT seen in PCSX2 (needs #581's packs: an overlay
  slice of a galaxy with AreaMoveSphere).
- TripodBoss's marker stopped at its break (fix/tripod-marker-break, 2026-11-18): #599's tb_marker left the parts'
  SE_BM_TRIPOD_MARKER playing when the boss broke down with Mario on it (the parts die there in Petari: their sound
  objects with them). Test: plain -DTB_TEST -DDKJ_TEST -DSE_LOG TriLegLv1Galaxy/1.
- AnimScaleController on the walkers (feat/521-walker-asc, #521, 2026-11-18): Takobo, Jellyfish, JellyfishElectric,
  Mogu, Petari, KoteBug and Unizo squash and stretch as Petari's mScaleController does (game.c wa_start / wa_update
  over asc_core: startHitReaction, startAnim with startAndAddScaleVelocityY). Test XF="-DASC_KIND=<walker kind>
  -DASC_HOW=<game_test_enemy's way>": PCSX2, EggStarGalaxy/1, Mario beside a Takobo (kind 6, way 2): it attacks,
  "hit reaction", scale y 1.055, 1.136, 1.013, 0.911, 0.959, 1.046, stopped at step 91, three times. A star piece
  stuns a Takobo (no scale reaction: as Petari). The other six kinds were not run.
- CameraRepulsiveCylinder (feat/585-camera-repulsive, #585, 2026-11-18): camera.c view_interp, after
  interpolateCameraSwitching: translateByRepulsion (`camera_repulsion` -> game.c cam_repulsion:
  CameraRepulsiveCylinder::getRepulsion, the eye's part across the cylinder's axis over (2 x its length / radius)
  cubed; the sphere's is zero) and lookAtCenter (the view turned back on the watch point, its up with it). No stage
  of RMGE01 places a CameraRepulsiveCylinder / Sphere (every StageData archive read: the names are only in
  ObjNameTable), so nothing changes in play and no pack needs it; slice.py LOGIC carries them all the same. Test:
  plain with `XF=-DCAM_REPULSE_TEST=3000` (EggStarGalaxy/1: a test cylinder of that radius about Mario's up from
  frame 300, "cam repulsion: eye a off the axis, pushed b").
- The seesaws (feat/614-seesaws, #614, 2026-11-18): SimpleSeesawObj (SimpleMapObj.cpp: KoopaShipSeesawStep,
  IceVolcanoBalanceStepA / B, IceMountainSeesawSlipA-D / NoSlipA; 16 placed, they turned as plain MapPartsRotators)
  and LavaHomeSeesaw in update_seesaws beside PhantomShipHandle (Inst.seesaw 1-4): MapPartsSeesaw1AxisRotator for
  RotateAxis 0, MapPartsSeesaw2AxisRotator else (Stay / Move / HipDrop: blended towards its base tilted RotateAngle
  about up x Mario's place by 0.001 x his distance / inertia, back by 0.0001 x RotateStopTime),
  LavaHomeSeesawRotator (starts at 0.01, the 0.7 dip under his landing with the weak shake and
  SE_OJ_LAVA_FLOATER_ON_METAL, SE_OJ_LV_LAVA_SEESAW_MOVE over 0.1); the move sounds of sSeDataTable over 0.001. The
  rotator's matrix is a quaternion now (start()'s turn back over the limit, the first up from the placement, not
  gravity; MR::sign's 0; isNearZero 0.001). RotateAccelType is a seesaw's inertia (100-2000) and the pack kept four
  bits (PhantomShipHandle's 100 read as 4): slice.py map_parts writes it whole to arg 3 for the seesaw classes; an
  older pack's row keeps the four bits. Petari as it is: IceMountain's seesaws never leave MoveStart (their top speed
  0.07-0.1 is not over 0.1), so they get neither the restoring force nor the friction. Test: `build.sh seesaw`
  (`XF=-DSEESAW_N=k` the k-th seesaw row, `-DSEESAW_AXIS2` the first on two axes). ponytail: no SW_B start / end
  (none placed has one), LavaHomeSeesaw's projection map offset. **Release: slice_all.py** IceVolcanoGalaxy,
  StarDustGalaxy, HellProminenceGalaxy, EggStarGalaxy (arg 3) **+ sound.py --pack** for them (the seesaws'
  SE names are new in game.c: `se?` until then).
- Mario carried on AreaMove / RailMove floors (feat/581-power-area-rail-move, #581, 2026-11-18): game.c m_power_moves
  (MarioEnforce.cpp powerAreaMove / powerRailMove): on a floor of code 28 in an AreaMoveSphere round it (arg0 or 10 a
  frame), on one of code 27 along his ground's rail at the point nearest him (10 a frame; the rail's own speed,
  path_arg3, is not in the PATH entries); against a wall the part into it dropped; tryJump takes the two off his
  velocity and into the jump. PCSX2: XF=-DSINK_TEST=27 SandClockGalaxy/1, set on a sand stream with the stick let go
  he sinks to 64 (updateOnSand's rail floor) and is taken off its end in about 60 frames. AreaMove waits for the
  repack (slice.py LOGIC AreaMoveSphere: the galaxies placing it). His position was not logged: no speed measured.
- MarioStep (#571, 2026-11-18): m_check_step / m_start_step / step_update (MarioStep.cpp): the stick against a front
  wall with a floor on it under mWalkStepHeight sets him on it, his drawn matrix eased; m_check_all_wall keeps the
  floor and slope ahead (_4D8 / _50C, _4DC / _518). _4DC never holds as decompiled: MarioBump can not start. PCSX2:
  EggStar 1's route unchanged (star at f 4281) with no "step:" line (XF=-DSTEP_TEST): no step taken was seen yet.
- RasterScrollCube, AstroChangeStageCube's capture wipe (feat/492-raster-astro-wipe, 2026-11-07): MarioCollision.cpp:2296
  (Mario in a RasterScrollCube: setRasterScroll(arg0, arg1, arg2); slice.py LOGIC RasterScrollCube, HeavenlyBeach's
  only; its scene reserves the target blocks). AstroChangeStageCube after its 5 frames: closeSystemWipeCircleWithCapture
  Screen(110) centred on Mario's centre (render_screen_capture: the frame at 320 x 224 in the target blocks, reserved
  at that moment; render_screen_captured draws it back over the screen under the ring each frame), the stage change once
  the ring is shut. Tests: `astro` AstroGalaxy/1 (the dome's cube: the ring closes over the frozen frame, AstroDome);
  plain XF "-DRASTER_TEST -DPACKS_OVERLAY=..." HeavenlyBeachGalaxy/1 (Mario in the cube 300-600: the waves).
  ponytail: the capture at half size. Repack: slice_all.py HeavenlyBeachGalaxy (LOGIC RasterScrollCube).
- Sound emitter areas and the quake (feat/580-sound-emitter-areas, #580, 2026-11-18): `update_sound_emitters`
  (keep_effects, every frame): SoundEmitterCube (arg0: SE_AT_LV_GRAVE / KOOPA_WIND / WIND_DESERT / WIND_ICE_MT_TOP)
  and SoundEmitterSphere (SE_AT_LV_MAGMA_AMBIENT / SE_OJ_LV_FLOATING_SAND / SE_AT_LV_WIND_DESERT /
  MAGMA_WIND_VOLCANO / KOOPA_FLOAT_SAND / WIND_RABBIT_MAZE) play their level sound at the camera's watch point or
  the microphone, moved into the cube's world bounding box / onto the sphere; PlayerSeCube / Sphere / Cylinder
  (PlayerSeArea, arg0 0): SE_PM_LV_LONG_FALL while Mario is inside and not rising in a jump. `update_quake`
  (QuakeEffectGenerator: Wait / WaitInArea / Quaking): with Mario in a QuakeEffectAreaCube, every 400 frames
  shakeCameraInfinity(0.05, 1.5) and SE_AT_LV_EARTHQUAKE for 120. sound.py scenario_keep: QuakeEffectGenerator.cpp's
  names where a QuakeEffectArea is placed (createSceneObj, no `new`: sfxcut did not follow it). Test: plain with
  `XF="-DPACKS_OVERLAY=<overlay> -DSE_LOG -DPUT_TEST=QuakeEffectAreaCube -DPUT_UP=100 -DPUT_NOCAM -DPUT_HOLD"`
  (PUT_HOLD: Mario held where he was put; with PUT_TEST "sound emitter: row ..." at an emitter's first handle and
  "quake: nerve a -> b"), HellProminenceGalaxy/1 and KoopaBattleVs1Galaxy/1 with their scene and sound packs made
  again. ponytail: the microphone (AudMicWrap::getMicPos) taken as the camera's eye. **Release: slice_all.py +
  sound.py --pack** BattleShipGalaxy, CosmosGardenGalaxy, FactoryGalaxy, FloaterOtakingGalaxy,
  HellProminenceGalaxy, HoneyBeeKingdomGalaxy, IceVolcanoGalaxy, KoopaBattleVs1Galaxy, KoopaBattleVs2Galaxy,
  KoopaBattleVs3Galaxy, SandClockGalaxy, StarDustGalaxy (slice.py LOGIC: the areas were not in the packs; their SE
  names are new in game.c).
- Hidden stars' scenario number (fix/508-placed-scenario-no, #508, 2026-11-18): game_scenario_no /
  game_stage_scenario are GameSystemSceneController::getCurrentScenarioNo, the number
  ScenarioSelectScene::trySetCurrentScenarioNo placed (gamedata.c gd_placed_hidden_star_scenario,
  cPlacedHiddenStarInfoTable); game_stage_name keeps the selected one. Its users: the stage BGM, isStartBgmOnWelcome,
  the visited flag, isStageCameraRotate2D, isUseFooSpecialGravity, AstroChangeStageCube, WipeRing, Dodoryu's sudden
  death, the star piece group limit, the story's before scenario; the coin best goes to the cleared star. PCSX2: a
  plain EggStarGalaxy/6 flies in and plays the stage's music. Repack: every galaxy with a hidden star (slice.py:
  StartScenario<placed>.canm, findStarID by the placed number). Not checked one by one: each user above.
- BombHei carried and thrown (feat/600-bombhei-carry, #600, 2026-11-18): BombHei.cpp's Taken and Thrown nerves in
  game.c bomb_update. Rolling or stopped (Physics / Stop), 30 frames into SpinHit or 120 into Thrown, Mario touching it
  takes it (receiveOtherMsg isMsgItemGet, sent by MarioActor's attackSensor on ATYPE_BOMBHEI): Taken (Carry,
  SE_PV_LIFT_UP + SE_EM_BOMB_LIFT, its fuse lit, the body sensor off), held before him (bh_held: m_carry_jet counts it,
  so his carrying limits apply); his spin throws it (receiveMsgThrow: 25 along his front, 18 up; no take for 60
  frames, _3AC): Thrown (Stop, SE_PV_THROW + SE_EM_BOMB_THROW, its gravity kept 30 frames, 0.75 a frame x 0.98, the
  rebound; on the ground the bound sound, Bound, Physics); drop_taking (#591) lets it go on a damage or a rush
  (ACTMES_DAMAGEDROP / RUSHDROP: Thrown where it is); blowing up in his hands it hurts him at once. A launcher's bomb
  (Physics from its landing) can be taken straight away, as in Petari.
  ponytail: held where the port holds a JetTurtle (70 ahead, 60 up; Petari: his hand joint, updateTakingPosition),
  thrown along his front (getThrowVec), no isActionOk / doTrampleJump in the take, the spin that threw it does not hit
  it again (the port's rule: 25 frames), Thrown does not bounce off enemies / NPCs.
  Test: plain with XF="-DBH_TEST -DSE_LOG" on CannonFleetGalaxy/1 (the hook drops the scenario's Bob-omb before Mario
  at his start, spins it, puts him on it once it rolls, spins 90 frames after he took it): Launch, Starting, Wait,
  Pursue, SpinHit, Physics, Stop, `taken` (SE_PV_LIFT_UP plays, SE_EM_BOMB_LIFT asked: `se?` until the pack is cut),
  `thrown` (SE_PV_THROW, SE_EM_BOMB_THROW asked), the bound, the explosion at the fuse's end. (That Bob-omb's own
  place cannot be used: a death area and a black hole are next to it.)
  Repack: sound.py --pack BattleShipGalaxy, CannonFleetGalaxy, TamakoroExLv2Galaxy (SE_EM_BOMB_LIFT / SE_EM_BOMB_THROW).
- Mario's sounds the port never played (feat/575-mario-sounds, #575, 2026-11-18): the press (プレスダメージ), the bee
  wall landing, Teresa's float, Luigi's slide, the spin back; jumpToHipDrop's spin hip drop (_3E5); tryJump's /
  tryBackJump's dive into deep water (sw_under_water_full: 飛び込みジャンプ, 声高飛び込み) and its failure landing;
  the pull-back's landing (_430 0xE: 倒れ); MarioDarkDamage (DarkMatterCube: 声沼沈み, 150 frames of ダークマター沈み,
  the game over); MarioSwim's wall hit with the shell (亀壁ヒット); the effect objects' level sounds
  (sEffectDataTable); GalaxyNamePlate's new effect SE; the staff roll's thank you as Luigi. PCSX2: a plain
  HeavenlyBeachGalaxy/1 runs; each sound was not provoked (build with XF=-DSE_LOG to see one). Repack: every galaxy
  with a DarkMatterCube or ForbidWaterSearchCube (slice.py LOGIC). Left out: the spin hip drop's homing, the dark
  mask and ダークマター死亡, sendPunch / tryJetAttack on the wall's sensor.
- changeGameOverAnimation (#572, 2026-11-18): game.c m_game_over_anim picks the down clip by what Mario was doing
  (座りダウン, 感電, 炎, 仰向け / 俯せ, 奈落, つぶれ, 水泳, 埋まり; none frozen); it was "down" / "deathwater". PCSX2:
  mode miss runs its whole flow (miss, game over, save window); SINK_TEST=25 ends in 埋まりダウン (diebury).
- Sink floors, poison and MarioBury (#565, 2026-11-18): m_update_on_sand / m_update_on_poison (MarioWalk.cpp:
  mSinkTimer in the walk speed, the walk clips, the jump out, the look offset, exeGameOverSink) and MarioSukekiyo.cpp
  (suke_start / suke_update: stuck in Sand after a hip drop or a hard landing, out with A or a spin). Test
  XF=-DSINK_TEST=<floor code>: Mario put on the first dry face of it. The game's collision has no Sink (17) or
  SinkPoison (18) face at all (every ObjectData .pa counted): only Sand 13, SinkDeath 25, NoStampSand 30,
  SinkDeathMud 31. PCSX2: 25 in SandClockGalaxy/1 sinks 4 a frame to 255, 埋まりダウン, the miss; 13 in
  HeavenlyBeachGalaxy/1: the hip drop buries him (burystandwait), A gets him out (burystandend), closed 40 frames on.
  Two faults the test found: m_floor_severe read ground_attr (the last body sweep's, 0 when it met nothing) for
  mGroundPolygon's code (now m_gtri's), and the walk animation replaced 埋まり (a loop is not "busy").
  EggStar 1's route unchanged (star at f 4281). Left out: the 砂埋まり / 泥埋まり effects, Sukekiyo's head-down
  start (doLanding's landing type 1: with MarioLauncher, #566).
- map_line (#563, 2026-11-18): MR::getFirstPolyOnLineToMap stepped spheres of 10 along the line; now kcl_line
  (checkArrow: the first face entered from its front), as map_poly. Route unchanged.
- Mario's area codes (feat/579-mario-area-codes, #579, 2026-11-18): Mario::updateCubeCode's HeavySteeringCube
  (`m_heavy`, _10._11 / _12: the stick as read, no angle snap and no margins; mainMove's turn slowed by
  mStickHeavyMinRatio between mStickHeavyMinAngle and MaxAngle, his walk speed with it), ForbidTriangleJumpCube
  (`m_no_tri_jump`, mDrawStates._3: MarioWall::startJump not turned to the way he came), ForbidJumpCube
  (`m_forbid_jump`, _1C._7: no doJetJump), DashChargeCylinder (_434 = mItemDashTimer; no stage of RMGE01 places one).
  area_obj's class cache 24 -> 40. Test: plain with `XF="-DPACKS_OVERLAY=<overlay> -DPUT_TEST=HeavySteeringCube
  -DPUT_TEST2=ForbidTriangleJumpCube -DPUT_UP=100 -DPUT_NOCAM"` (the put test logs the cube codes; PUT_TEST2: a
  second class when the scene lacks the first): KoopaBattleVs1Galaxy/1 "heavy 1", SkullSharkGalaxy/1 "no tri jump 1".
  Only the flags were seen (no pad in the test): the steering and the wall jump under them are as read from Petari.
  ponytail: PlaneCollisionCube (_10._6), CubeCamera's arg1 (_2 / _3), GlaringLightArea / isInShadeFromTheSun for
  Teresa Mario. **Release: slice_all.py** KoopaBattleVs1Galaxy, FishTunnelGalaxy, HeavenlyBeachGalaxy,
  HoneyBeeKingdomGalaxy, HellProminenceGalaxy, ReverseKingdomGalaxy, SkullSharkGalaxy (slice.py LOGIC: the areas
  were not in the packs).
- BlackHole's Disappear (feat/596-blackhole-disappear, #596, 2026-11-18): its demo action nerve (dx_cast_hook type 3
  on a BlackHole / BlackHoleCube cast -> row_turn 1): SE_OJ_BLACK_HOLE_DISAPPEAR, the core's scale eased in from _9C
  to 0 over steps 30 .. 90, killed at 90; no hum and nothing inhaled meanwhile (attackSensor: Wait only). Test:
  `build.sh hazard` with `XF=-DBH_DIS_TEST` (the first black hole disappears at frame 300). ponytail: the
  BlackHoleRange model is not drawn (its 0 .. 90 shrink). **Release: sound.py --pack** for the galaxies with a
  BlackHole demo cast (simplest with the full repack).
- Sounds of five ported map objects (feat/595-mapobj-se, #595, 2026-11-18): Torpedo (HomingKiller Type_Torpedo:
  SE_EM_LV_TORPEDO_MOVE for the fly sound, while chasing SE_EM_LV_TORPEDO_ALARM with modifySe_Takezawa's pitch 1.27
  .. 1.2 over 300 .. 2000 from Mario and port 11 (its beep's wait) 4 .. 24 over 200 .. 3000, SE_EM_TORPEDO_EXPLOSION);
  JetTurtle (SE_SY_GET_TURTLE_JET and, out of water, SE_PV_CATCH at the catch; at the throw
  SE_OJ_TURTLE_JET_LAUNCH_W in water, else _L with SE_PV_THROW, stopped by reset); SpaceCocoon (it had none:
  SE_PV_CATCH + SE_OJ_SPACE_COCOON_ATTACH at the catch, _DRAG_ST at BindAim's first step, SE_OJ_LV_SPACE_COCOON_DRAG
  from 100 off its neutral point with modifySe_Kawamura's pitch 1 + t x t and volume 0.7 + 0.3 t x t, updateHang's
  _DRAG3 at 500 / _DRAG2 from 100, SE_PV_JUMP_JOY + _LAUNCH at the release, _BOUND at a pointer touch); Tsukidashikun
  (SE_OJ_LV_TSUKIDASHI_VIB through Sign, _START at Move's first step, SE_OJ_LV_TSUKIDASHI_MOVE, _STOP at the rail's
  end); BigFan (exeWait's SE_OJ_LV_BIG_FAN; the _FAR pair in TeresaMario2DGalaxy). Not ported, dead code in Petari:
  SpaceMine's Appear nerve (nothing sets it) and CrystalCage's SE_OJ_CRYSTAL_CAGE_S_DAMAGE (only CrystalCageL has two
  hits). **Release: sound.py --pack** for the galaxies that place them (simplest with the full repack).
- EarthenPipe's hidden partner and water stream (feat/594-pipe, #594, 2026-11-18): the hidden pipe (arg2 1) was shown
  at once and hidden at once when the first pipe was armed again. Now as Petari: WaitToShowUp 20, ShowUp 30
  (pipe_trans: calcTrans eased in from its placement to its top, LavaAppear kept at its placement,
  SE_OJ_LV_PIPE_APPEAR_MAGMA), and from Mario's jump out (the partner's tryHideDown) WaitToHideDown 40, HideDown 15
  (eased back, LavaVanish, SE_OJ_LV_PIPE_VANISH_MAGMA), then hidden; it takes nobody meanwhile. EarthenPipeInWater:
  SE_OJ_LV_PIPE_IN_WATER while its stream runs (_19C: from init, with its SW_A where it has one). tools/jpa.py
  NAMED EarthenPipe (LavaAppear / LavaVanish). ponytail: the water pipes' stream model and BinderWater sensors; the
  rising pipe collides at its top from the first frame; a pipe whose SW_A is off still takes Mario (exeWait's
  invalidateHitSensors, EarthenPipe.cpp:225: tried and taken out, the Gateway's first pipe has SW_A 1008 and the pipe
  test could no longer enter it: port it with whatever turns that switch on). **Release: slice_all.py resident.bin + resident_luigi.bin + every EarthenPipe galaxy** (jpa.py NAMED
  EarthenPipe) **and sound.py --pack** for them (the two magma / water level SEs).
- Gateway's RunawayRabbit (feat/gw-rabbit-blow, #607, 2026-11-18): its hop sound (exeRunaway: startJumpSound each
  time its Run BCK passes frame 3 while WalkerStateRunaway runs: SE_SM_RABBIT_JUMP, SE_SM_RABBIT_JUMP_WATER in water;
  the port's rabbits ran silent) and the star piece on it (receiveMsgPlayerAttack, update_shots' gw_shot: Body 70 at
  Spine while it runs away; setVelocitySeparateHV 20 / 20 away from the piece, SE_SM_RABBIT_STAR_PIECE_HIT /
  SE_SV_RABBIT_STAR_PIECE_HIT, RR_BLOW: WalkerStateBlowDamage's Blow (Damage, 0.99 friction, gravity 1, turned 15
  degrees a frame against its velocity; on the ground past step 5 DamageLand) and BlowLand (30 frames), then Runaway;
  caughtable all along). Left: isMsgLockOnStarPieceShoot (the shot is not drawn to it), the blow from other actors,
  isBindedGroundBrake's water sound (the walkers keep no floor code). Test: `gateway` with XF=-DGW_SHOT_TEST (a
  piece at each rabbit 20 frames into its run). Seen in PCSX2 (HeavensDoorGalaxy/1): each rabbit blown by the piece, back to Runaway, still caught, the chase ends; the hop seen once a rabbit (the test catches it at once). HeavensDoorGalaxy's sound pack lacks SE_SM_RABBIT_STAR_PIECE_HIT / SE_SV_RABBIT_STAR_PIECE_HIT (se?): sound.py --pack HeavensDoorGalaxy.
- OceanFloaterLandParts (feat/509-ocean-floater, #509, 2026-11-18): OceanFloaterTypeU was a still model. statics.inc
  st_floater_u after OceanFloaterLandParts.cpp: Wait on its rail, Move from its demo's action (the rail mover runs
  only then: st_floater_rail in update_railers), SE_OJ_HUGE_FLOATER_MOVE_ST / LV / ED and RiseBubble, Done at the
  demo's last step with フローター浮上 set (seq_done_setup: after a miss it starts risen, its SW_A on). Test
  XF=-DFU_TEST, OceanFloaterLandGalaxy/1: the fixation broken, "move", "risen", "done, set", after the miss "already
  done". Needed #601 (it vanished at its rail's end). Repack: OceanFloaterLandGalaxy's effects (jpa.py NAMED).
  Left out: LodCtrlPlanet, the rail mover's acceleration (point_arg1) and time speeds (point_arg7).
- Enemy and boss sounds, first batch (feat/589-enemy-sounds, #589, 2026-11-18), from docs/sound-gaps.md's rows under
  Enemy / Boss, each read in Petari:
  - BombHei: SE_EM_LV_BOMB_FUSE with the alarm while its fuse burns (control).
  - StringSpider: SE_EM_LV_STRSPIDER_SWING2, and both swing sounds' volume from its speed (startSwingLevelSound:
    2..12 / 5..25 as levelA 0..100, modifySe_Takezawa).
  - BossStinkBugBomb: the ground sound's volume from the impact (10.5..30 as 0.3..1), SE_BM_BOSS_BUG_BOMB_GROUND_WATER
    (from level 50) and BANG_WATER when its ground is a water floor (isBindedGroundWater: floor codes 20-23).
  - BossStinkBug: SE_BM_LV_BOSS_BUG_RUN_ADD_WATER in GroundRun / CoolDown while a leg stands on a water floor
    (isLegInWater; the port has no leg ground checkers: the floor within 30 of each foot joint, bsb_leg_in_water).
  - BegomanSpringHead: its nerves kept in the walker (jc: Wait, hopping, HopEnd) from the body's tryHopStart /
    tryHopJump / tryHopEnd calls (Turn, Shake, Trample, HitReaction, Blow, Hide): SE_EM_BEGOMAN_CLOSE_SPRING at
    HopEnd's first step; Blow's HopEnd at sBlowFrame less the clip. The head is still drawn in one pose.
  - TripodBossFixParts: the parts with a Warning BRK (BodyA, Foot, Leg2A and their Bloom models: TBP_WARN) start
    SE_BM_TRIPOD_MARKER once Mario rides the boss on the ground and stop it when he has just left (tb_marker; the BRK
    not drawn, the stop without its 60 frame fade).
  - KoopaJr on his ship: a star piece on his sensor (175 at 175 up) is reflected and starts his reaction from Wait
    (SE_OJ_STAR_PIECE_HIT_ENM_F, Damage with SE_BV_KOOPAJR_DAMAGE_S and his 20 star pieces once, Recovery).
  - tools/sndgaps.py NOT_PLAYED: names Petari holds but never plays are no longer counted (KuriboChief's Trample and
    BombHei's PursueHit nerves are never set, nor Karikari's Release (so no Frozen sounds) / InTornado, BossStinkBug
    FlyHigh's ToGround / ToFly, BombTeresa's BallAppear; Polta's shout is an unused string; the fire bubble's reflect
    is the second player's pointer).
  Tests (XF=-DSE_LOG, the `se+` / `se?` lines): `strspider` KoopaJrShipLv1Galaxy/1 (SWING1 plays, SWING2 asked: `se?`,
  not in the pack yet), `begoman` with the BEGO_SPRING recipe of #350 (CLOSE_SPRING 180 frames less the clip into each
  Trample), plain with -DKJ_TEST (the hook shoots Koopa Jr. every 200 frames: `koopajr: reaction`), plain with -DTB_TEST
  -DDKJ_TEST (the demo's talk pressed through: `tripod boss: warning on, 14 markers`, `warning off`, the fight to its star;
  14 sounds start at once: to be heard once TriLegLv1Galaxy's pack has the SE). A sound pack holds the SEs the engine names: the new names are `se?` until their packs
  are cut again. Not run: BossStinkBug's water sounds (no `bsb` run found a water floor under it). Left:
  BegomanSpringHide's baby (SE_EM_BEGOMAN_LAUNCH_BABY: slice.py has no BegomanBaby for it), BombHei's
  carrying (next PR), HomingKiller's Torpedo sounds (the map objects' list). Repack: sound.py --pack BattleShipGalaxy,
  CannonFleetGalaxy, TamakoroExLv2Galaxy, KoopaJrShipLv1Galaxy, OceanRingGalaxy, PhantomGalaxy, HoneyBeeKingdomGalaxy,
  OceanFloaterLandGalaxy, TriLegLv1Galaxy, FloaterOtaKingGalaxy.
- The lava hazards' sounds (feat/593-lava-se, #593, 2026-11-18): update_prom / update_steam / update_geyser had the
  nerves and no sound. LavaProminence: SE_OJ_LV_PROMINENCE_SIGN through Sign (at the rail's start) and
  MoveStartExtra, SE_OJ_PROMINENCE_START at MoveStartExtra's first step, SE_OJ_LV_PROMINENCE_MOVE from there on,
  SE_OJ_LV_PROMINENCE_END through MoveEndExtra. LavaSteam: SE_OJ_LV_LAVA_STEAM_OUT through Steam. LavaGeyser:
  SE_OJ_LV_LAVA_GEYSER_SIGN from Sign to ShootKeep, SE_OJ_LAVA_GEYSER_SHOOT at ShootUp's first step,
  SE_OJ_LV_LAVA_GEYSER_KEEP from ShootUp to ShootDown. Left: LavaProminenceTriple, LavaHomeSeesaw and
  LavaJamboSunPlanet (not ported: static models). **Release: sound.py --pack** HellProminenceGalaxy,
  FloaterOtaKingGalaxy and the other galaxies that place them (simplest with the full repack).
- Rail movers of stop type 0 were killed at their rail's end (fix/601-rail-stop-kill, #601, 2026-11-18): game.c
  update_railers' chain of the end types let every part of MoveStopType 0 that is not a UFO fall into the last
  `else` (row_kill: type 3's Vanish), since the UFO's end shake was put there (d189a3f). Petari:
  MapPartsRailMover::restartAtEnd, type 0 is Wait. Found with OceanFloaterTypeU (#509), which vanished at the top of
  its rise. Engine only. Not looked for: which other placed parts of type 0 had been vanishing.
- StageEffectDataTable's SEs (feat/stage-se, #588, 2026-11-18): the port played eight names of Petari's table, on
  rail movers only. Now `engine/src/stage_se.inc` is the whole sStageEffectSeDataTable (155 names: start / moving /
  stop SE, the stop SE's step, the riddle type) with sStageEffectPadDataTable's rumbles and the kind of the class that
  makes each name (NameObjFactory), generated by `tools/stage_se.py`; `Inst.stage` is an instance's row. game.c
  stage_edge (tryStageEffectStart / Stop: the Start / Stop effect, the SE, SE_SY_READ_RIDDLE_S for a type 1 start or a
  type 2 stop, the rumble and the shake under the camera table's distance) and stage_moving (tryStageEffectMoving), by
  kind: R RailMoveObj's family in update_railers (as before, now every name), I IceVolcanoUpDownPlane (the moving SE
  only with Mario not 380 under its plane), D RailDemoMoveObj and K SideSpikeMoveStep (the SEs alone), O RotateMoveObj
  in update_rotors (start as its rotator turns, stop at a hold / its end / SW_B off), A the AnmModelObj family in
  update_anmmodels (exeMove: the moving SE under the stop SE's step, the stop SE and chime at that step, the moving
  rumble and infinity shake, the stop rumble / shake at isDone; HeavenlyBeachUnderRock's water on in Done), S
  SimpleMapObj (MapObjActor::control: the moving SE always), UFOKinoko (control's moving SE, its Start / Stop). Left:
  the classes not ported at all that ask the table by name (HipDropMoveObj: LavaObstacleRockShell / HomeA,
  ForestObstacleWoodA; QuestionBoxGalleryObj), MapObjActor::appear's start SE and its riddle chime for a SimpleMapObj
  shown by its SW_APPEAR (needs each name's class), the rotators' start SE at a reverse (isOnReverse), the Start /
  Stop effects of classes not in jpa.py NAMED. **Release: sound.py --pack for every galaxy** (the table's names are
  in game.c's sources now: simplest with the full repack).
- #590 GameAudio's directors (2026-11-18, agent bgm): AudBgmConductor::movement's water states (bgm_conductor_tick:
  while STM_GALAXY_03 / 04 play, the BGM's state 1, 5 with the camera in water, 4 with the shell's jet, 6 with both;
  the mixes were in mbgm_tab already), AudCameraWatcher (water_obj at the camera: SE_AT_LV_UNDER_WATER, state bit 2;
  MarioSwim's jet sets bit 4), AudioEffectArea + AudEffectDirector (update_audio_effect: the area Mario, or for types
  3 / 4 the camera, is in by its priority; type 3 the BGM's volume to 0 over 90 and SE_AT_LV_WATERFALL_CAVE, type 4
  SE_AT_LV_PHNCV_TERESA_ROOM; 23 areas, 20 of them type 1 = reverb only). ponytail: no AudEffector (reverb send,
  cutoff, special effects), no setFarCamera. Tests: `swim` (HeavenlyBeachGalaxy/1, XF=-DAUDIOFX_TEST: from frame 1500
  Mario put in each AudioEffect area). Repack: slice.py LOGIC AudioEffectCube / Sphere / Cylinder (every galaxy
  with one), tools/sound.py scenario_keep (the sound.bin of every scenario with water: SE_AT_LV_UNDER_WATER; with those areas: theirs).
- #587 BGM calls nothing made (2026-11-18, agent bgm; docs/sound-gaps.md's list of Petari's BGM calls gone through by
  file): the title's STM_TITLE (TitleSequenceProduct: at the logo, stopped over 75 at A + B) and the file select's
  MBGM_FILE_SELECT (FileSelector::exeTitleEnd; its state 5 far / 6 near by the camera: updateBgm; stopped over 90 at
  the start demo): FileSelect played the default galaxy stream before (game_bgm_first leaves it alone now). The
  result window's sub BGMs (StageResultInformer: BGM_ASTRO_RETURN, BGM_HIGH_SCORE, BGM_NEW_GALAXY at its information
  window; the staff roll's too), TicoFat::exeInfo's BGM_APPEAR_PLANET, TicoDemoGetPower's BGM_STAR_POW_GET (step 10 of
  the spin demo's part 4), ScenarioSelectLayout (BGM_SENARIO_SEL_2 unless BGM_SENARIO_SEL plays, stopped over 30 at
  the fade out and at once at the cancel), GameStageClearSequence's grand star fanfare (BGM_GRAND_STAR_GET / _2 at step
  53 instead of BGM_CLEAR), MiniatureGalaxy's open of a grand star galaxy (stop over 30, BGM_KOOPA_APPEAR, then
  MBGM_ASTRO_DOME_2), SphereSelectorHandle's states of the dome's BGM (appear 2, turning 4 / 3, confirm 6 / 5, disappear
  1) and SE_AT_LV_ASTRO_DOME_WIND_2, TalkBalloonEvent (the BGM at half volume over 30 while a balloon is open, back
  over 60; the volume is whole again at each scene's start), GalaxyNamePlate's SE_SY_ASTRO_GALAXY_NEW_EFF,
  SE_SY_THANK_YOU_LUIGI. EarthenPipe::processBgmPlayerIn / Out (pipe_bgm: the partner pipe's arg4 a BGM number of
  the stage's, arg5 a state number; 39 pipes: Good Egg's, Honeyhive's, the beach's...): going in stops another BGM
  over 60, coming out starts the partner's. DesertMovingLand::exeMoveSign in the sand UFO's demo (stop over 60,
  then MBGM_GALAXY_02_HURRY as it goes down). game.h: game_bgm_sub / game_bgm_is / game_bgm_state.
  Left: Kinopio's star mode (MBGM_KINOPIO_TANKEN_B: its TakeOutStar is not ported), PowerStar's grand star demo
  (BGM_KOOPA_GRAND_STAR_1 / 3, MBGM_STAR_EXIST_2: #548), BGM_GALAXY_COMPLETE (no galaxy complete window), PlayerMissLeft
  (SE_SY_PLAYER_LEFT_DEC: the layout is not in the packs), SE_SY_TICO_WAKE_PLAYER (GameSequenceProgress holds the move
  to HeavensDoorGalaxy 300 frames: our scene switch does not run frames), PowerStarList's capture (no capture).
- Carried drops (fix/491-drop-carried, 2026-11-07): game.c drop_taking after MarioActorTakeMsg.cpp
  damageDropThrowMemoSensor / rushDropThrowMemoSensor: the held JetTurtle's DAMAGEDROP (resetPositionAndVanish: Vanish /
  VanishRed / VanishGold, Restart or killed when _E0 is off) and RUSHDROP (its Drop nerve: up 10, ahead 10, boundDrop,
  gravity 1, reset(0) at 90: jet.phase 3), resetJet, tryReleaseBombTeresa on a damage. damage: the MarioDamage paths,
  the game over, the black hole, MR::tryPlayerKillTakingActor (RaceRail prep / reset, Syati's WaitBlank, GhostPlayer's
  WinDemo); rush: the mode changes, settingRush (mode_rush's binds, Fluff, SpiderAttachPoint). Test `jet` XF
  -DDROP_TEST=1 / 2 OceanRingGalaxy/1: taken, dropped at 600 (vanished, revived / Drop, reset at 90, revived).
  (Pole, the plants, Creeper, SpaceCocoon, JumpBranch: rush_drop.) Left: JumpStand, SwingRope, Sandstorm binds.
- #578 ChangeBgmCube, RestartCube's BGM change, BgmProhibitArea (2026-11-18, agent bgm): game.c update_bgm_cubes after
  AreaObj/ChangeBgmCube.cpp (arg0 0: the stage's BGM number arg1 of AudStageBgmTable's sStageBgmSet = stage_bgm_set,
  nothing when it already plays, else its mute state number arg2; 1: stopStageBGM over arg1 with BGM number arg2 next;
  2: the mute state number arg1 over arg2), stage_bgm_change shared with RestartCube::changeBgm (its arg1 / arg2: 55
  placements name a BGM). cube_bgm_invalid is AudSceneMgr::_1D (setCubeBgmChangeInvalid: every miss, startAfterBossBGM,
  three boss BGMs), cleared at each scene; MR::clearBgmQueue (bgm_last / bgm_next) with it. BgmProhibitArea is written
  but no stage places one (its table names OceanPhantomCaveGalaxy and a test map). Plain build XF=-DBGMCUBE_TEST
  (overlay wt-bgm): BattleShipGalaxy/3: a type 1 cube stops the BGM over 150, type 0 cubes start MBGM_GALAXY_13 and
  MBGM_GALAXY_01_TOMB, the cubes of the BGM that plays do nothing, none after the miss. The cubes around the start fire
  once before the scene's own start of the stage BGM (the starter's), which then restarts it: left as it is.
  ponytail: setNextIdStageBgm as bgm_next (started once the stream stopped). Repack: every galaxy with a ChangeBgmCube
  (slice.py LOGIC; they were dropped from the packs): 110 cubes in 14 galaxies and 6 zones.
- NPC reactions (feat/npc-reactions, #586, 2026-11-18; docs/sound-gaps.md's NPC classes): npc_react returned its spin
  and pointing starts in bit 0, the trample's (a spin by a Kinopio / PenguinMaster / TicoFat played the trampled
  voices): each start has its bit now, plus 16 for NPCActor's _DB (a star piece reflected on the body: update_shots'
  npc_shot on the sensors npc_react lists each frame; _E5 between the trample and the spin as updateReaction), and
  near 0 (_12C) takes the spin as his spin attack on the body. The star piece voices of Kinopio, PenguinMaster,
  TicoComet / TicoShop, TicoFat, PenguinSkater / PenguinRacer (their Reaction clip). npc_reaction (game.c): the
  Reaction nerve of the NPCs that had none, from update_npc_turn (Tico / TicoAstro / TicoStarRing: a star piece is an
  attack and starts Delight, its Spin clip and Common_Tico000 forced; Penguin; PenguinCoach; Caretaker, and its
  SE_SM_LV_CARETAKER_WAIT; Rabbit), update_bees (HoneyBee::control), update_talkers (Butler / ButlerMap::control),
  LuigiNPC's Wait (and the star piece on the tree: SE_SM_STAR_PIECE_HIT, OnTreeFall) and Rosetta's talk in the
  Observatory. Their sensors, _12C, clips and sounds: the comment over npc_reaction. Not ported: SE_BM_BUTLER_ABSORB
  (Tico.cpp:297: no such name in the sound table), the POINTED_2P names are played from the port's pointer (R2),
  Rabbit's Behavior_Wait nerves (HOP / CHANGE_*: no placement has arg1 0), PenguinStudent (no Reaction nerve in
  Petari). Test: `talk` with XF="-DTALK_CLS=n -DREACT_TEST" (a drop onto the talker, a spin, the pointer, a star
  piece). Seen in PCSX2: Tico (EggStarGalaxy/1: trampled, spun, pointed, Delight), Rosetta (AstroGalaxy/1); the other
  classes share the code and were not run. EggStarGalaxy 1's sound pack answers `se?` (not in the pack) for
  SE_SV_TICO_TRAMPLED / SE_SV_TICO_POINT although docs/sfx-cut.csv keeps them: the sound packs need cutting again.
- MarioLauncher, the cannon Mario rides (feat/566-mario-launcher, #566, 2026-11-18): engine/src/mario_launcher.inc
  (ml_*) after MapObj/MarioLauncher.cpp, its nerves in Petari's order (Wait, Ready, PlayerIn, Prep, Aim, Flight, Kill,
  Land, Reject) with their frames and sounds; the model's Wait / Active / LookUp were already packed (WAIT_SKINNED):
  no repack. The aim is CameraDPD (the right stick's pointer turns the view, A = X shoots along the pointer's ray,
  B = O gets out), the flight CameraObjParallel, both through camera_prog_start every frame. The shell flies straight at
  40 (no MarioLauncherAttractor is placed anywhere) until its binder (80 at 180 ahead) meets a face that is not the
  launcher's, water, or 360 frames (the abyss miss). The end of the bind is MarioActor::endRush's: landing type 1
  (m->land_type 1, his last bound move as the jump): checkHeadPoint's blow (already there for the ScenarioStarter),
  Mario.cpp:1948's snap to the ground going down head first, doLanding's SuperSpinDriverEnd + 共通着地大 and the hard
  landing when his head was against the ground (ml_head). An enemy's attack, a push or a black hole in flight ends
  the bind (doLanding). Test: `build.sh launcher "" KoopaJrShipLv1Galaxy/1` (XF=-DLAUNCHER_N=k the k-th launcher,
  -DLAUNCHER_B the reject). Seen in PCSX2: KoopaJrShipLv1 1 (row 7: ready, aim after 2.4 s, the shot along the
  pointer's ray, 360 frames of straight flight into space, the abyss miss) and BattleShip 2 (rows 142 / 143, type Up,
  both inside a BreakableCage the test does not break: the shell binds on the cage 5 frames out, then the type 1
  flight's blows inside it). Not seen: a flight that ends on a planet's ground (the head-down hard landing), the
  flight in a build with the miss events. Left: MarioSukekiyo for that landing on Sand / Ice / Wet (suke_start(m, 0)
  of #565, not merged yet), and (ponytail in the file) the Sight layout (Sight.arc is not in layout.py's LAYOUTS: the
  pointer's cursor marks the aim), the guidance layout, the DPD fovy, the push's punch back.
- #9 (issue #3) EE performance: Good Egg bench, EE time a frame (render_begin's flip / VIF / clear wait now printed
  apart: ~3.4 ms of the old "draw" was that wait): start view 19.9 -> 12.5 ms (logic 6.7 -> 5.1, draw 12.7 -> 7.0),
  path 16.4 -> 11.5, worst 38-42 -> 26. Clip cache sized per clip (inflates 8300-15000 -> 7-22 a bench), skinned
  batches written straight into the VIF chain (emit_batch, checked equal to packet2's), OceanSphere off outside the
  view, clip-name hash, NDEBUG, pickups' one sin / cos, bloom / area rows listed once, kcl_check_sphere early out.
  route EggStar 1 identical (star at frame 3781). Tried, no gain: ocean GS registers precomputed, lazy projection.
  Ideas left: Mario's anim_skin several times a frame, plants (CutBush / FlowerGroup ~1.3 ms), update_mario ~1 ms,
  launched pieces, items, ocean spheres on screen (~2 ms). Second round in progress.
- #7 (issue #6) star return demo: MarioHair and Cap0 hidden in ResultWaitStart (21-221), DemoFlyLightDemo at step 30
  (needs AstroDome / AstroGalaxy repacked: slice.py MarioHair extra), the Butler lecture's pointing SE. Skipped:
  PointerGuidance / StarPieceCounter TicoEat mode, CinemaFont26 (two text fonts in subs.bin), camera interpolation
  back after demos, BGM fade-in. Seen: the result window stops the whole game update (Mario's anim too); Petari keeps
  the scene running.
- Sound agent (branch agent-sound2, PR: see the issue "ME sequencer and missing streams"): the seven streams bgm_tab
  named but out/music lacked (title, ev_prolo01 / 01_b / 04, ev_kuppabt01, first_astro, second_astro) converted;
  music.py now writes AST loop flag 0 as a one-shot (staffroll, prolo04, first / second_astro). The ME sequencer
  (engine/src/me.c after RhythmLib; me_has / me_start_system = MR::hasME / startSystemME; notes through se_seq.c's
  se_note), its rhythm from tools/rhythm.py's <stream>.rhy (each rhythm BGM's sequence run offline: beat callbacks,
  chord / scale against the stream's samples; audio.c loads it with the music). sound.py --pack carries JaiMe.arc
  (SNDB header 80 bytes: [15] metable, [16] defaultme; older packs: no ME) and the MEs' waves. Host test test_me.c.
  **Release agent, to copy:** out/wt-sound/music/* (the 7 new .pcm, SMG_staffroll_strm.pcm rewritten as a one-shot,
  74 .rhy) into out/packs/music; then every sound pack rebuilt with this branch's tools/sound.py (out/sound_all.sh,
  and the shared out/packs/sound.bin) so they carry the ME data and waves; tools/disc.py now packs .rhy.
  Dev runs: XF=-DPACKS_OVERLAY=wt-sound also reads music/ from the overlay (audio.c m_open).
- #8 (issue #5, partial) Good Egg rim: tools/dolphin/trace.py (Mario every frame in Dolphin, frames labelled by his
  timers _3CE / _3BC), _41C starts at 0 and slip_keep's misuses replaced by Petari's conditions, tryDrop's _8F8 branch.
  The Wii at g 130 takes a 60.7 deg face (checkGroundOnSlope), slides g 131-132, drops g 133, lands g 142; the port
  takes the 58.7 deg one 14 higher and walks on. In progress: checkGround / checkGroundOnSlope (patch
  D:/smg-ps2-wt/goodegg-checkground-wip.patch), Petari's binder 60 (the port's sphere is 50 at 50), the shadow pull.
- gaps8 (branch agent-gaps8, from fix/host-tests): TicoStarRing talk (its galaxy name as the talk's string
  argument, TalkDirector's yes / no node: A answers Yes, Meta on Yes), KoopaStatue (explosions break it:
  KoopaStatueBreak's clip, left on its Break BVA), Hanachan (5 parts, rail walk, trample / angry pursue / overturn /
  pressed), StringSpider (walker kit WALK_STRSPIDER: its string and swing), BegomanSpike (walker kit WALK_BEGOSPIKE
  with BegomanBase's nerves, the attack permitter, electric rails), SpiderMapBlock (hip drop: its coin to velocity),
  SpiderCoin (R2 + cursor frees it; its SpaceCocoon). Test modes: `talk` with XF=-DTALK_CLS=7 (AstroGalaxy/1),
  `statue` (KoopaBattleVs3Galaxy/1), `hanachan` / `strspider` (KoopaJrShipLv1Galaxy/1), `begoman`
  (BattleShipGalaxy/3), `spiderblock` (OceanPhantomCaveGalaxy/1), `spidercoin` (StarDustGalaxy/3); the new tests
  count frames from Mario free (game_test_free). Overlay packs: out/wt-gaps3. All seen working in PCSX2 but
  spiderblock (GhostShipCaveZone never streams in there: the same zone-room limit as below) and SpiderCoin's pointer
  (StarDust 3's boss camera keeps it off screen; the test frees them directly).
  The repack must pick up (tools/slice.py, tools/msg.py): msg.py DIRECT TicoStarRing (AstroGalaxy);
  EXTRA KoopaStatue ("#Break", "KoopaStatueBreak"), Hanachan (HanachanHead / Body / BodyS), StringSpider
  (StringSpiderString), BegomanSpike (BegomanSpikeHead, BegomanBrokenPiece), SpiderCoin (SpaceCocoon); SKINNED_OBJ
  KoopaStatueBreak, BegomanBrokenPiece, HanachanHead / Body / BodyS; BRK_POSE the Hanachan parts; NO_DRAW + LOGIC
  Hanachan. Galaxies: AstroGalaxy, KoopaBattleVs3Galaxy, KoopaJrShipLv1Galaxy, BattleShipGalaxy, OceanPhantomCave,
  StarDust, and every other one with these classes (Hanachan: HeavenlyBeach, FlowerPlanet, EringiPlanet, ForestHome,
  WormEaten, Poihana, ReverseForestHome zones; StringSpider: OceanRing, PhantomNest, TeresaHouse; KoopaStatue:
  PhantomNest, TeresaHouse; BegomanSpike: CannonFleet).
  SpiderThread (#198): the SpiderCoins bind to TombSpider's web (see TombSpider below).
- agent-perf3 (EE time, third round; on fix/host-tests): the sampling profiler works in PCSX2 now (`XF=-DSAMPLE_PROF`,
  `-DPROF_FROM= -DPROF_TO=` for a route's stretch; `python3 tools/prof_map.py <emulog> <nm -n of the ELF>`: self time
  by function and strcmp / memset / sin / cos / snprintf callers) and the route test prints the EE's time each 200
  frames (`route perf f N: logic, draw without the waits, worst`). Exact changes only (same functions of the same
  inputs; bench end states and the route's log line for line unchanged, star at 3781), except the drawings' angles
  that turn with the frame (taken within one turn). Good Egg bench, start view: logic 4205 -> 3026 us, EE draw 7139 ->
  5771; path: logic 4112 -> 2968, EE draw 5623 -> 4630. Route: logic 7758 -> 4816 at f 600, 6644 -> 4407 at f 3200,
  worst frames 92 -> 30 ms (f 1400), 88 -> 16 (f 3000). What it was: names looked up by strcmp walks every frame
  (area classes, scene_type / scene_model, Mario's anim names, rows by class; at a rebind once a row), sines / cosines
  of unchanging rotations (areas, camera areas, joints) and of huge angles (newlib's slow reduction), memset for
  small matrices, gravity_at over every gravity (now a grid), skinning on the FPU (now VU0). Ideas left: KCL
  (kcl_check_sphere 0.5-0.8 ms a frame in heavy places; kcl_each walks every KCL instance a query, ~0.35 ms: moving
  parts keep a grid from being exact), draw_model_ ~1 ms (skinned batches), particles fx_draw + render_sprites +
  fx_update ~1 ms (on the EE), Mario's pose ~0.36 ms (30 joints, 4-track blend), walkers posed one by one, zone swaps
  and rebinds (game_rebind on a kill / switch: the whole instance table again, 2.8-11 ms a call, `route perf`'s
  rebinds; a class's flags made once per type would cut most), fx_anim's strcmp search a skinned draw with effects,
  se_update's powf / sinf a channel a frame. Bench builds only: render_text's debug lines (~0.6 ms) and PCSX2's host reads (fread walks every
  FILE: _fwalk_sglue) inflate the numbers. No pack format change.
- perf, Petari clipping (PR #63 on): obj_clipped ports ClippingActorInfo per class (Tico / LuigiNPC default sphere,
  SuperSpinDriver). For the release agent: the pack's rows lack ClippingGroupId (SHORT, -1 none) and ViewGroupId; with
  them ItemBlock (ItemBlock.cpp:72 setGroupClipping) and the ViewGroupCtrlCube far level could clip as Petari does.
- zones (branch agent-zones): every zone streams in when Mario needs it. main.c: the room for zones he needs is the
  region's free bytes (the low packs' sum was subtracted as a swap reserve and then counted again in the set: 4503
  instead of 6510 KB in PhantomGalaxy/1); the nearest needed zone not yet in is the one always taken (it used to be the
  main stage he stands on, so a second zone came only "if it fit"); the zones he only heads for keep the old reserve
  (zone_room_bg: no load pause for a maybe); a full zone stays full while it fits (leaving the house no longer
  reloads); when the kept packs split the free bytes, pend_evict_all frees every stage pack and reads the set again in
  one piece. Load lines: `packs: <scen>, n zones (room / in the background)`, `packs: zone X never fits` (it then
  stays low, no hang). tools/zone_fit.py lists offline every zone of out/packs that can not fit (slice_all.room).
  slice_all.py: ROOM 9.1e6 (measured 9.18e6 with the test ELFs' 13824 KB region) and room() less letter.bin (loaded
  in every galaxy while Luigi is missing). Checked in PCSX2: torch (PhantomGalaxy/1: TeresaHouseZone in at the first
  torch, coin 84 popped and taken, coins 1), spiderblock (OceanPhantomCave/1: GhostShipCaveZone in, 7094 of 7150 KB;
  SpiderMapBlock found). Still wrong in spiderblock (not zones): the hip drop lands on GhostShipCavePlanet at y -163,
  122 over the block's origin, so the block is not hit; Mario then stays in HipDropLand (m_proc_hip no longer runs).
  **Repack must redo** with this branch's slice_all.py: AstroGalaxy (all), OceanPhantomCaveGalaxy, PhantomGalaxy (and
  then `python tools/zone_fit.py out/packs` must list none): with the old packs 13 zones are over the new room
  (letter.bin aside): AstroGalaxy 1-5 (main and TridentZone), OceanPhantomCave 1-2 GhostShipCaveZone, PhantomGalaxy 1
  TeresaHouseZone. slice_all's shrink steps now go on to 0.6 / 0.5; the trial repack in out/wt-zones (overlay, those 3
  galaxies) fits all 76 zones (tightest PhantomGalaxy/1 TeresaHouseZone, 119 KB left; OceanPhantomCave/1 now 6541 of
  7155 KB) and AstroGalaxy 1-5 / OceanPhantomCave 1 went to a smaller ratio (simpler static models in the Observatory:
  look at it after the repack). engine/test/run.sh now tests the tree it lives in and strips the SRCS lines' CR.
- Release repack (agent-release2, 2026-10-30 / 31): out/packs backed up to out/packs-backup-2026-10-30 (all but music).
  With main's tools at cf026b7: lyt.py (menus.bin 598 KB with IconAButton / PointerGuidance, subs.bin 143 KB with
  CinemaFont26), slice_all.py (resident.bin 3.99 MB with the torch effects, resident_luigi.bin, all 136 scenarios;
  AstroGalaxy / OceanPhantomCave / PhantomGalaxy again with #35's room: `zone_fit.py out/packs` lists none),
  out/wt-sound/music/* copied into out/packs/music (7 .pcm, staffroll one-shot, 74 .rhy), every sound pack and the
  shared sound.bin rebuilt with main's sound.py (ME data). Logs: out/release_*.log.
  Coverage (tools/coverage.ps1 -Elf out/wt-release-cover.elf, one galaxy per PCSX2 lock; failed runs' logs kept in
  out/cover_logs): 115 / 123 ok (EpilogueDemoStage now left out: only reached with its demo sequence, `ending` test).
  Not ok: CannonFleet 1-5 hung in game_init after the "talk:" line (fixed, fix/cannonfleet-hang: not #24 but #33's
  gravity grid, whose cell count of a range 1e8 gravity overflowed the EE's 32-bit long; now 120 / 123 ok, CannonFleet
  1-5 boot and play to the cover line, route EggStar 2 star at f 3661); KoopaJrShipLv1 1 (Mario lands at
  the start, (-28500 538 -28200), and falls through to BlackHoleCube 38 in plain play too: the PhantomShipBridge row
  127 draws raised; its Move part's matrix was seen not following the joint's MoveA end pose; open); PhantomGalaxy 6 /
  BattleShip 1 / CannonFleet 1 (before the hang) are the cover test's landing (a black hole, a JumpBeamer's rings, a
  DeathCube edge at -7892 -8066 -237), not port bugs found. Fixed on the way (this branch): the scene logic array
  counted without FallsCube (HeavenlyBeach 1-5, HoneyBeeKingdom 3 / 5 crashed at boot), the death area line prints
  Mario's position. Seen and handed on: EggStar 1's own sound pack (10 MEs) crashed at boot (jump to 0 once
  SMG_galaxy01_strm.rhy loads; its ME table zeroed: fine) on the #30 engine; with main's engine and the final packs it
  boots and routes. The pack region is now 13568 KB with main's ELF (13824 when ROOM 9.1e6 was measured): the
  tightest zones (PhantomGalaxy 1 TeresaHouseZone 119 KB left) still loaded in the coverage run, keep an eye on it.
  Route EggStar 1-4 on main's engine and the final packs: 2, 3, 4 get their star; 1 crashes at boot with the route
  ELF (the same ME jump to 0: it depends on the ELF's layout, the cover ELF booted it), with its ME table zeroed it
  routes to the star at f 3781 as before. Release disc: build.sh plain ... FileSelect/1 disc, then main's disc.py
  (takes the .rhy) -> out/smg-ps2.iso.
- Pack region for the disc (release/astro-fit, 2026-10-31): #56 found the disc ELF (16879 KB end, 13312 KB region)
  left AstroGalaxy 1-5's main stage 134-232 KB over its room. Cause: every build linked out/slice/hd2.bin (6 MB of
  .rodata, slice_blob) though with packs (Galaxy/n, disc) main.c never reads it. build.sh now links an empty blob when
  given Galaxy/n: disc ELF ends at 10932 KB, region 19200 KB (zone_fit: all 906 zones fit, tightest AstroGalaxy/1
  TridentZone 5540 KB left); host packs ELFs 10732 KB -> 19456 KB measured in PCSX2 (zone_fit predicts the same). No
  repack: packs unchanged (still sliced to ROOM 9.1e6 / main.c PACK_ROOM, now the streaming bound, not the region).
  Checked from out/packs: AstroGalaxy 1, PhantomGalaxy 1, OceanPhantomCave 4 boot, no "never fits" / "no memory",
  59.9 fps; route EggStar 1 star at f 3781. Old ELF / ISO in out/bak-astro-fit.
- Disc build in PCSX2 (fix/prologue-freeze, 2026-10-31): PCSX2 takes an image over 452849 sectors (~884 MB) for a DVD,
  and with its real BIOS no file of our DVD is found, by the OSD ("open fail name SYSTEM.CNF;1" with -slowboot), by
  loadelf ("open fail SMGP_000.01;1" with fastboot) or by the game's own sceCdSearchFile ("packs: no PACKS.TOC" with
  -elf; disc type 0x14). Tried without effect: full BIOS boot, a two-sector root directory (PCSX2's image type then
  DVD), a UDF bridge (mkisofs -udf). A real PS2 DVD's mastering / mechacon key is likely what it wants. Under the CD
  size the same image is a PS2 CD (type 0x12) and everything reads. So: a CD-sized test disc with only the scenes
  wanted, built with main's disc.py into out/wt-disc, e.g. packs = the root .bin, FileSelect, PeachCastleGardenGalaxy,
  HeavensDoorGalaxy, movies/Prologue*, music/SMG_{ev_prolo,fileselect,title,galaxy24}* (330 MB), then
  `tools/run_quiet.ps1 -Elf <disc ELF of any test mode> -Iso <test.iso>` (new: with both, that ELF runs with the image
  as its disc, no ISO rebuild per test). Checked so: `title` (A+B, new file -> PeachCastleGardenGalaxy/1, prologue
  stream from the disc), `prologue` with XF=-DCATCHUP and EECycleRate -3 (PrologueA and PrologueB play through from
  the disc, with subtitles and rumble). The console's prologue freeze did not reproduce. Made robust since, as the
  likely console-only cause (Neutrino reads the ISO over udpfs): a sceCdRead refused or ending in sceCdGetError was
  taken as read (the movie then played a stale chunk, libmpeg lost the stream); now asked again and logged ("cd:"),
  a chunk that is not one ends the movie ("movie: chunk n bad"), and "movie: <name> frame n" every 600 frames says
  on the console's udptty log where it stops.
- gaps (2026-11-04, worktree D:/smg-ps2-wt/gaps, overlay out/wt-gaps): #143's placed classes with no behaviour.
  - Fountain / SpringJetWater (#331, game.c update_jet_waters): Fountain.cpp (its effect, SE_OJ_LV_FOUNTAIN, SW_A
    Wait / Move, SW_APPEAR) and SpringJetWater.cpp (Wait / Jet / End on DemoSpringWaterRiseUp part 1 湧き水上昇, kill
    at 60, setStageBGMState(1, 180)); both ACTMES_FOUNTAINJUMP (sphere 70 at 350 up or the 280 cylinder: MarioFlow).
    Test XF=-DJWATER_TEST: CosmosGardenGalaxy/1 (Fountain row 200: MarioFlow each time), CannonFleetGalaxy/1 (its
    demo requested: Jet at part 1, End 240 frames later, killed at 60). slice.py LOGIC, jpa.py NAMED for both.
    CoinSpot needs nothing: in Petari nothing sets mIsInTornado (CoinSpot.cpp), it only waits.
  - FluffWind (#328, game.c fluff_wind_*): FluffWind.cpp's effects along its rail (one every 600, kept: forever
    emitters) and FluffWindHolder::calcWindInfo feeding Fluff::updateWind (push along the rail, side speed 6, front and
    up lean into the wind, RideFlyOnWind / RideSpinUpOnWind, initAfterPlacement facing the wind; Fluff's SEs, Splash /
    Blur / HardWind effects, SW_A). Test `fluff` CosmosGardenGalaxy/1 (now timed from Mario's first free frame): takes
    hold, on the wind (45), spin up on the wind, carried ~5000 along the rail, lets go on the map. slice.py LOGIC
    FluffWind, jpa.py NAMED Fluff / FluffWind.
  - Rabbit arg1 2 / 3 lectures (game.c rabbit_lecture, #242): SpinLecture / JumpSpinLectureMove every 180 frames of
    Talk outside a long talk; seen HeavenlyBeachGalaxy/1. arg1 0 (rail escape) left out: no placement uses it.
  - SwimTurtle Penguin's shell (game.c penguin_turtle, RemovableTurtle): Koura~0 on its back, Mario takes it (touch or
    spin within 450) as a JetTurtle (Inst.jet 3), back on it once that is gone. slice.py EXTRA Penguin Koura~0.
    Test XF="-DGAP_TEST=22 -DDEBUG_HUD -UCATCHUP" HeavenlyBeachGalaxy/3.
  - NokonokoLand (round 2; game.c noko_update, walker WALK_NOKO): the Koopa Troopa on its rail after Petari (walk /
    look around / turn, attack, rattle on a star piece, shell by trample / hip drop / spin, ShellWait 180, its shell
    becomes its JetTurtle (an extra Inst, Inst.jet 2, Koura~0 / ~1 by arg0) Mario holds and throws, FlyAway / Dead,
    reappears 350 away). slice.py: SKINNED_OBJ + BRK_ARG NokonokoLand, EXTRA Koura~0 / Koura~1 (MODEL_ARC
    "<arc>~<brk>:<frame>"), BRK_ARG names -1 args ~0 (args are unsigned). Test XF="-DGAP_TEST=20 -DDEBUG_HUD -UCATCHUP"
    KoopaJrShipLv1Galaxy/1 (trample, shell taken, thrown, back) and OceanRingGalaxy/1 (the red one walking).
  - #166 PurpleCoinCounter (game.c pc_update, hud_pc): made with the scene's purple coins or its PurpleCoinStarter,
    valid at once or at the starter's SW_APPEAR, Appear / Wait, one up every 3 frames, killed and back with the
    default layout. Repack: resident.bin (layout.py LAYOUTS + PurpleCoinCounter, in the FONT chunk's LAYO) and
    HeavensDoorGalaxy (slice.py LOGIC + PurpleCoinStarter). Seen: `purple` (EggStar 5, "x093 /100"), `talk`
    HeavensDoorGalaxy/2 with XF=-DPC_TEST (the starter's switch forced at frame 300: valid, Appear, Wait).
  - #170 ShockWaveGenerator / CapsuleCage (game.c update_gaps: Inst.gap = GAP_*, nerves in row_turn / row_step, the
    rest in GapSt by row, kept across rebinds). Test: plain build with XF="-DGAP_TEST=<GAP_ kind> -DDEBUG_HUD
    -UCATCHUP" (A tapped through the opening; Mario put by each placement in turn: 1 spins at the generators, 2 turns
    the cages' SW_B on). Seen in HeavensDoorGalaxy/1: the shock wave demo and its camera, a Kuribo staggered; both
    cages open with their camera and go. Repack HeavensDoorGalaxy (jpa.py NAMED ShockWaveGenerator: its ShockWave
    effect; slice.py SKINNED_OBJ CapsuleCage: its Move clip).
  - #178 DriftWood (the ice spikes drifting on HeavenlyBeach's ColdTwinFallZone rails: 3 a frame, turning, they flip
    Mario out of water) and Shellfish (Coin / YellowChip: the open / close cycle, its item shown and taken, the lid's
    hit and Hi collision on the Lid joint, Low still beside it, a star piece's shock). slice.py: COLL_JOINT (the joint
    a MapObjActor's own collision follows, SKIN pad 1), KCL_PARTS "<class>#Static" parts (game.c: an invisible
    instance at its owner), EXTRA ShellfishYellowChip YellowChip; jpa.py NAMED DriftWood (Ripple). GAP_TEST 3 / 4 / 5
    (HeavenlyBeachGalaxy 1 / 2 / 1): a flip off a drifting spike; the coin and the chip taken from an open shell.
    Repack HeavenlyBeachGalaxy.
  - #190 Battlerock: BattleShipElevator (Wait till Mario lands on it, the エレベーター上昇 time keep demo, its rail
    mover then, start / move / stop SEs), BreakableTrash (BreakableCage CAGE_TRASH: an explosion breaks it,
    BreakableCageBreak's Break clip, SW_DEAD), UFOStrongA (the generic rotor / railer already moved it: now its move SE,
    the isDone rumble, shake and end SE, its MoveLimit collision as a "#Static" part following it). GAP_TEST 6
    (BattleShipGalaxy/3: Mario put in the elevator, its demo, up the rail), 99 (BattleShipGalaxy/2: each trash broken
    by an explosion). Route EggStar 1: star. Repack BattleShipGalaxy.
  - #201 UFOKinoko (its rail mover waits for SW_B or its demo's ＵＦＯキノコ登場 action; move SEs) and CoinBox (a hidden
    coin a spin within 600 brings out: CoinGet, then the coin at 30 up / 10 across). The #143 classes' nerves moved
    into GapSt (row_turn / row_step are the rotors' / railers': UFOKinoko is a rotor too). GAP_TEST 7 / 8
    (StarDustGalaxy/2). Left: PlanetRocket (a PlanetMap playing its own-name clip: slice.py AUTO_SKINNED leaves planets
    out, so no planet animates). Repack StarDustGalaxy (LOGIC CoinBox).
  - #208 Penguin (game.c penguin_wait): arg0 3 dives (SwimDive, S_DIVE) every 120-300 steps, arg0 4's jet sound, the
    Default / Stand / Dash ones' talk action Talk / TalkA / TalkB at random each loop. Seen: HeavenlyBeachGalaxy/1's
    diver every few seconds. Left: SwimTurtle's shell (RemovableTurtle), PenguinCoach's golden shell talk / star,
    PenguinStudent's school (talk branches and TakeOutStar not ported).
  - #218 Caretaker's actions (arg0 -1 / 1 BWaitStand, else Wait / TalkNormal), BRK_ARG Penguin (ColorChange arg7) and
    Tico (arg0): their colour models "<class>~<k>" (game_rebind_'s table). Caretaker's BodyColor BRK bakes to one colour
    (the registers it drives are not baked), its tidy-up mission is not ported. Repack: every galaxy with Penguins or
    Ticos (full repack).
  - NPC rails (round 3; game.c npc_rail_move, NPCUtil startMoveAction / tryStartMoveTalkAction): a Penguin with a rail
    moves on it (Penguin::init's speeds by arg0: Walk 1.5 / Swim 5 / SwimSurface 5 / SwimTurtle 10 / DashA 6, on the
    ground for Walk / Dash, reversed at an open rail's end, the Flow nerve Swim at 5), its action _11C while moving, the
    turn / talk ones standing or in a long talk. Penguins / PenguinCoach / PenguinStudent now talk (talkcls 12: their
    balloon 150 / 430 up). NPCSupportRail: a dead rail holder for PenguinSkater (race.inc sk_*). Test XF="-DGAP_TEST=23
    -DDEBUG_HUD -UCATCHUP" HeavenlyBeachGalaxy/1 (rows 339-347 walking, swimming, dashing, talking). Left: Kinopio's
    rail (tryStartArgs at each point).
  - Beach Bowl's swim test (game.c student_update / coach_takeout / pg_branch / pg_event): PenguinStudent's school on
    its rail (the leader Slow / Lead with its golden shell, KouraShine as an extra JetTurtle Inst.jet 4; the pupils
    _168 behind it, circling it), PenguinCoach arg0 1's branches (carrying, the golden shell), events (SW_A on,
    TakeOutStar: its action, the star from it after, star_pos coach_took). slice.py: EXTRA PenguinStudent KouraShine,
    PenguinCoach arg0 1-3 declares its star. Test XF="-DGAP_TEST=24 -DDEBUG_HUD -UCATCHUP" HeavenlyBeachGalaxy/2 (talk,
    Yes, the school leads, the shell taken, the coach's star demo). Left: the surfing coach modes (arg0 2 / 3).
- mario2 (2026-11-04), #168 PlayerKick: mario_kick / mario_kicked (MarioActor::sendBodyAttack's ACTMES_KICK: his
  cylinder on the sensor, status none, not damaged, no hip drop, within 90 degrees of his front; ランニングキック, its
  voice, pad 2) taken by a staggering Kuribo (36 / 30, three star pieces) / KuriboMini (22 / 25, three), a swooning
  PackunPetit (punchDown) or Petari (KickOut) and a coconut (isValidPushedFromPlayer). Kuribo arg0: no gravity, its
  rotation's up. scatter_pieces_player (MR::scatterStarPiecePlayer); PunchingKinoko's attackSensor as Petari (scatter
  10 at 30 and up, Hit effect, reflection x 1.6 / x 0.3, walkers through walker_blow, CrushedEnd FlipWeakJump,
  stopScene 5). Test `kick` (EggStar 1: a Kuribo spun, Mario walks into it: kicked, 3 pieces); `punch` now waits for
  the mushroom to bind. No pack change.
- mario2, #174 sudden gravity turn: m_gravity_turn (MarioActor::updateGravityVec(false): a turn of 0.4 pi or more
  holds the gravity 15 frames (_334), drops a grounded Mario off (_10._1A: tryJump, ショートジャンプ, the carried move),
  ショートジャンプ in the air, his jump halved / x 0.75, 2D stick cleared (_10.turning), the binder offset blended 15
  frames (_3AA), the head push over 160). Not in a launch star (doRush). Logged "mario: gravity turned N degrees".
  Route EggStar 1: star at f 4135 as main. ponytail: _F74, _2E0.
- mario2, #193 sounds / effects of #143's marks: Rock / Wanwan (rock_roll_se: roll / glitter level SEs, the bark
  every 120 within 600; bound, break, standby SEs; rock_rumble), cannon shells (75 + 100 from a launcher, the shoot SE,
  Shoot / LocusSmoke / Explosion / MisFire effects, KILLER_FLY / EXPLOSION / MISS_FIRE, HipDropDown hop, binder and
  attack x 1.3), MeteorStrike (cannon shoot, FALL once in view, ENV_FLY, MAGMA / BREAK, startRumble), AirBubble /
  AirBubbleGenerator (Wait / Generate after 6, coriolis move, KillWait, the bob, incPlayerOxygen 8, no 6000 limit),
  FireBar (center level SE, FireBarBall within 5000), TreasureSpot / CoinFlower (Glow within 2000, sensor 80 at 30),
  CocoNut (RollingSmoke, Land, WaterColumn, back once its place is out of the view, arg1), Mario's SpinRing / StepOn /
  BarrierBound / WaterBound / AirRecover; Kinopio / KinopioAstro reactions (kinopio_reaction: trample (Mario bounces,
  30 frames apart), hip drop (away jump), spin within 450, pointer; their voices). New effects need tools/jpa.py's
  NAMED / NAMED_ONLY rows in resident.bin; new SE names need every scenario's sound.bin. Seen in PCSX2 (overlay
  out/wt-mario2: resident.bin, EggStar 1 sound.bin): `rock`, `bubble`, `cannon`, `meteor`, `punch`, `npc` with
  XF=-DKINO_TEST (HoneyBeeKingdom 1: trampled x 3, spun); `se?` lines for the new names in the old packs. Left:
  CoinFlower Bloom / AirBubbleGenerator Generate / IronCannonLauncher Shot BCKs (classes not skinned: obj_anim
  would loop their first clip), TicoFat's reaction voices, DinoPackunVs2 (the whole fiery boss: its FireStrong /
  Fire attack variants belong to it), the stomp combo (only KoopaJrShip's 砲弾 and KuriboChief's 全滅用クリボー count:
  neither ported), SE_SM_LV_KINOMES_GOT_MAIL (only with the Wii Message Board mail).
- story, HUD counter animations: tools/layout.py tags the counters' quads (cu / cv / tu / tv of fill 0 / 255:
  wait.brlan's Sha* y curves, flash.brlan's TxtNumber C0, the CountUpPaneRumbler pane), game.c lay_anim_y / lay_text
  play them: Wait from each Appear, Flash + rumbler at a count up (Coin, Star, PlayerLeft's exeWait one by one,
  Purple; StarPieceCounter: Flash up, rumbler on any change, TCounter only). The flash is lyt's lerp(C0, C1, I): the
  glyph through C1 - C0, then C0 added (render.c Quad pad bit 1) under the digit's mask (msg.py: half-size masks
  0xE030 + digit in the text atlas's spare rows). Test: plain EggStarGalaxy/1 XF=-DHUD_TEST (coins, a life, a star:
  `hud test` lines; flash held at its peak from f 1100). Needs resident.bin (+100 B). ponytail: no counter light
  effects.
- story, animated planets: PlanetMap::init's startAllAnim (PlanetMap.cpp:67) for the planets with an own-name BCK
  (slice.py ANIM_PLANETS: PlanetRocket, PlanetDisk, ChoConveyorPlanetB) through AUTO_SKINNED (skinned, obj_anim
  plays the clip; the BTK planets already scrolled through anim_btk). Seen: StarDustGalaxy/1, PlanetRocket's debris
  (PartsA-C) turning, Mario standing on it. ponytail: PhantomHolePlanet (its collision follows the BCK's Move joint),
  BeamGoRoundPlanet / HatchWaterPlanet (own classes), TeresaMansionPlanetB's BRK. Repack StarDustGalaxy,
  PhantomGalaxy, FactoryGalaxy.
  Note for agents: `git stash` is shared by every worktree (one repository): a stash pushed in one worktree can be
  popped by another. Do not use it; commit WIP to the branch instead.
- Release repack (2026-11-06, main 6b9035b + #318): the old packs (all but music / movies) moved to
  out/packs-backup-2026-11-06 (a copy ran at ~1 MB/s on D:). Full repack with main's tools (out/release_2026-11-06.sh,
  log out/release_2026-11-06.log): lyt.py (menus.bin 939 KB, menus3d 174 KB, picturebook.bin 3288 KB new, title 1744 KB,
  ending 1477 KB, subs 143 KB), slice_all.py (resident.bin 4.31 MB with MarioTornado, resident_luigi.bin 4.37 MB; 136 /
  136 converted and fit 9.10 MB; down the shrink ladder: AstroGalaxy 1-5 TridentZone ratio 0.8 / 0.6 / 0.6 / 0.7 / 0.6
  with no layers, OceanPhantomCave 1 0.5 no layers, 2 0.6, 3 0.8, 4 0.7, PhantomGalaxy 1 0.8 no layers), `zone_fit.py
  out/packs` 906 zones, none over (tightest OceanPhantomCave 3 GhostShipCaveZone, 4 KB left; with the disc ELF 4431 KB
  left: ROOM, not the region, is the bound now), every sound pack and the shared sound.bin (1117 SEs, 32 MEs). Every
  line of D:/smg-ps2-wt/repack-todo.md up to #299 is in it. Checks: host tests; route EggStar 1 star at f 4215; coverage
  (out/rel-cover.sh, one galaxy per PCSX2 lock, out/coverage.csv, logs of the failures in out/cover_logs): 118 / 123 ok
  (KoopaJrShipLv1 1 now ok); misses PhantomGalaxy 6, BattleShip 1, CannonFleet 1 (the cover test's landings, as on
  10-30); FactoryGalaxy 2 crashed after its first three-zone swap: TicoFat's goods Anim (and the Creeper leaf,
  HoneyQueen's wing, TicoShop's goods) were allocated in-game above main.c's base_mark and freed by the swap (#314,
  fixed in #318: a pool from game_init; cover Factory 2, EggStar 2, HoneyBeeKingdom 1 then ok); EggStarGalaxy 1 once
  jumped to 0 at boot right after opening menus3d.bin (cover ELF), not again in two more boots (cover, plain): the
  layout-dependent boot crash noted on 10-30 (10-30 tied it to EggStar 1's ME data), still open: it also
  hit the route ELF once with #318 (out/rel-boot-EggStarGalaxy_1-route-crash1.log), the retry got the star at f 4215. Disc: build.sh plain ... FileSelect/1 disc, disc.py ->
  out/smg-ps2.iso (3315 MB, 2472 packs, ELF from 6b9035b + #318, not the boss PRs merged since); the 10-31 ISO kept as
  out/smg-ps2-prev.iso.
- Fast release flow (feat/fast-release, #553, 2026-11-16): the 2026-11-09 release took 100 min of repack (slice_all 37, the 136 sound packs one by one 62) and a 3.5 GB upload per fix. D: (SD card, exFAT, drvfs) is the cost: a third of a repack went in file calls and disc.py wrote PACKS.BIN at ~1 MB/s. Now `tools/release.sh [Galaxy,...] [jobs]` mirrors the inputs to `~/smg-repack` (WSL disk), builds there (sound packs in parallel, xargs -P) and copies back only the packs whose content changed; `tools/iso.sh [host]` builds the ISO there (disc step ~80 s) and rsyncs it to nuld through Windows' ssh.exe (a one-galaxy fix: 63 MB sent of 3.5 GB), restarting udpfs only when its journal has been idle 5 min; `tools/smoke.ps1` runs opening / grand / route in PCSX2 before an ISO (PASS / FAIL, exit status). Measured: EggStarGalaxy + AstroGalaxy (11 scenarios) 7 min 49 s whole, of which ~5 min is the first mirror in. Traps: ext4 is case-sensitive and the WSL kernel has no casefold, the tools name some files in another case than the disc's (`LayoutData/SignBoardBalloon.arc`), so the game's files and Petari live in a FAT image (`ci.img`, wsl_mirror.sh; WSL shuts down between calls: mounted again each time); lyt.py reads `data/fs/sys/main.dol`; sound.py needs scipy for a wave not in sound_cache; do not edit a script while it runs. budget.py's yaz0 is lru_cached, sound.py writes its headers only when they change. Tried and dropped: a cache of the converted VU1 geometry across a galaxy's scenarios (no gain measured, and SoramameZone.low came out different). Seen: the conversion is not deterministic run to run even with PYTHONHASHSEED fixed (VUMD of a few zones differs, sometimes in size): not looked into; it makes the rsync deltas larger than they need be.
- Console test of the 2026-11-16 ISO, three more (fix/555-camera-roll, #555 / #556 / #557, 2026-11-17):
  - #555 the camera upside down under Good Egg's first planet: cameraparam.bcam's `roll` was never read. The planet's
    underside cameras (DiskGardenZone c:002e TOWER and 20 more) carry roll pi: CameraDirector::calcViewMtxFromPoseParam
    turns the view about its axis (CameraManGame / CameraManEvent applyParameter: setRoll). CAMS entries are 136 bytes
    now (roll last; the chunk's header has the entry size, game.c widens the old 132-byte ones with roll 0).
    camera.c: CameraViewInterpolator on the camera's matrix as Petari (slerpCamera on the turn, the watch point and
    the eye's distance eased; reduceOscillation the same way): the old blend of eye / watch / up went through a zero
    up between a rolled camera and a plain one. A camera's reset reads the camera man's up before the roll (pose_up).
    isUpsideDownByRoll: Follow / Tower swap the round triggers. Not done: CameraDead / WaterPlanet / FooFighterPlanet's
    own use of the roll (not ported cameras). Test: plain XF=-DCAMROLL_TEST=1500 EggStarGalaxy/1 (`camroll ... ok`).
    Repack: every galaxy (scene.bin's CAMS).
  - #556 the pull stars of Good Egg 2 never came: the blue Luma is a cast of 青チコ変身 (Tico::init: _15C 1 whatever its
    arg1) and the port ran it as arg1 3 (talk, then gone). Now exeBlue0 (the talk's end: startTimeKeepDemo) and exeBlue1
    (Fly along its rail in the 移動 part's 40 steps, then Meta); the sheet's actions bring the four GCaptureTargets.
    Test: `talk` XF='-DTALK_CLS=2 -DTALK_ARG0=1' EggStarGalaxy/2 (`tico row 117: blue`). No repack.
  - #557 the walls of the house's room (MysteryGravityRoomZone) could not be walked: its GlobalCubeGravity is of
    Gravity_type Shadow, so no gravity reaches Mario there, and MarioActor::updateGravityVec then takes the ground's
    normal turned over on the ground (-_368) and the last gravity in the air (_240); the port kept the last up always.
    update_mario_ does it now (no sudden-turn handling while the gravity is zero, _10.turning). Not done: Mario.cpp's
    forceKill 28000 off his last safe place in a zero gravity spot, MarioJump's _334 gravity scale. Test: plain
    XF=-DGROOM_TEST=1 EggStarGalaxy/2 (over the corner bridge onto the wall, `groom ... ok`). No repack.
- Console test of the 2026-11-16 ISO, two engine fixes (fix/558-559-load-sound-save-window, #558 / #559, 2026-11-17):
  the sound stuck through a load: audio_stop closed the stream but audsrv went on playing its ring's last block (now
  audsrv_stop_audio, as movie.c does; heard only on the console, not checked in PCSX2). The save's window after a
  mission could not be seen: menu_draw drew it under the closed fade wipe (the save comes before FadeinAfterSequence);
  now after wipe_draw_quad / fade_draw. Test: `spiece` (the window over the black). No repack.
- Observatory dome doors (fix/astro-entrance-open, #551, 2026-11-16; real PS2): after the first Grand Star the Terrace's door stopped Mario: the game could not go on. AstroMapObj (AstroDomeEntrance, AstroLibrary) makes a Close and an Open collision and swaps them (setStateDoorOpenOrClose / exeOpen); the archives hold only close.kcl / open.kcl and slice.py took the first as the model's own, shut for good. Now open.kcl is the part "<model>#Op" (KCL_PARTS; "#Open" is over name32's 31 characters for AstroDomeEntranceObservatory, and name32 cuts silently), game.c tdoor 4 swaps it by isAlreadyOpen (door_place) and holds the Open BTK (BTK_NAME; the door's texture matrix) at 0 or its end: statics.inc's single st_btk_md is now a table (st_btk_set, reset by st_init). Tests: `astro` with XF=-DASTRO_DOOR=1 (AstroGalaxy/1: Mario walked from outside the door to its AstroChangeStageCube; =0, no grand star: stopped 331 from it), `grand` with XF=-DASTRO_DOOR=1 (HeavensDoorGalaxy/1: the whole return, then through the door: AstroDome's lecture starts). Repack: AstroGalaxy. ponytail: no Open nerve (the door opens when the result is over, not in ロゼッタ状況説明デモ; Open's BRK, StarLightMat_v's alpha, and SE_OJ_ASTRO_ENTRANCE_OPEN not played).
- HeavensDoor 1 cage (fix/hd-inside-cage, #548, 2026-11-09; real PS2): after ミニ太陽消失 the cage and the mini sun stayed, drawn and solid, so the GrandStar was out of reach. hdo_update's kill (Move's BTK end) was a bare row_kill: no rebind, so the instance list kept both. Now game_rebind after it. Test: `crater` mode, XF=-DHD_CAGE (HeavensDoorGalaxy/1): Mario inside, onto every panel, the casts logged. Leftover: GrandStar's demo nerves (Weak / WeakNoRotate / WeakToWait: hit sensors off until グランドスター復活) not ported ("demo: no nerve for GrandStar").
- Rosalina's eye patch (fix/539-btp-frames, 2026-11-08; real PS2): her visible eye was a flat grey disc. slice.py baked each BTP frame (swap kind 0x80) as its own TEX1 index, which no TEV stage samples, so tex.tev took the material's texture at its mean colour: every eyelid frame one grey-brown, the shut ones with no hole. Now bake_as puts the frame in the material's texture slot (as btp_first does). Not the 16-bit depth: her eyeball is 0.2 over the eye white, yet fine in PCSX2's software renderer. Seen: HeavensDoor 1 gateway (GW_FOLLOW) and AstroGalaxy 4 `rosetta` with the software renderer (exact GS), open and shut lids right. Every skinned model with BTPs changes: full repack. Leftover: Mario's ColorChange (Body1_v / Cap_v) and eyelid swaps take texs[mt["tex"] + d], which in Mario.arc is not MarioCap.1 / .2 (an eyeball / eyelid image) and is baked the same flat way: unverified, not changed.
- Prologue camera and title bloom vs the Wii (fix/garden-rail-camera, 2026-11-08, #529): the user's PS2 capture
  against the Wii walkthrough. CameraRailFollow ported (camera.c CAM_RAIL_FOLLOW: the eye rides its "Camera" rail
  (CameraRailHolder: usage Camera, path_arg0 the rail id; camera.py stores its l_id in num1) toward the target's nearest
  point less the margin, accelerating / stopping as Petari); the garden's road (c:0019, rail 26) and plaza (c:0002,
  rail 0) used it and ran as a level XZ_PARA. Camera areas with a SW_A are kept (CARE entries 48 B: SW_A, SW_B, starts
  invalid; game.c widens older 40 B blobs) and CubeCameraArea::movement runs each frame: the plaza's SW_A 10 area after
  PrologueA. lyt.c applies a layout's animations in the order they were started (LayoutPaneCtrl::start rebinds at the
  end): A then B on the title held ReactionA's PicBloomA at 255 over Decide, a logo-shaped glow on the file select.
  Test: `camwalk` (PeachCastleGardenGalaxy 1: the road walked, camera changes logged). Repack: every scene.bin with a
  RAIL_FOLLOW or SW_A camera area (repack-todo); the 2026-11-08 ISO has PeachCastleGardenGalaxy only.
- Release repack (2026-11-07, main 1984003): the old packs (all but music / movies) moved to
  out/packs-backup-2026-11-07 (kept; D: had 4.3 GB free after the ISO). Full repack with main's tools
  (out/release_2026-11-07.sh, log out/release_2026-11-07.log, 18:38 - 21:29): lyt.py (menus.bin 1007 KB with WipeRing,
  menus3d 174 KB, title 1744 KB, picturebook 3288 KB, map 837 KB, letter 516 KB), slice_all.py (resident.bin 4.47 MB,
  resident_luigi.bin 4.52 MB; 136 / 136 converted and fit ROOM 11.8e6, every scenario at ratio 0.99 with layers;
  hidden scenarios on their placed scenario's layers: all 136 have a start now), `zone_fit.py out/packs` 914 zones,
  none over (tightest AstroGalaxy 3 TridentZone 44 KB left; with the disc ELF, `--elf`: region 17664 KB, room
  11927 KB, 448 KB left), every sound pack and the shared sound.bin (1545 SEs, 32 MEs; its caps went to x 0.29).
  Every line of D:/smg-ps2-wt/repack-todo.md up to #507 is in it (#513 on: next release). Disc: build.sh plain ...
  FileSelect/1 disc at 1984003, disc.py -> out/smg-ps2.iso (3403 MB, 2488 packs; old local ISO deleted).
  Checks: route EggStar 1 star at f 4215 from host packs and again from a CD-sized test image (out/rel-cdsub.sh: the
  root packs, FileSelect, AstroGalaxy, AstroDome, EggStarGalaxy and their music through main's disc.py, 343 MB, run
  with `run_quiet.ps1 -Elf <disc ELF> -Iso`); `newfile` with XF="-DNEWFILE_SEED -DNEWFILE_SLOT=0" from that image:
  title, file select (file 1, 1 star, 123 pieces), Start -> AstroGalaxy/1, the Observatory drawn at 60 fps. Boots
  (plain, 40 s, out/rel-boot-*.log): AstroGalaxy 1, CosmosGarden 2 (Dodoryu), KoopaBattleVs1 / 2 / 3 1, Tamakoro
  ExLv1 1, SurfingLv1 / Lv2 1, DarkRoom 1, OceanRing 1, PhantomGalaxy 6 (scenario 2's 674 objects), OceanPhantomCave
  1, TearDrop 1, Factory 2: all reach their frame lines, no "never fits" / "no memory" / inflate errors. Koopa Vs1 /
  Vs2 / Vs3 each log one TLB miss in kp_init's kp_models call (a NULL + small offset load, non-fatal in PCSX2): #525.
  Coverage (out/rel-cover.sh, out/rel-cover.elf, one galaxy per PCSX2 lock, out/coverage.csv; the 11-06 results in
  out/coverage-2026-11-06.csv, cover_logs-2026-11-06): 135 / 135 ok (every scenario but EpilogueDemoStage, hidden
  ones included), 0 misses: PhantomGalaxy 6, BattleShip 1, CannonFleet 1 now ok too.
- Gateway rabbits / pipe (fix/527, 2026-11-08; seen on a real PS2 with the 11-07 ISO): (1) RunawayRabbit's
  exeRunaway restarted Run / RunTired every frame Mario pressed it (port's startAction = anim_start, a restart;
  Petari's changeAnimation keeps the playing one): its pose froze while it slid away. Now only on a change, with its
  setBckRate (0.9 .. 1.4). (2) EarthenPipe drew its bind pose at the placement: rim on the ground, body under it (a
  ring), in the BDL's own colours (orange: no BRK). Now its instance (and collision) sit on the Top joint
  (makeMtxUpFrontPos at the top, unscaled) and slice.py BRK_POSE bakes earthenpipe.brk frame 0 (green). Every pipe
  galaxy repacked. (3) The freeze on a catch: RunawayTico's Appear ran on the frame it was shown, before the rebind
  made its instance: se_start read a NULL instance (TLB miss, fatal on a PS2) and its Appear clip never started, so
  its step never ended. Its first step now waits for its instance and pose (the rebind first); the TicoBaby /
  TrickRabbitBaby variants are made with the instance (gw_row_model), not swapped after each rebind (that reset the
  last Luma's Appear). #525: kp_init printed row_camset before
  game_init made it (NULL read). Test: `XF=-DGW_FOLLOW build.sh gateway <blob> HeavensDoorGalaxy/1` (the opening,
  the chase through the pipe, the three catches, the tower, the walk to Rosetta, her spin demo).
- Gateway inside planet camera (fix/537, 2026-11-08; seen on a real PS2): HeavensDoorInsideZone's only camera area
  (CubeCameraSphere r 2160) runs c:003c, CAM_TYPE_INWARD_SPHERE, unknown to camera.py (type 255: run as XZ_PARA, its
  angleA 1400 / angleB 300 as a polar pose: high above, outside the hull). Now CameraInwardSphere.cpp (camera.c
  CAM_INWARD_SPHERE: min angleA, max dist, base angleB; calcGravityCenter reset, map ray / ball push along gravity,
  in the world) with game.c's camera_gravity / camera_map_poly (Camera_through faces passed) / camera_map_ball. Test:
  `XF="-DINSIDE_CAM" build.sh crater <blob> HeavensDoorGalaxy/1` (Mario put on the inside's +x face, walked over
  three edges: the eye 1400 off him, ~1170 from the centre). Only that zone uses the type. Repack HeavensDoorGalaxy.
- EggStar 1 boot crash (fix/337, 2026-11-07): found. newlib calls fstat on every stdio stream before its first read
  or seek (__smakebuf_r, _fseeko_r); for a host: file that is a FILEIO getstat RPC, and now and then the IOP answered
  the RPC before it (the open, payload to _fio_recv_data) a second time. The stale SIF_CMD_RPC_END completed the
  getstat early; the getstat's own end then came for a client with no call in flight: ps2sdk's _request_end loaded
  through the NULL packet (PCSX2 `TLB Miss ... addr=0x10 / 0x18`), and the RPCs after it lost their answers or wrote
  them over stale buffers: a hang (padman "DMA Busy") or the EE ending in EELOAD's 0x82000 (`pc=0x82000 addr=0x0`,
  then `pc=0x8001044`): menus3d.bin's fopen at boot, the .rhy's on 10-30. Seen with an RPC log (SifCallRpc wrapped,
  every end checked in a copy of the SIF command handler): the duplicate end always carried the open's destination.
  "Layout dependent" because the boot's SIF traffic decides where it lands. Fix: `__wrap__fstat` fails (Makefile
  `--wrap=_fstat`), newlib falls back to plain buffering and lseek; nothing of ours asks fstat, and the disc build reads
  no host files (so the console ISO never hit it). Test: plain build with `XF=-DIO_STRESS=20000` (20000 host opens /
  closes with a sound RPC batch each before the scene): origin/main 3 / 3 runs hung at the same RPC (~4500), with the
  fix 3 / 3 ran through (twice as fast: no getstat); then 8 / 8 plain EggStar 1 boots and route EggStar 1 star at
  f 4215. Ruled out on the way: nested interrupts on the kernel's handler stack (0x81fc0, no nesting seen), the sound
  RPC's SIF_RPC_M_NOWAIT polling, the vblank handlers' ExitHandler. The IOP-side cause of the duplicate (BIOS FILEIO /
  sifman under PCSX2's host filesystem) is not ours to fix.

- Run-time mushrooms (feat/384-kinoko-oneup, 2026-11-07): BenefitItemObj made at run time (game.c bitm, bitem_pop /
  bitem_rise): appearKinokoOneUpPop / appearKinokoSuper (shoot -> appearThrowUp: SE_SY_ITEM_APPEAR, Appear, 10 along the
  matrix's Y, 15 for WoodBox's _DD; Shoot with gravity 0.5, Land, Wait; taken in Wait / Shoot: 1-up or LifeUp) for Kanina
  (blue), Snakehead (big, at Antenna), WoodBox (arg4, 50 up), KoopaStatue (SimpleBreakableObj arg3 1), TicoShop (1-up /
  LifeUp at its kill); TreasureBoxCracked's mushroom raised out of the box (exeOpen 15 + 1.2, 130 up, exeItemBound 20).
  slice.py KINOKO (per row for WoodBox / KoopaStatue) + MODEL_ARC BenefitItemOneUp / LifeUp. Mario's centre (calcCenterPos)
  was not updated while swimming: his touch / offence sensors stayed where he dived (now m_center in the swim branch).
  Test `kinoko` (OceanPhantomCaveGalaxy/1, XF=-DPACKS_OVERLAY=wt-release): a Kanina's 1-up pops, lands, is taken; a
  treasure box's rises, bounds, is taken under water. route EggStar 1 star. ponytail: shadows, Glow / Get / Vanish effects,
  OneUpBoard, TicoFat's mushroom (no disc row with arg0 0 / 1), TripodBossKinokoOneUp.

- BombBird (feat/406-bombbird, 2026-11-07): BombBird.cpp / BombBirdBomb.cpp as walker kind WALK_BOMBBIRD (game.c bbd_*):
  doFly (flyAndTurnAlongRailSearchingPlayer 200 / 0.3 / 0.96, 4.58 degrees; arg0: horizontal, gravity 1, 800 over the
  ground), FlyOnRail / FlyOnRailSearch (a bomb held at BombPos from 54) / FlyWithAttack (dropped at 130), Escape on SW_B,
  Damage / Fall / Swoon 240 / SwoonEnd, Trample (a coin), Blow (SpinHitController 25 / 20 / 4, three star pieces),
  SinkDown; its bombs (bbd_b: Hold, Wait 150 bouncing 0.4, Explosion eased to 280; touching Mario they explode on him).
  Clipping as Petari's (a searching or downed bird keeps moving off the view). Test `bombbird` (SandClockGalaxy/1,
  XF=-DPACKS_OVERLAY=wt-release-bird): two birds search, hold and drop bombs (one explodes on Mario, the others bounce
  and explode at 150), a hit at 700: Damage, Fall, Swoon; a trample at 900: dead, its coin. route EggStar 1 star.
  ponytail: star pointer bind, anim scale reaction, press between roof and ground, shifting sand, the bomb's BRKs and the
  effects (jpa.py NAMED).
- WaterBazooka (feat/411-water-bazooka, 2026-11-07): WaterBazooka.cpp, WaterBazookaCapsule.cpp, MogucchiShooter.cpp,
  ElectricPressureBullet.cpp in engine/src/water_bazooka.inc (wz_*): its 16 nerves, the Cannon1 joint as mBaseMtx (its
  children carried), aimAtMario, WaterPressureBullets (wbs, new `sand` flag: _B1) or ElectricBazooka's five electric
  bullets, the shooter's 13 nerves, the capsule's Normal / Crack / Break BVAs, the Cannon1 (slice.py KCL_PARTS) and
  capsule collisions as two invisible instances it moves, Panic / Storm, the three demos as its sheet's last three
  parts, the break model, the power star at Cockpit (arg0; slice.py declare_stars). Test `XF=-DWZ_TEST` (plain build,
  ReverseKingdomGalaxy/3, FactoryGalaxy/3, OceanPhantomCaveGalaxy/2; overlay wt-release-wz): a bullet takes Mario (the
  Mogucchi laughs), three hip drops on the capsule: crack, anger, break, its star taken (RK 3, Factory 3; OPC 2 none).
  The worktree's slice.py needs vendor/Petari (headers + NameObjFactory.cpp) for demo_dead_classes.
- BombBird leftovers (feat/bombbird-ponytails, 2026-11-07): its AnimScaleController (default AnimScaleParam: a star
  piece in its swoon starts the hit reaction, drawn as setBaseScale(_C)); asc_* now run on any four fields (asc_core:
  the bird keeps its rail in from / to); BombBirdBomb in jpa.py NAMED (LocusSmoke kept from its drop, Explosion).
  Test `bombbird` gains a star piece at 860 (its scale 1.14 .. 0.92 .. 1). Left: the press between roof and ground (the
  walker binder keeps no roof nor press sensor), the bomb's Normal / Signal BRKs (baked).
- Small map objects (feat/449-small-mapobjs, 2026-11-07): statics.inc SimpleTimerObj (HeavenlyBeachTimerStepA / B: the
  timer switch's demo makes it appear, Appear effect + start SE, arg7 frames, FlashingCtrl blink over the last 120, kill
  with its Appear smoke), WaterfallCaveCover (a thrown shell in its 500 sensor: st_jet_hit; the WaterfallCaveCoverBreak
  wreck plays Break, riddle SE at 90, killed at the clip's end: SW_DEAD), CannonFortressBreakStep (A and RotateA / B / C:
  ROT level SE, SW_B: fall 15 a frame down its up for 350, carried), ItemAppearStone (its move SE, SW_B: break SE,
  kill); game.c update_exts: ExterminationCheckerKuribo (power star kind: 全滅スター出現, TOTAL_COMPLETE, its star,
  slice.py declare_stars) and update_exts now runs in its own demo. Fixed: a wreck bound late (obj_anim's 40 slots
  full at the break) looped its first clip for ever; it now starts Break when bound. class_coverage.py counts menu.c,
  Surp / Mini<galaxy>, CoinSpot (idle), InvisiblePolygonObj (collision only), the dome selector / FileSelector.
  Tests (plain, overlay wt-audit): XF="-DST_VISIT=HeavenlyBeachTimerStepA -DST_VISIT_SWA_OF=HipDropTimerSwitch"
  HeavenlyBeach 1 (appear f ~400, killed 1020 later), "-DST_VISIT=WaterfallCaveCover -DST_VISIT_JET" HeavenlyBeach 3
  (killed, dead switch 55), "-DEXT_STAR_TEST" StarDust 3 (children killed, its star's appear demo),
  "-DST_VISIT=CannonFortressRotateBreakStepA -DST_VISIT_SWB" CannonFleet 1. A worktree's slice.py needs the whole
  vendor/Petari/include (demo_dead_classes): a stub one leaves the demo casts out of the hide list.
- WatchTowerRotateStep, MagicBell, AstroDomeAsteroid (feat/469-mapobjs-2, 2026-11-07): statics.inc st_wtower (its model
  turned about its front, the four WatchTowerRotateStepLift PartsModels at the WindmillLift joints, level, as extra
  instances: st_wt_rebind; a demo cast waits for MoveStart: 180 eased frames, then 0.3 a frame; Mario carried),
  st_bells_* (MagicBell's two Swingers on the Bell model's polySurface1 / 2 joints: Inst.bell, st_bell_joints; rung by
  mario_offence or the pointer moving over it, SW_A, Ring effect kept, StarWandHitMark), game.c dome: AstroDomeAsteroid
  shown from the select's start to its end on the handle's base. Tests: XF="-DST_VISIT=WatchTowerRotateStep
  -DST_VISIT_SWA_OF=HipDropSwitch -DST_VISIT_SWA_K=1 -DST_VISIT_D=4000.0f" HoneyBeeKingdom 2 (its demo, 19.5 degrees
  eased, then turning), -DST_BELL_TEST ReverseKingdom 2 (two hits at 300 / 700, SW_A, still again), `dome`
  XF=-DDOME_COMET AstroDome/1 (the asteroid with the select).
- FirePressure, GoldenTurtle, TripodBossKinokoOneUp (feat/482-fire-gold-kinoko, 2026-11-07): update_pressures runs
  FirePressure too (Inst.pressure 2: PressureBase's nerves, its Cannon1 joint) shooting FirePressureBullets (fpbs:
  Shot then Move, arg2 speed, arg3 2 follows Mario 3 degrees every 5 steps, the map (binder 100) or step 300 bursts it,
  arg7 no crash, burns Mario: ATK_FIRERUN, its shadow sphere 75); GoldenTurtle is a JetTurtle of mShellType gold
  (Glow waiting, HandyGlow held, ExplosionGold, G_LIGHT swimming); tripod_boss.inc tb_kinoko_update: its 1-up out at
  activeTripodBossParts on the attach matrix of arg0's joint x its placement, killed when the boss breaks.
  Tests: plain XF="-DST_VISIT=FirePressure -DST_VISIT_SLEEP" FactoryGalaxy/1 (overlay: shot, burst on the wall),
  `jet` FishTunnelGalaxy/1 (taken, thrown, reset, revived), XF=-DTB_TEST TriLegLv1Galaxy/1.
- Shadow / ElectricRailPoint test views (fix/shadow-tests, 2026-11-07): `killer` (game_test_killer(place)) places Mario
  until a killer is bound, then frames the first flying one's shadow from above and logs its drop (BattleShip 1: the
  killer flies with its shadow 1200..1680 below on the ship's collision; EggStar 3: none within its 2000 drop, as
  Petari); `meteor` frames its rail's end from above; ERPOINT_TEST frames the middle point from above (BattleShip 2:
  the ElectricRailPoint model on the ring). Not confirmed on screen: the killer's disc (it falls on invisible
  collision there) and the meteor's (lava under it); the logs show both drawn (draw_shadow's drop hits).
- MarblePlanet (feat/519-marble-planet, 2026-11-07, OceanPhantomCaveGalaxy 2): statics.inc st_mp* after MarblePlanet.cpp:
  its core (BCK / BTK stopped by the electrons left, the 1.3 -> 1 reaction scale), arg0 electrons rolling inside the
  glass (their gravity reversed, 13..30 along the ground, crashes within 440), a hip drop sends one at the core
  (ScaleUpCore, Smoke3f / 6f, HIT_CORE SEs), the last breaks it (BreakCore: its star via st_star_out, the planet hidden,
  slice.py KCL_PARTS MarblePlanet#WaterMelon on). Test: plain XF=-DST_MP_TEST OceanPhantomCaveGalaxy/2 (overlay).
  ponytail: the electrons' binder as collide_n (200).
- HeavensDoorAppearStepA (feat/517-hd-appear-step, 2026-11-07): statics.inc st_hdstep after HeavensDoorDemoObj's Appear:
  from its appear SE_OJ_HD_STEP_APPEAR, MBGM_GALAXY_24 + sub BGM_APPEAR_HD_TOWER, its appear.btk (slice.py BTK_NAME)
  at the actor's own frame (st_btk_md) to 299, then Wait. Test: plain XF="-DST_VISIT=HeavensDoorAppearStepA
  -DST_VISIT_APPEAR" HeavensDoorGalaxy/1 (overlay): appear at 300, wait after the BTK.
- SpringWaterPlanet (feat/514-springwater, 2026-11-07, CannonFleetGalaxy 1): statics.inc st_merc_* after
  MercatorTransformCube.cpp (the MercatorCube row kept: slice.py LOGIC; its zone's ZONE matrix), st_floater after
  SpringWaterFloaterSpot.cpp (A / B) and OceanSmallTurtle.cpp: Wait in water, FloatSignal, FloatUp, FloatEnd / the
  turtle's CatchRail and RailMove (update_railers on its plane rail, placed through the Mercator conversion:
  st_turtle_rail), bounds, SEs, Ripple, Mario carried. Test: plain XF="-DST_FL_TEST" CannonFleetGalaxy/1 (overlay;
  its 湧き水上昇 demo at 300): both floaters rise to FloatEnd, the turtle reaches its rail and circles the planet.
  ponytail: the jump-off bound as Mario rising off it; EyeBeamer still ignores the MercatorCube (st_merc_conv is
  there for it).
- DinoPackunVs2 (feat/504-dinopackun-vs2, 2026-11-07, HellProminenceGalaxy 3): the dino code takes DinoPackunVs2
  (dino.vs 2: DinoPackun2's clips, the Vs2 parts with their Vs2 BTP baked: slice.py "<archive>^<btp>"), its
  sequencer (BattleEggVs2: Turn 30 / 1.5, Walk 750 / 0.9 with the 200-frame fire cycle; BattleVs2Lv1 with Lv1 / Lv2 /
  Lv3 flags: Awake, Turn, Walk, Chase, FindCrazy, Crazy, AttackHit), DinoPackunStateFire (Normal / FireSign / Fire /
  Cool: HeadFire / BodyFire / TailFire, the ball burns and cannot be punched), the mouth fire balls (16) and the tail's
  track fires (64), fire attacks (FireRun / FireRunStrong). Vs1 fixes on the way: DownDemo 385 + AppearPowerStar 60
  (was 319 + 60: the explosion never came), the Find / Glad / Land SEs, the angry level SE kept through Vs1's demo.
  Test: `dino` HellProminenceGalaxy/3 (overlay; XF -DDINO_LOOK frames it): egg, cry, Lv1, angry, Lv2, Lv3, down, star.
  Route EggStar 1: star at f 4281. ponytail: the BRKs (Awake / Heat / Cool colours), the 2P pointer on track fires.
- Balloonfish (feat/balloonfish, 2026-11-07): statics.inc st_bfs_* after Balloonfish.cpp: dead until its SW_APPEAR
  (AppearFromBox, APPEAR SE), Wait (appearance, scale 1 -> 1.5 over 120, blendQuatFrontUp toward Mario's centre + 10 x
  his velocity: Z 0.1, Y 0.02), Dash 180 (Attack, SwimBubble, 10 a frame, scale 1.5 -> 0.5), DashEnd 95, killed (Death,
  EXPLOSION) at its end or out of water; body push / maximum attack, a shell kills it, a star piece its hit reaction;
  shadow sphere 80 x scale. Test: plain XF="-DST_VISIT=Balloonfish -DST_VISIT_APPEAR -DST_BF_TEST" TearDropGalaxy/1
  (overlay): out of its box, waits, dashes, killed. ponytail: binder, 2P pointer bind.

- BeamGoRoundPlanet (fix/457-beam-go-round, 2026-11-07, coverage CannonFleetGalaxy 1): BeamGoRoundPlanet.cpp in game.c
  (bgr_*): its BCK plays (slice.py ANIM_PLANETS), its own collision kept and its Move KCL on joints move1 / move2
  (KCL_PARTS, JOINT_KCL_INDEXED: "<class>#<joint>.<k>" bound with HoneyQueen's), SE_OJ_LV_BEAM_GO_ROUND, the 16 beams
  (BeamGoRoundBeam on joints beam1-16, its BTK; electric within 100 of the segment 100..2700 along each joint's up).
  Before, the planet was static with no ground at the start: Mario fell through the drum face and the disk gravity
  flipped him through its plane. Still open: at the ScenarioStarter flight's end Mario is 135 from EyeBeamer row 200's
  beam line (Wait, under 140: burned once); the start itself is 168 from it. ponytail: no beam volume / bloom
  models. Repack: slice_all.py CannonFleetGalaxy.
- AlreadyDoneFlagInGalaxy (feat/458-already-done-flag, 2026-11-07): sequence.c seq_done_setup / seq_done_update
  (GameDataTemporaryInGalaxy's 64 infos: getHashCode(name) & 0x7FFF, placed zone, link id, a done bit), cleared by
  seq_galaxy_move unless a retry after a miss (resetGameDataGoToGalaxyFirst). WaterBazooka in OceanPhantomCaveGalaxy
  (ウォータバズーカ撃破): beaten before a miss, dead from the start (its dead switch on). Test plain XF="-DWZ_TEST
  -DWZ_MISS -DPACKS_OVERLAY=wt-release-wz" OceanPhantomCaveGalaxy/2: the fight, a miss 60 after its death, the
  galaxy again with "done 1". Not wired yet (Petari has them): SuperSpinDriver ドライバ出現済み (arg6 1), ChipGroup
  チップ集め済み, OceanFloaterLandParts フローター浮上, TalkMessageCtrl's per-node flags.
- Coverage test (fix/459-cover-hits, 2026-11-07): the cover build keeps Mario's life at 3 and counts the hits ("hits N"
  in the cover line): the 2026-11-06 misses BattleShipGalaxy 1 / CannonFleetGalaxy 1 were a Metbo walking into the still
  Mario after the test's launch star (metbo_update), now ok. EggStarGalaxy 1 (boot TLB miss) was #337 / #382,
  FactoryGalaxy 2 (VIF error after a zone swap) #314 / #318. PhantomGalaxy 6 still misses: the restart start (MarioNo 1,
  -49400 -49829 5200, up -Y) has no ground under it; Mario falls 1490 into BlackHoleCube row 73 (scale 14 / 0.5 / 15),
  again after every restart; the test's launch star landing (-57281 -49951 7959) has none either. Fixed by #497.
- Hidden stars' layers (fix/497-hidden-star-layers, 2026-11-07): Petari plays a hidden star (ScenarioData IsHidden) on
  the layers of MR::getPlacedHiddenStarScenarioNo (ScenarioSelectScene::trySetCurrentScenarioNo; the table's
  HeavenlyBeachGalaxy 6 -> 3, else the first normal scenario whose PowerStarId has the star's bit). budget.py
  placed_scenario / scenario_masks(sd, galaxy), used by slice.scene: PhantomGalaxy 6 now has scenario 2's layers
  (TeresaHouseZone layerc: TeresaMansionGatePlanet under the restart point and the launch star's landing; the IcicleRock
  whose break shows the SuperSpinDriver to DarknessRoomZone). Remapped: BattleShip 6 -> 2, 7 -> 1, CannonFleet 6 -> 3,
  CosmosGarden 6 -> 3, EggStar 6 -> 1, Factory 6 -> 2, HeavenlyBeach 6 -> 3, HellProminence 6 -> 1, HoneyBeeKingdom 6
  -> 1, IceVolcano 6 -> 1, OceanFloaterLand 2 -> 1, OceanPhantomCave 6 -> 1, OceanRing 6 -> 3, Phantom 6 -> 2,
  ReverseKingdom 6 -> 2, SandClock 6 -> 3, 7 -> 2, StarDust 6 -> 3 (their packs have a MarioNo 0 start now: the coverage
  run takes them). Checks: cover PhantomGalaxy/6 misses 0 (was 4); plain XF="-DPACKS_OVERLAY=wt-release
  -DPUT_TEST=PowerStar -DPUT_XYZ=-99930,-68607,12073 -DPUT_UP=0 -DPUT_AT=420 -DPUT_SW_B_OF=54" PhantomGalaxy/6: the
  star's door switch on, Mario at DarknessRoomZone's PowerStar 6: got. Left: the engine keeps the selected number in
  game_stage_name (Petari's getCurrentScenarioNo is the placed one: ScenarioStarter::isStartBgmOnWelcome, per-scenario
  checks by number). Repack: slice_all.py on those 16 galaxies.
- Already-done flags wired (feat/505-done-flags, 2026-11-07, after #465): SuperSpinDriver arg6 1 (not appeared at once: its
  appear switch, a 惑星出現 group or a demo's appear action) sets ドライバ出現済み at its appear; set at init it starts
  appeared (done_shown in row_shown). ChipGroup arg3 1 sets チップ集め済み at the completion; set at init it is
  deactivated (its chips dead, no chip / appear / counter). TalkMessageCtrl: a flow node's _3C from the flag of its
  node name (talk_new), set at readMessage. slice.py demo_dead_classes takes SuperSpinDriver / Green / Pink (made by
  MR::createSuperSpinDriver*: they were shown before their appear demo). Test: plain XF=-DDONE_TEST
  HeavenlyBeachGalaxy/1: the YellowChipGroup's five chips taken, its demo, the SuperSpinDriver appears, a miss: again,
  the group deactivated and the SuperSpinDriver out at once. Left: OceanFloaterLandParts フローター浮上 (the class
  is not ported at all; OceanFloaterTypeU rides the generic rail mover); a ShellfishYellowChip's chip stays in its
  shell when its group is deactivated. Repack: slice_all.py AstroGalaxy, BattleShipGalaxy, CannonFleetGalaxy,
  EggStarGalaxy, HeavenlyBeachGalaxy, HellProminenceGalaxy, IceVolcanoGalaxy.
- CannonFleetGalaxy 1 drum (fix/489-eyebeamer-demo, 2026-11-07): after the ScenarioStarter flight Mario fell through
  BeamGoRoundPlanet's bottom face (its "#<joint>.<k>" Move collisions took the model's reach, 1809, while the KCL
  reaches 2600 from the planet's origin: left out of the collision walk; and they were not made at all when the pose
  pool was full at rebind), ended 35 inside the drum, nearer EyeBeamer row 200's beam (135 < 140) and was burned.
  Now joint KCLs reach owner + kcl_radius and are made without a pose yet: Mario lands at the start (7268 7355 -30959,
  170 from every beam), no burn (cover hits 2: later, an enemy at the test's launch star landing). EyeBeamer: its demo
  nerves (DemoStartWait beam on, アイビーマー回転 DemoTurn, 降下 DemoGotoPatrol, DemoWait beam off till the demo's
  last step, then Patrol) and the burn on Mario's position. Test: plain XF="-DPACKS_OVERLAY=wt-release
  -DPUT_TEST=BreakableCage -DPUT_XYZ=-60186,5985,18254 -DPUT_UP=600 -DPUT_AT=420 -DEB_DEMO_TEST" CannonFleetGalaxy/1:
  the cage broken, DemoSpringWaterRiseUp's 11 EyeBeamers turn (part 2), go down (part 3), patrol at its end.
  ponytail: the two actions told apart by the nerve they arrive in (the demo blob keeps no part names).
## Console release (2026-10-23 / 24)

First runs on Daniel's SCPH-75001 (ORBIT launcher, Neutrino over udpfs from nuld; console log = Neutrino's udptty
broadcast on UDP 18194, captured by a listener on the PC). What the console needed, all in the tree, not committed:
- Boot ELF named in serial form (`tools/disc.py` BOOT = SMGP_000.01): ORBIT's catalog drops a disc whose SYSTEM.CNF
  boots `SLICE.ELF` (its serial must be 11 characters).
- rom0:X* modules (XSIO2MAN, XPADMAN + libpadx, XMCMAN / XMCSERV, `mcInit(MC_TYPE_XMC)`): with the old rom0 ones
  Neutrino's virtual memory card (-mc0) hung mc_init.
- VIF1_ERR.ME0 masked (render_init): the real VIF1 stalls with ER0 when a REF tag arrives mid-UNPACK; PCSX2 does not
  emulate it (the console froze on the first 3D frame).
- `subs.bin` and `music/` kept in the disc TOC (main.c toc_select): the movies had no subtitles on the disc.
Performance (PCSX2 hides it: `vu1Instant = true`; with it false PCSX2 matches the console's VU1, but never its EE,
which runs ~1.5-2x slower than PCSX2 says):
- Triangle strips (`tools/slice.py strip_batches`, VuGroup.strip 1 static unlit / 2 skinned lit / 3 static env) and
  three VU1 programs that run them interleaved (`vu1_tex.vsm` VU1Strip, VU1SkinLit, VU1EnvStrip). Good Egg bench, VU1
  timed: VU1 / GS wait 30.3 -> 7.7 ms. The old indexed programs remain for unlit skinned groups.
- 640 x 448 (render.c HIRES, default; `-DLORES` the old 640 x 224): 16-bit dithered colour and 16-bit Z, FIELD
  mode; same VRAM as before, about the same cost.
- Asynchronous flip (render.c flip_tick, render_flip_wait): the HUD and a FINISH close the VIF1 chain, the VBLANK
  handler shows the frame, the next frame's logic overlaps.
- CATCHUP up to 3 logic steps a frame (real speed down to 20 fps; with 2, Mario moved in slow motion).
- Console, Good Egg: ~21 fps before -> 26-33 in heavy places, 43-58 in light ones. EE bound now (logic ~8 ms a
  step, draw build ~10 ms).
Quality: textures k-means-refined 16-colour palettes and Lanczos downscale (tools/tex.py refine_palette), every
galaxy repacked. Music: out/music copied to out/packs/music, streamed from PACKS.BIN (audio.c DISC ring, main.c
disc_read_idle). Release boot: straight to the title; the scenario menu only with SELECT held. Every scenario has
its own sound pack (`out/sound_all.sh`): the shared one with Luigi's SEs had to drop to 6 / 4 kHz caps.
Tools of the session: disc bench `build.sh bench <blob> EggStarGalaxy/1 disc` (paced summary, `bench fps`), the
fps line every 256 frames. Packs before all this: `out/packs-before-final-2026-10-24`.
Next: EE (draw build: pose / draw_model; logic: launched pieces, items, camera), larger textures where VRAM allows,
triple buffering if the texture cache can spare 560 KB.
Second console round (2026-10-24), from Daniel's report:
- White screen with the HUD after PrologueA: the garden's BloomCube at 255 read the whole 16-bit frame as bright.
  Every 16-bit pixel's alpha bit stayed 1 after the alpha clear; bloom_pass now writes FBA 0 and turns dithering
  off for it (which of the two did it was not isolated), dithering back on at its end.
- Movies on 32-bit frames (render_movie_mode, from movie_play): two 640 x 448 PSMCT32 buffers over the 16-bit
  frames, the Z buffer, the bloom buffers and the cache's first blocks (no scene loaded meanwhile); the 16-bit
  frames come back black after. tools/movies.py encodes at 6 Mbps (8 peak, rd / trellis): 824 MB for the nine.
- Title text broken when "Press A and B" appeared: PSMT8 textures 4-block aligned let the font's 256 x 256 glyph
  sheet and the copyright overwrite each other (PCSX2 hardware and software alike); PSMT8 now page-aligned.
- Layout materials with an adding blend (GX_BL_ONE: TitleLogo's PicBloomA / B, PicFlash, PicLogoShine) are drawn
  added (lyt.py reads the blend mode; the LytMat byte after flags); the title's flash and the logo's glow show.
- Eyes: models whose wait.btp picks the eye texture (FileSelectData*, Kinopio, Penguins, Rosetta, HoneyBee /
  Queen) use its first frame (slice.py btp_first): the file select's Mario head had the shut-eye texture.
- Music on the disc read asynchronously, 32 KB a read into a 1 s ring (audio.c, main.c disc_read_async /
  disc_read_done; cd_read waits for a read in flight first): the old synchronous 14 KB reads stalled frames and a
  half-second ring ran dry while zones streamed. "audio: audsrv ring N bytes" in the log tells audsrv's own buffer.
- audsrv's own ring is 10 KB (80 ms at 32 kHz stereo): audio_feed (the stream only) runs between the catch-up
  steps and after the draw build too; audio_update (with the fades) once a frame.
- Camera pad (CameraLocalUtil / CameraDirector::controlCameraSE): D-pad left / right round the camera by pi / 4 where
  the camera allows it (CameraFollow: its eye's line clear of the map; CameraTower: as many intervals as its yaw
  speed; CameraParallel num1 1), L2 is the Wii's C (reset behind Mario), else the NG sound; D-pad up the first-person
  view (MarioFpView + CameraSubjective: Mario still on the ground, the stick looks, D-pad down / X out). The D-pad no
  longer moves Mario.
- The Gateway's opening (HeavensDoorGalaxy 1, game.c "The Gateway's opening" section, gw_*): RunawayTico, DemoRabbit,
  RunawayRabbitCollect / RunawayRabbit (WalkerStateRunaway), RosettaDemoHeavensDoor1, TicoDemoGetPower on the
  チコガイドデモ sheet; the demo executor starts at a part now (dx_request_at), its kills turn on SW_DEAD
  (NPCActor::kill: Rosetta's 1016 brings the black hole), the talk anim camera follows a cast moved to its PosName,
  two talk anim ctrls no longer re-pause each other; EarthenPipe's SW_B at the exit (the rabbits in pipes).
  slice.py: MODEL_ARC / ANIM_ARC / EXTRA for the rabbits (TrickRabbit / TrickRabbitBaby), TicoBaby, LightDome /
  DomeHalo. Test: `build.sh gateway <blob> HeavensDoorGalaxy/1` (A taps, Mario put where it goes on): the whole
  opening to the spin demo's end. ponytail: the guiding bunny hops along its rail when stuck 120 steps.

- fix/rabbit-flee (2026-11-08): walkers' Binder after Petari: (1) Binder::storeContactPlane's kinds (isWallPolygon |cos| < 0.342: a wall within 20 degrees of upright, the deepest wall face; collide_n's coll_binder) instead of Mario's 85 degrees; (2) MoveLimit collision: slice.py emits "<planet>#ML" (PlanetMap / UFOBase tryCreateCollisionMoveLimit; 30 planets + UFOStrongA, which was a "#Static" part Mario hit), game.c makes it an invisible part only the trySetMoveLimitCollision classes bind (w_move_limit: the part 150 over to 850 under along gravity, at the first bind). Gateway: neither changes the rabbits: no MoveLimit polygon lies under any RunawayRabbit (HeavensDoorMysteriousPlanet's are 248 rim walls + 18 caps elsewhere), and rabbit 2 hides in a bowl (rim 250-550 high, ~63 degrees: ground in Petari too) where it runs about while the test pilot circles the rim; the Wii walkthrough shows rabbits on the craters' floors as well. In PCSX2 nothing freezes off screen (the DemoRabbits run with vis 0 and vanish after Change; the RunawayRabbits' clip frames advance). Snapshots (snapbg.ps1) come out as a 1.3 KB title bar: broken since at least 2026-11-08 03:00.
- fix/start-crater: the Gateway's pit (HeavensDoorGalaxy 1, HeavensDoorMysteriousPlanet, 650 deep) had no way out: its PullBackCylinder was not converted and MarioRecovery not ported. Now Mario::updateCubeCode / doRecovery, MarioRecovery (start, update, updateJump, calcFirstVector, close) and save / getLastSafetyTrans are in game.c. **Release agent, to repack:** tools/slice.py LOGIC gained PullBackCylinder: every HeavensDoorGalaxy and AstroGalaxy scenario's scene.bin (dev overlay: out/wt-crater). Same branch: NPCs' turn axes (Inst nu / nf, NPCActor _A0 / _B0) were read before game_rebind_ set the instance matrix (zero): Toads drawn tilted, some upside down in the ground (PeachCastleGarden 1 row 60); `npc` with XF=-DNPC_LOOK puts the camera on each Kinopio in turn.
- feat/mario-sidestep: MarioSideStep after Petari (doSideStep, start / close / update, checkWallPush at the end of
  decideWalkAnimation): walking square into a wall Mario leans on it (壁押し), waits (壁ウエイト), walks along it
  (壁右歩き / 壁左歩き at 6), A jumps off, the spin punches off. Test: `build.sh sidestep <blob> KoopaJrShipLv1Galaxy/1`
  (the nearest vertical wall: lean, wait, walk; the airship's cannon shells interrupt it now and then).
  checkWallJumpCode (barrier / water / trampoline walls: m_check_wall_jump_code) was ported since.
- feat/mario-slider: MarioSlider after Petari (checkSliderMode / startSlider, start / update / close, calcGroundAccel,
  calcWallHit, postureCtrl, setHipSliderTilt; checkGroundOnSlope's 100 and steep faces on it; no ground spin on it):
  on Slider floors (code 9: ForestHomePlanet in HoneyBeeKingdom, HugeBattleShipPlanet, IceMountainPlanet,
  ScaleDownRelayPlanet) Mario slides sitting (スライダー尻) up to mSliderMaxSpeed 32, steered and braked by the stick,
  hands over to MarioSlip on a slip floor, A jumps with the slide's speed. Test: `build.sh slider <blob>
  HoneyBeeKingdomGalaxy/1`.
- feat/mario-2d: Mario2D / MarioMove2D after Petari (check2DMode, stick2DadjustGround, stick2Dadjust, set2Dmode,
  clear2DStick, calcShadowDir2D) and their hooks in Mario.cpp / MarioMove.cpp / MarioCollision.cpp (the place kept on the
  plane through _688 in writeBackPhyisicalVector, setFrontVec never into the screen, the turn round at once with the
  drawn turn mirrored to the camera, isEnableTurn off, walls facing the plane skipped, createMtxDir's shake absorption).
  slice.py LOGIC gained PlaneModeCube / PlaneCircularModeCube. **Release agent, to repack (scene.bin):**
  TeresaMario2DGalaxy, KoopaBattleVs1/2/3Galaxy, CannonFleetGalaxy, HellProminenceGalaxy, StarDustGalaxy,
  DarkRoomGalaxy, SandClockGalaxy, CosmosGardenGalaxy, BattleShipGalaxy (dev overlay: out/wt-states for TeresaMario2D 1
  and KoopaBattleVs1 1). Test: `XF=-DPACKS_OVERLAY=wt-states build.sh 2d <blob> TeresaMario2DGalaxy/1`. ponytail:
  checkForceGrounding not ported (the port's checkGround keeps him on the ground). The gravity flip's 2D x 0.75 is in
  m_gravity_turn. PipeModeCube (MarioMove25D): no StageData archive places one (all scanned, 2026-11-06), not ported.
- feat/mario-atfield (#336): Mario::createAtField after Petari (MarioCollision.cpp:144-243) and its jump part of
  writeBackPhyisicalVector (Mario.cpp:1579-1638): the faces round him (2 balls of 50 at 50 / 100 up, 40 squatting) that
  are no floors (45 degrees, 60 NoSlip) cut the velocity into them and halve the jump's part; the tornado jump's 150 field
  (60-120 degrees within 80); in 2D a moving part's face (not his ground's) pushes him its depth. Replaces the binder-wall
  stand-in. Test: `2d` prints `atfield:` cuts; the route still gets EggStar 1's star. ponytail: selectPushOff (_FC4 bit
  17), sendMsgUpperPunch, the Bee's Fur entryWallWalkMode from it, the swimming branch (MarioSwim's knockback).
  Same PR: Mario::checkHeadPoint (MarioCollision.cpp:1322) for land Mario: a 40 ball at 110 up (50 squatting, his head
  when damaged, with MarioDamage::stopHead) pushes his velocity off the faces in it (jumping only those looking down),
  isHeadPushEnableArea (SandClockGalaxy's 2D strip x -7020..-6920) twice. ponytail: no rush ball (_3E), no Fur flag.
- feat/mario-jetswim: MarioSwim with a carried JetTurtle after Petari (startJet, jet, dropJet, doJetJump and every
  mJetTimer branch of start / update: the jet speed mSwimFrontJetSpeed (Slow), Z brakes, the T inertias, the jet's
  rotation ratios, the floor's mTurboReductionHitFloor, the stream's mTurboReductionStream, the jet jump out of the
  water, a spin / faint / damage throws the shell along his swim front); a shell taken under water starts the jet
  (receiveMsgTaken); MarioSideStep is off while carrying (MarioActor _468). Fixed: a zone rebind read the held shell's
  row from the new instance set (it could switch to another row); its row / place are kept now. Test: `build.sh jetswim
  <blob> HeavenlyBeachGalaxy/3`. ponytail: no BrakeLamp / SwimBubble / BulletWater effects, the thrown shell flies as on
  land.

- TakoHei / KoteBug (fix/states-takohei, 2026-11-04): ported after TakoHei.cpp / TakoHeiInk.cpp / KoteBug.cpp (game.c
  takohei_update, kotebug_update, update_tako_inks). Test `tako` (HoneyBeeKingdom 1: a TakoHei finds Mario, pursues,
  spits ink that hurts him, a stomp FlatDown, a spin PunchDown; a KoteBug flees, overturns, is stamped; another is spun
  over, then blown). They start once Mario is within 3000 with a ground under them (FlowerRoadZone streams in late).
  ponytail: no star pointer bind, no AnimScale / AnimStamp squash, no PressDown. Repack: slice.py
  TakoHei EXTRA TakoHeiInk (HoneyBeeKingdom, OceanPhantomCave, OceanFloaterLand, ReverseKingdom, KoopaJrShipLv1).
- HoneyBee (fix/states-bees, 2026-11-04): HoneyBee.cpp's own nerves (game.c update_bees): JumpLecture / DropLecture
  (Wait, its lecture clip after 120, talk only in Wait, turning to Mario), Fly on its rail at 5 (FlyWait at points with
  arg0), FlyLectureA / B (its clip, FLY_SOFT, the balloon at its Center joint), every bee's talk (talkcls 10, 150 up)
  and calcFloatOffset. Test: `talk` with XF="-DTALK_CLS=10 -DTALK_ARG0=n" (HoneyBeeKingdom 1). Also: walkers out of
  the view no longer take poses from the 40-slot pool (Honeyhive's 46 walkers held all; its bees were not drawn).
  ponytail: no reaction SEs / Reaction nerve. The FlyLecture bees hover off the ground: the test drops Mario under
  them (seen in logs only).
- HoneyQueen (feat/202-honey-queen, 2026-11-05): HoneyQueen.cpp's nerves (game.c update_queen): the cast of
  ハニークイーン謁見 starts in Demo; her functors on HoneyQueenFirst's parts (フェードアウト closeWipeFade, フェードイン
  openWipeFade + Fade turning to Mario at 5, 謁見 Talk + tryTalkTimeKeepDemoMarioPuppetable), at the demo's last step
  Itch (EventWait, back to her front at 0.2, her talk near), her SW_A: Event (forced talk, then SW_B), After; not a cast
  (scenario 2): Wait / Ready. Talk 950 up, distance 0 (only her MessageArea), SE_SM_LV_HONEYQUEEN_FLY, the wing ModelObj
  on her Center joint (BCK), her ten collisions on their joints (slice.py JOINT_KCL_ONLY: "HoneyQueen#<joint>.<k>").
  Test: `queen` (HoneyBeeKingdom 1, overlay packs): demo, talk, itch, SW_A, event talk, SW_B, Mario dropped on her lands
  and slides off. ponytail: no fur, wing BTK, LodCtrl. Repack: slice_all.py HoneyBeeKingdomGalaxy.
- Small #143 fixes (fix/states-small, 2026-11-05): black hole inhale only for classes with an isMsgInhaleBlackHole
  handler (walker_inhale, their kill); Butterfly's HeavensDoor up from gravity, random first frame, BURST SE;
  QuestionCoin pose type 0 (makeMtxUpFrontPos with LiveActor's default gravity); BeeFlowerHover's nerves (SoftTouch /
  SoftTouchWait / HardTouch / Recover, shake, rumble, arg0 NoInit); TreasureBoxPowerStar stays open, its star at
  OpenWait step 10; AssemblyBlock SEs, Blur, Timer's Disappear; ScrewSwitch / Reverse (bind SEs, MOVE / ON SEs,
  shake, the reverse one throws Mario 28 at step 25, EXPLODE_S, kill; slice.py: both skinned, collision at their
  Screw joint); Poihana WalkAround / GoBack / hip drop and explosion shock. anim.c: a clip name longer than 31
  matches its cut (packs keep 31). Tests: screw (Factory 1, again at f400 once the zone is in), beeflower (Bee Mario
  from f530; his landing on one not seen yet), poihana, plainhole (XF=-DHOLE_TEST). Repack: Factory, BattleShip,
  CosmosGarden, OceanFloaterLand, OceanPhantomCave (ScrewSwitch skinned + Screw-joint collision).
- TicoRail (fix/states-ticorail, 2026-11-05): TicoRail.cpp's nerves (game.c update_ticorails): Wait / LookAround /
  MoveSign (AndTurn) / Move / Stop with isGreaterEqualStepAndRandom, the Spin-timed blends, rail ends clamped, two on
  one rail talk (TalkStart / Talk with Reaction / GoodBye, or TalkCancel), its body pushes Mario. Test `ticorail`
  (Astro 1: nerve log, two pairs talk). ponytail: no ColorChange BRK frame, no LodCtrl.
- Creeper (feat/creeper, 2026-11-05): Creeper.cpp (Ride) in game.c (creeper_*): its CreeperPoints every 50 along the
  rail spring free / bend under Mario, AutoRushBegin (spinning or in the air), HangStart / HangUp / HangDown with
  Mario's GrowPlant* clips, the jump off its head (arg1 / arg2, setPlayerSwingInhibitTimer 60: new swing_inhibit, MarioActor
  _EF6, in isRequestRush), the let-go at its root; CreeperFlower at its head, CreeperLeaf (Wait) at its root, Stalk.bti
  (tools/jpa.py, fx_creeper_tex) on the strips. Test: `creeper` (HoneyBeeKingdom 1, overlay packs): creeper 47 climbed
  and jumped off, creeper 63 slid down. Repack: slice_all.py resident.bin, resident_luigi.bin and HoneyBeeKingdomGalaxy.
- JumpStand (fix/states-jumpstand, 2026-11-05): its Bound / BoundJump / BoundHipDrop / StarPieceBound clips
  (no squash), the throw by endBindAndPlayerJump (m_power_jump, a normal jump status for Low / Middle), steered by
  the stick, Mario's TrampolineJumpLow / Middle / High clips, a star piece takes it. Test `jumpstand` (Factory 1).
- FlipPanel (fix/states-flip, 2026-11-05): the bloom model only on the back side (Reverse: front), none at End; the
  panel just flipped drawn 25 down (calcJointMove); FlipPanelObserver's Complete demo (FlipPanelComplete), its star
  after arg0 + 40 steps, SW_A once no demo runs. Test `flip` (FlipPanelEx 1) from f360, then each panel left on its
  front (one the drop misses is flipped by the test after 3 tries): demo, star, got.
- StinkBugParent (feat/stinkbug-parent, 2026-11-05): StinkBugParent.cpp / StinkBugBase.cpp in game.c (update_sbp): its
  17 nerves (territory, dash, back, head attack, spin / star piece guard, panic / shake under Mario, 子連れカメムシデモ with
  the child's ChildDeath BVA kept, Mario's flight back (Mario::doPointWarp, MarioWarp _45 2: m_point_warp), ダメージ中
  anger + 8 star pieces, HipDropDown and its power star); its collisions SwitchChildJ / Switch (slice.py KCL_PARTS
  StinkBugParent#Switch) on its base matrix. blob.c: a zone blob no longer clears the scene's GPOS (findNamePos was
  empty once a zone loaded). Test: `sbp` (HoneyBeeKingdom 2, overlay packs). ponytail: no BRK colours, no
  overlayWithPreviousScreen. Repack: slice_all.py HoneyBeeKingdomGalaxy.
- PunchBox (fix/states-boxes, 2026-11-05): PunchBox.cpp's doHit / Hit (Break / BreakWater, hidden at step 5, its
  arg0 coins at 15: a wreck of its own model), no hip drop break (_8C never set), no spin break while Mario stands on
  it, its SW_A kill one star piece with its burst. Test `box` (FlipPanelEx 1): the coin now pops 15 frames later
  (logged `wreck row ...`), Mario has moved on (the test no longer takes it). WoodBox / CrystalCageL still open.
- SamboHead (feat/sambo-head, 2026-11-05): SamboHead.cpp as a walker (WALK_SAMBOHEAD, game.c sh_update): its 14 nerves
  (WaitUnderGround / Hide / Appear(Immediately) / Wait / PrePursue / Pursue hops / PursueEnd / HitToPlayer /
  StarPieceHit / StampFall / StampDeath / HitBlow / BuryDeath on SinkDeath floors), the default AnimScaleController's
  hit reaction, SW_A / appear / dead switches, arg0 _B0. Test: `sambo` (SandClock 2: trample; XF=-DSAMBO_ACT=1 spin, 2
  star piece then kick). Only row 179 is out at the start (the others wait on their appear switches). ponytail:
  BindStarPointer (2P pointer only). Repack: sound.py --pack SandClockGalaxy, CosmosGardenGalaxy (SE_EM_SAMBOHEAD_*).
- DashRing (feat/dash-ring, 2026-11-05): DashRing.cpp in game.c (update_drings): its axis (rotation's Y) turning to
  Mario (arg3), the pass (20 along, 200 off) sending passRing to MarioSwim / MarioFoo (sw_pass_ring / foo_pass_ring,
  there unused till now) with arg0-2, 15 active frames following Mario, 180 of revival, its Loop / Start / End /
  Revival clips (slice.py SKINNED_OBJ). Test: `dring` (OceanPhantomCave 3: the ring dash; OceanRing 2 rings are out of
  the water). ponytail: no BRK / BTK / BPK clips. Repack: slice_all.py OceanRingGalaxy, OceanPhantomCaveGalaxy.
- SnowBlockA (feat/snow-block, 2026-11-05): SimpleBreakableObj's mBreakFlags 0x20: a fire ball on it breaks it
  (breakable() kind 7, fireball_breaks from attackFire; SW_A gate), StageEffect SE_OJ_SNOW_MAN_MELT, stopScene 5, weak
  shake, its items, Break effect. Test: `fire` with XF=-DFIRE_AT_SNOW (SnowCapsule 1: row 39 melts, its coin). ponytail:
  its own Break BCK not played (drawn static: gone at once). Repack: sound.py --pack SnowCapsuleGalaxy.
- BombTeresa (feat/bomb-teresa, 2026-11-05): BombTeresa.cpp as a walker (WALK_BOMBTERESA, game.c bt_update): Appear /
  Wait / Wander / Chase / TackleSign / Tackle / Drift / DriftRelease / AttackTongueFailed / Explosion / Disperse /
  ReadyRestart (arg1 -1) with their constants; the tongue joints (bt_tongue: root / end JointControlDelegator
  callbacks on Tongue1 / Tongue2); MarioActor _B94 (m_b94: the tongue on HandR, ハンマー投げ回転中 upper, his spin's
  tryReleaseBombTeresa ハンマー投げリリース, checkSquat refused); its binded KoopaStatue breaks
  (explosion_breaks_inst). Test: `bteresa` (Phantom 1 row 228: chase, tackle, Mario hurt; XF=-DBT_ACT=1: spin, the
  tongue holds his hand 40+ frames, the room's wall cuts it; near the statue its swing breaks it). ponytail: no BRK,
  no BindStarPointer, no ShadowAppear / BallAppear (Polta), no Shock. Repack: sound.py --pack PhantomGalaxy.
- JellyfishElectric / ElectricRailMoving (#260, 2026-11-05): JellyfishElectric.cpp's nerves (Wait / WaitWith
  Right / Left Turn every 280, Damage -> DangerWait, Death: stopScene 5, binder 400, a coin; Attack; RailGoal arg1,
  arg2 back to its start), the sin bob, its rail at arg0, the 350 body sensor (electric, push; spin; JetTurtle /
  explosion / invincible knockOut). ElectricRailMoving.cpp: arg0 lit sections running at arg1 (isValidCoord on the
  rail sensors), its ElectricRailMovingPoints (35, shock even a squat), SW_A Disappear 20 frames. Tests `walker`
  XF=-DJELEC_TEST (OceanPhantomCave 1), XF="-DWALKER_TEST -DERMV_TEST" (BattleShip 2). ponytail: in the header
  comments (point light, star pointer swoon, BRK / BAS colours; the rail drawn as its model over the lit pieces).
  Repack: slice_all.py OceanPhantomCave, FishTunnel, BattleShip, CannonFleet, CubeBubbleEx, Factory, FlipPanelEx.
- SandUpDownTriRock (#274, 2026-11-05): Wait, SW_B on Down (On BCK), Rest arg0, Up (Return BCK), Stop at the
  power star's get; its collisions Move00-02 on their joints (slice.py SKINNED_OBJ + JOINT_KCL_ONLY, game.c the
  "<class>#<joint>.<k>" parts). Test `walker` XF="-DWALKER_TEST -DTRIROCK_TEST" SandClockGalaxy/1 (Mario rides it
  down). Repack: slice_all.py SandClockGalaxy.
- BegomanBabyLauncher (#276, 2026-11-05): BegomanLauncher.cpp mLaunchType 2: arg3 babies (WALK_BEGOBABY slots after
  it, host = the launcher), hidden Wait while one lives, WaitForLaunch 180, Appear 90 (Launcher effect, its clip,
  APPEAR level SE), Launch (launchBegomanBabyLauncher 100 / 10 / 30: BegomanBaby::appearFromLaunch, AfterLaunch Fly,
  AfterLaunchOnGround Bound), Disappear 90; SW_APPEAR (dead until on, WaitAfterSwitchOn arg2), SW_B kills it and its
  babies; a baby's death sets its row's SW_DEAD. Test `walker` XF="-DWALKER_TEST -DBLAUNCH_TEST" CannonFleetGalaxy/3
  (launch, landing, babies killed at 900, relaunch). ponytail: no shadow, its declareCoin. Repack: slice_all.py
  CannonFleetGalaxy, OceanFloaterLandGalaxy.
- BigBubble (feat/281-big-bubble, 2026-11-05): BigBubble.cpp, BigBubbleGenerator / Holder / MoveLimitter (slice.py
  LOGIC Plane / Cylinder), BigBubbleCameraArea (camera.py shape 3: a box while Mario is bound), BigBubbleDrawer with
  OctahedronBezierSurface / BezierSurface (bezier_tab.h: Petari's coefficient tables; jpa.py fx_bigbubble_tex: the
  env map pass and the rainbow added at its mean alpha, one texture a GS pass). game.c bgb_*: the generators (switch
  or distance), Appear / Wait / Capture / Break / Escape / Merged with Petari's constants, Mario bound (SpaceWait, the
  pointer's A pushes, a stroke spins it, Z SwimDive out), merges, limitter breaks, fire floors, electric rails,
  SpaceMines, star pieces deform it, its ride sensor takes coins. Test `bigbubble` (CubeBubbleExLv1 1). ponytail: no
  isPressedMovingWall, ground water, other enemies' attacks, nozzle pointer, shadow, Generate BCK. Repack: jpa.py
  (resident.bin + resident_luigi.bin: BigBubble effects + textures), slice_all.py + sound.py --pack
  CubeBubbleExLv1Galaxy, CubeBubbleExLv2Galaxy, ReverseKingdomGalaxy.
- Unizo (fix/states-unizo, 2026-11-05): Unizo.cpp's nerves (Wait, Jump on its Search BCK, Chase, Attack on its
  Attack BCK, CollidePlayer, CollideEnemy: two Unizos push each other, Shock BCK), mJumpCount, the sea / shoal roll
  bob; doBreak / doFireDown with its break model (UnizoBreak / UnizoLandBreak / UnizoShoalBreak facing away from the
  camera, Break / FireDown / Firedown BCK, killed at its end), Death and shakeCameraNormal. slice.py: the Unizos and
  their break models skinned (SKINNED_OBJ, EXTRA). Test `unizo` (OceanRing 1) from f500: Jump, Chase, hit, Attack,
  CollidePlayer, the test's break at f950, dead ~170 frames later. ponytail: no BRK, no Blink BTP, no damage floor.
  Repack: slice_all.py OceanRingGalaxy and every galaxy with Unizo / UnizoLand / UnizoShoal rows.
- JetTurtle (fix/262-jet, 2026-11-05): JetTurtle::reset (Explosion / ExplosionRed / ExplosionGold by mShellType,
  Star for reason 1, WaterExplosion, SE_OJ_TURTLE_JET_BREAK_W / L), arg2 1 killed, Restart (home at step 45, blinking,
  arg3 1 AppearLight + REVIVE_EFFECT, KouraRevival + REVIVE_APPEAR at 105); the thrown shell ends on its first
  accepted hit or a wall (shakeCameraWeak), sResetStep / 10000 reasons. Gesso knockOut, Poihana tryShock +
  stopScene 3, Snakehead TurtleDown (Damage, back to 300, Death, 9 pieces / a 1-up given at once). Test `jet`
  (OceanRing 1) from f500: taken, thrown, reset 1 at 300 frames, revived 105 later. The walker reactions not seen.
- WoodBox (fix/264-woodbox, 2026-11-05): exeHit step 15 now gives the dead switch (was at the hit), arg3 1
  SE_SY_READ_RIDDLE_S and arg4's 1-up (given at once: no KinokoOneUp actor, ponytail); explosions and fire balls
  break it (receiveMsgEnemyAttack / isMsgFireBallAttack; the walkers' other attacks reach only Mario, ponytail); arg7
  declares its power star (slice.py STAR_DECLARERS: no disc data has one), shown 100 up from the hit, out at kill().
  arg1 respawn was already read (the BVA-broken box stays unless arg1 0). Test `box` + XF -DBOX_WOOD (HeavenlyBeach 1:
  row 356's dead switch 13 at step 15).
- CrystalCageL (fix/269-cagel, 2026-11-05): the first hit sends ACTMES_REFLECT (mario_reflect: reflectWallOnSpinning
  5 frames of mInertiaReflectSlip, walk speed at most 0.5), BVA frame 1 (slice.py EXTRA "#CrystalCageL:1": a
  "<BVA>:<frame>" pose) and the 20-frame wobble (cagel_draw, drawn only: its collision stays put, ponytail); the
  break: CrystalCageLBreak's clip where it stood and the frame-2 stump at _F8 (the map below it). Test `cage`
  CosmosGarden 3 (hit, break `stump -60 below`, star got). Left: 壁スパーク effect.
- SpinDriver / SuperSpinDriver (feat/265-spindriver, 2026-11-05): Capture (arg2, default on: Mario within 240
  without a spin, farther than 350 since the last one, pulled to the centre, turned to the star's pose over 40 / 60,
  let go once centred or shot by a spin), the stars' Y turn (_104 / mFrontAngle with its swing / near / capture
  feeds), drawn with calcInitPose's up / front (arg5), calcShootMotionTime's motion steps for both, Mario's bind pose
  as a quaternion (slerps in Capture / ShootStart, turnBindHead, SpinDriver's calcParabolicBindPose flip).
  SuperSpinDriver binds only after Wait's 90 frames (sCanBindTime). Test `zone` + XF -DCAPTURE_TEST (EggStar 1:
  captured at 150, let go at step 61, again after 1000 away, a spin at step 39: flight 400, motions 75 / 330 / 380;
  -DCAPTURE_SMALL=1 on HeavenlyBeach 1: let go at step 41, flight 80, 2 / 10 / 60). #286: their own clips (every
  BCK is packed): Wait, Appear (its end waits for the clip by length), SpinDriver Active, SuperSpinDriver Start.
  ponytail: no BPK colours, no SpinDriverPathDrawer (no strip draw, no SpinDriverPath textures).
  2026-11-08 (fix/launch-star-square): the stars were drawn with a zero rotation (launch_place scaled by in->m0, never set for them: invisible, or flat when a stale m0 held something), now the placement scale; their Light kept only while Petari emits it (Wait with _13C / _178 > 0, Capture); and every particle sprite samples its base level (Q 1 made a mipped texture's LOD its K: level 2, an 8 x 8 blur with opaque corners, the dark square). Seen with a local Gateway shortcut (tower demo, Rosetta, the crystals broken).
- SmallStone / CircleShell / CircleStrawberry (fix/275-smallstone, 2026-11-05): ring across its gravity
  (makeAxisCrossPlane; arg1: its rotation's -Y), members on the ground by an exact line (map_poly), CircleShell's
  random turn / scale / Kind BVA frame shuffled with its Break1-3 effect, the centre as the members' box and the Range
  sensor from it; the spin breaks them on the next frame (own Break effects, a star piece each always: arg2 only sets
  the water check), the next spin kills it; tryShake WindLoop / WindEnd at its rate, tryPush 20 x scale on Mario.
  Test `stone` (CubeBubbleExLv1 1: two stones broken, 8 effects each, shaken at 2.57; OceanRing 1 repacked:
  CircleShell 8 Break1-3 effects). Repack: CircleShell / CircleStrawberry skinned (resident + their galaxies).
- GhostPlayer (feat/270-ghost-player, 2026-11-05): Cosmic Mario's races (HoneyBeeKingdom / IceVolcano / OceanRing /
  ReverseKingdom 4) after GhostPlayer.cpp / GhostPacket.cpp. slice.py GHST: the stage's .gst files as on disc plus
  the marioAnimeTable / group names by their Shift-JIS getHashCode (ghost_names; the packets name clips by hash or by
  Shift-JIS string); GhostMario / GhostLuigi skinned, posed by Mario's clips (same 30 joints), their star-field
  texgens at the textures' mean colours (ENV_MEAN, ponytail). game.c update_ghost: the appear switch, PreStartDemo0-2
  (レース開始1-3 cameras: camera.py's actor camera names now split the %03d set off an event ending in a digit, which
  also fixes MorphItemObjNeo's 出現1 / 出現2), the レース準備 demo with Mario as puppet, RaceManagerLayout (menu.c
  menu_race_*: Race in menus.bin), the packet stream, push / trample star pieces, WinDemo (BGM_RACE_LOSE, Lose,
  forceKillPlayerByGhostRace: miss() as EventGhostRaceDown, レース負け, no MissLayout, wipe 92-200), LostDemo, the
  shell (JetTurtleShadow's Koura at HandR). Mario: the start dash (_436 noticeDashChance, _434 item dash ratio).
  sequence.c seq_is_retry (hasRetryGalaxySequence: A skips the start demo after a miss). Test `ghost` (+ XF
  -DGHOST_WIN: Mario put on the star): HoneyBee 4 the ghost wins at f ~4300, OceanRing 4 (swimming, the shell) too.
  Left: the upper-body XanimePlayer (only PartsControl's hand pattern), JetTurtleShadow's draw flag, the dash's blur.
- Race system (feat/376-race-teresa, 2026-11-07): engine/src/race.inc (#included by game.c, rm_* / rn_*) after
  Map/RaceManager.cpp, Map/RaceRail.cpp (PlayerRacer) and NPC/TeresaRacer.cpp: RaceManager's nerves (Prep, the wipes,
  Intro 110, Count with the event BGM at 166, Race with its max time and playRank, Demo, Goal WIN / LOSE / TimeUp, Rank,
  back), best times in the game data (<race>/hi, /lo), the goal plane at the judge rail's end; PlayerRacer (Mario's
  centre on the judge rail, its prep / reset per race, the RaceRail固有 actor camera); TeresaRacer (talk 500, its
  branch / anime / event functions: Talker.anime is new, Close / Defeat / Open; Move by its rail points' arg0,
  Goal, Post: forced talk, the star by TakeOutStar or forceKillPlayerByGroundRace: miss_race, EventRaceDown's レース負け).
  menu.c RaceManagerLayout: playGo / playGoal / playTimeUp / playRank, the best time. slice.py: LOGIC RaceRail, PATH's
  pad is now path_arg0 (the race id), declare_stars TeresaRacer (arg0 != 1) / PenguinRacerLeader. Test plain XF
  "-DRACE_TEST=1 -DPACKS_OVERLAY=..." PhantomGalaxy/2: talk, Yes, count, Mario carried along the judge rail wins at f
  4171, Goal, the Boo's talk, TakeOutStar, its star; =2 Mario left at the start: the Boo in at f 4282, TimeUp at 7200,
  Lose talk, the race miss. ponytail: star pointer demo modes, the layout's effects, the
  2D race's raster scroll, the star model in its hands (both done since). TeresaMario2D 1 run since. Repack: every
  galaxy with a RaceRail (PATH's path_arg0, LOGIC): PhantomGalaxy, OceanRingGalaxy, TeresaMario2DGalaxy,
  SurfingLv1Galaxy, SurfingLv2Galaxy.
- PenguinSkater (feat/386-penguin-skater, 2026-11-07): race.inc sk_* after NPC/PenguinSkater.cpp: its group's rails
  (its own loop, NPCSupportRail rows now LOGIC: the other loop and the connectors), Wait (talk to the end, the
  ペンギンスケート開始 demo and 開始 camera), Demo / Away / Turn / Switch / Provoke on the rails by calcLead, Caught (Mario's
  touch or spin: the 捕まり demo, TossStart / TossWait, his matrix blended onto it, the 終了 camera), FadeOut / FadeIn
  (ペンギン移動後 / マリオ移動後, Watch, SitDown), GiveUp (SW_A: IceVolcano 1's SuperSpinDriver), SitDown; reactions by
  npc_react (Trampled / Spin / Pointing and their voices). Test plain XF "-DRACE_TEST=3 -DPACKS_OVERLAY=..."
  IceVolcanoGalaxy/1: talk, the chase, Mario sliding after it at 20: Provoke, Away, Switch, caught, moved, SW_A.
  ponytail: startTalkingSequence / startNPCTalkCamera (the talk's own camera), the star piece
  reaction. Repack: IceVolcanoGalaxy (slice.py LOGIC NPCSupportRail).
- PenguinRacer / PenguinRacerLeader (feat/401-penguin-race, 2026-11-07): race.inc pg_* after NPC/PenguinRacer.cpp /
  PenguinRacerLeader.cpp: entered in the race when arg0 is 0, prep at their rail's start (RacerSwimSurfaceSoon /
  RacerWalkSoon), the rail sections by point arg1 (Swim, Walk, StoW / WtoS: SEs, WaterColumn), point arg0 speeds,
  updateVelocity's pull to the next point and clamps, gravity off the ground out of Swim, their binder (collide_n, 80 at
  60 / 80), Fall on a thrown shell (pg_jet_hit from the JetTurtle's throw), Goal / Turn; Wait (chat SE, reactions:
  npc_react, Trampled / Spin / Pointing), talks (130 up). The leader: 会話 camera, branchFunc (power star appeared:
  rm_note_star at the appear demo / rank 1), eventFunc (the race / TakeOutStar), Pre / Post. ColorChange arg7 models
  (slice.py BRK_ARG PenguinRacer / Leader / PenguinSkater). The race's NPCs now update before the talk director and
  Mario (update_race after update_queen: an A at a talker starts its talk, not a jump). Test plain XF
  "-DRACE_TEST=1 -DPACKS_OVERLAY=..." OceanRingGalaxy/2: the leader's talk, Yes, the race (the racers through
  their land parts), Mario carried along the judge rail in at f 5158, the leader's TakeOutStar, power star got.
  ponytail: the star piece reflect message, LodCtrl near clipping, NPCActorItem goggles. Repack: OceanRingGalaxy,
  PeachCastleFinalGalaxy (BRK_ARG), IceVolcanoGalaxy (PenguinSkater's model).
- OceanRing (feat/422-ocean-ring, 2026-11-07): engine/src/ocean_ring.inc (or_*) after Map/OceanRing.cpp, WaterPoint.cpp,
  OceanRingDrawer.cpp: the ring's points along its rail (a segment every 200, 15 across at point arg1 / 12, the map
  check's wave rate and alpha at a point's first update), the waves near Mario (arg1 + 8 segments, faded ends),
  isInWater / calcWaterInfo (water_obj / water_info kind 4, in_water: Mario swims in it, every in-water check sees it),
  SE_AT_LV_OCEAN_RING / _SUB at the nearest points to the camera's watch point and eye, the drawer (parts, near ones
  waving, far ones by their edges; Water.bti scrolled). render.c mesh blend 0x200 | FIX (the frame less a colour: GX's
  C1 x the screen texture). The penguin race starts on its surface (pr_prep: 15 over it, Mario and the racers float at
  the start). Cost in OceanRing 2's race: ~0.3 ms update, ~2.3 ms draw a frame. Test plain XF "-DRACE_TEST=1
  -DPACKS_OVERLAY=..." OceanRingGalaxy/2: start on the surface, Mario swimming the course (in water, depth logged), in
  at f 5158, star got. ponytail: Water.bti's two stages as one sample, the screen term as a subtraction, no indirect
  warp, bloom drawer, OceanRingPipe (arg0 0), WaterSurface.kcl. Repack: resident.bin + resident_luigi.bin (jpa.py
  Water.bti), sound.py --pack OceanRingGalaxy, SurfingLv1Galaxy.
- Syati / TalkSyati, PrizeRing (feat/434-syati, 2026-11-07): engine/src/syati.inc (sy_*, prg_*) after NPC/Syati.cpp and
  MapObj/PrizeRing.cpp: SW_A (its SwitchCube) -> 開始デモ (wipes, Mario at sMarioMoveLocalOffsetRing in SwimWait: race.inc's
  rm.bck), the 会話 camera and forced talk (SyatiRing labels: slice.py TALK_NAME), TurnReverse, the count (RaceManager
  layout without its records: menu.c menu_race_go_playing / alive), the swim along its rail (point arg1 speeds, 3 when
  Mario is 5000 off, the pose slerp with its roll), EmitRing 600 ahead at points with arg0 0, rings numbered by those
  left (Number BVA), each one a life and its SE, all: the star from its Head (note_star_row, sy_took), killed once out;
  the rail's end first: Turn, the 再挑戦デモ, Failure talk, forceKillPlayerByWaterRace (miss: 水中レース負け). TalkSyati:
  HideOnShore, WaitOnShore after the star / WaitTalkNormal - TalkNormal. Eyes Open / Blink, the flip sensors. slice.py:
  EXTRA Syati -> PrizeRing (skinned, BRK_POSE Loop 0), declare_stars Syati. Test XF "-DSYATI_TEST -DPACKS_OVERLAY=..."
  OceanRingGalaxy/1: into the SwitchCube, the talk, the count, Mario put in each ring: 8 of 8 at ~f 6300, the star demo,
  power star got. Run since (fix/syati-runs): OceanPhantomCave 3 (deep sea: 8 of 8 rings, its star got: the test now
  takes the Syati's own star, not the bubble's), the retry (SYATI_TEST=2, OceanRing 1: Mario kept 1500 behind and 800
  over it: rail end at f ~6000, Turn, WaitAllRingDisappear, 再挑戦デモ, Failure talk, 水中レース負け, the stage again),
  TalkSyati (SYATI_TEST=3, OceanRing 2: StartWait / StartTalk, its talk read). Nothing failed. ponytail: BTK / BRK colours,
  the flat-model shadow (no model volume, as Snakehead's), tryPlayerKillTakingActor (the port's damageDropThrowMemoSensor
  is empty). Repack: OceanRingGalaxy, OceanPhantomCaveGalaxy (slice_all.py + sound.py --pack).
  Since (feat/syati-head): calcHeadJoint (sy_head_turn: the Head joint and its children turned to Mario by pi / 6 at
  most on the shore; SYATI_TEST=3 puts Mario 45 degrees aside), its sensors in the HitSensor list (hs_add) and
  sendMsgPush to the walkers' sensors (wp_receive with a sender at its place), OceanPhantomCave's retry BGM
  (stopStageBGM(60) / MBGM_GALAXY_05 unless STM_GALAXY_05 plays: SYATI_TEST=2 OceanPhantomCaveGalaxy/3).
- Race best time key (fix/436, 2026-11-07): the penguin race's RECORD read 00:00:00 (OceanRing 2) while Phantom's read
  5400: not the test card. race.inc built '<race>/hi' / '/lo' in 48 bytes; ペンギンレース[オーシャンリング]/hi is 50, cut,
  so gd_value found nothing and setRaceBestTime stored nothing. 64 now: OceanRing 2 reads best 5400 (01:30:00), a win
  at 5158 is kept.
- TakeOutStar's star model (feat/takeout-star-model, 2026-11-07): game.c tos_* after NPCUtil.cpp:619-700
  (createPowerStarDemoModel): the PowerStar ("PStar", slice.py EXTRA of TeresaRacer, PenguinRacerLeader, PenguinCoach,
  LuigiNPC, LuigiEvent) at the NPC's base matrix from exeAnim's first step with its TakeOutStar* clip (TeresaRacer /
  PenguinCoach their own), killed at exeDemo's first step, the power star out at its PowerStar joint (note_star_at).
  Test plain XF "-DRACE_TEST=1 -DPACKS_OVERLAY=..." PhantomGalaxy/2 (the star circles the Boo, out 280 in front of it)
  and OceanRingGalaxy/2 (the leader's). ponytail: no PowerStar::setupColor. Repack: slice_all.py every galaxy with
  those NPCs.
- TeresaMario2D's race and the raster scroll (feat/2d-race-raster, 2026-11-07): the 2D race run to its end (plain XF
  "-DRACE_TEST=1 -DPACKS_OVERLAY=..." TeresaMario2DGalaxy/1: talk, Yes, the race, rank 1, Defeat / Open, TakeOutStar,
  power star got, back to the Observatory). MarioActor's raster scroll (race.inc mario_*_raster after
  MarioActorSpecialDraw.cpp: setRasterScroll's eased amplitude, updateRasterScroll's decay, drawRasterScroll each frame
  it is on) from TeresaRacer's Move / Goal (racer id set, Mario within 2500: 16, 300, 1000); render.c
  render_raster_scroll: the frame in 64-row bands copied into the target blocks (PSMCT16 as GX's RGB565 strips), each
  row drawn back shifted (scenes with such a TeresaRacer reserve those blocks). 60 fps kept in the race. ponytail:
  RasterScrollCube (no area lookup of it ported; MarioCollision.cpp:2297).
- Circle wipes (feat/wipe-circle, 2026-11-07): menu.c wr_* after Screen/WipeRing.cpp (円ワイプ, SceneWipeHolder's):
  WipeRing.arc in lyt.py COMMON (menus.bin), its nerves Open / Close / WipeIn / WipeOut, the In / Out frames set by
  hand from calcRadius / calcMaxRadius (sqrt 900160) with the half-sine easing, mAnimFrame (wipe(< 1): 90), "Ring"
  following mCenterPos: Mario's centre on the screen (game.c wipe_ring_center: canCenterOnMario's IceVolcano 1 spot and
  CosmosGarden 4). menu_wipe_circle / _force / _center; a fade forces the ring open (setCurrent), isWipeActive /
  isWipeBlank see both. Used by: GameScene::startStagePlayFirst (no opening camera nor ScenarioStarter; not
  HeavensDoor / FileSelect / the epilogue) and startStagePlayRetry (game_bgm_first), DemoWipeKeeper's 円ワイプ rows,
  PenguinSkater's Caught / FadeIn, RosettaPictureBook, Dodoryu's sudden death (CosmosGarden 4 retry: forceClose at
  Wait's start, open after 30). Test plain XF "-DWIPE_TEST -DPACKS_OVERLAY=..." EggStarGalaxy/1 (closes over 900 frames
  at game frame 600 on Mario, opens at 1800); SYATI_TEST=2 OceanRing 1: the retry opens it. ponytail:
  AstroChangeStageCube's closeSystemWipeCircleWithCaptureScreen (the system holder: still the fade), SurfRay (not
  ported). Repack: lyt.py menus.bin.
- TeresaRacer's trample SE (feat/441, 2026-11-07): race.inc tr_control (TeresaRacer::control): npc_react on its Body
  (220 at (0, 25, 40)): a trample bounces Mario and plays SE_SM_TERERACER_TRAMPLE. Test plain XF "-DRACE_TEST=1
  -DRACE_TRAMPLE -DPACKS_OVERLAY=..." PhantomGalaxy/2: Mario dropped on the Boo, `trampled` each bounce. Repack:
  sound.py --pack PhantomGalaxy, TeresaMario2DGalaxy.
- SurfRay (feat/490-surf-ray, 2026-11-07): engine/src/surf.inc (sr_*, srt_*, pcs_*) after Ride/SurfRay.cpp,
  Ride/SurfRayTutorial.cpp and PenguinCoach.cpp's surfing modes. The ray: WaitPlayer / TurnToWait / Wait, Mario bound at
  its ride sensor (SW_A on), the ride's water / map / accel / rotate / sound updates, the Accel / Free (Twist) / Jump /
  JumpHigh / Fall / Land nerves, Mario at its Center joint (+55 up, +12 ahead) with the サーフィン* groups' tilt weights,
  its Ripple / SwimSplash / RunDashSplash (jpa.py NAMED SurfRay), the tutorial area's circle wipes back to スタート位置
  （サーフィン） (camera_reset: resetCameraMan), Ready in the race. The coach (arg0 2 Lv1, 3 Lv2): its talk, the fade,
  the lecture (Common_SurfingTutorial000 nodes 0-7: msg.py COMMON PenguinCoach), the flag サーフィンチュートリアル, the
  praise and its TakeOutStar. race.inc: a RaceRail with SW_APPEAR starts at once (TimerSwitch / GroupSwitchWatcher /
  SwitchCube bring it), the rush actor's RACE_READY / START / RESET; ocean_ring.inc takes OceanRingAndFlag (an
  OceanRing). Tilt = left stick (x, y, z = -sqrt(1 - x^2 - y^2)), swing = square. Test plain XF "-DSURF_TEST=1
  -DPACKS_OVERLAY=..." SurfingLv1Galaxy/1: talk, Yes, the 13 lectures by the stick, the course to the warp, the race
  carried on the water under the judge rail (in at f 2507), praise, TakeOutStar, power star got; =2 SurfingLv2Galaxy/1:
  Yes, Mario at the start falls on the ray, the race (in at f 2531), the star. 60 fps in both. Route EggStar 1 star at
  f 4215. ponytail: SurfingGuidance (TiltGuidance: the remote), ActorJointCtrl, the BTK rate / Blink BTP, the shadow
  oval on the water, level SEs' parameter as volume. Repack: resident.bin + resident_luigi.bin (jpa.py), slice_all.py
  SurfingLv1Galaxy, SurfingLv2Galaxy (msg.py COMMON), sound.py --pack both.
- ChipCounter (feat/290-chip-counter, 2026-11-05): menu.c chc_* (BlueChipCounter / YellowChipCounter / CollectCounter
  in lyt.py COMMON: menus.bin +84 KB): Hide / FrameIn / Show / FrameOut / TryDemo / Complete / CompleteOut, Chip1-5
  ChipGet, ShowHide by short balloons, the count over Mario; game.c chip_group_*: UI range (chips' box +- 2000 or
  arg2), the appear switch's show (arg1 flash frames), noticeGet (show with the old count, setCount, the last one asks
  the チップコンプリート demo: pd), SW_A at the demo's end. Test plain + XF -DCHIP_TEST (EggStar 1: five chips, counts
  1..5, Complete, `YellowChipGroup 0 complete`). ponytail: arg3's チップ集め済み flag, the chips' flashing (arg1: no disc group sets it).
- MarioFlow / FountainBig (feat/294-flow, 2026-11-05): DMS_FLOW in the status machine (doFlow, refused while
  flowing or in 空中ひねり; start 中ダメージ, mJumpHeightFlow 18 up + mJumpDistFlow 2 ahead, mGravityFlow 0.3 a frame,
  中ダメージ空中 at 20, a spin after 30 spin-jumps, the landing 中ダメージ着地 / 共通ダメージ着地 / 吹っ飛び倒れ, slides
  x 0.95, A after 15). FountainBig's nerves at Petari's steps (Wait 120, Sign 80, SignStop 30, Spout 180, SpoutEnd 10),
  its SEs, its eye sensor (60) on the axis 60..600 at Mario's foot, a weak rumble, a push outside 60 across gravity,
  Bee Mario flipped (FlipWeak on the ground) with mSpoutTimer. Test `fountain` (HoneyBeeKingdom 1: MarioFlow, 303 up
  at step 20 as 18 x 20 - 0.3 x 190).
- beeflower / cocoon tests (#296, 2026-11-05): beeflower's Bee Mario stopped at the first-time 初出表示 window (A now
  pressed at f640: Bee Mario lands on flowers 21 / 22); cocoon's hooks ran inside CocoonEx's arrival flight (moved to
  f520-700: hangs on, aims, drags, launched 419 off, the flight ends at 90). Game code unchanged.
## Rules

- Fidelity first (user requirement, 2026-10-11): behaviour is ported exactly as Petari (vendor/Petari) has it -
  constants, reference frames, joints and hit sensors, nerves and their order, timings, clip names. No values
  guessed from data and no approximate versions where the decompiled code exists; code written before that way is
  rewritten (Good Egg first). Only where Petari lacks the code (undecompiled functions, commented-out constants,
  services the PS2 port does not have) is a gap filled, marked `ponytail:` naming it. 30 fps is acceptable.

Petari (vendor/Petari, not tracked here) updated 2026-10-14 to 601f78c (2026-10-13): decomp.dev reports it 100 %
decompiled (68.75 % linked). Commented constants without values (SurfRay, Begoman...) are still unknown. Our disc is
RMGE01 (US): where Petari has `#if VERSION` branches, port the RMGE01 one. To check against it in PCSX2: the talk
text's picture offset (`y - 2` in the tag loop; US: -ascent, no mPictureFontOffset) and the character spacing
after tags (US: mNoCharSpace starts true, font size tags return NO_CHAR_SPACE when measuring).

## Done

- Milestones 1-4 GO (resident budget, textures, Mario, cameras).
- Milestone 5, task 5.1 done: every galaxy/scenario converts into streaming packs (`tools/slice_all.py`).
  With every class that has a model converted and indexed geometry: **136 / 136 scenarios fit 9.01 MB** with
  streaming (worst OceanPhantomCave 1, 6.98 MB).
- Task 5.2 in progress. The engine plays any galaxy from its packs:
  - world space; gravities point, plane, plane-in-box / cylinder, cube, disk, segment;
  - 12 camera types;
  - zone streaming keeps several zone chains full at once (every zone within 1000 of Mario, then those ahead,
    nearest first, while the stage packs fit 9.01 MB minus the base packs: `target_set` in main.c, sizes read at load);
    a zone is read at once only when Mario is off every full zone's model (or out of a pipe), else in the background;
  - streaming room: 9.01 MB minus scene.bin + common.bin (resident.bin has its own budget), and the nearest needed
    zone always comes in (OceanPhantomCave 1's start zone did not fit: Mario fell forever);
  - collision: an archive's own `<name>.kcl` first, not a `movelimit.kcl` listed before it (PuffballPlanetA had no ground);
  - zone streaming with prefetch and per-zone spheres (a pipe's exit zone is wanted at once), from `host:` or from
    the **disc image** (`tools/disc.py`: one sector-aligned PACKS.BIN + PACKS.TOC, read with libcdvd, prefetch
    asynchronous: no slow frame while streaming; ~1.5-2 MB/s in PCSX2, a zone wanted at once blocks ~1 s);
  - texture cache in GS memory, frustum culling, indexed geometry;
  - launch stars: SuperSpinDriver (+ Pink / Green), SpinDriver (rail flight or a throw along its Y axis);
    in flight Mario's head points along the path (turned 0.4 a frame), he spins and flips before the end
    (updateBindActorMatrix), the clips follow calcShootMotionTime, he is let go with the path's last velocity, and a
    chase camera (1300 behind, 400 above, eased) stands in for SpinDriverCamera's event camera;
  - coins: Coin, RailCoin, CircleCoinGroup and the purple ones, StarPiece, StarPieceGroup, StarPieceFlow (arg1 pieces
    riding its rail at arg0, round again); ShootingStar (appears arg2
    up its y, falls, bursts into arg0 of the arg3 star pieces it holds, again every arg1 frames until empty);
    FlowerGroup / FlowerBlueGroup / CutBushGroup hide arg1 coins (star pieces if arg2 is 1) in random members, out
    when Mario moves or spins through one;
  - breakables: PunchBox, WoodBox, CrystalCage S/M (spin or hip drop), HipDropRock (hip drop only); their coins pop
    out and bounce (CoinHolder::appearCoinPop);
  - CollapsePlane, SpaceMine, NeedlePlant, BlackHole / BlackHoleCube (miss), ElectricRail (shock unless squatting),
    FireBar (balls from the FireBarBall archive, converter `EXTRA` models); IronCannonLauncher(Point): every arg0
    frames a cannon shell (KoopaJrShipCannonShell) flies straight at arg1, explodes on walls or on Mario (hurt), a
    stomp drops it (SW_A gates the Point; no star pointer freeze); LavaSteam (Sign effect, then 90 frames of
    steam that burn, every 300 frames; SW_A starts it); LavaGeyser (Wait arg0, Sign, a column shooting up to its
    Top joint's height for arg1 frames that burns along its y; ponytail: the bind-pose model stretched, not the BCKs);
  - AssemblyBlock (PartsA / B / TimerA...): floats and turns at its home (the linked GeneralPos 合体ブロック故郷点,
    slice.py puts it in args 2-6), flies to its place in 10 frames when Mario comes within arg0, back when he leaves
    (arg7 0: vanishes arg1 frames after, blinking the last 100);
  - JumpStand: Mario landing on it is held 5 frames and thrown at 26 (32 with jump), a hip drop sinks him 15
    frames and throws him at 43 along its up; the model squashes (ponytail for its BCKs); its KCL sits at
    JumpStandJoint03 (`KCL_JOINT`, `kcl_shift`: it was 175 under the model);
  - WarpPod: pairs by GroupId in its zone; touching one takes Mario 160 up it in 60 frames, then on MarioWarp's arc
    (pi / 4, max(radius / 25, 120) frames) to 160 up the pair, which waits 60 frames (ponytail: all pods active, no
    event camera, no path drawing);
  - Tsukidashikun: on its rail from the nearest point; (SW_B,) Wait arg1, Sign 60, Move at arg0 to the end, back...,
    carrying Mario;
  - Kiraira: drifts along gravity, faces Mario within 1500, explodes on touch (hurt, SW_B on), down 480 frames
    then back (ponytail: no chain, no group alarm, no KirairaRail, SpaceMine's explosion);
  - MeteorStrike(Environment) launchers: every arg1 x 60 frames a meteor falls from rail point 0 towards point 1 at
    arg0, turning; breaks on the map, hits Mario (90); Environment ones touch nothing (ponytail: one at a time, no
    break model / lava column / shadow);
  - HomingKiller launchers: the bullet comes out (200 in 20 frames, shake, stop), flies level at 12, chases Mario
    within arg0 in front of it (turn cos 1 - arg1 x 1e-4) unless arg2; breaks on the map, on Mario (hurt), 3000 off
    or after 600 frames; the next one 180 frames later (ponytail: no freeze, no roll, no Torpedo / MagnumKiller);
  - star pointer stand-in: a cursor on the right stick (6-16 px a frame, R3 centres it, `cursor_ray` through the
    camera); star pieces shown within 24 px of it (and 4000 of the camera) are taken; drawn as StarPointerLayout
    (menu.c `sp_*`: DPDPointer in menus.bin, its nerves, the blur, the OnOff controller's modes: the star in play,
    the finger in menus, the open / gripping hand for pull stars and cocoons, hidden in demos);
  - GCaptureTarget: R2 with the cursor on one (200 of its ray, within arg1 of Mario) captures it; 30 frames later
    Mario is pulled (0.7 x power, damped 0.99 / 0.75 near), R2 let go: he floats on (0.99) until 180 frames or the
    map, then falls free with that velocity; R2 on another recaptures, R1 or arg0 breaks (ponytail: no ribbon);
  - star piece shots: L1 spends a taken piece, thrown at 40 towards where the pointer's ray meets the map; walkers
    stagger 180 frames, Takobo stuns 240, MechanicKoopaMini goes SpinHit then fires, a free Karikari dies, a Kiraira
    explodes; HomingKiller and meteors just reflect it;
  - TreasureSpot / CoinFlower: a shot (Mario within 2000) pops their coin, the spot goes, the flower stays;
    HomingKiller: R2 pointing at the bullet freezes it (20 frames, renewed while pointed);
  - LavaProminence: every arg0 frames (Sign 90) a lava ball comes in along its rail's start, rides it at arg1 and
    goes out past the end; its body (120) burns;
  - SmallStone / CircleShell / CircleStrawberry: 8 members on a 300 ring dropped onto the ground (plant members); a
    spin within 400 breaks them all (a star piece each with arg2); groups not placed at their rebind retry near Mario;
  - Teresa (Boo: shy when Mario faces it, chases his back, hurts, a spin drifts it into hiding), BeeFlowerHover (turns;
    Mario, never a bee here, goes through it, back 120 frames later), Butterfly (runs from the pointer, a star piece
    when pointed at), TicoRail (Lumas strolling their rails), JumpBranch (grab in the air, swing, X jumps off, a spin
    lets go; hangwait / jumpspin stand in), DeadLeaves / Pompon2Plant / Pompon4Plant (a spin / a touch / the pointer
    brings out their item once), BigBirikyu / Birikyu (electric balls on rails or circling, R2 holds them),
    PunchingKinoko (a spin punches its head away, it swings back, blows walkers away, knocks Mario, a hip drop crushes
    it; the posed model is tilted and stretched to the head), CocoNut (spin / hip drop / kick / star piece send it
    rolling: bounces, wall reflection, turning; after a spin it blows walkers away and breaks, back at its place);
    SpaceCocoon (Mario in the air hangs on; R2 with the pointer on it aims, the cocoon follows the pointer on its
    plane; let go 100+ off and he flies off towards its neutral point at 60 for arg0 frames; X lets go; no stalk drawn);
    Fluff (a spin sends it up, it drifts down; Mario in the air takes hold, the stick steers, Square spins up 3 times,
    X jumps off; FluffWind: #328); a rebind keeps what Mario rides (by its row);
  - StinkBugSmall (a walker: in its territory it turns to Mario, rushes at 20 up to arg1, walks back; its horn hurts,
    a spin or star piece makes it guard, a hip drop kills it: 3 star pieces; no Panic / Shake on its back);
  - Unizo / UnizoLand / UnizoShoal (walkers: jump and chase Mario within 1500 zigzagging, roll, hurt on touch and
    bounce off, rest 120; stomps and spins do nothing; enemy attacks break them);
  - NoteFairy (on its appear switch its notes come out along its rail as it flies, taken on touch; all taken: SW_A
    on and its power star (arg7, slice.py declares it) out; arg2 seconds to take them; no melody / demo);
  - KeySwitch (an item: taken, its SW_A on; no pop-up on its appear switch); Poihana (a walker: chases Mario
    within 800, catches him in front and throws him up at sqrt(2 x arg0), a spin knocks it out 150 frames; no
    sleep / drowning); walkers wait while their zone has no collision bound (zone_kcl: they fell through low zones);
  - JetTurtle on land (Mario takes it on touch, a spin throws it at 30 / 20 along his front, it blows walkers away,
    Unizos too, gone on a wall or after 300 / 480 frames, back home; no water jet, no homing);
  - ScrewSwitch / ScrewSwitchReverse (a spin on it: Mario held while it screws, 34 / 75 frames, then its SW_A; the
    screw itself does not move);
  - PowerStarAppearPoint (kept as a logic row): an event star of a group with appear points comes out at the one
    nearest its declarer (ReverseKingdom 2: the NoteFairy's star);
  - PhantomCandlestand / TeresaMansionCandlestand (burning, their Fire effects kept; the flame burns Mario, a spin
    puts it out: its coin or star piece, it stays out); CandlestandIceVolcano (unlit with a SW_A until a fire ball
    lights it, then its SW_A; a spin makes it flicker; `XF=-DFIRE_AT_CANDLE` fire test);
  - FountainBig (a water column on its 420-frame cycle, grown and shrunk; Mario in it thrown 44 up, once a landing;
    its sign / spout effects within 3000 of the camera: all of HoneyBee's at once made 81 slow frames);
  - SimpleBreakableObj kinds in breakable(): IcicleRock, SandUpDownTowerBreakableWallA / B (a spin),
    TeresaMansionHoleCover (a hip drop); arg3 -1 coins / 3 star pieces by arg6 (`XF=-DBOX_ONLY_NEW` box test);
  - Fire Mario (MorphItemNeoFire: 1200 frames; each spin throws one of 3 fire balls along front + up at 30, gravity
    2, bounding 0.9; they burn walkers, melt SnowMen: head / body then down, SW_A / SW_B / SW_DEAD (SnowMan not
    tested live); Mario keeps his colours, no fire animations);
  - Bee Mario (MorphItemNeoBee, until hurt: A held 30 frames into a jump lifts him up to 5 a frame for 180 frames of
    flight, refilled on landing; let go he drops at most 5; BeeFlowerHover holds him; no wall walk / honey, same
    colours);
  - CollectTico / StrayTico (touched, a stray Luma follows Mario; all of a CollectTico's zone rescued: its power star,
    slice.py declares it; no bubble, no ring demo);
  - swimming (WaterCube / WaterSphere / WaterCylinder kept as logic rows; Mario's middle in one: X strokes 4 up to
    11.5 along his swim direction, the stick steers, R1 / L1 tilt down / up, 0.985 decay, floats up to the surface and
    stays, X there jumps out; oxygen 3600 under it, then a life piece a second; no spin dash, swim animations,
    OceanRing water; OceanSphere (100 x scale) / OceanBowl (under its plane) count as water);
  - AirBubble (touched or spun: all the oxygen back) / AirBubbleGenerator (a rising bubble every arg0 = 180 frames,
    life arg1 = 360);
  - DinoPackun (Vs1; its SW_A from the planet's SwitchSphere starts it): egg / Lv1 / Lv2 / Lv3, walk, turn, find, chase,
    cool down; a spin at its tail ball sends it out and back into its head; the fourth hit brings its star (slice.py
    declares it); no tail chain (the ball 600 behind), animations, demos or star pieces;
  - TicoFat after Petari: Prep until its talk would end (no messages: at once, in front within 280 x scale), Wait /
    Point by updateGuidance / updatePointing, L1 (B) held with the pointer on it gifts a piece every 5 frames to its
    Mouth, Eat (EatStart / Eat) and growth (1 + 0.9 x eaten / arg1), Chem, Test, Fullness (Joy), Demo (hidden at 90),
    Fly along its rail (SpinDriverShootPath, eased, 100 a frame), WipeOut / WipeIn (SW_A), Info, After: its group
    appears; clips through its ActorAnimCtrl actions (slice.py packs aliases); Normal BRK frame 0; no meter, multi-
    actor cameras, wipes, information message, FatRed by size; its pink needs lighting the bake lacks (beige);
  - OtaKing (Lv1) after Petari: WaitOnSwitch, AppearDemo (Mario hidden), the Wait / ThrowCocoNut / ThrowFireBall
    loop with isValidThrowCocoNut / FireBall, coconut rallies (CocoNutBall: aimed at Mario with the _C0 / _C4 height
    rule, sent home along a 42 a frame arc with gravity 2.2 and its sideways curve, back at 15 + 3 x rally turned
    12.5-17.5 degrees, a touch only flips Mario), HitBackStart (face) / HitBack (body), Damage / PowerUp / Down,
    DownDemo (300) and AppearStar, NearAttack, BubbleAttack with six FireBubbles, FireBalls (three, 0 / -30 / +30);
    turning at 0.003 up to 1 a frame; no magma, long feet, star pointer, star pieces;
  - skinned placed objects (slice.py SKINNED_OBJ: DinoPackun, OtaKing, OtaKingFoot, TicoFat, Tico, CocoSambo,
    CocoSamboHead): drawn with their skeleton, their BCKs in the scenario's ANIM chunk ("<class>/<clip>"); a pose
    pool by row (obj_anim, the class's wait clip; one-shot clips go back to it); anim_pose / anim_skin split for joint
    overrides; DinoPackun plays its state clips and demos (opening / cry / angry / down with their lengths), its tail
    a FABRIK chain between the clip's TailRoot and the ball, shell and ball on their joints; OtaKing and its feet
    (L / R) play appear / wait / attack / hitback / damage / crowndamage / down; TicoFat eats (eat0-2) and changes
    (metamorphosis, 80 frames) before its planet;
  - demo cameras: slice.py bakes each skinned class's .canm (CANM linear / CKAN Hermite, tangents / 30) per frame
    into CANM; demo_camera plays one in the actor's frame (camera_set_override), Mario waits meanwhile; DinoPackun's
    demos reset it to its spot and set Mario at (0, -550, 800) (resetPosition); it only moves in the battle and never
    falls where there is no ground (its nest: it sank to the planet's centre and the camera with it);
  - PowerStar get demo (PowerStar::exeStageClearDemo): the frame _B8 (up against gravity, its placed Z) at the star,
    Mario set there (setPlayerBaseMtx) playing powerstarget, the PowerStarGet .canm camera in it (519 frames);
  - ScenarioStarter (kept as a logic row): Mario flies its rail in at the scenario's start, after Petari: no
    ShootStart, SpaceFlyStart / SpaceFlyLoop (a whole number of 15 within min(0.2 x flight, 90)) / SpaceFlyEnd / Fall,
    the first pose of SpinDriverShootPath::calcInitPose (arg5 turn);
  - SpinDriverCamera / MultiEventCamera for every launch flight (ScenarioStarter, SuperSpinDriver*): camera.py keeps
    the bcam's event cameras "e:<class>:<CameraSetId>:NN" (class hash, set << 4 | NN, evfrm), slice.py the rows'
    CameraSetId (CSET); the engine runs them one after another over their evfrm with their camint, their target a
    matrix turned to the flight's direction (updateTargetMatrix), until he lands (endForceAtLanding); new camera type
    CAM_TYPE_OBJ_PARALLEL (CameraObjParallel); the old made-up flight follow camera is gone. CAMS entries are 132
    bytes now: every galaxy needs repacking;
  - walkers animated too (Kuribo, Takobo, Karikari, Butterfly, PackunPetit, KuriboMini: walker_clip by kind and
    state, Kuribo facing its way); skinned shapes without texture take the TEV constant colour; BRK registers at a
    frame (tex.brk, slice.py BRK_POSE: Tico's ColorChange 0, its yellow; a saturated bake then keeps the first
    stage);
  - BVA visibility for static models (slice.py VIS: the egg shell's intact / cracked pieces, normal.bva's last frame;
    EXTRA "<archive>#<BVA>" bakes another, DinoPackunEggShell#EggBroken: the cracks in exeEggBroken's first 30);
    DinoPackunEggShellBreak skinned on the EggShell joint, its Break clip from step 30 to 120 (BRK Break baked);
  - BrightSun as Petari (BrightSun::control / controlSunModel): the Sun model at the camera + its rotation's z x
    100000, scale 100, turned to the camera, drawn with the skies (it sat at its placement: its glow next to the
    camera, half dropped by the guard-band clip, tinted half the screen); no lens flare;
  - CocoSambo after Petari (body CocoSamboBody + CocoSamboHead): HideWait / Appear within arg0 (1800) / Wait /
    Attack within 700 / AttackInterval / Hide; spine and head sensors at their joints; a coconut on it makes its head
    fall (45 frames, twice the gravity), Land, Swoon 180, SwoonEnd while the body hides and recovers; a stomp presses
    (35), a spin blows (20) the swooning head: its dead switch; no star pointer, scale reactions, needle material;
  - Red / Black comet time limits (CometEventKeeper::sTimeLimitInfoTable, main.c by scenario): TIME m:ss on the HUD,
    at 0 a miss (the time starts over), a power star stops it;
  - slice.py MODEL_ARC: OtaKing, KoopaJr and Tico take their own archive (NameObjFactory's first was FireBall /
    KoopaJrLow / TicoBaby); a Purple / Black comet scenario's star is the 100-coin one (getAppearPowerStarObjName);
  - SW_SLEEP shows / hides rows like SW_APPEAR (SleepControlFunc); cylinder areas are 500 x scale_y high
    (AreaFormCylinder, was 1000); 100 purple coins bring the 100-coin star too (ScenePlayingResult::incPurpleCoin);
  - WaterPlant (kept as a logic row): arg0 plants within arg1 dropped onto the ground, camera-facing strips of three
    segments swaying (render_strips), WaterPlantA-D packed after the effects' textures (PTCL header word 2);
  - ambient effect objects (NameObjFactory's *EffectObj*: SnowS, LavaSparksS, AstroTorchLight...; tools/jpa.py AMBIENT,
    `ambient_effects`): the 12 nearest within 5000 of the camera play their AutoEffectList group, break ones once on
    their switch. (The hang they caused: the 12-nearest insertion read an unset distance and kept a garbage row, whose
    fx -1 read defs[-1]: thousands of emitters with junk resources and junk texture indices, the VIF chain never ended.
    fx_keep / fx_emit now refuse fx < 0.) `XF="-D..." build.sh ...` passes extra defines for such bisects;
  - InvisibleWall* collide without being drawn, CollisionBlocker pushes Mario out until its SW_B;
  - areas (areaobjinfo rows in OBJS): Switch Cube / Sphere / Cylinder (SwitchArea rules), Death* (a miss),
    RestartCube (checkpoints: a miss brings Mario back to the start point of its zone with MarioNo arg0; STRT rows
    carry MarioNo in arg0); StarPieceSpot (logic row: arg0 star pieces, default 5, burst out on its appear switch, or
    at a spin when it has none; ponytail: dropped in a ring, not thrown);
  - walking enemies (one table): Kuribo, TakoHei, PackunPetit, KoteBug, JumpSpider, Meramera, Takobo (patrols its
    X / Z axis +-arg3 eased, punches Mario within 250, pressed by a stomp, blown by a spin), MechanicKoopaMini (hops at
    Mario within 900, pursues, fires 120 frames within 300; a stomp or spin stuns it, a hip drop breaks it; ponytail:
    waits instead of walking its rail), Karikari (hops at Mario within 1000, clings (5 at most): his jumps fall (2 + n) / 2
    faster, a life every 120 frames down to 1; a hip drop throws them off, a spin kills a free one), KuriboMini (a Kuribo a spin
    kills), Karon (pursues within 700; a stomp, hip drop or spin breaks it for 300 frames, then it rises again); they pop a coin when
    they die, wait beyond 3000; RockCreator rolls rocks along its rail; NPCs (Kinopio, Tico, Penguin...) face Mario;
  - PicketSwitch / HipDropSwitch / HipDropTimerSwitch (hip drop);
  - rails are Bezier (converter samples curved parts, keeps the JMap points for point-based uses);
  - map parts and child objects (were missing): rotating parts (MapPartsRotator) and rail movers (MapPartsRailMover:
    point speed / stop, end types) move with their collision and carry Mario;
  - FlipPanel / FlipPanelReverse flip after 3 frames under Mario (turned over: ponytail for the colour animation),
    FlipPanelObserver turns SW_A on once all of its GroupId are flipped (rows carry GroupId in the old pad);
  - event power stars: `slice.py` `declare_stars` resolves which star each declarer brings out (ScenarioData
    AppearPowerStarObj + ObjNameTable, PowerStarEventKeeper::findStarID) and puts the declarer's OBJS index in the
    star's arg7 (-2: a hundred coins). The engine (`star_wait`, `star_pos`) hides the star (or shows it inside its
    cage) until the declarer is done, then plays the appear demo: 300 up, an arc to its place, taken from frame 210
    (no demo camera). Declarers: FlipPanelObserver, CrystalCageL (2 spins 20 frames apart), BreakableCage(Rotate / L)
    with a star inside (ponytail: a spin breaks them), 100 coins (HeavensDoor 2);
  - items taken on touch: PowerStar (counted, spins), 1-up / life-up mushrooms, QuestionCoin, Yellow / BlueChip
    (their ChipGroup turns SW_A on when complete); ItemBlocks (Timer / Splash Coin / Piece blocks, ItemBlockSwitch)
    hit from below give all their items at once;
  - EarthenPipe pairs (arg3), instant warp and the partner's exit jump; hidden pipes (arg2 1 / 2) rise when used;
  - stage switches: per-zone (< 1000) and global ids, appear switches hide / show rows (instances, coins, star pieces,
    launch stars), SW_DEAD on kills, Coin SW_B kills; logic rows TimerSwitch, SwitchSynchronizerReverse,
    GroupSwitchWatcher (`out/switch_census.json`: which classes use which switch); PunchBox / CrystalCage SW_A,
    Kuribo appear / dead;
  - blending: each VUMD group carries its material's blend (MAT3 blend mode: opaque / blended / additive, z write,
    material alpha); blended groups get their own GS state and are drawn after the opaque pass, farthest instance
    first. `NO_DRAW` is down to SphereAir (its glow is a TEV rim effect);
  - materials: the converter evaluates each material's TEV stages (`tools/tex.py` `tev`, `bake`) and bakes them into
    its texture; untextured groups take the TEV's constant colour. ponytail: no lighting (RAS = material colour),
    every stage at the base texture's UVs; near-white results fall back to the plain texture (Coin);
  - video: 640 x 224 buffers shown in FRAME mode (each field reads every line; layout and projection in 448-line
    units): the 448-line FIELD setup bobbed one line per frame in PCSX2 (each buffer always on the same field). Frees
    ~1.7 MB of GS memory (two colour buffers + z at half height) for the texture cache; `vram_need.py`'s 720 KB budget
    can grow;
  - mipmaps: PSMT4 textures carry up to 3 levels (box-filtered; one 16-colour palette quantized from the base and
    its mips, level k weighted 2^k, so the mips keep in-between tones: `tex.to_ps2`; confirmed by the user), the GS picks
    them by depth: K per texture from its texel density (`slice.lod_k`) plus `LOD_BIAS` (2 levels: surfaces seen
    edge-on), trilinear; rotating discs in BattleShip shimmer about half as much. 136 / 136 fit the 2416 KB cache;
  - particle effects (`tools/jpa.py`, `engine/src/fx.c`): a lean JParticle port (emitters, volumes, velocities,
    gravity fields, scale / alpha curves, colour keys; TEV colour combine and ETX1 second texture baked into 32 px
    textures, billboards via `render_sprites`) for coin / star piece / chip gets, box / cage breaks, mine explosions,
    enemy deaths, and the lights of star pieces, power stars, launch stars, ? coins and chips (`FX` list, PTCL in the
    resident pack); host test `test_fx`;
  - static models leave out shapes on joints scaled to 0 at rest (`slice.hidden_joints`), and `Name#BCK` extra
    models take a BCK's last-frame visibility: FlipPanel shows "?", "!" once turned, End when its group is done
    (its three faces overlapped: the mosaic the user saw); textures take their real GS block footprint (page
    swizzle: a 128 x 32 PSMT4 spans 12 blocks, not 8); baked TEV stages on other coordinates than the base (env
    maps, sparkles) use their texture's mean colour; one LOD K per texture over every group using it;
  - static models are posed: each vertex goes through its DRW1 draw matrix at the bind pose (Maya scale
    compensation in `skin.world`); rigid shapes keep joint-local positions, so 553 models drew their parts at the
    origin (LavaGeyser's rings in one disc). Those models skip simplification (it runs before posing);
  - KCL byte-swap (`kcl_to_le`) fixed: a prism list's first u16 (never read) can be the low half of an octree
    word, and lists overlap; 605 of the 1016 KCLs had corrupt words or lists (AssemblyBlockPartsB crashed the octree walk);
  - lighting: lit materials (colour channel 0 lighting on: WoodBox, Kuribo...) get smooth per-vertex shading from
    their NRM normals (`shade`, half-Lambert, one fixed light in model space), unlit ones none; planets keep the
    vertex colours Nintendo baked (unlit, CLR0);
  - skies (Sky kind and VROrbit / VRDarkSpace / VRSandwichSun) drawn first at the camera, then `render_clear_depth`;
    projected sky textures get spherical UVs (`SKY_ARCS`);
  - music: `tools/music.py` (AST -> `out/music/*.pcm`), streamed through audsrv (`engine/src/audio.c`), looping;
    per scenario: `python tools/music.py --table data/fs/files engine/src/music_tab.h` ports Petari's stage BGM
    (AudStageBgmWrap: per stage, per scenario group, comets) for 132 scenarios / 31 streams, `music.py data/fs/files
    out/music` converts those (~300 MB); sequenced BGMs (LibraryRoom...) and the disc build fall back / stay silent;
  - Mario: slopes as in Petari (confirmed by the user), hip drop, life 3 (6 after a life-up), a coin gives one back,
    lives 4, a miss (0 life, fell into space, black hole) costs one and restarts at the start; HUD LIFE / STARS / LIVES.
- Every other placed class with a model is drawn and collided as a static instance.
- Good Egg fidelity rewrite, part 1 (2026-10-12; improvised code redone after Petari, first tested together):
  - walker kit (`w_*`: Spine nerve stepping, Binder sphere, turnVecToVecCosOnPlane, sight fan, isFallNextMove by
    stepped spheres, WalkerState Wander / FindPlayer / Chase / Stagger, Mario's offence by his sensor cylinder
    `mario_offence` / `mario_touch`, MR::startAction with the clip's own loop mode: `anim_start`, `act_rate`);
    Kuribo, KuriboMini, Takobo (SpinHitController), Karikari (KarikariDirector, clinging at Mario's joints),
    PackunPetit (its blown head), Butterfly ported literally; star piece shots, coconuts, rocks, killer explosions
    reach them through `walker_blow`; `scene_stop` (MR::stopScene);
  - launched star pieces (`launch_pieces` / `drop_pieces`: StarPiece::launch / exeFall; 256 extra slots reused);
  - Rock / RockCreator / WanwanRolling (nerves, rail point arg0..2: PATH records now carry arg1 / arg2), break models;
  - DinoPackunTail physics (nodes, keep distance / bend / to the clip, locks), 8 star pieces per battle, stop scenes;
  - OtaKingMagma (its clips at the ripple steps) and the four OtaKingLongFoot; hits x 8 star pieces;
  - HomingKiller roll / up / chase height / own effects / explosion on walkers; Birikyu group stop and face;
    CocoNut water and effects; NeedlePlant Shake and break; PunchingKinoko's Ball joint; BlackHole SW_A and inhaling;
    ElectricRail SW_A; CollapsePlane Vanish; WoodBox / CrystalCage break models and leftovers (`wrecks`, VIS frames);
    BenefitItem turn / appear-ground / escape; EarthenPipe bound sequence (`pipe_bind`); FlipPanel clips;
  - tryStartAllAnim: placed classes whose archive holds `<archive>.bck` are drawn skinned playing it (`AUTO_SKINNED`);
  - effects added to `tools/jpa.py` FX (fx_tab.h regenerated): every pack needs a repack.
- Good Egg fidelity rewrite, part 2 (2026-10-12): Mario's movement after Petari (`m_*` in game.c): every constant from
  gMarioConstDefault (`tools/mario_const.py vendor/Petari engine/src/mario_const.h`, struct MC with Petari's names);
  inputStick (x 1.5, angle snap), mainMove (standing turn over 10 degrees, turn speeds by walk speed, weak turn,
  U-turn arc, turn ready / ターンブレーキ, stick margins, wall push), decideWalkSpeed / updateWalkSpeed / decideInertia
  (sSpeedTable / sWalkTargetTable, slow start, start spin), decideWalkAnimation (基本 blend: heaviest of WalkSoft /
  Walk / Run / Wait, its speed from the foot steps, RunEnd brake, DamageWait), squat walk; tryJump (1st / 2nd / 3rd,
  turn, long, back), tryDrop (mDropWaitTime grace), procJump (mGravityJumping x mGravityRatioA 0.5 while A is held or
  falling: a single jump now reaches ~270, airborne ~49 frames), doAirWalk, the spin jump (mSpinJumpGravity, 24
  frames) and 空パンチ, MarioMagic's ground spin, jumpToHipDrop / procHipDrop, MarioWall (stick, slide, kick with the
  triangle-jump mirror), doLanding (run on, hard landing, landing clips); interpolation frames from marioAnimeTable.
  Tested: EggStar 1-4 `route` (all four stars), `hip` (Factory 1), `walker`, `bench` on EggStar packs.
  ponytail gaps: our collision for the Binder (no ceiling, height by probe), no 2D / skate / ice / sand / slider /
  side step / slip up / cliff hold, the standing turn snaps (no drawn ease), one clip of each blend.
  Launch stars: SpinDriver's ShootStart dip (200 under it along its up, (2 (p - 0.5))^4 over 20 frames); every release
  is endBindAndSpinDriverJump = tryForcePowerJump (kind 13, gravity mGravityJumping[9] x 1, no air walk, no drop cap
  if kicked down, walls leave the vector). SuperSpinDriver's operate ring never moves Mario (_17D is never set).

## How to run

| What | Command (from Windows, `MSYS_NO_PATHCONV=1` in Git Bash) |
|---|---|
| Convert one scenario (embedded blob) | `python tools/slice.py data/fs/files HeavensDoorGalaxy 2 out/slice/hd2.bin` |
| Convert everything (packs + table, ~5 min) | `python tools/slice_all.py data/fs/files out/packs 6` then `python tools/vram_need.py out/packs` |
| Build, embedded Gateway 2 | `wsl.exe -e bash /mnt/d/smg-ps2/engine/build.sh [bench]` → `engine/slice[-bench].elf` |
| Build from packs | `wsl.exe -e bash /mnt/d/smg-ps2/engine/build.sh MODE out/slice/hd2.bin Galaxy/n` → `out/slice-packs[-MODE].elf` (run from `out/`: `host:packs/`) |
| Modes | `plain`, `bench`, `slope`, `zone` (first SuperSpinDriver at frame 120), `box` (FlipPanelEx 1: the coin pops and is taken), `collapse`, `hazard` (EggStar 1: third NeedlePlant prick is a miss; BattleShip 2: mine, electric rail, black hole; Factory 1: FireBar), `item` (BattleShip 2; CosmosGarden 1: a QuestionCoin's dead switch brings star pieces), `spin` (BattleShip 2, CannonFleet 1), `spingate` (Square every 200 frames, Mario's spin logged: PeachCastleGarden 1 none; with XF=-DSPINGATE_TEST the `gateway` test goes to Rosetta's spin demo at once: none until InformationObserverSpin's A, then spins; a direct boot elsewhere takes スピン権利 as passed), `pipe` (BattleShip 2), `hip` (Factory 1), `flip` (FlipPanelEx 1: 18 panels, the group completes, its power star comes out and is taken), `cage` (CosmosGarden 3, SandClock 1: two spins at the CrystalCageL, then its star), `restart` (BattleShip 2: a miss after each of two RestartCubes), `spot` (BattleShip 1: cages whose dead switch bursts a StarPieceSpot), `cannon` (CocoonEx 1: Mario in a launcher's line of fire), `shoot` (StarDust 1: ShootingStar bursts), `plant` (EggStar 1: Mario through every member of the plant groups with items), `steam` (IceVolcano 2: Mario in a LavaSteam vent), `geyser` (IceVolcano 2: Mario in a LavaGeyser column), `assembly` (StarDust 1: Mario over 20 AssemblyBlock places), `jumpstand` (Factory 1: dropped on a JumpStand, then in a hip drop), `tornado` (SandClock 1: Mario put in a TwisterSan, a spin 60 frames after it holds him: TornadoMario Start, Loop, End logged; needs resident.bin with MarioTornado), a plain build with XF=-DHOLE_TEST (BattleShip 2: Mario put in the first black hole once free: its inhale demo, the miss at step 60), `warppod` (AstroGalaxy 2: into a visible WarpPod twice, made active: ポッドワープ開始, hidden in flight, ポッドワープ終了; HeavensDoor 2: an invisible one), `tsuki` (IceVolcano 1: Mario on a Tsukidashikun), `kiraira` (OceanPhantomCave 1: Mario into a Kiraira every second), `takobo` (EggStar 1: a Takobo punches, a stomp, a spin), `meteor` (FloaterOtaKing 1: Mario under a MeteorStrike; the test shows them without their boss switch; `TEST_SHOWN` in game.c), `killer` (BattleShip 1: Mario 1500 in front of a HomingKiller), `mkoopa` (Factory 1: a MechanicKoopaMini fires, a stomp, a hip drop), `karikari` (EggStar 1: Karikari cling, bite, a hip drop throws them off), `flow` (CocoonEx 1: Mario takes moving StarPieceFlow pieces), `cursor` (CocoonEx 1: the pointer sweeps the screen taking star pieces), `gcap` (StarDust 1: R2 on a GCaptureTarget pulls Mario, then he floats and falls), `shoot2` (EggStar 1: a star piece shot stuns a Takobo, a stomp), `tspot` (BattleShip 2: shots open TreasureSpots), `kmini` (BattleShip 1: KuriboMini stomped, spun), `kick` (EggStar 1: a staggering Kuribo kicked), `npc` with XF=-DKINO_TEST (HoneyBeeKingdom 1: a Kinopio trampled, spun), `karon` (SandClock 1: a Karon broken and back), `prom` (HellProminence 1: Mario on a LavaProminence's rail), `stone` (CubeBubbleExLv1 1: spins break SmallStone rings), `teresa` (Phantom 1), `beeflower` (HoneyBeeKingdom 1), `butterfly` (HeavensDoor 2), `ticorail` (Astro 1), `jbranch` (OceanPhantomCave 1), `giver` (ReverseKingdom 1 / HoneyBeeKingdom 1), `biri` (BattleShip 2), `punch` (EggStar 1), `coco` (OceanPhantomCave 1), `cocoon` (CocoonEx 1), `fluff` (CosmosGarden 1), `waterplant` (OceanRing 1), `stink` (KoopaJrShipLv1 1), `unizo` (OceanRing 1), `note` (EggStar 1), `key` (Phantom 1), `poihana` (HeavenlyBeach 1), `jet` (OceanRing 1), `screw` (Factory 1), `candle` (Phantom 1), `fountain` (HoneyBeeKingdom 1), `fire` (OceanPhantomCave 1), `bee` (HoneyBeeKingdom 1), `stray` (Factory 2), `swim` (HeavenlyBeach 1 / FishTunnel 1: 300 under a water surface, floats up and stays), `bubble` (HeavenlyBeach 1: Mario over an AirBubbleGenerator), `dino` (EggStar 1: the tail ball punched four times, the star taken), `fat` (EggStar 2: Mario before the TicoFat pointing with L1 held: 100 gifts, its fly, planet D and the pink SuperSpinDriver), `ota` (EggStar 3: Mario on its bath's rim stepping into returned coconuts, rallies of 1 / 2 / 3, the star taken), `purple` (EggStar 5: 100 purple coins, then the 100-coin star), `walker` (EggStar 1: Mario by a Kuribo, Takobo, Karikari, Butterfly), `kgun` (EggStar 3: Mario held at a KillerGunnerSingle's shell: hit every 278 frames), `ibubble` (EggStar 3: Mario off, then into the ItemBubbles: they burst), `orock` (EggStar 3: Mario 700 before each OtaRock spinning its coconuts back: down, its TakoBarrelA breaks), `rock` (EggStar 1: every RockCreator out from the start, Mario held 3000 over the first till 1800, then let go; prints the farthest a rolling rock gets from its rail, `rock test end: ... ok` under 1500; EggStar 2 rock 349 spawns 140 over its egg planet, deeper than the KCL thickness, and sinks into it, HoneyBeeKingdom 1 rails run high over flat floors: both over 1500, unrelated), `hhp` (EggStar 1: Mario 650 before the HammerHeadPackun is hit (Hit, Crow), a spin in its Rest (Damage), a trample: down; its Plant grows), `slip` (EggStar 1: Mario left still on a Slip floor of DiskGarden slides down it), `pullback` (HeavensDoor 1: after the opening's talks Mario dropped into the planet's pit over its PullBackCylinder: MarioRecovery carries him out, `recovery: done`; needs the repacked scene.bin), `crater` (HeavensDoor 1: Mario dropped over the planet's invisible WarpPod: 惑星貫通 straight through its tunnel, power-jumped out of the other mouth onto the surface), `talk` (EggStar 1: before the first SignBoard, then the first Tico: A opens their talk, A turns its pages), `invinc` (EggStar 3: the rainbow star taken, a walker blown at a touch, a hit for nothing, 1200 frames), `replica` (EggStar 2: Mario on a CoinReplica takes it only once its SW_A is on), `follow` (EggStar 2: a StarPieceFollowGroup's SW_A on: its pieces ring Mario, he takes some, it ends at 400 + 120), `seesaw` (EggStar 3: Mario dropped on a PhantomShipHandle's side turns it; the hip drop half misses its spokes, unverified), `petari` (EggStar 1: a Petari comes out and surfaces, a spin swoons it, a trample smashes it: star pieces), `vine` (EggStar 1: the Plant's appear switch on, it grows, Mario jumps into it, spins up it and jumps off its top), `route` (EggStar 1-4 played through from the start: launch stars toward the goal; a hidden one's switch writer (chip group, cage, CocoSambo) done first, walked to within its zone; then the boss / TicoFat and the star: all four get their star), `story` (AstroGalaxy/1: a fresh file moved to AstroDome/1 plays ドームレクチャー１, X held every second turns the Butler's pages), `report` (EggStarGalaxy/1: a faked EggStar star 2: the star return demo, the result, バトラー報告), `spiece` (EggStarGalaxy/1: a faked EggStar star 1 with the dome lecture heard: the star return, the result, the save, the Butler's star piece lecture with five lock-on shots), `newfile` (FileSelect/1: the card's files; XF=-DNEWFILE_SEED: file 1 seeded with a grand star, still loaded as after a quit, saved; then file 2 new, its icon, Start: `gamedata: file 2 loaded: 0 stars`, PeachCastleGardenGalaxy/1; XF=-DNEWFILE_SLOT=0: file 1 resumed, AstroGalaxy/1; writes the card: back it up), `opening` (FileSelect/1: the title
test's new file, then the garden's opening: A at each picture book page and at Peach's letter, `opening test f N: nerve
K` for each PrologueDirector nerve (1 Wait .. 9 GameStart, 0 dead once the player has control)); `killer` also freezes a bullet with R2 |
| Host tests | `wsl.exe -e bash /mnt/d/smg-ps2/engine/test/run.sh` |
| Sound packs (after adding SE names to game.c) | per scenario: `for n in 1 2 3 4 5 6; do python tools/sound.py --pack data/fs/files out/packs/EggStarGalaxy/$n/sound.bin engine/src/se_ids.h 16000 --scene out/packs/EggStarGalaxy/$n/scene.bin engine/src/game.c; done` (SYSTEM / PLAYER sounds always, the rest when a placed class may play them (sfxcut's index), Mario's table entries game.c plays; caps scaled to fit 1.85 MB; waves cached in out/sound_cache); the shared fallback without `--scene` to out/packs/sound.bin; also writes engine/src/se_ids.h and mario_snd.h; one SE to WAV: `python tools/sound.py data/fs/files SE_SY_COIN` -> out/sound |
| Coverage (task 5.3) | `build.sh cover out/slice/hd2.bin BattleShipGalaxy/2` then `tools/coverage.ps1` → `out/coverage.csv` (one ELF, the scenario through `out/boot.txt`; ~1 min each); `python tools/class_coverage.py` → `out/class_coverage.md` (behaviour / static / missing placements) |
| Disc image | `build.sh MODE out/slice/hd2.bin Galaxy/n disc` (→ `out/disc/SLICE.ELF`) then `python tools/disc.py` → `out/smg-ps2.iso` (819 MB, all 136 scenarios' packs); the full ISO does not read in PCSX2 (a DVD: see "Disc build in PCSX2"), a CD-sized one does: `tools/run_quiet.ps1 -Iso test.iso [-Elf disc ELF]`; a boot menu lists every scenario (D-pad, X; the build's scenario starts after 10 s) |
| PCSX2 in the background | `tools/run_quiet.ps1 -Elf <elf> -Wait <s>`, `tools/snapbg.ps1 <png>`, log `Documents/PCSX2/logs/emulog.txt` |

Patch scripts go through files (Write), not bash heredocs, because of apostrophes. In Python-generated C, write `\n` as `chr(92) + "n"`.
The OBJS row format (`ROW` in `tools/slice.py`, `Row` in `engine/src/blob.h`) changed to 92 B (switches): any change
there needs the embedded blob and every pack rebuilt.
- Texture layers (feat/multitex, 2026-11-01): 2295 of 7780 materials sample textures on two or more coordinates;
  they were baked with the extra ones at their mean colour (but tex.env_layer's additive env maps, 927). By how the
  extra layer enters the TEV (scratch classifier): environment map added 1125 (909 env_layer), environment map as a
  lerp factor 216 (L(C0, C1, env): the Observatory's metals), second UV set added 102 / multiplied 85 / other 105
  (Good Egg's egg planets x EggHigh, OtaKing's bath, the skies' galaxy / star layers, glows), Mario-style alpha terms
  read with the lighting 109 (left), env map multiplied 59 / other 100, projections ~150 (IndDummy screen copies
  left), unused 79. Now tex.layers fits each extra coordinate (the TEV at 0, 0.5 and 1 over the base's texels) to an
  added / subtracted, multiplied (Cd x As) or alpha-lerped pass; slice.model_groups draws it as a group over the same
  triangles (its UVs through its texture matrix and BTK, VU1Env normals or Projmap), the base baked at its level;
  render.c blends 6 (Cd x As, no alpha test) / 7 (Cd - Cs). Over a VU1Strip base a pass shares its strips (VUMD fmt
  byte 6: per batch only its UVs or normals; slice.strip_batches extra, render.c build_chain_pass). Coordinates made as
  the base's are baked texel for texel (tex.texgen_key). Offline over ObjectData: 1839 of the 2295 draw their layers
  (927 env_layer + 912 new: 609 added, 30 subtracted, 146 multiplied, 187 lerped), 456 stay at the mean.
  Cost, Good Egg bench: EE 15.90 ms either way; VU1 timed (vu1Instant off) 21.80 -> 22.14 ms (44.2 -> 43.6 fps);
  texture uploads 179 -> 183, none without room; vram_need +100-160 KB a scenario. Packs: EggStar 1 whole 11.74 ->
  12.00 MB, EggStar 3 stream 5.12 -> 5.32, HeavensDoor 1 stream 6.56 -> 7.28, garden 3.62 -> 3.71. slice_all tries
  every layer, then the larger ones only (LAYER_STEPS), at ratios down to LAYER_RATIO 0.7, then none (and fits are
  counted in whole sectors, as zone_fit). The Observatory (AstroGalaxy, TridentZone, room 7.71 MB) fits no layers
  even at 0.7 and stays as before (now at ratio 0.9 for scenario 1): next, passes over lit (indexed) bases sharing
  their vertices too, smaller pass textures, or a larger PACK_ROOM (the disc ELF leaves 5.8 MB more). Its floor rings
  (blue inside gold, where a black hole was drawn) come from the same-texgen baking. Seen in PCSX2: the
  skies' star fields (garden, Good Egg, Gateway), Good Egg's asteroids and egg planets. route EggStar 1 star at
  f 3781. ponytail: a coloured layer multiplied / lerped by its grey; a pass takes its base's vertex colours; the
  base's alpha cut-outs do not mask its passes. **Release: full repack** (slice_all.py, then zone_fit / vram_need);
  the engine reads old packs as before, new packs need this engine.
- The new game's opening (feat/prologue, 2026-11-01): StorySequenceExecutor's cDemoPrologue (step 8) on a new file
  (overwriteGalaxyNameAfterLoading) starts PrologueDirector (game.c pro_*, its nerves and constants as Petari):
  ProloguePictureBook ("PrologueDemo") and PrologueLetter ("PeachLetterMini") in menu.c from prologue.bin (tools/lyt.py
  PROLOGUE, main.c loads it in PeachCastleGardenGalaxy), the scenery DemoLetter and the dummy DemoPeachCastleGate
  (slice.py: PrologueDirector in LOGIC, its EXTRA models, the dummy skinned, both canms as "prologue/<name>"), Mario
  at the dummy's MarioPosition joint playing DemoPeachCastleGate, STM_PROLOGUE_01 / 02, the wipes and the cinema frame.
  Every scene now starts on the start's camera (CameraDirector startStartPosCamera at init; ended when the player
  moves with the game camera current over 30 frames): the garden after the opening looks as on the Wii.
  To rerun: lyt.py (prologue.bin), slice_all.py PeachCastleGardenGalaxy, its sound.bin (SE_SV_PEACH_OPENING_LETTER,
  SE_DM_ARRIVE_CASTLE_STAR). Also: the HUD hides in programmable demos too (startDemoSystem). ponytail: submitLevelSE / permitLevelSE; DemoPeachCastleGate's Dark_v_x vignette left out
  and its GateLight's edges solid (VU1 batches keep no vertex alpha: slice.py DROP_MATERIALS).
- Rosalina's storybook, rest (fix/story-rosetta, 2026-11-04): her model was drawn as "the screen through a tint"
  (blend 3, no texture): slice.py took every material sampling IndDummy for CrystalCage's refraction, but Rosetta's
  IndDummy stage is lerp(TEXC, CPREV, A1) with C1's alpha 1 (erase.brk fades her through it): tex.samples_named now
  leaves such a stage out (only Rosetta and RosettaReading change: the dome's Rosetta was invisible too). Also
  ANIM_MAX_DRW 160 -> 224 (RosettaReading 219 draw matrices; Koopa 197, OtaRock 170) and ANIM_MAX_JOINTS 48 -> 72
  (Koopa 70, Rosetta 49): arena +~380 KB. RosettaChair at the sheet's PosName during the demo with its collision off,
  RosettaReading / TicoReading dead until the demo, RosettaReading killed at its end, TicoReading's ColorChange by arg0
  (slice.py BRK_ARG) and random start frame, overlayWithPreviousScreen (render_cover: the next n frames not flipped;
  also GrandStarReturnDemoStarter's 2), lyt text boxes' horizontal position (setTextBoxHorizontalPosition*, lines
  aligned as nw4r: the book's last text centred). RosettaPictureBook (the table's book: A, ロゼッタ絵本デモ, the
  PictureBookLayout's contents mode: Open, ContentsSelect, PictureBookCloseButton, Close). Test: `library` (with
  XF=-DRPB_ONLY=1 only the table's book: contents, chapter 1, B on its title page). (Circle wipes: feat/wipe-circle.)
- Observatory / Gateway leftovers of #143 (feat/astro-mapobj, 2026-11-05): AstroOverlookObj (the HUD off while Mario
  is in an AstroOverlookAreaCylinder: slice.py LOGIC keeps both rows; plain build XF=-DOVERLOOK_TEST AstroGalaxy/1),
  AstroRotateStepA / B / AstroDecoratePartsA turn only once revived (isAlreadyRevival by
  getNumGrandStarForRevival) with their engine level SEs, RunawayTico Guide0's TICO_WAIT / FLOAT_DEMO / zoom-out SEs
  and BGM_MEET_TICO_ZOOM_OUT, HeavensDoorDemoObj's Vanish (cage Break, PlanetPartsA's BGM, kill at Move's end) and
  the cage's ミニ太陽消失 shake / rumble, PlanetPartsA's SUN_WORK. SCENE_MAX_TEX 1088 -> 1280: slice_all now gives
  AstroGalaxy layer passes (1121 textures; the old limit made its zone fail to load). Not seen: ミニ太陽消失 (only
  after scenario 1's opening demo, not reached by a test). ponytail: AstroMapObj's Dead / Alive / Revival / Open
  looks (a second model per object does not fit the Observatory's pack), name plates, AstroCountDownPlate's digits.

- KuriboChief (feat/172-kuribochief, 2026-11-04): Enemy/KuriboChief.cpp as walker kind WALK_KCHIEF (its params,
  sensors at its joints, Stagger 240 / kick from 70, BlowDown / BlowDownLand, the kick by walking into it, the star
  piece scale reaction: AnimScaleController asc_*), KeySwitch.cpp's owner-made key (okeys: カギ出現 40 frames, Appear
  bounce, Wait; slice.py KeySwitchOwned = the KeySwitch archive skinned for Rotation), ExterminationChecker.cpp's
  ExterminationKuriboKeySwitch (exts: its zone's ChildKuribo, the key 30 frames after the last is down; now LOGIC, no
  longer drawn as a Kuribo), ChildKuribo (Kuribo with no item, MODEL_ARC / ANIM_ARC Kuribo) and the 全滅用クリボー stomp
  combo (m_combo: SE_SY_TRAMPLE_COMBO port 11, a 1-up from the 8th). Walker kit: ws_find takes mJumpStartStep, ws_stagger
  mStaggerTime / mRotateRateDegree. Test `kchief` (HeavensDoorGalaxy/1, XF=-DPACKS_OVERLAY=wt-audit; -DKCHIEF_KICK the
  kick): the opening demo ended at once, the camera on the chief: it finds and chases Mario (hurt), a spin staggers it,
  a second blows it down: killed, its key bounces out and is taken; the ChildKuribo stomped, the checker's key taken.
  ponytail: BindStarPointer (2P pointer), move limit collision, the camera register vector, the マリオ連続踏み counter,
  OneUpBoard, ExterminationCheckerKuribo (the power star kind), tryAvoid. The chief waits until its ground's collision is
  in (a zone streamed low has none; walkers' zone_kcl gate let it fall through). Repack: HeavensDoorGalaxy (slice.py).

- BegomanBaby (feat/begoman, 2026-11-04): BegomanBaby.cpp in begospike_update (`baby`): its values, sounds, Trample,
  Blow to its death with 1 / 3 star pieces, the rebound between Babies. Test `begoman` with XF=-DBEGO_BABY
  (BattleShipGalaxy/1): it keeps its distance / pursues / turns, a trample makes it Trample (Mario bounces). Left: its
  launches (BegomanBabyLauncher, BossBegoman). Repack: none (BegomanBaby already skinned).
- Mario's offence cylinder (fix/mario-offence-spine, 2026-11-04): mario_touch / mario_offence / mario_kick measure from
  _2A0 (m_center: 60 up, 40 squatting; Spine1 hanging) with cylinderPushCheck's two halves (down along _4C4, then up
  along _4B8), so low sensors (BegomanBaby's body 20 up) are spun. `begoman` XF=-DBEGO_BABY: the spin blows three
  Babies; route EggStar 1 star f 4135.
- Walkers' ground gate (fix/walker-ground-gate, 2026-11-04): w_zone_ground: a walker runs once its zone is full (not
  low: a low zone's base-pack pieces gave zone_kcl without its planets) and has collision; KuriboChief's own kcl_query
  guard dropped. kchief (HeavensDoor 1) lands and is spun; route EggStar 1 star f 4135.

- BossBegoman (feat/191-boss-begoman, 2026-11-05): BattleShipGalaxy 3 / 4's ElectricUfoZone boss after Petari
  (game.c bbego_update, walker kind WALK_BBEGO, its 23 nerves; BossBegomanHead's 8 as hd_*): PreDemoWait, the
  ボスベーゴマン登場 demo (FirstContactDemo, the "OpeningDemo" anim camera, stopStageBGM(60)), Ready (MBGM_BOSS_01_A,
  Recover), the head's switch (trample: OnWeak 420 with its alarms; spin while weak: Blow into an electric rail:
  ElectricDeath, star pieces 8 / 16, JumpToInitPos), its followers (5 Kuribo slots after its own, `host`: 3
  BegomanBaby, 2 BegomanSpike from its last life, launched with BG_LAUNCH), the power star at its place. Test:
  `begoman` build with XF="-DBBEGO_TEST", BattleShipGalaxy/3: demo, 3 electric hits, dead, `power star 1 got`.
  Packs: slice.py EXTRA BossBegoman (its head, the followers' models), SKINNED_OBJ BossBegomanHead, declare_stars
  BossBegoman. ponytail: the head's BRKs, ROT_NEEDLE's volume, overlayWithPreviousScreen, the boss's
  sendMsgEnemyAttack to walkers other than Begomans.
- TripodBoss (feat/246-tripod-boss, 2026-11-05): Megaleg after Petari in engine/src/tripod_boss.inc (#included by game.c,
  tb_*): TripodBoss's nerves, its 22 bones (body + per leg IKJoint root / middle / end and their separated axes),
  TripodBossLeg's nerves (Up, MoveToLandingPos, StampSign, Landing on the MovableArea sphere, LeaveOut under a pressed
  Mario), body weighting, step points / sequences / TripodBossStepStartAreas, every part on bone * inverse(its
  TripodBossBaseJointPosition) (FixParts, RotateParts, Core, Shell, the KillerGenerater singles), the followed gravities
  (records moved each frame, gravity_reset) and switch cubes (area_inside takes Mario back to their design place:
  tb_unfollow) by slice.py's new FOLW chunk (Obj_ID), hidden until SW_A / near (the low model far off), the 開始 demo
  (StartDemo BCK on TripodBoss.bdl's Body / legs joints, its CANM, siren, MBGM_BOSS_02_A), the KillerGenerater(Circle)
  cannons with their HomingKillers, shell / core / guard wall (ダメージ demo, 2ndDemo camera, star pieces, 02_B), the 破壊
  demo (EndDemo, BreakDown, Explosion), the grand star (GrandStar now an ITEM_STAR, declared). Test: plain build,
  XF="-DTB_TEST", TriLegLv1Galaxy/1 (D:/smg-ps2-wt/audit-tb.sh): seen the opening demo (740 frames), the steps of
  sequence 2 / 0, the body with its cage shell, Mario on its top.
  The rest of the fight (#285, 2026-11-05): the killers chase at any angle (initWithoutIter keeps cChaseStartAngle
  360; it was 180), GoToTarget on the shell / core sensors, the guard wall parts' collision per part (the KCL's band
  r 739..800, y 0..440, +-22.5 degrees: requestBreak of the part hit, Mario pushed out), the core broken by a killer on
  its collision, the parts placed again after a rebind (tb_rebind_place). Seen in PCSX2 (same test): an under cannon's
  killer breaks the shell, the damage demo, the guard wall up, a wall part broken, a killer through the gap into the
  core, PainDemo / BreakDown / Explosion, the grand star's appear demo and `power star 1 got`. The grand star's appear
  demo used to hang (the demo moved only the "GrandStar" class; update_items is the "PowerStar" one: dx_cls_moves
  maps a GrandStar to PowerStar, every galaxy's grand stars). Test only: the upper cannons' killers dive round the
  body on its gravities (segment g40, prio 1006, Distant 2150) and hit its side, so the test sets one chasing over the
  top through a gap. ponytail: TripodBossBreakMovement, CameraTripodBoss*, leg shadows, DummyDisplayModel,
  KinokoOneUp, cannon clips, the BreakDown camera (shows the planet close up), the killers' shadow on a cage
  (tripod_boss.inc header).
- Koopa Vs1 (feat/300-koopa-vs1, 2026-11-06): Bowser after Petari in engine/src/koopa.inc (#included by game.c, kp_*):
  Koopa / KoopaFunction / KoopaParts / KoopaSensorCtrl (its 27 sensors at Koopa.bdl's joints), KoopaSequencerVs1,
  KoopaBattleStairsVs1 (registerStair: each KoopaBattleMapStair's mFireAttackStep / target, game.c kss reg / fstep / ac;
  the stairs stop in demos but the requested ones), KoopaBattleMain with its ActorStateKeeper (a nerve change kills the
  old state) and the states Guard / AttackHipDrop / AttackShockWave / AttackFireShort / DamageEscape / JumpAway,
  KoopaSubSequenceBattle, KoopaDemoJumpToPlanet / PowerUp, KoopaFireStairs / FireShort / ShockWave / PlanetShadow,
  KoopaSwitchKeeper / PowerUpSwitch (LOGIC rows), KoopaBattleMapPlanet with its damage / coin / plain plates (insts made
  in game_rebind_: kp_insts), the sheet demos with the Koopa clip and its CANM (koopa/<clip>), the actor cameras
  (クッパ大王（ＶＳ１）), the grand star at デモ中心. Test: plain build XF="-DKP_TEST", KoopaBattleVs1Galaxy/1
  (D:/smg-ps2-wt/koopa-b.sh / koopa-r.sh): SW_APPEAR, the stairs demo and battle (the climb's switches 21 / 22 set by the
  test), its SW_A, クッパＶｓ１本戦開始, the jump to the planet, three levels (hip drop on a damage plate, tail spin, body
  spin) with the power up demos, クッパＶｓ１ダウン, `power star 1 got`. Packs: slice.py (EXTRA KoopaVs1: KOOPA_PARTS and
  the planet / plates, SKINNED_OBJ parts, CANM_ARC koopa, LOGIC keepers, declare_stars, anim_skipped other battles'
  demo clips), jpa.py NAMED MeteorStrike / KoopaPlate*. ponytail: no face control (ActorJointCtrl), no shadows / bloom,
  no screen blur, the plates' / planet's BRKs, the binded collision's sensor is the plate under its feet, anim cameras
  without interpolation, no attacks on other actors, pooled skinned models share one Anim.
  Vs2 (#311): KoopaSequencerVs2, KoopaStateAttackSpin (its AttackSpin sensor), KoopaStateAttackFireLong, the Vs2 planet
  (KoopaBattleMapPlanetVs2: createPlate's 14 plates, _DD off; the grand star plate the second at step 90, as Vs1; #346:
  only Vs3 Lv3 keeps damage plates only). Test: KP_TEST build with
  KoopaBattleVs2Galaxy/1 (koopa-b.sh KoopaBattleVs2Galaxy/1 "" 2): クッパＶｓ２本戦開始, three levels, クッパＶｓ２ダウン,
  `power star 1 got`.
  Vs3 (#324, koopa.inc kq3_* / kb3_* / kr_* / k3_*): KoopaSequencerVs3 (WaitPlayer with KoopaViewSwitchKeeper's
  switches hiding the Lv1 / Lv2 planets and the outer holed sun), KoopaBattleStairsVs3 (stairs registered when the
  stairs battle starts: calcFireAttackStep from クッパ階段戦の砲弾出現, speed 30), クッパＶｓ３本戦開始, the jump,
  KoopaBattleVs3Lv1 (ChaseRoll on a KoopaFigureBall: a spin on ChaseRollFace while it rolls on the ground breaks the
  rock, DamageReverse), KoopaDemoFallToPlanetVs3Lv2, KoopaBattleVs3Lv2 (AttackRoll: a PunchingKinoko's blow on the roll
  ball or in its fire: game.c kp_blow), KoopaDemoFallToPlanetVs3Lv3 (the sun swap at 266 / 267, MBGM_BOSS_KOOPA_FINAL),
  Lv3 / Final in KoopaBattleMain (AttackRoll, its _1C / _1D) on the Lv3 planet's damage plates, クッパＶｓ３ダウン, the grand
  star at the Lv3 planet. Parts: KoopaRock / RockBreak / RollBall, the demo casts Peach / KoopaJr / KoopaJrShip at デモ中心.
  KoopaRestarterVs3 (its appear switch: tryRestartKoopa, Koopa and the casts shown). The Lv3 planet (惑星Ｌｖ３) holds
  the plates; the states' player checks are isPlayerDamaging (dm_damaging, not any damage state). Test: koopa-b.sh
  KoopaBattleVs3Galaxy/1 "" 3 (KP_TEST: the view keeper's appear switch, Mario on the stairs' foot (the boss zone in:
  20 stairs registered), the keeper's appear switch, its SW_A 240 frames into the stairs; Lv1 / Lv2 / Lv3 rolls with
  Mario held 200 over the planet's far side, a side step from fire balls, a face spin in Lv1, a blow in Lv2, then as
  Vs1). Seen 2026-11-07: the whole fight in one run (stairs, Lv1, fall, Lv2 with a PunchingKinoko blow, the fall into
  the sun, Lv3 hip drops on the Lv3 damage plates, tail / body spins, クッパＶｓ３ダウン, `power star 1 got`). Packs:
  slice.py EXTRA KoopaVs3, SKINNED_OBJ the rock / ball / casts. ponytail: the demo meteors, the parts' FixPos, Mario's
  demo clips, the planets' BRKs, the three placed KoopaBattleMapPlanet rows (static).
- BossKameck (feat/kameck, 2026-11-05): Kamella after Petari (game.c bk_*, its sequencer Vs1 / Vs2, BattleDemo,
  StateBattle's 12 nerves, MoveRail, BattlePattarn) in StarDustGalaxy 2's ThrowTutorialZone: dead until SW_A (the
  SwitchCube), カメック登場Vs1 (the DemoBossKameckStart anim camera on BossKameckBattleDemo, MBGM_BOSS_04, Mario
  BattleWait at MarioPosition), three levels on its BossKameckMoveRails with the beam patterns 2 1 / 3 1 / 4 1 3,
  hit only by a JetTurtle (its turtle beams leave KameckTurtles: trample one, take its shell, spin it at her), star
  pieces 8 / 16, the PowerUp demo bringing its two ChildKamecks, ボスカメックダウンLv1 and its power star. Kameck.cpp
  as walker kind WALK_KAMECK (FireBallBeamKameck, ChildKameck), KameckBeam / KameckFireBall / KameckTurtle pools.
  Test: plain build, XF="-DBK_TEST", StarDustGalaxy/2 (D:/smg-ps2-wt/audit-bk.sh). Packs: slice.py (EXTRA BkDemo /
  BossKameckFireBall / Koura, SKINNED_OBJ ChildKameck / BkDemo, CANM_ARC bkdemo, LOGIC BossKameckMoveRail, MODEL_ARC
  ChildKameck, declare_stars), jpa.py NAMED BossKameckBeam / BossKameckFireBall. Vs2 (#298): OceanPhantomCaveGalaxy 1
  (GhostShipCaveZone), BK_TEST: opening demo, BossKameckBarrier up (its model and collision at the boss's placement,
  game.c bk_barrier_inst), four levels, the PowerUp demo, down, the barrier gone, `power star 1 got`; the boss's clips
  by its class (bosskameck2/...; Vs2 played none before), clip keys over 31 chars shorten demobosskameck to dbk
  (slice.py clip_key, bk_act: Start2 / PowerUp2 / Down2 no longer meet Vs1's). Also: a GrandStar's appear demo
  (dx_cls_moves) fixed in #288; Koopa / KoopaJrShip (not ported) leave their grand stars undeclared (out at once).
  ponytail: the barrier's Wait BRK / BTK, no Suso / Cap dynamic joints, no
  shadow, no star pointer bind on Kamecks, NonActive by distance.
- IceMerameraKing (feat/304-meramera-king, 2026-11-06): Baron Brr after Petari in engine/src/ice_meraking.inc
  (#included by game.c, mk_*; walker kind WALK_MERAKING), IceVolcanoGalaxy 1's IceMountainZone: its 17 nerves, its
  ThrowingIce pool (MoguStone.cpp: IceManIce on a ParabolicPath), IceMerameraKingShockWave (its Shock ring, sensors by
  its joints' scales), IceMerameraKingBreak, the メラキンオープニング demo (by the arena's SwitchCubes: BeginDemo's
  throw, 怒りデモ at part 2, 死亡デモ at part 4; its CameraTargetDemoActor through game.c dx_tgt), the pinch BGM
  (AudBgmConductor playPinchEventBgmLevel / stopPinchEventBgmSoon / movement: game.c bgm_pinch*, bsub.id), its two
  ChildIceMeramera (dead until AngryDemo2nd's step 90, killed in the death demo), its power star from its place.
  sound.py --pack now reads the .inc files game.c includes (tripod_boss.inc's SEs were left out). Test: plain build,
  XF=-DMK_TEST, IceVolcanoGalaxy/1: opening demo, three spin storms / spins while it rolls, both angry demos, death
  demo, `power star 1 got`. ponytail: SE_DM_LV_MUTE_BGM's BGM mute, BodyIceOff's particle callback, its BRKs; its
  children are still the improvised Meramera walker (Meramera.cpp, 1765 lines, not ported).
- Meramera (feat/319-meramera, 2026-11-06): Meramera.cpp after Petari in engine/src/meramera.inc (mm_*, walker kind
  WALK_MERAMERA: Meramera, IceMeramera, ChildIceMeramera), replacing the improvised walker: its 18 nerves, keep-height
  over its shadow, chase / dash / turn, the attack sensor (fire / freeze), spin storm Damage -> Runaway (rolling, jumps,
  diving into a fire floor: Sink / Float / Ignition), Down / FlatDown, star piece / fireball / explosion / invincible,
  ReadyRestart (arg2), head effects on its Sin joint, its BTPs. IceMerameraKing's children use it (mk_child_kill: its
  kill). Test: plain XF=-DMM_TEST HellProminenceGalaxy/1 (chase, attack success, spin: Damage, Runaway, Sink, Float,
  Ignition, Chase). ponytail: BindStarPointer, BRK colours, element attack on enemies. MK_TEST (main too): `power star 1 got` at the king's first damage.
- Tamakoro (feat/342-tamakoro, 2026-11-07): Ride/Tamakoro.cpp (TamakoroWithTutorial), TamakoroTutorial.cpp,
  SpherePadController / SphereAccelSensorController and AudTamakoroBgmCtrl in engine/src/tamakoro.inc (tmk_*, tmt_*;
  the talk system owns tk_*): its 20 nerves, binder 150, Bind / Body / Hit sensors, Mario bound (game.c update_mario_:
  tmk_try / tmk_hold, setPlayerBaseMtx from its Mario quat, Land/BallLand.. BCKs and the タマコロ移動 / タマコロしゃがみ
  groups' weights, Spine2 turned by setPlayerUpperRotateY), its enemy trample (mario_offence / mario_trample answer for
  its Body while bound), the enemy attacks Mario takes sent to it (explosion: upset), push off while bound, items
  through its Body (collect), star pieces reflect, the Ring joint upright, the star BVA, its star at BindEnd from its
  place, BGM_TAMAKORO(_2) and back. The tutorial SignBoard (Common_TamakoroTutorial000 / 007, or the placed
  <zone>_SignBoard<id>) with Down/Revival actions. The messages other objects send it are tmk_msg (JumpHole, BallRail,
  SphereRailDash, BallOpener: next PRs). Test: plain XF=-DTMK_TEST TamakoroExLv1Galaxy/1 (the tutorial's talks paged,
  Mario onto the ball, tutorial, BGM_TAMAKORO, rolling, a jump, wall hits, END_BALL_BIND as a BallOpener would: its
  star, `power star 1 got`). ponytail: the left stick is the remote's tilt, the tutorial's raise check passes, no
  PlayerActionGuidance layout, no BGM tempo / track mutes, no ACTMES_BALL_DASH_WALL / GROUND receivers yet (WoodBox,
  SimpleBreakableObj, FallDownBridge, PunchBox), the SignBoard's CSV shadow.
- JumpHole / BallOpener (feat/361-jump-hole, 2026-11-07): MapObj/JumpHole.cpp, BallOpener.cpp and GeometryBindUtil's
  BindCone (bindSpereToCone, updateBindPositionAndVelocity) in tamakoro.inc (ho_*): the ball's Body on their body
  sensor binds it (within 200 of the axis, 160 along it), SetCenter in the cone (400 deep, 200 wide), then JumpHole's
  parabola to its rail's end (SET_UP / SHOOT / END_JUMP_HOLE) or BallOpener's Open (END_BALL_BIND at 45, its SW_A,
  SE_SY_TAMAKORO_GOAL). Their models and collision stay static instances. Test: plain XF="-DTMK_TEST -DTMK_HOLES"
  TamakoroExLv1Galaxy/1 (both JumpHoles launch, the BallOpener opens: `power star 1 got`).
- BallRail / SphereRailDash (feat/367-rails, 2026-11-07): MapObj/BallRail.cpp and SphereRailDash.cpp in tamakoro.inc
  (tmr_*, rows kept by slice.py LOGIC): BallRail's Wait (its sensor at the rail's place nearest Mario), SetUp, Run
  (gravity x arg0 / 1000 along the rail, x arg1 / 1000, at least 6, forward), END_BALL_RAIL; the ball's RideRail
  (Fast) nerves; SphereRailDash's cubic RailMove to arg1's end speed, END_RAIL_DASH and DashRailEnd. m_bind now keeps
  its push-out reactions (b_fix: Binder's fix reaction, without the move it cut); the Tamakoro rebounds on it (the
  dash's launch kept its rise: TamakoroExLv2's dashes chain 54 -> 57 -> 58 -> BallRail 59). Test: plain
  XF="-DTMK_TEST -DTMK_RAILS" TamakoroExLv2Galaxy/1.
- Ball dash receivers (feat/378-ball-dash, 2026-11-07): the jumping Tamakoro's ACTMES_BALL_DASH_WALL / GROUND go to the
  part its wall is on (sendMsgToWallSensor, both): ConcreteBlock (SimpleBreakableObj 0x180: breaks 8 in game.c, its
  ConcreteBlockBreak model's Break and SE_OJ_STRANGEROCK_BREAK_M; SW_A only gates it, SW_B breaks it), WoodBox /
  PunchBox (doHit), FallDownBridge.cpp (tamakoro.inc fdb_*: its fall about Z, quake, END SE, shakes, its collision
  following). Test: plain XF="-DTMK_TEST -DTMK_DASH" TamakoroExLv2Galaxy/1 (blocks broken, the bridge down at 90).
- FallingSmallRock (feat/306-falling-small-rock, 2026-11-06): MapObj/FallingSmallRock.cpp in game.c update_fsrock
  (HellProminenceGalaxy 1 / 4): Wait for SW_A, Move (its FallingSmallRock effect, SE_AT_LV_FALLING_ROCK) until its
  binder (10 at 800 up) touches the map. Rows kept by slice.py LOGIC, its effect by jpa.py NAMED. Test: plain build
  XF=-DFSROCK_TEST HellProminenceGalaxy/1 (SW_A on at frame 300: 13 move, one bound and dead).
- Kingfin / Bonefins (feat/303-kingfin, 2026-11-05): engine/src/skeletal_fish.inc (sf_*: SkeletalFishRailControl,
  SkeletalFishJointCalc, SkeletalFishBaby for SkeletalFishBaby / ChildSkeletalFishBaby rows on the SnakeFish model,
  ExterminationSkeletalFishBaby: TearDrop's 全滅スター出現 star) and skeletal_fish_boss.inc (sfk_* / sfg_*:
  SkeletalFishBoss with its Param.bcsv levels, rails by RailIDLv, 13 rail-bent joints, 16 joint collisions as
  invisible insts (slice.py KCL_PARTS SkeletalFishBoss / SkeletalFishBossHeadA), head sensors, mouth nerves, the
  出現 / パワーアップ / ２ / 死亡 demos on its four canms (CANM_ARC sfb), demo guards, break model, MBGM_BOSS_09_A / B and
  the near / far states, SkeletalFishGuard / GuardHolder). A thrown JetTurtle hits them (sf_jet_hit). Clip keys over 31
  chars shorten skeletalfish to sf (slice.py clip_key, game.c sf_clip). Tests: XF=-DSF_TEST TearDropGalaxy/1, XF=-DSFK_TEST SkullSharkGalaxy/1 (shells
  thrown at the fish by the test): three babies and the checker's star; the whole fight to its star. ponytail: see the two files' headers (BRK colours, shadows, bloom, bird louse,
  columns, 2P pointer, the after-demo programmable camera).
- SubmarineSteam / SubmarineVolcano (feat/307-submarine-steam, 2026-11-06): MapObj/SubmarineSteam.cpp (both names one
  class, the effect group its name) in game.c update_msteam: Steam (SE_OJ_LV_MARINE_STEAM_OUT, _S in SkullSharkGalaxy)
  or WaitForSwitchOn; its strong hit (sphere 120 at 600, cylinder 480, Mario's radius x 0.7 + 20). slice.py LOGIC,
  jpa.py NAMED. Test: plain build XF=-DMSTEAM_TEST SkullSharkGalaxy/1 (both hit Mario). ponytail: group clipping.
- KoopaJrShip (#302, 2026-11-06): Bowser Jr.'s airship after Petari in engine/src/koopajr_ship.inc (#included by
  game.c, kj_* / dkj_*): KoopaJrShip's nerves on its rail, propellers / screws, cannon shells and main shells, its
  HomingKillers, the two Kamecks, 5 JetTurtle hits (Damage / PowerUp / BreakStart / Break), its demo casts (appear,
  turn to the front, Koopa Jr.'s ShipBattle talk as its cast クッパJr: slice.py DEMO_CAST_ALIAS), the burn / move level
  SEs, its power star; KoopaJr on its obj joint; DemoKoopaJrShip (FloaterOtaKingGalaxy arg0 1, TriLegLv1Galaxy arg0
  0: the entry clip and anim camera, the talk, FlyAway). slice.py: SKINNED_OBJ, EXTRA, MODEL_ARC / ANIM_ARC, TALK_NAME,
  declare_stars. Models looked up again and anims rebound in game_rebind_ (kj_models). TicoShop's goods (#318's keep_anim pool) bound again when a
  zone swap moves their model (KoopaJrShipLv1's TLB miss in anim_pose / draw_model_ after BattleLv1Tmp1Zone came in).
  Test: KJ_TEST build with KoopaJrShipLv1Galaxy/1 (Mario to the SW 15 SwitchCube, the switch written after 300
  frames: the cube's area does not write it there, A through the talk, a JetTurtle hit every 300 frames): opening
  demo, the talk, 5 hits, the mid demo, the down demo, `power star 1 got`. DKJ_TEST (FloaterOtaKingGalaxy/1, plain):
  the entry demo by SW 67.

- Dodoryu (feat/301-dodoryu, 2026-11-05): Major Burrows after Petari in engine/src/dodoryu.inc (#included by game.c, dd_*):
  its eight states (Wait, DemoOpening, Lv1, DemoAppear, Lv2, DemoAngry, Lv3 with sDodoryuChaseDataLv3, DemoDown) on their
  own spines, DodoryuSub's MoveStateHolder (Rail / Chase / Detour by the DodoryuClosedCylinder / Escape / JumpOut), the
  MogucchiHill of 50 DodoryuHill pieces (Lead / Wait / Fade, broken by hip drops, tramples, star pieces, spins and its eye
  sensor), DodoryuLeadHill (joints 1-17 turned by _90), DodoryuRabbit (its rail escape, Jump / Return, its talk), the four
  demos' anim cameras (dodoryu/<name>.canm), BGM_PINCH_3, MBGM_BOSS_05_A / B, 8 / 16 star pieces, the after-boss BGM and
  its power star. Test: plain build, XF="-DDD_TEST", CosmosGardenGalaxy/2. Packs: slice.py SKINNED_OBJ Dodoryu* +
  EXTRA, LOGIC DodoryuClosedCylinder, declare_stars Dodoryu, TALK_NAME DodoryuRabbit, clip_key ddlh/; jpa.py NAMED
  DodoryuHill; sound.py now reads the .inc files game.c includes. ponytail: fur, shadows, BTK / BRK / BTP, banmt,
  image effects, the eye sensor on map objects, the sudden-death wipes (dodoryu.inc header).

- Air (feat/332-air, 2026-11-06): Air.cpp's In / Out (arg0 x 100, + 20 x 100 out), its Disappear hide (DarknessRoomAir's
  59 frames; DimensionAir / TwilightAir have none: once shown they stay), arg1's wait for the opening camera, AirFar100m's
  far clip (10000) for DimensionAir; update_airs moves in demos (registerDemoSimpleCastAll). slice.py AIR: no collision
  (DimensionAir's kcl was put in), each baked at its resting colours (own BRK, Appear's end). Drawn: DimensionAir (the 2D
  rooms' streaked backdrop), TwilightAir, DarknessRoomAir. Test: plain XF=-DAIR_TEST (TeresaMario2DGalaxy/1,
  PhantomGalaxy/1: Mario and the camera put at the first one). ponytail: Appear / Disappear fades (no BRK at run time);
  HomeAir, SphereAir, SunsetAir, FineAir stay undrawn: their alpha is GX_LIGHT2's N.L at the camera per vertex
  (LightFunction.cpp:193-195) and VU1 batches have no vertex alpha (drawn flat they flood the screen); so no PriorDrawAir.
  Repack: slice_all.py the galaxies with DimensionAir / TwilightAir / DarknessRoomAir.
- Camera-lit alpha (feat/374-air-alpha, 2026-11-07): HomeAir, SphereAir, SunsetAir, FineAir drawn. slice.py
  air_table (tex.camera_alpha: alpha channel 0 lit by GX_LIGHT2 alone): VUMD lit byte 3, normals, then 64 floats: per
  R = k / 13 (the channel's level) the TEV's colour / alpha (textures at their mean) over its value at R = 1 (the level
  the texture or flat colour is baked at), the diffuse floor (SIGN / CLAMP), the cull mode; then Appear / Disappear
  tables every 4 frames (their BRK, or BPK: tex.brk reads PAK1 material colours now). vu1_tex.vsm VU1Air: per vertex
  NL = n . normalize(camera - p), R = clamp(ambient alpha + Alpha2 x NL), the table lerped (VU mem 1008..1023, after the
  double buffers), colour x T.rgb, alpha T.a; a triangle is dropped (ADC) when the sum of its NL has the culled sign
  (GX cull mode: the GS has none). render.c air_matrix (the camera in the model's space, RenderLight amb_a / alpha2 from
  LGHT: blended like the rest), render_air_fade (game.c inst_draw by update_airs' row_step), render_xlu_now (a drawing
  SphereAir puts the Airs after the skies, before the planets). game_draw now ends the world (render_world_done) before
  the HUD / talks: blended instances were drawn over the HUD. Seen: TearDrop 1 (SphereAir's rim glow), OceanFloaterLand 1
  and EggStar 3 (HomeAir's sky); EggStar 3 bench 15.90 ms avg either way. ponytail: SphereAir / SunsetAir / FineAir's
  projected textures (ProjectionMapAir) at their mean colour, SphereAir's colour (its alpha inside a lerp) by the
  table; one fade table per model a frame; DarknessRoomAir / TwilightAir / DimensionAir still without run-time fades.
  Repack: slice_all.py EggStarGalaxy, TearDropGalaxy, OceanFloaterLandGalaxy, OceanPhantomCaveGalaxy, HeavensDoorGalaxy.

- ProjectionMapAir (feat/470-projmap-air, 2026-11-07): SunsetAir / FineAir (Air.cpp:160 initModel,
  ProjmapEffectMtxSetter::updateMtxUseBaseMtx: the Projmap texture matrices project the model's own positions) only in
  OceanPhantomCave's GhostShipCaveZone (Sunset in 1 / 4 / 5, Fine in 2). slice.py PROJ_AIR: CloudsMat_v's projected
  layer that changes the TEV's colour most is baked through it (the other at its mean, R = 1), the group header byte 14
  + 12 floats: the texgen (tex.projmap x the texture's UV scale) in position steps; TEX0's texture (the alpha gradient)
  read per vertex into the normal's w (x 127); the layer's BTK entry as any. Engine: render_proj (after anim_btk) puts
  the BTK's UV matrix over it (the SRT after the divide, as J3D) into VU mem 8..10 / 15; vu1_tex.vsm VU1AirProj (VU1Air
  with s, t, q from the local position, STQ = (s, t, q) / w: the GS divides per pixel, so q crossing 0 over the dome is
  GX's own; alpha = table x the normal's w). Fixed on the way: VU1Air set ST's z to 1 after the divide (Q = 1: HomeAir's
  texture sampled at s / w); 1 first, then / w. Cost: render_proj ~6000 EE cycles (0.02 ms: it walks every model's
  groups), VU1AirProj one FMAC more per vertex than VU1Air (199 vertices), one 128 x 128 PSMT4 texture (8 KB).
  main.c's route perf lines now also with XF=-DPERF_LOG in any build. Seen: plain OceanPhantomCave/2 (FineAir: blue sky,
  white clouds), /1 (SunsetAir: green-teal clouds, as the TEV gives with its sunsetair.brk frame 59; the old mean colour
  was (0, 114, 0) too), EggStar 3; route EggStar 1 star at f 4215. ponytail: the second cloud layer at its mean (one
  texture per GS pass); SphereAir is a PriorDrawAir (no Projmap), its texture still at the mean.
  Repack: slice_all.py OceanPhantomCaveGalaxy (packs with VU1AirProj groups need this engine).
- Pack room (fix/461-pack-room, 2026-11-07): slice_all's ROOM 9.1e6 was measured on 10-29 with a 13824 KB region; the
  region is 17152 KB now (the linked blob left the ELF on 10-31), so the room had not grown with it. main.c's room line
  now prints `region left N KB` (the region free after scene, resident, sound, common, menus): AstroGalaxy/1 9560 KB
  left + scene / common 1018 + map.bin 837 = 11415 KB of ROOM-equivalent (zone_fit.py ROOM_KB / ROOM_REGION_KB 11415 /
  17152). mem.c's arena 6 -> 5.25 MB (peak now logged: `mem: runtime ... peak`, cover lines' `arena peak`; most seen
  4470 KB, KoopaBattleVs3/1's cover run, 4.43 MB PhantomGalaxy/3 at boot): +768 KB of region (17920 KB). ROOM 11.8e6,
  PACK_ROOM 11.9e6: ~0.65 MB of margin (zone_fit --elf on a plain ELF: 355 overlay zones fit, tightest AstroGalaxy/3
  TridentZone 704 KB left with map.bin and letter.bin). blob.h SCENE_MAX_TEX 1280 -> 2048 (AstroGalaxy 1 at 0.99 with
  every layer: 1297 textures; "blob: too many textures" was the "packs: zone 0 failed" screen). Measured at 0.99 with
  every layer (scratch boss2-measure.py, every scenario): only AstroGalaxy 1-5 (9.95-10.37 MB stream, TridentZone),
  OceanPhantomCave 1-4 (9.16-10.33) and PhantomGalaxy 1 / 3 (9.71 / 8.82) were over the old room; the growth is the
  layer passes (#4xx tex.layers) and full geometry, not one class (Astro's main stage 8.77 MB: AstroBase* 0.3-0.6 MB
  each, UFOKinokoLandingAstro 0.54, GrandStar's 0.24 shared, TicoGalaxy's four fatred BRK_STEPS copies 0.18 each).
  Ratios with main's tools and the release's map.bin / letter.bin (old ROOM -> new): AstroGalaxy 1-5 0.5 no layers
  and still over the room (7.97-8.39 MB of 7.71) -> 0.99 every layer, OceanPhantomCave 1 / 2 0.5 no layers, 3 / 4 0.8 /
  0.7 fewer layers -> 0.99, PhantomGalaxy 1 0.7 no layers -> 0.99, PhantomGalaxy 3 0.9 fewer layers -> 0.99; every
  other scenario was and stays 0.99. Seen in PCSX2 (overlay): AstroGalaxy/1,
  PhantomGalaxy/1, OceanPhantomCave/1 boot and swap zones; route EggStar 1 star at f 4215. ponytail: the arena's 5.25 MB
  holds ~0.8 MB over the most seen; a scene over it stops with "mem: out of memory" (the cover line's peak shows it).
  Next if room runs short again: the Luigi power-up models (InvincibleLuigi 310 KB, TeresaLuigi, ...) ride in every
  common.bin for both players; TicoFat's fatred colour copies could share one mesh.
- Frame time (#494, 2026-11-07): `explore` builds with XF="-DPACKS_OVERLAY=wt-boss2 -DPERF_LOG -DCATCHUP", the
  scenario from host:boot.txt, 60 s each, base and new alternated (scratch boss2-perfab.sh / boss2-sum.py: the mean of
  main.c's `route perf` windows after f 400). The numbers are PCSX2's EE cycles (they do not move with host load; the
  console's EE is ~1.5-2x slower). The sampling profiler (`-DSAMPLE_PROF`) wraps strcmp: it inflates strcmp-heavy code,
  compare without it. Fixed (same answers): fx_named walked every AutoEffect row with strcmp (FireBar balls ask it
  each frame: ~4 ms in KoopaBattleVs3), now auto_ix's run; gamedata.c's name lookups through hash tables (gd_star_num
  walked find_gal + find_scen for every galaxy); WireGravity's segments in runs of 4 with bounding spheres.
  Logic / draw ms before -> after: KoopaBattleVs3 1 8.6 / 6.9 -> 4.4 / 6.4, PhantomGalaxy 1 7.6 / 6.4 -> 4.9 / 6.5,
  AstroGalaxy 1 6.5 -> 5.1, 3 / 5 8.1 -> 6.6 (draw 5.4), BattleShip 1 5.7 -> 3.6; unchanged: EggStar 1 / 3 3.5 / 4.6
  (draw 5.3 / 4.8), OceanPhantomCave 1 5.4 / 6.8, HoneyBeeKingdom 1 4.4 / 8.9, HeavenlyBeach 1 5.1 / 5.4, StarDust 1
  2.7 / 5.5, SnowCapsule 1 1.5 / 3.1. Left, by the profiles: draw_model_ (~2 ms: the batch emission per skinned draw),
  kcl_each / kcl_check_sphere (~1 ms), gravity_at for up_at (FireBar balls ask it in logic and draw), anim_pose /
  clip_local (~1.5 ms in Astro; objects not in Petari's per-class clipping pose within 8000 of the camera), the
  host-only _fwalk_sglue (host file reads, not on the disc).
  Repack: slice_all.py every galaxy (ROOM 11.8e6), then zone_fit.py out/packs --elf on the disc ELF.
- Teresa's body alpha (feat/451-teresa-alpha, 2026-11-07): body_m_v's last TEV stage is lerp(IndDummy screen copy, the
  body, C1.a): Petari's Erase / Appear fade. slice.py took it for a screen tint (blend kind 3: no body texture) since
  C1.a is 0 in the material and the stage's alpha reads TEXA; now BRK_POSE Teresa (teresa.brk frame 0: C1.a 1) and
  tex.samples_named ignores TEXA in the alpha of an opaque material: the body bakes as an opaque textured group and
  ts_draw's constant alpha (the Erase / Appear BRK's C1.a) blends it over the frame, as the lerp with the screen copy
  does. The same rule turns TeresaMario / TeresaLuigi's body_m_v, Cap_v, Eye_v and TeresaChief's body textured (their
  fades: teresa_draw's / ts_draw's alpha). Test: `teresa` TransformationExGalaxy/1 (Shay: the Boo half see-through,
  its coin inside). Pack: PhantomGalaxy 1 now needs ratio 0.7 (stream 8.91 MB) with everything merged so far.
  Repack: slice_all.py PhantomGalaxy, OceanPhantomCaveGalaxy, TransformationExGalaxy, TeresaMario2DGalaxy.
- ClipArea edge (feat/444-clip-edge, 2026-11-07): FallOutFieldDraw::draw's sEdgeColor (0, 46, 200, 128) after the
  fill (render.c clip_edge): the outside mask (the frame's alpha bit through TEXA, HIGHLIGHT2: colour the vertex alpha,
  alpha the texel's) at a quarter in bloom_q (four bilinear taps), then the edge colour x that mask over the frame's
  inside pixels (DATE), alpha bit kept: a soft blue rim at the boundary. 0.0 ms of EE. Test: plain XF="-DCA_TEST=1"
  DarkRoomGalaxy/1. ponytail: added at half (no per-pixel blend factor from a texture's colour on the GS: Petari lerps),
  blurTexture's 5 small taps left to the quarter's bilinear upscale.
- Mirror (feat/437-mirror, 2026-11-07): GameScene::drawMirror / MirrorCamera / SimpleMirrorObj /
  SimpleMirrorReflectionObj after Petari (statics.inc st_mirror_*): while Mario is in a MirrorAreaCube (slice.py
  LOGIC), the frame first drawn by the mirror camera (eye, target, up reflected in the plane of
  MirrorReflectionTwinFallLake's model: its first vertex, its first triangle's normal; render_begin re-squares the
  basis as updateViewMtx) with the MirrorModelTwinFallLake models and a Sky with arg0 0 (its 鏡内モデル), captured at
  320 x 224 (render_mirror_capture: the target blocks, now 640); then the surface (render_mirror_surface: its VU1Strip
  data decoded on the EE) textured with that picture through the mirror camera's projection, its material's alpha
  (110). Outside the area its own model. HeavenlyBeach 1 at the lake: 60 fps, draw 10.2 ms with the mirror, 10.5 without.
  Test: plain XF="-DPUT_TEST=MirrorAreaCube -DPUT_NOCAM -DPUT_AT=200 -DPUT_UP=300 -DPUT_XYZ=6873,15330,36834"
  HeavenlyBeachGalaxy/1 (-DMIRROR_OFF: the surface's own model, to compare). ponytail: fillScreen's blue left to the
  frame's own clear; Mario has no mirror model (MarioActor's mirror actor not ported).
  Repack: slice_all.py HeavenlyBeachGalaxy (LOGIC MirrorAreaCube).
- AstroMapBoard picture (feat/426-mapboard, 2026-11-07): GalaxyMapController::capture after Petari: at the first
  frame of a scene whose board shows (st_mapboard: hasGrandStar(2)), menu_gm_capture draws drawForCapture's layouts
  (the background, the galaxy view with its dome / galaxy / comet icons; no title, Mario or Tico icons) and
  render_target_capture scales that frame into a 256 x 256 PSMCT16 picture under the I8 texture (render_target_reserve:
  512 blocks out of the cache while the board shows), the scene texture slice.py marks dummy (DUMMY_TEX MapDummy: TEXT
  pad0 1) pinned there (changeModelDataTexAll). Test: plain XF=-DST_MAPBOARD_TEST AstroGalaxy/1 (the board shown, the
  camera on it). The board's top-left triangle was missing: the simplifier
  (no error cap) dropped one of the screen quad's two at ratio 0.7; fix/462: meshes of up to 8 triangles stay whole. ponytail: 256 x 256 for GX's 304 x 224 half-size capture (the dummy's UVs span it).
  Repack: slice_all.py AstroGalaxy (DUMMY_TEX); here AstroGalaxy 1-5 came out 8.97-9.07 MB at ratio 0.7-0.8 with
  everything merged so far (the room is 9.10).
- SnowFloor / SnowplowSwitch (feat/419-snow-floor, 2026-11-07): engine/src/snow_floor.inc (snow_*) after Petari: the
  128 x 128 depth map on its half cylinder (radius 900, +-1024 along Z), Mario's walk digging (doMove) and slowing him
  (setPlayerWalkingResist: Mario::_2D0 now in game.c, m_walk_resist: target walk speed, walk anim speed, floor
  material 0x1A, reset after his movement), the spin / hip drop landing erase (SE_OJ_LV_SNOW_ERASE), the pointer's dig
  (SE_OJ_LV_SNOW_DIG), Mario's fire balls, the fill back, the SnowplowSwitch check list (one a frame; found: SW_A).
  Drawn as Petari: 12 layers of 16 strips, colour 220 / 220 / 250 - 3 a layer, alpha-tested over 20 x layer + 1,
  blended, depth written, back strips culled. render.c: render_i8_* (a 128 x 128 PSMT8 texture with an I -> alpha / 2
  CLUT at the top of VRAM, 68 blocks out of the cache; per slot two EE buffers; the upload a REF + DIRECT in the
  frame's chain) and render_grid (a vertex grid shifted per call as REGLIST triangle strips; PRE only works in PACKED:
  PRIM is an A+D before each strip). Cost: fill back 0.4 ms once dug (rows settled within 0.01 skipped, 0 before),
  draw 1.0-1.3 ms (texture rows rewritten only when changed). Test: plain XF="-DSNOW_TEST=3" SnowCapsuleGalaxy/1 (2 the
  top floor's switch): Mario on the floor walks to and fro (resist logged, a trail dug), then the pointer digs over
  the switch: found, SW_A on. Note: the switches lie over holes in SnowCapsulePlanet (Mario put at one falls in).
  ponytail: the pointer's world point is the cursor ray on the cylinder (no depth buffer read), no 2P pointer, level
  SEs at full volume, other enemies' feet not digging (none reach it), strips cut in 8 along the axis (GS guard band).
  Repack: slice_all.py SnowCapsuleGalaxy (LOGIC SnowFloor, SnowplowSwitch).
- SeaBottomTriplePropeller (feat/396-triple-propeller, 2026-11-07): after Petari (statics.inc ST_TRIPROP): skinned
  (SKINNED_OBJ: its BCK loops), PropellerCap on the root and propeller.kcl on Propeller1-3 (slice.py KCL_PARTS takes a
  tuple of joints: one collision on several; JOINT_KCL_ONLY, game.c's joint parts), SE_OJ_LV_O_TRIPLE_PROP_MOVE at each
  joint. Test: plain XF="-DST_VISIT=SeaBottomTriplePropeller -DST_VISIT_D=2500.0f" OceanFloaterLandGalaxy/1. ponytail:
  its demo's Break (kill) not registered; as HoneyQueen's, the joint collisions are made at a rebind once it has its
  Anim. Repack: slice_all.py OceanFloaterLandGalaxy, sound.py its sound.bin.
- TeresaPicture / KinokoOneUpPicture (feat/394-texchange, 2026-11-07): SimpleTextureSwitchChangeObj after Petari
  (statics.inc ST_TEXSW): SimpleMapObj::init's TexChange BTK at arg1 (-1 none), changeTexture's frame 1 on its SW_A's
  rise, as models "<class>~<frame>": slice.py BRK_STEPS now also bakes a BTK's frame into the UVs (btk_matrix, the
  engine's anim_btk). Test: plain XF="-DST_VISIT=TeresaPicture -DST_VISIT_D=500.0f [-DST_TEXSW_TEST]" PhantomGalaxy/1.
  Repack: slice_all.py PhantomGalaxy.
- ClipArea system (feat/388-clip-area, 2026-11-07): engine/src/clip_area.inc (ca_*) after Petari ClipArea*.cpp,
  ClipFieldSwitch, FallOutFieldDraw, SimpleClipPartsObj, ClipAreaDrop(Holder), ClipAreaDropLaser: the clip areas (sphere,
  centre / bottom box, top / bottom cone in their base matrix over their scale; moved by the railer), isInClipArea (the
  holder active by FallOutFieldDraw's appear switch), ClipFieldSwitch's SW_A / SW_B by Mario, SimpleClipPartsObj's
  collision by its SW_A, the drops (eased 15 / 60-240) the lasers leave at points with arg0 (Splash, SE, their 64-place
  line). Drawing (GameScene::draw3D): the ClippedMapParts first, then render_clip_* on the frame's alpha bit (FBA 0:
  the engine had it forced to 1): A = 1 over the screen, each volume's front faces nearer than the scene clear it, its
  back faces set it, nearest volume first; a sprite reading the frame as its texture (TEXA) fills black at the far
  depth where A = 1, so the skies and actors drawn after show there as in Petari. Test: plain XF="-DCA_TEST=1"
  (DarkRoomGalaxy/1: Mario at clip area 1, the state and ca_draw's time logged: 1.8 ms with the room's parts);
  KoopaBattleVs2Galaxy/1 starts and plays as before. ponytail: no blurred edge colour; a volume behind a nearer one
  along a ray can set back what that one kept (one bit, no count); ClipAreaCollisionFilter (Teresa, KameckBeam) not
  ported; the sky drawn first goes black where Petari's sky would show.
  Repack: slice_all.py DarkRoomGalaxy, PhantomGalaxy, KoopaBattleVs2Galaxy (LOGIC FallOutFieldDraw / ClipFieldSwitch,
  jpa.py NAMED ClipAreaDropLaser).
- BegomanSpring / BegomanSpringHide (feat/350-begoman-spring, 2026-11-07): BegomanSpring.cpp as walker WALK_BEGOSPRING in
  begospike_update (BegomanBase's nerves shared with the Spike): a trample on its body Shakes it (180), shaking a trample
  bounces Mario off its spring (doTrampleJump: Trample 180, then SignAttack), Blow ends in Shake, ElectricDeath kills it
  with a coin, its SW_B kills it, the Hide one waits unbound until Mario is within 1000 (Hop: Appear, then Wait); its
  BegomanSpringHead drawn at its Center (slice.py EXTRA). Test: `begoman` with XF="-DBEGO_SPRING -DPUT_TEST=BegomanSpring
  -DPUT_NOCAM -DPUT_XYZ=-46561,18095,-20171 -DPUT_UP=1500 -DPUT_AT=1" (CannonFleetGalaxy/3): it pursues, a spin blows it
  into Shake, then it pursues again. New test hook PUT_TEST (game.c put_test: Mario put on a class's first row or at
  PUT_XYZ, the camera on it unless PUT_NOCAM). ponytail: event cameras, the Hide one's baby launch and its return to
  hiding, the trample sensor at SpringJoint5, the head's own clips. Repack: slice_all.py CannonFleetGalaxy,
  OceanFloaterLandGalaxy. (The rest of the static list's second half went in with #343 / #345.)
- Ponytail audit (2026-11-07, worktree audit): every `ponytail:` mark harvested and split (a) engine gap / (b) Petari
  code the port can run: D:/smg-ps2-wt/ponytail-ledger-2026-11-07.md. Walker shadows (fix/shadows): walker_shadow now
  draws Petari's initShadow* for Gesso, BasaBasa, Jellyfish (1900), Kanina (not under ground), Mogu (from HitBlow),
  Metbo, TeresaWater, Kabokuri, Pukupuku, BombHei, StringSpider (arg2 drop), Kameck, NokonokoLand, BegomanLauncher,
  the Begomans at their joint (BossBegoman 200 x its head's Edge scale, 4000 down) and KuriboChief's Shadow.bcsv
  (Body sphere 200, LegL / LegR ovals 180 x 160). ponytail: Snakehead's flat-model shadows.
  Item shadows (fix/item-shadows): BenefitItemOneUp / LifeUp / Invincible draw BenefitItemObj::init's cylinder 50
  (drop arg7, else 2000; none when arg4 is 0); stale marks: rails (the PATH polylines are sampled Bezier), Butterfly.
  Karon (fix/karon): Karon.cpp after Petari replaces the improvised chaser (game.c kr_*: FixWait on SW_A, Wait /
  Walk in its TerritoryMover 500 / Turn at a fall / WalkOnRail 600 ahead, Search / Pursue within 700 and 80 degrees,
  Broken / StepBroken 300 then Recovery, HitReaction / StarPieceHit, Down when invincible Mario tramples or touches it,
  SinkDown on a SinkDeath floor; moveAndTurnToDirection's params; its clips by startAction). Test: `karon`
  (SandClockGalaxy/1).
- Butterfly on sleeping Mario (feat/bfly-sleep): Butterfly.cpp's GotoSleepingMario / ReadyToPerchOnSleepingMario /
  PerchOnSleepingMario (within 500 of Mario in 特殊ウエイト1A / 1B: 300 frames, then to his CapPosition x (0, 50.2, 24.9),
  Wait on it until he wakes); MarioWait's 1A -> 1B not while carrying (_468). Test: `butterfly` (HeavensDoor 2: Mario
  left still from 480: sleep at ~2400, nrv 3 / 4 / 5). ponytail: PerchOn onto an NPC sensor (no common NPC sensor list).
- Mario joint transforms (feat/mario-tilt): MarioAnimator::setTilt (Spine1 by the turn and walk speed in 基本 /
  がんばり走り), setHoming (Head eased to the lock-on target or the normal talk's actor, the shoulders moved),
  updateJointRumble (doLanding's addRumblePower(5, 60): ArmL1 / ArmR2 bob, Spine2 on slopes); m_apply_joint_xf puts
  them on the drawn pose. MarioAccess::setTrans (m_set_trans) keeps the 2D plane point _688 on setPlayerPos warps
  (Koopa / Polta demos, the ghost race, StinkBugParent's demo end, the Plant's top). Test: `walker` prints `homing f`.
  ponytail: lock-on candidates only walkers and pickups at their places (no common sensor list).
- Teresa (fix/teresa): Teresa.cpp after Petari replaces the improvised Boo (teresa.inc ts_*, TeresaChief a walker too):
  its 19 nerves (appear from ground / wall on SW_APPEAR, Wait / Walk / RailWalk, Shay, Chase, Aggressive, AttackSuccess,
  Drift into HideWall, HideWater, Stop on a star piece, Ascension by a fire ball / invincible Mario / GlaringLightArea,
  Boo Mario's Love nerves), its transparency (Erase / Appear BRK alpha: the body is slice.py's IndDummy screen tint,
  so it shows as the DummyDisplayModel inside and the model gone at 0), arg7 6 KeySwitch (okeys), coin, TeresaChief's
  power star (slice.py declare_stars) and after-boss BGM. Test: `teresa` (TransformationExGalaxy/1: Shay (its coin inside at half), Chase, attack,
  Drift). Repack: slice_all.py PhantomGalaxy, OceanPhantomCaveGalaxy; sound.py --pack those and TransformationExGalaxy.
- MechanicKoopaMini (fix/mkoopa): MechanicKoopaMini.cpp after Petari replaces the improvised one (mkoopa.inc mkm_*):
  WalkOnRail (600 ahead) / Turn at its end / Wait 120, JumpStart (45 up) at a map wall ahead, Find (26 up) / Pursue (1.3)
  / PreFire / Fire 120 (the fire sensor ahead to Mario's centre, its Fire effect) / FireEnd, Trample / SpinHit then Fire,
  HipDropped (Break, a coin); explosions kill it (a coin), fire balls and blows do nothing; its binder 120 at (0, 110,
  20); calcRotate's up. Test: `mkoopa` (FactoryGalaxy/1). Repack: sound.py --pack FactoryGalaxy, CannonFleetGalaxy.
- Non-walker shadows (feat/shadows): MeteorStrike (120 grown over its last 150 steps, 3000), HomingKiller / Torpedo oval
  (60, 100) x scale (2000) and MagnumKiller's (240, 400), BossKameck / Koopa / Dodoryu / Polta arms and rocks /
  SkeletalFishBaby from their Shadow.bcsv rows (spheres, ovals, oval poles at their joints) with their invalidate /
  validate points (Koopa's デモ用 group, Dodoryu's dd.nostep, BossKameck's appear demo, Polta's repair / power-up).
  ponytail: volume boxes / lines and flat models (TripodBoss legs, Snakehead) are not drawn (one disc a shape).
- Hit marks (feat/hitmark): addEffectHitNormal's HitMarkNormal (jpa.py REGISTERED rows) emitted by Gesso, BasaBasa,
  Metbo, PackunPetit, Kanina, Jellyfish (their attack on Mario: emitEffectHitBetweenSensors, game.c w_hit_mark) and
  NokonokoLand (receivePunch); MarioActor::printHitMark (パンチヒット: jpa.py NAMED_ONLY Mario PunchHit) on kicks and
  ATK_FLIP_MAXIMUM. Test: `kick` (EggStar 1: hit mark 1). Repack: slice_all.py every galaxy (PTCL).
- Upper punch and press leftovers (feat/mario-upper): MarioActor::sendMsgUpperPunch (isActionOk アッパーパンチ, 声蹴り,
  its clip) from checkHeadPoint and the at field's jump part (rising, faces looking down) and the squat uppercut under a
  ceiling within 160 (calcDistToCeil's _730, しゃがみアッパー, no jump); receivers WoodBox / PunchBox (doHit, REFLECT_V
  back: m_reflect_v) and KoopaShipManholeCover (Open). checkHeadPoint's rush ball (_3E: land_type after the
  ScenarioStarter). checkVerticalPress from his centre hanging, the push off a press with nothing under it
  (mDrawStates._1E), a hang force-dropped instead of pressed; checkSidePressPre's hanging case. Test: plain
  XF=-DUPPER_TEST HeavenlyBeachGalaxy/1 (WoodBoxes lifted 300, Mario jumping under each: `upper punch:` and broken).
  ponytail: ItemBlock / SwitchBox not ported; _8C8 taken as the hang's wall when it moves.
- Walker pushes (feat/walker-push): walker_push_pass after the walkers' update runs each overlapping pair of their
  sensors through both attackSensors and the receiver's receiveMsgPush, after Petari for Kuribo, KuriboChief, Karikari
  (mIsPushable kept per nerve), Petari, Gesso (_C8 in control), BasaBasa, Jellyfish, JellyfishElectric, Kanina
  (tryPushEach, ReboundEach), SamboHead, KoteBug, Karon (addVelocityFromPush / Horizon / Limit,
  sendMsgPushAndKillVelocityToTarget); sensors invalidated in their down nerves. Test: `walker` prints `walker push f`
  (the Karikari pack pushes itself apart). ponytail: other walkers' sensors and map objects are not in the pass.
- Spin reaction (feat/spin-reaction): MarioActor::tryPunchAirAfter / reactionPunch (game.c m_punch) at every receiver
  site taking his spin (the MSG_HITALL branches, the spin_timer receivers marked isMsgPlayerHitAll / requestPunch):
  each sensor once a spin, 8 at most; 5 stun frames, walk cut to 0.1 on the ground, jumpHop unless _2B, printHitMark
  unless the receiver takes ACTMES_HITMARK_EMIT (Begomans, Karikari, CocoNut), pad 2, the Begomans' 20 push, swim
  hitPunch. ACTMES_INVINCIBLE_ATTACK taken (update_invincible, the walkers' own invincible branches, Karon's trample):
  m_invincible_hit (pad 2, printHitMark). Test: `kick` prints `spin reaction: 1 punched`. Then (feat/spin-sensors)
  mario_offence(id, ..) takes the receiver's host: tryPunchAirAfter's list (a punched host no longer sees the spin, 8
  at most) and, out of a spin's own clip (_3E5: spin2nd, jump kind 8, 地上ひねり ..), the 45-degree front check
  (m_punch_ok). ponytail: one entry a host, not a sensor (KuriboChief's parts, Dodoryu's).
- Unizo (feat/512-unizo): the Unizo.cpp parts left as ponytail: doJumpDown on a Damage (4) / DamageFire (10) floor
  (isBreakGround: 30 up, its break model's Firedown, BREAK, killed at 50), doSpin (SpinStormRange: 0.02 x the spin pull
  off gravity, its speed kept past 6, Shock every 50), its BTPs (Normal in Wait, Angry from Jump / after CollideEnemy,
  Blink at a random 100-200 of every 200, twice in CollideEnemy) through btp_over. Test: `unizo` OceanRingGalaxy/1
  (f 800 a spin: `spin drift, pull 38`, its Angry BTP in the pack). Not seen: JumpDown (no Unizo by a damage floor in
  the test). Route: EggStar 1 star at f 4201 now on origin/main itself (4135 before #515-#518).
- TakoHei eyes and squash (feat/takohei-blink): each nerve starts its BTP as TakoHei.cpp does (Open, Blink every 60 in
  Wait / Walk, Search, Blink in Pursue, Cry, Angry, BlinkTwice; again as _E4 runs out) through draw_skin's btp_over (a
  BTP apart from the clip); receiveMsgPush (Mario 12 / 60 frames, an enemy 5 / 20): BlinkTwice and its
  AnimScaleController's startAndAddScaleVelocityY (0.15 / 0.1), drawn as Karon's. _E4 one counter (jc; #442 kept a
  second in lvt[0]). Test: `tako` HoneyBeeKingdomGalaxy/1 (f 2300 how 10: `btp blinktwice`, `pushed by Mario, scale
  velocity 0.15`). PUSH_OTHER / PUSH_KIND / PUSH_FRAME for the push test.
- BombTeresa push (feat/bteresa-push): its body (85 x s) in walker_push_pass replaces bt_update's own loop (enemies taken
  as 70 about their place, pushes only between BombTeresas): in Drift / DriftRelease the receiver's explosion (walker_blow)
  taken: Explosion, else sendMsgPush; any enemy's push: 3 along the sensors' line. Polta's BombTeresas are in the pass too.
  PUSH_FRAME / PUSH_FRAME2 move the push test later (a zone streamed in first). Not seen: the explosion on another enemy
  (`bteresa` XF=-DBT_ACT=2 PhantomGalaxy/1 puts another BombTeresa by a drifting one, but the only active one there aborts
  its drift at step ~50 on the map between it and its tongue, the others wait in Appear in zones not streamed).
- Snakehead push (feat/snakehead-push): Snakehead.cpp attackSensor in walker_push_pass (sn_sensors: head 100 / jaws 250, 200, body
  300 / 600 at Body03; the jaws push enemies, the body pushes from the rail line's foot within 100 / 300) and Mario pushed
  when he does not take its attack. Test: plain XF="-DPUSH_TEST -DPUSH_KIND=WALK_SNAKEHEAD -DPUSH_OTHER" HeavenlyBeachGalaxy/1
  (PUSH_OTHER: two walkers of other kinds in the pass put against it; `kind 25 ... gave 492`).
- StringSpider push (feat/strspider-push): in walker_push_pass after StringSpider.cpp (body 80 x s: receiveMsgPush half the
  overlap with _C4 kept; an enemy taking its push reflects its velocity 0.25, SE_EM_STRSPIDER_COLLISION from 3). Test:
  plain XF="-DPUSH_TEST -DPUSH_KIND=WALK_STRSPIDER" KoopaJrShipLv1Galaxy/1 (`kind 29 took 12`). ponytail: the SE's volume.
- StinkBugSmall (feat/476-stinkbug): stink.inc after StinkBugSmall.cpp / StinkBugBase.cpp replaces the phase walker:
  every nerve (Wait / Search sweeping within arg0 (default 180) / DashSign / DashSignEnd / Dash 20 to arg1 / DashEnd /
  Back / Attack / SpinReaction / HipDropDown / Panic / ShakeStart / Shake / Recover / ForceFall), isPlayerInTerritory,
  its Switch collision as an invisible instance moved on its base matrix (Mario stands on it and is carried; on it:
  Panic 90, Repel, Shake flips him; its own binder leaves it out), head (100 x s at Face) / arg7 body sensors in the
  hit-sensor list and push pass. Test: `stink` HoneyBeeKingdomGalaxy/2 (RushStart, Rush, `horn hits Mario`, on its
  back: Loss, Repel, `shake flips Mario 1`, a hip drop: dead). ponytail: no DPDSwoon (2P pointer), no Death BRK.
- Poihana (feat/471-poihana): poihana.inc after Poihana.cpp replaces the phase walker: every nerve (NonActive past
  3500, Wait / WalkAround / SleepStart / Sleep / GetUp / Search / ChasePlayer / ShootUpCharge / ShootUp / GoBack / Shock
  / SwoonLand / Swoon / Recover / Shake / Drown / Hide / Appear), its binder sensor (125 at (0, 130, 120), trampled 200
  at (0, 150, 0)): Mario touching it is bound (AutoRushBegin) and thrown at sqrt(2 x arg0) at ShootUp step 2, its
  back flips him (Shake), Bound / Shake scale, its body (70 at Body) in the push pass (1.5 from enemies / map objects).
  Test: `poihana` HeavenlyBeachGalaxy/1 (Search, Run, ThrowStart, `catches Mario`, `throws Mario up at 44`, behind:
  nerve 15 Shake, a spin: `shock`, SwoonLand, Swoon, Recover). With no stick input Mario falls back into its binder and
  is thrown again (Petari's AutoRushBegin in the air; only the rising guard _928). ponytail: no DPDSwoon (2P pointer),
  no WaterColumn model, no mirror actor.
- Upper punch scenes (feat/upper-scenes): XF="-DUPPER_TEST -DSQUAT_UPPER" HeavenlyBeachGalaxy/1 (each WoodBox lifted 150,
  Mario squatting under it jumps: the squat uppercut, `upper punch: WoodBox row 334` with `squat 1`). The
  KoopaShipManholeCover (KoopaJrShipLv1 1 / StarDust 2) sits in the KoopaJr battle zone (KoopaJrShipBattleLv1Tmp1Zone):
  UPPER_TEST puts Mario under it, but the battle's talk demo holds him (no punch seen); in play only a hip drop / spin
  reaches it. Hang press: no scene found where a press meets a hanging Mario (not seen).
- Hit sensor list (feat/hit-sensors): SensorHitChecker's groups as one list a frame (hs_add, hs_flip: the last frame's
  whole list in hs_last), filled by the walkers (walker_push_pass: their wp_sensors, else one point at their place),
  the NPCs (npc_sensor: NPCActorCaps' Body sensor by talkcls, TicoFat's), pickups (Coin 55 at 70 up, StarPiece 30),
  BenefitItems (50 at 50 up), WoodBox / PunchBox / CrystalCageS / ItemBlocks. setHoming's look target takes every
  sensor (the eye over all three groups); Butterfly's attackSensor in Hive perches on an NPC sensor (PerchOn). Test:
  plain XF=-DPERCH_TEST PeachCastleGardenGalaxy/1 (a Butterfly put by the Kinopio nearest its home: `perch on NPC`),
  `walker` prints `homing f ...: sensors n`. ponytail: walkers outside wp_sensors are one point; NPC joints taken as joint 1.
- More hit marks (feat/hitmark-more): game.c hit_mark_at / hit_mark_between (emitEffectHit, calcPosBetweenSensors) for
  StinkBugSmall / StinkBugParent (horn on Mario), NeedlePlant(Fly) (its prick taken), Shellfish (core on Mario, a star
  piece on its body), HammerHeadPackun (PackunFlower's HitMarkNormal row, jpa.py NAMED) blown; jpa.py REGISTERED rows
  for those, SpiderThreadAttachPoint (HitMarkNormal / InvalidHitMark: sls_fx_hit found none) and the "Hit" rename of
  KoopaPlate(Coin / Damage) / KoopaFireStairs (koopa.inc emitted "Hit" with no row). Seen in PCSX2 (EggStar 1 slice in
  the overlay, a test hook repeating the marks before the camera). Not ported: StringSpider's (2P pointer only),
  JetTurtle / TombSpiderParts (added, never emitted), DharmaSambo / MarblePlanet / MogucchiShooter (classes not ported).
  Repack: slice_all.py every galaxy (PTCL rows).
- ItemBlock (feat/item-block): ItemBlock.cpp after Petari replaces the rise-into-it break: Standby / Wait / AppearItem
  / AppearItemSplash from the upper punch (isPlayerExistDown 0.25, REFLECT_V), the timer (arg1, 240) from the first
  punch, hop coins / star pieces (taken at once, 30 up, gone after 30), the last 11 pieces at once, Bomb and kill
  (SE_EM_EXPLODE_S, CoinBlock Break). SwitchBox / ItemBlockSwitch are never placed (census): not ported. Test: `box`
  (EggStarGalaxy/1: the TimerPieceBlock punched every 60 frames, 4 pieces until its 240 frames run out; FactoryGalaxy/1:
  the SplashPieceBlocks). ponytail: no Glow effect, point light or shadow volume.
- Effects (feat/effects): PlantGroup's HintShakeLeaf ("Bush" group) at the hinted member; OtaRockDeath at its kill and
  its CocoNutBalls' CocoNutLight (thrown) / CocoNutBlur + Light + SpinHitMark (spun back) / CocoNutBreak; the follow
  group's StarPieceFlyingBlur; Mario's 壁スパーク (WallSpark, doSpinWallEffect), 引き戻し泡 / 引き戻し泡破裂
  (BringBubble(Break), MarioRecovery start / burst / close); the jet shell's BrakeLamp while Z is held (MarioSwim::jet);
  clipping-driven loops: Fountain / SpringJetWater Wait / PhantomTorch effects only while their clipping sphere is in
  the view (render_visible; SpringJetWater's Jet always). Checked: SnakeFish's (SkeletalFishBaby) Swim / Death rows
  already play with its clips; PoltaShadow is never emitted (PoltaFunction::emitEffectShadow is empty). Tests: `plant`
  (EggStar 1: `HintShakeLeaf 1`), `orock` (EggStar 3: `OtaRockDeath 1`, `coconut effects 1`); route gets the star.
  Repack: slice_all.py every galaxy (jpa.py NAMED Bush / StarPiece, NAMED_ONLY Mario WallSpark / BringBubble(Break)).
- Walker pushes, the rest (feat/enemy-push): walker_push_pass after Petari for KuriboMini (sendMsgPushAndKill, takes
  1.5), Takobo, PackunPetit (MapObj body / stalk), NokonokoLand, Kabokuri (push, take none), Meramera (0.5 isPushMoved),
  MechanicKoopaMini (3), Metbo (1.5 from the sender's actor), BombHei (push and kill, takes 2), TakoHei (5, its no-push
  time _E4 20, its velocity into it cut); no MapObj pair. SmallStone's push reaches only Mario in Petari too (its Range
  sensor is in the simple group). Test: plain XF=-DPUSH_TEST <galaxy> (two of the most gathered kind put against a third:
  `walker push f n: kind k took m`). ponytail: Teresa, BombTeresa, BombBird, Poihana, StinkBugSmall, StringSpider,
  Snakehead not in the pass.
- ElectricRail points and shadows (feat/erail-points): ElectricRail::initPoints' ElectricRailPoint at each rail point
  without a point arg0 (PATH raw points), arg0 stacked 100 apart, drawn at its own rotation (0), its sensor (35) an
  electric attack (a squat too) and a push once the rail has disappeared; initShadowVolumeSphere 35 on the lowest
  (ElectricRailMovingPoint's lowest too); initShadow (arg1 / arg2 > 0): start / end cylinders of 20 dropped arg2 or
  arg1, the volume line between them (arg1) or the separators' strip every 200, 300 deep (arg2), as ovals
  (render_shadow; ponytail: one disc a shape). Test: plain XF=-DERPOINT_TEST BattleShipGalaxy/2 (`erpoint test: 8
  points ..., model 1`; that rail's points have no ground within 1050). PhantomGalaxy/1's clip floors: Petari does the
  same: DarknessRoomPlanet (SimpleClipPartsObj) collides only while SW_A 20 is on, ClipFieldSwitch's (Mario in a clip
  area), and the areas count only while FallOutFieldDraw's appear switch 1100 (a SwitchCube in the galaxy zone) is on.
  Repack: slice_all.py BattleShip, BeltConveyerEx, CannonFleet, EggStar, Factory, KoopaJrShipLv1, OceanPhantomCave,
  Phantom, TransformationEx (slice.py EXTRA ElectricRail: ElectricRailPoint).

## Next

**In-engine demos (the user, 2026-10-17: "haz las dos cosas, primero los videos": the movies are done (3feb30f), now
the demos): resume here.** State at the session break (2026-10-17 evening):
- Done, tested, committed: the generic DemoExecutor.
  - tools/slice.py `demo_chunk`: a DEMO chunk per scenario: every DemoGroup (demoobjinfo) with its sheets from
    ObjectData/DemoSheet.arc (Time / SubPart / Player / Camera / Action / Wipe / Sound), part names resolved to
    indices, its casts (rows whose DemoGroupId = the group's l_id in its zone, DemoSubGroups merged), the GeneralPos it
    names, and `hide` (the appear casts that wait dead: `demo_dead_classes`, MapObjActor's subclasses and a few more,
    read from vendor/Petari). rows() keeps DemoGroupId / CastId / cls; scene() returns demos and gpos.
  - tools/camera.py: "e:<DemoName>[<PartName>]" event cameras (class = actor_hash of that string, num 0).
  - tools/lyt.py COMMON + "CinemaFrame"; menu.c `menu_cinema` (Appear / Wait / End), `menu_wipe` / `menu_wipe_force` /
    `menu_wipe_closed` (black / white fades).
  - engine game.c "DemoExecutor" section (before game_pause_permitted): dx_init / dx_update (DemoTimeKeeper,
    SubPartKeeper, PlayerKeeper, CameraKeeper with camera_event_start, ActionKeeper types 0 1 4-7 12 13, Wipe, Sound
    SEs), started by the group's SW_APPEAR edge or dx.req, waits for !in_opening / no star or talk demo and for its
    casts' zones streamed in full (game_zone_sets: dx_zones_full, max 120 frames); cinema frame, HUD off, Mario waits
    (dx.bck: startBckPlayer), SW_DEAD at the end. row_demo_hide hides casts until their appear. Hooks
    (dx_cast_hook): GCaptureTarget appear (SE, shown at step 30), ElectricRail nerve (disappear).
  - `demo` test (build.sh demo, EggStarGalaxy/1, -DDEMO_TEST: frame 1300 demo 0 "Gキャプチャー出現"): BlueStarZone
    streamed in, camera on the star planet, the five pull stars appear, cinema frame, HUD back after 120 steps.
- Done, tested: StorySequenceExecutor's demo sequences. sequence.c: the Petari tables (SeqDemo), the queue
  (seq_demo_current / step / next / clear), decide_move_galaxy (dome lecture, star piece retry, butler fortress
  reports), decide_clear_galaxy (grand star 1 + Rosetta explain, EggStar 1/2, torch lecture...), after-loading Rosetta
  talk. game.c story_update (ST_PLAY / WAIT_DEMO / WAIT_SAVE / FADEIN_AFTER), started at scene init; the star return
  demos are skipped (`unported` list) until StarReturnDemoStarter / GrandStarReturnDemoStarter are ported; menu.c's
  save prompt waits for game_story_busy().
- Done, tested: ドームレクチャー１ in full. Demo talks (action types 8 / 9 / 10: dx_casts' talker, talk_force; getDemoType
  2 / 3 in a time keep demo, 2 pausing the time keeper until termTalk); DemoTimeKeeper's pause (dx.paused: the keepers
  stop, the talk anims go on); scene DemoTalkAnimCtrl (dx_talk_anims: the cast's clip per part with createBckCtrlData's
  loop frames, a 会話 part pausing 2 steps before its end until the talk is over, the cast's .canm camera from the
  demo's start); casts put at an action's PosName (dx_moved); Butler (SKINNED_OBJ, registerDemoCast by name:
  slice.py DEMO_DIRECT_CAST; its direct talk labels: msg.py DIRECT; dead / ButlerMap appeared by SpecialStarGrand2);
  TicoDomeLecture (Wait / Move eased to (0, -70, 0) / Metamorphosis, then its dead switch: the blue star back);
  AstroDomeBlueStar killed by the demo turns its appear switch off. DEMO parts / sub parts carry the 会話 and
  会話アニメループ flags (padding bytes: old packs still load). AstroDome / AstroGalaxy repacked (AstroDome/1 sound).
  `story` test (build.sh story, AstroGalaxy/1: a fresh file moved to AstroDome/1, X held every second): the three
  parts, the Butler's pages, the Tico's flight and change, the blue star, バトラー情報Ａ passed. ponytail: the
  TicoDomeLecture's ColorChange frame 1 drawn as Tico's 0; the Butler's own talks / nerves (exeWait, star piece
  reaction) not ported.
- Done, tested: ドームレクチャー２ (AstroDomeGalaxySelector::tryStartLectureDemo at the select's start until 天球儀レクチャー,
  at the confirm until ギャラクシー移動レクチャー; requestStartTimeKeepDemoWithoutCinemaFrame: dx_request(name, frameless));
  Butler's startDemoDomeLecture2 (its talk Butler001 / 002: setDemoTalkMessageCtrlDirect = dx_talk_set) and
  exeDemoDomeLecture2 (posed at the camera, facing it); Butler / ButlerMap dead while the galaxy select runs
  (trySyncKillMsgSelectStart: butler_sync). `story` test goes on: R2 at the blue star, the lecture's talk, 天球儀レクチャー
  passed. The `dome` test passes both lectures first.
- Done, tested: StarReturnDemoStarter (game.c srd_*) for 天文ドームスター帰還 / パワースター帰還: ReturnDemoRailMove on its
  rail (ResultFly, ResultFlyEnd at the brake frame, the turn to mForward), FlyWaitPowerStar, Fall to the floor, Land,
  ResultWaitStart / ResultWait, the result window (menu.c holds it: menu_result_start) at the wait part's last step with
  the time keeper paused, FadeOut when another demo follows (seq_has_next_demo), then the demo goes on; the dome's
  kill / appear by the sheet. Mario's demo clips loop as their BCK says. slice.py: the starter cast by the demos' names,
  PowerStar / GrandStar as its EXTRA models; its placement not drawn. AstroDome / AstroGalaxy repacked (+ sound).
  `result` test (EggStarGalaxy/1): the flight in, the landing, the result, the save, then ドームレクチャー１ (the
  test's file has not heard it). ponytail: no grand star flight, the star drawn still (its ResultFly clips not played),
  no SpinTico / MarioHair models, no path drawer / DemoFlyLightDemo effect / BGM.
- Done, tested: バトラー報告 (Butler::startDemoButlerReport: its talk by the story event 4..8, the report's canm camera,
  バトラーリセット: killIfBatlerMapAppear; ButlerMap out and back by isButlerMapAppear; cast by name in slice.py).
  `report` test (EggStarGalaxy/1: EggStar's star 2 faked: the star return, the result, バトラー報告 "¡Bien hecho,
  valiente explorador!", the save prompt). Left: AstroDomeSky's demo nerves (ReturnDemoWait / Disappear: its BRK fades).
- Done, tested: the star piece lecture. スターピース解説前半 (Butler::startDemoStarPiece1: the lecture on, its SW_B, the
  sensor 100; the StarPieceGroup paired by GroupId appears at スイッチ起動 (its SW_A); バトラーリセット: resetStatus),
  Butler::receiveMsgPlayerAttack (a shot at its Body sensor, the StarPieceShooter's lock-on: the pointer's ray within the
  sensor aims the shot at it), ButlerStateStarPieceReaction (StarPieceReaction clip, SE_SM_BUTLER_ABSORB, its talk
  Butler017 / AstroGalaxy_Butler000 chosen at init; no talk at the 5th hit: SE_SY_STAR_PIECE_STOCK_MAX and
  スターピース解説後半 requested), tryReplaceStarPieceIfExecLecture (120 frames with no piece: the group back),
  startDemoStarPiece2 (forceKillStarPieceAll, the group killed, the blue star's waitAppear), exeDemoStarPiece2 (終了's
  last step: スターピースレクチャー passed). StorySequenceExecutor's save after a list ending in 13 only when the sequence
  has not saved (_B0: StartSaveAfterSequence / WaitSaveEndAfterSequence): menu.c's own prompt removed (it saved twice).
  `spiece` test (EggStarGalaxy/1: EggStar's star 1 faked, the dome lecture heard: the return, the result, the save, the
  lecture's first half, five lock-on shots with reactions, the second half, スターピースレクチャー passed).
  ponytail: the pointing SE (isStarPointerPointing1P 弱) and the star piece counter layout / guidance
  (requestStarPieceLectureGuidance, requestCounterLayoutAppearanceForTicoEat) not done.
- All 136 scenarios repacked with DEMO chunks (2026-10-17), menus.bin with CinemaFrame.
- Done, tested (2026-10-18, merged from agent branches): the generic DemoExecutor pieces (d82b4d9): the action sheet's
  AnimName (anim_start on the cast), the camera sheet's anim cameras (dx.acam; slice.py DEMO_CANM bakes every demo camera
  target's canms), the sound sheet's BGM (bgm_start / bgm_stop / bgm_return: tools/music.py --table writes bgm_tab,
  audio_fade; game_bgm_stage is the stage BGM start), the scene stopped during a time keep demo (lq_cls gates
  game_update's update_* by class: the running demo's casts and dx_always_moves keep moving), the start request queue
  (DemoStartRequestHolder: dx_push, dx_busy). `shell` test (HellProminence 1: the LavaShellTower's three anim cameras,
  the BGM stop then MBGM_GALAXY_02_HURRY). ponytail: one class per update_*, the programmable demos do not stop the
  scene, no camera interpolation back, no BGM fade-in / sequenced BGMs, 円ワイプ as the fade, no startPart.
- Done, tested (ffb173b): Rosetta's Observatory demos (RosettaDemoAstroDome.cpp): the talk demos (EntryDemo talkers
  AstroGalaxy_Rosetta300..., her eventFunc), ロゼッタ状況説明デモ (Rosetta's DemoWithButler talk anim with its canm,
  ButlerExplain's ForActor one: only the scene ctrls pause the time keeper; the picture book RosettaMonologue in menu.c,
  PrologueStarSteward in map.bin), Rosetta / ButlerExplain skinned, her WaitA / WaitB idle. `rosetta` test
  (AstroGalaxy/4: 状況説明 with the book, then 天文台機能回復). ponytail: no TurnJointCtrl / talks outside demos, her
  balloon at her Chin's bind height, no BGM events, the book without typewriter / IconAButton, AstroCountDownPlate's
  digits. Seen: AstroGalaxy runs ~35 fps in that demo's camera (not investigated).
- Done, tested (agent-grand merged): GrandStarReturnDemoStarter (game.c gsr_*: ReturnDemoRailMove with brake 296 / turn 98,
  FlyWait, RushToCore at コア中心 from the GPOS chunk, Revival with the DemoAstroReturn<n> canm, the starter's actor
  cameras, the result inside the demo, fade out), StarReturnDemoStarter's grand star branch, the stars skinned with their
  ResultFly clips (PStar / GStar EXTRA models), the Luma (SpinTico) at the landing, AstroCore Revival<n> / Grow,
  AstroDomeSky's nerves with its BRK fade as a black quad. `grand` test (HeavensDoorGalaxy/1: a faked grand star 1 ->
  AstroGalaxy/4: グランドスター１帰還, the result, then ロゼッタ状況説明デモ; HeavensDoorGalaxy/2: パワースター帰還 in
  AstroGalaxy). ponytail: no MarioHair / cap hiding, no star effects / BGM / overlay. Seen: PCSX2 runs the revival's
  whole-Observatory views at ~40 % speed (EE-side logic + draw ~8 ms: the emulator, to check on the PS2).
  Only the DemoAstroReturn<n> canms of the grand star demos placed in a scenario are packed (DEMO_NAMES), and Rosetta's
  DemoWithButler canm only with ロゼッタ状況説明デモ.
- Done, tested: the Butler as a talking NPC (talkcls 5: its placement's talk, AstroDome_Butler000 / AstroGalaxy_Butler012,
  NPCActor caps 150 / 240, Butler::messageBranchFunc as the talker's branch func (Talker.branch: mBranchFunc(mNextIdx)),
  only in its Wait nerve; Talk / Wait clips). Fixed: the dome (class AstroDome) waited dead because a demo makes it
  appear (MapObjActor's rule), but AstroDome::init makes it appeared: the dome's floor and walls were missing (Mario
  fell through) outside the star return. `butler` test (AstroDome/1: Mario before the Butler, X: its talk).
- Done, tested: the story's "just" checks (gamedata.c gd_scene_start at game_init, gd_flag_is_on_just / can_on_just,
  gd_green_first_just: getSceneStartGameDataHolder), so decideNextEventForClearGalaxy queues cDemoKinopioRescued,
  cDemoTrickCometLecture, cDemoLuigiRescued, cDemoGreenStarGetFirst / Release and the KoopaBattleVs3 talk by them (to
  AstroGalaxy), and AstroGalaxy's scenario 4 is grand star 1 just got. バトラーマップレクチャー (ButlerMap skinned with Wait /
  Talk / DemoButlerMapLecture, startLectureDemo, the map at マップ表示開始's end with the time keeper paused, resetStatus;
  its talk AstroGalaxy_ButlerMap001) and バトラーグリーンドライバ説明 (startDemoButlerReport: Butler005 / 006 by the event,
  tryStartShowGalaxyMap at event 8). `astrodemo` test (TriLegLv1Galaxy/1: grand star 2 -> its return, the torch lecture,
  the map lecture with the map, the save; BattleShipGalaxy/1: the first green star -> the star return, the green driver
  explanation, the save, the fade in). ponytail: the map opens in its normal mode (no NewDomeDiscover /
  ChallengeGalaxyDiscover modes).
- **Resume here (2026-10-18 evening):** points 1 and 2 of the release list done and merged (agent-jumpout, agent-ending,
  agent-memcard, agent-map, agent-subs, agent-luigi). Tested in PCSX2: grand (AstroGalaxy/4 loads), dome (jump out,
  scenario select), luigi (talk, his star), luigiplay (Luigi in EggStar/1), prologue (subtitles), title (saves),
  map (open, list, close), ending (EpilogueA, demo, EndingA, staff roll). Fixed on the way: sound.bin's ADPCM freed from
  EE RAM after its SPU upload (main.c se_compact / pk_shrink, ~1.74 MB in every scene) and the room raised 9.01 ->
  10.4 MB (PACK_ROOM, slice_all ROOM; the Observatory was simplified to 0.7 to fit, now full); ButlerExplain packs only
  DemoWithButler; a save of another size (older format) is written over, not NAND_07; KoopaBattleVs3's clear decided
  before the optional demos. Not checked: rumble (needs a real pad), the memory card windows (MC_FAKE builds), the map's
  discover modes / GalaxyDetail picture, the PS2 browser icon. Only AstroGalaxy, AstroDome, EpilogueDemoStage and the
  Luigi galaxies (PhantomGalaxy, EggStar, BattleShip, HoneyBeeKingdom) were repacked with the new room; the rest fit as
  they were. Left: the sound packs for Luigi's SEs (sound.py --pack), a release build + ISO (disc.py: subs.bin,
  letter.bin, mappics.bin, resident_luigi.bin, the Luigi movies), then the test campaign (point 3), phase 1, sound.
  - Done, compiled only (agent-subs, 2026-10-18): movie subtitles and pad rumble. MovieSubtitles (movie.c subs_*:
    sSubtitlesInfo, CinemaSuper, Talk / TalkWait / next page, two 60 Hz steps per movie frame) drawn over the picture
    (render_picture's overlay, under the wipe) from out/packs/subs.bin (tools/lyt.py build_subs: CinemaSuper, the
    Layout_StoryDemo messages, only their MessageFont26 glyphs (msg.py font_subset_chunk), MRUM: MoviePadRumble*.arc);
    main.c movies_play loads it at the bottom of the pack region as `scene` for lyt.c / msg_get (msg_set) / the talk
    font (game_font_init), render_reserve_blocks keeps the picture's VRAM. Rumble: pad.c WPadRumble (eight channels,
    gRumblePatternTable, the 1800-step rest) on the DualShock's small motor (RUMBLE_BIG: the large one's level, 0),
    stopped at scene changes and pause; DemoPadRumbler over the movies; wired in game.c where Petari calls it (Mario's
    startPadVib, launch stars, OtaKing, DinoPackun, CocoSambo, HammerHeadPackun, TicoFat, switches, pickups, ...).
    Before testing: `python tools/lyt.py data/fs/files` (writes subs.bin beside menus.bin). Tests: `prologue` (Koopa's
    subtitles from ~65 s into PrologueA), `finalmovie`; rumble on a real pad (PCSX2 shows nothing without a rumble
    pad). ponytail: trample / spin rumbles at mario_offence (not at the message taken), no ActorPadAndCameraCtrl (the
    ActorInfo BCK rumbles), no DemoCtrlBase / StageEffectDataTable / SimpleEffectObj rumbles, no swim / slider / Foo /
    flip / ceiling rumbles (not in the port), no second WPadRumble for the pause menu, the movie text in MessageFont26
    (CinemaFont26 not converted).
- Luigi (agent-luigi, 2026-10-18), compiled only, untested: gamedata.c FindingLuigiEventScheduler (LuigiEventState
  starts at STATE_NULL 0xFF00 now: gen_gamedata.py), the EventUtil Luigi checks (gd_luigi_*), each file's Mario and Luigi
  game data (mario%d / luigi%d, the last loaded player: the save image doubled, MC_MAX 48 KB: older card saves are
  dropped); sequence.c updateOnStageResult / update per move, cDemoLuigiMissing and getOptionalDemoForClearGalaxy in both
  paths, Luigi's data starts at HeavensDoorGalaxy; game.c LuigiNPC / LuigiEvent (talkcls 6: Afraid, Normal, Event,
  OnTree, Arrested nerves, TakeOutStar as the star's declarer), KinopioAstro talks (talkcls 3) with the messenger's
  letter event, talk branches 10 (isPlayerLuigi) and 14 (Luigi results 12 / 13), MarioConst table 1 for Luigi
  (mario_const.py: MC_TABLES, MC = *mc_table); menu.c LuigiLetter (letter.bin), the pause menu's LetterButton, BrosButton
  and FileSelectInfo's Mario / Luigi state; slice.py resident_pack(player="Luigi") -> resident_luigi.bin (Luigi.arc as
  "Mario", luigiAnimeSwapTable clips), main.c loads it instead of resident.bin for Luigi's file and letter.bin where the
  letter can show; movie.c plays <name>Luigi.smv (FinalBattle, EpilogueA, EndingA) for Luigi, disc.py takes them.
  To rerun: lyt.py (letter.bin, title.bin with BrosButton), slice_all.py (resident_luigi.bin; PhantomGalaxy, EggStar,
  BattleShip, HoneyBeeKingdom and AstroGalaxy repacked for LuigiNPC / LuigiEvent), then the disc. Tests: `luigi`
  (PhantomGalaxy/1: Mario before Luigi, X talks; his star), `luigiplay` (any scene played as Luigi).
- Pack memory (2026-10-18): the Observatory ran out of pack region ("packs: no memory for ...": the heap is full after a
  load). slice_all.py's room per galaxy now leaves out the menu packs main.c loads beside it (MENU_PACKS: map.bin in
  AstroGalaxy, dome.bin, the title packs), and slice.py anim_skipped leaves out clips / canms a class never plays in a
  stage (the Butler's dome demos outside AstroDome, Rosetta's other stages' demos in AstroGalaxy, ButlerExplain's copy of
  the Butler's). main.c prints the pack region's blocks when it runs out.
- Next, in order: GrandStarReturnDemoStarter and the grand star flight; Rosetta's demos (RosettaDemoAstroDome.cpp, the picture book); anim cameras of the camera
  sheet (AnimCameraName); more dx_cast_hook classes (engine classes with type 2/3 casts: EyeBeamer, doors via their
  switches, CollectTico, FirePressureRadiate); BGM changes of the Sound sheet; the other actors stopped during demos
  (requestStopSceneFor).

**Menus and game flow (2026-10-17, before the demos):**

**(the user, 2026-10-17: "quiero que metas todo esto que falta ... para que el release sea lo mas
fiel al original"): resume here.** Everything outside the levels, after Petari (all of it is decompiled: ~35k lines;
two tables are compiled into the DOL, not on the disc: cGalaxyInfoTable, cStoryProgressTable) with the disc's
LayoutData layouts. Order by dependency:
1. Done fd5b997: scenes change in place (game_request_scene; engine/linkfile .gamedata / .gamebss reset, pack region).
   Done a287978: runtime layouts (tools/lyt.py -> out/packs/menus.bin: LYTR + TEXT + MSGS; engine lyt.c) and the pause
   menu (menu.c: ButtonPaneController, YesNoController, SysInfoWindow, PauseMenu, START; `pause` test: EggStar 1 ->
   pause -> Volver al Planetarium -> Sí -> AstroGalaxy 1). Pointer: the right stick, X decides (A). Left for the pause
   menu: the star row (game data), Luigi's letter, save before End Game, IconAButton; the stage title / counters'
   follow positions (setFollowPos).
2. Runtime layouts: tools/layout.py converts a layout's pane tree (pan1 / pic1 / wnd1 / txt1 / bnd1: transform, alpha,
   visibility, materials) and its BRLANs (pai1: RLPA / RLVC / RLVI pane tracks, RLMC / RLTS / RLTP material tracks,
   Hermite and step keys); the engine plays them like LayoutActor / LayoutManager (MR::startAnim per channel,
   MR::startPaneAnim on a pane's subtree, frame control, isAnimStopped), panes found by name (MR::showPane /
   hidePane / setTextBoxMessage...), windows' nine pieces at their animated size, text boxes from messages.
3. Messages for menus: a resident table of the System / Layout / PauseMenu / FileSelect / Scenario / Galaxy names
   labels (tools/msg.py), CustomTagProcessor's tags (numbers, pictures, player name).
4. Widgets: ButtonPaneController (Appear / Wait / SelectIn / SelectOut / Decide / End), IconAButton, BackButton,
   SysInfoWindow (Key / YesNo), wipes (WipeRing / WipeKoopa / fades), SaveIcon.
5. Progress and save: GameDataHolder / GameDataAllGalaxyStorage / GameEventFlagTable / GalaxyStatusAccessor (the
   ScenarioData.bcsv fields), the two DOL tables extracted (Petari config/RMGE01 config.yml extract: offsets in
   main.dol), save on the memory card (libmc) as SaveDataHandleSequence asks; host builds a host: file.
6. Sequence: GameSequenceProgress / StorySequenceExecutor (the next stage after a star, a miss, game over),
   LogoScene (strap / censorship screens), Title (TitleSequenceProduct: TitleLogo / PressStart), FileSelector (the
   FileSelect stage: files, Mario / Luigi icons; Mii parts left out).
7. In a galaxy: GamePauseSequence (PauseMenu, PowerStarList AllStarList), miss / game over (TooBad, GameOver wipe,
   PlayerLeft), CometRetryButton, GameStageClearSequence after a star.
8. The hub: AstroGalaxy / AstroDome objects (AstroDome, AstroDomeSky, AstroDomeGalaxySelector, MiniatureGalaxy,
   AstroChangeStageCube, AstroCountDownPlate), ScenarioSelectScene + ScenarioSelectLayout / Star (ScenarioSelect),
   StageTitle, StarReturnDemoStarter + StageResultInformer (ResultWindow), GalaxyMapController (Map* layouts).
   Done (this commit): ScenarioSelectLayout / ScenarioSelectStar / BackButton in menu.c (menu_scenario_select from
   seq_galaxy_move SEQ_SCENARIO_SELECT with no scenario: the stage left frozen, the sky and SelectPowerStar /
   SelectPowerStarEmpty from out/packs/menus3d.bin, X picks, Circle / Triangle or Volver cancel back to the stage, a
   white wipe into "<galaxy>/<n>" and a white open there: seq_set_open_wipe). `scensel` test: EggStar with star 1 ->
   Star2 -> EggStarGalaxy/2. Fixed on the way: lyt setAnimFrameAndStop is rate 0 (isStop: ended or rate 0; ScenarioSelect
   Appear never played), other languages' panes stay hidden (lang_off), simplify.py rounds its target (at 0.99 every
   small mesh lost a triangle: the select sky's quad; **every pack needs a repack** for it and for slice.py VIS
   PowerStar: frame 0, the clear shell no longer drawn over the stars).
   Done (next commit): the dome's galaxy select (game.c dome_*: AstroDomeBlueStar as gcap 4, SphereSelector, Handle,
   MiniatureGalaxy (+Holder index, AstroDomeOrbit rings), AstroDomeCameraController, AstroDomeGalaxySelector; menu.c
   menu_dome_*: GalaxySelectInfo, GalaxySelectBackButton, GalaxyConfirmLayout, GalaxyNamePlate). The blue star's
   appear switch is forced on (its lecture demo not ported). slice.py: Mini<Galaxy> draw their own model plus
   MINI_EXTRA (the factory listed the unknown one first); AstroDome repacked (slice_all.py takes a galaxy filter).
   `dome` test: grand star 1, R2 on the blue star, Good Egg opened (New), chosen, Start, Star1 -> EggStarGalaxy/1.
   A cancelled scenario select reloads the stage left. Left: galaxy pictures (ObjectData/GalaxyInfoTexture, 42 x
   256 x 72), IconComet, star number plates, the demos (lectures, Mario's jump out), comets.
   Done (next commit): the miss / game over sequences (game.c miss_event_update: EventDown, EventGameOver; menu.c
   TooBad, WipeKoopa, GameOver layouts; lives kept in the game data over scenes). Release builds (CATCHUP) and the
   `miss` test (EggStar: a miss reloads the stage with a life less, a game over goes to FileSelect/1).
   Done (next commit): title + FileSelect (menu.c fs_*: TitleSequenceProduct, FileSelector's ring, camera, sky,
   FileSelectItem planet / fellow, FileSelectNumber, FileSelectInfo, FileSelectButton Start / Delete, BackButton,
   create / delete Yes-No; whole-screen like the scenario select). tools/lyt.py writes title.bin + title3d.bin, loaded
   in FileSelect only. gamedata.c keeps six files (gd_file_*: create / delete / load / save / info, gd_image for the
   card). `title` test: A+B (X+Circle), file 1 new, Yes, Start -> PeachCastleGardenGalaxy/1. A release disc boots
   FileSelect/1 (build.sh ... FileSelect/1 disc). Left: icon select (Mii / fellows), Copy, Luigi, the date, the
   PicLogoGalaxy mask (hidden), blink / morph effects.
   Done (next commit): the memory card (mc.c: rom0 MCMAN / MCSERV, mc0:/SMGPS2/save.dat = gd_image, read at boot,
   written in steps polled by main.c) and SaveDataHandleSequence (menu.c sv_*: System_Save00 / 07, Save01 >= 120
   frames, Save02, ConfirmEndGame remind) after a stage clear (sequence.c save prompt, 90 frames into the next scene:
   untested), the pause menu's Save and Quit in the Observatory (untested), game over (tested: miss test).
   Done since (compile-only, untested in PCSX2): icon.sys + save.icn (tools/ps2icon.py from SaveIconBanner.arc
   SaveIcon00.bti on a flat quad; assets.S links them, mc.c writes them with a new save), save.dat with
   MR::calcCheckSum after the image, port 1 when port 0 has no card, NANDErrorSequence's windows in menu.c sv_*
   (boot: corrupted -> NAND_07 / System_Save05 / System_Save04; no card, unformatted, no room -> NAND_02 /
   System_Save04 -> play without saving; a save's failed write NAND_11_2, its no card / no room NAND_02; "the Wii
   Menu" is OSDSYS BootBrowser). Fake a card with `XF=-DMC_FAKE=MC_NOCARD|MC_FULL|MC_CORRUPT|MC_FAILED`. Left: the
   Wii texts (no PS2 strings on the disc), file select saves (fs_) show no System_Save01 window, browser icon unseen.
   Done (next commit): StageResultInformer (menu.c sr_*, layout ResultWindow): the star got with the galaxy and
   scenario names (message string arguments put in by msg_with_args), the count up, a new coin record, the star
   pieces into the stock; then the save prompt. sequence.c keeps the cleared stage's result (seq_set_result at the
   star's touch). `result` test: a faked EggStar clear -> AstroDome/1, the result, record, pieces, save.
   Done since: galaxy pictures in the dome's GalaxyInfo (dome.bin), file select Copy, the pause menu's follow
   positions, the galaxy map (menu.c gm_*: GalaxyMapController normal modes, GalaxyMap Astro / Grand Galaxy views
   with DomeIn / DomeOut, galaxy icons by MapPaneName (GDAT), dome icons, hover name plate, GalaxyDetail, MapButton ->
   PowerStarList pages; map.bin in the AstroGalaxy stages; opened by ButlerMap's talk (talkcls 4, untested in play);
   `map` test opens it directly). All packs repacked 2026-10-17 (simplify / PowerStar VIS fixes; 136 fit).
   Left on the map: discover / Tico / dome-lecture modes, Tico / comet / Mario icons, the list's belts / page turns,
   GalaxyDetail pictures (no room in the Observatory: AstroGalaxy streams 8.4 MB).
   Done since: MovieStarter (the prologue: a held fade for each THP movie, PrologueB -> HeavensDoorGalaxy 1; `prologue`
   test), comets (gamedata.c GalaxyCometScheduler: Petari's six timetables, sync at each move, forceToNextState after a
   stage result; the dome's confirm -> the comet's scenario decided, the scenario select's comet warning; `comet` test).
   The save format is v2 (comets): v1 saves are dropped. The disc ISO (1.15 GB) still does not boot in PCSX2 ("open
   fail SLICE.ELF;1"): OPL on the PS2 should load it; PCSX2 runs out/slice-packs.elf with host: packs.
   Done since: icon select (MiiSelect fellows, `title` test goes through it), the dome info's comet window, the save
   window over the pause menu, the pause test answers Save and Quit. Release rebuilt 2026-10-17 15:40 (out/smg-ps2.iso,
   out/slice-packs.elf boot the title).
   Done since (3feb30f): the THP movies. tools/movies.py (ffmpeg) writes out/packs/movies/<Name>.smv (MPEG-2 without B
   pictures + s16 PCM in one-second chunks, ~600 MB for all; disc.py takes them but the Luigi ones); movie.c plays one
   with libmpeg between two scenes (main.c scene_switch, game_request_movie("A,B")): memalign / free wrapped to the
   packs' region (Makefile --wrap), the picture uploaded in macroblocks to the texture cache's VRAM, paced by the EE
   Count at 29.97 fps, sound through audsrv, sInfoTable's open / close wipes, FinalBattle skippable once visited.
   Hooks: MovieStarter 0 / 1 / 2 (PrologueA -> the garden reloaded at start 1, PrologueB -> HeavensDoor 1, FinalBattle
   -> the Observatory reloaded with KoopaBattleVs3's scenario select), the KoopaBattleVs3 clear -> EpilogueA, EndingA
   (+ EndingB at 120 stars) -> the title. Tests `prologue`, `finalmovie`. Release + ISO rebuilt (ISO 1546 MB).
   Left: subtitles (MovieSubtitles), pad rumble, EpilogueDemoStage's demo and the staff roll between the movies.
   Next: the Observatory / dome demos (butler lectures, AstroDomeComet, Mario's jump out), comet / Tico icons on the
   map, Luigi; then phase 1, sound.
Then phase 1 (Good Egg vs Wii: the rim step's ground check, below), sound last. The disc ISO over ~1 GB does not boot
in PCSX2 (taken for a DVD: open fail; a CD-sized image boots); the user's way of loading it on the PS2 was asked.

**Release push (the user, 2026-10-16 night): resume here.** Order: phase 0 (done: 92f184e; videos published by the
user), phase 3 (all galaxies), phase 2 (60 fps), phase 1 (Good Egg against the Wii), sound last (may be disabled for
now). Port everything first, **no PCSX2 / route / coverage runs until the porting is finished**; every commit builds
and says it is untested. Phase 3 steps: repack every galaxy (the 8 stale 84 B GRAV packs), then the top static
classes of `out/class_coverage.md` (regenerated 2026-10-16: behaviour 84.9 %, static 8.8 %, missing 1.0 %) after
Petari, Lumas / NPCs, then the misses from the 2026-10-10 coverage run. To check in the test campaign (append as
you go): route EggStar 1-4 after the air-velocity change (92f184e); OtaKing's hit-back coconuts pass ~650 over Mario
on the rim (ota_ball_aim, Petari CocoNutBall::setVelocityToPlayer _BE: compare with the Wii).
Ported in the push, all untested (build only; check each in PCSX2 in the test campaign, in a galaxy that has it):
Pole / PoleSquare / NoModel / TreeCube (b504c11: grab, climb, handstand, jump off), Dossun (54857c5: press, carry),
RingBeamer (5028a31: group rings, JumpBeamerBeam Spread frame), SearchBeamer (0deccc6: beam joints, stop when stood
on), Gesso (ec36be2), BasaBasa / Ice (92fee2b), Jellyfish (3d84949: rail), Kanina / Red (c202214: blue 1-up given
at once), Mogu (520592e: stone, hole), Mogucchi (58e507c: rail, mounds), Metbo (2f37776), WhirlPoolAccelerator
(0aa7722: swim push, bands; jpa.py texture 8), WaterPressure (d741cb8: bullets catch Mario), Trapeze (b23375d),
Onimasu / Pivot (e6b407e), LavaStrangeRock / L / Table (9372c0f), FirePressureRadiate (5b7a98d), StarPieceMother
(45e2cc7), WaterLeakPipe (9d9fc50: Top joint height), KoopaBattleMapStair (9ea461a), EyeBeamer (15ae558: railer gated
to Patrol, beam model), BlueStarCupsulePlanet / UFO (2c8b4f2: GCapture targets), CoconutTreeLeaf (79cc555: per-leaf
KCL in kcl_query, Hit.sub), PalmIsland (393fe60), TeresaWater (ea6ff0e), FishGroup A-F (8ba6ead: rows kept without a
model), SeaGullGroup (4bec260), KirairaRail (ab0860c), SunakazeKun / TwisterSan (3b537ac: Mario bind, tornado jump
booster), Snakehead (82d7b10), Kabokuri (115d815: KabokuriFire), Pukupuku (44e061d), NeedlePlantFly (06ad5ee),
TypicalDoor family (52504dc: <class>#Open KCL), LotusLeaf (cdd9d14), MeteorCannon / IceMeramera (ec30854),
ChooChooTrain (76cc3cb: car instances, insts_cap) / LavaHomeVolcanoFlow, DesertMovingLand (4221141), BigFan
(56e57a0), ElectricBall (0846644), BombHei / launchers (3f0cbb0, 2a9496d: walker_acls), JumpBeamer (9434051: the
RingBeamer port's rbeamer 2), ArrowSwitch / Multi (110fefc, 15c552a: ArrowSwitchTarget rows kept), AnmModelObj
family (25d882c: 19 classes; MapObjActor collision on the Move joint, SKIN pad 1, Inst.kmove), SpinLeverSwitch /
LavaBreakColumn (f8b655f), ValveSwitch (4bc40ae: the screw port), DesertLandDownSwitch (a6b27c7: '<class>#Move'
KCL parts as invisible instances, Inst.kparent), Torpedo (5412934), TreasureBox* (beca05a: jet turtle / explosion).
Phase 3 porting stopped at 89.9 % behaviour (class_coverage, 2026-10-17); next is the test campaign (repack all,
then PCSX2 per class above), then phase 2. Left as static on purpose: Flag* (a cloth renderer), StringSpider / SpiderMapBlock / SpiderCoin (the
SpiderThread system), MorphItemNeoIce / Hopper (Mario forms), KoopaStatue (explosions only). New walkers go through
new_walkers[] (count / placement / model by class); their star piece reactions in update_shots. Every pack must be
rebuilt before the test campaign (slice.py SKINNED_OBJ / EXTRA / keep list and jpa.py changed; OceanPhantomCave 1
is 9.03 MB streaming, over the 9.01 budget: check after the repack).

**Test campaign (2026-10-17):** all packs rebuilt (slice_all.py repacks a scenario over ROOM at ratio 0.9 / 0.8 /
0.7; all 136 fit). Full coverage rerun on e5aeec4: 118 ok; misses only the old ones (PhantomGalaxy 3 / 6, CannonFleet 1,
BreakDownPlanet 1, EpilogueDemoStage 1); FactoryGalaxy 1 timed out once, ok alone (39 s). Fixed on the way: 38fff06
(starter drop 100 up; DeathArea SW_A / arg0 / launch rules), 290cd04 (no air-velocity rebase after a launch star, from
92f184e), 33a9cd3 (starter flight ends at rest, from d6a62ae). The vine test mode is stale (also on old engines). Next:
route EggStar 1-4, PCSX2 spot checks of the classes above, then phase 2.
Route EggStar 1-4: all four stars (2026-10-17). Note: out/boot.txt (the coverage runner's scene) overrides every
build's scene: delete it after one-scene runs.

**Phase 2, frame rate (2026-10-17):** EggStar 1 bench start view (XF=-DBENCH_STILL) 21.1 -> 16.6 ms avg (worst 25),
scripted path 16.5 -> 13.3. a5a4975: an animation's forever effects (JPA max frame 0) are made once per actor and
kept while the clip plays (Petari createSingleEmitter / SyncBckEffectChecker); Takobo's wait had piled up 200
emitters / 1200 particles; kept effects survive one update without their owner (catch-up); ocean spheres' facing
sort from precomputed triangle normals (the points don't fit the 8 KB D-cache), the face pass reuses the back's
projection (render_mesh_same). 69479ed: draw_skin caches by clip which clips have no effect / sound rows. Left (start
view): walkers 3.1 ms (Takobo ~280 us each: pose ~100 us for 11 joints, the skinned draw's per-group matrices
~175 us; a fast sincos and a binary key search changed nothing measurable, reverted), insts 2.4, ocean 2.0, logic
4.4. Next ideas: the skinned matrices block on VU0 (pvw x drw, world x drw, light) in one pass, worst-frame spikes
(draw max insts 7.6 / pickups 6.0 ms).

**Earlier (2026-10-16 morning, stopped by the user mid-investigation):** a longer Wii comparison, from the start
to the first launch star (the SuperSpinDriver under the start planet, at -4631 -17641 -16400, the bottom of the tower
that hangs under it). tools/dolphin/play/launch1.json: stick (0, -1) from g 90 runs Mario back over the wooden rim;
in the port he wraps to the underside by g 250 (up 0 -1 0) and walks inward until he stops against the tower at
-4094 -14328 -16222 from g 350. The Wii, same inputs (probe.ps1, Mario at 810B59A8): g 350 at -3802 -14219 -16207
(300 off the port), g 600 at -2292 -13628 -16389 (elsewhere). Next: probe the Wii at g 150 / 200 / 250 (with the camera,
8087B1B8) to find where the rim wrap parts (the gravity at the rim or the camera through the flip), fix it after
Petari, then go on down the tower to the launch star (a spin by it) and record both. The replay log now prints Mario's
up. The pipe on the house's roof (-5551 -12109 -17737) leads into the house, not under the planet.
**Phase 1, 2026-10-17 (launch1.json again, Wii probes every 5-10 frames, port `replay` logged every frame):** the
port started walking ~8 frames late: its standing turn (その場足踏み, stand_turn 10) skipped decideWalkSpeed; in Petari
MarioAnimator::update decides it under that clip (turning stays on while it runs), so the index is set at once and
the clip stops. Fixed: the port now matches the Wii within 4 units up to g 125 (Wii start -3303.3 -13081.9 -15352.9 at
g 93, moving from ~g 96). Next divergence: the step down off the wooden rim, g 130-145: the Wii goes down ~5 a frame
(g 125 -13130, 135 -13173, 140 -13196, 145 -13231) and nearly stops after (x -3110 at g 145, -3108 at 150, -3083 at
160), the port drops faster (g 130 -13157, 135 -13218, 140 -13231) and runs on at full speed. Look at doLanding's
branches (isStickFull / _3CA / frontDot > 6 vs the 着地 clip) and whether the Wii is walking down a slope there
(read its animation). 810B59A8 is a position copy, not Mario::mPosition (+0x208 / +0x278 / +0x71C read garbage):
Mario (Petari Mario, RMGE01, this scenario) is at 810B7E88: mPosition +0x130 = 810B7FB8, mFrontVec +0x208,
mWalkSpeed +0x278 (Wii 0.4516 at g 110 = the port's 0.452), mJumpVec +0x2D4, mMovementStates +0x8 (byte 0: 0x80
jumping, 0x40 on ground), _3BC +0x3BC, _3CA +0x3CA, _430 +0x430. The rim step: both on the ground at g 130 at the same
place and walk 0.823; from g 131 the Wii is airborne (0xA0: jumping, walk 0, mJumpVec 5.59 -2.70 6.29), lands ~g 144
and walks off again from 0 (slow start: walk 0.007 at g 145, 0.094 at 150). The port keeps him on the ground down the
steep part (grounded through g 131-150, y falling 10-23 a frame) at full walk. Next: the port's ground check against
Mario::checkGround / checkGroundOnSlope (MarioCollision.cpp 1727, MarioSlope.cpp 50: distance 60, the slope tests),
then the drop (tryDrop: walk 0, the velocity into mJumpVec) and doLanding.

**Night of 2026-10-16 (the user: comparison video, demo, short, then "continua con el resto de los detalles del port
para ps2 hasta las 7 am"):** videos/2026-10-16_cmp-goodegg-final.mp4 (Wii | PS2, same inputs), _demo-goodegg.mp4,
_short-goodegg.mp4, titles and tags in videos/youtube_2026-10-16.md. Done after Petari, each checked in PCSX2 (route
EggStar 1 star, takobo / walker / karikari / ota tests, bench 16.9 ms): 1fa6980 actors move through the scenario
opening and a 156-frame loading pre-roll (the Takobos' patrols match the Wii's RAM), ClippingJudge clipping (300,
near 500, far 10000), SpinLight on the hand; 5b05ea7 fx 256 emitters (the 128 were full: new effects failed
silently); 55ccbbd LensFlare (LensFlareDirector, BrightSun visibility against the map, ring / glow; no GlareLine,
glow without its falloff stage: FLARE_GLOW_SIZE); 8f13321 VROrbit's cloud scroll (its BTK on the Projmap SRT);
2145a5d Mario's common smokes (cSmokeTable); 6158efa JPA stripes (the spin's cyan swirl), LensFlare's two-stage
materials baked (glow falloff, GlareLine back), Mario's animation effects (flight lines, NAMED_ANIMS); 3a86604
surface sounds (KCL Sound_code -> ports 11 / 12; the KCL attribute layout changed: floor 0-5, wall 6-9, camera 10,
sound 11-14, so other galaxies' packs need a repack before their sounds are right). Bench EggStar 1: 18.3 ms (the
flights' effects); 8982dcb / 051a1b0 Mario blinks and plays his clips' eye patterns (updateBlink, setBlink: SWAP and
EYEP chunks); 72e5cac MarioWait (1800 still frames: sleep, then sleeplie). videos/2026-10-16_cmp-goodegg-final2.mp4: the comparison with all of it (cut with
tools/dolphin/align.py). Left from the comparison: the spin light's stripes drawn as sprites,
GlareLine, the glass capsule's env map, the Wii's 16:9 view (the port is 4:3), the ~44 opening frames the Wii may run
under the loading black, the Takobo meeting at g ~780 (a frame or two apart).

**Wii comparison, 2026-10-15 (the user: "compara el primer nivel con la versión de Wii ... gameplay idéntico en
ambos"; resume here):** Good Egg's sounds are all in (613da57) and route EggStar 1-4 still get their stars. The same
input timeline now drives Dolphin (a generated .dtm from boot, Gecko warp to EggStarGalaxy 1) and the port (`build.sh
replay`, host:replay.bin): see docs/compare-wii.md for the method, the calibration numbers and the differences found.
Second side by side (after d6a62ae / 619d977: landing, HUD, opening, welcome, pointer):
videos/2026-10-15_cmp-goodegg-moves2.mp4, same path to g 300 and the same end place; left in docs/compare-wii.md
(Takobo hit, sky look, the start camera at the landing, control timing after it). Old list, done: Mario's landing point after the
ScenarioStarter flight (the stone circle), the HUD (counters, life meter) and the scenario intro (name plates,
Welcome), the flower beds' rim collision, the pointer only when used; then a longer common route (to the first
launch star, SuperSpinDriver row 59 under DiskGarden) and a re-run of the comparison.

**Frame rate, 2026-10-15 (the user: "optimizarlo para que sea 60fps, o minimo 30"; resume here):** EggStar 1
bench (scripted path, `build.sh bench`) 29.3 -> 16.5 ms avg, worst 45 -> 32.6 ms; start view (XF=-DBENCH_STILL)
19.7 ms avg (logic 5.8, draw 12.1, gs 1.2), worst 29.4. Normal builds now run 60 Hz logic with catch-up
(-DCATCHUP, any build without a test mode: up to 2 logic steps a frame, draw-time clips / sounds / wipe advance
those steps): the game keeps its speed at 30 fps; at the start ~29 fps, 60 needs the start view under 16.7 ms.
Done: f0e7798 fx_anim index, ocean sphere sines / facing sort, walkers out of view skip pose / shadow / draw
(anim_advance, render_visible); 88d4bb6 catch-up loop, fx_update gravity per emitter; a420f07 walkers clipped
out of view stop moving (Petari startClipped), kcl_query over a list of collision instances; 6b78f6e mat_mul on
VU0, skinned draw matrices once a draw; 2232d91 BENCH_STILL. All checked: takobo / karikari tests as before, route
EggStar 1 star at the same frame. Bench output: draw phases (setup, skies, insts, pickups = walkers, mario, rest,
fx, 2d) avg and worst, VIF wait (~0: EE-bound, not GS-bound), pose / skin / draw_model, kcl_query, fx_anim,
walker cost by kind, game_update calls over 100 us, rest parts. Start view now: walkers 3.6 ms, ocean spheres
2.8 (render_mesh EE projection, 2 passes), insts 2.7, fx draw 1.5, mario 0.9, draw_model 3.7 total (219 calls, 68
culled), pose 1.6; logic: fx_update 1.16, update_kuribo 1.0, update_mario 0.7, obj_anims 0.5, launched pieces 0.5.
Next ideas: ocean spheres (project once for both passes, LOD by distance), anim_pose sin / cos (euler -> quat per
joint: a table or VU0), clip cache (8 slots thrash: ~7 inflates a frame), fx_update / fx_draw particle cost,
clipping for other actors (Petari: every LiveActor), draw_model per call (light_matrix, chain building), Mario's
logic. prof.c (Timer 1 sampler) does not work: EPC in the handler is the kernel's (0x81fe0).

**Good Egg, 2026-10-15 session (the first goal; only Good Egg until the user says otherwise):** EggStar packs and
resident.bin repacked with the 88 B GRAV. Done and checked in PCSX2: b4686ad zone-swap memory (OceanSpheres, anim
clip info and CocoSambo heads were allocated above the arena mark: route EggStar 1 crashed in draw_oceanspheres; now
`route` EggStar 1-4 all get their stars); 43f8cd1 camera shakes (CameraShaker vertical tasks: Mario hip drop / hard
landing, spin drivers, Dino, OtaKing, OtaRock, CocoSambo with its FallHead / Blow scene stops, HammerHeadPackun,
TicoFat), TicoFat's WipeOut screen effects, the white wipe really white (`fat`, `ota`); e804311 talk cameras
(CameraTalk for CameraNormal messages, 会話 multi-actor for CameraEvent; `talk`); 0002de2 `talk` with
XF=-DTALK_CLS=3 (Kinopio, EggStar 3). TicoFat's 喜び camera needs arg7 6: Good Egg's has -1, nothing to do.
Then bd4d04d PhantomShipBridge (skinned; waits up with SW_A, MoveA / MoveB, its Move collision on the joint:
slice.py KCL_PARTS; `BRIDGE_TEST`; 8f40a79 `orock` puts Mario on the far side: the raised bridge stands between
OceanTwinPirates' OtaRocks) and 184c1a5 environment maps (tex.env_mtx: J3DTexMtx modes 6 / 7 on GX_TG_NRM, VUMD
lit byte 2 + its matrix, VU1Env, render_env; coins, star pieces, spin drivers, pipes, power star, crystal
highlights; IndDummy materials (CrystalCage's refraction) blend kind 3: frame buffer x tint mean). Checked: `talk`
EggStar 3 (the cage is see-through), `purple` (100 coins, the star), `walker`. The first PCSX2 run after a new GS
blend state can stall for a while (Vulkan pipelines compiling): not a hang.
21ec942 env layers (tex.env_layer: PREV + K x TEXC over a base texture drawn as a second additive VU1Env group;
Dino, Tico's eyes, TicoFat, FlipPanel; OtaKing's env stages come first, not covered). The Plant climb pose follows
Petari (base matrix up along the rail, GrowPlantHangUp swings his body out from its frame 18: SMG's spiral climb);
`vine` with XF=-DVINE_CLOSE puts the camera 450 from him.
cfde7b6 layouts (tools/layout.py: BRLYT pic / window panes with their TPL textures, nine-piece frames, alpha down
the pane tree, groups; LAYO in the FONT chunk): TalkBalloonEvent and SignBoardBalloon drawn from them (`talk`
EggStar 1 SignBoard and Tico checked). 6b89acc TicoFat's Info: InformationPlanet in InformationWindow until A
(`fat`). The fullness meter needs BRLAN (StarPieceTargetCounter slides in from x 500 in Appear; the meter's fill
is a masked texture animation): next, a brlan reader (pai1: RLPA pane SRT / alpha at a frame, RLTS texture SRT).
a86f326 the fullness meter (counter at its Appear's end, the meter's frame at the pointer; its masked fill not drawn).
Regression 2026-10-15: `route` EggStar 1-4 all get their stars with every change above.
The meter's fill done (checked in `fat`: right half, then left, clockwise to a full disc in the reticle): layout.py
emits the masked panes (LayQuad fill 1 + k, white texture) and bakes static texture SRTs (the reticle frame: scale 2
mirrored, it drew a quarter); game.c meter_fill turns Meter.tpl by count.brlan's keys at FullnessMeter::setNumber's
frame and draws the half MeterMask shows; render.c Quad vw / uh: skewed quads as ST triangle strips (UV is unsigned:
rotated corners fell off the texture). ponytail: Shine / Flash animations.
The event balloon's beak after Petari (TalkBalloon::updateBalloon / TalkBalloonEvent::updateBeak; checked in `talk`
XF=-DTALK_CLS=3 EggStar 3: it points at Kinopio): layout.py masked panes are generic (any picture whose material has
a mask texture: the rectangle the mask shows through its SRT 1, coordinates before the SRT 0 rotation, its centre and
translation in LayQuad, now 32 B), game.c lay_turned draws them turned (the meter by count.brlan, the beak by
beak.brlan's -50..50 at the Beak frame aimed at the talker, 10-frame hysteresis; hidden off screen or above y 120).
Known: `talk` (class 1, EggStar 1) no longer reaches its SignBoard (it picks row 98, 2800 off, Mario stuck against
the ground: before these changes too); the Kinopio variant works.
Sound effects started 2026-10-15 (phase 0c's design: waves in SPU RAM, the JAudio2 sequences run on the EE):
3d83540 tools/sound.py (an offline renderer after Petari's JAudio2: BAA, BSTN / BST / BSC, IBNK v1, WSYS + AFC,
JASSeqParser / JASTrack / JASChannel / JASOscillator; every Good Egg SE renders; WAVs in out/sound for listening);
e939d89 sndvoice.irx (engine/iop/sndvoice: one SIF RPC a frame with a batch of libsd voice commands, answering ENDX;
ADPCM upload; audsrv keeps its stream), se.c; 0aa40a1 se_seq.c (the sequencer in C on core 0's 24 voices) and
sound.bin (`sound.py --pack`: the SEs game.c names, their waves at caps scaled to fit 1.85 MB, se_ids.h); baa3b5a
Mario's sounds (mario_sound = Mario::playSoundJ over mario_snd.h from MarioSound.cpp; MarioJump.cpp's calls: jumps,
hip drop, landings); d1112e7 animation sounds (.bas of MarioAnime and Good Egg's actors via draw_skin: footsteps,
Dino, Kinopio...). Checked in PCSX2 by voices in use / ENDX (`snd`, `route`, `walker` log `se:` lines), not by ear:
the user should listen. Then (all after Petari's call sites): 769bc7d system sounds (pickups, star, shots, TicoFat's
meter / gifts, talk A button / start / balloon open / close / page), db8ab7a Mario's spins / damage / life and the
launch stars, 5af640d Kuribo, b072583 Takobo / Karikari, 4954408 breakables / ItemBubble / coin pops, 7010b10 sound
packs per scenario (EggStar caps 14-16 / 10-11 kHz), 78c3098 DinoPackun, 7a7d9f1 OtaKing / magma / coconuts (`dino`,
`ota` fights still end with their stars). Next for sound: TicoFat, Tico / Kinopio talk sounds (startTalkSound by
message), KuriboMini, PackunPetit, HammerHeadPackun, Petari, CocoSambo, KillerGunnerSingle, OtaRock, Plant, Butterfly,
NeedlePlant, CollapsePlane, QuestionCoin, BenefitItem, StageEffectDataTable movers, Mario's remaining table keys
(swim, slip, wall, hang...), ports 11 / 12 for the floor's sound code (footstep surfaces), JAIAudience 3D, voice
stealing by priority. References: docs/jaudio2-formats.md (the JAudio2 formats and rules, from Petari's
JAudio2 decomp), docs/goodegg-sounds.md (every Good Egg class's Petari sound calls, Mario's table, the .bas tables). Known: `talk` (class 1) no longer reaches its SignBoard (Mario stuck 2800 off, before
these changes too).
Left for Good Egg: sound (see above), OtaKing's bath
rim crevice (only from a test's artificial drop), the short (stretch) balloon's layout (no Good Egg message uses it).

**Parked 2026-10-14 (the user's call: Good Egg first), resume later:** the coverage-run session stopped mid-work.
f8ff9e6 (untested, committed as it stood): gravities follow their switches (GlobalGravityObj::updateSwitch; SW_SLEEP
not honoured), Shadow / Magnet gravity types left out, negative Distant keeps the default, cancelling pulls give no
direction. GRAV records grew to 88 B (OBJS row): the full repack was killed partway, so the packs of Phantom,
ReverseKingdom, SandClock, StarDust, TearDrop, TeresaMario2D, TransformationEx and TriLegLv1 are still 84 B (stale,
broken with this engine); rerun `python tools/slice_all.py data/fs/files out/packs 6`, run the host tests
(engine/test/run.sh, slice.py selftest), then the coverage run (out/coverage.csv held 110 of 136 when stopped).

**2026-10-14 session (build only, nothing run: the user's call; test all of it first next session):** the video
fixes below were tried blind (b935237: the Plant's front kept orthogonal as makeAxisUpFront does, the only
difference from Petari found statically; demo_star takes the nearest shown star, no 3000 limit; game_demo_ota
picks flat rim ground only), then c's BTK at run time (79e5410: tex.btk, slice.py BTK chunk, anim_btk, VU1 UV
matrix at VU mem 5..7; EggStar packs and resident.bin repacked; OtaKingMagma, ElectricRail, CocoTwin,
DorayakiFortressPlanet scroll), drop shadows (a9c2f2e: render_shadow disc, draw_shadow after ShadowController,
Mario and the walkers), WipeFade (9ad2d54: TicoFat), actor event cameras (e1a4c0b: camera.py "<actor>固有<event><set>",
camera_actor_start; Dino ダメージ, Plant 出現デモ / 掴まり, TicoFat 変身 / 飛行), animation-driven effects (34f49ac:
AutoEffectList rows with AnimName, fx_anim from draw_skin; resident.bin +95 KB), Dino's footprints (c43f791),
Butterfly colours (5ba9db0: slice.py BRK_ARG, "<class>~<frame>" models), named effects (ca83e30: fx_named;
KillerGunnerSingle, ItemBubble, OtaKing, OtaKingMagma, CocoSambo, Dino's Hit / TailDrag). Good Egg packs and resident.bin
repacked (the disc image is stale). Check in PCSX2: `vine` (Mario's pose on the stalk, its cameras), `dino` / `ota`
TEASER demos (Dino's damage camera, foot smoke), `fat` (wipe, cameras), lava / rails scrolling, shadows on slopes,
no other model's UVs broken (the microcode change touches every draw), particle counts with many walkers.
Checked 2026-10-15 in PCSX2: `vine` (grows, Mario spins up it and jumps off its top, over and over; the camera is
far, his pose on the stalk not judged), `fat` (talks, 100 pieces, its flight camera, wipe, planet D; the flight
camera looks steeply down where the sky dome is dark: black there, the sky is drawn), `ota` (rallies, hits,
LavaColumn drops, smoke), `dino` (fight, camera, the star taken), `walker` (Butterfly colours, shadows on flat
ground), no broken UVs seen. Fixed: JPA tiling (05c34d3, BSP1 bits 25 / 26: UV 0..2 by the BTI wrap; smoke showed a
hard-edged quarter). Seen, not fixed: the TEASER `vine` demo walks Mario into black hole 364 (video only); the
DropOfWater drops are pale capsules (env-mapped material: no texgen); OtaKingMagma is flat pale yellow (its
material / lighting), so its BTK scroll cannot be seen; TicoFat pale (lighting).

**Where the 2026-10-12 session stopped (resume here):** items a and b are done; c's MarioPress is in (build only,
unverified: checkVerticalPress / setPress after Petari, side presses not); c's talk / messages are in for Good Egg
(checked in PCSX2: `talk` EggStar 1 SignBoard + Tico, `fat` EggStar 2 TicoFat's talks to its planet). 60 fps: one
logic step per frame is Petari's 60 Hz (the game ran at half speed at 30 fps); gravity bounding spheres, cached ups
(pickups, walkers), per-type ambient effects and shared plant poses took Good Egg's bench from 23.4 to 12.6 ms
(worst 17.6). Next: the short talk balloon and Kinopio (EggStar 3) unchecked, then the rest of c. EggStar
1-4 `route` got their stars before the a commits below; host tests pass (EggStar packs repacked 2026-10-12, the other
galaxies' are older: item d). The user's last instruction: finish item a **without running the PCSX2 tests** (build
only), so these a commits are unverified in PCSX2: slope slide (550f1d1), Plant groups' clips (members posed by their
nerve's clip, turned at random), QuestionCoin's throw (bound 3 steps at the binder, then its Y x arg0),
CollapsePlane's collision shrink (makeEqualScale's mean), OtaKingMagma's collision + Mario's damage floors (`ota`,
`route` 3 worth a run). Order: first every improvised part, then the missing systems. Left, in order:
  a. Improvised: done. Moved to c, as they need a system: TicoFat / Tico talk (talk), OtaKingMagma's BTK and Rock's
     Size BTK frame (BTK at run time; Rock's only scales its environment map: no texgen in the renderer), the
     walkers' shadows (shadows).
  b. Classes of Good Egg: done (KillerGunnerSingle, ItemBubble, OtaRock, TakoBarrelA, HammerHeadPackun, Plant,
     Petari, PhantomShipHandle / Propellers, StarPieceFollowGroup, CoinReplica, PowerStarHalo / ZoneHalo,
     BenefitItemInvincible). The rest of the EggStar 1-5 classes game.c does not spell are planets (planet table),
     SimpleMapObj / SimpleEnvironmentObj (static or their own-name BCK: DropOfWaterCore, MysteryGravityRoomBridgeA,
     ReverseGravityTowerInside, AsteroidB), generic railers (RGTowerPressGroundA: RailMoveObjPress, only its body
     sensor's press type differs; BroadBeanMoveStepA / B, SideSpikeMoveStepA), areas (camera, sound, bloom, messages,
     light: item c) or need item c: SignBoard / LuigiEvent (talk), DimensionAir / HomeAir (TEV rim material, NO_DRAW),
     ShootingStarArea (RandomEffectObj: random effects in an area). The other Plant grows on its PackunPetit's dead
     switch 4. Next is a.
  c. Systems: talk / messages done for Good Egg (tools/msg.py: TALK per scenario with the reachable FLW1 nodes and
     messages of its MessageId rows and Common_ talks, FONT in resident: messagefont26 / picturefont atlases, UsSpanish
     by msg.LANG; game.c: TalkNodeCtrl / TalkMessageCtrl / TalkDirector / TalkState / balloons / IconAButton after
     Petari, the balloons flat panes at their BRLYT places; SignBoard, Tico, Kinopio, TicoFat use it; ponytail: no
     window textures / beak / brlan curves, no talk camera, no sounds, no yes / no selector, no LuigiEvent),
     BTK at run time, shadows, wipes (WipeFade), actor cameras, animation / named effects, footprints and BRK-by-arg
     colours done 2026-10-14 (unrun; see above). Left for Good Egg: real lighting (TicoFat's pink), bloom models
     (OtaKingMagmaBloom), TicoFat's FatRed / 喜び camera / screen effects, sound. (OtaKing's LavaColumn / AngrySmoke / Appear are animation-driven: fx_anim covers them.) Star piece colours done 2026-10-15 (bc84fdb, checked in
     `fat`: slice.py MAT_COLOR "StarPiece@k" in resident.bin, material colour 0 = initColors[k] plus the environment
     map's mean (no texgen); placed arg3 / random, groups random, StarPieceDirector's in turn). Next: real lighting.
     Real lighting plan (2026-10-15, after Petari LightFunction / LightDataHolder / LightZoneDataHolder /
     ActorLightCtrl / LightUtil / SceneNameObjListExecutor cDrawBufferListInitTable):
     data: ObjectData/LightData.arc LightData.bcsv rows (AreaLightName, Interpolate, Fix, and for Player / Strong /
     Weak / Planet: Light0 / Light1 {Color RGBA, Pos XYZ, FollowCamera}, Alpha2, Ambient RGBA), Light<Zone>.bcsv
     (LightID -> AreaLightName; -1 the zone's default), LightCtrlCube areas (arg0 = LightID, ZoneLightID). The stage
     default (mDefaultAreaLight) = zone 0's LightID -1 name (else the first row, デフォルト). MR::loadLight(type):
     Strong / Weak / Planet from the default area light; Player through its ActorLightCtrl (area by position, blend
     over Interpolate frames, 30 default). Light type per class: its connectToScene* draw buffer ->
     cDrawBufferListInitTable (Planet / MapObj / ClippedMapParts: Planet; NPC / Enemy / Ride / *StrongLight: Strong;
     *WeakLight: Weak; Player / PlayerDecoration / CrystalBox: Player). GX: diffuse clamp, attenuation off (lights at
     1e5 are directional), FollowCamera positions are in view space, else world; channel = ambient + sum lights.
     Engine plan: A) slice.py vu_groups writes per unique vertex normals (V4-8) for lit materials and leaves their
     colours unshaded (lit flag + gain 1 / 2 from bake's RAS 1 / 0.5 choice), BATCH 60 (7n + 6m + 2 <= 496); each
     matrix carries 2 more qwords, the two light directions in its local space (CPU: R^T l), and the draw's light
     colours + ambient sit at VU mem 8..10; vu1_tex.vsm: colour x gain x clamp(amb + sum max(0, n . l_i) col_i).
     B) light type per class (a table from the classes' connectToScene* calls). C) LightCtrlCube areas and the
     player's ActorLightCtrl blend. Then a full repack (VUMD changes).
     Done 2026-10-15 (d9c94d7; A, B, C; checked in PCSX2 `walker` EggStar 1: smooth shading, Mario and walkers lit;
     host tests pass): tools/light.py (LGHT), tools/lighttype.py -> light_types.json (TLGT), VUMD lit byte + normals,
     BATCH 60, VU1Lit program, VU mem: double buffers from 16, UV matrix 8..10, light colours 11..14. Full repack
     2026-10-15 (the disc image is stale). ponytail left: Alpha2 / coin specular / point lights, non-player actors
     switch area at once, bake gain heuristic (RAS 1 or 0.5) still decides the texture's level.
     TicoFat's pink done (d747526, checked in `fat`): slice.py BRK_STEPS "TicoFat~0..3" (FatRed frames 0 / 20 / 39 /
     59), game.c fat_model by setScale. With it: materials whose RAS is CLR0 get per vertex the TEV at their CLR0
     (ras_colour, textures read 1) and the texture divided by that factor at the mean (exact for TEX x f(RAS):
     PeanutPlanet, the egg planets); it changed every pack (full repack 2026-10-15). Non-separable TEVs (OtaKingBath's
     ColdLava adds other textures) keep the bake at the mean CLR0 and CLR0 / mean in the vertices (slice.separable).
     Bloom done 2026-10-15 (checked in `ota`): render.c bloom_pass after BloomEffect (bloom models into the frame's
     alpha only, frame x alpha to a 160 x 56 quarter, sL1 / sL2 blurs, added at the BloomArea intensity; VRAM 112 KB
     for its buffers, vram_need default 2304 KB), game.c bloom_update (ImageEffectArea, 1 / 15 fade, 0.1 approach),
     "<class>Bloom" models (PlanetMap::initBloomModel) and OtaKingMagmaBloom. ponytail: scene colour under the bloom
     models, no threshold, OtaKingMagmaBloom unposed. TEASER vine demo fixed (4d186b8: Mario on the ground beside
     the stalk). The "pale capsule" was DropOfWaterCore (opaque stone); its water is OceanSphere, done 2026-10-15
     (b6cce1f, checked in `swim` EggStar 1, now on its biggest OceanSphere): game.c os_build / os_point /
     draw_oceanspheres after OceanSphere.cpp, render.c render_mesh (EE-projected textured triangles), jpa.py bakes its
     face and env textures into resident.bin (fx_ocean_tex). ponytail: one texture sample for the face's two stages,
     culling by facing, spheres behind the camera or past 30000 skipped. Next: item d (coverage run) and the disc
     image, then the rest of Next.
     MarioPress done (MarioPress.cpp checkVerticalPress, setPress 0 / 4 after Petari: press objects are the
     RailMoveObjPress classes; Dossun / RailBlock / TripodBossFixParts are not in the port; checkSidePressPre /
     checkSidePress need front / back walls and face velocities the port's collision lacks), talk / messages, sound effects, real lighting, wipes, multi-actor cameras (Dino damage camera),
     footprints (FootPrint decals), looping / attached effects (Smoke trails, Glow), BTK / BRK animation at run time
     (lava, water, per-instance colours: Butterfly arg0), bloom models, shadows.
  To fix (seen in the 2026-10-12 video demos, `TEASER=1` builds of talk / fat / vine / dino / ota):
     - Plant (beanstalk) climbing: Mario looks glitched while he climbs / scales it (his pose on the stalk); the
       clip was left out of the video. Nerves, constants and isMsgUpdateBaseMtx match Petari; the front is now
       written back (b935237). If it still looks wrong, compare the GrowPlant* clips' root against Petari's player
       base matrix (the stalk's centre line is Mario's origin).
     - OtaKing's bath (EggStar 3): Mario dropped on the rim ends inside the rock (the crevice below), the camera
       with him: the fight could not be recorded naturally (game_demo_ota).
     - game_demo_dino does not take the PowerStar after the down (demo_star finds nothing to walk to).
  Known: the skinned-object anim pool (MAX_OBJ_ANIM 40) can be full at a rebind, leaving an inst without its Anim
     (in->anim NULL, drawn and posed static); OtaRock re-asks every frame (obj_anim), others should too (KillerGunnerSingle).
  Known: damage floors (Death 1, DamageNormal 4, DamageFire 10, DamageElectric 15) act on the .pa codes: packs older
     than 2026-10-12 (raw .pa indices) can kill or hurt Mario on ordinary ground until repacked (item d).
  Known: KCL prism attributes are now the .pa codes (slice.py kcl_codes: Floor_code bits 0-7, Wall_code 8-11,
     Camera_through 12; collide_n ground_attr); packs older than 2026-10-12 still hold raw .pa indices (item d), so
     their floor codes are wrong until repacked. Mario's slope slide is MarioSlip.cpp (isSlipFloorCode as decompiled:
     all but NoSlip / Sand / water bottoms slip; it is consistent, not inverted); `slip` tests it on DiskGarden's Slip
     floor. The old `slope` mode (Gateway face) is stale: Mario never lands there.
  Known: resident.bin now holds PlantStalk.bti after the WaterPlant textures (jpa.py): the disc image needs it rebuilt.
  Known: `route` (EggStar 1 / 4) logs TLB misses in rail_at (a rail with no points read, p NULL) while it weighs
     launches; harmless there, not traced.
  Known: our collision can hold Mario airborne in a crevice between faces too steep for ground (EggStar 3 bath
     rim, seen in `route`: jumping, nearly still); Petari's Binder would slide him out.
  Known: the camera goes to (0, 0, 0) in some zones (Factory 1 `hip`, CannonFleet 1 `spin`, before part 2 too): XZ_PARA
     there, likely a zero zone matrix in zone_pose's to_world (game_debug now prints camtype).
  d. Full repack of every galaxy (PATH record, FX ids, ANIM / SKIN changes), then the coverage run (task 5.3).

0. Star pointer on the right stick (agreed with the user): cursor, GCaptureTarget, shots, TreasureSpot, freeze done;
   left: pointer effect sprite, railed GCaptureTargets (objinfo rows: no MapPartsRailMover columns).
1. Look: more effects (child particles, rotation, other field / shape types; Mario's dust, on his joints).
   Mario has SpinLight, HipDropFlower and Damage (`mario_fx`).
2. More switch sources and users: Kinopio / Tico.
   More power star declarers (`STAR_DECLARERS` in slice.py, then the origin in `star_pos`): bosses, Tico
   collecting (チコ集め), Kuribo / SkullShark baby "all dead" checkers, NPC events; PowerStarAppearPoint groups.
3. Lumas / NPCs (static models today).
4. More classes by placement count (`out/census.json`, `out/class_coverage.md` top static, 2026-10-09: behaviour 70.9 %,
   static 12.3 %, missing 8.3 % of placements, 2026-10-10): CoconutTreeLeaf (BeeFlowerHover still lacks Bee Mario); SurfRay and Begoman* wait: Petari has
   their constants commented out (no values); SpiderCoin needs the 2D spider threads.
5. Vertex alpha in VUMD (rgbi has no room: the 4th byte is the index) for SphereAir-like fades.
6. Task 5.3 gate: 2026-10-10 run after the classes above: 114 play clean, 10 miss, 0 timeouts, 12 hidden stars left
   out (`out/coverage.md`), worst frame 149.8 ms (CosmosGarden 2). Earlier the same day: 106 clean, 16 miss, 2 timeouts.
   Fixed on the way: Mario starts at MarioNo 0 of zone 0 (Petari cInitializeStartIdInfo(0, 0); scene_start took the
   first start of zone 1, a sub-zone's, in 100 of 135 scenarios); the first load also takes what streaming wants
   around the start, `soon` zones are urgent while Mario is off every full model (OceanRing 4 / 6); black holes leave
   Mario alone in a launch star's flight and a miss ends the flight; the cover test takes a shown launch star landing
   by something that is not an area or a gravity; PhantomShipBridge drawn and collided lowered (slice.py POSE: MoveA's
   last frame, move.kcl at joint Move merged by kcl_tris / kcl_build, a one-block KCL writer: KoopaJrShipLv1 1).
   AstroDome 1-6 fixed (slice.py ASTRO_MODELS: AstroDome / Sky / Entrance / StarPlate take their dome's model by arg0,
   AstroMapObjFunction::getModelName). Left: FileSelect / EpilogueDemoStage (menus);
   SurfingLv2 1 starts on a SurfRay (not done); Phantom 6: the cover test's launch star lands by another scenario's
   planet; boot hangs reading a pack (SandClock 1 / 3 in batches, the fluff build 3 / 3): one big host fread never came back; reads are now 128 KB at a time (3 / 3 fine since);
   single misses after the cover test's flight or by enemies (CosmosGarden 5, StarDust 5, BattleShip 3, CannonFleet 2,
   HoneyBeeEx 1, CocoonEx 1, BreakDownPlanet 1). Earlier: class weights (`out/class_coverage.md`); left: videos.
   Blocking zone loads (a zone wanted before its prefetch ends) are the worst frames (HoneyBee ~0.4 s).
7. Last (the user's call): sound effects (AFC -> ADPCM), music on the disc (streams in the ISO), ChangeBgmCube / RestartCube BGM changes.
- SpiderThread (feat/198-tomb-spider, 2026-11-05): MapObj/SpiderThread*.cpp in game.c sth_* (update_spider_thread /
  sth_draw): made at the scene's TombSpider (TombSpiderEnvironment's initSpiderThread at its place), 8 radial lines x 8
  main points, anchors, 64 circle parts, 1101 points; springs, near-point pulls, wind (battle / chance / battle end),
  pointer plucks (R-stick cursor speed), actor touches, hangs, cut. SpiderCoins bind to their nearest circle part point
  (spider_coin_web). API for SlingShooter / TombSpider: sth_appear, sth_start_battle / _chance / _battle_end,
  sth_start_actor_bind, sth_send_msg (STH_HANG_START / END / APART), sth_hang_pos, sth_touch_actor, sth_try_push,
  sth_pos_z, sth_pause_off, sth_on_bloom; sth.cancel (ACTMES_HANG_CANCEL's actor). Test `tomb` (StarDustGalaxy/3):
  the web appeared, the camera face on, touched every 120 frames. ponytail: untextured strips (no SpiderThread.bti /
  Indirect.bti warp), no bloom pass, the pull level SE without its params, no 2P pointer, getPosZDiff assumed.
- SpiderAttachPoint (feat/198-tomb-spider, 2026-11-05): Ride/SlingShooter.cpp in game.c sls_* (update_sls, Mario's
  sls_try / sls_hold before the SpaceCocoon in the move chain): bound to its web point at load; Mario touching its bind
  sensor (80 at the web's Z) is bound (Land SpiderCocoonLand, Wait), the pointer on it (210 at 50 up) with A hangs it
  (Aim: the pointer on the web's plane, 0.1 a frame, at most 300; the web point follows: sth_hang_pos), A let go 100 or
  more off launches it at 45 (Attack: 120 frames or a map plane after 10; CocoonFly), Square cancels (Spin2nd), every
  nerve, sound and event camera name ("プレーヤー射出者[ウェイト] / [狙い中] / [攻撃中]", camera_event_named). API for
  TombSpider: sls_attacking (its attack sensor, 100), sls_attack_hit (attackSensor after ACTMES_SLING_SHOOT_ATTACK:
  broken / pass through / last damage), sls_enemy_attack, sls_msg (SLM_DEMO_START / BATTLE_START / RUSH_CANCEL).
  Test `tomb` from 400 frames after the landing (XF=-DTOMB_AIM=n frames of aim): bound, Wait, Aim 300 off, launched,
  the flight ends on the arena's inner wall (y -29206 down / -26102 up). (Mario then drifted 2450 out along +Z with
  no planet there: TombSpider's planet collision, below, holds him in the web's plane.) ponytail: Kinopio riders, 2P pointer, the
  drag SE's volume, the cameras' CameraTargetMtx (player-targeted here), map parts taking its attack, shadow.
  Repack: StarDustGalaxy (jpa.py NAMED SpiderThreadAttachPoint, Mario's SpaceCocoonBlur; its sound.bin).
- TombSpider (feat/198-tomb-spider, 2026-11-05): Boss/TombSpider*.cpp in game.c tsp_* (update_tsp / tsp_draw):
  TombSpider's nerves (WaitPlayer: Mario within 6000 starts ゲートオープンデモ; DemoGateOpen: Mario puppeted from 7000
  along Z through the gate to the floor, the web appears, the planet's BattleStart; ActionCocoon: a launch breaks the
  cocoon; 出現 (the planet's Appear CANM "tspdemo/appear"), Battle1stStart (BGM BOSS_03_A), JumpToPlayer; Action1st;
  １回戦終了 (Battle2ndStart CANM, BOSS_03_B at 180, 25 star pieces); Action2nd; 死亡 (Death CANM, the web cut,
  BattleEnd, SW_B, SW_A, the power star from its Body)), TombSpiderActionBase / 1st / 2nd / Cocoon / StateSwoon with
  their constants, TombSpiderSensorCtrl's 17 sensors (eye / hip / glands / vital spots at the player's Z), the sling
  messages (ATTACK / IS_BROKEN / PASS_THROUGH / IS_LAST_DAMAGE: sls_attack_hit), the acid attackers on Mario or his
  attach point (sls_enemy_attack), TombSpiderGland / VitalSpot nerves on their joints (initFixedPosition), the acid
  effects, thread attachers (tryPushSpiderThread on 7 joints). TombSpiderEnvironment's planet is an instance with its
  KCL (slice.py EXTRA TombSpider: planet, cocoon, gland, vital spot, all skinned; CANM_ARC tspdemo; declarePowerStar).
  Test `tomb` (StarDustGalaxy/3, XF=-DPACKS_OVERLAY=wt-boss2; -DTOMB_WEB the web alone): the gate demo, a launch at
  the cocoon, at the hip, the three vital spots, both phases, death, star taken (f ~4400). BossBgmID_TombSpiderA / B
  are BOSS_03_A / B (SoundUtil.hpp). ponytail: BRKs (Battle1st / 2nd colours, the
  cocoon's and vital spots'), BAS sounds, light ctrl, the planet's low LOD, the cocoon's push (Mario moved out of its
  sensor), SpaceCocoonBlur in the gate demo. Repack: StarDustGalaxy (slice_all.py, jpa.py NAMED TombSpider /
  TombSpiderGland / TombSpiderPlanet, its sound.bin).
- BossStinkBug (feat/boss-stinkbug, 2026-11-05): Boss/BossStinkBug*.cpp in game.c bsb_* (update_bsb / bsb_draw): the
  sequencer (WaitStart on SW_A, OpeningDemo, Ground, FlyDemo, FlyLow, AngryDemo, FlyHigh, FinishDemo), every action's
  nerves and constants (ActionBase update*, BossStinkBugFunction moveRail / regainToRail / turnRail / setFallVelocity),
  its rail 0, BGM StinkBugA / B, star pieces 8 / 16 (declareStarPiece 24), its three collisions as instances on the
  Body joint (BodyGround / BodyHipDrop: slice.py KCL_PARTS), hip drops, the shake-off when Mario stands on it, the run /
  fly into Mario (mario_wall_inst: Mario's wall instance), 16 bombs, the demos (pd, Mario at BossStinkBugDemo's
  MarioPosition playing BattleWait, the dummy's CANMs "bsbdemo/*"), the power star from its place, SW_DEAD.
  StinkBugSmall: SW_A ForceFall, SW_DEAD instead of its pieces, star piece reaction only in isNrvEnableStarPieceAttack.
  Test `bsb` (HoneyBeeKingdomGalaxy/3, XF=-DPACKS_OVERLAY=wt-boss2): started, a hip drop in each phase, its star taken.
  ponytail: leg IK, BAS sounds, fly SE volume / IIR, the wing's BTK / BVA, BaseMatrixFollowTarget, shadow; StinkBugParent
  not ported (left in the class_make list). Repack: HoneyBeeKingdomGalaxy (slice_all.py + its sound.bin).
- Star return demos' BGM (#204, 2026-11-05): GrandStarReturnDemoStarter exeMove STM_FIRST_ASTRO / STM_SECOND_ASTRO,
  exeWaitDemoEnd MBGM_GALAXY_24 / STM_ASTRO_OUT*; StarReturnDemoStarter's AstroGalaxy overlayWithPreviousScreen(3) and
  endStartPosCamera. Seen with `grand` (HeavensDoorGalaxy/1 + the AstroGalaxy overlay). No repack.
- StrayTico's LauncherCamera (#206, 2026-11-05): exeLauncherCamera 400 behind Mario along the camera Z while a launch
  star flies him, height 150, friction 0.97. `stray` (FactoryGalaxy/2) still brings the CollectTico star. No repack.
- TicoFat leftovers (feat/ticofat, 2026-11-05): デブチコカメラ (camera_prog_start at its place, 100 up, 1300 .. 1680 in
  front by scale, 120 frames; again per piece eaten; ends at full), guidance / pointing / meter only after startEat,
  not full, not invincible; arg7 the StarPieceAlmsStorage slot (gamedata.c gd_alms / gd_alms_add: fed before -> dead
  at init with SW_A on, After / Meta add arg1), 喜び camera for arg7 6, Meta now turns SW_A on; TicoFatGoodsStarPiece
  goods at StarPieceL / R (slice.py EXTRA / SKINNED_OBJ; ..Far beyond 2000); reactions through npc_react (Kinopio's
  NPCActor code made shared): SE_SV_TICOFAT_TRAMPLED / POINT, SE_SM_TICOFAT_SPIN. `fat` (EggStar 2) still eats 100,
  flies, its planet. ponytail: goods' BPK colours, Reaction clips, _DB voice, isPlayerFlying. Repack: slice_all.py +
  sound.py for EggStar, BattleShip, Factory, HellProminence, OceanRing, SandClock, StarDust.
- TicoShop (feat/ticoshop, 2026-11-05): talkcls 11 on the TicoComet code (tcm: need arg0 / 30, gifts every 100 /
  need), Common_TicoShop000 (msg.py COMMON), events 3 / 4 the choice, its kill node the Demo nerve (Demo, META_ITEM /
  META, SMOKE, the chosen 1-up / life up given at once), TicoShopGoodsOneUp / LifeUp goods at StarPieceR / L (Shake);
  TicoComet / TicoShop reaction voices (npc_react). Test: `talk` XF=-DTALK_CLS=11 (KoopaJrShipLv1Galaxy/1, 50 pieces):
  30 eaten, Comprar, the demo, life up. ponytail: no popping mushrooms, Eat0..2 growth. Repack: slice_all.py + sound.py
  for KoopaJrShipLv1Galaxy, ElectricUfo / HellLavaFloating / PhantomNest galaxies (their TicoShop zones).
- Rosetta's BGM events (feat/6-rosetta-bgm, 2026-11-05, closes #6): eventFunc 0 / 2 unless BGM_FLYING_A plays:
  setNextStageBGM BGM_SENARIO_SEL_3 + stopStageBGM(30) / STM_ASTRO_OUT_3 + stopStageBGM(60); game.c bgm_next
  (AudBgmMgr::mNextBGM, started by game_bgm_tick once the stage stream stops). Test: `talk` AstroGalaxy/1 XF="-DTALK_CLS=9
  -DROS_BGM_TEST" (events 0 at f 600, 2 at f 1500: SEQ_senario_sel_3, SMG_astroout03_strm after the fades). The
  StarPieceCounter's Flash / Wait stay engine gaps (no runtime per-pane brlan in lyt.c; noted at spc_*). No repack.
- Static classes, first half (statics agent, 2026-11-06): engine/src/statics.inc (#included by game.c, st_*: st_update
  after update_gaps, st_draw in the world pass) ports the placed classes class_coverage listed as static.
  Flag (#329): Flag.cpp's cloth (SwingRopePoint rows, wind, random gusts, light colours, SE_OJ_FLAG, the stick) for
  Flag / FlagKoopaA / B / FlagRaceA / FlagKoopaCastle / FlagPeachCastleA / B / C / FlagTamakoro; slice.py TEX_ONLY
  gives their archives' lone .bti as an empty-group model (its texture); render.c render_mesh_vc (a colour a vertex,
  blend 3: blended with depth writes). Test: plain build XF="-DST_FLAG_TEST=k -DPACKS_OVERLAY=wt-states" (the camera
  on flag k): PeachCastleGardenGalaxy/1, KoopaJrShipLv1Galaxy/1. ponytail: FlagSurfing (OceanRingPipe's flags), the
  stick's texel. tools/class_coverage.py now reads game.c's .inc files too.
  Map objects (statics.inc st_objs_update, by class kind; StSt state by row): TransparentWall
  (InvisibleWaterfallTwinFallLake, StatusFloor: collision only in arg4's player modes / skating), MirrorModelTwinFallLake
  hidden (mirror only), UFOKinokoUnderConstruction (dead before EventKinopioExplorerRescued, UFOKinokoLandingAstro's
  model after EventKinopioExplorerOrganize), LavaShellTower (its 開始 demo nerve: shake, level SE, rumble),
  AstroDomeDemoAstroGalaxy (slice.py BRK_STEPS by grand stars 3 / 5), the still ones (LavaGalaxyParts, GlaringLight,
  SimpleMirrorObj, CoconutTree), SurprisedGalaxy (Surp*: dead until SpecialStarGreenAll / the complete ending, touch:
  wipe, scenario select), LavaBallRisingPlanetLava, TimerMoveWall, ManholeCover (KoopaShipManholeCover), LargeChain
  (its parts as instances, EXTRA LargeChainFixPoint, the Break demo action), RailMoveObj / RailDemoMoveObj objinfo rows
  (DeathPromenadeMovePartsSpuareA, SeaBottomBigDoorA / B: update_railers, their StageEffect SEs, the door's actor
  camera), SunkenShip (SimpleBreakableObj broken by its demo's functor), AstroMapBoard (dead before grand star 2),
  PenguinMaster (talkcls 13: talk 350 / 430 up, reaction voices), DesertLandUpSwitch (DesertLandMoveSwitch), the
  PhantomShipPropellers (AnmModelSwitchMove). TicoGalaxy (game.c's TicoFat port, fat 2): its exclamation galaxy's
  star pieces (gd_tico_galaxy, given 5 a piece every 2 frames, saved as given), InformationGalaxy with the short
  name, the galaxy's flag; fed before: its TicoStarRing (Tico~5 at the paired spin driver, AstroGalaxy_TicoCommon000,
  Yes: Meta, the spin driver out). Tests: plain XF="-DST_VISIT=<Class> [-DST_VISIT_K=k -DST_VISIT_D=d]" (camera on
  that row), `fat` XF="-DTG_TEST=1|2" AstroGalaxy/1 (feed both / their rings), -DST_TWALL_TEST, -DST_SURP_TEST.
  Left (statics agent):
  the Tamakoro family (TamakoroWithTutorial, BallOpener,
  JumpHole, ConcreteBlock: Mario's star ball ride is not ported), AstroDomeAsteroid
  (SphereSelector's handled transform), FlexibleSphere, BegomanSpring, Syati / TalkSyati, SpinningBox,
  BombBird, JumpGuarder, WaterBazooka, BallBeamer, MagnumKiller,
  SubmarineVolcanoBigColumn, AstroChildRoom (update_astro_objs' ponytail).
- TicoGalaxy's TicoStarRing talk (fix, 2026-11-07): a real bug, not only the test. Its talk ran in update_ticofat,
  after update_mario, so the A that should start it made Mario jump first (ts_test wants him grounded): the talk sat
  in its prep state. fat_rings_talk now runs it with the talkers (after update_talkers, before Mario moves). The
  `fat` XF="-DTG_TEST=2" test no longer forces it: Mario is put 200 before the ring once and lands, A starts it, the
  yes / no selector gets the pointer on BoxRight and A (as the talk test): both rings Meta, their spin drivers out.
- MagnumKiller (2026-11-07): HomingKiller's Type_MagnumKiller in update_killers (killer 3): a straight shot always
  (mIsLinearShot), no freeze, body / binder 70 x its scale, SE_EM_MAGKILLER_FIRING, SE_EM_LV_MAGKILLER_FLY pitched
  1.8 .. 0.9 over 500 .. 1400 from Mario, no SandColumn (Type_HomingKiller's only, Torpedo neither now), its own
  Shoot / Explosion (jpa.py NAMED MagnumKiller). Test: plain XF="-DST_VISIT=MagnumKiller" KoopaBattleVs3Galaxy/1:
  fired, hits Mario. ponytail: its CSV shadow, the 400 near clip. Repack: KoopaBattleVs3Galaxy (jpa.py NAMED).
- JumpGuarder (2026-11-07): JumpGuarder.cpp in update_rbeamers as rbeamer 3 (a JumpEmitter beside JumpBeamer):
  Hide (Down's last frame) until its group is within 2000 / 500, Up, Down beyond 2200; its head (JumpGuarderHead at
  the Body joint, 44 up) turned to Mario 3 a frame; with a baby dead, every 360 frames Open: its arg2 (4) babies
  (BegomanBaby walkers hosted with host -2, LaunchFromGuarder) round the head 64 out until step 70, then sent at
  arg1's speed (16 / 8 / 4), Close, Inter; the hops as JumpBeamer's plus the shake SE, babies out killed at HopStart
  step 10. Test: plain XF="-DST_VISIT=JumpGuarder" OceanFloaterLandGalaxy/1 (ST_VISIT now also holds Mario at 400..430,
  after a launch star start): up, open, 4 babies out. ponytail: no Hit clip at a staggering Mario, its body's enemy
  attack on other babies, the Green / OnAndOff BRKs. Repack: OceanFloaterLandGalaxy (slice.py SKINNED_OBJ JumpGuarder
  + head, EXTRA JumpGuarderHead / BegomanBaby), sound.py --pack (JGUARDER / BABYBEGO SEs).
- BallBeamer (2026-11-07): BallBeamer.cpp + RingBeam.cpp (mFollowGravity) in statics.inc (st_bbeamers_*): 50 under
  its row; Wait until Mario is within 3000, Attack 360 (charge SE 75..118, Charge at 75, at 119 Sign, ROT_HEAD and
  the next of its 12 rings), Inter 120, again while SW_A is on; SW_B: Vanish, killed. A ring's point crawls arg0 (12)
  a frame along the front kept square to the gravity ahead, its centre the foot on the beamer's Y axis, its radius
  their distance (2000 at most, JumpBeamerBeam's Spread at radius / 2000), arg1 (530) frames; Mario 5 off its circle
  is shocked. Body 120 pushes Mario, star pieces bounce (st_shot), collision Head.kcl at the Head joint (slice.py
  KCL_JOINT). Test: plain XF=-DST_BB_TEST OceanFloaterLandGalaxy/1 (rings round the planet, Mario shocked).
  ponytail: Erase BRK, bloom, ring shadows, shadow volume. Repack: OceanFloaterLandGalaxy, OceanPhantomCaveGalaxy
  (KCL_JOINT BallBeamer, EXTRA JumpBeamerBeam) + sound.py --pack.
- SubmarineVolcanoBigColumn (2026-11-07): SubmarineVolcanoBigColumn.cpp in statics.inc (ST_BIGCOL) and
  SkeletalFishBossBattleDirector::tryColumnCollision in skeletal_fish_boss.inc: the boss head's body sensor (400)
  striking a column's collision (kcl_query) breaks it: rumble / shake 強 / 弱 within 800, model hidden, collision
  off, SubmarineVolcanoBigColumnBreak (slice.py EXTRA, skinned) playing Break, SE_OJ_SMN_VOLC_COL_L_BREAK, killed
  when it stops. Test: plain XF=-DST_COL_TEST SkullSharkGalaxy/1 (strikes beside the first column: break, gone).
  Repack: SkullSharkGalaxy (EXTRA / SKINNED_OBJ SubmarineVolcanoBigColumnBreak).
- FlexibleSphere (2026-11-07): FlexibleSandPlanetPartsA in statics.inc (ST_FLEX): idle until SW_A (Wind) or Mario on
  it, then grows arg2 / 10000 a frame to arg0 / 10000 and shrinks to arg1 / 10000 (defaults 1, 0.1, 0.002), its
  collision scaled (in->m, in->s) and Mario carried; a quake at each end (60 frames, shake 0.2 / 3, earthquake SE
  within 4000, numb rumble on it); arg3 1: shrinking countdown with the timer SEs, then Vanish and its dead switch.
  Test: plain XF="-DST_VISIT=FlexibleSandPlanetPartsA -DST_VISIT_D=4000" SandClockGalaxy/1: on, quakes at 1.05 and
  0.5. ponytail: the shape callback's texture scale, the move SE's parameter. Repack: SandClockGalaxy (jpa.py NAMED).
- SpinningBox (2026-11-07): SpinningBox.cpp in statics.inc (st_sboxes_*): its own binder (140 at 80 up, its KCL
  left out through kcl_off_row) and quaternion axes; Fall / Wait / Sliding (Mario's kick from its side: 17, -0.08,
  wall / slope bounce at half speed) / Spinning (a spin: 25, -0.01, a wall or slope breaks it), forceBindOnGround,
  Mario on it: Wait (carried), attacks on Mario from its side while spinning (strong over 10, else flip weak, then
  Petari's mSlideSpeed = 0.5 bug), pushes, walkers blown (and it breaks), hip drop / death area / water: Break with
  its 3 star pieces. Test: plain XF=-DST_SB_TEST ReverseKingdomGalaxy/1: kicked, slides over the planet, Wait.
  ponytail: 2P pointer, box-to-box reflection, electric floor, its SpinningBox BRK, shadow. Repack: ReverseKingdomGalaxy
  (jpa.py NAMED SpinningBox: Break / Blur).
