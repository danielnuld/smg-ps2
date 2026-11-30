# Mario: what is left, as code work (no emulator)

Made 2026-11-29 from `study/mario-coverage.md` (129 original actions: 51 line-ported, 64 with shortcuts, 4 partial,
10 missing; 10 % verified against smg-native). This file is the queue for sessions that only write code: every item
is a port from Petari (`build-native-game/sjis/src/Game/Player/...` in smg-native's tree, or the Petari repo) checked
by the host tests and a build, NOT by a PCSX2 run. Each item names its row in `study/mario-coverage.md` (section 1)
for the original function and the gap. When an item is done: tick it here, add its `docs/history.md` note, and add one
line to the "to run" list at the end (what to run with `tools/logicref.sh` later, see #830 / #832 in history.md).

Rules for these sessions: port the original's behaviour exactly (no new `ponytail:` shortcuts that move Mario
differently; a shortcut that stays is named in its row); one issue + PR per item or per small group; keep bss and the
image size in mind (memcheck); describe the original, do not paste it.

## 1. Harness groundwork that is only code (phase 0)

- [x] Port's MLOG: write MarioStatus for every status (today only 10; damage, step, flow, warp, recovery, bury, talk,
      first-person and wait print 0), plus player mode, jump kind (`_430`), rush host and held object, so every later
      comparison can align on them. (Done: game.c mlog_status / mlog_rush / mlog_held, `pm jk rh ho` on both
      lines; not ported, so never printed: FireDamage, AbyssDamage, Stick, Climb, Bump, FrontStep.)
- [x] `MLOG_FIND`: every suit item (Bee/Boo/Fire/Ice/Spring/Rainbow/Flying), rush host (launch/sling/pull star, pods,
      cannon, pipe, poles, ropes), ledge candidates and floor/wall codes per galaxy, printed from the packs.
- [x] `tools/logicdiff.py`: an align-on-event option (compare from the first frame both sides enter a status).

## 2. Missing actions (M)

- [x] B9 Slip-up off a wall while rising (decideSlipUp / trySlipUpJump, mSlipUpContinueHeight, NotWallSlip / NoAction
      codes).
- [x] C5 Hip-drop / jump-drop slide off an actor's top (startHipDropSlide / startJumpDropSlide: landing on an
      unpushable sender).
- [x] D2 Ice Mario on frozen waterfalls: the body sensor's ATYPE_ICEJUMP_WALL attack (statics.inc:862) and the stick +
      wall jump (HeavenlyBeachGalaxy's ColdTwinFallZone star).
- [x] E9 Climb out of water onto a slope (MarioClimb 0x1D: 15 frames walking at 6, not the snap to the ground).
- [x] J5 Bee: stick to a flower (MarioStick 0x16, ATYPE_BEE_FLOWER).
- [x] L5 Gravity and areas following moving parts (the ~16 follower kinds; the converter's FollowId link): today only
      TripodBoss's.
- [x] A7 / A8 Front step (MarioFrontStep 0x20) and bump (MarioBump 0x1E): check in the original's callers whether they
      can fire; port if yes, else mark U with the reason.
- (2P only, leave for last: B15 sky-lab jump, O2 co-star freeze / bind / assist, H18's pointer bind.)

## 3. Partial actions (P): the ones a player meets most

- [x] A16 Mario's body hit sensor: one sphere r 70 at 80 up (`HIT_BODY_R/H`, ~185 uses) -> the original's body r 100 at
      `_2A0` moved by the jump vector, 60 while hanging, and the eye sensors. Touch, pickup, stomp and hurt ranges all
      depend on it: port the sensor set, then go through the uses.
- [x] A9 Walking off an edge: WKFALL nudges, `_414`, draw states `_10._22`, `_1C._13/_14`, the Fur case.
- [x] E2 Ledge climb up / drop / slip-up: tryDrop's wall branches; the hang camera (E1).
- [x] H15 Tornado (TwisterSan / SunakazeKun): centering on the tornado, its actor camera.

## 4. Shortcuts (S) that change how Mario moves (visual-only ones left out)

Ground and walls:
- [x] A2 walk/run: `_34` ice inertia (find the setter outside the decomp's Player files); the quad walk blend.
- [x] A5 side step: forceSetHeadVecKeepSide.
- [x] A6 stair step: `_4C8` and MarioActor `_3E5`.
- [x] A10 floors: `_34` ice; sand / poison / shallow water / sink details.
- [x] A11 riding moving ground: ExCollisionParts, the part reaction (`_7C`), real "moving" flags for leaves / Move joints.
- [x] A12 rail / area push: rail speed for PATH entries lacking arg3; `_EA4`; rush hosts besides launch star / Tamakoro.
- [x] A14 ceiling checks: Fur ceiling flag (`_15`); Wait vs Bury.
- [x] C1 slope walk: the wall-slope push. C2 slope dash: `_A`, `_1E`.
- [x] D1 wall stick / slide: isInhibitWall bits, CubeCamera arg1 1 / 2 draw states. D3 / B8: sendPunch to the wall's
      sensor (D3 / B8 done 2026-11-30).
Jumps:
- [x] B10 forced jumps 0xC / 0xD with their delays; endBind variants (not all m_power_jump; also H14).
- [x] B13 the slide jump's `_428`. B16 consecutive-stomp counter (SE, 1-ups), KoopaJrShip shell count.
Ledges, poles, ropes:
- [x] E1 hang: `_380`, `_F` / `_17`, checkStrikePointToMap, ThroughWall, `_400`, Teresa's thick ball.
- [x] E3 / E5 isMsgRushCancel; NoModel poles' collision. E4 / E5 rails cut at 7600 / 4750. E7 items by the trapeze's
      sensor. E8 the branch jump's world Y.
Swimming / shell / carry:
- [x] F4 / M1 shell: sendPunch / tryJetAttack on walls, thrown shell homing, rebound off walls, gravity in flight.
Spin / attack:
- [x] G1 / G2 spin hit through the new body sensor (A16); homing target at the sensor's place. G5 bury from all landing
      types, not only doLanding's type 1.
Transport:
- [x] H1 / H2 launch / sling star: anything beyond visuals the port skips (check). H3 Pull Star: Mario's pose spin and the
      gap fill onto the capture point; IS_NO_BREAK walls. H8 spring stand turned to the stick. H10 recovery: `_96A`
      setNotSafetyTimer (respawn point). H12 bubble: enemy attacks, goal / switch areas. H17 Screw joint collision.
      H21 dome star slerp from the bind start. (H3 and H21 done 2026-11-29, the rest 2026-11-30; H12 goal / switch areas are placed nowhere.)
Suits:
- [x] J3 Bee on Fur walls: `_15` / `_19` (the merged fix/bee-pullstar-anim reads them as off), Mario.cpp's getGravityVec
      override on a bee wall.
- [x] J6 Boo: per-enemy answers to Teresa Mario. J8 / J10 Ice skate and Spring: the old 50 sphere and its ground (port
      their sensors as the original's). J13 tornado countdown `_544` (done 2026-11-29: Petari has none; J6 / J8 / J10 done 2026-11-30).
Damage / gravity / views:
- [x] K12 BlackHoleCamera for holes without their own; K15 CometRetryButton and the star-pointer death mode.
- [x] L3 2D planes: `_628` kept.

## 5. Open divergences of the Good Egg reference runs (from #832; code reading first)

- [ ] g 0: the original has one more frame carrying the flight's last step; the binder's -5 push lands a frame earlier
      in the port (also at the g 125 landing).
- [ ] The head's stop angle: 2.9 deg (port) vs 2.27 (original), float rounding (smg-native is built IEEE-exact): check
      whether the port's acosEx / JMASinRadian table reads round as the original's.
- [ ] Random parity: Kuribo's wander decides at g 116 vs 127; StarPiece::launch's source of the g 197 / 202 draws; a
      ShootingStar burst at g 452 the original lacks; seeds differ at g 0.

## To run later (when an emulator session comes)

One line per finished item: replay name, galaxy/scenario, what must match. Known scenarios:
- Bee wall: HoneyBeeExGalaxy/1 (WallClimbEXAZone): bee mushroom (-15750, 12400, -1050) in a box (spin it open), Fur face
  (-16729.8, 48483.3, -16923.8) normal (-0.707, 0, -0.707). Suits only by picking the item up: changing the player mode
  through the put hook crashes the original.
- Pull Star: StarDustGalaxy/1, first GCaptureTarget at (-1603, -20936, -19707).
- Good Egg egg-walk / egg-slope: tools/logicref/egg-walk.json, egg-slope.json.

Finished items:
- MLOG statuses (section 1): rebuild smg-native's ref ELF (ref-wt, oracle_mario.cpp with `jk rh ho`), rerun egg-walk
  on both: the status column must stay None / matching, `rh` ScenarioStarter at g 0 on both sides only if the
  original's flight still binds then, `jk` equal at each jump (0 / 1 / 2 / 5 ...). Then a launch star and a Pole run
  for `rh`, a BombHei pick-up for `ho`.
- Batch of 2026-11-29 (section 1.2 / 1.3, 2, 3 and the ticked items of 4: B9 C5 D2 E9 L5 A16 A9 E2 H15 A2 A5 A6 A10
  A11 A12 A14 C1 C2 D1 E1 G1 G2 G5 H3 H21 J13; J5 / A7 / A8 are never reached in the original, marked U). Run
  egg-walk / egg-slope again first: A16 (body sensor r 100 at _2A0) touches every stomp, pickup and hurt range. Then:
  B9 a wall slip-up in Good Egg; C5 a hip drop on a Kuribo; D2 HeavenlyBeachGalaxy ColdTwinFallZone as Ice Mario;
  E9 out of the water up a slope (OceanRingGalaxy); L5 a gravity / area on a moving part (needs the slice.py FOLT
  repack); H15 a TwisterSan / Sandstorm jump (SandClockGalaxy); H3 StarDustGalaxy/1's Pull Star; H21 a dome's blue
  star; D1 a CubeCamera area with arg1 1 / 2 (needs camera.py's CARE repack); A11 a Move joint / CoconutTreeLeaf ride.
- Section 4, batch of 2026-11-30 (mt/s4-*: B10 B13 B16 D3/B8 E3 E4 E5 E7 E8 F4 M1 H1 H2 H8 H10 H12 H17 J3 J6 J8 J10 K12
  K15 L3). First: B10 (about 30 bind ends and jumps switched to the original's variant) and J10 (every Spring landing
  through checkGround): pipe exits, JumpStand, Pole / Plant / Creeper / Trapeze / SwingRope ends, BigBubble, GCapture,
  dome star, WaterRoad, SlingShooter, QuestionCoin arg1 0, a Begoman hip drop (a tiny hop), TripodBoss's shell break;
  Spring hops / high jump / wall bounce / hip drop. Then: KoopaJrShipLv1 five shell stomps -> 1-up (B16); a slide
  jump ignores the stick 30 frames (B13); CosmosGardenGalaxy/1 every beanstalk grows and climbs (E4, 8 Plants);
  long creepers HoneyBeeKingdom/3, ReverseKingdom/3; a miss while on a pole / vine lets go (E3/E5); NoModel poles
  invisible and climbable (CosmosGarden/1, Factory/3, IceVolcano/2); a 1-up / star chip taken from a trapeze (E7);
  a spin into a WoodBox / PunchBox side breaks it (D3/B8); a red shell homes (TearDropGalaxy/1, OceanRing/1), a green
  one does not; swim with a shell into a closed chest (F4); SW_A launch stars wait for their switch (BattleShip/2,
  Factory/1) and the Observatory greens wait for all greens (H1/H2); JumpStand turns Mario to the stick (H8); a push
  by an edge then a fall: the respawn is not the pushed spot (H10); CubeBubbleExLv2 bubble into Birikyu / HomingKiller
  / flame bursts (H12); after the repack the screw / valve collisions on their joints (Factory, OceanFloaterLand,
  OceanRing: H17); HoneyBeeExGalaxy/1 Bee stays on the Fur wall (J3); Boo Mario touching a Kabokuri / BasaBasa
  bounces and loses the suit (J6, PhantomGalaxy/1); Ice skate strokes / land back (J8); a black hole with no camera
  (K12); a comet miss: retry buttons with the cursor (K15).
