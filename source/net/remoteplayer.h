#ifndef REMOTEPLAYER_H
#define REMOTEPLAYER_H

#include "net/localplayer.h"

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

struct CVector;
class CMatrix;
#pragma pack(push, 1)
class CPed;
class CVehicle;
// Packed observed storage, not a separately constructed native object.
// Unused cache regions retain offset names rather than inferred meanings.
struct RemotePlayerState
{
    WORD id, vehicleId;
    CPed* ped;
    CVehicle* vehicle;
    DWORD unknown0c, showNameTag, jetpackState;
    BYTE specialAction, team, playerState, seat;
    DWORD rawFlag1c, passengerDriveby;
    LocalPassengerSyncData passenger;
    LocalOnfootSyncData onfoot;
    LocalIncarSyncData incar;
    BYTE unknownbf[54];
    BYTE unknownf5[31];
    BYTE unknown114[12];
    CVector onfootTargetPosition, onfootTargetSpeed;
    CVector incarTargetPosition, incarTargetSpeed;
    BYTE unknown150[0x40];
    CVector positionInaccuracy;
    GameQuaternion incarTargetRotation;
    float reportedArmour, reportedHealth;
    BYTE unknown1b4[12];
    DWORD appliedAnimation;
    BYTE updateType;
    DWORD lastUpdateTick, lastNetworkTimestamp;
    // Script ApplyAnimation/ClearAnimations RPC flag, stored even without a ped.
    DWORD scriptedAnimation;
    DWORD status;
    CVector headDirection;
    DWORD lastHeadUpdateTick, lastHeadTaskTick;
    DWORD markerEnabled;
    int markerX, markerY, markerZ;
    DWORD marker;
};
class CRemotePlayer
{
public:
    // Any nonzero input byte becomes DWORD1; this is not a raw BOOL copy.
    // 0x00017790
    void ShowNameTag(BYTE show)
    {
        m_state.showNameTag = show != 0;
    }
    // Synchronization caches, not queries to the GTA ped backend.
    // 0x000739c0
    float GetReportedHealth()
    {
        return m_state.reportedHealth;
    }
    // 0x000739d0
    float GetReportedArmour()
    {
        return m_state.reportedArmour;
    }
    // 0x00008180
    void SetTeam(BYTE team)
    {
        m_state.team = team;
    }
    // 0x000a21e0
    BYTE GetTeam();
    // 0x00001070
    CPed* GetPed()
    {
        return m_state.ped;
    }
    // Requires a ped pointer and nonzero native state byte.
    // 0x00001080
    BOOL IsActive()
    {
        return m_state.ped && m_state.playerState != 0;
    }
    // 0x000010a0
    CVehicle* GetVehicle()
    {
        return m_state.vehicle;
    }

    // 0x00002dc0
    BYTE GetState()
    {
        return m_state.playerState;
    }
    // 0x000135d0
    void SetId(WORD id)
    {
        m_state.id = id;
    }
    // 0x000135e0
    WORD GetId()
    {
        return m_state.id;
    }
    // 0x000135f0
    void SetRawFlag1C(DWORD value)
    {
        m_state.rawFlag1c = value;
    }
    // 0x00013600
    void ResetStateAndLabels()
    {
        m_state.playerState = 0;
        m_state.showNameTag = 1;
    }
    // 0x00014220
    BYTE GetSpecialAction();
    // 0x00014230
    DWORD GetRawFlag1C();

    union
    {
        RemotePlayerState m_state;
        // Existing raw view is retained for installed hooks and x87 assembly.
        BYTE nativeState[0x1fd];
    };
    // 0x00015600
    void UpdateUnoccupied(const void* data);
    // 0x00015950
    void UpdateTrailer(const void* data);
    // 0x00016010
    void UpdateBullet(const void* data);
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
    void ProcessSpecialAction();
    // 0x000149f0
    void UpdateOnfootSpeedAndPosition();
    // 0x00014c00
    void UpdateOnfootXYSpeedAndPosition();
    // 0x00014ec0
    void UpdateIncarSpeedAndPosition();
    // 0x00014d80
    void UpdateOnfootRotation();
    // 0x000151c0
    void UpdateIncarRotation();
    // 0x000153a0
    void UpdateTrain(const CMatrix* matrix, const CVector* speed, float trainSpeed);
    // 0x00014e50
    void SetOnfootTarget(const CVector* position, const CVector* speed);
    // 0x00015330
    void SetIncarTarget(const CMatrix* matrix, const CVector* position, const CVector* speed);
    // Team argument is consumed by ABI but not read by this native body.
    // 0x00016c50
    BOOL Spawn(BYTE team, int model, int customModel, const CVector* position, float rotation, DWORD color, BYTE fightingStyle);
    // 0x00016da0
    void UpdateOnfoot(const void* data, DWORD timestamp);
    // 0x00016e70
    void UpdateIncar(const void* data, DWORD timestamp);
    // 0x00016f60
    void UpdatePassenger(const void* data);
    // 0x000154a0
    void UpdateAim(const void* data);
    // 0x00014660
    void OnEnterVehicle();
    // 0x00014730
    void OnExitVehicle();
    // 0x00017120
    void Chat(char* text);
    // 0x00016250
    CRemotePlayer();
    // 0x000162c0
    ~CRemotePlayer();
    // 0x00015c60
    void ResetData();
    // Native distance returns extended ST0; the other ped has no extra null guard.
    // 0x00015d50
    float GetDistanceToPlayer(CRemotePlayer* other);
    // 0x00015dd0
    float GetDistanceToLocalPlayer();
    // 0x00015e00
    void SetColor(DWORD color);
    // 0x00015e20
    DWORD GetColorAsRGBA();
    // 0x00015e50
    void EnterVehicle(WORD id, BOOL passenger);
    // 0x00015ee0
    void ExitVehicle();
    // 0x00015f10
    void ChangeState(BYTE newState, BYTE oldState);
    // 0x00017080
    void Kill();
    // 0x00015e30
    DWORD GetColorAsARGB();
    // 0x00015fd0
    int GetStatus();
    // Native on-foot attachment/surfing matrix pass.
    // 0x000144d0
    void ApplySurfingMatrix();
    // 0x00017040
    void Remove();
};
#pragma pack(pop)
STATIC_ASSERT(offsetof(RemotePlayerState, ped) == 4);
STATIC_ASSERT(offsetof(RemotePlayerState, vehicle) == 8);
STATIC_ASSERT(offsetof(RemotePlayerState, showNameTag) == 0x10);
STATIC_ASSERT(offsetof(RemotePlayerState, specialAction) == 0x18);
STATIC_ASSERT(offsetof(RemotePlayerState, playerState) == 0x1a);
STATIC_ASSERT(offsetof(RemotePlayerState, rawFlag1c) == 0x1c);
STATIC_ASSERT(offsetof(RemotePlayerState, passenger) == 0x24);
STATIC_ASSERT(offsetof(RemotePlayerState, onfoot) == 0x3c);
STATIC_ASSERT(offsetof(RemotePlayerState, incar) == 0x80);
STATIC_ASSERT(offsetof(RemotePlayerState, unknownf5) == 0xf5);
STATIC_ASSERT(offsetof(RemotePlayerState, onfootTargetPosition) == 0x120);
STATIC_ASSERT(offsetof(RemotePlayerState, incarTargetPosition) == 0x138);
STATIC_ASSERT(offsetof(RemotePlayerState, positionInaccuracy) == 0x190);
STATIC_ASSERT(offsetof(RemotePlayerState, incarTargetRotation) == 0x19c);
STATIC_ASSERT(offsetof(RemotePlayerState, reportedArmour) == 0x1ac);
STATIC_ASSERT(offsetof(RemotePlayerState, reportedHealth) == 0x1b0);
STATIC_ASSERT(offsetof(RemotePlayerState, appliedAnimation) == 0x1c0);
STATIC_ASSERT(offsetof(RemotePlayerState, updateType) == 0x1c4);
STATIC_ASSERT(offsetof(RemotePlayerState, lastUpdateTick) == 0x1c5);
STATIC_ASSERT(offsetof(RemotePlayerState, lastNetworkTimestamp) == 0x1c9);
STATIC_ASSERT(offsetof(RemotePlayerState, scriptedAnimation) == 0x1cd);
STATIC_ASSERT(offsetof(RemotePlayerState, status) == 0x1d1);
STATIC_ASSERT(offsetof(RemotePlayerState, headDirection) == 0x1d5);
STATIC_ASSERT(offsetof(RemotePlayerState, lastHeadUpdateTick) == 0x1e1);
STATIC_ASSERT(offsetof(RemotePlayerState, lastHeadTaskTick) == 0x1e5);
STATIC_ASSERT(offsetof(RemotePlayerState, markerEnabled) == 0x1e9);
STATIC_ASSERT(offsetof(RemotePlayerState, markerX) == 0x1ed);
STATIC_ASSERT(offsetof(RemotePlayerState, marker) == 0x1f9);
STATIC_ASSERT(sizeof(RemotePlayerState) == 0x1fd);
STATIC_ASSERT(sizeof(CRemotePlayer) == 0x1fd);
// 0x001181e4
#if !defined(MATCHING)
extern const float g_remoteAbsentDistance;
#else
#define g_remoteAbsentDistance 10000.0f
#endif
// Raw native switch, default1. Other native writers remain unreviewed.
// 0x0013c4a0
extern DWORD g_remoteClampTurnSpeed;
// Raw correction coefficients; native default values, other writers unreviewed.
// 0x0013c498
extern float g_remoteOnfootCorrection;
// 0x0013c49c
extern float g_remoteIncarCorrection;
// 0x0011797c
#if !defined(MATCHING)
extern const float g_remoteIncarTeleportDistance;
#else
#define g_remoteIncarTeleportDistance 8.0f
#endif
// 0x00117868
#if !defined(MATCHING)
extern const char g_remoteHeadTask[];
#else
#define g_remoteHeadTask "FollowPedSA"
#endif
// 0x00118218
extern const char g_remoteVendingAnimation[];
// 0x00118224
extern const char g_remoteVendingLibrary[];
// 0x00118204
extern const char g_remoteCarryAnimation[];
// 0x00118210
extern const char g_remoteCarryLibrary[];
// 0x001181fc
#if !defined(MATCHING)
extern const float g_remoteBulletOffsetMinimum;
#else
#define g_remoteBulletOffsetMinimum -300.0f
#endif
// 0x00118200
#if !defined(MATCHING)
extern const float g_remoteBulletOffsetMaximum;
#else
#define g_remoteBulletOffsetMaximum 300.0f
#endif
// 0x001181dc
#if !defined(MATCHING)
extern const float g_remoteVehicleAxisTeleportDistance;
#else
#define g_remoteVehicleAxisTeleportDistance 6.0f
#endif
// 0x001181e0
#if !defined(MATCHING)
extern const float g_remoteTrailerCorrection;
#else
#define g_remoteTrailerCorrection 0.025f
#endif

#endif // REMOTEPLAYER_H
