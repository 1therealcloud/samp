/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		playervars.cpp
	desc:
		Script variables, used for the players and the server

*/

#include "main.h"
#include "runutil.h"

#ifdef _WIN32
#include "linkpad.h"
PAD3(playervars,0)
#endif

//----------------------------------------------------

BYTE GetVarNameChecksum(char *szName)
{
	BYTE byteSum = 0;
	while (*szName)
	{
		byteSum += *szName & 0xF;
		szName++;
	}
	return byteSum;
}

//----------------------------------------------------

// 0x487d40

CPlayerVars::CPlayerVars()
{
	for (int i = 0; i < MAX_VARS; i++)
	{
		memset(&m_Vars[i], 0, sizeof(SCRIPT_VAR));
		m_bSlotState[i] = FALSE;
	}
	m_iUpperIndex = 0;
}

//----------------------------------------------------

// 0x487d80

CPlayerVars::~CPlayerVars()
{
	for (int i = 0; i < MAX_VARS; i++)
	{
		if (m_bSlotState[i] && m_Vars[i].szValue) free(m_Vars[i].szValue);
		m_bSlotState[i] = FALSE;
	}
}

//----------------------------------------------------

// 0x487dc0

void CPlayerVars::UpdateUpperIndex()
{
	int iLast = -1;
	for (int i = 0; i < MAX_VARS; i++)
	{
		if (m_bSlotState[i]) iLast = i;
	}
	m_iUpperIndex = iLast + 1;
}

//----------------------------------------------------

// 0x487e20

int CPlayerVars::Find(char *szName)
{
	Util_strupr(szName);

	for (int i = 0; i < m_iUpperIndex; i++)
	{
		if (m_bSlotState[i] && szName[0] == m_Vars[i].szName[0] && !strcmp(szName, m_Vars[i].szName)) return i;
	}
	return -1;
}

//----------------------------------------------------

// 0x487ec0

int CPlayerVars::Add(char *szName)
{
	int iIndex = 0;
	for (int i = 0; i < MAX_VARS; i++)
	{
		if (!m_bSlotState[i]) break;
		iIndex++;
	}
	if (iIndex == MAX_VARS) return -1;
	if (strlen(szName) > MAX_VAR_NAME) return -1;

	Util_strupr(szName);
	strcpy(m_Vars[iIndex].szName, szName);
	m_Vars[iIndex].bReadOnly = FALSE;
	m_Vars[iIndex].iType = VAR_TYPE_NONE;
	m_bSlotState[iIndex] = TRUE;
	UpdateUpperIndex();
	return iIndex;
}

//----------------------------------------------------

// 0x487f90

BOOL CPlayerVars::SetInt(char *szName, int iValue, BOOL bReadOnly)
{
	int iIndex = Find(szName);
	if (iIndex < 0)
	{
		iIndex = Add(szName);
		if (iIndex < 0) return FALSE;
	}

	if (!bReadOnly && m_Vars[iIndex].bReadOnly) return FALSE;
	if (bReadOnly) m_Vars[iIndex].bReadOnly = TRUE;

	m_Vars[iIndex].iType = VAR_TYPE_INT;
	m_Vars[iIndex].iValue = iValue;
	return TRUE;
}

//----------------------------------------------------

// 0x487ff0

BOOL CPlayerVars::SetString(char *szName, char *szValue, BOOL bReadOnly)
{
	int iIndex = Find(szName);
	if (iIndex < 0)
	{
		iIndex = Add(szName);
		if (iIndex < 0) return FALSE;
	}

	if (!bReadOnly && m_Vars[iIndex].bReadOnly) return FALSE;
	if (bReadOnly) m_Vars[iIndex].bReadOnly = TRUE;

	m_Vars[iIndex].iType = VAR_TYPE_STRING;
	if (m_Vars[iIndex].szValue) free(m_Vars[iIndex].szValue);
	m_Vars[iIndex].szValue = (char*)calloc(1, strlen(szValue) + 1);
	strcpy(m_Vars[iIndex].szValue, szValue);
	return TRUE;
}

//----------------------------------------------------

// 0x488090

BOOL CPlayerVars::SetFloat(char *szName, float fValue, BOOL bReadOnly)
{
	int iIndex = Find(szName);
	if (iIndex < 0)
	{
		iIndex = Add(szName);
		if (iIndex < 0) return FALSE;
	}

	if (!bReadOnly && m_Vars[iIndex].bReadOnly) return FALSE;
	if (bReadOnly) m_Vars[iIndex].bReadOnly = TRUE;

	m_Vars[iIndex].iType = VAR_TYPE_FLOAT;
	m_Vars[iIndex].fValue = fValue;
	return TRUE;
}

//----------------------------------------------------

// 0x4880f0

int CPlayerVars::GetInt(char *szName)
{
	int iIndex = Find(szName);
	if (iIndex < 0) return 0;
	if (m_Vars[iIndex].iType != VAR_TYPE_INT) return 0;
	return m_Vars[iIndex].iValue;
}

//----------------------------------------------------

// 0x488120

char* CPlayerVars::GetString(char *szName)
{
	int iIndex = Find(szName);
	if (iIndex < 0) return NULL;
	if (m_Vars[iIndex].iType != VAR_TYPE_STRING) return NULL;
	return m_Vars[iIndex].szValue;
}

//----------------------------------------------------

// 0x488150

float CPlayerVars::GetFloat(char *szName)
{
	int iIndex = Find(szName);
	if (iIndex < 0) return 0.0f;
	if (m_Vars[iIndex].iType != VAR_TYPE_FLOAT) return 0.0f;
	return m_Vars[iIndex].fValue;
}

//----------------------------------------------------

// 0x488180

BOOL CPlayerVars::Delete(char *szName)
{
	int iIndex = Find(szName);
	if (iIndex < 0) return FALSE;

	if (m_Vars[iIndex].szValue) free(m_Vars[iIndex].szValue);
	memset(&m_Vars[iIndex], 0, sizeof(SCRIPT_VAR));
	m_bSlotState[iIndex] = FALSE;
	UpdateUpperIndex();
	return TRUE;
}

//----------------------------------------------------

// 0x4881e0

int CPlayerVars::GetType(char *szName)
{
	int iIndex = Find(szName);
	if (iIndex < 0) return VAR_TYPE_NONE;
	return m_Vars[iIndex].iType;
}

//----------------------------------------------------

// 0x488210

char* CPlayerVars::GetNameAtIndex(int iIndex)
{
	if (iIndex < 0 || iIndex >= MAX_VARS) return NULL;
	if (!m_bSlotState[iIndex]) return NULL;
	return m_Vars[iIndex].szName;
}

