/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		servervars.cpp
	desc:
		Script variables, used for the players and the server

*/

#include "main.h"
#include "runutil.h"
//----------------------------------------------------


// 0x49ec60
CServerVars::CServerVars()
{
	int i = 0;
	while (i != MAX_SERVER_VARS)
	{
		memset(&m_Vars[i], 0, sizeof(SCRIPT_VAR));
		m_bSlotState[i] = FALSE;
		i++;
	}
	m_iUpperIndex = 0;
}

//----------------------------------------------------


// 0x49eca0
CServerVars::~CServerVars()
{
	int i = 0;
	while (i != MAX_SERVER_VARS)
	{
		if (m_bSlotState[i] && m_Vars[i].szValue) free(m_Vars[i].szValue);
		m_bSlotState[i] = FALSE;
		i++;
	}
}

//----------------------------------------------------


// 0x49ece0
void CServerVars::UpdateUpperIndex()
{
	int iLast = -1;
	for (int i = 0; i < MAX_SERVER_VARS; i++)
	{
		if (m_bSlotState[i]) iLast = i;
	}
	m_iUpperIndex = iLast + 1;
}

//----------------------------------------------------


// 0x49ed40
int CServerVars::Find(char *szName)
{
	Util_strupr(szName);

	for (int i = 0; i < m_iUpperIndex; i++)
	{
		if (m_bSlotState[i] && szName[0] == m_Vars[i].szName[0] && !strcmp(szName, m_Vars[i].szName)) return i;
	}
	return -1;
}

//----------------------------------------------------


// 0x49ede0
int CServerVars::Add(char *szName)
{
	int iIndex = 0;
	for (int i = 0; i < MAX_SERVER_VARS; i++)
	{
		if (!m_bSlotState[i]) break;
		iIndex++;
	}
	if (iIndex == MAX_SERVER_VARS) return -1;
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


// 0x49eeb0
BOOL CServerVars::SetInt(char *szName, int iValue, BOOL bReadOnly)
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


// 0x49ef10
BOOL CServerVars::SetString(char *szName, char *szValue, BOOL bReadOnly)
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


// 0x49efb0
BOOL CServerVars::SetFloat(char *szName, float fValue, BOOL bReadOnly)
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


// 0x49f010
int CServerVars::GetInt(char *szName)
{
	int iIndex = Find(szName);
	if (iIndex < 0) return 0;
	if (m_Vars[iIndex].iType != VAR_TYPE_INT) return 0;
	return m_Vars[iIndex].iValue;
}

//----------------------------------------------------


// 0x49f040
char* CServerVars::GetString(char *szName)
{
	int iIndex = Find(szName);
	if (iIndex < 0) return NULL;
	if (m_Vars[iIndex].iType != VAR_TYPE_STRING) return NULL;
	return m_Vars[iIndex].szValue;
}

//----------------------------------------------------


// 0x49f070
float CServerVars::GetFloat(char *szName)
{
	int iIndex = Find(szName);
	if (iIndex < 0) return 0.0f;
	if (m_Vars[iIndex].iType != VAR_TYPE_FLOAT) return 0.0f;
	return m_Vars[iIndex].fValue;
}

//----------------------------------------------------


// 0x49f0a0
BOOL CServerVars::Delete(char *szName)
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


int CServerVars::GetType(char *szName)
{
	int iIndex = Find(szName);
	if (iIndex < 0) return VAR_TYPE_NONE;
	return m_Vars[iIndex].iType;
}

//----------------------------------------------------


char* CServerVars::GetNameAtIndex(int iIndex)
{
	if (iIndex < 0 || iIndex >= MAX_SERVER_VARS) return NULL;
	if (!m_bSlotState[iIndex]) return NULL;
	return m_Vars[iIndex].szName;
}

