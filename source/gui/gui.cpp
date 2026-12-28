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
CDXUTDialogResourceManager* pDialogResourceManager = 0;
// 0x002acab4
CDXUTDialog* pGameUI = 0;
// 0x002acab8
CDXUTDialog* pScoreBoardUI = 0;
// 0x002acabc
CDXUTDialog* pDialogUI = 0;
// 0x002acac0
CDXUTDialog* pServerUI = 0;
// 0x002acac4
CDXUTDialog* pPanelUI = 0;
// 0x002acac8
CDXUTDialog* pDownloadUI = 0;
// 0x002acacc
IDirect3DSurface9* pCursorSurface = 0;

extern CObjectMaterialText* pObjectMaterialText;
extern CSpawnScreen* pSpawnScreen;
extern CAudioStream* pAudioStream;
extern CDeathWindow* pDeathWindow;
extern CObjectEdit* pObjectEdit;
extern CLabel* pLabel;
extern CScoreBoard* pScoreBoard;
extern CNewPlayerTags* pNewPlayerTags;
STATIC_ASSERT(sizeof(CDXUTDialog) == 0x1ea);
extern BYTE byteMenuWasVisible;
extern IUnknown* pLastReleasedResource;
extern DWORD iGameDebugType;
extern HWND hWndInputCooperativeWindow;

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
    return height + pConfig->GetIntValue("fontsize") * 2;
}

// 0x000c69a0
int FontGetDeathWindowHeight()
{
    int base = 14;
    if ((*(int*)0x00c17044) < 1024)
        base = 12;
    int adjusted = (int)((DWORD)base + (DWORD)pConfig->GetIntValue("fontsize") * 2);
    return adjusted < base ? base : adjusted;
}

// 0x000c69e0
int FontGetDialogHeight()
{
    return pConfig->GetIntValue("fontsize") * 2 + 20;
}

// 0x000c6a00
int FontGetWeight()
{
    int weight = pConfig->GetIntValue("fontweight");
    if (weight == 0)
        return 700;
    return weight == 1 ? 400 : 700;
}

STATIC_ASSERT(sizeof(CDeathWindow) == 0x157);
STATIC_ASSERT(sizeof(CScoreBoard) == 0x44);
STATIC_ASSERT(sizeof(CDialog) == 0x29d);
STATIC_ASSERT(sizeof(CRenderPanel) == 0x28);
STATIC_ASSERT(sizeof(CDownloadWindow) == 0x260);
STATIC_ASSERT(sizeof(CNetStats) == 0x18);
STATIC_ASSERT(sizeof(CSvrNetStats) == 0x18);
STATIC_ASSERT(sizeof(CHelpDialog) == 0x4);
STATIC_ASSERT(sizeof(CChatBubble) == 0x44a20);

STATIC_ASSERT(sizeof(CDXUTDialogResourceManager) == 36);
// 0x001554a0
char szDefaultFontFace[] = "Arial";

// 0x000c6a30
const char* FontGetFace()
{
    if (pConfig && pConfig->GetStringValue("fontface"))
        return pConfig->GetStringValue("fontface");
    return szDefaultFontFace;
}

// 0x000c6a60
void ClientInitializeDialogResources()
{
    pDialogResourceManager = new CDXUTDialogResourceManager;
    pDialogResourceManager->OnCreateDevice(pD3DDevice);
    pDialogResourceManager->OnResetDevice();
}

// 0x000c6ce0
void SetupGameUI()
{
    if (pScoreBoardUI)
    {
        delete pScoreBoardUI;
        pScoreBoardUI = 0;
    }
    if (pGameUI)
    {
        delete pGameUI;
        pGameUI = 0;
    }
    if (pCursorSurface)
    {
        pCursorSurface->Release();
        pCursorSurface = 0;
    }
    if (pDialogUI)
    {
        delete pDialogUI;
        pDialogUI = 0;
    }
    if (pServerUI)
    {
        delete pServerUI;
        pServerUI = 0;
    }
    if (pPanelUI)
    {
        delete pPanelUI;
        pPanelUI = 0;
    }
    if (pDownloadUI)
    {
        delete pDownloadUI;
        pDownloadUI = 0;
    }
    pScoreBoardUI = new CDXUTDialog;
    pScoreBoardUI->Init(pDialogResourceManager);
    pScoreBoardUI->SetCallback(ClientGuiScoreboardEvent, 0);
    pScoreBoardUI->SetSize(640, 480);
    pScoreBoardUI->SetLocation(0, 0);
    pScoreBoardUI->SetBackgroundColors(0x960a0a0a);
    pScoreBoardUI->EnableMouseInput(true);
    pScoreBoardUI->EnableKeyboardInput(true);
    pScoreBoardUI->SetVisible(false);
    if (pScoreBoard)
        pScoreBoard->ResetDialogControls(pScoreBoardUI);
    pGameUI = new CDXUTDialog;
    pGameUI->Init(pDialogResourceManager);
    pGameUI->SetCallback(ClientGuiInputEvent, 0);
    pGameUI->SetLocation(0, 0);
    pGameUI->SetSize(*(int*)0xc17044, *(int*)0xc17048);
    pGameUI->EnableMouseInput(true);
    pGameUI->EnableKeyboardInput(true);
    pDialogUI = new CDXUTDialog;
    pDialogUI->Init(pDialogResourceManager);
    pDialogUI->SetCallback(ClientGuiSpawnEvent, 0);
    pDialogUI->SetLocation(0, 0);
    pDialogUI->SetSize(310, 40);
    pDialogUI->SetBackgroundColors(0x960a0a0a);
    pDialogUI->EnableMouseInput(true);
    pDialogUI->EnableKeyboardInput(false);
    pDialogUI->SetVisible(false);
    pDialogUI->AddButton(6, "<<", 10, 5, 90, 30, 0, false, 0);
    pDialogUI->AddButton(5, ">>", 110, 5, 90, 30, 0, false, 0);
    pDialogUI->AddButton(4, "Spawn", 210, 5, 90, 30, 0, false, 0);
    if (pChatWindow)
        pChatWindow->ResetDialogControls(pGameUI);
    if (pCmdWindow)
        pCmdWindow->ResetDialogControls(pGameUI);
    pServerUI = new CDXUTDialog;
    pServerUI->Init(pDialogResourceManager);
    pServerUI->SetCallback(OnGUIEvent, 0);
    pServerUI->SetLocation(0, 0);
    pServerUI->SetSize(600, 300);
    pServerUI->EnableMouseInput(true);
    pServerUI->EnableKeyboardInput(true);
    pServerUI->SetBackgroundColors(0xdc050505);
    pServerUI->SetVisible(false);
    if (pDialog)
        pDialog->ResetDialogControls(pServerUI);
    pPanelUI = new CDXUTDialog;
    pPanelUI->Init(pDialogResourceManager);
    pPanelUI->SetCallback(ClientGuiPanelEvent, 0);
    pPanelUI->SetLocation(0, 0);
    pPanelUI->SetSize(500, 160);
    pPanelUI->EnableMouseInput(true);
    pPanelUI->EnableKeyboardInput(true);
    pPanelUI->SetBackgroundColors(0xdc050505);
    pPanelUI->SetVisible(false);
    if (pRenderPanel)
        pRenderPanel->ResetDialogControls(pPanelUI);
    pDownloadUI = new CDXUTDialog;
    pDownloadUI->Init(pDialogResourceManager);
    pDownloadUI->SetCallback(ClientGuiDownloadEvent, 0);
    pDownloadUI->SetLocation(0, 0);
    pDownloadUI->SetSize(500, 160);
    pDownloadUI->EnableMouseInput(true);
    pDownloadUI->EnableKeyboardInput(false);
    pDownloadUI->SetBackgroundColors(0xdc050505);
    pDownloadUI->SetVisible(false);
    if (pDownloadWindow)
        pDownloadWindow->ResetDialogControls(pDownloadUI);
    if (!pCursorSurface)
    {
        pD3DDevice->CreateOffscreenPlainSurface(32, 32, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &pCursorSurface, 0);
        D3DXLoadSurfaceFromFileA(pCursorSurface, 0, 0, "mouse.png", 0, D3DX_FILTER_NONE, 0, 0);
        if (pCursorSurface)
            pD3DDevice->SetCursorProperties(0, 0, pCursorSurface);
    }
}

// 0x000c6af0
void ClientRefreshGuiFonts()
{
    if (pScoreBoardUI)
        pScoreBoardUI->InitFont();
    if (pGameUI)
        pGameUI->InitFont();
    if (pDialogUI)
        pDialogUI->InitFont();
    if (pServerUI)
        pServerUI->InitFont();
    if (pPanelUI)
        pPanelUI->InitFont();
    if (pDownloadUI)
        pDownloadUI->InitFont();
    if (pDownloadWindow)
        pDownloadWindow->ResetFonts();
}

// 0x000c6b60
void CALLBACK OnGUIEvent(UINT event, int id, CDXUTControl* control, void* context)
{
    switch (id)
    {
        case 19:
            if (event == 0x601)
            {
                if (pDialog && !pCmdWindow->IsActive())
                    pDialog->Close(1);
                return;
            }
            break;
        case 20:
            if (event == 0x101)
            {
                if (pDialog)
                    pDialog->Close(1);
                return;
            }
            break;
        case 21:
            if (event == 0x101)
            {
                if (pDialog)
                    pDialog->Close(0);
                return;
            }
            break;
    }
    if (event == 0x701 && pDialog)
        pDialog->Close(1);
}

// 0x000c6bf0
void CALLBACK ClientGuiInputEvent(UINT event, int id, CDXUTControl* control, void* context)
{
    switch (id)
    {
        case 1:
            if (event == 0x601 && pCmdWindow && !pCmdWindow->IsActive())
                pCmdWindow->ProcessInput();
            break;
    }
}

// 0x000c6c30
void CALLBACK ClientGuiScoreboardEvent(UINT event, int id, CDXUTControl* control, void* context)
{
    if (pScoreBoardUI && event == 0x701 && pScoreBoard)
        pScoreBoard->SendNotification();
}

// 0x000c6c60
void CALLBACK ClientGuiSpawnEvent(UINT event, int id, CDXUTControl* control, void* context)
{
    CNetGamePools* pools = pNetGame->m_pPools;
    CPlayerPool* players = pools->m_pPlayerPool;
    CLocalPlayer* local = players->m_pLocalPlayer;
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

// 0x000c6cc0
void CALLBACK ClientGuiPanelEvent(UINT event, int id, CDXUTControl* control, void* context) {}

// 0x000c6cd0
void CALLBACK ClientGuiDownloadEvent(UINT event, int id, CDXUTControl* control, void* context) {}
