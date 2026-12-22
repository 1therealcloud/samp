// @line: the assert() in GetPacketID() was on line 26 of the original file
// (__LINE__ is compiled into the binary). The original header text is unknown,
// this comment only keeps the numbering.
//
//----------------------------------------------------

#include "main.h"

float fRestartWaitTime=0.0f;

int CanFileBeOpenedForReading(char * filename);

char szGameModeFile[256];

#define LOCAL_RANGE		210.0f


//----------------------------------------------------

// This is from RakNet sources.
BYTE GetPacketID(Packet *p) 
{
	if (p==0) return 255;

	if ((unsigned char)p->data[0] == ID_TIMESTAMP) {
		if (p->length <= sizeof(unsigned char) + sizeof(unsigned long)) return 255;
		return (unsigned char) p->data[sizeof(unsigned char) + sizeof(unsigned long)];
	}
	else return (unsigned char) p->data[0];
}

//----------------------------------------------------

CNetGame::CNetGame()
{
	m_byteWorldTime = 12;

	// Init member variables
	m_pPlayerPool = NULL;
	m_pVehiclePool = NULL;
	m_pGameMode = NULL;
	m_pPickupPool = NULL;
	m_bLanMode = FALSE;

	m_iCurrentGameModeIndex = 0;
	m_iCurrentGameModeRepeat = 0;
	m_bFirstGameModeLoaded = FALSE;

	if(pConsole->GetIntVariable("maxplayers") > MAX_PLAYERS) {
		pConsole->SetIntVariable("maxplayers",MAX_PLAYERS);
	}

	// Setup RakNet
	m_pRak = RakNetworkFactory::GetRakServerInterface();
	if(!m_pRak->Start(pConsole->GetIntVariable("maxplayers"),0,5,pConsole->GetIntVariable("port")))
	{
		logprintf("Unable to start server on port: %d. Port in use?");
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
	if ((szPass) && (szPass[0] != 0) && (szPass[0] != '0')) {
		m_pRak->SetPassword(szPass);
	}

	// Register our RPC handlers
	RegisterRPCs(m_pRak);

	char szTime[256];
	sprintf(szTime, "%02d:%02d", m_byteWorldTime, 0);
	pConsole->AddStringVariable("worldtime", CON_VARFLAG_RULE, szTime);

	// Define LAN mode
	if(pConsole->GetIntVariable("lanmode") > 0) {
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
		logprintf(szScriptFiles);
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

	m_pFilterScripts = new CFilterScripts();

	logprintf("\n  Filter Scripts\n  ---------------");
	int iScriptCount = 0;
	char* szFilterScript = strtok(pConsole->GetStringVariable("filterscripts"), " ");
	while (szFilterScript)
	{
		char szFilterScriptFile[255];
		sprintf(szFilterScriptFile, "filterscripts/%s.amx", szFilterScript);
		logprintf("  Loading filter script '%s.amx'...", szFilterScript);
		if (m_pFilterScripts->LoadFilterScript(szFilterScriptFile))
		{
			iScriptCount++;
		} else {
			logprintf("  Unable to load filter script '%s.amx'.", szFilterScript);
		}
		szFilterScript = strtok(NULL, " ");
	}
	logprintf("  Loaded %d filter scripts.\n", iScriptCount);

	printf("-Started Server on port: %d, with maxplayers: %d lanmode is %s.",
		pConsole->GetIntVariable("port"), pConsole->GetIntVariable("maxplayers"),
		pConsole->GetIntVariable("lanmode")?"ON":"OFF");

	m_iGameState = GAMESTATE_STOPPED;
}

//----------------------------------------------------

CNetGame::~CNetGame()
{
	printf("--- Server Shutting Down.");

	SAFE_DELETE(m_pFilterScripts);
	SAFE_DELETE(m_pPickupPool);
	SAFE_DELETE(m_pVehiclePool);
	SAFE_DELETE(m_pPlayerPool);
	SAFE_DELETE(m_pGameMode);

	UnRegisterRPCs(m_pRak);
	RakNetworkFactory::DestroyRakServerInterface(m_pRak);
}

//----------------------------------------------------
// script file to be used. If szFile is NULL, it
// will attempt to rotate scripts as per configuration.
// returns FALSE if it was not able to set the script,
// true otherwise.

BOOL CNetGame::SetNextScriptFile(char *szFile)
{
	char szCurGameModeConsoleVar[64];
	char szConfigFileName[64];
	char *szTemp;
	int  iConfigRepeatCount=0;

	if(NULL == szFile) { 
		// rotate by config

		if(!m_iCurrentGameModeRepeat && m_bFirstGameModeLoaded) { 
			// no more repeats of this script, cycle to the next
			m_iCurrentGameModeIndex++;
		}

		sprintf(szCurGameModeConsoleVar,"gamemode%u",m_iCurrentGameModeIndex);
		szTemp = pConsole->GetStringVariable(szCurGameModeConsoleVar);

		// if the var isn't there then cycle back to 0
		if(!szTemp || !strlen(szTemp)) {
			m_iCurrentGameModeIndex = 0;
			sprintf(szCurGameModeConsoleVar,"gamemode%u",m_iCurrentGameModeIndex);
			szTemp = pConsole->GetStringVariable(szCurGameModeConsoleVar);
		}

		// if it's still NULL then we've got an error.
		if(!szTemp || !strlen(szTemp)) return FALSE;

		sscanf(szTemp,"%s%d",szConfigFileName,&iConfigRepeatCount);

		// set it and verify the file is readable
		sprintf(szGameModeFile,"gamemodes/%s.amx",szConfigFileName);

		if(!CanFileBeOpenedForReading(szGameModeFile)) {
			return FALSE;
		}

		if(!m_iCurrentGameModeRepeat) {
			m_iCurrentGameModeRepeat = iConfigRepeatCount;
		}

		m_iCurrentGameModeRepeat--;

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

void CNetGame::Init()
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

	// Setup gamemode
	if(!m_pGameMode) {
		m_pGameMode = new CGameMode();
	}

	// Default tags/markers
	m_byteShowNameTags = TRUE;
	m_byteShowPlayerMarkers = TRUE;

	// Set the default world time for clients.
	m_byteWorldTime = 12; // 12:00

	// Start the gamemode script.
	m_pGameMode->Load(szGameModeFile);

	// Flag we're in a running state.
	m_iGameState = GAMESTATE_RUNNING;
}

//----------------------------------------------------

void CNetGame::ShutdownForGameModeRestart()
{
	// Let the clients know the world is going down
	RakNet::BitStream bsParams;
	GetRakServer()->RPC("GameModeRestart",&bsParams,HIGH_PRIORITY,
		RELIABLE,0,UNASSIGNED_PLAYER_ID,true,false);

	m_pPlayerPool->DeactivateAll();

	SAFE_DELETE(m_pVehiclePool);
	SAFE_DELETE(m_pPickupPool);
	SAFE_DELETE(m_pGameMode);

	m_pVehiclePool = NULL;
	m_pPickupPool = NULL;
	fRestartWaitTime = 0.0f;

	m_iGameState = GAMESTATE_RESTARTING;
}

//----------------------------------------------------

void CNetGame::ReInitWhenRestarting()
{
	Init();

	BYTE bytePlayerID=0;

	while(bytePlayerID != MAX_PLAYERS) {
		if(m_pPlayerPool->GetSlotState(bytePlayerID)) {
			m_pVehiclePool->InitForPlayer(bytePlayerID); // give them all the existing vehicles
			m_pPickupPool->InitForPlayer(bytePlayerID);
			InitGameForPlayer(bytePlayerID);
			m_pFilterScripts->OnPlayerConnect(bytePlayerID);
			m_pGameMode->OnPlayerConnect(bytePlayerID);
		}
		bytePlayerID++;
	}
}

//----------------------------------------------------

#ifdef WIN32

#pragma comment(lib, "winmm.lib")
float GetElapsedTime()
{
	static BOOL bTimerInit = false;
	static BOOL bUsingOPF  = false;
	static LONGLONG nTicksPerSec = 0;

	if (!bTimerInit)
	{
		bTimerInit = true;
		LARGE_INTEGER qwTicksPerSec;
		bUsingOPF = QueryPerformanceFrequency(&qwTicksPerSec);
		if (bUsingOPF) nTicksPerSec = qwTicksPerSec.QuadPart;
	}

	if (bUsingOPF)
	{
		LARGE_INTEGER qwTime;
		QueryPerformanceCounter(&qwTime);
		static LONGLONG llLastTime = qwTime.QuadPart;
		double fElapsedTime = (double)(qwTime.QuadPart - llLastTime) / (double) nTicksPerSec;
		llLastTime = qwTime.QuadPart;
		return (float)fElapsedTime;
	} else {
		double fTime = timeGetTime() * 0.001;
		static double fLastTime = fTime;
		double fElapsedTime = (double)(fTime - fLastTime);
		fLastTime = fTime;
		return (float)fElapsedTime;
	}
}

#else

float GetElapsedTime()
{
	static timeval lasttv;
	timeval tv;
	float fRet;

    gettimeofday(&tv, NULL);

	if (!timerisset(&lasttv)) memcpy(&lasttv, &tv, sizeof(timeval));

	fRet = (float)((tv.tv_sec - lasttv.tv_sec) * 1000000) + (tv.tv_usec - lasttv.tv_usec);
	fRet /= 1000000.0f;
	
	memcpy(&lasttv,&tv,sizeof(timeval));

    return fRet;
}

#endif // WIN32

//----------------------------------------------------

void CNetGame::MasterServerAnnounce(float fElapsedTime)
{
	static float fRemainingTime = 0.0f;
	fRemainingTime -= fElapsedTime;
	char szPort[32];

	if(fRemainingTime <= 0.0f)
	{
		fRemainingTime = 300.0f; // 300secs = 5mins.
		sprintf(szPort,"%d",pConsole->GetIntVariable("port"));

#ifdef WIN32
		ShellExecute(0,"open","announce.exe",szPort,NULL,SW_HIDE);
#else
		char szCurrentDir[256];
		char szAnnounceCmd[256];
		getcwd(szCurrentDir,256);
		sprintf(szAnnounceCmd,"%s/announce %s &",szCurrentDir,szPort);
		//printf("Running announce. %s",szAnnounceCmd);
		system(szAnnounceCmd);
#endif

	}
}

//----------------------------------------------------

void CNetGame::Process()
{
	float fElapsedTime = GetElapsedTime();

	UpdateNetwork();

	if(m_iGameState == GAMESTATE_RUNNING) 
	{
		m_pPlayerPool->Process();
		m_pVehiclePool->Process();
		m_pGameMode->Frame(fElapsedTime);
	} 
	else if(m_iGameState == GAMESTATE_RESTARTING) 
	{
		fRestartWaitTime += fElapsedTime;
		if(fRestartWaitTime > 12.0f) // wait 12 seconds, then restart
		{
			ReInitWhenRestarting();
		}
	}

	if(!m_bLanMode) {
		// Announce the server to the master
		MasterServerAnnounce(fElapsedTime);
	}
}

//----------------------------------------------------
// UPDATE NETWORK
//----------------------------------------------------

void CNetGame::UpdateNetwork()
{
	Packet* p;
	unsigned char packetIdentifier;

	while(p=m_pRak->Receive())
	{
		packetIdentifier = GetPacketID(p);
		
		switch(packetIdentifier) {

		case ID_NEW_INCOMING_CONNECTION:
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
		case ID_REMOTE_PORT_REFUSED:
			Packet_RemotePortRefused(p);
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
		case ID_AIM_SYNC:
			Packet_AimSync(p);
			break;
		case ID_RCON_COMMAND:
			Packet_InGameRcon(p);
			break;
		case ID_STATS_UPDATE:
			Packet_StatsUpdate(p);
			break;
		}

		m_pRak->DeallocatePacket(p);		
	}
}

//----------------------------------------------------

void CNetGame::BroadcastData( RakNet::BitStream *bitStream,
							  PacketPriority priority,
							  PacketReliability reliability,
							  char orderingStream,
							  BYTE byteExcludedPlayer )
{
	// Use UNASSIGNED_PLAYER_ID to broadcast to all.

	BYTE x=0;
	float fDistance;
	BOOL bSend;
	int r=0;

	while(x!=MAX_PLAYERS)
	{
		if( (m_pPlayerPool->GetSlotState(x) == TRUE) && 
			(x != byteExcludedPlayer) )
		{
			bSend = FALSE;
			fDistance = m_pPlayerPool->GetDistanceFromPlayerToPlayer(byteExcludedPlayer,x);

			if(fDistance < LOCAL_RANGE) {
				bSend = TRUE;
			}
			else {
				// Out of range players only get an update every now and then.
				r = rand() % 15;
				if(!r) bSend = TRUE;
			}

			if(bSend) {
				m_pRak->Send(bitStream,priority,reliability,orderingStream,
					m_pRak->GetPlayerIDFromIndex(x),false);
			}
		}
		x++;
	}
}

//----------------------------------------------------
// PACKET HANDLERS
//----------------------------------------------------

void CNetGame::Packet_PlayerSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((BYTE)p->playerIndex);
	RakNet::BitStream bsPlayerSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE				bytePacketID=0;
	ONFOOT_SYNC_DATA	ofSync;
	
	bsPlayerSync.Read(bytePacketID);
	bsPlayerSync.Read((PCHAR)&ofSync,sizeof(ONFOOT_SYNC_DATA));
	
	if(pPlayer)	{
		pPlayer->StoreOnFootFullSyncData(&ofSync);
	}
}

//----------------------------------------------------

void CNetGame::Packet_AimSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((BYTE)p->playerIndex);
	RakNet::BitStream bsPlayerSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE			bytePacketID=0;
	AIM_SYNC_DATA	aimSync;
	
	bsPlayerSync.Read(bytePacketID);
	bsPlayerSync.Read((PCHAR)&aimSync,sizeof(AIM_SYNC_DATA));
		
	if(pPlayer)	{
		pPlayer->StoreAimSyncData(&aimSync);
	}
}

//----------------------------------------------------

void CNetGame::Packet_VehicleSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((BYTE)p->playerIndex);
	RakNet::BitStream bsVehicleSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE		bytePacketID=0;
	INCAR_SYNC_DATA icSync;
	
	bsVehicleSync.Read(bytePacketID);
	bsVehicleSync.Read((PCHAR)&icSync,sizeof(INCAR_SYNC_DATA));

	if(pPlayer)	{
		if(icSync.byteVehicleID == INVALID_VEHICLE_ID) {
			// Syncing a manually added/bad vehicle
			KickPlayer((BYTE)p->playerIndex);
			return;
		}
	    pPlayer->StoreInCarFullSyncData(&icSync);
	}
}

//----------------------------------------------------

void CNetGame::Packet_PassengerSync(Packet *p)
{
	CPlayer * pPlayer = GetPlayerPool()->GetAt((BYTE)p->playerIndex);
	RakNet::BitStream bsPassengerSync((PCHAR)p->data, p->length, false);

	if(GetGameState() != GAMESTATE_RUNNING) return;

	BYTE bytePacketID=0;
	PASSENGER_SYNC_DATA psSync;
	
	bsPassengerSync.Read(bytePacketID);
	bsPassengerSync.Read((PCHAR)&psSync,sizeof(PASSENGER_SYNC_DATA));

	if(pPlayer)	{
		if(psSync.byteVehicleID == INVALID_VEHICLE_ID) {
			KickPlayer((BYTE)p->playerIndex);
			return;
		}
	    pPlayer->StorePassengerFullSyncData(&psSync);
	}
}

//----------------------------------------------------

void CNetGame::Packet_StatsUpdate(Packet *p)
{
	RakNet::BitStream bsStats((PCHAR)p->data, p->length, false);
	CPlayerPool *pPlayerPool = GetPlayerPool();
	BYTE bytePlayerID = (BYTE)p->playerIndex;
	int iMoney;
	BYTE bytePacketID;

	bsStats.Read(bytePacketID);
	bsStats.Read(iMoney);

	if(pPlayerPool) {
		if(pPlayerPool->GetSlotState(bytePlayerID)) {
			pPlayerPool->SetPlayerMoney(bytePlayerID,iMoney);
		}
	}
}

//----------------------------------------------------

void CNetGame::Packet_NewIncomingConnection(Packet* packet)
{
	logprintf("New Incoming Connection: %d (%d)\n", packet->length, packet->playerIndex);
}

//----------------------------------------------------

void CNetGame::Packet_DisconnectionNotification(Packet* packet)
{
	m_pPlayerPool->Delete((BYTE)packet->playerIndex,1);
}

//----------------------------------------------------

void CNetGame::Packet_ConnectionLost(Packet* packet)
{
	m_pPlayerPool->Delete((BYTE)packet->playerIndex,0);	
}

//----------------------------------------------------

void CNetGame::Packet_ModifiedPacket(Packet* packet)
{
	logprintf("Modified Packet: %d\n", packet->length);
}

//----------------------------------------------------

void CNetGame::Packet_RemotePortRefused(Packet* packet)
{
	logprintf("Remote Port Refused for Player: %u\n", packet->playerIndex);
}

//----------------------------------------------------

void CNetGame::Packet_InGameRcon(Packet* packet)
{
	CPlayer* pPlayer = GetPlayerPool()->GetAt((BYTE)packet->playerIndex);
	if (pPlayer)
	{
		DWORD dwCmdLen;
		memcpy(&dwCmdLen, &packet->data[1], 4);
		char* cmd = (char*)malloc(dwCmdLen+1);
		memcpy(cmd, &packet->data[5], dwCmdLen);
		cmd[dwCmdLen] = 0;

		if(GetPlayerPool()->IsAdmin((BYTE)packet->playerIndex))
		{
			logprintf("RCON (In-Game): Player [%s] sent command: %s", GetPlayerPool()->GetPlayerName((BYTE)packet->playerIndex), cmd);
			byteRconUser = (BYTE)packet->playerIndex;
			pConsole->Execute(cmd);
			byteRconUser = INVALID_ID;
		} else {
			char* szTemp = strtok(cmd, " ");
			if (szTemp)
			{
				if (stricmp(szTemp, "login") == 0)
				{
					szTemp = strtok(NULL, " ");
					if (szTemp)
					{
						if(strcmp(szTemp, pConsole->GetStringVariable("rcon_password")) == 0)
						{
							GetPlayerPool()->SetAdmin((BYTE)packet->playerIndex);						
							logprintf("RCON (In-Game): Player #%d (%s) has logged in.", packet->playerIndex, GetPlayerPool()->GetPlayerName((BYTE)packet->playerIndex));
							SendClientMessage(packet->playerId, 0xFFFFFFFF,"SERVER: You are logged in as admin.");
						} else {
							logprintf("RCON (In-Game): Player #%d (%s) <%s> failed login.", packet->playerIndex, GetPlayerPool()->GetPlayerName((BYTE)packet->playerIndex), szTemp, pConsole->GetStringVariable("rcon_password"));
							SendClientMessage(packet->playerId, 0xFFFFFFFF,"SERVER: Bad admin password. Repeated attempts will get you banned.");
						}
					}
				}
			}
		}

		free(cmd);
	}
}

//----------------------------------------------------

void CNetGame::SendClientMessage(PlayerID pidPlayer, DWORD dwColor, char* szMessage)
{
	RakNet::BitStream bsParams;
	DWORD dwStrLen = strlen(szMessage);

	bsParams.Write(dwColor);
	bsParams.Write(dwStrLen);
	bsParams.Write(szMessage, dwStrLen);

	GetRakServer()->RPC("ClientMessage",&bsParams,HIGH_PRIORITY,RELIABLE,0,pidPlayer,false,false);
}

//----------------------------------------------------

void CNetGame::SendClientMessageToAll(DWORD dwColor, char* szMessage)
{
	RakNet::BitStream bsParams;
	DWORD dwStrLen = strlen(szMessage);

	bsParams.Write(dwColor);
	bsParams.Write(dwStrLen);
	bsParams.Write(szMessage, dwStrLen);

	GetRakServer()->RPC("ClientMessage",&bsParams,HIGH_PRIORITY,RELIABLE,0,UNASSIGNED_PLAYER_ID,true,false);
}

//----------------------------------------------------

void CNetGame::InitGameForPlayer(BYTE bytePlayerID)
{
	RakNet::BitStream bsInitGame;

	BYTE byteLanMode = 0;
	if(m_bLanMode) byteLanMode = 1;

	bsInitGame.Write(m_iSpawnsAvailable);
	bsInitGame.Write(bytePlayerID); // send them their own player ID so they know.
	bsInitGame.Write(m_byteShowNameTags);
	bsInitGame.Write(m_byteShowPlayerMarkers);
	bsInitGame.Write(m_byteWorldTime);
	bsInitGame.Write(byteLanMode);

	char* szHostName = pConsole->GetStringVariable("hostname");
	BYTE byteStrLen = strlen(szHostName);
	bsInitGame.Write(byteStrLen);
	bsInitGame.Write(szHostName, byteStrLen);

	GetRakServer()->RPC("InitGame",&bsInitGame,HIGH_PRIORITY,RELIABLE,0,
		GetRakServer()->GetPlayerIDFromIndex(bytePlayerID),false,false);
}

//----------------------------------------------------

void CNetGame::SetWorldTime(BYTE byteHour)
{
	RakNet::BitStream bsTime;

	m_byteWorldTime = byteHour;
	bsTime.Write(m_byteWorldTime);
	GetRakServer()->RPC("WorldTime",&bsTime,HIGH_PRIORITY,RELIABLE,0,UNASSIGNED_PLAYER_ID,true,false);

	char szTime[256];
	sprintf(szTime, "%02d:%02d", m_byteWorldTime, 0);
	pConsole->SetStringVariable("worldtime", szTime);
}

//----------------------------------------------------

void CNetGame::KickPlayer(BYTE byteKickPlayer)
{
	PlayerID plr = GetRakServer()->GetPlayerIDFromIndex(byteKickPlayer);

	if(byteKickPlayer < MAX_PLAYERS) {
		if(m_pPlayerPool->GetSlotState(byteKickPlayer)) {
			GetRakServer()->Kick(plr);
			m_pPlayerPool->Delete(byteKickPlayer,2);			
		}
	}
}

//----------------------------------------------------

void CNetGame::AddBan(char * ip_mask)
{
	m_pRak->AddToBanList(ip_mask);
	FILE * fileBanList = fopen("samp.ban","a");
	if(!fileBanList) return;
	fprintf(fileBanList,"%s\n",ip_mask);
	fclose(fileBanList);
}

//----------------------------------------------------

void CNetGame::LoadBanList()
{
	m_pRak->ClearBanList();

	FILE * fileBanList = fopen("samp.ban","r");
	if(!fileBanList) return;

	char tmpban_ip[256];

	while(!feof(fileBanList)) {
		fgets(tmpban_ip,256,fileBanList);
		tmpban_ip[strlen(tmpban_ip) - 1] = 0;
		m_pRak->AddToBanList(tmpban_ip);
	}

	fclose(fileBanList);
}

//----------------------------------------------------

void CNetGame::AddSpawn(PLAYER_SPAWN_INFO *pSpawnInfo)
{
	if(m_iSpawnsAvailable < MAX_SPAWNS)
	{
		memcpy(&m_AvailableSpawns[m_iSpawnsAvailable],pSpawnInfo,sizeof(PLAYER_SPAWN_INFO));
		m_iSpawnsAvailable++;
	}
}

//----------------------------------------------------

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
// EOF
