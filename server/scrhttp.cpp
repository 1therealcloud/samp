/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		scrhttp.cpp
	desc:
		HTTP requests of the scripts

*/

#include "main.h"
#include "scrhttp.h"

#ifndef _WIN32
#include <pthread.h>
#endif

extern CNetGame *pNetGame;

//----------------------------------------------------
// 0x481380

// 0x481380
CHttpRequests::CHttpRequests()
{
	memset(m_pRequests,0,sizeof(m_pRequests));
}

//----------------------------------------------------
// 0x4813a0

#ifdef _WIN32
DWORD WINAPI HttpRequestThread(LPVOID lpParam)
#else
void *HttpRequestThread(void *lpParam)
#endif
{
	CHttpRequest *pRequest = (CHttpRequest *)lpParam;

	if(pRequest && pRequest->m_pHttpClient)
	{
		if(pNetGame) pRequest->m_dwStartTick = pNetGame->GetTime();

		pRequest->m_iState = HTTP_REQUEST_STATE_ACTIVE;
		pRequest->m_pHttpClient->ProcessURL(pRequest->m_iType,(char *)pRequest->m_strUrl.c_str(),
			(char *)pRequest->m_strData.c_str(),"sa-mp.com");
		pRequest->m_iState = HTTP_REQUEST_STATE_DONE;
		pRequest->m_iUnused = 0;
	}
	return 0;
}

//----------------------------------------------------
// 0x481410

// 0x481410
BOOL StartHttpRequestThread(CHttpRequest *pRequest)
{
#ifdef _WIN32
	DWORD dwThreadId = 0;
	HANDLE hThread = CreateThread(NULL,0,HttpRequestThread,pRequest,0,&dwThreadId);
	if(hThread == 0 || hThread == INVALID_HANDLE_VALUE) return FALSE;
	CloseHandle(hThread);
#else
	pthread_t hThread;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr,PTHREAD_CREATE_DETACHED);
	if(pthread_create(&hThread,&attr,&HttpRequestThread,pRequest)) return FALSE;
#endif
	return TRUE;
}

//----------------------------------------------------
// 0x481450

// 0x481450
CHttpRequest::CHttpRequest(char *szBindIp)
{
	m_pHttpClient = new CHttpClient(szBindIp);
	m_iState = HTTP_REQUEST_STATE_NONE;
	m_iIndex = 0;
	m_iType = 0;
	m_bNoCallback = true;
	memset(m_szCallback,0,sizeof(m_szCallback));
	m_dwStartTick = 0;
	m_iUnused = 0;
}

//----------------------------------------------------
// 0x481510

// 0x481510
CHttpRequest::~CHttpRequest()
{
	SAFE_DELETE(m_pHttpClient);
}

//----------------------------------------------------
// 0x4815a0

// 0x4815a0
void CHttpRequests::Process()
{
	int i = 0;
	while(i < MAX_HTTP_REQUESTS)
	{
		if(m_pRequests[i] && m_pRequests[i]->m_iState == HTTP_REQUEST_STATE_DONE)
		{
			if(!m_pRequests[i]->m_bNoCallback && m_pRequests[i]->m_pAmx)
			{
				int idx;
				cell ret = 0;
				cell amx_addr, *phys_addr;
				char szEmpty[1] = {0};

				if(!amx_FindPublic(m_pRequests[i]->m_pAmx,m_pRequests[i]->m_szCallback,&idx))
				{
					if(m_pRequests[i]->m_pHttpClient->GetErrorCode()) {
						amx_PushString(m_pRequests[i]->m_pAmx,&amx_addr,&phys_addr,szEmpty,0,0);
						amx_Push(m_pRequests[i]->m_pAmx,m_pRequests[i]->m_pHttpClient->GetErrorCode());
					} else {
						amx_PushString(m_pRequests[i]->m_pAmx,&amx_addr,&phys_addr,m_pRequests[i]->m_pHttpClient->GetDocument(),0,0);
						amx_Push(m_pRequests[i]->m_pAmx,m_pRequests[i]->m_pHttpClient->GetResponseCode());
					}
					amx_Push(m_pRequests[i]->m_pAmx,m_pRequests[i]->m_iIndex);
					amx_Exec(m_pRequests[i]->m_pAmx,&ret,idx);
					amx_Release(m_pRequests[i]->m_pAmx,amx_addr);
				}
			}
			delete m_pRequests[i];
			m_pRequests[i] = NULL;
		}
		i++;
	}
}

//----------------------------------------------------
// 0x4816d0

// 0x4816d0
BOOL CHttpRequests::New(int iIndex, int iType, char *szUrl, char *szData, char *szBindIp, bool bNoCallback, AMX *amx, char *szCallback)
{
	int i;
	for(i = 0; i < MAX_HTTP_REQUESTS; i++)
	{
		if(!m_pRequests[i]) break;
	}
	if(i == MAX_HTTP_REQUESTS) return FALSE;

	m_pRequests[i] = new CHttpRequest(szBindIp);
	m_pRequests[i]->m_iState = HTTP_REQUEST_STATE_STARTED;
	m_pRequests[i]->m_iIndex = iIndex;
	m_pRequests[i]->m_iType = iType;

	if(!szUrl || !strlen(szUrl)) return FALSE;

	m_pRequests[i]->m_strUrl = szUrl;
	if(szData) m_pRequests[i]->m_strData = szData;
	m_pRequests[i]->m_bNoCallback = bNoCallback;
	m_pRequests[i]->m_pAmx = amx;

	if(szCallback) strcpy(m_pRequests[i]->m_szCallback,szCallback);
	else m_pRequests[i]->m_szCallback[0] = 0;

	StartHttpRequestThread(m_pRequests[i]);
	return TRUE;
}

//----------------------------------------------------
