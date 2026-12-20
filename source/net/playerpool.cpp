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
DWORD g_playerPoolProcessCount;
// 0x0011817c
const char g_playerPoolRemoteException[] = "s001";
// 0x00118174
const char g_playerPoolLocalException[] = "s002";

// 0x00156ac0
DWORD g_cachedActivePlayerCount = 0;
// 0x00156ac4
DWORD g_activePlayerCountCountdown = 0;

// 0x0000b5e0
void CPlayerPool::SetLocalPlayerName(const char* text)
{
    localName.assign(text, strlen(text));
}

// 0x00013630
void CPlayerPool::SetAt(WORD player, CPlayerInfo* info)
{
    if (player <= 1004)
        *(CPlayerInfo**)((BYTE*)this + 0x26 + (DWORD)player * 4) = info;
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
            __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), g_playerPoolRemoteException))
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
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), g_playerPoolLocalException))
    {
        // Native local-player handler performs no cleanup and returns normally.
    }
    return TRUE;
}

#if defined(MATCHING)
// 0x00013c50
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) WORD CPlayerPool::FindInRay(float maxCameraDistance, const CVector* origin, const CVector* end, DWORD rayWord)
{
    // clang-format off
    __asm {
        sub esp, 0x34
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x44]
        mov eax, dword ptr [ebp]
        mov edx, dword ptr [ebp + 8]
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [esp + 0x4c]
        mov ebx, ecx
        mov ecx, dword ptr [ebp + 4]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x2c], ecx
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 8]
        mov dword ptr [esp + 0x20], ecx
        mov ecx, dword ptr [ebx + 0x22]
        push edi
        mov dword ptr [esp + 0x20], eax
        mov eax, 0xffff
        xor edi, edi
        test ecx, ecx
        mov dword ptr [esp + 0x1c], edx
        mov dword ptr [esp + 0x48], 0x47c35000
        mov dword ptr [esp + 0x4c], eax
        jl L13d82
        lea edx, [ebx + 0xfd6]
        mov dword ptr [esp + 0x50], edx
        push esi
    L13cc2:
        mov eax, dword ptr [esp + 0x54]
        cmp dword ptr [eax], 0
        je L13d65
        cmp di, 0x3ec
        ja L13ce6
        movzx ecx, di
        mov eax, dword ptr [ebx + ecx*4 + 0x26]
        test eax, eax
        je L13ce6
        mov eax, dword ptr [eax + 8]
        jmp L13ce8
    L13ce6:
        xor eax, eax
    L13ce8:
        mov esi, dword ptr [eax + 4]
        test esi, esi
        je L13d65
        mov ecx, esi
        call CEntity::DoesExist
        test eax, eax
        je L13d65
        mov ecx, esi
        call CEntity::GetDistanceToCamera
        fcomp dword ptr [esp + 0x48]
        fnstsw ax
        test ah, 5
        jp L13d65
        lea edx, [esp + 0x10]
        push edx
        mov ecx, esi
        call CEntity::GetBoundCentre
        mov ecx, dword ptr [esi + 0x40]
        push 1
        push 0x3fc00000
        lea eax, [esp + 0x18]
        push eax
        push ecx
        lea edx, [esp + 0x2c]
        push edx
        lea eax, [esp + 0x44]
        push eax
        call GameTestEntityLineSphere
        test al, al
        je L13d65
        mov ecx, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 4]
        mov eax, dword ptr [ebp]
        push ecx
        push edx
        push eax
        mov ecx, esi
        call CEntity::GetDistanceToPoint
        fcom dword ptr [esp + 0x4c]
        fnstsw ax
        test ah, 5
        jp L13d63
        fstp dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x50], edi
        jmp L13d65
    L13d63:
        fstp st(0)
    L13d65:
        mov ecx, dword ptr [esp + 0x54]
        mov eax, dword ptr [ebx + 0x22]
        inc edi
        add ecx, 4
        cmp edi, eax
        mov dword ptr [esp + 0x54], ecx
        jle L13cc2
        mov ax, word ptr [esp + 0x50]
        pop esi
    L13d82:
        pop edi
        pop ebp
        pop ebx
        add esp, 0x34
        ret 0x10
    }
    // clang-format on
}
#else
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
#endif

// 0x000139f0
void CPlayerPool::Deactivate()
{
    local->m_state.active = 0;
    *(DWORD*)&this->local->m_state.selectedClass = 0;
    for (WORD id = 0; id < 1004; ++id)
        if (IsConnected(id) == 1)
        {
            CRemotePlayer* remote = players[id] ? players[id]->remote : 0;
            remote->m_state.playerState = 0;
            remote->m_state.showNameTag = 1;
        }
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

// 0x00014100
BOOL CPlayerPool::Create(WORD id, const char* name, DWORD npc)
{
    CPlayerInfo* info = new CPlayerInfo(name, npc);
    if (id > 1004)
        return FALSE;
    players[id] = info;
    if (info)
    {
        info->remote->m_state.id = id;
        if (npc)
            GetPlayer(id)->m_state.rawFlag1c = 1;
        connected[id] = 1;
        UpdateLargestId();
        return TRUE;
    }
    return FALSE;
}

// 0x00013f40
BOOL CPlayerPool::Delete(WORD id, BYTE reason)
{
    (void)reason;
    if (id >= 1004 || !connected[id] || !players[id])
        return FALSE;
    if (local && local->m_state.spectating && local->m_state.spectateId == id)
        local->ToggleSpectating(FALSE);
    connected[id] = 0;
    delete players[id];
    players[id] = 0;
    UpdateLargestId();
    return TRUE;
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

// 0x00013650
void CPlayerPool::UpdateLargestId()
{
    int largest = 0;
    for (int id = 0; id < 1004; id++)
        if (connected[id])
            largest = id;
    largestId = largest;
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

// 0x0000e300
DWORD CPlayerPool::GetPlayerInfoFlag(WORD player)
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
    return *(DWORD*)(entry + 4);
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

// 0x0000e330
void CPlayerPool::SetLocalId(WORD id)
{
    localId = id;
}

// 0x0000e340
void CPlayerPool::SetScore(WORD id, int value)
{
    if (id == localId)
    {
        localScore = value;
        return;
    }
    if (id > 1004)
        return;
    CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)this + 0x26 + (DWORD)id * 4);
    if (info)
        info->score = value;
}

// 0x0000e380
void CPlayerPool::SetPing(WORD id, DWORD value)
{
    if (id == localId)
    {
        localPing = value;
        return;
    }
    if (id > 1004)
        return;
    CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)this + 0x26 + (DWORD)id * 4);
    if (info)
        info->ping = value;
}

// Does not use ECX or stack arguments.
// 0x00003ff0
DWORD GetCachedActivePlayerCount()
{
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    WORD id = 0;
    if (g_activePlayerCountCountdown)
    {
        g_activePlayerCountCountdown--;
        return g_cachedActivePlayerCount;
    }
    g_activePlayerCountCountdown = 30;
    g_cachedActivePlayerCount = 0;
    if (pool)
    {
        int largest = pool->GetLargestId();
        while (id <= largest)
        {
            if (pool->IsConnected(id) && pool->GetPlayer(id)->IsActive())
                g_cachedActivePlayerCount++;
            id++;
        }
    }
    return g_cachedActivePlayerCount;
}
