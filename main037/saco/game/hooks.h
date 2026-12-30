#ifndef HOOKS_H
#define HOOKS_H

#include <windows.h>

class CPlayerPool;
class MATRIX4X4;
struct VECTOR;
struct PedBulletData;
struct ENTITY_TYPE;
struct PED_TYPE;
struct VEHICLE_TYPE;
struct GTA_CONTROLSET;
struct CAMERA_AIM;
class CVehicle;
class CVehiclePool;
struct GameDamageResponse;
struct GameObjectInstance;
struct GameCam;
struct GameProjectileInfo;
struct GameColSphere;
// 0x0018f624
extern CPlayerPool* pDamagePlayerPool;
// 0x00151afc
extern WORD wDamagePlayerId;
// 0x0018f628
extern ENTITY_TYPE* pVehicleDamageAttacker;
// 0x0018f62c
extern VEHICLE_TYPE* pVehicleDamageReceiver;
// 0x0018f630
extern DWORD dwVehicleDamageWord;
// 0x0018f634
extern DWORD dwVehicleDamageBlocked;
// 0x0018f638
extern DWORD dwVehicleDamageReturn;
// 0x0018f644
extern ENTITY_TYPE* pBulletHitEntity;
// 0x0018e590
extern PedBulletData BulletHitData;
// 0x0018e828
extern MATRIX4X4 matBulletInverse;
// 0x0018ea60
extern MATRIX4X4 matBulletOrtho;
// 0x0018f66c
extern DWORD dwShotArguments[8];
// 0x0018eb7c
extern VECTOR vecAdjustedShotPoint;
// 0x0018f648
extern DWORD dwShotLineResult;
// 0x000a4fa0
BOOL GameShouldBlockVehicleDamage(VEHICLE_TYPE* vehicle, ENTITY_TYPE* attacker, DWORD unused);
// 0x000a5170
void __stdcall GameRecordBulletHit(const VECTOR* origin, const VECTOR* target, const VECTOR* collision, void** entity);
// 0x000a5360
DWORD GameProcessShotLineOfSight(const VECTOR* origin, VECTOR* target, void* collision, void** entity, DWORD buildings, DWORD vehicles, DWORD peds, DWORD objects, DWORD dummies,
                                 DWORD seeThrough, DWORD cameraIgnore, DWORD shootThrough);
// 0x000a5090
void CVehicle_InflictDamage_Hook();
// 0x000a5540
void CWeapon_FireInstantHitCall_Hook();
// 0x000a5600
void CWeapon_FireSniperCall_Hook();
// 0x000a5650
void CBulletInfo_AddBullet_Hook(DWORD creator, DWORD weapon, float x, float y, float z, float speedX, float speedY, float speedZ);
// 0x002ac9cc
extern DWORD dwGameLoop;
// 0x0018f56c
extern DWORD dwRasterDestroyReturn;
// 0x00151a10
extern BYTE AddAnimation_HookJmpCode[10];
// 0x00151a1c
extern BYTE BlendAnimation_HookJmpCode[7];
// 0x0015197c
extern BYTE TaskEnterVehicleDriver_HookJmpCode[7];
// 0x00151984
extern BYTE TaskExitVehicle_HookJmpCode[7];
// 0x00151994
extern BYTE CheatProcessHook_JmpCode[7];
// 0x0015198c
extern BYTE RadarTranslateColor_HookJmpCode[7];
// 0x001519b0
extern BYTE CGameShutdown_HookJmpCode[7];
// 0x001519b8
extern BYTE PedDamage_HookJmpCode[6];
// 0x001519e8
extern BYTE CProjectileInfo_Update_HookJmpCode[6];
// 0x001519f0
extern BYTE CWeapon__Satchel__Activate_HookJmpCode[6];
// 0x001519d4
extern BYTE GetText_HookJmpCode[9];
// 0x00151a34
extern BYTE RasterDestroy_HookJmpCode[6];
// 0x00151a3c
extern BYTE LoadObject_HookJmpCode[7];
// 0x00151a44
extern BYTE RenderList_HookJmpCode[9];
// 0x00151a50
extern BYTE DamageAffectsPed_HookJmpCode[6];
// 0x00151a68
extern BYTE VerticalLine_HookJmpCode[6];
// the hooks are naked, void() is only there to take the address:
// do not call them from C++
// 0x000a2200
void CTimer_GetCurrentTimeInCycles_Hook();
// 0x000a22c0
void CHud_DrawRadar_Hook();
// 0x000a22f0
void CHud_DrawCrossHairs_Hook();
// 0x000a2370
void CWorld_ProcessPedsAfterPreRender_Hook();
// 0x000a23a0
void CCamera_Process_Hook();
// 0x000a23d0
void Idle_Hook();
// 0x000a26d0
void CPlayerPed_ProcessControl_Hook();
// 0x000a29d0
void CCivilianPed_ProcessControl_Hook();
// 0x000a2ab0
void CPed_GetWeaponSkill_Hook();
// 0x000a2b50
void TaskUseGun_SetPedPosition_Hook();
// 0x000a2e70
void AllVehicles_ProcessControl_Hook();
// 0x000a33c0
void VehicleHorn_Hook();
// 0x000a3580
void TaskEnterVehicleDriver_Hook();
// 0x000a35e0
void TaskExitVehicle_Hook();
// 0x000a37a0
void CRadar_GetRadarTraceColour_Hook();
// 0x000a37c0
void CCheat_AddToCheatString_Hook();
// 0x000a3800
void CGame_Shutdown_Hook();
// 0x000a3a70
void PedDamage_Hook();
// 0x000a3ac0
void CCamera_CamShake_Sniper_Hook();
// 0x000a3ad0
void CWeapon_TakePhotograph_Hook();
// 0x000a3b00
void CTrain_ProcessControl_Derailment_Hook();
// 0x000a3b20
void CAnimManager_UncompressAnimation_Hook();
// 0x000a3b90
void CPed_Render_Hook();
// 0x000a3c60
void ZoneOverlay_Hook();
// 0x000a3c80
void PlayerWalk_Hook();
// 0x000a3ca0
void PickUpPickup_Hook();
// 0x000a3ce0
void CProjectileInfo_Update_Hook();
// 0x000a3d20
void RemoveDetonatorProjectiles_Hook();
// 0x000a3d90
void CText_Get_Hook();
// 0x000a3e50
void CPlayerPed_ProcessCollision_Hook();
// 0x000a3ec0
void AddPoliceAudioEvent_Hook();
// 0x000a3f30
void CAnimManager_AddAnimation_Hook();
// 0x000a3fe0
void CAnimManager_BlendAnimation_Hook();
// 0x000a4190
void RwRasterDestroy_Hook();
// 0x000a4280
void PlateRasterCreate_Hook();
// 0x000a42c0
void CVehicle_Render_Hook();
// 0x000a42d0
void CObject_Render_Hook();
// 0x000a46b0
void CWorld_ProcessAttachedEntities_Hook();
// 0x000a4770
void FindPlayerSpeed_Hook();
// 0x000a47d0
void CFileLoader_LoadObjectInstance_Hook();
// 0x000a4850
void CObject_CreateRwObject_Hook();
// 0x000a48c0
void CEntity_DeleteRwObject_Hook();
// 0x000a4960
void CEscalator_Update_Hook();
// 0x000a49d0
void CAutomobile_BreakTowLink_Hook();
// 0x000a4c30
void CPhysical_PositionAttachedEntity_Hook();
// 0x000a4df0
void CRenderer_RenderEverythingBarRoads_Hook();
// 0x000a4e30
void CRenderer_RenderFadingInEntities_Hook();
// 0x000a4e70
void CRenderer_AddEntityToRenderList_Hook();
// 0x000a5100
void CEventDamage_AffectsPed_Hook();
// 0x000a5150
void RenderRoadsignAtomic_Hook();
// 0x000a56b0
BYTE BuildCacheOfCameraCollision_Hook(const GameColSphere* first, const GameColSphere* second);
// 0x000a5820
void CheckCameraCollisionVehicles_Hook();
// 0x000a5850
void CameraToIgnoreThisObject_Hook();
// 0x000a5870
void CAutomobile_ProcessEntityCollision_Hook();
// 0x000a5910
void CBike_ProcessEntityCollision_Hook();
// 0x000a59b0
void CMonsterTruck_ProcessEntityCollision_Hook();
// 0x000a5a50
void CPhysical_ProcessEntityCollision_Hook();
// 0x000a5af0
void CVehicle_UsesSiren_Hook();
// 0x000a5b90
void WeatherAudio_UpdateParameters_Hook();
// 0x000a5d20
void CWorld_ProcessVerticalLine_Hook();
// 0x000a5d80
void InstallHook(DWORD address, DWORD function, DWORD storage, const BYTE* jumpCode, int size);
// 0x000a5e30
void GamePrepareHooks();
// 0x000a6020
void GameInstallHooks();
// 0x000a5bf0
void CStreaming_RequestModel_Hook();
// 0x000a6d30
void GameInstallModelInfoHook();
// 0x00151a60
extern BYTE RequestModel_HookJmpCode[6];

// 0x000a4200
void GameReleaseCachedRasterBuffer();

// 0x000a2690
void GameDisablePedRemoteCall();
// 0x000a26b0
void GameRestorePedRemoteCall();

// 0x000a5d40
void GameWriteProtectedDword(DWORD address, DWORD value);
// 0x000a5df0
void InstallCallHook(DWORD address, DWORD function, BYTE code = 0xe8);

// 0x000a22a0
void GameRestoreHudDraw();
// 0x000a2630
void GameDisablePedControlCalls();
// 0x000a2650
void GameRestorePedControlCalls();
// 0x000a3780
void GetNewVehicleDependingOnCarModel_Hook();
// 0x000a37e0
void RwCameraSetFarClipPlane_Hook();
// 0x000a3b40
void IsAlreadyRunning_Hook();
// 0x000a3d50
void CPointRoute_From_Hook();
// 0x000a3d70
void ProcessCommands500To599_Hook();
// 0x000a3e40
void Rand_Hook();
// 0x000a4240
void* GameAllocateHookBuffer();
// 0x000a4c10
void CTimer_UpdateVariables_Hook();
// 0x000a4c90
void CMessages_Display_Hook();
// 0x000a4cb0
void TaskUseGun_SetMoveAnim_Hook();
// 0x000a4170
void CVehicleModelInfo_SetClump_Hook();
// 0x000a48a0
void CObject_Destructor_Hook();
// 0x0018f4d0
extern DWORD bAllowVehicleCreation;
// 0x0018eb2c
extern DWORD dwRandomReturn;
// 0x0018e8b8
extern DWORD dwSetClumpReturn;
// 0x0018f5c8
extern DWORD dwDestroyedObject;

// 0x0011ebe4
extern const char szPedSayFormat[];
// 0x0011ec04
extern const char szGamepadAimFormat[];
// 0x00151aac
extern DWORD dwAnimationContinueC;
// 0x00151ab0
extern DWORD dwAnimationContinueD;
// 0x00151ab4
extern WORD wAnimationIndex;
// 0x00151ac4
extern WORD wLightsVehicleId;
// 0x0018e540
extern DWORD dwTargetVectorCamera;
// 0x0018e544
extern DWORD dwSayParam5;
// 0x0018e564
extern DWORD dwFirePosition;
// 0x0018e588
extern DWORD dwUseGunSavedValue;
// 0x0018e58c
extern DWORD dwEventType;
// 0x0018e5c4
extern DWORD dwOpenDoorIndex;
// 0x0018e5d8
extern DWORD dwOpenDoorRatio;
// 0x0018e800
extern VECTOR vecAimRayTarget;
// 0x0018e814
extern DWORD dwFireMuzzle;
// 0x0018e818
extern DWORD dwTargetVectorSource;
// 0x0018e86c
extern DWORD dwFireOrigin;
// 0x0018e874
extern DWORD dwTargetVectorOriginY;
// 0x0018e8c8
extern DWORD dwSayParam1;
// 0x0018e8d4
extern DWORD dwFireTargetEntity;
// 0x0018e924
extern DWORD dwTargetVectorTarget;
// 0x0018e928
extern DWORD dwSayParam6;
// 0x0018ea40
extern VECTOR vecAimRayOrigin;
// 0x0018eaa0
extern DWORD dwTargetVectorOriginX;
// 0x0018eaa4
extern float fSayParam3;
// 0x0018eaa8
extern DWORD dwOpenDoorReturn;
// 0x0018eab0
extern DWORD dwMat;
// 0x0018eb1c
extern DWORD dwAnimationHierarchy;
// 0x0018eb70
extern DWORD dwTargetVectorOriginZ;
// 0x0018eb78
extern DWORD dwOpenDoorComponent;
// 0x0018eb8c
extern DWORD dwEventHandler;
// 0x0018f33c
extern DWORD dwSayParam4;
// 0x0018f340
extern DWORD dwSayParam2;
// 0x0018f34c
extern DWORD dwFireTarget;
// 0x0018f350
extern DWORD dwDataParam;
// 0x0018f354
extern DWORD dwOpenDoorPlaySound;
// 0x0018f360
extern DWORD dwTargetVectorRange;
// 0x0018f368
extern DWORD dwFireFlag;
// 0x0018f37c
extern DWORD dwUseGunResult;
// 0x0018f558
extern DWORD dwAnimationAssociation;
// 0x0018f55c
extern DWORD dwAnimationKey;
// 0x0018f594
extern PED_TYPE* pOpenDoorPed;
// 0x0018f598
extern VEHICLE_TYPE* pLightsBackend;
// 0x0018f59c
extern CVehiclePool* pLightsVehiclePool;
// 0x0018f5a0
extern CVehicle* pLightsVehicle;
// 0x0018f5e4
extern DWORD dwFireEntity;
// 0x0018f658
extern DWORD dwLockOnPed;
// 0x0018f65c
extern VECTOR* pAimingTarget;
// 0x0018f660
extern DWORD dwAimingCamera;
// 0x000a2cd0
void TaskUseGun_ProcessPed_Hook();
// 0x000a3b60
void ComputeEventResponseTask_Hook();
// 0x000a3bc0
void CPed_Say_Hook();
// 0x000a3e70
void SetEnvironmentMapCB_Hook();
// 0x000a40a0
void CAnimManager_BlendAnimationHierarchy_Hook();
// 0x000a4110
void CAnimManager_AddAnimationAndSync_Hook();
// 0x000a43d0
void CAutomobile_OpenDoor_Hook();
// 0x000a4450
void CVehicle_GetVehicleLightsStatus_Hook();
// 0x000a4aa0
void CCamera_Find3rdPersonCamTargetVector_Hook();
// 0x000a4b20
void CWeapon_Fire_Hook();
// 0x000a4b80
void CWeapon_FireInstantHit_Hook();
// 0x000a5290
void CPlayerPed_FindWeaponLockOnTarget_Hook();
// 0x000a52d0
void CCamera_UpdateAimingCoors_Hook();

// 0x0018e878
extern MATRIX4X4 matAimOffset;
// 0x0018ead8
extern MATRIX4X4 matMounted;
// 0x00151ad4
extern DWORD dwVisibilityCamera[3];
// 0x00151ae0
extern BYTE byteRenderListRestoreA[22];
// 0x00151af8
extern WORD wRenderListRestoreB;
// 0x0018e548
extern DWORD dwOnFootAbortPriority;
// 0x0018e54c
extern DWORD dwAimOrientation;
// 0x0018e7e4
extern DWORD dwSavedRendererCamera[3];
// 0x0018e80c
extern GameCam* pAimCam;
// 0x0018e92c
extern DWORD dwAimSpeed;
// 0x0018eaac
extern DWORD dwConvertBuffer;
// 0x0018eb74
extern CAMERA_AIM* pAimCameraAim;
// 0x0018f338
extern DWORD dwAimSpeedWanted;
// 0x0018f344
extern DWORD dwConvertStream;
// 0x0018f348
extern DWORD dwVisibilityDistance;
// 0x0018f358
extern DWORD dwAimTarget;
// 0x0018f35c
extern DWORD dwAimReturn;
// 0x0018f364
extern DWORD dwOnFootAbortEvent;
// 0x0018f380
extern VEHICLE_TYPE* pAimVehicle;
// 0x0018f48c
extern DWORD dwOnFootTask;
// 0x0018f490
extern DWORD dwConvertModel;
// 0x0018f608
extern DWORD dwVisibilityWatchedEntity;
// 0x0018f60c
extern DWORD dwVisibilityEntity;
// 0x0018f610
extern DWORD dwVisibilityResult;
// 0x000a2d30
void TaskPlayerOnFoot_MakeAbortable_Hook();
// 0x000a2de0
void TaskPlayerOnFoot_ProcessPed_Hook();
// 0x000a4510
void CCam_ProcessAimWeapon_Hook();
// 0x000a4680
void CStreaming_ConvertBufferToObject_Hook();
// 0x000a4cc0
void CRenderer_SetupEntityVisibility_Hook();

// 0x0018f4c8
extern DWORD iRadarColor1;
// 0x0018f4cc
extern DWORD dwSavedCheatFn;
// 0x0018f4b0
extern PED_TYPE* dwCurPlayerActor;
// 0x0018f540
extern DWORD dwProjectile;
// 0x0018f544
extern GameProjectileInfo* dwProjectile_Pool_Entry;
// 0x0018f568
extern DWORD dwFreedBuffer;
// 0x00151ab8
extern DWORD dwKeepBuffer;
// 0x0018f560
extern DWORD dwCachedBuffer;
// 0x00151abc
extern DWORD dwAllocateFunction;
// 0x0018f570
extern DWORD dwSavedEsi;
// 0x0018f5c4
extern DWORD dwRenderReturn;
// 0x00151ac8
extern BYTE byteRenderRestore[3];
// 0x0018f5d4
extern DWORD dwSavedFontA;
// 0x0018f5d8
extern DWORD dwSavedFontB;

// 0x0018f504
extern DWORD dwHudScaleX;
// 0x0018f508
extern DWORD dwHudScaleY;
// 0x0018f50c
extern float fHudWidth;
// 0x0018f510
extern float fHudHeight;
// 0x00151a6e
extern BYTE byteHudAspectFix;
// 0x0011c728
// 0x002aca6c
extern DWORD dwFogEnabled;
// 0x002aca70
extern DWORD gDisableAllFog;
// 0x0018e560
extern PED_TYPE* _pPlayer;
// 0x0018e8e0
extern MATRIX4X4 matSaved;
// 0x0018eab4
extern VECTOR vecSavedSpeed;
// 0x0018f52c
extern DWORD _dwVehicleParams;
// 0x0018f530
extern DWORD _dwAudioClass;
// 0x0018eb24
extern VEHICLE_TYPE* _pHornVehicle;
// 0x0018f534
extern BYTE _byteSavedControlFlags;
// 0x0018f4c4
extern DWORD dwRetAddr;
// 0x0018e584
extern DWORD* pAnimationClump;
// 0x0018f548
extern DWORD dwAnimationGroup;
// 0x0018f54c
extern DWORD dwAnimationId;
// 0x0018f550
extern DWORD dwAnimationBlend;
// 0x0018eb90
extern PED_TYPE* pAnimationPed;
// 0x0018eb88
extern DWORD* pAnimationLocalClump;
// 0x0018f4ec
extern DWORD dwAnimationType;
// 0x0018f4f0
extern DWORD dwQueuedAnimationGroup;
// 0x0018f4f4
extern DWORD dwQueuedAnimationId;
// 0x0018f4f8
extern DWORD dwQueuedAnimationBlend;
// 0x00151aa4
extern DWORD dwAnimationContinueA;
// 0x00151aa8
extern DWORD dwAnimationContinueB;
// 0x0018f5cc
extern ENTITY_TYPE* pRenderObject;
// 0x00151acc
extern BYTE byteObjectRestore[5];
// 0x0018f5b4
extern GameObjectInstance* pMarker;
// 0x0018f5b8
extern DWORD dwMarkerArgument;
// 0x0018f5bc
extern DWORD dwSuppressAllMarkers;
// 0x000a2220
void GamePrepareHudDraw();
// 0x000c5400
void SetupD3DFog(DWORD enabled);

// 0x0018f514
extern BYTE byteCameraHudPrepared;
// 0x0018f6a8
extern DWORD dwAudioSavedState;
// 0x0018f6ac
extern DWORD dwAudioArgument0;
// 0x0018f6b0
extern DWORD dwAudioArgument1;

// 0x00151964
extern WORD* wCameraMode2;
// 0x0018f4ac
extern BYTE byteInternalPlayer;
// 0x0018f4b4
extern BYTE byteCurPlayer;
// 0x0018f4c0
extern DWORD dwSavedEcx;
// 0x0018f51c
extern DWORD dwWeaponResult;
// 0x0018f520
extern DWORD dwRestoreSkills;
// 0x0018f524
extern DWORD dwLocalPedControl;
// 0x0018f528
extern DWORD dwRestoreKeys;
// 0x0018ea58
extern BYTE byteSavedCameraMode;
// 0x0018e5c8
extern WORD wSavedCameraMode2;
// 0x0018e810
extern DWORD call_addr;
// 0x0018e8d0
extern VEHICLE_TYPE* _pVehicle;
// 0x0018ea54
extern DWORD vtbl;
// 0x0018e934
extern GTA_CONTROLSET* pGcsKeys;
// 0x0018e938
extern BYTE byteSaveControlFlags;
// 0x0018eb20
extern float fVehicleLean;
// 0x0018e8cc
extern float fVehicleLeanTarget;
// 0x002a9a44
extern int iVehicleModel;
// 0x002a9a48
extern VEHICLE_TYPE* pLinkedVehicle;
// 0x002a9a4c
extern float fVehicleDistanceSquared;
// 0x002a9da0
extern MATRIX4X4* pLocalPedMatrix;
// 0x002a9da4
extern MATRIX4X4* pVehicleMatrix;
// 0x0011f5dc
// 0x000b3f60
BYTE __stdcall FindPlayerNumFromPedPtr(PED_TYPE* ped);
// 0x000b4410
BOOL __stdcall GameIsTrainVehicle(ENTITY_TYPE* vehicle);
// 0x000b4460
BOOL __stdcall GameHasOccupiedLinkedVehicle(VEHICLE_TYPE* vehicle);
// 0x000b6490
BOOL __stdcall GameIsVehicleInStreamingArea(ENTITY_TYPE* vehicle);

class CObjectPool;
// 0x0018de44
extern CObjectPool* pDebugScriptObjects;
class CVehicle;
class CVehiclePool;
class CObject;
struct VECTOR;
// 0x0018e7f8
extern DWORD dwParam1;
// 0x0018e5cc
extern const char* szGotText;
// 0x0018f5a8
extern VECTOR vecPassengerCameraPosition;
// 0x0018e580
extern VEHICLE_TYPE* pTrailerBackend;
// 0x0018e7fc
extern CVehiclePool* pTrailerPool;
// 0x0018e7f0
extern WORD wTrailerId;
// 0x0018f5e0
extern CVehicle* pTrailerVehicle;
// 0x0018f600
extern DWORD dwObjectSavedStack;
// 0x0018f5f8
extern ENTITY_TYPE* pObjectBackend;
// 0x0018f604
extern DWORD dwObjectResult;
// 0x0018f5fc
extern CObject* pObjectRotationWrapper;
// 0x0018f614
extern CObjectPool* pObjectDrawPool;
// 0x0018f618
extern ENTITY_TYPE* pObjectDrawBackend;
// 0x0018f578
extern CObject* pObjectDrawWrapper;
class CPlayerPool;
class CRemotePlayer;
struct GameColSphere;
// 0x0018f580
extern DWORD dwMaterialReturn;
// 0x0018f574
extern ENTITY_TYPE* pMaterialBackend;
// 0x0018f57c
extern CPlayerPool* pMaterialPlayerPool;
// 0x0018f5a4
extern DWORD dwSurfingIndex;
// 0x0018e7f4
extern CRemotePlayer* pSurfingRemote;
// 0x0018eac0
extern GameColSphere sphCollisionFirst;
// 0x0018e56c
extern GameColSphere sphCollisionSecond;
// 0x0018f68c
extern BYTE byteCollisionResult;
// 0x0011ec3c

// 0x0018f690
extern VEHICLE_TYPE* pContactThis;
// 0x0018f694
extern VEHICLE_TYPE* pContactOther;
// 0x0018f698
extern DWORD dwContactReturn;
// 0x0018f69c
extern VEHICLE_TYPE* pSirenVehicle;
// 0x0018f6a0
extern BYTE byteSirenResult;
// 0x0018f6a4
extern DWORD dwSirenOnce;
// 0x00151b0c
extern WORD wSirenVehicleId;
// 0x0018f63c
extern DWORD dwDamageEvent;
// 0x0018f640
extern PED_TYPE* pDamageEventPed;

// 0x002aca50
extern DWORD dwOrgRwSetState;

// 0x002aca54
extern DWORD dwSetStateCaller;

// 0x002aca58
extern DWORD dwSetStateOption;

// 0x002aca5c
extern DWORD dwSetStateParam;

// 0x000c54c0
void HookRwRenderStateSet();

// 0x000c5450
void ClientRenderStateHook();

class CLocalPlayer;
// 0x0018e8c0
extern float fHealth;
// 0x0018f378
extern CPlayerPool* pTempPlayerPool;
// 0x00151970
extern WORD wTempPlayerID;
// 0x0018e824
extern CRemotePlayer* pTempRemotePlayer;
// 0x00151a70
extern BYTE bytePatchPedRot[6];
// 0x00151a88
extern BYTE bytePatchPedRot4[6];
// 0x00151a90
extern BYTE bytePatchRemotePed[5];
// 0x000a2530
void GameRunPedControlBackend();
// 0x000a3430
BOOL NotifyEnterVehicle();
// 0x000a3910
BOOL __stdcall GameNotifyPedDamage(GameDamageResponse* damage, PED_TYPE* ped);
// 0x0018f4a8
extern DWORD bIgnoreNextExit;
// 0x0018e550
extern DWORD TaskPtr;
// 0x0018e5d4
extern CVehiclePool* pVehiclePool;
// 0x0018e568
extern WORD VehicleID;
// 0x0018e868
extern CVehicle* pExitVehicle;
// 0x0018eb18
extern CLocalPlayer* pLocalPlayer;
// 0x0018eb30
extern MATRIX4X4 matExit;
// 0x00151aa0
extern DWORD dwExitTaskArgument;
// 0x0011c65c
// 0x0018e5bc
extern DWORD dwShutDownTick;
// 0x0018f538
extern GameDamageResponse* pDamageResponse;
// 0x0018f53c
extern PED_TYPE* pDamagePed;
// 0x000a3840
WORD GameResolveDamagePlayer(void* entity);
// 0x000a38e0
WORD GameResolveDamageActor(void* entity);
// 0x0018e81c
extern CVehicle* pVehicleClass;

// 0x000a5b80
void GameUpdateWeather();

#endif // HOOKS_H
