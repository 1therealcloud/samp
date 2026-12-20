#include "archive/ArchiveFS.h"
#include "filehooks.h"
#include "game/hooks.h"
#include "main.h"

#include <process.h>
#include <string.h>

#if !defined(MATCHING)
// standard CRT integration adapter
extern "C" BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    return ClientDllMainForward(module, reason, reserved);
}
#endif

// 0x002ac9c8
HMODULE g_clientModule;

// 0x002ac9d4
CArchiveFS* g_pArchive;

// 0x0018dc38
DWORD g_clientStartupMarker;
