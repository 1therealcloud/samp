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
    m_pGamePed = 0;
    m_nHandle = 0;
    invulnerable = 0;
    DWORD handle = 0;
    if (!pGame->IsModelAvailable(model))
    {
        pGame->RequestModel(model, 2);
        pGame->LoadRequestedModels();
        if (!pGame->IsModelAvailable(model))
        {
            do
            {
                ::Sleep(1);
            }
            while (!pGame->IsModelAvailable(model));
        }
    }
    ScriptCommand(&create_actor, 5, model, (double)x, (double)y, (double)(z - 1.0f), &handle);
    ScriptCommand(&g_actorHeadingCommand, handle, (double)heading);
    m_nHandle = handle;
    m_pGamePed = GamePool_Ped_GetAt(handle);
    m_pGameEntity = m_pGamePed;
    ScriptCommand(&g_actorConfigurationCommand, m_nHandle, 0);
    ScriptCommand(&g_actorTaskFlagsCommand, m_nHandle, 0x10006);
}

// 0x0009be80
void CActor::Destroy()
{
    void* saved = m_pGamePed;
    // GTA SA virtual address: excluded backend vtable.
    if (saved && GamePool_Ped_GetAt(m_nHandle) && m_pGamePed->vtable != 0x863c40)
    {
        // clang-format off
        __asm {mov ecx,saved}
        __asm {mov ebx,[ecx]}
        __asm {push 1}
        __asm {call dword ptr [ebx]} // clang-format on
        m_pGamePed = 0;
        m_pGameEntity = 0;
        return;
    }
    m_nHandle = 0;
    m_pGamePed = 0;
    m_pGameEntity = 0;
}

// 0x0009bee0
void CActor::PerformAnimation(const char* name, const char* library, float speed, DWORD loop, DWORD lockX, DWORD lockY, DWORD freeze, int time)
{
    int attempts = 0;
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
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
    ScriptCommand(&g_actorAnimationCommand, m_nHandle, name, library, (double)speed, loop, lockX, lockY, freeze, time);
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
    g_actorTaskBackend = m_pGamePed;
    if (g_actorTaskBackend)
        GameClearActorTasks();
}

// 0x0009bff0
void CActor::SetRotation(float heading)
{
    if (!m_pGamePed || !GamePool_Ped_GetAt(m_nHandle))
        return;
    float radians = DegToRad(heading);
    m_pGamePed->targetRotation = radians;
}

// 0x0009c030
float CActor::GetHealth()
{
    if (!m_pGamePed)
        return 0.0f;
    return m_pGamePed->health;
}

// 0x0009c050
void CActor::SetHealth(float health)
{
    if (!m_pGamePed)
        return;
    m_pGamePed->health = health;
    if (m_pGamePed->health <= 0.0f)
        ScriptCommand(&g_actorKillCommand, m_nHandle);
}

// 0x0009c090
float CActor::GetArmour()
{
    if (!m_pGamePed)
        return 0.0f;
    return m_pGamePed->armour;
}

// 0x0009c0b0
void CActor::SetArmour(float armour)
{
    if (m_pGamePed)
        m_pGamePed->armour = armour;
}

// 0x0009c0d0
DWORD CActor::GetStateFlags()
{
    if (!m_pGamePed)
        return 0;
    return m_pGamePed->stateFlags;
}

// 0x0009c0e0
void CActor::SetStateFlags(DWORD flags)
{
    if (m_pGamePed)
        m_pGamePed->stateFlags = flags;
}

// 0x0009c100
BOOL CActor::IsDead()
{
    return !m_pGamePed || !(m_pGamePed->health > 0.0f);
}

// 0x0009c130
BYTE CActor::GetPedState()
{
    return *(BYTE*)&m_pGamePed->state;
}

// 0x0009c140
void CActor::SetPedState(BYTE value)
{
    if (m_pGamePed)
        m_pGamePed->state = value;
}
// 0x0009c160
DWORD CActor::HasVehicleFlag()
{
    if (!m_pGamePed)
        return 0;
    return (m_pGamePed->stateFlags >> 8) & 1;
}

// 0x0009c180
void CActor::SetInvulnerable(BYTE enabled)
{
    if (!m_pGamePed)
        return;
    invulnerable = enabled;
    if (enabled)
        ScriptCommand(&g_actorImmunityCommand, m_nHandle, 1, 1, 1, 1, 1);
    else
        ScriptCommand(&g_actorImmunityCommand, m_nHandle, 0, 0, 0, 1, 0);
}

// 0x0009c1d0
CActor::~CActor()
{
    Destroy();
}
