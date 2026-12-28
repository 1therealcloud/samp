#ifndef TEXTDRAW_H
#define TEXTDRAW_H

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
// Packed native transmit record; fields are transferred as raw bits by the constructor.
// The DL record starts with the flags.
struct TEXT_DRAW_TRANSMIT
{
    union
    {
        BYTE byteData[63];
        struct
        {
            BYTE byteFlags;
            float fLetterWidth, fLetterHeight;
            DWORD dwLetterColor;
            float fLineWidth, fLineHeight;
            DWORD dwBoxColor;
            BYTE byteShadow, byteOutline;
            DWORD dwBackgroundColor;
            BYTE byteStyle, byteSelectable;
            float fX, fY;
            short sModel;
            float fRotation[3];
            float fZoom;
            short sVehicleColor1, sVehicleColor2;
        };
    };
};
// Native format/preview block cleared as 91 bytes by the constructor.
// Unknown bytes remain explicit; the 0.2x layout is not used as a DL offset map.
struct TEXT_DRAW_DATA
{
    float fLetterWidth, fLetterHeight;
    DWORD dwLetterColor;
    BYTE unknown0c, byteCentered, byteBox;
    float fLineWidth, fLineHeight;
    DWORD dwBoxColor;
    BYTE byteProportional;
    DWORD dwBackgroundColor;
    BYTE byteShadow, byteOutline, byteAlignLeft, byteAlignRight;
    DWORD dwStyle;
    float fX, fY;
    BYTE unknown30[8];
    DWORD dwParam1, dwParam2;
    int iTextureSlot;
    BYTE byteSelectable;
    short sModel;
    float fRotation[3];
    float fZoom;
    short sVehicleColor1, sVehicleColor2;
};
// Plain storage records have no established standalone native methods.
struct TextDrawState
{
    char m_szText[801];
    char m_szString[801];
    BYTE unknown642[801];
    TEXT_DRAW_DATA m_TextDrawData;
    BYTE unknown9be;
    BYTE m_byteHasSelectableRect, m_byteHasKeyCodes;
    RECT m_rcSelectable;
    BYTE m_byteHovered;
    DWORD m_dwHoverColor;
};
class CTextDraw
{
    TextDrawState data;

public:
    // 0x000b32e0
    CTextDraw(const TEXT_DRAW_TRANSMIT* info, const char* text);
    // 0x00070d10
    RECT* GetSelectableRect()
    {
        return data.m_TextDrawData.byteSelectable && data.m_byteHasSelectableRect ? &data.m_rcSelectable : 0;
    }
    // 0x00070d30
    void SetHover(BYTE active, DWORD color)
    {
        data.m_byteHovered = active;
        data.m_dwHoverColor = color;
    }
    // 0x000b2b50
    ~CTextDraw();
    // 0x000b2b60
    void SetText(const char* text);
    // Texture-name resolution; descriptive recovered method name.
    // 0x000b28d0
    void LoadTexture();
    // 0x000b3080
    void Draw();
    // Preview coordinator; actual GTA preview execution remains unverified.
    // 0x000b30a0
    void PrepareModelPreview();
    // 0x000b32b0
    void DeleteDeviceObjects();
    // 0x000b2c90
    void DrawSprite();
    // 0x000b2da0
    void DrawString();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(TEXT_DRAW_TRANSMIT) == 63);
STATIC_ASSERT(offsetof(TEXT_DRAW_TRANSMIT, fLetterWidth) == 1);
STATIC_ASSERT(offsetof(TEXT_DRAW_TRANSMIT, byteShadow) == 0x19);
STATIC_ASSERT(offsetof(TEXT_DRAW_TRANSMIT, byteStyle) == 0x1f);
STATIC_ASSERT(offsetof(TEXT_DRAW_TRANSMIT, fX) == 0x21);
STATIC_ASSERT(offsetof(TEXT_DRAW_TRANSMIT, sModel) == 0x29);
STATIC_ASSERT(offsetof(TEXT_DRAW_TRANSMIT, fRotation) == 0x2b);
STATIC_ASSERT(offsetof(TEXT_DRAW_TRANSMIT, fZoom) == 0x37);
STATIC_ASSERT(offsetof(TEXT_DRAW_TRANSMIT, sVehicleColor1) == 0x3b);
STATIC_ASSERT(sizeof(TEXT_DRAW_DATA) == 91);
STATIC_ASSERT(offsetof(TEXT_DRAW_DATA, fLineWidth) == 0x0f);
STATIC_ASSERT(offsetof(TEXT_DRAW_DATA, dwBackgroundColor) == 0x1c);
STATIC_ASSERT(offsetof(TEXT_DRAW_DATA, dwStyle) == 0x24);
STATIC_ASSERT(offsetof(TEXT_DRAW_DATA, iTextureSlot) == 0x40);
STATIC_ASSERT(offsetof(TEXT_DRAW_DATA, sModel) == 0x45);
STATIC_ASSERT(offsetof(TextDrawState, m_szString) == 0x321);
STATIC_ASSERT(offsetof(TextDrawState, m_TextDrawData) == 0x963);
STATIC_ASSERT(offsetof(TextDrawState, m_byteHasSelectableRect) == 0x9bf);
STATIC_ASSERT(offsetof(TextDrawState, m_byteHasKeyCodes) == 0x9c0);
STATIC_ASSERT(offsetof(TextDrawState, m_rcSelectable) == 0x9c1);
STATIC_ASSERT(offsetof(TextDrawState, m_byteHovered) == 0x9d1);
STATIC_ASSERT(sizeof(TextDrawState) == 0x9d6);
STATIC_ASSERT(sizeof(CTextDraw) == 0x9d6);
// Shared texture-slot release entry.
// 0x000b2750
void GameReleaseTextDrawTexture(int slot);
// RenderWare rectangle field order.
struct TextDrawRect
{
    float left, bottom, right, top;
};
// 0x002a9400
extern void* g_textDrawTextures[200];
// 0x002a9720
extern DWORD g_textDrawTextureUsed[200];
// 0x00117884
// 0x000b2720
int GameAllocateTextDrawTexture();
// 0x000b2750
void GameReleaseTextDrawTexture(int slot);
// 0x000b3560
void GameDestroyTextDrawTexture(void* texture);
// 0x000b28a0
void GameDrawTextDrawTexture(void* texture, TextDrawRect* rect, DWORD* color);
// 0x000b26f0
BOOL GameInitializeTextDrawTextures();

#endif // TEXTDRAW_H
