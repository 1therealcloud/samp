/*

SA:MP Multiplayer Modification
Copyright 2004-2015 SA:MP Team

	file:
		actor.h
	desc:
		Actors, peds without a player

*/

#ifndef SAMPSRV_ACTOR_H
#define SAMPSRV_ACTOR_H

#pragma pack(1)
typedef struct _ACTOR_SPAWN_INFO
{
	int		iSkin;
	int		iCustomModel;
	VECTOR	vecPos;
	float	fRotation;
} ACTOR_SPAWN_INFO;

#pragma pack(1)
typedef struct _ACTOR_ANIMATION
{
	char	szAnimLib[65];
	char	szAnimName[65];
	float	fDelta;
	bool	bLoop;
	bool	bLockX;
	bool	bLockY;
	bool	bFreeze;
	int		iTime;
} ACTOR_ANIMATION;

#pragma pack(1)
typedef struct _ACTOR_TRANSMIT
{
	WORD	wActorID;
	int		iSkin;
	int		iCustomModel;
	VECTOR	vecPos;
	float	fRotation;
	float	fHealth;
	bool	bInvulnerable;
} ACTOR_TRANSMIT;

//----------------------------------------------------

#pragma pack(1)
class CActor
{
public:

	BYTE				m_byteState;
	ACTOR_SPAWN_INFO	m_SpawnInfo;
	int					m_iUnused[2];
	bool				m_bHasAnimation;
	ACTOR_ANIMATION		m_Animation;
	float				m_fHealth;
	float				m_fUnused;
	float				m_fRotation;
	VECTOR				m_vecPos;
	VECTOR				m_vecUnused;
	bool				m_bInvulnerable;
	WORD				m_wActorID;

	CActor(int iSkin, VECTOR *vecPos, float fRotation);
	~CActor();

	void SetID(WORD wActorID) { m_wActorID = wActorID; };
	void SetState(BYTE byteState);
	void SetPosition(float fX, float fY, float fZ);
	void SetRotation(float fRotation);
	void Kill(BYTE byteReason);
	void SetSpawnInfo(ACTOR_SPAWN_INFO *pSpawnInfo);
	float GetDistance(float fX, float fY, float fZ);
	float GetDistanceSquared(float fX, float fY, float fZ);
	float GetDistanceSquared(float fX, float fY);
	void SetHealth(float fHealth);
	void SendAnimation(PLAYERID ForPlayerID, ACTOR_ANIMATION *pAnimation);
	void ClearAnimations();
	void ApplyAnimation(char *szAnimLib, char *szAnimName, float fDelta, bool bLoop, bool bLockX, bool bLockY, bool bFreeze, int iTime);
};

//----------------------------------------------------

#endif
