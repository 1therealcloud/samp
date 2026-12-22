//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: netrpc.cpp,v 1.40 2006/06/02 13:24:20 mike Exp $
//
//----------------------------------------------------------

#include "../main.h"

extern CGame		 *pGame;
extern CChatWindow   *pChatWindow;
extern CCmdWindow	 *pCmdWindow;

using namespace RakNet;
extern CNetGame* pNetGame;

#define REJECT_REASON_BAD_VERSION   1
#define REJECT_REASON_BAD_NICKNAME  2

void ProcessIncommingEvent(BYTE bytePlayerID, int iEventType, DWORD dwParam1, DWORD dwParam2, DWORD dwParam3);

//----------------------------------------------------
// Sent when a client joins the server we're
// currently connected to.

void ServerJoin(PCHAR Data, int iBitLength, PlayerID sender)
{
	CHAR szPlayerName[MAX_PLAYER_NAME+1];
	BYTE bytePlayerID;

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	bsData.Read(bytePlayerID);
	bsData.Read(szPlayerName,MAX_PLAYER_NAME);
	szPlayerName[MAX_PLAYER_NAME] = '\0';

	// Add this client to the player pool.
	pPlayerPool->New(bytePlayerID, szPlayerName);
}

//----------------------------------------------------
// Sent when a client quits the server we're
// currently connected to.

void ServerQuit(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	BYTE bytePlayerID;
	BYTE byteReason;

	bsData.Read(bytePlayerID);
	bsData.Read(byteReason);

	// Delete this client from the player pool.
	pPlayerPool->Delete(bytePlayerID,byteReason);
}

//----------------------------------------------------
// Sent by the server to initialise the game.

void InitGame(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	BYTE byteMyPlayerID;
	BYTE bLanMode;
	BYTE byteStrLen;

	bsData.Read(pNetGame->m_iSpawnsAvailable);
	bsData.Read(byteMyPlayerID);
	bsData.Read(pNetGame->m_byteShowPlayerTags);
	bsData.Read(pNetGame->m_byteShowPlayerMarkers);
	bsData.Read(pNetGame->m_byteWorldTime);
	bsData.Read(bLanMode);

	// Server name
	bsData.Read(byteStrLen);
	bsData.Read(pNetGame->m_szHostName,byteStrLen);
	pNetGame->m_szHostName[byteStrLen] = '\0';

	pPlayerPool->SetLocalPlayerID(byteMyPlayerID);

	if(bLanMode) pNetGame->SetLanMode(TRUE);

	pNetGame->InitGameLogic();
	pNetGame->SetGameState(GAMESTATE_CONNECTED);

	pPlayerPool->GetLocalPlayer()->HandleClassSelection();
}

//----------------------------------------------------

void Chat(PCHAR Data, int iBitLength, PlayerID sender)
{
	BYTE bytePlayerID;
	BYTE byteTextLen;
	CHAR szText[256];

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	bsData.Read(bytePlayerID);
	bsData.Read(byteTextLen);
	bsData.Read(szText,byteTextLen);
	szText[byteTextLen] = '\0';

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(bytePlayerID == pPlayerPool->GetLocalPlayerID()) {
		CLocalPlayer *pLocalPlayer = pPlayerPool->GetLocalPlayer();
		pChatWindow->AddChatMessage(pPlayerPool->GetLocalPlayerName(),
			pLocalPlayer->GetPlayerColorAsARGB(),szText);
	} else {
		CRemotePlayer *pRemotePlayer = pPlayerPool->GetAt(bytePlayerID);
		if(pRemotePlayer) {
			pRemotePlayer->Say((unsigned char *)szText);
		}
	}
}

//----------------------------------------------------

void Privmsg(PCHAR Data, int iBitLength, PlayerID sender)
{
	BYTE bytePlayerID;
	BYTE byteTextLen;
	CHAR szText[256];
	BYTE byteToPlayerID;
	CHAR szStr[256];

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	bsData.Read(bytePlayerID);
	bsData.Read(byteToPlayerID);
	bsData.Read(byteTextLen);
	bsData.Read(szText,byteTextLen);
	szText[byteTextLen] = '\0';

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(bytePlayerID == pPlayerPool->GetLocalPlayerID()) {
		sprintf(szStr,"PM sent to %s.",pPlayerPool->GetPlayerName(byteToPlayerID));
		pChatWindow->AddClientMessage(0xFFDC181A,szStr);
	} else {
		CRemotePlayer *pRemotePlayer = pPlayerPool->GetAt(bytePlayerID);
		if(pRemotePlayer) {
			pRemotePlayer->Privmsg(szText);
		}
	}
}

//----------------------------------------------------

void TeamPrivmsg(PCHAR Data, int iBitLength, PlayerID sender)
{
	BYTE bytePlayerID;
	BYTE byteTextLen;
	CHAR szText[256];

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	bsData.Read(bytePlayerID);
	bsData.Read(byteTextLen);
	bsData.Read(szText,byteTextLen);
	szText[byteTextLen] = '\0';

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(bytePlayerID == pPlayerPool->GetLocalPlayerID()) {
		pChatWindow->AddClientMessage(0xFFDC181A,"Team PM sent.");
	} else {
		CRemotePlayer *pRemotePlayer = pPlayerPool->GetAt(bytePlayerID);
		if(pRemotePlayer) {
			pRemotePlayer->TeamPrivmsg(szText);
		}
	}
}

//----------------------------------------------------
// Reply to our class request from the server.

void RequestClass(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE byteRequestOutcome=0;
	PLAYER_SPAWN_INFO SpawnInfo;
	CLocalPlayer *pPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();

	bsData.Read(byteRequestOutcome);
	bsData.Read((PCHAR)&SpawnInfo,sizeof(PLAYER_SPAWN_INFO));

	if(byteRequestOutcome) {
		pPlayer->SetSpawnInfo(&SpawnInfo);
		pPlayer->HandleClassSelectionOutcome(TRUE);
	}
	else {
		pPlayer->HandleClassSelectionOutcome(FALSE);
	}
}

//----------------------------------------------------
// Reply to our spawn request from the server.

void RequestSpawn(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	pPlayerPool->GetLocalPlayer()->Spawn();
}

//----------------------------------------------------
// Remote client is spawning their player.

void Spawn(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	BYTE bytePlayerID=0;
	BYTE byteTeam=0;
	int iSkin=0;
	VECTOR vecPos;
	float fRotation=0;
	DWORD dwColor=0;

	bsData.Read(bytePlayerID);
	bsData.Read(byteTeam);
	bsData.Read(iSkin);
	bsData.Read(vecPos.X);
	bsData.Read(vecPos.Y);
	bsData.Read(vecPos.Z);
	bsData.Read(fRotation);
	bsData.Read(dwColor);

	CRemotePlayer *pRemotePlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);

	if(pRemotePlayer) {
		pRemotePlayer->Spawn(byteTeam,iSkin,&vecPos,fRotation,dwColor);
	}
}

//----------------------------------------------------
// Remote client has died.

void Death(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE bytePlayerID=0;

	bsData.Read(bytePlayerID);

	CRemotePlayer *pRemotePlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);

	if(pRemotePlayer) {
		pRemotePlayer->HandleDeath();
	}
}

//----------------------------------------------------
// Remote client is trying to enter vehicle gracefully.

void EnterVehicle(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE bytePlayerID=0;
	BYTE byteVehicleID=0;
	BYTE bytePassenger=0;
	BOOL bPassenger=FALSE;

	bsData.Read(bytePlayerID);
	bsData.Read(byteVehicleID);
	bsData.Read(bytePassenger);

	if(bytePassenger) bPassenger = TRUE;

	CRemotePlayer *pRemotePlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);

	if(pRemotePlayer) {
		pRemotePlayer->EnterVehicle(byteVehicleID,bPassenger);
	}
}

//----------------------------------------------------
// Remote client is trying to exit vehicle gracefully.

void ExitVehicle(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE bytePlayerID=0;
	BYTE byteVehicleID=0;

	bsData.Read(bytePlayerID);
	bsData.Read(byteVehicleID);

	CRemotePlayer *pRemotePlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);

	if(pRemotePlayer) {
		pRemotePlayer->ExitVehicle();
	}
}

//----------------------------------------------------
// Add this vehicle to the vehicle pool.

void VehicleSpawn(PCHAR Data, int iBitLength, PlayerID sender)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE byteVehicleID=0;
	int iVehicleType;
	VECTOR vecPos;
	float fRotation;
	int iColor1;
	int iColor2;
	float fHealth;
	VECTOR vecSpawnPos;
	float fSpawnRotation;
	int iRespawnDelay;

	bsData.Read(byteVehicleID);
	bsData.Read(iVehicleType);
	bsData.Read(vecPos.X);
	bsData.Read(vecPos.Y);
	bsData.Read(vecPos.Z);
	bsData.Read(fRotation);
	bsData.Read(iColor1);
	bsData.Read(iColor2);
	bsData.Read(fHealth);
	bsData.Read(vecSpawnPos.X);
	bsData.Read(vecSpawnPos.Y);
	bsData.Read(vecSpawnPos.Z);
	bsData.Read(fSpawnRotation);
	bsData.Read(iRespawnDelay);

	pVehiclePool->New(byteVehicleID,iVehicleType,
		&vecPos,fRotation,iColor1,iColor2,&vecSpawnPos,fSpawnRotation,iRespawnDelay);
}

//----------------------------------------------------

void SetCheckpoint(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	float fX,fY,fZ,fSize;

	bsData.Read(fX);
	bsData.Read(fY);
	bsData.Read(fZ);
	bsData.Read(fSize);

	VECTOR pos, extent;

	pos.X = fX;
	pos.Y = fY;
	pos.Z = fZ;
	extent.X = fSize;
	extent.Y = fSize;
	extent.Z = fSize;

	pGame->SetCheckpointInformation(&pos,&extent);
	pGame->ToggleCheckpoints(TRUE);
}

//----------------------------------------------------

void DisableCheckpoint(PCHAR Data, int iBitLength, PlayerID sender)
{
	pGame->ToggleCheckpoints(FALSE);
}

//----------------------------------------------------

void UpdateScoresPingsIPs(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	BYTE bytePlayerId;
	int iPlayerScore;
	DWORD dwPlayerPing;
	DWORD dwPlayerIP;

	for(BYTE i=0; i<(iBitLength/8)/9; i++)
	{
		bsData.Read(bytePlayerId);
		bsData.Read(iPlayerScore);
		bsData.Read(dwPlayerPing);
		bsData.Read(dwPlayerIP);

		pPlayerPool->UpdateScore(bytePlayerId, iPlayerScore);
		pPlayerPool->UpdatePing(bytePlayerId, dwPlayerPing);
		pPlayerPool->UpdateIPAddress(bytePlayerId, dwPlayerIP);
	}
}

//----------------------------------------------------

void GameModeRestart(PCHAR Data, int iBitLength, PlayerID sender)
{
	pNetGame->ShutdownForGameModeRestart();
}

//----------------------------------------------------

void ConnectionRejected(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE byteRejectReason;

	bsData.Read(byteRejectReason);

	if(byteRejectReason==REJECT_REASON_BAD_VERSION) {
		pChatWindow->AddInfoMessage("CONNECTION REJECTED");
		pChatWindow->AddInfoMessage("YOU'RE USING AN INCORRECT VERSION!");
	}
	else if(byteRejectReason==REJECT_REASON_BAD_NICKNAME)
	{
		pChatWindow->AddInfoMessage("CONNECTION REJECTED");
		pChatWindow->AddInfoMessage("YOUR NICKNAME IS INVALID");
	}

	pNetGame->GetRakClient()->Disconnect(500);
}

//----------------------------------------------------

void ClientMessage(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	DWORD dwStrLen, dwColor;

	bsData.Read(dwColor);
	bsData.Read(dwStrLen);
	char* szMsg = (char*)malloc(dwStrLen+1);
	bsData.Read(szMsg, dwStrLen);
	szMsg[dwStrLen] = 0;

	pChatWindow->AddClientMessage(dwColor, szMsg);

	free(szMsg);
}

//----------------------------------------------------

void WorldTime(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE byteWorldTime;

	bsData.Read(byteWorldTime);
	pNetGame->m_byteWorldTime = byteWorldTime;
}

//----------------------------------------------------

void Pickup(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	int iModel;
	int iType;
	float fX, fY, fZ;

	bsData.Read(iModel);
	bsData.Read(iType);
	bsData.Read(fX);
	bsData.Read(fY);
	bsData.Read(fZ);

	pGame->CreatePickup(iModel, iType, fX, fY, fZ);
}

//----------------------------------------------------

void ScmEvent(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	BYTE bytePlayerID;
	int iEvent;
	DWORD dwParam1, dwParam2, dwParam3;

	bsData.Read(bytePlayerID);
	bsData.Read(iEvent);
	bsData.Read(dwParam1);
	bsData.Read(dwParam2);
	bsData.Read(dwParam3);

	ProcessIncommingEvent(bytePlayerID,iEvent,dwParam1,dwParam2,dwParam3);
}

//----------------------------------------------------

void RegisterRPCs(RakClientInterface * pRakClient)
{
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ServerJoin);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ServerQuit);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, InitGame);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Chat);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Privmsg);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, TeamPrivmsg);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, RequestClass);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, RequestSpawn);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Spawn);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Death);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, EnterVehicle);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ExitVehicle);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, VehicleSpawn);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, SetCheckpoint);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, DisableCheckpoint);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, UpdateScoresPingsIPs);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, GameModeRestart);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ConnectionRejected);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ClientMessage);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, WorldTime);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Pickup);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScmEvent);
}

//----------------------------------------------------

void UnRegisterRPCs(RakClientInterface * pRakClient)
{
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ServerJoin);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ServerQuit);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, InitGame);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Chat);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Privmsg);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, TeamPrivmsg);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, RequestClass);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, RequestSpawn);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Spawn);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Death);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, EnterVehicle);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ExitVehicle);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, VehicleSpawn);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, SetCheckpoint);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, DisableCheckpoint);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, UpdateScoresPingsIPs);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, GameModeRestart);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ConnectionRejected);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ClientMessage);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, WorldTime);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, Pickup);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakClient, ScmEvent);
}

//----------------------------------------------------
