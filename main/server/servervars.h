/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		servervars.h
	desc:
		Script variables of the server

*/

#ifndef SAMPSRV_SERVERVARS_H
#define SAMPSRV_SERVERVARS_H

#define MAX_SERVER_VARS		2000

//----------------------------------------------------

class CServerVars
{
public:

	SCRIPT_VAR	m_Vars[MAX_SERVER_VARS];
	BOOL		m_bSlotState[MAX_SERVER_VARS];
	int			m_iUpperIndex;

	CServerVars();
	~CServerVars();

	void UpdateUpperIndex();
	int Find(char *szName);
	int Add(char *szName);

	BOOL SetInt(char *szName, int iValue, BOOL bReadOnly);
	BOOL SetString(char *szName, char *szValue, BOOL bReadOnly);
	BOOL SetFloat(char *szName, float fValue, BOOL bReadOnly);
	int GetInt(char *szName);
	char* GetString(char *szName);
	float GetFloat(char *szName);
	BOOL Delete(char *szName);
	int GetType(char *szName);
	char* GetNameAtIndex(int iIndex);
	int GetUpperIndex() { return m_iUpperIndex; };
};

extern CServerVars ServerVars;

//----------------------------------------------------

#endif
