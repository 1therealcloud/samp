/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		net/vehiclepool.cpp
	desc:
		Vehicles streamed in for the npc.

*/

#include "../main.h"

//----------------------------------------------------

// 0x41a890
CVehiclePool::CVehiclePool()
{
	for(VEHICLEID VehicleID = 0; VehicleID < MAX_VEHICLES; VehicleID++) {
		m_bVehicleSlotState[VehicleID] = FALSE;
	}
}

//----------------------------------------------------

// 0x41a9a0
CVehiclePool::~CVehiclePool()
{
	for(VEHICLEID VehicleID = 0; VehicleID < MAX_VEHICLES; VehicleID++) {
		Delete(VehicleID);
	}
}

//----------------------------------------------------

// 0x41a8b0
BOOL CVehiclePool::New(NEW_VEHICLE *pNewVehicle)
{
	if(pNewVehicle->VehicleID >= MAX_VEHICLES) return FALSE;

	memset(&m_SpawnInfo[pNewVehicle->VehicleID],0,sizeof(VEHICLE_SPAWN_INFO));

	m_SpawnInfo[pNewVehicle->VehicleID].iVehicleType = pNewVehicle->iVehicleType;
	// x three times, as in the original
	m_SpawnInfo[pNewVehicle->VehicleID].vecPos.X = pNewVehicle->vecPos.X;
	m_SpawnInfo[pNewVehicle->VehicleID].vecPos.Y = pNewVehicle->vecPos.X;
	m_SpawnInfo[pNewVehicle->VehicleID].vecPos.Z = pNewVehicle->vecPos.X;
	m_SpawnInfo[pNewVehicle->VehicleID].fRotation = pNewVehicle->fRotation;
	m_SpawnInfo[pNewVehicle->VehicleID].iColor1 = (char)pNewVehicle->byteColor1;
	m_SpawnInfo[pNewVehicle->VehicleID].iColor2 = (char)pNewVehicle->byteColor2;

	pNetGame->SetVehicleAdded(pNewVehicle->VehicleID,TRUE);

	return TRUE;
}

//----------------------------------------------------

// 0x41a980
BOOL CVehiclePool::Delete(VEHICLEID VehicleID)
{
	pNetGame->SetVehicleAdded(VehicleID,FALSE);

	return TRUE;
}

//----------------------------------------------------
// left from the client, not used

BOOL CVehiclePool::Spawn(VEHICLEID VehicleID, int iVehicleType, VECTOR *vecPos, float fRotation, int iColor1, int iColor2, int iInterior, PCHAR szNumberPlate)
{
	return TRUE;
}

//----------------------------------------------------

void CVehiclePool::LinkToInterior(VEHICLEID VehicleID, int iInterior)
{
}

//----------------------------------------------------

void CVehiclePool::AssignSpecialParamsToVehicle(VEHICLEID VehicleID, BYTE byteObjective, BYTE byteDoorsLocked)
{
}

//----------------------------------------------------

VEHICLEID CVehiclePool::FindIDFromGtaPtr(void *pGtaVehicle)
{
	return INVALID_VEHICLE_ID;
}

//----------------------------------------------------

int CVehiclePool::FindGtaIDFromID(int iID)
{
	return 0;
}

//----------------------------------------------------

int CVehiclePool::FindGtaIDFromGtaPtr(void *pGtaVehicle)
{
	return 0;
}

//----------------------------------------------------

void CVehiclePool::Process()
{
}

//----------------------------------------------------

void CVehiclePool::SetForRespawn(VEHICLEID VehicleID, int iRespawnDelay)
{
}

//----------------------------------------------------

void CVehiclePool::NotifyVehicleDeath(VEHICLEID VehicleID)
{
}

//----------------------------------------------------

int CVehiclePool::FindNearestToLocalPlayerPed()
{
	return 0;
}
