#ifndef SAMP_RECOVERED_PED_H
#define SAMP_RECOVERED_PED_H
#include "game/entity.h"
#include "game/scripting.h"

#include <static_assert.h>

struct CAMERA_AIM;
BYTE __stdcall GameGetLocalPlayerCameraMode();
BYTE __stdcall GameGetPlayerCameraMode(BYTE player);
void __stdcall GameSetPlayerCameraExtZoom(BYTE player, float zoom, float aspect);
void __stdcall GameSetPlayerCameraMode(BYTE mode, BYTE player);
class CObject;

#pragma pack(push, 1)
// Observed firing-data extent; the first DWORD is not copied by CPlayerPed::SetBulletData.
struct PedBulletData
{
    DWORD unknown0;
    VECTOR origin, target, offset;
    ENTITY_TYPE* entity;
};
STATIC_ASSERT(sizeof(PedBulletData) == 44);
struct PedAccessoryState
{
    int model, bone;
    VECTOR offset, rotation, scale;
    DWORD materialColor1, materialColor2;
};
STATIC_ASSERT(sizeof(PedAccessoryState) == 52);
// samp.dll vtable RVA: 0x0011f24c
class CPlayerPed : public CEntity
{
public:
    // 0x000ab670
    PedBulletData* GetBulletData();

    // 0x000acd70
    WORD GetCurrentWeaponTotalAmmo();
    // 0x000b0ef0
    void ProcessCameraAimMarker();

    // 0x000ade70
    void ProcessVehicleHorn();
    // 0x000ae050
    void SetWeaponSkill(int skill, WORD value);
    // 0x000ae130
    void UpdateClumpAnimations(float timeStep, DWORD onScreen);
    // 0x000ae1d0
    BYTE* GetControlFlags();
    // Descriptive distance between mapped bone slots5 and6; result remains in ST0.
    // 0x000ae960
    float GetArmBoneDistance();
    // 0x000aee80
    void SetBulletData(PedBulletData* data);
    // 0x000af390
    void GiveWeapon(int weapon, int ammo);
    // 0x000afa60
    void EnableGoggles();
    // Returns the raw GTA hit entity; the output stays untouched on a miss.
    // 0x000af490
    void* GetAimHit(VECTOR* position);
    // 0x000af870
    void GetCameraAimRay(VECTOR* origin, VECTOR* target);
    // 0x000b0ce0
    void* GetCameraAimHit(VECTOR* position);
    // Preserves native publication/clearing of shared firing context; always returns TRUE.
    // 0x000af670
    BOOL FireWeapon();
    // 0x000aeb90
    void DrawBoneIds();
    // 0x000aec20
    void DrawMappedBoneIds();
    // 0x000aecf0
    void DrawAnimationFrameIds();
    // 0x000aedf0
    void UpdateAndDrawBoneIds();
    // 0x000b0d90
    void ProcessAimMarker();
    // 0x000afb10
    void ClearAimTarget();
    // Opaque task fields, not an established complete GTA animation-task class.
    // 0x000ae1f0
    DWORD PackAnimationTask(const void* task);
    // 0x000ae2a0
    DWORD PackQueuedAnimation();
    // 0x000ae2e0
    void* FindAnimationTask();
    // 0x000ae390
    DWORD GetPackedAnimation();
    // 0x000ae3d0
    void ApplyPackedAnimation(DWORD packed);
    // 0x000ae560
    int GetBoneId(int bone);
    // Raw hierarchy field +0; higher-level flag meaning is not assumed.
    // 0x000ae590
    DWORD GetBoneHierarchyFlags();
    // 0x000ae890
    void UpdateBoneMatrices();
    // Descriptive backend-name accessor, distinct from the global shopping subsection.
    // 0x000adf30
    const char* GetShoppingName();
    // 0x000adf80
    void SetShoppingName(const char* name);
    // 0x000aeae0
    void GetAimOffsetMatrix(MATRIX4X4* matrix);
    // Native always returns TRUE; invalid output/backend paths are not repaired.
    // 0x000af5c0
    BOOL GetWeaponAimOffsets(BOOL alternate, VECTOR* position, VECTOR* weaponOffsetOut);
    // Descriptive task-state name; original numeric return categories retained.
    // 0x000ac1f0
    int GetVehicleTransitionTaskState();
    // 0x000ac260
    BOOL HasTaskType704();
    // 0x000ac2b0
    BOOL IsDucking();
    // 0x000ac2e0
    void ClearTasksIfOnFoot();
    // 0x000ac340
    void ClearDuckingFlag();
    // 0x000ac830
    BOOL HasTaskType211();
    // 0x000ac870
    BOOL IsFighting();
    // 0x000ac8b0
    BOOL HasTaskType208();
    // Raw backend +500 or wrapper +2e6 gate; existing field names retained.
    // 0x000aca20
    BOOL HasAimTarget();
    // 0x000aca50
    BOOL Stub000aca50();
    // 0x000adbc0
    void Stub000adbc0(int, int, int);
    // 0x000aca70
    void SetCarrying(DWORD state);
    // 0x000acab0
    void ProcessCarrying();
    // Preserves the full state DWORD, not only a normalized BOOL.
    // 0x000acb20
    void SetCuffed(DWORD state);
    // 0x000acb40
    void ProcessCuffed();
    // 0x000acc50
    BOOL IsDoingDriveby();
    // 0x000acca0
    void StopDriveby();
    // 0x000ace20
    void SetMoney(int amount);
    // 0x000ad060
    void CheckParachuteWeapon();
    // 0x000ad640
    BOOL HasTaskType401();
    // 0x000adcb0
    DWORD GetFightingStyle();
    // 0x000ae0d0
    DWORD GetTransformedBonePosition(DWORD first, DWORD second);
    // 0x000ae120
    void ResetLocalControlWord();
    // 0x000ae160
    void ApplyClumpAnimation(int mode, DWORD first, DWORD second, DWORD third);
    // 0x000ae5e0
    int GetBoneCount();
    // 0x000ae630
    MATRIX4X4* GetBoneMatrices();
    // 0x000ae710
    void SetBoneMatrixById(const MATRIX4X4* matrix, int bone);
    // 0x000ae850
    void SetBoneMatrix(const MATRIX4X4* matrix, int bone);
    // 0x000aee20
    float GetRootPoseFactor();
    // 0x000afcb0
    void ProcessDancing();
    // 0x000afed0
    void GiveStuff(int type);
    // 0x000ac470
    BYTE FindDeathReasonAndResponsiblePlayer(WORD* killer);
    // 0x000acbb0
    BOOL StartPassengerDriveByMode();
    // 0x000acdf0
    void SetAnimationSet(const char* name);
    // 0x000ad0f0
    BOOL OpenParachute();
    // 0x000ad240
    void ProcessParachuteEvent(const char* name);
    // 0x000ab900
    BOOL IsOnScreen();
    // 0x000ad5a0
    void* GetGtaContactEntity();
    // 0x000ad5b0
    void* GetGtaContactVehicle();
    // 0x000141e0
    void SetCameraMode(BYTE mode)
    {
        GameSetPlayerCameraMode(mode, m_bytePlayerNumber);
    }
    // 0x00014200
    void SetCameraExtendedZoom(float zoom, float aspect)
    {
        GameSetPlayerCameraExtZoom(m_bytePlayerNumber, zoom, aspect);
    }
    // 0x00002d00
    BYTE GetCameraMode()
    {
        if (!m_bytePlayerNumber)
            return GameGetLocalPlayerCameraMode();
        return GameGetPlayerCameraMode(m_bytePlayerNumber);
    }

    BOOL m_iCellPhoneEnabled;
    BOOL m_bAccessorySlotState[10];
    PedAccessoryState m_AccessoryInfo[10];
    CObject* m_pAccessoryObjects[10];
    // Raw backend accessor; name follows0.2x; class binding inferred from verified2A4 layout and adjacent accessory entry.
    // 0x00013570
    PED_TYPE* GetGtaActor()
    {
        return m_pPed;
    }
    void* GetGtaPed();
    PED_TYPE* m_pPed;
    DWORD unknown2a8, unknown2ac;
    BYTE m_bytePlayerNumber;
    BYTE unknown2b1[8];
    DWORD m_dwParachuteObject;
    DWORD m_dwPissParticlesHandle;
    DWORD m_dwStuffType, m_dwStuffObject, m_dwDrunkLevel, m_dwArrow;
    BYTE unknown2d1;
    BOOL m_iDanceState;
    int m_iDanceStyle, m_iLastDanceMove;
    BOOL m_bCuffed;
    BOOL m_bCarrying, m_bGoggles;
    BYTE unknown2ea[8];
    BOOL m_iPissingState;
    BYTE m_bJumpDisabled, m_bCrouchDisabled, m_bSprintDisabled;
    CObject* m_pAimMarker;
    PedBulletData m_BulletData;
    BOOL m_bHasBulletData;
    // 0x000ab690
    CPlayerPed();
    // 0x000b08e0
    CPlayerPed(BYTE player, int model, float x, float y, float z, float rotation);
    // 0x000ad9f0
    void ProcessDrunk();
    // 0x000aef40
    void SetKeys(WORD mask, WORD leftRight, WORD upDown);
    // 0x000af1d0
    WORD GetKeys(WORD* leftRight, WORD* upDown);
    // 0x000ad8a0
    BOOL ApplyStuff();
    // 0x000abeb0
    void PutDirectlyInVehicle(int vehicle, int seat);
    // 0x000add00
    void StartPissing();
    // 0x000ac030
    void EnterVehicle(int vehicle, BOOL passenger);
    // 0x000ac630
    void* GetFloor();
    // 0x000afbd0
    void SetDead();
    // 0x000acd10
    void ExtinguishFire();
    // 0x000ac3b0
    void TogglePlayerControllable(BOOL enabled);
    // 0x000acf60
    void SetInterior(BYTE interior, BOOL refresh);
    // 0x000ad770
    const char* GetDanceAnimForMove(int move);
    // 0x000ad5e0
    DWORD GetPedStat24();
    // 0x000ad5c0
    DWORD GetPedStatPrim();
    // 0x000ac6e0
    void* GetCurrentWeaponInfo();
    // 0x000abab0
    float GetTargetRotation();
    // 0x000ad6d0
    void StartDancing(int style);
    // 0x000acf20
    BOOL IsPerformingAnimation(const char* name);
    // 0x000ace50
    void ApplyAnimation(const char* name, const char* library, float speed, DWORD loop, DWORD lockX, DWORD lockY, DWORD freeze, int time);
    // 0x000afb50
    void SetModelIndex(int model);
    // 0x000ac100
    void ExitCurrentVehicle();
    // 0x000adde0
    void StopPissing();
    // 0x000abe20
    int GetVehicleSeatID();
    // 0x000af330
    void ShowMarker(DWORD color);
    // 0x000ad000
    void DestroyParachute();
    // 0x000abdc0
    float GetDistanceToEntity(CEntity* entity);
    // 0x000b0710
    void AddAccessory(int index, const PedAccessoryState* info);
    // 0x000aea50
    void DeleteAccessory(int index);
    // 0x000abb80
    void SetTargetRotation(float rotation);
    // 0x000abb30
    void ForceTargetRotation(float rotation);
    // 0x000ac980
    void StopJetpack();
    // 0x000ac780
    BOOL HasHandsUp();
    // 0x000adc20
    void DestroyCommandTask();
    // 0x000adbd0
    void ApplyCommandTask(const char* name, int p1, int p2, int p3, const VECTOR* p4, int p5, float p6, int p7, int p8, int p9);
    // 0x000ad550
    void SetAimZ(float value);
    // 0x000ac7e0
    void HoldItem(DWORD object);
    // 0x000ab920
    void SetImmunities(DWORD bullet, DWORD fire, DWORD explosion, DWORD collision, DWORD melee);
    // 0x000ac730
    void HandsUp();
    // 0x000ac930
    void StartJetpack();
    // 0x000abc30
    void ClearAllWeapons();
    // 0x000ae080
    DWORD GetBonePosition(int bone, VECTOR* position);
    // 0x000ad4d0
    void SetWeaponModelIndex(int weapon);
    // 0x000abd80
    BOOL HasAmmoForCurrentWeapon();
    // 0x000ad510
    float GetAimZ();
    // 0x000ad720
    void StopDancing();
    // 0x000ac9e0
    BOOL IsInJetpackMode();
    // 0x000ad600
    BOOL IsPerformingCustomAnim();
    // 0x000ab810
    BYTE GetCurrentAim();
    // Native forwarding entry to the existing internal camera-aim accessor.
    // 0x000ab840
    CAMERA_AIM* GetCameraAim();
    // 0x000afc80
    void SetAmmo(BYTE weapon, WORD ammo);
    // 0x000acdb0
    WEAPON_SLOT_TYPE* FindWeaponSlot(DWORD weapon);
    // 0x000aba30
    BOOL IsDead();
    // 0x000ac370
    void RestartIfWastedAt(const VECTOR* position, float rotation);
    // 0x000adf00
    void LoadShoppingDataSubsection(const char* name);
    // 0x000ab8d0
    void HideMarker();
    // 0x000adc70
    void ToggleCellphone(BOOL enabled);
    // 0x000aeab0
    BOOL GetAccessoryState(int index);
    // 0x000adcd0
    void SetFightingStyle(int style);
    // 0x000ad4a0
    void ResetDamageEntity();
    // 0x00013580
    CObject* GetAccessory(int index)
    {
        if (index < 0 || index >= 10 || !m_bAccessorySlotState[index])
            return 0;
        return m_pAccessoryObjects[index];
    }
    // 0x000715d0
    PedAccessoryState* GetAccessoryInfo(int index)
    {
        if (index < 0 || index >= 10 || !m_bAccessorySlotState[index])
            return 0;
        return &m_AccessoryInfo[index];
    }
    // 0x000ae680
    void GetBoneMatrixById(MATRIX4X4* out, int bone);
    // Accesses the backend bone table without bounds/null checks before forwarding.
    // 0x000ae810
    void GetBoneMatrix(MATRIX4X4* out, int bone);
    // Raw animation-frame quaternion; the bone index is unchecked.
    // 0x000ae7b0
    void* GetBoneQuaternion(int bone);
    // 0x000ae8b0
    void ApplyCarryPose();
    // 0x000b0360
    void ApplyCuffedPose();
    // 0x000b0e70
    void ProcessAnimationPose();
    // 0x000b0180
    void ProcessAccessories();
    // 0x000aeb60
    void* GetAimedPed();
    // 0x000abd30
    void RemoveWeaponWhenEnteringVehicle();
    // 0x000adee0
    const char* GetLoadedShoppingDataSubsection();
    // 0x000ab7f0
    void SetInitialState();
    // 0x000ab850
    void SetCurrentAim(const CAMERA_AIM* aim);
    // 0x000abd60
    WEAPON_SLOT_TYPE* GetCurrentWeaponSlot();
    // 0x000ad480
    BOOL IsOnGround();
    // 0x000aba70
    void SetActionTrigger(BYTE state);
    // 0x000ab9b0
    float GetArmour();
    // 0x000ab970
    float GetHealth();
    // 0x000ab8b0
    DWORD GetCurrentVehicleID();
    // 0x000aba10
    void SetStateFlags(DWORD flags);
    // 0x000ab9d0
    void SetArmour(float armour);
    // 0x000ab990
    void SetHealth(float health);
    // 0x000ab7d0
    void ResetPointers();
    // 0x000ab9f0
    DWORD GetStateFlags();
    // 0x000ad760
    BOOL IsDancing();
    // 0x000adbb0
    void SetDrunkLevel(DWORD level);
    // 0x000abc20
    VEHICLE_TYPE* GetGtaVehicle();
    // 0x000aba60
    BYTE GetActionTrigger();
    // 0x000ade60
    BOOL IsPissing();
    // 0x000ad890
    DWORD GetStuff();
    // 0x000adca0
    BOOL IsCellphoneEnabled();
    // 0x000b0ea0
    virtual ~CPlayerPed();
    // 0x000b0ba0
    void Destroy();
    // 0x000aea30
    BOOL HasAccessory();
    // 0x000b06b0
    void DeleteAllAccessories();
    // 0x000ad800
    void DropStuff();
    // 0x000ac190
    void RemoveFromVehicleAndPutAt(float x, float y, float z);
    // 0x000aba90
    BOOL IsInVehicle();
    // 0x000abbe0
    BOOL IsAPassenger();
    // 0x000adba0
    DWORD GetDrunkLevel();
    // Observed task-type test; does not establish a complete GTA task interface.
    // 0x000ac8f0
    BOOL HasTaskType268();
    // 0x000acb10
    BOOL IsCuffed();
    // 0x000aca60
    BOOL IsCarrying();
    // 0x000ab870
    BYTE GetCurrentWeapon();
    // 0x000abc80
    void SetArmedWeapon(DWORD weapon, BYTE direct);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CPlayerPed) == 0x32d);
STATIC_ASSERT(offsetof(CPlayerPed, m_pPed) == 0x2a4);
STATIC_ASSERT(offsetof(CPlayerPed, m_bytePlayerNumber) == 0x2b0);
// 0x002a9da8
extern PED_TYPE* g_gamePlayerPeds[210];
// 0x002aa0f0
extern BYTE g_gamePlayerControllerState[210][16];
// 0x000b3860
PED_TYPE* __stdcall GamePool_FindPlayerPed();
// 0x000b3f20
void __stdcall SetPlayerPedPtrRecord(BYTE player, PED_TYPE* ped);
// 0x000b3770
PED_TYPE* __stdcall GamePool_Ped_GetAt(int handle);
// 0x002a92a0
extern void* g_pedCommandTaskSnapshot;
// 0x0011f258
// 0x0018f4a4
extern DWORD g_pedVehicleEntryFlag;
// 0x002a92a4
extern DWORD g_pedDrunkVehicleTick;
// 0x001181c0
#endif

// 0x000b3dc0
BOOL __stdcall GameIsEntityOnScreen(void* backend);

// Opaque player flag table; factory-selected slots are2..209.
// Byte indices210..255 reach the verified adjacent gap/cache/ped storage.
// 0x002a9a50
extern DWORD g_gamePlayerFlags[210];
// 0x000b40c0
void __stdcall GameSetPlayerFlag(BYTE player, DWORD value);
// 0x0011eea0
extern const SCRIPT_COMMAND create_player;
// 0x0011eeb4
extern const SCRIPT_COMMAND create_actor_from_player;
// 0x0011f0e4
extern const SCRIPT_COMMAND set_actor_money;

// 0x0011f094
extern const SCRIPT_COMMAND set_actor_animation_set;

// 0x0011f030
extern const SCRIPT_COMMAND enter_passenger_driveby;

// 0x0011efa4
extern const SCRIPT_COMMAND g_pedBehaviorCreateObjectCommand;

// 0x0011f120
extern const SCRIPT_COMMAND g_pedBehaviorAttachCommand;

// 0x0011f134
extern const SCRIPT_COMMAND set_object_visible;

// 0x0011f170
extern const SCRIPT_COMMAND set_object_scaling;

// 0x0011f10c
extern const SCRIPT_COMMAND apply_object_animation;

// 0x0011efb8
extern const SCRIPT_COMMAND g_pedBehaviorEffectCommand;

// 0x0011a928

// 0x002a9280
extern char g_pedShoppingName[32];

// 0x0018f664
extern CPlayerPed* g_pedFiringContext;
// 0x0018f668
extern PedBulletData* g_pedFiringData;

// 0x000b3fd0
BYTE* __stdcall GameGetPlayerControlFlags(BYTE player);
// 0x000b3a20
int __stdcall GameGetWeaponModelIDFromWeaponID(int weapon);

// 0x000b3f00
void InitPlayerPedPtrRecords();
// Native has no bound check;210..255 reaches adjacent controller state.
// 0x000b3f50
PED_TYPE* __stdcall GameGetPlayerPedUnchecked(BYTE player);
// 0x000b3f90
void __stdcall GameSetPlayerControllerWords(BYTE player, DWORD first, DWORD second, DWORD third, DWORD fourth);
// 0x000b3ff0
BYTE __stdcall GameFindPlayerIndexByClump(void* clump);
// 0x000b40b0
DWORD __stdcall GameGetPlayerFlagsUnchecked(BYTE player);

// Shared raw raster snapshot words (+14/+0C), retaining native table adjacency.
// 0x002a9d98
extern DWORD g_rwImageDepthAndWidth[2];
