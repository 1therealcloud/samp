//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: cmdwindow.h,v 1.9 2006/05/08 13:28:46 kyeman Exp $
//
//----------------------------------------------------------

//#pragma twice <- that's a joke btw.

#pragma once

#define MAX_CMD_INPUT   64
#define MAX_CMDS		128
#define MAX_CMD_STRLEN  32
#define CMD_CHARACTER   '/'

typedef void (__cdecl *CMDPROC)(PCHAR);

//----------------------------------------------------

class CCmdWindow
{
private:

	CHAR		m_szInputBuffer[MAX_CMD_INPUT+1];
	BOOL		m_bEnabled;
	float		m_fDrawStartX;
	float		m_fDrawStartY;
	float		m_fDrawPadding;
	DWORD		m_dwDrawColor;
	DWORD		m_dwBackgroundColor;

public:
	ID3DXFont	*m_pD3DFont;

private:
	IDirect3DDevice9 *m_pD3DDevice;
	DWORD		m_dwLastInputTick;

public:
	BOOL		m_bProcessInput; // input is waiting to be processed by Draw()

private:
	// Command procedure stuff.
	CMDPROC		m_pDefaultCmd;	 // used when no command specifier was
								 // used (ie. a normal chat message)
	CMDPROC		m_pCmds[MAX_CMDS];
	CHAR        m_szCmdNames[MAX_CMDS][MAX_CMD_STRLEN+1];
	int			m_iCmdCount;

public:

	void Draw();

	void Enable();
	void Disable();

	BOOL isEnabled() { return m_bEnabled; };

	void AddChar(unsigned char Char);
	void BackSpace();
	void ProcessInput();

	CMDPROC GetCmdHandler(PCHAR szCmdName);
	void AddDefaultCmdProc(CMDPROC cmdDefault);
	void AddCmdProc(PCHAR szCmdName, CMDPROC cmdHandler);

	void SendToServer(char* szServerCommand);

	void RenderText(CHAR *sz,RECT rect,DWORD dwColor);

	CCmdWindow(IDirect3DDevice9 *pD3DDevice);
	~CCmdWindow();
};

//----------------------------------------------------
// EOF