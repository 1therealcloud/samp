#include <windows.h>
#include "game/util.h"

#include <string.h>

// 0x00151b20
DWORD dwHudColors[1000] = {
#include "game/player_color_values.inc"
};

// 0x0018f6c0
DWORD dwUseHudColors[1000] = {0};
// 0x000a6f50
void __stdcall SetRadarColor(DWORD index, DWORD color)
{
    if (index < sizeof(dwUseHudColors))
        dwUseHudColors[index] = color;
}

// 0x000a6f70
DWORD __stdcall TranslateColorCodeToRGBA(DWORD index)
{
    if (index == 1004)
        return 0x89a4c440;
    if (index == 1005)
        return 0xaa0000ff;
    if (index == 1006)
        return 0xe2c063ff;
    if (index < sizeof(dwUseHudColors))
        return dwUseHudColors[index];
    return index;
}

// 0x000a6fc0
void GameResetRadarColors()
{
    memcpy(dwUseHudColors, dwHudColors, sizeof(dwUseHudColors));
}
