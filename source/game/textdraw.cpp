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
void* g_textDrawTextures[200];
// 0x002a9720
DWORD g_textDrawTextureUsed[200];
// 0x00117884
const float g_textDrawHalf = 0.5f;
// 0x0011f564
const float g_textDrawVirtualWidth = 640.0f;
// 0x0011f568
const float g_textDrawVirtualHeight = 448.0f;

// 0x0011f54c
const char g_textDrawUnmatchedTilde[23] = "Error: unmatched tilde";
// 0x0011f524
const char g_textDrawLongKeyString[40] = "Error: can't use k-codes in long string";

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
        ClientSetRenderState(9, 2);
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
    const char* text = data.text;
    const char* colon = strchr(text, ':');
    if (!colon || strlen(text) >= 64 || strchr(text, '\\') || strchr(text, '/'))
        return;
    strncpy(dictionary, text, colon - text);
    strcpy(texture, colon + 1);
    if (data.format.textureSlot == -1)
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
    g_textDrawTextures[data.format.textureSlot] = loaded;
}

// 0x000b2b50
CTextDraw::~CTextDraw()
{
    GameReleaseTextDrawTexture(data.format.textureSlot);
}

// 0x000b2b60
void CTextDraw::SetText(const char* text)
{
    BYTE* state = (BYTE*)this;
    // Clear precedes input length lookup, including aliased input.
    memset(state, 0, 800);
    if (strlen(text) >= 800)
        return;
    strncpy((char*)state, text, 800);
    state[800] = 0;
    data.hasKeyCodes = 0;
    char* p = (char*)state;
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
                    data.hasKeyCodes = 1;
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
        memcpy(state, g_textDrawUnmatchedTilde, 23);
        data.hasKeyCodes = 0;
    }
    if (data.hasKeyCodes && strlen((char*)state) > 255)
    {
        memcpy(state, g_textDrawLongKeyString, 40);
        data.hasKeyCodes = 0;
    }
    if (data.format.style == 4 && data.format.textureSlot != -1)
    {
        GameReleaseTextDrawTexture(data.format.textureSlot);
        data.format.textureSlot = GameAllocateTextDrawTexture();
        LoadTexture();
    }
}

// 0x000b2c90
void CTextDraw::Native0B2C90()
{
    // GTA SA virtual address: 640x448 scale 0x00859520
    float scaleX = g_pGame->GetScreenWidth() * g_pGame->GetHudHorizScale();
    float scaleY = g_pGame->GetScreenHeight() * g_pGame->GetHudVertScale();
    TextDrawRect rect;
    float x = data.format.x;
    float y = data.format.y;
    rect.left = x * scaleX;
    rect.top = scaleY * y;
    rect.right = (x + data.format.lineWidth) * scaleX;
    rect.bottom = (y + data.format.lineHeight) * scaleY;
    if (data.hovered)
        GameDrawTextDrawTexture(g_textDrawTextures[data.format.textureSlot], &rect, &data.hoverColor);
    else
        GameDrawTextDrawTexture(g_textDrawTextures[data.format.textureSlot], &rect, &data.format.letterColor);
    int left = (int)rect.left;
    float width = scaleX * data.format.lineWidth;
    data.selectableRect.left = left;
    data.selectableRect.right = (int)(width + left);
    int top = (int)rect.top;
    float height = scaleY * data.format.lineHeight;
    data.selectableRect.top = top;
    data.selectableRect.bottom = (int)(height + top);
    data.hasSelectableRect = 1;
}

// 0x000b2da0
void CTextDraw::Native0B2DA0()
{
    if (!this)
        return;
    int length = strlen(data.text);
    if (!length)
        return;
    strcpy(data.processedText, data.text);
    char* buffer = data.processedText;
    // GTA SA virtual address: 640x448 scale 0x00859520
    int screenW = g_pGame->GetScreenWidth();
    int screenH = g_pGame->GetScreenHeight();
    float hudY = g_pGame->GetHudVertScale();
    float hudX = g_pGame->GetHudHorizScale();
    Font_SetScale(screenW * data.format.letterWidth * hudX, screenH * data.format.letterHeight * hudY * g_textDrawHalf);
    if (data.hovered)
        Font_SetColor(data.hoverColor);
    else
        Font_SetColor(data.format.letterColor);
    Font_Unk12(0);
    if (data.format.alignRight)
        Font_SetJustify(2);
    else if (data.format.centered)
        Font_SetJustify(0);
    else
        Font_SetJustify(1);
    float wrapX = screenW * data.format.lineWidth * hudX;
    Font_SetLineWidth(wrapX);
    float wrapY = screenW * data.format.lineHeight * hudX;
    Font_SetLineHeight(wrapY);
    Font_UseBox(data.format.box, 0);
    Font_UseBoxColor(data.format.boxColor);
    Font_SetProportional(data.format.proportional);
    Font_SetDropColor(data.format.backgroundColor);
    if (data.format.outline)
        Font_SetOutline(data.format.outline);
    else
        Font_SetShadow(data.format.shadow);
    Font_SetFontStyle(data.format.style);
    Font_UnkConv(buffer, -1, -1, -1, -1, -1, -1, buffer);
    if (data.hasKeyCodes)
        Font_UnkConv2(buffer);
    float posY = screenH - (g_textDrawVirtualHeight - data.format.y) * (screenH * hudY);
    float posX = screenW - (g_textDrawVirtualWidth - data.format.x) * (screenW * hudX);
    Font_PrintString(posX, posY, buffer);
    Font_SetOutline(0);
    if (data.format.alignRight)
    {
        data.selectableRect.left = (int)(posX - (wrapX - posX));
        data.selectableRect.right = (int)posX;
        data.selectableRect.top = (int)posY;
        data.selectableRect.bottom = (int)(posY + wrapY);
    }
    else if (data.format.centered)
    {
        int left = (int)(posX - wrapY * g_textDrawHalf);
        data.selectableRect.left = left;
        data.selectableRect.right = (int)wrapY + left;
        data.selectableRect.top = (int)posY;
        data.selectableRect.bottom = (int)(posY + wrapX);
    }
    else
    {
        data.selectableRect.left = (int)posX;
        data.selectableRect.right = (int)(wrapX - posX + posX);
        data.selectableRect.top = (int)posY;
        data.selectableRect.bottom = (int)(posY + wrapY);
    }
    data.hasSelectableRect = 1;
}

// 0x000b3080
void CTextDraw::Draw()
{
    if (data.format.textureSlot != -1)
        Native0B2C90();
    else
        Native0B2DA0();
}

// 0x000b30a0
void CTextDraw::Native0B30A0()
{
    if (data.format.style != 5 || data.format.textureSlot != -1)
        return;
    short* model = &data.format.model;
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
        created = g_modelPreview->RenderPed(*model, data.format.backgroundColor, (CVector*)data.format.rotation, data.format.zoom);
    }
    else if (*model >= 400 && *model <= 611)
    {
        created = g_modelPreview->RenderVehicle(*model, data.format.backgroundColor, (CVector*)data.format.rotation, data.format.zoom, data.format.vehicleColor1,
                                                data.format.vehicleColor2);
    }
    else if ((*model > 320 && *model <= 373) || *model >= 615)
    {
        if (!GameHasModelInfo(*model))
            *model = 0x48c7;
        created = g_modelPreview->RenderObject(*model, data.format.backgroundColor, (CVector*)data.format.rotation, data.format.zoom);
    }
    else
    {
        if (*model >= 0)
            return;
        if (!GameModelQueryB4170(*model))
            *model = 0x48c7;
        created = g_modelPreview->RenderObject(*model, data.format.backgroundColor, (CVector*)data.format.rotation, data.format.zoom);
    }
    if (created)
    {
        int slot = GameAllocateTextDrawTexture();
        data.format.textureSlot = slot;
        // The original publishes the slot even when it is -1.
        g_textDrawTextures[slot] = created;
    }
}

// 0x000b32b0
void CTextDraw::OnLostDevice()
{
    if (data.format.style == 5 && data.format.textureSlot != -1)
    {
        GameReleaseTextDrawTexture(data.format.textureSlot);
        data.format.textureSlot = -1;
    }
}

// 0x000b32e0
CTextDraw::CTextDraw(const TextDrawTransmit* info, const char* text)
{
    memset(&data.format, 0, sizeof(data.format));
    *(DWORD*)&data.format.letterWidth = *(const DWORD*)&info->letterWidth;
    *(DWORD*)&data.format.letterHeight = *(const DWORD*)&info->letterHeight;
    data.format.letterColor = info->letterColor;
    data.format.unknown0c = 0;
    data.format.centered = (info->flags >> 3) & 1;
    data.format.box = info->flags & 1;
    *(DWORD*)&data.format.lineWidth = *(const DWORD*)&info->lineWidth;
    *(DWORD*)&data.format.lineHeight = *(const DWORD*)&info->lineHeight;
    data.format.boxColor = info->boxColor;
    data.format.proportional = (info->flags >> 4) & 1;
    data.format.backgroundColor = info->backgroundColor;
    data.format.shadow = info->shadow;
    data.format.outline = info->outline;
    data.format.alignLeft = (info->flags >> 1) & 1;
    data.format.alignRight = (info->flags >> 2) & 1;
    data.format.style = info->style;
    *(DWORD*)&data.format.x = *(const DWORD*)&info->x;
    *(DWORD*)&data.format.y = *(const DWORD*)&info->y;
    data.format.parameter1 = 0xffffffff;
    data.format.parameter2 = 0xffffffff;
    data.format.selectable = info->selectable;
    data.format.model = info->model;
    *(DWORD*)&data.format.rotation[0] = *(const DWORD*)&info->rotation[0];
    *(DWORD*)&data.format.rotation[1] = *(const DWORD*)&info->rotation[1];
    *(DWORD*)&data.format.rotation[2] = *(const DWORD*)&info->rotation[2];
    *(DWORD*)&data.format.zoom = *(const DWORD*)&info->zoom;
    data.format.vehicleColor1 = info->vehicleColor1;
    data.format.vehicleColor2 = info->vehicleColor2;
    data.hasKeyCodes = 0;
    data.format.textureSlot = -1;
    SetText(text);
    if (data.format.style == 4)
    {
        data.format.textureSlot = GameAllocateTextDrawTexture();
        LoadTexture();
    }
    data.hasSelectableRect = 0;
    data.selectableRect.left = 0;
    data.selectableRect.right = 0;
    data.selectableRect.top = 0;
    data.selectableRect.bottom = 0;
    data.hovered = 0;
    data.hoverColor = 0;
}
