//----------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: exceptions.cpp,v 1.11 2006/05/08 17:35:55 kyeman Exp $
//
//----------------------------------------------------

#include "main.h"
#include "resource.h"
#include "httpclient.h"
#include "runutil.h"

PCONTEXT pContextRecord;
extern	 HANDLE		hInstance;
extern   CGame		*pGame;
extern   CNetGame	*pNetGame;
extern   BOOL		bDisableGTAWndProc;
extern   DWORD		dwScmOpcodeDebug;
extern	 BYTE		*pbyteCurrentPlayer;//internal GTA FindPlayerPed() number

CHAR szStateInfo[16384];
CHAR szErrorString[16384];

//----------------------------------------------------

void DoCrashReportingStuff()
{
	CHttpClient pHttp;
	char szURL[256];
	char szBase64[16384];

	strcpy(szBase64,"data=");

	Util_Base64Encode(szErrorString,&szBase64[5]);
	
	sprintf(szURL,"team.sa-mp.com/crash.php?addr=0x%X&gta=sa",pContextRecord->Eip);
	pHttp.ProcessURL(HTTP_POST,szURL,szBase64,"www.sa-mp.com");

	return;
}

//----------------------------------------------------

void DumpNetworkStateInformation(PCHAR sz)
{
	CPlayerPool   *pPlayerPool = pNetGame->GetPlayerPool();
	CRemotePlayer *pThisPlayer;
	int x=0;

	char tmp[16384];

	sz[0] = '\0';

	sprintf(sz,"\r\n\r\n---- State Information(%u) ---\r\n\r\n",*pbyteCurrentPlayer);

	while(x!=MAX_PLAYERS) {
		if(pPlayerPool->GetSlotState(x)) {
			pThisPlayer = pPlayerPool->GetAt(x);
			sprintf(tmp,"Player%u(%u,%u)\r\n",x,pThisPlayer->GetState(),pThisPlayer->m_byteVehicleID);
			strcat(sz,tmp);
		}
		x++;
	}
}

//----------------------------------------------------

BOOL CALLBACK GuiDlgProcMain(HWND hDlg,UINT uMsg,WPARAM wParam,LPARAM lParam)
{	
	CHAR s[16384];
	DWORD *pdwStack;
	int x=0;
		
	SetCursor(0);
	ShowCursor(TRUE);

	switch(uMsg)
	{
		case WM_MOUSEMOVE:
			ShowCursor(TRUE);
			break;

		case WM_INITDIALOG:		

			sprintf(szErrorString,
				"Exception At Address: 0x%08X\r\n"
				"Last SCM Opcode: 0x%X\r\n\r\n"
				"Registers:\r\n"
				"EAX: 0x%08X\tEBX: 0x%08X\tECX: 0x%08X\tEDX: 0x%08X\r\n"
				"ESI: 0x%08X\tEDI: 0x%08X\tEBP: 0x%08X\tESP: 0x%08X\r\n"
				"EFLAGS: 0x%08X\r\n\r\nStack:\r\n",
				pContextRecord->Eip,
				dwScmOpcodeDebug,
				pContextRecord->Eax,
				pContextRecord->Ebx,
				pContextRecord->Ecx,
				pContextRecord->Edx,
				pContextRecord->Esi,
				pContextRecord->Edi,
				pContextRecord->Ebp,
				pContextRecord->Esp,
				pContextRecord->EFlags);

			// grab the last 40 stack values
			pdwStack = (DWORD *)pContextRecord->Esp;
			while(x!=40) {
				sprintf(s,"0x%08X\r\n",pdwStack[x]);
				strcat(szErrorString,s);
				x++;
			}

			if(pNetGame) {
				DumpNetworkStateInformation(szStateInfo);
				strcat(szErrorString,szStateInfo);
			}

			SetDlgItemText(hDlg,IDC_EDIT1,szErrorString);
			SetForegroundWindow(GetDlgItem(hDlg,IDD_DIALOG1));
			SetFocus(GetDlgItem(hDlg,IDC_BUTTON1));
			break;

		case WM_DESTROY:
			EndDialog(hDlg,TRUE);
			//ExitProcess(1);
			break;

		case WM_COMMAND:
			switch(LOWORD(wParam))
			{
			case IDC_BUTTON1:
				EndDialog(hDlg,TRUE);
				//ExitProcess(1);
			case IDC_BUTTON2:
				DoCrashReportingStuff();
				EnableWindow(GetDlgItem(hDlg,IDC_BUTTON2),FALSE);
				SetDlgItemText(hDlg,IDC_EDIT1,"Thanks for reporting this problem.");
				break;
			}
			break;
	}

	return FALSE;
}

//----------------------------------------------------

LONG WINAPI exc_handler(_EXCEPTION_POINTERS* exc_inf)
{
	pContextRecord = exc_inf->ContextRecord;
	
	ShowWindow(pGame->GetMainWindowHwnd(),SW_MINIMIZE);
	DialogBox((HINSTANCE)hInstance,MAKEINTRESOURCE(IDD_DIALOG1),pGame->GetMainWindowHwnd(),(DLGPROC)GuiDlgProcMain);

//#ifdef _DEBUG
	return EXCEPTION_CONTINUE_SEARCH;
//#else
	//return EXCEPTION_EXECUTE_HANDLER;
//#endif
}

//----------------------------------------------------