#ifndef SAMPSRV_PLAYER_H
#define SAMPSRV_PLAYER_H

#define PLAYER_STATE_NONE						0
#define PLAYER_STATE_ONFOOT						1
#define PLAYER_STATE_DRIVER						2
#define PLAYER_STATE_PASSENGER					3
#define PLAYER_STATE_EXIT_VEHICLE				4
#define PLAYER_STATE_ENTER_VEHICLE_DRIVER		5
#define PLAYER_STATE_ENTER_VEHICLE_PASSENGER	6
#define PLAYER_STATE_WASTED						7
#define PLAYER_STATE_SPAWNED					8

#define UPDATE_TYPE_NONE		0
#define UPDATE_TYPE_ONFOOT		1
#define UPDATE_TYPE_INCAR		2
#define UPDATE_TYPE_PASSENGER	3

#pragma pack(1)
typedef struct _C_VECTOR1 {
	short X,Y,Z;
} C_VECTOR1;

#pragma pack(1)
typedef struct _PLAYER_SPAWN_INFO
{
	BYTE byteTeam;
	int iSkin;
	VECTOR vecPos;
	float fRotation;
	int iSpawnWeapons[3];
	int iSpawnWeaponsAmmo[3];
} PLAYER_SPAWN_INFO;

#pragma pack(1)
typedef struct _ONFOOT_SYNC_DATA
{
	WORD lrAnalog;
	WORD udAnalog;
	WORD wKeys;
	VECTOR vecPos;
	float fRotation;
	BYTE byteHealth;
	BYTE byteArmour;
	BYTE byteCurrentWeapon;
	VECTOR vecMoveSpeed;
} ONFOOT_SYNC_DATA;

#pragma pack(1)
typedef struct _AIM_SYNC_DATA
{
	BYTE byteCamMode;
	C_VECTOR1 cvecAimf1;
	C_VECTOR1 cvecAimf2;
	VECTOR vecAimPos;
	float fAimZ;
} AIM_SYNC_DATA;

#pragma pack(1)
typedef struct _INCAR_SYNC_DATA
{
	BYTE byteVehicleID;
	WORD lrAnalog;
	WORD udAnalog;
	WORD wKeys;
	C_VECTOR1 cvecRoll;
	C_VECTOR1 cvecDirection;
	VECTOR vecPos;
	VECTOR vecMoveSpeed;
	float fCarHealth;
	BYTE bytePlayerHealth;
	BYTE bytePlayerArmour;
	BYTE byteCurrentWeapon;
	BYTE byteSirenOn;
	BYTE byteLandingGearState;
} INCAR_SYNC_DATA;

#pragma pack(1)
typedef struct _PASSENGER_SYNC_DATA
{
	BYTE byteVehicleID;
	BYTE byteSeatID;
	BYTE byteCurrentWeapon;
	BYTE bytePlayerHealth;
	WORD wKeys;
	VECTOR vecPos;
} PASSENGER_SYNC_DATA;

//----------------------------------------------------

#pragma pack(1)
class CPlayer
{
private:
	BYTE					m_bytePlayerID;
	BYTE					m_byteUpdateFromNetwork;

	PLAYER_SPAWN_INFO		m_SpawnInfo;
	BOOL					m_bHasSpawnInfo;

	// Information that is synced.
	ONFOOT_SYNC_DATA		m_ofSync;
	INCAR_SYNC_DATA			m_icSync;
	PASSENGER_SYNC_DATA		m_psSync;
	AIM_SYNC_DATA			m_aimSync;

	BOOL					m_bHasAimUpdates;
	BYTE					m_byteSeatID;
	BYTE					m_byteState;

	VECTOR					m_vecCheckpoint;
	float					m_fCheckpointSize;
	BOOL					m_bInCheckpoint;

public:

	BYTE					m_byteVehicleID;
	DWORD					m_dwColor;
	BOOL					m_bCheckpointEnabled;
	int						m_iInteriorId;

	void SetState(BYTE byteState);
	BYTE GetState() { return m_byteState; };

	CPlayer();
	~CPlayer() {};

	float	m_fHealth;
	VECTOR  m_vecPos;
	float	m_fRotation;

	BOOL IsActive() {
		if( m_byteState != PLAYER_STATE_NONE ) { return TRUE; }
		return FALSE;
	};

	void Deactivate() {
		m_bHasSpawnInfo = FALSE;
		memset(&m_SpawnInfo,0,sizeof(PLAYER_SPAWN_INFO));
		m_dwColor = 0;
		m_byteState = PLAYER_STATE_NONE;
	};

	void UpdatePosition(float x, float y, float z);

	// Process this player during the server loop.
	void Process();
	void BroadcastSyncData();
	void Say(PCHAR szText, BYTE byteTextLength);
	void Privmsg(BYTE byteToPlayerID, PCHAR szText, BYTE byteTextLength);
	void TeamPrivmsg(PCHAR szText, BYTE byteTextLength);
	void SetID(BYTE bytePlayerID) { m_bytePlayerID = bytePlayerID; };

	void StoreOnFootFullSyncData(ONFOOT_SYNC_DATA * pofSync);
	void StoreInCarFullSyncData(INCAR_SYNC_DATA * picSync);
	void StorePassengerFullSyncData(PASSENGER_SYNC_DATA *ppsSync);
	void StoreAimSyncData(AIM_SYNC_DATA *paimSync);
	void SetSpawnInfo(PLAYER_SPAWN_INFO *pSpawn);

	PLAYER_SPAWN_INFO * GetSpawnInfo() { return &m_SpawnInfo; };

	void HandleDeath(BYTE byteReason, BYTE byteWhoWasResponsible);
	void Spawn();
	void SpawnForWorld(BYTE byteTeam, int iSkin, VECTOR * vecPos, float fRotation);
	void SpawnForPlayer(BYTE byteForPlayerID);

	void EnterVehicle(BYTE byteVehicleID,BYTE bytePassenger);
	void ExitVehicle(BYTE byteVehicleID);

	void SetPlayerColor(DWORD dwColor);
	DWORD GetPlayerColor() { return m_dwColor; };

	void SetCheckpoint(float fX, float fY, float fZ, float fSize);
	void ToggleCheckpoint(BOOL bEnabled);

	BOOL IsInCheckpoint() { return m_bInCheckpoint; };
	BYTE GetTeam() { return m_SpawnInfo.byteTeam; };
};

#endif

//----------------------------------------------------
// EOF
