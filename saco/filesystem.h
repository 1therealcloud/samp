//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2006 SA:MP team
//
// Version: $Id: filesystem.h,v 1.5 2006/03/29 02:38:51 kyeman Exp $
//
//----------------------------------------------------------

#pragma once

#pragma pack(1)

//----------------------------------------------------------

#define FS_FILE_MAGIC	0x31414153	// "SAA1"
#define FS_BLOCK_SIZE	0x800		// 2kb
#define FS_INVALID_FILE	0xFFFFFFFF
#define FS_ENCKEY_VAR	37625
#define FS_ENC_CONST1	54825
#define FS_ENC_CONST2	91722

//----------------------------------------------------------

typedef struct _FS_HEADER
{
	DWORD dwSAAV;
	DWORD dwFileCount;
	WORD  wKey;
} FS_HEADER;

typedef struct _FS_FILE_ENTRY
{
	DWORD dwOffset;
	DWORD dwSize;
	char szName[24];
	DWORD dwRealSize;
	WORD wKey;
} FS_FILE_ENTRY;

//----------------------------------------------------------

class CFileSystem
{
private:
	bool m_bLoaded;
	DWORD m_dwFileCount;
	WORD m_wKey;
	FS_FILE_ENTRY* m_pFileList;
	BYTE** m_pFileData;
public:
	CFileSystem();
	~CFileSystem();

	bool Load(char* szFileName);
	void Unload();

	DWORD GetFileIndex(char* szFileName);
	DWORD GetFileSize(DWORD dwFileIndex);
	BYTE* GetFileData(DWORD dwFileIndex);

	void DecryptData(BYTE* pData, DWORD dwDataLen, WORD wKey);
};

//----------------------------------------------------------
// EOF