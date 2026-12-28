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
    matrix->right.X = m_matPos->right.X;
    matrix->right.Y = m_matPos->right.Y;
    matrix->right.Z = m_matPos->right.Z;
    matrix->up.X = m_matPos->up.X;
    matrix->up.Y = m_matPos->up.Y;
    matrix->up.Z = m_matPos->up.Z;
    matrix->at.X = m_matPos->at.X;
    matrix->at.Y = m_matPos->at.Y;
    matrix->at.Z = m_matPos->at.Z;
    matrix->pos.X = m_matPos->pos.X;
    matrix->pos.Y = m_matPos->pos.Y;
    matrix->pos.Z = m_matPos->pos.Z;
}

// 0x0009d320
void CCamera::SetMatrix(MATRIX4X4 matrix)
{
    m_matPos->right.X = matrix.right.X;
    m_matPos->right.Y = matrix.right.Y;
    m_matPos->right.Z = matrix.right.Z;
    m_matPos->up.X = matrix.up.X;
    m_matPos->up.Y = matrix.up.Y;
    m_matPos->up.Z = matrix.up.Z;
    m_matPos->at.X = matrix.at.X;
    m_matPos->at.Y = matrix.at.Y;
    m_matPos->at.Z = matrix.at.Z;
    m_matPos->pos.X = matrix.pos.X;
    m_matPos->pos.Y = matrix.pos.Y;
    m_matPos->pos.Z = matrix.pos.Z;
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
    ScriptCommand(&g_cameraMove, (double)from->X, (double)from->Y, (double)from->Z, (double)to->X, (double)to->Y, (double)to->Z, time, (int)mode);
}

// 0x0009d440
void CCamera::SetTrackVector(VECTOR* from, VECTOR* to, int time, BYTE mode)
{
    ScriptCommand(&g_cameraPersistTrack, 1);
    ScriptCommand(&g_cameraTrack, (double)from->X, (double)from->Y, (double)from->Z, (double)to->X, (double)to->Y, (double)to->Z, time, (int)mode);
}

// 0x0009d4a0
void CCamera::Attach(CEntity* owner)
{
    m_pAttachedTo = owner;
    if (owner)
    {
        MATRIX4X4 matrix;
        owner->GetMatrix(&matrix);
        if (GameIsCameraPointValid(&matrix.pos))
            SetMoveVector(&matrix.pos, &matrix.pos, 100, true);
    }
}

// 0x0009d4f0
void CCamera::SetBehindPlayer()
{
    if (m_pAttachedTo && m_pAttachedTo->m_pEntity)
    {
        MATRIX4X4 matrix;
        m_pAttachedTo->GetMatrix(&matrix);
        if (GameIsCameraPointValid(&matrix.pos))
            SetMoveVector(&matrix.pos, &matrix.pos, 100, true);
    }
}

// VC7 /O2 keeps these intermediates in x87 and returns the native unspilled result.
// 0x0009d540
float CCamera::GetDistanceToPoint(VECTOR* point)
{
    // GTA SA camera position VA: 0x00b6f9cc; native read order is Z, Y, X.
    float z = point->Z - *(const float*)0xb6f9d4;
    float y = point->Y - *(const float*)0xb6f9d0;
    float x = point->X - *(const float*)0xb6f9cc;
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
