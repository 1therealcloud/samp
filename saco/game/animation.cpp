#ifdef SAMPSRV
#ifdef _WIN32
#include <windows.h>
#endif
#else
#include <NetworkTypes.h>
#endif
#include "game/animation.h"

#include "runutil.h"

#include <stdio.h>
#include <string.h>
// 0x001419d0
char szAnimationNames[1812][36] = {
#include "game/animation_names.inc"
};
#ifndef SAMPSRV
// 0x001871a8
DWORD dwAnimationKeys[1812] = {0};
#endif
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
        if (!strcmp(combined, szAnimationNames[i]))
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
    return szAnimationNames[index - 1];
}

#ifndef SAMPSRV
// 0x0009c980
void GameInitializeAnimationKeys()
{
    for (int i = 0; i != 1812; i++)
    {
        char library[32], name[32];
        memset(library, 0, sizeof(library));
        memset(name, 0, sizeof(name));
        char* separator = strchr(szAnimationNames[i], ':');
        if (separator)
        {
            strncpy(library, szAnimationNames[i], separator - szAnimationNames[i]);
            strcpy(name, separator + 1);
            dwAnimationKeys[i] = GameAnimationKey(name);
        }
    }
}

// 0x0009ca50
WORD GameFindAnimationByKey(DWORD key)
{
    for (int i = 0; i != 1812; i++)
        if (dwAnimationKeys[i] == key)
            return (WORD)(i + 1);
    return 0xffff;
}
#endif
