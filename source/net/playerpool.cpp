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

// 0x00156b84
DWORD g_playerPoolProcessCount = 0;


// 0x00013630
void CPlayerPool::SetAt(WORD player, CPlayerInfo* info)
{
    if (player <= 1004)
        *(CPlayerInfo**)((BYTE*)this + 0x26 + (DWORD)player * 4) = info;
}

// 0x00013650
void CPlayerPool::UpdateLargestId()
{
    int largest = 0;
    for (int id = 0; id < 1004; id++)
        if (connected[id])
            largest = id;
    largestId = largest;
}

// 0x00013fd0
CPlayerPool::~CPlayerPool()
{
    if (local)
        delete local;
    local = 0;
    for (WORD id = 0; id < 1004; id++)
        Delete(id, 0);
}

// 0x000136c0
BOOL CPlayerPool::Process()
{
    ++g_playerPoolProcessCount;
    for (WORD id = 0; id < 1004; ++id)
        if (connected[id] == 1)
        {
            __try
            {
                GetPlayer(id)->Process();
            }
            __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s001"))
            {
                if (GetPlayer(id))
                    GetPlayer(id)->Remove();
            }
        }
    __try
    {
        if (local)
            local->Process();
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s002"))
    {
        // Native local-player handler performs no cleanup and returns normally.
    }
    return TRUE;
}

// 0x000137c0
WORD CPlayerPool::Find(void* ped)
{
    CPed* playerPed;

    for (WORD player = 0; player <= largestId; player++)
    {
        if (TRUE == IsConnected(player))
        {
            playerPed = GetPlayer(player)->GetPed();

            if (playerPed)
            {
                void* testActor = playerPed->m_pGamePed;
                if (testActor && ped == testActor)
                    return GetPlayer(player)->GetId();
            }
        }
    }

    return 0xffff;
}

// 0x00013840
void CPlayerPool::Native013840()
{
    CLocalPlayer* local = this->local;
    if (local && local->GetPed())
    {
        local->GetPed()->ProcessAnimationPose();
        local = this->local;
        local->GetPed()->ProcessAccessories();
    }
    // Native captures the highest ID once; the WORD counter wraps naturally.
    int highest = largestId;
    for (WORD player = 0; (int)player <= highest; ++player)
    {
        if (player >= 1004 || connected[player] != 1)
            continue;
        CPlayerInfo* entry = players[player];
        CRemotePlayer* remote = entry ? entry->remote : 0;
        // Preserve the native unchecked remote+4 read for inconsistent records.
        if (remote->GetPed())
        {
            remote->GetPed()->ProcessAnimationPose();
            remote->GetPed()->ProcessAccessories();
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
            if (IsConnected((WORD)id) == 1)
                ++count;
    }
    else
    {
        for (int id = 0; id < 1004; ++id)
            if (IsConnected((WORD)id) == 1 && !players[(WORD)id]->npc)
                ++count;
    }
    return count;
}

// 0x000139f0
void CPlayerPool::Deactivate()
{
    local->m_state.active = 0;
    *(DWORD*)&this->local->m_state.selectedClass = 0;
    for (WORD id = 0; id < 1004; ++id)
        if (IsConnected(id) == 1)
        {
            CRemotePlayer* remote = players[id] ? players[id]->remote : 0;
            remote->ResetStateAndLabels();
        }
}

// 0x00013a40
CObject* CPlayerPool::FindAccessory(void* backend)
{
    CPed* ped;
    if (local)
    {
        ped = local->GetPed();
        if (ped)
        {
            for (int i = 0; i < 10; i++)
            {
                CEntity* object = (CEntity*)ped->GetAccessory(i);
                if (object && object->m_pGameEntity == backend)
                    return (CObject*)ped->GetAccessory(i);
            }
        }
    }
    int largest = largestId;
    for (WORD player = 0; player <= largest; player++)
    {
        if (TRUE == IsConnected(player))
        {
            ped = GetPlayer(player)->GetPed();
            if (ped)
            {
                for (int i = 0; i < 10; i++)
                {
                    CEntity* object = (CEntity*)ped->GetAccessory(i);
                    if (object && object->m_pGameEntity == backend)
                        return (CObject*)ped->GetAccessory(i);
                }
            }
        }
    }
    return 0;
}

// 0x00013b50
void CPlayerPool::ForceCollision()
{
    int highest = largestId;
    for (WORD id = 0; (int)id <= highest; id++)
    {
        if (id >= 1004 || connected[id] != 1)
            continue;
        CRemotePlayer* remote = players[id] ? players[id]->remote : 0;
        CPed* ped = remote->GetPed();
        if (ped && !ped->IsInVehicle())
        {
            savedCollision[id] = ped->GetCollisionFlag();
            ped->SetCollisionFlag(TRUE);
        }
    }
}

// 0x00013bd0
void CPlayerPool::RestoreCollision()
{
    int highest = largestId;
    for (WORD id = 0; (int)id <= highest; id++)
    {
        if (id >= 1004 || connected[id] != 1)
            continue;
        CRemotePlayer* remote = players[id] ? players[id]->remote : 0;
        CPed* ped = remote->GetPed();
        if (ped && !ped->IsInVehicle())
        {
            if (savedCollision[id])
                ped->SetCollisionFlag(TRUE);
            else
                ped->SetCollisionFlag(FALSE);
        }
    }
}

// 0x00013c50
WORD CPlayerPool::FindInRay(float maxCameraDistance, const CVector* origin, const CVector* end, DWORD rayWord)
{
    struct RayPoint
    {
        CVector point;
        DWORD word;
    };
    RayPoint from = {*origin, rayWord}, to = {*end, rayWord};
    WORD selected = 0xffff;
    float closest = 100000.0f;
    for (int i = 0; i <= largestId; ++i)
    {
        if (!connected[i])
            continue;
        // Native GetPlayer admits low-WORD ID1004; remote itself is not guarded.
        CRemotePlayer* remote = GetPlayer((WORD)i);
        CPed* ped = remote->GetPed();
        if (!ped || !ped->DoesExist())
            continue;
        BYTE nearer;
        // clang-format off
        __asm {
            mov ecx,ped
            call CEntity::GetDistanceToCamera
            fcomp maxCameraDistance
            fnstsw ax
            test ah,5
            setnp nearer
        }
        // clang-format on
        if (!nearer) continue;
        CVector centre;
        ped->GetBoundCentre(&centre);
        if (!GameTestEntityLineSphere(&from.point, &to.point, ped->m_pGameEntity, &centre, 1.5f, 1))
            continue;
        // clang-format off
        __asm {
            mov eax,origin
            push dword ptr [eax+8]
            push dword ptr [eax+4]
            push dword ptr [eax]
            mov ecx,ped
            call CEntity::GetDistanceToPoint
            fcom closest
            fnstsw ax
            test ah,5
            jp player_ray_not_closer
            fstp closest
            mov nearer,1
            jmp player_ray_distance_done
        player_ray_not_closer:
            fstp st(0)
            mov nearer,0
        player_ray_distance_done:
        }
        // clang-format on
        if (nearer) selected = (WORD)i;
    }
    return selected;
}

// 0x00013e80
CPlayerPool::CPlayerPool()
{
    for (WORD id = 0; id < 1004; id++)
    {
        if (id <= 1004)
            players[id] = 0;
        connected[id] = 0;
    }
    local = new CLocalPlayer;
    localScore = 0;
    localPing = 0;
    localId = 0;
    largestId = 0;
}

// 0x00013f40
BOOL CPlayerPool::Delete(WORD id, BYTE reason)
{
    (void)reason;
    if (id >= 1004 || !connected[id] || !players[id])
        return FALSE;
    if (local && local->IsSpectating() && local->m_state.spectateId == id)
        local->ToggleSpectating(FALSE);
    connected[id] = 0;
    delete players[id];
    players[id] = 0;
    UpdateLargestId();
    return TRUE;
}

// 0x00014100
BOOL CPlayerPool::Create(WORD id, const char* name, DWORD npc)
{
    CPlayerInfo* info = new CPlayerInfo(name, npc);
    if (id > 1004)
        return FALSE;
    players[id] = info;
    if (info)
    {
        info->remote->SetId(id);
        if (npc)
            GetPlayer(id)->SetRawFlag1C(1);
        connected[id] = 1;
        UpdateLargestId();
        return TRUE;
    }
    return FALSE;
}
