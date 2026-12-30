/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		actor.cpp
	desc:
		Actors, peds without a player

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD65(actor,0)
#endif
extern CNetGame *pNetGame;

//----------------------------------------------------

CActor::CActor(int iSkin, VECTOR *vecPos, float fRotation)
{
	m_byteState = PLAYER_STATE_NONE;
	m_iUnused[0] = 0;
	m_SpawnInfo.vecPos.X = vecPos->X;
	m_SpawnInfo.vecPos.Y = vecPos->Y;
	m_SpawnInfo.vecPos.Z = vecPos->Z;

	if (pArtwork && iSkin > 20000)
	{
		int iBaseID = pArtwork->GetBaseID(iSkin);
		if (iBaseID >= 0 && iBaseID < 20000)
		{
			m_SpawnInfo.iSkin = iBaseID;
			m_SpawnInfo.iCustomModel = iSkin;
		}
		else
		{
			m_SpawnInfo.iSkin = 0;
			m_SpawnInfo.iCustomModel = 0;
		}
	}
	else
	{
		m_SpawnInfo.iSkin = iSkin;
		m_SpawnInfo.iCustomModel = 0;
	}

	m_SpawnInfo.fRotation = fRotation;
	m_vecPos.X = vecPos->X;
	m_vecPos.Y = vecPos->Y;
	m_vecPos.Z = vecPos->Z;
	m_fRotation = fRotation;
	m_fHealth = 100.0f;
	m_fUnused = 0.0f;
	m_bInvulnerable = true;
	m_iUnused[1] = 0;
	m_bHasAnimation = false;
	memset(&m_Animation, 0, sizeof(ACTOR_ANIMATION));
}

//----------------------------------------------------

CActor::~CActor()
{
	if (pNetGame && pNetGame->GetPlayerPool())
	{
		pNetGame->GetPlayerPool()->StreamActorOutForAll(m_wActorID);
	}
}

//----------------------------------------------------

void CActor::SetState(BYTE byteState)
{
	if (m_byteState != byteState) m_byteState = byteState;
}

//----------------------------------------------------

void CActor::SetPosition(float fX, float fY, float fZ)
{
	m_vecPos.X = fX;
	m_vecPos.Y = fY;
	m_vecPos.Z = fZ;
}

//----------------------------------------------------

void CActor::SetRotation(float fRotation)
{
	m_fRotation = fRotation;
}

//----------------------------------------------------

void CActor::Kill(BYTE byteReason)
{
	SetState(PLAYER_STATE_WASTED);
}

//----------------------------------------------------

void CActor::SetSpawnInfo(ACTOR_SPAWN_INFO *pSpawnInfo)
{
	memcpy(&m_SpawnInfo, pSpawnInfo, sizeof(ACTOR_SPAWN_INFO));
}

//----------------------------------------------------

void CActor::SetHealth(float fHealth)
{
	m_fHealth = fHealth;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (!pPlayerPool) return;

	RakNet::BitStream bsActor;
	bsActor.Write(m_wActorID);
	bsActor.Write(m_fHealth);

	pPlayerPool = pNetGame->GetPlayerPool();
	int iLast = pPlayerPool->GetLastPlayerID();
	for (int i = 0; i <= iLast; i++)
	{
		if (pPlayerPool->GetSlotState(i))
		{
			CPlayer *pPlayer = pPlayerPool->GetAt(i);
			if (pPlayer && pPlayer->IsActorStreamedIn(m_wActorID))
			{
				pNetGame->SendRPC(RPC_ScrSetActorHealth, &bsActor, i, 2);
			}
		}
	}
}

//----------------------------------------------------

float CActor::GetDistance(float fX, float fY, float fZ)
{
	float fSX = m_vecPos.X - fX;
	float fSY = m_vecPos.Y - fY;
	float fSZ = m_vecPos.Z - fZ;
	return (float)sqrt(fSX * fSX + fSY * fSY + fSZ * fSZ);
}

//----------------------------------------------------

float CActor::GetDistanceSquared(float fX, float fY, float fZ)
{
	float fSX = m_vecPos.X - fX;
	float fSY = m_vecPos.Y - fY;
	float fSZ = m_vecPos.Z - fZ;
	return (float)(fSX * fSX + fSY * fSY + fSZ * fSZ);
}

//----------------------------------------------------

float CActor::GetDistanceSquared(float fX, float fY)
{
	float fSX = (m_vecPos.X - fX) * (m_vecPos.X - fX);
	float fSY = (m_vecPos.Y - fY) * (m_vecPos.Y - fY);
	return (float)(fSX + fSY);
}

//----------------------------------------------------

void CActor::ApplyAnimation(char *szAnimLib, char *szAnimName, float fDelta, bool bLoop, bool bLockX, bool bLockY, bool bFreeze, int iTime)
{
	ACTOR_ANIMATION Animation;

	memset(&Animation, 0, sizeof(ACTOR_ANIMATION));
	strncpy(Animation.szAnimLib, szAnimLib, 64);
	strncpy(Animation.szAnimName, szAnimName, 64);
	Animation.fDelta = fDelta;
	Animation.bLoop = bLoop;
	Animation.bLockX = bLockX;
	Animation.bLockY = bLockY;
	Animation.bFreeze = bFreeze;
	Animation.iTime = iTime;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool)
	{
		int iLast = pPlayerPool->GetLastPlayerID();
		for (int i = 0; i <= iLast; i++)
		{
			if (pPlayerPool->GetSlotState(i))
			{
				CPlayer *pPlayer = pPlayerPool->GetAt(i);
				if (pPlayer && pPlayer->IsActorStreamedIn(m_wActorID))
				{
					SendAnimation(i, &Animation);
				}
			}
		}
	}

	if (bLoop || bFreeze)
	{
		m_bHasAnimation = true;
		memcpy(&m_Animation, &Animation, sizeof(ACTOR_ANIMATION));
	}
	else
	{
		m_bHasAnimation = false;
		memset(&m_Animation, 0, sizeof(ACTOR_ANIMATION));
	}
}

//----------------------------------------------------

void CActor::SendAnimation(PLAYERID ForPlayerID, ACTOR_ANIMATION *pAnimation)
{
	RakNet::BitStream bsAnim;
	BYTE byteAnimLibLen = strlen(pAnimation->szAnimLib);
	BYTE byteAnimNameLen = strlen(pAnimation->szAnimName);

	bsAnim.Write(m_wActorID);
	bsAnim.Write(byteAnimLibLen);
	bsAnim.Write(pAnimation->szAnimLib, byteAnimLibLen);
	bsAnim.Write(byteAnimNameLen);
	bsAnim.Write(pAnimation->szAnimName, byteAnimNameLen);
	bsAnim.Write(pAnimation->fDelta);
	bsAnim.Write(pAnimation->bLoop);
	bsAnim.Write(pAnimation->bLockX);
	bsAnim.Write(pAnimation->bLockY);
	bsAnim.Write(pAnimation->bFreeze);
	bsAnim.Write(pAnimation->iTime);

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool && pPlayerPool->GetAt(ForPlayerID))
	{
		pNetGame->SendRPC(RPC_ScrSetActorAnimation, &bsAnim, ForPlayerID, 2);
	}
}

//----------------------------------------------------

void CActor::ClearAnimations()
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (!pPlayerPool) return;

	RakNet::BitStream bsActor;
	bsActor.Write(m_wActorID);

	int iLast = pNetGame->GetPlayerPool()->GetLastPlayerID();
	for (int i = 0; i <= iLast; i++)
	{
		if (pPlayerPool->GetSlotState(i))
		{
			CPlayer *pPlayer = pPlayerPool->GetAt(i);
			if (pPlayer && pPlayer->IsActorStreamedIn(m_wActorID))
			{
				pNetGame->SendRPC(RPC_ScrClearActorAnimations, &bsActor, i, 2);
			}
		}
	}

	m_bHasAnimation = false;
	memset(&m_Animation, 0, sizeof(ACTOR_ANIMATION));
}

//----------------------------------------------------

