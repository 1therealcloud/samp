#ifndef SAMPSRV_PLAYERPOOL_H
#define SAMPSRV_PLAYERPOOL_H

#define INVALID_PLAYER_ID 255
#define NO_TEAM 255

#define VALID_KILL		  1
#define TEAM_KILL		  2
#define SELF_KILL		  3

//----------------------------------------------------

class CPlayerPool
{
private:

	BOOL	m_bPlayerSlotState[MAX_PLAYERS];
	CPlayer *m_pPlayers[MAX_PLAYERS];
	CHAR	m_szPlayerName[MAX_PLAYERS][MAX_PLAYER_NAME+1];
	int 	m_iPlayerScore[MAX_PLAYERS];
	int		m_iPlayerMoney[MAX_PLAYERS];
	BOOL	m_bIsAnAdmin[MAX_PLAYERS];

public:

	CPlayerPool();
	~CPlayerPool();

	BOOL Process();
	BOOL New(BYTE bytePlayerID, PCHAR szPlayerName);
	BOOL Delete(BYTE bytePlayerID, BYTE byteReason);

	// Retrieve a player
	CPlayer* GetAt(BYTE bytePlayerID) {
		if(bytePlayerID >= MAX_PLAYERS) { return NULL; }
		return m_pPlayers[bytePlayerID];
	};

	// Find out if the slot is inuse.
	BOOL GetSlotState(BYTE bytePlayerID) {
		if(bytePlayerID >= MAX_PLAYERS) { return FALSE; }
		return m_bPlayerSlotState[bytePlayerID];
	};

	PCHAR GetPlayerName(BYTE bytePlayerID) {
		if(bytePlayerID >= MAX_PLAYERS) { return FALSE; }
		return m_szPlayerName[bytePlayerID];
	};

	int GetPlayerScore(BYTE bytePlayerID) {
		if(bytePlayerID >= MAX_PLAYERS) { return FALSE; }
		return m_iPlayerScore[bytePlayerID];
	};

	void SetPlayerScore(BYTE bytePlayerID, int iScore) {
		if(bytePlayerID >= MAX_PLAYERS) return;
		m_iPlayerScore[bytePlayerID] = iScore;
	};

	int GetPlayerMoney(BYTE bytePlayerID) {
		if(bytePlayerID >= MAX_PLAYERS) { return FALSE; }
		return m_iPlayerMoney[bytePlayerID];
	};

	void SetPlayerMoney(BYTE bytePlayerID, int iMoney) {
		if(bytePlayerID >= MAX_PLAYERS) return;
		m_iPlayerMoney[bytePlayerID] = iMoney;
	};

	void ResetPlayerScoresAndMoney() {
		memset(&m_iPlayerScore[0],0,sizeof(int) * MAX_PLAYERS);
		memset(&m_iPlayerMoney[0],0,sizeof(int) * MAX_PLAYERS);
	};

	void SetAdmin(BYTE bytePlayerID) { m_bIsAnAdmin[bytePlayerID] = TRUE; };
	BOOL IsAdmin(BYTE bytePlayerID) { return m_bIsAnAdmin[bytePlayerID]; };

	void InitPlayersForPlayer(BYTE bytePlayerID);
	void InitSpawnsForPlayer(BYTE bytePlayerID);

	BYTE GetKillType(BYTE byteWhoKilled, BYTE byteWhoDied);

	float GetDistanceFromPlayerToPlayer(BYTE bytePlayer1, BYTE bytePlayer2);
	BOOL  IsNickInUse(PCHAR szNick);

	void DeactivateAll();
};

//----------------------------------------------------

#endif
