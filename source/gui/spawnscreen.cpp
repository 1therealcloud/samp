#include "main.h"
#include "gui/spawnscreen.h"

#include "archive/ArchiveFS.h"
#include "d3dhook/ID3DXFontHook.h"
#include "game/entity.h"
#include "game/textdraw.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"

#include <new>
#include <string.h>

struct SpawnScreenVertex
{
    float x, y, z, rhw;
    DWORD color;
    float u, v;

    // 0x000705c0
    SpawnScreenVertex() {}

    // 0x000705d0
    SpawnScreenVertex(const D3DVECTOR& position, float w, DWORD color, float tu, float tv)
    {
        x = position.x;
        y = position.y;
        z = position.z;
        rhw = w;
        this->color = color;
        u = tu;
        v = tv;
    }
};
STATIC_ASSERT(sizeof(SpawnScreenVertex) == 28);

// 0x000709d0
CSpawnScreen::~CSpawnScreen()
{
    if (m_szSpawnText)
        ::operator delete(m_szSpawnText);
    if (m_pTexture || m_pStateBlockDraw || m_pStateBlockSaved)
        DeleteDeviceObjects();
    CFontRender* ownedFonts = m_pFont;
    if (ownedFonts != pDefaultFont && ownedFonts)
    {
        delete ownedFonts;
        m_pFont = 0;
    }
}

// 0x00070a30
void CSpawnScreen::Draw()
{
    if (m_pFont && m_szSpawnText)
    {
        SIZE size = m_pFont->MeasureText(m_szSpawnText, 0);

        RECT rect;
        rect.bottom = pGame->GetScreenHeight() - 30;
        rect.top = rect.bottom - size.cy;
        rect.left = 20;
        rect.right = rect.left + size.cx;

        m_pFont->RenderText(0, m_szSpawnText, rect, 0xffffffff, TRUE);

        const int texWidth = 185;
        const int texHeight = 73;

        rect.top -= texHeight + 30;
        rect.bottom = rect.top + texHeight;
        rect.left = 20;
        rect.right = rect.left + texWidth;

        if (m_pTexture)
        {
            SpawnScreenVertex v[4];
            float l = rect.left - 0.5f;
            float r = rect.right + 0.5f;
            float t = rect.top - 0.5f;
            float b = rect.bottom + 0.5f;
            v[0] = SpawnScreenVertex(D3DXVECTOR3(l, b, 0.1f), 1.0f, 0xffffffff, 0.0f, 1.0f);
            v[1] = SpawnScreenVertex(D3DXVECTOR3(l, t, 0.1f), 1.0f, 0xffffffff, 0.0f, 0.0f);
            v[2] = SpawnScreenVertex(D3DXVECTOR3(r, b, 0.1f), 1.0f, 0xffffffff, 1.0f, 1.0f);
            v[3] = SpawnScreenVertex(D3DXVECTOR3(r, t, 0.1f), 1.0f, 0xffffffff, 1.0f, 0.0f);

            m_pStateBlockSaved->Capture();
            m_pStateBlockDraw->Apply();

            m_pD3DDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            m_pD3DDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);

            m_pD3DDevice->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
            m_pD3DDevice->SetPixelShader(NULL);
            m_pD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(SpawnScreenVertex));

            m_pStateBlockSaved->Apply();
        }

        char* versionText = (char*)"SA-MP 0.3.DL-R1";
        size = m_pFont->MeasureText(versionText, 0);
        rect.top = rect.bottom;
        rect.bottom = rect.top + size.cy;
        rect.left = 20 + (texWidth - size.cx) / 2;
        rect.right = rect.left + size.cx;

        m_pFont->RenderText(0, versionText, rect, 0xff27abfa, TRUE);
    }
}

// 0x00070630
void CSpawnScreen::SetSpawnText(const char* value)
{
    if (m_szSpawnText)
        ::operator delete(m_szSpawnText);
    m_szSpawnText = 0;
    if (value)
    {
        m_szSpawnText = new char[strlen(value) + 1];
        strcpy(m_szSpawnText, value);
    }
}

// 0x00070690
void CSpawnScreen::RestoreDeviceObjects()
{
    if (m_pD3DDevice)
    {
        if (m_pTexture)
            m_pTexture->Release();
        DWORD index = pFileSystem->GetFileIndex(0xbaddea6b);
        if (index != 0xffffffff)
        {
            BYTE* data = pFileSystem->GetFileData(index);
            DWORD size = pFileSystem->GetFileSize(index);
            D3DXCreateTextureFromFileInMemory(m_pD3DDevice, data, size, &m_pTexture);
        }
        for (int i = 0; i < 2; i++)
        {
            m_pD3DDevice->BeginStateBlock();
            m_pD3DDevice->SetTexture(0, m_pTexture);
            m_pD3DDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
            m_pD3DDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            m_pD3DDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
            m_pD3DDevice->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
            m_pD3DDevice->SetRenderState(D3DRS_ALPHAREF, 8);
            m_pD3DDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
            m_pD3DDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
            m_pD3DDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
            m_pD3DDevice->SetRenderState(D3DRS_STENCILENABLE, FALSE);
            m_pD3DDevice->SetRenderState(D3DRS_CLIPPING, TRUE);
            m_pD3DDevice->SetRenderState(D3DRS_CLIPPLANEENABLE, FALSE);
            m_pD3DDevice->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
            m_pD3DDevice->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
            m_pD3DDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
            m_pD3DDevice->SetRenderState(D3DRS_COLORWRITEENABLE, 0xf);
            m_pD3DDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
            m_pD3DDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            m_pD3DDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
            m_pD3DDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            m_pD3DDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            m_pD3DDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
            m_pD3DDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
            m_pD3DDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
            m_pD3DDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
            m_pD3DDevice->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            m_pD3DDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            m_pD3DDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            m_pD3DDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            if (!i)
                m_pD3DDevice->EndStateBlock(&m_pStateBlockSaved);
            else
                m_pD3DDevice->EndStateBlock(&m_pStateBlockDraw);
        }
    }
    if (m_pFont && m_pFont != pDefaultFont)
        m_pFont->RestoreDeviceObjects();
}

// 0x00070940
void CSpawnScreen::DeleteDeviceObjects()
{
    if (m_pTexture)
        m_pTexture->Release();
    if (m_pStateBlockSaved)
        m_pStateBlockSaved->Release();
    if (m_pStateBlockDraw)
        m_pStateBlockDraw->Release();
    m_pTexture = 0;
    m_pStateBlockSaved = 0;
    m_pStateBlockDraw = 0;
    if (m_pFont && m_pFont != pDefaultFont)
    {
        m_pFont->DeleteDeviceObjects();
        m_pFont = 0;
    }
}

// 0x00070990
CSpawnScreen::CSpawnScreen(IDirect3DDevice9* value)
{
    m_pD3DDevice = value;
    m_szSpawnText = 0;
    m_pTexture = 0;
    m_pStateBlockDraw = 0;
    m_pStateBlockSaved = 0;
    if (m_pD3DDevice)
        m_pFont = pDefaultFont;
    RestoreDeviceObjects();
}
