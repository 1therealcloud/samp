/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: player.cpp,v 1.39 2006/05/07 15:35:32 kyeman Exp $

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD14(player,0)
#endif

#define NOT_KEY_FIRE 0xFB

extern CNetGame *pNetGame;

//----------------------------------------------------

// 0x484600
void CPlayer::Reset()
{
	m_iUpdateFromNetwork = UPDATE_TYPE_NONE;
	m_VehicleID = 0;
	m_bHasAimUpdates = FALSE;
	m_bHasTrailerUpdates = FALSE;
	m_byteState = PLAYER_STATE_NONE;
	m_dwColor = 0;
	m_lrAnalog = 0;
	m_udAnalog = 0;
	m_dwKeys = 0;
	m_dwLastKeys = 0;

	m_vecPos.X = 0.0f;
	m_vecPos.Y = 0.0f;
	m_vecPos.Z = 0.0f;
	m_quatRotation.x = 0.0f;
	m_quatRotation.y = 0.0f;
	m_quatRotation.z = 0.0f;
	m_quatRotation.w = 0.0f;
	m_fRotation = 0.0f;
	m_fHealth = 0.0f;
	m_fArmour = 0.0f;
	m_fGameTime = 0.0f;
	m_byteTime = 0;
	m_byteWantedLevel = 0;
	m_byteFightingStyle = 4;

	m_bCheckpointEnabled = FALSE;
	m_bRaceCheckpointEnabled = FALSE;
	m_iInteriorId = 0;
	m_byteSpectateType = 0;
	m_SpectateID = 0xFFFFFFFF;
	m_bPositionSet = FALSE;
	m_iPositionSetTick = 0;
	m_bInModShop = FALSE;
	m_byteSeatID = 0;
	m_iLastStreamTick = pNetGame->GetTime();

	int i;
	for (i = 0; i < 13; i++)
	{
		m_byteSlotWeapon[i] = 0;
		m_dwSlotAmmo[i] = 0;
	}

	SetCurrentWeapon(0);
	m_TargetPlayerID = INVALID_PLAYER_ID;
	m_TargetActorID = 0xFFFF;

	int x;
	for (x = 0; x < NUM_WEAPON_SKILLS; x++) m_wSkillLevel[x] = 999;

	memset(&m_bPlayerStreamedIn[0],0,sizeof(m_bPlayerStreamedIn));
	memset(&m_bVehicleStreamedIn[0],0,sizeof(m_bVehicleStreamedIn));
	memset(&m_bVehicleParams[0],0,sizeof(m_bVehicleParams));
	memset(&m_bLabelStreamedIn[0],0,sizeof(m_bLabelStreamedIn));
	memset(&m_bPickupStreamedIn[0],0,sizeof(m_bPickupStreamedIn));
	memset(&m_bActorStreamedIn[0],0,sizeof(m_bActorStreamedIn));
	m_iStreamedPlayers = 0;
	m_iStreamedVehicles = 0;
	m_iStreamedUnused = 0;
	m_iStreamedLabels = 0;
	m_iStreamedPickups = 0;
	m_iStreamedActors = 0;

	m_bHasSpawnInfo = FALSE;
	memset(&m_SpawnInfo,0,sizeof(PLAYER_SPAWN_INFO));

	m_byteTime = 0;
	m_fGameTime = 720.0f;

	m_iRecordingType = 0;
	m_pRecordingFile = NULL;

	m_iLastMarkersTick = pNetGame->GetTime();

	if (m_pTextDraws) delete m_pTextDraws;
	m_pTextDraws = new CPlayerTextDraws();
	m_pTextDraws->SetID(m_PlayerID);

	if (m_pLabels) delete m_pLabels;
	m_pLabels = new CPlayer3DLabels();
	m_pLabels->SetID(m_PlayerID);

	if (m_pPlayerVars) delete m_pPlayerVars;
	m_pPlayerVars = new CPlayerVars();

	m_vecMoveSpeed.X = 0.0f;
	m_vecMoveSpeed.Y = 0.0f;
	m_vecMoveSpeed.Z = 0.0f;

	int n;
	for (n = 0; n < MAX_PLAYER_ATTACHED_OBJECTS; n++)
	{
		m_bAttachedObjectSlotState[n] = FALSE;
		memset(&m_AttachedObjects[n],0,sizeof(ATTACHED_OBJECT));
	}

	m_bEditingObject = FALSE;
	m_bEditingAttachedObject = FALSE;
	m_wDialogID = 0;
	m_iControllable = 1;

	m_iLastShotTick = pNetGame->GetTime();
	m_byteLastShotWeapon = 0;
	memset(&m_LastBullet,0,sizeof(BULLET_SYNC_DATA));

	m_CameraTargets.wObjectID = 0xFFFF;
	m_CameraTargets.VehicleID = 0xFFFF;
	m_CameraTargets.PlayerID = 0xFFFF;
	m_CameraTargets.wActorID = 0xFFFF;

	m_bCameraTargetEnabled = FALSE;
	m_dwLastOnFootSyncTick = 0;
	m_dwLastInCarSyncTick = 0;
	m_bHasJoined = FALSE;
	m_bStreamingBlocked = false;
}

//----------------------------------------------------

// 0x487a50
void CPlayer::Process(float fElapsedTime)
{
	static float fLastSync = 0.0;
	m_fGameTime += fElapsedTime;
	if(m_pFileTransfer) m_pFileTransfer->Process(fElapsedTime);
	if(IsActive()) {
		if(m_iUpdateFromNetwork != UPDATE_TYPE_NONE)  {
			BroadcastSyncData();
			m_iUpdateFromNetwork = UPDATE_TYPE_NONE;
		}
		
		if (m_byteTime) // If this player has private time
		{
			if (m_fGameTime - fLastSync >= 300.0f) // Sync to server every 5 minutes (no chance of lagging in there really)
			{
				if (m_fGameTime >= 1440.0f) m_fGameTime -= 1440.0f; // Limit to 24 hours
				fLastSync = m_fGameTime; // Only do it here as it's not going to be far out and it means syncs are correct
				int iTime;
				iTime = (int)m_fGameTime;

				RakNet::BitStream bsPlayerTime;

				bsPlayerTime.Write((BYTE)(iTime / 60));
				bsPlayerTime.Write((BYTE)(iTime % 60));

				pNetGame->SendRPC(RPC_ScrSetPlayerTime,&bsPlayerTime,m_PlayerID,2);
			}
		}
	}
	
}

//----------------------------------------------------

// 0x4849f0
CPlayer::CPlayer()
{
	m_PlayerID = INVALID_PLAYER_ID;
	m_pLabels = NULL;
	m_pTextDraws = NULL;
	m_pPlayerVars = NULL;
	m_bSpawnRequested = FALSE;
	m_szUnused[0] = 0;

	memset(&m_aimSync,0,sizeof(AIM_SYNC_DATA));
	memset(&m_icSync,0,sizeof(INCAR_SYNC_DATA));
	memset(&m_psSync,0,sizeof(PASSENGER_SYNC_DATA));
	memset(&m_ofSync,0,sizeof(ONFOOT_SYNC_DATA));
	memset(&m_spSync,0,sizeof(SPECTATOR_SYNC_DATA));
	memset(&m_trSync,0,sizeof(TRAILER_SYNC_DATA));

	m_byteCurrentWeapon = 0;
	m_pFileTransfer = new CFileTransfer();
	Reset();
}

//----------------------------------------------------

// 0x484b00
CPlayer::~CPlayer()
{
	if (m_pTextDraws) delete m_pTextDraws;
	if (m_pLabels) delete m_pLabels;
	if (m_pPlayerVars) delete m_pPlayerVars;
	if (m_pFileTransfer) delete m_pFileTransfer;
}

//----------------------------------------------------

// 0x484b70
void CPlayer::SendIngameTimer()
{
	int iTime = pNetGame->GetTime();
	RakNet::BitStream bsTime;
	bsTime.Write(iTime);
	pNetGame->SendRPC(RPC_ScrSetIngameTimer,&bsTime,m_PlayerID,2);
}

//----------------------------------------------------

int CPlayer::GetPing()
{
	PlayerID playerid = pNetGame->GetRakServer()->GetPlayerIDFromIndex(m_PlayerID);
	return pNetGame->GetRakServer()->GetLastPing(playerid);
}

//----------------------------------------------------

// 0x483630
void CPlayer::SetState(BYTE byteNewState)
{
	BYTE byteOldState;
	if(m_byteState != byteNewState) {
		byteOldState = m_byteState;
		m_byteState = byteNewState;

		pNetGame->GetFilterScripts()->OnPlayerStateChange(m_PlayerID,m_byteState,byteOldState);
		CGameMode *pGameMode = pNetGame->GetGameMode();
		if(pGameMode) pGameMode->OnPlayerStateChange(m_PlayerID,m_byteState,byteOldState);
	}
}

//----------------------------------------------------

// 0x486620
void CPlayer::UpdatePosition(float x, float y, float z, bool bForceStream)
{
	m_vecPos.X = x; 
	m_vecPos.Y = y; 
	m_vecPos.Z = z;

	if(m_bPositionSet)
	{
		if(pNetGame->GetTime() - m_iPositionSetTick < 5000)
		{
			if(GetDistance(m_vecPositionSet.X,m_vecPositionSet.Y,m_vecPositionSet.Z) > fStreamDistance) return;
		}
		m_bPositionSet = FALSE;
		bForceStream = true;
	}

	if(bForceStream)
	{
		ProcessStreaming();
	}
	else if(pNetGame->GetTime() - m_iLastStreamTick > iStreamRate)
	{
		ProcessStreaming();
		m_iLastStreamTick = pNetGame->GetTime();
	}

	if (m_bCheckpointEnabled)
	{
		float fSX = (m_vecPos.X - m_vecCheckpoint.X) * (m_vecPos.X - m_vecCheckpoint.X);
		float fSY = (m_vecPos.Y - m_vecCheckpoint.Y) * (m_vecPos.Y - m_vecCheckpoint.Y);
		float fSZ = (m_vecPos.Z - m_vecCheckpoint.Z) * (m_vecPos.Z - m_vecCheckpoint.Z);

		if((float)sqrt(fSX + fSY + fSZ) < m_fCheckpointSize)
		{
			if(!m_bInCheckpoint) {
				m_bInCheckpoint = TRUE;
				pNetGame->GetFilterScripts()->OnPlayerEnterCheckpoint((cell)m_PlayerID);
				CGameMode *pGameMode = pNetGame->GetGameMode();
				if(pGameMode) pGameMode->OnPlayerEnterCheckpoint((cell)m_PlayerID);
			}
		} 
		else {
			if(m_bInCheckpoint) {
				m_bInCheckpoint = FALSE;
				pNetGame->GetFilterScripts()->OnPlayerLeaveCheckpoint((cell)m_PlayerID);
				CGameMode *pGameMode = pNetGame->GetGameMode();
				if(pGameMode) pGameMode->OnPlayerLeaveCheckpoint((cell)m_PlayerID);
			}
		}
	}

	if (m_bRaceCheckpointEnabled)
	{
		float fSX = (m_vecPos.X - m_vecRaceCheckpoint.X) * (m_vecPos.X - m_vecRaceCheckpoint.X);
		float fSY = (m_vecPos.Y - m_vecRaceCheckpoint.Y) * (m_vecPos.Y - m_vecRaceCheckpoint.Y);
		float fSZ = (m_vecPos.Z - m_vecRaceCheckpoint.Z) * (m_vecPos.Z - m_vecRaceCheckpoint.Z);

		if((float)sqrt(fSX + fSY + fSZ) < m_fRaceCheckpointSize)
		{
			if(!m_bInRaceCheckpoint) {
				m_bInRaceCheckpoint = TRUE;
				pNetGame->GetFilterScripts()->OnPlayerEnterRaceCheckpoint((cell)m_PlayerID);
				CGameMode *pGameMode = pNetGame->GetGameMode();
				if(pGameMode) pGameMode->OnPlayerEnterRaceCheckpoint((cell)m_PlayerID);
			}
		} 
		else {
			if(m_bInRaceCheckpoint) {
				m_bInRaceCheckpoint = FALSE;
				pNetGame->GetFilterScripts()->OnPlayerLeaveRaceCheckpoint((cell)m_PlayerID);
				CGameMode *pGameMode = pNetGame->GetGameMode();
				if(pGameMode) pGameMode->OnPlayerLeaveRaceCheckpoint((cell)m_PlayerID);
			}
		}
	}
}

//----------------------------------------------------

// 0x4868a0
void CPlayer::BroadcastSyncData()
{
	RakNet::BitStream bsSync;
	WORD wKeys;

	if(m_bPositionSet) return;

	if( GetState() == PLAYER_STATE_ONFOOT &&
		m_iUpdateFromNetwork == UPDATE_TYPE_ONFOOT )
	{
		if(!m_iControllable) {
			m_ofSync.lrAnalog = 0;
			m_ofSync.udAnalog = 0;
			m_ofSync.wKeys = 0;
		}

		bsSync.Write((BYTE)ID_PLAYER_SYNC);
		bsSync.Write(m_PlayerID);

		// LEFT/RIGHT KEYS
		if(m_ofSync.lrAnalog) {
			bsSync.Write(true);
			bsSync.Write(m_ofSync.lrAnalog);
		} else {
			bsSync.Write(false);
		}

		// UP/DOWN KEYS
		if(m_ofSync.udAnalog) {
			bsSync.Write(true);
			bsSync.Write(m_ofSync.udAnalog);
		} else {
			bsSync.Write(false);
		}

		// GENERAL KEYSET
		bsSync.Write(m_ofSync.wKeys);
		
		// VECTOR POSITION
		bsSync.Write((const char*)&m_ofSync.vecPos,sizeof(VECTOR));
	
		// ROTATION
		bsSync.WriteNormQuat(m_ofSync.quatRotation.w,m_ofSync.quatRotation.x,m_ofSync.quatRotation.y,m_ofSync.quatRotation.z);

		// HEALTH/ARMOR
		BYTE byteSyncHealthArmour=0;
		if( m_ofSync.byteHealth > 0 && m_ofSync.byteHealth < 100 ) {
			byteSyncHealthArmour = ((BYTE)(m_ofSync.byteHealth / 7)) << 4;
		} 
		else if(m_ofSync.byteHealth >= 100) {
			byteSyncHealthArmour = 0xF << 4;
		}

		if( m_ofSync.byteArmour > 0 && m_ofSync.byteArmour < 100 ) {
			byteSyncHealthArmour |=  (BYTE)(m_ofSync.byteArmour / 7);
		}
		else if(m_ofSync.byteArmour >= 100) {
			byteSyncHealthArmour |= 0xF;
		}

		bsSync.Write(byteSyncHealthArmour);

		// CURRENT WEAPON
		bsSync.Write((BYTE)m_ofSync.byteCurrentWeapon);

		// SPECIAL ACTION
		bsSync.Write(m_ofSync.byteSpecialAction);

		// MOVE SPEED VECTORS
		bsSync.WriteVector(m_ofSync.vecMoveSpeed.X,m_ofSync.vecMoveSpeed.Y,m_ofSync.vecMoveSpeed.Z);

		// VEHICLE SURFING (POSITION RELATIVE TO CAR SYNC)
		if(m_ofSync.SurfVehicleId) {
			bsSync.Write(true);
			bsSync.Write(m_ofSync.SurfVehicleId);
			bsSync.Write((PCHAR)&m_ofSync.vecSurfOffsets,sizeof(VECTOR));
		} else {
			bsSync.Write(false);
		}

		// ANIMATION
		if(m_ofSync.dwAnimation) {
			bsSync.Write(true);
			bsSync.Write(m_ofSync.dwAnimation);
		} else {
			bsSync.Write(false);
		}

		pNetGame->BroadcastData(&bsSync,m_PlayerID,TRUE);
	}
	else if(GetState() == PLAYER_STATE_DRIVER &&
		m_iUpdateFromNetwork == UPDATE_TYPE_INCAR )
	{			
		if(!m_iControllable) {
			m_icSync.lrAnalog = 0;
			m_icSync.udAnalog = 0;
			m_icSync.wKeys = 0;
		}

		bsSync.Write((BYTE)ID_VEHICLE_SYNC);
		bsSync.Write(m_PlayerID);

		// VEHICLEID
		bsSync.Write(m_icSync.VehicleID);

		// KEYS
		bsSync.Write(m_icSync.lrAnalog);
		bsSync.Write(m_icSync.udAnalog);
		bsSync.Write(m_icSync.wKeys);

		// ROTATION / POSITION / MOVE SPEED
		bsSync.WriteNormQuat(m_icSync.quatRotation.w,m_icSync.quatRotation.x,m_icSync.quatRotation.y,m_icSync.quatRotation.z);
		bsSync.Write((const char*)&m_icSync.vecPos,sizeof(VECTOR));
		bsSync.WriteVector(m_icSync.vecMoveSpeed.X,m_icSync.vecMoveSpeed.Y,m_icSync.vecMoveSpeed.Z);

		// CAR HEALTH
		bsSync.Write((WORD)m_icSync.fCarHealth);

		// HEALTH/ARMOR
		BYTE byteSyncHealthArmour=0;
		if( m_icSync.bytePlayerHealth > 0 && m_icSync.bytePlayerHealth < 100 ) {
			byteSyncHealthArmour = ((BYTE)(m_icSync.bytePlayerHealth / 7)) << 4;
		} 
		else if(m_icSync.bytePlayerHealth >= 100) {
			byteSyncHealthArmour = 0xF << 4;
		}

		if( m_icSync.bytePlayerArmour > 0 && m_icSync.bytePlayerArmour < 100 ) {
			byteSyncHealthArmour |=  (BYTE)(m_icSync.bytePlayerArmour / 7);
		}
		else if(m_icSync.bytePlayerArmour >= 100) {
			byteSyncHealthArmour |= 0xF;
		}

		bsSync.Write(byteSyncHealthArmour);

		// CURRENT WEAPON
		bsSync.Write((BYTE)m_icSync.byteCurrentWeapon);

		// SIREN
		if(m_icSync.byteSirenOn) bsSync.Write(true);
		else bsSync.Write(false);

		// PLANE LANDING GEAR
		if(m_icSync.byteLandingGearState) bsSync.Write(true);
		else bsSync.Write(false);

		// HYDRA AND TRAIN SPECIAL
		if(m_icSync.dwModelData) {
			bsSync.Write(true);
			bsSync.Write(m_icSync.dwModelData);
		} else {
			bsSync.Write(false);
		}

		// TRAILER SPECIAL
		if(m_icSync.TrailerID) {
			bsSync.Write(true);
			bsSync.Write(m_icSync.TrailerID);
		} else {
			bsSync.Write(false);
		}

		pNetGame->BroadcastData(&bsSync,m_PlayerID,TRUE);
	}
	else if(GetState() == PLAYER_STATE_PASSENGER &&
		m_iUpdateFromNetwork == UPDATE_TYPE_PASSENGER)
	{			
		if(!m_iControllable) {
			m_psSync.lrAnalog = 0;
			m_psSync.udAnalog = 0;
			m_psSync.wKeys = 0;
		}

		wKeys = m_psSync.wKeys;
		if (m_psSync.byteCurrentWeapon == WEAPON_CAMERA) m_psSync.wKeys &= NOT_KEY_FIRE;
		bsSync.Write((BYTE)ID_PASSENGER_SYNC);
		bsSync.Write(m_PlayerID);
		bsSync.Write((PCHAR)&m_psSync,sizeof (PASSENGER_SYNC_DATA));
		pNetGame->BroadcastData(&bsSync,m_PlayerID,TRUE);
		m_psSync.wKeys = wKeys;
	}

	if(m_bHasAimUpdates) {
		bsSync.Reset();
		bsSync.Write((BYTE)ID_AIM_SYNC);
		bsSync.Write(m_PlayerID);
		bsSync.Write((PCHAR)&m_aimSync,sizeof(AIM_SYNC_DATA));
		pNetGame->BroadcastData(&bsSync,m_PlayerID,TRUE);
		m_bHasAimUpdates = FALSE;
	}

	if(m_bHasTrailerUpdates) {
		bsSync.Reset();
		bsSync.Write((BYTE)ID_TRAILER_SYNC);
		bsSync.Write(m_PlayerID);
		bsSync.Write((PCHAR)&m_trSync,sizeof(TRAILER_SYNC_DATA));
		pNetGame->BroadcastData(&bsSync,m_PlayerID,TRUE);
		m_bHasTrailerUpdates = FALSE;
	}

	if(m_bHasUnoccupiedUpdates) {
		bsSync.Reset();
		bsSync.Write((BYTE)ID_UNOCCUPIED_SYNC);
		bsSync.Write(m_PlayerID);
		bsSync.Write((PCHAR)&m_ucSync,sizeof(UNOCCUPIED_SYNC_DATA));
		pNetGame->BroadcastUnoccupiedData(&bsSync,m_ucSync.VehicleID,m_PlayerID);
		m_bHasUnoccupiedUpdates = FALSE;
	}
}

//----------------------------------------------------

// 0x484c20
void CPlayer::UpdateMarkers()
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pNetGame->m_iShowPlayerMarkers != 1 || !pPlayerPool) return;

	int iVirtualWorld = pPlayerPool->GetPlayerVirtualWorld(m_PlayerID);
	if(pNetGame->GetTime() - m_iLastMarkersTick <= 2500) return;
	m_iLastMarkersTick = pNetGame->GetTime();

	short sX, sY, sZ;
	RakNet::BitStream bsMarkers;
	int iCount = pPlayerPool->GetHumanCount() - 1;
	bsMarkers.Write((BYTE)ID_MARKERS_SYNC);
	bsMarkers.Write(iCount);

	PLAYERID i = 0;
	float fMaxDistance = pNetGame->m_fPlayerMarkerRadius * pNetGame->m_fPlayerMarkerRadius;
	int iLast = pPlayerPool->GetLastPlayerID();
	while(i <= iLast)
	{
		if(i != m_PlayerID && pPlayerPool->GetSlotState(i) && !pPlayerPool->IsNPC(i))
		{
			CPlayer *pPlayer = pPlayerPool->GetAt(i);
			bsMarkers.Write(i);

			int iPlayerVirtualWorld = pPlayerPool->GetPlayerVirtualWorld(i);
			bool bTooFar = false;
			if(pNetGame->m_bLimitPlayerMarkers)
			{
				if(pPlayer->GetDistanceSquared(m_vecPos.X,m_vecPos.Y) > fMaxDistance) bTooFar = true;
			}

			if(!pPlayer->IsActive() || iPlayerVirtualWorld != iVirtualWorld || bTooFar)
			{
				bsMarkers.Write(false);
			}
			else
			{
				bsMarkers.Write(true);
				sX = (short)pPlayer->m_vecPos.X;
				sY = (short)pPlayer->m_vecPos.Y;
				sZ = (short)pPlayer->m_vecPos.Z;
				bsMarkers.Write(sX);
				bsMarkers.Write(sY);
				bsMarkers.Write(sZ);
			}
		}
		i++;
	}

	pNetGame->SendData(&bsMarkers,m_PlayerID);
}

//----------------------------------------------------

// 0x483690
BOOL CPlayer::StoreUnoccupiedSyncData(UNOCCUPIED_SYNC_DATA *pucSync)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return FALSE;
	if(!pVehiclePool->GetSlotState(pucSync->VehicleID)) return FALSE;
	if(!pVehiclePool->GetAt(pucSync->VehicleID)) return FALSE;

	memcpy(&m_ucSync,pucSync,sizeof(UNOCCUPIED_SYNC_DATA));
	m_bHasUnoccupiedUpdates = TRUE;
	return TRUE;
}

//----------------------------------------------------

// 0x483700
void CPlayer::StoreAimSyncData(AIM_SYNC_DATA *paimSync)
{
	m_bHasAimUpdates = FALSE;
	memcpy(&m_aimSync,paimSync,sizeof(AIM_SYNC_DATA));

	float fSquareMagnitude = VectorSquareMagnitude(&m_aimSync.vecAimf1);
	if(fSquareMagnitude > 0.0f && fSquareMagnitude < 1.5f && IsValidPosition(&m_aimSync.vecAimPos))
	{
		m_bHasAimUpdates = TRUE;
	}
}

//----------------------------------------------------

// 0x483770
void CPlayer::StoreCameraTargets(CAMERA_TARGETS *pTargets)
{
	if(!m_bCameraTargetEnabled) return;
	memcpy(&m_CameraTargets,pTargets,sizeof(CAMERA_TARGETS));
}

//----------------------------------------------------

// 0x483790
void CPlayer::ToggleCameraTarget(BOOL bEnabled)
{
	RakNet::BitStream bsSend;

	if(bEnabled)
	{
		if(!m_bCameraTargetEnabled)
		{
			m_bCameraTargetEnabled = TRUE;
			bsSend.Write(true);
			pNetGame->SendRPC(RPC_ScrUpdateCameraTarget,&bsSend,m_PlayerID,2);
		}
	}
	else
	{
		if(m_bCameraTargetEnabled)
		{
			m_CameraTargets.wObjectID = 0xFFFF;
			m_CameraTargets.VehicleID = 0xFFFF;
			m_CameraTargets.PlayerID = 0xFFFF;
			m_CameraTargets.wActorID = 0xFFFF;
			m_bCameraTargetEnabled = FALSE;

			RakNet::BitStream bsSend;
			bsSend.Write(false);
			pNetGame->SendRPC(RPC_ScrUpdateCameraTarget,&bsSend,m_PlayerID,2);
		}
	}
}

//----------------------------------------------------

// 0x4838c0
void CPlayer::StoreTrailerFullSyncData(TRAILER_SYNC_DATA* trSync)
{
	if(!pNetGame->GetVehiclePool()) return;

	memcpy(&m_trSync, trSync, sizeof (TRAILER_SYNC_DATA));

	if(m_byteState != PLAYER_STATE_DRIVER) return;
	if(m_icSync.TrailerID != trSync->TrailerID) return;

	CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt(trSync->TrailerID);
	if(pVehicle)
	{
		MATRIX4X4 matWorld;

		QuaternionToMatrix(&m_icSync.quatRotation, &matWorld);
		memcpy(&matWorld.pos, &m_trSync.vecPos, sizeof(VECTOR));

		pVehicle->Update(m_PlayerID, &matWorld, 1000.0f, 0xFFFF, true);
		memcpy(&pVehicle->m_vecMoveSpeed, &m_trSync.vecMoveSpeed, sizeof (VECTOR));

		CFilterScripts * pFilterScripts = pNetGame->GetFilterScripts();
		CGameMode * pGameMode = pNetGame->GetGameMode();
		if(pFilterScripts && pGameMode) {
			if(pFilterScripts->OnTrailerUpdate(m_PlayerID, trSync->TrailerID) &&
				pGameMode->OnTrailerUpdate(m_PlayerID, trSync->TrailerID)) {
				m_bHasTrailerUpdates = TRUE;
			}
		}
	}
}

//----------------------------------------------------

// 0x484eb0
void CPlayer::Say(unsigned char * szText, BYTE byteTextLen)
{
	RakNet::BitStream bsSend;

	bsSend.Write(m_PlayerID);
	bsSend.Write(byteTextLen);
	bsSend.Write((const char *)szText,byteTextLen);

	// Comment by spookie:
	//   Chat text is now sent to all players, including the player that said it.
	//   This is so the filter scripts can modify the text before it gets displayed.

	if(pNetGame->m_bLimitGlobalChatRadius) {
		// we only send to players within pNetGame->m_fGlobalChatRadius
		// and the player who send it
		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		PLAYERID x=0; 
		float fDist; 
		float fAllowedDist = pNetGame->m_fGlobalChatRadius;

		while(x!=MAX_PLAYERS) {
			if((x != m_PlayerID) && pPlayerPool->GetSlotState(x)) {
				fDist = pPlayerPool->GetDistanceFromPlayerToPlayer(m_PlayerID,x);
				if(fDist <= fAllowedDist) {
					pNetGame->SendRPC(RPC_Chat,&bsSend,x,3);
				}
			}
			x++;
		}

		// send to the originating person
		pNetGame->SendRPC(RPC_Chat,&bsSend,m_PlayerID,3);

	} else {
		pNetGame->BroadcastRPC(RPC_Chat,&bsSend,INVALID_PLAYER_ID,3);
	}
}

//----------------------------------------------------

// 0x4839f0
void CPlayer::SetSpawnInfo(PLAYER_SPAWN_INFO *pSpawn)
{
	memcpy(&m_SpawnInfo,pSpawn,sizeof(PLAYER_SPAWN_INFO));
	m_bHasSpawnInfo = TRUE;
}

//----------------------------------------------------

// 0x485020
void CPlayer::HandleDeath(BYTE byteReason, PLAYERID WhoWasResponsible)
{
	RakNet::BitStream bsPlayerDeath;

	SetState(PLAYER_STATE_WASTED);
	
	pNetGame->GetFilterScripts()->OnPlayerDeath((cell)m_PlayerID, (cell)WhoWasResponsible, (cell)byteReason);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	if(pGameMode) pGameMode->OnPlayerDeath((cell)m_PlayerID, (cell)WhoWasResponsible, (cell)byteReason);

	bsPlayerDeath.Write(m_PlayerID);

	pNetGame->BroadcastRPC(RPC_ScrWorldPlayerDeath,&bsPlayerDeath,m_PlayerID,2);

	if ( pConsole && pConsole->GetIntVariable("chatlogging") )
	{
		if ( WhoWasResponsible == INVALID_PLAYER_ID )
		{
			logprintf("[death] %s died %d",pNetGame->GetPlayerPool()->GetPlayerName(m_PlayerID), byteReason);
		} else {
			logprintf("[kill] %s killed %s %s", pNetGame->GetPlayerPool()->GetPlayerName(WhoWasResponsible), pNetGame->GetPlayerPool()->GetPlayerName(m_PlayerID), pNetGame->GetWeaponName(byteReason));
		}
	}

	StreamAllPickupsOut();
}

//----------------------------------------------------

// 0x4851d0
void CPlayer::ProcessStreaming()
{
	int i;
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	CPickupPool *pPickupPool = pNetGame->GetPickupPool();
	CLabelPool *pLabelPool = pNetGame->GetLabelPool();
	CActorPool *pActorPool = pNetGame->GetActorPool();
	int iVirtualWorld = pPlayerPool->GetPlayerVirtualWorld(m_PlayerID);
	float fMaxDistance = fStreamDistance * fStreamDistance;

	if(!pVehiclePool || !pPlayerPool || !pLabelPool || !pPickupPool) return;

	UpdateMarkers();

	// vehicles
	int iLastVehicle = pVehiclePool->GetLastVehicleID();
	i = 1;
	while(i <= iLastVehicle)
	{
		CVehicle *pVehicle = pVehiclePool->GetAt(i);
		int iVehicleWorld = pVehiclePool->GetVehicleVirtualWorld(i);
		if(pVehicle && pVehicle->IsActive() && iVirtualWorld == iVehicleWorld && 
			pVehicle->m_SpawnInfo.iVehicleType != TRAIN_PASSENGER && pVehicle->m_SpawnInfo.iVehicleType != TRAIN_FREIGHT)
		{
			if(pVehicle->GetDistanceSquared(m_vecPos.X,m_vecPos.Y) <= fMaxDistance)
			{
				if(!IsVehicleStreamedIn(i)) StreamVehicleIn(i,false);
			}
			else if(i != m_VehicleID)
			{
				if(IsVehicleStreamedIn(i)) StreamVehicleOut(i);
			}
		}
		else
		{
			if(IsVehicleStreamedIn(i)) StreamVehicleOut(i);
		}
		i++;
	}

	// players
	int iLastPlayer = pPlayerPool->GetLastPlayerID();
	i = 0;
	while(i <= iLastPlayer)
	{
		if(i == m_PlayerID) { i++; continue; }

		CPlayer *pPlayer = pPlayerPool->GetAt(i);
		int iPlayerWorld = pPlayerPool->GetPlayerVirtualWorld(i);
		if(pPlayer && pPlayer->IsActive() && iVirtualWorld == iPlayerWorld)
		{
			float fDistance;
			if(pPlayer->GetState() == PLAYER_STATE_PASSENGER)
			{
				CVehicle *pVehicle;
				if(!pVehiclePool->GetSlotState(pPlayer->m_VehicleID) || !(pVehicle = pVehiclePool->GetAt(pPlayer->m_VehicleID))) { i++; continue; }
				fDistance = pVehicle->GetDistanceSquared(m_vecPos.X,m_vecPos.Y);
			}
			else
			{
				fDistance = pPlayer->GetDistanceSquared(m_vecPos.X,m_vecPos.Y);
			}

			if(fDistance <= fMaxDistance)
			{
				if(!IsPlayerStreamedIn(i)) StreamPlayerIn(i);
			}
			else
			{
				if(IsPlayerStreamedIn(i)) StreamPlayerOut(i);
			}
		}
		else
		{
			if(IsPlayerStreamedIn(i)) StreamPlayerOut(i);
		}
		i++;
	}

	// labels
	for(i = 0; i < MAX_3DTEXT_GLOBAL; i++)
	{
		if(pLabelPool->GetSlotState(i))
		{
			if(pLabelPool->GetAttachedPlayer(i) != 0xFFFF)
			{
				if(IsPlayerStreamedIn(pLabelPool->GetAttachedPlayer(i)))
				{
					if(!IsLabelStreamedIn(i)) StreamLabelIn(i);
				}
				else
				{
					if(IsLabelStreamedIn(i)) StreamLabelOut(i);
				}
			}
			else if(pLabelPool->GetAttachedVehicle(i) != 0xFFFF)
			{
				if(IsVehicleStreamedIn(pLabelPool->GetAttachedVehicle(i)))
				{
					if(!IsLabelStreamedIn(i)) StreamLabelIn(i);
				}
				else
				{
					if(IsLabelStreamedIn(i)) StreamLabelOut(i);
				}
			}
			else
			{
				TEXT_LABEL *pLabel = pLabelPool->GetAt(i);
				if(iVirtualWorld == pLabel->iVirtualWorld &&
					GetDistanceSquared3D(pLabel->fX,pLabel->fY,pLabel->fZ) <= pLabel->fDrawDistance * pLabel->fDrawDistance)
				{
					if(!IsLabelStreamedIn(i)) StreamLabelIn(i);
				}
				else
				{
					if(IsLabelStreamedIn(i)) StreamLabelOut(i);
				}
			}
		}
		else
		{
			if(IsLabelStreamedIn(i)) StreamLabelOut(i);
		}
	}

	// pickups
	int iLastPickup = pPickupPool->GetLastPickupID();
	for(i = 0; i <= iLastPickup; i++)
	{
		if(pPickupPool->GetSlotState(i))
		{
			PICKUP *pPickup = pPickupPool->GetAt(i);
			if((pPickupPool->GetVirtualWorld(i) == -1 || iVirtualWorld == pPickupPool->GetVirtualWorld(i)) &&
				GetDistanceSquared(pPickup->fX,pPickup->fY) <= fMaxDistance)
			{
				if(!IsPickupStreamedIn(i)) StreamPickupIn(i);
			}
			else
			{
				if(IsPickupStreamedIn(i)) StreamPickupOut(i);
			}
		}
		else
		{
			if(IsPickupStreamedIn(i)) StreamPickupOut(i);
		}
	}

	// actors
	int iLastActor = pActorPool->GetLastActorID();
	for(i = 0; i <= iLastActor; i++)
	{
		if(pActorPool->GetSlotState(i))
		{
			CActor *pActor = pActorPool->GetAt(i);
			int iActorWorld = pActorPool->GetVirtualWorld(i);
			if(pActor)
			{
				if(iVirtualWorld == iActorWorld)
				{
					if(pActor->GetDistanceSquared(m_vecPos.X,m_vecPos.Y) <= fMaxDistance)
					{
						if(!IsActorStreamedIn(i)) StreamActorIn(i);
					}
					else
					{
						if(IsActorStreamedIn(i)) StreamActorOut(i);
					}
				}
				else
				{
					if(IsActorStreamedIn(i)) StreamActorOut(i);
				}
			}
			else
			{
				if(IsActorStreamedIn(i)) StreamActorOut(i);
			}
		}
	}
}

//----------------------------------------------------

// 0x487040
void CPlayer::StoreOnFootFullSyncData(ONFOOT_SYNC_DATA *pofSync, DWORD dwTick)
{
	m_VehicleID = 0;

	memcpy(&m_ofSync,pofSync,sizeof(ONFOOT_SYNC_DATA));
	m_dwLastOnFootSyncTick = dwTick;

	UpdatePosition(m_ofSync.vecPos.X,m_ofSync.vecPos.Y,m_ofSync.vecPos.Z,false);

	m_iUpdateFromNetwork = UPDATE_TYPE_ONFOOT;
	memcpy(&m_quatRotation,&m_ofSync.quatRotation,sizeof(QUATERNION));

	MATRIX4X4 matWorld;
	QuaternionToMatrix(&m_quatRotation,&matWorld);
	m_fRotation = (float)atan2(-matWorld.up.X,matWorld.up.Y) * 180.0f / 3.1415927f;
	if(m_fRotation < 0.0f) m_fRotation += 360.0f;
	else if(m_fRotation >= 360.0f) m_fRotation -= 360.0f;

	m_fHealth = (float)m_ofSync.byteHealth;
	m_fArmour = (float)m_ofSync.byteArmour;
	SetCurrentWeapon(m_ofSync.byteCurrentWeapon);

	m_vecMoveSpeed.X = m_ofSync.vecMoveSpeed.X;
	m_vecMoveSpeed.Y = m_ofSync.vecMoveSpeed.Y;
	m_vecMoveSpeed.Z = m_ofSync.vecMoveSpeed.Z;
	m_lrAnalog = m_ofSync.lrAnalog;
	m_udAnalog = m_ofSync.udAnalog;
	m_dwKeys = m_ofSync.wKeys;

	if(m_ofSync.byteAim == 1) m_dwKeys |= 0x10000;
	else if(m_ofSync.byteAim == 2) m_dwKeys |= 0x20000;
	else if(m_ofSync.byteAim == 3) m_dwKeys |= 0x40000;

	CheckKeyUpdatesForScript();
	SetState(PLAYER_STATE_ONFOOT);

	// surfing on an object that does not exist
	if(m_ofSync.SurfVehicleId != 0 && m_ofSync.SurfVehicleId != 0xFFFF)
	{
		if(m_ofSync.SurfVehicleId >= MAX_VEHICLES)
		{
			if(m_ofSync.SurfVehicleId < MAX_VEHICLES + MAX_OBJECTS)
			{
				WORD wObjectID = m_ofSync.SurfVehicleId - MAX_VEHICLES;
				CObjectPool *pObjectPool = pNetGame->GetObjectPool();
				if(pObjectPool && !pObjectPool->GetSlotState(wObjectID))
				{
				m_ofSync.SurfVehicleId = 0xFFFF;
				m_ofSync.vecSurfOffsets.X = 0.0f;
				m_ofSync.vecSurfOffsets.Y = 0.0f;
				m_ofSync.vecSurfOffsets.Z = 0.0f;
				}
			}
		}
	}

	if(m_iRecordingType == RECORDING_TYPE_ONFOOT && m_pRecordingFile)
	{
		int iTime = pNetGame->GetTime() - m_iRecordingStartTick;
		fwrite(&iTime,1,sizeof(int),m_pRecordingFile);
		fwrite(&m_ofSync,1,sizeof(ONFOOT_SYNC_DATA),m_pRecordingFile);
	}
}

//----------------------------------------------------

// 0x483a20
void CPlayer::StreamVehicleOut(VEHICLEID VehicleID)
{
	if(!m_bVehicleStreamedIn[VehicleID]) return;
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();

	pVehiclePool->DestroyForPlayer(VehicleID,m_PlayerID);
	m_bVehicleStreamedIn[VehicleID] = 0;
	m_iStreamedVehicles--;

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
	if(pFilterScripts) pFilterScripts->OnVehicleStreamOut(VehicleID,m_PlayerID);
	if(pGameMode) pGameMode->OnVehicleStreamOut(VehicleID,m_PlayerID);
}

//----------------------------------------------------

// 0x4872a0
void CPlayer::StoreInCarFullSyncData(INCAR_SYNC_DATA *picSync, DWORD dwTick)
{
	if(!pNetGame->GetVehiclePool()) return;

	m_dwLastInCarSyncTick = dwTick;

	if(picSync->VehicleID < MAX_VEHICLES && IsVehicleStreamedIn(picSync->VehicleID))
	{
		m_VehicleID = picSync->VehicleID;
		m_byteSeatID = 0;

		memcpy(&m_icSync,picSync,sizeof(INCAR_SYNC_DATA));

		UpdatePosition(m_icSync.vecPos.X,m_icSync.vecPos.Y,m_icSync.vecPos.Z,false);

		m_fHealth = (float)m_icSync.bytePlayerHealth;
		m_fArmour = (float)m_icSync.bytePlayerArmour;
		SetCurrentWeapon(m_icSync.byteCurrentWeapon);

		m_iUpdateFromNetwork = UPDATE_TYPE_INCAR;

		CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt(m_VehicleID);
		if(pVehicle) 
		{
			MATRIX4X4 matWorld;
			float fVehicleHealth = m_icSync.fCarHealth;

			QuaternionToMatrix(&m_icSync.quatRotation,&matWorld);
			memcpy(&matWorld.pos,&m_icSync.vecPos,sizeof(VECTOR));

			pVehicle->Update(m_PlayerID,&matWorld,fVehicleHealth,m_icSync.TrailerID,true);
			pVehicle->m_vecMoveSpeed.X = m_icSync.vecMoveSpeed.X;
			pVehicle->m_vecMoveSpeed.Y = m_icSync.vecMoveSpeed.Y;
			pVehicle->m_vecMoveSpeed.Z = m_icSync.vecMoveSpeed.Z;
			pVehicle->SetSirenState(m_PlayerID,m_icSync.byteSirenOn);
			pVehicle->ResetWindows();

			if(pVehicle->IsATrainLoco())
			{
				for(int i = 1; i < 4; i++)
				{
					CVehicle *pCarriage = pNetGame->GetVehiclePool()->GetAt(m_VehicleID + i);
					if(pCarriage && pCarriage->IsATrainPart())
					{
						pCarriage->Update(INVALID_PLAYER_ID,&matWorld,fVehicleHealth,m_icSync.TrailerID,true);
					}
				}
			}
		}

		m_lrAnalog = m_icSync.lrAnalog;
		m_udAnalog = m_icSync.udAnalog;
		m_dwKeys = m_icSync.wKeys;

		if(m_icSync.byteAim == 1) m_dwKeys |= 0x10000;
		else if(m_icSync.byteAim == 2) m_dwKeys |= 0x20000;
		else if(m_icSync.byteAim == 3) m_dwKeys |= 0x40000;

		CheckKeyUpdatesForScript();
		SetState(PLAYER_STATE_DRIVER);

		if(m_iRecordingType == RECORDING_TYPE_DRIVER && m_pRecordingFile)
		{
			int iTime = pNetGame->GetTime() - m_iRecordingStartTick;
			fwrite(&iTime,1,sizeof(int),m_pRecordingFile);
			fwrite(&m_icSync,1,sizeof(INCAR_SYNC_DATA),m_pRecordingFile);
		}
	}
	else
	{
		m_iUpdateFromNetwork = UPDATE_TYPE_NONE;
	}
}

//----------------------------------------------------

// 0x483aa0
void CPlayer::StreamVehicleIn(VEHICLEID VehicleID, bool bCheckDistance)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(m_bStreamingBlocked) return;
	if(m_bVehicleStreamedIn[VehicleID]) return;
	if(m_iStreamedVehicles > MAX_STREAMED_VEHICLES) return;

	CVehicle *pVehicle = pVehiclePool->GetAt(VehicleID);
	if(bCheckDistance)
	{
		float fMaxDistance = fStreamDistance * fStreamDistance;
		if(pVehicle->GetDistanceSquared(m_vecPos.X,m_vecPos.Y) <= fMaxDistance)
		{
			pVehiclePool->SpawnForPlayer(VehicleID,m_PlayerID);
			m_bVehicleStreamedIn[VehicleID]++;
			m_iStreamedVehicles++;
	
			CGameMode *pGameMode = pNetGame->GetGameMode();
			CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
			if(pFilterScripts) pFilterScripts->OnVehicleStreamIn(VehicleID,m_PlayerID);
			if(pGameMode) pGameMode->OnVehicleStreamIn(VehicleID,m_PlayerID);
			}
	}
	else
	{
		pVehiclePool->SpawnForPlayer(VehicleID,m_PlayerID);
		m_bVehicleStreamedIn[VehicleID]++;
		m_iStreamedVehicles++;

		CGameMode *pGameMode = pNetGame->GetGameMode();
		CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
		if(pFilterScripts) pFilterScripts->OnVehicleStreamIn(VehicleID,m_PlayerID);
		if(pGameMode) pGameMode->OnVehicleStreamIn(VehicleID,m_PlayerID);
	}
}

//----------------------------------------------------

// 0x487550
void CPlayer::StorePassengerFullSyncData(PASSENGER_SYNC_DATA *ppsSync)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	m_VehicleID = ppsSync->VehicleID;
	if(!pVehiclePool) return;
	if(!pVehiclePool->GetSlotState(m_VehicleID)) return;

	memcpy(&m_psSync,ppsSync,sizeof(PASSENGER_SYNC_DATA));

	CVehicle *pVehicle = pVehiclePool->GetAt(m_VehicleID);
	if(pVehicle)
	{
		UpdatePosition(pVehicle->m_vecPos.X,pVehicle->m_vecPos.Y,pVehicle->m_vecPos.Z,false);
		pVehicle->ResetWindows();
	}

	m_fHealth = (float)m_psSync.bytePlayerHealth;
	m_fArmour = (float)m_psSync.bytePlayerArmour;
	SetCurrentWeapon(m_psSync.byteCurrentWeapon);

	m_iUpdateFromNetwork = UPDATE_TYPE_PASSENGER;
	m_byteSeatID = ppsSync->byteSeatFlags;

	m_lrAnalog = m_psSync.lrAnalog;
	m_udAnalog = m_psSync.udAnalog;
	m_dwKeys = m_psSync.wKeys;

	if(m_psSync.byteAim == 1) m_dwKeys |= 0x10000;
	else if(m_psSync.byteAim == 2) m_dwKeys |= 0x20000;
	else if(m_psSync.byteAim == 3) m_dwKeys |= 0x40000;

	CheckKeyUpdatesForScript();
	SetState(PLAYER_STATE_PASSENGER);
}

//----------------------------------------------------

// 0x4876a0
void CPlayer::StoreSpectatorFullSyncData(SPECTATOR_SYNC_DATA *pspSync)
{
	m_VehicleID = 0;

	memcpy(&m_spSync,pspSync,sizeof(SPECTATOR_SYNC_DATA));
	UpdatePosition(m_spSync.vecPos.X,m_spSync.vecPos.Y,m_spSync.vecPos.Z,false);

	m_lrAnalog = m_spSync.lrAnalog;
	m_udAnalog = m_spSync.udAnalog;
	m_dwKeys = m_spSync.wKeys;
	CheckKeyUpdatesForScript();
	SetState(PLAYER_STATE_SPECTATING);
}

//----------------------------------------------------

// 0x487730
void CPlayer::Spawn()
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(m_bHasSpawnInfo) {

		pPlayerPool->StreamPlayerOutForAll(m_PlayerID);

		for(int i = 0; i < MAX_PLAYER_ATTACHED_OBJECTS; i++)
		{
			if(m_bAttachedObjectSlotState[i]) RemoveAttachedObject(i);
		}

		// Reset all their sync attributes.
		m_ofSync.vecPos.X = m_SpawnInfo.vecPos.X;
		m_ofSync.vecPos.Y = m_SpawnInfo.vecPos.Y;
		m_ofSync.vecPos.Z = m_SpawnInfo.vecPos.Z;
		m_vecPos.X = m_SpawnInfo.vecPos.X;
		m_vecPos.Y = m_SpawnInfo.vecPos.Y;
		m_vecPos.Z = m_SpawnInfo.vecPos.Z;
		m_VehicleID=0;
		m_iControllable = 1;

		SetCurrentWeapon(0);
		SetState(PLAYER_STATE_SPAWNED);
	}
}

//----------------------------------------------------

// 0x4877e0
void CPlayer::SpawnForPlayer(PLAYERID ForPlayerID)
{
	RakNet::BitStream bsPlayerSpawn;

	bsPlayerSpawn.Write(m_PlayerID);
	bsPlayerSpawn.Write(m_SpawnInfo.byteTeam);
	bsPlayerSpawn.Write(m_SpawnInfo.iSkin);
	bsPlayerSpawn.Write(m_SpawnInfo.iCustomModel);
	bsPlayerSpawn.Write(m_vecPos.X);
	bsPlayerSpawn.Write(m_vecPos.Y);
	bsPlayerSpawn.Write(m_vecPos.Z);
	bsPlayerSpawn.Write(m_fRotation);
	bsPlayerSpawn.Write(m_dwColor);
	bsPlayerSpawn.Write(m_byteFightingStyle);
	bsPlayerSpawn.Write((PCHAR)&m_wSkillLevel[0],sizeof(m_wSkillLevel));
	pNetGame->SendRPC(RPC_ScrWorldPlayerAdd,&bsPlayerSpawn,ForPlayerID,2);

	for(int i = 0; i < MAX_PLAYER_ATTACHED_OBJECTS; i++)
	{
		if(m_bAttachedObjectSlotState[i]) SendAttachedObject(ForPlayerID,i);
	}
}

//----------------------------------------------------

// 0x483b80
void CPlayer::StreamPlayerIn(PLAYERID PlayerID)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(m_bStreamingBlocked) return;
	if(!pPlayerPool) return;
	if(m_bPlayerStreamedIn[PlayerID]) return;
	if(m_iStreamedPlayers > MAX_STREAMED_PLAYERS) return;

	pPlayerPool->SpawnForPlayer(PlayerID,m_PlayerID);
	m_bPlayerStreamedIn[PlayerID]++;
	m_iStreamedPlayers++;

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
	if(pFilterScripts) pFilterScripts->OnPlayerStreamIn(PlayerID,m_PlayerID);
	if(pGameMode) pGameMode->OnPlayerStreamIn(PlayerID,m_PlayerID);
}

//----------------------------------------------------

// 0x483c10
void CPlayer::StreamPlayerOut(PLAYERID PlayerID)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return;
	if(!m_bPlayerStreamedIn[PlayerID]) return;

	pPlayerPool->DestroyForPlayer(PlayerID,m_PlayerID);
	m_bPlayerStreamedIn[PlayerID] = 0;
	m_iStreamedPlayers--;

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
	if(pFilterScripts) pFilterScripts->OnPlayerStreamOut(PlayerID,m_PlayerID);
	if(pGameMode) pGameMode->OnPlayerStreamOut(PlayerID,m_PlayerID);
}

//----------------------------------------------------

// 0x483c90
void CPlayer::StreamLabelIn(WORD wLabelID)
{
	CLabelPool *pLabelPool = pNetGame->GetLabelPool();
	if(!pLabelPool) return;

	pLabelPool->ShowForPlayer(wLabelID,m_PlayerID);
	m_bLabelStreamedIn[wLabelID]++;
	m_iStreamedLabels++;
}

//----------------------------------------------------

// 0x483ce0
void CPlayer::StreamLabelOut(WORD wLabelID)
{
	CLabelPool *pLabelPool = pNetGame->GetLabelPool();
	if(!pLabelPool) return;

	pLabelPool->HideForPlayer(wLabelID,m_PlayerID);
	m_bLabelStreamedIn[wLabelID] = 0;
	m_iStreamedLabels--;
}

//----------------------------------------------------

// 0x483d20
void CPlayer::StreamPickupIn(int iPickup)
{
	CPickupPool *pPickupPool = pNetGame->GetPickupPool();
	if(!pPickupPool) return;

	pPickupPool->ShowForPlayer(iPickup,m_PlayerID);
	m_bPickupStreamedIn[iPickup]++;
	m_iStreamedPickups++;
}

//----------------------------------------------------

// 0x483d60
void CPlayer::StreamPickupOut(int iPickup)
{
	CPickupPool *pPickupPool = pNetGame->GetPickupPool();
	if(!pPickupPool) return;

	pPickupPool->HideForPlayer(iPickup,m_PlayerID);
	m_bPickupStreamedIn[iPickup] = 0;
	m_iStreamedPickups--;
}

//----------------------------------------------------

// 0x483da0
void CPlayer::StreamAllPickupsOut()
{
	int iLast = pNetGame->GetPickupPool()->GetLastPickupID();
	for(int i = 0; i <= iLast; i++)
	{
		if(IsPickupStreamedIn(i)) StreamPickupOut(i);
	}
}

//----------------------------------------------------

// 0x483df0
void CPlayer::StreamActorIn(WORD wActorID)
{
	CActorPool *pActorPool = pNetGame->GetActorPool();
	if(m_bStreamingBlocked) return;
	if(!pActorPool) return;
	if(m_iStreamedActors > MAX_STREAMED_ACTORS) return;

	pActorPool->SpawnForPlayer(wActorID,m_PlayerID);
	m_bActorStreamedIn[wActorID]++;
	m_iStreamedActors++;

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
	if(pFilterScripts) pFilterScripts->OnActorStreamIn(wActorID,m_PlayerID);
	if(pGameMode) pGameMode->OnActorStreamIn(wActorID,m_PlayerID);
}

//----------------------------------------------------

// 0x483e70
void CPlayer::StreamActorOut(WORD wActorID)
{
	CActorPool *pActorPool = pNetGame->GetActorPool();
	if(!pActorPool) return;

	pActorPool->DestroyForPlayer(wActorID,m_PlayerID);
	m_bActorStreamedIn[wActorID] = 0;
	m_iStreamedActors--;

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
	if(pFilterScripts) pFilterScripts->OnActorStreamOut(wActorID,m_PlayerID);
	if(pGameMode) pGameMode->OnActorStreamOut(wActorID,m_PlayerID);
}

//----------------------------------------------------

// 0x483ee0
void CPlayer::SetExpectedPosition(float x, float y, float z)
{
	m_bPositionSet = TRUE;
	m_iPositionSetTick = pNetGame->GetTime();
	m_vecPositionSet.X = x;
	m_vecPositionSet.Y = y;
	m_vecPositionSet.Z = z;
}

//----------------------------------------------------

// 0x485670
void CPlayer::EnterVehicle(VEHICLEID VehicleID, BYTE bytePassenger)
{
	// Just send the notification to all the clients.
	RakNet::BitStream bsVehicle;

	pNetGame->GetFilterScripts()->OnPlayerEnterVehicle((cell)m_PlayerID, (cell)VehicleID, (cell)bytePassenger);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	if(pGameMode) pGameMode->OnPlayerEnterVehicle((cell)m_PlayerID, (cell)VehicleID, (cell)bytePassenger);

	bsVehicle.Write(m_PlayerID);
	bsVehicle.Write(VehicleID);
	bsVehicle.Write(bytePassenger);

	pNetGame->BroadcastPlayerRPC(RPC_EnterVehicle,&bsVehicle,m_PlayerID,2);
}

//----------------------------------------------------

// 0x485790
void CPlayer::ExitVehicle(VEHICLEID VehicleID)
{
	// Just send the notification to all the clients.
	RakNet::BitStream bsVehicle;

	pNetGame->GetFilterScripts()->OnPlayerExitVehicle((cell)m_PlayerID, (cell)VehicleID);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	if(pGameMode) pGameMode->OnPlayerExitVehicle((cell)m_PlayerID, (cell)VehicleID);

	bsVehicle.Write(m_PlayerID);
	bsVehicle.Write(VehicleID);

	pNetGame->BroadcastPlayerRPC(RPC_ExitVehicle,&bsVehicle,m_PlayerID,2);
}

//----------------------------------------------------

// 0x485890
void CPlayer::SetPlayerColor(DWORD dwColor)
{
	RakNet::BitStream bsColor;
	
	m_dwColor = dwColor;

	bsColor.Write(m_PlayerID);
	bsColor.Write(dwColor);

	pNetGame->BroadcastRPC(RPC_ScrSetPlayerColor,&bsColor,INVALID_PLAYER_ID,2);
}

//----------------------------------------------------

// 0x4879b0
void CPlayer::SetCheckpoint(float fX, float fY, float fZ, float fSize)
{
	m_vecCheckpoint.X = fX;
	m_vecCheckpoint.Y = fY;
	m_vecCheckpoint.Z = fZ;
	m_fCheckpointSize = fSize;
	ToggleCheckpoint(TRUE);
}

//----------------------------------------------------

// 0x483f20
BOOL CPlayer::StartRecording(int iType, char *szName)
{
	char szFileName[512] = {0};
	char szClean[256];
	int iVersion;

	if(m_pRecordingFile) fclose(m_pRecordingFile);
	if(!szName || !strlen(szName)) return FALSE;

	memset(szClean,0,sizeof(szClean));
	int x = 0;
	while(*szName && x != 255)
	{
		if(*szName != '.' && *szName != '/' && *szName != '\\')
		{
			szClean[x] = *szName;
			x++;
		}
		szName++;
	}

	sprintf(szFileName,"scriptfiles/%s.rec",szClean);
	m_pRecordingFile = fopen(szFileName,"wb");
	if(!m_pRecordingFile) return FALSE;

	iVersion = 1000;
	fwrite(&iVersion,1,sizeof(int),m_pRecordingFile);
	fwrite(&iType,1,sizeof(int),m_pRecordingFile);
	m_iRecordingType = iType;
	m_iRecordingStartTick = pNetGame->GetTime();
	return TRUE;
}

//----------------------------------------------------

// 0x484050
void CPlayer::StopRecording()
{
	if(m_pRecordingFile)
	{
		fclose(m_pRecordingFile);
		m_pRecordingFile = NULL;
	}
	m_iRecordingType = 0;
}

//----------------------------------------------------

// 0x4879f0
void CPlayer::SetRaceCheckpoint(int iType, float fX, float fY, float fZ, float fNX, float fNY, float fNZ, float fSize)
{
	m_vecRaceCheckpoint.X = fX;
	m_vecRaceCheckpoint.Y = fY;
	m_vecRaceCheckpoint.Z = fZ;
	m_vecRaceNextCheckpoint.X = fNX;
	m_vecRaceNextCheckpoint.Y = fNY;
	m_vecRaceNextCheckpoint.Z = fNZ;
	m_fRaceCheckpointSize = fSize;
	m_byteRaceCheckpointType = iType;
	ToggleRaceCheckpoint(TRUE);
}

//----------------------------------------------------

void CPlayer::SetWeaponSlot(BYTE byteSlot, DWORD dwWeapon, DWORD dwAmmo)
{
	if (byteSlot < 13)
	{
		//m_WeaponSlots[byteSlot]->dwType = dwWeapon;
		//m_WeaponSlots[byteSlot]->dwAmmo = dwAmmo;
		m_byteSlotWeapon[byteSlot] = dwWeapon;
		m_dwSlotAmmo[byteSlot] = dwAmmo;
	}
}

//----------------------------------------------------

// 0x485950
void CPlayer::ToggleCheckpoint(BOOL bEnabled)
{
	m_bCheckpointEnabled = bEnabled;
	m_bInCheckpoint = FALSE;

	RakNet::BitStream bsParams;

	if (bEnabled)
	{
		bsParams.Write(m_vecCheckpoint.X);
		bsParams.Write(m_vecCheckpoint.Y);
		bsParams.Write(m_vecCheckpoint.Z);
		bsParams.Write(m_fCheckpointSize);
		pNetGame->SendRPC(RPC_ScrSetCheckpoint, &bsParams, m_PlayerID, 2);
	} else {
		pNetGame->SendRPC(RPC_ScrDisableCheckpoint, &bsParams, m_PlayerID, 2);
	}
}

//----------------------------------------------------

// 0x485a80
void CPlayer::ToggleRaceCheckpoint(BOOL bEnabled)
{
	m_bRaceCheckpointEnabled = bEnabled;
	m_bInRaceCheckpoint = FALSE;

	RakNet::BitStream bsParams;

	if (bEnabled)
	{
		bsParams.Write(m_byteRaceCheckpointType);
		bsParams.Write(m_vecRaceCheckpoint.X);
		bsParams.Write(m_vecRaceCheckpoint.Y);
		bsParams.Write(m_vecRaceCheckpoint.Z);
		bsParams.Write(m_vecRaceNextCheckpoint.X);
		bsParams.Write(m_vecRaceNextCheckpoint.Y);
		bsParams.Write(m_vecRaceNextCheckpoint.Z);
		bsParams.Write(m_fRaceCheckpointSize);
		pNetGame->SendRPC(RPC_ScrSetRaceCheckpoint, &bsParams, m_PlayerID, 2);
	} else {
		pNetGame->SendRPC(RPC_ScrDisableRaceCheckpoint, &bsParams, m_PlayerID, 2);
	}
}

//----------------------------------------------------

// 0x485c20
void CPlayer::SetTime(BYTE byteHour, BYTE byteMinute)
{
	
	RakNet::BitStream bsPlayerTime;

	bsPlayerTime.Write(byteHour);
	bsPlayerTime.Write(byteMinute);

	pNetGame->SendRPC(RPC_ScrSetPlayerTime,&bsPlayerTime,m_PlayerID,2);

	m_fGameTime = (float)((byteHour * 60) + byteMinute); // Save server representation

}

//----------------------------------------------------

// 0x485d00
void CPlayer::SetClock(BYTE byteClock)
{
	m_byteTime = byteClock;

	RakNet::BitStream bsPlayerClock;

	bsPlayerClock.Write(byteClock);

	pNetGame->SendRPC(RPC_ScrToggleClock,&bsPlayerClock,m_PlayerID,2);
	
}

//----------------------------------------------------

// 0x484080
void CPlayer::CheckKeyUpdatesForScript()
{
	if(m_dwLastKeys != m_dwKeys) {
		if(pNetGame->GetGameMode()) {
			pNetGame->GetGameMode()->OnPlayerKeyStateChange(m_PlayerID,m_dwKeys,m_dwLastKeys);
		}
		if(pNetGame->GetFilterScripts()) {
			pNetGame->GetFilterScripts()->OnPlayerKeyStateChange(m_PlayerID,m_dwKeys,m_dwLastKeys);
		}
		m_dwLastKeys = m_dwKeys;
	}
}

//----------------------------------------------------

// 0x4840f0
float CPlayer::GetDistance(float x, float y, float z)
{
	float	fSX,fSY,fSZ;
	fSX = m_vecPos.X - x;
	fSY = m_vecPos.Y - y;
	fSZ = m_vecPos.Z - z;
	return (float)sqrt(fSX * fSX + fSY * fSY + fSZ * fSZ);
}

//----------------------------------------------------

// 0x484130
float CPlayer::GetDistanceSquared3D(float x, float y, float z)
{
	float	fSX,fSY,fSZ;
	fSX = (m_vecPos.X - x) * (m_vecPos.X - x);
	fSY = (m_vecPos.Y - y) * (m_vecPos.Y - y);
	fSZ = (m_vecPos.Z - z) * (m_vecPos.Z - z);
	return (float)(fSX + fSY + fSZ);
}

//----------------------------------------------------

// 0x484170
float CPlayer::GetDistanceSquared(float x, float y)
{
	float	fSX,fSY;
	fSX = (m_vecPos.X - x) * (m_vecPos.X - x);
	fSY = (m_vecPos.Y - y) * (m_vecPos.Y - y);
	return (float)(fSX + fSY);
}

//----------------------------------------------------

// 0x4841a0
int CPlayer::GetWeaponSlot(BYTE byteWeaponID)
{
	switch (byteWeaponID)
	{
		case 0:
		case 1:
			return 0;
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
		case 9:
			return 1;
		case 22:
		case 23:
		case 24:
			return 2;
		case 25:
		case 26:
		case 27:
			return 3;
		case 28:
		case 29:
		case 32:
			return 4;
		case 30:
		case 31:
			return 5;
		case 33:
		case 34:
			return 6;
		case 35:
		case 36:
		case 37:
		case 38:
			return 7;
		case 16:
		case 17:
		case 18:
		case 39:
			return 8;
		case 41:
		case 42:
		case 43:
			return 9;
		case 10:
		case 11:
		case 12:
		case 13:
		case 14:
		case 15:
			return 10;
		case 44:
		case 45:
		case 46:
			return 11;
		case 40:
			return 12;
	}
	return -1;
}

//----------------------------------------------------

// 0x484290
void CPlayer::SetCurrentWeapon(BYTE byteWeaponID)
{
	int iSlot = GetWeaponSlot(byteWeaponID);
	if(iSlot == -1)
	{
		m_ofSync.byteCurrentWeapon = 0;
		return;
	}
	m_byteSlotWeapon[iSlot] = byteWeaponID;
	m_byteCurrentWeapon = byteWeaponID;
}

//----------------------------------------------------

// 0x485db0
void CPlayer::ProcessBulletSync(BULLET_SYNC_DATA *pbtSync)
{
	m_iLastShotTick = pNetGame->GetTime();
	m_byteLastShotWeapon = m_byteCurrentWeapon;

	if(CheckBulletSyncData(pbtSync))
	{
		RakNet::BitStream bsBullet;
		bsBullet.Write((BYTE)ID_BULLET_SYNC);
		bsBullet.Write(m_PlayerID);
		bsBullet.Write((PCHAR)pbtSync,sizeof(BULLET_SYNC_DATA));
		pNetGame->BroadcastData(&bsBullet,m_PlayerID,FALSE);
	}
}

//----------------------------------------------------

// 0x485eb0
void CPlayer::EnterExitModShop(VEHICLEID VehicleID, int iEnterExit, int iInterior)
{
	if(iEnterExit) m_bInModShop = TRUE;
	else m_bInModShop = FALSE;

	RakNet::BitStream bsData;
	DWORD dwVehicleID = VehicleID;
	bsData.Write(m_PlayerID);
	bsData.Write((int)EVENT_TYPE_MODSHOP);
	bsData.Write(dwVehicleID);
	bsData.Write(iEnterExit);
	bsData.Write(iInterior);

	CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
	CGameMode *pGameMode = pNetGame->GetGameMode();
	if(pFilterScripts && pGameMode)
	{
		pFilterScripts->OnEnterExitModShop(m_PlayerID,iEnterExit,iInterior);
		pGameMode->OnEnterExitModShop(m_PlayerID,iEnterExit,iInterior);
	}

	pNetGame->BroadcastPlayerRPC(RPC_ScmEvent,&bsData,m_PlayerID,2);
}

//----------------------------------------------------

// 0x4842c0
bool CPlayer::CheckBulletSyncData(BULLET_SYNC_DATA *pbtSync)
{
	if(pbtSync->byteWeaponID < WEAPON_COLT45) return false;
	if(pbtSync->byteWeaponID > WEAPON_SNIPER && pbtSync->byteWeaponID != WEAPON_MINIGUN) return false;

	if(pbtSync->byteHitType == BULLET_HIT_TYPE_PLAYER)
	{
		if(pbtSync->wHitID == m_PlayerID)
		{
			logprintf("[warning] Invalid shot data for player(%u). Player shoots self.",m_PlayerID);
			return false;
		}
		if(pNetGame && pNetGame->GetPlayerPool())
		{
			if(!pNetGame->GetPlayerPool()->GetSlotState(pbtSync->wHitID)) return false;
			if(!IsPlayerStreamedIn(pbtSync->wHitID)) return false;
		}
	}

	if(pbtSync->byteHitType == BULLET_HIT_TYPE_VEHICLE)
	{
		if(pNetGame && pNetGame->GetVehiclePool())
		{
			if(!pNetGame->GetVehiclePool()->GetSlotState(pbtSync->wHitID)) return false;
			if(!IsVehicleStreamedIn(pbtSync->wHitID)) return false;
		}
	}

	if(pbtSync->byteHitType == BULLET_HIT_TYPE_NONE)
	{
		if(pbtSync->vecHitOffset.X > 20000.0f || pbtSync->vecHitOffset.X < -20000.0f ||
			pbtSync->vecHitOffset.Y > 20000.0f || pbtSync->vecHitOffset.Y < -20000.0f ||
			pbtSync->vecHitOffset.Z > 20000.0f || pbtSync->vecHitOffset.Z < -20000.0f)
		{
			logprintf("[warning] Invalid shot data for player(%u). Shot out of bounds.",m_PlayerID);
			return false;
		}
	}
	else
	{
		if(pbtSync->vecHitOffset.X > 1000.0f || pbtSync->vecHitOffset.X < -1000.0f ||
			pbtSync->vecHitOffset.Y > 1000.0f || pbtSync->vecHitOffset.Y < -1000.0f ||
			pbtSync->vecHitOffset.Z > 1000.0f || pbtSync->vecHitOffset.Z < -1000.0f)
		{
			logprintf("[warning] Invalid shot data for player(%u). Offset out of bounds.",m_PlayerID);
			return false;
		}
	}
	return true;
}

//----------------------------------------------------

// 0x486010
void CPlayer::SetSkillLevel(int iSkill, WORD wLevel)
{
	RakNet::BitStream bsSkill;

	if(iSkill >= NUM_WEAPON_SKILLS) return;

	m_wSkillLevel[iSkill] = wLevel;
	bsSkill.Write(m_PlayerID);
	bsSkill.Write(iSkill);
	bsSkill.Write(wLevel);
	pNetGame->SendRPC(RPC_ScrSetPlayerSkillLevel,&bsSkill,m_PlayerID,2);
	if(IsActive()) pNetGame->BroadcastPlayerRPC(RPC_ScrSetPlayerSkillLevel,&bsSkill,m_PlayerID,2);
}

//----------------------------------------------------

// 0x484490
BOOL CPlayer::IsAttachedObjectSlotUsed(int iSlot)
{
	if(iSlot < 0 || iSlot >= MAX_PLAYER_ATTACHED_OBJECTS) return FALSE;
	return m_bAttachedObjectSlotState[iSlot];
}

//----------------------------------------------------

// 0x486130
void CPlayer::SetAttachedObject(int iSlot, ATTACHED_OBJECT *pObject)
{
	if(iSlot < 0 || iSlot >= MAX_PLAYER_ATTACHED_OBJECTS) return;

	memcpy(&m_AttachedObjects[iSlot],pObject,sizeof(ATTACHED_OBJECT));
	m_bAttachedObjectSlotState[iSlot] = TRUE;

	RakNet::BitStream bsObject;
	bsObject.Write(m_PlayerID);
	bsObject.Write(iSlot);
	bsObject.Write(true);
	bsObject.Write((PCHAR)pObject,sizeof(ATTACHED_OBJECT));
	pNetGame->BroadcastPlayerRPC(RPC_ScrSetPlayerAttachedObject,&bsObject,m_PlayerID,2);
	pNetGame->SendRPC(RPC_ScrSetPlayerAttachedObject,&bsObject,m_PlayerID,2);
}

//----------------------------------------------------

// 0x486270
void CPlayer::RemoveAttachedObject(int iSlot)
{
	if(iSlot < 0 || iSlot >= MAX_PLAYER_ATTACHED_OBJECTS) return;

	memset(&m_AttachedObjects[iSlot],0,sizeof(ATTACHED_OBJECT));
	m_bAttachedObjectSlotState[iSlot] = FALSE;

	RakNet::BitStream bsObject;
	bsObject.Write(m_PlayerID);
	bsObject.Write(iSlot);
	bsObject.Write(false);
	pNetGame->BroadcastPlayerRPC(RPC_ScrSetPlayerAttachedObject,&bsObject,m_PlayerID,2);
	pNetGame->SendRPC(RPC_ScrSetPlayerAttachedObject,&bsObject,m_PlayerID,2);
}

//----------------------------------------------------

// 0x486390
void CPlayer::SendAttachedObject(PLAYERID ForPlayerID, int iSlot)
{
	if(!m_bAttachedObjectSlotState[iSlot]) return;

	RakNet::BitStream bsObject;
	bsObject.Write(m_PlayerID);
	bsObject.Write(iSlot);
	bsObject.Write(true);
	bsObject.Write((PCHAR)&m_AttachedObjects[iSlot],sizeof(ATTACHED_OBJECT));
	pNetGame->SendRPC(RPC_ScrSetPlayerAttachedObject,&bsObject,ForPlayerID,2);
}

//----------------------------------------------------

// 0x486480
void CPlayer::SendClientCheck(BYTE byteType, int iMemAddr, WORD wMemOffset, WORD wByteCount)
{
	RakNet::BitStream bsCheck;
	bsCheck.Write(byteType);
	bsCheck.Write(iMemAddr);
	bsCheck.Write(wMemOffset);
	bsCheck.Write(wByteCount);
	pNetGame->SendRPC(RPC_ClientCheck,&bsCheck,m_PlayerID,2);
}

//----------------------------------------------------
// EOF
