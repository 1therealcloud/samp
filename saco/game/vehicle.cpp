//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: vehicle.cpp,v 1.32 2006/05/08 20:33:58 kyeman Exp $
//
//----------------------------------------------------------


#include <windows.h>
#include <math.h>
#include <stdio.h>

#include "../main.h"
#include "util.h"
#include "keystuff.h"

extern CGame		*pGame;
extern CNetGame		*pNetGame;
extern CChatWindow  *pChatWindow;
extern BOOL			bAllowVehicleCreation;

DWORD	dwLastCreatedVehicleID=0;
DWORD	dwNumVehicles=0;

//-----------------------------------------------------------
// CONSTRUCTOR

CVehicle::CVehicle( int iType, float fPosX, float fPosY,
					float fPosZ, float fRotation)
{	
	DWORD dwRetID=0;

	m_pVehicle = 0;
	m_dwGTAId = 0;

	if( (iType != TRAIN_PASSENGER_LOCO) &&
		(iType != TRAIN_FREIGHT_LOCO) &&
		(iType != TRAIN_PASSENGER) &&
		(iType != TRAIN_FREIGHT)) {

		// NORMAL VEHICLE
		if(!pGame->IsModelLoaded(iType)) {
			pGame->RequestModel(iType);
			pGame->LoadRequestedModels();
			while(!pGame->IsModelLoaded(iType)) Sleep(1);
		}

		ScriptCommand(&create_car,iType,fPosX,fPosY,fPosZ+0.5f,&dwRetID);
		ScriptCommand(&set_car_z_angle,dwRetID,fRotation);
		ScriptCommand(&car_gas_tank_explosion,dwRetID,0);
		ScriptCommand(&set_car_hydraulics,dwRetID,0);
		ScriptCommand(&toggle_car_tires_vulnerable,dwRetID,0);
		
		//LinkToInterior(m_byteInterior);

		m_pVehicle = GamePool_Vehicle_GetAt(dwRetID);
		m_pEntity = (ENTITY_TYPE *)m_pVehicle; 
		m_dwGTAId = dwRetID;
		dwLastCreatedVehicleID = dwRetID;
		m_pVehicle->dwDoorsLocked = 0;
		m_bIsLocked = FALSE;
		
		Remove(); // They'll be added manually during pool processing.
		pGame->RemoveModel(iType);						
	}
	else if( (iType == TRAIN_PASSENGER_LOCO) || 
		(iType == TRAIN_FREIGHT_LOCO)) {

		// TRAIN LOCOMOTIVES

		if(iType == TRAIN_PASSENGER_LOCO) iType = 5;
		else if(iType == TRAIN_FREIGHT_LOCO) iType = 3;

		DWORD dwDirection=0;
		if(fRotation != 0.0f) {
			dwDirection = 1;
		}
		pGame->RequestModel(TRAIN_PASSENGER_LOCO);
		pGame->RequestModel(TRAIN_PASSENGER);
		pGame->RequestModel(TRAIN_FREIGHT_LOCO);
		pGame->RequestModel(TRAIN_FREIGHT);
		pGame->LoadRequestedModels();
		while(!pGame->IsModelLoaded(TRAIN_PASSENGER_LOCO)) Sleep(1);
		while(!pGame->IsModelLoaded(TRAIN_PASSENGER)) Sleep(1);
		while(!pGame->IsModelLoaded(TRAIN_FREIGHT_LOCO)) Sleep(1);
		while(!pGame->IsModelLoaded(TRAIN_FREIGHT)) Sleep(1);
	
		ScriptCommand(&create_train,iType,fPosX,fPosY,fPosZ,dwDirection,&dwRetID);

		m_pVehicle = GamePool_Vehicle_GetAt(dwRetID);
		m_pEntity = (ENTITY_TYPE *)m_pVehicle; 
		m_dwGTAId = dwRetID;
		dwLastCreatedVehicleID = dwRetID;

		GamePrepareTrain(m_pVehicle);
		//ScriptCommand(&set_train_flag, &dwRetID, 0);

		//pGame->RemoveModel(TRAIN_PASSENGER_LOCO);
		//pGame->RemoveModel(TRAIN_PASSENGER);
		//pGame->RemoveModel(TRAIN_FREIGHT_LOCO);
		//pGame->RemoveModel(TRAIN_FREIGHT);
	}
	else if((iType == TRAIN_PASSENGER) ||
			(iType == TRAIN_FREIGHT) ) {

		dwRetID = (((dwLastCreatedVehicleID >> 8) + 1) << 8) + 1; // holy shift
		m_pVehicle = GamePool_Vehicle_GetAt(dwRetID);
		m_pEntity = (ENTITY_TYPE *)m_pVehicle; 
		m_dwGTAId = dwRetID;
		///
		
		dwLastCreatedVehicleID = dwRetID;
		//ScriptCommand(&set_train_flag, &dwRetID, 0);
	}
		
	m_bIsInvulnerable = FALSE;
	m_byteObjectiveVehicle = 0;
	m_bSpecialMarkerEnabled = FALSE;
	m_dwMarkerID = 0;
	m_bHasBeenDriven = FALSE;
	m_dwTimeSinceLastDriven = GetTickCount();
	m_bDoorsLocked = FALSE;
}

//-----------------------------------------------------------
// DESTRUCTOR

CVehicle::~CVehicle() 
{
	m_pVehicle = GamePool_Vehicle_GetAt(m_dwGTAId);
	if(m_pVehicle) {
		if(m_dwMarkerID) {
			ScriptCommand(&disable_marker, m_dwMarkerID);
			m_dwMarkerID = 0;
		}
		ScriptCommand(&destroy_car,m_dwGTAId);
	}
}

//-----------------------------------------------------------

BOOL CVehicle::IsOccupied()
{
	if(m_pVehicle) {
		if(m_pVehicle->pDriver) return TRUE;
		if(m_pVehicle->pPassengers[0]) return TRUE;
		if(m_pVehicle->pPassengers[1]) return TRUE;
		if(m_pVehicle->pPassengers[2]) return TRUE;
		if(m_pVehicle->pPassengers[3]) return TRUE;
		if(m_pVehicle->pPassengers[4]) return TRUE;
		if(m_pVehicle->pPassengers[5]) return TRUE;
		if(m_pVehicle->pPassengers[6]) return TRUE;
	}
	return FALSE;
}

//-----------------------------------------------------------

void CVehicle::SetInvulnerable(BOOL bInv)
{
	if(!m_pVehicle) return;
	if(!GamePool_Vehicle_GetAt(m_dwGTAId)) return;

	if(bInv) {
		ScriptCommand(&set_car_immunities,m_dwGTAId,1,1,1,1,1);
		m_bIsInvulnerable = TRUE;
	} else { 
		ScriptCommand(&set_car_immunities,m_dwGTAId,0,0,0,0,0);
		m_bIsInvulnerable = FALSE;
	}
}
//-----------------------------------------------------------

void CVehicle::SetLockedState(int iLocked)
{
	if(!m_pVehicle) return;

	if(iLocked) {
		ScriptCommand(&lock_car,m_dwGTAId,1);
	} else {
		ScriptCommand(&lock_car,m_dwGTAId,0);
	}
}

//-----------------------------------------------------------

float CVehicle::GetHealth()
{	
	if(m_pVehicle) return m_pVehicle->fHealth;
	else return 0.0f;
}

//-----------------------------------------------------------

void CVehicle::SetHealth(float fHealth)
{	
	if(m_pVehicle) {
		m_pVehicle->fHealth = fHealth;
	}
}	

//-----------------------------------------------------------

void CVehicle::SetColor(int iColor1, int iColor2)
{
	if(m_pVehicle)  {
		ScriptCommand(&set_car_color,m_dwGTAId,iColor1,iColor2);
	}
}

//-----------------------------------------------------------
 
UINT CVehicle::GetVehicleSubtype()
{
	if(m_pVehicle) {
		if(m_pVehicle->entity.vtable == 0x871120) {
			return VEHICLE_SUBTYPE_CAR;
		}
		else if(m_pVehicle->entity.vtable == 0x8721A0) {
			return VEHICLE_SUBTYPE_BOAT;
		}
		else if(m_pVehicle->entity.vtable == 0x871360) {
			return VEHICLE_SUBTYPE_BIKE;
		}
		else if(m_pVehicle->entity.vtable == 0x871948) {
			return VEHICLE_SUBTYPE_PLANE;
		}
		else if(m_pVehicle->entity.vtable == 0x871680) {
			return VEHICLE_SUBTYPE_HELI;
		}
		else if(m_pVehicle->entity.vtable == 0x871528) {
			return VEHICLE_SUBTYPE_PUSHBIKE;
		}
	}
	return 0;
}

//-----------------------------------------------------------

BOOL CVehicle::HasSunk()
{	
	if(!m_pVehicle) return FALSE;

	return ScriptCommand(&has_car_sunk,m_dwGTAId);
}

//-----------------------------------------------------------

BOOL CVehicle::IsDriverLocalPlayer()
{
	if(m_pVehicle) {
		if((PED_TYPE *)m_pVehicle->pDriver == GamePool_FindPlayerPed()) {
			return TRUE;
		}
	}
	return FALSE;
}

//-----------------------------------------------------------

BOOL CVehicle::IsATrainPart()
{
	int nModel;
	if(m_pVehicle) {
		nModel = m_pVehicle->entity.nModelIndex;
		if(nModel == TRAIN_PASSENGER_LOCO) return TRUE;
		if(nModel == TRAIN_PASSENGER) return TRUE;
		if(nModel == TRAIN_FREIGHT_LOCO) return TRUE;
		if(nModel == TRAIN_FREIGHT) return TRUE;
	}
	return FALSE;
}

//-----------------------------------------------------------

void CVehicle::SetHydraThrusters(DWORD dwDirection)
{
	if(m_pVehicle) m_pVehicle->dwHydraThrusters = dwDirection; // 0x00 - 0x80 // byte
}

//-----------------------------------------------------------

DWORD CVehicle::GetHydraThrusters()
{
	if(m_pVehicle) return m_pVehicle->dwHydraThrusters;
	return 0UL;
}

//-----------------------------------------------------------

void CVehicle::ProcessMarkers()
{
	if(!m_pVehicle) return;

	if(m_byteObjectiveVehicle) {
		// SHOW ALWAYS
		if(!m_bSpecialMarkerEnabled) {
			if(m_dwMarkerID) {
				ScriptCommand(&disable_marker, m_dwMarkerID);
				m_dwMarkerID = 0;
			}
			ScriptCommand(&tie_marker_to_car, m_dwGTAId, 1, 3, &m_dwMarkerID);
			ScriptCommand(&set_marker_color,m_dwMarkerID,102);
			ScriptCommand(&show_on_radar,m_dwMarkerID,3);
			m_bSpecialMarkerEnabled = TRUE;
		}
		return;
	}

	// Disable the special marker if it has been deactivated
	if(!m_byteObjectiveVehicle && m_bSpecialMarkerEnabled) {
		if(m_dwMarkerID) {
			ScriptCommand(&disable_marker, m_dwMarkerID);
			m_bSpecialMarkerEnabled = FALSE;
			m_dwMarkerID = 0;
		}
	}

	// Add or remove car scanning markers.
	if(GetDistanceFromLocalPlayerPed() < CSCANNER_DISTANCE && !IsOccupied()) {
		// SHOW IT
		if(!m_dwMarkerID)  {
			ScriptCommand(&tie_marker_to_car, m_dwGTAId, 1, 2, &m_dwMarkerID);
			ScriptCommand(&set_marker_color,m_dwMarkerID,100);
		}	
	} 
	else if(IsOccupied() || GetDistanceFromLocalPlayerPed() >= CSCANNER_DISTANCE) {
		// REMOVE IT	
		if(m_dwMarkerID) {
			ScriptCommand(&disable_marker, m_dwMarkerID);
			m_dwMarkerID = 0;
		}
	}
}

//-----------------------------------------------------------

void CVehicle::SetDoorState(int iState)
{
	if(iState) {
		m_pVehicle->dwDoorsLocked = 2;
		m_bDoorsLocked = TRUE;
	} else {
		m_pVehicle->dwDoorsLocked = 0;
		m_bDoorsLocked = FALSE;
	}
}

//-----------------------------------------------------------

void CVehicle::UpdateLastDrivenTime()
{
	if(m_pVehicle) {
		if(m_pVehicle->pDriver) {
			m_bHasBeenDriven = TRUE;
			m_dwTimeSinceLastDriven = GetTickCount();
		}
	}
}

//-----------------------------------------------------------
// EOF