#include "main.h"
#include "net/playerpool.h"

#include "game/game.h"
#include "game/playerped.h"
#include "net/actorpool.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/playerinfo.h"
#include "net/remoteplayer.h"

#include <string.h>
// 0x0013c428
char szQuitReasons[3][32] = {"Timeout", "Leaving", "Kicked"};

// 0x00156b84
DWORD g_playerPoolProcessCount = 0;
// 0x00156b88
int iExceptPlayerMessageDisplayed = 0;
// 0x00156b8c
DWORD g_unused156B8C = 0;

// 0x00013630
void CPlayerPool::SetAt(WORD player, CPlayerInfo* info)
{
    if (player <= 1004)
        m_pPlayers[player] = info;
}

// 0x00013650
void CPlayerPool::UpdateLargestId()
{
    int largest = 0;
    for (int id = 0; id < 1004; id++)
        if (m_bPlayerSlotState[id])
            largest = id;
    m_iLargestID = largest;
}

// 0x00013fd0
CPlayerPool::~CPlayerPool()
{
    if (m_pLocalPlayer)
        delete m_pLocalPlayer;
    m_pLocalPlayer = 0;
    for (WORD id = 0; id < 1004; id++)
        Delete(id, 0);
}

// 0x000136c0
BOOL CPlayerPool::Process()
{
    ++g_playerPoolProcessCount;
    for (WORD id = 0; id < 1004; ++id)
        if (m_bPlayerSlotState[id] == 1)
        {
            __try
            {
                GetAt(id)->Process();
            }
            __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s001"))
            {
                if (GetAt(id))
                    GetAt(id)->Remove();
            }
        }
    __try
    {
        if (m_pLocalPlayer)
            m_pLocalPlayer->Process();
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s002"))
    {
        // Native local-player handler performs no cleanup and returns normally.
    }
    return TRUE;
}

// 0x000137c0
WORD CPlayerPool::FindRemotePlayerIDFromGtaPtr(void* ped)
{
    CPlayerPed* playerPed;

    for (WORD player = 0; player <= m_iLargestID; player++)
    {
        if (TRUE == GetSlotState(player))
        {
            playerPed = GetAt(player)->GetPlayerPed();

            if (playerPed)
            {
                PED_TYPE* testActor = playerPed->m_pPed;
                if (testActor && ped == testActor)
                    return GetAt(player)->GetID();
            }
        }
    }

    return 0xffff;
}

// 0x00013840
void CPlayerPool::ProcessPedAttachments()
{
    CLocalPlayer* local = this->m_pLocalPlayer;
    if (local && local->GetPlayerPed())
    {
        local->GetPlayerPed()->ProcessAnimationPose();
        local = this->m_pLocalPlayer;
        local->GetPlayerPed()->ProcessAccessories();
    }
    // Native captures the highest ID once; the WORD counter wraps naturally.
    int highest = m_iLargestID;
    for (WORD player = 0; (int)player <= highest; ++player)
    {
        if (player >= 1004 || m_bPlayerSlotState[player] != 1)
            continue;
        CPlayerInfo* entry = m_pPlayers[player];
        CRemotePlayer* remote = entry ? entry->m_pPlayer : 0;
        // Preserve the native unchecked remote+4 read for inconsistent records.
        if (remote->GetPlayerPed())
        {
            remote->GetPlayerPed()->ProcessAnimationPose();
            remote->GetPlayerPed()->ProcessAccessories();
        }
    }
}

// 0x000138c0
int CPlayerPool::GetCount(BOOL includeFlagged)
{
    int count = 0;
    if (includeFlagged)
    {
        for (int id = 0; id < 1004; ++id)
            if (GetSlotState((WORD)id) == 1)
                ++count;
    }
    else
    {
        for (int id = 0; id < 1004; ++id)
            if (GetSlotState((WORD)id) == 1 && !m_pPlayers[(WORD)id]->m_bNPC)
                ++count;
    }
    return count;
}

// 0x000139f0
void CPlayerPool::DeactivateAll()
{
    m_pLocalPlayer->m_state.m_bIsActive = 0;
    *(DWORD*)&this->m_pLocalPlayer->m_state.m_iSelectedClass = 0;
    for (WORD id = 0; id < 1004; ++id)
        if (GetSlotState(id) == 1)
        {
            CRemotePlayer* remote = m_pPlayers[id] ? m_pPlayers[id]->m_pPlayer : 0;
            remote->ResetStateAndLabels();
        }
}

// 0x00013a40
CObject* CPlayerPool::FindAccessory(void* backend)
{
    CPlayerPed* ped;
    if (m_pLocalPlayer)
    {
        ped = m_pLocalPlayer->GetPlayerPed();
        if (ped)
        {
            for (int i = 0; i < 10; i++)
            {
                CObject* object = ped->GetAccessory(i);
                if (object && object->m_pEntity == backend)
                    return ped->GetAccessory(i);
            }
        }
    }
    int largest = m_iLargestID;
    for (WORD player = 0; player <= largest; player++)
    {
        if (TRUE == GetSlotState(player))
        {
            ped = GetAt(player)->GetPlayerPed();
            if (ped)
            {
                for (int i = 0; i < 10; i++)
                {
                    CObject* object = ped->GetAccessory(i);
                    if (object && object->m_pEntity == backend)
                        return ped->GetAccessory(i);
                }
            }
        }
    }
    return 0;
}

// 0x00013b50
void CPlayerPool::ForceCollision()
{
    int highest = m_iLargestID;
    for (WORD id = 0; (int)id <= highest; id++)
    {
        if (id >= 1004 || m_bPlayerSlotState[id] != 1)
            continue;
        CRemotePlayer* remote = m_pPlayers[id] ? m_pPlayers[id]->m_pPlayer : 0;
        CPlayerPed* ped = remote->GetPlayerPed();
        if (ped && !ped->IsInVehicle())
        {
            m_dwSavedCollision[id] = ped->GetCollisionFlag();
            ped->SetCollisionFlag(TRUE);
        }
    }
}

// 0x00013bd0
void CPlayerPool::RestoreCollision()
{
    int highest = m_iLargestID;
    for (WORD id = 0; (int)id <= highest; id++)
    {
        if (id >= 1004 || m_bPlayerSlotState[id] != 1)
            continue;
        CRemotePlayer* remote = m_pPlayers[id] ? m_pPlayers[id]->m_pPlayer : 0;
        CPlayerPed* ped = remote->GetPlayerPed();
        if (ped && !ped->IsInVehicle())
        {
            if (m_dwSavedCollision[id])
                ped->SetCollisionFlag(TRUE);
            else
                ped->SetCollisionFlag(FALSE);
        }
    }
}

// 0x00013c50
WORD CPlayerPool::FindInRay(float maxCameraDistance, const VECTOR* origin, const VECTOR* end, float radius)
{
    struct RaySphere
    {
        VECTOR centre;
        float radius;
        DWORD surface; // never set
    };
    RaySphere from, to;
    from.centre.X = origin->X;
    from.centre.Y = origin->Y;
    from.centre.Z = origin->Z;
    from.radius = radius;
    to.centre.X = end->X;
    to.centre.Y = end->Y;
    to.centre.Z = end->Z;
    to.radius = radius;
    float closest = 100000.0f;
    int selected = 0xffff;
    for (int i = 0; i <= m_iLargestID; i++)
    {
        if (!m_bPlayerSlotState[i])
            continue;
        CRemotePlayer* remote = GetAt((WORD)i);
        CPlayerPed* ped = remote->GetPlayerPed();
        if (!ped || !ped->DoesExist())
            continue;
        if (!(ped->GetDistanceToCamera() < maxCameraDistance))
            continue;
        VECTOR centre;
        ped->GetBoundCentre(&centre);
        if (!GameTestEntityLineSphere(&from.centre, &to.centre, ped->m_pEntity, &centre, 1.5f, 1))
            continue;
        float distance = ped->GetDistanceFromPoint(origin->X, origin->Y, origin->Z);
        if (distance < closest)
        {
            closest = distance;
            selected = i;
        }
    }
    return selected;
}

// 0x00013e80
CPlayerPool::CPlayerPool()
{
    for (WORD id = 0; id < 1004; id++)
    {
        if (id <= 1004)
            m_pPlayers[id] = 0;
        m_bPlayerSlotState[id] = 0;
    }
    m_pLocalPlayer = new CLocalPlayer;
    m_iLocalPlayerScore = 0;
    m_dwLocalPlayerPing = 0;
    m_wLocalPlayerID = 0;
    m_iLargestID = 0;
}

// 0x00013f40
BOOL CPlayerPool::Delete(WORD id, BYTE reason)
{
    (void)reason;
    if (id >= 1004 || !m_bPlayerSlotState[id] || !m_pPlayers[id])
        return FALSE;
    if (m_pLocalPlayer && m_pLocalPlayer->IsSpectating() && m_pLocalPlayer->m_state.m_SpectateID == id)
        m_pLocalPlayer->ToggleSpectating(FALSE);
    m_bPlayerSlotState[id] = 0;
    delete m_pPlayers[id];
    m_pPlayers[id] = 0;
    UpdateLargestId();
    return TRUE;
}

// 0x00014100
BOOL CPlayerPool::New(WORD id, const char* name, DWORD npc)
{
    CPlayerInfo* info = new CPlayerInfo(name, npc);
    if (id > 1004)
        return FALSE;
    m_pPlayers[id] = info;
    if (info)
    {
        info->m_pPlayer->SetID(id);
        if (npc)
            GetAt(id)->SetNpc(1);
        m_bPlayerSlotState[id] = 1;
        UpdateLargestId();
        return TRUE;
    }
    return FALSE;
}

