//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
//----------------------------------------------------------

#pragma once

#define GAMESTATE_NONE			0 // used for debugging modes and such
#define GAMESTATE_CONNECTING	1
#define GAMESTATE_CONNECTED		2
#define GAMESTATE_AWAIT_JOIN	3
#define GAMESTATE_DISCONNECTED  4
#define GAMESTATE_RESTARTING	5

//----------------------------------------------------

#pragma pack(1)
class CNetGame
{
private:

	CPlayerPool			*m_pPlayerPool;
	CVehiclePool		*m_pVehiclePool;
	RakClientInterface	*m_pRakClient;

	int			m_iGameState;
	BOOL		m_bLanMode;

	void UpdateNetwork();

	// Packet handlers
	void Packet_PlayerSync(Packet *p);
	void Packet_AimSync(Packet *p);
	void Packet_VehicleSync(Packet *p);
	void Packet_PassengerSync(Packet *p);
	void Packet_ConnectionSucceeded(Packet *p);
	void Packet_RSAPublicKeyMismatch(Packet* packet);
	void Packet_ConnectionBanned(Packet* packet);
	void Packet_NoFreeIncomingConnections(Packet* packet);
	void Packet_DisconnectionNotification(Packet* packet);
	void Packet_ConnectionLost(Packet* packet);
	void Packet_InvalidPassword(Packet* packet);
	void Packet_ModifiedPacket(Packet* packet);
	void Packet_RemotePortRefused(Packet* packet);

public:

	int			m_iSpawnsAvailable;
	BYTE		m_byteShowPlayerMarkers;
	BYTE		m_byteShowPlayerTags;
	BYTE		m_byteWorldTime;
	float		m_WorldBounds[4];
	BYTE		m_byteFriendlyFire;

	char		m_szHostName[255];
	char		m_szHostOrIp[128];
	int			m_iPort;

	CNetGame(PCHAR szHostOrIp,int iPort,PCHAR szPlayerName,PCHAR szPass);
	~CNetGame();

	CPlayerPool * GetPlayerPool() { return m_pPlayerPool; };
	CVehiclePool * GetVehiclePool() { return m_pVehiclePool; };
	RakClientInterface * GetRakClient() { return m_pRakClient; };

	int GetGameState() { return m_iGameState; };
	void SetGameState(int iGameState) { m_iGameState = iGameState; };
	BOOL IsLanMode() { return m_bLanMode; };
	void SetLanMode(BOOL bMode) { m_bLanMode = bMode; };

	void InitGameLogic();
	void Process();

	void UpdatePlayerScoresAndPings();
	void ResetVehiclePool();
	void ShutdownForGameModeRestart();
};

//----------------------------------------------------
