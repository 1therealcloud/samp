/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		net/netgame.cpp
	desc:
		Network of the npc.

*/

#include <assert.h>

#include "../main.h"

ONFOOT_SYNC_DATA ofSync;
INCAR_SYNC_DATA icSync;
PASSENGER_SYNC_DATA psSync; // not used
BYTE byteMyState;
BYTE byteCurrentSeatID = 0;

ONFOOT_SYNC_DATA PlayersOnFootSyncInfo[MAX_PLAYERS];
INCAR_SYNC_DATA PlayersInCarSyncInfo[MAX_PLAYERS];
PASSENGER_SYNC_DATA PlayersPassengerSyncInfo[MAX_PLAYERS];
BOOL bIsPlayerAdded[MAX_PLAYERS];
BOOL bIsVehicleAdded[MAX_VEHICLES];
BYTE bytePlayerStates[MAX_PLAYERS];

VEHICLEID wCurrentVehicleID = INVALID_VEHICLE_ID;
bool bSpawned = false;

char szNPCModeFile[MAX_PATH+1];

DWORD *pdwRecordTimes = NULL;
ONFOOT_SYNC_DATA *pOnFootRecords = NULL;
INCAR_SYNC_DATA *pInCarRecords = NULL;
DWORD dwRecordCount = 0;

//----------------------------------------------------

// 0x415ea0
void CNetGame::SetPlayerAdded(PLAYERID playerId, BOOL bAdded)
{
	if(playerId < MAX_PLAYERS) bIsPlayerAdded[playerId] = bAdded;
}

//----------------------------------------------------

// 0x415ec0
void CNetGame::SetVehicleAdded(VEHICLEID VehicleID, BOOL bAdded)
{
	if(VehicleID < MAX_VEHICLES) bIsVehicleAdded[VehicleID] = bAdded;
}

//----------------------------------------------------

void CNetGame::SetPlayerState(PLAYERID playerId, BYTE byteState)
{
	if(playerId >= MAX_PLAYERS)
		return;
	bytePlayerStates[playerId] = byteState;
}

//----------------------------------------------------

// 0x415ee0
BYTE CNetGame::GetPlayerState(PLAYERID playerId)
{
	if(playerId >= MAX_PLAYERS)
		return 0;
	if(!bIsPlayerAdded[playerId])
		return 0;
	return bytePlayerStates[playerId];
}

//----------------------------------------------------

// 0x415f10
BOOL CNetGame::GetPlayerPos(PLAYERID playerId, VECTOR *vecPos)
{
	if(playerId >= MAX_PLAYERS)
		return FALSE;
	if(!bIsPlayerAdded[playerId])
		return FALSE;

	if(bytePlayerStates[playerId] == PLAYER_STATE_ONFOOT) {
		vecPos->X = PlayersOnFootSyncInfo[playerId].vecPos.X;
		vecPos->Y = PlayersOnFootSyncInfo[playerId].vecPos.Y;
		vecPos->Z = PlayersOnFootSyncInfo[playerId].vecPos.Z;
		return TRUE;
	}

	if(bytePlayerStates[playerId] == PLAYER_STATE_DRIVER) {
		vecPos->X = PlayersInCarSyncInfo[playerId].vecPos.X;
		vecPos->Y = PlayersInCarSyncInfo[playerId].vecPos.Y;
		vecPos->Z = PlayersInCarSyncInfo[playerId].vecPos.Z;
		return TRUE;
	}

	if(bytePlayerStates[playerId] == PLAYER_STATE_PASSENGER) {
		vecPos->X = PlayersPassengerSyncInfo[playerId].vecPos.X;
		vecPos->Y = PlayersPassengerSyncInfo[playerId].vecPos.Y;
		vecPos->Z = PlayersPassengerSyncInfo[playerId].vecPos.Z;
		return TRUE;
	}

	return FALSE;
}

//----------------------------------------------------

// 0x415fd0
VEHICLEID CNetGame::GetPlayerVehicleID(PLAYERID playerId)
{
	if(playerId >= MAX_PLAYERS)
		return INVALID_VEHICLE_ID;
	if(!bIsPlayerAdded[playerId])
		return INVALID_VEHICLE_ID;

	if(bytePlayerStates[playerId] == PLAYER_STATE_DRIVER)
		return PlayersInCarSyncInfo[playerId].VehicleID;
	if(bytePlayerStates[playerId] == PLAYER_STATE_PASSENGER)
		return PlayersPassengerSyncInfo[playerId].VehicleID;
	return INVALID_VEHICLE_ID;
}

//----------------------------------------------------

// 0x416020
BYTE CNetGame::GetPlayerArmedWeapon(PLAYERID playerId)
{
	if(playerId >= MAX_PLAYERS)
		return 0;
	if(!bIsPlayerAdded[playerId])
		return 0;

	if(bytePlayerStates[playerId] == PLAYER_STATE_ONFOOT)
		return PlayersOnFootSyncInfo[playerId].byteCurrentWeapon;
	if(bytePlayerStates[playerId] == PLAYER_STATE_DRIVER)
		return PlayersInCarSyncInfo[playerId].byteCurrentWeapon;
	if(bytePlayerStates[playerId] == PLAYER_STATE_PASSENGER)
		return PlayersPassengerSyncInfo[playerId].byteCurrentWeapon;
	return 0;
}

//----------------------------------------------------

// 0x416080
BYTE CNetGame::GetPlayerHealth(PLAYERID playerId)
{
	if(playerId >= MAX_PLAYERS)
		return 0;
	if(!bIsPlayerAdded[playerId])
		return 0;

	if(bytePlayerStates[playerId] == PLAYER_STATE_ONFOOT)
		return PlayersOnFootSyncInfo[playerId].byteHealth;
	if(bytePlayerStates[playerId] == PLAYER_STATE_DRIVER)
		return PlayersInCarSyncInfo[playerId].bytePlayerHealth;
	if(bytePlayerStates[playerId] == PLAYER_STATE_PASSENGER)
		return PlayersPassengerSyncInfo[playerId].bytePlayerHealth;
	return 0;
}

//----------------------------------------------------

// 0x4160e0
BYTE CNetGame::GetPlayerArmour(PLAYERID playerId)
{
	if(playerId >= MAX_PLAYERS)
		return 0;
	if(!bIsPlayerAdded[playerId])
		return 0;

	if(bytePlayerStates[playerId] == PLAYER_STATE_ONFOOT)
		return PlayersOnFootSyncInfo[playerId].byteArmour;
	if(bytePlayerStates[playerId] == PLAYER_STATE_DRIVER)
		return PlayersInCarSyncInfo[playerId].bytePlayerArmour;
	if(bytePlayerStates[playerId] == PLAYER_STATE_PASSENGER)
		return PlayersPassengerSyncInfo[playerId].bytePlayerArmour;
	return 0;
}

//----------------------------------------------------

// 0x416140
BOOL CNetGame::GetPlayerKeys(PLAYERID playerId, WORD *udAnalog, WORD *lrAnalog, WORD *wKeys)
{
	if(playerId >= MAX_PLAYERS)
		return FALSE;
	if(!bIsPlayerAdded[playerId])
		return FALSE;

	if(bytePlayerStates[playerId] == PLAYER_STATE_ONFOOT) {
		*udAnalog = PlayersOnFootSyncInfo[playerId].udAnalog;
		*lrAnalog = PlayersOnFootSyncInfo[playerId].lrAnalog;
		*wKeys = PlayersOnFootSyncInfo[playerId].wKeys;
		return TRUE;
	}

	if(bytePlayerStates[playerId] == PLAYER_STATE_DRIVER) {
		*udAnalog = PlayersInCarSyncInfo[playerId].udAnalog;
		*lrAnalog = PlayersInCarSyncInfo[playerId].lrAnalog;
		*wKeys = PlayersInCarSyncInfo[playerId].wKeys;
		return TRUE;
	}

	if(bytePlayerStates[playerId] == PLAYER_STATE_PASSENGER) {
		*udAnalog = PlayersPassengerSyncInfo[playerId].udAnalog;
		*lrAnalog = PlayersPassengerSyncInfo[playerId].lrAnalog;
		*wKeys = PlayersPassengerSyncInfo[playerId].wKeys;
		return TRUE;
	}
	return FALSE;
}

//----------------------------------------------------

float CNetGame::GetPlayerFacingAngle(PLAYERID playerId)
{
	if(playerId >= MAX_PLAYERS)
		return 0.0f;
	if(!bIsPlayerAdded[playerId])
		return 0.0f;

	MATRIX4X4 mat;
	float fRetAngle;

	if(bytePlayerStates[playerId] == PLAYER_STATE_ONFOOT) {
		QuaternionToMatrix(&PlayersOnFootSyncInfo[playerId].quatRotation,&mat);
		fRetAngle = (float)atan2(-mat.up.X,mat.up.Y) * 180.0f / 3.14159265f;
		if(fRetAngle < 0.0f) fRetAngle += 360.0f;
		else if(fRetAngle >= 360.0f) fRetAngle -= 360.0f;
		return fRetAngle;
	}
	else if(bytePlayerStates[playerId] == PLAYER_STATE_DRIVER) {
		QuaternionToMatrix(&PlayersInCarSyncInfo[playerId].quatRotation,&mat);
		fRetAngle = (float)atan2(-mat.up.X,mat.up.Y) * 180.0f / 3.14159265f;
		if(fRetAngle < 0.0f) fRetAngle += 360.0f;
		else if(fRetAngle >= 360.0f) fRetAngle -= 360.0f;
		return fRetAngle;
	}
	return 0.0f;
}

//----------------------------------------------------

// 0x416220
BYTE CNetGame::GetPlayerSpecialAction(PLAYERID playerId)
{
	if(playerId >= MAX_PLAYERS)
		return 0;
	if(!bIsPlayerAdded[playerId])
		return 0;

	if(bytePlayerStates[playerId] == PLAYER_STATE_ONFOOT)
		return PlayersOnFootSyncInfo[playerId].byteSpecialAction;
	return 0;
}

//----------------------------------------------------

// 0x416260
BOOL CNetGame::IsPlayerAdded(PLAYERID playerId)
{
	if(playerId >= MAX_PLAYERS)
		return FALSE;
	if(bIsPlayerAdded[playerId])
		return TRUE;
	return FALSE;
}

//----------------------------------------------------

// 0x416290
BOOL CNetGame::IsVehicleAdded(VEHICLEID VehicleID)
{
	if(VehicleID >= MAX_VEHICLES)
		return FALSE;
	if(bIsVehicleAdded[VehicleID])
		return TRUE;
	return FALSE;
}

//----------------------------------------------------

// 0x416cf0
float CNetGame::GetDistanceFromMeToPoint(VECTOR *vecPos)
{
	VECTOR vecMyPos;
	float fX, fY, fZ;

	if(GetMyPos(&vecMyPos)) {
		fX = vecMyPos.X - vecPos->X;
		fY = vecMyPos.Y - vecPos->Y;
		fZ = vecMyPos.Z - vecPos->Z;

		return sqrt(fX * fX + fY * fY + fZ * fZ);
	}
	return 0.0f;
}

//----------------------------------------------------

// 0x4162c0
VECTOR * CNetGame::GetMyPos(VECTOR *vecPos)
{
	if(byteMyState == PLAYER_STATE_ONFOOT) {
		vecPos->X = ofSync.vecPos.X;
		vecPos->Y = ofSync.vecPos.Y;
		vecPos->Z = ofSync.vecPos.Z;
		return vecPos;
	}
	else if(byteMyState == PLAYER_STATE_DRIVER) {
		vecPos->X = icSync.vecPos.X;
		vecPos->Y = icSync.vecPos.Y;
		vecPos->Z = icSync.vecPos.Z;
		return vecPos;
	}
	return NULL;
}

//----------------------------------------------------

// 0x416320
void CNetGame::SetMyPos(VECTOR *vecPos)
{
	if(byteMyState == PLAYER_STATE_ONFOOT) {
		ofSync.vecPos.X = vecPos->X;
		ofSync.vecPos.Y = vecPos->Y;
		ofSync.vecPos.Z = vecPos->Z;
	}
	else if(byteMyState == PLAYER_STATE_DRIVER) {
		icSync.vecPos.X = vecPos->X;
		icSync.vecPos.Y = vecPos->Y;
		icSync.vecPos.Z = vecPos->Z;
	}
}

//----------------------------------------------------

// 0x416370
float CNetGame::GetMyFacingAngle()
{
	MATRIX4X4 mat;
	float fRetAngle;

	if(byteMyState == PLAYER_STATE_ONFOOT) {
		QuaternionToMatrix(&ofSync.quatRotation,&mat);
		fRetAngle = (float)atan2(-mat.up.X,mat.up.Y) * 180.0f / 3.14159265f;
		if(fRetAngle < 0.0f) fRetAngle += 360.0f;
		else if(fRetAngle >= 360.0f) fRetAngle -= 360.0f;
		return fRetAngle;
	}
	else if(byteMyState == PLAYER_STATE_DRIVER) {
		QuaternionToMatrix(&icSync.quatRotation,&mat);
		fRetAngle = (float)atan2(-mat.up.X,mat.up.Y) * 180.0f / 3.14159265f;
		if(fRetAngle < 0.0f) fRetAngle += 360.0f;
		else if(fRetAngle >= 360.0f) fRetAngle -= 360.0f;
		return fRetAngle;
	}
	return 0.0f;
}

//----------------------------------------------------

// 0x4163f0
void CNetGame::SetMyFacingAngle(float fAngle)
{
	MATRIX4X4 mat;
	fAngle *= 0.0174532925f;
	memset(&mat,0,sizeof(MATRIX4X4));
	float fCos = cosf(fAngle);
	mat.right.Z = 0.0f;
	mat.up.Z = 0.0f;
	mat.at.X = 0.0f;
	mat.at.Y = 0.0f;
	mat.at.Z = 1.0f;
	float fSin = sinf(fAngle);
	mat.right.X = fCos;
	mat.right.Y = fSin;
	mat.up.X = -fSin;
	mat.up.Y = fCos;

	MatrixToQuaternion(&mat,&ofSync.quatRotation);
}

//----------------------------------------------------

// 0x416460
BYTE GetPacketID(Packet *p)
{
	if (p==0) return 255;

	if ((unsigned char)p->data[0] == ID_TIMESTAMP) {
		assert(p->length > sizeof(unsigned char) + sizeof(unsigned long));
		return (unsigned char) p->data[sizeof(unsigned char) + sizeof(unsigned long)];
	}
	else return (unsigned char) p->data[0];
}

//----------------------------------------------------

// 0x416480
CNetGame::CNetGame()
{
}

//----------------------------------------------------

// 0x416d50
CNetGame::~CNetGame()
{
	m_pRakClient->Disconnect(0);
	UnRegisterRPCs(m_pRakClient);
	UnRegisterScriptRPCs(m_pRakClient);	// Unregister server-side scripting RPCs.
	RakNetworkFactory::DestroyRakClientInterface(m_pRakClient);
	SAFE_DELETE(m_pBotMode);
	SAFE_DELETE(m_pScriptTimers);
	SAFE_DELETE(m_pPlayerPool);
	SAFE_DELETE(m_pVehiclePool);
}

//----------------------------------------------------

// 0x416490
void CNetGame::Init(PCHAR szHostOrIp, int iPort,
				   PCHAR szPlayerName, PCHAR szPass, PCHAR szBotMode)
{
	strcpy(m_szHostName, "San Andreas Multiplayer");
	strncpy(m_szHostOrIp, szHostOrIp, sizeof(m_szHostOrIp));
	m_iPort = iPort;

	m_pBotMode = new CBotMode();
	m_pScriptTimers = new CScriptTimers();

	// Setup player pool
	m_pPlayerPool = new CPlayerPool();
	m_pPlayerPool->SetLocalPlayerName(szPlayerName);
	m_pVehiclePool = new CVehiclePool();

	m_pRakClient = RakNetworkFactory::GetRakClientInterface();
	SetDatagramPort(iPort);

	RegisterRPCs(m_pRakClient);
	RegisterScriptRPCs(m_pRakClient);	// Register server-side scripting RPCs.

	sprintf(szNPCModeFile,"npcmodes/%s.amx",szBotMode);
	if(!m_pBotMode->Load(szNPCModeFile)) exit(1);

	m_pRakClient->SetPassword(szPass);
	m_pRakClient->Connect(szHostOrIp,iPort,0,0,10);

	m_iGameState = GAMESTATE_CONNECTING;

	m_iSpawnsAvailable = 0;
	m_byteWorldTime = 12;
	m_byteWorldMinute = 0;
	m_byteWeather	= 10;
	m_fGravity = (float)0.008000000;
	m_iDeathDropMoney = 0;
	m_bLanMode = FALSE;
	m_byteHoldTime = 1;
	m_bUseCJWalk = false;

	int i;
	for (i = 0; i < 100; i++) m_dwMapIcon[i] = NULL;

	m_byteFriendlyFire = 1;
	m_bZoneNames = false;
	m_bInstagib = false;

	memset(&ofSync,0,sizeof(ONFOOT_SYNC_DATA));
	memset(&icSync,0,sizeof(INCAR_SYNC_DATA));
	memset(PlayersOnFootSyncInfo,0,sizeof(PlayersOnFootSyncInfo));
	memset(PlayersInCarSyncInfo,0,sizeof(PlayersInCarSyncInfo));
	memset(PlayersPassengerSyncInfo,0,sizeof(PlayersPassengerSyncInfo));
	memset(bIsPlayerAdded,0,sizeof(bIsPlayerAdded));
	memset(bIsVehicleAdded,0,sizeof(bIsVehicleAdded));
	memset(bytePlayerStates,0,sizeof(bytePlayerStates));

	m_iPlaybackState = PLAYBACK_STATE_NONE;
	m_pPlaybackFile = NULL;
	m_dwLastSyncTick = GetTickCount();
	byteMyState = PLAYER_STATE_NONE;
	m_iSlowDownCount = -1;
	m_iSpeedUpCount = -1;

	srand(0);
}

//----------------------------------------------------

// 0x416e00
void CNetGame::ShutdownForGameModeRestart()
{
	m_byteWorldTime = 12;
	m_byteWorldMinute = 0;
	m_byteWeather	= 10;
	m_byteHoldTime = 1;
	m_bUseCJWalk = false;
	m_fGravity = (float)0.008000000;
	m_iDeathDropMoney = 0;

	m_iGameState = GAMESTATE_RESTARTING;

	// Process the pool one last time
	m_pPlayerPool->Process();

	ResetVehiclePool();
	StopPlayback();

	memset(&ofSync,0,sizeof(ONFOOT_SYNC_DATA));
	memset(&icSync,0,sizeof(INCAR_SYNC_DATA));
	memset(PlayersOnFootSyncInfo,0,sizeof(PlayersOnFootSyncInfo));
	memset(PlayersInCarSyncInfo,0,sizeof(PlayersInCarSyncInfo));
	memset(PlayersPassengerSyncInfo,0,sizeof(PlayersPassengerSyncInfo));
	memset(bIsPlayerAdded,0,sizeof(bIsPlayerAdded));
	memset(bIsVehicleAdded,0,sizeof(bIsVehicleAdded));
	memset(bytePlayerStates,0,sizeof(bytePlayerStates));

	m_bZoneNames = false;
}

//----------------------------------------------------

// 0x418370
void CNetGame::Process()
{
	float fElapsedTime = GetElapsedTime();

	UpdateNetwork();

	if(m_iGameState != GAMESTATE_CONNECTED) return;

	if(m_pBotMode) m_pBotMode->Frame(fElapsedTime);
	if(m_pScriptTimers) m_pScriptTimers->Process((DWORD)(fElapsedTime * 1000.0f));

	if(bSpawned) {
		if(m_iPlaybackState != PLAYBACK_STATE_NONE) {
			ProcessPlayback();
		} else {
			SendIdleSync();
			byteMyState = PLAYER_STATE_ONFOOT;
		}
	}
}

//----------------------------------------------------

// 0x416eb0
void CNetGame::SendIdleSync()
{
	if((GetTickCount() - m_dwLastSyncTick) > 500 && wCurrentVehicleID == INVALID_VEHICLE_ID) {
		RakNet::BitStream bsPlayerSync;
		bsPlayerSync.Write((BYTE)ID_PLAYER_SYNC);
		bsPlayerSync.Write((PCHAR)&ofSync,sizeof(ONFOOT_SYNC_DATA));
		GetRakClient()->Send(&bsPlayerSync,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,0);
		m_dwLastSyncTick = GetTickCount();
	}
}

//----------------------------------------------------

// 0x416f70
void CNetGame::SendChat(PCHAR szText)
{
	BYTE byteTextLen = (BYTE)strlen(szText);

	RakNet::BitStream bsSend;
	bsSend.Write(byteTextLen);
	bsSend.Write(szText,byteTextLen);
	GetRakClient()->RPC(RPC_Chat,&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
}

//----------------------------------------------------

// 0x417030
void CNetGame::SendCommand(PCHAR szText)
{
	RakNet::BitStream bsSend;
	int iStrlen = strlen(szText);
	bsSend.Write(iStrlen);
	bsSend.Write(szText,iStrlen);
	GetRakClient()->RPC(RPC_ServerCommand,&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
}

//----------------------------------------------------

// 0x416740
void CNetGame::LoadInCarRecords(FILE *f, DWORD dwSize)
{
	int i = 0;
	DWORD dwCount = 0;

	dwCount = dwSize / (sizeof(DWORD) + sizeof(INCAR_SYNC_DATA));
	if(dwCount * (sizeof(DWORD) + sizeof(INCAR_SYNC_DATA)) != dwSize) exit(1);

	dwRecordCount = dwCount;

	if(pInCarRecords) free(pInCarRecords);
	if(pdwRecordTimes) free(pdwRecordTimes);

	pInCarRecords = (INCAR_SYNC_DATA *)calloc(1,dwRecordCount * sizeof(INCAR_SYNC_DATA));
	pdwRecordTimes = (DWORD *)calloc(1,dwRecordCount * sizeof(DWORD));

	while(!feof(f)) {
		fread(&pdwRecordTimes[i],1,sizeof(DWORD),f);
		fread(&pInCarRecords[i],1,sizeof(INCAR_SYNC_DATA),f);
		i++;
	}
}

//----------------------------------------------------

// 0x416810
void CNetGame::LoadOnFootRecords(FILE *f, DWORD dwSize)
{
	int i = 0;
	DWORD dwCount = 0;

	dwCount = dwSize / (sizeof(DWORD) + sizeof(ONFOOT_SYNC_DATA));
	if(dwCount * (sizeof(DWORD) + sizeof(ONFOOT_SYNC_DATA)) != dwSize) exit(1);

	dwRecordCount = dwCount;

	if(pOnFootRecords) free(pOnFootRecords);
	if(pdwRecordTimes) free(pdwRecordTimes);

	pOnFootRecords = (ONFOOT_SYNC_DATA *)calloc(1,dwRecordCount * sizeof(ONFOOT_SYNC_DATA));
	pdwRecordTimes = (DWORD *)calloc(1,dwRecordCount * sizeof(DWORD));

	while(!feof(f)) {
		fread(&pdwRecordTimes[i],1,sizeof(DWORD),f);
		fread(&pOnFootRecords[i],1,sizeof(ONFOOT_SYNC_DATA),f);
		i++;
	}
}

//----------------------------------------------------

// 0x4168f0
void CNetGame::StartPlayback(int iType, PCHAR szName)
{
	char szFileName[MAX_PATH];
	DWORD dwSize = 0;

	if(m_pPlaybackFile) {
		fclose(m_pPlaybackFile);
		m_pPlaybackFile = NULL;
	}

	sprintf(szFileName,"./npcmodes/recordings/%s.rec",szName);

	m_pPlaybackFile = fopen(szFileName,"rb");
	if(!m_pPlaybackFile) exit(1);

	fseek(m_pPlaybackFile,0,SEEK_END);
	dwSize = ftell(m_pPlaybackFile);
	rewind(m_pPlaybackFile);
	if(!dwSize) exit(1);

	int iFileVersion = 0;
	int iFileType = 0;
	fread(&iFileVersion,1,sizeof(int),m_pPlaybackFile);
	fread(&iFileType,1,sizeof(int),m_pPlaybackFile);

	// recorded by an older version, convert it for the next start
	if(iFileVersion != RECORDING_VERSION) {
		fclose(m_pPlaybackFile);
		if(!ConvertRecording(szFileName,dwSize,iType)) exit(1);
		exit(1);
	}

	if(iType == RECORDING_TYPE_DRIVER) {
		LoadInCarRecords(m_pPlaybackFile,dwSize - sizeof(int) * 2);
	}
	else if(iType == RECORDING_TYPE_ONFOOT) {
		LoadOnFootRecords(m_pPlaybackFile,dwSize - sizeof(int) * 2);
	}
	else exit(1);

	fclose(m_pPlaybackFile);
	m_pPlaybackFile = NULL;

	m_iPlaybackType = iType;
	m_iPlaybackState = PLAYBACK_STATE_NEXT;
	m_dwPlaybackStartTick = GetTickCount();
	m_dwCurrentRecord = 0;
}

//----------------------------------------------------

// 0x416a70
void CNetGame::StopPlayback()
{
	m_iPlaybackState = PLAYBACK_STATE_NONE;
	m_iPlaybackType = RECORDING_TYPE_NONE;
}

//----------------------------------------------------

// 0x416a80
void CNetGame::PausePlayback()
{
	if(m_iPlaybackState == PLAYBACK_STATE_NEXT || m_iPlaybackState == PLAYBACK_STATE_WAIT) {
		m_iSlowDownCount = 11;
	}
}

//----------------------------------------------------

// 0x416aa0
void CNetGame::ResumePlayback()
{
	m_iSpeedUpCount = 9;
	m_iPlaybackState = PLAYBACK_STATE_NEXT;

	if(m_iSlowDownCount == -1) {
		m_dwPlaybackStartTick += GetTickCount() + (100 - m_dwPauseTick);
	} else {
		m_iSlowDownCount = -1;
	}
}

//----------------------------------------------------

// 0x4170f0
void CNetGame::ProcessPlayback()
{
	RakNet::BitStream bsSync;

	if(m_iPlaybackType == RECORDING_TYPE_DRIVER && wCurrentVehicleID == INVALID_VEHICLE_ID) return;
	if(m_iPlaybackState == PLAYBACK_STATE_NONE) return;

	if(m_iSlowDownCount == 0) {
		m_dwLastSyncTick = GetTickCount() - 2000;
		m_dwPauseTick = GetTickCount();
		m_iPlaybackState = PLAYBACK_STATE_PAUSED;
		m_iSlowDownCount = -1;
	}

	if(m_iSpeedUpCount == 0) m_iSpeedUpCount = -1;

	// stay in place while paused
	if(m_iPlaybackState == PLAYBACK_STATE_PAUSED && (GetTickCount() - m_dwLastSyncTick) >= 2000)
	{
		if(m_iPlaybackType == RECORDING_TYPE_DRIVER) {
			icSync.lrAnalog = 0;
			icSync.udAnalog = 0;
			icSync.wKeys = 0;
			icSync.vecMoveSpeed.X = 0.0f;
			icSync.vecMoveSpeed.Y = 0.0f;
			icSync.vecMoveSpeed.Z = 0.0f;
			icSync.VehicleID = wCurrentVehicleID;
			icSync.bytePlayerHealth = 100;
			bsSync.Write((BYTE)ID_VEHICLE_SYNC);
			bsSync.Write((PCHAR)&icSync,sizeof(INCAR_SYNC_DATA));
			GetRakClient()->Send(&bsSync,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,0);
			byteMyState = PLAYER_STATE_DRIVER;
		}
		else if(m_iPlaybackType == RECORDING_TYPE_ONFOOT) {
			ofSync.lrAnalog = 0;
			ofSync.udAnalog = 0;
			ofSync.wKeys = 0;
			ofSync.vecMoveSpeed.X = 0.0f;
			ofSync.vecMoveSpeed.Y = 0.0f;
			ofSync.vecMoveSpeed.Z = 0.0f;
			ofSync.byteHealth = 100;
			bsSync.Write((BYTE)ID_PLAYER_SYNC);
			bsSync.Write((PCHAR)&ofSync,sizeof(ONFOOT_SYNC_DATA));
			GetRakClient()->Send(&bsSync,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,0);
			byteMyState = PLAYER_STATE_ONFOOT;
		}
		m_dwLastSyncTick = GetTickCount();
	}

	if(m_iPlaybackState == PLAYBACK_STATE_NEXT)
	{
		if(m_dwCurrentRecord == dwRecordCount) {
			m_iPlaybackState = PLAYBACK_STATE_NONE;
			if(GetBotMode()) GetBotMode()->OnRecordingPlaybackEnd();
			return;
		}

		if(m_iPlaybackType == RECORDING_TYPE_DRIVER) {
			memcpy(&m_dwRecordTime,&pdwRecordTimes[m_dwCurrentRecord],sizeof(DWORD));
			memcpy(&icSync,&pInCarRecords[m_dwCurrentRecord],sizeof(INCAR_SYNC_DATA));
			icSync.VehicleID = wCurrentVehicleID;
			icSync.bytePlayerHealth = 100;

			if(m_iSlowDownCount >= 0) {
				icSync.vecMoveSpeed.X = (float)m_iSlowDownCount * 0.1f * icSync.vecMoveSpeed.X;
				icSync.vecMoveSpeed.Y = (float)m_iSlowDownCount * 0.1f * icSync.vecMoveSpeed.Y;
				icSync.vecMoveSpeed.Z = (float)m_iSlowDownCount * 0.1f * icSync.vecMoveSpeed.Z;
				m_dwRecordTime += 100;
				icSync.wKeys = 32;
			}
			if(m_iSpeedUpCount > 0) {
				icSync.vecMoveSpeed.X *= 0.5f;
				icSync.vecMoveSpeed.Y *= 0.5f;
				icSync.vecMoveSpeed.Z *= 0.5f;
				m_dwRecordTime += 30;
			}
		}
		else if(m_iPlaybackType == RECORDING_TYPE_ONFOOT) {
			memcpy(&m_dwRecordTime,&pdwRecordTimes[m_dwCurrentRecord],sizeof(DWORD));
			memcpy(&ofSync,&pOnFootRecords[m_dwCurrentRecord],sizeof(ONFOOT_SYNC_DATA));
			ofSync.byteHealth = 100;
		}

		m_dwCurrentRecord++;
		m_iPlaybackState = PLAYBACK_STATE_WAIT;
	}

	if(m_iPlaybackState == PLAYBACK_STATE_WAIT && GetTickCount() >= (m_dwPlaybackStartTick + m_dwRecordTime))
	{
		if(m_iPlaybackType == RECORDING_TYPE_DRIVER) {
			bsSync.Write((BYTE)ID_VEHICLE_SYNC);
			bsSync.Write((PCHAR)&icSync,sizeof(INCAR_SYNC_DATA));
			GetRakClient()->Send(&bsSync,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,0);
			byteMyState = PLAYER_STATE_DRIVER;
		}
		else if(m_iPlaybackType == RECORDING_TYPE_ONFOOT) {
			bsSync.Write((BYTE)ID_PLAYER_SYNC);
			bsSync.Write((PCHAR)&ofSync,sizeof(ONFOOT_SYNC_DATA));
			GetRakClient()->Send(&bsSync,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,0);
			byteMyState = PLAYER_STATE_ONFOOT;
		}

		m_iPlaybackState = PLAYBACK_STATE_NEXT;
		if(m_iSlowDownCount > 0) m_iSlowDownCount--;
		if(m_iSpeedUpCount > 0) m_iSpeedUpCount--;
	}
}

//----------------------------------------------------

// 0x418180
void CNetGame::UpdateNetwork()
{
	Packet* pkt=NULL;
	unsigned char packetIdentifier;

	while((pkt = m_pRakClient->Receive()))
	{
		packetIdentifier = GetPacketID(pkt);

		switch(packetIdentifier)
		{
		case ID_AUTH_KEY:
			Packet_AuthKey(pkt);
			break;
		case ID_INITIALIZE_ENCRYPTION:
			Packet_RSAPublicKeyMismatch(pkt);
			break;
		case ID_CONNECTION_BANNED:
			Packet_ConnectionBanned(pkt);
			break;
		case ID_NO_FREE_INCOMING_CONNECTIONS:
			Packet_NoFreeIncomingConnections(pkt);
			break;
		case ID_DISCONNECTION_NOTIFICATION:
			Packet_DisconnectionNotification(pkt);
			break;
		case ID_CONNECTION_LOST:
			Packet_ConnectionLost(pkt);
			break;
		case ID_INVALID_PASSWORD:
			Packet_InvalidPassword(pkt);
			break;
		case ID_MODIFIED_PACKET:
			Packet_ModifiedPacket(pkt);
			break;
		case ID_CONNECTION_ATTEMPT_FAILED:
			Packet_ConnectAttemptFailed(pkt);
			break;
		case ID_CONNECTION_REQUEST_ACCEPTED:
			Packet_ConnectionSucceeded(pkt);
			break;
		case ID_PLAYER_SYNC:
			Packet_PlayerSync(pkt);
			break;
		case ID_VEHICLE_SYNC:
			Packet_VehicleSync(pkt);
			break;
		case ID_PASSENGER_SYNC:
			Packet_PassengerSync(pkt);
			break;
		case ID_AIM_SYNC:
			Packet_AimSync(pkt);
			break;
		case ID_TRAILER_SYNC:
			Packet_TrailerSync(pkt);
			break;
		}

		m_pRakClient->DeallocatePacket(pkt);
	}
}

//----------------------------------------------------

// 0x417c30
void CNetGame::Packet_PlayerSync(Packet *p)
{
	RakNet::BitStream bsPlayerSync((PCHAR)p->data, p->length, false);
	ONFOOT_SYNC_DATA ofSync;
	BYTE bytePacketID=0;
	PLAYERID playerId=0;

	bool bHasLR, bHasUD, bHasSurfInfo, bHasAnimation;

	if(GetGameState() != GAMESTATE_CONNECTED) return;

	memset(&ofSync,0,sizeof(ONFOOT_SYNC_DATA));

	bsPlayerSync.Read(bytePacketID);
	bsPlayerSync.Read(playerId);

	// LEFT/RIGHT KEYS
	bsPlayerSync.Read(bHasLR);
	if(bHasLR) bsPlayerSync.Read(ofSync.lrAnalog);

	// UP/DOWN KEYS
	bsPlayerSync.Read(bHasUD);
	if(bHasUD) bsPlayerSync.Read(ofSync.udAnalog);

	// GENERAL KEYS
	bsPlayerSync.Read(ofSync.wKeys);

	// VECTOR POS
	bsPlayerSync.Read((char*)&ofSync.vecPos,sizeof(VECTOR));

	// ROTATION
	bsPlayerSync.ReadNormQuat(ofSync.quatRotation.w,ofSync.quatRotation.x,
		ofSync.quatRotation.y,ofSync.quatRotation.z);

	// HEALTH/ARMOUR (COMPRESSED INTO 1 BYTE)
	BYTE byteHealthArmour;
	BYTE byteArmTemp=0,byteHlTemp=0;

	bsPlayerSync.Read(byteHealthArmour);
	byteArmTemp = (byteHealthArmour & 0x0F);
	byteHlTemp = (byteHealthArmour >> 4);

	if(byteArmTemp == 0xF) ofSync.byteArmour = 100;
	else if(byteArmTemp == 0) ofSync.byteArmour = 0;
	else ofSync.byteArmour = byteArmTemp * 7;

	if(byteHlTemp == 0xF) ofSync.byteHealth = 100;
	else if(byteHlTemp == 0) ofSync.byteHealth = 0;
	else ofSync.byteHealth = byteHlTemp * 7;

	// CURRENT WEAPON
	BYTE byteCurrentWeapon=0;
	bsPlayerSync.Read(byteCurrentWeapon);
	ofSync.byteCurrentWeapon = byteCurrentWeapon;

	// Special Action
	bsPlayerSync.Read(ofSync.byteSpecialAction);

	// READ MOVESPEED VECTORS
	bsPlayerSync.ReadVector(ofSync.vecMoveSpeed.X,ofSync.vecMoveSpeed.Y,ofSync.vecMoveSpeed.Z);

	bsPlayerSync.Read(bHasSurfInfo);
	if(bHasSurfInfo) {
		bsPlayerSync.Read(ofSync.SurfVehicleId);
		bsPlayerSync.Read((char*)&ofSync.vecSurfOffsets,sizeof(VECTOR));
	} else {
		ofSync.SurfVehicleId = INVALID_VEHICLE_ID;
	}

	// ANIMATION
	bsPlayerSync.Read(bHasAnimation);
	if(bHasAnimation) bsPlayerSync.Read(ofSync.dwAnimation);
	else ofSync.dwAnimation = 0;

	if(playerId < MAX_PLAYERS) {
		memcpy(&PlayersOnFootSyncInfo[playerId],&ofSync,sizeof(ONFOOT_SYNC_DATA));
		bytePlayerStates[playerId] = PLAYER_STATE_ONFOOT;
	}
}

//----------------------------------------------------

// 0x417590
void CNetGame::Packet_AimSync(Packet *p)
{
	RakNet::BitStream bsAimSync((PCHAR)p->data, p->length, false);
	AIM_SYNC_DATA aimSync;
	BYTE bytePacketID=0;
	BYTE bytePlayerID=0;

	if(GetGameState() != GAMESTATE_CONNECTED) return;

	bsAimSync.Read(bytePacketID);
	bsAimSync.Read(bytePlayerID);
	bsAimSync.Read((PCHAR)&aimSync,sizeof(AIM_SYNC_DATA));
}

//----------------------------------------------------

// 0x417ed0
void CNetGame::Packet_VehicleSync(Packet *p)
{
	RakNet::BitStream bsSync((PCHAR)p->data, p->length, false);
	BYTE bytePacketID=0;
	PLAYERID playerId=0;
	INCAR_SYNC_DATA icSync;

	bool bSirenOn, bLandingGear, bHasModelData, bHasTrailer;

	if(GetGameState() != GAMESTATE_CONNECTED) return;

	memset(&icSync,0,sizeof(INCAR_SYNC_DATA));

	bsSync.Read(bytePacketID);
	bsSync.Read(playerId);
	bsSync.Read(icSync.VehicleID);

	// KEYS
	bsSync.Read(icSync.lrAnalog);
	bsSync.Read(icSync.udAnalog);
	bsSync.Read(icSync.wKeys);

	// ROTATION / POSITION / MOVE SPEED
	bsSync.ReadNormQuat(icSync.quatRotation.w,icSync.quatRotation.x,
		icSync.quatRotation.y,icSync.quatRotation.z);
	bsSync.Read((char*)&icSync.vecPos,sizeof(VECTOR));
	bsSync.ReadVector(icSync.vecMoveSpeed.X,icSync.vecMoveSpeed.Y,icSync.vecMoveSpeed.Z);

	// VEHICLE HEALTH
	WORD wTempVehicleHealth;
	bsSync.Read(wTempVehicleHealth);
	icSync.fCarHealth = (float)wTempVehicleHealth;

	// HEALTH/ARMOUR (COMPRESSED INTO 1 BYTE)
	BYTE byteHealthArmour;
	BYTE byteArmTemp=0,byteHlTemp=0;

	bsSync.Read(byteHealthArmour);
	byteArmTemp = (byteHealthArmour & 0x0F);
	byteHlTemp = (byteHealthArmour >> 4);

	if(byteArmTemp == 0xF) icSync.bytePlayerArmour = 100;
	else if(byteArmTemp == 0) icSync.bytePlayerArmour = 0;
	else icSync.bytePlayerArmour = byteArmTemp * 7;

	if(byteHlTemp == 0xF) icSync.bytePlayerHealth = 100;
	else if(byteHlTemp == 0) icSync.bytePlayerHealth = 0;
	else icSync.bytePlayerHealth = byteHlTemp * 7;

	// CURRENT WEAPON
	BYTE byteCurrentWeapon=0;
	bsSync.Read(byteCurrentWeapon);
	icSync.byteCurrentWeapon = byteCurrentWeapon;

	// SIREN
	bsSync.Read(bSirenOn);
	if(bSirenOn) icSync.byteSirenOn = 1;

	// LANDING GEAR
	bsSync.Read(bLandingGear);
	if(bLandingGear) icSync.byteLandingGearState = 1;

	// HYDRA/TRAIN SPECIAL
	bsSync.Read(bHasModelData);
	if(bHasModelData) bsSync.Read(icSync.dwModelData);

	// TRAILER ID
	bsSync.Read(bHasTrailer);
	if(bHasTrailer) bsSync.Read(icSync.TrailerID);

	if(playerId < MAX_PLAYERS) {
		memcpy(&PlayersInCarSyncInfo[playerId],&icSync,sizeof(INCAR_SYNC_DATA));
		bytePlayerStates[playerId] = PLAYER_STATE_DRIVER;
	}
}

//----------------------------------------------------

// 0x417650
void CNetGame::Packet_PassengerSync(Packet *p)
{
	RakNet::BitStream bsPassengerSync((PCHAR)p->data, p->length, false);
	BYTE bytePacketID=0;
	PLAYERID playerId=0;
	PASSENGER_SYNC_DATA psSync;

	if(GetGameState() != GAMESTATE_CONNECTED) return;

	bsPassengerSync.Read(bytePacketID);
	bsPassengerSync.Read(playerId);
	bsPassengerSync.Read((PCHAR)&psSync,sizeof(PASSENGER_SYNC_DATA));

	if(playerId < MAX_PLAYERS) {
		memcpy(&PlayersPassengerSyncInfo[playerId],&psSync,sizeof(PASSENGER_SYNC_DATA));
		bytePlayerStates[playerId] = PLAYER_STATE_PASSENGER;
	}
}

//----------------------------------------------------

// 0x417750
void CNetGame::Packet_TrailerSync(Packet *p)
{
	RakNet::BitStream bsTrailerSync((PCHAR)p->data, p->length, false);
	if(GetGameState() != GAMESTATE_CONNECTED) return;

	BYTE bytePacketID=0;
	BYTE bytePlayerID=0;
	TRAILER_SYNC_DATA trSync;

	bsTrailerSync.Read(bytePacketID);
	bsTrailerSync.Read(bytePlayerID);
	bsTrailerSync.Read((PCHAR)&trSync,sizeof(TRAILER_SYNC_DATA));
}

//----------------------------------------------------

// 0x416b10
void CNetGame::Packet_RSAPublicKeyMismatch(Packet *p)
{
	exit(1);
}

//----------------------------------------------------

// 0x416b10
void CNetGame::Packet_ConnectionBanned(Packet *p)
{
	exit(1);
}

//----------------------------------------------------

// not used
void CNetGame::Packet_NewIncomingConnection(Packet *p)
{
}

//----------------------------------------------------

// 0x416b10
void CNetGame::Packet_NoFreeIncomingConnections(Packet *p)
{
	exit(1);
}

//----------------------------------------------------

// 0x416af0
void CNetGame::Packet_DisconnectionNotification(Packet *p)
{
	m_pRakClient->Disconnect(0);
	exit(1);
}

//----------------------------------------------------

// 0x416af0
void CNetGame::Packet_ConnectionLost(Packet *p)
{
	m_pRakClient->Disconnect(0);
	exit(1);
}

//----------------------------------------------------

// 0x416af0
void CNetGame::Packet_InvalidPassword(Packet *p)
{
	m_pRakClient->Disconnect(0);
	exit(1);
}

//----------------------------------------------------

void CNetGame::Packet_ModifiedPacket(Packet *p)
{
}

//----------------------------------------------------

// 0x416b10
void CNetGame::Packet_ConnectAttemptFailed(Packet *p)
{
	exit(1);
}

//----------------------------------------------------

// 0x417810
void CNetGame::Packet_ConnectionSucceeded(Packet *p)
{
	m_iGameState = GAMESTATE_AWAIT_JOIN;

	RakNet::BitStream bsSuccAuth((PCHAR)p->data, p->length, true);

	BYTE bytePacketID=0;
	unsigned int uiBinaryAddress=0;
	unsigned short usPort=0;
	unsigned short usPlayerIndex=0;
	unsigned int uiChallenge=0;

	bsSuccAuth.Read(bytePacketID);
	bsSuccAuth.Read(uiBinaryAddress);
	bsSuccAuth.Read(usPort);
	bsSuccAuth.Read(usPlayerIndex);
	bsSuccAuth.Read(uiChallenge);

	uiChallenge ^= NETGAME_VERSION;

	int iVersion = NETGAME_VERSION;
	BYTE byteMod = 1;
	BYTE byteNameLen = (BYTE)strlen(m_pPlayerPool->GetLocalPlayerName());

	RakNet::BitStream bsSend;
	bsSend.Write(iVersion);
	bsSend.Write(byteMod);
	bsSend.Write(byteNameLen);
	bsSend.Write(m_pPlayerPool->GetLocalPlayerName(),byteNameLen);
	bsSend.Write(uiChallenge);
	m_pRakClient->RPC(RPC_NPCJoin,&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
}

//----------------------------------------------------

// 0x4179f0
void CNetGame::Packet_AuthKey(Packet *p)
{
	RakNet::BitStream bsAuth((PCHAR)p->data, p->length, false);

	BYTE bytePacketID = 0;
	char szAuthKey[4] = "NPC";
	BYTE byteAuthKeyLen = (BYTE)strlen(szAuthKey) + 1;

	RakNet::BitStream bsKey;
	bsKey.Write((BYTE)ID_AUTH_KEY);
	bsKey.Write(byteAuthKeyLen);
	bsKey.Write(szAuthKey,byteAuthKeyLen);
	m_pRakClient->Send(&bsKey,SYSTEM_PRIORITY,RELIABLE,0);
}

//----------------------------------------------------

void CNetGame::UpdatePlayerScoresAndPings()
{
	static DWORD dwLastUpdateTick = 0;

	if(!m_pRakClient || !m_pRakClient->IsConnected()) return;

	if((GetTickCount() - dwLastUpdateTick) > 3000) {
		dwLastUpdateTick = GetTickCount();
		RakNet::BitStream bsSend;
		m_pRakClient->RPC(RPC_UpdateScoresPingsIPs,&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
	}
}

//----------------------------------------------------

// 0x416b20
void CNetGame::ResetVehiclePool()
{
	if(m_pVehiclePool) {
		delete m_pVehiclePool;
	}
	m_pVehiclePool = new CVehiclePool();
}

//----------------------------------------------------

void CNetGame::ResetPlayerPool()
{
	if(m_pPlayerPool) {
		delete m_pPlayerPool;
	}
	m_pPlayerPool = new CPlayerPool();
}

//----------------------------------------------------
