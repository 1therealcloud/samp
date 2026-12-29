/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

    Version: $Id: playerpool.cpp,v 1.19 2006/05/07 15:35:32 kyeman Exp $

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD6(playerpool,0)
#endif
extern CNetGame *pNetGame;

//----------------------------------------------------

void CPlayerPool::UpdateLastPlayerID()
{
	int iLast = 0;
	for(int i = 0; i < MAX_PLAYERS; i++) {
		if(m_bPlayerSlotState[i]) iLast = i;
	}
	m_iLastPlayerID = iLast;
}

//----------------------------------------------------

CPlayerPool::CPlayerPool()
{
	// loop through and initialize all net players to null and slot states to false
	for(PLAYERID i = 0; i < MAX_PLAYERS; i++) {
		m_bPlayerSlotState[i] = FALSE;
		m_pPlayers[i] = NULL;
		m_pRemoteSystem[i] = NULL;
		m_dwLastScoresTick[i] = pNetGame->GetTime();
	}
	m_iPlayerCount = 0;
	m_iLastPlayerID = 0;
	m_dwStartTick = pNetGame->GetTime();
	m_fTimerUpdateTime = 0.0f;
	m_fUnusedTime = 0.0f;
	m_iUniqueIpCount = 0;
}

//----------------------------------------------------

BOOL CPlayerPool::New(PLAYERID PlayerID, PCHAR szPlayerName, PCHAR szSerial, PCHAR szVersion, BOOL bIsNPC)
{
	if(PlayerID > MAX_PLAYERS) return FALSE;
	if(strlen(szPlayerName) > MAX_PLAYER_NAME) return FALSE;

	m_pPlayers[PlayerID] = new CPlayer();

	if(m_pPlayers[PlayerID])
	{
		strcpy(m_szPlayerName[PlayerID],szPlayerName);
		memset(m_szSerial[PlayerID],0,sizeof(m_szSerial[PlayerID]));
		memset(m_szVersion[PlayerID],0,sizeof(m_szVersion[PlayerID]));

		if(szSerial) {
			if(strlen(szSerial) >= sizeof(m_szSerial[PlayerID]) - 1) return FALSE;
			strcpy(m_szSerial[PlayerID],szSerial);
		}
		if(szVersion) {
			if(strlen(szVersion) >= sizeof(m_szVersion[PlayerID]) - 1) return FALSE;
			strcpy(m_szVersion[PlayerID],szVersion);
		}

		m_pPlayers[PlayerID]->SetID(PlayerID);
		m_bPlayerSlotState[PlayerID] = TRUE;
		m_iPlayerScore[PlayerID] = 0;
		m_iPlayerMoney[PlayerID] = 0;
		m_bIsAnAdmin[PlayerID] = FALSE;
		m_iVirtualWorld[PlayerID] = 0;
		m_iPlayerDrunkLevel[PlayerID] = 0;

		BYTE byteIsNPC;
		if(bIsNPC) {
			m_bIsNPC[PlayerID] = TRUE;
			byteIsNPC = 1;
		} else {
			m_bIsNPC[PlayerID] = FALSE;
			byteIsNPC = 0;
		}

		// Notify all the other players of a newcommer with
		// a 'ServerJoin' join RPC 
		RakNet::BitStream bsSend;
		DWORD dwColor = 0;
		bsSend.Write(PlayerID);
		bsSend.Write(dwColor);
		bsSend.Write(byteIsNPC);
		BYTE namelen = strlen(szPlayerName);
		bsSend.Write(namelen);
		bsSend.Write(szPlayerName,namelen);
		pNetGame->BroadcastRPC(RPC_ServerJoin,&bsSend,PlayerID);

		RakServerInterface* pRak = pNetGame->GetRakServer();
		::PlayerID Player = pRak->GetPlayerIDFromIndex(PlayerID);
		in_addr in;
		in.s_addr = Player.binaryAddress;

		m_pRemoteSystem[PlayerID] = pRak->GetRemoteSystemFromPlayerID(Player);

		if(!m_bIsNPC[PlayerID]) {
			logprintf("[join] %s has joined the server (%u:%s)",szPlayerName,PlayerID,inet_ntoa(in));
		} else {
			logprintf("[npc:join] %s has joined the server (%u:%s)",szPlayerName,PlayerID,inet_ntoa(in));
		}

		m_pPlayers[PlayerID]->SendIngameTimer();

		pNetGame->GetFilterScripts()->OnPlayerConnect(PlayerID);
		CGameMode *pGameMode = pNetGame->GetGameMode();
		if(pGameMode) {
			pGameMode->OnPlayerConnect(PlayerID);
		}
		
		m_iPlayerCount++;
		UpdateUniqueIpCount();
		UpdateLastPlayerID();

		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

//----------------------------------------------------

CPlayerPool::~CPlayerPool()
{	
	for(PLAYERID PlayerID = 0; PlayerID < MAX_PLAYERS; PlayerID++) {
		Delete(PlayerID,0);
	}
}

//----------------------------------------------------

BOOL CPlayerPool::Delete(PLAYERID PlayerID, BYTE byteReason)
{
	if(!GetSlotState(PlayerID) || !m_pPlayers[PlayerID])
	{
		return FALSE; // Player already deleted or not used.
	}

	pNetGame->GetFilterScripts()->OnPlayerDisconnect(PlayerID, byteReason);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	if(pGameMode) {
		pGameMode->OnPlayerDisconnect(PlayerID, byteReason);
	}

	m_bPlayerSlotState[PlayerID] = FALSE;
	delete m_pPlayers[PlayerID];
	m_pPlayers[PlayerID] = NULL;
	m_bIsAnAdmin[PlayerID] = FALSE;
	m_pRemoteSystem[PlayerID] = NULL;
	
	// Notify all the other players that this client is quiting.
	RakNet::BitStream bsSend;
	bsSend.Write(PlayerID);
	bsSend.Write(byteReason);
	pNetGame->BroadcastRPC(RPC_ServerQuit,&bsSend,PlayerID);
		
	CObjectPool* pObjectPool = pNetGame->GetObjectPool();
	if(pObjectPool) {
		for (int i = 0; i < MAX_OBJECTS; i++)
		{
			// Remove all personal objects (checking done by the function)
			pObjectPool->DeleteForPlayer(PlayerID, i);
		}
	}

	if(!m_bIsNPC[PlayerID]) {
		logprintf("[part] %s has left the server (%u:%u)",m_szPlayerName[PlayerID],PlayerID,byteReason);
	} else {
		logprintf("[npc:part] %s has left the server (%u:%u)",m_szPlayerName[PlayerID],PlayerID,byteReason);
		m_bIsNPC[PlayerID] = FALSE;
	}

	m_iPlayerCount--;
	UpdateUniqueIpCount();
	UpdateLastPlayerID();

	return TRUE;
}

//----------------------------------------------------

BOOL CPlayerPool::Process(float fElapsedTime)
{
	// Process all CPlayers
	int iLast = m_iLastPlayerID;
	for(int i = 0; i <= iLast; i++)
	{
		if(m_bPlayerSlotState[i])
		{
			m_pPlayers[i]->Process(fElapsedTime);
		}
	}

	m_fTimerUpdateTime += fElapsedTime;
	if(m_fTimerUpdateTime > 30.0f) {
		SendIngameTimers();
		m_fTimerUpdateTime = 0.0f;
	}

	m_fUnusedTime += fElapsedTime;
	if(m_fUnusedTime > 10.0f) {
		m_fUnusedTime = 0.0f;
	}
	return TRUE;
}

//----------------------------------------------------

void CPlayerPool::SpawnForPlayer(PLAYERID PlayerID, PLAYERID ForPlayerID)
{
	if(GetAt(PlayerID)) GetAt(PlayerID)->SpawnForPlayer(ForPlayerID);
}

//----------------------------------------------------

void CPlayerPool::DestroyForPlayer(PLAYERID PlayerID, PLAYERID ForPlayerID)
{
	if(!GetAt(PlayerID)) return;

	RakNet::BitStream bsData;
	bsData.Write(PlayerID);
	pNetGame->SendRPC(RPC_ScrWorldPlayerRemove,&bsData,ForPlayerID,2);
}

//----------------------------------------------------

void CPlayerPool::InitPlayersForPlayer(PLAYERID PlayerID)
{
	PLAYERID lp=0;
	RakNet::BitStream bsExistingClient;
	DWORD dwColor;
	BYTE byteIsNPC;
	CPlayerPool* pPlayerPool = pNetGame->GetPlayerPool();
	int iLast = m_iLastPlayerID;

	while(lp <= iLast) {
		if((GetSlotState(lp) == TRUE) && (lp != PlayerID)) {
			bsExistingClient.Reset();
			byteIsNPC = pPlayerPool->IsNPC(lp) != FALSE;
			dwColor = pPlayerPool->GetAt(lp)->GetPlayerColor();
			BYTE namelen = strlen(GetPlayerName(lp));

			bsExistingClient.Write(lp);
			bsExistingClient.Write(dwColor);
			bsExistingClient.Write(byteIsNPC);
			bsExistingClient.Write(namelen);
			bsExistingClient.Write(GetPlayerName(lp),namelen);
			pNetGame->SendRPC(RPC_ServerJoin,&bsExistingClient,PlayerID,2);
		}
		lp++;
	}
}

//----------------------------------------------------

BYTE CPlayerPool::GetKillType(PLAYERID WhoKilled, PLAYERID WhoDied)
{
	if( WhoKilled != INVALID_PLAYER_ID &&
		WhoKilled < MAX_PLAYERS &&
		WhoDied < MAX_PLAYERS ) {

		if(m_bPlayerSlotState[WhoKilled] && m_bPlayerSlotState[WhoDied]) {
			if(GetAt(WhoKilled)->GetTeam() == NO_TEAM || GetAt(WhoDied)->GetTeam() == NO_TEAM) {
				return VALID_KILL;
			}
			if(GetAt(WhoKilled)->GetTeam() != GetAt(WhoDied)->GetTeam()) {
				return VALID_KILL;
			}
			else {
				return TEAM_KILL;
			}
		}
		return SELF_KILL;
	}

	if(WhoKilled == INVALID_PLAYER_ID && WhoDied < MAX_PLAYERS)
	{
		return SELF_KILL;
	}
	
	return SELF_KILL;						
}

//----------------------------------------------------

float CPlayerPool::GetDistanceFromPlayerToPlayer(PLAYERID Player1, PLAYERID Player2)
{
	VECTOR	*vecFromPlayer;
	VECTOR	*vecThisPlayer;
	float	fSX,fSY,fSZ;

	CPlayer * pPlayer1 = GetAt(Player1);
	CPlayer * pPlayer2 = GetAt(Player2);

	vecFromPlayer = &pPlayer1->m_vecPos;
	vecThisPlayer = &pPlayer2->m_vecPos;
	
	fSX = (vecThisPlayer->X - vecFromPlayer->X) * (vecThisPlayer->X - vecFromPlayer->X);
	fSY = (vecThisPlayer->Y - vecFromPlayer->Y) * (vecThisPlayer->Y - vecFromPlayer->Y);
	fSZ = (vecThisPlayer->Z - vecFromPlayer->Z) * (vecThisPlayer->Z - vecFromPlayer->Z);

	return (float)sqrt(fSX + fSY + fSZ);	
}

//----------------------------------------------------

float CPlayerPool::GetDistanceSquaredFromPlayerToPlayer(PLAYERID Player1, PLAYERID Player2)
{
	VECTOR	*vecFromPlayer;
	VECTOR	*vecThisPlayer;

	CPlayer * pPlayer1 = m_pPlayers[Player1];
	CPlayer * pPlayer2 = m_pPlayers[Player2];

	vecFromPlayer = &pPlayer1->m_vecPos;
	vecThisPlayer = &pPlayer2->m_vecPos;
	
	return (float)((vecThisPlayer->X - vecFromPlayer->X) * (vecThisPlayer->X - vecFromPlayer->X) +
		(vecThisPlayer->Y - vecFromPlayer->Y) * (vecThisPlayer->Y - vecFromPlayer->Y) +
		(vecThisPlayer->Z - vecFromPlayer->Z) * (vecThisPlayer->Z - vecFromPlayer->Z));
}

//----------------------------------------------------

BOOL CPlayerPool::IsNickInUse(PCHAR szNick)
{
	int x=0;
	while(x!=MAX_PLAYERS) {
		if(GetSlotState((PLAYERID)x)) {
			if(!stricmp(GetPlayerName((PLAYERID)x),szNick)) {
				return TRUE;
			}
		}
		x++;
	}
	return FALSE;
}

//----------------------------------------------------

void CPlayerPool::StreamVehicleOutForAll(VEHICLEID VehicleID)
{
	int iLast = m_iLastPlayerID;
	for(PLAYERID i = 0; i <= iLast; i++) {
		if(m_bPlayerSlotState[i] && m_pPlayers[i]->IsVehicleStreamedIn(VehicleID)) {
			m_pPlayers[i]->StreamVehicleOut(VehicleID);
		}
	}
}

//----------------------------------------------------

void CPlayerPool::StreamVehicleInForAll(VEHICLEID VehicleID)
{
	int iLast = m_iLastPlayerID;
	for(PLAYERID i = 0; i <= iLast; i++) {
		if(m_bPlayerSlotState[i] && !m_pPlayers[i]->IsVehicleStreamedIn(i)) {
			m_pPlayers[i]->StreamVehicleIn(VehicleID,false);
		}
	}
}

//----------------------------------------------------

void CPlayerPool::StreamPlayerOutForAll(PLAYERID PlayerID)
{
	PLAYERID i = 0;
	int iLast = m_iLastPlayerID;
	while(i <= iLast) {
		if(i != PlayerID && m_bPlayerSlotState[i] && m_pPlayers[i] && m_pPlayers[i]->IsPlayerStreamedIn(PlayerID)) {
			m_pPlayers[i]->StreamPlayerOut(PlayerID);
		}
		i++;
	}
}

//----------------------------------------------------

void CPlayerPool::StreamActorOutForAll(WORD wActorID)
{
	int iLast = m_iLastPlayerID;
	for(PLAYERID i = 0; i <= iLast; i++) {
		if(m_bPlayerSlotState[i] && m_pPlayers[i]->IsActorStreamedIn(wActorID)) {
			m_pPlayers[i]->StreamActorOut(wActorID);
		}
	}
}

//----------------------------------------------------

void CPlayerPool::DeactivateAll()
{
	CGameMode* pGameMode = pNetGame->GetGameMode();
	CFilterScripts* pFilterScripts = pNetGame->GetFilterScripts();
	int iLast = m_iLastPlayerID;
	for(PLAYERID PlayerID = 0; PlayerID <= iLast; PlayerID++) {
		if(TRUE == m_bPlayerSlotState[PlayerID]) {
			pGameMode->OnPlayerDisconnect(PlayerID, 1);
			pFilterScripts->OnPlayerDisconnect(PlayerID, 1);
			m_pPlayers[PlayerID]->Reset();
		}
		m_iVirtualWorld[PlayerID] = 0;
	}
}

//----------------------------------------------------

void CPlayerPool::SetPlayerVirtualWorld(PLAYERID PlayerID, int iVirtualWorld)
{
	if (!GetSlotState(PlayerID)) return;

	// the player has to finish the downloads of this world first
	if (pArtwork && iVirtualWorld && m_iVirtualWorld[PlayerID] != iVirtualWorld) GetAt(PlayerID)->m_bStreamingBlocked = true;

	if (m_iVirtualWorld[PlayerID] != iVirtualWorld) {
		m_iVirtualWorld[PlayerID] = iVirtualWorld;

		RakNet::BitStream bsData;
		bsData.Write(iVirtualWorld);
		pNetGame->SendRPC(RPC_ScrSetPlayerVirtualWorld,&bsData,PlayerID,2);
	}
}

//----------------------------------------------------

int CPlayerPool::GetHumanCount()
{
	int i = 0;
	int iCount = 0;
	int iLast = m_iLastPlayerID;
	for(; i <= iLast; i++) {
		if(GetSlotState(i) && IsValidID(i) && !m_bIsNPC[i]) iCount++;
	}
	return iCount;
}

//----------------------------------------------------

int CPlayerPool::GetNPCCount()
{
	int i = 0;
	int iCount = 0;
	int iLast = m_iLastPlayerID;
	while(i <= iLast) {
		if(GetSlotState(i) && m_bIsNPC[i]) iCount++;
		i++;
	}
	return iCount;
}

//----------------------------------------------------

bool CPlayerPool::IsValidID(PLAYERID PlayerID)
{
	if(PlayerID >= MAX_PLAYERS) return false;
	return true;
}

//----------------------------------------------------

void CPlayerPool::SendIngameTimers()
{
	int iLast = m_iLastPlayerID;
	for(int i = 0; i <= iLast; i++) {
		if(GetSlotState(i) && m_pPlayers[i]) m_pPlayers[i]->SendIngameTimer();
	}
}

//----------------------------------------------------

unsigned int uiUniqueIps[MAX_PLAYERS] = {0};
int iUniqueIpCount;

void CPlayerPool::UpdateUniqueIpCount()
{
	int i = 0;
	iUniqueIpCount = 0;
	memset(uiUniqueIps,0,sizeof(uiUniqueIps));
	m_iUniqueIpCount = 0;

	int iLast = m_iLastPlayerID;
	while(i <= iLast) {
		if(GetSlotState(i)) {
		::PlayerID Player = pNetGame->GetRakServer()->GetPlayerIDFromIndex(i);
		int x = 0;
		bool bFound = false;
		while(x != iUniqueIpCount) {
			if(uiUniqueIps[x] == Player.binaryAddress) { bFound = true; break; }
			x++;
		}
		if(!bFound) {
		uiUniqueIps[iUniqueIpCount] = Player.binaryAddress;
		iUniqueIpCount++;
		m_iUniqueIpCount++;
		}
		}
		i++;
	}
}

//----------------------------------------------------

bool CPlayerPool::IsAuthenticated(PLAYERID PlayerID)
{
	if(!pNetGame) return false;
	RakServerInterface *pRak = pNetGame->GetRakServer();

	if(GetSlotState(PlayerID)) {
		if(IsNPC(PlayerID)) return true;

		RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(pRak->GetPlayerIDFromIndex(PlayerID));
		if(m_pPlayers[PlayerID] && pRemote && pRemote->remoteStateBytes[1] == 1) return true;
	}
	return false;
}

//----------------------------------------------------

	
//----------------------------------------------------
