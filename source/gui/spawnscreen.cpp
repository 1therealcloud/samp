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
#if defined(DL_BUILD)
// 0x0011c74c
const char g_spawnVersionText[] = "SA-MP 0.3.DL-R1";
#else  // DL_BUILD
// 0x000EA724
const char g_spawnVersionText[] = "SA-MP 0.3.7-R5";
#endif // DL_BUILD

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
    if (text)
        ::operator delete(text);
    if (texture || states[1] || states[0])
        OnLostDevice();
    CFonts* ownedFonts = fonts;
    if (ownedFonts != g_deviceFonts && ownedFonts)
    {
        delete ownedFonts;
        fonts = 0;
    }
}

// 0x00070a30
void CSpawnScreen::Draw()
{
    if (fonts && text)
    {
        SIZE size = fonts->GetTextScreenSize(text, 0);

        RECT rect;
        rect.bottom = g_pGame->GetScreenHeight() - 30;
        rect.top = rect.bottom - size.cy;
        rect.left = 20;
        rect.right = rect.left + size.cx;

        fonts->DrawText(0, text, rect, 0xffffffff, TRUE);

        const int texWidth = 185;
        const int texHeight = 73;

        rect.top -= texHeight + 30;
        rect.bottom = rect.top + texHeight;
        rect.left = 20;
        rect.right = rect.left + texWidth;

        if (texture)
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

            states[0]->Capture();
            states[1]->Apply();

            device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);

            device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
            device->SetPixelShader(NULL);
            device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(SpawnScreenVertex));

            states[0]->Apply();
        }

        char* versionText = (char*)g_spawnVersionText;
        size = fonts->GetTextScreenSize(versionText, 0);
        rect.top = rect.bottom;
        rect.bottom = rect.top + size.cy;
        rect.left = 20 + (texWidth - size.cx) / 2;
        rect.right = rect.left + size.cx;

        fonts->DrawText(0, versionText, rect, 0xff27abfa, TRUE);
    }
}

// 0x00070630
void CSpawnScreen::SetText(const char* value)
{
    if (text)
        ::operator delete(text);
    text = 0;
    if (value)
    {
        text = (char*)::operator new(strlen(value) + 1);
        strcpy(text, value);
    }
}

// 0x00070690
void CSpawnScreen::OnResetDevice()
{
    if (device)
    {
        if (texture)
            texture->Release();
        DWORD index = g_pArchive->GetFileIndex(0xbaddea6b);
        if (index != 0xffffffff)
        {
            BYTE* data = g_pArchive->GetFileData(index);
            DWORD size = g_pArchive->GetFileSize(index);
            D3DXCreateTextureFromFileInMemory(device, data, size, &texture);
        }
        for (int i = 0; i < 2; i++)
        {
            device->BeginStateBlock();
            device->SetTexture(0, texture);
            device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
            device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
            device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
            device->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
            device->SetRenderState(D3DRS_ALPHAREF, 8);
            device->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
            device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
            device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
            device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
            device->SetRenderState(D3DRS_CLIPPING, TRUE);
            device->SetRenderState(D3DRS_CLIPPLANEENABLE, FALSE);
            device->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
            device->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
            device->SetRenderState(D3DRS_FOGENABLE, FALSE);
            device->SetRenderState(D3DRS_COLORWRITEENABLE, 0xf);
            device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
            device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
            device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            device->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
            device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
            device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
            device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
            device->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
            device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
            device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
            if (!i)
                device->EndStateBlock(&states[0]);
            else
                device->EndStateBlock(&states[1]);
        }
    }
    if (fonts && fonts != g_deviceFonts)
        fonts->OnResetDevice();
}

// 0x00070940
void CSpawnScreen::OnLostDevice()
{
    if (texture)
        texture->Release();
    if (states[0])
        states[0]->Release();
    if (states[1])
        states[1]->Release();
    texture = 0;
    states[0] = 0;
    states[1] = 0;
    if (fonts && fonts != g_deviceFonts)
    {
        fonts->OnLostDevice();
        fonts = 0;
    }
}

// 0x00070990
CSpawnScreen::CSpawnScreen(IDirect3DDevice9* value)
{
    device = value;
    text = 0;
    texture = 0;
    states[1] = 0;
    states[0] = 0;
    if (device)
        fonts = g_deviceFonts;
    OnResetDevice();
}
