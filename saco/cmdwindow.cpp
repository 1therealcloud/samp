//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: cmdwindow.cpp,v 1.18 2006/05/08 13:28:46 kyeman Exp $
//
//----------------------------------------------------------

#include "main.h"

extern CGame		*pGame;
extern CChatWindow	*pChatWindow;
extern CNetGame		*pNetGame;

//----------------------------------------------------

CCmdWindow::CCmdWindow(IDirect3DDevice9 *pD3DDevice)
{
	m_bEnabled			= FALSE;
	m_pD3DFont			= NULL;
	m_iCmdCount			= 0;

	if(pD3DDevice) {
		D3DXCreateFont(pD3DDevice, 18, 0, FW_BOLD, 0, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
			DEFAULT_PITCH | FF_DONTCARE, "Arial", &m_pD3DFont);
	}

	m_szInputBuffer[0] = '\0';
	m_dwDrawColor = D3DCOLOR_ARGB(255,255,255,255);
	m_dwBackgroundColor = D3DCOLOR_ARGB(255,0,0,0);

	m_pD3DDevice = pD3DDevice;
	m_dwLastInputTick = GetTickCount();
	m_bProcessInput = FALSE;
}

//----------------------------------------------------

CCmdWindow::~CCmdWindow()
{
}

//----------------------------------------------------

void CCmdWindow::Enable()
{
	m_bEnabled = TRUE;
	pGame->ToggleKeyInputsDisabled(TRUE);
	
}

//----------------------------------------------------

void CCmdWindow::Disable()
{
	m_bEnabled = FALSE;
	pGame->ToggleKeyInputsDisabled(FALSE);
}

//----------------------------------------------------

void CCmdWindow::Draw()
{
	char tmp_buf[MAX_CMD_INPUT+3];
	RECT rect;

	if(m_bProcessInput) ProcessInput();

	if(m_pD3DFont && m_bEnabled) {
		sprintf(tmp_buf,"] %s_",m_szInputBuffer);

		rect.top	= 250;
		rect.left	= 20;
		rect.bottom	= 350;
		rect.right	= 550;

		RenderText(tmp_buf,rect,m_dwDrawColor);
	}
}

//----------------------------------------------------

void CCmdWindow::AddChar(unsigned char Char)
{
	if(FALSE == m_bEnabled) return;

	if(Char < ' ') return;

	m_dwLastInputTick = GetTickCount();

	int iCurBufferLen = strlen(m_szInputBuffer);
	if(iCurBufferLen < MAX_CMD_INPUT) { 
		m_szInputBuffer[iCurBufferLen] = Char;
		m_szInputBuffer[iCurBufferLen+1] = '\0';
	}
}

//----------------------------------------------------

void CCmdWindow::BackSpace()
{
	if(FALSE == m_bEnabled) return;
	int iCurBufferLen = strlen(m_szInputBuffer);
	m_szInputBuffer[iCurBufferLen - 1] = '\0';
}		

//----------------------------------------------------

void CCmdWindow::ProcessInput()
{
	PCHAR szCmdEndPos;
	CMDPROC cmdHandler;

	m_bProcessInput = FALSE;

	if(*m_szInputBuffer)
	{
		if(*m_szInputBuffer != CMD_CHARACTER) { 
			// chat type message	
			if(m_pDefaultCmd) {
				m_pDefaultCmd(m_szInputBuffer);
			}
		}
		else 
		{// possible valid command
			// find the end of the name
			szCmdEndPos = m_szInputBuffer + 1;
			while(*szCmdEndPos && *szCmdEndPos != ' ') szCmdEndPos++;
			if(*szCmdEndPos == '\0') {
				// Possible command with no params.
				cmdHandler = GetCmdHandler(m_szInputBuffer + 1);
				// If valid then call it.
				if(cmdHandler) {
					cmdHandler("");
				}
				else {
					if (pNetGame) {
						SendToServer(m_szInputBuffer);
					}
					else {
						pChatWindow->AddDebugMessage("I don't know that command.");
					}
				}
			}
			else {
				char szCopiedBuffer[MAX_CMD_INPUT+1];
				strcpy(szCopiedBuffer, m_szInputBuffer);

				*szCmdEndPos='\0'; // null terminate it
				szCmdEndPos++; // rest is the parameters.
				cmdHandler = GetCmdHandler(m_szInputBuffer + 1);
				// If valid then call it with the param string.
				if(cmdHandler) {
					cmdHandler(szCmdEndPos);
				}
				else {
					if (pNetGame) {
						SendToServer(szCopiedBuffer);
					}
					else {
						pChatWindow->AddDebugMessage("I don't know that command.");
					}
				}
			}
		}
	}

	*m_szInputBuffer ='\0';	

	if(m_bEnabled) Disable();
}

//----------------------------------------------------

CMDPROC CCmdWindow::GetCmdHandler(PCHAR szCmdName)
{
	int x=0;
	while(x!=m_iCmdCount) {
		if(!stricmp(szCmdName,m_szCmdNames[x])) {
			return m_pCmds[x];
		}
		x++;
	}
	return NULL;
}

//----------------------------------------------------

void CCmdWindow::AddDefaultCmdProc(CMDPROC cmdDefault)
{
	m_pDefaultCmd = cmdDefault;	
}

//----------------------------------------------------

void CCmdWindow::AddCmdProc(PCHAR szCmdName, CMDPROC cmdHandler)
{
	if(m_iCmdCount < MAX_CMDS && (strlen(szCmdName) < MAX_CMD_STRLEN)) {
		m_pCmds[m_iCmdCount] = cmdHandler;
		strcpy(m_szCmdNames[m_iCmdCount],szCmdName);
		m_iCmdCount++;
	}
}

//----------------------------------------------------

void CCmdWindow::SendToServer(char* szServerCommand)
{
	if(!pNetGame) return;

	RakNet::BitStream bsParams;
	int iStrlen = strlen(szServerCommand);

	//pChatWindow->AddDebugMessage("SendToServer(%s,%u)",szServerCommand,iStrlen);

	bsParams.Write(iStrlen);
	bsParams.Write(szServerCommand, iStrlen);
	pNetGame->GetRakClient()->RPC("ServerCommand", &bsParams, HIGH_PRIORITY, RELIABLE, 0, false);
}

//----------------------------------------------------

void CCmdWindow::RenderText(CHAR *sz,RECT rect,DWORD dwColor)
{
	// above
	rect.top -= 1;
	m_pD3DFont->DrawText(0,sz,-1,&rect,DT_NOCLIP|DT_LEFT,0xFF000000);
	rect.top += 1;

	// below
	rect.top += 1;
	m_pD3DFont->DrawText(0,sz,-1,&rect,DT_NOCLIP|DT_LEFT,0xFF000000);
	rect.top -= 1;

	// left
	rect.left -= 1;
	m_pD3DFont->DrawText(0,sz,-1,&rect,DT_NOCLIP|DT_LEFT,0xFF000000);
	rect.left += 1;

	// right
	rect.left += 1;
	m_pD3DFont->DrawText(0,sz,-1,&rect,DT_NOCLIP|DT_LEFT,0xFF000000);
	rect.left -= 1;

	m_pD3DFont->DrawText(0,sz,-1,&rect,DT_NOCLIP|DT_LEFT,dwColor);
}

//----------------------------------------------------
// EOF
