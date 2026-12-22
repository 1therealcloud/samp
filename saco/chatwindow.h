//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: chatwindow.h,v 1.10 2006/05/08 13:28:46 kyeman Exp $
//
//----------------------------------------------------------

#pragma once

#define MAX_MESSAGE_LENGTH			128
#define MAX_LINE_LENGTH				MAX_MESSAGE_LENGTH / 2
#define MAX_DISP_MESSAGES			10

enum eChatMessageType {
	CHAT_TYPE_NONE=0,
	CHAT_TYPE_CHAT,
	CHAT_TYPE_INFO,
	CHAT_TYPE_DEBUG
};

#pragma pack(1)
typedef struct _CHAT_WINDOW_ENTRY
{
	eChatMessageType eType;
	CHAR szMessage[MAX_MESSAGE_LENGTH+1];
	CHAR szNick[MAX_PLAYER_NAME+1];
	DWORD dwTextColor;
	DWORD dwNickColor;
} CHAT_WINDOW_ENTRY;

//----------------------------------------------------

class CChatWindow
{
private:

	BOOL				m_bEnabled;
	CHAT_WINDOW_ENTRY	m_ChatWindowEntries[MAX_DISP_MESSAGES];
	DWORD				m_dwChatTextColor;
	DWORD				m_dwChatInfoColor;
	DWORD				m_dwChatDebugColor;
	DWORD				m_dwChatBackgroundColor;
	LONG				m_lFontSizeY;

	void PushBack();
	void FilterInvalidChars(PCHAR szString);
	void AddToChatWindowBuffer(eChatMessageType eType,PCHAR szString,
		PCHAR szNick,DWORD dwTextColor,DWORD dwChatColor);
	
public:
	void CreateFonts();
	void Draw();
	void AddChatMessage(CHAR *szNick, DWORD dwNickColor, CHAR *szMessage);
	void AddInfoMessage(CHAR *szFormat, ...);
	void AddDebugMessage(CHAR *szFormat, ...);
	void AddClientMessage(DWORD dwColor, PCHAR szStr);
	void RenderText(CHAR *sz,RECT rect,DWORD dwColor);

	void ToggleEnabled() {
		if(m_bEnabled) m_bEnabled = FALSE;
		else m_bEnabled = TRUE;
	};

	CChatWindow(IDirect3DDevice9 *pD3DDevice);
	~CChatWindow();

	ID3DXFont		    *m_pD3DFont;
	IDirect3DDevice9	*m_pD3DDevice;
};

//----------------------------------------------------
// EOF
