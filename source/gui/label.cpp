#include <NetworkTypes.h>
#include "gui/label.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/aimstuff.h"
#include "game/quaternion.h"
#include "game/scripting.h"
#include "gui/gui.h"

// 0x0011c640
const SCRIPT_COMMAND g_labelLineOfSightCommand = {0x6bd, "ffffffiiiii"};

// 0x0006b5f0
CLabel::CLabel(IDirect3DDevice9* value)
{
    m_pDevice = value;
    D3DXCreateSprite(m_pDevice, &m_pSprite);
}

// 0x0006b610
CLabel::~CLabel()
{
    if (m_pSprite)
    {
        ::operator delete(m_pSprite);
        m_pSprite = 0;
    }
}

// 0x0006b630
void CLabel::DeleteDeviceObjects()
{
    if (m_pSprite)
        m_pSprite->OnLostDevice();
}

// 0x0006b640
void CLabel::RestoreDeviceObjects()
{
    if (m_pSprite)
        m_pSprite->OnResetDevice();
}

// 0x0006b650
BOOL CLabel::HasLineOfSight(float x, float y, float z)
{
    CAMERA_AIM* aim = GameGetInternalAim();
    if (aim && ScriptCommand(&g_labelLineOfSightCommand, x, y, z, aim->source.x, aim->source.y, aim->source.z, 1, 0, 0, 1, 0))
        return TRUE;
    return FALSE;
}

// 0x0006b6b0
void CLabel::Begin()
{
    if (m_pSprite)
        m_pSprite->Begin(D3DXSPRITE_ALPHABLEND);
}

// 0x0006b6c0
void CLabel::End()
{
    if (m_pSprite)
        m_pSprite->End();
}

// 0x0006b6d0
void CLabel::Draw(const VECTOR* position, const char* text, DWORD color, BOOL shadow, BYTE status)
{
    if (!m_pDevice)
        return;
    if (status && !HasLineOfSight(position->X, position->Y, position->Z))
        return;
    D3DVIEWPORT9 viewport;
    m_pDevice->GetViewport(&viewport);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVECTOR3 projected;
    D3DXVec3Project(&projected, (const D3DXVECTOR3*)position, &viewport, (const D3DXMATRIX*)&g_deviceProjectionMatrix, (const D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    if (projected.z > 1.0f)
        return;
    int x = (int)projected.x, y = (int)projected.y;
    RECT rect = {x, y, x + 1, y + 1};
    pDefaultFont->RenderLittleText(m_pSprite, text, rect, 0x101, color, shadow);
}

// the original emits these two here, unreferenced
// 0x0006b830
DWORD __cdecl LabelGetCameraRasterDepth()
{
    DWORD result = 0;
    void* camera = *(void**)0xc1703c;
    if (!camera)
        return 0;
    // clang-format off
    __asm {
        mov eax, camera
        mov ebx, [eax + 0x60]
        mov eax, [ebx + 0x14]
        mov result, eax
    }
    // clang-format on
    return result;
}

// 0x0006b870
void __cdecl LabelNoOp()
{
}
