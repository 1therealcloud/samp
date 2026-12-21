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
#if defined(MATCHING)
// 0x00156b78
BYTE g_unused156B78[12] = {0};
#endif
#if !defined(MATCHING)
// 0x00118130
const float g_objectPoolSecondsPerTick = 0.001f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectPoolSecondsPerTick@@3MB=__real@3a83126f")
static const float g_objectPoolSecondsPerTick_value = 0.001f;
#define g_objectPoolSecondsPerTick g_objectPoolSecondsPerTick_value
#endif


#if !defined(MATCHING)
// 0x00012670
int CObjectPool::GetLargestId()
{
    return largestId;
}

// 0x00012680
DWORD CObjectPool::IsActive(WORD id)
{
    if (id > 2100)
        return 0;
    return *(DWORD*)((BYTE*)this + 4 + id * 4);
}
#endif

// 0x000126a0
void CObjectPool::UpdateLargestId()
{
    int largest = 0;
    for (int i = 0; i < 2100; ++i)
        if (active[i])
            largest = i;
    largestId = largest;
#if defined(MATCHING)
    // the original emits both inline getters at the head of this object
    if (sizeof(int) == 0)
        IsActive((WORD)GetLargestId());
#endif
}

// 0x00012700
CObjectPool::CObjectPool()
{
    for (int i = 0; i < 2100; ++i)
    {
        active[i] = 0;
        objects[i] = 0;
    }
    largestId = 0;
}

// 0x00012730
int CObjectPool::GetCount()
{
    int count = 0;
    const DWORD* slot = active;
    int remaining = 2100;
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
    BYTE* state = (BYTE*)this;
    if (id > 2100 || !*(DWORD*)(state + 4 + id * 4) || !*(CObject**)(state + 0x20d4 + id * 4))
        return FALSE;
    CObject* object = *(CObject**)(state + 0x20d4 + id * 4);
    CCamera* camera = g_pGame->m_pCamera;
    if (camera->m_pAttachedTo == object)
        camera->Attach(0);
    object = *(CObject**)(state + 0x20d4 + id * 4);
    *(DWORD*)(state + 4 + id * 4) = 0;
    delete object;
    *(CObject**)(state + 0x20d4 + id * 4) = 0;
    UpdateLargestId();
    return TRUE;
}

// 0x000127d0
BOOL CObjectPool::Create(WORD id, int model, CVector position, CVector rotation, float drawDistance)
{
    BYTE* state = (BYTE*)this;
    if (*(CObject**)(state + 0x20d4 + id * 4))
        Delete(id);
    BYTE firstHour = 0, lastHour = 0;
    if (model < 0 && g_customModels && g_customModels->IsObjectEntry(model))
    {
        firstHour = g_customModels->GetObjectFirstHour(model);
        lastHour = g_customModels->GetObjectLastHour(model);
        if (!g_customModels->GetLoadedFlag(model) && !g_customModels->LoadObjectEntry(model))
            model = 18631;
    }
    CObject* object = g_pGame->NewObject(model, position.x, position.y, position.z, rotation, drawDistance, firstHour, lastHour);
    *(CObject**)(state + 0x20d4 + id * 4) = object;
    if (object)
    {
        *(DWORD*)(state + 4 + id * 4) = 1;
        UpdateLargestId();
        return TRUE;
    }
    return FALSE;
}

// 0x000128d0
CObject* CObjectPool::Find(void* backend)
{
    int largest = largestId;
    for (int i = 1; i <= largest; ++i)
        if (objects[i] && backend == objects[i]->m_pGameEntity)
            return objects[i];
    return 0;
}

// 0x00012910
int CObjectPool::GetId(void* backend)
{
    int largest = largestId;
    for (int i = 1; i <= largest; ++i)
        if (objects[i] && backend == objects[i]->m_pGameEntity)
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
    float seconds = (float)delta * g_objectPoolSecondsPerTick;
    DWORD i = 0;
    if ((LONG)i <= largestId)
    {
        do
        {
            if (active[i])
                (objects[i])->Process(seconds);
        }
        while ((LONG)++i <= largestId);
    }
    g_objectPoolLastTick = now;
}

// 0x000129d0
void CObjectPool::UpdateAttachedObjectRotations()
{
    DWORD i = 0;
    if ((LONG)i > largestId)
        return;
    do
    {
        if (active[i])
            (objects[i])->UpdateAttachedObjectRotation();
    }
    while ((LONG)++i <= largestId);
}

// 0x00012a10
void CObjectPool::ConstructMaterials()
{
    DWORD i = 0;
    if ((LONG)i <= largestId)
    {
        do
        {
            if (active[i])
            {
                CObject* object = objects[i];
                if (object->hasMaterials)
                    object->ConstructMaterialText();
            }
        }
        while ((LONG)++i <= largestId);
    }
}

// 0x00012a50
void CObjectPool::ShutdownMaterials()
{
    DWORD i = 0;
    if ((LONG)i <= largestId)
    {
        do
        {
            if (active[i])
            {
                CObject* object = objects[i];
                if (object->hasMaterials)
                    object->ShutdownMaterialText();
            }
        }
        while ((LONG)++i <= largestId);
    }
}

// 0x00012a90
void CObjectPool::Draw()
{
    for (int i = 0; i <= largestId; ++i)
        if (active[i])
        {
            CObject* object = objects[i];
            if (object->renderReady && !object->drawLast)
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
    for (int i = 0; i <= largestId; ++i)
        if (active[i] && count < 1000)
        {
            CObject* object = objects[i];
            if (object->renderReady && object->drawLast)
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
    for (int i = 0; i <= largestId; i++)
    {
        if (active[i])
        {
            CObject* object = objects[i];
            if (object && object->IsAdded() && !object->cameraCollisionDisabled && object->GetDistanceToCamera() < 200.0f && !object->IsIgnored())
            {
                if (object->CEntity::TestCollisionShapes(first, second, 1))
                    return true;
            }
        }
    }
    return false;
}

#if defined(MATCHING)
// 0x00012d70
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) WORD CObjectPool::FindInRay(float maxDistance, const CVector* origin, const CVector* end)
{
    // clang-format off
    __asm {
        sub esp, 0x3c
        push edi
        mov dword ptr [esp + 8], ecx
        mov edi, dword ptr [esp + 0x48]
        mov eax, dword ptr [edi]
        mov edx, dword ptr [edi + 4]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [edi + 8]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 8]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esp + 0x30]
        mov dword ptr [g_objectPoolRayEnd], edx
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [g_objectPoolRayEnd+4], eax
        mov dword ptr [g_objectPoolRayEnd+8], edx
        mov edx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x38], 0x3e800000
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [g_objectPoolRayEnd+12], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [g_objectPoolRayEnd+16], edx
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [g_objectPoolRayEnd+4], eax
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [g_objectPoolRayOrigin], edx
        mov dword ptr [esp + 0x24], 0x3e800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [g_objectPoolRayOrigin+4], eax
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [g_objectPoolRayOrigin+8], edx
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [g_objectPoolRayOrigin+12], eax
        mov dword ptr [esp + 0x44], edx
        cmp dword ptr [ecx], 0
        mov eax, 0xffff
        mov dword ptr [esp + 4], eax
        mov dword ptr [esp + 0x48], 0
        jl L12f3c
        push ebx
        push ebp
        push esi
        lea ebp, [ecx + 0x20d4]
    L12e42:
        mov eax, dword ptr [ebp - 0x20d0]
        test eax, eax
        je L12f1a
        mov eax, dword ptr [edi + 8]
        mov ecx, dword ptr [edi + 4]
        mov esi, dword ptr [ebp]
        mov edx, dword ptr [edi]
        push eax
        push ecx
        push edx
        mov ecx, esi
        call CEntity::GetDistanceToPoint
        fstp dword ptr [esp + 0x58]
        test esi, esi
        je L12f1a
        mov ecx, esi
        call CObject::IsAdded
        test eax, eax
        je L12f1a
        mov ecx, esi
        call CEntity::GetModelIndex
        cmp eax, 0x4b64
        je L12f1a
        fld dword ptr [esp + 0x58]
        fcomp dword ptr [esp + 0x50]
        fnstsw ax
        test ah, 5
        jp L12f1a
        mov ecx, esi
        call CEntity::GetModelIndex
        push eax
        call GameGetModelCollision
        mov ebx, eax
        test ebx, ebx
        je L12f1a
        mov ecx, esi
        call CEntity::GetCollisionFlag
        test eax, eax
        je L12edb
        mov eax, dword ptr [ebx + 0x2c]
        test eax, eax
        je L12edb
        push 0
        lea eax, [esp + 0x28]
        push eax
        lea ecx, [esp + 0x40]
        push ecx
        mov ecx, esi
        call CEntity::TestCollisionShapes
        jmp L12f06
    L12edb:
        lea edx, [esp + 0x18]
        push edx
        mov ecx, esi
        call CEntity::GetBoundCentre
        mov ecx, dword ptr [esi + 0x40]
        push 1
        push 0x3f800000
        lea eax, [esp + 0x20]
        push eax
        push ecx
        lea edx, [esp + 0x34]
        push edx
        lea eax, [esp + 0x4c]
        push eax
        call GameTestEntityLineSphere
    L12f06:
        test al, al
        je L12f1a
        mov ecx, dword ptr [esp + 0x58]
        mov edx, dword ptr [esp + 0x54]
        mov dword ptr [esp + 0x50], ecx
        mov dword ptr [esp + 0x10], edx
    L12f1a:
        mov eax, dword ptr [esp + 0x54]
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [ecx]
        inc eax
        add ebp, 4
        cmp eax, edx
        mov dword ptr [esp + 0x54], eax
        jle L12e42
        mov ax, word ptr [esp + 0x10]
        pop esi
        pop ebp
        pop ebx
    L12f3c:
        pop edi
        add esp, 0x3c
        ret 0xc
    }
    // clang-format on
}
#else
// 0x00012d70
WORD CObjectPool::FindInRay(float maxDistance, const CVector* origin, const CVector* end)
{
    GameEntityCollisionShape from, to;
    memcpy(from.words, origin, 12);
    from.words[3] = 0x3e800000;
    memcpy(to.words, end, 12);
    to.words[3] = 0x3e800000;
    // Neither native fifth word is written. Copy the opaque representations,
    // including those stack bytes, rather than inventing a zero/default value.
    memcpy(&g_objectPoolRayOrigin, &from, sizeof(from));
    memcpy(&g_objectPoolRayEnd, &to, sizeof(to));
    WORD selected = 0xffff;
    float closest = maxDistance;
    for (int i = 0; i <= largestId; ++i)
        if (active[i])
        {
            CObject* object = objects[i];
            float distance;
            // clang-format off
        // Native calls the distance method even before checking a null object.
        // It also stores ST0 to float before the later comparison.
        __asm {
            mov eax,origin
            push dword ptr [eax+8]
            push dword ptr [eax+4]
            push dword ptr [eax]
            mov ecx,object
            call CEntity::GetDistanceToPoint
            fstp distance
        }
            // clang-format on
            if (!object || !object->IsAdded() || object->GetModelIndex() == 19300 || !(distance < closest)) continue;
            BYTE* collision = (BYTE*)GameGetModelCollision(object->GetModelIndex());
            if (!collision)
                continue;
            DWORD collisionEnabled;
            // clang-format off
        __asm {
            mov ecx,object
            call CEntity::GetCollisionFlag
            mov collisionEnabled,eax
        }
            // clang-format on
            BYTE hit;
            if (collisionEnabled && *(DWORD*)(collision + 0x2c))
                hit = object->CEntity::TestCollisionShapes(&from, &to, 0);
            else
            {
                CVector centre;
                object->GetBoundCentre(&centre);
                hit = GameTestEntityLineSphere((const CVector*)from.words, (const CVector*)to.words, object->m_pGameEntity, &centre, 1.0f, 1);
            }
            if (hit)
            {
                closest = distance;
                selected = (WORD)i;
            }
        }
    return selected;
}
#endif

// 0x00012f50
void DrawObjectPoolCollisionDebug()
{
    if (!g_deviceLabel)
        return;
    CVector origin, end;
    memcpy(&origin, g_objectPoolRayOrigin.words, 12);
    memcpy(&end, g_objectPoolRayEnd.words, 12);
    g_deviceLabel->Draw(&origin, "Sphere1", 0xffffffff, TRUE, FALSE);
    g_deviceLabel->Draw(&end, "Sphere2", 0xffffffff, TRUE, FALSE);
    if (!g_objectPoolRayDebugObject)
    {
        CVector rotation = {0, 0, 0};
        g_objectPoolRayDebugObject = g_pGame->NewObject(3065, 0, 0, 0, rotation, 200.0f, 0, 0);
        g_objectPoolRayDebugObject->SetCollisionFlag(FALSE);
        g_objectPoolRayDebugObject->Add();
    }
    CVector* position = (CVector*)&g_objectPoolRayEnd;
    g_objectPoolRayDebugObject->Teleport(position->x, position->y, position->z);
}

// 0x00013060
CObjectPool::~CObjectPool()
{
    for (int i = 0; i < 2100; ++i)
        Delete((WORD)i);
}
