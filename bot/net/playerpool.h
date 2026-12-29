/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		net/playerpool.h
	desc:
		Names of the players on the server, header file.

*/

#ifndef SAMPBOT_PLAYERPOOL_H
#define SAMPBOT_PLAYERPOOL_H

//----------------------------------------------------

#pragma pack(1)
class CPlayerPool
{
private:
	BOOL	m_bPlayerSlotState[MAX_PLAYERS];
	PLAYERID m_LocalPlayerID;
	CHAR	m_szLocalPlayerName[MAX_PLAYER_NAME+1];
	CHAR	m_szPlayerNames[MAX_PLAYERS][MAX_PLAYER_NAME+1];
	int		m_iLocalPlayerScore;
	int		m_iPlayerScores[MAX_PLAYERS];
	int		m_iLocalPlayerPing;
	int		m_iPlayerPings[MAX_PLAYERS];
	DWORD	m_dwPlayerIPs[MAX_PLAYERS];

public:
	CPlayerPool();
	~CPlayerPool();

	BOOL New(PLAYERID playerId, PCHAR szPlayerName);
	BOOL Delete(PLAYERID playerId, BYTE byteReason);
	BOOL Process();

	// find out if the slot is in use
	BOOL GetSlotState(PLAYERID playerId) {
		if(playerId >= MAX_PLAYERS) { return FALSE; }
		return m_bPlayerSlotState[playerId];
	};

	void SetLocalPlayerName(PCHAR szName) { strcpy(m_szLocalPlayerName,szName); };
	PCHAR GetLocalPlayerName() { return m_szLocalPlayerName; };
	PCHAR GetPlayerName(PLAYERID playerId) { return m_szPlayerNames[playerId]; };

	// 0x4183f0
	void SetLocalPlayerID(PLAYERID MyPlayerID) {
		strcpy(m_szPlayerNames[MyPlayerID],m_szLocalPlayerName);
		m_LocalPlayerID = MyPlayerID;
	};
	PLAYERID GetLocalPlayerID() { return m_LocalPlayerID; };
};

//----------------------------------------------------

#endif
