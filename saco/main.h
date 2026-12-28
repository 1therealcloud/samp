#ifndef MAIN_H
#define MAIN_H

// the include order is from 0.2x and is visible in the binary: inline functions
// come out in the order of their definitions
// clang-format off
#include <stdio.h>
#include <windows.h>
#include <process.h>
#include <string>

#include "dxstdafx.h"
#include "game/game.h"

#include <RakClientInterface.h>
#include <BitStream.h>

#include "net/localplayer.h"
#include "net/remoteplayer.h"
#include "net/netrpc.h"
#include "net/playerpool.h"
#include "net/vehiclepool.h"
#include "net/pickuppool.h"
#include "net/objectpool.h"
#include "net/gangzonepool.h"
#include "net/menupool.h"
#include "net/textdrawpool.h"
#include "net/labelpool.h"
#include "net/actorpool.h"
#include "net/playerinfo.h"
#include "net/netgame.h"
#include "net/scriptrpc.h"

#include "game/custommodels.h"
#include "filehooks.h"
#include "render/fontrender.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/deathwindow.h"
#include "gui/spawnscreen.h"
#include "gui/playertags.h"
#include "gui/scoreboard.h"
#include "gui/label.h"
#include "gui/netstats.h"
#include "gui/svrnetstats.h"
#include "gui/helpdialog.h"
#include "gui/textdrawselection.h"
#include "archive/ArchiveFS.h"
#include "game/scripting.h"
#include "d3dhook/IDirect3DDevice9Hook.h"

#include "cmdprocs.h"
#include "config.h"
#include "game/debugscript.h"

class CNetGame;// clang-format on
class CCmdWindow;
class CChatWindow;
// 0x002aca3c
extern CGame* pGame;
// 0x002aca14
extern CCmdWindow* pCmdWindow;
// 0x002aca10
extern CChatWindow* pChatWindow;
// 0x002aca24
extern CNetGame* pNetGame;
// 0x0018dc38
extern DWORD g_clientStartupMarker;
// 0x0009db90
void GameMarkStartupStage();
// 0x000c5150
void __cdecl LaunchMonitor(void* argument);

// 0x002ac9c8
extern HMODULE hInstance;
// 0x000c6780
BOOL WINAPI ClientDllMain(HINSTANCE module, DWORD reason, LPVOID reserved);
// 0x00060430
LONG WINAPI exc_handler(EXCEPTION_POINTERS* exception);
// 0x000c66b0
void TheGameLoop();

struct IDirect3DDevice9;
// 0x002abe70
extern IDirect3DDevice9* g_clientSavedGameDevice;
// 0x002aca40
extern DWORD bGameInited;
// 0x002aca44
extern DWORD bNetworkInited;
// 0x000c5e70
void DoInitStuff();

// 0x00061cf0
int GetScreenshotFileName(std::string* path);
// 0x00075040
void ClientCaptureScreenshot();
// 0 if all went well, 1..4 if a surface call failed
// 0x00073b80
int ClientSaveRenderTarget(IDirect3DDevice9* device, const char* filename);
// 0x0016be78
extern WNDPROC hOldProc;
// 0x00061940
void ClientRefreshWindowProcedure();
// 0x00061970
BOOL SubclassGameWindow();
// 0x000610d0
LRESULT CALLBACK NewWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
// 0x0016be84
extern DWORD g_clientInputOutsideClick;
// 0x0016be88
extern DWORD g_clientScoreboardOutsideClick;
// 0x00061010
BOOL HandleCharacterInput(unsigned int character);
// 0x00060d90
void SwitchWindowedMode();
// 0x00060de0
BOOL HandleKeyPress(unsigned int key);

// 0x002aca60
extern DWORD g_clientIntegrityFailures;
// 0x002aca64
extern DWORD g_clientIntegrityFailed;
// 0x002aca68
extern DWORD g_clientSkipGameFrame;
// 0x002ac9c0
extern DWORD bQuitGame;
// 0x002ac9c4
extern DWORD dwStartQuitTick;
// 0x000c6630
void TheGraphicsLoop();

#endif // MAIN_H
