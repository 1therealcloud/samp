#ifndef PLAYERPOOL_H
#define PLAYERPOOL_H

#include <stddef.h>
#include <string>
#include <windows.h>

#include <static_assert.h>

#include "playerinfo.h"

class CRemotePlayer;
class CLocalPlayer;
class CObject;
struct VECTOR;
#pragma pack(push, 1)
class CPlayerPool
{
public:
    // 0x0000e300
    DWORD GetPlayerInfoFlag(WORD player)
    {
        if (player > 1004)
            return 0;
        if (!m_pPlayers[player])
            return 0;
        return m_pPlayers[player]->GetNpcFlag();
    }
    // 0x0000e330
    void SetLocalPlayerID(WORD id)
    {
        m_wLocalPlayerID = id;
    }
    // 0x0000e340
    void UpdateScore(WORD id, int value)
    {
        if (id == m_wLocalPlayerID)
        {
            m_iLocalPlayerScore = value;
            return;
        }
        if (id <= 1004 && m_pPlayers[id])
            m_pPlayers[id]->SetScore(value);
    }
    // 0x0000e380
    void UpdatePing(WORD id, DWORD value)
    {
        if (id == m_wLocalPlayerID)
        {
            m_dwLocalPlayerPing = value;
            return;
        }
        if (id <= 1004 && m_pPlayers[id])
            m_pPlayers[id]->SetPing(value);
    }

    // 0x00002dd0
    int GetLargestId()
    {
        return m_iLargestID;
    }
    // 0x00002de0
    WORD GetLocalPlayerID()
    {
        return m_wLocalPlayerID;
    }

    // 0x000010b0
    DWORD GetSlotState(WORD player)
    {
        if (player >= 1004)
            return 0;
        return m_bPlayerSlotState[player];
    }
    // also accepts id 1004, connected or not
    // 0x000010d0
    CPlayerInfo* GetPlayerInfo(WORD player)
    {
        if (player <= 1004 && m_pPlayers[player])
            return m_pPlayers[player];
        return 0;
    }
    // also accepts id 1004
    // 0x000010f0
    CRemotePlayer* GetAt(WORD player)
    {
        CPlayerInfo* info = GetPlayerInfo(player);
        if (info)
            return info->m_pPlayer;
        return 0;
    }
    // 0x0000a1d0
    const char* GetLocalPlayerName()
    {
        return m_strLocalPlayerName.c_str();
    }
    // 0x0000b5e0
    void SetLocalPlayerName(const char* text)
    {
        m_strLocalPlayerName = text;
    }
    // 0x00013630
    void SetAt(WORD player, CPlayerInfo* info);
    // 0x000136c0
    BOOL Process();
    // 0x00013c50
    WORD FindInRay(float maxCameraDistance, const VECTOR* origin, const VECTOR* end, float radius);
    WORD m_wLocalPlayerID;
    std::string m_strLocalPlayerName;
    CLocalPlayer* m_pLocalPlayer;
    int m_iLargestID;
    CPlayerInfo* m_pPlayers[1004];
    DWORD m_bPlayerSlotState[1004];
    DWORD m_dwSavedCollision[1004];
    DWORD m_dwLocalPlayerPing;
    int m_iLocalPlayerScore;
    // connected means exactly 1
    // 0x000139f0
    void DeactivateAll();
    // 0x0001da50
    void SetPlayerName(WORD player, const char* text)
    {
        if (player <= 1004 && m_pPlayers[player])
            m_pPlayers[player]->SetName(text);
    }
    // 0x00013e80
    CPlayerPool();
    // 0x00013fd0
    ~CPlayerPool();
    // the info is created before the id is checked
    // 0x00014100
    BOOL New(WORD id, const char* name, DWORD npc);
    // 0x00013f40
    BOOL Delete(WORD id, BYTE reason);
    // 0x00013650
    void UpdateLargestId();
    // 0x00013b50
    void ForceCollision();
    // 0x00013bd0
    void RestoreCollision();
    // 0x000138c0
    int GetCount(BOOL includeFlagged);
    // 0x0006e290
    int GetPlayerScore(WORD player)
    {
        CPlayerInfo* info = GetPlayerInfo(player);
        if (!info)
            return 0;
        return info->GetScore();
    }
    // 0x0006e2b0
    DWORD GetPlayerPing(WORD player)
    {
        CPlayerInfo* info = GetPlayerInfo(player);
        if (!info)
            return 0;
        return info->GetPing();
    }
    // 0x0006e2e0
    int GetLocalPlayerScore()
    {
        return m_iLocalPlayerScore;
    }
    // 0x0006e2f0
    DWORD GetLocalPlayerPing()
    {
        return m_dwLocalPlayerPing;
    }
    // 0x000170d0
    const char* GetPlayerName(WORD player)
    {
        if (player == m_wLocalPlayerID)
            return m_strLocalPlayerName.c_str();
        CPlayerInfo* info = GetPlayerInfo(player);
        if (!info)
            return 0;
        return info->GetName();
    }
    // local accessories first, then the remote ones
    // 0x00013a40
    CObject* FindAccessory(void* backend);
    // 0x00013840
    void ProcessPedAttachments();
    // 0x000137c0
    WORD FindRemotePlayerIDFromGtaPtr(void* ped);
    // 0x00001a80 (out-of-line copy, called from the naked hooks)
    CLocalPlayer* GetLocalPlayer()
    {
        return m_pLocalPlayer;
    }
};
#pragma pack(pop)
STATIC_ASSERT(offsetof(CPlayerPool, m_strLocalPlayerName) == 2);
STATIC_ASSERT(offsetof(CPlayerPool, m_pLocalPlayer) == 0x1e);
STATIC_ASSERT(offsetof(CPlayerPool, m_pPlayers) == 0x26);
STATIC_ASSERT(offsetof(CPlayerPool, m_bPlayerSlotState) == 0xfd6);
STATIC_ASSERT(offsetof(CPlayerPool, m_dwSavedCollision) == 0x1f86);
STATIC_ASSERT(sizeof(CPlayerPool) == 0x2f3e);
// 0x00156b84
extern DWORD g_playerPoolProcessCount;
#endif

#ifndef SAMP_CACHED_ACTIVE_PLAYER_COUNT_H
#define SAMP_CACHED_ACTIVE_PLAYER_COUNT_H
// 0x00156ac0
extern DWORD iNumPlayersInRange;
// 0x00156ac4
extern DWORD iCyclesUntilNextCount;
// 0x00003ff0
DWORD GetCachedActivePlayerCount();

#endif // PLAYERPOOL_H
