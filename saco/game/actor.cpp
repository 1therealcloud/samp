#include "game/actor.h"

#include "game/game.h"
#include "game/playerped.h"
#include "game/scripting.h"
#include "game/util.h"
#include "main.h"

#include <string.h>
// 0x0011e280
const SCRIPT_COMMAND create_actor = {0x9a, "iifffv"};
// 0x0011e294
const SCRIPT_COMMAND g_actorImmunityCommand = {0x2ab, "iiiiii"};
// 0x0011e2a8
const SCRIPT_COMMAND g_actorConfigurationCommand = {0x446, "ii"};
// 0x0011e2bc
const SCRIPT_COMMAND g_actorHeadingCommand = {0x173, "if"};
// 0x0011e2d0
const SCRIPT_COMMAND g_actorKillCommand = {0x321, "i"};
// 0x0011e2e4
const SCRIPT_COMMAND g_actorAnimationCommand = {0x812, "issfiiiii"};
// 0x0011e2f8
const SCRIPT_COMMAND g_actorTaskFlagsCommand = {0x60b, "ii"};
// 0x00181e5c
void* g_actorTaskBackend = 0;

// 0x0009bd30
CActor::CActor(int model, float x, float y, float z, float heading)
{
    m_pPed = 0;
    m_dwGTAId = 0;
    m_byteInvulnerable = 0;
    DWORD handle = 0;
    if (!pGame->IsModelLoaded(model))
    {
        pGame->RequestModel(model, 2);
        pGame->LoadRequestedModels();
        if (!pGame->IsModelLoaded(model))
        {
            do
            {
                ::Sleep(1);
            }
            while (!pGame->IsModelLoaded(model));
        }
    }
    ScriptCommand(&create_actor, 5, model, (double)x, (double)y, (double)(z - 1.0f), &handle);
    ScriptCommand(&g_actorHeadingCommand, handle, (double)heading);
    m_dwGTAId = handle;
    m_pPed = GamePool_Ped_GetAt(handle);
    m_pEntity = m_pPed;
    ScriptCommand(&g_actorConfigurationCommand, m_dwGTAId, 0);
    ScriptCommand(&g_actorTaskFlagsCommand, m_dwGTAId, 0x10006);
}

// 0x0009be80
void CActor::Destroy()
{
    void* saved = m_pPed;
    // GTA SA virtual address: excluded backend vtable.
    if (saved && GamePool_Ped_GetAt(m_dwGTAId) && m_pPed->vtable != 0x863c40)
    {
        // clang-format off
        __asm {mov ecx,saved}
        __asm {mov ebx,[ecx]}
        __asm {push 1}
        __asm {call dword ptr [ebx]} // clang-format on
        m_pPed = 0;
        m_pEntity = 0;
        return;
    }
    m_dwGTAId = 0;
    m_pPed = 0;
    m_pEntity = 0;
}

// 0x0009bee0
void CActor::PerformAnimation(const char* name, const char* library, float speed, DWORD loop, DWORD lockX, DWORD lockY, DWORD freeze, int time)
{
    int attempts = 0;
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    if (stricmp(library, "SEX") == 0)
        return;
    if (!pGame->IsAnimationLoaded(library))
    {
        pGame->RequestAnimation(library);
        if (!pGame->IsAnimationLoaded(library))
        {
            do
            {
                ::Sleep(1);
                if (++attempts == 15)
                    return;
            }
            while (!pGame->IsAnimationLoaded(library));
        }
    }
    ScriptCommand(&g_actorAnimationCommand, m_dwGTAId, name, library, (double)speed, loop, lockX, lockY, freeze, time);
}

// 0x0009bfb0
DWORD GameClearActorTasks()
{
    // GTA SA virtual address: task clearing backend, thiscall with argument1.
    // clang-format off
    __asm {
        mov edx,g_actorTaskBackend
        mov ecx,[edx+0x47c]
        push 1
        mov eax,0x601640
        call eax
    }
    // clang-format on
    return 1;
}

// 0x0009bfd0
void CActor::ClearTasks()
{
    g_actorTaskBackend = m_pPed;
    if (g_actorTaskBackend)
        GameClearActorTasks();
}

// 0x0009bff0
void CActor::SetRotation(float heading)
{
    if (!m_pPed || !GamePool_Ped_GetAt(m_dwGTAId))
        return;
    float radians = DegToRad(heading);
    m_pPed->fRotation2 = radians;
}

// 0x0009c030
float CActor::GetHealth()
{
    if (!m_pPed)
        return 0.0f;
    return m_pPed->fHealth;
}

// 0x0009c050
void CActor::SetHealth(float health)
{
    if (!m_pPed)
        return;
    m_pPed->fHealth = health;
    if (m_pPed->fHealth <= 0.0f)
        ScriptCommand(&g_actorKillCommand, m_dwGTAId);
}

// 0x0009c090
float CActor::GetArmour()
{
    if (!m_pPed)
        return 0.0f;
    return m_pPed->fArmour;
}

// 0x0009c0b0
void CActor::SetArmour(float armour)
{
    if (m_pPed)
        m_pPed->fArmour = armour;
}

// 0x0009c0d0
DWORD CActor::GetStateFlags()
{
    if (!m_pPed)
        return 0;
    return m_pPed->dwStateFlags;
}

// 0x0009c0e0
void CActor::SetStateFlags(DWORD flags)
{
    if (m_pPed)
        m_pPed->dwStateFlags = flags;
}

// 0x0009c100
BOOL CActor::IsDead()
{
    return !m_pPed || !(m_pPed->fHealth > 0.0f);
}

// 0x0009c130
BYTE CActor::GetPedState()
{
    return *(BYTE*)&m_pPed->dwAction;
}

// 0x0009c140
void CActor::SetPedState(BYTE value)
{
    if (m_pPed)
        m_pPed->dwAction = value;
}
// 0x0009c160
DWORD CActor::HasVehicleFlag()
{
    if (!m_pPed)
        return 0;
    return (m_pPed->dwStateFlags >> 8) & 1;
}

// 0x0009c180
void CActor::SetInvulnerable(BYTE enabled)
{
    if (!m_pPed)
        return;
    m_byteInvulnerable = enabled;
    if (enabled)
        ScriptCommand(&g_actorImmunityCommand, m_dwGTAId, 1, 1, 1, 1, 1);
    else
        ScriptCommand(&g_actorImmunityCommand, m_dwGTAId, 0, 0, 0, 1, 0);
}

// 0x0009c1d0
CActor::~CActor()
{
    Destroy();
}
