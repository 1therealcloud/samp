//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2006 SA:MP team
//
//   Builder for the first archive format ("SAA1")
//
//----------------------------------------------------------

#pragma once

#include <windows.h>
#include <stdio.h>

#include "../saco/filesystem.h"

// The file list lives in the first two blocks, the file data starts right after them.
#define SAA_HEADER_BLOCKS	2
#define SAA_HEADER_SIZE		(SAA_HEADER_BLOCKS * FS_BLOCK_SIZE)
#define SAA_MAX_FILES		((SAA_HEADER_SIZE - sizeof(FS_HEADER)) / sizeof(FS_FILE_ENTRY))

class CArchiveBuilder
{
private:
	FS_HEADER		m_Header;
	FS_FILE_ENTRY	m_Entries[SAA_MAX_FILES];
	BYTE*			m_pbData[SAA_MAX_FILES];	// encrypted, dwSize blocks
	BOOL			m_bExtraBlock[SAA_MAX_FILES];
	DWORD			m_dwSeed;

	WORD GetRandomKey();
	void CryptData(BYTE* pbData, DWORD dwSize, WORD wKey, BOOL bEncrypt);
	void CryptBlocks(BYTE* pbData, DWORD dwBlocks, WORD wKey, BOOL bEncrypt);

public:
	CArchiveBuilder(DWORD dwSeed);
	~CArchiveBuilder();

	void New();
	void LoadArchive(PCHAR szArchive);
	void WriteArchive(PCHAR szArchive);

	void AddFile(PCHAR szFileName);
	void SkipKey() { GetRandomKey(); }
	void DeleteFile(PCHAR szName);
	void ExtractFile(DWORD dwIndex, PCHAR szFileName);

	DWORD GetFileCount() { return m_Header.dwFileCount; }
	FS_FILE_ENTRY* GetEntry(DWORD dwIndex) { return &m_Entries[dwIndex]; }

	static PCHAR ExtractFileName(PCHAR szString);
};
