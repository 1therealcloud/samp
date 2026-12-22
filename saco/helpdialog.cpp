//
// Version: $Id: helpdialog.cpp,v 1.4 2006/05/20 08:52:04 mike Exp $
//

#include "main.h"
#include <stdio.h>

extern CGame* pGame;
extern GAME_SETTINGS tSettings;
extern CChatWindow *pChatWindow;

CHelpDialog::CHelpDialog(IDirect3DDevice9 *pD3DDevice)
{
	m_pD3DDevice = pD3DDevice;
}

void CHelpDialog::Draw()
{
	char szDispBuf[1024];
	D3DDISPLAYMODE dDisplayMode;
	RECT rect;

	sprintf(szDispBuf,
		"--- SA:MP Key Binds ---\n\n"
		"F1: Display this help dialog.\n"
		"TAB: Display the scoreboard.\n"
		"F4: Allows you to change class next time you respawn.\n"
		"F7: Toggle the chat box.\n"
		"T: Allows you to enter a chat message.\n"
		"Recruit Key: Enter vehicle as passenger (usually G)");

	m_pD3DDevice->GetDisplayMode(0,&dDisplayMode);

	rect.top		= 150;
	rect.bottom		= 600;
	rect.left		= (dDisplayMode.Width / 2) - 200;
	rect.right		= (dDisplayMode.Width / 2) + 400;

	pChatWindow->m_pD3DFont->DrawText(NULL,szDispBuf,-1,&rect,DT_LEFT,0xFF000000);
	rect.top -= 1; rect.left -= 1;
	pChatWindow->m_pD3DFont->DrawText(NULL,szDispBuf,-1,&rect,DT_LEFT,0xFFFFFFFF);
}
