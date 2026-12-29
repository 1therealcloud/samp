/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: vehiclepool.cpp,v 1.10 2006/04/12 19:26:45 mike Exp $

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD3(vehiclepool,0)
#endif

//----------------------------------------------------

void CVehiclePool::UpdateLastVehicleID()
{
	int iLast = 0;
	for(int i = 0; i < MAX_VEHICLES; i++) {
		if(m_bVehicleSlotState[i]) iLast = i;
	}
	m_iLastVehicleID = iLast;
}

//----------------------------------------------------

CVehiclePool::CVehiclePool()
{
	// loop through and initialize all net players to null and slot states to false
	for (WORD i = 0; i != MAX_VEHICLES; i++)
	{
		m_bVehicleSlotState[i] = FALSE;
		m_pVehicles[i] = NULL;
		m_iVirtualWorld[i] = 0;
	}
	memset(m_byteModelCount,0,sizeof(m_byteModelCount));
	m_iLastVehicleID = 0;
}

//----------------------------------------------------

VEHICLEID CVehiclePool::New(int iVehicleType,
					   VECTOR * vecPos, float fRotation,
					   int iColor1, int iColor2, int iRespawnDelay)
{
	VEHICLEID VehicleID;

	if(iVehicleType < 400 || iVehicleType > 611) return 0xFFFF;

	for(VehicleID=1; VehicleID != MAX_VEHICLES; VehicleID++)
	{
		if(m_bVehicleSlotState[VehicleID] == FALSE) break;
	}

	if(VehicleID == MAX_VEHICLES) return 0xFFFF;		

	m_pVehicles[VehicleID] = new CVehicle(iVehicleType,vecPos,fRotation,iColor1,iColor2,iRespawnDelay);

	if(m_pVehicles[VehicleID])
	{
		m_byteModelCount[(BYTE)(iVehicleType - 400)]++;
		m_pVehicles[VehicleID]->SetID(VehicleID);
		m_bVehicleSlotState[VehicleID] = TRUE;
		m_iVirtualWorld[VehicleID] = 0;
		UpdateLastVehicleID();

		return VehicleID;
	}
	else
	{
		return 0xFFFF;
	}
}

//----------------------------------------------------

CVehiclePool::~CVehiclePool()
{	
	for(VEHICLEID VehicleID = 0; VehicleID != MAX_VEHICLES; VehicleID++) {
		Delete(VehicleID);
	}
}

//----------------------------------------------------

BOOL CVehiclePool::Delete(VEHICLEID VehicleID)
{
	if(!GetSlotState(VehicleID) || !m_pVehicles[VehicleID])
	{
		return FALSE; // Vehicle already deleted or not used.
	}

	BYTE byteModel = (BYTE)(m_pVehicles[VehicleID]->GetSpawnInfo()->iVehicleType - 400);
	m_byteModelCount[byteModel]--;
	m_bVehicleSlotState[VehicleID] = FALSE;
	delete m_pVehicles[VehicleID];
	m_pVehicles[VehicleID] = NULL;
	UpdateLastVehicleID();

	return TRUE;
}

//----------------------------------------------------

void CVehiclePool::Process(float fElapsedTime)
{
	int iLast = m_iLastVehicleID;
	for (int i=0; i<=iLast; i++)
	{
		if (GetSlotState(i) == TRUE)
		{
			GetAt(i)->Process(fElapsedTime);
		}
	}
}

//----------------------------------------------------

void CVehiclePool::SpawnForPlayer(VEHICLEID VehicleID, PLAYERID ForPlayerID)
{
	RakNet::BitStream bsVehicleSpawn;
	NEW_VEHICLE NewVehicle;

	if(!m_pVehicles[VehicleID]) return;
	CVehicle *pVehicle = m_pVehicles[VehicleID];

	if( (pVehicle->m_matWorld.up.X != 0.0f || pVehicle->m_matWorld.up.Y != 0.0f) &&
		pVehicle->m_SpawnInfo.iVehicleType != 537 && pVehicle->m_SpawnInfo.iVehicleType != 538 ) {
		NewVehicle.fRotation = (float)atan2((double)-pVehicle->m_matWorld.up.X, (double)pVehicle->m_matWorld.up.Y) * 180.0f / 3.1415927f;
		if(NewVehicle.fRotation < 0.0f) NewVehicle.fRotation += 360.0f;
		else if(NewVehicle.fRotation >= 360.0f) NewVehicle.fRotation -= 360.0f;
	} else {
		NewVehicle.fRotation = pVehicle->m_SpawnInfo.fRotation;
	}

	NewVehicle.VehicleID = VehicleID;
	NewVehicle.iVehicleType = pVehicle->m_SpawnInfo.iVehicleType;
	NewVehicle.vecPos.X = pVehicle->m_matWorld.pos.X;
	NewVehicle.vecPos.Y = pVehicle->m_matWorld.pos.Y;
	NewVehicle.vecPos.Z = pVehicle->m_matWorld.pos.Z;
	NewVehicle.byteColor1 = pVehicle->m_SpawnInfo.iColor1;
	NewVehicle.byteColor2 = pVehicle->m_SpawnInfo.iColor2;
	NewVehicle.fHealth = pVehicle->m_fHealth;
	NewVehicle.byteInterior = pVehicle->m_SpawnInfo.iInterior;
	NewVehicle.dwDoorDamageStatus = pVehicle->m_dwDoorDamageStatus;
	NewVehicle.dwPanelDamageStatus = pVehicle->m_dwPanelDamageStatus;
	NewVehicle.byteLightDamageStatus = pVehicle->m_byteLightDamageStatus;
	NewVehicle.byteTireDamageStatus = pVehicle->m_byteTireDamageStatus;
	NewVehicle.byteAddSiren = pVehicle->m_byteAddSiren;

	bsVehicleSpawn.Write((char *)&NewVehicle, sizeof(NEW_VEHICLE));
	bsVehicleSpawn.Write((char *)&pVehicle->m_CarModInfo, sizeof(CAR_MOD_INFO));
	pNetGame->SendRPC(RPC_ScrWorldVehicleAdd, &bsVehicleSpawn, ForPlayerID, 2);

	if(strlen(pVehicle->m_szNumberPlate)) {
		RakNet::BitStream bsPlate;
		BYTE byteLen = strlen(pVehicle->m_szNumberPlate);
		bsPlate.Write(VehicleID);
		bsPlate.Write(byteLen);
		bsPlate.Write(pVehicle->m_szNumberPlate, byteLen);
		pNetGame->SendRPC(RPC_ScrSetNumberPlate, &bsPlate, ForPlayerID, 2);
	}

	if(pVehicle->HasParams()) {
		VEHICLE_PARAMS_EX *pParams = pVehicle->GetParams();
		RakNet::BitStream bsParams;
		bsParams.Write(VehicleID);
		bsParams.Write((char *)pParams, sizeof(VEHICLE_PARAMS_EX));
		pNetGame->SendRPC(RPC_ScrSetVehicleParamsEx, &bsParams, ForPlayerID, 2);
	}
}

//----------------------------------------------------

int CVehiclePool::GetModelsUsed()
{
	int iCount = 0;
	for(int i = 0; i != 212; i++) {
		if(m_byteModelCount[i] > 0) iCount++;
	}
	return iCount;
}

//----------------------------------------------------

void CVehiclePool::DestroyForPlayer(VEHICLEID VehicleID, PLAYERID ForPlayerID)
{
	RakNet::BitStream bsData;
	bsData.Write(VehicleID);
	pNetGame->SendRPC(RPC_ScrWorldVehicleRemove, &bsData, ForPlayerID, 2);
}

//----------------------------------------------------

void CVehiclePool::SetVehicleVirtualWorld(VEHICLEID VehicleID, int iVirtualWorld)
{
	if (!GetSlotState(VehicleID)) return;
	m_iVirtualWorld[VehicleID] = iVirtualWorld;
}

//----------------------------------------------------

PLAYERID CVehiclePool::GetClosestPlayer(VEHICLEID VehicleID)
{
	float fDistance;
	PLAYERID ClosestID = INVALID_PLAYER_ID;
	CPlayerPool *pPlayerPool;
	pPlayerPool = pNetGame->GetPlayerPool();

	if(!GetSlotState(VehicleID)) return INVALID_PLAYER_ID;
	if(!pPlayerPool) return INVALID_PLAYER_ID;

	float fClosest = 100000.0f;
	int iLast = pPlayerPool->GetLastPlayerID();
	for(PLAYERID i = 0; i <= iLast; ++i)
	{
		if(pPlayerPool->GetSlotState(i) && !pPlayerPool->IsNPC(i))
		{
			CPlayer *pPlayer = pPlayerPool->GetAt(i);
			if(pPlayer->IsActive() && pPlayer->IsVehicleStreamedIn(VehicleID))
			{
				fDistance = pPlayer->GetDistance(m_pVehicles[VehicleID]->m_vecPos.X, m_pVehicles[VehicleID]->m_vecPos.Y, m_pVehicles[VehicleID]->m_vecPos.Z);
				if(fDistance < fClosest)
				{
					fClosest = fDistance;
					ClosestID = i;
				}
			}
		}
	}
	return ClosestID;
}

//----------------------------------------------------

	
//----------------------------------------------------
