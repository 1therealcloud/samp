/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

	file:
		playerpool.h
	desc:
		Player pool handling header file.

    Version: $Id: playerpool.h,v 1.12 2006/04/09 09:54:46 kyeman Exp $

*/

#ifndef SAMPSRV_PLAYERPOOL_H
#define SAMPSRV_PLAYERPOOL_H

#define INVALID_PLAYER_ID 0xFFFF
#define NO_TEAM 255

#define VALID_KILL		  1
#define TEAM_KILL		  2
#define SELF_KILL		  3


//----------------------------------------------------
#pragma pack(1)
class CPlayerPool
{
public:
	
	int		m_iVirtualWorld[MAX_PLAYERS];
	BYTE	m_byteUnused[MAX_PLAYERS];
	DWORD	m_dwStartTick;
	float	m_fTimerUpdateTime;
	float	m_fUnusedTime;
	int 	m_iPlayerScore[MAX_PLAYERS];
	int		m_iPlayerMoney[MAX_PLAYERS];
	int		m_iPlayerDrunkLevel[MAX_PLAYERS];
	DWORD	m_dwLastScoresTick[MAX_PLAYERS];
	CHAR	m_szSerial[MAX_PLAYERS][101];
	CHAR	m_szVersion[MAX_PLAYERS][25];
	RakPeer::RemoteSystemStruct *m_pRemoteSystem[MAX_PLAYERS];
	BOOL	m_bPlayerSlotState[MAX_PLAYERS];
	CPlayer *m_pPlayers[MAX_PLAYERS];
	CHAR	m_szPlayerName[MAX_PLAYERS][MAX_PLAYER_NAME+1];
	BOOL	m_bIsAnAdmin[MAX_PLAYERS];
	BOOL	m_bIsNPC[MAX_PLAYERS];
	int		m_iUnused1[MAX_PLAYERS];
	int		m_iUnused2[MAX_PLAYERS];
	int		m_iPlayerCount;
	int		m_iLastPlayerID;
	int		m_iUniqueIpCount;

	CPlayerPool();
	~CPlayerPool();

	BOOL Process(float fElapsedTime);
	BOOL New(PLAYERID PlayerID, PCHAR szPlayerName, PCHAR szSerial, PCHAR szVersion, BOOL bIsNPC);
	BOOL Delete(PLAYERID PlayerID, BYTE byteReason);
		
	// Retrieve a player
	CPlayer* GetAt(PLAYERID PlayerID) {
		if (PlayerID >= MAX_PLAYERS) { return NULL; }
		return m_pPlayers[PlayerID];
	};

	// Find out if the slot is inuse.
	BOOL GetSlotState(PLAYERID PlayerID) {
		if(PlayerID >= MAX_PLAYERS) { return FALSE; }
		return m_bPlayerSlotState[PlayerID];
	};

	PCHAR GetPlayerName(PLAYERID PlayerID) {
		if(PlayerID >= MAX_PLAYERS) { return NULL; }
		return m_szPlayerName[PlayerID];
	};

	PCHAR GetPlayerSerial(PLAYERID PlayerID) {
		if(PlayerID >= MAX_PLAYERS) { return NULL; }
		return m_szSerial[PlayerID];
	};

	PCHAR GetPlayerVersion(PLAYERID PlayerID) {
		if(PlayerID >= MAX_PLAYERS) { return NULL; }
		return m_szVersion[PlayerID];
	};

	int GetPlayerScore(PLAYERID PlayerID) {
		if(PlayerID >= MAX_PLAYERS) { return FALSE; }
		return m_iPlayerScore[PlayerID];
	};

	void SetPlayerScore(PLAYERID PlayerID, int iScore) {
		if(PlayerID >= MAX_PLAYERS) return;
		m_iPlayerScore[PlayerID] = iScore;
	};

	void SetPlayerName(PLAYERID PlayerID, PCHAR szName) {
		strcpy(m_szPlayerName[PlayerID], szName);
	}

	int GetPlayerMoney(PLAYERID PlayerID) {
		if(PlayerID >= MAX_PLAYERS) { return FALSE; }
		return m_iPlayerMoney[PlayerID];
	};

	void SetPlayerMoney(PLAYERID PlayerID, int iMoney) {
		if(PlayerID >= MAX_PLAYERS) return;
		m_iPlayerMoney[PlayerID] = iMoney;
	};

	int GetPlayerDrunkLevel(PLAYERID PlayerID) {
		if(PlayerID >= MAX_PLAYERS) { return FALSE; }
		return m_iPlayerDrunkLevel[PlayerID];
	};

	void SetPlayerDrunkLevel(PLAYERID PlayerID, int iLevel) {
		if(PlayerID >= MAX_PLAYERS) return;
		m_iPlayerDrunkLevel[PlayerID] = iLevel;
	};

	DWORD GetLastScoresTick(PLAYERID PlayerID) {
		if(PlayerID >= MAX_PLAYERS) { return 0; }
		return m_dwLastScoresTick[PlayerID];
	};

	void SetLastScoresTick(PLAYERID PlayerID, DWORD dwTick) {
		if(PlayerID >= MAX_PLAYERS) return;
		m_dwLastScoresTick[PlayerID] = dwTick;
	};

	void ResetPlayerScoresAndMoney() {
		memset(&m_iPlayerScore[0],0,sizeof(int) * MAX_PLAYERS);
		memset(&m_iPlayerMoney[0],0,sizeof(int) * MAX_PLAYERS);	
		memset(&m_iVirtualWorld[0],0,sizeof(int) * MAX_PLAYERS);	
	};
	
	void SetPlayerVirtualWorld(PLAYERID PlayerID, int iVirtualWorld);
	
	int GetPlayerVirtualWorld(PLAYERID PlayerID) {
		if (PlayerID >= MAX_PLAYERS) { return 0; }
		return m_iVirtualWorld[PlayerID];		
	};

	void SetAdmin(PLAYERID PlayerID) { m_bIsAnAdmin[PlayerID] = TRUE; };
	BOOL IsAdmin(PLAYERID PlayerID) { return m_bIsAnAdmin[PlayerID]; };

	BOOL IsNPC(PLAYERID PlayerID) { return m_bIsNPC[PlayerID]; };

	void InitPlayersForPlayer(PLAYERID PlayerID);
	void SpawnForPlayer(PLAYERID PlayerID, PLAYERID ForPlayerID);
	void DestroyForPlayer(PLAYERID PlayerID, PLAYERID ForPlayerID);

	void StreamVehicleOutForAll(VEHICLEID VehicleID);
	void StreamVehicleInForAll(VEHICLEID VehicleID);
	void StreamPlayerOutForAll(PLAYERID PlayerID);
	void StreamActorOutForAll(WORD wActorID);

	BYTE GetKillType(PLAYERID WhoKilled, PLAYERID WhoDied);
	float GetDistanceFromPlayerToPlayer(PLAYERID Player1, PLAYERID Player2);
	float GetDistanceSquaredFromPlayerToPlayer(PLAYERID Player1, PLAYERID Player2);
	BOOL  IsNickInUse(PCHAR szNick);
	bool  IsAuthenticated(PLAYERID PlayerID);
	bool  IsValidID(PLAYERID PlayerID);

	int GetPlayerCount() { return m_iPlayerCount; };
	int GetLastPlayerID() { return m_iLastPlayerID; };
	WORD GetUniqueIpCount() { return m_iUniqueIpCount; };
	int GetNPCCount();
	int GetHumanCount();
	void UpdateLastPlayerID();
	void UpdateUniqueIpCount();
	void SendIngameTimers();

	void DeactivateAll();

};

//----------------------------------------------------

#endif
