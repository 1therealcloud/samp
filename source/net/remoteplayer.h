#ifndef REMOTEPLAYER_H
#define REMOTEPLAYER_H

#include "net/localplayer.h"

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

struct VECTOR;
class MATRIX4X4;
#pragma pack(push, 1)
class CPlayerPed;
class CVehicle;
// Packed observed storage, not a separately constructed native object.
// Unused cache regions retain offset names rather than inferred meanings.
struct RemotePlayerState
{
    WORD m_PlayerID, m_VehicleID;
    CPlayerPed* m_pPlayerPed;
    CVehicle* m_pCurrentVehicle;
    DWORD unknown0c, m_bShowNameTag, m_dwJetpackState;
    BYTE m_byteSpecialAction, m_byteTeam, m_byteState, m_byteSeatID;
    DWORD m_bIsNPC, m_bPassengerDriveByMode;
    PASSENGER_SYNC_DATA m_psSync;
    ONFOOT_SYNC_DATA m_ofSync;
    INCAR_SYNC_DATA m_icSync;
    BYTE unknownbf[54];
    BYTE unknownf5[31];
    BYTE unknown114[12];
    VECTOR m_vecOnfootTargetPos, m_vecOnfootTargetSpeed;
    VECTOR m_vecIncarTargetPos, m_vecIncarTargetSpeed;
    BYTE unknown150[0x40];
    VECTOR m_vecPositionInaccuracy;
    GameQuaternion m_quatIncarTargetRotation;
    float m_fReportedArmour, m_fReportedHealth;
    BYTE unknown1b4[12];
    DWORD m_dwAppliedAnimation;
    BYTE m_byteUpdateFromNetwork;
    DWORD m_dwLastUpdateTick, m_dwLastNetworkTimestamp;
    // Script ApplyAnimation/ClearAnimations RPC flag, stored even without a ped.
    DWORD m_dwScriptedAnimation;
    DWORD m_dwStatus;
    VECTOR m_vecHeadDirection;
    DWORD m_dwLastHeadUpdate, m_dwLastHeadTaskTick;
    DWORD m_bMarkerEnabled;
    int m_iMarkerX, m_iMarkerY, m_iMarkerZ;
    DWORD m_dwMarkerID;
};
class CRemotePlayer
{
public:
    // Any nonzero input byte becomes DWORD1; this is not a raw BOOL copy.
    // 0x00017790
    void ShowNameTag(BYTE show)
    {
        m_state.m_bShowNameTag = show != 0;
    }
    // Synchronization caches, not queries to the GTA ped backend.
    // 0x000739c0
    float GetReportedHealth()
    {
        return m_state.m_fReportedHealth;
    }
    // 0x000739d0
    float GetReportedArmour()
    {
        return m_state.m_fReportedArmour;
    }
    // 0x00008180
    void SetTeam(BYTE team)
    {
        m_state.m_byteTeam = team;
    }
    // 0x000a21e0
    BYTE GetTeam();
    // 0x00001070
    CPlayerPed* GetPlayerPed()
    {
        return m_state.m_pPlayerPed;
    }
    // Requires a ped pointer and nonzero native state byte.
    // 0x00001080
    BOOL IsActive()
    {
        return m_state.m_pPlayerPed && m_state.m_byteState != 0;
    }
    // 0x000010a0
    CVehicle* GetVehicle()
    {
        return m_state.m_pCurrentVehicle;
    }

    // 0x00002dc0
    BYTE GetState()
    {
        return m_state.m_byteState;
    }
    // 0x000135d0
    void SetID(WORD id)
    {
        m_state.m_PlayerID = id;
    }
    // 0x000135e0
    WORD GetID()
    {
        return m_state.m_PlayerID;
    }
    // 0x000135f0
    void SetNpc(DWORD value)
    {
        m_state.m_bIsNPC = value;
    }
    // 0x00013600
    void ResetStateAndLabels()
    {
        m_state.m_byteState = 0;
        m_state.m_bShowNameTag = 1;
    }
    // 0x00014220
    BYTE GetSpecialAction();
    // 0x00014230
    DWORD IsNpc();

    RemotePlayerState m_state;
    // 0x00015600
    void StoreUnoccupiedSyncData(const void* data);
    // 0x00015950
    void StoreTrailerFullSyncData(const void* data);
    // 0x00016010
    void StoreBulletSyncData(const void* data);
    // 0x00016230
    void SetState(BYTE state);
    // 0x00016310
    void Process();
    // 0x00014240
    void ProcessHead();
    // Raw DWORD state is retained, not normalized to bool.
    // 0x00014390
    void SetMarkerState(BOOL enabled);
    // 0x000143d0
    void SetMarkerPosition(short x, short y, short z);
    // 0x00014470
    BOOL HasSurfingTarget();
    // 0x000144a0
    BOOL SurfingOnObject();
    // 0x00014780
    void ProcessSpecialActions();
    // 0x000149f0
    void UpdateOnFootPositionAndSpeed();
    // 0x00014c00
    void UpdateOnfootXYSpeedAndPosition();
    // 0x00014ec0
    void UpdateInCarMatrixAndSpeed();
    // 0x00014d80
    void UpdateOnfootRotation();
    // 0x000151c0
    void UpdateIncarRotation();
    // 0x000153a0
    void UpdateTrainDriverMatrixAndSpeed(const MATRIX4X4* matrix, const VECTOR* speed, float trainSpeed);
    // 0x00014e50
    void UpdateOnfootTargetPosition(const VECTOR* position, const VECTOR* speed);
    // 0x00015330
    void UpdateIncarTargetPosition(const MATRIX4X4* matrix, const VECTOR* position, const VECTOR* speed);
    // Team argument is consumed by ABI but not read by this native body.
    // 0x00016c50
    BOOL Spawn(BYTE team, int model, int customModel, const VECTOR* position, float rotation, DWORD color, BYTE fightingStyle);
    // 0x00016da0
    void StoreOnFootFullSyncData(const void* data, DWORD timestamp);
    // 0x00016e70
    void StoreInCarFullSyncData(const void* data, DWORD timestamp);
    // 0x00016f60
    void StorePassengerFullSyncData(const void* data);
    // 0x000154a0
    void UpdateAimFromSyncData(const void* data);
    // 0x00014660
    void OnEnterVehicle();
    // 0x00014730
    void OnExitVehicle();
    // 0x00017120
    void Say(char* text);
    // 0x00016250
    CRemotePlayer();
    // 0x000162c0
    ~CRemotePlayer();
    // 0x00015c60
    void ResetAllSyncAttributes();
    // Native distance returns extended ST0; the other ped has no extra null guard.
    // 0x00015d50
    float GetDistanceFromRemotePlayer(CRemotePlayer* other);
    // 0x00015dd0
    float GetDistanceFromLocalPlayer();
    // 0x00015e00
    void SetPlayerColor(DWORD color);
    // 0x00015e20
    DWORD GetPlayerColorAsRGBA();
    // 0x00015e50
    void EnterVehicle(WORD id, BOOL passenger);
    // 0x00015ee0
    void ExitVehicle();
    // 0x00015f10
    void StateChange(BYTE newState, BYTE oldState);
    // 0x00017080
    void HandleDeath();
    // 0x00015e30
    DWORD GetPlayerColorAsARGB();
    // 0x00015fd0
    int GetStatus();
    // Native on-foot attachment/surfing matrix pass.
    // 0x000144d0
    void ApplySurfingMatrix();
    // 0x00017040
    void Remove();
};
#pragma pack(pop)
STATIC_ASSERT(offsetof(RemotePlayerState, m_pPlayerPed) == 4);
STATIC_ASSERT(offsetof(RemotePlayerState, m_pCurrentVehicle) == 8);
STATIC_ASSERT(offsetof(RemotePlayerState, m_bShowNameTag) == 0x10);
STATIC_ASSERT(offsetof(RemotePlayerState, m_byteSpecialAction) == 0x18);
STATIC_ASSERT(offsetof(RemotePlayerState, m_byteState) == 0x1a);
STATIC_ASSERT(offsetof(RemotePlayerState, m_bIsNPC) == 0x1c);
STATIC_ASSERT(offsetof(RemotePlayerState, m_psSync) == 0x24);
STATIC_ASSERT(offsetof(RemotePlayerState, m_ofSync) == 0x3c);
STATIC_ASSERT(offsetof(RemotePlayerState, m_icSync) == 0x80);
STATIC_ASSERT(offsetof(RemotePlayerState, unknownf5) == 0xf5);
STATIC_ASSERT(offsetof(RemotePlayerState, m_vecOnfootTargetPos) == 0x120);
STATIC_ASSERT(offsetof(RemotePlayerState, m_vecIncarTargetPos) == 0x138);
STATIC_ASSERT(offsetof(RemotePlayerState, m_vecPositionInaccuracy) == 0x190);
STATIC_ASSERT(offsetof(RemotePlayerState, m_quatIncarTargetRotation) == 0x19c);
STATIC_ASSERT(offsetof(RemotePlayerState, m_fReportedArmour) == 0x1ac);
STATIC_ASSERT(offsetof(RemotePlayerState, m_fReportedHealth) == 0x1b0);
STATIC_ASSERT(offsetof(RemotePlayerState, m_dwAppliedAnimation) == 0x1c0);
STATIC_ASSERT(offsetof(RemotePlayerState, m_byteUpdateFromNetwork) == 0x1c4);
STATIC_ASSERT(offsetof(RemotePlayerState, m_dwLastUpdateTick) == 0x1c5);
STATIC_ASSERT(offsetof(RemotePlayerState, m_dwLastNetworkTimestamp) == 0x1c9);
STATIC_ASSERT(offsetof(RemotePlayerState, m_dwScriptedAnimation) == 0x1cd);
STATIC_ASSERT(offsetof(RemotePlayerState, m_dwStatus) == 0x1d1);
STATIC_ASSERT(offsetof(RemotePlayerState, m_vecHeadDirection) == 0x1d5);
STATIC_ASSERT(offsetof(RemotePlayerState, m_dwLastHeadUpdate) == 0x1e1);
STATIC_ASSERT(offsetof(RemotePlayerState, m_dwLastHeadTaskTick) == 0x1e5);
STATIC_ASSERT(offsetof(RemotePlayerState, m_bMarkerEnabled) == 0x1e9);
STATIC_ASSERT(offsetof(RemotePlayerState, m_iMarkerX) == 0x1ed);
STATIC_ASSERT(offsetof(RemotePlayerState, m_dwMarkerID) == 0x1f9);
STATIC_ASSERT(sizeof(RemotePlayerState) == 0x1fd);
STATIC_ASSERT(sizeof(CRemotePlayer) == 0x1fd);
// 0x001181e4
// Raw native switch, default1. Other native writers remain unreviewed.
// 0x0013c4a0
extern DWORD g_remoteClampTurnSpeed;
// Raw correction coefficients; native default values, other writers unreviewed.
// 0x0013c498
extern float fOnFootCorrectionMultiplier;
// 0x0013c49c
extern float fInCarCorrectionMultiplier;
// 0x0011797c
// 0x00117868
// 0x001181fc
// 0x00118200
// 0x001181dc
// 0x001181e0

#endif // REMOTEPLAYER_H
