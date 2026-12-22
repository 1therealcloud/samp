#include "gui/playertags.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/aimstuff.h"
#include "game/game.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "gui/chatbubble.h"
#include "gui/deathwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/netgame.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "render/fontrender.h"

#include <new>
#include <stdio.h>
#include <string.h>
#if defined(MATCHING)
// asm takes these by address
#undef g_objectScaleLowerBound
extern const float g_objectScaleLowerBound;
#undef g_playerTagOuterLeft
extern const float g_playerTagOuterLeft;
#undef g_quaternionMatrixOne
extern const float g_quaternionMatrixOne;
#endif
// 0x00140878
PlayerTagVertex g_playerTagVertices[12] = {{0, 0, 0, 1, 0xff000000}, {0, 25, 0, 1, 0xff000000}, {100, 25, 0, 1, 0xff000000}, {100, 0, 0, 1, 0xff000000},
                                           {2, 2, 0, 1, 0xff4b0b14}, {2, 18, 0, 1, 0xff4b0b14}, {96, 18, 0, 1, 0xff4b0b14},  {96, 2, 0, 1, 0xff4b0b14},
                                           {2, 2, 0, 1, 0xffb92228}, {2, 18, 0, 1, 0xffb92228}, {96, 18, 0, 1, 0xffb92228},  {96, 2, 0, 1, 0xffb92228}};
extern const float g_playerTagOuterLeft;
#if !defined(MATCHING)
// 0x0011797c
const float g_playerTagArmourOffset = 8.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagArmourOffset@@3MB=__real@41000000")
#define g_playerTagArmourOffset (8.0f)
#endif
#if defined(MATCHING)
// asm takes these by address
#pragma comment(linker, "/alternatename:?g_playerTagArmourOffsetAsm@@3MB=__real@41000000")
extern const float g_playerTagArmourOffsetAsm;
#else
#define g_playerTagArmourOffsetAsm g_playerTagArmourOffset
#endif
extern const char g_playerTagStatusFront[];
// 0x00118388
#if !defined(MATCHING)
const char g_playerTagStatusBack[2] = "C";
#else
// the asm takes the pooled literal by address
#pragma comment(linker, "/alternatename:?g_playerTagStatusBack@@3QBDB=??_C@_01GFHCPBMG@C?$AA@")
#endif
#if !defined(MATCHING)
// 0x0011c670
const float g_playerTagDistanceHeight = 0.0475f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagDistanceHeight@@3MB=__real@3d428f5c")
static const float g_playerTagDistanceHeight_value = 0.0475f;
#define g_playerTagDistanceHeight g_playerTagDistanceHeight_value
#endif
#if !defined(MATCHING)
// 0x0011c674
const float g_playerTagFillScale = 0.38461539149284363f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagFillScale@@3MB=__real@3ec4ec4f")
static const float g_playerTagFillScale_value = 0.38461539149284363f;
#define g_playerTagFillScale g_playerTagFillScale_value
#endif
#if !defined(MATCHING)
// 0x0011c678
const float g_playerTagInnerBottom = 23.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagInnerBottom@@3MB=__real@41b80000")
static const float g_playerTagInnerBottom_value = 23.0f;
#define g_playerTagInnerBottom g_playerTagInnerBottom_value
#endif
#if !defined(MATCHING)
// 0x0011c67c
const float g_playerTagHalfWidth = 19.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagHalfWidth@@3MB=__real@41980000")
static const float g_playerTagHalfWidth_value = 19.0f;
#define g_playerTagHalfWidth g_playerTagHalfWidth_value
#endif
#if !defined(MATCHING)
// 0x0011c680
const float g_playerTagOuterRight = 21.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagOuterRight@@3MB=__real@41a80000")
static const float g_playerTagOuterRight_value = 21.0f;
#define g_playerTagOuterRight g_playerTagOuterRight_value
#endif
#if !defined(MATCHING)
// 0x0011c684
const float g_playerTagOuterBottom = 24.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagOuterBottom@@3MB=__real@41c00000")
static const float g_playerTagOuterBottom_value = 24.0f;
#define g_playerTagOuterBottom g_playerTagOuterBottom_value
#endif
#if !defined(MATCHING)
// 0x0011c688
const float g_playerTagOuterTop = 18.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagOuterTop@@3MB=__real@41900000")
static const float g_playerTagOuterTop_value = 18.0f;
#define g_playerTagOuterTop g_playerTagOuterTop_value
#endif

// 0x0006c730
CPlayerTags::CPlayerTags(IDirect3DDevice9* value)
{
    device = value;
    state = 0;
    sprite = 0;
    D3DXCreateSprite(device, &sprite);
}

// 0x0006c760
CPlayerTags::~CPlayerTags()
{
    if (state)
        state->Release();
    // Original uses scalar delete storage release, not COM Release.
    if (sprite)
    {
        ::operator delete(sprite);
        sprite = 0;
    }
}

// 0x0006c790
void CPlayerTags::EndHealthBar()
{
    if (sprite)
        sprite->End();
    if (state)
        state->Apply();
}

// 0x0006c7c0
void CPlayerTags::BeginLabel()
{
    if (sprite)
        sprite->Begin(0x10);
}

// 0x0006c7d0
void CPlayerTags::EndLabel()
{
    if (sprite)
        sprite->End();
}

// 0x0006c7e0
void CPlayerTags::DrawLabel(const CVector* position, const char* text, DWORD color, float distance, BYTE drawStatus, int status)
{
    CVector point;
    memcpy(&point, position, 12);
    float lift = distance * g_playerTagDistanceHeight;
    point.z = lift + point.z + g_chatBubbleHeightLift;
    D3DVIEWPORT9 viewport;
    device->GetViewport(&viewport);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVECTOR3 projected;
    D3DXVec3Project(&projected, (D3DXVECTOR3*)&point, &viewport, (D3DXMATRIX*)&g_deviceProjectionMatrix, (D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    if (projected.z > g_quaternionMatrixOne)
        return;
    RECT badge = {(int)projected.x, (int)projected.y, (int)projected.x, (int)projected.y};
    RECT rect = badge;
    SIZE size = g_deviceFonts->GetLittleTextScreenSize(text, 0);
    rect.left -= size.cx / 2;
    rect.right += size.cx / 2;
    rect.top += 17 - size.cy;
    g_deviceFonts->DrawLittleText(sprite, text, rect, 0x100, color, TRUE);
    if (!drawStatus)
        return;
    CDeathWindow* window = (CDeathWindow*)g_deviceDeathWindow;
    if (!window)
        return;
    if (!*(DWORD*)(window->nativeState + 0x14b))
    {
        window->CreateAuxiliaryFonts();
        window = (CDeathWindow*)g_deviceDeathWindow;
    }
    ID3DXFont* front = *(ID3DXFont**)(window->nativeState + 0x14f);
    ID3DXFont* back = *(ID3DXFont**)(window->nativeState + 0x153);
    if (front && back)
    {
    RECT bounds = {0, 0, 0, 0};
    back->DrawTextA(0, g_playerTagStatusBack, 1, &bounds, 0x505, 0);
    badge.top += (bounds.bottom - bounds.top) / 2 + 17;
    badge.bottom = badge.top + 2;
    badge.left += -22 - (bounds.right - bounds.left) / 2;
    badge.right = badge.left + 1;
    if (status == 2)
    {
        back->DrawTextA(0, g_playerTagStatusBack, 1, &badge, 0x105, 0xff000000);
        badge.top -= 2;
        badge.left -= 1;
        front->DrawTextA(0, g_playerTagStatusFront, 1, &badge, 0x105, 0xffe3e1e3);
    }
    }
}

#if defined(MATCHING)
extern "C" __int64 __cdecl _ftol2();
#ifndef STUB_real_3e4ccccd
#define STUB_real_3e4ccccd
#pragma comment(linker, "/alternatename:_real_3e4ccccd=__real@3e4ccccd")
extern "C" const float real_3e4ccccd;
#endif
extern "C" const float real_42c80000;
#pragma comment(linker, "/alternatename:_real_42c80000=__real@42c80000")
#endif
// 0x0006cae0
void CPlayerTags::DrawHealthBar(const CVector* position, float health, float armour, float distance)
{
    CVector point;
    memcpy(&point, position, 12);
    float lift = distance * g_playerTagDistanceHeight;
    point.z = lift + point.z + g_chatBubbleHeightLift;
    D3DVIEWPORT9 viewport;
    device->GetViewport(&viewport);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVECTOR3 projected;
    D3DXVec3Project(&projected, (D3DXVECTOR3*)&point, &viewport, (D3DXMATRIX*)&g_deviceProjectionMatrix, (D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    if (projected.z > g_quaternionMatrixOne) return;
    if (health < g_objectScaleLowerBound) return;
    projected.x = (float)(int)projected.x;
    projected.y = (float)(int)projected.y;
    float& x = projected.x;
    float& y = projected.y;
    PlayerTagVertex *border = g_playerTagVertices, *background = border + 4, *fill = border + 8;
    fill[0].color = fill[1].color = fill[2].color = fill[3].color = 0xffb92228;
    background[0].color = background[1].color = background[2].color = background[3].color = 0xff4b0b14;
    border[0].x = x - g_playerTagOuterLeft;
    border[0].y = y + g_playerTagOuterTop;
    border[1].x = x - g_playerTagOuterLeft;
    border[1].y = y + g_playerTagOuterBottom;
    border[2].x = x + g_playerTagOuterRight;
    border[2].y = y + g_playerTagOuterBottom;
    border[3].x = x + g_playerTagOuterRight;
    border[3].y = y + g_playerTagOuterTop;
    background[0].x = fill[0].x = x - g_playerTagHalfWidth;
    background[0].y = fill[0].y = y + g_playerTagHalfWidth;
    background[1].x = fill[1].x = x - g_playerTagHalfWidth;
    background[1].y = fill[1].y = y + g_playerTagInnerBottom;
    background[2].x = x + g_playerTagHalfWidth;
    background[2].y = fill[2].y = y + g_playerTagInnerBottom;
    background[3].x = x + g_playerTagHalfWidth;
    background[3].y = fill[3].y = y + g_playerTagHalfWidth;
    if (health > 100.0f)
        health = 100.0f;
    fill[3].x = fill[2].x = health * g_playerTagFillScale - g_playerTagHalfWidth + x;
    if (armour > g_objectScaleLowerBound)
    {
        for (int i = 0; i < 4; i++)
        {
            border[i].y += g_playerTagArmourOffset;
            background[i].y = fill[i].y + g_playerTagArmourOffset;
            fill[i].y += g_playerTagArmourOffset;
        }
    }
    device->SetFVF(0x44);
    device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, border, sizeof(PlayerTagVertex));
    device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, background, sizeof(PlayerTagVertex));
    device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, fill, sizeof(PlayerTagVertex));
    if (armour > g_objectScaleLowerBound)
    {
        fill[0].color = fill[1].color = fill[2].color = fill[3].color = 0xffc8c8c8;
        background[0].color = background[1].color = background[2].color = background[3].color = 0xff282828;
        for (int i = 0; i < 4; i++)
        {
            border[i].y -= g_playerTagArmourOffset;
            background[i].y -= g_playerTagArmourOffset;
            fill[i].y -= g_playerTagArmourOffset;
        }
        if (armour > 100.0f)
            armour = 100.0f;
        fill[3].x = fill[2].x = armour * g_playerTagFillScale - g_playerTagHalfWidth + x;
        device->SetFVF(0x44);
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, border, sizeof(PlayerTagVertex));
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, background, sizeof(PlayerTagVertex));
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, fill, sizeof(PlayerTagVertex));
    }
}

// 0x0006d090
void CPlayerTags::OnLostDevice()
{
    if (state)
    {
        state->Release();
        state = 0;
    }
    if (sprite)
        sprite->OnLostDevice();
}

// 0x0006d0c0
void CPlayerTags::OnResetDevice()
{
    if (sprite)
        sprite->OnResetDevice();
    if (!state)
        device->CreateStateBlock(D3DSBT_ALL, &state);
}

// 0x0006d0f0
void CPlayerTags::BeginHealthBar()
{
    if (!state)
        OnResetDevice();
    if (state)
        state->Capture();
    if (sprite)
        sprite->Begin(1);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    device->SetVertexShader(0);
    device->SetPixelShader(0);
    device->SetRenderState(D3DRS_ZENABLE, FALSE);
}
