/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		main.cpp
	desc:
		Entry point of the npc client.

*/

#include "main.h"

GAME_SETTINGS	tSettings;
CNetGame		*pNetGame=0;

//----------------------------------------------------

// 0x424330
int main(int argc, char** argv)
{
	logprintf("----- NPC Starting -----");

	char szCmdLine[1024];
	memset(szCmdLine,0,sizeof(szCmdLine));

	int i=1;
	if(argc > 1) {
		while(i != argc) {
			strcat(szCmdLine,argv[i]);
			strcat(szCmdLine," ");
			i++;
		}
	}

	InitSettings(szCmdLine);

	pNetGame = new CNetGame();
	pNetGame->Init(tSettings.szConnectHost,atoi(tSettings.szConnectPort),
				tSettings.szNickName,tSettings.szConnectPass,tSettings.szBotMode);

#ifdef _WIN32
	timeBeginPeriod(5);
#endif

	while(1) {
		pNetGame->Process();
#ifdef _WIN32
		Sleep(5);
#else
		usleep(5000);
#endif

		if( pNetGame->GetGameState() == GAMESTATE_CONNECTED &&
			!pNetGame->GetRakClient()->IsConnected() ) {
				break;
		}
	}

	delete pNetGame;

	logprintf("----- NPC: End -----");
	return 0;
}

//----------------------------------------------------

// 0x4240e0
void logprintf(char* format, ...)
{
	char buffer[2049];
	va_list ap;

	va_start(ap, format);
	vsprintf(buffer, format, ap);
	va_end(ap);

#ifdef _WIN32
	OutputDebugString(buffer);
#endif
}

//----------------------------------------------------

// 0x424120
void SetStringFromCommandLine(char *szCmdLine, char *szString)
{
	while(*szCmdLine == ' ') szCmdLine++;
	while(*szCmdLine &&
		  *szCmdLine != ' ' &&
		  *szCmdLine != '-' &&
		  *szCmdLine != '/') 
	{
		*szString = *szCmdLine;
		szString++; szCmdLine++;
	}
	*szString = '\0';
}

//----------------------------------------------------

// 0x424170
void InitSettings(PCHAR szCmdLine)
{
	logprintf(szCmdLine);

	memset(&tSettings,0,sizeof(GAME_SETTINGS));

	while(*szCmdLine) {

		if(*szCmdLine == '-' || *szCmdLine == '/') {
			szCmdLine++;
			switch(*szCmdLine) {
				case 'z':
					szCmdLine++;
					SetStringFromCommandLine(szCmdLine,tSettings.szConnectPass);
					break;
				case 'h':
					szCmdLine++;
					SetStringFromCommandLine(szCmdLine,tSettings.szConnectHost);
					break;
				case 'p':
					szCmdLine++;
					SetStringFromCommandLine(szCmdLine,tSettings.szConnectPort);
					break;
				case 'n':
					szCmdLine++;
					SetStringFromCommandLine(szCmdLine,tSettings.szNickName);
					break;
				case 'm':
					szCmdLine++;
					SetStringFromCommandLine(szCmdLine,tSettings.szBotMode);
					break;
			}
		}

		szCmdLine++;
	}
}

//----------------------------------------------------

#ifdef _WIN32

#pragma comment(lib, "winmm.lib")

// 0x424220
float GetElapsedTime()
{
	static BOOL bTimerInit = false;
	static BOOL bUsingOPF  = false;
	static LONGLONG nTicksPerSec = 0;

	if (!bTimerInit)
	{
		bTimerInit = true;
		LARGE_INTEGER qwTicksPerSec;
		bUsingOPF = QueryPerformanceFrequency(&qwTicksPerSec);
		if (bUsingOPF) nTicksPerSec = qwTicksPerSec.QuadPart;
	}

	if (bUsingOPF)
	{
		LARGE_INTEGER qwTime;
		QueryPerformanceCounter(&qwTime);
		static LONGLONG llLastTime = qwTime.QuadPart;
		double fElapsedTime = (double)(qwTime.QuadPart - llLastTime) / (double) nTicksPerSec;
		llLastTime = qwTime.QuadPart;
		return (float)fElapsedTime;
	} else {
		double fTime = timeGetTime() * 0.001;
		static double fLastTime = fTime;
		double fElapsedTime = (double)(fTime - fLastTime);
		fLastTime = fTime;
		return (float)fElapsedTime;
	}
}

#else

void SignalHandler()
{
}

//----------------------------------------------------

DWORD GetTickCount()
{
	tms tm;
	return times(&tm) * 10;
}

//----------------------------------------------------

char* strlwr(char* str)
{
	for (int i = 0; strlen(str) > i; i++)
	{
		if (str[i] > 0x40 && str[i] < 0x5B)
			str[i] = str[i] - 0x20;
	}
	return str;
}

//----------------------------------------------------

float fElapsedTime = 0.0f; // not used

// 0x424220
float GetElapsedTime()
{
	static timeval lasttv;
	timeval tv;
	float fRet;

	gettimeofday(&tv, NULL);

	if (!timerisset(&lasttv)) memcpy(&lasttv, &tv, sizeof(timeval));

	fRet = (float)((tv.tv_sec - lasttv.tv_sec) * 1000000) + (tv.tv_usec - lasttv.tv_usec);
	fRet /= 1000000.0f;

	memcpy(&lasttv,&tv,sizeof(timeval));

	return fRet;
}

#endif

//----------------------------------------------------
