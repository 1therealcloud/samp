// SA-MP font orchestration; COM/D3DX implementations remain external.
#include "main.h"
#include "render/fontrender.h"

#include "d3dhook/ID3DXFontHook.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"

#include <DXUTgui.h>

#include <stdlib.h>
#include <string.h>
#define RELEASE_FONT(p)                                                                                                                                                            \
    if (p)                                                                                                                                                                         \
    {                                                                                                                                                                              \
        p->Release();                                                                                                                                                              \
        p = 0;                                                                                                                                                                     \
    }

extern CFontRender* pDefaultFont;

// 0x0006ab40
CFontRender::~CFontRender()
{
    RELEASE_FONT(m_pD3DFont)
    RELEASE_FONT(m_pD3DLittleFont)
    RELEASE_FONT(m_pShadow)
    RELEASE_FONT(m_pLittleShadow)
    RELEASE_FONT(m_pDefaultSprite)
    RELEASE_FONT(m_pLicensePlateFont)
}

// 0x0006b320
void CFontRender::CreateFonts()
{
    if (!m_pD3DDevice)
        return;
    if (m_pD3DFont)
    {
        m_pD3DFont->Release();
        m_pD3DFont = 0;
    }
    if (m_pD3DLittleFont)
    {
        m_pD3DLittleFont->Release();
        m_pD3DLittleFont = 0;
    }
    if (m_pShadow)
    {
        m_pShadow->Release();
        m_pShadow = 0;
    }
    if (m_pLittleShadow)
    {
        m_pLittleShadow->Release();
        m_pLittleShadow = 0;
    }
    if (m_pDefaultSprite)
    {
        m_pDefaultSprite->Release();
        m_pDefaultSprite = 0;
    }
    if (m_pLicensePlateFont)
    {
        m_pLicensePlateFont->Release();
        m_pLicensePlateFont = 0;
    }

    int height = FontGetHeight();
    int smallHeight = height - 2;
    int weight = FontGetWeight();
    const char* face = FontGetFace();
    ID3DXFont* font;
    D3DXCreateFontA(m_pD3DDevice, height, 0, weight, 1, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face, &font);
    CFontWrapper* wrapper = new CFontWrapper;
    wrapper->font = font;
    m_pD3DFont = wrapper;
    D3DXCreateFontA(m_pD3DDevice, height, 0, weight, 1, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face, &m_pShadow);
    D3DXCreateFontA(m_pD3DDevice, smallHeight, 0, weight, 1, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face, &font);
    wrapper = new CFontWrapper;
    wrapper->font = font;
    m_pD3DLittleFont = wrapper;
    D3DXCreateFontA(m_pD3DDevice, smallHeight, 0, weight, 1, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face, &m_pLittleShadow);
    D3DXCreateSprite(m_pD3DDevice, &m_pDefaultSprite);
    // The native Reset overwrites this pointer without freeing its old buffer.
    m_szTempBuffer = (char*)calloc(1, 100001);
    D3DXCreateFontA(m_pD3DDevice, 38, 10, 700, 1, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, "Arial", &m_pLicensePlateFont);
    wrapper = new CFontWrapper;
    wrapper->font = m_pLicensePlateFont;
    m_pLicensePlateFont = wrapper;
    m_iFontHeight = MeasureText("Y", 0).cy;
    m_iLittleFontHeight = MeasureLittleText("Y", 0).cy;
}

// 0x0006abc0
void CFontRender::DeleteDeviceObjects()
{
    m_pD3DFont->OnLostDevice();
    m_pD3DLittleFont->OnLostDevice();
    m_pShadow->OnLostDevice();
    m_pLittleShadow->OnLostDevice();
    m_pDefaultSprite->OnLostDevice();
    m_pLicensePlateFont->OnLostDevice();
}

// 0x0006ac00
void CFontRender::RestoreDeviceObjects()
{
    m_pD3DFont->OnResetDevice();
    m_pD3DLittleFont->OnResetDevice();
    m_pShadow->OnResetDevice();
    m_pLittleShadow->OnResetDevice();
    m_pDefaultSprite->OnResetDevice();
    m_pLicensePlateFont->OnResetDevice();
}

// 0x0006ac40
SIZE CFontRender::MeasureText(const char* text, int format)
{
    SIZE size = {0, 0};
    if (strlen(text) > 100000)
        return size;
    strcpy(m_szTempBuffer, text);
    ChatStripColorTags(m_szTempBuffer);
    RECT rect;
    m_pD3DFont->DrawTextA(0, m_szTempBuffer, -1, &rect, format | DT_CALCRECT, 0xff000000);
    size.cx = rect.right - rect.left;
    size.cy = rect.bottom - rect.top;
    return size;
}

// 0x0006acf0
SIZE CFontRender::MeasureLittleText(const char* text, int format)
{
    SIZE size = {0, 0};
    if (strlen(text) > 100000)
        return size;
    strcpy(m_szTempBuffer, text);
    ChatStripColorTags(m_szTempBuffer);
    RECT rect;
    m_pD3DLittleFont->DrawTextA(0, m_szTempBuffer, -1, &rect, format | DT_CALCRECT, 0xff000000);
    size.cx = rect.right - rect.left;
    size.cy = rect.bottom - rect.top;
    return size;
}

// 0x0006ada0
void CFontRender::RenderText(ID3DXSprite* sprite, const char* text, RECT rect, D3DCOLOR color, BOOL shadow)
{
    if (!text || !*text)
        return;
    BOOL ownSprite = FALSE;
    if (!sprite)
    {
        sprite = m_pDefaultSprite;
        ownSprite = TRUE;
        sprite->Begin(D3DXSPRITE_ALPHABLEND);
    }
    if (shadow)
    {
        if (strlen(text) > 100000)
            return;
        strcpy(m_szTempBuffer, text);
        ChatStripColorTags(m_szTempBuffer);
        int length = (int)strlen(m_szTempBuffer);
        --rect.top;
        m_pShadow->DrawTextA(sprite, m_szTempBuffer, length, &rect, DT_NOCLIP, 0xff000000);
        rect.top += 2;
        m_pShadow->DrawTextA(sprite, m_szTempBuffer, length, &rect, DT_NOCLIP, 0xff000000);
        --rect.top;
        --rect.left;
        m_pShadow->DrawTextA(sprite, m_szTempBuffer, length, &rect, DT_NOCLIP, 0xff000000);
        rect.left += 2;
        m_pShadow->DrawTextA(sprite, m_szTempBuffer, length, &rect, DT_NOCLIP, 0xff000000);
        --rect.left;
    }
    m_pD3DFont->DrawTextA(sprite, text, -1, &rect, DT_NOCLIP, color);
    if (ownSprite)
        sprite->End();
}

// 0x0006af20
void CFontRender::RenderLittleText(ID3DXSprite* sprite, const char* text, RECT rect, int format, D3DCOLOR color, BOOL shadow)
{
    if (!text || !*text)
        return;
    BOOL ownSprite = FALSE;
    if (!sprite)
    {
        sprite = m_pDefaultSprite;
        ownSprite = TRUE;
        sprite->Begin(D3DXSPRITE_ALPHABLEND);
    }
    if (shadow)
    {
        if (strlen(text) > 100000)
            return;
        strcpy(m_szTempBuffer, text);
        ChatStripColorTags(m_szTempBuffer);
        int length = (int)strlen(m_szTempBuffer);
        --rect.top;
        m_pLittleShadow->DrawTextA(sprite, m_szTempBuffer, length, &rect, format, 0xff000000);
        rect.top += 2;
        m_pLittleShadow->DrawTextA(sprite, m_szTempBuffer, length, &rect, format, 0xff000000);
        --rect.top;
        --rect.left;
        m_pLittleShadow->DrawTextA(sprite, m_szTempBuffer, length, &rect, format, 0xff000000);
        rect.left += 2;
        m_pLittleShadow->DrawTextA(sprite, m_szTempBuffer, length, &rect, format, 0xff000000);
        --rect.left;
    }
    m_pD3DLittleFont->DrawTextA(sprite, text, -1, &rect, format, color);
    if (ownSprite)
        sprite->End();
}

// 0x0006b090
void CFontRender::RenderLicensePlateText(const char* text, RECT rect, D3DCOLOR color)
{
    if (!text || !*text)
        return;
    ID3DXSprite* sprite = m_pDefaultSprite;
    sprite->Begin(D3DXSPRITE_ALPHABLEND);
    if (strlen(text) > 100000)
        return;
    strcpy(m_szTempBuffer, text);
    ChatStripColorTags(m_szTempBuffer);
    int length = (int)strlen(m_szTempBuffer);
    rect.top -= 2;
    m_pLicensePlateFont->DrawTextA(sprite, m_szTempBuffer, length, &rect, DT_NOCLIP | DT_CENTER | DT_VCENTER, 0xb4f0eee4);
    rect.top += 2;
    rect.left += 2;
    m_pLicensePlateFont->DrawTextA(sprite, m_szTempBuffer, length, &rect, DT_NOCLIP | DT_CENTER | DT_VCENTER, 0xb4f0eee4);
    rect.left -= 2;
    rect.top += 2;
    m_pLicensePlateFont->DrawTextA(sprite, m_szTempBuffer, length, &rect, DT_NOCLIP | DT_CENTER | DT_VCENTER, 0xb4f0eee4);
    rect.top -= 2;
    rect.left -= 2;
    m_pLicensePlateFont->DrawTextA(sprite, m_szTempBuffer, length, &rect, DT_NOCLIP | DT_CENTER | DT_VCENTER, 0xb4f0eee4);
    rect.left += 2;
    m_pLicensePlateFont->DrawTextA(sprite, text, -1, &rect, DT_NOCLIP | DT_CENTER | DT_VCENTER, color);
    sprite->End();
}

// 0x0006b210
DWORD __stdcall FontDarkenColor(DWORD color, BYTE amount)
{
    BYTE alpha = (BYTE)(color >> 24);
    BYTE red = (BYTE)(color >> 16), green = (BYTE)(color >> 8), blue = (BYTE)color;
    if (red > amount)
        red -= amount;
    else
        red = 0;
    if (green > amount)
        green -= amount;
    else
        red = 0;
    if (blue > amount)
        blue -= amount;
    else
        blue = 0;
    DWORD result = ((DWORD)alpha << 8) | red;
    result = (result << 8) | green;
    return (result << 8) | blue;
}

// 0x0006b270
DWORD __stdcall FontLightenColor(DWORD color, BYTE amount)
{
    BYTE alpha = (BYTE)(color >> 24);
    BYTE red = (BYTE)(color >> 16), green = (BYTE)(color >> 8), blue = (BYTE)color;
    if (red + amount < 255)
        red += amount;
    else
        red = 255;
    if (green + amount < 255)
        green += amount;
    else
        green = 255;
    if (blue + amount < 255)
        blue += amount;
    else
        blue = 255;
    DWORD result = ((DWORD)alpha << 8) | red;
    result = (result << 8) | green;
    return (result << 8) | blue;
}

// 0x0006b530
CFontRender::CFontRender(IDirect3DDevice9* device)
{
    m_pD3DDevice = device;
    m_pD3DFont = 0;
    m_pD3DLittleFont = 0;
    m_pShadow = 0;
    m_pLittleShadow = 0;
    m_pDefaultSprite = 0;
    m_pLicensePlateFont = 0;
    CreateFonts();
}
