/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: vehiclepool.h,v 1.8 2006/04/12 19:26:45 mike Exp $

*/

#ifndef SAMPSRV_VEHICLEPOOL_H
#define SAMPSRV_VEHICLEPOOL_H

//----------------------------------------------------

#pragma pack(1)
class CVehiclePool
{
public:
	
	BYTE m_byteModelCount[212];
	int m_iVirtualWorld[MAX_VEHICLES];
	BOOL m_bVehicleSlotState[MAX_VEHICLES];
	CVehicle *m_pVehicles[MAX_VEHICLES];
	int m_iLastVehicleID;

	CVehiclePool();
	~CVehiclePool();

	VEHICLEID New(int iVehicleType, VECTOR * vecPos, float fRotation, int iColor1, int iColor2, int iRespawnDelay);

	BOOL Delete(VEHICLEID VehicleID);	
		
	// Retrieve a vehicle by id
	CVehicle* GetAt(VEHICLEID VehicleID)
	{
		if(VehicleID >= MAX_VEHICLES) { return NULL; }
		return m_pVehicles[VehicleID];
	};

	// Find out if the slot is inuse.
	BOOL GetSlotState(VEHICLEID VehicleID)
	{
		if(VehicleID >= MAX_VEHICLES) { return FALSE; }
		return m_bVehicleSlotState[VehicleID];
	};

	void SpawnForPlayer(VEHICLEID VehicleID, PLAYERID ForPlayerID);
	void DestroyForPlayer(VEHICLEID VehicleID, PLAYERID ForPlayerID);

	void Process(float fElapsedTime);

	int GetModelsUsed();
	PLAYERID GetClosestPlayer(VEHICLEID VehicleID);
	void UpdateLastVehicleID();
	int GetLastVehicleID() { return m_iLastVehicleID; };

	void SetVehicleVirtualWorld(VEHICLEID VehicleID, int iVirtualWorld);
	
	int GetVehicleVirtualWorld(VEHICLEID VehicleID) {
		if (VehicleID >= MAX_VEHICLES) { return 0; }
		return m_iVirtualWorld[VehicleID];		
	};

};

//----------------------------------------------------


#endif

