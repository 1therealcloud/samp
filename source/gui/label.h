#ifndef LABEL_H
#define LABEL_H

#include "game/entity.h"
#include "game/scripting.h"

#include <d3dx9.h>
#pragma pack(push, 1)
class CLabel
{
public:
    // 0x0006b5f0
    CLabel(IDirect3DDevice9* device);
    // 0x0006b610
    ~CLabel();
    IDirect3DDevice9* m_pDevice;
    ID3DXSprite* m_pSprite;
    // 0x0006b630
    void DeleteDeviceObjects();
    // 0x0006b640
    void RestoreDeviceObjects();
    // 0x0006b650
    BOOL HasLineOfSight(float x, float y, float z);
    // 0x0006b6b0
    void Begin();
    // 0x0006b6c0
    void End();
    // 0x0006b6d0
    // Fifth argument is a byte: callers zero-extend it (xor/mov), the body tests only its low byte.
    void Draw(const VECTOR* position, const char* text, DWORD color, BOOL shadow, BYTE status);
};
#pragma pack(pop)
// 0x0011c640
extern const SCRIPT_COMMAND g_labelLineOfSightCommand;

#endif // LABEL_H
