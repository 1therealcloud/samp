#include "game/animation.h"

#include "runutil.h"

#include <stdio.h>
#include <string.h>
// 0x001419d0
char g_animationNames[1812][36] = {
#include "game/animation_names.inc"
};
// 0x001871a8
DWORD g_animationKeys[1812];
// 0x0009c870
WORD GameFindAnimation(const char* library, const char* name)
{
    char combined[40];
    int i = 0;
    if (!library || !name)
        return 0xffff;
    if (strlen(library) + strlen(name) > 36)
        return 0xffff;
    sprintf(combined, "%s:%s", library, name);
    Util_strupr(combined);
    while (i != 1812)
    {
        if (!strcmp(combined, g_animationNames[i]))
            return (WORD)(i + 1);
        i++;
    }
    return 0xffff;
}

// 0x0009c950
char* GameGetAnimationName(short index)
{
    if (index > 1812 || index < 1)
        return 0;
    return g_animationNames[index - 1];
}

// 0x000b4080
DWORD __stdcall GameAnimationKey(const char* name)
{
    DWORD result = 0;
    // clang-format off
    __asm {
        push name
        mov edx, 0x53cf30
        call edx
        mov result, eax
        pop edx
    }
    // clang-format on
    return result;
}

// 0x0009c980
void GameInitializeAnimationKeys()
{
    for (int i = 0; i != 1812; i++)
    {
        char library[32], name[32];
        memset(library, 0, sizeof(library));
        memset(name, 0, sizeof(name));
        char* separator = strchr(g_animationNames[i], ':');
        if (separator)
        {
            strncpy(library, g_animationNames[i], separator - g_animationNames[i]);
            strcpy(name, separator + 1);
            g_animationKeys[i] = GameAnimationKey(name);
        }
    }
}

// 0x0009ca50
WORD GameFindAnimationByKey(DWORD key)
{
    for (int i = 0; i != 1812; i++)
        if (g_animationKeys[i] == key)
            return (WORD)(i + 1);
    return 0xffff;
}

// 0x000b4030
DWORD __stdcall GameGetAnimationGroupKey(int group, int animation)
{
    void* entry = 0;
    DWORD result = 0;
    // GTA SA virtual address: lookup returns an opaque association descriptor
    // clang-format off
    __asm {
        push animation
        push group
        mov edx, 0x4d3a60
        call edx
        mov entry, eax
        pop edx
        pop edx
    }
    // clang-format on
    if (entry)
    {
        // clang-format off
        __asm {
            mov edx, [eax+0x10]
            mov eax, [edx]
            mov result, eax
        }
        // clang-format on
    }
    return result;
}
