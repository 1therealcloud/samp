/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		filetransfer.cpp
	desc:
		Sends the custom model files to a player

*/

#include "main.h"
#include "../raknet/GetTime.h"
#include "../lzma/LzmaLib.h"
extern CNetGame *pNetGame;

//----------------------------------------------------

// 0x4880a0

CFileTransfer::CFileTransfer()
{
	m_pFile = NULL;
	m_dwStartTick = RakNet::GetTime();
	m_PlayerID = INVALID_PLAYER_ID;
	m_byteState = TRANSFER_STATE_NONE;
	m_dwSent = 0;
	m_byteUnused = 0;
}

//----------------------------------------------------

// 0x4880d0

CFileTransfer::~CFileTransfer()
{
	if (m_pFile)
	{
		fclose(m_pFile);
		m_pFile = NULL;
	}
}

//----------------------------------------------------

// 0x4881a0

void CFileTransfer::SendError()
{
	RakNet::BitStream bsSend;
	bsSend.Write((BYTE)0);
	if (pNetGame) pNetGame->SendRPC(RPC_ScrModelFile, &bsSend, m_PlayerID, 5);
}

//----------------------------------------------------

// 0x488240

void CFileTransfer::SendUrl(char *szUrl)
{
	BYTE byteLen = strlen(szUrl);
	RakNet::BitStream bsSend;
	bsSend.Write((BYTE)6);
	bsSend.Write(m_byteFileType);
	bsSend.Write(m_dwChecksum);
	bsSend.Write(byteLen);
	bsSend.Write(szUrl, byteLen);
	if (pNetGame) pNetGame->SendRPC(RPC_ScrModelFile, &bsSend, m_PlayerID, 5);
	m_bRedirected = true;
}

//----------------------------------------------------

// 0x488360

void CFileTransfer::Start(BYTE byteFileType, DWORD dwChecksum, char *szFileName, DWORD dwFileSize)
{
	if (m_pFile) return;

	if (!dwFileSize)
	{
		SendError();
		return;
	}

	m_pFile = fopen(szFileName, "rb");
	if (!m_pFile)
	{
		SendError();
		return;
	}

	RakNet::BitStream bsSend;
	bsSend.Write((BYTE)5);
	bsSend.Write(byteFileType);
	bsSend.Write(dwChecksum);
	if (pNetGame) pNetGame->SendRPC(RPC_ScrModelFile, &bsSend, m_PlayerID, 5);

	m_iActive = 1;
	m_byteState = TRANSFER_STATE_READING;
	m_uiCompressedSize = 0;
	m_dwChunk = 0;
	m_dwChunkCount = dwFileSize / TRANSFER_CHUNK_SIZE;
}

//----------------------------------------------------

// 0x4880f0

int CFileTransfer::ReadChunk()
{
	BYTE byteProps[LZMA_PROPS_SIZE];
	BYTE byteRaw[TRANSFER_CHUNK_SIZE];
	size_t uiPropsSize = LZMA_PROPS_SIZE;

	if (feof(m_pFile))
	{
		fclose(m_pFile);
		m_pFile = NULL;
		return -1;
	}

	size_t uiRead = fread(byteRaw, 1, TRANSFER_CHUNK_SIZE, m_pFile);
	m_uiRawSize = uiRead;
	m_uiCompressedSize = TRANSFER_CHUNK_SIZE;
	int iRet = LzmaCompress(m_byteCompressed, &m_uiCompressedSize, byteRaw, uiRead, byteProps, &uiPropsSize, 1, 0x10000, 3, 0, 2, 32, 1);
	if (iRet != SZ_OK) logprintf("Compress error: %d", iRet);

	m_byteState = TRANSFER_STATE_SENDING;
	m_dwSent = 0;
	return m_uiCompressedSize;
}

//----------------------------------------------------

// 0x4884a0

void CFileTransfer::Process(float fElapsedTime)
{
	RakNet::BitStream bsSend;
	DWORD dwSize = pNetGame->GetRakServer()->GetMTUSize() - 40;

	if (m_iActive != 1) return;

	if (m_byteState == TRANSFER_STATE_READING)
	{
		if (ReadChunk() == -1)
		{
			bsSend.Reset();
			bsSend.Write((BYTE)2);
			if (pNetGame) pNetGame->SendRPC(RPC_ScrModelFile, &bsSend, m_PlayerID, 5);
			m_byteState = TRANSFER_STATE_NONE;
			m_iActive = 0;
			return;
		}
		m_dwChunk++;
	}

	if (m_byteState == TRANSFER_STATE_SENDING)
	{
		bsSend.Reset();
		bsSend.Write((BYTE)1);
		if (m_dwSent + dwSize >= m_uiCompressedSize)
		{
			dwSize = m_uiCompressedSize - m_dwSent;
			m_byteState = TRANSFER_STATE_READING;
		}
		bsSend.Write(m_byteState);
		bsSend.Write(m_uiRawSize);
		bsSend.Write(dwSize);
		bsSend.Write((char*)&m_byteCompressed[m_dwSent], dwSize);
		if (pNetGame) pNetGame->SendRPC(RPC_ScrModelFile, &bsSend, m_PlayerID, 5);
		m_dwSent += dwSize;
	}

	if (m_byteState == TRANSFER_STATE_READING && m_dwChunk > m_dwChunkCount)
	{
		bsSend.Reset();
		bsSend.Write((BYTE)2);
		if (pNetGame) pNetGame->SendRPC(RPC_ScrModelFile, &bsSend, m_PlayerID, 5);
		m_byteState = TRANSFER_STATE_NONE;
		m_iActive = 0;
		fclose(m_pFile);
		m_pFile = NULL;
	}
}

