#ifndef TEXTDRAW_H
#define TEXTDRAW_H

#include <stddef.h>
#include <windows.h>

#pragma pack(push, 1)
// Packed native transmit record; fields are transferred as raw bits by the constructor.
// The DL record starts with the flags.
struct TextDrawTransmit
{
    union
    {
        BYTE data[63];
        struct
        {
            BYTE flags;
            float letterWidth, letterHeight;
            DWORD letterColor;
            float lineWidth, lineHeight;
            DWORD boxColor;
            BYTE shadow, outline;
            DWORD backgroundColor;
            BYTE style, selectable;
            float x, y;
            short model;
            float rotation[3];
            float zoom;
            short vehicleColor1, vehicleColor2;
        };
    };
};
// Native format/preview block cleared as 91 bytes by the constructor.
// Unknown bytes remain explicit; the 0.2x layout is not used as a DL offset map.
struct TextDrawData
{
    float letterWidth, letterHeight;
    DWORD letterColor;
    BYTE unknown0c, centered, box;
    float lineWidth, lineHeight;
    DWORD boxColor;
    BYTE proportional;
    DWORD backgroundColor;
    BYTE shadow, outline, alignLeft, alignRight;
    DWORD style;
    float x, y;
    BYTE unknown30[8];
    DWORD parameter1, parameter2;
    int textureSlot;
    BYTE selectable;
    short model;
    float rotation[3];
    float zoom;
    short vehicleColor1, vehicleColor2;
};
// Plain storage records have no established standalone native methods.
struct TextDrawState
{
    char text[801];
    char processedText[801];
    BYTE unknown642[801];
    TextDrawData format;
    BYTE unknown9be;
    BYTE hasSelectableRect, hasKeyCodes;
    RECT selectableRect;
    BYTE hovered;
    DWORD hoverColor;
};
class CTextDraw
{
    union
    {
        TextDrawState data;
        // Retained for the precision-sensitive native drawing assembly.
        BYTE nativeState[0x9d6];
    };

public:
    // 0x000b32e0
    CTextDraw(const TextDrawTransmit* info, const char* text);
    // 0x00070d10
    RECT* GetSelectableRect()
    {
        return data.format.selectable && data.hasSelectableRect ? &data.selectableRect : 0;
    }
    // 0x00070d30
    void SetHover(BYTE active, DWORD color)
    {
        data.hovered = active;
        data.hoverColor = color;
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
    void Native0B30A0();
    // 0x000b32b0
    void OnLostDevice();
    // 0x000b2c90
    void Native0B2C90();
    // 0x000b2da0
    void Native0B2DA0();
};
#pragma pack(pop)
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
