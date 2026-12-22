//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: vehiclepool.h,v 1.10 2006/05/07 17:32:29 kyeman Exp $
//
//----------------------------------------------------------

#pragma once

#define INVALID_VEHICLE_ID	255

#pragma pack(1)
typedef struct _VEHICLE_SPAWN_INFO
{
	int iVehicleType;
	VECTOR vecPos;
	float fRotation;
	int iColor1;
	int iColor2;
	int iObjective;
	int iDoorsLocked;
} VEHICLE_SPAWN_INFO;

//----------------------------------------------------

#pragma pack(1)
class CVehiclePool
{
public:
	
	BOOL				m_bVehicleSlotState[MAX_VEHICLES];
	CVehicle			*m_pVehicles[MAX_VEHICLES];
	VEHICLE_TYPE		*m_pGTAVehicles[MAX_VEHICLES]; // pointers to actual ingame vehicles.

	VEHICLE_SPAWN_INFO	m_SpawnInfo[MAX_VEHICLES];
	BOOL				m_bIsActive[MAX_VEHICLES];
	BOOL				m_bIsWasted[MAX_VEHICLES];
	int					m_iRespawnDelay[MAX_VEHICLES];
	int					m_iRespawnCountdown[MAX_VEHICLES];

	CVehiclePool();
	~CVehiclePool();

	BOOL New(BYTE byteVehicleID, int iVehicleType,
			 VECTOR * vecPos, float fRotation,
			 int iColor1, int iColor2,
			 VECTOR * vecSpawnPos, float fSpawnRotation,
			 int iRespawnDelay);

	BOOL Delete(BYTE byteVehicleID);	
	
	// Retrieve a vehicle
	CVehicle* GetAt(BYTE byteVehicleID) {
		if(byteVehicleID > MAX_VEHICLES || !m_bVehicleSlotState[byteVehicleID]) { return NULL; }
		return m_pVehicles[byteVehicleID];
	};

	// Find out if the slot is inuse.
	BOOL GetSlotState(BYTE byteVehicleID) {
		if(byteVehicleID > MAX_VEHICLES) { return FALSE; }
		return m_bVehicleSlotState[byteVehicleID];
	};

	BOOL Spawn( BYTE byteVehicleID, int iVehicleType,
				VECTOR * vecPos, float fRotation,
				int iColor1, int iColor2,
				int iObjective = 0, int iDoorsLocked = 0 );

	void Process();
	
	int FindNearestToLocalPlayerPed();

	void AssignSpecialParamsToVehicle(BYTE byteVehicleID, BYTE byteObjective, BYTE byteDoorsLocked);
	
	void SetForRespawn(BYTE byteVehicleID, int iRespawnDelay = 1);

	int FindIDFromGtaPtr(VEHICLE_TYPE * pGtaVehicle);
	int FindGtaIDFromID(int iID);
	int FindGtaIDFromGtaPtr(VEHICLE_TYPE * pGtaVehicle);
};

//----------------------------------------------------
