/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: player.h,v 1.30 2006/05/07 15:35:32 kyeman Exp $

*/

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
#define PLAYER_STATE_SPECTATING					9

#define UPDATE_TYPE_NONE		0
#define UPDATE_TYPE_ONFOOT		1
#define UPDATE_TYPE_INCAR		2
#define UPDATE_TYPE_PASSENGER	3
#define UPDATE_TYPE_SPECTATOR	4

#define SPECTATE_TYPE_NONE		0
#define SPECTATE_TYPE_PLAYER	1
#define SPECTATE_TYPE_VEHICLE	2

#define SPECIAL_ACTION_NONE				0
#define SPECIAL_ACTION_USEJETPACK		2
#define SPECIAL_ACTION_DANCE1			5
#define SPECIAL_ACTION_DANCE2			6
#define SPECIAL_ACTION_DANCE3			7
#define SPECIAL_ACTION_DANCE4			8
#define SPECIAL_ACTION_HANDSUP			10
#define SPECIAL_ACTION_USECELLPHONE		11
#define SPECIAL_ACTION_SITTING			12
#define SPECIAL_ACTION_STOPUSECELLPHONE 13

#define BULLET_HIT_TYPE_NONE			0
#define BULLET_HIT_TYPE_PLAYER			1
#define BULLET_HIT_TYPE_VEHICLE			2
#define BULLET_HIT_TYPE_OBJECT	3
#define BULLET_HIT_TYPE_PLAYER_OBJECT	4

#define RECORDING_TYPE_DRIVER			1
#define RECORDING_TYPE_ONFOOT			2

#define MAX_PLAYER_ATTACHED_OBJECTS		10
#define NUM_WEAPON_SKILLS				11
#define MAX_STREAMED_PLAYERS			200
#define MAX_STREAMED_VEHICLES			700
#define MAX_STREAMED_ACTORS				50

#pragma pack(1)
typedef struct _QUATERNION
{
	float w,x,y,z;
} QUATERNION;

#pragma pack(1)
typedef struct _PLAYER_SPAWN_INFO
{
	BYTE byteTeam;
	int iSkin;
	int iCustomModel;
	BYTE byteUnused;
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
	QUATERNION quatRotation;
	BYTE byteHealth;
	BYTE byteArmour;
	BYTE byteCurrentWeapon : 6;
	BYTE byteAim : 2;
	BYTE byteSpecialAction;
	VECTOR vecMoveSpeed;
	VECTOR vecSurfOffsets;
	VEHICLEID SurfVehicleId;
	DWORD dwAnimation;
} ONFOOT_SYNC_DATA;

#pragma pack(1)
typedef struct _INCAR_SYNC_DATA
{
	VEHICLEID VehicleID;
	WORD lrAnalog;
	WORD udAnalog;
	WORD wKeys;
	QUATERNION quatRotation;
	VECTOR vecPos;
	VECTOR vecMoveSpeed;
	float fCarHealth;
	BYTE bytePlayerHealth;
	BYTE bytePlayerArmour;
	BYTE byteCurrentWeapon : 6;
	BYTE byteAim : 2;
	BYTE byteSirenOn;
	BYTE byteLandingGearState;
	VEHICLEID TrailerID;
	union
	{
		DWORD dwModelData;	// hydra thrust angle, bike lean
		float fTrainSpeed;
	};
} INCAR_SYNC_DATA;

#pragma pack(1)
typedef struct _AIM_SYNC_DATA
{
	BYTE byteCamMode;
	VECTOR vecAimf1;
	VECTOR vecAimPos;
	float fAimZ;
	BYTE byteCamExtZoom : 6;	// 0-63 normalized
	BYTE byteWeaponState : 2;	// see eWeaponState
	BYTE byteAspectRatio;
} AIM_SYNC_DATA;

#pragma pack(1)
typedef struct _TRAILER_SYNC_DATA
{
	VEHICLEID TrailerID;
	VECTOR vecPos;
	QUATERNION quatRotation;
	VECTOR vecMoveSpeed;
	VECTOR vecTurnSpeed;
} TRAILER_SYNC_DATA;

#pragma pack(1)
typedef struct _PASSENGER_SYNC_DATA
{
	VEHICLEID VehicleID;
	BYTE byteSeatFlags : 6;
	BYTE byteDriveBy : 1;
	BYTE byteCuffed : 1;
	BYTE byteCurrentWeapon : 6;
	BYTE byteAim : 2;
	BYTE bytePlayerHealth;
	BYTE bytePlayerArmour;
	WORD lrAnalog;
	WORD udAnalog;
	WORD wKeys;
	VECTOR vecPos;
} PASSENGER_SYNC_DATA;

#pragma pack(1)
typedef struct _SPECTATOR_SYNC_DATA
{
	WORD lrAnalog;
	WORD udAnalog;
	WORD wKeys;
	VECTOR vecPos;
} SPECTATOR_SYNC_DATA;

#pragma pack(1)
typedef struct _UNOCCUPIED_SYNC_DATA
{
	VEHICLEID VehicleID;
	BYTE byteSeatID;
	VECTOR vecRight;
	VECTOR vecUp;
	VECTOR vecPos;
	VECTOR vecMoveSpeed;
	VECTOR vecTurnSpeed;
	float fHealth;
} UNOCCUPIED_SYNC_DATA;

#pragma pack(1)
typedef struct _BULLET_SYNC_DATA
{
	BYTE byteHitType;
	WORD wHitID;
	VECTOR vecOrigin;
	VECTOR vecHitPos;
	VECTOR vecHitOffset;
	BYTE byteWeaponID;
} BULLET_SYNC_DATA;

#pragma pack(1)
typedef struct _CAMERA_TARGETS
{
	WORD wObjectID;
	VEHICLEID VehicleID;
	PLAYERID PlayerID;
	WORD wActorID;
} CAMERA_TARGETS;

#pragma pack(1)
typedef struct _ATTACHED_OBJECT
{
	int iModel;
	int iBone;
	VECTOR vecOffset;
	VECTOR vecRotation;
	VECTOR vecScale;
	DWORD dwMaterialColor1;
	DWORD dwMaterialColor2;
} ATTACHED_OBJECT;


//----------------------------------------------------

#pragma pack(1)
class CPlayer
{
public:
	// Information that is synced.
	AIM_SYNC_DATA			m_aimSync;
	CAMERA_TARGETS			m_CameraTargets;
	INCAR_SYNC_DATA			m_icSync;
	PASSENGER_SYNC_DATA		m_psSync;
	ONFOOT_SYNC_DATA		m_ofSync;
	UNOCCUPIED_SYNC_DATA	m_ucSync;
	SPECTATOR_SYNC_DATA		m_spSync;
	TRAILER_SYNC_DATA		m_trSync;
	DWORD					m_dwLastOnFootSyncTick;
	DWORD					m_dwLastInCarSyncTick;

	// What is streamed in for this player
	BYTE					m_bPlayerStreamedIn[MAX_PLAYERS];
	BYTE					m_bVehicleStreamedIn[MAX_VEHICLES];
	BYTE					m_bVehicleParams[MAX_VEHICLES];
	BYTE					m_bLabelStreamedIn[MAX_3DTEXT_GLOBAL];
	BYTE					m_bPickupStreamedIn[MAX_PICKUPS];
	BYTE					m_bActorStreamedIn[MAX_ACTORS];
	int						m_iStreamedPlayers;
	int						m_iStreamedVehicles;
	int						m_iStreamedUnused;
	int						m_iStreamedLabels;
	int						m_iStreamedPickups;
	int						m_iStreamedActors;

	BOOL					m_bPositionSet;		// SetPlayerPos was used, the client may still send old positions
	int						m_iPositionSetTick;
	VECTOR					m_vecPositionSet;

	BOOL					m_bCameraTargetEnabled;
	BOOL					m_bSpawnRequested;
	int						m_iControllable;

	VECTOR					m_vecPos;
	float					m_fHealth;
	float					m_fArmour;
	QUATERNION				m_quatRotation;
	float					m_fRotation;
	VECTOR					m_vecMoveSpeed;
	WORD					m_lrAnalog;
	WORD					m_udAnalog;
	DWORD					m_dwKeys;
	DWORD					m_dwLastKeys;
	BOOL					m_bEditingObject;
	BOOL					m_bEditingAttachedObject;
	WORD					m_wDialogID;
	BOOL					m_bHasJoined;

	CPlayerTextDraws		*m_pTextDraws;
	CPlayer3DLabels			*m_pLabels;

	PLAYERID				m_PlayerID;
	int						m_iUpdateFromNetwork;

	ATTACHED_OBJECT			m_AttachedObjects[MAX_PLAYER_ATTACHED_OBJECTS];
	BOOL					m_bAttachedObjectSlotState[MAX_PLAYER_ATTACHED_OBJECTS];

	BOOL					m_bHasAimUpdates;
	BOOL					m_bHasTrailerUpdates;
	BOOL					m_bHasUnoccupiedUpdates;
	BYTE					m_byteState;

	VECTOR					m_vecCheckpoint;
	float					m_fCheckpointSize;
	BOOL					m_bInCheckpoint;

	VECTOR					m_vecRaceCheckpoint;
	VECTOR					m_vecRaceNextCheckpoint;
	BYTE					m_byteRaceCheckpointType;
	float					m_fRaceCheckpointSize;
	BOOL					m_bInRaceCheckpoint;

	BOOL					m_bInModShop;
	WORD					m_wSkillLevel[NUM_WEAPON_SKILLS];
	int						m_iLastMarkersTick;

	PLAYER_SPAWN_INFO		m_SpawnInfo;
	BOOL					m_bHasSpawnInfo;
	BYTE					m_byteWantedLevel;
	BYTE					m_byteFightingStyle;
	BYTE					m_byteSeatID;
	VEHICLEID				m_VehicleID;
	DWORD					m_dwColor;
	BOOL					m_bCheckpointEnabled;
	BOOL					m_bRaceCheckpointEnabled;
	int						m_iInteriorId;

	// Weapon data
	DWORD					m_dwSlotAmmo[13];
	BYTE					m_byteSlotWeapon[13];
	BYTE					m_byteCurrentWeapon;
	PLAYERID				m_TargetPlayerID;
	WORD					m_TargetActorID;
	int						m_iLastShotTick;
	BYTE					m_byteLastShotWeapon;
	BULLET_SYNC_DATA		m_LastBullet;

	BYTE					m_byteTime; // Uses
	float					m_fGameTime; // Time in seconds (game minutes)

	BYTE					m_byteSpectateType;
	DWORD					m_SpectateID; // Vehicle or player id

	int						m_iLastStreamTick;
	bool					m_bStreamingBlocked;

	int						m_iRecordingType;
	FILE					*m_pRecordingFile;
	int						m_iRecordingStartTick;
	char					m_szUnused[9];

	CPlayerVars				*m_pPlayerVars;
	CFileTransfer			*m_pFileTransfer;

	CPlayer();
	~CPlayer();

	ONFOOT_SYNC_DATA* GetOnFootSyncData() { return &m_ofSync; }
	INCAR_SYNC_DATA* GetInCarSyncData() { return &m_icSync; }
	PASSENGER_SYNC_DATA* GetPassengerSyncData() { return &m_psSync; }
	AIM_SYNC_DATA* GetAimSyncData() { return &m_aimSync; }
	SPECTATOR_SYNC_DATA* GetSpectatorSyncData() { return &m_spSync; }

	void SetState(BYTE byteState);
	BYTE GetState() { return m_byteState; };

	BOOL IsActive() {
		if( m_byteState != PLAYER_STATE_NONE && m_byteState != PLAYER_STATE_SPECTATING ) { return TRUE; }
		return FALSE;
	};

	BYTE IsVehicleStreamedIn(VEHICLEID VehicleID) {
		if(VehicleID >= MAX_VEHICLES) return 0;
		return m_bVehicleStreamedIn[VehicleID];
	};
	BYTE IsPlayerStreamedIn(PLAYERID PlayerID) {
		if(PlayerID >= MAX_PLAYERS) return 0;
		return m_bPlayerStreamedIn[PlayerID];
	};
	BYTE IsLabelStreamedIn(WORD wLabelID) {
		if(wLabelID >= MAX_3DTEXT_GLOBAL) return 0;
		return m_bLabelStreamedIn[wLabelID];
	};
	BYTE IsPickupStreamedIn(int iPickup) {
		if(iPickup >= MAX_PICKUPS) return 0;
		return m_bPickupStreamedIn[iPickup];
	};
	BYTE IsActorStreamedIn(WORD wActorID) {
		if(wActorID >= MAX_ACTORS) return 0;
		return m_bActorStreamedIn[wActorID];
	};

	void StreamPlayerIn(PLAYERID PlayerID);
	void StreamPlayerOut(PLAYERID PlayerID);
	void StreamVehicleIn(VEHICLEID VehicleID, bool bCheckDistance);
	void StreamVehicleOut(VEHICLEID VehicleID);
	void StreamLabelIn(WORD wLabelID);
	void StreamLabelOut(WORD wLabelID);
	void StreamPickupIn(int iPickup);
	void StreamPickupOut(int iPickup);
	void StreamAllPickupsOut();
	void StreamActorIn(WORD wActorID);
	void StreamActorOut(WORD wActorID);
	void ProcessStreaming();

	void Reset();
	void UpdatePosition(float x, float y, float z, bool bForceStream);
	void SetExpectedPosition(float x, float y, float z);

	// Process this player during the server loop.
	void Process(float fElapsedTime);
	void BroadcastSyncData();
	void Say(unsigned char * szText, BYTE byteTextLength);
	void SetID(PLAYERID PlayerID) {
		m_PlayerID = PlayerID;
		if(m_pTextDraws) m_pTextDraws->SetID(PlayerID);
		if(m_pLabels) m_pLabels->SetID(PlayerID);
		if(m_pFileTransfer) m_pFileTransfer->SetID(PlayerID);
	};

	CPlayer3DLabels * GetLabels() { return m_pLabels; };
	CFileTransfer * GetFileTransfer() { return m_pFileTransfer; };

	void StoreOnFootFullSyncData(ONFOOT_SYNC_DATA * pofSync, DWORD dwTick);
	void StoreInCarFullSyncData(INCAR_SYNC_DATA * picSync, DWORD dwTick);
	void StorePassengerFullSyncData(PASSENGER_SYNC_DATA *ppsSync);
	void StoreSpectatorFullSyncData(SPECTATOR_SYNC_DATA *pspSync);
	void StoreAimSyncData(AIM_SYNC_DATA *paimSync);
	void StoreTrailerFullSyncData(TRAILER_SYNC_DATA* trSync);
	BOOL StoreUnoccupiedSyncData(UNOCCUPIED_SYNC_DATA* pucSync);
	void StoreCameraTargets(CAMERA_TARGETS *pTargets);
	bool CheckBulletSyncData(BULLET_SYNC_DATA* pbtSync);
	void ProcessBulletSync(BULLET_SYNC_DATA* pbtSync);
	void ToggleCameraTarget(BOOL bEnabled);
	void SetSpawnInfo(PLAYER_SPAWN_INFO *pSpawn);

	PLAYER_SPAWN_INFO * GetSpawnInfo() { return &m_SpawnInfo; };

	void HandleDeath(BYTE byteReason, PLAYERID WhoWasResponsible);
	void Spawn();
	void SpawnForPlayer(PLAYERID ForPlayerID);

	void EnterVehicle(VEHICLEID VehicleID,BYTE bytePassenger);
	void ExitVehicle(VEHICLEID VehicleID);

	void SetPlayerColor(DWORD dwColor);
	DWORD GetPlayerColor() { return m_dwColor; };

	void SetCheckpoint(float fX, float fY, float fZ, float fSize);
	void ToggleCheckpoint(BOOL bEnabled);
	void SetRaceCheckpoint(int iType, float fX, float fY, float fZ, float fNX, float fNY, float fNZ, float fSize);
	void ToggleRaceCheckpoint(BOOL bEnabled);

	BOOL IsSpawnRequested() { return m_bSpawnRequested; };
	void SetStreamingBlocked(bool bBlocked) { m_bStreamingBlocked = bBlocked; };

	BOOL IsInCheckpoint() { return m_bInCheckpoint; };
	BOOL IsInRaceCheckpoint() { return m_bInRaceCheckpoint; };
	BYTE GetTeam() { return m_SpawnInfo.byteTeam; };
	BYTE GetCurrentWeapon() { return m_ofSync.byteCurrentWeapon; };

	void SetWeaponSlot(BYTE byteSlot, DWORD dwWeapon, DWORD dwAmmo);

	DWORD GetSlotWeapon(BYTE bSlot) { return m_byteSlotWeapon[bSlot]; };
	DWORD GetSlotAmmo(BYTE bSlot) { return m_dwSlotAmmo[bSlot]; };
	int GetWeaponSlot(BYTE byteWeaponID);
	void SetCurrentWeapon(BYTE byteWeaponID);
	void SetSkillLevel(int iSkill, WORD wLevel);
	void SetWantedLevel(BYTE byteLevel) { m_byteWantedLevel = byteLevel; };
	BYTE GetWantedLevel() { return m_byteWantedLevel; };

	void SetAttachedObject(int iSlot, ATTACHED_OBJECT *pObject);
	void RemoveAttachedObject(int iSlot);
	BOOL IsAttachedObjectSlotUsed(int iSlot);
	void SendAttachedObject(PLAYERID ForPlayerID, int iSlot);

	void EnterExitModShop(VEHICLEID VehicleID, int iEnterExit, int iInterior);
	void SendClientCheck(BYTE byteType, int iMemAddr, WORD wMemOffset, WORD wByteCount);

	void SetTime(BYTE byteHour, BYTE byteMinute);
	void SetClock(BYTE byteClock);
	int GetPing();
	void SendIngameTimer();
	void UpdateMarkers();

	BOOL StartRecording(int iType, char *szName);
	void StopRecording();

	float GetCameraAspectRatio() { return (float)m_aimSync.byteAspectRatio / 255.0f + 1.0f; };
	float GetCameraZoom() {
		float fZoom = (float)m_aimSync.byteCamExtZoom / 63.0f;
		return (35.0f * fZoom) + 35.0f;
	};
	float GetDistance(float x, float y, float z);
	float GetDistanceSquared3D(float x, float y, float z);
	float GetDistanceSquared(float x, float y);

	void CheckKeyUpdatesForScript();

	BYTE GetSpecialAction() {
		if(GetState() == PLAYER_STATE_ONFOOT) return m_ofSync.byteSpecialAction;
		return SPECIAL_ACTION_NONE;
	};
};

#endif

//----------------------------------------------------
// EOF

