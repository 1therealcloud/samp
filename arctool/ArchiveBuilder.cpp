//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2006 SA:MP team
//
//   Builder for the first archive format ("SAA1")
//
//   Block 0-1:  FS_HEADER, then dwFileCount FS_FILE_ENTRY encrypted
//               in one piece with the header key
//   Block 2...: file data, every 2kb block is encrypted on its own
//               with the key of its file
//
//----------------------------------------------------------

#include "ArchiveBuilder.h"

//------------------------------------

CArchiveBuilder::CArchiveBuilder(DWORD dwSeed)
{
	m_dwSeed = dwSeed;
	memset(&m_Header, 0, sizeof(m_Header));
	memset(m_Entries, 0, sizeof(m_Entries));
	memset(m_pbData, 0, sizeof(m_pbData));
	memset(m_bExtraBlock, 0, sizeof(m_bExtraBlock));
}

//------------------------------------

CArchiveBuilder::~CArchiveBuilder()
{
	for (DWORD i=0; i<m_Header.dwFileCount; i++)
		delete[] m_pbData[i];
}

//------------------------------------

WORD CArchiveBuilder::GetRandomKey()
{
	// The original tool was written in Delphi, its keys are Random(65535)
	m_dwSeed = m_dwSeed * 134775813 + 1;
	return (WORD)(((unsigned __int64)m_dwSeed * 65535) >> 32);
}

//------------------------------------

void CArchiveBuilder::CryptData(BYTE* pbData, DWORD dwSize, WORD wKey, BOOL bEncrypt)
{
	// Same as CFileSystem::DecryptData, the key always advances with the encrypted byte
	wKey ^= FS_ENCKEY_VAR;
	for (DWORD i=0; i<dwSize; i++)
	{
		BYTE bIn = pbData[i];
		BYTE bOut = (BYTE)(bIn ^ (wKey >> 8));
		wKey = (WORD)(((bEncrypt ? bOut : bIn) + wKey) * FS_ENC_CONST1 + FS_ENC_CONST2);
		pbData[i] = bOut;
	}
}

//------------------------------------

void CArchiveBuilder::CryptBlocks(BYTE* pbData, DWORD dwBlocks, WORD wKey, BOOL bEncrypt)
{
	for (DWORD i=0; i<dwBlocks; i++)
		CryptData(pbData + i * FS_BLOCK_SIZE, FS_BLOCK_SIZE, wKey, bEncrypt);
}

//------------------------------------

PCHAR CArchiveBuilder::ExtractFileName(PCHAR szString)
{
	PCHAR szName = szString;
	for (PCHAR p = szString; *p; p++)
		if (*p == '\\' || *p == '/')
			szName = p + 1;
	return szName;
}

//------------------------------------

void CArchiveBuilder::New()
{
	m_Header.dwSAAV = FS_FILE_MAGIC;
	m_Header.dwFileCount = 0;
	m_Header.wKey = GetRandomKey();
}

//------------------------------------

void CArchiveBuilder::LoadArchive(PCHAR szArchive)
{
	FILE* f = fopen(szArchive, "rb");
	if (!f)
		throw "Could not open the archive.";

	FS_HEADER header;
	DWORD i;
	fseek(f, 0, SEEK_END);
	DWORD dwArchiveBlocks = ftell(f) / FS_BLOCK_SIZE;
	fseek(f, 0, SEEK_SET);
	if (fread(&header, 1, sizeof(header), f) != sizeof(header) ||
		header.dwSAAV != FS_FILE_MAGIC)
	{
		fclose(f);
		throw "Not a SAA1 archive.";
	}
	if (header.dwFileCount > SAA_MAX_FILES)
	{
		fclose(f);
		throw "Too many files in the archive.";
	}

	DWORD dwListSize = header.dwFileCount * sizeof(FS_FILE_ENTRY);
	if (fread(m_Entries, 1, dwListSize, f) != dwListSize)
	{
		fclose(f);
		throw "The archive is truncated.";
	}
	CryptData((BYTE*)m_Entries, dwListSize, header.wKey, FALSE);

	m_Header = header;
	m_Header.dwFileCount = 0;	// grows with the loaded data, for the destructor

	for (i=0; i<header.dwFileCount; i++)
	{
		FS_FILE_ENTRY* pEntry = &m_Entries[i];
		pEntry->szName[sizeof(pEntry->szName)-1] = 0;

		if (pEntry->dwOffset > dwArchiveBlocks ||
			pEntry->dwSize > dwArchiveBlocks - pEntry->dwOffset ||
			pEntry->dwRealSize > pEntry->dwSize * FS_BLOCK_SIZE)
		{
			fclose(f);
			throw "The archive is damaged.";
		}

		m_pbData[i] = new BYTE[(pEntry->dwSize + 1) * FS_BLOCK_SIZE];
		m_bExtraBlock[i] = FALSE;
		m_Header.dwFileCount++;

		fseek(f, pEntry->dwOffset * FS_BLOCK_SIZE, SEEK_SET);
		if (fread(m_pbData[i], FS_BLOCK_SIZE, pEntry->dwSize, f) != pEntry->dwSize)
		{
			fclose(f);
			throw "The archive is truncated.";
		}

		// Keep the unused block after a file, see AddFile
		DWORD dwEnd = pEntry->dwOffset + pEntry->dwSize;
		DWORD dwNext = (i + 1 < header.dwFileCount) ? m_Entries[i+1].dwOffset : dwArchiveBlocks;
		if (dwNext == dwEnd + 1 && pEntry->dwRealSize == pEntry->dwSize * FS_BLOCK_SIZE)
			m_bExtraBlock[i] = (fread(m_pbData[i] + pEntry->dwSize * FS_BLOCK_SIZE, FS_BLOCK_SIZE, 1, f) == 1);
	}

	fclose(f);
}

//------------------------------------

void CArchiveBuilder::AddFile(PCHAR szFileName)
{
	if (m_Header.dwFileCount >= SAA_MAX_FILES)
		throw "Too many files for one archive.";

	PCHAR szName = ExtractFileName(szFileName);
	if (strlen(szName) >= sizeof(m_Entries[0].szName))
		throw "The file name is longer than 23 characters.";

	FILE* f = fopen(szFileName, "rb");
	if (!f)
		throw "Could not load archive data file.";

	fseek(f, 0, SEEK_END);
	DWORD dwRealSize = ftell(f);
	fseek(f, 0, SEEK_SET);

	DWORD i = m_Header.dwFileCount;
	FS_FILE_ENTRY* pEntry = &m_Entries[i];

	// The original tool writes dwRealSize / 2kb + 1 blocks. When the size is an exact
	// multiple of 2kb the last one is empty, and the entry doesn't count it.
	DWORD dwBlocks = dwRealSize / FS_BLOCK_SIZE + 1;

	memset(pEntry, 0, sizeof(FS_FILE_ENTRY));
	strcpy(pEntry->szName, szName);
	pEntry->dwRealSize = dwRealSize;
	pEntry->dwSize = (dwRealSize + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE;
	pEntry->wKey = GetRandomKey();

	m_pbData[i] = new BYTE[dwBlocks * FS_BLOCK_SIZE];
	memset(m_pbData[i], 0, dwBlocks * FS_BLOCK_SIZE);
	m_bExtraBlock[i] = (dwBlocks != pEntry->dwSize);
	m_Header.dwFileCount++;

	DWORD dwRead = fread(m_pbData[i], 1, dwRealSize, f);
	fclose(f);
	if (dwRead != dwRealSize)
		throw "Could not read archive data file.";

	CryptBlocks(m_pbData[i], dwBlocks, pEntry->wKey, TRUE);
}

//------------------------------------

void CArchiveBuilder::DeleteFile(PCHAR szName)
{
	DWORD i, dwFound = FS_INVALID_FILE;

	for (i=0; i<m_Header.dwFileCount && dwFound == FS_INVALID_FILE; i++)
		if (_stricmp(m_Entries[i].szName, szName) == 0)
			dwFound = i;

	if (dwFound == FS_INVALID_FILE)
		throw "There is no such file in the archive.";

	delete[] m_pbData[dwFound];
	m_Header.dwFileCount--;

	for (i=dwFound; i<m_Header.dwFileCount; i++)
	{
		m_Entries[i] = m_Entries[i+1];
		m_pbData[i] = m_pbData[i+1];
		m_bExtraBlock[i] = m_bExtraBlock[i+1];
	}

	// The data is packed again and the empty blocks go away
	for (i=0; i<m_Header.dwFileCount; i++)
		m_bExtraBlock[i] = FALSE;
}

//------------------------------------

void CArchiveBuilder::ExtractFile(DWORD dwIndex, PCHAR szFileName)
{
	FS_FILE_ENTRY* pEntry = &m_Entries[dwIndex];
	DWORD dwSize = pEntry->dwSize * FS_BLOCK_SIZE;
	BYTE* pbData = new BYTE[dwSize + 1];

	memcpy(pbData, m_pbData[dwIndex], dwSize);
	CryptBlocks(pbData, pEntry->dwSize, pEntry->wKey, FALSE);

	FILE* f = fopen(szFileName, "wb");
	DWORD dwWritten = 0;
	if (f)
	{
		dwWritten = fwrite(pbData, 1, pEntry->dwRealSize, f);
		if (fclose(f) != 0)
			dwWritten = FS_INVALID_FILE;
	}
	delete[] pbData;

	if (!f || dwWritten != pEntry->dwRealSize)
		throw "Could not write the extracted file.";
}

//------------------------------------

void CArchiveBuilder::WriteArchive(PCHAR szArchive)
{
	BYTE bHeader[SAA_HEADER_SIZE];
	DWORD i, dwOffset = SAA_HEADER_BLOCKS;
	BOOL bOk;

	// 1. Place the files
	for (i=0; i<m_Header.dwFileCount; i++)
	{
		m_Entries[i].dwOffset = dwOffset;
		dwOffset += m_Entries[i].dwSize + (m_bExtraBlock[i] ? 1 : 0);
	}

	// 2. Header and the encrypted file list
	//    (the original tool left stack garbage behind the list, we leave zeros)
	DWORD dwListSize = m_Header.dwFileCount * sizeof(FS_FILE_ENTRY);
	memset(bHeader, 0, sizeof(bHeader));
	memcpy(bHeader, &m_Header, sizeof(m_Header));
	memcpy(bHeader + sizeof(m_Header), m_Entries, dwListSize);
	CryptData(bHeader + sizeof(m_Header), dwListSize, m_Header.wKey, TRUE);

	// 3. Write it to a temporary file, so that an error doesn't destroy the old archive
	char szTemp[MAX_PATH];
	if (strlen(szArchive) + 5 > sizeof(szTemp))
		throw "The archive path is too long.";
	sprintf(szTemp, "%s.tmp", szArchive);

	FILE* f = fopen(szTemp, "wb");
	if (!f)
		throw "Could not create the archive.";

	bOk = fwrite(bHeader, 1, sizeof(bHeader), f) == sizeof(bHeader);
	for (i=0; bOk && i<m_Header.dwFileCount; i++)
	{
		DWORD dwBlocks = m_Entries[i].dwSize + (m_bExtraBlock[i] ? 1 : 0);
		bOk = fwrite(m_pbData[i], FS_BLOCK_SIZE, dwBlocks, f) == dwBlocks;
	}
	if (fclose(f) != 0)
		bOk = FALSE;

	if (!bOk || !MoveFileEx(szTemp, szArchive, MOVEFILE_REPLACE_EXISTING))
	{
		remove(szTemp);
		throw "Could not write the archive.";
	}
}

//------------------------------------
