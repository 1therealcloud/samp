#pragma once

/*

SA:MP Multiplayer Modification
Copyright 2004-2005 SA:MP Team

Version: $Id: textdrawpool.h,v 1.0 2007/05/18 19:26:45 Y_Less Exp $

*/

#define MAX_TEXT_DRAW_LINE 1024

#pragma pack(1)
typedef struct _TEXT_DRAW_TRANSMIT
{
	union
	{
		BYTE byteFlags;
		struct
		{
			BYTE byteBox : 1;
			BYTE byteLeft : 1;
			BYTE byteRight : 1;
			BYTE byteCenter : 1;
			BYTE byteProportional : 1;
			BYTE bytePadding : 3;
		};
	};
	float fLetterWidth;
	float fLetterHeight;
	DWORD dwLetterColor;
	float fLineWidth;
	float fLineHeight;
	DWORD dwBoxColor;
	BYTE byteShadow;
	BYTE byteOutline;
	DWORD dwBackgroundColor;
	BYTE byteStyle;
	BYTE byteSelectable;
	float fX;
	float fY;
	short sModel;
	VECTOR vecRotation;
	float fZoom;
	short sColor1;
	short sColor2;
} TEXT_DRAW_TRANSMIT;

//----------------------------------------------------

class CTextDrawPool
{
private:

	BOOL				m_bSlotState[MAX_TEXT_DRAWS];
	TEXT_DRAW_TRANSMIT*	m_TextDraw[MAX_TEXT_DRAWS];
	PCHAR				m_szFontText[MAX_TEXT_DRAWS];
	bool				m_bHasText[MAX_TEXT_DRAWS][MAX_PLAYERS];

public:
	CTextDrawPool();
	~CTextDrawPool();
	
	WORD New(float fX, float fY, char* szText);
	void Delete(WORD wText);
	void ShowForPlayer(PLAYERID PlayerID, WORD wText);
	void ShowForAll(WORD wText);
	void HideForPlayer(PLAYERID PlayerID, WORD wText);
	void HideForAll(WORD wText);

	BOOL GetSlotState(WORD wText)
	{
		if (wText >= MAX_TEXT_DRAWS) return FALSE;
		return m_bSlotState[wText];
	};
	
	void SetLetterSize(WORD wText, float fXSize, float fYSize);
	void SetTextSize(WORD wText, float fXSize, float fYSize);
	void SetAlignment(WORD wText, BYTE byteAlign);
	void SetColor(WORD wText, DWORD dwColor);
	void SetUseBox(WORD wText, BYTE byteUse) { m_TextDraw[wText]->byteBox = byteUse ? 1 : 0; };
	void SetBoxColor(WORD wText, DWORD dwColor);
	void SetShadow(WORD wText, BYTE byteShadow) { m_TextDraw[wText]->byteShadow = byteShadow; };
	void SetOutline(WORD wText, BYTE byteOutline) { m_TextDraw[wText]->byteOutline = byteOutline; };
	void SetBackgroundColor(WORD wText, DWORD dwColor);
	void SetSelectable(WORD wText, BYTE byteSelectable);
	void SetFont(WORD wText, BYTE byteFont) { m_TextDraw[wText]->byteStyle = byteFont; };
	void SetTextString(WORD wText, char* szText);
	void SetProportional(WORD wText, BYTE byteSet) { m_TextDraw[wText]->byteProportional = byteSet ? 1 : 0; };
	void SetPreviewModel(WORD wText, short sModel) { m_TextDraw[wText]->sModel = sModel; };
	void SetPreviewRot(WORD wText, float fRotX, float fRotY, float fRotZ, float fZoom)
	{
		m_TextDraw[wText]->vecRotation.X = fRotX;
		m_TextDraw[wText]->vecRotation.Y = fRotY;
		m_TextDraw[wText]->vecRotation.Z = fRotZ;
		m_TextDraw[wText]->fZoom = fZoom;
	};
	void SetPreviewVehCol(WORD wText, short sColor1, short sColor2)
	{
		m_TextDraw[wText]->sColor1 = sColor1;
		m_TextDraw[wText]->sColor2 = sColor2;
	};
};

//----------------------------------------------------
