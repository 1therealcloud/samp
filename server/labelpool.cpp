/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		labelpool.cpp
	desc:
		3d text labels, the global ones

*/

#include "main.h"
extern CNetGame *pNetGame;

//----------------------------------------------------

CLabelPool::CLabelPool()
{
	for (WORD wLabelID = 0; wLabelID < MAX_3DTEXT_GLOBAL; wLabelID++)
	{
		memset(&m_Labels[wLabelID], 0, sizeof(TEXT_LABEL));
		m_bSlotState[wLabelID] = FALSE;
	}
}

//----------------------------------------------------

CLabelPool::~CLabelPool()
{
	for (WORD wLabelID = 0; wLabelID < MAX_3DTEXT_GLOBAL; wLabelID++)
	{
		if (m_bSlotState[wLabelID]) Delete(wLabelID);
	}
}

//----------------------------------------------------

WORD CLabelPool::New(char *szText, DWORD dwColor, float fX, float fY, float fZ, float fDrawDistance, int iVirtualWorld, bool bTestLOS)
{
	WORD wLabelID;

	for (wLabelID = 0; wLabelID < MAX_3DTEXT_GLOBAL; wLabelID++)
	{
		if (!m_bSlotState[wLabelID]) break;
	}
	if (wLabelID == MAX_3DTEXT_GLOBAL) return 0xFFFF;

	m_Labels[wLabelID].szText = (char*)calloc(1, strlen(szText) + 1);
	strcpy(m_Labels[wLabelID].szText, szText);
	m_Labels[wLabelID].dwColor = dwColor;
	m_Labels[wLabelID].vecPos.X = fX;
	m_Labels[wLabelID].vecPos.Y = fY;
	m_Labels[wLabelID].vecPos.Z = fZ;
	m_Labels[wLabelID].fDrawDistance = fDrawDistance;
	m_Labels[wLabelID].iVirtualWorld = iVirtualWorld;
	m_Labels[wLabelID].bTestLOS = bTestLOS;
	m_Labels[wLabelID].AttachedPlayerID = INVALID_PLAYER_ID;
	m_Labels[wLabelID].AttachedVehicleID = 0xFFFF;
	m_bSlotState[wLabelID] = TRUE;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool)
	{
		int iLast = pPlayerPool->GetLastPlayerID();
		for (int i = 0; i <= iLast; i++)
		{
			if (pPlayerPool->GetSlotState(i))
			{
				CPlayer *pPlayer = pPlayerPool->GetAt(i);
				if (pPlayer && pPlayer->IsActive())
				{
					if (pPlayer->GetDistance(fX, fY, fZ) <= fDrawDistance) pPlayer->StreamLabelIn(wLabelID);
				}
			}
		}
	}
	return wLabelID;
}

//----------------------------------------------------

BOOL CLabelPool::Delete(WORD wLabelID)
{
	if (wLabelID >= MAX_3DTEXT_GLOBAL) return FALSE;
	if (!m_bSlotState[wLabelID]) return FALSE;

	if (m_Labels[wLabelID].szText) free(m_Labels[wLabelID].szText);
	StreamOutForAll(wLabelID);
	memset(&m_Labels[wLabelID], 0, sizeof(TEXT_LABEL));
	m_bSlotState[wLabelID] = FALSE;
	return TRUE;
}

//----------------------------------------------------

void CLabelPool::StreamOutForAll(WORD wLabelID)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	int i = 0;
	if (pPlayerPool)
	{
		while (i != MAX_PLAYERS)
		{
			if (pPlayerPool->GetSlotState(i))
			{
				CPlayer *pPlayer = pPlayerPool->GetAt(i);
				if (pPlayer && pPlayer->IsLabelStreamedIn(wLabelID))
				{
					pPlayer->StreamLabelOut(wLabelID);
				}
			}
			i++;
		}
	}
}

//----------------------------------------------------

void CLabelPool::Restream(WORD wLabelID)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	int i = 0;
	if (pPlayerPool)
	{
		while (i != MAX_PLAYERS)
		{
			if (pPlayerPool->GetSlotState(i))
			{
				CPlayer *pPlayer = pPlayerPool->GetAt(i);
				if (pPlayer && pPlayer->IsLabelStreamedIn(wLabelID))
				{
					pPlayer->StreamLabelOut(wLabelID);
					pPlayer->StreamLabelIn(wLabelID);
				}
			}
			i++;
		}
	}
}

//----------------------------------------------------

void CLabelPool::Update(WORD wLabelID, DWORD dwColor, char *szText)
{
	if (wLabelID >= MAX_3DTEXT_GLOBAL || !m_bSlotState[wLabelID]) return;

	if (m_Labels[wLabelID].szText) free(m_Labels[wLabelID].szText);
	m_Labels[wLabelID].szText = (char*)calloc(1, strlen(szText) + 1);
	strcpy(m_Labels[wLabelID].szText, szText);
	m_Labels[wLabelID].dwColor = dwColor;
	Restream(wLabelID);
}

//----------------------------------------------------

BOOL CLabelPool::AttachToPlayer(WORD wLabelID, PLAYERID PlayerID, float fX, float fY, float fZ)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (!GetSlotState(wLabelID) || !pPlayerPool || !pPlayerPool->GetSlotState(PlayerID)) return FALSE;

	m_Labels[wLabelID].AttachedPlayerID = PlayerID;
	m_Labels[wLabelID].vecPos.X = fX;
	m_Labels[wLabelID].vecPos.Y = fY;
	m_Labels[wLabelID].vecPos.Z = fZ;
	Restream(wLabelID);
	return TRUE;
}

//----------------------------------------------------

BOOL CLabelPool::AttachToVehicle(WORD wLabelID, VEHICLEID VehicleID, float fX, float fY, float fZ)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if (!GetSlotState(wLabelID) || !pVehiclePool || !pVehiclePool->GetSlotState(VehicleID)) return FALSE;

	m_Labels[wLabelID].AttachedVehicleID = VehicleID;
	m_Labels[wLabelID].vecPos.X = fX;
	m_Labels[wLabelID].vecPos.Y = fY;
	m_Labels[wLabelID].vecPos.Z = fZ;
	Restream(wLabelID);
	return TRUE;
}

//----------------------------------------------------

void CLabelPool::HideForPlayer(WORD wLabelID, PLAYERID PlayerID)
{
	if (!m_bSlotState[wLabelID]) return;

	RakNet::BitStream bsLabel;
	bsLabel.Write(wLabelID);
	pNetGame->SendRPC(RPC_ScrDestroy3DTextLabel, &bsLabel, PlayerID, 2);
}

//----------------------------------------------------

void CLabelPool::ShowForPlayer(WORD wLabelID, PLAYERID PlayerID)
{
	if (!m_bSlotState[wLabelID]) return;

	RakNet::BitStream bsLabel;
	bsLabel.Write(wLabelID);
	bsLabel.Write(m_Labels[wLabelID].dwColor);
	bsLabel.Write(m_Labels[wLabelID].vecPos.X);
	bsLabel.Write(m_Labels[wLabelID].vecPos.Y);
	bsLabel.Write(m_Labels[wLabelID].vecPos.Z);
	bsLabel.Write(m_Labels[wLabelID].fDrawDistance);
	bsLabel.Write((BYTE)m_Labels[wLabelID].bTestLOS);
	bsLabel.Write(m_Labels[wLabelID].AttachedPlayerID);
	bsLabel.Write(m_Labels[wLabelID].AttachedVehicleID);
	stringCompressor->EncodeString(m_Labels[wLabelID].szText, strlen(m_Labels[wLabelID].szText) + 1, &bsLabel);
	pNetGame->SendRPC(RPC_ScrCreate3DTextLabel, &bsLabel, PlayerID, 2);
}

//----------------------------------------------------

