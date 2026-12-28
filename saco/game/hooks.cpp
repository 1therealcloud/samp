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
char szEightByteName[9] = "SAMP03";
// 0x0015195c
BYTE* pbyteCameraMode = (BYTE*)0xb6f1a8;
// 0x00151960
BYTE* pbyteCurrentPlayer = (BYTE*)0xb7cd74;
// 0x00151964
WORD* wCameraMode2 = (WORD*)0xb6f858;
// 0x00151968
DWORD* pdwVehicleEnginePed = (DWORD*)0xb6b990;
// 0x0015196c
float fFarClip = 1400.0f;
// 0x00151970
WORD wTempPlayerID = 0xffff;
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
BYTE CProjectileInfo_Update_HookJmpCode[6] = {0xff, 0x25, 0x1b, 0x8b, 0x73, 0x00};
// 0x001519f0
BYTE CWeapon__Satchel__Activate_HookJmpCode[6] = {0xff, 0x25, 0x5b, 0x88, 0x73, 0x00};
// 0x001519f8
BYTE SetColor_HookJmpCode[7] = {0xff, 0x25, 0x36, 0xa0, 0x63, 0x00, 0x90};
// 0x00151a00
BYTE Rand_HookJmpCode[7] = {0xff, 0x25, 0x77, 0xab, 0x5e, 0x00, 0x90};
// 0x00151a08
BYTE VehicleModel_SetEnvironmentMap_JmpCode[8] = {0xff, 0x25, 0x39, 0x88, 0x4c, 0x00, 0x90, 0x90};
// 0x00151a10
BYTE AddAnimation_HookJmpCode[10] = {0xff, 0x25, 0x34, 0x39, 0x4d, 0x00, 0x90, 0x90, 0x90, 0x90};
// 0x00151a1c
BYTE BlendAnimation_HookJmpCode[7] = {0xff, 0x25, 0x09, 0x46, 0x4d, 0x00, 0x90};
// 0x00151a24
BYTE BlendHierarchy_HookJmpCode[7] = {0xff, 0x25, 0xe5, 0x42, 0x4d, 0x00, 0x90};
// 0x00151a2c
BYTE AnimationGroup_HookJmpCode[6] = {0xff, 0x25, 0x29, 0x3b, 0x4d, 0x00};
// 0x00151a34
BYTE RasterDestroy_HookJmpCode[6] = {0xff, 0x25, 0x21, 0xc7, 0x59, 0x00};
// 0x00151a3c
BYTE LoadObject_HookJmpCode[7] = {0xff, 0x25, 0x84, 0x80, 0x53, 0x00, 0x90};
// 0x00151a44
BYTE RenderList_HookJmpCode[9] = {0xff, 0x25, 0xa6, 0x34, 0x55, 0x00, 0x90, 0x90, 0x90};
// 0x00151a50
BYTE DamageAffectsPed_HookJmpCode[6] = {0xff, 0x25, 0x33, 0x34, 0x4b, 0x00};
// 0x00151a58
BYTE CVehicle_UsesSiren_HookJmpCode[8] = {0xff, 0x25, 0xc6, 0x84, 0x6d, 0x00, 0x90, 0x90};
// 0x00151a60
BYTE RequestModel_HookJmpCode[6] = {0xff, 0x25, 0xd7, 0x87, 0x40, 0x00};
// 0x00151a68
BYTE VerticalLine_HookJmpCode[6] = {0xff, 0x25, 0xdb, 0x74, 0x56, 0x00};
float* pHudRadarX = (float*)0x866b74;
float* pHudRadarY = (float*)0x866b78;
// 0x00151a70
BYTE bytePatchPedRot[6] = {0xd9, 0x96, 0x5c, 0x05, 0x00, 0x00};
// 0x00151a78
BYTE bytePatchPedRot2[6] = {0xd9, 0x9e, 0x5c, 0x05, 0x00, 0x00};
// 0x00151a80
BYTE bytePatchPedRot3[6] = {0xd9, 0x9e, 0x5c, 0x05, 0x00, 0x00};
// 0x00151a88
BYTE bytePatchPedRot4[6] = {0xd9, 0x96, 0x5c, 0x05, 0x00, 0x00};
// 0x00151a90
BYTE bytePatchRemotePed[5] = {0xe8, 0x17, 0x88, 0xff, 0xff};
// 0x00151a98
BYTE bytePatchRadioForPlayer[5] = {0xe8, 0x9f, 0x37, 0xff, 0xff};
// 0x00151aa0
DWORD dwExitTaskArgument = 0xffffffff;
// 0x00151aa4
DWORD dwAnimationContinueA = 0x4d3aaa;
// 0x00151aa8
DWORD dwAnimationContinueB = 0x4d4617;
// 0x00151aac
DWORD dwAnimationContinueC = 0x4d4417;
// 0x00151ab0
DWORD dwAnimationContinueD = 0x4d3b30;
// 0x00151ab4
WORD wAnimationIndex = 0xffff;
// 0x00151ab8
DWORD dwKeepBuffer = 1;
// 0x00151abc
DWORD dwAllocateFunction = 0x7fb270;
// 0x00151ac0
WORD wUnusedPlayerId = 0xffff;
// 0x00151ac4
WORD wLightsVehicleId = 0xffff;
// 0x00151ac8
BYTE byteRenderRestore[3] = {0xff, 0x52, 0x20};
// 0x00151acc
BYTE byteObjectRestore[5] = {0xe8, 0x3c, 0xff, 0xff, 0xff};
// 0x00151ad4
DWORD dwVisibilityCamera[3] = {0x0, 0x0, 0x41700000};
// 0x00151ae0
BYTE byteRenderListRestoreA[22] = {0x8b, 0xce, 0xe8, 0x79, 0x1, 0xfe, 0xff, 0x84, 0xc0, 0x74, 0xb5, 0x8b, 0xce, 0xe8, 0xe, 0xb7, 0x1c, 0x0, 0x84, 0xc0, 0x75, 0xaa};
// 0x00151af8
WORD wRenderListRestoreB = 0x4774;
// 0x00151afc
WORD wDamagePlayerId = 0xffff;
// 0x00151b00
WORD wUnusedVehicleId = 0xffff;
// 0x00151b04
float fUnusedScale = 0.02f;
// 0x00151b08
float fUnusedRange = 60.0f;
// 0x00151b0c
WORD wSirenVehicleId = 0xffff;
void** ppColModelPool = (void**)0xb744a4;
// 0x0018e540
DWORD dwTargetVectorCamera = 0;
// 0x0018e544
DWORD dwSayParam5 = 0;
// 0x0018e548
DWORD dwOnFootAbortPriority = 0;
// 0x0018e54c
DWORD dwAimOrientation = 0;
// 0x0018e550
DWORD TaskPtr = 0;
// 0x0018e554
DWORD dwHookUnused2 = 0;
// 0x0018e558
DWORD dwHookUnused3 = 0;
// 0x0018e55c
DWORD dwHookUnused4 = 0;
// 0x0018e560
PED_TYPE* _pPlayer = 0;
// 0x0018e564
DWORD dwFirePosition = 0;
// 0x0018e568
WORD VehicleID = 0;
// 0x0018e56c
GameColSphere sphCollisionSecond = {0};
// 0x0018e580
VEHICLE_TYPE* pTrailerBackend = 0;
// 0x0018e584
DWORD* pAnimationClump = 0;
// 0x0018e588
DWORD dwUseGunSavedValue = 0;
// 0x0018e58c
DWORD dwEventType = 0;
// 0x0018e590
PedBulletData BulletHitData = {0};
// 0x0018e5bc
DWORD dwShutDownTick = 0;
// 0x0018e5c0
int opt1 = 0;
// 0x0018e5c4
DWORD dwOpenDoorIndex = 0;
// 0x0018e5c8
WORD wSavedCameraMode2 = 0;
// 0x0018e5cc
const char* szGotText = 0;
// 0x0018e5d0
int opt3 = 0;
// 0x0018e5d4
CVehiclePool* pVehiclePool = 0;
// 0x0018e5d8
DWORD dwOpenDoorRatio = 0;
// 0x0018e5e0
BYTE pbyteStorePlayerVehicleParams[512] = {0};
// 0x0018e7e0
DWORD dwHookUnused1 = 0;
// 0x0018e7e4
DWORD dwSavedRendererCamera[3] = {0};
// 0x0018e7f0
WORD wTrailerId = 0;
// 0x0018e7f4
CRemotePlayer* pSurfingRemote = 0;
// 0x0018e7f8
DWORD dwParam1 = 0;
// 0x0018e7fc
CVehiclePool* pTrailerPool = 0;
// 0x0018e800
VECTOR vecAimRayTarget = {0};
// 0x0018e80c
GameCam* pAimCam = 0;
// 0x0018e810
DWORD call_addr = 0;
// 0x0018e814
DWORD dwFireMuzzle = 0;
// 0x0018e818
DWORD dwTargetVectorSource = 0;
// 0x0018e81c
CVehicle* pVehicleClass = 0;
// 0x0018e820
DWORD dwHookUnused5 = 0;
// 0x0018e824
CRemotePlayer* pTempRemotePlayer = 0;
// 0x0018e828
MATRIX4X4 matBulletInverse = {0};
// 0x0018e868
CVehicle* pExitVehicle = 0;
// 0x0018e86c
DWORD dwFireOrigin = 0;
// 0x0018e870
DWORD dwMatEffects = 0;
// 0x0018e874
DWORD dwTargetVectorOriginY = 0;
// 0x0018e878
MATRIX4X4 matAimOffset = {0};
// 0x0018e8b8
DWORD dwSetClumpReturn = 0;
// 0x0018e8bc
DWORD dwHookUnused7 = 0;
// 0x0018e8c0
float fHealth = 0;
// 0x0018e8c4
DWORD opt2 = 0;
// 0x0018e8c8
DWORD dwSayParam1 = 0;
// 0x0018e8cc
float fVehicleLeanTarget = 0;
// 0x0018e8d0
VEHICLE_TYPE* _pVehicle = 0;
// 0x0018e8d4
DWORD dwFireTargetEntity = 0;
// 0x0018e8d8
DWORD dwHookUnused8 = 0;
// 0x0018e8dc
DWORD dwHookUnused9 = 0;
// 0x0018e8e0
MATRIX4X4 matSaved = {0};
// 0x0018e920
DWORD dwHookUnused10 = 0;
// 0x0018e924
DWORD dwTargetVectorTarget = 0;
// 0x0018e928
DWORD dwSayParam6 = 0;
// 0x0018e92c
DWORD dwAimSpeed = 0;
// 0x0018e930
DWORD fBakUnk = 0;
// 0x0018e934
GTA_CONTROLSET* pGcsKeys = 0;
// 0x0018e938
BYTE byteSaveControlFlags = 0;
// 0x0018e940
char s[256] = {0};
// 0x0018ea40
VECTOR vecAimRayOrigin = {0};
// 0x0018ea4c
char* vt = 0;
// 0x0018ea50
int opt4 = 0;
// 0x0018ea54
DWORD vtbl = 0;
// 0x0018ea58
BYTE byteSavedCameraMode = 0;
// 0x0018ea60
MATRIX4X4 matBulletOrtho = {0};
// 0x0018eaa0
DWORD dwTargetVectorOriginX = 0;
// 0x0018eaa4
float fSayParam3 = 0;
// 0x0018eaa8
DWORD dwOpenDoorReturn = 0;
// 0x0018eaac
DWORD dwConvertBuffer = 0;
// 0x0018eab0
DWORD dwMat = 0;
// 0x0018eab4
VECTOR vecSavedSpeed = {0};
// 0x0018eac0
GameColSphere sphCollisionFirst = {0};
// 0x0018ead8
MATRIX4X4 matMounted = {0};
// 0x0018eb18
CLocalPlayer* pLocalPlayer = 0;
// 0x0018eb1c
DWORD dwAnimationHierarchy = 0;
// 0x0018eb20
float fVehicleLean = 0;
// 0x0018eb24
VEHICLE_TYPE* _pHornVehicle = 0;
// 0x0018eb28
DWORD dwParamThis = 0;
// 0x0018eb2c
DWORD dwRandomReturn = 0;
// 0x0018eb30
MATRIX4X4 matExit = {0};
// 0x0018eb70
DWORD dwTargetVectorOriginZ = 0;
// 0x0018eb74
CAMERA_AIM* pAimCameraAim = 0;
// 0x0018eb78
DWORD dwOpenDoorComponent = 0;
// 0x0018eb7c
VECTOR vecAdjustedShotPoint = {0};
// 0x0018eb88
DWORD* pAnimationLocalClump = 0;
// 0x0018eb8c
DWORD dwEventHandler = 0;
// 0x0018eb90
PED_TYPE* pAnimationPed = 0;
// 0x0018eb98
DWORD dwPreviewPed[488] = {0};
// 0x0018f338
DWORD dwAimSpeedWanted = 0;
// 0x0018f33c
DWORD dwSayParam4 = 0;
// 0x0018f340
DWORD dwSayParam2 = 0;
// 0x0018f344
DWORD dwConvertStream = 0;
// 0x0018f348
DWORD dwVisibilityDistance = 0;
// 0x0018f34c
DWORD dwFireTarget = 0;
// 0x0018f350
DWORD dwDataParam = 0;
// 0x0018f354
DWORD dwOpenDoorPlaySound = 0;
// 0x0018f358
DWORD dwAimTarget = 0;
// 0x0018f35c
DWORD dwAimReturn = 0;
// 0x0018f360
DWORD dwTargetVectorRange = 0;
// 0x0018f364
DWORD dwOnFootAbortEvent = 0;
// 0x0018f368
DWORD dwFireFlag = 0;
// 0x0018f36c
DWORD dwHookUnused11 = 0;
// 0x0018f370
DWORD dwHookUnused12 = 0;
// 0x0018f374
DWORD dwHookUnused13 = 0;
// 0x0018f378
CPlayerPool* pTempPlayerPool = 0;
// 0x0018f37c
DWORD dwUseGunResult = 0;
// 0x0018f380
VEHICLE_TYPE* pAimVehicle = 0;
// 0x0018f388
char szFrameNodeError[256] = {0};
// 0x0018f488
DWORD dwHookUnused14 = 0;
// 0x0018f48c
DWORD dwOnFootTask = 0;
// 0x0018f490
DWORD dwConvertModel = 0;
// 0x0018f494
DWORD dwHookUnused15 = 0;
// 0x0018f498
DWORD dwFarClipHookAddr = 0;
// 0x0018f49c
DWORD dwFarClipReturnAddr = 0;
// 0x0018f4a0
BOOL bUsePassenger = FALSE;
// 0x0018f4a4
DWORD bIgnoreNextEntry = 0;
// 0x0018f4a8
DWORD bIgnoreNextExit = 0;
// 0x0018f4ac
BYTE byteInternalPlayer = 0;
// 0x0018f4b0
PED_TYPE* dwCurPlayerActor = 0;
// 0x0018f4b4
BYTE byteCurPlayer = 0;
// 0x0018f4b8
DWORD dwRGBARadar = 0;
// 0x0018f4bc
DWORD dwStackFrame = 0;
// 0x0018f4c0
DWORD dwSavedEcx = 0;
// 0x0018f4c4
DWORD dwRetAddr = 0;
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
DWORD dwHookUnused16 = 0;
// 0x0018f4e8
DWORD dwHookUnused17 = 0;
// 0x0018f4ec
DWORD dwAnimationType = 0;
// 0x0018f4f0
DWORD dwQueuedAnimationGroup = 0;
// 0x0018f4f4
DWORD dwQueuedAnimationId = 0;
// 0x0018f4f8
DWORD dwQueuedAnimationBlend = 0;
// 0x0018f4fc
DWORD dwHookUnused18 = 0;
// 0x0018f500
DWORD dwHookUnused19 = 0;
// 0x0018f504
DWORD dwHudScaleX = 0;
// 0x0018f508
DWORD dwHudScaleY = 0;
// 0x0018f50c
float fHudWidth = 0;
// 0x0018f510
float fHudHeight = 0;
// 0x0018f514
BYTE byteHudScaled = 0;
BYTE byteCameraHudPrepared = 0;
// 0x0018f518
DWORD dwHookUnused20 = 0;
// 0x0018f51c
DWORD dwWeaponResult = 0;
// 0x0018f520
DWORD dwRestoreSkills = 0;
// 0x0018f524
DWORD dwLocalPedControl = 0;
// 0x0018f528
DWORD dwRestoreKeys = 0;
// 0x0018f52c
DWORD _dwVehicleParams = 0;
// 0x0018f530
DWORD _dwAudioClass = 0;
// 0x0018f534
BYTE _byteSavedControlFlags = 0;
// 0x0018f538
GameDamageResponse* pDamageResponse = 0;
// 0x0018f53c
PED_TYPE* pDamagePed = 0;
// 0x0018f540
DWORD dwProjectile = 0;
// 0x0018f544
GameProjectileInfo* dwProjectile_Pool_Entry = 0;
// 0x0018f548
DWORD dwAnimationGroup = 0;
// 0x0018f54c
DWORD dwAnimationId = 0;
// 0x0018f550
DWORD dwAnimationBlend = 0;
// 0x0018f554
DWORD dwHookUnused21 = 0;
// 0x0018f558
DWORD dwAnimationAssociation = 0;
// 0x0018f55c
DWORD dwAnimationKey = 0;
// 0x0018f560
DWORD dwCachedBuffer = 0;
// 0x0018f564
void* pPlateTexture = 0;
// 0x0018f568
DWORD dwFreedBuffer = 0;
// 0x0018f56c
DWORD dwRasterDestroyReturn = 0;
// 0x0018f570
DWORD dwSavedEsi = 0;
// 0x0018f574
ENTITY_TYPE* pMaterialBackend = 0;
// 0x0018f578
CObject* pObjectDrawWrapper = 0;
// 0x0018f57c
CPlayerPool* pMaterialPlayerPool = 0;
// 0x0018f580
DWORD dwMaterialReturn = 0;
// 0x0018f584
WORD wCrashLastRenderedObject = 0;
// 0x0018f588
DWORD dwHookUnused22 = 0;
// 0x0018f58c
DWORD dwHookUnused23 = 0;
// 0x0018f590
DWORD dwHookUnused24 = 0;
// 0x0018f594
PED_TYPE* pOpenDoorPed = 0;
// 0x0018f598
VEHICLE_TYPE* pLightsBackend = 0;
// 0x0018f59c
CVehiclePool* pLightsVehiclePool = 0;
// 0x0018f5a0
CVehicle* pLightsVehicle = 0;
// 0x0018f5a4
DWORD dwSurfingIndex = 0;
// 0x0018f5a8
VECTOR vecPassengerCameraPosition = {0};
// 0x0018f5b4
GameObjectInstance* pMarker = 0;
// 0x0018f5b8
DWORD dwMarkerArgument = 0;
// 0x0018f5bc
DWORD dwSuppressAllMarkers = 0;
// 0x0018f5c0
DWORD dwHookUnused25 = 0;
// 0x0018f5c4
DWORD dwRenderReturn = 0;
// 0x0018f5c8
DWORD dwDestroyedObject = 0;
// 0x0018f5cc
ENTITY_TYPE* pRenderObject = 0;
// 0x0018f5d0
DWORD dwHookUnused26 = 0;
// 0x0018f5d4
DWORD dwSavedFontA = 0;
// 0x0018f5d8
DWORD dwSavedFontB = 0;
// 0x0018f5dc
DWORD dwVehicleDetachingTrailer = 0;
// 0x0018f5e0
CVehicle* pTrailerVehicle = 0;
// 0x0018f5e4
DWORD dwFireEntity = 0;
// 0x0018f5e8
DWORD dwHookUnused27 = 0;
// 0x0018f5ec
DWORD dwHookUnused28 = 0;
// 0x0018f5f0
DWORD dwHookUnused29 = 0;
// 0x0018f5f4
DWORD dwHookUnused30 = 0;
// 0x0018f5f8
ENTITY_TYPE* pObjectBackend = 0;
// 0x0018f5fc
CObject* pObjectRotationWrapper = 0;
// 0x0018f600
DWORD dwObjectSavedStack = 0;
// 0x0018f604
DWORD dwObjectResult = 0;
// 0x0018f608
DWORD dwVisibilityWatchedEntity = 0;
// 0x0018f60c
DWORD dwVisibilityEntity = 0;
// 0x0018f610
DWORD dwVisibilityResult = 0;
// 0x0018f614
CObjectPool* pObjectDrawPool = 0;
// 0x0018f618
ENTITY_TYPE* pObjectDrawBackend = 0;
// 0x0018f61c
DWORD dwHookUnused31 = 0;
// 0x0018f620
DWORD dwHookUnused32 = 0;
// 0x0018f624
CPlayerPool* pDamagePlayerPool = 0;
// 0x0018f628
ENTITY_TYPE* pVehicleDamageAttacker = 0;
// 0x0018f62c
VEHICLE_TYPE* pVehicleDamageReceiver = 0;
// 0x0018f630
DWORD dwVehicleDamageWord = 0;
// 0x0018f634
DWORD dwVehicleDamageBlocked = 0;
// 0x0018f638
DWORD dwVehicleDamageReturn = 0;
// 0x0018f63c
DWORD dwDamageEvent = 0;
// 0x0018f640
PED_TYPE* pDamageEventPed = 0;
// 0x0018f644
ENTITY_TYPE* pBulletHitEntity = 0;
// 0x0018f648
DWORD dwShotLineResult = 0;
// 0x0018f64c
DWORD dwHookUnused33 = 0;
// 0x0018f650
DWORD dwHookUnused34 = 0;
// 0x0018f654
DWORD dwHookUnused35 = 0;
// 0x0018f658
DWORD dwLockOnPed = 0;
// 0x0018f65c
VECTOR* pAimingTarget = 0;
// 0x0018f660
DWORD dwAimingCamera = 0;
// 0x0018f664
CPlayerPed* pFiringContext = 0;
// 0x0018f668
PedBulletData* pFiringData = 0;
// 0x0018f66c
DWORD dwShotArguments[8] = {0};
// 0x0018f68c
BYTE byteCollisionResult = 0;
// 0x0018f690
VEHICLE_TYPE* pContactThis = 0;
// 0x0018f694
VEHICLE_TYPE* pContactOther = 0;
// 0x0018f698
DWORD dwContactReturn = 0;
// 0x0018f69c
VEHICLE_TYPE* pSirenVehicle = 0;
// 0x0018f6a0
BYTE byteSirenResult = 0;
// 0x0018f6a4
DWORD dwSirenOnce = 0;
// 0x0018f6a8
DWORD dwAudioSavedState = 0;
// 0x0018f6ac
DWORD dwAudioArgument0 = 0;
// 0x0018f6b0
DWORD dwAudioArgument1 = 0;

extern DWORD gDisableAllFog;
extern DWORD dwFogEnabled;
extern DWORD dwSetStateParam;
extern DWORD dwSetStateOption;
extern DWORD dwSetStateCaller;
extern DWORD dwOrgRwSetState;
extern DWORD dwGameLoop;
// 0x0018f6b4
bool bCustomStreamRead = 0;
// 0x0018f6b8
void* pStreamBuffer = 0;
DWORD dwRequestModelReturn = 0;

// for CWeather::Update, not used

// sleeps before the game update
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

// not used
// 0x000a2210
__declspec(naked) void AddEsp190_Hook()
{
    // clang-format off
    __asm { add esp,0x190
        ret }
    // clang-format on
}

// 0x000a2220
void GamePrepareHudDraw()
{
    if (!byteHudAspectFix)
        return;
    dwHudScaleX = *(DWORD*)0x859520;
    dwHudScaleY = *(DWORD*)0x859524;
    fHudWidth = (float)*(int*)0xc17044;
    fHudHeight = (float)*(int*)0xc17048;
    if (*(int*)0xc17044 <= 0 || *(int*)0xc17048 <= 0)
        return;
    if (fHudWidth / fHudHeight >= 1.6f)
    {
        *pHudRadarX = 82.0f;
        *pHudRadarY = 96.0f;
        *(DWORD*)0x859524 = 0x3b1e98dd;
        *(float*)0x859520 = 0.00221999991f / (fHudWidth / fHudHeight);
        byteHudScaled = 1;
    }
    else
    {
        *pHudRadarX = 76.0f;
        *pHudRadarY = 94.0f;
    }
}

// 0x000a22a0
void GameRestoreHudDraw()
{
    if (byteHudScaled == 1)
    {
        *(DWORD*)0x859520 = dwHudScaleX;
        *(DWORD*)0x859524 = dwHudScaleY;
        *pHudRadarX = 76.0f;
        *pHudRadarY = 94.0f;
        byteHudScaled = 0;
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

// 0x000a22f0
__declspec(naked) void CHud_DrawCrossHairs_Hook()
{
    __asm pushad
    byteCameraHudPrepared = 0;
    if (pGame && pGame->FindPlayerPed())
    {
        if (pGame->FindPlayerPed()->GetCameraMode() == 0x35)
        {
            GamePrepareHudDraw();
            byteCameraHudPrepared = 1;
        }
    }
    __asm {
        popad
        mov edx, 0x58e020
        call edx
        pushad
    }
    if (byteCameraHudPrepared)
    {
        GameRestoreHudDraw();
        byteCameraHudPrepared = 0;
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
    if (pDebugScriptObjects)
    {
        __try
        {
            pDebugScriptObjects->Process();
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
            mov ecx, dwCurPlayerActor
            mov edx, 0x60ea90
            call edx
        }
        // clang-format on
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "playerped"))
    {
        if (*pbyteCurrentPlayer && pNetGame)
        {
            pTempPlayerPool = pNetGame->m_pPools->m_pPlayerPool;
            if (pTempPlayerPool)
            {
                wTempPlayerID = pTempPlayerPool->FindRemotePlayerIDFromGtaPtr(dwCurPlayerActor);
                if (wTempPlayerID != 0xffff)
                {
                    pTempRemotePlayer = pTempPlayerPool->GetAt(wTempPlayerID);
                    if (pTempRemotePlayer)
                    {
                        pTempRemotePlayer->Remove();
                    }
                    if (pChatWindow)
                        pChatWindow->AddDebugMessage("Removed player %u due to error.", (unsigned)wTempPlayerID);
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
    memcpy((void*)0x6884c4, bytePatchPedRot, 6);
    memcpy((void*)0x688200, bytePatchPedRot4, 6);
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
    memcpy((void*)0x5e92f4, bytePatchRemotePed, 5);
}

// 0x000a26d0
__declspec(naked) void CPlayerPed_ProcessControl_Hook()
{
    // clang-format off
    __asm {
        mov dwCurPlayerActor,ecx
        pushad
    }
    // clang-format on
    _pPlayer = dwCurPlayerActor;
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(dwCurPlayerActor);
    if (dwCurPlayerActor && byteCurPlayer && !byteInternalPlayer)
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
        fHealth = _pPlayer->fHealth;
        UnFuck((void*)0x5e92f4, 5);
        memset((void*)0x5e92f4, 0x90, 5);
        GameRunPedControlBackend();
        memcpy((void*)0x5e92f4, bytePatchRemotePed, 5);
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
                !pGame->GetActiveInterior() && !(_pPlayer->dwStateFlags & 0x100) && (_pPlayer->dwStateFlags & 3))
            {
                pGcsKeys = GameGetInternalKeys();
                pGcsKeys->current.square = 0xff;
                pGcsKeys->previous.square = 0;
            }
        }
        if (pGame->FindPlayerPed())
        {
            if (pGame->FindPlayerPed()->m_bCrouchDisabled)
            {
                pGcsKeys = GameGetInternalKeys();
                pGcsKeys->current.leftShock = 0;
                pGcsKeys->previous.leftShock = 0;
            }
            if (pGame->FindPlayerPed()->m_bJumpDisabled)
            {
                pGcsKeys = GameGetInternalKeys();
                pGcsKeys->current.square = 0;
                pGcsKeys->previous.square = 0;
            }
            if (pGame->FindPlayerPed()->m_bSprintDisabled)
            {
                pGcsKeys = GameGetInternalKeys();
                pGcsKeys->current.cross = 0;
                pGcsKeys->previous.cross = 0;
            }
        }
        memcpy((void*)0x6884c4, bytePatchPedRot, 6);
        memcpy((void*)0x688200, bytePatchPedRot4, 6);
        // clang-format off
        __asm {
            mov ecx, dwCurPlayerActor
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
    __asm mov dwCurPlayerActor, ecx
    __asm pushad
    _pPlayer = dwCurPlayerActor;
    if (_pPlayer->dwPhysicalFlags & 0x40000 && _pPlayer->dwPhysicalFlags & 0x800000 && _pPlayer->dwPhysicalFlags & 0x200000)
    {
        _pPlayer->vecMoveSpeed.X = 0;
        _pPlayer->vecMoveSpeed.Y = 0;
    }
    if (_pPlayer->mat)
    {
        memcpy(&matSaved, _pPlayer->mat, sizeof(matSaved));
        vecSavedSpeed.X = _pPlayer->vecMoveSpeed.X;
        vecSavedSpeed.Y = _pPlayer->vecMoveSpeed.Y;
        vecSavedSpeed.Z = _pPlayer->vecMoveSpeed.Z;
    }
    __asm mov ecx, dwCurPlayerActor
    __asm mov edx, 0x5ddbf0
    __asm call edx
    if (_pPlayer->dwPhysicalFlags & 0x40000 && _pPlayer->dwPhysicalFlags & 0x800000 && _pPlayer->dwPhysicalFlags & 0x200000)
    {
        if (_pPlayer->mat)
        {
            _pPlayer->mat->pos.X = matSaved.pos.X;
            _pPlayer->mat->pos.Y = matSaved.pos.Y;
            _pPlayer->mat->pos.Z = matSaved.pos.Z;
        }
        _pPlayer->vecMoveSpeed.X = 0;
        _pPlayer->vecMoveSpeed.Y = 0;
    }
    __asm popad
    __asm ret
}

// 0x000a2ab0
__declspec(naked) void CPed_GetWeaponSkill_Hook()
{
    __asm mov dwCurPlayerActor, ecx
    _pPlayer = dwCurPlayerActor;
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(dwCurPlayerActor);
    if (dwCurPlayerActor && byteCurPlayer && !byteInternalPlayer)
    {
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(byteCurPlayer);
        dwRestoreSkills = 1;
    }
    __asm {
        mov ecx, dwCurPlayerActor
        movsx eax, byte ptr [ecx+0x718]
        imul eax, eax, 0x1c
        mov eax, [eax+ecx+0x5a0]
        push eax
        mov edx, 0x5e3b60
        call edx
        mov dwWeaponResult, eax
    }
    if (dwRestoreSkills)
    {
        GameSetLocalPlayerSkills();
        dwRestoreSkills = 0;
    }
    __asm mov eax, dwWeaponResult
    __asm ret
}
// 0x000a2b50
__declspec(naked) void TaskUseGun_SetPedPosition_Hook()
{
    __asm {
        mov dwSavedEcx, ecx
        mov eax, [esp+4]
        mov dwCurPlayerActor, eax
    }
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(dwCurPlayerActor);
    if (dwCurPlayerActor && byteCurPlayer && !byteInternalPlayer)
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
            mov ecx, dwSavedEcx
            push dwCurPlayerActor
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
        dwLocalPedControl = 1;
        __asm {
            mov ecx, dwSavedEcx
            push dwCurPlayerActor
            mov eax, 0x624ed0
            call eax
        }
        dwLocalPedControl = 0;
    }
    __asm ret 4
}

// 0x000a2cd0
__declspec(naked) void TaskUseGun_ProcessPed_Hook()
{
    // clang-format off
    __asm {
        mov dword ptr [dwSavedEcx], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [dwCurPlayerActor], eax
    }
    // clang-format on
    UnFuck((void*)0x858ef0, 4);
    dwUseGunSavedValue = *(DWORD*)0x858ef0;
    *(DWORD*)0x858ef0 = 0x40000000;
    // clang-format off
    __asm {
        mov ecx, dword ptr [dwSavedEcx]
        push dword ptr [dwCurPlayerActor]
        mov eax, 0x62a380
        call eax
        mov dword ptr [dwUseGunResult], eax
    }
    // clang-format on
    *(DWORD*)0x858ef0 = dwUseGunSavedValue;
    // clang-format off
    __asm {
        mov eax, dword ptr [dwUseGunResult]
        ret 4
    }
    // clang-format on
}
// 0x000a2d30
__declspec(naked) void TaskPlayerOnFoot_MakeAbortable_Hook()
{
    __asm {
        mov dwOnFootTask, ecx
        mov eax, [esp+4]
        mov dwCurPlayerActor, eax
        mov eax, [esp+8]
        mov dwOnFootAbortPriority, eax
        mov eax, [esp+0xc]
        mov dwOnFootAbortEvent, eax
    }
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(dwCurPlayerActor);
    if (dwCurPlayerActor && byteCurPlayer && !byteInternalPlayer)
    {
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(byteCurPlayer);
        __asm {
            push dwOnFootAbortEvent
            push dwOnFootAbortPriority
            push dwCurPlayerActor
            mov ecx, dwOnFootTask
            mov edx, 0x6857e0
            call edx
        }
        GameSetLocalPlayerSkills();
    }
    else
    {
        __asm {
            push dwOnFootAbortEvent
            push dwOnFootAbortPriority
            push dwCurPlayerActor
            mov ecx, dwOnFootTask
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
        mov dwCurPlayerActor, eax
        mov dwOnFootTask, ecx
    }
    byteInternalPlayer = *pbyteCurrentPlayer;
    byteCurPlayer = FindPlayerNumFromPedPtr(dwCurPlayerActor);
    if (dwCurPlayerActor && byteCurPlayer && !byteInternalPlayer)
    {
        GameStoreLocalPlayerSkills();
        GameSetRemotePlayerSkills(byteCurPlayer);
        __asm {
            push dwCurPlayerActor
            mov ecx, dwOnFootTask
            mov edx, 0x688810
            call edx
        }
        GameSetLocalPlayerSkills();
    }
    else
    {
        __asm {
            push dwCurPlayerActor
            mov ecx, dwOnFootTask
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
        call_addr = 0x6b1880;
    else if (vtbl == 0x8721a0)
        call_addr = 0x6f1770;
    else if (vtbl == 0x871360)
        call_addr = 0x6b9250;
    else if (vtbl == 0x871948)
        call_addr = 0x6c9260;
    else if (vtbl == 0x871680)
        call_addr = 0x6c7050;
    else if (vtbl == 0x871528)
        call_addr = 0x6bfa30;
    else if (vtbl == 0x8717d8)
        call_addr = 0x6c8250;
    else if (vtbl == 0x871ae8)
        call_addr = 0x6cdcc0;
    else if (vtbl == 0x872370)
        call_addr = 0x6f86a0;
    else if (vtbl == 0x871c28)
        call_addr = 0x6ced20;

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
            pGcsKeys = GameGetInternalKeys();
            pGcsKeys->current.square = 0;
            pGcsKeys->previous.square = 0;
            pGcsKeys->current.cross = 0;
            pGcsKeys->previous.cross = 0;
        }
        else
        {
            _pVehicle->nControlFlags &= 0xdf;
        }
        fVehicleLean = _pVehicle->fBikeLean;
        fVehicleLeanTarget = _pVehicle->fBikeLeanTarget;
        *pbyteCurrentPlayer = 0;
        _pVehicle->pDriver->dwPedType = 4;
        byteSaveControlFlags = _pVehicle->nControlFlags;
        _pVehicle->nControlFlags = 0x1a;
        // clang-format off
        __asm {
            mov edx,_pVehicle
            lea ecx,[edx+0x138]
            mov edx,0x502280
            call edx
        }
        // clang-format on
        _pVehicle->nControlFlags = byteSaveControlFlags;
        _pVehicle->pDriver->dwPedType = 0;
        *pbyteCurrentPlayer = byteCurPlayer;
        if (_pVehicle->mat)
        {
            memcpy(&matSaved, _pVehicle->mat, sizeof(matSaved));
            vecSavedSpeed.X = _pVehicle->vecMoveSpeed.X;
            vecSavedSpeed.Y = _pVehicle->vecMoveSpeed.Y;
            vecSavedSpeed.Z = _pVehicle->vecMoveSpeed.Z;
        }
        // clang-format off
        __asm {
            mov ecx,_pVehicle
            mov eax,call_addr
            call eax
        }
        // clang-format on
        if (_pVehicle->mat && !GameIsVehicleInStreamingArea(_pVehicle) && !GameIsTrainVehicle(_pVehicle))
        {
            _pVehicle->mat->pos.Z = matSaved.pos.Z;
            _pVehicle->vecMoveSpeed.Z = vecSavedSpeed.Z;
        }
        else if (_pVehicle->mat && (call_addr == 0x6f1770 || call_addr == 0x6c9260 || call_addr == 0x6c7050))
        {
            _pVehicle->mat->pos.Z = matSaved.pos.Z;
            _pVehicle->vecMoveSpeed.Z = vecSavedSpeed.Z;
        }
        if (call_addr == 0x6bfa30 || call_addr == 0x6b9250)
        {
            _pVehicle->fBikeLean = fVehicleLean;
            _pVehicle->fBikeLeanTarget = fVehicleLeanTarget;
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
            dwRestoreKeys = 1;
            GameStoreLocalPlayerKeys();
            pGcsKeys = GameGetInternalKeys();
            pGcsKeys->current.square = 0;
            pGcsKeys->previous.square = 0;
            pGcsKeys->current.cross = 0;
            pGcsKeys->previous.cross = 0;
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
            mov eax,call_addr
            call eax
        }
        // clang-format on
        if (dwRestoreKeys)
        {
            dwRestoreKeys = 0;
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
                memcpy(&matSaved, _pVehicle->mat, sizeof(matSaved));
                vecSavedSpeed.X = _pVehicle->vecMoveSpeed.X;
                vecSavedSpeed.Y = _pVehicle->vecMoveSpeed.Y;
                vecSavedSpeed.Z = _pVehicle->vecMoveSpeed.Z;
            }
            // clang-format off
            __asm {
                mov edx,_pVehicle
                lea ecx,[edx+0x138]
                mov edx,0x502280
                call edx
                mov ecx,_pVehicle
                mov eax,call_addr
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
        pVehiclePool = pNetGame->GetVehiclePool();
        CPlayerPool* players = pNetGame->GetPlayerPool();
        pLocalPlayer = players->GetLocalPlayer();
        VehicleID = pVehiclePool->FindIDFromGtaPtr(_pVehicle);
        if (VehicleID == 0xffff)
            return FALSE;
        if (!pVehiclePool->GetSlotState(VehicleID))
            return FALSE;
        CVehicle* vehicle = pVehiclePool->GetAt(VehicleID);
        pVehicleClass = vehicle;
        if (vehicle->m_bDoorsLocked || vehicle->m_pVehicle->nModelIndex == 0x23a)
            return FALSE;
        if (pLocalPlayer && pLocalPlayer->GetPlayerPed() && pLocalPlayer->GetPlayerPed()->IsCuffed())
            return FALSE;
        if (pLocalPlayer && pLocalPlayer->GetPlayerPed() && pLocalPlayer->GetPlayerPed()->IsCarrying())
            return FALSE;
        PED_TYPE* driver = pVehicleClass->m_pVehicle->pDriver;
        if (driver)
        {
            if (driver->dwPedType)
                return FALSE;
            WORD player = players->FindRemotePlayerIDFromGtaPtr(driver);
            if (players->GetSlotState(player) && players->GetPlayerInfoFlag(player))
                return FALSE;
        }
        if (pLocalPlayer->GetPlayerPed() && pLocalPlayer->GetPlayerPed()->GetCurrentWeapon() == 46)
            pLocalPlayer->GetPlayerPed()->SetArmedWeapon(0, 0);
        pLocalPlayer->SendEnterVehicleNotification(VehicleID, FALSE);
    }
    return TRUE;
}

// 0x000a3580
__declspec(naked) void TaskEnterVehicleDriver_Hook()
{
    __asm {
        mov eax, [esp]
        mov dwRetAddr, eax
        mov eax, [esp+4]
        mov _pVehicle, eax
        pushad
    }
    if ((dwRetAddr == 0x570a20 || dwRetAddr == 0x570a99) && !NotifyEnterVehicle())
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
        mov dwRetAddr,eax
        mov eax,[ebp+4]
        mov _pVehicle,eax
    }
    // clang-format on
    dwExitTaskArgument = 0xffffffff;
    if (!bIgnoreNextExit && (dwRetAddr == 0x5704a1 || dwRetAddr == 0x5703fc))
    {
        if (pNetGame && GamePool_FindPlayerPed()->pVehicle == _pVehicle)
        {
            pVehiclePool = pNetGame->GetVehiclePool();
            VehicleID = pVehiclePool->FindIDFromGtaPtr(GamePool_FindPlayerPed()->pVehicle);
            if (VehicleID != 0xffff)
            {
                pExitVehicle = pVehiclePool->GetAt(VehicleID);
                pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();
                if (pExitVehicle && pLocalPlayer)
                {
                    if (pExitVehicle->IsATrainPart())
                    {
                        dwExitTaskArgument = 1;
                        pExitVehicle->GetMatrix(&matExit);
                        pLocalPlayer->GetPlayerPed()->RemoveFromVehicleAndPutAt(matExit.pos.X + 2.5f, matExit.pos.Y + 2.5f, matExit.pos.Z);
                    }
                    else
                    {
                        pLocalPlayer->SendExitVehicleNotification(VehicleID);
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
        push dwExitTaskArgument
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

// never returns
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
    if (pNetGame->m_pSettings->m_byteFriendlyFire)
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
        mov pDamageResponse, ecx
        mov ebx, [esp+4]
        test ebx, ebx
        jz original
        mov pDamagePed, ebx
        pushad
    }
    if (GameNotifyPedDamage(pDamageResponse, pDamagePed))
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
// 0x000a3ac0
__declspec(naked) void CCamera_CamShake_Sniper_Hook() { __asm ret }
// clang-format on
// 0x000a3ad0
__declspec(naked) void CWeapon_TakePhotograph_Hook()
{
    __asm mov ebx, [esp+8]
    __asm mov dwCurPlayerActor, ebx
    __asm pushad
    if (dwCurPlayerActor == GamePool_FindPlayerPed())
    {
        *(BYTE*)0xc8a7c0 = 1;
        *(BYTE*)0xc8a7c1 = 1;
    }
    __asm popad
    __asm mov ebx, 0x73c260
    __asm jmp ebx
}
// keeps the sign, the rest becomes 1.0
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
        je skip
        push 0x746929
        ret
    skip:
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
        mov dword ptr [dwParam1], edi
        mov dword ptr [dwEventHandler], ecx
        pushad
        mov edx, dword ptr [edi]
        mov ecx, edi
        call dword ptr [edx + 4]
        mov dword ptr [dwEventType], eax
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

// 0x000a3c60
__declspec(naked) void ZoneOverlay_Hook()
{
    __asm pushad
    if (pNetGame && pNetGame->GetGangZonePool())
        pNetGame->GetGangZonePool()->Draw();
    __asm popad
    __asm ret
}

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

// 0x000a3ca0
__declspec(naked) void PickUpPickup_Hook()
{
    __asm mov dwParam1, esi
    __asm pushad
    if (pNetGame && pNetGame->GetPickupPool())
        pNetGame->GetPickupPool()->PickedUp((dwParam1 - 0x9788c0) / 32);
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
    __asm mov dwProjectile, esi
    __asm mov dwProjectile_Pool_Entry, ebx
    __asm pushad
    if (!dwProjectile_Pool_Entry->creator)
    {
        __asm {
            push dwProjectile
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

// 0x000a3d50
__declspec(naked) void CPointRoute_From_Hook()
{
    // clang-format off
    __asm {
        push esi
        test ecx, ecx
        je skip
        mov esi, dword ptr ss:[esp + 8]
        mov eax, dword ptr ds:[esi]
        mov edx, 0x63a047
        jmp edx
    skip:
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
        je skip
        mov ecx, 0x47eab8
        mov cl, byte ptr ds:[0xa43c7c]
        jmp ecx
    skip:
        mov esi, 0x47eaca
        jmp esi
    }
    // clang-format on
}

// 0x000a3d90
__declspec(naked) void CText_Get_Hook()
{
    __asm {
        sub esp, 0x20
        push esi
        push edi
        mov edi, [esp+0x2c]
        pushad
        mov dwSavedEcx, edi
    }
    szGotText = 0;
    if (pNetGame && ((char*)dwSavedEcx)[0] == 'S' && ((char*)dwSavedEcx)[1] == 'A' && ((char*)dwSavedEcx)[2] == 'M' &&
        ((char*)dwSavedEcx)[3] == 'P' && pNetGame->GetMenuPool())
        szGotText = pNetGame->GetMenuPool()->GetTextPointer((char*)dwSavedEcx + 4);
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
    __asm mov dwRandomReturn, eax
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
        mov dwMat, eax
        mov eax, [esp+8]
        mov dwDataParam, eax
    }
    UnFuck((void*)0x6d64f0, 1);
    *(BYTE*)0x6d64f0 = 0xc3;
    __asm {
        push 0
        push dwMat
        mov edx, 0x811c80
        call edx
        pop edx
        pop edx
        mov edx, 0x4c8848
        cmp byte ptr [esp+8], 0xff
        jmp edx
    }
}

// 0x000a3ec0
__declspec(naked) void AddPoliceAudioEvent_Hook()
{
    // clang-format off
    __asm {
        mov eax,offset dwPreviewPed
        ret
    }
    // clang-format on
}

// 0x000a3ed0
void GameSetEightByteName(const char* name)
{
    memset(szEightByteName, 0, 8);
    strcpy(szEightByteName, name);
}

// 0x000a3f00
bool GameCopyEightByteName(void* output)
{
    memset(output, 0, 8);
    memcpy(output, szEightByteName, 8);
    return true;
}
// 0x000a3f30
__declspec(naked) void CAnimManager_AddAnimation_Hook()
{
    __asm {
        mov edx, [esp]
        mov dwRetAddr, edx
        mov edx, [esp+4]
        mov pAnimationClump, edx
        mov edx, [esp+8]
        mov dwAnimationGroup, edx
        mov edx, [esp+12]
        mov dwAnimationId, edx
        pushad
    }
    pAnimationPed = GamePool_FindPlayerPed();
    if (pAnimationPed)
        pAnimationLocalClump = pAnimationPed->pdwRenderWare;
    else
        pAnimationLocalClump = 0;
    if (pAnimationClump == pAnimationLocalClump && (dwAnimationGroup || dwAnimationId != 0xa0))
    {
        dwAnimationType = 1;
        dwQueuedAnimationGroup = dwAnimationGroup;
        dwQueuedAnimationId = dwAnimationId;
    }
    __asm {
        popad
        mov eax, [esp+12]
        mov edx, ds:[0xb4ea34]
        jmp dwAnimationContinueA
    }
}

// 0x000a3fe0
__declspec(naked) void CAnimManager_BlendAnimation_Hook()
{
    __asm {
        mov edx, [esp]
        mov dwRetAddr, edx
        mov edx, [esp+4]
        mov pAnimationClump, edx
        mov edx, [esp+8]
        mov dwAnimationGroup, edx
        mov edx, [esp+12]
        mov dwAnimationId, edx
        mov edx, [esp+16]
        mov dwAnimationBlend, edx
        pushad
    }
    pAnimationPed = GamePool_FindPlayerPed();
    if (pAnimationPed)
        pAnimationLocalClump = pAnimationPed->pdwRenderWare;
    else
        pAnimationLocalClump = 0;
    if (pAnimationClump == pAnimationLocalClump && (dwAnimationGroup || dwAnimationId != 0xa0))
    {
        dwAnimationType = 2;
        dwQueuedAnimationGroup = dwAnimationGroup;
        dwQueuedAnimationId = dwAnimationId;
        dwQueuedAnimationBlend = dwAnimationBlend;
    }
    __asm {
        popad
        sub esp, 0x14
        mov ecx, [esp+0x18]
        jmp dwAnimationContinueB
    }
}

// 0x000a40a0
__declspec(naked) void CAnimManager_BlendAnimationHierarchy_Hook()
{
    __asm {
        mov edx, [esp]
        mov dwRetAddr, edx
        mov edx, [esp+4]
        mov pAnimationClump, edx
        mov edx, [esp+8]
        mov dwAnimationHierarchy, edx
        mov edx, [esp+12]
        mov dwAnimationId, edx
        mov edx, [esp+16]
        mov dwAnimationBlend, edx
        pushad
    }
    pAnimationPed = GamePool_FindPlayerPed();
    if (pAnimationPed)
        pAnimationLocalClump = pAnimationPed->pdwRenderWare;
    else
        pAnimationLocalClump = 0;
    __asm {
        popad
        push -1
        push 0x83bd6b
        jmp dwAnimationContinueC
    }
}

// 0x000a4110
__declspec(naked) void CAnimManager_AddAnimationAndSync_Hook()
{
    __asm {
        mov edx, [esp+4]
        mov pAnimationClump, edx
        mov edx, [esp+8]
        mov dwAnimationAssociation, edx
        mov edx, [esp+0xc]
        mov dwAnimationGroup, edx
        mov edx, [esp+0x10]
        mov dwAnimationId, edx
        pushad
    }
    dwAnimationKey = GameGetAnimationGroupKey(dwAnimationGroup, dwAnimationId);
    wAnimationIndex = GameFindAnimationByKey(dwAnimationKey);
    __asm popad
    __asm jmp dwAnimationContinueD
}
// 0x000a4170
__declspec(naked) void CVehicleModelInfo_SetClump_Hook()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [dwSetClumpReturn], eax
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
    __asm mov dwFreedBuffer, eax
    __asm pushad
    if (dwKeepBuffer && dwCachedBuffer && dwFreedBuffer == dwCachedBuffer)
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
        mov edx, dwRasterDestroyReturn
        jmp edx
    }
}

// 0x000a41d0
void* GameGetVehiclePlateTexture()
{
    if (dwCachedBuffer)
    {
        // clang-format off
        __asm {
            mov eax, dwCachedBuffer
            mov edx, 0x34
            lea esi, [edx+eax]
            mov eax, [esi]
            mov pPlateTexture, eax
        }
        // clang-format on
        return pPlateTexture;
    }
    return 0;
}

// 0x000a4200
void GameReleaseCachedRasterBuffer()
{
    DWORD func = 0x7fb060;
    if (iGtaVersion == 1)
        func = 0x7fb020;
    if (dwCachedBuffer)
    {
        // clang-format off
        __asm {
            push dwCachedBuffer
            mov edx, func
            call edx
            pop edx
        }
        // clang-format on
    }
    dwCachedBuffer = 0;
}

// 0x000a4240
void* GameAllocateHookBuffer()
{
    if (iGtaVersion == 1)
        dwAllocateFunction = 0x7fb230;
    __asm {
        push 0x604
        push 0x20
        push 0x10
        push 0x40
        mov ebx, dwAllocateFunction
        call ebx
        mov dwCachedBuffer, eax
        pop ebx
        pop ebx
        pop ebx
        pop ebx
    }
}

// 0x000a4280
__declspec(naked) void PlateRasterCreate_Hook()
{
    if (!dwCachedBuffer)
    {
        if (iGtaVersion == 1)
            dwAllocateFunction = 0x7fb230;
        __asm {
            push 0x604
            push 0x20
            push 0x10
            push 0x40
            mov ebx, dwAllocateFunction
            call ebx
            mov dwCachedBuffer, eax
            pop ebx
            pop ebx
            pop ebx
            pop ebx
        }
    }
    __asm mov eax, dwCachedBuffer
    __asm ret
}

// 0x000a42c0
__declspec(naked) void CVehicle_Render_Hook()
{
    // clang-format off
    __asm { mov dwSavedEsi,esi
        ret }
    // clang-format on
}

// 0x000a42d0
__declspec(naked) void CObject_Render_Hook()
{
    __asm {
        mov eax, [esp]
        mov dwMaterialReturn, eax
        mov pMaterialBackend, ecx
        pushad
    }
    if (pMaterialBackend)
        wCrashLastRenderedObject = pMaterialBackend->nModelIndex;
    pObjectDrawWrapper = 0;
    if (pNetGame && pMaterialBackend && pMaterialBackend->dwProcessingFlags & 0x80000000)
    {
        pObjectDrawWrapper = pNetGame->GetObjectPool()->GetFromGtaPtr(pMaterialBackend);
        if (pObjectDrawWrapper)
        {
            pObjectDrawWrapper->BeforeMaterialRender();
        }
        else
        {
            pMaterialPlayerPool = pNetGame->GetPlayerPool();
            if (pMaterialPlayerPool)
            {
                pObjectDrawWrapper = pMaterialPlayerPool->FindAccessory(pMaterialBackend);
                if (pObjectDrawWrapper)
                    pObjectDrawWrapper->BeforeMaterialRender();
            }
        }
    }
    if (pDebugScriptObjects && pMaterialBackend && pMaterialBackend->dwProcessingFlags & 0x80000000)
    {
        pObjectDrawWrapper = pDebugScriptObjects->GetFromGtaPtr(pMaterialBackend);
        if (pObjectDrawWrapper)
            pObjectDrawWrapper->BeforeMaterialRender();
    }
    __asm {
        popad
        mov eax, 0x59f180
        call eax
        pushad
    }
    if (pNetGame && pObjectDrawWrapper)
        pObjectDrawWrapper->AfterMaterialRender();
    if (pDebugScriptObjects && pObjectDrawWrapper)
        pObjectDrawWrapper->AfterMaterialRender();
    __asm popad
    __asm ret
}

// 0x000a43d0
__declspec(naked) void CAutomobile_OpenDoor_Hook()
{
    __asm {
        mov eax, [esp]
        mov dwOpenDoorReturn, eax
        mov eax, [esp+4]
        mov pOpenDoorPed, eax
        mov eax, [esp+8]
        mov dwOpenDoorComponent, eax
        mov eax, [esp+0xc]
        mov dwOpenDoorIndex, eax
        mov eax, [esp+0x10]
        mov dwOpenDoorRatio, eax
        mov eax, [esp+0x14]
        mov dwOpenDoorPlaySound, eax
        pushad
    }
    if (pOpenDoorPed == GamePool_FindPlayerPed() && pNetGame && pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed()->IsCuffed())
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
    __asm mov pLightsBackend, esi
    __asm pushad
    if (pNetGame)
    {
        pLightsVehiclePool = pNetGame->GetVehiclePool();
        wLightsVehicleId = pLightsVehiclePool->FindIDFromGtaPtr(pLightsBackend);
        if (wLightsVehicleId != 0xffff)
        {
            pLightsVehicle = pLightsVehiclePool->GetAt(wLightsVehicleId);
            if (pLightsVehicle)
            {
                if (pLightsVehicle->GetLightsState())
                    pLightsBackend->byteVehicleFlags[0] |= 0x40;
                else
                    pLightsBackend->byteVehicleFlags[0] &= 0xbf;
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
        mov pAimCam, ecx
        mov eax, [esp]
        mov dwAimReturn, eax
        mov eax, [esp+4]
        mov dwAimTarget, eax
        mov eax, [esp+8]
        mov dwAimOrientation, eax
        mov eax, [esp+0xc]
        mov dwAimSpeed, eax
        mov eax, [esp+0x10]
        mov dwAimSpeedWanted, eax
        pushad
        push dwAimSpeedWanted
        push dwAimSpeed
        push dwAimOrientation
        push dwAimTarget
        mov ecx, pAimCam
        mov edx, 0x521500
        call edx
    }
    pGame->FindPlayerPed()->GetAimOffsetMatrix(&matAimOffset);
    if (pGame->FindPlayerPed()->IsInVehicle())
    {
        pAimVehicle = pGame->FindPlayerPed()->GetGtaVehicle();
        if (pAimVehicle)
        {
            memcpy(&matMounted, pAimVehicle->mat, sizeof(MATRIX4X4));
            GameRotateRwMatrixOnAxis(&matMounted, 2, 90.0f);
            GameRotateRwMatrixOnAxis(&matMounted, 0, 90.0f);
            pAimCameraAim = GameGetInternalAim();
            pAimCameraAim->front.x = matMounted.right.X;
            pAimCameraAim->front.y = matMounted.right.Y;
            pAimCameraAim->front.z = matMounted.right.Z;
            pAimCameraAim->up.x = matMounted.up.X;
            pAimCameraAim->up.y = matMounted.up.Y;
            pAimCameraAim->up.z = matMounted.up.Z;
        }
    }
    pAimCam->source.X = matAimOffset.pos.X;
    pAimCam->source.Y = matAimOffset.pos.Y;
    pAimCam->source.Z = matAimOffset.pos.Z;
    __asm popad
    __asm ret 0x10
}

// 0x000a4680
__declspec(naked) void CStreaming_ConvertBufferToObject_Hook()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [dwConvertBuffer], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [dwConvertModel], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [dwConvertStream], eax
        pushad
        popad
        mov eax, 0x40c6b0
        jmp eax
    }
    // clang-format on
}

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
        for (dwSurfingIndex = 0; dwSurfingIndex != 1004; dwSurfingIndex++) {
            if (pNetGame->GetPlayerPool()->GetSlotState((WORD)dwSurfingIndex)) {
                pSurfingRemote = pNetGame->GetPlayerPool()->GetAt((WORD)dwSurfingIndex);
                if (pSurfingRemote && pSurfingRemote->m_pPlayerPed && pSurfingRemote->m_byteState)
                    pSurfingRemote->ApplySurfingMatrix();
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

// 0x000a4770
__declspec(naked) void FindPlayerSpeed_Hook()
{
    if (pGame && pGame->FindPlayerPed() && pGame->FindPlayerPed()->IsInVehicle() && pGame->FindPlayerPed()->IsAPassenger())
    {
        __asm lea eax, vecPassengerCameraPosition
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
        mov pMarker, eax
        mov eax, [esp+8]
        mov dwMarkerArgument, eax
        pushad
    }
    if (pMarker && GameShouldSuppressMarker(pMarker->model, pMarker->position.X, pMarker->position.Y, pMarker->position.Z))
        pMarker->model = 19300;
    if (dwSuppressAllMarkers)
        pMarker->model = 19300;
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
    __asm mov dwRenderReturn, eax
    __asm pushad
    UnFuck((void*)0x4096aa, 3);
    memset((void*)0x4096aa, 0x90, 3);
    __asm {
        popad
        mov eax, 0x533d30
        call eax
        pushad
    }
    memcpy((void*)0x4096aa, byteRenderRestore, 3);
    __asm popad
    __asm ret
}

// 0x000a48a0
__declspec(naked) void CObject_Destructor_Hook()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [dwRenderReturn], eax
        mov dword ptr [dwDestroyedObject], ecx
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
        mov dwRenderReturn, eax
        mov pRenderObject, ecx
        pushad
    }
    if (pRenderObject->nModelIndex == 3586 || pRenderObject->nModelIndex == 3743 || pRenderObject->nModelIndex == 8980 ||
        pRenderObject->nModelIndex == 8979)
    {
        UnFuck((void*)0x71791f, 5);
        memset((void*)0x71791f, 0x90, 5);
        __asm {
            popad
            mov eax, 0x534030
            call eax
            pushad
        }
        memcpy((void*)0x71791f, byteObjectRestore, 5);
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
    dwSavedFontA = *(DWORD*)0x858ba4;
    dwSavedFontB = *(DWORD*)0x858f84;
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
    *(DWORD*)0x858ba4 = dwSavedFontA;
    *(DWORD*)0x858f84 = dwSavedFontB;
    // clang-format off
    __asm {
        popad
        ret
    }
    // clang-format on
}

// 0x000a49d0
__declspec(naked) void CAutomobile_BreakTowLink_Hook()
{
    __asm mov pTrailerBackend, ecx
    __asm pushad
    if (pNetGame && !dwVehicleDetachingTrailer && pTrailerBackend && pTrailerBackend->fHealth > 0.0f)
    {
        pTrailerPool = pNetGame->GetVehiclePool();
        wTrailerId = pTrailerPool->FindIDFromGtaPtr(pTrailerBackend->pTractor);
        if (wTrailerId != 0xffff)
        {
            pTrailerVehicle = pTrailerPool->GetAt(wTrailerId);
            if (pTrailerVehicle && !pTrailerVehicle->IsDriverLocalPlayer() && pTrailerVehicle->m_pTrailer)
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
        mov dword ptr [dwTargetVectorCamera], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [dwTargetVectorRange], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [dwTargetVectorOriginX], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [dwTargetVectorOriginY], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [dwTargetVectorOriginZ], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [dwTargetVectorSource], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [dwTargetVectorTarget], eax
        pushad
        popad
        push dword ptr [dwTargetVectorTarget]
        push dword ptr [dwTargetVectorSource]
        push dword ptr [dwTargetVectorOriginZ]
        push dword ptr [dwTargetVectorOriginY]
        push dword ptr [dwTargetVectorOriginX]
        push dword ptr [dwTargetVectorRange]
        mov ecx, dword ptr [dwTargetVectorCamera]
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
        mov dwFireEntity, ebx
        mov ebx, [esp+8]
        mov dwFirePosition, ebx
        mov ebx, [esp+0xc]
        mov dwFireMuzzle, ebx
        pushad
    }
    if (pGame && pGame->FindPlayerPed())
        pGame->FindPlayerPed()->GetCameraAimRay(&vecAimRayOrigin, &vecAimRayTarget);
    __asm popad
    __asm mov ebx, 0x742300
    __asm jmp ebx
}

// 0x000a4b80
__declspec(naked) void CWeapon_FireInstantHit_Hook()
{
    __asm {
        mov ebx, [esp+4]
        mov dwFireEntity, ebx
        mov ebx, [esp+8]
        mov dwFirePosition, ebx
        mov ebx, [esp+0xc]
        mov dwFireMuzzle, ebx
        mov ebx, [esp+0x10]
        mov dwFireTargetEntity, ebx
        mov ebx, [esp+0x14]
        mov dwFireTarget, ebx
        mov ebx, [esp+0x18]
        mov dwFireOrigin, ebx
        mov ebx, [esp+0x1c]
        mov dwFireFlag, ebx
        pushad
    }
    if (pGame && pGame->FindPlayerPed())
        pGame->FindPlayerPed()->GetCameraAimRay(&vecAimRayOrigin, &vecAimRayTarget);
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

// 0x000a4c30
__declspec(naked) void CPhysical_PositionAttachedEntity_Hook()
{
    __asm {
        mov dwObjectSavedStack, esp
        mov pObjectBackend, ecx
        pushad
        mov ecx, pObjectBackend
        mov ebx, 0x546ff0
        call ebx
        mov dwObjectResult, eax
    }
    if (pNetGame && pNetGame->GetObjectPool())
    {
        pObjectRotationWrapper = pNetGame->GetObjectPool()->GetFromGtaPtr(pObjectBackend);
        if (pObjectRotationWrapper)
            pObjectRotationWrapper->UpdateAttachedObjectRotation();
    }
    __asm popad
    __asm mov eax, dwObjectResult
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
        mov edx, dwVisibilityWatchedEntity
        cmp eax, edx
        je patched
        mov edx, 0x554230
        jmp edx
    patched:
        mov edx, [esp+4]
        mov dwVisibilityEntity, edx
        mov edx, [esp+8]
        mov dwVisibilityDistance, edx
        pushad
    }
    memcpy(dwSavedRendererCamera, (void*)0xb76870, 12);
    memcpy((void*)0xb76870, dwVisibilityCamera, 12);
    UnFuck((void*)0x5543c0, 32);
    memset((void*)0x5543c0, 0x90, 22);
    memset((void*)0x5543dc, 0x90, 2);
    __asm {
        push dwVisibilityDistance
        push dwVisibilityEntity
        mov edx, 0x554230
        call edx
        mov dwVisibilityResult, eax
        pop edx
        pop edx
    }
    memcpy((void*)0xb76870, dwSavedRendererCamera, 12);
    memcpy((void*)0x5543c0, byteRenderListRestoreA, 22);
    memcpy((void*)0x5543dc, &wRenderListRestoreB, 2);
    __asm popad
    __asm mov eax, dwVisibilityResult
    __asm ret
}

// 0x000a4df0
__declspec(naked) void CRenderer_RenderEverythingBarRoads_Hook()
{
    __asm mov eax, 0x553aa0
    __asm call eax
    if (pNetGame)
    {
        pObjectDrawPool = pNetGame->GetObjectPool();
        if (pObjectDrawPool)
            pObjectDrawPool->Draw();
    }
    if (pDebugScriptObjects)
        pDebugScriptObjects->Draw();
    __asm ret
}

// 0x000a4e30
__declspec(naked) void CRenderer_RenderFadingInEntities_Hook()
{
    __asm mov eax, 0x5531e0
    __asm call eax
    if (pNetGame)
    {
        pObjectDrawPool = pNetGame->GetObjectPool();
        if (pObjectDrawPool)
            pObjectDrawPool->DrawLast();
    }
    if (pDebugScriptObjects)
        pDebugScriptObjects->DrawLast();
    __asm ret
}

// 0x000a4e70
__declspec(naked) void CRenderer_AddEntityToRenderList_Hook()
{
    __asm push esi
    __asm mov esi, [esp + 8]
    __asm mov pObjectDrawBackend, esi
    __asm pushad
    if (pNetGame && pObjectDrawBackend && pObjectDrawBackend->vtable == 0x866f60 && (pObjectDrawBackend->dwProcessingFlags & 0x80000000))
    {
        pObjectDrawWrapper = pNetGame->GetObjectPool()->GetFromGtaPtr(pObjectDrawBackend);
        if (pObjectDrawWrapper && (pObjectDrawWrapper->m_bHasMaterials || pObjectDrawWrapper->m_fStreamingDistance > 300.0f || pObjectDrawWrapper->m_byteTimeVisibilityEnabled))
        {
            __asm popad
            __asm pop esi
            __asm ret
        }
    }
    if (pDebugScriptObjects && pObjectDrawBackend && pObjectDrawBackend->vtable == 0x866f60 && (pObjectDrawBackend->dwProcessingFlags & 0x80000000))
    {
        pObjectDrawWrapper = pDebugScriptObjects->GetFromGtaPtr(pObjectDrawBackend);
        if (pObjectDrawWrapper && (pObjectDrawWrapper->m_bHasMaterials || pObjectDrawWrapper->m_fStreamingDistance > 300.0f))
        {
            __asm popad
            __asm pop esi
            __asm ret
        }
    }
    // clang-format off
    __asm {
        popad
        mov esi, pObjectDrawBackend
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
        wDamagePlayerId = GameResolveDamagePlayer(attacker);
        if (wDamagePlayerId != 0xffff)
        {
            pDamagePlayerPool = pNetGame->GetPlayerPool();
            if (pDamagePlayerPool)
            {
                if (pNetGame->m_pSettings->m_byteFriendlyFire)
                {
                    BYTE team = pDamagePlayerPool->m_pLocalPlayer->m_byteTeam;
                    if (team == 0xff)
                        return FALSE;
                    if (pNetGame->GetPlayerPool()->GetAt(wDamagePlayerId)->m_byteTeam == team)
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
        mov pVehicleDamageReceiver,ecx
        mov eax,[esp]
        mov dwVehicleDamageReturn,eax
        mov eax,[esp+4]
        mov pVehicleDamageAttacker,eax
        mov eax,[esp+8]
        mov dwVehicleDamageWord,eax
        pushad
    }
    // clang-format on
    dwVehicleDamageBlocked = GameShouldBlockVehicleDamage(pVehicleDamageReceiver, pVehicleDamageAttacker, dwVehicleDamageWord);
    // clang-format off
    __asm popad
    // clang-format on
    if (dwVehicleDamageBlocked) {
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
        mov dwDamageEvent, ecx
        mov eax, [esp+4]
        mov pDamageEventPed, eax
        pushad
    }
    if (pNetGame && pDamageEventPed == GamePool_FindPlayerPed() && *pbyteCurrentPlayer)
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

// not used
// 0x000a5160
int ReturnTwo_Hook()
{
    return 2;
}

// 0x000a5170
void __stdcall GameRecordBulletHit(const VECTOR* origin, const VECTOR* target, const VECTOR* collision, void** entity)
{
    (void)target;
    memset(&BulletHitData, 0, sizeof(BulletHitData));
    memcpy(&BulletHitData.origin, origin, 12);
    BulletHitData.target.X = collision->X;
    BulletHitData.target.Y = collision->Y;
    BulletHitData.target.Z = collision->Z;
    if (entity)
    {
        pBulletHitEntity = (ENTITY_TYPE*)*entity;
        if (pBulletHitEntity && pBulletHitEntity->mat)
        {
            if (!dwNetStatsShotCompMode)
            {
                memset(&matBulletInverse, 0, sizeof(matBulletInverse));
                memset(&matBulletOrtho, 0, sizeof(matBulletOrtho));
                GameOrthoNormalizeRwMatrix(&matBulletOrtho, pBulletHitEntity->mat);
                GameInvertRwMatrix(&matBulletInverse, &matBulletOrtho);
                GameTransformPoint(&BulletHitData.offset, &matBulletInverse, collision);
            }
            else
            {
                BulletHitData.offset.X = collision->X - pBulletHitEntity->mat->pos.X;
                BulletHitData.offset.Y = collision->Y - pBulletHitEntity->mat->pos.Y;
                BulletHitData.offset.Z = collision->Z - pBulletHitEntity->mat->pos.Z;
            }
            BulletHitData.entity = pBulletHitEntity;
        }
    }
    pGame->FindPlayerPed()->SetBulletData(&BulletHitData);
}

// 0x000a5290
__declspec(naked) void CPlayerPed_FindWeaponLockOnTarget_Hook()
{
    __asm mov dwLockOnPed, ecx
    __asm pushad
    if (pGame && pGame->UsingGamepad())
    {
        __asm popad
        __asm mov ecx, dwLockOnPed
        __asm ret
    }
    __asm {
        mov ecx, dwLockOnPed
        mov edx, 0x60dc50
        call edx
        popad
        mov ecx, dwLockOnPed
        ret
    }
}

// 0x000a52d0
__declspec(naked) void CCamera_UpdateAimingCoors_Hook()
{
    __asm {
        mov dwAimingCamera, ecx
        mov eax, [esp+4]
        mov pAimingTarget, eax
        pushad
    }
    if (pNetGame && pChatWindow)
        pChatWindow->AddDebugMessage("Joypad: %d LocalContext: %u UpdateCameraAim: %f %f %f", pGame->UsingGamepad(), dwLocalPedControl, pAimingTarget->X,
                                 pAimingTarget->Y, pAimingTarget->Z);
    __asm {
        mov ecx, dwAimingCamera
        push pAimingTarget
        mov eax, 0x50cb10
        call eax
        popad
        ret 4
    }
}

// not used
// 0x000a5350
int ReturnZero_Hook()
{
    return 0;
}

// 0x000a5360
DWORD GameProcessShotLineOfSight(const VECTOR* origin, VECTOR* target, void* collision, void** entity, DWORD buildings, DWORD vehicles, DWORD peds, DWORD objects, DWORD dummies,
                                 DWORD seeThrough, DWORD cameraIgnore, DWORD shootThrough)
{
    if (dwNetStatsShotCompMode != 2 && pFiringContext && pFiringContext != pGame->FindPlayerPed())
    {
        if (pFiringData && pFiringData->entity && pFiringData->entity->vtable != 0x863c40 && pFiringData->entity->mat)
        {
            if (!dwNetStatsShotCompMode)
            {
                GameTransformPoint(&vecAdjustedShotPoint, pFiringData->entity->mat, &pFiringData->offset);
            }
            else
            {
                vecAdjustedShotPoint.X = pFiringData->entity->mat->pos.X + pFiringData->offset.X;
                vecAdjustedShotPoint.Y = pFiringData->entity->mat->pos.Y + pFiringData->offset.Y;
                vecAdjustedShotPoint.Z = pFiringData->entity->mat->pos.Z + pFiringData->offset.Z;
            }
            target->X = vecAdjustedShotPoint.X - origin->X + vecAdjustedShotPoint.X;
            target->Y = vecAdjustedShotPoint.Y - origin->Y + vecAdjustedShotPoint.Y;
            target->Z = vecAdjustedShotPoint.Z - origin->Z + vecAdjustedShotPoint.Z;
        }
    }
    dwShotLineResult = ProcessLineOfSight(origin, target, collision, entity, buildings, vehicles, peds, objects, dummies, seeThrough, cameraIgnore, shootThrough);
    if (dwNetStatsShotCompMode != 2 && pFiringContext && pFiringContext != pGame->FindPlayerPed() && pFiringData && !pFiringData->entity)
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
    if (pFiringContext && pFiringContext == pGame->FindPlayerPed())
        GameRecordBulletHit(origin, target, (VECTOR*)collision, entity);
    return dwShotLineResult;
}

// 0x000a5540
__declspec(naked) void CWeapon_FireInstantHitCall_Hook()
{
    __asm {
        mov eax, [esp+4]
        mov dwShotArguments, eax
        mov eax, [esp+8]
        mov dwShotArguments[4], eax
        mov eax, [esp+0xc]
        mov dwShotArguments[8], eax
        mov eax, [esp+0x10]
        mov dwShotArguments[12], eax
        mov eax, [esp+0x14]
        mov dwShotArguments[16], eax
        mov eax, [esp+0x18]
        mov dwShotArguments[20], eax
        mov eax, [esp+0x1c]
        mov dwShotArguments[24], eax
        mov eax, [esp+0x20]
        mov dwShotArguments[28], eax
        pushad
    }
    if (dwShotArguments[0] != (DWORD)GamePool_FindPlayerPed())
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
    __asm mov dwShotArguments, eax
    __asm pushad
    if (dwShotArguments[0] != (DWORD)GamePool_FindPlayerPed())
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

// 0x000a56b0
BYTE BuildCacheOfCameraCollision_Hook(const GameColSphere* first, const GameColSphere* second)
{
    sphCollisionFirst = *first;
    sphCollisionSecond = *second;
    byteCollisionResult = 0;
    // clang-format off
    __asm {
        push second
        push first
        mov edx, 0x41ac40
        call edx
        mov byteCollisionResult, al
        pop edx
        pop edx
    }
    // clang-format on
    if (second->centre.X > 3000.0f || second->centre.X < -3000.0f || second->centre.Y > 3000.0f || second->centre.Y < -3000.0f)
    {
        if (pNetGame && !byteCollisionResult && pNetGame->GetObjectPool()->TestCollisionShapes(&sphCollisionFirst, &sphCollisionSecond))
            byteCollisionResult = 1;
        if (pDebugScriptObjects && !byteCollisionResult && pDebugScriptObjects->TestCollisionShapes(&sphCollisionFirst, &sphCollisionSecond))
            byteCollisionResult = 1;
        if (pNetGame && !pNetGame->m_byteDisableVehicleCollisions && !byteCollisionResult &&
            pNetGame->GetVehiclePool()->TestCollisionShapes(&sphCollisionFirst, &sphCollisionSecond))
            byteCollisionResult = 1;
    }
    return byteCollisionResult;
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

// 0x000a5870
__declspec(naked) void CAutomobile_ProcessEntityCollision_Hook()
{
    __asm {
        mov pContactThis, ecx
        mov edx, [esp]
        mov dwContactReturn, edx
        mov edx, [esp+4]
        mov pContactOther, edx
        pushad
    }
    if (pNetGame && pNetGame->m_byteDisableVehicleCollisions && pContactThis && pContactOther &&
        pContactOther->nModelIndex >= 400 && pContactOther->nModelIndex <= 611 && pContactThis->pDriver &&
        pContactOther->pDriver)
    {
        __asm popad
        __asm mov eax, 0
        __asm ret 8
    }
    __asm popad
    __asm mov edx, 0x6ace70
    __asm jmp edx
}

// 0x000a5910
__declspec(naked) void CBike_ProcessEntityCollision_Hook()
{
    __asm {
        mov pContactThis, ecx
        mov edx, [esp]
        mov dwContactReturn, edx
        mov edx, [esp+4]
        mov pContactOther, edx
        pushad
    }
    if (pNetGame && pNetGame->m_byteDisableVehicleCollisions && pContactThis && pContactOther &&
        pContactOther->nModelIndex >= 400 && pContactOther->nModelIndex <= 611 && pContactThis->pDriver &&
        pContactOther->pDriver)
    {
        __asm popad
        __asm mov eax, 0
        __asm ret 8
    }
    __asm popad
    __asm mov edx, 0x6bdea0
    __asm jmp edx
}

// 0x000a59b0
__declspec(naked) void CMonsterTruck_ProcessEntityCollision_Hook()
{
    __asm {
        mov pContactThis, ecx
        mov edx, [esp]
        mov dwContactReturn, edx
        mov edx, [esp+4]
        mov pContactOther, edx
        pushad
    }
    if (pNetGame && pNetGame->m_byteDisableVehicleCollisions && pContactThis && pContactOther &&
        pContactOther->nModelIndex >= 400 && pContactOther->nModelIndex <= 611 && pContactThis->pDriver &&
        pContactOther->pDriver)
    {
        __asm popad
        __asm mov eax, 0
        __asm ret 8
    }
    __asm popad
    __asm mov edx, 0x6c8ae0
    __asm jmp edx
}

// 0x000a5a50
__declspec(naked) void CPhysical_ProcessEntityCollision_Hook()
{
    __asm {
        mov pContactThis, ecx
        mov edx, [esp]
        mov dwContactReturn, edx
        mov edx, [esp+4]
        mov pContactOther, edx
        pushad
    }
    if (pNetGame && pNetGame->m_byteDisableVehicleCollisions && pContactThis && pContactOther &&
        pContactOther->nModelIndex >= 400 && pContactOther->nModelIndex <= 611 && pContactThis->pDriver &&
        pContactOther->pDriver)
    {
        __asm popad
        __asm mov eax, 0
        __asm ret 8
    }
    __asm popad
    __asm mov edx, 0x546d00
    __asm jmp edx
}

// 0x000a5af0
__declspec(naked) void CVehicle_UsesSiren_Hook()
{
    if (dwSirenOnce)
    {
        dwSirenOnce = 0;
        __asm mov al, 1
        __asm ret
    }
    __asm {
        mov pSirenVehicle, ecx
        mov edx, 0x6d8470
        call edx
        mov byteSirenResult, al
    }
    if (!byteSirenResult)
    {
        __asm pushad
        if (pNetGame && pNetGame->GetVehiclePool())
        {
            wSirenVehicleId = pNetGame->GetVehiclePool()->FindIDFromGtaPtr(pSirenVehicle);
            if (wSirenVehicleId != 0xffff && pNetGame->GetVehiclePool()->GetAt(wSirenVehicleId)->HasSiren())
                byteSirenResult = 1;
        }
        __asm popad
    }
    __asm mov al, byteSirenResult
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
        mov dwAudioArgument0,edx
        mov edx,[esp+8]
        mov dwAudioArgument1,edx
    }
    // clang-format on
    dwAudioSavedState = *(DWORD*)0xb72914;
    if (pGame && (*(BYTE**)pGame)[4])
        *(DWORD*)0xb72914 = 1;
    // clang-format off
    __asm {
        push dwAudioArgument1
        push dwAudioArgument0
        mov edx,0x505a00
        call edx
    }
    // clang-format on
    *(DWORD*)0xb72914 = dwAudioSavedState;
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
DWORD __cdecl NodeNameStreamRead_Hook(void* stream, DWORD nameLength, void* object)
{
    DWORD result = 0;
    if (nameLength >= 24)
    {
        if (pGame)
        {
            _snprintf(szFrameNodeError, 256, "SA-MP: FrameNode name was too long (%u). SA-MP must exit.", nameLength);
            ShowWindow((*(HWND*)0x00c97c1c), SW_MINIMIZE);
            MessageBoxA(0, szFrameNodeError, "SA-MP", MB_ICONWARNING);
        }
        // clang-format off
        __asm mov esp,0
        __asm int 3
        // clang-format on
    }
    // clang-format off
    __asm {
        push object
        push nameLength
        push stream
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
DWORD __cdecl RpGeometry2dEffectStreamRead_Hook(void* stream, DWORD dataLength, void* object)
{
    DWORD result = 0;
    if (bCustomStreamRead)
    {
        pStreamBuffer = calloc(1, dataLength);
        GameReadStream(stream, pStreamBuffer, dataLength);
        GameParseStreamData(pStreamBuffer, dataLength, object);
        if (pStreamBuffer)
        {
            free(pStreamBuffer);
            pStreamBuffer = 0;
        }
        return (DWORD)stream;
    }
    // clang-format off
    __asm {
        push object
        push dataLength
        push stream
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

// 0x000a5d20
__declspec(naked) void CWorld_ProcessVerticalLine_Hook()
{
    // clang-format off
    __asm { mov eax,[esp]
        mov dwRequestModelReturn,eax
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
    InstallHook(0x4d3aa0, (DWORD)CAnimManager_AddAnimation_Hook, 0x4d3934, AddAnimation_HookJmpCode, 10);
    InstallHook(0x4d4610, (DWORD)CAnimManager_BlendAnimation_Hook, 0x4d4609, BlendAnimation_HookJmpCode, 7);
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
    InstallHook(0x738f3a, (DWORD)CProjectileInfo_Update_Hook, 0x738b1b, CProjectileInfo_Update_HookJmpCode, 6);
    InstallHook(0x738877, (DWORD)RemoveDetonatorProjectiles_Hook, 0x73885b, CWeapon__Satchel__Activate_HookJmpCode, 6);
    InstallHook(0x6a0050, (DWORD)CText_Get_Hook, 0x6a0043, GetText_HookJmpCode, 9);
    InstallCallHook(0x6fded6, (DWORD)PlateRasterCreate_Hook);
    if (iGtaVersion == 1)
    {
        InstallHook(0x7fb020, (DWORD)RwRasterDestroy_Hook, 0x59c721, RasterDestroy_HookJmpCode, 6);
        dwRasterDestroyReturn = 0x7fb026;
    }
    else
    {
        InstallHook(0x7fb060, (DWORD)RwRasterDestroy_Hook, 0x59c721, RasterDestroy_HookJmpCode, 6);
        dwRasterDestroyReturn = 0x7fb066;
    }
    InstallCallHook(0x6d0e7e, (DWORD)CVehicle_Render_Hook);
    GameWriteProtectedDword(0x866fa8, (DWORD)CObject_Render_Hook);
    InstallCallHook(0x586c0a, (DWORD)FindPlayerSpeed_Hook);
    InstallHook(0x538090, (DWORD)CFileLoader_LoadObjectInstance_Hook, 0x538084, LoadObject_HookJmpCode, 7);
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
    InstallHook(0x5534b0, (DWORD)CRenderer_AddEntityToRenderList_Hook, 0x5534a6, RenderList_HookJmpCode, 9);
    InstallCallHook(0x5342f9, (DWORD)RenderRoadsignAtomic_Hook);
    InstallHook(0x4b35a0, (DWORD)CEventDamage_AffectsPed_Hook, 0x4b3433, DamageAffectsPed_HookJmpCode, 6);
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
    InstallHook(0x5674e0, (DWORD)CWorld_ProcessVerticalLine_Hook, 0x5674db, VerticalLine_HookJmpCode, 6);
    return;
}

// 0x000a6d30
void GameInstallModelInfoHook()
{
    InstallHook(0x4087ea, (DWORD)CStreaming_RequestModel_Hook, 0x4087d7, RequestModel_HookJmpCode, 6);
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
