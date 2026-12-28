#include "main.h"
#include "net/actorpool.h"

#include "game/actor.h"
#include "game/custommodels.h"
#include "gui/chatwindow.h"

#include <static_assert.h>

// 0x00001660
void CActorPool::UpdateLargestId()
{
    int largest = 0;
    for (int i = 0; i < 1000; ++i)
        if (m_bActorSlotState[i])
            largest = i;
    m_iLargestID = largest;
}

// 0x000016c0
CActorPool::CActorPool()
{
    for (int i = 0; i < 1000; ++i)
    {
        m_bActorSlotState[i] = 0;
        m_pActors[i] = 0;
        m_pGTAActors[i] = 0;
    }
    m_iLargestID = 0;
}

// 0x000016f0
BOOL CActorPool::Delete(WORD id)
{
    if (!GetSlotState(id) || !m_pActors[id])
        return FALSE;
    CActor* actor = m_pActors[id];
    m_bActorSlotState[id] = 0;
    delete actor;
    m_pActors[id] = 0;
    m_pGTAActors[id] = 0;
    UpdateLargestId();
    return TRUE;
}

// the original has an empty two-argument function here, called from nothing
// 0x00001760
void __stdcall ActorPoolUnused(int, int)
{
}

// 0x00001770
WORD CActorPool::FindInRay(float maxCameraDistance, const VECTOR* origin, const VECTOR* end, float rayValue)
{
    struct RayPoint
    {
        VECTOR point;
        float value;
        DWORD unknown10;
    };
    STATIC_ASSERT(sizeof(RayPoint) == 20);
    RayPoint from, to;
    from.point.X = origin->X;
    from.point.Y = origin->Y;
    from.point.Z = origin->Z;
    from.value = rayValue;
    to.point.X = end->X;
    to.point.Y = end->Y;
    to.point.Z = end->Z;
    to.value = rayValue;
    // Neither unknown10 word is initialized by native code.
    float closest = 100000.0f;
    DWORD selected = 0xffff;
    for (int i = 0; i <= m_iLargestID; ++i)
    {
        if (!m_bActorSlotState[i])
            continue;
        CActor* actor = GetAt((WORD)i);
        if (!actor || !actor->DoesExist())
            continue;
        if (!(actor->GetDistanceToCamera() < maxCameraDistance))
            continue;
        VECTOR centre;
        actor->GetBoundCentre(&centre);
        if (!GameTestEntityLineSphere(&from.point, &to.point, actor->m_pEntity, &centre, 1.5f, 1))
            continue;
        float distance = actor->GetDistanceFromPoint(origin->X, origin->Y, origin->Z);
        if (distance < closest)
        {
            closest = distance;
            selected = i;
        }
    }
    return selected;
}

// 0x000018b0
WORD CActorPool::FindIDFromGtaPtr(void* ped)
{
    int limit = m_iLargestID;
    DWORD actor = 0;
    if (limit >= 0)
    {
        do
        {
            if (ped == m_pGTAActors[actor])
                return actor;
        }
        while ((LONG)++actor <= limit);
    }
    // Native OR AX,FFFF preserves the high half of the terminating counter.
    return 0xffff;
}

// 0x000018e0
CActorPool::~CActorPool()
{
    for (WORD i = 0; i < 1000; ++i)
        Delete(i);
}

// 0x00001900
BOOL CActorPool::New(const ActorCreateInfo* info)
{
    // Native deliberately performs no ID bounds check.
    if (m_pActors[info->id])
    {
        pChatWindow->AddDebugMessage("Warning: actor %u was not deleted", (unsigned)info->id);
        Delete(info->id);
    }
    m_pActors[info->id] = new CActor(info->model, info->position.X, info->position.Y, info->position.Z, info->heading);
    if (m_pActors[info->id])
    {
        // Actor backend is distinct from the base CEntity pointer.
        m_pGTAActors[info->id] = m_pActors[info->id]->m_pPed;
        m_bActorSlotState[info->id] = 1;
        m_pActors[info->id]->SetHealth(info->health);
        if (info->invulnerable)
            m_pActors[info->id]->SetInvulnerable(1);
        else
            m_pActors[info->id]->SetInvulnerable(0);
        m_bState2ee4[info->id] = 1;
        m_bState3e84[info->id] = 0;
        UpdateLargestId();
        if (g_customModels && info->customModel > 20000)
        {
            if (GameIsPedModel(info->customModel))
                m_pActors[info->id]->SetModelIndex(info->customModel);
            else if (g_customModels->DoesExist(info->customModel))
                m_pActors[info->id]->SetModelIndex(info->customModel);
        }
        return TRUE;
    }
    return FALSE;
}
