#ifndef NETGAME_H
#define NETGAME_H

#include "game/scripting.h"

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

// Observed coordinator fields; the unused prefix remains opaque.
class CVehiclePool;
class CPlayerPool;
class CMenuPool;
class CObjectPool;
class CActorPool;
class CPickupPool;
class CGangZonePool;
class CLabelPool;
class CTextDrawPool;
class RakClientInterface;

// 0x001179c8
extern const SCRIPT_COMMAND g_netRemoveMapIconCommand;
struct Packet;
struct VECTOR;
#pragma pack(push, 1)
// Native settings allocation is 0x3a bytes. Names describe established users;
// fields without established semantics retain their native offsets explicitly.
struct CNetGameSettings
{
    BYTE m_bUseCJWalk;
    int m_iDeathDropMoney;
    float m_WorldBounds[4];
    BYTE unknown15;
    float m_fGravity;
    BYTE m_bDisableEnterExits;
    DWORD m_bVehicleDamageFilter;
    BYTE m_byteHoldTime;
    BYTE m_bInstagib;
    BYTE m_bZoneNames;
    BYTE unknown22;
    DWORD m_iSpawnsAvailable;
    float m_fNameTagDrawDistance;
    BYTE m_bManualVehicleControl;
    BYTE m_byteWorldTime, m_byteWorldMinute, m_byteWeather;
    BYTE m_bNameTagLineOfSight;
    DWORD m_iPlayerMarkersMode;
    DWORD unknown34;
    BYTE m_bShowPlayerTags;
    BYTE unknown39;
};
STATIC_ASSERT(sizeof(CNetGameSettings) == 0x3a);
STATIC_ASSERT(offsetof(CNetGameSettings, m_WorldBounds) == 5);
STATIC_ASSERT(offsetof(CNetGameSettings, m_fGravity) == 0x16);
STATIC_ASSERT(offsetof(CNetGameSettings, m_bVehicleDamageFilter) == 0x1b);
STATIC_ASSERT(offsetof(CNetGameSettings, m_byteHoldTime) == 0x1f);
STATIC_ASSERT(offsetof(CNetGameSettings, m_iSpawnsAvailable) == 0x23);
STATIC_ASSERT(offsetof(CNetGameSettings, m_fNameTagDrawDistance) == 0x27);
STATIC_ASSERT(offsetof(CNetGameSettings, m_byteWorldTime) == 0x2c);
STATIC_ASSERT(offsetof(CNetGameSettings, m_iPlayerMarkersMode) == 0x30);
STATIC_ASSERT(offsetof(CNetGameSettings, m_bShowPlayerTags) == 0x38);
STATIC_ASSERT(offsetof(CNetGameSettings, unknown39) == 0x39);
struct CNetGamePools
{
    CMenuPool* m_pMenuPool;
    CActorPool* m_pActorPool;
    CPlayerPool* m_pPlayerPool;
    CVehiclePool* m_pVehiclePool;
    CPickupPool* m_pPickupPool;
    CObjectPool* m_pObjectPool;
    CGangZonePool* m_pGangZonePool;
    CLabelPool* m_pLabelPool;
    CTextDrawPool* m_pTextDrawPool;
};
class CNetGame
{
public:
    // Observed state values; the raw DWORD also retains unrecognized values.
    enum
    {
        StateWaitingToConnect = 1,
        StateConnecting = 2,
        StateConnected = 5,
        StateAwaitingInit = 6,
        StateRestarting = 11
    };
    // Raw selected client pointer; no initialization or connection-state gate.
    // 0x00001a90
    RakClientInterface* GetRakClient()
    {
        return m_pRakClient;
    }
    // 0x00017800
    CTextDrawPool* GetTextDrawPool()
    {
        return m_pPools->m_pTextDrawPool;
    }
    // 0x00017810
    CGangZonePool* GetGangZonePool()
    {
        return m_pPools->m_pGangZonePool;
    }
    // Raw first settings byte, zero-extended; no settings pointer guard.
    // 0x000a21f0
    DWORD GetSettingsByte0()
    {
        return m_pSettings->m_bUseCJWalk;
    }
    DWORD GetSettingsByte0OutOfLine();

    // 0x0000e3e0
    CLabelPool* GetLabelPool()
    {
        return m_pPools->m_pLabelPool;
    }
    // 0x0000e3f0
    void SetLanMode(DWORD value)
    {
        m_bLanMode = value;
    }

    // 0x00002e40 (out-of-line copy, called from the naked hooks)
    CObjectPool* GetObjectPool()
    {
        return m_pPools->m_pObjectPool;
    }
    // 0x00002e50
    CActorPool* GetActorPool()
    {
        return m_pPools->m_pActorPool;
    }
    // 0x00002e60
    int GetGameState()
    {
        return m_iGameState;
    }
    // Returns the raw DWORD at239, without bool normalization.
    // 0x00002e70
    BOOL IsLanMode()
    {
        return (BOOL)m_bLanMode;
    }
    // 0x0000af40
    void UpdateNetwork();
    // 0x00008590
    BYTE GetPacketID(Packet* packet);
    // 0x000085b0
    BYTE IsTimestampedPacket(Packet* packet); // the name is ours
    // 0x00009df0
    void Packet_AuthKey(Packet* packet);
    // 0x0000aa60
    void Packet_ConnectionSucceeded(Packet* packet);
    // 0x0000a9d0
    void Packet_ConnectionLost(Packet* packet);
    // 0x0000a420
    void Packet_PlayerSync(Packet* packet);
    // 0x0000a6f0
    void Packet_VehicleSync(Packet* packet);
    // 0x00009730
    void Packet_UnoccupiedSync(Packet* packet);
    // 0x00009b10
    void Packet_TrailerSync(Packet* packet);
    // 0x00009830
    void Packet_BulletSync(Packet* packet);
    // 0x00009930
    void Packet_AimSync(Packet* packet);
    // 0x00009a20
    void Packet_PassengerSync(Packet* packet);
    // 0x00009c00
    void Packet_MarkersSync(Packet* packet);
    // 0x0000a230
    void ShutdownForGameModeRestart();
    // Descriptive native pool/frame pass with three separate SEH regions.
    // 0x00008810
    void ProcessPools();
    // 0x00008750
    void ProcessCustomModelWait();
    // 0x00008450
    void InitialNotification();
    // 0x000085e0
    void InitGameLogic();
    // 0x00008ad0
    void Packet_DisconnectionNotification(Packet* packet);
    // 0x00008b10
    void Packet_InvalidPassword(Packet* packet);
    void Packet_ModifiedPacket(Packet* packet);
    // 0x00009fb0
    void ResetMapIcons();
    // 0x00009ff0
    void SetMapIcon(BYTE index, float x, float y, float z, BYTE icon, DWORD color, int type);
    // Native excludes the player pool from this reset sequence.
    // 0x0000a1e0
    void ResetPools();
    // 0x00008630
    void Connect();
    // 0x000086a0
    void SpawnScreen();
    // Packet arguments are deliberately ignored by these notification entries.
    // 0x00008a40
    void Packet_RSAPublicKeyMismatch(Packet* packet);
    // 0x00008a60
    void Packet_ConnectionBanned(Packet* packet);
    // 0x00008a80
    void Packet_ConnectionRequestAccepted(Packet* packet);
    // 0x00008aa0
    void Packet_NoFreeIncomingConnections(Packet* packet);
    // 0x00008b50
    void Packet_ConnectAttemptFailed(Packet* packet);
    // 0x00008230
    void InitializePools();
    // 0x00008cd0
    void ResetPlayerPool();
    // 0x00008d70
    void ResetVehiclePool();
    // 0x00008e10
    void ResetTextDrawPool();
    // 0x00008eb0
    void ResetObjectPool();
    // 0x00008f50
    void ResetGangZonePool();
    // 0x00008ff0
    void ResetPickupPool();
    // 0x00009050
    void ResetMenuPool();
    // 0x000090e0
    void ResetLabelPool();
    // 0x00009180
    void ResetActorPool();
    // 0x00008ca0
    void DisableMapIcon(BYTE index);
    // 0x000081d0
    CPickupPool* GetPickupPool()
    {
        return m_pPools->m_pPickupPool;
    }
    // Native tail adapter exposes the complete EDX:EAX counter result.
    // 0x000085d0
    __int64 GetCounter();
    // 0x00008c00
    void UpdatePlayerScoresAndPings();
    // 0x000081e0
    CMenuPool* GetMenuPool()
    {
        return m_pPools->m_pMenuPool;
    }
    // 0x000081f0
    void SetGameState(DWORD state)
    {
        m_iGameState = state;
    }
    // Native coordinator allocation extent. Both strings have an extra byte;
    // construction clears only 256 bytes, while InitGame clears 257 hostname bytes.
    BYTE unknown00[0x2c];
    RakClientInterface* m_pRakClient;
    char m_szHostOrIp[257];
    char m_szHostName[257];
    BYTE m_byteDisableVehicleCollisions;
    BYTE m_byteUpdateCameraTarget;
    BYTE m_byteShowNameTagStatus;
    int m_iPort;
    DWORD m_bLanMode;
    DWORD m_dwMapIcon[100];
    int m_iGameState;
    DWORD m_dwLastConnectAttempt;
    CNetGameSettings* m_pSettings;
    BYTE m_byteModelWaitActive;
    DWORD m_dwModelWaitTick;
    CNetGamePools* m_pPools;
    // 0x0000b610
    CNetGame(const char* host, int port, const char* nickname, const char* password);
    // Address-only command dependency.
    // 0x00008b80
    void ToggleNameTagStatus();
    // 0x0000b290
    void Process();
    // 0x00009570
    ~CNetGame();
    // 0x00001170
    CPlayerPool* GetPlayerPool()
    {
        return m_pPools->m_pPlayerPool;
    }
    // 0x00001180
    CVehiclePool* GetVehiclePool()
    {
        return m_pPools->m_pVehiclePool;
    }
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CNetGamePools) == 0x24);
STATIC_ASSERT(offsetof(CNetGame, m_pPools) == 0x3de);
STATIC_ASSERT(offsetof(CNetGame, m_pRakClient) == 0x2c);
STATIC_ASSERT(offsetof(CNetGame, m_szHostOrIp) == 0x30);
STATIC_ASSERT(offsetof(CNetGame, m_szHostName) == 0x131);
STATIC_ASSERT(offsetof(CNetGame, m_byteDisableVehicleCollisions) == 0x232);
STATIC_ASSERT(offsetof(CNetGame, m_byteUpdateCameraTarget) == 0x233);
STATIC_ASSERT(offsetof(CNetGame, m_byteShowNameTagStatus) == 0x234);
STATIC_ASSERT(offsetof(CNetGame, m_iPort) == 0x235);
STATIC_ASSERT(offsetof(CNetGame, m_bLanMode) == 0x239);
STATIC_ASSERT(offsetof(CNetGame, m_dwMapIcon) == 0x23d);
STATIC_ASSERT(offsetof(CNetGame, m_iGameState) == 0x3cd);
STATIC_ASSERT(offsetof(CNetGame, m_dwLastConnectAttempt) == 0x3d1);
STATIC_ASSERT(offsetof(CNetGame, m_pSettings) == 0x3d5);
STATIC_ASSERT(offsetof(CNetGame, m_byteModelWaitActive) == 0x3d9);
STATIC_ASSERT(offsetof(CNetGame, m_dwModelWaitTick) == 0x3da);
STATIC_ASSERT(sizeof(CNetGame) == 0x3e2);
// 0x00156b38
extern DWORD g_netPlayersInfoTick;
// 0x00156b2c
extern DWORD iVehiclePoolProcessFlag;
// 0x00156b30
extern DWORD iPickupPoolProcessFlag;

#endif // NETGAME_H
