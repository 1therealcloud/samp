#include "main.h"
#include "game/playerped.h"

#include "exceptions.h"
#include "game/aimstuff.h"
#include "game/animation.h"
#include "game/building_removal.h"
#include "game/custommodels.h"
#include "game/debug.h"
#include "game/entity.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/keystuff.h"
#include "game/object.h"
#include "game/quaternion.h"
#include "game/scripting.h"
#include "game/task.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "gui/gui.h"
#include "gui/label.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/playerpool.h"
#include "net/vehiclepool.h"

#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
// Linker orders these BSS subsections by suffix, preserving native adjacency.
#pragma bss_seg(".pstate$a")
// 0x00154db0
char DanceStyleLibs[4][16] = {0x57, 0x4f, 0x50, 0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x47, 0x46, 0x55, 0x4e, 0x4b, 0x0,
                                   0x0,  0x0,  0x0,  0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0, 0x52, 0x55, 0x4e, 0x4e, 0x49, 0x4e, 0x47, 0x4d, 0x41, 0x4e, 0x0,  0x0,
                                   0x0,  0x0,  0x0,  0x0, 0x53, 0x54, 0x52, 0x49, 0x50, 0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0};
// 0x00154df0
char DanceIdleLoops[4][16] = {0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x4c, 0x4f, 0x4f, 0x50, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f,
                               0x4c, 0x4f, 0x4f, 0x50, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x4c, 0x4f, 0x4f, 0x50, 0x0,  0x0,
                               0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x4c, 0x6f, 0x6f, 0x70, 0x5f, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0};
// 0x00154e30
char g_pedDanceMoveTables[3][16][16] = {
    0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x33, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x34, 0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x35, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47,
    0x36, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x37, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43,
    0x45, 0x5f, 0x47, 0x38, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x39, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44,
    0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x30, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x33, 0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x34, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31,
    0x35, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x47, 0x31, 0x36, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45,
    0x5f, 0x42, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41,
    0x4e, 0x43, 0x45, 0x5f, 0x42, 0x33, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x34, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x35, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x36, 0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x37, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x38, 0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x39, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f,
    0x42, 0x31, 0x30, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e,
    0x43, 0x45, 0x5f, 0x42, 0x31, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x33, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,
    0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x34, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x35, 0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x42, 0x31, 0x36, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x41, 0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x43,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x44, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69,
    0x70, 0x5f, 0x45, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73, 0x74, 0x72, 0x69, 0x70, 0x5f, 0x46, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x73,
    0x74, 0x72, 0x69, 0x70, 0x5f, 0x47, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x41, 0x32, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x42, 0x32, 0x41, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x42, 0x32, 0x43, 0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x43, 0x31, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x43, 0x32, 0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x43, 0x32, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x41,
    0x32, 0x42, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54, 0x52, 0x5f, 0x42, 0x32, 0x43, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x53, 0x54,
    0x52, 0x5f, 0x43, 0x32, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0};
// 0x002a9280
char g_pedShoppingName[32] = {0};
// 0x002a92a0
void* g_pedCommandTaskSnapshot = 0;
// 0x002a92a4
DWORD g_pedDrunkVehicleTick = 0;
#pragma bss_seg(".pstate$b")
// Shared raw raster snapshots (+14 and +0C), between flags and matrix caches.
#pragma bss_seg(".pstate$c")
#pragma bss_seg(".pstate$d")
#pragma bss_seg(".pstate$e")
#pragma bss_seg(".pstate$f")
#pragma bss_seg()

// 0x0011e324
// 0x0011eacc
// 0x0011ead8
// 0x0011eae0
// 0x0011ee8c
const SCRIPT_COMMAND create_arrow_above_actor = {0x187, {0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eea0
const SCRIPT_COMMAND create_player = {0x53, "vfffv"};
// 0x0011eeb4
const SCRIPT_COMMAND create_actor_from_player = {0x1f5, "vv"};
// 0x0011eec8
const SCRIPT_COMMAND select_interior = {0x4bb, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eedc
const SCRIPT_COMMAND g_pedTrainCameraCommand = {0x158, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eef0
const SCRIPT_COMMAND g_pedDeleteArrowCommand = {0x164, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef04
const SCRIPT_COMMAND g_pedArrowColorCommand = {0x165, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef2c
const SCRIPT_COMMAND freeze_player = {0x1b4, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef40
const SCRIPT_COMMAND set_actor_armed_weapon = {0x1b9, "ii"};
// 0x0011ef54
const SCRIPT_COMMAND get_actor_armed_weapon = {0x470, "iv"};
// 0x0011ef68
const SCRIPT_COMMAND put_actor_in_car = {0x36a, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef7c
const SCRIPT_COMMAND g_pedImmunitiesCommand = {0x2ab, {0x69, 0x69, 0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef90
const SCRIPT_COMMAND g_pedCriticalHitsCommand = {0x446, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011efa4
const SCRIPT_COMMAND g_pedBehaviorCreateObjectCommand = {0x107, "ifffv"};
// 0x0011efb8
const SCRIPT_COMMAND g_pedBehaviorEffectCommand = {0x18c, "fffi"};
// 0x0011efcc
const SCRIPT_COMMAND g_pedWarpFromVehicle = {0x362, "ifff"};
// 0x0011efe0
const SCRIPT_COMMAND send_actor_to_car_driverseat = {0x5cb, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eff4
const SCRIPT_COMMAND send_actor_to_car_passenger = {0x5ca, {0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f008
const SCRIPT_COMMAND make_actor_leave_car = {0x5cd, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f01c
const SCRIPT_COMMAND g_pedRotationCommand = {0x173, {0x69, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f030
const SCRIPT_COMMAND enter_passenger_driveby = {0x713, "iiiffffiii"};
// 0x0011f044
const SCRIPT_COMMAND lock_actor = {0x4d7, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f058
const SCRIPT_COMMAND g_pedRefreshInteriorCommand = {0x4e4, {0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f06c
const SCRIPT_COMMAND put_actor_in_car2 = {0x430, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f080
const SCRIPT_COMMAND g_pedKillCommand = {0x321, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f094
const SCRIPT_COMMAND set_actor_animation_set = {0x245, "is"};
// 0x0011f0a8
const SCRIPT_COMMAND g_pedApplyAnimationCommand = {0x812, {0x69, 0x73, 0x73, 0x66, 0x69, 0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f0bc
const SCRIPT_COMMAND is_actor_performing_anim = {0x611, {0x69, 0x73, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f0d0
const SCRIPT_COMMAND set_actor_weapon_droppable = {0x87e, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f0e4
const SCRIPT_COMMAND set_actor_money = {0x3fe, "ii"};
// 0x0011f0f8
const SCRIPT_COMMAND link_actor_to_interior = {0x860, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f10c
const SCRIPT_COMMAND apply_object_animation = {0x75a, "issfii"};
// 0x0011f120
const SCRIPT_COMMAND g_pedBehaviorAttachCommand = {0x69b, "iiffffff"};
// 0x0011f134
const SCRIPT_COMMAND set_object_visible = {0x750, "ii"};
// 0x0011f148
const SCRIPT_COMMAND destroy_object_with_fade = {0x9a2, "i"};
// 0x0011f15c
const SCRIPT_COMMAND disassociate_object = {0x682, "ifffi"};
// 0x0011f170
const SCRIPT_COMMAND set_object_scaling = {0x8d2, "if"};
// 0x0011f184
const SCRIPT_COMMAND show_on_radar2 = {0x18b, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f198
const SCRIPT_COMMAND toggle_actor_cellphone = {0x729, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f1ac
const SCRIPT_COMMAND actor_task_handsup = {0x5c4, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f1c0
const SCRIPT_COMMAND set_fighting_style = {0x7fe, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f1d4
const SCRIPT_COMMAND g_pedParachuteCleanupCommand = {0x108, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f1e8
const SCRIPT_COMMAND destroy_particle = {0x650, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f1fc
const SCRIPT_COMMAND attach_particle_to_actor2 = {0x66a, {0x73, 0x69, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f210
const SCRIPT_COMMAND make_particle_visible = {0x64c, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f224
const SCRIPT_COMMAND g_pedDrunkShakeCommand = {0x52c, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f238
const SCRIPT_COMMAND g_pedDropStuff = {0x70a, "iifffiissi"};
// 0x0011f328
// 0x0011f338
// 0x0011f348
// 0x0011f354
// 0x0011f378
struct PedPoseBone
{
    int bone;
    GameQuaternion rotation;
};
// 0x00155130
static PedPoseBone g_pedCarryPose[12] = {
    {7, {0.047865f, -0.062762f, 0.580002f, 0.810782f}},
    {9, {-0.643237f, -0.073994f, -0.748245f, -0.14457f}},
    {14, {0.0f, 0.0f, 0.116218f, 0.993224f}},
    {19, {0.000244f, 0.0f, 0.169465f, 0.985536f}},
    {10, {-0.130631f, 0.548893f, -0.110365f, 0.818212f}},
    {11, {0.0f, 0.0f, -0.621116f, 0.783719f}},
    {12, {-0.986875f, -0.074223f, 0.026857f, -0.140878f}},
    {13, {-0.000244f, 0.0f, 0.169465f, 0.985536f}},
    {15, {0.647347f, 0.088397f, -0.740383f, -0.157991f}},
    {16, {0.178258f, -0.57775f, -0.067884f, 0.793613f}},
    {17, {0.0f, 0.0f, -0.570936f, 0.820995f}},
    {18, {-0.962909f, -0.036875f, -0.014164f, 0.266919f}},
};
// 0x00155220
static PedPoseBone g_pedUnusedPose[6] = {
    {1, {-0.519744f, -0.519744f, -0.479444f, 0.479444f}},
    {2, {0.003418f, 0.005127f, -0.016115f, 0.999851f}},
    {3, {0.01001f, 0.053225f, 0.043076f, 0.997603f}},
    {4, {-0.029791f, -0.01807f, 0.129976f, 0.990905f}},
};
// 0x00155298
static PedPoseBone g_pedCuffedPose[9] = {
    {9, {-0.668289f, 0.180472f, -0.721571f, -0.012454f}},
    {10, {0.041949f, 0.528402f, 0.076601f, 0.844491f}},
    {11, {-0.099772f, 0.556187f, 0.292146f, 0.771591f}},
    {12, {-0.522134f, -0.386472f, -0.440465f, 0.619682f}},
    {13, {-0.000244f, 0.0f, 0.30279f, 0.953057f}},
    {15, {0.640194f, -0.133679f, -0.754769f, -0.051038f}},
    {16, {0.014282f, -0.507325f, 0.113467f, 0.854133f}},
    {17, {0.127422f, -0.55051f, 0.330314f, 0.756039f}},
    {18, {0.579847f, 0.464623f, -0.24247f, 0.623789f}},
};

// 0x000ab670
PedBulletData* CPlayerPed::GetBulletData()
{
    return m_bHasBulletData ? &m_BulletData : 0;
}

// 0x000ab690
CPlayerPed::CPlayerPed()
{
    m_dwGTAId = 1;
    m_pPed = GamePool_FindPlayerPed();
    m_pEntity = GamePool_FindPlayerPed();
    m_bytePlayerNumber = 0;
    SetPlayerPedPtrRecord(0, m_pPed);
    ScriptCommand(&set_actor_weapon_droppable, m_dwGTAId, 1);
    ScriptCommand(&g_pedCriticalHitsCommand, m_dwGTAId, 0);
    unknown2a8 = 1;
    unknown2ac = 1;
    m_dwArrow = 0;
    m_dwParachuteObject = 0;
    m_iPissingState = 0;
    m_iDanceState = 0;
    m_bCuffed = 0;
    m_bCarrying = 0;
    m_iCellPhoneEnabled = 0;
    m_bGoggles = 0;
    m_dwStuffType = 0;
    m_dwStuffObject = 0;
    m_dwDrunkLevel = 0;
    m_bJumpDisabled = 0;
    m_bCrouchDisabled = 0;
    m_bSprintDisabled = 0;
    for (int i = 0; i < 10; i++)
    {
        m_bAccessorySlotState[i] = FALSE;
        m_pAccessoryObjects[i] = 0;
        memset(&m_AccessoryInfo[i], 0, 52);
    }
    m_pAimMarker = 0;
}

// 0x000ab7d0
void CPlayerPed::ResetPointers()
{
    m_pPed = GamePool_Ped_GetAt(m_dwGTAId);
    m_pEntity = m_pPed;
}

// 0x000ab7f0
void CPlayerPed::SetInitialState()
{
    // GTA SA virtual address: 0x0060cd20, backend ECX, one callee-popped argument.
    PED_TYPE* ped = m_pPed;
    // clang-format off
    __asm { push 0
        mov ecx,ped
        mov edx,0x60cd20
        call edx
    }
    // clang-format on
}

// 0x000ab810
BYTE CPlayerPed::GetCurrentAim()
{
    GTA_CONTROLSET* keys = GameGetInternalKeys();
    if (keys->current.dpadRight)
        return 1;
    if (keys->current.dpadLeft)
        return 2;
    BYTE mask = (keys->current.dpadDown == 0) - 1;
    return mask & 3;
}

// 0x000ab840
CAMERA_AIM* CPlayerPed::GetCameraAim()
{
    return GameGetInternalAim();
}

// 0x000ab850
void CPlayerPed::SetCurrentAim(const CAMERA_AIM* aim)
{
    GameStoreRemotePlayerAim(m_bytePlayerNumber, aim);
}

// 0x000ab870
BYTE CPlayerPed::GetCurrentWeapon()
{
    if (!m_pPed)
        return 0;
    if (!GamePool_Ped_GetAt(m_dwGTAId))
        return 0;
    DWORD weapon;
    ScriptCommand(&get_actor_armed_weapon, m_dwGTAId, &weapon);
    return (BYTE)weapon;
}

// 0x000ab8b0
DWORD CPlayerPed::GetCurrentVehicleID()
{
    if (!m_pPed)
        return 0;
    return GamePool_Vehicle_GetIndex(m_pPed->pVehicle);
}

// 0x000ab8d0
void CPlayerPed::HideMarker()
{
    if (m_dwArrow)
    {
        ScriptCommand(&g_pedDeleteArrowCommand, m_dwArrow);
    }
    m_dwArrow = 0;
}

// 0x000ab900
BOOL CPlayerPed::IsOnScreen()
{
    return m_pPed ? GameIsEntityOnScreen(m_pPed) : FALSE;
}

// 0x000ab920
void CPlayerPed::SetImmunities(DWORD bullet, DWORD fire, DWORD explosion, DWORD collision, DWORD melee)
{
    if (m_pPed && GamePool_Ped_GetAt(m_dwGTAId))
        ScriptCommand(&g_pedImmunitiesCommand, m_dwGTAId, bullet, fire, explosion, collision, melee);
}

// 0x000ab970
float CPlayerPed::GetHealth()
{
    if (!m_pPed)
        return 0.0f;
    return m_pPed->fHealth;
}

// 0x000ab990
void CPlayerPed::SetHealth(float health)
{
    if (m_pPed)
        m_pPed->fHealth = health;
}

// 0x000ab9b0
float CPlayerPed::GetArmour()
{
    if (!m_pPed)
        return 0.0f;
    return m_pPed->fArmour;
}

// 0x000ab9d0
void CPlayerPed::SetArmour(float armour)
{
    if (m_pPed)
        m_pPed->fArmour = armour;
}

// 0x000ab9f0
DWORD CPlayerPed::GetStateFlags()
{
    PED_TYPE* ped = m_pPed;
    if (!ped)
        return (DWORD)ped;
    return ped->dwStateFlags;
}

// 0x000aba10
void CPlayerPed::SetStateFlags(DWORD flags)
{
    if (m_pPed)
        m_pPed->dwStateFlags = flags;
}

// 0x000aba30
BOOL CPlayerPed::IsDead()
{
    if (m_pPed && m_pPed->fHealth > 0.0f)
        return FALSE;
    return TRUE;
}

// 0x000aba60
BYTE CPlayerPed::GetActionTrigger()
{
    return (BYTE)m_pPed->dwAction;
}

// 0x000aba70
void CPlayerPed::SetActionTrigger(BYTE state)
{
    if (m_pPed)
        m_pPed->dwAction = state;
}

// 0x000aba90
BOOL CPlayerPed::IsInVehicle()
{
    PED_TYPE* ped = m_pPed;
    if (!ped)
        return (BOOL)ped;
    return (ped->dwStateFlags >> 8) & 1;
}

// 0x000abab0
float CPlayerPed::GetTargetRotation()
{
    if (!m_pPed)
        return 0.0f;
    if (!GamePool_Ped_GetAt(m_dwGTAId))
        return 0.0f;
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    float angle = (float)(atan2(-matrix.up.X, matrix.up.Y) * 57.2957763671875f);
    if (angle < 0.0f)
        angle += 360.0f;
    else if (angle >= 360.0f)
        angle -= 360.0f;
    return angle;
}

// 0x000abb30
void CPlayerPed::ForceTargetRotation(float rotation)
{
    if (m_pPed && GamePool_Ped_GetAt(m_dwGTAId))
    {
        m_pPed->fRotation2 = DegToRad(rotation);
        m_pPed->fRotation1 = DegToRad(rotation);
    }
}

// 0x000abb80
void CPlayerPed::SetTargetRotation(float rotation)
{
    if (m_pPed && GamePool_Ped_GetAt(m_dwGTAId))
    {
        m_pPed->fRotation2 = DegToRad(rotation);
        m_pPed->fRotation1 = DegToRad(rotation);
        ScriptCommand(&g_pedRotationCommand, m_dwGTAId, (double)rotation);
    }
}

// 0x000abbe0
BOOL CPlayerPed::IsAPassenger()
{
    PED_TYPE* ped = m_pPed;
    VEHICLE_TYPE* vehicle = ped->pVehicle;
    if (vehicle && (ped->dwStateFlags & 0x100) && (vehicle->pDriver != ped || vehicle->nModelIndex == 0x23a || vehicle->nModelIndex == 0x239))
        return TRUE;
    return FALSE;
}

// 0x000abc20
VEHICLE_TYPE* CPlayerPed::GetGtaVehicle()
{
    return m_pPed->pVehicle;
}

// 0x000abc30
void CPlayerPed::ClearAllWeapons()
{
    PED_TYPE* ped = m_pPed;
    *pbyteCurrentPlayer = m_bytePlayerNumber;
    if (ped)
    {
        // clang-format off
        // GTA SA virtual address: 0x005e6320, unchecked backend ECX, no stack arguments.
        __asm { mov ecx,ped
            mov eax,0x5e6320
            call eax
        }
        // clang-format on
    }
    *pbyteCurrentPlayer = 0;
}

// 0x000abc80
void CPlayerPed::SetArmedWeapon(DWORD weapon, BYTE direct)
{
    if (m_pPed && GamePool_Ped_GetAt(m_dwGTAId))
    {
        *pbyteCurrentPlayer = m_bytePlayerNumber;
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(m_bytePlayerNumber);
        if ((!m_pPed || !(m_pPed->dwStateFlags & 0x100)) && !direct)
            ScriptCommand(&set_actor_armed_weapon, m_dwGTAId, weapon);
        else
        {
            PED_TYPE* ped = m_pPed;
            if (ped)
            {
                // clang-format off
                // GTA SA virtual address: thiscall set current weapon.
                __asm {
                    mov ecx, ped
                    push weapon
                    mov edx, 0x5e6280
                    call edx
                }
                // clang-format on
            }
        }
        GameSetLocalPlayerSkills();
        *pbyteCurrentPlayer = 0;
    }
}

// 0x000abd30
void CPlayerPed::RemoveWeaponWhenEnteringVehicle()
{
    PED_TYPE* ped = m_pPed;
    if (ped)
    {
        // clang-format off
        // GTA SA virtual address: 0x005e6370, backend ECX, argument0.
        __asm { mov ecx,ped
            push 0
            mov edx,0x5e6370
            call edx
        }
        // clang-format on
    }
}

// 0x000abd60
WEAPON_SLOT_TYPE* CPlayerPed::GetCurrentWeaponSlot()
{
    PED_TYPE* ped = m_pPed;
    return ped ? &ped->WeaponSlots[ped->byteCurWeaponSlot] : 0;
}

// 0x000abd80
BOOL CPlayerPed::HasAmmoForCurrentWeapon()
{
    PED_TYPE* ped = m_pPed;
    if (!ped)
        return TRUE;
    WEAPON_SLOT_TYPE* slot = &ped->WeaponSlots[ped->byteCurWeaponSlot];
    if (!slot)
        return TRUE;
    DWORD weapon = slot->dwType;
    if (weapon <= 15 || weapon == 46 || slot->dwAmmo)
        return TRUE;
    return FALSE;
}

// 0x000abdc0
float CPlayerPed::GetDistanceToEntity(CEntity* entity)
{
    MATRIX4X4 matrix, from;
    GetMatrix(&matrix);
    entity->GetMatrix(&from);
    float z = matrix.pos.Z - from.pos.Z;
    float y = matrix.pos.Y - from.pos.Y;
    float x = matrix.pos.X - from.pos.X;
    return (float)sqrt(x * x + y * y + z * z);
}

// 0x000abe20
int CPlayerPed::GetVehicleSeatID()
{
    PED_TYPE* ped = m_pPed;
    if ((BYTE)ped->dwAction == 50)
    {
        VEHICLE_TYPE* vehicle = ped->pVehicle;
        if (vehicle)
        {
            if (vehicle->pDriver == ped)
                return 0;
            if (vehicle->pPassengers[0] == ped)
                return 1;
            if (vehicle->pPassengers[1] == ped)
                return 2;
            if (vehicle->pPassengers[2] == ped)
                return 3;
            if (vehicle->pPassengers[3] == ped)
                return 4;
            if (vehicle->pPassengers[4] == ped)
                return 5;
            if (vehicle->pPassengers[5] == ped)
                return 6;
            if (vehicle->pPassengers[6] == ped)
                return 7;
        }
    }
    return -1;
}

// 0x000abeb0
void CPlayerPed::PutDirectlyInVehicle(int vehicle, int seat)
{
    if (!m_pPed)
        return;
    if (!GamePool_Vehicle_GetAt(vehicle))
        return;
    if (!GamePool_Ped_GetAt(m_dwGTAId))
        return;
    if (GetCurrentWeapon() == 46)
        SetArmedWeapon(0, 0);
    VEHICLE_TYPE* backend = GamePool_Vehicle_GetAt(vehicle);
    if (backend->fHealth == 0.0f)
        return;
    // GTA SA virtual address: excluded vehicle vtable 0x00863c40.
    if (backend->vtable == 0x863c40)
        return;
    if ((GameGetVehicleSubtype(backend) == 1 || GameGetVehicleSubtype(backend) == 2) && seat > (int)backend->byteMaxPassengers)
        return;
    if (seat == 0)
    {
        PED_TYPE* driver = backend->pDriver;
        if (driver && (driver->dwStateFlags & 0x100))
            return;
        ScriptCommand(&put_actor_in_car, m_dwGTAId, vehicle);
    }
    else
    {
        seat--;
        ScriptCommand(&put_actor_in_car2, m_dwGTAId, vehicle, seat);
    }
    if (m_pPed == GamePool_FindPlayerPed() && (m_pPed->dwStateFlags & 0x100))
        pGame->m_pGameCamera->Restore();
    if (pNetGame)
    {
        CVehiclePool* pool = pNetGame->GetVehiclePool();
        WORD id = pool->FindIDFromGtaPtr(backend);
        if (id == 0xffff || id > 2000)
            return;
        CVehicle* train = pool->GetAt(id);
        if (train && train->IsATrainPart() && m_pPed == GamePool_FindPlayerPed())
            ScriptCommand(&g_pedTrainCameraCommand, train->m_dwGTAId, 3, 2);
    }
}

// 0x000ac030
void CPlayerPed::EnterVehicle(int vehicle, BOOL passenger)
{
    if (!m_pPed)
        return;
    VEHICLE_TYPE* backend = GamePool_Vehicle_GetAt(vehicle);
    if (!backend || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    g_pedVehicleEntryFlag = 1;
    if (GetCurrentWeapon() == 46)
        SetArmedWeapon(0, 0);
    if (passenger)
    {
        if ((WORD)backend->nModelIndex == 570 && m_pPed == GamePool_FindPlayerPed())
            ScriptCommand(&put_actor_in_car2, m_dwGTAId, vehicle, -1);
        else
            ScriptCommand(&send_actor_to_car_passenger, m_dwGTAId, vehicle, 3000, -1);
    }
    else
        ScriptCommand(&send_actor_to_car_driverseat, m_dwGTAId, vehicle, 3000);
}

// 0x000ac100
void CPlayerPed::ExitCurrentVehicle()
{
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    if (!(m_pPed->dwStateFlags & 0x100))
        return;
    void* ref;
    if (!m_pPed)
        return;
    ref = m_pPed->pVehicle;
    if (!GamePool_Vehicle_GetIndex(ref))
        return;
    void* second = m_pPed;
    if (second)
    {
        second = ((PED_TYPE*)second)->pVehicle;
        second = (void*)GamePool_Vehicle_GetIndex(second);
    }
    VEHICLE_TYPE* vehicle = GamePool_Vehicle_GetAt((int)second);
    if (!vehicle)
        return;
    WORD model = (WORD)vehicle->nModelIndex;
    if (model == 570 || model == 538)
        return;
    ScriptCommand(&make_actor_leave_car, m_dwGTAId, GetCurrentVehicleID());
}

// 0x000ac190
void CPlayerPed::RemoveFromVehicleAndPutAt(float x, float y, float z)
{
    if (GamePool_Ped_GetAt(m_dwGTAId) && m_pPed && (m_pPed->dwStateFlags & 0x100))
        ScriptCommand(&g_pedWarpFromVehicle, m_dwGTAId, (double)x, (double)y, (double)z);
}

// 0x000ac1f0
int CPlayerPed::GetVehicleTransitionTaskState()
{
    if (!GamePool_Ped_GetAt(m_dwGTAId) || !m_pPed)
        return 0;
    PED_TASKS_TYPE* tasks = m_pPed->Tasks;
    if (!tasks)
        return 0;
    DWORD* task = tasks->pdwJumpJetPack;
    if (!task)
        return 0;
    DWORD type = GetTaskTypeFromTask(task);
    if (type == 700 || type == 712)
        return 2;
    if (type == 701 || type == 713)
        return 1;
    return 0;
}

// 0x000ac260
BOOL CPlayerPed::HasTaskType704()
{
    if (!GamePool_Ped_GetAt(m_dwGTAId) || !m_pPed)
        return FALSE;
    PED_TASKS_TYPE* tasks = m_pPed->Tasks;
    if (!tasks)
        return FALSE;
    DWORD* task = tasks->pdwJumpJetPack;
    if (task && GetTaskTypeFromTask(task) == 704)
        return TRUE;
    return FALSE;
}

// 0x000ac2b0
BOOL CPlayerPed::IsDucking()
{
    if (!GamePool_Ped_GetAt(m_dwGTAId) || !m_pPed)
        return FALSE;
    return (m_pPed->dwStateFlags >> 26) & 1;
}

// 0x000ac2e0
void CPlayerPed::ClearTasksIfOnFoot()
{
    if (!GamePool_Ped_GetAt(m_dwGTAId) || !m_pPed)
        return;
    if (m_pPed->dwStateFlags & 0x100)
        return;
    if (IsDucking())
        return;
    PED_TASKS_TYPE* tasks = m_pPed->Tasks;
    if (tasks)
    {
        // clang-format off
        // GTA SA virtual address: task-manager thiscall, argument 0.
        __asm {
            push 0
            mov ecx,tasks
            mov edx,601230h
            call edx
        }
        // clang-format on
    }
}

// 0x000ac340
void CPlayerPed::ClearDuckingFlag()
{
    if (!GamePool_Ped_GetAt(m_dwGTAId) || !m_pPed)
        return;
    m_pPed->dwStateFlags &= 0xfbffffff;
}

// 0x000ac370
void CPlayerPed::RestartIfWastedAt(const VECTOR* position, float rotation)
{
    // GTA SA virtual addresses: restart override in CGameLogic / CRestart
    *(WORD*)0xa4326c = 0;
    VECTOR* target = (VECTOR*)0xa43318;
    target->X = position->X;
    target->Y = position->Y;
    target->Z = position->Z;
    *(float*)0xa432e8 = rotation;
    *(DWORD*)0xa432c0 = 0;
}

// 0x000ac3b0
void CPlayerPed::TogglePlayerControllable(BOOL enabled)
{
    if (!GamePool_Ped_GetAt(m_dwGTAId))
        return;
    if (!enabled)
    {
        ScriptCommand(&freeze_player, (DWORD)m_bytePlayerNumber, 0);
        ScriptCommand(&lock_actor, m_dwGTAId, 1);
    }
    else
    {
        ScriptCommand(&freeze_player, (DWORD)m_bytePlayerNumber, 1);
        ScriptCommand(&lock_actor, m_dwGTAId, 0);
        if (m_pPed && (m_pPed->dwStateFlags & 0x100))
            return;
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        TeleportTo(matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
    }
}

// 0x000ac470
BYTE CPlayerPed::FindDeathReasonAndResponsiblePlayer(WORD* killer)
{
    if (pNetGame)
    {
        CNetGamePools* pools = pNetGame->m_pPools;
        CVehiclePool* vehicles = pools->m_pVehiclePool;
        CPlayerPool* players = pools->m_pPlayerPool;
        if (m_pPed)
        {
            BYTE reason = (BYTE)m_pPed->dwWeaponUsed;
            if (reason < 43 || reason == 50 || reason == 51)
            {
                if (m_pPed->pdwDamageEntity)
                {
                    WORD id = players->FindRemotePlayerIDFromGtaPtr(m_pPed->pdwDamageEntity);
                    if (id != 0xffff)
                    {
                        *killer = id;
                        return reason;
                    }
                    if (vehicles->FindIDFromGtaPtr(m_pPed->pdwDamageEntity) != 0xffff)
                    {
                        VEHICLE_TYPE* vehicle = (VEHICLE_TYPE*)m_pPed->pdwDamageEntity;
                        id = players->FindRemotePlayerIDFromGtaPtr(vehicle->pDriver);
                        if (id != 0xffff)
                        {
                            *killer = id;
                            return reason;
                        }
                    }
                }
                *killer = 0xffff;
                return 0xff;
            }
            else if (reason == 53)
            {
                *killer = 0xffff;
                return reason;
            }
            else if (reason == 49)
            {
                if (m_pPed->pdwDamageEntity && vehicles->FindIDFromGtaPtr(m_pPed->pdwDamageEntity) != 0xffff)
                {
                    VEHICLE_TYPE* vehicle = (VEHICLE_TYPE*)m_pPed->pdwDamageEntity;
                    WORD id = players->FindRemotePlayerIDFromGtaPtr(vehicle->pDriver);
                    if (id != 0xffff)
                    {
                        *killer = id;
                        return reason;
                    }
                }
            }
            else if (reason == 54)
            {
                if (m_pPed->pdwDamageEntity)
                {
                    if (vehicles->FindIDFromGtaPtr(m_pPed->pdwDamageEntity) != 0xffff)
                    {
                        VEHICLE_TYPE* vehicle = (VEHICLE_TYPE*)m_pPed->pdwDamageEntity;
                        WORD id = players->FindRemotePlayerIDFromGtaPtr(vehicle->pDriver);
                        if (id != 0xffff)
                        {
                            *killer = id;
                            return reason;
                        }
                    }
                    else
                    {
                        *killer = 0xffff;
                        return reason;
                    }
                }
            }
        }
        *killer = 0xffff;
        return 0xff;
    }
    *killer = 0xffff;
    return 0xff;
}

// 0x000ac630
void* CPlayerPed::GetFloor()
{
    if (!m_pPed || (m_pPed->dwStateFlags & 0x100) || !GamePool_Ped_GetAt(m_dwGTAId))
        return 0;
    BYTE collision[52];
    VECTOR origin, target;
    void* entity;
    origin.X = m_pPed->mat->pos.X;
    origin.Y = m_pPed->mat->pos.Y;
    origin.Z = m_pPed->mat->pos.Z - 0.25f;
    target.X = origin.X;
    target.Y = origin.Y;
    target.Z = origin.Z - 1.75f;
    ProcessLineOfSight(&origin, &target, collision, &entity, 0, 1, 0, 1, 0, 0, 0, 0);
    return entity;
}

// 0x000ac6e0
void* CPlayerPed::GetCurrentWeaponInfo()
{
    void* info;
    if (m_pPed)
    {
        PED_TYPE*& ped = m_pPed;
        void* weapon = pGame->GetWeaponInfo(*(ped ? &ped->WeaponSlots[ped->byteCurWeaponSlot].dwType : 0), 1);
        // clang-format off
        __asm
        {
            mov ebx, weapon
            lea eax, [ebx+0x24]
            mov info, eax
        }
        // clang-format on
    }
    return info;
}

// 0x000ac730
void CPlayerPed::HandsUp()
{
    if (m_pPed && !(m_pPed->dwStateFlags & 0x100) && CEntity::DoesExist() && GamePool_Ped_GetAt(m_dwGTAId))
        ScriptCommand(&actor_task_handsup, m_dwGTAId, -2);
}

// 0x000ac780
BOOL CPlayerPed::HasHandsUp()
{
    if (m_pPed && !(m_pPed->dwStateFlags & 0x100) && CEntity::DoesExist() && GamePool_Ped_GetAt(m_dwGTAId))
    {
        PED_TASKS_TYPE* manager = m_pPed->Tasks;
        DWORD* task = manager->pdwJumpJetPack;
        // GTA SA virtual address: task vtable0x0085a29c.
        if (!task)
            return FALSE;
        return *task == 0x85a29c;
    }
    return FALSE;
}

// 0x000ac7e0
void CPlayerPed::HoldItem(DWORD object)
{
    if (m_pPed && CEntity::DoesExist() && GamePool_Ped_GetAt(m_dwGTAId))
    {
        PED_TYPE* ped = m_pPed;
        // clang-format off
        // GTA SA virtual address: 0x005e4390, ECX backend, arguments object/1.
        __asm { push 1
            push object
            mov ecx,ped
            mov ebx,0x5e4390
            call ebx
        }
        // clang-format on
    }
}

// 0x000ac830
BOOL CPlayerPed::HasTaskType211()
{
    PED_TYPE* ped = m_pPed;
    if (!ped || (ped->dwStateFlags & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    DWORD* task = ped->Tasks->pdwJumpJetPack;
    return task ? GetTaskTypeFromTask(task) == 211 : FALSE;
}

// 0x000ac870
BOOL CPlayerPed::IsFighting()
{
    PED_TYPE* ped = m_pPed;
    if (!ped || (ped->dwStateFlags & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = ped->Tasks->pdwFighting;
    return task ? GetTaskTypeFromTask(task) == 1016 : FALSE;
}

// 0x000ac8b0
BOOL CPlayerPed::HasTaskType208()
{
    PED_TYPE* ped = m_pPed;
    if (!ped || (ped->dwStateFlags & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = ped->Tasks->pdwDamage;
    return task ? GetTaskTypeFromTask(task) == 208 : FALSE;
}

// 0x000ac8f0
BOOL CPlayerPed::HasTaskType268()
{
    PED_TYPE* ped = m_pPed;
    if (ped && !(ped->dwStateFlags & 0x100))
    {
        void* task = ped->Tasks->pdwSwimWasted;
        if (task)
            return GetTaskTypeFromTask(task) == 0x10c;
    }
    return FALSE;
}

// 0x000ac930
void CPlayerPed::StartJetpack()
{
    if (m_pPed)
    {
        *pbyteCurrentPlayer = m_bytePlayerNumber;
        MATRIX4X4* matrix = m_pPed->mat;
        TeleportTo(matrix->pos.X, matrix->pos.Y, matrix->pos.Z);
        // clang-format off
        // GTA SA virtual address: 0x00439600, no stack arguments.
        __asm mov eax, 0x439600
        __asm call eax
        // clang-format on
        *pbyteCurrentPlayer = 0;
    }
}

// 0x000ac980
void CPlayerPed::StopJetpack()
{
    PED_TYPE* ped = m_pPed;
    if (ped && !(ped->dwStateFlags & 0x100))
    {
        PED_TASKS_TYPE* manager = ped->Tasks;
        DWORD* task = manager->pdwJumpJetPack;
        // GTA SA virtual addresses: vtable0x008705c4 and callee0x006801d0.
        if (task && *task == 0x8705c4)
        {
            void* backendTask = task;
            // clang-format off
            __asm { mov ecx,backendTask
                mov edx,0x6801d0
                push 1
                call edx
            }
            // clang-format on
            manager = m_pPed->Tasks;
            manager->pdwJumpJetPack = 0;
        }
    }
}

// 0x000ac9e0
BOOL CPlayerPed::IsInJetpackMode()
{
    PED_TYPE* ped = m_pPed;
    if (!ped || (ped->dwStateFlags & 0x100))
        return FALSE;
    PED_TASKS_TYPE* tasks = ped->Tasks;
    DWORD* task = tasks->pdwJumpJetPack;
    // GTA SA virtual address: 0x008705c4, native task vtable comparison.
    if (!task)
        return FALSE;
    return *task == 0x8705c4;
}

// 0x000aca20
BOOL CPlayerPed::HasAimTarget()
{
    PED_TYPE* ped = m_pPed;
    if (!ped)
        return FALSE;
    if (ped->pGoggles || m_bGoggles)
        return TRUE;
    return FALSE;
}

// Unreferenced in the original binary.
// 0x000aca50
BOOL CPlayerPed::Stub000aca50()
{
    return FALSE;
}

// 0x000aca60
BOOL CPlayerPed::IsCarrying()
{
    return m_bCarrying != 0;
}

// 0x000aca70
void CPlayerPed::SetCarrying(DWORD state)
{
    m_bCarrying = state;
    if (state)
    {
        m_bCrouchDisabled = 1;
        m_bJumpDisabled = 1;
        m_bSprintDisabled = 1;
    }
    else
    {
        m_bCrouchDisabled = 0;
        m_bJumpDisabled = 0;
        m_bSprintDisabled = 0;
    }
}

// 0x000acab0
void CPlayerPed::ProcessCarrying()
{
    if (!m_bCarrying || !m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    DWORD weapon;
    ScriptCommand(&get_actor_armed_weapon, m_dwGTAId, &weapon);
    if ((BYTE)weapon)
        SetArmedWeapon(0, 0);
}

// 0x000acb10
BOOL CPlayerPed::IsCuffed()
{
    return m_bCuffed != 0;
}

// 0x000acb20
void CPlayerPed::SetCuffed(DWORD state)
{
    m_bCuffed = state;
    m_bSprintDisabled = state != 0;
}

// 0x000acb40
void CPlayerPed::ProcessCuffed()
{
    if (!m_bCuffed)
        return;
    if (g_deviceObjectEdit && g_deviceObjectEdit->editing)
        m_bSprintDisabled = 0;
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    DWORD weapon;
    ScriptCommand(&get_actor_armed_weapon, m_dwGTAId, &weapon);
    if ((BYTE)weapon)
        SetArmedWeapon(0, 0);
}

// 0x000acbb0
BOOL CPlayerPed::StartPassengerDriveByMode()
{
    PED_TYPE* ped = m_pPed;
    if (!ped || !(ped->dwStateFlags & 0x100) || !ped->pVehicle)
        return FALSE;
    DWORD weapon = GetCurrentWeapon() & 0xff;
    if (weapon == 46)
    {
        SetArmedWeapon(0, 0);
        return FALSE;
    }
    SetArmedWeapon(weapon, 0);
    ScriptCommand(&enter_passenger_driveby, m_dwGTAId, -1, -1, 0.0, 0.0, 0.0, 300.0, 8, 1, 20);
    return TRUE;
}

// 0x000acc50
BOOL CPlayerPed::IsDoingDriveby()
{
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return FALSE;
    DWORD* task = m_pPed->Tasks->pdwJumpJetPack;
    if (task && GetTaskTypeFromTask(task) == 1022)
        return TRUE;
    return FALSE;
}

// 0x000acca0
void CPlayerPed::StopDriveby()
{
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    DWORD* task = m_pPed->Tasks->pdwJumpJetPack;
    if (!task || GetTaskTypeFromTask(task) != 1022)
        return;
    // clang-format off
    // GTA SA virtual address: original task teardown, thiscall/1.
    __asm {
        mov ecx,task
        mov edx,6275e0h
        push 1
        call edx
    }
    // clang-format on
    // Native reloads the backend and task manager after teardown.
    m_pPed->Tasks->pdwJumpJetPack = 0;
}

// 0x000acd10
void CPlayerPed::ExtinguishFire()
{
    if (m_pPed)
    {
        void* state = m_pPed->pFireObject;
        if (state)
        {
            // clang-format off
            // GTA SA virtual address: 0x005393f0, ECX raw state/no arguments.
            __asm { mov ecx,state
                mov eax,0x5393f0
                call eax
            }
            // clang-format on
        }
        PED_TYPE* ped = m_pPed;
        if (ped->dwStateFlags & 0x100)
        {
            VEHICLE_TYPE* vehicle = ped->pVehicle;
            if (vehicle)
            {
                state = vehicle->pFireObject;
                if (state)
                {
                    // clang-format off
                    __asm { mov ecx,state
                        mov eax,0x5393f0
                        call eax
                    }
                    // clang-format on
                }
            }
        }
    }
}

// 0x000acd70
WORD CPlayerPed::GetCurrentWeaponTotalAmmo()
{
    PED_TYPE* ped = m_pPed;
    if (ped)
    {
        WEAPON_SLOT_TYPE* slot = &ped->WeaponSlots[ped->byteCurWeaponSlot];
        if (slot)
        {
            DWORD weapon = slot->dwType;
            if (weapon > 15 && weapon != 46)
                return (WORD)slot->dwAmmo;
        }
        return 0xffff;
    }
    return 0;
}

// 0x000acdb0
WEAPON_SLOT_TYPE* CPlayerPed::FindWeaponSlot(DWORD weapon)
{
    PED_TYPE* ped = m_pPed;
    if (ped)
    {
        for (BYTE index = 0; index < 13; ++index)
        {
            if (ped->WeaponSlots[index].dwType == weapon)
                return &ped->WeaponSlots[index];
        }
    }
    return 0;
}

// 0x000acdf0
void CPlayerPed::SetAnimationSet(const char* name)
{
    if (m_pPed)
        ScriptCommand(&set_actor_animation_set, m_dwGTAId, name);
}

// 0x000ace20
void CPlayerPed::SetMoney(int amount)
{
    ScriptCommand(&set_actor_money, m_dwGTAId, 0);
    ScriptCommand(&set_actor_money, m_dwGTAId, amount);
}

// 0x000ace50
void CPlayerPed::ApplyAnimation(const char* name, const char* library, float speed, DWORD loop, DWORD lockX, DWORD lockY, DWORD freeze, int time)
{
    BOOL loaded = FALSE;
    int wait = 0;
    if (!m_pPed)
        return;
    if (!GamePool_Ped_GetAt(m_dwGTAId))
        return;
    if (!stricmp(library, "SEX"))
        return;
    if (!pGame->IsAnimationLoaded(library))
    {
        pGame->RequestAnimation(library);
        while (!pGame->IsAnimationLoaded(library))
        {
            Sleep(1);
            wait++;
            if (wait == 15)
                return;
        }
        loaded = TRUE;
    }
    ScriptCommand(&g_pedApplyAnimationCommand, m_dwGTAId, name, library, (double)speed, loop, lockX, lockY, freeze, time);
}

// 0x000acf20
BOOL CPlayerPed::IsPerformingAnimation(const char* name)
{
    if (m_pPed)
    {
        if (ScriptCommand(&is_actor_performing_anim, m_dwGTAId, name))
            return TRUE;
    }
    return FALSE;
}

// 0x000acf60
void CPlayerPed::SetInterior(BYTE interior, BOOL refresh)
{
    if (!m_pPed)
        return;
    if (m_bytePlayerNumber == 0)
    {
        ScriptCommand(&select_interior, (DWORD)interior);
        ScriptCommand(&link_actor_to_interior, m_dwGTAId, (DWORD)interior);
        if (refresh)
        {
            MATRIX4X4 matrix;
            GetMatrix(&matrix);
            ScriptCommand(&g_pedRefreshInteriorCommand, (double)matrix.pos.X, (double)matrix.pos.Y);
        }
    }
    else
        ScriptCommand(&link_actor_to_interior, m_dwGTAId, (DWORD)interior);
}

// 0x000ad000
void CPlayerPed::DestroyParachute()
{
    if (m_dwParachuteObject)
    {
        ScriptCommand(&disassociate_object, m_dwParachuteObject, 0.0, 0.0, 0.0, 0);
        ScriptCommand(&g_pedParachuteCleanupCommand, m_dwParachuteObject);
        m_dwParachuteObject = 0;
    }
}

// 0x000ad060
void CPlayerPed::CheckParachuteWeapon()
{
    if (!GamePool_Ped_GetAt(m_dwGTAId) || !DoesExist() || !m_dwParachuteObject)
        return;
    if ((BYTE)GetCurrentWeapon() == 46)
        return;
    ScriptCommand(&disassociate_object, m_dwParachuteObject, 0.0, 0.0, 0.0, 0);
    ScriptCommand(&destroy_object_with_fade, m_dwParachuteObject);
    m_dwParachuteObject = 0;
}

// 0x000ad0f0
BOOL CPlayerPed::OpenParachute()
{
    if (m_dwParachuteObject)
        return TRUE;
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    ScriptCommand(&g_pedBehaviorCreateObjectCommand, 3131, (double)matrix.pos.X, (double)matrix.pos.Y, (double)matrix.pos.Z, &m_dwParachuteObject);
    if (!GamePool_Object_GetAt(m_dwParachuteObject))
    {
        m_dwParachuteObject = 0;
        return FALSE;
    }
    ScriptCommand(&g_pedBehaviorAttachCommand, m_dwParachuteObject, m_dwGTAId, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
    ScriptCommand(&set_object_visible, m_dwParachuteObject, 0);
    ScriptCommand(&set_object_scaling, m_dwParachuteObject, 0.0);
    ScriptCommand(&apply_object_animation, m_dwParachuteObject, "PARA_OPEN_O", "PARACHUTE", 1000.0, 0, 1);
    ScriptCommand(&set_object_visible, m_dwParachuteObject, 1);
    ScriptCommand(&set_object_scaling, m_dwParachuteObject, 1.0);
    return TRUE;
}

// 0x000ad240
void CPlayerPed::ProcessParachuteEvent(const char* name)
{
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    DWORD weapon;
    ScriptCommand(&get_actor_armed_weapon, m_dwGTAId, &weapon);
    if ((BYTE)weapon != 46)
        return;
    if (!strcmp(name, "PARA_OPEN"))
    {
        if (!OpenParachute())
            return;
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        if (!GamePool_FindPlayerPed())
            return;
        MATRIX4X4* local = GamePool_FindPlayerPed()->mat;
        VECTOR position;
        position.X = (matrix.pos.X - local->pos.X) * 0.1f + local->pos.X;
        position.Y = (matrix.pos.Y - local->pos.Y) * 0.1f + local->pos.Y;
        position.Z = (matrix.pos.Z - local->pos.Z) * 0.1f + local->pos.Z;
        ScriptCommand(&g_pedBehaviorEffectCommand, position.X, position.Y, position.Z, 1039);
        return;
    }
    if (!strcmp(name, "PARA_DECEL"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_dwParachuteObject, "PARA_DECEL_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_FLOAT"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_dwParachuteObject, "PARA_FLOAT_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_STEERR"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_dwParachuteObject, "PARA_STEERR_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_STEERL"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_dwParachuteObject, "PARA_STEERL_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_LAND_WATER"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_dwParachuteObject, "PARA_LAND_WATER_O", "PARACHUTE", 1.0, 0, 1);
    }
}

// 0x000ad480
BOOL CPlayerPed::IsOnGround()
{
    return m_pPed && ((BYTE)m_pPed->dwStateFlags & 3) ? TRUE : FALSE;
}

// 0x000ad4a0
void CPlayerPed::ResetDamageEntity()
{
    if (m_pPed)
    {
        m_pPed->pdwDamageEntity = 0;
        m_pPed->dwWeaponUsed = 255;
    }
}

// 0x000ad4d0
void CPlayerPed::SetWeaponModelIndex(int weapon)
{
    if (m_pPed)
    {
        PED_TYPE* ped = m_pPed;
        void* info = pGame->GetWeaponInfo(weapon, 1);
        // clang-format off
        // GTA SA virtual address: 0x005e3990, ECX original backend, argument model.
        __asm { mov ebx,info
            mov eax,[ebx+0xc]
            push eax
            mov ecx,ped
            mov edx,0x5e3990
            call edx
        }
        // clang-format on
    }
}

extern "C"
{
    // MSVC CRT x87 conversion helper, provided by selected runtime.
    // 0x000f9324
    __int64 __cdecl _ftol2();
}

// 0x000ad510
float CPlayerPed::GetAimZ()
{
    if (m_pPed)
    {
        void* state = m_pPed->pPlayerInfo;
        float z;
        // clang-format off
        __asm {
            mov eax, state
            mov ebx, [eax+0x54]
            mov z, ebx
        }
        // clang-format on
        return z;
    }
    return 0.0f;
}

// 0x000ad550
void CPlayerPed::SetAimZ(float value)
{
    if (_isnan(value))
        return;
    if (value > 100.0f || value < -100.0f)
        return;
    if (m_pPed)
    {
        void* state = m_pPed->pPlayerInfo;
        // clang-format off
        __asm {
            mov eax, state
            mov ebx, value
            mov [eax+0x54], ebx
        }
        // clang-format on
    }
}

// 0x000ad5a0
void* CPlayerPed::GetGtaContactEntity()
{
    return m_pPed->pContactEntity;
}

// 0x000ad5b0
void* CPlayerPed::GetGtaContactVehicle()
{
    return m_pPed->pContactVehicle;
}

// 0x000ad5c0
inline DWORD CPlayerPed::GetPedStatPrim()
{
    if (!m_pPed)
        return 0xffffffff;
    return Game_PedStatPrim(m_pPed->nModelIndex);
}

// 0x000ad5e0
inline DWORD CPlayerPed::GetPedStat24()
{
    if (!m_pPed)
        return 0xffffffff;
    return GameReadPedModelTable24(m_pPed->nModelIndex);
}

// 0x000ad600
BOOL CPlayerPed::IsPerformingCustomAnim()
{
    if (!m_pPed)
        return FALSE;
    if (!CEntity::DoesExist())
        return FALSE;
    PED_TASKS_TYPE* tasks = m_pPed->Tasks;
    if (tasks->pdwJumpJetPack)
        return TRUE;
    return FALSE;
}

// 0x000ad640
BOOL CPlayerPed::HasTaskType401()
{
    PED_TYPE* ped = m_pPed;
    // GTA SA virtual address: excluded backend vtable.
    if (!ped)
        return FALSE;
    if (ped->vtable == 0x863c40)
        return FALSE;
    if (!ped->pdwRenderWare)
        return FALSE;
    DWORD* task = ped->Tasks->pdwJumpJetPack;
    if (!task)
        return FALSE;
    if (GetTaskTypeFromTask(task) != 401)
    {
        task = (DWORD*)GetNextTaskFromTask(task);
        while (task)
        {
            if (GetTaskTypeFromTask(task) == 401)
            {
                // Native checks the matching child again, retaining both calls.
                return task && GetTaskTypeFromTask(task) == 401;
            }
            task = (DWORD*)GetNextTaskFromTask(task);
        }
        return FALSE;
    }
    return TRUE;
}

// 0x000ad6d0
void CPlayerPed::StartDancing(int style)
{
    if (style < 0 || style > 3)
        return;
    m_iDanceState = 1;
    m_iDanceStyle = style;
    if (m_bytePlayerNumber == 0)
        ApplyAnimation(DanceIdleLoops[style], DanceStyleLibs[style], 16.0f, 1, 0, 0, 0, -1);
}

// 0x000ad720
void CPlayerPed::StopDancing()
{
    MATRIX4X4 matrix;
    m_iDanceState = 0;
    GetMatrix(&matrix);
    TeleportTo(matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
}

// 0x000ad760
BOOL CPlayerPed::IsDancing()
{
    return m_iDanceState != 0;
}

// 0x000ad770
const char* CPlayerPed::GetDanceAnimForMove(int move)
{
    if (m_iDanceState)
    {
        int style = m_iDanceStyle;
        if (style >= 0 && style <= 2)
        {
            if (GetPedStatPrim() == 5 || GetPedStatPrim() == 22)
                return g_pedDanceMoveTables[0][move];
            return g_pedDanceMoveTables[1][move];
        }
        if (style == 3)
            return g_pedDanceMoveTables[2][move];
    }
    return "";
}

// 0x000ad800
void CPlayerPed::DropStuff()
{
    if (m_dwStuffObject)
    {
        ScriptCommand(&g_pedDropStuff, m_dwGTAId, m_dwStuffObject, 0.0, 0.0, 0.0, 6, 16, "NULL", "NULL", 0);
        m_dwStuffObject = 0;
    }
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    TeleportTo(matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
    m_dwStuffType = 0;
}

// 0x000ad890
DWORD CPlayerPed::GetStuff()
{
    return m_dwStuffType;
}

// 0x000ad8a0
BOOL CPlayerPed::ApplyStuff()
{
    if (!m_dwStuffType)
        return FALSE;
    if (!m_pPed)
        return FALSE;
    if (!CEntity::DoesExist())
        return FALSE;
    GTA_CONTROLSET* keys;
    if (!m_bytePlayerNumber)
        keys = GameGetInternalKeys();
    else
        keys = GameGetPlayerKeys(m_bytePlayerNumber);
    SetArmedWeapon(0, 0);
    if (!m_bytePlayerNumber && !IsPerformingCustomAnim() && keys->current.circle)
    {
        if (m_dwStuffType == 1 || m_dwStuffType == 2 || m_dwStuffType == 3)
        {
            if (GetPedStatPrim() == 5 || GetPedStatPrim() == 22)
                ApplyAnimation("dnk_stndF_loop", "BAR", 4.0f, 0, 0, 0, 0, -1);
            else
                ApplyAnimation("dnk_stndM_loop", "BAR", 4.0f, 0, 0, 0, 0, -1);
            if (m_dwStuffType != 3)
            {
                m_dwDrunkLevel += 1250;
                if ((int)m_dwDrunkLevel > 50000)
                    m_dwDrunkLevel = 50000;
            }
            return TRUE;
        }
        else if (m_dwStuffType == 4)
        {
            ApplyAnimation("smkcig_prtl", "GANGS", 700.0f, 0, 0, 0, 0, 2750);
            return TRUE;
        }
    }
    return FALSE;
}

// 0x000ad9f0
void CPlayerPed::ProcessDrunk()
{
    float delta = 0.0f;
    int level = (int)m_dwDrunkLevel;
    if (level > 2000 && !m_bytePlayerNumber)
    {
        int shake = (int)((float)level * 0.02f);
        if (shake > 250)
            shake = 250;
        else if (shake < 5)
            shake = 0;
        ScriptCommand(&g_pedDrunkShakeCommand, 0, shake);
        if ((int)m_dwDrunkLevel > 2000)
        {
            PED_TYPE* ped = m_pPed;
            if (ped && (ped->dwStateFlags & 0x100) && !IsAPassenger())
            {
                VEHICLE_TYPE* vehicle = ped->pVehicle;
                if (vehicle && (!g_pedDrunkVehicleTick || GetTickCount() - g_pedDrunkVehicleTick > 200))
                {
                    int outcome = rand() % 40;
                    if (outcome >= 20)
                    {
                        if (outcome > 30)
                            delta = (int)m_dwDrunkLevel < 5000 ? 0.012f : 0.015f;
                        else
                            delta = (int)m_dwDrunkLevel < 5000 ? -0.012f : -0.015f;
                    }
                    if (FloatOffset(vehicle->vecMoveSpeed.X, 0) > 0.05f || FloatOffset(vehicle->vecMoveSpeed.Y, 0) > 0.05f)
                        vehicle->vecTurnSpeed.Z += delta;
                    g_pedDrunkVehicleTick = GetTickCount();
                }
            }
        }
        --m_dwDrunkLevel;
        return;
    }
    if ((int)m_dwDrunkLevel <= 2000 && !m_bytePlayerNumber)
    {
        if (level > 0)
            m_dwDrunkLevel = (DWORD)(level - 1);
        ScriptCommand(&g_pedDrunkShakeCommand, 0, 0);
    }
}

// 0x000adba0
DWORD CPlayerPed::GetDrunkLevel()
{
    return m_dwDrunkLevel;
}

// 0x000adbb0
void CPlayerPed::SetDrunkLevel(DWORD level)
{
    m_dwDrunkLevel = level;
}

// Unreferenced in the original binary.
// 0x000adbc0
void CPlayerPed::Stub000adbc0(int, int, int)
{
}

// 0x000adbd0
void CPlayerPed::ApplyCommandTask(const char* name, int p1, int p2, int p3, const VECTOR* p4, int p5, float p6, int p7, int p8, int p9)
{
    PED_TYPE* ped = m_pPed;
    if (ped)
    {
        // clang-format off
        // GTA SA virtual addresses: receiver0x00c15448, callee0x00618970.
        __asm { push p9
            push p8
            push p7
            push p6
            push p5
            push p4
            push p3
            push p2
            push p1
            push ped
            push name
            mov ecx,0xc15448
            mov edx,0x618970
            call edx
        }
        // clang-format on
    }
}

// 0x000adc20
void CPlayerPed::DestroyCommandTask()
{
    if (m_pPed)
    {
        PED_TASKS_TYPE* manager = m_pPed->Tasks;
        void* task = manager->pdwExtUnk4;
        g_pedCommandTaskSnapshot = task;
        if (task)
        {
            // clang-format off
            // GTA SA virtual address: 0x00639330, ECX published task, argument1.
            __asm { mov ecx,g_pedCommandTaskSnapshot
                mov edx,0x639330
                push 1
                call edx
            }
            // clang-format on
            manager = m_pPed->Tasks;
            manager->pdwExtUnk4 = 0;
        }
    }
}

// 0x000adc70
void CPlayerPed::ToggleCellphone(BOOL enabled)
{
    if (m_pPed)
    {
        m_iCellPhoneEnabled = enabled;
        ScriptCommand(&toggle_actor_cellphone, m_dwGTAId, enabled);
    }
}

// 0x000adca0
BOOL CPlayerPed::IsCellphoneEnabled()
{
    return m_iCellPhoneEnabled;
}

// 0x000adcb0
DWORD CPlayerPed::GetFightingStyle()
{
    PED_TYPE* ped = m_pPed;
    if (!ped)
        return (DWORD)ped;
    return ((BYTE*)ped)[0x72d];
}

// 0x000adcd0
void CPlayerPed::SetFightingStyle(int style)
{
    if (m_pPed)
        ScriptCommand(&set_fighting_style, m_dwGTAId, style, 6);
}

// 0x000add00
void CPlayerPed::StartPissing()
{
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId) || m_iPissingState)
        return;
    if (m_bytePlayerNumber == 0)
        ApplyAnimation("PISS_LOOP", "PAULNMAC", 4.0f, 1, 0, 0, 0, -1);
    ScriptCommand(&attach_particle_to_actor2, "PETROLCAN", m_dwGTAId, 0.0, 0.57999998331069946, (-0.079999998211860657), 0.0, 0.0099999997764825821, 0.0, 1,
                  &m_dwPissParticlesHandle);
    ScriptCommand(&make_particle_visible, *&m_dwPissParticlesHandle);
    m_iPissingState = 1;
}

// 0x000adde0
void CPlayerPed::StopPissing()
{
    if (m_pPed && GamePool_Ped_GetAt(m_dwGTAId) && m_iPissingState)
    {
        if (m_dwPissParticlesHandle)
        {
            ScriptCommand(&destroy_particle, m_dwPissParticlesHandle);
            m_dwPissParticlesHandle = 0;
        }
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        TeleportTo(matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
        m_iPissingState = 0;
    }
}

// 0x000ade60
BOOL CPlayerPed::IsPissing()
{
    return m_iPissingState;
}

// 0x000ade70
void CPlayerPed::ProcessVehicleHorn()
{
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    GTA_CONTROLSET* keys;
    BYTE player = m_bytePlayerNumber;
    if (!player)
        keys = GameGetInternalKeys();
    else
        keys = GameGetPlayerKeys(player);
    PED_TYPE* ped = m_pPed;
    VEHICLE_TYPE* vehicle = ped->pVehicle;
    if (vehicle && (ped->dwStateFlags & 0x100) && vehicle->pDriver == ped)
        vehicle->byteHorn2 = keys->current.leftShock != 0;
}

// 0x000adee0
const char* CPlayerPed::GetLoadedShoppingDataSubsection()
{
    if (!m_pPed)
        return 0;
    // GTA SA virtual address: 0x00a9a7d8; returns the address, not a pointer loaded there.
    return GamePool_Ped_GetAt(m_dwGTAId) ? (const char*)0xa9a7d8 : 0;
}

// Raw quaternion DWORDs from the native animation-frame tables.

// 0x000adf00
void CPlayerPed::LoadShoppingDataSubsection(const char* name)
{
    if (strlen(name) <= 8)
    {
        // clang-format off
        // GTA SA virtual address: 0x0049bbe0, cdecl.
        __asm { push name
            mov edx,0x49bbe0
            call edx
            pop edx
        }
        // clang-format on
    }
}

// 0x000adf30
const char* CPlayerPed::GetShoppingName()
{
    if (!m_pPed)
        return 0;
    if (!GamePool_Ped_GetAt(m_dwGTAId))
        return 0;
    PED_TYPE* ped = m_pPed;
    const char* name = 0;
    // clang-format off
    __asm {
        mov eax, ped
        mov ebx, [eax+0x78c]
        mov name, ebx
    }
    // clang-format on
    return name;
}

// 0x000adf80
void CPlayerPed::SetShoppingName(const char* name)
{
    if (!m_pPed)
        return;
    if (!GamePool_Ped_GetAt(m_dwGTAId))
        return;
    PED_TYPE* ped = m_pPed;
    if (name && strlen(name))
    {
        if (strlen(name) > 31)
            return;
        memset(g_pedShoppingName, 0, 32);
        strncpy(g_pedShoppingName, name, 32);
        // clang-format off
        __asm {
            mov eax, ped
            mov ebx, offset g_pedShoppingName
            mov [eax+0x78c], ebx
        }
        // clang-format on
    }
    else
    {
        // clang-format off
        __asm {
            mov eax, ped
            mov byte ptr [eax+0x78c], 0
        }
        // clang-format on
    }
}

// 0x000ae050
void CPlayerPed::SetWeaponSkill(int skill, WORD value)
{
    BYTE player = m_bytePlayerNumber;
    if (!player)
        return GameSetLocalPlayerSkillLevel(skill, value);
    GameSetRemotePlayerSkillLevel(player, skill, value);
}

// 0x000ae080
DWORD CPlayerPed::GetBonePosition(int bone, VECTOR* position)
{
    // GTA SA virtual addresses: excluded vtable0x00863c40, callee0x005e4280.
    if (!m_pPed)
        return 0;
    if (m_pPed->vtable == 0x863c40)
        return 0;
    PED_TYPE* ped = m_pPed;
    DWORD result;
    // clang-format off
    __asm { push 0
        push bone
        push position
        mov ecx,ped
        mov edx,0x5e4280
        call edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000ae0d0
DWORD CPlayerPed::GetTransformedBonePosition(DWORD first, DWORD second)
{
    if (!m_pPed)
        return 0;
    if (m_pPed->vtable == 0x863c40)
        return 0;
    PED_TYPE* ped = m_pPed;
    DWORD result;
    // clang-format off
    // GTA SA virtual address: thiscall backend(second,first,0).
    __asm {
        push 0
        push first
        push second
        mov ecx,ped
        mov edx,5e01c0h
        call edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000ae120
void CPlayerPed::ResetLocalControlWord()
{
    // GTA SA virtual address: local control word.
    *(WORD*)0xb7cedc = 0;
}

// 0x000ae130
void CPlayerPed::UpdateClumpAnimations(float timeStep, DWORD onScreen)
{
    if (!m_pPed)
        return;
    void* clump = GetRwObject();
    if (clump)
        GameRwUpdateClumpAnimations(clump, timeStep, onScreen);
}

// 0x000ae160
void CPlayerPed::ApplyClumpAnimation(int mode, DWORD first, DWORD second, DWORD third)
{
    if (!m_pPed || m_pPed->vtable == 0x863c40 || !m_pPed->pdwRenderWare)
        return;
    void* clump = m_pPed->pdwRenderWare;
    // GTA SA virtual addresses: native clump animation backends.
    if (mode == 1)
    {
        // clang-format off
        __asm {
            push second
            push first
            push clump
            mov edx, 0x4d3aa0
            call edx
            add esp, 0xc
        }
        // clang-format on
    }
    else if (mode == 2)
    {
        // clang-format off
        __asm {
            push third
            push second
            push first
            push clump
            mov edx, 0x4d4610
            call edx
            add esp, 0x10
        }
        // clang-format on
    }
}

// 0x000ae1d0
BYTE* CPlayerPed::GetControlFlags()
{
    return m_bytePlayerNumber ? GameGetPlayerControlFlags(m_bytePlayerNumber) : 0;
}

// 0x000ae1f0
DWORD CPlayerPed::PackAnimationTask(const void* task)
{
    const BYTE* data = (const BYTE*)task;
    WORD index = GameFindAnimation((const char*)data + 0x28, (const char*)data + 0x10);
    BYTE speed = (BYTE)*(const float*)(data + 0x38);
    DWORD flags = *(const DWORD*)(data + 0x5c);
    BYTE loop = 0;
    BYTE lockX = 0;
    BYTE lockY = 0;
    BYTE freeze = 1;
    BYTE direction = 0;
    if (flags & 2)
        loop = 1;
    if (flags & 0x40)
        lockX = 1;
    if (flags & 0x80)
        lockY = 1;
    if (flags & 8)
        freeze = 0;
    int time = *(const int*)(data + 0x40);
    if (time > 0)
        direction = 2;
    else if (time == 0)
        direction = 0;
    else if (time < 0)
        direction = 1;
    DWORD packed = direction;
    packed = (packed << 1) | freeze;
    packed = (packed << 1) | lockY;
    packed = (packed << 1) | lockX;
    packed = (packed << 1) | loop;
    packed = (packed << 8) | speed;
    return (packed << 16) | (short)index;
}

// 0x000ae2a0
DWORD CPlayerPed::PackQueuedAnimation()
{
    DWORD key = GameGetAnimationGroupKey(g_hookQueuedAnimationGroup, g_hookQueuedAnimationId);
    short index = (short)GameFindAnimationByKey(key);
    BYTE speed = (BYTE)(int)*(float*)&g_hookQueuedAnimationBlend;
    return (DWORD)(int)index | ((0xffff8000u | (DWORD)speed) << 16);
}

// 0x000ae2e0
void* CPlayerPed::FindAnimationTask()
{
    DWORD* task = m_pPed->Tasks->pdwJumpJetPack;
    if (!task)
        return 0;
    if (GetTaskTypeFromTask(task) == 401 || GetTaskTypeFromTask(task) == 934)
        return task;
    task = (DWORD*)GetNextTaskFromTask(task);
    while (task)
    {
        if (GetTaskTypeFromTask(task) == 401 || GetTaskTypeFromTask(task) == 934)
        {
            // Native repeats the matching-child type tests before returning it.
            if (task && (GetTaskTypeFromTask(task) == 401 || GetTaskTypeFromTask(task) == 934))
                return task;
            return 0;
        }
        task = (DWORD*)GetNextTaskFromTask(task);
    }
    return 0;
}

// 0x000ae390
DWORD CPlayerPed::GetPackedAnimation()
{
    PED_TYPE* ped = m_pPed;
    if (!ped)
        return 0;
    if (ped->vtable == 0x863c40)
        return 0;
    if (!ped->pdwRenderWare)
        return 0;
    void* task = FindAnimationTask();
    return task ? PackAnimationTask(task) : PackQueuedAnimation();
}

// 0x000ae3d0
void CPlayerPed::ApplyPackedAnimation(DWORD packed)
{
    if (!m_pPed || m_pPed->vtable == 0x863c40 || !m_pPed->pdwRenderWare)
        return;
    WORD index = (WORD)packed;
    int time = 0;
    packed >>= 16;
    float speed = (float)(packed & 0xff);
    packed >>= 8;
    BYTE loop = (BYTE)(packed & 1);
    packed >>= 1;
    BYTE lockX = (BYTE)(packed & 1);
    packed >>= 1;
    BYTE lockY = (BYTE)(packed & 1);
    packed >>= 1;
    BYTE freeze = (BYTE)(packed & 1);
    packed >>= 1;
    BYTE direction = (BYTE)(packed & 3);
    if (direction == 2)
        time = 1;
    else if (direction == 1)
        time = -1;
    else if (direction == 0)
        time = 0;
    char* combined = GameGetAnimationName((short)index);
    char library[32], name[32];
    memset(library, 0, sizeof(library));
    memset(name, 0, sizeof(name));
    if (combined)
    {
        char* separator = strchr(combined, ':');
        if (separator)
        {
            // Retain native unbounded split/copy behavior; do not add truncation.
            strncpy(library, combined, separator - combined);
            strcpy(name, separator + 1);
            ApplyAnimation(name, library, speed, loop, lockX, lockY, freeze, time);
        }
    }
    if (!strcmp(library, "PARACHUTE"))
        ProcessParachuteEvent(name);
}

// 0x000ae560
int CPlayerPed::GetBoneId(int bone)
{
    PED_TYPE* ped = m_pPed;
    int id;
    // clang-format off
    __asm {
        mov edi, ped
        mov eax, bone
        mov edx, [edi+eax*4+0x488]
        mov eax, [edx+0x14]
        mov id, eax
    }
    // clang-format on
    return id;
}

// 0x000ae590
DWORD CPlayerPed::GetBoneHierarchyFlags()
{
    if (!m_pPed)
        return 0;
    if (m_pPed->vtable == 0x863c40)
        return 0;
    if (!m_pPed->pdwRenderWare)
        return 0;
    void* clump = m_pPed->pdwRenderWare;
    // GTA SA virtual address: clump animation hierarchy lookup.
    DWORD function = 0x734a40;
    DWORD result;
    // clang-format off
    __asm {
        push clump
        mov edx, function
        call edx
        pop edx
        mov edx, [eax+0]
        mov result, edx
    }
    // clang-format on
    return result;
}

// 0x000ae5e0
int CPlayerPed::GetBoneCount()
{
    if (!m_pPed)
        return 0;
    if (m_pPed->vtable == 0x863c40)
        return 0;
    if (!m_pPed->pdwRenderWare)
        return 0;
    void* clump = m_pPed->pdwRenderWare;
    // GTA SA virtual address: clump animation hierarchy lookup.
    DWORD function = 0x734a40;
    int result;
    // clang-format off
    __asm {
        push clump
        mov edx, function
        call edx
        pop edx
        mov edx, [eax+4]
        mov result, edx
    }
    // clang-format on
    return result;
}

// 0x000ae630
MATRIX4X4* CPlayerPed::GetBoneMatrices()
{
    if (!m_pPed)
        return 0;
    if (m_pPed->vtable == 0x863c40)
        return 0;
    if (!m_pPed->pdwRenderWare)
        return 0;
    void* clump = m_pPed->pdwRenderWare;
    // GTA SA virtual address: clump animation hierarchy lookup.
    DWORD function = 0x734a40;
    MATRIX4X4* result;
    // clang-format off
    __asm {
        push clump
        mov edx, function
        call edx
        pop edx
        mov edx, [eax+8]
        mov result, edx
    }
    // clang-format on
    return result;
}

// 0x000ae680
void CPlayerPed::GetBoneMatrixById(MATRIX4X4* out, int bone)
{
    // GTA SA virtual address: excluded vtable 0x00863c40.
    if (!m_pPed || m_pPed->vtable == 0x863c40)
        return;
    if (!m_pPed->pdwRenderWare)
        return;
    DWORD clump = (DWORD)m_pPed->pdwRenderWare;
    // GTA SA virtual addresses: hierarchy lookup and US/EU bone-index lookup.
    DWORD hierarchy = 0;
    DWORD getHierarchy, getIndex;
    if (iGtaVersion == 1)
    {
        getHierarchy = 0x734a40;
        getIndex = 0x7c51a0;
    }
    else
    {
        getHierarchy = 0x734a40;
        getIndex = 0x7c51e0;
    }
    int index;
    MATRIX4X4* matrices;
    // clang-format off
    __asm {
        push clump
        mov edx, getHierarchy
        call edx
        pop edx
        mov hierarchy, eax
        push bone
        push hierarchy
        mov edx, getIndex
        call edx
        pop edx
        pop edx
        mov index, eax
        mov eax, hierarchy
        mov edx, [eax+8]
        mov matrices, edx
    }
    // clang-format on
    matrices = &matrices[index];
    memcpy(out, matrices, sizeof(MATRIX4X4));
}

// 0x000ae710
void CPlayerPed::SetBoneMatrixById(const MATRIX4X4* matrix, int bone)
{
    if (!m_pPed || m_pPed->vtable == 0x863c40)
        return;
    if (!m_pPed->pdwRenderWare)
        return;
    DWORD clump = (DWORD)m_pPed->pdwRenderWare;
    // GTA SA virtual addresses: hierarchy lookup and US/EU bone-index lookup.
    DWORD hierarchy = 0;
    DWORD getHierarchy, getIndex;
    if (iGtaVersion == 1)
    {
        getHierarchy = 0x734a40;
        getIndex = 0x7c51a0;
    }
    else
    {
        getHierarchy = 0x734a40;
        getIndex = 0x7c51e0;
    }
    int index;
    MATRIX4X4* matrices;
    // clang-format off
    __asm {
        push clump
        mov edx, getHierarchy
        call edx
        pop edx
        mov hierarchy, eax
        push bone
        push hierarchy
        mov edx, getIndex
        call edx
        pop edx
        pop edx
        mov index, eax
        mov eax, hierarchy
        mov edx, [eax+8]
        mov matrices, edx
    }
    matrices = &matrices[index];
    memcpy(matrices, matrix, sizeof(MATRIX4X4));
    // Clears the native RW matrix flags.
    __asm {
        mov eax, matrices
        and dword ptr [eax+0xc], 0xfffdfffc
    }
    // clang-format on
}

// 0x000ae7b0
inline void* CPlayerPed::GetBoneQuaternion(int bone)
{
    // GTA SA virtual address: excluded vtable 0x00863c40.
    if (!m_pPed)
        return 0;
    if (m_pPed->vtable == 0x863c40)
        return 0;
    if (!m_pPed->pdwRenderWare)
        return 0;
    void* clump = m_pPed->pdwRenderWare;
    GameAnimHierarchy* hierarchy = 0;
    // GTA SA virtual address: clump animation hierarchy lookup.
    DWORD function = 0x734a40;
    // clang-format off
    __asm {
        push clump
        mov edx, function
        call edx
        pop edx
        mov hierarchy, eax
    }
    // clang-format on
    GameAnimInterpolator* animation = hierarchy->animation;
    return &animation->frames[animation->frameSize * bone];
}

// 0x000ae810
void CPlayerPed::GetBoneMatrix(MATRIX4X4* out, int bone)
{
    PED_TYPE* ped = m_pPed;
    int id;
    // clang-format off
    __asm {
        mov edi, ped
        mov eax, bone
        mov edx, [edi+eax*4+0x488]
        mov eax, [edx+0x14]
        mov id, eax
    }
    // clang-format on
    GetBoneMatrixById(out, id);
}

// 0x000ae850
void CPlayerPed::SetBoneMatrix(const MATRIX4X4* matrix, int bone)
{
    PED_TYPE* ped = m_pPed;
    int id;
    // clang-format off
    __asm {
        mov edi, ped
        mov eax, bone
        mov edx, [edi+eax*4+0x488]
        mov eax, [edx+0x14]
        mov id, eax
    }
    // clang-format on
    SetBoneMatrixById(matrix, id);
}

// 0x000ae890
__forceinline void CPlayerPed::UpdateBoneMatrices()
{
    PED_TYPE* ped = m_pPed;
    if (ped)
    {
        // clang-format off
        // GTA SA virtual address: native thiscall backend.
        __asm {
            mov ecx,ped
            mov eax,532b20h
            call eax
        }
        // clang-format on
    }
}

// 0x000ae8b0
void CPlayerPed::ApplyCarryPose()
{
    for (int i = 0; i < 12; i++)
    {
        int bone = g_pedCarryPose[i].bone;
        // GTA SA virtual address: excluded vtable 0x00863c40.
        if (m_pPed && m_pPed->vtable != 0x863c40 && m_pPed->pdwRenderWare)
        {
            void* clump = m_pPed->pdwRenderWare;
            GameAnimHierarchy* hierarchy = 0;
            // GTA SA virtual address: clump animation hierarchy lookup.
            DWORD function = 0x734a40;
            // clang-format off
            __asm {
                push clump
                mov edx, function
                call edx
                pop edx
                mov hierarchy, eax
            }
            // clang-format on
            GameAnimInterpolator* animation = hierarchy->animation;
            GameQuaternion* rotation = (GameQuaternion*)&animation->frames[animation->frameSize * bone];
            if (rotation)
                *rotation = g_pedCarryPose[i].rotation;
        }
    }
    PED_TYPE* backend = m_pPed;
    if (backend)
    {
        // clang-format off
        // GTA SA virtual address: update ped bone matrices, thiscall.
        __asm {
            mov ecx,backend
            mov eax,532b20h
            call eax
        }
        // clang-format on
    }
}

// 0x000ae960
float CPlayerPed::GetArmBoneDistance()
{
    MATRIX4X4 first, second;
    memset(&first, 0, 64);
    memset(&second, 0, 64);
    {
        int bone = 5;
        PED_TYPE* ped = m_pPed;
        int id;
        // clang-format off
        __asm {
            mov edi, ped
            mov eax, bone
            mov edx, [edi+eax*4+0x488]
            mov eax, [edx+0x14]
            mov id, eax
        }
        // clang-format on
        GetBoneMatrixById(&first, id);
    }
    {
        int bone = 6;
        PED_TYPE* ped = m_pPed;
        int id;
        // clang-format off
        __asm {
            mov edi, ped
            mov eax, bone
            mov edx, [edi+eax*4+0x488]
            mov eax, [edx+0x14]
            mov id, eax
        }
        // clang-format on
        GetBoneMatrixById(&second, id);
    }
    return DistanceBetweenPoints(first.pos.X, first.pos.Y, first.pos.Z, second.pos.X, second.pos.Y, second.pos.Z);
}

// 0x000aea30
BOOL CPlayerPed::HasAccessory()
{
    for (int i = 0; i < 10; ++i)
        if (m_bAccessorySlotState[i] == 1)
            return TRUE;
    return FALSE;
}

// 0x000aea50
void CPlayerPed::DeleteAccessory(int index)
{
    if (index < 0 || index >= 10 || m_bAccessorySlotState[index] != 1)
        return;
    if (m_pAccessoryObjects[index])
    {
        delete m_pAccessoryObjects[index];
        m_pAccessoryObjects[index] = 0;
    }
    memset(&m_AccessoryInfo[index], 0, sizeof(m_AccessoryInfo[index]));
    m_bAccessorySlotState[index] = 0;
}

// 0x000aeab0
BOOL CPlayerPed::GetAccessoryState(int index)
{
    if (index < 0 || index >= 10)
        return FALSE;
    return m_bAccessorySlotState[index] == 1;
}

// 0x000aeae0
void CPlayerPed::GetAimOffsetMatrix(MATRIX4X4* matrix)
{
    int bone = 2;
    PED_TYPE* ped = m_pPed;
    int id;
    // clang-format off
    __asm {
        mov edi, ped
        mov eax, bone
        mov edx, [edi+eax*4+0x488]
        mov eax, [edx+0x14]
        mov id, eax
    }
    // clang-format on
    GetBoneMatrixById(matrix, id);
    CAMERA_AIM* aim = GameGetInternalAim();
    // Native float constants at RVAs 0011b31c and 0011f384.
    matrix->pos.X = aim->front.x * 0.04f + matrix->pos.X;
    matrix->pos.Y = aim->front.y * 0.04f + matrix->pos.Y;
    matrix->pos.Z = matrix->pos.Z + 0.08f;
}

// 0x000aeb60
void* CPlayerPed::GetAimedPed()
{
    PED_TYPE* ped = m_pPed;
    // GTA SA virtual address: excluded vtable0x00863c40.
    if (!ped)
        return 0;
    if (ped->vtable == 0x863c40)
        return 0;
    if (!ped->pdwRenderWare)
        return 0;
    return ped->pTarget;
}

// 0x000aeb90
void CPlayerPed::DrawBoneIds()
{
    int bone = 0;
    if (!pLabel)
        return;
    pLabel->Begin();
    MATRIX4X4 matrix;
    for (; bone != 64; bone++)
    {
        GetBoneMatrixById(&matrix, bone);
        VECTOR position;
        memcpy(&position, &matrix.pos, 12);
        char text[256];
        sprintf(text, "%d", bone);
        pLabel->Draw(&position, text, 0xffffffff, 1, 0);
    }
    pLabel->End();
}

// 0x000aec20
void CPlayerPed::DrawMappedBoneIds()
{
    int i = 1;
    if (!pLabel)
        return;
    pLabel->Begin();
    MATRIX4X4 matrix;
    for (; i <= 18; i++)
    {
        int bone = i;
        PED_TYPE* ped = m_pPed;
        int id;
        // clang-format off
        __asm {
            mov edi, ped
            mov eax, bone
            mov edx, [edi+eax*4+0x488]
            mov eax, [edx+0x14]
            mov id, eax
        }
        // clang-format on
        GetBoneMatrixById(&matrix, id);
        VECTOR position;
        memcpy(&position, &matrix.pos, 12);
        char text[256];
        sprintf(text, "%d", i);
        pLabel->Draw(&position, text, 0xffffffff, 1, 0);
    }
    pLabel->End();
}

// 0x000aecf0
void CPlayerPed::DrawAnimationFrameIds()
{
    int bone = 0;
    if (!pLabel)
        return;
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    pLabel->Begin();
    for (; bone != 30; bone++)
    {
        if (!m_pPed || m_pPed->vtable == 0x863c40 || !m_pPed->pdwRenderWare)
            continue;
        void* clump = m_pPed->pdwRenderWare;
        GameAnimHierarchy* hierarchy = 0;
        DWORD function = 0x734a40;
        // clang-format off
        __asm {
            push clump
            mov edx, function
            call edx
            pop edx
            mov hierarchy, eax
        }
        // clang-format on
        GameAnimInterpolator* animation = hierarchy->animation;
        GameAnimFrame* frame = (GameAnimFrame*)&animation->frames[animation->frameSize * bone];
        if (!frame)
            continue;
        VECTOR position;
        GameTransformPoint(&position, &matrix, &frame->translation);
        char text[256];
        {
            VECTOR labelPosition = position;
            sprintf(text, "%d", bone);
            pLabel->Draw(&labelPosition, text, 0xffffffff, 1, 0);
        }
    }
    pLabel->End();
}

// 0x000aedf0
void CPlayerPed::UpdateAndDrawBoneIds()
{
    UpdateBoneMatrices();
    DrawBoneIds();
}

// 0x000aee20
float CPlayerPed::GetRootPoseFactor()
{
    void* quaternion = GetBoneQuaternion(0);
    if (!quaternion)
        return 0.0f;
    VECTOR axis = {0, 0, 0};
    float angle = 0.0f;
    GameQueryRwQuaternionAngle(quaternion, &axis, &angle);
    // Native returns the subtraction in extended ST0, without a float spill.
    return 1.0f - axis.Z;
}

// 0x000aee80
void CPlayerPed::SetBulletData(PedBulletData* data)
{
    if (!data)
    {
        m_bHasBulletData = FALSE;
        memset(&m_BulletData, 0, sizeof(m_BulletData));
        return;
    }
    m_bHasBulletData = TRUE;
    m_BulletData.entity = data->entity;
    m_BulletData.origin = data->origin;
    m_BulletData.target = data->target;
    m_BulletData.offset = data->offset;
    if (!m_bytePlayerNumber && pNetGame)
    {
        CPlayerPool* players = pNetGame->GetPlayerPool();
        if (players)
            players->GetLocalPlayer()->SendBulletSyncData(data);
    }
}

// 0x000aef40
void CPlayerPed::SetKeys(WORD mask, WORD leftRight, WORD upDown)
{
    GTA_CONTROLSET* keys = GameGetPlayerKeys(m_bytePlayerNumber);
    if (keys->current.leftStickX && leftRight)
    {
        keys->current.leftStickX = leftRight;
        keys->previous.leftStickX = leftRight;
    }
    else if (leftRight && !keys->current.leftStickX)
    {
        keys->current.leftStickX = leftRight;
        keys->previous.leftStickX = 0;
    }
    else if (!leftRight)
    {
        keys->current.leftStickX = 0;
        keys->previous.leftStickX = 0;
    }
    if (keys->current.leftStickY && upDown)
    {
        keys->current.leftStickY = upDown;
        keys->previous.leftStickY = upDown;
    }
    else if (upDown && !keys->current.leftStickY)
    {
        keys->current.leftStickY = upDown;
        keys->previous.leftStickY = 0;
    }
    else if (!upDown)
    {
        keys->current.leftStickY = 0;
        keys->previous.leftStickY = 0;
    }
    if (mask & 1)
    {
        if (keys->current.leftShoulder1)
        {
            keys->current.leftShoulder1 = 0xff;
            keys->previous.leftShoulder1 = 0xff;
        }
        else
        {
            keys->current.leftShoulder1 = 0xff;
            keys->previous.leftShoulder1 = 0;
        }
    }
    else
    {
        keys->current.leftShoulder1 = 0;
        keys->previous.leftShoulder1 = 0;
    }
    mask >>= 1;
    if (m_pPed && (m_pPed->dwStateFlags & 0x100) && (mask & 1))
    {
        if (keys->current.leftShock)
        {
            keys->current.leftShock = 0xff;
            keys->previous.leftShock = 0xff;
        }
        else
        {
            keys->current.leftShock = 0xff;
            keys->previous.leftShock = 0;
        }
    }
    else
    {
        keys->current.leftShock = 0;
        keys->previous.leftShock = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->current.circle)
        {
            keys->current.circle = 0xff;
            keys->previous.circle = 0xff;
        }
        else
        {
            keys->current.circle = 0xff;
            keys->previous.circle = 0;
        }
    }
    else
    {
        keys->current.circle = 0;
        keys->previous.circle = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->current.cross)
        {
            keys->current.cross = 0xff;
            keys->previous.cross = 0xff;
        }
        else
        {
            keys->current.cross = 0xff;
            keys->previous.cross = 0;
        }
    }
    else
    {
        keys->current.cross = 0;
        keys->previous.cross = 0;
    }
    mask >>= 1;
    // GTA SA virtual address: jetpack task vtable 0x008705c4.
    if ((mask & 1) && !(m_pPed && !(m_pPed->dwStateFlags & 0x100) && m_pPed->Tasks->pdwJumpJetPack && *m_pPed->Tasks->pdwJumpJetPack == 0x8705c4))
    {
        if (keys->current.triangle)
        {
            keys->current.triangle = 0xff;
            keys->previous.triangle = 0xff;
        }
        else
        {
            keys->current.triangle = 0xff;
            keys->previous.triangle = 0;
        }
    }
    else
    {
        keys->current.triangle = 0;
        keys->previous.triangle = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->current.square)
        {
            keys->current.square = 0xff;
            keys->previous.square = 0xff;
        }
        else
        {
            keys->current.square = 0xff;
            keys->previous.square = 0;
        }
    }
    else
    {
        keys->current.square = 0;
        keys->previous.square = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->current.rightShoulder2)
        {
            keys->current.rightShoulder2 = 0xff;
            keys->previous.rightShoulder2 = 0xff;
        }
        else
        {
            keys->current.rightShoulder2 = 0xff;
            keys->previous.rightShoulder2 = 0;
        }
    }
    else
    {
        keys->current.rightShoulder2 = 0;
        keys->previous.rightShoulder2 = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->current.rightShoulder1)
        {
            keys->current.rightShoulder1 = 0xff;
            keys->previous.rightShoulder1 = 0xff;
        }
        else
        {
            keys->current.rightShoulder1 = 0xff;
            keys->previous.rightShoulder1 = 0;
        }
    }
    else
    {
        keys->current.rightShoulder1 = 0;
        keys->previous.rightShoulder1 = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->current.leftShoulder2)
        {
            keys->current.leftShoulder2 = 0xff;
            keys->previous.leftShoulder2 = 0xff;
        }
        else
        {
            keys->current.leftShoulder2 = 0xff;
            keys->previous.leftShoulder2 = 0;
        }
    }
    else
    {
        keys->current.leftShoulder2 = 0;
        keys->previous.leftShoulder2 = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->current.rightShock == 0xff)
        {
            keys->current.rightShock = 0xff;
            keys->previous.rightShock = 0xff;
        }
        else
        {
            keys->current.rightShock = 0xff;
            keys->previous.rightShock = 0;
        }
    }
    else
    {
        keys->current.rightShock = 0;
        keys->previous.rightShock = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->current.pedWalk == 0xff)
        {
            keys->current.pedWalk = 0xff;
            keys->previous.pedWalk = 0xff;
        }
        else
        {
            keys->current.pedWalk = 0xff;
            keys->previous.pedWalk = 0;
        }
    }
    else
    {
        keys->current.pedWalk = 0;
        keys->previous.pedWalk = 0;
    }
    mask >>= 1;
    BYTE value = mask & 3;
    if (value == 2)
    {
        keys->current.rightStickY = (WORD)128;
        keys->previous.rightStickY = (WORD)128;
    }
    else if (value == 1)
    {
        keys->current.rightStickY = (WORD)-128;
        keys->previous.rightStickY = (WORD)-128;
    }
    else
    {
        keys->current.rightStickY = 0;
        keys->previous.rightStickY = 0;
    }
    mask >>= 2;
    value = mask & 3;
    if (value == 2)
    {
        keys->current.rightStickX = (WORD)128;
        keys->previous.rightStickX = (WORD)128;
    }
    else if (value == 1)
    {
        keys->current.rightStickX = (WORD)-128;
        keys->previous.rightStickX = (WORD)-128;
    }
    else
    {
        keys->current.rightStickX = 0;
        keys->previous.rightStickX = 0;
    }
    GameStoreRemotePlayerKeys(m_bytePlayerNumber, keys);
}

// 0x000af1d0
WORD CPlayerPed::GetKeys(WORD* leftRight, WORD* upDown)
{
    WORD result = 0;
    GTA_CONTROLSET* keys = GameGetInternalKeys();
    *leftRight = keys->current.leftStickX;
    *upDown = keys->current.leftStickY;
    if ((short)keys->current.rightStickX > 0)
        result = 1;
    result <<= 1;
    if ((short)keys->current.rightStickX < 0)
        result |= 1;
    result <<= 1;
    if ((short)keys->current.rightStickY > 0)
        result |= 1;
    result <<= 1;
    if ((short)keys->current.rightStickY < 0)
        result |= 1;
    result <<= 1;
    if (keys->current.pedWalk)
        result |= 1;
    result <<= 1;
    if (keys->current.rightShock)
        result |= 1;
    result <<= 1;
    PED_TYPE* ped = m_pPed;
    if (ped && (ped->dwStateFlags & 0x100) && keys->current.leftShoulder2)
        result |= 1;
    result <<= 1;
    if (keys->current.rightShoulder1)
        result |= 1;
    result <<= 1;
    if (ped && (ped->dwStateFlags & 0x100) && keys->current.rightShoulder2)
        result |= 1;
    result <<= 1;
    if (keys->current.square)
        result |= 1;
    result <<= 1;
    BOOL jetpack = FALSE;
    if (ped && !(ped->dwStateFlags & 0x100))
    {
        DWORD* task = ped->Tasks->pdwJumpJetPack;
        // GTA SA virtual address: native jetpack task vtable 0x008705c4.
        if (task && *task == 0x8705c4)
            jetpack = TRUE;
    }
    if (!jetpack && keys->current.triangle)
        result |= 1;
    result <<= 1;
    if (keys->current.cross)
        result |= 1;
    result <<= 1;
    BOOL empty = FALSE;
    if (ped)
    {
        PED_TYPE* current = *(PED_TYPE* volatile*)&m_pPed;
        WEAPON_SLOT_TYPE* slot = &current->WeaponSlots[current->byteCurWeaponSlot];
        if (slot)
        {
            DWORD weapon = slot->dwType;
            if (weapon > 15 && weapon != 46 && !slot->dwAmmo)
                empty = TRUE;
        }
    }
    if (!empty && keys->current.circle)
        result |= 1;
    result <<= 1;
    if (keys->current.leftShock)
        result |= 1;
    result <<= 1;
    if (keys->current.leftShoulder1)
        result |= 1;
    return result;
}

// 0x000af330
void CPlayerPed::ShowMarker(DWORD color)
{
    if (m_dwArrow)
    {
        ScriptCommand(&g_pedDeleteArrowCommand, m_dwArrow);
        m_dwArrow = 0;
    }
    ScriptCommand(&create_arrow_above_actor, m_dwGTAId, &m_dwArrow);
    ScriptCommand(&g_pedArrowColorCommand, m_dwArrow, color);
    ScriptCommand(&show_on_radar2, m_dwArrow, 2);
}

// 0x000af390
void CPlayerPed::GiveWeapon(int weapon, int ammo)
{
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    int model = GameGetWeaponModelIDFromWeaponID(weapon);
    if (model == -1)
        return;
    if (!pGame->IsModelLoaded(model))
    {
        pGame->RequestModel(model, 2);
        pGame->LoadRequestedModels();
        while (!pGame->IsModelLoaded(model))
            Sleep(1);
    }
    *pbyteCurrentPlayer = m_bytePlayerNumber;
    GameStoreLocalPlayerSkills();
    GameSetRemotePlayerSkills(m_bytePlayerNumber);
    PED_TYPE* ped = m_pPed;
    // clang-format off
    // GTA SA virtual address: backend GiveWeapon(weapon,ammo,1), thiscall.
    __asm {
        mov ecx,ped
        push 1
        push ammo
        push weapon
        mov edx,5e6080h
        call edx
    }
    // clang-format on
    GameSetLocalPlayerSkills();
    SetArmedWeapon(weapon, 0);
    *pbyteCurrentPlayer = 0;
}

// 0x000af490
void* CPlayerPed::GetAimHit(VECTOR* position)
{
    void* entity = 0;
    if (!m_pPed)
        return 0;
    if (GetCameraMode() != 4)
        return 0;
    MATRIX4X4 unused;
    GetMatrix(&unused);
    CAMERA_AIM* aim = GameGetInternalAim();
    VECTOR bone;
    GetBonePosition(8, &bone);
    VECTOR origin, target;
    // Native float constants at RVAs 0011bcc8 and 0011c664.
    origin.X = (float)(aim->front.x * 0.2f) + bone.X;
    origin.Y = (float)(aim->front.y * 0.2f) + bone.Y;
    origin.Z = (float)(aim->front.z * 0.2f) + bone.Z;
    target.X = (float)(aim->front.x * 50.0f) + bone.X;
    target.Y = (float)(aim->front.y * 50.0f) + bone.Y;
    target.Z = (float)(aim->front.z * 50.0f) + bone.Z;
    BYTE collision[52];
    ProcessLineOfSight(&origin, &target, collision, &entity, 1, 1, 1, 1, 0, 1, 0, 1);
    // Native ignores AL and tests the returned entity pointer instead.
    if (entity)
    {
        position->X = ((VECTOR*)collision)->X;
        position->Y = ((VECTOR*)collision)->Y;
        position->Z = ((VECTOR*)collision)->Z;
    }
    return entity;
}

// 0x000af5c0
BOOL CPlayerPed::GetWeaponAimOffsets(BOOL alternate, VECTOR* position, VECTOR* weaponOffsetOut)
{
    int bone = 24;
    if (alternate)
        bone = 34;
    VECTOR* weaponOffset = (VECTOR*)GetCurrentWeaponInfo();
    weaponOffsetOut->X = weaponOffset->X;
    weaponOffsetOut->Y = weaponOffset->Y;
    weaponOffsetOut->Z = weaponOffset->Z;
    // GTA SA virtual addresses: excluded vtable 0x00863c40, callee 0x005e4280.
    if (m_pPed && m_pPed->vtable != 0x863c40)
    {
        PED_TYPE* ped = m_pPed;
        DWORD result;
        // clang-format off
        __asm {
            push 0
            push bone
            push position
            mov ecx,ped
            mov edx,0x5e4280
            call edx
            mov result,eax
        }
        // clang-format on
    }
    position->Z = (weaponOffset->Z + position->Z) + 0.15f;
    if (m_pPed && m_pPed->vtable != 0x863c40)
    {
        PED_TYPE* ped = m_pPed;
        DWORD result;
        // clang-format off
        // GTA SA virtual address: thiscall backend(weaponOffsetOut,bone,0).
        __asm {
            push 0
            push bone
            push weaponOffsetOut
            mov ecx,ped
            mov edx,5e01c0h
            call edx
            mov result,eax
        }
        // clang-format on
    }
    return TRUE;
}

// 0x000af670
BOOL CPlayerPed::FireWeapon()
{
    BYTE savedMode;
    WORD savedModeWord;
    if (m_bytePlayerNumber)
    {
        savedMode = *pbyteCameraMode;
        *pbyteCameraMode = GameGetPlayerCameraMode(m_bytePlayerNumber);
        savedModeWord = *wCameraMode2;
        *wCameraMode2 = GameGetPlayerCameraMode(m_bytePlayerNumber);
        if (*wCameraMode2 == 4)
            *wCameraMode2 = 0;
        GameStoreLocalPlayerCameraExtZoom();
        GameSetRemotePlayerCameraExtZoom(m_bytePlayerNumber);
        GameStoreLocalPlayerAim();
        GameSetRemotePlayerAim(m_bytePlayerNumber);
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(m_bytePlayerNumber);
    }
    g_pedFiringContext = this;
    PedBulletData* data = m_bHasBulletData ? &m_BulletData : 0;
    g_pedFiringData = data;
    VECTOR origin = {0, 0, 0}, muzzle = {0, 0, 0};
    DWORD weapon;
    if (m_pPed && GamePool_Ped_GetAt(m_dwGTAId))
    {
        ScriptCommand(&get_actor_armed_weapon, m_dwGTAId, &weapon);
        if ((BYTE)weapon == 34)
        {
            GameWeaponFireSniper((m_pPed ? &m_pPed->WeaponSlots[m_pPed->byteCurWeaponSlot] : 0), m_pPed);
            goto fired;
        }
    }
    GetWeaponAimOffsets(0, &origin, &muzzle);
    GameWeaponFireInstantHit((m_pPed ? &m_pPed->WeaponSlots[m_pPed->byteCurWeaponSlot] : 0), m_pPed, &origin, &muzzle, 0, 0, 0, 0, 1);
fired:
    g_pedFiringContext = 0;
    g_pedFiringData = 0;
    if (m_bytePlayerNumber)
    {
        *pbyteCameraMode = savedMode;
        *wCameraMode2 = savedModeWord;
        GameSetLocalPlayerCameraExtZoom();
        GameSetLocalPlayerAim();
        GameSetLocalPlayerSkills();
    }
    return TRUE;
}

// 0x000af870
void CPlayerPed::GetCameraAimRay(VECTOR* origin, VECTOR* target)
{
    VECTOR source = {0, 0, 0}, destination = {0, 0, 0};
    BYTE savedMode;
    WORD savedModeWord;
    if (m_bytePlayerNumber)
    {
        savedMode = *pbyteCameraMode;
        *pbyteCameraMode = GameGetPlayerCameraMode(m_bytePlayerNumber);
        savedModeWord = *wCameraMode2;
        *wCameraMode2 = GameGetPlayerCameraMode(m_bytePlayerNumber);
        if (*wCameraMode2 == 4)
            *wCameraMode2 = 0;
        GameStoreLocalPlayerCameraExtZoom();
        GameSetRemotePlayerCameraExtZoom(m_bytePlayerNumber);
        GameStoreLocalPlayerAim();
        GameSetRemotePlayerAim(m_bytePlayerNumber);
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(m_bytePlayerNumber);
    }
    GetCameraMode();
    VECTOR* weaponOffset = (VECTOR*)GetCurrentWeaponInfo();
    if (*pbyteCameraMode == 55)
    {
        MATRIX4X4 matrix;
        GetBoneMatrixById(&matrix, m_pPed->pBones[4]->id);
        GameTransformRwPoint(origin, weaponOffset, &matrix);
    }
    else
    {
        if (m_pPed && m_pPed->vtable != 0x863c40)
        {
            PED_TYPE* ped = m_pPed;
            DWORD result;
            // clang-format off
            __asm {
                push 0
                push 24
                push origin
                mov ecx,ped
                mov edx,5e4280h
                call edx
                mov result,eax
            }
            // clang-format on
        }
        origin->Z = (weaponOffset->Z + origin->Z) + 0.15f;
    }
    float range = 300.0f;
    float x = origin->X;
    float y = origin->Y;
    float z = origin->Z;
    // clang-format off
    __asm {
        lea eax,destination
        push eax
        lea eax,source
        push eax
        push z
        push y
        push x
        push range
        mov ecx,0b6f028h
        mov eax,514970h
        call eax
    }
    // clang-format on
    target->X = destination.X;
    target->Y = destination.Y;
    target->Z = destination.Z;
    if (m_bytePlayerNumber)
    {
        *pbyteCameraMode = savedMode;
        *wCameraMode2 = savedModeWord;
        GameSetLocalPlayerSkills();
        GameSetLocalPlayerCameraExtZoom();
        GameSetLocalPlayerAim();
    }
}

// 0x000afa60
void CPlayerPed::EnableGoggles()
{
    if (m_pPed && (m_pPed->pGoggles || m_bGoggles))
        return;
    if (!FindWeaponSlot(44) && !FindWeaponSlot(45))
        GiveWeapon(44, 1);
    CTaskUseGoggles* task = new CTaskUseGoggles;
    // The native allocation/constructor path does not handle a null result here.
    task->ApplyToPed(this);
    m_bGoggles = 1;
}

// 0x000afb10
void CPlayerPed::ClearAimTarget()
{
    if (!m_pPed)
        return;
    if (!m_pPed->pGoggles && !m_bGoggles)
        return;
    m_bGoggles = 0;
    PED_TYPE* ped = m_pPed;
    // clang-format off
    // GTA SA virtual address: native thiscall backend, no arguments.
    __asm {
        mov ecx,ped
        mov eax,5e6010h
        call eax
    }
    // clang-format on
}

// 0x000afb50
void CPlayerPed::SetModelIndex(int model)
{
    PED_TYPE* ped = m_pPed;
    if (GamePool_Ped_GetAt(m_dwGTAId))
    {
        if (!GameIsPedModel(model))
            model = 0;
        if (ped)
        {
            // GTA SA virtual address: persistent one-byte patch0x005a82c0.
            UnFuck((void*)0x5a82c0, 1);
            *(BYTE*)0x5a82c0 = 0xc3;
            DestroyCommandTask();
            CEntity::SetModelIndex(model);
            // clang-format off
            // GTA SA virtual address: 0x004e68d0, ECX original backend+294, argument original backend.
            __asm { mov eax,ped
                lea ecx,[eax+0x294]
                push eax
                mov ebx,0x4e68d0
                call ebx
            }
            // clang-format on
        }
    }
}

// 0x000afbd0
void CPlayerPed::SetDead()
{
    if (!m_dwGTAId || !m_pPed)
        return;
    PED_TYPE* ped = m_pPed;
    if (!(ped->dwStateFlags & 0x100) && ped->Tasks->pdwJumpJetPack && *ped->Tasks->pdwJumpJetPack == 0x8705c4)
        StopJetpack();
    ExtinguishFire();
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    TeleportTo(matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
    m_pPed->fHealth = 0.0f;
    *pbyteCurrentPlayer = m_bytePlayerNumber;
    ScriptCommand(&g_pedKillCommand, m_dwGTAId);
    *pbyteCurrentPlayer = 0;
}

// 0x000afc80
void CPlayerPed::SetAmmo(BYTE weapon, WORD ammo)
{
    if (m_pPed)
    {
        WEAPON_SLOT_TYPE* slot = FindWeaponSlot(weapon);
        if (slot)
            slot->dwAmmo = ammo;
    }
}

// 0x000afcb0
void CPlayerPed::ProcessDancing()
{
    if (!m_iDanceState || !m_pPed || !CEntity::DoesExist() || m_bytePlayerNumber)
        return;
    GTA_CONTROLSET* keys = GameGetInternalKeys();
    short vertical = (short)keys->previous.leftStickY;
    short horizontal = (short)keys->previous.leftStickX;
    if (!IsPerformingCustomAnim())
    {
        int style = m_iDanceStyle;
        ApplyAnimation(DanceIdleLoops[style], DanceStyleLibs[style], 4.0f, 1, 0, 0, 0, 0);
    }
    int alternate = keys->current.cross;
    int move;
    if (vertical > 0 && horizontal == 0 && !alternate)
        move = 0;
    else if (vertical < 0 && horizontal == 0 && !alternate)
        move = 1;
    else if (vertical == 0 && horizontal < 0 && !alternate)
        move = 2;
    else if (vertical == 0 && horizontal > 0 && !alternate)
        move = 3;
    else if (vertical > 0 && horizontal < 0 && !alternate)
        move = 4;
    else if (vertical > 0 && horizontal > 0 && !alternate)
        move = 5;
    else if (vertical < 0 && horizontal < 0 && !alternate)
        move = 6;
    else if (vertical < 0 && horizontal > 0 && !alternate)
        move = 7;
    else if (vertical > 0 && horizontal == 0 && alternate)
        move = 8;
    else if (vertical < 0 && horizontal == 0 && alternate)
        move = 9;
    else if (vertical == 0 && horizontal < 0 && alternate)
        move = 10;
    else if (vertical == 0 && horizontal > 0 && alternate)
        move = 11;
    else if (vertical > 0 && horizontal < 0 && alternate)
        move = 12;
    else if (vertical > 0 && horizontal > 0 && alternate)
        move = 13;
    else if (vertical < 0 && horizontal < 0 && alternate)
        move = 14;
    else if (vertical < 0 && horizontal > 0 && alternate)
        move = 15;
    else
        return;
    if (move == m_iLastDanceMove)
        return;
    m_iLastDanceMove = move;
    const char* animation = GetDanceAnimForMove(move);
    if (animation)
    {
        int style = m_iDanceStyle;
        ApplyAnimation(animation, DanceStyleLibs[style], 4.0f, 0, 0, 0, 0, 0);
    }
}

// 0x000afed0
void CPlayerPed::GiveStuff(int type)
{
    if (m_dwStuffObject)
        DropStuff();
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    if (type == 4)
    {
        ScriptCommand(&g_pedBehaviorCreateObjectCommand, 1485, (double)matrix.pos.X, (double)matrix.pos.Y, (double)matrix.pos.Z, &m_dwStuffObject);
        if (!GamePool_Object_GetAt(m_dwStuffObject))
        {
            m_dwStuffObject = 0;
            return;
        }
        ScriptCommand(&g_pedDropStuff, m_dwGTAId, m_dwStuffObject, 0.0, 0.0, 0.0, 6, 16, "NULL", "NULL", -1);
        m_dwStuffType = 4;
    }
    else if (type == 1)
    {
        ScriptCommand(&g_pedBehaviorCreateObjectCommand, 1543, (double)matrix.pos.X, (double)matrix.pos.Y, (double)matrix.pos.Z, &m_dwStuffObject);
        if (!GamePool_Object_GetAt(m_dwStuffObject))
        {
            m_dwStuffObject = 0;
            return;
        }
        ScriptCommand(&g_pedDropStuff, m_dwGTAId, m_dwStuffObject, 0.05000000074505806, 0.029999999329447746, (-0.30000001192092896), 6, 16, "NULL", "NULL", -1);
        m_dwStuffType = 1;
    }
    else if (type == 2)
    {
        ScriptCommand(&g_pedBehaviorCreateObjectCommand, 1486, (double)matrix.pos.X, (double)matrix.pos.Y, (double)matrix.pos.Z, &m_dwStuffObject);
        if (!GamePool_Object_GetAt(m_dwStuffObject))
        {
            m_dwStuffObject = 0;
            return;
        }
        ScriptCommand(&g_pedDropStuff, m_dwGTAId, m_dwStuffObject, 0.05000000074505806, 0.029999999329447746, (-0.05000000074505806), 6, 16, "NULL", "NULL", -1);
        m_dwStuffType = 2;
    }
    else if (type == 3)
    {
        ScriptCommand(&g_pedBehaviorCreateObjectCommand, 1546, (double)matrix.pos.X, (double)matrix.pos.Y, (double)matrix.pos.Z, &m_dwStuffObject);
        if (!GamePool_Object_GetAt(m_dwStuffObject))
        {
            m_dwStuffObject = 0;
            return;
        }
        ScriptCommand(&g_pedDropStuff, m_dwGTAId, m_dwStuffObject, 0.03999999910593033, 0.10000000149011612, (-0.019999999552965164), 6, 16, "NULL", "NULL", -1);
        m_dwStuffType = 3;
    }
}

// 0x000b0180
void CPlayerPed::ProcessAccessories()
{
    bool bonesUpdated = false;
    for (int i = 0; i < 10; i++)
    {
        if (i < 0 || i >= 10 || m_bAccessorySlotState[i] != 1)
            continue;
        CObject* object = m_pAccessoryObjects[i];
        if (!object || !object->m_pEntity)
            continue;
        if (DoesExist())
        {
            if (!bonesUpdated)
            {
                PED_TYPE* ped = m_pPed;
                if (ped)
                {
                    // clang-format off
                    // GTA SA virtual address: update ped bone matrices, thiscall.
                    __asm {
                        mov ecx,ped
                        mov eax,532b20h
                        call eax
                    }
                    // clang-format on
                }
                bonesUpdated = true;
            }
            DWORD* vtable = *(DWORD**)m_pAccessoryObjects[i]->m_pEntity;
            void* backend = m_pAccessoryObjects[i]->m_pEntity;
            // clang-format off
            __asm {
                mov eax,vtable
                mov ecx,backend
                call dword ptr [eax+0ch]
            }
            // clang-format on
            MATRIX4X4 matrix;
            int bone = m_AccessoryInfo[i].bone;
            PED_TYPE* gamePed = m_pPed;
            int id;
            // clang-format off
            __asm {
                mov edi, gamePed
                mov eax, bone
                mov edx, [edi+eax*4+0x488]
                mov eax, [edx+0x14]
                mov id, eax
            }
            // clang-format on
            GetBoneMatrixById(&matrix, id);
            VECTOR position;
            GameTransformPoint(&position, &matrix, &m_AccessoryInfo[i].offset);
            memcpy(&matrix.pos, &position, sizeof(position));
            if (m_AccessoryInfo[i].rotation.X != 0.0f)
                GameRotateRwMatrixOnAxis(&matrix, 0, m_AccessoryInfo[i].rotation.X);
            if (m_AccessoryInfo[i].rotation.Y != 0.0f)
                GameRotateRwMatrixOnAxis(&matrix, 1, m_AccessoryInfo[i].rotation.Y);
            if (m_AccessoryInfo[i].rotation.Z != 0.0f)
                GameRotateRwMatrixOnAxis(&matrix, 2, m_AccessoryInfo[i].rotation.Z);
            GameScaleRwMatrix(&matrix, &m_AccessoryInfo[i].scale);
            m_pAccessoryObjects[i]->SetMatrix(matrix);
            m_pAccessoryObjects[i]->UpdateRwFrame();
            // clang-format off
            __asm {
                mov eax,vtable
                mov ecx,backend
                call dword ptr [eax+8]
            }
            // clang-format on
        }
        else
            m_pAccessoryObjects[i]->TeleportTo(0.0f, 0.0f, 0.0f);
    }
}

// 0x000b0360
void CPlayerPed::ApplyCuffedPose()
{
    for (int i = 0; i < 9; i++)
    {
        GameQuaternion* rotation = (GameQuaternion*)GetBoneQuaternion(g_pedCuffedPose[i].bone);
        if (rotation)
            *rotation = g_pedCuffedPose[i].rotation;
    }
    {
        float factor;
        void* root = GetBoneQuaternion(0);
        if (!root)
            factor = 0.0f;
        else
        {
            VECTOR axis = {0, 0, 0};
            factor = 0.0f;
            GameQueryRwQuaternionAngle(root, &axis, &factor);
            factor = 1.0f - axis.Z;
        }
        if (GetPedStatPrim() == 5 || GetPedStatPrim() == 22)
        {
            void* quaternion = GetBoneQuaternion(9);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, -6.25f, 1);
                GameRotateRwQuaternion(quaternion, 0, 12.5f, 1);
            }
            quaternion = GetBoneQuaternion(15);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, 6.25f, 1);
                GameRotateRwQuaternion(quaternion, 0, -12.5f, 1);
            }
        }
        else if (GetPedStat24() == 124)
        {
            void* quaternion = GetBoneQuaternion(9);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, 10.0f, 1);
                GameRotateRwQuaternion(quaternion, 0, 25.0f, 1);
            }
            quaternion = GetBoneQuaternion(15);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, -10.0f, 1);
                GameRotateRwQuaternion(quaternion, 0, -25.0f, 1);
            }
        }
        else
        {
            // Native float constants: RVAs 0011e33c/0011f3c8/0011f3c4/
            // 0011c194/0011f3c0. Every product is spilled to a float argument.
            factor = factor + 0.25f;
            void* quaternion = GetBoneQuaternion(9);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, factor * -5.0f, 1);
                GameRotateRwQuaternion(quaternion, 0, factor * 25.0f, 1);
            }
            quaternion = GetBoneQuaternion(15);
            if (quaternion)
            {
                GameRotateRwQuaternion(quaternion, 1, factor * 5.0f, 1);
                GameRotateRwQuaternion(quaternion, 0, factor * -25.0f, 1);
            }
        }
        PED_TYPE* backend = m_pPed;
        if (backend)
        {
            // clang-format off
            // GTA SA virtual address: update ped bone matrices, thiscall.
            __asm {
                mov ecx,backend
                mov eax,532b20h
                call eax
            }
            // clang-format on
        }
    }
}

// 0x000b06b0
void CPlayerPed::DeleteAllAccessories()
{
    for (int i = 0; i < 10; ++i)
    {
        if (i >= 0 && i < 10 && m_bAccessorySlotState[i] == 1)
        {
            CObject* object = m_pAccessoryObjects[i];
            if (object)
            {
                delete object;
                m_pAccessoryObjects[i] = 0;
            }
            memset(&m_AccessoryInfo[i], 0, sizeof(m_AccessoryInfo[i]));
            m_bAccessorySlotState[i] = 0;
        }
    }
}

// 0x000b0710
void CPlayerPed::AddAccessory(int index, const PedAccessoryState* info)
{
    PED_TYPE* ped = m_pPed;
    // GTA SA virtual address: excluded backend vtable0x00863c40.
    if (!ped || ped->vtable == 0x863c40 || !ped->pdwRenderWare)
        return;
    if (index < 0 || index >= 10 || info->bone <= 0 || info->bone > 18)
        return;
    if (GetAccessoryState(index))
        DeleteAccessory(index);
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    m_AccessoryInfo[index] = *info;
    if (m_AccessoryInfo[index].model < 0 && g_customModels && g_customModels->IsObjectEntry(m_AccessoryInfo[index].model) &&
        !g_customModels->GetLoadedFlag(m_AccessoryInfo[index].model) && !g_customModels->LoadObjectEntry(m_AccessoryInfo[index].model))
        m_AccessoryInfo[index].model = 18631;
    CObject* object = new CObject(m_AccessoryInfo[index].model, matrix.pos.X, matrix.pos.Y, matrix.pos.Z, m_AccessoryInfo[index].rotation, 200.0f, 1, 0, 0);
    m_pAccessoryObjects[index] = object;
    if (info->materialColor1)
        object->SetMaterial(-1, 0, 0, 0, info->materialColor1);
    if (info->materialColor2)
        m_pAccessoryObjects[index]->SetMaterial(-1, 1, 0, 0, info->materialColor2);
    m_pAccessoryObjects[index]->SetCollisionFlag(FALSE);
    m_bAccessorySlotState[index] = 1;
}

// 0x000b08e0
CPlayerPed::CPlayerPed(BYTE player, int model, float x, float y, float z, float rotation)
{
    DWORD handle = 0, scriptPlayer = (BYTE)player;
    m_pPed = 0;
    m_dwGTAId = 0;
    ScriptCommand(&create_player, &scriptPlayer, (double)x, (double)y, (double)z, &handle);
    ScriptCommand(&create_actor_from_player, &scriptPlayer, &handle);
    m_dwGTAId = handle;
    m_pPed = GamePool_Ped_GetAt(handle);
    m_pEntity = m_pPed;
    m_bytePlayerNumber = (BYTE)player;
    SetPlayerPedPtrRecord((BYTE)player, m_pPed);
    ScriptCommand(&set_actor_weapon_droppable, m_dwGTAId, 1);
    ScriptCommand(&g_pedImmunitiesCommand, m_dwGTAId, 0, 0, 1, 0, 0);
    ScriptCommand(&g_pedCriticalHitsCommand, m_dwGTAId, 0);
    if (pNetGame)
    {
        DWORD setting = pNetGame->m_pSettings->m_iDeathDropMoney;
        ScriptCommand(&set_actor_money, m_dwGTAId, 0);
        ScriptCommand(&set_actor_money, m_dwGTAId, setting);
    }
    unknown2a8 = 1;
    unknown2ac = 1;
    m_dwArrow = 0;
    m_dwParachuteObject = 0;
    m_iCellPhoneEnabled = 0;
    m_bGoggles = 0;
    m_iDanceState = 0;
    m_iPissingState = 0;
    m_bCuffed = 0;
    m_bCarrying = 0;
    SetModelIndex(model);
    if (m_pPed && GamePool_Ped_GetAt(m_dwGTAId))
    {
        m_pPed->fRotation2 = DegToRad(rotation);
        m_pPed->fRotation1 = DegToRad(rotation);
    }
    GameResetPlayerKeys(m_bytePlayerNumber);
    m_dwStuffType = 0;
    m_dwStuffObject = 0;
    m_dwDrunkLevel = 0;
    m_bJumpDisabled = 0;
    m_bCrouchDisabled = 0;
    m_bSprintDisabled = 0;
    m_bHasBulletData = FALSE;
    memset(&m_BulletData, 0, sizeof(m_BulletData));
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    matrix.pos.X = x;
    matrix.pos.Y = y;
    matrix.pos.Z = z + 0.15f;
    SetMatrix(matrix);
    for (int i = 0; i < 10; i++)
    {
        m_bAccessorySlotState[i] = 0;
        m_pAccessoryObjects[i] = 0;
        memset(&m_AccessoryInfo[i], 0, 52);
    }
    m_pAimMarker = 0;
    m_bHasBulletData = FALSE;
    memset(&m_BulletData, 0, sizeof(m_BulletData));
}

// 0x000b0ba0
void CPlayerPed::Destroy()
{
    DWORD pedPtr = (DWORD)m_pPed;
    GameResetPlayerKeys(m_bytePlayerNumber);
    SetPlayerPedPtrRecord(m_bytePlayerNumber, 0);
    // If it points to the CPlaceable vtable it's not valid
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId) || m_pPed->vtable == 0x863c40)
    {
        m_pPed = 0;
        m_pEntity = 0;
        m_dwGTAId = 0;
        return;
    }
    if (m_dwParachuteObject)
    {
        ScriptCommand(&disassociate_object, m_dwParachuteObject, 0.0, 0.0, 0.0, 0);
        ScriptCommand(&destroy_object_with_fade, m_dwParachuteObject);
        m_dwParachuteObject = 0;
    }
    if (HasAccessory())
        DeleteAllAccessories();
    if (m_dwStuffType)
        DropStuff();
    if (m_pPed->dwStateFlags & 0x100)
        RemoveFromVehicleAndPutAt(100.0f, 100.0f, 10.0f);
    // clang-format off
    // fix for player destruction problem
    __asm mov esi, pedPtr
    __asm mov eax, [esi+1152]
    __asm mov dword ptr [eax+76], 0
    // destroy method
    __asm mov ecx, pedPtr
    __asm mov ebx, [ecx]
    __asm push 1
    __asm call [ebx]
    // clang-format on
    m_pPed = 0;
    m_pEntity = 0;
}

// 0x000b0ce0
void* CPlayerPed::GetCameraAimHit(VECTOR* position)
{
    void* entity = 0;
    if (!m_pPed)
        return 0;
    BYTE mode = GetCameraMode();
    if (mode != 53 && mode != 55 && mode != 65)
        return 0;
    VECTOR origin, target;
    GetCameraAimRay(&origin, &target);
    BYTE collision[52];
    ProcessLineOfSight(&origin, &target, collision, &entity, 0, 1, 1, 1, 0, 0, 0, 0);
    if (entity)
    {
        position->X = ((VECTOR*)collision)->X;
        position->Y = ((VECTOR*)collision)->Y;
        position->Z = ((VECTOR*)collision)->Z;
    }
    return entity;
}

// 0x000b0d90
void CPlayerPed::ProcessAimMarker()
{
    VECTOR position;
    if (GetAimHit(&position))
    {
        if (!m_pAimMarker)
        {
            VECTOR rotation = {0, 0, 0};
            srand((unsigned)time(0));
            CObject* object = pGame->NewObject(19282, 0, 0, 0, rotation, 200.0f, 0, 0);
            m_pAimMarker = object;
            object->SetCollisionFlag(0);
            m_pAimMarker->Add();
        }
        m_pAimMarker->TeleportTo(position.X, position.Y, position.Z);
    }
    else if (m_pAimMarker)
    {
        delete m_pAimMarker;
        m_pAimMarker = 0;
    }
}

// 0x000b0e70
void CPlayerPed::ProcessAnimationPose()
{
    if (m_bCuffed)
        ApplyCuffedPose();
    if (m_bCarrying)
        ApplyCarryPose();
}

// 0x000b0ea0
CPlayerPed::~CPlayerPed()
{
    Destroy();
}

// 0x000b0ef0
void CPlayerPed::ProcessCameraAimMarker()
{
    VECTOR position;
    if (GetCameraAimHit(&position))
    {
        if (!m_pAimMarker)
        {
            VECTOR rotation = {0, 0, 0};
            srand((unsigned)time(0));
            CObject* object = pGame->NewObject(3065, 0, 0, 0, rotation, 200.0f, 0, 0);
            m_pAimMarker = object;
            object->SetCollisionFlag(0);
            m_pAimMarker->Add();
        }
        m_pAimMarker->TeleportTo(position.X, position.Y, position.Z);
    }
    else if (m_pAimMarker)
    {
        delete m_pAimMarker;
        m_pAimMarker = 0;
    }
}
