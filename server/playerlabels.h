/*

SA:MP Multiplayer Modification
Copyright 2004-2009 SA:MP Team

	file:
		playerlabels.h
	desc:
		3d text labels of one player

*/

#ifndef SAMPSRV_PLAYERLABELS_H
#define SAMPSRV_PLAYERLABELS_H

//----------------------------------------------------

class CPlayer3DLabels
{
public:

	TEXT_LABEL	m_Labels[MAX_3DTEXT_PLAYER];
	BOOL		m_bSlotState[MAX_3DTEXT_PLAYER];
	bool		m_bIsCreated[MAX_3DTEXT_PLAYER];
	PLAYERID	m_PlayerID;

	CPlayer3DLabels();
	~CPlayer3DLabels();

	void SetID(PLAYERID PlayerID) { m_PlayerID = PlayerID; };

	WORD New(char *szText, DWORD dwColor, float fX, float fY, float fZ, float fDrawDistance, PLAYERID AttachedPlayerID, VEHICLEID AttachedVehicleID, bool bTestLOS);
	BOOL Delete(WORD wLabelID);
	void Update(WORD wLabelID, DWORD dwColor, char *szText);
	void Show(WORD wLabelID);
	void Hide(WORD wLabelID);

	BOOL GetSlotState(WORD wLabelID)
	{
		if(wLabelID >= MAX_3DTEXT_PLAYER) { return FALSE; }
		return m_bSlotState[wLabelID];
	};
};

//----------------------------------------------------

#endif
