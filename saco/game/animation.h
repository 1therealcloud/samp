#ifndef ANIMATION_H
#define ANIMATION_H

#ifdef _WIN32
#include <windows.h>
#else
#include "../../server/system.h"
#define __stdcall
#endif
// 0x001419d0
extern char szAnimationNames[1812][36];
// 0x001871a8
extern DWORD dwAnimationKeys[1812];
// 0x0009c870
short GameFindAnimation(const char* library, const char* name);
// 0x0009c950
char* GameGetAnimationName(short index);
// index from 1, 0xffff if not found
// 0x0009ca50
WORD GameFindAnimationByKey(DWORD key);
// 0x000b4030
DWORD __stdcall GameGetAnimationGroupKey(int group, int animation);
// 0x000b4080
DWORD __stdcall GameAnimationKey(const char* name);
// 0x0009c980
void GameInitializeAnimationKeys();

#endif // ANIMATION_H
