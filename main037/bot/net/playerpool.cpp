/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		net/playerpool.cpp
	desc:
		Names of the players on the server.

*/

#include "../main.h"

char szQuitReasons[][32] = {
	"Timeout",
	"Leaving",
	"Kicked"
};

//----------------------------------------------------

// 0x4196a0
CPlayerPool::CPlayerPool()
{
	m_iLocalPlayerScore = 0;
	m_iLocalPlayerPing = 0;

	// loop through and initialize all net players to null and slot states to false
	for(PLAYERID playerId = 0; playerId < MAX_PLAYERS; playerId++) {
		m_bPlayerSlotState[playerId] = FALSE;
		m_iPlayerScores[playerId] = 0;
		m_iPlayerPings[playerId] = 0;
	}
}

//----------------------------------------------------

// 0x419770
CPlayerPool::~CPlayerPool()
{
	for(PLAYERID playerId = 0; playerId < MAX_PLAYERS; playerId++) {
		Delete(playerId,0);
	}
}

//----------------------------------------------------

// 0x4196e0
BOOL CPlayerPool::New(PLAYERID playerId, PCHAR szPlayerName)
{
	m_bPlayerSlotState[playerId] = TRUE;
	strcpy(m_szPlayerNames[playerId],szPlayerName);

	pNetGame->SetPlayerAdded(playerId,FALSE);

	return TRUE;
}

//----------------------------------------------------

// 0x419730
BOOL CPlayerPool::Delete(PLAYERID playerId, BYTE byteReason)
{
	m_bPlayerSlotState[playerId] = FALSE;

	pNetGame->SetPlayerAdded(playerId,FALSE);

	return TRUE;
}

//----------------------------------------------------

// 0x419760
BOOL CPlayerPool::Process()
{
	return TRUE;
}

//----------------------------------------------------
