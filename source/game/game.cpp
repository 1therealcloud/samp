#include "main.h"
#include "game/game.h"

#include "game/aimstuff.h"
#include "game/animation.h"
#include "game/custommodels.h"
#include "game/entity.h"
#include "game/hooks.h"
#include "game/keystuff.h"
#include "game/modelfile.h"
#include "game/object.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/scripting.h"
#include "game/util.h"
#include "game/vehicle.h"

#include <GetTime.h>

#include <process.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// 0x0018e1d8
BOOL g_gameUsedPlayerSlots[210];

// 0x002ac9d0
IDirect3DDevice9* g_gameD3DDevice;
// 0x002ac9b8
int g_gameVersion;
// 0x0018e1c8
DWORD g_gameMouseDummy;
// 0x00151918
BYTE g_gameKeyCall[5] = {0xe8, 0x46, 0xf3, 0xfe, 0xff};
// 0x00151920
BYTE g_gameMouseCallEU[5] = {0xe8, 0x04, 0x7b, 0x20, 0x00};
// 0x00151928
BYTE g_gameMouseCallUS[5] = {0xe8, 0xb4, 0x7a, 0x20, 0x00};

// 0x0018e1cc
char* g_gameTextBuffer;
// 0x002a9270
DWORD g_gamePhysicalMegabytes;
// 0x002a9274
DWORD g_gameStreamingBytes;
// 0x0011ee84
const char g_gameStartupTitle[6] = "title";
// 0x0018f388
char g_gameFrameNodeError[256];
// 0x0018f6b4
bool g_gameCustomStreamRead;
// 0x0018f6b8
void* g_gameStreamBuffer;
// 0x001c0444
void* g_gameCustomModelInfo[32768];
// 0x001e0444
DWORD g_gameUseCustomModelInfo;
// 0x00152ae0
void** g_gameModelInfoTable = g_gameCustomModelInfo;
// 0x001a0448
DWORD g_gameCustomModelPrefix[32767];
// 0x0011e664
const Scripting::OpcodeInfo g_gameRequestModelCommand = {0x247, "i"};
// 0x0011e678
const Scripting::OpcodeInfo g_gameLoadModelsCommand = {0x38b, ""};
// 0x0011e6a0
const Scripting::OpcodeInfo g_gameModelAvailableCommand = {0x248, "i"};
// 0x0011e618
const char g_gameModelTimeoutWarning[41] = "Warning: Model %u wouldn't load in time!";
// 0x0011e68c
const Scripting::OpcodeInfo g_gameSetWorldTime = {0xc0, "ii"};
// 0x0011e410
const Scripting::OpcodeInfo g_cameraFade = {0x16a, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e424
const Scripting::OpcodeInfo g_cameraRestoreJumpcut = {0x373, {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e438
const Scripting::OpcodeInfo g_cameraPointAt = {0x160, {0x66, 0x66, 0x66, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e44c
const Scripting::OpcodeInfo g_cameraRestore = {0x2eb, {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e460
const Scripting::OpcodeInfo g_cameraSet = {0x15f, {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e474
const Scripting::OpcodeInfo g_cameraStop = {0x925, {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e488
const Scripting::OpcodeInfo g_cameraMove = {0x936, {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e49c
const Scripting::OpcodeInfo g_cameraTrack = {0x920, {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e4b0
const Scripting::OpcodeInfo g_cameraPersistTrack = {0x92f, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e4c4
const Scripting::OpcodeInfo g_cameraPersistPosition = {0x930, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eaf0
const Scripting::OpcodeInfo g_audioPlay = {0x18c, {0x66, 0x66, 0x66, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb04
const Scripting::OpcodeInfo g_audioLoad = {0x3cf, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb40
const Scripting::OpcodeInfo g_audioUnload = {0x40d, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb54
const Scripting::OpcodeInfo g_audioSetPosition = {0x3d7, {0x69, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb18
const Scripting::OpcodeInfo g_audioIsLoaded = {0x3d0, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb2c
const Scripting::OpcodeInfo g_audioStart = {0x3d1, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f7a4
const Scripting::OpcodeInfo g_vehicleChangeInteriorCommand = {0x840, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f678
const Scripting::OpcodeInfo g_vehicleIsSunkCommand = {0x2bf, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f7b8
const Scripting::OpcodeInfo g_vehicleAttachTrailerCommand = {0x893, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f7cc
const Scripting::OpcodeInfo g_vehicleDetachTrailerCommand = {0x7ac, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f77c
const Scripting::OpcodeInfo g_vehicleRemoveComponentCommand = {0x6e8, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f72c
const Scripting::OpcodeInfo g_vehiclePaintjobCommand = {0x6ed, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f614
const Scripting::OpcodeInfo g_vehicleRotationCommand = {0x175, {0x69, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6a0
const Scripting::OpcodeInfo g_vehicleProofsCommand = {0x2ac, {0x69, 0x69, 0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f790
const Scripting::OpcodeInfo g_vehicleDamageableCommand = {0x53f, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6b4
const Scripting::OpcodeInfo g_vehicleWarpPedCommand = {0x362, {0x69, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f740
const Scripting::OpcodeInfo g_vehicleAddComponentCommand = {0x6e7, {0x69, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f754
const Scripting::OpcodeInfo g_vehicleComponentLoadedCommand = {0x6ea, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f768
const Scripting::OpcodeInfo g_vehicleRequestComponentCommand = {0x6e9, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f628
const Scripting::OpcodeInfo g_vehicleCreateMarkerCommand = {0x161, {0x69, 0x69, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f63c
const Scripting::OpcodeInfo g_vehicleDestroyMarkerCommand = {0x164, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f650
const Scripting::OpcodeInfo g_vehicleMarkerColorCommand = {0x165, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f664
const Scripting::OpcodeInfo g_vehicleMarkerModeCommand = {0x168, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f600
const Scripting::OpcodeInfo g_vehicleDestroyCommand = {0xa6, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6dc
const Scripting::OpcodeInfo g_vehicleDestroyTrainCommand = {0x7bd, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f5ec
const Scripting::OpcodeInfo g_vehicleCreateCommand = {0xa5, {0x69, 0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6f0
const Scripting::OpcodeInfo g_vehicleGasTankExplosionCommand = {0x9c4, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f718
const Scripting::OpcodeInfo g_vehicleHydraulicsCommand = {0x7ff, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6c8
const Scripting::OpcodeInfo g_vehicleCreateTrainCommand = {0x6d8, {0x69, 0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e790
const Scripting::OpcodeInfo g_gameDisableTrainTrafficCommand = {0x6d7, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e7e0
const Scripting::OpcodeInfo g_gameRequestAnimationCommand = {0x4ed, {0x73, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e7f4
const Scripting::OpcodeInfo g_gameIsAnimationLoadedCommand = {0x4ee, {0x73, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e6b4
const Scripting::OpcodeInfo g_gameDeleteMarkerCommand = {0x164, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e740
const Scripting::OpcodeInfo g_gameIncreaseMoneyCommand = {0x109, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e86c
const Scripting::OpcodeInfo g_gameZoneDisplayCommand = {0x9ba, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e754
const Scripting::OpcodeInfo g_gameFindGroundZCommand = {0x2ce, {0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e7cc
const Scripting::OpcodeInfo g_gameRefreshRendererCommand = {0x4e4, {0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e77c
const Scripting::OpcodeInfo g_gameDeleteRacingCheckpointCommand = {0x6d6, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e6dc
const Scripting::OpcodeInfo g_gameCreateMarkerCommand = {0x4ce, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e718
const Scripting::OpcodeInfo g_gameCreateMarkerType1Command = {0x2a8, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e858
const Scripting::OpcodeInfo g_gameCreateMarkerType2Command = {0x570, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e704
const Scripting::OpcodeInfo g_gameCreateMarkerType3Command = {0x2a7, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e6c8
const Scripting::OpcodeInfo g_gameMarkerColorCommand = {0x165, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e6f0
const Scripting::OpcodeInfo g_gameMarkerModeCommand = {0x168, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e768
const Scripting::OpcodeInfo g_gameCreateRacingCheckpointCommand = {0x6d5, {0x69, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e72c
const Scripting::OpcodeInfo g_gameLocateCheckpointCommand = {0xfe, {0x69, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e81c
const Scripting::OpcodeInfo g_gameClearTextCommand = {0xbe, {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e830
const Scripting::OpcodeInfo g_gameCreatePickupCommand = {0x213, {0x69, 0x69, 0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e7a4
const Scripting::OpcodeInfo g_gameReleaseModelCommand = {0x249, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eae4
const char g_gameParachuteLibrary[10] = {0x50, 0x41, 0x52, 0x41, 0x43, 0x48, 0x55, 0x54, 0x45, 0x0};
// 0x00118224
const char g_gameVendingLibrary[8] = {0x56, 0x45, 0x4e, 0x44, 0x49, 0x4e, 0x47, 0x0};
// 0x0011eac4
const char g_gameFightBLibrary[8] = {0x46, 0x49, 0x47, 0x48, 0x54, 0x5f, 0x42, 0x0};
// 0x0011eabc
const char g_gameFightCLibrary[8] = {0x46, 0x49, 0x47, 0x48, 0x54, 0x5f, 0x43, 0x0};
// 0x0011eab4
const char g_gameFightDLibrary[8] = {0x46, 0x49, 0x47, 0x48, 0x54, 0x5f, 0x44, 0x0};
// 0x0011eaac
const char g_gameFightELibrary[8] = {0x46, 0x49, 0x47, 0x48, 0x54, 0x5f, 0x45, 0x0};
// 0x0018e520
BYTE g_frameKeyCycle;
// 0x0018e524
DWORD g_frameKeyCycleTick;
// 0x0018e528
DWORD g_frameSampleCount;
// 0x0018e52c
DWORD g_frameSampleTick;
// 0x0018e530
DWORD g_frameSleepTick;
// 0x0018e534
float g_frameScale;
// 0x001181d8
const float g_frameScaleMultiplier = 3.0f;
// 0x0011c664
const float g_frameScaleNumerator = 50.0f;
// 0x0011e844
const Scripting::OpcodeInfo g_gameCreateWeaponPickupCommand = {0x32b, "iiifffv"};
// 0x002abe58
BYTE g_gameLineSphereResult;
// 0x0011e808
const Scripting::OpcodeInfo g_gameReleaseAnimationCommand = {0x4ef, "s"};
// 0x0011e8e0
const float g_gameFarClipBase = 1250.0f;
// 0x0011e8dc
const float g_gameFarClipMinimum = 700.0f;
// 0x0015196c
float g_gameFarClipDistance = 1400.0f;
// 0x0011ea9c
const char g_gameWeaponName01[15] = "Brass Knuckles";
// 0x0011ea90
const char g_gameWeaponName02[10] = "Golf Club";
// 0x0011ea84
const char g_gameWeaponName03[11] = "Nite Stick";
// 0x0011ea7c
const char g_gameWeaponName04[6] = "Knife";
// 0x0011ea6c
const char g_gameWeaponName05[13] = "Baseball Bat";
// 0x0011ea64
const char g_gameWeaponName06[7] = "Shovel";
// 0x0011ea58
const char g_gameWeaponName07[9] = "Pool Cue";
// 0x0011ea50
const char g_gameWeaponName08[7] = "Katana";
// 0x0011ea44
const char g_gameWeaponName09[9] = "Chainsaw";
// 0x0011ea3c
const char g_gameWeaponName10[6] = "Dildo";
// 0x0011ea30
const char g_gameWeaponName12[9] = "Vibrator";
// 0x0011ea28
const char g_gameWeaponName14[8] = "Flowers";
// 0x0011ea20
const char g_gameWeaponName15[5] = "Cane";
// 0x0011ea18
const char g_gameWeaponName16[8] = "Grenade";
// 0x0011ea10
const char g_gameWeaponName17[8] = "Teargas";
// 0x0011ea08
const char g_gameWeaponName18[8] = "Molotov";
// 0x0011ea00
const char g_gameWeaponName22[8] = "Colt 45";
// 0x0011e9f0
const char g_gameWeaponName23[16] = "Silenced Pistol";
// 0x0011e9e0
const char g_gameWeaponName24[13] = "Desert Eagle";
// 0x0011e9d8
const char g_gameWeaponName25[8] = "Shotgun";
// 0x0011e9c4
const char g_gameWeaponName26[17] = "Sawn-off Shotgun";
// 0x0011e9b4
const char g_gameWeaponName27[15] = "Combat Shotgun";
// 0x0011e9b0
const char g_gameWeaponName28[4] = "UZI";
// 0x0011e9ac
const char g_gameWeaponName29[4] = "MP5";
// 0x0011e9a4
const char g_gameWeaponName30[5] = "AK47";
// 0x0011e9a0
const char g_gameWeaponName31[3] = "M4";
// 0x0011e998
const char g_gameWeaponName32[5] = "TEC9";
// 0x0011e990
const char g_gameWeaponName33[6] = "Rifle";
// 0x0011e980
const char g_gameWeaponName34[13] = "Sniper Rifle";
// 0x0011e970
const char g_gameWeaponName35[16] = "Rocket Launcher";
// 0x0011e964
const char g_gameWeaponName36[12] = "Heat Seaker";
// 0x0011e954
const char g_gameWeaponName37[13] = "Flamethrower";
// 0x0011e94c
const char g_gameWeaponName38[8] = "Minigun";
// 0x0011e938
const char g_gameWeaponName39[19] = "Satchel Explosives";
// 0x0011e930
const char g_gameWeaponName40[5] = "Bomb";
// 0x0011e924
const char g_gameWeaponName41[10] = "Spray Can";
// 0x0011e910
const char g_gameWeaponName42[18] = "Fire Extinguisher";
// 0x0011e908
const char g_gameWeaponName43[7] = "Camera";
// 0x0011e8fc
const char g_gameWeaponName46[10] = "Parachute";
// 0x0011e8f4
const char g_gameWeaponName49[8] = "Vehicle";
// 0x0011e8ec
const char g_gameWeaponName53[8] = "Drowned";
// 0x0011e8e4
const char g_gameWeaponName54[6] = "Splat";
// 0x00151950
char g_gameEightByteName[9] = "SAMP03";
// 0x0018e53c
BYTE g_gameTimerOverridden;
// 0x0018eb98
DWORD g_gamePreviewPed[488];
// 0x0011e7b8
const Scripting::OpcodeInfo g_gameCurrentInteriorCommand = {0x77e, "v"};

// 0x000a7560
BOOL GamePatchModelInfoReferences()
{
    for (int i = 0; i != 707; i++)
    {
        BYTE* address;
        BYTE opcode;
        if (g_gameVersion == 1)
        {
            address = (BYTE*)g_gameModelReferencePatchesUS[i].address;
            opcode = g_gameModelReferencePatchesUS[i].opcode;
        }
        else
        {
            address = (BYTE*)g_gameModelReferencePatchesEU[i].address;
            opcode = g_gameModelReferencePatchesEU[i].opcode;
        }
        if (opcode == *address)
        {
            if (opcode == 0x8b || opcode == 0x89 || opcode == 0x39)
            {
                UnFuck(address + 3, 4);
                *(void***)(address + 3) = g_gameModelInfoTable;
            }
            else if (opcode == 0xbe || opcode == 0xbf)
            {
                UnFuck(address + 1, 4);
                *(void***)(address + 1) = g_gameModelInfoTable;
            }
        }
    }
    g_gameUseCustomModelInfo = 1;
    return TRUE;
}

// 0x000a75f0
BOOL GameInitializeCustomModelInfo()
{
#if defined(MATCHING)
    // native clears both banks with one memset over the adjacent arrays
    memset(g_gameCustomModelPrefix, 0, 0xffff * 4);
#else
    memset(g_gameCustomModelPrefix, 0, sizeof(g_gameCustomModelPrefix));
    memset(g_gameCustomModelInfo, 0, sizeof(g_gameCustomModelInfo));
#endif
    // GTA SA virtual address: original model-info array 0x00a9b0c8, exactly 20000 entries
    memcpy(g_gameModelInfoTable, (const void*)0xa9b0c8, 20000 * 4);
    GamePatchModelInfoReferences();
    GameInstallModelInfoHook();
    return TRUE;
}

// 0x000a7630
void* __stdcall GameGetModelInfo(int model)
{
    if (g_gameUseCustomModelInfo)
        return g_gameModelInfoTable[model];
    if (model >= 0 && model <= 20000)
        return ((void**)0xa9b0c8)[model];
    return 0;
}

// 0x000a7670
void* GameClonePedModelInfo(int base, int model)
{
    void* copy = calloc(0x44, 1);
    void* source = GameGetModelInfo(base);
    if (source && GameIsPedModel(base))
    {
        memcpy(copy, source, 0x44);
        g_gameModelInfoTable[model] = copy;
        return copy;
    }
    // Native validation failure leaks the allocation.
    return 0;
}

// 0x000a76c0
void* GameCloneObjectModelInfo(int base, int model)
{
    void* existing = g_gameModelInfoTable[model];
    if (existing)
        return existing;
    void* copy = calloc(0x20, 1);
    void* source = GameGetModelInfo(base);
    if (source && GameIsObjectModelInfo(source))
    {
        memcpy(copy, source, 0x20);
        g_gameModelInfoTable[model] = copy;
        return copy;
    }
    return 0;
}

// 0x000a7750
bool GameAttachModelTxd(int model, const char* name, const char* path)
{
    int index = GameTxdFind(name);
    if (index != -1)
        GameSetModelTxd(model, index);
    else
    {
        index = GameTxdAdd(name);
        if (GameFileExists(path))
        {
            GameTxdLoad(index, path);
            GameSetModelTxd(model, index);
        }
        else
            return false;
    }
    GameTxdPush();
    GameTxdSetCurrent(index);
    return true;
}

// 0x000a77c0
BOOL GameRegisterCustomPed(int base, int model, const char* name, const char* dff, const char* txd)
{
    if (GameClonePedModelInfo(base, model) && GameAttachModelTxd(model, name, txd))
    {
        void* clump = GameLoadPedDff(dff);
        if (clump)
        {
            GamePublishPedClump(model, clump);
            return TRUE;
        }
    }
    return FALSE;
}

// 0x000a7820
BOOL GameRegisterCustomObject(int base, int model, const char* name, const char* dff, const char* txd)
{
    g_gameLoadingCustomModel = model;
    if (GameCloneObjectModelInfo(base, model))
    {
        if (GameAttachModelTxd(model, name, txd))
        {
            if (GameLoadObjectDff(dff, model))
                return TRUE;
            if (g_pChat)
                g_pChat->AddDebugMessage("[error] Failed to load model ID: %d", model);
        }
        else
        {
            if (g_pChat)
                g_pChat->AddDebugMessage("[error] Failed to load texture for model ID: %d", model);
        }
    }
    return FALSE;
}

// 0x000a78b0
DWORD __cdecl GameReadCustomCollision(void* stream, DWORD length)
{
    if (length > 0x40000)
        return 0;
    BYTE* data = (BYTE*)calloc(1, length);
    GameReadStream(stream, data, length);
    if (*(DWORD*)data != 0x334c4f43)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customCollisionWrongType);
        free(data);
        return 0;
    }
    void* collision = GameCreateCollisionModel();
    if (collision)
    {
        if (GameLoadCollisionData(data, length, collision))
        {
            GameSetModelCollision(g_gameLoadingCustomModel, collision);
            free(data);
            return 1;
        }
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customCollisionLoadFailed);
    }
    else if (g_pChat)
        g_pChat->AddDebugMessage(g_customCollisionAllocationFailed);
    free(data);
    return 0;
}

// 0x000a7980
void GameRegisterCustomCollisionPlugin()
{
    GameRwRegisterClumpPlugin(0x253f2ff);
    GameRwRegisterClumpPluginStream(0x253f2ff, (DWORD)GameReadCustomCollision);
}

// 0x000b1a80
BOOL GameRwFindChunk(void* stream, DWORD chunkType, DWORD* chunkLength, DWORD* version)
{
    BOOL result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7ed2d0 : 0x7ed310;
    // clang-format off
    __asm {
        push version
        push chunkLength
        push chunkType
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1ad0
void* GameRwReadClump(void* stream)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x74b420 : 0x74b470;
    // clang-format off
    __asm {
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1b10
void* GameLoadPedDff(const char* path)
{
    void* stream = GameRwStreamOpen(2, 1, path);
    if (!stream)
        return 0;
    // GTA SA virtual address, restored to the native fixed byte, not a snapshot
    UnFuck((BYTE*)0x41b1d0, 1);
    *(BYTE*)0x41b1d0 = 0xc3;
    g_gameCustomStreamRead = true;
    if (GameRwFindChunk(stream, 0x10, 0, 0))
    {
        void* clump = GameRwReadClump(stream);
        GameRwStreamClose(stream, 0);
        *(BYTE*)0x41b1d0 = 0x64;
        g_gameCustomStreamRead = false;
        return clump;
    }
    GameRwStreamClose(stream, 0);
    *(BYTE*)0x41b1d0 = 0x64;
    g_gameCustomStreamRead = false;
    return 0;
}

// 0x000b1ba0
DWORD GameLoadAtomicStream(void* stream, int model)
{
    DWORD result;
    // clang-format off
    __asm {
        push model
        push stream
        mov edx, 0x5371f0
        call edx
        movzx edx, al
        mov result, edx
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

// 0x000b1bc0
BOOL GameLoadObjectDff(const char* path, int model)
{
    void* stream = GameRwStreamOpen(2, 1, path);
    if (!stream)
        return FALSE;
    UnFuck((BYTE*)0x41b1d0, 1);
    *(BYTE*)0x41b1d0 = 0xc3;
    g_gameCustomStreamRead = true;
    if (!GameLoadAtomicStream(stream, model))
    {
        // Native failure leaves the stream open.
        *(BYTE*)0x41b1d0 = 0x64;
        g_gameCustomStreamRead = false;
        return FALSE;
    }
    GameRwStreamClose(stream, 0);
    GameSetModelField8(model, 0);
    *(BYTE*)0x41b1d0 = 0x64;
    g_gameCustomStreamRead = false;
    return TRUE;
}

// 0x000b26d0
float CGame::GetHudVertScale()
{
    return *(const float*)0x859524;
}

// 0x000b26e0
float CGame::GetHudHorizScale()
{
    return *(const float*)0x859520;
}

// 0x00067f10
void CGame::SetHeadMovement(BOOL enabled)
{
    m_bHeadMove = enabled;
}

// 0x0009fdc0
CGame::CGame()
{
    m_pAudio = new CAudio;
    m_pCamera = new CCamera;
    m_pPlayerPed = 0;
    m_checkpoints.enabled = 0;
    m_checkpoints.raceEnabled = 0;
    m_checkpoints.raceCheckpoint = 0;
    m_nCursorMode = 0;
    m_nInputEnableWaitFrames = 0;
    m_bClockEnabled = FALSE;
    unknown6d = 0;
    memset(g_gameUsedPlayerSlots, 0, sizeof(g_gameUsedPlayerSlots));
    memset(m_aKeepLoadedVehicleModels, 0, sizeof(m_aKeepLoadedVehicleModels));
    m_nTrackedNameDigestMatches = 0;
    m_bHeadMove = TRUE;
    m_nFrameLimiter = 90;
}

// 0x000a1190
IDirect3DDevice9* CGame::GetDevice()
{
    // Legacy 0.2x source matches this native body; both RenderWare calls take no stack arguments.
    IDirect3DDevice9* device = 0;
    if (g_gameVersion == 1)
    {
        // clang-format off
        __asm mov edx,0x7f9d50
        __asm call edx
        __asm mov device,eax
        // clang-format on
    }
    else if (g_gameVersion == 2)
    {
        // clang-format off
        __asm mov edx,0x7f9d90
        __asm call edx
        __asm mov device,eax
        // clang-format on
    }
    return device;
}

// 0x000a0770
BOOL CGame::IsStarted()
{
    return *(BYTE*)0xba6831 == 0;
}

// 0x000a09f0
void CGame::SetFrameLimiter(int value)
{
    m_nFrameLimiter = value;
    UnFuck((void*)0xc1704c, 4);
    *(DWORD*)0xc1704c = 200;
}

// 0x000a1280
void CGame::EnableClock(bool enable)
{
    char format[] = {'%', '0', '2', 'd', ':', '%', '0', '2', 'd', '\0'};
    UnFuck((void*)0x859a6c, 10);
    if (enable)
    {
        UnFuck((void*)0x52cf10, 1);
        *(BYTE*)0x52cf10 = 0x56;
        m_bClockEnabled = TRUE;
        memcpy((void*)0x859a6c, format, sizeof(format));
    }
    else
    {
        UnFuck((void*)0x52cf10, 1);
        *(BYTE*)0x52cf10 = 0xc3;
        m_bClockEnabled = FALSE;
        memset((void*)0x859a6c, 0, 10);
    }
}

// GTA SA virtual addresses: fixed range8E6C10..8E7C8C, stride20 (211 records).
// Tests the entire DWORD, never substitute a live vehicle-pool count.
// 0x000a1410
int CGame::CountBackendVehicleModelRecords()
{
    int count = 0;
    for (DWORD address = 0x8e6c10; address != 0x8e7c8c; address += 20)
    {
        if (*(DWORD*)address)
            ++count;
    }
    return count;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a0db0
int CGame::GetPlayerMoney()
{
    return *(int*)0xb7ce50;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a13f0
DWORD CGame::GetUsedMemory()
{
    return *(DWORD*)0x8e4cb4;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a1400
DWORD CGame::GetStreamingMemory()
{
    return *(DWORD*)0x8a5a80;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a1240
void CGame::SetWantedLevel(BYTE level)
{
    *(BYTE*)0x58db60 = level;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a0920
void CGame::GetWorldTime(BYTE* hour, BYTE* minute)
{
    *minute = *(BYTE*)0xb70152;
    *hour = *(BYTE*)0xb70153;
}

// 0x000a0a50
void CGame::DisableTrainTraffic()
{
    Scripting::ProcessCommand(&g_gameDisableTrainTrafficCommand, 0);
}

// 0x000a0a90
void CGame::RequestAnimation(const char* name)
{
    Scripting::ProcessCommand(&g_gameRequestAnimationCommand, name);
}

// 0x000a0ab0
DWORD CGame::IsAnimationLoaded(const char* name)
{
    return Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, name);
}

// 0x000a0ce0
void CGame::DeleteMarker(DWORD marker)
{
    Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, marker);
}

// 0x000a0d90
void CGame::IncreasePlayerMoney(int amount)
{
    Scripting::ProcessCommand(&g_gameIncreaseMoneyCommand, 0, amount);
}

// 0x000a1340
void CGame::EnableZoneDisplaying(BYTE enabled)
{
    Scripting::ProcessCommand(&g_gameZoneDisplayCommand, (DWORD)enabled);
}

// 0x000a1360
void CGame::EnableStuntBonus(BYTE enabled)
{
    // GTA SA virtual address: 0x00a4a474.
    UnFuck((void*)0xa4a474, 4);
    *(DWORD*)0xa4a474 = enabled;
}

// 0x000a1220
void CGame::SetWorldGravity(float gravity)
{
    // GTA SA virtual address: 0x00863984; store raw float bits without x87 conversion.
    UnFuck((void*)0x863984, 4);
    *(DWORD*)0x863984 = *(DWORD*)&gravity;
}

// 0x000a13d0
void CGame::LoadScene(const char* name)
{
    // GTA SA virtual address: 0x005b8700, cdecl.
    // clang-format off
    __asm
    {
        push name
        mov ebx, 0x5b8700
        call ebx
        pop ebx
    }
    // clang-format on
}

// 0x000a19a0
void CGame::LoadCollisionFile(const char* name)
{
    // GTA SA virtual address: 0x005b4e60, cdecl; native second argument is zero.
    // clang-format off
    __asm
    {
        push 0
        push name
        mov edx, 0x5b4e60
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000a19c0
void CGame::LoadCullZone(const char* name)
{
    // GTA SA virtual address: 0x005b4b40, cdecl.
    // clang-format off
    __asm
    {
        push name
        mov edx, 0x5b4b40
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000a1200
void* CGame::GetWeaponInfo(int weapon, int skill)
{
    // GTA SA virtual address: 0x00743c60, cdecl; raw backend pointer.
    void* info;
    // clang-format off
    __asm
    {
        push skill
        push weapon
        mov edx, 0x743c60
        call edx
        pop ecx
        pop ecx
        mov info, eax
    }
    // clang-format on
    return info;
}

// 0x000a19f0
void CGame::DisableAutoAiming()
{
    // GTA SA virtual addresses: 0x0060dc50 and 0x0060e530..0x0060e532.
    UnFuck((void*)0x60dc50, 1);
    *(BYTE*)0x60dc50 = 0xc3;
    UnFuck((void*)0x60e530, 3);
    *(BYTE*)0x60e530 = 0xc2;
    *(BYTE*)0x60e531 = 8;
    *(BYTE*)0x60e532 = 0;
}

// 0x000a1380
void CGame::DisableEnterExits()
{
    // GTA SA virtual address: 0x0096a7d8; unchecked native array/count prefix.
    DWORD pool = *(DWORD*)0x96a7d8;
    DWORD entries = *(DWORD*)pool;
    int count = 0;
    int index = 0;
    // clang-format off
    __asm
    {
        mov ecx, pool
        mov eax, [ecx + 8]
        mov count, eax
    }
    // clang-format on
    BYTE* slot;
    while (index != count)
    {
        slot = (BYTE*)entries + 60 * index;
        // clang-format off
        __asm
        {
            mov eax, slot
            and word ptr [eax + 48], 0
        }
        // clang-format on
        ++index;
    }
}

// 0x000a0240
float CGame::FindGroundZ(float x, float y, float z)
{
    Scripting::ProcessCommand(&g_gameFindGroundZCommand, (double)x, (double)y, (double)z, &z);
    return z;
}

// 0x000a0a60
void CGame::RefreshRenderer(float x, float y)
{
    Scripting::ProcessCommand(&g_gameRefreshRendererCommand, (double)x, (double)y);
}

// 0x000a0090
CVehicle* CGame::CreateVehicle(int model, float x, float y, float z, float rotation, BOOL siren)
{
    // Native indexes this+model-0x122 without a model-range check.
    DWORD keepLoaded = 0;
    if (m_aKeepLoadedVehicleModels[model - 400])
        keepLoaded = 1;
    CVehicle* vehicle = new CVehicle(model, x, y, z, rotation, keepLoaded, siren);
    // Native dereferences even a null allocation; failed backend creation leaks this wrapper.
    return vehicle->m_pGameVehicle ? vehicle : 0;
}

// 0x000a0050
BOOL CGame::RemovePed(CPed* ped)
{
    if (ped)
    {
        BYTE player = ped->m_nPlayerNumber;
        delete ped;
        g_gameUsedPlayerSlots[player] = FALSE;
        return TRUE;
    }
    return FALSE;
}

// 0x000a1ee0
void CGame::ResetMoney()
{
    // GTA SA virtual address: 0x00b7ce50; native abs/negation also preserves INT_MIN on x86.
    int money = *(int*)0xb7ce50;
    if (money)
    {
        if (money < 0)
            Scripting::ProcessCommand(&g_gameIncreaseMoneyCommand, 0, abs(money));
        else
            Scripting::ProcessCommand(&g_gameIncreaseMoneyCommand, 0, -money);
    }
}

// 0x000a0b80
void CGame::DeleteRacingCheckpoint()
{
    if (m_checkpoints.raceCheckpoint)
    {
        Scripting::ProcessCommand(&g_gameDeleteRacingCheckpointCommand, m_checkpoints.raceCheckpoint);
        m_checkpoints.raceCheckpoint = 0;
    }
    m_checkpoints.raceEnabled = 0;
}

// 0x000a0bb0
DWORD CGame::CreateMarker(int icon, float x, float y, float z, DWORD color, int type)
{
    DWORD marker = 0;
    if (type == 0)
        Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)x, (double)y, (double)z, icon, &marker);
    else if (type == 1)
        Scripting::ProcessCommand(&g_gameCreateMarkerType1Command, (double)x, (double)y, (double)z, icon, &marker);
    else if (type == 2)
        Scripting::ProcessCommand(&g_gameCreateMarkerType2Command, (double)x, (double)y, (double)z, icon, &marker);
    else if (type == 3)
        Scripting::ProcessCommand(&g_gameCreateMarkerType3Command, (double)x, (double)y, (double)z, icon, &marker);
    else
        Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)x, (double)y, (double)z, icon, &marker);
    if (icon == 0)
    {
        if (color < 1004u)
        {
            Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, color);
            Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 2);
        }
        else
        {
            Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, color);
            Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
        }
    }
    return marker;
}

// 0x000a1c00
void CGame::SetCheckpoint(const CVector* position, const CVector* size)
{
    GameCheckpointState* s = &m_checkpoints;
    s->position = *position;
    s->size = *size;
    if (s->marker)
    {
        Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, s->marker);
        s->marker = 0;
        DWORD marker = 0;
        Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)s->position.x, (double)s->position.y, (double)s->position.z, 0, &marker);
        Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, 1005);
        Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
        s->marker = marker;
    }
}

// 0x000a1cc0
void CGame::CreateRacingCheckpoint()
{
    GameCheckpointState* s = &m_checkpoints;
    if (s->raceCheckpoint)
    {
        Scripting::ProcessCommand(&g_gameDeleteRacingCheckpointCommand, s->raceCheckpoint);
        s->raceCheckpoint = 0;
    }
    s->raceEnabled = 0;
    Scripting::ProcessCommand(&g_gameCreateRacingCheckpointCommand, (DWORD)s->raceType, (double)s->racePosition.x, (double)s->racePosition.y, (double)s->racePosition.z,
                              (double)s->raceNext.x, (double)s->raceNext.y, (double)s->raceNext.z, (double)s->raceSize, &s->raceCheckpoint);
    s->raceEnabled = 1;
}

// 0x000a1f20
void CGame::SetRacingCheckpoint(BYTE type, const CVector* position, const CVector* next, float size)
{
    m_checkpoints.racePosition = *position;
    m_checkpoints.raceNext = *next;
    m_checkpoints.raceSize = size;
    m_checkpoints.raceType = type;
    if (m_checkpoints.raceMarker)
    {
        Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, m_checkpoints.raceMarker);
        m_checkpoints.raceMarker = 0;
        DWORD marker = 0;
        Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)m_checkpoints.racePosition.x, (double)m_checkpoints.racePosition.y, (double)m_checkpoints.racePosition.z, 0,
                                  &marker);
        Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, 1005);
        Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
        m_checkpoints.raceMarker = marker;
    }
    CreateRacingCheckpoint();
}

// 0x000a1d40
void CGame::ProcessCheckpoints()
{
    GameCheckpointState* s = &m_checkpoints;
    if (s->enabled)
    {
        CPed* ped = GetPlayerPed();
        if (ped)
        {
            Scripting::ProcessCommand(&g_gameLocateCheckpointCommand, ped->m_nHandle, (double)s->position.x, (double)s->position.y, (double)s->position.z, (double)s->size.x,
                                      (double)s->size.y, (double)s->size.z, 1);
            if (!s->marker)
            {
                DWORD marker = 0;
                Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)s->position.x, (double)s->position.y, (double)s->position.z, 0, &marker);
                Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, 1005);
                Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
                s->marker = marker;
            }
        }
    }
    else if (s->marker)
    {
        Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, s->marker);
        s->marker = 0;
    }
    if (s->raceEnabled)
    {
        if (GetPlayerPed() && !s->raceMarker)
        {
            DWORD marker = 0;
            Scripting::ProcessCommand(&g_gameCreateMarkerCommand, (double)s->racePosition.x, (double)s->racePosition.y, (double)s->racePosition.z, 0, &marker);
            Scripting::ProcessCommand(&g_gameMarkerColorCommand, marker, 1005);
            Scripting::ProcessCommand(&g_gameMarkerModeCommand, marker, 3);
            s->raceMarker = marker;
        }
    }
    else if (s->raceMarker)
    {
        Scripting::ProcessCommand(&g_gameDeleteMarkerCommand, s->raceMarker);
        if (s->raceCheckpoint)
        {
            Scripting::ProcessCommand(&g_gameDeleteRacingCheckpointCommand, s->raceCheckpoint);
            s->raceCheckpoint = 0;
        }
        s->raceEnabled = 0;
        s->raceMarker = 0;
    }
}

// 0x000a0b20
void CGame::DisplayGameText(const char* text, int time, int style)
{
    if (style <= 200)
    {
        Scripting::ProcessCommand(&g_gameClearTextCommand);
        *(DWORD*)g_gameTextBuffer = 0;
        strncpy(g_gameTextBuffer, text, 512);
        // GTA SA virtual address: 0x0069f2b0, cdecl.
        // clang-format off
        __asm
        {
            push style
            push time
            push g_gameTextBuffer
            mov eax, 0x69f2b0
            call eax
            add esp, 12
        }
        // clang-format on
    }
}

// inlined counterpart of CGame::IsModelAvailable
inline BOOL GameIsModelLoaded(int model)
{
    if (model <= 20000 && model >= 0)
        return Scripting::ProcessCommand(&g_gameModelAvailableCommand, model);
    return TRUE;
}

// 0x000a1010
DWORD CGame::CreatePickup(int model, int type, float x, float y, float z, DWORD* index)
{
    DWORD handle;
    if (!GameModelQueryB4170(model))
        model = 18631;
    if (!GameIsModelLoaded(model))
    {
        Scripting::ProcessCommand(&g_gameRequestModelCommand, model);
        Scripting::ProcessCommand(&g_gameLoadModelsCommand);
        while (!GameIsModelLoaded(model))
            ::Sleep(1);
    }
    Scripting::ProcessCommand(&g_gameCreatePickupCommand, model, type, (double)x, (double)y, (double)z, &handle);
    int pickupOffset = (handle & 0xffff) * 32;
    if (pickupOffset)
        pickupOffset /= 32;
    if (index)
        *index = pickupOffset;
    return handle;
}

// 0x000a1260
void CGame::DrawGangZone(const float* position, DWORD color)
{
    // GTA SA virtual addresses: radar flag0x00ba67a4 and cdecl draw0x005853d0.
    ((void(__cdecl*)(const float*, DWORD*, BYTE))0x5853d0)(position, &color, *(BYTE*)0xba67a4);
}

// 0x000a07e0
void CGame::ReleaseModel(int model, BYTE force)
{
    if (model >= 0)
    {
        if (model >= 20000)
            return;
        if (force)
        {
            if (Scripting::ProcessCommand(&g_gameModelAvailableCommand, model))
            {
                // GTA SA virtual address: 0x004089a0, cdecl model argument.
                // clang-format off
                __asm
                {
                    push model
                    mov edx, 0x4089a0
                    call edx
                    pop edx
                }
                // clang-format on
            }
        }
        else if (Scripting::ProcessCommand(&g_gameModelAvailableCommand, model))
        {
            Scripting::ProcessCommand(&g_gameReleaseModelCommand, model);
        }
    }
    else if (g_customModels && g_customModels->IsObjectEntry(model) && !GamePoolHasObjectModel(model))
    {
        g_customModels->ReleaseObjectEntry(model);
    }
}

// 0x000a1430
void CGame::SetRequiredVehicleModels(BYTE* priorities)
{
    memset(m_aKeepLoadedVehicleModels, 0, sizeof(m_aKeepLoadedVehicleModels));
    int model = 400;
    do
    {
        if (model >= 0)
        {
            if (model < 20000 && Scripting::ProcessCommand(&g_gameModelAvailableCommand, model))
                Scripting::ProcessCommand(&g_gameReleaseModelCommand, model);
        }
        else if (g_customModels && g_customModels->IsObjectEntry(model) && !GamePoolHasObjectModel(model))
            g_customModels->ReleaseObjectEntry(model);
    }
    while (++model != 612);
    int models[212];
    int i = 0;
    do
    {
        models[i] = 400 + i;
    }
    while (++i != 212);
    for (int pass = 211; pass > 0; pass--)
    {
        for (int j = 0; j < pass; j++)
        {
            if (priorities[j + 1] > priorities[j])
            {
                BYTE priority = priorities[j];
                int model = models[j];
                priorities[j] = priorities[j + 1];
                models[j] = models[j + 1];
                priorities[j + 1] = priority;
                models[j + 1] = model;
            }
        }
    }
    i = 0;
    do
    {
        if (priorities[i] > 0)
        {
            int model = models[i];
            Scripting::ProcessCommand(&g_gameRequestModelCommand, model);
            Scripting::ProcessCommand(&g_gameLoadModelsCommand);
            m_aKeepLoadedVehicleModels[model - 400] = true;
        }
    }
    while (++i != 80);
}

// 0x000a16c0
void CGame::LoadAnimationsAndModels()
{
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, g_gameParachuteLibrary))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, g_gameParachuteLibrary);
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, g_pedDrinkLibrary))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, g_pedDrinkLibrary);
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, g_pedSmokeLibrary))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, g_pedSmokeLibrary);
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, g_pedUrinationLibrary))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, g_pedUrinationLibrary);
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, g_gameVendingLibrary))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, g_gameVendingLibrary);
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, g_gameFightBLibrary))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, g_gameFightBLibrary);
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, g_gameFightCLibrary))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, g_gameFightCLibrary);
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, g_gameFightDLibrary))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, g_gameFightDLibrary);
    if (!Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, g_gameFightELibrary))
        Scripting::ProcessCommand(&g_gameRequestAnimationCommand, g_gameFightELibrary);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 3131))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 3131);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 1485))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 1485);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 1486))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 1486);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 1543))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 1543);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 1546))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 1546);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 343))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 343);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 342))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 342);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 344))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 344);
    if (!Scripting::ProcessCommand(&g_gameModelAvailableCommand, 330))
        Scripting::ProcessCommand(&g_gameRequestModelCommand, 330);
}

// GTA's mouse routines are also called directly from the cursor handlers.
// clang-format off
#define CALL_GTA_CLEAR_MOUSE_DELTA() __asm { mov edx, 0x541bd0 } __asm { call edx }
#define CALL_GTA_UPDATE_MOUSE() __asm { mov edx, 0x541dd0 } __asm { call edx }
// clang-format on

// 0x000a02f0
void GameClearMouseDelta()
{
    *(DWORD*)0xb73424 = 0;
    *(DWORD*)0xb73428 = 0;
    // clang-format off
    CALL_GTA_CLEAR_MOUSE_DELTA()
    // clang-format on
}

// 0x000a0310
void GameUpdateMouse()
{
    // clang-format off
    CALL_GTA_UPDATE_MOUSE()
    // clang-format on
}

// 0x000a0320
void GameDisableMousePointers()
{
    memset((void*)0xb7340c, 0, 12);
    UnFuck((void*)0x53f47a, 4);
    UnFuck((void*)0x53f49a, 4);
    UnFuck((void*)0x53f4b3, 4);
    *(DWORD*)0x53f47a = (DWORD)&g_gameMouseDummy;
    *(DWORD*)0x53f49a = (DWORD)&g_gameMouseDummy;
    *(DWORD*)0x53f4b3 = (DWORD)&g_gameMouseDummy;
}

// 0x000a0370
void GameRestoreMousePointers()
{
    UnFuck((void*)0x53f47a, 4);
    UnFuck((void*)0x53f49a, 4);
    UnFuck((void*)0x53f4b3, 4);
    *(DWORD*)0x53f47a = 0xb73410;
    *(DWORD*)0x53f49a = 0xb73414;
    *(DWORD*)0x53f4b3 = 0xb7340c;
}

// 0x000a03c0
void GameDisableMouseCalls()
{
    UnFuck((void*)0x53f417, 5);
    memset((void*)0x53f417, 0x90, 5);
    UnFuck((void*)0x53f41f, 4);
    *(BYTE*)0x53f41f = 0x33;
    *(BYTE*)0x53f420 = 0xc0;
    *(BYTE*)0x53f421 = 0x0f;
    *(BYTE*)0x53f422 = 0x84;
}

// 0x000a0760
BOOL CGame::IsMenuVisible()
{
    return *(DWORD*)0xba67a4 != 0;
}

// 0x000a0530
void CGame::SetCursorMode(int mode, BOOL immediately)
{
    CGame* state = this;
    if (mode == 2)
    {
        UnFuck((void*)0x541df5, 5);
        memset((void*)0x541df5, 0x90, 5);
        GameDisableMouseCalls();
        *(DWORD*)0xb73424 = 0;
        *(DWORD*)0xb73428 = 0;
        // clang-format off
        CALL_GTA_CLEAR_MOUSE_DELTA()
        CALL_GTA_UPDATE_MOUSE()
        // clang-format on
        UnFuck((void*)0x6194a0, 1);
        *(BYTE*)0x6194a0 = 0xc3;
        g_gameD3DDevice->ShowCursor(TRUE);
        state->m_nCursorMode = 2;
    }
    else if (mode == 1)
    {
        if (state->m_nCursorMode != 1)
        {
            UnFuck((void*)0x541df5, 5);
            memset((void*)0x541df5, 0x90, 5);
            state->m_nCursorMode = 1;
        }
    }
    else if (mode == 3)
    {
        if (state->m_nCursorMode != 3)
        {
            GameDisableMouseCalls();
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            CALL_GTA_UPDATE_MOUSE()
            // clang-format on
            UnFuck((void*)0x6194a0, 1);
            *(BYTE*)0x6194a0 = 0xc3;
            g_gameD3DDevice->ShowCursor(TRUE);
            state->m_nCursorMode = 3;
        }
    }
    else if (mode == 4)
    {
        if (state->m_nCursorMode != 4)
        {
            GameDisableMousePointers();
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            CALL_GTA_UPDATE_MOUSE()
            // clang-format on
            UnFuck((void*)0x6194a0, 1);
            *(BYTE*)0x6194a0 = 0xc3;
            state->m_nCursorMode = 4;
        }
    }
    else if (mode == 0 && state->m_nCursorMode != 0)
    {
        state->m_nInputEnableWaitFrames = immediately ? 0 : 10;
        g_gameD3DDevice->ShowCursor(FALSE);
        state->m_nCursorMode = 0;
    }
}

// 0x000a0410
void CGame::ProcessInputEnabling()
{
    CGame* state = this;
    if (state->m_nCursorMode == 0)
    {
        if (state->m_nInputEnableWaitFrames == 0)
        {
            UnFuck((void*)0x541df5, 5);
            memcpy((void*)0x541df5, g_gameKeyCall, 5);
            if (g_gameVersion == 1)
            {
                UnFuck((void*)0x53f417, 5);
                memcpy((void*)0x53f417, g_gameMouseCallUS, 5);
            }
            else
            {
                UnFuck((void*)0x53f417, 5);
                memcpy((void*)0x53f417, g_gameMouseCallEU, 5);
            }
            GameRestoreMousePointers();
            // Native changes protection at +2, then writes the four-byte instruction.
            UnFuck((void*)0x53f421, 4);
            *(BYTE*)0x53f41f = 0x85;
            *(BYTE*)0x53f420 = 0xc0;
            *(BYTE*)0x53f421 = 0x0f;
            *(BYTE*)0x53f422 = 0x8c;
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            CALL_GTA_UPDATE_MOUSE()
            // clang-format on
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            // clang-format on
            UnFuck((void*)0x6194a0, 1);
            *(BYTE*)0x6194a0 = 0xe9;
            g_gameD3DDevice->ShowCursor(FALSE);
            --state->m_nInputEnableWaitFrames;
        }
        else if (state->m_nInputEnableWaitFrames > 0)
            --state->m_nInputEnableWaitFrames;
    }
}

#undef CALL_GTA_CLEAR_MOUSE_DELTA
#undef CALL_GTA_UPDATE_MOUSE

// 0x000a06d0
void CGame::InitGame()
{
    g_gameTextBuffer = (char*)calloc(1, 513);
    KeyStuff::Initialize();
    AimStuff::Initialize();
    PlayerColors::Initialize();
    if (!GameInitializeVersionPatches())
    {
        MessageBoxA(0, "I can't determine your GTA version.\r\nSA-MP only supports GTA:SA v1.0 USA/EU", "Version Error", MB_ICONWARNING);
        ExitProcess(1);
    }
}

// 0x000aa060
void GameWaitUnprotect(BYTE* address, SIZE_T size, BYTE expected)
{
    DWORD oldProtect;
    VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    if (expected != *address)
    {
        do
        {
            Sleep(1);
        }
        while (expected != *address);
        VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    }
}

// 0x000aa300
BOOL GameInitializeVersionPatches()
{
    BYTE* version = (BYTE*)0x747483;
    int count = 0;
    while (*version != 0x89 && *version != 0xc8)
    {
        if (*(BYTE*)0xba6831 == 1)
            return FALSE;
        Sleep(10);
        if (++count > 6000)
            return FALSE;
    }
    if (*version == 0x89)
        g_gameVersion = 1;
    else if (*version == 0xc8)
        g_gameVersion = 2;
    DWORD oldProtect;
    if (g_gameVersion == 1)
    {
        VirtualProtect((void*)0x747483, 6, PAGE_EXECUTE_READWRITE, &oldProtect);
        *(BYTE*)0xc8d4c0 = 5;
        memset((void*)0x747483, 0x90, 6);
    }
    else if (g_gameVersion == 2)
    {
        VirtualProtect((void*)0x7474d3, 6, PAGE_EXECUTE_READWRITE, &oldProtect);
        *(BYTE*)0xc8d4c0 = 5;
        memset((void*)0x7474d3, 0x90, 6);
    }
    VirtualProtect((void*)0x866cd8, 10, PAGE_EXECUTE_READWRITE, &oldProtect);
    VirtualProtect((void*)0x866ccc, 10, PAGE_EXECUTE_READWRITE, &oldProtect);
    memcpy((void*)0x866cd8, g_gameStartupTitle, 6);
    memcpy((void*)0x866ccc, g_gameStartupTitle, 6);
    VirtualProtect((void*)0x745b87, 0x44, PAGE_EXECUTE_READWRITE, &oldProtect);
    memset((void*)0x745b87, 0x90, 0x44);
    VirtualProtect((void*)0x7459e1, 2, PAGE_EXECUTE_READWRITE, &oldProtect);
    memset((void*)0x7459e1, 0x90, 2);
    GameWaitUnprotect((BYTE*)0x561872, 0x1e, 0x85);
    *(BYTE*)0x561872 = 0x33;
    *(BYTE*)0x561873 = 0xc0;
    memset((void*)0x561874, 0x90, 27);
    MEMORYSTATUSEX memory;
    memory.dwLength = sizeof(memory);
    GlobalMemoryStatusEx(&memory);
    g_gamePhysicalMegabytes = (DWORD)(memory.ullTotalPhys >> 20);
    if (g_gamePhysicalMegabytes > 4000)
        g_gameStreamingBytes = 0x40000000;
    else if (g_gamePhysicalMegabytes > 2000)
        g_gameStreamingBytes = 0x20000000;
    else if (g_gamePhysicalMegabytes > 1000)
        g_gameStreamingBytes = 0x10000000;
    else if (g_gamePhysicalMegabytes > 500)
        g_gameStreamingBytes = 0x8000000;
    else
        g_gameStreamingBytes = 0x6000000;
    VirtualProtect((void*)0x5b8e6a, 4, PAGE_EXECUTE_READWRITE, &oldProtect);
    *(DWORD*)0x5b8e6a = g_gameStreamingBytes;
    GameWaitUnprotect((BYTE*)0x4083c0, 1, 0xb8);
    *(BYTE*)0x4083c0 = 0xc3;
    VirtualProtect((void*)0x590099, 5, PAGE_EXECUTE_READWRITE, &oldProtect);
    memset((void*)0x590099, 0x90, 5);
    VirtualProtect((void*)0x53e94c, 1, PAGE_EXECUTE_READWRITE, &oldProtect);
    *(BYTE*)0x53e94c = 2;
    VirtualProtect((void*)0x731f60, 4, PAGE_EXECUTE_READWRITE, &oldProtect);
    *(DWORD*)0x731f60 = 20000;
    VirtualProtect((void*)0x72fad6, 4, PAGE_EXECUTE_READWRITE, &oldProtect);
    *(DWORD*)0x72fad6 = (DWORD)GameFrameNodeNameHook;
    VirtualProtect((void*)0x6fa996, 4, PAGE_EXECUTE_READWRITE, &oldProtect);
    *(DWORD*)0x6fa996 = (DWORD)GameDataReadHook;
    return TRUE;
}

// 0x000a5c10
DWORD __cdecl GameFrameNodeNameHook(void* arg0, DWORD nameLength, void* arg2)
{
    DWORD result = 0;
    if (nameLength >= 24)
    {
        if (g_pGame)
        {
            _snprintf(g_gameFrameNodeError, 256, "SA-MP: FrameNode name was too long (%u). SA-MP must exit.", nameLength);
            ShowWindow((*(HWND*)0x00c97c1c), SW_MINIMIZE);
            MessageBoxA(0, g_gameFrameNodeError, "SA-MP", MB_ICONWARNING);
        }
        // clang-format off
        __asm mov esp,0
        __asm int 3
        // clang-format on
    }
    // clang-format off
    __asm {
        push arg2
        push nameLength
        push arg0
        mov edx, 0x72fa50
        call edx
        mov result, eax
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

// 0x000a5c90
DWORD __cdecl GameDataReadHook(void* arg0, DWORD dataLength, void* arg2)
{
    DWORD result = 0;
    if (g_gameCustomStreamRead)
    {
        g_gameStreamBuffer = calloc(1, dataLength);
        GameReadStream(arg0, g_gameStreamBuffer, dataLength);
        GameParseStreamData(g_gameStreamBuffer, dataLength, arg2);
        if (g_gameStreamBuffer)
        {
            free(g_gameStreamBuffer);
            g_gameStreamBuffer = 0;
        }
        return (DWORD)arg0;
    }
    // clang-format off
    __asm {
        push arg2
        push dataLength
        push arg0
        mov eax, 0x6f9fd0
        call eax
        mov result, eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1a40
DWORD GameReadStream(void* stream, void* buffer, DWORD dataLength)
{
    DWORD result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7ec9d0 : 0x7eca10;
    // clang-format off
    __asm {
        push dataLength
        push buffer
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000a0720
void CGame::StartGame()
{
    GameApplyInGamePatches();
    GameInstallHooks();
    Scripting::Initialize();
    GameInitializeAnimationKeys();
    *(DWORD*)0xc8d4c0 = 8;
    *(BYTE*)0xba6831 = 1;
    *(BYTE*)0xba67a4 = 0;
    *(BYTE*)0xba677b = 0;
}

// 0x000b41a0
DWORD __stdcall GameGetModelData1c(int model)
{
    void* info = GameGetModelInfo(model);
    DWORD result = 0;
    // clang-format off
    __asm {
        mov eax, info
        mov edx, [eax+0x1c]
        mov result, edx
    }
    // clang-format on
    return result;
}

// 0x000a0780
void CGame::RequestModel(int model, int loadingStream)
{
    (void)loadingStream;
    Scripting::ProcessCommand(&g_gameRequestModelCommand, model);
}

// 0x000a07a0
void CGame::LoadRequestedModels()
{
    Scripting::ProcessCommand(&g_gameLoadModelsCommand);
}

// 0x0000e4f0
void GameLoadRequestedModelsAndEndThread()
{
    g_pGame->LoadRequestedModels();
    _endthread();
}

// Invalid IDs report TRUE. Preserve the inclusive upper bound and raw result.
// 0x000a07b0
BOOL CGame::IsModelAvailable(int model)
{
    if (model <= 20000 && model >= 0)
        return Scripting::ProcessCommand(&g_gameModelAvailableCommand, model);
    return TRUE;
}

// 0x000b39b0
BOOL __stdcall GameHasModelInfo(int model)
{
    return GameGetModelInfo(model) != 0;
}

// 0x000b39d0
BOOL __stdcall GameIsPedModel(int model)
{
    if (model >= 0 && model <= 30000)
    {
        void* info = GameGetModelInfo(model);
        // GTA SA virtual vtable address, not a samp.dll RVA.
        if (info && *(DWORD*)info == 0x85bdc0)
            return TRUE;
    }
    return FALSE;
}

// 0x000b4170
BOOL __stdcall GameModelQueryB4170(int model)
{
    void* info = GameGetModelInfo(model);
    return info && (*(DWORD*)info + 0x14u) != 0;
}

// 0x000b41d0
void __stdcall GamePublishPedClump(int model, void* clump)
{
    void* info = GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx, info
        mov edx, clump
        mov [ecx+0x1c], edx
        push clump
        mov edx, [ecx]
        call dword ptr [edx+0x40]
    }
    // clang-format on
}

// 0x000b4260
void __stdcall GameSetModelTxd(int model, int index)
{
    void* info = GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov edx, info
        mov eax, index
        mov word ptr [edx+0xa], ax
    }
    // clang-format on
}

// 0x000b4330
void __stdcall GameSetModelField8(int model, WORD value)
{
    void* info = GameGetModelInfo(model);
    if (info)
    {
        // clang-format off
        __asm {
            mov edx, info
            mov bx, value
            mov word ptr [edx+8], bx
        }
        // clang-format on
    }
}

// Vtable slot semantics remain unknown; do not relabel this as model type.
// Both successful lookup checks are native, including the second null guard.
// 0x000b5d90
DWORD __cdecl GameQueryModelVirtual2c(int model)
{
    DWORD result = 0;
    void* info;
    DWORD vtable;
    if (!g_pGame)
        return 0;
    if (!GameGetModelInfo(model))
        return 0;
    info = GameGetModelInfo(model);
    if (!info)
        return 0;
    vtable = *(DWORD*)info;
    // clang-format off
    __asm {
        mov edx, vtable
        mov ecx, info
        call dword ptr [edx+0x2c]
        mov result, eax
    }
    // clang-format on
    return result;
}

// 0x000b3d00
DWORD __cdecl GameReadPedModelTable28(int model)
{
    BOOL isPed = FALSE;
    if (model >= 0 && model <= 30000)
    {
        void* info = GameGetModelInfo(model);
        // GTA SA virtual address: ped model info vtable
        if (info && *(DWORD*)info == 0x85bdc0)
            isPed = TRUE;
    }
    if (!isPed)
        return 0;
    return *(DWORD*)(*(BYTE**)GameGetModelInfo(model) + 0x28);
}

// 0x000b3d40
DWORD __cdecl GameReadPedModelTable2c(int model)
{
    BOOL isPed = FALSE;
    if (model >= 0 && model <= 30000)
    {
        void* info = GameGetModelInfo(model);
        // GTA SA virtual address: ped model info vtable
        if (info && *(DWORD*)info == 0x85bdc0)
            isPed = TRUE;
    }
    if (!isPed)
        return 0;
    return *(DWORD*)(*(BYTE**)GameGetModelInfo(model) + 0x2c);
}

// 0x000b3d80
DWORD __cdecl GameReadPedModelTable24(int model)
{
    BOOL isPed = FALSE;
    if (model >= 0 && model <= 30000)
    {
        void* info = GameGetModelInfo(model);
        // GTA SA virtual address: ped model info vtable
        if (info && *(DWORD*)info == 0x85bdc0)
            isPed = TRUE;
    }
    if (!isPed)
        return 0;
    return *(DWORD*)(*(BYTE**)GameGetModelInfo(model) + 0x24);
}

// Preserve the second lookup: its result is deliberately not null-checked again.
// 0x000b5ef0
float __cdecl GameSetModelCollisionRadius(int model, float radius)
{
    if (!GameGetModelInfo(model))
        return g_objectScaleLowerBound;
    void* info = GameGetModelInfo(model);
    BYTE* collision = 0;
    // clang-format off
    __asm {
        mov eax, info
        mov edx, [eax+0x14]
        mov collision, edx
    }
    // clang-format on
    if (!collision)
        return g_objectScaleLowerBound;
    *(float*)(collision + 0x24) = radius;
    return radius;
}

// Publish one raw DWORD at a time, preserving alias order and NaN payload bits.
// 0x000b5f50
BOOL __cdecl GameGetModelCollisionCentre(int model, CVector* centre)
{
    if (!GameGetModelInfo(model))
        return FALSE;
    void* info = GameGetModelInfo(model);
    BYTE* collision = 0;
    // clang-format off
    __asm {
        mov eax, info
        mov edx, [eax+0x14]
        mov collision, edx
    }
    // clang-format on
    if (!collision)
        return FALSE;
    *(DWORD*)&centre->x = *(DWORD*)(collision + 0x18);
    *(DWORD*)&centre->y = *(DWORD*)(collision + 0x1c);
    *(DWORD*)&centre->z = *(DWORD*)(collision + 0x20);
    return TRUE;
}

// Native exposes only AL; no meaning is assigned to individual flag bits.
// 0x000b5fe0
BYTE __stdcall GameGetModelFlagsByte(int model)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    BYTE flags = 0;
    if (info)
        flags = info[0x12];
    return flags;
}

// Native exposes AX; this reads the full overlapping two-byte field.
// 0x000b6000
WORD __stdcall GameGetModelFlagsWord(int model)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    WORD flags = 0;
    if (info)
        flags = *(WORD*)(info + 0x12);
    return flags;
}

// These helpers receive an existing backend model-info pointer, not a model ID.
// 0x000b4150
void __stdcall GameSetModelDrawDistance(void* info, float distance)
{
    *(float*)((BYTE*)info + 0x18) = distance;
}

// 0x000b4160
float __stdcall GameGetModelDrawDistance(const void* info)
{
    return *(const float*)((const BYTE*)info + 0x18);
}

// Native writes +1C before invoking the backend virtual slot. Its meaning
// remains unresolved; preserve the unchecked model lookup and callee-pop call.
// 0x000b4200
void __stdcall GameSetModelRenderObjectCall3c(int model, void* object)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx,info
        mov edx,object
        mov dword ptr [ecx+0x1c],edx
        push object
        mov edx,dword ptr [ecx]
        call dword ptr [edx+0x3c]
    }
    // clang-format on
}

// GTA SA virtual address: 0x004C4BC0; ECX=model info, initPairedModel=0.
// 0x000b4230
void __stdcall GameSetModelCollision(int model, void* collision)
{
    void* info = GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx,info
        push 0
        push collision
        mov edx,0x4c4bc0
        call edx
    }
    // clang-format on
}

// Native zero-extends the WORD, including FFFF -> 65535; lookup failure -> -1.
// 0x000b4280
DWORD __stdcall GameGetModelTxdIndex(int model)
{
    DWORD result = 0xffffffff;
    void* info = GameGetModelInfo(model);
    if (info)
    {
        // clang-format off
        __asm {
            mov edx, info
            xor eax, eax
            mov ax, [edx+0xa]
            mov result, eax
        }
        // clang-format on
    }
    return result;
}

// No null check is present in either of the following native entries.
// 0x000b42d0
void* __stdcall GameGetModelCollision(int model)
{
    void* info = GameGetModelInfo(model);
    DWORD result = 0;
    // clang-format off
    __asm {
        mov eax, info
        mov edx, [eax+0x14]
        mov result, edx
    }
    // clang-format on
    return (void*)result;
}

// 0x000b4300
WORD __stdcall GameGetModelReferenceCount(int model)
{
    const void* info = GameGetModelInfo(model);
    DWORD result = 0;
    // Native reads the backend WORD without a null guard and returns raw AX.
    // clang-format off
    __asm {
        mov edx,info
        mov bx,word ptr [edx+8]
        mov word ptr result,bx
    }
    // clang-format on
    return (WORD)result;
}

// Native preserves the first model-info pointer across the second lookup made
// by the TXD-index helper. Backend call is ECX, no added failure cleanup.
// 0x000b1c40
BOOL GameCleanupModelAndTxd(int model)
{
    void* info = GameGetModelInfo(model);
    if (!info)
        return FALSE;
    int index = (int)GameGetModelTxdIndex(model);
    // clang-format off
    __asm {
        mov ecx,info
        mov edx,0x4c4d50
        call edx
    }
    // clang-format on
    if (GameTxdGetReferenceCount(index) == 0)
    {
        GameTxdRemove(index);
        GameTxdRemoveSlot(index);
    }
    return TRUE;
}

// Clear the observed collision slot only; no destructor or release is native.
// 0x000b1070
void GameClearModelCollision(int model)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    if (info)
        *(void**)(info + 0x14) = 0;
}

// 0x000a0980
void CGame::SetWorldWeather(int weather)
{
    // GTA SA virtual addresses: 0x00c81318, 0x00c8131c, 0x00c81320.
    if (m_bClockEnabled)
        *(DWORD*)0xc81318 = weather;
    else
    {
        *(DWORD*)0xc81318 = weather;
        *(DWORD*)0xc8131c = weather;
        *(DWORD*)0xc81320 = weather;
    }
}

// 0x000a08f0
void CGame::SetWorldTime(int hour, int minute)
{
    // GTA SA virtual addresses: minute 0x00b70152, hour 0x00b70153.
    *(BYTE*)0xb70152 = (BYTE)minute;
    *(BYTE*)0xb70153 = (BYTE)hour;
    Scripting::ProcessCommand(&g_gameSetWorldTime, hour, minute);
}

// 0x000a0a20
void CGame::SetMaxStats()
{
    // clang-format off
    __asm
    {
        mov eax, 0x4399d0
        call eax
        mov eax, 0x439940
        call eax
    }
    // clang-format on
    UnFuck((void*)0x55a070, 1);
    *(BYTE*)0x55a070 = 0xc3;
}

// 0x000a0940
void CGame::LetTimeGo(char enabled)
{
    UnFuck((void*)0x52cf10, 1);
    if (enabled)
    {
        *(BYTE*)0x52cf10 = 0x56;
        m_bClockEnabled = TRUE;
    }
    else
    {
        *(BYTE*)0x52cf10 = 0xc3;
        m_bClockEnabled = FALSE;
    }
}

// GTA SA virtual address: 0x00745C70; no additional validation is native.
// 0x000b5d10
void GameSetVideoMode(DWORD mode)
{
    // clang-format off
    __asm {
        mov eax, 0x745c70
        push mode
        call eax
        pop edx
    }
    // clang-format on
}

// 0x0009fe50
void CGame::UpdateKeyCycle()
{
    DWORD now = RakNet::GetTime();
    if (!g_frameKeyCycleTick)
    {
        g_frameKeyCycleTick = now;
        return;
    }
    if ((LONG)(now - g_frameKeyCycleTick) > 30)
    {
        ++g_frameKeyCycle;
        if (g_frameKeyCycle == 5)
            g_frameKeyCycle = 0;
        g_frameKeyCycleTick = now;
    }
    *(BYTE*)0xb7356e = g_frameKeyCycle;
}

// 0x0009fed0
void CGame::Sleep(int elapsed, int limit)
{
    if (elapsed && limit)
    {
        int period = 1000 / limit;
        if (elapsed < period)
            ::Sleep((DWORD)period - (DWORD)elapsed - 1u);
    }
}

// inlined body of CGame::SetTimeScale
inline void GameApplyTimeScale(float scale)
{
    *(float*)0xb7cb5c = scale;
    *(float*)0xb7cb58 = scale;
    g_gamePatchValue1546f0 = scale * g_frameScaleMultiplier;
}

// 0x000a1a30
void CGame::ProcessFrameLimiter()
{
    DWORD now = RakNet::GetTime();
    if (!g_frameSampleTick)
    {
        *(DWORD*)0xb7cb5c = 0x3f800000;
        *(DWORD*)0xb7cb58 = 0x3f800000;
        g_gamePatchValue1546f0 = 3.0f;
        g_frameSampleTick = RakNet::GetTime();
        g_frameSleepTick = g_frameSampleTick;
        return;
    }
    UpdateKeyCycle();
    ++g_frameSampleCount;
    if ((LONG)(now - g_frameSampleTick) > 250)
    {
        LONG frames = (LONG)(g_frameSampleCount * 4u - 4u);
        g_frameScale = frames > 16 ? g_frameScaleNumerator / frames : g_frameScaleMultiplier;
        GameApplyTimeScale(g_frameScale);
        g_frameSampleTick = RakNet::GetTime();
        g_frameSampleCount = 0;
    }
    CPed* ped = GetPlayerPed();
    DWORD elapsed;
    if (ped && GetPlayerPed()->HasTaskType268())
    {
        if (*(BYTE*)0xba6794 && (DWORD)m_nFrameLimiter <= 45)
        {
            Sleep((int)(now - g_frameSleepTick), m_nFrameLimiter);
        }
        else
        {
            elapsed = now - g_frameSleepTick;
            if (elapsed && (LONG)elapsed < 22)
                ::Sleep(21u - elapsed);
        }
    }
    else
    {
        if (*(BYTE*)0xba6794)
        {
            elapsed = now - g_frameSleepTick;
            int limit = m_nFrameLimiter;
            if (elapsed && limit)
            {
                int period = 1000 / limit;
                if ((LONG)elapsed < period)
                {
                    ::Sleep((DWORD)period - elapsed - 1u);
                    g_frameSleepTick = RakNet::GetTime();
                    return;
                }
            }
        }
        else
        {
            elapsed = now - g_frameSleepTick;
            if (elapsed && (LONG)elapsed < 11)
                ::Sleep(10u - elapsed);
        }
    }
    g_frameSleepTick = RakNet::GetTime();
}

// 0x000a1bd0
void CGame::EnableHUD(BOOL enabled)
{
    if (enabled)
    {
        *(BYTE*)0xba6769 = 1;
        *(BYTE*)0xbaa3fb = 0;
    }
    else
    {
        *(BYTE*)0xba6769 = 0;
        *(BYTE*)0xbaa3fb = 1;
    }
}

// 0x000a10f0
DWORD CGame::CreateWeaponPickup(int model, int ammo, float x, float y, float z)
{
    DWORD handle;
    if (!GameIsModelLoaded(model))
    {
        Scripting::ProcessCommand(&g_gameRequestModelCommand, model);
        Scripting::ProcessCommand(&g_gameLoadModelsCommand);
        while (!GameIsModelLoaded(model))
            ::Sleep(5);
    }
    Scripting::ProcessCommand(&g_gameCreateWeaponPickupCommand, model, 4, ammo, (double)x, (double)y, (double)z, &handle);
    return handle;
}

// 0x000b3df0
int __cdecl GameCameraSphereQuery(const void* sphere)
{
    int result = 0;
    DWORD target;
    void* camera = *(void**)0xc1703c;
    if (!camera)
        return 0;
    target = g_gameVersion == 1 ? 0x7ee2d0 : 0x7ee310;
    // clang-format off
    __asm {
        push sphere
        push camera
        mov edx, target
        call edx
        pop edx
        pop edx
        mov result, eax
    }
    // clang-format on
    return result;
}

#if defined(MATCHING)
#ifndef STUB_real_3f000000
#define STUB_real_3f000000
static const DWORD real_3f000000 = 0x3f000000;
#endif
#ifndef STUB_real_3f800000
#define STUB_real_3f800000
static const DWORD real_3f800000 = 0x3f800000;
#endif
#ifndef STUB_real_3fc00000
#define STUB_real_3fc00000
static const DWORD real_3fc00000 = 0x3fc00000;
#endif
// 0x000b6110
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) BYTE __stdcall GameTestEntityLineSphere(const CVector* origin, const CVector* end, void* backend, const CVector* centre, float scale, BYTE cameraCheck)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x4c
        mov eax, dword ptr [ebp + 0x10]
        test eax, eax
        push esi
        push edi
        je Lb6252
        mov ecx, dword ptr [eax + 0x14]
        test ecx, ecx
        je Lb6252
        movsx eax, word ptr [eax + 0x22]
        xor edx, edx
        mov dword ptr [ebp - 0x4c], edx
        mov dword ptr [ebp - 0x48], edx
        mov dword ptr [ebp - 0x44], edx
        mov dword ptr [ebp - 0x40], edx
        mov dword ptr [ebp - 0x3c], edx
        mov dword ptr [ebp - 0x38], edx
        lea ecx, [ebp - 0x4c]
        mov dword ptr [ebp - 0x34], edx
        push eax
        mov dword ptr [ebp - 8], ecx
        mov dword ptr [ebp - 0x30], edx
        call GameGetModelInfo
        mov dword ptr [ebp - 4], eax
        mov dword ptr [ebp + 0x10], 0
        mov eax, dword ptr [ebp - 4]
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [ebp + 0x10], edx
        mov edi, dword ptr [ebp + 0x10]
        test edi, edi
        je Lb6252
        mov al, byte ptr [ebp + 0x1c]
        test al, al
        mov esi, dword ptr [ebp + 0x14]
        je Lb61ab
        mov ecx, dword ptr [esi + 4]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esi + 8]
        mov dword ptr [ebp - 0x14], ecx
        mov dword ptr [ebp - 0x18], eax
        mov eax, dword ptr [edi + 0x24]
        lea ecx, [ebp - 0x18]
        push ecx
        mov dword ptr [ebp - 0x10], edx
        mov dword ptr [ebp - 0xc], eax
        call GameCameraSphereQuery
        add esp, 4
        test eax, eax
        je Lb6252
    Lb61ab:
        mov eax, dword ptr [ebp + 8]
        fld dword ptr [eax]
        mov dword ptr [ebp - 0x2c], 0
        fsub dword ptr [esi]
        mov dword ptr [ebp - 0x28], 0
        mov dword ptr [ebp - 0x24], 0
        lea edx, [ebp - 0x2c]
        fstp dword ptr [ebp - 0x4c]
        mov dword ptr [ebp + 0x1c], edx
        fld dword ptr [eax + 4]
        fsub dword ptr [esi + 4]
        fstp dword ptr [ebp - 0x48]
        fld dword ptr [eax + 8]
        mov eax, dword ptr [ebp + 0xc]
        fsub dword ptr [esi + 8]
        fstp dword ptr [ebp - 0x44]
        fld dword ptr [eax]
        fsub dword ptr [esi]
        fstp dword ptr [ebp - 0x3c]
        fld dword ptr [eax + 4]
        fsub dword ptr [esi + 4]
        fstp dword ptr [ebp - 0x38]
        fld dword ptr [eax + 8]
        fsub dword ptr [esi + 8]
        fstp dword ptr [ebp - 0x34]
        fld dword ptr [edi + 0x24]
        fcom dword ptr [real_3f000000]
        fnstsw ax
        test ah, 5
        jp Lb6218
        fstp st(0)
        fld dword ptr [real_3f000000]
        jmp Lb6225
    Lb6218:
        fcom dword ptr [real_3f800000]
        fnstsw ax
        test ah, 5
        jp Lb622b
    Lb6225:
        fmul dword ptr [real_3fc00000]
    Lb622b:
        fmul dword ptr [ebp + 0x18]
        fstp dword ptr [ebp - 0x20]
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp - 8]
        mov edx, 0x417470
        call edx
        pop edx
        pop edx
        mov byte ptr [g_gameLineSphereResult], al
        mov al, byte ptr [g_gameLineSphereResult]
        pop edi
        pop esi
        mov esp, ebp
        pop ebp
        ret 0x18
    Lb6252:
        pop edi
        xor al, al
        pop esi
        mov esp, ebp
        pop ebp
        ret 0x18
    }
    // clang-format on
}
#else
// 0x000b6110
BYTE __stdcall GameTestEntityLineSphere(const CVector* origin, const CVector* end, void* backend, const CVector* centre, float scale, BYTE cameraCheck)
{
    struct Sphere
    {
        CVector centre;
        float radius;
    };
    struct ColSphere
    {
        CVector centre;
        float radius;
        BYTE surface, piece, lighting, light;
    };
    if (!backend || !*(void**)((BYTE*)backend + 0x14))
        return false;
    float line[8];
    float* pLine = line;
    memset(line, 0, sizeof(line));
    void* modelInfo = GameGetModelInfo(*(short*)((BYTE*)backend + 0x22));
    BYTE* collision = 0;
    // clang-format off
    __asm
    {
        mov eax, modelInfo
        mov edx, [eax+0x14]
        mov collision, edx
    }
    // clang-format on
    if (!collision)
        return false;
    ColSphere sphere;
    Sphere cameraSphere;
    if (cameraCheck)
    {
        cameraSphere.centre.x = centre->x;
        cameraSphere.centre.y = centre->y;
        cameraSphere.centre.z = centre->z;
        cameraSphere.radius = *(float*)(collision + 0x24);
        if (!GameCameraSphereQuery(&cameraSphere))
            return false;
    }
    line[0] = origin->x - centre->x;
    sphere.centre.x = 0;
    sphere.centre.y = 0;
    sphere.centre.z = 0;
    ColSphere* pSphere = &sphere;
    line[1] = origin->y - centre->y;
    line[2] = origin->z - centre->z;
    line[4] = end->x - centre->x;
    line[5] = end->y - centre->y;
    line[6] = end->z - centre->z;
    float radius = *(float*)(collision + 0x24);
    if (radius < 0.5f)
        radius = 0.5f;
    if (radius < 1.0f)
        radius *= 1.5f;
    sphere.radius = radius * scale;
    // clang-format off
    __asm
    {
        push pSphere
        push pLine
        mov edx, 0x417470
        call edx
        pop edx
        pop edx
        mov g_gameLineSphereResult, al
    }
    // clang-format on
    return g_gameLineSphereResult;
}
#endif

// 0x000a0170
CObject* CGame::NewObject(int model, float x, float y, float z, CVector rotation, float drawDistance, BYTE firstHour, BYTE lastHour)
{
    return new CObject(model, x, y, z, rotation, drawDistance, 0, firstHour, lastHour);
}

// 0x000a0ad0
void CGame::ReleaseAnimation(const char* name)
{
    if (Scripting::ProcessCommand(&g_gameIsAnimationLoadedCommand, name))
        Scripting::ProcessCommand(&g_gameReleaseAnimationCommand, name);
}

// 0x000a0b00
void CGame::EnableRadar(BOOL enabled)
{
    // GTA SA virtual address: radar-disable byte.
    *(BYTE*)0xbaa3fb = enabled == 0;
}

// 0x000a0d20
void CGame::UpdateFarClippingPlane()
{
    EntityBackendPrefix* ped = (EntityBackendPrefix*)GameFindLocalPed();
    if (ped)
    {
        DWORD interior;
        Scripting::ProcessCommand(&g_gameCurrentInteriorCommand, &interior);
        if ((BYTE)interior == 0)
        {
            g_gameFarClipDistance = g_gameFarClipBase - ped->matrix->position.z * 2.0f;
            if (g_gameFarClipDistance < g_gameFarClipMinimum)
                g_gameFarClipDistance = g_gameFarClipMinimum;
        }
        else
            g_gameFarClipDistance = 400.0f;
    }
    else
        g_gameFarClipDistance = g_gameFarClipBase;
}

// 0x000a0dc0
const char* CGame::GetWeaponName(int weapon)
{
    switch (weapon)
    {
        case 1:
            return g_gameWeaponName01;
        case 2:
            return g_gameWeaponName02;
        case 3:
            return g_gameWeaponName03;
        case 4:
            return g_gameWeaponName04;
        case 5:
            return g_gameWeaponName05;
        case 6:
            return g_gameWeaponName06;
        case 7:
            return g_gameWeaponName07;
        case 8:
            return g_gameWeaponName08;
        case 9:
            return g_gameWeaponName09;
        case 10:
        case 11:
            return g_gameWeaponName10;
        case 12:
        case 13:
            return g_gameWeaponName12;
        case 14:
            return g_gameWeaponName14;
        case 15:
            return g_gameWeaponName15;
        case 16:
            return g_gameWeaponName16;
        case 17:
            return g_gameWeaponName17;
        case 18:
            return g_gameWeaponName18;
        case 19:
        case 20:
        case 21:
        case 44:
        case 45:
        case 47:
        case 48:
        case 50:
        case 51:
        case 52:
            return g_pedEmptyDanceAnimation;
        case 22:
            return g_gameWeaponName22;
        case 23:
            return g_gameWeaponName23;
        case 24:
            return g_gameWeaponName24;
        case 25:
            return g_gameWeaponName25;
        case 26:
            return g_gameWeaponName26;
        case 27:
            return g_gameWeaponName27;
        case 28:
            return g_gameWeaponName28;
        case 29:
            return g_gameWeaponName29;
        case 30:
            return g_gameWeaponName30;
        case 31:
            return g_gameWeaponName31;
        case 32:
            return g_gameWeaponName32;
        case 33:
            return g_gameWeaponName33;
        case 34:
            return g_gameWeaponName34;
        case 35:
            return g_gameWeaponName35;
        case 36:
            return g_gameWeaponName36;
        case 37:
            return g_gameWeaponName37;
        case 38:
            return g_gameWeaponName38;
        case 39:
            return g_gameWeaponName39;
        case 40:
            return g_gameWeaponName40;
        case 41:
            return g_gameWeaponName41;
        case 42:
            return g_gameWeaponName42;
        case 43:
            return g_gameWeaponName43;
        case 46:
            return g_gameWeaponName46;
        case 49:
            return g_gameWeaponName49;
        case 53:
            return g_gameWeaponName53;
        case 54:
            return g_gameWeaponName54;
        default:
            return g_pedEmptyDanceAnimation;
    }
}

// 0x000a11d0
void CGame::Restart()
{
    // GTA SA virtual addresses: restart flags and three no-argument backend calls.
    *(BYTE*)0xba67a5 = 1;
    *(BYTE*)0xba67a6 = 1;
    // clang-format off
    __asm
    {
        mov edx, 0x53c550
        call edx
        mov edx, 0x561aa0
        call edx
        mov edx, 0x53c680
        call edx
    }
    // clang-format on
    *(BYTE*)0xba6831 = 1;
}

// 0x000a1250
void CGame::SetNumberOfIntroTextLinesThisFrame(WORD value)
{
    *(WORD*)0xa44b68 = value;
}

// 0x000a1590
int CGame::GetTimer()
{
    return *(int*)0xb7cb84;
}

// 0x000a19e0
BOOL CGame::UsingGamepad()
{
    return *(BYTE*)0xba6818 != 0;
}

// 0x0009ff00
inline BYTE CGame::FindFreePlayerSlot()
{
    for (BYTE player = 2; player != 210; player++)
    {
        if (g_gameUsedPlayerSlots[player] != 1)
            return player;
    }
    return 0;
}

// 0x0009ff50
CPed* CGame::CreatePed(int model, float x, float y, float z, float rotation, DWORD, BOOL playerFlag)
{
    BYTE slot = FindFreePlayerSlot();
    if (!slot)
        return 0;
    CPed* ped = new CPed(slot, model, x, y, z, rotation);
    if (ped && ped->m_pGamePed)
    {
        g_gameUsedPlayerSlots[slot] = 1;
        if (playerFlag)
            GameSetPlayerFlag(slot, 1);
        else
            GameSetPlayerFlag(slot, 0);
    }
    // Native returns an allocated wrapper even when its GTA backend is null.
    return ped;
}

// 0x0009fea0
void CGame::SetTimeScale(float scale)
{
    *(float*)0xb7cb5c = scale;
    *(float*)0xb7cb58 = scale;
    g_gamePatchValue1546f0 = scale * g_frameScaleMultiplier;
}

// 0x0009ff30
BYTE CGame::CountUsedPlayerSlots()
{
    BYTE count = 0;
    const BOOL* slot = g_gameUsedPlayerSlots + 2;
    int remaining = 208;
    do
    {
        if (*slot == 1)
            ++count;
        ++slot;
    }
    while (--remaining);
    return count;
}

// 0x000a0120
void CGame::SetEightByteName(const char* name)
{
    if (name && *name && strlen(name) <= 8)
        GameSetEightByteName(name);
}

// 0x000a0150
BOOL CGame::DeleteEntity(CEntity* entity)
{
    if (entity)
    {
        delete entity;
        return TRUE;
    }
    return FALSE;
}

// 0x000a0210
int CGame::GetWeaponModel(int weapon)
{
    return GameGetWeaponModel(weapon);
}

// 0x000a0220
BOOL CGame::IsKeyPressed(int key)
{
    KeyPad* keys = KeyStuff::GetInternalKeys();
    return *((WORD*)keys + key) != 0;
}

// 0x000a0870
BOOL CGame::LoadModelNow(int model)
{
    DWORD offset = (DWORD)model * 20;
    if (model > 20000 || model < 0)
        return TRUE;
    if (Scripting::ProcessCommand(&g_gameModelAvailableCommand, model))
        return TRUE;
    // GTA SA virtual addresses: request/load are direct cdecl backends here.
    // clang-format off
    __asm
    {
        push 2
        push model
        mov edx, 0x4087e0
        call edx
        pop edx
        pop edx
        push 0
        mov edx, 0x40ea10
        call edx
        pop edx
    }
    // clang-format on
    if (*(BYTE*)(0x8e4cd0 + offset) == 1)
    {
        if (*(BYTE*)(0x8e4cc6 + offset) & 2)
        {
            // clang-format off
            __asm
            {
                push model
                mov edx, 0x409c10
                call edx
                pop edx
                push model
                mov edx, 0x409c70
                call edx
                pop edx
            }
            // clang-format on
        }
        return TRUE;
    }
    return FALSE;
}

// 0x000a09a0
DWORD CGame::GetWeather()
{
    // GTA SA virtual address: raw weather DWORD.
    return *(DWORD*)0xc81318;
}

// 0x000a09b0
BYTE CGame::GetFrontendByteBA6769()
{
    return *(BYTE*)0xba6769;
}

// 0x000a09d0
BOOL CGame::IsFrontendFlagBA6794Set()
{
    // GTA SA virtual address: frontend flag, normalized to BOOL.
    return *(BYTE*)0xba6794 != 0;
}

// 0x000a09e0
void CGame::SetFrontendFlagBA6794()
{
    // GTA SA virtual address: native writes exactly one byte.
    *(BYTE*)0xba6794 = 1;
}

// 0x000a1570
void CGame::SetTimer(DWORD value)
{
    if (m_bClockEnabled)
        return;
    // GTA SA virtual address: native timer word, upper two bits stripped.
    *(DWORD*)0xb7cb84 = value & 0x3fffffff;
    g_gameTimerOverridden = 1;
}

// 0x000a15a0
DWORD CGame::GetBackendWordB71804()
{
    return *(DWORD*)0xb71804;
}

// Eight bytes are read by the native getter; the wrapper also permits8 chars
// plus the terminating NUL. Longer native-helper overflow adjacency is unproven.

// 0x000a3ed0
void GameSetEightByteName(const char* name)
{
    memset(g_gameEightByteName, 0, 8);
    strcpy(g_gameEightByteName, name);
}

// 0x000a3f00
bool GameCopyEightByteName(void* output)
{
    memset(output, 0, 8);
    memcpy(output, g_gameEightByteName, 8);
    return true;
}

// 0x000a15b0
void CGame::ApplyPreviewAnimation(DWORD first, DWORD second, BOOL useVehicle, int model, DWORD color)
{
    CVehicle* vehicle = 0;
    memset(g_gamePreviewPed, 0, sizeof(g_gamePreviewPed));
    // GTA SA virtual address: native permanent39-byte NOP patch, no restoration.
    UnFuck((void*)0x4e7529, 39);
    memset((void*)0x4e7529, 0x90, 39);
    BYTE* local = (BYTE*)GameFindLocalPed();
    if (useVehicle && model >= 400 && model < 612)
    {
        vehicle = new CVehicle(model, 0, 0, 0, 0, 0, 0);
        // Native does not handle a failed allocation before this call.
        vehicle->SetColor((int)color, -1);
        vehicle->Remove();
        // Native aliases within the same preview-ped storage, not new globals.
        // samp.dll RVAs: vehicle pointer0018f124, flags0018f004.
        g_gamePreviewPed[0x58c / 4] = (DWORD)vehicle->m_pGameVehicle;
        g_gamePreviewPed[0x46c / 4] |= 0x100;
    }
    if (local)
    {
        BYTE* intelligence = *(BYTE**)(local + 0x480);
        // clang-format off
        // GTA SA virtual address: thiscall backend(receiver,A4,first,second).
        __asm {
            mov ecx,intelligence
            mov eax,[ecx]
            lea ecx,[eax + 0x21c]
            push second
            push first
            push 0a4h
            mov edx,4e71e0h
            call edx
        }
        // clang-format on
    }
    if (vehicle)
        delete vehicle;
}

// 0x000a7720
void GameFreeModelInfo(int model)
{
    void* info = g_gameModelInfoTable[model];
    if (info)
    {
        free(info);
        g_gameModelInfoTable[model] = 0;
    }
}

// 0x000a0d00
BYTE CGame::GetCurrentInterior()
{
    DWORD interior;
    Scripting::ProcessCommand(&g_gameCurrentInteriorCommand, &interior);
    return (BYTE)interior;
}
