/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		authkeys.cpp
	desc:
		Check of the auth keys the clients answer with

*/

struct AuthKeyEntry
{
	char sendKey[32];
	char replyKey[64];
};

AuthKeyEntry AuthKeyTable[256] = {
#include "authkeys.inc"
};

#include "main.h"
#include "../ttmath/ttmath.h"

#ifdef _WIN32
#include "linkpad.h"
PAD3(authkeys,0)
#endif

#define AUTH_TYPE_INVALID	0
#define AUTH_TYPE_PLAYER	1
#define AUTH_TYPE_NPC		2

extern RakServerInterface *pRak;
extern unsigned int _uiRndSrvChallenge;

//----------------------------------------------------
// 0x48f8a0
void AcceptConnection(RakPeer::RemoteSystemStruct *pRemoteSystem)
{
	pRemoteSystem->connectMode = RakPeer::RemoteSystemStruct::HANDLING_CONNECTION_REQUEST;

	RakNet::BitStream bsSend(sizeof(unsigned char)+sizeof(unsigned int)+sizeof(unsigned short)+sizeof(PlayerIndex)+sizeof(unsigned int)+2);
	bsSend.Write((BYTE)ID_CONNECTION_REQUEST_ACCEPTED);
	bsSend.Write(pRemoteSystem->playerId.binaryAddress);
	bsSend.Write(pRemoteSystem->playerId.port);
	bsSend.Write((PlayerIndex)pRak->GetIndexFromPlayerID(pRemoteSystem->playerId));
	bsSend.Write(_uiRndSrvChallenge);
	pRak->SendImmediate(&bsSend,SYSTEM_PRIORITY,RELIABLE,0,pRemoteSystem->playerId,false);
}

//----------------------------------------------------
// 0x48f9e0
void CheckAuthKeyReply(const char *data, int length, PlayerID playerId)
{
	if(!pNetGame || !data || !length || playerId == UNASSIGNED_PLAYER_ID) return;

	RakNet::BitStream bsData((char *)data,length,false);
	BYTE bytePacketID = 0;

	RakPeer::RemoteSystemStruct *pRemoteSystem = pRak->GetRemoteSystemFromPlayerID(playerId);
	if(!pRemoteSystem) return;

	char szKey[256];
	BYTE byteKeyLen = 0;
	memset(szKey,0,sizeof(szKey));

	bsData.Read(bytePacketID);
	bsData.Read(byteKeyLen);
	bsData.Read(szKey,byteKeyLen);

	if(!strcmp(szKey,"NPC"))
	{
		int iMaxNPC = pConsole->GetIntVariable("maxnpc");
		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(pPlayerPool && pPlayerPool->GetNPCCount() < iMaxNPC)
		{
			pRemoteSystem->remoteStateBytes[1] = AUTH_TYPE_NPC;
			AcceptConnection(pRemoteSystem);
		}
		else
		{
			pRemoteSystem->connectMode = RakPeer::RemoteSystemStruct::DISCONNECT_ASAP_SILENTLY;
		}
	}
	else
	{
		BYTE byteKeyIndex = pRemoteSystem->remoteStateBytes[0];
		if(!strcmp(AuthKeyTable[byteKeyIndex].replyKey,szKey))
		{
			pRemoteSystem->remoteStateBytes[1] = AUTH_TYPE_PLAYER;
			AcceptConnection(pRemoteSystem);
		}
		else
		{
			pRemoteSystem->remoteStateBytes[1] = AUTH_TYPE_INVALID;
			pRemoteSystem->connectMode = RakPeer::RemoteSystemStruct::DISCONNECT_ASAP_SILENTLY;
		}
	}
}

//----------------------------------------------------
