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
BYTE g_enterVehicleHookJump[7] = {0xff, 0x25, 0xbb, 0x19, 0x69, 0x00, 0x90};
// 0x00151984
BYTE g_exitVehicleHookJump[7] = {0xff, 0x25, 0xba, 0xb8, 0x63, 0x00, 0x90};
// 0x0015198c
BYTE g_radarColourHookJump[7] = {0xff, 0x25, 0x79, 0x4a, 0x58, 0x00, 0x90};
// 0x00151994
BYTE g_cheatStringHookJump[7] = {0xff, 0x25, 0xaa, 0x85, 0x43, 0x00, 0x90};
// 0x0015199c
BYTE AddVehicleHook_HookJmpCode[6] = {0xff, 0x25, 0x33, 0x14, 0x42, 0x00};
// 0x001519a4
BYTE SetFarClip_HookJmpCode[9] = {0xff, 0x25, 0x61, 0x36, 0x53, 0x00, 0x90, 0x90, 0x90};
// 0x001519b0
BYTE g_shutdownHookJump[7] = {0xff, 0x25, 0xf1, 0xc8, 0x53, 0x00, 0x90};
// 0x001519b8
BYTE g_pedDamageHookJump[6] = {0xff, 0x25, 0xbc, 0x5a, 0x4b, 0x00};
// 0x001519c0
BYTE VehicleAudio_HookJmpCode[10] = {0xff, 0x25, 0x74, 0x22, 0x50, 0x00, 0x90, 0x90, 0x90, 0x90};
// 0x001519cc
BYTE GenTaskAlloc_HookJmpCode[6] = {0xff, 0x25, 0x61, 0x38, 0x4c, 0x00};
// 0x001519d4
BYTE g_textGetHookJump[9] = {0xff, 0x25, 0x43, 0x00, 0x6a, 0x00, 0x90, 0x90, 0x90};
// 0x001519e0
BYTE PedSay_HookJmpCode[7] = {0xff, 0x25, 0xd8, 0xff, 0x5e, 0x00, 0x90};
// 0x001519e8
BYTE g_projectileUpdateHookJump[6] = {0xff, 0x25, 0x1b, 0x8b, 0x73, 0x00};
// 0x001519f0
BYTE g_detonatorHookJump[6] = {0xff, 0x25, 0x5b, 0x88, 0x73, 0x00};
// 0x001519f8
BYTE g_pointRouteHookJump[7] = {0xff, 0x25, 0x36, 0xa0, 0x63, 0x00, 0x90};
// 0x00151a00
BYTE g_gameHookJump00151a00[7] = {0xff, 0x25, 0x77, 0xab, 0x5e, 0x00, 0x90};
// 0x00151a08
BYTE g_environmentMapHookJump[8] = {0xff, 0x25, 0x39, 0x88, 0x4c, 0x00, 0x90, 0x90};
// 0x00151a10
BYTE g_addAnimationHookJump[10] = {0xff, 0x25, 0x34, 0x39, 0x4d, 0x00, 0x90, 0x90, 0x90, 0x90};
// 0x00151a1c
BYTE g_blendAnimationHookJump[7] = {0xff, 0x25, 0x09, 0x46, 0x4d, 0x00, 0x90};
// 0x00151a24
BYTE g_blendHierarchyHookJump[7] = {0xff, 0x25, 0xe5, 0x42, 0x4d, 0x00, 0x90};
// 0x00151a2c
BYTE g_animationGroupHookJump[6] = {0xff, 0x25, 0x29, 0x3b, 0x4d, 0x00};
// 0x00151a34
BYTE g_rasterDestroyHookJump[6] = {0xff, 0x25, 0x21, 0xc7, 0x59, 0x00};
// 0x00151a3c
BYTE g_loadObjectHookJump[7] = {0xff, 0x25, 0x84, 0x80, 0x53, 0x00, 0x90};
// 0x00151a44
BYTE g_renderListHookJump[9] = {0xff, 0x25, 0xa6, 0x34, 0x55, 0x00, 0x90, 0x90, 0x90};
// 0x00151a50
BYTE g_damageAffectsPedHookJump[6] = {0xff, 0x25, 0x33, 0x34, 0x4b, 0x00};
// 0x00151a58
BYTE g_gameHookJump00151a58[8] = {0xff, 0x25, 0xc6, 0x84, 0x6d, 0x00, 0x90, 0x90};
// 0x00151a60
BYTE g_requestModelHookJump[6] = {0xff, 0x25, 0xd7, 0x87, 0x40, 0x00};
// 0x00151a68
BYTE g_verticalLineHookJump[6] = {0xff, 0x25, 0xdb, 0x74, 0x56, 0x00};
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
DWORD g_hookAnimationContinueC = 0x4d4417;
// 0x00151ab0
DWORD g_hookAnimationContinueD = 0x4d3b30;
// 0x00151ab4
WORD g_hookAnimationIndex = 0xffff;
// 0x00151ab8
DWORD g_hookKeepBuffer = 1;
// 0x00151abc
DWORD g_hookAllocateFunction = 0x7fb270;
// 0x00151ac0
WORD g_hookUnusedPlayerId = 0xffff;
// 0x00151ac4
WORD g_hookLightsVehicleId = 0xffff;
// 0x00151ac8
BYTE g_hookRenderRestore[3] = {0xff, 0x52, 0x20};
// 0x00151acc
BYTE g_hookObjectRestore[5] = {0xe8, 0x3c, 0xff, 0xff, 0xff};
// 0x00151ad4
DWORD g_hookVisibilityCamera[3] = {0x0, 0x0, 0x41700000};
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
// CPools::ms_pColModelPool, never used
void** g_hookColModelPool = (void**)0xb744a4;
// 0x0018e540
DWORD g_hookTargetVectorCamera = 0;
// 0x0018e544
DWORD g_hookSayForceAudible = 0;
// 0x0018e548
DWORD g_hookOnFootAbortPriority = 0;
// 0x0018e54c
DWORD g_hookAimOrientation = 0;
// 0x0018e550
DWORD g_hookExitTask = 0;
// 0x0018e554
DWORD g_unused18E554 = 0;
// 0x0018e558
DWORD g_unused18E558 = 0;
// 0x0018e55c
DWORD g_unused18E55C = 0;
// 0x0018e560
GamePed* g_hookCollisionPed = 0;
// 0x0018e564
DWORD g_hookFirePosition = 0;
// 0x0018e568
WORD g_hookEventVehicleId = 0;
// 0x0018e56c
GameEntityCollisionShape g_hookCollisionSecond = {0};
// 0x0018e580
GameVehicle* g_hookTrailerBackend = 0;
// 0x0018e584
DWORD* g_hookAnimationClump = 0;
// 0x0018e588
DWORD g_hookUseGunSavedValue = 0;
// 0x0018e58c
DWORD g_hookEventType = 0;
// 0x0018e590
PedBulletData g_hookBulletHitData = {0};
// 0x0018e5bc
DWORD g_hookQuitDeadline = 0;
// 0x0018e5c0
int opt1 = 0;
// 0x0018e5c4
DWORD g_hookOpenDoorIndex = 0;
// 0x0018e5c8
WORD g_hookSavedCameraModeWord = 0;
// 0x0018e5cc
const char* g_hookMenuTextResult = 0;
// 0x0018e5d0
int opt3 = 0;
// 0x0018e5d4
CVehiclePool* g_hookEventVehiclePool = 0;
// 0x0018e5d8
DWORD g_hookOpenDoorRatio = 0;
// 0x0018e5e0
char s2[512] = {0};
// 0x0018e7e0
DWORD dwUnused18E7E0 = 0;
// 0x0018e7e4
DWORD g_hookSavedRendererCamera[3] = {0};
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
GameCam* g_hookAimCam = 0;
// 0x0018e810
DWORD g_hookVehicleProcess = 0;
// 0x0018e814
DWORD g_hookFireMuzzle = 0;
// 0x0018e818
DWORD g_hookTargetVectorSource = 0;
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
DWORD g_hookFireOrigin = 0;
// 0x0018e870
DWORD g_unused18E870 = 0;
// 0x0018e874
DWORD g_hookTargetVectorOriginY = 0;
// 0x0018e878
CMatrix g_hookAimOffsetMatrix = {0};
// 0x0018e8b8
DWORD g_hookSetClumpReturn = 0;
// 0x0018e8bc
DWORD g_unused18E8BC = 0;
// 0x0018e8c0
float g_hookPedHealth = 0;
// 0x0018e8c4
DWORD g_unused18E8C4 = 0;
// 0x0018e8c8
DWORD g_hookSayPhrase = 0;
// 0x0018e8cc
float g_hookVehicleLeanTarget = 0;
// 0x0018e8d0
GameVehicle* g_hookControlVehicle = 0;
// 0x0018e8d4
DWORD g_hookFireTargetEntity = 0;
// 0x0018e8d8
DWORD g_unused18E8D8 = 0;
// 0x0018e8dc
DWORD g_unused18E8DC = 0;
// 0x0018e8e0
CMatrix g_hookSavedMatrix = {0};
// 0x0018e920
DWORD g_unused18E920 = 0;
// 0x0018e924
DWORD g_hookTargetVectorTarget = 0;
// 0x0018e928
DWORD g_hookSayFrontEnd = 0;
// 0x0018e92c
DWORD g_hookAimSpeed = 0;
// 0x0018e930
DWORD g_unused18E930 = 0;
// 0x0018e934
KeyPad* g_hookVehicleKeys = 0;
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
DWORD g_hookTargetVectorOriginX = 0;
// 0x0018eaa4
float g_hookSayProbability = 0;
// 0x0018eaa8
DWORD g_hookOpenDoorReturn = 0;
// 0x0018eaac
DWORD g_hookConvertBuffer = 0;
// 0x0018eab0
DWORD g_hookEnvMapMaterial = 0;
// 0x0018eab4
CVector g_hookSavedSpeed = {0};
// 0x0018eac0
GameEntityCollisionShape g_hookCollisionFirst = {0};
// 0x0018ead8
CMatrix g_hookMountedMatrix = {0};
// 0x0018eb18
CLocalPlayer* g_hookEventLocalPlayer = 0;
// 0x0018eb1c
DWORD g_hookAnimationHierarchy = 0;
// 0x0018eb20
float g_hookVehicleLean = 0;
// 0x0018eb24
GameVehicle* g_hookHornVehicle = 0;
// 0x0018eb28
DWORD g_unused18EB28 = 0;
// 0x0018eb2c
DWORD g_hookRandomReturn = 0;
// 0x0018eb30
CMatrix g_hookExitMatrix = {0};
// 0x0018eb70
DWORD g_hookTargetVectorOriginZ = 0;
// 0x0018eb74
CameraAim* g_hookAimCameraAim = 0;
// 0x0018eb78
DWORD g_hookOpenDoorComponent = 0;
// 0x0018eb7c
CVector g_hookAdjustedShotPoint = {0};
// 0x0018eb88
DWORD* g_hookAnimationLocalClump = 0;
// 0x0018eb8c
DWORD g_hookEventHandler = 0;
// 0x0018eb90
GamePed* g_hookAnimationPed = 0;
// 0x0018eb98
DWORD g_gamePreviewPed[488] = {0};
// 0x0018f338
DWORD g_hookAimSpeedWanted = 0;
// 0x0018f33c
DWORD g_hookSayOverrideSilence = 0;
// 0x0018f340
DWORD g_hookSayDelay = 0;
// 0x0018f344
DWORD g_hookConvertStream = 0;
// 0x0018f348
DWORD g_hookVisibilityDistance = 0;
// 0x0018f34c
DWORD g_hookFireTarget = 0;
// 0x0018f350
DWORD g_hookEnvMapTexture = 0;
// 0x0018f354
DWORD g_hookOpenDoorPlaySound = 0;
// 0x0018f358
DWORD g_hookAimTarget = 0;
// 0x0018f35c
DWORD g_hookAimReturn = 0;
// 0x0018f360
DWORD g_hookTargetVectorRange = 0;
// 0x0018f364
DWORD g_hookOnFootAbortEvent = 0;
// 0x0018f368
DWORD g_hookFireFlag = 0;
// 0x0018f36c
DWORD g_unused18F36C = 0;
// 0x0018f370
DWORD g_unused18F370 = 0;
// 0x0018f374
DWORD g_unused18F374 = 0;
// 0x0018f378
CPlayerPool* g_hookFaultPlayerPool = 0;
// 0x0018f37c
DWORD g_hookUseGunResult = 0;
// 0x0018f380
GameVehicle* g_hookAimVehicle = 0;
// 0x0018f388
char g_gameFrameNodeError[256] = {0};
// 0x0018f488
DWORD g_unused18F488 = 0;
// 0x0018f48c
DWORD g_hookOnFootTask = 0;
// 0x0018f490
DWORD g_hookConvertModel = 0;
// 0x0018f494
DWORD g_unused18F494 = 0;
// 0x0018f498
DWORD g_gameSetFarClipAddress = 0;
// 0x0018f49c
DWORD g_gameSetFarClipReturn = 0;
// 0x0018f4a0
BOOL bUsePassenger = FALSE;
// 0x0018f4a4
DWORD g_pedVehicleEntryFlag = 0;
// 0x0018f4a8
DWORD g_hookIgnoreNextExit = 0;
// 0x0018f4ac
BYTE g_hookSavedPlayer = 0;
// 0x0018f4b0
GamePed* g_hookCameraPed = 0;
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
DWORD g_hookAllowVehicleCreation = 0;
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
GameDamageResponse* g_hookDamageResponse = 0;
// 0x0018f53c
GamePed* g_hookDamagePed = 0;
// 0x0018f540
DWORD g_hookProjectileObject = 0;
// 0x0018f544
GameProjectileInfo* g_hookProjectileInfo = 0;
// 0x0018f548
DWORD g_hookAnimationGroup = 0;
// 0x0018f54c
DWORD g_hookAnimationId = 0;
// 0x0018f550
DWORD g_hookAnimationBlend = 0;
// 0x0018f554
DWORD g_unused18F554 = 0;
// 0x0018f558
DWORD g_hookAnimationAssociation = 0;
// 0x0018f55c
DWORD g_hookAnimationKey = 0;
// 0x0018f560
DWORD g_hookCachedBuffer = 0;
// 0x0018f564
void* g_devicePlateTexture = 0;
// 0x0018f568
DWORD g_hookFreedBuffer = 0;
// 0x0018f56c
DWORD g_gameRasterDestroyReturn = 0;
// 0x0018f570
DWORD g_hookSavedEsi = 0;
// 0x0018f574
GameEntity* g_hookMaterialBackend = 0;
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
GamePed* g_hookOpenDoorPed = 0;
// 0x0018f598
GameVehicle* g_hookLightsBackend = 0;
// 0x0018f59c
CVehiclePool* g_hookLightsVehiclePool = 0;
// 0x0018f5a0
CVehicle* g_hookLightsVehicle = 0;
// 0x0018f5a4
DWORD g_hookSurfingIndex = 0;
// 0x0018f5a8
CVector g_hookPassengerCameraPosition = {0};
// 0x0018f5b4
GameObjectInstance* g_hookMarker = 0;
// 0x0018f5b8
DWORD g_hookMarkerArgument = 0;
// 0x0018f5bc
DWORD g_hookSuppressAllMarkers = 0;
// 0x0018f5c0
DWORD g_unused18F5C0 = 0;
// 0x0018f5c4
DWORD g_hookRenderReturn = 0;
// 0x0018f5c8
DWORD g_hookDestroyedObject = 0;
// 0x0018f5cc
GameEntity* g_hookRenderObject = 0;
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
DWORD g_hookFireEntity = 0;
// 0x0018f5e8
DWORD g_unused18F5E8 = 0;
// 0x0018f5ec
DWORD g_unused18F5EC = 0;
// 0x0018f5f0
DWORD g_unused18F5F0 = 0;
// 0x0018f5f4
DWORD g_unused18F5F4 = 0;
// 0x0018f5f8
GameEntity* g_hookObjectBackend = 0;
// 0x0018f5fc
CObject* g_hookObjectRotationWrapper = 0;
// 0x0018f600
DWORD g_hookObjectSavedStack = 0;
// 0x0018f604
DWORD g_hookObjectResult = 0;
// 0x0018f608
DWORD g_hookVisibilityWatchedEntity = 0;
// 0x0018f60c
DWORD g_hookVisibilityEntity = 0;
// 0x0018f610
DWORD g_hookVisibilityResult = 0;
// 0x0018f614
CObjectPool* g_hookObjectDrawPool = 0;
// 0x0018f618
GameEntity* g_hookObjectDrawBackend = 0;
// 0x0018f61c
DWORD g_unused18F61C = 0;
// 0x0018f620
DWORD g_unused18F620 = 0;
// 0x0018f624
CPlayerPool* g_hookDamagePlayerPool = 0;
// 0x0018f628
GameEntity* g_hookVehicleDamageAttacker = 0;
// 0x0018f62c
GameVehicle* g_hookVehicleDamageReceiver = 0;
// 0x0018f630
DWORD g_hookVehicleDamageWord = 0;
// 0x0018f634
DWORD g_hookVehicleDamageBlocked = 0;
// 0x0018f638
DWORD g_hookVehicleDamageReturn = 0;
// 0x0018f63c
DWORD g_hookDamageEvent = 0;
// 0x0018f640
GamePed* g_hookDamageEventPed = 0;
// 0x0018f644
GameEntity* g_hookBulletHitEntity = 0;
// 0x0018f648
DWORD g_hookShotLineResult = 0;
// 0x0018f64c
DWORD g_unused18F64C = 0;
// 0x0018f650
DWORD g_unused18F650 = 0;
// 0x0018f654
DWORD g_unused18F654 = 0;
// 0x0018f658
DWORD g_hookLockOnPed = 0;
// 0x0018f65c
CVector* g_hookAimingTarget = 0;
// 0x0018f660
DWORD g_hookAimingCamera = 0;
// 0x0018f664
CPed* g_pedFiringContext = 0;
// 0x0018f668
PedBulletData* g_pedFiringData = 0;
// 0x0018f66c
DWORD g_hookShotArguments[8] = {0};
// 0x0018f68c
BYTE g_hookCollisionResult = 0;
// 0x0018f690
GameVehicle* g_hookContactThis = 0;
// 0x0018f694
GameVehicle* g_hookContactOther = 0;
// 0x0018f698
DWORD g_hookContactReturn = 0;
// 0x0018f69c
GameVehicle* g_hookSirenVehicle = 0;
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
__declspec(naked) void CTimer_GetCurrentTimeInCycles_Hook()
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
__declspec(naked) void AddEsp190_Hook()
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
__declspec(naked) void CHud_DrawRadar_Hook()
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
__declspec(naked) void CHud_DrawCrossHairs_Hook()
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
__declspec(naked) void CWorld_ProcessPedsAfterPreRender_Hook()
{
    __asm mov edx, 0x563430
    __asm call edx
    __asm pushad
    if (g_pNetGame && g_pNetGame->GetPlayerPool())
        g_pNetGame->GetPlayerPool()->ProcessPedAttachments();
    __asm popad
    __asm ret
}

// 0x000a23a0
__declspec(naked) void CCamera_Process_Hook()
{
    __asm pushad
    if (g_pGame)
        g_pGame->GetCamera()->SetToOwner();
    __asm popad
    __asm mov eax, 0x52b730
    __asm jmp eax
}

// 0x000a23d0
void Idle_Hook()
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
            g_pNetGame->GetTextDrawPool()->PrepareModelPreviews();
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
                g_hookFaultPlayerId = g_hookFaultPlayerPool->Find(g_hookCameraPed);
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
__declspec(naked) void CPlayerPed_ProcessControl_Hook()
{
    // clang-format off
    __asm {
        mov g_hookCameraPed,ecx
        pushad
    }
    // clang-format on
    g_hookCollisionPed = g_hookCameraPed;
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex(g_hookCameraPed);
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
        g_hookPedHealth = g_hookCollisionPed->health;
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
        if (g_pNetGame && g_pNetGame->GetPlayerPool()->GetLocalPlayer()->GetActiveState())
        {
            CNetGameSettings* settings = g_pNetGame->settings;
            if (g_pGame->GetPlayerPed()->HasExceededWorldBoundries(settings->worldBounds[0], settings->worldBounds[1], settings->worldBounds[2],
                                                                   settings->worldBounds[3]) && !g_pGame->GetCurrentInterior() &&
                !(g_hookCollisionPed->stateFlags & 0x100) && (g_hookCollisionPed->stateFlags & 3))
            {
                g_hookVehicleKeys = KeyStuff::GetInternalKeys();
                g_hookVehicleKeys->current.square = 0xff;
                g_hookVehicleKeys->previous.square = 0;
            }
        }
        if (g_pGame->GetPlayerPed())
        {
            if (g_pGame->GetPlayerPed()->m_bCrouchDisabled)
            {
                g_hookVehicleKeys = KeyStuff::GetInternalKeys();
                g_hookVehicleKeys->current.leftShock = 0;
                g_hookVehicleKeys->previous.leftShock = 0;
            }
            if (g_pGame->GetPlayerPed()->m_bJumpDisabled)
            {
                g_hookVehicleKeys = KeyStuff::GetInternalKeys();
                g_hookVehicleKeys->current.square = 0;
                g_hookVehicleKeys->previous.square = 0;
            }
            if (g_pGame->GetPlayerPed()->m_bSprintDisabled)
            {
                g_hookVehicleKeys = KeyStuff::GetInternalKeys();
                g_hookVehicleKeys->current.cross = 0;
                g_hookVehicleKeys->previous.cross = 0;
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
__declspec(naked) void CCivilianPed_ProcessControl_Hook()
{
    __asm mov g_hookCameraPed, ecx
    __asm pushad
    g_hookCollisionPed = g_hookCameraPed;
    if (g_hookCollisionPed->physicalFlags & 0x40000 && g_hookCollisionPed->physicalFlags & 0x800000 && g_hookCollisionPed->physicalFlags & 0x200000)
    {
        g_hookCollisionPed->speed.x = 0;
        g_hookCollisionPed->speed.y = 0;
    }
    if (g_hookCollisionPed->matrix)
    {
        memcpy(&g_hookSavedMatrix, g_hookCollisionPed->matrix, sizeof(g_hookSavedMatrix));
        g_hookSavedSpeed.x = g_hookCollisionPed->speed.x;
        g_hookSavedSpeed.y = g_hookCollisionPed->speed.y;
        g_hookSavedSpeed.z = g_hookCollisionPed->speed.z;
    }
    __asm mov ecx, g_hookCameraPed
    __asm mov edx, 0x5ddbf0
    __asm call edx
    if (g_hookCollisionPed->physicalFlags & 0x40000 && g_hookCollisionPed->physicalFlags & 0x800000 && g_hookCollisionPed->physicalFlags & 0x200000)
    {
        if (g_hookCollisionPed->matrix)
        {
            g_hookCollisionPed->matrix->position.x = g_hookSavedMatrix.position.x;
            g_hookCollisionPed->matrix->position.y = g_hookSavedMatrix.position.y;
            g_hookCollisionPed->matrix->position.z = g_hookSavedMatrix.position.z;
        }
        g_hookCollisionPed->speed.x = 0;
        g_hookCollisionPed->speed.y = 0;
    }
    __asm popad
    __asm ret
}

// 0x000a2ab0
__declspec(naked) void CPed_GetWeaponSkill_Hook()
{
    __asm mov g_hookCameraPed, ecx
    g_hookCollisionPed = g_hookCameraPed;
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex(g_hookCameraPed);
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
__declspec(naked) void TaskUseGun_SetPedPosition_Hook()
{
    __asm {
        mov g_hookPedControlThis, ecx
        mov eax, [esp+4]
        mov g_hookCameraPed, eax
    }
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex(g_hookCameraPed);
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
__declspec(naked) void TaskUseGun_ProcessPed_Hook()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookPedControlThis], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraPed], eax
    }
    // clang-format on
    UnFuck((void*)0x858ef0, 4);
    g_hookUseGunSavedValue = *(DWORD*)0x858ef0;
    *(DWORD*)0x858ef0 = 0x40000000;
    // clang-format off
    __asm {
        mov ecx, dword ptr [g_hookPedControlThis]
        push dword ptr [g_hookCameraPed]
        mov eax, 0x62a380
        call eax
        mov dword ptr [g_hookUseGunResult], eax
    }
    // clang-format on
    *(DWORD*)0x858ef0 = g_hookUseGunSavedValue;
    // clang-format off
    __asm {
        mov eax, dword ptr [g_hookUseGunResult]
        ret 4
    }
    // clang-format on
}
// 0x000a2d30
__declspec(naked) void TaskPlayerOnFoot_MakeAbortable_Hook()
{
    __asm {
        mov g_hookOnFootTask, ecx
        mov eax, [esp+4]
        mov g_hookCameraPed, eax
        mov eax, [esp+8]
        mov g_hookOnFootAbortPriority, eax
        mov eax, [esp+0xc]
        mov g_hookOnFootAbortEvent, eax
    }
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex(g_hookCameraPed);
    if (g_hookCameraPed && g_hookPlayerIndex && !g_hookSavedPlayer)
    {
        UpdateLocalSkills();
        ApplyPlayerSkills(g_hookPlayerIndex);
        __asm {
            push g_hookOnFootAbortEvent
            push g_hookOnFootAbortPriority
            push g_hookCameraPed
            mov ecx, g_hookOnFootTask
            mov edx, 0x6857e0
            call edx
        }
        ApplyLocalSkills();
    }
    else
    {
        __asm {
            push g_hookOnFootAbortEvent
            push g_hookOnFootAbortPriority
            push g_hookCameraPed
            mov ecx, g_hookOnFootTask
            mov edx, 0x6857e0
            call edx
        }
    }
    __asm ret 0xc
}
// 0x000a2de0
__declspec(naked) void TaskPlayerOnFoot_ProcessPed_Hook()
{
    __asm {
        mov eax, [esp+4]
        mov g_hookCameraPed, eax
        mov g_hookOnFootTask, ecx
    }
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex(g_hookCameraPed);
    if (g_hookCameraPed && g_hookPlayerIndex && !g_hookSavedPlayer)
    {
        UpdateLocalSkills();
        ApplyPlayerSkills(g_hookPlayerIndex);
        __asm {
            push g_hookCameraPed
            mov ecx, g_hookOnFootTask
            mov edx, 0x688810
            call edx
        }
        ApplyLocalSkills();
    }
    else
    {
        __asm {
            push g_hookCameraPed
            mov ecx, g_hookOnFootTask
            mov edx, 0x688810
            call edx
        }
    }
    __asm ret 4
}
// 0x000a2e70
__declspec(naked) void AllVehicles_ProcessControl_Hook()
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

    if (g_hookControlVehicle->driver && !g_hookControlVehicle->driver->type &&
        g_hookControlVehicle->driver != GameFindLocalPed() && !g_hookSavedPlayer)
    {
        // remote driver: run the vehicle with the driver's keys, camera and aim
        g_hookPlayerIndex = GameFindPlayerPedIndex(g_hookControlVehicle->driver);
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
        if (!(g_hookControlVehicle->vehicleFlags[0] & 0x10))
        {
            if (g_hookVehicleVtable == 0x871680)
                g_hookControlVehicle->entityType |= 0x20;
            g_hookVehicleKeys = GetInternalKeys();
            g_hookVehicleKeys->current.square = 0;
            g_hookVehicleKeys->previous.square = 0;
            g_hookVehicleKeys->current.cross = 0;
            g_hookVehicleKeys->previous.cross = 0;
        }
        else
        {
            g_hookControlVehicle->entityType &= 0xdf;
        }
        g_hookVehicleLean = g_hookControlVehicle->bikeLean;
        g_hookVehicleLeanTarget = g_hookControlVehicle->bikeLeanTarget;
        *g_clientCrashPedContext = 0;
        g_hookControlVehicle->driver->type = 4;
        g_hookVehicleStatus = g_hookControlVehicle->entityType;
        g_hookControlVehicle->entityType = 0x1a;
        // clang-format off
        __asm {
            mov edx,g_hookControlVehicle
            lea ecx,[edx+0x138]
            mov edx,0x502280
            call edx
        }
        // clang-format on
        g_hookControlVehicle->entityType = g_hookVehicleStatus;
        g_hookControlVehicle->driver->type = 0;
        *g_clientCrashPedContext = g_hookPlayerIndex;
        if (g_hookControlVehicle->matrix)
        {
            memcpy(&g_hookSavedMatrix, g_hookControlVehicle->matrix, sizeof(g_hookSavedMatrix));
            g_hookSavedSpeed.x = g_hookControlVehicle->speed.x;
            g_hookSavedSpeed.y = g_hookControlVehicle->speed.y;
            g_hookSavedSpeed.z = g_hookControlVehicle->speed.z;
        }
        // clang-format off
        __asm {
            mov ecx,g_hookControlVehicle
            mov eax,g_hookVehicleProcess
            call eax
        }
        // clang-format on
        if (g_hookControlVehicle->matrix && !GameIsVehicleInStreamingArea(g_hookControlVehicle) && !GameIsTrainVehicle(g_hookControlVehicle))
        {
            g_hookControlVehicle->matrix->position.z = g_hookSavedMatrix.position.z;
            g_hookControlVehicle->speed.z = g_hookSavedSpeed.z;
        }
        else if (g_hookControlVehicle->matrix &&
                 (g_hookVehicleProcess == 0x6f1770 || g_hookVehicleProcess == 0x6c9260 || g_hookVehicleProcess == 0x6c7050))
        {
            g_hookControlVehicle->matrix->position.z = g_hookSavedMatrix.position.z;
            g_hookControlVehicle->speed.z = g_hookSavedSpeed.z;
        }
        if (g_hookVehicleProcess == 0x6bfa30 || g_hookVehicleProcess == 0x6b9250)
        {
            g_hookControlVehicle->bikeLean = g_hookVehicleLean;
            g_hookControlVehicle->bikeLeanTarget = g_hookVehicleLeanTarget;
            float* lean = &g_hookControlVehicle->bikeLean;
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
    else if (g_hookControlVehicle->driver && !g_hookControlVehicle->driver->type &&
             g_hookControlVehicle->driver == GameFindLocalPed())
    {
        // local driver
        if (!(g_hookControlVehicle->vehicleFlags[0] & 0x10))
        {
            if (g_hookVehicleVtable == 0x871680)
                g_hookControlVehicle->entityType |= 0x20;
            g_hookRestoreKeys = 1;
            UpdateKeys();
            g_hookVehicleKeys = GetInternalKeys();
            g_hookVehicleKeys->current.square = 0;
            g_hookVehicleKeys->previous.square = 0;
            g_hookVehicleKeys->current.cross = 0;
            g_hookVehicleKeys->previous.cross = 0;
        }
        else
        {
            g_hookControlVehicle->entityType &= 0xdf;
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
        if (GameHasOccupiedLinkedVehicle(g_hookControlVehicle) || GameIsTrainVehicle(g_hookControlVehicle) ||
            GameIsVehicleInStreamingArea(g_hookControlVehicle))
        {
            if (g_hookControlVehicle->matrix)
            {
                memcpy(&g_hookSavedMatrix, g_hookControlVehicle->matrix, sizeof(g_hookSavedMatrix));
                g_hookSavedSpeed.x = g_hookControlVehicle->speed.x;
                g_hookSavedSpeed.y = g_hookControlVehicle->speed.y;
                g_hookSavedSpeed.z = g_hookControlVehicle->speed.z;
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
__declspec(naked) void VehicleHorn_Hook()
{
    __asm {
        mov g_hookHornThis, ecx
        mov edx, [esp+4]
        mov g_hookHornArgument, edx
        mov eax, [edx+0x10]
        mov g_hookHornVehicle, eax
    }
    g_hookHornStatus = g_hookHornVehicle->entityType;
    if (g_hookHornVehicle->driver && g_hookHornVehicle->driver->stateFlags & 0x100)
        g_hookHornVehicle->entityType = 2;
    else
        g_hookHornVehicle->entityType = 0x22;
    __asm {
        push g_hookHornArgument
        mov ecx, g_hookHornThis
        mov edx, 0x5002c0
        call edx
    }
    g_hookHornVehicle->entityType = g_hookHornStatus;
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
        g_hookEventVehicleId = g_hookEventVehiclePool->Find(g_hookControlVehicle);
        if (g_hookEventVehicleId == 0xffff)
            return FALSE;
        if (!g_hookEventVehiclePool->DoesExist(g_hookEventVehicleId))
            return FALSE;
        CVehicle* vehicle = g_hookEventVehiclePool->Get(g_hookEventVehicleId);
        g_hookEnterVehicle = vehicle;
        if (vehicle->m_dwLocked || vehicle->m_pGameVehicle->model == 0x23a)
            return FALSE;
        if (g_hookEventLocalPlayer && g_hookEventLocalPlayer->GetPed() && g_hookEventLocalPlayer->GetPed()->IsCuffed())
            return FALSE;
        if (g_hookEventLocalPlayer && g_hookEventLocalPlayer->GetPed() && g_hookEventLocalPlayer->GetPed()->IsCarrying())
            return FALSE;
        GamePed* driver = g_hookEnterVehicle->m_pGameVehicle->driver;
        if (driver)
        {
            if (driver->type)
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
__declspec(naked) void TaskEnterVehicleDriver_Hook()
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
__declspec(naked) void TaskExitVehicle_Hook()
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
        if (g_pNetGame && GameFindLocalPed()->vehicle == g_hookControlVehicle)
        {
            g_hookEventVehiclePool = g_pNetGame->GetVehiclePool();
            g_hookEventVehicleId = g_hookEventVehiclePool->Find(GameFindLocalPed()->vehicle);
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
__declspec(naked) void GetNewVehicleDependingOnCarModel_Hook()
{
    __asm pushad
    if (!g_hookAllowVehicleCreation)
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
__declspec(naked) void CRadar_GetRadarTraceColour_Hook()
{
    __asm mov eax, [esp+4]
    __asm mov g_hookRadarIndex, eax
    PlayerColors::Get(g_hookRadarIndex);
    __asm ret
}

// 0x000a37c0
__declspec(naked) void CCheat_AddToCheatString_Hook()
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
__declspec(naked) void RwCameraSetFarClipPlane_Hook()
{
    // clang-format off
    __asm {
        fld dword ptr [g_gameFarClipDistance]
        push esi
        mov esi, dword ptr [esp + 8]
        mov edx, dword ptr [g_gameSetFarClipReturn]
        jmp edx
    }
    // clang-format on
}

// Native does not return. Preserve its unsigned deadline comparison/wrap behavior.
// 0x000a3800
__declspec(naked) void CGame_Shutdown_Hook()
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
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    WORD result = players->Find(entity);
    if (result == 0xffff)
    {
        CVehiclePool* vehicles = g_pNetGame->GetVehiclePool();
        WORD vehicle = vehicles->Find(entity);
        if (vehicle != 0xffff)
        {
            int last = players->GetLargestId();
            for (int player = 0; player <= last; player++)
            {
                if (players->IsConnected((WORD)player))
                {
                    CRemotePlayer* remote = players->GetPlayer((WORD)player);
                    if (remote->m_state.vehicleId == vehicle)
                    {
                        result = (WORD)player;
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
    CActorPool* actors = g_pNetGame->GetActorPool();
    return actors->Find(entity);
}

// 0x000a3910
#pragma inline_depth(0)
BOOL __stdcall GameNotifyPedDamage(GameDamageResponse* damage, GamePed* ped)
{
    GamePed* local = GameFindLocalPed();
    BYTE taken = 0;
    if (!g_pNetGame)
        return FALSE;
    if (damage->entity != local && ped && ped->vtable == 0x86c0a8)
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
            if (surfing->m_pGameEntity == damage->entity || damage->weapon == 54)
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
            if (players->GetPlayer(player)->m_state.isNpc)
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
__declspec(naked) void PedDamage_Hook()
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
    if (GameNotifyPedDamage(g_hookDamageResponse, g_hookDamagePed))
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
__declspec(naked) void CCamera_CamShake_Sniper_Hook() { __asm ret }
// clang-format on
// 0x000a3ad0
__declspec(naked) void CWeapon_TakePhotograph_Hook()
{
    __asm mov ebx, [esp+8]
    __asm mov g_hookCameraPed, ebx
    __asm pushad
    if (g_hookCameraPed == GameFindLocalPed())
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
__declspec(naked) void CTrain_ProcessControl_Derailment_Hook()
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
__declspec(naked) void CAnimManager_UncompressAnimation_Hook()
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
__declspec(naked) void IsAlreadyRunning_Hook()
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
__declspec(naked) void ComputeEventResponseTask_Hook()
{
    // clang-format off
    __asm {
        mov edi, dword ptr [esp + 4]
        mov dword ptr [g_hookPickupBackend], edi
        mov dword ptr [g_hookEventHandler], ecx
        pushad
        mov edx, dword ptr [edi]
        mov ecx, edi
        call dword ptr [edx + 4]
        mov dword ptr [g_hookEventType], eax
        popad
        mov eax, dword ptr fs:[0]
        mov edx, 0x4c3876
        jmp edx
    }
    // clang-format on
}

// 0x000a3b90
__declspec(naked) void CPed_Render_Hook()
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
__declspec(naked) void CPed_Say_Hook()
{
    __asm {
        mov eax, [esp+4]
        mov g_hookSayPhrase, eax
        mov eax, [esp+8]
        mov g_hookSayDelay, eax
        mov eax, [esp+0xc]
        mov g_hookSayProbability, eax
        mov eax, [esp+0x10]
        mov g_hookSayOverrideSilence, eax
        mov eax, [esp+0x14]
        mov g_hookSayForceAudible, eax
        mov eax, [esp+0x18]
        mov g_hookSayFrontEnd, eax
        pushad
    }
    if (g_hookSayPhrase != 45 && g_pChat)
        g_pChat->AddDebugMessage("CPed::Say(%u,%u,%f,%u,%u,%u)", g_hookSayPhrase, g_hookSayDelay, g_hookSayProbability, g_hookSayOverrideSilence,
                                 g_hookSayForceAudible, g_hookSayFrontEnd);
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
__declspec(naked) void ZoneOverlay_Hook()
{
    __asm pushad
    if (g_pNetGame && g_pNetGame->GetGangZonePool())
        g_pNetGame->GetGangZonePool()->Draw();
    __asm popad
    __asm ret
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a3c80
__declspec(naked) void PlayerWalk_Hook()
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
__declspec(naked) void PickUpPickup_Hook()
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
__declspec(naked) void CProjectileInfo_Update_Hook()
{
    __asm mov g_hookProjectileObject, esi
    __asm mov g_hookProjectileInfo, ebx
    __asm pushad
    if (!g_hookProjectileInfo->creator)
    {
        __asm {
            push g_hookProjectileObject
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
__declspec(naked) void RemoveDetonatorProjectiles_Hook()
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
__declspec(naked) void CPointRoute_From_Hook()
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
__declspec(naked) void ProcessCommands500To599_Hook()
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
__declspec(naked) void CText_Get_Hook()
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
        g_hookMenuTextResult = g_pNetGame->GetMenuPool()->GetTextPointer((char*)g_hookPedControlThis + 4);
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
__declspec(naked) void Rand_Hook()
{
    __asm mov eax, [esp]
    __asm mov g_hookRandomReturn, eax
    rand();
    __asm ret
}

// 0x000a3e50
__declspec(naked) void CPlayerPed_ProcessCollision_Hook()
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
__declspec(naked) void SetEnvironmentMapCB_Hook()
{
    __asm {
        mov eax, [esp+4]
        mov g_hookEnvMapMaterial, eax
        mov eax, [esp+8]
        mov g_hookEnvMapTexture, eax
    }
    UnFuck((void*)0x6d64f0, 1);
    *(BYTE*)0x6d64f0 = 0xc3;
    __asm {
        push 0
        push g_hookEnvMapMaterial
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
__declspec(naked) void AddPoliceAudioEvent_Hook()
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
__declspec(naked) void CAnimManager_AddAnimation_Hook()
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
    g_hookAnimationPed = GameFindLocalPed();
    if (g_hookAnimationPed)
        g_hookAnimationLocalClump = g_hookAnimationPed->rwObject;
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
__declspec(naked) void CAnimManager_BlendAnimation_Hook()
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
    g_hookAnimationPed = GameFindLocalPed();
    if (g_hookAnimationPed)
        g_hookAnimationLocalClump = g_hookAnimationPed->rwObject;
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
__declspec(naked) void CAnimManager_BlendAnimationHierarchy_Hook()
{
    __asm {
        mov edx, [esp]
        mov g_hookAnimationReturn, edx
        mov edx, [esp+4]
        mov g_hookAnimationClump, edx
        mov edx, [esp+8]
        mov g_hookAnimationHierarchy, edx
        mov edx, [esp+12]
        mov g_hookAnimationId, edx
        mov edx, [esp+16]
        mov g_hookAnimationBlend, edx
        pushad
    }
    g_hookAnimationPed = GameFindLocalPed();
    if (g_hookAnimationPed)
        g_hookAnimationLocalClump = g_hookAnimationPed->rwObject;
    else
        g_hookAnimationLocalClump = 0;
    __asm {
        popad
        push -1
        push 0x83bd6b
        jmp g_hookAnimationContinueC
    }
}

// 0x000a4110
__declspec(naked) void CAnimManager_AddAnimationAndSync_Hook()
{
    __asm {
        mov edx, [esp+4]
        mov g_hookAnimationClump, edx
        mov edx, [esp+8]
        mov g_hookAnimationAssociation, edx
        mov edx, [esp+0xc]
        mov g_hookAnimationGroup, edx
        mov edx, [esp+0x10]
        mov g_hookAnimationId, edx
        pushad
    }
    g_hookAnimationKey = GameGetAnimationGroupKey(g_hookAnimationGroup, g_hookAnimationId);
    g_hookAnimationIndex = GameFindAnimationByKey(g_hookAnimationKey);
    __asm popad
    __asm jmp g_hookAnimationContinueD
}
// 0x000a4170
__declspec(naked) void CVehicleModelInfo_SetClump_Hook()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookSetClumpReturn], eax
        pushad
        popad
        mov eax, 0x4c95c0
        jmp eax
    }
    // clang-format on
}

// 0x000a4190
__declspec(naked) void RwRasterDestroy_Hook()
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
        mov edx, g_gameRasterDestroyReturn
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
__declspec(naked) void PlateRasterCreate_Hook()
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
__declspec(naked) void CVehicle_Render_Hook()
{
    // clang-format off
    __asm { mov g_hookSavedEsi,esi
        ret }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.
// 0x000a42d0
__declspec(naked) void CObject_Render_Hook()
{
    __asm {
        mov eax, [esp]
        mov g_hookMaterialReturn, eax
        mov g_hookMaterialBackend, ecx
        pushad
    }
    if (g_hookMaterialBackend)
        g_clientCrashLastRenderedObject = g_hookMaterialBackend->model;
    g_hookObjectDrawWrapper = 0;
    if (g_pNetGame && g_hookMaterialBackend && g_hookMaterialBackend->flags & 0x80000000)
    {
        g_hookObjectDrawWrapper = g_pNetGame->GetObjectPool()->Find(g_hookMaterialBackend);
        if (g_hookObjectDrawWrapper)
        {
            g_hookObjectDrawWrapper->BeforeMaterialRender();
        }
        else
        {
            g_hookMaterialPlayerPool = g_pNetGame->GetPlayerPool();
            if (g_hookMaterialPlayerPool)
            {
                g_hookObjectDrawWrapper = g_hookMaterialPlayerPool->FindAccessory(g_hookMaterialBackend);
                if (g_hookObjectDrawWrapper)
                    g_hookObjectDrawWrapper->BeforeMaterialRender();
            }
        }
    }
    if (g_debugScriptObjects && g_hookMaterialBackend && g_hookMaterialBackend->flags & 0x80000000)
    {
        g_hookObjectDrawWrapper = g_debugScriptObjects->Find(g_hookMaterialBackend);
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
__declspec(naked) void CAutomobile_OpenDoor_Hook()
{
    __asm {
        mov eax, [esp]
        mov g_hookOpenDoorReturn, eax
        mov eax, [esp+4]
        mov g_hookOpenDoorPed, eax
        mov eax, [esp+8]
        mov g_hookOpenDoorComponent, eax
        mov eax, [esp+0xc]
        mov g_hookOpenDoorIndex, eax
        mov eax, [esp+0x10]
        mov g_hookOpenDoorRatio, eax
        mov eax, [esp+0x14]
        mov g_hookOpenDoorPlaySound, eax
        pushad
    }
    if (g_hookOpenDoorPed == GameFindLocalPed() && g_pNetGame && g_pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPed()->IsCuffed())
    {
        __asm popad
        __asm ret 0x14
    }
    __asm popad
    __asm mov eax, 0x6a6ae0
    __asm jmp eax
}

// 0x000a4450
__declspec(naked) void CVehicle_GetVehicleLightsStatus_Hook()
{
    __asm mov g_hookLightsBackend, esi
    __asm pushad
    if (g_pNetGame)
    {
        g_hookLightsVehiclePool = g_pNetGame->GetVehiclePool();
        g_hookLightsVehicleId = g_hookLightsVehiclePool->Find(g_hookLightsBackend);
        if (g_hookLightsVehicleId != 0xffff)
        {
            g_hookLightsVehicle = g_hookLightsVehiclePool->Get(g_hookLightsVehicleId);
            if (g_hookLightsVehicle)
            {
                if (g_hookLightsVehicle->GetLightsState())
                    g_hookLightsBackend->vehicleFlags[0] |= 0x40;
                else
                    g_hookLightsBackend->vehicleFlags[0] &= 0xbf;
            }
        }
    }
    __asm popad
    __asm mov eax, 0x6d55c0
    __asm jmp eax
}

// 0x000a4510
__declspec(naked) void CCam_ProcessAimWeapon_Hook()
{
    __asm {
        mov g_hookAimCam, ecx
        mov eax, [esp]
        mov g_hookAimReturn, eax
        mov eax, [esp+4]
        mov g_hookAimTarget, eax
        mov eax, [esp+8]
        mov g_hookAimOrientation, eax
        mov eax, [esp+0xc]
        mov g_hookAimSpeed, eax
        mov eax, [esp+0x10]
        mov g_hookAimSpeedWanted, eax
        pushad
        push g_hookAimSpeedWanted
        push g_hookAimSpeed
        push g_hookAimOrientation
        push g_hookAimTarget
        mov ecx, g_hookAimCam
        mov edx, 0x521500
        call edx
    }
    g_pGame->GetPlayerPed()->GetAimOffsetMatrix(&g_hookAimOffsetMatrix);
    if (g_pGame->GetPlayerPed()->IsInVehicle())
    {
        g_hookAimVehicle = g_pGame->GetPlayerPed()->GetVehicle();
        if (g_hookAimVehicle)
        {
            memcpy(&g_hookMountedMatrix, g_hookAimVehicle->matrix, sizeof(CMatrix));
            GameRotateRwMatrixOnAxis(&g_hookMountedMatrix, 2, 90.0f);
            GameRotateRwMatrixOnAxis(&g_hookMountedMatrix, 0, 90.0f);
            g_hookAimCameraAim = AimStuff::GetInternalAim();
            g_hookAimCameraAim->front.x = g_hookMountedMatrix.right.x;
            g_hookAimCameraAim->front.y = g_hookMountedMatrix.right.y;
            g_hookAimCameraAim->front.z = g_hookMountedMatrix.right.z;
            g_hookAimCameraAim->up.x = g_hookMountedMatrix.up.x;
            g_hookAimCameraAim->up.y = g_hookMountedMatrix.up.y;
            g_hookAimCameraAim->up.z = g_hookMountedMatrix.up.z;
        }
    }
    g_hookAimCam->source.x = g_hookAimOffsetMatrix.position.x;
    g_hookAimCam->source.y = g_hookAimOffsetMatrix.position.y;
    g_hookAimCam->source.z = g_hookAimOffsetMatrix.position.z;
    __asm popad
    __asm ret 0x10
}

// 0x000a4680
__declspec(naked) void CStreaming_ConvertBufferToObject_Hook()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookConvertBuffer], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookConvertModel], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookConvertStream], eax
        pushad
        popad
        mov eax, 0x40c6b0
        jmp eax
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.
// 0x000a46b0
__declspec(naked) void CWorld_ProcessAttachedEntities_Hook()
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
__declspec(naked) void FindPlayerSpeed_Hook()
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
__declspec(naked) void CFileLoader_LoadObjectInstance_Hook()
{
    __asm {
        mov eax, [esp+4]
        mov g_hookMarker, eax
        mov eax, [esp+8]
        mov g_hookMarkerArgument, eax
        pushad
    }
    if (g_hookMarker && GameShouldSuppressMarker(g_hookMarker->model, g_hookMarker->position.x, g_hookMarker->position.y, g_hookMarker->position.z))
        g_hookMarker->model = 19300;
    if (g_hookSuppressAllMarkers)
        g_hookMarker->model = 19300;
    __asm {
        popad
        push -1
        push 0x83c931
        mov eax, 0x538097
        jmp eax
    }
}

// 0x000a4850
__declspec(naked) void CObject_CreateRwObject_Hook()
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
__declspec(naked) void CObject_Destructor_Hook()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookRenderReturn], eax
        mov dword ptr [g_hookDestroyedObject], ecx
        pushad
        popad
        mov eax, 0x5a2bd0
        jmp eax
    }
    // clang-format on
}

// 0x000a48c0
__declspec(naked) void CEntity_DeleteRwObject_Hook()
{
    __asm {
        mov eax, [esp]
        mov g_hookRenderReturn, eax
        mov g_hookRenderObject, ecx
        pushad
    }
    if (g_hookRenderObject->model == 3586 || g_hookRenderObject->model == 3743 || g_hookRenderObject->model == 8980 ||
        g_hookRenderObject->model == 8979)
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
__declspec(naked) void CEscalator_Update_Hook()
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
__declspec(naked) void CAutomobile_BreakTowLink_Hook()
{
    __asm mov g_hookTrailerBackend, ecx
    __asm pushad
    if (g_pNetGame && !g_vehicleDetachingTrailer && g_hookTrailerBackend && g_hookTrailerBackend->health > 0.0f)
    {
        g_hookTrailerPool = g_pNetGame->GetVehiclePool();
        g_hookTrailerId = g_hookTrailerPool->Find(g_hookTrailerBackend->tractor);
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
__declspec(naked) void CCamera_Find3rdPersonCamTargetVector_Hook()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookTargetVectorCamera], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookTargetVectorRange], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookTargetVectorOriginX], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookTargetVectorOriginY], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookTargetVectorOriginZ], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [g_hookTargetVectorSource], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [g_hookTargetVectorTarget], eax
        pushad
        popad
        push dword ptr [g_hookTargetVectorTarget]
        push dword ptr [g_hookTargetVectorSource]
        push dword ptr [g_hookTargetVectorOriginZ]
        push dword ptr [g_hookTargetVectorOriginY]
        push dword ptr [g_hookTargetVectorOriginX]
        push dword ptr [g_hookTargetVectorRange]
        mov ecx, dword ptr [g_hookTargetVectorCamera]
        mov eax, 0x514970
        call eax
        pushad
        popad
        ret 0x18
    }
    // clang-format on
}

// 0x000a4b20
__declspec(naked) void CWeapon_Fire_Hook()
{
    __asm {
        mov ebx, [esp+4]
        mov g_hookFireEntity, ebx
        mov ebx, [esp+8]
        mov g_hookFirePosition, ebx
        mov ebx, [esp+0xc]
        mov g_hookFireMuzzle, ebx
        pushad
    }
    if (g_pGame && g_pGame->GetPlayerPed())
        g_pGame->GetPlayerPed()->GetCameraAimRay(&g_hookAimRayOrigin, &g_hookAimRayTarget);
    __asm popad
    __asm mov ebx, 0x742300
    __asm jmp ebx
}

// 0x000a4b80
__declspec(naked) void CWeapon_FireInstantHit_Hook()
{
    __asm {
        mov ebx, [esp+4]
        mov g_hookFireEntity, ebx
        mov ebx, [esp+8]
        mov g_hookFirePosition, ebx
        mov ebx, [esp+0xc]
        mov g_hookFireMuzzle, ebx
        mov ebx, [esp+0x10]
        mov g_hookFireTargetEntity, ebx
        mov ebx, [esp+0x14]
        mov g_hookFireTarget, ebx
        mov ebx, [esp+0x18]
        mov g_hookFireOrigin, ebx
        mov ebx, [esp+0x1c]
        mov g_hookFireFlag, ebx
        pushad
    }
    if (g_pGame && g_pGame->GetPlayerPed())
        g_pGame->GetPlayerPed()->GetCameraAimRay(&g_hookAimRayOrigin, &g_hookAimRayTarget);
    __asm popad
    __asm mov ebx, 0x73fb10
    __asm jmp ebx
}

// 0x000a4c10
__declspec(naked) void CTimer_UpdateVariables_Hook()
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
__declspec(naked) void CPhysical_PositionAttachedEntity_Hook()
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
        g_hookObjectRotationWrapper = g_pNetGame->GetObjectPool()->Find(g_hookObjectBackend);
        if (g_hookObjectRotationWrapper)
            g_hookObjectRotationWrapper->UpdateAttachedObjectRotation();
    }
    __asm popad
    __asm mov eax, g_hookObjectResult
    __asm ret
}

// 0x000a4c90
__declspec(naked) void CMessages_Display_Hook()
{
    if (g_pGame->IsMenuVisible())
        __asm ret
    __asm mov edx, 0x69efc0
    __asm jmp edx
}

// 0x000a4cb0
__declspec(naked) void TaskUseGun_SetMoveAnim_Hook()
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
__declspec(naked) void CRenderer_SetupEntityVisibility_Hook()
{
    __asm {
        mov eax, [esp+4]
        mov edx, g_hookVisibilityWatchedEntity
        cmp eax, edx
        je patched
        mov edx, 0x554230
        jmp edx
    patched:
        mov edx, [esp+4]
        mov g_hookVisibilityEntity, edx
        mov edx, [esp+8]
        mov g_hookVisibilityDistance, edx
        pushad
    }
    memcpy(g_hookSavedRendererCamera, (void*)0xb76870, 12);
    memcpy((void*)0xb76870, g_hookVisibilityCamera, 12);
    UnFuck((void*)0x5543c0, 32);
    memset((void*)0x5543c0, 0x90, 22);
    memset((void*)0x5543dc, 0x90, 2);
    __asm {
        push g_hookVisibilityDistance
        push g_hookVisibilityEntity
        mov edx, 0x554230
        call edx
        mov g_hookVisibilityResult, eax
        pop edx
        pop edx
    }
    memcpy((void*)0xb76870, g_hookSavedRendererCamera, 12);
    memcpy((void*)0x5543c0, g_hookRestore5543C0, 22);
    memcpy((void*)0x5543dc, &g_hookRestore5543DC, 2);
    __asm popad
    __asm mov eax, g_hookVisibilityResult
    __asm ret
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a4df0
__declspec(naked) void CRenderer_RenderEverythingBarRoads_Hook()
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
__declspec(naked) void CRenderer_RenderFadingInEntities_Hook()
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
__declspec(naked) void CRenderer_AddEntityToRenderList_Hook()
{
    __asm push esi
    __asm mov esi, [esp + 8]
    __asm mov g_hookObjectDrawBackend, esi
    __asm pushad
    if (g_pNetGame && g_hookObjectDrawBackend && g_hookObjectDrawBackend->vtable == 0x866f60 && (g_hookObjectDrawBackend->flags & 0x80000000))
    {
        g_hookObjectDrawWrapper = g_pNetGame->GetObjectPool()->Find(g_hookObjectDrawBackend);
        if (g_hookObjectDrawWrapper && (g_hookObjectDrawWrapper->hasMaterials || g_hookObjectDrawWrapper->streamingDistance > 300.0f || g_hookObjectDrawWrapper->timeVisibilityEnabled))
        {
            __asm popad
            __asm pop esi
            __asm ret
        }
    }
    if (g_debugScriptObjects && g_hookObjectDrawBackend && g_hookObjectDrawBackend->vtable == 0x866f60 && (g_hookObjectDrawBackend->flags & 0x80000000))
    {
        g_hookObjectDrawWrapper = g_debugScriptObjects->Find(g_hookObjectDrawBackend);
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
BOOL GameShouldBlockVehicleDamage(GameVehicle* vehicle, GameEntity* attacker, DWORD unused)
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
__declspec(naked) void CVehicle_InflictDamage_Hook()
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
    g_hookVehicleDamageBlocked = GameShouldBlockVehicleDamage(g_hookVehicleDamageReceiver, g_hookVehicleDamageAttacker, g_hookVehicleDamageWord);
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
__declspec(naked) void CEventDamage_AffectsPed_Hook()
{
    __asm {
        mov g_hookDamageEvent, ecx
        mov eax, [esp+4]
        mov g_hookDamageEventPed, eax
        pushad
    }
    if (g_pNetGame && g_hookDamageEventPed == GameFindLocalPed() && *g_clientCrashPedContext)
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
__declspec(naked) void RenderRoadsignAtomic_Hook()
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
int ReturnTwo_Hook()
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
        g_hookBulletHitEntity = (GameEntity*)*entity;
        if (g_hookBulletHitEntity && g_hookBulletHitEntity->matrix)
        {
            if (!g_netStatsShotCompMode)
            {
                memset(&g_hookBulletInverseMatrix, 0, sizeof(g_hookBulletInverseMatrix));
                memset(&g_hookBulletOrthoMatrix, 0, sizeof(g_hookBulletOrthoMatrix));
                GameOrthoNormalizeRwMatrix(&g_hookBulletOrthoMatrix, g_hookBulletHitEntity->matrix);
                GameInvertRwMatrix(&g_hookBulletInverseMatrix, &g_hookBulletOrthoMatrix);
                GameTransformPoint(&g_hookBulletHitData.offset, &g_hookBulletInverseMatrix, collision);
            }
            else
            {
                g_hookBulletHitData.offset.x = collision->x - g_hookBulletHitEntity->matrix->position.x;
                g_hookBulletHitData.offset.y = collision->y - g_hookBulletHitEntity->matrix->position.y;
                g_hookBulletHitData.offset.z = collision->z - g_hookBulletHitEntity->matrix->position.z;
            }
            g_hookBulletHitData.entity = g_hookBulletHitEntity;
        }
    }
    g_pGame->GetPlayerPed()->SetBulletData(&g_hookBulletHitData);
}

// 0x000a5290
__declspec(naked) void CPlayerPed_FindWeaponLockOnTarget_Hook()
{
    __asm mov g_hookLockOnPed, ecx
    __asm pushad
    if (g_pGame && g_pGame->UsingGamepad())
    {
        __asm popad
        __asm mov ecx, g_hookLockOnPed
        __asm ret
    }
    __asm {
        mov ecx, g_hookLockOnPed
        mov edx, 0x60dc50
        call edx
        popad
        mov ecx, g_hookLockOnPed
        ret
    }
}

// 0x000a52d0
__declspec(naked) void CCamera_UpdateAimingCoors_Hook()
{
    __asm {
        mov g_hookAimingCamera, ecx
        mov eax, [esp+4]
        mov g_hookAimingTarget, eax
        pushad
    }
    if (g_pNetGame && g_pChat)
        g_pChat->AddDebugMessage("Joypad: %d LocalContext: %u UpdateCameraAim: %f %f %f", g_pGame->UsingGamepad(), g_hookLocalPedControl, g_hookAimingTarget->x,
                                 g_hookAimingTarget->y, g_hookAimingTarget->z);
    __asm {
        mov ecx, g_hookAimingCamera
        push g_hookAimingTarget
        mov eax, 0x50cb10
        call eax
        popad
        ret 4
    }
}

// Unreferenced in the original binary.
// 0x000a5350
int ReturnZero_Hook()
{
    return 0;
}

// 0x000a5360
DWORD GameProcessShotLineOfSight(const CVector* origin, CVector* target, void* collision, void** entity, DWORD buildings, DWORD vehicles, DWORD peds,
                                 DWORD objects, DWORD dummies, DWORD seeThrough, DWORD cameraIgnore, DWORD shootThrough)
{
    if (g_netStatsShotCompMode != 2 && g_pedFiringContext && g_pedFiringContext != g_pGame->GetPlayerPed())
    {
        if (g_pedFiringData && g_pedFiringData->entity && g_pedFiringData->entity->vtable != 0x863c40 && g_pedFiringData->entity->matrix)
        {
            if (!g_netStatsShotCompMode)
            {
                GameTransformPoint(&g_hookAdjustedShotPoint, g_pedFiringData->entity->matrix, &g_pedFiringData->offset);
            }
            else
            {
                g_hookAdjustedShotPoint.x = g_pedFiringData->entity->matrix->position.x + g_pedFiringData->offset.x;
                g_hookAdjustedShotPoint.y = g_pedFiringData->entity->matrix->position.y + g_pedFiringData->offset.y;
                g_hookAdjustedShotPoint.z = g_pedFiringData->entity->matrix->position.z + g_pedFiringData->offset.z;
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
            (GameFindLocalPed()->stateFlags & 0x100 && *entity == GameFindLocalPed()->vehicle))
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
__declspec(naked) void CWeapon_FireInstantHitCall_Hook()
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
__declspec(naked) void CWeapon_FireSniperCall_Hook()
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
__declspec(naked) void CBulletInfo_AddBullet_Hook(DWORD creator, DWORD weapon, float x, float y, float z, float speedX, float speedY, float speedZ)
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
BYTE BuildCacheOfCameraCollision_Hook(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second)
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
__declspec(naked) void CheckCameraCollisionVehicles_Hook()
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
__declspec(naked) void CameraToIgnoreThisObject_Hook()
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
__declspec(naked) void CAutomobile_ProcessEntityCollision_Hook()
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
        g_hookContactOther->model >= 400 && g_hookContactOther->model <= 611 && g_hookContactThis->driver &&
        g_hookContactOther->driver)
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
__declspec(naked) void CBike_ProcessEntityCollision_Hook()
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
        g_hookContactOther->model >= 400 && g_hookContactOther->model <= 611 && g_hookContactThis->driver &&
        g_hookContactOther->driver)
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
__declspec(naked) void CMonsterTruck_ProcessEntityCollision_Hook()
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
        g_hookContactOther->model >= 400 && g_hookContactOther->model <= 611 && g_hookContactThis->driver &&
        g_hookContactOther->driver)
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
__declspec(naked) void CPhysical_ProcessEntityCollision_Hook()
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
        g_hookContactOther->model >= 400 && g_hookContactOther->model <= 611 && g_hookContactThis->driver &&
        g_hookContactOther->driver)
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
__declspec(naked) void CVehicle_UsesSiren_Hook()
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
            g_hookSirenVehicleId = g_pNetGame->GetVehiclePool()->Find(g_hookSirenVehicle);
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
__declspec(naked) void WeatherAudio_UpdateParameters_Hook()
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
__declspec(naked) void CStreaming_RequestModel_Hook()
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
DWORD __cdecl NodeNameStreamRead_Hook(void* arg0, DWORD nameLength, void* arg2)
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
DWORD __cdecl RpGeometry2dEffectStreamRead_Hook(void* arg0, DWORD dataLength, void* arg2)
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
__declspec(naked) void CWorld_ProcessVerticalLine_Hook()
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
    InstallCallHook(0x58fc53, (DWORD)CHud_DrawRadar_Hook);
    InstallCallHook(0x58fbbf, (DWORD)CHud_DrawCrossHairs_Hook);
    InstallCallHook(0x53c104, (DWORD)CCamera_Process_Hook);
    InstallCallHook(0x53e981, (DWORD)Idle_Hook);
    GameWriteProtectedDword(0x86d1b0, (DWORD)CPed_Render_Hook);
    GameWriteProtectedDword(0x86c0f0, (DWORD)CPed_Render_Hook);
    GameWriteProtectedDword(0x86c168, (DWORD)CPed_Render_Hook);
    GameWriteProtectedDword(0x86c248, (DWORD)CPed_Render_Hook);
    GameWriteProtectedDword(0x86c3a0, (DWORD)CPed_Render_Hook);
    InstallCallHook(0x53e930, (DWORD)CTimer_GetCurrentTimeInCycles_Hook);
    return;
}

// 0x000a6020
void GameInstallHooks()
{
    GamePrepareHooks();
    GameInstallHook(0x4d3aa0, (DWORD)CAnimManager_AddAnimation_Hook, 0x4d3934, g_addAnimationHookJump, 10);
    GameInstallHook(0x4d4610, (DWORD)CAnimManager_BlendAnimation_Hook, 0x4d4609, g_blendAnimationHookJump, 7);
    GameWriteProtectedDword(0x86d190, (DWORD)CPlayerPed_ProcessControl_Hook);
    GameWriteProtectedDword(0x86c0d0, (DWORD)CCivilianPed_ProcessControl_Hook);
    GameWriteProtectedDword(0x86d744, (DWORD)TaskUseGun_SetPedPosition_Hook);
    InstallCallHook(0x7330a2, (DWORD)CPed_GetWeaponSkill_Hook);
    GameWriteProtectedDword(0x86d194, (DWORD)CPlayerPed_ProcessCollision_Hook);
    InstallCallHook(0x5689fd, (DWORD)CWorld_ProcessAttachedEntities_Hook);
    InstallCallHook(0x53ea03, (DWORD)CWorld_ProcessPedsAfterPreRender_Hook);
    GameWriteProtectedDword(0x871148, (DWORD)AllVehicles_ProcessControl_Hook);
    GameWriteProtectedDword(0x8721c8, (DWORD)AllVehicles_ProcessControl_Hook);
    GameWriteProtectedDword(0x871388, (DWORD)AllVehicles_ProcessControl_Hook);
    GameWriteProtectedDword(0x871970, (DWORD)AllVehicles_ProcessControl_Hook);
    GameWriteProtectedDword(0x8716a8, (DWORD)AllVehicles_ProcessControl_Hook);
    GameWriteProtectedDword(0x871550, (DWORD)AllVehicles_ProcessControl_Hook);
    GameWriteProtectedDword(0x871800, (DWORD)AllVehicles_ProcessControl_Hook);
    GameWriteProtectedDword(0x871b10, (DWORD)AllVehicles_ProcessControl_Hook);
    GameWriteProtectedDword(0x872398, (DWORD)AllVehicles_ProcessControl_Hook);
    GameWriteProtectedDword(0x871c50, (DWORD)AllVehicles_ProcessControl_Hook);
    InstallCallHook(0x501b1d, (DWORD)VehicleHorn_Hook);
    InstallCallHook(0x501b42, (DWORD)VehicleHorn_Hook);
    InstallCallHook(0x501fc2, (DWORD)VehicleHorn_Hook);
    InstallCallHook(0x502067, (DWORD)VehicleHorn_Hook);
    InstallCallHook(0x5021ae, (DWORD)VehicleHorn_Hook);
    InstallCallHook(0x5869bf, (DWORD)ZoneOverlay_Hook);
    InstallCallHook(0x5759e4, (DWORD)ZoneOverlay_Hook);
    InstallCallHook(0x609a4e, (DWORD)PlayerWalk_Hook);
    InstallCallHook(0x4579c6, (DWORD)PickUpPickup_Hook, 0xe9);
    InstallCallHook(0x73c252, (DWORD)CWeapon_TakePhotograph_Hook, 0xe9);
    InstallCallHook(0x73ace2, (DWORD)CCamera_CamShake_Sniper_Hook);
    InstallCallHook(0x6f8cf8, (DWORD)CTrain_ProcessControl_Derailment_Hook);
    GameInstallHook(0x6402f0, (DWORD)TaskEnterVehicleDriver_Hook, 0x6919bb, g_enterVehicleHookJump, 7);
    GameInstallHook(0x63b8c0, (DWORD)TaskExitVehicle_Hook, 0x63b8ba, g_exitVehicleHookJump, 7);
    GameInstallHook(0x438576, (DWORD)CCheat_AddToCheatString_Hook, 0x4385aa, g_cheatStringHookJump, 7);
    GameInstallHook(0x584770, (DWORD)CRadar_GetRadarTraceColour_Hook, 0x584a79, g_radarColourHookJump, 7);
    GameInstallHook(0x53c900, (DWORD)CGame_Shutdown_Hook, 0x53c8f1, g_shutdownHookJump, 7);
    GameInstallHook(0x4b5ac0, (DWORD)PedDamage_Hook, 0x4b5abc, g_pedDamageHookJump, 6);
    InstallCallHook(0x4d41c0, (DWORD)CAnimManager_UncompressAnimation_Hook, 0xe9);
    InstallCallHook(0x4e7427, (DWORD)AddPoliceAudioEvent_Hook);
    GameInstallHook(0x738f3a, (DWORD)CProjectileInfo_Update_Hook, 0x738b1b, g_projectileUpdateHookJump, 6);
    GameInstallHook(0x738877, (DWORD)RemoveDetonatorProjectiles_Hook, 0x73885b, g_detonatorHookJump, 6);
    GameInstallHook(0x6a0050, (DWORD)CText_Get_Hook, 0x6a0043, g_textGetHookJump, 9);
    InstallCallHook(0x6fded6, (DWORD)PlateRasterCreate_Hook);
    if (g_gameVersion == 1)
    {
        GameInstallHook(0x7fb020, (DWORD)RwRasterDestroy_Hook, 0x59c721, g_rasterDestroyHookJump, 6);
        g_gameRasterDestroyReturn = 0x7fb026;
    }
    else
    {
        GameInstallHook(0x7fb060, (DWORD)RwRasterDestroy_Hook, 0x59c721, g_rasterDestroyHookJump, 6);
        g_gameRasterDestroyReturn = 0x7fb066;
    }
    InstallCallHook(0x6d0e7e, (DWORD)CVehicle_Render_Hook);
    GameWriteProtectedDword(0x866fa8, (DWORD)CObject_Render_Hook);
    InstallCallHook(0x586c0a, (DWORD)FindPlayerSpeed_Hook);
    GameInstallHook(0x538090, (DWORD)CFileLoader_LoadObjectInstance_Hook, 0x538084, g_loadObjectHookJump, 7);
    InstallCallHook(0x718599, (DWORD)CEscalator_Update_Hook);
    GameWriteProtectedDword(0x866f7c, (DWORD)CObject_CreateRwObject_Hook);
    GameWriteProtectedDword(0x866f80, (DWORD)CEntity_DeleteRwObject_Hook);
    GameWriteProtectedDword(0x8585e8, (DWORD)CEntity_DeleteRwObject_Hook);
    GameWriteProtectedDword(0x871218, (DWORD)CAutomobile_BreakTowLink_Hook);
    GameWriteProtectedDword(0x871778, (DWORD)CAutomobile_BreakTowLink_Hook);
    GameWriteProtectedDword(0x8718d0, (DWORD)CAutomobile_BreakTowLink_Hook);
    GameWriteProtectedDword(0x871a40, (DWORD)CAutomobile_BreakTowLink_Hook);
    GameWriteProtectedDword(0x871be0, (DWORD)CAutomobile_BreakTowLink_Hook);
    InstallCallHook(0x5648d3, (DWORD)CPhysical_PositionAttachedEntity_Hook);
    InstallCallHook(0x53dfdd, (DWORD)CRenderer_RenderEverythingBarRoads_Hook);
    InstallCallHook(0x53e019, (DWORD)CRenderer_RenderFadingInEntities_Hook);
    GameInstallHook(0x5534b0, (DWORD)CRenderer_AddEntityToRenderList_Hook, 0x5534a6, g_renderListHookJump, 9);
    InstallCallHook(0x5342f9, (DWORD)RenderRoadsignAtomic_Hook);
    GameInstallHook(0x4b35a0, (DWORD)CEventDamage_AffectsPed_Hook, 0x4b3433, g_damageAffectsPedHookJump, 6);
    InstallCallHook(0x41b02e, (DWORD)BuildCacheOfCameraCollision_Hook);
    InstallCallHook(0x41af80, (DWORD)CheckCameraCollisionVehicles_Hook);
    InstallCallHook(0x41ab78, (DWORD)CameraToIgnoreThisObject_Hook);
    GameWriteProtectedDword(0x871178, (DWORD)CAutomobile_ProcessEntityCollision_Hook);
    GameWriteProtectedDword(0x8716d8, (DWORD)CAutomobile_ProcessEntityCollision_Hook);
    GameWriteProtectedDword(0x8719a0, (DWORD)CAutomobile_ProcessEntityCollision_Hook);
    GameWriteProtectedDword(0x871b40, (DWORD)CAutomobile_ProcessEntityCollision_Hook);
    GameWriteProtectedDword(0x8713b8, (DWORD)CBike_ProcessEntityCollision_Hook);
    GameWriteProtectedDword(0x871580, (DWORD)CBike_ProcessEntityCollision_Hook);
    GameWriteProtectedDword(0x871830, (DWORD)CMonsterTruck_ProcessEntityCollision_Hook);
    GameWriteProtectedDword(0x8721f8, (DWORD)CPhysical_ProcessEntityCollision_Hook);
    InstallCallHook(0x6e0954, (DWORD)CVehicle_UsesSiren_Hook);
    InstallCallHook(0x6b2bcb, (DWORD)CVehicle_UsesSiren_Hook);
    InstallCallHook(0x4f77da, (DWORD)CVehicle_UsesSiren_Hook);
    GameWriteProtectedDword(0x872a74, (DWORD)WeatherAudio_UpdateParameters_Hook);
    GameInstallHook(0x5674e0, (DWORD)CWorld_ProcessVerticalLine_Hook, 0x5674db, g_verticalLineHookJump, 6);
    return;
}

// 0x000a6d30
void GameInstallModelInfoHook()
{
    GameInstallHook(0x4087ea, (DWORD)CStreaming_RequestModel_Hook, 0x4087d7, g_requestModelHookJump, 6);
}

// 0x000a6d50
void GameInstallShotHooks()
{
    InstallCallHook(0x742495, (DWORD)CWeapon_FireInstantHitCall_Hook);
    InstallCallHook(0x7424ec, (DWORD)CWeapon_FireInstantHitCall_Hook);
    InstallCallHook(0x742548, (DWORD)CWeapon_FireInstantHitCall_Hook);
    InstallCallHook(0x740721, (DWORD)GameProcessShotLineOfSight);
    InstallCallHook(0x740b69, (DWORD)GameProcessShotLineOfSight);
    InstallCallHook(0x736247, (DWORD)GameProcessShotLineOfSight);
    InstallCallHook(0x7424cb, (DWORD)CWeapon_FireSniperCall_Hook);
    InstallCallHook(0x73ac4b, (DWORD)CBulletInfo_AddBullet_Hook);
}
// 0x000a6f00
void GameInstallVehicleDamageFilter()
{
    InstallCallHook(0x6d7c90, (DWORD)CVehicle_InflictDamage_Hook, 0xe9);
}
