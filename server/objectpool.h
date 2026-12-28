/*

SA:MP Multiplayer Modification
Copyright 2004-2005 SA:MP Team

Version: $Id: vehiclepool.h,v 1.8 2006/04/12 19:26:45 mike Exp $

*/

#ifndef SAMPSRV_OBJECTPOOL_H
#define SAMPSRV_OBJECTPOOL_H

//----------------------------------------------------

class CObjectPool
{
private:

	BOOL m_bPlayerObjectSlotState[MAX_PLAYERS][MAX_OBJECTS];
	BOOL m_bPlayersObject[MAX_OBJECTS];
	CObject *m_pPlayerObjects[MAX_PLAYERS][MAX_OBJECTS];

	BOOL m_bObjectSlotState[MAX_OBJECTS];
	CObject *m_pObjects[MAX_OBJECTS];
public:
	CObjectPool();
	~CObjectPool();

	WORD New(int iModel, VECTOR * vecPos, VECTOR * vecRot, float fDrawDistance);
	WORD New(PLAYERID PlayerID, int iModel, VECTOR* vecPos, VECTOR* vecRot, float fDrawDistance);
	
	BOOL Delete(WORD wObjectID);	
	BOOL DeleteForPlayer(PLAYERID PlayerID, WORD wObjectID);
	
	void Process(float fElapsedTime);

	// Retrieve an object by id
	CObject* GetAt(WORD wObjectID)
	{
		if(wObjectID >= MAX_OBJECTS) { return NULL; }
		return m_pObjects[wObjectID];
	};
	
	CObject* GetAtIndividual(PLAYERID PlayerID, WORD wObjectID)
	{
		if (wObjectID >= MAX_OBJECTS || PlayerID >= MAX_PLAYERS) { return NULL; }
		return m_pPlayerObjects[PlayerID][wObjectID];
	};


	// Find out if the slot is inuse.
	BOOL GetSlotState(WORD wObjectID)
	{
		if(wObjectID >= MAX_OBJECTS) { return FALSE; }
		return m_bObjectSlotState[wObjectID];
	};
	
	// Find out if the slot is inuse by an individual (and not global).
	BOOL GetPlayerSlotState(PLAYERID PlayerID, WORD wObjectID)
	{
		if (wObjectID > MAX_OBJECTS || PlayerID > MAX_PLAYERS) { return FALSE; }
		//if (m_pObjects[wObjectID]) return TRUE; // Can't use global slots
		if (!m_bPlayersObject[wObjectID]) { return FALSE; } // Can use empty ones
		return m_bPlayerObjectSlotState[PlayerID][wObjectID];
	};

	void InitForPlayer(PLAYERID PlayerID);
};

//----------------------------------------------------

#endif

