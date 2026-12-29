/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		playerlabels.cpp
	desc:
		3d text labels of one player

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD3(playerlabels,0)
#endif
extern CNetGame *pNetGame;

//----------------------------------------------------

WORD CPlayer3DLabels::New(char *szText, DWORD dwColor, float fX, float fY, float fZ, float fDrawDistance, PLAYERID AttachedPlayerID, VEHICLEID AttachedVehicleID, bool bTestLOS)
{
	WORD wLabelID;

	for (wLabelID = 0; wLabelID < MAX_3DTEXT_PLAYER; wLabelID++)
	{
		if (!m_bSlotState[wLabelID]) break;
	}
	if (wLabelID == MAX_3DTEXT_PLAYER) return 0xFFFF;

	m_Labels[wLabelID].szText = (char*)calloc(1, strlen(szText) + 1);
	strcpy(m_Labels[wLabelID].szText, szText);
	m_Labels[wLabelID].dwColor = dwColor;
	m_Labels[wLabelID].fX = fX;
	m_Labels[wLabelID].fY = fY;
	m_Labels[wLabelID].fZ = fZ;
	m_Labels[wLabelID].fDrawDistance = fDrawDistance;
	m_Labels[wLabelID].bTestLOS = bTestLOS;
	m_Labels[wLabelID].iVirtualWorld = -1;
	m_Labels[wLabelID].AttachedPlayerID = AttachedPlayerID;
	m_Labels[wLabelID].AttachedVehicleID = AttachedVehicleID;
	m_bSlotState[wLabelID] = TRUE;
	Show(wLabelID);
	return wLabelID;
}

//----------------------------------------------------

BOOL CPlayer3DLabels::Delete(WORD wLabelID)
{
	if (wLabelID >= MAX_3DTEXT_PLAYER) return FALSE;
	if (!m_bSlotState[wLabelID]) return FALSE;

	if (m_Labels[wLabelID].szText) free(m_Labels[wLabelID].szText);
	Hide(wLabelID);
	memset(&m_Labels[wLabelID], 0, sizeof(TEXT_LABEL));
	m_bSlotState[wLabelID] = FALSE;
	return TRUE;
}

//----------------------------------------------------

CPlayer3DLabels::CPlayer3DLabels()
{
	m_PlayerID = INVALID_PLAYER_ID;
	for (WORD wLabelID = 0; wLabelID < MAX_3DTEXT_PLAYER; wLabelID++)
	{
		memset(&m_Labels[wLabelID], 0, sizeof(TEXT_LABEL));
		m_bSlotState[wLabelID] = FALSE;
		m_bIsCreated[wLabelID] = false;
	}
}

//----------------------------------------------------

void CPlayer3DLabels::Update(WORD wLabelID, DWORD dwColor, char *szText)
{
	if (wLabelID >= MAX_3DTEXT_PLAYER || !m_bSlotState[wLabelID]) return;

	if (m_Labels[wLabelID].szText) free(m_Labels[wLabelID].szText);
	m_Labels[wLabelID].szText = (char*)calloc(1, strlen(szText) + 1);
	strcpy(m_Labels[wLabelID].szText, szText);
	m_Labels[wLabelID].dwColor = dwColor;
	Hide(wLabelID);
	Show(wLabelID);
}

//----------------------------------------------------

CPlayer3DLabels::~CPlayer3DLabels()
{
	for (WORD wLabelID = 0; wLabelID < MAX_3DTEXT_PLAYER; wLabelID++)
	{
		if (m_bSlotState[wLabelID]) Delete(wLabelID);
	}
}

//----------------------------------------------------

void CPlayer3DLabels::Hide(WORD wLabelID)
{
	RakNet::BitStream bsLabel;
	WORD wSendID = wLabelID + MAX_3DTEXT_GLOBAL;
	if (m_bSlotState[wLabelID])
	{
		bsLabel.Write(wSendID);
		pNetGame->SendRPC(RPC_ScrDestroy3DTextLabel, &bsLabel, m_PlayerID, 2);
	}
}

//----------------------------------------------------

void CPlayer3DLabels::Show(WORD wLabelID)
{
	RakNet::BitStream bsLabel;
	WORD wSendID = wLabelID + MAX_3DTEXT_GLOBAL;
	if (m_bSlotState[wLabelID])
	{
		bsLabel.Write(wSendID);
		bsLabel.Write(m_Labels[wLabelID].dwColor);
		bsLabel.Write(m_Labels[wLabelID].fX);
		bsLabel.Write(m_Labels[wLabelID].fY);
		bsLabel.Write(m_Labels[wLabelID].fZ);
		bsLabel.Write(m_Labels[wLabelID].fDrawDistance);
		bsLabel.Write(m_Labels[wLabelID].bTestLOS);
		bsLabel.Write(m_Labels[wLabelID].AttachedPlayerID);
		bsLabel.Write(m_Labels[wLabelID].AttachedVehicleID);
		stringCompressor->EncodeString(m_Labels[wLabelID].szText, strlen(m_Labels[wLabelID].szText) + 1, &bsLabel);
		pNetGame->SendRPC(RPC_ScrCreate3DTextLabel, &bsLabel, m_PlayerID, 2);
	}
}

//----------------------------------------------------

