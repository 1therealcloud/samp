//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2006 SA:MP team
//
//----------------------------------------------------------

#include <windows.h>
#include <stdio.h>
#include "anticheat.h"
#include "filesystem.h"
#include "main.h"

extern CFileSystem* pFileSystem;

//----------------------------------------------------------

CAntiCheat::CAntiCheat()
{
	m_bEnabled = FALSE;
	m_hRemoteAC = NULL;
}

//----------------------------------------------------------

CAntiCheat::~CAntiCheat()
{
	if (m_bEnabled)
		Disable();
}

//----------------------------------------------------------

void CAntiCheat::Enable()
{
	if (m_bEnabled)
		Disable();

	m_bEnabled = TRUE;

	char szTempPath[MAX_PATH+1];
	GetTempPath(MAX_PATH, szTempPath);
	GetTempFileName(szTempPath, "adb", 0, m_szRemoteACFileName);
	
	FILE* pfRemoteACFile = fopen(m_szRemoteACFileName, "wb");
	if (pfRemoteACFile)
	{
		if (pFileSystem)
		{
			DWORD dwRemoteACFile = pFileSystem->GetFileIndex(REMOTE_AC_FILENAME);
			if (dwRemoteACFile != FS_INVALID_FILE)
			{
				fwrite(pFileSystem->GetFileData(dwRemoteACFile), 1,
					pFileSystem->GetFileSize(dwRemoteACFile), pfRemoteACFile);
				fclose(pfRemoteACFile);
				m_hRemoteAC = LoadLibrary(m_szRemoteACFileName);
			} else {
				fclose(pfRemoteACFile);
			}
		} else {
			fclose(pfRemoteACFile);
		}
	}
}

//----------------------------------------------------------

void CAntiCheat::Disable()
{
	if (!m_bEnabled)
		return;

	m_bEnabled = FALSE;

	if (m_hRemoteAC)
		FreeLibrary(m_hRemoteAC);

	FILE* pfRemoteACFile = fopen(m_szRemoteACFileName, "rb");
	if (pfRemoteACFile)
	{
		fclose(pfRemoteACFile);
		DeleteFile(m_szRemoteACFileName);
	}
}

//----------------------------------------------------------
// EOF