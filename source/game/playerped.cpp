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
// 0x0011ef18
const SCRIPT_COMMAND restart_if_wasted_at = {0x16c, {0x66, 0x66, 0x66, 0x66, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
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
    return m_bHasBulletData ? &m_bulletData : 0;
}

// 0x000ab690
CPlayerPed::CPlayerPed()
{
    m_nHandle = 1;
    m_pGamePed = GamePool_FindPlayerPed();
    m_pGameEntity = GamePool_FindPlayerPed();
    m_nPlayerNumber = 0;
    SetPlayerPedPtrRecord(0, m_pGamePed);
    ScriptCommand(&set_actor_weapon_droppable, m_nHandle, 1);
    ScriptCommand(&g_pedCriticalHitsCommand, m_nHandle, 0);
    unknown2a8 = 1;
    unknown2ac = 1;
    m_arrow = 0;
    m_parachuteObject = 0;
    m_bUrinating = 0;
    m_bDancing = 0;
    m_bCuffed = 0;
    m_bCarrying = 0;
    m_bUsingCellphone = 0;
    m_bGoggles = 0;
    m_stuffType = 0;
    m_stuffObject = 0;
    m_drunkLevel = 0;
    m_bJumpDisabled = 0;
    m_bCrouchDisabled = 0;
    m_bSprintDisabled = 0;
    for (int i = 0; i < 10; i++)
    {
        m_accessoryOccupied[i] = FALSE;
        m_accessoryObjects[i] = 0;
        memset(&m_accessoryInfo[i], 0, 52);
    }
    m_pAimMarker = 0;
}

// 0x000ab7d0
void CPlayerPed::ResetPointers()
{
    m_pGamePed = GamePool_Ped_GetAt(m_nHandle);
    m_pGameEntity = m_pGamePed;
}

// 0x000ab7f0
void CPlayerPed::SetInitialState()
{
    // GTA SA virtual address: 0x0060cd20, backend ECX, one callee-popped argument.
    PED_TYPE* ped = m_pGamePed;
    // clang-format off
    __asm { push 0
        mov ecx,ped
        mov edx,0x60cd20
        call edx
    }
    // clang-format on
}

// 0x000ab810
BYTE CPlayerPed::GetAim()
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
void CPlayerPed::SetAim(const CAMERA_AIM* aim)
{
    GameStoreRemotePlayerAim(m_nPlayerNumber, aim);
}

// 0x000ab870
BYTE CPlayerPed::GetCurrentWeapon()
{
    if (!m_pGamePed)
        return 0;
    if (!GamePool_Ped_GetAt(m_nHandle))
        return 0;
    DWORD weapon;
    ScriptCommand(&get_actor_armed_weapon, m_nHandle, &weapon);
    return (BYTE)weapon;
}

// 0x000ab8b0
DWORD CPlayerPed::GetVehicleRef()
{
    if (!m_pGamePed)
        return 0;
    return GamePool_Vehicle_GetIndex(m_pGamePed->vehicle);
}

// 0x000ab8d0
void CPlayerPed::DeleteArrow()
{
    if (m_arrow)
    {
        ScriptCommand(&g_pedDeleteArrowCommand, m_arrow);
    }
    m_arrow = 0;
}

// 0x000ab900
BOOL CPlayerPed::IsOnScreen()
{
    return m_pGamePed ? GameIsEntityOnScreen(m_pGamePed) : FALSE;
}

// 0x000ab920
void CPlayerPed::SetImmunities(DWORD bullet, DWORD fire, DWORD explosion, DWORD collision, DWORD melee)
{
    if (m_pGamePed && GamePool_Ped_GetAt(m_nHandle))
        ScriptCommand(&g_pedImmunitiesCommand, m_nHandle, bullet, fire, explosion, collision, melee);
}

// 0x000ab970
float CPlayerPed::GetHealth()
{
    if (!m_pGamePed)
        return 0.0f;
    return m_pGamePed->health;
}

// 0x000ab990
void CPlayerPed::SetHealth(float health)
{
    if (m_pGamePed)
        m_pGamePed->health = health;
}

// 0x000ab9b0
float CPlayerPed::GetArmour()
{
    if (!m_pGamePed)
        return 0.0f;
    return m_pGamePed->armour;
}

// 0x000ab9d0
void CPlayerPed::SetArmour(float armour)
{
    if (m_pGamePed)
        m_pGamePed->armour = armour;
}

// 0x000ab9f0
DWORD CPlayerPed::GetFlags()
{
    PED_TYPE* ped = m_pGamePed;
    if (!ped)
        return (DWORD)ped;
    return ped->stateFlags;
}

// 0x000aba10
void CPlayerPed::SetFlags(DWORD flags)
{
    if (m_pGamePed)
        m_pGamePed->stateFlags = flags;
}

// 0x000aba30
BOOL CPlayerPed::IsDead()
{
    if (m_pGamePed && m_pGamePed->health > 0.0f)
        return FALSE;
    return TRUE;
}

// 0x000aba60
BYTE CPlayerPed::GetState()
{
    return (BYTE)m_pGamePed->state;
}

// 0x000aba70
void CPlayerPed::SetState(BYTE state)
{
    if (m_pGamePed)
        m_pGamePed->state = state;
}

// 0x000aba90
BOOL CPlayerPed::IsInVehicle()
{
    PED_TYPE* ped = m_pGamePed;
    if (!ped)
        return (BOOL)ped;
    return (ped->stateFlags >> 8) & 1;
}

// 0x000abab0
float CPlayerPed::GetRotation()
{
    if (!m_pGamePed)
        return 0.0f;
    if (!GamePool_Ped_GetAt(m_nHandle))
        return 0.0f;
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    float angle = (float)(atan2(-matrix.up.x, matrix.up.y) * 57.2957763671875f);
    if (angle < 0.0f)
        angle += 360.0f;
    else if (angle >= 360.0f)
        angle -= 360.0f;
    return angle;
}

// 0x000abb30
void CPlayerPed::ForceRotation(float rotation)
{
    if (m_pGamePed && GamePool_Ped_GetAt(m_nHandle))
    {
        m_pGamePed->targetRotation = DegToRad(rotation);
        m_pGamePed->rotation = DegToRad(rotation);
    }
}

// 0x000abb80
void CPlayerPed::SetRotation(float rotation)
{
    if (m_pGamePed && GamePool_Ped_GetAt(m_nHandle))
    {
        m_pGamePed->targetRotation = DegToRad(rotation);
        m_pGamePed->rotation = DegToRad(rotation);
        ScriptCommand(&g_pedRotationCommand, m_nHandle, (double)rotation);
    }
}

// 0x000abbe0
BOOL CPlayerPed::IsPassenger()
{
    PED_TYPE* ped = m_pGamePed;
    VEHICLE_TYPE* vehicle = ped->vehicle;
    if (vehicle && (ped->stateFlags & 0x100) && (vehicle->driver != ped || vehicle->model == 0x23a || vehicle->model == 0x239))
        return TRUE;
    return FALSE;
}

// 0x000abc20
VEHICLE_TYPE* CPlayerPed::GetVehicle()
{
    return m_pGamePed->vehicle;
}

// 0x000abc30
void CPlayerPed::ClearWeapons()
{
    PED_TYPE* ped = m_pGamePed;
    *pbyteCurrentPlayer = m_nPlayerNumber;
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
    if (m_pGamePed && GamePool_Ped_GetAt(m_nHandle))
    {
        *pbyteCurrentPlayer = m_nPlayerNumber;
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(m_nPlayerNumber);
        if ((!m_pGamePed || !(m_pGamePed->stateFlags & 0x100)) && !direct)
            ScriptCommand(&set_actor_armed_weapon, m_nHandle, weapon);
        else
        {
            PED_TYPE* ped = m_pGamePed;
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
    PED_TYPE* ped = m_pGamePed;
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
    PED_TYPE* ped = m_pGamePed;
    return ped ? &ped->weapons[ped->currentWeaponSlot] : 0;
}

// 0x000abd80
BOOL CPlayerPed::CurrentWeaponHasAmmo()
{
    PED_TYPE* ped = m_pGamePed;
    if (!ped)
        return TRUE;
    WEAPON_SLOT_TYPE* slot = &ped->weapons[ped->currentWeaponSlot];
    if (!slot)
        return TRUE;
    DWORD weapon = slot->type;
    if (weapon <= 15 || weapon == 46 || slot->ammo)
        return TRUE;
    return FALSE;
}

// 0x000abdc0
float CPlayerPed::GetDistanceToEntity(CEntity* entity)
{
    MATRIX4X4 matrix, from;
    GetMatrix(&matrix);
    entity->GetMatrix(&from);
    float z = matrix.position.z - from.position.z;
    float y = matrix.position.y - from.position.y;
    float x = matrix.position.x - from.position.x;
    return (float)sqrt(x * x + y * y + z * z);
}

// 0x000abe20
int CPlayerPed::GetVehicleSeatIndex()
{
    PED_TYPE* ped = m_pGamePed;
    if ((BYTE)ped->state == 50)
    {
        VEHICLE_TYPE* vehicle = ped->vehicle;
        if (vehicle)
        {
            if (vehicle->driver == ped)
                return 0;
            if (vehicle->passengers[0] == ped)
                return 1;
            if (vehicle->passengers[1] == ped)
                return 2;
            if (vehicle->passengers[2] == ped)
                return 3;
            if (vehicle->passengers[3] == ped)
                return 4;
            if (vehicle->passengers[4] == ped)
                return 5;
            if (vehicle->passengers[5] == ped)
                return 6;
            if (vehicle->passengers[6] == ped)
                return 7;
        }
    }
    return -1;
}

// 0x000abeb0
void CPlayerPed::PutIntoVehicle(int vehicle, int seat)
{
    if (!m_pGamePed)
        return;
    if (!GamePool_Vehicle_GetAt(vehicle))
        return;
    if (!GamePool_Ped_GetAt(m_nHandle))
        return;
    if (GetCurrentWeapon() == 46)
        SetArmedWeapon(0, 0);
    VEHICLE_TYPE* backend = GamePool_Vehicle_GetAt(vehicle);
    if (backend->health == 0.0f)
        return;
    // GTA SA virtual address: excluded vehicle vtable 0x00863c40.
    if (backend->vtable == 0x863c40)
        return;
    if ((GameGetVehicleSubtype(backend) == 1 || GameGetVehicleSubtype(backend) == 2) && seat > (int)backend->maxPassengers)
        return;
    if (seat == 0)
    {
        PED_TYPE* driver = backend->driver;
        if (driver && (driver->stateFlags & 0x100))
            return;
        ScriptCommand(&put_actor_in_car, m_nHandle, vehicle);
    }
    else
    {
        seat--;
        ScriptCommand(&put_actor_in_car2, m_nHandle, vehicle, seat);
    }
    if (m_pGamePed == GamePool_FindPlayerPed() && (m_pGamePed->stateFlags & 0x100))
        pGame->m_pCamera->Restore();
    if (pNetGame)
    {
        CVehiclePool* pool = pNetGame->GetVehiclePool();
        WORD id = pool->Find(backend);
        if (id == 0xffff || id > 2000)
            return;
        CVehicle* train = pool->Get(id);
        if (train && train->IsTrainPart() && m_pGamePed == GamePool_FindPlayerPed())
            ScriptCommand(&g_pedTrainCameraCommand, train->m_nHandle, 3, 2);
    }
}

// 0x000ac030
void CPlayerPed::EnterVehicle(int vehicle, BOOL passenger)
{
    if (!m_pGamePed)
        return;
    VEHICLE_TYPE* backend = GamePool_Vehicle_GetAt(vehicle);
    if (!backend || !GamePool_Ped_GetAt(m_nHandle))
        return;
    g_pedVehicleEntryFlag = 1;
    if (GetCurrentWeapon() == 46)
        SetArmedWeapon(0, 0);
    if (passenger)
    {
        if ((WORD)backend->model == 570 && m_pGamePed == GamePool_FindPlayerPed())
            ScriptCommand(&put_actor_in_car2, m_nHandle, vehicle, -1);
        else
            ScriptCommand(&send_actor_to_car_passenger, m_nHandle, vehicle, 3000, -1);
    }
    else
        ScriptCommand(&send_actor_to_car_driverseat, m_nHandle, vehicle, 3000);
}

// 0x000ac100
void CPlayerPed::ExitVehicle()
{
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
        return;
    if (!(m_pGamePed->stateFlags & 0x100))
        return;
    void* ref;
    if (!m_pGamePed)
        return;
    ref = m_pGamePed->vehicle;
    if (!GamePool_Vehicle_GetIndex(ref))
        return;
    void* second = m_pGamePed;
    if (second)
    {
        second = ((PED_TYPE*)second)->vehicle;
        second = (void*)GamePool_Vehicle_GetIndex(second);
    }
    VEHICLE_TYPE* vehicle = GamePool_Vehicle_GetAt((int)second);
    if (!vehicle)
        return;
    WORD model = (WORD)vehicle->model;
    if (model == 570 || model == 538)
        return;
    ScriptCommand(&make_actor_leave_car, m_nHandle, GetVehicleRef());
}

// 0x000ac190
void CPlayerPed::WarpFromVehicle(float x, float y, float z)
{
    if (GamePool_Ped_GetAt(m_nHandle) && m_pGamePed && (m_pGamePed->stateFlags & 0x100))
        ScriptCommand(&g_pedWarpFromVehicle, m_nHandle, (double)x, (double)y, (double)z);
}

// 0x000ac1f0
int CPlayerPed::GetVehicleTransitionTaskState()
{
    if (!GamePool_Ped_GetAt(m_nHandle) || !m_pGamePed)
        return 0;
    PED_TASKS_TYPE* tasks = m_pGamePed->tasks;
    if (!tasks)
        return 0;
    DWORD* task = tasks->jumpJetpack;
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
    if (!GamePool_Ped_GetAt(m_nHandle) || !m_pGamePed)
        return FALSE;
    PED_TASKS_TYPE* tasks = m_pGamePed->tasks;
    if (!tasks)
        return FALSE;
    DWORD* task = tasks->jumpJetpack;
    if (task && GetTaskTypeFromTask(task) == 704)
        return TRUE;
    return FALSE;
}

// 0x000ac2b0
BOOL CPlayerPed::IsDucking()
{
    if (!GamePool_Ped_GetAt(m_nHandle) || !m_pGamePed)
        return FALSE;
    return (m_pGamePed->stateFlags >> 26) & 1;
}

// 0x000ac2e0
void CPlayerPed::ClearTasksIfOnFoot()
{
    if (!GamePool_Ped_GetAt(m_nHandle) || !m_pGamePed)
        return;
    if (m_pGamePed->stateFlags & 0x100)
        return;
    if (IsDucking())
        return;
    PED_TASKS_TYPE* tasks = m_pGamePed->tasks;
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
    if (!GamePool_Ped_GetAt(m_nHandle) || !m_pGamePed)
        return;
    m_pGamePed->stateFlags &= 0xfbffffff;
}

// 0x000ac370
void CPlayerPed::SetSpawnInfo(const VECTOR* position, float rotation)
{
    ScriptCommand(&restart_if_wasted_at, (double)position->x, (double)position->y, (double)position->z, (double)rotation, 0);
}

// 0x000ac3b0
void CPlayerPed::SetControllable(BOOL enabled)
{
    if (!GamePool_Ped_GetAt(m_nHandle))
        return;
    if (!enabled)
    {
        ScriptCommand(&freeze_player, (DWORD)m_nPlayerNumber, 0);
        ScriptCommand(&lock_actor, m_nHandle, 1);
    }
    else
    {
        ScriptCommand(&freeze_player, (DWORD)m_nPlayerNumber, 1);
        ScriptCommand(&lock_actor, m_nHandle, 0);
        if (m_pGamePed && (m_pGamePed->stateFlags & 0x100))
            return;
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    }
}

// 0x000ac470
BYTE CPlayerPed::GetDeathInfo(WORD* killer)
{
    if (pNetGame)
    {
        CNetGamePools* pools = pNetGame->pools;
        CVehiclePool* vehicles = pools->vehicles;
        CPlayerPool* players = pools->players;
        if (m_pGamePed)
        {
            BYTE reason = (BYTE)m_pGamePed->damageWeapon;
            if (reason < 43 || reason == 50 || reason == 51)
            {
                if (m_pGamePed->damageEntity)
                {
                    WORD id = players->Find(m_pGamePed->damageEntity);
                    if (id != 0xffff)
                    {
                        *killer = id;
                        return reason;
                    }
                    if (vehicles->Find(m_pGamePed->damageEntity) != 0xffff)
                    {
                        VEHICLE_TYPE* vehicle = (VEHICLE_TYPE*)m_pGamePed->damageEntity;
                        id = players->Find(vehicle->driver);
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
                if (m_pGamePed->damageEntity && vehicles->Find(m_pGamePed->damageEntity) != 0xffff)
                {
                    VEHICLE_TYPE* vehicle = (VEHICLE_TYPE*)m_pGamePed->damageEntity;
                    WORD id = players->Find(vehicle->driver);
                    if (id != 0xffff)
                    {
                        *killer = id;
                        return reason;
                    }
                }
            }
            else if (reason == 54)
            {
                if (m_pGamePed->damageEntity)
                {
                    if (vehicles->Find(m_pGamePed->damageEntity) != 0xffff)
                    {
                        VEHICLE_TYPE* vehicle = (VEHICLE_TYPE*)m_pGamePed->damageEntity;
                        WORD id = players->Find(vehicle->driver);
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
    if (!m_pGamePed || (m_pGamePed->stateFlags & 0x100) || !GamePool_Ped_GetAt(m_nHandle))
        return 0;
    BYTE collision[52];
    VECTOR origin, target;
    void* entity;
    origin.x = m_pGamePed->matrix->position.x;
    origin.y = m_pGamePed->matrix->position.y;
    origin.z = m_pGamePed->matrix->position.z - 0.25f;
    target.x = origin.x;
    target.y = origin.y;
    target.z = origin.z - 1.75f;
    ProcessLineOfSight(&origin, &target, collision, &entity, 0, 1, 0, 1, 0, 0, 0, 0);
    return entity;
}

// 0x000ac6e0
void* CPlayerPed::GetCurrentWeaponInfo()
{
    void* info;
    if (m_pGamePed)
    {
        PED_TYPE*& ped = m_pGamePed;
        void* weapon = pGame->GetWeaponInfo(*(ped ? &ped->weapons[ped->currentWeaponSlot].type : 0), 1);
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
    if (m_pGamePed && !(m_pGamePed->stateFlags & 0x100) && CEntity::DoesExist() && GamePool_Ped_GetAt(m_nHandle))
        ScriptCommand(&actor_task_handsup, m_nHandle, -2);
}

// 0x000ac780
BOOL CPlayerPed::DoesHandsUp()
{
    if (m_pGamePed && !(m_pGamePed->stateFlags & 0x100) && CEntity::DoesExist() && GamePool_Ped_GetAt(m_nHandle))
    {
        PED_TASKS_TYPE* manager = m_pGamePed->tasks;
        DWORD* task = manager->jumpJetpack;
        // GTA SA virtual address: task vtable0x0085a29c.
        if (!task)
            return FALSE;
        return *task == 0x85a29c;
    }
    return FALSE;
}

// 0x000ac7e0
void CPlayerPed::HoldObject(DWORD object)
{
    if (m_pGamePed && CEntity::DoesExist() && GamePool_Ped_GetAt(m_nHandle))
    {
        PED_TYPE* ped = m_pGamePed;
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
    PED_TYPE* ped = m_pGamePed;
    if (!ped || (ped->stateFlags & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    DWORD* task = ped->tasks->jumpJetpack;
    return task ? GetTaskTypeFromTask(task) == 211 : FALSE;
}

// 0x000ac870
BOOL CPlayerPed::IsFighting()
{
    PED_TYPE* ped = m_pGamePed;
    if (!ped || (ped->stateFlags & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = ped->tasks->fighting;
    return task ? GetTaskTypeFromTask(task) == 1016 : FALSE;
}

// 0x000ac8b0
BOOL CPlayerPed::HasTaskType208()
{
    PED_TYPE* ped = m_pGamePed;
    if (!ped || (ped->stateFlags & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = ped->tasks->damage;
    return task ? GetTaskTypeFromTask(task) == 208 : FALSE;
}

// 0x000ac8f0
BOOL CPlayerPed::HasTaskType268()
{
    PED_TYPE* ped = m_pGamePed;
    if (ped && !(ped->stateFlags & 0x100))
    {
        void* task = ped->tasks->swimWasted;
        if (task)
            return GetTaskTypeFromTask(task) == 0x10c;
    }
    return FALSE;
}

// 0x000ac930
void CPlayerPed::EnableJetpack()
{
    if (m_pGamePed)
    {
        *pbyteCurrentPlayer = m_nPlayerNumber;
        MATRIX4X4* matrix = m_pGamePed->matrix;
        Teleport(matrix->position.x, matrix->position.y, matrix->position.z);
        // clang-format off
        // GTA SA virtual address: 0x00439600, no stack arguments.
        __asm mov eax, 0x439600
        __asm call eax
        // clang-format on
        *pbyteCurrentPlayer = 0;
    }
}

// 0x000ac980
void CPlayerPed::DisableJetpack()
{
    PED_TYPE* ped = m_pGamePed;
    if (ped && !(ped->stateFlags & 0x100))
    {
        PED_TASKS_TYPE* manager = ped->tasks;
        DWORD* task = manager->jumpJetpack;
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
            manager = m_pGamePed->tasks;
            manager->jumpJetpack = 0;
        }
    }
}

// 0x000ac9e0
BOOL CPlayerPed::HasJetpack()
{
    PED_TYPE* ped = m_pGamePed;
    if (!ped || (ped->stateFlags & 0x100))
        return FALSE;
    PED_TASKS_TYPE* tasks = ped->tasks;
    DWORD* task = tasks->jumpJetpack;
    // GTA SA virtual address: 0x008705c4, native task vtable comparison.
    if (!task)
        return FALSE;
    return *task == 0x8705c4;
}

// 0x000aca20
BOOL CPlayerPed::HasAimTarget()
{
    PED_TYPE* ped = m_pGamePed;
    if (!ped)
        return FALSE;
    if (ped->goggles || m_bGoggles)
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
    if (!m_bCarrying || !m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
        return;
    DWORD weapon;
    ScriptCommand(&get_actor_armed_weapon, m_nHandle, &weapon);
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
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
        return;
    DWORD weapon;
    ScriptCommand(&get_actor_armed_weapon, m_nHandle, &weapon);
    if ((BYTE)weapon)
        SetArmedWeapon(0, 0);
}

// 0x000acbb0
BOOL CPlayerPed::EnablePassengerDrivebyMode()
{
    PED_TYPE* ped = m_pGamePed;
    if (!ped || !(ped->stateFlags & 0x100) || !ped->vehicle)
        return FALSE;
    DWORD weapon = GetCurrentWeapon() & 0xff;
    if (weapon == 46)
    {
        SetArmedWeapon(0, 0);
        return FALSE;
    }
    SetArmedWeapon(weapon, 0);
    ScriptCommand(&enter_passenger_driveby, m_nHandle, -1, -1, 0.0, 0.0, 0.0, 300.0, 8, 1, 20);
    return TRUE;
}

// 0x000acc50
BOOL CPlayerPed::IsDoingDriveby()
{
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
        return FALSE;
    DWORD* task = m_pGamePed->tasks->jumpJetpack;
    if (task && GetTaskTypeFromTask(task) == 1022)
        return TRUE;
    return FALSE;
}

// 0x000acca0
void CPlayerPed::StopDriveby()
{
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
        return;
    DWORD* task = m_pGamePed->tasks->jumpJetpack;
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
    m_pGamePed->tasks->jumpJetpack = 0;
}

// 0x000acd10
void CPlayerPed::ExtinguishFire()
{
    if (m_pGamePed)
    {
        void* state = m_pGamePed->fire;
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
        PED_TYPE* ped = m_pGamePed;
        if (ped->stateFlags & 0x100)
        {
            VEHICLE_TYPE* vehicle = ped->vehicle;
            if (vehicle)
            {
                state = vehicle->fire;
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
    PED_TYPE* ped = m_pGamePed;
    if (ped)
    {
        WEAPON_SLOT_TYPE* slot = &ped->weapons[ped->currentWeaponSlot];
        if (slot)
        {
            DWORD weapon = slot->type;
            if (weapon > 15 && weapon != 46)
                return (WORD)slot->ammo;
        }
        return 0xffff;
    }
    return 0;
}

// 0x000acdb0
WEAPON_SLOT_TYPE* CPlayerPed::GetWeaponSlot(DWORD weapon)
{
    PED_TYPE* ped = m_pGamePed;
    if (ped)
    {
        for (BYTE index = 0; index < 13; ++index)
        {
            if (ped->weapons[index].type == weapon)
                return &ped->weapons[index];
        }
    }
    return 0;
}

// 0x000acdf0
void CPlayerPed::SetWalkStyle(const char* name)
{
    if (m_pGamePed)
        ScriptCommand(&set_actor_animation_set, m_nHandle, name);
}

// 0x000ace20
void CPlayerPed::SetMoney(int amount)
{
    ScriptCommand(&set_actor_money, m_nHandle, 0);
    ScriptCommand(&set_actor_money, m_nHandle, amount);
}

// 0x000ace50
void CPlayerPed::ApplyAnimation(const char* name, const char* library, float speed, DWORD loop, DWORD lockX, DWORD lockY, DWORD freeze, int time)
{
    BOOL loaded = FALSE;
    int wait = 0;
    if (!m_pGamePed)
        return;
    if (!GamePool_Ped_GetAt(m_nHandle))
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
    ScriptCommand(&g_pedApplyAnimationCommand, m_nHandle, name, library, (double)speed, loop, lockX, lockY, freeze, time);
}

// 0x000acf20
BOOL CPlayerPed::IsPerformingAnimation(const char* name)
{
    if (m_pGamePed)
    {
        if (ScriptCommand(&is_actor_performing_anim, m_nHandle, name))
            return TRUE;
    }
    return FALSE;
}

// 0x000acf60
void CPlayerPed::LinkToInterior(BYTE interior, BOOL refresh)
{
    if (!m_pGamePed)
        return;
    if (m_nPlayerNumber == 0)
    {
        ScriptCommand(&select_interior, (DWORD)interior);
        ScriptCommand(&link_actor_to_interior, m_nHandle, (DWORD)interior);
        if (refresh)
        {
            MATRIX4X4 matrix;
            GetMatrix(&matrix);
            ScriptCommand(&g_pedRefreshInteriorCommand, (double)matrix.position.x, (double)matrix.position.y);
        }
    }
    else
        ScriptCommand(&link_actor_to_interior, m_nHandle, (DWORD)interior);
}

// 0x000ad000
void CPlayerPed::DestroyParachute()
{
    if (m_parachuteObject)
    {
        ScriptCommand(&disassociate_object, m_parachuteObject, 0.0, 0.0, 0.0, 0);
        ScriptCommand(&g_pedParachuteCleanupCommand, m_parachuteObject);
        m_parachuteObject = 0;
    }
}

// 0x000ad060
void CPlayerPed::CheckParachuteWeapon()
{
    if (!GamePool_Ped_GetAt(m_nHandle) || !DoesExist() || !m_parachuteObject)
        return;
    if ((BYTE)GetCurrentWeapon() == 46)
        return;
    ScriptCommand(&disassociate_object, m_parachuteObject, 0.0, 0.0, 0.0, 0);
    ScriptCommand(&destroy_object_with_fade, m_parachuteObject);
    m_parachuteObject = 0;
}

// 0x000ad0f0
BOOL CPlayerPed::OpenParachute()
{
    if (m_parachuteObject)
        return TRUE;
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    ScriptCommand(&g_pedBehaviorCreateObjectCommand, 3131, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_parachuteObject);
    if (!GamePool_Object_GetAt(m_parachuteObject))
    {
        m_parachuteObject = 0;
        return FALSE;
    }
    ScriptCommand(&g_pedBehaviorAttachCommand, m_parachuteObject, m_nHandle, 0.0, 0.0, 0.0, 0.0,
                              0.0, 0.0);
    ScriptCommand(&set_object_visible, m_parachuteObject, 0);
    ScriptCommand(&set_object_scaling, m_parachuteObject, 0.0);
    ScriptCommand(&apply_object_animation, m_parachuteObject, "PARA_OPEN_O", "PARACHUTE", 1000.0, 0, 1);
    ScriptCommand(&set_object_visible, m_parachuteObject, 1);
    ScriptCommand(&set_object_scaling, m_parachuteObject, 1.0);
    return TRUE;
}

// 0x000ad240
void CPlayerPed::ProcessParachuteEvent(const char* name)
{
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
        return;
    DWORD weapon;
    ScriptCommand(&get_actor_armed_weapon, m_nHandle, &weapon);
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
        MATRIX4X4* local = GamePool_FindPlayerPed()->matrix;
        VECTOR position;
        position.x = (matrix.position.x - local->position.x) * 0.1f + local->position.x;
        position.y = (matrix.position.y - local->position.y) * 0.1f + local->position.y;
        position.z = (matrix.position.z - local->position.z) * 0.1f + local->position.z;
        ScriptCommand(&g_pedBehaviorEffectCommand, position.x, position.y, position.z, 1039);
        return;
    }
    if (!strcmp(name, "PARA_DECEL"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_parachuteObject, "PARA_DECEL_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_FLOAT"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_parachuteObject, "PARA_FLOAT_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_STEERR"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_parachuteObject, "PARA_STEERR_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_STEERL"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_parachuteObject, "PARA_STEERL_O", "PARACHUTE", 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_LAND_WATER"))
    {
        if (OpenParachute())
            ScriptCommand(&apply_object_animation, m_parachuteObject, "PARA_LAND_WATER_O", "PARACHUTE", 1.0, 0, 1);
    }
}

// 0x000ad480
BOOL CPlayerPed::IsOnGround()
{
    return m_pGamePed && ((BYTE)m_pGamePed->stateFlags & 3) ? TRUE : FALSE;
}

// 0x000ad4a0
void CPlayerPed::ResetDamageEntity()
{
    if (m_pGamePed)
    {
        m_pGamePed->damageEntity = 0;
        m_pGamePed->damageWeapon = 255;
    }
}

// 0x000ad4d0
void CPlayerPed::RemoveWeaponModel(int weapon)
{
    if (m_pGamePed)
    {
        PED_TYPE* ped = m_pGamePed;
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
    if (m_pGamePed)
    {
        void* state = m_pGamePed->playerData;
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
    if (value > 100.0f || value < -100.0f)
        return;
    if (m_pGamePed)
    {
        void* state = m_pGamePed->playerData;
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
void* CPlayerPed::GetContactEntity()
{
    return m_pGamePed->contactEntity;
}

// 0x000ad5b0
void* CPlayerPed::GetContactVehicle()
{
    return m_pGamePed->contactVehicle;
}

// 0x000ad5c0
inline DWORD CPlayerPed::GetModelTable28()
{
    if (!m_pGamePed)
        return 0xffffffff;
    return Game_PedStatPrim(m_pGamePed->model);
}

// 0x000ad5e0
inline DWORD CPlayerPed::GetModelTable24()
{
    if (!m_pGamePed)
        return 0xffffffff;
    return GameReadPedModelTable24(m_pGamePed->model);
}

// 0x000ad600
BOOL CPlayerPed::PerformingCustomAnimation()
{
    if (!m_pGamePed)
        return FALSE;
    if (!CEntity::DoesExist())
        return FALSE;
    PED_TASKS_TYPE* tasks = m_pGamePed->tasks;
    if (tasks->jumpJetpack)
        return TRUE;
    return FALSE;
}

// 0x000ad640
BOOL CPlayerPed::HasTaskType401()
{
    PED_TYPE* ped = m_pGamePed;
    // GTA SA virtual address: excluded backend vtable.
    if (!ped)
        return FALSE;
    if (ped->vtable == 0x863c40)
        return FALSE;
    if (!ped->rwObject)
        return FALSE;
    DWORD* task = ped->tasks->jumpJetpack;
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
    m_bDancing = 1;
    m_danceStyle = style;
    if (m_nPlayerNumber == 0)
        ApplyAnimation(DanceIdleLoops[style], DanceStyleLibs[style], 16.0f, 1, 0, 0, 0, -1);
}

// 0x000ad720
void CPlayerPed::StopDancing()
{
    MATRIX4X4 matrix;
    m_bDancing = 0;
    GetMatrix(&matrix);
    Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
}

// 0x000ad760
BOOL CPlayerPed::DoesDancing()
{
    return m_bDancing != 0;
}

// 0x000ad770
const char* CPlayerPed::GetAnimationForDance(int move)
{
    if (m_bDancing)
    {
        int style = m_danceStyle;
        if (style >= 0 && style <= 2)
        {
            if (GetModelTable28() == 5 || GetModelTable28() == 22)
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
    if (m_stuffObject)
    {
        ScriptCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.0, 0.0, 0.0, 6, 16, "NULL", "NULL", 0);
        m_stuffObject = 0;
    }
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    m_stuffType = 0;
}

// 0x000ad890
DWORD CPlayerPed::GetStuff()
{
    return m_stuffType;
}

// 0x000ad8a0
BOOL CPlayerPed::ApplyStuff()
{
    if (!m_stuffType)
        return FALSE;
    if (!m_pGamePed)
        return FALSE;
    if (!CEntity::DoesExist())
        return FALSE;
    GTA_CONTROLSET* keys;
    if (!m_nPlayerNumber)
        keys = GameGetInternalKeys();
    else
        keys = GameGetPlayerKeys(m_nPlayerNumber);
    SetArmedWeapon(0, 0);
    if (!m_nPlayerNumber && !PerformingCustomAnimation() && keys->current.circle)
    {
        if (m_stuffType == 1 || m_stuffType == 2 || m_stuffType == 3)
        {
            if (GetModelTable28() == 5 || GetModelTable28() == 22)
                ApplyAnimation("dnk_stndF_loop", "BAR", 4.0f, 0, 0, 0, 0, -1);
            else
                ApplyAnimation("dnk_stndM_loop", "BAR", 4.0f, 0, 0, 0, 0, -1);
            if (m_stuffType != 3)
            {
                m_drunkLevel += 1250;
                if ((int)m_drunkLevel > 50000)
                    m_drunkLevel = 50000;
            }
            return TRUE;
        }
        else if (m_stuffType == 4)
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
    int level = (int)m_drunkLevel;
    if (level > 2000 && !m_nPlayerNumber)
    {
        int shake = (int)((float)level * 0.02f);
        if (shake > 250)
            shake = 250;
        else if (shake < 5)
            shake = 0;
        ScriptCommand(&g_pedDrunkShakeCommand, 0, shake);
        if ((int)m_drunkLevel > 2000)
        {
            PED_TYPE* ped = m_pGamePed;
            if (ped && (ped->stateFlags & 0x100) && !IsPassenger())
            {
                VEHICLE_TYPE* vehicle = ped->vehicle;
                if (vehicle && (!g_pedDrunkVehicleTick || GetTickCount() - g_pedDrunkVehicleTick > 200))
                {
                    int outcome = rand() % 40;
                    if (outcome >= 20)
                    {
                        if (outcome > 30)
                            delta = (int)m_drunkLevel < 5000 ? 0.012f : 0.015f;
                        else
                            delta = (int)m_drunkLevel < 5000 ? -0.012f : -0.015f;
                    }
                    if (FloatOffset(vehicle->speed.x, 0) > 0.05f || FloatOffset(vehicle->speed.y, 0) > 0.05f)
                        vehicle->turnSpeed.z += delta;
                    g_pedDrunkVehicleTick = GetTickCount();
                }
            }
        }
        --m_drunkLevel;
        return;
    }
    if ((int)m_drunkLevel <= 2000 && !m_nPlayerNumber)
    {
        if (level > 0)
            m_drunkLevel = (DWORD)(level - 1);
        ScriptCommand(&g_pedDrunkShakeCommand, 0, 0);
    }
}

// 0x000adba0
DWORD CPlayerPed::GetDrunkLevel()
{
    return m_drunkLevel;
}

// 0x000adbb0
void CPlayerPed::SetDrunkLevel(DWORD level)
{
    m_drunkLevel = level;
}

// Unreferenced in the original binary.
// 0x000adbc0
void CPlayerPed::Stub000adbc0(int, int, int)
{
}

// 0x000adbd0
void CPlayerPed::ApplyCommandTask(const char* name, int p1, int p2, int p3, const VECTOR* p4, int p5, float p6, int p7, int p8, int p9)
{
    PED_TYPE* ped = m_pGamePed;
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
    if (m_pGamePed)
    {
        PED_TASKS_TYPE* manager = m_pGamePed->tasks;
        void* task = manager->ik;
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
            manager = m_pGamePed->tasks;
            manager->ik = 0;
        }
    }
}

// 0x000adc70
void CPlayerPed::EnableCellphone(BOOL enabled)
{
    if (m_pGamePed)
    {
        m_bUsingCellphone = enabled;
        ScriptCommand(&toggle_actor_cellphone, m_nHandle, enabled);
    }
}

// 0x000adca0
BOOL CPlayerPed::UsingCellphone()
{
    return m_bUsingCellphone;
}

// 0x000adcb0
DWORD CPlayerPed::GetFightingStyle()
{
    PED_TYPE* ped = m_pGamePed;
    if (!ped)
        return (DWORD)ped;
    return ((BYTE*)ped)[0x72d];
}

// 0x000adcd0
void CPlayerPed::SetFightingStyle(int style)
{
    if (m_pGamePed)
        ScriptCommand(&set_fighting_style, m_nHandle, style, 6);
}

// 0x000add00
void CPlayerPed::StartUrinating()
{
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle) || m_bUrinating)
        return;
    if (m_nPlayerNumber == 0)
        ApplyAnimation("PISS_LOOP", "PAULNMAC", 4.0f, 1, 0, 0, 0, -1);
    ScriptCommand(&attach_particle_to_actor2, "PETROLCAN", m_nHandle, 0.0, 0.57999998331069946, (-0.079999998211860657),
                              0.0, 0.0099999997764825821, 0.0, 1, &m_urinatingParticle);
    ScriptCommand(&make_particle_visible, *&m_urinatingParticle);
    m_bUrinating = 1;
}

// 0x000adde0
void CPlayerPed::StopUrinating()
{
    if (m_pGamePed && GamePool_Ped_GetAt(m_nHandle) && m_bUrinating)
    {
        if (m_urinatingParticle)
        {
            ScriptCommand(&destroy_particle, m_urinatingParticle);
            m_urinatingParticle = 0;
        }
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
        m_bUrinating = 0;
    }
}

// 0x000ade60
BOOL CPlayerPed::DoesUrinating()
{
    return m_bUrinating;
}

// 0x000ade70
void CPlayerPed::ProcessVehicleHorn()
{
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
        return;
    GTA_CONTROLSET* keys;
    BYTE player = m_nPlayerNumber;
    if (!player)
        keys = GameGetInternalKeys();
    else
        keys = GameGetPlayerKeys(player);
    PED_TYPE* ped = m_pGamePed;
    VEHICLE_TYPE* vehicle = ped->vehicle;
    if (vehicle && (ped->stateFlags & 0x100) && vehicle->driver == ped)
        vehicle->horn2 = keys->current.leftShock != 0;
}

// 0x000adee0
const char* CPlayerPed::GetLoadedShoppingDataSubsection()
{
    if (!m_pGamePed)
        return 0;
    // GTA SA virtual address: 0x00a9a7d8; returns the address, not a pointer loaded there.
    return GamePool_Ped_GetAt(m_nHandle) ? (const char*)0xa9a7d8 : 0;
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
    if (!m_pGamePed)
        return 0;
    if (!GamePool_Ped_GetAt(m_nHandle))
        return 0;
    PED_TYPE* ped = m_pGamePed;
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
    if (!m_pGamePed)
        return;
    if (!GamePool_Ped_GetAt(m_nHandle))
        return;
    PED_TYPE* ped = m_pGamePed;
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
    BYTE player = m_nPlayerNumber;
    if (!player)
        return GameSetLocalPlayerSkillLevel(skill, value);
    GameSetRemotePlayerSkillLevel(player, skill, value);
}

// 0x000ae080
DWORD CPlayerPed::GetBonePosition(int bone, VECTOR* position)
{
    // GTA SA virtual addresses: excluded vtable0x00863c40, callee0x005e4280.
    if (!m_pGamePed)
        return 0;
    if (m_pGamePed->vtable == 0x863c40)
        return 0;
    PED_TYPE* ped = m_pGamePed;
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
    if (!m_pGamePed)
        return 0;
    if (m_pGamePed->vtable == 0x863c40)
        return 0;
    PED_TYPE* ped = m_pGamePed;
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
    if (!m_pGamePed)
        return;
    void* clump = GetRwObject();
    if (clump)
        GameRwUpdateClumpAnimations(clump, timeStep, onScreen);
}

// 0x000ae160
void CPlayerPed::ApplyClumpAnimation(int mode, DWORD first, DWORD second, DWORD third)
{
    if (!m_pGamePed || m_pGamePed->vtable == 0x863c40 || !m_pGamePed->rwObject)
        return;
    void* clump = m_pGamePed->rwObject;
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
    return m_nPlayerNumber ? GameGetPlayerControlFlags(m_nPlayerNumber) : 0;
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
    DWORD* task = m_pGamePed->tasks->jumpJetpack;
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
    PED_TYPE* ped = m_pGamePed;
    if (!ped)
        return 0;
    if (ped->vtable == 0x863c40)
        return 0;
    if (!ped->rwObject)
        return 0;
    void* task = FindAnimationTask();
    return task ? PackAnimationTask(task) : PackQueuedAnimation();
}

// 0x000ae3d0
void CPlayerPed::ApplyPackedAnimation(DWORD packed)
{
    if (!m_pGamePed || m_pGamePed->vtable == 0x863c40 || !m_pGamePed->rwObject)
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
    PED_TYPE* ped = m_pGamePed;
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
    if (!m_pGamePed)
        return 0;
    if (m_pGamePed->vtable == 0x863c40)
        return 0;
    if (!m_pGamePed->rwObject)
        return 0;
    void* clump = m_pGamePed->rwObject;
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
    if (!m_pGamePed)
        return 0;
    if (m_pGamePed->vtable == 0x863c40)
        return 0;
    if (!m_pGamePed->rwObject)
        return 0;
    void* clump = m_pGamePed->rwObject;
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
    if (!m_pGamePed)
        return 0;
    if (m_pGamePed->vtable == 0x863c40)
        return 0;
    if (!m_pGamePed->rwObject)
        return 0;
    void* clump = m_pGamePed->rwObject;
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
    if (!m_pGamePed || m_pGamePed->vtable == 0x863c40)
        return;
    if (!m_pGamePed->rwObject)
        return;
    DWORD clump = (DWORD)m_pGamePed->rwObject;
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
    if (!m_pGamePed || m_pGamePed->vtable == 0x863c40)
        return;
    if (!m_pGamePed->rwObject)
        return;
    DWORD clump = (DWORD)m_pGamePed->rwObject;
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
    if (!m_pGamePed)
        return 0;
    if (m_pGamePed->vtable == 0x863c40)
        return 0;
    if (!m_pGamePed->rwObject)
        return 0;
    void* clump = m_pGamePed->rwObject;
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
    PED_TYPE* ped = m_pGamePed;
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
    PED_TYPE* ped = m_pGamePed;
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
    PED_TYPE* ped = m_pGamePed;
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
        if (m_pGamePed && m_pGamePed->vtable != 0x863c40 && m_pGamePed->rwObject)
        {
            void* clump = m_pGamePed->rwObject;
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
    PED_TYPE* backend = m_pGamePed;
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
        PED_TYPE* ped = m_pGamePed;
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
        PED_TYPE* ped = m_pGamePed;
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
    return DistanceBetweenPoints(first.position.x, first.position.y, first.position.z, second.position.x, second.position.y, second.position.z);
}

// 0x000aea30
BOOL CPlayerPed::HasAccessory()
{
    for (int i = 0; i < 10; ++i)
        if (m_accessoryOccupied[i] == 1)
            return TRUE;
    return FALSE;
}

// 0x000aea50
void CPlayerPed::DeleteAccessory(int index)
{
    if (index < 0 || index >= 10 || m_accessoryOccupied[index] != 1)
        return;
    if (m_accessoryObjects[index])
    {
        delete m_accessoryObjects[index];
        m_accessoryObjects[index] = 0;
    }
    memset(&m_accessoryInfo[index], 0, sizeof(m_accessoryInfo[index]));
    m_accessoryOccupied[index] = 0;
}

// 0x000aeab0
BOOL CPlayerPed::GetAccessoryState(int index)
{
    if (index < 0 || index >= 10)
        return FALSE;
    return m_accessoryOccupied[index] == 1;
}

// 0x000aeae0
void CPlayerPed::GetAimOffsetMatrix(MATRIX4X4* matrix)
{
    int bone = 2;
    PED_TYPE* ped = m_pGamePed;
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
    matrix->position.x = aim->front.x * 0.04f + matrix->position.x;
    matrix->position.y = aim->front.y * 0.04f + matrix->position.y;
    matrix->position.z = matrix->position.z + 0.08f;
}

// 0x000aeb60
void* CPlayerPed::GetAimedPed()
{
    PED_TYPE* ped = m_pGamePed;
    // GTA SA virtual address: excluded vtable0x00863c40.
    if (!ped)
        return 0;
    if (ped->vtable == 0x863c40)
        return 0;
    if (!ped->rwObject)
        return 0;
    return ped->target;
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
        memcpy(&position, &matrix.position, 12);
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
        PED_TYPE* ped = m_pGamePed;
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
        memcpy(&position, &matrix.position, 12);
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
        if (!m_pGamePed || m_pGamePed->vtable == 0x863c40 || !m_pGamePed->rwObject)
            continue;
        void* clump = m_pGamePed->rwObject;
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
    return 1.0f - axis.z;
}

// 0x000aee80
void CPlayerPed::SetBulletData(PedBulletData* data)
{
    if (!data)
    {
        m_bHasBulletData = FALSE;
        memset(&m_bulletData, 0, sizeof(m_bulletData));
        return;
    }
    m_bHasBulletData = TRUE;
    m_bulletData.entity = data->entity;
    m_bulletData.origin = data->origin;
    m_bulletData.target = data->target;
    m_bulletData.offset = data->offset;
    if (!m_nPlayerNumber && pNetGame)
    {
        CPlayerPool* players = pNetGame->GetPlayerPool();
        if (players)
            players->GetLocalPlayer()->SendBullet(data);
    }
}

// 0x000aef40
void CPlayerPed::SetKeys(WORD mask, WORD leftRight, WORD upDown)
{
    GTA_CONTROLSET* keys = GameGetPlayerKeys(m_nPlayerNumber);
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
    if (m_pGamePed && (m_pGamePed->stateFlags & 0x100) && (mask & 1))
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
    if ((mask & 1) && !(m_pGamePed && !(m_pGamePed->stateFlags & 0x100) && m_pGamePed->tasks->jumpJetpack && *m_pGamePed->tasks->jumpJetpack == 0x8705c4))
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
    GameStoreRemotePlayerKeys(m_nPlayerNumber, keys);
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
    PED_TYPE* ped = m_pGamePed;
    if (ped && (ped->stateFlags & 0x100) && keys->current.leftShoulder2)
        result |= 1;
    result <<= 1;
    if (keys->current.rightShoulder1)
        result |= 1;
    result <<= 1;
    if (ped && (ped->stateFlags & 0x100) && keys->current.rightShoulder2)
        result |= 1;
    result <<= 1;
    if (keys->current.square)
        result |= 1;
    result <<= 1;
    BOOL jetpack = FALSE;
    if (ped && !(ped->stateFlags & 0x100))
    {
        DWORD* task = ped->tasks->jumpJetpack;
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
        PED_TYPE* current = *(PED_TYPE* volatile*)&m_pGamePed;
        WEAPON_SLOT_TYPE* slot = &current->weapons[current->currentWeaponSlot];
        if (slot)
        {
            DWORD weapon = slot->type;
            if (weapon > 15 && weapon != 46 && !slot->ammo)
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
void CPlayerPed::CreateArrow(DWORD color)
{
    if (m_arrow)
    {
        ScriptCommand(&g_pedDeleteArrowCommand, m_arrow);
        m_arrow = 0;
    }
    ScriptCommand(&create_arrow_above_actor, m_nHandle, &m_arrow);
    ScriptCommand(&g_pedArrowColorCommand, m_arrow, color);
    ScriptCommand(&show_on_radar2, m_arrow, 2);
}

// 0x000af390
void CPlayerPed::GiveWeapon(int weapon, int ammo)
{
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
        return;
    int model = GameGetWeaponModelIDFromWeaponID(weapon);
    if (model == -1)
        return;
    if (!pGame->IsModelAvailable(model))
    {
        pGame->RequestModel(model, 2);
        pGame->LoadRequestedModels();
        while (!pGame->IsModelAvailable(model))
            Sleep(1);
    }
    *pbyteCurrentPlayer = m_nPlayerNumber;
    GameStoreLocalPlayerSkills();
    GameSetRemotePlayerSkills(m_nPlayerNumber);
    PED_TYPE* ped = m_pGamePed;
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
    if (!m_pGamePed)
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
    origin.x = (float)(aim->front.x * 0.2f) + bone.x;
    origin.y = (float)(aim->front.y * 0.2f) + bone.y;
    origin.z = (float)(aim->front.z * 0.2f) + bone.z;
    target.x = (float)(aim->front.x * 50.0f) + bone.x;
    target.y = (float)(aim->front.y * 50.0f) + bone.y;
    target.z = (float)(aim->front.z * 50.0f) + bone.z;
    BYTE collision[52];
    ProcessLineOfSight(&origin, &target, collision, &entity, 1, 1, 1, 1, 0, 1, 0, 1);
    // Native ignores AL and tests the returned entity pointer instead.
    if (entity)
    {
        position->x = ((VECTOR*)collision)->x;
        position->y = ((VECTOR*)collision)->y;
        position->z = ((VECTOR*)collision)->z;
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
    weaponOffsetOut->x = weaponOffset->x;
    weaponOffsetOut->y = weaponOffset->y;
    weaponOffsetOut->z = weaponOffset->z;
    // GTA SA virtual addresses: excluded vtable 0x00863c40, callee 0x005e4280.
    if (m_pGamePed && m_pGamePed->vtable != 0x863c40)
    {
        PED_TYPE* ped = m_pGamePed;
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
    position->z = (weaponOffset->z + position->z) + 0.15f;
    if (m_pGamePed && m_pGamePed->vtable != 0x863c40)
    {
        PED_TYPE* ped = m_pGamePed;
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
    if (m_nPlayerNumber)
    {
        savedMode = *pbyteCameraMode;
        *pbyteCameraMode = GameGetPlayerCameraMode(m_nPlayerNumber);
        savedModeWord = *wCameraMode2;
        *wCameraMode2 = GameGetPlayerCameraMode(m_nPlayerNumber);
        if (*wCameraMode2 == 4)
            *wCameraMode2 = 0;
        GameStoreLocalPlayerCameraExtZoom();
        GameSetRemotePlayerCameraExtZoom(m_nPlayerNumber);
        GameStoreLocalPlayerAim();
        GameSetRemotePlayerAim(m_nPlayerNumber);
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(m_nPlayerNumber);
    }
    g_pedFiringContext = this;
    PedBulletData* data = m_bHasBulletData ? &m_bulletData : 0;
    g_pedFiringData = data;
    VECTOR origin = {0, 0, 0}, muzzle = {0, 0, 0};
    DWORD weapon;
    if (m_pGamePed && GamePool_Ped_GetAt(m_nHandle))
    {
        ScriptCommand(&get_actor_armed_weapon, m_nHandle, &weapon);
        if ((BYTE)weapon == 34)
        {
            GameWeaponFireSniper((m_pGamePed ? &m_pGamePed->weapons[m_pGamePed->currentWeaponSlot] : 0), m_pGamePed);
            goto fired;
        }
    }
    GetWeaponAimOffsets(0, &origin, &muzzle);
    GameWeaponFireInstantHit((m_pGamePed ? &m_pGamePed->weapons[m_pGamePed->currentWeaponSlot] : 0), m_pGamePed, &origin, &muzzle, 0, 0, 0, 0, 1);
fired:
    g_pedFiringContext = 0;
    g_pedFiringData = 0;
    if (m_nPlayerNumber)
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
    if (m_nPlayerNumber)
    {
        savedMode = *pbyteCameraMode;
        *pbyteCameraMode = GameGetPlayerCameraMode(m_nPlayerNumber);
        savedModeWord = *wCameraMode2;
        *wCameraMode2 = GameGetPlayerCameraMode(m_nPlayerNumber);
        if (*wCameraMode2 == 4)
            *wCameraMode2 = 0;
        GameStoreLocalPlayerCameraExtZoom();
        GameSetRemotePlayerCameraExtZoom(m_nPlayerNumber);
        GameStoreLocalPlayerAim();
        GameSetRemotePlayerAim(m_nPlayerNumber);
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(m_nPlayerNumber);
    }
    GetCameraMode();
    VECTOR* weaponOffset = (VECTOR*)GetCurrentWeaponInfo();
    if (*pbyteCameraMode == 55)
    {
        MATRIX4X4 matrix;
        GetBoneMatrixById(&matrix, m_pGamePed->bones[4]->id);
        GameTransformRwPoint(origin, weaponOffset, &matrix);
    }
    else
    {
        if (m_pGamePed && m_pGamePed->vtable != 0x863c40)
        {
            PED_TYPE* ped = m_pGamePed;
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
        origin->z = (weaponOffset->z + origin->z) + 0.15f;
    }
    float range = 300.0f;
    float x = origin->x;
    float y = origin->y;
    float z = origin->z;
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
    target->x = destination.x;
    target->y = destination.y;
    target->z = destination.z;
    if (m_nPlayerNumber)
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
    if (m_pGamePed && (m_pGamePed->goggles || m_bGoggles))
        return;
    if (!GetWeaponSlot(44) && !GetWeaponSlot(45))
        GiveWeapon(44, 1);
    CTaskUseGoggles* task = new CTaskUseGoggles;
    // The native allocation/constructor path does not handle a null result here.
    task->ApplyToPed(this);
    m_bGoggles = 1;
}

// 0x000afb10
void CPlayerPed::ClearAimTarget()
{
    if (!m_pGamePed)
        return;
    if (!m_pGamePed->goggles && !m_bGoggles)
        return;
    m_bGoggles = 0;
    PED_TYPE* ped = m_pGamePed;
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
    PED_TYPE* ped = m_pGamePed;
    if (GamePool_Ped_GetAt(m_nHandle))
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
void CPlayerPed::Kill()
{
    if (!m_nHandle || !m_pGamePed)
        return;
    PED_TYPE* ped = m_pGamePed;
    if (!(ped->stateFlags & 0x100) && ped->tasks->jumpJetpack && *ped->tasks->jumpJetpack == 0x8705c4)
        DisableJetpack();
    ExtinguishFire();
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    m_pGamePed->health = 0.0f;
    *pbyteCurrentPlayer = m_nPlayerNumber;
    ScriptCommand(&g_pedKillCommand, m_nHandle);
    *pbyteCurrentPlayer = 0;
}

// 0x000afc80
void CPlayerPed::SetWeaponAmmo(BYTE weapon, WORD ammo)
{
    if (m_pGamePed)
    {
        WEAPON_SLOT_TYPE* slot = GetWeaponSlot(weapon);
        if (slot)
            slot->ammo = ammo;
    }
}

// 0x000afcb0
void CPlayerPed::ProcessDancing()
{
    if (!m_bDancing || !m_pGamePed || !CEntity::DoesExist() || m_nPlayerNumber)
        return;
    GTA_CONTROLSET* keys = GameGetInternalKeys();
    short vertical = (short)keys->previous.leftStickY;
    short horizontal = (short)keys->previous.leftStickX;
    if (!PerformingCustomAnimation())
    {
        int style = m_danceStyle;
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
    if (move == m_lastDanceMove)
        return;
    m_lastDanceMove = move;
    const char* animation = GetAnimationForDance(move);
    if (animation)
    {
        int style = m_danceStyle;
        ApplyAnimation(animation, DanceStyleLibs[style], 4.0f, 0, 0, 0, 0, 0);
    }
}

// 0x000afed0
void CPlayerPed::GiveStuff(int type)
{
    if (m_stuffObject)
        DropStuff();
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    if (type == 4)
    {
        ScriptCommand(&g_pedBehaviorCreateObjectCommand, 1485, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePool_Object_GetAt(m_stuffObject))
        {
            m_stuffObject = 0;
            return;
        }
        ScriptCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.0, 0.0, 0.0, 6, 16, "NULL", "NULL", -1);
        m_stuffType = 4;
    }
    else if (type == 1)
    {
        ScriptCommand(&g_pedBehaviorCreateObjectCommand, 1543, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePool_Object_GetAt(m_stuffObject))
        {
            m_stuffObject = 0;
            return;
        }
        ScriptCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.05000000074505806, 0.029999999329447746, (-0.30000001192092896), 6, 16, "NULL", "NULL", -1);
        m_stuffType = 1;
    }
    else if (type == 2)
    {
        ScriptCommand(&g_pedBehaviorCreateObjectCommand, 1486, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePool_Object_GetAt(m_stuffObject))
        {
            m_stuffObject = 0;
            return;
        }
        ScriptCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.05000000074505806, 0.029999999329447746, (-0.05000000074505806), 6, 16, "NULL", "NULL", -1);
        m_stuffType = 2;
    }
    else if (type == 3)
    {
        ScriptCommand(&g_pedBehaviorCreateObjectCommand, 1546, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePool_Object_GetAt(m_stuffObject))
        {
            m_stuffObject = 0;
            return;
        }
        ScriptCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.03999999910593033, 0.10000000149011612, (-0.019999999552965164), 6, 16, "NULL", "NULL", -1);
        m_stuffType = 3;
    }
}

// 0x000b0180
void CPlayerPed::ProcessAccessories()
{
    bool bonesUpdated = false;
    for (int i = 0; i < 10; i++)
    {
        if (i < 0 || i >= 10 || m_accessoryOccupied[i] != 1)
            continue;
        CObject* object = m_accessoryObjects[i];
        if (!object || !object->m_pGameEntity)
            continue;
        if (DoesExist())
        {
            if (!bonesUpdated)
            {
                PED_TYPE* ped = m_pGamePed;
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
            DWORD* vtable = *(DWORD**)m_accessoryObjects[i]->m_pGameEntity;
            void* backend = m_accessoryObjects[i]->m_pGameEntity;
            // clang-format off
            __asm {
                mov eax,vtable
                mov ecx,backend
                call dword ptr [eax+0ch]
            }
            // clang-format on
            MATRIX4X4 matrix;
            int bone = m_accessoryInfo[i].bone;
            PED_TYPE* gamePed = m_pGamePed;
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
            GameTransformPoint(&position, &matrix, &m_accessoryInfo[i].offset);
            memcpy(&matrix.position, &position, sizeof(position));
            if (m_accessoryInfo[i].rotation.x != 0.0f)
                GameRotateRwMatrixOnAxis(&matrix, 0, m_accessoryInfo[i].rotation.x);
            if (m_accessoryInfo[i].rotation.y != 0.0f)
                GameRotateRwMatrixOnAxis(&matrix, 1, m_accessoryInfo[i].rotation.y);
            if (m_accessoryInfo[i].rotation.z != 0.0f)
                GameRotateRwMatrixOnAxis(&matrix, 2, m_accessoryInfo[i].rotation.z);
            GameScaleRwMatrix(&matrix, &m_accessoryInfo[i].scale);
            m_accessoryObjects[i]->SetMatrix(matrix);
            m_accessoryObjects[i]->UpdateRwFrame();
            // clang-format off
            __asm {
                mov eax,vtable
                mov ecx,backend
                call dword ptr [eax+8]
            }
            // clang-format on
        }
        else
            m_accessoryObjects[i]->Teleport(0.0f, 0.0f, 0.0f);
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
            factor = 1.0f - axis.z;
        }
        if (GetModelTable28() == 5 || GetModelTable28() == 22)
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
        else if (GetModelTable24() == 124)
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
        PED_TYPE* backend = m_pGamePed;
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
        if (i >= 0 && i < 10 && m_accessoryOccupied[i] == 1)
        {
            CObject* object = m_accessoryObjects[i];
            if (object)
            {
                delete object;
                m_accessoryObjects[i] = 0;
            }
            memset(&m_accessoryInfo[i], 0, sizeof(m_accessoryInfo[i]));
            m_accessoryOccupied[i] = 0;
        }
    }
}

// 0x000b0710
void CPlayerPed::AddAccessory(int index, const PedAccessoryState* info)
{
    PED_TYPE* ped = m_pGamePed;
    // GTA SA virtual address: excluded backend vtable0x00863c40.
    if (!ped || ped->vtable == 0x863c40 || !ped->rwObject)
        return;
    if (index < 0 || index >= 10 || info->bone <= 0 || info->bone > 18)
        return;
    if (GetAccessoryState(index))
        DeleteAccessory(index);
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    m_accessoryInfo[index] = *info;
    if (m_accessoryInfo[index].model < 0 && g_customModels && g_customModels->IsObjectEntry(m_accessoryInfo[index].model) && !g_customModels->GetLoadedFlag(m_accessoryInfo[index].model) &&
        !g_customModels->LoadObjectEntry(m_accessoryInfo[index].model))
        m_accessoryInfo[index].model = 18631;
    CObject* object = new CObject(m_accessoryInfo[index].model, matrix.position.x, matrix.position.y, matrix.position.z, m_accessoryInfo[index].rotation, 200.0f, 1, 0, 0);
    m_accessoryObjects[index] = object;
    if (info->materialColor1)
        object->SetMaterial(-1, 0, 0, 0, info->materialColor1);
    if (info->materialColor2)
        m_accessoryObjects[index]->SetMaterial(-1, 1, 0, 0, info->materialColor2);
    m_accessoryObjects[index]->SetCollisionFlag(FALSE);
    m_accessoryOccupied[index] = 1;
}

// 0x000b08e0
CPlayerPed::CPlayerPed(BYTE player, int model, float x, float y, float z, float rotation)
{
    DWORD handle = 0, scriptPlayer = (BYTE)player;
    m_pGamePed = 0;
    m_nHandle = 0;
    ScriptCommand(&create_player, &scriptPlayer, (double)x, (double)y, (double)z, &handle);
    ScriptCommand(&create_actor_from_player, &scriptPlayer, &handle);
    m_nHandle = handle;
    m_pGamePed = GamePool_Ped_GetAt(handle);
    m_pGameEntity = m_pGamePed;
    m_nPlayerNumber = (BYTE)player;
    SetPlayerPedPtrRecord((BYTE)player, m_pGamePed);
    ScriptCommand(&set_actor_weapon_droppable, m_nHandle, 1);
    ScriptCommand(&g_pedImmunitiesCommand, m_nHandle, 0, 0, 1, 0, 0);
    ScriptCommand(&g_pedCriticalHitsCommand, m_nHandle, 0);
    if (pNetGame)
    {
        DWORD setting = pNetGame->settings->deathDropMoney;
        ScriptCommand(&set_actor_money, m_nHandle, 0);
        ScriptCommand(&set_actor_money, m_nHandle, setting);
    }
    unknown2a8 = 1;
    unknown2ac = 1;
    m_arrow = 0;
    m_parachuteObject = 0;
    m_bUsingCellphone = 0;
    m_bGoggles = 0;
    m_bDancing = 0;
    m_bUrinating = 0;
    m_bCuffed = 0;
    m_bCarrying = 0;
    SetModelIndex(model);
    if (m_pGamePed && GamePool_Ped_GetAt(m_nHandle))
    {
        m_pGamePed->targetRotation = DegToRad(rotation);
        m_pGamePed->rotation = DegToRad(rotation);
    }
    GameResetPlayerKeys(m_nPlayerNumber);
    m_stuffType = 0;
    m_stuffObject = 0;
    m_drunkLevel = 0;
    m_bJumpDisabled = 0;
    m_bCrouchDisabled = 0;
    m_bSprintDisabled = 0;
    m_bHasBulletData = FALSE;
    memset(&m_bulletData, 0, sizeof(m_bulletData));
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    matrix.position.x = x;
    matrix.position.y = y;
    matrix.position.z = z + 0.15f;
    SetMatrix(matrix);
    for (int i = 0; i < 10; i++)
    {
        m_accessoryOccupied[i] = 0;
        m_accessoryObjects[i] = 0;
        memset(&m_accessoryInfo[i], 0, 52);
    }
    m_pAimMarker = 0;
    m_bHasBulletData = FALSE;
    memset(&m_bulletData, 0, sizeof(m_bulletData));
}

// 0x000b0ba0
void CPlayerPed::Destroy()
{
    DWORD pedPtr = (DWORD)m_pGamePed;
    GameResetPlayerKeys(m_nPlayerNumber);
    SetPlayerPedPtrRecord(m_nPlayerNumber, 0);
    // If it points to the CPlaceable vtable it's not valid
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle) || m_pGamePed->vtable == 0x863c40)
    {
        m_pGamePed = 0;
        m_pGameEntity = 0;
        m_nHandle = 0;
        return;
    }
    if (m_parachuteObject)
    {
        ScriptCommand(&disassociate_object, m_parachuteObject, 0.0, 0.0, 0.0, 0);
        ScriptCommand(&destroy_object_with_fade, m_parachuteObject);
        m_parachuteObject = 0;
    }
    if (HasAccessory())
        DeleteAllAccessories();
    if (m_stuffType)
        DropStuff();
    if (m_pGamePed->stateFlags & 0x100)
        WarpFromVehicle(100.0f, 100.0f, 10.0f);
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
    m_pGamePed = 0;
    m_pGameEntity = 0;
}

// 0x000b0ce0
void* CPlayerPed::GetCameraAimHit(VECTOR* position)
{
    void* entity = 0;
    if (!m_pGamePed)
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
        position->x = ((VECTOR*)collision)->x;
        position->y = ((VECTOR*)collision)->y;
        position->z = ((VECTOR*)collision)->z;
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
        m_pAimMarker->Teleport(position.x, position.y, position.z);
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
        m_pAimMarker->Teleport(position.x, position.y, position.z);
    }
    else if (m_pAimMarker)
    {
        delete m_pAimMarker;
        m_pAimMarker = 0;
    }
}
