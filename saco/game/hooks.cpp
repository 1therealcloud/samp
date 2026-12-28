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
BYTE* pbyteCameraMode = (BYTE*)0xb6f1a8;
// 0x00151960
BYTE* pbyteCurrentPlayer = (BYTE*)0xb7cd74; // GTA SA virtual address.
// 0x00151964
WORD* wCameraMode2 = (WORD*)0xb6f858;
// 0x00151968
DWORD* g_hookUnusedAddress = (DWORD*)0xb6b990;
// 0x0015196c
float fFarClip = 1400.0f;
// 0x00151970
WORD g_hookFaultPlayerId = 0xffff;
// 0x00151974
BYTE GameProcess_HookJmpCode[6] = {0xff, 0x25, 0xd1, 0xbe, 0x53, 0x00};
// 0x0015197c
BYTE TaskEnterVehicleDriver_HookJmpCode[7] = {0xff, 0x25, 0xbb, 0x19, 0x69, 0x00, 0x90};
// 0x00151984
BYTE TaskExitVehicle_HookJmpCode[7] = {0xff, 0x25, 0xba, 0xb8, 0x63, 0x00, 0x90};
// 0x0015198c
BYTE RadarTranslateColor_HookJmpCode[7] = {0xff, 0x25, 0x79, 0x4a, 0x58, 0x00, 0x90};
// 0x00151994
BYTE CheatProcessHook_JmpCode[7] = {0xff, 0x25, 0xaa, 0x85, 0x43, 0x00, 0x90};
// 0x0015199c
BYTE AddVehicleHook_HookJmpCode[6] = {0xff, 0x25, 0x33, 0x14, 0x42, 0x00};
// 0x001519a4
BYTE SetFarClip_HookJmpCode[9] = {0xff, 0x25, 0x61, 0x36, 0x53, 0x00, 0x90, 0x90, 0x90};
// 0x001519b0
BYTE CGameShutdown_HookJmpCode[7] = {0xff, 0x25, 0xf1, 0xc8, 0x53, 0x00, 0x90};
// 0x001519b8
BYTE PedDamage_HookJmpCode[6] = {0xff, 0x25, 0xbc, 0x5a, 0x4b, 0x00};
// 0x001519c0
BYTE VehicleAudio_HookJmpCode[10] = {0xff, 0x25, 0x74, 0x22, 0x50, 0x00, 0x90, 0x90, 0x90, 0x90};
// 0x001519cc
BYTE GenTaskAlloc_HookJmpCode[6] = {0xff, 0x25, 0x61, 0x38, 0x4c, 0x00};
// 0x001519d4
BYTE GetText_HookJmpCode[9] = {0xff, 0x25, 0x43, 0x00, 0x6a, 0x00, 0x90, 0x90, 0x90};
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
DWORD dwSayParam5 = 0;
// 0x0018e548
DWORD g_hookOnFootAbortPriority = 0;
// 0x0018e54c
DWORD g_hookAimOrientation = 0;
// 0x0018e550
DWORD TaskPtr = 0;
// 0x0018e554
DWORD g_unused18E554 = 0;
// 0x0018e558
DWORD g_unused18E558 = 0;
// 0x0018e55c
DWORD g_unused18E55C = 0;
// 0x0018e560
PED_TYPE* g_hookCollisionPed = 0;
// 0x0018e564
DWORD g_hookFirePosition = 0;
// 0x0018e568
WORD g_hookEventVehicleId = 0;
// 0x0018e56c
GameEntityCollisionShape g_hookCollisionSecond = {0};
// 0x0018e580
VEHICLE_TYPE* g_hookTrailerBackend = 0;
// 0x0018e584
DWORD* g_hookAnimationClump = 0;
// 0x0018e588
DWORD g_hookUseGunSavedValue = 0;
// 0x0018e58c
DWORD g_hookEventType = 0;
// 0x0018e590
PedBulletData g_hookBulletHitData = {0};
// 0x0018e5bc
DWORD dwShutDownTick = 0;
// 0x0018e5c0
int opt1 = 0;
// 0x0018e5c4
DWORD g_hookOpenDoorIndex = 0;
// 0x0018e5c8
WORD wSavedCameraMode2 = 0;
// 0x0018e5cc
const char* szGotText = 0;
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
VECTOR g_hookAimRayTarget = {0};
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
MATRIX4X4 g_hookBulletInverseMatrix = {0};
// 0x0018e868
CVehicle* g_hookExitVehicle = 0;
// 0x0018e86c
DWORD g_hookFireOrigin = 0;
// 0x0018e870
DWORD g_unused18E870 = 0;
// 0x0018e874
DWORD g_hookTargetVectorOriginY = 0;
// 0x0018e878
MATRIX4X4 g_hookAimOffsetMatrix = {0};
// 0x0018e8b8
DWORD g_hookSetClumpReturn = 0;
// 0x0018e8bc
DWORD g_unused18E8BC = 0;
// 0x0018e8c0
float g_hookPedHealth = 0;
// 0x0018e8c4
DWORD g_unused18E8C4 = 0;
// 0x0018e8c8
DWORD dwSayParam1 = 0;
// 0x0018e8cc
float g_hookVehicleLeanTarget = 0;
// 0x0018e8d0
VEHICLE_TYPE* _pVehicle = 0;
// 0x0018e8d4
DWORD g_hookFireTargetEntity = 0;
// 0x0018e8d8
DWORD g_unused18E8D8 = 0;
// 0x0018e8dc
DWORD g_unused18E8DC = 0;
// 0x0018e8e0
MATRIX4X4 g_hookSavedMatrix = {0};
// 0x0018e920
DWORD g_unused18E920 = 0;
// 0x0018e924
DWORD g_hookTargetVectorTarget = 0;
// 0x0018e928
DWORD dwSayParam6 = 0;
// 0x0018e92c
DWORD g_hookAimSpeed = 0;
// 0x0018e930
DWORD g_unused18E930 = 0;
// 0x0018e934
GTA_CONTROLSET* g_hookVehicleKeys = 0;
// 0x0018e938
BYTE g_hookVehicleStatus = 0;
// 0x0018e940
char s[256] = {0};
// 0x0018ea40
VECTOR g_hookAimRayOrigin = {0};
// 0x0018ea4c
char* vt = 0;
// 0x0018ea50
int opt4 = 0;
// 0x0018ea54
DWORD vtbl = 0;
// 0x0018ea58
BYTE byteSavedCameraMode = 0;
// 0x0018ea60
MATRIX4X4 g_hookBulletOrthoMatrix = {0};
// 0x0018eaa0
DWORD g_hookTargetVectorOriginX = 0;
// 0x0018eaa4
float fSayParam3 = 0;
// 0x0018eaa8
DWORD g_hookOpenDoorReturn = 0;
// 0x0018eaac
DWORD g_hookConvertBuffer = 0;
// 0x0018eab0
DWORD g_hookEnvMapMaterial = 0;
// 0x0018eab4
VECTOR g_hookSavedSpeed = {0};
// 0x0018eac0
GameEntityCollisionShape g_hookCollisionFirst = {0};
// 0x0018ead8
MATRIX4X4 g_hookMountedMatrix = {0};
// 0x0018eb18
CLocalPlayer* g_hookEventLocalPlayer = 0;
// 0x0018eb1c
DWORD g_hookAnimationHierarchy = 0;
// 0x0018eb20
float g_hookVehicleLean = 0;
// 0x0018eb24
VEHICLE_TYPE* _pHornVehicle = 0;
// 0x0018eb28
DWORD g_unused18EB28 = 0;
// 0x0018eb2c
DWORD g_hookRandomReturn = 0;
// 0x0018eb30
MATRIX4X4 g_hookExitMatrix = {0};
// 0x0018eb70
DWORD g_hookTargetVectorOriginZ = 0;
// 0x0018eb74
CAMERA_AIM* g_hookAimCameraAim = 0;
// 0x0018eb78
DWORD g_hookOpenDoorComponent = 0;
// 0x0018eb7c
VECTOR g_hookAdjustedShotPoint = {0};
// 0x0018eb88
DWORD* g_hookAnimationLocalClump = 0;
// 0x0018eb8c
DWORD g_hookEventHandler = 0;
// 0x0018eb90
PED_TYPE* g_hookAnimationPed = 0;
// 0x0018eb98
DWORD g_gamePreviewPed[488] = {0};
// 0x0018f338
DWORD g_hookAimSpeedWanted = 0;
// 0x0018f33c
DWORD dwSayParam4 = 0;
// 0x0018f340
DWORD dwSayParam2 = 0;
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
VEHICLE_TYPE* g_hookAimVehicle = 0;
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
DWORD dwFarClipHookAddr = 0;
// 0x0018f49c
DWORD dwFarClipReturnAddr = 0;
// 0x0018f4a0
BOOL bUsePassenger = FALSE;
// 0x0018f4a4
DWORD g_pedVehicleEntryFlag = 0;
// 0x0018f4a8
DWORD bIgnoreNextExit = 0;
// 0x0018f4ac
BYTE byteInternalPlayer = 0;
// 0x0018f4b0
PED_TYPE* _pPlayer = 0;
// 0x0018f4b4
BYTE byteCurPlayer = 0;
// 0x0018f4b8
DWORD dwRGBARadar = 0;
// 0x0018f4bc
DWORD dwStackFrame = 0;
// 0x0018f4c0
DWORD g_hookPedControlThis = 0;
// 0x0018f4c4
DWORD g_hookAnimationReturn = 0;
// 0x0018f4c8
DWORD iRadarColor1 = 0;
// 0x0018f4cc
DWORD dwSavedCheatFn = 0;
// 0x0018f4d0
DWORD bAllowVehicleCreation = 0;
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
DWORD _dwVehicleParams = 0;
// 0x0018f530
DWORD _dwAudioClass = 0;
// 0x0018f534
BYTE _byteSavedControlFlags = 0;
// 0x0018f538
GameDamageResponse* g_hookDamageResponse = 0;
// 0x0018f53c
PED_TYPE* g_hookDamagePed = 0;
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
ENTITY_TYPE* g_hookMaterialBackend = 0;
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
PED_TYPE* g_hookOpenDoorPed = 0;
// 0x0018f598
VEHICLE_TYPE* g_hookLightsBackend = 0;
// 0x0018f59c
CVehiclePool* g_hookLightsVehiclePool = 0;
// 0x0018f5a0
CVehicle* g_hookLightsVehicle = 0;
// 0x0018f5a4
DWORD g_hookSurfingIndex = 0;
// 0x0018f5a8
VECTOR g_hookPassengerCameraPosition = {0};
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
ENTITY_TYPE* g_hookRenderObject = 0;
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
ENTITY_TYPE* g_hookObjectBackend = 0;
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
ENTITY_TYPE* g_hookObjectDrawBackend = 0;
// 0x0018f61c
DWORD g_unused18F61C = 0;
// 0x0018f620
DWORD g_unused18F620 = 0;
// 0x0018f624
CPlayerPool* g_hookDamagePlayerPool = 0;
// 0x0018f628
ENTITY_TYPE* g_hookVehicleDamageAttacker = 0;
// 0x0018f62c
VEHICLE_TYPE* g_hookVehicleDamageReceiver = 0;
// 0x0018f630
DWORD g_hookVehicleDamageWord = 0;
// 0x0018f634
DWORD g_hookVehicleDamageBlocked = 0;
// 0x0018f638
DWORD g_hookVehicleDamageReturn = 0;
// 0x0018f63c
DWORD g_hookDamageEvent = 0;
// 0x0018f640
PED_TYPE* g_hookDamageEventPed = 0;
// 0x0018f644
ENTITY_TYPE* g_hookBulletHitEntity = 0;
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
VECTOR* g_hookAimingTarget = 0;
// 0x0018f660
DWORD g_hookAimingCamera = 0;
// 0x0018f664
CPlayerPed* g_pedFiringContext = 0;
// 0x0018f668
PedBulletData* g_pedFiringData = 0;
// 0x0018f66c
DWORD g_hookShotArguments[8] = {0};
// 0x0018f68c
BYTE g_hookCollisionResult = 0;
// 0x0018f690
VEHICLE_TYPE* g_hookContactThis = 0;
// 0x0018f694
VEHICLE_TYPE* g_hookContactOther = 0;
// 0x0018f698
DWORD g_hookContactReturn = 0;
// 0x0018f69c
VEHICLE_TYPE* g_hookSirenVehicle = 0;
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

extern DWORD gDisableAllFog;
extern DWORD dwFogEnabled;
extern DWORD dwSetStateParam;
extern DWORD dwSetStateOption;
extern DWORD dwSetStateCaller;
extern DWORD dwOrgRwSetState;
extern DWORD dwGameLoop;
// 0x0018f6b4
bool g_gameCustomStreamRead = 0;
// 0x0018f6b8
void* g_gameStreamBuffer = 0;
DWORD g_hookRequestModelReturn = 0;

// GTA CWeather::Update adapter. No native caller has been established.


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
    if (pGame && pGame->FindPlayerPed())
    {
        if (pGame->FindPlayerPed()->GetCameraMode() == 0x35)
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
    if (pNetGame && pNetGame->GetPlayerPool())
        pNetGame->GetPlayerPool()->ProcessPedAttachments();
    __asm popad
    __asm ret
}

// 0x000a23a0
__declspec(naked) void CCamera_Process_Hook()
{
    __asm pushad
    if (pGame)
        pGame->GetCamera()->SetBehindPlayer();
    __asm popad
    __asm mov eax, 0x52b730
    __asm jmp eax
}

// 0x000a23d0
void Idle_Hook()
{
    if (pGame)
        pGame->ProcessFrameLimiter();
    if (pNetGame)
    {
        if (pNetGame->GetObjectPool())
        {
            __try
            {
                pNetGame->GetObjectPool()->Process();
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
    if (pNetGame)
    {
        if (pNetGame->GetVehiclePool())
            pNetGame->GetVehiclePool()->ConstructLicensePlates();
    }
    if (pNetGame)
    {
        if (pNetGame->GetObjectPool())
            pNetGame->GetObjectPool()->ConstructMaterials();
    }
    if (pChatWindow)
        pChatWindow->RenderToSurface();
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
    if (pNetGame)
    {
        if (pNetGame->GetTextDrawPool())
            pNetGame->GetTextDrawPool()->PrepareModelPreviews();
    }
}

// 0x000a2530
void GameRunPedControlBackend()
{
    __try
    {
        // clang-format off
        __asm {
            mov ecx, _pPlayer
            mov edx, 0x60ea90
            call edx
        }
        // clang-format on
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "playerped"))
    {
        if (*pbyteCurrentPlayer && pNetGame)
        {
            g_hookFaultPlayerPool = pNetGame->m_pPools->m_pPlayerPool;
            if (g_hookFaultPlayerPool)
            {
                g_hookFaultPlayerId = g_hookFaultPlayerPool->FindRemotePlayerIDFromGtaPtr(_pPlayer);
                if (g_hookFaultPlayerId != 0xffff)
                {
                    g_hookFaultRemotePlayer = g_hookFaultPlayerPool->GetAt(g_hookFaultPlayerId);
                    if (g_hookFaultRemotePlayer)
                    {
                        g_hookFaultRemotePlayer->Remove();
                    }
                    if (pChatWindow)
                        pChatWindow->AddDebugMessage("Removed player %u due to error.", (unsigned)g_hookFaultPlayerId);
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
        mov _pPlayer,ecx
        pushad
    }
    // clang-format on
    g_hookCollisionPed = _pPlayer;
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(_pPlayer);
    if (_pPlayer && byteCurPlayer && !byteInternalPlayer)
    {
        GameStoreLocalPlayerKeys();
        GameSetRemotePlayerKeys(byteCurPlayer);
        byteSavedCameraMode = *pbyteCameraMode;
        *pbyteCameraMode = GameGetPlayerCameraMode(byteCurPlayer);
        wSavedCameraMode2 = *wCameraMode2;
        *wCameraMode2 = GameGetPlayerCameraMode(byteCurPlayer);
        if (*wCameraMode2 == 4)
            *wCameraMode2 = 0;
        GameStoreLocalPlayerCameraExtZoom();
        GameSetRemotePlayerCameraExtZoom(byteCurPlayer);
        GameStoreLocalPlayerAim();
        GameSetRemotePlayerAim(byteCurPlayer);
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(byteCurPlayer);
        *pbyteCurrentPlayer = byteCurPlayer;
        g_hookPedHealth = g_hookCollisionPed->fHealth;
        UnFuck((void*)0x5e92f4, 5);
        memset((void*)0x5e92f4, 0x90, 5);
        GameRunPedControlBackend();
        memcpy((void*)0x5e92f4, g_hookPedRemoteRestore, 5);
        GameSetLocalPlayerSkills();
        *pbyteCameraMode = byteSavedCameraMode;
        *wCameraMode2 = wSavedCameraMode2;
        GameSetLocalPlayerCameraExtZoom();
        *pbyteCurrentPlayer = 0;
        GameSetLocalPlayerKeys();
        GameSetLocalPlayerAim();
    }
    else
    {
        if (pNetGame && pNetGame->GetPlayerPool()->GetLocalPlayer()->IsActive())
        {
            CNetGameSettings* settings = pNetGame->m_pSettings;
            if (pGame->FindPlayerPed()->HasExceededWorldBoundries(settings->m_WorldBounds[0], settings->m_WorldBounds[1], settings->m_WorldBounds[2], settings->m_WorldBounds[3]) &&
                !pGame->GetActiveInterior() && !(g_hookCollisionPed->dwStateFlags & 0x100) && (g_hookCollisionPed->dwStateFlags & 3))
            {
                g_hookVehicleKeys = GameGetInternalKeys();
                g_hookVehicleKeys->current.square = 0xff;
                g_hookVehicleKeys->previous.square = 0;
            }
        }
        if (pGame->FindPlayerPed())
        {
            if (pGame->FindPlayerPed()->m_bCrouchDisabled)
            {
                g_hookVehicleKeys = GameGetInternalKeys();
                g_hookVehicleKeys->current.leftShock = 0;
                g_hookVehicleKeys->previous.leftShock = 0;
            }
            if (pGame->FindPlayerPed()->m_bJumpDisabled)
            {
                g_hookVehicleKeys = GameGetInternalKeys();
                g_hookVehicleKeys->current.square = 0;
                g_hookVehicleKeys->previous.square = 0;
            }
            if (pGame->FindPlayerPed()->m_bSprintDisabled)
            {
                g_hookVehicleKeys = GameGetInternalKeys();
                g_hookVehicleKeys->current.cross = 0;
                g_hookVehicleKeys->previous.cross = 0;
            }
        }
        memcpy((void*)0x6884c4, g_hookPedRestoreA, 6);
        memcpy((void*)0x688200, g_hookPedRestoreB, 6);
        // clang-format off
        __asm {
            mov ecx, _pPlayer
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
    __asm mov _pPlayer, ecx
    __asm pushad
    g_hookCollisionPed = _pPlayer;
    if (g_hookCollisionPed->dwPhysicalFlags & 0x40000 && g_hookCollisionPed->dwPhysicalFlags & 0x800000 && g_hookCollisionPed->dwPhysicalFlags & 0x200000)
    {
        g_hookCollisionPed->vecMoveSpeed.X = 0;
        g_hookCollisionPed->vecMoveSpeed.Y = 0;
    }
    if (g_hookCollisionPed->mat)
    {
        memcpy(&g_hookSavedMatrix, g_hookCollisionPed->mat, sizeof(g_hookSavedMatrix));
        g_hookSavedSpeed.X = g_hookCollisionPed->vecMoveSpeed.X;
        g_hookSavedSpeed.Y = g_hookCollisionPed->vecMoveSpeed.Y;
        g_hookSavedSpeed.Z = g_hookCollisionPed->vecMoveSpeed.Z;
    }
    __asm mov ecx, _pPlayer
    __asm mov edx, 0x5ddbf0
    __asm call edx
    if (g_hookCollisionPed->dwPhysicalFlags & 0x40000 && g_hookCollisionPed->dwPhysicalFlags & 0x800000 && g_hookCollisionPed->dwPhysicalFlags & 0x200000)
    {
        if (g_hookCollisionPed->mat)
        {
            g_hookCollisionPed->mat->pos.X = g_hookSavedMatrix.pos.X;
            g_hookCollisionPed->mat->pos.Y = g_hookSavedMatrix.pos.Y;
            g_hookCollisionPed->mat->pos.Z = g_hookSavedMatrix.pos.Z;
        }
        g_hookCollisionPed->vecMoveSpeed.X = 0;
        g_hookCollisionPed->vecMoveSpeed.Y = 0;
    }
    __asm popad
    __asm ret
}

// 0x000a2ab0
__declspec(naked) void CPed_GetWeaponSkill_Hook()
{
    __asm mov _pPlayer, ecx
    g_hookCollisionPed = _pPlayer;
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(_pPlayer);
    if (_pPlayer && byteCurPlayer && !byteInternalPlayer)
    {
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(byteCurPlayer);
        g_hookRestoreSkills = 1;
    }
    __asm {
        mov ecx, _pPlayer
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
        GameSetLocalPlayerSkills();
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
        mov _pPlayer, eax
    }
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(_pPlayer);
    if (_pPlayer && byteCurPlayer && !byteInternalPlayer)
    {
        GameStoreLocalPlayerKeys();
        GameSetRemotePlayerKeys(byteCurPlayer);
        byteSavedCameraMode = *pbyteCameraMode;
        *pbyteCameraMode = GameGetPlayerCameraMode(byteCurPlayer);
        wSavedCameraMode2 = *wCameraMode2;
        *wCameraMode2 = GameGetPlayerCameraMode(byteCurPlayer);
        if (*wCameraMode2 == 4)
            *wCameraMode2 = 0;
        GameStoreLocalPlayerCameraExtZoom();
        GameSetRemotePlayerCameraExtZoom(byteCurPlayer);
        GameStoreLocalPlayerAim();
        GameSetRemotePlayerAim(byteCurPlayer);
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(byteCurPlayer);
        *pbyteCurrentPlayer = byteCurPlayer;
        __asm {
            mov ecx, g_hookPedControlThis
            push _pPlayer
            mov eax, 0x624ed0
            call eax
        }
        *pbyteCameraMode = byteSavedCameraMode;
        *wCameraMode2 = wSavedCameraMode2;
        GameSetLocalPlayerSkills();
        GameSetLocalPlayerCameraExtZoom();
        *pbyteCurrentPlayer = 0;
        GameSetLocalPlayerAim();
        GameSetLocalPlayerKeys();
    }
    else
    {
        g_hookLocalPedControl = 1;
        __asm {
            mov ecx, g_hookPedControlThis
            push _pPlayer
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
        mov dword ptr [_pPlayer], eax
    }
    // clang-format on
    UnFuck((void*)0x858ef0, 4);
    g_hookUseGunSavedValue = *(DWORD*)0x858ef0;
    *(DWORD*)0x858ef0 = 0x40000000;
    // clang-format off
    __asm {
        mov ecx, dword ptr [g_hookPedControlThis]
        push dword ptr [_pPlayer]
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
        mov _pPlayer, eax
        mov eax, [esp+8]
        mov g_hookOnFootAbortPriority, eax
        mov eax, [esp+0xc]
        mov g_hookOnFootAbortEvent, eax
    }
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(_pPlayer);
    if (_pPlayer && byteCurPlayer && !byteInternalPlayer)
    {
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(byteCurPlayer);
        __asm {
            push g_hookOnFootAbortEvent
            push g_hookOnFootAbortPriority
            push _pPlayer
            mov ecx, g_hookOnFootTask
            mov edx, 0x6857e0
            call edx
        }
        GameSetLocalPlayerSkills();
    }
    else
    {
        __asm {
            push g_hookOnFootAbortEvent
            push g_hookOnFootAbortPriority
            push _pPlayer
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
        mov _pPlayer, eax
        mov g_hookOnFootTask, ecx
    }
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(_pPlayer);
    if (_pPlayer && byteCurPlayer && !byteInternalPlayer)
    {
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(byteCurPlayer);
        __asm {
            push _pPlayer
            mov ecx, g_hookOnFootTask
            mov edx, 0x688810
            call edx
        }
        GameSetLocalPlayerSkills();
    }
    else
    {
        __asm {
            push _pPlayer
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
        mov _pVehicle,ecx
        mov eax,[ecx]
        mov vtbl,eax
        pushad
    }
    // clang-format on
    if (vtbl == 0x871120)
        g_hookVehicleProcess = 0x6b1880;
    else if (vtbl == 0x8721a0)
        g_hookVehicleProcess = 0x6f1770;
    else if (vtbl == 0x871360)
        g_hookVehicleProcess = 0x6b9250;
    else if (vtbl == 0x871948)
        g_hookVehicleProcess = 0x6c9260;
    else if (vtbl == 0x871680)
        g_hookVehicleProcess = 0x6c7050;
    else if (vtbl == 0x871528)
        g_hookVehicleProcess = 0x6bfa30;
    else if (vtbl == 0x8717d8)
        g_hookVehicleProcess = 0x6c8250;
    else if (vtbl == 0x871ae8)
        g_hookVehicleProcess = 0x6cdcc0;
    else if (vtbl == 0x872370)
        g_hookVehicleProcess = 0x6f86a0;
    else if (vtbl == 0x871c28)
        g_hookVehicleProcess = 0x6ced20;

    byteInternalPlayer = *(BYTE*)0xb7cd74;

    if (_pVehicle->pDriver && !_pVehicle->pDriver->dwPedType && _pVehicle->pDriver != GamePool_FindPlayerPed() && !byteInternalPlayer)
    {
        // remote driver: run the vehicle with the driver's keys, camera and aim
        byteCurPlayer = FindPlayerNumFromPedPtr(_pVehicle->pDriver);
        GameStoreLocalPlayerKeys();
        GameSetRemotePlayerKeys(byteCurPlayer);
        byteSavedCameraMode = *pbyteCameraMode;
        *pbyteCameraMode = GameGetPlayerCameraMode(byteCurPlayer);
        wSavedCameraMode2 = *wCameraMode2;
        *wCameraMode2 = GameGetPlayerCameraMode(byteCurPlayer);
        if (*wCameraMode2 == 4)
            *wCameraMode2 = 0;
        GameStoreLocalPlayerAim();
        GameSetRemotePlayerAim(byteCurPlayer);
        if (!(_pVehicle->byteVehicleFlags[0] & 0x10))
        {
            if (vtbl == 0x871680)
                _pVehicle->nControlFlags |= 0x20;
            g_hookVehicleKeys = GameGetInternalKeys();
            g_hookVehicleKeys->current.square = 0;
            g_hookVehicleKeys->previous.square = 0;
            g_hookVehicleKeys->current.cross = 0;
            g_hookVehicleKeys->previous.cross = 0;
        }
        else
        {
            _pVehicle->nControlFlags &= 0xdf;
        }
        g_hookVehicleLean = _pVehicle->fBikeLean;
        g_hookVehicleLeanTarget = _pVehicle->fBikeLeanTarget;
        *pbyteCurrentPlayer = 0;
        _pVehicle->pDriver->dwPedType = 4;
        g_hookVehicleStatus = _pVehicle->nControlFlags;
        _pVehicle->nControlFlags = 0x1a;
        // clang-format off
        __asm {
            mov edx,_pVehicle
            lea ecx,[edx+0x138]
            mov edx,0x502280
            call edx
        }
        // clang-format on
        _pVehicle->nControlFlags = g_hookVehicleStatus;
        _pVehicle->pDriver->dwPedType = 0;
        *pbyteCurrentPlayer = byteCurPlayer;
        if (_pVehicle->mat)
        {
            memcpy(&g_hookSavedMatrix, _pVehicle->mat, sizeof(g_hookSavedMatrix));
            g_hookSavedSpeed.X = _pVehicle->vecMoveSpeed.X;
            g_hookSavedSpeed.Y = _pVehicle->vecMoveSpeed.Y;
            g_hookSavedSpeed.Z = _pVehicle->vecMoveSpeed.Z;
        }
        // clang-format off
        __asm {
            mov ecx,_pVehicle
            mov eax,g_hookVehicleProcess
            call eax
        }
        // clang-format on
        if (_pVehicle->mat && !GameIsVehicleInStreamingArea(_pVehicle) && !GameIsTrainVehicle(_pVehicle))
        {
            _pVehicle->mat->pos.Z = g_hookSavedMatrix.pos.Z;
            _pVehicle->vecMoveSpeed.Z = g_hookSavedSpeed.Z;
        }
        else if (_pVehicle->mat && (g_hookVehicleProcess == 0x6f1770 || g_hookVehicleProcess == 0x6c9260 || g_hookVehicleProcess == 0x6c7050))
        {
            _pVehicle->mat->pos.Z = g_hookSavedMatrix.pos.Z;
            _pVehicle->vecMoveSpeed.Z = g_hookSavedSpeed.Z;
        }
        if (g_hookVehicleProcess == 0x6bfa30 || g_hookVehicleProcess == 0x6b9250)
        {
            _pVehicle->fBikeLean = g_hookVehicleLean;
            _pVehicle->fBikeLeanTarget = g_hookVehicleLeanTarget;
            float* lean = &_pVehicle->fBikeLean;
            if (lean[1] > lean[0])
                lean[0] = (lean[1] - lean[0]) * 0.5f + lean[0];
            else if (lean[1] < lean[0])
                lean[0] = lean[0] - (lean[0] - lean[1]) * 0.5f;
        }
        *pbyteCurrentPlayer = 0;
        GameSetLocalPlayerKeys();
        *pbyteCameraMode = byteSavedCameraMode;
        *wCameraMode2 = wSavedCameraMode2;
        GameSetLocalPlayerAim();
        // clang-format off
        __asm {
            popad
            ret
        }
        // clang-format on
    }
    else if (_pVehicle->pDriver && !_pVehicle->pDriver->dwPedType &&
             _pVehicle->pDriver == GamePool_FindPlayerPed())
    {
        // local driver
        if (!(_pVehicle->byteVehicleFlags[0] & 0x10))
        {
            if (vtbl == 0x871680)
                _pVehicle->nControlFlags |= 0x20;
            g_hookRestoreKeys = 1;
            GameStoreLocalPlayerKeys();
            g_hookVehicleKeys = GameGetInternalKeys();
            g_hookVehicleKeys->current.square = 0;
            g_hookVehicleKeys->previous.square = 0;
            g_hookVehicleKeys->current.cross = 0;
            g_hookVehicleKeys->previous.cross = 0;
        }
        else
        {
            _pVehicle->nControlFlags &= 0xdf;
        }
        // clang-format off
        __asm {
            mov edx,_pVehicle
            lea ecx,[edx+0x138]
            mov edx,0x502280
            call edx
            mov ecx,_pVehicle
            mov eax,g_hookVehicleProcess
            call eax
        }
        // clang-format on
        if (g_hookRestoreKeys)
        {
            g_hookRestoreKeys = 0;
            GameSetLocalPlayerKeys();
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
        if (GameHasOccupiedLinkedVehicle(_pVehicle) || GameIsTrainVehicle(_pVehicle) || GameIsVehicleInStreamingArea(_pVehicle))
        {
            if (_pVehicle->mat)
            {
                memcpy(&g_hookSavedMatrix, _pVehicle->mat, sizeof(g_hookSavedMatrix));
                g_hookSavedSpeed.X = _pVehicle->vecMoveSpeed.X;
                g_hookSavedSpeed.Y = _pVehicle->vecMoveSpeed.Y;
                g_hookSavedSpeed.Z = _pVehicle->vecMoveSpeed.Z;
            }
            // clang-format off
            __asm {
                mov edx,_pVehicle
                lea ecx,[edx+0x138]
                mov edx,0x502280
                call edx
                mov ecx,_pVehicle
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
        mov _dwAudioClass, ecx
        mov edx, [esp+4]
        mov _dwVehicleParams, edx
        mov eax, [edx+0x10]
        mov _pHornVehicle, eax
    }
    _byteSavedControlFlags = _pHornVehicle->nControlFlags;
    if (_pHornVehicle->pDriver && _pHornVehicle->pDriver->dwStateFlags & 0x100)
        _pHornVehicle->nControlFlags = 2;
    else
        _pHornVehicle->nControlFlags = 0x22;
    __asm {
        push _dwVehicleParams
        mov ecx, _dwAudioClass
        mov edx, 0x5002c0
        call edx
    }
    _pHornVehicle->nControlFlags = _byteSavedControlFlags;
    __asm ret 4
}
// 0x000a3430
BOOL NotifyEnterVehicle()
{
    if (pNetGame)
    {
        g_hookEventVehiclePool = pNetGame->GetVehiclePool();
        CPlayerPool* players = pNetGame->GetPlayerPool();
        g_hookEventLocalPlayer = players->GetLocalPlayer();
        g_hookEventVehicleId = g_hookEventVehiclePool->FindIDFromGtaPtr(_pVehicle);
        if (g_hookEventVehicleId == 0xffff)
            return FALSE;
        if (!g_hookEventVehiclePool->GetSlotState(g_hookEventVehicleId))
            return FALSE;
        CVehicle* vehicle = g_hookEventVehiclePool->GetAt(g_hookEventVehicleId);
        g_hookEnterVehicle = vehicle;
        if (vehicle->m_bIsLocked || vehicle->m_pVehicle->nModelIndex == 0x23a)
            return FALSE;
        if (g_hookEventLocalPlayer && g_hookEventLocalPlayer->GetPlayerPed() && g_hookEventLocalPlayer->GetPlayerPed()->IsCuffed())
            return FALSE;
        if (g_hookEventLocalPlayer && g_hookEventLocalPlayer->GetPlayerPed() && g_hookEventLocalPlayer->GetPlayerPed()->IsCarrying())
            return FALSE;
        PED_TYPE* driver = g_hookEnterVehicle->m_pVehicle->pDriver;
        if (driver)
        {
            if (driver->dwPedType)
                return FALSE;
            WORD player = players->FindRemotePlayerIDFromGtaPtr(driver);
            if (players->GetSlotState(player) && players->GetPlayerInfoFlag(player))
                return FALSE;
        }
        // Native deliberately has no local-player null guard on this final path.
        if (g_hookEventLocalPlayer->GetPlayerPed() && g_hookEventLocalPlayer->GetPlayerPed()->GetCurrentWeapon() == 46)
            g_hookEventLocalPlayer->GetPlayerPed()->SetArmedWeapon(0, 0);
        g_hookEventLocalPlayer->SendEnterVehicleNotification(g_hookEventVehicleId, FALSE);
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
        mov _pVehicle, eax
        pushad
    }
    if ((g_hookAnimationReturn == 0x570a20 || g_hookAnimationReturn == 0x570a99) && !NotifyEnterVehicle())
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
        mov TaskPtr,ecx
        mov eax,[ebp]
        mov g_hookAnimationReturn,eax
        mov eax,[ebp+4]
        mov _pVehicle,eax
    }
    // clang-format on
    g_hookExitTaskArgument = 0xffffffff;
    if (!bIgnoreNextExit && (g_hookAnimationReturn == 0x5704a1 || g_hookAnimationReturn == 0x5703fc))
    {
        if (pNetGame && GamePool_FindPlayerPed()->pVehicle == _pVehicle)
        {
            g_hookEventVehiclePool = pNetGame->GetVehiclePool();
            g_hookEventVehicleId = g_hookEventVehiclePool->FindIDFromGtaPtr(GamePool_FindPlayerPed()->pVehicle);
            if (g_hookEventVehicleId != 0xffff)
            {
                g_hookExitVehicle = g_hookEventVehiclePool->GetAt(g_hookEventVehicleId);
                g_hookEventLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();
                if (g_hookExitVehicle && g_hookEventLocalPlayer)
                {
                    if (g_hookExitVehicle->IsATrainPart())
                    {
                        g_hookExitTaskArgument = 1;
                        g_hookExitVehicle->GetMatrix(&g_hookExitMatrix);
                        g_hookEventLocalPlayer->GetPlayerPed()->RemoveFromVehicleAndPutAt(g_hookExitMatrix.pos.X + 2.5f, g_hookExitMatrix.pos.Y + 2.5f, g_hookExitMatrix.pos.Z);
                    }
                    else
                    {
                        g_hookEventLocalPlayer->SendExitVehicleNotification(g_hookEventVehicleId);
                    }
                }
            }
        }
    }
    else
    {
        bIgnoreNextExit = 0;
    }
    // clang-format off
    __asm {
        push g_hookExitTaskArgument
        push 0x841618
        mov ecx,TaskPtr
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
    if (!bAllowVehicleCreation)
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
    __asm mov iRadarColor1, eax
    TranslateColorCodeToRGBA(iRadarColor1);
    __asm ret
}

// 0x000a37c0
__declspec(naked) void CCheat_AddToCheatString_Hook()
{
    // clang-format off
    __asm { mov dwSavedCheatFn,eax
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
        fld dword ptr [fFarClip]
        push esi
        mov esi, dword ptr [esp + 8]
        mov edx, dword ptr [dwFarClipReturnAddr]
        jmp edx
    }
    // clang-format on
}

// Native does not return. Preserve its unsigned deadline comparison/wrap behavior.
// 0x000a3800
__declspec(naked) void CGame_Shutdown_Hook()
{
    dwShutDownTick = GetTickCount() + 2000;
    QuitGame();
    while (GetTickCount() < dwShutDownTick)
        Sleep(100);
    ExitProcess(0);
}
// 0x000a3840
WORD GameResolveDamagePlayer(void* entity)
{
    if (!entity)
        return 0xffff;
    CPlayerPool* players = pNetGame->GetPlayerPool();
    WORD result = players->FindRemotePlayerIDFromGtaPtr(entity);
    if (result == 0xffff)
    {
        CVehiclePool* vehicles = pNetGame->GetVehiclePool();
        WORD vehicle = vehicles->FindIDFromGtaPtr(entity);
        if (vehicle != 0xffff)
        {
            int last = players->GetLargestId();
            for (int player = 0; player <= last; player++)
            {
                if (players->GetSlotState((WORD)player))
                {
                    CRemotePlayer* remote = players->GetAt((WORD)player);
                    if (remote->m_VehicleID == vehicle)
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
    CActorPool* actors = pNetGame->GetActorPool();
    return actors->FindIDFromGtaPtr(entity);
}

// 0x000a3910
#pragma inline_depth(0)
BOOL __stdcall GameNotifyPedDamage(GameDamageResponse* damage, PED_TYPE* ped)
{
    PED_TYPE* local = GamePool_FindPlayerPed();
    BYTE taken = 0;
    if (!pNetGame)
        return FALSE;
    if (damage->entity != local && ped && ped->vtable == 0x86c0a8)
        return TRUE;
    if (ped != local && damage->entity != local)
        return FALSE;
    if (ped == local)
        taken = 1;
    CPlayerPool* players = pNetGame->m_pPools->m_pPlayerPool;
    WORD player;
    if (taken)
    {
        CEntity* surfing = players->m_pLocalPlayer->m_pSurfingEntity;
        if (surfing)
        {
            if (surfing->m_pEntity == damage->entity || damage->weapon == 54)
                return TRUE;
        }
        player = GameResolveDamagePlayer(damage->entity);
        players->m_pLocalPlayer->SendTakeDamage(player, damage->damage, damage->weapon, damage->bodyPart);
    }
    else
    {
        player = GameResolveDamagePlayer(ped);
        if (player != 0xffff)
        {
            players->m_pLocalPlayer->SendGiveDamage(player, damage->damage, damage->weapon, damage->bodyPart);
            if (players->GetAt(player)->m_bIsNPC)
                return TRUE;
        }
        else
        {
            WORD actor = GameResolveDamageActor(ped);
            if (actor != 0xffff)
            {
                players->m_pLocalPlayer->SendActorDamage(actor, damage->damage, damage->weapon, damage->bodyPart);
                return TRUE;
            }
        }
    }
    if (pNetGame->m_pSettings->unknown22)
    {
        BYTE team = players->m_pLocalPlayer->m_byteTeam;
        if (team != 0xff && player != 0xffff)
        {
            if (pNetGame->m_pPools->m_pPlayerPool->GetAt(player)->m_byteTeam == team)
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
    __asm mov _pPlayer, ebx
    __asm pushad
    if (_pPlayer == GamePool_FindPlayerPed())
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
    SetupD3DFog(0);
    __asm {
        popad
        mov edx, 0x5e7680
        call edx
        pushad
    }
    if (dwFogEnabled)
        SetupD3DFog(1);
    else
        SetupD3DFog(0);
    __asm popad
    __asm ret
}

// 0x000a3bc0
__declspec(naked) void CPed_Say_Hook()
{
    __asm {
        mov eax, [esp+4]
        mov dwSayParam1, eax
        mov eax, [esp+8]
        mov dwSayParam2, eax
        mov eax, [esp+0xc]
        mov fSayParam3, eax
        mov eax, [esp+0x10]
        mov dwSayParam4, eax
        mov eax, [esp+0x14]
        mov dwSayParam5, eax
        mov eax, [esp+0x18]
        mov dwSayParam6, eax
        pushad
    }
    if (dwSayParam1 != 45 && pChatWindow)
        pChatWindow->AddDebugMessage("CPed::Say(%u,%u,%f,%u,%u,%u)", dwSayParam1, dwSayParam2, fSayParam3, dwSayParam4,
                                 dwSayParam5, dwSayParam6);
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
    if (pNetGame && pNetGame->GetGangZonePool())
        pNetGame->GetGangZonePool()->Draw();
    __asm popad
    __asm ret
}

// Raw installed GTA ABI; void() is an address declaration only.
// 0x000a3c80
__declspec(naked) void PlayerWalk_Hook()
{
    __asm pushad
    if (pNetGame && pNetGame->m_pSettings->m_bUseCJWalk)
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
    if (pNetGame && pNetGame->GetPickupPool())
        pNetGame->GetPickupPool()->PickedUp((g_hookPickupBackend - 0x9788c0) / 32);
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
    szGotText = 0;
    if (pNetGame && ((char*)g_hookPedControlThis)[0] == 'S' && ((char*)g_hookPedControlThis)[1] == 'A' && ((char*)g_hookPedControlThis)[2] == 'M' &&
        ((char*)g_hookPedControlThis)[3] == 'P' && pNetGame->GetMenuPool())
        szGotText = pNetGame->GetMenuPool()->GetTextPointer((char*)g_hookPedControlThis + 4);
    __asm popad
    if (szGotText)
    {
        __asm {
            mov eax, szGotText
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
    g_hookAnimationPed = GamePool_FindPlayerPed();
    if (g_hookAnimationPed)
        g_hookAnimationLocalClump = g_hookAnimationPed->pdwRenderWare;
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
    g_hookAnimationPed = GamePool_FindPlayerPed();
    if (g_hookAnimationPed)
        g_hookAnimationLocalClump = g_hookAnimationPed->pdwRenderWare;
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
    g_hookAnimationPed = GamePool_FindPlayerPed();
    if (g_hookAnimationPed)
        g_hookAnimationLocalClump = g_hookAnimationPed->pdwRenderWare;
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
    if (iGtaVersion == 1)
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
    if (iGtaVersion == 1)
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
        if (iGtaVersion == 1)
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
        g_clientCrashLastRenderedObject = g_hookMaterialBackend->nModelIndex;
    g_hookObjectDrawWrapper = 0;
    if (pNetGame && g_hookMaterialBackend && g_hookMaterialBackend->dwProcessingFlags & 0x80000000)
    {
        g_hookObjectDrawWrapper = pNetGame->GetObjectPool()->GetFromGtaPtr(g_hookMaterialBackend);
        if (g_hookObjectDrawWrapper)
        {
            g_hookObjectDrawWrapper->BeforeMaterialRender();
        }
        else
        {
            g_hookMaterialPlayerPool = pNetGame->GetPlayerPool();
            if (g_hookMaterialPlayerPool)
            {
                g_hookObjectDrawWrapper = g_hookMaterialPlayerPool->FindAccessory(g_hookMaterialBackend);
                if (g_hookObjectDrawWrapper)
                    g_hookObjectDrawWrapper->BeforeMaterialRender();
            }
        }
    }
    if (g_debugScriptObjects && g_hookMaterialBackend && g_hookMaterialBackend->dwProcessingFlags & 0x80000000)
    {
        g_hookObjectDrawWrapper = g_debugScriptObjects->GetFromGtaPtr(g_hookMaterialBackend);
        if (g_hookObjectDrawWrapper)
            g_hookObjectDrawWrapper->BeforeMaterialRender();
    }
    __asm {
        popad
        mov eax, 0x59f180
        call eax
        pushad
    }
    if (pNetGame && g_hookObjectDrawWrapper)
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
    if (g_hookOpenDoorPed == GamePool_FindPlayerPed() && pNetGame && pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed()->IsCuffed())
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
    if (pNetGame)
    {
        g_hookLightsVehiclePool = pNetGame->GetVehiclePool();
        g_hookLightsVehicleId = g_hookLightsVehiclePool->FindIDFromGtaPtr(g_hookLightsBackend);
        if (g_hookLightsVehicleId != 0xffff)
        {
            g_hookLightsVehicle = g_hookLightsVehiclePool->GetAt(g_hookLightsVehicleId);
            if (g_hookLightsVehicle)
            {
                if (g_hookLightsVehicle->GetLightsState())
                    g_hookLightsBackend->byteVehicleFlags[0] |= 0x40;
                else
                    g_hookLightsBackend->byteVehicleFlags[0] &= 0xbf;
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
    pGame->FindPlayerPed()->GetAimOffsetMatrix(&g_hookAimOffsetMatrix);
    if (pGame->FindPlayerPed()->IsInVehicle())
    {
        g_hookAimVehicle = pGame->FindPlayerPed()->GetGtaVehicle();
        if (g_hookAimVehicle)
        {
            memcpy(&g_hookMountedMatrix, g_hookAimVehicle->mat, sizeof(MATRIX4X4));
            GameRotateRwMatrixOnAxis(&g_hookMountedMatrix, 2, 90.0f);
            GameRotateRwMatrixOnAxis(&g_hookMountedMatrix, 0, 90.0f);
            g_hookAimCameraAim = GameGetInternalAim();
            g_hookAimCameraAim->front.x = g_hookMountedMatrix.right.X;
            g_hookAimCameraAim->front.y = g_hookMountedMatrix.right.Y;
            g_hookAimCameraAim->front.z = g_hookMountedMatrix.right.Z;
            g_hookAimCameraAim->up.x = g_hookMountedMatrix.up.X;
            g_hookAimCameraAim->up.y = g_hookMountedMatrix.up.Y;
            g_hookAimCameraAim->up.z = g_hookMountedMatrix.up.Z;
        }
    }
    g_hookAimCam->source.X = g_hookAimOffsetMatrix.pos.X;
    g_hookAimCam->source.Y = g_hookAimOffsetMatrix.pos.Y;
    g_hookAimCam->source.Z = g_hookAimOffsetMatrix.pos.Z;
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
    if (pNetGame && pNetGame->GetPlayerPool())
        pNetGame->GetPlayerPool()->GetLocalPlayer()->ApplySurfingPhysics();
    if (pNetGame && pNetGame->GetPlayerPool()) {
        for (g_hookSurfingIndex = 0; g_hookSurfingIndex != 1004; g_hookSurfingIndex++) {
            if (pNetGame->GetPlayerPool()->GetSlotState((WORD)g_hookSurfingIndex)) {
                g_hookSurfingRemote = pNetGame->GetPlayerPool()->GetAt((WORD)g_hookSurfingIndex);
                if (g_hookSurfingRemote && g_hookSurfingRemote->m_pPlayerPed && g_hookSurfingRemote->m_byteState)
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
    if (pGame && pGame->FindPlayerPed() && pGame->FindPlayerPed()->IsInVehicle() && pGame->FindPlayerPed()->IsAPassenger())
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
    if (g_hookMarker && GameShouldSuppressMarker(g_hookMarker->model, g_hookMarker->position.X, g_hookMarker->position.Y, g_hookMarker->position.Z))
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
    if (g_hookRenderObject->nModelIndex == 3586 || g_hookRenderObject->nModelIndex == 3743 || g_hookRenderObject->nModelIndex == 8980 ||
        g_hookRenderObject->nModelIndex == 8979)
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
    if (pNetGame && !g_vehicleDetachingTrailer && g_hookTrailerBackend && g_hookTrailerBackend->fHealth > 0.0f)
    {
        g_hookTrailerPool = pNetGame->GetVehiclePool();
        g_hookTrailerId = g_hookTrailerPool->FindIDFromGtaPtr(g_hookTrailerBackend->pTractor);
        if (g_hookTrailerId != 0xffff)
        {
            g_hookTrailerVehicle = g_hookTrailerPool->GetAt(g_hookTrailerId);
            if (g_hookTrailerVehicle && !g_hookTrailerVehicle->IsDriverLocalPlayer() && g_hookTrailerVehicle->m_pTrailer)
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
    if (pGame && pGame->FindPlayerPed())
        pGame->FindPlayerPed()->GetCameraAimRay(&g_hookAimRayOrigin, &g_hookAimRayTarget);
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
    if (pGame && pGame->FindPlayerPed())
        pGame->FindPlayerPed()->GetCameraAimRay(&g_hookAimRayOrigin, &g_hookAimRayTarget);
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
    if (pGame)
        pGame->ProcessFrameLimiter();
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
    if (pNetGame && pNetGame->GetObjectPool())
    {
        g_hookObjectRotationWrapper = pNetGame->GetObjectPool()->GetFromGtaPtr(g_hookObjectBackend);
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
    if (pGame->IsMenuActive())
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
    if (pNetGame)
    {
        g_hookObjectDrawPool = pNetGame->GetObjectPool();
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
    if (pNetGame)
    {
        g_hookObjectDrawPool = pNetGame->GetObjectPool();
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
    if (pNetGame && g_hookObjectDrawBackend && g_hookObjectDrawBackend->vtable == 0x866f60 && (g_hookObjectDrawBackend->dwProcessingFlags & 0x80000000))
    {
        g_hookObjectDrawWrapper = pNetGame->GetObjectPool()->GetFromGtaPtr(g_hookObjectDrawBackend);
        if (g_hookObjectDrawWrapper && (g_hookObjectDrawWrapper->m_bHasMaterials || g_hookObjectDrawWrapper->m_fStreamingDistance > 300.0f || g_hookObjectDrawWrapper->m_byteTimeVisibilityEnabled))
        {
            __asm popad
            __asm pop esi
            __asm ret
        }
    }
    if (g_debugScriptObjects && g_hookObjectDrawBackend && g_hookObjectDrawBackend->vtable == 0x866f60 && (g_hookObjectDrawBackend->dwProcessingFlags & 0x80000000))
    {
        g_hookObjectDrawWrapper = g_debugScriptObjects->GetFromGtaPtr(g_hookObjectDrawBackend);
        if (g_hookObjectDrawWrapper && (g_hookObjectDrawWrapper->m_bHasMaterials || g_hookObjectDrawWrapper->m_fStreamingDistance > 300.0f))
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
BOOL GameShouldBlockVehicleDamage(VEHICLE_TYPE* vehicle, ENTITY_TYPE* attacker, DWORD unused)
{
    if (pNetGame && pGame && pGame->FindPlayerPed() && pGame->FindPlayerPed()->IsInVehicle() && !pGame->FindPlayerPed()->IsAPassenger() &&
        pGame->FindPlayerPed()->GetGtaVehicle() == vehicle)
    {
        g_hookDamagePlayerId = GameResolveDamagePlayer(attacker);
        if (g_hookDamagePlayerId != 0xffff)
        {
            g_hookDamagePlayerPool = pNetGame->GetPlayerPool();
            if (g_hookDamagePlayerPool)
            {
                if (pNetGame->m_pSettings->unknown22)
                {
                    BYTE team = g_hookDamagePlayerPool->m_pLocalPlayer->m_byteTeam;
                    if (team == 0xff)
                        return FALSE;
                    if (pNetGame->GetPlayerPool()->GetAt(g_hookDamagePlayerId)->m_byteTeam == team)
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
    if (iGtaVersion == 1) {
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
    if (pNetGame && g_hookDamageEventPed == GamePool_FindPlayerPed() && *pbyteCurrentPlayer)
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
void __stdcall GameRecordBulletHit(const VECTOR* origin, const VECTOR* target, const VECTOR* collision, void** entity)
{
    (void)target;
    memset(&g_hookBulletHitData, 0, sizeof(g_hookBulletHitData));
    memcpy(&g_hookBulletHitData.origin, origin, 12);
    g_hookBulletHitData.target.X = collision->X;
    g_hookBulletHitData.target.Y = collision->Y;
    g_hookBulletHitData.target.Z = collision->Z;
    if (entity)
    {
        g_hookBulletHitEntity = (ENTITY_TYPE*)*entity;
        if (g_hookBulletHitEntity && g_hookBulletHitEntity->mat)
        {
            if (!g_netStatsShotCompMode)
            {
                memset(&g_hookBulletInverseMatrix, 0, sizeof(g_hookBulletInverseMatrix));
                memset(&g_hookBulletOrthoMatrix, 0, sizeof(g_hookBulletOrthoMatrix));
                GameOrthoNormalizeRwMatrix(&g_hookBulletOrthoMatrix, g_hookBulletHitEntity->mat);
                GameInvertRwMatrix(&g_hookBulletInverseMatrix, &g_hookBulletOrthoMatrix);
                GameTransformPoint(&g_hookBulletHitData.offset, &g_hookBulletInverseMatrix, collision);
            }
            else
            {
                g_hookBulletHitData.offset.X = collision->X - g_hookBulletHitEntity->mat->pos.X;
                g_hookBulletHitData.offset.Y = collision->Y - g_hookBulletHitEntity->mat->pos.Y;
                g_hookBulletHitData.offset.Z = collision->Z - g_hookBulletHitEntity->mat->pos.Z;
            }
            g_hookBulletHitData.entity = g_hookBulletHitEntity;
        }
    }
    pGame->FindPlayerPed()->SetBulletData(&g_hookBulletHitData);
}

// 0x000a5290
__declspec(naked) void CPlayerPed_FindWeaponLockOnTarget_Hook()
{
    __asm mov g_hookLockOnPed, ecx
    __asm pushad
    if (pGame && pGame->UsingGamepad())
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
    if (pNetGame && pChatWindow)
        pChatWindow->AddDebugMessage("Joypad: %d LocalContext: %u UpdateCameraAim: %f %f %f", pGame->UsingGamepad(), g_hookLocalPedControl, g_hookAimingTarget->X,
                                 g_hookAimingTarget->Y, g_hookAimingTarget->Z);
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
DWORD GameProcessShotLineOfSight(const VECTOR* origin, VECTOR* target, void* collision, void** entity, DWORD buildings, DWORD vehicles, DWORD peds, DWORD objects, DWORD dummies,
                                 DWORD seeThrough, DWORD cameraIgnore, DWORD shootThrough)
{
    if (g_netStatsShotCompMode != 2 && g_pedFiringContext && g_pedFiringContext != pGame->FindPlayerPed())
    {
        if (g_pedFiringData && g_pedFiringData->entity && g_pedFiringData->entity->vtable != 0x863c40 && g_pedFiringData->entity->mat)
        {
            if (!g_netStatsShotCompMode)
            {
                GameTransformPoint(&g_hookAdjustedShotPoint, g_pedFiringData->entity->mat, &g_pedFiringData->offset);
            }
            else
            {
                g_hookAdjustedShotPoint.X = g_pedFiringData->entity->mat->pos.X + g_pedFiringData->offset.X;
                g_hookAdjustedShotPoint.Y = g_pedFiringData->entity->mat->pos.Y + g_pedFiringData->offset.Y;
                g_hookAdjustedShotPoint.Z = g_pedFiringData->entity->mat->pos.Z + g_pedFiringData->offset.Z;
            }
            target->X = g_hookAdjustedShotPoint.X - origin->X + g_hookAdjustedShotPoint.X;
            target->Y = g_hookAdjustedShotPoint.Y - origin->Y + g_hookAdjustedShotPoint.Y;
            target->Z = g_hookAdjustedShotPoint.Z - origin->Z + g_hookAdjustedShotPoint.Z;
        }
    }
    g_hookShotLineResult = ProcessLineOfSight(origin, target, collision, entity, buildings, vehicles, peds, objects, dummies, seeThrough, cameraIgnore, shootThrough);
    if (g_netStatsShotCompMode != 2 && g_pedFiringContext && g_pedFiringContext != pGame->FindPlayerPed() && g_pedFiringData && !g_pedFiringData->entity)
    {
        if (*entity == GamePool_FindPlayerPed() || (GamePool_FindPlayerPed()->dwStateFlags & 0x100 && *entity == GamePool_FindPlayerPed()->pVehicle))
        {
            *entity = 0;
            ((VECTOR*)collision)->X = 0.0f;
            ((VECTOR*)collision)->Y = 0.0f;
            ((VECTOR*)collision)->Z = 0.0f;
            return 0;
        }
    }
    if (g_pedFiringContext && g_pedFiringContext == pGame->FindPlayerPed())
        GameRecordBulletHit(origin, target, (VECTOR*)collision, entity);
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
    if (g_hookShotArguments[0] != (DWORD)GamePool_FindPlayerPed())
    {
        __asm popad
        __asm ret 0x20
    }
    if (pNetGame && pNetGame->GetPlayerPool())
        pNetGame->GetPlayerPool()->ForceCollision();
    if (pGame && pGame->FindPlayerPed())
        pGame->FindPlayerPed()->FireWeapon();
    if (pNetGame && pNetGame->GetPlayerPool())
        pNetGame->GetPlayerPool()->RestoreCollision();
    __asm popad
    __asm ret 0x20
}

// 0x000a5600
__declspec(naked) void CWeapon_FireSniperCall_Hook()
{
    __asm mov eax, [esp+4]
    __asm mov g_hookShotArguments, eax
    __asm pushad
    if (g_hookShotArguments[0] != (DWORD)GamePool_FindPlayerPed())
    {
        __asm popad
        __asm ret 0xc
    }
    if (pGame && pGame->FindPlayerPed())
        pGame->FindPlayerPed()->FireWeapon();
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
    if (second->position.X > 3000.0f || second->position.X < -3000.0f || second->position.Y > 3000.0f || second->position.Y < -3000.0f)
    {
        if (pNetGame && !g_hookCollisionResult && pNetGame->GetObjectPool()->TestCollisionShapes(&g_hookCollisionFirst, &g_hookCollisionSecond))
            g_hookCollisionResult = 1;
        if (g_debugScriptObjects && !g_hookCollisionResult && g_debugScriptObjects->TestCollisionShapes(&g_hookCollisionFirst, &g_hookCollisionSecond))
            g_hookCollisionResult = 1;
        if (pNetGame && !pNetGame->m_byteDisableVehicleCollisions && !g_hookCollisionResult &&
            pNetGame->GetVehiclePool()->TestCollisionShapes(&g_hookCollisionFirst, &g_hookCollisionSecond))
            g_hookCollisionResult = 1;
    }
    return g_hookCollisionResult;
}

// 0x000a5820
__declspec(naked) void CheckCameraCollisionVehicles_Hook()
{
    __asm pushad
    if (pNetGame && pNetGame->m_byteDisableVehicleCollisions)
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
    if (pNetGame && pNetGame->m_byteDisableVehicleCollisions && g_hookContactThis && g_hookContactOther &&
        g_hookContactOther->nModelIndex >= 400 && g_hookContactOther->nModelIndex <= 611 && g_hookContactThis->pDriver &&
        g_hookContactOther->pDriver)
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
    if (pNetGame && pNetGame->m_byteDisableVehicleCollisions && g_hookContactThis && g_hookContactOther &&
        g_hookContactOther->nModelIndex >= 400 && g_hookContactOther->nModelIndex <= 611 && g_hookContactThis->pDriver &&
        g_hookContactOther->pDriver)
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
    if (pNetGame && pNetGame->m_byteDisableVehicleCollisions && g_hookContactThis && g_hookContactOther &&
        g_hookContactOther->nModelIndex >= 400 && g_hookContactOther->nModelIndex <= 611 && g_hookContactThis->pDriver &&
        g_hookContactOther->pDriver)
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
    if (pNetGame && pNetGame->m_byteDisableVehicleCollisions && g_hookContactThis && g_hookContactOther &&
        g_hookContactOther->nModelIndex >= 400 && g_hookContactOther->nModelIndex <= 611 && g_hookContactThis->pDriver &&
        g_hookContactOther->pDriver)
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
        if (pNetGame && pNetGame->GetVehiclePool())
        {
            g_hookSirenVehicleId = pNetGame->GetVehiclePool()->FindIDFromGtaPtr(g_hookSirenVehicle);
            if (g_hookSirenVehicleId != 0xffff && pNetGame->GetVehiclePool()->GetAt(g_hookSirenVehicleId)->HasSiren())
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
    if (pGame && (*(BYTE**)pGame)[4])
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
        if (pGame)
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
void InstallHook(DWORD address, DWORD function, DWORD storage, const BYTE* jumpCode, int size)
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
    *(DWORD*)0x0053eb13 = dwGameLoop - 0x53eb17;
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
    InstallHook(0x4d3aa0, (DWORD)CAnimManager_AddAnimation_Hook, 0x4d3934, g_addAnimationHookJump, 10);
    InstallHook(0x4d4610, (DWORD)CAnimManager_BlendAnimation_Hook, 0x4d4609, g_blendAnimationHookJump, 7);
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
    InstallHook(0x6402f0, (DWORD)TaskEnterVehicleDriver_Hook, 0x6919bb, TaskEnterVehicleDriver_HookJmpCode, 7);
    InstallHook(0x63b8c0, (DWORD)TaskExitVehicle_Hook, 0x63b8ba, TaskExitVehicle_HookJmpCode, 7);
    InstallHook(0x438576, (DWORD)CCheat_AddToCheatString_Hook, 0x4385aa, CheatProcessHook_JmpCode, 7);
    InstallHook(0x584770, (DWORD)CRadar_GetRadarTraceColour_Hook, 0x584a79, RadarTranslateColor_HookJmpCode, 7);
    InstallHook(0x53c900, (DWORD)CGame_Shutdown_Hook, 0x53c8f1, CGameShutdown_HookJmpCode, 7);
    InstallHook(0x4b5ac0, (DWORD)PedDamage_Hook, 0x4b5abc, PedDamage_HookJmpCode, 6);
    InstallCallHook(0x4d41c0, (DWORD)CAnimManager_UncompressAnimation_Hook, 0xe9);
    InstallCallHook(0x4e7427, (DWORD)AddPoliceAudioEvent_Hook);
    InstallHook(0x738f3a, (DWORD)CProjectileInfo_Update_Hook, 0x738b1b, g_projectileUpdateHookJump, 6);
    InstallHook(0x738877, (DWORD)RemoveDetonatorProjectiles_Hook, 0x73885b, g_detonatorHookJump, 6);
    InstallHook(0x6a0050, (DWORD)CText_Get_Hook, 0x6a0043, GetText_HookJmpCode, 9);
    InstallCallHook(0x6fded6, (DWORD)PlateRasterCreate_Hook);
    if (iGtaVersion == 1)
    {
        InstallHook(0x7fb020, (DWORD)RwRasterDestroy_Hook, 0x59c721, g_rasterDestroyHookJump, 6);
        g_gameRasterDestroyReturn = 0x7fb026;
    }
    else
    {
        InstallHook(0x7fb060, (DWORD)RwRasterDestroy_Hook, 0x59c721, g_rasterDestroyHookJump, 6);
        g_gameRasterDestroyReturn = 0x7fb066;
    }
    InstallCallHook(0x6d0e7e, (DWORD)CVehicle_Render_Hook);
    GameWriteProtectedDword(0x866fa8, (DWORD)CObject_Render_Hook);
    InstallCallHook(0x586c0a, (DWORD)FindPlayerSpeed_Hook);
    InstallHook(0x538090, (DWORD)CFileLoader_LoadObjectInstance_Hook, 0x538084, g_loadObjectHookJump, 7);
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
    InstallHook(0x5534b0, (DWORD)CRenderer_AddEntityToRenderList_Hook, 0x5534a6, g_renderListHookJump, 9);
    InstallCallHook(0x5342f9, (DWORD)RenderRoadsignAtomic_Hook);
    InstallHook(0x4b35a0, (DWORD)CEventDamage_AffectsPed_Hook, 0x4b3433, g_damageAffectsPedHookJump, 6);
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
    InstallHook(0x5674e0, (DWORD)CWorld_ProcessVerticalLine_Hook, 0x5674db, g_verticalLineHookJump, 6);
    return;
}

// 0x000a6d30
void GameInstallModelInfoHook()
{
    InstallHook(0x4087ea, (DWORD)CStreaming_RequestModel_Hook, 0x4087d7, g_requestModelHookJump, 6);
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
