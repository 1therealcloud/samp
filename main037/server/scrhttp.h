/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		scrhttp.h
	desc:
		HTTP requests of the scripts

*/

#ifndef SAMPSRV_SCRHTTP_H
#define SAMPSRV_SCRHTTP_H

#include <string>
#include "httpclient.h"

//----------------------------------------------------

#define MAX_HTTP_REQUESTS			200

#define HTTP_REQUEST_STATE_NONE		0
#define HTTP_REQUEST_STATE_STARTED	1
#define HTTP_REQUEST_STATE_ACTIVE	2
#define HTTP_REQUEST_STATE_DONE		3

#pragma pack(1)
class CHttpRequest
{
public:
	CHttpClient *m_pHttpClient;
	int m_iState;
	int m_iIndex;
	int m_iType;
	std::string m_strUrl;
	std::string m_strData;
	bool m_bNoCallback;
	AMX *m_pAmx;
	char m_szCallback[40];
	DWORD m_dwStartTick;
	int m_iUnused;

	// 0x480aa0
	CHttpRequest(char *szBindIp)
	{
		m_pHttpClient = new CHttpClient(szBindIp);
		m_iState = HTTP_REQUEST_STATE_NONE;
		m_iIndex = 0;
		m_iType = 0;
		m_bNoCallback = true;
		memset(m_szCallback,0,sizeof(m_szCallback));
		m_dwStartTick = 0;
		m_iUnused = 0;
	};

	// 0x480b60
	~CHttpRequest()
	{
		SAFE_DELETE(m_pHttpClient);
	};
};

//----------------------------------------------------

class CHttpRequests
{
public:
	CHttpRequest *m_pRequests[MAX_HTTP_REQUESTS];

	CHttpRequests();
	void Process();
	BOOL New(int iIndex, int iType, char *szUrl, char *szData, char *szBindIp, bool bNoCallback, AMX *amx, char *szCallback);
};

//----------------------------------------------------

#endif
