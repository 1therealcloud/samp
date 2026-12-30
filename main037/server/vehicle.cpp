/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: vehicle.cpp,v 1.5 2006/05/07 15:35:32 kyeman Exp $

*/

#include "main.h"
#include "vehmods.h"
extern CNetGame *pNetGame;


//----------------------------------------------------------

CVehicle::CVehicle( int iModel, VECTOR *vecPos,
				    float fRotation, int iColor1,
				    int iColor2, int iRespawnDelay)
{
	// Store the spawn info.
	m_SpawnInfo.iVehicleType = iModel;
	m_SpawnInfo.fRotation = fRotation;
	m_SpawnInfo.vecPos.X = vecPos->X;
	m_SpawnInfo.vecPos.Y = vecPos->Y;
	m_SpawnInfo.vecPos.Z = vecPos->Z;
	m_SpawnInfo.iColor1 = iColor1;
	m_SpawnInfo.iColor2 = iColor2;
	m_SpawnInfo.iRespawnDelay = iRespawnDelay;
	m_SpawnInfo.iInterior = 0;

	m_vecPos.X = vecPos->X;
	m_vecPos.Y = vecPos->Y;
	m_vecPos.Z = vecPos->Z;

	m_bHasBeenOccupied = false;
	m_iLastRespawnedTick = pNetGame->GetTime();

	// Set the initial pos to spawn pos.
	memset(&m_matWorld,0,sizeof(MATRIX4X4));
	m_matWorld.pos.X = m_SpawnInfo.vecPos.X;
	m_matWorld.pos.Y = m_SpawnInfo.vecPos.Y;
	m_matWorld.pos.Z = m_SpawnInfo.vecPos.Z;

	memset(&m_vecMoveSpeed,0,sizeof(VECTOR));
	memset(&m_vecTurnSpeed,0,sizeof(VECTOR));
	memset(&m_CarModInfo,  0,sizeof(CAR_MOD_INFO));
	m_CarModInfo.iColor0 = -1;
	m_CarModInfo.iColor1 = -1;
	memset(&m_szNumberPlate[0],0,sizeof(m_szNumberPlate));

	m_bIsActive = TRUE;
	m_bIsWasted = FALSE;
	m_DriverID = INVALID_PLAYER_ID;
	m_fHealth = 1000.0f;
	m_dwDoorDamageStatus = 0;
	m_dwPanelDamageStatus = 0;
	m_byteLightDamageStatus = 0;
	m_byteTireDamageStatus = 0;
	m_bDeathHasBeenNotified = false;
	m_TrailerID = 0;
	m_bDead = false;
	m_KillerID = INVALID_PLAYER_ID;
	m_Params.cAlarm = -1;
	m_Params.cBonnet = -1;
	m_Params.cBoot = -1;
	m_Params.cDoors = -1;
	m_Params.cEngine = -1;
	m_Params.cLights = -1;
	m_Params.cObjective = -1;
	m_Params.cSiren = -1;
	m_Params.cCarDoor[0] = -1;
	m_Params.cCarDoor[1] = -1;
	m_Params.cCarDoor[2] = -1;
	m_Params.cCarDoor[3] = -1;
	m_Params.cCarWindow[0] = -1;
	m_Params.cCarWindow[1] = -1;
	m_Params.cCarWindow[2] = -1;
	m_Params.cCarWindow[3] = -1;
	m_byteAddSiren = 0;
	m_byteSirenState = 0;
}

//----------------------------------------------------

CVehicle::~CVehicle()
{
	if(pNetGame && pNetGame->GetPlayerPool()) {
		pNetGame->GetPlayerPool()->StreamVehicleOutForAll(m_VehicleID);
	}
}

//----------------------------------------------------
// Updates our stored data structures for this
// network vehicle.

void CVehicle::Update(PLAYERID PlayerID, MATRIX4X4 * matWorld, float fHealth, VEHICLEID TrailerID, bool bOccupied)
{
	// ignore the players that don't have this vehicle
	if(PlayerID != INVALID_PLAYER_ID) {
		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(!pPlayerPool) return;
		CPlayer *pPlayer = pPlayerPool->GetAt(PlayerID);
		if(!pPlayer || !pPlayer->IsVehicleStreamedIn(m_VehicleID)) return;
	}

	m_DriverID = PlayerID;
	memcpy(&m_matWorld,matWorld,sizeof(MATRIX4X4));
	m_vecPos.X = m_matWorld.pos.X;
	m_vecPos.Y = m_matWorld.pos.Y;
	m_vecPos.Z = m_matWorld.pos.Z;

	if(bOccupied) {
		m_fHealth = fHealth;
		m_bHasBeenOccupied = true;
		m_iLastSeenOccupiedTick = pNetGame->GetTime();
	}

	if(TrailerID && TrailerID != 0xFFFF && TrailerID < MAX_VEHICLES) {
		m_TrailerID = TrailerID;
	} else {
		m_TrailerID = 0;
	}

	if(m_fHealth <= 0.0f) {
		m_bDead = true;
		m_KillerID = PlayerID;
	}
}

//----------------------------------------------------------

BOOL CVehicle::IsOccupied()
{
	CPlayer *pPlayer;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return FALSE;

	// find drivers or passengers of this vehicle
	int iLast = pPlayerPool->GetLastPlayerID();
	for(int x = 0; x <= iLast; x++) {
		if(pPlayerPool->GetSlotState(x)) {
			pPlayer = pPlayerPool->GetAt(x);

			if( pPlayer && (pPlayer->m_VehicleID == m_VehicleID) &&
				 (pPlayer->GetState() == PLAYER_STATE_DRIVER ||
				 pPlayer->GetState() == PLAYER_STATE_PASSENGER) ) {
					 return TRUE;
			}
		}
	}

	return FALSE;
}

//----------------------------------------------------------

BOOL CVehicle::HasDriver()
{
	CPlayer *pPlayer;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return FALSE;

	int iLast = pPlayerPool->GetLastPlayerID();
	for(int x = 0; x <= iLast; x++) {
		if(pPlayerPool->GetSlotState(x)) {
			pPlayer = pPlayerPool->GetAt(x);

			if( pPlayer && (pPlayer->m_VehicleID == m_VehicleID) &&
				 pPlayer->GetState() == PLAYER_STATE_DRIVER ) {
					 return TRUE;
			}
		}
	}

	return FALSE;
}

//----------------------------------------------------------

bool CVehicle::IsATrainPart()
{
	int nModel = m_SpawnInfo.iVehicleType;

	if(nModel == TRAIN_FREIGHT_LOCO) return true;
	if(nModel == TRAIN_FREIGHT) return true;
	if(nModel == TRAIN_PASSENGER_LOCO) return true;
	if(nModel == TRAIN_PASSENGER) return true;
	if(nModel == TRAIN_TRAM) return true;

	return false;
}

//----------------------------------------------------------

bool CVehicle::IsATrainLoco()
{
	int nModel = m_SpawnInfo.iVehicleType;

	if(nModel == TRAIN_FREIGHT_LOCO) return true;
	if(nModel == TRAIN_PASSENGER_LOCO) return true;

	return false;
}

//----------------------------------------------------------

void CVehicle::CheckForIdleRespawn()
{	
	// can't respawn an idle train or train part
	if(IsATrainPart()) return;

	if( (pNetGame->GetTime() - m_iLastRespawnedTick) < 10000 ) {
		// We should wait at least 10 seconds after the last
		// respawn before checking. Come back later.
		return;
	}

	if(!IsOccupied()) {
		if( m_bHasBeenOccupied &&
			(pNetGame->GetTime() - m_iLastSeenOccupiedTick) >= m_SpawnInfo.iRespawnDelay ) {
			//printf("Respawning idle vehicle %u\n",m_VehicleID);
			Respawn();
		}
	}
}

//----------------------------------------------------------

void CVehicle::Process(float fElapsedTime)
{
	// Check for an idle vehicle.. but don't do this
	// every ::Process because it would be too CPU intensive.
	if(!m_bDeathHasBeenNotified && m_SpawnInfo.iRespawnDelay > 0 && ((rand() % 20) == 0)) {
		CheckForIdleRespawn();
		return;
	}
	
	// we'll check for a dead vehicle.
	if(m_bDead)
	{
		if (!m_bDeathHasBeenNotified)
		{
			m_bDeathHasBeenNotified = true;

			if(pNetGame->GetGameMode() && pNetGame->GetFilterScripts()) {
				pNetGame->GetFilterScripts()->OnVehicleDeath(m_VehicleID, m_KillerID);
				pNetGame->GetGameMode()->OnVehicleDeath(m_VehicleID, m_KillerID);
			}
			m_iLastSeenOccupiedTick = pNetGame->GetTime();
		}
		if(!(rand() % 20) && pNetGame->GetTime() - m_iLastSeenOccupiedTick > 10000)
		{
			Respawn();
		}
	}
}

//----------------------------------------------------------

void CVehicle::Respawn()
{
	memset(&m_matWorld,0,sizeof(MATRIX4X4));
	memset(&m_vecMoveSpeed,0,sizeof(VECTOR));
	memset(&m_vecTurnSpeed,0,sizeof(VECTOR));
	memset(&m_CarModInfo,0,sizeof(CAR_MOD_INFO));
	m_CarModInfo.iColor0 = -1;
	m_CarModInfo.iColor1 = -1;
	m_matWorld.pos.X = m_SpawnInfo.vecPos.X;
	m_matWorld.pos.Y = m_SpawnInfo.vecPos.Y;
	m_matWorld.pos.Z = m_SpawnInfo.vecPos.Z;
	m_vecPos.X = m_SpawnInfo.vecPos.X;
	m_vecPos.Y = m_SpawnInfo.vecPos.Y;
	m_vecPos.Z = m_SpawnInfo.vecPos.Z;
				
	m_fHealth = 1000.0f;
	m_dwDoorDamageStatus = 0;
	m_dwPanelDamageStatus = 0;
	m_byteLightDamageStatus = 0;
	m_byteTireDamageStatus = 0;
	m_bDead = false;
	m_bDeathHasBeenNotified = false;
	m_bHasBeenOccupied = false;
	m_iLastRespawnedTick = pNetGame->GetTime();
	m_iLastSeenOccupiedTick = pNetGame->GetTime();

	m_Params.cAlarm = -1;
	m_Params.cBonnet = -1;
	m_Params.cBoot = -1;
	m_Params.cDoors = -1;
	m_Params.cEngine = -1;
	m_Params.cLights = -1;
	m_Params.cObjective = -1;
	m_Params.cSiren = -1;
	m_Params.cCarDoor[0] = -1;
	m_Params.cCarDoor[1] = -1;
	m_Params.cCarDoor[2] = -1;
	m_Params.cCarDoor[3] = -1;
	m_Params.cCarWindow[0] = -1;
	m_Params.cCarWindow[1] = -1;
	m_Params.cCarWindow[2] = -1;
	m_Params.cCarWindow[3] = -1;

	if(pNetGame->GetPlayerPool()) pNetGame->GetPlayerPool()->StreamVehicleOutForAll(m_VehicleID);

	if(pNetGame->GetFilterScripts() && pNetGame->GetGameMode()) {
		pNetGame->GetFilterScripts()->OnVehicleSpawn(m_VehicleID);
		pNetGame->GetGameMode()->OnVehicleSpawn(m_VehicleID);
	}
}

//----------------------------------------------------------

void CVehicle::SetHealth(float fHealth)
{
	RakNet::BitStream bsReturn;
	bsReturn.Write(m_VehicleID);
	bsReturn.Write(fHealth);
	pNetGame->BroadcastVehicleRPC(RPC_ScrSetVehicleHealth, &bsReturn, m_VehicleID, INVALID_PLAYER_ID);
	m_fHealth = fHealth;
}

//----------------------------------------------------------

void CVehicle::SetNumberPlate(PCHAR Plate)
{
	if(!Plate) {
		memset(m_szNumberPlate, 0, 32);
		return;
	}
	if(strlen(Plate) > 32) return;
	strcpy(m_szNumberPlate, Plate);
}

//----------------------------------------------------------

float CVehicle::GetDistance(float fX, float fY, float fZ)
{
	float fSX = m_vecPos.X - fX;
	float fSY = m_vecPos.Y - fY;
	float fSZ = m_vecPos.Z - fZ;
	return (float)sqrt(fSX * fSX + fSY * fSY + fSZ * fSZ);
}

//----------------------------------------------------------

float CVehicle::GetDistanceSquared(float fX, float fY, float fZ)
{
	float fSX = m_vecPos.X - fX;
	float fSY = m_vecPos.Y - fY;
	float fSZ = m_vecPos.Z - fZ;
	return fSX * fSX + fSY * fSY + fSZ * fSZ;
}

//----------------------------------------------------------

float CVehicle::GetDistanceSquared(float fX, float fY)
{
	float fSX = m_vecPos.X - fX;
	float fSY = m_vecPos.Y - fY;
	return fSX * fSX + fSY * fSY;
}

//----------------------------------------------------------

void CVehicle::SetPosition(PLAYERID ForPlayerID, float fX, float fY, float fZ)
{
	RakNet::BitStream bsData;
	bsData.Write(m_VehicleID);
	bsData.Write(fX);
	bsData.Write(fY);
	bsData.Write(fZ);
	pNetGame->SendRPC(RPC_ScrSetVehiclePosition, &bsData, ForPlayerID, 2);
}

//----------------------------------------------------------

void CVehicle::SetDamageStatus(PLAYERID PlayerID, DWORD dwPanels, DWORD dwDoors, BYTE byteLights, BYTE byteTires)
{
	m_dwDoorDamageStatus = dwDoors;
	m_dwPanelDamageStatus = dwPanels;
	m_byteLightDamageStatus = byteLights;
	m_byteTireDamageStatus = byteTires;

	RakNet::BitStream bsData;
	bsData.Write(m_VehicleID);
	bsData.Write(m_dwPanelDamageStatus);
	bsData.Write(m_dwDoorDamageStatus);
	bsData.Write(m_byteLightDamageStatus);
	bsData.Write(m_byteTireDamageStatus);

	if(PlayerID != INVALID_PLAYER_ID) {
		CGameMode *pGameMode = pNetGame->GetGameMode();
		CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
		if(pGameMode && pFilterScripts) {
			pFilterScripts->OnVehicleDamageStatusUpdate(m_VehicleID, PlayerID);
			pGameMode->OnVehicleDamageStatusUpdate(m_VehicleID, PlayerID);
		}
	}

	pNetGame->BroadcastVehicleRPC(RPC_DamageVehicle, &bsData, m_VehicleID, PlayerID);
}

//----------------------------------------------------------

void CVehicle::Repair()
{
	SetHealth(1000.0f);
	SetDamageStatus(INVALID_PLAYER_ID, 0, 0, 0, 0);
	m_Params.cBonnet = 0;
	m_Params.cBoot = 0;
	ResetWindows();
}

//----------------------------------------------------------

bool CVehicle::AddComponent(PLAYERID PlayerID, WORD wComponentID)
{
	if(wComponentID < 1000 || wComponentID > 1193) return false;

	BYTE byteComponent = (BYTE)(wComponentID - 1000);
	BYTE byteModel = (BYTE)(m_SpawnInfo.iVehicleType - 400);
	if(c_byteVehMods[byteComponent] != NOV && c_byteVehMods[byteComponent] != byteModel) return false;

	if(PlayerID != INVALID_PLAYER_ID) {
		CGameMode *pGameMode = pNetGame->GetGameMode();
		CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
		if(!pGameMode || !pFilterScripts) return false;

		if( !pGameMode->OnVehicleMod(PlayerID, m_VehicleID, wComponentID) ||
			!pFilterScripts->OnVehicleMod(PlayerID, m_VehicleID, wComponentID) ) {
			// the scripts don't want it, take it off again
			RakNet::BitStream bsData;
			bsData.Write(m_VehicleID);
			bsData.Write(wComponentID);
			pNetGame->SendRPC(RPC_ScrMoveVehicleComponent, &bsData, PlayerID, 2);
			return false;
		}
	}

	BYTE byteSlot = c_byteVehModSlots[byteComponent];
	if(byteSlot == 8) return false;
	m_CarModInfo.byteModSlots[byteSlot] = byteComponent + 1;

	RakNet::BitStream bsData;
	DWORD dwVehicleID = m_VehicleID;
	DWORD dwComponentID = wComponentID;
	bsData.Write(PlayerID);
	bsData.Write((int)EVENT_TYPE_CARCOMPONENT);
	bsData.Write(dwVehicleID);
	bsData.Write(dwComponentID);
	bsData.Write((int)0);
	pNetGame->BroadcastVehicleRPC(RPC_ScmEvent, &bsData, m_VehicleID, PlayerID);
	return true;
}

//----------------------------------------------------------

void CVehicle::RemoveComponent(PLAYERID PlayerID, WORD wComponentID)
{
	if(wComponentID < 1000 || wComponentID > 1193) return;

	BYTE byteComponent = (BYTE)(wComponentID - 1000);
	BYTE byteSlot = c_byteVehModSlots[byteComponent];
	if(m_CarModInfo.byteModSlots[byteSlot] && m_CarModInfo.byteModSlots[byteSlot] - 1 == byteComponent) {
		RakNet::BitStream bsData;
		bsData.Write(m_VehicleID);
		bsData.Write(wComponentID);
		pNetGame->BroadcastVehicleRPC(RPC_ScrMoveVehicleComponent, &bsData, m_VehicleID, PlayerID);
		m_CarModInfo.byteModSlots[byteSlot] = 0;
	}
}

//----------------------------------------------------------

void CVehicle::SetPaintjob(PLAYERID PlayerID, BYTE bytePaintjob)
{
	if(PlayerID != INVALID_PLAYER_ID) {
		CGameMode *pGameMode = pNetGame->GetGameMode();
		CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
		if(!pGameMode || !pFilterScripts) return;
		if(!pGameMode->OnVehiclePaintjob(PlayerID, m_VehicleID, bytePaintjob)) return;
		if(!pFilterScripts->OnVehiclePaintjob(PlayerID, m_VehicleID, bytePaintjob)) return;
	}

	m_CarModInfo.bytePaintJob = bytePaintjob + 1;

	RakNet::BitStream bsData;
	DWORD dwVehicleID = m_VehicleID;
	DWORD dwPaintjob = bytePaintjob;
	bsData.Write(PlayerID);
	bsData.Write((int)EVENT_TYPE_PAINTJOB);
	bsData.Write(dwVehicleID);
	bsData.Write(dwPaintjob);
	bsData.Write((int)0);
	pNetGame->BroadcastVehicleRPC(RPC_ScmEvent, &bsData, m_VehicleID, PlayerID);
}

//----------------------------------------------------------

void CVehicle::SetColor(PLAYERID PlayerID, int iColor1, int iColor2)
{
	if(PlayerID != INVALID_PLAYER_ID) {
		CGameMode *pGameMode = pNetGame->GetGameMode();
		CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
		if(!pGameMode || !pFilterScripts) return;
		if(!pGameMode->OnVehicleRespray(PlayerID, m_VehicleID, iColor1, iColor2)) return;
		if(!pFilterScripts->OnVehicleRespray(PlayerID, m_VehicleID, iColor1, iColor2)) return;
	}

	m_CarModInfo.iColor0 = iColor1;
	m_CarModInfo.iColor1 = iColor2;

	RakNet::BitStream bsData;
	DWORD dwVehicleID = m_VehicleID;
	bsData.Write(PlayerID);
	bsData.Write((int)EVENT_TYPE_CARCOLOR);
	bsData.Write(dwVehicleID);
	bsData.Write(iColor1);
	bsData.Write(iColor2);
	pNetGame->BroadcastVehicleRPC(RPC_ScmEvent, &bsData, m_VehicleID, PlayerID);
}

//----------------------------------------------------------

bool CVehicle::IsModified()
{
	for(int i = 0; i < 14; i++) {
		if(m_CarModInfo.byteModSlots[i]) return true;
	}
	if(m_CarModInfo.bytePaintJob) return true;
	if(m_CarModInfo.iColor0 >= 0 && m_CarModInfo.iColor0 != m_SpawnInfo.iColor1) return true;
	if(m_CarModInfo.iColor1 >= 0 && m_CarModInfo.iColor1 != m_SpawnInfo.iColor2) return true;
	return false;
}

//----------------------------------------------------------

void CVehicle::SetParams(VEHICLE_PARAMS_EX *pParams)
{
	memcpy(&m_Params, pParams, sizeof(VEHICLE_PARAMS_EX));

	RakNet::BitStream bsData;
	bsData.Write(m_VehicleID);
	bsData.Write((char *)&m_Params, sizeof(VEHICLE_PARAMS_EX));
	pNetGame->BroadcastVehicleRPC(RPC_ScrSetVehicleParamsEx, &bsData, m_VehicleID, INVALID_PLAYER_ID);
}

//----------------------------------------------------------

VEHICLE_PARAMS_EX * CVehicle::GetParams()
{
	return &m_Params;
}

//----------------------------------------------------------

bool CVehicle::HasParams()
{
	if(m_Params.cAlarm != -1) return true;
	if(m_Params.cBonnet != -1) return true;
	if(m_Params.cBoot != -1) return true;
	if(m_Params.cDoors != -1) return true;
	if(m_Params.cEngine != -1) return true;
	if(m_Params.cLights != -1) return true;
	if(m_Params.cObjective != -1) return true;
	if(m_Params.cSiren != -1) return true;
	if(m_Params.cCarDoor[0] != -1) return true;
	if(m_Params.cCarDoor[1] != -1) return true;
	if(m_Params.cCarDoor[2] != -1) return true;
	if(m_Params.cCarDoor[3] != -1) return true;
	if(m_Params.cCarWindow[0] != -1) return true;
	if(m_Params.cCarWindow[1] != -1) return true;
	if(m_Params.cCarWindow[2] != -1) return true;
	if(m_Params.cCarWindow[3] != -1) return true;
	return false;
}

//----------------------------------------------------------

void CVehicle::AddSiren()
{
	m_byteAddSiren = 1;
}

//----------------------------------------------------------

void CVehicle::SetSirenState(PLAYERID PlayerID, BYTE byteSirenState)
{
	if(byteSirenState == m_byteSirenState) return;

	m_byteSirenState = byteSirenState;
	m_Params.cSiren = byteSirenState != 0;

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
	if(pGameMode && pFilterScripts) {
		if(!pFilterScripts->OnVehicleSirenStateChange(PlayerID, m_VehicleID, m_byteSirenState)) {
			pGameMode->OnVehicleSirenStateChange(PlayerID, m_VehicleID, m_byteSirenState);
		}
	}
}

//----------------------------------------------------------

BYTE CVehicle::GetSirenState()
{
	return m_byteSirenState;
}

//----------------------------------------------------------

void CVehicle::ResetWindows()
{
	m_Params.cCarDoor[0] = -1;
	m_Params.cCarDoor[1] = -1;
	m_Params.cCarDoor[2] = -1;
	m_Params.cCarDoor[3] = -1;
}

//----------------------------------------------------------
