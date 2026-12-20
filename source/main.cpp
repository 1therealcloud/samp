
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

// 0x002ac390
char g_customProxy[261];
// 0x0011f9c0
const char g_customRegistryKey[] = "Software\\SAMP";
// 0x0011f9dc
const char g_customProxyValue[] = "artwork_proxy";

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

// 0x000c51a0
const char* ClientGetDataDirectory()
{
    return g_clientDataDirectory;
}

// 0x000c51b0
const char* ClientGetCacheDirectory()
{
    return g_clientCacheDirectory;
}

// 0x000c51c0
void ClientInitializeCacheDirectory()
{
    memset(g_clientCacheDirectory, 0, 261);
    DWORD length = 260, type;
    BYTE configured[261];
    memset(configured, 0, sizeof(configured));
    HKEY key;
    sprintf(g_clientCacheDirectory, "%s\\cache", g_clientDataDirectory);
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\SAMP", 0, KEY_READ, &key) == ERROR_SUCCESS)
    {
        if (RegQueryValueExA(key, "model_cache", 0, &type, configured, &length) == ERROR_SUCCESS)
            strncpy(g_clientCacheDirectory, (const char*)configured, 261);
    }
    // Native does not close key and does not validate value type or copied termination.
    if (!ClientPathExists(g_clientCacheDirectory))
        CreateDirectoryA(g_clientCacheDirectory, 0);
    char local[264];
    sprintf(local, "%s\\local", g_clientCacheDirectory);
    if (!ClientPathExists(local))
        CreateDirectoryA(local, 0);
}

// 0x000c52d0
const char* CustomModelGetProxy()
{
    memset(g_customProxy, 0, 261);
    HKEY key;
    DWORD length = 260, type;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, g_customRegistryKey, 0, 0x20019, &key) == ERROR_SUCCESS)
    {
        // native never closes the opened key
        return RegQueryValueExA(key, g_customProxyValue, 0, &type, (BYTE*)g_customProxy, &length) == ERROR_SUCCESS ? g_customProxy : 0;
    }
    return 0;
}

// 0x000c5340
void ClientInitializePaths()
{
    memset(g_clientDataDirectory, 0, 261);
    const char* documents = (const char*)0xc92368; // GTA SA virtual address.
    if (!strlen(documents))
    {
        GetCurrentDirectoryA(261, g_clientDataDirectory);
        return;
    }
    sprintf(g_clientDataDirectory, "%s\\SAMP", documents);
    if (!ClientPathExists(g_clientDataDirectory))
        CreateDirectoryA(g_clientDataDirectory, 0);
    char screens[264];
    sprintf(screens, "%s\\screens", g_clientDataDirectory);
    if (!ClientPathExists(screens))
        CreateDirectoryA(screens, 0);
    ClientInitializeCacheDirectory();
}

// 0x000c5400
void GameSetupD3DFog(DWORD enabled)
{
    if (g_hookDisableFog)
        enabled = 0;
    if (g_gameD3DDevice)
    {
        g_gameD3DDevice->SetRenderState(D3DRS_FOGENABLE, enabled);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    }
}

// 0x000c5450
__declspec(naked) void ClientRenderStateHook()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov g_clientRenderCaller,eax
        mov eax,[esp+4]
        mov g_clientRenderState,eax
        mov eax,[esp+8]
        mov g_clientRenderValue,eax
        cmp g_clientRenderState,14
        jne forward
        cmp g_clientRenderValue,0
        je fog_off
        push 1
        call GameSetupD3DFog
        add esp,4
        mov g_hookFogEnabled,1
        jmp clear_fog
    fog_off:
        push 0
        call GameSetupD3DFog
        add esp,4
        mov g_hookFogEnabled,0
    clear_fog:
        mov byte ptr [esp+8],0
    forward:
        mov eax,g_clientPreviousRenderState
        jmp eax
    }
    // clang-format on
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

// 0x000c54f0
void ClientSetRenderState(DWORD state, DWORD value)
{
    // GTA SA virtual address: RenderWare engine pointer, outside samp.dll.
    // clang-format off
    __asm {
        push value
        push state
        mov ebx, 0xc97b24
        mov eax, [ebx]
        call dword ptr [eax+0x20]
        add esp, 8
    }
    // clang-format on
}

// 0x000c5510
__declspec(naked) DWORD GameRwInvokeEngineSlot24(DWORD first, DWORD second)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push ebx
        push dword ptr [ebp+0xc]
        push dword ptr [ebp+8]
        mov ebx,0xc97b24
        mov eax,dword ptr [ebx]
        call dword ptr [eax+0x24]
        add esp,8
        pop ebx
        pop ebp
        ret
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

// Native parsers have no destination bound; missing opening quotes also have
// no terminator guard. Retain that behavior instead of silently truncating.
// 0x000c5590
void Settings::GetFromCommandLine(const char* line, char* output)
{
    while (*line == ' ')
        ++line;
    while (*line && *line != ' ' && *line != '-' && *line != '/')
        *output++ = *line++;
    *output = 0;
}

// 0x000c55e0
void Settings::GetFromQuotes(const char* line, char* output)
{
    while (*line != '"')
        ++line;
    ++line;
    while (*line && *line != '"')
        *output++ = *line++;
    *output = 0;
}

// 0x000c5620
void ClientDeviceObjectsLost()
{
    if (g_devicePlayerTags)
        g_devicePlayerTags->OnLostDevice();
    if (g_deviceFonts)
        g_deviceFonts->OnLostDevice();
    if (g_deviceSpawnScreen)
        g_deviceSpawnScreen->OnLostDevice();
    if (g_deviceLabel)
        g_deviceLabel->OnLostDevice();
    if (g_devicePlateManager)
        ((CLicensePlate*)g_devicePlateManager)->OnLostDevice();
    if (g_deviceMaterialText)
        g_deviceMaterialText->OnLostDevice();
    if (g_pNetGame && *(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14))
        (*(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14))->ShutdownMaterials();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x137))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x137))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x13b))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x13b))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x13f))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x13f))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x14f))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x14f))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x153))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x153))->OnLostDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x143))
        (*(ID3DXSprite**)(g_deviceDeathWindow + 0x143))->OnLostDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x10b))
        (*(ID3DXFont**)(g_deviceObjectEdit + 0x10b))->OnLostDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x10f))
        (*(ID3DXFont**)(g_deviceObjectEdit + 0x10f))->OnLostDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x107))
        (*(ID3DXLine**)(g_deviceObjectEdit + 0x107))->OnLostDevice();
    if (g_pChat)
        g_pChat->OnLostDevice();
    if (g_pChat && *(DWORD*)((BYTE*)g_pChat + 0x63a6))
        (*(ID3DXSprite**)((BYTE*)g_pChat + 0x63a6))->OnLostDevice();
    if (g_pChat && *(DWORD*)((BYTE*)g_pChat + 0x63aa))
        (*(ID3DXSprite**)((BYTE*)g_pChat + 0x63aa))->OnLostDevice();
    if (g_pInput && g_pInput->m_bEnabled)
        g_pInput->Close();
    if (g_deviceScoreboard && *(DWORD*)g_deviceScoreboard)
        g_deviceScoreboard->Close(true);
    if (g_deviceDialogResources)
        g_deviceDialogResources->OnLostDevice();
    if (g_deviceCursorSurface)
    {
        g_deviceCursorSurface->Release();
        g_deviceCursorSurface = 0;
    }
    g_deviceResetMarker = 0;
    g_hookKeepBuffer = 0;
    if (g_pNetGame)
    {
        BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
        if (pool)
        {
            *(DWORD*)(pool + 0x17894) = 0;
            (*(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc))->ShutdownLicensePlates();
        }
        if (g_pNetGame && *(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x20))
            (*(CTextDrawPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x20))->OnLostDevice();
    }
}

// 0x000c5880
void ClientDeviceObjectsReset()
{
    SetCursor(0);
    if (g_deviceDialogResources)
        g_deviceDialogResources->OnResetDevice();
    if (g_devicePlayerTags)
        g_devicePlayerTags->OnResetDevice();
    if (g_deviceFonts)
        g_deviceFonts->OnResetDevice();
    if (g_deviceSpawnScreen)
        g_deviceSpawnScreen->OnResetDevice();
    if (g_deviceLabel)
        g_deviceLabel->OnResetDevice();
    if (g_devicePlateManager)
        ((CLicensePlate*)g_devicePlateManager)->OnResetDevice();
    if (g_deviceMaterialText)
        g_deviceMaterialText->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x137))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x137))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x13b))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x13b))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x13f))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x13f))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x14f))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x14f))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x153))
        (*(ID3DXFont**)(g_deviceDeathWindow + 0x153))->OnResetDevice();
    if (g_deviceDeathWindow && *(DWORD*)(g_deviceDeathWindow + 0x143))
        (*(ID3DXSprite**)(g_deviceDeathWindow + 0x143))->OnResetDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x10b))
        (*(ID3DXFont**)(g_deviceObjectEdit + 0x10b))->OnResetDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x10f))
        (*(ID3DXFont**)(g_deviceObjectEdit + 0x10f))->OnResetDevice();
    if (g_deviceObjectEdit && *(DWORD*)(g_deviceObjectEdit + 0x107))
        (*(ID3DXLine**)(g_deviceObjectEdit + 0x107))->OnResetDevice();
    if (g_pChat)
        g_pChat->OnResetDevice();
    if (g_pChat && *(DWORD*)((BYTE*)g_pChat + 0x63a6))
        (*(ID3DXSprite**)((BYTE*)g_pChat + 0x63a6))->OnResetDevice();
    if (g_pChat && *(DWORD*)((BYTE*)g_pChat + 0x63aa))
        (*(ID3DXSprite**)((BYTE*)g_pChat + 0x63aa))->OnResetDevice();
    g_gameD3DDevice->CreateOffscreenPlainSurface(32, 32, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &g_deviceCursorSurface, 0);
    D3DXLoadSurfaceFromFileA(g_deviceCursorSurface, 0, 0, "mouse.png", 0, D3DX_FILTER_NONE, 0, 0);
    if (g_deviceCursorSurface)
        g_gameD3DDevice->SetCursorProperties(0, 0, g_deviceCursorSurface);
    if (g_deviceScoreboard)
        g_deviceScoreboard->Recalc();
    if (!g_pGame->IsMenuVisible())
    {
        g_pGame->SetCursorMode(2, FALSE);
        g_pGame->SetCursorMode(0, TRUE);
        g_pGame->ProcessInputEnabling();
    }
    g_hookKeepBuffer = 1;
    if (g_pNetGame)
    {
        BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
        if (pool)
            *(DWORD*)(pool + 0x17894) = 1;
    }
}

// Native clock initialization, QPC delta and multimedia fallback; preserve ST0.
// 0x000c5b00
__declspec(naked) double __cdecl ClientGetFrameElapsed()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [g_clientTimerFrequencyAttempted]
        sub esp, 8
        test eax, eax
        jne timer_c5b42
        lea eax, [esp]
        push eax
        mov dword ptr [g_clientTimerFrequencyAttempted], 1
        call dword ptr [QueryPerformanceFrequency]
        test eax, eax
        mov dword ptr [g_clientTimerUsePerformanceCounter], eax
        je timer_c5baf
        mov ecx, dword ptr [esp]
        mov edx, dword ptr [esp + 4]
        mov dword ptr [g_clientTimerFrequency], ecx
        mov dword ptr [g_clientTimerFrequency+4], edx
        jmp timer_c5b47
    timer_c5b42:
        mov eax, dword ptr [g_clientTimerUsePerformanceCounter]
    timer_c5b47:
        test eax, eax
        je timer_c5baf
        push esi
        push edi
        lea eax, [esp + 8]
        push eax
        call dword ptr [QueryPerformanceCounter]
        mov al, byte ptr [g_clientTimerFlags]
        mov ecx, dword ptr [esp + 8]
        test al, 1
        mov eax, dword ptr [esp + 0ch]
        jne timer_c5b76
        or dword ptr [g_clientTimerFlags], 1
        mov esi, ecx
        mov edx, eax
        jmp timer_c5b82
    timer_c5b76:
        mov edx, dword ptr [g_clientTimerPreviousCounter+4]
        mov esi, dword ptr [g_clientTimerPreviousCounter]
    timer_c5b82:
        mov edi, ecx
        sub edi, esi
        mov esi, eax
        sbb esi, edx
        mov dword ptr [esp + 8], edi
        mov dword ptr [esp + 0ch], esi
        fild qword ptr [esp + 8]
        fild qword ptr [g_clientTimerFrequency]
        pop edi
        mov dword ptr [g_clientTimerPreviousCounter], ecx
        mov dword ptr [g_clientTimerPreviousCounter+4], eax
        fdivp st(1),st(0)
        pop esi
        add esp, 8
        ret
    timer_c5baf:
        call dword ptr [timeGetTime]
        test eax, eax
        mov dword ptr [esp], eax
        fild dword ptr [esp]
        jge timer_c5bc5
        fadd qword ptr [g_clientTimerUnsignedBias]
    timer_c5bc5:
        mov cl, byte ptr [g_clientTimerFlags]
        fmul qword ptr [g_clientTimerMillisecondScale]
        mov eax, 2
        test cl, al
        jne timer_c5bfa
        mov ecx, dword ptr [g_clientTimerFlags]
        fld st(0)
        fld st(1)
        or ecx, eax
        fsubrp st(1),st(0)
        mov dword ptr [g_clientTimerFlags], ecx
        fxch st(1)
        fstp qword ptr [g_clientTimerPreviousSeconds]
        add esp, 8
        ret
    timer_c5bfa:
        fld qword ptr [g_clientTimerPreviousSeconds]
        fld st(1)
        fsubrp st(1),st(0)
        fxch st(1)
        fstp qword ptr [g_clientTimerPreviousSeconds]
        add esp, 8
        ret
    }
    // clang-format on
}

// 0x000c5c10
DWORD __stdcall GameIntegrityMismatch(DWORD code, DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f)
{
    if (g_pNetGame && g_pGame)
    {
        UnFuck((void*)0x541df5, 5);
        memset((void*)0x541df5, 0x90, 5);
        GameDisableMouseCalls();
        GameClearMouseDelta();
        GameUpdateMouse();
        UnFuck((void*)0x6194a0, 1);
        *(BYTE*)0x6194a0 = 0xc3;
        ++g_clientIntegrityFailures;
    }
    return 69;
}

// The scanner keeps walking through argument values, including quoted paths.
// Later -c/-d occurrences overwrite earlier debug/online selection.
// 0x000c5c90
void Settings::Initialize()
{
    const char* line = GetCommandLineA();
    memset(&g_clientSettings, 0, sizeof(g_clientSettings));
    while (*line)
    {
        if (*line == '-' || *line == '/')
        {
            ++line;
            switch (*line)
            {
                case 'd':
                    g_clientSettings.debug = TRUE;
                    g_clientSettings.online = FALSE;
                    break;
                case 'c':
                    g_clientSettings.online = TRUE;
                    g_clientSettings.debug = FALSE;
                    break;
                case 'z':
                    GetFromCommandLine(++line, g_clientSettings.password);
                    break;
                case 'h':
                    GetFromCommandLine(++line, g_clientSettings.host);
                    break;
                case 'p':
                    GetFromCommandLine(++line, g_clientSettings.port);
                    break;
                case 'n':
                    GetFromCommandLine(++line, g_clientSettings.nickname);
                    break;
                case 'l':
                    GetFromQuotes(++line, g_clientSettings.debugScript);
                    break;
            }
        }
        ++line;
    }
}

// 0x000c5d90
DWORD __cdecl ClientIntegrityFrame(BYTE check)
{
    if (g_clientIntegrityFrameMarker == 69)
    {
        g_clientIntegrityFrameFirst = g_integrityComparisons;
        g_clientIntegrityFramePrevious = g_integrityComparisons;
        g_clientIntegrityFrameMarker = 70;
        return ++g_clientIntegrityFrameCounter;
    }
    if (check)
    {
        if (g_integrityComparisons <= g_clientIntegrityFrameFirst && GameIntegrityMismatch(0x3b, 1, 6, 12, 17, 2, 50) != 69)
            exit(0);
        if (g_clientIntegrityFramePrevious >= g_integrityComparisons && GameIntegrityMismatch(0x3c, 1, 6, 12, 17, 2, 50) != 69)
            exit(0);
        g_clientIntegrityFramePrevious = g_integrityComparisons;
    }
    if (g_clientIntegrityFailures > 5 && GameIntegrityMismatch(0x41, 1, 6, 12, 17, 2, 50) != 69)
        exit(0);
    return ++g_clientIntegrityFrameCounter;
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
