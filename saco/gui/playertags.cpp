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
// 0x00140878
HealthBarVertices1_s g_playerTagVertices[12] = {{0, 0, 0, 1, 0xff000000}, {0, 25, 0, 1, 0xff000000}, {100, 25, 0, 1, 0xff000000}, {100, 0, 0, 1, 0xff000000},
                                           {2, 2, 0, 1, 0xff4b0b14}, {2, 18, 0, 1, 0xff4b0b14}, {96, 18, 0, 1, 0xff4b0b14},  {96, 2, 0, 1, 0xff4b0b14},
                                           {2, 2, 0, 1, 0xffb92228}, {2, 18, 0, 1, 0xffb92228}, {96, 18, 0, 1, 0xffb92228},  {96, 2, 0, 1, 0xffb92228}};
// 0x0006c730
CNewPlayerTags::CNewPlayerTags(IDirect3DDevice9* value)
{
    m_pDevice = value;
    m_pStates = 0;
    m_pSprite = 0;
    D3DXCreateSprite(m_pDevice, &m_pSprite);
}

// 0x0006c760
CNewPlayerTags::~CNewPlayerTags()
{
    if (m_pStates)
        m_pStates->Release();
    // Original uses scalar delete storage release, not COM Release.
    if (m_pSprite)
    {
        ::operator delete(m_pSprite);
        m_pSprite = 0;
    }
}

// 0x0006c790
void CNewPlayerTags::EndHealthBar()
{
    if (m_pSprite)
        m_pSprite->End();
    if (m_pStates)
        m_pStates->Apply();
}

// 0x0006c7c0
void CNewPlayerTags::BeginLabel()
{
    if (m_pSprite)
        m_pSprite->Begin(0x10);
}

// 0x0006c7d0
void CNewPlayerTags::EndLabel()
{
    if (m_pSprite)
        m_pSprite->End();
}

// 0x0006c7e0
void CNewPlayerTags::DrawLabel(const VECTOR* position, const char* text, DWORD color, float distance, BYTE drawStatus, int status)
{
    VECTOR point;
    memcpy(&point, position, 12);
    float lift = distance * 0.0475f;
    point.Z = lift + point.Z + 0.2f;
    D3DVIEWPORT9 viewport;
    m_pDevice->GetViewport(&viewport);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVECTOR3 projected;
    D3DXVec3Project(&projected, (D3DXVECTOR3*)&point, &viewport, (D3DXMATRIX*)&g_deviceProjectionMatrix, (D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    if (projected.z > 1.0f)
        return;
    RECT badge = {(int)projected.x, (int)projected.y, (int)projected.x, (int)projected.y};
    RECT rect = badge;
    SIZE size = pDefaultFont->MeasureLittleText(text, 0);
    rect.left -= size.cx / 2;
    rect.right += size.cx / 2;
    rect.top += 17 - size.cy;
    pDefaultFont->RenderLittleText(m_pSprite, text, rect, 0x100, color, TRUE);
    if (!drawStatus)
        return;
    CDeathWindow* window = pDeathWindow;
    if (!window)
        return;
    if (!window->AreAuxiliaryFontsInitialized())
    {
        window->CreateAuxiliaryFonts();
        window = pDeathWindow;
    }
    ID3DXFont* front = window->m_pAuxiliaryFont;
    ID3DXFont* back = window->m_pAuxiliaryBackgroundFont;
    if (front && back)
    {
    RECT bounds = {0, 0, 0, 0};
    back->DrawTextA(0, "C", 1, &bounds, 0x505, 0);
    badge.top += (bounds.bottom - bounds.top) / 2 + 17;
    badge.bottom = badge.top + 2;
    badge.left += -22 - (bounds.right - bounds.left) / 2;
    badge.right = badge.left + 1;
    if (status == 2)
    {
        back->DrawTextA(0, "C", 1, &badge, 0x105, 0xff000000);
        badge.top -= 2;
        badge.left -= 1;
        front->DrawTextA(0, "E", 1, &badge, 0x105, 0xffe3e1e3);
    }
    }
}

// 0x0006cae0
void CNewPlayerTags::DrawHealthBar(const VECTOR* position, float health, float armour, float distance)
{
    VECTOR point;
    memcpy(&point, position, 12);
    float lift = distance * 0.0475f;
    point.Z = lift + point.Z + 0.2f;
    D3DVIEWPORT9 viewport;
    m_pDevice->GetViewport(&viewport);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVECTOR3 projected;
    D3DXVec3Project(&projected, (D3DXVECTOR3*)&point, &viewport, (D3DXMATRIX*)&g_deviceProjectionMatrix, (D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    if (projected.z > 1.0f) return;
    if (health < 0.0f) return;
    projected.x = (float)(int)projected.x;
    projected.y = (float)(int)projected.y;
    float& x = projected.x;
    float& y = projected.y;
    HealthBarVertices1_s *border = g_playerTagVertices, *background = border + 4, *fill = border + 8;
    fill[0].c = fill[1].c = fill[2].c = fill[3].c = 0xffb92228;
    background[0].c = background[1].c = background[2].c = background[3].c = 0xff4b0b14;
    border[0].x = x - 20.0f;
    border[0].y = y + 18.0f;
    border[1].x = x - 20.0f;
    border[1].y = y + 24.0f;
    border[2].x = x + 21.0f;
    border[2].y = y + 24.0f;
    border[3].x = x + 21.0f;
    border[3].y = y + 18.0f;
    background[0].x = fill[0].x = x - 19.0f;
    background[0].y = fill[0].y = y + 19.0f;
    background[1].x = fill[1].x = x - 19.0f;
    background[1].y = fill[1].y = y + 23.0f;
    background[2].x = x + 19.0f;
    background[2].y = fill[2].y = y + 23.0f;
    background[3].x = x + 19.0f;
    background[3].y = fill[3].y = y + 19.0f;
    if (health > 100.0f)
        health = 100.0f;
    fill[3].x = fill[2].x = health * 0.3846154f - 19.0f + x;
    if (armour > 0.0f)
    {
        for (int i = 0; i < 4; i++)
        {
            border[i].y += 8.0f;
            background[i].y = fill[i].y + 8.0f;
            fill[i].y += 8.0f;
        }
    }
    m_pDevice->SetFVF(0x44);
    m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, border, sizeof(HealthBarVertices1_s));
    m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, background, sizeof(HealthBarVertices1_s));
    m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, fill, sizeof(HealthBarVertices1_s));
    if (armour > 0.0f)
    {
        fill[0].c = fill[1].c = fill[2].c = fill[3].c = 0xffc8c8c8;
        background[0].c = background[1].c = background[2].c = background[3].c = 0xff282828;
        for (int i = 0; i < 4; i++)
        {
            border[i].y -= 8.0f;
            background[i].y -= 8.0f;
            fill[i].y -= 8.0f;
        }
        if (armour > 100.0f)
            armour = 100.0f;
        fill[3].x = fill[2].x = armour * 0.3846154f - 19.0f + x;
        m_pDevice->SetFVF(0x44);
        m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, border, sizeof(HealthBarVertices1_s));
        m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, background, sizeof(HealthBarVertices1_s));
        m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, fill, sizeof(HealthBarVertices1_s));
    }
}

// 0x0006d090
void CNewPlayerTags::DeleteDeviceObjects()
{
    if (m_pStates)
    {
        m_pStates->Release();
        m_pStates = 0;
    }
    if (m_pSprite)
        m_pSprite->OnLostDevice();
}

// 0x0006d0c0
void CNewPlayerTags::RestoreDeviceObjects()
{
    if (m_pSprite)
        m_pSprite->OnResetDevice();
    if (!m_pStates)
        m_pDevice->CreateStateBlock(D3DSBT_ALL, &m_pStates);
}

// 0x0006d0f0
void CNewPlayerTags::BeginHealthBar()
{
    if (!m_pStates)
        RestoreDeviceObjects();
    if (m_pStates)
        m_pStates->Capture();
    if (m_pSprite)
        m_pSprite->Begin(1);
    m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    m_pDevice->SetVertexShader(0);
    m_pDevice->SetPixelShader(0);
    m_pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
}
