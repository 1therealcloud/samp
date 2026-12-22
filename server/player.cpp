#include "main.h"

//----------------------------------------------------

void DecompressVector1(VECTOR * vec, C_VECTOR1 * c1)
{
	vec->X = (float)c1->X;
	vec->X = (float)((double)vec->X / 10000.0);
	vec->Y = (float)c1->Y;
	vec->Y = (float)((double)vec->Y / 10000.0);
	vec->Z = (float)c1->Z;
	vec->Z = (float)((double)vec->Z / 10000.0);
}

//----------------------------------------------------

CPlayer::CPlayer()
{
	m_byteUpdateFromNetwork = UPDATE_TYPE_NONE;
	m_bytePlayerID		= INVALID_PLAYER_ID;
	m_byteVehicleID		= 0;
	m_bHasAimUpdates	= FALSE;
	m_byteState			= PLAYER_STATE_NONE;
	m_dwColor			= 0;
	m_vecPos.X			= 0.0f;
	m_vecPos.Y			= 0.0f;
	m_vecPos.Z			= 0.0f;
	m_fRotation			= 0.0f;
	m_fHealth			= 0.0f;
	m_bCheckpointEnabled = FALSE;
	m_iInteriorId		= 0;
}

//----------------------------------------------------

void CPlayer::SetState(BYTE byteState)
{
	if(m_byteState != byteState)
	{
		pNetGame->GetFilterScripts()->OnPlayerStateChange((cell)m_bytePlayerID, (cell)byteState, (cell)m_byteState);
		CGameMode *pGameMode = pNetGame->GetGameMode();
		if(pGameMode) pGameMode->OnPlayerStateChange((cell)m_bytePlayerID, (cell)byteState, (cell)m_byteState);
		m_byteState = byteState;
	}
}

//----------------------------------------------------

void CPlayer::UpdatePosition(float x, float y, float z)
{
	m_vecPos.X = x;
	m_vecPos.Y = y;
	m_vecPos.Z = z;

	if(m_bCheckpointEnabled)
	{
		float fSX = (m_vecPos.X - m_vecCheckpoint.X) * (m_vecPos.X - m_vecCheckpoint.X);
		float fSY = (m_vecPos.Y - m_vecCheckpoint.Y) * (m_vecPos.Y - m_vecCheckpoint.Y);
		float fSZ = (m_vecPos.Z - m_vecCheckpoint.Z) * (m_vecPos.Z - m_vecCheckpoint.Z);

		if((float)sqrt(fSX + fSY + fSZ) < m_fCheckpointSize)
		{
			if(!m_bInCheckpoint)
			{
				m_bInCheckpoint = TRUE;
				pNetGame->GetFilterScripts()->OnPlayerEnterCheckpoint((cell)m_bytePlayerID);
				CGameMode *pGameMode = pNetGame->GetGameMode();
				if(pGameMode) pGameMode->OnPlayerEnterCheckpoint((cell)m_bytePlayerID);
			}
		}
		else
		{
			if(m_bInCheckpoint)
			{
				m_bInCheckpoint = FALSE;
				pNetGame->GetFilterScripts()->OnPlayerLeaveCheckpoint((cell)m_bytePlayerID);
				CGameMode *pGameMode = pNetGame->GetGameMode();
				if(pGameMode) pGameMode->OnPlayerLeaveCheckpoint((cell)m_bytePlayerID);
			}
		}
	}
}

//----------------------------------------------------

void CPlayer::Process()
{
	if(IsActive() && m_byteUpdateFromNetwork != UPDATE_TYPE_NONE)
	{
		BroadcastSyncData();
		m_byteUpdateFromNetwork = UPDATE_TYPE_NONE;
	}
}

//----------------------------------------------------

void CPlayer::BroadcastSyncData()
{
	RakNet::BitStream bsSync;
	RakNet::BitStream bsAim;

	if(GetState() == PLAYER_STATE_ONFOOT && m_byteUpdateFromNetwork == UPDATE_TYPE_ONFOOT)
	{
		bsSync.Write((BYTE)ID_PLAYER_SYNC);
		bsSync.Write(m_bytePlayerID);
		bsSync.Write((PCHAR)&m_ofSync,sizeof(ONFOOT_SYNC_DATA));

		pNetGame->BroadcastData(&bsSync,HIGH_PRIORITY,UNRELIABLE,0,m_bytePlayerID);
	}
	else if(GetState() == PLAYER_STATE_DRIVER && m_byteUpdateFromNetwork == UPDATE_TYPE_INCAR)
	{
		bsSync.Write((BYTE)ID_VEHICLE_SYNC);
		bsSync.Write(m_bytePlayerID);
		bsSync.Write((PCHAR)&m_icSync,sizeof(INCAR_SYNC_DATA));

		pNetGame->BroadcastData(&bsSync,HIGH_PRIORITY,UNRELIABLE,0,m_bytePlayerID);
	}
	else if(GetState() == PLAYER_STATE_PASSENGER && m_byteUpdateFromNetwork == UPDATE_TYPE_PASSENGER)
	{
		bsSync.Write((BYTE)ID_PASSENGER_SYNC);
		bsSync.Write(m_bytePlayerID);
		bsSync.Write((PCHAR)&m_psSync,sizeof(PASSENGER_SYNC_DATA));

		pNetGame->BroadcastData(&bsSync,HIGH_PRIORITY,UNRELIABLE,0,m_bytePlayerID);
	}

	if(m_bHasAimUpdates)
	{
		bsAim.Write((BYTE)ID_AIM_SYNC);
		bsAim.Write(m_bytePlayerID);
		bsAim.Write((PCHAR)&m_aimSync,sizeof(AIM_SYNC_DATA));

		pNetGame->BroadcastData(&bsAim,HIGH_PRIORITY,UNRELIABLE,0,m_bytePlayerID);

		m_bHasAimUpdates = FALSE;
	}
}

//----------------------------------------------------

void CPlayer::StoreOnFootFullSyncData(ONFOOT_SYNC_DATA *pofSync)
{
	m_byteVehicleID = 0;

	memcpy(&m_ofSync,pofSync,sizeof(ONFOOT_SYNC_DATA));

	switch (m_ofSync.byteCurrentWeapon & 0x7F)
	{
		case 1:
		case 8:
		case 16:
		case 17:
		case 18:
		case 34:
		case 35:
		case 36:
		case 39:
		case 40:
			m_ofSync.byteCurrentWeapon &= 0x80;
			break;
	}

	UpdatePosition(m_ofSync.vecPos.X,m_ofSync.vecPos.Y,m_ofSync.vecPos.Z);
	m_byteUpdateFromNetwork = UPDATE_TYPE_ONFOOT;

	m_fRotation = m_ofSync.fRotation;
	m_fHealth = (float)m_ofSync.byteHealth;

	SetState(PLAYER_STATE_ONFOOT);
}

//----------------------------------------------------

void CPlayer::StoreAimSyncData(AIM_SYNC_DATA *paimSync)
{
	memcpy(&m_aimSync,paimSync,sizeof(AIM_SYNC_DATA));
	m_bHasAimUpdates = TRUE;
}

//----------------------------------------------------

void CPlayer::StoreInCarFullSyncData(INCAR_SYNC_DATA *picSync)
{
	m_byteVehicleID = picSync->byteVehicleID;
	m_byteSeatID = 0;

	memcpy(&m_icSync,picSync,sizeof(INCAR_SYNC_DATA));
	UpdatePosition(m_icSync.vecPos.X,m_icSync.vecPos.Y,m_icSync.vecPos.Z);

	m_fHealth = (float)m_icSync.bytePlayerHealth;
	m_byteUpdateFromNetwork = UPDATE_TYPE_INCAR;

	CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt(m_byteVehicleID);
	if(pVehicle) pVehicle->m_byteDriverID = m_bytePlayerID;

	SetState(PLAYER_STATE_DRIVER);
}

//----------------------------------------------------

void CPlayer::StorePassengerFullSyncData(PASSENGER_SYNC_DATA *ppsSync)
{
	m_byteVehicleID = ppsSync->byteVehicleID;

	memcpy(&m_psSync,ppsSync,sizeof(PASSENGER_SYNC_DATA));

	switch (m_psSync.byteCurrentWeapon & 0x7F)
	{
		case 1:
		case 8:
		case 16:
		case 17:
		case 18:
		case 34:
		case 35:
		case 36:
		case 39:
		case 40:
			m_psSync.byteCurrentWeapon &= 0x80;
			break;
	}

	UpdatePosition(m_psSync.vecPos.X,m_psSync.vecPos.Y,m_psSync.vecPos.Z);

	m_fHealth = (float)m_psSync.bytePlayerHealth;
	m_byteUpdateFromNetwork = UPDATE_TYPE_PASSENGER;

	SetState(PLAYER_STATE_PASSENGER);
}

//----------------------------------------------------

void CPlayer::Say(PCHAR szText, BYTE byteTextLength)
{
	PlayerID playerid = pNetGame->GetRakServer()->GetPlayerIDFromIndex(m_bytePlayerID);

	RakNet::BitStream bsSend;
	bsSend.Write(m_bytePlayerID);
	bsSend.Write(byteTextLength);
	bsSend.Write(szText,byteTextLength);

	pNetGame->GetRakServer()->RPC("Chat",&bsSend,HIGH_PRIORITY,RELIABLE,0,UNASSIGNED_PLAYER_ID,true,false);
}

//----------------------------------------------------

void CPlayer::Privmsg(BYTE byteToPlayerID, PCHAR szText, BYTE byteTextLength)
{
	PlayerID playerid = pNetGame->GetRakServer()->GetPlayerIDFromIndex(m_bytePlayerID);
	PlayerID toplayerid = pNetGame->GetRakServer()->GetPlayerIDFromIndex(byteToPlayerID);

	RakNet::BitStream bsSend;
	bsSend.Write(m_bytePlayerID);
	bsSend.Write(byteToPlayerID);
	bsSend.Write(byteTextLength);
	bsSend.Write(szText,byteTextLength);

	pNetGame->GetRakServer()->RPC("Privmsg",&bsSend,HIGH_PRIORITY,RELIABLE,0,playerid,false,false);
	pNetGame->GetRakServer()->RPC("Privmsg",&bsSend,HIGH_PRIORITY,RELIABLE,0,toplayerid,false,false);
}

//----------------------------------------------------

void CPlayer::TeamPrivmsg(PCHAR szText, BYTE byteTextLength)
{
	PlayerID playerid = pNetGame->GetRakServer()->GetPlayerIDFromIndex(m_bytePlayerID);

	RakNet::BitStream bsSend;
	bsSend.Write(m_bytePlayerID);
	bsSend.Write(byteTextLength);
	bsSend.Write(szText,byteTextLength);

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	for(int i = 0; i < MAX_PLAYERS; i++)
	{
		if(pPlayerPool->GetSlotState(i) &&
			pPlayerPool->GetAt(m_bytePlayerID)->GetTeam() == pPlayerPool->GetAt(i)->GetTeam())
		{
			pNetGame->GetRakServer()->RPC("TeamPrivmsg",&bsSend,HIGH_PRIORITY,RELIABLE,0,
				pNetGame->GetRakServer()->GetPlayerIDFromIndex(i),false,false);
		}
	}
}

//----------------------------------------------------

void CPlayer::HandleDeath(BYTE byteReason, BYTE byteWhoWasResponsible)
{
	RakNet::BitStream bsPlayerDeath;
	PlayerID playerid = pNetGame->GetRakServer()->GetPlayerIDFromIndex(m_bytePlayerID);

	SetState(PLAYER_STATE_WASTED);

	pNetGame->GetFilterScripts()->OnPlayerDeath((cell)m_bytePlayerID, (cell)byteWhoWasResponsible, (cell)byteReason);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	if(pGameMode) pGameMode->OnPlayerDeath((cell)m_bytePlayerID, (cell)byteWhoWasResponsible, (cell)byteReason);

	bsPlayerDeath.Write(m_bytePlayerID);

	// Broadcast it
	pNetGame->GetRakServer()->RPC("Death",&bsPlayerDeath,HIGH_PRIORITY,RELIABLE,0,playerid,true,false);

	logprintf("<%s> died",pNetGame->GetPlayerPool()->GetPlayerName(m_bytePlayerID));
}

//----------------------------------------------------

void CPlayer::SetSpawnInfo(PLAYER_SPAWN_INFO *pSpawn)
{
	memcpy(&m_SpawnInfo,pSpawn,sizeof(PLAYER_SPAWN_INFO));
	m_bHasSpawnInfo = TRUE;
}

//----------------------------------------------------
// Spawns a player for the world using its
// SpawnInfo.

void CPlayer::Spawn()
{
	if(m_bHasSpawnInfo) {
	
		pNetGame->GetFilterScripts()->OnPlayerSpawn((cell)m_bytePlayerID);
		CGameMode *pGameMode = pNetGame->GetGameMode();
		if(pGameMode) pGameMode->OnPlayerSpawn((cell)m_bytePlayerID);

		// Reset all their sync attributes.
		m_ofSync.vecPos.X = m_SpawnInfo.vecPos.X;
		m_ofSync.vecPos.Y = m_SpawnInfo.vecPos.Y;
		m_ofSync.vecPos.Z = m_SpawnInfo.vecPos.Z;
		m_vecPos.X = m_SpawnInfo.vecPos.X;
		m_vecPos.Y = m_SpawnInfo.vecPos.Y;
		m_vecPos.Z = m_SpawnInfo.vecPos.Z;
		m_ofSync.fRotation = m_SpawnInfo.fRotation;
		m_byteVehicleID = 0;
	
		// Spawn them
		SpawnForWorld(m_SpawnInfo.byteTeam,m_SpawnInfo.iSkin,&m_SpawnInfo.vecPos,m_SpawnInfo.fRotation);
	}
}

//----------------------------------------------------
// This is the method used for respawning.

void CPlayer::SpawnForWorld(BYTE byteTeam, int iSkin, VECTOR * vecPos, float fRotation)
{
	RakNet::BitStream bsPlayerSpawn;
	PlayerID playerid = pNetGame->GetRakServer()->GetPlayerIDFromIndex(m_bytePlayerID);

	bsPlayerSpawn.Write(m_bytePlayerID);
	bsPlayerSpawn.Write(byteTeam);
	bsPlayerSpawn.Write(iSkin);
	bsPlayerSpawn.Write(vecPos->X);
	bsPlayerSpawn.Write(vecPos->Y);
	bsPlayerSpawn.Write(vecPos->Z);
	bsPlayerSpawn.Write(fRotation);
	bsPlayerSpawn.Write(m_dwColor);

	pNetGame->GetRakServer()->RPC("Spawn",&bsPlayerSpawn,
		HIGH_PRIORITY,RELIABLE,0,playerid,true,false);

	SetState(PLAYER_STATE_SPAWNED);

	// Set their initial sync position to their spawn position.
	m_ofSync.vecPos.X = vecPos->X;
	m_ofSync.vecPos.Y = vecPos->Y;
	m_ofSync.vecPos.Z = vecPos->Z;
}

//----------------------------------------------------
// This is the method used for spawning players that
// already exist in the world when the client connects.

void CPlayer::SpawnForPlayer(BYTE byteForPlayerID)
{
	RakNet::BitStream bsPlayerSpawn;

	bsPlayerSpawn.Write(m_bytePlayerID);
	bsPlayerSpawn.Write(m_SpawnInfo.byteTeam);
	bsPlayerSpawn.Write(m_SpawnInfo.iSkin);
	bsPlayerSpawn.Write(m_ofSync.vecPos.X);
	bsPlayerSpawn.Write(m_ofSync.vecPos.Y);
	bsPlayerSpawn.Write(m_ofSync.vecPos.Z);
	bsPlayerSpawn.Write(m_ofSync.fRotation);
	bsPlayerSpawn.Write(m_dwColor);

	pNetGame->GetRakServer()->RPC("Spawn",&bsPlayerSpawn,HIGH_PRIORITY,RELIABLE,
		0,pNetGame->GetRakServer()->GetPlayerIDFromIndex(byteForPlayerID),false,false);
}

//----------------------------------------------------

void CPlayer::EnterVehicle(BYTE byteVehicleID, BYTE bytePassenger)
{
	// Just send the notification to all the clients.
	RakNet::BitStream bsVehicle;
	PlayerID playerid = pNetGame->GetRakServer()->GetPlayerIDFromIndex(m_bytePlayerID);


	pNetGame->GetFilterScripts()->OnPlayerEnterVehicle((cell)m_bytePlayerID, (cell)byteVehicleID, (cell)bytePassenger);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	if(pGameMode) pGameMode->OnPlayerEnterVehicle((cell)m_bytePlayerID, (cell)byteVehicleID, (cell)bytePassenger);

	bsVehicle.Write(m_bytePlayerID);
	bsVehicle.Write(byteVehicleID);
	bsVehicle.Write(bytePassenger);

	pNetGame->GetRakServer()->RPC("EnterVehicle",&bsVehicle,HIGH_PRIORITY,RELIABLE_ORDERED,0,playerid,true,false);
}

//----------------------------------------------------

void CPlayer::ExitVehicle(BYTE byteVehicleID)
{
	// Just send the notification to all the clients.
	RakNet::BitStream bsVehicle;
	PlayerID playerid = pNetGame->GetRakServer()->GetPlayerIDFromIndex(m_bytePlayerID);

	//SetState(PLAYER_STATE_EXIT_VEHICLE);

	pNetGame->GetFilterScripts()->OnPlayerExitVehicle((cell)m_bytePlayerID, (cell)byteVehicleID);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	if(pGameMode) pGameMode->OnPlayerExitVehicle((cell)m_bytePlayerID, (cell)byteVehicleID);

	bsVehicle.Write(m_bytePlayerID);
	bsVehicle.Write(byteVehicleID);

	pNetGame->GetRakServer()->RPC("ExitVehicle",&bsVehicle,HIGH_PRIORITY,RELIABLE_ORDERED,
		0,playerid,true,false);
}

//----------------------------------------------------

void CPlayer::SetPlayerColor(DWORD dwColor)
{
	RakNet::BitStream bsColor;

	m_dwColor = dwColor;

	bsColor.Write(m_bytePlayerID);
	bsColor.Write(dwColor);

	pNetGame->GetRakServer()->RPC("ScrSetPlayerColor",&bsColor,HIGH_PRIORITY,RELIABLE,
		0,UNASSIGNED_PLAYER_ID,true,false);
}

//----------------------------------------------------

void CPlayer::SetCheckpoint(float fX, float fY, float fZ, float fSize)
{
	m_vecCheckpoint.X = fX;
	m_vecCheckpoint.Y = fY;
	m_vecCheckpoint.Z = fZ;
	m_fCheckpointSize = fSize;
	ToggleCheckpoint(TRUE);
}

//----------------------------------------------------

void CPlayer::ToggleCheckpoint(BOOL bEnabled)
{
	m_bCheckpointEnabled = bEnabled;
	m_bInCheckpoint = FALSE;

	RakServerInterface* pRak = pNetGame->GetRakServer();

	RakNet::BitStream bsParams;

	if (bEnabled)
	{
		bsParams.Write(m_vecCheckpoint.X);
		bsParams.Write(m_vecCheckpoint.Y);
		bsParams.Write(m_vecCheckpoint.Z);
		bsParams.Write(m_fCheckpointSize);
		pRak->RPC("SetCheckpoint", &bsParams, HIGH_PRIORITY, RELIABLE, 0,
			pRak->GetPlayerIDFromIndex(m_bytePlayerID), false,false);
	} else {
		pRak->RPC("DisableCheckpoint", &bsParams, HIGH_PRIORITY, RELIABLE, 0,
			pRak->GetPlayerIDFromIndex(m_bytePlayerID), false,false);
	}
}

//----------------------------------------------------
// EOF
