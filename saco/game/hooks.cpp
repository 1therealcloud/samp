#include "main.h"
#include "game/hooks.h"

#include "cmdprocs.h"
#include "exceptions.h"
#include "game/aimstuff.h"
#include "game/animation.h"
#include "game/building_removal.h"
#include "game/game.h"
#include "game/keystuff.h"
#include "game/modelfile.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/scripting.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "net/actorpool.h"
#include "net/gangzonepool.h"
#include "net/localplayer.h"
#include "net/menupool.h"
#include "net/netgame.h"
#include "net/pickuppool.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"

#include <stdlib.h>
#include <string.h>

// 0x00151950
char g_gameEightByteName[9] = "SAMP03";
// 0x0015195c
BYTE* g_aimInternalCameraMode = (BYTE*)0xb6f1a8;
// 0x00151960
BYTE* g_clientCrashPedContext = (BYTE*)0xb7cd74; // GTA SA virtual address.
// 0x00151964
WORD* g_hookCameraModeWord = (WORD*)0xb6f858;
// 0x00151968
DWORD* g_hookUnusedAddress = (DWORD*)0xb6b990;
// 0x0015196c
float g_gameFarClipDistance = 1400.0f;
// 0x00151970
WORD g_hookFaultPlayerId = 0xffff;
// 0x00151974
BYTE GameProcess_HookJmpCode[6] = {0xff, 0x25, 0xd1, 0xbe, 0x53, 0x00};
// 0x0015197c
BYTE g_gameHookJump0015197c[7] = {0xff, 0x25, 0xbb, 0x19, 0x69, 0x00, 0x90};
// 0x00151984
BYTE g_gameHookJump00151984[7] = {0xff, 0x25, 0xba, 0xb8, 0x63, 0x00, 0x90};
// 0x0015198c
BYTE g_gameHookJump0015198c[7] = {0xff, 0x25, 0x79, 0x4a, 0x58, 0x00, 0x90};
// 0x00151994
BYTE g_gameHookJump00151994[7] = {0xff, 0x25, 0xaa, 0x85, 0x43, 0x00, 0x90};
// 0x0015199c
BYTE AddVehicleHook_HookJmpCode[6] = {0xff, 0x25, 0x33, 0x14, 0x42, 0x00};
// 0x001519a4
BYTE SetFarClip_HookJmpCode[9] = {0xff, 0x25, 0x61, 0x36, 0x53, 0x00, 0x90, 0x90, 0x90};
// 0x001519b0
BYTE g_gameHookJump001519b0[7] = {0xff, 0x25, 0xf1, 0xc8, 0x53, 0x00, 0x90};
// 0x001519b8
BYTE g_gameHookJump001519b8[6] = {0xff, 0x25, 0xbc, 0x5a, 0x4b, 0x00};
// 0x001519c0
BYTE VehicleAudio_HookJmpCode[10] = {0xff, 0x25, 0x74, 0x22, 0x50, 0x00, 0x90, 0x90, 0x90, 0x90};
// 0x001519cc
BYTE GenTaskAlloc_HookJmpCode[6] = {0xff, 0x25, 0x61, 0x38, 0x4c, 0x00};
// 0x001519d4
BYTE g_gameHookJump001519d4[9] = {0xff, 0x25, 0x43, 0x00, 0x6a, 0x00, 0x90, 0x90, 0x90};
// 0x001519e0
BYTE PedSay_HookJmpCode[7] = {0xff, 0x25, 0xd8, 0xff, 0x5e, 0x00, 0x90};
// 0x001519e8
BYTE g_gameHookJump001519e8[6] = {0xff, 0x25, 0x1b, 0x8b, 0x73, 0x00};
// 0x001519f0
BYTE g_gameHookJump001519f0[6] = {0xff, 0x25, 0x5b, 0x88, 0x73, 0x00};
// 0x001519f8
BYTE g_gameHookJump001519f8[7] = {0xff, 0x25, 0x36, 0xa0, 0x63, 0x00, 0x90};
// 0x00151a00
BYTE g_gameHookJump00151a00[7] = {0xff, 0x25, 0x77, 0xab, 0x5e, 0x00, 0x90};
// 0x00151a08
BYTE g_gameHookJump00151a08[8] = {0xff, 0x25, 0x39, 0x88, 0x4c, 0x00, 0x90, 0x90};
// 0x00151a10
BYTE g_gameHookJump00151a10[10] = {0xff, 0x25, 0x34, 0x39, 0x4d, 0x00, 0x90, 0x90, 0x90, 0x90};
// 0x00151a1c
BYTE g_gameHookJump00151a1c[7] = {0xff, 0x25, 0x09, 0x46, 0x4d, 0x00, 0x90};
// 0x00151a24
BYTE g_gameHookJump00151a24[7] = {0xff, 0x25, 0xe5, 0x42, 0x4d, 0x00, 0x90};
// 0x00151a2c
BYTE g_gameHookJump00151a2c[6] = {0xff, 0x25, 0x29, 0x3b, 0x4d, 0x00};
// 0x00151a34
BYTE g_gameHookJump00151a34[6] = {0xff, 0x25, 0x21, 0xc7, 0x59, 0x00};
// 0x00151a3c
BYTE g_gameHookJump00151a3c[7] = {0xff, 0x25, 0x84, 0x80, 0x53, 0x00, 0x90};
// 0x00151a44
BYTE g_gameHookJump00151a44[9] = {0xff, 0x25, 0xa6, 0x34, 0x55, 0x00, 0x90, 0x90, 0x90};
// 0x00151a50
BYTE g_gameHookJump00151a50[6] = {0xff, 0x25, 0x33, 0x34, 0x4b, 0x00};
// 0x00151a58
BYTE g_gameHookJump00151a58[8] = {0xff, 0x25, 0xc6, 0x84, 0x6d, 0x00, 0x90, 0x90};
// 0x00151a60
BYTE g_gameCustomModelHookJump[6] = {0xff, 0x25, 0xd7, 0x87, 0x40, 0x00};
// 0x00151a68
BYTE g_gameHookJump00151a68[6] = {0xff, 0x25, 0xdb, 0x74, 0x56, 0x00};
// 0x00151a6e
BYTE g_hookHudAspectFix = 1;
float* g_hookHudRadarX = (float*)0x866b74;
float* g_hookHudRadarY = (float*)0x866b78;
// 0x00151a70
BYTE g_hookPedRestoreA[8] = {0xd9, 0x96, 0x5c, 0x05, 0x00, 0x00, 0x00, 0x00};
// 0x00151a78
BYTE g_hookPedRestoreC[6] = {0xd9, 0x9e, 0x5c, 0x05, 0x00, 0x00};
// 0x00151a80
BYTE g_hookPedRestoreD[6] = {0xd9, 0x9e, 0x5c, 0x05, 0x00, 0x00};
// 0x00151a88
BYTE g_hookPedRestoreB[8] = {0xd9, 0x96, 0x5c, 0x05, 0x00, 0x00, 0x00, 0x00};
// 0x00151a90
BYTE g_hookPedRemoteRestore[8] = {0xe8, 0x17, 0x88, 0xff, 0xff, 0x00, 0x00, 0x00};
// 0x00151a98
BYTE bytePatchRadioForPlayer[5] = {0xe8, 0x9f, 0x37, 0xff, 0xff};
// 0x00151aa0
DWORD g_hookExitTaskArgument = 0xffffffff;
// 0x00151aa4
DWORD g_hookAnimationContinueA = 0x4d3aaa;
// 0x00151aa8
DWORD g_hookAnimationContinueB = 0x4d4617;
// 0x00151aac
DWORD g_hookCapture00151AAC = 0x4d4417;
// 0x00151ab0
DWORD g_hookCapture00151AB0 = 0x4d3b30;
// 0x00151ab4
WORD g_hookCapture00151AB4 = 0xffff;
// 0x00151ab8
DWORD g_hookKeepBuffer = 1;
// 0x00151abc
DWORD g_hookAllocateFunction = 0x7fb270;
// 0x00151ac0
WORD g_hookUnusedPlayerId = 0xffff;
// 0x00151ac4
WORD g_hookCapture00151AC4 = 0xffff;
// 0x00151ac8
BYTE g_hookRenderRestore[3] = {0xff, 0x52, 0x20};
// 0x00151acc
BYTE g_hookObjectRestore[5] = {0xe8, 0x3c, 0xff, 0xff, 0xff};
// 0x00151ad4
DWORD g_hookPatchOverride151AD4[3] = {0x0, 0x0, 0x41700000};
// 0x00151ae0
BYTE g_hookRestore5543C0[22] = {0x8b, 0xce, 0xe8, 0x79, 0x1, 0xfe, 0xff, 0x84, 0xc0, 0x74, 0xb5, 0x8b, 0xce, 0xe8, 0xe, 0xb7, 0x1c, 0x0, 0x84, 0xc0, 0x75, 0xaa};
// 0x00151af8
WORD g_hookRestore5543DC = 0x4774;
// 0x00151afc
WORD g_hookDamagePlayerId = 0xffff;
// 0x00151b00
WORD g_hookUnusedVehicleId = 0xffff;
// 0x00151b04
float g_hookUnusedScale = 0.02f;
// 0x00151b08
float g_hookUnusedRange = 60.0f;
// 0x00151b0c
WORD g_hookSirenVehicleId = 0xffff;
// 0x0018e540
DWORD g_hookCapture0018E540 = 0;
// 0x0018e544
DWORD g_hookCapture0018E544 = 0;
// 0x0018e548
DWORD g_hookCapture0018E548 = 0;
// 0x0018e54c
DWORD g_hookCapture0018E54C = 0;
// 0x0018e550
DWORD g_hookExitTask = 0;
// 0x0018e554
DWORD g_unused18E554 = 0;
// 0x0018e558
DWORD g_unused18E558 = 0;
// 0x0018e55c
DWORD g_unused18E55C = 0;
// 0x0018e560
DWORD g_hookCollisionPed = 0;
// 0x0018e564
DWORD g_hookCapture0018E564 = 0;
// 0x0018e568
WORD g_hookEventVehicleId = 0;
// 0x0018e56c
GameEntityCollisionShape g_hookCollisionSecond = {0};
// 0x0018e580
DWORD g_hookTrailerBackend = 0;
// 0x0018e584
DWORD g_hookAnimationClump = 0;
// 0x0018e588
DWORD g_hookCapture0018E588 = 0;
// 0x0018e58c
DWORD g_hookCapture0018E58C = 0;
// 0x0018e590
PedBulletData g_hookBulletHitData = {0};
// 0x0018e5bc
DWORD g_hookQuitDeadline = 0;
// 0x0018e5c0
int opt1 = 0;
// 0x0018e5c4
DWORD g_hookCapture0018E5C4 = 0;
// 0x0018e5c8
WORD g_hookSavedCameraModeWord = 0;
// 0x0018e5cc
DWORD g_hookMenuTextResult = 0;
// 0x0018e5d0
int opt3 = 0;
// 0x0018e5d4
CVehiclePool* g_hookEventVehiclePool = 0;
// 0x0018e5d8
DWORD g_hookCapture0018E5D8 = 0;
// 0x0018e5e0
char s2[512] = {0};
// 0x0018e7e0
DWORD dwUnused18E7E0 = 0;
// 0x0018e7e4
DWORD g_hookCapture0018E7E4[3] = {0};
// 0x0018e7f0
WORD g_hookTrailerId = 0;
// 0x0018e7f4
CRemotePlayer* g_hookSurfingRemote = 0;
// 0x0018e7f8
DWORD g_hookPickupBackend = 0;
// 0x0018e7fc
CVehiclePool* g_hookTrailerPool = 0;
// 0x0018e800
CVector g_hookAimRayTarget = {0};
// 0x0018e80c
DWORD g_hookCapture0018E80C = 0;
// 0x0018e810
DWORD g_hookVehicleProcess = 0;
// 0x0018e814
DWORD g_hookCapture0018E814 = 0;
// 0x0018e818
DWORD g_hookCapture0018E818 = 0;
// 0x0018e81c
CVehicle* g_hookEnterVehicle = 0;
// 0x0018e820
DWORD g_unused18E820 = 0;
// 0x0018e824
CRemotePlayer* g_hookFaultRemotePlayer = 0;
// 0x0018e828
CMatrix g_hookBulletInverseMatrix = {0};
// 0x0018e868
CVehicle* g_hookExitVehicle = 0;
// 0x0018e86c
DWORD g_hookCapture0018E86C = 0;
// 0x0018e870
DWORD g_unused18E870 = 0;
// 0x0018e874
DWORD g_hookCapture0018E874 = 0;
// 0x0018e878
CMatrix g_hookAimOffsetMatrix = {0};
// 0x0018e8b8
DWORD g_hookRecordReturn18E8B8 = 0;
// 0x0018e8bc
DWORD g_unused18E8BC = 0;
// 0x0018e8c0
DWORD g_hookPedControlField540 = 0;
// 0x0018e8c4
DWORD g_unused18E8C4 = 0;
// 0x0018e8c8
DWORD g_hookCapture0018E8C8 = 0;
// 0x0018e8cc
DWORD g_hookVehicleLeanTarget = 0;
// 0x0018e8d0
DWORD g_hookControlVehicle = 0;
// 0x0018e8d4
DWORD g_hookCapture0018E8D4 = 0;
// 0x0018e8d8
DWORD g_unused18E8D8 = 0;
// 0x0018e8dc
DWORD g_unused18E8DC = 0;
// 0x0018e8e0
DWORD g_hookSavedMatrix[16] = {0};
// 0x0018e920
DWORD g_unused18E920 = 0;
// 0x0018e924
DWORD g_hookCapture0018E924 = 0;
// 0x0018e928
DWORD g_hookCapture0018E928 = 0;
// 0x0018e92c
DWORD g_hookCapture0018E92C = 0;
// 0x0018e930
DWORD g_unused18E930 = 0;
// 0x0018e934
DWORD g_hookVehicleKeys = 0;
// 0x0018e938
BYTE g_hookVehicleStatus = 0;
// 0x0018e940
char s[256] = {0};
// 0x0018ea40
CVector g_hookAimRayOrigin = {0};
// 0x0018ea4c
char* vt = 0;
// 0x0018ea50
int opt4 = 0;
// 0x0018ea54
DWORD g_hookVehicleVtable = 0;
// 0x0018ea58
BYTE g_hookSavedCameraMode = 0;
// 0x0018ea60
CMatrix g_hookBulletOrthoMatrix = {0};
// 0x0018eaa0
DWORD g_hookCapture0018EAA0 = 0;
// 0x0018eaa4
DWORD g_hookCapture0018EAA4 = 0;
// 0x0018eaa8
DWORD g_hookCapture0018EAA8 = 0;
// 0x0018eaac
DWORD g_hookCapture0018EAAC = 0;
// 0x0018eab0
DWORD g_hookCapture0018EAB0 = 0;
// 0x0018eab4
DWORD g_hookSavedSpeed[3] = {0};
// 0x0018eac0
GameEntityCollisionShape g_hookCollisionFirst = {0};
// 0x0018ead8
CMatrix g_hookMountedMatrix = {0};
// 0x0018eb18
CLocalPlayer* g_hookEventLocalPlayer = 0;
// 0x0018eb1c
DWORD g_hookCapture0018EB1C = 0;
// 0x0018eb20
DWORD g_hookVehicleLean = 0;
// 0x0018eb24
DWORD g_hookHornVehicle = 0;
// 0x0018eb28
DWORD g_unused18EB28 = 0;
// 0x0018eb2c
DWORD g_hookRandomReturn = 0;
// 0x0018eb30
CMatrix g_hookExitMatrix = {0};
// 0x0018eb70
DWORD g_hookCapture0018EB70 = 0;
// 0x0018eb74
DWORD g_hookCapture0018EB74 = 0;
// 0x0018eb78
DWORD g_hookCapture0018EB78 = 0;
// 0x0018eb7c
CVector g_hookAdjustedShotPoint = {0};
// 0x0018eb88
DWORD g_hookAnimationLocalClump = 0;
// 0x0018eb8c
DWORD g_hookCapture0018EB8C = 0;
// 0x0018eb90
DWORD g_hookAnimationPed = 0;
// 0x0018eb98
DWORD g_gamePreviewPed[488] = {0};
// 0x0018f338
DWORD g_hookCapture0018F338 = 0;
// 0x0018f33c
DWORD g_hookCapture0018F33C = 0;
// 0x0018f340
DWORD g_hookCapture0018F340 = 0;
// 0x0018f344
DWORD g_hookCapture0018F344 = 0;
// 0x0018f348
DWORD g_hookCapture0018F348 = 0;
// 0x0018f34c
DWORD g_hookCapture0018F34C = 0;
// 0x0018f350
DWORD g_hookCapture0018F350 = 0;
// 0x0018f354
DWORD g_hookCapture0018F354 = 0;
// 0x0018f358
DWORD g_hookCapture0018F358 = 0;
// 0x0018f35c
DWORD g_hookCapture0018F35C = 0;
// 0x0018f360
DWORD g_hookCapture0018F360 = 0;
// 0x0018f364
DWORD g_hookCapture0018F364 = 0;
// 0x0018f368
DWORD g_hookCapture0018F368 = 0;
// 0x0018f36c
DWORD g_unused18F36C = 0;
// 0x0018f370
DWORD g_unused18F370 = 0;
// 0x0018f374
DWORD g_unused18F374 = 0;
// 0x0018f378
CPlayerPool* g_hookFaultPlayerPool = 0;
// 0x0018f37c
DWORD g_hookCapture0018F37C = 0;
// 0x0018f380
DWORD g_hookCapture0018F380 = 0;
// 0x0018f388
char g_gameFrameNodeError[256] = {0};
// 0x0018f488
DWORD g_unused18F488 = 0;
// 0x0018f48c
DWORD g_hookCapture0018F48C = 0;
// 0x0018f490
DWORD g_hookCapture0018F490 = 0;
// 0x0018f494
DWORD g_unused18F494 = 0;
// 0x0018f498
DWORD g_gameVersionAddressA = 0;
// 0x0018f49c
DWORD g_gameVersionAddressB = 0;
// 0x0018f4a0
BOOL bUsePassenger = FALSE;
// 0x0018f4a4
DWORD g_pedVehicleEntryFlag = 0;
// 0x0018f4a8
DWORD g_hookIgnoreNextExit = 0;
// 0x0018f4ac
BYTE g_hookSavedPlayer = 0;
// 0x0018f4b0
DWORD g_hookCameraPed = 0;
// 0x0018f4b4
BYTE g_hookPlayerIndex = 0;
// 0x0018f4b8
DWORD dwRGBARadar = 0;
// 0x0018f4bc
DWORD dwStackFrame = 0;
// 0x0018f4c0
DWORD g_hookPedControlThis = 0;
// 0x0018f4c4
DWORD g_hookAnimationReturn = 0;
// 0x0018f4c8
DWORD g_hookRadarIndex = 0;
// 0x0018f4cc
DWORD g_hookCheatFunction = 0;
// 0x0018f4d0
DWORD g_hookGate18F4D0 = 0;
// 0x0018f4d4
BOOL bVehicleProcessControlLocal = FALSE;
// 0x0018f4d8
DWORD dwPedDamagePed = 0;
// 0x0018f4dc
DWORD dwPedDamage1 = 0;
// 0x0018f4e0
DWORD dwIgnoreDamage = 0;
// 0x0018f4e4
DWORD g_unused18F4E4 = 0;
// 0x0018f4e8
DWORD g_unused18F4E8 = 0;
// 0x0018f4ec
DWORD g_hookAnimationType = 0;
// 0x0018f4f0
DWORD g_hookQueuedAnimationGroup = 0;
// 0x0018f4f4
DWORD g_hookQueuedAnimationId = 0;
// 0x0018f4f8
DWORD g_hookQueuedAnimationBlend = 0;
// 0x0018f4fc
DWORD g_unused18F4FC = 0;
// 0x0018f500
DWORD g_unused18F500 = 0;
// 0x0018f504
DWORD g_hookHudScaleX = 0;
// 0x0018f508
DWORD g_hookHudScaleY = 0;
// 0x0018f50c
float g_hookHudWidth = 0;
// 0x0018f510
float g_hookHudHeight = 0;
// 0x0018f514
BYTE g_hookHudScaled = 0;
BYTE g_hookCameraHudPrepared = 0;
// 0x0018f518
DWORD g_unused18F518 = 0;
// 0x0018f51c
DWORD g_hookWeaponResult = 0;
// 0x0018f520
DWORD g_hookRestoreSkills = 0;
// 0x0018f524
DWORD g_hookLocalPedControl = 0;
// 0x0018f528
DWORD g_hookRestoreKeys = 0;
// 0x0018f52c
DWORD g_hookHornArgument = 0;
// 0x0018f530
DWORD g_hookHornThis = 0;
// 0x0018f534
BYTE g_hookHornStatus = 0;
// 0x0018f538
DWORD g_hookDamageResponse = 0;
// 0x0018f53c
DWORD g_hookDamagePed = 0;
// 0x0018f540
DWORD g_hookRenderEsi = 0;
// 0x0018f544
DWORD g_hookRenderEbx = 0;
// 0x0018f548
DWORD g_hookAnimationGroup = 0;
// 0x0018f54c
DWORD g_hookAnimationId = 0;
// 0x0018f550
DWORD g_hookAnimationBlend = 0;
// 0x0018f554
DWORD g_unused18F554 = 0;
// 0x0018f558
DWORD g_hookCapture0018F558 = 0;
// 0x0018f55c
DWORD g_hookCapture0018F55C = 0;
// 0x0018f560
DWORD g_hookCachedBuffer = 0;
// 0x0018f564
void* g_devicePlateTexture = 0;
// 0x0018f568
DWORD g_hookFreedBuffer = 0;
// 0x0018f56c
DWORD g_gameHookFarClipReturn = 0;
// 0x0018f570
DWORD g_hookSavedEsi = 0;
// 0x0018f574
DWORD g_hookMaterialBackend = 0;
// 0x0018f578
CObject* g_hookObjectDrawWrapper = 0;
// 0x0018f57c
CPlayerPool* g_hookMaterialPlayerPool = 0;
// 0x0018f580
DWORD g_hookMaterialReturn = 0;
// 0x0018f584
WORD g_clientCrashLastRenderedObject = 0;
// 0x0018f588
DWORD g_unused18F588 = 0;
// 0x0018f58c
DWORD g_unused18F58C = 0;
// 0x0018f590
DWORD g_unused18F590 = 0;
// 0x0018f594
DWORD g_hookCapture0018F594 = 0;
// 0x0018f598
DWORD g_hookCapture0018F598 = 0;
// 0x0018f59c
DWORD g_hookCapture0018F59C = 0;
// 0x0018f5a0
DWORD g_hookCapture0018F5A0 = 0;
// 0x0018f5a4
DWORD g_hookSurfingIndex = 0;
// 0x0018f5a8
CVector g_hookPassengerCameraPosition = {0};
// 0x0018f5b4
DWORD g_hookMarker = 0;
// 0x0018f5b8
DWORD g_hookMarkerArgument = 0;
// 0x0018f5bc
DWORD g_hookSuppressAllMarkers = 0;
// 0x0018f5c0
DWORD g_unused18F5C0 = 0;
// 0x0018f5c4
DWORD g_hookRenderReturn = 0;
// 0x0018f5c8
DWORD g_hookRecordEcx18F5C8 = 0;
// 0x0018f5cc
DWORD g_hookRenderObject = 0;
// 0x0018f5d0
DWORD g_unused18F5D0 = 0;
// 0x0018f5d4
DWORD g_hookSavedFontA = 0;
// 0x0018f5d8
DWORD g_hookSavedFontB = 0;
// 0x0018f5dc
DWORD g_vehicleDetachingTrailer = 0;
// 0x0018f5e0
CVehicle* g_hookTrailerVehicle = 0;
// 0x0018f5e4
DWORD g_hookCapture0018F5E4 = 0;
// 0x0018f5e8
DWORD g_unused18F5E8 = 0;
// 0x0018f5ec
DWORD g_unused18F5EC = 0;
// 0x0018f5f0
DWORD g_unused18F5F0 = 0;
// 0x0018f5f4
DWORD g_unused18F5F4 = 0;
// 0x0018f5f8
DWORD g_hookObjectBackend = 0;
// 0x0018f5fc
CObject* g_hookObjectRotationWrapper = 0;
// 0x0018f600
DWORD g_hookObjectSavedStack = 0;
// 0x0018f604
DWORD g_hookObjectResult = 0;
// 0x0018f608
DWORD g_hookCapture0018F608 = 0;
// 0x0018f60c
DWORD g_hookCapture0018F60C = 0;
// 0x0018f610
DWORD g_hookCapture0018F610 = 0;
// 0x0018f614
CObjectPool* g_hookObjectDrawPool = 0;
// 0x0018f618
DWORD g_hookObjectDrawBackend = 0;
// 0x0018f61c
DWORD g_unused18F61C = 0;
// 0x0018f620
DWORD g_unused18F620 = 0;
// 0x0018f624
CPlayerPool* g_hookDamagePlayerPool = 0;
// 0x0018f628
DWORD g_hookVehicleDamageAttacker = 0;
// 0x0018f62c
DWORD g_hookVehicleDamageReceiver = 0;
// 0x0018f630
DWORD g_hookVehicleDamageWord = 0;
// 0x0018f634
DWORD g_hookVehicleDamageBlocked = 0;
// 0x0018f638
DWORD g_hookVehicleDamageReturn = 0;
// 0x0018f63c
DWORD g_hookPedQueryThis = 0;
// 0x0018f640
DWORD g_hookPedQueryPed = 0;
// 0x0018f644
void* g_hookBulletHitEntity = 0;
// 0x0018f648
DWORD g_hookShotLineResult = 0;
// 0x0018f64c
DWORD g_unused18F64C = 0;
// 0x0018f650
DWORD g_unused18F650 = 0;
// 0x0018f654
DWORD g_unused18F654 = 0;
// 0x0018f658
DWORD g_hookCapture0018F658 = 0;
// 0x0018f65c
DWORD g_hookCapture0018F65C = 0;
// 0x0018f660
DWORD g_hookCapture0018F660 = 0;
// 0x0018f664
CPed* g_pedFiringContext = 0;
// 0x0018f668
PedBulletData* g_pedFiringData = 0;
// 0x0018f66c
DWORD g_hookShotArguments[8] = {0};
// 0x0018f68c
BYTE g_hookCollisionResult = 0;
// 0x0018f690
DWORD g_hookContactThis = 0;
// 0x0018f694
DWORD g_hookContactOther = 0;
// 0x0018f698
DWORD g_hookContactReturn = 0;
// 0x0018f69c
DWORD g_hookSirenVehicle = 0;
// 0x0018f6a0
BYTE g_hookSirenResult = 0;
// 0x0018f6a4
DWORD g_hookSirenOnce = 0;
// 0x0018f6a8
DWORD g_hookAudioSavedState = 0;
// 0x0018f6ac
DWORD g_hookAudioArgument0 = 0;
// 0x0018f6b0
DWORD g_hookAudioArgument1 = 0;

extern DWORD g_hookDisableFog;
extern DWORD g_hookFogEnabled;
extern DWORD g_clientRenderValue;
extern DWORD g_clientRenderState;
extern DWORD g_clientRenderCaller;
extern DWORD g_clientPreviousRenderState;
extern DWORD g_gameLoopAddress;
// 0x0018f6b4
bool g_gameCustomStreamRead = 0;
// 0x0018f6b8
void* g_gameStreamBuffer = 0;
DWORD g_hookRequestModelReturn = 0;

// GTA CWeather::Update adapter. No native caller has been established.

using AimStuff::ApplyLocalAim;
using AimStuff::ApplyLocalCamera;
using AimStuff::ApplyLocalSkills;
using AimStuff::ApplyPlayerAim;
using AimStuff::ApplyPlayerCamera;
using AimStuff::ApplyPlayerSkills;
using AimStuff::GetPlayerCameraMode;
using AimStuff::UpdateAim;
using AimStuff::UpdateCamera;
using AimStuff::UpdateLocalSkills;
using KeyStuff::ApplyLocalKeys;
using KeyStuff::ApplyPlayerKeys;
using KeyStuff::GetInternalKeys;
using KeyStuff::UpdateKeys;

// Yield before entering the original game update routine.
// 0x000a2200
__declspec(naked) void GameHook_000a2200()
{
    // clang-format off
    __asm { push 1
        call dword ptr [Sleep]
        mov edx,0x561a80
        jmp edx }
    // clang-format on
}

// Unreferenced in the original binary.
// 0x000a2210
__declspec(naked) void GameHook_000a2210()
{
    // clang-format off
    __asm { add esp,0x190
        ret }
    // clang-format on
}

// The comparison and repeated division retain x87 precision until the final
// float store. A rounded float ratio changes the native 16:10 boundary.
// 0x000a2220
void GamePrepareHudDraw()
{
    if (!g_hookHudAspectFix)
        return;
    g_hookHudScaleX = *(DWORD*)0x859520;
    g_hookHudScaleY = *(DWORD*)0x859524;
    g_hookHudWidth = (float)*(int*)0xc17044;
    g_hookHudHeight = (float)*(int*)0xc17048;
    if (*(int*)0xc17044 <= 0 || *(int*)0xc17048 <= 0)
        return;
    if (g_hookHudWidth / g_hookHudHeight >= 1.6f)
    {
        *g_hookHudRadarX = 82.0f;
        *g_hookHudRadarY = 96.0f;
        *(DWORD*)0x859524 = 0x3b1e98dd;
        *(float*)0x859520 = 0.00221999991f / (g_hookHudWidth / g_hookHudHeight);
        g_hookHudScaled = 1;
    }
    else
    {
        *g_hookHudRadarX = 76.0f;
        *g_hookHudRadarY = 94.0f;
    }
}

// 0x000a22a0
void GameRestoreHudDraw()
{
    if (g_hookHudScaled == 1)
    {
        *(DWORD*)0x859520 = g_hookHudScaleX;
        *(DWORD*)0x859524 = g_hookHudScaleY;
        *g_hookHudRadarX = 76.0f;
        *g_hookHudRadarY = 94.0f;
        g_hookHudScaled = 0;
    }
}

// 0x000a22c0
__declspec(naked) void GameHook_000a22c0()
{
    // clang-format off
    __asm {
        pushad
        call GamePrepareHudDraw
        popad
        mov edx,0x58a330
        call edx
        pushad
    }
    // clang-format on
    GameRestoreHudDraw();
    // clang-format off
    __asm {
        popad
        ret
    }
    // clang-format on
}

// Raw GTA entry ABIs: preserve live registers and native CALL/JMP/RET behavior.
// 0x000a22f0
__declspec(naked) void GameHook_000a22f0()
{
    __asm pushad
    g_hookCameraHudPrepared = 0;
    if (g_pGame && g_pGame->GetPlayerPed())
    {
        if (g_pGame->GetPlayerPed()->GetCameraMode() == 0x35)
        {
            GamePrepareHudDraw();
            g_hookCameraHudPrepared = 1;
        }
    }
    __asm {
        popad
        mov edx, 0x58e020
        call edx
        pushad
    }
    if (g_hookCameraHudPrepared)
    {
        GameRestoreHudDraw();
        g_hookCameraHudPrepared = 0;
    }
    __asm popad
    __asm ret
}

// 0x000a2370
__declspec(naked) void GameHook_000a2370()
{
    __asm mov edx, 0x563430
    __asm call edx
    __asm pushad
    if (g_pNetGame && g_pNetGame->GetPlayerPool())
        g_pNetGame->GetPlayerPool()->Native013840();
    __asm popad
    __asm ret
}

// 0x000a23a0
__declspec(naked) void GameHook_000a23a0()
{
    __asm pushad
    if (g_pGame)
        g_pGame->GetCamera()->SetToOwner();
    __asm popad
    __asm mov eax, 0x52b730
    __asm jmp eax
}

// 0x000a23d0
void GameHook_000a23d0()
{
    if (g_pGame)
        g_pGame->ProcessFrameLimiter();
    if (g_pNetGame)
    {
        if (g_pNetGame->GetObjectPool())
        {
            __try
            {
                g_pNetGame->GetObjectPool()->Process();
            }
            __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s003"))
            {}
        }
    }
    if (g_debugScriptObjects)
    {
        __try
        {
            g_debugScriptObjects->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s003d"))
        {}
    }
    if (g_pNetGame)
    {
        if (g_pNetGame->GetVehiclePool())
            g_pNetGame->GetVehiclePool()->ConstructLicensePlates();
    }
    if (g_pNetGame)
    {
        if (g_pNetGame->GetObjectPool())
            g_pNetGame->GetObjectPool()->ConstructMaterials();
    }
    if (g_pChat)
        g_pChat->RenderToSurface();
    __try
    {
        // clang-format off
        __asm {
            mov edx, 0x53bee0
            call edx
        }
        // clang-format on
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s007"))
    {}
    if (g_pNetGame)
    {
        if (g_pNetGame->GetTextDrawPool())
            g_pNetGame->GetTextDrawPool()->Native01E330();
    }
}

// 0x000a2530
void GameRunPedControlBackend()
{
    __try
    {
        // clang-format off
        __asm {
            mov ecx, g_hookCameraPed
            mov edx, 0x60ea90
            call edx
        }
        // clang-format on
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "playerped"))
    {
        if (*g_clientCrashPedContext && g_pNetGame)
        {
            g_hookFaultPlayerPool = g_pNetGame->pools->players;
            if (g_hookFaultPlayerPool)
            {
                g_hookFaultPlayerId = g_hookFaultPlayerPool->Find((void*)g_hookCameraPed);
                if (g_hookFaultPlayerId != 0xffff)
                {
                    g_hookFaultRemotePlayer = g_hookFaultPlayerPool->GetPlayer(g_hookFaultPlayerId);
                    if (g_hookFaultRemotePlayer)
                    {
                        g_hookFaultRemotePlayer->Remove();
                    }
                    if (g_pChat)
                        g_pChat->AddDebugMessage("Removed player %u due to error.", (unsigned)g_hookFaultPlayerId);
                }
            }
        }
    }
}

// 0x000a2630
void GameDisablePedControlCalls()
{
    memset((void*)0x6884c4, 0x90, 6);
    memset((void*)0x688200, 0x90, 6);
}

// 0x000a2650
void GameRestorePedControlCalls()
{
    memcpy((void*)0x6884c4, g_hookPedRestoreA, 6);
    memcpy((void*)0x688200, g_hookPedRestoreB, 6);
}

// 0x000a2690
void GameDisablePedRemoteCall()
{
    UnFuck((void*)0x5e92f4, 5);
    memset((void*)0x5e92f4, 0x90, 5);
}

// 0x000a26b0
void GameRestorePedRemoteCall()
{
    memcpy((void*)0x5e92f4, g_hookPedRemoteRestore, 5);
}

// Raw entry: ECX=GTA ped; original preserves all PUSHAD registers and returns.
// 0x000a26d0
__declspec(naked) void GameHook_000a26d0()
{
    // clang-format off
    __asm {
        mov g_hookCameraPed,ecx
        pushad
    }
    // clang-format on
    g_hookCollisionPed = g_hookCameraPed;
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex((void*)g_hookCameraPed);
    if (g_hookCameraPed && g_hookPlayerIndex && !g_hookSavedPlayer)
    {
        KeyStuff::UpdateKeys();
        KeyStuff::ApplyPlayerKeys(g_hookPlayerIndex);
        g_hookSavedCameraMode = *g_aimInternalCameraMode;
        *g_aimInternalCameraMode = AimStuff::GetPlayerCameraMode(g_hookPlayerIndex);
        g_hookSavedCameraModeWord = *g_hookCameraModeWord;
        *g_hookCameraModeWord = AimStuff::GetPlayerCameraMode(g_hookPlayerIndex);
        if (*g_hookCameraModeWord == 4)
            *g_hookCameraModeWord = 0;
        AimStuff::UpdateCamera();
        AimStuff::ApplyPlayerCamera(g_hookPlayerIndex);
        AimStuff::UpdateAim();
        AimStuff::ApplyPlayerAim(g_hookPlayerIndex);
        AimStuff::UpdateLocalSkills();
        AimStuff::ApplyPlayerSkills(g_hookPlayerIndex);
        *g_clientCrashPedContext = g_hookPlayerIndex;
        g_hookPedControlField540 = *(DWORD*)(g_hookCollisionPed + 0x540);
        UnFuck((void*)0x5e92f4, 5);
        memset((void*)0x5e92f4, 0x90, 5);
        GameRunPedControlBackend();
        memcpy((void*)0x5e92f4, g_hookPedRemoteRestore, 5);
        AimStuff::ApplyLocalSkills();
        *g_aimInternalCameraMode = g_hookSavedCameraMode;
        *g_hookCameraModeWord = g_hookSavedCameraModeWord;
        AimStuff::ApplyLocalCamera();
        *g_clientCrashPedContext = 0;
        KeyStuff::ApplyLocalKeys();
        AimStuff::ApplyLocalAim();
    }
    else
    {
        if (g_pNetGame && g_pNetGame->pools->players->local->m_state.active)
        {
            BYTE* settings = *(BYTE**)((BYTE*)g_pNetGame + 0x3d5);
            if (g_pGame->GetPlayerPed()->HasExceededWorldBoundries(*(float*)(settings + 5), *(float*)(settings + 9), *(float*)(settings + 0xd),
                                                                   *(float*)(settings + 0x11)) && !g_pGame->GetCurrentInterior() &&
                !(*(DWORD*)(g_hookCollisionPed + 0x46c) & 0x100) && (*(DWORD*)(g_hookCollisionPed + 0x46c) & 3))
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x1c) = 0xff;
                *(WORD*)(g_hookVehicleKeys + 0x4c) = 0;
            }
        }
        if (g_pGame->GetPlayerPed())
        {
            if (g_pGame->GetPlayerPed()->unknown2f7)
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x24) = 0;
                *(WORD*)(g_hookVehicleKeys + 0x54) = 0;
            }
            if (g_pGame->GetPlayerPed()->unknown2f2)
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x1c) = 0;
                *(WORD*)(g_hookVehicleKeys + 0x4c) = 0;
            }
            if (g_pGame->GetPlayerPed()->unknown2f8)
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x20) = 0;
                *(WORD*)(g_hookVehicleKeys + 0x50) = 0;
            }
        }
        memcpy((void*)0x6884c4, g_hookPedRestoreA, 6);
        memcpy((void*)0x688200, g_hookPedRestoreB, 6);
        // clang-format off
        __asm {
            mov ecx, g_hookCameraPed
            mov edx, 0x60ea90
            call edx
        }
        // clang-format on
        memset((void*)0x6884c4, 0x90, 6);
        memset((void*)0x688200, 0x90, 6);
    }
    // clang-format off
    __asm {
        popad
        ret
    }
    // clang-format on
}

// 0x000a29d0
__declspec(naked) void GameHook_000a29d0()
{
    __asm mov g_hookCameraPed, ecx
    __asm pushad
    g_hookCollisionPed = g_hookCameraPed;
    if (*(DWORD*)(g_hookCollisionPed + 0x40) & 0x40000 && *(DWORD*)(g_hookCollisionPed + 0x40) & 0x800000 && *(DWORD*)(g_hookCollisionPed + 0x40) & 0x200000)
    {
        *(DWORD*)(g_hookCollisionPed + 0x44) = 0;
        *(DWORD*)(g_hookCollisionPed + 0x48) = 0;
    }
    if (*(DWORD**)(g_hookCollisionPed + 0x14))
    {
        memcpy(g_hookSavedMatrix, *(DWORD**)(g_hookCollisionPed + 0x14), sizeof(g_hookSavedMatrix));
        g_hookSavedSpeed[0] = *(DWORD*)(g_hookCollisionPed + 0x44);
        g_hookSavedSpeed[1] = *(DWORD*)(g_hookCollisionPed + 0x48);
        g_hookSavedSpeed[2] = *(DWORD*)(g_hookCollisionPed + 0x4c);
    }
    __asm mov ecx, g_hookCameraPed
    __asm mov edx, 0x5ddbf0
    __asm call edx
    if (*(DWORD*)(g_hookCollisionPed + 0x40) & 0x40000 && *(DWORD*)(g_hookCollisionPed + 0x40) & 0x800000 && *(DWORD*)(g_hookCollisionPed + 0x40) & 0x200000)
    {
        if (*(DWORD**)(g_hookCollisionPed + 0x14))
        {
            (*(DWORD**)(g_hookCollisionPed + 0x14))[12] = g_hookSavedMatrix[12];
            (*(DWORD**)(g_hookCollisionPed + 0x14))[13] = g_hookSavedMatrix[13];
            (*(DWORD**)(g_hookCollisionPed + 0x14))[14] = g_hookSavedMatrix[14];
        }
        *(DWORD*)(g_hookCollisionPed + 0x44) = 0;
        *(DWORD*)(g_hookCollisionPed + 0x48) = 0;
    }
    __asm popad
    __asm ret
}

// 0x000a2ab0
__declspec(naked) void GameHook_000a2ab0()
{
    __asm mov g_hookCameraPed, ecx
    g_hookCollisionPed = g_hookCameraPed;
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex((void*)g_hookCameraPed);
    if (g_hookCameraPed && g_hookPlayerIndex && !g_hookSavedPlayer)
    {
        UpdateLocalSkills();
        ApplyPlayerSkills(g_hookPlayerIndex);
        g_hookRestoreSkills = 1;
    }
    __asm {
        mov ecx, g_hookCameraPed
        movsx eax, byte ptr [ecx+0x718]
        imul eax, eax, 0x1c
        mov eax, [eax+ecx+0x5a0]
        push eax
        mov edx, 0x5e3b60
        call edx
        mov g_hookWeaponResult, eax
    }
    if (g_hookRestoreSkills)
    {
        ApplyLocalSkills();
        g_hookRestoreSkills = 0;
    }
    __asm mov eax, g_hookWeaponResult
    __asm ret
}
// 0x000a2b50
__declspec(naked) void GameHook_000a2b50()
{
    __asm {
        mov g_hookPedControlThis, ecx
        mov eax, [esp+4]
        mov g_hookCameraPed, eax
    }
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex((void*)g_hookCameraPed);
    if (g_hookCameraPed && g_hookPlayerIndex && !g_hookSavedPlayer)
    {
        UpdateKeys();
        ApplyPlayerKeys(g_hookPlayerIndex);
        g_hookSavedCameraMode = *g_aimInternalCameraMode;
        *g_aimInternalCameraMode = GetPlayerCameraMode(g_hookPlayerIndex);
        g_hookSavedCameraModeWord = *g_hookCameraModeWord;
        *g_hookCameraModeWord = GetPlayerCameraMode(g_hookPlayerIndex);
        if (*g_hookCameraModeWord == 4)
            *g_hookCameraModeWord = 0;
        UpdateCamera();
        ApplyPlayerCamera(g_hookPlayerIndex);
        UpdateAim();
        ApplyPlayerAim(g_hookPlayerIndex);
        UpdateLocalSkills();
        ApplyPlayerSkills(g_hookPlayerIndex);
        *g_clientCrashPedContext = g_hookPlayerIndex;
        __asm {
            mov ecx, g_hookPedControlThis
            push g_hookCameraPed
            mov eax, 0x624ed0
            call eax
        }
        *g_aimInternalCameraMode = g_hookSavedCameraMode;
        *g_hookCameraModeWord = g_hookSavedCameraModeWord;
        ApplyLocalSkills();
        ApplyLocalCamera();
        *g_clientCrashPedContext = 0;
        ApplyLocalAim();
        ApplyLocalKeys();
    }
    else
    {
        g_hookLocalPedControl = 1;
        __asm {
            mov ecx, g_hookPedControlThis
            push g_hookCameraPed
            mov eax, 0x624ed0
            call eax
        }
        g_hookLocalPedControl = 0;
    }
    __asm ret 4
}

// 0x000a2cd0
__declspec(naked) void GameHook_000a2cd0()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookPedControlThis], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraPed], eax
    }
    // clang-format on
    UnFuck((void*)0x858ef0, 4);
    g_hookCapture0018E588 = *(DWORD*)0x858ef0;
    *(DWORD*)0x858ef0 = 0x40000000;
    // clang-format off
    __asm {
        mov ecx, dword ptr [g_hookPedControlThis]
        push dword ptr [g_hookCameraPed]
        mov eax, 0x62a380
        call eax
        mov dword ptr [g_hookCapture0018F37C], eax
    }
    // clang-format on
    *(DWORD*)0x858ef0 = g_hookCapture0018E588;
    // clang-format off
    __asm {
        mov eax, dword ptr [g_hookCapture0018F37C]
        ret 4
    }
    // clang-format on
}
// 0x000a2d30
__declspec(naked) void GameHook_000a2d30()
{
    __asm {
        mov g_hookCapture0018F48C, ecx
        mov eax, [esp+4]
        mov g_hookCameraPed, eax
        mov eax, [esp+8]
        mov g_hookCapture0018E548, eax
        mov eax, [esp+0xc]
        mov g_hookCapture0018F364, eax
    }
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex((void*)g_hookCameraPed);
    if (g_hookCameraPed && g_hookPlayerIndex && !g_hookSavedPlayer)
    {
        UpdateLocalSkills();
        ApplyPlayerSkills(g_hookPlayerIndex);
        __asm {
            push g_hookCapture0018F364
            push g_hookCapture0018E548
            push g_hookCameraPed
            mov ecx, g_hookCapture0018F48C
            mov edx, 0x6857e0
            call edx
        }
        ApplyLocalSkills();
    }
    else
    {
        __asm {
            push g_hookCapture0018F364
            push g_hookCapture0018E548
            push g_hookCameraPed
            mov ecx, g_hookCapture0018F48C
            mov edx, 0x6857e0
            call edx
        }
    }
    __asm ret 0xc
}
// 0x000a2de0
__declspec(naked) void GameHook_000a2de0()
{
    __asm {
        mov eax, [esp+4]
        mov g_hookCameraPed, eax
        mov g_hookCapture0018F48C, ecx
    }
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex((void*)g_hookCameraPed);
    if (g_hookCameraPed && g_hookPlayerIndex && !g_hookSavedPlayer)
    {
        UpdateLocalSkills();
        ApplyPlayerSkills(g_hookPlayerIndex);
        __asm {
            push g_hookCameraPed
            mov ecx, g_hookCapture0018F48C
            mov edx, 0x688810
            call edx
        }
        ApplyLocalSkills();
    }
    else
    {
        __asm {
            push g_hookCameraPed
            mov ecx, g_hookCapture0018F48C
            mov edx, 0x688810
            call edx
        }
    }
    __asm ret 4
}
// 0x000a2e70
__declspec(naked) void GameHook_000a2e70()
{
    // clang-format off
    __asm {
        mov g_hookControlVehicle,ecx
        mov eax,[ecx]
        mov g_hookVehicleVtable,eax
        pushad
    }
    // clang-format on
    if (g_hookVehicleVtable == 0x871120)
        g_hookVehicleProcess = 0x6b1880;
    else if (g_hookVehicleVtable == 0x8721a0)
        g_hookVehicleProcess = 0x6f1770;
    else if (g_hookVehicleVtable == 0x871360)
        g_hookVehicleProcess = 0x6b9250;
    else if (g_hookVehicleVtable == 0x871948)
        g_hookVehicleProcess = 0x6c9260;
    else if (g_hookVehicleVtable == 0x871680)
        g_hookVehicleProcess = 0x6c7050;
    else if (g_hookVehicleVtable == 0x871528)
        g_hookVehicleProcess = 0x6bfa30;
    else if (g_hookVehicleVtable == 0x8717d8)
        g_hookVehicleProcess = 0x6c8250;
    else if (g_hookVehicleVtable == 0x871ae8)
        g_hookVehicleProcess = 0x6cdcc0;
    else if (g_hookVehicleVtable == 0x872370)
        g_hookVehicleProcess = 0x6f86a0;
    else if (g_hookVehicleVtable == 0x871c28)
        g_hookVehicleProcess = 0x6ced20;

    g_hookSavedPlayer = *(BYTE*)0xb7cd74;

    if (*(BYTE**)(g_hookControlVehicle + 0x460) && !*(DWORD*)(*(BYTE**)(g_hookControlVehicle + 0x460) + 0x598) &&
        *(void**)(g_hookControlVehicle + 0x460) != GameFindLocalPed() && !g_hookSavedPlayer)
    {
        // remote driver: run the vehicle with the driver's keys, camera and aim
        g_hookPlayerIndex = GameFindPlayerPedIndex(*(void**)(g_hookControlVehicle + 0x460));
        UpdateKeys();
        ApplyPlayerKeys(g_hookPlayerIndex);
        g_hookSavedCameraMode = *g_aimInternalCameraMode;
        *g_aimInternalCameraMode = GetPlayerCameraMode(g_hookPlayerIndex);
        g_hookSavedCameraModeWord = *g_hookCameraModeWord;
        *g_hookCameraModeWord = GetPlayerCameraMode(g_hookPlayerIndex);
        if (*g_hookCameraModeWord == 4)
            *g_hookCameraModeWord = 0;
        UpdateAim();
        ApplyPlayerAim(g_hookPlayerIndex);
        if (!(*(BYTE*)(g_hookControlVehicle + 0x428) & 0x10))
        {
            if (g_hookVehicleVtable == 0x871680)
                *(BYTE*)(g_hookControlVehicle + 0x36) |= 0x20;
            g_hookVehicleKeys = (DWORD)GetInternalKeys();
            *(WORD*)(g_hookVehicleKeys + 0x1c) = 0;
            *(WORD*)(g_hookVehicleKeys + 0x4c) = 0;
            *(WORD*)(g_hookVehicleKeys + 0x20) = 0;
            *(WORD*)(g_hookVehicleKeys + 0x50) = 0;
        }
        else
        {
            *(BYTE*)(g_hookControlVehicle + 0x36) &= 0xdf;
        }
        g_hookVehicleLean = *(DWORD*)(g_hookControlVehicle + 0x648);
        g_hookVehicleLeanTarget = *(DWORD*)(g_hookControlVehicle + 0x64c);
        *g_clientCrashPedContext = 0;
        *(DWORD*)(*(BYTE**)(g_hookControlVehicle + 0x460) + 0x598) = 4;
        g_hookVehicleStatus = *(BYTE*)(g_hookControlVehicle + 0x36);
        *(BYTE*)(g_hookControlVehicle + 0x36) = 0x1a;
        // clang-format off
        __asm {
            mov edx,g_hookControlVehicle
            lea ecx,[edx+0x138]
            mov edx,0x502280
            call edx
        }
        // clang-format on
        *(BYTE*)(g_hookControlVehicle + 0x36) = g_hookVehicleStatus;
        *(DWORD*)(*(BYTE**)(g_hookControlVehicle + 0x460) + 0x598) = 0;
        *g_clientCrashPedContext = g_hookPlayerIndex;
        if (*(DWORD**)(g_hookControlVehicle + 0x14))
        {
            memcpy(g_hookSavedMatrix, *(DWORD**)(g_hookControlVehicle + 0x14), sizeof(g_hookSavedMatrix));
            g_hookSavedSpeed[0] = *(DWORD*)(g_hookControlVehicle + 0x44);
            g_hookSavedSpeed[1] = *(DWORD*)(g_hookControlVehicle + 0x48);
            g_hookSavedSpeed[2] = *(DWORD*)(g_hookControlVehicle + 0x4c);
        }
        // clang-format off
        __asm {
            mov ecx,g_hookControlVehicle
            mov eax,g_hookVehicleProcess
            call eax
        }
        // clang-format on
        if (*(DWORD**)(g_hookControlVehicle + 0x14) && !GameIsVehicleInStreamingArea((void*)g_hookControlVehicle) && !GameIsTrainVehicle((void*)g_hookControlVehicle))
        {
            (*(DWORD**)(g_hookControlVehicle + 0x14))[14] = g_hookSavedMatrix[14];
            *(float*)(g_hookControlVehicle + 0x4c) = *(float*)&g_hookSavedSpeed[2];
        }
        else if (*(DWORD**)(g_hookControlVehicle + 0x14) &&
                 (g_hookVehicleProcess == 0x6f1770 || g_hookVehicleProcess == 0x6c9260 || g_hookVehicleProcess == 0x6c7050))
        {
            (*(DWORD**)(g_hookControlVehicle + 0x14))[14] = g_hookSavedMatrix[14];
            *(float*)(g_hookControlVehicle + 0x4c) = *(float*)&g_hookSavedSpeed[2];
        }
        if (g_hookVehicleProcess == 0x6bfa30 || g_hookVehicleProcess == 0x6b9250)
        {
            *(DWORD*)(g_hookControlVehicle + 0x648) = g_hookVehicleLean;
            *(float*)(g_hookControlVehicle + 0x64c) = *(float*)&g_hookVehicleLeanTarget;
            float* lean = (float*)(g_hookControlVehicle + 0x648);
            if (lean[1] > lean[0])
                lean[0] = (lean[1] - lean[0]) * 0.5f + lean[0];
            else if (lean[1] < lean[0])
                lean[0] = lean[0] - (lean[0] - lean[1]) * 0.5f;
        }
        *g_clientCrashPedContext = 0;
        ApplyLocalKeys();
        *g_aimInternalCameraMode = g_hookSavedCameraMode;
        *g_hookCameraModeWord = g_hookSavedCameraModeWord;
        ApplyLocalAim();
        // clang-format off
        __asm {
            popad
            ret
        }
        // clang-format on
    }
    else if (*(BYTE**)(g_hookControlVehicle + 0x460) && !*(DWORD*)(*(BYTE**)(g_hookControlVehicle + 0x460) + 0x598) &&
             *(void**)(g_hookControlVehicle + 0x460) == GameFindLocalPed())
    {
        // local driver
        if (!(*(BYTE*)(g_hookControlVehicle + 0x428) & 0x10))
        {
            if (g_hookVehicleVtable == 0x871680)
                *(BYTE*)(g_hookControlVehicle + 0x36) |= 0x20;
            g_hookRestoreKeys = 1;
            UpdateKeys();
            g_hookVehicleKeys = (DWORD)GetInternalKeys();
            *(WORD*)(g_hookVehicleKeys + 0x1c) = 0;
            *(WORD*)(g_hookVehicleKeys + 0x4c) = 0;
            *(WORD*)(g_hookVehicleKeys + 0x20) = 0;
            *(WORD*)(g_hookVehicleKeys + 0x50) = 0;
        }
        else
        {
            *(BYTE*)(g_hookControlVehicle + 0x36) &= 0xdf;
        }
        // clang-format off
        __asm {
            mov edx,g_hookControlVehicle
            lea ecx,[edx+0x138]
            mov edx,0x502280
            call edx
            mov ecx,g_hookControlVehicle
            mov eax,g_hookVehicleProcess
            call eax
        }
        // clang-format on
        if (g_hookRestoreKeys)
        {
            g_hookRestoreKeys = 0;
            ApplyLocalKeys();
        }
        // clang-format off
        __asm {
            popad
            ret
        }
        // clang-format on
    }
    else
    {
        if (GameHasOccupiedLinkedVehicle((void*)g_hookControlVehicle) || GameIsTrainVehicle((void*)g_hookControlVehicle) ||
            GameIsVehicleInStreamingArea((void*)g_hookControlVehicle))
        {
            if (*(DWORD**)(g_hookControlVehicle + 0x14))
            {
                memcpy(g_hookSavedMatrix, *(DWORD**)(g_hookControlVehicle + 0x14), sizeof(g_hookSavedMatrix));
                g_hookSavedSpeed[0] = *(DWORD*)(g_hookControlVehicle + 0x44);
                g_hookSavedSpeed[1] = *(DWORD*)(g_hookControlVehicle + 0x48);
                g_hookSavedSpeed[2] = *(DWORD*)(g_hookControlVehicle + 0x4c);
            }
            // clang-format off
            __asm {
                mov edx,g_hookControlVehicle
                lea ecx,[edx+0x138]
                mov edx,0x502280
                call edx
                mov ecx,g_hookControlVehicle
                mov eax,g_hookVehicleProcess
                call eax
            }
            // clang-format on
        }
        // clang-format off
        __asm {
            popad
            ret
        }
        // clang-format on
    }
    // clang-format off
    __asm {
        popad
        ret
    }
    // clang-format on
}

// Original thiscall consumes one stack argument and restores only the status
// byte it saved, leaving the GTA callee's other results intact.
// 0x000a33c0
__declspec(naked) void GameHook_000a33c0()
{
    __asm {
        mov g_hookHornThis, ecx
        mov edx, [esp+4]
        mov g_hookHornArgument, edx
        mov eax, [edx+0x10]
        mov g_hookHornVehicle, eax
    }
    g_hookHornStatus = *(BYTE*)(g_hookHornVehicle + 0x36);
    if (*(BYTE**)(g_hookHornVehicle + 0x460) && *(DWORD*)(*(BYTE**)(g_hookHornVehicle + 0x460) + 0x46c) & 0x100)
        *(BYTE*)(g_hookHornVehicle + 0x36) = 2;
    else
        *(BYTE*)(g_hookHornVehicle + 0x36) = 0x22;
    __asm {
        push g_hookHornArgument
        mov ecx, g_hookHornThis
        mov edx, 0x5002c0
        call edx
    }
    *(BYTE*)(g_hookHornVehicle + 0x36) = g_hookHornStatus;
    __asm ret 4
}
// 0x000a3430
BOOL GameNotifyEnterVehicle()
{
    if (g_pNetGame)
    {
        g_hookEventVehiclePool = g_pNetGame->GetVehiclePool();
        CPlayerPool* players = g_pNetGame->GetPlayerPool();
        g_hookEventLocalPlayer = players->GetLocalPlayer();
        g_hookEventVehicleId = g_hookEventVehiclePool->Find((void*)g_hookControlVehicle);
        if (g_hookEventVehicleId == 0xffff)
            return FALSE;
        if (!g_hookEventVehiclePool->DoesExist(g_hookEventVehicleId))
            return FALSE;
        CVehicle* vehicle = g_hookEventVehiclePool->Get(g_hookEventVehicleId);
        g_hookEnterVehicle = vehicle;
        if (vehicle->m_dwLocked || *(WORD*)((BYTE*)vehicle->m_pGameVehicle + 0x22) == 0x23a)
            return FALSE;
        if (g_hookEventLocalPlayer && g_hookEventLocalPlayer->GetPed() && g_hookEventLocalPlayer->GetPed()->HasDanceState())
            return FALSE;
        if (g_hookEventLocalPlayer && g_hookEventLocalPlayer->GetPed() && g_hookEventLocalPlayer->GetPed()->HasDanceStyle())
            return FALSE;
        BYTE* driver = *(BYTE**)((BYTE*)g_hookEnterVehicle->m_pGameVehicle + 0x460);
        if (driver)
        {
            if (*(DWORD*)(driver + 0x598))
                return FALSE;
            WORD player = players->Find(driver);
            if (players->IsConnected(player) && players->GetPlayerInfoFlag(player))
                return FALSE;
        }
        // Native deliberately has no local-player null guard on this final path.
        if (g_hookEventLocalPlayer->GetPed() && g_hookEventLocalPlayer->GetPed()->GetCurrentWeapon() == 46)
            g_hookEventLocalPlayer->GetPed()->SetArmedWeapon(0, 0);
        g_hookEventLocalPlayer->EnterVehicle(g_hookEventVehicleId, FALSE);
    }
    return TRUE;
}

// Raw GTA task ABI: continuation jumps and original constructor stack words.
// 0x000a3580
__declspec(naked) void GameHook_000a3580()
{
    __asm {
        mov eax, [esp]
        mov g_hookAnimationReturn, eax
        mov eax, [esp+4]
        mov g_hookControlVehicle, eax
        pushad
    }
    if ((g_hookAnimationReturn == 0x570a20 || g_hookAnimationReturn == 0x570a99) && !GameNotifyEnterVehicle())
    {
        __asm {
            popad
            mov ebx, [ecx]
            test ebx, ebx
            jz cancelled
            push 1
            call dword ptr [ebx]
        cancelled:
            pop eax
            pop eax
            mov eax, 0x570a9e
            jmp eax
        }
    }
    __asm {
        popad
        mov eax, [esp+4]
        push esi
        push 0
        mov ebx, 0x6402f7
        jmp ebx
    }
}

// 0x000a35e0
__declspec(naked) void GameHook_000a35e0()
{
    // clang-format off
    __asm {
        mov ebp,esp
        mov g_hookExitTask,ecx
        mov eax,[ebp]
        mov g_hookAnimationReturn,eax
        mov eax,[ebp+4]
        mov g_hookControlVehicle,eax
    }
    // clang-format on
    g_hookExitTaskArgument = 0xffffffff;
    if (!g_hookIgnoreNextExit && (g_hookAnimationReturn == 0x5704a1 || g_hookAnimationReturn == 0x5703fc))
    {
        if (g_pNetGame && *(DWORD*)((BYTE*)GameFindLocalPed() + 0x58c) == g_hookControlVehicle)
        {
            g_hookEventVehiclePool = g_pNetGame->GetVehiclePool();
            g_hookEventVehicleId = g_hookEventVehiclePool->Find(*(void**)((BYTE*)GameFindLocalPed() + 0x58c));
            if (g_hookEventVehicleId != 0xffff)
            {
                g_hookExitVehicle = g_hookEventVehiclePool->Get(g_hookEventVehicleId);
                g_hookEventLocalPlayer = g_pNetGame->GetPlayerPool()->GetLocalPlayer();
                if (g_hookExitVehicle && g_hookEventLocalPlayer)
                {
                    if (g_hookExitVehicle->IsTrainPart())
                    {
                        g_hookExitTaskArgument = 1;
                        g_hookExitVehicle->GetMatrix(&g_hookExitMatrix);
                        g_hookEventLocalPlayer->GetPed()->WarpFromVehicle(g_hookExitMatrix.position.x + 2.5f, g_hookExitMatrix.position.y + 2.5f, g_hookExitMatrix.position.z);
                    }
                    else
                    {
                        g_hookEventLocalPlayer->ExitVehicle(g_hookEventVehicleId);
                    }
                }
            }
        }
    }
    else
    {
        g_hookIgnoreNextExit = 0;
    }
    // clang-format off
    __asm {
        push g_hookExitTaskArgument
        push 0x841618
        mov ecx,g_hookExitTask
        mov edx,0x63b8c0
        add edx,7
        jmp edx
    }
    // clang-format on
}
// 0x000a3780
__declspec(naked) void GameHook_000a3780()
{
    __asm pushad
    if (!g_hookGate18F4D0)
    {
        __asm popad
        __asm xor eax, eax
        __asm ret
    }
    __asm popad
    __asm mov eax, 0x421446
    __asm jmp eax
}
// The original argument remains on the caller's stack; Get consumes its copy.
// 0x000a37a0
__declspec(naked) void GameHook_000a37a0()
{
    __asm mov eax, [esp+4]
    __asm mov g_hookRadarIndex, eax
    PlayerColors::Get(g_hookRadarIndex);
    __asm ret
}

// 0x000a37c0
__declspec(naked) void GameHook_000a37c0()
{
    // clang-format off
    __asm { mov g_hookCheatFunction,eax
        pushad
        mov edx,0x96918c
        mov byte ptr [edx],1
        popad
        mov edx,0x438581
        cmp eax,0
        jmp edx }
    // clang-format on
}

// 0x000a37e0
__declspec(naked) void GameHook_000a37e0()
{
    // clang-format off
    __asm {
        fld dword ptr [g_gameFarClipDistance]
        push esi
        mov esi, dword ptr [esp + 8]
        mov edx, dword ptr [g_gameVersionAddressB]
        jmp edx
    }
    // clang-format on
}

// Native does not return. Preserve its unsigned deadline comparison/wrap behavior.
// 0x000a3800
__declspec(naked) void GameHook_000a3800()
{
    g_hookQuitDeadline = GetTickCount() + 2000;
    ClientRequestQuit();
    while (GetTickCount() < g_hookQuitDeadline)
        Sleep(100);
    ExitProcess(0);
}
// 0x000a3840
WORD GameResolveDamagePlayer(void* entity)
{
    if (!entity)
        return 0xffff;
    CPlayerPool* players = g_pNetGame->pools->players;
    WORD result = players->Find(entity);
    if (result == 0xffff)
    {
        CVehiclePool* vehicles = g_pNetGame->pools->vehicles;
        WORD vehicle = vehicles->Find(entity);
        if (vehicle != 0xffff)
        {
            LONG last = players->GetLargestId();
            for (DWORD slot = 0; (LONG)slot <= last; ++slot)
            {
                WORD player = (WORD)slot;
                if (players->IsConnected(player))
                {
                    CRemotePlayer* remote = players->GetPlayer(player);
                    if (remote->m_state.vehicleId == vehicle)
                    {
                        result = player;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

// 0x000a38e0
WORD GameResolveDamageActor(void* entity)
{
    if (!entity)
        return 0xffff;
    CActorPool* actors = g_pNetGame->pools->actors;
    return actors->Find(entity);
}

// Observed first four DWORDs only, not a complete native allocation layout.
struct GameDamageResponsePrefix
{
    void* entity;
    float damage;
    DWORD bodyPart, weapon;
};
// 0x000a3910
#pragma inline_depth(0)
BOOL __stdcall GameNotifyPedDamage(void* response, void* ped)
{
    void* local = GameFindLocalPed();
    BYTE taken = 0;
    if (!g_pNetGame)
        return FALSE;
    GameDamageResponsePrefix* damage = (GameDamageResponsePrefix*)response;
    if (damage->entity != local && ped && *(DWORD*)ped == 0x86c0a8)
        return TRUE;
    if (ped != local && damage->entity != local)
        return FALSE;
    if (ped == local)
        taken = 1;
    CPlayerPool* players = g_pNetGame->pools->players;
    WORD player;
    if (taken)
    {
        CEntity* surfing = players->local->m_state.surfingEntity;
        if (surfing)
        {
            if (surfing->m_pEntity == damage->entity || damage->weapon == 54)
                return TRUE;
        }
        player = GameResolveDamagePlayer(damage->entity);
        players->local->SendTakeDamage(player, damage->damage, damage->weapon, damage->bodyPart);
    }
    else
    {
        player = GameResolveDamagePlayer(ped);
        if (player != 0xffff)
        {
            players->local->SendGiveDamage(player, damage->damage, damage->weapon, damage->bodyPart);
            if (players->GetPlayer(player)->m_state.rawFlag1c)
                return TRUE;
        }
        else
        {
            WORD actor = GameResolveDamageActor(ped);
            if (actor != 0xffff)
            {
                players->local->SendActorDamage(actor, damage->damage, damage->weapon, damage->bodyPart);
                return TRUE;
            }
        }
    }
    if (g_pNetGame->settings->unknown22)
    {
        BYTE team = players->local->m_state.team;
        if (team != 0xff && player != 0xffff)
        {
            if (g_pNetGame->pools->players->GetPlayer(player)->m_state.team == team)
                return TRUE;
        }
    }
    return FALSE;
}
#pragma inline_depth()

// 0x000a3a70
__declspec(naked) void GameHook_000a3a70()
{
    __asm {
        mov eax, fs:[0]
        test ecx, ecx
        jz original
        mov g_hookDamageResponse, ecx
        mov ebx, [esp+4]
        test ebx, ebx
        jz original
        mov g_hookDamagePed, ebx
        pushad
    }
    if (GameNotifyPedDamage((void*)g_hookDamageResponse, (void*)g_hookDamagePed))
    {
        __asm popad
        __asm ret 12
    }
    __asm {
        popad
    original:
        mov edx, 0x4b5ac6
        jmp edx
    }
}

// clang-format off
// Intentional native one-RET callback, not a replacement for an unknown body.
// 0x000a3ac0
__declspec(naked) void GameHook_000a3ac0() { __asm ret }
// clang-format on
// 0x000a3ad0
__declspec(naked) void GameHook_000a3ad0()
{
    __asm mov ebx, [esp+8]
    __asm mov g_hookCameraPed, ebx
    __asm pushad
    if (g_hookCameraPed == (DWORD)GameFindLocalPed())
    {
        *(BYTE*)0xc8a7c0 = 1;
        *(BYTE*)0xc8a7c1 = 1;
    }
    __asm popad
    __asm mov ebx, 0x73c260
    __asm jmp ebx
}
// Preserve the sign bit while replacing the remaining float bits by 1.0f.
// 0x000a3b00
__declspec(naked) void GameHook_000a3b00()
{
    // clang-format off
    __asm { mov eax,[esi+0x5a4]
        and eax,0x80000000
        or eax,0x3f800000
        mov [esi+0x5a4],eax
        ret }
    // clang-format on
}

// The non-null branch continues after GTA's original PUSH EDI prologue.
// 0x000a3b20
__declspec(naked) void GameHook_000a3b20()
{
    // clang-format off
    __asm { push edi
        mov edi,[esp+8]
        test edi,edi
        jz missing
        mov eax,0x4d41c5
        jmp eax
    missing:
        pop edi
        ret }
    // clang-format on
}

// 0x000a3b40
__declspec(naked) void GameHook_000a3b40()
{
    // clang-format off
    __asm {
        mov eax, dword ptr ds:[0xc17054]
        test eax, eax
        je hook_a3b50
        push 0x746929
        ret
    hook_a3b50:
        xor eax, eax
        ret
    }
    // clang-format on
}

// 0x000a3b60
__declspec(naked) void GameHook_000a3b60()
{
    // clang-format off
    __asm {
        mov edi, dword ptr [esp + 4]
        mov dword ptr [g_hookPickupBackend], edi
        mov dword ptr [g_hookCapture0018EB8C], ecx
        pushad
        mov edx, dword ptr [edi]
        mov ecx, edi
        call dword ptr [edx + 4]
        mov dword ptr [g_hookCapture0018E58C], eax
        popad
        mov eax, dword ptr fs:[0]
        mov edx, 0x4c3876
        jmp edx
    }
    // clang-format on
}

// 0x000a3b90
__declspec(naked) void GameHook_000a3b90()
{
    __asm pushad
    GameSetupD3DFog(0);
    __asm {
        popad
        mov edx, 0x5e7680
        call edx
        pushad
    }
    if (g_hookFogEnabled)
        GameSetupD3DFog(1);
    else
        GameSetupD3DFog(0);
    __asm popad
    __asm ret
}

// 0x000a3bc0
__declspec(naked) void GameHook_000a3bc0()
{
    __asm {
        mov eax, [esp+4]
        mov g_hookCapture0018E8C8, eax
        mov eax, [esp+8]
        mov g_hookCapture0018F340, eax
        mov eax, [esp+0xc]
        mov g_hookCapture0018EAA4, eax
        mov eax, [esp+0x10]
        mov g_hookCapture0018F33C, eax
        mov eax, [esp+0x14]
        mov g_hookCapture0018E544, eax
        mov eax, [esp+0x18]
        mov g_hookCapture0018E928, eax
        pushad
    }
    if (g_hookCapture0018E8C8 != 45 && g_pChat)
        g_pChat->AddDebugMessage("CPed::Say(%u,%u,%f,%u,%u,%u)", g_hookCapture0018E8C8, g_hookCapture0018F340, *(float*)&g_hookCapture0018EAA4, g_hookCapture0018F33C,
                                 g_hookCapture0018E544, g_hookCapture0018E928);
    __asm {
        popad
        mov eax, [esp+4]
        test ax, ax
        mov edx, 0x5effe7
        jmp edx
    }
}

// 0x0018f514

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a3c60
__declspec(naked) void GameHook_000a3c60()
{
    __asm pushad
    if (g_pNetGame && g_pNetGame->GetGangZonePool())
        g_pNetGame->GetGangZonePool()->Draw();
    __asm popad
    __asm ret
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a3c80
__declspec(naked) void GameHook_000a3c80()
{
    __asm pushad
    if (g_pNetGame && g_pNetGame->settings->useCJWalk)
    {
        __asm popad
        __asm mov [esi+0x4d4], eax
    }
    else
    {
        __asm popad
    }
    __asm ret
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a3ca0
__declspec(naked) void GameHook_000a3ca0()
{
    __asm mov g_hookPickupBackend, esi
    __asm pushad
    if (g_pNetGame && g_pNetGame->GetPickupPool())
        g_pNetGame->GetPickupPool()->SendNotification((g_hookPickupBackend - 0x9788c0) / 32);
    __asm {
        popad
        mov al, [esi+0x1c]
        cmp al, 6
        push 0x4579cb
        ret
    }
}

// 0x000a3ce0
__declspec(naked) void GameHook_000a3ce0()
{
    __asm mov g_hookRenderEsi, esi
    __asm mov g_hookRenderEbx, ebx
    __asm pushad
    if (!*(DWORD*)(g_hookRenderEbx + 4))
    {
        __asm {
            push g_hookRenderEsi
            mov eax, 0x739a40
            call eax
            add esp, 4
            popad
            mov dl, 0xff
        }
    }
    else
    {
        __asm {
            popad
            mov ecx, [ebx+4]
            mov dl, [ecx+0x36]
        }
    }
    __asm push 0x738f40
    __asm ret
}

// 0x0018de44

// EBP is an incoming GTA frame pointer, not a compiler-owned C++ frame.
// 0x000a3d20
__declspec(naked) void GameHook_000a3d20()
{
    // clang-format off
    __asm { cmp dword ptr ds:[esi-0x20],0x27
        mov edi,ss:[ebp]
        jne fallback
        mov eax,[esp]
        cmp ds:[esi-0x1c],eax
        jne fallback
        mov eax,0x738880
        jmp eax
    fallback:
        mov eax,0x7388db
        jmp eax }
    // clang-format on
}

// Raw entry ABI: weapon ECX=ped; ped control ECX=this, [ESP+4]=ped;
// vehicle ECX=vehicle. Vehicle control preserves PUSHAD registers.

// 0x000a3d50
__declspec(naked) void GameHook_000a3d50()
{
    // clang-format off
    __asm {
        push esi
        test ecx, ecx
        je hook_a3d64
        mov esi, dword ptr ss:[esp + 8]
        mov eax, dword ptr ds:[esi]
        mov edx, 0x63a047
        jmp edx
    hook_a3d64:
        mov esi, 0x63a04d
        jmp esi
    }
    // clang-format on
}

// 0x000a3d70
__declspec(naked) void GameHook_000a3d70()
{
    // clang-format off
    __asm {
        test eax, eax
        je hook_a3d82
        mov ecx, 0x47eab8
        mov cl, byte ptr ds:[0xa43c7c]
        jmp ecx
    hook_a3d82:
        mov esi, 0x47eaca
        jmp esi
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a3d90
__declspec(naked) void GameHook_000a3d90()
{
    __asm {
        sub esp, 0x20
        push esi
        push edi
        mov edi, [esp+0x2c]
        pushad
        mov g_hookPedControlThis, edi
    }
    g_hookMenuTextResult = 0;
    if (g_pNetGame && ((char*)g_hookPedControlThis)[0] == 'S' && ((char*)g_hookPedControlThis)[1] == 'A' && ((char*)g_hookPedControlThis)[2] == 'M' &&
        ((char*)g_hookPedControlThis)[3] == 'P' && g_pNetGame->GetMenuPool())
        g_hookMenuTextResult = (DWORD)g_pNetGame->GetMenuPool()->GetTextPointer((char*)g_hookPedControlThis + 4);
    __asm popad
    if (g_hookMenuTextResult)
    {
        __asm {
            mov eax, g_hookMenuTextResult
            pop edi
            pop esi
            add esp, 0x20
            ret 4
        }
    }
    __asm mov eax, 0x6a0059
    __asm jmp eax
}
// 0x000a3e40
__declspec(naked) void GameHook_000a3e40()
{
    __asm mov eax, [esp]
    __asm mov g_hookRandomReturn, eax
    rand();
    __asm ret
}

// 0x000a3e50
__declspec(naked) void GameHook_000a3e50()
{
    // clang-format off
    __asm { test ecx,ecx
        jnz present
        ret
    present:
        mov eax,[ecx+0x1c]
        shr eax,31
        cmp eax,1
        jne original
        ret
    original:
        mov edx,0x54dfb0
        jmp edx }
    // clang-format on
}

// 0x000a3e70
__declspec(naked) void GameHook_000a3e70()
{
    __asm {
        mov eax, [esp+4]
        mov g_hookCapture0018EAB0, eax
        mov eax, [esp+8]
        mov g_hookCapture0018F350, eax
    }
    UnFuck((void*)0x6d64f0, 1);
    *(BYTE*)0x6d64f0 = 0xc3;
    __asm {
        push 0
        push g_hookCapture0018EAB0
        mov edx, 0x811c80
        call edx
        pop edx
        pop edx
        mov edx, 0x4c8848
        cmp byte ptr [esp+8], 0xff
        jmp edx
    }
}

// Raw installed callback: EAX returns the preview-ped backing storage.
// 0x000a3ec0
__declspec(naked) void GameHook_000a3ec0()
{
    // clang-format off
    __asm {
        mov eax,offset g_gamePreviewPed
        ret
    }
    // clang-format on
}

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
// 0x000a3f30
__declspec(naked) void GameHook_000a3f30()
{
    __asm {
        mov edx, [esp]
        mov g_hookAnimationReturn, edx
        mov edx, [esp+4]
        mov g_hookAnimationClump, edx
        mov edx, [esp+8]
        mov g_hookAnimationGroup, edx
        mov edx, [esp+12]
        mov g_hookAnimationId, edx
        pushad
    }
    g_hookAnimationPed = (DWORD)GameFindLocalPed();
    if (g_hookAnimationPed)
        g_hookAnimationLocalClump = *(DWORD*)(g_hookAnimationPed + 0x18);
    else
        g_hookAnimationLocalClump = 0;
    if (g_hookAnimationClump == g_hookAnimationLocalClump && (g_hookAnimationGroup || g_hookAnimationId != 0xa0))
    {
        g_hookAnimationType = 1;
        g_hookQueuedAnimationGroup = g_hookAnimationGroup;
        g_hookQueuedAnimationId = g_hookAnimationId;
    }
    __asm {
        popad
        mov eax, [esp+12]
        mov edx, ds:[0xb4ea34]
        jmp g_hookAnimationContinueA
    }
}

// 0x000a3fe0
__declspec(naked) void GameHook_000a3fe0()
{
    __asm {
        mov edx, [esp]
        mov g_hookAnimationReturn, edx
        mov edx, [esp+4]
        mov g_hookAnimationClump, edx
        mov edx, [esp+8]
        mov g_hookAnimationGroup, edx
        mov edx, [esp+12]
        mov g_hookAnimationId, edx
        mov edx, [esp+16]
        mov g_hookAnimationBlend, edx
        pushad
    }
    g_hookAnimationPed = (DWORD)GameFindLocalPed();
    if (g_hookAnimationPed)
        g_hookAnimationLocalClump = *(DWORD*)(g_hookAnimationPed + 0x18);
    else
        g_hookAnimationLocalClump = 0;
    if (g_hookAnimationClump == g_hookAnimationLocalClump && (g_hookAnimationGroup || g_hookAnimationId != 0xa0))
    {
        g_hookAnimationType = 2;
        g_hookQueuedAnimationGroup = g_hookAnimationGroup;
        g_hookQueuedAnimationId = g_hookAnimationId;
        g_hookQueuedAnimationBlend = g_hookAnimationBlend;
    }
    __asm {
        popad
        sub esp, 0x14
        mov ecx, [esp+0x18]
        jmp g_hookAnimationContinueB
    }
}

// 0x000a40a0
__declspec(naked) void GameHook_000a40a0()
{
    __asm {
        mov edx, [esp]
        mov g_hookAnimationReturn, edx
        mov edx, [esp+4]
        mov g_hookAnimationClump, edx
        mov edx, [esp+8]
        mov g_hookCapture0018EB1C, edx
        mov edx, [esp+12]
        mov g_hookAnimationId, edx
        mov edx, [esp+16]
        mov g_hookAnimationBlend, edx
        pushad
    }
    g_hookAnimationPed = (DWORD)GameFindLocalPed();
    if (g_hookAnimationPed)
        g_hookAnimationLocalClump = *(DWORD*)(g_hookAnimationPed + 0x18);
    else
        g_hookAnimationLocalClump = 0;
    __asm {
        popad
        push -1
        push 0x83bd6b
        jmp g_hookCapture00151AAC
    }
}

// 0x000a4110
__declspec(naked) void GameHook_000a4110()
{
    __asm {
        mov edx, [esp+4]
        mov g_hookAnimationClump, edx
        mov edx, [esp+8]
        mov g_hookCapture0018F558, edx
        mov edx, [esp+0xc]
        mov g_hookAnimationGroup, edx
        mov edx, [esp+0x10]
        mov g_hookAnimationId, edx
        pushad
    }
    g_hookCapture0018F55C = GameGetAnimationGroupKey(g_hookAnimationGroup, g_hookAnimationId);
    g_hookCapture00151AB4 = GameFindAnimationByKey(g_hookCapture0018F55C);
    __asm popad
    __asm jmp g_hookCapture00151AB0
}
// 0x000a4170
__declspec(naked) void GameHook_000a4170()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookRecordReturn18E8B8], eax
        pushad
        popad
        mov eax, 0x4c95c0
        jmp eax
    }
    // clang-format on
}

// 0x000a4190
__declspec(naked) void GameHook_000a4190()
{
    __asm mov eax, [esp+4]
    __asm mov g_hookFreedBuffer, eax
    __asm pushad
    if (g_hookKeepBuffer && g_hookCachedBuffer && g_hookFreedBuffer == g_hookCachedBuffer)
    {
        __asm popad
        __asm mov eax, 1
        __asm ret
    }
    __asm {
        popad
        push esi
        mov esi, [esp+8]
        push esi
        mov edx, g_gameHookFarClipReturn
        jmp edx
    }
}

// 0x000a41d0
void* GameGetVehiclePlateTexture()
{
    if (g_hookCachedBuffer)
    {
        // clang-format off
        __asm {
            mov eax, g_hookCachedBuffer
            mov edx, 0x34
            lea esi, [edx+eax]
            mov eax, [esi]
            mov g_devicePlateTexture, eax
        }
        // clang-format on
        return g_devicePlateTexture;
    }
    return 0;
}

// Native leaves the cache published during the hooked raster-destroy call.
// 0x000a4200
void GameReleaseCachedRasterBuffer()
{
    DWORD func = 0x7fb060;
    if (g_gameVersion == 1)
        func = 0x7fb020;
    if (g_hookCachedBuffer)
    {
        // clang-format off
        __asm {
            push g_hookCachedBuffer
            mov edx, func
            call edx
            pop edx
        }
        // clang-format on
    }
    g_hookCachedBuffer = 0;
}

// 0x000a4240
void* GameAllocateHookBuffer()
{
    if (g_gameVersion == 1)
        g_hookAllocateFunction = 0x7fb230;
    __asm {
        push 0x604
        push 0x20
        push 0x10
        push 0x40
        mov ebx, g_hookAllocateFunction
        call ebx
        mov g_hookCachedBuffer, eax
        pop ebx
        pop ebx
        pop ebx
        pop ebx
    }
}

// Preserve the native sticky allocator selection and four POP EBX operations.
// 0x000a4280
__declspec(naked) void GameHook_000a4280()
{
    if (!g_hookCachedBuffer)
    {
        if (g_gameVersion == 1)
            g_hookAllocateFunction = 0x7fb230;
        __asm {
            push 0x604
            push 0x20
            push 0x10
            push 0x40
            mov ebx, g_hookAllocateFunction
            call ebx
            mov g_hookCachedBuffer, eax
            pop ebx
            pop ebx
            pop ebx
            pop ebx
        }
    }
    __asm mov eax, g_hookCachedBuffer
    __asm ret
}

// 0x000a42c0
__declspec(naked) void GameHook_000a42c0()
{
    // clang-format off
    __asm { mov g_hookSavedEsi,esi
        ret }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.
// 0x000a42d0
__declspec(naked) void GameHook_000a42d0()
{
    __asm {
        mov eax, [esp]
        mov g_hookMaterialReturn, eax
        mov g_hookMaterialBackend, ecx
        pushad
    }
    if (g_hookMaterialBackend)
        g_clientCrashLastRenderedObject = *(WORD*)(g_hookMaterialBackend + 0x22);
    g_hookObjectDrawWrapper = 0;
    if (g_pNetGame && g_hookMaterialBackend && *(DWORD*)(g_hookMaterialBackend + 0x1c) & 0x80000000)
    {
        g_hookObjectDrawWrapper = g_pNetGame->GetObjectPool()->Find((void*)g_hookMaterialBackend);
        if (g_hookObjectDrawWrapper)
        {
            g_hookObjectDrawWrapper->BeforeMaterialRender();
        }
        else
        {
            g_hookMaterialPlayerPool = g_pNetGame->GetPlayerPool();
            if (g_hookMaterialPlayerPool)
            {
                g_hookObjectDrawWrapper = g_hookMaterialPlayerPool->FindAccessory((void*)g_hookMaterialBackend);
                if (g_hookObjectDrawWrapper)
                    g_hookObjectDrawWrapper->BeforeMaterialRender();
            }
        }
    }
    if (g_debugScriptObjects && g_hookMaterialBackend && *(DWORD*)(g_hookMaterialBackend + 0x1c) & 0x80000000)
    {
        g_hookObjectDrawWrapper = g_debugScriptObjects->Find((void*)g_hookMaterialBackend);
        if (g_hookObjectDrawWrapper)
            g_hookObjectDrawWrapper->BeforeMaterialRender();
    }
    __asm {
        popad
        mov eax, 0x59f180
        call eax
        pushad
    }
    if (g_pNetGame && g_hookObjectDrawWrapper)
        g_hookObjectDrawWrapper->AfterMaterialRender();
    if (g_debugScriptObjects && g_hookObjectDrawWrapper)
        g_hookObjectDrawWrapper->AfterMaterialRender();
    __asm popad
    __asm ret
}

// 0x000a43d0
__declspec(naked) void GameHook_000a43d0()
{
    __asm {
        mov eax, [esp]
        mov g_hookCapture0018EAA8, eax
        mov eax, [esp+4]
        mov g_hookCapture0018F594, eax
        mov eax, [esp+8]
        mov g_hookCapture0018EB78, eax
        mov eax, [esp+0xc]
        mov g_hookCapture0018E5C4, eax
        mov eax, [esp+0x10]
        mov g_hookCapture0018E5D8, eax
        mov eax, [esp+0x14]
        mov g_hookCapture0018F354, eax
        pushad
    }
    if (g_hookCapture0018F594 == (DWORD)GameFindLocalPed() && g_pNetGame && g_pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPed()->HasDanceState())
    {
        __asm popad
        __asm ret 0x14
    }
    __asm popad
    __asm mov eax, 0x6a6ae0
    __asm jmp eax
}

// 0x000a4450
__declspec(naked) void GameHook_000a4450()
{
    __asm mov g_hookCapture0018F598, esi
    __asm pushad
    if (g_pNetGame)
    {
        g_hookCapture0018F59C = (DWORD)g_pNetGame->GetVehiclePool();
        g_hookCapture00151AC4 = ((CVehiclePool*)g_hookCapture0018F59C)->Find((void*)g_hookCapture0018F598);
        if (g_hookCapture00151AC4 != 0xffff)
        {
            g_hookCapture0018F5A0 = (DWORD)((CVehiclePool*)g_hookCapture0018F59C)->Get(g_hookCapture00151AC4);
            if (g_hookCapture0018F5A0)
            {
                if (((CVehicle*)g_hookCapture0018F5A0)->GetField54())
                    *(BYTE*)(g_hookCapture0018F598 + 0x428) |= 0x40;
                else
                    *(BYTE*)(g_hookCapture0018F598 + 0x428) &= 0xbf;
            }
        }
    }
    __asm popad
    __asm mov eax, 0x6d55c0
    __asm jmp eax
}

// 0x000a4510
__declspec(naked) void GameHook_000a4510()
{
    __asm {
        mov g_hookCapture0018E80C, ecx
        mov eax, [esp]
        mov g_hookCapture0018F35C, eax
        mov eax, [esp+4]
        mov g_hookCapture0018F358, eax
        mov eax, [esp+8]
        mov g_hookCapture0018E54C, eax
        mov eax, [esp+0xc]
        mov g_hookCapture0018E92C, eax
        mov eax, [esp+0x10]
        mov g_hookCapture0018F338, eax
        pushad
        push g_hookCapture0018F338
        push g_hookCapture0018E92C
        push g_hookCapture0018E54C
        push g_hookCapture0018F358
        mov ecx, g_hookCapture0018E80C
        mov edx, 0x521500
        call edx
    }
    g_pGame->GetPlayerPed()->GetAimOffsetMatrix(&g_hookAimOffsetMatrix);
    if (g_pGame->GetPlayerPed()->IsInVehicle())
    {
        g_hookCapture0018F380 = (DWORD)g_pGame->GetPlayerPed()->GetVehicle();
        if (g_hookCapture0018F380)
        {
            memcpy(&g_hookMountedMatrix, *(void**)(g_hookCapture0018F380 + 0x14), sizeof(CMatrix));
            GameRotateRwMatrixOnAxis(&g_hookMountedMatrix, 2, 90.0f);
            GameRotateRwMatrixOnAxis(&g_hookMountedMatrix, 0, 90.0f);
            g_hookCapture0018EB74 = (DWORD)AimStuff::GetInternalAim();
            ((CameraAim*)g_hookCapture0018EB74)->front.x = g_hookMountedMatrix.right.x;
            ((CameraAim*)g_hookCapture0018EB74)->front.y = g_hookMountedMatrix.right.y;
            ((CameraAim*)g_hookCapture0018EB74)->front.z = g_hookMountedMatrix.right.z;
            ((CameraAim*)g_hookCapture0018EB74)->up.x = g_hookMountedMatrix.up.x;
            ((CameraAim*)g_hookCapture0018EB74)->up.y = g_hookMountedMatrix.up.y;
            ((CameraAim*)g_hookCapture0018EB74)->up.z = g_hookMountedMatrix.up.z;
        }
    }
    *(float*)(g_hookCapture0018E80C + 0x19c) = g_hookAimOffsetMatrix.position.x;
    *(float*)(g_hookCapture0018E80C + 0x1a0) = g_hookAimOffsetMatrix.position.y;
    *(float*)(g_hookCapture0018E80C + 0x1a4) = g_hookAimOffsetMatrix.position.z;
    __asm popad
    __asm ret 0x10
}

// 0x000a4680
__declspec(naked) void GameHook_000a4680()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018EAAC], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018F490], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018F344], eax
        pushad
        popad
        mov eax, 0x40c6b0
        jmp eax
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.
// 0x000a46b0
__declspec(naked) void GameHook_000a46b0()
{
    // clang-format off
    __asm {
        mov edx, 0x5647f0
        call edx
        pushad
    }
    // clang-format on
    if (g_pNetGame && g_pNetGame->GetPlayerPool())
        g_pNetGame->GetPlayerPool()->GetLocalPlayer()->ApplySurfingPhysics();
    if (g_pNetGame && g_pNetGame->GetPlayerPool()) {
        for (g_hookSurfingIndex = 0; g_hookSurfingIndex != 1004; g_hookSurfingIndex++) {
            if (g_pNetGame->GetPlayerPool()->IsConnected((WORD)g_hookSurfingIndex)) {
                g_hookSurfingRemote = g_pNetGame->GetPlayerPool()->GetPlayer((WORD)g_hookSurfingIndex);
                if (g_hookSurfingRemote && g_hookSurfingRemote->m_state.ped && g_hookSurfingRemote->m_state.playerState)
                    g_hookSurfingRemote->ApplySurfingMatrix();
            }
        }
    }
    // clang-format off
    __asm {
        popad
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a4770
__declspec(naked) void GameHook_000a4770()
{
    if (g_pGame && g_pGame->GetPlayerPed() && g_pGame->GetPlayerPed()->IsInVehicle() && g_pGame->GetPlayerPed()->IsPassenger())
    {
        __asm lea eax, g_hookPassengerCameraPosition
        __asm ret
    }
    __asm mov edx, 0x56e090
    __asm jmp edx
}

// 0x000a47d0
__declspec(naked) void GameHook_000a47d0()
{
    __asm {
        mov eax, [esp+4]
        mov g_hookMarker, eax
        mov eax, [esp+8]
        mov g_hookMarkerArgument, eax
        pushad
    }
    if (g_hookMarker && GameShouldSuppressMarker(*(int*)(g_hookMarker + 0x1c), *(float*)g_hookMarker, *(float*)(g_hookMarker + 4), *(float*)(g_hookMarker + 8)))
        *(DWORD*)(g_hookMarker + 0x1c) = 19300;
    if (g_hookSuppressAllMarkers)
        *(DWORD*)(g_hookMarker + 0x1c) = 19300;
    __asm {
        popad
        push -1
        push 0x83c931
        mov eax, 0x538097
        jmp eax
    }
}

// 0x000a4850
__declspec(naked) void GameHook_000a4850()
{
    __asm mov eax, [esp]
    __asm mov g_hookRenderReturn, eax
    __asm pushad
    UnFuck((void*)0x4096aa, 3);
    memset((void*)0x4096aa, 0x90, 3);
    __asm {
        popad
        mov eax, 0x533d30
        call eax
        pushad
    }
    memcpy((void*)0x4096aa, g_hookRenderRestore, 3);
    __asm popad
    __asm ret
}

// 0x000a48a0
__declspec(naked) void GameHook_000a48a0()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookRenderReturn], eax
        mov dword ptr [g_hookRecordEcx18F5C8], ecx
        pushad
        popad
        mov eax, 0x5a2bd0
        jmp eax
    }
    // clang-format on
}

// 0x000a48c0
__declspec(naked) void GameHook_000a48c0()
{
    __asm {
        mov eax, [esp]
        mov g_hookRenderReturn, eax
        mov g_hookRenderObject, ecx
        pushad
    }
    if (*(WORD*)(g_hookRenderObject + 0x22) == 3586 || *(WORD*)(g_hookRenderObject + 0x22) == 3743 || *(WORD*)(g_hookRenderObject + 0x22) == 8980 ||
        *(WORD*)(g_hookRenderObject + 0x22) == 8979)
    {
        UnFuck((void*)0x71791f, 5);
        memset((void*)0x71791f, 0x90, 5);
        __asm {
            popad
            mov eax, 0x534030
            call eax
            pushad
        }
        memcpy((void*)0x71791f, g_hookObjectRestore, 5);
        __asm popad
        __asm ret
    }
    __asm popad
    __asm mov eax, 0x534030
    __asm jmp eax
}

// 0x000a4960
__declspec(naked) void GameHook_000a4960()
{
    // clang-format off
    __asm pushad
    // clang-format on
    UnFuck((void*)0x858ba4, 4);
    UnFuck((void*)0x858f84, 4);
    g_hookSavedFontA = *(DWORD*)0x858ba4;
    g_hookSavedFontB = *(DWORD*)0x858f84;
    *(DWORD*)0x858ba4 = 0x42200000;
    *(DWORD*)0x858f84 = 0x42480000;
    // clang-format off
    __asm {
        popad
        mov eax,0x717d30
        call eax
        pushad
    }
    // clang-format on
    *(DWORD*)0x858ba4 = g_hookSavedFontA;
    *(DWORD*)0x858f84 = g_hookSavedFontB;
    // clang-format off
    __asm {
        popad
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a49d0
__declspec(naked) void GameHook_000a49d0()
{
    __asm mov g_hookTrailerBackend, ecx
    __asm pushad
    if (g_pNetGame && !g_vehicleDetachingTrailer && g_hookTrailerBackend && *(float*)(g_hookTrailerBackend + 0x4c0) > 0.0f)
    {
        g_hookTrailerPool = g_pNetGame->GetVehiclePool();
        g_hookTrailerId = g_hookTrailerPool->Find(*(void**)(g_hookTrailerBackend + 0x4c4));
        if (g_hookTrailerId != 0xffff)
        {
            g_hookTrailerVehicle = g_hookTrailerPool->Get(g_hookTrailerId);
            if (g_hookTrailerVehicle && !g_hookTrailerVehicle->DriverIsPlayerPed() && g_hookTrailerVehicle->m_pTrailer)
            {
                __asm popad
                __asm ret
            }
        }
    }
    __asm popad
    __asm mov eax, 0x6a4400
    __asm jmp eax
}

// 0x000a4aa0
__declspec(naked) void GameHook_000a4aa0()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookCapture0018E540], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018F360], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018EAA0], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018E874], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookCapture0018EB70], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [g_hookCapture0018E818], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [g_hookCapture0018E924], eax
        pushad
        popad
        push dword ptr [g_hookCapture0018E924]
        push dword ptr [g_hookCapture0018E818]
        push dword ptr [g_hookCapture0018EB70]
        push dword ptr [g_hookCapture0018E874]
        push dword ptr [g_hookCapture0018EAA0]
        push dword ptr [g_hookCapture0018F360]
        mov ecx, dword ptr [g_hookCapture0018E540]
        mov eax, 0x514970
        call eax
        pushad
        popad
        ret 0x18
    }
    // clang-format on
}

// 0x000a4b20
__declspec(naked) void GameHook_000a4b20()
{
    __asm {
        mov ebx, [esp+4]
        mov g_hookCapture0018F5E4, ebx
        mov ebx, [esp+8]
        mov g_hookCapture0018E564, ebx
        mov ebx, [esp+0xc]
        mov g_hookCapture0018E814, ebx
        pushad
    }
    if (g_pGame && g_pGame->GetPlayerPed())
        g_pGame->GetPlayerPed()->GetCameraAimRay(&g_hookAimRayOrigin, &g_hookAimRayTarget);
    __asm popad
    __asm mov ebx, 0x742300
    __asm jmp ebx
}

// 0x000a4b80
__declspec(naked) void GameHook_000a4b80()
{
    __asm {
        mov ebx, [esp+4]
        mov g_hookCapture0018F5E4, ebx
        mov ebx, [esp+8]
        mov g_hookCapture0018E564, ebx
        mov ebx, [esp+0xc]
        mov g_hookCapture0018E814, ebx
        mov ebx, [esp+0x10]
        mov g_hookCapture0018E8D4, ebx
        mov ebx, [esp+0x14]
        mov g_hookCapture0018F34C, ebx
        mov ebx, [esp+0x18]
        mov g_hookCapture0018E86C, ebx
        mov ebx, [esp+0x1c]
        mov g_hookCapture0018F368, ebx
        pushad
    }
    if (g_pGame && g_pGame->GetPlayerPed())
        g_pGame->GetPlayerPed()->GetCameraAimRay(&g_hookAimRayOrigin, &g_hookAimRayTarget);
    __asm popad
    __asm mov ebx, 0x73fb10
    __asm jmp ebx
}

// 0x000a4c10
__declspec(naked) void GameHook_000a4c10()
{
    __asm {
        mov eax, [esp+4]
        push eax
        mov eax, 0x5618d0
        call eax
        pop edx
        pushad
    }
    if (g_pGame)
        g_pGame->ProcessFrameLimiter();
    __asm popad
    __asm ret
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a4c30
__declspec(naked) void GameHook_000a4c30()
{
    __asm {
        mov g_hookObjectSavedStack, esp
        mov g_hookObjectBackend, ecx
        pushad
        mov ecx, g_hookObjectBackend
        mov ebx, 0x546ff0
        call ebx
        mov g_hookObjectResult, eax
    }
    if (g_pNetGame && g_pNetGame->GetObjectPool())
    {
        g_hookObjectRotationWrapper = g_pNetGame->GetObjectPool()->Find((void*)g_hookObjectBackend);
        if (g_hookObjectRotationWrapper)
            g_hookObjectRotationWrapper->UpdateAttachedObjectRotation();
    }
    __asm popad
    __asm mov eax, g_hookObjectResult
    __asm ret
}

// 0x000a4c90
__declspec(naked) void GameHook_000a4c90()
{
    if (g_pGame->IsMenuVisible())
        __asm ret
    __asm mov edx, 0x69efc0
    __asm jmp edx
}

// 0x000a4cb0
__declspec(naked) void GameHook_000a4cb0()
{
    // clang-format off
    __asm {
        pushad
        popad
        mov eax, 0x61e3f0
        jmp eax
    }
    // clang-format on
}

// 0x000a4cc0
__declspec(naked) void GameHook_000a4cc0()
{
    __asm {
        mov eax, [esp+4]
        mov edx, g_hookCapture0018F608
        cmp eax, edx
        je patched
        mov edx, 0x554230
        jmp edx
    patched:
        mov edx, [esp+4]
        mov g_hookCapture0018F60C, edx
        mov edx, [esp+8]
        mov g_hookCapture0018F348, edx
        pushad
    }
    memcpy(g_hookCapture0018E7E4, (void*)0xb76870, 12);
    memcpy((void*)0xb76870, g_hookPatchOverride151AD4, 12);
    UnFuck((void*)0x5543c0, 32);
    memset((void*)0x5543c0, 0x90, 22);
    memset((void*)0x5543dc, 0x90, 2);
    __asm {
        push g_hookCapture0018F348
        push g_hookCapture0018F60C
        mov edx, 0x554230
        call edx
        mov g_hookCapture0018F610, eax
        pop edx
        pop edx
    }
    memcpy((void*)0xb76870, g_hookCapture0018E7E4, 12);
    memcpy((void*)0x5543c0, g_hookRestore5543C0, 22);
    memcpy((void*)0x5543dc, &g_hookRestore5543DC, 2);
    __asm popad
    __asm mov eax, g_hookCapture0018F610
    __asm ret
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a4df0
__declspec(naked) void GameHook_000a4df0()
{
    __asm mov eax, 0x553aa0
    __asm call eax
    if (g_pNetGame)
    {
        g_hookObjectDrawPool = g_pNetGame->GetObjectPool();
        if (g_hookObjectDrawPool)
            g_hookObjectDrawPool->Draw();
    }
    if (g_debugScriptObjects)
        g_debugScriptObjects->Draw();
    __asm ret
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a4e30
__declspec(naked) void GameHook_000a4e30()
{
    __asm mov eax, 0x5531e0
    __asm call eax
    if (g_pNetGame)
    {
        g_hookObjectDrawPool = g_pNetGame->GetObjectPool();
        if (g_hookObjectDrawPool)
            g_hookObjectDrawPool->DrawLast();
    }
    if (g_debugScriptObjects)
        g_debugScriptObjects->DrawLast();
    __asm ret
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a4e70
__declspec(naked) void GameHook_000a4e70()
{
    __asm push esi
    __asm mov esi, [esp + 8]
    __asm mov g_hookObjectDrawBackend, esi
    __asm pushad
    if (g_pNetGame && g_hookObjectDrawBackend && *(DWORD*)g_hookObjectDrawBackend == 0x866f60 && (*(DWORD*)(g_hookObjectDrawBackend + 0x1c) & 0x80000000))
    {
        g_hookObjectDrawWrapper = g_pNetGame->GetObjectPool()->Find((void*)g_hookObjectDrawBackend);
        if (g_hookObjectDrawWrapper && (g_hookObjectDrawWrapper->hasMaterials || g_hookObjectDrawWrapper->streamingDistance > 300.0f || g_hookObjectDrawWrapper->timeVisibilityEnabled))
        {
            __asm popad
            __asm pop esi
            __asm ret
        }
    }
    if (g_debugScriptObjects && g_hookObjectDrawBackend && *(DWORD*)g_hookObjectDrawBackend == 0x866f60 && (*(DWORD*)(g_hookObjectDrawBackend + 0x1c) & 0x80000000))
    {
        g_hookObjectDrawWrapper = g_debugScriptObjects->Find((void*)g_hookObjectDrawBackend);
        if (g_hookObjectDrawWrapper && (g_hookObjectDrawWrapper->hasMaterials || g_hookObjectDrawWrapper->streamingDistance > 300.0f))
        {
            __asm popad
            __asm pop esi
            __asm ret
        }
    }
    // clang-format off
    __asm {
        popad
        mov esi, g_hookObjectDrawBackend
        movsx eax, word ptr [esi + 0x22]
        mov edx, 0x5534b9
        jmp edx
    }
    // clang-format on
}

// 0x000a4fa0
BOOL GameShouldBlockVehicleDamage(void* vehicle, void* attacker, DWORD unused)
{
    if (g_pNetGame && g_pGame && g_pGame->GetPlayerPed() && g_pGame->GetPlayerPed()->IsInVehicle() && !g_pGame->GetPlayerPed()->IsPassenger() &&
        g_pGame->GetPlayerPed()->GetVehicle() == vehicle)
    {
        g_hookDamagePlayerId = GameResolveDamagePlayer(attacker);
        if (g_hookDamagePlayerId != 0xffff)
        {
            g_hookDamagePlayerPool = g_pNetGame->GetPlayerPool();
            if (g_hookDamagePlayerPool)
            {
                if (g_pNetGame->settings->unknown22)
                {
                    BYTE team = g_hookDamagePlayerPool->local->m_state.team;
                    if (team == 0xff)
                        return FALSE;
                    if (g_pNetGame->GetPlayerPool()->GetPlayer(g_hookDamagePlayerId)->m_state.team == team)
                        return TRUE;
                }
                return FALSE;
            }
        }
    }
    return FALSE;
}

// 0x000a5090
__declspec(naked) void GameHook_000a5090()
{
    // clang-format off
    __asm {
        mov g_hookVehicleDamageReceiver,ecx
        mov eax,[esp]
        mov g_hookVehicleDamageReturn,eax
        mov eax,[esp+4]
        mov g_hookVehicleDamageAttacker,eax
        mov eax,[esp+8]
        mov g_hookVehicleDamageWord,eax
        pushad
    }
    // clang-format on
    g_hookVehicleDamageBlocked = GameShouldBlockVehicleDamage((void*)g_hookVehicleDamageReceiver, (void*)g_hookVehicleDamageAttacker, g_hookVehicleDamageWord);
    // clang-format off
    __asm popad
    // clang-format on
    if (g_hookVehicleDamageBlocked) {
        // clang-format off
        __asm {
            xor eax,eax
            ret 18h
        }
        // clang-format on
    }
    if (g_gameVersion == 1) {
        // clang-format off
        __asm {
            push -1
            mov eax,404cdch
            jmp eax
        }
        // clang-format on
    } else {
        // clang-format off
        __asm {
            push -1
            mov eax,404ce3h
            jmp eax
        }
        // clang-format on
    }
}

// 0x000a5100
__declspec(naked) void GameHook_000a5100()
{
    __asm {
        mov g_hookPedQueryThis, ecx
        mov eax, [esp+4]
        mov g_hookPedQueryPed, eax
        pushad
    }
    if (g_pNetGame && g_hookPedQueryPed == (DWORD)GameFindLocalPed() && *g_clientCrashPedContext)
    {
        __asm {
            popad
            xor eax, eax
            mov al, 1
            ret 4
        }
    }
    __asm {
        popad
        sub esp, 12
        push esi
        mov esi, ecx
        mov eax, 0x4b35a6
        jmp eax
    }
}

// 0x000a5150
__declspec(naked) void GameHook_000a5150()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        test eax,eax
        jz missing
        mov eax,0x6ff350
        jmp eax
    missing:
        ret }
    // clang-format on
}

// Unreferenced in the original binary.
// 0x000a5160
int GameHook_000a5160()
{
    return 2;
}

// 0x000a5170
void __stdcall GameRecordBulletHit(const CVector* origin, const CVector* target, const CVector* collision, void** entity)
{
    (void)target;
    memset(&g_hookBulletHitData, 0, sizeof(g_hookBulletHitData));
    memcpy(&g_hookBulletHitData.origin, origin, 12);
    g_hookBulletHitData.target.x = collision->x;
    g_hookBulletHitData.target.y = collision->y;
    g_hookBulletHitData.target.z = collision->z;
    if (entity)
    {
        g_hookBulletHitEntity = *entity;
        if (g_hookBulletHitEntity && ((EntityBackendPrefix*)g_hookBulletHitEntity)->matrix)
        {
            if (!g_netStatsShotCompMode)
            {
                memset(&g_hookBulletInverseMatrix, 0, sizeof(g_hookBulletInverseMatrix));
                memset(&g_hookBulletOrthoMatrix, 0, sizeof(g_hookBulletOrthoMatrix));
                GameOrthoNormalizeRwMatrix(&g_hookBulletOrthoMatrix, ((EntityBackendPrefix*)g_hookBulletHitEntity)->matrix);
                GameInvertRwMatrix(&g_hookBulletInverseMatrix, &g_hookBulletOrthoMatrix);
                GameTransformPoint(&g_hookBulletHitData.offset, &g_hookBulletInverseMatrix, collision);
            }
            else
            {
                g_hookBulletHitData.offset.x = collision->x - ((EntityBackendPrefix*)g_hookBulletHitEntity)->matrix->position.x;
                g_hookBulletHitData.offset.y = collision->y - ((EntityBackendPrefix*)g_hookBulletHitEntity)->matrix->position.y;
                g_hookBulletHitData.offset.z = collision->z - ((EntityBackendPrefix*)g_hookBulletHitEntity)->matrix->position.z;
            }
            g_hookBulletHitData.entity = g_hookBulletHitEntity;
        }
    }
    g_pGame->GetPlayerPed()->SetBulletData(&g_hookBulletHitData);
}

// 0x000a5290
__declspec(naked) void GameHook_000a5290()
{
    __asm mov g_hookCapture0018F658, ecx
    __asm pushad
    if (g_pGame && g_pGame->UsingGamepad())
    {
        __asm popad
        __asm mov ecx, g_hookCapture0018F658
        __asm ret
    }
    __asm {
        mov ecx, g_hookCapture0018F658
        mov edx, 0x60dc50
        call edx
        popad
        mov ecx, g_hookCapture0018F658
        ret
    }
}

// 0x000a52d0
__declspec(naked) void GameHook_000a52d0()
{
    __asm {
        mov g_hookCapture0018F660, ecx
        mov eax, [esp+4]
        mov g_hookCapture0018F65C, eax
        pushad
    }
    if (g_pNetGame && g_pChat)
        g_pChat->AddDebugMessage("Joypad: %d LocalContext: %u UpdateCameraAim: %f %f %f", g_pGame->UsingGamepad(), g_hookLocalPedControl, ((CVector*)g_hookCapture0018F65C)->x,
                                 ((CVector*)g_hookCapture0018F65C)->y, ((CVector*)g_hookCapture0018F65C)->z);
    __asm {
        mov ecx, g_hookCapture0018F660
        push g_hookCapture0018F65C
        mov eax, 0x50cb10
        call eax
        popad
        ret 4
    }
}

// Unreferenced in the original binary.
// 0x000a5350
int GameHook_000a5350()
{
    return 0;
}

// 0x000a5360
DWORD GameProcessShotLineOfSight(const CVector* origin, CVector* target, void* collision, void** entity, DWORD buildings, DWORD vehicles, DWORD peds,
                                 DWORD objects, DWORD dummies, DWORD seeThrough, DWORD cameraIgnore, DWORD shootThrough)
{
    if (g_netStatsShotCompMode != 2 && g_pedFiringContext && g_pedFiringContext != g_pGame->GetPlayerPed())
    {
        if (g_pedFiringData && g_pedFiringData->entity && *(DWORD*)g_pedFiringData->entity != 0x863c40 && ((EntityBackendPrefix*)g_pedFiringData->entity)->matrix)
        {
            if (!g_netStatsShotCompMode)
            {
                GameTransformPoint(&g_hookAdjustedShotPoint, ((EntityBackendPrefix*)g_pedFiringData->entity)->matrix, &g_pedFiringData->offset);
            }
            else
            {
                g_hookAdjustedShotPoint.x = ((EntityBackendPrefix*)g_pedFiringData->entity)->matrix->position.x + g_pedFiringData->offset.x;
                g_hookAdjustedShotPoint.y = ((EntityBackendPrefix*)g_pedFiringData->entity)->matrix->position.y + g_pedFiringData->offset.y;
                g_hookAdjustedShotPoint.z = ((EntityBackendPrefix*)g_pedFiringData->entity)->matrix->position.z + g_pedFiringData->offset.z;
            }
            target->x = g_hookAdjustedShotPoint.x - origin->x + g_hookAdjustedShotPoint.x;
            target->y = g_hookAdjustedShotPoint.y - origin->y + g_hookAdjustedShotPoint.y;
            target->z = g_hookAdjustedShotPoint.z - origin->z + g_hookAdjustedShotPoint.z;
        }
    }
    g_hookShotLineResult = GameProcessLineOfSightRaw(origin, target, collision, entity, buildings, vehicles, peds, objects, dummies, seeThrough, cameraIgnore, shootThrough);
    if (g_netStatsShotCompMode != 2 && g_pedFiringContext && g_pedFiringContext != g_pGame->GetPlayerPed() && g_pedFiringData && !g_pedFiringData->entity)
    {
        if (*entity == GameFindLocalPed() ||
            (*(DWORD*)((BYTE*)GameFindLocalPed() + 0x46c) & 0x100 && *entity == *(void**)((BYTE*)GameFindLocalPed() + 0x58c)))
        {
            *entity = 0;
            ((CVector*)collision)->x = 0.0f;
            ((CVector*)collision)->y = 0.0f;
            ((CVector*)collision)->z = 0.0f;
            return 0;
        }
    }
    if (g_pedFiringContext && g_pedFiringContext == g_pGame->GetPlayerPed())
        GameRecordBulletHit(origin, target, (CVector*)collision, entity);
    return g_hookShotLineResult;
}

// 0x000a5540
__declspec(naked) void GameHook_000a5540()
{
    __asm {
        mov eax, [esp+4]
        mov g_hookShotArguments, eax
        mov eax, [esp+8]
        mov g_hookShotArguments[4], eax
        mov eax, [esp+0xc]
        mov g_hookShotArguments[8], eax
        mov eax, [esp+0x10]
        mov g_hookShotArguments[12], eax
        mov eax, [esp+0x14]
        mov g_hookShotArguments[16], eax
        mov eax, [esp+0x18]
        mov g_hookShotArguments[20], eax
        mov eax, [esp+0x1c]
        mov g_hookShotArguments[24], eax
        mov eax, [esp+0x20]
        mov g_hookShotArguments[28], eax
        pushad
    }
    if (g_hookShotArguments[0] != (DWORD)GameFindLocalPed())
    {
        __asm popad
        __asm ret 0x20
    }
    if (g_pNetGame && g_pNetGame->GetPlayerPool())
        g_pNetGame->GetPlayerPool()->ForceCollision();
    if (g_pGame && g_pGame->GetPlayerPed())
        g_pGame->GetPlayerPed()->FireWeapon();
    if (g_pNetGame && g_pNetGame->GetPlayerPool())
        g_pNetGame->GetPlayerPool()->RestoreCollision();
    __asm popad
    __asm ret 0x20
}

// 0x000a5600
__declspec(naked) void GameHook_000a5600()
{
    __asm mov eax, [esp+4]
    __asm mov g_hookShotArguments, eax
    __asm pushad
    if (g_hookShotArguments[0] != (DWORD)GameFindLocalPed())
    {
        __asm popad
        __asm ret 0xc
    }
    if (g_pGame && g_pGame->GetPlayerPed())
        g_pGame->GetPlayerPed()->FireWeapon();
    __asm popad
    __asm ret 0xc
}

// 0x000a5650
__declspec(naked) void GameHook_000a5650(DWORD creator, DWORD weapon, float x, float y, float z, float speedX, float speedY, float speedZ)
{
    __asm push ebp
    __asm mov ebp, esp
    speedX *= 50.0f;
    speedY *= 50.0f;
    speedZ *= 50.0f;
    // clang-format off
    __asm {
        push speedZ
        push speedY
        push speedX
        push z
        push y
        push x
        push weapon
        push creator
        mov edx, 0x736010
        call edx
        add esp, 0x20
        mov edx, 0x7360d0
        call edx
        pop ebp
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.
// 0x000a56b0
BYTE GameHook_000a56b0(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second)
{
    g_hookCollisionFirst = *first;
    g_hookCollisionSecond = *second;
    g_hookCollisionResult = 0;
    // clang-format off
    __asm {
        push second
        push first
        mov edx, 0x41ac40
        call edx
        mov g_hookCollisionResult, al
        pop edx
        pop edx
    }
    // clang-format on
    if (second->position.x > 3000.0f || second->position.x < -3000.0f || second->position.y > 3000.0f || second->position.y < -3000.0f)
    {
        if (g_pNetGame && !g_hookCollisionResult && g_pNetGame->GetObjectPool()->TestCollisionShapes(&g_hookCollisionFirst, &g_hookCollisionSecond))
            g_hookCollisionResult = 1;
        if (g_debugScriptObjects && !g_hookCollisionResult && g_debugScriptObjects->TestCollisionShapes(&g_hookCollisionFirst, &g_hookCollisionSecond))
            g_hookCollisionResult = 1;
        if (g_pNetGame && !g_pNetGame->disableVehicleCollisions && !g_hookCollisionResult && g_pNetGame->GetVehiclePool()->TestCollisionShapes(&g_hookCollisionFirst, &g_hookCollisionSecond))
            g_hookCollisionResult = 1;
    }
    return g_hookCollisionResult;
}

// 0x000a5820
__declspec(naked) void GameHook_000a5820()
{
    __asm pushad
    if (g_pNetGame && g_pNetGame->disableVehicleCollisions)
    {
        __asm popad
        __asm xor eax, eax
        __asm ret
    }
    __asm popad
    __asm mov eax, 0x41a990
    __asm jmp eax
}

// 0x000a5850
__declspec(naked) void GameHook_000a5850()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        test eax,eax
        jz skip
        mov ecx,[eax+0xfc]
        cmp ecx,0
        jne skip
        mov edx,0x563f40
        jmp edx
    skip:
        mov eax,1
        ret }
    // clang-format on
}

// Raw GTA collision method ABI; suppression returns with RET8.
// 0x000a5870
__declspec(naked) void GameHook_000a5870()
{
    __asm {
        mov g_hookContactThis, ecx
        mov edx, [esp]
        mov g_hookContactReturn, edx
        mov edx, [esp+4]
        mov g_hookContactOther, edx
        pushad
    }
    if (g_pNetGame && g_pNetGame->disableVehicleCollisions && g_hookContactThis && g_hookContactOther &&
        *(WORD*)(g_hookContactOther + 0x22) >= 400 && *(WORD*)(g_hookContactOther + 0x22) <= 611 && *(DWORD*)(g_hookContactThis + 0x460) &&
        *(DWORD*)(g_hookContactOther + 0x460))
    {
        __asm popad
        __asm mov eax, 0
        __asm ret 8
    }
    __asm popad
    __asm mov edx, 0x6ace70
    __asm jmp edx
}

// Raw GTA collision method ABI; suppression returns with RET8.
// 0x000a5910
__declspec(naked) void GameHook_000a5910()
{
    __asm {
        mov g_hookContactThis, ecx
        mov edx, [esp]
        mov g_hookContactReturn, edx
        mov edx, [esp+4]
        mov g_hookContactOther, edx
        pushad
    }
    if (g_pNetGame && g_pNetGame->disableVehicleCollisions && g_hookContactThis && g_hookContactOther &&
        *(WORD*)(g_hookContactOther + 0x22) >= 400 && *(WORD*)(g_hookContactOther + 0x22) <= 611 && *(DWORD*)(g_hookContactThis + 0x460) &&
        *(DWORD*)(g_hookContactOther + 0x460))
    {
        __asm popad
        __asm mov eax, 0
        __asm ret 8
    }
    __asm popad
    __asm mov edx, 0x6bdea0
    __asm jmp edx
}

// Raw GTA collision method ABI; suppression returns with RET8.
// 0x000a59b0
__declspec(naked) void GameHook_000a59b0()
{
    __asm {
        mov g_hookContactThis, ecx
        mov edx, [esp]
        mov g_hookContactReturn, edx
        mov edx, [esp+4]
        mov g_hookContactOther, edx
        pushad
    }
    if (g_pNetGame && g_pNetGame->disableVehicleCollisions && g_hookContactThis && g_hookContactOther &&
        *(WORD*)(g_hookContactOther + 0x22) >= 400 && *(WORD*)(g_hookContactOther + 0x22) <= 611 && *(DWORD*)(g_hookContactThis + 0x460) &&
        *(DWORD*)(g_hookContactOther + 0x460))
    {
        __asm popad
        __asm mov eax, 0
        __asm ret 8
    }
    __asm popad
    __asm mov edx, 0x6c8ae0
    __asm jmp edx
}

// Raw GTA collision method ABI; suppression returns with RET8.
// 0x000a5a50
__declspec(naked) void GameHook_000a5a50()
{
    __asm {
        mov g_hookContactThis, ecx
        mov edx, [esp]
        mov g_hookContactReturn, edx
        mov edx, [esp+4]
        mov g_hookContactOther, edx
        pushad
    }
    if (g_pNetGame && g_pNetGame->disableVehicleCollisions && g_hookContactThis && g_hookContactOther &&
        *(WORD*)(g_hookContactOther + 0x22) >= 400 && *(WORD*)(g_hookContactOther + 0x22) <= 611 && *(DWORD*)(g_hookContactThis + 0x460) &&
        *(DWORD*)(g_hookContactOther + 0x460))
    {
        __asm popad
        __asm mov eax, 0
        __asm ret 8
    }
    __asm popad
    __asm mov edx, 0x546d00
    __asm jmp edx
}

// Raw siren query returns AL. The one-shot path deliberately leaves upper EAX.
// 0x000a5af0
__declspec(naked) void GameHook_000a5af0()
{
    if (g_hookSirenOnce)
    {
        g_hookSirenOnce = 0;
        __asm mov al, 1
        __asm ret
    }
    __asm {
        mov g_hookSirenVehicle, ecx
        mov edx, 0x6d8470
        call edx
        mov g_hookSirenResult, al
    }
    if (!g_hookSirenResult)
    {
        __asm pushad
        if (g_pNetGame && g_pNetGame->GetVehiclePool())
        {
            g_hookSirenVehicleId = g_pNetGame->GetVehiclePool()->Find((void*)g_hookSirenVehicle);
            if (g_hookSirenVehicleId != 0xffff && g_pNetGame->GetVehiclePool()->Get(g_hookSirenVehicleId)->HasSiren())
                g_hookSirenResult = 1;
        }
        __asm popad
    }
    __asm mov al, g_hookSirenResult
    __asm ret
}

// 0x000a5b80
__declspec(naked) void GameUpdateWeather()
{
    // clang-format off
    __asm {
        mov edx, 0x72b850
        call edx
        ret
    }
    // clang-format on
}

// 0x000a5b90
__declspec(naked) void GameHook_000a5b90()
{
    // clang-format off
    __asm {
        mov edx,[esp+4]
        mov g_hookAudioArgument0,edx
        mov edx,[esp+8]
        mov g_hookAudioArgument1,edx
    }
    // clang-format on
    g_hookAudioSavedState = *(DWORD*)0xb72914;
    if (g_pGame && (*(BYTE**)g_pGame)[4])
        *(DWORD*)0xb72914 = 1;
    // clang-format off
    __asm {
        push g_hookAudioArgument1
        push g_hookAudioArgument0
        mov edx,0x505a00
        call edx
    }
    // clang-format on
    *(DWORD*)0xb72914 = g_hookAudioSavedState;
    // clang-format off
    __asm {
        ret 8
    }
    // clang-format on
}

// 0x000a5bf0
__declspec(naked) void GameHook_000a5bf0()
{
    // clang-format off
    __asm {
        cmp ebp,0
        jl custom_model_negative
        push esi
        push edi
        lea edi,[ebp+ebp*4]
        mov eax,0x4087f0
        jmp eax
    custom_model_negative:
        pop ebp
        pop ebx
        ret
    }
    // clang-format on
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

// Additional native control/camera/patch callbacks and their shared aggregates.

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

// Continue into GTA after its 44-byte local-frame allocation, forwarding the
// observed argument-byte override rather than translating this into a C++ call.
// 0x000a5d20
__declspec(naked) void GameHook_000a5d20()
{
    // clang-format off
    __asm { mov eax,[esp]
        mov g_hookRequestModelReturn,eax
        cmp eax,0x59e8f9
        je original
        mov eax,[esp+0x14]
        test eax,eax
        jz original
        mov byte ptr [esp+0x20],1
    original:
        sub esp,0x2c
        mov eax,0x407c37
        jmp eax }
    // clang-format on
}

// GTA SA virtual address: CPools::Initialise. Not called from anywhere.
__declspec(naked) void GameInitializePools()
{
    // clang-format off
    __asm {
        mov edx, 0x550f10
        call edx
        ret
    }
    // clang-format on
}

// 0x000a5d40
void GameWriteProtectedDword(DWORD address, DWORD value)
{
    DWORD oldProtection, ignoredProtection;
    VirtualProtect((void*)address, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)address = value;
    VirtualProtect((void*)address, 4, oldProtection, &ignoredProtection);
}

// 0x000a5d80
void GameInstallHook(DWORD address, DWORD function, DWORD storage, const BYTE* jumpCode, int size)
{
    DWORD oldProtect, ignored;
    VirtualProtect((void*)storage, 4, PAGE_EXECUTE_READWRITE, &oldProtect);
    *(DWORD*)storage = function;
    VirtualProtect((void*)storage, 4, oldProtect, &ignored);
    VirtualProtect((void*)address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    memcpy((void*)address, jumpCode, size);
    VirtualProtect((void*)address, size, oldProtect, &ignored);
}

// 0x000a5df0
void InstallCallHook(DWORD address, DWORD function, BYTE code)
{
    DWORD oldProtection, ignoredProtection;
    DWORD displacement = function - (address + 5);

    VirtualProtect((void*)address, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)address = code;
    *(DWORD*)(address + 1) = displacement;
    VirtualProtect((void*)address, 5, oldProtection, &ignoredProtection);
}

// 0x000a5e30
void GamePrepareHooks()
{
    UnFuck((void*)0x53eb13, 4);
    *(DWORD*)0x0053eb13 = g_gameLoopAddress - 0x53eb17;
    InstallCallHook(0x58fc53, (DWORD)GameHook_000a22c0);
    InstallCallHook(0x58fbbf, (DWORD)GameHook_000a22f0);
    InstallCallHook(0x53c104, (DWORD)GameHook_000a23a0);
    InstallCallHook(0x53e981, (DWORD)GameHook_000a23d0);
    GameWriteProtectedDword(0x86d1b0, (DWORD)GameHook_000a3b90);
    GameWriteProtectedDword(0x86c0f0, (DWORD)GameHook_000a3b90);
    GameWriteProtectedDword(0x86c168, (DWORD)GameHook_000a3b90);
    GameWriteProtectedDword(0x86c248, (DWORD)GameHook_000a3b90);
    GameWriteProtectedDword(0x86c3a0, (DWORD)GameHook_000a3b90);
    InstallCallHook(0x53e930, (DWORD)GameHook_000a2200);
    return;
}

// 0x000a6020
void GameInstallHooks()
{
    GamePrepareHooks();
    GameInstallHook(0x4d3aa0, (DWORD)GameHook_000a3f30, 0x4d3934, g_gameHookJump00151a10, 10);
    GameInstallHook(0x4d4610, (DWORD)GameHook_000a3fe0, 0x4d4609, g_gameHookJump00151a1c, 7);
    GameWriteProtectedDword(0x86d190, (DWORD)GameHook_000a26d0);
    GameWriteProtectedDword(0x86c0d0, (DWORD)GameHook_000a29d0);
    GameWriteProtectedDword(0x86d744, (DWORD)GameHook_000a2b50);
    InstallCallHook(0x7330a2, (DWORD)GameHook_000a2ab0);
    GameWriteProtectedDword(0x86d194, (DWORD)GameHook_000a3e50);
    InstallCallHook(0x5689fd, (DWORD)GameHook_000a46b0);
    InstallCallHook(0x53ea03, (DWORD)GameHook_000a2370);
    GameWriteProtectedDword(0x871148, (DWORD)GameHook_000a2e70);
    GameWriteProtectedDword(0x8721c8, (DWORD)GameHook_000a2e70);
    GameWriteProtectedDword(0x871388, (DWORD)GameHook_000a2e70);
    GameWriteProtectedDword(0x871970, (DWORD)GameHook_000a2e70);
    GameWriteProtectedDword(0x8716a8, (DWORD)GameHook_000a2e70);
    GameWriteProtectedDword(0x871550, (DWORD)GameHook_000a2e70);
    GameWriteProtectedDword(0x871800, (DWORD)GameHook_000a2e70);
    GameWriteProtectedDword(0x871b10, (DWORD)GameHook_000a2e70);
    GameWriteProtectedDword(0x872398, (DWORD)GameHook_000a2e70);
    GameWriteProtectedDword(0x871c50, (DWORD)GameHook_000a2e70);
    InstallCallHook(0x501b1d, (DWORD)GameHook_000a33c0);
    InstallCallHook(0x501b42, (DWORD)GameHook_000a33c0);
    InstallCallHook(0x501fc2, (DWORD)GameHook_000a33c0);
    InstallCallHook(0x502067, (DWORD)GameHook_000a33c0);
    InstallCallHook(0x5021ae, (DWORD)GameHook_000a33c0);
    InstallCallHook(0x5869bf, (DWORD)GameHook_000a3c60);
    InstallCallHook(0x5759e4, (DWORD)GameHook_000a3c60);
    InstallCallHook(0x609a4e, (DWORD)GameHook_000a3c80);
    InstallCallHook(0x4579c6, (DWORD)GameHook_000a3ca0, 0xe9);
    InstallCallHook(0x73c252, (DWORD)GameHook_000a3ad0, 0xe9);
    InstallCallHook(0x73ace2, (DWORD)GameHook_000a3ac0);
    InstallCallHook(0x6f8cf8, (DWORD)GameHook_000a3b00);
    GameInstallHook(0x6402f0, (DWORD)GameHook_000a3580, 0x6919bb, g_gameHookJump0015197c, 7);
    GameInstallHook(0x63b8c0, (DWORD)GameHook_000a35e0, 0x63b8ba, g_gameHookJump00151984, 7);
    GameInstallHook(0x438576, (DWORD)GameHook_000a37c0, 0x4385aa, g_gameHookJump00151994, 7);
    GameInstallHook(0x584770, (DWORD)GameHook_000a37a0, 0x584a79, g_gameHookJump0015198c, 7);
    GameInstallHook(0x53c900, (DWORD)GameHook_000a3800, 0x53c8f1, g_gameHookJump001519b0, 7);
    GameInstallHook(0x4b5ac0, (DWORD)GameHook_000a3a70, 0x4b5abc, g_gameHookJump001519b8, 6);
    InstallCallHook(0x4d41c0, (DWORD)GameHook_000a3b20, 0xe9);
    InstallCallHook(0x4e7427, (DWORD)GameHook_000a3ec0);
    GameInstallHook(0x738f3a, (DWORD)GameHook_000a3ce0, 0x738b1b, g_gameHookJump001519e8, 6);
    GameInstallHook(0x738877, (DWORD)GameHook_000a3d20, 0x73885b, g_gameHookJump001519f0, 6);
    GameInstallHook(0x6a0050, (DWORD)GameHook_000a3d90, 0x6a0043, g_gameHookJump001519d4, 9);
    InstallCallHook(0x6fded6, (DWORD)GameHook_000a4280);
    if (g_gameVersion == 1)
    {
        GameInstallHook(0x7fb020, (DWORD)GameHook_000a4190, 0x59c721, g_gameHookJump00151a34, 6);
        g_gameHookFarClipReturn = 0x7fb026;
    }
    else
    {
        GameInstallHook(0x7fb060, (DWORD)GameHook_000a4190, 0x59c721, g_gameHookJump00151a34, 6);
        g_gameHookFarClipReturn = 0x7fb066;
    }
    InstallCallHook(0x6d0e7e, (DWORD)GameHook_000a42c0);
    GameWriteProtectedDword(0x866fa8, (DWORD)GameHook_000a42d0);
    InstallCallHook(0x586c0a, (DWORD)GameHook_000a4770);
    GameInstallHook(0x538090, (DWORD)GameHook_000a47d0, 0x538084, g_gameHookJump00151a3c, 7);
    InstallCallHook(0x718599, (DWORD)GameHook_000a4960);
    GameWriteProtectedDword(0x866f7c, (DWORD)GameHook_000a4850);
    GameWriteProtectedDword(0x866f80, (DWORD)GameHook_000a48c0);
    GameWriteProtectedDword(0x8585e8, (DWORD)GameHook_000a48c0);
    GameWriteProtectedDword(0x871218, (DWORD)GameHook_000a49d0);
    GameWriteProtectedDword(0x871778, (DWORD)GameHook_000a49d0);
    GameWriteProtectedDword(0x8718d0, (DWORD)GameHook_000a49d0);
    GameWriteProtectedDword(0x871a40, (DWORD)GameHook_000a49d0);
    GameWriteProtectedDword(0x871be0, (DWORD)GameHook_000a49d0);
    InstallCallHook(0x5648d3, (DWORD)GameHook_000a4c30);
    InstallCallHook(0x53dfdd, (DWORD)GameHook_000a4df0);
    InstallCallHook(0x53e019, (DWORD)GameHook_000a4e30);
    GameInstallHook(0x5534b0, (DWORD)GameHook_000a4e70, 0x5534a6, g_gameHookJump00151a44, 9);
    InstallCallHook(0x5342f9, (DWORD)GameHook_000a5150);
    GameInstallHook(0x4b35a0, (DWORD)GameHook_000a5100, 0x4b3433, g_gameHookJump00151a50, 6);
    InstallCallHook(0x41b02e, (DWORD)GameHook_000a56b0);
    InstallCallHook(0x41af80, (DWORD)GameHook_000a5820);
    InstallCallHook(0x41ab78, (DWORD)GameHook_000a5850);
    GameWriteProtectedDword(0x871178, (DWORD)GameHook_000a5870);
    GameWriteProtectedDword(0x8716d8, (DWORD)GameHook_000a5870);
    GameWriteProtectedDword(0x8719a0, (DWORD)GameHook_000a5870);
    GameWriteProtectedDword(0x871b40, (DWORD)GameHook_000a5870);
    GameWriteProtectedDword(0x8713b8, (DWORD)GameHook_000a5910);
    GameWriteProtectedDword(0x871580, (DWORD)GameHook_000a5910);
    GameWriteProtectedDword(0x871830, (DWORD)GameHook_000a59b0);
    GameWriteProtectedDword(0x8721f8, (DWORD)GameHook_000a5a50);
    InstallCallHook(0x6e0954, (DWORD)GameHook_000a5af0);
    InstallCallHook(0x6b2bcb, (DWORD)GameHook_000a5af0);
    InstallCallHook(0x4f77da, (DWORD)GameHook_000a5af0);
    GameWriteProtectedDword(0x872a74, (DWORD)GameHook_000a5b90);
    GameInstallHook(0x5674e0, (DWORD)GameHook_000a5d20, 0x5674db, g_gameHookJump00151a68, 6);
    return;
}

// 0x000a6d30
void GameInstallModelInfoHook()
{
    GameInstallHook(0x4087ea, (DWORD)GameHook_000a5bf0, 0x4087d7, g_gameCustomModelHookJump, 6);
}

// 0x000a6d50
void GameInstallShotHooks()
{
    InstallCallHook(0x742495, (DWORD)GameHook_000a5540);
    InstallCallHook(0x7424ec, (DWORD)GameHook_000a5540);
    InstallCallHook(0x742548, (DWORD)GameHook_000a5540);
    InstallCallHook(0x740721, (DWORD)GameProcessShotLineOfSight);
    InstallCallHook(0x740b69, (DWORD)GameProcessShotLineOfSight);
    InstallCallHook(0x736247, (DWORD)GameProcessShotLineOfSight);
    InstallCallHook(0x7424cb, (DWORD)GameHook_000a5600);
    InstallCallHook(0x73ac4b, (DWORD)GameHook_000a5650);
}
// 0x000a6f00
void GameInstallVehicleDamageFilter()
{
    InstallCallHook(0x6d7c90, (DWORD)GameHook_000a5090, 0xe9);
}
