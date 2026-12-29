/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		actorpool.cpp
	desc:
		Actor pool

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD14(actorpool,0)
#endif
extern CNetGame *pNetGame;

//----------------------------------------------------

void CActorPool::UpdateLastActorID()
{
	int iLast = 0;
	for (int i = 0; i < MAX_ACTORS; i++)
	{
		if (m_bActorSlotState[i]) iLast = i;
	}
	m_iLastActorID = iLast;
}

//----------------------------------------------------

CActorPool::CActorPool()
{
	for (WORD wActorID = 0; wActorID != MAX_ACTORS; wActorID++)
	{
		m_bActorSlotState[wActorID] = FALSE;
		m_pActors[wActorID] = NULL;
		m_iVirtualWorld[wActorID] = 0;
	}
	m_iLastActorID = 0;
}

//----------------------------------------------------

CActorPool::~CActorPool()
{
	for (WORD wActorID = 0; wActorID != MAX_ACTORS; wActorID++)
	{
		Delete(wActorID);
	}
}

//----------------------------------------------------

WORD CActorPool::New(int iSkin, VECTOR *vecPos, float fRotation)
{
	WORD wActorID;

	for (wActorID = 0; wActorID != MAX_ACTORS; wActorID++)
	{
		if (m_bActorSlotState[wActorID] == FALSE) break;
	}
	if (wActorID == MAX_ACTORS) return 0xFFFF;

	m_pActors[wActorID] = new CActor(iSkin, vecPos, fRotation);

	if (m_pActors[wActorID])
	{
		m_pActors[wActorID]->SetID(wActorID);
		m_bActorSlotState[wActorID] = TRUE;
		m_iVirtualWorld[wActorID] = 0;
		UpdateLastActorID();
		return wActorID;
	}
	return 0xFFFF;
}

//----------------------------------------------------

BOOL CActorPool::Delete(WORD wActorID)
{
	if (!GetSlotState(wActorID) || !m_pActors[wActorID]) return FALSE;

	delete m_pActors[wActorID];
	m_bActorSlotState[wActorID] = FALSE;
	m_pActors[wActorID] = NULL;
	UpdateLastActorID();
	return TRUE;
}

//----------------------------------------------------

void CActorPool::SpawnForPlayer(WORD wActorID, PLAYERID ForPlayerID)
{
	RakNet::BitStream bsActor;

	if (!GetSlotState(wActorID)) return;

	CActor *pActor = m_pActors[wActorID];
	ACTOR_TRANSMIT ActorTransmit;

	ActorTransmit.wActorID = wActorID;
	ActorTransmit.iSkin = pActor->m_SpawnInfo.iSkin;
	ActorTransmit.iCustomModel = pActor->m_SpawnInfo.iCustomModel;
	ActorTransmit.vecPos.X = pActor->m_vecPos.X;
	ActorTransmit.vecPos.Y = pActor->m_vecPos.Y;
	ActorTransmit.vecPos.Z = pActor->m_vecPos.Z;
	ActorTransmit.fRotation = pActor->m_fRotation;
	ActorTransmit.fHealth = pActor->m_fHealth;
	ActorTransmit.bInvulnerable = pActor->m_bInvulnerable;

	bsActor.Write((PCHAR)&ActorTransmit, sizeof(ACTOR_TRANSMIT));
	pNetGame->SendRPC(RPC_ScrCreateActor, &bsActor, ForPlayerID, 2);

	if (m_pActors[wActorID]->m_bHasAnimation)
	{
		m_pActors[wActorID]->SendAnimation(ForPlayerID, &m_pActors[wActorID]->m_Animation);
	}
}

//----------------------------------------------------

void CActorPool::DestroyForPlayer(WORD wActorID, PLAYERID ForPlayerID)
{
	if (!GetSlotState(wActorID)) return;

	RakNet::BitStream bsActor;
	bsActor.Write(wActorID);
	pNetGame->SendRPC(RPC_ScrDestroyActor, &bsActor, ForPlayerID, 2);
}

//----------------------------------------------------

void CActorPool::SetVirtualWorld(WORD wActorID, int iVirtualWorld)
{
	if (GetSlotState(wActorID)) m_iVirtualWorld[wActorID] = iVirtualWorld;
}

//----------------------------------------------------

