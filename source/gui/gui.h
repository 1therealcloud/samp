#ifndef GUI_H
#define GUI_H

#include "audiostream.h"
#include "game/debug.h"
#include "gui/chatbubble.h"
#include "gui/deathwindow.h"
#include "gui/dialog.h"
#include "gui/downloadwindow.h"
#include "gui/helpdialog.h"
#include "gui/label.h"
#include "gui/netstats.h"
#include "gui/objectedit.h"
#include "gui/objectselection.h"
#include "gui/playertags.h"
#include "gui/renderpanel.h"
#include "gui/scoreboard.h"
#include "gui/spawnscreen.h"
#include "gui/svrnetstats.h"
#include "gui/textdrawselection.h"
#include "net/labelpool.h"
#include "net/netgame.h"
#include "net/objectpool.h"
#include "net/textdrawpool.h"
#include "render/fontrender.h"
#include "render/licenseplate.h"
#include "render/objectmaterialtext.h"

#include <d3dx9.h>

#include <unknwn.h>
#include <windows.h>
class CDXUTDialog;
class CDXUTControl;
// 0x002acab8
extern CDXUTDialog* pScoreBoardUI;
// 0x002acac0
extern CDXUTDialog* pServerUI;
// 0x002acac4
extern CDXUTDialog* pPanelUI;
// 0x002acac8
extern CDXUTDialog* pDownloadUI;
// 0x000c6af0
void ClientRefreshGuiFonts();
// 0x000c6ce0
void SetupGameUI();
// 0x000c6c30
void CALLBACK ClientGuiScoreboardEvent(UINT event, int id, CDXUTControl* control, void* context);
// 0x000c6bf0
void CALLBACK ClientGuiInputEvent(UINT event, int id, CDXUTControl* control, void* context);
// 0x000c6c60
void CALLBACK ClientGuiSpawnEvent(UINT event, int id, CDXUTControl* control, void* context);
// 0x000c6b60
void CALLBACK OnGUIEvent(UINT event, int id, CDXUTControl* control, void* context);
// 0x000c6cc0
void CALLBACK ClientGuiPanelEvent(UINT event, int id, CDXUTControl* control, void* context);
// 0x000c6cd0
void CALLBACK ClientGuiDownloadEvent(UINT event, int id, CDXUTControl* control, void* context);

class CDXUTDialogResourceManager;
// 0x002ac9d8
extern CNewPlayerTags* pNewPlayerTags;
// 0x0018e538
extern IUnknown* pLastReleasedResource;
// 0x0018e1d0
extern HWND hWndInputCooperativeWindow;
// 0x002aca20
extern CSpawnScreen* pSpawnScreen;
// 0x002ac9ec
extern CLabel* pLabel;
// 0x002aca34
extern CObjectMaterialText* pObjectMaterialText;
// 0x002aca18
extern CDeathWindow* pDeathWindow;
// 0x002ac9f0
extern CObjectEdit* pObjectEdit;
// 0x002ac9dc
extern CScoreBoard* pScoreBoard;
// 0x002acab0
extern CDXUTDialogResourceManager* pDialogResourceManager;
// 0x002acacc
extern IDirect3DSurface9* pCursorSurface;
// 0x0016be80
extern DWORD dwResetMarker;
// 0x000c5620
void d3d9DestroyDeviceObjects();
// 0x000c5880
void d3d9RestoreDeviceObjects();

class CDXUTDialog;
struct IDirect3DDevice9;
class CDXUTDialog;
// 0x002aca1c
extern CAudioStream* pAudioStream;
// 0x002aca08
extern CChatBubble* pChatBubble;
// 0x002ac9e0
extern CDialog* pDialog;
// 0x002ac9e4
extern CRenderPanel* pRenderPanel;
// 0x002ac9e8
extern CDownloadWindow* pDownloadWindow;
// 0x002ac9f4
extern CObjectSelection* pObjectSelection;
// 0x002ac9f8
extern CTextDrawSelection* pTextDrawSelection;
// 0x002ac9fc
extern CNetStats* pNetStats;
// 0x002aca00
extern CSvrNetStats* pSvrNetStats;
// 0x002aca04
extern CHelpDialog* pHelpDialog;
// 0x002acab4
extern CDXUTDialog* pGameUI;
// 0x002acabc
extern CDXUTDialog* pDialogUI;
// 0x0016be7c
extern DWORD bTakeScreenshot;
// 0x002aca48
extern BYTE bShowDebugLabels;
// 0x0017ebe0
extern BYTE byteMenuWasVisible;
// 0x0018e538
extern IUnknown* pLastReleasedResource;
// 0x0018dde8
extern DWORD iGameDebugType;
typedef float(__cdecl* GroundHeightFunction)(float x, float y);
// 0x00140bdc
extern GroundHeightFunction FindGroundZForCoord;
// 0x00073f10
void ClientProcessMenuTransition();
// 0x000a0280
void GameReleaseRenderResource();
// 0x0009e2d0
void GameDebugDrawDebugScreens();
// 0x00075040
void ClientCaptureScreenshot();
// 0x00073cb0
void RenderPlayerTags();
// 0x00074dc0
void ClientDrawLabels();

// 0x0018e1d0
extern HWND hWndInputCooperativeWindow;
// 0x000a02a0
void GameReacquireInputDevice();

// 0x000c6a60
void ClientInitializeDialogResources();

#endif // GUI_H
