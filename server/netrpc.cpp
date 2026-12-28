/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: netrpc.cpp,v 1.52 2006/06/02 13:24:21 mike Exp $

*/

#include "main.h"

// ttmath asserts are compiled in, as in the client's auth.cpp
#define TTMATH_DEBUG
#include <ttmath.h>

#include "artwork.h"
#include "runutil.h"
#include "../raknet/GetTime.h"

extern CNetGame *pNetGame;
extern CArtwork *pArtwork;

RakServerInterface		*pRak=0;

#define REJECT_REASON_BAD_VERSION	1
#define REJECT_REASON_BAD_NICKNAME	2
#define REJECT_REASON_BAD_MOD		3
#define REJECT_REASON_BAD_PLAYERID	4

#define AUTH_TYPE_PLAYER			1
#define AUTH_TYPE_NPC				2

// serials the server takes are multiples of this
#define SERIAL_DIVISOR				0x3E9

extern unsigned int _uiRndSrvChallenge;

//----------------------------------------------------
// Sent by a client who's wishing to join us in our
// multiplayer-like activities.

// 0x49cea0
void ClientJoin(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;
	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,iBitLength/8,false);
	RakNet::BitStream bsReject;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	unsigned int uiChallengeResponse=0;
	CHAR szPlayerName[257];
	CHAR szSerial[257];
	CHAR szVersion[257];

	memset(szPlayerName,0,256);

	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	PlayerID MyPlayerID = pRak->GetPlayerIDFromIndex(playerid);
	int  iVersion;
	BYTE byteMod;
	BYTE byteNickLen;
	BYTE byteSerialLen = 0;
	BYTE byteVersionLen;
	BYTE byteRejectReason;

	memset(szSerial,0,256);
	byteVersionLen = 0;
	memset(szVersion,0,256);

	bsData.Read(iVersion);
	bsData.Read(byteMod);
	bsData.Read(byteNickLen);
	bsData.Read(szPlayerName,byteNickLen);
	szPlayerName[byteNickLen] = '\0';
	bsData.Read(uiChallengeResponse);
	bsData.Read(byteSerialLen);

	if(byteSerialLen == 0) {
		in_addr in;
		in.s_addr = sender.binaryAddress;
		logprintf("(0) Invalid client connecting from %s",inet_ntoa(in));
		pRak->Kick(MyPlayerID);
		return;
	}

	RakPeer::RemoteSystemStruct *pRemoteSystem = pRak->GetRemoteSystemFromPlayerID(sender);
	if(!pRemoteSystem || pRemoteSystem->remoteStateBytes[1] != AUTH_TYPE_PLAYER) {
		in_addr in;
		in.s_addr = sender.binaryAddress;
		logprintf("(1) Invalid client connecting from %s",inet_ntoa(in));
		pRak->Kick(sender);
		return;
	}

	bsData.Read(szSerial,byteSerialLen);
	szSerial[byteSerialLen] = '\0';

	if(bsData.GetNumberOfUnreadBits() > 0) {
		bsData.Read(byteVersionLen);
		if(byteVersionLen > 24) {
			in_addr in;
			in.s_addr = sender.binaryAddress;
			logprintf("Invalid client connecting from %s",inet_ntoa(in));
			pRak->Kick(MyPlayerID);
			return;
		}
	} else {
		byteVersionLen = 0;
	}

	if(byteVersionLen == 0) {
		strcpy(szVersion,"unknown");
	} else {
		bsData.Read(szVersion,byteVersionLen);
		szVersion[byteVersionLen] = '\0';
	}

	if(UNASSIGNED_PLAYER_ID == MyPlayerID) {
		in_addr in;
		in.s_addr = sender.binaryAddress;
		logprintf("Invalid client connecting from %s",inet_ntoa(in));
		pRak->Kick(MyPlayerID);
		return;
	}

	if(pPlayerPool->GetSlotState(playerid)) {
		logprintf("Player slot (%u) is taken. Kicking %s.",playerid,sender.ToString());
		pNetGame->KickPlayer(playerid);
		return;
	}

	if(!pRak->IsActivePlayerID(sender) || playerid > MAX_PLAYERS) {
		byteRejectReason = REJECT_REASON_BAD_PLAYERID;
		bsReject.Write(byteRejectReason);
		pRak->RPCDirect(RPC_ConnectionRejected,&bsReject,HIGH_PRIORITY,UNRELIABLE,0,sender,false,false,UNASSIGNED_NETWORK_ID,0);
		pRak->Kick(sender);
		return;
	}

	if(iVersion != NETGAME_VERSION || _uiRndSrvChallenge != (uiChallengeResponse ^ NETGAME_VERSION)) {
		byteRejectReason = REJECT_REASON_BAD_VERSION;
		bsReject.Write(byteRejectReason);
		pRak->RPCDirect(RPC_ConnectionRejected,&bsReject,HIGH_PRIORITY,UNRELIABLE,0,sender,false,false,UNASSIGNED_NETWORK_ID,0);
		pRak->Kick(sender);
		return;
	}

	if(byteMod != (BYTE)pNetGame->m_bInstagib) {
		byteRejectReason = REJECT_REASON_BAD_MOD;
		bsReject.Write(byteRejectReason);
		pRak->RPCDirect(RPC_ConnectionRejected,&bsReject,HIGH_PRIORITY,UNRELIABLE,0,sender,false,false,UNASSIGNED_NETWORK_ID,0);
		pRak->Kick(sender);
		return;
	}

	if(strlen(szPlayerName) != byteNickLen || ContainsInvalidNickChars(szPlayerName) ||
		byteNickLen < 3 || byteNickLen > 20 || pPlayerPool->IsNickInUse(szPlayerName)) {
		byteRejectReason = REJECT_REASON_BAD_NICKNAME;
		bsReject.Write(byteRejectReason);
		pRak->RPCDirect(RPC_ConnectionRejected,&bsReject,HIGH_PRIORITY,UNRELIABLE,0,sender,false,false,UNASSIGNED_NETWORK_ID,0);
		pRak->Kick(sender);
		return;
	}

	ttmath::UInt<100> uiSerial;
	ttmath::uint uiRemainder = 0;
	uiSerial.FromString(szSerial,16);
	uiSerial.DivInt(SERIAL_DIVISOR,&uiRemainder);

	if(uiRemainder != 0 || uiSerial.ToString(16).size() > 40 || uiSerial.ToString(16).size() <= 1) {
		in_addr in;
		in.s_addr = sender.binaryAddress;
		logprintf("Invalid client connecting from %s",inet_ntoa(in));
		pRak->Kick(MyPlayerID);
		return;
	}

	// Add this client to the player pool.
	if(!pPlayerPool->New(playerid,szPlayerName,(PCHAR)uiSerial.ToString(16).c_str(),szVersion,FALSE)) {
		pRak->Kick(sender);
		return;
	}

	pRemoteSystem = pRak->GetRemoteSystemFromPlayerID(MyPlayerID);
	if(pRemoteSystem) {
		pRemoteSystem->remoteStateBytes[2] = 1;
		pNetGame->ProcessClientJoin(playerid);
	}
}

//----------------------------------------------------
// Sent by an npc who wants to join

// 0x497ef0
void NPCJoin(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;
	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	RakNet::BitStream bsReject;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	unsigned int uiChallengeResponse=0;
	int iMaxNPC = pConsole->GetIntVariable("maxnpc");
	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	PlayerID MyPlayerID = pRak->GetPlayerIDFromIndex(playerid);
	CHAR szPlayerName[256];
	int  iVersion;
	BYTE byteMod;
	BYTE byteNickLen;
	BYTE byteRejectReason;

	memset(szPlayerName,0,256);

	bsData.Read(iVersion);
	bsData.Read(byteMod);
	bsData.Read(byteNickLen);
	bsData.Read(szPlayerName,byteNickLen);
	szPlayerName[byteNickLen] = '\0';
	bsData.Read(uiChallengeResponse);

	if(UNASSIGNED_PLAYER_ID == MyPlayerID) {
		logprintf("[connection:npc:error] (0) bad player ID (%s)",sender.ToString());
		return;
	}

	if(!pRak->IsActivePlayerID(sender) || playerid > MAX_PLAYERS) {
		byteRejectReason = REJECT_REASON_BAD_PLAYERID;
		bsReject.Write(byteRejectReason);
		pRak->RPC(RPC_ConnectionRejected,&bsReject,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
		pRak->Kick(sender);
		logprintf("[connection:npc:error] (1) bad player ID (%s)",sender.ToString());
		return;
	}

	RakPeer::RemoteSystemStruct *pRemoteSystem = pRak->GetRemoteSystemFromPlayerID(sender);
	if(!pRemoteSystem || pRemoteSystem->remoteStateBytes[1] != AUTH_TYPE_NPC) {
		logprintf("[connection:npc:error] (2) invalid client connecting from %s",sender.ToString());
		pRak->Kick(sender);
		return;
	}

	if(pPlayerPool->GetNPCCount() >= iMaxNPC) {
		byteRejectReason = REJECT_REASON_BAD_PLAYERID;
		bsReject.Write(byteRejectReason);
		pRak->RPC(RPC_ConnectionRejected,&bsReject,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
		pRak->Kick(sender);
		return;
	}

	if(iVersion != NETGAME_VERSION || _uiRndSrvChallenge != (uiChallengeResponse ^ NETGAME_VERSION)) {
		byteRejectReason = REJECT_REASON_BAD_VERSION;
		bsReject.Write(byteRejectReason);
		pRak->RPC(RPC_ConnectionRejected,&bsReject,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
		pRak->Kick(sender);
		return;
	}

	if(byteMod != (BYTE)pNetGame->m_bInstagib) {
		byteRejectReason = REJECT_REASON_BAD_MOD;
		bsReject.Write(byteRejectReason);
		pRak->RPC(RPC_ConnectionRejected,&bsReject,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
		pRak->Kick(sender);
		return;
	}

	if(ContainsInvalidNickChars(szPlayerName) ||
		byteNickLen < 3 || byteNickLen > 24 || pPlayerPool->IsNickInUse(szPlayerName)) {
		byteRejectReason = REJECT_REASON_BAD_NICKNAME;
		bsReject.Write(byteRejectReason);
		pRak->RPC(RPC_ConnectionRejected,&bsReject,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
		pRak->Kick(sender);
		return;
	}

	// Add this client to the player pool.
	if(!pPlayerPool->New(playerid,szPlayerName,NULL,NULL,TRUE)) {
		pRak->Kick(sender);
		return;
	}

	pRemoteSystem = pRak->GetRemoteSystemFromPlayerID(MyPlayerID);
	if(pRemoteSystem) {
		pRemoteSystem->remoteStateBytes[2] = 1;
		pNetGame->ProcessClientJoin(playerid);
	}
}

//----------------------------------------------------
// Sent by client with global chat text

// 0x498340
void Chat(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;
	PlayerID sender = rpcParams->sender;
	unsigned char szText[256];
	memset(szText,0,256);

	BYTE byteTextLen;

	CPlayerPool *pPool = pNetGame->GetPlayerPool();

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	bsData.Read(byteTextLen);

	if(byteTextLen > MAX_CMD_INPUT) return;

	bsData.Read((char *)szText,byteTextLen);
	szText[byteTextLen] = '\0';

	if(!pPool->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;
	if(!pPool->IsAuthenticated(pRak->GetIndexFromPlayerID(sender))) return;

	ReplaceBadChars((char *)szText);

	if(pConsole && pConsole->GetIntVariable("chatlogging")) {
		logprintf("[chat] [%s]: %s",
			pPool->GetPlayerName(pRak->GetIndexFromPlayerID(sender)),
			szText);
	}

	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(playerid);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	
	if(pPlayer)
	{	
		// Send OnPlayerText callback to the GameMode script.
		if(pNetGame->GetFilterScripts()->OnPlayerText((cell)playerid, szText)) {
			if(pGameMode)
			{
				// Comment by spookie:
				//   The CPlayer::Say() call has moved to CGameMode::OnPlayerText(),
				//   when a gamemode is available. This is due to filter scripts.
				pGameMode->OnPlayerText((cell)playerid, szText);
			} else {
				// No pGameMode
				pPlayer->Say(szText,byteTextLen);
			}
		}
	}
}

//----------------------------------------------------
// Sent by client who wishes to request a class from
// the gamelogic handler.

// 0x498560
void RequestClass(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;
	
	unsigned int uiRequestedClass = 1;
	BYTE byteRequestOutcome = 0;
	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	bsData.Read(uiRequestedClass);

	if(uiRequestedClass >= MAX_SPAWNS) return;
    
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(playerid);
	if(pPlayer && (uiRequestedClass <= (pNetGame->m_iSpawnsAvailable - 1)))
	{
		pPlayer->SetSpawnInfo(&pNetGame->m_AvailableSpawns[uiRequestedClass]);
	}

	pNetGame->GetFilterScripts()->OnPlayerRequestClass((cell)playerid, (cell)uiRequestedClass);
	byteRequestOutcome = 1;
	if(pNetGame->GetGameMode()) {
		byteRequestOutcome = pNetGame->GetGameMode()->OnPlayerRequestClass((cell)playerid, (cell)uiRequestedClass);
	}
	
	RakNet::BitStream bsSpawnRequestReply;
	PLAYER_SPAWN_INFO *pSpawnInfo = pPlayer->GetSpawnInfo();

	bsSpawnRequestReply.Write(byteRequestOutcome);
	bsSpawnRequestReply.Write((PCHAR)pSpawnInfo,sizeof(PLAYER_SPAWN_INFO));
	pRak->RPC(RPC_RequestClass,&bsSpawnRequestReply,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
}

//----------------------------------------------------
// Client wants to spawn

// 0x498780
void RequestSpawn(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	BYTE byteRequestOutcome = 1;

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;
	if(!pNetGame->GetPlayerPool()->IsAuthenticated(pRak->GetIndexFromPlayerID(sender))) return;

	if(!pNetGame->GetFilterScripts()->OnPlayerRequestSpawn((cell)playerid)) byteRequestOutcome = 0;
	if(pNetGame->GetGameMode() && byteRequestOutcome) {
		if(!pNetGame->GetGameMode()->OnPlayerRequestSpawn((cell)playerid)) byteRequestOutcome = 0;
	}

	if(byteRequestOutcome) {
		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(pPlayerPool && pPlayerPool->GetSlotState(playerid)) {
			pPlayerPool->GetAt(playerid)->m_bSpawnRequested = TRUE;
		}
	}
	
	RakNet::BitStream bsSpawnRequestReply;
	bsSpawnRequestReply.Write(byteRequestOutcome);
	pRak->RPC(RPC_RequestSpawn,&bsSpawnRequestReply,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
}

//----------------------------------------------------
// Sent by client when they're spawning/respawning.

// 0x497750
void Spawn(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	
	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	if(playerid >= MAX_PLAYERS) return;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool->GetSlotState(playerid)) return;

	CPlayer	*pPlayer = pPlayerPool->GetAt(playerid);
	if(!pPlayer) return;

	// More sanity checks for crashers.
	if(!pPlayer->m_bHasSpawnInfo) return;
	int iSpawnClass = pPlayer->m_SpawnInfo.iSkin;
	if(iSpawnClass < 0 || iSpawnClass > 319) return;

	if(!pPlayerPool->IsNPC(playerid) && !pPlayer->m_bSpawnRequested) {
		if(sender != UNASSIGNED_PLAYER_ID) {
			in_addr in;
			in.s_addr = sender.binaryAddress;
			pNetGame->GetRakServer()->AddToBanList(inet_ntoa(in),600000);
		}
		pNetGame->KickPlayer(playerid);
		return;
	}

	pPlayer->Spawn();

	pNetGame->GetFilterScripts()->OnPlayerSpawn(playerid);
	if(pNetGame->GetGameMode()) pNetGame->GetGameMode()->OnPlayerSpawn(playerid);
}

//----------------------------------------------------
// Sent by client when they die.

// 0x498950
void Death(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	if(!pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;
	CPlayer	*pPlayer = pNetGame->GetPlayerPool()->GetAt(playerid);

	BYTE byteDeathReason;
	PLAYERID WhoWasResponsible;

	bsData.Read(byteDeathReason);
	bsData.Read(WhoWasResponsible);

	if(pPlayer) {
		pPlayer->HandleDeath(byteDeathReason,WhoWasResponsible);
	}
}

//----------------------------------------------------
// Sent by the driver when the vehicle got damaged

// 0x498a70
void DamageVehicle(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	if(!pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	VEHICLEID VehicleID;
	DWORD dwPanels;
	DWORD dwDoors;
	BYTE byteLights;
	BYTE byteTires;

	bsData.Read(VehicleID);
	bsData.Read(dwPanels);
	bsData.Read(dwDoors);
	bsData.Read(byteLights);
	bsData.Read(byteTires);

	CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt(VehicleID);
	if(pVehicle && pVehicle->m_DriverID == playerid) {
		pVehicle->SetDamageStatus(playerid,dwPanels,dwDoors,byteLights,byteTires);
	}
}

//----------------------------------------------------
// Sent by client when they want to enter a
// vehicle gracefully.

// 0x498bf0
void EnterVehicle(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	CPlayer	*pPlayer = pNetGame->GetPlayerPool()->GetAt(playerid);
	
	VEHICLEID VehicleID=0;
	BYTE bytePassenger=0;

	bsData.Read(VehicleID);
	bsData.Read(bytePassenger);

	if(pPlayer) {
		if(VehicleID == 0xFFFF) {
			pNetGame->KickPlayer(playerid);
			return;
		}
		if(pNetGame->GetVehiclePool() && pNetGame->GetVehiclePool()->GetSlotState(VehicleID)) {
			pPlayer->EnterVehicle(VehicleID,bytePassenger);
		}
	}
}

//----------------------------------------------------
// Sent by client when they want to exit a
// vehicle gracefully.

// 0x498d60
void ExitVehicle(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(pRak->GetIndexFromPlayerID(sender))) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	CPlayer	*pPlayer = pNetGame->GetPlayerPool()->GetAt(playerid);
	
	VEHICLEID VehicleID;
	bsData.Read(VehicleID);

	if(pPlayer) {
		if(VehicleID == 0xFFFF) {
			pNetGame->KickPlayer(playerid);
			return;
		}
		pPlayer->ExitVehicle(VehicleID);
	}
}

//----------------------------------------------------

// 0x498ea0
void ServerCommand(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;
	PlayerID sender = rpcParams->sender;
	int iStrLen=0;
	unsigned char szCommand[256] = {0};

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	if(!pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;
	if(!pNetGame->GetPlayerPool()->IsAuthenticated(playerid)) return;
		
	bsData.Read(iStrLen);

	if(iStrLen < 2 || iStrLen > 255) return;

	memset(szCommand,0,256);
	bsData.Read((char*)szCommand,iStrLen);
	szCommand[iStrLen] = '\0';

	ReplaceBadChars((char *)szCommand);

	if(strlen((char *)szCommand) < 2) return;

	if(!pNetGame->GetFilterScripts()->OnPlayerCommandText(playerid, szCommand))
	{
		if(pNetGame->GetGameMode())
		{
			if(!pNetGame->GetGameMode()->OnPlayerCommandText(playerid, szCommand))
			{
				pNetGame->SendClientMessage(playerid, 0xFFFFFFFF, "SERVER: Unknown command.");
			}
		}
	}
}

//----------------------------------------------------

// 0x499090
void UpdateScoresPingsIPs(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsParams;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);

	if(!pNetGame) return;

	int iTick = pNetGame->GetTime();

	if(!pPlayerPool->GetSlotState(playerid)) return;
	if(!pPlayerPool->IsAuthenticated(playerid)) return;

	// once in two seconds is enough
	int iLastTick = pPlayerPool->m_dwLastScoresTick[playerid];
	if(iTick - iLastTick < 2000) return;
	pPlayerPool->m_dwLastScoresTick[playerid] = iTick;

	PLAYERID x=0;
	int iLast = pPlayerPool->GetLastPlayerID();

	while(x <= iLast) {
		if(pPlayerPool->GetSlotState(x)) {
			bsParams.Write(x);
			bsParams.Write((int)pPlayerPool->GetPlayerScore(x));
			bsParams.Write((DWORD)pRak->GetLastPing(pRak->GetPlayerIDFromIndex(x)));
		}
		x++;
	}

	bsParams.Write((WORD)pPlayerPool->m_iUniqueIpCount);

	pRak->RPC(RPC_UpdateScoresPingsIPs,&bsParams,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
}

//----------------------------------------------------

// 0x497890
void SvrStats(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsParams;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);

	if(!pPlayerPool->GetSlotState(playerid)) return;
	if(!pPlayerPool->IsAdmin(playerid)) return;

	bsParams.Write((const char *)pRak->GetStatistics(UNASSIGNED_PLAYER_ID),sizeof(RakNetStatisticsStruct));
	pRak->RPC(RPC_SrvNetStats,&bsParams,HIGH_PRIORITY,RELIABLE,0,sender,false,false);
}

//----------------------------------------------------

// 0x4992a0
void SetInteriorId(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	BYTE byteInteriorId;
	bsData.Read(byteInteriorId);

	CPlayerPool* pPlayerPool = pNetGame->GetPlayerPool();
	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);

	if(pPlayerPool->GetSlotState(playerid))
	{
		CGameMode *pGameMode = pNetGame->GetGameMode();
		CFilterScripts *pFilters = pNetGame->GetFilterScripts();

		CPlayer *pPlayer = pPlayerPool->GetAt(playerid);
		int iOldInteriorId=pPlayer->m_iInteriorId;
		pPlayer->m_iInteriorId = (int)byteInteriorId;

		if(pGameMode) pGameMode->OnPlayerInteriorChange(
			playerid,pPlayer->m_iInteriorId,iOldInteriorId);

		if(pFilters) pFilters->OnPlayerInteriorChange(
			playerid,pPlayer->m_iInteriorId,iOldInteriorId);
	}
}

//----------------------------------------------------
// Sent by client when a single player script
// gave them money or took it

// 0x4993c0
void ScriptCash(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	RakNet::BitStream bsSend;
	PLAYERID playerid;
	int iAmount;
	int iType;

	playerid = pNetGame->GetRakServer()->GetIndexFromPlayerID(sender);
	bsData.Read(iAmount);
	bsData.Read(iType);

	if(!pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pGameMode) pGameMode->OnScriptCash(playerid, iAmount, iType);
	if(pFilters) pFilters->OnScriptCash(playerid, iAmount, iType);
}

//----------------------------------------------------

// 0x499510
void ScmEvent(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	RakNet::BitStream bsSend;
	PLAYERID playerid;
	int iEvent;
	DWORD dwVehicleID;
	DWORD dwParams1;
	DWORD dwParams2;
	
	playerid = pNetGame->GetRakServer()->GetIndexFromPlayerID(sender);
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	bsData.Read(dwVehicleID);
	bsData.Read(dwParams1);
	bsData.Read(dwParams2);
	bsData.Read(iEvent);

	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pVehiclePool || !pPlayerPool) return;
	if(!pPlayerPool->GetSlotState(playerid)) return;
	if(!pPlayerPool->IsAuthenticated(playerid)) return;

	CPlayer *pPlayer = pPlayerPool->GetAt(playerid);
	if(!pPlayer) return;

	CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)dwVehicleID);
	if(!pVehicle) return;

	if(!pPlayer->IsVehicleStreamedIn((VEHICLEID)dwVehicleID)) return;
	if(pPlayer->m_VehicleID != (VEHICLEID)dwVehicleID) return;

	if(iEvent == EVENT_TYPE_CARCOMPONENT)
	{
		pVehicle->AddComponent(playerid,(WORD)dwParams1);
	}
	else if(iEvent == EVENT_TYPE_PAINTJOB)
	{
		pVehicle->SetPaintjob(playerid,(BYTE)dwParams1);
	}
	else if(iEvent == EVENT_TYPE_CARCOLOR)
	{
		pVehicle->SetColor(playerid,dwParams1,dwParams2);
	}
	else if(iEvent == EVENT_TYPE_MODSHOP)
	{
		pPlayer->EnterExitModShop((VEHICLEID)dwVehicleID,dwParams1,dwParams2);
	}
}

//----------------------------------------------------
// Sent by client when they place a mark on the map

// 0x499720
void MapClick(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;
	PLAYERID playerid = pNetGame->GetRakServer()->GetIndexFromPlayerID(rpcParams->sender);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(!pPlayerPool || !pPlayerPool->GetSlotState(playerid)) return;
	if(!pPlayerPool->GetAt(playerid)) return;

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	
	VECTOR vecPos;
	bsData.Read(vecPos.X);
	bsData.Read(vecPos.Y);
	bsData.Read(vecPos.Z);

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pGameMode) pGameMode->OnPlayerClickMap(playerid, vecPos.X, vecPos.Y, vecPos.Z);
	if(pFilters) pFilters->OnPlayerClickMap(playerid, vecPos.X, vecPos.Y, vecPos.Z);
}

//----------------------------------------------------

// 0x499880
void VehicleDestroyed(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PlayerID sender = rpcParams->sender;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	VEHICLEID VehicleID;
	bsData.Read(VehicleID);

	if(!pNetGame) return;
	if(pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pPlayerPool || !pVehiclePool) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(sender);
	if(!pPlayerPool->GetSlotState(playerid)) return;

	CPlayer *pPlayer = pPlayerPool->GetAt(playerid);

	if(pVehiclePool->GetSlotState(VehicleID) && pPlayer->IsVehicleStreamedIn(VehicleID))
	{
		CVehicle* pVehicle = pVehiclePool->GetAt(VehicleID);
		if(pVehicle) {
			pVehicle->SetDead();
			pVehicle->m_KillerID = playerid;
		}
	}
}

//----------------------------------------------------

// 0x4999b0
void PickedUpWeapon(RPCParameters *rpcParams)
{
	// Tells all other clients to destroy this pickup as it's been got already
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	WORD wPickupID;
	bsData.Read(wPickupID);

	if(!pNetGame || pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return;
	if(!pPlayerPool->GetSlotState(pRak->GetIndexFromPlayerID(rpcParams->sender))) return;

	RakNet::BitStream bsSend;
	bsSend.Write(wPickupID);
	
	pRak->RPC(RPC_ScrDestroyWeaponPickup,&bsSend,HIGH_PRIORITY,RELIABLE,0,UNASSIGNED_PLAYER_ID,true,false);
}

//----------------------------------------------------

// 0x499b20
void PickedUpPickup(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;
	if(!pNetGame || pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	if(!pNetGame->GetPlayerPool() || !pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	int iPickup;
	bsData.Read(iPickup);

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();
	
	if(pGameMode) pGameMode->OnPlayerPickedUpPickup(playerid, iPickup);
	if(pFilters) pFilters->OnPlayerPickedUpPickup(playerid, iPickup);
}

//----------------------------------------------------

// 0x499c50
void MenuSelect(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;
	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	BYTE byteRow;
	bsData.Read(byteRow);

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pGameMode) pGameMode->OnPlayerSelectedMenuRow(playerid, byteRow);
	if(pFilters) pFilters->OnPlayerSelectedMenuRow(playerid, byteRow);
}

//----------------------------------------------------

// 0x4979b0
void MenuQuit(RPCParameters *rpcParams)
{
	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
		
	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pGameMode) pGameMode->OnPlayerExitedMenu(playerid);
	if(pFilters) pFilters->OnPlayerExitedMenu(playerid);
}

//----------------------------------------------------

// 0x499d50
void DialogResponse(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;
	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);

	if(!Data || !iBitLength) {
		logprintf("Warning: PlayerDialogResponse crash exploit from PlayerId: %u",playerid);
		return;
	}

	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(!pPlayerPool || !pPlayerPool->GetSlotState(playerid)) return;
	if(!pPlayerPool->IsAuthenticated(playerid)) return;

	WORD wDialogID;
	BYTE byteResponse;
	short sListItem;
	char szInputText[257];
	memset(szInputText,0,sizeof(szInputText));
	BYTE byteTextLen = 0;

	bsData.Read(wDialogID);
	bsData.Read(byteResponse);
	bsData.Read(sListItem);
	bsData.Read(byteTextLen);
	if(byteTextLen && byteTextLen <= MAX_CMD_INPUT) bsData.Read(szInputText,byteTextLen);

	CPlayer *pPlayer = pPlayerPool->GetAt(playerid);
	if(!pPlayer || pPlayer->m_wDialogID != wDialogID) return;

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pFilters) pFilters->OnDialogResponse(playerid, wDialogID, byteResponse, sListItem, szInputText);
	if(pGameMode) pGameMode->OnDialogResponse(playerid, wDialogID, byteResponse, sListItem, szInputText);
}

//----------------------------------------------------

// 0x499f70
void ClickPlayer(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool || !pPlayerPool->GetSlotState(playerid)) return;

	PLAYERID ClickedPlayerID;
	BYTE byteSource;

	bsData.Read(ClickedPlayerID);
	if(!pPlayerPool->GetSlotState(ClickedPlayerID)) return;
	bsData.Read(byteSource);

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pFilters) pFilters->OnPlayerClickPlayer(playerid, ClickedPlayerID, byteSource);
	if(pGameMode) pGameMode->OnPlayerClickPlayer(playerid, ClickedPlayerID, byteSource);
}

//----------------------------------------------------
// Sent by both the player who shot and the player
// who was hit

// 0x49a0b0
void PlayerDamage(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool || !pPlayerPool->GetSlotState(playerid)) return;

	bool bTake = false;
	PLAYERID OtherPlayerID;
	float fAmount;
	DWORD dwWeaponID;
	DWORD dwBodyPart;

	bsData.Read(bTake);
	bsData.Read(OtherPlayerID);
	bsData.Read(fAmount);
	bsData.Read(dwWeaponID);
	bsData.Read(dwBodyPart);

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(bTake) {
		if(pFilters) pFilters->OnPlayerTakeDamage(playerid, OtherPlayerID, fAmount, dwWeaponID, dwBodyPart);
		if(pGameMode) pGameMode->OnPlayerTakeDamage(playerid, OtherPlayerID, fAmount, dwWeaponID, dwBodyPart);
	} else {
		if(pFilters) pFilters->OnPlayerGiveDamage(playerid, OtherPlayerID, fAmount, dwWeaponID, dwBodyPart);
		if(pGameMode) pGameMode->OnPlayerGiveDamage(playerid, OtherPlayerID, fAmount, dwWeaponID, dwBodyPart);
	}
}

//----------------------------------------------------

// 0x49a280
void ActorDamage(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool || !pPlayerPool->GetSlotState(playerid)) return;

	bool bUnused;
	WORD wActorID;
	float fAmount;
	DWORD dwWeaponID;
	DWORD dwBodyPart;

	bsData.Read(bUnused);
	bsData.Read(wActorID);
	bsData.Read(fAmount);
	bsData.Read(dwWeaponID);
	bsData.Read(dwBodyPart);

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pFilters) pFilters->OnPlayerGiveDamageActor(playerid, wActorID, fAmount, dwWeaponID, dwBodyPart);
	if(pGameMode) pGameMode->OnPlayerGiveDamageActor(playerid, wActorID, fAmount, dwWeaponID, dwBodyPart);
}

//----------------------------------------------------

// 0x49a400
void EditAttachedObject(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(!pNetGame || pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool->GetSlotState(playerid)) return;

	CPlayer *pPlayer = pPlayerPool->GetAt(playerid);
	if(!pPlayer || !pPlayer->m_bEditingAttachedObject) return;

	int iResponse;
	int iIndex;
	ATTACHED_OBJECT AttachedObject;

	bsData.Read(iResponse);
	bsData.Read(iIndex);
	bsData.Read((char *)&AttachedObject,sizeof(ATTACHED_OBJECT));

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pFilters) {
		if(!pFilters->OnPlayerEditAttachedObject(playerid, iIndex, iResponse, &AttachedObject)) {
			if(pGameMode) pGameMode->OnPlayerEditAttachedObject(playerid, iIndex, iResponse, &AttachedObject);
		}
	}
}

//----------------------------------------------------

// 0x49a570
void EditObject(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(!pNetGame || pNetGame->GetGameState() != GAMESTATE_RUNNING) return;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool->GetSlotState(playerid)) return;

	CPlayer *pPlayer = pPlayerPool->GetAt(playerid);
	if(!pPlayer || !pPlayer->m_bEditingObject) return;

	BOOL bIsPlayerObject = FALSE;
	bool bPlayerObject = false;
	WORD wObjectID;
	int iResponse;
	float fX, fY, fZ;
	float fRotX, fRotY, fRotZ;

	bsData.Read(bPlayerObject);
	if(bPlayerObject) bIsPlayerObject = TRUE;
	bsData.Read(wObjectID);
	bsData.Read(iResponse);
	bsData.Read(fX);
	bsData.Read(fY);
	bsData.Read(fZ);
	bsData.Read(fRotX);
	bsData.Read(fRotY);
	bsData.Read(fRotZ);

	if(bIsPlayerObject) {
		if(!pNetGame->GetObjectPool()->GetAtIndividual(playerid,wObjectID)) return;
	} else {
		if(!pNetGame->GetObjectPool()->GetAt(wObjectID)) return;
	}

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pFilters) {
		if(!pFilters->OnPlayerEditObject(playerid, bIsPlayerObject, wObjectID, iResponse,
			fX, fY, fZ, fRotX, fRotY, fRotZ)) {
			if(pGameMode) pGameMode->OnPlayerEditObject(playerid, bIsPlayerObject, wObjectID, iResponse,
			fX, fY, fZ, fRotX, fRotY, fRotZ);
		}
	}
}

//----------------------------------------------------

// 0x49a7c0
void SelectObject(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(!pNetGame || pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	int iType;
	WORD wObjectID;
	int iModel;
	float fX, fY, fZ;

	bsData.Read(iType);
	bsData.Read(wObjectID);
	bsData.Read(iModel);
	bsData.Read(fX);
	bsData.Read(fY);
	bsData.Read(fZ);

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();
	iType = 0;
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();

	if(pObjectPool->GetAt(wObjectID)) {
		iType = 1;
	} else if(pObjectPool->GetAtIndividual(playerid,wObjectID)) {
		iType = 2;
	} else {
		return;
	}

	if(pFilters) {
		if(!pFilters->OnPlayerSelectObject(playerid, iType, wObjectID, iModel, fX, fY, fZ)) {
			if(pGameMode) pGameMode->OnPlayerSelectObject(playerid, iType, wObjectID, iModel, fX, fY, fZ);
		}
	}
}

//----------------------------------------------------

// 0x49a9b0
void ClickTextDraw(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(!pNetGame || pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	bool bPlayerTextDraw = false;
	WORD wTextDrawID = INVALID_ID;

	bsData.Read(wTextDrawID);

	// the player textdraws follow the global ones
	if(wTextDrawID >= MAX_TEXT_DRAWS && wTextDrawID < MAX_TEXT_DRAWS + MAX_PLAYER_TEXT_DRAWS) {
		bPlayerTextDraw = true;
		wTextDrawID -= MAX_TEXT_DRAWS;
	}

	CGameMode *pGameMode = pNetGame->GetGameMode();
	CFilterScripts *pFilters = pNetGame->GetFilterScripts();

	if(pFilters) {
		if(bPlayerTextDraw) {
			if(!pFilters->OnPlayerClickPlayerTextDraw(playerid, wTextDrawID)) {
				if(pGameMode) pGameMode->OnPlayerClickPlayerTextDraw(playerid, wTextDrawID);
			}
		} else {
			if(!pFilters->OnPlayerClickTextDraw(playerid, wTextDrawID)) {
				if(pGameMode) pGameMode->OnPlayerClickTextDraw(playerid, wTextDrawID);
			}
		}
	}
}

//----------------------------------------------------

// 0x49ab20
void ClientCheck(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(!pNetGame || pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	BYTE byteType = 0;
	DWORD dwArg = 0;
	BYTE byteResponse = 0;

	bsData.Read(byteType);
	bsData.Read(dwArg);
	bsData.Read(byteResponse);

	if(pNetGame && pNetGame->GetFilterScripts()) {
		pNetGame->GetFilterScripts()->OnClientCheckResponse(playerid, byteType, dwArg, byteResponse);
	}
}

//----------------------------------------------------
// What the camera of the player is aimed at

// 0x497a10
void CameraTarget(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(!pNetGame || pNetGame->GetGameState() != GAMESTATE_RUNNING) return;
	if(!pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	CAMERA_TARGETS Targets;
	memset(&Targets,0,sizeof(CAMERA_TARGETS));
	bsData.Read((char *)&Targets,sizeof(CAMERA_TARGETS));

	pNetGame->GetPlayerPool()->GetAt(playerid)->StoreCameraTargets(&Targets);
}

//----------------------------------------------------

// 0x49ac60
void RequestDFF(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	DWORD dwChecksum;
	bsData.Read(dwChecksum);

	if(pArtwork) pArtwork->ProcessRequest(playerid,1,dwChecksum);
}

//----------------------------------------------------

// 0x49ad60
void RequestTXD(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	DWORD dwChecksum;
	bsData.Read(dwChecksum);

	if(pArtwork) pArtwork->ProcessRequest(playerid,2,dwChecksum);
}

//----------------------------------------------------
// The client has all the custom models it asked for

// 0x497b10
void FinishedRequests(RPCParameters *rpcParams)
{
	PCHAR Data = reinterpret_cast<PCHAR>(rpcParams->input);
	int iBitLength = rpcParams->numberOfBitsOfData;

	if(!Data || !iBitLength) return;

	PLAYERID playerid = pRak->GetIndexFromPlayerID(rpcParams->sender);
	RakNet::BitStream bsData(Data,(iBitLength/8)+1,false);

	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState(playerid)) return;

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(playerid);

	if(!pPlayer->m_bHasJoined) {
		pNetGame->GetObjectPool()->InitForPlayer(playerid);
		pPlayer->m_bHasJoined = TRUE;
	}

	CFilterScripts *pFilters = pNetGame->GetFilterScripts();
	CGameMode *pGameMode = pNetGame->GetGameMode();

	if(pFilters) pFilters->OnPlayerFinishedDownloading(playerid, pNetGame->GetPlayerPool()->GetPlayerVirtualWorld(playerid));
	if(pGameMode) pGameMode->OnPlayerFinishedDownloading(playerid, pNetGame->GetPlayerPool()->GetPlayerVirtualWorld(playerid));

	RakNet::BitStream bsSend;
	bsSend.Write1();
	pNetGame->SendRPC(RPC_ScrFinishedDownloading,&bsSend,playerid,2);

	pPlayer->m_byteStreamingBlocked = 0;
}

//----------------------------------------------------

// 0x49d510
void RegisterRPCs(RakServerInterface * pRakServer)
{
	pRak = pRakServer;

	pRakServer->RegisterAsRemoteProcedureCall(RPC_SrvNetStats,SvrStats);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_InteriorChange,SetInteriorId);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_ScmEvent,ScmEvent);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_ScriptCash,ScriptCash);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_MapClick,MapClick);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_VehicleDestroyed,VehicleDestroyed);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_WeaponPickupCollected,PickedUpWeapon);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_PickupCollected,PickedUpPickup);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_MenuSelected,MenuSelect);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_MenuExited,MenuQuit);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_DialogResponse,DialogResponse);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_ClickPlayer,ClickPlayer);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_ClientJoin,ClientJoin);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_NPCJoin,NPCJoin);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_Chat,Chat);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_RequestClass,RequestClass);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_RequestSpawn,RequestSpawn);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_Spawn,Spawn);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_Death,Death);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_DamageVehicle,DamageVehicle);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_EnterVehicle,EnterVehicle);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_ExitVehicle,ExitVehicle);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_ServerCommand,ServerCommand);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_UpdateScoresPingsIPs,UpdateScoresPingsIPs);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_EditAttachedObject,EditAttachedObject);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_EditObject,EditObject);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_SelectObject,SelectObject);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_ClickTextDraw,ClickTextDraw);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_ClientCheck,ClientCheck);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_CameraTarget,CameraTarget);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_PlayerDamage,PlayerDamage);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_ActorDamage,ActorDamage);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_RequestDFF,RequestDFF);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_RequestTXD,RequestTXD);
	pRakServer->RegisterAsRemoteProcedureCall(RPC_FinishedRequests,FinishedRequests);
}

//----------------------------------------------------

// 0x497cc0
void UnRegisterRPCs(RakServerInterface * pRakServer)
{
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_PlayerDamage);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_SrvNetStats);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_InteriorChange);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_ScmEvent);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_ScriptCash);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_MapClick);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_VehicleDestroyed);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_WeaponPickupCollected);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_PickupCollected);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_MenuSelected);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_MenuExited);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_DialogResponse);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_ClickPlayer);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_ClientJoin);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_NPCJoin);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_Chat);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_RequestClass);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_RequestSpawn);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_Spawn);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_Death);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_DamageVehicle);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_EnterVehicle);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_ExitVehicle);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_ServerCommand);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_UpdateScoresPingsIPs);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_EditAttachedObject);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_EditObject);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_SelectObject);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_ClickTextDraw);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_ClientCheck);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_CameraTarget);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_RequestDFF);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_RequestTXD);
	pRakServer->UnregisterAsRemoteProcedureCall(RPC_FinishedRequests);

	pRak = 0;
}

//----------------------------------------------------
