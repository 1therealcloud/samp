#include "archive/ArchiveFS.h"
#include "filehooks.h"
#include "game/hooks.h"
#include "main.h"

#include <process.h>
#include <string.h>

// standard CRT integration adapter
extern "C" BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    return ClientDllMainForward(module, reason, reserved);
}

// 0x002ac9c8
HMODULE g_clientModule;

// 0x002ac9d4
CArchiveFS* g_pArchive;

// 0x0018dc38
DWORD g_clientStartupMarker;

// 0x0009db90
__declspec(noinline) void GameMarkStartupStage()
{
    g_clientStartupMarker = 1;
}

// 0x000c5150
void __cdecl ClientStartupThread(void* argument)
{
    (void)argument;
    if (g_pGame)
        g_pGame->InitGame();
    while (*(volatile DWORD*)0xc8d4c0 != 7)
        Sleep(5);
    GameMarkStartupStage();
    g_pGame->StartGame();
    ExitThread(0);
}
