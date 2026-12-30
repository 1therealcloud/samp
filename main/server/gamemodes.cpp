/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

	file:
		gamemodes.cpp
	desc:
		GameMode Event Executive.

    Version: $Id: gamemodes.cpp,v 1.27 2006/04/19 11:57:59 spookie Exp $

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD6(gamemodes,0)
#endif

#define CHECK_INIT() { if (!m_bInitialised) return 0; };

extern "C" int amx_CoreInit(AMX* amx);
extern "C" int amx_CoreCleanup(AMX* amx);
extern "C" int amx_FloatInit(AMX* amx);
extern "C" int amx_FloatCleanup(AMX* amx);
extern "C" int amx_StringInit(AMX* amx);
extern "C" int amx_StringCleanup(AMX* amx);
extern "C" int amx_FileInit(AMX* amx);
extern "C" int amx_FileCleanup(AMX* amx);
extern "C" int amx_TimeInit(AMX* amx);
extern "C" int amx_TimeCleanup(AMX* amx);
extern "C" int amx_DGramInit(AMX* amx);
extern "C" int amx_DGramCleanup(AMX* amx);
extern "C" int amx_sampDbInit(AMX *amx);
extern "C" int amx_sampDbCleanup(AMX *amx);

int AMXAPI aux_LoadProgram(AMX* amx, char* filename);
int AMXAPI aux_FreeProgram(AMX *amx);
char * AMXAPI aux_StrError(int errnum);
void AMXPrintError(CGameMode* pGameMode, AMX *amx, int error);
int amx_CustomInit(AMX *amx);

char szGameModeFileName[256];

extern CNetGame* pNetGame;
 
//----------------------------------------------------------------------------------

// 0x46da80
CGameMode::CGameMode()
{
	m_bInitialised = false;
	m_bSleeping = false;
	//m_pScriptTimers = new CScriptTimers;
}

//----------------------------------------------------------------------------------

// 0x46f900
CGameMode::~CGameMode()
{
	Unload();
	//SAFE_DELETE(m_pScriptTimers);
	/*if (m_pScriptTimers)
	{
		m_pScriptTimers->EndGMTimers();
		//m_pScriptTimers = null;
	}*/
}

//----------------------------------------------------------------------------------

// 0x46f910
bool CGameMode::Load(char* pFileName)
{
	if (m_bInitialised)
		Unload();

	FILE* f = fopen(pFileName, "rb");
	if (!f) return false;
	fclose(f);

	memset((void*)&m_amx, 0, sizeof(AMX));
	m_fSleepTime = 0.0f;
	strcpy(szGameModeFileName, pFileName);

	int err = aux_LoadProgram(&m_amx, szGameModeFileName);
	if (err != AMX_ERR_NONE)
	{
		AMXPrintError(this, &m_amx, err);
		logprintf("Failed to load '%s' script.", szGameModeFileName);
		return false;
	}

	amx_CoreInit(&m_amx);
	amx_FloatInit(&m_amx);
	amx_StringInit(&m_amx);
	amx_FileInit(&m_amx);
	amx_TimeInit(&m_amx);
	//amx_DGramInit(&m_amx);
	amx_CustomInit(&m_amx);
	amx_sampDbInit(&m_amx);

	pPlugins->DoAmxLoad(&m_amx);

	m_bInitialised = true;

	// Execute OnGameModeInit callback, if it exists!
	int tmp;
	if (!amx_FindPublic(&m_amx, "OnGameModeInit", &tmp))
		amx_Exec(&m_amx, (cell*)&tmp, tmp);
	pNetGame->GetFilterScripts()->OnGameModeInit();
	// ----------------------------------------------

	cell ret = 0;
	err = amx_Exec(&m_amx, &ret, AMX_EXEC_MAIN);
	if (err == AMX_ERR_SLEEP)
	{
		m_bSleeping = true;
		m_fSleepTime = ((float)ret / 1000.0f);
	}
	else if (err != AMX_ERR_NONE)
	{
		m_bSleeping = false;
		AMXPrintError(this, &m_amx, err);
	}

	return true;
}

//----------------------------------------------------------------------------------

// 0x46da90
void CGameMode::Unload()
{
	// Execute OnGameModeExit callback, if it exists!
	int tmp;
	if (!amx_FindPublic(&m_amx, "OnGameModeExit", &tmp))
		amx_Exec(&m_amx, (cell*)&tmp, tmp);
	// ----------------------------------------------

	// Call in filterscripts
	pNetGame->GetFilterScripts()->OnGameModeExit();
	if (pNetGame->GetTimers()) pNetGame->GetTimers()->DeleteForMode(&m_amx);

	if (m_bInitialised)
	{
		aux_FreeProgram(&m_amx);
		pPlugins->DoAmxUnload(&m_amx);
		amx_sampDbCleanup(&m_amx);
		//amx_DGramCleanup(&m_amx);
		amx_TimeCleanup(&m_amx);
		amx_FileCleanup(&m_amx);
		amx_StringCleanup(&m_amx);
		amx_FloatCleanup(&m_amx);
		amx_CoreCleanup(&m_amx);
	}
	m_bInitialised = false;
	m_bSleeping = false;
}

//----------------------------------------------------------------------------------

// 0x46db30
void CGameMode::Frame(float fElapsedTime)
{
	if (!m_bInitialised)
		return;

	//if (m_pScriptTimers)
		//m_pScriptTimers->Process((DWORD)(fElapsedTime * 1000.0f));

	if (!m_bSleeping)
		return;

	if (m_fSleepTime > 0.0f)
	{
		m_fSleepTime -= fElapsedTime;
	}
	else
	{
		cell ret;
		int err = amx_Exec(&m_amx, &ret, AMX_EXEC_CONT);
		if (err == AMX_ERR_SLEEP)
		{
			m_bSleeping = true;
			m_fSleepTime = ((float)ret / 1000.0f);
		}
		else
		{
			m_bSleeping = false;
			AMXPrintError(this, &m_amx, err);
		}
	}
}

//----------------------------------------------------------------------------------

// 0x46dba0
int CGameMode::CallPublic(char* szFuncName)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, szFuncName, &idx))
		amx_Exec(&m_amx, &ret, idx);
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerConnect(playerid);
// 0x46dbf0
int CGameMode::OnPlayerConnect(cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerConnect", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerDisconnect(playerid, reason);
// 0x46dc50
int CGameMode::OnPlayerDisconnect(cell playerid, cell reason)
{
	//CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerDisconnect", &idx))
	{
		amx_Push(&m_amx, reason);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerSpawn(playerid);
// 0x46dcb0
int CGameMode::OnPlayerSpawn(cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerSpawn", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerDeath(playerid, killerid, reason);
// 0x46dd10
int CGameMode::OnPlayerDeath(cell playerid, cell killerid, cell reason)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerDeath", &idx))
	{
		amx_Push(&m_amx, reason);
		amx_Push(&m_amx, killerid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnVehicleSpawn(vehicleid);
// 0x46dd90
int CGameMode::OnVehicleSpawn(cell vehicleid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnVehicleSpawn", &idx))
	{
		amx_Push(&m_amx, vehicleid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnVehicleDeath(vehicleid, killerid);
// 0x46ddf0
int CGameMode::OnVehicleDeath(cell vehicleid, cell killerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnVehicleDeath", &idx))
	{
		amx_Push(&m_amx, killerid);
		amx_Push(&m_amx, vehicleid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerText(playerid, text[]);
// 0x46de60
int CGameMode::OnPlayerText(cell playerid, unsigned char * szText)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;	// DEFAULT TO 1!
	int orig_strlen = strlen((char*)szText) + 1;

	if (!amx_FindPublic(&m_amx, "OnPlayerText", &idx))
	{
		cell amx_addr, *phys_addr;
		amx_PushString(&m_amx, &amx_addr, &phys_addr, (char*)szText, 0, 0);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
		amx_GetString((char*)szText, phys_addr, 0, orig_strlen);
		amx_Release(&m_amx, amx_addr);
	}

	if (ret && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid)) {
		pNetGame->GetPlayerPool()->GetAt((PLAYERID)playerid)->Say(szText, strlen((char*)szText));
	}

	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerCommandText(playerid, cmdtext[]);
// 0x46df60
int CGameMode::OnPlayerCommandText(cell playerid, unsigned char * szCommandText)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;
	int orig_strlen = strlen((char*)szCommandText);

	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return (int)ret;

	if (!amx_FindPublic(&m_amx, "OnPlayerCommandText", &idx))
	{
		cell amx_addr, *phys_addr;
		amx_PushString(&m_amx, &amx_addr, &phys_addr, (char*)szCommandText, 0, 0);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
		amx_Release(&m_amx, amx_addr);
	}

	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerInfoChange(playerid);
int CGameMode::OnPlayerInfoChange(cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerInfoChange", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerRequestClass(playerid, classid);
// 0x46e010
int CGameMode::OnPlayerRequestClass(cell playerid, cell classid)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;	// DEFAULT TO 1!
	
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return (int)ret;

	if (!amx_FindPublic(&m_amx, "OnPlayerRequestClass", &idx))
	{
		amx_Push(&m_amx, classid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerRequestSpawn(playerid);
// 0x46e0a0
int CGameMode::OnPlayerRequestSpawn(cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;	// DEFAULT TO 1!

	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return (int)ret;

	if (!amx_FindPublic(&m_amx, "OnPlayerRequestSpawn", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerEnterVehicle(playerid, vehicleid, ispassenger);
// 0x46e120
int CGameMode::OnPlayerEnterVehicle(cell playerid, cell vehicleid, cell ispassenger)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return (int)ret;

	if (!amx_FindPublic(&m_amx, "OnPlayerEnterVehicle", &idx))
	{
		amx_Push(&m_amx, ispassenger);
		amx_Push(&m_amx, vehicleid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerExitVehicle(playerid, vehicleid);
// 0x46e1c0
int CGameMode::OnPlayerExitVehicle(cell playerid, cell vehicleid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;
	
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return (int)ret;

	if (!amx_FindPublic(&m_amx, "OnPlayerExitVehicle", &idx))
	{
		amx_Push(&m_amx, vehicleid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerStateChange(playerid, newstate, oldstate);
// 0x46e250
int CGameMode::OnPlayerStateChange(cell playerid, cell newstate, cell oldstate)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;
	
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return (int)ret;

	if (!amx_FindPublic(&m_amx, "OnPlayerStateChange", &idx))
	{
		amx_Push(&m_amx, oldstate);
		amx_Push(&m_amx, newstate);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------
// forward OnPlayerInteriorChange(playerid, newinteriorid, oldinteriorid);

// 0x46e2f0
int CGameMode::OnPlayerInteriorChange(cell playerid, cell newid, cell oldid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;
	
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return (int)ret;

	if (!amx_FindPublic(&m_amx, "OnPlayerInteriorChange", &idx))
	{
		amx_Push(&m_amx, oldid);
		amx_Push(&m_amx, newid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerEnterCheckpoint(playerid);
// 0x46e390
int CGameMode::OnPlayerEnterCheckpoint(cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;
	
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return (int)ret;

	if (!amx_FindPublic(&m_amx, "OnPlayerEnterCheckpoint", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerLeaveCheckpoint(playerid);
// 0x46e410
int CGameMode::OnPlayerLeaveCheckpoint(cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerLeaveCheckpoint", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerEnterRaceCheckpoint(playerid);
// 0x46e470
int CGameMode::OnPlayerEnterRaceCheckpoint(cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerEnterRaceCheckpoint", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerLeaveRaceCheckpoint(playerid);
// 0x46e4d0
int CGameMode::OnPlayerLeaveRaceCheckpoint(cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerLeaveRaceCheckpoint", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerKeyStateChange(playerid,newkeys,oldkeys);
// 0x46e530
int CGameMode::OnPlayerKeyStateChange(cell playerid, cell newkeys, cell oldkeys)
{
	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerKeyStateChange", &idx))
	{
		amx_Push(&m_amx, oldkeys);
		amx_Push(&m_amx, newkeys);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnRconCommand(cmd[]);
// 0x46e5a0
int CGameMode::OnRconCommand(char* szCommand)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;
	int orig_strlen = strlen(szCommand);

	if (!amx_FindPublic(&m_amx, "OnRconCommand", &idx))
	{
		cell amx_addr, *phys_addr;
		amx_PushString(&m_amx, &amx_addr, &phys_addr, szCommand, 0, 0);
		amx_Exec(&m_amx, &ret, idx);
		amx_Release(&m_amx, amx_addr);
	}

	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnObjectMoved(objectid);
// 0x46e620
int CGameMode::OnObjectMoved(cell objectid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnObjectMoved", &idx))
	{
		amx_Push(&m_amx, objectid);
		amx_Exec(&m_amx, &ret, idx);
	}

	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerObjectMoved(playerid, objectid);
// 0x46e680
int CGameMode::OnPlayerObjectMoved(cell playerid, cell objectid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerObjectMoved", &idx))
	{
		amx_Push(&m_amx, objectid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}

	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerPickedUpPickup(playerid, pickupid);
// 0x46e6f0
int CGameMode::OnPlayerPickedUpPickup(cell playerid, cell pickupid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerPickUpPickup", &idx))
	{
		amx_Push(&m_amx, pickupid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerExitedMenu(playerid);
// 0x46e760
int CGameMode::OnPlayerExitedMenu(cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerExitedMenu", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerSelectedMenuRow(playerid, row);
// 0x46e7c0
int CGameMode::OnPlayerSelectedMenuRow(cell playerid, cell row)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerSelectedMenuRow", &idx))
	{
		amx_Push(&m_amx, row);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnVehicleRespray(playerid, vehicleid, color1, color2);
// 0x46e830
int CGameMode::OnVehicleRespray(cell playerid, cell vehicleid, cell color1, cell color2)
{
	CHECK_INIT();
	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnVehicleRespray", &idx))
	{
		amx_Push(&m_amx, color2);
		amx_Push(&m_amx, color1);
		amx_Push(&m_amx, vehicleid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnVehicleMod(playerid, vehicleid, componentid);
// 0x46e8b0
int CGameMode::OnVehicleMod(cell playerid, cell vehicleid, cell componentid)
{
	CHECK_INIT();
	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnVehicleMod", &idx))
	{
		amx_Push(&m_amx, componentid);
		amx_Push(&m_amx, vehicleid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnEnterExitModShop(playerid, enterexit, interiorid);
// 0x46e930
int CGameMode::OnEnterExitModShop(cell playerid, cell enterexit, cell interiorid)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnEnterExitModShop", &idx))
	{
		amx_Push(&m_amx, interiorid);
		amx_Push(&m_amx, enterexit);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnVehiclePaintjob(playerid, vehicleid, paintjobid);

// 0x46e9b0
int CGameMode::OnVehiclePaintjob(cell playerid, cell vehicleid, cell paintjobid)
{
	CHECK_INIT();
	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnVehiclePaintjob", &idx))
	{
		amx_Push(&m_amx, paintjobid);
		amx_Push(&m_amx, vehicleid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnScriptCash(playerid, amount, type);
// 0x46ea30
int CGameMode::OnScriptCash(cell playerid, cell amount, cell type)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnScriptCash", &idx))
	{
		amx_Push(&m_amx, type);
		amx_Push(&m_amx, amount);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnRconLoginAttempt(ip[], password[], success);
// 0x46eab0
int CGameMode::OnRconLoginAttempt(char *szIP, char *szPassword, cell success)
{
	CHECK_INIT();

	int idx;
	cell ret;

	if (!amx_FindPublic(&m_amx, "OnRconLoginAttempt", &idx))
	{
		cell amx_addr1, amx_addr2, *phys_addr;
		amx_Push(&m_amx, success);
		amx_PushString(&m_amx, &amx_addr2, &phys_addr, szPassword, 0, 0);
		amx_PushString(&m_amx, &amx_addr1, &phys_addr, szIP, 0, 0);
		amx_Exec(&m_amx, &ret, idx);
		amx_Release(&m_amx, amx_addr2);
		amx_Release(&m_amx, amx_addr1);
	}
	return 1;
}

//----------------------------------------------------------------------------------
// forward OnPlayerUpdate(playerid)

// 0x46eb60
int CGameMode::OnPlayerUpdate(cell playerid)
{
	CHECK_INIT();
	int idx;
	cell ret = 1;

	if(!amx_FindPublic(&m_amx, "OnPlayerUpdate", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerStreamIn(playerid, forplayerid);
// 0x46ebc0
int CGameMode::OnPlayerStreamIn(cell playerid, cell forplayerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnPlayerStreamIn", &idx))
	{
		amx_Push(&m_amx, forplayerid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerStreamOut(playerid, forplayerid);
// 0x46ec30
int CGameMode::OnPlayerStreamOut(cell playerid, cell forplayerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnPlayerStreamOut", &idx))
	{
		amx_Push(&m_amx, forplayerid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnVehicleStreamIn(vehicleid, forplayerid);
// 0x46eca0
int CGameMode::OnVehicleStreamIn(cell vehicleid, cell forplayerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnVehicleStreamIn", &idx))
	{
		amx_Push(&m_amx, forplayerid);
		amx_Push(&m_amx, vehicleid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnVehicleStreamOut(vehicleid, forplayerid);
// 0x46ed10
int CGameMode::OnVehicleStreamOut(cell vehicleid, cell forplayerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnVehicleStreamOut", &idx))
	{
		amx_Push(&m_amx, forplayerid);
		amx_Push(&m_amx, vehicleid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnActorStreamIn(actorid, forplayerid);
// 0x46ed80
int CGameMode::OnActorStreamIn(cell actorid, cell forplayerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnActorStreamIn", &idx))
	{
		amx_Push(&m_amx, forplayerid);
		amx_Push(&m_amx, actorid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnActorStreamOut(actorid, forplayerid);
// 0x46edf0
int CGameMode::OnActorStreamOut(cell actorid, cell forplayerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnActorStreamOut", &idx))
	{
		amx_Push(&m_amx, forplayerid);
		amx_Push(&m_amx, actorid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]);
// 0x46ee60
int CGameMode::OnDialogResponse(cell playerid, cell dialogid, cell response, cell listitem, char *szInputText)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return (int)ret;

	if (!amx_FindPublic(&m_amx, "OnDialogResponse", &idx))
	{
		cell amx_addr, *phys_addr;
		amx_PushString(&m_amx, &amx_addr, &phys_addr, szInputText, 0, 0);
		amx_Push(&m_amx, listitem);
		amx_Push(&m_amx, response);
		amx_Push(&m_amx, dialogid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
		amx_Release(&m_amx, amx_addr);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerClickPlayer(playerid, clickedplayerid, source);
// 0x46ef30
int CGameMode::OnPlayerClickPlayer(cell playerid, cell clickedplayerid, cell source)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)playerid))
		return 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerClickPlayer", &idx))
	{
		amx_Push(&m_amx, source);
		amx_Push(&m_amx, clickedplayerid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerTakeDamage(playerid, issuerid, Float:amount, weaponid, bodypart);
// 0x46efd0
int CGameMode::OnPlayerTakeDamage(cell playerid, cell issuerid, float fAmount, cell weaponid, cell bodypart)
{
	int idx;
	cell ret = 0;
	cell cAmount = amx_ftoc(fAmount);

	if (!amx_FindPublic(&m_amx, "OnPlayerTakeDamage", &idx))
	{
		amx_Push(&m_amx, bodypart);
		amx_Push(&m_amx, weaponid);
		amx_Push(&m_amx, cAmount);
		amx_Push(&m_amx, issuerid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerGiveDamage(playerid, damagedid, Float:amount, weaponid, bodypart);
// 0x46f050
int CGameMode::OnPlayerGiveDamage(cell playerid, cell damagedid, float fAmount, cell weaponid, cell bodypart)
{
	int idx;
	cell ret = 0;
	cell cAmount = amx_ftoc(fAmount);

	if (!amx_FindPublic(&m_amx, "OnPlayerGiveDamage", &idx))
	{
		amx_Push(&m_amx, bodypart);
		amx_Push(&m_amx, weaponid);
		amx_Push(&m_amx, cAmount);
		amx_Push(&m_amx, damagedid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerGiveDamageActor(playerid, actorid, Float:amount, weaponid, bodypart);
// 0x46f0d0
int CGameMode::OnPlayerGiveDamageActor(cell playerid, cell actorid, float fAmount, cell weaponid, cell bodypart)
{
	int idx;
	cell ret = 0;
	cell cAmount = amx_ftoc(fAmount);

	if (!amx_FindPublic(&m_amx, "OnPlayerGiveDamageActor", &idx))
	{
		amx_Push(&m_amx, bodypart);
		amx_Push(&m_amx, weaponid);
		amx_Push(&m_amx, cAmount);
		amx_Push(&m_amx, actorid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnVehicleDamageStatusUpdate(vehicleid, playerid);
// 0x46f150
int CGameMode::OnVehicleDamageStatusUpdate(cell vehicleid, cell playerid)
{
	CHECK_INIT();

	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnVehicleDamageStatusUpdate", &idx))
	{
		amx_Push(&m_amx, playerid);
		amx_Push(&m_amx, vehicleid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnUnoccupiedVehicleUpdate(vehicleid, playerid, passenger_seat, Float:fX, Float:fY, Float:fZ, Float:fVelX, Float:fVelY, Float:fVelZ);
// 0x46f1c0
int CGameMode::OnUnoccupiedVehicleUpdate(cell vehicleid, cell playerid, cell passenger_seat, VECTOR *vecVehiclePos, VECTOR *vecPos, VECTOR *vecVel)
{
	CHECK_INIT();

	int idx;
	cell ret = 1;
	cell fVelX = amx_ftoc(vecVel->X);
	cell fVelY = amx_ftoc(vecVel->Y);
	cell fVelZ = amx_ftoc(vecVel->Z);
	cell fX = amx_ftoc(vecPos->X);
	cell fY = amx_ftoc(vecPos->Y);
	cell fZ = amx_ftoc(vecPos->Z);

	if (!amx_FindPublic(&m_amx, "OnUnoccupiedVehicleUpdate", &idx))
	{
		amx_Push(&m_amx, fVelZ);
		amx_Push(&m_amx, fVelY);
		amx_Push(&m_amx, fVelX);
		amx_Push(&m_amx, fZ);
		amx_Push(&m_amx, fY);
		amx_Push(&m_amx, fX);
		amx_Push(&m_amx, passenger_seat);
		amx_Push(&m_amx, playerid);
		amx_Push(&m_amx, vehicleid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerClickMap(playerid, Float:fX, Float:fY, Float:fZ);
// 0x46f2a0
int CGameMode::OnPlayerClickMap(cell playerid, float fX, float fY, float fZ)
{
	int idx;
	cell ret = 0;
	cell cX = amx_ftoc(fX);
	cell cY = amx_ftoc(fY);
	cell cZ = amx_ftoc(fZ);

	if (!amx_FindPublic(&m_amx, "OnPlayerClickMap", &idx))
	{
		amx_Push(&m_amx, cZ);
		amx_Push(&m_amx, cY);
		amx_Push(&m_amx, cX);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerEditAttachedObject(playerid, response, index, modelid, boneid, Float:fOffsetX, Float:fOffsetY, Float:fOffsetZ, Float:fRotX, Float:fRotY, Float:fRotZ, Float:fScaleX, Float:fScaleY, Float:fScaleZ);
// 0x46f310
int CGameMode::OnPlayerEditAttachedObject(cell playerid, cell index, cell response, struct _ATTACHED_OBJECT *pObject)
{
	int idx;
	cell ret = 0;
	cell fOffsetX = amx_ftoc(pObject->vecOffset.X);
	cell fOffsetY = amx_ftoc(pObject->vecOffset.Y);
	cell fOffsetZ = amx_ftoc(pObject->vecOffset.Z);
	cell fRotX = amx_ftoc(pObject->vecRotation.X);
	cell fRotY = amx_ftoc(pObject->vecRotation.Y);
	cell fRotZ = amx_ftoc(pObject->vecRotation.Z);
	cell fScaleX = amx_ftoc(pObject->vecScale.X);
	cell fScaleY = amx_ftoc(pObject->vecScale.Y);
	cell fScaleZ = amx_ftoc(pObject->vecScale.Z);

	if (!amx_FindPublic(&m_amx, "OnPlayerEditAttachedObject", &idx))
	{
		amx_Push(&m_amx, fScaleZ);
		amx_Push(&m_amx, fScaleY);
		amx_Push(&m_amx, fScaleX);
		amx_Push(&m_amx, fRotZ);
		amx_Push(&m_amx, fRotY);
		amx_Push(&m_amx, fRotX);
		amx_Push(&m_amx, fOffsetZ);
		amx_Push(&m_amx, fOffsetY);
		amx_Push(&m_amx, fOffsetX);
		amx_Push(&m_amx, pObject->iBone);
		amx_Push(&m_amx, pObject->iModel);
		amx_Push(&m_amx, index);
		amx_Push(&m_amx, response);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerEditObject(playerid, playerobject, objectid, response, Float:fX, Float:fY, Float:fZ, Float:fRotX, Float:fRotY, Float:fRotZ);
// 0x46f430
int CGameMode::OnPlayerEditObject(cell playerid, cell playerobject, cell objectid, cell response, float fX, float fY, float fZ, float fRotX, float fRotY, float fRotZ)
{
	int idx;
	cell ret = 0;
	cell cX = amx_ftoc(fX);
	cell cY = amx_ftoc(fY);
	cell cZ = amx_ftoc(fZ);
	cell cRotX = amx_ftoc(fRotX);
	cell cRotY = amx_ftoc(fRotY);
	cell cRotZ = amx_ftoc(fRotZ);

	if (!amx_FindPublic(&m_amx, "OnPlayerEditObject", &idx))
	{
		amx_Push(&m_amx, cRotZ);
		amx_Push(&m_amx, cRotY);
		amx_Push(&m_amx, cRotX);
		amx_Push(&m_amx, cZ);
		amx_Push(&m_amx, cY);
		amx_Push(&m_amx, cX);
		amx_Push(&m_amx, response);
		amx_Push(&m_amx, objectid);
		amx_Push(&m_amx, playerobject);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerSelectObject(playerid, type, objectid, modelid, Float:fX, Float:fY, Float:fZ);
// 0x46f4f0
int CGameMode::OnPlayerSelectObject(cell playerid, cell type, cell objectid, cell modelid, float fX, float fY, float fZ)
{
	int idx;
	cell ret = 0;
	cell cX = amx_ftoc(fX);
	cell cY = amx_ftoc(fY);
	cell cZ = amx_ftoc(fZ);

	if (!amx_FindPublic(&m_amx, "OnPlayerSelectObject", &idx))
	{
		amx_Push(&m_amx, cZ);
		amx_Push(&m_amx, cY);
		amx_Push(&m_amx, cX);
		amx_Push(&m_amx, modelid);
		amx_Push(&m_amx, objectid);
		amx_Push(&m_amx, type);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerClickTextDraw(playerid, clickedid);
// 0x46f580
int CGameMode::OnPlayerClickTextDraw(cell playerid, cell clickedid)
{
	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerClickTextDraw", &idx))
	{
		amx_Push(&m_amx, clickedid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerClickPlayerTextDraw(playerid, playertextid);
// 0x46f5e0
int CGameMode::OnPlayerClickPlayerTextDraw(cell playerid, cell playertextid)
{
	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnPlayerClickPlayerTextDraw", &idx))
	{
		amx_Push(&m_amx, playertextid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnClientCheckResponse(playerid, type, arg, response);
int CGameMode::OnClientCheckResponse(cell playerid, cell type, cell arg, cell response)
{
	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnClientCheckResponse", &idx))
	{
		amx_Push(&m_amx, response);
		amx_Push(&m_amx, arg);
		amx_Push(&m_amx, type);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
		if (ret) return 1;
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerWeaponShot(playerid, weaponid, hittype, hitid, Float:fX, Float:fY, Float:fZ);
// 0x46f640
int CGameMode::OnPlayerWeaponShot(cell playerid, cell weaponid, cell hittype, cell hitid, VECTOR *vecPos)
{
	int idx;
	cell ret = 1;
	cell fX = amx_ftoc(vecPos->X);
	cell fY = amx_ftoc(vecPos->Y);
	cell fZ = amx_ftoc(vecPos->Z);

	if (!amx_FindPublic(&m_amx, "OnPlayerWeaponShot", &idx))
	{
		amx_Push(&m_amx, fZ);
		amx_Push(&m_amx, fY);
		amx_Push(&m_amx, fX);
		amx_Push(&m_amx, hitid);
		amx_Push(&m_amx, hittype);
		amx_Push(&m_amx, weaponid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnIncomingConnection(playerid, ip[], port);
// 0x46f6e0
int CGameMode::OnIncomingConnection(cell playerid, char *szIP, cell port)
{
	int idx;
	cell ret = 0;

	if (!amx_FindPublic(&m_amx, "OnIncomingConnection", &idx))
	{
		cell amx_addr, *phys_addr;
		amx_Push(&m_amx, port);
		amx_PushString(&m_amx, &amx_addr, &phys_addr, szIP, 0, 0);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
		amx_Release(&m_amx, amx_addr);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnTrailerUpdate(playerid, vehicleid);
// 0x46f760
int CGameMode::OnTrailerUpdate(cell playerid, cell vehicleid)
{
	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnTrailerUpdate", &idx))
	{
		amx_Push(&m_amx, vehicleid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnVehicleSirenStateChange(playerid, vehicleid, newstate);
// 0x46f7c0
int CGameMode::OnVehicleSirenStateChange(cell playerid, cell vehicleid, cell newstate)
{
	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnVehicleSirenStateChange", &idx))
	{
		amx_Push(&m_amx, newstate);
		amx_Push(&m_amx, vehicleid);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerFinishedDownloading(playerid, virtualworld);
// 0x46f830
int CGameMode::OnPlayerFinishedDownloading(cell playerid, cell virtualworld)
{
	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnPlayerFinishedDownloading", &idx))
	{
		amx_Push(&m_amx, virtualworld);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// forward OnPlayerRequestDownload(playerid, type, crc);
// 0x46f890
int CGameMode::OnPlayerRequestDownload(cell playerid, cell type, cell crc)
{
	int idx;
	cell ret = 1;

	if (!amx_FindPublic(&m_amx, "OnPlayerRequestDownload", &idx))
	{
		amx_Push(&m_amx, crc);
		amx_Push(&m_amx, type);
		amx_Push(&m_amx, playerid);
		amx_Exec(&m_amx, &ret, idx);
	}
	return (int)ret;
}

