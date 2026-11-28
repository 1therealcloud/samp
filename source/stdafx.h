#ifndef STDAFX_H
#define STDAFX_H

// clang-format off

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <dxstdafx.h> // dxut
#include <windows.h>
#include <wincrypt.h> // for archive

#include <math.h>
#include <stdio.h>
#include <string.h>



// Ensure OutputDebugString() is disabled on release builds
#ifndef _DEBUG

#undef OutputDebugString
#define OutputDebugString(a) ((void)0)

#undef OutputDebugStringA
#define OutputDebugStringA(a) ((void)0)

#undef OutputDebugStringW
#define OutputDebugStringW(a) ((void)0)

#endif

#endif // STDAFX_H
