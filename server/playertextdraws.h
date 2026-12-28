/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		playertextdraws.h
	desc:
		Text draws of one player

*/

#ifndef SAMPSRV_PLAYERTEXTDRAWS_H
#define SAMPSRV_PLAYERTEXTDRAWS_H

//----------------------------------------------------

class CPlayerTextDraws
{
public:

	BOOL				m_bSlotState[MAX_PLAYER_TEXT_DRAWS];
	TEXT_DRAW_TRANSMIT*	m_TextDraw[MAX_PLAYER_TEXT_DRAWS];
	PCHAR				m_szFontText[MAX_PLAYER_TEXT_DRAWS];
	bool				m_bHasText[MAX_PLAYER_TEXT_DRAWS];
	PLAYERID			m_PlayerID;

	CPlayerTextDraws();
	~CPlayerTextDraws();

	void SetID(PLAYERID PlayerID) { m_PlayerID = PlayerID; };

	WORD New(float fX, float fY, char* szText);
	void Delete(WORD wText);
	void Show(WORD wText);
	void Hide(WORD wText);

	BOOL GetSlotState(WORD wText)
	{
		if (wText >= MAX_PLAYER_TEXT_DRAWS) return FALSE;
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
	void SetPreviewModel(WORD wText, int iModel) { m_TextDraw[wText]->sModel = iModel; };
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

#endif
