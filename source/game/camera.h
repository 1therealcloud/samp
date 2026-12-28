#ifndef CAMERA_H
#define CAMERA_H

#include "game/entity.h"

#include <static_assert.h>

#pragma pack(push, 1)
class CCamera
{
public:
    CEntity* m_pAttachedTo;
    MATRIX4X4* m_matPos;
    // 0x0009fda0
    CCamera()
    {
        m_matPos = (MATRIX4X4*)0xb6f99c;
        m_pAttachedTo = 0;
    }
    // 0x0009d280
    void Fade(BOOL in);
    // 0x0009d2a0
    void GetMatrix(MATRIX4X4* matrix);
    // 0x0009d320
    void SetMatrix(MATRIX4X4 matrix);
    // Target is a GTA entity pointer, not a recovered CEntity wrapper.
    // 0x0009d3b0
    void TakeControl(void* target, int mode, int switchType);
    // 0x0009d3d0
    void SetMoveVector(VECTOR* from, VECTOR* to, int time, BYTE mode);
    // 0x0009d440
    void SetTrackVector(VECTOR* from, VECTOR* to, int time, BYTE mode);
    // 0x0009d4a0
    void Attach(CEntity* owner);
    // 0x0009d4f0
    void SetBehindPlayer();
    // 0x0009d540
    float GetDistanceToPoint(VECTOR* point);
    // 0x0009d580
    void Restore();
    // 0x0009d5c0
    void SetPosition(float x, float y, float z, float rotationX, float rotationY, float rotationZ);
    // 0x0009d620
    void LookAtPoint(float x, float y, float z, int type);
    // 0x0009d670
    void Detach();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CCamera) == 8);
// 0x000b46e0
BYTE __cdecl GameIsCameraPointValid(const VECTOR* point);

#endif // CAMERA_H
