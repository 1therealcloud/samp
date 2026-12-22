#include "main.h"

extern CNetGame *pNetGame;

RakServerInterface		*pRak=0;

#define REJECT_REASON_BAD_VERSION	1
#define REJECT_REASON_BAD_NICKNAME	2

void FilterInvalidNickChars(char *szString);

//----------------------------------------------------
// Sent by a client who's wishing to join us in our
// multiplayer-like activities.

void ClientJoin(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	RakNet::BitStream bsReject;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	CPickupPool *pPickupPool = pNetGame->GetPickupPool();

	CHAR szPlayerName[256];
	BYTE bytePlayerID;
	int  iVersion;
	BYTE byteNickLen;
	BYTE byteRejectReason;

	bsData.Read(iVersion);

	if(iVersion != NETGAME_VERSION) {
		byteRejectReason = REJECT_REASON_BAD_VERSION;
		bsReject.Write(byteRejectReason);
		pRak->RPC("ConnectionRejected",&bsReject,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
		return;
	}

	bsData.Read(byteNickLen);
	bsData.Read(szPlayerName,byteNickLen);
	szPlayerName[byteNickLen] = '\0';

	FilterInvalidNickChars(szPlayerName);
	byteNickLen = strlen(szPlayerName);

	if(byteNickLen==0 || byteNickLen > 16 || pPlayerPool->IsNickInUse(szPlayerName)) {
		byteRejectReason = REJECT_REASON_BAD_NICKNAME;
		bsReject.Write(byteRejectReason);
		pRak->RPC("ConnectionRejected",&bsReject,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
		return;
	}

	bytePlayerID = pRak->GetIndexFromPlayerID(sender);

	// Add this client to the player pool.
	pPlayerPool->New(bytePlayerID, szPlayerName);

	if(pNetGame->GetGameState() == GAMESTATE_RUNNING)
	{
		pVehiclePool->InitForPlayer(bytePlayerID);
		pPickupPool->InitForPlayer(bytePlayerID);
		pNetGame->InitGameForPlayer(bytePlayerID);
		pPlayerPool->InitPlayersForPlayer(bytePlayerID);
		pPlayerPool->InitSpawnsForPlayer(bytePlayerID);
	}
	else if(pNetGame->GetGameState() == GAMESTATE_RESTARTING)
	{
		pNetGame->InitGameForPlayer(bytePlayerID);
		pPlayerPool->InitPlayersForPlayer(bytePlayerID);

		RakNet::BitStream bs;
		pRak->RPC("GameModeRestart",&bs,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
	}
}

//----------------------------------------------------
// Sent by client with global chat text

void Chat(PCHAR Data, int iBitLength, PlayerID sender)
{
	char szText[256];

	BYTE byteTextLen;

	CPlayerPool *pPool = pNetGame->GetPlayerPool();

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	bsData.Read(byteTextLen);
	bsData.Read(szText,byteTextLen);
	szText[byteTextLen] = '\0';

	if (!pPool->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;	

	logprintf("[%s]: %s",
		pPool->GetPlayerName(pRak->GetIndexFromPlayerID(sender)),
		szText);

	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	
	if (pPlayer)
	{	
		// Send OnPlayerText callback to the GameMode script.
		pNetGame->GetFilterScripts()->OnPlayerText((cell)bytePlayerID, szText);
		if (pGameMode)
		{
			// Comment by spookie:
			//   The CPlayer::Say() call has moved to CGameMode::OnPlayerText(),
			//   when a gamemode is available. This is due to filter scripts.
			pGameMode->OnPlayerText((cell)bytePlayerID, szText);
		} else {
			// No pGameMode
			pPlayer->Say(szText,byteTextLen);
		}
	}
}

//----------------------------------------------------
// Sent by client with private message text

void Privmsg(PCHAR Data, int iBitLength, PlayerID sender)
{
	BYTE byteToPlayerID;
	char szText[256];

	BYTE byteTextLen;
	CPlayerPool *pPool = pNetGame->GetPlayerPool();

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	bsData.Read(byteToPlayerID);
	bsData.Read(byteTextLen);
	bsData.Read(szText,byteTextLen);
	szText[byteTextLen] = '\0';

	if (!pPool->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;

	logprintf("[%s to %s]: %s",
		pPool->GetPlayerName(pRak->GetIndexFromPlayerID(sender)),
		pPool->GetPlayerName(byteToPlayerID),
		szText);

	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	
	if (pPlayer)
	{	
		 pNetGame->GetFilterScripts()->OnPlayerPrivmsg((cell)bytePlayerID, (cell)byteToPlayerID, szText);
		// Send OnPlayerText callback to the GameMode script.
		if (pGameMode)
		{
			pGameMode->OnPlayerPrivmsg((cell)bytePlayerID, (cell)byteToPlayerID, szText);
		} else {
			// No pGameMode
			pPlayer->Privmsg(byteToPlayerID, szText,byteTextLen);
		}	
	}
}

//----------------------------------------------------
// Sent by client with team chat text

void TeamPrivmsg(PCHAR Data, int iBitLength, PlayerID sender)
{
	char szText[256];
	BYTE byteTextLen;

	CPlayerPool *pPool = pNetGame->GetPlayerPool();

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	bsData.Read(byteTextLen);
	bsData.Read(szText,byteTextLen);
	szText[byteTextLen] = '\0';

	if(!pPool->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;
	
	if(pPool->GetAt(pRak->GetIndexFromPlayerID(sender))->GetTeam() == NO_TEAM) {
		pNetGame->SendClientMessage(sender, 0xDC181AFF, "You are not on a team!");
		return;
	}

	logprintf("[%s to team]: %s",
		pPool->GetPlayerName(pRak->GetIndexFromPlayerID(sender)),
		szText);

	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	
	if (pPlayer)
	{	
		pNetGame->GetFilterScripts()->OnPlayerTeamPrivmsg((cell)bytePlayerID, szText);
		// Send OnPlayerText callback to the GameMode script.
		if (pGameMode)
		{
			pGameMode->OnPlayerTeamPrivmsg((cell)bytePlayerID, szText);
		} else {
			// No pGameMode
			pPlayer->TeamPrivmsg(szText,byteTextLen);
		}	
	}
}

//----------------------------------------------------
// Sent by client who wishes to request a class from
// the gamelogic handler.

void RequestClass(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;
	
	int iRequestedClass = 1;
	BYTE byteRequestOutcome = 0;
	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);
	bsData.Read(iRequestedClass);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);
	if (pPlayer && (iRequestedClass <= (pNetGame->m_iSpawnsAvailable - 1)))
	{
		pPlayer->SetSpawnInfo(&pNetGame->m_AvailableSpawns[iRequestedClass]);
		//logprintf("SetSpawnInfo - iSkin = %d", pNetGame->m_AvailableSpawns[iRequestedClass].iSkin);
	}

	pNetGame->GetFilterScripts()->OnPlayerRequestClass((cell)bytePlayerID, (cell)iRequestedClass);
	byteRequestOutcome = 1;
	if (pNetGame->GetGameMode()) {
		byteRequestOutcome = pNetGame->GetGameMode()->OnPlayerRequestClass((cell)bytePlayerID, (cell)iRequestedClass);
	}
	
	RakNet::BitStream bsSpawnRequestReply;
	PLAYER_SPAWN_INFO *pSpawnInfo = pPlayer->GetSpawnInfo();

	bsSpawnRequestReply.Write(byteRequestOutcome);
	bsSpawnRequestReply.Write((PCHAR)pSpawnInfo,sizeof(PLAYER_SPAWN_INFO));
	pRak->RPC("RequestClass",&bsSpawnRequestReply,HIGH_PRIORITY,RELIABLE,0,sender,false, false);
}

//----------------------------------------------------
// Client wants to spawn

void RequestSpawn(PCHAR Data, int iBitLength, PlayerID sender)
{
	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;

	pNetGame->GetFilterScripts()->OnPlayerRequestSpawn((cell)bytePlayerID);
	if (pNetGame->GetGameMode()) {
		if (!pNetGame->GetGameMode()->OnPlayerRequestSpawn((cell)bytePlayerID)) return;
	}

	RakNet::BitStream bsSpawnRequestReply;
	pRak->RPC("RequestSpawn",&bsSpawnRequestReply,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
}


//----------------------------------------------------
// Sent by client when they're spawning/respawning.

void Spawn(PCHAR Data, int iBitLength, PlayerID sender)
{
	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	
	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);
	if(!pNetGame->GetPlayerPool()->GetSlotState(bytePlayerID)) return;
	CPlayer	*pPlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);

	pPlayer->Spawn();
}

//----------------------------------------------------
// Sent by client when they die.

void Death(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);
	if(!pNetGame->GetPlayerPool()->GetSlotState(bytePlayerID)) return;
	CPlayer	*pPlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);

	BYTE byteDeathReason;
	BYTE byteWhoWasResponsible;

	bsData.Read(byteDeathReason);
	bsData.Read(byteWhoWasResponsible);

	if(pPlayer) {
		pPlayer->HandleDeath(byteDeathReason,byteWhoWasResponsible);
	}
}

//----------------------------------------------------
// Sent by client when they want to enter a
// vehicle gracefully.

void EnterVehicle(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;

	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);
	CPlayer	*pPlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);
	
	BYTE byteVehicleID=0;
	BYTE bytePassenger=0;

	bsData.Read(byteVehicleID);
	bsData.Read(bytePassenger);

	if(pPlayer) {
		if(byteVehicleID == 0xFF) {
			pNetGame->KickPlayer(bytePlayerID);
			return;
		}
		pPlayer->EnterVehicle(byteVehicleID,bytePassenger);
	}

	//logprintf("%u enters vehicle %u",bytePlayerID,byteVehicleID);
}

//----------------------------------------------------
// Sent by client when they want to exit a
// vehicle gracefully.

void ExitVehicle(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;

	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);
	CPlayer	*pPlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);

	BYTE byteVehicleID;
	bsData.Read(byteVehicleID);
	
	if(pPlayer) {
		if(byteVehicleID == 0xFF) {
			pNetGame->KickPlayer(bytePlayerID);
			return;
		}
		pPlayer->ExitVehicle(byteVehicleID);
	}

	// HACK by spookie - this gonna cause probs, or are they defo out of the car now?
	// comment by kyeman - No they're not, it's just an advisory for the anims.
	//pNetGame->GetVehiclePool()->GetAt(byteVehicleID)->m_byteDriverID = INVALID_ID;

	//logprintf("%u exits vehicle %u",bytePlayerID,byteVehicleID);
}

//----------------------------------------------------

void ServerCommand(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	BYTE bytePlayerID = pRak->GetIndexFromPlayerID(sender);

	int iStrLen;
	bsData.Read(iStrLen);

	char* szCommand = new char[iStrLen+1];
	bsData.Read(szCommand, iStrLen);
	szCommand[iStrLen] = 0;

	if (!pNetGame->GetFilterScripts()->OnPlayerCommandText(bytePlayerID, szCommand))
	{
		if (pNetGame->GetGameMode())
		{
			if (!pNetGame->GetGameMode()->OnPlayerCommandText(bytePlayerID, szCommand))
			{
				pNetGame->SendClientMessage(sender, 0xFFFFFFFF, "SERVER: Unknown command.");
			}
		}
	}
}

//----------------------------------------------------

void UpdateScoresPingsIPs(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	RakNet::BitStream bsParams;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	BYTE bytePlayerId = pRak->GetIndexFromPlayerID(sender);

	if(!pPlayerPool->GetSlotState(bytePlayerId)) return;

	for (BYTE i=0; i<MAX_PLAYERS; i++)
	{
		if (pPlayerPool->GetSlotState(i))
		{
			bsParams.Write(i);
			bsParams.Write((DWORD)pPlayerPool->GetPlayerScore(i));
			bsParams.Write((DWORD)pRak->GetLastPing(pRak->GetPlayerIDFromIndex(i)));
			bsParams.Write((DWORD)0);
		}
	}

	pRak->RPC("UpdateScoresPingsIPs", &bsParams, HIGH_PRIORITY, RELIABLE, 0, sender, false, false);
}

//----------------------------------------------------

void SetInteriorId(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	int iInteriorId;
	bsData.Read(iInteriorId);

	CPlayerPool* pPlayerPool = pNetGame->GetPlayerPool();
	BYTE bytePlayerId = pRak->GetIndexFromPlayerID(sender);

	if (pPlayerPool->GetSlotState(bytePlayerId))
	{
		pPlayerPool->GetAt(bytePlayerId)->m_iInteriorId = iInteriorId;
	}
}

//----------------------------------------------------

void ScmEvent(PCHAR Data, int iBitLength, PlayerID sender)
{
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	RakNet::BitStream bsSend;
	BYTE bytePlayerID;
	int iEvent;
	DWORD dwParams1;
	DWORD dwParams2;
	DWORD dwParams3;

	bytePlayerID = pNetGame->GetRakServer()->GetIndexFromPlayerID(sender);
	bsData.Read(iEvent);
	bsData.Read(dwParams1);
	bsData.Read(dwParams2);
	bsData.Read(dwParams3);

	bsSend.Write(bytePlayerID);
	bsSend.Write(iEvent);
	bsSend.Write(dwParams1);
	bsSend.Write(dwParams2);
	bsSend.Write(dwParams3);

	pRak->RPC("ScmEvent",&bsSend,HIGH_PRIORITY,RELIABLE,0,sender,true,false);
}

//----------------------------------------------------

void RegisterRPCs(RakServerInterface * pRakServer)
{
	pRak = pRakServer;

	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, ClientJoin);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, Chat);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, Privmsg);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, TeamPrivmsg);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, RequestClass);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, RequestSpawn);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, Spawn);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, Death);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, EnterVehicle);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, ExitVehicle);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, ServerCommand);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, UpdateScoresPingsIPs);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, SetInteriorId);
	REGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, ScmEvent);
}

//----------------------------------------------------

void UnRegisterRPCs(RakServerInterface * pRakServer)
{
	pRak = 0;

	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, ClientJoin);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, Chat);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, Privmsg);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, TeamPrivmsg);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, RequestClass);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, RequestSpawn);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, Spawn);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, Death);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, EnterVehicle);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, ExitVehicle);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, ServerCommand);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, UpdateScoresPingsIPs);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, SetInteriorId);
	UNREGISTER_AS_REMOTE_PROCEDURE_CALL(pRakServer, ScmEvent);
}

//----------------------------------------------------
