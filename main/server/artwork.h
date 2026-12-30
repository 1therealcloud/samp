/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		artwork.h
	desc:
		Custom models, read from the artwork config

*/

#ifndef SAMPSRV_ARTWORK_H
#define SAMPSRV_ARTWORK_H

#define ARTWORK_TYPE_CHAR		1
#define ARTWORK_TYPE_SIMPLE		2

#define ARTWORK_FILE_DFF		1
#define ARTWORK_FILE_TXD		2

#pragma pack(1)
typedef struct _ARTWORK_MODEL
{
	BYTE	byteType;
	int		iVirtualWorld;
	int		iBaseID;
	int		iNewID;
	char	szDffName[261];
	char	szTxdName[261];
	DWORD	dwDffChecksum;
	DWORD	dwTxdChecksum;
	DWORD	dwDffSize;
	DWORD	dwTxdSize;
	BYTE	byteTimeOn;
	BYTE	byteTimeOff;
} ARTWORK_MODEL;

//----------------------------------------------------

#include "../saco/game/modelarray.h"

#pragma pack(1)
class CArtwork
{
public:

	char			m_szPath[261];
	CModelArray<ARTWORK_MODEL *> m_Models;

	CArtwork(char *szPath);

	BOOL LoadConfig(char *szFile);
	void InitForPlayer(PLAYERID PlayerID);
	void ProcessRequest(PLAYERID PlayerID, BYTE byteFileType, DWORD dwChecksum);
	int GetBaseID(int iNewID);
	int RemoveModel(DWORD dwIndex);
	void RemoveModelByNewID(int iNewID);
	DWORD AddModel(BYTE byteType, int iVirtualWorld, int iBaseID, int iNewID, char *szDffName, char *szTxdName, BYTE byteTimeOn, BYTE byteTimeOff);

	ARTWORK_MODEL *FindByDff(DWORD dwChecksum);
	ARTWORK_MODEL *FindByTxd(DWORD dwChecksum);

private:

	void SendFile(BYTE byteFileType, DWORD dwChecksum, char *szFileName, DWORD dwFileSize, PLAYERID PlayerID);
	int CheckFile(char *szFileName, DWORD *pdwChecksum);
	DWORD GetNameChecksum(char *szName);
	int FilterFileName(char *szOut, int iMaxLen, char *szIn);
	char *GetLineParams(char *szLine);


	void AddSimpleModel(char *szParams);
	void AddCharModel(char *szParams);
	void ProcessLine(char *szLine);
};

extern CArtwork *pArtwork;

//----------------------------------------------------

#endif
