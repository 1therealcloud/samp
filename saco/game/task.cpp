#include "main.h"
#include "game/task.h"

#include "exceptions.h"
#include "game/playerped.h"
// m_bSelfCreated is not set here
// 0x000b2180
__declspec(noinline) CTask::CTask()
{
    m_pTaskType = 0;
    m_pPlayerPed = 0;
}

// 0x000b2560
CTask::CTask(DWORD size)
{
    m_pTaskType = 0;
    m_pPlayerPed = 0;
    Create(size);
}

// 0x000b2590
__declspec(noinline) CTask::CTask(BYTE* task)
{
    m_pTaskType = 0;
    m_pPlayerPed = 0;
    Create(task);
}

// the task itself is removed by Destroy
// 0x000b21a0
__declspec(noinline) CTask::~CTask() {}

// 0x000b21b0
void CTask::Create(DWORD bytes)
{
    BYTE* task;
    // clang-format off
    __asm {
        push bytes
        mov eax,0x61a5a0
        call eax
        add esp,4
        mov task,eax
    }
    // clang-format on
    m_bSelfCreated = TRUE;
    m_pTaskType = task;
}

// 0x000b21e0
__declspec(noinline) void CTask::Create(BYTE* task)
{
    m_bSelfCreated = FALSE;
    m_pTaskType = task;
}

// 0x000b25b0
CTask* CTask::CreateCopy()
{
    BYTE* task = m_pTaskType;
    // clang-format off
    __asm {
        push ecx
        mov ecx,task
        mov eax,dword ptr [ecx]
        call dword ptr [eax+4]
        mov task,eax
        pop ecx
    }
    // clang-format on
    return new CTask(task);
}

// self-created tasks are deleted with flag 0, attached ones with 1
// 0x000b2200
__declspec(noinline) void CTask::Destroy()
{
    if (IsDestroyed())
        return;
    BYTE* task = m_pTaskType;
    if (m_bSelfCreated)
    {
        // clang-format off
        __asm {
            push ecx
            mov ecx, task
            mov eax, dword ptr [ecx]
            push 0
            call dword ptr [eax]
            pop ecx
        }
        // clang-format on
    }
    else
    {
        // clang-format off
        __asm {
            push ecx
            mov ecx, task
            mov eax, dword ptr [ecx]
            push 1
            call dword ptr [eax]
            pop ecx
        }
        // clang-format on
    }
    m_pTaskType = 0;
    m_pPlayerPed = 0;
}
// 0x000b2260
void CTask::ApplyToPed(CPlayerPed* ped)
{
    m_pPlayerPed = ped;
    PED_TASKS_TYPE* manager = ped->m_pPed->Tasks;
    BYTE* task = m_pTaskType;
    *pbyteCurrentPlayer = ped->m_bytePlayerNumber;
    // clang-format off
    __asm {
        push ecx
        mov ecx,manager
        push 0
        push 3
        push task
        add ecx,4
        mov eax,0x681af0
        call eax
        pop ecx
    }
    // clang-format on
    *pbyteCurrentPlayer = 0;
}

// 0x000b22c0
DWORD CTask::GetID()
{
    BYTE* task = m_pTaskType;
    DWORD result;
    // clang-format off
    __asm {
        push ecx
        mov ecx,task
        mov eax,dword ptr [ecx]
        call dword ptr [eax+0x10]
        mov result,eax
        pop ecx
    }
    // clang-format on
    return result;
}

// 0x000b22e0
BOOL CTask::IsDestroyed()
{
    if (!m_pTaskType)
        return TRUE;
    return *(DWORD*)m_pTaskType == 0x86d48c;
}
// 0x000b2300
BOOL CTask::IsSimple()
{
    BYTE* task = m_pTaskType;
    DWORD result;
    // clang-format off
    __asm {
        push ecx
        mov ecx,task
        mov eax,dword ptr [ecx]
        call dword ptr [eax+0xc]
        movzx eax,al
        mov result,eax
        pop ecx
    }
    // clang-format on
    return result;
}

// 0x000b2330
CTaskJetpack::CTaskJetpack()
{
    m_pPlayerPed = 0;
    Create(112);
    BYTE* task = m_pTaskType;
    // clang-format off
    __asm {
        push 0
        push 0
        push 0x41200000
        push 0
        mov ecx,task
        mov eax,0x67b4e0
        call eax
    }
    // clang-format on
}

// 0x000b2380
CTaskJetpack::CTaskJetpack(BYTE* task)
{
    m_pPlayerPed = 0;
    Create(task);
}
// clear the jetpack slot of the ped first
// 0x000b23b0
CTaskJetpack::~CTaskJetpack()
{
    if (m_pPlayerPed)
    {
        PED_TASKS_TYPE* manager = m_pPlayerPed->m_pPed->Tasks;
        manager->pdwJumpJetPack = 0;
    }
    CTask::Destroy();
}
// 0x000b2410
CTaskTakeDamageFall::CTaskTakeDamageFall(DWORD fallType, DWORD number)
{
    m_pPlayerPed = 0;
    Create(24);
    BYTE* task = m_pTaskType;
    // clang-format off
    __asm {
        push number
        push 0
        push fallType
        mov ecx,task
        mov eax,0x6786c0
        call eax
    }
    // clang-format on
}

// 0x000b2460
CTaskUseGoggles::CTaskUseGoggles()
{
    m_pPlayerPed = 0;
    Create(12);
    BYTE* task = m_pTaskType;
    // clang-format off
    __asm {
        push ecx
        mov ecx,task
        mov eax,0x634ef0
        call eax
        pop ecx
    }
    // clang-format on
}
// 0x000b24a0
CTaskGoToPoint::CTaskGoToPoint(DWORD moveState, const VECTOR* target, float radius, DWORD moveTowards, DWORD finalFlag)
{
    m_pPlayerPed = 0;
    Create(48);
    BYTE* task = m_pTaskType;
    // clang-format off
    __asm {
        push finalFlag
        push moveTowards
        push radius
        push target
        push moveState
        mov ecx,task
        mov eax,0x667cd0
        call eax
    }
    // clang-format on
}

// 0x000b24f0
CTaskKillPedOnFootArmed::CTaskKillPedOnFootArmed(DWORD competence, DWORD duckTime, DWORD duckChance, DWORD duckingConditions, void* target)
{
    m_pPlayerPed = 0;
    Create(92);
    BYTE* task = m_pTaskType;
    // clang-format off
    __asm {
        push competence
        push duckChance
        push duckTime
        push duckingConditions
        push target
        mov ecx,task
        mov eax,0x621190
        call eax
    }
    // clang-format on
}

