# Study: where smg-ps2's game logic differs from the original (2026-11-28)

Read-only comparison, no emulator run. smg-ps2 = `D:\smg-ps2` main (engine/src: game.c 64 k lines + 35 `.inc`,
camera.c, gravity.c, kcl.c, gamedata.c, menu.c), its docs (README, docs/resume.md, docs/history.md,
docs/plan-complete-game.md, docs/class-audit-{a,b,enemy}.md, docs/compare-wii.md, out/census.json,
out/class_coverage.md) and its `ponytail:` markers (421 in game.c, 27 statics.inc, 26 menu.c, ~60 in the other files).
Original = the decompilation smg-native builds (`~/smg-native/build-native-game/sjis/src/Game/...`). Behaviours are
described, no decompiled code is quoted.

## 0. What smg-ps2 is

Not a free reimplementation: a hand port of Petari into C, class by class, with the rule "constants, nerves, frames,
sensors, timings exactly as Petari; a gap only where the PS2 lacks the service, marked `ponytail:`" (resume.md Rules).
Mario's code names Petari's fields (`_2C4`, `_4C8`, mDrawStates bits) and its constants come generated from
MarioConst (`mario_const.h`). Logic runs at a fixed 60 Hz step (main.c: up to 3 steps a drawn frame, slower than
real time below 20 fps), like the original. So the gaps are of three kinds:

1. **Structural simplifications** shared by everything (one Mario sensor, a flat sensor list, no base-matrix
   followers, libc RNG, low zones without collision, stepped line tests).
2. **Not ported** pieces (20 camera types, some Mario statuses / flags, star-pointer interactions, parts of ~40
   classes the audits list).
3. **Unverified ports**: ~170 PRs of the 2026-11-18..22 sprint merged on a build + host tests + the Good Egg route,
   not each run in PCSX2 (`D:/smg-ps2-wt/unverified-2026-11-18.md`, `-19.md`: 82 lines); no boss fought end to end
   on the console; the console test has reached the Terrace dome.

Coverage estimate (gameplay a player meets): Mario ~90-95 % of the original's statuses line-ported; gravity 10 / 10
kinds; camera 15 / 35 types = 94.5 % of the 20,438 camera entries; placed classes 94.7 % with behaviour + 5.2 % that
need none, but the audits found a gap in about a quarter of the classes read. Overall **~85-90 % faithful**, with
the unverified sprint the largest uncertainty.

Effort scale: S < 1 day, M 1-5 days, L 1-3 weeks. "Port" = port the original function(s) literally (the project's
method); "link" = compile the original C++ for that subsystem; "oracle" = use smg-native as a lock-step reference.

## 1. Structural / framework

| Area | smg-ps2 | Original | Gap | Player impact | Effort | Close by |
|---|---|---|---|---|---|---|
| Mario's hit sensors | One touch sphere, radius 70 at 80 along his up (`HIT_BODY_R/H`, used ~230 times in game.c and the .inc); `ponytail: one sphere, not his sensors` | MarioActorSensor.cpp: "body" ATYPE_PLAYER radius 100 at his centre `_2A0`, plus the jump vector while jumping; 60 at Spine1 while hanging; "ex-eye" / "eye" scouter sensors 600-2000 by state; star-pointer target 80 | Touch ranges ~30 smaller and not shifted in jumps; no eye sensors (things that react to being seen by Mario) | High: every enemy touch, item pickup, stomp / hurt range is a little off; what Takobo hits in compare-wii | M (one helper, ~230 call sites to repoint to it) | Port (updateHitSensor + MarioActorSensor) |
| Hit-sensor system | Flat per-frame list `hs_buf` (HS_MAX 512), 5 coarse kinds, host = placement row; many attacks still direct calls (`hurt_mario`, "the objects still send the plain attack until each is ported", plan phase 1) | HitSensor / SensorHitChecker groups, per-sensor ATYPE, every message (`receiveMsg*`) per class | Classes not yet given their own message answer fall back to generic behaviour (the enemy audit's "generic kill" cause) | Medium-high: what kills / bounces / pushes what | L (class by class; audits under way) | Port |
| Base-matrix followers | Only TripodBoss (`tb_followers`); converter ignores FollowId | BaseMatrixFollowTargetHolder + GravityFollower / AreaObjFollower: gravities, areas and clip areas follow GeneralMapParts, MapObjActor, UFOBase, BlueStarCupsulePlanet, MercatorRailMoveParts, Kuribo, KuriboChief, Onimasu, DinoPackun, Polta, SkeletalFishBoss, BossStinkBug, RunawayRabbit | A moving / rotating part whose gravity or area is linked stays put while the part moves | Medium-high where used (moving planets, rotating rooms): wrong down, camera / water / death areas left behind | M (slice.py FollowId + one follower pass) | Port (GraviryFollower.cpp, AreaObjFollower.cpp, BaseMatrixFollowTargetHolder.cpp are small) |
| Moving collision | KCL parts with a matrix per instance; Mario carried by `isSameMtx` of base vs previous; `no moving-parts reaction (_7C), no ExCollisionParts`; leaves / Move joints "always count as moving" | CollisionParts with prev / base matrices, ExCollisionParts, hit-info reaction callbacks | Riding some parts (joint-driven, ExCollision) differs; no part reaction to Mario | Medium | M | Port |
| Line tests | `map_line` (getFirstPolyOnLineToMap) is stepped spheres (r 15 every 25); exact `kcl_check_arrow` exists for isExistMapCollision only | Exact KCHitArrow segment tests | Camera collision, ceiling / press / Bee wall checks can miss thin faces or hit early | Low-medium (camera through thin walls) | S-M | Port (already half done: move callers to kcl_line) |
| Walker binder | No roof ("isPressedRoofAndGround: the walker binder keeps no roof") | Binder keeps ceiling hits | Enemies are never crushed between floor and ceiling (Kuribo, TakoHei tryPressed) | Low-medium | M | Port |
| Mario's binder offset | `_2C4` up = his up; the 0.5 ease on `_10._23 / _934` not kept; the edge / corner push of a jump's first ground plane not ported | MarioActorGravity blends mHeadVec and `_368` by `_984` | Small differences in gravity transitions and corner landings | Low-medium (planet edges, cf. #828 star-point sink) | M | Port |
| RNG | libc `rand() % n` (88 calls in game.c) and local `frand` | One JMath TRandom stream in GameSystem's ObjHolder; MR::getRandom takes bits 9+ as a float | Different random sequences and distribution (modulo); call-order sharing lost | Low (enemy wander, items, effects); matters for replay / oracle diffing | S | Port (one LCG, ~10 lines) |
| Zones streamed low | A low zone has no collision of its own (`zone_low`), only base-pack pieces | Every zone of the scenario in memory | An actor in a low zone that is awake (not clipped) can fall / walk with no ground; tests ad hoc per class (`!zone_low` guards) | Low-medium, memory-forced | - | Keep, guard by class (PS2 limit) |
| Clipping / LOD | ClippingJudge spheres for walkers; no LodCtrl / LodCtrlPlanet; draw caps (40 animated at once) | ClippingActorInfo per class, LodCtrl switching models | Logic of far actors mostly the same; some classes freeze / run differently out of view (several audit fixes were "no clipping in Wait") | Low | S per class | Port |
| Logic timing | Fixed 60 Hz, max 3 steps a drawn frame | Fixed 60 Hz | Below 20 fps the game slows (the console's heavy scenes ran 26-33) | Medium on the console only | - | Performance work, not logic |

## 2. Mario (Player)

Ported line by line: walk / run / turn brakes, slopes and slip, jumps (triple, long, back flip, side flip /
turn jump, squat jumps, wall jump / triangle jump), spin and spin jump, ground pound with spin homing, crouch,
swimming whole (MarioSwim: buoyancy, waves, ring dash, oxygen, damage), skating, launch stars, Pull Stars,
SuperSpinDriver, Bee (wall walk on Fur), Boo (float, vanish), Fire (balls), Ice (skate, freeze), Spring, Rainbow,
Flying (MarioFoo), every damage status (Faint, Flip, Blown, FireDance / FireRun, Paralyze, Freeze, Crush, Stun,
DarkDamage), SideStep, 2D / MarioMove2D, Slider, Flow, Recovery, Sukekiyo / Bury, sand / poison floors, the miss
events (EventDown / Abyss / FireDown / RaceDown / BlackHole), MarioEffect's smoke table, MarioFace, the animator's
blend groups (307 clips from marioAnimeTable).

| Area | smg-ps2 status | Original behaviour | Gap | Player impact | Effort | Close by |
|---|---|---|---|---|---|---|
| Ice Mario wall jump on ice | `ponytail: the ice wall (sensor 0x57)`; TransparentWall's ATYPE_ICEJUMP_WALL not sent | Ice Mario sticks to and wall-jumps off frozen waterfalls (TransparentWall's body sensor, isEnableStickWall) | No wall jump up the frozen falls (HeavenlyBeach's InvisibleWaterfallTwinFallLake) | High where met: can block that star | S-M | Port |
| Ledge hang / climb | MarioHang ported, catch + hang wait seen; climb, stick-back drop, slip-up NOT verified; hang camera, slope-ahead data, Teresa's thick ball not kept; `tryDrop`'s wall branches pending | MarioHang start / update / tryClimb / postureCtrl, hang camera | Possibly broken climb-up; camera not adjusting | High (common action in many galaxies) | M | Port + oracle check |
| Running turn | Measured ~1.5 frames behind the Wii over a turn's first 15 frames, carried on (compare-wii) | Exact | Small timing drift | Low-medium (feel; replays diverge) | M (needs the oracle) | Oracle |
| Unkept movement / draw flags | ~60 markers: mMovementStates `_1F`, `_1C._16`, mDrawStates `_2 _3 _8 _A _B _F _15 _17 _1E`, `_380`, `_400`, `_414`, `_4C8` partial, `_96A` setNotSafetyTimer, `_BC4`, checkForceGrounding, CubeCamera arg1 1 / 2 | Each read by MarioAnimator, the shadow, camera or MarioMove | Many small: wrong clip in a corner case, a missed safety-timer (respawn point), camera hints | Low each, medium together | M-L | Port (one by one, oracle to find which matter) |
| WKFALL edge nudges, Fur ground | Not ported (`no WKFALL nudges at an edge, _414, _10._22, _1C._13/_14, Fur`) | Nudges Mario back at an edge when walking slowly off it | Walks off edges the Wii would stop at | Medium (falls off planets) | S-M | Port |
| MarioStick, SearchLight | Not ported (no class sends ATYPE_BEE_FLOWER; SearchLightCone not packed) | The jet shell's light for TeresaWater / SearchTurtle | Shell light doesn't reveal / scare | Low | M | Port |
| checkBump, FrontStep | Not ported, judged unreachable as decompiled | As decompiled | Probably none | None-low | - | Oracle check |
| Invincible afterimages | Not drawn (decomp builds no display lists) | 7 past poses every 3 frames | Visual only | Low | M | Reimplement (needs Wii reference) |
| Boo Mario per-enemy messages | Not checked enemy by enemy | Each class's Teresa answer | Some enemies hurt / ignore Boo wrongly | Low-medium | M | Port |
| Miss / game over | EventSequencer ported behind `MISS_EVENTS`; a build without it "ends at the miss"; no BlackHoleCamera for a hole without its own camera; no star-pointer death mode; no CometRetryButton | Full PlayerEvent* + scene restart / retry | Comet retry missing; some black-hole deaths without their camera | Medium (each death) | S-M | Port |
| 宇宙遊泳 (space swim), スリップ空転, ひこうき雲 | Not played (unreachable or no caller) | Same | None | None | - | - |

## 3. Camera

camera.c ports 15 types from their .cpp (XZ_PARA, TOWER, FOLLOW, WONDER_PLANET, EYEPOS_FIX, POINT_FIX, EYEPOS_FIX_THERE,
CHARMED_FIX, TOWER_POS, FRONT_AND_BACK, TRUNDLE, CUBE_PLANET, OBJ_PARALLEL, RAIL_FOLLOW, INWARD_SPHERE) + DEAD, event
and anim cameras, shakes, height arrange, subjective (FpView), camera areas with switches, repulsion areas. Any other
type is converted as 255 and **runs as XZ_PARA**. Census of the entries (out/census.json, all scenarios):

| Missing type | entries | where (by name) |
|---|---|---|
| TRIPOD_BOSS_JOINT / TRIPOD_PLANET / CHARMED_TRIPOD_BOSS | 295 / 95 / 68 | Megaleg (TripodBoss): its whole fight |
| WATER_FOLLOW / WATER_PLANET / WATER_PLANET_BOSS | 187 / 75 / 64 | underwater: Beach Bowl, Drip Drop, Bonefin / Kingfin, water planets |
| INWARD_TOWER, GROUND, INNER_CYLINDER | 54 / 54 / 50 | inside tubes / towers, ground-hugging views |
| RAIL_WATCH, MEDIAN_PLANET, CHARMED_VECREG(_TOWER) | 41 / 29 / 14+28 | |
| 2D_SLIDE, RACE_FOLLOW, MTXREG_PARALLEL, MEDIAN_TOWER, TWISTED_PASSAGE, FOO_FIGHTER(_PLANET) | 18 / 16 / 9 / 6 / 6 / 5+2 | 2D sections, Boo / Penguin races, flying Mario |

Total 1,116 of 20,438 (5.5 %).

| Area | smg-ps2 status | Original | Gap | Player impact | Effort | Close by |
|---|---|---|---|---|---|---|
| 20 camera types | Run as XZ_PARA | CameraTripodBoss*, CameraWater*, CameraInwardTower, ... (Game/Camera/*.cpp, each ~100-300 lines over CameraLocalUtil / CamTranslator) | Wrong framing in those areas | **High** in Megaleg, water levels, races, 2D | M-L (20 classes; Tripod / Water first) | Port; linking the .cpp is possible (they are math over a small target / param interface) but their CameraMan / Director coupling makes a shim about as much work |
| Pad turning | No C-stick rounding (calcRotPos); D-pad turn instead of the Wii's | Wii: C / D-pad per type | Different by design (PS2 pad) | Low | - | Keep |
| Blends | One blend for position and turn (Petari starts the turn 10 frames later); camera man roll not taken off its up; polar angles in the zone frame; gndint / pushdelay / pushdelaylow / udown use chunk defaults | Exact | Small camera feel differences on transitions and rotated zones | Low-medium | S | Port |
| Start camera | Fixed after compare-wii (opening tour, start pos) | | | | | |

## 4. Gravity

gravity.c: Point, Parallel (sphere / box / cylinder range), Cube (faces / edges / corners, inactive faces), Disk,
Segment, DiskTorus, Cone, Wire; PlanetGravityManager's priority rule (highest in range wins, equal ones add),
inverse, distant, switches (GlobalGravityObj::updateSwitch). Gaps: followers (section 1); `uniform scale only
(scale.x)` for planet KCL normals; hemisphere extensions of SegmentGravity taken as 0 ("always 0" in the data).
Impact low except the followers. Close by port (S-M).

## 5. Collision (KCL)

kcl.c: KCollisionServer sphere / arrow tests on the octree (cell walk with de-duplication instead of the skip-list:
same hits), Mario's Binder (radius 60, offset `_2C4`), wall / ceiling / floor classification with Petari's angles,
floor codes (slip, sand, poison, ice, fire, water), camera-through codes, per-instance part matrices. Gaps: in
section 1 (moving parts, line tests, roofs, low zones), `checkStrikePointToMap` not kept for hang, CollisionArea's
AreaPolygon unverified (#713 / #762). Impact low-medium.

## 6. Actors (enemies, bosses, map objects, NPCs, rides)

out/class_coverage.md: 988 placed classes; behaviour 843 (94.7 % of 33,082 placements), complete without behaviour
139 (5.2 %), static 6, missing 0 (it counts a class named in the engine, not complete). Bosses all in: DinoPackun 1/2,
OtaKing, BossStinkBug, TripodBoss, BossKameck, TombSpider, BossBegoman, Polta, Dodoryu, IceMerameraKing,
SkeletalFishBoss, KoopaJrShip, Koopa Vs1/2/3. The audits (MapObj A-M: 67 ok / 24 issues / 11 fixed; Ride + rest:
33 ok / 8 issues / 43 fixed / 90 other; Enemy: 64 rows, most "partly", 28 not read) list what is left. The ones a
player meets most:

| Class (placements) | smg-ps2 status | Original behaviour | Gap | Player impact | Effort | Close by |
|---|---|---|---|---|---|---|
| Star pointer on actors (62 markers) | Pointer exists (right stick), L1 shoots star bits, Pull Stars / GCapture work; per class: "no star pointer (coconut freeze, fire reflect, bubble reflect)", "star pieces not reflected", no 2P pointer (DPD bind / freeze / reflect) | Pointing freezes / stops many enemies and objects; star bits stun / reflect off them; co-star freezes | Star-bit and pointer-freeze tactics missing on many enemies and bosses | **High** (a core SMG mechanic) | L (class by class) | Port (pointer = stick is fine; the per-class DPD answers are missing) |
| JetTurtle / GoldenTurtle (70 + 1) | Thrown shell has no homing on enemies, no bounce off rebound walls; waiting shell's messages, clips, effects (#649) | Shell homes (BulletSearch) and rebounds | Shell harder to use in water levels / bosses (Kingfin) | High in those levels | M | Port |
| Coin / CoinGroup (3,144) | Popped coins (Coin::exeMove) written in #754, unverified: lava, death areas, water, wall rebound, binder, flashing (#646) | Physics coins | Coins from enemies / blocks behave differently | Medium | S-M | Port + verify |
| CrystalCage (522) | The item inside never drawn, SW_DEAD delay, enemy attacks, arg0 / arg2 (#648) | | Missing visual cue / some breaks | Medium | S-M | Port |
| GCaptureTarget (537) + InvisibleWallGCapture (111) | No effects / clips / SW_B / appear nerve / pointed SE; the pull star lets go on IS_NO_BREAK walls (#647) | | Pull Star sections less readable; grab lost at walls | Medium | S-M | Port |
| FlipPanel (181) | No flip on jumping off; observer's SW_APPEAR (#653) | | Flip-panel puzzles can differ (count / completion) | Medium | S | Port |
| Pole / Plant / Trapeze (71) | No push sensor, no enemy hit release, no items by ride sensor, no rush cancel (#684) | | Small ride differences | Low-medium | S-M | Port |
| SuperSpinDriver (387) | Ported, effects / EndGlow gaps (#669) | | Mostly visual | Low | S | Port |
| Kiraira (80) | Eye BTPs, BRKs, SearchLight, chain, shadow; walker explosion radius 250 not 600 (#691) | | Mine explosion hits fewer enemies | Low-medium | S | Port |
| IceMeramera (part of 85) | "it hurts instead of freezing" | Freezes Mario (DamageFreeze) | Wrong damage type | Low-medium | S | Port |
| Enemies not audited | BegomanSpike 34, RingBeamer 22, SearchBeamer 22, EyeBeamer 21, Pukupuku 19, Hanachan 19, FireBubble 16, BombTeresa 13, NokonokoLand 13, Petari 13, JumpBeamer 12, HammerHeadPackun 10, ... | | Unknown; the audited ones each had several fixes | Medium (likely) | M | Port (audit) |
| Bosses | All ported; none fought end to end on the console; TripodBoss without its cameras, leg shadows; BossStinkBug without its follow target; Koopa's tail ball point; KoopaJrShip's boss shell count | | Boss feel / framing; a broken fight would block progress | **High** (progress) | M per boss | Port + verify |
| AstroMapObj / domes (#650) | Dead / Alive / Revival / Open nerves, name plates, AstroDome a still model | Observatory restoration | Observatory doesn't visibly restore | Medium (hub) | M | Port |
| Rides into actors | ACTMES_IS_RUSH_TAKEOVER not sent by the port's rides | | Ride hand-over edge cases | Low | S | Port |

## 7. Progress, save, flow

| Area | smg-ps2 status | Original | Gap | Player impact | Effort | Close by |
|---|---|---|---|---|---|---|
| Save data | Own struct "SMGD" on the memory card (not GameDataHolder's BinaryDataChunkHolder), six files, copy / delete | Wii NAND chunks + sysconf | Format only; the content (stars, events, coins, lives) mapped | Low | - | Keep |
| Stage switches | "switches are not saved" | Stage switches are runtime, events via GameEventFlag (saved) | Probably none: check that every GameEventFlag the original saves is in SMGD | Low (if one is missed: a star / door state lost on reload) | S | Port (table check) |
| Luigi mails, Miis, Wii Menu texts | No LuigiMailDirector (message board), no Miis (fellows only), Wii texts kept | | No mails; icon choice smaller | Low | - | Keep (Wii services) |
| Comets / map icons | Comet scenario select ported; map: "no Luigi / comet-appear checks", no IconComet | | Map does not show comet / Luigi states | Low-medium | S | Port |
| Guidance cubes | SpinGuidanceCube / BlueStarGuidanceCube waiting for a decision; control guidance redrawn for the pad (#820) | | Tutorial prompts | Low | S | Reimplement (PS2 art) |

## 8. Audio tied to logic

docs/sound-gaps.md (2026-11-19): 9 of 1,482 class SE names missing (Observatory revival / count down plate, file
select windows, SlingShooter lines); sequenced BGMs rendered to streams, multi-BGM states, BGM cubes, pinch BGM in.
Gaps: loudness balance by ear, SE volume settings (setSoundVolumeSetting), AudEffector reverb (AudioEffectCube) after
the release, sounds still being cut to fit SPU2 RAM. Impact low; effort S each.

## 9. Port, link, or oracle

- **Linking the original subsystem is not the cheap path for Mario.** Mario.cpp + MarioActor* + ~90 status files
  stand on LiveActor, Nerve, HitSensor, Binder, XanimePlayer / J3D calcAnim, ModelHolder, the area and camera
  managers: linking Mario means linking most of smg-native's framework. smg-native's step is 11.4 ms in PCSX2
  (collision 1.8, gravity + areas + clipping 1.7, J3D calcAnim 1.7 in Good Egg; hub 15.2) against smg-ps2's 3.5-6.6,
  and the console is ~1.5-2x slower: the whole original does not fit 60 Hz (study/native-logic.md). smg-ps2 already
  holds Mario as a line port; its remaining gaps are details, best closed in place.
- **Subsystems with a thin interface** where porting the original files nearly verbatim (C++ -> C, or compiling the
  .cpp against a shim) is reasonable and cheap in CPU: the 20 camera classes (+0.1-0.3 ms, only the active camera
  runs), GraviryFollower / AreaObjFollower / BaseMatrixFollowTargetHolder (small), JMath TRandom (trivial), Mario's
  updateHitSensor (a function). None of them adds measurable cost; all fit the budget.
- **smg-native as a lock-step oracle** is the strongest lever for fidelity: it runs the original logic
  deterministically (identical logs by md5, `gPortTraceRand`), so the same replay (`tools/replay.py bin`) can be fed
  to both and Mario's position / velocity / status / clip compared frame by frame, as compare-wii does with Dolphin's
  RAM but without the Wii's IR and timing noise. This finds which unkept flags matter, verifies the 170 unverified
  PRs on the scenes that have them, and measures timings (the running turn). Requires the same RNG (port TRandom
  first) and the same start state.

## 10. Recommended order

| # | Gap | Why first | Effort |
|---|---|---|---|
| 1 | Verify the sprint's ~170 PRs (the two unverified lists) and fight every boss once | Unknown breakage can block progress; cheapest per gain | M-L |
| 2 | Mario's body sensor as the original (100 at `_2A0` + jump vec, 60 hanging) | Every touch in the game | M |
| 3 | Port JMath TRandom; build the native oracle diff for Mario (replay -> both -> per-frame diff) | Makes 4-8 measurable | S + M |
| 4 | Ledge hang climb / drop / slip-up verified, hang camera | Common action | M |
| 5 | Ice wall jump (ATYPE_ICEJUMP_WALL) | Can block a star | S-M |
| 6 | TripodBoss and Water cameras (6 types, 784 entries) | Megaleg, all water levels | M |
| 7 | Base-matrix followers (gravity / areas on moving parts) | Wrong down on moving planets | M |
| 8 | Star pointer answers per enemy / boss (freeze, star-bit stun, reflect) | Core mechanic | L |
| 9 | JetTurtle homing / rebound | Water levels, Kingfin | M |
| 10 | The remaining 14 camera types | 2D, races, tubes | M |
| 11 | WKFALL edge nudges and the unkept Mario flags the oracle flags as visible | Falls off edges, corner clips | M |
| 12 | Enemy audit of the 28 unread classes; Coin / CrystalCage / GCapture / FlipPanel issues | Medium each | M |
| 13 | Walker roof, exact map_line, moving-part reaction | Collision edge cases | M |
| 14 | Miss flow: CometRetryButton, BlackHoleCamera | Each death / comet | S-M |
| 15 | Observatory restoration (#650), map icons, saved-event table check | Hub / progress clarity | M |
