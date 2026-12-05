#include "gui/spawnscreen.h"

#include "archive/ArchiveFS.h"
#include "d3dhook/ID3DXFontHook.h"
#include "game/entity.h"
#include "game/textdraw.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"

#include <new>
#include <string.h>

const std::string g_spawnVersionText = "SA-MP " + g_ClientVersionString;

CSpawnScreen::~CSpawnScreen()
{
    char* text = spawnText;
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

void CSpawnScreen::SetText(const char* value)
{
    char*& text = spawnText;
    if (text)
        ::operator delete(text);
    text = 0;
    if (value)
    {
        const size_t length = strlen(value) + 1;
        text = (char*)::operator new(length);
        memcpy(text, value, length);
    }
}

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
            device->EndStateBlock(&states[i]);
        }
    }
    if (fonts && fonts != g_deviceFonts)
        fonts->OnResetDevice();
}

CSpawnScreen::CSpawnScreen(IDirect3DDevice9* value)
{
    device = value;
    spawnText = 0;
    texture = 0;
    states[1] = 0;
    states[0] = 0;
    if (device)
        fonts = g_deviceFonts;
    OnResetDevice();
}
