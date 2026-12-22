#include "main.h"

//----------------------------------------------------

void CPickupPool::New(int iModel, int iType, float fX, float fY, float fZ)
{
	if(m_iPickupCount >= MAX_PICKUPS) return;

	m_Pickups[m_iPickupCount].iModel = iModel;
	m_Pickups[m_iPickupCount].iType = iType;
	m_Pickups[m_iPickupCount].fX = fX;
	m_Pickups[m_iPickupCount].fY = fY;
	m_Pickups[m_iPickupCount].fZ = fZ;

	m_iPickupCount++;
}

//----------------------------------------------------

void CPickupPool::InitForPlayer(BYTE bytePlayerID)
{
	RakNet::BitStream *pbsPickup;

	int x=0;

	while(x != m_iPickupCount)
	{
		pbsPickup = new RakNet::BitStream();

		pbsPickup->Write(m_Pickups[x].iModel);
		pbsPickup->Write(m_Pickups[x].iType);
		pbsPickup->Write(m_Pickups[x].fX);
		pbsPickup->Write(m_Pickups[x].fY);
		pbsPickup->Write(m_Pickups[x].fZ);

		pNetGame->GetRakServer()->RPC("Pickup",pbsPickup,HIGH_PRIORITY,RELIABLE,
			0,pNetGame->GetRakServer()->GetPlayerIDFromIndex(bytePlayerID),false,false);

		delete pbsPickup;

		x++;
	}
}

//----------------------------------------------------
