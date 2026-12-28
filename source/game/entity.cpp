#include "game/entity.h"

#include "game/camera.h"
#include "game/game.h"
#include "game/scripting.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "main.h"

#include <math.h>
#include <string.h>

#include "net/localplayer.h"

// 0x0011e604
const SCRIPT_COMMAND put_train_at = {0x7c7, {0x69, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0018de4c
GameEntityCollisionShape g_entityCollisionShapeB = {0};
// 0x0018de60
GameEntityCollisionShape g_entityCollisionShapeA = {0};
// 0x0018de74
DWORD g_unused18DE74 = 0;
// 0x0018de78
DWORD g_unused18DE78 = 0;
// 0x0018de7c
void* g_entityCollisionEntity = 0;

// 0x0009e950
void CEntity::GetMatrix(MATRIX4X4* matrix)
{
    if (!m_pEntity || !m_pEntity->mat)
        return;
    matrix->right.X = m_pEntity->mat->right.X;
    matrix->right.Y = m_pEntity->mat->right.Y;
    matrix->right.Z = m_pEntity->mat->right.Z;
    matrix->up.X = m_pEntity->mat->up.X;
    matrix->up.Y = m_pEntity->mat->up.Y;
    matrix->up.Z = m_pEntity->mat->up.Z;
    matrix->at.X = m_pEntity->mat->at.X;
    matrix->at.Y = m_pEntity->mat->at.Y;
    matrix->at.Z = m_pEntity->mat->at.Z;
    matrix->pos.X = m_pEntity->mat->pos.X;
    matrix->pos.Y = m_pEntity->mat->pos.Y;
    matrix->pos.Z = m_pEntity->mat->pos.Z;
}

// 0x0009ea00
void CEntity::SetMatrix(MATRIX4X4 matrix)
{
    if (!m_pEntity || !m_pEntity->mat)
        return;
    m_pEntity->mat->right.X = matrix.right.X;
    m_pEntity->mat->right.Y = matrix.right.Y;
    m_pEntity->mat->right.Z = matrix.right.Z;
    m_pEntity->mat->up.X = matrix.up.X;
    m_pEntity->mat->up.Y = matrix.up.Y;
    m_pEntity->mat->up.Z = matrix.up.Z;
    m_pEntity->mat->at.X = matrix.at.X;
    m_pEntity->mat->at.Y = matrix.at.Y;
    m_pEntity->mat->at.Z = matrix.at.Z;
    m_pEntity->mat->pos.X = matrix.pos.X;
    m_pEntity->mat->pos.Y = matrix.pos.Y;
    m_pEntity->mat->pos.Z = matrix.pos.Z;
}

// 0x0009eac0
void CEntity::UpdateRwFrame()
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
    {
        void* object = m_pEntity->pdwRenderWare;
        MATRIX4X4* matrix = m_pEntity->mat;
        ENTITY_TYPE* entity = m_pEntity;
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
void CEntity::GetMoveSpeedVector(VECTOR* speed)
{
    speed->X = m_pEntity->vecMoveSpeed.X;
    speed->Y = m_pEntity->vecMoveSpeed.Y;
    speed->Z = m_pEntity->vecMoveSpeed.Z;
}

// 0x0009eb50
void CEntity::SetMoveSpeedVector(VECTOR speed)
{
    m_pEntity->vecMoveSpeed.X = speed.X;
    m_pEntity->vecMoveSpeed.Y = speed.Y;
    m_pEntity->vecMoveSpeed.Z = speed.Z;
}

// Native x87 precision/spill boundaries and repeated backend loads are significant.
// History moves from last toward first in place: overlapping copies deliberately cascade.
// 0x0009eb80
void CEntity::SetAveragedSpeed(VECTOR speed)
{
    int i;
    for (i = 4; i; i--)
    {
        m_vecSpeedHistory[i - 1].X = m_vecSpeedHistory[i].X;
        m_vecSpeedHistory[i - 1].Y = m_vecSpeedHistory[i].Y;
        m_vecSpeedHistory[i - 1].Z = m_vecSpeedHistory[i].Z;
    }
    m_vecSpeedHistory[4].X = speed.X;
    m_vecSpeedHistory[4].Y = speed.Y;
    m_vecSpeedHistory[4].Z = speed.Z;
    speed.X = speed.Y = speed.Z = 0.0f;
    for (i = 0; i < 5; i++)
    {
        speed.X += m_vecSpeedHistory[i].X;
        speed.Y += m_vecSpeedHistory[i].Y;
        speed.Z += m_vecSpeedHistory[i].Z;
    }
    speed.X *= 0.2f;
    speed.Y *= 0.2f;
    speed.Z *= 0.2f;
    m_pEntity->vecMoveSpeed.X = speed.X;
    m_pEntity->vecMoveSpeed.Y = speed.Y;
    m_pEntity->vecMoveSpeed.Z = speed.Z;
}

// 0x0009ec70
void CEntity::GetTurnSpeedVector(VECTOR* speed)
{
    speed->X = m_pEntity->vecTurnSpeed.X;
    speed->Y = m_pEntity->vecTurnSpeed.Y;
    speed->Z = m_pEntity->vecTurnSpeed.Z;
}

// 0x0009eca0
void CEntity::SetTurnSpeedVector(VECTOR speed)
{
    m_pEntity->vecTurnSpeed.X = speed.X;
    m_pEntity->vecTurnSpeed.Y = speed.Y;
    m_pEntity->vecTurnSpeed.Z = speed.Z;
}

// 0x0009ecd0
void CEntity::ApplyTurnSpeed()
{
    ENTITY_TYPE* entity = m_pEntity;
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
    ENTITY_TYPE* entity = m_pEntity;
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
void CEntity::GetBoundCentre(VECTOR* centre)
{
    ENTITY_TYPE* entity = m_pEntity;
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
void CEntity::GetBoundRect(DWORD argument)
{
    ENTITY_TYPE* entity = m_pEntity;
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
    if (!m_pEntity)
        return FALSE;
    BOOL loaded = FALSE;
    int polls = 0;
    if (!pGame->IsModelLoaded(model) && !GameGetModelData1c(model))
    {
        pGame->RequestModel(model, 2);
        pGame->LoadRequestedModels();
        while (!pGame->IsModelLoaded(model))
        {
            Sleep(1);
            if (++polls > 200)
            {
                if (pChatWindow)
                    pChatWindow->AddDebugMessage("Warning: Model %u wouldn't load in time!", model);
                return FALSE;
            }
        }
        loaded = TRUE;
    }
    ENTITY_TYPE* entity = m_pEntity;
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
    return (int)m_pEntity->nModelIndex;
}

// 0x0009ee80
void CEntity::TeleportTo(float x, float y, float z)
{
    ENTITY_TYPE* entity = m_pEntity;
    if (entity && entity->vtable != 0x863c40)
    {
        short model = entity->nModelIndex;
        if (model == 0x21a || model == 0x219 || model == 0x1c1)
            ScriptCommand(&put_train_at, m_dwGTAId, (double)x, (double)y, (double)z);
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
float CEntity::GetDistanceFromLocalPlayerPed()
{
    MATRIX4X4 matrix, from;
    CPlayerPed* playerPed = pGame->FindPlayerPed();
    if (!playerPed)
        return 100000.0f;
    GetMatrix(&matrix);
    if (pNetGame)
    {
        CLocalPlayer* player = pNetGame->GetPlayerPool()->GetLocalPlayer();
        if (player && (player->IsSpectating() || player->IsInRCMode()))
            pGame->GetCamera()->GetMatrix(&from);
        else
            playerPed->GetMatrix(&from);
    }
    else
        playerPed->GetMatrix(&from);
    float z = matrix.pos.Z - from.pos.Z;
    float y = matrix.pos.Y - from.pos.Y;
    float x = matrix.pos.X - from.pos.X;
    return (float)sqrt(x * x + y * y + z * z);
}

// Native thiscall; preserve uninitialized GetMatrix outputs and extended ST0.
// 0x0009efd0
float CEntity::GetDistanceToCamera()
{
    if (!m_pEntity || m_pEntity->vtable == 0x863c40)
        return 100000.0f;
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    // GTA SA camera position; native reads Z, Y, X.
    float z = matrix.pos.Z - *(const float*)0xb6f9d4;
    float y = matrix.pos.Y - *(const float*)0xb6f9d0;
    float x = matrix.pos.X - *(const float*)0xb6f9cc;
    return (float)sqrt(x * x + y * y + z * z);
}

// Native thiscall; preserve uninitialized GetMatrix outputs and extended ST0.
// 0x0009f030
float CEntity::GetDistanceToLocalPlayerNoHeight()
{
    MATRIX4X4 matrix, from;
    CPlayerPed* playerPed = pGame->FindPlayerPed();
    if (!playerPed)
        return 100000.0f;
    GetMatrix(&matrix);
    if (pNetGame)
    {
        CLocalPlayer* player = pNetGame->GetPlayerPool()->GetLocalPlayer();
        if (player && (player->IsSpectating() || player->IsInRCMode()))
            pGame->GetCamera()->GetMatrix(&from);
        else
            playerPed->GetMatrix(&from);
    }
    else
        playerPed->GetMatrix(&from);
    float y = matrix.pos.Y - from.pos.Y;
    float x = matrix.pos.X - from.pos.X;
    return (float)sqrt(x * x + y * y);
}

// clang-format on
// 0x0009f0f0
float CEntity::GetDistanceFromPoint(float x, float y, float z)
{
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    float dz = matrix.pos.Z - z;
    float dy = matrix.pos.Y - y;
    float dx = matrix.pos.X - x;
    return (float)sqrt(dx * dx + dy * dy + dz * dz);
}

// 0x0009f140
void CEntity::Add()
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40 && !m_pEntity->dwMovingList)
    {
        VECTOR zero = {0.0f, 0.0f, 0.0f};
        SetMoveSpeedVector(zero);
        SetTurnSpeedVector(zero);
        WorldAddEntity(m_pEntity);
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        TeleportTo(matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
    }
}

// 0x0009f210
BOOL CEntity::DoesExist()
{
    return m_pEntity && m_pEntity->vtable != 0x863c40 && m_pEntity->dwMovingList ? TRUE : FALSE;
}

// 0x0009f240
void CEntity::Remove()
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40 && m_pEntity->dwMovingList)
        WorldRemoveEntity(m_pEntity);
}

// 0x0009f260
BOOL CEntity::EnforceWorldBoundries(float positiveX, float negativeX, float positiveY, float negativeY)
{
    if (!m_pEntity)
        return FALSE;
    MATRIX4X4 matrix;
    VECTOR speed;
    GetMatrix(&matrix);
    GetMoveSpeedVector(&speed);
    if (matrix.pos.X > positiveX)
    {
        if (speed.X != 0.0f)
        {
            speed.X = -0.2f;
            speed.Z = 0.1f;
        }
        SetMoveSpeedVector(speed);
        matrix.pos.Z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    else if (matrix.pos.X < negativeX)
    {
        if (speed.X != 0.0f)
        {
            speed.X = 0.2f;
            speed.Z = 0.1f;
        }
        SetMoveSpeedVector(speed);
        matrix.pos.Z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    else if (matrix.pos.Y > positiveY)
    {
        if (speed.Y != 0.0f)
        {
            speed.Y = -0.2f;
            speed.Z = 0.1f;
        }
        SetMoveSpeedVector(speed);
        matrix.pos.Z += 0.03999999910593033f;
        SetMatrix(matrix);
        return TRUE;
    }
    else if (matrix.pos.Y < negativeY)
    {
        if (speed.Y != 0.0f)
        {
            speed.Y = 0.2f;
            speed.Z = 0.1f;
        }
        SetMoveSpeedVector(speed);
        matrix.pos.Z += 0.03999999910593033f;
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
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    if (matrix.pos.X > positiveX)
        return TRUE;
    else if (matrix.pos.X < negativeX)
        return TRUE;
    else if (matrix.pos.Y > positiveY)
        return TRUE;
    else if (matrix.pos.Y < negativeY)
        return TRUE;
    return FALSE;
}

// 0x0009f470
void CEntity::SetCollisionFlag(BOOL enabled)
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
    {
        if (enabled)
            m_pEntity->dwProcessingFlags |= 1;
        else
            m_pEntity->dwProcessingFlags &= ~1u;
    }
}

// 0x0009f4a0
DWORD CEntity::GetCollisionFlag()
{
    if (!m_pEntity || m_pEntity->vtable == 0x863c40)
        return 1;
    return *(BYTE*)&m_pEntity->dwProcessingFlags & 1;
}
// 0x0009f4c0
void CEntity::SetCollisionProcessed(BOOL processed)
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
    {
        if (processed)
            m_pEntity->dwProcessingFlags &= 0x7ffffffd;
        else
            m_pEntity->dwProcessingFlags |= 0x80000002;
    }
}

// 0x0009f500
void CEntity::SetWaitingForCollision(BOOL enabled)
{
    if (!m_pEntity || m_pEntity->vtable == 0x863c40)
        return;
    if (enabled)
        m_pEntity->dwProcessingFlags |= 0x40000;
    else
    {
        m_pEntity->dwProcessingFlags &= ~0x40000u;
        Add();
    }
}

// 0x0009f540
void CEntity::SetDontStream()
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
        m_pEntity->dwProcessingFlags |= 0x80400;
}

// 0x0009f560
void CEntity::SetTunnelTransition()
{
    DWORD* backend = (DWORD*)m_pEntity;
    if (backend && *backend != 0x863c40)
        backend[7] |= 0x80000000;
}
// 0x0009f580
void CEntity::SetPhysicalFlag2000(BOOL clear)
{
    if (!m_pEntity || m_pEntity->vtable == 0x863c40)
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
void CEntity::ClearCollidable()
{
    if (m_pEntity)
        m_pEntity->dwPhysicalFlags &= 0xfffffff7;
}

// GTA callees use their original ECX/stack ABI.
// 0x0009f5d0
void CEntity::SetClumpAlpha(DWORD argument)
{
    if (!m_pEntity || !m_pEntity->pdwRenderWare || m_pEntity->vtable == 0x863c40)
        return;
    ENTITY_TYPE* entity = m_pEntity;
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
    ENTITY_TYPE* backend = m_pEntity;
    if (!backend)
        return 0;
    DWORD* object = backend->pdwRenderWare;
    if (!object || backend->vtable == 0x863c40)
        return 0;
    return object[0x38 / 4];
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
#define EULER_MATRIX ((float*)m_pEntity->mat)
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
    if (m_pEntity)
    {
        void* matrix = m_pEntity->mat;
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
        *x = -1.0f * (*x * 57.295776f);
        *y = -1.0f * (*y * 57.295776f);
        *z = -1.0f * (*z * 57.295776f);
    }
}

// 0x0009f7a0
void CEntity::GetRwMatrixAngles(float* x, float* y, float* z)
{
    if (!m_pEntity)
        return;
    MATRIX4X4* matrix = m_pEntity->mat;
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
void CEntity::ApplyTurnForce(DWORD a1, DWORD a2, DWORD a3, DWORD a4, DWORD a5, DWORD a6)
{
    ENTITY_TYPE* entity = m_pEntity;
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
void CEntity::AddVehicleAudioEvent(DWORD argument)
{
    ENTITY_TYPE* entity = m_pEntity;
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
        DWORD clump = GameGetModelData1c(m_pEntity->nModelIndex);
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
    return m_pEntity->pdwRenderWare;
}
// clang-format on

// Does not use incoming ECX.
// GTA SA virtual addresses: 0x00733160 and 0x00553260.
// 0x0009f8b0
void __cdecl GameRenderEntity(void* entity, void* object)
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
void CEntity::RenderNow()
{
    DWORD vtable = m_pEntity->vtable;
    DWORD entity = (DWORD)m_pEntity;
    DWORD rwObject = !m_pEntity ? 0 : (DWORD)m_pEntity->pdwRenderWare;
    if (m_pEntity->nModelIndex >= 400 && m_pEntity->nModelIndex <= 611 && rwObject)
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
    if (m_pEntity->nModelIndex >= 400 && m_pEntity->nModelIndex <= 611)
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
    if (m_pEntity && m_pEntity->pdwRenderWare)
    {
        ENTITY_TYPE* entity = m_pEntity;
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
    ENTITY_TYPE* entity = m_pEntity;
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
    float radius = GameGetModelCollisionRadius(m_pEntity->nModelIndex);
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
    if (m_pEntity && m_pEntity == *(void**)0xb7cd68)
        return true;
    return false;
}

// 0x0009fb40
void CEntity::ApplyMatrix(MATRIX4X4 matrix)
{
    if (m_pEntity && m_pEntity->mat)
    {
        DWORD vtable, entity;
        // clang-format off
        __asm {
            // eax still holds the entity here
            mov ecx, eax
            mov edx, [ecx]
            mov vtable, edx
            mov entity, eax
            mov eax, vtable
            mov ecx, entity
            call dword ptr [eax + 0xc]
        }
        // clang-format on
        SetMatrix(matrix);
        UpdateRwFrame();
        // clang-format off
        __asm {
            mov eax, vtable
            mov ecx, entity
            call dword ptr [eax + 0x8]
        }
        // clang-format on
    }
}

// GTA callees use their original ECX/stack ABI.
// 0x0009fba0
void CEntity::ApplyMoveSpeed()
{
    if (m_pEntity)
    {
        // GTA SA timestep VA. Capture before GetMatrix, as in native.
        float timeStep = *(const float*)0xb7cb5c;
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        matrix.pos.X += timeStep * m_pEntity->vecMoveSpeed.X;
        matrix.pos.Y += timeStep * m_pEntity->vecMoveSpeed.Y;
        matrix.pos.Z += timeStep * m_pEntity->vecMoveSpeed.Z;
        ApplyMatrix(matrix);
    }
}

// 0x0009fc20
BOOL CEntity::IsStationary()
{
    if (!DoesExist())
        return FALSE;
    if (m_pEntity->vecMoveSpeed.X == 0.0f && m_pEntity->vecMoveSpeed.Y == 0.0f && m_pEntity->vecMoveSpeed.Z == 0.0f)
        return TRUE;
    return FALSE;
}
