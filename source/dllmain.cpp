#include "archive/ArchiveFS.h"
#include "filehooks.h"
#include "game/hooks.h"
#include "main.h"

#include <process.h>
#include <string.h>

#if defined(MATCHING)
// 0x00155488
DWORD g_unused155488 = 0xff00ff;
#endif
// 0x0015548c
DWORD g_clientIntegrityFrameMarker = 69;

#if !defined(MATCHING)
// standard CRT integration adapter
extern "C" BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    return ClientDllMainForward(module, reason, reserved);
}
#endif

extern CArchiveFS* g_pArchive;
extern HMODULE g_clientModule;


extern DWORD g_clientStartupMarker;
