//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2006 SA:MP team
//
//   Tool for the first archive format ("SAA1", 0.1)
//
//----------------------------------------------------------

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#include "ArchiveBuilder.h"

DWORD dwSeed;

//------------------------------------

void CreateArchive(PCHAR szFileList, PCHAR szArchive)
{
	CArchiveBuilder builder(dwSeed);
	char szLine[MAX_PATH + 2];

	FILE* fiList = fopen(szFileList, "r");
	if (!fiList)
		throw "Could not find file list.";

	builder.New();
	while (fgets(szLine, sizeof(szLine), fiList))
	{
		szLine[strcspn(szLine, "\r\n")] = 0;
		if (szLine[0] == 0 || szLine[0] == '#')
			continue;

		if (strcmp(szLine, "*") == 0)
		{
			builder.SkipKey();
			continue;
		}

		printf("Adding file: %s\n", szLine);
		try
		{
			builder.AddFile(szLine);
		}
		catch (...)
		{
			fclose(fiList);
			throw;
		}
	}
	fclose(fiList);

	printf("Writing archive...\n");
	builder.WriteArchive(szArchive);
}

//------------------------------------

void AddFiles(PCHAR szArchive, int iCount, PCHAR* pszFiles)
{
	CArchiveBuilder builder(dwSeed);
	builder.LoadArchive(szArchive);
	for (int i=0; i<iCount; i++)
	{
		printf("Adding file: %s\n", pszFiles[i]);
		builder.AddFile(pszFiles[i]);
	}
	builder.WriteArchive(szArchive);
}

//------------------------------------

void DeleteFiles(PCHAR szArchive, int iCount, PCHAR* pszFiles)
{
	CArchiveBuilder builder(dwSeed);
	builder.LoadArchive(szArchive);
	for (int i=0; i<iCount; i++)
	{
		printf("Deleting file: %s\n", pszFiles[i]);
		builder.DeleteFile(pszFiles[i]);
	}
	builder.WriteArchive(szArchive);
}

//------------------------------------

// The game always takes the first file with a name, so the later ones are never used
BOOL IsDuplicate(CArchiveBuilder* pBuilder, DWORD dwIndex)
{
	for (DWORD i=0; i<dwIndex; i++)
		if (_stricmp(pBuilder->GetEntry(i)->szName, pBuilder->GetEntry(dwIndex)->szName) == 0)
			return TRUE;
	return FALSE;
}

//------------------------------------

void ListArchive(PCHAR szArchive)
{
	CArchiveBuilder builder(dwSeed);
	builder.LoadArchive(szArchive);

	printf("  #  %-24s %10s %8s %8s    key\n", "name", "size", "offset", "blocks");
	for (DWORD i=0; i<builder.GetFileCount(); i++)
	{
		FS_FILE_ENTRY* pEntry = builder.GetEntry(i);
		printf("%3u  %-24s %10u %8u %8u 0x%04x%s\n", i, pEntry->szName, pEntry->dwRealSize,
			pEntry->dwOffset, pEntry->dwSize, pEntry->wKey,
			IsDuplicate(&builder, i) ? "  (duplicate, never used)" : "");
	}
}

//------------------------------------

void ExtractArchive(PCHAR szArchive, PCHAR szDir)
{
	CArchiveBuilder builder(dwSeed);
	char szPath[MAX_PATH];

	builder.LoadArchive(szArchive);
	CreateDirectory(szDir, NULL);

	for (DWORD i=0; i<builder.GetFileCount(); i++)
	{
		PCHAR szName = builder.GetEntry(i)->szName;

		// The names come from the archive, don't let them leave the directory
		if (szName[0] == 0 || strpbrk(szName, "\\/:") || strcmp(szName, "..") == 0 || strcmp(szName, ".") == 0)
			throw "Bad file name in the archive.";
		if (strlen(szDir) + strlen(szName) + 8 > sizeof(szPath))
			throw "The path is too long.";

		if (IsDuplicate(&builder, i))
			sprintf(szPath, "%s\\%s.%u", szDir, szName, i);
		else
			sprintf(szPath, "%s\\%s", szDir, szName);

		printf("Extracting file: %s\n", szPath);
		builder.ExtractFile(i, szPath);
	}
}

//------------------------------------

// Loads the archive with the client's own code and compares it with the files
void VerifyArchive(PCHAR szFileList, PCHAR szArchive)
{
	// Never deleted: CFileSystem::Unload frees its data array more than once
	CFileSystem* pFileSystem = new CFileSystem();
	char szLine[MAX_PATH + 2];
	BOOL bFailed = FALSE;

	if (!pFileSystem->Load(szArchive))
		throw "Failed to load archive.";

	FILE* fiList = fopen(szFileList, "r");
	if (!fiList)
		throw "Could not find file list.";

	while (fgets(szLine, sizeof(szLine), fiList))
	{
		szLine[strcspn(szLine, "\r\n")] = 0;
		if (szLine[0] == 0 || szLine[0] == '#' || strcmp(szLine, "*") == 0)
			continue;

		printf("Verifying file: %s...\t", szLine);

		DWORD dwIndex = pFileSystem->GetFileIndex(CArchiveBuilder::ExtractFileName(szLine));
		if (dwIndex == FS_INVALID_FILE)
		{
			printf("not found in archive\n");
			bFailed = TRUE;
			continue;
		}

		FILE* fiData = fopen(szLine, "rb");
		if (!fiData)
		{
			printf("could not open\n");
			bFailed = TRUE;
			continue;
		}

		DWORD dwSize = pFileSystem->GetFileSize(dwIndex);
		BYTE* pbData = new BYTE[dwSize + 1];
		// One more byte than the archive has, to notice a longer file
		BOOL bSame = fread(pbData, 1, dwSize + 1, fiData) == dwSize &&
			memcmp(pbData, pFileSystem->GetFileData(dwIndex), dwSize) == 0;
		delete[] pbData;
		fclose(fiData);

		printf(bSame ? "Verified.\n" : "DIFFERENT\n");
		if (!bSame)
			bFailed = TRUE;
	}
	fclose(fiList);

	if (bFailed)
		throw "Failed to verify the archive.";
}

//------------------------------------

// The keys of a SAA1 archive are stored in the archive itself, only the seed
// they are made from is worth keeping. The client doesn't need to be rebuilt.
void GenerateSeed()
{
	FILE* f = fopen("seed.txt", "w");
	if (!f)
		throw "Could not write seed.txt.";
	fprintf(f, "0x%08x\n", dwSeed);
	fclose(f);
	printf("New seed: 0x%08x\n", dwSeed);
}

//------------------------------------

void PrintUsage()
{
	printf("Usage:\n");
	printf("  -c [filelist.txt] [samp.saa]\n  \tGenerates samp.saa from filelist.txt\n");
	printf("  -v [filelist.txt] [samp.saa]\n  \tVerifies samp.saa using filelist.txt\n");
	printf("  -l [samp.saa]\n  \tLists the files\n");
	printf("  -x samp.saa directory\n  \tExtracts all files\n");
	printf("  -a samp.saa file.dat ...\n  \tAdds files to the end\n");
	printf("  -d samp.saa file.dat ...\n  \tDeletes files\n");
	printf("  -gk\tGenerates a new seed for the keys and writes it to seed.txt\n");
	printf("\n  -s seed\tbefore the command: fixed seed for the keys, gives the same archive every time\n");
	printf("  In the file list '#' starts a comment, a line with only '*' skips one key.\n");
}

//------------------------------------

int main(int argc, char** argv)
{
	printf("SA:MP Archive Tool\n\n");

	LARGE_INTEGER liCounter;
	QueryPerformanceCounter(&liCounter);
	dwSeed = liCounter.LowPart ^ GetTickCount();

	if (argc > 2 && strcmp(argv[1], "-s") == 0)
	{
		dwSeed = strtoul(argv[2], NULL, 0);
		argc -= 2;
		argv += 2;
	}

	if (argc < 2)
	{
		PrintUsage();
		return 1;
	}

	PCHAR szCommand = argv[1];
	PCHAR szFileList = (argc > 2) ? argv[2] : "filelist.txt";
	PCHAR szArchive = (argc > 3) ? argv[3] : "samp.saa";

	try
	{
		if (strcmp(szCommand, "-c") == 0)
			CreateArchive(szFileList, szArchive);
		else if (strcmp(szCommand, "-v") == 0)
			VerifyArchive(szFileList, szArchive);
		else if (strcmp(szCommand, "-gk") == 0)
			GenerateSeed();
		else if (strcmp(szCommand, "-l") == 0)
			ListArchive((argc > 2) ? argv[2] : "samp.saa");
		else if (strcmp(szCommand, "-x") == 0 && argc == 4)
			ExtractArchive(argv[2], argv[3]);
		else if (strcmp(szCommand, "-a") == 0 && argc > 3)
			AddFiles(argv[2], argc - 3, argv + 3);
		else if (strcmp(szCommand, "-d") == 0 && argc > 3)
			DeleteFiles(argv[2], argc - 3, argv + 3);
		else
		{
			PrintUsage();
			return 1;
		}
	}
	catch (char* szError)
	{
		printf("Error: %s\n", szError);
		return 1;
	}

	printf("Done.\n");
	return 0;
}
