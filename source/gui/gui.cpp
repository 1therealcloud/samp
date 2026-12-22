#include "gui/gui.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/playerped.h"
#include "game/scripting.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "main.h"
#include "net/localplayer.h"
#include "net/vehiclepool.h"

#include <DXUT.h>
#include <DXUTgui.h>
#include <GetTime.h>

#include <string.h>

#include <static_assert.h>

// 0x002acab0
CDXUTDialogResourceManager* g_deviceDialogResources = 0;
// 0x002acab4
CDXUTDialog* g_renderFirstDialog = 0;
// 0x002acab8
CDXUTDialog* g_guiScoreboardDialog = 0;
// 0x002acabc
CDXUTDialog* g_renderSecondDialog = 0;
// 0x002acac0
CDXUTDialog* g_guiServerDialog = 0;
// 0x002acac4
CDXUTDialog* g_guiPanelDialog = 0;
// 0x002acac8
CDXUTDialog* g_guiDownloadDialog = 0;
// 0x002acacc
IDirect3DSurface9* g_deviceCursorSurface = 0;

extern CObjectMaterialText* g_deviceMaterialText;
extern CSpawnScreen* g_deviceSpawnScreen;
extern CAudioStream* g_renderAudioStream;
extern BYTE* g_deviceDeathWindow;
extern BYTE* g_deviceObjectEdit;
extern CLabel* g_deviceLabel;
extern CScoreboard* g_deviceScoreboard;
extern CPlayerTags* g_devicePlayerTags;
STATIC_ASSERT(sizeof(CDXUTDialog) == 0x1ea);
extern BYTE g_renderMenuWasVisible;
extern IUnknown* g_gameLastReleasedResource;
extern DWORD g_gameDebugStage;
extern HWND g_gameInputCooperativeWindow;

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

// Constructor-only opaque storage is intentional: the full UI interfaces remain open.
STATIC_ASSERT(sizeof(CDeathWindow) == 0x157);
STATIC_ASSERT(sizeof(CScoreboard) == 0x44);
STATIC_ASSERT(sizeof(CDialog) == 0x29d);
STATIC_ASSERT(sizeof(CRenderPanel) == 0x28);
STATIC_ASSERT(sizeof(CDownloadWindow) == 0x260);
STATIC_ASSERT(sizeof(CNetStats) == 0x18);
STATIC_ASSERT(sizeof(CSrvNetStats) == 0x18);
STATIC_ASSERT(sizeof(CHelpDialog) == 0x4);
STATIC_ASSERT(sizeof(CChatBubble) == 0x44a20);

// Allocation extent and packed manager layout observed in the original constructor.
STATIC_ASSERT(sizeof(CDXUTDialogResourceManager) == 36);
// 0x001554a0
char g_guiDefaultFontFace[] = "Arial";

// 0x000c6a30
const char* FontGetFace()
{
    if (g_pConfig && g_pConfig->GetStringValue("fontface"))
        return g_pConfig->GetStringValue("fontface");
    return g_guiDefaultFontFace;
}

// 0x000c6a60
void ClientInitializeDialogResources()
{
    g_deviceDialogResources = new CDXUTDialogResourceManager;
    g_deviceDialogResources->OnCreateDevice(g_gameD3DDevice);
    g_deviceDialogResources->OnResetDevice();
}

// 0x000c6ce0
void ClientInitializeGui()
{
    if (g_guiScoreboardDialog)
    {
        delete g_guiScoreboardDialog;
        g_guiScoreboardDialog = 0;
    }
    if (g_renderFirstDialog)
    {
        delete g_renderFirstDialog;
        g_renderFirstDialog = 0;
    }
    if (g_deviceCursorSurface)
    {
        g_deviceCursorSurface->Release();
        g_deviceCursorSurface = 0;
    }
    if (g_renderSecondDialog)
    {
        delete g_renderSecondDialog;
        g_renderSecondDialog = 0;
    }
    if (g_guiServerDialog)
    {
        delete g_guiServerDialog;
        g_guiServerDialog = 0;
    }
    if (g_guiPanelDialog)
    {
        delete g_guiPanelDialog;
        g_guiPanelDialog = 0;
    }
    if (g_guiDownloadDialog)
    {
        delete g_guiDownloadDialog;
        g_guiDownloadDialog = 0;
    }
    g_guiScoreboardDialog = new CDXUTDialog;
    g_guiScoreboardDialog->Init(g_deviceDialogResources);
    g_guiScoreboardDialog->SetCallback(ClientGuiScoreboardEvent, 0);
    g_guiScoreboardDialog->SetSize(640, 480);
    g_guiScoreboardDialog->SetLocation(0, 0);
    g_guiScoreboardDialog->SetBackgroundColors(0x960a0a0a);
    g_guiScoreboardDialog->EnableMouseInput(true);
    g_guiScoreboardDialog->EnableKeyboardInput(true);
    g_guiScoreboardDialog->SetVisible(false);
    if (g_deviceScoreboard)
        g_deviceScoreboard->ResetDialogControls(g_guiScoreboardDialog);
    g_renderFirstDialog = new CDXUTDialog;
    g_renderFirstDialog->Init(g_deviceDialogResources);
    g_renderFirstDialog->SetCallback(ClientGuiInputEvent, 0);
    g_renderFirstDialog->SetLocation(0, 0);
    g_renderFirstDialog->SetSize(*(int*)0xc17044, *(int*)0xc17048);
    g_renderFirstDialog->EnableMouseInput(true);
    g_renderFirstDialog->EnableKeyboardInput(true);
    g_renderSecondDialog = new CDXUTDialog;
    g_renderSecondDialog->Init(g_deviceDialogResources);
    g_renderSecondDialog->SetCallback(ClientGuiSpawnEvent, 0);
    g_renderSecondDialog->SetLocation(0, 0);
    g_renderSecondDialog->SetSize(310, 40);
    g_renderSecondDialog->SetBackgroundColors(0x960a0a0a);
    g_renderSecondDialog->EnableMouseInput(true);
    g_renderSecondDialog->EnableKeyboardInput(false);
    g_renderSecondDialog->SetVisible(false);
    g_renderSecondDialog->AddButton(6, "<<", 10, 5, 90, 30, 0, false, 0);
    g_renderSecondDialog->AddButton(5, ">>", 110, 5, 90, 30, 0, false, 0);
    g_renderSecondDialog->AddButton(4, "Spawn", 210, 5, 90, 30, 0, false, 0);
    if (g_pChat)
        g_pChat->ResetDialogControls(g_renderFirstDialog);
    if (g_pInput)
        g_pInput->ResetDialogControls(g_renderFirstDialog);
    g_guiServerDialog = new CDXUTDialog;
    g_guiServerDialog->Init(g_deviceDialogResources);
    g_guiServerDialog->SetCallback(ClientGuiDialogEvent, 0);
    g_guiServerDialog->SetLocation(0, 0);
    g_guiServerDialog->SetSize(600, 300);
    g_guiServerDialog->EnableMouseInput(true);
    g_guiServerDialog->EnableKeyboardInput(true);
    g_guiServerDialog->SetBackgroundColors(0xdc050505);
    g_guiServerDialog->SetVisible(false);
    if (g_renderDialog)
        g_renderDialog->ResetDialogControls(g_guiServerDialog);
    g_guiPanelDialog = new CDXUTDialog;
    g_guiPanelDialog->Init(g_deviceDialogResources);
    g_guiPanelDialog->SetCallback(ClientGuiPanelEvent, 0);
    g_guiPanelDialog->SetLocation(0, 0);
    g_guiPanelDialog->SetSize(500, 160);
    g_guiPanelDialog->EnableMouseInput(true);
    g_guiPanelDialog->EnableKeyboardInput(true);
    g_guiPanelDialog->SetBackgroundColors(0xdc050505);
    g_guiPanelDialog->SetVisible(false);
    if (g_renderPanel)
        g_renderPanel->ResetDialogControls(g_guiPanelDialog);
    g_guiDownloadDialog = new CDXUTDialog;
    g_guiDownloadDialog->Init(g_deviceDialogResources);
    g_guiDownloadDialog->SetCallback(ClientGuiDownloadEvent, 0);
    g_guiDownloadDialog->SetLocation(0, 0);
    g_guiDownloadDialog->SetSize(500, 160);
    g_guiDownloadDialog->EnableMouseInput(true);
    g_guiDownloadDialog->EnableKeyboardInput(false);
    g_guiDownloadDialog->SetBackgroundColors(0xdc050505);
    g_guiDownloadDialog->SetVisible(false);
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->ResetDialogControls(g_guiDownloadDialog);
    if (!g_deviceCursorSurface)
    {
        g_gameD3DDevice->CreateOffscreenPlainSurface(32, 32, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &g_deviceCursorSurface, 0);
        D3DXLoadSurfaceFromFileA(g_deviceCursorSurface, 0, 0, "mouse.png", 0, D3DX_FILTER_NONE, 0, 0);
        if (g_deviceCursorSurface)
            g_gameD3DDevice->SetCursorProperties(0, 0, g_deviceCursorSurface);
    }
}

// 0x000c6af0
void ClientRefreshGuiFonts()
{
    if (g_guiScoreboardDialog)
        g_guiScoreboardDialog->InitFont();
    if (g_renderFirstDialog)
        g_renderFirstDialog->InitFont();
    if (g_renderSecondDialog)
        g_renderSecondDialog->InitFont();
    if (g_guiServerDialog)
        g_guiServerDialog->InitFont();
    if (g_guiPanelDialog)
        g_guiPanelDialog->InitFont();
    if (g_guiDownloadDialog)
        g_guiDownloadDialog->InitFont();
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->ResetFonts();
}

// 0x000c6b60
void CALLBACK ClientGuiDialogEvent(UINT event, int id, CDXUTControl* control, void* context)
{
    switch (id)
    {
        case 19:
            if (event == 0x601)
            {
                if (g_renderDialog && !g_pInput->IsActive())
                    g_renderDialog->Close(1);
                return;
            }
            break;
        case 20:
            if (event == 0x101)
            {
                if (g_renderDialog)
                    g_renderDialog->Close(1);
                return;
            }
            break;
        case 21:
            if (event == 0x101)
            {
                if (g_renderDialog)
                    g_renderDialog->Close(0);
                return;
            }
            break;
    }
    if (event == 0x701 && g_renderDialog)
        g_renderDialog->Close(1);
}

// 0x000c6bf0
void CALLBACK ClientGuiInputEvent(UINT event, int id, CDXUTControl* control, void* context)
{
    switch (id)
    {
        case 1:
            if (event == 0x601 && g_pInput && !g_pInput->IsActive())
                g_pInput->ProcessInput();
            break;
    }
}

// 0x000c6c30
void CALLBACK ClientGuiScoreboardEvent(UINT event, int id, CDXUTControl* control, void* context)
{
    if (g_guiScoreboardDialog && event == 0x701 && g_deviceScoreboard)
        g_deviceScoreboard->SendNotification();
}

// 0x000c6c60
void CALLBACK ClientGuiSpawnEvent(UINT event, int id, CDXUTControl* control, void* context)
{
    // Native resolves these pointers even for events that do not dispatch a command.
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    BYTE* players = *(BYTE**)(pools + 8);
    CLocalPlayer* local = *(CLocalPlayer**)(players + 0x1e);
    switch (id)
    {
        case 4:
            if (event == 0x101)
                local->RequestSpawn();
            break;
        case 5:
            if (event == 0x101)
                local->NextClass();
            break;
        case 6:
            if (event == 0x101)
                local->PrevClass();
            break;
    }
}

// Both empty callbacks are confirmed native RET 16 bodies.
// 0x000c6cc0
void CALLBACK ClientGuiPanelEvent(UINT event, int id, CDXUTControl* control, void* context) {}

// 0x000c6cd0
void CALLBACK ClientGuiDownloadEvent(UINT event, int id, CDXUTControl* control, void* context) {}
