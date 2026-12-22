//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
//----------------------------------------------------------

#pragma once

#define PLAYER_STATE_NONE						0
#define PLAYER_STATE_ONFOOT						1
#define PLAYER_STATE_DRIVER						2
#define PLAYER_STATE_PASSENGER					3
#define PLAYER_STATE_EXIT_VEHICLE				4
#define PLAYER_STATE_ENTER_VEHICLE_DRIVER		5
#define PLAYER_STATE_ENTER_VEHICLE_PASSENGER	6
#define PLAYER_STATE_WASTED						7
#define PLAYER_STATE_SPAWNED					8

#define UPDATE_TYPE_NONE				0
#define UPDATE_TYPE_ONFOOT				1
#define UPDATE_TYPE_INCAR				2
#define UPDATE_TYPE_PASSENGER			3

#define VALID_KILL						1
#define TEAM_KILL						2
#define SELF_KILL						3

//----------------------------------------------------

#pragma pack(1)
class CRemotePlayer
{
public:

	CPlayerPed			*m_pPlayerPed;
	CVehicle			*m_pCurrentVehicle;
	BYTE				m_bytePlayerID;
	BYTE				m_byteUpdateFromNetwork;
	BYTE				m_byteState;
	BYTE				m_byteVehicleID;
	BYTE				m_byteSeatID;
	BYTE				m_byteTeam;
	BOOL				m_bPassengerDriveByMode;

	ONFOOT_SYNC_DATA	m_ofSync;
	INCAR_SYNC_DATA		m_icSync;
	PASSENGER_SYNC_DATA m_psSync;
	AIM_SYNC_DATA		m_aimSync;

	float				m_fReportedHealth;
	float				m_fReportedArmour;
	DWORD				m_dwWaitForEntryExitAnims;
	VECTOR				m_vecReferencePosition;

public:

	int					m_iIsInAModShop;

	CRemotePlayer();
	~CRemotePlayer();

	BYTE GetState() { return m_byteState; };
	void SetState(BYTE byteState) { m_byteState = byteState; };

	// Process this player during the server loop.
	void Process();

	void HandlePlayerPedStreaming();
	void HandleVehicleEntryExit();

	void Say(unsigned char * szText);
	void Privmsg(PCHAR szText);
	void TeamPrivmsg(PCHAR szText);
	void SetID(BYTE bytePlayerID) { m_bytePlayerID = bytePlayerID; };
	BYTE GetID() { return m_bytePlayerID; };
	CPlayerPed * GetPlayerPed() { return m_pPlayerPed; };

	BOOL IsActive() { return m_byteState != PLAYER_STATE_NONE; };
	void Deactivate() { m_byteState = PLAYER_STATE_NONE; };

	void UpdateOnFootPositionAndSpeed(VECTOR *vecPos, VECTOR *vecMoveSpeed);
	void UpdateInCarMatrixAndSpeed(MATRIX4X4 mat, VECTOR vecMove);
	void UpdateTrainDriverMatrixAndSpeed(MATRIX4X4 *matWorld,VECTOR *vecMoveSpeed);

	void StoreOnFootFullSyncData(ONFOOT_SYNC_DATA * pofSync);
	void StoreInCarFullSyncData(INCAR_SYNC_DATA * picSync);
	void StorePassengerFullSyncData(PASSENGER_SYNC_DATA *ppsSync);
	void UpdateAimFromSyncData(AIM_SYNC_DATA *paimSync);

	BOOL Spawn(BYTE byteTeam, int iSkin, VECTOR * vecPos, float fRotation, DWORD dwColor);

	void ResetAllSyncAttributes();
	void HandleDeath();

	float GetDistanceFromLocalPlayer();

	void SetPlayerColor(DWORD dwColor);
	DWORD GetPlayerColorAsRGBA();
	DWORD GetPlayerColorAsARGB();
	float GetReportedHealth() { return m_fReportedHealth; };
	float GetReportedArmour() { return m_fReportedArmour; };

	void EnterVehicle(BYTE byteVehicleID, BOOL bPassenger);
	void ExitVehicle();
};

//----------------------------------------------------
