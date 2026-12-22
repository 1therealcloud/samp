//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
//----------------------------------------------------------

#pragma once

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
	BYTE byteCurrentWeapon;		// top bit: jetpack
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
	DWORD dwHydraThrustAngle;
} INCAR_SYNC_DATA;

#pragma pack(1)
typedef struct _PASSENGER_SYNC_DATA
{
	BYTE byteVehicleID;
	BYTE byteSeatFlags;			// top bit: passenger driveby
	BYTE byteCurrentWeapon;
	BYTE bytePlayerHealth;
	WORD wKeys;
	VECTOR vecPos;
} PASSENGER_SYNC_DATA;

//----------------------------------------------------------

#pragma pack(1)
class CLocalPlayer
{
private:

	PLAYER_SPAWN_INFO		m_SpawnInfo;
	BOOL					m_bHasSpawnInfo;
	ULONG					m_ulThisSyncFrame;
	ULONG					m_ulLastSyncFrame;
	CHAR					m_szPlayerName[256];
	WORD					m_wLastKeys;
	DWORD					m_dwLastSendTick;
	DWORD					m_dwLastStatsUpdateTick;
	BOOL					m_bPassengerDriveByMode;

	// SPAWNING STUFF
	BOOL					m_bClearedToSpawn;
	DWORD					m_dwLastSpawnSelectionTick;// delays left and right selection
	DWORD					m_dwInitialSelectionTick;// delays initial selection
	int						m_iCurSpawnAnimIndex;

public:

	CPlayerPed				*m_pPlayerPed;
	BOOL					m_bIsActive;
	BOOL					m_bIsWasted;
	BOOL					m_bWantsAnotherClass;
	int						m_iSelectedClass;
	BOOL					m_bWaitingForSpawnRequestReply;

	CLocalPlayer();
	~CLocalPlayer(){};

	BOOL IsActive() { return m_bIsActive; };
	BOOL IsWasted() { return m_bIsWasted; };

	BOOL Process();
	void HandlePassengerEntry();

	void SendOnFootFullSyncData();
	void SendAimSyncData();
	void SendInCarFullSyncData();
	void SendPassengerFullSyncData();

	int  GetOptimumInCarSendRate();
	int  GetOptimumOnFootSendRate();

	void SendWastedNotification();

	void RequestClass(int iClass);
	void RequestSpawn();

	void SetSpawnInfo(PLAYER_SPAWN_INFO *pSpawn);

	BOOL Spawn();

	CPlayerPed * GetPlayerPed() { return m_pPlayerPed; };

	void Say(PCHAR szText);
	void Msg(BYTE byteToPlayer, PCHAR szText);
	void TeamMsg(PCHAR szText);

	void SendEnterVehicleNotification(BYTE byteVehicleID,BOOL bPassenger);
	void SendExitVehicleNotification(BYTE byteVehicleID);

	void SetPlayerColor(DWORD dwColor);
	DWORD GetPlayerColorAsRGBA();
	DWORD GetPlayerColorAsARGB();
	void ProcessOnFootWorldBounds();
	void ProcessInCarWorldBounds();

	void SendStatsUpdate();

	void HandleClassSelectionOutcome(BOOL bOutcome);
	void HandleClassSelection();
	void ProcessClassSelection();
	void ApplySpawnAnim(int iSpawnAnimIndex);
	BOOL IsClearedToSpawn() { return m_bClearedToSpawn; };
	void ReturnToClassSelection() { m_bWantsAnotherClass = TRUE; };
};

//----------------------------------------------------------
