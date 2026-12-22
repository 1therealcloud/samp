//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: netgame.cpp,v 1.60 2006/05/21 11:28:29 kyeman Exp $
//
//----------------------------------------------------------

#include "../main.h"
#include "../game/util.h"

extern CGame		 *pGame;
extern CChatWindow   *pChatWindow;
extern CCmdWindow	 *pCmdWindow;

#define NETGAME_VERSION 3011

//----------------------------------------------------

BYTE GetPacketID(Packet *p)
{
	if (p==0) return 255;

	if ((unsigned char)p->data[0] == ID_TIMESTAMP) {
		assert(p->length > sizeof(unsigned char) + sizeof(unsigned long));
		return (unsigned char) p->data[sizeof(unsigned char) + sizeof(unsigned long)];
	}
	else {
		return (unsigned char) p->data[0];
	}
}

//----------------------------------------------------

CNetGame::CNetGame(PCHAR szHostOrIp, int iPort, 
				   PCHAR szPlayerName, PCHAR szPass)
{
	strcpy(m_szHostName,"San Andreas Multiplayer");
	strncpy(m_szHostOrIp,szHostOrIp,sizeof(m_szHostOrIp));
	m_iPort = iPort;

	// Setup player pool
	m_pPlayerPool = new CPlayerPool();
	m_pPlayerPool->SetLocalPlayerName(szPlayerName);

	// Setup vehicle pool
	m_pVehiclePool = new CVehiclePool();

	m_pRakClient = RakNetworkFactory::GetRakClientInterface();

	RegisterRPCs(m_pRakClient);
	RegisterScriptRPCs(m_pRakClient);	// Register server-side scripting RPCs.

	m_pRakClient->SetPassword(szPass);
	m_pRakClient->Connect(szHostOrIp,iPort,iPort+1,0,5);
	m_pRakClient->StartOccasionalPing();

	m_iGameState = GAMESTATE_CONNECTING;
	if(pChatWindow) pChatWindow->AddDebugMessage("Connecting to %s:%d..",szHostOrIp,iPort);

	m_iSpawnsAvailable = 0;
	m_bLanMode = FALSE;
	m_byteWorldTime = 12;
	m_byteFriendlyFire = 1;
}

//----------------------------------------------------

CNetGame::~CNetGame()
{
	m_pRakClient->Disconnect(0);
	UnRegisterRPCs(m_pRakClient);
	UnRegisterScriptRPCs(m_pRakClient);	// Unregister server-side scripting RPCs.
	RakNetworkFactory::DestroyRakClientInterface(m_pRakClient);
	SAFE_DELETE(m_pPlayerPool);
	SAFE_DELETE(m_pVehiclePool);
}

//----------------------------------------------------

void CNetGame::ShutdownForGameModeRestart()
{
	m_byteWorldTime = 12;
	m_iGameState = GAMESTATE_RESTARTING;

	pChatWindow->AddInfoMessage("Game mode restarting..");

	// Disable the ingame players and reset the vehicle pool.
	m_pPlayerPool->DeactivateAll();
	
	// Process the pool one last time
	m_pPlayerPool->Process();

	ResetVehiclePool();

	pGame->ToggleCheckpoints(FALSE);
	pGame->FindPlayerPed()->SetInterior(0);
	pGame->ResetLocalMoney();
	pGame->FindPlayerPed()->SetDead();

	GameResetRadarColors();
}

//----------------------------------------------------

void CNetGame::InitGameLogic()
{
	//GameResetRadarColors();

	m_WorldBounds[0] = 20000.0f;
	m_WorldBounds[1] = -20000.0f;
	m_WorldBounds[2] = 20000.0f;
	m_WorldBounds[3] = -20000.0f;
}

//----------------------------------------------------

void CNetGame::Process()
{	
	UpdateNetwork();

	pGame->SetWorldTime(m_byteWorldTime,0);

	// KEEP THE FOLLOWING ANIMS/MODELS LOADED DURING THE NETGAME
	if(!pGame->IsAnimationLoaded("PARACHUTE")) pGame->RequestAnimation("PARACHUTE");
	if(!pGame->IsModelLoaded(OBJECT_PARACHUTE)) pGame->RequestModel(OBJECT_PARACHUTE);
	if(!pGame->IsAnimationLoaded("DANCING")) pGame->RequestAnimation("DANCING");

	if(GetGameState() == GAMESTATE_CONNECTED) {
		if(m_pPlayerPool) m_pPlayerPool->Process();
		if(m_pVehiclePool) m_pVehiclePool->Process();
	}

	if(GetGameState() == GAMESTATE_RESTARTING) {
		if(pGame->FindPlayerPed()->IsInVehicle()) {
			pGame->FindPlayerPed()->RemoveFromVehicleAndPutAt(1500.0f,-887.0979f,32.56055f);
		} else {
			pGame->FindPlayerPed()->TeleportTo(1500.0f,-887.0979f,32.56055f);
		}
		pGame->GetCamera()->SetPosition(1497.803f,-887.0979f,62.56055f,0.0f,0.0f,0.0f);
		pGame->GetCamera()->LookAtPoint(1406.65f,-795.7716f,82.2771f,2);
	}
}

//----------------------------------------------------
// UPDATE NETWORK
//----------------------------------------------------

void CNetGame::UpdateNetwork()
{
	Packet* pkt=NULL;
	unsigned char packetIdentifier;

	while((pkt = m_pRakClient->Receive()))
	{
		packetIdentifier = GetPacketID(pkt);

		switch(packetIdentifier)
		{
		case ID_RSA_PUBLIC_KEY_MISMATCH:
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
		case ID_REMOTE_PORT_REFUSED:
			Packet_RemotePortRefused(pkt);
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
		}

		m_pRakClient->DeallocatePacket(pkt);		
	}

}

//----------------------------------------------------
// PACKET HANDLERS INTERNAL
//----------------------------------------------------

void CNetGame::Packet_PlayerSync(Packet *p)
{
	CRemotePlayer * pPlayer;
	RakNet::BitStream bsPlayerSync((PCHAR)p->data, p->length, false);
	BYTE bytePacketID=0;
	BYTE bytePlayerID=0;
	ONFOOT_SYNC_DATA ofSync;

	if(GetGameState() != GAMESTATE_CONNECTED) return;

	bsPlayerSync.Read(bytePacketID);
	bsPlayerSync.Read(bytePlayerID);
	bsPlayerSync.Read((PCHAR)&ofSync,sizeof(ONFOOT_SYNC_DATA));

	pPlayer = GetPlayerPool()->GetAt(bytePlayerID);

	if(pPlayer) {
		pPlayer->StoreOnFootFullSyncData(&ofSync);
	}
}

//----------------------------------------------------

void CNetGame::Packet_AimSync(Packet *p)
{
	CRemotePlayer * pPlayer;
	RakNet::BitStream bsAimSync((PCHAR)p->data, p->length, false);
	BYTE bytePacketID=0;
	BYTE bytePlayerID=0;
	AIM_SYNC_DATA aimSync;

	if(GetGameState() != GAMESTATE_CONNECTED) return;

	bsAimSync.Read(bytePacketID);
	bsAimSync.Read(bytePlayerID);
	bsAimSync.Read((PCHAR)&aimSync,sizeof(AIM_SYNC_DATA));

	pPlayer = GetPlayerPool()->GetAt(bytePlayerID);

	if(pPlayer) {
		pPlayer->UpdateAimFromSyncData(&aimSync);
	}
}

//----------------------------------------------------

void CNetGame::Packet_VehicleSync(Packet *p)
{
	CRemotePlayer * pPlayer;
	RakNet::BitStream bsSync((PCHAR)p->data, p->length, false);
	BYTE bytePacketID=0;
	BYTE bytePlayerID=0;
	INCAR_SYNC_DATA icSync;

	if(GetGameState() != GAMESTATE_CONNECTED) return;

	bsSync.Read(bytePacketID);
	bsSync.Read(bytePlayerID);
	bsSync.Read((PCHAR)&icSync,sizeof(INCAR_SYNC_DATA));

	pPlayer = GetPlayerPool()->GetAt(bytePlayerID);

	if(pPlayer) {
		pPlayer->StoreInCarFullSyncData(&icSync);
	}
}

//----------------------------------------------------

void CNetGame::Packet_PassengerSync(Packet *p)
{
	CRemotePlayer * pPlayer;
	RakNet::BitStream bsPassengerSync((PCHAR)p->data, p->length, false);
	BYTE bytePacketID=0;
	BYTE bytePlayerID=0;
	PASSENGER_SYNC_DATA psSync;

	if(GetGameState() != GAMESTATE_CONNECTED) return;

	bsPassengerSync.Read(bytePacketID);
	bsPassengerSync.Read(bytePlayerID);
	bsPassengerSync.Read((PCHAR)&psSync,sizeof(PASSENGER_SYNC_DATA));

	pPlayer = GetPlayerPool()->GetAt(bytePlayerID);

	if(pPlayer) {
		pPlayer->StorePassengerFullSyncData(&psSync);
	}
}

//----------------------------------------------------

void CNetGame::Packet_RSAPublicKeyMismatch(Packet* packet)
{
	pChatWindow->AddDebugMessage("Failed to init encryption.");
}

//----------------------------------------------------

void CNetGame::Packet_ConnectionBanned(Packet* packet)
{
	pChatWindow->AddDebugMessage("You're banned from the server.");
}

//----------------------------------------------------

void CNetGame::Packet_NoFreeIncomingConnections(Packet* packet)
{
	pChatWindow->AddDebugMessage("The server is full.");
}

//----------------------------------------------------

void CNetGame::Packet_DisconnectionNotification(Packet* packet)
{
	pChatWindow->AddDebugMessage("Disconnected.");
	m_pRakClient->Disconnect(0);
}

//----------------------------------------------------

void CNetGame::Packet_ConnectionLost(Packet* packet)
{
	pChatWindow->AddDebugMessage("Lost connection to the server.");
	m_pRakClient->Disconnect(0);
}

//----------------------------------------------------

void CNetGame::Packet_InvalidPassword(Packet* packet)
{
	pChatWindow->AddDebugMessage("Wrong server password.");
	m_pRakClient->Disconnect(0);
}

//----------------------------------------------------

void CNetGame::Packet_ModifiedPacket(Packet* packet)
{
	pChatWindow->AddDebugMessage("Packet was modified.");
	m_pRakClient->Disconnect(0);
}

//----------------------------------------------------
// RST

void CNetGame::Packet_RemotePortRefused(Packet* packet)
{
	pChatWindow->AddDebugMessage("The remote port is closed.");
	m_pRakClient->Disconnect(0);
}

//----------------------------------------------------
// Connection Success

void CNetGame::Packet_ConnectionSucceeded(Packet *p)
{
	if(pChatWindow) pChatWindow->AddDebugMessage("Connection success. Loading network game...");

	m_iGameState = GAMESTATE_AWAIT_JOIN;

	int iVersion = NETGAME_VERSION;
	BYTE byteNameLen = (BYTE)strlen(m_pPlayerPool->GetLocalPlayerName());

	RakNet::BitStream bsSend;
	bsSend.Write(iVersion);
	bsSend.Write(byteNameLen);
	bsSend.Write(m_pPlayerPool->GetLocalPlayerName(),byteNameLen);

	m_pRakClient->RPC("ClientJoin",&bsSend,HIGH_PRIORITY,RELIABLE,0,false);
}

//----------------------------------------------------

void CNetGame::UpdatePlayerScoresAndPings()
{
	static DWORD dwLastUpdateTick = 0;

	if ((GetTickCount() - dwLastUpdateTick) > 1000) {
		dwLastUpdateTick = GetTickCount();
		RakNet::BitStream bsParams;
		m_pRakClient->RPC("UpdateScoresPingsIPs",&bsParams,HIGH_PRIORITY,RELIABLE,0,false);
	}
}

//----------------------------------------------------

void CNetGame::ResetVehiclePool()
{
	if(m_pVehiclePool) {
		delete m_pVehiclePool;
	}
	m_pVehiclePool = new CVehiclePool();
}

//----------------------------------------------------
// EOF
