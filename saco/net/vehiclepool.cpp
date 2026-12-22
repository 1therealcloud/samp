//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: vehiclepool.cpp,v 1.29 2006/05/07 17:32:29 kyeman Exp $
//
//----------------------------------------------------------

#include "../main.h"
#include "../game/util.h"

extern CNetGame *pNetGame;
extern CGame *pGame;
extern CChatWindow *pChatWindow;
//----------------------------------------------------

CVehiclePool::CVehiclePool()
{
	// loop through and initialize all vehicle properties to 0
	for(BYTE byteVehicleID = 0; byteVehicleID < MAX_VEHICLES; byteVehicleID++) {
		m_bVehicleSlotState[byteVehicleID] = FALSE;
		m_pVehicles[byteVehicleID] = NULL;
		m_pGTAVehicles[byteVehicleID] = NULL;
			}
}

//----------------------------------------------------

CVehiclePool::~CVehiclePool()
{
	for(BYTE byteVehicleID = 0; byteVehicleID < MAX_VEHICLES; byteVehicleID++) {
		Delete(byteVehicleID);
	}
}

//----------------------------------------------------

BOOL CVehiclePool::New( BYTE byteVehicleID, int iVehicleType,
					    VECTOR * vecPos, float fRotation,
					    int iColor1, int iColor2,
					    VECTOR * vecSpawnPos, float fSpawnRotation,
						int iRespawnDelay )
{
	memset(&m_SpawnInfo[byteVehicleID],0,sizeof(VEHICLE_SPAWN_INFO));

	// Setup the spawninfo for the next respawn.
	m_SpawnInfo[byteVehicleID].iVehicleType = iVehicleType;
	m_SpawnInfo[byteVehicleID].vecPos.X = vecSpawnPos->X;
	m_SpawnInfo[byteVehicleID].vecPos.Y = vecSpawnPos->Y;
	m_SpawnInfo[byteVehicleID].vecPos.Z = vecSpawnPos->Z;
	m_SpawnInfo[byteVehicleID].fRotation = fSpawnRotation;
	m_SpawnInfo[byteVehicleID].iColor1 = iColor1;
	m_SpawnInfo[byteVehicleID].iColor2 = iColor2;
	m_iRespawnDelay[byteVehicleID] = iRespawnDelay;

	// Now go ahead and spawn it at the location we got passed.
	return Spawn(byteVehicleID,iVehicleType,vecPos,fRotation,iColor1,iColor2);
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

BOOL CVehiclePool::Spawn( BYTE byteVehicleID, int iVehicleType,
					      VECTOR * vecPos, float fRotation,
					      int iColor1, int iColor2, int iObjective,
						  int iDoorsLocked )
{	

	if(m_pVehicles[byteVehicleID] != NULL) {
		Delete(byteVehicleID);
	}

	m_pVehicles[byteVehicleID] = pGame->NewVehicle(iVehicleType,
		vecPos->X,vecPos->Y,vecPos->Z,fRotation);

	if(m_pVehicles[byteVehicleID])
	{	
		if(iColor1 != -1) {
			m_pVehicles[byteVehicleID]->SetColor(iColor1,iColor2);
		}

		m_pGTAVehicles[byteVehicleID] = m_pVehicles[byteVehicleID]->m_pVehicle;
		m_bVehicleSlotState[byteVehicleID] = TRUE;

		if(iObjective) m_pVehicles[byteVehicleID]->m_byteObjectiveVehicle = 1;
		if(iDoorsLocked) m_pVehicles[byteVehicleID]->SetDoorState(1);

		m_bIsActive[byteVehicleID] = TRUE;
		m_bIsWasted[byteVehicleID] = FALSE;

		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

//----------------------------------------------------

void CVehiclePool::AssignSpecialParamsToVehicle(BYTE byteVehicleID, BYTE byteObjective, BYTE byteDoorsLocked)
{
	if(!GetSlotState(byteVehicleID)) return;

	m_SpawnInfo[byteVehicleID].iObjective = byteObjective;
	m_SpawnInfo[byteVehicleID].iDoorsLocked = byteDoorsLocked;
	
	CVehicle *pVehicle = m_pVehicles[byteVehicleID];

	if(pVehicle && m_bIsActive[byteVehicleID]) {
		if(byteObjective) pVehicle->m_byteObjectiveVehicle = 1;
		pVehicle->SetDoorState(byteDoorsLocked);
	}
}

//----------------------------------------------------

int CVehiclePool::FindIDFromGtaPtr(VEHICLE_TYPE * pGtaVehicle)
{
	int x=1;
	
	while(x!=MAX_VEHICLES) {
		if(pGtaVehicle == m_pGTAVehicles[x]) return x;
		x++;
	}

	return (-1);
}

//----------------------------------------------------

int CVehiclePool::FindGtaIDFromID(int iID)
{
	return GamePool_Vehicle_GetIndex(m_pGTAVehicles[iID]);
}

//----------------------------------------------------

int CVehiclePool::FindGtaIDFromGtaPtr(VEHICLE_TYPE * pGtaVehicle)
{
	return GamePool_Vehicle_GetIndex(pGtaVehicle);
}

//-----------------------------------------------------------

void CVehiclePool::Process()
{
	// Process all vehicles in the vehicle pool.
	CVehicle *pVehicle;
	BYTE x=0;
	DWORD dwThisTime = GetTickCount();
	CLocalPlayer *pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();

	if(!pLocalPlayer->IsActive()) return;

	while(x!=MAX_VEHICLES)
	{
		if(GetSlotState(x) == TRUE)
		{
			// It's in use.
			pVehicle = m_pVehicles[x];

			if(m_bIsActive[x])
			{
				if(pVehicle->IsATrainPart()) { x++; continue; }

				if(pVehicle->IsDriverLocalPlayer()) {
					pVehicle->SetInvulnerable(FALSE);
				} else {
					pVehicle->SetInvulnerable(TRUE);
				}

				if(pVehicle->GetHealth() == 0.0f) { // It's dead
					SetForRespawn(x,150);
					return;
				}

				if(pVehicle->HasExceededWorldBoundries(
					pNetGame->m_WorldBounds[0],pNetGame->m_WorldBounds[1],
					pNetGame->m_WorldBounds[2],pNetGame->m_WorldBounds[3]))
				{
					SetForRespawn(x,150);
					return;
				}

				if( pVehicle->GetVehicleSubtype() != VEHICLE_SUBTYPE_BOAT &&
					pVehicle->GetVehicleSubtype() != VEHICLE_SUBTYPE_PLANE &&
					pVehicle->HasSunk() ) // Not boat and has sunk.
				{
					SetForRespawn(x,150);
					return;
				}

				// Code to respawn vehicle after it has been idle for the amount of time specified
				pVehicle->UpdateLastDrivenTime();

				if( pVehicle->m_bHasBeenDriven && !pVehicle->IsOccupied() &&
					m_iRespawnDelay[x] > 0 &&
					(dwThisTime - pVehicle->m_dwTimeSinceLastDriven) > (DWORD)m_iRespawnDelay[x] )
				{
					SetForRespawn(x,150);
					return;
				}

				// Remove or Add vehicles as they leave/enter a radius around the player
				if(pVehicle->GetDistanceFromLocalPlayerPed() < 200.0f) {
					pVehicle->Add();
				} else {
					pVehicle->Remove();
				}

				pVehicle->ProcessMarkers(); // car scanning shit

				// Update the actual ingame pointer if it's not
				// the same as the one we have listed.
				if(pVehicle->m_pVehicle != m_pGTAVehicles[x]) {
					m_pGTAVehicles[x] = pVehicle->m_pVehicle;
				}
			}
			else // !m_bIsActive
			{
				if(!pVehicle->IsOccupied()) {
					if(m_iRespawnCountdown[x] > 0) {
						m_iRespawnCountdown[x]--;
					}
					else {
						Spawn(x,m_SpawnInfo[x].iVehicleType,&m_SpawnInfo[x].vecPos,
							m_SpawnInfo[x].fRotation,m_SpawnInfo[x].iColor1,m_SpawnInfo[x].iColor2,
							m_SpawnInfo[x].iObjective,m_SpawnInfo[x].iDoorsLocked);
					}
				}
			}
		}
		x++;
	}
}

//----------------------------------------------------

void CVehiclePool::SetForRespawn(BYTE byteVehicleID, int iRespawnDelay)
{
	CVehicle *pVehicle = m_pVehicles[byteVehicleID];

	if(pVehicle) {
		m_bIsActive[byteVehicleID] = FALSE;
		m_bIsWasted[byteVehicleID] = TRUE;
		m_iRespawnCountdown[byteVehicleID] = iRespawnDelay;
	}
}

//----------------------------------------------------

int CVehiclePool::FindNearestToLocalPlayerPed()
{
	float fLeastDistance=10000.0f;
	float fThisDistance;
	int ClosestSoFar=(-1);

	int x=0;
	while(x < MAX_VEHICLES) {
		if(GetSlotState(x) && m_bIsActive[x]) {
			fThisDistance = m_pVehicles[x]->GetDistanceFromLocalPlayerPed();
			if(fThisDistance < fLeastDistance) {
				fLeastDistance = fThisDistance;
				ClosestSoFar = x;
			}
		}
		x++;
	}

	return ClosestSoFar;
}

//----------------------------------------------------