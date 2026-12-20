
#include "main.h"
#include "anticheat.h"
#include "cmdprocs.h"
#include "config.h"
#include "d3dhook/ID3DXFontHook.h"
#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/model_preview.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "gui/textdrawselection.h"

#include <RakClientInterface.h>

#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <static_assert.h>

// Client runtime globals, initialization and frame coordination.
// 0x002aca3c
CGame* g_pGame;
// 0x002aca14
CInput* g_pInput;
// 0x002aca10
CChat* g_pChat;
// 0x002aca24
void* g_pNetGame;

// 0x002abe70
IDirect3DDevice9* g_clientSavedGameDevice;
// 0x002aca40
DWORD g_clientDeviceInitialized;
// 0x002aca44
DWORD g_clientNetworkInitialized;
STATIC_ASSERT(sizeof(CNetGame) == 0x3e2);
STATIC_ASSERT(sizeof(CTextDrawSelection) == 10);
// 0x002aca60
DWORD g_clientIntegrityFailures;
// 0x002aca64
DWORD g_clientIntegrityFailed;
// 0x002aca68
DWORD g_clientSkipGameFrame;
// 0x002ac9c0
DWORD g_clientQuitRequested;
// 0x002ac9c4
DWORD g_clientQuitStarted;

// 0x000c5120
inline CTextDrawSelection::CTextDrawSelection()
{
    enabled = 0;
    unknown08 = 0xffff;
    unknown04 = 0xffffffff;
}

// 0x000c54c0
inline void ClientInstallRenderStateHook()
{
    DWORD hook = (DWORD)ClientRenderStateHook;
    // clang-format off
    __asm {
        mov ebx, 0xc97b24
        mov eax, [ebx]
        mov edx, [eax+0x20]
        mov g_clientPreviousRenderState, edx
        mov edx, hook
        mov [eax+0x20], edx
    }
    // clang-format on
}

// 0x000c5550
void ClientRequestQuit()
{
    if (g_pNetGame && *(DWORD*)((BYTE*)g_pNetGame + 0x3cd) == 5)
        (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->Disconnect(500, 0);
    g_clientQuitRequested = 1;
    g_clientQuitStarted = GetTickCount();
}

// 0x000c5e70
void ClientInitializeDeviceAndGui()
{
    if (!g_clientDeviceInitialized)
    {
        ClientInitializePaths();
        sprintf(g_clientConfigFilename, "%s\\sa-mp.cfg", g_clientDataDirectory);
        sprintf(g_clientChatFilename, "%s\\chatlog.txt", g_clientDataDirectory);
        g_pConfig = new CConfig(g_clientConfigFilename);
        timeBeginPeriod(1);
        GameMarkStartupStage();
        ClientInstallWindowProcedure();
        g_clientSavedGameDevice = *(IDirect3DDevice9**)0xc97c28;
        g_gameD3DDevice = g_pGame->GetDevice();
        *(IDirect3DDevice9**)0xc97c28 = new IDirect3DDevice9Hook;
        g_gameD3DDevice->ShowCursor(FALSE);
        g_deviceFonts = new CFonts(g_gameD3DDevice);
        g_pChat = new CChat(g_gameD3DDevice, g_deviceFonts, g_clientChatFilename);
        g_pInput = new CInput(g_gameD3DDevice);
        g_fontOriginalText = (char*)calloc(1, 100001);
        g_fontStrippedText = (char*)calloc(1, 100001);
        if (g_pConfig->GetIntValue("timestamp"))
        {
            CChat* chat = g_pChat;
            chat->m_bTimestamps = true;
            chat->m_bRedraw = TRUE;
        }
        if (g_pConfig->GetIntValue("pagesize"))
            g_pChat->SetPageSize(g_pConfig->GetIntValue("pagesize"));
        ClientInitializeDialogResources();
        if (g_clientSettings.online)
        {
            g_deviceDeathWindow = (BYTE*)new CDeathWindow(g_gameD3DDevice);
            g_deviceSpawnScreen = new CSpawnScreen(g_gameD3DDevice);
            g_devicePlayerTags = new CPlayerTags(g_gameD3DDevice);
            g_deviceScoreboard = new CScoreboard(g_gameD3DDevice);
            g_renderDialog = new CDialog(g_gameD3DDevice);
            g_renderPanel = new CRenderPanel(g_gameD3DDevice);
            g_renderDownloadWindow = new CDownloadWindow(g_gameD3DDevice);
            g_renderNetStats = new CNetStats(g_gameD3DDevice);
            g_renderServerNetStats = new CSrvNetStats(g_gameD3DDevice);
            g_renderHelp = new CHelpDialog(g_gameD3DDevice);
            g_renderChatBubble = new CChatBubble;
        }
        g_deviceLabel = new CLabel(g_gameD3DDevice);
        g_deviceObjectEdit = (BYTE*)new CObjectEdit(g_gameD3DDevice);
        g_renderObjectSelection = new CObjectSelection;
        g_renderTextDrawSelection = new CTextDrawSelection;
        g_devicePlateManager = (BYTE*)new CLicensePlate(g_gameD3DDevice);
        g_deviceMaterialText = new CObjectMaterialText(g_gameD3DDevice);
        g_modelPreview = new CModelPreview;
        ClientInitializeGui();
        Commands::Setup();
        ClientInstallRenderStateHook();
        g_pGame->SetMaxStats();
        g_pGame->LetTimeGo(0);
        if (g_clientSettings.debug)
        {
            CCamera* camera = g_pGame->m_pCamera;
            camera->Detach();
            camera->Restore();
            g_pGame->EnableHUD(TRUE);
            g_pGame->EnableClock(false);
            if (strlen(g_clientSettings.debugScript))
                DebugScript::Initialize(g_clientSettings.debugScript);
        }
        int limit = g_pConfig->GetIntValue("fpslimit");
        if (!limit)
        {
            g_pConfig->WriteIntValue("fpslimit", 48, FALSE);
            limit = 48;
        }
        if (limit >= 20 && limit <= 90)
            g_pGame->SetFrameLimiter(limit);
        if (!g_pConfig->DoesExist("multicore"))
            g_pConfig->WriteIntValue("multicore", 1, FALSE);
        if (!g_pConfig->GetIntValue("multicore"))
            SetProcessAffinityMask(GetCurrentProcess(), 1);
        g_renderAudioStream = new CAudioStream;
        g_renderAudioStream->Reset();
        g_pGame->m_bHeadMove = g_pConfig->GetIntValue("disableheadmove") == 0;
        g_clientDeviceInitialized = 1;
    }
    else if (!g_clientNetworkInitialized && g_clientSettings.online)
    {
        g_pNetGame = new CNetGame(g_clientSettings.host, atoi(g_clientSettings.port), g_clientSettings.nickname, g_clientSettings.password);
        g_clientNetworkInitialized = 1;
    }
}

// 0x000c6630
void ClientProcessFrame()
{
    ClientInitializeDeviceAndGui();
    BOOL fog = TRUE;
    if (g_hookDisableFog)
        fog = FALSE;
    if (g_gameD3DDevice)
    {
        g_gameD3DDevice->SetRenderState(D3DRS_FOGENABLE, fog);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    }
    if (g_pNetGame)
        ((CNetGame*)g_pNetGame)->Process();
    if (g_renderAudioStream)
        g_renderAudioStream->ControlGameRadio();
    if (g_pGame)
        g_pGame->m_pAudio->Process();
}

// 0x000c66b0
void ClientGameLoop()
{
    // clang-format off
    __asm pushad
    ClientProcessFrame();
    __asm popad
    if (!g_clientSkipGameFrame)
    {
        __asm mov edx, 0x53e230
        __asm call edx
    }
    // clang-format on
    if (g_clientSkipGameFrame)
        g_clientSkipGameFrame = 0;
    // clang-format off
    __asm pushad
    // clang-format on
    if (g_pGame && !g_pGame->IsMenuVisible() && g_pNetGame && ((CNetGame*)g_pNetGame)->GetTextDrawPool())
        ((CNetGame*)g_pNetGame)->GetTextDrawPool()->Draw();
    if (g_clientQuitRequested)
    {
        if (GetTickCount() - g_clientQuitStarted > 1000)
        {
            if (g_pNetGame)
            {
                delete (CNetGame*)g_pNetGame;
                g_pNetGame = 0;
            }
            ExitProcess(0);
        }
        // clang-format off
        __asm popad
        // clang-format on
        return;
    }
    if (g_pGame)
        g_pGame->ProcessInputEnabling();
    if (g_clientIntegrityFailures > 10)
        g_clientIntegrityFailed = 1;
    // clang-format off
    __asm popad
    // clang-format on
}

// 0x000c6780
BOOL WINAPI ClientDllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_clientModule = module;
        Settings::Initialize();
        if (g_clientSettings.debug || g_clientSettings.online)
        {
            SetUnhandledExceptionFilter(ClientExceptionFilter);
            g_gameLoopAddress = (DWORD)ClientGameLoop;
            char archivePath[MAX_PATH];
            GetModuleFileNameA(g_clientModule, archivePath, MAX_PATH);
            int end = strlen(archivePath);
            while (archivePath[end] != '\\')
                --end;
            memcpy(archivePath + end + 1, "samp.saa", 9);
            // Native computes archivePath but opens the relative name below.
            g_pArchive = new CArchiveFS;
            if (!g_pArchive->Load("samp.saa"))
            {
                // clang-format off
                __asm { int 3 }
                // clang-format on
            }
            AddFontResourceA("gtaweap3.ttf");
            AddFontResourceA("sampaux3.ttf");
            ArchiveInstallFileHooks();
            ArchiveInstallCursorHook();
            g_pGame = new CGame;
            _beginthread(ClientStartupThread, 0, 0);
        }
    }
    else if (reason == DLL_PROCESS_DETACH && (g_clientSettings.debug || g_clientSettings.online))
    {
        ArchiveRemoveHooks();
    }
    return TRUE;
}

// 0x000c6930
BOOL WINAPI ClientDllMainForward(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    return ClientDllMain(module, reason, reserved);
}

// 0x000c6950
int FontGetHeight()
{
    int height;
    if ((*(int*)0x00c17044) < 1024)
        height = 14;
    else if ((*(int*)0x00c17044) < 1400)
        height = 16;
    else if ((*(int*)0x00c17044) < 1600)
        height = 18;
    else
        height = 20;
    return height + g_pConfig->GetIntValue("fontsize") * 2;
}

// 0x000c69a0
int FontGetDeathWindowHeight()
{
    int base = 14;
    if ((*(int*)0x00c17044) < 1024)
        base = 12;
    int adjusted = (int)((DWORD)base + (DWORD)g_pConfig->GetIntValue("fontsize") * 2);
    return adjusted < base ? base : adjusted;
}

// 0x000c69e0
int FontGetDialogHeight()
{
    return g_pConfig->GetIntValue("fontsize") * 2 + 20;
}

// 0x000c6a00
int FontGetWeight()
{
    int weight = g_pConfig->GetIntValue("fontweight");
    if (weight == 0)
        return 700;
    return weight == 1 ? 400 : 700;
}

// 0x000c6a30
const char* FontGetFace()
{
    if (g_pConfig && g_pConfig->GetStringValue("fontface"))
        return g_pConfig->GetStringValue("fontface");
    return "Arial";
}
