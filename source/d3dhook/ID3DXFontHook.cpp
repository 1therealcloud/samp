
#include "d3dhook/ID3DXFontHook.h"

#include "d3dhook/ID3DXSpriteHook.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"

#include <DXUTgui.h>

#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include <static_assert.h>

// 0x00140bd8
static CFontColorSprite FontColorSprite;
// 0x00174d20
D3DCOLOR dwFontGlyphColor = 0;
// 0x00174d24
DWORD dwFontUnused1 = 0;
// 0x00174d28
DWORD dwFontUnused2 = 0;
// 0x00174d2c
DWORD dwFontUnused3 = 0;
// 0x00174d30
ID3DXSprite* pFontRealSprite = 0;
// 0x00174d34
int iFontGlyphCursor = 0;
// 0x00174d38
wchar_t wszFontWideText[20000] = {0};
// 0x0017e978
DWORD dwFontUnused4 = 0;
// 0x0017e97c
char* pFontOriginalText = 0;
// 0x0017e980
char* pFontStrippedText = 0;

// 0x00073960

STATIC_ASSERT(sizeof(CFontColorSprite) == 4);

// 0x00073440
void FontAnsiToWide(const char* text, wchar_t* output, int capacity)
{
    memset(output, 0, capacity * sizeof(wchar_t));
    int length = MultiByteToWideChar(CP_ACP, 0, text, (int)strlen(text), 0, 0);
    if (length < capacity)
        MultiByteToWideChar(CP_ACP, 0, text, (int)strlen(text), output, length);
}

// 0x000734b0
void FontNextAnsiGlyphColor()
{
    char ch = pFontOriginalText[iFontGlyphCursor];
    while (ch && (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r'))
        ch = pFontOriginalText[++iFontGlyphCursor];
    unsigned long color = ChatParseColorTag(pFontOriginalText + iFontGlyphCursor);
    while (color != 0xffffffff)
    {
        dwFontGlyphColor = color | 0xff000000;
        iFontGlyphCursor += 8;
        ch = pFontOriginalText[iFontGlyphCursor];
        while (ch && (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r'))
            ch = pFontOriginalText[++iFontGlyphCursor];
        color = ChatParseColorTag(pFontOriginalText + iFontGlyphCursor);
    }
    if (pFontOriginalText[iFontGlyphCursor])
    {
        int length = mblen(pFontOriginalText + iFontGlyphCursor, MB_CUR_MAX);
        if (length < 0)
            ++iFontGlyphCursor;
        else
            iFontGlyphCursor += length;
    }
}

// 0x00073580
void FontNextGlyphColor()
{
    wchar_t ch = wszFontWideText[iFontGlyphCursor];
    while (ch && (ch == L' ' || ch == L'\t' || ch == L'\n' || ch == L'\r'))
        ch = wszFontWideText[++iFontGlyphCursor];
    unsigned long color = FontParseWideColorTag(wszFontWideText + iFontGlyphCursor);
    while (color != 0xffffffff)
    {
        dwFontGlyphColor = color | 0xff000000;
        iFontGlyphCursor += 8;
        ch = wszFontWideText[iFontGlyphCursor];
        while (ch && (ch == L' ' || ch == L'\t' || ch == L'\n' || ch == L'\r'))
            ch = wszFontWideText[++iFontGlyphCursor];
        color = FontParseWideColorTag(wszFontWideText + iFontGlyphCursor);
    }
    // the ansi buffer is checked with the utf-16 index
    if (pFontOriginalText[iFontGlyphCursor])
        ++iFontGlyphCursor;
}

// 0x00073660
HRESULT STDMETHODCALLTYPE CFontColorSprite::Draw(IDirect3DTexture9* texture, const RECT* rect, const D3DXVECTOR3* center, const D3DXVECTOR3* position, D3DCOLOR color)
{
    FontNextGlyphColor();
    return pFontRealSprite->Draw(texture, rect, center, position, dwFontGlyphColor);
}

// 0x00073680
INT STDMETHODCALLTYPE CFontWrapper::DrawTextA(ID3DXSprite* sprite, const char* text, INT count, RECT* rect, DWORD format, D3DCOLOR color)
{
    if (sprite)
    {
        pFontRealSprite = sprite;
        dwFontGlyphColor = color;
        iFontGlyphCursor = 0;
        if (strlen(text) > 100000)
            return 0;
        strcpy(pFontOriginalText, text);
        strcpy(pFontStrippedText, text);
        FontAnsiToWide(pFontOriginalText, wszFontWideText, 20000);
        ChatStripColorTags(pFontStrippedText);
        return font->DrawTextA(&FontColorSprite, pFontStrippedText, (INT)strlen(pFontStrippedText), rect, format, color);
    }
    return font->DrawTextA(0, text, count, rect, format, color);
}

// 0x00073770
HRESULT STDMETHODCALLTYPE CFontWrapper::QueryInterface(REFIID iid, void** output)
{
    return font->QueryInterface(iid, output);
}

// 0x00073780
ULONG STDMETHODCALLTYPE CFontWrapper::AddRef()
{
    return font->AddRef();
}

// 0x00073790
ULONG STDMETHODCALLTYPE CFontWrapper::Release()
{
    return font->Release();
}

// 0x000737a0
HRESULT STDMETHODCALLTYPE CFontWrapper::GetDevice(IDirect3DDevice9** device)
{
    return font->GetDevice(device);
}

// 0x000737b0
HRESULT STDMETHODCALLTYPE CFontWrapper::GetDescA(D3DXFONT_DESCA* desc)
{
    return font->GetDescA(desc);
}

// 0x000737c0
HRESULT STDMETHODCALLTYPE CFontWrapper::GetDescW(D3DXFONT_DESCW* desc)
{
    return font->GetDescW(desc);
}

// 0x000737d0
BOOL STDMETHODCALLTYPE CFontWrapper::GetTextMetricsA(TEXTMETRICA* metrics)
{
    return font->GetTextMetricsA(metrics);
}

// 0x000737e0
BOOL STDMETHODCALLTYPE CFontWrapper::GetTextMetricsW(TEXTMETRICW* metrics)
{
    return font->GetTextMetricsW(metrics);
}

// 0x000737f0
HDC STDMETHODCALLTYPE CFontWrapper::GetDC()
{
    return font->GetDC();
}

// 0x00073800
HRESULT STDMETHODCALLTYPE CFontWrapper::GetGlyphData(UINT glyph, IDirect3DTexture9** texture, RECT* box, POINT* increment)
{
    return font->GetGlyphData(glyph, texture, box, increment);
}

// 0x00073810
HRESULT STDMETHODCALLTYPE CFontWrapper::PreloadCharacters(UINT first, UINT last)
{
    return font->PreloadCharacters(first, last);
}

// 0x00073820
HRESULT STDMETHODCALLTYPE CFontWrapper::PreloadGlyphs(UINT first, UINT last)
{
    return font->PreloadGlyphs(first, last);
}

// 0x00073830
HRESULT STDMETHODCALLTYPE CFontWrapper::PreloadTextA(const char* text, INT count)
{
    return font->PreloadTextA(text, count);
}

// 0x00073840
HRESULT STDMETHODCALLTYPE CFontWrapper::PreloadTextW(const wchar_t* text, INT count)
{
    return font->PreloadTextW(text, count);
}

// 0x00073850
INT STDMETHODCALLTYPE CFontWrapper::DrawTextW(ID3DXSprite* sprite, const wchar_t* text, INT count, RECT* rect, DWORD format, D3DCOLOR color)
{
    return font->DrawTextW(sprite, text, count, rect, format, color);
}

// 0x00073860
HRESULT STDMETHODCALLTYPE CFontWrapper::OnLostDevice()
{
    return font->OnLostDevice();
}

// 0x00073870
HRESULT STDMETHODCALLTYPE CFontWrapper::OnResetDevice()
{
    return font->OnResetDevice();
}

// 0x00073880
HRESULT STDMETHODCALLTYPE CFontColorSprite::QueryInterface(REFIID iid, void** output)
{
    return pFontRealSprite->QueryInterface(iid, output);
}

// 0x00073890
ULONG STDMETHODCALLTYPE CFontColorSprite::AddRef()
{
    return pFontRealSprite->AddRef();
}

// 0x000738a0
ULONG STDMETHODCALLTYPE CFontColorSprite::Release()
{
    return pFontRealSprite->Release();
}

// 0x000738b0
HRESULT STDMETHODCALLTYPE CFontColorSprite::GetDevice(IDirect3DDevice9** device)
{
    return pFontRealSprite->GetDevice(device);
}

// 0x000738c0
HRESULT STDMETHODCALLTYPE CFontColorSprite::GetTransform(D3DXMATRIX* transform)
{
    return pFontRealSprite->GetTransform(transform);
}

// 0x000738d0
HRESULT STDMETHODCALLTYPE CFontColorSprite::SetTransform(const D3DXMATRIX* transform)
{
    return pFontRealSprite->SetTransform(transform);
}

// 0x000738e0
HRESULT STDMETHODCALLTYPE CFontColorSprite::SetWorldViewRH(const D3DXMATRIX* world, const D3DXMATRIX* view)
{
    return pFontRealSprite->SetWorldViewRH(world, view);
}

// 0x000738f0
HRESULT STDMETHODCALLTYPE CFontColorSprite::SetWorldViewLH(const D3DXMATRIX* world, const D3DXMATRIX* view)
{
    return pFontRealSprite->SetWorldViewLH(world, view);
}

// 0x00073900
HRESULT STDMETHODCALLTYPE CFontColorSprite::Begin(DWORD flags)
{
    return pFontRealSprite->Begin(flags);
}

// 0x00073910
HRESULT STDMETHODCALLTYPE CFontColorSprite::Flush()
{
    return pFontRealSprite->Flush();
}

// 0x00073920
HRESULT STDMETHODCALLTYPE CFontColorSprite::End()
{
    return pFontRealSprite->End();
}

// 0x00073930
HRESULT STDMETHODCALLTYPE CFontColorSprite::OnLostDevice()
{
    return pFontRealSprite->OnLostDevice();
}

// 0x00073940
HRESULT STDMETHODCALLTYPE CFontColorSprite::OnResetDevice()
{
    return pFontRealSprite->OnResetDevice();
}
