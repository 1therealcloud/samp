#define RAKNET_NO_UNASSIGNED_IDS

#include "main.h"
#include "anticheat.h"
#include "cmdprocs.h"
#include "config.h"
#include "d3dhook/ID3DXFontHook.h"
#include "d3dhook/ID3DXSpriteHook.h"
#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/model_preview.h"
#include "game/util.h"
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

// 0x002abe70
IDirect3DDevice9* g_clientSavedGameDevice = 0;
// 0x002abe78
GAME_SETTINGS tSettings = {0};
// 0x002ac390
char g_customProxy[261] = {0};
// 0x002ac498
char g_clientConfigFilename[520] = {0};
// 0x002ac6a0
char g_clientChatFilename[264] = {0};
// 0x002ac7a8
char g_clientDataDirectory[261] = {0};
// 0x002ac8b0
char g_clientCacheDirectory[261] = {0};
// 0x002ac9b8
int iGtaVersion = 0;
// 0x002ac9bc
BOOL bGameModded = FALSE;
// 0x002ac9c0
DWORD bQuitGame = 0;
// 0x002ac9c4
DWORD dwStartQuitTick = 0;
// 0x002ac9c8
HMODULE hInstance = 0;
// 0x002ac9cc
DWORD dwGameLoop = 0;
// 0x002ac9d0
IDirect3DDevice9* pD3DDevice = 0;
// 0x002ac9d4
CArchiveFS* pFileSystem = 0;
// 0x002ac9d8
CNewPlayerTags* pNewPlayerTags = 0;
// 0x002ac9dc
CScoreBoard* pScoreBoard = 0;
// 0x002ac9e0
CDialog* g_renderDialog = 0;
// 0x002ac9e4
CRenderPanel* g_renderPanel = 0;
// 0x002ac9e8
CDownloadWindow* g_renderDownloadWindow = 0;
// 0x002ac9ec
CLabel* pLabel = 0;
// 0x002ac9f0
CObjectEdit* g_deviceObjectEdit = 0;
// 0x002ac9f4
CObjectSelection* g_renderObjectSelection = 0;
// 0x002ac9f8
CTextDrawSelection* g_renderTextDrawSelection = 0;
// 0x002ac9fc
CNetStats* pNetStats = 0;
// 0x002aca00
CSvrNetStats* pSvrNetStats = 0;
// 0x002aca04
CHelpDialog* pHelpDialog = 0;
// 0x002aca08
CChatBubble* g_renderChatBubble = 0;
// 0x002aca0c
CConfig* g_pConfig = 0;
// 0x002aca10
CChatWindow* pChatWindow = 0;
// 0x002aca14
CCmdWindow* pCmdWindow = 0;
// 0x002aca18
CDeathWindow* pDeathWindow = 0;
// 0x002aca1c
CAudioStream* g_renderAudioStream = 0;
// 0x002aca20
CSpawnScreen* pSpawnScreen = 0;
// 0x002aca24
CNetGame* pNetGame = 0;
// 0x002aca28
CCustomModels* g_customModels = 0;
// 0x002aca2c
CFontRender* pDefaultFont = 0;
// 0x002aca30
CLicensePlate* g_devicePlateManager = 0;
// 0x002aca34
CObjectMaterialText* g_deviceMaterialText = 0;
// 0x002aca38
CModelPreview* g_modelPreview = 0;
// 0x002aca3c
CGame* pGame = 0;
// 0x002aca40
DWORD bGameInited = 0;
// 0x002aca44
DWORD bNetworkInited = 0;
// 0x002aca48
BYTE g_renderShowVehicleInfo = 0;
// 0x002aca4c
DWORD g_unused2ACA4C = 0;
// 0x002aca50
DWORD dwOrgRwSetState = 0;
// 0x002aca54
DWORD dwSetStateCaller = 0;
// 0x002aca58
DWORD dwSetStateOption = 0;
// 0x002aca5c
DWORD dwSetStateParam = 0;
// 0x002aca60
DWORD g_clientIntegrityFailures = 0;
// 0x002aca64
DWORD g_clientIntegrityFailed = 0;
// 0x002aca68
DWORD g_clientSkipGameFrame = 0;
// 0x002aca6c
DWORD dwFogEnabled = 0;
// 0x002aca70
DWORD gDisableAllFog = 0;
// 0x002aca74
DWORD g_unused2ACA74 = 0;
// 0x002aca78
DWORD g_clientIntegrityFramePrevious = 0;
// 0x002aca7c
DWORD g_clientIntegrityFrameFirst = 0;
// 0x002aca80
DWORD g_clientIntegrityFrameCounter = 0;

// Client runtime globals, initialization and frame coordination.

STATIC_ASSERT(sizeof(CNetGame) == 0x3e2);
STATIC_ASSERT(sizeof(CTextDrawSelection) == 10);

// 0x000c5150
void __cdecl LaunchMonitor(void* argument)
{
    (void)argument;
    if (pGame)
        pGame->InitGame();
    while (*(volatile DWORD*)0xc8d4c0 != 7)
        Sleep(5);
    GameMarkStartupStage();
    pGame->StartGame();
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
    if (!GameFileExists(g_clientCacheDirectory))
        CreateDirectoryA(g_clientCacheDirectory, 0);
    char local[264];
    sprintf(local, "%s\\local", g_clientCacheDirectory);
    if (!GameFileExists(local))
        CreateDirectoryA(local, 0);
}

// 0x000c52d0
const char* CustomModelGetProxy()
{
    memset(g_customProxy, 0, 261);
    HKEY key;
    DWORD length = 260, type;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\SAMP", 0, 0x20019, &key) == ERROR_SUCCESS)
    {
        // native never closes the opened key
        return RegQueryValueExA(key, "artwork_proxy", 0, &type, (BYTE*)g_customProxy, &length) == ERROR_SUCCESS ? g_customProxy : 0;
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
    if (!GameFileExists(g_clientDataDirectory))
        CreateDirectoryA(g_clientDataDirectory, 0);
    char screens[264];
    sprintf(screens, "%s\\screens", g_clientDataDirectory);
    if (!GameFileExists(screens))
        CreateDirectoryA(screens, 0);
    ClientInitializeCacheDirectory();
}

// 0x000c5400
void SetupD3DFog(DWORD enabled)
{
    if (gDisableAllFog)
        enabled = 0;
    if (pD3DDevice)
    {
        pD3DDevice->SetRenderState(D3DRS_FOGENABLE, enabled);
        pD3DDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
        pD3DDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    }
}

// 0x000c5450
__declspec(naked) void ClientRenderStateHook()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov dwSetStateCaller,eax
        mov eax,[esp+4]
        mov dwSetStateOption,eax
        mov eax,[esp+8]
        mov dwSetStateParam,eax
        cmp dwSetStateOption,14
        jne forward
        cmp dwSetStateParam,0
        je fog_off
        push 1
        call SetupD3DFog
        add esp,4
        mov dwFogEnabled,1
        jmp clear_fog
    fog_off:
        push 0
        call SetupD3DFog
        add esp,4
        mov dwFogEnabled,0
    clear_fog:
        mov byte ptr [esp+8],0
    forward:
        mov eax,dwOrgRwSetState
        jmp eax
    }
    // clang-format on
}

// 0x000c54c0
inline void HookRwRenderStateSet()
{
    DWORD hook = (DWORD)ClientRenderStateHook;
    // clang-format off
    __asm {
        mov ebx, 0xc97b24
        mov eax, [ebx]
        mov edx, [eax+0x20]
        mov dwOrgRwSetState, edx
        mov edx, hook
        mov [eax+0x20], edx
    }
    // clang-format on
}

// 0x000c54f0
void CallRwRenderStateSet(DWORD state, DWORD value)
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
DWORD GameRwInvokeEngineSlot24(DWORD first, DWORD second)
{
    // clang-format off
    __asm {
        push second
        push first
        mov ebx, 0xc97b24
        mov eax, [ebx]
        call dword ptr [eax+0x24]
        add esp, 8
    }
    // clang-format on
}

// 0x000c66b0
void TheGameLoop()
{
    // clang-format off
    __asm pushad
    TheGraphicsLoop();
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
    // the original reads the pool field directly here
    if (pGame && !pGame->IsMenuActive() && pNetGame && pNetGame->m_pPools->m_pTextDrawPool)
        pNetGame->m_pPools->m_pTextDrawPool->Draw();
    if (bQuitGame)
    {
        if (GetTickCount() - dwStartQuitTick > 1000)
        {
            if (pNetGame)
            {
                delete pNetGame;
                pNetGame = 0;
            }
            ExitProcess(0);
        }
        // clang-format off
        __asm popad
        // clang-format on
        return;
    }
    if (pGame)
        pGame->ProcessInputDisabling();
    if (g_clientIntegrityFailures > 10)
        g_clientIntegrityFailed = 1;
    // clang-format off
    __asm popad
    // clang-format on
}

// 0x000c5550
void QuitGame()
{
    if (pNetGame && pNetGame->GetGameState() == CNetGame::StateConnected)
        pNetGame->GetRakClient()->Disconnect(500, 0);
    bQuitGame = 1;
    dwStartQuitTick = GetTickCount();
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
void d3d9DestroyDeviceObjects()
{
    if (pNewPlayerTags)
        pNewPlayerTags->DeleteDeviceObjects();
    if (pDefaultFont)
        pDefaultFont->DeleteDeviceObjects();
    if (pSpawnScreen)
        pSpawnScreen->DeleteDeviceObjects();
    if (pLabel)
        pLabel->DeleteDeviceObjects();
    if (g_devicePlateManager)
        g_devicePlateManager->OnLostDevice();
    if (g_deviceMaterialText)
        g_deviceMaterialText->OnLostDevice();
    if (pNetGame && pNetGame->GetObjectPool())
        pNetGame->GetObjectPool()->ShutdownMaterials();
    if (pDeathWindow && pDeathWindow->m_pD3DFont)
        pDeathWindow->m_pD3DFont->OnLostDevice();
    if (pDeathWindow && pDeathWindow->m_pWeaponFont)
        pDeathWindow->m_pWeaponFont->OnLostDevice();
    if (pDeathWindow && pDeathWindow->m_pWeaponBackgroundFont)
        pDeathWindow->m_pWeaponBackgroundFont->OnLostDevice();
    if (pDeathWindow && pDeathWindow->m_pAuxiliaryFont)
        pDeathWindow->m_pAuxiliaryFont->OnLostDevice();
    if (pDeathWindow && pDeathWindow->m_pAuxiliaryBackgroundFont)
        pDeathWindow->m_pAuxiliaryBackgroundFont->OnLostDevice();
    if (pDeathWindow && pDeathWindow->m_pSprite)
        pDeathWindow->m_pSprite->OnLostDevice();
    if (g_deviceObjectEdit && g_deviceObjectEdit->smallFont)
        g_deviceObjectEdit->smallFont->OnLostDevice();
    if (g_deviceObjectEdit && g_deviceObjectEdit->largeFont)
        g_deviceObjectEdit->largeFont->OnLostDevice();
    if (g_deviceObjectEdit && g_deviceObjectEdit->line)
        g_deviceObjectEdit->line->OnLostDevice();
    if (pChatWindow)
        pChatWindow->DeleteDeviceObjects();
    if (pChatWindow && pChatWindow->m_pChatTextSprite)
        pChatWindow->m_pChatTextSprite->OnLostDevice();
    if (pChatWindow && pChatWindow->m_pSprite)
        pChatWindow->m_pSprite->OnLostDevice();
    if (pCmdWindow && pCmdWindow->m_bEnabled)
        pCmdWindow->Disable();
    if (pScoreBoard && pScoreBoard->m_bEnabled)
        pScoreBoard->Disable(true);
    if (pDialogResourceManager)
        pDialogResourceManager->OnLostDevice();
    if (g_deviceCursorSurface)
    {
        g_deviceCursorSurface->Release();
        g_deviceCursorSurface = 0;
    }
    g_deviceResetMarker = 0;
    g_hookKeepBuffer = 0;
    if (pNetGame)
    {
        CVehiclePool* pool = pNetGame->GetVehiclePool();
        if (pool)
        {
            pool->m_bLicensePlatesReady = 0;
            pNetGame->GetVehiclePool()->ShutdownLicensePlates();
        }
        if (pNetGame && pNetGame->GetTextDrawPool())
            pNetGame->GetTextDrawPool()->DeleteDeviceObjects();
    }
}

// 0x000c5880
void d3d9RestoreDeviceObjects()
{
    SetCursor(0);
    if (pDialogResourceManager)
        pDialogResourceManager->OnResetDevice();
    if (pNewPlayerTags)
        pNewPlayerTags->RestoreDeviceObjects();
    if (pDefaultFont)
        pDefaultFont->RestoreDeviceObjects();
    if (pSpawnScreen)
        pSpawnScreen->RestoreDeviceObjects();
    if (pLabel)
        pLabel->RestoreDeviceObjects();
    if (g_devicePlateManager)
        g_devicePlateManager->OnResetDevice();
    if (g_deviceMaterialText)
        g_deviceMaterialText->OnResetDevice();
    if (pDeathWindow && pDeathWindow->m_pD3DFont)
        pDeathWindow->m_pD3DFont->OnResetDevice();
    if (pDeathWindow && pDeathWindow->m_pWeaponFont)
        pDeathWindow->m_pWeaponFont->OnResetDevice();
    if (pDeathWindow && pDeathWindow->m_pWeaponBackgroundFont)
        pDeathWindow->m_pWeaponBackgroundFont->OnResetDevice();
    if (pDeathWindow && pDeathWindow->m_pAuxiliaryFont)
        pDeathWindow->m_pAuxiliaryFont->OnResetDevice();
    if (pDeathWindow && pDeathWindow->m_pAuxiliaryBackgroundFont)
        pDeathWindow->m_pAuxiliaryBackgroundFont->OnResetDevice();
    if (pDeathWindow && pDeathWindow->m_pSprite)
        pDeathWindow->m_pSprite->OnResetDevice();
    if (g_deviceObjectEdit && g_deviceObjectEdit->smallFont)
        g_deviceObjectEdit->smallFont->OnResetDevice();
    if (g_deviceObjectEdit && g_deviceObjectEdit->largeFont)
        g_deviceObjectEdit->largeFont->OnResetDevice();
    if (g_deviceObjectEdit && g_deviceObjectEdit->line)
        g_deviceObjectEdit->line->OnResetDevice();
    if (pChatWindow)
        pChatWindow->RestoreDeviceObjects();
    if (pChatWindow && pChatWindow->m_pChatTextSprite)
        pChatWindow->m_pChatTextSprite->OnResetDevice();
    if (pChatWindow && pChatWindow->m_pSprite)
        pChatWindow->m_pSprite->OnResetDevice();
    pD3DDevice->CreateOffscreenPlainSurface(32, 32, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &g_deviceCursorSurface, 0);
    D3DXLoadSurfaceFromFileA(g_deviceCursorSurface, 0, 0, "mouse.png", 0, D3DX_FILTER_NONE, 0, 0);
    if (g_deviceCursorSurface)
        pD3DDevice->SetCursorProperties(0, 0, g_deviceCursorSurface);
    if (pScoreBoard)
        pScoreBoard->Recalc();
    if (!pGame->IsMenuActive())
    {
        pGame->SetCursorMode(2, FALSE);
        pGame->SetCursorMode(0, TRUE);
        pGame->ProcessInputDisabling();
    }
    g_hookKeepBuffer = 1;
    if (pNetGame)
    {
        CVehiclePool* pool = pNetGame->GetVehiclePool();
        if (pool)
            pool->m_bLicensePlatesReady = 1;
    }
}

// Native clock initialization, QPC delta and multimedia fallback; preserve ST0.
// 0x000c5b00
double __cdecl ClientGetFrameElapsed()
{
    static BOOL initialized = FALSE;
    static BOOL usePerformanceCounter = FALSE;
    static __int64 ticksPerSecond = 0;
    double result;
    if (!initialized)
    {
        LARGE_INTEGER frequency;
        initialized = TRUE;
        usePerformanceCounter = QueryPerformanceFrequency(&frequency);
        if (usePerformanceCounter)
            ticksPerSecond = frequency.QuadPart;
    }
    if (usePerformanceCounter)
    {
        LARGE_INTEGER counter;
        QueryPerformanceCounter(&counter);
        static __int64 previous = counter.QuadPart;
        __int64 elapsed = counter.QuadPart - previous;
        previous = counter.QuadPart;
        result = (double)elapsed / (double)ticksPerSecond;
    }
    else
    {
        double seconds = timeGetTime() * 0.001;
        static double previousSeconds = seconds;
        // long double keeps the value in the register
        long double elapsed = seconds - previousSeconds;
        previousSeconds = seconds;
        result = elapsed;
    }
    return result;
}

// 0x000c5c10
DWORD __stdcall GameIntegrityMismatch(DWORD code, DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f)
{
    if (pNetGame && pGame)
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
// 0x000c5e70
void DoInitStuff()
{
    if (!bGameInited)
    {
        ClientInitializePaths();
        sprintf(g_clientConfigFilename, "%s\\sa-mp.cfg", g_clientDataDirectory);
        sprintf(g_clientChatFilename, "%s\\chatlog.txt", g_clientDataDirectory);
        g_pConfig = new CConfig(g_clientConfigFilename);
        timeBeginPeriod(1);
        GameMarkStartupStage();
        SubclassGameWindow();
        g_clientSavedGameDevice = GameGetCurrentD3DDevice();
        pD3DDevice = pGame->GetD3DDevice();
        *(IDirect3DDevice9**)0xc97c28 = new IDirect3DDevice9Hook;
        pD3DDevice->ShowCursor(FALSE);
        pDefaultFont = new CFontRender(pD3DDevice);
        pChatWindow = new CChatWindow(pD3DDevice, pDefaultFont, g_clientChatFilename);
        pCmdWindow = new CCmdWindow(pD3DDevice);
        g_fontOriginalText = (char*)calloc(1, 100001);
        g_fontStrippedText = (char*)calloc(1, 100001);
        if (g_pConfig->GetIntValue("timestamp"))
        {
            CChatWindow* chat = pChatWindow;
            chat->m_bTimestamps = true;
            chat->m_bRedraw = TRUE;
        }
        if (g_pConfig->GetIntValue("pagesize"))
            pChatWindow->SetPageSize(g_pConfig->GetIntValue("pagesize"));
        ClientInitializeDialogResources();
        if (tSettings.bPlayOnline)
        {
            pDeathWindow = new CDeathWindow(pD3DDevice);
            pSpawnScreen = new CSpawnScreen(pD3DDevice);
            pNewPlayerTags = new CNewPlayerTags(pD3DDevice);
            pScoreBoard = new CScoreBoard(pD3DDevice);
            g_renderDialog = new CDialog(pD3DDevice);
            g_renderPanel = new CRenderPanel(pD3DDevice);
            g_renderDownloadWindow = new CDownloadWindow(pD3DDevice);
            pNetStats = new CNetStats(pD3DDevice);
            pSvrNetStats = new CSvrNetStats(pD3DDevice);
            pHelpDialog = new CHelpDialog(pD3DDevice);
            g_renderChatBubble = new CChatBubble;
        }
        pLabel = new CLabel(pD3DDevice);
        g_deviceObjectEdit = new CObjectEdit(pD3DDevice);
        g_renderObjectSelection = new CObjectSelection;
        g_renderTextDrawSelection = new CTextDrawSelection;
        g_devicePlateManager = new CLicensePlate(pD3DDevice);
        g_deviceMaterialText = new CObjectMaterialText(pD3DDevice);
        g_modelPreview = new CModelPreview;
        SetupGameUI();
        SetupCommands();
        HookRwRenderStateSet();
        pGame->SetMaxStats();
        pGame->ToggleThePassingOfTime(0);
        if (tSettings.bDebug)
        {
            CCamera* camera = pGame->m_pGameCamera;
            camera->Detach();
            camera->Restore();
            pGame->DisplayHud(TRUE);
            pGame->EnableClock(false);
            if (strlen(tSettings.szDebugScript))
                DebugScript::Initialize(tSettings.szDebugScript);
        }
        int limit = g_pConfig->GetIntValue("fpslimit");
        if (!limit)
        {
            g_pConfig->WriteIntValue("fpslimit", 48, FALSE);
            limit = 48;
        }
        if (limit >= 20 && limit <= 90)
            pGame->SetFrameLimiter(limit);
        if (!g_pConfig->DoesExist("multicore"))
            g_pConfig->WriteIntValue("multicore", 1, FALSE);
        if (!g_pConfig->GetIntValue("multicore"))
            SetProcessAffinityMask(GetCurrentProcess(), 1);
        g_renderAudioStream = new CAudioStream;
        g_renderAudioStream->Reset();
        pGame->m_bHeadMove = g_pConfig->GetIntValue("disableheadmove") == 0;
        bGameInited = 1;
    }
    else if (!bNetworkInited && tSettings.bPlayOnline)
    {
        pNetGame = new CNetGame(tSettings.szConnectHost, atoi(tSettings.szConnectPort), tSettings.szNickName, tSettings.szConnectPass);
        bNetworkInited = 1;
    }
}

// 0x000c5c90
void Settings::Initialize()
{
    const char* line = GetCommandLineA();
    memset(&tSettings, 0, sizeof(tSettings));
    while (*line)
    {
        if (*line == '-' || *line == '/')
        {
            ++line;
            switch (*line)
            {
                case 'd':
                    tSettings.bDebug = TRUE;
                    tSettings.bPlayOnline = FALSE;
                    break;
                case 'c':
                    tSettings.bPlayOnline = TRUE;
                    tSettings.bDebug = FALSE;
                    break;
                case 'z':
                    GetFromCommandLine(++line, tSettings.szConnectPass);
                    break;
                case 'h':
                    GetFromCommandLine(++line, tSettings.szConnectHost);
                    break;
                case 'p':
                    GetFromCommandLine(++line, tSettings.szConnectPort);
                    break;
                case 'n':
                    GetFromCommandLine(++line, tSettings.szNickName);
                    break;
                case 'l':
                    GetFromQuotes(++line, tSettings.szDebugScript);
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

// 0x000c6630
void TheGraphicsLoop()
{
    DoInitStuff();
    BOOL fog = TRUE;
    if (gDisableAllFog)
        fog = FALSE;
    if (pD3DDevice)
    {
        pD3DDevice->SetRenderState(D3DRS_FOGENABLE, fog);
        pD3DDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
        pD3DDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    }
    if (pNetGame)
        pNetGame->Process();
    if (g_renderAudioStream)
        g_renderAudioStream->ControlGameRadio();
    if (pGame)
        pGame->m_pAudio->Process();
}

// 0x000c6780
BOOL WINAPI ClientDllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        hInstance = module;
        Settings::Initialize();
        if (tSettings.bDebug || tSettings.bPlayOnline)
        {
            SetUnhandledExceptionFilter(exc_handler);
            dwGameLoop = (DWORD)TheGameLoop;
            char archivePath[MAX_PATH];
            GetModuleFileNameA(hInstance, archivePath, MAX_PATH);
            int end = strlen(archivePath);
            while (archivePath[end] != '\\')
                --end;
            memcpy(archivePath + end + 1, "samp.saa", 9);
            // Native computes archivePath but opens the relative name below.
            pFileSystem = new CArchiveFS;
            if (!pFileSystem->Load("samp.saa"))
            {
                // clang-format off
                __asm { int 3 }
                // clang-format on
            }
            AddFontResourceA("gtaweap3.ttf");
            AddFontResourceA("sampaux3.ttf");
            InstallFileSystemHooks();
            ArchiveInstallCursorHook();
            pGame = new CGame;
            _beginthread(LaunchMonitor, 0, 0);
        }
    }
    else if (reason == DLL_PROCESS_DETACH && (tSettings.bDebug || tSettings.bPlayOnline))
    {
        UninstallFileSystemHooks();
    }
    return TRUE;
}

// 0x000c6930
extern "C" BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    return ClientDllMain(module, reason, reserved);
}
