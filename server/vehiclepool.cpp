#include "main.h"

//----------------------------------------------------

CVehiclePool::CVehiclePool()
{
	// loop through and initialize all net players to null and slot states to false
	for(BYTE byteVehicleID = 0; byteVehicleID != MAX_VEHICLES; byteVehicleID++) {
		m_bVehicleSlotState[byteVehicleID] = FALSE;
		m_pVehicles[byteVehicleID] = NULL;
	}
}

//----------------------------------------------------

CVehiclePool::~CVehiclePool()
{	
	for(BYTE byteVehicleID = 0; byteVehicleID != MAX_VEHICLES; byteVehicleID++) {
		Delete(byteVehicleID);
	}
}

//----------------------------------------------------

BYTE CVehiclePool::New(int iVehicleType,
					   VECTOR * vecPos, float fRotation,
					   int iColor1, int iColor2, int iRespawnDelay)
{
	BYTE byteVehicleID;

	for(byteVehicleID=1; byteVehicleID != MAX_VEHICLES; byteVehicleID++)
	{
		if(m_bVehicleSlotState[byteVehicleID] == FALSE) break;
	}

	if(byteVehicleID == MAX_VEHICLES) return 0xFF;

	m_pVehicles[byteVehicleID] = new CVehicle(iVehicleType,vecPos,fRotation,iColor1,iColor2,iRespawnDelay);

	if(m_pVehicles[byteVehicleID])
	{
		m_pVehicles[byteVehicleID]->SetID(byteVehicleID);
		m_bVehicleSlotState[byteVehicleID] = TRUE;

		return byteVehicleID;
	}
	else
	{
		return 0xFF;
	}
}

//----------------------------------------------------

BOOL CVehiclePool::Delete(BYTE byteVehicleID)
{
	if(!GetSlotState(byteVehicleID) || !m_pVehicles[byteVehicleID])
	{
		return FALSE; // Vehicle already deleted or not used.
	}

	m_bVehicleSlotState[byteVehicleID] = FALSE;
	delete m_pVehicles[byteVehicleID];
	m_pVehicles[byteVehicleID] = NULL;

	return TRUE;
}

//----------------------------------------------------

void CVehiclePool::Process()
{

}

//----------------------------------------------------

void CVehiclePool::InitForPlayer(BYTE bytePlayerID)
{	
	// Spawn all existing vehicles for player.
	CVehicle *pVehicle;
	BYTE x=0;

	while(x!=MAX_VEHICLES) {
		if(GetSlotState(x) == TRUE) {
			pVehicle = GetAt(x);
			if(pVehicle->IsActive()) pVehicle->SpawnForPlayer(bytePlayerID);
		}
		x++;
	}
}

//----------------------------------------------------
