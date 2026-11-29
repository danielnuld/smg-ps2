# Study: Mario's movement, coverage against the original and the plan to 100 % (2026-11-29)

Read-only inventory: no code changed, nothing built or run. Original = the decompilation smg-native builds
(`~/smg-native/build-native-game/sjis/src/Game/Player/*.cpp`, ~46,700 lines, 113 files; the ride / transport classes
in `Game/Ride`, `Game/MapObj`, `Game/Enemy`). smg-ps2 = worktree `D:/smg-ps2-wt/logicref` (branch
fix/832-mario-reference, PR #833, head 3742a4e): `engine/src/game.c` (Mario at ~17125-27500, the suits at
55309-56670, rides scattered) and the `.inc` files. Harness = #830 / #832 (`tools/logicref.sh`, `tools/logicdiff.py`,
smg-native branch struct-ref's `oracle_mario.cpp`). Behaviour is described, the decompiled code is not quoted.

## 0. How the original is organised (what "an action" is)

- **MarioStatus** (MarioState.hpp, 36 values 0x00-0x23): a status object takes Mario over (start / update / close,
  its own posture): Wall, Damage, Faint, Blown, Hang, Swim, Slider, FireDamage, FireDance, FireRun, Paralyze,
  AbyssDamage, Freeze, Stun, Crush, Step, Magic, FpView, Recovery / Warp (both 0x13), Flip, SideStep, Stick, Rabbit,
  Foo, Flow, Sukekiyo, Bury, Wait, Climb, Bump, Skate, FrontStep, Teresa, Talk, DarkDamage.
- **Status 0 ("free Mario")**: everything else is Mario.cpp's actionMain and the per-family function files: walk /
  run / turn (MarioWalk, MarioMove), every jump (MarioJump: the kind is `_430`: 0 / 1 / 2 first / second / triple,
  3 flip-recovery, 4 turn, 5 long (squat), 6 back flip, 7 wall, 8 spin / tornado, 0xA slip-up, 0xB sensor, 0xC force
  free, 0xD force power, 0xE pull-back landing), slopes (MarioSlip, MarioSlope), spin (MarioSpin, MarioActorPunch),
  hip drop, the tasks (MarioTask: slide, rotation, handy, hip-drop slides, freeze end), forced moves (MarioEnforce:
  moving ground, rail / area push), presses (MarioPress), 2D (Mario2D, MarioMove2D, MarioMove25D), the Bee's air and
  ground (MarioBee).
- **PlayerMode** (MarioActor.hpp): 0 Normal, 1 Invincible (Rainbow), 2 Fire, 3 Ice, 4 Bee, 5 Hopper (Spring),
  6 Teresa (Boo), 7 Foo (Flying, Red Star), 9 Tornado (8 unused). Changed only by the morph items / events
  (MarioActorMorph); **SMG_ORACLE_PUT's mode crashes the original (TLB misses, #832)**.
- **Rush**: an object takes Mario as its rider (MarioActorRush / RushMsg; ACTMES_RUSH_BEGIN / AUTORUSH_BEGIN): launch
  and sling stars, pull stars, poles, ropes, vines, cannons, pipes, bubbles, balls, rays ... (27 receiver classes).

## 1. Inventory

Status codes. smg-ps2: **E** line-ported, no shortcut that moves Mario differently known; **S** ported with
`ponytail:` shortcuts or known gaps (listed); **P** partial (a real piece of the action missing or broken);
**M** missing; **U** unreachable / unused in the original (left out of the counts). Harness: **V** run against
smg-native and matching (drift within the noted bounds); **v** run or attempted, diverging or not reached; **-** never
run. Galaxies are the internal names; where a class is placed comes from out/cache.json's stage names (zone ->
galaxy by the scenario archives' zone lists).

### A. Ground movement

| # | Action / state | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| A1 | Stand, idle waits, sleep (MarioWait 0x1C) | MarioWait.cpp, MarioAnimator | E | blink waits from the game's stream (#832) | V |
| A2 | Walk / run, speed, inertia | MarioWalk, MarioMove (mainMove, decideInertia) | S | quad walk blend plays its heaviest clip; no `_34` ice inertia (setter not in the decomp) | V |
| A3 | Turn, brake, U-turn, slip turn | MarioMove, MarioSlip taskOnSlipTurn | E | #832: setFrontVecKeepUp square to mHeadVec; 0.4 deg slower turn at g 172-200 left | V |
| A4 | Squat walk | MarioWalk decideSquatWalkAnimation | E | | - |
| A5 | Side step along a wall (MarioSideStep 0x15) | MarioSideStep.cpp | S | no forceSetHeadVecKeepSide (head = his up) | - |
| A6 | Step up a stair (MarioStep 0x10) | MarioStep.cpp | S | `_4C8` only as calcDistToCeil leaves it; MarioActor `_3E5` | - |
| A7 | Front step (MarioFrontStep 0x20) | MarioFrontStep.cpp, Mario.cpp actionMain | M | doFrontStep not ported (judged unreachable: unproven) | - |
| A8 | Bump (MarioBump 0x1E) | MarioBump.cpp | M | checkBump not ported (judged unreachable: unproven) | - |
| A9 | Walk off an edge, drop, edge nudges | MarioJump tryDrop, MarioWalk (WKFALL) | P | no WKFALL nudges, `_414`, `_10._22`, `_1C._13/_14`, Fur | v |
| A10 | Floors: sand, poison, shallow water, ice, sink | MarioWalk updateOnSand / Poison / Water, isSkatableFloor | S | `_34` (ice), shoal ripples | - |
| A11 | Riding moving ground | MarioEnforce record / moveRelativePosition | S | no ExCollisionParts, no part reaction (`_7C`), leaves / Move joints always "moving" | - |
| A12 | Rail / area push (conveyors, currents) | MarioEnforce powerRailMove / powerAreaMove, MarioAccess addVelocityFromArea | S | rail speed = path_arg3 (PATH entries lack it: 10); `_EA4`; rush hosts other than launch star / Tamakoro | - |
| A13 | Pushed by wind | MarioEnforce pushedByWind | U | its wind vector `_91C` is only ever zeroed | - |
| A14 | Ceiling / head checks | MarioCollision checkHeadPoint, calcDistToCeil | S | no Fur ceiling flag (`_15`); Wait / Bury not told apart | - |
| A15 | Force grounding | Mario.cpp checkForceGrounding | E | ported in #832 | V |
| A16 | Mario's body hit sensor (cross-cutting) | MarioActorSensor updateHitSensor | P | one sphere r 70 at 80 up (`HIT_BODY_R/H`, ~185 uses) vs body r 100 at `_2A0` + jump vector, 60 hanging, eye sensors | - |

### B. Jumps

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| B1 | First jump (`_430` 0), held jump | MarioJump tryJump, procJump | E | #832: front part square to mHeadVec (21.83 vs 21.69 up) | V |
| B2 | Second jump (1) | tryJump | E | | v |
| B3 | Triple jump (2) | tryJump | E | egg-walk's attempt not confirmed as a triple | v |
| B4 | Turn jump / side flip (4) | tryTurnJump | E | | - |
| B5 | Long jump (squat jump 5) | trySquatJump | E | | - |
| B6 | Back flip (6) | tryBackJump | E | | - |
| B7 | Spin jump / tornado jump (8), air spin, Spin2nd | trySpinJump, tryTornadoJump, MarioSpin taskOnRotation | E | | - |
| B8 | Wall jump / triangle jump (7) | tryWallJump, MarioWall startJump | S | no sendPunch to the wall's sensor; no skate; Ice wall: see D2 | - |
| B9 | Slip-up off a wall while rising (0xA) | decideSlipUp, trySlipUpJump | M | none of it (no mSlipUpContinueHeight, NotWallSlip / NoAction codes unused) | - |
| B10 | Forced jumps (0xC / 0xD, delays) | tryForceJump / FreeJump / PowerJump / *Delay | S | delays as a plain jump vector; endBind variants all m_power_jump | v |
| B11 | Landing (kinds, soft floors, 0xE) | doLanding, isSoftLandingFloor | E | #832: first landing frame now the original's | V |
| B12 | Air control, air walk timer | doAirWalk, incAirWalkTimer | E | | V |
| B13 | Belly-slip jump, slide jump | tryJump (`_430` 3 cases) | S | `_428` of the slide jump | - |
| B14 | Rainbow dash jump | tryJump (`_42A`) | E | | - |
| B15 | Sky-lab jump (2P assist) | tryJump | M | 2P pointer not ported | - |
| B16 | Stomp (trample) jump, chain 1-ups | MarioActor doTrampleJump | S | no consecutive-stomp counter SE; no KoopaJrShip shell count | - |
| B17 | Rocket booster (Sandstorm mini) | setRocketBooster / procRocketBooster | E | | - |

### C. Slopes and slides

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| C1 | Slope walk, slip down steep faces | MarioSlip slopeMove / moveSlopeSlide, MarioSlope | S | no wall-slope push | V |
| C2 | Slope dash | MarioSlip (`_3FE`, mDrawStates._4) | S | `_A`, `_1E` draw states | - |
| C3 | Butt slide (sliding task) | MarioTask startSlidingTask / taskOnSlide | E | | - |
| C4 | Slider floors (MarioSlider 0x07) | MarioSlider.cpp | E | | - |
| C5 | Hip / jump drop slide off an actor's top | MarioTask startHipDropSlide / startJumpDropSlide | M | not ported (landing on an unpushable sender) | - |

### D. Walls

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| D1 | Wall stick and slide (MarioWall 0x01) | MarioWall.cpp, moveWallSlide | S | CubeCamera arg1 1 / 2 draw states (`_2`, `_3`), isInhibitWall bits | - |
| D2 | Ice Mario on frozen waterfalls (stick + wall jump) | TransparentWall ATYPE_ICEJUMP_WALL, isEnableStickWall | M | the body sensor's attack type not sent (statics.inc:862) | - |
| D3 | Wall hit / bonk | checkWallJumpHit, 壁ヒット | S | no sendPunch to the wall sensor | - |
| D4 | Wall push / strikes spread | checkAllWall, checkWallPush | E | #832 wall push at g 2 matched (1.28 vs 1.19) | v |

### E. Ledges, poles, ropes, climbing

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| E1 | Ledge catch, hang, shimmy (MarioHang 0x05) | MarioHang.cpp | S | `_380`, `_F` / `_17`, checkStrikePointToMap, Teresa's thick ball, ThroughWall, `_400`; hang camera | - |
| E2 | Ledge climb up, drop, slip-up | MarioHang tryClimb / tryDrop, tryHangSlipUp | P | tryDrop's wall branches pending; climb / drop never seen working on the console | - |
| E3 | Pole / PoleSquare / TreeCube | Ride/Pole.cpp | S | no isMsgRushCancel; NoModel poles without collision | - |
| E4 | Beanstalk (Plant) | Ride/Plant.cpp | S | rails cut at 7600 | - |
| E5 | Creeper vine | Ride/Creeper.cpp | S | no RushCancel; rails past 4750 cut | - |
| E6 | Swing rope / sled rope | Ride/SwingRope.cpp, SledRopePoint.cpp | S | one rope a scene (the game has one) | - |
| E7 | Trapeze | Ride/Trapeze.cpp | S | no items by its body sensor | - |
| E8 | Jump branch | Ride/JumpBranch.cpp | S | gravity's up for the jump's world Y | - |
| E9 | Climb out of water onto a slope (MarioClimb 0x1D) | MarioClimb.cpp, MarioSwim close (EXIT_ACTION_SLIDE) | M | the port snaps him to the ground instead of 15 frames walking at 6 | - |

### F. Swimming

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| F1 | Surface swim (buoyancy, waves) | MarioSwim.cpp | E | | - |
| F2 | Underwater swim, dive, ring dash | MarioSwim | E | | - |
| F3 | Swim spin / punch | MarioSwim spin, hitPunch | E | | - |
| F4 | Shell dash (JetTurtle held) | MarioSwim jet, JetTurtle.cpp | S | no shell sendPunch / tryJetAttack on walls, no BrakeLamp, no BGM bit; thrown shell no homing / rebound | - |
| F5 | Oxygen, drowning, air bubbles | MarioSwim incOxygen / decLife, AirBubble | E | | - |
| F6 | Leaving water (jump out, power jump, fall) | MarioSwim close | E | (except E9) | - |
| F7 | Swim damage | MarioSwimDamage.cpp | E | | - |
| F8 | Fountain / water-jet jump (MarioFlow 0x19) | MarioFlow.cpp, Fountain, SpringJetWater | E | | - |
| F9 | Space swim (宇宙遊泳) | MarioAnimator | U | no caller | - |

### G. Spin, attack, crouch, ground pound

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| G1 | Ground / air spin attack | MarioActor updateSwingAction, MarioActorPunch trySpinPunch | S | hit by the one-sphere sensor (A16); no colour flash | - |
| G2 | Spin homing / lock-on | MarioActorTakeMsg trySetLockOnTarget, MarioMove doLockOnHoming | S | target's sensor at its instance place | - |
| G3 | Crouch | MarioModule checkSquat | E | | - |
| G4 | Ground pound, spin hip drop homing | MarioJump jumpToHipDrop / procHipDrop | E | | - |
| G5 | Head stuck in sand / buried (Sukekiyo 0x1A, Bury 0x1B) | MarioSukekiyo.cpp | S | starts only from doLanding's landing type 1 | - |
| G6 | Spin against walls | MarioSpin doSpinWallEffect / reflectWallOnSpinning | S | its sounds / sparks partial | - |

### H. Launch and transport (rush hosts)

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| H1 | Launch star (SuperSpinDriver, Pink / Green) | MapObj SuperSpinDriver.cpp, SpinDriverShootPath | S | visual only (BPK, path strip) | - |
| H2 | Sling star (SpinDriver) | SpinDriver.cpp | S | visual only | - |
| H3 | Pull star (GCapture) | GCapture.cpp, GCaptureTarget | S | no pose spin, no gap fill; lets go on IS_NO_BREAK walls; fix/bee-pullstar-anim not run | - |
| H4 | Sling pod (SpaceCocoon) | SpaceCocoon.cpp | S | BindAttack stopScene; stalk not drawn | - |
| H5 | Spider web sling (SlingShooter) | SlingShooter.cpp | S | Kinopio rider paths | - |
| H6 | Cannon (MarioLauncher) | MarioLauncher.cpp | S | the pointer always on screen | - |
| H7 | Warp pipe (EarthenPipe) | EarthenPipe.cpp | S | water pipes' stream / BinderWater | - |
| H8 | Spring stand (JumpStand) | JumpStand.cpp | S | bound base matrix not turned to the stick | - |
| H9 | Warp pod (MarioWarp 0x13) | WarpPod.cpp, MarioWarp.cpp | S | visual only | - |
| H10 | Recovery after a fall (MarioRecovery 0x13) | MarioRecovery.cpp, doPointWarpRecovery | S | no `_96A` setNotSafetyTimer (respawn point choice) | - |
| H11 | Scenario start flight and landing | ScenarioStarter, MarioActorRush endRush | E | #832 (carried step, endRush mode 3) | V |
| H12 | Bubble (BigBubble) | BigBubble*.cpp | S | no other enemies' attacks, no goal / switch areas | - |
| H13 | Dandelion (Fluff) | Ride/Fluff.cpp | S | no leaf, no Fluff* animations | - |
| H14 | ? coin throw (QuestionCoin) | QuestionCoin exeThrowActor | S | both jump variants as m_power_jump | - |
| H15 | Tornado (TwisterSan / SunakazeKun) | Sandstorm.cpp, Mario startTornadoCentering | P | no tornado centering, no actor camera | - |
| H16 | Trample star | TrampleStar.cpp | E | visual (unlit) | - |
| H17 | Screw / valve switch binds | ScrewSwitch(Reverse), ValveSwitch | S | collision not on the Screw joint; no ScrewSwitchOn clip for Mario | - |
| H18 | Thrown by Poihana | Poihana.cpp | S | no 2P pointer bind | - |
| H19 | Water cannon bullet | WaterPressureBullet.cpp | S | | - |
| H20 | Gravity light road | GravityLightRoad.cpp | S | joint box offline | - |
| H21 | Observatory dome star | AstroDomeBlueStar | S | no slerp from the bind start | - |

### I. Rides

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| I1 | Surf ray (Manta) | Ride/SurfRay.cpp | S | Wii remote tilt = left stick | - |
| I2 | Star ball (Tamakoro) | Ride/Tamakoro.cpp, Sphere*Controller | S | tilt = left stick | - |
| I3 | Water road | WaterRoad.cpp | S | pack polyline instead of the Bezier | - |

### J. Suits (player modes)

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| J1 | Mode change, morph items, losing a suit | MarioActorMorph setPlayerMode / updatePlayerMode | E | | - |
| J2 | Bee: walk, flight, flight meter, Bee jump | MarioBee beeMarioOnAir / OnGround | E | | - |
| J3 | Bee: walk on Fur walls | MarioBee entryWallWalkMode, MarioActorGravity updateBeeStickMode | S | `_15` / `_19` read as off; fix/bee-pullstar-anim not run | v |
| J4 | Bee: flower clouds | BeeFlowerHover | E | | - |
| J5 | Bee: stick to a flower (MarioStick 0x16) | MarioStick.cpp, tryStickJump | M | not ported (ATYPE_BEE_FLOWER) | - |
| J6 | Boo: float, dash, vanish, through grates (MarioTeresa 0x21) | MarioTeresa.cpp | S | per-enemy Teresa answers not checked; float sound timing | - |
| J7 | Fire: fireballs on spin | MarioActorParts shootFireBall, FireMarioBall | S | visual (colours) | - |
| J8 | Ice: skate on water / lava, ice steps (MarioSkate 0x1F) | MarioSkate.cpp, IceStep | S | old 50 sphere and its ground while skating | - |
| J9 | Ice: under water, freeze end | MarioTask startFreezeEnd | E | | - |
| J10 | Spring: bounce, charged jump, wall bounce (MarioRabbit 0x17) | MarioRabbit.cpp | S | old 50 sphere and its ground | - |
| J11 | Rainbow: dash, kill on touch | MarioActor (Invincible) | S | afterimages not drawn (visual) | - |
| J12 | Flying (Red Star, MarioFoo 0x18) | MarioFoo.cpp | E | | - |
| J13 | Tornado mode / ground spin (MarioMagic 0x11, TornadoMario) | MarioMagic.cpp, TornadoMario.cpp | S | BTK, shadow (visual); `_544` countdown | - |

### K. Damage and death

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| K1 | Damage knock-back (0x02) | MarioDamage.cpp | E | | - |
| K2 | Faint (0x03) | MarioFaint.cpp | E | | - |
| K3 | Blown (0x04) | MarioBlown.cpp | E | | - |
| K4 | Flip: weak / large / rot / back roll (0x14) | MarioFlip.cpp | E | | - |
| K5 | Burn: fire damage, fire dance, fire run (0x08-0x0A) | MarioDamage.cpp | E | | - |
| K6 | Electric / paralyze (0x0B) | MarioDamageParalyze.cpp | E | | - |
| K7 | Freeze (0x0D) | MarioDamageFreeze.cpp | E | IceMeramera hurts instead (enemy side) | - |
| K8 | Stun (0x0E) | MarioDamageStun.cpp | E | | - |
| K9 | Crush / press (0x0F) | MarioDamageCrush.cpp, MarioPress | E | walker binder keeps no roof (enemies, not Mario) | - |
| K10 | Dark damage (0x23) | MarioDamage.cpp | S | DarkMatterCube needed in the packs; dark mask | - |
| K11 | Abyss damage, death areas (0x0C) | MarioDamage.cpp, DeathArea | E | | - |
| K12 | Black hole | MarioActorBlackHole.cpp | S | no BlackHoleCamera for a hole without its own | - |
| K13 | Clinging Karikari | MarioActor checkKarikariDamage | E | | - |
| K14 | Damage floors (lava, poison, electric, fire codes) | MarioCollision damagePolygonCheck / damageFloorCheck | E | | - |
| K15 | Miss / game over flow | PlayerEvent*.cpp, MarioActorGameOver | S | no CometRetryButton, no star-pointer death mode | - |

### L. Gravity

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| L1 | Planet gravity, head vector, binder offset | MarioActorGravity updateGravityVec / updateBindRatio, Mario.cpp | S | EE float rounding of acosEx (head stops 2.9 vs 2.27 deg) | V |
| L2 | Gravity switches: parallel, box, cylinder, inverse | MarioActorGravity (sudden turn), PlanetGravityManager | E | | - |
| L3 | 2D planes (PlaneModeCube, PlaneCircularModeCube) | Mario2D, MarioMove2D | S | `_628` not kept | - |
| L4 | 2.5D pipe (PipeModeCube) | MarioMove25D | U | placed in no stage | - |
| L5 | Gravity / areas following moving parts | GravityFollower, AreaObjFollower | M | only TripodBoss's followers | - |

### M. Carrying and holding

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| M1 | Take / carry / throw a shell on land | MarioActorTakeMsg tryThrow, JetTurtle | S | thrown shell no homing, no rebound walls, no gravity in flight | - |
| M2 | Bomb Boo carry / release | tryReleaseBombTeresa | S | | - |
| M3 | Coin / star bit pull | MarioActorTakeMsg tryCoinPull | E | | - |
| M4 | Pulled towards an object | tryPullTrans | E | | - |

### N. Talk, cutscenes, camera modes

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| N1 | Talk (MarioTalk 0x22) | MarioTalk.cpp, TalkDirector | E | | - |
| N2 | First-person view (MarioFpView 0x12) | MarioFpView.cpp | S | no 見る clip, no blur | - |
| N3 | Demo / key lock, stage-in | Mario checkKeyLock, MarioAnimator stageInCheck | E | | - |

### O. Star pointer on Mario

| # | Action | Original | smg-ps2 | Shortcuts / gap | Harness |
|---|---|---|---|---|---|
| O1 | Pointer grabs (pull star, sling web, cannon aim) | GCapture, SlingShooter, MarioLauncher | S | pointer = right stick (by design); counted in H3 / H5 / H6 | - |
| O2 | 2P co-star: freeze / bind / jump assist on Mario | DPD bind messages | M | no 2P pointer | - |

## 2. Coverage (method and numbers)

Method: one row per original action as listed above (a MarioStatus, a jump kind, a rush host class, a suit
ability, a structural piece that moves Mario). Rows are unweighted. U rows (A13, F9, L4: 3) are not counted. Ported
= E + S (P counts half); faithful = E alone. Verified = V (v counts half). The numbers are rows, not lines or play
time; the player-weighted view is in the plan's order.

| Family | rows | E | S | P | M | U | ported (E+S+P/2) | faithful (E) | verified (V+v/2) |
|---|---|---|---|---|---|---|---|---|---|
| A. Ground movement | 15 | 4 | 7 | 2 | 2 | 1 | 80 % | 27 % | 30 % |
| B. Jumps | 17 | 11 | 4 | 0 | 2 | 0 | 88 % | 65 % | 26 % |
| C. Slopes and slides | 5 | 2 | 2 | 0 | 1 | 0 | 80 % | 40 % | 20 % |
| D. Walls | 4 | 1 | 2 | 0 | 1 | 0 | 75 % | 25 % | 12 % |
| E. Ledges, poles, ropes, climbing | 9 | 0 | 7 | 1 | 1 | 0 | 83 % | 0 % | 0 % |
| F. Swimming | 8 | 7 | 1 | 0 | 0 | 1 | 100 % | 88 % | 0 % |
| G. Spin, attack, crouch, ground pound | 6 | 2 | 4 | 0 | 0 | 0 | 100 % | 33 % | 0 % |
| H. Launch and transport (rush hosts) | 21 | 2 | 18 | 1 | 0 | 0 | 98 % | 10 % | 5 % |
| I. Rides | 3 | 0 | 3 | 0 | 0 | 0 | 100 % | 0 % | 0 % |
| J. Suits (player modes) | 13 | 5 | 7 | 0 | 1 | 0 | 92 % | 38 % | 4 % |
| K. Damage and death | 15 | 12 | 3 | 0 | 0 | 0 | 100 % | 80 % | 0 % |
| L. Gravity | 4 | 1 | 2 | 0 | 1 | 1 | 75 % | 25 % | 25 % |
| M. Carrying and holding | 4 | 2 | 2 | 0 | 0 | 0 | 100 % | 50 % | 0 % |
| N. Talk, cutscenes, camera modes | 3 | 2 | 1 | 0 | 0 | 0 | 100 % | 67 % | 0 % |
| O. Star pointer on Mario | 2 | 0 | 1 | 0 | 1 | 0 | 50 % | 0 % | 0 % |
| **All** | 129 | 51 | 64 | 4 | 10 | 3 | 91 % | 40 % | 10 % |

Reading: the line port is wide (about nine actions in ten ported) but **verified is 10 %** (10 rows V, 6 v): the harness has only
looked at Good Egg's planet walk, turn, slope, jumps and landings. Missing actions are few and specific: front step,
bump (both maybe unreachable), wall slip-up, hip / jump drop slide, Ice wall jump, MarioClimb, MarioStick, sky-lab
jump, gravity followers, 2P pointer. The partials are the ones a player meets most: ledge climb / drop, edge
nudges, the body sensor, tornado centering.

## 3. Harness work before the families (phase 0)

| Item | Why | Work | Effort |
|---|---|---|---|
| Status field complete | the port's `m` line writes a MarioStatus only for 10 statuses (hang, wall, swim, slider, side step, skate, rabbit, foo, teresa, magic): damage, step, flow, warp / recovery, sukekiyo / bury, talk, fpview, wait print 0 | map `dmg.st`, `stp.on`, `suke`, `fp_on`, talk, warp, recovery, flow to their 0x.. numbers | S |
| More fields on both sides | suits and rides need them | player mode, `_430`, hip phase, oxygen, life, rush host class + its nerve, held object, `_2A0`; the same in oracle_mario.cpp | S |
| MLOG_FIND (+ an smg-native twin) | places for puts | add every MorphItemNeo*, rush hosts (SuperSpinDriver, SpinDriver, GCaptureTarget, Pole, Creeper ...), KCL floor codes (slider, sand, ice, poison, damage) and wall codes (NotWallSlip, NoAction, wall-jump codes), ledge candidates (a wall face whose top edge meets a floor) | M |
| Align on an event | a suit is taken at a different frame on each side | logicdiff option: g 0 = the first frame a field changes (player mode, status, rush host) | S |
| Suits legally | the mode hook crashes the original | SMG_ORACLE_PUT / MLOG_PUT2 position only, next to the item, then inputs (spin the box open, walk in); the mode change is then compared too | per suit |
| Random parity | enemies draw at different moments (Kuribo wander g 116 vs 127; StarPiece::launch missing) | per scenario, compare Mario only up to the first enemy-driven divergence; fix the draw order where it decides Mario's path | M |

## 4. Plan to 100 %, by family (ordered by player impact)

Each scenario: `tools/logicref.sh native|ps2|diff <name>` on one play.json, Mario put by position where the walk from
the start is long. Fields compared everywhere: pos, mVelocity, gravity, MarioStatus, clip + frame, ground, jumping,
wall / walling, `_430`, hip, mHeadVec, front, `_2C4`; the extra ones per family below. "Good Egg" =
EggStarGalaxy/1 (the pack already used). Effort S < 1 day, M 1-5 days, L 1-3 weeks.

### Phase 1: the moves every galaxy uses (Good Egg, no suit, no load)

| Family | Scenarios (play.json) | Extra fields | Porting work expected | Effort |
|---|---|---|---|---|
| Jumps B2-B7, B11-B12 | egg-jumps: second and triple from a run; turn jump (stick reversed); long jump (Z + A at speed); back flip (Z stand + A); spin jump; spin in air; each 3 times | `_430`, jump vector, air walk timer, landing clip | small fixes as #832 found (expect 1-3 per kind) | M |
| Crouch, ground pound G3-G4, spin G1-G2 | egg-pound: crouch, crouch walk, hip drop flat / onto slope, spin near the first Kuribo (homing), spin hip drop | punch timer, lock-on target, `_10._27` | the body sensor (A16) if spin hits differ: port updateHitSensor (body 100 at `_2A0` + jump vector, 60 hanging) and repoint the ~185 uses | M + M |
| Edges A9, ground A4-A6 | egg-edge: walk slowly off a planet's edge, run off, stop at the edge; side step and stair where Good Egg has them (MLOG_FIND walls) | velocity at the edge frame | port the WKFALL nudges, `_414`, `_10._22`, `_1C._13/_14` | S-M |
| Stomp B16, damage K1 / K4 / K6 | egg-kuribo: stomp, get hit from the side and the front, touch the ElectricRail (Good Egg has one) | life, status (damage 0x02 / flip 0x14 / paralyze 0x0B) | none expected; random parity for the Kuribo | S-M |
| Launch / sling / pull stars H1-H3, H11 | egg-launch: the first SuperSpinDriver (put by it, spin), a SpinDriver, Good Egg's GCaptureTargets (pointer held on the right stick over it) | rush host, its nerve and step, path t | the GCapture pose spin / gap fill, IS_NO_BREAK walls | M |
| Black hole, Rainbow K12, J11 | egg-hole: walk into a BlackHole (death camera and nerve); BenefitItemInvincible (Good Egg has one): run, dash jump, kill a Kuribo | player mode, miss nerve | BlackHoleCamera if the hole has none | S |
| Wall D1, D3, D4, B8 | a pair of facing walls (MLOG_FIND wall faces; else BattleShipGalaxy/1): jump into one, slide, wall jump twice, bonk | walling, `_14`, `_18`, wall normal | sendPunch to wall sensors; CubeCamera bits only if seen | S-M |
| Wall slip-up B9 | jump up against a wall just below a ledge (any galaxy, the same place as E2) | `_6`, jump vector | **port decideSlipUp / trySlipUpJump** (MarioJump.cpp:1542-1600, 960-975) | S |

### Phase 2: ledges, water, slopes (the next most common)

| Family | Galaxy / how | Extra fields | Porting work | Effort |
|---|---|---|---|---|
| Ledges E1-E2 | Good Egg's ledges or HeavenlyBeachGalaxy/1 (put under a ledge, jump to catch, wait, shimmy, climb with up / A, drop with Z, slip-up) | hang step `_12`, `_14`, `_1A`, `_1B`, hang wall normal | tryDrop's wall branches, checkStrikePointToMap, `_380`; the hang camera after | M |
| Swim F1-F7, E9 | HeavenlyBeachGalaxy/1 (Beach Bowl: put in the lake): surface swim, dive, ring dash, spin, oxygen to empty, jump out on a slope; AirBubbleGenerator there | oxygen, swim surface / depth, `mNextAction` | **MarioClimb** (port EXIT_ACTION_SLIDE as the original: 15 frames at 6) | M |
| Shell F4, M1 | HeavenlyBeachGalaxy/1 JetTurtle: take, swim with it, throw on land and in water | held object, shell nerve | shell homing (BulletSearch), rebound walls, wall attacks | M |
| Slopes C1-C4 | egg-slope again with a steep face; SnowCapsule / IceVolcano for slide floors (MLOG_FIND floor codes); butt slide | s23, s3C2, s8F8 | wall-slope push; `_A` / `_1E` if seen | M |
| Hip / jump drop slide C5 | land on top of an unpushable enemy (e.g. a Kuribo chief / Dossun) | task 0x100 / 0x200 | **port startHipDropSlide / startJumpDropSlide** | S |
| Sand / poison / shallow water A10, G5 | SandClockGalaxy/1 (quicksand; hip drop into sand: Sukekiyo / Bury), HoneyBeeKingdomGalaxy poison water | sink, poison timers | Sukekiyo's other starts | S |
| Moving ground A11-A12, L5 | rotating / moving parts (BattleShipGalaxy, FactoryGalaxy conveyors) | `_2A0` relative, part matrix | ExCollisionParts, part reaction; **GravityFollower / AreaObjFollower** | M-L |

### Phase 3: the suits (each obtained legitimately, then aligned on the mode change)

| Suit | Where the item is (zone -> galaxy) | How to reach | Extra fields | Porting work | Effort |
|---|---|---|---|---|---|
| Bee J2-J5 | MorphItemNeoBee: HoneyBeeExGalaxy (WallClimbEXAZone, (-15750, 12400, -1050)), HoneyBeeKingdomGalaxy (ForestHome / HoneyQueen / FlowerRoad), ReverseKingdomGalaxy | put beside its box (not on it: #832 found it boxed), spin it open, walk in; then the Fur parts of BeeWallClimbPartsA (e.g. (-16729.8, 48483.3, -16923.8)), BeeFlowerHover in HoneyBeeKingdom | bee_wall, fly11, s406 / s408 meter | Fur ceiling flag `_15` / `_19`; **MarioStick** (tryBeeStick, tryStickJump) | M |
| Ice J8-J9, D2 | MorphItemNeoIce: HeavenlyBeachGalaxy (ColdTwinFallZone: also InvisibleWaterfallTwinFallLake), IceVolcanoGalaxy (IceMountain / IceLavaIsland), OceanPhantomCaveGalaxy | put by the item; skate on the lake; wall-jump up the frozen falls | skate fields sk14-sk1D, ice steps | **ATYPE_ICEJUMP_WALL** on TransparentWall's body sensor and isEnableStickWall; skating on the real binder (not the 50 sphere) | M |
| Fire J7 | MorphItemNeoFire: IceVolcanoGalaxy (VolcanoPlanet / IceMountain / VolMichihiki), SnowCapsuleGalaxy, OceanPhantomCaveGalaxy, SandClockGalaxy (QuickSand2D) | put by it, spin three times, run out the timer | fireball list, timer | none expected (colours are visual) | S |
| Boo J6 | MorphItemNeoTeresa: PhantomGalaxy (TeresaHouseZone), TeresaMario2DGalaxy, TransformationExGalaxy | put by it; float, dash, vanish through a grate, touch two enemy kinds | ts* fields, `_418` | the per-enemy Teresa answers (enemy side) | M |
| Spring J10 | MorphItemNeoHopper: FactoryGalaxy (HopperTutorial / HopperBottle / ChoConveyor / MechanicKoopa / BossBazookaTower), HeavenlyBeachGalaxy, DarkRoomGalaxy | put by it; bounce, charged jump, wall bounce | rb* fields | the real binder instead of the 50 sphere | S-M |
| Flying J12 | MorphItemNeoFoo: HeavensDoorGalaxy (HeavensDoorMysteriousZone), AstroGalaxy | put by the Red Star; spin high to fly, rings, wall hit | foo fields | none expected | S |
| Rainbow J11 | BenefitItemInvincible: EggStar, BattleShip, CosmosGarden, HoneyBeeKingdom, Phantom, SandClock ... | phase 1 | | | - |
| Tornado J13 | the ground spin / magic (SandClockGalaxy TwisterSan for H15) | | tornado_t, `_544` | **startTornadoCentering**; `_544` countdown | S |

### Phase 4: rides, transport, rarer statuses

| Family | Galaxy | Work | Effort |
|---|---|---|---|
| Surf ray I1 | SurfingLv1Galaxy / SurfingLv2Galaxy (stick = tilt: feed the same tilt to smg-native's accelerometer input) | input mapping in replay.py native (accelerometer track); then the ray's fields | M |
| Star ball I2 | TamakoroExLv1Galaxy / TamakoroExLv2Galaxy / HellProminenceGalaxy (HellBall) | same tilt mapping | M |
| Bubble H12 | CubeBubbleExLv1Galaxy (+Lv2) | blow direction = pointer/stick on both | S-M |
| Dandelion H13, sling pod H4, web H5 | CosmosGardenGalaxy (Fluff), CocoonExGalaxy / PhantomGalaxy / StarDustGalaxy (SpaceCocoon), StarDustGalaxy PhantomBossSpiderZone (SpiderAttachPoint) | per class as found | S each |
| Poles, ropes, vines E3-E8 | Pole: HoneyBeeKingdom, OceanRing, Tamakoro Ex; Creeper: HoneyBeeKingdom; SwingRope / Trapeze: HeavenlyBeach; JumpBranch: OceanPhantomCave; Plant: HoneyBeeKingdom | RushCancel, items by sensors | S each |
| Cannon H6, pipes H7, jump stands H8, ? coins H14, screws H17, Poihana H18, water bullet H19 | MarioLauncher: BattleShip / OceanRing / OceanPhantomCave / KoopaJrShipLv1; EarthenPipe: 65 scenarios; JumpStand: BattleShip / Factory; ScrewSwitch: BattleShip; Poihana: HeavenlyBeach / ReverseKingdom; WaterPressure: OceanFloaterLand | small per class | S each |
| Tornado H15, rocket B17 | SandClockGalaxy (SandStormJumpZone, DesertDiskZone) | centering | S |
| Water road I3, fountains F8 | OceanRingGalaxy; CannonFleetGalaxy (SpringJetWater) | Bezier sampling | S |
| 2D L3, gravity switches L2 | KoopaBattleVs1Galaxy, SandClockGalaxy QuickSand2D, StarDustGalaxy (PlaneCircularModeCube); BattleShipGalaxy ReverseGravityRoomPlanet | | S-M |
| Damage kinds K2-K3, K5, K7-K10 | burn: HellProminenceGalaxy / IceVolcanoGalaxy lava; freeze: IceVolcanoGalaxy; crush: a Dossun (HeavenlyBeach, SandClock); dark: a DarkMatterCube scenario | DarkMatterCube in the packs | S each |
| Talk N1, FpView N2, warp pod H9, recovery H10 | AstroGalaxy NPCs and WarpPods; fall off Good Egg for the recovery | `_96A` setNotSafetyTimer | S |
| Front step A7, bump A8 | first prove reachability: log doFrontStep / startBump entries in smg-native over the phase 1-3 runs | port only if one fires | S |
| Sky-lab B15, 2P O2 | needs a 2P pointer on the PS2 (a second pad's stick) | design decision first | L |

### Order and size

| Phase | Rows covered | Main porting | Effort |
|---|---|---|---|
| 0 harness | - | status / fields / FIND / align | M |
| 1 Good Egg moves | B2-B8, B11-B12, B16, G1-G4, A4-A9, D1-D4, K1 / K4 / K6 / K12, H1-H3, J11 | body sensor, edge nudges, slip-up, GCapture pose | L (2-3 weeks) |
| 2 ledges, water, slopes | E1-E2, E9, F1-F7, M1, C1-C5, A10-A12, G5, L5 | hang branches, MarioClimb, shell, drop slides, followers | L (2-3 weeks) |
| 3 suits | J1-J13, D2 | ice wall, MarioStick, tornado centering, real binder for skate / spring | M-L (1-2 weeks) |
| 4 rides and the rest | H4-H21, I1-I3, E3-E8, L2-L3, K2-K15, N1-N3, A7-A8 | tilt input mapping, small per class | L (2-3 weeks) |

About 2-3 months of agent time for all rows verified, most of it running scenarios, not porting: the port is wide,
what it lacks is checking. Runs follow the schedule rule (PCSX2 only after 15:00 and at weekends, one at a time).
