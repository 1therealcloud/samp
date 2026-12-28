#include "main.h"
#include "game/textdraw.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/custommodels.h"
#include "game/font.h"
#include "game/game.h"
#include "game/model_preview.h"
#include "game/util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x002a9400
void* g_textDrawTextures[200] = {0};
// 0x002a9720
DWORD g_textDrawTextureUsed[200] = {0};


// Native clears usage flags first, then texture words, without releasing them.
// 0x000b26f0
BOOL GameInitializeTextDrawTextures()
{
    memset(g_textDrawTextureUsed, 0, sizeof(g_textDrawTextureUsed));
    memset(g_textDrawTextures, 0, sizeof(g_textDrawTextures));
    return TRUE;
}

// 0x000b2720
int GameAllocateTextDrawTexture()
{
    for (int i = 0; i != 200; i++)
        if (!g_textDrawTextureUsed[i])
        {
            g_textDrawTextureUsed[i] = 1;
            return i;
        }
    return -1;
}

// 0x000b2750
__declspec(noinline) void GameReleaseTextDrawTexture(int slot)
{
    if (slot >= 0 && slot < 200)
    {
        g_textDrawTextureUsed[slot] = 0;
        if (g_textDrawTextures[slot])
            GameDestroyTextDrawTexture(g_textDrawTextures[slot]);
        g_textDrawTextures[slot] = 0;
    }
}

// 0x000b2790
BOOL GameLoadTextureDictionary(const char* name, const char* filename, BYTE fromSamp)
{
    char directory[65], path[129];
    if (fromSamp)
        strcpy(directory, "SAMP\\");
    else
        strcpy(directory, "models\\txd");
    int index = GameTxdFind(name);
    if (index != -1)
        return TRUE;
    index = GameTxdAdd(name);
    sprintf(path, "%s\\%s.txd", directory, filename);
    if (GameFileExists(path))
    {
        GameTxdLoad(index, path);
        GameTxdAddRef(index);
        return TRUE;
    }
    return FALSE;
}

// 0x000b2860
void* GameLoadDictionaryTexture(const char* dictionary, const char* name)
{
    int index = GameTxdFind(dictionary);
    if (index == -1)
        return 0;
    GameTxdPush();
    GameTxdSetCurrent(index);
    void* texture = GameTxdReadTexture(name);
    GameTxdPop();
    return texture;
}

// 0x000b28a0
void GameDrawTextDrawTexture(void* texture, TextDrawRect* rect, DWORD* color)
{
    if (texture)
    {
        CallRwRenderStateSet(9, 2);
        // GTA SA virtual address; raw handle remains the this argument.
        // clang-format off
        __asm {
            push color
            push rect
            mov ecx,texture
            mov edx,728350h
            call edx
        }
        // clang-format on
    }
}

// 0x000b28d0
void CTextDraw::LoadTexture()
{
    char dictionary[65];
    char texture[65];
    char selected[65];
    memset(dictionary, 0, sizeof(dictionary));
    memset(texture, 0, sizeof(texture));
    memset(selected, 0, sizeof(selected));
    const char* text = data.m_szText;
    const char* colon = strchr(text, ':');
    if (!colon || strlen(text) >= 64 || strchr(text, '\\') || strchr(text, '/'))
        return;
    strncpy(dictionary, text, colon - text);
    strcpy(texture, colon + 1);
    if (data.m_TextDrawData.iTextureSlot == -1)
        return;
    if (!strcmp(dictionary, "hud"))
        strcpy(selected, "hud");
    else if (!strcmp(dictionary, "samaps"))
    {
        strcpy(selected, "samaps");
        if (!GameLoadTextureDictionary(selected, "samaps", 1))
            return;
    }
    else if (!strcmp(dictionary, "vehicleprev"))
    {
        strcpy(selected, "vehicleprev");
        if (!GameLoadTextureDictionary(selected, "vehicles128", 1))
            return;
    }
    else if (g_customModels && strlen(dictionary) < 10 && !strncmp(dictionary, "mdl", 3))
    {
        int model = atoi(dictionary + 3);
        if (!g_customModels->IsObjectEntry(model))
            return;
        if (!g_customModels->GetLoadedFlag(model) && !g_customModels->LoadObjectEntry(model))
            return;
        DWORD hash = g_customModels->GetObjectTextureHash(model);
        if (!hash)
            return;
        sprintf(selected, "%X", hash);
    }
    else
    {
        strncpy(selected, dictionary, 10);
        if (!GameLoadTextureDictionary(selected, dictionary, 0))
            return;
    }
    void* loaded = GameLoadDictionaryTexture(selected, texture);
    g_textDrawTextures[data.m_TextDrawData.iTextureSlot] = loaded;
}

// 0x000b2b50
CTextDraw::~CTextDraw()
{
    GameReleaseTextDrawTexture(data.m_TextDrawData.iTextureSlot);
}

// 0x000b2b60
void CTextDraw::SetText(const char* text)
{
    // Clear precedes input length lookup, including aliased input.
    memset(data.m_szText, 0, 800);
    if (strlen(text) >= 800)
        return;
    strncpy(data.m_szText, text, 800);
    data.m_szText[800] = 0;
    data.m_byteHasKeyCodes = 0;
    char* p = data.m_szText;
    bool inside = false, valid = true;
    int length = 0;
    for (; *p; ++p)
    {
        if (*p == '~')
        {
            if (!inside)
            {
                inside = true;
                if (p[1] == 'k' || p[1] == 'K')
                    data.m_byteHasKeyCodes = 1;
            }
            else
            {
                length = 0;
                inside = false;
                continue;
            }
        }
        if (inside && ++length > 24)
            valid = false;
    }
    if (!valid || inside)
    {
        memcpy(data.m_szText, "Error: unmatched tilde", 23);
        data.m_byteHasKeyCodes = 0;
    }
    if (data.m_byteHasKeyCodes && strlen(data.m_szText) > 255)
    {
        memcpy(data.m_szText, "Error: can't use k-codes in long string", 40);
        data.m_byteHasKeyCodes = 0;
    }
    if (data.m_TextDrawData.dwStyle == 4 && data.m_TextDrawData.iTextureSlot != -1)
    {
        GameReleaseTextDrawTexture(data.m_TextDrawData.iTextureSlot);
        data.m_TextDrawData.iTextureSlot = GameAllocateTextDrawTexture();
        LoadTexture();
    }
}

// 0x000b2c90
void CTextDraw::DrawSprite()
{
    // GTA SA virtual address: 640x448 scale 0x00859520
    float scaleX = pGame->GetScreenWidth() * pGame->GetHudHorizScale();
    float scaleY = pGame->GetScreenHeight() * pGame->GetHudVertScale();
    TextDrawRect rect;
    float x = data.m_TextDrawData.fX;
    float y = data.m_TextDrawData.fY;
    rect.left = x * scaleX;
    rect.top = scaleY * y;
    rect.right = (x + data.m_TextDrawData.fLineWidth) * scaleX;
    rect.bottom = (y + data.m_TextDrawData.fLineHeight) * scaleY;
    if (data.m_byteHovered)
        GameDrawTextDrawTexture(g_textDrawTextures[data.m_TextDrawData.iTextureSlot], &rect, &data.m_dwHoverColor);
    else
        GameDrawTextDrawTexture(g_textDrawTextures[data.m_TextDrawData.iTextureSlot], &rect, &data.m_TextDrawData.dwLetterColor);
    int left = (int)rect.left;
    float width = scaleX * data.m_TextDrawData.fLineWidth;
    data.m_rcSelectable.left = left;
    data.m_rcSelectable.right = (int)(width + left);
    int top = (int)rect.top;
    float height = scaleY * data.m_TextDrawData.fLineHeight;
    data.m_rcSelectable.top = top;
    data.m_rcSelectable.bottom = (int)(height + top);
    data.m_byteHasSelectableRect = 1;
}

// 0x000b2da0
void CTextDraw::DrawString()
{
    if (!this)
        return;
    int length = strlen(data.m_szText);
    if (!length)
        return;
    strcpy(data.m_szString, data.m_szText);
    char* buffer = data.m_szString;
    // GTA SA virtual address: 640x448 scale 0x00859520
    int screenW = pGame->GetScreenWidth();
    int screenH = pGame->GetScreenHeight();
    float hudY = pGame->GetHudVertScale();
    float hudX = pGame->GetHudHorizScale();
    Font_SetScale(screenW * data.m_TextDrawData.fLetterWidth * hudX, screenH * data.m_TextDrawData.fLetterHeight * hudY * 0.5f);
    if (data.m_byteHovered)
        Font_SetColor(data.m_dwHoverColor);
    else
        Font_SetColor(data.m_TextDrawData.dwLetterColor);
    Font_SetJustify(0);
    if (data.m_TextDrawData.byteAlignRight)
        Font_SetOrientation(2);
    else if (data.m_TextDrawData.byteCentered)
        Font_SetOrientation(0);
    else
        Font_SetOrientation(1);
    float wrapX = screenW * data.m_TextDrawData.fLineWidth * hudX;
    Font_SetLineWidth(wrapX);
    float wrapY = screenW * data.m_TextDrawData.fLineHeight * hudX;
    Font_SetLineHeight(wrapY);
    Font_UseBox(data.m_TextDrawData.byteBox, 0);
    Font_UseBoxColor(data.m_TextDrawData.dwBoxColor);
    Font_SetProportional(data.m_TextDrawData.byteProportional);
    Font_SetDropColor(data.m_TextDrawData.dwBackgroundColor);
    if (data.m_TextDrawData.byteOutline)
        Font_SetOutline(data.m_TextDrawData.byteOutline);
    else
        Font_SetShadow(data.m_TextDrawData.byteShadow);
    Font_SetFontStyle(data.m_TextDrawData.dwStyle);
    Font_InsertNumbers(buffer, -1, -1, -1, -1, -1, -1, buffer);
    if (data.m_byteHasKeyCodes)
        Font_InsertControlKeys(buffer);
    float posY = screenH - (448.0f - data.m_TextDrawData.fY) * (screenH * hudY);
    float posX = screenW - (640.0f - data.m_TextDrawData.fX) * (screenW * hudX);
    Font_PrintString(posX, posY, buffer);
    Font_SetOutline(0);
    if (data.m_TextDrawData.byteAlignRight)
    {
        data.m_rcSelectable.left = (int)(posX - (wrapX - posX));
        data.m_rcSelectable.right = (int)posX;
        data.m_rcSelectable.top = (int)posY;
        data.m_rcSelectable.bottom = (int)(posY + wrapY);
    }
    else if (data.m_TextDrawData.byteCentered)
    {
        int left = (int)(posX - wrapY * 0.5f);
        data.m_rcSelectable.left = left;
        data.m_rcSelectable.right = (int)wrapY + left;
        data.m_rcSelectable.top = (int)posY;
        data.m_rcSelectable.bottom = (int)(posY + wrapX);
    }
    else
    {
        data.m_rcSelectable.left = (int)posX;
        data.m_rcSelectable.right = (int)(wrapX - posX + posX);
        data.m_rcSelectable.top = (int)posY;
        data.m_rcSelectable.bottom = (int)(posY + wrapY);
    }
    data.m_byteHasSelectableRect = 1;
}

// 0x000b3080
void CTextDraw::Draw()
{
    if (data.m_TextDrawData.iTextureSlot != -1)
        DrawSprite();
    else
        DrawString();
}

// 0x000b30a0
void CTextDraw::PrepareModelPreview()
{
    if (data.m_TextDrawData.dwStyle != 5 || data.m_TextDrawData.iTextureSlot != -1)
        return;
    short* model = &data.m_TextDrawData.sModel;
    if (g_customModels)
    {
        if (g_customModels->IsPedEntry(*model))
        {
            if (!GameIsPedModel(*model) && !g_customModels->DoesExist(*model))
                *model = 0;
        }
        else if (g_customModels->IsObjectEntry(*model) && !g_customModels->GetLoadedFlag(*model) && !g_customModels->LoadObjectEntry(*model))
        {
            *model = 0x48c7;
        }
    }
    void* created;
    if (GameIsPedModel(*model))
    {
        if (!GameHasModelInfo(*model))
            *model = 0;
        created = g_modelPreview->RenderPed(*model, data.m_TextDrawData.dwBackgroundColor, (VECTOR*)data.m_TextDrawData.fRotation, data.m_TextDrawData.fZoom);
    }
    else if (*model >= 400 && *model <= 611)
    {
        created = g_modelPreview->RenderVehicle(*model, data.m_TextDrawData.dwBackgroundColor, (VECTOR*)data.m_TextDrawData.fRotation, data.m_TextDrawData.fZoom, data.m_TextDrawData.sVehicleColor1,
                                                data.m_TextDrawData.sVehicleColor2);
    }
    else if ((*model > 320 && *model <= 373) || *model >= 615)
    {
        if (!GameHasModelInfo(*model))
            *model = 0x48c7;
        created = g_modelPreview->RenderObject(*model, data.m_TextDrawData.dwBackgroundColor, (VECTOR*)data.m_TextDrawData.fRotation, data.m_TextDrawData.fZoom);
    }
    else
    {
        if (*model >= 0)
            return;
        if (!GameIsModelInfoValid(*model))
            *model = 0x48c7;
        created = g_modelPreview->RenderObject(*model, data.m_TextDrawData.dwBackgroundColor, (VECTOR*)data.m_TextDrawData.fRotation, data.m_TextDrawData.fZoom);
    }
    if (created)
    {
        int slot = GameAllocateTextDrawTexture();
        data.m_TextDrawData.iTextureSlot = slot;
        // The original publishes the slot even when it is -1.
        g_textDrawTextures[slot] = created;
    }
}

// 0x000b32b0
void CTextDraw::DeleteDeviceObjects()
{
    if (data.m_TextDrawData.dwStyle == 5 && data.m_TextDrawData.iTextureSlot != -1)
    {
        GameReleaseTextDrawTexture(data.m_TextDrawData.iTextureSlot);
        data.m_TextDrawData.iTextureSlot = -1;
    }
}

// 0x000b32e0
CTextDraw::CTextDraw(const TEXT_DRAW_TRANSMIT* info, const char* text)
{
    memset(&data.m_TextDrawData, 0, sizeof(data.m_TextDrawData));
    *(DWORD*)&data.m_TextDrawData.fLetterWidth = *(const DWORD*)&info->fLetterWidth;
    *(DWORD*)&data.m_TextDrawData.fLetterHeight = *(const DWORD*)&info->fLetterHeight;
    data.m_TextDrawData.dwLetterColor = info->dwLetterColor;
    data.m_TextDrawData.unknown0c = 0;
    data.m_TextDrawData.byteCentered = (info->byteFlags >> 3) & 1;
    data.m_TextDrawData.byteBox = info->byteFlags & 1;
    *(DWORD*)&data.m_TextDrawData.fLineWidth = *(const DWORD*)&info->fLineWidth;
    *(DWORD*)&data.m_TextDrawData.fLineHeight = *(const DWORD*)&info->fLineHeight;
    data.m_TextDrawData.dwBoxColor = info->dwBoxColor;
    data.m_TextDrawData.byteProportional = (info->byteFlags >> 4) & 1;
    data.m_TextDrawData.dwBackgroundColor = info->dwBackgroundColor;
    data.m_TextDrawData.byteShadow = info->byteShadow;
    data.m_TextDrawData.byteOutline = info->byteOutline;
    data.m_TextDrawData.byteAlignLeft = (info->byteFlags >> 1) & 1;
    data.m_TextDrawData.byteAlignRight = (info->byteFlags >> 2) & 1;
    data.m_TextDrawData.dwStyle = info->byteStyle;
    *(DWORD*)&data.m_TextDrawData.fX = *(const DWORD*)&info->fX;
    *(DWORD*)&data.m_TextDrawData.fY = *(const DWORD*)&info->fY;
    data.m_TextDrawData.dwParam1 = 0xffffffff;
    data.m_TextDrawData.dwParam2 = 0xffffffff;
    data.m_TextDrawData.byteSelectable = info->byteSelectable;
    data.m_TextDrawData.sModel = info->sModel;
    *(DWORD*)&data.m_TextDrawData.fRotation[0] = *(const DWORD*)&info->fRotation[0];
    *(DWORD*)&data.m_TextDrawData.fRotation[1] = *(const DWORD*)&info->fRotation[1];
    *(DWORD*)&data.m_TextDrawData.fRotation[2] = *(const DWORD*)&info->fRotation[2];
    *(DWORD*)&data.m_TextDrawData.fZoom = *(const DWORD*)&info->fZoom;
    data.m_TextDrawData.sVehicleColor1 = info->sVehicleColor1;
    data.m_TextDrawData.sVehicleColor2 = info->sVehicleColor2;
    data.m_byteHasKeyCodes = 0;
    data.m_TextDrawData.iTextureSlot = -1;
    SetText(text);
    if (data.m_TextDrawData.dwStyle == 4)
    {
        data.m_TextDrawData.iTextureSlot = GameAllocateTextDrawTexture();
        LoadTexture();
    }
    data.m_byteHasSelectableRect = 0;
    data.m_rcSelectable.left = 0;
    data.m_rcSelectable.right = 0;
    data.m_rcSelectable.top = 0;
    data.m_rcSelectable.bottom = 0;
    data.m_byteHovered = 0;
    data.m_dwHoverColor = 0;
}
