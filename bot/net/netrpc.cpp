/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		net/netrpc.cpp
	desc:
		RPC handlers.

*/

#include "../main.h"

int iNetModeNormalOnfootSendRate;
int iNetModeNormalIncarSendRate;
int iNetModeFiringSendRate;
int iNetModeSendMultiplier;
int iNetModeLagCompMode;

// Server's send rate restrictions
RakNetStatisticsStruct RakServerStats;

//----------------------------------------------------

// 0x418710
void ServerJoin(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	CHAR szPlayerName[MAX_PLAYER_NAME+1];
	PLAYERID playerId;
	DWORD dwColor;
	BYTE byteNameLen=0;
	BYTE byteNPC;

	bsData.Read(playerId);
	bsData.Read(dwColor);
	bsData.Read(byteNPC);
	bsData.Read(byteNameLen);

	if(byteNameLen > MAX_PLAYER_NAME) return;

	bsData.Read(szPlayerName,byteNameLen);
	szPlayerName[byteNameLen] = '\0';

	// Add this client to the player pool.
	pPlayerPool->New(playerId, szPlayerName);
}

//----------------------------------------------------

// 0x418810
void ServerQuit(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	PLAYERID playerId;
	BYTE byteReason;

	bsData.Read(playerId);
	bsData.Read(byteReason);

	// Delete this client from the player pool.
	pPlayerPool->Delete(playerId,byteReason);
}

//----------------------------------------------------

// 0x4188d0
void InitGame(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsInitGame((PCHAR)Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	PLAYERID MyPlayerID;
	bool bLanMode;
	bool bStuntBonus;
	bool bManualVehicleEngineAndLights;

	bsInitGame.Read(pNetGame->m_bZoneNames);
	bsInitGame.Read(pNetGame->m_bUseCJWalk);
	bsInitGame.Read(pNetGame->m_bAllowWeapons);
	bsInitGame.Read(pNetGame->m_bLimitGlobalChatRadius);
	bsInitGame.Read(pNetGame->m_fGlobalChatRadius);
	bsInitGame.Read(bStuntBonus);
	bsInitGame.Read(pNetGame->m_fNameTagDrawDistance);
	bsInitGame.Read(pNetGame->m_bDisableEnterExits);
	bsInitGame.Read(pNetGame->m_bNameTagLOS);
	pNetGame->m_bNameTagLOS = true;
	bsInitGame.Read(bManualVehicleEngineAndLights);
	bsInitGame.Read(pNetGame->m_iSpawnsAvailable);
	bsInitGame.Read(MyPlayerID);
	bsInitGame.Read(pNetGame->m_iPlayerMarkersMode);
	bsInitGame.Read(pNetGame->m_bShowPlayerMarkers);
	bsInitGame.Read(pNetGame->m_bTirePopping);
	bsInitGame.Read(pNetGame->m_byteWorldTime);
	bsInitGame.Read(pNetGame->m_byteWeather);
	bsInitGame.Read(pNetGame->m_fGravity);
	bsInitGame.Read(bLanMode);
	bsInitGame.Read(pNetGame->m_iDeathDropMoney);
	bsInitGame.Read(pNetGame->m_bInstagib);

	// Server's send rate restrictions
	bsInitGame.Read(iNetModeNormalOnfootSendRate);
	bsInitGame.Read(iNetModeNormalIncarSendRate);
	bsInitGame.Read(iNetModeFiringSendRate);
	bsInitGame.Read(iNetModeSendMultiplier);
	bsInitGame.Read(iNetModeLagCompMode);

	BYTE byteStrLen;
	bsInitGame.Read(byteStrLen);
	if(byteStrLen) {
		memset(pNetGame->m_szHostName,0,sizeof(pNetGame->m_szHostName));
		bsInitGame.Read(pNetGame->m_szHostName, byteStrLen);
	}
	pNetGame->m_szHostName[byteStrLen] = '\0';

	pPlayerPool->SetLocalPlayerID(MyPlayerID);
	if(bLanMode) pNetGame->SetLanMode(TRUE);
	pNetGame->SetGameState(GAMESTATE_CONNECTED);

	if(pNetGame->GetBotMode()) {
		pNetGame->GetBotMode()->OnNPCConnect(MyPlayerID);
	}
	
	RakNet::BitStream bsSpawnRequest;
	bsSpawnRequest.Write((int)0);
	pNetGame->GetRakClient()->RPC(RPC_RequestClass,&bsSpawnRequest,HIGH_PRIORITY,RELIABLE,0,false);
}

//----------------------------------------------------

// 0x418c40
void Chat(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	PLAYERID playerId;
	BYTE byteTextLen;

	unsigned char szText[256];
	memset(szText,0,256);

	bsData.Read(playerId);
	bsData.Read(byteTextLen);
	bsData.Read((char*)szText,byteTextLen);
	szText[byteTextLen] = '\0';

	if(pNetGame->GetBotMode()) pNetGame->GetBotMode()->OnPlayerText(playerId,szText);
}

//----------------------------------------------------

// 0x418d30
void WorldPlayerAdd(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	PLAYERID playerId;
	BYTE byteFightingStyle=4;
	BYTE byteTeam=0;
	int iSkin=0;
	VECTOR vecPos;
	float fRotation=0;
	DWORD dwColor=0;

	bsData.Read(playerId);
	bsData.Read(byteTeam);
	bsData.Read(iSkin);
	bsData.Read(vecPos.X);
	bsData.Read(vecPos.Y);
	bsData.Read(vecPos.Z);
	bsData.Read(fRotation);
	bsData.Read(dwColor);
	byteFightingStyle = 4;

	if(pNetGame->GetPlayerPool()->GetSlotState(playerId) == FALSE) return;
	pNetGame->SetPlayerAdded(playerId,TRUE);

	if(pNetGame->GetBotMode()) {
		pNetGame->GetBotMode()->OnPlayerStreamIn(playerId);
	}
}

//----------------------------------------------------

// 0x418e90
void WorldPlayerDeath(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);

	PLAYERID playerId;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	bsData.Read(playerId);
	
	if(pNetGame->GetPlayerPool()->GetSlotState(playerId) == FALSE) return;

	if(pNetGame->GetBotMode()) {
		pNetGame->GetBotMode()->OnPlayerDeath(playerId);
	}
}

//----------------------------------------------------

// 0x418f50
void WorldPlayerRemove(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);

	PLAYERID playerId=0;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	bsData.Read(playerId);

	if(pNetGame->GetPlayerPool()->GetSlotState(playerId) == FALSE) return;
	pNetGame->SetPlayerAdded(playerId,FALSE);
	
	if(pNetGame->GetBotMode()) {
		pNetGame->GetBotMode()->OnPlayerStreamOut(playerId);
	}
}

//----------------------------------------------------

// 0x418430
void WorldVehicleAdd(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return;

	NEW_VEHICLE NewVehicle;

	bsData.Read((char *)&NewVehicle,sizeof(NEW_VEHICLE));

	pNetGame->GetVehiclePool()->New(&NewVehicle);

	if(pNetGame->GetBotMode()) {
		pNetGame->GetBotMode()->OnVehicleStreamIn(NewVehicle.VehicleID);
	}
}

//----------------------------------------------------

// 0x419020
void WorldVehicleRemove(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);

	if(!pVehiclePool) return;

	VEHICLEID VehicleID;
	bsData.Read(VehicleID);

	pNetGame->GetVehiclePool()->Delete(VehicleID);
	
	if(pNetGame->GetBotMode()) {
		pNetGame->GetBotMode()->OnVehicleStreamOut(VehicleID);
	}
}

//----------------------------------------------------

// 0x4190e0
void RequestClass(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	BYTE byteRequestOutcome=0;
	PLAYER_SPAWN_INFO SpawnInfo;
	
	bsData.Read(byteRequestOutcome);
	bsData.Read((PCHAR)&SpawnInfo,sizeof(PLAYER_SPAWN_INFO));

	ofSync.byteHealth = 100;
	ofSync.byteArmour = 100;
	ofSync.byteCurrentWeapon = 0;
	ofSync.byteSpecialAction = 0;
	ofSync.vecPos.X = SpawnInfo.vecPos.X;
	ofSync.vecPos.Y = SpawnInfo.vecPos.Y;
	ofSync.vecPos.Z = SpawnInfo.vecPos.Z;
	pNetGame->SetMyFacingAngle(SpawnInfo.fRotation);

	if(byteRequestOutcome) {
		RakNet::BitStream bsSpawnRequest;
		pNetGame->GetRakClient()->RPC(RPC_RequestSpawn,&bsSpawnRequest,HIGH_PRIORITY,RELIABLE,0,false);
	}
}

//----------------------------------------------------

// 0x419220
void RequestSpawn(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	BYTE byteRequestOutcome=0;
	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	bsData.Read(byteRequestOutcome);

	if(byteRequestOutcome) {
		// Let the rest of the network know we're spawning.
		if(pNetGame->GetBotMode()) pNetGame->GetBotMode()->OnNPCSpawn();
		bSpawned = true;
		RakNet::BitStream bsSendSpawn;
		pNetGame->GetRakClient()->RPC(RPC_Spawn,&bsSendSpawn,HIGH_PRIORITY,RELIABLE_SEQUENCED,0,false);
	}	
}

//----------------------------------------------------

// not registered
void Death(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void EnterVehicle(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ExitVehicle(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetCheckpoint(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrDisableCheckpoint(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetRaceCheckpoint(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrDisableRaceCheckpoint(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void UpdateScoresPingsIPs(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x4184f0
void SvrStats(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	bsData.Read((char *)&RakServerStats,sizeof(RakNetStatisticsStruct));
}

//----------------------------------------------------

// 0x418580
void GameModeRestart(RPCParameters *rpcParams)
{
	pNetGame->ShutdownForGameModeRestart();
}

//----------------------------------------------------

// 0x419320
void ConnectionRejected(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	BYTE byteRejectReason;

	bsData.Read(byteRejectReason);

	if(byteRejectReason == REJECT_REASON_BAD_VERSION) {
	}
	else if(byteRejectReason == REJECT_REASON_BAD_NICKNAME) {
	}

	pNetGame->GetRakClient()->Disconnect(500);
	exit(1);
}

//----------------------------------------------------

// 0x4193a0
void ClientMessage(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	DWORD dwStrLen;
	DWORD dwColor;

	bsData.Read(dwColor);
	bsData.Read(dwStrLen);
	unsigned char* szMsg = (unsigned char *)malloc(dwStrLen+1);
	bsData.Read((char *)szMsg, dwStrLen);
	szMsg[dwStrLen] = 0;

	if(pNetGame->GetBotMode()) pNetGame->GetBotMode()->OnClientMessage(dwColor, szMsg);

	free(szMsg);
}

//----------------------------------------------------

// 0x418590
void ScrSetWorldTime(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrCreatePickup(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrDestroyPickup(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrDestroyWeaponPickup(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScmEvent(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetWeather(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerTime(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrToggleClock(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// not registered
void VehicleDestroy(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// not registered
void Instagib(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x419490
void RegisterRPCs(RakClientInterface * pRakClient)
{
	pRakClient->RegisterAsRemoteProcedureCall(RPC_EnterVehicle,EnterVehicle);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ExitVehicle,ExitVehicle);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetCheckpoint,ScrSetCheckpoint);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrDisableCheckpoint,ScrDisableCheckpoint);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetRaceCheckpoint,ScrSetRaceCheckpoint);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrDisableRaceCheckpoint,ScrDisableRaceCheckpoint);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_UpdateScoresPingsIPs,UpdateScoresPingsIPs);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_SrvNetStats,SvrStats);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrGamemodeRestart,GameModeRestart);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ConnectionRejected,ConnectionRejected);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ClientMessage,ClientMessage);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetWorldTime,ScrSetWorldTime);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrCreatePickup,ScrCreatePickup);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrDestroyPickup,ScrDestroyPickup);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrDestroyWeaponPickup,ScrDestroyWeaponPickup);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScmEvent,ScmEvent);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetWeather,ScrSetWeather);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerTime,ScrSetPlayerTime);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrToggleClock,ScrToggleClock);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ServerJoin,ServerJoin);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ServerQuit,ServerQuit);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_InitGame,InitGame);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_Chat,Chat);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_RequestClass,RequestClass);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_RequestSpawn,RequestSpawn);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrWorldPlayerAdd,WorldPlayerAdd);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrWorldPlayerDeath,WorldPlayerDeath);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrWorldPlayerRemove,WorldPlayerRemove);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrWorldVehicleAdd,WorldVehicleAdd);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrWorldVehicleRemove,WorldVehicleRemove);
}

//----------------------------------------------------

// 0x4185a0
void UnRegisterRPCs(RakClientInterface * pRakClient)
{
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_EnterVehicle);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ExitVehicle);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetCheckpoint);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrDisableCheckpoint);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetRaceCheckpoint);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrDisableRaceCheckpoint);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_UpdateScoresPingsIPs);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_SrvNetStats);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrGamemodeRestart);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ConnectionRejected);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ClientMessage);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetWorldTime);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrCreatePickup);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrDestroyPickup);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrDestroyWeaponPickup);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScmEvent);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetWeather);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerTime);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrToggleClock);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrWorldPlayerAdd);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrWorldPlayerDeath);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrWorldPlayerRemove);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrWorldVehicleAdd);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrWorldVehicleRemove);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ServerJoin);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ServerQuit);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_InitGame);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_Chat);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_RequestClass);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_RequestSpawn);
}

//----------------------------------------------------
