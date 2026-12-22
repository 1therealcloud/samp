//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: remoteplayer.cpp,v 1.53 2006/05/21 11:20:49 kyeman Exp $
//
//----------------------------------------------------------

#include "../main.h"
#include "../game/util.h"
#include <math.h>

extern CGame		 *pGame;
extern CChatWindow   *pChatWindow;
extern CCmdWindow	 *pCmdWindow;

using namespace RakNet;
extern CNetGame* pNetGame;

//----------------------------------------------------

CRemotePlayer::CRemotePlayer()
{
	m_byteState = PLAYER_STATE_NONE;
	m_bytePlayerID = INVALID_PLAYER_ID;
	m_pPlayerPed = NULL;
	m_byteUpdateFromNetwork = UPDATE_TYPE_NONE;
	m_byteVehicleID = 0;
	m_dwWaitForEntryExitAnims = GetTickCount();
	ResetAllSyncAttributes();
	m_iIsInAModShop = 0;
}

//----------------------------------------------------

CRemotePlayer::~CRemotePlayer()
{
	if(m_pPlayerPed) {
		m_pPlayerPed->Destroy();
		delete m_pPlayerPed;
		m_pPlayerPed = NULL;
	}
}

//----------------------------------------------------

void CRemotePlayer::Process()
{
	MATRIX4X4 matVehicle;
	VECTOR vecMoveSpeed;

	if(IsActive())
	{
		if(m_pPlayerPed)
		{
			HandlePlayerPedStreaming();

			if(GetTickCount() > m_dwWaitForEntryExitAnims) {
				HandleVehicleEntryExit();
			}

			// ---- ONFOOT NETWORK PROCESSING ----
			if( GetState() == PLAYER_STATE_ONFOOT &&
				m_byteUpdateFromNetwork == UPDATE_TYPE_ONFOOT )
			{
				UpdateOnFootPositionAndSpeed(&m_ofSync.vecPos,&m_ofSync.vecMoveSpeed);

				// JETPACK (TOP BIT OF CURRENT WEAPON)
				if(m_ofSync.byteCurrentWeapon & 0x80) {
					if(!m_pPlayerPed->IsInJetpackMode()) m_pPlayerPed->StartJetpack();
					m_ofSync.byteCurrentWeapon &= 0x7F;
				} else {
					if(m_pPlayerPed->IsInJetpackMode()) m_pPlayerPed->StopJetpack();
				}

				// UPDATE CURRENT WEAPON
				if(m_pPlayerPed->GetCurrentWeapon() != m_ofSync.byteCurrentWeapon) {
					m_pPlayerPed->SetArmedWeapon(m_ofSync.byteCurrentWeapon);

					// double check
					if(m_pPlayerPed->GetCurrentWeapon() != m_ofSync.byteCurrentWeapon) {
						m_pPlayerPed->GiveWeapon(m_ofSync.byteCurrentWeapon,9999);
						m_pPlayerPed->SetArmedWeapon(m_ofSync.byteCurrentWeapon);
					}
				}

				m_pCurrentVehicle = NULL;
				m_byteUpdateFromNetwork = UPDATE_TYPE_NONE;
			}
			// ---- DRIVER NETWORK PROCESSING ----
			else if(GetState() == PLAYER_STATE_DRIVER &&
				m_byteUpdateFromNetwork == UPDATE_TYPE_INCAR)
			{
				if(!m_pCurrentVehicle) return;

				// MATRIX
				DecompressNormalVector(&matVehicle.right,&m_icSync.cvecRoll);
				DecompressNormalVector(&matVehicle.up,&m_icSync.cvecDirection);

				matVehicle.pos.X = m_icSync.vecPos.X;
				matVehicle.pos.Y = m_icSync.vecPos.Y;
				matVehicle.pos.Z = m_icSync.vecPos.Z;

				// MOVE SPEED
				vecMoveSpeed.X = m_icSync.vecMoveSpeed.X;
				vecMoveSpeed.Y = m_icSync.vecMoveSpeed.Y;
				vecMoveSpeed.Z = m_icSync.vecMoveSpeed.Z;

				if( m_pCurrentVehicle->GetModelIndex() != TRAIN_PASSENGER_LOCO &&
					m_pCurrentVehicle->GetModelIndex() != TRAIN_FREIGHT_LOCO ) {
					// GENERIC VEHICLE MATRIX UPDATE
					UpdateInCarMatrixAndSpeed(matVehicle,vecMoveSpeed);
				} else {
					// TRAIN MATRIX UPDATE
					UpdateTrainDriverMatrixAndSpeed(&matVehicle,&vecMoveSpeed);
				}

				// HYDRA THRUSTERS
				if(m_pCurrentVehicle->GetModelIndex() == HYDRA) {
					m_pCurrentVehicle->SetHydraThrusters(m_icSync.dwHydraThrustAngle);
				}

				// VEHICLE HEALTH
				m_pCurrentVehicle->SetHealth(m_icSync.fCarHealth);

				m_byteUpdateFromNetwork = UPDATE_TYPE_NONE;
			}
			// ---- PASSENGER NETWORK PROCESSING ----
			else if(GetState() == PLAYER_STATE_PASSENGER && 
				m_byteUpdateFromNetwork == UPDATE_TYPE_PASSENGER)
			{
				if(!m_pCurrentVehicle) return;

				// UPDATE CURRENT WEAPON
				if(m_pPlayerPed->GetCurrentWeapon() != m_psSync.byteCurrentWeapon) {
					m_pPlayerPed->SetArmedWeapon(m_psSync.byteCurrentWeapon);
					if(m_pPlayerPed->GetCurrentWeapon() != m_psSync.byteCurrentWeapon) {
						m_pPlayerPed->GiveWeapon(m_psSync.byteCurrentWeapon,9999);
						m_pPlayerPed->SetArmedWeapon(m_psSync.byteCurrentWeapon);
					}
				}

				// FOR INITIALISING PASSENGER DRIVEBY
				if(!m_bPassengerDriveByMode && m_pPlayerPed->GetActionTrigger() == ACTION_INCAR) {
					if(m_psSync.byteSeatFlags & 0x80) {
						if(m_pPlayerPed->GetDistanceFromLocalPlayerPed() < 200.0f) {
							if(m_pPlayerPed->StartPassengerDriveByMode()) {
								m_bPassengerDriveByMode = TRUE;
							}
						}
					}
				}

				m_byteUpdateFromNetwork = UPDATE_TYPE_NONE;
			}

			// ------ PROCESSED FOR ALL FRAMES ----- 
			if(GetState() == PLAYER_STATE_ONFOOT) {
				m_bPassengerDriveByMode = FALSE;
				m_pPlayerPed->ProcessParachutes();
				m_pPlayerPed->SetKeys(m_ofSync.wKeys,m_ofSync.lrAnalog,m_ofSync.udAnalog);
			}
			else if(GetState() == PLAYER_STATE_DRIVER) {
				m_bPassengerDriveByMode = FALSE;
				if(m_iIsInAModShop) {
					VECTOR vec = {0.0f,0.0f,0.0f};
					m_pPlayerPed->SetKeys(0,0,0);
					if(m_pCurrentVehicle) m_pCurrentVehicle->SetMoveSpeedVector(vec);
				} else {
					m_pPlayerPed->SetKeys(m_icSync.wKeys,m_icSync.lrAnalog,m_icSync.udAnalog);
				}
			}
			else if(GetState() == PLAYER_STATE_PASSENGER) {
				m_pPlayerPed->SetKeys(m_psSync.wKeys,0,0);
			}
			else {
				m_bPassengerDriveByMode = FALSE;
				m_pPlayerPed->SetKeys(0,0,0);
			}

			m_pPlayerPed->SetHealth(100.0f);
			m_pPlayerPed->SetTargetRotation(m_ofSync.fRotation);
		}
	}
	else { 
		// NOT ACTIVE
		if(m_pPlayerPed) {
			ResetAllSyncAttributes();
			m_pPlayerPed->Destroy();
			delete m_pPlayerPed;
			m_pPlayerPed = NULL;
		}
	}
}

//----------------------------------------------------

void CRemotePlayer::HandlePlayerPedStreaming()
{
	if(!m_pPlayerPed) return;

	// Remove or Add peds as they leave/enter a radius around the player
	if(m_pPlayerPed->IsInVehicle()) {
		CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt(m_byteVehicleID);
		if(pVehicle) {
			if(pVehicle->GetDistanceFromLocalPlayerPed() < 200.0f) {
				m_pPlayerPed->Add();
			} else {
				m_pPlayerPed->Remove();
			}
		}
	} else { // !InVehicle
		if(m_pPlayerPed->GetDistanceFromLocalPlayerPed() < 200.0f) {
			m_pPlayerPed->Add();
		} else {
			m_pPlayerPed->Remove();
		}
	}
}

//----------------------------------------------------

void CRemotePlayer::HandleVehicleEntryExit()
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	MATRIX4X4 mat;

	if(!m_pPlayerPed) return;

	if(GetState() == PLAYER_STATE_ONFOOT) {
		if(m_pPlayerPed->IsInVehicle()) {
			m_pPlayerPed->GetMatrix(&mat);
			m_pPlayerPed->RemoveFromVehicleAndPutAt(mat.pos.X,mat.pos.Y,mat.pos.Z);
		}
		return;
	}

	if( GetState() == PLAYER_STATE_DRIVER || GetState() == PLAYER_STATE_PASSENGER )
	{
		if(!m_pPlayerPed->IsInVehicle()) {
			CVehicle *pVehicle = pVehiclePool->GetAt(m_byteVehicleID);
			if(pVehicle) {
				int iCarID = pVehiclePool->FindGtaIDFromID(m_byteVehicleID);
				m_pPlayerPed->PutDirectlyInVehicle(iCarID,m_byteSeatID);
			}
		}
	}
}

//----------------------------------------------------

void CRemotePlayer::UpdateOnFootPositionAndSpeed(VECTOR *vecPos, VECTOR *vecMove)
{
	MATRIX4X4 matEnt;
	VECTOR vecInternalMoveSpeed;

	m_pPlayerPed->GetMatrix(&matEnt);

	if( !m_pPlayerPed->IsOnGround() &&
		FloatOffset(vecPos->X,matEnt.pos.X) <= 0.5f &&
		FloatOffset(vecPos->Y,matEnt.pos.Y) <= 0.5f &&
		FloatOffset(vecPos->Z,matEnt.pos.Z) <= 0.5f )
	{
		m_pPlayerPed->GetMoveSpeedVector(&vecInternalMoveSpeed);

		vecInternalMoveSpeed.X = vecMove->X + (FloatDifference(vecPos->X,matEnt.pos.X) * 0.05f);
		vecInternalMoveSpeed.Y = vecMove->Y + (FloatDifference(vecPos->Y,matEnt.pos.Y) * 0.05f);
		vecInternalMoveSpeed.Z = vecMove->Z + (FloatDifference(vecPos->Z,matEnt.pos.Z) * 0.15f);

		m_ofSync.vecMoveSpeed.X = vecInternalMoveSpeed.X;
		m_ofSync.vecMoveSpeed.Y = vecInternalMoveSpeed.Y;
		m_ofSync.vecMoveSpeed.Z = vecInternalMoveSpeed.Z;

		m_pPlayerPed->SetMoveSpeedVector(vecInternalMoveSpeed);
	}
	else
	{
		matEnt.pos.X = vecPos->X;
		matEnt.pos.Y = vecPos->Y;
		matEnt.pos.Z = vecPos->Z;

		m_pPlayerPed->SetMoveSpeedVector(*vecMove);
	}

	m_pPlayerPed->SetMatrix(matEnt);
}

//----------------------------------------------------

void CRemotePlayer::UpdateInCarMatrixAndSpeed(MATRIX4X4 mat, VECTOR vecMove)
{
	MATRIX4X4 matEnt;
	VECTOR vec = {0.0f,0.0f,0.0f};

	m_pCurrentVehicle->GetMatrix(&matEnt);

	// Don't apply any updates from vehicle mod shops
	if(m_iIsInAModShop)
	{
		m_pPlayerPed->SetKeys(0,0,0);
		m_pCurrentVehicle->SetMoveSpeedVector(vec);
		m_icSync.udAnalog = 0;
		m_icSync.lrAnalog = 0;
		m_icSync.wKeys = 0;
		m_icSync.vecMoveSpeed.X = 0.0f;
		m_icSync.vecMoveSpeed.Y = 0.0f;
		m_icSync.vecMoveSpeed.Z = 0.0f;
		return;
	}

	matEnt.right.X = mat.right.X;
	matEnt.right.Y = mat.right.Y;
	matEnt.right.Z = mat.right.Z;

	matEnt.up.X = mat.up.X;
	matEnt.up.Y = mat.up.Y;
	matEnt.up.Z = mat.up.Z;

	if( FloatOffset(mat.pos.X,matEnt.pos.X) <= 4.0f &&
		FloatOffset(mat.pos.Y,matEnt.pos.Y) <= 4.0f &&
		FloatOffset(mat.pos.Z,matEnt.pos.Z) <= 2.0f &&
		m_pCurrentVehicle->GetDistanceFromLocalPlayerPed() <= 200.0f )
	{
		VECTOR vecInternalMoveSpeed;

		m_pCurrentVehicle->GetMoveSpeedVector(&vecInternalMoveSpeed);

		vecInternalMoveSpeed.X = vecMove.X + (FloatDifference(mat.pos.X,matEnt.pos.X) * 0.08f);
		vecInternalMoveSpeed.Y = vecMove.Y + (FloatDifference(mat.pos.Y,matEnt.pos.Y) * 0.08f);
		vecInternalMoveSpeed.Z = vecMove.Z + (FloatDifference(mat.pos.Z,matEnt.pos.Z) * 0.08f);

		m_pCurrentVehicle->SetMoveSpeedVector(vecInternalMoveSpeed);
	}
	else
	{
		matEnt.pos.X = mat.pos.X;
		matEnt.pos.Y = mat.pos.Y;
		matEnt.pos.Z = mat.pos.Z;

		m_pCurrentVehicle->SetMoveSpeedVector(vecMove);
	}

	m_pCurrentVehicle->SetMatrix(matEnt);
}

//----------------------------------------------------

void CRemotePlayer::UpdateTrainDriverMatrixAndSpeed(MATRIX4X4 *matWorld,VECTOR *vecMoveSpeed)
{
	MATRIX4X4 matVehicle;
	VECTOR vecInternalMoveSpeed;
	BOOL bTeleport=FALSE;
	float fDif;

	if(!m_pPlayerPed || !m_pCurrentVehicle) return;

	m_pCurrentVehicle->GetMatrix(&matVehicle);

	if(matWorld->pos.X >= matVehicle.pos.X) {
		fDif = matWorld->pos.X - matVehicle.pos.X;
	} else {
		fDif = matVehicle.pos.X - matWorld->pos.X;
	}
	if(fDif > 20.0f) bTeleport=TRUE;

	if(matWorld->pos.Y >= matVehicle.pos.Y) {
		fDif = matWorld->pos.Y - matVehicle.pos.Y;
	} else {
		fDif = matVehicle.pos.Y - matWorld->pos.Y;
	}
	if(fDif > 20.0f) bTeleport=TRUE;

	if(bTeleport) m_pCurrentVehicle->TeleportTo(matWorld->pos.X,matWorld->pos.Y,matWorld->pos.Z);
	
	m_pCurrentVehicle->GetMoveSpeedVector(&vecInternalMoveSpeed);
	vecInternalMoveSpeed.X = vecMoveSpeed->X;
	vecInternalMoveSpeed.Y = vecMoveSpeed->Y;
	vecInternalMoveSpeed.Z = vecMoveSpeed->Z;
	m_pCurrentVehicle->SetMoveSpeedVector(vecInternalMoveSpeed);
}

//----------------------------------------------------

void CRemotePlayer::StoreOnFootFullSyncData(ONFOOT_SYNC_DATA *pofSync)
{
	if(GetTickCount() < m_dwWaitForEntryExitAnims) return;

	SetState(PLAYER_STATE_ONFOOT);
	m_pCurrentVehicle = NULL;
	memcpy(&m_ofSync,pofSync,sizeof(ONFOOT_SYNC_DATA));
	m_fReportedHealth = (float)pofSync->byteHealth;
	m_fReportedArmour = (float)pofSync->byteArmour;
	m_byteUpdateFromNetwork = UPDATE_TYPE_ONFOOT;
}

//----------------------------------------------------

void CRemotePlayer::StoreInCarFullSyncData(INCAR_SYNC_DATA *picSync)
{	
	if(GetTickCount() < m_dwWaitForEntryExitAnims) return;

	SetState(PLAYER_STATE_DRIVER);
	memcpy(&m_icSync,picSync,sizeof(INCAR_SYNC_DATA));

	m_byteVehicleID = picSync->byteVehicleID;
	m_pCurrentVehicle = pNetGame->GetVehiclePool()->GetAt(m_byteVehicleID);
	m_byteSeatID = 0;
	m_fReportedHealth = (float)picSync->bytePlayerHealth;
	m_byteUpdateFromNetwork = UPDATE_TYPE_INCAR;
}

//----------------------------------------------------

void CRemotePlayer::StorePassengerFullSyncData(PASSENGER_SYNC_DATA *ppsSync)
{
	if(GetTickCount() < m_dwWaitForEntryExitAnims) return;

	SetState(PLAYER_STATE_PASSENGER);
	memcpy(&m_psSync,ppsSync,sizeof(PASSENGER_SYNC_DATA));

	m_byteVehicleID = ppsSync->byteVehicleID;
	m_byteSeatID = ppsSync->byteSeatFlags & 127;
	m_pCurrentVehicle = pNetGame->GetVehiclePool()->GetAt(m_byteVehicleID);
	m_fReportedHealth = (float)ppsSync->bytePlayerHealth;
	m_byteUpdateFromNetwork = UPDATE_TYPE_PASSENGER;
}

//----------------------------------------------------

void CRemotePlayer::UpdateAimFromSyncData(AIM_SYNC_DATA *paimSync)
{
	CAMERA_AIM Aim;
	VECTOR vecAimf1;
	VECTOR vecAimf2;

	if(!m_pPlayerPed) return;

	m_pPlayerPed->SetCameraMode(paimSync->byteCamMode);

	DecompressNormalVector(&vecAimf1,&paimSync->cvecAimf1);
	DecompressNormalVector(&vecAimf2,&paimSync->cvecAimf2);

	Aim.f1x = vecAimf1.X;
	Aim.f1y = vecAimf1.Y;
	Aim.f1z = vecAimf1.Z;
	Aim.f2x = vecAimf2.X;
	Aim.f2y = vecAimf2.Y;
	Aim.f2z = vecAimf2.Z;
	Aim.pos1x = paimSync->vecAimPos.X;
	Aim.pos1y = paimSync->vecAimPos.Y;
	Aim.pos1z = paimSync->vecAimPos.Z;
	Aim.pos2x = paimSync->vecAimPos.X;
	Aim.pos2y = paimSync->vecAimPos.Y;
	Aim.pos2z = paimSync->vecAimPos.Z;

	m_pPlayerPed->SetCurrentAim(&Aim);
	m_pPlayerPed->SetAimZ(paimSync->fAimZ);
}

//----------------------------------------------------

BOOL CRemotePlayer::Spawn(BYTE byteTeam, int iSkin, VECTOR * vecPos, float fRotation, DWORD dwColor)
{
	if(!pGame->IsGameLoaded()) return FALSE;

	if(m_pPlayerPed != NULL) {
		m_pPlayerPed->Destroy();
		delete m_pPlayerPed;
	}

	CPlayerPed *pPlayer = pGame->NewPlayer(m_bytePlayerID+2,iSkin,vecPos->X,
		vecPos->Y,vecPos->Z,fRotation,pNetGame->m_byteShowPlayerMarkers); // the +2 is because we can't use 0 or 1, even though the server does.
	
	if(pPlayer) 
	{
		if(dwColor!=0) SetPlayerColor(dwColor);

		pPlayer->SetVisible(FALSE);

		m_pPlayerPed = pPlayer;
		m_byteVehicleID = 0;
		m_pCurrentVehicle = NULL;
		m_ofSync.fRotation = fRotation;
		m_fReportedHealth = 100.0f;
		pPlayer->SetKeys(0,0,0);

		SetState(PLAYER_STATE_SPAWNED);

		return TRUE;
	}

	SetState(PLAYER_STATE_NONE);
	return FALSE;
}

//----------------------------------------------------

void CRemotePlayer::ResetAllSyncAttributes()
{	
	m_byteVehicleID = 0;
	memset(&m_ofSync,0,sizeof(ONFOOT_SYNC_DATA));
	memset(&m_icSync,0,sizeof(INCAR_SYNC_DATA));
	memset(&m_psSync,0,sizeof(PASSENGER_SYNC_DATA));
	memset(&m_aimSync,0,sizeof(AIM_SYNC_DATA));
	m_fReportedHealth = 0.0f;
	m_pCurrentVehicle = NULL;
	m_byteSeatID = 0;
	m_bPassengerDriveByMode = FALSE;
	m_iIsInAModShop = 0;
}

//----------------------------------------------------

void CRemotePlayer::HandleDeath()
{
	ResetAllSyncAttributes();
	if(m_pPlayerPed) {
		m_pPlayerPed->SetKeys(0,0,0);
		m_pPlayerPed->SetDead();
	}
	SetState(PLAYER_STATE_WASTED);
}

//----------------------------------------------------

void CRemotePlayer::Say(unsigned char *szText)
{
	char * szPlayerName = pNetGame->GetPlayerPool()->GetPlayerName(m_bytePlayerID);
	pChatWindow->AddChatMessage(szPlayerName,GetPlayerColorAsARGB(),(char*)szText);
}


//----------------------------------------------------

void CRemotePlayer::Privmsg(char *szText)
{
	CHAR szStr[256];
	sprintf(szStr, "PM from %s: %s", pNetGame->GetPlayerPool()->GetPlayerName(m_bytePlayerID), szText);
	pChatWindow->AddClientMessage(D3DCOLOR_ARGB(255,220,24,26), szStr);
}


//----------------------------------------------------

void CRemotePlayer::TeamPrivmsg(char *szText)
{
	CHAR szStr[256];
	sprintf(szStr, "Team PM from %s: %s", pNetGame->GetPlayerPool()->GetPlayerName(m_bytePlayerID), szText);
	pChatWindow->AddClientMessage(D3DCOLOR_ARGB(255,220,24,26), szStr);
}


//----------------------------------------------------

float CRemotePlayer::GetDistanceFromLocalPlayer()
{
	MATRIX4X4	matFromPlayer;
	MATRIX4X4	matThisPlayer;
	float		fSX,fSY,fSZ;

	CPlayerPed *pLocalPlayerPed = pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed();

	if(!m_pPlayerPed) return 10000.0f; // very far away
	if(!pLocalPlayerPed) return 10000.0f; // very far away

	m_pPlayerPed->GetMatrix(&matThisPlayer);
	pLocalPlayerPed->GetMatrix(&matFromPlayer);

	fSX = (matThisPlayer.pos.X - matFromPlayer.pos.X) * (matThisPlayer.pos.X - matFromPlayer.pos.X);
	fSY = (matThisPlayer.pos.Y - matFromPlayer.pos.Y) * (matThisPlayer.pos.Y - matFromPlayer.pos.Y);
	fSZ = (matThisPlayer.pos.Z - matFromPlayer.pos.Z) * (matThisPlayer.pos.Z - matFromPlayer.pos.Z);

	return (float)sqrt(fSX + fSY + fSZ);
}

//----------------------------------------------------

void CRemotePlayer::SetPlayerColor(DWORD dwColor)
{
	SetRadarColor(m_bytePlayerID,dwColor);	
}

//----------------------------------------------------

DWORD CRemotePlayer::GetPlayerColorAsRGBA()
{
	return TranslateColorCodeToRGBA(m_bytePlayerID);
}

//----------------------------------------------------

DWORD CRemotePlayer::GetPlayerColorAsARGB()
{
	return (TranslateColorCodeToRGBA(m_bytePlayerID) >> 8) | 0xFF000000;	
}

//----------------------------------------------------

void CRemotePlayer::EnterVehicle(BYTE byteVehicleID, BOOL bPassenger)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();

	if(m_pPlayerPed && !m_pPlayerPed->IsInVehicle()) {

		if(bPassenger) {
			SetState(PLAYER_STATE_ENTER_VEHICLE_PASSENGER);
		} else {
			SetState(PLAYER_STATE_ENTER_VEHICLE_DRIVER);
		}
		
		m_pPlayerPed->SetKeys(0,0,0);

		if(m_pPlayerPed->GetDistanceFromLocalPlayerPed() < 200.0f) {
			m_pPlayerPed->EnterVehicle(pVehiclePool->FindGtaIDFromID(byteVehicleID),bPassenger);
		}
	}
	m_dwWaitForEntryExitAnims = GetTickCount() + 500;
}

//----------------------------------------------------

void CRemotePlayer::ExitVehicle()
{
	if(m_pPlayerPed && m_pPlayerPed->IsInVehicle()) {
		SetState(PLAYER_STATE_EXIT_VEHICLE);
		m_pPlayerPed->SetKeys(0,0,0);
		if(m_pPlayerPed->GetDistanceFromLocalPlayerPed() < 200.0f) {
			m_pPlayerPed->ExitCurrentVehicle();
		}
	}
	m_dwWaitForEntryExitAnims = GetTickCount() + 500;
}

//----------------------------------------------------