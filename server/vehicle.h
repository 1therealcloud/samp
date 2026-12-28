/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

	file:
		vehicle.h
	desc:
		Vehicle handling header file.

    Version: $Id: vehicle.h,v 1.3 2006/04/12 19:26:45 mike Exp $

*/

#ifndef SAMPSRV_VEHICLE_H
#define SAMPSRV_VEHICLE_H

#pragma pack(1)
typedef struct _VEHICLE_SPAWN_INFO
{
	int iVehicleType;
	VECTOR vecPos;
	float fRotation;
	int iColor1;
	int iColor2;
	int iRespawnDelay;
	int iInterior;
} VEHICLE_SPAWN_INFO;

#pragma pack(1)
typedef struct _CAR_MOD_INFO
{
	BYTE byteCarMod0;
	BYTE byteCarMod1;
	BYTE byteCarMod2;
	BYTE byteCarMod3;
	BYTE byteCarMod4;
	BYTE byteCarMod5;
	BYTE byteCarMod6;
	BYTE byteCarMod7;
	BYTE byteCarMod8;
	BYTE byteCarMod9;
	BYTE byteCarMod10;
	BYTE byteCarMod11;
	BYTE byteCarMod12;
	BYTE byteCarMod13;
	BYTE bytePaintJob;
	int iColor0;
	int iColor1;
} CAR_MOD_INFO;

// -1: not set by the script
#pragma pack(1)
typedef struct _VEHICLE_PARAMS_EX
{
	char cEngine;
	char cLights;
	char cAlarm;
	char cDoors;
	char cBonnet;
	char cBoot;
	char cObjective;
	char cSiren;
	char cCarDoor[4];
	char cCarWindow[4];
} VEHICLE_PARAMS_EX;

#pragma pack(1)
typedef struct _NEW_VEHICLE
{
	VEHICLEID VehicleID;
	int iVehicleType;
	VECTOR vecPos;
	float fRotation;
	BYTE byteColor1;
	BYTE byteColor2;
	float fHealth;
	BYTE byteInterior;
	DWORD dwDoorDamageStatus;
	DWORD dwPanelDamageStatus;
	BYTE byteLightDamageStatus;
	BYTE byteTireDamageStatus;
	BYTE byteAddSiren;
} NEW_VEHICLE;

//----------------------------------------------------

#pragma pack(1)
#define TRAIN_PASSENGER_LOCO			537
#define TRAIN_FREIGHT_LOCO				538
#define TRAIN_PASSENGER					569
#define TRAIN_FREIGHT					570
#define TRAIN_TRAM						449

class CVehicle
{
public:

	VECTOR					m_vecPos;
	MATRIX4X4				m_matWorld;
	VECTOR					m_vecMoveSpeed;
	VECTOR					m_vecTurnSpeed;
	VEHICLEID				m_VehicleID;
	VEHICLEID				m_TrailerID;
	VEHICLEID				m_CabID;
	PLAYERID				m_DriverID;
	PLAYERID				m_Passengers[7];
	BOOL					m_bIsActive;
	BOOL					m_bIsWasted;
	VEHICLE_SPAWN_INFO		m_SpawnInfo;
	float					m_fHealth;
	DWORD					m_dwDoorDamageStatus;
	DWORD					m_dwPanelDamageStatus;
	BYTE					m_byteLightDamageStatus;
	BYTE					m_byteTireDamageStatus;
	bool					m_bDead;
	PLAYERID				m_KillerID;
	CAR_MOD_INFO			m_CarModInfo;
	CHAR					m_szNumberPlate[33];
	VEHICLE_PARAMS_EX		m_Params;
	bool					m_bDeathHasBeenNotified;
	bool					m_bHasBeenOccupied;
	int						m_iLastSeenOccupiedTick;
	int						m_iLastRespawnedTick;
	BYTE					m_byteAddSiren;
	BYTE					m_byteSirenState;

	void Process(float fElapsedTime);

	CVehicle(int iModel,VECTOR *vecPos,float fRotation,int iColor1,int iColor2, int iRespawnTime);
	~CVehicle();

	BOOL IsActive() { return m_bIsActive; };
	BOOL IsWasted() { return m_bIsWasted; };

	void SetID(VEHICLEID VehicleID) { m_VehicleID = VehicleID; };
	void SetCab(VEHICLEID VehicleID) { m_CabID = VehicleID; };
	VEHICLE_SPAWN_INFO * GetSpawnInfo() { return &m_SpawnInfo; };

	void SetVehicleInterior(int iIntSet) { m_SpawnInfo.iInterior = iIntSet; };
	void SetDead() { m_bDead = true; }; // Respawns due to death in ~10s
	void SetHealth(float fHealth);
	void SetPosition(PLAYERID ForPlayerID, float fX, float fY, float fZ);
	void SetNumberPlate(PCHAR Plate);
	void SetDamageStatus(PLAYERID PlayerID, DWORD dwPanels, DWORD dwDoors, BYTE byteLights, BYTE byteTires);
	void Repair();
	bool AddComponent(PLAYERID PlayerID, WORD wComponentID);
	void RemoveComponent(PLAYERID PlayerID, WORD wComponentID);
	void CheckForIdleRespawn();
	void Respawn();
	BOOL IsOccupied();
	BOOL HasDriver();
	bool IsATrainPart();
	bool IsATrainLoco();

	float GetDistance(float fX, float fY, float fZ);
	float GetDistanceSquared(float fX, float fY, float fZ);
	float GetDistanceSquared(float fX, float fY);

	VEHICLE_PARAMS_EX * GetParams();
	bool HasParams();
	void AddSiren();
	void SetSirenState(PLAYERID PlayerID, BYTE byteSirenState);
	BYTE GetSirenState();
	void ResetWindows();
	void SetPaintjob(PLAYERID PlayerID, BYTE bytePaintjob);
	void SetColor(PLAYERID PlayerID, int iColor1, int iColor2);
	bool IsModified();
	void SetParams(VEHICLE_PARAMS_EX *pParams);

	void Update(PLAYERID PlayerID, MATRIX4X4 * matWorld, float fHealth, VEHICLEID TrailerID, bool bOccupied);
};

#endif
