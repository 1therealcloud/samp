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

	CHttpRequest(char *szBindIp);
	~CHttpRequest();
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
