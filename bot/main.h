/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		main.h
	desc:
		Main header for the npc client.

*/

#ifndef SAMPBOT_MAIN_H
#define SAMPBOT_MAIN_H

#include "../server/system.h"

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <malloc.h>
#else
#include <alloca.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/times.h>
#define MAX_PATH				260
#endif
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <map>

#define NETGAME_VERSION			4057

#define MAX_SETTINGS_STRING		256
#define MAX_PLAYER_NAME			24
#define MAX_PLAYERS				1000
#define MAX_VEHICLES			2000

#define INVALID_PLAYER_ID		0xFFFF
#define INVALID_VEHICLE_ID		0xFFFF

typedef unsigned short PLAYERID;
typedef unsigned short VEHICLEID;

#define SAFE_DELETE(p)	{ if (p) { delete (p); (p) = NULL; } }

#pragma pack(1)
typedef struct _GAME_SETTINGS {
	CHAR szConnectPass[MAX_SETTINGS_STRING+1];
	CHAR szConnectHost[MAX_SETTINGS_STRING+1];
	CHAR szConnectPort[MAX_SETTINGS_STRING+1];
	CHAR szNickName[MAX_SETTINGS_STRING+1];
	CHAR szBotMode[MAX_SETTINGS_STRING+1];
} GAME_SETTINGS;

extern GAME_SETTINGS tSettings;

// ------------
// AMX includes
// ------------

#include "../server/amx/amx.h"

// ---------------
// RakNet includes
// ---------------

#include "../raknet/PacketEnumerations.h"
#include "../raknet/RakNetworkFactory.h"
#include "../raknet/RakClientInterface.h"
#include "../raknet/NetworkTypes.h"
#include "../raknet/BitStream.h"
#include "../raknet/RakNetStatistics.h"
#include "../raknet/DatagramEncryption.h"
#include "../saco/net/samprpc.h"

// ------------
// bot includes
// ------------

#include "common.h"
#include "mathutil.h"
#include "scrtimers.h"
#include "botmode.h"
#include "recording.h"
#include "net/netrpc.h"
#include "net/scriptrpc.h"
#include "net/playerpool.h"
#include "net/vehiclepool.h"
#include "net/netgame.h"

void logprintf(char* format, ...);
float GetElapsedTime();
void SetStringFromCommandLine(char *szCmdLine, char *szString);
void InitSettings(PCHAR szCmdLine);

#ifndef _WIN32
DWORD GetTickCount();
char* strlwr(char* str);
#endif

extern CNetGame *pNetGame;

#endif
