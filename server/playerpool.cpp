#include "main.h"

//----------------------------------------------------

CPlayerPool::CPlayerPool()
{
	// loop through and initialize all net players to null and slot states to false
	for(BYTE bytePlayerID = 0; bytePlayerID < MAX_PLAYERS; bytePlayerID++) {
		m_bPlayerSlotState[bytePlayerID] = FALSE;
		m_pPlayers[bytePlayerID] = NULL;
	}
}

//----------------------------------------------------

CPlayerPool::~CPlayerPool()
{	
	for(BYTE bytePlayerID = 0; bytePlayerID < MAX_PLAYERS; bytePlayerID++) {
		Delete(bytePlayerID,0);
	}
}

//----------------------------------------------------

BOOL CPlayerPool::New(BYTE bytePlayerID, PCHAR szPlayerName)
{
	m_pPlayers[bytePlayerID] = new CPlayer();

	if(m_pPlayers[bytePlayerID])
	{
		strcpy(m_szPlayerName[bytePlayerID],szPlayerName);
		m_pPlayers[bytePlayerID]->SetID(bytePlayerID);
		m_bPlayerSlotState[bytePlayerID] = TRUE;
		m_iPlayerScore[bytePlayerID] = 0;
		m_iPlayerMoney[bytePlayerID] = 0;
		m_bIsAnAdmin[bytePlayerID] = FALSE;

		// Notify all the other players of a newcommer with
		// a 'ServerJoin' join RPC 
		RakNet::BitStream bsSend;
		bsSend.Write(bytePlayerID);
		bsSend.Write(szPlayerName,MAX_PLAYER_NAME);

		pNetGame->GetRakServer()->RPC("ServerJoin",&bsSend,HIGH_PRIORITY,RELIABLE,0,
			pNetGame->GetRakServer()->GetPlayerIDFromIndex(bytePlayerID),true,false);

		RakServerInterface* pRak = pNetGame->GetRakServer();
		PlayerID Player = pRak->GetPlayerIDFromIndex(bytePlayerID);
		in_addr in;
		in.s_addr = Player.binaryAddress;

		logprintf("[join] %s has joined the server (%u:%s)",szPlayerName,bytePlayerID,inet_ntoa(in));

		pNetGame->GetFilterScripts()->OnPlayerConnect(bytePlayerID);
		CGameMode *pGameMode = pNetGame->GetGameMode();
		if(pGameMode) {
			pGameMode->OnPlayerConnect(bytePlayerID);
		}

		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

//----------------------------------------------------

BOOL CPlayerPool::Delete(BYTE bytePlayerID, BYTE byteReason)
{
	if(!GetSlotState(bytePlayerID) || !m_pPlayers[bytePlayerID])
	{
		return FALSE; // Player already deleted or not used.
	}

	pNetGame->GetFilterScripts()->OnPlayerDisconnect(bytePlayerID);
	CGameMode *pGameMode = pNetGame->GetGameMode();
	if(pGameMode) {
		pGameMode->OnPlayerDisconnect(bytePlayerID);
	}

	m_bPlayerSlotState[bytePlayerID] = FALSE;
	delete m_pPlayers[bytePlayerID];
	m_pPlayers[bytePlayerID] = NULL;
	
	// Notify all the other players that this client is quiting.
	RakNet::BitStream bsSend;
	bsSend.Write(bytePlayerID);
	bsSend.Write(byteReason);
	pNetGame->GetRakServer()->RPC("ServerQuit",&bsSend,HIGH_PRIORITY,RELIABLE,0,
		pNetGame->GetRakServer()->GetPlayerIDFromIndex(bytePlayerID),true, false);

	logprintf("[%s] has left the server (%u:%u)",m_szPlayerName[bytePlayerID],bytePlayerID,byteReason);

	return TRUE;
}

//----------------------------------------------------

BOOL CPlayerPool::Process()
{
	// Process all CPlayers
	for(BYTE bytePlayerID = 0; bytePlayerID < MAX_PLAYERS; bytePlayerID++)
	{
		if(TRUE == m_bPlayerSlotState[bytePlayerID])
		{
			m_pPlayers[bytePlayerID]->Process();
		}
	}
	return TRUE;
}

//----------------------------------------------------

void CPlayerPool::InitPlayersForPlayer(BYTE bytePlayerID)
{
	BYTE lp=0;
	RakNet::BitStream bsExistingClient;

	while(lp!=MAX_PLAYERS) {
		if((GetSlotState(lp) == TRUE) && (lp != bytePlayerID)) {

			bsExistingClient.Write(lp);
			bsExistingClient.Write(GetPlayerName(lp),MAX_PLAYER_NAME);

			pNetGame->GetRakServer()->RPC("ServerJoin",&bsExistingClient,HIGH_PRIORITY,RELIABLE,0,
				pNetGame->GetRakServer()->GetPlayerIDFromIndex(bytePlayerID),false,false);

			bsExistingClient.Reset();
		}
		lp++;
	}
}

//----------------------------------------------------

void CPlayerPool::InitSpawnsForPlayer(BYTE bytePlayerID)
{
	BYTE x=0;
	CPlayer *pSpawnPlayer;

	while(x!=MAX_PLAYERS) {
		if((GetSlotState(x) == TRUE) && (x != bytePlayerID)) {
			pSpawnPlayer = GetAt(x);
			if(pSpawnPlayer->IsActive()) {
				pSpawnPlayer->SpawnForPlayer(bytePlayerID);
			}
		}
		x++;
	}
}

//----------------------------------------------------
// Return constant describing the type of kill.

BYTE CPlayerPool::GetKillType(BYTE byteWhoKilled, BYTE byteWhoDied)
{

	if( byteWhoKilled != INVALID_PLAYER_ID &&
		byteWhoKilled < MAX_PLAYERS &&
		byteWhoDied < MAX_PLAYERS ) {

		if(m_bPlayerSlotState[byteWhoKilled] && m_bPlayerSlotState[byteWhoDied]) {
			if(GetAt(byteWhoKilled)->GetTeam() == NO_TEAM || GetAt(byteWhoDied)->GetTeam() == NO_TEAM) {
				return VALID_KILL;
			}
			if(GetAt(byteWhoKilled)->GetTeam() != GetAt(byteWhoDied)->GetTeam()) {
				return VALID_KILL;
			}
			else {
				return TEAM_KILL;
			}
		}
		return SELF_KILL;
	}

	if(byteWhoKilled == INVALID_PLAYER_ID && byteWhoDied < MAX_PLAYERS)
	{
		return SELF_KILL;
	}
	
	return SELF_KILL;						
}

//----------------------------------------------------

float CPlayerPool::GetDistanceFromPlayerToPlayer(BYTE bytePlayer1, BYTE bytePlayer2)
{
	VECTOR	*vecFromPlayer;
	VECTOR	*vecThisPlayer;
	float	fSX,fSY,fSZ;

	CPlayer * pPlayer1 = GetAt(bytePlayer1);
	CPlayer * pPlayer2 = GetAt(bytePlayer2);

	vecFromPlayer = &pPlayer1->m_vecPos;
	vecThisPlayer = &pPlayer2->m_vecPos;
	
	fSX = (vecThisPlayer->X - vecFromPlayer->X) * (vecThisPlayer->X - vecFromPlayer->X);
	fSY = (vecThisPlayer->Y - vecFromPlayer->Y) * (vecThisPlayer->Y - vecFromPlayer->Y);
	fSZ = (vecThisPlayer->Z - vecFromPlayer->Z) * (vecThisPlayer->Z - vecFromPlayer->Z);

	return (float)sqrt(fSX + fSY + fSZ);	
}

//----------------------------------------------------

BOOL CPlayerPool::IsNickInUse(PCHAR szNick)
{
	int x=0;
	while(x!=MAX_PLAYERS) {
		if(GetSlotState((BYTE)x)) {
			if(!stricmp(GetPlayerName((BYTE)x),szNick)) {
				return TRUE;
			}
		}
		x++;
	}
	return FALSE;
}

//----------------------------------------------------

void CPlayerPool::DeactivateAll()
{
	for(BYTE bytePlayerID = 0; bytePlayerID < MAX_PLAYERS; bytePlayerID++) {
		if(TRUE == m_bPlayerSlotState[bytePlayerID]) {
			m_pPlayers[bytePlayerID]->Deactivate();
		}
	}
}

//----------------------------------------------------
