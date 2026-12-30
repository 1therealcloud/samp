/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: pickuppool.cpp,v 1.5 2006/05/07 15:35:32 kyeman Exp $

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD3(pickuppool,0)
#endif
extern CNetGame *pNetGame;

//----------------------------------------------------

int CPickupPool::New(int iModel, int iType, float fX, float fY, float fZ, int iVirtualWorld)
{
	int i;

	for (i = 0; i < MAX_PICKUPS; i++)
	{
		if (!m_bActive[i]) break;
	}
	if (i == MAX_PICKUPS) return -1;

	m_bActive[i] = TRUE;
	m_Pickups[i].iModel = iModel;
	m_Pickups[i].iType = iType;
	m_Pickups[i].fX = fX;
	m_Pickups[i].fY = fY;
	m_Pickups[i].fZ = fZ;
	m_iVirtualWorld[i] = iVirtualWorld;
	UpdateLastPickupID();
	return i;
}

//----------------------------------------------------

int CPickupPool::Destroy(int iPickup)
{
	if (iPickup >= MAX_PICKUPS) return 0;
	if (m_bActive[iPickup])
	{

		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		int i = 0;
		if (!pPlayerPool) return 1;
		while (i != MAX_PLAYERS)
		{
			if (pPlayerPool->GetSlotState(i))
			{
				CPlayer *pPlayer = pPlayerPool->GetAt(i);
				if (pPlayer && pPlayer->IsPickupStreamedIn(iPickup)) pPlayer->StreamPickupOut(iPickup);
			}
			i++;
		}
		m_bActive[iPickup] = FALSE;
		(*(&m_iVirtualWorld[iPickup])) = 0;
		UpdateLastPickupID();
		return 1;
	}
	return 0;
}

//----------------------------------------------------

void CPickupPool::ShowForPlayer(int iPickup, PLAYERID PlayerID)
{
	if (iPickup >= MAX_PICKUPS || !m_bActive[iPickup]) return;

	RakNet::BitStream bsPickup;
	bsPickup.Write(iPickup);
	bsPickup.Write((PCHAR)&m_Pickups[iPickup], sizeof (PICKUP));
	pNetGame->SendRPC(RPC_ScrCreatePickup, &bsPickup, PlayerID, 2);
}

//----------------------------------------------------

void CPickupPool::HideForPlayer(int iPickup, PLAYERID PlayerID)
{
	if (iPickup >= MAX_PICKUPS || !m_bActive[iPickup]) return;

	RakNet::BitStream bsPickup;
	bsPickup.Write(iPickup);
	pNetGame->SendRPC(RPC_ScrDestroyPickup, &bsPickup, PlayerID, 2);
}

//----------------------------------------------------

void CPickupPool::UpdateLastPickupID()
{
	int iLast = 0;
	for (int i = 0; i < MAX_PICKUPS; i++)
	{
		if (m_bActive[i]) iLast = i;
	}
	m_iLastPickupID = iLast;
}

//----------------------------------------------------
