/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		net/vehiclepool.h
	desc:
		Vehicles streamed in for the npc, header file.

*/

#ifndef SAMPBOT_VEHICLEPOOL_H
#define SAMPBOT_VEHICLEPOOL_H

//----------------------------------------------------

#pragma pack(1)
class CVehiclePool
{
private:
	// not used by the npc
	BOOL	m_bIsActive[MAX_VEHICLES];
	BOOL	m_bIsWasted[MAX_VEHICLES];
	BYTE	m_byteVirtualWorld[MAX_VEHICLES];
	int		m_iRespawnDelay[MAX_VEHICLES];
	int		m_iUnused[MAX_VEHICLES];

	BOOL	m_bVehicleSlotState[MAX_VEHICLES];
	VEHICLE_SPAWN_INFO m_SpawnInfo[MAX_VEHICLES];

public:
	CVehiclePool();
	~CVehiclePool();

	BOOL New(NEW_VEHICLE *pNewVehicle);
	BOOL Delete(VEHICLEID VehicleID);
	BOOL Spawn(VEHICLEID VehicleID, int iVehicleType, VECTOR *vecPos, float fRotation, int iColor1, int iColor2, int iInterior, PCHAR szNumberPlate);
	void LinkToInterior(VEHICLEID VehicleID, int iInterior);
	void AssignSpecialParamsToVehicle(VEHICLEID VehicleID, BYTE byteObjective, BYTE byteDoorsLocked);
	VEHICLEID FindIDFromGtaPtr(void *pGtaVehicle);
	int FindGtaIDFromID(int iID);
	int FindGtaIDFromGtaPtr(void *pGtaVehicle);
	void Process();
	void SetForRespawn(VEHICLEID VehicleID, int iRespawnDelay);
	void NotifyVehicleDeath(VEHICLEID VehicleID);
	int FindNearestToLocalPlayerPed();

	// find out if the slot is in use
	BOOL GetSlotState(VEHICLEID VehicleID) {
		if(VehicleID >= MAX_VEHICLES) { return FALSE; }
		return m_bVehicleSlotState[VehicleID];
	};
};

//----------------------------------------------------

#endif
