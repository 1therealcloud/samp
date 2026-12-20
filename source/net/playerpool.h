#ifndef PLAYERPOOL_H
#define PLAYERPOOL_H

#include <stddef.h>
#include <string>
#include <windows.h>

#include <static_assert.h>

#include "playerinfo.h"

// Packed native pool; inclusive ID1004 accesses retain observed adjacent storage behavior.
class CRemotePlayer;
class CLocalPlayer;
class CObject;
struct CVector;
#pragma pack(push, 1)
class CPlayerPool
{
public:
    // Raw player-info DWORD +4; broader flag semantics not established.
    // 0x0000e300
    DWORD GetPlayerInfoFlag(WORD player)
    {
        if (player > 1004)
            return 0;
        if (!players[player])
            return 0;
        return players[player]->GetNpcFlag();
    }
    // 0x0000e330
    void SetLocalId(WORD id)
    {
        localId = id;
    }
    // 0x0000e340
    void SetScore(WORD id, int value)
    {
        if (id == localId)
        {
            localScore = value;
            return;
        }
        if (id <= 1004 && players[id])
            players[id]->SetScore(value);
    }
    // 0x0000e380
    void SetPing(WORD id, DWORD value)
    {
        if (id == localId)
        {
            localPing = value;
            return;
        }
        if (id <= 1004 && players[id])
            players[id]->SetPing(value);
    }

    // 0x00002dd0
    int GetLargestId()
    {
        return largestId;
    }
    // 0x00002de0
    WORD GetLocalId()
    {
        return localId;
    }

    // Returns the raw slot DWORD, not a normalized bool.
    // 0x000010b0
    DWORD IsConnected(WORD player)
    {
        if (player >= 1004)
            return 0;
        return connected[player];
    }
    // Native accepts adjacent ID1004 without checking connected state.
    // 0x000010d0
    CPlayerInfo* GetPlayerInfo(WORD player)
    {
        if (player <= 1004 && players[player])
            return players[player];
        return 0;
    }
    // The original also accepts player ID 1004.
    // 0x000010f0
    CRemotePlayer* GetPlayer(WORD player)
    {
        CPlayerInfo* info = GetPlayerInfo(player);
        if (info)
            return *(CRemotePlayer**)((BYTE*)info + 8);
        return 0;
    }
    // 0x0000a1d0
    const char* GetLocalPlayerName()
    {
        return localName.c_str();
    }
    // 0x0000b5e0
    void SetLocalPlayerName(const char* text)
    {
        localName = text;
    }
    // Raw slot write, including adjacent ID1004; no ownership/connected-state change.
    // 0x00013630
    void SetAt(WORD player, CPlayerInfo* info);
    // 0x000136c0
    BOOL Process();
    // Fourth raw word is copied into both native ray records.
    // 0x00013c50
    WORD FindInRay(float maxCameraDistance, const CVector* origin, const CVector* end, DWORD rayWord);
    WORD localId;
    std::string localName;
    CLocalPlayer* local;
    int largestId;
    CPlayerInfo* players[1004];
    DWORD connected[1004];
    DWORD savedCollision[1004];
    DWORD localPing;
    int localScore;
    // Connected slots must equal1, not merely be nonzero.
    // 0x000139f0
    void Deactivate();
    // Native admits adjacent ID1004, without a connected-state requirement.
    // 0x0001da50
    void SetName(WORD player, const char* text)
    {
        if (player <= 1004 && players[player])
            players[player]->SetName(text);
    }
    // 0x00013e80
    CPlayerPool();
    // 0x00013fd0
    ~CPlayerPool();
    // Native constructs the info before validating the inclusive ID1004.
    // 0x00014100
    BOOL Create(WORD id, const char* name, DWORD npc);
    // Native reason word is ignored; this entry pops eight bytes.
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
    int GetScore(WORD player)
    {
        BYTE* entry;
        if (player > 1004)
            goto noEntry;
        entry = *(BYTE**)((BYTE*)this + 0x26 + player * 4);
        if (!entry)
        {
        noEntry:
            return 0;
        }
        return *(int*)entry;
    }
    // 0x0006e2b0
    DWORD GetPing(WORD player)
    {
        BYTE* entry;
        if (player > 1004)
            goto noEntry;
        entry = *(BYTE**)((BYTE*)this + 0x26 + player * 4);
        if (!entry)
        {
        noEntry:
            return 0;
        }
        return *(DWORD*)(entry + 0xc);
    }
    // 0x0006e2e0
    int GetLocalScore()
    {
        return localScore;
    }
    // 0x0006e2f0
    DWORD GetLocalPing()
    {
        return localPing;
    }
    // MSVC small-string storage; native accepts the adjacent ID1004 as well.
    // 0x000170d0
    const char* GetName(WORD player)
    {
        if (player == localId)
            return localName.c_str();
        CPlayerInfo* info = GetPlayerInfo(player);
        if (!info)
            return 0;
        return info->GetName();
    }
    // Local accessories first, then connected remote-player accessories.
    // 0x00013a40
    CObject* FindAccessory(void* backend);
    // Local pose/accessories first, then remote slots whose connected DWORD equals1.
    // 0x00013840
    void Native013840();
    // Matches the GTA ped backend and retains live pool reloads after backend calls.
    // 0x000137c0
    WORD Find(void* ped);
    // 0x00001a80 (out-of-line copy, called from the naked hooks)
    CLocalPlayer* GetLocalPlayer() { return local; }
};
#pragma pack(pop)
STATIC_ASSERT(offsetof(CPlayerPool, localName) == 2);
STATIC_ASSERT(offsetof(CPlayerPool, local) == 0x1e);
STATIC_ASSERT(offsetof(CPlayerPool, players) == 0x26);
STATIC_ASSERT(offsetof(CPlayerPool, connected) == 0xfd6);
STATIC_ASSERT(offsetof(CPlayerPool, savedCollision) == 0x1f86);
STATIC_ASSERT(sizeof(CPlayerPool) == 0x2f3e);
// 0x00156b84
extern DWORD g_playerPoolProcessCount;
// 0x0011817c
extern const char g_playerPoolRemoteException[];
// 0x00118174
extern const char g_playerPoolLocalException[];
#endif

#ifndef SAMP_CACHED_ACTIVE_PLAYER_COUNT_H
#define SAMP_CACHED_ACTIVE_PLAYER_COUNT_H
// 0x00156ac0
extern DWORD g_cachedActivePlayerCount;
// 0x00156ac4
extern DWORD g_activePlayerCountCountdown;
// No this pointer consumed; original class ownership not established.
// 0x00003ff0
DWORD GetCachedActivePlayerCount();

#endif // PLAYERPOOL_H
