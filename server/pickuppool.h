/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

	file:
		pickuppool.h
	desc:
		Umm, Pickups?

*/
/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: pickuppool.h,v 1.2 2006/03/20 17:59:34 kyeman Exp $

*/

#ifndef SAMPSRV_PICKUPPOOL_H
#define SAMPSRV_PICKUPPOOL_H

#pragma pack(1)
typedef struct _PICKUP
{
	int iModel;
	int iType;
	float fX;
	float fY;
	float fZ;
} PICKUP;

//----------------------------------------------------

class CPickupPool
{
public:

	PICKUP  m_Pickups[MAX_PICKUPS];
	BOOL	m_bActive[MAX_PICKUPS];
	int		m_iVirtualWorld[MAX_PICKUPS];
	int		m_iLastPickupID;

	CPickupPool() {
		for (int i = 0; i < MAX_PICKUPS; i++)
		{
			m_bActive[i] = FALSE;
			m_iVirtualWorld[i] = 0;
		}
		m_iLastPickupID = 0;
	};

	~CPickupPool() {};

	int New(int iModel, int iType, float fX, float fY, float fZ, int iVirtualWorld);
	int Destroy(int iPickup);
	void ShowForPlayer(int iPickup, PLAYERID PlayerID);
	void HideForPlayer(int iPickup, PLAYERID PlayerID);
	void UpdateLastPickupID();

	int GetLastPickupID() { return m_iLastPickupID; };
	PICKUP* GetAt(int iPickup)
	{
		if(iPickup >= MAX_PICKUPS) { return NULL; }
		return &m_Pickups[iPickup];
	};
	int GetVirtualWorld(int iPickup)
	{
		if(iPickup >= MAX_PICKUPS) { return 0; }
		return m_iVirtualWorld[iPickup];
	};
	BOOL GetSlotState(int iPickup)
	{
		if(iPickup >= MAX_PICKUPS) { return FALSE; }
		return m_bActive[iPickup];
	};
};

//----------------------------------------------------

#endif

