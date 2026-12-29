/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: netgame.cpp,v 1.86 2006/05/09 12:41:37 kyeman Exp $

*/

#include "main.h"
#include "../raknet/GetTime.h"
#include "../raknet/DatagramEncryption.h"

#ifdef _WIN32
#include "linkpad.h"
PAD50(netgame,0)
PAD65(netgame,1)
#endif

float fRestartWaitTime=0.0f;
int CanFileBeOpenedForReading(char * filename);

char szGameModeFile[256];
DWORD dwStartTick = 0;

//----------------------------------------------------
// 0x493380

BYTE GetPacketID(Packet *p) 
{
	if (p==0) return 255;

	if ((unsigned char)p->data[0] == ID_TIMESTAMP) {
		return (unsigned char) p->data[sizeof(unsigned char) + sizeof(unsigned long)];
	}
	else return (unsigned char) p->data[0];
}

//----------------------------------------------------
// not used by the server

BOOL IsPacketTimestamped(Packet *p)
{
	if (p==0) return FALSE;
	return (unsigned char)p->data[0] == ID_TIMESTAMP;
}

//----------------------------------------------------
// 0x4933a0

int CNetGame::GetTime()
{
	return (int)RakNet::GetTime();
}

//----------------------------------------------------
// 0x4946b0

CNetGame::CNetGame()
{
	// Init member variables
	m_pPlayerPool = NULL;
	m_pVehiclePool = NULL;
	m_pGameMode = NULL;
	m_pPickupPool = NULL;
	m_pObjectPool = NULL;
	m_pMenuPool = NULL;
	m_pTextPool = NULL;
	m_bNameTagLOS = true;
	m_pGangZonePool = NULL;
	m_pLabelPool = NULL;
	m_pActorPool = NULL;
	m_bLanMode = FALSE;
	m_byteMod = 1;

	fRestartWaitTime = 0.0f;
	m_bAllowWeapons = false;
	m_byteWorldTime = 12;
	m_byteWeather	= 1;
	m_bStuntBonus   = true;
	m_fGravity		= 0.008f;
	m_iDeathDropMoney = 0;
	m_bZoneNames = false;
	m_bVehicleFriendlyFire = FALSE;
	m_iUnused = 0;

	m_bLimitGlobalChatRadius = false;
	m_fGlobalChatRadius = 10000.0f;
	m_bLimitPlayerMarkers = false;
	m_fPlayerMarkerRadius = 10000.0f;
	m_fNameTagDrawDistance = 70.0f;
	m_bDisableEnterExits = false;
	m_bObjectsNoCameraCol = false;

	m_iCurrentGameModeIndex = 0;
	m_iCurrentGameModeRepeat = 0;
	m_bFirstGameModeLoaded = FALSE;

	m_pScriptTimers = new CScriptTimers;
	m_pHttpRequests = new CHttpRequests;

	#ifndef WIN32
		m_dElapsedTime = 0.0;
	#endif

	if(pConsole->GetIntVariable("maxplayers") > MAX_PLAYERS) {
		pConsole->SetIntVariable("maxplayers", MAX_PLAYERS);
	}

	CHAR *szBindAddress = pConsole->GetStringVariable("bind");
	if (szBindAddress && szBindAddress[0] == 0)
		szBindAddress = NULL;

	WORD wPort = pConsole->GetIntVariable("port");
	WORD wMaxPlayers = pConsole->GetIntVariable("maxplayers");
	BOOL bLanMode = pConsole->GetBoolVariable("lanmode");

	// Setup RakNet
	m_pRak = RakNetworkFactory::GetRakServerInterface();

	// Register our RPC handlers
	RegisterRPCs(m_pRak);

	dwStartTick = RakNet::GetTime();

	m_iLastTickCount = GetTime();
	m_iTickCounter = 0;
	m_iTicksPerSecond = 0;

	SetDatagramPort(wPort);

	if(!m_pRak->SetMTUSize(iMtuSize)) {
		logprintf("Can't set the fucking MTU");
	}

	if (!m_pRak->Start(wMaxPlayers, 0, iSleep, wPort, szBindAddress))
	{
		if (szBindAddress)
			logprintf("Unable to start server on %s:%d. Port in use?", 
							szBindAddress, wPort);
		else
			logprintf("Unable to start server on port: %d. Port in use?", wPort);
		return;
	}
	
	LoadBanList();

	if(!SetNextScriptFile(NULL)) {
		logprintf("I couldn't load any gamemode scripts. Please verify your server.cfg");
		logprintf("It needs a gamemode0 line at the very least.");
		fcloseall();
		exit(1);
	}
		
	m_pRak->StartOccasionalPing();

	char* szPass = pConsole->GetStringVariable("password");
	if ((szPass) && (szPass[0] != 0)) { 
		m_pRak->SetPassword(szPass);
	}

	char szTime[256];
	sprintf(szTime, "%02d:%02d", m_byteWorldTime, 0);
	pConsole->AddStringVariable("worldtime", CON_VARFLAG_RULE, szTime);

	// Define LAN mode
	if(bLanMode) {
		m_bLanMode = TRUE;
	}

	char szScriptFiles[512];
	int len;

	#ifdef WIN32
		GetCurrentDirectory(sizeof(szScriptFiles), szScriptFiles);
		len = strlen(szScriptFiles);
		if (szScriptFiles[len-1] != '\\')
		{
			szScriptFiles[len] = '\\';
			szScriptFiles[len+1] = '\0';
		}
		strcat(szScriptFiles, "scriptfiles\\");
		SetEnvironmentVariable("AMXFILE", szScriptFiles);
	#else
		getcwd(szScriptFiles, sizeof(szScriptFiles));
		len = strlen(szScriptFiles);
		if (szScriptFiles[len-1] != '/')
		{
			szScriptFiles[len] = '/';
			szScriptFiles[len+1] = '\0';
		}
		strcat(szScriptFiles, "scriptfiles/");
		setenv("AMXFILE", szScriptFiles, 1);
	#endif

	// Filterscripts are now entirely controlled from here, were all done from Gamemode before
	m_pFilterScripts = new CFilterScripts();
	
	if (szBindAddress) {
		printf( "\nStarted server on %s:%d, with maxplayers: %d lanmode is %s.\n\n",
			szBindAddress, wPort, wMaxPlayers, bLanMode?"ON":"OFF" );
	} else {
		printf( "\nStarted server on port: %d, with maxplayers: %d lanmode is %s.\n\n",
			wPort, wMaxPlayers, bLanMode?"ON":"OFF" );
	}

	m_iGameState = GAMESTATE_STOPPED;
}

//----------------------------------------------------
// 0x494ab0

CNetGame::~CNetGame()
{
	logprintf("--- Server Shutting Down.");

	SAFE_DELETE(m_pGameMode);
	SAFE_DELETE(m_pFilterScripts);
	SAFE_DELETE(m_pScriptTimers);
	SAFE_DELETE(m_pHttpRequests);
	SAFE_DELETE(m_pLabelPool);
	SAFE_DELETE(m_pVehiclePool);
	SAFE_DELETE(m_pPlayerPool);
	SAFE_DELETE(m_pObjectPool);
	SAFE_DELETE(m_pPickupPool);
	SAFE_DELETE(m_pMenuPool);
	SAFE_DELETE(m_pTextPool);
	SAFE_DELETE(m_pGangZonePool);
	SAFE_DELETE(m_pActorPool);
	
	m_pRak->Disconnect(100);
	UnRegisterRPCs(m_pRak);
	RakNetworkFactory::DestroyRakServerInterface(m_pRak);
}

//----------------------------------------------------
// 0x4933b0

void CNetGame::LoadAllFilterscripts()
{
	logprintf("");
	logprintf("Filterscripts");
	logprintf("---------------");
	int iScriptCount = 0;
	char* szFilterScript = strtok(pConsole->GetStringVariable("filterscripts"), " ");
	while (szFilterScript)
	{
		//char szFilterScriptFile[255];
		//sprintf(szFilterScriptFile, "filterscripts/%s.amx", szFilterScript);
		logprintf("  Loading filterscript '%s.amx'...", szFilterScript);
		if (m_pFilterScripts->LoadFilterScript(szFilterScript)) //File))
		{
			iScriptCount++;
		} else {
			logprintf("  Unable to load filterscript '%s.amx'.", szFilterScript);
		}
		szFilterScript = strtok(NULL, " ");
	}
	logprintf("  Loaded %d filterscripts.\n", iScriptCount);
}

//----------------------------------------------------
// 0x493460

char *CNetGame::GetNextScriptFile()
{
	char *szTemp;
	char szCurGameModeConsoleVar[64];
	m_iCurrentGameModeIndex++;

	sprintf(szCurGameModeConsoleVar,"gamemode%u",m_iCurrentGameModeIndex);
	szTemp = strtok(pConsole->GetStringVariable(szCurGameModeConsoleVar), " ");

	// if the var isn't there then cycle back to 0
	if(!szTemp || !strlen(szTemp)) {
		m_iCurrentGameModeIndex = 0;				
		sprintf(szCurGameModeConsoleVar,"gamemode%u",m_iCurrentGameModeIndex);
		szTemp = strtok(pConsole->GetStringVariable(szCurGameModeConsoleVar), " "); //"gamemode0");
	}

	// if it's still NULL then we've got an error.
	if(!szTemp || !strlen(szTemp)) return NULL;
	return szTemp;

}

//----------------------------------------------------
// 0x493520

BOOL CNetGame::SetNextScriptFile(char *szFile)
{
	//char szCurGameModeConsoleVar[64];
	char szConfigFileName[64];
	char *szTemp;
	int  iConfigRepeatCount=0;

	if(NULL == szFile) { 
		// rotate by config

		if(m_iCurrentGameModeRepeat || !m_bFirstGameModeLoaded) { 
			// repeats of this script, cycle to the current
			//m_iCurrentGameModeIndex++;
			m_iCurrentGameModeIndex--;
		}
		
		//m_iCurrentGameModeIndex--;
		szTemp = this->GetNextScriptFile();
		if (szTemp == NULL) return false;

		//logprintf("szTemp is %s\n",szTemp);

		sscanf(szTemp,"%s%d",szConfigFileName,&iConfigRepeatCount);

		// set it and verify the file is readable
		sprintf(szGameModeFile,"gamemodes/%s.amx",szConfigFileName);

		//logprintf("Set szGameModeFile to %s\n",szGameModeFile);

		if(!CanFileBeOpenedForReading(szGameModeFile)) {
			return FALSE;
		}

		if(!m_iCurrentGameModeRepeat) {
			m_iCurrentGameModeRepeat = iConfigRepeatCount;
		}

		m_iCurrentGameModeRepeat--;

		//logprintf("Repeat is %d ConfigRepeat is %d\n",m_iCurrentGameModeRepeat,iConfigRepeatCount);

		m_bFirstGameModeLoaded = TRUE;

		return TRUE;

	} else {
		// set the script from szFile
		
		// set it and verify the file is readable
		sprintf(szGameModeFile,"gamemodes/%s.amx",szFile);

		if(!CanFileBeOpenedForReading(szGameModeFile)) {
			return FALSE;
		}

		m_iCurrentGameModeRepeat = 0;

		return TRUE;
	}
}

//----------------------------------------------------
// 0x4935f0

void CNetGame::Init(BOOL bFirst)
{
	m_iSpawnsAvailable = 0;

	// Setup player pool
	if(!m_pPlayerPool) {
		m_pPlayerPool = new CPlayerPool();
	} else {
		m_pPlayerPool->ResetPlayerScoresAndMoney();
	}

	// Setup vehicle pool
	if(!m_pVehiclePool) {
		m_pVehiclePool = new CVehiclePool();
	}

	// Setup pickup pool
	if(!m_pPickupPool) {
		m_pPickupPool = new CPickupPool();
	}

	// Setup Object pool

	if (!m_pObjectPool) {
		m_pObjectPool = new CObjectPool();
	}

	// Setup Menu pool
	
	if (!m_pMenuPool) {
		m_pMenuPool = new CMenuPool();
	}
	
	if (!m_pTextPool) {
		m_pTextPool = new CTextDrawPool();
	}
	
	if (!m_pGangZonePool) {
		m_pGangZonePool = new CGangZonePool();
	}
	
	// Setup label pool
	if (!m_pLabelPool) {
		m_pLabelPool = new CLabelPool();
	}

	// Setup actor pool
	if (!m_pActorPool) {
		m_pActorPool = new CActorPool();
	}

	// Setup gamemode
	if(!m_pGameMode) {
		m_pGameMode = new CGameMode();
	}

	// Default tags/markers
	m_bShowNameTags = true;
	m_iShowPlayerMarkers = 1;
	m_bNameTagLOS = true;
	m_bUseCJWalk = false;

	// Set the default world time for clients.
	m_byteWorldTime = 12; // 12:00

	// Set the default weather
	m_byteWeather   = 1;

	m_bLimitGlobalChatRadius = false;
	m_fGlobalChatRadius = 10000.0f;
	m_bLimitPlayerMarkers = false;
	m_fPlayerMarkerRadius = 10000.0f;
	m_fNameTagDrawDistance = 70.0f;
	m_bDisableEnterExits = false;
	m_bManualVehicleEngineAndLights = false;

	if (bFirst) LoadAllFilterscripts();
	// Has to be done here as it need to be AFTER the pools but BEFORE the gamemode

	// Start the gamemode script.
	m_pGameMode->Load(szGameModeFile);

	logprintf("Number of vehicle models: %d",m_pVehiclePool->GetModelsUsed());

	// Flag we're in a running state.
	m_iGameState = GAMESTATE_RUNNING;
}

//----------------------------------------------------
// 0x494c30

void CNetGame::ShutdownForGameModeRestart()
{
	// Let the clients know the world is going down
	RakNet::BitStream bsParams;
	BroadcastRPC(RPC_ScrGamemodeRestart,&bsParams,INVALID_PLAYER_ID);

	m_pPlayerPool->DeactivateAll();
	
	SAFE_DELETE(m_pGameMode);
	SAFE_DELETE(m_pVehiclePool);
	SAFE_DELETE(m_pPickupPool);
	SAFE_DELETE(m_pObjectPool);
	SAFE_DELETE(m_pMenuPool);
	SAFE_DELETE(m_pTextPool);
	SAFE_DELETE(m_pGangZonePool);
	SAFE_DELETE(m_pLabelPool);
	SAFE_DELETE(m_pActorPool);

	fRestartWaitTime = 0.0f;
	m_bAllowWeapons = false;
	m_byteWorldTime = 12;
	m_byteWeather	= 1;
	m_fGravity		= 0.008f;
	m_iDeathDropMoney = 0;
	m_bZoneNames = false;
	m_bManualVehicleEngineAndLights = false;

	m_iGameState = GAMESTATE_RESTARTING;
}

//----------------------------------------------------
// 0x4938c0

void CNetGame::MasterServerAnnounce(float fElapsedTime)
{
	static float fRemainingTime = 0.0f;
	fRemainingTime -= fElapsedTime;

	if(fRemainingTime <= 0.0f)
	{
		char szPort[32];
		fRemainingTime = 300.0f; // 300secs = 5mins.
		sprintf(szPort,"%d",pConsole->GetIntVariable("port"));
		char *szBind = pConsole->GetStringVariable("bind");
		if(szBind && !strlen(szBind)) szBind = NULL;

#ifdef WIN32
		char szParams[256];
		sprintf(szParams,"%s",szPort);
		ShellExecute(0,"open","announce.exe",szParams,NULL,SW_HIDE);
#else
		char szAnnounceCmd[256];
		char szCurrentDir[256];
		getcwd(szCurrentDir,256);
		if(szBind) sprintf(szAnnounceCmd,"%s/announce %s %s &",szCurrentDir,szPort,szBind);
		else sprintf(szAnnounceCmd,"%s/announce %s &",szCurrentDir,szPort);
		//printf("Running announce. %s",szAnnounceCmd);
		system(szAnnounceCmd);
#endif

	}
}

//----------------------------------------------------
// 0x496890

void CNetGame::UpdateNetwork()
{
	Packet* p;
	unsigned char packetIdentifier;

	while(p=m_pRak->Receive())
	{
		packetIdentifier = GetPacketID(p);
		
		switch(packetIdentifier) {

		case ID_OPEN_CONNECTION_REQUEST:
			Packet_NewIncomingConnection(p);
			break;
		case ID_DISCONNECTION_NOTIFICATION:
			Packet_DisconnectionNotification(p);
			break;
		case ID_CONNECTION_LOST:
			Packet_ConnectionLost(p);
			break;
		case ID_MODIFIED_PACKET:
			Packet_ModifiedPacket(p);
			break;
		case ID_PLAYER_SYNC:
			Packet_PlayerSync(p);
			break;
		case ID_VEHICLE_SYNC:
			Packet_VehicleSync(p);
			break;
		case ID_PASSENGER_SYNC:
			Packet_PassengerSync(p);
			break;
		case ID_SPECTATOR_SYNC:
			Packet_SpectatorSync(p);
			break;
		case ID_BULLET_SYNC:
			Packet_BulletSync(p);
			break;
		case ID_AIM_SYNC:
			Packet_AimSync(p);
			break;
		case ID_RCON_COMMAND:
			Packet_InGameRcon(p);
			break;
		case ID_STATS_UPDATE:
			Packet_StatsUpdate(p);
			break;
		case ID_WEAPONS_UPDATE:
			Packet_WeaponsUpdate(p);
			break;
		case ID_TRAILER_SYNC:
			Packet_TrailerSync(p);
			break;
		case ID_UNOCCUPIED_SYNC:
			Packet_UnoccupiedSync(p);
			break;
		}

		m_pRak->DeallocatePacket(p);		
	}
}

//----------------------------------------------------
// 0x493960

void CNetGame::BroadcastRPC(char *szUniqueID, RakNet::BitStream *bitStream, PLAYERID ExcludedPlayer, char orderingStream)
{
	PLAYERID x = 0;

	if(!m_pPlayerPool) return;

	PacketReliability reliability = RELIABLE_ORDERED;
	if(orderingStream == 3) reliability = RELIABLE;

	int iLast = m_pPlayerPool->GetLastPlayerID();
	while(x <= iLast)
	{
		if(m_pPlayerPool->GetSlotState(x) == TRUE && x != ExcludedPlayer)
		{
			CPlayer *pPlayer = m_pPlayerPool->GetAt(x);
			if(pPlayer)
			{
				m_pRak->RPC(szUniqueID,bitStream,HIGH_PRIORITY,reliability,
					orderingStream,m_pRak->GetPlayerIDFromIndex(x),false,false);
			}
		}
		x++;
	}
}

//----------------------------------------------------
// 0x496a90

void CNetGame::Process()
{
	float fElapsedTime = GetElapsedTime();

	UpdateTickRate();
	UpdateNetwork();

	if(m_iGameState == GAMESTATE_RUNNING) 
	{
		if(m_pPlayerPool) m_pPlayerPool->Process(fElapsedTime);
		if(m_pVehiclePool) m_pVehiclePool->Process(fElapsedTime);
		if(m_pObjectPool) m_pObjectPool->Process(fElapsedTime);
		if(m_pGameMode) m_pGameMode->Frame(fElapsedTime);
		if(m_pScriptTimers) m_pScriptTimers->Process((DWORD)(fElapsedTime * 1000.0f));
		if(m_pHttpRequests) m_pHttpRequests->Process();
	} 
	else if(m_iGameState == GAMESTATE_RESTARTING) 
	{
		fRestartWaitTime += fElapsedTime;
		if(fRestartWaitTime > 12.0f) // wait 12 seconds, then restart
		{
			ReInitWhenRestarting();
		}
	}

	if (pConsole->GetBoolVariable("announce")) {
		// Announce the server to the master
		MasterServerAnnounce(fElapsedTime);
	}

	// Execute the tick event for loaded plugins
	pPlugins->DoProcessTick();

	#ifndef WIN32
		m_dElapsedTime += (double)fElapsedTime;
	#endif
}
//----------------------------------------------------
// 0x493a40

void CNetGame::BroadcastPlayerRPC(char *szUniqueID, RakNet::BitStream *bitStream, PLAYERID PlayerID, char orderingStream)
{
	PLAYERID x = 0;

	if(!m_pPlayerPool) return;


	int iLast = m_pPlayerPool->GetLastPlayerID();
	while(x <= iLast)
	{
		if(m_pPlayerPool->GetSlotState(x) == TRUE && x != PlayerID)
		{
			CPlayer *pPlayer = m_pPlayerPool->GetAt(x);
			if(pPlayer && pPlayer->IsPlayerStreamedIn(PlayerID))
			{
				m_pRak->RPC(szUniqueID,bitStream,HIGH_PRIORITY,RELIABLE_ORDERED,
					orderingStream,m_pRak->GetPlayerIDFromIndex(x),false,false);
			}
		}
		x++;
	}
}

//----------------------------------------------------
// 0x493b20

void CNetGame::BroadcastVehicleRPC(char *szUniqueID, RakNet::BitStream *bitStream, VEHICLEID VehicleID, PLAYERID ExcludedPlayer, char orderingStream)
{
	PLAYERID x = 0;

	if(!m_pPlayerPool || !m_pVehiclePool) return;


	int iLast = m_pPlayerPool->GetLastPlayerID();
	while(x <= iLast)
	{
		if(m_pPlayerPool->GetSlotState(x) == TRUE && x != ExcludedPlayer)
		{
			CPlayer *pPlayer = m_pPlayerPool->GetAt(x);
			if(pPlayer && pPlayer->IsVehicleStreamedIn(VehicleID))
			{
				m_pRak->RPC(szUniqueID,bitStream,HIGH_PRIORITY,RELIABLE_ORDERED,
					orderingStream,m_pRak->GetPlayerIDFromIndex(x),false,false);
			}
		}
		x++;
	}
}

//----------------------------------------------------
// 0x493c10

void CNetGame::SendRPC(char *szUniqueID, RakNet::BitStream *bitStream, PLAYERID PlayerID, char orderingStream)
{
	if(!m_pPlayerPool) return;

	PacketReliability reliability = RELIABLE_ORDERED;
	if(orderingStream == 3) reliability = RELIABLE;
	if(!m_pPlayerPool->GetSlotState(PlayerID)) return;

	m_pRak->RPC(szUniqueID,bitStream,HIGH_PRIORITY,reliability,
		orderingStream,m_pRak->GetPlayerIDFromIndex(PlayerID),false,false);
}

//----------------------------------------------------

void CNetGame::SendToAll(RakNet::BitStream *bitStream)
{
	m_pRak->Send(bitStream,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,1,UNASSIGNED_PLAYER_ID,true);
}

//----------------------------------------------------
// 0x493ca0

void CNetGame::SendData(RakNet::BitStream *bitStream, PLAYERID PlayerID)
{
	m_pRak->Send(bitStream,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,1,m_pRak->GetPlayerIDFromIndex(PlayerID),false);
}

//----------------------------------------------------
// 0x493cf0

BOOL CNetGame::ShouldSkipForDistance(float fDistance)
{
	if(!(fDistance < 150.0f))
	{
		int iSendRate = (fDistance < 250.0f) ? 1 : 2;
		if(rand() % iSendRate) return TRUE;
	}
	return FALSE;
}

//----------------------------------------------------
// 0x493d40

void CNetGame::BroadcastData(RakNet::BitStream *bitStream, PLAYERID ExcludedPlayer, bool bSkipForDistance)
{
	PLAYERID x = 0;

	if(!m_pPlayerPool) return;

	int iLast = m_pPlayerPool->GetLastPlayerID();
	while(x <= iLast)
	{
		if(m_pPlayerPool->GetSlotState(x) && x != ExcludedPlayer)
		{
			CPlayer *pPlayer = m_pPlayerPool->GetAt(x);
			if(pPlayer->IsPlayerStreamedIn(ExcludedPlayer))
			{
				if(bSkipForDistance)
				{
					float fDistance = m_pPlayerPool->GetDistanceFromPlayerToPlayer(ExcludedPlayer,x);
					if(!ShouldSkipForDistance(fDistance)) {
						m_pRak->Send(bitStream,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,1,m_pRak->GetPlayerIDFromIndex(x),false);
					}
				}
				else
				{
					m_pRak->Send(bitStream,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,1,m_pRak->GetPlayerIDFromIndex(x),false);
				}
			}
		}
		x++;
	}
}

//----------------------------------------------------
// 0x4963f0

void CNetGame::ReInitWhenRestarting()
{
	Init(FALSE);

	PLAYERID PlayerID=0;

	while(PlayerID != MAX_PLAYERS) {
		if(m_pPlayerPool->GetSlotState(PlayerID)) {
			m_pObjectPool->InitForPlayer(PlayerID);
			InitGameForPlayer(PlayerID);
			m_pFilterScripts->OnPlayerConnect(PlayerID);
			if(m_pGameMode) m_pGameMode->OnPlayerConnect(PlayerID);
		}
		PlayerID++;
	}
}

//----------------------------------------------------
// 0x493e50

void CNetGame::BroadcastUnoccupiedData(RakNet::BitStream *bitStream, VEHICLEID VehicleID, PLAYERID ExcludedPlayer)
{
	PLAYERID x = 0;

	if(!m_pPlayerPool || !m_pVehiclePool) return;

	CVehicle *pVehicle = m_pVehiclePool->GetAt(VehicleID);
	if(!m_pVehiclePool->GetSlotState(VehicleID) || !pVehicle) return;

	int iLast = m_pPlayerPool->GetLastPlayerID();
	while(x <= iLast)
	{
		if(m_pPlayerPool->GetSlotState(x) && x != ExcludedPlayer)
		{
			CPlayer *pPlayer = m_pPlayerPool->GetAt(x);
			if(pPlayer && pPlayer->IsVehicleStreamedIn(VehicleID))
			{
				m_pRak->Send(bitStream,HIGH_PRIORITY,UNRELIABLE_SEQUENCED,1,m_pRak->GetPlayerIDFromIndex(x),false);
			}
		}
		x++;
	}
}

//----------------------------------------------------
// 0x494dc0

void CNetGame::Packet_PlayerSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((PLAYERID)p->playerIndex);
	RakNet::BitStream bsPlayerSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE				bytePacketID=0;
	ONFOOT_SYNC_DATA	ofSync;
	
	bsPlayerSync.Read(bytePacketID);
	bsPlayerSync.Read((PCHAR)&ofSync,sizeof(ONFOOT_SYNC_DATA));

	if(pPlayer)	{
		if(!IsValidVelocity(&ofSync.vecMoveSpeed)) return;
		if(!IsValidPosition(&ofSync.vecPos)) return;
		pPlayer->StoreOnFootFullSyncData(&ofSync,0);

		CFilterScripts *pFilterScripts = m_pFilterScripts;
		CGameMode *pGameMode = m_pGameMode;

		if(pFilterScripts && pGameMode) {
			if(!pFilterScripts->OnPlayerUpdate((cell)p->playerIndex) || !pGameMode->OnPlayerUpdate((cell)p->playerIndex)) {
				if(GetPlayerPool()->GetSlotState((PLAYERID)p->playerIndex)) pPlayer->m_iUpdateFromNetwork = UPDATE_TYPE_NONE;
			}
		}
	}
}

//----------------------------------------------------
// 0x494f00

void CNetGame::Packet_AimSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((PLAYERID)p->playerIndex);
	RakNet::BitStream bsAimSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE				bytePacketID=0;
	AIM_SYNC_DATA	aimSync;
	
	bsAimSync.Read(bytePacketID);
	bsAimSync.Read((PCHAR)&aimSync,sizeof(AIM_SYNC_DATA));

	if(pPlayer)	{
		pPlayer->StoreAimSyncData(&aimSync);
	}
}

//----------------------------------------------------
// 0x494fd0

void CNetGame::Packet_VehicleSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((PLAYERID)p->playerIndex);
	RakNet::BitStream bsVehicleSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE				bytePacketID=0;
	INCAR_SYNC_DATA	icSync;
	
	bsVehicleSync.Read(bytePacketID);
	bsVehicleSync.Read((PCHAR)&icSync,sizeof(INCAR_SYNC_DATA));

	if(pPlayer)	{
		if(icSync.VehicleID == INVALID_ID || icSync.VehicleID > MAX_VEHICLES) {
			// Syncing a manually added/bad vehicle
			KickPlayer((PLAYERID)p->playerIndex);
			return;
		}
		if(!IsValidVelocity(&icSync.vecMoveSpeed)) return;
		if(!IsValidPosition(&icSync.vecPos)) return;
		pPlayer->StoreInCarFullSyncData(&icSync,0);

		CFilterScripts *pFilterScripts = m_pFilterScripts;
		CGameMode *pGameMode = m_pGameMode;

		if(pFilterScripts && pGameMode) {
			if(!pFilterScripts->OnPlayerUpdate((cell)p->playerIndex) || !pGameMode->OnPlayerUpdate((cell)p->playerIndex)) {
				if(GetPlayerPool()->GetSlotState((PLAYERID)p->playerIndex)) pPlayer->m_iUpdateFromNetwork = UPDATE_TYPE_NONE;
			}
		}
	}
}

//----------------------------------------------------
// 0x496450

void CNetGame::Packet_InGameRcon(Packet* packet)
{
	RakNet::BitStream bsRcon((PCHAR)packet->data, packet->length, false);

	if(!GetPlayerPool()) return;

	CPlayer* pPlayer = GetPlayerPool()->GetAt((PLAYERID)packet->playerIndex);
	PLAYERID PlayerID = (PLAYERID)packet->playerIndex;

	BYTE bytePacketID=0;
	bsRcon.Read(bytePacketID);

	if (pPlayer)
	{
		char cmd[513];
		DWORD dwCmdLen = 0;
		memset(cmd,0,sizeof(cmd));

		bsRcon.Read(dwCmdLen);
		if(dwCmdLen == 0 || dwCmdLen > 256) return;
		bsRcon.Read(cmd,dwCmdLen);

		if(GetPlayerPool()->IsAdmin(PlayerID))
		{
			if (strlen(cmd) == 0)
			{
				SendClientMessage(PlayerID, 0xFFFFFFFF, "You forgot the RCON command!");
				return;
			}
			logprintf("RCON (In-Game): Player [%s] sent command: %s", GetPlayerPool()->GetPlayerName(PlayerID), cmd);
			RconUser = PlayerID;
			pConsole->Execute(cmd);
			RconUser = INVALID_PLAYER_ID;
		} else {
			char* szTemp = strtok(cmd, " ");
			if (szTemp)
			{
				if (stricmp(szTemp, "login") == 0)
				{
					szTemp = strtok(NULL, " ");
					if (szTemp)
					{
						in_addr in;
						in.s_addr = packet->playerId.binaryAddress;
						char *szIP = inet_ntoa(in);

						if(strcmp(szTemp, pConsole->GetStringVariable("rcon_password")) == 0)
						{
							if(m_pFilterScripts) m_pFilterScripts->OnRconLoginAttempt(szIP,szTemp,1);
							if(m_pGameMode) m_pGameMode->OnRconLoginAttempt(szIP,szTemp,1);
							GetPlayerPool()->SetAdmin(PlayerID);						
							logprintf("RCON (In-Game): Player #%d (%s) has logged in.", PlayerID, GetPlayerPool()->GetPlayerName(PlayerID));
							SendClientMessage(PlayerID, 0xFFFFFFFF,"SERVER: You are logged in as admin.");
						} else {
							if(m_pFilterScripts) m_pFilterScripts->OnRconLoginAttempt(szIP,szTemp,0);
							if(m_pGameMode) m_pGameMode->OnRconLoginAttempt(szIP,szTemp,0);
							logprintf("RCON (In-Game): Player #%d (%s) failed login.", PlayerID, GetPlayerPool()->GetPlayerName(PlayerID));
							SendClientMessage(PlayerID, 0xFFFFFFFF,"SERVER: Bad admin password. Repeated attempts will get you banned.");
						}
					}
				}
			}
		}
	}
}

//----------------------------------------------------
// 0x495140

void CNetGame::Packet_PassengerSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((PLAYERID)p->playerIndex);
	RakNet::BitStream bsPassengerSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE				bytePacketID=0;
	PASSENGER_SYNC_DATA	psSync;
	
	bsPassengerSync.Read(bytePacketID);
	bsPassengerSync.Read((PCHAR)&psSync,sizeof(PASSENGER_SYNC_DATA));

	if(pPlayer)	{
		if(psSync.VehicleID == INVALID_ID || psSync.VehicleID > MAX_VEHICLES) {
			KickPlayer((BYTE)p->playerIndex);
			return;
		}
		pPlayer->StorePassengerFullSyncData(&psSync);

		CFilterScripts *pFilterScripts = m_pFilterScripts;
		CGameMode *pGameMode = m_pGameMode;

		if(pFilterScripts && pGameMode) {
			if(!pFilterScripts->OnPlayerUpdate((cell)p->playerIndex) || !pGameMode->OnPlayerUpdate((cell)p->playerIndex)) {
				if(GetPlayerPool()->GetSlotState((PLAYERID)p->playerIndex)) pPlayer->m_iUpdateFromNetwork = UPDATE_TYPE_NONE;
			}
		}
	}
}

//----------------------------------------------------
// 0x495280

void CNetGame::Packet_SpectatorSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((PLAYERID)p->playerIndex);
	RakNet::BitStream bsSpectatorSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE				bytePacketID=0;
	SPECTATOR_SYNC_DATA	spSync;
	
	bsSpectatorSync.Read(bytePacketID);
	bsSpectatorSync.Read((PCHAR)&spSync,sizeof(SPECTATOR_SYNC_DATA));

	if(pPlayer)	{
		pPlayer->StoreSpectatorFullSyncData(&spSync);

		CFilterScripts *pFilterScripts = m_pFilterScripts;
		CGameMode *pGameMode = m_pGameMode;

		if(pFilterScripts && pGameMode) {
			if(!pFilterScripts->OnPlayerUpdate((cell)p->playerIndex) || !pGameMode->OnPlayerUpdate((cell)p->playerIndex)) {
				if(GetPlayerPool()->GetSlotState((PLAYERID)p->playerIndex)) pPlayer->m_iUpdateFromNetwork = UPDATE_TYPE_NONE;
			}
		}
	}
}

//----------------------------------------------------
// 0x4953a0

void CNetGame::Packet_TrailerSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((PLAYERID)p->playerIndex);
	RakNet::BitStream bsTrailerSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE				bytePacketID=0;
	TRAILER_SYNC_DATA	trSync;
	
	bsTrailerSync.Read(bytePacketID);
	bsTrailerSync.Read((PCHAR)&trSync,sizeof(TRAILER_SYNC_DATA));

	if(pPlayer)	{
		if(!IsValidVelocity(&trSync.vecMoveSpeed)) return;
		if(!IsValidPosition(&trSync.vecPos)) return;
		pPlayer->StoreTrailerFullSyncData(&trSync);
	}
}

//----------------------------------------------------
// 0x495490

void CNetGame::Packet_UnoccupiedSync(Packet *p)
{
	if(GetGameState() != GAMESTATE_RUNNING) return;

	PLAYERID PlayerID = (PLAYERID)p->playerIndex;
	CPlayer * pPlayer = GetPlayerPool()->GetAt(PlayerID);
	RakNet::BitStream bsUnocSync((PCHAR)p->data, p->length, false);

	BYTE					bytePacketID=0;
	UNOCCUPIED_SYNC_DATA	unSync;
	MATRIX4X4				matWorld;

	bsUnocSync.Read(bytePacketID);
	bsUnocSync.Read((PCHAR)&unSync,sizeof(UNOCCUPIED_SYNC_DATA));
	if(!pPlayer || !GetVehiclePool()->GetSlotState(unSync.VehicleID)) return;
	if(!pPlayer->IsVehicleStreamedIn(unSync.VehicleID)) return;

	CVehicle *pVehicle = GetVehiclePool()->GetAt(unSync.VehicleID);
	bool bOccupied = false;

	matWorld.pos = unSync.vecPos;
	matWorld.up = unSync.vecUp;
	matWorld.right = unSync.vecRight;

	if(unSync.byteSeatID == 0)
	{
		if(pVehicle->IsOccupied()) return;
		if(GetVehiclePool()->GetClosestPlayer(unSync.VehicleID) != PlayerID) return;
		bOccupied = false;
	}
	else
	{
		if(pVehicle->HasDriver()) return;
		bOccupied = true;
	}

	CFilterScripts *pFilterScripts = m_pFilterScripts;
	CGameMode *pGameMode = m_pGameMode;

	if(pFilterScripts && pGameMode)
	{
		int iFilterRet = 1;
		int iGameRet = 1;

		iFilterRet = pFilterScripts->OnUnoccupiedVehicleUpdate(unSync.VehicleID,(cell)p->playerIndex,unSync.byteSeatID,&pVehicle->m_vecPos,&unSync.vecPos,&unSync.vecMoveSpeed);
		if(iFilterRet) iGameRet = pGameMode->OnUnoccupiedVehicleUpdate(unSync.VehicleID,(cell)p->playerIndex,unSync.byteSeatID,&pVehicle->m_vecPos,&unSync.vecPos,&unSync.vecMoveSpeed);
		if(iFilterRet && iGameRet)
		{
			pVehicle->Update(PlayerID,&matWorld,unSync.fHealth,INVALID_ID,bOccupied);
			pPlayer->StoreUnoccupiedSyncData(&unSync);
		}
	}
}

//----------------------------------------------------
// 0x4956d0

void CNetGame::Packet_BulletSync(Packet *p)
{
	if(GetGameState() != GAMESTATE_RUNNING) return;

	CPlayer * pPlayer = GetPlayerPool()->GetAt((PLAYERID)p->playerIndex);
	RakNet::BitStream bsBulletSync((PCHAR)p->data, p->length, false);

	if(!pPlayer) return;

	BYTE				bytePacketID=0;
	BULLET_SYNC_DATA	btSync;

	bsBulletSync.Read(bytePacketID);
	bsBulletSync.Read((PCHAR)&btSync,sizeof(BULLET_SYNC_DATA));

	if(btSync.byteHitType == BULLET_HIT_TYPE_OBJECT)
	{
		if(pNetGame->GetObjectPool()->GetAt(btSync.wHitID)) {
			btSync.byteHitType = BULLET_HIT_TYPE_OBJECT;
		} else if(pNetGame->GetObjectPool()->GetAtIndividual((PLAYERID)p->playerIndex,btSync.wHitID)) {
			btSync.byteHitType = BULLET_HIT_TYPE_PLAYER_OBJECT;
		}
	}

	if(pPlayer)
	{
	memcpy(&pPlayer->m_LastBullet,&btSync,sizeof(BULLET_SYNC_DATA));

	CFilterScripts *pFilterScripts = m_pFilterScripts;
	CGameMode *pGameMode = m_pGameMode;

	int iFilterRet = 1;
	int iGameRet = 1;

	iFilterRet = pFilterScripts->OnPlayerWeaponShot((cell)p->playerIndex,btSync.byteWeaponID,btSync.byteHitType,btSync.wHitID,&btSync.vecHitOffset);
	if(iFilterRet) iGameRet = pGameMode->OnPlayerWeaponShot((cell)p->playerIndex,btSync.byteWeaponID,btSync.byteHitType,btSync.wHitID,&btSync.vecHitOffset);

	if(iFilterRet && iGameRet)
	{
		pPlayer->ProcessBulletSync(&btSync);
	}
	}
}

//----------------------------------------------------
// 0x495860

void CNetGame::Packet_StatsUpdate(Packet *p)
{
	RakNet::BitStream bsStats((PCHAR)p->data, p->length, false);
	CPlayerPool *pPlayerPool = GetPlayerPool();
	PLAYERID PlayerID = (PLAYERID)p->playerIndex;
	int iMoney;
	int iDrunkLevel;
	BYTE bytePacketID;

	bsStats.Read(bytePacketID);
	bsStats.Read(iMoney);
	bsStats.Read(iDrunkLevel);

	if(pPlayerPool) {
		if(pPlayerPool->GetSlotState(PlayerID)) {
			pPlayerPool->SetPlayerMoney(PlayerID,iMoney);
			pPlayerPool->SetPlayerDrunkLevel(PlayerID,iDrunkLevel);
		}
	}	
}

//----------------------------------------------------
// 0x493f50

void CNetGame::Packet_NewIncomingConnection(Packet* packet)
{
	if(!packet) return;

	logprintf("[connection] incoming connection: %s id: %u",packet->playerId.ToString(),packet->playerIndex);

	if(m_pGameMode && m_pFilterScripts)
	{
		m_pFilterScripts->OnIncomingConnection(packet->playerIndex,packet->playerId.ToString(false),packet->playerId.port);
		m_pGameMode->OnIncomingConnection(packet->playerIndex,packet->playerId.ToString(false),packet->playerId.port);
	}
}

//----------------------------------------------------
// 0x493fd0

void CNetGame::Packet_DisconnectionNotification(Packet* packet)
{
	m_pPlayerPool->Delete((PLAYERID)packet->playerIndex,1);
}

//----------------------------------------------------
// 0x495940

void CNetGame::Packet_WeaponsUpdate(Packet *p)
{
	RakNet::BitStream bsData((PCHAR)p->data, p->length, false);
	CPlayerPool *pPlayerPool = GetPlayerPool();
	PLAYERID PlayerID = (PLAYERID)p->playerIndex;

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE byteLength = 0; // Should be number of changed weapons
	if(p->length > 3) byteLength = (p->length - 3) / 4;
	
	BYTE bytePacketID;
	WORD wordAmmo;
	PLAYERID TargetPlayerID;
	WORD wTargetActorID;
	BYTE byteIndex;
	BYTE byteWeapon;

	bsData.Read(bytePacketID);
	
	if (pPlayerPool)
	{
		if (pPlayerPool->GetSlotState(PlayerID))
		{
			CPlayer* pPlayer = pPlayerPool->GetAt(PlayerID);
			if (pPlayer)
			{
				bsData.Read(TargetPlayerID);
				bsData.Read(wTargetActorID);
				pPlayer->m_TargetPlayerID = TargetPlayerID;
				pPlayer->m_TargetActorID = wTargetActorID;

				while (byteLength)
				{
					bsData.Read(byteIndex);
					bsData.Read(byteWeapon);
					bsData.Read(wordAmmo);
					if (byteIndex < (BYTE)13)
					{
						pPlayer->m_dwSlotAmmo[byteIndex] = (DWORD)wordAmmo;
						pPlayer->m_byteSlotWeapon[byteIndex] = byteWeapon;
					}
					byteLength--;
				}
			}
		}
	}
}

//----------------------------------------------------
// 0x493ff0

void CNetGame::Packet_ConnectionLost(Packet* packet)
{
	m_pPlayerPool->Delete((PLAYERID)packet->playerIndex,0);
}

//----------------------------------------------------

void CNetGame::Packet_RemotePortRefused(Packet* packet)
{
	logprintf("Remote Port Refused for Player: %u\n", packet->playerIndex);
}

//----------------------------------------------------
// 0x496740

void CNetGame::ProcessClientJoin(PLAYERID PlayerID)
{
	// Perform all init operations.
	if(GetGameState() == GAMESTATE_RUNNING) {
		if(pArtwork) {
			pArtwork->InitForPlayer(PlayerID); // give them all the custom models
		} else {
			m_pObjectPool->InitForPlayer(PlayerID); // give them all the existing map objects
			m_pPlayerPool->GetAt(PlayerID)->m_bHasJoined = TRUE;
		}
		m_pMenuPool->ResetPlayer(PlayerID); // Mark them as requiring menus
		InitGameForPlayer(PlayerID);
		m_pPlayerPool->InitPlayersForPlayer(PlayerID); // let them know who's on the server
	} 
	else if(GetGameState() == GAMESTATE_RESTARTING)
	{
		if(pArtwork) pArtwork->InitForPlayer(PlayerID);
		InitGameForPlayer(PlayerID);
		m_pPlayerPool->InitPlayersForPlayer(PlayerID); // let them know who's on the server
		// Tell them that the world is currently restarting.
		RakNet::BitStream bsParams;
		::PlayerID sender = m_pRak->GetPlayerIDFromIndex(PlayerID);
		m_pRak->RPC(RPC_ScrGamemodeRestart, &bsParams, HIGH_PRIORITY,
			RELIABLE,0,sender,false,false);
	}
}

//----------------------------------------------------
// 0x495ae0

void CNetGame::SendClientMessage(PLAYERID PlayerID, DWORD dwColor, char* szMessage, ...)
{
	va_list va;
	char szBuffer[1024];
	memset(szBuffer,0,sizeof(szBuffer));
	va_start(va, szMessage);
	vsprintf(szBuffer, szMessage, va);
	va_end(va);

	RakNet::BitStream bsParams;
	DWORD dwStrLen = strlen(szBuffer);

	bsParams.Write(dwColor);
	bsParams.Write(dwStrLen);
	bsParams.Write(szBuffer, dwStrLen);
	SendRPC(RPC_ClientMessage, &bsParams, PlayerID, 3);
}

//----------------------------------------------------
// 0x495be0

void CNetGame::SendClientMessageNoFormat(PLAYERID PlayerID, DWORD dwColor, char* szMessage)
{
	RakNet::BitStream bsParams;
	DWORD dwStrLen = strlen(szMessage);

	bsParams.Write(dwColor);
	bsParams.Write(dwStrLen);
	bsParams.Write(szMessage, dwStrLen);
	SendRPC(RPC_ClientMessage, &bsParams, PlayerID, 3);
}

//----------------------------------------------------
// 0x495cc0

void CNetGame::SendClientMessageToAll(DWORD dwColor, char* szMessage, ...)
{
	va_list va;
	char szBuffer[1024];
	memset(szBuffer,0,sizeof(szBuffer));
	va_start(va, szMessage);
	vsprintf(szBuffer, szMessage, va);
	va_end(va);

	RakNet::BitStream bsParams;
	DWORD dwStrLen = strlen(szBuffer);

	bsParams.Write(dwColor);
	bsParams.Write(dwStrLen);
	bsParams.Write(szBuffer, dwStrLen);
	BroadcastRPC(RPC_ClientMessage, &bsParams, INVALID_PLAYER_ID, 3);
}

//----------------------------------------------------
// 0x495dc0

void CNetGame::InitGameForPlayer(PLAYERID PlayerID)
{
	RakNet::BitStream bsInitGame;
	bool bLanMode = false;

	if(m_bLanMode) bLanMode = true;

	bsInitGame.Write(m_bZoneNames);
	bsInitGame.Write(m_bUseCJWalk);
	bsInitGame.Write(m_bAllowWeapons);
	bsInitGame.Write(m_bLimitGlobalChatRadius);
	bsInitGame.Write(m_fGlobalChatRadius);
	bsInitGame.Write(m_bStuntBonus);
	bsInitGame.Write(m_fNameTagDrawDistance);
	bsInitGame.Write(m_bDisableEnterExits);
	bsInitGame.Write(m_bNameTagLOS);
	bsInitGame.Write(m_bManualVehicleEngineAndLights);
	bsInitGame.Write(m_iSpawnsAvailable);
	bsInitGame.Write(PlayerID); // send them their own player ID so they know.
	bsInitGame.Write(m_bShowNameTags);
	bsInitGame.Write(m_iShowPlayerMarkers);
	bsInitGame.Write(m_byteWorldTime);
	bsInitGame.Write(m_byteWeather);
	bsInitGame.Write(m_fGravity);
	bsInitGame.Write(bLanMode);
	bsInitGame.Write(m_iDeathDropMoney);
	bsInitGame.Write(false);
	bsInitGame.Write(iOnFootRate);
	bsInitGame.Write(iInCarRate);
	bsInitGame.Write(iWeaponRate);
	bsInitGame.Write(iMultiplier);
	bsInitGame.Write(iLagCompMode);
	
	char* szHostName = pConsole->GetStringVariable("hostname");
	if(szHostName) {
		BYTE byteStrLen = strlen(szHostName);
		bsInitGame.Write(byteStrLen);
		bsInitGame.Write(szHostName, byteStrLen);
	} else {
		bsInitGame.Write((BYTE)0);
	}

	BYTE byteModelCount[212];
	memset(byteModelCount,0,sizeof(byteModelCount));
	CVehiclePool *pVehiclePool = m_pVehiclePool;
	if(pVehiclePool) memcpy(byteModelCount,pVehiclePool->m_byteModelCount,sizeof(byteModelCount));
	bsInitGame.Write((PCHAR)byteModelCount,sizeof(byteModelCount));

	bsInitGame.Write(m_bVehicleFriendlyFire);

	SendRPC(RPC_InitGame,&bsInitGame,PlayerID,2);
}

//----------------------------------------------------
// 0x496170

void CNetGame::SetWorldTime(BYTE byteHour)
{
	RakNet::BitStream bsTime;

	m_byteWorldTime = byteHour;
	bsTime.Write(m_byteWorldTime);
	BroadcastRPC(RPC_ScrSetWorldTime,&bsTime,INVALID_PLAYER_ID);

	char szTime[256];
	sprintf(szTime, "%02d:%02d", m_byteWorldTime, 0);
	pConsole->SetStringVariable("worldtime", szTime);
}

//----------------------------------------------------
// 0x496240

void CNetGame::SetWeather(BYTE byteWeather)
{
	RakNet::BitStream bsWeather;
	m_byteWeather = byteWeather;
	bsWeather.Write(m_byteWeather);
	BroadcastRPC(RPC_ScrSetWeather, &bsWeather, INVALID_PLAYER_ID);
	
	char szWeather[128];
	sprintf(szWeather, "%d", m_byteWeather);
	
	pConsole->SetStringVariable("weather", szWeather);
}

//----------------------------------------------------
// 0x494010

void CNetGame::Packet_ModifiedPacket(Packet* packet)
{
	logprintf("Packet was modified, sent by id: %d, ip: %s", 
					(unsigned int)packet->playerIndex, packet->playerId.ToString());
}

//----------------------------------------------------
// 0x496310

void CNetGame::SetGravity(float fGravity)
{
	m_fGravity =		fGravity;
	RakNet::BitStream	bsGravity;
	bsGravity.Write(m_fGravity);
		
	char szGravity[128];
	sprintf(szGravity, "%f", m_fGravity);

	pConsole->SetStringVariable("gravity", szGravity);
	BroadcastRPC(RPC_ScrSetGravity, &bsGravity, INVALID_PLAYER_ID);
}

//----------------------------------------------------
// 0x494040

void CNetGame::KickPlayer(PLAYERID KickPlayer)
{
	if(KickPlayer < MAX_PLAYERS)
	{
		PlayerID plr = GetRakServer()->GetPlayerIDFromIndexAnyState(KickPlayer);
		if(plr != UNASSIGNED_PLAYER_ID) GetRakServer()->Kick(plr);
		if(m_pPlayerPool->GetSlotState(KickPlayer)) m_pPlayerPool->Delete(KickPlayer,2);
	}
}

//----------------------------------------------------
// 0x4940c0

void CNetGame::AddToBanList(char *ip_mask, unsigned long ulTime)
{
	m_pRak->AddToBanList(ip_mask,ulTime);
}

//----------------------------------------------------
// 0x4940d0

void CNetGame::RemoveFromBanList(char *ip_mask)
{
	m_pRak->RemoveFromBanList(ip_mask);
}

//----------------------------------------------------
// 0x4940e0

void CNetGame::AddBan(char * nick, char * ip_mask, char * reason)
{
	const struct tm *tm;
	time_t now;
	now = time(NULL);
	tm = localtime(&now);
	char *s;
	s = new char[256];
	strftime(s, 256, "[%d/%m/%y | %H:%M:%S]", tm);

	m_pRak->AddToBanList(ip_mask);
	
	FILE * fileBanList = fopen("samp.ban","a");
	if(!fileBanList) return;
	
	fprintf(fileBanList,"%s %s %s - %s\n", ip_mask, s, nick, reason);
	fclose(fileBanList);

	delete [] s;
}

//----------------------------------------------------
// 0x494180

void CNetGame::RemoveBan(char* ip_mask)
{
	m_pRak->RemoveFromBanList(ip_mask);
	
	FILE* fileBanList = fopen("samp.ban", "r");
	FILE* fileWriteList = fopen("samp.ban.temp", "w");
	if(!fileBanList || !fileWriteList) return;
	
	char line[256];
	char line2[256];
	char* ip;
	
	while(!feof(fileBanList))
	{
		if (fgets(line, 256, fileBanList))
		{
			strcpy(line2, line);
			ip = strtok(line, " \t");
			if (strcmp(ip_mask, ip) != 0)
			{
				fprintf(fileWriteList, "%s", line2);
			}
		}
	}
	fclose(fileBanList);
	fclose(fileWriteList);
	remove("samp.ban");
	rename("samp.ban.temp", "samp.ban");
}

//----------------------------------------------------
// 0x4942b0

void CNetGame::LoadBanList()
{
	m_pRak->ClearBanList();

	FILE * fileBanList = fopen("samp.ban","r");

	if(!fileBanList) {
		return;
	}

	char tmpban_ip[256];

	while(!feof(fileBanList)) {
		if (fgets(tmpban_ip,256,fileBanList)) {
			int len = strlen(tmpban_ip);
			if (len > 0 && tmpban_ip[len - 1] == '\n')
				tmpban_ip[len - 1] = 0;
			len = strlen(tmpban_ip);
			if (len > 0 && tmpban_ip[len - 1] == '\r')
				tmpban_ip[len - 2] = 0;
			if (tmpban_ip[0] != 0 && tmpban_ip[0] != '#') {
				char *ban_ip = strtok(tmpban_ip, " \t");
				m_pRak->AddToBanList(ban_ip);
			}
		}
	}

	logprintf("");
	logprintf("Ban list");
	logprintf("--------");
	logprintf(" Loaded: samp.ban");
	logprintf("");

	fclose(fileBanList);
}

//----------------------------------------------------
// 0x4943d0

int CNetGame::AddSpawn(PLAYER_SPAWN_INFO *pSpawnInfo)
{
	if (m_iSpawnsAvailable < MAX_SPAWNS)
	{
		memcpy(&m_AvailableSpawns[m_iSpawnsAvailable],pSpawnInfo,sizeof(PLAYER_SPAWN_INFO));
		return m_iSpawnsAvailable++;
	}
	return MAX_SPAWNS;
}

//----------------------------------------------------
// 0x494420

const PCHAR CNetGame::GetWeaponName(int iWeaponID)
{
	switch(iWeaponID) { 
      case WEAPON_BRASSKNUCKLE: 
         return "Brass Knuckles"; 
      case WEAPON_GOLFCLUB: 
         return "Golf Club"; 
      case WEAPON_NITESTICK: 
         return "Nite Stick"; 
      case WEAPON_KNIFE: 
         return "Knife"; 
      case WEAPON_BAT: 
         return "Baseball Bat"; 
      case WEAPON_SHOVEL: 
         return "Shovel"; 
      case WEAPON_POOLSTICK: 
         return "Pool Cue"; 
      case WEAPON_KATANA: 
         return "Katana"; 
      case WEAPON_CHAINSAW: 
         return "Chainsaw"; 
      case WEAPON_DILDO: 
         return "Dildo"; 
      case WEAPON_DILDO2: 
         return "Dildo"; 
      case WEAPON_VIBRATOR: 
         return "Vibrator"; 
      case WEAPON_VIBRATOR2: 
         return "Vibrator"; 
      case WEAPON_FLOWER: 
         return "Flowers"; 
      case WEAPON_CANE: 
         return "Cane"; 
      case WEAPON_GRENADE: 
         return "Grenade"; 
      case WEAPON_TEARGAS: 
         return "Teargas"; 
      case WEAPON_MOLTOV: 
         return "Molotov Cocktail"; 
      case WEAPON_COLT45: 
         return "Colt 45"; 
      case WEAPON_SILENCED: 
         return "Silenced Pistol"; 
      case WEAPON_DEAGLE: 
         return "Desert Eagle"; 
      case WEAPON_SHOTGUN: 
         return "Shotgun"; 
      case WEAPON_SAWEDOFF: 
         return "Sawn-off Shotgun"; 
      case WEAPON_SHOTGSPA: // wtf? 
         return "Combat Shotgun"; 
      case WEAPON_UZI: 
         return "UZI"; 
      case WEAPON_MP5: 
         return "MP5"; 
      case WEAPON_AK47: 
         return "AK47"; 
      case WEAPON_M4: 
         return "M4"; 
      case WEAPON_TEC9: 
         return "TEC9"; 
      case WEAPON_RIFLE: 
         return "Rifle"; 
      case WEAPON_SNIPER: 
         return "Sniper Rifle"; 
      case WEAPON_ROCKETLAUNCHER: 
         return "Rocket Launcher"; 
      case WEAPON_HEATSEEKER: 
         return "Heat Seaker"; 
      case WEAPON_FLAMETHROWER: 
         return "Flamethrower"; 
      case WEAPON_MINIGUN: 
         return "Minigun"; 
      case WEAPON_SATCHEL: 
         return "Satchel Explosives"; 
      case WEAPON_BOMB: 
         return "Bomb"; 
      case WEAPON_SPRAYCAN: 
         return "Spray Can"; 
      case WEAPON_FIREEXTINGUISHER: 
         return "Fire Extinguisher"; 
      case WEAPON_CAMERA: 
         return "Camera"; 
      case WEAPON_NIGHTVISION: 
         return "Night Vision"; 
      case WEAPON_INFRARED: 
         return "Thermal Goggles"; 
      case WEAPON_PARACHUTE: 
         return "Parachute"; 
      case WEAPON_VEHICLE: 
         return "Vehicle"; 
      case WEAPON_DROWN: 
         return "Drowned"; 
      case WEAPON_COLLISION: 
         return "Splat";
	}

	return "";
}

//----------------------------------------------------
// 0x494680

void CNetGame::UpdateTickRate()
{
	if(GetTime() - m_iLastTickCount >= 1000)
	{
		m_iLastTickCount = GetTime();
		m_iTicksPerSecond = m_iTickCounter;
		m_iTickCounter = 0;
	}
	m_iTickCounter++;
}

