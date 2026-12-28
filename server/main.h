/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

	file:
		main.h
	desc:
		Main header file for the whole project.
		Should be included by all *.cpp files.

*/

#ifndef SAMPSRV_MAIN_H
#define SAMPSRV_MAIN_H

#pragma warning(disable:4786)
#pragma warning(disable:4996)
#pragma warning(disable:4244)

// -------
// DEFINES
// -------

#define MAX_PLAYER_NAME			24
#ifdef SCRIPTING_ONLY
#define MAX_PLAYERS				8		// Only 8 players for scripting builds
#else
#define MAX_PLAYERS				1000
#endif
#define MAX_VEHICLES			2000
#define MAX_FILTER_SCRIPTS		16
#define MAX_OBJECTS				2000
#define MAX_MENUS				128
#define MAX_TEXT_DRAWS			2048
#define MAX_PLAYER_TEXT_DRAWS	256
#define MAX_GANG_ZONES			1024
#define MAX_3DTEXT_GLOBAL		1024
#define MAX_3DTEXT_PLAYER		1024
#define MAX_PICKUPS				4096
#define MAX_ACTORS				1000
#define MAX_CMD_INPUT			128		// This limitation is also found on the client. it applies to chat and commands.

#define DEFAULT_MAX_PLAYERS		50
#define DEFAULT_LISTEN_PORT		8192

#define EVENT_TYPE_PAINTJOB			1
#define EVENT_TYPE_CARCOMPONENT		2
#define EVENT_TYPE_CARCOLOR			3
#define EVENT_TYPE_MODSHOP			4

#define PI 3.14159265
#define DEGREES_PER_RADIAN (180.0f / 3.1415927f)

#define ARRAY_SIZE(a)	( sizeof((a)) / sizeof(*(a)) )
#define SAFE_DELETE(p)	{ if (p) { delete (p); (p) = NULL; } }
#define SAFE_RELEASE(p)	{ if (p) { (p)->Release(); (p) = NULL; } }

// ------------
// VERSION INFO
// ------------

#define SAMP_VERSION "0.3.DL-R1"
#define NETGAME_VERSION 4062

// ------------
// OS SPECIFICS
// ------------

#ifdef WIN32
	#define WIN32_LEAN_AND_MEAN
	#define SLEEP(x) { Sleep(x); }

	#include <windows.h>
	#include <tchar.h>
	#include <mmsystem.h>
	#include <malloc.h>
	#include <shellapi.h>
	#include <time.h>
#else
	#define SLEEP(x) { usleep(x * 1000); }
	#define MAX_PATH 260

	#include <dlfcn.h>
	#include <unistd.h>
	#include <sys/time.h>
	#include <sys/times.h>
	#include <signal.h>
	#include <sys/types.h>
	#include <sys/sysinfo.h>
	#include <dirent.h>

	typedef int SOCKET;

	#ifndef stricmp
		#define stricmp strcasecmp
	#endif
#endif


// --------
// INCLUDES
// --------

// Regular crap
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>

// Std
#include <map>
#include <string>
#include <vector>

// Raknet
#include "../raknet/RakServer.h"
#include "../raknet/RakNetworkFactory.h"
#include "../raknet/BitStream.h"
#include "../raknet/StringCompressor.h"
#include "../raknet/PacketEnumerations.h"
#include "../saco/net/samprpc.h"

// amx
#include "amx/amx.h"

// SA:MP

typedef unsigned short PLAYERID;
typedef unsigned short VEHICLEID;

#include "system.h"
#include "console.h"
#include "scrtimers.h"
#include "gamemodes.h"
#include "filterscripts.h"
#include "netrpc.h"
#include "textdrawpool.h"
#include "labelpool.h"
#include "playerlabels.h"
#include "playertextdraws.h"
#include "playervars.h"
#include "servervars.h"
#include "filetransfer.h"
#include "player.h"
#include "mathutil.h"
#include "playerpool.h"
#include "vehicle.h"
#include "vehiclepool.h"
#include "pickuppool.h"
#include "actor.h"
#include "actorpool.h"
#include "object.h"
#include "objectpool.h"
#include "menu.h"
#include "menupool.h"
#include "gangzonepool.h"
#include "artwork.h"
#include "scrhttp.h"
#include "netgame.h"
#include "plugins.h"

// ---------
// EXTERNALS
// ---------

extern CConsole* pConsole;
extern CNetGame* pNetGame;
extern CPlugins* pPlugins;

extern PLAYERID RconUser;
extern BOOL bRconSocketReply;

// -------------------
// FUNCTION PROTOTYPES
// -------------------

void logprintf(char* format, ...);
void flogprintf(char* format, ...);
void LoadLogFile();
float GetElapsedTime();

#ifdef LINUX
void SignalHandler(int sig);
long GetTickCount();
char* strlwr(char* str);
#endif

#endif // SAMPSRV_MAIN_H
