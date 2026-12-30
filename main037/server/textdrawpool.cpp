/*

SA:MP Multiplayer Modification
Copyright 2004-2005 SA:MP Team

Version: $Id: textdrawpool.cpp,v 1.0 2007/05/18 19:26:45 Y_Less Exp $

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD6(textdrawpool,0)
#endif

extern CNetGame* pNetGame;

#define RGBA_ABGR(n) (((n >> 24) & 0x000000FF) | ((n >> 8) & 0x0000FF00) | ((n << 8) & 0x00FF0000) | ((n << 24) & 0xFF000000))

//----------------------------------------------------

CTextDrawPool::CTextDrawPool()
{
	for (WORD wText = 0; wText < MAX_TEXT_DRAWS; wText++)
	{
		m_bSlotState[wText] = FALSE;
		m_TextDraw[wText] = NULL;
		m_szFontText[wText] = NULL;
	}
}

CTextDrawPool::~CTextDrawPool()
{
	for (WORD wText = 0; wText < MAX_TEXT_DRAWS; wText++)
	{
		if (m_TextDraw[wText])
		{
			free(m_TextDraw[wText]);
			m_TextDraw[wText] = NULL;
		}
		if (m_szFontText[wText])
		{
			free(m_szFontText[wText]);
			m_szFontText[wText] = NULL;
		}
	}
}

WORD CTextDrawPool::New(float fX, float fY, char* szText)
{
	WORD wText = 0;
	while (wText < MAX_TEXT_DRAWS)
	{
		if (!m_bSlotState[wText]) break;
		wText++;
	}
	if (wText == MAX_TEXT_DRAWS) return 0xFFFF;
	for (int i = 0; i < MAX_PLAYERS; i++)
	{
		m_bHasText[wText][i] = false;
	}
	
	TEXT_DRAW_TRANSMIT* TextDraw = (TEXT_DRAW_TRANSMIT*)calloc(1, sizeof (TEXT_DRAW_TRANSMIT));
	PCHAR Text = (PCHAR)calloc(1, MAX_TEXT_DRAW_LINE + 1);
	
	if (TextDraw && Text)
	{
		strncpy(Text, szText, MAX_TEXT_DRAW_LINE);
		Text[MAX_TEXT_DRAW_LINE] = '\0';
		TextDraw->fLetterWidth = 0.48;
		TextDraw->fLetterHeight = 1.12;
		TextDraw->dwLetterColor = 0xFFE1E1E1; // ABGR
		TextDraw->byteCenter = 0;
		TextDraw->byteBox = 0;
		TextDraw->fLineWidth = 1280.0;
		TextDraw->fLineHeight = 1280.0;
		TextDraw->dwBoxColor = 0x80808080; // ABGR
		TextDraw->dwBackgroundColor = 0xFF000000; // ABGR
		TextDraw->byteShadow = 2;
		TextDraw->byteOutline = 0;
		TextDraw->byteStyle = 1;
		TextDraw->byteSelectable = 0;
		TextDraw->fX = fX;
		TextDraw->fY = fY;
		TextDraw->sModel = 0;
		TextDraw->vecRotation.X = 0.0f;
		TextDraw->vecRotation.Y = 0.0f;
		TextDraw->vecRotation.Z = 0.0f;
		TextDraw->fZoom = 1.0f;
		TextDraw->sColor1 = -1;
		TextDraw->sColor2 = -1;
		TextDraw->byteProportional = 1;
		TextDraw->byteLeft = 0;
		TextDraw->byteRight = 0;
		TextDraw->byteCenter = 0;
		m_TextDraw[wText] = TextDraw;
		m_szFontText[wText] = Text;
		m_bSlotState[wText] = TRUE;
		return wText;
	}
	return 0xFFFF;
}

void CTextDrawPool::Delete(WORD wText)
{
	HideForAll(wText);
	if (m_TextDraw[wText])
	{
		free(m_TextDraw[wText]);
		m_TextDraw[wText] = NULL;
	}
	if (m_szFontText[wText])
	{
		free(m_szFontText[wText]);
		m_szFontText[wText] = NULL;
	}
	m_bSlotState[wText] = FALSE;
}

void CTextDrawPool::ShowForPlayer(PLAYERID PlayerID, WORD wText)
{
	if (!GetSlotState(wText)) return;
	RakNet::BitStream bsParams;
	WORD wLen = strlen(m_szFontText[wText]);
	bsParams.Write(wText);
	bsParams.Write((PCHAR)m_TextDraw[wText], sizeof (TEXT_DRAW_TRANSMIT));
	bsParams.Write(wLen);
	bsParams.Write(m_szFontText[wText], wLen);
	pNetGame->SendRPC(RPC_ScrShowTextDraw, &bsParams, PlayerID, 2);
	m_bHasText[wText][PlayerID] = true;
}

void CTextDrawPool::ShowForAll(WORD wText)
{
	if (!GetSlotState(wText)) return;
	RakNet::BitStream bsParams;
	WORD wLen = strlen(m_szFontText[wText]);
	bsParams.Write(wText);
	bsParams.Write((PCHAR)m_TextDraw[wText], sizeof (TEXT_DRAW_TRANSMIT));
	bsParams.Write(wLen);
	bsParams.Write(m_szFontText[wText], wLen);
	pNetGame->BroadcastRPC(RPC_ScrShowTextDraw, &bsParams, 0xFFFF);
	for (int i = 0; i < MAX_PLAYERS; i++)
	{
		m_bHasText[wText][i] = true;
	}
}

void CTextDrawPool::HideForPlayer(PLAYERID PlayerID, WORD wText)
{
	if (!GetSlotState(wText)) return;
	RakNet::BitStream bsParams;
	bsParams.Write(wText);
	if (m_bHasText[wText][PlayerID]) pNetGame->SendRPC(RPC_ScrHideTextDrawForPlayer, &bsParams, PlayerID, 2);
	m_bHasText[wText][PlayerID] = false;
}

void CTextDrawPool::HideForAll(WORD wText)
{
	if (!GetSlotState(wText)) return;
	RakNet::BitStream bsParams;
	bsParams.Write(wText);
	for (int i = 0; i < MAX_PLAYERS; i++)
	{
		if (m_bHasText[wText][i])
		{
			pNetGame->SendRPC(RPC_ScrHideTextDrawForPlayer, &bsParams, i, 2);
			m_bHasText[wText][i] = false;
		}
	}
}

void CTextDrawPool::SetLetterSize(WORD wText, float fXSize, float fYSize)
{
	m_TextDraw[wText]->fLetterWidth = fXSize;
	m_TextDraw[wText]->fLetterHeight = fYSize;
}

void CTextDrawPool::SetTextSize(WORD wText, float fXSize, float fYSize)
{
	m_TextDraw[wText]->fLineWidth = fXSize;
	m_TextDraw[wText]->fLineHeight = fYSize;
}

void CTextDrawPool::SetTextString(WORD wText, char* szText)
{
	if (m_szFontText[wText])
	{
		memset(m_szFontText[wText], 0, MAX_TEXT_DRAW_LINE);
		strncpy(m_szFontText[wText], szText, MAX_TEXT_DRAW_LINE);
		RakNet::BitStream bsParams;
		WORD wLen = strlen(m_szFontText[wText]);
		bsParams.Write(wText);
		bsParams.Write(wLen);
		bsParams.Write(m_szFontText[wText], wLen);
		for (int i = 0; i < MAX_PLAYERS; i++)
		{
			if (m_bHasText[wText][i])
			{
				pNetGame->SendRPC(RPC_ScrTextDrawSetString, &bsParams, i, 2);
			}
		}
	}
}

void CTextDrawPool::SetAlignment(WORD wText, BYTE byteAlign)
{
	// 0, 0, 0 is the default
	m_TextDraw[wText]->byteLeft = 0;
	m_TextDraw[wText]->byteCenter = 0;
	m_TextDraw[wText]->byteRight = 0;
	if (byteAlign == 1) m_TextDraw[wText]->byteLeft = 1;
	else if (byteAlign == 2) m_TextDraw[wText]->byteCenter = 1;
	else if (byteAlign == 3) m_TextDraw[wText]->byteRight = 1;
}

void CTextDrawPool::SetColor(WORD wText, DWORD dsColor)
{
	// Needs converting from RGBA to ABGR
	m_TextDraw[wText]->dwLetterColor = RGBA_ABGR(dsColor);
}

void CTextDrawPool::SetBoxColor(WORD wText, DWORD dsColor)
{
	m_TextDraw[wText]->dwBoxColor = RGBA_ABGR(dsColor);
}

void CTextDrawPool::SetBackgroundColor(WORD wText, DWORD dsColor)
{
	m_TextDraw[wText]->dwBackgroundColor = RGBA_ABGR(dsColor);
}

void CTextDrawPool::SetSelectable(WORD wText, BYTE byteSelectable)
{
	m_TextDraw[wText]->byteSelectable = byteSelectable;
}
