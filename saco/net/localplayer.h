#ifndef LOCALPLAYER_H
#define LOCALPLAYER_H

#include "game/quaternion.h"
#include "game/scripting.h"

#include <stddef.h>
#include <windows.h>

#pragma pack(push, 1)
struct ONFOOT_SYNC_DATA
{
    WORD lrAnalog, udAnalog, wKeys;
    VECTOR vecPos;
    GameQuaternion quatRotation;
    BYTE byteHealth, byteArmour;
    BYTE byteCurrentWeapon : 6;
    BYTE byteAim : 2;
    BYTE byteSpecialAction;
    VECTOR vecMoveSpeed, vecSurfOffsets;
    WORD SurfVehicleId;
    DWORD dwAnimation;
};
struct INCAR_SYNC_DATA
{
    WORD VehicleID, lrAnalog, udAnalog, wKeys;
    GameQuaternion quatRotation;
    VECTOR vecPos, vecMoveSpeed;
    float fCarHealth;
    BYTE bytePlayerHealth, bytePlayerArmour;
    BYTE byteCurrentWeapon : 6;
    BYTE byteAim : 2;
    BYTE byteSirenOn, byteLandingGearState;
    WORD TrailerID;
    union
    {
        DWORD dwModelData;
        float fTrainSpeed;
    };
};
#pragma pack(pop)

#pragma pack(push, 1)
struct AIM_SYNC_DATA
{
    BYTE byteCamMode;
    VECTOR vecAimf1;
    VECTOR vecAimPos;
    float fAimZ;
    BYTE byteCamExtZoom : 6;
    BYTE byteWeaponState : 2;
    BYTE byteAspectRatio;
};
struct TRAILER_SYNC_DATA
{
    WORD TrailerID;
    VECTOR vecPos;
    GameQuaternion quatRotation;
    VECTOR vecMoveSpeed, vecTurnSpeed;
};
struct PASSENGER_SYNC_DATA
{
    WORD VehicleID;
    BYTE byteSeatFlags : 6;
    BYTE byteDriveBy : 1;
    BYTE byteCuffed : 1;
    BYTE byteCurrentWeapon : 6;
    BYTE byteAim : 2;
    BYTE bytePlayerHealth, bytePlayerArmour;
    WORD lrAnalog, udAnalog, wKeys;
    VECTOR vecPos;
};
struct SPECTATOR_SYNC_DATA
{
    WORD lrAnalog, udAnalog, wKeys;
    VECTOR vecPos;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct UnoccupiedSyncData
{
    WORD wVehicle;
    BYTE byteSeat;
    VECTOR vecRight, vecUp, vecPosition, vecSpeed, vecTurnSpeed;
    float fHealth;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct BulletSyncData
{
    BYTE byteType;
    WORD wTargetId;
    VECTOR vecOrigin, vecTarget, vecOffset;
    BYTE byteWeapon;
};
#pragma pack(pop)

class CPlayerPed;
class CEntity;
class CVehicle;
struct VECTOR;
struct PedBulletData;
struct SCRIPT_COMMAND;
#pragma pack(push, 1)
struct PLAYER_SPAWN_INFO
{
    BYTE byteTeam;
    int iSkin, iCustomModel;
    BYTE unknown09;
    VECTOR vecPos;
    float fRotation;
    int iSpawnWeapons[3], iSpawnWeaponsAmmo[3];
};

enum
{
    LocalSpawnInfoWireSize = sizeof(PLAYER_SPAWN_INFO)
};

class CLocalPlayer
{
public:
    // Raw DWORD flag used while the local ped is removed for RC driving.
    // 0x0009e940
    DWORD IsInRCMode()
    {
        return m_bInRCMode;
    }
    // Returns the raw DWORD, without bool normalization.
    // 0x00008170
    DWORD IsActive()
    {
        return m_bIsActive;
    }
    // 0x0000e2a0
    CEntity* GetSurfingEntity()
    {
        return m_pSurfingEntity;
    }
    // Clears only the entity and mode, retaining lock and offset state.
    // 0x00017760
    void ClearSurfingEntityAndMode()
    {
        m_pSurfingEntity = 0;
        m_bSurfingMode = 0;
    }
    // Requests next class selection; does not spawn or change active state.
    // 0x00017770
    void ReturnToClassSelection()
    {
        m_bWantsAnotherClass = 1;
    }
    // 0x00017780
    void SetTeam(BYTE team)
    {
        m_byteTeam = team;
    }
    // 0x000a21d0
    BYTE GetTeam()
    {
        return m_byteTeam;
    }
    BYTE GetTeamOutOfLine();
    // 0x00004230
    BYTE GetAimTargetOffset(WORD* id, VECTOR* offset);

    // 0x00002da0
    CPlayerPed* GetPlayerPed()
    {
        return m_pPlayerPed;
    }
    // 0x00002db0
    DWORD IsClearedToSpawn()
    {
        return m_bClearedToSpawn;
    }
    // 0x000135b0
    ~CLocalPlayer()
    {
    }
    // 0x000135c0
    DWORD IsSpectating()
    {
        return m_bIsSpectating;
    }

    CPlayerPed* m_pPlayerPed;
    TRAILER_SYNC_DATA m_trSync;
    ONFOOT_SYNC_DATA m_ofSync;
    PASSENGER_SYNC_DATA m_psSync;
    INCAR_SYNC_DATA m_icSync;
    AIM_SYNC_DATA m_aimSync;
    DWORD m_bIsActive, m_bIsWasted;
    WORD m_CurrentVehicle, m_LastVehicle;
    DWORD m_dwAnimation, m_dwAnimationSent;
    WORD m_wCameraTargets[4];
    DWORD m_dwCameraTargetTick;
    VECTOR m_vecHeadDirection;
    DWORD m_dwHeadUpdateTick, m_dwHeadTaskTick, m_dwLastChangedDataTick;
    DWORD m_bIsSpectating;
    BYTE m_byteTeam;
    WORD unknown131;
    DWORD m_dwLastSendTick, m_dwLastSendSpecTick, m_dwLastAimSendTick, m_dwLastStatsUpdateTick;
    DWORD m_bClearedToSpawn, m_dwLastSpawnSelectionTick, m_dwInitialSelectionTick;
    PLAYER_SPAWN_INFO m_SpawnInfo;
    DWORD m_bHasSpawnInfo;
    DWORD m_dwWeaponsUpdateTick;
    WORD m_wAimedPlayer, m_wAimedActor;
    BYTE m_byteCurrentWeapon, m_byteLastWeapon[13];
    DWORD m_dwLastAmmo[13];
    DWORD m_bPassengerDriveByMode;
    BYTE m_byteCurInterior;
    DWORD m_bInRCMode;
    BYTE unknown1d8[0x100];
    WORD m_SurfingID;
    DWORD m_dwSurfingTick;
    CEntity* m_pSurfingEntity;
    DWORD m_bSurfingLocked, m_bSurfingMode;
    VECTOR m_vecLockedSurfingOffsets;
    DWORD unknown2f6, m_dwSurfState2fa;
    DWORD m_bWantsAnotherClass;
    int m_iSelectedClass;
    DWORD m_bWaitingForSpawnRequestReply, m_dwFlag30a, m_iDisplayZoneTick;
    BYTE m_byteSpectateMode, m_byteSpectateType;
    DWORD m_SpectateID, m_bSpectateProcessed;
    WORD m_DamageVehicle;
    DWORD m_dwPanelsDamage, m_dwDoorsDamage;
    BYTE m_byteLightsDamage, m_byteTiresDamage;

    // 0x000072d0
    BOOL Process();
    // 0x00002fd0
    void ProcessHead();
    // 0x00003e40
    void ProcessOnFootWorldBounds();
    // 0x00003ea0
    void ProcessInCarWorldBounds();
    // 0x00003f60
    void HandleClassSelection();
    // 0x00005c20
    void ProcessVehicleDamage(WORD vehicle);
    // 0x00006de0
    void HandlePassengerEntry();
    // 0x00004a30
    WORD GetAimedPlayer();
    // 0x00004a60
    WORD GetAimedActor();
    // 0x00005f40
    void ProcessClassSelection();
    // 0x000060d0
    void CheckWeapons();
    // 0x00006360
    void ProcessSpectating();
    // Native returns true in AL; this pointer is unused.
    // 0x00004300
    bool GetCameraTarget(WORD* targets);
    // 0x000045c0
    void UpdateCameraTarget();
    // 0x00004710
    void DrawCameraTargetLabels();
    // 0x00003390
    BYTE GetSpecialAction();
    // 0x00004db0
    void SendOnFootFullSyncData();
    // 0x00006e80
    void SendInCarFullSyncData();
    // 0x000041c0
    DWORD NeedsToSendOnfootData(WORD keys, WORD upDown, WORD leftRight);
    // 0x000041f0
    DWORD NeedsToSendIncarData(WORD keys, WORD upDown, WORD leftRight);
    // 0x00005090
    void SendAimSyncData();
    // 0x00005240
    void SendTrailerFullSyncData(WORD vehicle);
    // 0x00005400
    void SendPassengerFullSyncData();
    // 0x00005660
    void SendWastedNotification();
    // 0x00005b50
    void SendStatsUpdate();
    // 0x00004bd0
    void SendUnoccupiedSyncData(WORD vehicle, BYTE seat);
    // Native bool result in AL; deliberately retains player0 selection behavior.
    // 0x00006c10
    bool ProcessUnoccupiedSync(WORD id, CVehicle* vehicle);
    // 0x0000e2b0
    void ClearSurfingState()
    {
        m_bSurfingMode = 0;
        SetSurfingEntity(0, 0);
    }
    // 0x00003fb0
    void HandleClassSelectionOutcome(BOOL outcome);
    // Copies the raw50-byte spawn record forward and marks it available.
    // 0x00003af0
    void SetSpawnInfo(const void* info);
    // 0x00004af0
    CLocalPlayer();
    // 0x00002ec0
    void ResetAllSyncAttributes();
    // 0x00003110
    void ApplySpecialAction(BYTE action);
    // 0x00003b20
    BOOL Spawn();
    // Returns the raw DWORD state.
    // 0x00004080
    void ToggleSpectating(BOOL enabled);
    // 0x000040f0
    void SpectateVehicle(WORD vehicle);
    // 0x00004140
    void SpectatePlayer(WORD player);
    // 0x00003de0
    void SetPlayerColor(DWORD color);
    // 0x00003e00
    DWORD GetPlayerColorAsRGBA();
    // Raw DWORD result: returns1 after500ms or when any byte differs.
    // 0x00003970
    DWORD HasDataChanged(const void* previous, const void* current, DWORD length);
    // 0x00003a70
    void SendSpawnRequest();
    // 0x00005720
    void RequestClass(int selection);
    // 0x000057c0
    void UpdateRemoteInterior(BYTE interior);
    // 0x00003e20
    DWORD GetPlayerColorAsARGB();
    // 0x000039c0
    DWORD GetOptimumInCarSendRate();
    // 0x00003a00
    DWORD GetOptimumOnFootSendRate();
    // 0x00003a40
    DWORD GetSendRate();
    // 0x000034b0
    void ApplySurfingPhysics();
    // 0x00003630
    void SetSurfingEntity(CEntity* entity, DWORD locked);
    // May transform data->offset in place for an unclassified backend target.
    // 0x000069d0
    void SendBulletSyncData(PedBulletData* data);
    // Damage amount is a native float; take/give apply scaling before serialization.
    // 0x00005920
    void SendEnterVehicleNotification(WORD vehicle, BOOL passenger);
    // 0x000066b0
    void SendTakeDamage(WORD player, float damage, DWORD weapon, DWORD bodyPart);
    // 0x000067c0
    void SendGiveDamage(WORD player, float damage, DWORD weapon, DWORD bodyPart);
    // 0x000068d0
    void SendActorDamage(WORD actor, float damage, DWORD weapon, DWORD bodyPart);
    // 0x00005a40
    void SendExitVehicleNotification(WORD vehicle);
    // Network/pool dependency used only when Move finds a player pool.
    // 0x00003650
    void UpdateSurfing();
    // 0x00005860
    void Say(char* text);
    // 0x00003f40
    void RequestSpawn();
    // 0x00005e30
    void NextClass();
    // 0x00005ec0
    void PrevClass();
};
#pragma pack(pop)
// 0x00117854
extern const SCRIPT_COMMAND camera_on_actor;
// 0x0013c0b0
extern DWORD g_localAimSendRate;
// 0x00117980
extern const char g_localClassSelectionMessage[];
// Skips one SetInitialState call when nonzero.
// 0x0013c0a0
extern DWORD g_localSkipInitialState;
// 0x00117840
extern const SCRIPT_COMMAND g_localTrainCameraCommand;
// 0x0013c0a4
extern DWORD g_localTrainCameraTick;

struct VECTOR;
class MATRIX4X4;
// 0x001569a8
extern VECTOR g_localSurfPedTurnSpeed;
// 0x001569b8
extern MATRIX4X4 g_localSurfPedMatrix;
// 0x001569f8
extern VECTOR g_localSurfEntitySpeed;
// 0x00156a08
extern MATRIX4X4 g_localSurfInverseMatrix;
// 0x00156a48
extern VECTOR g_localSurfPedSpeed;
// 0x00156a58
extern MATRIX4X4 g_localSurfEntityMatrix;
// 0x00156aa4
extern VECTOR g_localSurfEntityTurnSpeed;

// 0x0013c0a8
extern DWORD g_localOnFootSendRate;
// 0x0013c0ac
extern DWORD g_localInCarSendRate;

#endif // LOCALPLAYER_H
