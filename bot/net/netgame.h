/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		net/netgame.h
	desc:
		Network of the npc, header file.

*/

#ifndef SAMPBOT_NETGAME_H
#define SAMPBOT_NETGAME_H

#define GAMESTATE_NONE			0 // used for debugging modes and such
#define GAMESTATE_CONNECTING	1
#define GAMESTATE_CONNECTED		2
#define GAMESTATE_AWAIT_JOIN	3
#define GAMESTATE_DISCONNECTED	4
#define GAMESTATE_RESTARTING	5

#define PLAYBACK_STATE_NONE		0
#define PLAYBACK_STATE_NEXT		1 // take the next record
#define PLAYBACK_STATE_WAIT		2 // wait for the time of the record
#define PLAYBACK_STATE_PAUSED	3

//----------------------------------------------------

#pragma pack(1)
class CNetGame
{
private:
	RakClientInterface	*m_pRakClient;
	CPlayerPool			*m_pPlayerPool;
	CVehiclePool		*m_pVehiclePool;
	int					m_iGameState;
	BOOL				m_bLanMode;

	void UpdateNetwork();

	// Packet handlers
	void Packet_AuthKey(Packet *p);
	void Packet_AimSync(Packet *p);
	void Packet_PlayerSync(Packet *p);
	void Packet_VehicleSync(Packet *p);
	void Packet_PassengerSync(Packet *p);
	void Packet_TrailerSync(Packet *p);
	void Packet_ConnectionSucceeded(Packet *p);
	void Packet_RSAPublicKeyMismatch(Packet *p);
	void Packet_ConnectionBanned(Packet *p);
	void Packet_NoFreeIncomingConnections(Packet *p);
	void Packet_DisconnectionNotification(Packet *p);
	void Packet_ConnectionLost(Packet *p);
	void Packet_InvalidPassword(Packet *p);
	void Packet_ConnectAttemptFailed(Packet *p);
	void Packet_ModifiedPacket(Packet *p);
	void Packet_NewIncomingConnection(Packet *p);

	void LoadInCarRecords(FILE *f, DWORD dwSize);
	void LoadOnFootRecords(FILE *f, DWORD dwSize);
	void ProcessPlayback();
	void SendIdleSync();

public:

	int			m_iSpawnsAvailable;
	bool		m_bShowPlayerMarkers;
	int			m_iPlayerMarkersMode;
	bool		m_bTirePopping;
	BYTE		m_byteWorldTime;
	BYTE		m_byteWorldMinute;
	BYTE		m_byteWeather;
	float		m_WorldBounds[4];
	BYTE		m_byteFriendlyFire;
	bool		m_bAllowWeapons;
	bool		m_bNameTagLOS;
	float		m_fGravity;
	int			m_iDeathDropMoney;
	BYTE		m_byteHoldTime;
	bool		m_bInstagib;
	bool		m_bZoneNames;
	bool		m_bLimitGlobalChatRadius;
	bool		m_bUseCJWalk;
	float		m_fGlobalChatRadius;
	float		m_fNameTagDrawDistance;
	bool		m_bDisableEnterExits;
	DWORD		m_dwMapIcon[100];

	int			m_iPlaybackType;
	int			m_iPlaybackState;
	FILE		*m_pPlaybackFile;
	DWORD		m_dwCurrentRecord;
	DWORD		m_dwPlaybackStartTick;
	DWORD		m_dwRecordTime;
	DWORD		m_dwLastSyncTick;
	DWORD		m_dwPauseTick;
	int			m_iSlowDownCount; // records left until the pause
	int			m_iSpeedUpCount; // records left after the pause

	char		m_szHostName[256];
	char		m_szHostOrIp[128];
	int			m_iPort;
	CBotMode	*m_pBotMode;
	CScriptTimers *m_pScriptTimers;

	CNetGame();
	void Init(PCHAR szHostOrIp, int iPort, PCHAR szPlayerName, PCHAR szPass, PCHAR szBotMode);
	~CNetGame();

	int GetGameState() { return m_iGameState; };
	void SetGameState(int iGameState) { m_iGameState = iGameState; };
	void SetLanMode(BOOL bMode) { m_bLanMode = bMode; };

	CPlayerPool * GetPlayerPool() { return m_pPlayerPool; };
	CVehiclePool * GetVehiclePool() { return m_pVehiclePool; };
	RakClientInterface * GetRakClient() { return m_pRakClient; };
	CBotMode * GetBotMode() { return m_pBotMode; };
	CScriptTimers * GetTimers() { return m_pScriptTimers; };

	void Process();
	void UpdatePlayerScoresAndPings();
	void ResetVehiclePool();
	void ResetPlayerPool();
	void ShutdownForGameModeRestart();

	void StartPlayback(int iType, PCHAR szName);
	void StopPlayback();
	void PausePlayback();
	void ResumePlayback();

	void SendChat(PCHAR szText);
	void SendCommand(PCHAR szText);

	void SetPlayerAdded(PLAYERID playerId, BOOL bAdded);
	void SetVehicleAdded(VEHICLEID VehicleID, BOOL bAdded);
	BOOL IsPlayerAdded(PLAYERID playerId);
	BOOL IsVehicleAdded(VEHICLEID VehicleID);

	void SetPlayerState(PLAYERID playerId, BYTE byteState);
	BYTE GetPlayerState(PLAYERID playerId);
	BOOL GetPlayerPos(PLAYERID playerId, VECTOR *vecPos);
	VEHICLEID GetPlayerVehicleID(PLAYERID playerId);
	BYTE GetPlayerArmedWeapon(PLAYERID playerId);
	BYTE GetPlayerHealth(PLAYERID playerId);
	BYTE GetPlayerArmour(PLAYERID playerId);
	BOOL GetPlayerKeys(PLAYERID playerId, WORD *udAnalog, WORD *lrAnalog, WORD *wKeys);
	float GetPlayerFacingAngle(PLAYERID playerId);
	BYTE GetPlayerSpecialAction(PLAYERID playerId);

	VECTOR * GetMyPos(VECTOR *vecPos);
	void SetMyPos(VECTOR *vecPos);
	float GetMyFacingAngle();
	void SetMyFacingAngle(float fAngle);
	float GetDistanceFromMeToPoint(VECTOR *vecPos);
};

//----------------------------------------------------

extern ONFOOT_SYNC_DATA ofSync;
extern VEHICLEID wCurrentVehicleID;
extern BYTE byteCurrentSeatID;
extern bool bSpawned;

#endif
