#ifndef FONTRENDER_H
#define FONTRENDER_H

#include <d3dx9.h>

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

// Native green-underflow branch clears red and retains green; not generic saturation.
// 0x0006b210
DWORD __stdcall FontDarkenColor(DWORD color, BYTE amount);
// Saturates each RGB channel at255, retaining alpha.
// 0x0006b270
DWORD __stdcall FontLightenColor(DWORD color, BYTE amount);
class CFonts
{
public:
    ID3DXFont *m_pFont, *m_pLittleFont, *m_pShadow, *m_pLittleShadow;
    ID3DXFont* m_pLicensePlateFont;
    ID3DXSprite* m_pDefaultSprite;
    IDirect3DDevice9* m_pDevice;
    char* m_szTempBuffer;
    int m_nFontHeight, m_nLittleFontHeight;
    // 0x0006b530
    CFonts(IDirect3DDevice9*);
    // 0x0006ab40
    ~CFonts();
    // 0x0006abc0
    void OnLostDevice();
    // 0x0006ac00
    void OnResetDevice();
    // 0x0006ac40
    SIZE GetTextScreenSize(const char*, int);
    // 0x0006acf0
    SIZE GetLittleTextScreenSize(const char*, int);
    // 0x0006ada0
    void DrawText(ID3DXSprite*, const char*, RECT, D3DCOLOR, BOOL);
    // 0x0006af20
    void DrawLittleText(ID3DXSprite*, const char*, RECT, int, D3DCOLOR, BOOL);
    // 0x0006b090
    void DrawLicensePlateText(const char*, RECT, D3DCOLOR);
    // 0x0006b320
    void Reset();
    // 0x0006e300
    int GetLittleFontHeight()
    {
        return m_nLittleFontHeight;
    }
};
STATIC_ASSERT(sizeof(CFonts) == 40);
STATIC_ASSERT(offsetof(CFonts, m_szTempBuffer) == 28);

// 0x00118400
#if !defined(MATCHING)
extern const char g_fontMeasureProbe[2];
#else
#define g_fontMeasureProbe "Y"
#endif
// 0x002aca2c
extern CFonts* g_deviceFonts;

// 0x000c6950
int FontGetHeight();
// 0x000c69a0
int FontGetDeathWindowHeight();
// 0x000c6a00
int FontGetWeight();
// 0x000c6a30
const char* FontGetFace();
// 0x000c69e0
int FontGetDialogHeight();

#endif // FONTRENDER_H
