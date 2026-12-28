/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		playervars.h
	desc:
		Script variables of the players

*/

#ifndef SAMPSRV_PLAYERVARS_H
#define SAMPSRV_PLAYERVARS_H

#define MAX_VARS			800
#define MAX_VAR_NAME		40

#define VAR_TYPE_NONE		0
#define VAR_TYPE_INT		1
#define VAR_TYPE_STRING		2
#define VAR_TYPE_FLOAT		3

#pragma pack(1)
typedef struct _SCRIPT_VAR
{
	char	szName[MAX_VAR_NAME+1];
	BOOL	bReadOnly;	// only the server can change it
	int		iType;
	int		iValue;
	float	fValue;
	char	*szValue;
} SCRIPT_VAR;

//----------------------------------------------------

class CPlayerVars
{
public:

	SCRIPT_VAR	m_Vars[MAX_VARS];
	BOOL		m_bSlotState[MAX_VARS];
	int			m_iUpperIndex;

	CPlayerVars();
	~CPlayerVars();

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

//----------------------------------------------------

#endif
