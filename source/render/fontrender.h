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
class CFontRender
{
public:
    ID3DXFont *m_pD3DFont, *m_pD3DLittleFont, *m_pShadow, *m_pLittleShadow;
    ID3DXFont* m_pLicensePlateFont;
    ID3DXSprite* m_pDefaultSprite;
    IDirect3DDevice9* m_pD3DDevice;
    char* m_szTempBuffer;
    int m_iFontHeight, m_iLittleFontHeight;
    // 0x0006b530
    CFontRender(IDirect3DDevice9*);
    // 0x0006ab40
    ~CFontRender();
    // 0x0006abc0
    void DeleteDeviceObjects();
    // 0x0006ac00
    void RestoreDeviceObjects();
    // 0x0006ac40
    SIZE MeasureText(const char*, int);
    // 0x0006acf0
    SIZE MeasureLittleText(const char*, int);
    // 0x0006ada0
    void RenderText(ID3DXSprite*, const char*, RECT, D3DCOLOR, BOOL);
    // 0x0006af20
    void RenderLittleText(ID3DXSprite*, const char*, RECT, int, D3DCOLOR, BOOL);
    // 0x0006b090
    void RenderLicensePlateText(const char*, RECT, D3DCOLOR);
    // 0x0006b320
    void CreateFonts();
    // 0x0006e300
    int GetLittleFontHeight()
    {
        return m_iLittleFontHeight;
    }
};
STATIC_ASSERT(sizeof(CFontRender) == 40);
STATIC_ASSERT(offsetof(CFontRender, m_szTempBuffer) == 28);

// 0x00118400
// 0x002aca2c
extern CFontRender* pDefaultFont;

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
