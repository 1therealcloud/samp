#include "game/entity.h"

#include "game/camera.h"
#include "game/game.h"
#include "game/scripting.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "main.h"

#include <math.h>
#include <string.h>

#if defined(MATCHING)
#include "net/localplayer.h"
#if defined(MATCHING)
// asm takes these by address
#undef g_chatBubbleHeightLift
extern const float g_chatBubbleHeightLift;
#undef g_entityEulerSign
extern const float g_entityEulerSign;
#undef g_objectDegreesToRadians
extern const float g_objectDegreesToRadians;
#undef g_objectScaleLowerBound
extern const float g_objectScaleLowerBound;
#endif
#endif
#if !defined(MATCHING)
// 0x001181b8
extern const float g_entityRadiansToDegrees = 57.2957763671875f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_entityRadiansToDegrees@@3MB=__real@42652ee0")
#define g_entityRadiansToDegrees (57.2957763671875f)
#endif
extern const float g_entityEulerSign;

#if !defined(MATCHING)
// 0x0011e644
const float g_entityUnavailableDistance = 100000.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_entityUnavailableDistance@@3MB=__real@47c35000")
#define g_entityUnavailableDistance (100000.0f)
#endif
#if defined(MATCHING)
// asm takes these by address
#pragma comment(linker, "/alternatename:?g_entityRadiansToDegreesAsm@@3MB=__real@42652ee0")
extern const float g_entityRadiansToDegreesAsm;
#else
#define g_entityRadiansToDegreesAsm g_entityRadiansToDegrees
#endif
// 0x0011e604
const Scripting::OpcodeInfo g_entityTeleportCommand = {0x7c7, {0x69, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0018de4c
GameEntityCollisionShape g_entityCollisionShapeB = {0};
// 0x0018de60
GameEntityCollisionShape g_entityCollisionShapeA = {0};
#if defined(MATCHING)
// 0x0018de74
DWORD g_unused18DE74 = 0;
// 0x0018de78
DWORD g_unused18DE78 = 0;
#endif
// 0x0018de7c
void* g_entityCollisionEntity = 0;

// 0x0009e950
void CEntity::GetMatrix(CMatrix* matrix)
{
    if (!m_pEntity || !m_pEntity->matrix)
        return;
    matrix->right.x = m_pEntity->matrix->right.x;
    matrix->right.y = m_pEntity->matrix->right.y;
    matrix->right.z = m_pEntity->matrix->right.z;
    matrix->up.x = m_pEntity->matrix->up.x;
    matrix->up.y = m_pEntity->matrix->up.y;
    matrix->up.z = m_pEntity->matrix->up.z;
    matrix->at.x = m_pEntity->matrix->at.x;
    matrix->at.y = m_pEntity->matrix->at.y;
    matrix->at.z = m_pEntity->matrix->at.z;
    matrix->position.x = m_pEntity->matrix->position.x;
    matrix->position.y = m_pEntity->matrix->position.y;
    matrix->position.z = m_pEntity->matrix->position.z;
}

// 0x0009ea00
void CEntity::SetMatrix(CMatrix matrix)
{
    if (!m_pEntity || !m_pEntity->matrix)
        return;
    m_pEntity->matrix->right.x = matrix.right.x;
    m_pEntity->matrix->right.y = matrix.right.y;
    m_pEntity->matrix->right.z = matrix.right.z;
    m_pEntity->matrix->up.x = matrix.up.x;
    m_pEntity->matrix->up.y = matrix.up.y;
    m_pEntity->matrix->up.z = matrix.up.z;
    m_pEntity->matrix->at.x = matrix.at.x;
    m_pEntity->matrix->at.y = matrix.at.y;
    m_pEntity->matrix->at.z = matrix.at.z;
    m_pEntity->matrix->position.x = matrix.position.x;
    m_pEntity->matrix->position.y = matrix.position.y;
    m_pEntity->matrix->position.z = matrix.position.z;
}

// 0x0009eac0
void CEntity::UpdateRwFrame()
{
    if (m_pEntity && (DWORD)m_pEntity->vtable != 0x863c40)
    {
        void* object = m_pEntity->rwObject;
        CMatrix* matrix = m_pEntity->matrix;
        void* entity = m_pGameEntity;
        if (!entity || !object || !matrix)
            return;
        // GTA SA virtual addresses: matrix copy and backend frame update.
        // clang-format off
        __asm {
            mov edx,object
            mov eax,[edx+4]
            add eax,0x10
            push eax
            mov ecx,matrix
            mov edx,0x59ad70
            call edx
            mov ecx,entity
            mov edx,0x532b00
            call edx
        }
        // clang-format on
    }
}

// 0x0009eb20
void CEntity::GetSpeed(CVector* speed)
{
    speed->x = m_pEntity->speed.x;
    speed->y = m_pEntity->speed.y;
    speed->z = m_pEntity->speed.z;
}

// 0x0009eb50
void CEntity::SetSpeed(CVector speed)
{
    m_pEntity->speed.x = speed.x;
    m_pEntity->speed.y = speed.y;
    m_pEntity->speed.z = speed.z;
}

// Native x87 precision/spill boundaries and repeated backend loads are significant.
// History moves from last toward first in place: overlapping copies deliberately cascade.
// 0x0009eb80
void CEntity::SetAveragedSpeed(CVector speed)
{
    int i;
    for (i = 4; i; i--)
    {
        m_aSpeedHistory[i - 1].x = m_aSpeedHistory[i].x;
        m_aSpeedHistory[i - 1].y = m_aSpeedHistory[i].y;
        m_aSpeedHistory[i - 1].z = m_aSpeedHistory[i].z;
    }
    m_aSpeedHistory[4].x = speed.x;
    m_aSpeedHistory[4].y = speed.y;
    m_aSpeedHistory[4].z = speed.z;
    speed.x = speed.y = speed.z = 0.0f;
    for (i = 0; i < 5; i++)
    {
        speed.x += m_aSpeedHistory[i].x;
        speed.y += m_aSpeedHistory[i].y;
        speed.z += m_aSpeedHistory[i].z;
    }
    speed.x *= 0.2f;
    speed.y *= 0.2f;
    speed.z *= 0.2f;
    m_pEntity->speed.x = speed.x;
    m_pEntity->speed.y = speed.y;
    m_pEntity->speed.z = speed.z;
}

// 0x0009ec70
void CEntity::GetTurnSpeed(CVector* speed)
{
    speed->x = m_pEntity->turnSpeed.x;
    speed->y = m_pEntity->turnSpeed.y;
    speed->z = m_pEntity->turnSpeed.z;
}

// 0x0009eca0
void CEntity::SetTurnSpeed(CVector speed)
{
    m_pEntity->turnSpeed.x = speed.x;
    m_pEntity->turnSpeed.y = speed.y;
    m_pEntity->turnSpeed.z = speed.z;
}

// 0x0009ecd0
void CEntity::ApplyTurnSpeed()
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // GTA SA virtual address: ECX thiscall backend.
    // clang-format off
    __asm {
        mov ecx,entity
        mov eax,0x542e20
        call eax
    }
    // clang-format on
}

// GTA returns raw float bits in EAX, not an ST0 float result.
// 0x0009ecf0
float CEntity::GetDistanceFromCentreOfMassToBaseOfModel()
{
    void* entity = m_pGameEntity;
    float distance = 0.0f;
    if (!entity)
        return 0.0f;
    // GTA SA virtual address: result is raw float bits in EAX.
    // clang-format off
    __asm {
        mov ecx,entity
        mov edx,0x536be0
        call edx
        mov distance,eax
    }
    // clang-format on
    return distance;
}

// 0x0009ed30
void CEntity::GetBoundCentre(CVector* centre)
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // GTA SA virtual address: ECX entity, one callee-popped pointer.
    // clang-format off
    __asm {
        push centre
        mov ecx,entity
        mov edx,0x534250
        call edx
    }
    // clang-format on
}

// GTA callees use their original ECX/stack ABI.
// 0x0009ed60
void CEntity::Native009ed60(DWORD argument)
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // clang-format off
    // GTA SA virtual address: 0x00534120; ECX=entity, one callee-popped word.
    __asm {
        push argument
        mov ecx,entity
        mov edx,0x534120
        call edx
    }
    // clang-format on
}

// 0x0009ed90
BOOL CEntity::SetModelIndex(int model)
{
    if (!m_pGameEntity)
        return FALSE;
    BOOL loaded = FALSE;
    int polls = 0;
    if (!g_pGame->IsModelAvailable(model) && !GameGetModelData1c(model))
    {
        g_pGame->RequestModel(model, 2);
        g_pGame->LoadRequestedModels();
        while (!g_pGame->IsModelAvailable(model))
        {
            Sleep(1);
            if (++polls > 200)
            {
                if (g_pChat)
                    g_pChat->AddDebugMessage(g_gameModelTimeoutWarning, model);
                return FALSE;
            }
        }
        loaded = TRUE;
    }
    void* entity = m_pGameEntity;
    // GTA SA virtual slots8/5. Native retains the entity and model through both.
    // clang-format off
    __asm {
        mov esi,entity
        mov edi,model
        mov edx,[esi]
        mov ecx,esi
        call dword ptr [edx+0x20]
        mov eax,[esi]
        mov edx,edi
        push edi
        mov ecx,esi
        mov word ptr [esi+0x22],dx
        call dword ptr [eax+0x14]
    }
    // clang-format on
    return loaded;
}

// 0x0009ee70
int CEntity::GetModelIndex()
{
    return (int)*(short*)((BYTE*)m_pGameEntity + 0x22);
}

// 0x0009ee80
void CEntity::Teleport(float x, float y, float z)
{
    void* entity = m_pGameEntity;
    if (entity && *(DWORD*)entity != 0x863c40)
    {
        short model = *(short*)((BYTE*)entity + 0x22);
        if (model == 0x21a || model == 0x219 || model == 0x1c1)
            Scripting::ProcessCommand(&g_entityTeleportCommand, m_nHandle, (double)x, (double)y, (double)z);
        else
        {
            // clang-format off
            __asm {
                mov ecx,entity
                mov edx,[ecx]
                push 0
                push z
                push y
                push x
                call dword ptr [edx+0x38]
            }
            // clang-format on
        }
    }
}

// Native thiscall; preserve uninitialized GetMatrix outputs and extended ST0.
// 0x0009ef00
float CEntity::GetDistanceToLocalPlayer()
{
    CMatrix matrix, from;
    CPed* playerPed = g_pGame->GetPlayerPed();
    if (!playerPed)
        return 100000.0f;
    GetMatrix(&matrix);
    if (g_pNetGame)
    {
        CLocalPlayer* player = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalPlayer();
        if (player && (player->IsSpectating() || player->GetRCModeState()))
            g_pGame->GetCamera()->GetMatrix(&from);
        else
            playerPed->GetMatrix(&from);
    }
    else
        playerPed->GetMatrix(&from);
    float z = matrix.position.z - from.position.z;
    float y = matrix.position.y - from.position.y;
    float x = matrix.position.x - from.position.x;
    return (float)sqrt(x * x + y * y + z * z);
}

// Native thiscall; preserve uninitialized GetMatrix outputs and extended ST0.
// 0x0009efd0
float CEntity::GetDistanceToCamera()
{
    if (!m_pEntity || (DWORD)m_pEntity->vtable == 0x863c40)
        return g_entityUnavailableDistance;
    CMatrix matrix;
    GetMatrix(&matrix);
    // GTA SA camera position; native reads Z, Y, X.
    float z = matrix.position.z - *(const float*)0xb6f9d4;
    float y = matrix.position.y - *(const float*)0xb6f9d0;
    float x = matrix.position.x - *(const float*)0xb6f9cc;
    return (float)sqrt(x * x + y * y + z * z);
}

// Native thiscall; preserve uninitialized GetMatrix outputs and extended ST0.
// 0x0009f030
float CEntity::GetDistanceToLocalPlayerNoHeight()
{
    CMatrix matrix, from;
    CPed* playerPed = g_pGame->GetPlayerPed();
    if (!playerPed)
        return 100000.0f;
    GetMatrix(&matrix);
    if (g_pNetGame)
    {
        CLocalPlayer* player = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalPlayer();
        if (player && (player->IsSpectating() || player->GetRCModeState()))
            g_pGame->GetCamera()->GetMatrix(&from);
        else
            playerPed->GetMatrix(&from);
    }
    else
        playerPed->GetMatrix(&from);
    float y = matrix.position.y - from.position.y;
    float x = matrix.position.x - from.position.x;
    return (float)sqrt(x * x + y * y);
}

// clang-format on
// 0x0009f0f0
float CEntity::GetDistanceToPoint(float x, float y, float z)
{
    CMatrix matrix;
    GetMatrix(&matrix);
    float dz = matrix.position.z - z;
    float dy = matrix.position.y - y;
    float dx = matrix.position.x - x;
    return (float)sqrt(dx * dx + dy * dy + dz * dz);
}

// 0x0009f140
void CEntity::Add()
{
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40 && !*(DWORD*)((BYTE*)m_pGameEntity + 0xb4))
    {
        CVector zero = {0.0f, 0.0f, 0.0f};
        SetSpeed(zero);
        SetTurnSpeed(zero);
        GameWorldAdd(m_pGameEntity);
        CMatrix matrix;
        GetMatrix(&matrix);
        Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
    }
}

// 0x0009f210
BOOL CEntity::DoesExist()
{
    return m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40 && *(DWORD*)((BYTE*)m_pGameEntity + 0xb4) ? TRUE : FALSE;
}

// 0x0009f240
void CEntity::Remove()
{
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40 && *(DWORD*)((BYTE*)m_pGameEntity + 0xb4))
        GameWorldRemove(m_pGameEntity);
}

// 0x0009f260
BOOL CEntity::EnforceWorldBoundries(float positiveX, float negativeX, float positiveY, float negativeY)
{
    if (!m_pEntity)
        return FALSE;
    CMatrix matrix;
    CVector speed;
    GetMatrix(&matrix);
    GetSpeed(&speed);
    if (matrix.position.x > positiveX)
    {
        if (speed.x != 0.0f)
        {
            speed.x = -0.2f;
            speed.z = 0.1f;
        }
        SetSpeed(speed);
        matrix.position.z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    else if (matrix.position.x < negativeX)
    {
        if (speed.x != 0.0f)
        {
            speed.x = 0.2f;
            speed.z = 0.1f;
        }
        SetSpeed(speed);
        matrix.position.z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    else if (matrix.position.y > positiveY)
    {
        if (speed.y != 0.0f)
        {
            speed.y = -0.2f;
            speed.z = 0.1f;
        }
        SetSpeed(speed);
        matrix.position.z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    else if (matrix.position.y < negativeY)
    {
        if (speed.y != 0.0f)
        {
            speed.y = 0.2f;
            speed.z = 0.1f;
        }
        SetSpeed(speed);
        matrix.position.z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    return FALSE;
}

// 0x0009f400
BOOL CEntity::HasExceededWorldBoundries(float positiveX, float negativeX, float positiveY, float negativeY)
{
    if (!m_pEntity)
        return FALSE;
    CMatrix matrix;
    GetMatrix(&matrix);
    if (matrix.position.x > positiveX)
        return TRUE;
    else if (matrix.position.x < negativeX)
        return TRUE;
    else if (matrix.position.y > positiveY)
        return TRUE;
    else if (matrix.position.y < negativeY)
        return TRUE;
    return FALSE;
}

// 0x0009f470
void CEntity::SetCollisionFlag(BOOL enabled)
{
    if (m_pEntity && (DWORD)m_pEntity->vtable != 0x863c40)
    {
        if (enabled)
            m_pEntity->flags |= 1;
        else
            m_pEntity->flags &= ~1u;
    }
}

// 0x0009f4a0
DWORD CEntity::GetCollisionFlag()
{
    if (!m_pEntity || (DWORD)m_pEntity->vtable == 0x863c40)
        return 1;
    return *(BYTE*)&m_pEntity->flags & 1;
}
// 0x0009f4c0
void CEntity::SetCollisionProcessed(BOOL processed)
{
    if (m_pEntity && (DWORD)m_pEntity->vtable != 0x863c40)
    {
        if (processed)
            m_pEntity->flags &= 0x7ffffffd;
        else
            m_pEntity->flags |= 0x80000002;
    }
}

// 0x0009f500
void CEntity::SetBackendFlag40000(BOOL enabled)
{
    if (!m_pGameEntity || *(DWORD*)m_pGameEntity == 0x863c40)
        return;
    if (enabled)
        *(DWORD*)((BYTE*)m_pGameEntity + 0x1c) |= 0x40000;
    else
    {
        *(DWORD*)((BYTE*)m_pGameEntity + 0x1c) &= ~0x40000u;
        Add();
    }
}

// 0x0009f540
void CEntity::SetBackendFlags80400()
{
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40)
        *(DWORD*)((BYTE*)m_pGameEntity + 0x1c) |= 0x80400;
}

// 0x0009f560
void CEntity::SetBackendHighFlag()
{
    DWORD* backend = (DWORD*)m_pGameEntity;
    if (backend && *backend != 0x863c40)
        backend[7] |= 0x80000000;
}
// 0x0009f580
void CEntity::SetBackendFlag2000(BOOL clear)
{
    if (!m_pEntity || (DWORD)m_pEntity->vtable == 0x863c40)
        return;
    DWORD entity = (DWORD)m_pEntity;
    // Tests bit 13 of the physical flags.
    // clang-format off
    if (!clear)
    {
        __asm mov edx,entity
        __asm mov eax,[edx+0x40]
        __asm or ah,0x20
        __asm mov [edx+0x40],eax
    }
    else
    {
        __asm mov edx,entity
        __asm mov eax,[edx+0x40]
        __asm and ah,0xdf
        __asm mov [edx+0x40],eax
    }
    // clang-format on
}

// 0x0009f5c0
void CEntity::ClearBackendFlag8()
{
    if (m_pGameEntity)
        *(DWORD*)((BYTE*)m_pGameEntity + 0x40) &= 0xfffffff7;
}

// GTA callees use their original ECX/stack ABI.
// 0x0009f5d0
void CEntity::Native009f5d0(DWORD argument)
{
    if (!m_pEntity || !m_pEntity->rwObject || (DWORD)m_pEntity->vtable == 0x863c40)
        return;
    void* entity = m_pGameEntity;
    // GTA SA virtual addresses: 0x00863C40 sentinel; 0x00732B00 cdecl backend.
    // Native reloads the render pointer after its presence/sentinel checks.
    // clang-format off
    __asm {
        mov eax,entity
        mov edx,[eax+0x18]
        push argument
        push edx
        mov eax,0x732b00
        call eax
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x0009f610
DWORD CEntity::GetRwObjectWord38()
{
    void* backend = m_pGameEntity;
    if (!backend)
        return 0;
    BYTE* object = *(BYTE**)((BYTE*)backend + 0x18);
    if (!object || *(DWORD*)backend == 0x863c40)
        return 0;
    return *(DWORD*)(object + 0x38);
}

// Native x87 precision/spill boundaries and repeated backend loads are significant.
// 0x0009f630
void CEntity::SetEulerRotation(float x, float y, float z)
{
    x *= 0.01745329238474369f;
    y *= 0.01745329238474369f;
    z *= 0.01745329238474369f;
    float cx = (float)cos(x);
    float sx = (float)sin(x);
    float cy = (float)cos(y);
    float sy = (float)sin(y);
    float cz = (float)cos(z);
    float sz = (float)sin(z);
    float szsx = sz * sx;
    float czsx = cz * sx;
#define EULER_MATRIX ((float*)*(BYTE**)((BYTE*)m_pGameEntity + 0x14))
    EULER_MATRIX[0] = cz * cy - szsx * sy;
    EULER_MATRIX[1] = czsx * sy + sz * cy;
    EULER_MATRIX[2] = -(sy * cx);
    EULER_MATRIX[4] = -(sz * cx);
    EULER_MATRIX[5] = cz * cx;
    EULER_MATRIX[6] = sx;
    EULER_MATRIX[8] = szsx * cy + cz * sy;
    EULER_MATRIX[9] = sz * sy - czsx * cy;
    EULER_MATRIX[10] = cy * cx;
#undef EULER_MATRIX
}

// 0x0009f730
void CEntity::GetEulerInverted(float* x, float* y, float* z)
{
    if (m_pGameEntity)
    {
        void* matrix = *(void**)((BYTE*)m_pGameEntity + 0x14);
        if (matrix)
        {
            // GTA SA virtual address: ECX matrix and four callee-popped words.
            // clang-format off
            __asm {
                push 0x15
                push z
                push y
                push x
                mov ecx,matrix
                mov eax,0x59a840
                call eax
            }
            // clang-format on
        }
        // clang-format off
        // Keep the two native x87 multiplies and the store only at the end.
        __asm {
            mov eax,x
            fld dword ptr [eax]
            fmul g_entityRadiansToDegreesAsm
            fmul g_entityEulerSign
            fstp dword ptr [eax]
            mov eax,y
            fld dword ptr [eax]
            fmul g_entityRadiansToDegreesAsm
            fmul g_entityEulerSign
            fstp dword ptr [eax]
            mov eax,z
            fld dword ptr [eax]
            fmul g_entityRadiansToDegreesAsm
            fmul g_entityEulerSign
            fstp dword ptr [eax]
        }
        // clang-format on
    }
}

// 0x0009f7a0
void CEntity::GetRwMatrixAngles(float* x, float* y, float* z)
{
    if (!m_pGameEntity)
        return;
    CMatrix* matrix = *(CMatrix**)((BYTE*)m_pGameEntity + 0x14);
    if (!matrix)
        return;
    float angle = 0;
    GameQueryRwMatrixAngle(matrix, 0, &angle);
    *x = angle;
    GameQueryRwMatrixAngle(matrix, 1, &angle);
    *y = angle;
    GameQueryRwMatrixAngle(matrix, 2, &angle);
    *z = angle;
}

// GTA callees use their original ECX/stack ABI.
// 0x0009f810
void CEntity::Native009f810(DWORD a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, DWORD a6)
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // clang-format off
    // GTA SA virtual address: 0x00542A50; six raw words, callee pops 24 bytes.
    __asm {
        push a6
        push a5
        push a4
        push a3
        push a2
        push a1
        mov eax,0x542a50
        mov ecx,entity
        call eax
    }
    // clang-format on
}

// GTA callees use their original ECX/stack ABI.
// 0x0009f840
void CEntity::Native009f840(DWORD argument)
{
    void* entity = m_pGameEntity;
    if (!entity)
        return;
    // GTA SA virtual address: ECX subobject, two callee-popped words.
    // clang-format off
    __asm {
        push 0
        push argument
        mov edx,entity
        lea ecx,[edx+0x138]
        mov edx,0x4f6420
        call edx
    }
    // clang-format on
}

// 0x0009f870
int CEntity::GetModelAtomicCount()
{
    if (m_pEntity)
    {
        DWORD clump = GameGetModelData1c(m_pEntity->model);
        if (clump)
            return GameRwCountClumpAtomics((void*)clump);
    }
    return -1;
}

// 0x0009f8a0
DWORD* CEntity::GetRwObject()
{
    if (!m_pEntity)
        return 0;
    return m_pEntity->rwObject;
}
// clang-format on

// Does not use incoming ECX.
// GTA SA virtual addresses: 0x00733160 and 0x00553260.
// 0x0009f8b0
void __cdecl GameDetachBackendRwObject(void* entity, void* object)
{
    if (!entity || !object)
        return;
    __try
    {
        DWORD vtable = *(DWORD*)entity;
        void* self = entity;
        // clang-format off
        __asm {
            // eax still holds the entity here
            mov ax, word ptr [eax + 0x22]
            cmp ax, 400
            jl not_vehicle
            cmp ax, 611
            jg not_vehicle
            push object
            mov edx, 0x733160
            call edx
            pop edx
        not_vehicle:
            mov eax, vtable
            mov ecx, self
            call dword ptr [eax + 0x44]
            mov eax, vtable
            mov ecx, self
            call dword ptr [eax + 0x48]
            push self
            mov edx, 0x553260
            call edx
            pop edx
        }
        // clang-format on
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s113"))
    {}
}

// 0x0018de60

// GTA callees use their original ECX/stack ABI.
// clang-format off
// 0x0009f960
void CEntity::Native009f960()
{
    DWORD vtable = m_pEntity->vtable;
    DWORD entity = (DWORD)m_pEntity;
    DWORD rwObject = !m_pEntity ? 0 : (DWORD)m_pEntity->rwObject;
    if (m_pEntity->model >= 400 && m_pEntity->model <= 611 && rwObject)
    {
        // clang-format off
        __asm {
            push rwObject
            mov edx, 0x733160
            call edx
            pop edx
        }
        // clang-format on
    }
    // clang-format off
    __asm {
        mov eax, vtable
        mov ecx, entity
        call dword ptr [eax+0x44]
    }
    // clang-format on
    if (m_pEntity->model >= 400 && m_pEntity->model <= 611)
    {
        if (rwObject)
        {
            // clang-format off
            __asm {
                push entity
                mov edx, 0x553260
                call edx
                pop edx
            }
            // clang-format on
        }
    }
    else if (rwObject)
    {
        // clang-format off
        __asm {
            push entity
            mov edx, 0x553260
            call edx
            pop edx
        }
        // clang-format on
    }
}

// 0x0009f9f0
void CEntity::DeleteRwObject()
{
    if (m_pEntity && m_pEntity->rwObject)
    {
        void* entity = m_pGameEntity;
        // GTA SA vtable slot8, ECX entity.
        // clang-format off
        __asm {
            mov ecx,entity
            mov eax,[ecx]
            call dword ptr [eax+0x20]
        }
        // clang-format on
    }
}

// GTA vtable slot 10 (+28), ProcessControl. Native does not check backend.
// 0x0009fa20
void CEntity::ProcessControl()
{
    DWORD vtable = m_pEntity->vtable;
    void* entity = m_pGameEntity;
    // GTA SA vtable slot10; no null check in native.
    // clang-format off
    __asm {
        mov eax,vtable
        mov ecx,entity
        call dword ptr [eax+0x28]
    }
    // clang-format on
}

// 0x0009fa40
bool CEntity::TestCollisionShapes(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second, BYTE mode)
{
    if (!m_pEntity || m_pEntity->vtable == 0x863c40)
        return false;
    float radius = GameGetModelCollisionRadius(m_pEntity->model);
    if (radius <= 0.0f)
        return false;
    g_entityCollisionShapeA = *first;
    g_entityCollisionShapeB = *second;
    g_entityCollisionEntity = m_pEntity;
    if (mode)
    {
        if (GameEntityCollisionQueryDirect(&g_entityCollisionShapeA, &g_entityCollisionShapeB, g_entityCollisionEntity))
            return true;
    }
    else if (GameEntityCollisionQueryScoped(&g_entityCollisionShapeA, &g_entityCollisionShapeB, g_entityCollisionEntity))
        return true;
    return false;
}

// 0x0009fb20
bool CEntity::IsIgnored()
{
    if (m_pGameEntity && m_pGameEntity == *(void**)0xb7cd68)
        return true;
    return false;
}

// clang-format off
// 0x0009fb40
__declspec(naked) void CEntity::ApplyMatrix(CMatrix matrix)
{
    enum {
        Backend = offsetof(CEntity, m_pGameEntity),
        Matrix = offsetof(EntityBackendPrefix, matrix),
        MatrixBytes = sizeof(CMatrix), MatrixWords = sizeof(CMatrix) / sizeof(DWORD),
        FrameBytes = 8, TableLocal = 8, EntityLocal = 4,
        Slot3 = 3 * sizeof(DWORD), Slot2 = 2 * sizeof(DWORD)
    };
    __asm {
        push ebp
        mov ebp,esp
        sub esp,FrameBytes
        push ebx
        mov ebx,ecx
        mov eax,[ebx+Backend]
        test eax,eax
        push esi
        push edi
        jz matrix_done
        mov ecx,[eax+Matrix]
        test ecx,ecx
        jz matrix_done
        mov ecx,eax
        mov edx,[ecx]
        mov [ebp-TableLocal],edx
        mov [ebp-EntityLocal],eax
        mov eax,[ebp-TableLocal]
        mov ecx,[ebp-EntityLocal]
        call dword ptr [eax+Slot3]
        sub esp,MatrixBytes
        mov edi,esp
        mov ecx,MatrixWords
        lea esi,[ebp+8]
        rep movsd
        mov ecx,ebx
        call CEntity::SetMatrix
        mov ecx,ebx
        call CEntity::UpdateRwFrame
        mov eax,[ebp-TableLocal]
        mov ecx,[ebp-EntityLocal]
        call dword ptr [eax+Slot2]
    matrix_done:
        pop edi
        pop esi
        pop ebx
        mov esp,ebp
        pop ebp
        ret MatrixBytes
    }
}

// GTA callees use their original ECX/stack ABI.
// 0x0009fba0
void CEntity::ApplyLinearSpeed()
{
    if (m_pEntity)
    {
        // GTA SA timestep VA. Capture before GetMatrix, as in native.
        float timeStep = *(const float*)0xb7cb5c;
        CMatrix matrix;
        GetMatrix(&matrix);
        matrix.position.x += timeStep * m_pEntity->speed.x;
        matrix.position.y += timeStep * m_pEntity->speed.y;
        matrix.position.z += timeStep * m_pEntity->speed.z;
        ApplyMatrix(matrix);
    }
}

// 0x0009fc20
BOOL CEntity::IsStationary()
{
    if (!DoesExist())
        return FALSE;
    if (m_pEntity->speed.x == 0.0f && m_pEntity->speed.y == 0.0f && m_pEntity->speed.z == 0.0f)
        return TRUE;
    return FALSE;
}
