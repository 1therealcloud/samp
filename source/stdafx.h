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



// #pragma todo("text") | fixme("text")
#define _STR(x) #x
#define STR(x) _STR(x)
// "file(line) : " format, so vs makes it clickable in output
#define FILE_LINE __FILE__ "(" STR(__LINE__) ") : "

// usage: #pragma todo("text")
#define todo(msg)  message(FILE_LINE "TODO: " msg)
#define fixme(msg) message(FILE_LINE "FIXME: " msg)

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
