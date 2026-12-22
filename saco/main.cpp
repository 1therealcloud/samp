//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: main.cpp,v 1.60 2006/05/21 11:20:49 kyeman Exp $
//
//----------------------------------------------------------

#include "main.h"
#include "game/util.h"
#include "anticheat.h"
#include <aclapi.h>

extern CGame			*pGame;

GAME_SETTINGS			tSettings;
int						iGtaVersion=0;

CChatWindow				*pChatWindow=0;
CCmdWindow				*pCmdWindow=0;
CDeathWindow			*pDeathWindow=0;
CNetGame				*pNetGame=0;

BOOL					bGameInited=FALSE;
BOOL					bNetworkInited=FALSE;
BOOL					bWindowedMode=FALSE;
BOOL					bQuitGame=FALSE;
DWORD					dwStartQuitTick=0;

IDirect3D9				*pD3D;
IDirect3DDevice9		*pD3DDevice	= NULL;

HANDLE					hInstance=0;

CScoreBoard				*pScoreBoard;
CLabel					*pLabel;
CNetStats				*pNetStats;
CHelpDialog				*pHelpDialog;
CNewPlayerTags			*pNewPlayerTags;
CFileSystem				*pFileSystem;
CAntiCheat				*pAntiCheat;

bool					bShowDebugLabels = false;

CGame					*pGame=0;
DWORD					dwGameLoop=0;
DWORD					dwGraphicsLoop=0;

// forwards

BOOL SubclassGameWindow();
void SetupCommands();
void TheGameLoop();
void TheGraphicsLoop();
void GameDebugDrawDebugScreens();
LONG WINAPI exc_handler(_EXCEPTION_POINTERS* exc_inf);
void d3d9DestroyDeviceObjects();
void d3d9RestoreDeviceObjects();

// backwards
//----------------------------------------------------

extern void InstallGameAndGraphicsLoopHooks();

// polls the game until it's able to run.
void LaunchMonitor(PVOID v)
{
	pGame = new CGame();
	pGame->InitGame();

	while(1) {
		if(*(PDWORD)ADDR_ENTRY == 7) {
			pGame->StartGame();
            break;
		}
		else {
			Sleep(5);
		}
	}

	ExitThread(0);
}

//----------------------------------------------------

#define ARCHIVE_FILE	"samp.saa"

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
	if(DLL_PROCESS_ATTACH==fdwReason)
	{
		hInstance = hinstDLL;
		InitSettings();

		if(tSettings.bDebug || tSettings.bPlayOnline)
		{
			SetProcessAffinityMask(GetCurrentProcess(),1);

			SetUnhandledExceptionFilter(exc_handler);
			dwGameLoop = (DWORD)TheGameLoop;
			dwGraphicsLoop = (DWORD)TheGraphicsLoop;

			pFileSystem = new CFileSystem();
			if(!pFileSystem->Load(ARCHIVE_FILE)) return FALSE;

			InstallFileSystemHooks();

			if(!tSettings.bDebug) {
				pAntiCheat = new CAntiCheat();
				pAntiCheat->Enable();
			}

			// Deny everyone access to our process
			ACL acl;
			InitializeAcl(&acl,sizeof(ACL),ACL_REVISION);
			SetSecurityInfo(GetCurrentProcess(),SE_KERNEL_OBJECT,
				DACL_SECURITY_INFORMATION,NULL,NULL,&acl,NULL);

			_beginthread(LaunchMonitor,0,NULL);	
		}
	}
	else if(DLL_PROCESS_DETACH==fdwReason)
	{
		SAFE_DELETE(pAntiCheat);
		UninstallFileSystemHooks();
	}

	return TRUE;
}

//----------------------------------------------------

void DoInitStuff()
{
	// GAME INIT
	if(!bGameInited)
	{	
		SubclassGameWindow();

		// Grab the real IDirect3D9 * from the game.
		pD3D = (IDirect3D9 *)pGame->GetD3D();

		// Grab the real IDirect3DDevice9 * from the game.
		pD3DDevice = (IDirect3DDevice9 *)pGame->GetD3DDevice();

		*(IDirect3DDevice9Hook**)ADDR_ID3D9DEVICE = new IDirect3DDevice9Hook();

		// Create instances of the chat and input classes.
		pChatWindow = new CChatWindow(pD3DDevice);
		pCmdWindow = new CCmdWindow(pD3DDevice);
		pDeathWindow = new CDeathWindow(pD3DDevice);
		pNewPlayerTags = new CNewPlayerTags(pD3DDevice);
		pScoreBoard = new CScoreBoard(pD3DDevice, FALSE);
		pNetStats = new CNetStats(pD3DDevice);
		pHelpDialog = new CHelpDialog(pD3DDevice);
		pLabel = new CLabel(pD3DDevice, "Verdana", false);

		// Setting up the commands.
		SetupCommands();

		if(tSettings.bDebug) {
			CCamera *pGameCamera = pGame->GetCamera();
			pGameCamera->Restore();
			pGameCamera->SetBehindPlayer();
			pGame->DisplayHud(TRUE);
		}

		bGameInited = TRUE;
		return;		
	}

	// NET GAME INIT
	if(!bNetworkInited && tSettings.bPlayOnline) {

		pNetGame = new CNetGame(tSettings.szConnectHost,atoi(tSettings.szConnectPort),
				tSettings.szNickName,tSettings.szConnectPass);

		bNetworkInited = TRUE;
		return;
	}
}

//----------------------------------------------------

void TheGraphicsLoop()
{	
	DoInitStuff();
	
	// Process the netgame if it's active.
	if(pNetGame) pNetGame->Process();

	if(bQuitGame) {
		if((GetTickCount() - dwStartQuitTick) > 1000) {
			RakNetworkFactory::DestroyRakClientInterface(pNetGame->GetRakClient());
			ExitProcess(0);
		}
		return;
	}

	pGame->ProcessInputDisabling();
}

//----------------------------------------------------

void TheGameLoop()
{	

}

//----------------------------------------------------

void QuitGame()
{
	if(pNetGame && pNetGame->GetGameState() == GAMESTATE_CONNECTED) {
		pNetGame->GetRakClient()->Disconnect(500);
	}	
	bQuitGame = TRUE;
	dwStartQuitTick = GetTickCount();
}

//----------------------------------------------------

void InitSettings()
{
	PCHAR szCmdLine = GetCommandLineA();

	OutputDebugString(szCmdLine);

	memset(&tSettings,0,sizeof(GAME_SETTINGS));

	while(*szCmdLine) {

		if(*szCmdLine == '-' || *szCmdLine == '/') {
			szCmdLine++;
			switch(*szCmdLine) {
				case 'd':
					tSettings.bDebug = TRUE;
					tSettings.bPlayOnline = FALSE;
					break;
				case 'c':
					tSettings.bPlayOnline = TRUE;
					tSettings.bDebug = FALSE;
					break;
				case 'z':
					szCmdLine++;
					SetStringFromCommandLine(szCmdLine,tSettings.szConnectPass);
					break;
				case 'w':
					bWindowedMode = TRUE;
					break;
				case 'h':
					szCmdLine++;
					SetStringFromCommandLine(szCmdLine,tSettings.szConnectHost);
					break;
				case 'p':
					szCmdLine++;
					SetStringFromCommandLine(szCmdLine,tSettings.szConnectPort);
					break;
				case 'n':
					szCmdLine++;
					SetStringFromCommandLine(szCmdLine,tSettings.szNickName);
					break;
			}
		}

		szCmdLine++;
	}
}

//----------------------------------------------------

void SetStringFromCommandLine(char *szCmdLine, char *szString)
{
	while(*szCmdLine == ' ') szCmdLine++;
	while(*szCmdLine &&
		  *szCmdLine != ' ' &&
		  *szCmdLine != '-' &&
		  *szCmdLine != '/') 
	{
		*szString = *szCmdLine;
		szString++; szCmdLine++;
	}
	*szString = '\0';
}

//----------------------------------------------------

void d3d9DestroyDeviceObjects()
{
	if (pNewPlayerTags)
		pNewPlayerTags->DeleteDeviceObjects();

	if (pScoreBoard)
		pScoreBoard->DeleteDeviceObjects();

	if (pLabel)
		pLabel->DeleteDeviceObjects();

	if(pChatWindow && pChatWindow->m_pD3DFont) pChatWindow->m_pD3DFont->OnLostDevice();
	if(pChatWindow && pCmdWindow->m_pD3DFont) pCmdWindow->m_pD3DFont->OnLostDevice();

	if(pDeathWindow && pDeathWindow->m_pD3DFont) pDeathWindow->m_pD3DFont->OnLostDevice();
	if(pDeathWindow && pDeathWindow->m_pWeaponFont) pDeathWindow->m_pWeaponFont->OnLostDevice();
	if(pDeathWindow && pDeathWindow->m_pWeaponFontBack) pDeathWindow->m_pWeaponFontBack->OnLostDevice();
}

void d3d9RestoreDeviceObjects()
{
	if (pNewPlayerTags)
		pNewPlayerTags->RestoreDeviceObjects();

	if (pScoreBoard)
		pScoreBoard->RestoreDeviceObjects();

	if (pLabel)
		pLabel->RestoreDeviceObjects();

	if(pChatWindow && pChatWindow->m_pD3DFont) pChatWindow->m_pD3DFont->OnResetDevice();
	if(pChatWindow && pCmdWindow->m_pD3DFont) pCmdWindow->m_pD3DFont->OnResetDevice();

	if(pDeathWindow && pDeathWindow->m_pD3DFont) pDeathWindow->m_pD3DFont->OnResetDevice();
	if(pDeathWindow && pDeathWindow->m_pWeaponFont) pDeathWindow->m_pWeaponFont->OnResetDevice();
	if(pDeathWindow && pDeathWindow->m_pWeaponFontBack) pDeathWindow->m_pWeaponFontBack->OnResetDevice();
}

//----------------------------------------------------