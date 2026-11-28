//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2006 SA:MP team
//
//----------------------------------------------------------

#pragma once

#include <windows.h>
#include <vector>

#include "ArchiveCommon.h"

typedef struct _AB_ENTRY_MEMSTATE 
{
	SAA_ENTRY*	pEntry;

	DWORD		dwEntryTableOffset;
	BYTE*		pbTEAKey;

	CHAR		szFileName[32];
	DWORD		dwFileNameHash;
	DWORD		dwFileSize;
	FILE*		fiFile;

	_AB_ENTRY_MEMSTATE()
	{
		dwEntryTableOffset = 0;
	}

} AB_ENTRY_MEMSTATE;

typedef std::vector<AB_ENTRY_MEMSTATE*> EntryMemStateVector_t;

class CArchiveBuilder
{
private:
	DWORD m_dwNumEntries;
	DWORD m_dwFDSize;
	BOOL  m_bProperHeader;
	BOOL  m_bSigned = TRUE;

	EntryMemStateVector_t m_vecEntries;

	static DWORD ms_dwHashInit;
	DWORD HashString(PCHAR szString);
	PCHAR ExtractFileName(PCHAR szString);
	DWORD GetRandom();

	void BuildHeader(SAA_FILE_HEADER* pFileHeader);
	void BuildEntryTable(SAA_ENTRY* pEntryTable, DWORD dwInvalidIndex);
	void BuildEntryData(FILE* fiArchive);
	void SignArchive(FILE *fiArchive, DWORD dwSignatureOffset, SAA_FILE_HEADER *pHeader);
	
public:
	CArchiveBuilder(void);
	CArchiveBuilder(DWORD dwNumEntries, DWORD dwFDSize, BOOL bProperHeader);
	~CArchiveBuilder(void);

	DWORD AddFile(PCHAR szFileName);
	void SetSigned(BOOL bSigned) { m_bSigned = bSigned; }
	void WriteArchive(PCHAR szFileName);
};
