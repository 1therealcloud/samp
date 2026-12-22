//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: localplayer.cpp,v 1.78 2006/05/21 11:20:49 kyeman Exp $
//
//----------------------------------------------------------

#include "../main.h"
#include "../game/util.h"
#include "../game/keystuff.h"

extern CGame		 *pGame;
extern CChatWindow   *pChatWindow;
extern CCmdWindow	 *pCmdWindow;

using namespace RakNet;
extern CNetGame* pNetGame;

// SEND RATE TICKS
#define NETMODE_IDLE_ONFOOT_SENDRATE	50
#define NETMODE_NORMAL_ONFOOT_SENDRATE	30
#define NETMODE_IDLE_INCAR_SENDRATE		100
#define NETMODE_NORMAL_INCAR_SENDRATE	50

#define LANMODE_IDLE_ONFOOT_SENDRATE	20
#define LANMODE_NORMAL_ONFOOT_SENDRATE	15
#define LANMODE_IDLE_INCAR_SENDRATE		30
#define LANMODE_NORMAL_INCAR_SENDRATE	15

#define STATS_UPDATE_TICKS 1000 // 1 second

BOOL bFirstSpawn = TRUE;

extern int iTimesDataModified;

//----------------------------------------------------------

CLocalPlayer::CLocalPlayer()
{
	m_bHasSpawnInfo = FALSE;
	m_pPlayerPed = pGame->FindPlayerPed();
	m_bIsActive = FALSE;
	m_bIsWasted = FALSE;
	m_ulThisSyncFrame = 0;
	m_ulLastSyncFrame = 0;
	m_wLastKeys = 0;
	m_dwLastSendTick = GetTickCount();
	m_dwLastStatsUpdateTick = m_dwLastSendTick;
	m_bWantsAnotherClass = FALSE;
	m_bWaitingForSpawnRequestReply = FALSE;
	m_iSelectedClass = 0;
	m_dwLastSpawnSelectionTick = GetTickCount();
	m_iCurSpawnAnimIndex = 0;
}

//----------------------------------------------------------

BOOL CLocalPlayer::Process()
{
	DWORD dwThisTick;

	if(m_bIsActive && (NULL != m_pPlayerPed))
	{
		// ACTIVE LOCAL PLAYER

		if(iTimesDataModified) {
			pChatWindow->AddDebugMessage("%c%c%c%c%c",'E','r','r','o','r');
			pNetGame->GetRakClient()->Disconnect(500);
			pNetGame->SetGameState(GAMESTATE_DISCONNECTED);
		}

		// HANDLE I'M A DEAD LOCAL PLAYER PED
		if(m_pPlayerPed->GetActionTrigger() == ACTION_DEATH) {
			// DEAD
			SendWastedNotification();
			m_bIsActive = FALSE;
			m_bIsWasted = TRUE;
			return TRUE;
		}

		dwThisTick = GetTickCount();

		// SERVER CHECKPOINTS UPDATE
		pGame->UpdateCheckpoints();

		// STATS UPDATES
		if((dwThisTick - m_dwLastStatsUpdateTick) > STATS_UPDATE_TICKS) {
			SendStatsUpdate();
			m_dwLastStatsUpdateTick = dwThisTick;
		}

		// NO WEAPONS INSIDE INTERIORS
		if(pGame->GetActiveInterior() && m_pPlayerPed->GetCurrentWeapon()) {
			m_pPlayerPed->SetArmedWeapon(0);
		}

		// PLAYER DATA UPDATES
		// DRIVER CONDITIONS
		if(m_pPlayerPed->IsInVehicle() && !m_pPlayerPed->IsAPassenger())
		{
			ProcessInCarWorldBounds();

			if((dwThisTick - m_dwLastSendTick) > (UINT)GetOptimumInCarSendRate()) {
				m_dwLastSendTick = GetTickCount();
				SendInCarFullSyncData(); // INCAR - DRIVER
			}
			m_bPassengerDriveByMode = FALSE;
		}
		// ONFOOT CONDITIONS
		else if(m_pPlayerPed->GetActionTrigger() == ACTION_NORMAL)
		{
			HandlePassengerEntry();
			ProcessOnFootWorldBounds();

			if((dwThisTick - m_dwLastSendTick) > (UINT)GetOptimumOnFootSendRate()) {
				m_dwLastSendTick = GetTickCount();
				SendOnFootFullSyncData(); // ONFOOT
			}
			m_bPassengerDriveByMode = FALSE;
		}
		// PASSENGER CONDITIONS
		else if(m_pPlayerPed->IsInVehicle() && m_pPlayerPed->IsAPassenger())
		{
			GTA_CONTROLSET * Controls = GameGetInternalKeys();
			int iWeapon = m_pPlayerPed->GetCurrentWeapon();

			// FOR ENTERING PASSENGER DRIVEBY MODE
			if(!m_bPassengerDriveByMode && Controls->wKeys1[18]) {
				// NOT IN DRIVEBY MODE AND HORN HELD 
				if(iWeapon == WEAPON_UZI || iWeapon == WEAPON_MP5 || iWeapon == WEAPON_TEC9) {
					if(m_pPlayerPed->StartPassengerDriveByMode()) {
						m_bPassengerDriveByMode = TRUE;
					}
				}
			}

			if((dwThisTick - m_dwLastSendTick) > (UINT)GetOptimumInCarSendRate()) {
				m_dwLastSendTick = GetTickCount();
				SendPassengerFullSyncData(); // INCAR - PASSENGER
			}
		}

		m_ulThisSyncFrame++;
	}

	// HANDLE THE 'WANTS ANOTHER CLASS BUTTON'
	if(!m_bWantsAnotherClass && GetAsyncKeyState(VK_F4))
	{
		m_bWantsAnotherClass = TRUE;
		pChatWindow->AddInfoMessage("Returning to class selection after next death");
	}

	// HANDLE NEEDS TO RESPAWN
	if(m_bIsWasted && (m_pPlayerPed->GetActionTrigger() != ACTION_WASTED) &&
		(m_pPlayerPed->GetActionTrigger() != ACTION_DEATH) )
	{
		m_bIsWasted = FALSE;

		if( IsClearedToSpawn() && 
			!m_bWantsAnotherClass &&
			pNetGame->GetGameState() == GAMESTATE_CONNECTED ) {
			Spawn();
		} else {
			HandleClassSelection();
			m_bWantsAnotherClass = FALSE;
		}

		return TRUE;
	}

	// HAND CONTROL OVER TO THE GAMELOGIC
	if((m_pPlayerPed->GetActionTrigger() != ACTION_WASTED) &&
		(m_pPlayerPed->GetActionTrigger() != ACTION_DEATH) &&
		pNetGame->GetGameState() == GAMESTATE_CONNECTED &&
		!m_bIsActive) {
	
		ProcessClassSelection();
	}

	return TRUE;
}

//----------------------------------------------------------

void CLocalPlayer::HandlePassengerEntry()
{
	GTA_CONTROLSET *pControls = GameGetInternalKeys();
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();

	if(pControls->wKeys1[8] && !pControls->wKeys2[8]) { // RECRUIT KEY JUST DOWN.

		int iClosestVehicleID = pVehiclePool->FindNearestToLocalPlayerPed();

		if(iClosestVehicleID != -1) {
			CVehicle *pVehicle = pVehiclePool->GetAt(iClosestVehicleID);
			if(pVehicle->GetDistanceFromLocalPlayerPed() < 3.5f) {
				// If armed with the para, set to fists
				if(m_pPlayerPed->GetCurrentWeapon() == WEAPON_PARACHUTE) {
					m_pPlayerPed->SetArmedWeapon(0);
				}
				// Enter locally
				m_pPlayerPed->EnterVehicle(pVehicle->m_dwGTAId,TRUE);
				// Send Net Notification
				SendEnterVehicleNotification(iClosestVehicleID,TRUE);
			}
		}
	}
}

//----------------------------------------------------------

void CLocalPlayer::SendOnFootFullSyncData()
{
	RakNet::BitStream bsPlayerSync;
	MATRIX4X4 matPlayer;
	VECTOR vecMoveSpeed;

	WORD lrAnalog,udAnalog;
	WORD wKeys = m_pPlayerPed->GetKeys(&lrAnalog,&udAnalog);

	ONFOOT_SYNC_DATA ofSync;

	m_pPlayerPed->GetMatrix(&matPlayer);
	m_pPlayerPed->GetMoveSpeedVector(&vecMoveSpeed);

	ofSync.lrAnalog = lrAnalog;
	ofSync.udAnalog = udAnalog;
	ofSync.wKeys = wKeys;
	ofSync.vecPos.X = matPlayer.pos.X;
	ofSync.vecPos.Y = matPlayer.pos.Y;
	ofSync.vecPos.Z = matPlayer.pos.Z;

	ofSync.fRotation = m_pPlayerPed->GetTargetRotation();
	ofSync.byteHealth = (BYTE)m_pPlayerPed->GetHealth();
	ofSync.byteArmour = (BYTE)m_pPlayerPed->GetArmour();
	ofSync.byteCurrentWeapon = m_pPlayerPed->GetCurrentWeapon();
	if(m_pPlayerPed->IsInJetpackMode()) ofSync.byteCurrentWeapon |= 0x80;

	ofSync.vecMoveSpeed.X = vecMoveSpeed.X;
	ofSync.vecMoveSpeed.Y = vecMoveSpeed.Y;
	ofSync.vecMoveSpeed.Z = vecMoveSpeed.Z;

	bsPlayerSync.Write((BYTE)ID_PLAYER_SYNC);
	bsPlayerSync.Write((PCHAR)&ofSync,sizeof(ONFOOT_SYNC_DATA));
	pNetGame->GetRakClient()->Send(&bsPlayerSync,HIGH_PRIORITY,UNRELIABLE,0);

	if(wKeys & 128) SendAimSyncData(); // targeting
}

//----------------------------------------------------------

void CLocalPlayer::SendAimSyncData()
{
	RakNet::BitStream bsAimSync;
	AIM_SYNC_DATA aimSync;
	VECTOR vecAimf1;
	VECTOR vecAimf2;
	CAMERA_AIM * caAim = m_pPlayerPed->GetCurrentAim();
	
	aimSync.byteCamMode = m_pPlayerPed->GetCameraMode();

	vecAimf1.X = caAim->f1x;
	vecAimf1.Y = caAim->f1y;
	vecAimf1.Z = caAim->f1z;
	vecAimf2.X = caAim->f2x;
	vecAimf2.Y = caAim->f2y;
	vecAimf2.Z = caAim->f2z;

	CompressNormalVector(&vecAimf1,&aimSync.cvecAimf1);
	CompressNormalVector(&vecAimf2,&aimSync.cvecAimf2);

	aimSync.vecAimPos.X = caAim->pos1x;
	aimSync.vecAimPos.Y = caAim->pos1y;
	aimSync.vecAimPos.Z = caAim->pos1z;

	aimSync.fAimZ = m_pPlayerPed->GetAimZ();

	bsAimSync.Write((BYTE)ID_AIM_SYNC);
	bsAimSync.Write((PCHAR)&aimSync,sizeof(AIM_SYNC_DATA));
	pNetGame->GetRakClient()->Send(&bsAimSync,HIGH_PRIORITY,UNRELIABLE,0);
}

//----------------------------------------------------------

void CLocalPlayer::SendInCarFullSyncData()
{
	RakNet::BitStream bsVehicleSync;
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();

	MATRIX4X4 matPlayer;
	VECTOR vecMoveSpeed;

	WORD lrAnalog,udAnalog;
	WORD wKeys = m_pPlayerPed->GetKeys(&lrAnalog,&udAnalog);
	CVehicle *pGameVehicle=NULL;
	
	INCAR_SYNC_DATA icSync;

	if(m_pPlayerPed)
	{
		icSync.byteVehicleID = pVehiclePool->FindIDFromGtaPtr(m_pPlayerPed->GetGtaVehicle());
		
		if(icSync.byteVehicleID == INVALID_VEHICLE_ID) return; // not valid

		icSync.lrAnalog = lrAnalog;
		icSync.udAnalog = udAnalog;
		icSync.wKeys = wKeys;

		// get the vehicle matrix
		pGameVehicle = pVehiclePool->GetAt(icSync.byteVehicleID);
		if(!pGameVehicle) return;

		pGameVehicle->GetMatrix(&matPlayer);

		CompressNormalVector(&matPlayer.right,&icSync.cvecRoll);
		CompressNormalVector(&matPlayer.up,&icSync.cvecDirection);

		icSync.vecPos.X = matPlayer.pos.X;
		icSync.vecPos.Y = matPlayer.pos.Y;
		icSync.vecPos.Z = matPlayer.pos.Z;
			
		pGameVehicle->GetMoveSpeedVector(&vecMoveSpeed);

		icSync.vecMoveSpeed.X = vecMoveSpeed.X;
		icSync.vecMoveSpeed.Y = vecMoveSpeed.Y;
		icSync.vecMoveSpeed.Z = vecMoveSpeed.Z;

		icSync.fCarHealth = pGameVehicle->GetHealth();
		icSync.bytePlayerHealth = (BYTE)m_pPlayerPed->GetHealth();

		// SPECIAL STUFF
		if(pGameVehicle->GetModelIndex() == HYDRA)
			icSync.dwHydraThrustAngle = pGameVehicle->GetHydraThrusters();

		// send
		bsVehicleSync.Write((BYTE)ID_VEHICLE_SYNC);
		bsVehicleSync.Write((PCHAR)&icSync,sizeof(INCAR_SYNC_DATA));
		pNetGame->GetRakClient()->Send(&bsVehicleSync,HIGH_PRIORITY,UNRELIABLE,0);
	}
}

//----------------------------------------------------------

void CLocalPlayer::SendPassengerFullSyncData()
{
	RakNet::BitStream bsPassengerSync;
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();

	WORD lrAnalog,udAnalog;
	WORD wKeys = m_pPlayerPed->GetKeys(&lrAnalog,&udAnalog);
	PASSENGER_SYNC_DATA psSync;
	MATRIX4X4 mat;

	psSync.byteVehicleID = pVehiclePool->FindIDFromGtaPtr(m_pPlayerPed->GetGtaVehicle());
	
	if(psSync.byteVehicleID == INVALID_VEHICLE_ID) return; // not valid

	psSync.wKeys = wKeys;
	psSync.bytePlayerHealth = (BYTE)m_pPlayerPed->GetHealth();

	psSync.byteSeatFlags = 0;
	psSync.byteSeatFlags = m_pPlayerPed->GetVehicleSeatID();
	if(m_bPassengerDriveByMode) psSync.byteSeatFlags |= 0x80;

	psSync.byteCurrentWeapon = m_pPlayerPed->GetCurrentWeapon();

	m_pPlayerPed->GetMatrix(&mat);
	psSync.vecPos.X = mat.pos.X;
	psSync.vecPos.Y = mat.pos.Y;
	psSync.vecPos.Z = mat.pos.Z;

	bsPassengerSync.Write((BYTE)ID_PASSENGER_SYNC);
	bsPassengerSync.Write((PCHAR)&psSync,sizeof(PASSENGER_SYNC_DATA));
	pNetGame->GetRakClient()->Send(&bsPassengerSync,HIGH_PRIORITY,UNRELIABLE,0);

	if(m_bPassengerDriveByMode) SendAimSyncData();
}

//----------------------------------------------------------

int CLocalPlayer::GetOptimumInCarSendRate()
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	CVehicle	 *pGameVehicle=NULL;
	VECTOR		 vecMoveSpeed;
	BYTE		 byteVehicleID=0;
	BYTE		 bytePlayerCount = pNetGame->GetPlayerPool()->GetCount();

	if(m_pPlayerPed) {

		byteVehicleID = pVehiclePool->FindIDFromGtaPtr(m_pPlayerPed->GetGtaVehicle());
		pGameVehicle = pVehiclePool->GetAt(byteVehicleID);

		if(pGameVehicle) {

			pGameVehicle->GetMoveSpeedVector(&vecMoveSpeed);

			if( (vecMoveSpeed.X == 0.0f) &&
				(vecMoveSpeed.Y == 0.0f) &&
				(vecMoveSpeed.Z == 0.0f) ) {

				if(pNetGame->IsLanMode()) return LANMODE_IDLE_INCAR_SENDRATE;
				else return (NETMODE_IDLE_INCAR_SENDRATE + (bytePlayerCount/2));
			}
			else {
				if(pNetGame->IsLanMode()) return LANMODE_NORMAL_INCAR_SENDRATE;
				else return (NETMODE_NORMAL_INCAR_SENDRATE + (bytePlayerCount/2));
			}
		}
	}
	return 1000;
}

//----------------------------------------------------------

int CLocalPlayer::GetOptimumOnFootSendRate()
{
	VECTOR vecMoveSpeed;
	BYTE bytePlayerCount = pNetGame->GetPlayerPool()->GetCount();

	WORD lrAnalog,udAnalog;
	WORD wKeys = m_pPlayerPed->GetKeys(&lrAnalog,&udAnalog);

	if(m_pPlayerPed) {

		m_pPlayerPed->GetMoveSpeedVector(&vecMoveSpeed);

		if( (vecMoveSpeed.X == 0.0f) &&
			(vecMoveSpeed.Y == 0.0f) &&
			(vecMoveSpeed.Z == 0.0f) && !(wKeys & 128) ) {

			if(pNetGame->IsLanMode()) return LANMODE_IDLE_ONFOOT_SENDRATE;
			else return (NETMODE_IDLE_ONFOOT_SENDRATE + (bytePlayerCount/2));
		}
		else {
			if(pNetGame->IsLanMode()) return LANMODE_NORMAL_ONFOOT_SENDRATE;
			else return (NETMODE_NORMAL_ONFOOT_SENDRATE + (bytePlayerCount/2));
		}
	}
	return 1000;
}

//----------------------------------------------------------

void CLocalPlayer::SendWastedNotification()
{
	RakNet::BitStream bsPlayerDeath;
	BYTE byteDeathReason;
	BYTE byteWhoWasResponsible;

	byteDeathReason = m_pPlayerPed->FindDeathReasonAndResponsiblePlayer(&byteWhoWasResponsible);

	bsPlayerDeath.Write(byteDeathReason);
	bsPlayerDeath.Write(byteWhoWasResponsible);
	pNetGame->GetRakClient()->RPC("Death",&bsPlayerDeath,HIGH_PRIORITY,RELIABLE_SEQUENCED,0,false);
}

//----------------------------------------------------------

void CLocalPlayer::RequestClass(int iClass)
{
	RakNet::BitStream bsSend;
	bsSend.Write(iClass);
	pNetGame->GetRakClient()->RPC("RequestClass",&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
}

//----------------------------------------------------------

void CLocalPlayer::RequestSpawn()
{
	RakNet::BitStream bsSend;
	pNetGame->GetRakClient()->RPC("RequestSpawn",&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
}

//----------------------------------------------------------

void CLocalPlayer::SetSpawnInfo(PLAYER_SPAWN_INFO *pSpawn)
{
	memcpy(&m_SpawnInfo,pSpawn,sizeof(PLAYER_SPAWN_INFO));
	m_bHasSpawnInfo = TRUE;
}

//----------------------------------------------------------

BOOL CLocalPlayer::Spawn()
{
	if(!m_bHasSpawnInfo) return FALSE;

	CCamera *pGameCamera;
	pGameCamera = pGame->GetCamera();
	pGameCamera->Restore();
	pGameCamera->SetBehindPlayer();
	pGame->DisplayHud(TRUE);
	m_pPlayerPed->TogglePlayerControllable(1);

	if(!bFirstSpawn) {
		m_pPlayerPed->SetInitialState();
	} else {
		bFirstSpawn = FALSE;
	}

	pGame->RefreshStreamingAt(m_SpawnInfo.vecPos.X,m_SpawnInfo.vecPos.Y);

	m_pPlayerPed->RestartIfWastedAt(&m_SpawnInfo.vecPos,m_SpawnInfo.fRotation);
	m_pPlayerPed->SetModelIndex(m_SpawnInfo.iSkin);
	m_pPlayerPed->ClearAllWeapons();

	if(m_SpawnInfo.iSpawnWeapons[2] != -1)
		m_pPlayerPed->GiveWeapon(m_SpawnInfo.iSpawnWeapons[2],m_SpawnInfo.iSpawnWeaponsAmmo[2]);
	if(m_SpawnInfo.iSpawnWeapons[1] != -1)
		m_pPlayerPed->GiveWeapon(m_SpawnInfo.iSpawnWeapons[1],m_SpawnInfo.iSpawnWeaponsAmmo[1]);
	if(m_SpawnInfo.iSpawnWeapons[0] != -1)
		m_pPlayerPed->GiveWeapon(m_SpawnInfo.iSpawnWeapons[0],m_SpawnInfo.iSpawnWeaponsAmmo[0]);

	pGame->SetMaxStats();
	pGame->DisableTrainTraffic();

	// CCamera::Fade
	UnFuck(0x50AC20,3);
	*(BYTE *)0x50AC20 = 0xC2;
	*(BYTE *)0x50AC21 = 0x08;
	*(BYTE *)0x50AC22 = 0x00;

	m_pPlayerPed->TeleportTo(m_SpawnInfo.vecPos.X,
		m_SpawnInfo.vecPos.Y,m_SpawnInfo.vecPos.Z+1.0f);
	m_pPlayerPed->SetTargetRotation(m_SpawnInfo.fRotation);

	m_bIsWasted = FALSE;
	m_bIsActive = TRUE;
	m_bWaitingForSpawnRequestReply = FALSE;

	RakNet::BitStream bsSendSpawn;
	pNetGame->GetRakClient()->RPC("Spawn",&bsSendSpawn,HIGH_PRIORITY,RELIABLE_SEQUENCED,0,false);

	return TRUE;
}

//----------------------------------------------------------

void CLocalPlayer::Say(PCHAR szText)
{
	BYTE byteTextLen = strlen(szText);
	RakNet::BitStream bsSend;

	bsSend.Write(byteTextLen);
	bsSend.Write(szText,byteTextLen);
	pNetGame->GetRakClient()->RPC("Chat",&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
}

//----------------------------------------------------------

void CLocalPlayer::Msg(BYTE byteToPlayer, PCHAR szText)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(byteToPlayer == pPlayerPool->GetLocalPlayerID()) {
		pChatWindow->AddInfoMessage("You cannot PM yourself!");
		return;
	}

	if(pPlayerPool->GetSlotState(byteToPlayer)) {
		BYTE byteTextLen = strlen(szText);
		RakNet::BitStream bsSend;

		bsSend.Write(byteToPlayer);
		bsSend.Write(byteTextLen);
		bsSend.Write(szText,byteTextLen);
		pNetGame->GetRakClient()->RPC("Privmsg",&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
	}
	else {
		pChatWindow->AddInfoMessage("Enter a valid player ID!");
	}
}

//----------------------------------------------------------

void CLocalPlayer::TeamMsg(PCHAR szText)
{
	BYTE byteTextLen = strlen(szText);
	RakNet::BitStream bsSend;

	bsSend.Write(byteTextLen);
	bsSend.Write(szText,byteTextLen);
	pNetGame->GetRakClient()->RPC("TeamPrivmsg",&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
}

//----------------------------------------------------------

void CLocalPlayer::SendEnterVehicleNotification(BYTE byteVehicleID, BOOL bPassenger)
{
	RakNet::BitStream bsSend;
	BYTE bytePassenger=0;

	if(bPassenger) {
		bytePassenger = 1;
	}

	bsSend.Write(byteVehicleID);
	bsSend.Write(bytePassenger);
	pNetGame->GetRakClient()->RPC("EnterVehicle",&bsSend,HIGH_PRIORITY,RELIABLE_SEQUENCED,0,false);
}

//----------------------------------------------------------

void CLocalPlayer::SendExitVehicleNotification(BYTE byteVehicleID)
{
	RakNet::BitStream bsSend;
	bsSend.Write(byteVehicleID);
	pNetGame->GetRakClient()->RPC("ExitVehicle",&bsSend,HIGH_PRIORITY,RELIABLE_SEQUENCED,0,false);
}

//----------------------------------------------------

void CLocalPlayer::SetPlayerColor(DWORD dwColor)
{
	SetRadarColor(pNetGame->GetPlayerPool()->GetLocalPlayerID(),dwColor);	
}

//----------------------------------------------------

DWORD CLocalPlayer::GetPlayerColorAsRGBA()
{
	return TranslateColorCodeToRGBA(pNetGame->GetPlayerPool()->GetLocalPlayerID());
}

//----------------------------------------------------

DWORD CLocalPlayer::GetPlayerColorAsARGB()
{
	return (TranslateColorCodeToRGBA(pNetGame->GetPlayerPool()->GetLocalPlayerID()) >> 8) | 0xFF000000;	
}

//----------------------------------------------------

void CLocalPlayer::ProcessOnFootWorldBounds()
{
	if(pGame->GetActiveInterior() != 0) return; // can't enforce inside interior

	if(m_pPlayerPed->EnforceWorldBoundries(pNetGame->m_WorldBounds[0],pNetGame->m_WorldBounds[1],
		pNetGame->m_WorldBounds[2],pNetGame->m_WorldBounds[3]))
	{
		m_pPlayerPed->SetArmedWeapon(0);
		pGame->DisplayGameText("Stay within the ~r~world boundries",1000,5);
	}
}

//----------------------------------------------------

void CLocalPlayer::ProcessInCarWorldBounds()
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	BYTE byteVehicleID = pVehiclePool->FindIDFromGtaPtr(m_pPlayerPed->GetGtaVehicle());
	CVehicle *pGameVehicle;

	if(pGame->GetActiveInterior() != 0) return; // can't enforce inside interior

	if(byteVehicleID != INVALID_VEHICLE_ID) {
		pGameVehicle = pVehiclePool->GetAt(byteVehicleID);
		if(!pGameVehicle) return;

		if( pGameVehicle->EnforceWorldBoundries(
			pNetGame->m_WorldBounds[0],pNetGame->m_WorldBounds[1],
			pNetGame->m_WorldBounds[2],pNetGame->m_WorldBounds[3]) )
		{
			pGame->DisplayGameText("Stay within the ~r~world boundries",1000,5);
		}
	}
}

//-----------------------------------------------------

void CLocalPlayer::SendStatsUpdate()
{
	RakNet::BitStream bsStats;
	int iMoney = pGame->GetLocalMoney();

	bsStats.Write((BYTE)ID_STATS_UPDATE);
	bsStats.Write(iMoney);
	pNetGame->GetRakClient()->Send(&bsStats,HIGH_PRIORITY,UNRELIABLE,0);
}

//----------------------------------------------------------

void CLocalPlayer::ProcessClassSelection()
{
	DWORD			dwTicksSinceLastSelection;
	MATRIX4X4		matPlayer;
	char			szMsg[256];
	char			szClassInfo[256];

	pGame->DisplayHud(FALSE);
	ApplySpawnAnim(m_iCurSpawnAnimIndex);

	// DONT ALLOW ANY ACTIONS IF WE'RE STILL FADING OR WAITING.
	if((GetTickCount() - m_dwInitialSelectionTick) < 2000) return;

	if( !m_bWaitingForSpawnRequestReply &&
		m_bClearedToSpawn && 
		(GetAsyncKeyState(VK_SHIFT)&0x8000) &&
		!pCmdWindow->isEnabled() )
	{
		RequestSpawn();
		m_bWaitingForSpawnRequestReply = TRUE;
		return;
	}
	else if(m_bClearedToSpawn) // WE ARE CLEARED TO SPAWN OR SELECT ANOTHER CLASS
	{
		// SHOW INFO ABOUT THE SELECTED CLASS..
		if(pChatWindow->m_pD3DFont) {
			RECT rect;

			szMsg[0] = '\0';
			strcat(szMsg,"SA:MP 0.1b\n- Use left and right arrow keys to select class.\n");
			strcat(szMsg,"- Press SHIFT when ready to spawn.\n");

			rect.top	= 300;
			rect.left	= 30;
			rect.bottom	= 350;
			rect.right	= 500;
			pChatWindow->RenderText(szMsg,rect,0xFFFFFFFF);

			szClassInfo[0] = '\0';
			sprintf(szClassInfo,"Class %u Weapons:\n- %s\n- %s\n- %s",m_iSelectedClass,
				pGame->GetWeaponName(m_SpawnInfo.iSpawnWeapons[0]),
				pGame->GetWeaponName(m_SpawnInfo.iSpawnWeapons[1]),
				pGame->GetWeaponName(m_SpawnInfo.iSpawnWeapons[2]));

			rect.top	= 350;
			rect.left	= 30;
			rect.bottom	= 500;
			rect.right	= 500;
			pChatWindow->RenderText(szClassInfo,rect,0xFFFFFFFF);
		}

		// GRAB PLAYER MATRIX FOR SOUND POSITION
		m_pPlayerPed->GetMatrix(&matPlayer);
		dwTicksSinceLastSelection = GetTickCount() - m_dwLastSpawnSelectionTick; // used to delay reselection.

		// ALLOW ANOTHER SELECTION WITH THE LEFT KEY
		if((GetAsyncKeyState(VK_LEFT)&0x8000) && (dwTicksSinceLastSelection > 250)) { // LEFT ARROW
				
			m_bClearedToSpawn = FALSE;
			m_dwLastSpawnSelectionTick = GetTickCount();
				
			if(m_iSelectedClass == 0) m_iSelectedClass = (pNetGame->m_iSpawnsAvailable - 1);
			else m_iSelectedClass--;		
			
			pGame->PlaySound(1053,matPlayer.pos.X,matPlayer.pos.Y,matPlayer.pos.Z);
			RequestClass(m_iSelectedClass);
		}
		// ALLOW ANOTHER SELECTION WITH THE RIGHT KEY
		else if((GetAsyncKeyState(VK_RIGHT)&0x8000) && (dwTicksSinceLastSelection > 250)) { // RIGHT ARROW
			
			m_bClearedToSpawn = FALSE;
			m_dwLastSpawnSelectionTick = GetTickCount();
				
			if(m_iSelectedClass == (pNetGame->m_iSpawnsAvailable - 1)) m_iSelectedClass = 0;
			else m_iSelectedClass++;

			pGame->PlaySound(1052,matPlayer.pos.X,matPlayer.pos.Y,matPlayer.pos.Z);
			RequestClass(m_iSelectedClass);
		}
	}
}

//----------------------------------------------------------

void CLocalPlayer::HandleClassSelection()
{
	m_bClearedToSpawn = FALSE;
	if(m_pPlayerPed) {
		m_pPlayerPed->SetInitialState();
		m_pPlayerPed->SetHealth(100.0f);
		m_pPlayerPed->TogglePlayerControllable(0);
	}
	RequestClass(m_iSelectedClass);
	m_dwInitialSelectionTick = GetTickCount();
	m_dwLastSpawnSelectionTick = GetTickCount();
}

//----------------------------------------------------------

void CLocalPlayer::HandleClassSelectionOutcome(BOOL bOutcome)
{
	if(bOutcome) {
		if(m_pPlayerPed) {
			m_iCurSpawnAnimIndex++;
			if(m_iCurSpawnAnimIndex == 6) m_iCurSpawnAnimIndex = 0;
			m_pPlayerPed->ClearAllWeapons();
			m_pPlayerPed->SetModelIndex(m_SpawnInfo.iSkin);
		}
		m_bClearedToSpawn = TRUE;
	}
}

//----------------------------------------------------------

void CLocalPlayer::ApplySpawnAnim(int iSpawnAnimIndex)
{
	if(!m_pPlayerPed) return;

	switch(iSpawnAnimIndex) {
		case 0:
			m_pPlayerPed->ApplyAnimation("DAN_LOOP_A","DANCING",4.0f,1,0,0,0,-1);
			break;
		case 1:
			m_pPlayerPed->ApplyAnimation("DNCE_M_A","DANCING",4.0f,1,0,0,0,-1);
			break;
		case 2:
			m_pPlayerPed->ApplyAnimation("DNCE_M_B","DANCING",4.0f,1,0,0,0,-1);
			break;
		case 3:
			m_pPlayerPed->ApplyAnimation("DNCE_M_C","DANCING",4.0f,1,0,0,0,-1);
			break;
		case 4:
			m_pPlayerPed->ApplyAnimation("DNCE_M_D","DANCING",4.0f,1,0,0,0,-1);
			break;
		case 5:
			m_pPlayerPed->ApplyAnimation("DNCE_M_E","DANCING",4.0f,1,0,0,0,-1);
			break;
	}
}

//-----------------------------------------------------------


//-----------------------------------------------------------