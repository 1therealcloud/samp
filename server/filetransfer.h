/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		filetransfer.h
	desc:
		Sends the custom model files to a player

*/

#ifndef SAMPSRV_FILETRANSFER_H
#define SAMPSRV_FILETRANSFER_H

#define TRANSFER_CHUNK_SIZE		4096

#define TRANSFER_STATE_NONE		0
#define TRANSFER_STATE_SENDING	1
#define TRANSFER_STATE_READING	2

//----------------------------------------------------

#pragma pack(1)
class CFileTransfer
{
public:

	int			m_iActive;
	FILE		*m_pFile;
	BYTE		m_byteState;
	int			m_iUnused;
	DWORD		m_dwStartTick;
	PLAYERID	m_PlayerID;
	DWORD		m_dwSent;
	unsigned int	m_uiCompressedSize;
	unsigned int	m_uiRawSize;
	BYTE		m_byteUnused;
	BYTE		m_byteCompressed[TRANSFER_CHUNK_SIZE];
	DWORD		m_dwChunkCount;
	DWORD		m_dwChunk;
	bool		m_bRedirected;
	DWORD		m_dwChecksum;
	BYTE		m_byteFileType;

	CFileTransfer();
	~CFileTransfer() { Close(); };

	void SetID(PLAYERID PlayerID) { m_PlayerID = PlayerID; };

	void Close();
	int ReadChunk();
	void SendError();
	void SendUrl(char *szUrl);
	void Start(BYTE byteFileType, DWORD dwChecksum, char *szFileName, DWORD dwFileSize);
	void Process(float fElapsedTime);
};

//----------------------------------------------------

#endif
