#include "main.h"
#include "net/objectpool.h"

#include "game/custommodels.h"
#include "gui/gui.h"
#include "gui/label.h"

#include <GetTime.h>

#include <string.h>
// 0x00156b48
GameEntityCollisionShape g_objectPoolRayEnd = {0};
// 0x00156b5c
GameEntityCollisionShape g_objectPoolRayOrigin = {0};
// 0x00156b70
CObject* g_objectPoolRayDebugObject = 0;
// 0x00156b74
DWORD g_objectPoolLastTick = 0;
// 0x00156b78
DWORD dwObjectPoolUnused1 = 0;
// 0x00156b7c
DWORD dwObjectPoolUnused2 = 0;
// 0x00156b80
DWORD dwObjectPoolUnused3 = 0;

// 0x000126a0
void CObjectPool::UpdateLargestId()
{
    int largest = 0;
    for (int i = 0; i < 1000; ++i)
        if (m_bObjectSlotState[i])
            largest = i;
    m_iLargestID = largest;
}

// 0x00012700
CObjectPool::CObjectPool()
{
    for (int i = 0; i < 1000; ++i)
    {
        m_bObjectSlotState[i] = 0;
        m_pObjects[i] = 0;
    }
    m_iLargestID = 0;
}

// 0x00012730
int CObjectPool::GetCount()
{
    int count = 0;
    const DWORD* slot = m_bObjectSlotState;
    int remaining = 1000;
    do
    {
        if (*slot)
            ++count;
        ++slot;
    }
    while (--remaining);
    return count;
}

// 0x00012750
BOOL CObjectPool::Delete(WORD id)
{
    if (!GetSlotState(id) || !m_pObjects[id])
        return FALSE;
    CObject* object = m_pObjects[id];
    CCamera* camera = pGame->m_pGameCamera;
    if (camera->m_pAttachedTo == object)
        camera->Attach(0);
    object = m_pObjects[id];
    m_bObjectSlotState[id] = 0;
    delete object;
    m_pObjects[id] = 0;
    UpdateLargestId();
    return TRUE;
}

// 0x000127d0
BOOL CObjectPool::New(WORD id, int model, VECTOR position, VECTOR rotation, float drawDistance)
{
    if (m_pObjects[id])
        Delete(id);
    BYTE firstHour = 0, lastHour = 0;
    if (model < 0 && g_customModels && g_customModels->IsObjectEntry(model))
    {
        firstHour = g_customModels->GetObjectFirstHour(model);
        lastHour = g_customModels->GetObjectLastHour(model);
        if (!g_customModels->GetLoadedFlag(model) && !g_customModels->LoadObjectEntry(model))
            model = 18631;
    }
    CObject* object = pGame->NewObject(model, position.X, position.Y, position.Z, rotation, drawDistance, firstHour, lastHour);
    m_pObjects[id] = object;
    if (object)
    {
        m_bObjectSlotState[id] = 1;
        UpdateLargestId();
        return TRUE;
    }
    return FALSE;
}

// 0x000128d0
CObject* CObjectPool::GetFromGtaPtr(void* backend)
{
    int largest = m_iLargestID;
    for (int i = 1; i <= largest; ++i)
        if (m_pObjects[i] && backend == m_pObjects[i]->m_pEntity)
            return m_pObjects[i];
    return 0;
}

// 0x00012910
int CObjectPool::FindIDFromGtaPtr(void* backend)
{
    int largest = m_iLargestID;
    for (int i = 1; i <= largest; ++i)
        if (m_pObjects[i] && backend == m_pObjects[i]->m_pEntity)
            return i;
    return 0xffff;
}

// 0x00012950
void CObjectPool::Process()
{
    if (!g_objectPoolLastTick)
        g_objectPoolLastTick = RakNet::GetTime();
    DWORD now = RakNet::GetTime();
    LONG delta = (LONG)(now - g_objectPoolLastTick);
    float seconds = (float)delta * 0.001f;
    DWORD i = 0;
    if ((LONG)i <= m_iLargestID)
    {
        do
        {
            if (m_bObjectSlotState[i])
                (m_pObjects[i])->Process(seconds);
        }
        while ((LONG)++i <= m_iLargestID);
    }
    g_objectPoolLastTick = now;
}

// 0x000129d0
void CObjectPool::UpdateAttachedObjectRotations()
{
    DWORD i = 0;
    if ((LONG)i > m_iLargestID)
        return;
    do
    {
        if (m_bObjectSlotState[i])
            (m_pObjects[i])->UpdateAttachedObjectRotation();
    }
    while ((LONG)++i <= m_iLargestID);
}

// 0x00012a10
void CObjectPool::ConstructMaterials()
{
    DWORD i = 0;
    if ((LONG)i <= m_iLargestID)
    {
        do
        {
            if (m_bObjectSlotState[i])
            {
                CObject* object = m_pObjects[i];
                if (object->m_bHasMaterials)
                    object->ConstructMaterialText();
            }
        }
        while ((LONG)++i <= m_iLargestID);
    }
}

// 0x00012a50
void CObjectPool::ShutdownMaterials()
{
    DWORD i = 0;
    if ((LONG)i <= m_iLargestID)
    {
        do
        {
            if (m_bObjectSlotState[i])
            {
                CObject* object = m_pObjects[i];
                if (object->m_bHasMaterials)
                    object->ShutdownMaterialText();
            }
        }
        while ((LONG)++i <= m_iLargestID);
    }
}

// 0x00012a90
void CObjectPool::Draw()
{
    for (int i = 0; i <= m_iLargestID; ++i)
        if (m_bObjectSlotState[i])
        {
            CObject* object = m_pObjects[i];
            if (object->m_byteRenderReady && !object->m_byteDrawLast)
                object->Draw();
        }
}

// 0x00012ad0
void CObjectPool::DrawLast()
{
    float distances[1000];
    CObject* ordered[1000];
    memset(distances, 0, sizeof(distances));
    memset(ordered, 0, sizeof(ordered));
    int count = 0;
    for (int i = 0; i <= m_iLargestID; ++i)
        if (m_bObjectSlotState[i] && count < 1000)
        {
            CObject* object = m_pObjects[i];
            if (object->m_byteRenderReady && object->m_byteDrawLast)
            {
                ordered[count] = object;
                distances[count] = object->GetDistanceToCamera();
                ++count;
            }
        }
    for (int pass = 0; pass < count - 1; pass++)
        for (int i = 0; i < count - 1 - pass; i++)
            if (distances[i + 1] > distances[i])
            {
                float distance = distances[i];
                CObject* object = ordered[i];
                distances[i] = distances[i + 1];
                distances[i + 1] = distance;
                ordered[i] = ordered[i + 1];
                ordered[i + 1] = object;
            }
    for (int j = 0; j < count; ++j)
        if (ordered[j])
            ordered[j]->Draw();
}

// 0x00012ce0
bool CObjectPool::TestCollisionShapes(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second)
{
    for (int i = 0; i <= m_iLargestID; i++)
    {
        if (m_bObjectSlotState[i])
        {
            CObject* object = m_pObjects[i];
            if (object && object->IsAdded() && !object->m_byteCameraCollisionDisabled && object->GetDistanceToCamera() < 200.0f && !object->IsIgnored())
            {
                if (object->CEntity::TestCollisionShapes(first, second, 1))
                    return true;
            }
        }
    }
    return false;
}

// 0x00012d70
WORD CObjectPool::FindInRay(float maxDistance, const VECTOR* origin, const VECTOR* end)
{
    struct RaySphere
    {
        VECTOR centre;
        float radius;
        DWORD surface; // never set, copied as it is
    };
    RaySphere from, to;
    from.centre.X = origin->X;
    from.centre.Y = origin->Y;
    from.centre.Z = origin->Z;
    from.radius = 0.25f;
    to.centre.X = end->X;
    to.centre.Y = end->Y;
    to.centre.Z = end->Z;
    to.radius = 0.25f;
    *(RaySphere*)&g_objectPoolRayOrigin = from;
    *(RaySphere*)&g_objectPoolRayEnd = to;
    WORD selected = 0xffff;
    float closest = maxDistance;
    for (int i = 0; i <= GetLargestId(); i++)
    {
        if (!m_bObjectSlotState[i])
            continue;
        CObject* object = m_pObjects[i];
        // the distance is taken before the null check
        float distance = object->GetDistanceFromPoint(origin->X, origin->Y, origin->Z);
        if (!object || !object->IsAdded() || object->GetModelIndex() == 19300 || !(distance < closest))
            continue;
        GameCollision* collision = GameGetModelCollision(object->GetModelIndex());
        if (!collision)
            continue;
        if (object->GetCollisionFlag() && collision->data)
        {
            if (!object->CEntity::TestCollisionShapes((GameEntityCollisionShape*)&from, (GameEntityCollisionShape*)&to, 0))
                continue;
        }
        else
        {
            VECTOR centre;
            object->GetBoundCentre(&centre);
            if (!GameTestEntityLineSphere((const VECTOR*)&from, (const VECTOR*)&to, object->m_pEntity, &centre, 1.0f, 1))
                continue;
        }
        closest = distance;
        selected = (WORD)i;
    }
    return selected;
}

// 0x00012f50
void DrawObjectPoolCollisionDebug()
{
    if (!pLabel)
        return;
    VECTOR origin, end;
    memcpy(&origin, &g_objectPoolRayOrigin.position, 12);
    memcpy(&end, &g_objectPoolRayEnd.position, 12);
    pLabel->Draw(&origin, "Sphere1", 0xffffffff, TRUE, FALSE);
    pLabel->Draw(&end, "Sphere2", 0xffffffff, TRUE, FALSE);
    if (!g_objectPoolRayDebugObject)
    {
        VECTOR rotation = {0, 0, 0};
        g_objectPoolRayDebugObject = pGame->NewObject(3065, 0, 0, 0, rotation, 200.0f, 0, 0);
        g_objectPoolRayDebugObject->SetCollisionFlag(FALSE);
        g_objectPoolRayDebugObject->Add();
    }
    VECTOR* position = (VECTOR*)&g_objectPoolRayEnd;
    g_objectPoolRayDebugObject->TeleportTo(position->X, position->Y, position->Z);
}

// 0x00013060
CObjectPool::~CObjectPool()
{
    for (int i = 0; i < 1000; ++i)
        Delete((WORD)i);
}
