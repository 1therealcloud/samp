/*

SA:MP Multiplayer Modification
Copyright 2004-2005 SA:MP Team

Version: $Id: Objectpool.cpp,v 1.10 2006/04/12 19:26:45 mike Exp $

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD50(objectpool,0)
#endif

extern CNetGame *pNetGame;

//----------------------------------------------------

CObjectPool::CObjectPool()
{
	// loop through and initialize all net players to null and slot states to false
	for(WORD wObjectID = 0; wObjectID != MAX_OBJECTS; wObjectID++) {
		m_bObjectSlotState[wObjectID] = FALSE;
		m_pObjects[wObjectID] = NULL;
		m_bPlayersObject[wObjectID] = FALSE;
		for (int i = 0; i < MAX_PLAYERS; i++)
		{
			m_bPlayerObjectSlotState[i][wObjectID] = FALSE;
			m_pPlayerObjects[i][wObjectID] = NULL;
		}
	}
}

//----------------------------------------------------

CObjectPool::~CObjectPool()
{	
	for(WORD wObjectID = 0; wObjectID != MAX_OBJECTS; wObjectID++) {
		if (!Delete(wObjectID) && m_bPlayersObject[wObjectID])
		{
			// Try delete it for individuals
			for (PLAYERID i = 0; i < MAX_PLAYERS; i++)
			{
				DeleteForPlayer(i, wObjectID);
			}
		}
	}
}

//----------------------------------------------------

WORD CObjectPool::New(int iModel, VECTOR * vecPos, VECTOR * vecRot, float fDrawDistance)
{
	WORD wObjectID;

	for(wObjectID=1; wObjectID != MAX_OBJECTS; wObjectID++)
	{
		if(m_bObjectSlotState[wObjectID] == FALSE && m_bPlayersObject[wObjectID] == FALSE) break;
	}

	if(wObjectID == MAX_OBJECTS) return 0xFFFF;		

	m_pObjects[wObjectID] = new CObject(iModel,vecPos,vecRot,fDrawDistance);

	if(m_pObjects[wObjectID])
	{
		m_pObjects[wObjectID]->SetID(wObjectID);
		m_bObjectSlotState[wObjectID] = TRUE;
		m_bPlayersObject[wObjectID] = FALSE;

		//pNetGame->GetGameMode()->OnObjectSpawn(wObjectID);

		return wObjectID;
	}
	return 0xFFFF;
}

//----------------------------------------------------

WORD CObjectPool::New(PLAYERID PlayerID, int iModel, VECTOR* vecPos, VECTOR* vecRot, float fDrawDistance)
{
	WORD wObjectID;

	for(wObjectID=1; wObjectID != MAX_OBJECTS; wObjectID++)
	{
		if(m_bObjectSlotState[wObjectID] == FALSE && m_bPlayerObjectSlotState[PlayerID][wObjectID] == FALSE) break;
	}

	if(wObjectID == MAX_OBJECTS) return 0xFFFF;		

	CObject *pObject = new CObject(iModel, vecPos, vecRot, fDrawDistance);
	
	if (pObject)
	{
		pObject->SetID(wObjectID);
		m_bPlayerObjectSlotState[PlayerID][wObjectID] = TRUE;
		m_pPlayerObjects[PlayerID][wObjectID] = pObject;
		m_bPlayersObject[wObjectID] = TRUE;
		return wObjectID;
	}
	return 0xFFFF;
}

//----------------------------------------------------

void CObjectPool::Process(float fElapsedTime)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (!pPlayerPool) return;

	// Two loops is more efficient than one big one in this case
	int iLast = pPlayerPool->GetLastPlayerID();
	for (PLAYERID i = 0; i <= iLast; i++)
	{
		if (pPlayerPool->GetSlotState(i))
		{
			for (WORD j = 0; j < MAX_OBJECTS; j++)
			{
				if (m_bPlayersObject[j] && m_bPlayerObjectSlotState[i][j])
				{
					int ret = m_pPlayerObjects[i][j]->Process(fElapsedTime);
					if (ret & 1)
					{
						// Used for scripting paths, tell the script exactly when the object arrives
						pNetGame->GetFilterScripts()->OnPlayerObjectMoved(i, j);
						CGameMode *pGameMode = pNetGame->GetGameMode();
						if(pGameMode) {
							pGameMode->OnPlayerObjectMoved(i, j);
						}
					}
				}
			}
		}
	}
	for (WORD i = 0; i < MAX_OBJECTS; i++)
	{
		if (!m_bPlayersObject[i] && m_bObjectSlotState[i])
		{
			int ret = m_pObjects[i]->Process(fElapsedTime);
			if (ret & 1) // Use & 1 for future expansion for rotation to use & 2
			{
				pNetGame->GetFilterScripts()->OnObjectMoved(i);
				CGameMode *pGameMode = pNetGame->GetGameMode();
				if(pGameMode) {
					pGameMode->OnObjectMoved(i);
				}
			}
		}
	}
}

//----------------------------------------------------

BOOL CObjectPool::Delete(WORD wObjectID)
{
	if(!GetSlotState(wObjectID) || !m_pObjects[wObjectID])
	{
		return FALSE; // Object already deleted or not used.
	}

	//pNetGame->GetGameMode()->OnObjectDeath(wObjectID, 0);

	m_bObjectSlotState[wObjectID] = FALSE;
	delete m_pObjects[wObjectID];
	m_pObjects[wObjectID] = NULL;

	return TRUE;
}

//----------------------------------------------------

BOOL CObjectPool::DeleteForPlayer(PLAYERID PlayerID, WORD wObjectID)
{
	if(!m_bPlayersObject[wObjectID] || m_pPlayerObjects[PlayerID][wObjectID] == NULL)
	{
		return FALSE; // Object already deleted or not used or global.
	}

	//pNetGame->GetGameMode()->OnObjectDeath(wObjectID, 0);

	m_bPlayerObjectSlotState[PlayerID][wObjectID] = FALSE;
	delete m_pPlayerObjects[PlayerID][wObjectID];
	m_pPlayerObjects[PlayerID][wObjectID] = NULL;
	for (int i = 0; i < MAX_PLAYERS; i++) // Check if anyone has it anymore
	{	
		if (m_bPlayerObjectSlotState[i][wObjectID]) return TRUE;
	}
	m_bPlayersObject[wObjectID] = FALSE; // Mark as an empty slot

	return TRUE;
}

//----------------------------------------------------

void CObjectPool::InitForPlayer(PLAYERID PlayerID)
{	
	// Spawn all existing GLOBAL Objects for player.
	CObject *pObject;
	int x=0;

	while(x!=MAX_OBJECTS) {
		if(GetSlotState(x)) {
			pObject = GetAt(x);
			if(pObject->IsActive()) pObject->SpawnForPlayer(PlayerID);
		}
		x++;
	}
}

//----------------------------------------------------