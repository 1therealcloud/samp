/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		artwork.cpp
	desc:
		Custom models, read from the artwork config

*/

#include "main.h"
#include "filechecks.h"

//----------------------------------------------------
// 0x497480

CArtwork::CArtwork(char *szPath)
{
	memset(m_szPath,0,sizeof(m_szPath));
	strncpy(m_szPath,szPath,MAX_PATH);
}

//----------------------------------------------------
// 0x496ce0

void CArtwork::InitForPlayer(PLAYERID PlayerID)
{
	RakNet::BitStream bsModel;

	for(DWORD i = 0; i != m_Models.GetCount(); i++)
	{
		ARTWORK_MODEL *pModel = m_Models.Get(i);

		bsModel.Write(i);
		bsModel.Write((int)m_Models.GetCount());
		bsModel.Write(pModel->byteType);
		bsModel.Write(pModel->iVirtualWorld);
		bsModel.Write(pModel->iBaseID);
		bsModel.Write(pModel->iNewID);
		bsModel.Write(pModel->dwDffChecksum);
		bsModel.Write(pModel->dwTxdChecksum);
		bsModel.Write(pModel->dwDffSize);
		bsModel.Write(pModel->dwTxdSize);
		bsModel.Write(pModel->byteTimeOn);
		bsModel.Write(pModel->byteTimeOff);

		if(pNetGame) pNetGame->SendRPC(RPC_ScrModelInfo,&bsModel,PlayerID,2);
		bsModel.Reset();
	}
}

//----------------------------------------------------
// 0x496ee0

ARTWORK_MODEL *CArtwork::FindByDff(DWORD dwChecksum)
{
	for(DWORD i = 0; i != m_Models.GetCount(); i++)
	{
		ARTWORK_MODEL *pModel = m_Models.Get(i);
		if(dwChecksum == pModel->dwDffChecksum) return pModel;
	}
	return NULL;
}

//----------------------------------------------------
// 0x496f20

ARTWORK_MODEL *CArtwork::FindByTxd(DWORD dwChecksum)
{
	for(DWORD i = 0; i != m_Models.GetCount(); i++)
	{
		ARTWORK_MODEL *pModel = m_Models.Get(i);
		if(dwChecksum == pModel->dwTxdChecksum) return pModel;
	}
	return NULL;
}

//----------------------------------------------------
// 0x496b70

void CArtwork::SendFile(BYTE byteFileType, DWORD dwChecksum, char *szFileName, DWORD dwFileSize, PLAYERID PlayerID)
{
	if(pNetGame && pNetGame->GetPlayerPool())
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(PlayerID);
		if(pPlayer) pPlayer->m_pFileTransfer->Start(byteFileType,dwChecksum,szFileName,dwFileSize);
	}
}

//----------------------------------------------------
// 0x496f60

void CArtwork::ProcessRequest(PLAYERID PlayerID, BYTE byteFileType, DWORD dwChecksum)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()) return;

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(PlayerID);
	if(!pPlayer) return;

	pPlayer->m_pFileTransfer->m_bRedirected = false;
	pPlayer->m_pFileTransfer->m_dwChecksum = dwChecksum;
	pPlayer->m_pFileTransfer->m_byteFileType = byteFileType;

	CFilterScripts *pFilterScripts = pNetGame->GetFilterScripts();
	CGameMode *pGameMode = pNetGame->GetGameMode();
	int iFilterRet = 1, iGameRet = 1;

	iFilterRet = pFilterScripts->OnPlayerRequestDownload(PlayerID,byteFileType,dwChecksum);
	if(iFilterRet) iGameRet = pGameMode->OnPlayerRequestDownload(PlayerID,byteFileType,dwChecksum);

	if(pPlayer->m_pFileTransfer->m_bRedirected) return;

	if(iFilterRet && iGameRet)
	{
		ARTWORK_MODEL *pModel = NULL;
		char szPath[261];

		if(byteFileType == ARTWORK_FILE_TXD) pModel = FindByTxd(dwChecksum);
		else if(byteFileType == ARTWORK_FILE_DFF) pModel = FindByDff(dwChecksum);

		if(!pModel) {
			pPlayer->m_pFileTransfer->SendError();
			return;
		}
		{
			if(byteFileType == ARTWORK_FILE_TXD) {
				sprintf(szPath,"%s/%s",m_szPath,pModel->szTxdName);
				SendFile(ARTWORK_FILE_TXD,dwChecksum,szPath,pModel->dwTxdSize,PlayerID);
			}
			else if(byteFileType == ARTWORK_FILE_DFF) {
				sprintf(szPath,"%s/%s",m_szPath,pModel->szDffName);
				SendFile(ARTWORK_FILE_DFF,dwChecksum,szPath,pModel->dwDffSize,PlayerID);
			}
			return;
		}
	}
	pPlayer->m_pFileTransfer->SendError();
}

//----------------------------------------------------
// 0x496bc0

int CArtwork::CheckFile(char *szFileName, DWORD *pdwChecksum)
{
	char szPath[261];
	sprintf(szPath,"%s/%s",m_szPath,szFileName);
	return FileCheckSum(szPath,pdwChecksum);
}

//----------------------------------------------------
// 0x496c00

DWORD CArtwork::GetNameChecksum(char *szName)
{
	return CheckSum(0,szName,strlen(szName));
}

//----------------------------------------------------
// 0x496c30

int CArtwork::FilterFileName(char *szOut, int iMaxLen, char *szIn)
{
	int iLen = strlen(szIn);
	int i = 0;
	int iOut = 0;

	while(i != iLen)
	{
		if(szIn[i] >= '-' && szIn[i] <= 'z') {
			szOut[iOut] = szIn[i];
			iOut++;
		}
		i++;
	}
	szOut[iOut] = '\0';
	return iOut;
}

//----------------------------------------------------
// 0x496c90

char *CArtwork::GetLineParams(char *szLine)
{
	char *szStart = strchr(szLine,'(');
	char *szEnd = strchr(szLine,')');
	if(!szStart || !szEnd) return NULL;

	strncpy(szLine,szStart+1,szEnd-szStart-1);
	szLine[szEnd-szStart-1] = '\0';
	return szLine;
}

//----------------------------------------------------
// 0x497120

int CArtwork::GetBaseID(int iNewID)
{
	for(DWORD i = 0; i != m_Models.GetCount(); i++)
	{
		ARTWORK_MODEL *pModel = m_Models.Get(i);
		if(pModel->iNewID == iNewID) return pModel->iBaseID;
	}
	return -1;
}

//----------------------------------------------------
// 0x497170

DWORD CArtwork::AddModel(BYTE byteType, int iVirtualWorld, int iBaseID, int iNewID, char *szDffName, char *szTxdName, BYTE byteTimeOn, BYTE byteTimeOff)
{
	ARTWORK_MODEL *pModel = (ARTWORK_MODEL *)calloc(1,sizeof(ARTWORK_MODEL));

	pModel->byteType = byteType;
	pModel->iVirtualWorld = iVirtualWorld;
	pModel->iBaseID = iBaseID;
	pModel->iNewID = iNewID;
	strncpy(pModel->szDffName,szDffName,MAX_PATH);
	strncpy(pModel->szTxdName,szTxdName,MAX_PATH);
	pModel->byteTimeOn = byteTimeOn;
	pModel->byteTimeOff = byteTimeOff;

	if(pModel->byteType == 4) {
		pModel->dwDffChecksum = GetNameChecksum(pModel->szDffName);
	} else {
		pModel->dwDffSize = CheckFile(pModel->szDffName,&pModel->dwDffChecksum);
		logprintf("[artwork:crc] %s CRC = 0x%X",pModel->szDffName,pModel->dwDffChecksum);
		if(!pModel->dwDffSize) {
			logprintf("[artwork:error] Bad file: %s",pModel->szDffName);
			return 0;
		}
	}

	pModel->dwTxdSize = CheckFile(pModel->szTxdName,&pModel->dwTxdChecksum);
	logprintf("[artwork:crc] %s CRC = 0x%X",pModel->szTxdName,pModel->dwTxdChecksum);
	if(!pModel->dwTxdSize) {
		logprintf("[artwork:error] Bad file: %s",pModel->szTxdName);
		return 0;
	}

	DWORD dwIndex = m_Models.Insert(pModel);

	if(pNetGame)
	{
		RakNet::BitStream bsModel;

		bsModel.Write(dwIndex);
		bsModel.Write((int)m_Models.GetCount());
		bsModel.Write(pModel->byteType);
		bsModel.Write(pModel->iVirtualWorld);
		bsModel.Write(pModel->iBaseID);
		bsModel.Write(pModel->iNewID);
		bsModel.Write(pModel->dwDffChecksum);
		bsModel.Write(pModel->dwTxdChecksum);
		bsModel.Write(pModel->dwDffSize);
		bsModel.Write(pModel->dwTxdSize);
		bsModel.Write(pModel->byteTimeOn);
		bsModel.Write(pModel->byteTimeOff);

		pNetGame->BroadcastRPC(RPC_ScrModelInfo,&bsModel,INVALID_PLAYER_ID,2);
	}
	return dwIndex;
}

//----------------------------------------------------
// 0x4974c0

void CArtwork::AddSimpleModel(char *szParams)
{
	if(!szParams) return;

	char szDffName[261];
	char szTxdName[261];

	int iVirtualWorld = atoi(strtok(szParams,","));
	int iBaseID = atoi(strtok(NULL,","));
	int iNewID = atoi(strtok(NULL,","));
	FilterFileName(szDffName,MAX_PATH,strtok(NULL,","));
	FilterFileName(szTxdName,MAX_PATH,strtok(NULL,","));

	AddModel(ARTWORK_TYPE_SIMPLE,iVirtualWorld,iBaseID,iNewID,szDffName,szTxdName,0,0);
}

//----------------------------------------------------
// 0x497590

void CArtwork::AddCharModel(char *szParams)
{
	if(!szParams) return;

	char szDffName[261];
	char szTxdName[261];

	int iBaseID = atoi(strtok(szParams,","));
	int iNewID = atoi(strtok(NULL,","));
	FilterFileName(szDffName,MAX_PATH,strtok(NULL,","));
	FilterFileName(szTxdName,MAX_PATH,strtok(NULL,","));

	AddModel(ARTWORK_TYPE_CHAR,-1,iBaseID,iNewID,szDffName,szTxdName,0,0);
}

//----------------------------------------------------
// 0x497640

void CArtwork::ProcessLine(char *szLine)
{
	if(!strncmp(szLine,"AddCharModel",12)) {
		AddCharModel(GetLineParams(szLine));
	}
	else if(!strncmp(szLine,"AddSimpleModel",14)) {
		AddSimpleModel(GetLineParams(szLine));
	}
}

//----------------------------------------------------

int CArtwork::RemoveModel(DWORD dwIndex)
{
	ARTWORK_MODEL *pModel = m_Models.Get(dwIndex);
	if(!pModel) return -1;

	if(pNetGame)
	{
		RakNet::BitStream bsModel;

		bsModel.Write(dwIndex);
		bsModel.Write(pModel->byteType);
		bsModel.Write(pModel->iVirtualWorld);
		bsModel.Write(pModel->iBaseID);
		bsModel.Write(pModel->iNewID);
		bsModel.Write(pModel->dwDffChecksum);
		bsModel.Write(pModel->dwTxdChecksum);
		bsModel.Write(pModel->dwDffSize);
		bsModel.Write(pModel->dwTxdSize);

		pNetGame->BroadcastRPC(RPC_ScrCustomModelsReset,&bsModel,INVALID_PLAYER_ID,2);
	}

	free(pModel);
	m_Models.Remove(dwIndex);
	return dwIndex;
}

//----------------------------------------------------

void CArtwork::RemoveModelByNewID(int iNewID)
{
	for(DWORD i = 0; i != m_Models.GetCount(); i++)
	{
		ARTWORK_MODEL *pModel = m_Models.Get(i);
		if(pModel->iNewID == iNewID) {
			RemoveModel(i);
			return;
		}
	}
}

//----------------------------------------------------
// 0x4976a0

BOOL CArtwork::LoadConfig(char *szFile)
{
	char szPath[261];
	char szLine[513];

	sprintf(szPath,"%s/%s",m_szPath,szFile);

	FILE *f = fopen(szPath,"r");
	if(!f) return FALSE;

	while(!feof(f))
	{
		memset(szLine,0,sizeof(szLine));
		fgets(szLine,512,f);
		ProcessLine(szLine);
	}

	fclose(f);
	return TRUE;
}
