/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

	file:
		scriptrpc.cpp
	desc:
		Scripting RPCs.

	Version: $Id: scriptrpc.cpp,v 1.36 2006/05/08 14:31:50 kyeman Exp $
*/

#include "../main.h"

using namespace RakNet;
extern CNetGame*	pNetGame;
extern CChatWindow*	pChatWindow;
extern CDeathWindow	*pDeathWindow;
extern CGame * pGame;

//----------------------------------------------------

void ScrSetSpawnInfo(PCHAR Data, int iBitLength, PlayerID sender)
{
	PLAYER_SPAWN_INFO SpawnInfo;

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	bsData.Read((PCHAR)&SpawnInfo, sizeof(PLAYER_SPAWN_INFO));

	pPlayerPool->GetLocalPlayer()->SetSpawnInfo(&SpawnInfo);
}

//----------------------------------------------------

void ScrSetPlayerTeam(PCHAR Data, int iBitLength, PlayerID sender)
{
	BYTE bytePlayerID;
	BYTE byteTeam;

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	bsData.Read(bytePlayerID);
	bsData.Read(byteTeam);
}

//----------------------------------------------------

void ScrSetPlayerSkin(PCHAR Data, int iBitLength, PlayerID sender)
{
	int iPlayerID;
	UINT uiSkin;

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	bsData.Read(iPlayerID);
	bsData.Read(uiSkin);

	if(iPlayerID == pPlayerPool->GetLocalPlayerID()) {
		pPlayerPool->GetLocalPlayer()->GetPlayerPed()->SetModelIndex(uiSkin);
	} else {
		pPlayerPool->GetAt(iPlayerID)->GetPlayerPed()->SetModelIndex(uiSkin);
	}
}

//----------------------------------------------------

void ScrSetPlayerPos(PCHAR Data, int iBitLength, PlayerID sender)
{
	VECTOR vecPos;

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CLocalPlayer *pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();

	bsData.Read(vecPos.X);
	bsData.Read(vecPos.Y);
	bsData.Read(vecPos.Z);

	pLocalPlayer->GetPlayerPed()->TeleportTo(vecPos.X,vecPos.Y,vecPos.Z);
}

//----------------------------------------------------

void ScrSetPlayerPosFindZ(PCHAR Data, int iBitLength, PlayerID sender)
{
	VECTOR vecPos;

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CLocalPlayer *pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();

	bsData.Read(vecPos.X);
	bsData.Read(vecPos.Y);
	bsData.Read(vecPos.Z);

	vecPos.Z = pGame->FindGroundZForCoord(vecPos.X,vecPos.Y,vecPos.Z);
	pLocalPlayer->GetPlayerPed()->TeleportTo(vecPos.X,vecPos.Y,vecPos.Z);
}

//----------------------------------------------------

void ScrSetPlayerHealth(PCHAR Data, int iBitLength, PlayerID sender)
{
	float fHealth;
	CLocalPlayer *pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	bsData.Read(fHealth);

	pLocalPlayer->GetPlayerPed()->SetHealth(fHealth);
}

//----------------------------------------------------

void ScrPutPlayerInVehicle(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	int iVehicleID;
	int iSeat;

	bsData.Read(iVehicleID);
	bsData.Read(iSeat);

	CPlayerPed *pPlayerPed = pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed();
	pPlayerPed->PutDirectlyInVehicle(iVehicleID,iSeat);
}

//----------------------------------------------------

void ScrRemovePlayerFromVehicle(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed()->ExitCurrentVehicle();
}

//----------------------------------------------------

void ScrSetPlayerColor(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	BYTE bytePlayerID;
	DWORD dwColor;

	bsData.Read(bytePlayerID);
	bsData.Read(dwColor);

	if(bytePlayerID == pPlayerPool->GetLocalPlayerID()) {
		pPlayerPool->GetLocalPlayer()->SetPlayerColor(dwColor);
	} else {
		CRemotePlayer *pPlayer = pPlayerPool->GetAt(bytePlayerID);
		if(pPlayer)	pPlayer->SetPlayerColor(dwColor);
	}
}

//----------------------------------------------------

void ScrDisplayGameText(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	char szMessage[512];
	int iType;
	int iTime;
	int iLength;

	bsData.Read(iType);
	bsData.Read(iTime);
	bsData.Read(iLength);

	if(iLength > 512) return;

	bsData.Read(szMessage,iLength);
	szMessage[iLength] = '\0';

	pGame->DisplayGameText(szMessage,iTime,iType);
}

//----------------------------------------------------

void ScrSetInterior(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE byteInterior;

	bsData.Read(byteInterior);

	pGame->FindPlayerPed()->SetInterior(byteInterior);
}

//----------------------------------------------------

void ScrSetCameraPos(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	VECTOR vecPos;

	bsData.Read(vecPos.X);
	bsData.Read(vecPos.Y);
	bsData.Read(vecPos.Z);

	pGame->GetCamera()->SetPosition(vecPos.X,vecPos.Y,vecPos.Z,0.0f,0.0f,0.0f);
}

//----------------------------------------------------

void ScrSetCameraLookAt(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	VECTOR vecPos;

	bsData.Read(vecPos.X);
	bsData.Read(vecPos.Y);
	bsData.Read(vecPos.Z);

	pGame->GetCamera()->LookAtPoint(vecPos.X,vecPos.Y,vecPos.Z,2);
}

//----------------------------------------------------

void ScrSetVehiclePos(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	int iVehicleID;
	float fX, fY, fZ;

	bsData.Read(iVehicleID);
	bsData.Read(fX);
	bsData.Read(fY);
	bsData.Read(fZ);

	pNetGame->GetVehiclePool()->GetAt(iVehicleID)->TeleportTo(fX,fY,fZ);
}

//----------------------------------------------------

void ScrSetVehicleZAngle(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	int iVehicleID;
	float fZAngle;

	bsData.Read(iVehicleID);
	bsData.Read(fZAngle);

	ScriptCommand(&set_car_z_angle,pNetGame->GetVehiclePool()->GetAt(iVehicleID)->m_dwGTAId,fZAngle);
}

//----------------------------------------------------

void ScrVehicleParams(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE byteVehicleID;
	BYTE byteObjectiveVehicle;
	BYTE byteDoorsLocked;

	bsData.Read(byteVehicleID);
	bsData.Read(byteObjectiveVehicle);
	bsData.Read(byteDoorsLocked);

	pNetGame->GetVehiclePool()->AssignSpecialParamsToVehicle(byteVehicleID,byteObjectiveVehicle,byteDoorsLocked);
}

//----------------------------------------------------

void ScrSetCameraBehindPlayer(PCHAR Data, int iBitLength, PlayerID sender)
{
	pGame->GetCamera()->SetBehindPlayer();
}

//----------------------------------------------------

void ScrTogglePlayerControllable(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	int iControllable;

	bsData.Read(iControllable);

	CPlayerPed *pPlayerPed = pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed();
	pPlayerPed->TogglePlayerControllable(iControllable);
}

//----------------------------------------------------

void ScrPlaySound(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	int iSound;
	float fX, fY, fZ;

	bsData.Read(iSound);
	bsData.Read(fX);
	bsData.Read(fY);
	bsData.Read(fZ);

	pGame->PlaySound(iSound,fX,fY,fZ);
}

//----------------------------------------------------

void ScrSetWorldBounds(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	bsData.Read(pNetGame->m_WorldBounds[0]);
	bsData.Read(pNetGame->m_WorldBounds[1]);
	bsData.Read(pNetGame->m_WorldBounds[2]);
	bsData.Read(pNetGame->m_WorldBounds[3]);
}

//----------------------------------------------------

void ScrHaveSomeMoney(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	int iAmount;

	bsData.Read(iAmount);

	pGame->AddToLocalMoney(iAmount);
}

//----------------------------------------------------

void ScrSetPlayerFacingAngle(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	float fAngle;

	bsData.Read(fAngle);

	pGame->FindPlayerPed()->SetTargetRotation(fAngle);
}

//----------------------------------------------------

void ScrResetMoney(PCHAR Data, int iBitLength, PlayerID sender)
{
	pGame->ResetLocalMoney();
}

//----------------------------------------------------

void ScrResetPlayerWeapons(PCHAR Data, int iBitLength, PlayerID sender)
{
	pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed()->ClearAllWeapons();
}

//----------------------------------------------------

void ScrGivePlayerWeapon(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	int iWeaponID;
	int iAmmo;

	bsData.Read(iWeaponID);
	bsData.Read(iAmmo);

	CPlayerPed *pPlayerPed = pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed();
	pPlayerPed->GiveWeapon(iWeaponID,iAmmo);
}

//----------------------------------------------------

void ScrRespawnVehicle(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE byteVehicleID;

	bsData.Read(byteVehicleID);

	CPlayerPed *pPlayerPed = pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed();
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	CVehicle *pVehicle = pVehiclePool->GetAt(byteVehicleID);

	if(pVehicle) {
		if(pPlayerPed->GetGtaActor() && pPlayerPed->GetGtaActor()->pVehicle == (DWORD)pVehicle->m_pVehicle) {
			MATRIX4X4 mat;
			pPlayerPed->GetMatrix(&mat);
			pPlayerPed->RemoveFromVehicleAndPutAt(mat.pos.X,mat.pos.Y,mat.pos.Z + 1.0f);
		}
		pVehiclePool->SetForRespawn(byteVehicleID,0);
	}
}

//----------------------------------------------------

void ScrDeathMessage(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	BYTE byteKiller, byteKillee, byteReason;

	PCHAR szKiller;
	PCHAR szKillee;
	DWORD dwKillerColor;
	DWORD dwKilleeColor;

	bsData.Read(byteKiller);
	bsData.Read(byteKillee);
	bsData.Read(byteReason);

	if(byteKillee == INVALID_PLAYER_ID) return;

	// Determine the killer's name and color
	if(byteKiller == INVALID_PLAYER_ID) {
		szKiller = NULL;
		dwKillerColor = 0;
	} else {
		if(pPlayerPool->GetLocalPlayerID() == byteKiller) {
			szKiller = pPlayerPool->GetLocalPlayerName();
			dwKillerColor = pPlayerPool->GetLocalPlayer()->GetPlayerColorAsARGB();
		} else {
			if(pPlayerPool->GetSlotState(byteKiller)) {
				szKiller = pPlayerPool->GetPlayerName(byteKiller);
				dwKillerColor = pPlayerPool->GetAt(byteKiller)->GetPlayerColorAsARGB();
			} else {
				szKiller = NULL;
				dwKillerColor = 0;
			}
		}
	}

	// Determine the killee's name and color
	if(pPlayerPool->GetLocalPlayerID() == byteKillee) {
		szKillee = pPlayerPool->GetLocalPlayerName();
		dwKilleeColor = pPlayerPool->GetLocalPlayer()->GetPlayerColorAsARGB();
	} else {
		if(pPlayerPool->GetSlotState(byteKillee)) {
			szKillee = pPlayerPool->GetPlayerName(byteKillee);
			dwKilleeColor = pPlayerPool->GetAt(byteKillee)->GetPlayerColorAsARGB();
		} else {
			szKillee = NULL;
			dwKilleeColor = 0;
		}
	}

	if(pDeathWindow) {
		pDeathWindow->AddMessage(szKiller,szKillee,dwKillerColor,dwKilleeColor,byteReason);
	}
}

//----------------------------------------------------

void RegisterScriptRPCs(RakClientInterface* pRakClient)
{
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetSpawnInfo);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerTeam);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerSkin);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerPos);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerPosFindZ);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerHealth);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrPutPlayerInVehicle);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrRemovePlayerFromVehicle);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerColor);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrDisplayGameText);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetInterior);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetCameraPos);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetCameraLookAt);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetVehiclePos);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetVehicleZAngle);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrVehicleParams);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetCameraBehindPlayer);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrTogglePlayerControllable);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrPlaySound);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetWorldBounds);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrHaveSomeMoney);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerFacingAngle);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrResetMoney);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrResetPlayerWeapons);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrGivePlayerWeapon);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrRespawnVehicle);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrDeathMessage);
}

//----------------------------------------------------

void UnRegisterScriptRPCs(RakClientInterface* pRakClient)
{
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetSpawnInfo);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerTeam);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerSkin);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerPos);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerPosFindZ);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerHealth);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrPutPlayerInVehicle);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrRemovePlayerFromVehicle);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerColor);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrDisplayGameText);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetInterior);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetCameraPos);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetCameraLookAt);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetVehiclePos);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetVehicleZAngle);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrVehicleParams);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetCameraBehindPlayer);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrTogglePlayerControllable);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrPlaySound);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetWorldBounds);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrHaveSomeMoney);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrSetPlayerFacingAngle);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrResetMoney);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrResetPlayerWeapons);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrGivePlayerWeapon);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrRespawnVehicle);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScrDeathMessage);
}

//----------------------------------------------------
