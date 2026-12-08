"""Phase-1 slice converter: one SMG scenario -> one little-endian blob for the PS2 engine.

usage: python tools/slice.py data/fs/files HeavensDoorGalaxy 2 out/slice.bin [--simplify=R]
       python tools/slice.py --selftest

Which stages and layers: budget.py's scenario logic (ScenarioData masks, StageObjInfo placement, Petari
StageDataHolder). Rows read from `jmp/placement/<layer>/{objinfo,planetobjinfo}` and `jmp/start/<layer>/startinfo`;
zones placed by `stageobjinfo` rows of the stage that holds them (pos + dir in degrees, StageDataHolder
calcPlacementMtx). Rails from `jmp/path/commonpathinfo` + `commonpathpointinfo.<n>` (control point pnt0 only).
Models: every placed planet (PlanetMapDataTable names) and the archives of the object types in OBJ_TYPES, through
geom.py (triangles per matrix group, simplified to R when R < 1). KCL copied as on disc (big-endian) from each planet
archive, converted to little-endian (kcl_to_le). Streaming layout of a scenario: packs() (task 5.1).

Blob (all little-endian; every payload starts 16-byte aligned, for DMA):
  header  'SMGS' u32 version=5, u32 chunk count, u32 pad          (16 B)
  chunk   tag[4], u32 payload size, 8 B pad, payload               (16 B header, payload padded to 16)
  'TYPE'  u32 n, n × char[32]                  type names; OBJS/STRT rows index this table
  'ZONE'  u32 n, n × {char[32] name, f32 pos[3], f32 rot[3]}   world placement; zone 0 = main stage (identity).
          Everything else placed in a zone is already in world space (to_world); CAMS stays zone-local
  'ZPAR'  u32 n, n × s32 parent zone (-1 for the main stage): the zone chain for streaming
  'OBJS'  u32 n, n × ROW;  'STRT' same layout (Mario start points, arg0 their MarioNo, arg1 their Camera_id)
          ROW = {u16 type, u16 zone, s32 l_id, s32 path_id, f32 pos[3], f32 rot[3], f32 scale[3], s32 arg[8],
                 s16 sw[5] (SW_FIELDS, -1 none), s16 group (GroupId, -1 none)}  (92 B)
  'PATH'  u32 n, n × {u16 zone, u16 closed, s32 id, u32 npts, u32 nraw, s32 stop_type (path_arg1), s32 path_arg0 (RaceRail's race id),
          f32 pts[npts][3], f32 raw[nraw][3], nraw × {f32 coord, s32 arg0, s32 arg5}, nraw × {s32 arg1, s32 arg2}}:
          pts the rail as a polyline (Bezier parts sampled, bezier_polyline), raw its JMap points (pnt0), each with its
          distance along pts and its point_arg0 / point_arg5 (map parts: speed, stop time), point_arg1 / 2 (Rock).
          The arg5 word of a rail whose points set point_arg7 1 (MapPartsRailMover's speed from a time) or whose
          path_arg4 is set (its RailInitPosType): max(arg5, 0) | bit 30 (point_arg7 1) | on the first point
          (path_arg4 + 1) << 28 (rail_arg5)
  'MODL'  u32 n, n × {char[32] name, f32 bounding radius}
  'KCL '  u32 n, n × {char[32] model, u32 size, bytes[size] (little-endian KCL, kcl_to_le), pad to 4}
  'VUMD'  u32 n, 12 pad, n × {char[32] name, u32 ngroups, f32 qscale, 8 pad, ngroups × {u32 nverts (3 per
          triangle), u16 tex, u16 nbatch, u8 blend (0 opaque, 1 blended, 2 additive, 3-5 frame buffer
          tints, 6 multiplied by the texture alpha, 7 subtracted: render.c init_blend_states), u8 z_write, u8 alpha, u8 lit
          (1 lit, 2 environment-mapped: f32 env[12] after the header, 3 camera-lit alpha: f32 air[64] after it, air_table),
          u8 strip (strip_batches' formats; 4 VU1RimStrip: f32 rim[4] after the header, rim_fit), u8 share (a layer pass on the strips of the group that many back: per
          batch only its UVs or normals), u8 proj (lit 3: VU1AirProj; lit 1: bit k < 2 GX_LIGHTk out of its light mask, bit 2 f32 amb[4] after the header: its material's ambient, bit 3 then f32 rim[4]: lit_rim_fit; any: bit 4 not dithered, a sky pass under another), u8 cull (1: GX_CULL_BACK, clockwise on screen kept),
          nbatch × {u16 emitted, u16 unique} padded to 16, then per batch (index_batches): s16 pos[unique][4]
          (x, y, z in steps of qscale, w = 7 * matrix slot), s16 uv[unique][2] if textured, s8 normal[unique][4] if
          lit (x 127), u8 rgbi[emitted][4] (colour + unique index), each array padded to 16}}
          an entry with no groups and a first pad word k > 0 is an alias: entry k - 1 of the chunk (an earlier one, an
          older engine draws nothing for it) with the same groups, BTK and BVAS, none with SWAP (GStar / StarReturnDemoStarter: one GrandStar), drawn from it
  'LGHT'  the scenario's area lights and its zones' LightID tables (tools/light.py)
  'CORD'  u32 n, n x u16 OBJS row: the rows in the original's creation order (tools/placeorder.py)
  'TLGT'  u8 per TYPE: its actor light type (tools/lighttype.py, light_types.json: 0 Player 1 Strong 2 Weak 3 Planet, 255)
  'GRAV'  u32 n, n × {u16 kind, u16 flags, s32 priority, s32 inverse, f32 range, f32 distant, f32 m[12] (x, y, z
          axes and translation, world), f32 p[4], s32 OBJS row}  (88 B): grav_record, Petari GravityCreator.cpp per kind; then
          the wires' points, f32 xyz each
"""
import itertools
import json
import math
import os
import re
import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import budget as B
import camera
import geom
import jpa
import light
import msg
import placeorder
import numpy as np
from PIL import Image
import skin
import tex

RESIDENT = ("Coin", "StarPiece", "SuperSpinDriver")  # OBJ_TYPES in phase 0b's RESIDENT set (out/sets.json): the resident pack
SKINNED = ("Mario", "MarioFace", "MarioHandL", "MarioHandR")  # MarioActor::initFace: MarioFace (LuigiFace), its 8 faces on Face0..7 (game.c face_draw); initHand: MarioHandL / R, their 8 hands on HandL00..07 (game.c hands)
# placed classes drawn skinned and animated by their own BCKs (the scenario's ANIM chunk, "<class>/<clip>" in
# lower case); their model archive is the class name
# the placed classes whose archive has a Wait clip and no own-named one (NPCActor / walker idles: Kinopio, Penguin,
# TakoHei...): skinned, so obj_anim plays their Wait (tools: out/wait_classes.json, 2026-10-24)
WAIT_SKINNED = ("GCaptureTarget", "SuperSpinDriver", "SpinDriver", "Kinopio", "TakoHei", "BeeFlowerHover", "JumpSpider", "YellowChip", "Penguin", "TimerPieceBlock", "KoteBug", "SmallStone", "MechanicKoopaMini", "TicoRail", "SplashPieceBlock", "BlueChip", "JetTurtle", "Meramera", "Caretaker", "WarpPod", "HoneyBee", "Teresa", "JumpStand", "AssemblyBlockPartsTimerA", "Karon", "StinkBugSmall", "SuperSpinDriverPink", "BegomanSpike", "Poihana", "StringSpider", "AssemblyBlockPartsIceB", "BlueStarCupsulePlanet", "FireBallBeamKameck", "KinopioAstro", "SuperSpinDriverGreen", "TicoGalaxy", "TicoStarRing", "Rabbit", "IceMeramera", "FireBubble", "TicoAstro", "SamboHead", "BombTeresa", "SplashCoinBlock", "StarReturnDemoStarter", "TimerCoinBlock", "PenguinRacer", "MarioLauncher", "TicoReading", "HipDropSwitch", "PenguinMaster", "CollectTico", "GrandStar", "PenguinCoach", "AstroDomeDemoStarter", "AstroDomeBlueStar", "GrandStarReturnDemoStarter", "BegomanBaby", "TeresaChief", "TicoComet", "TicoShop", "DesertLandUpSwitch", "BossBegoman", "BegomanSpring", "HipDropTimerSwitch", "PenguinStudent", "TalkSyati", "HoneyQueen", "AssemblyBlockPartsIceD", "AssemblyBlockPartsIceE", "BallBeamer", "TeresaRacer", "BombBird", "BegomanSpringHide", "ShellfishCoin", "PenguinSkater", "IceMerameraKing", "AssemblyBlockPartsIceC", "BossKameck2", "WaterBazooka", "Syati", "PenguinRacerLeader", "Polta", "DharmaSambo", "SurfRay", "ElectricBazooka", "GoldenTurtle", "ShellfishYellowChip", "KuriboChief", "StinkBugParent", "KoopaVs1", "KoopaVs2", "KoopaVs3", "Peach", "TrickRabbitFreeRun", "TrickRabbitFreeRunChild", "BossKameck", "ExterminationCheckerKuribo", "TombSpider", "TripodBossCore", "TripodBossEyeLight", "TripodBossEyeLightBloom", "RosettaReading", "BossStinkBug", "BossStinkBugWing", "BossStinkBugBombLauncher", "BossStinkBugDemo", "TombSpiderPlanet", "TombSpiderCocoon", "TombSpiderGland", "TombSpiderVitalSpot")  # RosettaReading: its DemoRosettaReading (the reading demo's talk anim)
WAIT_ARC = {"TimerPieceBlock": "CoinBlock", "TicoRail": "Tico", "SplashPieceBlock": "CoinBlock", "JetTurtle": "Koura", "SuperSpinDriverPink": "SuperSpinDriver", "FireBallBeamKameck": "Kameck", "KinopioAstro": "Kinopio", "SuperSpinDriverGreen": "SuperSpinDriver", "TicoGalaxy": "TicoFat", "TicoStarRing": "Tico", "Rabbit": "MoonRabbit", "TicoAstro": "Tico", "SplashCoinBlock": "CoinBlock", "StarReturnDemoStarter": "GrandStar", "TimerCoinBlock": "CoinBlock", "PenguinRacer": "Penguin", "TicoReading": "Tico", "CollectTico": "StrayTico", "AstroDomeDemoStarter": "SuperSpinDriver", "AstroDomeBlueStar": "GCaptureTarget", "GrandStarReturnDemoStarter": "GrandStar", "TeresaChief": "Teresa", "PenguinStudent": "Penguin", "TalkSyati": "Syati", "BegomanSpringHide": "BegomanSpring", "ShellfishCoin": "Shellfish", "PenguinSkater": "Penguin", "BossKameck2": "BossKameck", "PenguinRacerLeader": "Penguin", "GoldenTurtle": "KouraShine", "ShellfishYellowChip": "Shellfish", "KoopaVs1": "Koopa", "KoopaVs2": "Koopa", "KoopaVs3": "Koopa", "TrickRabbitFreeRun": "TrickRabbit", "TrickRabbitFreeRunChild": "TrickRabbit", "ExterminationCheckerKuribo": "Kuribo"}
SKINNED_OBJ = ("SeaBottomTriplePropeller", "NokonokoLand", "BegomanBabyLauncher", "SandUpDownTriRock", "JellyfishElectric", "MarioFreezeIce", "MarioTornado", "MarioFireBall", "WaterColumn", "MorphItemNeoHopper", "MorphItemNeoBee", "MorphItemNeoTeresa", "MorphItemNeoIce", "MorphItemNeoFire", "MorphItemNeoFoo", "MorphBubble", "CrystalBox", "CrystalBoxBreak", "BeeMarioWing", "TeresaMario", "TeresaLuigi",  # MorphItemObjNeo (Appear), its containers, the bee's wings, Boo Mario
               "RunawayRabbit", "DemoRabbit", "TrickRabbit", "TrickRabbitBaby", "RunawayTico", "TicoBaby", "LightDome",
               "TreasureBoxKinokoOneUp", "TreasureBoxCoin", "TreasureBoxEmpty", "TreasureBoxGoldEmpty", "TreasureBoxCrackedKinokoOneUp", "TreasureBoxCrackedAirBubble", "TreasureBoxBlueChip", "TreasureBoxYellowChip", "TreasureBoxKinokoLifeUp", "TreasureBoxCrackedKinokoLifeUp", "TreasureBoxCrackedEmpty", "DesertLandDownSwitch", "DesertLandUpSwitch", "PhantomShipPropellerBig", "PhantomShipPropellerSmall", "ValveSwitch", "SpinLeverSwitch", "LavaBreakColumn", "LavaObstacleRockHomeB", "LavaFallDownColumnA", "LavaFallDownColumnB", "HeavenlyBeachUnderRock", "ShutterDoorC", "ShutterDoorD", "ShutterDoorE", "MechaKoopaPartsCaterpillar", "IceVolcanoAppearStepA", "IceVolcanoAppearStepB", "IceVolcanoClimbingWall", "IceUpDownShutterDoorA", "LavaBreakRockA", "HeavenlyBeachTopRock", "LavaBreakBridge", "LavaBreakRockB", "LavaBreakRockC", "LavaBreakRockD", "TeresaRacePartsB", "TeresaRoomDoor", "JumpBeamer", "JumpBeamerHead", "BombHei", "BigFan", "BigFanNoLeg", "BigFanWind", "DesertMovingLand", "LavaHomeVolcanoFlow", "DarknessRoomDoorA", "TeresaMansionDoorA", "TeresaMansionDoorB", "TeresaMansionEntranceDoor", "Pukupuku", "Kabokuri", "Snakehead", "SnakeheadSmall", "SunakazeKun", "TwisterSan", "TwisterSanSlim", "SunakazeKunTrap", "SeaGull", "FishA", "FishB", "FishC", "FishD", "FishE", "FishF", "TeresaWater", "CoconutTreeLeaf", "EyeBeamer", "EyeBeamerBeam", "KoopaBattleMapStair", "KoopaBattleMapStairBig", "KoopaBattleMapStairTurn", "WaterLeakPipe", "FirePressureRadiate", "WaterPressure", "WaterBullet", "Balloonfish", "FirePressure", "FireBullet", "MagicBell", "Metbo", "Mogucchi", "MogucchiHole", "Mogu", "MoguStone", "MoguHole", "Kanina", "KaninaRed", "Jellyfish", "BasaBasa", "BasaBasaIce", "Gesso", "SearchBeamer", "RingBeamer", "JumpBeamerBeam", "FlowerGroup", "FlowerBlueGroup", "CutBushGroup", "DinoPackun", "OtaKing", "OtaKingFoot", "TicoFat", "Tico", "CocoSambo", "CocoSamboHead", "HanachanHead", "HanachanBody", "HanachanBodyS", "Kuribo", "Takobo",
               "Karikari", "Butterfly", "PackunPetit", "KuriboMini", "DinoPackunEggShellBreak", "PackunPetitHead",
               "RockBreak", "WanwanRollingBreak", "Unizo", "UnizoLand", "UnizoShoal", "UnizoBreak", "UnizoLandBreak", "UnizoShoalBreak", "KoopaStatueBreak", "HipDropRockBreak", "BegomanBrokenPiece", "PunchingKinoko", "OtaKingMagma", "OtaKingLongFoot", "WoodBoxBreak",
               "CrystalCageSBreak", "CrystalCageLBreak", "BenefitItemOneUp", "BenefitItemLifeUp", "FlipPanel", "FlipPanelReverse", "OtaRock",
               "HammerHeadPackun", "PackunLeaf", "Plant", "CreeperLeaf", "Petari", "Butler", "TicoDomeLecture", "Rosetta", "ButlerExplain", "ButlerMap",
               "PhantomShipPropellerSmall", "PhantomShipPropellerBig", "PhantomShipBridge",  # AnmModelSwitchMove without SW_A: Move at once (obj_anim: its only clip)
               "PStar", "GStar", "SpinTico", "MarioHair", "AstroCore", "LuigiNPC", "LuigiEvent",
               "DemoPeachCastleGate", "PicketSwitch", "PicketSwitchBig", "CapsuleCage", "KeySwitchOwned", "ChildKuribo", "ChildIceMeramera", "BreakableCageBreak")  # PStar / GStar: the star return demos' PowerStar / GrandStar (clip names fit 31 chars)
SKINNED_OBJ += ("ScrewSwitch", "ScrewSwitchReverse")  # their ScrewSwitchOn / ScrewSwitchReverseOn (game.c update_screws)
SKINNED_OBJ += ("WaterBazookaCapsule", "MogucchiShooter", "WaterBazookaBreak", "ElectricBazookaBreak", "ElectricBullet")  # WaterBazooka.cpp's parts (game.c water_bazooka.inc): the capsule's BVAs, the shooter's actions, the break models' Break, ElectricPressureBullet's Shot / Move
SKINNED_OBJ += tuple(c for c in WAIT_SKINNED if c not in SKINNED_OBJ)
SKINNED_OBJ += ("BossBegomanHead", "ChildKameck", "BkDemo")  # BkDemo: BossKameckBattleDemo (its clip names fit 31);  # BossBegoman's PartsModel (its own clips: On, Off, Turn...)
SKINNED_OBJ += ("TicoShopGoodsOneUp", "TicoShopGoodsLifeUp")  # TicoShop: NPCData TicoShopItem goods on StarPieceR / StarPieceL (Shake)
SKINNED_OBJ += ("TicoCometGoodsStar",)  # TicoComet: NPCData TicoCometItem goods on StarPieceL / StarPieceR (LeftRotate / RightRotate)
SKINNED_OBJ += ("CircleShell", "CircleStrawberry")  # SmallStone.cpp: WindLoop / WindEnd, CircleShell's Kind BVA (game.c stone_pose)
SKINNED_OBJ += ("IceMerameraKingShock", "IceMerameraKingBreak")  # IceMerameraKing: its ShockWave's Shock, its break model's Break
SKINNED_OBJ += ("Banekiti",)  # Banekiti.cpp: Wait / Repel (game.c banekiti.inc)
SKINNED_OBJ += ("BumpAppearPlanet",)  # BumpAppearPlanet.cpp: BumpAppearPlanetPush / Pull, its B / C collisions on their joints (game.c bump_appear_planet.inc)
SKINNED_OBJ += ("DashRing",)  # DashRing.cpp: Loop / Start / End / Revival (game.c update_drings)
SKINNED_OBJ += ("QuarterRollGravityRoomArrow",)  # its RollGravityA / B (Reverse) clips (game.c statics.inc st_qrarrow)
SKINNED_OBJ += ("DeadLeaves", "DesertMovingLandSmall")  # DeadLeaves.cpp: Spin (game.c update_givers); DesertMovingLand's small one: Vibration (update_dlands)
SKINNED_OBJ += ("PrizeRing",)  # PrizeRing.cpp: Start / Loop / End, its Number BVA (game.c syati.inc)
SKINNED_OBJ += ("CrystalCageMoving",)  # Wait / CoreWait, its BreakOutside / BreakInside effects (statics.inc st_ccm)
SKINNED_OBJ += ("SpaceShipStep",)  # Wait / OnMario / Break, its Appear effect (statics.inc st_sstep)
SKINNED_OBJ += ("MechaKoopaPartsArmRight", "MechaKoopaPartsArmLeft")  # Front / Rear / BreakStart, the right one's Spark / BlackSmoke (statics.inc st_mkarm)
SKINNED_OBJ += ("QuestionBoxMoveStepA", "QuestionBoxMoveStepB", "QuestionBoxMoveStepC")  # QuestionBoxGalleryObj: its On / Off clips (statics.inc st_qbox)
SKINNED_OBJ += ("JumpGuarder", "JumpGuarderHead")  # JumpGuarder (game.c update_rbeamers: rbeamer 3) and its head
SKINNED_OBJ += ("SubmarineVolcanoBigColumnBreak",)  # SubmarineVolcanoBigColumn: its break model's Break (statics.inc)
SKINNED_OBJ += ("LavaObstacleRockShell", "LavaObstacleRockHomeA", "ForestObstacleWoodA")  # HipDropMoveObj / HipDropDemoMoveObj: Move, the collision on the Move joint (game.c update_hipmoves)
SKINNED_OBJ += ("DinoPackunVs2", "DinoPackunEggShellBreakVs2")  # DinoPackun (getVsCount 2): DinoPackun2's clips, its shell break model's Break (game.c dino)
SKINNED_OBJ += ("DharmaSambo", "DharmaSamboPartsHead", "DharmaSamboPartsBody")  # DharmaSambo.cpp: its stack, its parts' head / body looks (setHead: "<archive>!<materials>" dropped) (game.c dharma.inc)
SKINNED_OBJ += ("MarblePlanetCore", "MarblePlanetElectron")  # MarblePlanet: its core's BCK frame by the electrons left, the electrons' own clip (statics.inc st_mp_*)
SKINNED_OBJ += ("TicoFatGoodsStarPiece",)  # TicoFat: NPCData TicoFatItem goods on StarPieceL / StarPieceR (TicoFatGoodsStarPiece / ..Far clips)
# Koopa (Petari Boss/Koopa*.cpp, game.c koopa.inc): the clips of KoopaParts / KoopaFireStairs / KoopaShockWave / KoopaFireShort
SKINNED_OBJ += ("KoopaThornBreak", "KoopaShockWave", "KoopaShockWaveShadow", "KoopaFire", "MeteorStrikeBreak", "KoopaRock", "KoopaRockBreak", "KoopaRollBall", "KoopaJr", "KoopaJrShip")  # Vs3: the rock, its break, the roll ball, the demo casts (KoopaParts::initVs3)
KOOPA_PARTS = ("KoopaThorn", "KoopaArmorBreak", "KoopaThornBreak", "KoopaFire", "KoopaShockWave", "KoopaShockWaveShadow", "MeteorStrike", "MeteorStrikeBreak", "KoopaPlanetShadow")
SKINNED_OBJ += ("TripodBoss", "TripodBossGuardWall")  # TripodBoss: its StartDemo / EndDemo joints (Body, legs); the guard wall's 2ndDemo
SKINNED_OBJ += ("HoneyQueenWing",)  # HoneyQueen::init: createModelObjNpc 羽 on its Center joint, startBck / startBtk HoneyQueenWing
SKINNED_OBJ += ("TamakoroWithTutorial", "TamakoroTutorial", "ConcreteBlockBreak", "WaterfallCaveCoverBreak")  # Tamakoro.cpp: its Ring joint upright, its Tamakoro BVA; TamakoroTutorial: a SignBoard with its actions (game.c tamakoro.inc)
SKINNED_OBJ += ("Kiraira", "KirairaRail")  # Kiraira.cpp: Stop, Down / RailDown, RevivalStart / RailRevivalStart, Revival / RailRevival (game.c ki_bck); a KirairaRail's from Kiraira.arc (ANIM_ARC)
SKINNED_OBJ += ("Dodoryu", "DodoryuLeadHill", "DodoryuRabbit", "DodoryuHillA", "DodoryuHillB", "DodoryuHillC")  # Dodoryu.cpp: the boss, its DodoryuLeadHill / DodoryuRabbit / DodoryuHill pieces (Lead, Fade) (game.c dd_*)
SKINNED_OBJ += ("SnakeFish",)  # (SkeletalFishBaby)
# SkeletalFishBoss (Kingfin): its body, its PartsModels SkeletalFishBossHeadA / ScarFlash, its guards (and the demo ones), its break model (game.c sf_*)
SKINNED_OBJ += ("SkeletalFishBoss", "SkeletalFishBossHeadA", "SkeletalFishGuard", "SkeletalFishBossBreak", "SkeletalFishBossScarFlash")
#  # SkeletalFishBaby::init: initModelManagerWithAnm SnakeFish (Swim / Death; game.c sf_*, its joints on its rail)
SKINNED_OBJ += ("KoopaJrShip", "KoopaJrShipBreak", "KoopaJrShipPod", "KoopaJr", "DemoKoopaJrShip")  # KoopaJrShip.cpp: Arrival / Damage, its break and pod models (Break, Escape), KoopaJr's ShipBattle clips (game.c koopajr_ship.inc)
SKINNED_OBJ += ("BeamGoRoundBeam",)  # BeamGoRoundPlanet::initBeam: its 16 beams' model (BTK BeamGoRoundBeam; game.c bgr_*)
SKINNED_OBJ += ("GhostMario", "GhostLuigi")  # GhostPlayer::init: initModelManagerWithAnm GhostMario / GhostLuigi, posed by Mario's clips (game.c gh_*)
SKINNED_OBJ += ("HatchWaterPlanet",)  # HatchWaterPlanet.cpp: its BCK HatchWaterPlanet at its demo's Open (game.c statics.inc st_hatch)
SKINNED_OBJ += ("PoltaLeftArm", "PoltaRightArm", "PoltaBodyBreak", "PoltaArmBreak", "PoltaFormationRock", "PoltaGroundRockBreak")  # Polta.cpp / PoltaArm.cpp / PoltaGroundRock.cpp: their ModelObjs (startAction, BreakLevel / demo BVAs)
# MapObjActor::initialize (tryStartAllAnim): a placed class whose model archive holds a BCK of the archive's name
# plays it from the start; such classes are drawn skinned too (AUTO_SKINNED, class -> archive, filled by placement)
AUTO_SKINNED = {}
# PlanetMap::init (PlanetMap.cpp:67): a planet whose archive holds animations of its name plays them all
# (startAllAnim); the BCK ones skinned here (their BTKs play on every model: anim_btk). ponytail: PhantomHolePlanet
# left static (its collision follows its BCK's Move joint: PlanetMap.cpp:56, no moving planet collision here);
# HatchWaterPlanet is a class of its own (SKINNED_OBJ, statics.inc st_hatch); TeresaMansionPlanetB's BRK not played
ANIM_PLANETS = ("PlanetRocket", "PlanetDisk", "ChoConveyorPlanetB", "BeamGoRoundPlanet")  # HomePlanet: its BCK moves no joint; BeamGoRoundPlanet: a MapObjActor (tryStartAllAnim), its Move collisions on move1 / move2
# the demo camera sheets' anim cameras (DemoCameraKeeper AnimCameraName: a .canm of the target cast's archive): (class,
# canm stem) per scenario, filled by demo_chunk and baked by canm_chunk (called after it)
DEMO_CANM = set()
DEMO_NAMES = set()  # the scenario's DemoGroup names (demo_chunk), for canm_chunk
_auto_anim = {}


def auto_anim(fsp, arc):
    """The archive holds <arc>.bck (tryStartAllAnim's own-named clip)."""
    if arc not in _auto_anim:
        p = Path(fsp) / "ObjectData" / f"{arc}.arc"
        _auto_anim[arc] = p.exists() and any(n.rsplit("/", 1)[-1].lower() == arc.lower() + ".bck"
                                             for n, _ in B.rarc_files(p.read_bytes()))
    return _auto_anim[arc]


ANIM_ARC = {"TamakoroWithTutorial": "Tamakoro", "TamakoroTutorial": "SignBoard", "DemoKoopaJrShip": "KoopaJrShip", "BegomanBabyLauncher": "BegomanLauncher", "KeySwitchOwned": "KeySwitch", "ChildKameck": "Kameck", "BkDemo": "BossKameckBattleDemo", "ChildKuribo": "Kuribo", "ChildIceMeramera": "IceMeramera", "MorphBubble": "ItemBubble", "MorphItemNeoHopper": "PowerUpHopper", "MorphItemNeoBee": "PowerUpBee", "MorphItemNeoTeresa": "PowerUpTeresa", "MorphItemNeoIce": "PowerUpIce", "MorphItemNeoFire": "PowerUpFire", "MorphItemNeoFoo": "PowerUpFoo", "RunawayRabbit": "TrickRabbit", "DemoRabbit": "TrickRabbit", "RunawayTico": "Tico", "LuigiEvent": "LuigiNPC", "TicoDomeLecture": "Tico", "ButlerExplain": "Butler", "ButlerMap": "Butler", "PStar": "PowerStar", "GStar": "GrandStar", "CocoSambo": "CocoSamboBody", "Karikari": "Karipon", "BenefitItemOneUp": "KinokoOneUp",
            "BenefitItemLifeUp": "KinokoLifeUp", "HammerHeadPackun": "PackunFlower", "Plant": "PlantSeed", "FlowerGroup": "Flower", "FlowerBlueGroup": "FlowerBlue",
            "CutBushGroup": "CutBush", "FirePressureRadiate": "FirePressure", "JumpBeamer": "JumpBeamerBody", "TreasureBoxKinokoOneUp": "TreasureBox", "TreasureBoxCoin": "TreasureBox", "TreasureBoxEmpty": "TreasureBox", "TreasureBoxGoldEmpty": "TreasureBoxGold", "TreasureBoxCrackedKinokoOneUp": "TreasureBoxCracked", "TreasureBoxCrackedAirBubble": "TreasureBoxCracked", "TreasureBoxBlueChip": "TreasureBox", "TreasureBoxYellowChip": "TreasureBox", "TreasureBoxKinokoLifeUp": "TreasureBox", "TreasureBoxCrackedKinokoLifeUp": "TreasureBoxCracked", "TreasureBoxCrackedEmpty": "TreasureBoxCracked"}  # where a class's clips are when not in its own-named archive
ANIM_ARC.update({"DharmaSamboPartsHead": "DharmaSamboParts", "DinoPackunVs2": "DinoPackun2", "DinoPackunEggShellBreakVs2": "DinoPackunEggShellBreak"})  # DinoPackun::init: initModelManagerWithAnm DinoPackun2 (getVsCount 2)
ANIM_ARC.update({c: a for c, a in WAIT_ARC.items() if c not in ANIM_ARC})
# Air.cpp (NameObjFactory Air / PriorDrawAir / ProjectionMapAir / AirFar100m): no collision (Air::init makes none);
# baked at the colours they rest at: tryStartAllAnim(own name), then appear's Appear at its end (setAllAnimFrameAtEnd)
AIR = {"HomeAir": "HomeAir~appear:99", "SphereAir": "SphereAir~appear:59", "DarknessRoomAir": "DarknessRoomAir~appear:59",
       "SunsetAir": "SunsetAir~sunsetair:59", "FineAir": "FineAir", "DimensionAir": "DimensionAir~dimensionair:0",
       "TwilightAir": "TwilightAir"}
# ProjectionMapAir (NameObjFactory: SunsetAir, FineAir; Air.cpp:160 initModel): its clouds' texture matrices are
# ViewProjmap (J3DTexMtx mode 8: DisplayListMaker::checkViewProjmapEffectMtx's ViewProjmapEffectMtxSetter makes their
# effect matrix the camera's projection; its ProjmapEffectMtxSetter moves only mode 7 ones, none here): the clouds sit
# on the screen (model_groups: VU1AirProj, render.c vproj_matrix)
PROJ_AIR = ("SunsetAir", "FineAir")
# ponytail: materials left out of a model, the renderer cannot reproduce them: DemoPeachCastleGate's Dark_v_x, a
# black vignette on a plane before the arrival camera, blended by its vertex alpha (VU1 batches keep no vertex alpha:
# it would black the screen out)
DROP_MATERIALS = {("DemoPeachCastleGate", "Dark_v_x")}
NO_DRAW = ("Hanachan", "SkeletalFishBaby", "ChildSkeletalFishBaby", "ExterminationSkeletalFishBaby", "GhostPlayer", "ExterminationKuriboKeySwitch", "RunawayRabbitCollect", "TrickRabbitFreeRunCollect")   # skinned models converted with SKIN data (milestone 3); Mario's clips go in ANIM
OBJ_TYPES = ("Coin", "PurpleCoin", "StarPiece", "Kuribo", "CirclePurpleCoinGroup", "PurpleRailCoin", "CircleCoinGroup",
             "RailCoin", "SuperSpinDriver", "StarPieceGroup", "StarPieceFlow")
# classes whose first NameObjFactory archive is not their model (OtaKing's is FireBall, Tico's TicoBaby): the model
# camera animations baked for a class from another archive: class -> (CANM name prefix, archive)
CANM_ARC = {"GrandStarReturnDemoStarter": ("gsr", "DemoAstroReturn"), "TripodBoss": ("tripodboss", "TripodBoss"), "TripodBossGuardWall": ("tbwall", "TriPodBossGuardWall"),
            "AstroDomeDemoStarter": ("adds", "AstroDomeDemoCamera"),  # initAnimCamera "AstroDomeDemoCamera.arc"  # initAnimCamera "DemoAstroReturn.arc"
            # PrologueDirector: initAnimCamera on its ModelObjs 背景書割 ("DemoLetter") and マリオの経路 ("DemoPeachCastleGate")
            "PrologueDirector": ("prologue", ("DemoLetter", "DemoPeachCastleGate")),
            "BossStinkBug": ("bsbdemo", "BossStinkBugDemo"),
            "BossKameck": ("bkdemo", "BossKameckBattleDemo"), "BossKameck2": ("bkdemo", "BossKameckBattleDemo"),
            "TombSpider": ("tspdemo", "TombSpiderPlanet"), "KoopaVs1": ("koopa", "Koopa"), "KoopaVs2": ("koopa", "Koopa"), "KoopaVs3": ("koopa", "Koopa"), "SkeletalFishBoss": ("sfb", "SkeletalFishBoss")}  # SkeletalFishBoss::initCamera: its four event camera anims;  # TombSpiderDemo: initAnimCamera on its planet (Appear, Battle2ndStart, Death)  # BossKameckDemoPosition: initAnimCamera on BossKameckBattleDemo  # its DemoPositionControllers: initAnimCamera on BossStinkBugDemo
MODEL_ARC = {"TrickRabbitFreeRunChild": "TrickRabbit",  # TrickRabbitSnow (TrickRabbitSnowCollect::initRabbits): initModelManagerWithAnm TrickRabbit; the collector has no model (NO_DRAW)
             "TamakoroTutorial": "SignBoard",  # TamakoroTutorial::init: initModelManagerWithAnm SignBoard
             "Tico~5": "Tico~colorchange:5", "Koura~0": "Koura~koura:0", "Koura~1": "Koura~koura:1",  # NokonokoLand's JetTurtle: becomeSlowType / becomeFastType (Koura BRK frame 0 / 1)
             "KeySwitchOwned": "KeySwitch", "TripodBossKillerGenerater": "TripodBossKillerCannon", "TripodBossUpperKillerCannon": "TripodBossKillerCannon", "TripodBossUnderKillerCannon": "TripodBossKillerCannon", "TripodBossBottomKillerCannon": "TripodBossKillerCannon", "ChildKameck": "Kameck", "BkDemo": "BossKameckBattleDemo", "ChildKuribo": "Kuribo", "ChildIceMeramera": "IceMeramera", "LuigiEvent": "LuigiNPC", "TicoDomeLecture": "Tico", "PStar": "PowerStar", "GStar": "GrandStar", "OtaKing": "OtaKing", "KoopaJr": "KoopaJr", "Tico": "Tico", "Plant": "PlantSeed", "DharmaSamboPartsHead": "DharmaSamboParts!SamboMatBody_v", "DharmaSamboPartsBody": "DharmaSamboParts!SamboMatFace_v,SamboMatEye_v,FlowerMat_v", "DinoPackunVs2": "DinoPackun2", "DinoPackunTailBallVs2": "DinoPackunTailBall^vs2", "DinoPackunEggShellVs2": "DinoPackunEggShell^vs2", "DinoPackunEggShellVs2#EggBroken": "DinoPackunEggShell^vs2#EggBroken", "DinoPackunEggShellBreakVs2": "DinoPackunEggShellBreak^vs2",
             # the Gateway intro (HeavensDoorGalaxy 1): RunawayRabbitCollect's children, DemoRabbit, the baby Lumas; the
             # rabbits' TrickRabbitBaby and the RunawayTico's TicoBaby are their EXTRA (by arg / cast id)
             "RunawayRabbit": "TrickRabbit", "DemoRabbit": "TrickRabbit", "RunawayTico": "Tico", "TicoBaby": "TicoBaby",
             "TicoAstro": "Tico",  # Tico::makeArchiveList: Tico (TicoBaby only for a TicoBaby row)
             "DemoKoopaJrShip": "KoopaJrShip",  # DemoKoopaJrShip::init: initModelManagerWithAnm KoopaJrShip
             "BenefitItemOneUp": "KinokoOneUp", "BenefitItemLifeUp": "KinokoLifeUp",  # also the run-time ones (KINOKO)
             "MorphBubble": "ItemBubble", **AIR}  # MorphItemObjNeo's container アイテム泡 (startBck Move)
# MiniatureGalaxy::initPartsModel's unknown model by its arg0 (1 MiniHatenaGalaxy, 2 MiniatureGalaxyUnknownKoopa with
# MiniKoopaGalaxy, else MiniatureGalaxyUnknown), baked at its two BRKs (appearUnknownModel: "<model>~0" Unknown,
# "<model>~1" New; frame 0: ponytail, the pulsing ones not animated), the select ring, the shadow, and (not for a Hatena
# one) the star number plate showing getPowerStarNumToOpenGalaxy: its digits' setTexMtx baked ("$<n>") at both BRKs,
# "MiniatureGalaxyStarNumber~<0 / 1>$<n>"
MINI_UNKNOWN = ("MiniatureGalaxyUnknown", "MiniHatenaGalaxy", "MiniatureGalaxyUnknownKoopa")
MODEL_ARC.update({f"{m}~{k}": f"{m}~{b}:0" for m in MINI_UNKNOWN for k, b in enumerate(("unknown", "new"))})
# their BRKs that loop (120 frames: a pulse up to frame 60 and back; MiniatureGalaxyUnknown's and the Koopa one's
# Unknown are one frame): "~<kind + 2 p>" baked at frame 30 p, p 1..2 (game.c dm_pulse picks the phase)
MINI_PULSE = {"MiniHatenaGalaxy": (0, 1), "MiniatureGalaxyUnknownKoopa": (1,)}
MODEL_ARC.update({f"{m}~{k + 2 * p}": f"{m}~{('unknown', 'new')[k]}:{30 * p}" for m, ks in MINI_PULSE.items() for k in ks
                  for p in (1, 2)})


def mini_extra(t, n=None):
    """A MiniatureGalaxy row's extra models by its type (arg0) and its galaxy's stars to open (n)."""
    m = MINI_UNKNOWN[t if t in (1, 2) else 0]
    plates = ()
    if t != 1 and n is not None:
        plates = tuple(f"MiniatureGalaxyStarNumber~{k}${n}" for k in range(6))  # (k > 1: the pulse's phases)
        MODEL_ARC.update({p: f"MiniatureGalaxyStarNumber${n}~{('unknown', 'new')[k & 1]}:{30 * (k >> 1)}"
                          for k, p in enumerate(plates)})
    pulse = tuple(f"{m}~{k + 2 * p}" for k in MINI_PULSE.get(m, ()) for p in (1, 2))
    return (f"{m}~0", f"{m}~1") + pulse + (("MiniKoopaGalaxy",) if t == 2 else ()) + ("MiniatureGalaxySelect", "MiniatureGalaxyShadow") + plates


# AstroCountDownPlate::setNumLeftStar's digits (game.c cdn_draw): "CdnPlate<R / G><O / T><d>", each the plate with
# only its ones (StarNumber01_v_x) or tens (StarNumber01_v_x(2)) material at digit d ("$": star_number digits), baked
# at its Red / Green BRK (setupStateWait)
CDN_PLATE = {f"CdnPlate{c}{w}{d}": f"AstroCountDownPlate${d if w == 'O' else 10 * d}!StarNumber01_v_x{'(2)' if w == 'O' else ''}~{b}:0"
             for c, b in (("R", "red"), ("G", "green")) for w in "OT" for d in range(10)}
MODEL_ARC.update(CDN_PLATE)


_OPEN_STARS = {}
def open_stars(fsp):
    """cGalaxyInfoTable's PowerStarNum by galaxy (MR::getPowerStarNumToOpenGalaxy)."""
    if fsp not in _OPEN_STARS:
        import lyt
        gi = lyt.dol_tables(fsp)[1]
        _OPEN_STARS[fsp] = dict(zip(B.bcsv_column(gi, "name"), B.bcsv_column(gi, "PowerStarNum")))
    return _OPEN_STARS[fsp]
SW_FIELDS = ("SW_APPEAR", "SW_A", "SW_B", "SW_DEAD", "SW_SLEEP")  # stage switch ids: < 1000 the zone's, else global
ROW_FIELDS = ("pos_x", "pos_y", "pos_z", "dir_x", "dir_y", "dir_z", "scale_x", "scale_y", "scale_z")
ROW = struct.Struct("<HHii9f8i5hh")
# sky archives whose star textures are projected from positions (spherical UVs instead, model_groups)
SKY_ARCS = ("VROrbit", "VRDarkSpace", "VRSandwichSun", "GalaxySky", "MilkyWaySky", "HalfGalaxySky", "PhantomSky",
            "KoopaVS1Sky", "KoopaVS2Sky", "StarrySky", "RockPlanetOrbitSky", "GreenPlanetOrbitSky", "CometNearOrbitSky")
SKY_TILES = 8
def sky_const(b, bl, mat, texs, base, over, name, coords=()):
    """A sky material coloured per vertex whose TEV is K + RAS x f(textures) (VROrbit's Space_Mat_v: K0 + CLR0 x (Galaxy
    + stars + GalaxyRiverK)) -> (K, RGB 0..255; f baked on texture `base`, RGBA uint8), else None. The GS cannot add a
    constant to T x V in one pass: K is drawn flat, f added over it times CLR0 (baked at the mean CLR0 with the
    vertices at CLR0 / mean, K went black where CLR0 fades: the dome's lower ring). `coords`: its layers' coordinates
    (tex.layers' passes, also drawn times CLR0), read at their levels in `over` and at 0.25: each must be RAS x X too, f
    never negative (AuroraSky's lerp(K1, TEX, RAS) is not)."""
    ov = over or {}
    m_ = ov.get(name, {})
    lv = m_.get("coord_val", {})
    out = []
    for cv in (lv, {**lv, **{c: 0.25 for c in coords}}):  # (at 0.25: an added white saturates)
        r0, rh, r1 = (tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, base,
                              {**ov, name: dict(m_, coord_val=cv, mat=[r, r, r, 1.0])})[..., :3] for r in (0.0, 0.5, 1.0))
        if (np.ptp(r0.reshape(-1, 3), 0).max() > 1 / 255 or np.abs(rh - (r0 + r1) / 2).max() > 2 / 255 or
                (r1 - r0).min() < -1 / 255):
            return None
        out.append((r0, r1))
    (r0, r1), (q0, _) = out
    if np.abs(q0 - r0).max() > 1 / 255:  # a layer adding where RAS is 0: not RAS x X
        return None
    f = np.ones(r1.shape[:-1] + (4,), np.float32)
    f[..., :3] = r1 - r0
    return tuple(int(c * 255 + 0.5) for c in r0.reshape(-1, 3)[0]), (np.clip(f, 0, 1) * 255 + 0.5).astype(np.uint8)


# VU1Air's table for a projected sky layer (VU1AirProj taken for its per-pixel s, t, q divide only): colour and alpha
# x 1 at every R (air_table's layout: 14 rows, the CLAMP floor, cull off)
AIR_FLAT = [1.0, 1.0, 1.0, 128.0] * 14 + [0.0, 13.0, 12.999, 255.0, 0.0, 1.0, 0.0, 0.0]
# GX's qMtx (J3DTexMtx::calcTexMtx, modes 8 / 9 / 11) on (X, Y, Z) of the effect matrix: s = (X + Z) / 2, t = (Z - Y) / 2
QMTX = np.array([[0.5, 0, 0.5], [0, -0.5, 0.5], [0, 0, 1]], np.float64)
SKY_FLAT = 24 / 255  # a sky texture whose texels span at most this (BlueSky, MeshNoise, DotNoise: 238..255) reads its mean
SKY_LIN = 4 / 255    # the most sky_passes' sum may miss the TEV by at its test levels


def sky_passes(b, bl, mat, texs, over, name, vcs):
    """A sky dome material whose TEV is linear in its textures, out = h(RAS) + sum_i g_i(RAS) x T_i (each texture on a
    coordinate of its own, read once, its factor any function of the rasterized colour: HalfGalaxySky's UniverseMat_v
    lerp(K0 x BlueSky, stars, RAS) + (1 - RAS) x HalfUniGalaxy, DesertSky's lerp(PREV, K1, SandStorm)) -> dict(h: per
    vertex RGB 0..255 or None (all 0), passes: [(coordinate, TEX1 index, RGBA uint8 texture as the TEV reads it, per
    vertex add factor x 255 or None, per vertex subtract factor or None)], hneg: h's negative part or None), else None.
    vcs: per vertex CLR0 (RGBA 0..255) or None. The GS draws h flat, then each texture times its factor added (Cs + Cd),
    then those subtracted (Cd - Cs) and -h where h < 0,
    each on its own coordinates (UVs, environment, the screen: ViewProjmap), which one bake on one texture's UVs cannot
    do (the old way: a projected texture on spherical UVs, the others at their means). A texture whose texels span at
    most SKY_FLAT reads its mean. Exact per vertex while only the last stage's clamp cuts (checked at every texture at 0 /
    1: SKY_LIN)."""
    m3 = bl[b"MAT3"]
    if tex.lit(b, m3, mat) or tex.material_blend(b, m3, mat)[0] != 0:
        return None
    coords = {}
    for c, x in tex.stage_coords(b, m3, mat):
        if x >= len(texs) or coords.get(c, x) != x or any(k != c and v == x for k, v in coords.items()):
            return None  # two textures on one coordinate or one on two (tev bakes one coordinate per texture)
        coords[c] = x
    if not coords:
        return None
    const, var = {}, []
    for c, x in coords.items():
        y = tex.texa(texs[x])[..., :3].reshape(-1, 3).astype(np.float64) / 255
        if np.ptp(y, 0).max() <= SKY_FLAT:
            const[c] = float(y.mean())
        else:
            var.append(c)
    key = lambda v: tuple(min(255, (x + 2) // 4 * 4) for x in v[:4]) if v is not None else None  # (255 kept)
    q = sorted({key(v) for v in vcs}) if vcs else [None]
    ras = {r: None if r is None else [x / 255 for x in r] for r in q}

    def ev(lv, r, base=None):
        o = dict(over or {})
        o[name] = dict(o.get(name, {}), coord_val={**const, **lv})
        if ras[r] is not None:
            o[name]["mat"] = ras[r]
        return tex.tev(b, m3, mat, bl.get(b"TEX1"), texs, base, o)

    # per RAS h and g by least squares over the textures at 0 / 1 (and all at 0.5), from the channels the TEV's clamps
    # leave alone (RockPlanetOrbitSky's GreenPlanetMat_v: C0 - 0.5 + lerp(K0, TEX, RAS), unclamped, then halved with
    # lerp(K1, RAS, TEX2) and clamped: h < 0 where RAS is white); the sum, clamped, must give every level's TEV
    def fit(var):
        lvs = [dict(zip(var, bits)) for bits in itertools.product((0.0, 1.0), repeat=len(var))] + [{c: 0.5 for c in var}]
        xm = np.array([[1.0] + [lv[c] for c in var] for lv in lvs])
        h, g = {}, {c: {} for c in var}
        for r in q:
            ys = np.array([ev(lv, r)[:3] for lv in lvs], np.float64)
            co = np.zeros((len(var) + 1, 3))
            for k in range(3):
                y = ys[:, k]
                free = y < 254.5 / 255
                for _ in range(6):  # the samples the clamps cut left out: 0 where the sum is below, 1 where it is above
                    if np.linalg.matrix_rank(xm[free]) <= len(var):
                        break
                    co[:, k] = np.linalg.lstsq(xm[free], y[free], rcond=None)[0]
                    pr = xm @ co[:, k]
                    f2 = ~((y < 0.5 / 255) & (pr < -0.5 / 255) | (y > 254.5 / 255) & (pr > 254.5 / 255))
                    if (f2 == free).all():
                        break
                    free = f2
                if np.linalg.matrix_rank(xm[free]) <= len(var):  # mostly clamped: its slope at a low level
                    co[0, k] = ys[0, k]
                    for i, c in enumerate(var):
                        co[i + 1, k] = (ev({**lvs[0], c: 0.125}, r)[k] - ys[0, k]) * 8
            if np.abs(ys - np.clip(xm @ co, 0, 1)).max() > SKY_LIN:
                return None
            h[r] = co[0]
            for i, c in enumerate(var):
                g[c][r] = co[i + 1]
        return h, g

    # a TEV not linear in its textures (products of textures on coordinates of their own, which the GS cannot multiply:
    # GreenPlanetOrbitSky's GreenPlanetMat_v lerp(lerp(T0, T2, T1), K, T3), VRSandwichSun's SunFaceMat_v lerp(C0,
    # 2 K T0, T1)): the fewest textures held at their mean colour, the smoothest on the screen first (texel spread x
    # the scale of their coordinates), the rest passes. ponytail: the held ones' pattern is lost (the masks' large
    # blotches, a sun face's slow layer); exact would need a second frame to multiply in
    def smooth(c):
        gn = tex.coord_gen(b, m3, mat, c)
        a = (np.array(tex.projmap(b, m3, mat, gn["slot"], True)) if gn and gn["proj"] is not None else
             np.array(gn["mtx"]) if gn and gn["mtx"] else np.eye(2, 3))
        return float(tex.texa(texs[coords[c]])[..., :3].std() / 255 * math.sqrt(abs(np.linalg.det(a[:, :2]))))
    const0, all_var = dict(const), var
    for held in [()] + sorted((s for n in range(1, len(all_var)) for s in itertools.combinations(all_var, n)),
                              key=lambda s: (len(s), sum(map(smooth, s)))):
        const = {**const0, **{c: tex.texa(texs[coords[c]]).reshape(-1, 4).mean(0) / 255 for c in held}}
        var = [c for c in all_var if c not in held]
        hg = fit(var)
        if hg:
            break
    else:
        return None
    h, g = hg
    clip = lambda x: tuple(int(min(2.0, max(0.0, v)) * 255 + 0.5) for v in x)
    used = lambda f: f if max(map(max, f)) > 2 else None
    passes = []
    for c in var:
        gs = np.array([g[c][r] for r in q])
        if np.abs(gs).max() < 2 / 255:
            continue
        # the texture as the TEV reads it (its colour, its alpha or one channel: the swap tables), told from the TEV
        # over its texels where the most of it shows below the clamps (per channel the RAS with the widest room)
        r0 = None
        if q[0] is not None:
            hs = np.array([h[r] for r in q])
            room = np.clip(np.maximum(hs, hs + gs), 0, 1) - np.clip(np.minimum(hs, hs + gs), 0, 1)
            best = [q[int(np.argmax(room[:, k]))] for k in range(3)]
            ras["ref"] = [ras[best[k]][k] for k in range(3)] + [ras[best[0]][3]]
            h["ref"] = np.array([h[best[k]][k] for k in range(3)])
            g[c]["ref"] = np.array([g[c][best[k]][k] for k in range(3)])
            r0 = "ref"
        out = ev({k: 0.0 for k in var if k != c}, r0, coords[c])[..., :3].astype(np.float64)
        ok = (out > 0.5 / 255) & (out < 254.5 / 255) & (np.abs(g[c][r0]) > 1 / 255)
        seen = (out - h[r0]) / np.where(np.abs(g[c][r0]) > 1 / 255, g[c][r0], 1)
        x = tex.texa(texs[coords[c]]).astype(np.float64) / 255
        cand = [x[..., :3]] + [np.repeat(x[..., k:k + 1], 3, -1) for k in (3, 0, 1, 2)]
        err = [np.abs(seen - y)[ok].mean() if ok.any() else 0.0 for y in cand]
        rgba = np.full(x.shape[:2] + (4,), 255, np.uint8)
        rgba[..., :3] = (cand[int(np.argmin(err))] * 255 + 0.5).astype(np.uint8)
        fac = [g[c][key(v)] for v in vcs] if vcs else [g[c][None]]
        passes.append((c, coords[c], rgba, used([clip(f) for f in fac]), used([clip(-f) for f in fac])))
    hs = [h[key(v)] for v in vcs] if vcs else [h[None]]
    return dict(h=used([clip(x) for x in hs]), hneg=used([clip(-x) for x in hs]), passes=passes)


SKY_TEXELS = 2 * 256 * 256  # an I4 sky texture's texels at most (PSMT4): the bytes of a 256 x 256 PSMT8


def sky_tex(rgba, src):
    """A sky_passes texture -> tex.to_ps2 dict. An I4 one (src fmt 0: 16 greys, the star fields) as PSMT4 with those 16
    levels (exact, no mips: the dome magnifies), halved on both sides to at most SKY_TEXELS (OrbitUniverseL's 1024 x
    512 at 512 x 256, its star points twice as fine as PSMT8's 256 x 256 in the same 64 KB); others tex.to_ps2's PSMT8."""
    if src["fmt"] != 0 or 2 in (src["wrap_s"], src["wrap_t"]):
        return tex.to_ps2(rgba, src["wrap_s"], src["wrap_t"], True)
    h, w = rgba.shape[:2]
    p2 = lambda n: 1 << max(0, round(math.log2(n)))  # (the GS's powers of two; UVs are normalised)
    tw, th = p2(w), p2(h)
    while tw * th > SKY_TEXELS:
        tw, th = max(1, tw // 2), max(1, th // 2)
    if (tw, th) != (w, h):
        rgba = np.asarray(Image.fromarray(np.ascontiguousarray(rgba)).resize((tw, th), Image.Resampling.LANCZOS))
    lv = np.clip(np.rint(rgba[..., 0] / 17.0), 0, 15).astype(np.uint8)
    pal = np.arange(16, dtype=np.uint32) * 17
    return dict(w=tw, h=th, psm=tex.PSMT4, clamp_s=0 if src["wrap_s"] else 1, clamp_t=0 if src["wrap_t"] else 1,
                alpha=0, pix=(lv[:, 0::2] | lv[:, 1::2] << 4).astype(np.uint8).tobytes() if tw > 1 else lv.tobytes(),
                clut=(pal | pal << 8 | pal << 16 | np.uint32(128) << 24).astype("<u4").tobytes(), u_scale=1.0,
                v_scale=1.0, mips=[])


# second models a class draws besides its own (FireBar.cpp: FireBarBall around the FireBarCore)
# extra models a class draws: a name of its own, or "#<BCK>": the class's archive with that animation's visibility
# ("<archive>#<BVA>": another archive with that BVA's last-frame visibility: the cracked egg shell)
# (FlipPanel: "?" at rest, "!" once flipped, the End face when its group is complete)
# KuriboChief / ExterminationChecker::initKeySwitch: their own KeySwitch (game.c okeys; KeySwitchOwned: the KeySwitch
# archive skinned for its Rotation, the placed KeySwitch rows untouched)
EXTRA = {"ConcreteBlock": ("ConcreteBlockBreak",),  # SimpleBreakableObj: its break ModelObj (game.c break_inst)
         "WaterfallCaveCover": ("WaterfallCaveCoverBreak",),  # MapObjActor::tryCreateBreakModel (statics.inc st_wcc)
         "Syati": ("PrizeRing",),  # Syati::initRings: its five PrizeRings (game.c syati.inc)
         "TeresaRacer": ("PStar",), "PenguinRacerLeader": ("PStar",), "PenguinCoach": ("PStar",), "LuigiNPC": ("PStar",), "LuigiEvent": ("PStar",), "TrickRabbit": ("PStar",), "TrickRabbitFreeRun": ("PStar",), "TrickRabbitFreeRunCollect": ("PStar",),  # TakeOutStar's mStarModel (game.c tos_*); RabbitStateCaught's mPowerStarModel (trick.inc)
         "WatchTowerRotateStep": ("WatchTowerRotateStepLift",),  # its four PartsModels (statics.inc st_wtower)
         "UFOKinokoUnderConstruction": ("UFOKinokoLandingAstro",), "LargeChain": ("LargeChainFixPoint",),  # LargeChain: its fixed points
         "TicoGalaxy": ("TicoFatGoodsStarPiece", "Tico~5"),  # TicoFat's goods; its TicoStarRing (Tico::initBase(5): ColorChange 5)  # its init: that model once isUFOKinokoUnderConstruction is over (statics.inc)
         "Polta": ("PoltaLeftArm", "PoltaRightArm", "PoltaBodyBreak", "PoltaArmBreak", "PoltaFormationRock", "PoltaGroundRock", "PoltaGroundRockBreak", "PoltaRock#Color:0", "PoltaRock#Color:1", "PoltaRock#Color:2", "BombTeresa"),  # PoltaRock::setColorWhite / Black / Yellow (Color BVA frame 0 / 1 / 2); BombTeresaHolder
         "SkeletalFishBaby": ("SnakeFish",), "ChildSkeletalFishBaby": ("SnakeFish",), "SkeletalFishBoss": ("SkeletalFishBossHeadA", "SkeletalFishGuard", "SkeletalFishBossBreak", "SkeletalFishBossScarFlash", "SkeletalFishBossLight"), "IceMerameraKing": ("IceManIce", "IceMerameraKingShock", "IceMerameraKingBreak"), "KoopaVs1": KOOPA_PARTS + ("KoopaBattleMapPlanet", "KoopaPlateDamage", "KoopaPlateCoin", "KoopaPlate"), "KoopaVs2": KOOPA_PARTS + ("KoopaBattleMapPlanetVs2", "KoopaPlateDamage", "KoopaPlateCoin", "KoopaPlate"), "KoopaVs3": KOOPA_PARTS + ("KoopaBattleMapPlanetVs3Lv1", "KoopaBattleMapPlanetVs3Lv2", "KoopaBattleMapPlanetVs3Lv3", "KoopaPlateDamage", "KoopaVS3HoleSunPlanet", "KoopaVS3HoleSunInsidePlanet", "KoopaRock", "KoopaRockBreak", "KoopaRollBall", "Peach", "KoopaJr", "KoopaJrShip"), "GhostPlayer": ("GhostMario", "GhostLuigi", "Koura"), "BegomanBabyLauncher": ("BegomanBaby",), "ElectricRailMoving": ("ElectricRailPoint",), "ElectricRail": ("ElectricRailPoint",), "NokonokoLand": ("Koura~0", "Koura~1"), "Penguin": ("Koura~0",), "PenguinStudent": ("KouraShine",), "Creeper": ("CreeperFlower", "CreeperLeaf"), "TripodBoss": ("TripodBossLow", "HomingKiller"), "Dodoryu": ("DodoryuHillA", "DodoryuHillB", "DodoryuHillC", "DodoryuLeadHill", "DodoryuRabbit"), "HoneyQueen": ("HoneyQueenWing",), "TicoFat": ("TicoFatGoodsStarPiece",), "TicoComet": ("TicoCometGoodsStar",), "TicoShop": ("TicoShopGoodsOneUp", "TicoShopGoodsLifeUp", "BenefitItemOneUp", "BenefitItemLifeUp"), "ShellfishYellowChip": ("YellowChip",), "BossKameck": ("BkDemo", "BossKameckFireBall", "Koura"), "BossKameck2": ("BkDemo", "BossKameckFireBall", "Koura", "BossKameckBarrier"), "FireBallBeamKameck": ("BossKameckFireBall",), "BreakableTrash": ("BreakableCageBreak",), "BreakableCage": ("BreakableCageBreak",), "BreakableCageRotate": ("BreakableCageBreak",), "BreakableCageL": ("BreakableCageBreak",), "KuriboChief": ("KeySwitchOwned",), "KeySwitch": ("KeySwitchOwned",), "Teresa": ("KeySwitchOwned",), "ExterminationKuriboKeySwitch": ("KeySwitchOwned",), "RunawayRabbit": ("TrickRabbitBaby",), "DemoRabbit": ("TrickRabbitBaby",), "RunawayTico": ("TicoBaby",),
         "Rosetta": ("LightDome", "DomeHalo"),  # RosettaDemoHeavensDoor1's parts (ライトドーム, ライト後光)
         "StarReturnDemoStarter": ("PStar", "GStar", "SpinTico", "MarioHair"), "GrandStarReturnDemoStarter": ("GStar",), "FireBar": ("FireBarBall",), "FlipPanel": ("#PanelA", "#PanelEnd"), "FlipPanelReverse": ("#PanelA", "#PanelEnd"),
         "IronCannonLauncher": ("KoopaJrShipCannonShell",),
         "DemoKoopaJrShip": ("KoopaJr",),  # createKoopaJrObj
         "KoopaJrShip": ("KoopaJrShipBreak", "KoopaJrShipPod", "KoopaJr", "KoopaJrShipCannonShell", "KoopaJrShipCannonMainShell", "HomingKiller"),  # KoopaJrShip::init's ModelObjs, KoopaJr, CannonShellHolders, HomingKillers
         "TakoHei": ("TakoHeiInk",),  # TakoHeiInkHolder (spurtTakoHeiInk)
         "PrologueDirector": ("DemoLetter", "DemoPeachCastleGate"),
         "BossStinkBug": ("BossStinkBugWing", "BossStinkBugBombLauncher", "BossStinkBugBomb", "BossStinkBugDemo"),
         "TombSpider": ("TombSpiderPlanet", "TombSpiderCocoon", "TombSpiderGland", "TombSpiderVitalSpot"),  # TombSpiderEnvironment (planet, cocoon), TombSpiderParts (glands, vital spots)  # its PartsModels, bombs, DemoPositionController  # createScenery, createMarioPosDummyModel
         "MorphItemNeoFire": ("MarioFireBall",), "AirBubbleGenerator": ("AirBubble",),
         "DharmaSambo": ("DharmaSamboPartsHead", "DharmaSamboPartsBody"),  # its DharmaSamboParts (game.c dharma.inc)
         "MarblePlanet": ("MarblePlanetCore", "MarblePlanetElectron", "MarblePlanetElectronShadow"),  # MarblePlanet::initCoreAndElectron (statics.inc st_mp_*)
         "DinoPackunVs2": ("DinoPackunTailBallVs2", "DinoPackunEggShellVs2", "DinoPackunEggShellVs2#EggBroken", "DinoPackunEggShellBreakVs2", "DinoPackunFireBall"),  # DinoPackun::initBall / initEggShell (getVsCount 2: startBtp Vs2), DinoPackunFireHolder (game.c dino2_*)
         "DinoPackun": ("DinoPackunTailBall", "DinoPackunEggShell", "DinoPackunEggShell#EggBroken", "DinoPackunEggShellBreak"), "OtaKing": ("CocoNut", "OtaKingFoot", "FireBall", "FireBubble", "OtaKingMagma", "OtaKingLongFoot", "OtaKingMagmaBloom"), "OtaRock": ("CocoNut", "FireBall"), "HammerHeadPackun": ("PackunLeaf",), "Plant": ("PlantTop", "PlantLeaf"), "CocoSambo": ("CocoSamboHead",), "Hanachan": ("HanachanHead", "HanachanBody", "HanachanBodyS"), "PackunPetit": ("PackunPetitHead",),
         "RockCreator": ("RockBreak",), "WanwanRolling": ("WanwanRollingBreak",), "Unizo": ("UnizoBreak",), "UnizoLand": ("UnizoLandBreak",), "CrystalCageMoving": ("Tico",), "UnizoLauncher": ("UnizoLand", "UnizoLandBreak"), "UnizoShoal": ("UnizoShoalBreak",),
         "StringSpider": ("StringSpiderString",), "SpiderCoin": ("SpaceCocoon",), "BegomanSpike": ("BegomanSpikeHead", "BegomanBrokenPiece"), "BegomanSpring": ("BegomanSpringHead",), "BegomanSpringHide": ("BegomanSpringHead", "BegomanBaby"), "BossBegoman": ("BossBegomanHead", "BegomanBaby", "BegomanSpike", "BegomanSpikeHead", "BegomanBrokenPiece"),  # its head (PartsModel), followers
         "WoodBox": ("#WoodBox", "WoodBoxBreak"), "HipDropRock": ("#BreakLevel", "HipDropRockBreak"), "KoopaStatue": ("#Break", "KoopaStatueBreak"), "CrystalCageS": ("#CrystalCageS", "CrystalCageSBreak"),
         "CrystalCageM": ("#CrystalCageM", "CrystalCageSBreak"), "CrystalCageL": ("#CrystalCageL:1", "#CrystalCageL", "CrystalCageLBreak"), "RingBeamer": ("JumpBeamerBeam",), "BallBeamer": ("JumpBeamerBeam",), "SubmarineVolcanoBigColumn": ("SubmarineVolcanoBigColumnBreak",), "Mogu": ("MoguStone", "MoguHole"), "Mogucchi": ("MogucchiHole", "MogucchiHillA", "MogucchiHillB", "MogucchiHillC"), "WaterPressure": ("WaterBullet",), "FirePressure": ("FireBullet",), "EyeBeamer": ("EyeBeamerBeam",), "BeamGoRoundPlanet": ("BeamGoRoundBeam",), "FishGroupA": ("FishA",), "FishGroupB": ("FishB",), "FishGroupC": ("FishC",), "FishGroupD": ("FishD",), "FishGroupE": ("FishE",), "FishGroupF": ("FishF",), "SeaGullGroup": ("SeaGull",), "SunakazeKun": ("SunakazeKunTrap",), "ChooChooTrain": ("ChooChooTrainBody",), "BigFan": ("BigFanWind",), "BigFanNoLeg": ("BigFanWind",), "BombHeiLauncher": ("BombHei",), "BombBird": ("BombBirdBomb",), "WaterBazooka": ("WaterBazookaCapsule", "MogucchiShooter", "WaterBazookaBreak", "WaterBullet"), "ElectricBazooka": ("WaterBazookaCapsule", "MogucchiShooter", "ElectricBazookaBreak", "ElectricBullet"), "BombLauncher": ("BombHei",), "JumpBeamer": ("JumpBeamerBeam", "JumpBeamerHead"), "JumpGuarder": ("JumpGuarderHead", "BegomanBaby")}
# MorphItemObjNeo::makeArchiveList: Mario's (and Luigi's: the packs serve both) model of the power-up, then the container by arg3 (0 ItemBubble, -1 CrystalBox + CrystalBoxBreak; none for BenefitItemInvincible).; IceMarioHandL / R, InvincibleMarioHandL / R (initHand: game.c hands)
EXTRA["CocoNut"] = EXTRA.get("CocoNut", ()) + ("Watermelon",)  # CocoNut::getModelName: Watermelon once StarPieceCounterStop is on (game.c coco_spawn)
EXTRA["MeteorStrike"] = EXTRA.get("MeteorStrike", ()) + ("MeteorStrikeBreak",)  # MeteorStrike::initModel: its broken model (game.c ms_move: a wreck)
EXTRA["MeteorCannon"] = EXTRA.get("MeteorCannon", ()) + ("MeteorCannonBreak",)
SKINNED_OBJ += ("MeteorCannonBreak",)  # its Break clip (MeteorStrikeBreak's is with Koopa's)
EXTRA["Fluff"] = EXTRA.get("Fluff", ()) + ("FluffLeaf",)  # Fluff::init: its leaf (わたげの葉, game.c draw_fluff_leaves)
SKINNED_OBJ += ("Fluff", "FluffLeaf")  # WaitAir / Fly / FlyWind / Spin1st-3rd; the leaf's Bloom / Wait / Spin
EXTRA["Pole"] = EXTRA.get("Pole", ()) + ("PoleNoStop",)  # Pole::init: PoleTopStopMat_v hidden unless arg0 (mDisableHandstand) (game.c)
MODEL_ARC["PoleNoStop"] = "Pole!PoleTopStopMat_v"
SKINNED_OBJ += ("Pole", "PoleSquare", "PoleNoStop")  # its PoleTop / PoleBottom joints set by hand (game.c pole_joints)
EXTRA["RainCloud"] = ("RainCloudCylinder",)  # RainCloud::makeArchiveList: its rain's cylinder (game.c rc_draw); RainCloudLow / RainCloudVolume not used
ANIM_ARC["KirairaRail"] = "Kiraira"  # Kiraira::init: initModelManagerWithAnm("Kiraira") for a KirairaRail too
EXTRA["Kiraira"] = ("KirairaChain", "KirairaFixPointTop", "KirairaFixPointBottom")  # KirairaChain: its SimpleJ3DModelDrawer and fix point ModelObjs (game.c kc_draw)
EXTRA["AstroCountDownPlate"] = tuple(CDN_PLATE)  # its digits (CDN_PLATE)
EXTRA["BlackHole"] = EXTRA["BlackHoleCube"] = ("BlackHoleRange",)  # BlackHole::initModel: its own model (game.c draw_bh_ranges); the row's model is the core
SKINNED_OBJ += ("RainCloud",)  # RainCloud.cpp: Wait / Appear / Disappear / OnBee, the Shadow joint, its Splash / Line10 / Line20 effects (game.c update_rainclouds)
MORPH_ARCS = {"MorphItemNeoHopper": ("HopperMario", "HopperLuigi"), "MorphItemNeoBee": ("BeeMarioWing", "BeeMario", "BeeLuigi"),
              "MorphItemNeoTeresa": ("TeresaMario", "TeresaLuigi"), "MorphItemNeoIce": ("IceMario", "IceLuigi", "IceMarioHandL", "IceMarioHandR"),
              "MorphItemNeoFire": (), "MorphItemNeoFoo": (), "BenefitItemInvincible": ("InvincibleMario", "InvincibleLuigi", "InvincibleMarioHandL", "InvincibleMarioHandR")}
# the player's power-up models: skinned, posed by Mario's own clips (the same 30 joints; game.c mode_draw)
MORPH_SKIN = ("BoneMario", "BoneLuigi", "HopperMario", "HopperLuigi", "BeeMario", "BeeLuigi", "IceMario", "IceLuigi", "InvincibleMario", "InvincibleLuigi",
              "IceMarioHandL", "IceMarioHandR", "InvincibleMarioHandL", "InvincibleMarioHandR")  # (initHand's, both players')
# the player's models (body, face, hands, power-up forms): MarioActor::updateLightDL (calcFogLighting, every frame) puts
# the area light's ambient back after their materials' (setDynamicDL: J3DModelX's draw calls it after the material's)
PLAYER_AMB = set(SKINNED) | set(MORPH_SKIN) | {"Luigi", "LuigiFace", "TeresaMario", "TeresaLuigi"}


# the mushroom a class makes at run time (createKinokoOneUp / createKinokoSuper / new BenefitItem*: game.c bitem_pop,
# bitem_rise); a WoodBox only with arg4 (WoodBox.cpp), a SimpleBreakableObj (KoopaStatue) only with arg3 1
KINOKO = {"Kanina": "BenefitItemOneUp", "Snakehead": "BenefitItemOneUp", "WoodBox": "BenefitItemOneUp", "KoopaStatue": "BenefitItemOneUp",
          "TreasureBoxKinokoOneUp": "BenefitItemOneUp", "TreasureBoxCrackedKinokoOneUp": "BenefitItemOneUp",
          "TreasureBoxKinokoLifeUp": "BenefitItemLifeUp", "TreasureBoxCrackedKinokoLifeUp": "BenefitItemLifeUp"}
# TreasureBoxCracked::initItem: the chip (initBlueChip / initYellowChip) or the AirBubble its box holds (game.c
# update_tbox_items / draw_tbox_items)
for _box, _item in (("TreasureBoxBlueChip", "BlueChip"), ("TreasureBoxYellowChip", "YellowChip"), ("TreasureBoxCrackedAirBubble", "AirBubble")):
    EXTRA[_box] = EXTRA.get(_box, ()) + (_item,)
# WaterLeakPipe::init: its IceStepNoSlip (a ModelObj on its Top joint, its own collision, Start / End clips: game.c
# update_leakpipes)
EXTRA["WaterLeakPipe"] = EXTRA.get("WaterLeakPipe", ()) + ("IceStepNoSlip",)
EXTRA.update({"TeresaMansionLightA": ("TeresaMansionGlaringLightA",), "TeresaMansionLightB": ("TeresaMansionGlaringLightB", "TeresaMansionGlaringLightBBloom"),
              "SandRiverLightA": ("SandRiverGlaringLightA",)})  # SwingLight::makeSubModels: its LightCylinder (statics.inc st_swlights_draw)
SKINNED_OBJ += ("IceStepNoSlip",)
SKINNED_OBJ += ("SandCapsulePressGround",)  # its MoveAway clip (DisappearDemo: game.c statics.inc st_scpress)
SKINNED_OBJ += ("Tsukidashikun",)  # its Sign clip and its face BVAs (game.c tsuki_bva)
SKINNED_OBJ += ("SnowMan",)  # SnowMan.cpp: MeltHead / MeltBody / DownHead / DownBody (game.c update_snowmen)


# DummyDisplayModel (cDummyDisplayModelInfoTable): what a CrystalCageS / M or a BreakableCage shows inside by its arg7,
# as static models at their mAnim's pose ("#=<BCK>"; game.c ddm_model). The coin (0) is the scene's own, a PowerStar
# (7) the event star's; Kinopio (1) at its arg6 ColorChange frame
DDM = {2: "DdmSpinDriver", 3: "DdmSuperSpinDriver", 4: "DdmStarPiece", 5: "DdmTico", 8: "DdmKinokoOneUp", 9: "DdmKuribo",
       10: "DdmBlueChip", 11: "DdmYellowChip", 12: "DdmStrayTico", 14: "DdmKinokoLifeUp"}
MODEL_ARC.update({"DdmSpinDriver": "SpinDriver", "DdmSuperSpinDriver": "SuperSpinDriver#=freeze",
                  "DdmStarPiece": "StarPieceDummy#=freeze", "DdmStarPieceR": "StarPieceDummy#=rotation", "DdmTico": "Tico", "DdmKinokoOneUp": "KinokoOneUp",
                  "DdmKuribo": "Kuribo", "DdmBlueChip": "BlueChip", "DdmYellowChip": "YellowChip", "DdmStrayTico": "StrayTico",
                  "DdmKinokoLifeUp": "KinokoLifeUp",
                  **{f"DdmKinopio~{k}": f"Kinopio~colorchange:{k}#=freeze" for k in range(5)}})


def ddm_arcs(o):
    """The DummyDisplayModel of a cage row (DDM), () none."""
    if o["name"] not in ("CrystalCageS", "CrystalCageM", "BreakableCage", "BreakableCageRotate", "BreakableCageL"):
        return ()
    k = s32(o["args"][7])
    if k == 1:
        return (f"DdmKinopio~{min(max(s32(o['args'][6]), 0), 4)}",)
    if k == 4 and o["name"][0] == "B":  # BreakableCage::initModel: startBck(mItemModel, Rotation)
        return ("DdmStarPieceR",)
    return (DDM[k],) if k in DDM else ()


# NPCData.arc KinopioItem.bcsv by mGoodsIndex (arg7): (goods, joint) x 2 (NPCActor::equipment: createNPCGoods)
KINOPIO_ITEM = ((("KinopioGoodsRucksack", "body"), ("KinopioGoodsLight", "head")), (("KinopioGoodsSnorkel", "head"),),
                (("KinopioGoodsPickel", "ArmL"),), (("KinopioGoodsMailBag", "body"),), (("KinopioGoodsWeapon", "body"),),
                (("KinopioGoodsGlasses", "head"),), (("KinopioGoodsStarPiece", "ArmL"),))


def kinopio_goods(o):
    """A Kinopio / KinopioAstro row's goods (Kinopio::init equipment(getNPCItemData(arg7)); the messenger KinopioAstro,
    arg1 2, item 3 as well)."""
    if o["name"] not in ("Kinopio", "KinopioAstro"):
        return ()
    g = s32(o["args"][7])
    out = [m for m, _ in KINOPIO_ITEM[g]] if 0 <= g < len(KINOPIO_ITEM) else []
    if o["name"] == "KinopioAstro" and s32(o["args"][1]) == 2 and g != 3:
        out += [m for m, _ in KINOPIO_ITEM[3]]
    return tuple(out)


def morph_arcs(o):
    """The extra models a placed MorphItemObjNeo / BenefitItemInvincible row loads (makeArchiveList), or its KINOKO;
    a cage's DummyDisplayModel (ddm_arcs)."""
    if ddm_arcs(o):
        return ddm_arcs(o)
    if o["name"] in KINOKO:
        a = [s32(v) for v in o["args"]]
        return () if o["name"] == "WoodBox" and a[4] in (0, -1) or o["name"] == "KoopaStatue" and a[3] != 1 else (KINOKO[o["name"]],)
    if o["name"] == "Kinopio" and s32(o["args"][2]) == 8:  # mIsSpawnPowerStarMode: its TakeOutStar's star model (game.c kinopio_nerve)
        return ("PStar",) + kinopio_goods(o)
    if kinopio_goods(o):
        return kinopio_goods(o)
    if o["name"] == "Caretaker" and s32(o["args"][0]) not in (-1, 1):  # the tidy-up mission's TakeOutStar (game.c care_takeout)
        return ("PStar",)
    if o["name"] not in MORPH_ARCS:
        return ()
    a3 = s32(o["args"][3])
    box = () if o["name"] == "BenefitItemInvincible" else ("MorphBubble",) if a3 == 0 else ("CrystalBox", "CrystalBoxBreak") if a3 == -1 else ()
    return MORPH_ARCS[o["name"]] + box


# model-less classes the engine runs (stage switch logic): kept in OBJS like the classes with a model
# power stars an event brings out (Petari PowerStarEventKeeper): ScenarioData AppearPowerStarObj names each star's
# declarer by its ObjNameTable name. The classes the engine runs, with the arg giving an explicit star id (None: the
# one their name finds); BreakableCage* only with a power star inside (arg7 7). The star's arg7 gets the declarer's
# OBJS index (-2: a hundred coins), the engine keeps it hidden until then (star_wait)
STAR_DECLARERS = {"FlipPanelObserver": 7, "CrystalCageL": 0, "BreakableCage": None, "BreakableCageRotate": None,
                  "BreakableCageL": None}
COIN100 = "１００枚コイン"
JOINT_KCL_ONLY = {"HoneyQueen", "SandUpDownTriRock", "SeaBottomTriplePropeller", "SnowMan", "ScrewSwitch", "ScrewSwitchReverse", "ValveSwitch"}  # every collision on a joint by index (KCL_PARTS: "<class>#<n>.<k>"), none at the model
KCL_JOINT = {"BallBeamer": "Head", "JumpStand": "JumpStandJoint03"}  # collision at that joint's (bind pose) place
# drawn and collided at the last frame of a BCK, the named KCLs added at their joint (PhantomShipBridge.cpp:
# setStateMoveA, the bridge down without SW_A; createCollisionPartsFromLiveActor "Move" on joint Move).
# ponytail: the end pose for good (no MoveA / MoveB playing on the switches); PhantomShipBridge itself moves (KCL_PARTS)
# AstroMapObjFunction::getModelName: these classes take their model from a table by arg0 (the dome, 1-6)
ASTRO_MODELS = {
    "AstroDome": ("AstroDomeObservatory", "AstroDomeWell", "AstroDomeKitchen", "AstroDomeBedRoom", "AstroDomeMachine",
                  "AstroDomeTower"),
    "AstroDomeSky": ("AstroDomeSkyA", "AstroDomeSkyB", "AstroDomeSkyC", "AstroDomeSkyA", "AstroDomeSkyB", "AstroDomeSkyC"),
    "AstroDomeEntrance": ("AstroDomeEntranceObservatory", "AstroDomeEntranceWell", "AstroDomeEntranceKitchen",
                          "AstroDomeEntranceBedRoom", "AstroDomeEntranceMachine", "AstroDomeEntranceTower"),
    "AstroStarPlate": ("AstroStarPlateObservatory", "AstroStarPlateWell", "AstroStarPlateKitchen", "AstroStarPlateBedRoom",
                       "AstroStarPlateMachine", "AstroStarPlateTower")}
POSE = {}  # (NutShipFleetBridge was one: it moves now, a PhantomShipBridge in game.c update_bridges)
SKINNED_OBJ += ("NutShipFleetBridge",)  # PhantomShipBridge.cpp with mIsNutShipBridge: MoveA on its SW_A
# collisions on a joint of a skinned model (createCollisionPartsFromLiveActor with getJointMtx): KCL "<class>#<joint>"
# in that joint's space, the engine moves it with the joint (PhantomShipBridge.cpp: "Move" on joint Move)
KCL_PARTS = {"SnowMan": {"headcol.kcl": "Head", "bodycol.kcl": "Body"},  # SnowMan::init: HeadCol / BodyCol on their joints (game.c update_snowmen)
             "MarblePlanet": {"watermelon.kcl": "WaterMelon"},  # MarblePlanet's WaterMelon collision (createCollisionPartsFromLiveActor), on once the core breaks
             "PhantomShipBridge": {"move.kcl": "Move"}, "NutShipFleetBridge": {"move.kcl": "Move"}, "SkeletalFishBoss": dict([(f"backbone{i:02}.kcl", f"BackBone{i:02}") for i in range(1, 12)] + [("backfin.kcl", "BackFin"), ("leftfinjoint.kcl", "LeftFinJoint"), ("rightfinjoint.kcl", "RightFinJoint")]),  # SkeletalFishBoss::initCollision (sColInfo)
             "SkeletalFishBossHeadA": {"head.kcl": "Head", "jow.kcl": "Jow"},  # SkeletalFishBossHead: Head / Jow on their joints
             "DarknessRoomDoorA": {"open.kcl": "Open"},
             "TeresaMansionDoorA": {"open.kcl": "Open"}, "TeresaMansionDoorB": {"open.kcl": "Open"},
             "TeresaMansionEntranceDoor": {"open.kcl": "Open"},
             # AstroMapObj (AstroDomeEntrance, AstroLibrary): createCollisionPartsFromLiveActor Close (the model's own
             # here: the archive's first) and Open, swapped once the door is open (game.c door_place, tdoor 4); "#Op":
             # "AstroDomeEntranceObservatory#Open" is over name32's 31 characters
             **{n: {"open.kcl": "Op"} for n in ("AstroDomeEntranceObservatory", "AstroDomeEntranceWell",
                                                  "AstroDomeEntranceKitchen", "AstroDomeEntranceBedRoom",
                                                  "AstroDomeEntranceMachine", "AstroDomeEntranceTower", "AstroLibrary")},
             "DesertLandDownSwitch": {"move.kcl": "Move"}, "DesertLandUpSwitch": {"move.kcl": "Move"},  # TypicalDoor's Open collision too
             "ShellfishCoin": {"low.kcl": "Static"}, "ShellfishYellowChip": {"low.kcl": "Static"},  # Shellfish's Low (createCollisionPartsFromLiveActor): a still part
             "BossStinkBug": {"bodyground.kcl": "Ground", "bodyhipdrop.kcl": "HipDrop"},
             "HatchWaterPlanet": {"hatchwaterplanetafter.kcl": "After"},  # createCollisionPartsFromLiveActor After (invalid until Open's end: st_hatch)
             "StinkBugParent": {"switch.kcl": "Switch"},
             "WaterBazooka": {"cannon1.kcl": "Cannon1"}, "ElectricBazooka": {"cannon1.kcl": "Cannon1"},  # initCollisionParts Cannon1 on its joint (AllRoot: its own, at the base)  # createCollisionPartsFromLiveActor Switch (its own: SwitchChildJ)  # initCollision: BodyGround, BodyHipDrop (Body is its own)
             "SandUpDownTriRock": {"move00.kcl": "Move00", "move01.kcl": "Move01", "move02.kcl": "Move02"},  # init: Move0<i> on its joint
             # SeaBottomTriplePropeller::init: PropellerCap its own collision (on the root), Propeller on each of three joints
             "SeaBottomTriplePropeller": {"propellercap.kcl": "SeaBottomTriplePropeller", "propeller.kcl": ("Propeller1", "Propeller2", "Propeller3")},
             # HoneyQueen::init: its ten createCollisionPartsFromLiveActor on their joints (JOINT_KCL_ONLY)
             "HoneyQueen": {"center.kcl": "Center", "centerfur.kcl": "Center", "face.kcl": "Face", "larm01.kcl": "LArm01",
                            "larm02.kcl": "LArm02", "lfoot001.kcl": "LFoot001", "rarm01.kcl": "RArm01",
                            "rarm02.kcl": "RArm02", "rfoot001.kcl": "RFoot001", "tactile.kcl": "Tactile"},
             # BeamGoRoundPlanet::init: createCollisionPartsFromLiveActor "Move" on joints move1 and move2 (JOINT_KCL_INDEXED)
             "BeamGoRoundPlanet": {"move.kcl": ("move1", "move2")},
             # ScrewSwitch::init: ScrewCol on its Screw joint, ScrewReceiveCol on ScrewReceive; ScrewSwitchReverse: ScrewReverseCol
             # on Screw; ValveSwitch: ValveCol on Valve (initCollisionParts / createCollisionPartsFromLiveActor, getJointMtx)
             "ScrewSwitch": {"screwcol.kcl": "Screw", "screwreceivecol.kcl": "ScrewReceive"},
             "ScrewSwitchReverse": {"screwreversecol.kcl": "Screw"}, "ValveSwitch": {"valvecol.kcl": "Valve"},
             # BumpAppearPlanet::init: createCollisionPartsFromLiveActor BumpAppearPlanetB / C on the joints of those names
             "BumpAppearPlanet": {"bumpappearplanetb.kcl": ("BumpAppearPlanetB",), "bumpappearplanetc.kcl": ("BumpAppearPlanetC",)}}
KCL_MAIN = {"HatchWaterPlanet": "hatchwaterplanetbefore.kcl"}  # initCollisionParts on another than <archive>.kcl
JOINT_KCL_INDEXED = {"BeamGoRoundPlanet", "BumpAppearPlanet"}  # its joint parts named by index as JOINT_KCL_ONLY's, its own collision kept (MapObjActor::initialize)
# the joint a MapObjActor's own collision follows (SKIN pad 1: game.c Inst.kmove), "Move" unless named here
COLL_JOINT = {"Shellfish": "Lid"}  # initCollisionPartsAutoEqualScaleOne "Hi" on getJointMtx(Lid)
HOME_POS = "\u5408\u4f53\u30d6\u30ed\u30c3\u30af\u6545\u90f7\u70b9"  # 合体ブロック故郷点: AssemblyBlock's home (Petari sReturnPosName)
# Flag.cpp: the cloth's texture alone (loadTexFromArc(mObjName): <name>.arc's <name>.bti), a model with one empty group
# whose texture game.c's statics.inc (Flag) draws the cloth with
TEX_ONLY = ("Flag", "FlagKoopaA", "FlagKoopaB", "FlagRaceA", "FlagKoopaCastle", "FlagPeachCastleA", "FlagPeachCastleB",
            "FlagPeachCastleC", "FlagSurfing", "FlagTamakoro",
            "TrampleStar",  # TrampleStar::init: TrampleStar.arc's TrampleStar.bti (game.c trample_star.inc)
            "SwingRope")  # SwingRopeGroup: SwingRope.arc's SwingRope.bti (game.c swing_rope.inc)
DUMMY_TEX = ("MapDummy",)  # AstroMapBoard: GalaxyMapController::capture's picture (TEXT pad0 1: render_target_capture)
LOGIC = ("UnizoLauncher", "SoundEmitterCube", "SoundEmitterSphere", "QuakeEffectAreaCube", "PlayerSeCube", "PlayerSeSphere", "PlayerSeCylinder", "MercatorCube", "MirrorAreaCube", "SnowFloor", "SnowplowSwitch", "FallOutFieldDraw", "ClipFieldSwitch", "RaceRail", "NPCSupportRail", "BallRail", "SphereRailDash", "FluffWind", "Fountain", "SpringJetWater", "FallingSmallRock", "SubmarineSteam", "SubmarineVolcano", "TimerSwitch", "SkeletalFishBossRail", "SkeletalFishBaby", "ChildSkeletalFishBaby", "ExterminationSkeletalFishBaby", "KoopaSwitchKeeper", "KoopaPowerUpSwitch", "KoopaViewSwitchKeeper", "KoopaRestarterVs3", "BossKameckMoveRail", "TripodBossBaseJointPosition", "TripodBossStepPoint", "TripodBossStepStartArea", "SwitchSynchronizerReverse", "GroupSwitchWatcher", "CollisionBlocker", "FlipPanelObserver",
         "ForbidTriangleJumpCube", "HeavySteeringCube", "DashChargeCylinder", "ForbidJumpCube",  # Mario::updateCubeCode
         "YellowChipGroup", "BlueChipGroup", "SwitchCube", "SwitchSphere", "SwitchCylinder", "CameraRepulsiveCylinder", "CameraRepulsiveSphere", "DeathCube", "DeathSphere",
         "DeathCylinder", "AreaMoveSphere", "RestartCube", "StarPieceSpot", "WaterCube", "WaterSphere", "WaterCylinder",
         "ChangeBgmCube", "BgmProhibitArea", "AudioEffectCube", "AudioEffectSphere", "AudioEffectCylinder", "AstroChangeStageCube", "MovieStarter", "RunawayRabbitCollect", "TrickRabbitFreeRunCollect", "PhantomTorch", "PhantomBonfire", "Hanachan",
         "PlaneCollisionCube", "BeeWallShortDistAreaCube", "GlaringLightAreaCylinder", "DarkMatterCylinder",
         "ExtraWallCheckArea", "ExtraWallCheckCylinder",  # Mario's wall shade (game.c wall_shade_calc)
         "HazeCube",  # HeatHazeDirector (game.c haze_update)
         "CollisionArea",  # (game.c update_collision_areas)
         "ViewGroupCtrlCube",  # ViewGroupCtrl (game.c vg_update)
         # Mario's areas (MR::getAreaObj: game.c area_obj / foo_sphere)
         "CelestrialSphere", "TowerModeCylinder", "NonSleepCube", "EffectCylinder", "SmokeEffectColorAreaCube",
         "MessageAreaCube", "MessageAreaCylinder", "PullBackCylinder", "PullBackCube", "PlaneModeCube", "PlaneCircularModeCube",
         "RasterScrollCube", "DarkMatterCube", "ForbidWaterSearchCube",  # doDarkDamage; MarioSwim::checkUnderWaterFull (#575)
         "PrologueDirector", "PurpleCoinStarter", "ExterminationKuriboKeySwitch", "AstroOverlookObj", "AstroOverlookAreaCylinder", "CoinBox", "GhostPlayer",
         "BigBubbleMoveLimitterPlane", "BigBubbleMoveLimitterCylinder", "DodoryuClosedCylinder")  # BigBubbleMoveLimitter (game.c bgb_limit_pos)  # areas (areaobjinfo) travel as OBJS rows too
LOGIC += ("SoundEmitter",)  # SoundEmitter.cpp: the soundinfo rows (game.c update_sound_emitters)


def col(b, field, n, default=0):
    v = B.bcsv_column(b, field)
    return v if len(v) == n else [default] * n


def float_column(b, field):
    """BCSV float (type 2) column: bcsv_column only decodes int/string types, so read floats here (same header
    layout, JMapInfo.hpp:6-31)."""
    if len(b) < 16:
        return []
    n, nf, data, esize = struct.unpack_from(">4I", b, 0)
    want = B.jmap_hash(field)
    for i in range(nf):
        fh, mask, foff, shift, ftype = struct.unpack_from(">IIHBB", b, 16 + i * 12)
        if fh == want:
            if ftype != 2:
                return []
            return [struct.unpack_from(">f", b, data + e * esize + foff)[0] for e in range(n)]
    return []


def int_or(b, field, n, default):
    v = B.bcsv_column(b, field)
    v = [x - 2**32 if isinstance(x, int) and x >= 2**31 else x for x in v]
    return v if len(v) == n else [default] * n


def rows(b):
    names = B.bcsv_column(b, "name")
    n = len(names)
    if not n:
        return []
    fl = {f: (float_column(b, f) or [0.0] * n) for f in ROW_FIELDS}
    args = [col(b, f"Obj_arg{i}", n, -1) for i in range(8)]
    lid = col(b, "l_id", n, -1)
    path = [v - 0x10000 if 0x8000 <= v < 0x10000 else v for v in col(b, "CommonPath_ID", n, -1)]  # SHORT, unsigned in bcsv_column
    sw = {f: int_or(b, f, n, -1) for f in SW_FIELDS}
    group = int_or(b, "GroupId", n, -1)
    camset = int_or(b, "CameraSetId", n, -1)
    mid = int_or(b, "MessageId", n, -1)
    demo, cast = int_or(b, "DemoGroupId", n, -1), int_or(b, "CastId", n, -1)  # DemoDirector::registerDemoCast
    oid = int_or(b, "Obj_ID", n, -1)  # JMapLinkInfo::setLinkInfo: the objinfo l_id it follows (BaseMatrixFollower)
    fids = [int_or(b, f, n, -1) for f in ("MapParts_ID", "Obj_ID", "ChildObjId")]  # setLinkInfo's sFollowInfoTagName
    vgroup = int_or(b, "ViewGroupId", n, -1)  # MR::getJMapInfoViewGroupID (ViewGroupCtrl; a SHORT: 0xFFFF none)
    out = []
    for i in range(n):
        out.append(dict(name=names[i], l_id=lid[i], path=path[i], camset=camset[i], pos=[fl[f][i] for f in ROW_FIELDS[:3]],
                        rot=[fl[f][i] for f in ROW_FIELDS[3:6]], scale=[fl[f][i] or 1.0 for f in ROW_FIELDS[6:]],
                        args=[a[i] for a in args], range=(float_column(b, "Range") or [-1.0] * n)[i],
                        distant=(float_column(b, "Distant") or [None] * n)[i],
                        priority=int_or(b, "Priority", n, 0)[i], inverse=int_or(b, "Inverse", n, 0)[i],
                        gtype=(B.bcsv_column(b, "Gravity_type") or ["Normal"] * n)[i],
                        sw=[sw[f][i] for f in SW_FIELDS], group=group[i], mid=mid[i], demo=demo[i], cast=cast[i], oid=oid[i],
                        fid=next(((t, v[i]) for t, v in enumerate(fids) if 0 <= v[i] < 0x8000), None),
                        vgroup=vgroup[i] if 0 <= vgroup[i] < 0x4000 else -1,
                        cls=names[i]))
    return out


# FloaterFloatingForce / MapPartsFloatingForce hosts (LavaFloater, OceanWaveFloater, PhantomShipBoxFloater, SimpleFloaterObj: statics.inc st_float): their
# MoveConditionType whole in arg 3 (map_parts), which those classes do not read
FLOATERS = {"LavaHomeFloaterB", "LavaFloatingStepA", "LavaFloatingStepB", "LavaFloatingStepC", "LavaFloatingStepD",
            "FloaterOtakingFloaterA", "IceVolcanoFloaterA", "IceVolcanoFloaterB", "OceanPierFloaterA", "OceanHexagonFloater",
            "PhantomShipBoxFloaterA", "PhantomShipBoxFloaterB", "PhantomShipBoxFloaterC", "IceMountainFloaterA"}


def map_parts(b, rs):
    """mappartsinfo rows: Obj_arg0-3 as usual, the MapPartsRotator columns in args 4-7: RotateSpeed, RotateAngle,
    RotateAxis, then bit 30 (a map part) | RotateType (bits 0-3, default 1) | RotateAccelType << 4 | MoveConditionType
    << 8 | RotateStopTime << 12 | SignMotionType << 26 (unset: Petari's defaults, 0 but the type). A seesaw's
    RotateAccelType is its inertia (100-2000, over the four bits): written whole to arg 3, which those classes do
    not read."""
    n = len(rs)
    seesaws = {"PhantomShipHandle", "LavaHomeSeesaw", "KoopaShipSeesawStep", "IceVolcanoBalanceStepA", "IceVolcanoBalanceStepB",
               "IceMountainSeesawSlipA", "IceMountainSeesawSlipB", "IceMountainSeesawSlipC", "IceMountainSeesawSlipD",
               "IceMountainSeesawNoSlipA", "SeesawMoveNutB"}  # MapPartsSeesaw1AxisRotator / 2AxisRotator / LavaHomeSeesawRotator hosts
    col = {f: int_or(b, f, n, -1) for f in ("RotateSpeed", "RotateAngle", "RotateAxis", "RotateType", "RotateAccelType",
                                           "MoveConditionType", "RotateStopTime", "SignMotionType")}
    for i, r in enumerate(rs):
        g = lambda f, d: col[f][i] if col[f][i] >= 0 else d
        r["args"][4:8] = [col["RotateSpeed"][i], col["RotateAngle"][i], col["RotateAxis"][i],
                          1 << 30 | g("RotateType", 1) & 15 | (g("RotateAccelType", 0) & 15) << 4 |
                          (g("MoveConditionType", 0) & 15) << 8 | min(g("RotateStopTime", 0), 0x3FFF) << 12 |
                          (g("SignMotionType", 0) & 7) << 26]
        if r["name"] in seesaws:
            r["args"][3] = col["RotateAccelType"][i]
        if r["name"] in FLOATERS:  # FloaterFloatingForce::init: mMoveConditionType is its depth (50 .. 2000)
            r["args"][3] = col["MoveConditionType"][i]
    return rs


def rail_arg5(a5, a7, init):
    """A rail's point_arg5 words with MapPartsRailMover's point_arg7 (1: point_arg0 is the time to the next point)
    and path_arg4 (RailInitPosType) folded in (the PATH chunk's header); untouched where neither is set."""
    out = list(a5)
    for i, v in enumerate(out):
        bits = (1 << 30 if a7[i] == 1 else 0) | ((init + 1) << 28 if i == 0 and 0 <= init <= 2 else 0)
        if bits:
            out[i] = (max(v, 0) & 0xFFFF) | bits
    return out


def stage_files(path):
    return {p.lower(): d for p, d in B.rarc_files(path.read_bytes(), paths=True)}


TALK_NAME = {"Syati": "SyatiRing", "TalkSyati": "SyatiRing", "TamakoroTutorial": "SignBoard", "KinopioAstro": "Kinopio", "KoopaJrShip": "KoopaJr", "DemoKoopaJrShip": "KoopaJr", "Dodoryu": "DodoryuRabbit", "TrickRabbitFreeRunChild": "SnowRabbit", "TrickRabbitFreeRunCollect": "SnowRabbitCollect"}  # (KoopaJr: NPCActorCaps "KoopaJr" on its owner's placement)  # createTalkCtrl's message name where it is not the class's


def scene(fs, galaxy, scenario):
    fs = Path(fs)
    st = fs / "StageData"
    cache = {}
    sd = {n.lower(): d for n, d in B.rarc_files((st / galaxy / f"{galaxy}Scenario.arc").read_bytes())}["scenariodata.bcsv"]
    up = {}
    act = B.active_stages(galaxy, B.scenario_masks(sd, galaxy)[scenario],
                          lambda s: B.arc_layers(st / f"{s}.arc", cache)["layers"] if (st / f"{s}.arc").exists() else {}, up)
    zones, objs, starts, paths = [dict(name=galaxy, pos=[0, 0, 0], rot=[0, 0, 0])], [], [], []
    cubes, bcams = [], []  # camera areas (cameracubeinfo rows) and each stage's cameraparam.bcam
    zone_id = {galaxy: 0}
    homes = {}  # (zone, Obj_ID) -> the GeneralPos HOME_POS linked to that objinfo row
    demos, gpos = [], []  # DemoGroup / DemoSubGroup rows (demoobjinfo); every GeneralPos (MR::findNamePos)
    order = [galaxy] + [s for s in act if s != galaxy]
    for s in order:
        files = stage_files(st / f"{s}.arc")
        root = next(iter(files)).split("/")[0]
        for layer in act[s]:
            for z in rows(files.get(f"{root}/jmp/placement/{layer}/stageobjinfo", b"")):
                if z["name"] in act and z["name"] not in zone_id:
                    zone_id[z["name"]] = len(zones)
                    zones.append(dict(name=z["name"], pos=z["pos"], rot=z["rot"]))
        zid = zone_id.get(s, 0)
        for layer in act[s]:
            for f in ("objinfo", "planetobjinfo", "areaobjinfo", "soundinfo"):  # soundinfo: the SoundEmitter rows (LOGIC)
                for k, r in enumerate(rows(files.get(f"{root}/jmp/placement/{layer}/{f}", b""))):
                    objs.append(dict(r, zone=zid, planet=f == "planetobjinfo", area=f == "areaobjinfo", info=1 if f == "objinfo" else -1,
                                     src=(s, "placement", layer, f, k)))  # its jmp row (placeorder.py's key)
            for r in rows(files.get(f"{root}/jmp/childobj/{layer}/childobjinfo", b"")):
                objs.append(dict(r, zone=zid, info=2))  # info: JMapLinkInfo's sInfoNameTable index (a follow target's)
            mp = files.get(f"{root}/jmp/mapparts/{layer}/mappartsinfo", b"")
            for k, r in enumerate(map_parts(mp, rows(mp))):
                objs.append(dict(r, zone=zid, info=0, src=(s, "mapparts", layer, "mappartsinfo", k)))
            gp = files.get(f"{root}/jmp/generalpos/{layer}/generalposinfo", b"")
            for r, pn, oid in zip(rows(gp), B.bcsv_column(gp, "PosName"), int_or(gp, "Obj_ID", len(B.bcsv_column(gp, "name")), -1)):
                if pn == HOME_POS and oid >= 0:
                    homes[(zid, oid)] = dict(zone=zid, pos=r["pos"], rot=r["rot"])
                gpos.append(dict(zone=zid, name=pn, pos=list(r["pos"]), rot=list(r["rot"])))
            db = files.get(f"{root}/jmp/placement/{layer}/demoobjinfo", b"")
            for r, dn, ts in zip(rows(db), B.bcsv_column(db, "DemoName"), B.bcsv_column(db, "TimeSheetName")):
                demos.append(dict(r, zone=zid, demo_name=dn, sheet=ts))
            sb = files.get(f"{root}/jmp/start/{layer}/startinfo", b"")
            ns = len(B.bcsv_column(sb, "name"))
            for r, no, cid in zip(rows(sb), int_or(sb, "MarioNo", ns, 0), int_or(sb, "Camera_id", ns, -1)):
                starts.append(dict(r, zone=zid, args=[no, cid] + r["args"][2:]))  # arg0: MarioNo (RestartCube arg0), arg1: Camera_id
            cb = files.get(f"{root}/jmp/placement/{layer}/cameracubeinfo", b"")
            ncb = len(B.bcsv_column(cb, "name"))
            valid, sw_a, sw_b = B.bcsv_column(cb, "Validity"), int_or(cb, "SW_A", ncb, -1), int_or(cb, "SW_B", ncb, -1)
            for i, r in enumerate(rows(cb)):
                cubes.append(dict(r, zone=zid, invalid=i < len(valid) and valid[i] == "Invalid", sw_a=sw_a[i], sw_b=sw_b[i]))
        bcams.append((zid, files.get(f"{root}/camera/cameraparam.bcam", b"")))
        info = files.get(f"{root}/jmp/path/commonpathinfo", b"")
        ids, closed = col(info, "l_id", len(B.bcsv_column(info, "name")), -1), B.bcsv_column(info, "closed")
        usage = B.bcsv_column(info, "usage")
        for i, pid in enumerate(ids):
            pts = files.get(f"{root}/jmp/path/commonpathpointinfo.{i}", b"")
            p0, p1, p2 = ([float_column(pts, f"pnt{k}_{a}") for a in "xyz"] for k in range(3))
            npt = len(p0[0])
            paths.append(dict(zone=zid, id=pid, camera=i < len(usage) and usage[i] == "Camera", closed=int(str(closed[i] if i < len(closed) else "").lower() == "close"),
                              pts=list(zip(*p0)), cin=list(zip(*p1)) or list(zip(*p0)), cout=list(zip(*p2)) or list(zip(*p0)),
                              stop=int_or(info, "path_arg1", len(ids), -1)[i], parg0=int_or(info, "path_arg0", len(ids), -1)[i], arg0=int_or(pts, "point_arg0", npt, -1),
                              arg5=rail_arg5(int_or(pts, "point_arg5", npt, -1), int_or(pts, "point_arg7", npt, -1), int_or(info, "path_arg4", len(ids), -1)[i]),
                              arg1=int_or(pts, "point_arg1", npt, -1),
                              arg2=int_or(pts, "point_arg2", npt, -1), arg3=int_or(pts, "point_arg3", npt, -1),
                              arg7=int_or(pts, "point_arg7", npt, -1), link=int_or(info, "Path_ID", len(ids), -1)[i]))
    for o in objs:
        if o["name"].startswith("AssemblyBlock") and (o["zone"], o["l_id"]) in homes:
            o["home"] = homes[(o["zone"], o["l_id"])]
    return act, zones, objs, starts, paths, cubes, bcams, up, demos, gpos


# static models drawn with a BVA's visibility at a frame (the shapes it hides there are left out; None: its last):
# the egg shell holds its intact and cracked pieces, normal.bva shows the intact ones (DinoPackun::initEggShell);
# CrystalCage::init startBva(obj_name) at 0 (whole; its last frame is the broken cage); PowerStar setupColor: frame 0 the
# coloured star (1, the empty one of a star already got: ponytail, not drawn in the stages)
VIS = {"PowerStar": ("PowerStar", 0), "DinoPackunEggShell": ("normal", None), "CrystalCageS": ("CrystalCageS", 0), "CrystalCageM": ("CrystalCageM", 0),
       "CrystalCageL": ("CrystalCageL", 0)}  # CrystalCageL: frame 1 cracked, 2 (its last) the stump: EXTRA "#CrystalCageL:1" / "#CrystalCageL"
# HeavensDoorDemoObj::exeAppear (HeavensDoorAppearStepA): startAllAnim Appear, its BTK's frame from the instance
# AstroMapObj::setStateDoorOpenOrClose (AstroDomeEntrance*, AstroLibrary): Open's BTK at 0 or its end (game.c door_place)
BTK_NAME = {"HeavensDoorAppearStepA": "appear",
            **{n: "open" for n in ("AstroDomeEntranceObservatory", "AstroDomeEntranceWell", "AstroDomeEntranceKitchen",
                                   "AstroDomeEntranceBedRoom", "AstroDomeEntranceMachine", "AstroDomeEntranceTower",
                                   "AstroLibrary")}}
# models baked with a BRK's registers at a frame (Tico.cpp: ColorChange at its colour, frame 0 the yellow one)
# startBrk + setBrkFrameAndStop(argN): one model per frame its rows use, "<class>~<frame>" baked at that frame (game.c
# brk_model picks it by the row's arg). Butterfly: startBrk Butterfly, frame mColorIndex = arg0 (NoInit: 0)
BRK_ARG = {"Butterfly": ("butterfly", 0), "TicoReading": ("colorchange", 0),  # TicoReading::init: ColorChange at arg0
           "TicoAstro": ("colorchange", 0),  # TicoAstro::init -> Tico::init: the Tico model (makeArchiveList), ColorChange at arg0
           "Tico": ("colorchange", 0), "Penguin": ("colorchange", 7),
           "PenguinRacer": ("colorchange", 7), "PenguinRacerLeader": ("colorchange", 7),  # PenguinRacer::initColor: ColorChange at arg7 (NoInit 0)
           "PenguinSkater": ("colorchange", 7),  # PenguinSkater::init: ColorChange at frame 0 (its arg7 is -1 in every placement: 0)
           "NokonokoLand": ("nokonokoland", 0), "JetTurtle": ("koura", 0),
           # UFOKinoko::init: MapObjActorUtil::setupInitInfoColorChangeArg0 (MapObjActor::initialize: ColorChange at
           # arg0 when > -1; Bonefin's is green). ponytail: the other SimpleMapObj / RotateMoveObj / SimpleBreakableObj
           # classes that take it too are not listed yet (one model per used colour each)
           "UFOKinoko": ("colorchange", 0)}
BRK_ARG_SET = {"UFOKinoko"}  # MapObjActor's mColorChangeArg: an arg of -1 starts no BRK (the model as it is), not frame 0  # NokonokoLand::init: startBrk NokonokoLand, setBrkFrameAndStop(mTurtleType)  # Tico arg0, Penguin::init arg7
# MR::initDLMakerMatColor0 per instance: one model per colour, "<class>@<k>" with material colour 0 = the k-th colour
# (game.c picks it). StarPiece.cpp initColors (arg3 if 0..5, else random; StarPieceDirector's pieces in turn).
# ponytail: GhostMario / GhostLuigi's materials take their BackG / Noizu / BackGStar textures on position texgens
# (the star field seen through the ghost, not reproduced: no texgen of that kind here): their mean colours stand in
ENV_MEAN = ("GhostMario", "GhostLuigi")
# ponytail: StarPiece1_v is RAS + an environment map (no texgen here): the map's mean colour stands in (env_mean)
MAT_COLOR = {"StarPiece": ("StarPiece1_v", [(0x80, 0x00, 0x99), (0xE6, 0xA0, 0x00), (0x46, 0xA1, 0x08),
                                            (0x37, 0x5A, 0xA0), (0xBE, 0x33, 0x0B), (0x80, 0x80, 0x80)])}
# a BRK stopped at a frame the actor sets at run time: its model baked at these frames, "<class>~<k>" (game.c picks k).
# TicoFat::setScale: FatRed at (scale - 1) / 0.9 of its frame max (59); Normal frame 0 has the same colours as FatRed 0
BRK_STEPS = {"TicoFat": ("fatred", (0, 20, 39, 59)), "TicoGalaxy": ("fatred", (0, 20, 39, 59)),  # TicoGalaxy: a TicoFat
             "AstroDomeDemoAstroGalaxy": ("astrodomedemoastrogalaxy", (0, 1, 2)),
             # SimpleTextureSwitchChangeObj::changeTexture: TexChange (a BTK) at getChangedTextureNo 1 (statics.inc)
             "TeresaPicture": ("texchange", (0, 1, 2)), "KinokoOneUpPicture": ("texchange", (0, 1))}  # its init: setBrkFrameAndStop by grand stars (statics.inc)
# a class that picks one of several BRKs at run time (MR::startBrk by name): its model baked at frame 0 of each, "<class>~<k>".
# AstroDomeComet::appear: cCometBrkName[getCometNameId]
BRK_NAMES = {"AstroDomeComet": ("red", "blue", "white", "yellow", "purple")}
BRK_POSE = {"Tico": ("colorchange", 0), "TicoFat": ("normal", 0), "Rosetta": ("normal", 0), "Teresa": ("teresa", 0), "DinoPackunEggShellBreak": ("break", 0),
            "WaterBazooka": ("damage", 0), "ElectricBazooka": ("damage", 0), "WaterBazookaCapsule": ("damage", 0), "MogucchiShooter": ("normal", 0),  # startBrk + setBrkFrameAndStop(0) / startBrk Normal
            "WaterBazookaBreak": ("break", 0), "ElectricBazookaBreak": ("break", 0),
            "HanachanHead": ("normal", 0), "HanachanBody": ("normal", 0), "HanachanBodyS": ("normal", 0),
            "PrizeRing": ("loop", 0),  # PrizeRing::exeStart: startBrk Loop, setBrkFrameAndStop(0) (ponytail: Loop / Timeout / End not played)  # HanachanParts::init: startBrk Normal  # TicoFat: startBrk Normal, frame 0 (ponytail: FatRed as it grows)
            "EarthenPipe": ("earthenpipe", 0)}  # EarthenPipe::init: startBrk EarthenPipe, setBrkFrameAndStop(arg7) (NoInit: 0, the green pipe)
# AstroMapObj (NameObjFactory: AstroDomeEntrance / AstroStarPlate by dome, AstroBase*, ...): setStateDead plays Revival
# stopped at frame 0, setStateAlive at its end, exeRevival from 0. The models stay baked at their bind registers (Revival's
# end); their Revival BRK goes in BRKV as a colour scale per group and frame (brkv_table, game.c astro_tint)
ASTRO_REVIVAL = ("AstroBaseA", "AstroBaseB", "AstroBaseC", "AstroBaseKitchen", "AstroBaseCenterA", "AstroBaseCenterB",
                 "AstroBaseCenterTop", "AstroRotateStepA", "AstroRotateStepB", "AstroDecoratePartsA", "AstroChildRoom",
                 "AstroParking", "AstroLibrary") + tuple(f"Astro{k}{d}" for k in ("DomeEntrance", "StarPlate") for d in (
                     "Observatory", "Well", "Kitchen", "BedRoom", "Machine", "Tower"))
BRKV_STEP = 15  # BRKV: frames between samples (game.c lerps between them)
# skinned models whose BRKs colour each instance on its own (render.c render_skin_colours: a colour set a sample,
# the nearest sample drawn): Kiraira's Wait / Down / RevivalStart / Revival
BRKS_SKINNED = ("Kiraira",)
BRKS_STEP = 10


def brkv_table(b, bl, texs, gmat, brk, step=None, bind=False):
    """BRKV for a model baked at its bind registers (model_groups) and a BRK on it (AstroMapObj's Revival): per group
    per sample frame (S samples over the BRK's 0..L) its colour scale, the TEV at that frame over the TEV at its end,
    each at the textures' mean texel and summed over the group's CLR0 (vertex-coloured materials; else the material
    colour): rgb x 0x80 (1.0), at most 255. The engine multiplies the group's vertex colours by it. -> (L, S, bytes).
    ponytail: one scale a group, not per texel / vertex: exact for a TEV that is TEX x f(RAS) with the registers
    scaling f, near otherwise (a clamp makes the darker vertices go first)"""
    t = brk.find(b"TRK1")
    L = tex.u16(brk, t + 0x0A)
    S = -(-L // (step or BRKV_STEP)) + 1
    frames = [s * L / (S - 1) for s in range(S)]
    regs = [tex.brk(brk, f) for f in frames]
    mat3, tex1 = bl[b"MAT3"], bl.get(b"TEX1")
    tm = [dict(x, rgba=x["rgba"].reshape(-1, 4).mean(0).round().astype(np.uint8).reshape(1, 1, 4)) for x in texs]
    out, cache = bytearray(), {}
    for mat, vc in gmat:
        name = tex.material_name(b, mat3, mat) if mat is not None else None
        if name is None or name not in regs[0]:
            out += bytes([0x80] * 3 * S)
            continue
        ras = {}
        for c in vc or [None]:
            q = None if c is None else tuple(x // 8 * 8 for x in c[:3])
            ras[q] = ras.get(q, 0) + 1
        key = (mat, tuple(sorted(ras.items(), key=str)))
        if key not in cache:
            mt = tex.material_tex(b, mat3, mat, tex1)
            base = mt["tex"] if mt and mt["tex"] < len(tm) else None

            def ev(fr):
                tot = np.zeros(3)
                for q, n in ras.items():
                    o = dict(fr)
                    if q is not None:
                        o[name] = dict(o.get(name, {}), mat=[x / 255 for x in q] + [1.0])
                    tot += n * tex.tev(b, mat3, mat, tex1, tm, base, o).reshape(-1, 4)[0, :3]
                return tot
            den = ev({} if bind else regs[-1])  # (bind: over the bind registers the model is baked at; its end: the bind registers baked are near it; over the bind, a TEV that adds
                                # C0 - 0.5 to TEX x RAS made a scale of ~2 at the end out of 126 / 255 against 127)
            cache[key] = bytes(min(255, max(0, round(128 * num / d))) if d > 1e-3 else 0x80
                               for fr in regs for num, d in zip(ev(fr), den))
        out += cache[key]
    return L, S, bytes(out)


def bvas_entries(arc, model, shapes):
    """A skinned model's visibility animations (its archive's BVAs, MR::startBva) for BVAS: per BVA {char
    key[32] "<model>/<bva>" lower case, u16 frames, u8 loop, u8 words, words x u32 per frame: its groups hidden
    (bit g: group g, by `shapes` (model_groups' group -> shape))}."""
    out = []
    for n, b in sorted(B.rarc_files(arc.read_bytes())):
        n = n.rsplit("/", 1)[-1].lower()
        if not n.endswith(".bva") or b[:8] != b"J3D1bva1" or not shapes:
            continue
        v = b.find(b"VAF1")
        loop, frames = b[v + 8], struct.unpack_from(">H", b, v + 0xA)[0]
        words = (len(shapes) + 31) // 32
        body = b""
        for f in range(max(frames, 1)):
            hid = bva_hidden(b, f)
            bits = [0] * words
            for g, sh in enumerate(shapes):
                if sh in hid:
                    bits[g // 32] |= 1 << (g % 32)
            body += struct.pack(f"<{words}I", *bits)
        out.append(name32(clip_key(model, n[:-4])) + struct.pack("<HBB", max(frames, 1), loop, words) + body)
    return out


def bva_hidden(b, frame=0):
    """Shapes a J3D visibility animation (J3D1bva1, VAF1) hides at `frame`."""
    if b[:8] != b"J3D1bva1":
        return set()
    v = b.find(b"VAF1")
    n, _, st, tt = struct.unpack(">HHII", b[v + 12:v + 24])
    out = set()
    for i in range(n):
        count, first = struct.unpack(">HH", b[v + st + 4 * i:v + st + 4 * i + 4])
        if count and not b[v + tt + first + min(frame, count - 1)]:
            out.add(i)
    return out


def hidden_joints(b, bl, files, pose=None):
    """Joints drawn at scale 0 (a joint or a parent scaled to 0): in the bind pose, or at the last frame of the BCK
    `pose` from the archive's files (FlipPanel: End and Exclamation hidden at rest, Question shown; PanelA shows
    Exclamation). Static models drop the shapes on them."""
    js = skin.joints(b, bl)
    scales = [j["scale"] for j in js]
    if pose and pose.lower() + ".bck" in files:
        bck = files[pose.lower() + ".bck"]
        clip = anim_clip(bck)
        scales = [p[0] for p in skin.clip_pose(clip, struct.unpack_from("<H", clip, 0)[0], None)]
    zero = [min(abs(x) for x in sc) < 1e-6 for sc in scales]
    out = set()
    for i, j in enumerate(js):
        k = i
        while k >= 0 and not zero[k]:
            k = js[k]["parent"]
        if k >= 0:
            out.add(i)
    return out


_ras_cache = {}


def separable(b, bl, mat, texs, over, name):
    """True when material `mat`'s TEV (at the RAS `over` sets) is its textures times a colour: the textures read 0.5
    give half what they give read 1."""
    o = dict(over or {})
    o1, oh = dict(o.get(name, {}), tex_level=1.0), dict(o.get(name, {}), tex_level=0.5)
    one = tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, dict(o, **{name: o1}))[:3]
    half = tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, dict(o, **{name: oh}))[:3]
    return bool(np.all(np.abs(half - 0.5 * one) < 0.03)) and bool(np.all(one < 0.99))


def ras_colour(b, bl, mat, texs, over, name, clr0):
    """Material `mat`'s TEV with its textures read as 1 and RAS = clr0 (quantised to 4) -> rgb 0..255."""
    q = tuple(c // 4 * 4 for c in clr0[:3])
    key = (id(b), mat, q)
    if key not in _ras_cache:
        o = dict(over or {})
        o[name] = dict(o.get(name, {}), mat=[c / 255 for c in q] + [1.0])
        _ras_cache[key] = tuple(int(c * 255 + 0.5) for c in tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, o)[:3])
    return _ras_cache[key]


AIR_STEPS = 14  # VU1Air's table: the TEV's factor at R = k / 13 (engine vu1_tex.vsm, VU mem 1008..1021)


RIM_STRIP_MAX = 60  # VU1RimStrip: positions, UVs, normals, colours of 60 vertices and their output fit 496 qwords
# the camera rim groups (rim_fit, VU1RimStrip): off unless SMG_RIM=1 (VU1 ~+34 cycles a vertex on them, +4 B a vertex)
RIM = os.environ.get("SMG_RIM") == "1"
RIM_ENV = RIM  # SMG_RIM / SMG_RIM_LIT / SMG_RIM_TINT=1: on everywhere; else per galaxy (RIM_ON, rim_galaxy)


def rim_fit(b, bl, mat, texs, over):
    """The camera rim of an unlit, vertex-coloured material whose alpha channel GX_LIGHT2 lights (the camera light:
    LightFunction::loadActorLightInfo, colour (0, 0, 0, Alpha2) at the view origin; most planets): its TEV adds a grey
    g(R) to the colour, R = RASA, which the bake leaves out (RASA 1). Sampled with the textures at 0 and 0.1 (no
    saturation): g(R) = min(s (1 - R), cap) x 255, the same at both levels (added, not multiplied) and grey. ->
    (s, the material's ambient alpha (its MDL3 display list loads the ambient register: J3DMatPacket::draw), the
    diffuse floor x 127 (SIGN -127, CLAMP 0), cap, alpha source 1 = CLR0), 0..255 units but the floor and the
    ambient, or None. VU1RimStrip puts it in the vertex alpha and the GS adds it (TEX0 TFX HIGHLIGHT2: Cv = Ct Cf + Af,
    Av = At). ponytail: tinted rims (BeanFace's blue) and textured ones left out: Af is one grey"""
    m3 = bl[b"MAT3"]
    off = lambda k: m3 + tex.u32(b, m3 + k)
    e = off(0x0C) + tex.u16(b, off(0x10) + 2 * mat) * 0x14C
    ci = tex.u16(b, e + 0x0E)
    if ci == 0xFFFF or not tex.vertex_colour(b, m3, mat):
        return None
    on, src, mask, dfn = b[off(0x28) + 8 * ci: off(0x28) + 8 * ci + 4]
    if not on or not mask & 4 or dfn != 2:  # GX_DF_CLAMP (VU1RimStrip floors NL at 0; every planet rim)
        return None
    mn = tex.material_name(b, m3, mat)
    rs = np.arange(AIR_STEPS) / (AIR_STEPS - 1)
    gs, top = [], None
    for lv in (0.0, 0.1):
        o = dict(over or {})
        o[mn] = dict(o.get(mn, {}), tex_level=lv, mat=[1.0, 1.0, 1.0, 1.0])  # RAS: rgb 1 (CLR0, vertex_colour), RASA = r
        one = None
        rows = []
        for r in list(rs[::-1]):
            o[mn] = dict(o[mn], ras_a=float(r))
            v = tex.tev(b, m3, mat, bl.get(b"TEX1"), texs, None, o)[:3]
            one = v if one is None else one
            rows.append(v - one)
            top = None if lv == 0.0 else (top or []) + [float(v.max()) * 255]
        gs.append(np.array(rows[::-1]) * 255)
    g, tint = gs[0].mean(1), None
    if np.ptp(gs[0], 1).max() > 12:  # tinted (FruitPeelPlanet kaditu's blue): the strongest channel's curve x a colour, if the rest
        if not RIM_TINT:            # follow it (rim_tint_group: a second, additive pass)
            return None
        g = gs[0].max(1)
        tint = np.array([max(0.0, float(gs[0][k, c] / g[k])) for c in range(3) for k in [int(np.argmax(g))]])
        if np.abs(gs[0] - g[:, None] * tint).max() > 4:
            return None
    if g.max() < 2:
        return None
    ok = g < 250
    if not ok[:-1].any():
        return None
    s = max(float(g[k] / (1 - rs[k])) for k in range(len(rs) - 1) if ok[k])
    cap = float(min(255.0, g.max()))
    fit = np.minimum(s * (1 - rs), cap)
    g1 = gs[1].mean(1) if tint is None else gs[1].max(1)
    unsat = np.array(top[::-1]) < 250  # the textures at 0.1 where the TEV's sum is not clamped (the material's own
    # colour counts: DropOfWaterPlanet / BroadBeanPlanet lambert2_v, 2 (APREV + T C0 lerp), were left out)
    if s <= 0 or np.abs(fit - g)[ok].max() > 4 or (unsat.any() and np.abs(g1 - g)[unsat].max() > 4):
        return None
    ac = tex.u16(b, e + 0x14)
    amb_a = float(b[off(0x2C) + 4 * ac + 3]) / 255 if ac != 0xFFFF else 0.0
    return (s, amb_a, -127.0 if dfn == 1 else 0.0, cap, src, tint)


# tinted planet rims (rim_fit's tint): off unless SMG_RIM_TINT=1 (with SMG_RIM=1): each such group drawn twice
RIM_TINT = os.environ.get("SMG_RIM_TINT") == "1"
RIM_WHITE = None  # rim_tint_group's 8 x 8 white texture (tex.to_ps2), made once
RIM_TINT_ENV = RIM_TINT
# the galaxies whose packs take the rims (pack RAM, scratch rimram.py against zone_fit's room: each zone keeps >= 256 KB
# after them): "r" SMG_RIM's planet rims, "l" SMG_RIM_LIT's lit actors', "t" SMG_RIM_TINT's tinted rims (with "r")
RIM_ON = {}


def rim_galaxy(galaxy):
    """RIM / RIM_LIT / RIM_TINT for a galaxy's packs: RIM_ON's letters, or the environment's flags everywhere"""
    global RIM, RIM_LIT, RIM_TINT
    f = RIM_ON.get(galaxy, "")
    RIM, RIM_LIT, RIM_TINT = RIM_ENV or "r" in f, RIM_LIT_ENV or "l" in f, RIM_TINT_ENV or "t" in f


def rim_tint_group(group, rim):
    """A tinted rim's second pass (rim_fit's tint t: the TEV adds t x min(s (1 - R), cap)): its group's grey part, min t,
    stays the HIGHLIGHT2 add (rim scaled by it) and this pass adds the rest, over the same strips with VU1RimStrip: a
    white texture modulated by the vertex colour (t - min t) x 255, alpha its curve (s and cap x 0x80 / 255: As = Af),
    blended Cs As + Cd (render.c blend_state: strip 4 blends by its vertex alpha), the colour normalised ((t - min t) /
    (1 - min t)) and the curve x (1 - min t). -> (the base's rim, the pass's group,
    its rim)"""
    global RIM_WHITE
    if RIM_WHITE is None:
        RIM_WHITE = tex.to_ps2(np.full((8, 8, 4), 255, np.uint8), 1, 1)
    s, amb_a, floor, cap, src, tint = rim
    lo = float(tint.min())
    verts, tri, uvs, t, slots, cols, blend, nrm, gain = group
    col = tuple(int((c - lo) / (1 - lo) * 255 + 0.5) for c in tint)  # x (1 - lo) in its alpha
    k = 0x80 / 255
    return ((s * lo, amb_a, floor, cap * lo, src, None),
            (verts, tri, uvs, dict(RIM_WHITE, u_scale=t["u_scale"], v_scale=t["v_scale"]), slots, [col] * len(nrm),
             (2, 0, 255), nrm, gain),
            (s * (1 - lo) * k, amb_a, floor, cap * (1 - lo) * k, src, None))


# the lit actors' camera rims (lit_rim_fit, VU1LitRim / VU1SkinLitRim): off unless SMG_RIM_LIT=1 (VU1 ~+12 cycles a
# vertex on their groups (VU1Lit 79 -> ~91, VU1SkinLit 88 -> ~123 a pair), +16 B a group)
RIM_LIT = os.environ.get("SMG_RIM_LIT") == "1"
RIM_LIT_ENV = RIM_LIT
LIT_RIM_RS = np.linspace(0, 1, 11)


def lit_rim_fit(b, bl, mat, texs, base, over, gain):
    """The camera rim of a lit material whose alpha channel GX_LIGHT2 lights (the camera: LightFunction::
    loadActorLightInfo, (0, 0, 0, Alpha2) at the view origin; Takobo, Kuribo, QuestionCoin, PackunPetit, Tico's eyes):
    stage 0's alpha APREV = clamp(2 (A0 + TEXA (1 - R) + k R)) feeds a later stage's W x APREV, W = 2 RASC (or RASC, or
    a register: PackunFlower's C2), which the bake (R = 1: RASA the material alpha) leaves out. From tex.tev: APREV(R) =
    clamp(P + Q R) (the texels' mean, R = the channel's clamp(ambA + Alpha2 n.v)), W = S1 RASC + S0 (where nothing
    saturates, grey RASC). Kept when APREV(1) = 0 (the bake holds none of it), Q < 0 and the port's clamp(F(RASC, 1) +
    APREV W) is within 24 / 255 of GX's F(RASC, R) on every texel (no cut-out alpha changing APREV). -> VU mem 15 for
    VU1LitRim: (Q, P + Q ambA, S0 x 255, S1 x 255 / (3 x 0x80 x gain): the lit colour's channels summed, stored as
    0x80 x gain x RASC), or None. ponytail: one grey (the lit colour's mean, the tint lost), n.v from the instance's
    direction to the camera (render.c light_matrix) and not floored for GX_DF_CLAMP (back faces only)"""
    m3, t1 = bl[b"MAT3"], bl.get(b"TEX1")
    off = lambda k: m3 + tex.u32(b, m3 + k)
    e = off(0x0C) + tex.u16(b, off(0x10) + 2 * mat) * 0x14C
    ci = tex.u16(b, e + 0x0E)
    if ci == 0xFFFF or base is None or base >= len(texs):
        return None
    on, src, mask = b[off(0x28) + 8 * ci: off(0x28) + 8 * ci + 3]
    if not on or src or not mask & 4:
        return None
    mn = tex.material_name(b, m3, mat)
    mc, ac = tex.u16(b, e + 8), tex.u16(b, e + 0x14)
    ma = b[off(0x20) + 4 * mc + 3] / 255 if mc != 0xFFFF else 1.0
    amb_a = b[off(0x2C) + 4 * ac + 3] / 255 if ac != 0xFFFF else 0.0
    o = dict(over or {})
    ev = lambda c, r, n=16: tex.tev(b, m3, mat, t1, texs, base, dict(o, **{mn: dict(o.get(mn, {}), mat=[c, c, c, ma],
                                                                                    ras_a=float(r))}), n)
    rs = LIT_RIM_RS
    a = np.array([ev(0.5, r, 1)[..., 3] for r in rs])  # stage 0's alpha by R, per texel
    if a[-1].max() > 0.02:
        return None
    am = a.reshape(len(rs), -1).mean(1)
    ok = (am > 0.02) & (am < 0.98)
    if ok.sum() < 2:
        return None
    q, p = np.polyfit(rs[ok], am[ok], 1)
    if q >= 0:
        return None
    ws = []
    for c in (0.05, 0.1, 0.2):  # W = rim / APREV where nothing saturates
        f = np.array([ev(c, r) for r in rs])
        rim = f[..., :3] - f[-1:, ..., :3]
        sel = (a[..., None] > 0.05) & (f[..., :3] < 0.98)
        ws.append((rim[sel] / np.broadcast_to(a[..., None], rim.shape)[sel]).mean() if sel.any() else np.nan)
    if np.isnan(ws).any():
        return None
    s1, s0 = np.polyfit((0.05, 0.1, 0.2), ws, 1)
    s1, s0 = max(float(s1), 0.0), max(float(s0), 0.0)
    if s1 + s0 < 0.05:
        return None
    for c in (0.25, 0.5, 0.75):
        f = np.array([ev(c, r) for r in rs])[..., :3]
        af = np.clip(p + q * rs, 0, 1) * (s1 * c + s0)
        port = np.clip(f[-1:] + af.reshape((-1,) + (1,) * (f.ndim - 1)), 0, 1)
        if np.abs(port - f).max() > 24 / 255:
            return None
    return (float(q), float(p + q * amb_a), s0 * 255, s1 * 255 / (3 * 0x80 * gain))


def air_merge(over, fr):
    """BRK / BPK overrides (tex.brk) laid over others: per material its registers and material colour replaced."""
    o = dict(over or {})
    for mn, v in fr.items():
        m = dict(o.get(mn, {}))
        for k in ("reg", "konst"):
            m[k] = {**m.get(k, {}), **v.get(k, {})}
        if "mat" in v:
            m["mat"] = v["mat"]
        o[mn] = m
    return o


def anim_len(a):
    """A BRK's / BPK's last frame (TRK1 +0x0A, PAK1 +0x0C)."""
    t = a.find(b"PAK1")
    return B.u16(a, t + 0x0C) if a[:8] == b"J3D1bpk1" else B.u16(a, a.find(b"TRK1") + 0x0A)


AIR_FADE_STEP = 4  # Appear / Disappear tables every 4 frames (engine render_air_fade)


def air_table(b, bl, mat, texs, over, name, cam, lfiles=None, rest=None):
    """A camera-lit alpha material (tex.camera_alpha: Air's GX_LIGHT2) -> VU1Air's 64 floats: per R = k / 13 (the alpha
    channel's light level) the TEV's colour and alpha (textures at their mean colour) over those at R = 1 (the level
    the texture is baked at: its alpha the most, every curve here rising), rgb capped at 2, alpha x 128 (the GS's 1);
    then (the diffuse floor x 127: SIGN -127, CLAMP 0; 13, 12.999, 255) and the cull (sign, bias: s = sign x sum of a
    triangle's n.l + bias, off when s < 0; GX_CULL_BACK +1, FRONT -1, NONE 0 / 1, then the counts of the tables
    after it). With lfiles, the Appear then Disappear (appear / disappear .brk or .bpk) tables follow, every
    AIR_FADE_STEP frames to the last, each over the resting `over` (Air::exeIn / exeOut's fades). ponytail: exact
    where the TEV is the texture times f(R) (HomeAir, SunsetAir, FineAir); SphereAir's colour (its alpha in a lerp) is
    the mean's"""
    def at(r):
        o = dict(over or {})
        o[name] = dict(o.get(name, {}), ras_a=r, env_mean=True)
        return tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, o)
    if rest is None:
        o = dict(over or {})
        o[name] = dict(o.get(name, {}), ras_a=1.0, env_mean=True)
    else:
        o = dict(rest)
        o[name] = dict(o.get(name, {}), ras_a=1.0, env_mean=True)
    one = np.maximum(tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, o), 1 / 255)
    rows = []
    for k in range(AIR_STEPS):
        v = at(k / (AIR_STEPS - 1)) / one
        rows += [float(min(v[0], 2.0)), float(min(v[1], 2.0)), float(min(v[2], 2.0)), float(min(v[3], 1.0)) * 128.0]
    dfn, cull = cam
    rows += [-127.0 if dfn == 1 else 0.0, AIR_STEPS - 1.0, AIR_STEPS - 1.001, 255.0]
    rows += [{1: -1.0, 2: 1.0}.get(cull, 0.0), 0.0 if cull in (1, 2) else 1.0, 0.0, 0.0]
    if lfiles is None:
        return rows
    for i, kind in enumerate(("appear", "disappear")):
        a = lfiles.get(kind + ".brk") or lfiles.get(kind + ".bpk")
        if not a:
            continue
        n = anim_len(a)
        frames = list(range(0, n, AIR_FADE_STEP)) + [n]
        for f in frames:
            rows += air_table(b, bl, mat, texs, air_merge(over, tex.brk(a, f)), name, cam, None, over)
        rows[62 + i] = float(len(frames))
    return rows


def btk_entry(anim, material, mt, t, group):
    """A BTK chunk entry (after its model name) for VUMD group `group` whose material's texture matrix the BTK animates,
    or None: {u32 size, u16 group, u16 frames, u8 loop, u8 maya, 2x, f32 uv scale[2], f32 static matrix inverse[6]
    (rows), f32 centre[2], 5 x {u16 count, u16 tangent type, u16 first key, 2x}, f32 keys}. The stored UVs went through
    the static matrix and the scale: the engine undoes both (anim_btk). ponytail: vu_groups moves each triangle's UVs
    by whole texture repeats, exact only while the BTK's scale / rotation equal the static ones (scrolls; OtaKingMagma);
    a group whose BTK scales or turns its texture would need that shift left out."""
    hit = next((x for x in anim["mats"] if x[0] == material and x[1] == mt["slot"]), None)
    if not hit:
        return None
    (a, b_, c), (d, e, f) = mt["mtx"]
    det = a * e - b_ * d
    if abs(det) < 1e-8:
        return None
    ia, ib, id_, ie = e / det, -b_ / det, -d / det, a / det
    inv = (ia, ib, -(ia * c + ib * f), id_, ie, -(id_ * c + ie * f))
    tracks, keys = b"", []
    for count, tan, k in hit[3]:
        tracks += struct.pack("<HHH2x", count, tan, len(keys))
        keys += k
    body = struct.pack("<HHBB2x2f6f2f", group, anim["frames"], anim["loop"], mt.get("maya", 0), t["u_scale"], t["v_scale"],
                       *inv, *hit[2]) + tracks + struct.pack(f"<{len(keys)}f", *keys)
    return struct.pack("<I", len(body)) + body


def btk_matrix(hit, frame, maya):
    """A tex.btk material entry's texture matrix rows at `frame` (engine anim_btk: J3DGetTextureMtx / ...Maya)."""
    def key(count, tan, k):
        if count == 1:
            return k[0]
        st = 3 if tan == 0 else 4
        ks = [k[i * st:(i + 1) * st] for i in range(count)]
        if frame <= ks[0][0]:
            return ks[0][1]
        if frame >= ks[-1][0]:
            return ks[-1][1]
        i = max(j for j in range(count) if ks[j][0] <= frame)
        a, z = ks[i], ks[i + 1]
        t0, v0, m0, t1, v1, m1 = a[0], a[1], a[2] if st == 3 else a[3], z[0], z[1], z[2]
        d = t1 - t0
        x = (frame - t0) / d if d else 0.0
        return v0 + x * d * m0 + x * x * (3 * (v1 - v0) - 2 * d * m0 - d * m1) + x ** 3 * (2 * (v0 - v1) + d * m0 + d * m1)
    sx, sy, r, tx, ty = (key(*tr) for tr in hit[3])
    r = math.radians(r)
    cr, sr, (c0, c1) = math.cos(r), math.sin(r), hit[2]
    if maya:
        return ((sx * cr, sy * sr, (tx - 0.5) * cr - sr * (ty - 0.5 + sy) + 0.5),
                (-sx * sr, sy * cr, -(tx - 0.5) * sr - cr * (ty - 0.5 + sy) + 0.5))
    return ((sx * cr, -sx * sr, -sx * cr * c0 + sx * sr * c1 + c0 + tx),
            (sy * sr, sy * cr, -sy * sr * c0 - sy * cr * c1 + c1 + ty))


def bake_as(b, bl, mat, texs, main, img, over):
    """Material mat baked with the image img in its texture main's place (J3DTexNoAnm: a BTP frame takes the slot of
    the material's texture). Baked as its own TEX1 entry instead, no TEV stage samples it, so tex.tev read the slot's
    texture at its mean colour: Rosetta's eyelid frames came out one flat grey, the shut one a grey patch over her eye."""
    sub = list(texs)
    sub[main] = img
    return tex.bake(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), sub, main, over, {})


def btp_first(d):
    """A BTP (TPT1 texture pattern) -> {material name: its texture index at frame 0}."""
    o = 0x20
    nm, oa, oi, ons = struct.unpack_from(">H", d, o + 0xC)[0], *struct.unpack_from(">I", d, o + 0x10),         struct.unpack_from(">I", d, o + 0x14)[0], struct.unpack_from(">I", d, o + 0x1C)[0]
    names = tex.names(d, o + ons)
    return {names[i]: struct.unpack_from(">H", d, o + oi + 2 * struct.unpack_from(">H", d, o + oa + 8 * i + 2)[0])[0]
            for i in range(nm)}


def face_bdl(b, pb, joint=18):
    """MarioActor::initFace: MarioFace's shapes drawn with its player's model's textures and Face0 material
    (mMaterialTable.mTexture = his, copyMaterial(Face0)): the face's BDL with the player's MAT3 / MDL3 / TEX1
    sections and every INF1 material entry set to the player's Face0 one. initHand's MarioHandL / R the same with
    HandL0 (joint 23) / HandR0 (28)."""
    pbl = tex.blocks(pb)
    inf1 = pbl[b"INF1"]
    p, want, joint, mat, stack = inf1 + tex.u32(pb, inf1 + 0x14), joint, None, None, []
    face_mat = None
    while True:  # the player's INF1: the material of the shape on Face0 (joint 18)
        t, i = tex.u16(pb, p), tex.u16(pb, p + 2)
        if t == 0:
            break
        if t == 0x01:
            stack.append((joint, mat))
        elif t == 0x02:
            joint, mat = stack.pop() if stack else (None, None)
        elif t == 0x10:
            joint = i
        elif t == 0x11:
            mat = i
        elif t == 0x12 and joint == want:
            face_mat = mat
        p += 4
    sec = lambda d, o: d[o:o + tex.u32(d, o + 4)]
    bl = tex.blocks(b)
    out = []
    for tag, o in sorted(bl.items(), key=lambda kv: kv[1]):
        if tag in (b"MAT3", b"MDL3", b"TEX1"):
            continue
        s = bytearray(sec(b, o))
        if tag == b"INF1":
            q = tex.u32(b, o + 0x14)
            while struct.unpack_from(">H", s, q)[0]:
                if struct.unpack_from(">H", s, q)[0] == 0x11:
                    struct.pack_into(">H", s, q + 2, face_mat)
                q += 4
        out.append(bytes(s))
    out += [sec(pb, pbl[t]) for t in (b"MAT3", b"MDL3", b"TEX1") if t in pbl]
    body = b"".join(out)
    return b[:8] + struct.pack(">II", 0x20 + len(body), len(out)) + b[0x10:0x20] + body


def btp_tables(lfiles):
    """An archive's BTPs (J3D1btp1 TPT1: a texture index per frame per material) -> (its materials in name order,
    {material: the TEX1 indices its patterns use, sorted}, {clip: (loop, frames, {material: [index per frame]})}).
    The runtime texture patterns (MR::startBtp, ActorAnimKeeper's same-name BTP): SWAP kind 0x80 | slot, BTPS."""
    mats, clips = {}, {}
    for n, d in sorted(lfiles.items()):
        if not n.endswith(".btp") or d[:8] != b"J3D1btp1":
            continue
        t = d.find(b"TPT1")
        loop, fmax, nmat = d[t + 8], struct.unpack_from(">H", d, t + 0xA)[0], struct.unpack_from(">H", d, t + 0xC)[0]
        mt_off, ix_off, nm_off = (struct.unpack_from(">I", d, t + k)[0] for k in (0x10, 0x14, 0x1C))
        names = tex.names(d, t + nm_off)
        per = {}
        for m in range(nmat):
            cnt, first = struct.unpack_from(">HH", d, t + mt_off + 8 * m)
            idx = [struct.unpack_from(">H", d, t + ix_off + 2 * (first + i))[0] for i in range(cnt)]
            per[names[m]] = [idx[min(f, cnt - 1)] for f in range(fmax + 1)]
            mats.setdefault(names[m], set()).update(idx)
        clips[n[:-4]] = (loop, fmax + 1, per)
    order = sorted(mats)
    return order, {m: sorted(mats[m]) for m in order}, clips


# tex.layers kinds -> VUMD blend: 2 added (Cs + Cd), 7 subtracted (Cd - Cs), 6 multiplied (Cd x As), 1 blended
# ((Cs - Cd) As + Cd)
LAYER_BLEND = {"add": 2, "sub": 7, "mul": 6, "lerp": 1}


def model_groups(arc, ratio, stats=None, skinned=False, pose=None, brk=None, mat=None, player=None, btp=None, drop=None,
                 digits=None):
    """-> (groups [(verts, tris, uvs or None, texture or None, slots or None, colours or None, blend)], kcl bytes or
    None,
    skin chunk entry or None) for the first J3D model of an archive. texture = tex.to_ps2 dict of the group's material
    (tex.py rule); uvs per vertex after the material's texture matrix and the mirror halving. stats counts groups
    without texture / with projected coordinates. skinned: no simplification (vertices of one group sit in different
    joint spaces), per vertex the matrix slot (PNMTXIDX / 3) and the CLR0 colour, and the SKIN entry (skin_entry).
    Static models leave out the shapes on joints hidden_joints gives (bind pose, or the BCK `pose`)."""
    groups, kcl, sk, kcls = [], None, None, {}
    pose_world = None  # POSE: joint name -> world matrix at the BCK's last frame
    stats = stats if stats is not None else {}
    files = dict(B.rarc_files(arc.read_bytes()))
    if arc.stem in ("MarioFace", "LuigiFace"):  # initFace: the player's textures and Face0 material
        pb = next(v for k, v in B.rarc_files((arc.parent / f"{arc.stem[:-4]}.arc").read_bytes()) if k.lower().endswith(".bdl"))
        files = {k: face_bdl(v, pb) if k.lower().endswith(".bdl") else v for k, v in files.items()}
    if arc.stem in ("MarioHandL", "MarioHandR"):  # initHand: copyMaterial(HandL0 / HandR0) of the player's model
        pb = next(v for k, v in B.rarc_files((arc.parent / f"{player or 'Mario'}.arc").read_bytes()) if k.lower().endswith(".bdl"))
        files = {k: face_bdl(v, pb, 23 if arc.stem[-1] == "L" else 28) if k.lower().endswith(".bdl") else v
                 for k, v in files.items()}
    for name, b in files.items():
        n = name.lower()
        if n.endswith((".bdl", ".bmd")) and b[:4] == b"J3D2" and not groups:
            got = []
            bl = tex.blocks(b)
            hide, gtab_all, drw, posed = set(), {}, [], []
            if not skinned and b"JNT1" in bl:
                # "<archive>#=<BCK>": the whole model at that BCK's last frame (a DummyDisplayModel's mAnim: DDM)
                frozen = pose[1:].lower() if pose and pose[0] == "=" else None
                pose = frozen or pose  # (its BVA of that name too: StarPieceDummy's Freeze)
                hide = hidden_joints(b, bl, {k.lower(): v for k, v in files.items()}, pose)
                gtab_all, drw = skin.group_tables(b, bl), skin.draw_entries(b, bl)
                js = skin.joints(b, bl)
                wj = skin.world(js)  # bind pose
                bcks = {k.lower().rsplit("/", 1)[-1]: v for k, v in files.items()}
                if arc.stem in POSE or (frozen and frozen + ".bck" in bcks):  # the BCK's last frame (POSE)
                    clip = anim_clip(bcks[(frozen or POSE[arc.stem][0].lower()) + ".bck"])
                    lp = skin.clip_pose(clip, struct.unpack_from("<H", clip, 0)[0], None)
                    wj = skin.world(js, [skin.local(sc, ro, tr) for sc, ro, tr in lp])
                if arc.stem in POSE:
                    pose_world = {j["name"]: w for j, w in zip(js, wj)}
                posed = skin.draw_mtx(drw, wj)  # per DRW1 entry
            # ponytail: models whose draw matrices move vertices are not simplified (the simplifier sees positions
            # before posing: LavaGeyser's rings, all at 0, came out mangled); posing inside geom.shp1 if it matters
            moved = any(not np.allclose(m, np.eye(4), atol=1e-3) for m in posed)
            geom.model(b, 1.0 if skinned or moved else ratio, None, got)
            clr = geom.vtx1_color(b, bl[b"VTX1"])
            nget = geom.vtx1_attr(b, bl[b"VTX1"], 10)
            if skinned:
                tables = skin.group_tables(b, bl)
                gtab = []
            shapes = tex.shape_materials(b, bl[b"INF1"])
            texs = tex.textures(b, bl[b"TEX1"]) if b"TEX1" in bl else []
            ps2, gains, ras_split, lay_cache, airt = {}, {}, {}, {}, {}
            stats.pop("_air", None)
            stats.pop("_cull", None)
            stats.pop("_loff", None)
            stats.pop("_rim", None)
            stats.pop("_amb", None)
            stats.pop("_lrim", None)
            stats.pop("_nod", None)
            sky = arc.stem in SKY_ARCS or arc.stem.endswith("Sky")  # 8-bit textures (tex.to_ps2 hi)
            lfiles = {k.lower().rsplit("/", 1)[-1]: v for k, v in files.items()}
            bp = brk or BRK_POSE.get(arc.stem)  # a BRK_ARG variant's (name, frame) first
            if not bp and sky and arc.stem.lower() + ".brk" in lfiles:  # Sky::init: tryStartAllAnim(objName), its BRK
                bp = (arc.stem.lower(), 0)  # (FamicomMarioSky: A0 -1 shows the blue photo, the bind's 1023 the dark one).
                # ponytail: baked at frame 0, the BRK's cycle not played (FamicomMarioSky's 10000-frame crossfade)
            # "<archive>~<BTK>:<frame>" (BRK_STEPS on a BTK): the texture matrices at that frame, baked in the UVs
            btk_pose = (tex.btk(lfiles[bp[0] + ".btk"]), bp[1]) if bp and bp[0] + ".btk" in lfiles else None
            over = tex.brk(lfiles[bp[0] + ".brk"], bp[1]) if bp and bp[0] + ".brk" in lfiles else None
            if arc.stem in AIR and "appear.bpk" in lfiles:  # Air::appear: Appear's material colours at its end too
                over = air_merge(over, tex.brk(lfiles["appear.bpk"], anim_len(lfiles["appear.bpk"])))
            if mat:  # MAT_COLOR: (material, rgb)
                over = dict(over or {})
                over[mat[0]] = dict(over.get(mat[0], {}), mat=[c / 255 for c in mat[1]] + [1.0], env_mean=True)
            if arc.stem in ENV_MEAN:  # every material's texgen'd textures at their mean colour (ENV_MEAN)
                over = dict(over or {})
                for m_ in set(shapes.values()):
                    n_ = tex.material_name(b, bl[b"MAT3"], m_)
                    over[n_] = dict(over.get(n_, {}), env_mean=True)
            # MapObjActor::init (tryStartAllAnim(mObjectName)), OtaKingMagma (startBtk): the model's own-name BTK, played
            # at run time (anim_btk). ponytail: every model's, not only those classes'
            # (BTK_NAME: a class that starts another of its BTKs, its frame set at run time: game.c st_btk_md)
            bn_ = BTK_NAME.get(arc.stem, arc.stem.lower())
            anim_tex = tex.btk(lfiles[bn_ + ".btk"]) if bn_ + ".btk" in lfiles else None
            # the wait pattern's first frame (FileSelectData*: EyeMat_v's own texture is the shut eye, wait.btp opens it)
            texs0 = texs  # (the BTP alternatives from the archive's own images)
            bt_order, bt_tex, _ = btp_tables(lfiles) if skinned and arc.stem not in SKINNED_ARCS else ([], {}, {})
            # (btp: "<archive>^<BTP>", MR::startBtp at frame 0: DinoPackun::initBall / initEggShell Vs2)
            pattern = btp_first(lfiles[btp + ".btp"]) if btp and btp + ".btp" in lfiles else btp_first(lfiles["wait.btp"]) if "wait.btp" in lfiles else {}
            if pattern:  # its image in place of the material's own (the TEV samples that slot)
                texs = list(texs)
                for m_ in set(shapes.values()):
                    mt_ = tex.material_tex(b, bl[b"MAT3"], m_, bl.get(b"TEX1"))
                    p_ = pattern.get(tex.material_name(b, bl[b"MAT3"], m_))
                    if mt_ and p_ is not None and p_ < len(texs) and mt_["tex"] < len(texs):
                        texs[mt_["tex"]] = texs[p_]
            pv, _, pf = (pose or "").partition(":")  # "<BVA>:<frame>": at that frame, not its last
            bva, vframe = (pv, int(pf) if pf else None) if pv and pv.lower() + ".bva" in lfiles else VIS.get(arc.stem, (None, None))
            vis_hide = bva_hidden(lfiles.get(bva.lower() + ".bva", b""), 1 << 30 if vframe is None else vframe) if bva else set()
            gmat, gcur = [], (None, None)  # per group its (material, CLR0 per vertex or None) for brkv_table
            for pos, tri, info in got:
                gmat += [gcur] * (len(groups) - len(gmat))
                gcur = (None, None)
                if not tri or info["shape"] in vis_hide:
                    continue
                ents = [drw[d] for d in gtab_all.get((info["shape"], info["group"]), []) if d < len(drw)]
                if hide and ents and all(m is None and j in hide for j, m in ents):
                    continue
                used = sorted(set(tri))
                remap = {v: i for i, v in enumerate(used)}
                verts = [pos[3 * v:3 * v + 3] for v in used]
                # static: each vertex through its draw matrix (rigid shapes keep joint-local positions: LavaGeyser's
                # rings sit at their joints), the PNMTXIDX slot of the group's DRW1 table
                mats = None
                tab = gtab_all.get((info["shape"], info["group"]), [])
                if posed and tab:
                    at0 = info["at"].get(0)
                    d = [tab[min(info["keys"][v][at0[0]] // 3 if at0 else 0, len(tab) - 1)] for v in used]
                    mats = [posed[k] if k < len(posed) else np.eye(4) for k in d]
                    verts = [tuple(float(x) for x in (m[:3, :3] @ p + m[:3, 3])) for m, p in zip(mats, verts)]
                mat = shapes.get(info["shape"])
                if mat is not None and ((arc.stem, tex.material_name(b, bl[b"MAT3"], mat)) in DROP_MATERIALS or
                                        (drop and tex.material_name(b, bl[b"MAT3"], mat) in drop.split(","))):
                    continue
                pj_ = None
                if mat is not None:  # its Projmap textures at what this shape reads of them (tex.proj_texels), through
                    # the own-name BTK at rest (MapObjActor::init tryStartAllAnim): its end when played once (J3D loop
                    # 0), else frame 0 (CapsuleCage's 39 frames bring its Vanish ramp onto the cage)
                    mn_ = tex.material_name(b, bl[b"MAT3"], mat)
                    rest = {}
                    for c_, _ in tex.stage_coords(b, bl[b"MAT3"], mat) if anim_tex else ():
                        g_ = tex.coord_gen(b, bl[b"MAT3"], mat, c_)
                        hit = next((x for x in anim_tex["mats"] if g_ and x[0] == mn_ and x[1] == g_["slot"]), None)
                        if hit:
                            rest[g_["slot"]] = btk_matrix(hit, anim_tex["frames"] if anim_tex["loop"] == 0 else 0, g_["maya"])
                    pj_ = tex.proj_texels(b, bl[b"MAT3"], mat, texs, verts, rest)
                if pj_:
                    over = dict(over or {})
                    over[mn_] = dict(over.get(mn_, {}), proj_val=pj_)
                mt = tex.material_tex(b, bl[b"MAT3"], mat, bl.get(b"TEX1")) if mat is not None else None
                # Air's camera-lit alpha (tex.camera_alpha): VU1Air, per vertex its table (air_table, stats "_air")
                cam = tex.camera_alpha(b, bl[b"MAT3"], mat) if arc.stem in AIR and mat is not None else None
                air_rows = None
                get = geom.vtx1_attr(b, bl[b"VTX1"], mt["attr"]) if mt and mt["attr"] in info["at"] else None
                uvs = t = vfac = None
                gain, split = 1, True
                # a material whose rasterized colour is CLR0 (its TEV may use RAS other than as a factor: PeanutPlanet's
                # TEX x clamp(4 lerp(K, C0, RAS)), TicoFat's lerp(C1, TEX, RAS) + C0): per vertex the TEV with the
                # texture read as 1 at its own CLR0 (ras_colour), the texture the TEV at the group's mean CLR0 divided
                # by that factor there (exact when the TEV is TEX x f(RAS), near the mean otherwise)
                ras_mean = None
                if clr and 11 in info["at"] and mat is not None and tex.vertex_colour(b, bl[b"MAT3"], mat):
                    o11, w11 = info["at"][11]
                    vc = [clr(info["keys"][v][o11] if w11 == 1 else info["keys"][v][o11] << 8 | info["keys"][v][o11 + 1])
                          for v in used]
                    ras_mean = tuple(max(1, round(sum(c[k] for c in vc) / len(vc) / 8) * 8) for k in range(3))
                gcur = (mat, vc if ras_mean else None)
                # a sky dome's material as sky_passes' passes, each a group over the same triangles: h flat (opaque),
                # then each texture times its factor per vertex, added or subtracted, on its own coordinates: UVs
                # through the texture matrix (BTK: anim_btk), the view normal (VU1Env) or the screen (ViewProjmap:
                # VU1AirProj, render.c vproj_matrix)
                sp = sky and mat is not None and not skinned and sky_passes(
                    b, bl, mat, texs, over, tex.material_name(b, bl[b"MAT3"], mat), vc if ras_mean else None)
                gens = {c: tex.coord_gen(b, bl[b"MAT3"], mat, c) for c, *_ in sp["passes"]} if sp else {}
                if sp and all(g_ and (g_["proj"] is not None or g_["env"] and nget and 10 in info["at"] or
                                      g_["attr"] in info["at"] and (g_["mtx"] or g_["slot"] is None)) for g_ in gens.values()):
                    tri_, n_ = [remap[v] for v in tri], len(used)
                    rep = lambda L: L * n_ if len(L) == 1 else L
                    mn_ = tex.material_name(b, bl[b"MAT3"], mat)
                    first, todo, g0 = not sp["h"], [], len(groups)
                    if sp["h"]:
                        groups.append((verts, tri_, None, None, None, rep(sp["h"]), (0, 1, 255), False, 1))
                        stats.setdefault("_shape", []).append(info["shape"])
                    for c, x, rgba, add, sub in sp["passes"]:
                        g_ = gens[c]
                        if ("skypass", mat, c) not in ps2:
                            ps2[("skypass", mat, c)] = sky_tex(rgba, texs[x])
                        t_, uv_, nrm_, gain_, air_, bt = ps2[("skypass", mat, c)], [(0.0, 0.0)] * n_, False, 1, None, None
                        if g_["proj"] is not None:  # the screen: its SRT x qMtx on (X, Y, Z), the view's per draw
                            srt = np.eye(3)
                            srt[:2] = tex.projmap(b, bl[b"MAT3"], mat, g_["slot"], True)
                            pm = np.c_[np.diag([t_["u_scale"], t_["v_scale"], 1.0]) @ srt @ QMTX, np.zeros(3)]
                            t_ = dict(t_, proj=[float(v) for v in pm.reshape(-1)], vproj=1)
                            nrm_, gain_, air_ = [(0.0, 1.0, 0.0, 1.0)] * n_, 2, AIR_FLAT
                            bt = dict(slot=g_["slot"], maya=g_["maya"], mtx=tuple(srt[:2].tolist()))
                        elif g_["env"]:
                            t_ = dict(t_, env=[e * (t_["u_scale"], t_["v_scale"], 1.0)[i % 3] for i, e in enumerate(g_["env"])])
                            o, w = info["at"][10]
                            nrm_ = [nget(info["keys"][v][o] if w == 1 else info["keys"][v][o] << 8 | info["keys"][v][o + 1])
                                    for v in used]
                        else:
                            lget = geom.vtx1_attr(b, bl[b"VTX1"], g_["attr"])
                            o, w = info["at"][g_["attr"]]
                            uv_ = []
                            for v in used:
                                k = info["keys"][v]
                                su, sv = lget(k[o] if w == 1 else k[o] << 8 | k[o + 1])
                                if g_["mtx"]:
                                    (a0, a1, a2), (b0, b1, b2) = g_["mtx"]
                                    su, sv = a0 * su + a1 * sv + a2, b0 * su + b1 * sv + b2
                                uv_.append((su * t_["u_scale"], sv * t_["v_scale"]))
                            bt = g_ if g_["mtx"] else None
                        todo += [(kind, fac, uv_, t_, nrm_, gain_, air_, bt) for fac, kind in ((add, 2), (sub, 7)) if fac]
                    if sp["hneg"]:  # h < 0: subtracted last
                        todo.append((7, sp["hneg"], None, None, False, 1, None, None))
                    if first and not any(k == 2 for k, *_ in todo):  # nothing added: black underneath
                        groups.append((verts, tri_, None, None, None, (0, 0, 0), (0, 1, 255), False, 1))
                        stats.setdefault("_shape", []).append(info["shape"])
                        first = False
                    for kind, fac, uv_, t_, nrm_, gain_, air_, bt in sorted(todo, key=lambda x: x[0]):  # adds first
                        if anim_tex and bt:
                            e_ = btk_entry(anim_tex, mn_, bt, t_, len(groups))
                            if e_:
                                stats.setdefault("_btk", []).append(e_)
                        if air_:
                            stats.setdefault("_air", {})[len(groups)] = air_
                        groups.append((verts, tri_, uv_, t_, None, rep(fac), (0, 1, 255) if first else (kind, 0, 255),
                                       nrm_, gain_))
                        stats.setdefault("_shape", []).append(info["shape"])
                        first = False
                    # all but the last pass not dithered (assets: byte 14 bit 4, render.c add_nodither): the 16-bit
                    # frame's dither, once a pass, would pile up its bias and its columns' stripes
                    stats.setdefault("_nod", set()).update(range(g0, len(groups) - 1))
                    stats["sky_passes"] = stats.get("sky_passes", 0) + 1
                    continue
                # an environment-mapped texture (texgen from normals, tex.env_mtx): baked as any, its UVs made on VU1
                # from the view-space normal (VU1Env)
                env = mt["env"] if mt and mt.get("env") and nget and 10 in info["at"] and not get else None
                # an environment map added over a textured material (tex.env_layer: Dino, Tico's eyes): the base baked
                # without it, the layer a second, additive group (after this one)
                layer = (tex.env_layer(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, over)
                         if get and mat is not None and nget and 10 in info["at"] else None)
                # its textures on other coordinates (tex.layers: detail maps, masks, environment maps, scrolling
                # overlays) that this shape can draw: passes of their own after it, the base baked at their level.
                # Over a blended base only added / subtracted ones (a multiply or lerp would reach the frame behind)
                mlay = []
                if (get or env) and mat is not None and mt["tex"] < len(texs):
                    lk = (mt["tex"], mat)
                    if lk not in lay_cache:
                        lay_cache[lk] = tex.layers(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, mt["tex"], over,
                                                   (layer["coord"],) if layer else ())
                    kind0 = tex.material_blend(b, bl[b"MAT3"], mat)[0]
                    for L in lay_cache[lk]:
                        g = tex.coord_gen(b, bl[b"MAT3"], mat, L["coord"])
                        if g and (g["env"] and nget and 10 in info["at"] or
                                  g["attr"] in info["at"] and (g["mtx"] or g["slot"] is None) or
                                  g["proj"] is not None and not skinned) and (kind0 == 0 or L["kind"] in ("add", "sub")):
                            mlay.append((L, g))
                if (get or env) and mt["tex"] < len(texs):
                    # the material's TEV baked into its texture (tex.tev)
                    key = (mt["tex"], mat, ras_mean, tuple(L["coord"] for L, _ in mlay))
                    if key not in ps2:
                        x = texs[mt["tex"]]
                        binfo = {}
                        o2 = over
                        if layer:  # its env layer drawn apart: read as 0 here
                            o2 = dict(o2 or {})
                            o2[layer["name"]] = dict(o2.get(layer["name"], {}), zero_coord=layer["coord"])
                        if ras_mean:
                            mn = tex.material_name(b, bl[b"MAT3"], mat)
                            o2 = dict(o2 or {})
                            o2[mn] = dict(o2.get(mn, {}), mat=[c / 255 for c in ras_mean] + [1.0])
                        if mlay:
                            mn_ = tex.material_name(b, bl[b"MAT3"], mat)
                            o2 = dict(o2 or {})
                            o2[mn_] = dict(o2.get(mn_, {}), coord_val={L["coord"]: L["level"] for L, _ in mlay})
                        if cam:  # Air's camera-lit alpha (VU1Air): the TEV at R = 1, its table (air_table) per vertex
                            mn_ = tex.material_name(b, bl[b"MAT3"], mat)
                            o2 = dict(o2 or {})
                            o2[mn_] = dict(o2.get(mn_, {}), ras_a=1.0)
                            baked = (tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, mt["tex"], o2) * 255 + 0.5).astype(np.uint8)
                            airt[key] = air_table(b, bl, mat, texs, o2, mn_, cam, lfiles)
                        else:
                            baked = tex.bake(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, mt["tex"], o2, binfo)
                        kf = (sky and ras_mean and all(L["kind"] == "add" for L, _ in mlay) and
                              sky_const(b, bl, mat, texs, mt["tex"], o2, mn, [L["coord"] for L, _ in mlay]))
                        if kf:  # K + RAS x f: K a flat group underneath, this one f (ras_split holds K)
                            ras_split[key], baked = kf
                        elif ras_mean and not separable(b, bl, mat, texs, o2, mn):
                            ras_split[key] = False  # not TEX x f(RAS): baked at the mean, vertices CLR0 / mean
                        elif ras_mean:
                            ras_split[key] = True
                            g0 = np.maximum(tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, o2)[:3], 1 / 255)
                            baked = baked.copy()
                            baked[..., :3] = np.clip(baked[..., :3] / g0 + 0.5, 0, 255).astype(np.uint8)
                        ps2[key] = tex.to_ps2(baked, x["wrap_s"], x["wrap_t"], sky)
                        gains[key] = binfo.get("gain", 1)
                        if tex.names(b, bl[b"TEX1"] + tex.u32(b, bl[b"TEX1"] + 0x10))[mt["tex"]] in DUMMY_TEX:
                            ps2[key]["dummy"] = 1  # setupPrepareChangeDummyTexture: retargeted at run time
                    t = ps2[key]
                    air_rows = airt.get(key)
                    gain = gains[key]
                    split = ras_split.get(key, True)
                    if isinstance(split, tuple):  # sky_const's K: flat, underneath this group (drawn first)
                        groups.append((verts, [remap[v] for v in tri], None, None, None, split,
                                       tex.material_blend(b, bl[b"MAT3"], mat), False, 1))
                        stats.setdefault("_shape", []).append(info["shape"])
                    mname = tex.material_name(b, bl[b"MAT3"], mat)
                    tnames = tex.names(b, bl[b"TEX1"] + tex.u32(b, bl[b"TEX1"] + 0x10))
                    if (arc.stem in SKINNED_ARCS or arc.stem in MORPH_SKIN) and mname == "EyeLid_v":
                        # MarioActor::swapTextureInit: mario_eyeLid.0 .. .3 (open, half, shut), the blink's
                        # (updateBlink) swaps, baked through the same material (SWAP chunk kind 0)
                        alts = []
                        for d in (1, 2, 3):
                            if mt["tex"] + d >= len(texs) or tnames[mt["tex"] + d] != f"mario_eyeLid.{d}":
                                break
                            x2 = texs[mt["tex"] + d]
                            alts.append(tex.to_ps2(tex.bake(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, mt["tex"] + d,
                                                            over, {}), x2["wrap_s"], x2["wrap_t"], sky))
                        if alts:
                            t = dict(t, alts=alts)
                    elif mname in bt_tex and all(i < len(texs0) for i in bt_tex[mname]):
                        # its BTPs' images (runtime texture patterns), each baked through the material
                        alts = [tex.to_ps2(bake_as(b, bl, mat, texs, mt["tex"], texs0[i], over),
                                           texs0[i]["wrap_s"], texs0[i]["wrap_t"], sky) for i in bt_tex[mname]]
                        t = dict(t, alts=alts, swap_kind=0x80 | bt_order.index(mname))
                    elif arc.stem in SKINNED_ARCS and mname in ("Body1_v", "Cap_v") and mt["tex"] + 2 < len(texs):
                        # MarioActor::calcAnim: ColorChange.btp at frame 0 / 1 (Foo) / 2 (fire): Cap_v
                        # MarioCap.0 .. .2, Body1_v MarioBody.0 .. .2 (SWAP chunk kind 1)
                        alts = []
                        for d in (1, 2):
                            x2 = texs[mt["tex"] + d]
                            alts.append(tex.to_ps2(tex.bake(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, mt["tex"] + d,
                                                            over, {}), x2["wrap_s"], x2["wrap_t"], sky))
                        t = dict(t, alts=alts, swap_kind=1)
                    elif arc.stem == "AstroCore" and all(f"revival{k}.brk" in lfiles for k in range(7)) and \
                            mname in tex.brk(lfiles["revival0.brk"], 0):
                        # AstroCore::setStateBeforeGrow: Revival<n> (n the opened domes) at its end; its BRK (the core's
                        # colours: CoreMat lerps C0 / C1 by its texture, no scale of one bake) baked per n, SWAP kind 2,
                        # texture n + 1 (game.c update_astro_core)
                        alts = []
                        for k in range(7):
                            rb = lfiles[f"revival{k}.brk"]
                            ok = air_merge(over, tex.brk(rb, tex.u16(rb, rb.find(b"TRK1") + 0x0A)))
                            alts.append(tex.to_ps2(tex.bake(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, mt["tex"], ok, {}),
                                                   texs[mt["tex"]]["wrap_s"], texs[mt["tex"]]["wrap_t"], sky))
                        t = dict(t, alts=alts, swap_kind=2)
                if env and mt["tex"] < len(texs):  # rows s, t times the texture's UV scales
                    t = dict(t, env=[e * (t["u_scale"], t["v_scale"], 1.0)[i % 3] for i, e in enumerate(env)])
                    uvs = [(0.0, 0.0)] * len(used)
                    stats["env"] = stats.get("env", 0) + 1
                elif get and mt["tex"] < len(texs):
                    off, w = info["at"][mt["attr"]]
                    m = mt["mtx"]
                    if btk_pose:  # SimpleTextureSwitchChangeObj::changeTexture: setBtkFrameAndStop
                        hit = next((x for x in btk_pose[0]["mats"] if x[0] == tex.material_name(b, bl[b"MAT3"], mat) and
                                    x[1] == mt["slot"]), None)
                        if hit:
                            m = btk_matrix(hit, btk_pose[1], mt.get("maya", 0))
                    if digits is not None:  # MiniatureGalaxy::initPartsModel: the star count's digits as setTexMtx
                        d_ = {"StarNumber1": digits % 10, "StarNumber01": digits % 10, "StarNumber10": digits // 10,  # (and AstroCountDownPlate:
                              "StarNumber01_v_x": digits % 10, "StarNumber01_v_x(2)": digits // 10}  # setNumLeftStar)
                        d_ = d_.get(tex.material_name(b, bl[b"MAT3"], mat))  # (translation Y = digit x 0.1 only)
                        m = ((1.0, 0.0, 0.0), (0.0, 1.0, d_ * 0.1)) if d_ is not None else m
                    uvs = []
                    for v in used:
                        k = info["keys"][v]
                        su, sv = get(k[off] if w == 1 else k[off] << 8 | k[off + 1])
                        if m:
                            su, sv = (m[0][0] * su + m[0][1] * sv + m[0][2], m[1][0] * su + m[1][1] * sv + m[1][2])
                        uvs.append((su * t["u_scale"], sv * t["v_scale"]))
                    stats["projected"] = stats.get("projected", 0) + mt["projected"]
                    if anim_tex and m:
                        e = btk_entry(anim_tex, tex.material_name(b, bl[b"MAT3"], mat), mt, t, len(groups))
                        if e:
                            stats.setdefault("_btk", []).append(e)
                elif mt and mt["projected"] and arc.stem in SKY_ARCS and mt["tex"] < len(texs):
                    # ponytail: a sky's texture projected from vertex positions (texgen POS + texture matrix) gets
                    # spherical UVs from each vertex's direction instead (the stars tile SKY_TILES times around)
                    x = texs[mt["tex"]]
                    key = (mt["tex"], mat)
                    if key not in ps2:
                        baked = tex.bake(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, mt["tex"])
                        ps2[key] = tex.to_ps2(baked, x["wrap_s"], x["wrap_t"], sky)
                    t = ps2[key]
                    uvs = []
                    for vx, vy, vz in verts:
                        l = math.sqrt(vx * vx + vy * vy + vz * vz) or 1.0
                        su = (math.atan2(vz, vx) / (2 * math.pi) + 0.5) * SKY_TILES
                        sv = (math.asin(max(-1.0, min(1.0, vy / l))) / math.pi + 0.5) * SKY_TILES / 2
                        uvs.append((su * t["u_scale"], sv * t["v_scale"]))
                elif cam and arc.stem in PROJ_AIR and mat is not None:
                    # ProjectionMapAir: CloudsMat_v's cloud layers on the screen (ViewProjmap, PROJ_AIR). The layer that
                    # changes the TEV's colour most is baked through it (tex.tev on its texels, the other projected layer
                    # at its mean, R = 1: VU1Air's table does the rest); its s, t, q come from VU1AirProj (header proj:
                    # SRT x qMtx in texels, through the BTK's scroll and the view per draw, render.c vproj_matrix; the
                    # mean the shape reads of the other: proj_texels, still through the file's effect matrix). A
                    # texture on vertex UVs (TEX0: the
                    # alpha gradient) is read per vertex: its alpha in the normal's w (VU1AirProj multiplies the table's).
                    # ponytail: the other cloud layer at its mean colour (one texture per GS pass)
                    mn_ = tex.material_name(b, bl[b"MAT3"], mat)
                    sc = tex.stage_coords(b, bl[b"MAT3"], mat)
                    gens = {c: tex.coord_gen(b, bl[b"MAT3"], mat, c) for c, _ in sc}
                    vcoord = [(c, x) for c, x in sc if gens[c] and gens[c]["attr"] in info["at"] and gens[c]["proj"] is None]
                    o2 = dict(over or {})
                    o2[mn_] = dict(o2.get(mn_, {}), ras_a=1.0, coord_val={c: 1.0 for c, _ in vcoord})
                    best = None
                    for c, x in sc:
                        if gens[c] and gens[c]["proj"] is not None and x < len(texs):
                            bk = tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, x, o2)
                            sd = float(bk[..., :3].std())
                            if best is None or sd > best[0]:
                                best = (sd, c, x, bk)
                    if best:
                        _, c, x, bk = best
                        key = ("projair", x, mat)
                        if key not in ps2:
                            ps2[key] = tex.to_ps2((bk * 255 + 0.5).astype(np.uint8), texs[x]["wrap_s"], texs[x]["wrap_t"], sky)
                            airt[key] = air_table(b, bl, mat, texs, o2, mn_, cam, lfiles)
                        t = ps2[key]
                        srt = np.eye(3)  # ViewProjmap: on the screen (render.c vproj_matrix), as sky_passes'
                        srt[:2] = tex.projmap(b, bl[b"MAT3"], mat, gens[c]["slot"], True)
                        pm = np.c_[np.diag([t["u_scale"], t["v_scale"], 1.0]) @ srt @ QMTX, np.zeros(3)]
                        t = dict(t, proj=[float(v) for v in pm.reshape(-1)], vproj=1)
                        air_rows = airt[key]
                        uvs = [(0.0, 0.0)] * len(used)
                        vfac = [1.0] * len(used)
                        for c2, x2 in vcoord:  # its texel's alpha at each vertex's UV (nearest, repeating)
                            a2 = tex.texa(texs[x2])[..., 3].astype(np.float32) / 255
                            g2 = geom.vtx1_attr(b, bl[b"VTX1"], gens[c2]["attr"])
                            o2_, w2 = info["at"][gens[c2]["attr"]]
                            for i, v in enumerate(used):
                                k = info["keys"][v]
                                su, sv = g2(k[o2_] if w2 == 1 else k[o2_] << 8 | k[o2_ + 1])
                                h, w_ = a2.shape
                                vfac[i] *= float(a2[int(sv * h) % h, int(su * w_) % w_])
                        if anim_tex:  # sunsetair.btk / fineair.btk: the layer's SRT (anim_btk), after the divide
                            e = btk_entry(anim_tex, mn_, dict(slot=gens[c]["slot"], maya=gens[c]["maya"],
                                                               mtx=tex.projmap(b, bl[b"MAT3"], mat, gens[c]["slot"], True)),
                                          t, len(groups))
                            if e:
                                stats.setdefault("_btk", []).append(e)
                        stats["proj_air"] = stats.get("proj_air", 0) + 1
                else:
                    stats["untextured"] = stats.get("untextured", 0) + 1
                if t is None:
                    ras_mean = None  # untextured: the flat colour times CLR0 as before
                slots = cols = None
                if t is None and mat is not None and not skinned:  # untextured: the TEV's constant colour
                    cols = tuple(int(c * 255 + 0.5) for c in tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, over)[:3])
                    if cam:  # camera-lit: its textures (projected: ProjectionMapAir) at their mean, at R = 1
                        mn_ = tex.material_name(b, bl[b"MAT3"], mat)
                        o3 = dict(over or {})
                        o3[mn_] = dict(o3.get(mn_, {}), ras_a=1.0, env_mean=True)
                        cols = tuple(int(c * 255 + 0.5) for c in tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, o3)[:3])
                        air_rows = air_table(b, bl, mat, texs, over, mn_, cam, lfiles)
                if not skinned and clr and 11 in info["at"] and mat is not None and (
                        tex.vertex_colour(b, bl[b"MAT3"], mat) or tex.mat_vertex(b, bl[b"MAT3"], mat)):
                    # unlit, coloured per vertex (VROrbit's cloud layers fade to black): CLR0 times the flat colour;
                    # lit with CLR0 as material colour (tex.mat_vertex: QuestionCoin, TreasureSpot): the same, VU1
                    # multiplies it by the light as GX does (skinned groups keep CLR0 below)
                    o, w = info["at"][11]
                    flat = cols or (255, 255, 255)
                    cols = [tuple(f * c // 255 for f, c in zip(flat, clr(info["keys"][v][o] if w == 1 else
                                                                          info["keys"][v][o] << 8 | info["keys"][v][o + 1])))
                            for v in used]
                if skinned:
                    at = info["at"]
                    slots = [info["keys"][v][at[0][0]] // 3 if 0 in at else 0 for v in used]
                    # untextured: the TEV's constant colour (Tico's yellow), times CLR0 when it has one
                    flat = (tuple(int(c * 255 + 0.5) for c in tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, over)[:3])
                            if t is None and mat is not None else None)
                    if clr and 11 in at:
                        o, w = at[11]
                        cols = [clr(info["keys"][v][o] if w == 1 else info["keys"][v][o] << 8 | info["keys"][v][o + 1])
                                for v in used]
                        if flat:
                            cols = [tuple(f * c // 255 for f, c in zip(flat, cv[:3])) + tuple(cv[3:]) for cv in cols]
                    elif flat:
                        cols = [flat] * len(used)
                    gtab.append(tables[(info["shape"], info["group"])])
                blend = tex.material_blend(b, bl[b"MAT3"], mat) if mat is not None else (0, 1, 255)
                ind_layer = False
                if mat is not None and tex.samples_named(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), "IndDummy", over):
                    # the screen behind, through its TEV's tint (CrystalCage's IndTex refracts a screen copy): kind 3,
                    # the frame buffer times the tint's mean. ponytail: no bend (indirect texture), one grey tint
                    tint = tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, over)[:3]
                    mb = blend  # (the material's own: an additive one is kind 5 below)
                    blend = (3, blend[1], max(0, min(255, round(255 * float(sum(tint)) / 3))))
                    t, uvs, cols = None, None, None if skinned else (255, 255, 255)
                    mn = tex.material_name(b, bl[b"MAT3"], mat)
                    if brk_c0(lfiles, mn) is not None:
                        # C0 x (1 + the screen) (InvincibleMario's stage 0, its C0 a BRK's: brkc_chunk): kind 4, the
                        # frame buffer x C0's mean + C0 (the vertex colour the engine sets each frame). ponytail: the
                        # screen tinted by the mean, not per channel (no frame buffer copy to modulate)
                        o0 = dict(over or {})
                        o0[mn] = dict(o0.get(mn, {}), tex_level=0.0)
                        c0 = tex.tev(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, None, o0)[:3]
                        blend = (4, blend[1], max(0, min(255, round(255 * float(sum(c0)) / 3))))
                        cols = [tuple(int(c * 255 + 0.5) for c in c0)] * len(used)
                        if nget and 10 in info["at"]:  # its env stage (PREV + 1 x TEXC): the additive layer below
                            layer = tex.env_layer(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, over)
                            if layer:
                                layer = dict(layer, k=np.ones(3, np.float32))
                                ind_layer = True
                    elif mb[0] == 2:
                        # an additive one (MarioFreezeIce's HiLightMat: the screen x RAS x its stage's scale added, then
                        # an env map): kind 5, the frame buffer x (1 + FIX) (FIX the screen term's factor, at most 2),
                        # and its env stage the additive layer below
                        off = lambda k: bl[b"MAT3"] + tex.u32(b, bl[b"MAT3"] + k)
                        e = off(0x0C) + tex.u16(b, off(0x10) + 2 * mat) * 0x14C
                        st0 = b[off(0x5C) + 20 * tex.u16(b, e + 0xE4):][:20]
                        sc = {0: 1.0, 1: 2.0, 2: 4.0, 3: 0.5}[st0[7] & 3]
                        blend = (5, blend[1], max(0, min(255, round(128 * sc * float(sum(tint)) / 3))))
                        if nget and 10 in info["at"]:
                            layer = tex.env_layer(b, bl[b"MAT3"], mat, bl.get(b"TEX1"), texs, over)
                            ind_layer = bool(layer)
                # per-vertex normals for lit materials (lit by the engine, vu_groups), False for unlit ones, None: lit
                # without normals (face normals)
                nrm = None
                if (mat is None or not tex.lit(b, bl[b"MAT3"], mat)) and not (t and t.get("env")) and not air_rows:
                    nrm = False
                elif nget and 10 in info["at"]:
                    o, w = info["at"][10]
                    nrm = [nget(info["keys"][v][o] if w == 1 else info["keys"][v][o] << 8 | info["keys"][v][o + 1])
                           for v in used]
                    if mats:
                        nrm = [tuple(float(x) for x in skin.unit(m[:3, :3] @ n)) for m, n in zip(mats, nrm)]
                if vfac and nrm is None and air_rows is AIR_FLAT:  # a normal-less sky layer: its table is flat
                    nrm = [(0.0, 1.0, 0.0)] * len(vfac)
                if vfac and nrm:  # VU1AirProj: the vertex's alpha factor in its normal's w
                    nrm = [tuple(n_[:3]) + (f_,) for n_, f_ in zip(nrm, vfac)]
                if ras_mean and isinstance(cols, list) and isinstance(split, tuple):
                    blend = (2, 0, 255)  # sky_const: RAS x f added over K, CLR0 as it is (its layers too)
                elif ras_mean and isinstance(cols, list) and split:  # per vertex the TEV's factor at its CLR0 (ras_colour)
                    mn = tex.material_name(b, bl[b"MAT3"], mat)
                    cols = [ras_colour(b, bl, mat, texs, over, mn, cv) + tuple(c[3:]) for cv, c in zip(vc, cols)]
                elif ras_mean and isinstance(cols, list):  # baked at the mean: CLR0 / mean left (at most 1)
                    cols = [tuple(min(255, c[k] * 255 // ras_mean[k]) for k in range(3)) + tuple(c[3:]) for c in cols]
                if air_rows:  # its table by group (assets: lit byte 3); gain 2: colours stored x 1 as unlit (vu_groups)
                    stats.setdefault("_air", {})[len(groups)] = air_rows
                    gain = 2
                rim = (rim_fit(b, bl, mat, texs, over) if RIM and not skinned and t is not None and uvs and nrm is False and
                       not t.get("env") and not t.get("layer") and blend[0] == 0 and mat is not None and nget and
                       10 in info["at"] else None)
                if rim:  # VU1RimStrip (assets: strip 4): per vertex its normal, w its material alpha (RASA's factor)
                    o, w = info["at"][10]
                    m3_ = bl[b"MAT3"]
                    e_ = m3_ + tex.u32(b, m3_ + 0x0C) + tex.u16(b, m3_ + tex.u32(b, m3_ + 0x10) + 2 * mat) * 0x14C
                    mc_ = tex.u16(b, e_ + 8)
                    ra = b[m3_ + tex.u32(b, m3_ + 0x20) + 4 * mc_ + 3] / 255 if mc_ != 0xFFFF else 1.0
                    if rim[4] and clr and 11 in info["at"]:  # GX_SRC_VTX: CLR0's alpha
                        o11, w11 = info["at"][11]
                        ra = [clr(info["keys"][v][o11] if w11 == 1 else info["keys"][v][o11] << 8 | info["keys"][v][o11 + 1])[3] / 255
                              for v in used]
                    nrm = [tuple(nget(info["keys"][v][o] if w == 1 else info["keys"][v][o] << 8 | info["keys"][v][o + 1])) +
                           (ra[i] if isinstance(ra, list) else ra,) for i, v in enumerate(used)]
                    stats.setdefault("_rim", {})[len(groups)] = rim[:4]
                    t = dict(t, tfx=3)  # TEX0 TFX HIGHLIGHT2 (its own TEXT entry)
                    gain = 2  # colours stored x 1 as unlit (vu_groups)
                lm = tex.light_mask(b, bl[b"MAT3"], mat) if mat is not None and nrm is not False else 3
                am = (tex.chan_ambient(b, bl[b"MAT3"], mat) if mat is not None and nrm is not False and
                      arc.stem not in PLAYER_AMB else None)
                if am == "vtx":  # ambSrc GX_SRC_VTX: CLR0, from the stored vertex colours (vu_groups: CLR0 x gain / 2, x
                    # 0x80 / 255 if textured or skinned) x w: 2 CLR0 (VU mem 13's units)
                    am = ((0.0, 0.0, 0.0, 4 / ((0x80 if t is not None or slots is not None else 255) * gain))
                          if tex.mat_vertex(b, bl[b"MAT3"], mat) else None)
                elif am:  # the register's (r, g, b) x 2 / 255 (VU mem 13 as send_light's: the channel's 0..1 doubled)
                    am = tuple(2 * c / 255 for c in am) + (0.0,)
                if am:  # the material's ambient (its MDL3 loads it over the area's): header byte 14 bit 2, assets
                    stats.setdefault("_amb", {})[len(groups)] = am
                lrim = (lit_rim_fit(b, bl, mat, texs, mt["tex"] if mt else None, over, gain) if RIM_LIT and am and
                        t is not None and not t.get("env") and not air_rows and not rim else None)
                if lrim:  # VU1LitRim / VU1SkinLitRim (assets: header byte 14 bit 3), the GS adds its alpha (HIGHLIGHT2)
                    stats.setdefault("_lrim", {})[len(groups)] = lrim
                    t = dict(t, tfx=3)
                if lm & 3 != 3:  # GX_LIGHT0 / 1 out of its light mask (RockBreak, SignBoard: light 0 only): header byte 14
                    stats.setdefault("_loff", {})[len(groups)] = ~lm & 3
                cm = tex.cull_mode(b, bl[b"MAT3"], mat) if mat is not None else 0
                if cm in (1, 2):  # GX's cull (assets: header byte 15), kept for screen models only (the return)
                    stats.setdefault("_cull", {})[len(groups)] = cm
                groups.append((verts, [remap[v] for v in tri], uvs, t, slots, cols, blend, nrm, gain))
                stats.setdefault("_shape", []).append(info["shape"])  # (bvas_entries: its shape's visibility)
                if rim and rim[5] is not None:  # a tinted rim: its grey part here, the rest a pass after it
                    r0, tg, r1 = rim_tint_group(groups[-1], rim)
                    stats["_rim"][len(groups) - 1] = r0[:4]
                    stats["_rim"][len(groups)] = r1[:4]
                    groups.append(tg)
                    stats["_shape"].append(info["shape"])
                if layer and (t is not None or ind_layer) and layer["tex"] < len(texs):
                    lkey = ("layer", layer["tex"], mat)
                    if lkey not in ps2:
                        x = texs[layer["tex"]]
                        lt = x["rgba"].astype(np.float32)
                        lt[..., :3] = np.clip(lt[..., :3] * layer["k"], 0, 255)
                        lt[..., 3] = 255  # added whole (K x TEXC): no texture alpha, the blend's FIX 1
                        ps2[lkey] = tex.to_ps2(lt.astype(np.uint8), x["wrap_s"], x["wrap_t"], sky)
                    lt = ps2[lkey]
                    lt = dict(lt, layer=True,
                              env=[e * (lt["u_scale"], lt["v_scale"], 1.0)[i % 3] for i, e in enumerate(layer["env"])])
                    ln = nrm if isinstance(nrm, list) else None
                    if ln is None:  # an unlit material's normals, for the layer only
                        o, w = info["at"][10]
                        ln = [nget(info["keys"][v][o] if w == 1 else info["keys"][v][o] << 8 | info["keys"][v][o + 1])
                              for v in used]
                        if mats:
                            ln = [tuple(float(x) for x in skin.unit(m_[:3, :3] @ n)) for m_, n in zip(mats, ln)]
                    stats.setdefault("_shape", []).append(info["shape"])
                    # K = RASC on a CLR0 material (BroadBeanPlanetB's BeanFace: PREV + RASC x TEXC): its CLR0 too
                    lc = vc if layer.get("ras") and ras_mean else None
                    groups.append((verts, [remap[v] for v in tri], [(0.0, 0.0)] * len(used), lt, slots, lc,
                                   (2, 0, 255), ln, 1))
                    if skinned:
                        gtab.append(tables[(info["shape"], info["group"])])
                    stats["env_layer"] = stats.get("env_layer", 0) + 1
                for L, g in mlay if t is not None else ():  # tex.layers' passes, each a group over the same triangles
                    x = texs[L["tex"]]
                    pkey = ("mlayer", mat, L["coord"], L["kind"])
                    if pkey not in ps2:
                        ps2[pkey] = tex.to_ps2(L["rgba"], x["wrap_s"], x["wrap_t"], sky)
                    lt, luv, ln = dict(ps2[pkey], layer=True), None, False
                    if g["env"]:  # normal texgen: UVs on VU1 from the view-space normal (VU1Env)
                        lt = dict(lt, env=[e * (lt["u_scale"], lt["v_scale"], 1.0)[i % 3] for i, e in enumerate(g["env"])])
                        luv = [(0.0, 0.0)] * len(used)
                        o, w = info["at"][10]
                        ln = [nget(info["keys"][v][o] if w == 1 else info["keys"][v][o] << 8 | info["keys"][v][o + 1])
                              for v in used]
                        if mats:
                            ln = [tuple(float(x) for x in skin.unit(m_[:3, :3] @ n)) for m_, n in zip(mats, ln)]
                    elif g["attr"] in info["at"]:  # its own UV set through its texture matrix (BTK: anim_btk)
                        lget = geom.vtx1_attr(b, bl[b"VTX1"], g["attr"])
                        o, w = info["at"][g["attr"]]
                        m2 = g["mtx"]
                        luv = []
                        for v in used:
                            k = info["keys"][v]
                            su, sv = lget(k[o] if w == 1 else k[o] << 8 | k[o + 1])
                            if m2:
                                su, sv = (m2[0][0] * su + m2[0][1] * sv + m2[0][2], m2[1][0] * su + m2[1][1] * sv + m2[1][2])
                            luv.append((su * lt["u_scale"], sv * lt["v_scale"]))
                        if anim_tex and m2:
                            be = btk_entry(anim_tex, tex.material_name(b, bl[b"MAT3"], mat), g, lt, len(groups))
                            if be:
                                stats.setdefault("_btk", []).append(be)
                    else:  # projected from positions (Projmap): uv = (s, t) / q per vertex
                        luv = []
                        for p in verts:
                            s_, t_, q_ = g["proj"] @ np.array([p[0], p[1], p[2], 1.0])
                            q_ = q_ if abs(q_) > 1e-6 else 1e-6
                            luv.append((s_ / q_ * lt["u_scale"], t_ / q_ * lt["v_scale"]))
                    stats.setdefault("_shape", []).append(info["shape"])
                    groups.append((verts, [remap[v] for v in tri], luv, lt, slots,
                                   cols if isinstance(split, tuple) and ras_mean else None,  # sky_const: x CLR0
                                   (LAYER_BLEND[L["kind"]], 0, 255), ln, 1))
                    if skinned:
                        gtab.append(tables[(info["shape"], info["group"])])
                    stats["layers"] = stats.get("layers", 0) + 1
            gmat += [gcur] * (len(groups) - len(gmat))
            if arc.stem in ASTRO_REVIVAL and "revival.brk" in lfiles and not skinned:
                stats["_brkv"] = brkv_table(b, bl, texs, gmat, lfiles["revival.brk"])
            if arc.stem in BRKS_SKINNED and skinned:  # each of its BRKs (MR::startBrk), a sample every BRKS_STEP frames
                stats["_brks"] = [(n[:-4], d[d.find(b"TRK1") + 8] in (2, 4), brkv_table(b, bl, texs, gmat, d, BRKS_STEP, bind=True))
                                  for n, d in sorted(lfiles.items()) if n.endswith(".brk")]
            if skinned:
                sk = skin_entry(b, bl, gtab, COLL_JOINT.get(arc.stem, "Move"))
        elif n.endswith(".kcl"):
            kcls[n.split("/")[-1]] = b
    if not groups and arc.stem in TEX_ONLY:  # TEX_ONLY: its texture in an empty group
        bti = next(v for k, v in files.items() if k.lower().rsplit("/", 1)[-1] == arc.stem.lower() + ".bti")
        groups.append(([], [], [], tex.to_ps2(np.ascontiguousarray(jpa.decode_bti(bti)), bti[6], bti[7]), None, None,
                       (1, 1, 255), False, 1))
    for kn in list(kcls):  # each prism's attribute resolved through its .pa (kcl_codes)
        kcls[kn] = kcl_codes(kcls[kn], next((v for k, v in files.items() if k.lower().split("/")[-1] == kn[:-4] + ".pa"), b""))
    # the model's own collision: <archive>.kcl, else the first that is not a MoveLimit boundary (PuffballPlanetA lists
    # movelimit.kcl first: its ground was a missing invisible wall)
    kcl = kcls.get(KCL_MAIN.get(arc.stem, "")) or kcls.get(arc.stem.lower() + ".kcl") or kcls.get({"BossStinkBug": "body.kcl"}.get(arc.stem, "")) or next((v for k, v in kcls.items() if not k.startswith("movelimit")), None)
    if arc.stem in JOINT_KCL_ONLY:  # no collision at the model: only its joint parts (KCL_PARTS)
        kcl = None
    if kcl and arc.stem in POSE and pose_world:  # its parts' collisions at their posed joints, one KCL
        tris = kcl_tris(kcl)
        for kn, jn in POSE[arc.stem][1].items():
            w = pose_world[jn]
            tris += [tuple(w[:3, :3] @ v + w[:3, 3] for v in t[:3]) + (t[3],) for t in kcl_tris(kcls[kn])]
        kcl = kcl_build(tris, struct.unpack_from(">f", kcl, 0x10)[0])
    if kcl and arc.stem in KCL_JOINT:  # collision placed at a joint (initCollisionParts with its joint matrix)
        mb = next(v for k, v in files.items() if k.lower().endswith((".bdl", ".bmd")))
        bl = tex.blocks(mb)
        js = skin.joints(mb, bl)
        w = skin.world(js)[[j["name"] for j in js].index(KCL_JOINT[arc.stem])]
        kcl = kcl_shift(kcl, [float(x) for x in w[:3, 3]])
    if not any(g[6][0] == 3 for g in groups):
        # ponytail: GX's cull mode only in a model with a screen group (render.c screen_model: HeavensDoorInsideCage's
        # CrystalBackFace, whose near side the GS would draw over IndMat), and only on VU1Tex groups (assets); the rest
        # stays two-sided as the GS draws it. Everywhere would need the VU1Strip / Lit / Env programs culling too
        stats.pop("_cull", None)
    for gi, cm in stats.get("_cull", {}).items():  # GX_CULL_FRONT: wound the other way round, culled as BACK
        if cm == 1:
            g = groups[gi]
            groups[gi] = g[:1] + ([g[1][i + (0, 2, 1)[i % 3] - i % 3] for i in range(len(g[1]))],) + g[2:]
    return groups, kcl, sk


def skin_entry(b, bl, gtab, coll="Move"):
    """SKIN chunk entry (after the model name): u16 njoints, ndrw, ngroups, nmix; joints {s16 parent, u16 pad (1: the Move joint),
    f32 scale[3], rot[3] (radians), trans[3]} (bind pose locals); drw {u16 first, u16 count} (count 0: rigid, first =
    joint; else a run of mix entries); mix {u16 joint, u16 pad, f32 weight, f32 invbind[3][4]}; groups {u8 nmat,
    u8 drw[11]} (skin.py)."""
    js, dr = skin.joints(b, bl), skin.draw_entries(b, bl)
    out, drw, mix = bytearray(), bytearray(), bytearray()
    nmix = 0
    for j, m in dr:
        if m is None:
            drw += struct.pack("<HH", j, 0)
        else:
            drw += struct.pack("<HH", nmix, len(m))
            for jj, w, ib in m:
                mix += struct.pack("<HHf12f", jj, 0, w, *ib[:3, :].reshape(-1))
                nmix += 1
    assert all(len(t) <= 11 and max(t) < 256 for t in gtab), "matrix table does not fit u8[11]"
    out += struct.pack("<4H", len(js), len(dr), len(gtab), nmix)
    for j in js:
        out += struct.pack("<hH9f", j["parent"], j["name"] == coll, *j["scale"], *j["rot"], *j["trans"])  # pad 1: MapObjActor's collision joint
    out += drw + mix
    for t in gtab:
        out += struct.pack("<B11B", len(t), *(list(t) + [0] * (11 - len(t))))
    return bytes(out) + b"\0" * (-len(out) % 4)


def anim_clip(bck):
    """BCK (ANK1) -> little-endian clip: {u16 frame_max, u8 attribute (loop mode), u8 dec_shift, u16 njoints,
    u16 nscale, u16 nrot, u16 ntrans, 4 pad}, njoints x 3 axes x {scale, rot, trans} x {u16 count, u16 offset,
    u16 type} (J3DAnmTransformKeyTable), then f32 scale[nscale], s16 rot[nrot] (pad to 4), f32 trans[ntrans].
    Offsets in the ANK1 block (J3DAnmLoader.cpp:303-313, J3DAnimation.hpp:306-317) are from the block start."""
    k = 0x20
    assert bck[k:k + 4] == b"ANK1", bck[k:k + 4]
    attr, shift = bck[k + 8], bck[k + 9]
    fmax, nj, ns, nr, nt = struct.unpack_from(">h4H", bck, k + 0xA)
    tab, so, ro, to = (k + B.u32(bck, k + x) for x in (0x14, 0x18, 0x1C, 0x20))
    table = struct.unpack_from(f">{nj * 27}H", bck, tab)
    out = struct.pack("<HBBHHHH4x", fmax, attr, shift, nj, ns, nr, nt) + struct.pack(f"<{nj * 27}H", *table)
    out += b"\0" * (-len(out) % 4)
    out += struct.pack(f"<{ns}f", *struct.unpack_from(f">{ns}f", bck, so))
    rot = struct.pack(f"<{nr}h", *struct.unpack_from(f">{nr}h", bck, ro))
    out += rot + b"\0" * (-len(rot) % 4)
    out += struct.pack(f"<{nt}f", *struct.unpack_from(f">{nt}f", bck, to))
    return out


def kcl_codes(b, pa):
    """Big-endian KCL with each prism's attribute (a row of its .pa, KCollisionServer / CollisionCode.cpp) replaced by
    that row's codes: Floor_code in bits 0-5 (34 the most in the game), Wall_code in 6-9, Camera_through in bit 10,
    Sound_code in 11-14 (15 the most; game.c KCL_SOUND). A KCL without a .pa keeps 0 (Normal)."""
    out = bytearray(b)
    cols = [B.bcsv_column(pa, f) for f in ("Floor_code", "Wall_code", "Camera_through", "Sound_code")]
    pos, nrm, prism, octree = struct.unpack_from(">4I", b, 0)
    for o in range(prism + 0x10, octree, 0x10):
        at = struct.unpack_from(">H", b, o + 0xE)[0]
        f, w, c, snd = (col[at] if at < len(col) and isinstance(col[at], int) else 0 for col in cols)
        struct.pack_into(">H", out, o + 0xE, (f & 0x3F) | (w & 0xF) << 6 | (c & 1) << 10 | (snd & 0xF) << 11)
    return bytes(out)


def kcl_tris(b):
    """Big-endian KCL -> [(a, b, c, attribute)] (numpy vertices), each prism back to its triangle: a its position, the
    other two where the edges through a (normals n0, n1, in the face plane) meet the opposite edge (n2, at height)."""
    pos, nrm, prism, octree = struct.unpack_from(">4I", b, 0)
    v = lambda off, i: np.array(struct.unpack_from(">3f", b, off + 12 * i))
    out = []
    for o in range(prism + 0x10, octree, 0x10):
        h, pi, fi, e0, e1, e2, at = struct.unpack_from(">f6H", b, o)
        a, fn, n2 = v(pos, pi), v(nrm, fi), v(nrm, e2)
        ends = []
        for e in (e0, e1):
            d = np.cross(v(nrm, e), fn)
            k = d @ n2
            if abs(k) < 1e-9:
                break
            ends.append(a + d * (h / k))
        if len(ends) == 2:
            out.append((a, ends[1], ends[0], at))  # n0's edge is a-c, n1's a-b (the face normal (b-a) x (c-a))
    return out


def kcl_build(tris, thickness=40.0):
    """[(a, b, c, attribute)] -> big-endian KCL (the layout kcl_to_le reads): one root block (xshift = xyshift = -1)
    whose list holds every prism; edge normals point out (n0 edge a-c, n1 edge a-b, n2 edge b-c at height). ponytail:
    no octree subdivision, for small collisions (a joint's part); split blocks if a big one is ever built this way"""
    pts, nrms, prisms = [], [], []
    def idx(lst, x):
        lst.append(tuple(float(c) for c in x))
        return len(lst) - 1
    for a, b, c, at in tris:
        a, b, c = (np.asarray(x, float) for x in (a, b, c))
        fn = np.cross(b - a, c - a)
        if np.linalg.norm(fn) < 1e-6:
            continue
        fn /= np.linalg.norm(fn)
        n0, n1, n2 = (x / np.linalg.norm(x) for x in (np.cross(fn, c - a), np.cross(b - a, fn), np.cross(c - b, fn)))
        prisms.append((float((b - a) @ n2), idx(pts, a), idx(nrms, fn), idx(nrms, n0), idx(nrms, n1), idx(nrms, n2), at))
    allp = np.array([x for t in tris for x in t[:3]], float)
    lo = allp.min(0) - 1.0
    ext = float((allp.max(0) + 1.0 - lo).max())
    shift = max(1, int(math.ceil(math.log2(max(ext, 2.0)))))
    mask = ~((1 << shift) - 1)
    hdr = 0x38
    pos_off = hdr
    nrm_off = pos_off + 12 * len(pts)
    prism_off = nrm_off + 12 * len(nrms) - 0x10  # prisms are 1-based: index 0 sits at prismOffset
    body = b"".join(struct.pack(">3f", *x) for x in pts) + b"".join(struct.pack(">3f", *x) for x in nrms)
    body += b"".join(struct.pack(">f6H", *pr) for pr in prisms)
    oct_off = hdr + len(body)
    lst = struct.pack(f">{len(prisms) + 2}H", 0, *range(1, len(prisms) + 1), 0)  # first u16 never read, 0 ends it
    octree = struct.pack(">I", 0x80000000 | 4) + lst  # the root: a list 4 bytes on (offset from the node)
    head = struct.pack(">4If3f6i", pos_off, nrm_off, prism_off, oct_off, thickness, *lo, mask, mask, mask, shift, -1, -1)
    return head + body + octree


def kcl_selftest():
    tris = [((0, 0, 0), (100, 0, 0), (0, 0, -100), 3), ((0, 0, 0), (0, 0, -100), (-100, 50, 0), 1)]
    back = kcl_tris(kcl_build(tris))
    assert len(back) == 2
    for (a, b, c, at), (x, y, z, w) in zip(tris, back):
        assert at == w and np.allclose(a, x, atol=1e-3)
        assert {tuple(np.round(b, 2)), tuple(np.round(c, 2))} == {tuple(np.round(y, 2)), tuple(np.round(z, 2))}
    print("kcl selftest ok")


def kcl_shift(b, d):
    """Big-endian KCL moved by d: its positions and its octree's min corner (the octree is relative to min)."""
    out = bytearray(b)
    pos, nrm = struct.unpack_from(">2I", b, 0)
    for o in list(range(pos, nrm, 12)) + [0x14]:
        struct.pack_into(">3f", out, o, *(a + c for a, c in zip(struct.unpack_from(">3f", b, o), d)))
    return bytes(out)


def kcl_to_le(b):
    """KCL big-endian -> little-endian, same layout (Petari KCollision.hpp:9-41, KCollision.cpp searchBlock):
    header 14 words; pos and normal arrays (f32); prisms from prismOffset+0x10 (1-based), 0x10 each {f32 height,
    u16 pos, nrm, edge0..2, attribute}; octree: a root grid of s32, each >= 0 = offset (from the current node) to 8
    child s32, < 0 = (value & 0x7FFFFFFF) offset to a u16 prism list whose entries after the first run until 0."""
    out = bytearray(b)
    sw32 = lambda o: out.__setitem__(slice(o, o + 4), b[o:o + 4][::-1])
    sw16 = lambda o: out.__setitem__(slice(o, o + 2), b[o:o + 2][::-1])
    pos, nrm, prism, octree = struct.unpack_from(">4I", b, 0)
    xmask, ymask, zmask, shift, xshift, xyshift = struct.unpack_from(">6i", b, 0x20)
    for o in range(0, 0x38, 4):
        sw32(o)
    for o in range(pos, prism + 0x10, 4):   # positions then normals, all f32
        sw32(o)
    for o in range(prism + 0x10, octree, 0x10):
        sw32(o)
        for k in range(6):
            sw16(o + 4 + 2 * k)
    blocks = lambda m: ((~m & 0xFFFFFFFF) >> shift) + 1   # root cells along an axis (mask = ~(extent - 1))
    root = 1 if xshift == -1 and xyshift == -1 else blocks(xmask) * blocks(ymask) * blocks(zmask)
    seen_nodes, seen_lists, seen_words = set(), set(), set()
    todo = [(octree, root)]
    while todo:
        base, count = todo.pop()
        if base in seen_nodes:
            continue
        seen_nodes.add(base)
        for i in range(count):
            e = base + 4 * i
            v = struct.unpack_from(">i", b, e)[0]
            if e not in seen_words:
                seen_words.add(e)
                sw32(e)
            if v >= 0:
                todo.append((base + v, 8))
            else:
                # a list's first u16 is never read (KCollision.cpp: while (*++prismList)) and may be the low half of
                # a node word (AssemblyBlockPartsB): left alone. Lists overlap, so each u16 swaps once
                o = base + (v & 0x7FFFFFFF) + 2
                while True:
                    if o not in seen_lists:
                        seen_lists.add(o)
                        sw16(o)
                    if struct.unpack_from(">H", b, o)[0] == 0:
                        break
                    o += 2
    return bytes(out)


LIGHT_TYPES = json.loads((Path(__file__).resolve().parent / "light_types.json").read_text())
BASE_COLOUR = {"Coin": (240, 208, 48), "PurpleCoin": (176, 80, 240), "StarPiece": (96, 208, 240),
               "Kuribo": (144, 80, 32)}


# pixels per world unit at depth 1: render.c's fovy 45 over 448 lines (f = 224 / tan 22.5), geometric mean of the
# horizontal and the half-height vertical scale (224 drawn lines)
LOD_F = 224 / math.tan(math.radians(22.5)) / math.sqrt(2)


def lod_k(sums):
    """GS TEX1 K (1/16 units) of a texture from lod_sums over every group using it: the GS takes LOD = log2(depth) +
    K, and texels per pixel = density * depth / LOD_F, density = area-weighted texels per model unit (ponytail:
    instance scale 1, fovy 45, one K per texture)."""
    num, den = sums
    if not num or not den:
        return 0
    return max(-2048, min(2047, round(16 * math.log2(num / den / LOD_F))))


def lod_sums(verts, tris, uvs, t):
    """(sum of sqrt(texel area * model area), sum of model area) over the triangles: lod_k's density terms."""
    num = den = 0.0
    for i in range(0, len(tris), 3):
        a, b, c = (verts[tris[i + k]] for k in range(3))
        e1, e2 = [b[j] - a[j] for j in range(3)], [c[j] - a[j] for j in range(3)]
        pa = math.sqrt(sum(x * x for x in (e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2],
                                           e1[0] * e2[1] - e1[1] * e2[0]))) / 2
        (u0, v0), (u1, v1), (u2, v2) = (uvs[tris[i + k]] for k in range(3))
        ua = abs((u1 - u0) * (v2 - v0) - (u2 - u0) * (v1 - v0)) / 2 * t["w"] * t["h"]
        num += math.sqrt(ua * pa)
        den += pa
    return num, den


UV_ONE = 4096  # UVs as s16 with 12 fraction bits (VU1 itof12): -8 .. +8 per triangle


def pos_scale(groups):
    """Quantisation step of a model's s16 positions: the largest coordinate maps to 32767."""
    m = max((abs(c) for verts, *_ in groups for v in verts for c in v), default=1.0)
    return (m or 1.0) / 32767.0


def vu_groups(groups, base, stats=None, qs=1.0):
    """Indexed groups -> [(pos s16x4, colour u8x4, uv s16x2, normal s8x4 or b"")] per group. Lit materials (normals
    list, or None: face normals) are lit on VU1 (render.c): their colour is stored x gain / 2 (the engine multiplies
    by 2 x the light, clamped at 2) with the unit normal x 127 per vertex; unlit ones keep k = 1.
    Positions are x, y, z in steps of qs (the engine folds qs into the matrix) and w = 7 * matrix slot (0: static).
    Textured groups get grey 0x80 * k (the GS modulates: 0x80 = 1.0), untextured ones base * k. Each triangle's UVs
    are shifted by whole repeats towards 0 on repeating axes so they fit s16; triangles still wider than 8 repeats
    are clamped and counted in stats["uv_clamped"]. Colour and UV arrays are padded to 16 bytes (DMA)."""
    pad = lambda x: bytes(x) + b"\0" * (-len(x) % 16)
    out = []
    for verts, tris, uvs, t, slots, cols, _, nrm, gain in groups:
        pos, col, uv, nb = bytearray(), bytearray(), bytearray(), bytearray()
        rgb = (0x80, 0x80, 0x80) if t else cols if slots is None and isinstance(cols, tuple) else base
        vcol = slots is None and isinstance(cols, list)  # unlit vertex colours (0..255; textured: times 0x80 / 255)
        env = bool(t and t.get("env"))  # environment-mapped: its normals, unlit (VU1Env)
        lit = nrm is not False and not env
        lk = gain / 2.0 if lit else 1.0  # lit: stored x gain / 2 (VU1 multiplies by 2 x the light)
        for i in range(0, len(tris), 3):
            a, b, c = (verts[tris[i + k]] for k in range(3))
            e1 = [b[j] - a[j] for j in range(3)]
            e2 = [c[j] - a[j] for j in range(3)]
            n = [e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]]
            nl = math.sqrt(sum(x * x for x in n)) or 1.0
            rgba = struct.pack("<4B", *(min(255, int(x * lk)) for x in rgb), 0x80)
            for q in range(3):
                vi = tris[i + q]
                v = verts[vi]
                p = [max(-32767, min(32767, round(c / qs))) for c in v]
                if slots is None:   # static: slot 0
                    pos += struct.pack("<4h", *p, 0)
                    col += struct.pack("<4B", *(min(255, int((x * 0x80 // 255 if t else x) * lk)) for x in cols[vi][:3]),
                                       0x80) if vcol else rgba
                else:               # skinned: w = 7 * matrix slot; colour = CLR0 scaled to 0x80
                    pos += struct.pack("<4h", *p, 7 * slots[vi])
                    cc = cols[vi] if cols else (255, 255, 255, 255)
                    col += struct.pack("<4B", *(min(255, int(x * 0x80 // 255 * lk)) for x in cc[:3]), 0x80)
                if lit or env:
                    nv = nrm[vi] if nrm else [x / nl for x in n]
                    ln = math.sqrt(sum(x * x for x in nv[:3])) or 1.0
                    nb += struct.pack("<4b", *(max(-127, min(127, round(127 * x / ln))) for x in nv[:3]),
                                      max(0, min(127, round(127 * nv[3]))) if len(nv) > 3 else 0)  # w: VU1AirProj's alpha
            if uvs:
                tri = [uvs[tris[i + k]] for k in range(3)]
                du = 0 if t["clamp_s"] else math.floor(min(x[0] for x in tri))
                dv = 0 if t["clamp_t"] else math.floor(min(x[1] for x in tri))
                for su, sv in tri:
                    q = [round((su - du) * UV_ONE), round((sv - dv) * UV_ONE)]
                    if not all(-32768 <= x < 32768 for x in q) and stats is not None:
                        stats["uv_clamped"] = stats.get("uv_clamped", 0) + 1
                    uv += struct.pack("<2h", *(max(-32768, min(32767, x)) for x in q))
        out.append((pad(pos), pad(col), pad(uv), bytes(nb)))
    return out


BATCH = 60  # emitted vertices per VU1 batch (engine render.c BATCH)


def index_batches(pos, col, uv, n, nrm=b""):
    """De-indexed group arrays (vu_groups) -> (batch table, data) of the indexed VUMD layout: per batch of BATCH
    emitted vertices, the unique (position, uv, normal) triples once, then per emitted vertex its colour with the
    unique index in the 4th byte (the alpha, always 0x80, is put back on VU1). -> (nbatch, bytes)."""
    pad = lambda x: bytes(x) + b"\0" * (-len(x) % 16)
    table, data = b"", b""
    for o in range(0, n, BATCH):
        ne = min(BATCH, n - o)
        keys, upos, uuv, unrm, cols = {}, bytearray(), bytearray(), bytearray(), bytearray()
        for e in range(o, o + ne):
            p = pos[8 * e:8 * e + 8]
            t = uv[4 * e:4 * e + 4] if uv else b""
            r = nrm[4 * e:4 * e + 4] if nrm else b""
            if p + t + r not in keys:
                keys[p + t + r] = len(keys)
                upos += p
                uuv += t
                unrm += r
            k = keys[p + t + r]
            cols += col[4 * e:4 * e + 3] + bytes((k,))
        table += struct.pack("<HH", ne, len(keys))
        data += pad(upos) + (pad(uuv) if uv else b"") + (pad(unrm) if nrm else b"") + pad(cols)
    return len(table) // 4, pad(table) + data


STRIP_MAX = 80  # vertices per VU1Strip batch (engine vu1_tex.vsm: fixed places for 80; a multiple of 4)
SKIN_STRIP_MAX = 60  # VU1SkinLit: ten matrices (70 qwords) leave room for 60 (vu1_tex.vsm)
STRIP_RESTART = -32768  # position w of a strip's first two vertices: the engine sets ADC (no triangle) on them


def stripify(tris):
    """Index triangles [(a, b, c)] -> strips [[v0, v1, v2, ...]] (each vertex after the second makes one triangle
    with the two before it; the GS does not cull, so the alternating winding does not matter). Greedy: from each
    unused triangle, the rotation whose walk over shared edges is longest."""
    by_edge = {}
    for t, (a, b, c) in enumerate(tris):
        for e in ((a, b), (b, c), (c, a)):
            by_edge.setdefault(frozenset(e), []).append(t)
    used = [False] * len(tris)

    def walk(start, rot, mark):
        a, b, c = tris[start][rot:] + tris[start][:rot]
        strip, seen = [a, b, c], {start}
        while True:
            u, v = strip[-2], strip[-1]
            nxt = next((t for t in by_edge.get(frozenset((u, v)), ()) if not used[t] and t not in seen), None)
            if nxt is None:
                break
            w = next(x for x in tris[nxt] if x != u and x != v)
            if w in (u, v):  # degenerate
                break
            seen.add(nxt)
            strip.append(w)
        if mark:
            for t in seen:
                used[t] = True
        return strip

    # start from the triangles with the fewest neighbours: strips then eat into the mesh from its edges
    order = sorted(range(len(tris)), key=lambda t: sum(len(by_edge[frozenset(e)]) for e in
                                                        ((tris[t][0], tris[t][1]), (tris[t][1], tris[t][2]), (tris[t][2], tris[t][0]))))
    strips = []
    for t in order:
        if used[t]:
            continue
        best = max(range(3), key=lambda r: len(walk(t, r, False)))
        strips.append(walk(t, best, True))
    return strips


def strip_batches(pos, col, uv, n, nrm=b"", smax=STRIP_MAX, skinned=False, extra=()):
    """De-indexed static unlit group arrays (vu_groups) -> (batch table, data) of the strip VUMD layout (VU1Strip):
    vertices equal in position, UV and colour are merged, the triangles stripified, the strips packed into batches of
    at most STRIP_MAX vertices (a multiple of 4: the last vertex repeated as a restart), a strip cut at a batch end
    going on with its last two vertices. Per batch: s16 pos[n][4] (w = STRIP_RESTART on each strip's first two),
    s16 uv[n][2] if textured, u8 rgba[n][4], each padded to 16. Table entries {n, 0}.
    skinned (VU1SkinLit): w keeps 7 x the matrix slot, the restart is its bit 15, and s8 normal[n][4] (x 127) come
    between the UVs and the colours; batches of at most smax (60: ten matrices in the buffer).
    extra: the 4-byte per-vertex arrays (UVs or normals) of passes drawn over these strips (assets: layer groups that
    share them): vertices merge only where those agree too, and a third result gives each one's batches (the same
    table, per batch its array in strip order, padded to 16)."""
    pad = lambda x: bytes(x) + b"\0" * (-len(x) % 16)
    keys, verts, tris = {}, [], []
    xkey = lambda e: tuple(bytes(x[4 * e:4 * e + 4]) for x in extra)
    for e in range(n):
        k = (bytes(pos[8 * e:8 * e + (8 if skinned else 6)]), bytes(uv[4 * e:4 * e + 4]) if uv else b"",
             bytes(col[4 * e:4 * e + 4]), bytes(nrm[4 * e:4 * e + 4]) if nrm else b"", xkey(e))
        if k not in keys:
            keys[k] = len(verts)
            verts.append(k)
        if e % 3 == 2:
            tris.append(tuple(keys[(bytes(pos[8 * x:8 * x + (8 if skinned else 6)]), bytes(uv[4 * x:4 * x + 4]) if uv else b"",
                                    bytes(col[4 * x:4 * x + 4]), bytes(nrm[4 * x:4 * x + 4]) if nrm else b"", xkey(x))]
                              for x in range(e - 2, e + 1)))
    tris = [t for t in tris if len(set(t)) == 3]  # zero-area index triangles draw nothing
    batches, cur = [], []

    def close():
        while len(cur) % 4:
            cur.append((cur[-1][0], True))
        batches.append(list(cur))
        cur.clear()

    for s in stripify(tris):
        i = 0  # the next vertex of s to emit
        while i < len(s):
            if smax - len(cur) < 3:  # no room for a triangle
                close()
            start = i - 2 if i else 0  # a strip cut at a batch end goes on from its last two vertices
            take = s[start:start + smax - len(cur)]
            cur.extend((v, j < 2) for j, v in enumerate(take))
            i = start + len(take)
            if i < len(s):
                close()
    if cur:
        close()
    table, data, xdata = b"", b"", [b""] * len(extra)
    for b in batches:
        p_, u_, c_, n_ = bytearray(), bytearray(), bytearray(), bytearray()
        xdata = [x + pad(b"".join(verts[v][4][k] for v, _ in b)) for k, x in enumerate(xdata)]
        for v, restart in b:
            pk, uk, ck, nk, _ = verts[v]
            if skinned:
                w = struct.unpack("<h", pk[6:8])[0]
                p_ += pk[:6] + struct.pack("<h", w - 32768 if restart else w)  # bit 15 over 7 x slot (< 32768)
            else:
                p_ += pk + struct.pack("<h", STRIP_RESTART if restart else 0)
            u_ += uk
            c_ += ck
            n_ += nk
        table += struct.pack("<HH", len(b), 0)
        data += pad(p_) + (pad(u_) if uv else b"") + (pad(n_) if nrm else b"") + pad(c_)
    if extra:
        return len(batches), pad(table) + data, [pad(table) + x for x in xdata]
    return len(batches), pad(table) + data


def chunk(tag, payload):
    payload += b"\0" * (-len(payload) % 16)
    return tag + struct.pack("<I8x", len(payload)) + payload


def name32(s):
    return s.encode("ascii", "replace")[:31].ljust(32, b"\0")


def type32(t):
    """A TYPE entry: the name, and in its last byte (names up to 30 characters) MapObjActor::appear's flags
    (mapobj_flags.py: 1 its Appear effect and start SE, 2 the riddle chime; game.c type_flags). 0 in older packs."""
    import mapobj_flags
    b = name32(t)
    return b[:31] + bytes([mapobj_flags.all_flags().get(t, 0)]) if len(t) <= 30 else b


def rot_mtx(rot):
    """R = Rz * Ry * Rx of Euler angles in degrees (the engine's mat_translate_rot_scale), rows."""
    cx, sx, cy, sy, cz, sz = (f(math.radians(a)) for a in (rot[0], rot[1], rot[2]) for f in (math.cos, math.sin))
    return [[cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx],
            [sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx],
            [-sy, cy * sx, cy * cx]]


def mtx_euler(r):
    """Inverse of rot_mtx -> degrees."""
    ry = math.asin(max(-1.0, min(1.0, -r[2][0])))
    if abs(r[2][0]) < 0.99999:
        rx, rz = math.atan2(r[2][1], r[2][2]), math.atan2(r[1][0], r[0][0])
    else:  # gimbal lock: put everything in x
        rx, rz = math.atan2(-r[1][2], r[1][1]), 0.0
    return [math.degrees(a) for a in (rx, ry, rz)]


def mul3(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]


BEZIER_STEPS = 8  # samples per curved rail part


def bezier_polyline(pts, cin, cout, closed, marks=None):
    """Petari BezierRail: part i runs from pnt0[i] (control pnt2[i]) to pnt0[i+1] (control pnt1[i+1]); a part whose
    controls sit on its ends is straight. -> the rail as points along it (closed rails without the repeated start)."""
    n = len(pts)
    if n < 2:
        return list(pts)
    out = [pts[0]]
    if marks is not None:
        marks.append(0)
    for i in range(n if closed else n - 1):
        a, b, c, d = pts[i], cout[i], cin[(i + 1) % n], pts[(i + 1) % n]
        near = lambda u, v: sum((u[k] - v[k]) ** 2 for k in range(3)) < 1.0
        if near(a, b) and near(c, d):
            out.append(d)
        else:
            for s in range(1, BEZIER_STEPS + 1):
                t = s / BEZIER_STEPS
                w = ((1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3)
                out.append(tuple(w[0] * a[k] + w[1] * b[k] + w[2] * c[k] + w[3] * d[k] for k in range(3)))
        if marks is not None and (i + 1 < n):
            marks.append(len(out) - 1)
    return out[:-1] if closed else out


def path_entry(p):
    marks = []
    dense = bezier_polyline(p["pts"], p.get("cin", p["pts"]), p.get("cout", p["pts"]), p["closed"], marks)
    along = [0.0]
    for i in range(1, len(dense)):
        along.append(along[-1] + math.dist(dense[i - 1], dense[i]))
    n = len(p["pts"])
    a0, a5, a1, a2 = (p.get(k, [-1] * n) for k in ("arg0", "arg5", "arg1", "arg2"))
    return (struct.pack("<HHiIIii", p["zone"], p["closed"], p["id"], len(dense), n, p.get("stop", -1), p.get("parg0", -1)) +
            b"".join(struct.pack("<3f", *pt) for pt in dense) + b"".join(struct.pack("<3f", *pt) for pt in p["pts"]) +
            b"".join(struct.pack("<fii", along[marks[i]] if i < len(marks) else along[-1], a0[i], a5[i]) for i in range(n)) +
            b"".join(struct.pack("<ii", a1[i], a2[i]) for i in range(n)))


def rgph_chunk(keep, paths):
    """'RGPH': TrickRabbit's rail graph (MR::createRailGraphFromJMap, RailGraphUtil.cpp addRailToGraph): its rail and
    the rails linked from it by Path_ID; a point within 100 of a node is that node (the nearest), consecutive points
    are joined by an edge with the earlier point's args, a closed rail's last to its first. u32 n, n x {s32 row,
    u32 nnodes, u32 nedges, f32 nodes[nnodes][3], nedges x {u16 a, u16 b, s16 arg0, arg1, arg2, arg3, arg7, pad}}."""
    out = []
    s16 = lambda v: max(-0x8000, min(0x7FFF, s32(v) if v >= 0 else v))
    for row, o in enumerate(keep):
        if o["name"] != "TrickRabbit" or o["path"] < 0:
            continue
        by_id = {p["id"]: p for p in paths if p["zone"] == o["zone"]}
        nodes, edges, rid, seen = [], [], o["path"], set()
        while rid in by_id and rid not in seen:
            seen.add(rid)
            p = by_id[rid]
            prev = first = -1
            args = (-1,) * 5
            for i, pt in enumerate(p["pts"]):
                near = min(range(len(nodes)), key=lambda k: math.dist(nodes[k], pt), default=-1)
                if near < 0 or math.dist(nodes[near], pt) >= 100.0:
                    nodes.append(pt)
                    near = len(nodes) - 1
                if prev != -1 and near != prev:
                    edges.append((prev, near) + args)
                if i == 0:
                    first = near
                prev = near
                args = tuple(s16(p[k][i]) for k in ("arg0", "arg1", "arg2", "arg3", "arg7"))
            if p["closed"] and prev != -1 and first != prev:
                edges.append((prev, first) + args)
            rid = p.get("link", -1)
            rid = -1 if rid in (-1, 0xFFFF) else rid
        out.append(struct.pack("<iII", row, len(nodes), len(edges)) + b"".join(struct.pack("<3f", *n) for n in nodes) +
                   b"".join(struct.pack("<HH5hH", *e, 0) for e in edges))
    return chunk(b"RGPH", struct.pack("<I", len(out)) + b"".join(out)) if out else b""


def to_world(zones, up_ids, items):
    """Zone-local rows (pos, rot) -> world, in place: world = zone placement composed up its chain of parents.
    Returns each zone's world (rotation rows, translation)."""
    world = {}

    def zw(z):
        if z not in world:
            r, t = rot_mtx(zones[z]["rot"]), zones[z]["pos"]
            if z in up_ids:
                pr, pt = zw(up_ids[z])
                r, t = mul3(pr, r), [pt[i] + sum(pr[i][k] * t[k] for k in range(3)) for i in range(3)]
            world[z] = (r, list(t))
        return world[z]
    for it in items:
        z = it["zone"]
        if z == 0 or (zones[z]["pos"] == [0, 0, 0] and zones[z]["rot"] == [0, 0, 0] and z not in up_ids):
            continue
        r, t = zw(z)
        if "pts" in it:
            for key in ("pts", "cin", "cout"):
                it[key] = [tuple(t[i] + sum(r[i][k] * pt[k] for k in range(3)) for i in range(3)) for pt in it.get(key, [])]
            continue
        it["pos"] = [t[i] + sum(r[i][k] * it["pos"][k] for k in range(3)) for i in range(3)]
        it["rot"] = mtx_euler(mul3(r, rot_mtx(it["rot"])))
    return [zw(z) for z in range(len(zones))]


GRAV_KINDS = {"GlobalPointGravity": 0, "GlobalPlaneGravity": 1, "GlobalPlaneGravityInBox": 2,
              "GlobalPlaneGravityInCylinder": 3, "GlobalCubeGravity": 4, "GlobalDiskGravity": 5,
              "GlobalSegmentGravity": 6, "GlobalDiskTorusGravity": 7, "GlobalConeGravity": 8, "GlobalWireGravity": 9}


def rotate_about(v, axis, deg):
    """Rodrigues: v rotated by deg around unit axis (TRot3f::setRotate + mult)."""
    a = math.radians(deg)
    c, sn = math.cos(a), math.sin(a)
    cr = [axis[1] * v[2] - axis[2] * v[1], axis[2] * v[0] - axis[0] * v[2], axis[0] * v[1] - axis[1] * v[0]]
    d = sum(axis[i] * v[i] for i in range(3))
    return [v[i] * c + cr[i] * sn + axis[i] * d * (1 - c) for i in range(3)]


def unit(v):
    n = math.sqrt(sum(x * x for x in v))
    return [x / n for x in v] if n > 1e-9 else [0.0, 0.0, 0.0]


def grav_record(o, paths=(), wire=None, row=0):
    """One gravity row -> GRAV bytes, or None for kinds the engine has no evaluator for (Petari GravityCreator.cpp:
    settingFromSRT / settingFromJMapArgs, the world matrix baked in). m = x, y, z axes + translation; p, flags:
    plane (1-3): p0 base distance; box: m = range box (axes scaled to the half extents), flags = distance calc type
    (0 X, 1 Y, 2 Z, 3 default); cylinder: p1 radius, p2 height. cube (4): m = cube (axes = half extents), flags =
    active faces. disk (5): m.t centre, m.y normal, m.x the valid-sector direction, p0 radius, p1 valid cos, flags
    bit 0 both sides, bit 1 edge gravity. segment (6): m.t point 0, m.y unit axis, m.x valid-side direction, p0 axis
    length, p1 valid cos, flags bit 0/1 = edge 0/1 valid. torus (7): m.t centre, m.y unit axis, p0 radius, p1 disk
    radius, flags bit 0 both sides, bits 1-2 edge type. cone (8): m = TRS axes x 500 scale (y up to the apex), p0 top
    cut rate, flags bit 0 bottom on. wire (9): p0 its first point in `wire` (the points after the records), p1 how
    many: WireGravityCreator::settingFromJMapOtherParam, arg0 + 2 points (arg0 20 if -1) spaced evenly along its rail,
    the last (the rail's end) left out as Petari does."""
    kind = GRAV_KINDS.get(o["name"])
    if kind is None or o.get("gtype") in ("Shadow", "Magnet"):  # Shadow / Magnet: not what Mario falls by
        return None
    r, t, sc = rot_mtx(o["rot"]), list(o["pos"]), o["scale"]
    ax = [[r[i][k] for i in range(3)] for k in range(3)]  # unit axes x, y, z
    a = [x if -2**31 <= x < 2**31 else -1 for x in o["args"]]
    m, pr, flags = ax + [t], [0.0] * 4, 0
    distant = o["distant"]  # getJMapInfoArgPlus: a negative Distant / Range / Priority keeps the default
    if distant is None or distant < 0:
        distant = 500.0 * sc[0] if kind == 0 else 0.0
    base = 2000.0 if a[0] < 0 else float(a[0])
    if kind == 1:
        pr[0] = 2000.0
    elif kind in (2, 4):  # box range / cube: TR, translation up by 500 sy, axes scaled by 500 s
        h = [500.0 * x for x in sc]
        m = [[c * h[k] for c in ax[k]] for k in range(3)] + [[t[i] + ax[1][i] * h[1] for i in range(3)]]
        if kind == 2:
            pr[0], flags = base, a[1] if a[1] in (0, 1, 2) else 3
        else:
            flags = (a[0] & 1) | (a[0] & 2) | (a[1] & 1) << 2 | (a[1] & 2) << 2 | (a[2] & 1) << 4 | (a[2] & 2) << 4
    elif kind == 3:
        pr[:3] = [base, 500.0 * sc[0], 500.0 * sc[1]]
    elif kind == 5:
        deg = float(a[2]) if a[2] >= 0 else 360.0
        side = unit([ax[0][i] - ax[1][i] * sum(ax[0][j] * ax[1][j] for j in range(3)) for i in range(3)])
        m[0] = rotate_about(side, ax[1], 0.5 * deg)
        pr[:2] = [500.0 * max(sc), math.cos(math.radians(0.5 * deg))]
        flags = (a[0] != 0) | (a[1] != 0) << 1
    elif kind == 7:
        pr[:2] = [500.0 * max(sc), max(float(a[2]), 0.0)]
        flags = (a[0] != 0) | (a[1] if a[1] in (0, 1, 2) else 3) << 1
    elif kind == 8:
        m = [[c * 500.0 * sc[k] for c in ax[k]] for k in range(3)] + [t]
        pr[0], flags = min(max(a[1] / 1000.0, 0.0), 1.0), int(a[0] != 0)
    elif kind == 9:
        rail = next((q for q in paths if q["zone"] == o["zone"] and q["id"] == o["path"]), None)
        if rail is None:
            return None
        dense = bezier_polyline(rail["pts"], rail.get("cin", rail["pts"]), rail.get("cout", rail["pts"]), rail["closed"])
        if rail["closed"]:
            dense = dense + [dense[0]]
        along = [0.0]
        for i in range(1, len(dense)):
            along.append(along[-1] + math.dist(dense[i - 1], dense[i]))
        n = (a[0] if a[0] != -1 else 20) + 2
        pr[:2] = [len(wire) // 3, n - 1]
        for i in range(n - 1):
            c, j = i * along[-1] / (n - 1), 1
            while j < len(along) - 1 and along[j] < c:
                j += 1
            f = (c - along[j - 1]) / max(along[j] - along[j - 1], 1e-9)
            wire += [dense[j - 1][k] + (dense[j][k] - dense[j - 1][k]) * f for k in range(3)]
    elif kind == 6:  # TRS: the axis is 1000 * scale.y long, the side vector the (unit) X axis
        deg = float(a[1]) if a[1] >= 0 else 360.0
        side = unit([ax[0][i] - ax[1][i] * sum(ax[0][j] * ax[1][j] for j in range(3)) for i in range(3)])
        m[0] = rotate_about(side, ax[1], 0.5 * deg)
        pr[:2] = [1000.0 * abs(sc[1]), math.cos(math.radians(0.5 * deg))]
        flags = {0: 0, 1: 1, 2: 2}.get(a[0], 3)
    return struct.pack("<HHiiff12f4fi", kind, flags, max(o["priority"], 0), 1 if o["inverse"] == 1 else 0, o["range"],
                       distant, *[x for v in m for x in v], *pr, row)


_factory = None


def model_archive(fsp, name, planets):
    """Archive holding a placed class's model: the planet itself, else the first archive Petari's NameObjFactory gives
    the name (cCreateTable / cName2ArchiveNamesTable, budget.factory_tables), else the name; None if not on disc."""
    global _factory
    if name in planets or name in OBJ_TYPES or name in SKINNED:
        return name
    if name in NO_DRAW:
        return None
    if name in MODEL_ARC:
        return MODEL_ARC[name]
    if name.startswith("Mini") and name.endswith("Galaxy") and (fsp / "ObjectData" / f"{name}.arc").exists():
        return name  # MiniatureGalaxy: its own model (the factory lists the unknown one first); mini_extra the rest
    if _factory is None:  # parsing Petari's sources takes minutes on the SD card: cached next to the other outputs
        cache = Path(__file__).parent.parent / "out" / "factory.json"
        if cache.exists():
            _factory = json.loads(cache.read_text())
        else:
            _factory = B.factory_tables()[1]
            cache.write_text(json.dumps(_factory))
    for a in _factory.get(name, []) + [name]:
        if (fsp / "ObjectData" / f"{a}.arc").exists():
            return a
    return None


def s32(v):
    return v - 2**32 if v >= 2**31 else v


def declare_stars(keep, scenario, appear, jp):
    """Points each event star's arg7 at its declarer (STAR_DECLARERS). appear: {scenarioNo: AppearPowerStarObj},
    jp: ObjNameTable {class: Japanese name}."""
    def find(name):  # PowerStarEventKeeper::findStarID: the current scenario first
        if appear.get(scenario) == name:
            return scenario
        return next((n for n, a in sorted(appear.items()) if a == name), -1)
    marks = []
    for i, r in enumerate(keep):
        k = STAR_DECLARERS.get(r["name"], -1)
        if r["name"] == "NoteFairy":  # declarePowerStar when arg7 is 1-3
            k = None if s32(r["args"][7]) > 0 else -1
        elif r["name"] == "WoodBox":  # WoodBox::init: declarePowerStar when arg7 is set (no disc data has one)
            k = None if s32(r["args"][7]) not in (0, -1) else -1
        elif r["name"] in ("CollectTico", "DinoPackun", "DinoPackunVs2", "MarblePlanet", "OtaKing", "BossStinkBug", "BossBegoman", "BossKameck", "BossKameck2", "StinkBugParent", "TripodBoss", "TombSpider", "KoopaVs1", "KoopaVs2", "KoopaVs3", "IceMerameraKing", "ExterminationSkeletalFishBaby", "ExterminationCheckerKuribo", "SkeletalFishBoss", "KoopaJrShip", "Dodoryu", "TamakoroWithTutorial", "TeresaChief", "Syati"):  # their init declarePowerStar, always (Syati: the class, not TalkSyati)
            k = None
        elif r["name"] in ("WaterBazooka", "ElectricBazooka"):  # WaterBazooka::init: getJMapInfoArg0NoInit(bool): declarePowerStar
            k = None if s32(r["args"][0]) != -1 else -1
        elif r["name"] == "TeresaRacer":  # TeresaRacer::init: declarePowerStar unless dead (arg0 0 Mario's, 1 Luigi's; ponytail: Mario's)
            k = None if s32(r["args"][0]) != 1 else -1
        elif r["name"] == "PenguinRacerLeader":  # PenguinRacerLeader::init: declarePowerStar when mRaceDisabled (arg0 NoInit 0) is 0
            k = None if s32(r["args"][0]) in (0, -1) else -1
        elif r["name"] == "PenguinCoach":  # PenguinCoach::init: declarePowerStar for Behavior_Star / Tutorial / Race (arg0 1-3)
            k = None if 1 <= s32(r["args"][0]) <= 3 else -1
        elif r["name"] == "MechaKoopaPartsHead":  # MechaKoopaPartsHead::init: declarePowerStar
            k = None
        elif r["name"] == "Caretaker":  # Caretaker::init: declarePowerStar for the tidy-up mission (arg0 neither -1 nor 1)
            k = None if s32(r["args"][0]) not in (-1, 1) else -1
        elif r["name"] == "Kinopio":  # Kinopio::init: declarePowerStar in its power star mode (mBehavior 8)
            k = None if s32(r["args"][2]) == 8 else -1
        elif r["name"] in ("TrickRabbit", "TrickRabbitFreeRun", "TrickRabbitFreeRunCollect"):  # their init: declarePowerStar
            k = None
        elif r["name"] in ("LuigiNPC", "LuigiEvent"):  # LuigiNPC::isDeclarePowerStarType: Afraid, Event, OnTree, Arrested
            t = s32(r["args"][0]) + (2 if r["name"] == "LuigiEvent" else 0)
            k = None if t == 0 or 2 <= t < 5 else -1
        elif k is None and s32(r["args"][7]) != 7:
            k = -1
        if k == -1:
            continue
        sid = s32(r["args"][k]) if k is not None else -1
        if r["name"] == "FlipPanelObserver":
            sid = -1 if sid < 0 else sid or find(jp.get(r["name"]))
        elif sid < 0:
            sid = find(jp.get(r["name"]))
        marks += [(sid, i)] if sid > 0 else []
    if appear.get(scenario) == COIN100:
        marks.append((scenario, -2))
    for sid, i in marks:
        for r in keep:
            if r["name"] in ("PowerStar", "GrandStar") and s32(r["args"][0]) == sid:  # GrandStar: a PowerStar (NameObjFactory)
                r["args"] = r["args"][:7] + [i]


def ghost_names():
    """The marioAnimeTable / group names (engine/src/mario_anims.h) by their Shift-JIS MR::getHashCode (signed chars), as
    the .gst packets name them (by hash, or by their Shift-JIS string: game.c hashes it): n x {u32 hash, char utf8[44]}"""
    src = (Path(__file__).resolve().parent.parent / "engine" / "src" / "mario_anims.h").read_text(encoding="utf-8")
    out = {}
    for n in re.findall(r'^\s*\{"([^"]+)", [{"]', src, re.M):
        h = 0
        for c in n.encode("shift_jis"):
            h = ((c - 256 if c > 127 else c) + h * 31) & 0xFFFFFFFF
        out.setdefault(h, struct.pack("<I", h) + n.encode("utf8")[:43].ljust(44, b"\0"))
    return list(out.values())


def placement(fs, galaxy, scenario):
    """Scenario-wide chunks (TYPE ZONE OBJS STRT PATH GRAV CAMS CARE) and what the asset packs need."""
    act, zones, objs, starts, paths, cubes, bcams, up, demos, gpos = scene(fs, galaxy, scenario)
    # everything placed in a zone goes to world space here, so the engine never composes zone matrices.
    # ponytail: CAMS vectors (fixed eye points, tower axes) stay zone-local; fine while zones sit at the origin
    # unrotated, transform them in camera.c by the CAMS zone when a galaxy needs it
    zid = {z["name"]: i for i, z in enumerate(zones)}
    up_ids = {zid[z]: zid[p] for z, p in up.items() if z in zid and p in zid and zid[p] != 0}
    zworld = to_world(zones, up_ids, objs + starts + paths + cubes + gpos + [o["home"] for o in objs if "home" in o])
    for o in objs:  # the Astro classes drawn with their dome's model (ASTRO_MODELS)
        if o["name"] in ASTRO_MODELS and 1 <= o["args"][0] <= 6:
            o["name"] = ASTRO_MODELS[o["name"]][o["args"][0] - 1]
    for o in objs:  # POSE classes are LiveActors with a BCK, not MapPartsRotators: their mappartsinfo columns unused
        if o["name"] in POSE or (o["name"] in KCL_PARTS and "Static" not in KCL_PARTS[o["name"]].values()):
            o["args"][4:8] = [-1, -1, -1, -1]
    for o in objs:  # AssemblyBlock: its home point (world) in args 2-6 (assembly_home in game.c)
        if o["name"].startswith("AssemblyBlock"):
            h = o.get("home") or dict(pos=[o["pos"][0], o["pos"][1] + 1000.0, o["pos"][2] + 1000.0], rot=[0.0, 0.0, 0.0])
            rx, ry, rz = (int(round(a)) % 360 for a in h["rot"])
            o["args"][2:7] = [int(round(x)) for x in h["pos"]] + [rx << 16 | ry, rz]
    fsp = Path(fs)
    planets = B.planet_table(fsp, lambda a: (fsp / "ObjectData" / f"{a}.arc").exists())
    # every class with a model on disc is kept (static until it gets a behaviour), plus gravities
    arcmap = {n: model_archive(fsp, n, planets) for n in {o["name"] for o in objs}}
    keep = [o for o in objs if arcmap[o["name"]] or "Gravity" in o["name"] or o["name"] in LOGIC or o["name"] in jpa.AMBIENT or o["name"] in ("WaterPlant", "FallsCube", "PowerStarAppearPoint", "CollectTico", "OceanBowl", "ScenarioStarter", "StarPieceFollowGroup", "CoinReplica", "PoleNoModel", "PoleSquareNoModel", "WhirlPoolAccelerator", "ArrowSwitchTarget", "LightCtrlCube", "LightCtrlCylinder", "LensFlareArea") or o["name"].startswith(("FishGroup", "SeaGullGroup", "BloomCube", "BloomSphere", "BloomCylinder", "SimpleBloom", "ScreenBlur", "DepthOfField"))]
    for o in keep:  # MiniatureGalaxy::initPartsModel: its unknown / hatena / select ring / star number parts
        if o["name"].startswith("Mini") and o["name"].endswith("Galaxy"):
            EXTRA.setdefault(o["name"], mini_extra(o["args"][0], open_stars(str(fsp)).get(o["name"][4:])))
    for o in keep:
        for e in EXTRA.get(o["name"], ()) + morph_arcs(o):
            if e[0] == "#":
                arcmap.setdefault(o["name"] + e, arcmap[o["name"]] + e if arcmap[o["name"]] else None)
            else:
                ea = MODEL_ARC.get(e, e)  # an EXTRA model from another archive (PStar: a skinned PowerStar)
                arcmap.setdefault(e, ea if (fsp / "ObjectData" / f"{ea.partition('#')[0].partition('~')[0].partition('^')[0].partition('!')[0].partition('$')[0]}.arc").exists() else None)
    sd = {n.lower(): d for n, d in B.rarc_files((fsp / "StageData" / galaxy / f"{galaxy}Scenario.arc").read_bytes())}
    sd = sd["scenariodata.bcsv"]
    names = next(B.rarc_files((fsp / "StageData" / "ObjNameTable.arc").read_bytes()))[1]
    try:
        comet = B.bcsv_column(sd, "Comet")
    except Exception:
        comet = []
    # GalaxyStatusAccessor::getAppearPowerStarObjName: a Purple / Black comet scenario's star is the 100-coin one
    appear = {n: COIN100 if i < len(comet) and comet[i] in ("Purple", "Black") else a
              for i, (n, a) in enumerate(zip(B.bcsv_column(sd, "ScenarioNo"), B.bcsv_column(sd, "AppearPowerStarObj")))}
    declare_stars(keep, B.placed_scenario(sd, galaxy, scenario), appear,  # findStarID: getCurrentScenarioNo (placed)
                  dict(zip(B.bcsv_column(names, "en_name"), B.bcsv_column(names, "jp_name"))))
    types = sorted({o["name"] for o in keep} | {s["name"] for s in starts})
    tid = {t: i for i, t in enumerate(types)}
    pack_row = lambda r: ROW.pack(tid[r["name"]], r["zone"], r["l_id"], r["path"], *r["pos"], *r["rot"], *r["scale"],
                                  *[a if -2**31 <= a < 2**31 else -1 for a in r["args"]],
                                  *[v if -2**15 <= v < 2**15 else -1 for v in r.get("sw", [-1] * 5)],
                                  r.get("group", -1) if -2**15 <= r.get("group", -1) < 2**15 else -1)
    out = [chunk(b"TYPE", struct.pack("<I", len(types)) + b"".join(type32(t) for t in types)),
           chunk(b"ZONE", struct.pack("<I", len(zones)) + b"".join(
               name32(z["name"]) + struct.pack("<6f", *t, *mtx_euler(r)) for z, (r, t) in zip(zones, zworld))),
           chunk(b"OBJS", struct.pack("<I", len(keep)) + b"".join(pack_row(r) for r in keep)),
           chunk(b"STRT", struct.pack("<I", len(starts)) + b"".join(pack_row(r) for r in starts)),
           chunk(b"PATH", struct.pack("<I", len(paths)) + b"".join(path_entry(p) for p in paths))]
    # CORD: the OBJS rows in the order StageDataHolder::initPlacement makes them (placeorder.py), those it does not
    # make (child objects, rows of no creator) after, in row order: game.c runs the rows' init draws in it
    rank = {k: n for n, k in enumerate(placeorder.order(fs, galaxy, scenario))}
    cord = sorted(range(len(keep)), key=lambda i: (rank.get(keep[i].get("src"), len(rank)), i))
    out.append(chunk(b"CORD", struct.pack(f"<I{len(cord)}H", len(cord), *cord)))
    AUTO_SKINNED.update({t: arcmap[t] for t in types if (t not in planets or t in ANIM_PLANETS) and t not in SKINNED_OBJ
                         and arcmap.get(t) and "#" not in arcmap[t] and auto_anim(fs, arcmap[t])})
    out.append(obj_anim_chunk(Path(fs), set(types), galaxy))
    out.append(btp_chunk(Path(fs), set(types)))
    out.append(brkc_chunk(Path(fs)))
    out.append(volume_chunk(Path(fs), set(types)))
    wire = []
    grav = [g for g in (grav_record(o, paths, wire, i) for i, o in enumerate(keep)) if g]
    out.append(chunk(b"GRAV", struct.pack("<I", len(grav)) + b"".join(grav) + struct.pack(f"<{len(wire)}f", *wire)))
    # FOLW: (row, the l_id of the objinfo row it follows) for the planet / area rows with an Obj_ID (BaseMatrixFollower:
    # TripodBoss's gravities and switch cubes on its TripodBossBaseJointPositions; game.c tb_*)
    fol = [(i, o["oid"]) for i, o in enumerate(keep) if 0 <= o.get("oid", -1) < 0x8000 and ("Gravity" in o["name"] or o["name"] in ("SwitchCube", "SwitchArea"))]
    if fol:
        out.append(chunk(b"FOLW", struct.pack(f"<I{2 * len(fol)}h", len(fol), *[x for f in fol for x in f])))
    # FOLT: (row, its target's row) for every gravity / area row that follows a placed actor (JMapLinkInfo::setLinkInfo:
    # the first of MapParts_ID / Obj_ID / ChildObjId set is the l_id of a mappartsinfo / objinfo / childobjinfo row of
    # its zone, BaseMatrixFollowTargetHolder::findFollowTarget; the last such row placed wins, setFollowTargetInfo's
    # set). game.c fol_* (GraviryFollower, AreaObjFollower); TripodBoss's joints stay FOLW's
    tgt = {(o["zone"], o["info"], o["l_id"]): i for i, o in enumerate(keep) if o.get("info", -1) >= 0}
    folt = [(i, tgt[(o["zone"],) + o["fid"]]) for i, o in enumerate(keep) if o.get("fid") and (o["zone"],) + o["fid"] in tgt
            and ((o.get("planet") and "Gravity" in o["name"]) or o.get("area"))]
    if folt:
        out.append(chunk(b"FOLT", struct.pack(f"<I{2 * len(folt)}h", len(folt), *[x for f in folt for x in f])))
    out.append(rgph_chunk(keep, paths))
    out.append(chunk(b"ZPAR", struct.pack(f"<I{len(zones)}i", len(zones),
                                          *[-1 if i == 0 else up_ids.get(i, 0) for i in range(len(zones))])))
    jp2en = dict(zip(B.bcsv_column(names, "jp_name"), B.bcsv_column(names, "en_name")))
    rails = {(p["zone"], p["parg0"]): p["id"] for p in paths if p.get("camera") and p.get("parg0", -1) >= 0}  # CameraRailHolder
    cams, cam_index, cam_types = camera.cameras(bcams, float_column, int_or, jp2en, rails)
    cset = [(i, r["camset"]) for i, r in enumerate(keep) if r.get("camset", -1) >= 0]  # ActorCameraInfo: CameraSetId
    out.append(chunk(b"CSET", struct.pack("<I", len(cset)) + b"".join(struct.pack("<Hh", i, v) for i, v in cset)))
    # VGRP: (row, ViewGroupId; bit 14: a planetobjinfo row, PlanetMap's LodCtrlPlanet) for game.c vg_init (ViewGroupCtrl)
    vgrp = [(i, r["vgroup"] | (0x4000 if r.get("planet") else 0)) for i, r in enumerate(keep) if r.get("vgroup", -1) >= 0]
    out.append(chunk(b"VGRP", struct.pack("<I", len(vgrp)) + b"".join(struct.pack("<Hh", i, v) for i, v in vgrp)))
    out.append(demo_chunk(fsp, demos, gpos, keep, jp2en, se_table()))
    out.append(canm_chunk(Path(fs), set(types), galaxy, B.placed_scenario(sd, galaxy, scenario)))  # after demo_chunk: DEMO_CANM; StartScenario<getCurrentScenarioNo>.canm
    # GHST: GhostPlayer's packets (GhostPlayer::init: <stage>.gst / <stage>Luigi.gst of GhostData<stage>.arc, as on
    # disc, big-endian): {u32 mario size, u32 luigi size, u32 n}, n names (ghost_names), the Mario file, pad 4, the Luigi file
    if any(o["name"] == "GhostPlayer" for o in keep):
        ga = fsp / "ObjectData" / f"GhostData{galaxy}.arc"
        gf = {n.rsplit("/", 1)[-1].lower(): b for n, b in B.rarc_files(ga.read_bytes())} if ga.exists() else {}
        gm, gl = gf.get(f"{galaxy.lower()}.gst", b""), gf.get(f"{galaxy.lower()}luigi.gst", b"")
        hs = ghost_names()
        out.append(chunk(b"GHST", struct.pack("<III", len(gm), len(gl), len(hs)) + b"".join(hs) + gm + b"\0" * (-len(gm) % 4) + gl))
    # GPOS: every GeneralPos by name (MR::findNamePos from code: コア中心...): {u32 n}, n x {char name[48] UTF-8, f32 pos[3], rot[3]}
    out.append(chunk(b"GPOS", struct.pack("<I", len(gpos)) +
                     b"".join(g["name"].encode("utf8")[:47].ljust(48, b"\0") + struct.pack("<6f", *g["pos"], *g["rot"]) for g in gpos)))
    sw16 = lambda v: v if 0 <= v < 0x8000 else -1
    care = [struct.pack("<BBH9fhhBb2x", camera.SHAPES[r["name"]], r["zone"],
                        cam_index.get((r["zone"], "c", r["args"][0] & 0xFFFF), 0xFFFF), *r["pos"], *r["rot"], *r["scale"],
                        sw16(r.get("sw_a", -1)), sw16(r.get("sw_b", -1)), int(bool(r.get("invalid")) or r.get("sw_a", -1) >= 0),
                        r["args"][1] if r["args"][1] in (1, 2) else 0)
            for r in camera.areas(cubes)]
    out.append(chunk(b"CAMS", struct.pack("<II8x", len(cams), 140) + b"".join(cams)))
    out.append(chunk(b"CARE", struct.pack("<II8x", len(care), 48) + b"".join(care)))
    # asset names per stage, in draw order: planets first, then object types
    names = [z["name"] for z in zones]
    per_stage = {st: [] for st in act}
    for o in keep:
        n = o["name"]
        v = o["args"][BRK_ARG[n][1]] if n in BRK_ARG else 0
        if n in BRK_ARG and arcmap.get(n) and not (n in BRK_ARG_SET and not 0 <= v < 0x80000000):  # its colour's model (BRK_ARG)
            n = f"{n}~{v if 0 <= v < 0x80000000 else 0}"  # (args are unsigned here: -1 is 0xFFFFFFFF, NoInit: 0)
            arcmap.setdefault(n, f"{arcmap[o['name']]}~{BRK_ARG[o['name']][0]}:{n.partition('~')[2]}")
        bn = n + "Bloom"  # PlanetMap::initBloomModel / a class's bloom model: "<name>Bloom" drawn in the bloom pass
        if arcmap.get(n) and (fsp / "ObjectData" / f"{bn}.arc").exists():
            arcmap.setdefault(bn, bn)
            if bn not in per_stage[names[o["zone"]]]:
                per_stage[names[o["zone"]]].append(bn)
        for k, bn_ in enumerate(BRK_NAMES.get(n, ()) if arcmap.get(n) else ()):  # its BRKs' models (BRK_NAMES)
            arcmap.setdefault(f"{n}~{k}", f"{arcmap[n]}~{bn_}:0")
            if f"{n}~{k}" not in per_stage[names[o["zone"]]]:
                per_stage[names[o["zone"]]].append(f"{n}~{k}")
        if n in BRK_STEPS and arcmap.get(n):  # its BRK frames' models (BRK_STEPS)
            for k, fr in enumerate(BRK_STEPS[n][1]):
                arcmap.setdefault(f"{n}~{k}", f"{arcmap[n]}~{BRK_STEPS[n][0]}:{fr}")
                if f"{n}~{k}" not in per_stage[names[o["zone"]]]:
                    per_stage[names[o["zone"]]].append(f"{n}~{k}")
        for m in (n,) + tuple(n + e if e[0] == "#" else e for e in EXTRA.get(o["name"], ())) + morph_arcs(o):
            if arcmap[m] and m not in per_stage[names[o["zone"]]]:
                per_stage[names[o["zone"]]].append(m)
    for st in per_stage:
        per_stage[st].sort(key=lambda n: (n not in planets, n))
    info = dict(stages=act, types=types, objs=len(keep), starts=len(starts), paths=len(paths), cameras=len(cams),
                areas=len(care), camera_types=dict(cam_types))
    # TALK: the messages of the rows with a MessageId (TalkNodeCtrl::createFlowNode: <zone>_<class><id %03d>) and
    # the classes' direct Common_ ones
    # (its class's message name: KinopioAstro's Kinopio::init createTalkCtrl(this, rIter, "Kinopio"))
    ctls = [(f"{zones[r['zone']]['name']}_{TALK_NAME.get(r['name'], r['name'])}{r['mid']:03d}", i) for i, r in enumerate(keep)
            if r.get("mid", -1) >= 0]
    ctls += [(lab, None) for c in sorted(msg.COMMON) if c in types for lab in msg.COMMON[c]]
    ctls += [(lab, i) for i, r in enumerate(keep) for lab in msg.DIRECT.get(r["name"], ())]
    ctls += [(lab, None) for lab in msg.SYSTEM]
    ctls += [(f"GalaxyName_{galaxy}", None), (f"ScenarioName_{galaxy}{scenario}", None)]  # ScenarioTitle (StageTitle)
    out.append(chunk(b"TALK", msg.talk_chunk(fsp, ctls)))
    out.append(chunk(b"LGHT", light.chunk_payload(fsp, [z["name"] for z in zones])[0]))  # tools/light.py
    # TLGT: per TYPE its actor light type (tools/lighttype.py: 0 Player, 1 Strong, 2 Weak, 3 Planet, 255 unknown)
    out.append(chunk(b"TLGT", bytes(LIGHT_TYPES.get(t, 255) for t in types)))
    return out, info, dict(planets=planets, per_stage=per_stage, up=up, arcmap=arcmap)


_model_cache = {}


def assets(fsp, models, planets, ratio=0.99, stats=None, collision=True, fx=False):
    """Asset chunks (TEXT MODL SKIN VUMD KCL BTK) for [(model name, archive name)]: textures deduplicated within the pack.
    KCL for planets when `collision`. Converted models are cached per process (one archive, many scenarios). fx: also
    the particle effects (PTCL, tools/jpa.py pack), their textures first in TEXT."""
    stats = stats if stats is not None else {}
    models_, kcls, vumd, skins, btks, swaps, bvas, brkvs, brkss = [], [], [], [], [], [], [], [], []
    vu_seen = {}  # an entry's groups + BTK + BVAS -> its index: identical models stored once (alias)
    texts, tex_id, ptcl = [], {}, []
    if fx:
        payload, texts = jpa.pack(fsp)
        fpay, ftex, _ = msg.font_chunk(fsp)  # the talk font's atlases right after the effects' textures
        ft0 = len(texts)
        texts = texts + ftex
        fpay = fpay[:4] + struct.pack("<HH", ft0, ft0 + 1) + fpay[8:]
        ptcl = [chunk(b"PTCL", payload), chunk(b"FONT", fpay)]
    for t, a in models:
        a, _, pose = a.partition("#")  # "<archive>#<BCK>": the model with that animation's last-frame visibility
        a, _, bv = a.partition("~")  # "<archive>~<BRK>:<frame>": baked at that BRK frame (BRK_ARG)
        brk = (bv.split(":")[0], int(bv.split(":")[1])) if bv else None
        a, _, hp = a.partition("%")  # "<archive>%<player>": MarioHandL / R with that player's hand material
        a, _, mk = a.partition("@")  # "<archive>@<k>": material colour k (MAT_COLOR)
        a, _, bt = a.partition("^")  # "<archive>^<BTP>": its texture pattern's frame 0 (startBtp)
        a, _, dm = a.partition("!")  # "<archive>!<material>,...": those materials' shapes left out (hideMaterial)
        a, _, dg = a.partition("$")  # "<archive>$<n>": MiniatureGalaxyStarNumber showing n (star_number_digits)
        dg = int(dg) if dg else None
        if dg is not None:  # n < 10: StarNumber1 alone, else StarNumber10 and StarNumber01
            dm = ",".join(x for x in (dm, "StarNumber01,StarNumber10" if dg < 10 else "StarNumber1") if x)
        mc = (MAT_COLOR[a][0], tuple(MAT_COLOR[a][1][int(mk)])) if mk else None
        cls = t.partition("~")[0]
        arc = fsp / "ObjectData" / f"{a}.arc"
        if not arc.exists():
            continue
        sk = cls in SKINNED or cls in SKINNED_OBJ or cls in AUTO_SKINNED or cls in MORPH_SKIN
        # one archive static and skinned (PowerStar / PStar): two entries; and per layer step (slice_all LAYER_STEPS)
        key = (a, pose, ratio, brk, mc, sk, hp, bt, dm, dg, tex.LAYER_MIN, tex.LAYER_MAX, RIM, RIM_LIT, RIM_TINT)
        if key not in _model_cache:
            st = {}
            _model_cache[key] = (model_groups(arc, ratio, st, sk,
                                              pose or None, brk, mc, hp or None, bt or None, dm or None, dg), st)
        (groups, kcl, sk), st = _model_cache[key]
        for k, v in st.items():
            if not k.startswith("_"):
                stats[k] = stats.get(k, 0) + v
        btk_e = st.get("_btk", [])
        btks += [name32(t) + e for e in btk_e]
        nsw, bva_e = len(swaps), bvas_entries(arc, t, st.get("_shape", [])) if sk else []
        if st.get("_brkv"):  # BRKV: {char model[32], u16 frames, u8 samples, u8 groups, u8 k[groups][samples][3], pad 4}
            L_, S_, kb = st["_brkv"]
            e_ = name32(t) + struct.pack("<HBB", L_, S_, len(groups)) + kb
            brkvs.append(e_ + bytes(-len(e_) % 4))
        for bn_, lp_, (L_, S_, kb) in st.get("_brks", []):  # BRKS: as BRKV's, by "<model>/<brk>" (lower case), its
            e_ = name32(f"{t.lower()}/{bn_}") + struct.pack("<HBB", L_ | lp_ << 15, S_, len(groups)) + kb  # frames' bit 15 its loop
            brkss.append(e_ + bytes(-len(e_) % 4))
        bvas += bva_e
        if sk:
            skins.append(name32(t) + sk)
        # MODL keeps only the bounding radius (culling): drawing uses VUMD, collision KCL
        models_.append(name32(t) + struct.pack("<f", math.sqrt(max((sum(c * c for c in v) for verts, *_ in groups
                                                                    for v in verts), default=0.0))))
        vg, qs = b"", pos_scale(groups)
        vgs = vu_groups(groups, BASE_COLOUR.get(t, (112, 176, 96)), stats, qs)
        # a static model's layer passes (model_groups: env_layer, tex.layers) over a VU1Strip base share its strips:
        # their batches hold only their UVs (VU1Strip) or normals (VU1EnvStrip), positions and colours read from the
        # base (fmt byte 6: how many groups back it is). ponytail: the layer takes the base's vertex colours
        share, shared = {}, {}
        for gi, g in enumerate(groups):
            if sk or not (g[3] and g[3].get("layer")):
                continue
            j = next((j for j in range(gi - 1, -1, -1) if groups[j][0] is g[0] and not (groups[j][3] or {}).get("layer")),
                     None)
            if j is not None and gi - j < 256 and groups[j][3] and not groups[j][3].get("env") and not vgs[j][3] and \
                    bool(g[3].get("env")) == bool(vgs[gi][3]) and j not in st.get("_cull", {}):  # (a culled base: no strips)
                share[gi] = j
        for gi, ((verts, tris, uvs, tx, _, _, bl, _, _), (pos, col, uv, nb)) in enumerate(zip(groups, vgs)):
            ti = 0xFFFF
            if tx:
                key = tx["pix"] + tx["clut"] + bytes((tx["clamp_s"], tx["clamp_t"], tx.get("dummy", 0), tx.get("tfx", 0)))
                ti = tex_id.setdefault(key, len(texts))
                if ti == len(texts):
                    texts.append(dict(tx, lod=[0.0, 0.0]))
                texts[ti]["lod"] = [a + b for a, b in zip(texts[ti]["lod"], lod_sums(verts, tris, uvs, tx))]
                ids = []
                for a_ in tx.get("alts", []):  # SWAP: {char model[32], u16 group, u8 n, u8 kind (0 eyelids, 1 ColorChange), u16 texture[n] (scene-relative), pad}
                    k2 = a_["pix"] + a_["clut"] + bytes((a_["clamp_s"], a_["clamp_t"]))
                    t2 = tex_id.setdefault(k2, len(texts))
                    if t2 == len(texts):
                        texts.append(dict(a_, lod=list(texts[ti]["lod"])))
                    ids.append(t2)
                if ids:
                    sw = struct.pack("<HBB", gi, len(ids) + 1, tx.get("swap_kind", 0)) + struct.pack(f"<{len(ids) + 1}H", ti, *ids)
                    swaps.append(name32(t) + sw + b"\0" * (-len(sw) % 8))
            env = tx.get("env") if tx else None  # lit byte 2: VU1Env, its 12-float matrix (tex.env_mtx) after the header
            rim = st.get("_rim", {}).get(gi)  # strip 4: VU1RimStrip, (ambient alpha, cap, floor, s) after the header
            cull = gi in st.get("_cull", ()) and not nb and not env  # byte 15: GX_CULL_BACK on VU1Tex (indexed)
            strip = not sk and not nb and not env and not cull  # static unlit: triangle strips for VU1Strip (fmt byte 1)
            skstrip = bool(sk) and bool(nb) and not env  # skinned lit: strips for VU1SkinLit (fmt byte 2)
            envstrip = not sk and bool(env)  # static environment-mapped: strips for VU1EnvStrip (fmt byte 3), no UVs
            mine = [k for k, j in share.items() if j == gi]
            if gi in share:
                strip, envstrip = not env, bool(env)
                nbt, body = shared[gi]
            elif rim:
                nbt, body = strip_batches(pos, col, uv, len(tris), nb, RIM_STRIP_MAX)
            elif envstrip:
                nbt, body = strip_batches(pos, col, b"", len(tris), nb)
            elif strip and mine:
                nbt, body, xs = strip_batches(pos, col, uv, len(tris), extra=[vgs[k][3] or vgs[k][2] for k in mine])
                shared.update((k, (nbt, x)) for k, x in zip(mine, xs))
            elif strip:
                nbt, body = strip_batches(pos, col, uv, len(tris))
            elif skstrip:
                nbt, body = strip_batches(pos, col, uv, len(tris), nb, SKIN_STRIP_MAX, skinned=True)
            else:
                nbt, body = index_batches(pos, col, uv, len(tris), nb)
            if strip:
                stats["strip_verts"] = stats.get("strip_verts", 0) + sum(
                    struct.unpack_from("<H", body, 4 * i)[0] for i in range(nbt))
                stats["strip_list_verts"] = stats.get("strip_list_verts", 0) + len(tris)
            air = st.get("_air", {}).get(gi)  # lit byte 3: VU1Air, its table (air_table) after the header
            # byte 14: VU1AirProj (PROJ_AIR), the texgen's columns x, y, z (in steps of qs) and its constant, 12 floats
            pj = tx.get("proj") if tx and air else None
            pjc = [pj[r * 4 + j] * (qs if j < 3 else 1.0) for j in range(4) for r in range(3)] if pj else []
            # (2: on the view, sky_passes' ViewProjmap: columns X, Y, Z of render.c vproj_matrix, constant 0);
            # byte 14 of a lit 1 group: the lights (bit k: GX_LIGHTk) out of its channel's light mask (_loff)
            b14 = (2 if pj and tx.get("vproj") else 1 if pj else 0) if air else st.get("_loff", {}).get(gi, 0) if nb and not env else 0
            # bit 2: the material's ambient, VU mem 13 for VU1Lit / VU1SkinLit (render.c send_amb, add_qw): (r, g, b) x 2 /
            # 255 of its register, w the vertex colours' factor (ambSrc GX_SRC_VTX: GX's ambient is CLR0)
            amb = st.get("_amb", {}).get(gi) if nb and not env and not air and not rim else None
            lrim = st.get("_lrim", {}).get(gi) if amb else None  # bit 3: its camera rim (lit_rim_fit) after the ambient
            b14 |= (4 if amb else 0) | (8 if lrim else 0) | (16 if gi in st.get("_nod", ()) else 0)  # bit 4: no dither
            vg += struct.pack("<IHHBBBBBBBB", len(tris), ti, nbt, *bl, 0 if rim else 2 if env else 3 if air else 1 if nb else 0,
                              4 if rim else 1 if strip else 2 if skstrip else 3 if envstrip else 0, gi - share.get(gi, gi), b14,
                              1 if cull else 0) + \
                (struct.pack("<4f", *amb) if amb else b"") + (struct.pack("<4f", *lrim) if lrim else b"") + \
                (struct.pack("<12f", *env) if env else b"") + (struct.pack("<4f", rim[1], rim[3], rim[2], rim[0]) if rim else b"") + \
                struct.pack(f"<{len(pjc)}f", *pjc) + \
                (struct.pack(f"<{len(air)}f", *air) if air else b"") + body
        body = struct.pack("<If8x", len(groups), qs) + vg
        key = (body, tuple(btk_e), tuple(e[32:] for e in bva_e))
        if len(swaps) > nsw:  # a model with SWAP keeps its own groups (game.c sets their textures per draw)
            vumd.append(name32(t) + body)
        elif key in vu_seen:
            vumd.append(name32(t) + struct.pack("<IfI4x", 0, qs, vu_seen[key] + 1))
        else:
            vu_seen[key] = len(vumd)
            vumd.append(name32(t) + body)
        if kcl and collision and cls not in AIR:
            kcl = kcl_to_le(kcl)
            kcls.append(name32(t) + struct.pack("<I", len(kcl)) + kcl + b"\0" * (-len(kcl) % 4))
        if collision and cls in KCL_PARTS:  # its joint collisions (KCL_PARTS)
            fl = {k.lower().rsplit("/", 1)[-1]: v for k, v in B.rarc_files(arc.read_bytes())}
            jnames, used = None, {}
            if cls in JOINT_KCL_ONLY or cls in JOINT_KCL_INDEXED:  # by joint index, "<class>#<n>.<k>" (k: the parts sharing that joint)
                mb = next(v for k, v in fl.items() if k.endswith((".bdl", ".bmd")))
                jnames = [j["name"] for j in skin.joints(mb, tex.blocks(mb))]
            for kn, jns in KCL_PARTS[cls].items():
                if kn not in fl:
                    continue
                pk = kcl_to_le(kcl_codes(fl[kn], fl.get(kn[:-4] + ".pa", b"")))
                for jn in jns if isinstance(jns, tuple) else (jns,):  # (a tuple: one collision on several joints)
                    if jnames:
                        ji = jnames.index(jn)
                        used[ji] = used.get(ji, -1) + 1
                        jn = f"{ji}.{used[ji]}"
                    kcls.append(name32(f"{t}#{jn}") + struct.pack("<I", len(pk)) + pk + b"\0" * (-len(pk) % 4))
        if collision and (cls in planets or cls in ("UFOStrongA", "UFONormalB", "UFONormalD", "UFOBattleStageC", "UFOBattleStageD", "UFOBattleStageE")):  # PlanetMap / UFOBase: tryCreateCollisionMoveLimit, "<class>#ML" (31 characters at most)
            fl = {k.lower().rsplit("/", 1)[-1]: v for k, v in B.rarc_files(arc.read_bytes())}  # (game.c: only trySetMoveLimitCollision's walkers bind to it)
            if "movelimit.kcl" in fl:
                pk = kcl_to_le(kcl_codes(fl["movelimit.kcl"], fl.get("movelimit.pa", b"")))
                kcls.append(name32(f"{t}#ML") + struct.pack("<I", len(pk)) + pk + b"\0" * (-len(pk) % 4))
    head, data = bytearray(), bytearray()
    base = 16 + 32 * len(texts)
    for tx in texts:
        pix = base + len(data)
        for lv in [tx["pix"]] + tx.get("mips", []):  # base level then the mips, each padded to 16
            data += lv + b"\0" * (-len(lv) % 16)
        size = base + len(data) - pix
        clut = base + len(data)
        data += tx["clut"]
        head += struct.pack("<HHBBBBIIIBBBBhB5x", tx["w"], tx["h"], tx["psm"], tx["clamp_s"], tx["clamp_t"], tx["alpha"],
                            pix, size, clut, tx["w"].bit_length() - 1, tx["h"].bit_length() - 1,
                            len(tx.get("mips", [])), tx.get("dummy", 0), lod_k(tx.get("lod", (0, 0))), tx.get("tfx", 0))
    stats.update(models=stats.get("models", 0) + len(models_), kcls=stats.get("kcls", 0) + len(kcls),
                 textures=stats.get("textures", 0) + len(texts))
    return [chunk(b"TEXT", struct.pack("<I12x", len(texts)) + bytes(head) + bytes(data)),
            chunk(b"MODL", struct.pack("<I", len(models_)) + b"".join(models_)),
            chunk(b"SKIN", struct.pack("<I", len(skins)) + b"".join(skins)),
            chunk(b"VUMD", struct.pack("<I12x", len(vumd)) + b"".join(vumd)),
            chunk(b"KCL ", struct.pack("<I", len(kcls)) + b"".join(kcls)),
            chunk(b"BTK ", struct.pack("<I", len(btks)) + b"".join(btks)),
            chunk(b"SWAP", struct.pack("<I", len(swaps)) + b"".join(swaps)),
            chunk(b"BVAS", struct.pack("<I", len(bvas)) + b"".join(bvas)),
            chunk(b"BRKV", struct.pack("<I", len(brkvs)) + b"".join(brkvs)),
            chunk(b"BRKS", struct.pack("<I", len(brkss)) + b"".join(brkss))] + ptcl


# the player's archive per player (GameSystemStationedArchiveLoader::createAndAddPlayerArchives: Mario.arc / Luigi.arc,
# both with MarioAnime.arc): Luigi's model goes in resident_luigi.bin as "Mario"
SKINNED_ARCS = {"Mario": "Mario", "Luigi": "Luigi"}
# MarioAnimator.cpp luigiAnimeSwapTable (gIsLuigi: these clips played as Luigi's), and StarReturnDemoStarter's
# isPlayerLuigi LuigiResultWaitStart: in Luigi's pack their clips go by Mario's names
LUIGI_SWAP = {"run": "luigirun", "jump": "luigijump", "jumproll": "luigijumproll", "jumpback": "luigijumpback",
              "runend": "luigirunend", "spin": "luigispin", "spinground": "luigispinground",
              "spaceflyshort": "luigispaceflyshort", "wait": "luigiwait", "waitslopel": "luigiwaitslopel",
              "waitsloper": "luigiwaitsloper", "waitslopeu": "luigiwaitslopeu", "waitsloped": "luigiwaitsloped",
              "resultwaitstart": "luigiresultwaitstart"}


def player_files(fsp, ext, swap):
    """MarioAnime.arc's files of an extension as (clip, bytes), each swapped clip's data its Luigi one's."""
    files = {n.rsplit("/", 1)[-1][:-len(ext)].lower(): b for n, b in B.rarc_files((fsp / "ObjectData" / "MarioAnime.arc").read_bytes())
             if n.lower().endswith(ext)}
    return [(n, files.get(swap.get(n, n), b) if swap else b) for n, b in files.items()]


def anim_chunk(fsp, swap=None):
    clips = []
    for n, b in player_files(fsp, ".bck", swap):
        raw = anim_clip(b)
        z = zlib.compress(raw, 9)
        clips.append(name32(n) + struct.pack("<II", len(raw), len(z)) + z + b"\0" * (-len(z) % 4))
    return chunk(b"ANIM", struct.pack("<I", len(clips)) + b"".join(clips))


def eye_chunk(fsp, player="Mario", swap=None):
    """EYEP: Mario's eye patterns (MarioActor::setBlink: the BTP of a clip's name, J3D1btp1 / TPT1), the EyeLid_v
    material's texture each frame as 0..3 over mario_eyeLid.0: {u32 n}, n x {char clip[32], u16 frames, u8 loop
    (2 = repeat: its own frame count; else the clip's frame), u8 pad, u8 eyelid[frames], padded to 4}."""
    import tex
    mb = next(v for k, v in B.rarc_files((fsp / "ObjectData" / f"{player}.arc").read_bytes()) if k.lower().endswith(".bdl"))
    bl = tex.blocks(mb)
    tnames = tex.names(mb, bl[b"TEX1"] + tex.u32(mb, bl[b"TEX1"] + 0x10))
    base = tnames.index("mario_eyeLid.0")
    out = []
    for n, b in player_files(fsp, ".btp", swap):
        if b[:8] != b"J3D1btp1":
            continue
        t = b.find(b"TPT1")
        loop, fmax, nmat = b[t + 8], struct.unpack_from(">H", b, t + 0xA)[0], struct.unpack_from(">H", b, t + 0xC)[0]
        mt_off, ix_off, nm_off = (struct.unpack_from(">I", b, t + k)[0] for k in (0x10, 0x14, 0x1C))
        mats = tex.names(b, t + nm_off)
        if "EyeLid_v" not in mats:
            continue
        m = mats.index("EyeLid_v")
        cnt, first = struct.unpack_from(">HH", b, t + mt_off + 8 * m)
        keys = [struct.unpack_from(">H", b, t + ix_off + 2 * (first + k))[0] for k in range(cnt)]
        frames = max(fmax, 1)
        eye = bytes(min(max(keys[min(f, cnt - 1)] - base, 0), 3) if cnt else 0 for f in range(frames))
        out.append(name32(n) + struct.pack("<HBB", frames, loop, 0) + eye +
                   b"\0" * (-len(eye) % 4))
    return chunk(b"EYEP", struct.pack("<I", len(out)) + b"".join(out))


# clips a class never plays in a stage: Butler::init's initForAstroGalaxy registers none of its talk anim demos (their
# DemoButler* clips are the dome's), and DemoWithButler is ButlerExplain's (グランドスター１帰還)
def anim_skipped(cls, clip, galaxy):
    """Also the Observatory's Rosetta: only her DemoWithButler (ロゼッタ状況説明デモ; the epilogue / red star / get power
    demos are other stages'), and ButlerExplain (the Butler's archive): its DemoWithButler only."""
    if cls in ("KoopaVs1", "KoopaVs2", "KoopaVs3"):  # the other battles' demo clips (KoopaSequencerVs1 / 2 / 3)
        v = "vs" + cls[-1]
        other = clip.startswith("demokoopa") and any(t in clip for t in ("vs1", "vs2", "vs3", "meetpeach", "fall")) and v not in clip
        return other and not (v == "vs3" and ("meetpeach" in clip or "fall" in clip))
    if cls == "Butler":
        return clip == "demowithbutler" or (clip.startswith("demobutler") and galaxy != "AstroDome")
    if cls == "ButlerExplain":  # NPCActorCaps default: mParam's actions nullptr, only its DemoWithButler talk anim
        return clip != "demowithbutler"
    if cls == "ButlerMap":  # NPCActor's Wait / Talk and its DemoButlerMapLecture (tryInitDemoSheetTalkAnim)
        return clip not in ("wait", "talk", "demobutlermaplecture")
    if cls == "Rosetta":
        return clip.startswith("demo") and (clip != "demowithbutler") == (galaxy == "AstroGalaxy")
    if cls in ("LuigiNPC", "LuigiEvent"):  # the actions game.c's LuigiNPC plays (no reactions); the garage's: Wait / Talk
        return clip not in (("wait", "talk") if galaxy == "AstroGalaxy" else LUIGI_NPC_CLIPS)
    return False


LUIGI_NPC_CLIPS = ("wait", "talk", "afraidwait", "afraidtalk", "arrested", "arrestedtalk", "leave", "takeoutstar", "treewait",
                   "treetrampled", "treehit", "treeland")


def brk_c0(lfiles, mname):
    """The C0 track a BRK of the archive gives material mname (InvincibleMario's rainbow) -> (loop, [rgb per frame]),
    None if none animates it."""
    for n, d in sorted(lfiles.items()):
        if not n.endswith(".brk") or d[:8] != b"J3D1brk1":
            continue
        t = d.find(b"TRK1")
        frames = struct.unpack_from(">H", d, t + 0xA)[0]
        if 0 not in tex.brk(d, 0).get(mname, {}).get("reg", {}):
            continue
        return d[t + 8], [tuple(min(255, max(0, round(c * 255))) for c in tex.brk(d, f)[mname]["reg"][0][:3])
                          for f in range(frames)]
    return None


BRKC_ARCS = ("InvincibleMario", "InvincibleLuigi", "InvincibleMarioHandL", "InvincibleMarioHandR")


def brkc_chunk(fsp):
    """BRKC: the models whose kind 4 groups take a BRK's C0 (brk_c0): {u32 n}, n x {char model[32], u8 loop, u8 pad,
    u16 frames, u8 rgb0[frames][4]} (its first material's track: theirs are one)."""
    out = []
    for a in BRKC_ARCS:
        p = fsp / "ObjectData" / f"{a}.arc"
        if not p.exists():
            continue
        lfiles = {n.rsplit("/", 1)[-1].lower(): b for n, b in B.rarc_files(p.read_bytes())}
        bdl = next((v for k, v in lfiles.items() if k.endswith((".bdl", ".bmd"))), None)
        if bdl is None:
            continue
        bl = tex.blocks(bdl)
        tr = brk_c0(lfiles, tex.material_name(bdl, bl[b"MAT3"], 0))
        if tr:
            out.append(name32(a) + struct.pack("<BBH", tr[0], 0, len(tr[1])) + b"".join(bytes(c) + b"\0" for c in tr[1]))
    return chunk(b"BRKC", struct.pack("<I", len(out)) + b"".join(out))


# LightCylinder::initLightVolume: the placed class's "<class>LightVolume" model, VolumeModelDrawer's (render.c
# render_light_volume)
LIGHT_VOLUME = ("TeresaMansionLightA", "TeresaMansionLightB", "SandRiverLightA", "GravityLightA")


def volume_mesh(bdl):
    """a closed model's triangles (MR::drawSimpleModel: its shapes' positions as stored, the host's matrix alone) ->
    (welded positions, triangles), wound outward (cross(b - a, c - a) out of the volume: its signed volume > 0)"""
    import geom
    col, pos, tris, ix = [], [], [], {}
    geom.model(bdl, collect=col)
    for p, tri, _ in col:
        p = np.array(p, np.float64).reshape(-1, 3)
        ids = []
        for v in p:
            k = tuple(np.round(v, 1))
            if k not in ix:
                ix[k] = len(pos)
                pos.append(v)
            ids.append(ix[k])
        tris += [(ids[tri[i]], ids[tri[i + 1]], ids[tri[i + 2]]) for i in range(0, len(tri), 3)]
    pos = np.array(pos)
    vol = sum(np.dot(pos[a], np.cross(pos[b], pos[c])) for a, b, c in tris)
    if vol < 0:
        tris = [(a, c, b) for a, b, c in tris]
    return pos, tris


def volume_chunk(fsp, classes):
    """VOLM: {u32 n}, n x {char model[32], u16 nv, u16 nt, f32 pos[nv][3], u16 idx[nt][3], padded to 4}"""
    out = []
    for c in LIGHT_VOLUME:
        p = fsp / "ObjectData" / f"{c}LightVolume.arc"
        if c not in classes or not p.exists():
            continue
        lfiles = {n.rsplit("/", 1)[-1].lower(): b for n, b in B.rarc_files(p.read_bytes())}
        bdl = next((v for k, v in lfiles.items() if k.endswith((".bdl", ".bmd"))), None)
        if bdl is None:
            continue
        pos, tris = volume_mesh(bdl)
        e = name32(f"{c}LightVolume") + struct.pack(f"<HH{3 * len(pos)}f{3 * len(tris)}H", len(pos), len(tris),
                                                    *pos.reshape(-1), *[i for t in tris for i in t])
        out.append(e + bytes(-len(e) % 4))
    return chunk(b"VOLM", struct.pack("<I", len(out)) + b"".join(out))


def btp_chunk(fsp, classes):
    """BTPS: the skinned classes' texture patterns by "<class>/<clip>" (lower case): {u32 n}, n x {char key[32], u8
    nmat, u8 loop, u16 frames, nmat x {u8 slot, u8 swap[frames]} (swap: 0 the material's own texture, k its k-th
    BTP image, SWAP kind 0x80 | slot), padded to 4}"""
    out = []
    names = [c for c in SKINNED_OBJ if c in classes or any(c in EXTRA.get(k, ()) + MORPH_ARCS.get(k, ()) for k in classes)]
    names += [c for c in AUTO_SKINNED if c in classes and c not in names]
    for c in names:
        a = AUTO_SKINNED.get(c) or model_archive(fsp, c, {})
        arc = fsp / "ObjectData" / f"{a}.arc" if a else None
        if not arc or not arc.exists():
            continue
        lfiles = {n.rsplit("/", 1)[-1].lower(): b for n, b in B.rarc_files(arc.read_bytes())}
        order, bt_tex, clips = btp_tables(lfiles)
        for clip, (loop, frames, per) in clips.items():
            body = struct.pack("<BBH", len(per), loop, frames)
            for m, idx in per.items():
                body += bytes([order.index(m)]) + bytes(min(255, 1 + bt_tex[m].index(i)) for i in idx)
            e = name32(f"{c.lower()}/{clip}") + body
            out.append(e + b"\0" * (-len(e) % 4))
    return chunk(b"BTPS", struct.pack("<I", len(out)) + b"".join(out))


def clip_key(c, clip):
    """ANIM's (and BVAS') "<class>/<clip>" (lower case); over 31 chars a DemoBossKameck clip is "dbk..." (BossKameck2's
    Vs1 / Vs2 demo clips would meet at 31: game.c bk_act), PoltaLeftArm / PoltaRightArm / PoltaFormationRock "pla" / "pra" /
    "pfr" (polta.inc pol_key), a TrickRabbitFreeRunChild clip "trfc/..." (game.c gw_play)"""
    k = f"{c.lower()}/{clip}"
    if len(k) > 31:  # (SkeletalFishBossHeadA's too: game.c sf_clip; polta.inc pol_key)
        for a, b in (("demobosskameck", "dbk"), ("skeletalfish", "sf"), ("poltaleftarm", "pla"), ("poltarightarm", "pra"),
                     ("poltaformationrock", "pfr"), ("dodoryuleadhill/", "ddlh/"), ("trickrabbitfreerunchild/", "trfc/"),
                     ("bumpappearplanet/bumpappearplanet", "bumpappearplanet/")):  # BumpAppearPlanetPush / Pull: "push" / "pull" (game.c bump_appear_planet.inc)

            k = k.replace(a, b)
    return k


def obj_anim_chunk(fsp, classes, galaxy=None):
    """ANIM for the skinned placed classes among `classes` (and their EXTRA models): "<class>/<clip>" lower case."""
    clips = []
    names = [c for c in SKINNED_OBJ if c in classes or any(c in EXTRA.get(k, ()) + MORPH_ARCS.get(k, ()) for k in classes)
             or (c in ("MorphBubble", "CrystalBox", "CrystalBoxBreak") and any(k in MORPH_ARCS for k in classes))
             or any(KINOKO.get(k) == c for k in classes)]
    names += [c for c in AUTO_SKINNED if c in classes and c not in names]
    for c in names:
        arc = fsp / "ObjectData" / f"{AUTO_SKINNED.get(c) or ANIM_ARC.get(c, c)}.arc"
        if not arc.exists():
            continue
        files = {n.rsplit("/", 1)[-1].lower(): b for n, b in B.rarc_files(arc.read_bytes())}
        packed = {}
        for n, b in files.items():
            if n.endswith(".bck") and not anim_skipped(c, n[:-4], galaxy):
                raw = anim_clip(b)
                z = zlib.compress(raw, 9)
                packed[n[:-4]] = struct.pack("<II", len(raw), len(z)) + z + b"\0" * (-len(z) % 4)
                clips.append(name32(clip_key(c, n[:-4])) + packed[n[:-4]])
        # ActorAnimKeeper (actoranimctrl.bcsv): an action whose BckName is another clip plays that one (startAction)
        ctl = files.get("actoranimctrl.bcsv", b"")
        for act, bck in zip(B.bcsv_column(ctl, "ActorAnimName"), B.bcsv_column(ctl, "BckName")):
            a, k = act.lower(), (bck or "").lower()
            if k and k != a and k in packed and a not in packed and a.isascii():
                clips.append(name32(f"{c.lower()}/{a}") + packed[k])
    return chunk(b"ANIM", struct.pack("<I", len(clips)) + b"".join(clips))


def canm_bake(b):
    """A camera animation (Petari CameraAnim.cpp: ANDO CANM linear per frame, CKAN Hermite keys with tangents / 30)
    as one (pos xyz, watch xyz, twist, fovy) per frame, in its target actor's frame."""
    if b[:4] != b"ANDO" or b[4:8] not in (b"CANM", b"CKAN") or struct.unpack(">i", b[8:12])[0] == 0:
        return []
    key = b[4:8] == b"CKAN"
    frames, voff = struct.unpack(">II", b[0x18:0x20])
    entry = b[0x20:]
    nval = struct.unpack(">I", entry[voff:voff + 4])[0] // 4
    vals = struct.unpack(f">{nval}f", entry[voff + 4:voff + 4 + 4 * nval])
    comps = [struct.unpack(">III" if key else ">II", entry[i * (12 if key else 8):(i + 1) * (12 if key else 8)]) for i in range(8)]

    def herm(f, t0, v0, m0, t1, v1, m1):
        d = t1 - t0
        t = (f - t0) / d if d else 0.0
        t2 = t * t
        return v0 + t * d * m0 + t2 * (3 * (v1 - v0) - 2 * d * m0 - d * m1) + t2 * t * (2 * (v0 - v1) + d * m0 + d * m1)

    def get(f, c):
        count, off = c[0], c[1]
        if not key:
            k = int(f)
            r = min(max(f - k, 0.0), 1.0)
            if k < count - 1:
                return (1 - r) * vals[off + k] + r * vals[off + k + 1]
            return vals[off + count - 1]
        if count == 1:
            return vals[off]
        st = 3 if c[2] == 0 else 4
        ks = [vals[off + i * st:off + i * st + st] for i in range(count)]
        if f <= ks[0][0]:
            return ks[0][1]
        if f >= ks[-1][0]:
            return ks[-1][1]
        i = max(j for j in range(count) if ks[j][0] <= f)
        a, z = ks[i], ks[i + 1]
        return herm(f, a[0], a[1], (a[2] if st == 3 else a[3]) / 30.0, z[0], z[1], z[2] / 30.0)
    return [tuple(get(float(f), c) for c in comps) for f in range(frames)]


def canm_chunk(fsp, classes, galaxy=None, scenario=None):
    """CANM: the skinned placed classes' camera animations, "<class>/<name>" lower case, baked per frame; and the
    scenario's opening camera (CameraDirector::createStartAnimCamera: StartScenario<n>.canm of the stage archive) as
    "stage/startscenario"."""
    out = []
    sa = fsp / "StageData" / f"{galaxy}.arc"
    if galaxy and sa.exists():
        for n, b in B.rarc_files(sa.read_bytes()):
            if n.lower().rsplit("/", 1)[-1] == f"startscenario{scenario}.canm":
                fr = canm_bake(b)
                if fr:
                    out.append(name32("stage/startscenario") + struct.pack("<I", len(fr)) +
                               b"".join(struct.pack("<8f", *f) for f in fr))
    for c in [c for c in SKINNED_OBJ if c in classes] + (["PowerStar"] if "PowerStar" in classes else []) + \
            sorted({c for c, _ in DEMO_CANM if c in classes and c not in SKINNED_OBJ and c != "PowerStar"}):
        arc = fsp / "ObjectData" / f"{AUTO_SKINNED.get(c) or ANIM_ARC.get(c, c)}.arc"
        if not arc.exists() or c == "ButlerExplain":  # its DemoWithButler talk anim ctrl is ForActor: no camera (the Butler's canms are his)
            continue
        for n, b in B.rarc_files(arc.read_bytes()):
            stem = n.rsplit("/", 1)[-1][:-5].lower()
            if stem == "demowithbutler" and "ロゼッタ状況説明デモ" not in DEMO_NAMES:  # its talk anim's camera: only with that demo
                continue
            if c == "ButlerMap" and (stem != "demobutlermaplecture" or "バトラーマップレクチャー" not in DEMO_NAMES):
                continue
            if n.lower().endswith(".canm") and not anim_skipped(c, stem, galaxy):
                fr = canm_bake(b)
                if fr:
                    out.append(name32(f"{c.lower()}/{n.rsplit('/', 1)[-1][:-5].lower()}") + struct.pack("<I", len(fr)) +
                               b"".join(struct.pack("<8f", *f) for f in fr))
    for c, (prefix, a) in [(c, (p, a)) for c, (p, aa) in CANM_ARC.items() for a in ((aa,) if isinstance(aa, str) else aa)]:
        arc = fsp / "ObjectData" / f"{a}.arc"  # a class's camera animations from other archives (CANM_ARC)
        if c not in classes or not arc.exists():
            continue
        for n, b in B.rarc_files(arc.read_bytes()):
            stem = n.rsplit("/", 1)[-1][:-5].lower()
            # DemoAstroReturn<n>: グランドスター<n>帰還's (getActiveGrandStarReturnDemoIndex), only where that demo is placed
            if stem.startswith("demoastroreturn") and stem[-1:].isdigit() and                     f"グランドスター{chr(0xFF10 + int(stem[-1]))}帰還" not in DEMO_NAMES:
                continue
            if n.lower().endswith(".canm"):
                fr = canm_bake(b)
                if fr:
                    out.append(name32(f"{prefix}/{n.rsplit('/', 1)[-1][:-5].lower()}") + struct.pack("<I", len(fr)) +
                               b"".join(struct.pack("<8f", *f) for f in fr))
    return chunk(b"CANM", struct.pack("<I", len(out)) + b"".join(out))


# DemoExecutor's sheets (ObjectData/DemoSheet.arc "Demo<sheet><Time|SubPart|Player|Camera|Action|Wipe|Sound>.bcsv")
WIPES = {"フェードワイプ": 0, "白フェードワイプ": 1, "円ワイプ": 2}  # SceneWipeHolder's wipes by name
# a cast another actor registers on its owner's placement (tryRegisterDemoCast(this, rIter) with the owner's iterator):
# KoopaJrShip's KoopaJr (クッパJr), its sheet's actions and camera on the ship's row
DEMO_CAST_ALIAS = {"KoopaJrShip": "クッパJr", "DemoKoopaJrShip": "クッパJr"}
DEMO_SHEETS = ("time", "subpart", "player", "camera", "action", "wipe", "sound")
# MR::registerDemoCast(actor, DemoName): casts by the demo's name, not its DemoGroupId (Butler::initForAstroDome /
# initForAstroGalaxy: initDemoSheetTalkAnim registers too)
DEMO_DIRECT_CAST = {"Butler": ("ドームレクチャー１", "ドームレクチャー２", "バトラー報告", "スターピース解説前半", "スターピース解説後半",
                               "バトラーグリーンドライバ説明"),
                    # StarReturnDemoStarter::tryRegisterDemo
                    "StarReturnDemoStarter": ("グランドスター帰還[２回目以降]", "パワースター帰還", "天文ドームスター帰還"),
                    "ButlerMap": ("バトラー報告", "バトラーマップレクチャー", "バトラーグリーンドライバ説明"),
                    # Rosetta::init: AstroDemoFunction::tryRegisterAstroDemoAll and her three in-level demos
                    "Rosetta": ("グランドスター１帰還", "グランドスター２帰還", "グランドスター３帰還", "グランドスター４帰還", "グランドスター５帰還",
                                "グランドスター６帰還", "グランドスター帰還[２回目以降]", "パワースター帰還", "ロゼッタ状況説明デモ", "ロゼッタ最終決戦デモ",
                                "ロゼッタコメット説明デモ", "ロゼッタトーチの炎説明デモ", "ロゼッタトーチの炎進捗デモ", "ロゼッタ天文台機能回復デモ",
                                "ロゼッタキノピオ探検隊デモ", "ルイージ失踪デモ", "ロゼッタカウントダウン開始デモ", "ロゼッタノーマルエンディング後デモ",
                                "ロゼッタ銀河の中心説明デモ", "ロゼッタルイージデモ", "バトラーグリーンドライバ説明", "バトラーマップレクチャー", "赤いスター",
                                "チコガイドデモ", "エピローグデモ"),
                    "ButlerExplain": ("グランドスター１帰還",),
                    "AstroCountDownPlate": ("ロゼッタカウントダウン開始デモ", "ロゼッタ最終決戦デモ"),
                    "AstroMapBoard": ("ロゼッタトーチの炎説明デモ", "ロゼッタトーチの炎進捗デモ")}
# the same, only for a placement without a DemoGroupId (GrandStarReturnDemoStarter::init: tryRegisterDemoCast(rIter)
# else the grand star return demos 2..6 by name)
DEMO_DIRECT_CAST_ELSE = {"GrandStarReturnDemoStarter": ("グランドスター２帰還", "グランドスター３帰還", "グランドスター４帰還",
                                                        "グランドスター５帰還", "グランドスター６帰還")}


_demo_dead = None


def demo_dead_classes():
    """The placed classes that wait dead when a demo makes them appear: MapObjActor's (MapObjActor::initialize:
    isRegisteredDemoActionAppear -> makeActorDead) and those that do so in their own init, from vendor/Petari (the
    factory's names whose class derives from one of them)."""
    global _demo_dead
    if _demo_dead is None:
        pet = Path(__file__).resolve().parent.parent / "vendor" / "Petari"
        parent = {}
        for h in (pet / "include").rglob("*.hpp"):
            for m in re.finditer(r"class\s+(\w+)\s*:\s*public\s+(\w+)", h.read_text(errors="ignore")):
                parent[m.group(1)] = m.group(2)
        bases = {"MapObjActor", "BegomanBaby", "BegomanSpike", "BegomanSpring", "PlanetMap", "SuperSpinDriver",
                 "BlueStarCupsulePlanet", "Tico", "TicoDomeLecture", "AstroDomeDemoStarter", "GCaptureTarget", "NokonokoLand", "Flag", "OceanSphere", "Pole"}

        def dead(c):
            for _ in range(32):
                if c in bases:
                    return True
                if c not in parent:
                    return False
                c = parent[c]
            return False
        fac = (pet / "src" / "Game" / "NameObj" / "NameObjFactory.cpp").read_text(errors="ignore")
        _demo_dead = {n for n, c in re.findall(r'\{\s*"(\w+)",\s*createNameObj<\s*(\w+)\s*>', fac) if dead(c)}
        _demo_dead -= {"AstroDome"}  # AstroDome::init: makeActorAppeared after MapObjActor::initialize
        # SuperSpinDriver::initAppearState (isRegisteredDemoActionAppear: dead), made by MR::createSuperSpinDriverYellow
        # / Green / Pink rather than createNameObj<>
        _demo_dead |= {"SuperSpinDriver", "SuperSpinDriverGreen", "SuperSpinDriverPink"}
    return _demo_dead


def demo_chunk(fsp, demos, gpos, keep, jp2en, se_ids):
    """DEMO: the scenario's DemoGroups (DemoExecutor), their sheets with every part name resolved to an index (main
    parts 0.., sub parts 0x80 | j, rows naming no part left out), their casts (the OBJS rows whose DemoGroupId is the
    group's l_id in its zone, a DemoSubGroup's of the same DemoName too: DemoCastSubGroup) and the GeneralPos named by
    them (MR::findNamePos, in the demo's zone first).
    Layout (little endian): u32 ndemos, npos; npos x {float pos[3], rot[3]}; per demo, 4-aligned:
      Demo   {u32 size; char name[64] (UTF-8 DemoName); s16 sw[5] (SW_FIELDS, the group's); u16 zone;
              u8 nparts, nsub, nplayer, ncam, nact, nwipe, nsnd, nhide; u16 ngroup, ncast} (92 B)
      parts  {u16 total; u8 suspend, talk (its name holds 会話: MR::isDemoPartTalk)}
      sub    {u16 total, step (the main part's step it starts at); u8 main, loop (会話アニメループ), pad[2]}
      player {u8 part, pad; s16 pos (-1 none); char bck[28]}
      cam    {u8 part, target (0 none, 1 the player, 2 a cast), continuous, pad; s16 row; u16 pad;
              u32 cls (camera.py class of "e:<DemoName>[<PartName>]"); s32 start, end; char anim[32]}
      act    {u8 part, type (DemoActionInfo::mActionType); s16 pos; u16 c0, cn (its casts: cast[c0 .. c0 + cn)); char anim[24]}
      wipe   {u8 part, type (0 open 1 close 2 force open 3 force close), kind (WIPES), pad; s32 frame}
      snd    {u8 part, ret (ReturnBgm); s16 wipeout (BgmWipeoutFrame); u32 se (se_ids, ~0 none); char bgm[32]}
      group  {s16 row} x ngroup, cast {s16 row} x ncast, hide {s16 row} x nhide (the casts it makes appear that wait
             dead until then: demo_dead_classes), padded to 4"""
    sheets = {n.rsplit("/", 1)[-1].lower(): b for n, b in B.rarc_files((fsp / "ObjectData" / "DemoSheet.arc").read_bytes())}
    main = [d for d in demos if d["name"] == "DemoGroup" and d.get("sheet")]
    DEMO_CANM.clear()
    DEMO_NAMES.clear()
    DEMO_NAMES.update(d["demo_name"] for d in main)
    en2jp = {e: j for j, e in jp2en.items()}
    row_jp = [en2jp.get(r.get("cls", r["name"])) for r in keep]
    pos_tab, pos_index = [], {}

    def pos_of(name, zone):
        if not name:
            return -1
        cands = [g for g in gpos if g["name"] == name]
        if not cands:
            return -1
        g = next((g for g in cands if g["zone"] == zone), cands[0])
        if id(g) not in pos_index:
            pos_index[id(g)] = len(pos_tab)
            pos_tab.append(struct.pack("<6f", *g["pos"], *g["rot"]))
        return pos_index[id(g)]

    def text(v, n):
        b = (v or "").encode("utf8")[:n - 1]
        return b + b"\0" * (n - len(b))
    out = []
    for d in main:
        sh = {k: sheets.get(f"demo{d['sheet'].lower()}{k}.bcsv", b"") for k in DEMO_SHEETS}
        nrow = {k: len(B.bcsv_column(sh[k], "PartName" if k != "subpart" else "SubPartName")) for k in DEMO_SHEETS}
        cols = lambda k, f, dv="": B.bcsv_column(sh[k], f) or [dv] * nrow[k]
        ints = lambda k, f, dv: int_or(sh[k], f, nrow[k], dv)
        names = cols("time", "PartName")
        parts = [struct.pack("<HBB", max(t, 1), sf != 0, "会話" in (n or ""))  # MR::isDemoPartTalk
                 for t, sf, n in zip(ints("time", "TotalStep", 1), ints("time", "SuspendFlag", 0), names)]
        sub_names = cols("subpart", "SubPartName")
        sub = [struct.pack("<HHBB2x", max(t, 1), max(st, 0), names.index(mp) if mp in names else 0xFF, "会話アニメループ" in (sn or ""))
               for t, mp, st, sn in zip(ints("subpart", "SubPartTotalStep", 1), cols("subpart", "MainPartName"),
                                        ints("subpart", "MainPartStep", 1), sub_names)]
        part = lambda n: names.index(n) if n in names else 0x80 | sub_names.index(n) if n in sub_names else None
        group = [i for i, r in enumerate(keep) if r.get("demo", -1) == d["l_id"] and r["zone"] == d["zone"]]
        for sg in demos:
            if sg["name"] == "DemoSubGroup" and sg["demo_name"] == d["demo_name"]:
                group += [i for i, r in enumerate(keep) if r.get("demo", -1) == sg["l_id"] and r["zone"] == sg["zone"]]
        group += [i for i, r in enumerate(keep) if d["demo_name"] in DEMO_DIRECT_CAST.get(r["name"], ()) and i not in group]
        group += [i for i, r in enumerate(keep) if d["demo_name"] in DEMO_DIRECT_CAST_ELSE.get(r["name"], ()) and i not in group
                  and r.get("demo", -1) in (-1, 0xFFFF)]
        match = lambda name, cid: [i for i in group if (row_jp[i] == name or DEMO_CAST_ALIAS.get(keep[i]["name"]) == name) and (cid < 0 or keep[i].get("cast", -1) == cid)]
        recs = {k: [] for k in DEMO_SHEETS[2:]}
        for pn, ps, bk in zip(cols("player", "PartName"), cols("player", "PosName"), cols("player", "BckName")):
            if part(pn) is not None:
                recs["player"].append(struct.pack("<Bxh", part(pn), pos_of(ps, d["zone"])) + text(bk, 28))
        for pn, tn, tc, an, a0, a1, co in zip(cols("camera", "PartName"), cols("camera", "CameraTargetName"),
                                               ints("camera", "CameraTargetCastID", -1), cols("camera", "AnimCameraName"),
                                               ints("camera", "AnimCameraStartFrame", -1), ints("camera", "AnimCameraEndFrame", -1),
                                               ints("camera", "IsContinuous", -1)):
            if part(pn) is None:
                continue
            rows_ = match(tn, tc) if tn else []
            tgt = 0 if not tn else 1 if tn == "マリオ" else 2
            if an and rows_:
                DEMO_CANM.add((keep[rows_[0]]["name"], an.rsplit(".", 1)[0].lower()))
            cls = camera.actor_hash(d["demo_name"], "", f"[{pn}]")
            recs["camera"].append(struct.pack("<BBBxhHIii", part(pn), tgt, co == 1, rows_[0] if rows_ else -1, 0, cls, a0, a1) +
                                  text(an.rsplit(".", 1)[0] if an else "", 32))
        casts = []
        for pn, cn, ci, ty, ps, an in zip(cols("action", "PartName"), cols("action", "CastName"), ints("action", "CastID", -1),
                                          ints("action", "ActionType", 0), cols("action", "PosName"), cols("action", "AnimName")):
            if part(pn) is None:
                continue
            rs = match(cn, ci)
            recs["action"].append(struct.pack("<BBhHH", part(pn), ty, pos_of(ps, d["zone"]), len(casts), len(rs)) + text(an, 24))
            casts += rs
        for pn, wn, wt, wf in zip(cols("wipe", "PartName"), cols("wipe", "WipeName", "フェードワイプ"), ints("wipe", "WipeType", 0),
                                  ints("wipe", "WipeFrame", -1)):
            if part(pn) is not None:
                recs["wipe"].append(struct.pack("<BBBxi", part(pn), wt, WIPES.get(wn, 0), wf))
        for pn, bg, se, rb, bw in zip(cols("sound", "PartName"), cols("sound", "Bgm"), cols("sound", "SystemSe"),
                                      ints("sound", "ReturnBgm", 0), ints("sound", "BgmWipeoutFrame", -1)):
            if part(pn) is not None:
                recs["sound"].append(struct.pack("<BBhI", part(pn), rb != 0, bw, se_ids.get(se, 0xFFFFFFFF)) + text(bg, 32))
        appear = {casts[c0 + k] for _, ty, _, c0, cn in (struct.unpack_from("<BBhHH", a) for a in recs["action"]) if ty == 0
                  for k in range(cn)}
        hide = sorted(i for i in appear if keep[i].get("cls", keep[i]["name"]) in demo_dead_classes())[:255]
        rows_b = struct.pack(f"<{len(group)}h{len(casts)}h{len(hide)}h", *group, *casts, *hide)
        rows_b += b"\0" * (-len(rows_b) % 4)
        body = text(d["demo_name"], 64) + struct.pack("<5hH8BHH", *[v if -2**15 <= v < 2**15 else -1 for v in d["sw"]], d["zone"],
                                                       len(parts), len(sub), len(recs["player"]), len(recs["camera"]),
                                                       len(recs["action"]), len(recs["wipe"]), len(recs["sound"]), len(hide),
                                                       len(group), len(casts))
        body += b"".join(parts) + b"".join(sub) + b"".join(b"".join(recs[k]) for k in DEMO_SHEETS[2:]) + rows_b
        out.append(struct.pack("<I", 4 + len(body)) + body)
    return chunk(b"DEMO", struct.pack("<II", len(out), len(pos_tab)) + b"".join(pos_tab) + b"".join(out))


def se_table():
    """SE name -> JAISoundID from engine/src/se_ids.h (tools/sound.py writes it)."""
    h = Path(__file__).resolve().parent.parent / "engine" / "src" / "se_ids.h"
    return {m[0]: int(m[1], 16) for m in re.findall(r"#define (SE_\w+) (0x[0-9A-Fa-f]+)u", h.read_text())} if h.exists() else {}


def blob_of(chunks):
    chunks = [c for c in chunks if c]  # (an optional chunk left out as b"": not counted)
    blob =b"SMGS" + struct.pack("<II4x", 5, len(chunks)) + b"".join(chunks)
    return blob + b"\0" * (-len(blob) % 16)


def build(fs, galaxy, scenario, ratio=0.99):
    """Everything in one blob: placement, every placed model in full, Mario and his clips (the phase 1 layout)."""
    rim_galaxy(galaxy)
    out, info, ctx = placement(fs, galaxy, scenario)
    fsp, stats = Path(fs), {}
    types = info["types"]
    am = ctx["arcmap"]
    names = sorted({n for ns in ctx["per_stage"].values() for n in ns}, key=lambda t: (t not in ctx["planets"], t))
    out += assets(fsp, [(t, am[t]) for t in names] + [(t, t) for t in SKINNED], ctx["planets"], ratio, stats, fx=True) + \
        [anim_chunk(fsp)]
    return blob_of(out), dict(info, **stats)


def low_lod(fsp, name):
    """Lowest LOD archive of a model (budget.py stream rule): Low, else Middle, else the model itself."""
    return next(a for a in (name + "Low", name + "Middle", name) if (fsp / "ObjectData" / f"{a}.arc").exists()
                or a == name)


def packs(fs, galaxy, scenario, resident, ratio=0.99):
    """Streaming layout of one scenario (phase 0b `stream`): -> ({file name: blob}, info).
    scene.bin   placement chunks of every active stage
    common.bin  models placed in two or more stages (always loaded)
    <Stage>.bin models placed only in that stage, in full, with collision (loaded while the stage is on the zone chain)
    <Stage>.low.bin  that stage's planets at their lowest LOD, no collision, no actors (loaded otherwise)
    Models in `resident` (the resident pack: Mario, coins, ...) are left out.
    info["stream"] = {stage: bytes loaded while the player is in it}: scene + common + its chain in full + the other
    stages low. ponytail: shared models always resident in common.bin; per-zone dedup at run time if that is too big."""
    rim_galaxy(galaxy)
    out, info, ctx = placement(fs, galaxy, scenario)
    fsp, planets, per, up, am = Path(fs), ctx["planets"], ctx["per_stage"], ctx["up"], ctx["arcmap"]
    count = {}
    for st, ns in per.items():
        for n in ns:
            if n not in resident:
                count[n] = count.get(n, 0) + 1
    # the player's power-up models go wherever he goes: always loaded (common.bin), not with the item's stage
    player = set(MORPH_SKIN) | {"BeeMarioWing", "TeresaMario", "TeresaLuigi", "MarioFireBall"}
    shared = sorted(n for n, c in count.items() if c > 1 or n in player)
    files = {"scene.bin": blob_of(out),
             "common.bin": blob_of(assets(fsp, [(n, am[n]) for n in shared], planets, ratio))}
    for st, ns in per.items():
        own = [n for n in ns if count.get(n) == 1 and n not in player]
        files[f"{st}.bin"] = blob_of(assets(fsp, [(n, am[n]) for n in own], planets, ratio))
        files[f"{st}.low.bin"] = blob_of(assets(fsp, [(n, low_lod(fsp, n)) for n in own if n in planets], planets,
                                                ratio, collision=False))
    stream = {}
    for z in per:
        chain = [z]
        while chain[-1] in up:
            chain.append(up[chain[-1]])
        chain = set(chain) | {galaxy}
        sec = lambda b: -(-len(b) // 2048) * 2048  # whole sectors, as main.c PACK_ALLOC (tools/zone_fit.py)
        stream[z] = sec(files["scene.bin"]) + sec(files["common.bin"]) + sum(
            sec(files[f"{st}.bin" if st in chain else f"{st}.low.bin"]) for st in per)
    info.update(stream=stream, whole=sum(len(b) for f, b in files.items() if not f.endswith(".low.bin")))
    return files, info


# the player's damage models any stage may show: initBoneMario (BoneMario / BoneLuigi, posed by his joints: MarioParalyze)
# and initParts' 氷結モデル (MarioFreezeIce: MarioFreeze)
PLAYER_PARTS = ("BoneMario", "MarioFreezeIce", "WaterColumn", "MarioTornado")  # (WaterColumn: initEffect's ModelObj, the swim's splash;
# MarioTornado: MarioActor::initTornadoMario, LuigiTornado for Luigi)


def resident_pack(fs, ratio=0.99, player="Mario"):
    """Models every scenario shares (phase 0b RESIDENT set, the ones the converter knows) + the player + his clips.
    player "Luigi": resident_luigi.bin, loaded instead of resident.bin when the file plays as Luigi (main.c): Luigi.arc's
    model as "Mario", MarioAnime.arc's clips with LUIGI_SWAP."""
    fsp = Path(fs)
    names = list(RESIDENT) + list(SKINNED) + list(PLAYER_PARTS)
    swap = LUIGI_SWAP if player == "Luigi" else None
    models = [(t, SKINNED_ARCS[player] if t == "Mario" else f"{player}Face" if t == "MarioFace" else
               f"{t}%{player}" if t in ("MarioHandL", "MarioHandR") else f"Bone{player}" if t == "BoneMario" else f"{player}Tornado" if t == "MarioTornado" else t)
              for t in names] + \
        [(f"{c}@{k}", f"{c}@{k}") for c in MAT_COLOR for k in range(len(MAT_COLOR[c][1]))]
    return blob_of(assets(fsp, models, {}, ratio, fx=True) + [anim_chunk(fsp, swap), eye_chunk(fsp, player, swap),
                                                            obj_anim_chunk(fsp, {"MarioFreezeIce", "WaterColumn", "MarioTornado"})]), set(names)


def read_chunks(blob):
    """Parse a blob back: -> {tag: payload}. Used by the selftest and handy for checking files."""
    assert blob[:4] == b"SMGS", blob[:4]
    n = struct.unpack_from("<I", blob, 8)[0]
    o, out = 16, {}
    for _ in range(n):
        if o + 16 > len(blob):  # packs before blob_of left out empty chunks: their count one too many
            break
        tag, size = blob[o:o + 4], struct.unpack_from("<I", blob, o + 4)[0]
        out[tag] = blob[o + 16:o + 16 + size]
        o += 16 + size
    return out


def selftest():
    fp = Path(__file__).resolve().parent.parent / "data/fs/files/ObjectData/FlipPanel.arc"
    if fp.exists():  # its three faces overlap: the one its joints show (rest: "?", PanelA: "!", PanelEnd: End)
        faces = lambda pose: [len(g[1]) // 3 for g in model_groups(fp, 1.0, pose=pose)[0]
                              if not (g[3] and g[3].get("env"))]  # env layers (tex.env_layer) aside
        assert len(faces(None)) == len(faces("PanelA")) == len(faces("PanelEnd")) == 2
        assert len({faces(None)[1], faces("PanelA")[1], faces("PanelEnd")[1]}) == 3
    vr = fp.with_name("VROrbit.arc")
    if vr.exists():  # sky_passes: the sea's two ViewProjmap textures (EarthKsMM, Cloud01k) each on the screen through
        # VU1AirProj (header byte 14 = 2), on the floor and the wall; Space_Mat_v's K0 flat underneath its textures
        st = {}
        g = model_groups(vr, 1.0, st)[0]
        assert sum(1 for i, x in enumerate(g) if x[3] and x[3].get("vproj") and st["_air"].get(i) is AIR_FLAT) == 4
        assert any(x[3] is None and set(x[5]) == {(20, 28, 67)} for x in g)
    pg = fp.with_name("PeachCastleGardenPlanet.arc")
    if pg.exists():  # its pond's ripples: white K, alpha TEXA x RAS x TEXA of an I8 (tex.texa, tex.bake)
        b = next(v for k, v in B.rarc_files(pg.read_bytes()) if k.lower().endswith((".bdl", ".bmd")))
        bl = tex.blocks(b)
        nm = tex.names(b, bl[b"MAT3"] + tex.u32(b, bl[b"MAT3"] + 0x14))
        m = nm.index("lambert118_v_x")
        texs = tex.textures(b, bl[b"TEX1"])
        r = tex.bake(b, bl[b"MAT3"], m, bl[b"TEX1"], texs, tex.material_tex(b, bl[b"MAT3"], m, bl[b"TEX1"])["tex"])
        assert r[..., :3].min() == 255 and r[..., 3].mean() < 128
    eg = fp.with_name("StarEggRoadEggPlanetA.arc")
    if eg.exists():  # Good Egg's grass times the egg's EggHigh shading on its own UVs: a multiplied pass (tex.layers)
        b = next(v for k, v in B.rarc_files(eg.read_bytes()) if k.lower().endswith((".bdl", ".bmd")))
        bl = tex.blocks(b)
        m = tex.names(b, bl[b"MAT3"] + tex.u32(b, bl[b"MAT3"] + 0x14)).index("lambert4_v")
        texs = tex.textures(b, bl[b"TEX1"])
        ls = tex.layers(b, bl[b"MAT3"], m, bl[b"TEX1"], texs, tex.material_tex(b, bl[b"MAT3"], m, bl[b"TEX1"])["tex"])
        assert [(q["coord"], q["kind"], q["level"]) for q in ls] == [(1, "mul", 1.0)] and ls[0]["err"] < 0.01, ls
        assert any(g[6][0] == LAYER_BLEND["mul"] for g in model_groups(eg, 1.0)[0])
    hc = fp.with_name("HeavensDoorInsideCage.arc")
    if hc.exists():  # CrystalFaceMat's Vanish read where the cage sits (tex.proj_texels): TEX x RAS x 2, no K (grey) added
        env = [g[3] for g in model_groups(hc, 1.0)[0] if g[3] and g[3].get("env")]
        assert len(env) == 1 and max(env[0]["clut"][2::4]) == 0, env[0]["clut"][:16]
    # a unit right triangle mapped onto a 64 x 64 texture: 64 texels per unit -> K = 16 log2(64 / LOD_F)
    sq = [(0, 0, 0), (1, 0, 0), (0, 1, 0)]
    full = lod_sums(sq, [0, 1, 2], [(0, 0), (1, 0), (0, 1)], {"w": 64, "h": 64})
    assert lod_k(full) == round(16 * math.log2(64 / LOD_F))
    # a group on a corner of the same texture (FlipPanel's edge) must not drag the texture to its smallest mip
    tiny = lod_sums(sq, [0, 1, 2], [(0, 0), (0.01, 0), (0, 0.01)], {"w": 64, "h": 64})
    both = [x + y for x, y in zip(full, tiny)]
    assert lod_k(tiny) < lod_k(both) < lod_k(full), (lod_k(tiny), lod_k(both), lod_k(full))
    # BCSV with name (string) + pos_x (float) + Obj_arg0 (long): 2 rows
    fields = [("name", 0, 6), ("pos_x", 4, 2), ("Obj_arg0", 8, 0)]
    hdr = struct.pack(">4I", 2, 3, 16 + 36, 12) + b"".join(
        struct.pack(">IIHBB", B.jmap_hash(f), 0xFFFFFFFF, o, 0, t) for f, o, t in fields)
    strings = b"Coin\0Kuribo\0"
    data = struct.pack(">If i", 0, 1.5, 7) + struct.pack(">Ifi", 5, -2.0, -1)
    b = hdr + data + strings
    assert float_column(b, "pos_x") == [1.5, -2.0]
    r = rows(b)
    assert [x["name"] for x in r] == ["Coin", "Kuribo"] and r[0]["args"][0] == 7 and r[1]["pos"][0] == -2.0, r
    assert r[0]["scale"] == [1.0, 1.0, 1.0] and r[0]["path"] == -1
    # Bezier rails: a straight part stays two points, a curved one is sampled (midpoint of this arch: y = 37.5)
    line = [(0, 0, 0), (100, 0, 0)]
    assert bezier_polyline(line, line, line, 0) == line
    arch = bezier_polyline(line, [(0, 0, 0), (100, 50, 0)], [(0, 50, 0), (100, 0, 0)], 0)
    assert len(arch) == BEZIER_STEPS + 1 and abs(arch[BEZIER_STEPS // 2][1] - 37.5) < 1e-6, arch
    # round trip of the chunk framing
    blob = b"SMGS" + struct.pack("<II4x", 2, 2) + chunk(b"TYPE", struct.pack("<I", 1) + name32("Coin")) + chunk(b"KCL ", b"x")
    c = read_chunks(blob)
    assert c[b"TYPE"][4:8] == b"Coin" and c[b"KCL "][:1] == b"x", c
    for rot in ([10, 20, 30], [-45, 80, 170], [0, 0, 90]):
        assert all(abs(x - y) < 1e-6 for x, y in zip(mtx_euler(rot_mtx(rot)), rot)), rot
    zs = [dict(pos=[0, 0, 0], rot=[0, 0, 0]), dict(pos=[100, 0, 0], rot=[0, 90, 0])]
    it = [dict(zone=1, pos=[10, 0, 0], rot=[0, 0, 0]), dict(zone=1, pts=[(0, 0, 10)])]
    to_world(zs, {}, it)
    assert all(abs(x - y) < 1e-6 for x, y in zip(it[0]["pos"], [100, 0, -10])), it[0]
    assert abs(it[0]["rot"][1] - 90) < 1e-6 and abs(it[1]["pts"][0][0] - 110) < 1e-6, it
    g = grav_record(dict(name="GlobalCubeGravity", pos=[0, 0, 0], rot=[0, 0, 0], scale=[2, 1, 1], args=[3, 1, 2, -1],
                         distant=None, range=-1.0, priority=0, inverse=0))
    v = struct.unpack("<HHiiff12f4fi", g)
    assert v[1] == 0b100111 and v[6:9] == (1000.0, 0.0, 0.0) and v[15:18] == (0.0, 500.0, 0.0), v
    # two triangles sharing an edge: 6 emitted, 4 unique; colours keep their rgb, the 4th byte is the index
    P = [struct.pack("<4h", *v, 0) for v in ((0, 0, 0), (1, 0, 0), (0, 1, 0), (1, 0, 0), (0, 1, 0), (1, 1, 0))]
    nb, body = index_batches(b"".join(P), b"\x10\x20\x30\x80" * 6, b"", 6)
    assert nb == 1 and struct.unpack_from("<HH", body, 0) == (6, 4), body[:4]
    assert body[16 + 32 + 3::4][:6] == bytes((0, 1, 2, 1, 2, 3)), body
    # event stars: the observer's arg7 4 names star 4; a cage with a star (arg7 7) the scenario's whose declarer it is
    st = lambda n: dict(name="PowerStar", args=[n] + [2**32 - 1] * 7)
    keep = [st(4), dict(name="FlipPanelObserver", args=[2**32 - 1] * 7 + [4]), st(1),
            dict(name="BreakableCage", args=[2**32 - 1] * 7 + [7]), st(2)]
    declare_stars(keep, 2, {1: "籠", 2: COIN100}, {"BreakableCage": "籠"})
    assert [s32(r["args"][7]) for r in keep] == [1, 4, 3, 7, -2], keep
    print("selftest ok")


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        selftest()
    else:
        ratio = next((float(a.split("=")[1]) for a in sys.argv if a.startswith("--simplify=")), 0.99)
        args = [a for a in sys.argv[1:] if not a.startswith("--")]
        blob, info = build(args[0], args[1], int(args[2]), ratio)
        Path(args[3]).parent.mkdir(parents=True, exist_ok=True)
        Path(args[3]).write_bytes(blob)
        print(info)
        chunks = read_chunks(blob)
        k = chunks.get(b"KCL ", b"")
        if len(k) > 44:  # little-endian check: the first header word is the pos offset 0x38
            assert struct.unpack_from("<I", k, 40)[0] == 0x38, "KCL in the blob is not little-endian"
        sizes = {k.decode(): len(v) for k, v in chunks.items()}
        print(f"blob {len(blob)} B ({len(blob) / 2**20:.2f} MB), simplify R = {ratio}, chunks {sizes}")
