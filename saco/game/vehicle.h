//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: vehicle.h,v 1.12 2006/03/20 17:44:20 kyeman Exp $
//
//----------------------------------------------------------

#pragma once

#include "game.h"
#include "entity.h"

//-----------------------------------------------------------

enum eLandingGearState 
{
	LGS_CHANGING = 0,
	LGS_UP = 1,
	LGS_DOWN = 2,
};

class CVehicle : public CEntity
{
public:

	CVehicle( int iType, float fPosX, float fPosY, float fPosZ, float fRotation = 0.0f);
	~CVehicle();



	void  ProcessMarkers();

	void  SetLockedState(int iLocked);
	UINT  GetVehicleSubtype();

	float GetHealth();
	void  SetHealth(float fHealth);
	void  SetColor(int iColor1, int iColor2);

	BOOL  HasSunk();
	BOOL  IsDriverLocalPlayer();
	BOOL  IsATrainPart();

	void  SetHydraThrusters(DWORD dwDirection);
	DWORD GetHydraThrusters();





	void	SetInvulnerable(BOOL bInv);
	BOOL	IsInvulnerable() { return m_bIsInvulnerable; };
	void	SetDoorState(int iState);

	BOOL	IsOccupied();
	void	UpdateLastDrivenTime();
	
	DWORD			m_dwMarkerID;
	VEHICLE_TYPE	*m_pVehicle;
	BOOL			m_bIsInvulnerable;
	BOOL			m_bIsLocked;
	BOOL			m_bDoorsLocked;
	BYTE			m_byteObjectiveVehicle; // Is this a special objective vehicle? 0/1
	BOOL			m_bSpecialMarkerEnabled;
	DWORD			m_dwTimeSinceLastDriven;
	BOOL			m_bHasBeenDriven;
};

//-----------------------------------------------------------
