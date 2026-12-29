/*

SA:MP Multiplayer Modification
Copyright 2004-2009 SA:MP Team

	file:
		labelpool.h
	desc:
		3d text labels, the global ones

*/

#ifndef SAMPSRV_LABELPOOL_H
#define SAMPSRV_LABELPOOL_H

#pragma pack(1)
typedef struct _TEXT_LABEL
{
	char	*szText;
	DWORD	dwColor;
	float	fX;
	float	fY;
	float	fZ;
	float	fDrawDistance;
	bool	bTestLOS;
	int		iVirtualWorld;
	PLAYERID	AttachedPlayerID;
	VEHICLEID	AttachedVehicleID;
} TEXT_LABEL;

//----------------------------------------------------

class CLabelPool
{
public:

	BOOL		m_bSlotState[MAX_3DTEXT_GLOBAL];
	TEXT_LABEL	m_Labels[MAX_3DTEXT_GLOBAL];

	CLabelPool();
	~CLabelPool();

	WORD New(char *szText, DWORD dwColor, float fX, float fY, float fZ, float fDrawDistance, int iVirtualWorld, bool bTestLOS);
	BOOL Delete(WORD wLabelID);
	void Update(WORD wLabelID, DWORD dwColor, char *szText);
	BOOL AttachToPlayer(WORD wLabelID, PLAYERID PlayerID, float fX, float fY, float fZ);
	BOOL AttachToVehicle(WORD wLabelID, VEHICLEID VehicleID, float fX, float fY, float fZ);

	void ShowForPlayer(WORD wLabelID, PLAYERID PlayerID);
	void HideForPlayer(WORD wLabelID, PLAYERID PlayerID);
	void StreamOutForAll(WORD wLabelID);
	void Restream(WORD wLabelID);

	BOOL GetSlotState(WORD wLabelID)
	{
		if(wLabelID >= MAX_3DTEXT_GLOBAL) { return FALSE; }
		return m_bSlotState[wLabelID];
	};
	TEXT_LABEL* GetAt(WORD wLabelID)
	{
		if(wLabelID >= MAX_3DTEXT_GLOBAL) { return NULL; }
		return &m_Labels[wLabelID];
	};
	PLAYERID GetAttachedPlayer(WORD wLabelID)
	{
		if(wLabelID >= MAX_3DTEXT_GLOBAL) { return 0xFFFF; }
		if(!m_bSlotState[wLabelID]) { return 0xFFFF; }
		return m_Labels[wLabelID].AttachedPlayerID;
	};
	VEHICLEID GetAttachedVehicle(WORD wLabelID)
	{
		if(wLabelID >= MAX_3DTEXT_GLOBAL) { return 0xFFFF; }
		if(!m_bSlotState[wLabelID]) { return 0xFFFF; }
		return m_Labels[wLabelID].AttachedVehicleID;
	};
};

//----------------------------------------------------

#endif
