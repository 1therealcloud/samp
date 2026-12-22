//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: chatwindow.cpp,v 1.20 2006/05/08 14:31:50 kyeman Exp $
//
//----------------------------------------------------------

#include "main.h"

extern CGame *pGame;

//----------------------------------------------------

CChatWindow::CChatWindow(IDirect3DDevice9 *pD3DDevice)
{
	m_bEnabled			= TRUE;
	m_pD3DFont			= NULL;
	m_pD3DDevice		= pD3DDevice;

	CreateFonts();

	// Init the chat window lines to 0
	int x=0;
	while(x!=MAX_DISP_MESSAGES) {
		memset(&m_ChatWindowEntries[x],0,sizeof(CHAT_WINDOW_ENTRY));
		x++;
	}

	m_dwChatTextColor = D3DCOLOR_ARGB(255,255,255,255);
	m_dwChatInfoColor = D3DCOLOR_ARGB(255,200,190,190);
	m_dwChatDebugColor = D3DCOLOR_ARGB(255,200,190,190);
	m_dwChatBackgroundColor = D3DCOLOR_ARGB(255,0,0,0);
}

//----------------------------------------------------

void CChatWindow::CreateFonts()
{
	if(!m_pD3DDevice) return;

	SAFE_DELETE(m_pD3DFont);

	if(pGame->GetScreenWidth() < 1024) {
		m_lFontSizeY = 14;
	}
	else if(pGame->GetScreenWidth() == 1024) {
		m_lFontSizeY = 16;
	}
	else {
		m_lFontSizeY = 18;
	}

	D3DXCreateFont(m_pD3DDevice, m_lFontSizeY, 0, FW_BOLD, 0, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
		DEFAULT_PITCH | FF_DONTCARE, "Arial", &m_pD3DFont);
}

//----------------------------------------------------

CChatWindow::~CChatWindow() {}

//----------------------------------------------------

void CChatWindow::Draw()
{
	RECT rect;
	RECT rectSize;
	int x=0;

	rect.top		= 10;
	rect.left		= 20;
	rect.bottom		= 110;
	rect.right		= 550;

	if(m_pD3DFont && m_bEnabled)
	{
		while(x!=MAX_DISP_MESSAGES) {

			switch(m_ChatWindowEntries[x].eType) {

				case CHAT_TYPE_CHAT:

					if(strlen(m_ChatWindowEntries[x].szNick)) {
						m_pD3DFont->DrawText(0,m_ChatWindowEntries[x].szNick,-1,&rectSize,DT_CALCRECT|DT_LEFT,0xFF000000);
						RenderText(m_ChatWindowEntries[x].szNick,rect,m_ChatWindowEntries[x].dwNickColor);
						rect.left = 25 + (rectSize.right - rectSize.left);
					}

					RenderText(m_ChatWindowEntries[x].szMessage,rect,m_ChatWindowEntries[x].dwTextColor);
					break;

				case CHAT_TYPE_INFO:
				case CHAT_TYPE_DEBUG:

					RenderText(m_ChatWindowEntries[x].szMessage,rect,m_ChatWindowEntries[x].dwTextColor);
					break;
			}

			rect.top += m_lFontSizeY+4;
			rect.bottom += m_lFontSizeY+4;
			rect.left = 20;

			x++;
		}
	}
}

//----------------------------------------------------

void CChatWindow::AddChatMessage(CHAR *szNick, DWORD dwNickColor, CHAR *szMessage)
{
	FilterInvalidChars(szMessage);

	AddToChatWindowBuffer(CHAT_TYPE_CHAT,szMessage,szNick,m_dwChatTextColor,dwNickColor);
}

//----------------------------------------------------

void CChatWindow::AddInfoMessage(CHAR * szFormat, ...)
{
	char tmp_buf[512];
	memset(tmp_buf,0,512);

	va_list args;
	va_start(args, szFormat);
	vsprintf(tmp_buf, szFormat, args);
	va_end(args);

	FilterInvalidChars(tmp_buf);

	AddToChatWindowBuffer(CHAT_TYPE_INFO,tmp_buf,NULL,m_dwChatInfoColor,0);
}

//----------------------------------------------------

void CChatWindow::AddDebugMessage(CHAR * szFormat, ...)
{
	char tmp_buf[512];
	memset(tmp_buf,0,512);

	va_list args;
	va_start(args, szFormat);
	vsprintf(tmp_buf, szFormat, args);
	va_end(args);

	FilterInvalidChars(tmp_buf);

	AddToChatWindowBuffer(CHAT_TYPE_DEBUG,tmp_buf,NULL,m_dwChatDebugColor,0);
	OutputDebugString(tmp_buf);
}

//----------------------------------------------------

void CChatWindow::AddClientMessage(DWORD dwColor, PCHAR szStr)
{
	FilterInvalidChars(szStr);

	dwColor = (dwColor >> 8) | 0xFF000000; // convert to ARGB

	AddToChatWindowBuffer(CHAT_TYPE_INFO,szStr,NULL,dwColor,0);
}

//----------------------------------------------------

void CChatWindow::FilterInvalidChars(PCHAR szString)
{
	while(*szString) {
		if(*szString > 0 && *szString < ' ') {
			*szString = ' ';
		}
		szString++;
	}
}

//----------------------------------------------------

void CChatWindow::AddToChatWindowBuffer(eChatMessageType eType, 
										PCHAR szString, 
										PCHAR szNick,
										DWORD dwTextColor,
										DWORD dwChatColor)
{
	int iBestLineLength=0;
	int n = MAX_DISP_MESSAGES-1;

	PushBack();

	m_ChatWindowEntries[n].eType = eType;
	m_ChatWindowEntries[n].dwTextColor = dwTextColor;
	m_ChatWindowEntries[n].dwNickColor = dwChatColor;
	
	if(szNick) {
		strcpy(m_ChatWindowEntries[n].szNick,szNick);
		strcat(m_ChatWindowEntries[n].szNick,":");
	} else {
		m_ChatWindowEntries[n].szNick[0] = '\0';
	}

	if(eType == CHAT_TYPE_CHAT && strlen(szString) > MAX_LINE_LENGTH)
	{
		iBestLineLength = MAX_LINE_LENGTH;
		// see if we can locate a space.
		while(szString[iBestLineLength] != ' ' && iBestLineLength)
			iBestLineLength--;

		if((MAX_LINE_LENGTH - iBestLineLength) > 8) {
			// we should just take the whole line
			strncpy(m_ChatWindowEntries[n].szMessage,szString,MAX_LINE_LENGTH);
			m_ChatWindowEntries[n].szMessage[iBestLineLength] = '\0';

			PushBack();
			
			m_ChatWindowEntries[n].eType = CHAT_TYPE_CHAT;
			m_ChatWindowEntries[n].dwTextColor = dwTextColor;
			m_ChatWindowEntries[n].dwNickColor = dwChatColor;
			m_ChatWindowEntries[n].szNick[0] = '\0';

			strcpy(m_ChatWindowEntries[n].szMessage,szString+MAX_LINE_LENGTH);
		}
		else {
			// grab upto the found space.
			strncpy(m_ChatWindowEntries[n].szMessage,szString,iBestLineLength);
			m_ChatWindowEntries[n].szMessage[iBestLineLength] = '\0';

			PushBack();

			m_ChatWindowEntries[n].eType = CHAT_TYPE_CHAT;
			m_ChatWindowEntries[n].dwTextColor = dwTextColor;
			m_ChatWindowEntries[n].dwNickColor = dwChatColor;
			m_ChatWindowEntries[n].szNick[0] = '\0';

			strcpy(m_ChatWindowEntries[n].szMessage,szString+(iBestLineLength+1));
		}
	}
	else {
		strcpy(m_ChatWindowEntries[n].szMessage,szString);
	}
	
}

//----------------------------------------------------

void CChatWindow::PushBack()
{
	int x=0;
	while(x!=(MAX_DISP_MESSAGES - 1)) {
		memcpy(&m_ChatWindowEntries[x],&m_ChatWindowEntries[x+1],sizeof(CHAT_WINDOW_ENTRY));
		x++;
	}
}

//----------------------------------------------------

void CChatWindow::RenderText(CHAR *sz,RECT rect,DWORD dwColor)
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