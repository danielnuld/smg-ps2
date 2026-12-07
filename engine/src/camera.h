#ifndef CAMERA_H
#define CAMERA_H

#include "vmath.h"

/* Camera areas (CARE chunk, tools/camera.py): which SMG camera is active where. */
typedef struct {
    unsigned char shape, zone; /* 0 box (centre origin), 1 cylinder (base origin), 2 sphere, 3 BigBubbleCameraBox */
    unsigned short cam;        /* CAMS index, 0xFFFF if the stage has no such camera */
    float pos[3], rot[3], scale[3];
    short sw_a, sw_b;          /* CubeCameraArea::movement: valid once SW_A is on, invalid once SW_B is (-1 none) */
    unsigned char off;         /* starts invalid (Validity "Invalid" or a SW_A) */
    signed char arg1;          /* its Obj_arg1 (Mario's updateCubeCode: 1 mDrawStates._2, 2 _3; 0 in older blobs) */
    unsigned char pad[2];
} CamArea; /* 48 bytes, matches tools/camera.py CARE (older blobs: 40, game.c widens them) */

/* One camera of cameraparam.bcam (CAMS chunk, tools/camera.py; defaults already applied). */
typedef struct {
    unsigned short zone;
    unsigned char kind, type; /* kind 'c' / 's' / 'o'; type: CAM_* below, 255 = not ported (runs as XZ_PARA) */
    unsigned short num, flags; /* flags bit i: noreset, nofovy, lofserpoff, antibluroff, collisionoff, subjectiveoff;
                                * 64 eflag.enableErpFrame; >> 7: eflag.enableEndErpFrame's camendint + 1 (0 off) */
    float dist, angle_a, angle_b, wpoint[3], axis[3], up[3], woffset[3], loffset, loffsetv, fovy, upper, lower,
        uplay, lplay;
    int camint, num1, num2, vpanuse;
    float vpanaxis[3];
    int evfrm;          /* an event camera's frames (getEventCameraFrames), -1 for good */
    unsigned evclass;   /* an event camera's class (camera.py class_hash), 0 otherwise; num = CameraSetId << 4 | NN */
    float roll;         /* mExParam.mRoll (radians): the view turned about its own axis (pi: the underside of a planet) */
    unsigned reg;       /* mGeneralParam.mString: the camera register it reads, camera_class_hash of its UTF-8 (0 none) */
} CamParam; /* 140 bytes (older blobs: 132 no roll, 136 no reg; game.c widens them) */

enum { CAM_XZ_PARA, CAM_TOWER, CAM_FOLLOW, CAM_WONDER_PLANET, CAM_EYEPOS_FIX, CAM_POINT_FIX, CAM_EYEPOS_FIX_THERE,
       CAM_CHARMED_FIX, CAM_TOWER_POS, CAM_FRONT_AND_BACK, CAM_TRUNDLE, CAM_CUBE_PLANET, CAM_OBJ_PARALLEL,
       CAM_RAIL_FOLLOW, CAM_INWARD_SPHERE,
       CAM_TRIPOD_BOSS_JOINT, CAM_TRIPOD_PLANET, CAM_CHARMED_TRIPOD_BOSS, CAM_WATER_FOLLOW, CAM_WATER_PLANET,
       CAM_WATER_PLANET_BOSS, CAM_INWARD_TOWER, CAM_GROUND, CAM_INNER_CYLINDER, CAM_RAIL_WATCH, CAM_MEDIAN_PLANET,
       CAM_CHARMED_VECREG, CAM_CHARMED_VECREG_TOWER, CAM_2D_SLIDE_, CAM_RACE_FOLLOW, CAM_MTXREG_PARALLEL,
       CAM_MEDIAN_TOWER, CAM_TWISTED_PASSAGE, CAM_FOO_FIGHTER, CAM_FOO_FIGHTER_PLANET, CAM_SPIRAL_DEMO,
       /* tools/camera.py TYPES (CAM_2D_SLIDE_: CAM_TYPE_2D_SLIDE). Until a type is ported here (and its galaxy
        * repacked: older packs carry 255) it runs as XZ_PARA */
       CAM_DEAD = 200, CAM_BLACK_HOLE };      /* declared in code only (camera_event_death, camera_event_black_hole) */

/* What the camera follows (Mario): position, facing, up (against gravity), airborne (CameraTargetPlayer::isJumping). */
typedef struct { V3 pos, front, up; int jumping; int flying; V3 fly_dir; /* flying: a launch star's flight, fly_dir
                                                                          * its path's direction */
    int (*map_line)(V3 a, V3 b); /* Collision::checkStrikeLineToMap on the segment a-b (world), NULL: none given */
    V3 side; /* CameraTargetPlayer::getSideVec: Mario's mSideVec (swimming: his tilted one); zero: up x front */
} CamTarget;

/* Index of the last area (in the blob's priority order) that contains p, or -1 (AreaObjMgr::find_in). */
int camera_area_at(const CamArea *a, int n, V3 p);
/* MR::getAreaObj("CubeCamera", p) for Mario::updateCubeCode: the Obj_arg1 of the valid area holding p, 0 none */
int camera_area_arg1(V3 p);
extern int camera_big_bubble; /* MR::isPlayerBindedBigBubble (game.c): the BigBubbleCameraBox areas count */
/* given by game.c: a stage switch's state (zone, id as placed), and a "Camera" rail by its l_id (CameraRailHolder):
 * its polyline in the world, n points, closed */
extern int (*camera_switch)(int zone, int id);
extern const float *(*camera_rail)(int zone, int id, int *n, int *closed);
/* given by game.c, in the world: MR::calcGravityVector at p (unit, zero where none), getFirstPolyOnLineToMap from a
 * along d past isCameraCodeThrough faces (its point), Collision::checkStrikeBallToMap (each face's normal and depth) */
extern int (*camera_gravity)(V3 p, V3 *g);
extern int (*camera_map_poly)(V3 a, V3 d, V3 *hp);
extern int (*camera_map_ball)(V3 c, float r, V3 *n, float *depth, int max);
/* Binder::bind of the view's ball (CameraViewInterpolator::calcBinder): from c along move, the Camera_through faces
 * passed; *res the move made, the planes met returned */
extern int (*camera_map_bind)(V3 c, V3 move, float r, V3 *res);
/* the CameraRepulsiveArea holding pos and its push on a camera there (CameraRepulsiveArea::getRepulsion); 0 none */
extern int (*camera_repulsion)(V3 pos, V3 *rep);
/* given by game.c: MR::isCreatedTripodBoss and getTripodBossJointMatrix (a JMap bone ID: convertBoneIDToIndex), the
 * joint's matrix in the world (column-major, translation m[12..14]); 0: no boss or no such joint */
extern int (*camera_tripod_joint)(int id, float *m);
extern int camera_reset_held; /* the pad's C (L2) held (CameraLocalUtil::tryCameraReset: testCameraPadButtonReset) */
/* given by game.c: CameraRegisterHolder::getVec / getMtx, the register a placed actor declared (MR::declareCameraRegister
 * Vec / Mtx) under "<its Japanese name>-<id>" (createRegisterName), by camera_class_hash of that name (CamParam reg): its
 * vector or matrix (column-major, rotation only read) in the world; 0 if none (the dummy register: zero / identity) */
extern int (*camera_vecreg)(unsigned reg, V3 *v);
extern int (*camera_mtxreg)(unsigned reg, float m[16]);
extern int (*camera_braking)(void); /* MR::isPlayerNeedBrakingCamera (MarioAccess::isNeedBrakingCamera), NULL: no */
/* given by game.c: CameraTargetPlayer::getGroundPos (MarioActor::getShadowPos: the map below Mario), in the world;
 * NULL: his position */
extern V3 (*camera_ground)(void);

/* Areas are in world space (tools/slice.py to_world); camera parameters are zone-local, so each camera computes in
 * its zone's frame (Petari Camera::setZoneMtx): zones = world matrix per zone (column-major), NULL = all identity. */
void camera_init(const CamParam *cams, int ncams, const CamArea *areas, int nareas, const float (*zones)[16],
                 const CamTarget *t);
void camera_update(const CamTarget *t);
/* the pad's camera round left / right (Wii D-pad) and reset (C) this frame, for the next camera_update: the sounds
 * to play (CameraDirector::controlCameraSE) */
enum { CAMIN_MOVE = 1, CAMIN_NG = 2, CAMIN_RESET = 4 };
int camera_input(int left, int right, int reset);
/* MarioFpView's subjective camera at Mario (pos, up, front) on / off (at_once: forceClose, else blended back over 20
 * frames); camera_fp_look: the stick that turns it this frame */
void camera_fp(int on, V3 pos, V3 up, V3 front, int at_once);
void camera_fp_look(float sx, float sy);
void camera_pose(V3 *eye, V3 *watch, V3 *up, float *fovy);
/* SpinDriverCamera / MultiEventCamera: the event cameras "<class>:<set>:NN" one after another (evfrm), their
 * target a matrix (up, front, pos) whose up turns to the flight's direction (updateTargetMatrix); 0 if the class
 * has no such cameras. end: endForceAtLanding (back to the area camera once the target lands). */
unsigned camera_class_hash(const char *name);
int camera_event_start(unsigned cls, int set, V3 up, V3 front, V3 pos);
int camera_event_start_player(unsigned cls, int set); /* MultiEventCamera::start(0), the player its target */
int camera_event_index(void);                         /* the set's camera running (isActive), -1 none */
void camera_event_next(void);                         /* MultiEventCamera::nextForce */
void camera_event_target(V3 dir, V3 pos);
void camera_event_end(void);
/* MarioActor's global event cameras, started with no target: 昇天カメラ (CAM_TYPE_DEAD), abyss: 奈落カメラ */
void camera_event_death(int abyss);
/* MR::startBlackHoleCamera("ブラックホール", hole, pos): MarioActor's 'ブラックホール' (declareBlackHoleCamera:
 * CAM_TYPE_BLACK_HOLE, enableErpFrame camint 240, collision off) with the hole as its WPoint, his place as its Axis */
void camera_event_black_hole(V3 hole, V3 pos);
int camera_event_named(const char *name, int zone); /* "e:<name>" of that zone, the player its target (NoTarget) */
void camera_event_end_now(int frame); /* endEventCamera: at once, back over its chunk's end frames (frame, else 60) */
/* an actor's camera (ActorCameraUtil startMultiActorCameraTargetOther): "<class>固有|共通<event><CameraSetId>" (camera.py
 * actor_hash; 共通 when the set has 0x8000), its target the matrix (up, front, pos) moved by camera_event_target;
 * stop: endMultiActorCamera, at once (the area camera blends back) */
int camera_actor_start(const char *cls, const char *event, int set, V3 up, V3 front, V3 pos);
void camera_event_stop(void);
int camera_actor_frames(const char *cls, const char *event, int set); /* getMultiActorCameraFrames: its evfrm */
/* CameraDirector::startTalkCamera / endTalkCamera: CameraTalk ("共通会話カメラ", camint 120) about the target and the
 * talker at pos: up blended halfway to the target's, half way between them, turned 0.7 (or 90 degrees) round and
 * 0.12 up, dist back and height up */
void camera_talk_start(V3 pos, V3 up, float height, float dist);
void camera_talk_end(void);
/* a programmable event camera (startGlobalEventCamera / setProgrammableCameraParam): fixed at eye looking at watch,
 * blended in over frames; end: back to the area camera over frames */
void camera_prog_start(V3 watch, V3 eye, V3 up, int frames);
void camera_prog_end(int frames);
void camera_prog_fovy(float fovy); /* setProgrammableCameraParamFovy (45 at each start) */
/* a demo's animated camera (CameraAnim): this pose until off */
void camera_set_override(int on, V3 eye, V3 watch, V3 up, float fovy);
void camera_override_end(int frame); /* endAnimCamera(frame): back to the game camera over frame (-1: 60) */
/* CameraManGame::startStartPosCamera: the start's camera ("s:" Camera_id of its zone) until camera_start_pos_end */
void camera_start_pos(int zone, int id);
void camera_start_pos_end(void);
void camera_reset(void); /* MR::resetCameraMan */
int camera_game_current(void); /* CameraManGame is the current camera man (no anim / event / talk camera) */
/* CameraShaker::shakeVertical (MR::shakeCameraVeryWeak .. VeryStrong): one CameraShakePatternSingly of that power, not
 * restarted while it runs; camera_update moves them, camera_shake_y is their summed offset, adjusted to the screen
 * (adjustOffsetToScreen: x 30 / 456), for the projection's translation (CameraContext::updateProjectionMtx).
 * camera_shake_infinity / camera_shake_stop: MR::shakeCameraInfinity / stopShakingCamera, one of 4 vertical sine
 * tasks by its owner. The horizontal tasks are left out: no MR function starts them */
enum { SHAKE_VERY_WEAK, SHAKE_WEAK, SHAKE_NORMAL_WEAK, SHAKE_NORMAL, SHAKE_NORMAL_STRONG, SHAKE_STRONG, SHAKE_VERY_STRONG };
void camera_shake(int power);
void camera_shake_infinity(const void *who, float intensity, float speed);
void camera_shake_stop(const void *who);
float camera_shake_y(void);
/* Active camera (CAMS index, -1 = default) and its type, for the HUD. */
int camera_current(void);
const char *camera_type_name(void);

#endif
