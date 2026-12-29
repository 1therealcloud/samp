/*

SA:MP Multiplayer Modification
Copyright 2004-2015 SA:MP Team

	file:
		actorpool.h
	desc:
		Actor pool

*/

#ifndef SAMPSRV_ACTORPOOL_H
#define SAMPSRV_ACTORPOOL_H

//----------------------------------------------------

class CActorPool
{
public:

	int		m_iVirtualWorld[MAX_ACTORS];
	BOOL	m_bActorSlotState[MAX_ACTORS];
	CActor	*m_pActors[MAX_ACTORS];
	int		m_iLastActorID;

	CActorPool();
	~CActorPool();

	WORD New(int iSkin, VECTOR *vecPos, float fRotation);
	BOOL Delete(WORD wActorID);
	void SpawnForPlayer(WORD wActorID, PLAYERID ForPlayerID);
	void DestroyForPlayer(WORD wActorID, PLAYERID ForPlayerID);
	void SetVirtualWorld(WORD wActorID, int iVirtualWorld);
	void UpdateLastActorID();

	CActor* GetAt(WORD wActorID)
	{
		if(wActorID >= MAX_ACTORS) { return NULL; }
		return m_pActors[wActorID];
	};
	BOOL GetSlotState(WORD wActorID)
	{
		if(wActorID >= MAX_ACTORS) { return FALSE; }
		return m_bActorSlotState[wActorID];
	};
	int GetVirtualWorld(WORD wActorID)
	{
		if(wActorID >= MAX_ACTORS) { return 0; }
		return m_iVirtualWorld[wActorID];
	};
	int GetLastActorID() { return m_iLastActorID; };
};

//----------------------------------------------------

#endif
