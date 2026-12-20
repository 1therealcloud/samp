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
// 0x002a9a50
DWORD g_gamePlayerFlags[210];
#pragma bss_seg(".pstate$b")
// Shared raw raster snapshots (+14 and +0C), between flags and matrix caches.
// 0x002a9d98
DWORD g_gamePlayerTableUnknown2A9D98[2];
#pragma bss_seg(".pstate$c")
// 0x002a9da0
DWORD g_gameLocalPedMatrix;
#pragma bss_seg(".pstate$d")
// 0x002a9da4
DWORD g_gameVehicleMatrix;
#pragma bss_seg(".pstate$e")
// 0x002a9da8
void* g_gamePlayerPeds[210];
#pragma bss_seg(".pstate$f")
// 0x002aa0f0
BYTE g_gamePlayerControllerState[210][16];
#pragma bss_seg()

// 0x002a92a0
void* g_pedCommandTaskSnapshot;
// 0x0011f258
const float g_pedFloorRayLength = 1.75f;
// 0x0018f4a4
DWORD g_pedVehicleEntryFlag;
// 0x002a92a4
DWORD g_pedDrunkVehicleTick;
// 0x001181c0
const float g_pedDrunkShakeScale = 0.02f;
// 0x00117668
const float g_pedDrunkSpeedThreshold = 0.05f;
// 0x0011f15c
const Scripting::OpcodeInfo g_pedDetachParachute = {0x682, "ifffi"};
// 0x0011f148
const Scripting::OpcodeInfo g_pedDestroyParachute = {0x9a2, "i"};
// 0x0011f238
const Scripting::OpcodeInfo g_pedDropStuff = {0x70a, "iifffiissi"};
// 0x0011efcc
const Scripting::OpcodeInfo g_pedWarpFromVehicle = {0x362, "ifff"};
// 0x0011f320
const char g_pedNullAnimation[5] = "NULL";
// 0x0011ef54
const Scripting::OpcodeInfo g_pedGetCurrentWeaponCommand = {0x470, "iv"};
// 0x0011ef40
const Scripting::OpcodeInfo g_pedSetArmedWeaponCommand = {0x1b9, "ii"};
// 0x0011f0d0
const Scripting::OpcodeInfo g_pedCommand087e = {0x87e, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef90
const Scripting::OpcodeInfo g_pedCommand0446 = {0x446, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e604
const Scripting::OpcodeInfo g_entityTeleportCommand = {0x7c7, {0x69, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f1c0
const Scripting::OpcodeInfo g_pedFightingStyleCommand = {0x7fe, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f198
const Scripting::OpcodeInfo g_pedCellphoneCommand = {0x729, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eef0
const Scripting::OpcodeInfo g_pedDeleteArrowCommand = {0x164, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef18
const Scripting::OpcodeInfo g_pedSpawnInfoCommand = {0x16c, {0x66, 0x66, 0x66, 0x66, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f1ac
const Scripting::OpcodeInfo g_pedHandsUpCommand = {0x5c4, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef7c
const Scripting::OpcodeInfo g_pedImmunitiesCommand = {0x2ab, {0x69, 0x69, 0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f01c
const Scripting::OpcodeInfo g_pedRotationCommand = {0x173, {0x69, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f1d4
const Scripting::OpcodeInfo g_pedParachuteCleanupCommand = {0x108, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ee8c
const Scripting::OpcodeInfo g_pedCreateArrowCommand = {0x187, {0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef04
const Scripting::OpcodeInfo g_pedArrowColorCommand = {0x165, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f184
const Scripting::OpcodeInfo g_pedArrowModeCommand = {0x18b, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ae68
const double g_pedParachuteZero = 0.0;
// 0x0011f1e8
const Scripting::OpcodeInfo g_pedStopUrinationEffectCommand = {0x650, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f008
const Scripting::OpcodeInfo g_pedExitVehicleCommand = {0x5cd, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f0a8
const Scripting::OpcodeInfo g_pedApplyAnimationCommand = {0x812, {0x69, 0x73, 0x73, 0x66, 0x69, 0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f0bc
const Scripting::OpcodeInfo g_pedIsPerformingAnimationCommand = {0x611, {0x69, 0x73, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e324
const char g_pedBlockedAnimationLibrary[4] = {0x53, 0x45, 0x58, 0x0};
// 0x00154db0
char g_pedDanceLibraries[4][16] = {0x57, 0x4f, 0x50, 0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x47, 0x46, 0x55, 0x4e, 0x4b, 0x0,
                                   0x0,  0x0,  0x0,  0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0, 0x52, 0x55, 0x4e, 0x4e, 0x49, 0x4e, 0x47, 0x4d, 0x41, 0x4e, 0x0,  0x0,
                                   0x0,  0x0,  0x0,  0x0, 0x53, 0x54, 0x52, 0x49, 0x50, 0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0};
// 0x00154df0
char g_pedDanceNames[4][16] = {0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f, 0x4c, 0x4f, 0x4f, 0x50, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x44, 0x41, 0x4e, 0x43, 0x45, 0x5f,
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
// 0x00117a39
const char g_pedEmptyDanceAnimation[1] = {0x0};
// 0x0011eec8
const Scripting::OpcodeInfo g_pedSelectInteriorCommand = {0x4bb, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f0f8
const Scripting::OpcodeInfo g_pedLinkInteriorCommand = {0x860, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f058
const Scripting::OpcodeInfo g_pedRefreshInteriorCommand = {0x4e4, {0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ef2c
const Scripting::OpcodeInfo g_pedControllableCommand = {0x1b4, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f044
const Scripting::OpcodeInfo g_pedFreezeCommand = {0x4d7, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f080
const Scripting::OpcodeInfo g_pedKillCommand = {0x321, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f06c
const Scripting::OpcodeInfo g_pedWarpPassengerCommand = {0x430, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eff4
const Scripting::OpcodeInfo g_pedEnterPassengerCommand = {0x5ca, {0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011efe0
const Scripting::OpcodeInfo g_pedEnterDriverCommand = {0x5cb, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f1fc
const Scripting::OpcodeInfo g_pedCreateUrinationEffectCommand = {0x66a, {0x73, 0x69, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f210
const Scripting::OpcodeInfo g_pedStartUrinationEffectCommand = {0x64c, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eacc
const char g_pedUrinationLibrary[9] = {0x50, 0x41, 0x55, 0x4c, 0x4e, 0x4d, 0x41, 0x43, 0x0};
// 0x0011f378
const char g_pedUrinationAnimation[10] = {0x50, 0x49, 0x53, 0x53, 0x5f, 0x4c, 0x4f, 0x4f, 0x50, 0x0};
// 0x0011f354
const char g_pedUrinationEffect[10] = {0x50, 0x45, 0x54, 0x52, 0x4f, 0x4c, 0x43, 0x41, 0x4e, 0x0};
// 0x0011f360
const double g_pedUrinationOffsetY = 0.57999998331069946;
// 0x0011f368
const double g_pedUrinationOffsetZ = -0.079999998211860657;
// 0x0011f370
const double g_pedUrinationDirectionY = 0.0099999997764825821;
// 0x0011ef68
const Scripting::OpcodeInfo g_pedWarpDriverCommand = {0x36a, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eedc
const Scripting::OpcodeInfo g_pedTrainCameraCommand = {0x158, {0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011ead8
const char g_pedSmokeLibrary[6] = {0x47, 0x41, 0x4e, 0x47, 0x53, 0x0};
// 0x0011f348
const char g_pedSmokeAnimation[12] = {0x73, 0x6d, 0x6b, 0x63, 0x69, 0x67, 0x5f, 0x70, 0x72, 0x74, 0x6c, 0x0};
// 0x0011eae0
const char g_pedDrinkLibrary[4] = {0x42, 0x41, 0x52, 0x0};
// 0x0011f338
const char g_pedDrinkAnimationM[15] = {0x64, 0x6e, 0x6b, 0x5f, 0x73, 0x74, 0x6e, 0x64, 0x4d, 0x5f, 0x6c, 0x6f, 0x6f, 0x70, 0x0};
// 0x0011f328
const char g_pedDrinkAnimationF[15] = {0x64, 0x6e, 0x6b, 0x5f, 0x73, 0x74, 0x6e, 0x64, 0x46, 0x5f, 0x6c, 0x6f, 0x6f, 0x70, 0x0};
// 0x0011f224
const Scripting::OpcodeInfo g_pedDrunkShakeCommand = {0x52c, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eea0
const Scripting::OpcodeInfo g_pedCreatePlayerCommand = {0x53, "vfffv"};
// 0x0011eeb4
const Scripting::OpcodeInfo g_pedGetPlayerHandleCommand = {0x1f5, "vv"};
// 0x0011f0e4
const Scripting::OpcodeInfo g_pedCommand03fe = {0x3fe, "ii"};
// 0x0011f388
const float g_pedSpawnLift = 0.15f;
// 0x0011f094
const Scripting::OpcodeInfo g_pedBehaviorWalkStyleCommand = {0x245, "is"};
// 0x0011f030
const Scripting::OpcodeInfo g_pedBehaviorDrivebyCommand = {0x713, "iiiffffiii"};
// 0x0011efa4
const Scripting::OpcodeInfo g_pedBehaviorCreateObjectCommand = {0x107, "ifffv"};
// 0x0011f120
const Scripting::OpcodeInfo g_pedBehaviorAttachCommand = {0x69b, "iiffffff"};
// 0x0011f134
const Scripting::OpcodeInfo g_pedBehaviorObjectFlagCommand = {0x750, "ii"};
// 0x0011f170
const Scripting::OpcodeInfo g_pedBehaviorObjectScalarCommand = {0x8d2, "if"};
// 0x0011f10c
const Scripting::OpcodeInfo g_pedBehaviorObjectAnimationCommand = {0x75a, "issfii"};
// 0x0011efb8
const Scripting::OpcodeInfo g_pedBehaviorEffectCommand = {0x18c, "fffi"};
// 0x0011f268
const char g_pedParachuteOpenObject[12] = "PARA_OPEN_O";
// 0x0011f2f8
const char g_pedParachuteDecelObject[13] = "PARA_DECEL_O";
// 0x0011f2dc
const char g_pedParachuteFloatObject[13] = "PARA_FLOAT_O";
// 0x0011f2c0
const char g_pedParachuteSteerRightObject[14] = "PARA_STEERR_O";
// 0x0011f2a4
const char g_pedParachuteSteerLeftObject[14] = "PARA_STEERL_O";
// 0x0011f280
const char g_pedParachuteLandWaterObject[18] = "PARA_LAND_WATER_O";
// 0x0011a928
const double g_pedParachuteOne = 1.0;
// 0x0011f278
const double g_pedParachuteOpeningSpeed = 1000.0;
// 0x0011f260
const double g_pedDrivebyDistance = 300.0;
// 0x0011f3a8
const double g_pedStuffOffset1X = 0.05000000074505806;
// 0x0011f3b0
const double g_pedStuffOffset1Y = 0.029999999329447746;
// 0x0011f3b8
const double g_pedStuffOffset1Z = -0.30000001192092896;
// 0x0011f3a0
const double g_pedStuffOffset2Z = -0.05000000074505806;
// 0x0011f390
const double g_pedStuffOffset3X = 0.03999999910593033;
// 0x0011c988
const double g_pedStuffOffset3Y = 0.10000000149011612;
// 0x0011f398
const double g_pedStuffOffset3Z = -0.019999999552965164;
struct PedPoseBone
{
    int bone;
    GameQuaternion rotation;
};
// 0x00155298
static const PedPoseBone g_pedDancePose[9] = {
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
// 0x00155130
static const PedPoseBone g_pedSecondaryPose[12] = {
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
// 0x002a9280
char g_pedShoppingName[32];
// 0x0018f664
CPed* g_pedFiringContext;
// 0x0018f668
void* g_pedFiringData;
// 0x0011c6d4
const char g_pedBoneIdFormat[3] = "%d";

// 0x000ab690
CPed::CPed()
{
    m_nHandle = 1;
    m_pGamePed = GameFindLocalPed();
    m_pGameEntity = GameFindLocalPed();
    m_nPlayerNumber = 0;
    GameAssignPlayerPed(0, m_pGamePed);
    Scripting::ProcessCommand(&g_pedCommand087e, m_nHandle, 1);
    Scripting::ProcessCommand(&g_pedCommand0446, m_nHandle, 0);
    unknown2a8 = 1;
    unknown2ac = 1;
    m_arrow = 0;
    m_parachuteObject = 0;
    m_bUrinating = 0;
    unknown2d2 = 0;
    m_bDancing = 0;
    m_danceStyle = 0;
    m_bUsingCellphone = 0;
    m_lastDanceMove = 0;
    m_stuffType = 0;
    m_stuffObject = 0;
    m_drunkLevel = 0;
    unknown2f6 = 0;
    unknown2f7 = 0;
    unknown2f8 = 0;
    for (int i = 0; i < 10; i++)
    {
        m_accessoryOccupied[i] = FALSE;
        m_accessoryObjects[i] = 0;
        memset(&m_accessoryInfo[i], 0, 52);
    }
    unknown2f9 = 0;
}

// 0x000b0ea0
CPed::~CPed()
{
    Destroy();
}

// 0x000aba90
BOOL CPed::IsInVehicle()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return (BOOL)ped;
    return (*(DWORD*)(ped + 0x46c) >> 8) & 1;
}

// 0x000abbe0
BOOL CPed::IsPassenger()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    BYTE* vehicle = *(BYTE**)(ped + 0x58c);
    if (vehicle && (*(DWORD*)(ped + 0x46c) & 0x100) && (*(void**)(vehicle + 0x460) != ped || *(short*)(vehicle + 0x22) == 0x23a || *(short*)(vehicle + 0x22) == 0x239))
        return TRUE;
    return FALSE;
}

// 0x000adca0
BOOL CPed::UsingCellphone()
{
    return m_bUsingCellphone;
}

// 0x000ad890
DWORD CPed::GetStuff()
{
    return m_stuffType;
}

// 0x000ade60
BOOL CPed::DoesUrinating()
{
    return m_bUrinating;
}

// 0x000aba60
BYTE CPed::GetState()
{
    return *((BYTE*)m_pGamePed + 0x530);
}

// 0x000abc20
void* CPed::GetVehicle()
{
    return *(void**)((BYTE*)m_pGamePed + 0x58c);
}

// 0x000adbb0
void CPed::SetDrunkLevel(DWORD level)
{
    m_drunkLevel = level;
}

// 0x000ad760
BOOL CPed::DoesDancing()
{
    return unknown2d2 != 0;
}

// 0x000ab9f0
DWORD CPed::GetFlags()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return (DWORD)ped;
    return *(DWORD*)(ped + 0x46c);
}

// 0x000ab7d0
void CPed::ResetPointers()
{
    m_pGamePed = GamePoolPedGetAt(m_nHandle);
    m_pGameEntity = m_pGamePed;
}

// 0x000ab990
void CPed::SetHealth(float health)
{
    if (m_pGamePed)
        *(DWORD*)((BYTE*)m_pGamePed + 0x540) = *(DWORD*)&health;
}

// 0x000ab9d0
void CPed::SetArmour(float armour)
{
    if (m_pGamePed)
        *(DWORD*)((BYTE*)m_pGamePed + 0x548) = *(DWORD*)&armour;
}

// 0x000aba10
void CPed::SetFlags(DWORD flags)
{
    if (m_pGamePed)
        *(DWORD*)((BYTE*)m_pGamePed + 0x46c) = flags;
}

// 0x000ab970
float CPed::GetHealth()
{
    if (!m_pGamePed)
        return g_objectScaleLowerBound;
    return *(float*)((BYTE*)m_pGamePed + 0x540);
}

// 0x000ab9b0
float CPed::GetArmour()
{
    if (!m_pGamePed)
        return g_objectScaleLowerBound;
    return *(float*)((BYTE*)m_pGamePed + 0x548);
}

// 0x000aba70
void CPed::SetState(BYTE state)
{
    if (m_pGamePed)
        *(DWORD*)((BYTE*)m_pGamePed + 0x530) = state;
}

// 0x000ad480
BOOL CPed::IsOnGround()
{
    return m_pGamePed && (*((BYTE*)m_pGamePed + 0x46c) & 3) ? TRUE : FALSE;
}

// 0x000abd60
void* CPed::GetCurrentWeaponSlot()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    return ped ? ped + 0x5a0 + ped[0x718] * 0x1c : 0;
}

// 0x000ab850
void CPed::SetAim(const CameraAim* aim)
{
    AimStuff::SetAim(m_nPlayerNumber, aim);
}

// 0x000ab7f0
void CPed::SetInitialState()
{
    // GTA SA virtual address: 0x0060cd20, backend ECX, one callee-popped argument.
    void* ped = m_pGamePed;
    // clang-format off
    __asm { push 0
        mov ecx,ped
        mov edx,0x60cd20
        call edx
    }
    // clang-format on
}

// 0x000adee0
const char* CPed::GetLoadedShoppingDataSubsection()
{
    if (!m_pGamePed)
        return 0;
    // GTA SA virtual address: 0x00a9a7d8; returns the address, not a pointer loaded there.
    return GamePoolPedGetAt(m_nHandle) ? (const char*)0xa9a7d8 : 0;
}

// 0x000abd30
void CPed::RemoveWeaponWhenEnteringVehicle()
{
    void* ped = m_pGamePed;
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

// 0x000aeb60
void* CPed::GetAimedPed()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    // GTA SA virtual address: excluded vtable0x00863c40.
    if (!ped)
        return 0;
    if (*(DWORD*)ped == 0x863c40)
        return 0;
    if (!*(DWORD*)(ped + 0x18))
        return 0;
    return *(void**)(ped + 0x79c);
}

// 0x000ad4a0
void CPed::ResetDamageEntity()
{
    if (m_pGamePed)
    {
        *(DWORD*)((BYTE*)m_pGamePed + 0x764) = 0;
        *(DWORD*)((BYTE*)m_pGamePed + 0x760) = 255;
    }
}

// 0x000adcd0
void CPed::SetFightingStyle(int style)
{
    if (m_pGamePed)
        Scripting::ProcessCommand(&g_pedFightingStyleCommand, m_nHandle, style, 6);
}

// 0x000aeab0
BOOL CPed::GetAccessoryState(int index)
{
    if (index < 0 || index >= 10)
        return FALSE;
    return m_accessoryOccupied[index] == 1;
}

// 0x000adc70
void CPed::EnableCellphone(BOOL enabled)
{
    if (m_pGamePed)
    {
        m_bUsingCellphone = enabled;
        Scripting::ProcessCommand(&g_pedCellphoneCommand, m_nHandle, enabled);
    }
}

// 0x000ab8b0
DWORD CPed::GetVehicleRef()
{
    if (!m_pGamePed)
        return 0;
    return GamePoolVehicleGetIndex(*(void**)((BYTE*)m_pGamePed + 0x58c));
}

// 0x000ab8d0
void CPed::DeleteArrow()
{
    if (m_arrow)
    {
        Scripting::ProcessCommand(&g_pedDeleteArrowCommand, m_arrow);
    }
    m_arrow = 0;
}

// 0x000adf00
void CPed::LoadShoppingDataSubsection(const char* name)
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

// 0x000ac370
void CPed::SetSpawnInfo(const CVector* position, float rotation)
{
    Scripting::ProcessCommand(&g_pedSpawnInfoCommand, (double)position->x, (double)position->y, (double)position->z, (double)rotation, 0);
}

// 0x000aba30
BOOL CPed::IsDead()
{
    if (m_pGamePed && *(float*)((BYTE*)m_pGamePed + 0x540) > g_objectScaleLowerBound)
        return FALSE;
    return TRUE;
}

// 0x000acdb0
void* CPed::GetWeaponSlot(DWORD weapon)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped)
    {
        for (BYTE index = 0; index < 13; ++index)
        {
            if (*(DWORD*)(ped + 0x5a0 + index * 0x1c) == weapon)
                return ped + 0x5a0 + index * 0x1c;
        }
    }
    return 0;
}

// 0x000afc80
void CPed::SetWeaponAmmo(BYTE weapon, WORD ammo)
{
    if (m_pGamePed)
    {
        BYTE* slot = (BYTE*)GetWeaponSlot(weapon);
        if (slot)
            *(DWORD*)(slot + 0x0c) = ammo;
    }
}

// 0x000ab810
BYTE CPed::GetAim()
{
    KeyPad* keys = KeyStuff::GetInternalKeys();
    if (keys->keys1[11])
        return 1;
    if (keys->keys1[10])
        return 2;
    BYTE mask = (keys->keys1[9] == 0) - 1;
    return mask & 3;
}

// 0x000ad600
BOOL CPed::PerformingCustomAnimation()
{
    if (!m_pGamePed)
        return FALSE;
    if (!CEntity::DoesExist())
        return FALSE;
    BYTE* tasks = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
    if (*(DWORD*)(tasks + 0x10))
        return TRUE;
    return FALSE;
}

// 0x000ac9e0
BOOL CPed::HasJetpack()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || (*(DWORD*)(ped + 0x46c) & 0x100))
        return FALSE;
    BYTE* tasks = *(BYTE**)(ped + 0x47c);
    BYTE* task = *(BYTE**)(tasks + 0x10);
    // GTA SA virtual address: 0x008705c4, native task vtable comparison.
    if (!task)
        return FALSE;
    return *(DWORD*)task == 0x8705c4;
}

// 0x000ad720
void CPed::StopDancing()
{
    CMatrix matrix;
    unknown2d2 = 0;
    GetMatrix(&matrix);
    Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
}

// 0x000ad510
float CPed::GetAimZ()
{
    if (m_pGamePed)
    {
        void* state = *(void**)((BYTE*)m_pGamePed + 0x480);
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
    return g_objectScaleLowerBound;
}

// 0x000abd80
BOOL CPed::CurrentWeaponHasAmmo()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return TRUE;
    BYTE* slot = (BYTE*)((DWORD)ped + 0x5a0 + *(ped + 0x718) * 0x1c);
    if (!slot)
        return TRUE;
    DWORD weapon = *(DWORD*)slot;
    if (weapon <= 15 || weapon == 46 || *(DWORD*)(slot + 0x0c))
        return TRUE;
    return FALSE;
}

// 0x000ad4d0
void CPed::RemoveWeaponModel(int weapon)
{
    if (m_pGamePed)
    {
        void* ped = m_pGamePed;
        void* info = g_pGame->GetWeaponInfo(weapon, 1);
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

// 0x000ae080
DWORD CPed::GetBonePosition(int bone, CVector* position)
{
    // GTA SA virtual addresses: excluded vtable0x00863c40, callee0x005e4280.
    if (!m_pGamePed)
        return 0;
    if (*(DWORD*)m_pGamePed == 0x863c40)
        return 0;
    void* ped = m_pGamePed;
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

// 0x000abc30
void CPed::ClearWeapons()
{
    void* ped = m_pGamePed;
    *g_clientCrashPedContext = m_nPlayerNumber;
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
    *g_clientCrashPedContext = 0;
}

// 0x000ac930
void CPed::EnableJetpack()
{
    if (m_pGamePed)
    {
        *g_clientCrashPedContext = m_nPlayerNumber;
        CMatrix* matrix = *(CMatrix**)((BYTE*)m_pGamePed + 0x14);
        Teleport(matrix->position.x, matrix->position.y, matrix->position.z);
        // clang-format off
        // GTA SA virtual address: 0x00439600, no stack arguments.
        __asm mov eax, 0x439600
        __asm call eax
        // clang-format on
        *g_clientCrashPedContext = 0;
    }
}

// 0x000ac730
void CPed::HandsUp()
{
    if (m_pGamePed && !(*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100) && CEntity::DoesExist() && GamePoolPedGetAt(m_nHandle))
        Scripting::ProcessCommand(&g_pedHandsUpCommand, m_nHandle, -2);
}

// 0x000ab920
void CPed::SetImmunities(DWORD bullet, DWORD fire, DWORD explosion, DWORD collision, DWORD melee)
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
        Scripting::ProcessCommand(&g_pedImmunitiesCommand, m_nHandle, bullet, fire, explosion, collision, melee);
}

// 0x000ac7e0
void CPed::HoldObject(DWORD object)
{
    if (m_pGamePed && CEntity::DoesExist() && GamePoolPedGetAt(m_nHandle))
    {
        void* ped = m_pGamePed;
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

// 0x000ad550
void CPed::SetAimZ(float value)
{
    if (value > g_vehicleTrainSpeedMaximum || value < g_vehicleTrainSpeedMinimum)
        return;
    if (m_pGamePed)
    {
        void* state = *(void**)((BYTE*)m_pGamePed + 0x480);
        // clang-format off
        __asm {
            mov eax, state
            mov ebx, value
            mov [eax+0x54], ebx
        }
        // clang-format on
    }
}

// 0x000adbd0
void CPed::ApplyCommandTask(const char* name, int p1, int p2, int p3, const CVector* p4, int p5, float p6, int p7, int p8, int p9)
{
    void* ped = m_pGamePed;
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
void CPed::DestroyCommandTask()
{
    if (m_pGamePed)
    {
        BYTE* manager = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
        void* task = *(void**)(manager + 0x2c);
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
            manager = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
            *(DWORD*)(manager + 0x2c) = 0;
        }
    }
}

// 0x000ac780
BOOL CPed::DoesHandsUp()
{
    if (m_pGamePed && !(*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100) && CEntity::DoesExist() && GamePoolPedGetAt(m_nHandle))
    {
        BYTE* manager = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
        BYTE* task = *(BYTE**)(manager + 0x10);
        // GTA SA virtual address: task vtable0x0085a29c.
        if (!task)
            return FALSE;
        return *(DWORD*)task == 0x85a29c;
    }
    return FALSE;
}

// 0x000ac980
void CPed::DisableJetpack()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped && !(*(DWORD*)(ped + 0x46c) & 0x100))
    {
        BYTE* manager = *(BYTE**)(ped + 0x47c);
        void* task = *(void**)(manager + 0x10);
        // GTA SA virtual addresses: vtable0x008705c4 and callee0x006801d0.
        if (task && *(DWORD*)task == 0x8705c4)
        {
            void* backendTask = task;
            // clang-format off
            __asm { mov ecx,backendTask
                mov edx,0x6801d0
                push 1
                call edx
            }
            // clang-format on
            manager = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
            *(DWORD*)(manager + 0x10) = 0;
        }
    }
}

// 0x000abb30
void CPed::ForceRotation(float rotation)
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
    {
        *(float*)((BYTE*)m_pGamePed + 0x55c) = GameHeadingToRadians(rotation);
        *(float*)((BYTE*)m_pGamePed + 0x558) = GameHeadingToRadians(rotation);
    }
}

// 0x000abb80
void CPed::SetRotation(float rotation)
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
    {
        *(float*)((BYTE*)m_pGamePed + 0x55c) = GameHeadingToRadians(rotation);
        *(float*)((BYTE*)m_pGamePed + 0x558) = GameHeadingToRadians(rotation);
        Scripting::ProcessCommand(&g_pedRotationCommand, m_nHandle, (double)rotation);
    }
}

// 0x000aea50
void CPed::DeleteAccessory(int index)
{
    if (index < 0 || index >= 10 || m_accessoryOccupied[index] != 1)
        return;
    if (m_accessoryObjects[index])
    {
        delete (CEntity*)m_accessoryObjects[index];
        m_accessoryObjects[index] = 0;
    }
    memset(&m_accessoryInfo[index], 0, sizeof(m_accessoryInfo[index]));
    m_accessoryOccupied[index] = 0;
}

// 0x000abdc0
__declspec(naked) float CPed::GetDistanceToEntity(CEntity* entity)
{
    // clang-format off
    // Native uninitialized matrix outputs and extended x87 return are intentional.
    __asm { sub esp,0x80
        lea eax,[esp]
        push eax
        call CEntity::GetMatrix
        lea ecx,[esp+0x40]
        push ecx
        mov ecx,[esp+0x88]
        call CEntity::GetMatrix
        fld dword ptr [esp+0x38]
        fsub dword ptr [esp+0x78]
        fld dword ptr [esp+0x34]
        fsub dword ptr [esp+0x74]
        fld dword ptr [esp+0x30]
        fsub dword ptr [esp+0x70]
        fld st(0)
        fmul st(0),st(1)
        fld st(2)
        fmul st(0),st(3)
        faddp st(1),st(0)
        fld st(3)
        fmul st(0),st(4)
        faddp st(1),st(0)
        fsqrt
        fstp st(3)
        fstp st(0)
        fstp st(0)
        add esp,0x80
        ret 4
    }
    // clang-format on
}

// 0x000ad000
void CPed::DestroyParachute()
{
    if (m_parachuteObject)
    {
        Scripting::ProcessCommand(&g_pedDetachParachute, m_parachuteObject, g_pedParachuteZero, g_pedParachuteZero, g_pedParachuteZero, 0);
        Scripting::ProcessCommand(&g_pedParachuteCleanupCommand, m_parachuteObject);
        m_parachuteObject = 0;
    }
}

// 0x000af330
void CPed::CreateArrow(DWORD color)
{
    if (m_arrow)
    {
        Scripting::ProcessCommand(&g_pedDeleteArrowCommand, m_arrow);
        m_arrow = 0;
    }
    Scripting::ProcessCommand(&g_pedCreateArrowCommand, m_nHandle, &m_arrow);
    Scripting::ProcessCommand(&g_pedArrowColorCommand, m_arrow, color);
    Scripting::ProcessCommand(&g_pedArrowModeCommand, m_arrow, 2);
}

// 0x000abe20
int CPed::GetVehicleSeatIndex()
{
    void* ped = m_pGamePed;
    if (*((BYTE*)ped + 0x530) == 50)
    {
        BYTE* vehicle = *(BYTE**)((BYTE*)ped + 0x58c);
        if (vehicle)
        {
            if (*(void**)(vehicle + 0x460) == ped)
                return 0;
            if (*(void**)(vehicle + 0x464) == ped)
                return 1;
            if (*(void**)(vehicle + 0x468) == ped)
                return 2;
            if (*(void**)(vehicle + 0x46c) == ped)
                return 3;
            if (*(void**)(vehicle + 0x470) == ped)
                return 4;
            if (*(void**)(vehicle + 0x474) == ped)
                return 5;
            if (*(void**)(vehicle + 0x478) == ped)
                return 6;
            if (*(void**)(vehicle + 0x47c) == ped)
                return 7;
        }
    }
    return -1;
}

// 0x000adde0
void CPed::StopUrinating()
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle) && m_bUrinating)
    {
        DWORD* effect = (DWORD*)unknown2bd;
        if (*effect)
        {
            Scripting::ProcessCommand(&g_pedStopUrinationEffectCommand, *effect);
            *effect = 0;
        }
        CMatrix matrix;
        GetMatrix(&matrix);
        Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
        m_bUrinating = 0;
    }
}

#if defined(MATCHING)
// 0x000ac100
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CPed::ExitVehicle()
{
    // clang-format off
    __asm {
        push esi
        mov esi, ecx
        mov eax, dword ptr [esi + 0x2a4]
        test eax, eax
        je Lac188
        mov eax, dword ptr [esi + 0x44]
        push eax
        call GamePoolPedGetAt
        test eax, eax
        je Lac188
        mov eax, dword ptr [esi + 0x2a4]
        mov ecx, dword ptr [eax + 0x46c]
        test ch, 1
        je Lac188
        test eax, eax
        je Lac188
        mov eax, dword ptr [eax + 0x58c]
        push eax
        call GamePoolVehicleGetIndex
        test eax, eax
        je Lac188
        mov eax, dword ptr [esi + 0x2a4]
        test eax, eax
        je Lac155
        mov eax, dword ptr [eax + 0x58c]
        push eax
        call GamePoolVehicleGetIndex
    Lac155:
        push eax
        call GamePoolVehicleGetAt
        test eax, eax
        je Lac188
        mov ax, word ptr [eax + 0x22]
        cmp ax, 0x23a
        je Lac188
        cmp ax, 0x21a
        je Lac188
        mov ecx, esi
        call CPed::GetVehicleRef
        mov ecx, dword ptr [esi + 0x44]
        push eax
        push ecx
        push offset g_pedExitVehicleCommand
        call Scripting::ProcessCommand
        add esp, 0xc
    Lac188:
        pop esi
        ret
    }
    // clang-format on
}
#else
// 0x000ac100
void CPed::ExitVehicle()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    if (!(*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100))
        return;
    if (!GetVehicleRef())
        return;
    BYTE* vehicle = (BYTE*)GamePoolVehicleGetAt(GetVehicleRef());
    if (!vehicle)
        return;
    WORD model = *(WORD*)(vehicle + 0x22);
    if (model == 570 || model == 538)
        return;
    Scripting::ProcessCommand(&g_pedExitVehicleCommand, m_nHandle, GetVehicleRef());
}
#endif

// 0x000afb50
void CPed::SetModelIndex(int model)
{
    void* ped = m_pGamePed;
    if (GamePoolPedGetAt(m_nHandle))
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

// 0x000ace50
void CPed::ApplyAnimation(const char* name, const char* library, float speed, DWORD loop, DWORD lockX, DWORD lockY, DWORD freeze, int time)
{
    BOOL loaded = FALSE;
    int wait = 0;
    if (!m_pGamePed)
        return;
    if (!GamePoolPedGetAt(m_nHandle))
        return;
    if (!_stricmp(library, g_pedBlockedAnimationLibrary))
        return;
    if (!g_pGame->IsAnimationLoaded(library))
    {
        g_pGame->RequestAnimation(library);
        while (!g_pGame->IsAnimationLoaded(library))
        {
            Sleep(1);
            wait++;
            if (wait == 15)
                return;
        }
        loaded = TRUE;
    }
    Scripting::ProcessCommand(&g_pedApplyAnimationCommand, m_nHandle, name, library, (double)speed, loop, lockX, lockY, freeze, time);
}

// 0x000acf20
BOOL CPed::IsPerformingAnimation(const char* name)
{
    if (m_pGamePed)
    {
        if (Scripting::ProcessCommand(&g_pedIsPerformingAnimationCommand, m_nHandle, name))
            return TRUE;
    }
    return FALSE;
}

// 0x000ad6d0
void CPed::StartDancing(int style)
{
    if (style < 0 || style > 3)
        return;
    unknown2d2 = 1;
    *(DWORD*)unknown2d6 = style;
    if (m_nPlayerNumber == 0)
        ApplyAnimation(g_pedDanceNames[style], g_pedDanceLibraries[style], 16.0f, 1, 0, 0, 0, -1);
}

// 0x000abab0
__declspec(naked) float CPed::GetRotation()
{
    // clang-format off
    __asm { sub esp,0x40
        push esi
        mov esi,ecx
        mov eax,[esi+0x2a4]
        test eax,eax
        jz no_rotation
        mov eax,[esi+0x44]
        push eax
        call GamePoolPedGetAt
        test eax,eax
        jnz rotation_matrix
    no_rotation:
        fld dword ptr [g_objectScaleLowerBound]
        pop esi
        add esp,0x40
        ret
    rotation_matrix:
        lea ecx,[esp+4]
        push ecx
        mov ecx,esi
        call CEntity::GetMatrix
        fld dword ptr [esp+0x14]
        fchs
        fld dword ptr [esp+0x18]
        fpatan
        fmul dword ptr [g_entityRadiansToDegrees]
        fcom dword ptr [g_objectScaleLowerBound]
        fnstsw ax
        test ah,5
        jp rotation_upper
        fadd dword ptr [g_anglePeriod]
        pop esi
        add esp,0x40
        ret
    rotation_upper:
        fcom dword ptr [g_anglePeriod]
        fnstsw ax
        test ah,1
        jnz rotation_done
        fsub dword ptr [g_anglePeriod]
    rotation_done:
        pop esi
        add esp,0x40
        ret
    }
    // clang-format on
}

// 0x000ac6e0
__declspec(naked) void* CPed::GetCurrentWeaponInfo()
{
    // clang-format off
    // Preserve the native uninitialized output slot on a null-backend path.
    __asm { mov eax,[ecx+0x2a4]
        sub esp,8
        test eax,eax
        jz weapon_info_return
        test eax,eax
        jz no_weapon_slot
        movzx ecx,byte ptr [eax+0x718]
        imul ecx,ecx,0x1c
        lea eax,[ecx+eax+0x5a0]
        jmp query_weapon_info
    no_weapon_slot:
        xor eax,eax
    query_weapon_info:
        mov edx,[eax]
        mov ecx,g_pGame
        push ebx
        push 1
        push edx
        call CGame::GetWeaponInfo
        mov [esp+8],eax
        mov ebx,[esp+8]
        lea eax,[ebx+0x24]
        mov [esp+4],eax
        pop ebx
    weapon_info_return:
        mov eax,[esp]
        add esp,8
        ret
    }
    // clang-format on
}

// 0x000ad5c0
inline DWORD CPed::GetModelTable28()
{
    if (!m_pGamePed)
        return 0xffffffff;
    return GameReadPedModelTable28(*(short*)((BYTE*)m_pGamePed + 0x22));
}

// 0x000ad5e0
inline DWORD CPed::GetModelTable24()
{
    if (!m_pGamePed)
        return 0xffffffff;
    return GameReadPedModelTable24(*(short*)((BYTE*)m_pGamePed + 0x22));
}

// 0x000ad770
const char* CPed::GetAnimationForDance(int move)
{
    if (unknown2d2)
    {
        int style = *(int*)unknown2d6;
        if (style >= 0 && style <= 2)
        {
            if (GetModelTable28() == 5 || GetModelTable28() == 22)
                return g_pedDanceMoveTables[0][move];
            return g_pedDanceMoveTables[1][move];
        }
        if (style == 3)
            return g_pedDanceMoveTables[2][move];
    }
    return g_pedEmptyDanceAnimation;
}

// 0x000acf60
void CPed::LinkToInterior(BYTE interior, BOOL refresh)
{
    if (!m_pGamePed)
        return;
    if (m_nPlayerNumber == 0)
    {
        Scripting::ProcessCommand(&g_pedSelectInteriorCommand, (DWORD)interior);
        Scripting::ProcessCommand(&g_pedLinkInteriorCommand, m_nHandle, (DWORD)interior);
        if (refresh)
        {
            CMatrix matrix;
            GetMatrix(&matrix);
            Scripting::ProcessCommand(&g_pedRefreshInteriorCommand, (double)matrix.position.x, (double)matrix.position.y);
        }
    }
    else
        Scripting::ProcessCommand(&g_pedLinkInteriorCommand, m_nHandle, (DWORD)interior);
}

// 0x000ac3b0
void CPed::SetControllable(BOOL enabled)
{
    if (!GamePoolPedGetAt(m_nHandle))
        return;
    if (!enabled)
    {
        Scripting::ProcessCommand(&g_pedControllableCommand, (DWORD)m_nPlayerNumber, 0);
        Scripting::ProcessCommand(&g_pedFreezeCommand, m_nHandle, 1);
    }
    else
    {
        Scripting::ProcessCommand(&g_pedControllableCommand, (DWORD)m_nPlayerNumber, 1);
        Scripting::ProcessCommand(&g_pedFreezeCommand, m_nHandle, 0);
        if (m_pGamePed && (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100))
            return;
        CMatrix matrix;
        GetMatrix(&matrix);
        Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    }
}

// 0x000acd10
void CPed::CallBackend730AndVehicle490()
{
    if (m_pGamePed)
    {
        void* state = *(void**)((BYTE*)m_pGamePed + 0x730);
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
        BYTE* ped = (BYTE*)m_pGamePed;
        if (*(DWORD*)(ped + 0x46c) & 0x100)
        {
            BYTE* vehicle = *(BYTE**)(ped + 0x58c);
            if (vehicle)
            {
                state = *(void**)(vehicle + 0x490);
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

// 0x000afbd0
void CPed::Kill()
{
    if (!m_nHandle || !m_pGamePed)
        return;
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!(*(DWORD*)(ped + 0x46c) & 0x100) && *(DWORD**)(*(BYTE**)(ped + 0x47c) + 0x10) && **(DWORD**)(*(BYTE**)(ped + 0x47c) + 0x10) == 0x8705c4)
        DisableJetpack();
    CallBackend730AndVehicle490();
    CMatrix matrix;
    GetMatrix(&matrix);
    Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    *(DWORD*)((BYTE*)m_pGamePed + 0x540) = 0;
    *g_clientCrashPedContext = m_nPlayerNumber;
    Scripting::ProcessCommand(&g_pedKillCommand, m_nHandle);
    *g_clientCrashPedContext = 0;
}

// 0x000ac630
__declspec(naked) void* CPed::GetFloor()
{
    // clang-format off
    // Preserve native float spills, x87 stack lifetime and unchecked query output.
    __asm { sub esp,0x50
        push esi
        mov esi,ecx
        mov eax,[esi+0x2a4]
        test eax,eax
        jz floor_rejected
        mov ecx,[eax+0x46c]
        test ch,1
        jnz floor_rejected
        mov eax,[esi+0x44]
        push eax
        call GamePoolPedGetAt
        test eax,eax
        jz floor_rejected
        mov eax,[esi+0x2a4]
        mov ecx,[eax+0x14]
        fld dword ptr [ecx+0x30]
        push 0
        fst dword ptr [esp+0xc]
        mov edx,[eax+0x14]
        fld dword ptr [edx+0x34]
        push 0
        fst dword ptr [esp+0x14]
        mov eax,[eax+0x14]
        fld dword ptr [eax+0x38]
        push 0
        fsub dword ptr [g_vehicleCreationLift]
        push 0
        push 1
        push 0
        fstp dword ptr [esp+0x28]
        push 1
        fxch st(1)
        push 0
        fstp dword ptr [esp+0x34]
        lea ecx,[esp+0x24]
        push ecx
        fstp dword ptr [esp+0x3c]
        lea edx,[esp+0x44]
        fld dword ptr [esp+0x34]
        push edx
        fsub dword ptr [g_pedFloorRayLength]
        lea eax,[esp+0x3c]
        push eax
        lea ecx,[esp+0x34]
        push ecx
        fstp dword ptr [esp+0x4c]
        call GameProcessLineOfSightRaw
        mov eax,[esp+0x34]
        add esp,0x30
        pop esi
        add esp,0x50
        ret
    floor_rejected:
        xor eax,eax
        pop esi
        add esp,0x50
        ret
    }
    // clang-format on
}

// 0x000ac030
void CPed::EnterVehicle(int vehicle, BOOL passenger)
{
    if (!m_pGamePed)
        return;
    BYTE* backend = (BYTE*)GamePoolVehicleGetAt(vehicle);
    if (!backend || !GamePoolPedGetAt(m_nHandle))
        return;
    g_pedVehicleEntryFlag = 1;
    if (GetCurrentWeapon() == 46)
        SetArmedWeapon(0, 0);
    if (passenger)
    {
        if (*(WORD*)(backend + 0x22) == 570 && m_pGamePed == GameFindLocalPed())
            Scripting::ProcessCommand(&g_pedWarpPassengerCommand, m_nHandle, vehicle, -1);
        else
            Scripting::ProcessCommand(&g_pedEnterPassengerCommand, m_nHandle, vehicle, 3000, -1);
    }
    else
        Scripting::ProcessCommand(&g_pedEnterDriverCommand, m_nHandle, vehicle, 3000);
}

// 0x000add00
void CPed::StartUrinating()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle) || m_bUrinating)
        return;
    if (m_nPlayerNumber == 0)
        ApplyAnimation(g_pedUrinationAnimation, g_pedUrinationLibrary, 4.0f, 1, 0, 0, 0, -1);
    Scripting::ProcessCommand(&g_pedCreateUrinationEffectCommand, g_pedUrinationEffect, m_nHandle, g_pedParachuteZero, g_pedUrinationOffsetY, g_pedUrinationOffsetZ,
                              g_pedParachuteZero, g_pedUrinationDirectionY, g_pedParachuteZero, 1, (DWORD*)unknown2bd);
    Scripting::ProcessCommand(&g_pedStartUrinationEffectCommand, *(DWORD*)unknown2bd);
    m_bUrinating = 1;
}

// 0x000abeb0
void CPed::PutIntoVehicle(int vehicle, int seat)
{
    if (!m_pGamePed)
        return;
    if (!GamePoolVehicleGetAt(vehicle))
        return;
    if (!GamePoolPedGetAt(m_nHandle))
        return;
    if (GetCurrentWeapon() == 46)
        SetArmedWeapon(0, 0);
    BYTE* backend = (BYTE*)GamePoolVehicleGetAt(vehicle);
    if (*(float*)(backend + 0x4c0) == 0.0f)
        return;
    // GTA SA virtual address: excluded vehicle vtable 0x00863c40.
    if (*(DWORD*)backend == 0x863c40)
        return;
    if ((GameGetVehicleSubtype(backend) == 1 || GameGetVehicleSubtype(backend) == 2) && seat > (int)*(backend + 0x488))
        return;
    if (seat == 0)
    {
        BYTE* driver = *(BYTE**)(backend + 0x460);
        if (driver && (*(DWORD*)(driver + 0x46c) & 0x100))
            return;
        Scripting::ProcessCommand(&g_pedWarpDriverCommand, m_nHandle, vehicle);
    }
    else
    {
        seat--;
        Scripting::ProcessCommand(&g_pedWarpPassengerCommand, m_nHandle, vehicle, seat);
    }
    if (m_pGamePed == GameFindLocalPed() && (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100))
        g_pGame->m_pCamera->Restore();
    if (g_pNetGame)
    {
        CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
        WORD id = pool->Find(backend);
        if (id == 0xffff || id > 2000)
            return;
        CVehicle* train = pool->Get(id);
        if (train && train->IsTrainPart() && m_pGamePed == GameFindLocalPed())
            Scripting::ProcessCommand(&g_pedTrainCameraCommand, train->m_nHandle, 3, 2);
    }
}

// 0x000ad8a0
BOOL CPed::ApplyStuff()
{
    if (!m_stuffType)
        return FALSE;
    if (!m_pGamePed)
        return FALSE;
    if (!CEntity::DoesExist())
        return FALSE;
    KeyPad* keys;
    if (!m_nPlayerNumber)
        keys = KeyStuff::GetInternalKeys();
    else
        keys = KeyStuff::GetPlayerKeys(m_nPlayerNumber);
    SetArmedWeapon(0, 0);
    if (!m_nPlayerNumber && !PerformingCustomAnimation() && keys->keys1[17])
    {
        if (m_stuffType == 1 || m_stuffType == 2 || m_stuffType == 3)
        {
            if (GetModelTable28() == 5 || GetModelTable28() == 22)
                ApplyAnimation(g_pedDrinkAnimationF, g_pedDrinkLibrary, 4.0f, 0, 0, 0, 0, -1);
            else
                ApplyAnimation(g_pedDrinkAnimationM, g_pedDrinkLibrary, 4.0f, 0, 0, 0, 0, -1);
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
            ApplyAnimation(g_pedSmokeAnimation, g_pedSmokeLibrary, 700.0f, 0, 0, 0, 0, 2750);
            return TRUE;
        }
    }
    return FALSE;
}

// 0x000af1d0
WORD CPed::GetKeys(WORD* leftRight, WORD* upDown)
{
    WORD result = 0;
    KeyPad* keys = KeyStuff::GetInternalKeys();
    *leftRight = keys->keys1[0];
    *upDown = keys->keys1[1];
    if ((short)keys->keys1[2] > 0)
        result = 1;
    result <<= 1;
    if ((short)keys->keys1[2] < 0)
        result |= 1;
    result <<= 1;
    if ((short)keys->keys1[3] > 0)
        result |= 1;
    result <<= 1;
    if ((short)keys->keys1[3] < 0)
        result |= 1;
    result <<= 1;
    if (keys->keys1[21])
        result |= 1;
    result <<= 1;
    if (keys->keys1[19])
        result |= 1;
    result <<= 1;
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped && (*(DWORD*)(ped + 0x46c) & 0x100) && keys->keys1[5])
        result |= 1;
    result <<= 1;
    if (keys->keys1[6])
        result |= 1;
    result <<= 1;
    if (ped && (*(DWORD*)(ped + 0x46c) & 0x100) && keys->keys1[7])
        result |= 1;
    result <<= 1;
    if (keys->keys1[14])
        result |= 1;
    result <<= 1;
    BOOL jetpack = FALSE;
    if (ped && !(*(DWORD*)(ped + 0x46c) & 0x100))
    {
        BYTE* task = *(BYTE**)(*(BYTE**)(ped + 0x47c) + 0x10);
        // GTA SA virtual address: native jetpack task vtable 0x008705c4.
        if (task && *(DWORD*)task == 0x8705c4)
            jetpack = TRUE;
    }
    if (!jetpack && keys->keys1[15])
        result |= 1;
    result <<= 1;
    if (keys->keys1[16])
        result |= 1;
    result <<= 1;
    BOOL empty = FALSE;
    if (ped)
    {
        BYTE* current = (BYTE*)*(void* volatile*)&m_pGamePed;
        BYTE* slot = current + 0x5a0 + current[0x718] * 0x1c;
        if (slot)
        {
            DWORD weapon = *(DWORD*)slot;
            if (weapon > 15 && weapon != 46 && !*(DWORD*)(slot + 0xc))
                empty = TRUE;
        }
    }
    if (!empty && keys->keys1[17])
        result |= 1;
    result <<= 1;
    if (keys->keys1[18])
        result |= 1;
    result <<= 1;
    if (keys->keys1[4])
        result |= 1;
    return result;
}

// 0x000aef40
void CPed::SetKeys(WORD mask, WORD leftRight, WORD upDown)
{
    KeyPad* keys = KeyStuff::GetPlayerKeys(m_nPlayerNumber);
    if (keys->keys1[0] && leftRight)
    {
        keys->keys1[0] = leftRight;
        keys->keys2[0] = leftRight;
    }
    else if (leftRight && !keys->keys1[0])
    {
        keys->keys1[0] = leftRight;
        keys->keys2[0] = 0;
    }
    else if (!leftRight)
    {
        keys->keys1[0] = 0;
        keys->keys2[0] = 0;
    }
    if (keys->keys1[1] && upDown)
    {
        keys->keys1[1] = upDown;
        keys->keys2[1] = upDown;
    }
    else if (upDown && !keys->keys1[1])
    {
        keys->keys1[1] = upDown;
        keys->keys2[1] = 0;
    }
    else if (!upDown)
    {
        keys->keys1[1] = 0;
        keys->keys2[1] = 0;
    }
    if (mask & 1)
    {
        if (keys->keys1[4])
        {
            keys->keys1[4] = 0xff;
            keys->keys2[4] = 0xff;
        }
        else
        {
            keys->keys1[4] = 0xff;
            keys->keys2[4] = 0;
        }
    }
    else
    {
        keys->keys1[4] = 0;
        keys->keys2[4] = 0;
    }
    mask >>= 1;
    if (m_pGamePed && (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100) && (mask & 1))
    {
        if (keys->keys1[18])
        {
            keys->keys1[18] = 0xff;
            keys->keys2[18] = 0xff;
        }
        else
        {
            keys->keys1[18] = 0xff;
            keys->keys2[18] = 0;
        }
    }
    else
    {
        keys->keys1[18] = 0;
        keys->keys2[18] = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->keys1[17])
        {
            keys->keys1[17] = 0xff;
            keys->keys2[17] = 0xff;
        }
        else
        {
            keys->keys1[17] = 0xff;
            keys->keys2[17] = 0;
        }
    }
    else
    {
        keys->keys1[17] = 0;
        keys->keys2[17] = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->keys1[16])
        {
            keys->keys1[16] = 0xff;
            keys->keys2[16] = 0xff;
        }
        else
        {
            keys->keys1[16] = 0xff;
            keys->keys2[16] = 0;
        }
    }
    else
    {
        keys->keys1[16] = 0;
        keys->keys2[16] = 0;
    }
    mask >>= 1;
    // GTA SA virtual address: jetpack task vtable 0x008705c4.
    if ((mask & 1) && !(m_pGamePed && !(*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100) && *(DWORD**)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10) && **(DWORD**)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10) == 0x8705c4))
    {
        if (keys->keys1[15])
        {
            keys->keys1[15] = 0xff;
            keys->keys2[15] = 0xff;
        }
        else
        {
            keys->keys1[15] = 0xff;
            keys->keys2[15] = 0;
        }
    }
    else
    {
        keys->keys1[15] = 0;
        keys->keys2[15] = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->keys1[14])
        {
            keys->keys1[14] = 0xff;
            keys->keys2[14] = 0xff;
        }
        else
        {
            keys->keys1[14] = 0xff;
            keys->keys2[14] = 0;
        }
    }
    else
    {
        keys->keys1[14] = 0;
        keys->keys2[14] = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->keys1[7])
        {
            keys->keys1[7] = 0xff;
            keys->keys2[7] = 0xff;
        }
        else
        {
            keys->keys1[7] = 0xff;
            keys->keys2[7] = 0;
        }
    }
    else
    {
        keys->keys1[7] = 0;
        keys->keys2[7] = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->keys1[6])
        {
            keys->keys1[6] = 0xff;
            keys->keys2[6] = 0xff;
        }
        else
        {
            keys->keys1[6] = 0xff;
            keys->keys2[6] = 0;
        }
    }
    else
    {
        keys->keys1[6] = 0;
        keys->keys2[6] = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->keys1[5])
        {
            keys->keys1[5] = 0xff;
            keys->keys2[5] = 0xff;
        }
        else
        {
            keys->keys1[5] = 0xff;
            keys->keys2[5] = 0;
        }
    }
    else
    {
        keys->keys1[5] = 0;
        keys->keys2[5] = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->keys1[19] == 0xff)
        {
            keys->keys1[19] = 0xff;
            keys->keys2[19] = 0xff;
        }
        else
        {
            keys->keys1[19] = 0xff;
            keys->keys2[19] = 0;
        }
    }
    else
    {
        keys->keys1[19] = 0;
        keys->keys2[19] = 0;
    }
    mask >>= 1;
    if (mask & 1)
    {
        if (keys->keys1[21] == 0xff)
        {
            keys->keys1[21] = 0xff;
            keys->keys2[21] = 0xff;
        }
        else
        {
            keys->keys1[21] = 0xff;
            keys->keys2[21] = 0;
        }
    }
    else
    {
        keys->keys1[21] = 0;
        keys->keys2[21] = 0;
    }
    mask >>= 1;
    BYTE value = mask & 3;
    if (value == 2)
    {
        keys->keys1[3] = (WORD)128;
        keys->keys2[3] = (WORD)128;
    }
    else if (value == 1)
    {
        keys->keys1[3] = (WORD)-128;
        keys->keys2[3] = (WORD)-128;
    }
    else
    {
        keys->keys1[3] = 0;
        keys->keys2[3] = 0;
    }
    mask >>= 2;
    value = mask & 3;
    if (value == 2)
    {
        keys->keys1[2] = (WORD)128;
        keys->keys2[2] = (WORD)128;
    }
    else if (value == 1)
    {
        keys->keys1[2] = (WORD)-128;
        keys->keys2[2] = (WORD)-128;
    }
    else
    {
        keys->keys1[2] = 0;
        keys->keys2[2] = 0;
    }
    KeyStuff::SetKeys(m_nPlayerNumber, keys);
}

extern "C"
{
    // MSVC CRT x87 conversion helper, provided by selected runtime.
    // 0x000f9324
    __int64 __cdecl _ftol2();
}

// 0x000ad9f0
void CPed::ProcessDrunk()
{
    float delta = 0.0f;
    int level = (int)m_drunkLevel;
    if (level > 2000 && !m_nPlayerNumber)
    {
        int shake = (int)((float)level * g_pedDrunkShakeScale);
        if (shake > 250)
            shake = 250;
        else if (shake < 5)
            shake = 0;
        Scripting::ProcessCommand(&g_pedDrunkShakeCommand, 0, shake);
        if ((int)m_drunkLevel > 2000)
        {
            BYTE* ped = (BYTE*)m_pGamePed;
            if (ped && (*(DWORD*)(ped + 0x46c) & 0x100) && !IsPassenger())
            {
                BYTE* vehicle = *(BYTE**)(ped + 0x58c);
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
                    if (FloatOffset(*(float*)(vehicle + 0x44), 0) > g_pedDrunkSpeedThreshold || FloatOffset(*(float*)(vehicle + 0x48), 0) > g_pedDrunkSpeedThreshold)
                        *(float*)(vehicle + 0x58) += delta;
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
        Scripting::ProcessCommand(&g_pedDrunkShakeCommand, 0, 0);
    }
}

// 0x000b3770
__declspec(noinline) void* __stdcall GamePoolPedGetAt(int handle)
{
    void* result;
    // GTA SA thiscall backend. The pool goes in ECX and the handle on the stack.
    // clang-format off
    __asm {
        mov ebx,0xb74490
        mov ecx,[ebx]
        push handle
        mov ebx,0x404910
        call ebx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000aea30
BOOL CPed::HasAccessory()
{
    for (int i = 0; i < 10; ++i)
        if (m_accessoryOccupied[i] == 1)
            return TRUE;
    return FALSE;
}

// 0x000b06b0
void CPed::DeleteAllAccessories()
{
    for (int i = 0; i < 10; ++i)
    {
        if (i >= 0 && i < 10 && m_accessoryOccupied[i] == 1)
        {
            CEntity* object = (CEntity*)m_accessoryObjects[i];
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

// 0x000ad800
void CPed::DropStuff()
{
    if (m_stuffObject)
    {
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, 0.0, 0.0, 0.0, 6, 16, g_pedNullAnimation, g_pedNullAnimation, 0);
        m_stuffObject = 0;
    }
    CMatrix matrix;
    GetMatrix(&matrix);
    Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    m_stuffType = 0;
}

// 0x000ac190
void CPed::WarpFromVehicle(float x, float y, float z)
{
    if (GamePoolPedGetAt(m_nHandle) && m_pGamePed && (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100))
        Scripting::ProcessCommand(&g_pedWarpFromVehicle, m_nHandle, (double)x, (double)y, (double)z);
}

// 0x000b0ba0
void CPed::Destroy()
{
    DWORD pedPtr = (DWORD)m_pGamePed;
    KeyStuff::ResetKeys(m_nPlayerNumber);
    GameAssignPlayerPed(m_nPlayerNumber, 0);
    // If it points to the CPlaceable vtable it's not valid
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle) || *(DWORD*)m_pGamePed == 0x863c40)
    {
        m_pGamePed = 0;
        m_pGameEntity = 0;
        m_nHandle = 0;
        return;
    }
    if (m_parachuteObject)
    {
        Scripting::ProcessCommand(&g_pedDetachParachute, m_parachuteObject, 0.0, 0.0, 0.0, 0);
        Scripting::ProcessCommand(&g_pedDestroyParachute, m_parachuteObject);
        m_parachuteObject = 0;
    }
    if (HasAccessory())
        DeleteAllAccessories();
    if (m_stuffType)
        DropStuff();
    if (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100)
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

// 0x000acb10
BOOL CPed::HasDanceState()
{
    return m_bDancing != 0;
}

// 0x000aca60
BOOL CPed::HasDanceStyle()
{
    return m_danceStyle != 0;
}

// 0x000ab870
BYTE CPed::GetCurrentWeapon()
{
    if (!m_pGamePed)
        return 0;
    if (!GamePoolPedGetAt(m_nHandle))
        return 0;
    DWORD weapon;
    Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
    return (BYTE)weapon;
}

// 0x000abc80
void CPed::SetArmedWeapon(DWORD weapon, BYTE direct)
{
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
    {
        *g_clientCrashPedContext = m_nPlayerNumber;
        AimStuff::UpdateLocalSkills();
        AimStuff::ApplyPlayerSkills(m_nPlayerNumber);
        if ((!m_pGamePed || !(*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100)) && !direct)
            Scripting::ProcessCommand(&g_pedSetArmedWeaponCommand, m_nHandle, weapon);
        else
        {
            void* ped = m_pGamePed;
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
        AimStuff::ApplyLocalSkills();
        *g_clientCrashPedContext = 0;
    }
}

// 0x000adba0
DWORD CPed::GetDrunkLevel()
{
    return m_drunkLevel;
}

// 0x000715d0
PedAccessoryState* CPed::GetAccessoryInfo(int index)
{
    if (index < 0 || index >= 10 || !m_accessoryOccupied[index])
        return 0;
    return &m_accessoryInfo[index];
}

#if defined(MATCHING)
// 0x000ae680
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CPed::GetBoneMatrixById(CMatrix* out, int bone)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x18
        mov eax, dword ptr [ecx + 0x2a4]
        test eax, eax
        push esi
        push edi
        je Lae703
        cmp dword ptr [eax], 0x863c40
        je Lae703
        mov eax, dword ptr [eax + 0x18]
        test eax, eax
        je Lae703
        mov dword ptr [ebp - 0x10], eax
        cmp dword ptr [g_gameVersion], 1
        mov dword ptr [ebp - 0xc], 0
        mov dword ptr [ebp - 8], 0x734a40
        mov dword ptr [ebp - 4], 0x7c51a0
        je Lae6c9
        mov dword ptr [ebp - 4], 0x7c51e0
    Lae6c9:
        push dword ptr [ebp - 0x10]
        mov edx, dword ptr [ebp - 8]
        call edx
        pop edx
        mov dword ptr [ebp - 0xc], eax
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp - 0xc]
        mov edx, dword ptr [ebp - 4]
        call edx
        pop edx
        pop edx
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp - 0xc]
        mov edx, dword ptr [eax + 8]
        mov dword ptr [ebp - 0x18], edx
        mov eax, dword ptr [ebp - 0x14]
        mov esi, dword ptr [ebp - 0x18]
        mov edi, dword ptr [ebp + 8]
        shl eax, 6
        add esi, eax
        mov ecx, 0x10
        rep movsd
    Lae703:
        pop edi
        pop esi
        mov esp, ebp
        pop ebp
        ret 8
    }
    // clang-format on
}
#else
// 0x000ae680
void CPed::GetBoneMatrixById(CMatrix* out, int bone)
{
    // GTA SA virtual addresses: US/EU bone-index lookup and hierarchy lookup.
    DWORD getIndex;
    DWORD getHierarchy;
    DWORD hierarchy;
    void* clump;
    int index;
    DWORD matrices;
    // GTA SA virtual address: excluded vtable 0x00863c40.
    if (!m_pGamePed || *(DWORD*)m_pGamePed == 0x863c40 || !*(void**)((BYTE*)m_pGamePed + 0x18))
        return;
    clump = *(void**)((BYTE*)m_pGamePed + 0x18);
    hierarchy = 0;
    getHierarchy = 0x734a40;
    getIndex = 0x7c51a0;
    if (g_gameVersion != 1)
        getIndex = 0x7c51e0;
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
        mov eax, index
        mov esi, matrices
        mov edi, out
        shl eax, 6
        add esi, eax
        mov ecx, 16
        rep movsd
    }
    // clang-format on
}
#endif

// 0x000ae810
void CPed::GetBoneMatrix(CMatrix* out, int bone)
{
    void* ped = m_pGamePed;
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

// 0x000ab840
CameraAim* CPed::GetCameraAim()
{
    return AimStuff::GetInternalAim();
}

// 0x000b3dc0
BOOL __stdcall GameIsBackendOnScreen(void* backend)
{
    // GTA SA virtual address: thiscall backend, raw EAX normalized to BOOL.
    int result = 0;
    // clang-format off
    __asm {
        mov ecx,backend
        mov edx,534540h
        call edx
        mov result,eax
    }
    // clang-format on
    return result != 0;
}

// 0x000ab900
BOOL CPed::IsOnScreen()
{
    return m_pGamePed ? GameIsBackendOnScreen(m_pGamePed) : FALSE;
}

// 0x000ad5a0
void* CPed::GetContactEntity()
{
    return *(void**)((BYTE*)m_pGamePed + 0x584);
}

// 0x000ad5b0
void* CPed::GetContactVehicle()
{
    return *(void**)((BYTE*)m_pGamePed + 0x568);
}

// 0x000141e0
void CPed::SetCameraMode(BYTE mode)
{
    AimStuff::SetPlayerCameraMode(mode, m_nPlayerNumber);
}

// 0x00014200
void CPed::SetCameraExtZoomAndAspectRatio(float zoom, float aspect)
{
    AimStuff::SetPlayerCamera(m_nPlayerNumber, zoom, aspect);
}

// 0x000b40c0
void __stdcall GameSetPlayerFlag(BYTE player, DWORD value)
{
    g_gamePlayerFlags[player] = value;
}

// 0x000b08e0
CPed::CPed(BYTE player, int model, float x, float y, float z, float rotation)
{
    DWORD handle = 0, scriptPlayer = (BYTE)player;
    m_pGamePed = 0;
    m_nHandle = 0;
    Scripting::ProcessCommand(&g_pedCreatePlayerCommand, &scriptPlayer, (double)x, (double)y, (double)z, &handle);
    Scripting::ProcessCommand(&g_pedGetPlayerHandleCommand, &scriptPlayer, &handle);
    m_nHandle = handle;
    m_pGamePed = GamePoolPedGetAt(handle);
    m_pGameEntity = m_pGamePed;
    m_nPlayerNumber = (BYTE)player;
    GameAssignPlayerPed((BYTE)player, m_pGamePed);
    Scripting::ProcessCommand(&g_pedCommand087e, m_nHandle, 1);
    Scripting::ProcessCommand(&g_pedImmunitiesCommand, m_nHandle, 0, 0, 1, 0, 0);
    Scripting::ProcessCommand(&g_pedCommand0446, m_nHandle, 0);
    if (g_pNetGame)
    {
        DWORD setting = *(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3d5) + 1);
        Scripting::ProcessCommand(&g_pedCommand03fe, m_nHandle, 0);
        Scripting::ProcessCommand(&g_pedCommand03fe, m_nHandle, setting);
    }
    unknown2a8 = 1;
    unknown2ac = 1;
    m_arrow = 0;
    m_parachuteObject = 0;
    m_bUsingCellphone = 0;
    m_lastDanceMove = 0;
    unknown2d2 = 0;
    m_bUrinating = 0;
    m_bDancing = 0;
    m_danceStyle = 0;
    SetModelIndex(model);
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
    {
        *(float*)((BYTE*)m_pGamePed + 0x55c) = GameHeadingToRadians(rotation);
        *(float*)((BYTE*)m_pGamePed + 0x558) = GameHeadingToRadians(rotation);
    }
    KeyStuff::ResetKeys(m_nPlayerNumber);
    m_stuffType = 0;
    m_stuffObject = 0;
    m_drunkLevel = 0;
    unknown2f6 = 0;
    unknown2f7 = 0;
    unknown2f8 = 0;
    m_bHasBulletData = FALSE;
    memset(&m_bulletData, 0, sizeof(m_bulletData));
    CMatrix matrix;
    GetMatrix(&matrix);
    matrix.position.x = x;
    matrix.position.y = y;
    matrix.position.z = z + g_pedSpawnLift;
    SetMatrix(matrix);
    for (int i = 0; i < 10; i++)
    {
        m_accessoryOccupied[i] = 0;
        m_accessoryObjects[i] = 0;
        memset(&m_accessoryInfo[i], 0, 52);
    }
    unknown2f9 = 0;
    m_bHasBulletData = FALSE;
    memset(&m_bulletData, 0, sizeof(m_bulletData));
}

// 0x000b0710
void CPed::AddAccessory(int index, const PedAccessoryState* info)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    // GTA SA virtual address: excluded backend vtable0x00863c40.
    if (!ped || *(DWORD*)ped == 0x863c40 || !*(void**)(ped + 0x18))
        return;
    if (index < 0 || index >= 10 || info->bone <= 0 || info->bone > 18)
        return;
    if (GetAccessoryState(index))
        DeleteAccessory(index);
    CMatrix matrix;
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
        ((CObject*)m_accessoryObjects[index])->SetMaterial(-1, 1, 0, 0, info->materialColor2);
    ((CObject*)m_accessoryObjects[index])->SetCollisionFlag(FALSE);
    m_accessoryOccupied[index] = 1;
}

// 0x000ac470
BYTE CPed::GetDeathInfo(WORD* killer)
{
    if (g_pNetGame)
    {
        BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
        CVehiclePool* vehicles = *(CVehiclePool**)(pools + 0xc);
        CPlayerPool* players = *(CPlayerPool**)(pools + 8);
        if (m_pGamePed)
        {
            BYTE reason = *((BYTE*)m_pGamePed + 0x760);
            if (reason < 43 || reason == 50 || reason == 51)
            {
                if (*(void**)((BYTE*)m_pGamePed + 0x764))
                {
                    WORD id = players->Find(*(void**)((BYTE*)m_pGamePed + 0x764));
                    if (id != 0xffff)
                    {
                        *killer = id;
                        return reason;
                    }
                    if (vehicles->Find(*(void**)((BYTE*)m_pGamePed + 0x764)) != 0xffff)
                    {
                        BYTE* vehicle = *(BYTE**)((BYTE*)m_pGamePed + 0x764);
                        id = players->Find(*(void**)(vehicle + 0x460));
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
                if (*(void**)((BYTE*)m_pGamePed + 0x764) && vehicles->Find(*(void**)((BYTE*)m_pGamePed + 0x764)) != 0xffff)
                {
                    BYTE* vehicle = *(BYTE**)((BYTE*)m_pGamePed + 0x764);
                    WORD id = players->Find(*(void**)(vehicle + 0x460));
                    if (id != 0xffff)
                    {
                        *killer = id;
                        return reason;
                    }
                }
            }
            else if (reason == 54)
            {
                if (*(void**)((BYTE*)m_pGamePed + 0x764))
                {
                    if (vehicles->Find(*(void**)((BYTE*)m_pGamePed + 0x764)) != 0xffff)
                    {
                        BYTE* vehicle = *(BYTE**)((BYTE*)m_pGamePed + 0x764);
                        WORD id = players->Find(*(void**)(vehicle + 0x460));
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

// 0x000acbb0
BOOL CPed::EnablePassengerDrivebyMode()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || !(*(DWORD*)(ped + 0x46c) & 0x100) || !*(void**)(ped + 0x58c))
        return FALSE;
    DWORD weapon = GetCurrentWeapon() & 0xff;
    if (weapon == 46)
    {
        SetArmedWeapon(0, 0);
        return FALSE;
    }
    SetArmedWeapon(weapon, 0);
    Scripting::ProcessCommand(&g_pedBehaviorDrivebyCommand, m_nHandle, -1, -1, g_pedParachuteZero, g_pedParachuteZero, g_pedParachuteZero, g_pedDrivebyDistance, 8, 1, 20);
    return TRUE;
}

// 0x000acdf0
void CPed::SetWalkStyle(const char* name)
{
    if (m_pGamePed)
        Scripting::ProcessCommand(&g_pedBehaviorWalkStyleCommand, m_nHandle, name);
}

// 0x000ad0f0
BOOL CPed::OpenParachute()
{
    if (m_parachuteObject)
        return TRUE;
    CMatrix matrix;
    GetMatrix(&matrix);
    Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 3131, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_parachuteObject);
    if (!GamePoolObjectGetAt(m_parachuteObject))
    {
        m_parachuteObject = 0;
        return FALSE;
    }
    Scripting::ProcessCommand(&g_pedBehaviorAttachCommand, m_parachuteObject, m_nHandle, g_pedParachuteZero, g_pedParachuteZero, g_pedParachuteZero, g_pedParachuteZero,
                              g_pedParachuteZero, g_pedParachuteZero);
    Scripting::ProcessCommand(&g_pedBehaviorObjectFlagCommand, m_parachuteObject, 0);
    Scripting::ProcessCommand(&g_pedBehaviorObjectScalarCommand, m_parachuteObject, g_pedParachuteZero);
    Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, g_pedParachuteOpenObject, g_gameParachuteLibrary, g_pedParachuteOpeningSpeed, 0, 1);
    Scripting::ProcessCommand(&g_pedBehaviorObjectFlagCommand, m_parachuteObject, 1);
    Scripting::ProcessCommand(&g_pedBehaviorObjectScalarCommand, m_parachuteObject, g_pedParachuteOne);
    return TRUE;
}

// 0x000ad240
void CPed::ProcessParachuteEvent(const char* name)
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    DWORD weapon;
    Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
    if ((BYTE)weapon != 46)
        return;
    if (!strcmp(name, "PARA_OPEN"))
    {
        if (!OpenParachute())
            return;
        CMatrix matrix;
        GetMatrix(&matrix);
        if (!GameFindLocalPed())
            return;
        CMatrix* local = *(CMatrix**)((BYTE*)GameFindLocalPed() + 0x14);
        CVector position;
        position.x = (matrix.position.x - local->position.x) * g_objectMutationStep + local->position.x;
        position.y = (matrix.position.y - local->position.y) * g_objectMutationStep + local->position.y;
        position.z = (matrix.position.z - local->position.z) * g_objectMutationStep + local->position.z;
        Scripting::ProcessCommand(&g_pedBehaviorEffectCommand, position.x, position.y, position.z, 1039);
        return;
    }
    if (!strcmp(name, "PARA_DECEL"))
    {
        if (OpenParachute())
            Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, g_pedParachuteDecelObject, g_gameParachuteLibrary, 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_FLOAT"))
    {
        if (OpenParachute())
            Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, g_pedParachuteFloatObject, g_gameParachuteLibrary, 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_STEERR"))
    {
        if (OpenParachute())
            Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, g_pedParachuteSteerRightObject, g_gameParachuteLibrary, 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_STEERL"))
    {
        if (OpenParachute())
            Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, g_pedParachuteSteerLeftObject, g_gameParachuteLibrary, 1.0, 1, 1);
    }
    else if (!strcmp(name, "PARA_LAND_WATER"))
    {
        if (OpenParachute())
            Scripting::ProcessCommand(&g_pedBehaviorObjectAnimationCommand, m_parachuteObject, g_pedParachuteLandWaterObject, g_gameParachuteLibrary, 1.0, 0, 1);
    }
}

// 0x000afcb0
void CPed::ProcessDancing()
{
    if (!unknown2d2 || !m_pGamePed || !CEntity::DoesExist() || m_nPlayerNumber)
        return;
    KeyPad* keys = KeyStuff::GetInternalKeys();
    short vertical = (short)keys->keys2[1];
    short horizontal = (short)keys->keys2[0];
    if (!PerformingCustomAnimation())
    {
        DWORD style = *(DWORD*)unknown2d6;
        ApplyAnimation(g_pedDanceNames[style], g_pedDanceLibraries[style], 4.0f, 1, 0, 0, 0, 0);
    }
    int alternate = keys->keys1[16];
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
    if (move == *(int*)(unknown2d6 + 4))
        return;
    *(int*)(unknown2d6 + 4) = move;
    const char* animation = GetAnimationForDance(move);
    if (animation)
    {
        DWORD style = *(DWORD*)unknown2d6;
        ApplyAnimation(animation, g_pedDanceLibraries[style], 4.0f, 0, 0, 0, 0, 0);
    }
}

// 0x000afed0
void CPed::GiveStuff(int type)
{
    if (m_stuffObject)
        DropStuff();
    CMatrix matrix;
    GetMatrix(&matrix);
    if (type == 4)
    {
        Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 1485, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePoolObjectGetAt(m_stuffObject))
        {
            m_stuffObject = 0;
            return;
        }
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, g_pedParachuteZero, g_pedParachuteZero, g_pedParachuteZero, 6, 16, g_pedNullAnimation, g_pedNullAnimation, -1);
        m_stuffType = 4;
    }
    else if (type == 1)
    {
        Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 1543, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePoolObjectGetAt(m_stuffObject))
        {
            m_stuffObject = 0;
            return;
        }
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, g_pedStuffOffset1X, g_pedStuffOffset1Y, g_pedStuffOffset1Z, 6, 16, g_pedNullAnimation, g_pedNullAnimation, -1);
        m_stuffType = 1;
    }
    else if (type == 2)
    {
        Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 1486, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePoolObjectGetAt(m_stuffObject))
        {
            m_stuffObject = 0;
            return;
        }
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, g_pedStuffOffset1X, g_pedStuffOffset1Y, g_pedStuffOffset2Z, 6, 16, g_pedNullAnimation, g_pedNullAnimation, -1);
        m_stuffType = 2;
    }
    else if (type == 3)
    {
        Scripting::ProcessCommand(&g_pedBehaviorCreateObjectCommand, 1546, (double)matrix.position.x, (double)matrix.position.y, (double)matrix.position.z, &m_stuffObject);
        if (!GamePoolObjectGetAt(m_stuffObject))
        {
            m_stuffObject = 0;
            return;
        }
        Scripting::ProcessCommand(&g_pedDropStuff, m_nHandle, m_stuffObject, g_pedStuffOffset3X, g_pedStuffOffset3Y, g_pedStuffOffset3Z, 6, 16, g_pedNullAnimation, g_pedNullAnimation, -1);
        m_stuffType = 3;
    }
}

// Raw quaternion DWORDs from the native animation-frame tables.

// 0x000ae7b0
inline void* CPed::GetBoneQuaternion(int bone)
{
    // GTA SA virtual address: excluded vtable 0x00863c40.
    if (!m_pGamePed)
        return 0;
    if (*(DWORD*)m_pGamePed == 0x863c40)
        return 0;
    if (!*(void**)((BYTE*)m_pGamePed + 0x18))
        return 0;
    void* clump = *(void**)((BYTE*)m_pGamePed + 0x18);
    BYTE* hierarchy = 0;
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
    BYTE* animation = *(BYTE**)(hierarchy + 0x20);
    return (void*)((DWORD)animation + 0x4c + *(DWORD*)(animation + 0x24) * (DWORD)bone);
}

// 0x000ae8b0
void CPed::ApplySecondaryPose()
{
    for (int i = 0; i < 12; i++)
    {
        int bone = g_pedSecondaryPose[i].bone;
        // GTA SA virtual address: excluded vtable 0x00863c40.
        if (m_pGamePed && *(DWORD*)m_pGamePed != 0x863c40 && *(void**)((BYTE*)m_pGamePed + 0x18))
        {
            void* clump = *(void**)((BYTE*)m_pGamePed + 0x18);
            BYTE* hierarchy = 0;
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
            BYTE* animation = *(BYTE**)(hierarchy + 0x20);
            GameQuaternion* rotation = (GameQuaternion*)(animation + 0x4c + *(DWORD*)(animation + 0x24) * bone);
            if (rotation)
                *rotation = g_pedSecondaryPose[i].rotation;
        }
    }
    void* backend = m_pGamePed;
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

// 0x000b0360
void CPed::ApplyDancePose()
{
    for (int i = 0; i < 9; i++)
    {
        GameQuaternion* rotation = (GameQuaternion*)GetBoneQuaternion(g_pedDancePose[i].bone);
        if (rotation)
            *rotation = g_pedDancePose[i].rotation;
    }
    float factor;
    void* root = GetBoneQuaternion(0);
    if (!root)
        factor = 0.0f;
    else
    {
        CVector axis = {0, 0, 0};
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
    void* backend = m_pGamePed;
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

// 0x000b0e70
void CPed::ProcessAnimationPose()
{
    if (m_bDancing)
        ApplyDancePose();
    if (m_danceStyle)
        ApplySecondaryPose();
}

// 0x000b0180
void CPed::ProcessAccessories()
{
    bool bonesUpdated = false;
    for (int i = 0; i < 10; i++)
    {
        if (i < 0 || i >= 10 || m_accessoryOccupied[i] != 1)
            continue;
        CEntity* object = (CEntity*)m_accessoryObjects[i];
        if (!object || !object->m_pGameEntity)
            continue;
        if (DoesExist())
        {
            if (!bonesUpdated)
            {
                void* ped = m_pGamePed;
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
            DWORD* vtable = *(DWORD**)((CEntity*)m_accessoryObjects[i])->m_pGameEntity;
            void* backend = ((CEntity*)m_accessoryObjects[i])->m_pGameEntity;
            // clang-format off
            __asm {
                mov eax,vtable
                mov ecx,backend
                call dword ptr [eax+0ch]
            }
            // clang-format on
            CMatrix matrix;
            int bone = m_accessoryInfo[i].bone;
            void* gamePed = m_pGamePed;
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
            CVector position;
            GameTransformPoint(&position, &matrix, &m_accessoryInfo[i].offset);
            memcpy(&matrix.position, &position, sizeof(position));
            if (m_accessoryInfo[i].rotation.x != g_objectScaleLowerBound)
                GameRotateRwMatrixOnAxis(&matrix, 0, m_accessoryInfo[i].rotation.x);
            if (m_accessoryInfo[i].rotation.y != g_objectScaleLowerBound)
                GameRotateRwMatrixOnAxis(&matrix, 1, m_accessoryInfo[i].rotation.y);
            if (m_accessoryInfo[i].rotation.z != g_objectScaleLowerBound)
                GameRotateRwMatrixOnAxis(&matrix, 2, m_accessoryInfo[i].rotation.z);
            GameScaleRwMatrix(&matrix, &m_accessoryInfo[i].scale);
            ((CEntity*)m_accessoryObjects[i])->SetMatrix(matrix);
            ((CEntity*)m_accessoryObjects[i])->UpdateRwFrame();
            // clang-format off
            __asm {
                mov eax,vtable
                mov ecx,backend
                call dword ptr [eax+8]
            }
            // clang-format on
        }
        else
            ((CEntity*)m_accessoryObjects[i])->Teleport(0.0f, 0.0f, 0.0f);
    }
}

// 0x000ac8f0
BOOL CPed::HasTaskType268()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped && !(*(DWORD*)(ped + 0x46c) & 0x100))
    {
        void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0xc);
        if (task)
            return GameGetTaskType(task) == 0x10c;
    }
    return FALSE;
}

// 0x000ac1f0
int CPed::GetVehicleTransitionTaskState()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return 0;
    BYTE* tasks = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
    if (!tasks)
        return 0;
    void* task = *(void**)(tasks + 0x10);
    if (!task)
        return 0;
    DWORD type = GameGetTaskType(task);
    if (type == 700 || type == 712)
        return 2;
    if (type == 701 || type == 713)
        return 1;
    return 0;
}

// 0x000ac260
BOOL CPed::HasTaskType704()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return FALSE;
    BYTE* tasks = *(BYTE**)((BYTE*)m_pGamePed + 0x47c);
    if (!tasks)
        return FALSE;
    void* task = *(void**)(tasks + 0x10);
    if (task && GameGetTaskType(task) == 704)
        return TRUE;
    return FALSE;
}

// 0x000ac2b0
BOOL CPed::IsDucking()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return FALSE;
    return (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) >> 26) & 1;
}

// 0x000ac2e0
void CPed::ClearTasksIfOnFoot()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return;
    if (*(DWORD*)((BYTE*)m_pGamePed + 0x46c) & 0x100)
        return;
    if (IsDucking())
        return;
    void* tasks = *(void**)((BYTE*)m_pGamePed + 0x47c);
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
void CPed::ClearDuckingFlag()
{
    if (!GamePoolPedGetAt(m_nHandle) || !m_pGamePed)
        return;
    *(DWORD*)((BYTE*)m_pGamePed + 0x46c) &= 0xfbffffff;
}

// 0x000ac830
BOOL CPed::HasTaskType211()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || (*(DWORD*)(ped + 0x46c) & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0x10);
    return task ? GameGetTaskType(task) == 211 : FALSE;
}

// 0x000ac870
BOOL CPed::HasTaskType1016()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || (*(DWORD*)(ped + 0x46c) & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0x18);
    return task ? GameGetTaskType(task) == 1016 : FALSE;
}

// 0x000ac8b0
BOOL CPed::HasTaskType208()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || (*(DWORD*)(ped + 0x46c) & 0x100))
        return FALSE;
    // Native task-manager pointer is unchecked here.
    void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0x4);
    return task ? GameGetTaskType(task) == 208 : FALSE;
}

// 0x000aca20
BOOL CPed::HasAimTarget()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return FALSE;
    if (*(DWORD*)(ped + 0x500) || m_lastDanceMove)
        return TRUE;
    return FALSE;
}

// 0x000aca70
void CPed::SetSecondaryPoseState(DWORD state)
{
    m_danceStyle = state;
    if (state)
    {
        unknown2f7 = 1;
        unknown2f6 = 1;
        unknown2f8 = 1;
    }
    else
    {
        unknown2f7 = 0;
        unknown2f6 = 0;
        unknown2f8 = 0;
    }
}

// 0x000acab0
void CPed::ProcessSecondaryPoseWeapon()
{
    if (!m_danceStyle || !m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    DWORD weapon;
    Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
    if ((BYTE)weapon)
        SetArmedWeapon(0, 0);
}

// 0x000acb20
void CPed::SetDancePoseState(DWORD state)
{
    m_bDancing = state;
    unknown2f8 = state != 0;
}

// 0x000acb40
void CPed::ProcessDancePoseWeapon()
{
    if (!m_bDancing)
        return;
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x80))
        unknown2f8 = 0;
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    DWORD weapon;
    Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
    if ((BYTE)weapon)
        SetArmedWeapon(0, 0);
}

// 0x000acc50
BOOL CPed::HasTaskType1022()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return FALSE;
    void* task = *(void**)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10);
    if (task && GameGetTaskType(task) == 1022)
        return TRUE;
    return FALSE;
}

// 0x000acca0
void CPed::StopTaskType1022()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    void* task = *(void**)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10);
    if (!task || GameGetTaskType(task) != 1022)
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
    *(DWORD*)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10) = 0;
}

// 0x000ace20
void CPed::SetMoney(int amount)
{
    Scripting::ProcessCommand(&g_pedCommand03fe, m_nHandle, 0);
    Scripting::ProcessCommand(&g_pedCommand03fe, m_nHandle, amount);
}

// 0x000ad060
void CPed::CheckParachuteWeapon()
{
    if (!GamePoolPedGetAt(m_nHandle) || !DoesExist() || !m_parachuteObject)
        return;
    if ((BYTE)GetCurrentWeapon() == 46)
        return;
    Scripting::ProcessCommand(&g_pedDetachParachute, m_parachuteObject, g_pedParachuteZero, g_pedParachuteZero, g_pedParachuteZero, 0);
    Scripting::ProcessCommand(&g_pedDestroyParachute, m_parachuteObject);
    m_parachuteObject = 0;
}

#if defined(MATCHING)
// 0x000ad640
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) BOOL CPed::HasTaskType401()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [ecx + 0x2a4]
        test eax, eax
        je Lad659
        cmp dword ptr [eax], 0x863c40
        je Lad659
        mov ecx, dword ptr [eax + 0x18]
        test ecx, ecx
        jne Lad65c
    Lad659:
        xor eax, eax
        ret
    Lad65c:
        mov eax, dword ptr [eax + 0x47c]
        push esi
        mov esi, dword ptr [eax + 0x10]
        test esi, esi
        jne Lad66e
    Lad66a:
        xor eax, eax
        pop esi
        ret
    Lad66e:
        push esi
        call GameGetTaskType
        add esp, 4
        cmp eax, 0x191
        je Lad6c5
        push esi
        call GameGetTaskChild
        mov esi, eax
        add esp, 4
        test esi, esi
        je Lad66a
        _emit 0x8d
        _emit 0x49
        _emit 0x00 // lea ecx, [ecx]
    Lad690:
        push esi
        call GameGetTaskType
        add esp, 4
        cmp eax, 0x191
        je Lad6b1
        push esi
        call GameGetTaskChild
        mov esi, eax
        add esp, 4
        test esi, esi
        jne Lad690
        pop esi
        ret
    Lad6b1:
        test esi, esi
        je Lad66a
        push esi
        call GameGetTaskType
        add esp, 4
        cmp eax, 0x191
        jne Lad66a
    Lad6c5:
        mov eax, 1
        pop esi
        ret
    }
    // clang-format on
}
#else
// 0x000ad640
BOOL CPed::HasTaskType401()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    // GTA SA virtual address: excluded backend vtable.
    if (!ped || *(DWORD*)ped == 0x863c40)
        return FALSE;
    if (!*(void**)(ped + 0x18))
        return FALSE;
    void* task = *(void**)(*(BYTE**)(ped + 0x47c) + 0x10);
    if (!task)
        return FALSE;
    if (GameGetTaskType(task) == 401)
        return TRUE;
    task = GameGetTaskChild(task);
    while (task)
    {
        if (GameGetTaskType(task) == 401)
        {
            // Native checks the matching child again, retaining both calls.
            return task && GameGetTaskType(task) == 401;
        }
        task = GameGetTaskChild(task);
    }
    return FALSE;
}
#endif

// 0x000adcb0
DWORD CPed::GetBackendByte72D()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return (DWORD)ped;
    return ped[0x72d];
}

// 0x000ae0d0
DWORD CPed::CallBackend5E01C0(DWORD first, DWORD second)
{
    if (!m_pGamePed)
        return 0;
    if (*(DWORD*)m_pGamePed == 0x863c40)
        return 0;
    void* ped = m_pGamePed;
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
void CPed::ResetLocalControlWord()
{
    // GTA SA virtual address: local control word.
    *(WORD*)0xb7cedc = 0;
}

// 0x000ae160
void CPed::ApplyClumpAnimation(int mode, DWORD first, DWORD second, DWORD third)
{
    if (!m_pGamePed || *(DWORD*)m_pGamePed == 0x863c40 || !*(void**)((BYTE*)m_pGamePed + 0x18))
        return;
    void* clump = *(void**)((BYTE*)m_pGamePed + 0x18);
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

// 0x000ae5e0
int CPed::GetBoneCount()
{
    if (!m_pGamePed)
        return 0;
    if (*(DWORD*)m_pGamePed == 0x863c40)
        return 0;
    if (!*(void**)((BYTE*)m_pGamePed + 0x18))
        return 0;
    void* clump = *(void**)((BYTE*)m_pGamePed + 0x18);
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
CMatrix* CPed::GetBoneMatrices()
{
    if (!m_pGamePed)
        return 0;
    if (*(DWORD*)m_pGamePed == 0x863c40)
        return 0;
    if (!*(void**)((BYTE*)m_pGamePed + 0x18))
        return 0;
    void* clump = *(void**)((BYTE*)m_pGamePed + 0x18);
    // GTA SA virtual address: clump animation hierarchy lookup.
    DWORD function = 0x734a40;
    CMatrix* result;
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

#if defined(MATCHING)
// 0x000ae710
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CPed::SetBoneMatrixById(const CMatrix* matrix, int bone)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x18
        mov eax, dword ptr [ecx + 0x2a4]
        test eax, eax
        push esi
        push edi
        je Lae7a0
        cmp dword ptr [eax], 0x863c40
        je Lae7a0
        mov eax, dword ptr [eax + 0x18]
        test eax, eax
        je Lae7a0
        mov dword ptr [ebp - 0x14], eax
        cmp dword ptr [g_gameVersion], 1
        mov dword ptr [ebp - 0x10], 0
        mov dword ptr [ebp - 0xc], 0x734a40
        mov dword ptr [ebp - 8], 0x7c51a0
        je Lae759
        mov dword ptr [ebp - 8], 0x7c51e0
    Lae759:
        push dword ptr [ebp - 0x14]
        mov edx, dword ptr [ebp - 0xc]
        call edx
        pop edx
        mov dword ptr [ebp - 0x10], eax
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp - 0x10]
        mov edx, dword ptr [ebp - 8]
        call edx
        pop edx
        pop edx
        mov dword ptr [ebp - 0x18], eax
        mov eax, dword ptr [ebp - 0x10]
        mov edx, dword ptr [eax + 8]
        mov dword ptr [ebp - 4], edx
        mov eax, dword ptr [ebp - 0x18]
        mov edi, dword ptr [ebp - 4]
        mov esi, dword ptr [ebp + 8]
        shl eax, 6
        add edi, eax
        mov ecx, 0x10
        mov dword ptr [ebp - 4], edi
        rep movsd
        mov eax, dword ptr [ebp - 4]
        and dword ptr [eax + 0xc], 0xfffdfffc
    Lae7a0:
        pop edi
        pop esi
        mov esp, ebp
        pop ebp
        ret 8
    }
    // clang-format on
}
#else
// 0x000ae710
void CPed::SetBoneMatrixById(const CMatrix* matrix, int bone)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || *(DWORD*)ped == 0x863c40)
        return;
    void* clump = *(void**)(ped + 0x18);
    if (!clump)
        return;
    BYTE* hierarchy = 0;
    DWORD getter = 0x734a40;
    DWORD indexTarget = 0x7c51a0;
    if (g_gameVersion != 1)
        indexTarget = 0x7c51e0;
    DWORD index;
    BYTE* destination;
    // clang-format off
    __asm {
        push clump
        mov edx, getter
        call edx
        pop edx
        mov hierarchy, eax
        push bone
        push hierarchy
        mov edx, indexTarget
        call edx
        pop edx
        pop edx
        mov index, eax
        mov eax, hierarchy
        mov edx, [eax + 8]
        mov destination, edx
    }
    // clang-format on
    destination += index << 6;
    memcpy(destination, matrix, 64);
    // clear native rw matrix flags
    *(DWORD*)(destination + 0xc) &= 0xfffdfffc;
}
#endif

// 0x000ae850
void CPed::SetBoneMatrix(const CMatrix* matrix, int bone)
{
    void* ped = m_pGamePed;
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

// 0x000aee20
float CPed::GetRootPoseFactor()
{
    void* quaternion = GetBoneQuaternion(0);
    if (!quaternion)
        return 0.0f;
    CVector axis = {0, 0, 0};
    float angle = 0.0f;
    GameQueryRwQuaternionAngle(quaternion, &axis, &angle);
    // Native returns the subtraction in extended ST0, without a float spill.
    return 1.0f - axis.z;
}

// 0x000ae1f0
DWORD CPed::PackAnimationTask(const void* task)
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
DWORD CPed::PackQueuedAnimation()
{
    DWORD key = GameGetAnimationGroupKey(g_hookQueuedAnimationGroup, g_hookQueuedAnimationId);
    short index = (short)GameFindAnimationByKey(key);
    BYTE speed = (BYTE)(int)*(float*)&g_hookQueuedAnimationBlend;
    return (DWORD)(int)index | ((0xffff8000u | (DWORD)speed) << 16);
}

// 0x000ae2e0
void* CPed::FindAnimationTask()
{
    void* task = *(void**)(*(BYTE**)((BYTE*)m_pGamePed + 0x47c) + 0x10);
    if (!task)
        return 0;
    if (GameGetTaskType(task) == 401 || GameGetTaskType(task) == 934)
        return task;
    task = GameGetTaskChild(task);
    while (task)
    {
        if (GameGetTaskType(task) == 401 || GameGetTaskType(task) == 934)
        {
            // Native repeats the matching-child type tests before returning it.
            if (task && (GameGetTaskType(task) == 401 || GameGetTaskType(task) == 934))
                return task;
            return 0;
        }
        task = GameGetTaskChild(task);
    }
    return 0;
}

// 0x000ae390
DWORD CPed::GetPackedAnimation()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped)
        return 0;
    if (*(DWORD*)ped == 0x863c40)
        return 0;
    if (!*(void**)(ped + 0x18))
        return 0;
    void* task = FindAnimationTask();
    return task ? PackAnimationTask(task) : PackQueuedAnimation();
}

#if defined(MATCHING)
static const DWORD real_4f800000 = 0x4f800000;
static const char str_aad31e4fbe[] = "PARACHUTE";
// 0x000ae3d0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CPed::ApplyPackedAnimation(DWORD packed)
{
    // clang-format off
    __asm {
        sub esp, 0x4c
        mov eax, dword ptr [ecx + 0x2a4]
        test eax, eax
        mov dword ptr [esp + 4], ecx
        je Lae54f
        cmp dword ptr [eax], 0x863c40
        je Lae54f
        mov ecx, dword ptr [eax + 0x18]
        test ecx, ecx
        je Lae54f
        mov eax, dword ptr [esp + 0x50]
        mov edx, eax
        shr eax, 0x10
        push ebx
        push ebp
        mov ecx, eax
        and ecx, 0xff
        push esi
        xor ebp, ebp
        test ecx, ecx
        mov dword ptr [esp + 0x5c], ecx
        fild dword ptr [esp + 0x5c]
        push edi
        jge Lae425
        fadd dword ptr [real_4f800000]
    Lae425:
        shr eax, 8
        fstp dword ptr [esp + 0x18]
        mov bl, al
        shr eax, 1
        mov cl, al
        and cl, 1
        shr eax, 1
        mov byte ptr [esp + 0x13], cl
        mov cl, al
        and cl, 1
        shr eax, 1
        mov byte ptr [esp + 0x12], cl
        mov cl, al
        shr eax, 1
        and cl, 1
        and al, 3
        and bl, 1
        cmp al, 2
        mov byte ptr [esp + 0x60], cl
        jne Lae461
        mov ebp, 1
        jmp Lae470
    Lae461:
        cmp al, 1
        jne Lae46a
        or ebp, 0xffffffff
        jmp Lae470
    Lae46a:
        test al, al
        jne Lae470
        xor ebp, ebp
    Lae470:
        push edx
        call GameGetAnimationName
        mov esi, eax
        xor edx, edx
        xor eax, eax
        mov dword ptr [esp + 0x20], edx
        mov dword ptr [esp + 0x40], eax
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x28], edx
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x30], edx
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x54], eax
        add esp, 4
        test esi, esi
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x38], edx
        mov dword ptr [esp + 0x58], eax
        je Lae529
        push 0x3a
        push esi
        call strchr
        mov edi, eax
        add esp, 8
        test edi, edi
        je Lae529
        mov ecx, edi
        sub ecx, esi
        push ecx
        lea edx, [esp + 0x20]
        push esi
        push edx
        call strncpy
        lea eax, [edi + 1]
        lea edx, [esp + 0x48]
        add esp, 0xc
        sub edx, eax
    Lae4f0:
        mov cl, byte ptr [eax]
        mov byte ptr [edx + eax], cl
        inc eax
        test cl, cl
        jne Lae4f0
        movzx eax, byte ptr [esp + 0x60]
        movzx ecx, byte ptr [esp + 0x12]
        movzx edx, byte ptr [esp + 0x13]
        push ebp
        push eax
        push ecx
        mov ecx, dword ptr [esp + 0x24]
        push edx
        movzx eax, bl
        push eax
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea edx, [esp + 0x34]
        push edx
        lea eax, [esp + 0x58]
        push eax
        call CPed::ApplyAnimation
    Lae529:
        mov edi, offset str_aad31e4fbe
        lea esi, [esp + 0x1c]
        mov ecx, 0xa
        xor edx, edx
        repe cmpsb
        pop edi
        pop esi
        pop ebp
        pop ebx
        jne Lae54f
        mov ecx, dword ptr [esp + 4]
        lea eax, [esp + 0x2c]
        push eax
        call CPed::ProcessParachuteEvent
    Lae54f:
        add esp, 0x4c
        ret 4
    }
    // clang-format on
}
#else
// 0x000ae3d0
void CPed::ApplyPackedAnimation(DWORD packed)
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (!ped || *(DWORD*)ped == 0x863c40 || !*(void**)(ped + 0x18))
        return;
    int time = 0;
    DWORD bits = packed >> 16;
    float speed = (float)(bits & 0xff);
    bits >>= 8;
    BYTE loop = bits & 1;
    bits >>= 1;
    BYTE lockX = bits & 1;
    bits >>= 1;
    BYTE lockY = bits & 1;
    bits >>= 1;
    BYTE freeze = bits & 1;
    bits >>= 1;
    BYTE timeBits = bits & 3;
    if (timeBits == 2)
        time = 1;
    else if (timeBits == 1)
        time = -1;
    else if (timeBits == 0)
        time = 0;
    char* combined = GameGetAnimationName((short)packed);
    char library[32], name[32];
    memset(library, 0, sizeof(library));
    memset(name, 0, sizeof(name));
    if (combined)
    {
        char* separator = strchr(combined, ':');
        if (separator)
        {
            strncpy(library, combined, separator - combined);
            strcpy(name, separator + 1);
            ApplyAnimation(name, library, speed, loop, lockX, lockY, freeze, time);
        }
    }
    if (!strcmp(library, "PARACHUTE"))
        ProcessParachuteEvent(name);
}
#endif

// 0x000ae560
int CPed::GetBoneId(int bone)
{
    void* ped = m_pGamePed;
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
DWORD CPed::GetBoneHierarchyFlags()
{
    if (!m_pGamePed)
        return 0;
    if (*(DWORD*)m_pGamePed == 0x863c40)
        return 0;
    if (!*(void**)((BYTE*)m_pGamePed + 0x18))
        return 0;
    void* clump = *(void**)((BYTE*)m_pGamePed + 0x18);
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

// 0x000ae890
__forceinline void CPed::UpdateBoneMatrices()
{
    void* ped = m_pGamePed;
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

// 0x000adf30
const char* CPed::GetBackendShoppingName()
{
    if (!m_pGamePed)
        return 0;
    if (!GamePoolPedGetAt(m_nHandle))
        return 0;
    void* ped = m_pGamePed;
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
void CPed::SetBackendShoppingName(const char* name)
{
    if (!m_pGamePed)
        return;
    if (!GamePoolPedGetAt(m_nHandle))
        return;
    void* ped = m_pGamePed;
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

// 0x000aeae0
void CPed::GetAimOffsetMatrix(CMatrix* matrix)
{
    int bone = 2;
    void* ped = m_pGamePed;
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
    CameraAim* aim = AimStuff::GetInternalAim();
    // Native float constants at RVAs 0011b31c and 0011f384.
    matrix->position.x = aim->front.x * 0.04f + matrix->position.x;
    matrix->position.y = aim->front.y * 0.04f + matrix->position.y;
    matrix->position.z = matrix->position.z + 0.08f;
}

// 0x000af5c0
BOOL CPed::GetWeaponAimOffsets(BOOL alternate, CVector* position, CVector* weaponOffsetOut)
{
    int bone = 24;
    if (alternate)
        bone = 34;
    CVector* weaponOffset = (CVector*)GetCurrentWeaponInfo();
    weaponOffsetOut->x = weaponOffset->x;
    weaponOffsetOut->y = weaponOffset->y;
    weaponOffsetOut->z = weaponOffset->z;
    // GTA SA virtual addresses: excluded vtable 0x00863c40, callee 0x005e4280.
    if (m_pGamePed && *(DWORD*)m_pGamePed != 0x863c40)
    {
        void* ped = m_pGamePed;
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
    position->z = (weaponOffset->z + position->z) + g_pedSpawnLift;
    if (m_pGamePed && *(DWORD*)m_pGamePed != 0x863c40)
    {
        void* ped = m_pGamePed;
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

#if defined(MATCHING)
static const DWORD real_3e4ccccd = 0x3e4ccccd;
static const DWORD real_42480000 = 0x42480000;
// 0x000af490
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void* CPed::GetAimHit(CVector* position)
{
    // clang-format off
    __asm {
        sub esp, 0x9c
        push edi
        mov edi, ecx
        mov eax, dword ptr [edi + 0x2a4]
        test eax, eax
        mov dword ptr [esp + 4], 0
        je Laf4c6
        mov al, byte ptr [edi + 0x2b0]
        test al, al
        jne Laf4bc
        call AimStuff::GetCameraMode
        jmp Laf4c2
    Laf4bc:
        push eax
        call AimStuff::GetPlayerCameraMode
    Laf4c2:
        cmp al, 4
        je Laf4d2
    Laf4c6:
        xor eax, eax
        pop edi
        add esp, 0x9c
        ret 4
    Laf4d2:
        push esi
        lea eax, [esp + 0x64]
        push eax
        mov ecx, edi
        call CEntity::GetMatrix
        call AimStuff::GetInternalAim
        lea ecx, [esp + 0xc]
        push ecx
        push 8
        mov ecx, edi
        mov esi, eax
        call CPed::GetBonePosition
        fld dword ptr [esi]
        fmul dword ptr [real_3e4ccccd]
        push 1
        push 0
        push 1
        fadd dword ptr [esp + 0x18]
        push 0
        push 1
        fstp dword ptr [esp + 0x38]
        push 1
        fld dword ptr [esi + 4]
        push 1
        fmul dword ptr [real_3e4ccccd]
        push 1
        lea edx, [esp + 0x28]
        push edx
        fadd dword ptr [esp + 0x34]
        lea eax, [esp + 0x54]
        push eax
        fstp dword ptr [esp + 0x50]
        lea ecx, [esp + 0x40]
        fld dword ptr [esi + 8]
        push ecx
        fmul dword ptr [real_3e4ccccd]
        lea edx, [esp + 0x50]
        push edx
        fadd dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esi]
        fmul dword ptr [real_42480000]
        fadd dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esi + 4]
        fmul dword ptr [real_42480000]
        fadd dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esi + 8]
        fmul dword ptr [real_42480000]
        fadd dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x50]
        call GameProcessLineOfSightRaw
        mov eax, dword ptr [esp + 0x38]
        add esp, 0x30
        test eax, eax
        pop esi
        je Laf5a8
        mov ecx, dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x30]
        fstp dword ptr [ecx]
        mov dword ptr [ecx + 4], edx
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [ecx + 8], edx
    Laf5a8:
        pop edi
        add esp, 0x9c
        ret 4
    }
    // clang-format on
}
#else
// 0x000af490
void* CPed::GetAimHit(CVector* position)
{
    void* entity = 0;
    if (!m_pGamePed)
        return 0;
    if (GetCameraMode() != 4)
        return 0;
    CMatrix unused;
    GetMatrix(&unused);
    CameraAim* aim = AimStuff::GetInternalAim();
    CVector bone;
    GetBonePosition(8, &bone);
    CVector origin, target;
    // Native float constants at RVAs 0011bcc8 and 0011c664.
    origin.x = aim->front.x * 0.2f + bone.x;
    origin.y = aim->front.y * 0.2f + bone.y;
    origin.z = aim->front.z * 0.2f + bone.z;
    target.x = aim->front.x * 50.0f + bone.x;
    target.y = aim->front.y * 50.0f + bone.y;
    target.z = aim->front.z * 50.0f + bone.z;
    BYTE collision[52];
    GameProcessLineOfSightRaw(&origin, &target, collision, &entity, 1, 1, 1, 1, 0, 1, 0, 1);
    // Native ignores AL and tests the returned entity pointer instead.
    if (entity)
    {
        position->x = ((CVector*)collision)->x;
        position->y = ((CVector*)collision)->y;
        position->z = ((CVector*)collision)->z;
    }
    return entity;
}
#endif

// 0x000af870
void CPed::GetCameraAimRay(CVector* origin, CVector* target)
{
    CVector source = {0, 0, 0}, destination = {0, 0, 0};
    BYTE savedMode;
    WORD savedModeWord;
    if (m_nPlayerNumber)
    {
        savedMode = *g_aimInternalCameraMode;
        *g_aimInternalCameraMode = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
        savedModeWord = *g_hookCameraModeWord;
        *g_hookCameraModeWord = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
        if (*g_hookCameraModeWord == 4)
            *g_hookCameraModeWord = 0;
        AimStuff::UpdateCamera();
        AimStuff::ApplyPlayerCamera(m_nPlayerNumber);
        AimStuff::UpdateAim();
        AimStuff::ApplyPlayerAim(m_nPlayerNumber);
        AimStuff::UpdateLocalSkills();
        AimStuff::ApplyPlayerSkills(m_nPlayerNumber);
    }
    GetCameraMode();
    CVector* weaponOffset = (CVector*)GetCurrentWeaponInfo();
    if (*g_aimInternalCameraMode == 55)
    {
        CMatrix matrix;
        GetBoneMatrixById(&matrix, *(int*)(*(BYTE**)((BYTE*)m_pGamePed + 0x4a0) + 0x14));
        GameTransformRwPoint(origin, weaponOffset, &matrix);
    }
    else
    {
        if (m_pGamePed && *(DWORD*)m_pGamePed != 0x863c40)
        {
            void* ped = m_pGamePed;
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
        origin->z = (weaponOffset->z + origin->z) + g_pedSpawnLift;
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
        *g_aimInternalCameraMode = savedMode;
        *g_hookCameraModeWord = savedModeWord;
        AimStuff::ApplyLocalSkills();
        AimStuff::ApplyLocalCamera();
        AimStuff::ApplyLocalAim();
    }
}

// 0x000b0ce0
void* CPed::GetCameraAimHit(CVector* position)
{
    void* entity = 0;
    if (!m_pGamePed)
        return 0;
    BYTE mode = GetCameraMode();
    if (mode != 53 && mode != 55 && mode != 65)
        return 0;
    CVector origin, target;
    GetCameraAimRay(&origin, &target);
    BYTE collision[52];
    GameProcessLineOfSightRaw(&origin, &target, collision, &entity, 0, 1, 1, 1, 0, 0, 0, 0);
    if (entity)
    {
        position->x = ((CVector*)collision)->x;
        position->y = ((CVector*)collision)->y;
        position->z = ((CVector*)collision)->z;
    }
    return entity;
}

#if defined(MATCHING)
// 0x000af670
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) BOOL CPed::FireWeapon()
{
    // clang-format off
    __asm {
        sub esp, 0x20
        push esi
        mov esi, ecx
        xor eax, eax
        mov al, byte ptr [esi + 0x2b0]
        test al, al
        push edi
        je Laf70e
        mov ecx, dword ptr [g_aimInternalCameraMode]
        mov dl, byte ptr [ecx]
        push eax
        mov byte ptr [esp + 0xf], dl
        call AimStuff::GetPlayerCameraMode
        mov ecx, dword ptr [g_aimInternalCameraMode]
        mov byte ptr [ecx], al
        mov edx, dword ptr [g_hookCameraModeWord]
        mov di, word ptr [edx]
        xor eax, eax
        mov al, byte ptr [esi + 0x2b0]
        push eax
        call AimStuff::GetPlayerCameraMode
        mov edx, dword ptr [g_hookCameraModeWord]
        movzx cx, al
        mov word ptr [edx], cx
        mov eax, dword ptr [g_hookCameraModeWord]
        cmp word ptr [eax], 4
        jne Laf6d5
        mov word ptr [eax], 0
    Laf6d5:
        call AimStuff::UpdateCamera
        xor eax, eax
        mov al, byte ptr [esi + 0x2b0]
        push eax
        call AimStuff::ApplyPlayerCamera
        call AimStuff::UpdateAim
        movzx ecx, byte ptr [esi + 0x2b0]
        push ecx
        call AimStuff::ApplyPlayerAim
        call AimStuff::UpdateLocalSkills
        movzx edx, byte ptr [esi + 0x2b0]
        push edx
        call AimStuff::ApplyPlayerSkills
        jmp Laf712
    Laf70e:
        mov edi, dword ptr [esp + 0xc]
    Laf712:
        mov dword ptr [g_pedFiringContext], esi
        mov eax, dword ptr [esi + 0x329]
        test eax, eax
        je Laf72a
        lea eax, [esi + 0x2fd]
        jmp Laf72c
    Laf72a:
        xor eax, eax
    Laf72c:
        mov dword ptr [g_pedFiringData], eax
        mov eax, dword ptr [esi + 0x2a4]
        test eax, eax
        mov dword ptr [esp + 0x1c], 0
        mov dword ptr [esp + 0x20], 0
        mov dword ptr [esp + 0x24], 0
        mov dword ptr [esp + 0x10], 0
        mov dword ptr [esp + 0x14], 0
        mov dword ptr [esp + 0x18], 0
        je Laf7c7
        mov eax, dword ptr [esi + 0x44]
        push eax
        call GamePoolPedGetAt
        test eax, eax
        je Laf7c7
        mov edx, dword ptr [esi + 0x44]
        lea ecx, [esp + 0xc]
        push ecx
        push edx
        push offset g_pedGetCurrentWeaponCommand
        call Scripting::ProcessCommand
        mov al, byte ptr [esp + 0x18]
        add esp, 0xc
        cmp al, 0x22
        jne Laf7c7
        mov ecx, dword ptr [esi + 0x2a4]
        test ecx, ecx
        je Laf7bc
        mov eax, ecx
        movzx edx, byte ptr [eax + 0x718]
        imul edx, edx, 0x1c
        lea eax, [edx + eax + 0x5a0]
        push ecx
        push eax
        call GameWeaponFireSniper
        jmp Laf816
    Laf7bc:
        xor eax, eax
        push ecx
        push eax
        call GameWeaponFireSniper
        jmp Laf816
    Laf7c7:
        lea eax, [esp + 0x10]
        push eax
        lea ecx, [esp + 0x20]
        push ecx
        push 0
        mov ecx, esi
        call CPed::GetWeaponAimOffsets
        mov ecx, dword ptr [esi + 0x2a4]
        test ecx, ecx
        je Laf7f9
        mov eax, ecx
        movzx edx, byte ptr [eax + 0x718]
        imul edx, edx, 0x1c
        lea eax, [edx + eax + 0x5a0]
        jmp Laf7fb
    Laf7f9:
        xor eax, eax
    Laf7fb:
        push 1
        push 0
        push 0
        push 0
        push 0
        lea edx, [esp + 0x24]
        push edx
        lea edx, [esp + 0x34]
        push edx
        push ecx
        push eax
        call GameWeaponFireInstantHit
    Laf816:
        mov dword ptr [g_pedFiringContext], 0
        mov dword ptr [g_pedFiringData], 0
        mov al, byte ptr [esi + 0x2b0]
        test al, al
        je Laf857
        mov eax, dword ptr [g_aimInternalCameraMode]
        mov cl, byte ptr [esp + 0xb]
        mov byte ptr [eax], cl
        mov edx, dword ptr [g_hookCameraModeWord]
        mov word ptr [edx], di
        call AimStuff::ApplyLocalCamera
        call AimStuff::ApplyLocalAim
        call AimStuff::ApplyLocalSkills
    Laf857:
        pop edi
        mov eax, 1
        pop esi
        add esp, 0x20
        ret
    }
    // clang-format on
}
#else
// 0x000af670
BOOL CPed::FireWeapon()
{
    BYTE savedMode;
    WORD savedModeWord;
    if (m_nPlayerNumber)
    {
        savedMode = *g_aimInternalCameraMode;
        *g_aimInternalCameraMode = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
        savedModeWord = *g_hookCameraModeWord;
        *g_hookCameraModeWord = AimStuff::GetPlayerCameraMode(m_nPlayerNumber);
        if (*g_hookCameraModeWord == 4)
            *g_hookCameraModeWord = 0;
        AimStuff::UpdateCamera();
        AimStuff::ApplyPlayerCamera(m_nPlayerNumber);
        AimStuff::UpdateAim();
        AimStuff::ApplyPlayerAim(m_nPlayerNumber);
        AimStuff::UpdateLocalSkills();
        AimStuff::ApplyPlayerSkills(m_nPlayerNumber);
    }
    g_pedFiringContext = this;
    g_pedFiringData = m_bHasBulletData ? &m_bulletData : 0;
    CVector origin = {0, 0, 0}, muzzle = {0, 0, 0};
    DWORD weapon;
    bool sniper = false;
    if (m_pGamePed && GamePoolPedGetAt(m_nHandle))
    {
        Scripting::ProcessCommand(&g_pedGetCurrentWeaponCommand, m_nHandle, &weapon);
        sniper = (BYTE)weapon == 34;
    }
    if (sniper)
        GameWeaponFireSniper(GetCurrentWeaponSlot(), m_pGamePed);
    else
    {
        GetWeaponAimOffsets(0, &origin, &muzzle);
        GameWeaponFireInstantHit(GetCurrentWeaponSlot(), m_pGamePed, &origin, &muzzle, 0, 0, 0, 0, 1);
    }
    g_pedFiringContext = 0;
    g_pedFiringData = 0;
    if (m_nPlayerNumber)
    {
        *g_aimInternalCameraMode = savedMode;
        *g_hookCameraModeWord = savedModeWord;
        AimStuff::ApplyLocalCamera();
        AimStuff::ApplyLocalAim();
        AimStuff::ApplyLocalSkills();
    }
    return TRUE;
}
#endif

// 0x000aeb90
void CPed::DrawBoneIds()
{
    int bone = 0;
    if (!g_deviceLabel)
        return;
    g_deviceLabel->Begin();
    CMatrix matrix;
    for (; bone != 64; bone++)
    {
        GetBoneMatrixById(&matrix, bone);
        CVector position;
        memcpy(&position, &matrix.position, 12);
        char text[256];
        sprintf(text, g_pedBoneIdFormat, bone);
        g_deviceLabel->Draw(&position, text, 0xffffffff, 1, 0);
    }
    g_deviceLabel->End();
}

// 0x000aec20
void CPed::DrawMappedBoneIds()
{
    int i = 1;
    if (!g_deviceLabel)
        return;
    g_deviceLabel->Begin();
    CMatrix matrix;
    for (; i <= 18; i++)
    {
        int bone = i;
        void* ped = m_pGamePed;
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
        CVector position;
        memcpy(&position, &matrix.position, 12);
        char text[256];
        sprintf(text, g_pedBoneIdFormat, i);
        g_deviceLabel->Draw(&position, text, 0xffffffff, 1, 0);
    }
    g_deviceLabel->End();
}

#if defined(MATCHING)
// 0x000aecf0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CPed::DrawAnimationFrameIds()
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x168
        mov eax, dword ptr [g_deviceLabel]
        push esi
        xor esi, esi
        test eax, eax
        mov dword ptr [ebp - 0x18], ecx
        je Laede2
        lea eax, [ebp - 0x68]
        push eax
        call CEntity::GetMatrix
        mov ecx, dword ptr [g_deviceLabel]
        call CLabel::Begin
    Laed20:
        mov ecx, dword ptr [ebp - 0x18]
        mov eax, dword ptr [ecx + 0x2a4]
        test eax, eax
        je Laedcd
        cmp dword ptr [eax], 0x863c40
        je Laedcd
        mov eax, dword ptr [eax + 0x18]
        test eax, eax
        je Laedcd
        mov dword ptr [ebp - 8], eax
        mov dword ptr [ebp - 4], 0
        mov dword ptr [ebp - 0x1c], 0x734a40
        push dword ptr [ebp - 8]
        mov edx, dword ptr [ebp - 0x1c]
        call edx
        pop edx
        mov dword ptr [ebp - 4], eax
        mov edx, dword ptr [ebp - 4]
        mov eax, dword ptr [edx + 0x20]
        mov ecx, dword ptr [eax + 0x24]
        imul ecx, esi
        lea eax, [ecx + eax + 0x4c]
        test eax, eax
        je Laedcd
        add eax, 0x10
        push eax
        lea edx, [ebp - 0x68]
        push edx
        lea eax, [ebp - 0x14]
        push eax
        call GameTransformPoint
        mov ecx, dword ptr [ebp - 0x14]
        mov edx, dword ptr [ebp - 0x10]
        mov eax, dword ptr [ebp - 0xc]
        push esi
        mov dword ptr [ebp - 0x28], ecx
        lea ecx, [ebp - 0x168]
        push offset g_pedBoneIdFormat
        push ecx
        mov dword ptr [ebp - 0x24], edx
        mov dword ptr [ebp - 0x20], eax
        call sprintf
        mov ecx, dword ptr [g_deviceLabel]
        add esp, 0x18
        push 0
        push 1
        push -1
        lea edx, [ebp - 0x168]
        push edx
        lea eax, [ebp - 0x28]
        push eax
        call CLabel::Draw
    Laedcd:
        inc esi
        cmp esi, 0x1e
        jne Laed20
        mov ecx, dword ptr [g_deviceLabel]
        call CLabel::End
    Laede2:
        pop esi
        mov esp, ebp
        pop ebp
        ret
    }
    // clang-format on
}
#else
// 0x000aecf0
void CPed::DrawAnimationFrameIds()
{
    int bone = 0;
    if (!g_deviceLabel)
        return;
    CMatrix matrix;
    GetMatrix(&matrix);
    g_deviceLabel->Begin();
    for (; bone != 30; bone++)
    {
        if (!m_pGamePed || *(DWORD*)m_pGamePed == 0x863c40 || !*(void**)((BYTE*)m_pGamePed + 0x18))
            continue;
        void* clump = *(void**)((BYTE*)m_pGamePed + 0x18);
        BYTE* hierarchy = 0;
        // GTA SA virtual address: clump animation hierarchy lookup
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
        BYTE* animation = *(BYTE**)(hierarchy + 0x20);
        BYTE* frame = animation + 0x4c + *(DWORD*)(animation + 0x24) * bone;
        if (!frame)
            continue;
        CVector position;
        GameTransformPoint(&position, &matrix, (CVector*)(frame + 0x10));
        CVector labelPosition = position;
        char text[256];
        sprintf(text, g_pedBoneIdFormat, bone);
        g_deviceLabel->Draw(&labelPosition, text, 0xffffffff, 1, 0);
    }
    g_deviceLabel->End();
}
#endif

// 0x000aedf0
void CPed::UpdateAndDrawBoneIds()
{
    UpdateBoneMatrices();
    DrawBoneIds();
}

// 0x000b0d90
void CPed::ProcessAimMarker()
{
    CVector position;
    if (GetAimHit(&position))
    {
        if (!unknown2f9)
        {
            CVector rotation = {0, 0, 0};
            srand((unsigned)time(0));
            CObject* object = g_pGame->NewObject(19282, 0, 0, 0, rotation, 200.0f, 0, 0);
            unknown2f9 = (DWORD)object;
            object->SetCollisionFlag(0);
            ((CEntity*)unknown2f9)->Add();
        }
        ((CEntity*)unknown2f9)->Teleport(position.x, position.y, position.z);
    }
    else if (unknown2f9)
    {
        delete (CObject*)unknown2f9;
        unknown2f9 = 0;
    }
}

// 0x000afb10
void CPed::ClearAimTarget()
{
    if (!m_pGamePed)
        return;
    if (!*(DWORD*)((BYTE*)m_pGamePed + 0x500) && !m_lastDanceMove)
        return;
    m_lastDanceMove = 0;
    void* ped = m_pGamePed;
    // clang-format off
    // GTA SA virtual address: native thiscall backend, no arguments.
    __asm {
        mov ecx,ped
        mov eax,5e6010h
        call eax
    }
    // clang-format on
}

// 0x000ade70
void CPed::ProcessVehicleHorn()
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    KeyPad* keys;
    BYTE player = m_nPlayerNumber;
    if (!player)
        keys = KeyStuff::GetInternalKeys();
    else
        keys = KeyStuff::GetPlayerKeys(player);
    BYTE* ped = (BYTE*)m_pGamePed;
    BYTE* vehicle = *(BYTE**)(ped + 0x58c);
    if (vehicle && (*(DWORD*)(ped + 0x46c) & 0x100) && *(void**)(vehicle + 0x460) == ped)
        *(BYTE*)(vehicle + 0x514) = *(WORD*)((BYTE*)keys + 0x24) != 0;
}

// 0x000ae050
void CPed::SetWeaponSkill(int skill, WORD value)
{
    BYTE player = m_nPlayerNumber;
    if (!player)
        return AimStuff::SetLocalSkill(skill, value);
    AimStuff::SetPlayerSkill(player, skill, value);
}

// 0x000ae130
void CPed::UpdateClumpAnimations(float timeStep, DWORD onScreen)
{
    if (!m_pGamePed)
        return;
    void* clump = GetRwObject();
    if (clump)
        GameRwUpdateClumpAnimations(clump, timeStep, onScreen);
}

// 0x000ae1d0
BYTE* CPed::GetControlFlags()
{
    return m_nPlayerNumber ? GameGetPlayerControlFlags(m_nPlayerNumber) : 0;
}

// 0x000ae960
float CPed::GetArmBoneDistance()
{
    CMatrix first, second;
    memset(&first, 0, 64);
    memset(&second, 0, 64);
    {
        int bone = 5;
        void* ped = m_pGamePed;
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
        void* ped = m_pGamePed;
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
    return GameDistanceBetweenPoints(first.position.x, first.position.y, first.position.z, second.position.x, second.position.y, second.position.z);
}

// 0x000aee80
void CPed::SetBulletData(PedBulletData* data)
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
    if (!m_nPlayerNumber && g_pNetGame)
    {
        CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
        if (players)
            players->GetLocalPlayer()->SendBullet(data);
    }
}

// 0x000af390
void CPed::GiveWeapon(int weapon, int ammo)
{
    if (!m_pGamePed || !GamePoolPedGetAt(m_nHandle))
        return;
    int model = GameGetWeaponModel(weapon);
    if (model == -1)
        return;
    if (!g_pGame->IsModelAvailable(model))
    {
        g_pGame->RequestModel(model, 2);
        g_pGame->LoadRequestedModels();
        while (!g_pGame->IsModelAvailable(model))
            Sleep(1);
    }
    *g_clientCrashPedContext = m_nPlayerNumber;
    AimStuff::UpdateLocalSkills();
    AimStuff::ApplyPlayerSkills(m_nPlayerNumber);
    void* ped = m_pGamePed;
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
    AimStuff::ApplyLocalSkills();
    SetArmedWeapon(weapon, 0);
    *g_clientCrashPedContext = 0;
}

// 0x000afa60
void CPed::EnableGoggles()
{
    if (m_pGamePed && (*(DWORD*)((BYTE*)m_pGamePed + 0x500) || m_lastDanceMove))
        return;
    if (!GetWeaponSlot(44) && !GetWeaponSlot(45))
        GiveWeapon(44, 1);
    CTaskUseGoggles* task = new CTaskUseGoggles;
    // The native allocation/constructor path does not handle a null result here.
    task->ApplyToPed(this);
    m_lastDanceMove = 1;
}

// 0x000b3fd0
BYTE* __stdcall GameGetPlayerControlFlags(BYTE player)
{
    return player < 210 ? g_gamePlayerControllerState[player] : 0;
}

// 0x000b3a20
int __stdcall GameGetWeaponModel(int weapon)
{
    switch (weapon)
    {
        case 1:
            return 331;
        case 2:
            return 333;
        case 3:
            return 334;
        case 4:
            return 335;
        case 5:
            return 336;
        case 6:
            return 337;
        case 7:
            return 338;
        case 8:
            return 339;
        case 9:
            return 341;
        case 10:
            return 321;
        case 11:
            return 322;
        case 12:
            return 323;
        case 13:
            return 324;
        case 14:
            return 325;
        case 15:
            return 326;
        case 16:
            return 342;
        case 17:
            return 343;
        case 18:
            return 344;
        case 22:
            return 346;
        case 23:
            return 347;
        case 24:
            return 348;
        case 25:
            return 349;
        case 26:
            return 350;
        case 27:
            return 351;
        case 28:
            return 352;
        case 29:
            return 353;
        case 30:
            return 355;
        case 31:
            return 356;
        case 32:
            return 372;
        case 33:
            return 357;
        case 34:
            return 358;
        case 35:
            return 359;
        case 36:
            return 360;
        case 37:
            return 361;
        case 38:
            return 362;
        case 39:
            return 363;
        case 40:
            return 364;
        case 41:
            return 365;
        case 42:
            return 366;
        case 43:
            return 367;
        case 44:
            return 368;
        case 45:
            return 369;
        case 46:
            return 371;
        default:
            return -1;
    }
}

// 0x000acd70
WORD CPed::GetCurrentWeaponTotalAmmo()
{
    BYTE* ped = (BYTE*)m_pGamePed;
    if (ped)
    {
        DWORD slot = (DWORD)ped + 0x5a0 + (DWORD)ped[0x718] * 28;
        if (slot)
        {
            DWORD weapon = *(DWORD*)slot;
            if (weapon > 15 && weapon != 46)
                return *(WORD*)(slot + 0xc);
        }
        return 0xffff;
    }
    return 0;
}

// 0x000b0ef0
void CPed::ProcessCameraAimMarker()
{
    CVector position;
    if (GetCameraAimHit(&position))
    {
        if (!unknown2f9)
        {
            CVector rotation = {0, 0, 0};
            srand((unsigned)time(0));
            CObject* object = g_pGame->NewObject(3065, 0, 0, 0, rotation, 200.0f, 0, 0);
            unknown2f9 = (DWORD)object;
            object->SetCollisionFlag(0);
            ((CEntity*)unknown2f9)->Add();
        }
        ((CEntity*)unknown2f9)->Teleport(position.x, position.y, position.z);
    }
    else if (unknown2f9)
    {
        delete (CObject*)unknown2f9;
        unknown2f9 = 0;
    }
}

// 0x000b3f00
void GameInitializePlayerPedTables()
{
    memset(g_gamePlayerPeds, 0, sizeof(g_gamePlayerPeds));
    memset(g_gamePlayerControllerState, 0, sizeof(g_gamePlayerControllerState));
}

// Native byte index is unchecked;210..255 reaches the adjacent controller state.
// 0x000b3f50
void* __stdcall GameGetPlayerPedUnchecked(BYTE player)
{
    return g_gamePlayerPeds[player];
}

// 0x000b3f90
void __stdcall GameSetPlayerControllerWords(BYTE player, DWORD first, DWORD second, DWORD third, DWORD fourth)
{
    if (player < 210)
    {
        *(DWORD*)&g_gamePlayerControllerState[player][0] = first;
        *(DWORD*)&g_gamePlayerControllerState[player][4] = second;
        *(DWORD*)&g_gamePlayerControllerState[player][8] = third;
        *(DWORD*)&g_gamePlayerControllerState[player][12] = fourth;
    }
}

// 0x000b3ff0
BYTE __stdcall GameFindPlayerIndexByClump(void* clump)
{
    BYTE player = 0;
    do
    {
        void* ped = g_gamePlayerPeds[player];
        if (ped)
        {
            void* object = *(void**)((BYTE*)ped + 0x18);
            if (object && object == clump)
                return player;
        }
        ++player;
    }
    while (player != 210);
    return 0;
}

// Native byte index is unchecked, unlike the existing bounded flags getter.
// 0x000b40b0
DWORD __stdcall GameGetPlayerFlagsUnchecked(BYTE player)
{
    return g_gamePlayerFlags[player];
}

// 0x000ab670
PedBulletData* CPed::GetBulletData()
{
    return m_bHasBulletData ? &m_bulletData : 0;
}
