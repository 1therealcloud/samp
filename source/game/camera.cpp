#include "game/camera.h"

#include "game/debug.h"
#include "game/scripting.h"

#include <math.h>
#include <string.h>

// 0x0011e410
const SCRIPT_COMMAND fade = {0x16a, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e424
const SCRIPT_COMMAND set_camera_behind_player = {0x373, {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e438
const SCRIPT_COMMAND point_camera = {0x160, {0x66, 0x66, 0x66, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e44c
const SCRIPT_COMMAND restore_camera_jumpcut = {0x2eb, {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e460
const SCRIPT_COMMAND set_camera_position = {0x15f, {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e474
const SCRIPT_COMMAND g_cameraStop = {0x925, {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e488
const SCRIPT_COMMAND g_cameraMove = {0x936, {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e49c
const SCRIPT_COMMAND g_cameraTrack = {0x920, {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e4b0
const SCRIPT_COMMAND g_cameraPersistTrack = {0x92f, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e4c4
const SCRIPT_COMMAND g_cameraPersistPosition = {0x930, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};

// 0x0009d280
void CCamera::Fade(BOOL in)
{
    ScriptCommand(&fade, 500, in);
}

// 0x0009d2a0
void CCamera::GetMatrix(MATRIX4X4* matrix)
{
    matrix->right.x = m_pMatrix->right.x;
    matrix->right.y = m_pMatrix->right.y;
    matrix->right.z = m_pMatrix->right.z;
    matrix->up.x = m_pMatrix->up.x;
    matrix->up.y = m_pMatrix->up.y;
    matrix->up.z = m_pMatrix->up.z;
    matrix->at.x = m_pMatrix->at.x;
    matrix->at.y = m_pMatrix->at.y;
    matrix->at.z = m_pMatrix->at.z;
    matrix->position.x = m_pMatrix->position.x;
    matrix->position.y = m_pMatrix->position.y;
    matrix->position.z = m_pMatrix->position.z;
}

// 0x0009d320
void CCamera::SetMatrix(MATRIX4X4 matrix)
{
    m_pMatrix->right.x = matrix.right.x;
    m_pMatrix->right.y = matrix.right.y;
    m_pMatrix->right.z = matrix.right.z;
    m_pMatrix->up.x = matrix.up.x;
    m_pMatrix->up.y = matrix.up.y;
    m_pMatrix->up.z = matrix.up.z;
    m_pMatrix->at.x = matrix.at.x;
    m_pMatrix->at.y = matrix.at.y;
    m_pMatrix->at.z = matrix.at.z;
    m_pMatrix->position.x = matrix.position.x;
    m_pMatrix->position.y = matrix.position.y;
    m_pMatrix->position.z = matrix.position.z;
}

// 0x0009d3a0
void __stdcall GameSetNativeDebugFlag18DC20(BYTE value)
{
    g_nativeDebugFlag18DC20 = value;
}

// 0x0009d3b0
void CCamera::TakeControl(void* target, int mode, int switchType)
{
    // The native adapter forwards complete stack DWORDs to GTA's thiscall.
    // clang-format off
    __asm {
        push 1
        push switchType
        push mode
        push target
        mov ecx,0xb6f028
        mov edx,0x50c7c0
        call edx
    }
    // clang-format on
}

// 0x0009d3d0
void CCamera::SetMoveVector(VECTOR* from, VECTOR* to, int time, BYTE mode)
{
    ScriptCommand(&g_cameraStop);
    ScriptCommand(&g_cameraPersistPosition, 1);
    ScriptCommand(&g_cameraMove, (double)from->x, (double)from->y, (double)from->z, (double)to->x, (double)to->y, (double)to->z, time, (int)mode);
}

// 0x0009d440
void CCamera::SetTrackVector(VECTOR* from, VECTOR* to, int time, BYTE mode)
{
    ScriptCommand(&g_cameraPersistTrack, 1);
    ScriptCommand(&g_cameraTrack, (double)from->x, (double)from->y, (double)from->z, (double)to->x, (double)to->y, (double)to->z, time, (int)mode);
}

// 0x0009d4a0
void CCamera::Attach(CEntity* owner)
{
    m_pAttachedTo = owner;
    if (owner)
    {
        MATRIX4X4 matrix;
        owner->GetMatrix(&matrix);
        if (GameIsCameraPointValid(&matrix.position))
            SetMoveVector(&matrix.position, &matrix.position, 100, true);
    }
}

// 0x0009d4f0
void CCamera::SetToOwner()
{
    if (m_pAttachedTo && m_pAttachedTo->m_pGameEntity)
    {
        MATRIX4X4 matrix;
        m_pAttachedTo->GetMatrix(&matrix);
        if (GameIsCameraPointValid(&matrix.position))
            SetMoveVector(&matrix.position, &matrix.position, 100, true);
    }
}

// VC7 /O2 keeps these intermediates in x87 and returns the native unspilled result.
// 0x0009d540
float CCamera::GetDistanceToPoint(VECTOR* point)
{
    // GTA SA camera position VA: 0x00b6f9cc; native read order is Z, Y, X.
    float z = point->z - *(const float*)0xb6f9d4;
    float y = point->y - *(const float*)0xb6f9d0;
    float x = point->x - *(const float*)0xb6f9cc;
    return (float)sqrt(x * x + y * y + z * z);
}

// 0x0009d580
void CCamera::Restore()
{
    ScriptCommand(&g_cameraPersistPosition, 0);
    ScriptCommand(&g_cameraStop);
    m_pAttachedTo = 0;
    ScriptCommand(&set_camera_behind_player);
    ScriptCommand(&restore_camera_jumpcut);
}

// 0x0009d5c0
void CCamera::SetPosition(float x, float y, float z, float rotationX, float rotationY, float rotationZ)
{
    ScriptCommand(&g_cameraStop);
    m_pAttachedTo = 0;
    ScriptCommand(&set_camera_position, (double)x, (double)y, (double)z, (double)rotationX, (double)rotationY, (double)rotationZ);
}

// 0x0009d620
void CCamera::LookAtPoint(float x, float y, float z, int type)
{
    ScriptCommand(&g_cameraStop);
    m_pAttachedTo = 0;
    ScriptCommand(&point_camera, (double)x, (double)y, (double)z, type);
}

// 0x0009d670
void CCamera::Detach()
{
    m_pAttachedTo = 0;
    ScriptCommand(&restore_camera_jumpcut);
}
