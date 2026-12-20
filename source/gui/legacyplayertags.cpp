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

// 0x0011c6bc
const char g_legacyPlayerTagTextureName[] = "bland.png";

// Legacy0.2x renderer retained in DL alongside the newer screen-space tags.
// 0x00140998
__declspec(align(4)) BYTE g_legacyPlayerTagStorage[448] = {
    0x9a, 0x99, 0x99, 0xbe, 0x8f, 0xc2, 0xf5, 0xbc, 0x6f, 0x12, 0x03, 0xbb, 0x00, 0x00, 0x00, 0xff, 0x9a, 0x99, 0x99, 0xbe, 0x8f, 0xc2, 0xf5, 0x3c, 0x6f, 0x12, 0x03, 0xbb,
    0x00, 0x00, 0x00, 0xff, 0x9a, 0x99, 0x99, 0x3e, 0x8f, 0xc2, 0xf5, 0x3c, 0x6f, 0x12, 0x03, 0xbb, 0x00, 0x00, 0x00, 0xff, 0x9a, 0x99, 0x99, 0x3e, 0x8f, 0xc2, 0xf5, 0xbc,
    0x6f, 0x12, 0x03, 0xbb, 0x00, 0x00, 0x00, 0xff, 0xe1, 0x7a, 0x94, 0xbe, 0x0a, 0xd7, 0xa3, 0xbc, 0x6f, 0x12, 0x83, 0xba, 0x1e, 0x15, 0x7d, 0xff, 0xe1, 0x7a, 0x94, 0xbe,
    0x0a, 0xd7, 0xa3, 0x3c, 0x6f, 0x12, 0x83, 0xba, 0x1e, 0x15, 0x7d, 0xff, 0xe1, 0x7a, 0x94, 0x3e, 0x0a, 0xd7, 0xa3, 0x3c, 0x6f, 0x12, 0x83, 0xba, 0x1e, 0x15, 0x7d, 0xff,
    0xe1, 0x7a, 0x94, 0x3e, 0x0a, 0xd7, 0xa3, 0xbc, 0x6f, 0x12, 0x83, 0xba, 0x1e, 0x15, 0x7d, 0xff, 0xe1, 0x7a, 0x94, 0xbe, 0x0a, 0xd7, 0xa3, 0xbc, 0x00, 0x00, 0x00, 0x00,
    0x28, 0x22, 0xc3, 0xff, 0xe1, 0x7a, 0x94, 0xbe, 0x0a, 0xd7, 0xa3, 0x3c, 0x00, 0x00, 0x00, 0x00, 0x28, 0x22, 0xc3, 0xff, 0xe1, 0x7a, 0x94, 0x3e, 0x0a, 0xd7, 0xa3, 0x3c,
    0x00, 0x00, 0x00, 0x00, 0x28, 0x22, 0xc3, 0xff, 0xe1, 0x7a, 0x94, 0x3e, 0x0a, 0xd7, 0xa3, 0xbc, 0x00, 0x00, 0x00, 0x00, 0x28, 0x22, 0xc3, 0xff, 0x15, 0x15, 0x15, 0x15,
    0x15, 0x15, 0x15, 0x15, 0x15, 0x58, 0x00, 0x15, 0x15, 0x00, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15,
    0x07, 0x08, 0x0a, 0x11, 0x0d, 0x17, 0x0f, 0x06, 0x0a, 0x0a, 0x0d, 0x11, 0x08, 0x0a, 0x08, 0x0a, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0a, 0x0a,
    0x11, 0x11, 0x11, 0x0b, 0x15, 0x0e, 0x0e, 0x0f, 0x10, 0x0d, 0x0c, 0x10, 0x10, 0x08, 0x0a, 0x0f, 0x0c, 0x12, 0x10, 0x11, 0x0d, 0x11, 0x0f, 0x0e, 0x0d, 0x0f, 0x0e, 0x15,
    0x0e, 0x0d, 0x0e, 0x0a, 0x0a, 0x0a, 0x11, 0x0d, 0x0d, 0x0d, 0x0d, 0x0b, 0x0d, 0x0d, 0x07, 0x0d, 0x0d, 0x06, 0x07, 0x0c, 0x06, 0x14, 0x0d, 0x0d, 0x0d, 0x0d, 0x09, 0x0b,
    0x08, 0x0d, 0x0c, 0x11, 0x0c, 0x0c, 0x0b, 0x0d, 0x0a, 0x0d, 0x11, 0x15, 0x0d, 0x15, 0x06, 0x0d, 0x0a, 0x11, 0x0d, 0x0d, 0x0d, 0x20, 0x0e, 0x0a, 0x16, 0x15, 0x0e, 0x15,
    0x15, 0x06, 0x06, 0x0a, 0x0a, 0x0b, 0x0d, 0x15, 0x0d, 0x15, 0x0b, 0x0a, 0x15, 0x15, 0x0b, 0x0d, 0x07, 0x08, 0x0d, 0x0d, 0x0d, 0x0d, 0x0a, 0x0d, 0x0d, 0x15, 0x0b, 0x0e,
    0x11, 0x0a, 0x15, 0x0d, 0x0b, 0x11, 0x0b, 0x0b, 0x0d, 0x0d, 0x0d, 0x08, 0x0d, 0x0b, 0x0b, 0x0e, 0x15, 0x15, 0x15, 0x0b, 0x0e, 0x0e, 0x0e, 0x0e, 0x0e, 0x0e, 0x14, 0x0f,
    0x0d, 0x0d, 0x0d, 0x0d, 0x08, 0x08, 0x08, 0x08, 0x10, 0x10, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0f, 0x0f, 0x0f, 0x0f, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d,
    0x0d, 0x0d, 0x14, 0x0b, 0x0d, 0x0d, 0x0d, 0x0d, 0x06, 0x06, 0x06, 0x06, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x11, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0c, 0x0d, 0x0c};

struct LegacyHealthBarVertex
{
    float x, y, z;
    DWORD color;
};
#define HealthBarBDRVertices ((LegacyHealthBarVertex*)(g_legacyPlayerTagStorage))
#define HealthBarBGVertices ((LegacyHealthBarVertex*)(g_legacyPlayerTagStorage + 64))
#define HealthBarVertices ((LegacyHealthBarVertex*)(g_legacyPlayerTagStorage + 128))
#define HealthBarVertices_s LegacyHealthBarVertex
// 0x0006d8b0
void CLegacyPlayerTags::NameTextVertex_s::Initialise(float fX, float fY, float fTu, float fTv)
{
    x = fX;
    y = fY;
    z = 0;
    tu = fTu;
    tv = fTv;
}

// 0x0006d8e0
CLegacyPlayerTags::CLegacyPlayerTags(IDirect3DDevice9* pDevice)
{
    m_pDevice = pDevice;
    m_pTexture = NULL;
    m_pVB = NULL;
    m_pOldStates = NULL;
    m_pNewStates = NULL;

    m_fCharWidth = 0.0f;
    m_fCharHeight = 0.0f;
    m_fScale = 0.0075f;
}

// 0x0006d910
CLegacyPlayerTags::~CLegacyPlayerTags()
{
    if (m_pTexture)
        m_pTexture->Release();
    if (m_pVB)
        m_pVB->Release();
    if (m_pOldStates)
        m_pOldStates->Release();
    if (m_pNewStates)
        m_pNewStates->Release();
}

// 0x0006d950
void CLegacyPlayerTags::InitQuad(char c, float x, float y2, NameTextVertex_s* pVB)
{
    float x2 = x + ((float)g_legacyPlayerTagStorage[192 + c] * m_fScale);
    float y = y2 + (m_fCharHeight * m_fScale);
    float tu = (c % 16) / 16.0f;
    float tu2 = tu + ((1 / 16.0f) * (g_legacyPlayerTagStorage[192 + c] / m_fCharWidth));
    float tv = (c - (c % 16)) / 256.0f;
    float tv2 = tv + 1 / 16.0f;

    pVB[0].Initialise(x, y2, tu, tv2);
    pVB[1].Initialise(x, y, tu, tv);
    pVB[2].Initialise(x2, y, tu2, tv);
    pVB[3] = pVB[0];
    pVB[4] = pVB[2];
    pVB[5].Initialise(x2, y2, tu2, tv2);
}

// 0x0006da80
void CLegacyPlayerTags::DeleteDeviceObjects()
{
    if (m_pVB)
    {
        m_pVB->Release();
        m_pVB = NULL;
    }

    if (m_pOldStates)
    {
        m_pOldStates->Release();
        m_pOldStates = NULL;
    }

    if (m_pNewStates)
    {
        m_pNewStates->Release();
        m_pNewStates = NULL;
    }
}

// 0x0006dad0
void CLegacyPlayerTags::RestoreDeviceObjects()
{
    if (!m_pTexture)
    {
        if (FAILED(D3DXCreateTextureFromFileExA(m_pDevice, g_legacyPlayerTagTextureName, D3DX_DEFAULT, D3DX_DEFAULT, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, D3DX_DEFAULT,
                                                D3DX_DEFAULT, 0, NULL, NULL, &m_pTexture)))
        {
            m_pTexture = NULL;
        }
        else
        {
            D3DSURFACE_DESC desc;
            m_pTexture->GetLevelDesc(0, &desc);
            m_fCharWidth = desc.Width / 16.0f;
            m_fCharHeight = desc.Height / 16.0f;
        }
    }

    if (!m_pVB)
    {
        if (FAILED(m_pDevice->CreateVertexBuffer(((80 * 6) + 1) * sizeof(NameTextVertex_s), D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, (D3DFVF_XYZ | D3DFVF_TEX1), D3DPOOL_DEFAULT,
                                                 &m_pVB, NULL)))
        {
            m_pVB = NULL;
        }
    }

    if (!m_pOldStates)
    {
        D3DXMATRIX matTemp;
        D3DXMatrixIdentity(&matTemp);

        m_pDevice->BeginStateBlock();
        m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
        m_pDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
        m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
        m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        m_pDevice->SetRenderState(D3DRS_CLIPPING, TRUE);
        m_pDevice->SetRenderState(D3DRS_VERTEXBLEND, FALSE);
        m_pDevice->SetRenderState(D3DRS_CLIPPLANEENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        m_pDevice->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
        m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, 0xFFFFFFFF);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        m_pDevice->SetTransform(D3DTS_WORLD, &matTemp);
        m_pDevice->SetStreamSource(0, NULL, 0, 0);
        m_pDevice->SetTexture(0, NULL);
        m_pDevice->SetFVF(0);
        m_pDevice->EndStateBlock(&m_pOldStates);
    }

    if (!m_pNewStates)
    {
        m_pDevice->BeginStateBlock();
        m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
        m_pDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
        m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
        m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        m_pDevice->SetRenderState(D3DRS_CLIPPING, TRUE);
        m_pDevice->SetRenderState(D3DRS_VERTEXBLEND, FALSE);
        m_pDevice->SetRenderState(D3DRS_CLIPPLANEENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        m_pDevice->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        m_pDevice->EndStateBlock(&m_pNewStates);
    }
}

// 0x0006df10
void CLegacyPlayerTags::Begin()
{
    if ((!m_pOldStates) || (!m_pNewStates))
    {
        RestoreDeviceObjects();
        if ((!m_pOldStates) || (!m_pNewStates))
            return;
    }
    m_pOldStates->Capture();
    m_pNewStates->Apply();
}

// 0x0006df50
void CLegacyPlayerTags::End()
{
    if (!m_pOldStates)
    {
        RestoreDeviceObjects();
        if (!m_pOldStates)
            return;
    }
    m_pOldStates->Apply();
}

// 0x0006df80
void CLegacyPlayerTags::Draw(D3DXMATRIX* pWorldTransform, char* pNameText, DWORD dwColor, float fHealth)
{
    if ((!m_pVB) || (!m_pTexture))
    {
        RestoreDeviceObjects();
        if ((!m_pVB) || (!m_pTexture))
            return;
    }

    // Set the world transform.
    m_pDevice->SetTransform(D3DTS_WORLD, pWorldTransform);

    // --- begin: NameTag drawing... ---
    m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
    m_pDevice->SetStreamSource(0, m_pVB, 0, sizeof(NameTextVertex_s));
    m_pDevice->SetTexture(0, m_pTexture);
    m_pDevice->SetFVF((D3DFVF_XYZ | D3DFVF_TEX1));

    int len = (int)strlen(pNameText);
    if (len > 80)
        len = 80;

    NameTextVertex_s* vert_ptr = 0;
    m_pVB->Lock(0, 0, (void**)&vert_ptr, D3DLOCK_DISCARD);

    float fX = 0.0f;
    for (int i = 0; i < len; i++)
    {
        fX += (float)g_legacyPlayerTagStorage[192 + (int)(signed char)pNameText[i]] * m_fScale;
    }
    fX = -(fX / 2);

    for (int i = 0; i < len; i++)
    {
        InitQuad(pNameText[i], fX, 0.05f, vert_ptr);
        fX += (float)g_legacyPlayerTagStorage[192 + (int)(signed char)pNameText[i]] * m_fScale;
        vert_ptr += 6;
    }

    m_pVB->Unlock();

    m_pDevice->DrawPrimitive(D3DPT_TRIANGLELIST, 0, len * 2);
    // --- end: NameTag drawing ---

    // --- begin: HealthBar drawing... ---
    m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, 0xFFFFFFFF);
    m_pDevice->SetTexture(0, NULL);
    m_pDevice->SetFVF((D3DFVF_XYZ | D3DFVF_DIFFUSE));

    if (fHealth > 100.0f)
        fHealth = 100.0f;
    if (fHealth < 0.0f)
        fHealth = 0.0f;

    HealthBarBGVertices[0].x = HealthBarBGVertices[1].x = (0.0058f * fHealth) - 0.29f;

    m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, HealthBarBDRVertices, sizeof(HealthBarVertices_s));
    m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, HealthBarBGVertices, sizeof(HealthBarVertices_s));
    m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, HealthBarVertices, sizeof(HealthBarVertices_s));
    // --- end: HealthBar drawing ---
}

#undef HealthBarBDRVertices
#undef HealthBarBGVertices
#undef HealthBarVertices
#undef HealthBarVertices_s
