/*

	SA:MP Multiplayer Modification
	Copyright 2004-2005 SA:MP Team

	file:
		scrcustom.cpp
	desc:
		Scripting custom functions

    Version: $Id: scrcustom.cpp,v 1.60 2006/05/20 08:28:04 kyeman Exp $

*/

#include "main.h"
#include "runutil.h"
#include "format.h"
#include "vehicleinfo.h"
#include "vehmods.h"
#include "mathutil.h"
#include "sha256.h"
#include "scrhttp.h"
#include "../raknet/GetTime.h"
#include "../saco/game/animation.h"

#define CHECK_PARAMS(n) { if (params[0] != (n * sizeof(cell))) { logprintf("SCRIPT: Bad parameter count (Count is %d, Should be %d): ", params[0] / sizeof(cell), n); return 0; } }

#define ARGB_TO_ABGR(n) (((n >> 16) & 0xFF) | ((n & 0xFF) << 16) | (n & 0xFF00FF00))

extern BOOL bGameModeFinished;
extern CNetGame* pNetGame;

//----------------------------------------------------------------------------------

static char szFormatBuffer[4096];
static char szEmptyString[1];

// 0x46fca0
cell* get_amxaddr(AMX *amx,cell amx_addr)
{
  return (cell *)(amx->base + (int)(((AMX_HEADER *)amx->base)->dat + amx_addr));
}

//----------------------------------------------------------------------------------

// 0x46fcb0
int set_amxstring(AMX *amx,cell amx_addr,const char *source,int max)
{
  cell* dest = (cell *)(amx->base + (int)(((AMX_HEADER *)amx->base)->dat + amx_addr));
  cell* start = dest;
  while (max--&&*source)
    *dest++=(cell)*source++;
  *dest = 0;
  return dest-start;
}

//----------------------------------------------------------------------------------

// 0x46fd00
char* format_amxstring(AMX *amx, cell *params, int parm, int &len)
{
	memset(szFormatBuffer,0,sizeof(szFormatBuffer));

	cell *cstr = get_amxaddr(amx, params[parm++]);
	len = atcprintf(szFormatBuffer, sizeof(szFormatBuffer)-1, cstr, amx, params, &parm);

	return szFormatBuffer;
}


//----------------------------------------------------------------------------------

inline int GetVehicleComponentType(WORD wComponent)
{
	if(wComponent < 1000 || wComponent > 1193) return -1;
	return c_byteVehModSlots[(BYTE)(wComponent - 1000)];
}
//----------------------------------------------------------------------------------

// 0x407de0
static cell AMX_NATIVE_CALL n_SetTeamCount(AMX *amx, cell *params)
{
	return 0;
}

//----------------------------------------------------------------------------------

// 0x46feb0
static cell AMX_NATIVE_CALL n_GameModeExit(AMX *amx, cell *params)
{
	if(pNetGame->SetNextScriptFile(NULL)) {
		bGameModeFinished = TRUE;
	} else {
		logprintf("The gamemode finished and I couldn't start another script.");
		fcloseall();
		exit(1);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// 0x46fef0
static cell AMX_NATIVE_CALL n_SetGameModeText(AMX *amx, cell *params)
{
	char* szGameModeText;
	amx_StrParam(amx, params[1], szGameModeText);
	pConsole->SetStringVariable("gamemodetext", szGameModeText);

	return 0;
}

//----------------------------------------------------------------------------------

// 0x46ff70
static cell AMX_NATIVE_CALL n_AddPlayerClass(AMX *amx, cell *params)
{
	PLAYER_SPAWN_INFO Spawn;

	Spawn.byteTeam = 255; // Auto team assignment for the old AddPlayerClass
	Spawn.iSkin = (int)params[1];
	Spawn.iCustomModel = 0;
	Spawn.vecPos.X = amx_ctof(params[2]);
	Spawn.vecPos.Y = amx_ctof(params[3]);
	Spawn.vecPos.Z = amx_ctof(params[4]);
	Spawn.fRotation = amx_ctof(params[5]);

	// WEAPONS 
	Spawn.iSpawnWeapons[0] = (int)params[6];
	Spawn.iSpawnWeaponsAmmo[0] = (int)params[7];
	Spawn.iSpawnWeapons[1] = (int)params[8];
	Spawn.iSpawnWeaponsAmmo[1] = (int)params[9];
	Spawn.iSpawnWeapons[2] = (int)params[10];
	Spawn.iSpawnWeaponsAmmo[2] = (int)params[11];

	return pNetGame->AddSpawn(&Spawn);
}

//----------------------------------------------------------------------------------

// 0x46fff0
static cell AMX_NATIVE_CALL n_AddPlayerClassEx(AMX *amx, cell *params)
{
	PLAYER_SPAWN_INFO Spawn;

	// BASE INFO
	Spawn.byteTeam = (PLAYERID)params[1];
	Spawn.iSkin = (int)params[2];
	Spawn.iCustomModel = 0;
	Spawn.vecPos.X = amx_ctof(params[3]);
	Spawn.vecPos.Y = amx_ctof(params[4]);
	Spawn.vecPos.Z = amx_ctof(params[5]);
	Spawn.fRotation = amx_ctof(params[6]);

	// WEAPONS 
	Spawn.iSpawnWeapons[0] = (int)params[7];
	Spawn.iSpawnWeaponsAmmo[0] = (int)params[8];
	Spawn.iSpawnWeapons[1] = (int)params[9];
	Spawn.iSpawnWeaponsAmmo[1] = (int)params[10];
	Spawn.iSpawnWeapons[2] = (int)params[11];
	Spawn.iSpawnWeaponsAmmo[2] = (int)params[12];

	return pNetGame->AddSpawn(&Spawn);
}

//----------------------------------------------------------------------------------

// 0x470070
static cell AMX_NATIVE_CALL n_AddStaticVehicle(AMX *amx, cell *params)
{
	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	VEHICLEID ret = pNetGame->GetVehiclePool()->New((int)params[1], &vecPos, amx_ctof(params[5]),
		(int)params[6], (int)params[7], 120000);

	// the trains get their carriages
	if((int)params[1] == TRAIN_FREIGHT_LOCO) {
		pNetGame->GetVehiclePool()->New(TRAIN_FREIGHT, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
		pNetGame->GetVehiclePool()->New(TRAIN_FREIGHT, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
		pNetGame->GetVehiclePool()->New(TRAIN_FREIGHT, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
	}
	if((int)params[1] == TRAIN_PASSENGER_LOCO) {
		pNetGame->GetVehiclePool()->New(TRAIN_PASSENGER, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
		pNetGame->GetVehiclePool()->New(TRAIN_PASSENGER, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
		pNetGame->GetVehiclePool()->New(TRAIN_PASSENGER, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
	}

	return ret;
}

//----------------------------------------------------------------------------------

// 0x4701c0
static cell AMX_NATIVE_CALL n_AddStaticVehicleEx(AMX *amx, cell *params)
{
	int iNumParams = (int)params[0] / 4;
	int iRespawnDelay = (int)params[8];
	if(iRespawnDelay != -1) iRespawnDelay *= 1000;

	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	VEHICLEID ret = pNetGame->GetVehiclePool()->New((int)params[1], &vecPos, amx_ctof(params[5]),
		(int)params[6], (int)params[7], iRespawnDelay);

	if(ret && ret != INVALID_ID && iNumParams >= 9 && params[9]) {
		pNetGame->GetVehiclePool()->GetAt(ret)->AddSiren();
	}

	// the trains get their carriages
	if((int)params[1] == TRAIN_FREIGHT_LOCO) {
		pNetGame->GetVehiclePool()->New(TRAIN_FREIGHT, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
		pNetGame->GetVehiclePool()->New(TRAIN_FREIGHT, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
		pNetGame->GetVehiclePool()->New(TRAIN_FREIGHT, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
	}
	if((int)params[1] == TRAIN_PASSENGER_LOCO) {
		pNetGame->GetVehiclePool()->New(TRAIN_PASSENGER, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
		pNetGame->GetVehiclePool()->New(TRAIN_PASSENGER, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
		pNetGame->GetVehiclePool()->New(TRAIN_PASSENGER, &vecPos, amx_ctof(params[5]), (int)params[6], (int)params[7], -1);
	}

	return ret;
}

//----------------------------------------------------------------------------------

// 0x470350
static cell AMX_NATIVE_CALL n_SetVehicleToRespawn(AMX *amx, cell *params)
{
	CVehicle* pVehicle;
	pVehicle = pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1]);

	if (pVehicle != NULL) {
		pVehicle->Respawn();
		return 1;
	}

	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleModelInfo(model, infotype, &Float:X, &Float:Y, &Float:Z)
// 0x470390
static cell AMX_NATIVE_CALL n_GetVehicleModelInfo(AMX *amx, cell *params)
{
	int iModel = (int)params[1];
	int iInfoType = (int)params[2];

	if(iModel < 400 || iModel > 611) return 0;

	VECTOR *pInfo = GetVehicleModelInfo(iModel, iInfoType);
	if(!pInfo) return 0;

	cell* cptr;
	amx_GetAddr(amx, params[3], &cptr);
	*cptr = amx_ftoc(pInfo->X);
	amx_GetAddr(amx, params[4], &cptr);
	*cptr = amx_ftoc(pInfo->Y);
	amx_GetAddr(amx, params[5], &cptr);
	*cptr = amx_ftoc(pInfo->Z);

	return 1;
}

//----------------------------------------------------------------------------------

// native RepairVehicle(vehicleid)
// 0x470420
static cell AMX_NATIVE_CALL n_RepairVehicle(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	CVehicle* pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(!pVehicle) return 0;

	pVehicle->Repair();

	return 1;
}

//----------------------------------------------------------------------------------

// native AddVehicleComponent(vehicleid, componentid);
// 0x470460
static cell AMX_NATIVE_CALL n_AddVehicleComponent(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	CVehicle* pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(!pVehicle) return 0;

		pVehicle->AddComponent(INVALID_PLAYER_ID, (WORD)params[2]);
	return 1;
}

//----------------------------------------------------------------------------------

// native RemoveVehicleComponent(vehicleid, componentid);
// 0x4704a0
static cell AMX_NATIVE_CALL n_RemoveVehicleComponent(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	CVehicle* pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(!pVehicle) return 0;

		pVehicle->RemoveComponent(INVALID_PLAYER_ID, (WORD)params[2]);
	return 1;
}

//----------------------------------------------------------------------------------

// native ChangeVehicleColor(vehicleid, color1, color2)
// 0x4704e0
static cell AMX_NATIVE_CALL n_ChangeVehicleColor(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	CVehicle* pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(!pVehicle) return 0;

		pVehicle->SetColor(INVALID_PLAYER_ID, (BYTE)params[2], (BYTE)params[3]);
	return 1;
}

//----------------------------------------------------------------------------------

// native ChangeVehiclePaintjob(vehicleid, paintjobid)
// 0x470530
static cell AMX_NATIVE_CALL n_ChangeVehiclePaintjob(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	CVehicle* pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(pVehicle) pVehicle->SetPaintjob(INVALID_PLAYER_ID, (BYTE)params[2]);

	return 1;
}

//----------------------------------------------------------------------------------

// native SetVehicleNumberPlate(vehicleid, numberplate[])
// 0x470570
static cell AMX_NATIVE_CALL n_SetVehicleNumberPlate(AMX *amx, cell *params)
{
	if (pNetGame->GetVehiclePool() && pNetGame->GetVehiclePool()->GetSlotState((VEHICLEID)params[1]))
	{
		char *szPlate;
		amx_StrParam(amx, params[2], szPlate);
		if(szPlate) {
			pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1])->SetNumberPlate(szPlate);
			return 1;
		}
		pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1])->SetNumberPlate(NULL);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleModel(vehicleid);
// 0x470690
static cell AMX_NATIVE_CALL n_GetVehicleModel(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if (pVehiclePool && pVehiclePool->GetSlotState((VEHICLEID)params[1])) {
		return pVehiclePool->GetAt((VEHICLEID)params[1])->m_SpawnInfo.iVehicleType;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleParamsSirenState(vehicleid)
// 0x4706e0
static cell AMX_NATIVE_CALL n_GetVehicleParamsSirenState(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if (pVehiclePool && pVehiclePool->GetSlotState((VEHICLEID)params[1])) {
		return pVehiclePool->GetAt((VEHICLEID)params[1])->GetParams()->cSiren;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleComponentInSlot(vehicleid, slot)
// 0x470740
static cell AMX_NATIVE_CALL n_GetVehicleComponentInSlot(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if (pVehiclePool && pVehiclePool->GetSlotState((VEHICLEID)params[1])) {
		BYTE byteSlot = (BYTE)params[2];
		CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
		if(pVehicle) {
			if(byteSlot < 14) {
				BYTE *pMods = (BYTE*)&pVehicle->m_CarModInfo;
				if(pMods[byteSlot]) return pMods[byteSlot] + 999;
			}
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleComponentType(component)
// 0x4707b0
static cell AMX_NATIVE_CALL n_GetVehicleComponentType(AMX *amx, cell *params)
{
	return GetVehicleComponentType((WORD)params[1]);
}

//----------------------------------------------------------------------------------

// native AddStaticPickup(model, type, Float:X, Float:Y, Float:Z, virtualworld)
// 0x4707e0
static cell AMX_NATIVE_CALL n_AddStaticPickup(AMX *amx, cell *params)
{
	VECTOR vecPos;
	vecPos.X = amx_ctof(params[3]);
	vecPos.Y = amx_ctof(params[4]);
	vecPos.Z = amx_ctof(params[5]);

	CPickupPool *pPickupPool = pNetGame->GetPickupPool();
	if(!pPickupPool) return 0;

	return (pPickupPool->New(params[1], params[2], vecPos.X, vecPos.Y, vecPos.Z, params[6]) != -1);
}

//----------------------------------------------------------------------------------

// native CreatePickup(model, type, Float:X, Float:Y, Float:Z, virtualworld)
// 0x470840
static cell AMX_NATIVE_CALL n_CreatePickup(AMX *amx, cell *params)
{
	VECTOR vecPos;
	vecPos.X = amx_ctof(params[3]);
	vecPos.Y = amx_ctof(params[4]);
	vecPos.Z = amx_ctof(params[5]);

	CPickupPool *pPickupPool = pNetGame->GetPickupPool();
	if(!pPickupPool) return 0;

	return pPickupPool->New(params[1], params[2], vecPos.X, vecPos.Y, vecPos.Z, params[6]);
}

//----------------------------------------------------------------------------------

// native DestroyPickup(pickup)
// 0x4708a0
static cell AMX_NATIVE_CALL n_DestroyPickup(AMX *amx, cell *params)
{
	CPickupPool *pPickupPool = pNetGame->GetPickupPool();
	if(!pPickupPool) return 0;

	return pPickupPool->Destroy(params[1]);
}

//----------------------------------------------------------------------------------

// native Kick(playerid)
// 0x4708c0
static cell AMX_NATIVE_CALL n_Kick(AMX *amx, cell *params)
{
	pNetGame->KickPlayer((PLAYERID)params[1]);
	return 1;
}

//----------------------------------------------------------------------------------

// 0x4708e0
static cell AMX_NATIVE_CALL n_Ban(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) {
		RakServerInterface* pRak = pNetGame->GetRakServer();
		PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);

		in_addr in;
		in.s_addr = Player.binaryAddress;
		pNetGame->AddBan(pNetGame->GetPlayerPool()->GetPlayerName((PLAYERID)params[1]), inet_ntoa(in), "INGAME BAN");
		pNetGame->KickPlayer((PLAYERID)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// 0x470990
static cell AMX_NATIVE_CALL n_BanEx(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) {
		RakServerInterface* pRak = pNetGame->GetRakServer();
		PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);

		in_addr in;
		in.s_addr = Player.binaryAddress;

		char *szReason;
		amx_StrParam(amx, params[2], szReason);

		pNetGame->AddBan(pNetGame->GetPlayerPool()->GetPlayerName((PLAYERID)params[1]), inet_ntoa(in), szReason);
		pNetGame->KickPlayer((PLAYERID)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native BlockIpAddress(ip_address[], timems)
// 0x470aa0
static cell AMX_NATIVE_CALL n_BlockIpAddress(AMX *amx, cell *params)
{
	if(!pNetGame) return 0;

	char *szIp;
	amx_StrParam(amx, params[1], szIp);
	if(szIp) {
		pNetGame->AddToBanList(szIp, params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native UnBlockIpAddress(ip_address[])
// 0x470b30
static cell AMX_NATIVE_CALL n_UnBlockIpAddress(AMX *amx, cell *params)
{
	if(!pNetGame) return 0;

	char *szIp;
	amx_StrParam(amx, params[1], szIp);
	if(szIp) {
		pNetGame->RemoveFromBanList(szIp);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsPlayerAdmin(playerid)
// 0x470bc0
static cell AMX_NATIVE_CALL n_IsPlayerAdmin(AMX *amx, cell *params)
{
	CPlayerPool* pPlayerPool = pNetGame->GetPlayerPool();

	if (pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		return pPlayerPool->IsAdmin((PLAYERID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetSpawnInfo(playerid, team, skin, Float:X, Float:Y, Float:Z, Float:Rotation, weapon1, weapon1_ammo, ...)
// 0x470c00
static cell AMX_NATIVE_CALL n_SetSpawnInfo(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer)
	{

	PLAYER_SPAWN_INFO SpawnInfo;
	int iSkin = (int)params[3];
	int iBaseSkin;

	if(pArtwork && iSkin > 20000 && (iBaseSkin = pArtwork->GetBaseID(iSkin)) != -1) {
		SpawnInfo.iSkin = iBaseSkin;
		SpawnInfo.iCustomModel = iSkin;
	} else {
		SpawnInfo.iSkin = iSkin;
		SpawnInfo.iCustomModel = 0;
	}

	SpawnInfo.byteTeam = (BYTE)params[2];
	SpawnInfo.vecPos.X = amx_ctof(params[4]);
	SpawnInfo.vecPos.Y = amx_ctof(params[5]);
	SpawnInfo.vecPos.Z = amx_ctof(params[6]);
	SpawnInfo.fRotation = amx_ctof(params[7]);
	SpawnInfo.iSpawnWeapons[0] = (int)params[8];
	SpawnInfo.iSpawnWeaponsAmmo[0] = (int)params[9];
	SpawnInfo.iSpawnWeapons[1] = (int)params[10];
	SpawnInfo.iSpawnWeaponsAmmo[1] = (int)params[11];
	SpawnInfo.iSpawnWeapons[2] = (int)params[12];
	SpawnInfo.iSpawnWeaponsAmmo[2] = (int)params[13];

	pPlayer->SetSpawnInfo(&SpawnInfo);
	pPlayer->m_bSpawnRequested = TRUE;

	RakNet::BitStream bsData;
	bsData.Write((PCHAR)&SpawnInfo, sizeof(PLAYER_SPAWN_INFO));
	pNetGame->SendRPC(RPC_ScrSetSpawnInfo, &bsData, (PLAYERID)params[1], 2);

	return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native ForceClassSelection(playerid)
// 0x470d90
static cell AMX_NATIVE_CALL n_ForceClassSelection(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		RakNet::BitStream bsData;
		pNetGame->SendRPC(RPC_ScrForceClassSelection, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerTeam(playerid)
// 0x470e50
static cell AMX_NATIVE_CALL n_GetPlayerTeam(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		return pPlayerPool->GetAt((PLAYERID)params[1])->GetTeam();
	}
	return -1;
}

//----------------------------------------------------------------------------------

// native GetPlayerSkin(playerid)
// 0x470ea0
static cell AMX_NATIVE_CALL n_GetPlayerSkin(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer) return pPlayer->GetSpawnInfo()->iSkin;
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerVirtualWorld(playerid, worldid)
// 0x470ee0
static cell AMX_NATIVE_CALL n_SetPlayerVirtualWorld(AMX *amx, cell *params)
{
	if(!pNetGame) return 0;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool && pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		pPlayerPool->SetPlayerVirtualWorld((PLAYERID)params[1], params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerVirtualWorld(playerid)
// 0x470f30
static cell AMX_NATIVE_CALL n_GetPlayerVirtualWorld(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool && pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		return pPlayerPool->GetPlayerVirtualWorld((PLAYERID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// 0x470f70
static cell AMX_NATIVE_CALL n_SetVehicleVirtualWorld(AMX *amx, cell *params)
{
	if (pNetGame->GetVehiclePool()->GetSlotState((VEHICLEID)params[1]))
	{
		pNetGame->GetVehiclePool()->SetVehicleVirtualWorld((VEHICLEID)params[1], params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// 0x470fb0
static cell AMX_NATIVE_CALL n_GetVehicleVirtualWorld(AMX *amx, cell *params)
{
	if (pNetGame->GetVehiclePool()->GetSlotState((VEHICLEID)params[1]))
	{
		return pNetGame->GetVehiclePool()->GetVehicleVirtualWorld((VEHICLEID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerPos(playerid, &Float:X, &Float:Y, &Float:Z)
// 0x470ff0
static cell AMX_NATIVE_CALL n_GetPlayerPos(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pPlayer->m_vecPos.X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(pPlayer->m_vecPos.Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(pPlayer->m_vecPos.Z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerLastShotVectors(playerid, &Float:fOriginX, &Float:fOriginY, &Float:fOriginZ, &Float:fHitPosX, &Float:fHitPosY, &Float:fHitPosZ)
// 0x4710a0
static cell AMX_NATIVE_CALL n_GetPlayerLastShotVectors(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	BULLET_SYNC_DATA *pBullet = &pPlayerPool->GetAt((PLAYERID)params[1])->m_LastBullet;
	if (pBullet)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pBullet->vecOrigin.X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(pBullet->vecOrigin.Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(pBullet->vecOrigin.Z);
		amx_GetAddr(amx, params[5], &cptr);
		*cptr = amx_ftoc(pBullet->vecHitPos.X);
		amx_GetAddr(amx, params[6], &cptr);
		*cptr = amx_ftoc(pBullet->vecHitPos.Y);
		amx_GetAddr(amx, params[7], &cptr);
		*cptr = amx_ftoc(pBullet->vecHitPos.Z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerHealth(playerid, &Float:health)
// 0x4711b0
static cell AMX_NATIVE_CALL n_GetPlayerHealth(AMX *amx, cell *params)
{
	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);

	if (pPlayer)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pPlayer->m_fHealth);

		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------

// native RemovePlayerFromVehicle(playerid)
// 0x471210
static cell AMX_NATIVE_CALL n_RemovePlayerFromVehicle(AMX *amx, cell *params)
{
	RakNet::BitStream bsSend;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool && pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		pNetGame->SendRPC(RPC_ScrRemovePlayerFromVehicle, &bsSend, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsPlayerInVehicle(playerid, vehicleid)
// 0x4712e0
static cell AMX_NATIVE_CALL n_IsPlayerInVehicle(AMX *amx, cell *params)
{
	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (!pPlayer) return 0;
	BYTE byteState = pPlayer->GetState();
	if ((byteState == PLAYER_STATE_DRIVER) || (byteState == PLAYER_STATE_PASSENGER))
	{
		if (pPlayer->m_VehicleID == params[2])
		{
			return 1;
		}
	}

	return 0;
}

//----------------------------------------------------------------------------------

// native IsPlayerInAnyVehicle(playerid)
// 0x471330
static cell AMX_NATIVE_CALL n_IsPlayerInAnyVehicle(AMX *amx, cell *params)
{
	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (!pPlayer) return 0;
	BYTE byteState = pPlayer->GetState();

	if ((byteState == PLAYER_STATE_DRIVER) || (byteState == PLAYER_STATE_PASSENGER))
	{
		return 1;
	}

	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerName(playerid, const name[], len)
// 0x471370
static cell AMX_NATIVE_CALL n_GetPlayerName(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];

	if (pNetGame->GetPlayerPool()->GetSlotState(PlayerID))
	{
		return set_amxstring(amx, params[2], pNetGame->GetPlayerPool()->GetPlayerName(PlayerID), params[3]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerVersion(playerid, const version[], len)
// 0x4713c0
static cell AMX_NATIVE_CALL n_GetPlayerVersion(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];

	if (pNetGame->GetPlayerPool()->GetSlotState(PlayerID))
	{
		return set_amxstring(amx, params[2], pNetGame->GetPlayerPool()->GetPlayerVersion(PlayerID), params[3]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native gpci(playerid, buffer[], size)
// 0x471410
static cell AMX_NATIVE_CALL n_gpci(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];

	if (pNetGame->GetPlayerPool()->GetSlotState(PlayerID))
	{
		return set_amxstring(amx, params[2], pNetGame->GetPlayerPool()->GetPlayerSerial(PlayerID), params[3]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerPoolSize()
// 0x471460
static cell AMX_NATIVE_CALL n_GetPlayerPoolSize(AMX *amx, cell *params)
{
	if(pNetGame && pNetGame->GetPlayerPool()) return pNetGame->GetPlayerPool()->GetLastPlayerID();
	return -1;
}

//----------------------------------------------------------------------------------

// native GetVehiclePoolSize()
// 0x471480
static cell AMX_NATIVE_CALL n_GetVehiclePoolSize(AMX *amx, cell *params)
{
	if(pNetGame && pNetGame->GetVehiclePool()) return pNetGame->GetVehiclePool()->GetLastVehicleID();
	return -1;
}

//----------------------------------------------------------------------------------

// native GetActorPoolSize()
// 0x4714a0
static cell AMX_NATIVE_CALL n_GetActorPoolSize(AMX *amx, cell *params)
{
	if(pNetGame && pNetGame->GetActorPool()) return pNetGame->GetActorPool()->GetLastActorID();
	return -1;
}

//----------------------------------------------------------------------------------

// native IsPlayerInRangeOfPoint(playerid, Float:range, Float:x, Float:y, Float:z)
// 0x4714c0
static cell AMX_NATIVE_CALL n_IsPlayerInRangeOfPoint(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	PLAYERID PlayerID = (PLAYERID)params[1];

	if(!pPlayerPool || !pPlayerPool->GetSlotState(PlayerID)) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt(PlayerID);
	if (pPlayer)
	{
		float fRange = amx_ctof(params[2]);
		VECTOR v; v.X = amx_ctof(params[3]); v.Y = amx_ctof(params[4]); v.Z = amx_ctof(params[5]);
		float fZ = pPlayer->m_vecPos.Z - v.Z;
		float fY = pPlayer->m_vecPos.Y - v.Y;
		float fX = pPlayer->m_vecPos.X - v.X;
		if((fX * fX) + (fY * fY) + (fZ * fZ) <= fRange * fRange) return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native Float:GetPlayerDistanceFromPoint(playerid, Float:X, Float:Y, Float:Z)
// 0x471550
static cell AMX_NATIVE_CALL n_GetPlayerDistanceFromPoint(AMX *amx, cell *params)
{
	float fX, fY, fZ;
	float fDistance = 0.0f;
	float fRet;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	PLAYERID PlayerID = (PLAYERID)params[1];

	if(pPlayerPool && pPlayerPool->GetSlotState(PlayerID))
	{
		CPlayer *pPlayer = pPlayerPool->GetAt(PlayerID);
		if (pPlayer)
		{
			fX = amx_ctof(params[2]);
			fY = amx_ctof(params[3]);
			fZ = amx_ctof(params[4]);
			fRet = pPlayer->GetDistance(fX, fY, fZ);
			return amx_ftoc(fRet);
		}
		else
		{
			return amx_ftoc(fDistance);
		}
	}
	return amx_ftoc(fDistance);
}

//----------------------------------------------------------------------------------

// native Float:GetVehicleDistanceFromPoint(vehicleid, Float:X, Float:Y, Float:Z)
// 0x4715d0
static cell AMX_NATIVE_CALL n_GetVehicleDistanceFromPoint(AMX *amx, cell *params)
{
	float fX, fY, fZ;
	float fDistance = 0.0f;
	float fRet;
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	VEHICLEID VehicleID = (VEHICLEID)params[1];

	if(pVehiclePool && pVehiclePool->GetSlotState(VehicleID))
	{
		CVehicle *pVehicle = pVehiclePool->GetAt(VehicleID);
		if (pVehicle)
		{
			fX = amx_ctof(params[2]);
			fY = amx_ctof(params[3]);
			fZ = amx_ctof(params[4]);
			fRet = pVehicle->GetDistance(fX, fY, fZ);
			return amx_ftoc(fRet);
		}
		else
		{
			return amx_ftoc(fDistance);
		}
	}
	return amx_ftoc(fDistance);
}

//----------------------------------------------------------------------------------

// native IsPlayerStreamedIn(playerid, forplayerid)
// 0x471650
static cell AMX_NATIVE_CALL n_IsPlayerStreamedIn(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];
	PLAYERID ForPlayerID = (PLAYERID)params[2];

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(pPlayerPool && pPlayerPool->GetSlotState(PlayerID) && pPlayerPool->GetSlotState(ForPlayerID)) {
		CPlayer *pPlayer = pPlayerPool->GetAt(ForPlayerID);
		if(pPlayer && pPlayer->IsPlayerStreamedIn(PlayerID)) return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsVehicleStreamedIn(vehicleid, forplayerid)
// 0x4716c0
static cell AMX_NATIVE_CALL n_IsVehicleStreamedIn(AMX *amx, cell *params)
{
	VEHICLEID VehicleID = (VEHICLEID)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	PLAYERID ForPlayerID = (PLAYERID)params[2];
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();

	if(pPlayerPool && pVehiclePool && pVehiclePool->GetSlotState(VehicleID) && pPlayerPool->GetSlotState(ForPlayerID)) {
		CPlayer *pPlayer = pPlayerPool->GetAt(ForPlayerID);
		if(pPlayer && pPlayer->IsVehicleStreamedIn(VehicleID)) return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsActorStreamedIn(actorid, forplayerid)
// 0x471730
static cell AMX_NATIVE_CALL n_IsActorStreamedIn(AMX *amx, cell *params)
{
	WORD wActorID = (WORD)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	PLAYERID ForPlayerID = (PLAYERID)params[2];
	CActorPool *pActorPool = pNetGame->GetActorPool();

	if(pPlayerPool && pActorPool && pActorPool->GetSlotState(wActorID) && pPlayerPool->GetSlotState(ForPlayerID)) {
		CPlayer *pPlayer = pPlayerPool->GetAt(ForPlayerID);
		if(pPlayer && pPlayer->IsActorStreamedIn(wActorID)) return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetWeaponName(weaponid, const weapon[], len)
// 0x4717a0
static cell AMX_NATIVE_CALL n_GetWeaponName(AMX *amx, cell *params)
{
	if((int)params[1] > WEAPON_COLLISION) return 0;

	return set_amxstring(amx, params[2], pNetGame->GetWeaponName(params[1]), params[3]);
}

//----------------------------------------------------------------------------------

// native CreateVehicle(vehicletype, Float:x, Float:y, Float:z, Float:rotation, color1, color2, respawn_delay, addsiren=0)
// 0x4717e0
static cell AMX_NATIVE_CALL n_CreateVehicle(AMX *amx, cell *params)
{
	int iRespawnDelay = (int)params[8];
	if(iRespawnDelay != -1) iRespawnDelay *= 1000;
	int iVehicleType = (int)params[1];

	if(iVehicleType == TRAIN_FREIGHT_LOCO || iVehicleType == TRAIN_PASSENGER_LOCO) {
		logprintf("Only create trains with AddStaticVehicle/Ex");
		return 0;
	}

	int iNumParams = (int)params[0] / 4;

	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	VEHICLEID ret = pNetGame->GetVehiclePool()->New(iVehicleType, &vecPos, amx_ctof(params[5]),
		(int)params[6], (int)params[7], iRespawnDelay);

	if(ret && ret != INVALID_ID && iNumParams >= 9 && params[9]) {
		pNetGame->GetVehiclePool()->GetAt(ret)->AddSiren();
	}

	return ret;
}

//----------------------------------------------------------------------------------

// native DestroyVehicle(vehicleid)
// 0x4718b0
static cell AMX_NATIVE_CALL n_DestroyVehicle(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if (pVehiclePool->GetAt((VEHICLEID)params[1]))
	{
		pVehiclePool->Delete((VEHICLEID)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// 0x4718f0
static cell AMX_NATIVE_CALL n_GetVehiclePos(AMX *amx, cell *params)
{
	CVehicle* pVehicle = pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1]);

	if (pVehicle)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pVehicle->m_vecPos.X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(pVehicle->m_vecPos.Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(pVehicle->m_vecPos.Z);

		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------

// native SetVehiclePos(vehicleid, Float:x, Float:y, Float:z)
// 0x471980
static cell AMX_NATIVE_CALL n_SetVehiclePos(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool || !pPlayerPool) return 0;

	CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(pVehicle)
	{
		pVehicle->m_matWorld.pos.X = amx_ctof(params[2]);
		pVehicle->m_matWorld.pos.Y = amx_ctof(params[3]);
		pVehicle->m_matWorld.pos.Z = amx_ctof(params[4]);
		pVehicle->m_vecPos.X = pVehicle->m_matWorld.pos.X;
		pVehicle->m_vecPos.Y = pVehicle->m_matWorld.pos.Y;
		pVehicle->m_vecPos.Z = pVehicle->m_matWorld.pos.Z;

		int iLast = pPlayerPool->GetLastPlayerID();
		int x = 0;
		while(x <= iLast) {
			if(pPlayerPool->GetSlotState((PLAYERID)x)) {
				CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)x);
				if(pPlayer->IsVehicleStreamedIn(pVehicle->m_VehicleID)) {
					pVehicle->SetPosition((PLAYERID)x, pVehicle->m_matWorld.pos.X, pVehicle->m_matWorld.pos.Y, pVehicle->m_matWorld.pos.Z);
					if(pVehicle->m_DriverID == (PLAYERID)x) {
						pPlayer->SetExpectedPosition(pVehicle->m_matWorld.pos.X, pVehicle->m_matWorld.pos.Y, pVehicle->m_matWorld.pos.Z);
					}
				}
			}
			x++;
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native StartRecordingPlayerData(playerid, recordtype, recordname[])
// 0x471a80
static cell AMX_NATIVE_CALL n_StartRecordingPlayerData(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return 0;

	char *szName;
	amx_StrParam(amx, params[3], szName);
	pPlayer->StartRecording(params[2], szName);

	return 1;
}

//----------------------------------------------------------------------------------

// native StopRecordingPlayerData(playerid)
// 0x471b30
static cell AMX_NATIVE_CALL n_StopRecordingPlayerData(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return 0;

	pPlayer->StopRecording();

	return 1;
}

//----------------------------------------------------------------------------------

// native SendClientMessage(playerid, color, const message[])
// 0x471b70
static cell AMX_NATIVE_CALL n_SendClientMessage(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;

	if(pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		char* szMessage;
		amx_StrParam(amx, params[3], szMessage);
		if(!szMessage) szMessage = szEmptyString;

		pNetGame->SendClientMessage((PLAYERID)params[1], params[2], szMessage);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SendClientMessageToAll(color, const message[])
// 0x471c40
static cell AMX_NATIVE_CALL n_SendClientMessageToAll(AMX *amx, cell *params)
{
	char* szMessage;
	amx_StrParam(amx, params[2], szMessage);
	if(!szMessage) szMessage = szEmptyString;

	pNetGame->SendClientMessageToAll(params[1], szMessage);

	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerColor(playerid, color)
// 0x471cd0
static cell AMX_NATIVE_CALL n_SetPlayerColor(AMX *amx, cell *params)
{
	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(pPlayer) {
		pPlayer->SetPlayerColor(params[2]);
		return 1;
	}	

	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerColor(playerid)
// 0x471d10
static cell AMX_NATIVE_CALL n_GetPlayerColor(AMX *amx, cell *params)
{
	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(pPlayer) {
		return pPlayer->GetPlayerColor();
	}	

	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerVehicleID(playerid)
// 0x471d40
static cell AMX_NATIVE_CALL n_GetPlayerVehicleID(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer) return pPlayer->m_VehicleID;
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerSurfingVehicleID(playerid)
// 0x471d80
static cell AMX_NATIVE_CALL n_GetPlayerSurfingVehicleID(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return INVALID_ID;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return INVALID_ID;
	if(pPlayer->GetState() != PLAYER_STATE_ONFOOT) return INVALID_ID;

	VEHICLEID SurfID = pPlayer->m_ofSync.SurfVehicleId;
	if(!SurfID || SurfID >= MAX_VEHICLES) return INVALID_ID;

	return SurfID;
}

//----------------------------------------------------------------------------------

// native GetPlayerSurfingObjectID(playerid)
// 0x471dd0
static cell AMX_NATIVE_CALL n_GetPlayerSurfingObjectID(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return INVALID_ID;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return INVALID_ID;
	if(pPlayer->GetState() != PLAYER_STATE_ONFOOT) return INVALID_ID;

	// the objects come after the vehicles
	VEHICLEID SurfID = pPlayer->m_ofSync.SurfVehicleId;
	if(!SurfID || SurfID < MAX_VEHICLES || SurfID >= MAX_VEHICLES + MAX_OBJECTS) return INVALID_ID;

	return SurfID - MAX_VEHICLES;
}

//----------------------------------------------------------------------------------

// native GetPlayerVehicleSeat(playerid)
// 0x471e30
static cell AMX_NATIVE_CALL n_GetPlayerVehicleSeat(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (!pPlayer) return -1;
	if(pPlayer->GetState() != PLAYER_STATE_DRIVER && pPlayer->GetState() != PLAYER_STATE_PASSENGER) return -1;
	return pPlayer->m_byteSeatID;
}

//----------------------------------------------------------------------------------

// native SetPlayerCheckpoint(playerid, Float:x, Float:y, Float:z, Float:size)
// 0x471e80
static cell AMX_NATIVE_CALL n_SetPlayerCheckpoint(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		pPlayer->SetCheckpoint(amx_ctof(params[2]), amx_ctof(params[3]),
			amx_ctof(params[4]), amx_ctof(params[5]));

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native DisablePlayerCheckpoint(playerid)
// 0x471ed0
static cell AMX_NATIVE_CALL n_DisablePlayerCheckpoint(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		pPlayer->ToggleCheckpoint(FALSE);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsPlayerInCheckpoint(playerid)
// 0x471f10
static cell AMX_NATIVE_CALL n_IsPlayerInCheckpoint(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		return pPlayer->IsInCheckpoint();
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerRaceCheckpoint(playerid, tpye, Float:x, Float:y, Float:z, Float:nx, Float:ny, Float:nz, Float:size)
// 0x471f40
static cell AMX_NATIVE_CALL n_SetPlayerRaceCheckpoint(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		pPlayer->SetRaceCheckpoint(params[2], amx_ctof(params[3]),
			amx_ctof(params[4]), amx_ctof(params[5]), amx_ctof(params[6]),
			amx_ctof(params[7]), amx_ctof(params[8]), amx_ctof(params[9]));

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native DisablePlayerRaceCheckpoint(playerid)
// 0x471fa0
static cell AMX_NATIVE_CALL n_DisablePlayerRaceCheckpoint(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		pPlayer->ToggleRaceCheckpoint(FALSE);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsPlayerInRaceCheckpoint(playerid)
// 0x471fe0
static cell AMX_NATIVE_CALL n_IsPlayerInRaceCheckpoint(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		return pPlayer->IsInRaceCheckpoint();
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerInterior(playerid,interiorid)
// 0x472010
static cell AMX_NATIVE_CALL n_GetPlayerInterior(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		return pPlayer->m_iInteriorId;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerSpecialAction(playerid)
// 0x472040
static cell AMX_NATIVE_CALL n_GetPlayerSpecialAction(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		return (pPlayer && pPlayer->GetState() == PLAYER_STATE_ONFOOT) ? pPlayer->m_ofSync.byteSpecialAction : 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerCameraPos(playerid, &Float:x, &Float:y, &Float:z)
// 0x472090
static cell AMX_NATIVE_CALL n_GetPlayerCameraPos(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		cell* cptr;
		VECTOR vecPos;
		vecPos.X = pPlayer->m_aimSync.vecAimPos.X;
		vecPos.Y = pPlayer->m_aimSync.vecAimPos.Y;
		vecPos.Z = pPlayer->m_aimSync.vecAimPos.Z;

		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(vecPos.X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(vecPos.Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(vecPos.Z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerCameraFrontVector(playerid, &Float:x, &Float:y, &Float:z)
// 0x472160
static cell AMX_NATIVE_CALL n_GetPlayerCameraFrontVector(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		cell* cptr;
		VECTOR vecFront;
		vecFront.X = pPlayer->m_aimSync.vecAimf1.X;
		vecFront.Y = pPlayer->m_aimSync.vecAimf1.Y;
		vecFront.Z = pPlayer->m_aimSync.vecAimf1.Z;

		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(vecFront.X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(vecFront.Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(vecFront.Z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native EnablePlayerCameraTarget(playerid, enable)
// 0x472230
static cell AMX_NATIVE_CALL n_EnablePlayerCameraTarget(AMX *amx, cell *params)
{
	if(!pNetGame) return 0;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		if(params[2]) pPlayer->ToggleCameraTarget(TRUE);
		else pPlayer->ToggleCameraTarget(FALSE);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerCameraTargetObject(playerid)
// 0x4722a0
static cell AMX_NATIVE_CALL n_GetPlayerCameraTargetObject(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return INVALID_ID;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return INVALID_ID;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer) return pPlayer->m_CameraTargets.wObjectID;
	return INVALID_ID;
}

//----------------------------------------------------------------------------------

// native GetPlayerCameraTargetVehicle(playerid)
// 0x4722f0
static cell AMX_NATIVE_CALL n_GetPlayerCameraTargetVehicle(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return INVALID_ID;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return INVALID_ID;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer) return pPlayer->m_CameraTargets.VehicleID;
	return INVALID_ID;
}

//----------------------------------------------------------------------------------

// native GetPlayerCameraTargetPlayer(playerid)
// 0x472340
static cell AMX_NATIVE_CALL n_GetPlayerCameraTargetPlayer(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return INVALID_PLAYER_ID;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return INVALID_PLAYER_ID;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer) return pPlayer->m_CameraTargets.PlayerID;
	return INVALID_PLAYER_ID;
}

//----------------------------------------------------------------------------------

// native GetPlayerCameraTargetActor(playerid)
// 0x472390
static cell AMX_NATIVE_CALL n_GetPlayerCameraTargetActor(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return INVALID_ID;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return INVALID_ID;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer) return pPlayer->m_CameraTargets.wActorID;
	return INVALID_ID;
}

//----------------------------------------------------------------------------------

// native SetCameraBehindPlayer(playerid)
// 0x4723e0
static cell AMX_NATIVE_CALL n_SetCameraBehindPlayer(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	pNetGame->SendRPC(RPC_ScrSetCameraBehindPlayer, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native GetPlayerCameraMode(playerid)
// 0x4724a0
static cell AMX_NATIVE_CALL n_GetPlayerCameraMode(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return -1;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return -1;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer) return pPlayer->m_aimSync.byteCamMode;
	return -1;
}

//----------------------------------------------------------------------------------

// native Float:GetPlayerCameraAspectRatio(playerid)
// 0x4724f0
static cell AMX_NATIVE_CALL n_GetPlayerCameraAspectRatio(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	float fAspect = 0.0f;

	if(pPlayerPool && pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
		if(pPlayer) fAspect = (float)pPlayer->m_aimSync.byteAspectRatio / 255.0f + 1.0f;
	}
	return amx_ftoc(fAspect);
}

//----------------------------------------------------------------------------------

// native Float:GetPlayerCameraZoom(playerid)
// 0x472560
static cell AMX_NATIVE_CALL n_GetPlayerCameraZoom(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	float fZoom = 0.0f;

	if(pPlayerPool && pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
		if(pPlayer) {
			fZoom = (float)pPlayer->m_aimSync.byteCamExtZoom / 63.0f;
			fZoom = (35.0f * fZoom) + 35.0f;
		}
	}
	return amx_ftoc(fZoom);
}

//----------------------------------------------------------------------------------

// native ManualVehicleEngineAndLights()
// 0x4725d0
static cell AMX_NATIVE_CALL n_ManualVehicleEngineAndLights(AMX *amx, cell *params)
{
	if(pNetGame) pNetGame->m_bManualVehicleEngineAndLights = true;
	return 1;
}

//----------------------------------------------------------------------------------

// native SetVehicleParamsEx(vehicleid, engine, lights, alarm, doors, bonnet, boot, objective)
// 0x4725f0
static cell AMX_NATIVE_CALL n_SetVehicleParamsEx(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(pVehiclePool && pVehiclePool->GetSlotState((VEHICLEID)params[1]))
	{
		CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
		VEHICLE_PARAMS_EX Params = *pVehicle->GetParams();

		Params.cEngine = (char)params[2];
		Params.cLights = (char)params[3];
		Params.cAlarm = (char)params[4];
		Params.cDoors = (char)params[5];
		Params.cBonnet = (char)params[6];
		Params.cBoot = (char)params[7];
		Params.cObjective = (char)params[8];

		pVehicle->SetParams(&Params);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleParamsEx(vehicleid, &engine, &lights, &alarm, &doors, &bonnet, &boot, &objective)
// 0x4726b0
static cell AMX_NATIVE_CALL n_GetVehicleParamsEx(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(pVehiclePool && pVehiclePool->GetSlotState((VEHICLEID)params[1]))
	{
		VEHICLE_PARAMS_EX *pParams = pVehiclePool->GetAt((VEHICLEID)params[1])->GetParams();

		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = pParams->cEngine;
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = pParams->cLights;
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = pParams->cAlarm;
		amx_GetAddr(amx, params[5], &cptr);
		*cptr = pParams->cDoors;
		amx_GetAddr(amx, params[6], &cptr);
		*cptr = pParams->cBonnet;
		amx_GetAddr(amx, params[7], &cptr);
		*cptr = pParams->cBoot;
		amx_GetAddr(amx, params[8], &cptr);
		*cptr = pParams->cObjective;

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetVehicleParamsCarDoors(vehicleid, driver, passenger, backleft, backright)
// 0x4727d0
static cell AMX_NATIVE_CALL n_SetVehicleParamsCarDoors(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(pVehiclePool && pVehiclePool->GetSlotState((VEHICLEID)params[1]))
	{
		CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
		VEHICLE_PARAMS_EX Params = *pVehicle->GetParams();

		Params.cCarDoor[0] = (char)params[2];
		Params.cCarDoor[1] = (char)params[3];
		Params.cCarDoor[2] = (char)params[4];
		Params.cCarDoor[3] = (char)params[5];

		pVehicle->SetParams(&Params);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleParamsCarDoors(vehicleid, &driver, &passenger, &backleft, &backright)
// 0x472880
static cell AMX_NATIVE_CALL n_GetVehicleParamsCarDoors(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(pVehiclePool && pVehiclePool->GetSlotState((VEHICLEID)params[1]))
	{
		VEHICLE_PARAMS_EX *pParams = pVehiclePool->GetAt((VEHICLEID)params[1])->GetParams();

		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = pParams->cCarDoor[0];
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = pParams->cCarDoor[1];
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = pParams->cCarDoor[2];
		amx_GetAddr(amx, params[5], &cptr);
		*cptr = pParams->cCarDoor[3];

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetVehicleParamsCarWindows(vehicleid, driver, passenger, backleft, backright)
// 0x472950
static cell AMX_NATIVE_CALL n_SetVehicleParamsCarWindows(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(pVehiclePool && pVehiclePool->GetSlotState((VEHICLEID)params[1]))
	{
		CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
		VEHICLE_PARAMS_EX Params = *pVehicle->GetParams();

		Params.cCarWindow[0] = (char)params[2];
		Params.cCarWindow[1] = (char)params[3];
		Params.cCarWindow[2] = (char)params[4];
		Params.cCarWindow[3] = (char)params[5];

		pVehicle->SetParams(&Params);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleParamsCarWindows(vehicleid, &driver, &passenger, &backleft, &backright)
// 0x472a00
static cell AMX_NATIVE_CALL n_GetVehicleParamsCarWindows(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(pVehiclePool && pVehiclePool->GetSlotState((VEHICLEID)params[1]))
	{
		VEHICLE_PARAMS_EX *pParams = pVehiclePool->GetAt((VEHICLEID)params[1])->GetParams();

		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = pParams->cCarWindow[0];
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = pParams->cCarWindow[1];
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = pParams->cCarWindow[2];
		amx_GetAddr(amx, params[5], &cptr);
		*cptr = pParams->cCarWindow[3];

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// 0x472ad0
static cell AMX_NATIVE_CALL n_SetPlayerScore(AMX *amx, cell *params)
{	
	PLAYERID PlayerID = (PLAYERID)params[1];
	int iScore = (int)params[2];

	if(pNetGame->GetPlayerPool()->GetSlotState(PlayerID)) {
		pNetGame->GetPlayerPool()->SetPlayerScore(PlayerID,iScore);
		return 1;
	}

	return 0;
}

//----------------------------------------------------------------------------------

// 0x472b10
static cell AMX_NATIVE_CALL n_GetPlayerScore(AMX *amx, cell *params)
{	
	PLAYERID PlayerID = (PLAYERID)params[1];
	if (!pNetGame->GetPlayerPool()->GetSlotState(PlayerID)) return 0;

	return pNetGame->GetPlayerPool()->GetPlayerScore(PlayerID);
}

//----------------------------------------------------------------------------------

// 0x472b40
static cell AMX_NATIVE_CALL n_GetPlayerMoney(AMX *amx, cell *params)
{	
	PLAYERID PlayerID = (PLAYERID)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(pPlayerPool->GetSlotState(PlayerID)) {
		return pPlayerPool->GetPlayerMoney(PlayerID);
	}

	return 0;
}

//----------------------------------------------------------------------------------

// native ResetPlayerMoney(playerid)
// 0x472b70
static cell AMX_NATIVE_CALL n_ResetPlayerMoney(AMX *amx, cell *params)
{
	RakNet::BitStream bsParams;
	PLAYERID PlayerID = (PLAYERID)params[1];
	if (pNetGame->GetPlayerPool()->GetSlotState(PlayerID))
	{
		pNetGame->GetPlayerPool()->SetPlayerMoney(PlayerID, 0);
		pNetGame->SendRPC(RPC_ScrResetPlayerMoney, &bsParams, PlayerID, 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerAmmo(playerid)
// 0x472c50
static cell AMX_NATIVE_CALL n_GetPlayerAmmo(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState(PlayerID))
	{
		CPlayer *pPlayer = pPlayerPool->GetAt(PlayerID);
		int iSlot = pPlayer->GetWeaponSlot(pPlayer->m_byteCurrentWeapon);
		if(iSlot == -1) return 0;
		return (short)pPlayer->m_dwSlotAmmo[iSlot];
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerTargetPlayer(playerid)
// 0x472cb0
static cell AMX_NATIVE_CALL n_GetPlayerTargetPlayer(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool->GetSlotState(PlayerID))
	{
		return pPlayerPool->GetAt(PlayerID)->m_TargetPlayerID;
	}
	return INVALID_PLAYER_ID;
}

//----------------------------------------------------------------------------------

// native GetPlayerTargetActor(playerid)
// 0x472cf0
static cell AMX_NATIVE_CALL n_GetPlayerTargetActor(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool->GetSlotState(PlayerID))
	{
		return pPlayerPool->GetAt(PlayerID)->m_TargetActorID;
	}
	return INVALID_ID;
}

//----------------------------------------------------------------------------------

// native GetPlayerWeaponData(playerid, slot, &weapon, &ammo)
// 0x472d30
static cell AMX_NATIVE_CALL n_GetPlayerWeaponData(AMX *amx, cell *params)
{
	BYTE byteSlot = (BYTE)params[2];
	if(byteSlot >= 13) return 0;
	PLAYERID PlayerID = (PLAYERID)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState(PlayerID))
	{
	CPlayer *pPlayer = pPlayerPool->GetAt(PlayerID);
	cell* cptr;
	amx_GetAddr(amx, params[3], &cptr);
	*cptr = (cell)pPlayer->GetSlotWeapon(byteSlot);
	amx_GetAddr(amx, params[4], &cptr);
	*cptr = (cell)(short)pPlayer->GetSlotAmmo(byteSlot);
	return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// 0x472dd0
static cell AMX_NATIVE_CALL n_IsPlayerConnected(AMX *amx, cell *params)
{	
	PLAYERID PlayerID = (PLAYERID)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if (pPlayerPool->GetSlotState(PlayerID)) {
		return 1;
	}

	return 0;
}

//----------------------------------------------------------------------------------

// 0x472e00
static cell AMX_NATIVE_CALL n_GetPlayerState(AMX *amx, cell *params)
{	
	PLAYERID PlayerID = (PLAYERID)params[1];
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(PlayerID);

	if(pPlayer) {
		return pPlayer->GetState();
	}

	return PLAYER_STATE_NONE;
}

//----------------------------------------------------------------------------------

// native GetPlayerFacingAngle(playerid, &Float:Angle)
// 0x472e30
static cell AMX_NATIVE_CALL n_GetPlayerFacingAngle(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (pPlayer)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pPlayer->m_fRotation);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native ResetPlayerWeapons(playerid)
// 0x472e90
static cell AMX_NATIVE_CALL n_ResetPlayerWeapons(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	pNetGame->SendRPC(RPC_ScrResetPlayerWeapons, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetWorldTime(hour)
// 0x472f50
static cell AMX_NATIVE_CALL n_SetWorldTime(AMX *amx, cell *params)
{
	pNetGame->SetWorldTime((BYTE)params[1]);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerTime(playerid, hour, minute)
// 0x472f70
static cell AMX_NATIVE_CALL n_SetPlayerTime(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return 0;

	pPlayer->SetTime((BYTE)params[2], (BYTE)params[3]);
	return 1;
}

//----------------------------------------------------------------------------------

// 0x472fb0
static cell AMX_NATIVE_CALL n_GetPlayerTime(AMX *amx, cell *params)
{
	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);

	if (pPlayer)
	{
		int iTime;
		if (pPlayer->m_byteTime)
		{
			iTime = (int)pPlayer->m_fGameTime;
		}
		else
		{
			iTime = ((int)pNetGame->m_byteWorldTime) * 60;
		}

		cell* cptr;
			
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = (cell)(iTime / 60);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = (cell)(iTime % 60);

		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------

// 0x473050
static cell AMX_NATIVE_CALL n_TogglePlayerClock(AMX *amx, cell *params)
{	

	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return 0;	
	
	pPlayer->SetClock((BYTE)params[2]);
	return 1;
}

//----------------------------------------------------------------------------------

// native print(const string[])
// 0x473090
static cell AMX_NATIVE_CALL n_print(AMX *amx, cell *params)
{
	char* msg;
	amx_StrParam(amx, params[1], msg);
	logprintf("%s",msg);

	return 0;
}

//----------------------------------------------------------------------------------

// native printf(const format[], {Float,_}:...)
// 0x473110
static cell AMX_NATIVE_CALL n_printf(AMX *amx, cell *params)
{
	int len;
	logprintf("%s",format_amxstring(amx, params, 1, len));

	return 0;
}

//----------------------------------------------------------------------------------

// native format(output[], len, const format[], {Float,_}:...)
// 0x473140
static cell AMX_NATIVE_CALL n_format(AMX *amx, cell *params)
{
	int len;
	cell *cptr;

	amx_GetAddr(amx, params[1], &cptr);
	amx_SetString(cptr, format_amxstring(amx, params, 3, len), 0, 0, params[2]);

	return 1;
}

//----------------------------------------------------------------------------------

// native SetTimer(funcname[], interval, repeating)
// 0x473190
static cell AMX_NATIVE_CALL n_SetTimer(AMX *amx, cell *params)
{
	char* szFuncName;
	amx_StrParam(amx, params[1], szFuncName);
	return pNetGame->GetTimers()->New(szFuncName, params[2], params[3], amx);
}

//----------------------------------------------------------------------------------

// native KillTimer(timerid)
// 0x473210
static cell AMX_NATIVE_CALL n_KillTimer(AMX *amx, cell *params)
{
	pNetGame->GetTimers()->Kill(params[1]);

	return 1;
}

//----------------------------------------------------------------------------------

// native GetTickCount()
// 0x473230
static cell AMX_NATIVE_CALL n_GetTickCount(AMX *amx, cell *params)
{
	return (cell)pNetGame->GetTime();
}

//----------------------------------------------------------------------------------

// native GetMaxPlayers()
// 0x473240
static cell AMX_NATIVE_CALL n_GetMaxPlayers(AMX *amx, cell *params)
{
	return pConsole->GetIntVariable("maxplayers");
}

//----------------------------------------------------------------------------------

// native LimitGlobalChatRadius(Float:chat_radius)
// 0x473260
static cell AMX_NATIVE_CALL n_LimitGlobalChatRadius(AMX *amx, cell *params)
{
	float fRadius = amx_ctof(params[1]);
	pNetGame->m_bLimitGlobalChatRadius = true;
	pNetGame->m_fGlobalChatRadius = fRadius;
	return 1;
}

//----------------------------------------------------------------------------------

// native LimitPlayerMarkerRadius(Float:marker_radius)
// 0x473280
static cell AMX_NATIVE_CALL n_LimitPlayerMarkerRadius(AMX *amx, cell *params)
{
	float fRadius = amx_ctof(params[1]);
	pNetGame->m_bLimitPlayerMarkers = true;
	pNetGame->m_fPlayerMarkerRadius = fRadius;
	return 1;
}

//----------------------------------------------------------------------------------

// native GetVehicleZAngle(vehicleid, &Float:z_angle)
// 0x4732a0
static cell AMX_NATIVE_CALL n_GetVehicleZAngle(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	CVehicle* pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(pVehicle)
	{

	cell* cptr;
	amx_GetAddr(amx, params[2], &cptr);

	// never moved
	if(pVehicle->m_matWorld.up.X == 0.0f && pVehicle->m_matWorld.up.Y == 0.0f) {
		*cptr = amx_ftoc(pVehicle->m_SpawnInfo.fRotation);
		return 1;
	}

	float fZAngle = atan2(-pVehicle->m_matWorld.up.X, pVehicle->m_matWorld.up.Y) * DEGREES_PER_RADIAN;

	// Bound it to [0, 360)
	if(fZAngle < 0.0f) fZAngle += 360.0f;
	else if(fZAngle >= 360.0f) fZAngle -= 360.0f;

	*cptr = amx_ftoc(fZAngle);
	return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleRotationQuat(vehicleid, &Float:w, &Float:x, &Float:y, &Float:z)
// 0x473390
static cell AMX_NATIVE_CALL n_GetVehicleRotationQuat(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	CVehicle* pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if (pVehicle)
	{
		cell* cptr;
		QUATERNION quat;
		MatrixToQuaternion(&pVehicle->m_matWorld, &quat);

		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(quat.w);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(quat.x);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(quat.y);
		amx_GetAddr(amx, params[5], &cptr);
		*cptr = amx_ftoc(quat.z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native ShowNameTags(show)
// 0x473460
static cell AMX_NATIVE_CALL n_ShowNameTags(AMX *amx, cell *params)
{	
	pNetGame->m_bShowNameTags = (bool)params[1];
	return 1;
}

//----------------------------------------------------------------------------------

// native ShowPlayerMarkers(mode)
// 0x473480
static cell AMX_NATIVE_CALL n_ShowPlayerMarkers(AMX *amx, cell *params)
{
	pNetGame->m_iShowPlayerMarkers = params[1];
	return 1;
}

//----------------------------------------------------------------------------------

// native AllowInteriorWeapons(allow)
// 0x4734a0
static cell AMX_NATIVE_CALL n_AllowInteriorWeapons(AMX *amx, cell *params)
{
	pNetGame->m_bAllowWeapons = (bool)params[1];
	return 1;
}

//----------------------------------------------------------------------------------

// native UsePlayerPedAnims()
// 0x4734c0
static cell AMX_NATIVE_CALL n_UsePlayerPedAnims(AMX *amx, cell *params)
{
	pNetGame->m_bUseCJWalk = TRUE;
	return 1;
}

//----------------------------------------------------------------------------------

// native GetPlayerIP(playerid, const ip[], len)
// 0x4734d0
static cell AMX_NATIVE_CALL n_GetPlayerIp(AMX *amx, cell *params)
{
	
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) {
		RakServerInterface* pRak = pNetGame->GetRakServer();
		PlayerID Player = pRak->GetPlayerIDFromIndex(params[1]);

		in_addr in;
		in.s_addr = Player.binaryAddress;
		return set_amxstring(amx, params[2], inet_ntoa(in), params[3]);
	} else { return -1; }
}

//----------------------------------------------------------------------------------

// native GetPlayerPing(playerid)
// 0x473540
static cell AMX_NATIVE_CALL n_GetPlayerPing(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		RakServerInterface *pRak = pNetGame->GetRakServer();
		PlayerID Player = pRak->GetPlayerIDFromIndex(params[1]);
		return pRak->GetLastPing(Player);
	}
	return -1;
}

//----------------------------------------------------------------------------------

// native GetPlayerNetworkStats(playerid, retstr[], retstr_size)
// 0x4735b0
static cell AMX_NATIVE_CALL n_GetPlayerNetworkStats(AMX *amx, cell *params)
{
	char szStats[4096+1];
	memset(szStats,0,sizeof(szStats));

	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	RakNetStatisticsStruct *pStats = pRak->GetStatistics(Player);
	RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(Player);

	if(pRemote) {
		sprintf(szStats,"Network Active: %d\nNetwork State: %d\n",pRemote->isActive,pRemote->connectMode);
	} else {
		sprintf(szStats,"Network Active: 0\nNetwork State: 0\n");
	}

	if(pStats) StatisticsToString(pStats,szStats+strlen(szStats),1);

	cell *cptr;
	amx_GetAddr(amx, params[2], &cptr);
	amx_SetString(cptr, szStats, 0, 0, params[3]);

	return 1;
}

//----------------------------------------------------------------------------------

// native GetServerTickRate()
// 0x4736d0
static cell AMX_NATIVE_CALL n_GetServerTickRate(AMX *amx, cell *params)
{
	return pNetGame->m_iTicksPerSecond;
}

//----------------------------------------------------------------------------------

// native NetStats_GetConnectedTime(playerid)
// 0x4736e0
static cell AMX_NATIVE_CALL n_NetStats_GetConnectedTime(AMX *amx, cell *params)
{
	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(Player);
	if(pRemote)
	{
		RakNetStatisticsStruct *pStats = &pRemote->reliabilityLayer.statistics;
		if(pStats) return RakNet::GetTime() - pStats->connectionStartTime;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native NetStats_MessagesReceived(playerid)
// 0x473750
static cell AMX_NATIVE_CALL n_NetStats_MessagesReceived(AMX *amx, cell *params)
{
	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(Player);
	if(pRemote)
	{
		RakNetStatisticsStruct *pStats = &pRemote->reliabilityLayer.statistics;
		if(pStats) return pStats->duplicateMessagesReceived + pStats->invalidMessagesReceived + pStats->messagesReceived;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native NetStats_BytesReceived(playerid)
// 0x4737d0
static cell AMX_NATIVE_CALL n_NetStats_BytesReceived(AMX *amx, cell *params)
{
	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(Player);
	if(pRemote)
	{
		RakNetStatisticsStruct *pStats = &pRemote->reliabilityLayer.statistics;
		if(pStats) return (cell)BITS_TO_BYTES(pStats->bitsReceived + pStats->bitsWithBadCRCReceived);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native NetStats_MessagesSent(playerid)
// 0x473860
static cell AMX_NATIVE_CALL n_NetStats_MessagesSent(AMX *amx, cell *params)
{
	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(Player);
	if(pRemote)
	{
		RakNetStatisticsStruct *pStats = &pRemote->reliabilityLayer.statistics;
		if(pStats) return pStats->messagesSent[SYSTEM_PRIORITY] + pStats->messagesSent[HIGH_PRIORITY] +
		pStats->messagesSent[MEDIUM_PRIORITY] + pStats->messagesSent[LOW_PRIORITY];
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native NetStats_BytesSent(playerid)
// 0x4738d0
static cell AMX_NATIVE_CALL n_NetStats_BytesSent(AMX *amx, cell *params)
{
	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(Player);
	if(pRemote)
	{
		RakNetStatisticsStruct *pStats = &pRemote->reliabilityLayer.statistics;
		if(pStats) return (cell)BITS_TO_BYTES(pStats->totalBitsSent);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native NetStats_MessagesRecvPerSecond(playerid)
// 0x473950
static cell AMX_NATIVE_CALL n_NetStats_MessagesRecvPerSecond(AMX *amx, cell *params)
{
	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(Player);
	if(pRemote)
	{
		RakNetStatisticsStruct *pStats = &pRemote->reliabilityLayer.statistics;
		if(pStats) return pStats->field_118;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native Float:NetStats_PacketLossPercent(playerid)
// 0x4739b0
static cell AMX_NATIVE_CALL n_NetStats_PacketLossPercent(AMX *amx, cell *params)
{
	float fPacketLoss = 0.0f;

	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(Player);
	if(pRemote) {
		RakNetStatisticsStruct *pStats = &pRemote->reliabilityLayer.statistics;
		if(pStats) fPacketLoss = 100.0f * (float)pStats->messagesTotalBitsResent / (float)pStats->totalBitsSent;
	}
	return amx_ftoc(fPacketLoss);
}

//----------------------------------------------------------------------------------

// native NetStats_ConnectionStatus(playerid)
// 0x473a90
static cell AMX_NATIVE_CALL n_NetStats_ConnectionStatus(AMX *amx, cell *params)
{
	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	RakPeer::RemoteSystemStruct *pRemote = pRak->GetRemoteSystemFromPlayerID(Player);
	if(pRemote) return pRemote->connectMode;
	return -1;
}

//----------------------------------------------------------------------------------

// native NetStats_GetIpPort(playerid, ip_port[], ip_port_len)
// 0x473af0
static cell AMX_NATIVE_CALL n_NetStats_GetIpPort(AMX *amx, cell *params)
{
	RakServerInterface *pRak = pNetGame->GetRakServer();
	PlayerID Player = pRak->GetPlayerIDFromIndexAnyState(params[1]);
	if(pRak->GetRemoteSystemFromPlayerID(Player)) return set_amxstring(amx, params[2], Player.ToString(), params[3]);
	return 0;
}

//----------------------------------------------------------------------------------

// native GetNetworkStats(retstr[], retstr_size)
// 0x473b70
static cell AMX_NATIVE_CALL n_GetNetworkStats(AMX *amx, cell *params)
{
	char szStats[4096+1];
	memset(szStats,0,sizeof(szStats));

	sprintf(szStats,"Server Ticks: %u\n",pNetGame->m_iTicksPerSecond);

	RakNetStatisticsStruct *pStats = pNetGame->GetRakServer()->GetStatistics(UNASSIGNED_PLAYER_ID);
	if(!pStats) return 0;

	StatisticsToString(pStats,szStats+strlen(szStats),1);

	cell *cptr;
	amx_GetAddr(amx, params[1], &cptr);
	amx_SetString(cptr, szStats, 0, 0, params[2]);

	return 1;
}

//----------------------------------------------------------------------------------

// native GetPlayerWeapon(playerid)
// 0x473c40
static cell AMX_NATIVE_CALL n_GetPlayerWeapon(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return -1;

	return pPlayer->GetCurrentWeapon();
}

//----------------------------------------------------------------------------------

// native SetTimerEx(funcname[], interval, repeating, parameter)
// 0x473c80
static cell AMX_NATIVE_CALL n_SetTimerEx(AMX *amx, cell *params)
{
	if (params[0] < 4 * sizeof (cell))
	{
		logprintf("SCRIPT: Bad parameter count (%d < 4): ", params[0]);
		return 0;
	}
	else if (params[0] > 260 * sizeof (cell))
	{
		logprintf("SCRIPT: Bad parameter count (%d > 260): ", params[0]);
		return 0;
	}

	char* szFuncName;
	amx_StrParam(amx, params[1], szFuncName);
	return pNetGame->GetTimers()->NewEx(szFuncName, params[2], params[3], params, amx);
}

//----------------------------------------------------------------------------------

// native SendRconCommand(command[])
// 0x473d50
static cell AMX_NATIVE_CALL n_SendRconCommand(AMX *amx, cell *params)
{
	char* szCommand;
	amx_StrParam(amx, params[1], szCommand);
	pConsole->Execute(szCommand);

	return 1;
}

//----------------------------------------------------------------------------------

// native GetPlayerArmour(playerid, &Float:armour)
// 0x473dd0
static cell AMX_NATIVE_CALL n_GetPlayerArmour(AMX *amx, cell *params)
{
	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);

	if (pPlayer)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pPlayer->m_fArmour);

		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------

// native GetPlayerKeys(playerid, &keys, &updown, &leftright)
// 0x473e30
static cell AMX_NATIVE_CALL n_GetPlayerKeys(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);

	if (pPlayer)
	{
		int iState = pPlayer->GetState();
		if(	iState != PLAYER_STATE_ONFOOT && iState != PLAYER_STATE_DRIVER &&
			iState != PLAYER_STATE_PASSENGER && iState != PLAYER_STATE_SPECTATING ) return 0;

		cell *cptr;
		cell cKeys = pPlayer->m_dwKeys;
		cell cUpDown = (short)pPlayer->m_udAnalog;
		cell cLeftRight = (short)pPlayer->m_lrAnalog;

		amx_GetAddr(amx, params[2], &cptr);
		*cptr = cKeys;
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = cUpDown;
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = cLeftRight;

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native EnableTirePopping(enable)
// 0x473ef0
static cell AMX_NATIVE_CALL n_EnableTirePopping(AMX *amx, cell *params)
{
	logprintf("EnableTirePopping() function is removed.");
	return 1;
}

//----------------------------------------------------------------------------------

// native EnableVehicleFriendlyFire()
// 0x473f10
static cell AMX_NATIVE_CALL n_EnableVehicleFriendlyFire(AMX *amx, cell *params)
{
	pNetGame->m_bVehicleFriendlyFire = TRUE;
	return 1;
}

//----------------------------------------------------------------------------------

// native SetWeather(weatherid)
// 0x473f20
static cell AMX_NATIVE_CALL n_SetWeather(AMX *amx, cell *params)
{
	pNetGame->SetWeather((BYTE)params[1]);
	return 1;
}

//----------------------------------------------------------------------------------

// native Float:VectorSize(Float:x, Float:y, Float:z)
// 0x473f40
static cell AMX_NATIVE_CALL n_VectorSize(AMX *amx, cell *params)
{
	VECTOR vec;
	vec.X = amx_ctof(params[1]);
	vec.Y = amx_ctof(params[2]);
	vec.Z = amx_ctof(params[3]);

	float fSize = VectorMagnitude(&vec);
	return amx_ftoc(fSize);
}

//----------------------------------------------------------------------------------

// 0x473f70
static cell AMX_NATIVE_CALL n_asin(AMX *amx, cell *params)
{
	float fResult = (float)asin(amx_ctof(params[1])) * DEGREES_PER_RADIAN;
	return amx_ftoc(fResult);
}

//----------------------------------------------------------------------------------

// 0x473f90
static cell AMX_NATIVE_CALL n_acos(AMX *amx, cell *params)
{
	float fResult = (float)acos(amx_ctof(params[1])) * DEGREES_PER_RADIAN;
	return amx_ftoc(fResult);
}

//----------------------------------------------------------------------------------

// 0x473fb0
static cell AMX_NATIVE_CALL n_atan(AMX *amx, cell *params)
{
	float fResult = (float)atan(amx_ctof(params[1])) * DEGREES_PER_RADIAN;
	return amx_ftoc(fResult);
}

//----------------------------------------------------------------------------------

// 0x473fd0
static cell AMX_NATIVE_CALL n_atan2(AMX *amx, cell *params)
{
	float fResult = (float)atan2(amx_ctof(params[1]), amx_ctof(params[2])) * DEGREES_PER_RADIAN;
	return amx_ftoc(fResult);
}

//----------------------------------------------------------------------------------

// native SHA256_PassHash(password[], salt[], ret_hash[], ret_hash_len)
// 0x473ff0
static cell AMX_NATIVE_CALL n_SHA256_PassHash(AMX *amx, cell *params)
{
	char *szPassword;
	char *szSalt;
	char szHash[65];

	amx_StrParam(amx, params[1], szPassword);
	amx_StrParam(amx, params[2], szSalt);
	if(!szPassword) szPassword = szEmptyString;
	if(!szSalt) szSalt = szEmptyString;

	GetSHA256Hash(szPassword, szSalt, szHash, sizeof(szHash));

	return set_amxstring(amx, params[3], szHash, params[4]);
}

//----------------------------------------------------------------------------------

// native SetGravity(Float:gravity)
// 0x4740f0
static cell AMX_NATIVE_CALL n_SetGravity(AMX *amx, cell *params)
{
	pNetGame->SetGravity(amx_ctof(params[1]));
	return 1;
}

//----------------------------------------------------------------------------------

// native SetVehicleHealth(vehicleid, Float:health)
// 0x474110
static cell AMX_NATIVE_CALL n_SetVehicleHealth(AMX *amx, cell *params)
{
	CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1]);
	if (pVehicle)
	{
		pVehicle->SetHealth(amx_ctof(params[2]));
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsValidVehicle(vehicleid)
// 0x474150
static cell AMX_NATIVE_CALL n_IsValidVehicle(AMX *amx, cell *params)
{
	if(pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1])) return 1;
	return 0;
}

//----------------------------------------------------------------------------------

// 0x474180
static cell AMX_NATIVE_CALL n_GetVehicleHealth(AMX *amx, cell *params)
{
	CVehicle* Vehicle = pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1]);

	if (Vehicle)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(Vehicle->m_fHealth);

		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------

// native GetPlayerAnimationIndex(playerid)
// 0x4741e0
static cell AMX_NATIVE_CALL n_GetPlayerAnimationIndex(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer->GetState() == PLAYER_STATE_ONFOOT) {
		int iAnimation = pPlayer->m_ofSync.dwAnimation;
		if(iAnimation) return (short)iAnimation;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetAnimationName(index, animlib[], len1, animname[], len2)
// 0x474240
static cell AMX_NATIVE_CALL n_GetAnimationName(AMX *amx, cell *params)
{
	char *szAnimation = GameGetAnimationName((short)params[1]);
	char szAnimName[32];
	char szAnimLib[32];

	memset(szAnimLib,0,sizeof(szAnimLib));
	memset(szAnimName,0,sizeof(szAnimName));

	if(szAnimation)
	{
		char *szSeparator = strchr(szAnimation,':');
		if(szSeparator)
		{
			strncpy(szAnimLib,szAnimation,szSeparator - szAnimation);
			strcpy(szAnimName,szSeparator + 1);
			set_amxstring(amx, params[2], szAnimLib, params[3]);
			set_amxstring(amx, params[4], szAnimName, params[5]);
			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native AllowPlayerTeleport(playerid, allow)
// 0x474320
static cell AMX_NATIVE_CALL n_AllowPlayerTeleport(AMX *amx, cell *params)
{
	logprintf("AllowPlayerTeleport() : function is deprecated. Please see OnPlayerClickMap()");
	return 1;
}

//----------------------------------------------------------------------------------

// native AllowAdminTeleport(allow)
// 0x474340
static cell AMX_NATIVE_CALL n_AllowAdminTeleport(AMX *amx, cell *params)
{
	logprintf("AllowAdminTeleport() : function is deprecated. Please see OnPlayerClickMap()");
	return 1;
}

//----------------------------------------------------------------------------------

// native IsTrailerAttachedToVehicle(vehicleid)
// 0x474360
static cell AMX_NATIVE_CALL n_IsTrailerAttachedToVehicle(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;
	if(!pVehiclePool->GetSlotState((VEHICLEID)params[1])) return 0;

	CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(pVehicle && pVehicle->m_TrailerID && pVehicle->m_TrailerID != INVALID_ID) return 1;
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleTrailer(vehicleid)
// 0x4743c0
static cell AMX_NATIVE_CALL n_GetVehicleTrailer(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;
	if(!pVehiclePool->GetSlotState((VEHICLEID)params[1])) return 0;

	CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(pVehicle && pVehicle->m_TrailerID && pVehicle->m_TrailerID != INVALID_ID) return pVehicle->m_TrailerID;
	return 0;
}

//----------------------------------------------------------------------------------

// native CallRemoteFunction(functionname[], paramlist[], parameters...)
// 0x474420
static cell AMX_NATIVE_CALL n_CallRemoteFunction(AMX *amx, cell *params)
{
	if (params[0] < 2 * sizeof (cell))
	{
		logprintf("SCRIPT: Bad parameter count (%d < 2): ", params[0]);
		return 0;
	}
	else if (params[0] > 258 * sizeof (cell))
	{
		logprintf("SCRIPT: Bad parameter count (%d > 258): ", params[0]);
		return 0;
	}
	int iLength;
	char* szFuncName; //[32];
	char* szParamList; //[16];
	AMX *amxFile;
	bool bFound = false;
	
	amx_StrParam(amx, params[1], szFuncName);
	amx_StrParam(amx, params[2], szParamList);
	if (szParamList == NULL) iLength = 0;
	else iLength = strlen(szParamList);
	
	int idx, i, j;
	cell ret = 0;
	
	for (i = -1; i < MAX_FILTER_SCRIPTS; i++)
	{
		//printf("hi 3: %d\n", i);
		if (i == -1)
		{
			CGameMode* pGameMode = pNetGame->GetGameMode();
			if (pGameMode != NULL && pGameMode->IsInitialised())
			{
				amxFile = pGameMode->GetGameModePointer();
			}
			else
			{
				amxFile = NULL;
			}
		}
		else
		{
			CFilterScripts * pFilterScripts = pNetGame->GetFilterScripts();
			if (pFilterScripts != NULL)
			{
				amxFile = pFilterScripts->GetFilterScript(i);
			}
			else
			{
				amxFile = NULL;
			}
		}
		if (amxFile != NULL)
		{
			if (!amx_FindPublic(amxFile, szFuncName, &idx))
			{
				cell amx_addr[256]; // = NULL, *phys_addr[16];
				j = iLength;
				int iOff = 3, numstr;
				for (numstr = 0; numstr < 16; numstr++)
				{
					amx_addr[numstr] = NULL;
				}
				numstr = 0;
				while (j)
				{
					j--;
					if (*(szParamList + j) == 'a')
					{
						cell *paddr; //, *amx_addr;
						int numcells = *get_amxaddr(amx, params[j + iOff + 1]);
						if (amx_Allot(amxFile, numcells, &amx_addr[numstr], &paddr) == AMX_ERR_NONE)
						{
							memcpy(paddr, get_amxaddr(amx, params[j + iOff]), numcells * sizeof (cell));
							amx_Push(amxFile, amx_addr[numstr]);
							numstr++;
						} /* if */
						//iOff++;
					}
					else if (*(szParamList + j) == 's')
					{
						char* szParamText;
						
						//amx_StrParam(amx, *get_amxaddr(amx, params[j + iOff]), szParamText);
						//printf("source 1");
						amx_StrParam(amx, params[j + iOff], szParamText);
						//printf("source 2");
						if (szParamText != NULL && strlen(szParamText) > 0)
						{
							//printf("source 3");
							//printf("%s", szParamText);
							amx_PushString(amxFile, &amx_addr[numstr], NULL, szParamText, 0, 0);
							numstr++;
						}
						else
						{
							//printf("source 4");
							//amx_Push(amxFile, *get_amxaddr(amx, params[j + iOff]));
							*szParamText = 1;
							*(szParamText + 1) = 0;
							amx_PushString(amxFile, &amx_addr[numstr], NULL, szParamText, 0, 0);
						}
					}
					else
					{
						amx_Push(amxFile, *get_amxaddr(amx, params[j + iOff]));
					}
				}
				amx_Exec(amxFile, &ret, idx);
				while (numstr)
				{
					numstr--;
					amx_Release(amxFile, amx_addr[numstr]);
				}
			}
		}
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// native CallLocalFunction(functionname[], paramlist[], parameters...)
// 0x4747d0
static cell AMX_NATIVE_CALL n_CallLocalFunction(AMX *amx, cell *params)
{
	if (params[0] < 2 * sizeof (cell))
	{
		logprintf("SCRIPT: Bad parameter count (%d < 2): ", params[0]);
		return 0;
	}
	else if (params[0] > 258 * sizeof (cell))
	{
		logprintf("SCRIPT: Bad parameter count (%d > 258): ", params[0]);
		return 0;
	}
	int iLength;
	char* szFuncName; //[32];
	char* szParamList; //[16];
	bool bFound = false;
	
	amx_StrParam(amx, params[1], szFuncName);
	amx_StrParam(amx, params[2], szParamList);
	if (szParamList == NULL) iLength = 0;
	else iLength = strlen(szParamList);
	
	int idx, j;
	cell ret = 0;
	
	if (!amx_FindPublic(amx, szFuncName, &idx))
	{
		cell amx_addr[256];
		j = iLength;
		int numstr, iOff = 3; // Count, func, map
		for (numstr = 0; numstr < 16; numstr++)
		{
			amx_addr[numstr] = NULL;
		}
		numstr = 0;
		while (j)
		{
			j--;
			if (*(szParamList + j) == 'a')
			{
				cell *paddr;
				int numcells = *get_amxaddr(amx, params[j + iOff + 1]);
				if (amx_Allot(amx, numcells, &amx_addr[numstr], &paddr) == AMX_ERR_NONE)
				{
					memcpy(paddr, get_amxaddr(amx, params[j + iOff]), numcells * sizeof (cell));
					amx_Push(amx, amx_addr[numstr]);
					numstr++;
				}
			}
			else if (*(szParamList + j) == 's')
			{
				char* szParamText;
				
				amx_StrParam(amx, params[j + iOff], szParamText);
				if (szParamText != NULL && strlen(szParamText) > 0)
				{
					amx_PushString(amx, &amx_addr[numstr], NULL, szParamText, 0, 0);
					numstr++;
				}
				else
				{
					*szParamText = 1;
					*(szParamText + 1) = 0;
					amx_PushString(amx, &amx_addr[numstr], NULL, szParamText, 0, 0);
				}
			}
			else
			{
				amx_Push(amx, *get_amxaddr(amx, params[j + iOff]));
			}
		}
		amx_Exec(amx, &ret, idx);
		while (numstr)
		{
			numstr--;
			amx_Release(amx, amx_addr[numstr]);
		}
	}
	return (int)ret;
}

//----------------------------------------------------------------------------------

// native SetDeathDropAmount(amount)
// 0x474b10
static cell AMX_NATIVE_CALL n_SetDeathDropAmount(AMX *amx, cell *params)
{
	pNetGame->m_iDeathDropMoney = params[1];
	return 1;
}

//----------------------------------------------------------------------------------

// 0x474b30
static cell AMX_NATIVE_CALL n_GetGravity(AMX *amx, cell *params)
{
	return amx_ftoc(pNetGame->m_fGravity);
}

//----------------------------------------------------------------------------------

// native CreateObject(modelid, Float:X, Float:Y, Float:Z, Float:rX, Float:rY, Float:rZ, Float:DrawDistance=0.0)
// 0x474b40
static cell AMX_NATIVE_CALL n_CreateObject(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	VECTOR vecPos;
	VECTOR vecRot;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);
	vecRot.X = amx_ctof(params[5]);
	vecRot.Y = amx_ctof(params[6]);
	vecRot.Z = amx_ctof(params[7]);

	float fDrawDistance = amx_ctof(params[8]);

	WORD wObjectID = pObjectPool->New((int)params[1], &vecPos, &vecRot, fDrawDistance);

	if(wObjectID != INVALID_ID) {
		CObject *pObject = pNetGame->GetObjectPool()->GetAt(wObjectID);
		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(!pObject || !pPlayerPool) return 0;

		int iLast = pPlayerPool->GetLastPlayerID();
		int i = 0;
		while(i <= iLast) {
			if(pPlayerPool->GetSlotState(i)) pObject->SpawnForPlayer(i);
			i++;
		}
	}
	return wObjectID;
}

//----------------------------------------------------------------------------------

// native AttachObjectToVehicle(objectid, vehicleid, Float:OffsetX, Float:OffsetY, Float:OffsetZ, Float:RotX, Float:RotY, Float:RotZ)
// 0x474c20
static cell AMX_NATIVE_CALL n_AttachObjectToVehicle(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	VEHICLEID VehicleID = (VEHICLEID)params[2];

	VECTOR vecOffset;
	VECTOR vecRotation;
	vecOffset.X = amx_ctof(params[3]);
	vecOffset.Y = amx_ctof(params[4]);
	vecOffset.Z = amx_ctof(params[5]);
	vecRotation.X = amx_ctof(params[6]);
	vecRotation.Y = amx_ctof(params[7]);
	vecRotation.Z = amx_ctof(params[8]);

	CObject *pObject = pObjectPool->GetAt((WORD)params[1]);
	if(pObject)
	{
		pObject->AttachToVehicle(VehicleID, &vecOffset, &vecRotation);

		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(!pPlayerPool) return 0;

		int iLast = pPlayerPool->GetLastPlayerID();
		int i = 0;
		while(i <= iLast) {
			if(pPlayerPool->GetSlotState(i)) pObject->SpawnForPlayer(i);
			i++;
		}

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native AttachPlayerObjectToVehicle(playerid, objectid, vehicleid, Float:OffsetX, Float:OffsetY, Float:OffsetZ, Float:RotX, Float:RotY, Float:RotZ)
// 0x474cf0
static cell AMX_NATIVE_CALL n_AttachPlayerObjectToVehicle(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	PLAYERID PlayerID = (PLAYERID)params[1];
	WORD wObjectID = (WORD)params[2];
	VEHICLEID VehicleID = (VEHICLEID)params[3];

	VECTOR vecOffset;
	VECTOR vecRotation;
	vecOffset.X = amx_ctof(params[4]);
	vecOffset.Y = amx_ctof(params[5]);
	vecOffset.Z = amx_ctof(params[6]);
	vecRotation.X = amx_ctof(params[7]);
	vecRotation.Y = amx_ctof(params[8]);
	vecRotation.Z = amx_ctof(params[9]);

	CObject *pObject = pObjectPool->GetAtIndividual(PlayerID, wObjectID);
	if(pObject)
	{
		pObject->AttachToVehicle(VehicleID, &vecOffset, &vecRotation);
		pObject->SpawnForPlayer(PlayerID);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native AttachObjectToObject(objectid, attachtoid, Float:OffsetX, Float:OffsetY, Float:OffsetZ, Float:RotX, Float:RotY, Float:RotZ, SyncRotation = 1)
// 0x474da0
static cell AMX_NATIVE_CALL n_AttachObjectToObject(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	WORD wAttachID = (WORD)params[2];

	VECTOR vecOffset;
	VECTOR vecRotation;
	vecOffset.X = amx_ctof(params[3]);
	vecOffset.Y = amx_ctof(params[4]);
	vecOffset.Z = amx_ctof(params[5]);
	vecRotation.X = amx_ctof(params[6]);
	vecRotation.Y = amx_ctof(params[7]);
	vecRotation.Z = amx_ctof(params[8]);

	BYTE byteSyncRotation = (BYTE)params[9];

	CObject *pObject = pObjectPool->GetAt((WORD)params[1]);
	if(pObject)
	{
		pObject->AttachToObject(wAttachID, &vecOffset, &vecRotation, byteSyncRotation);

		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(!pPlayerPool) return 0;

		int iLast = pPlayerPool->GetLastPlayerID();
		int i = 0;
		while(i <= iLast) {
			if(pPlayerPool->GetSlotState(i)) pObject->SpawnForPlayer(i);
			i++;
		}

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetObjectMaterial(objectid, materialindex, modelid, txdname[], texturename[], materialcolor=0)
// 0x474e80
static cell AMX_NATIVE_CALL n_SetObjectMaterial(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	WORD wObjectID = (WORD)params[1];
	BYTE byteSlot = (BYTE)params[2];
	WORD wModel = (WORD)params[3];
	char *szTxdName;
	char *szTextureName;
	DWORD dwColor = (DWORD)params[6];

	amx_StrParam(amx, params[4], szTxdName);
	if(!szTxdName) szTxdName = szEmptyString;
	amx_StrParam(amx, params[5], szTextureName);
	if(!szTextureName) szTextureName = szEmptyString;

	CObject *pObject = pObjectPool->GetAt(wObjectID);

	if(!szTxdName || !strlen(szTxdName) || strlen(szTxdName) > 32) return 0;
	if(!szTextureName || !strlen(szTextureName) || strlen(szTextureName) > 32) return 0;
	if(!pObject) return 0;

	pObject->SetMaterial(byteSlot, wModel, szTxdName, szTextureName, ARGB_TO_ABGR(dwColor));

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;

	int iLast = pPlayerPool->GetLastPlayerID();
	int i = 0;
	while(i <= iLast) {
		if(pPlayerPool->GetSlotState(i)) pObject->SpawnForPlayer(i);
		i++;
	}

	return 1;
}

//----------------------------------------------------------------------------------

// native SetObjectMaterialText(objectid, text[], materialindex = 0, materialsize = OBJECT_MATERIAL_SIZE_256x128, fontface[] = "Arial", fontsize = 24, bold = 1, fontcolor = 0xFFFFFFFF, backcolor = 0, textalignment = 0)
// 0x475080
static cell AMX_NATIVE_CALL n_SetObjectMaterialText(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	WORD wObjectID = (WORD)params[1];
	char *szText;
	char *szFontName;

	amx_StrParam(amx, params[2], szText);
	if(!szText || !strlen(szText) || strlen(szText) > 2048) return 0;

	BYTE byteSlot = (BYTE)params[3];
	BYTE byteMaterialSize = (BYTE)params[4];

	amx_StrParam(amx, params[5], szFontName);
	if(!szFontName || !strlen(szFontName) || strlen(szFontName) > 32) return 0;

	CObject *pObject = pObjectPool->GetAt(wObjectID);
	if(!pObject) return 0;

	pObject->SetMaterialText(byteSlot, szText, byteMaterialSize, szFontName, (BYTE)params[6], (BYTE)params[7],
		(DWORD)params[8], (DWORD)params[9], (BYTE)params[10]);

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;

	int iLast = pPlayerPool->GetLastPlayerID();
	int i = 0;
	while(i <= iLast) {
		if(pPlayerPool->GetSlotState(i)) pObject->SpawnForPlayer(i);
		i++;
	}

	return 1;
}

//----------------------------------------------------------------------------------

// native GetObjectPos(objectid, &Float:X, &Float:Y, &Float:Z)
// 0x475260
static cell AMX_NATIVE_CALL n_GetObjectPos(AMX *amx, cell *params)
{
	if(!pNetGame->GetObjectPool()) return 0;

	CObject *pObject = pNetGame->GetObjectPool()->GetAt((WORD)params[1]);
	if(pObject)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pObject->m_matWorld.pos.X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(pObject->m_matWorld.pos.Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(pObject->m_matWorld.pos.Z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetObjectRot(objectid, &Float:RotX, &Float:RotY, &Float:RotZ)
// 0x4752f0
static cell AMX_NATIVE_CALL n_GetObjectRot(AMX *amx, cell *params)
{
	if(!pNetGame->GetObjectPool()) return 0;

	CObject *pObject = pNetGame->GetObjectPool()->GetAt((WORD)params[1]);
	if(pObject)
	{
		cell* cptr;
		VECTOR *pRotation = pObject->GetRotation();
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pRotation->X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(pRotation->Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(pRotation->Z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetObjectModel(objectid)
// 0x475390
static cell AMX_NATIVE_CALL n_GetObjectModel(AMX *amx, cell *params)
{
	if(pNetGame->GetObjectPool())
	{
		CObject *pObject = pNetGame->GetObjectPool()->GetAt((WORD)params[1]);
		if(!pObject) return -1;

		return pObject->m_iModel;
	}
	return -1;
}

//----------------------------------------------------------------------------------

// native SetObjectNoCameraCol(objectid)
// 0x4753d0
static cell AMX_NATIVE_CALL n_SetObjectNoCameraCol(AMX *amx, cell *params)
{
	if(pNetGame->GetObjectPool())
	{
		CObject *pObject = pNetGame->GetObjectPool()->GetAt((WORD)params[1]);
		if(pObject)
		{
			pObject->m_byteNoCameraCollision = 1;

			CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
			if(!pPlayerPool) return 0;

			int iLast = pPlayerPool->GetLastPlayerID();
			int i = 0;
			while(i <= iLast) {
				if(pPlayerPool->GetSlotState(i)) pObject->SpawnForPlayer(i);
				i++;
			}

			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsValidObject(objectid)
// 0x475460
static cell AMX_NATIVE_CALL n_IsValidObject(AMX *amx, cell *params)
{
	if(pNetGame->GetObjectPool())
	{
		if(pNetGame->GetObjectPool()->GetAt((WORD)params[1]))
		{
			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsObjectMoving(objectid)
// 0x4754a0
static cell AMX_NATIVE_CALL n_IsObjectMoving(AMX *amx, cell *params)
{
	if(pNetGame->GetObjectPool())
	{
		CObject *pObject = pNetGame->GetObjectPool()->GetAt((WORD)params[1]);
		if(pObject)
		{
			return pObject->m_byteMoving & 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SelectObject(playerid)
// 0x4754e0
static cell AMX_NATIVE_CALL n_SelectObject(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(pPlayer)
	{
			RakNet::BitStream bsData;
			pNetGame->SendRPC(RPC_SelectObject, &bsData, (PLAYERID)params[1], 2);
			pPlayer->m_bEditingObject = TRUE;
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native CancelEdit(playerid)
// 0x4755d0
static cell AMX_NATIVE_CALL n_CancelEdit(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(pPlayer)
	{
			RakNet::BitStream bsData;
			pNetGame->SendRPC(RPC_ScrCancelEdit, &bsData, (PLAYERID)params[1], 2);
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native CreatePlayerObject(playerid, modelid, Float:X, Float:Y, Float:Z, Float:rX, Float:rY, Float:rZ, Float:DrawDistance=0.0)
// 0x4756b0
static cell AMX_NATIVE_CALL n_CreatePlayerObject(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];
	if(!pNetGame->GetPlayerPool()->GetSlotState(PlayerID)) return 0;

	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	VECTOR vecPos;
	VECTOR vecRot;
	vecPos.X = amx_ctof(params[3]);
	vecPos.Y = amx_ctof(params[4]);
	vecPos.Z = amx_ctof(params[5]);
	vecRot.X = amx_ctof(params[6]);
	vecRot.Y = amx_ctof(params[7]);
	vecRot.Z = amx_ctof(params[8]);

	float fDrawDistance = amx_ctof(params[9]);

	WORD wObjectID = pObjectPool->New(PlayerID, (int)params[2], &vecPos, &vecRot, fDrawDistance);

	if(wObjectID != INVALID_ID) {
		CObject *pObject = pNetGame->GetObjectPool()->GetAtIndividual((PLAYERID)params[1], wObjectID);
		if(pObject) pObject->SpawnForPlayer((PLAYERID)params[1]);
	}
	return wObjectID;
}

//----------------------------------------------------------------------------------

// native GetPlayerObjectPos(playerid, objectid, &Float:X, &Float:Y, &Float:Z)
// 0x475780
static cell AMX_NATIVE_CALL n_GetPlayerObjectPos(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CObjectPool *pObjectPool = pNetGame->GetObjectPool();
		if(!pObjectPool) return 0;

		CObject *pObject = pObjectPool->GetAtIndividual((PLAYERID)params[1], (WORD)params[2]);
		if(!pObject) return 0;

		cell* cptr;
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(pObject->m_matWorld.pos.X);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(pObject->m_matWorld.pos.Y);
		amx_GetAddr(amx, params[5], &cptr);
		*cptr = amx_ftoc(pObject->m_matWorld.pos.Z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerObjectRot(playerid, objectid, &Float:RotX, &Float:RotY, &Float:RotZ)
// 0x475830
static cell AMX_NATIVE_CALL n_GetPlayerObjectRot(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CObject *pObject = pNetGame->GetObjectPool()->GetAtIndividual((PLAYERID)params[1], (WORD)params[2]);
		if (pObject)
		{
			cell* cptr;
			VECTOR *pRotation = pObject->GetRotation();
			amx_GetAddr(amx, params[3], &cptr);
			*cptr = amx_ftoc(pRotation->X);
			amx_GetAddr(amx, params[4], &cptr);
			*cptr = amx_ftoc(pRotation->Y);
			amx_GetAddr(amx, params[5], &cptr);
			*cptr = amx_ftoc(pRotation->Z);
			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerObjectModel(playerid, objectid)
// 0x475900
static cell AMX_NATIVE_CALL n_GetPlayerObjectModel(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

		CObjectPool *pObjectPool = pNetGame->GetObjectPool();
		if(pObjectPool)
		{
			CObject *pObject = pObjectPool->GetAtIndividual((PLAYERID)params[1], (WORD)params[2]);
			if(!pObject) return -1;

			return pObject->m_iModel;
		}
		return -1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsValidPlayerObject(playerid, objectid)
// 0x475960
static cell AMX_NATIVE_CALL n_IsValidPlayerObject(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if (pPlayerPool && pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		if(pNetGame->GetObjectPool()->GetAtIndividual((PLAYERID)params[1], (WORD)params[2])) return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsPlayerObjectMoving(playerid, objectid)
// 0x4759d0
static cell AMX_NATIVE_CALL n_IsPlayerObjectMoving(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CObject *pObject = pNetGame->GetObjectPool()->GetAtIndividual((PLAYERID)params[1], (WORD)params[2]);
		if(pObject) return pObject->m_byteMoving & 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetObjectsDefaultCameraCol(disable)
// 0x475a40
static cell AMX_NATIVE_CALL n_SetObjectsDefaultCameraCol(AMX *amx, cell *params)
{
	if(params[1]) {
		if(pNetGame) pNetGame->m_bObjectsNoCameraCol = true;
	} else {
		if(pNetGame) pNetGame->m_bObjectsNoCameraCol = false;
	}
	return 1;
}

//----------------------------------------------------------------------------------

// native CreateMenu(title[], columns, Float:x, Float:y, Float:col1width, Float:col2width)
// 0x475a70
static cell AMX_NATIVE_CALL n_CreateMenu(AMX *amx, cell *params)
{
	CMenuPool *pMenuPool = pNetGame->GetMenuPool();
	if(!pMenuPool) return -1;

	char *szTitle;
	amx_StrParam(amx, params[1], szTitle);

	BYTE ret = pMenuPool->New(szTitle, amx_ctof(params[3]), amx_ctof(params[4]), (BYTE)params[2], amx_ctof(params[5]), amx_ctof(params[6]));
	if(ret == 0xFF) return -1;

	return ret;
}

//----------------------------------------------------------------------------------

// native DestroyMenu(Menu:menuid)
// 0x475b20
static cell AMX_NATIVE_CALL n_DestroyMenu(AMX *amx, cell *params)
{
	CMenuPool *pMenuPool = pNetGame->GetMenuPool();
	if(!pMenuPool) return 0;

	return (pMenuPool->Delete((BYTE)params[1]) != 0);
}

//----------------------------------------------------------------------------------

// native AddMenuItem(Menu:menuid, column, menutext[])
// 0x475b50
static cell AMX_NATIVE_CALL n_AddMenuItem(AMX *amx, cell *params)
{
	CMenuPool *pMenuPool = pNetGame->GetMenuPool();
	if(!pMenuPool) return 0;

	char *szText;
	amx_StrParam(amx, params[3], szText);

	BYTE ret = pMenuPool->GetAt((BYTE)params[1])->AddMenuItem((BYTE)params[2], szText);
	if(ret == 0xFF) return -1;

	return ret;
}

//----------------------------------------------------------------------------------

// native SetMenuColumnHeader(Menu:menuid, column, columnheader[])
// 0x475c10
static cell AMX_NATIVE_CALL n_SetMenuColumnHeader(AMX *amx, cell *params)
{
	CMenuPool *pMenuPool = pNetGame->GetMenuPool();
	if(!pMenuPool) return 0;

	char *szText;
	amx_StrParam(amx, params[3], szText);

	pMenuPool->GetAt((BYTE)params[1])->SetColumnTitle((BYTE)params[2], szText);

	return 1;
}

//----------------------------------------------------------------------------------

// native ShowMenuForPlayer(Menu:menuid, playerid)
// 0x475cc0
static cell AMX_NATIVE_CALL n_ShowMenuForPlayer(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[2])) return 0;
	CMenuPool *pMenuPool = pNetGame->GetMenuPool();
	if(!pMenuPool) return 0;

	pMenuPool->GetAt((BYTE)params[1])->ShowForPlayer((PLAYERID)params[2]);
	pMenuPool->SetPlayerMenu((PLAYERID)params[2], (BYTE)params[1]);
	return 1;
}

//----------------------------------------------------------------------------------

// native HideMenuForPlayer(Menu:menuid, playerid)
// 0x475d30
static cell AMX_NATIVE_CALL n_HideMenuForPlayer(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[2])) return 0;
	if(!pNetGame->GetMenuPool()) return 0;

	pNetGame->GetMenuPool()->GetAt((BYTE)params[1])->HideForPlayer((PLAYERID)params[2]);
	return 1;
}

//----------------------------------------------------------------------------------

// native IsValidMenu(Menu:menuid)
// 0x475da0
static cell AMX_NATIVE_CALL n_IsValidMenu(AMX *amx, cell *params)
{
	if(pNetGame->GetMenuPool())
	{
		if(!pNetGame->GetMenuPool()->GetSlotState((BYTE)params[1])) return 0;
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native DisableMenu(Menu:menuid)
// 0x475dd0
static cell AMX_NATIVE_CALL n_DisableMenu(AMX *amx, cell *params)
{
	CMenuPool *pMenuPool = pNetGame->GetMenuPool();
	if(!pMenuPool) return 0;

	pMenuPool->GetAt((BYTE)params[1])->DisableInteraction();

	return 1;
}

//----------------------------------------------------------------------------------

// native DisableMenuRow(Menu:menuid, row)
// 0x475e10
static cell AMX_NATIVE_CALL n_DisableMenuRow(AMX *amx, cell *params)
{
	CMenuPool *pMenuPool = pNetGame->GetMenuPool();
	if(!pMenuPool) return 0;

	pMenuPool->GetAt((BYTE)params[1])->DisableRow((BYTE)params[2]);

	return 1;
}

//----------------------------------------------------------------------------------

// native GetPlayerMenu(playerid)
// 0x475e50
static cell AMX_NATIVE_CALL n_GetPlayerMenu(AMX *amx, cell *params)
{
	CMenuPool *pMenuPool = pNetGame->GetMenuPool();
	if(!pMenuPool) return 0xFF;

	return pMenuPool->GetPlayerMenu((PLAYERID)params[1]);
}

//----------------------------------------------------------------------------------

// native SetDisabledWeapons(...)
// 0x475e90
static cell AMX_NATIVE_CALL n_SetDisabledWeapons(AMX *amx, cell *params)
{
	logprintf("[warning] SetDisabledWeapons() : function is deprecated. Check weapon in OnPlayerUpdate.");
	return 1;
}

//----------------------------------------------------------------------------------

// native EnableZoneNames(enable)
// 0x475eb0
static cell AMX_NATIVE_CALL n_EnableZoneNames(AMX *amx, cell *params)
{
	logprintf("[warning] EnableZoneNames() is removed since 0.3");
	return 1;
}

//----------------------------------------------------------------------------------

// native AttachPlayerObjectToPlayer(objectplayer, objectid, attachplayer, Float:OffsetX, Float:OffsetY, Float:OffsetZ, Float:rX, Float:rY, Float:rZ)
// 0x475ed0
static cell AMX_NATIVE_CALL n_AttachPlayerObjectToPlayer(AMX *amx, cell *params)
{
	logprintf("AttachPlayerObjectToPlayer : removed in 0.3. I can only attach global objects.");
	return 0;
}

//----------------------------------------------------------------------------------

// 0x475ee0
static cell AMX_NATIVE_CALL n_GetPlayerWantedLevel(AMX *amx, cell *params)
{
	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if (pPlayer) return pPlayer->GetWantedLevel();
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerFightingStyle(playerid)
// 0x475f10
static cell AMX_NATIVE_CALL n_GetPlayerFightingStyle(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 4;

		return pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_byteFightingStyle;
	}
	return 4;
}

//----------------------------------------------------------------------------------

// native TextDrawCreate(Float:x, Float:y, text[])
// 0x475f70
static cell AMX_NATIVE_CALL n_TextDrawCreate(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if(pTextDrawPool)
	{
		char *szText;
		amx_StrParam(amx, params[3], szText);
		if(!szText) szText = szEmptyString;

		return pTextDrawPool->New(amx_ctof(params[1]), amx_ctof(params[2]), szText);
	}
	return 0xFFFF;
}

//----------------------------------------------------------------------------------

// native TextDrawSetString(Text:text, string[])
// 0x476010
static cell AMX_NATIVE_CALL n_TextDrawSetString(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if(pTextDrawPool)
	{
		if(pTextDrawPool->GetSlotState((WORD)params[1]))
		{
			char *szText;
			amx_StrParam(amx, params[2], szText);
			if(!szText) szText = szEmptyString;

			pTextDrawPool->SetTextString((WORD)params[1], szText);

			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawLetterSize(Text:text, Float:x, Float:y)
// 0x4760d0
static cell AMX_NATIVE_CALL n_TextDrawLetterSize(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetLetterSize((WORD)params[1], amx_ctof(params[2]), amx_ctof(params[3]));
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawTextSize(Text:text, Float:x, Float:y)
// 0x476110
static cell AMX_NATIVE_CALL n_TextDrawTextSize(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetTextSize((WORD)params[1], amx_ctof(params[2]), amx_ctof(params[3]));
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawAlignment(Text:text, alignment)
// 0x476150
static cell AMX_NATIVE_CALL n_TextDrawAlignment(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetAlignment((WORD)params[1], (BYTE)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawColor(Text:text, color)
// 0x476190
static cell AMX_NATIVE_CALL n_TextDrawColor(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetColor((WORD)params[1], (DWORD)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawUseBox(Text:text, use)
// 0x4761d0
static cell AMX_NATIVE_CALL n_TextDrawUseBox(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetUseBox((WORD)params[1], (BYTE)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawBoxColor(Text:text, color)
// 0x476220
static cell AMX_NATIVE_CALL n_TextDrawBoxColor(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetBoxColor((WORD)params[1], (DWORD)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawSetShadow(Text:text, size)
// 0x476260
static cell AMX_NATIVE_CALL n_TextDrawSetShadow(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetShadow((WORD)params[1], (BYTE)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawSetOutline(Text:text, size)
// 0x4762a0
static cell AMX_NATIVE_CALL n_TextDrawSetOutline(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetOutline((WORD)params[1], (BYTE)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawBackgroundColor(Text:text, color)
// 0x4762e0
static cell AMX_NATIVE_CALL n_TextDrawBackgroundColor(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetBackgroundColor((WORD)params[1], (DWORD)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawFont(Text:text, font)
// 0x476320
static cell AMX_NATIVE_CALL n_TextDrawFont(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetFont((WORD)params[1], (BYTE)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawSetProportional(Text:text, set)
// 0x476360
static cell AMX_NATIVE_CALL n_TextDrawSetProportional(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetProportional((WORD)params[1], (BYTE)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawSetSelectable(Text:text, set)
// 0x4763b0
static cell AMX_NATIVE_CALL n_TextDrawSetSelectable(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetSelectable((WORD)params[1], (BYTE)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawSetPreviewModel(Text:text, modelindex)
// 0x4763f0
static cell AMX_NATIVE_CALL n_TextDrawSetPreviewModel(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetPreviewModel((WORD)params[1], (WORD)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawSetPreviewRot(Text:text, Float:fRotX, Float:fRotY, Float:fRotZ, Float:fZoom)
// 0x476430
static cell AMX_NATIVE_CALL n_TextDrawSetPreviewRot(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();

	float fRotX = amx_ctof(params[2]);
	float fRotY = amx_ctof(params[3]);
	float fRotZ = amx_ctof(params[4]);
	float fZoom = amx_ctof(params[5]);

	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetPreviewRot((WORD)params[1], fRotX, fRotY, fRotZ, fZoom);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawSetPreviewVehCol(Text:text, color1, color2)
// 0x4764b0
static cell AMX_NATIVE_CALL n_TextDrawSetPreviewVehCol(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->SetPreviewVehCol((WORD)params[1], (WORD)params[2], (WORD)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawShowForPlayer(playerid, Text:text)
// 0x476500
static cell AMX_NATIVE_CALL n_TextDrawShowForPlayer(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
		if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[2]))
		{
			pTextDrawPool->ShowForPlayer((PLAYERID)params[1], (WORD)params[2]);
			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawHideForPlayer(playerid, Text:text)
// 0x476560
static cell AMX_NATIVE_CALL n_TextDrawHideForPlayer(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
		if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[2]))
		{
			pTextDrawPool->HideForPlayer((PLAYERID)params[1], (WORD)params[2]);
			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawShowForAll(Text:text)
// 0x4765c0
static cell AMX_NATIVE_CALL n_TextDrawShowForAll(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->ShowForAll((WORD)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawHideForAll(Text:text)
// 0x476600
static cell AMX_NATIVE_CALL n_TextDrawHideForAll(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->HideForAll((WORD)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TextDrawDestroy(Text:text)
// 0x476640
static cell AMX_NATIVE_CALL n_TextDrawDestroy(AMX *amx, cell *params)
{
	CTextDrawPool *pTextDrawPool = pNetGame->GetTextDrawPool();
	if (pTextDrawPool && pTextDrawPool->GetSlotState((WORD)params[1]))
	{
		pTextDrawPool->Delete((WORD)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native CreatePlayerTextDraw(playerid, Float:x, Float:y, text[])
// 0x476680
static cell AMX_NATIVE_CALL n_CreatePlayerTextDraw(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if(pTextDraws)
	{
		char *szText;
		amx_StrParam(amx, params[4], szText);
		if(!szText) szText = szEmptyString;

		return pTextDraws->New(amx_ctof(params[2]), amx_ctof(params[3]), szText);
	}
	return 0xFFFF;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawSetString(playerid, PlayerText:text, string[])
// 0x476770
static cell AMX_NATIVE_CALL n_PlayerTextDrawSetString(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if(!pTextDraws) return 0;
	if(!pTextDraws->GetSlotState((WORD)params[2])) return 0;

	char *szText;
	amx_StrParam(amx, params[3], szText);
	if(!szText) szText = szEmptyString;

	pTextDraws->SetTextString((WORD)params[2], szText);

	return 1;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawLetterSize(playerid, PlayerText:text, Float:x, Float:y)
// 0x476870
static cell AMX_NATIVE_CALL n_PlayerTextDrawLetterSize(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetLetterSize((WORD)params[2], amx_ctof(params[3]), amx_ctof(params[4]));
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawTextSize(playerid, PlayerText:text, Float:x, Float:y)
// 0x4768f0
static cell AMX_NATIVE_CALL n_PlayerTextDrawTextSize(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetTextSize((WORD)params[2], amx_ctof(params[3]), amx_ctof(params[4]));
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawAlignment(playerid, PlayerText:text, alignment)
// 0x476970
static cell AMX_NATIVE_CALL n_PlayerTextDrawAlignment(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetAlignment((WORD)params[2], (BYTE)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawColor(playerid, PlayerText:text, color)
// 0x4769f0
static cell AMX_NATIVE_CALL n_PlayerTextDrawColor(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetColor((WORD)params[2], (DWORD)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawUseBox(playerid, PlayerText:text, use)
// 0x476a70
static cell AMX_NATIVE_CALL n_PlayerTextDrawUseBox(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetUseBox((WORD)params[2], (BYTE)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawBoxColor(playerid, PlayerText:text, color)
// 0x476b00
static cell AMX_NATIVE_CALL n_PlayerTextDrawBoxColor(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetBoxColor((WORD)params[2], (DWORD)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawSetShadow(playerid, PlayerText:text, size)
// 0x476b80
static cell AMX_NATIVE_CALL n_PlayerTextDrawSetShadow(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetShadow((WORD)params[2], (BYTE)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawSetOutline(playerid, PlayerText:text, size)
// 0x476c00
static cell AMX_NATIVE_CALL n_PlayerTextDrawSetOutline(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetOutline((WORD)params[2], (BYTE)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawBackgroundColor(playerid, PlayerText:text, color)
// 0x476c80
static cell AMX_NATIVE_CALL n_PlayerTextDrawBackgroundColor(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetBackgroundColor((WORD)params[2], (DWORD)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawFont(playerid, PlayerText:text, font)
// 0x476d00
static cell AMX_NATIVE_CALL n_PlayerTextDrawFont(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetFont((WORD)params[2], (BYTE)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawSetProportional(playerid, PlayerText:text, set)
// 0x476d80
static cell AMX_NATIVE_CALL n_PlayerTextDrawSetProportional(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetProportional((WORD)params[2], (BYTE)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawSetSelectable(playerid, PlayerText:text, set)
// 0x476e10
static cell AMX_NATIVE_CALL n_PlayerTextDrawSetSelectable(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetSelectable((WORD)params[2], (BYTE)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawSetPreviewModel(playerid, PlayerText:text, modelindex)
// 0x476e90
static cell AMX_NATIVE_CALL n_PlayerTextDrawSetPreviewModel(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetPreviewModel((WORD)params[2], (WORD)params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawSetPreviewRot(playerid, PlayerText:text, Float:fRotX, Float:fRotY, Float:fRotZ, Float:fZoom)
// 0x476f10
static cell AMX_NATIVE_CALL n_PlayerTextDrawSetPreviewRot(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;

	float fRotX = amx_ctof(params[3]);
	float fRotY = amx_ctof(params[4]);
	float fRotZ = amx_ctof(params[5]);
	float fZoom = amx_ctof(params[6]);

	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetPreviewRot((WORD)params[2], fRotX, fRotY, fRotZ, fZoom);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawSetPreviewVehCol(playerid, PlayerText:text, color1, color2)
// 0x476fc0
static cell AMX_NATIVE_CALL n_PlayerTextDrawSetPreviewVehCol(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->SetPreviewVehCol((WORD)params[2], (WORD)params[3], (WORD)params[4]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawShow(playerid, PlayerText:text)
// 0x477050
static cell AMX_NATIVE_CALL n_PlayerTextDrawShow(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->Show((WORD)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawHide(playerid, PlayerText:text)
// 0x4770c0
static cell AMX_NATIVE_CALL n_PlayerTextDrawHide(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->Hide((WORD)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerTextDrawDestroy(playerid, PlayerText:text)
// 0x477130
static cell AMX_NATIVE_CALL n_PlayerTextDrawDestroy(AMX *amx, cell *params)
{
	if(!pNetGame || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayerTextDraws *pTextDraws = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])->m_pTextDraws;
	if (pTextDraws && pTextDraws->GetSlotState((WORD)params[2]))
	{
		pTextDraws->Delete((WORD)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GangZoneCreate(Float:minx, Float:miny, Float:maxx, Float:maxy)
// 0x4771a0
static cell AMX_NATIVE_CALL n_GangZoneCreate(AMX *amx, cell *params)
{
	CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
	if (!pGangZonePool) return -1;
	{
		WORD ret = pGangZonePool->New(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3]), amx_ctof(params[4]));
		if(ret == 0xFFFF) return -1;
		return ret;
	}
}

//----------------------------------------------------------------------------------

// native GangZoneDestroy(zone)
// 0x4771e0
static cell AMX_NATIVE_CALL n_GangZoneDestroy(AMX *amx, cell *params)
{
	CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
	if (pGangZonePool && pGangZonePool->GetSlotState((WORD)params[1]))
	{
		pGangZonePool->Delete((WORD)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GangZoneShowForPlayer(playerid, zone, color)
// 0x477220
static cell AMX_NATIVE_CALL n_GangZoneShowForPlayer(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
		if (pGangZonePool && pGangZonePool->GetSlotState((WORD)params[2]))
		{
			pGangZonePool->ShowForPlayer((PLAYERID)params[1], (WORD)params[2], (DWORD)params[3]);
			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GangZoneShowForAll(zone, color)
// 0x477290
static cell AMX_NATIVE_CALL n_GangZoneShowForAll(AMX *amx, cell *params)
{
	CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
	if (pGangZonePool && pGangZonePool->GetSlotState((WORD)params[1]))
	{
		pGangZonePool->ShowForAll((WORD)params[1], (DWORD)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GangZoneHideForPlayer(playerid, zone)
// 0x4772d0
static cell AMX_NATIVE_CALL n_GangZoneHideForPlayer(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
		if (pGangZonePool && pGangZonePool->GetSlotState((WORD)params[2]))
		{
			pGangZonePool->HideForPlayer((PLAYERID)params[1], (WORD)params[2]);
			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GangZoneHideForAll(zone)
// 0x477330
static cell AMX_NATIVE_CALL n_GangZoneHideForAll(AMX *amx, cell *params)
{
	CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
	if (pGangZonePool && pGangZonePool->GetSlotState((WORD)params[1]))
	{
		pGangZonePool->HideForAll((WORD)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GangZoneFlashForPlayer(playerid, zone, color)
// 0x477370
static cell AMX_NATIVE_CALL n_GangZoneFlashForPlayer(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
		if (pGangZonePool && pGangZonePool->GetSlotState((WORD)params[2]))
		{
			pGangZonePool->FlashForPlayer((PLAYERID)params[1], (WORD)params[2], (DWORD)params[3]);
			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GangZoneFlashForAll(zone, color)
// 0x4773e0
static cell AMX_NATIVE_CALL n_GangZoneFlashForAll(AMX *amx, cell *params)
{
	CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
	if (pGangZonePool && pGangZonePool->GetSlotState((WORD)params[1]))
	{
		pGangZonePool->FlashForAll((WORD)params[1], (DWORD)params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GangZoneStopFlashForPlayer(playerid, zone)
// 0x477420
static cell AMX_NATIVE_CALL n_GangZoneStopFlashForPlayer(AMX *amx, cell *params)
{
	if (pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
		if (pGangZonePool && pGangZonePool->GetSlotState((WORD)params[2]))
		{
			pGangZonePool->StopFlashForPlayer((PLAYERID)params[1], (WORD)params[2]);
			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GangZoneStopFlashForAll(zone)
// 0x477480
static cell AMX_NATIVE_CALL n_GangZoneStopFlashForAll(AMX *amx, cell *params)
{
	CGangZonePool *pGangZonePool = pNetGame->GetGangZonePool();
	if (pGangZonePool && pGangZonePool->GetSlotState((WORD)params[1]))
	{
		pGangZonePool->StopFlashForAll((WORD)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// 0x4774c0
static cell AMX_NATIVE_CALL n_GetServerVarAsString(AMX *amx, cell *params)
{
	char *szParam;
	amx_StrParam(amx,params[1],szParam);
	return set_amxstring(amx,params[2],pConsole->GetStringVariable(szParam),params[3]);
}

//----------------------------------------------------------------------------------

// native GetServerVarAsInt(const varname[])
// 0x477550
static cell AMX_NATIVE_CALL n_GetServerVarAsInt(AMX *amx, cell *params)
{
	char *szParam;
	amx_StrParam(amx,params[1],szParam);
	return pConsole->GetIntVariable(szParam);
}

//----------------------------------------------------------------------------------

// native GetServerVarAsBool(const varname[])
// 0x4775c0
static cell AMX_NATIVE_CALL n_GetServerVarAsBool(AMX *amx, cell *params)
{
	char *szParam;
	amx_StrParam(amx,params[1],szParam);
	return (int)pConsole->GetBoolVariable(szParam);
}

//----------------------------------------------------------------------------------

// native EnableStuntBonusForAll(enable)
// 0x477640
static cell AMX_NATIVE_CALL n_EnableStuntBonusForAll(AMX *amx, cell *params)
{
	if(params[1] != 1) params[1] = 0;
	pNetGame->m_bStuntBonus = (params[1] != 0);

	RakNet::BitStream bsData;
	bsData.Write((bool)(params[1] != 0));
	pNetGame->BroadcastRPC(RPC_ScrEnableStuntBonusForPlayer, &bsData, INVALID_PLAYER_ID);

	return 1;
}

//----------------------------------------------------------------------------------

// native EnableStuntBonusForPlayer(playerid, enable)
// 0x477700
static cell AMX_NATIVE_CALL n_EnableStuntBonusForPlayer(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	if(params[2] != 1) params[2] = 0;

	RakNet::BitStream bsData;
	bool bEnable = (params[2] != 0);
	bsData.Write(bEnable);
	pNetGame->SendRPC(RPC_ScrEnableStuntBonusForPlayer, &bsData, (PLAYERID)params[1], 2);

	return 1;
}

//----------------------------------------------------------------------------------

// native DisableInteriorEnterExits()
// 0x4777f0
static cell AMX_NATIVE_CALL n_DisableInteriorEnterExits(AMX *amx, cell *params)
{
	pNetGame->m_bDisableEnterExits = true;
	return 1;
}

//----------------------------------------------------------------------------------

// native SetNameTagDrawDistance(Float:distance)
// 0x477800
static cell AMX_NATIVE_CALL n_SetNameTagDrawDistance(AMX *amx, cell *params)
{
	pNetGame->m_fNameTagDrawDistance = amx_ctof(params[1]);
	return 1;
}

//----------------------------------------------------------------------------------

// native DisableNameTagLOS()
// 0x477820
static cell AMX_NATIVE_CALL n_DisableNameTagLOS(AMX *amx, cell *params)
{
	pNetGame->m_bNameTagLOS = false;
	return 1;
}

//----------------------------------------------------------------------------------

// native GetPlayerVelocity(playerid, &Float:X, &Float:Y, &Float:Z)
// 0x477830
static cell AMX_NATIVE_CALL n_GetPlayerVelocity(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	cell* cptr;
	float fZero = 0.0f;

	if(!pPlayer || pPlayer->GetState() != PLAYER_STATE_ONFOOT) {
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(fZero);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(fZero);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(fZero);
		return 0;
	}

	amx_GetAddr(amx, params[2], &cptr);
	*cptr = amx_ftoc(pPlayer->m_vecMoveSpeed.X);
	amx_GetAddr(amx, params[3], &cptr);
	*cptr = amx_ftoc(pPlayer->m_vecMoveSpeed.Y);
	amx_GetAddr(amx, params[4], &cptr);
	*cptr = amx_ftoc(pPlayer->m_vecMoveSpeed.Z);

	return 1;
}

//----------------------------------------------------------------------------------

// native GetVehicleVelocity(vehicleid, &Float:X, &Float:Y, &Float:Z)
// 0x477930
static cell AMX_NATIVE_CALL n_GetVehicleVelocity(AMX *amx, cell *params)
{
	CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1]);
	if (pVehicle)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pVehicle->m_vecMoveSpeed.X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(pVehicle->m_vecMoveSpeed.Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(pVehicle->m_vecMoveSpeed.Z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerDrunkLevel(playerid)
// 0x4779c0
static cell AMX_NATIVE_CALL n_GetPlayerDrunkLevel(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
		{
			return pNetGame->GetPlayerPool()->GetPlayerDrunkLevel((PLAYERID)params[1]);
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native Create3DTextLabel(text[], color, Float:X, Float:Y, Float:Z, Float:DrawDistance, virtualworld, testLOS=0)
// 0x477a00
static cell AMX_NATIVE_CALL n_Create3DTextLabel(AMX *amx, cell *params)
{
	CLabelPool *pLabelPool = pNetGame->GetLabelPool();
	if(!pLabelPool) return 0xFFFF;

	char *szText;
	amx_StrParam(amx, params[1], szText);
	if(!szText) szText = szEmptyString;

	return pLabelPool->New(szText, (DWORD)params[2], amx_ctof(params[3]), amx_ctof(params[4]), amx_ctof(params[5]),
		amx_ctof(params[6]), params[7], (bool&)params[8]);
}

//----------------------------------------------------------------------------------

// native CreatePlayer3DTextLabel(playerid, text[], color, Float:X, Float:Y, Float:Z, Float:DrawDistance, attachedplayer=INVALID_PLAYER_ID, attachedvehicle=INVALID_VEHICLE_ID, testLOS=0)
// 0x477ac0
static cell AMX_NATIVE_CALL n_CreatePlayer3DTextLabel(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool && pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
		if(pPlayer)
		{
		char *szText;
			amx_StrParam(amx, params[2], szText);
			if(!szText) szText = szEmptyString;

			CPlayer3DLabels *pLabels = pPlayer->m_pLabels;
			return pLabels->New(szText, (DWORD)params[3], amx_ctof(params[4]), amx_ctof(params[5]), amx_ctof(params[6]),
				amx_ctof(params[7]), (PLAYERID)params[8], (VEHICLEID)params[9], (bool&)params[10]);
		}
	}
	return 0xFFFF;
}

//----------------------------------------------------------------------------------

// native Delete3DTextLabel(Text3D:id)
// 0x477bd0
static cell AMX_NATIVE_CALL n_Delete3DTextLabel(AMX *amx, cell *params)
{
	if(pNetGame->GetLabelPool())
	{
		if(pNetGame->GetLabelPool()->GetSlotState((WORD)params[1]))
		{
			pNetGame->GetLabelPool()->Delete((WORD)params[1]);

			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native DeletePlayer3DTextLabel(playerid, PlayerText3D:id)
// 0x477c10
static cell AMX_NATIVE_CALL n_DeletePlayer3DTextLabel(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(!pPlayer) return 0;
		if(pPlayer->m_pLabels->GetSlotState((WORD)params[2]))
		{
			pPlayer->m_pLabels->Delete((WORD)params[2]);

			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native Attach3DTextLabelToPlayer(Text3D:id, playerid, Float:OffsetX, Float:OffsetY, Float:OffsetZ)
// 0x477c80
static cell AMX_NATIVE_CALL n_Attach3DTextLabelToPlayer(AMX *amx, cell *params)
{
	if(!pNetGame->GetLabelPool()) return 0;

	if(pNetGame->GetLabelPool()->GetSlotState((WORD)params[1]))
	{
		return (pNetGame->GetLabelPool()->AttachToPlayer((WORD)params[1], (PLAYERID)params[2], amx_ctof(params[3]), amx_ctof(params[4]), amx_ctof(params[5])) != 0);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native Attach3DTextLabelToVehicle(Text3D:id, vehicleid, Float:OffsetX, Float:OffsetY, Float:OffsetZ)
// 0x477cd0
static cell AMX_NATIVE_CALL n_Attach3DTextLabelToVehicle(AMX *amx, cell *params)
{
	if(!pNetGame->GetLabelPool()) return 0;

	if(pNetGame->GetLabelPool()->GetSlotState((WORD)params[1]))
	{
		return (pNetGame->GetLabelPool()->AttachToVehicle((WORD)params[1], (VEHICLEID)params[2], amx_ctof(params[3]), amx_ctof(params[4]), amx_ctof(params[5])) != 0);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native Update3DTextLabelText(Text3D:id, color, text[])
// 0x477d20
static cell AMX_NATIVE_CALL n_Update3DTextLabelText(AMX *amx, cell *params)
{
	CLabelPool *pLabelPool = pNetGame->GetLabelPool();
	if(pLabelPool)
	{
		char *szText;
		amx_StrParam(amx, params[3], szText);
		if(!szText) szText = szEmptyString;

		if(!pLabelPool->GetSlotState((WORD)params[1])) return 0;
		pLabelPool->Update((WORD)params[1], (DWORD)params[2], szText);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native UpdatePlayer3DTextLabelText(playerid, PlayerText3D:id, color, text[])
// 0x477dd0
static cell AMX_NATIVE_CALL n_UpdatePlayer3DTextLabelText(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
		{
			CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
			char *szText;
			amx_StrParam(amx, params[4], szText);
			if(!szText) szText = szEmptyString;

			if(pPlayer)
			{
				if(pPlayer->m_pLabels->GetSlotState((WORD)params[2]))
				{
					pPlayer->m_pLabels->Update((WORD)params[2], (DWORD)params[3], szText);

					return 1;
				}
				return 0;
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native ConnectNPC(name[], script[])
// 0x477ed0
static cell AMX_NATIVE_CALL n_ConnectNPC(AMX *amx, cell *params)
{
	char *szName;
	char *szScript;
	char szBind[256];
	char szParams[512];

	amx_StrParam(amx, params[1], szName);
	amx_StrParam(amx, params[2], szScript);

	if(!strlen(szName) || !strlen(szScript)) {
		logprintf("ConnectNPC: Bad parameters");
		return 0;
	}

	if(strlen(pConsole->GetStringVariable("bind"))) {
		strcpy(szBind, pConsole->GetStringVariable("bind"));
	} else {
		strcpy(szBind, "127.0.0.1");
	}

	sprintf(szParams, "-h %s -p %d -n %s -m %s", szBind, pConsole->GetIntVariable("port"), szName, szScript);

	char *szPassword = pConsole->GetStringVariable("password");
	if(szPassword && strlen(szPassword)) {
		strcat(szParams, " -z ");
		strcat(szParams, szPassword);
	}

	ShellExecute(NULL, "open", "samp-npc.exe", szParams, NULL, SW_HIDE);

	return 1;
}

//----------------------------------------------------------------------------------

// native IsPlayerNPC(playerid)
// 0x478120
static cell AMX_NATIVE_CALL n_IsPlayerNPC(AMX *amx, cell *params)
{
	BOOL bNPC = FALSE;
	if(pNetGame) {
		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(pPlayerPool && pPlayerPool->GetSlotState((PLAYERID)params[1]) && pPlayerPool->IsNPC((PLAYERID)params[1])) bNPC = TRUE;
	}
	return bNPC;
}

//----------------------------------------------------------------------------------

// native StopAudioStreamForPlayer(playerid)
// 0x478170
static cell AMX_NATIVE_CALL n_StopAudioStreamForPlayer(AMX *amx, cell *params)
{
	if(pNetGame)
	{
		if(!pNetGame->GetPlayerPool()) return 0;
		if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
		{
			RakNet::BitStream bsData;
			pNetGame->SendRPC(RPC_ScrStopAudioStream, &bsData, (PLAYERID)params[1], 2);

			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerShopName(playerid, shopname[])
// 0x478240
static cell AMX_NATIVE_CALL n_SetPlayerShopName(AMX *amx, cell *params)
{
	char szShopName[32];
	RakNet::BitStream bsData;
	if(!pNetGame->GetPlayerPool()) return 0;
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return 0;
	char *szName;
	amx_StrParam(amx, params[2], szName);
	if(!szName) szName = szEmptyString;
	if(strlen(szName) > 31) return 0;
		strcpy(szShopName, szName);
		bsData.Write(szName, sizeof(szShopName));
		pNetGame->SendRPC(RPC_ScrSetPlayerShopName, &bsData, (PLAYERID)params[1], 2);
		return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerSkillLevel(playerid, skill, level)
// 0x478390
static cell AMX_NATIVE_CALL n_SetPlayerSkillLevel(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return 0;

	pPlayer->SetSkillLevel(params[2], (WORD)params[3]);

	return 1;
}

//----------------------------------------------------------------------------------

// native SetPVarInt(playerid, varname[], int_value)
// 0x4783e0
static cell AMX_NATIVE_CALL n_SetPVarInt(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);

	char *szVarName;
	amx_StrParam(amx, params[2], szVarName);
	if(!szVarName) return 0;

	return (pPlayer->m_pPlayerVars->SetInt(szVarName, params[3], FALSE) != 0);
}

//----------------------------------------------------------------------------------

// native SetPVarString(playerid, varname[], string_value[])
// 0x4784b0
static cell AMX_NATIVE_CALL n_SetPVarString(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);

		char *szVarName;
		amx_StrParam(amx, params[2], szVarName);
		if(!szVarName) return 0;

		char *szValue;
		amx_StrParam(amx, params[3], szValue);
		if(!szValue) szValue = szEmptyString;

		return (pPlayer->m_pPlayerVars->SetString(szVarName, szValue, FALSE) != 0);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPVarFloat(playerid, varname[], Float:float_value)
// 0x4785e0
static cell AMX_NATIVE_CALL n_SetPVarFloat(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);

	char *szVarName;
	amx_StrParam(amx, params[2], szVarName);
	if(!szVarName) return 0;

	return (pPlayer->m_pPlayerVars->SetFloat(szVarName, amx_ctof(params[3]), FALSE) != 0);
}

//----------------------------------------------------------------------------------

// native GetPVarInt(playerid, varname[])
// 0x4786b0
static cell AMX_NATIVE_CALL n_GetPVarInt(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);

	char *szVarName;
	amx_StrParam(amx, params[2], szVarName);
	if(!szVarName) return 0;

	return pPlayer->m_pPlayerVars->GetInt(szVarName);
}

//----------------------------------------------------------------------------------

// native GetPVarFloat(playerid, varname[])
// 0x478770
static cell AMX_NATIVE_CALL n_GetPVarFloat(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);

	char *szVarName;
	amx_StrParam(amx, params[2], szVarName);
	if(!szVarName) return 0;

	float fValue = pPlayer->m_pPlayerVars->GetFloat(szVarName);
	return amx_ftoc(fValue);
}

//----------------------------------------------------------------------------------

// native GetPVarString(playerid, varname[], string_return[], len)
// 0x478840
static cell AMX_NATIVE_CALL n_GetPVarString(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
		{
			CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);

			char *szVarName;
			amx_StrParam(amx, params[2], szVarName);
			if(szVarName)
			{
				char *szValue = pPlayer->m_pPlayerVars->GetString(szVarName);
				if(szValue)
				{
					return set_amxstring(amx, params[3], szValue, params[4]);
				}
				return 0;
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native DeletePVar(playerid, varname[])
// 0x478920
static cell AMX_NATIVE_CALL n_DeletePVar(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);

	char *szVarName;
	amx_StrParam(amx, params[2], szVarName);
	if(!szVarName) return 0;

	return pPlayer->m_pPlayerVars->Delete(szVarName);
}

//----------------------------------------------------------------------------------

// native GetPVarType(playerid, varname[])
// 0x4789e0
static cell AMX_NATIVE_CALL n_GetPVarType(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);

	char *szVarName;
	amx_StrParam(amx, params[2], szVarName);
	if(!szVarName) return 0;

	return pPlayer->m_pPlayerVars->GetType(szVarName);
}

//----------------------------------------------------------------------------------

// native GetPVarNameAtIndex(playerid, index, ret_varname[], ret_len)
// 0x478aa0
static cell AMX_NATIVE_CALL n_GetPVarNameAtIndex(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);

		char *szName = pPlayer->m_pPlayerVars->GetNameAtIndex(params[2]);
		if(!szName)
	{
			set_amxstring(amx, params[3], szEmptyString, params[4]);
			return 0;
		}
		return set_amxstring(amx, params[3], szName, params[4]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPVarsUpperIndex(playerid)
// 0x478b20
static cell AMX_NATIVE_CALL n_GetPVarsUpperIndex(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
		{
			CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);

			return pPlayer->m_pPlayerVars->GetUpperIndex();
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetSVarInt(varname[], int_value)
// 0x478b80
static cell AMX_NATIVE_CALL n_SetSVarInt(AMX *amx, cell *params)
{
	char *szVarName;
	amx_StrParam(amx, params[1], szVarName);
	if(!szVarName) return 0;

	return (ServerVars.SetInt(szVarName, params[2], FALSE) != 0);
}

//----------------------------------------------------------------------------------

// native SetSVarString(varname[], string_value[])
// 0x478c10
static cell AMX_NATIVE_CALL n_SetSVarString(AMX *amx, cell *params)
{
	char *szVarName;
	amx_StrParam(amx, params[1], szVarName);
	if(!szVarName) return 0;

	char *szValue;
	amx_StrParam(amx, params[2], szValue);
	if(!szValue) szValue = szEmptyString;

	return (ServerVars.SetString(szVarName, szValue, FALSE) != 0);
}

//----------------------------------------------------------------------------------

// native SetSVarFloat(varname[], Float:float_value)
// 0x478cf0
static cell AMX_NATIVE_CALL n_SetSVarFloat(AMX *amx, cell *params)
{
	char *szVarName;
	amx_StrParam(amx, params[1], szVarName);
	if(!szVarName) return 0;

	return (ServerVars.SetFloat(szVarName, amx_ctof(params[2]), FALSE) != 0);
}

//----------------------------------------------------------------------------------

// native GetSVarInt(varname[])
// 0x478d80
static cell AMX_NATIVE_CALL n_GetSVarInt(AMX *amx, cell *params)
{
	char *szVarName;
	amx_StrParam(amx, params[1], szVarName);
	if(!szVarName) return 0;

	return ServerVars.GetInt(szVarName);
}

//----------------------------------------------------------------------------------

// native GetSVarFloat(varname[])
// 0x478e00
static cell AMX_NATIVE_CALL n_GetSVarFloat(AMX *amx, cell *params)
{
	char *szVarName;
	amx_StrParam(amx, params[1], szVarName);
	if(!szVarName) return 0;

	float fValue = ServerVars.GetFloat(szVarName);
	return amx_ftoc(fValue);
}

//----------------------------------------------------------------------------------

// native GetSVarString(varname[], string_return[], len)
// 0x478e80
static cell AMX_NATIVE_CALL n_GetSVarString(AMX *amx, cell *params)
{
	char *szVarName;
	amx_StrParam(amx, params[1], szVarName);
	if(!szVarName) return 0;

	char *szValue = ServerVars.GetString(szVarName);
	if(!szValue) return 0;

	return set_amxstring(amx, params[2], szValue, params[3]);
}

//----------------------------------------------------------------------------------

// native DeleteSVar(varname[])
// 0x478f20
static cell AMX_NATIVE_CALL n_DeleteSVar(AMX *amx, cell *params)
{
	char *szVarName;
	amx_StrParam(amx, params[1], szVarName);
	if(!szVarName) return 0;

	return ServerVars.Delete(szVarName);
}

//----------------------------------------------------------------------------------

// native GetSVarType(varname[])
// 0x478fa0
static cell AMX_NATIVE_CALL n_GetSVarType(AMX *amx, cell *params)
{
	char *szVarName;
	amx_StrParam(amx, params[1], szVarName);
	if(!szVarName) return 0;

	return ServerVars.GetType(szVarName);
}

//----------------------------------------------------------------------------------

// native GetSVarNameAtIndex(index, ret_varname[], ret_len)
// 0x479020
static cell AMX_NATIVE_CALL n_GetSVarNameAtIndex(AMX *amx, cell *params)
{
	char *szName = ServerVars.GetNameAtIndex(params[1]);
	if(!szName) {
		set_amxstring(amx, params[2], szEmptyString, params[3]);
		return 0;
	}
	return set_amxstring(amx, params[2], szName, params[3]);
}

//----------------------------------------------------------------------------------

// native GetSVarsUpperIndex()
// 0x479070
static cell AMX_NATIVE_CALL n_GetSVarsUpperIndex(AMX *amx, cell *params)
{
	return ServerVars.GetUpperIndex();
}

//----------------------------------------------------------------------------------

// native GetPlayerWeaponState(playerid)
// 0x479080
static cell AMX_NATIVE_CALL n_GetPlayerWeaponState(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(pPlayer->GetState() != PLAYER_STATE_ONFOOT) return -1;
		return pPlayer->m_aimSync.byteWeaponState;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetVehicleDamageStatus(vehicleid, &panels, &doors, &lights, &tires)
// 0x4790e0
static cell AMX_NATIVE_CALL n_GetVehicleDamageStatus(AMX *amx, cell *params)
{
	if(pNetGame)
	{
		CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
		if(pVehiclePool)
		{
			if(pVehiclePool->GetSlotState((VEHICLEID)params[1]))
			{
				CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);

				cell* cptr;
				amx_GetAddr(amx, params[2], &cptr);
				*cptr = pVehicle->m_dwPanelDamageStatus;
				amx_GetAddr(amx, params[3], &cptr);
				*cptr = pVehicle->m_dwDoorDamageStatus;
				amx_GetAddr(amx, params[4], &cptr);
				*cptr = pVehicle->m_byteLightDamageStatus;
				amx_GetAddr(amx, params[5], &cptr);
				*cptr = pVehicle->m_byteTireDamageStatus;

				return 1;
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native UpdateVehicleDamageStatus(vehicleid, panels, doors, lights, tires)
// 0x4791c0
static cell AMX_NATIVE_CALL n_UpdateVehicleDamageStatus(AMX *amx, cell *params)
{
	if(pNetGame)
	{
		CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
		if(pVehiclePool)
		{
			if(pVehiclePool->GetSlotState((VEHICLEID)params[1]))
			{
				CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);

				pVehicle->SetDamageStatus(INVALID_PLAYER_ID, (DWORD)params[2], (DWORD)params[3], (BYTE)params[4], (BYTE)params[5]);

				return 1;
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerAttachedObject(playerid, index, modelid, bone, Float:fOffsetX = 0.0, Float:fOffsetY = 0.0, Float:fOffsetZ = 0.0, Float:fRotX = 0.0, Float:fRotY = 0.0, Float:fRotZ = 0.0, Float:fScaleX = 1.0, Float:fScaleY = 1.0, Float:fScaleZ = 1.0, materialcolor1 = 0, materialcolor2 = 0)
// 0x479230
static cell AMX_NATIVE_CALL n_SetPlayerAttachedObject(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool && pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
		ATTACHED_OBJECT Attached;

		Attached.iModel = params[3];
		Attached.iBone = params[4];
		Attached.vecOffset.X = amx_ctof(params[5]);
		Attached.vecOffset.Y = amx_ctof(params[6]);
		Attached.vecOffset.Z = amx_ctof(params[7]);
		Attached.vecRotation.X = amx_ctof(params[8]);
		Attached.vecRotation.Y = amx_ctof(params[9]);
		Attached.vecRotation.Z = amx_ctof(params[10]);
		Attached.vecScale.X = amx_ctof(params[11]);
		Attached.vecScale.Y = amx_ctof(params[12]);
		Attached.vecScale.Z = amx_ctof(params[13]);
		Attached.dwMaterialColor1 = ARGB_TO_ABGR((DWORD)params[14]);
		Attached.dwMaterialColor2 = ARGB_TO_ABGR((DWORD)params[15]);

		pPlayer->SetAttachedObject(params[2], &Attached);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native RemovePlayerAttachedObject(playerid, index)
// 0x479330
static cell AMX_NATIVE_CALL n_RemovePlayerAttachedObject(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
		{
			CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
			pPlayer->RemoveAttachedObject(params[2]);

			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsPlayerAttachedObjectSlotUsed(playerid, index)
// 0x479390
static cell AMX_NATIVE_CALL n_IsPlayerAttachedObjectSlotUsed(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(!pPlayer) return 0;
		if(pPlayer->IsAttachedObjectSlotUsed(params[2])) return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native HTTP(index, type, url[], data[], callback[])
// 0x4793f0
static cell AMX_NATIVE_CALL n_HTTP(AMX *amx, cell *params)
{
	if(!pNetGame) return 0;

	char *szUrl;
	char *szData;
	char *szCallback;
	bool bNoCallback = false;
	int iIndex = params[1];
	int iType = params[2];

	amx_StrParam(amx, params[3], szUrl);
	amx_StrParam(amx, params[4], szData);
	amx_StrParam(amx, params[5], szCallback);

	if(!szUrl) return 0;
	if(!szCallback || !strlen(szCallback)) bNoCallback = true;

	return pNetGame->GetHttpRequests()->New(iIndex, iType, szUrl, szData, 0, bNoCallback, amx, szCallback);
}

//----------------------------------------------------------------------------------

// native SendClientCheck(playerid, type, memAddr, memOffset, byteCount)
// 0x479570
static cell AMX_NATIVE_CALL n_SendClientCheck(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
		{
			CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
			if(pPlayer) pPlayer->SendClientCheck((BYTE)params[2], params[3], (WORD)params[4], (WORD)params[5]);

			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native DisableRemoteVehicleCollisions(playerid, disable)
// 0x4795e0
static cell AMX_NATIVE_CALL n_DisableRemoteVehicleCollisions(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		RakNet::BitStream bsData;
		if(params[2]) bsData.Write(true);
		else bsData.Write(false);
		pNetGame->SendRPC(RPC_ScrDisableVehicleCollisions, &bsData, (PLAYERID)params[1], 2);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native CreateActor(modelid, Float:X, Float:Y, Float:Z, Float:Rotation)
// 0x4796c0
static cell AMX_NATIVE_CALL n_CreateActor(AMX *amx, cell *params)
{
	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	return pNetGame->GetActorPool()->New((int)params[1], &vecPos, amx_ctof(params[5]));
}

//----------------------------------------------------------------------------------

// native DestroyActor(actorid)
// 0x479700
static cell AMX_NATIVE_CALL n_DestroyActor(AMX *amx, cell *params)
{
	CActorPool *pActorPool = pNetGame->GetActorPool();
	if (pActorPool->GetSlotState((WORD)params[1]))
	{
		pActorPool->Delete((WORD)params[1]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetActorPos(actorid, &Float:X, &Float:Y, &Float:Z)
// 0x479740
static cell AMX_NATIVE_CALL n_GetActorPos(AMX *amx, cell *params)
{
	CActorPool *pActorPool = pNetGame->GetActorPool();
	if(!pActorPool) return 0;
	if(!pActorPool->GetSlotState((WORD)params[1])) return 0;

	CActor *pActor = pActorPool->GetAt((WORD)params[1]);
	if (pActor)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pActor->m_vecPos.X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(pActor->m_vecPos.Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(pActor->m_vecPos.Z);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetActorFacingAngle(actorid, &Float:Ang)
// 0x4797f0
static cell AMX_NATIVE_CALL n_GetActorFacingAngle(AMX *amx, cell *params)
{
	CActor *pActor = pNetGame->GetActorPool()->GetAt((WORD)params[1]);
	if (pActor)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pActor->m_fRotation);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetActorVirtualWorld(actorid, vworld)
// 0x479850
static cell AMX_NATIVE_CALL n_SetActorVirtualWorld(AMX *amx, cell *params)
{
	if(!pNetGame) return 0;

	if (pNetGame->GetActorPool()->GetSlotState((WORD)params[1]))
	{
		pNetGame->GetActorPool()->SetVirtualWorld((WORD)params[1], params[2]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetActorVirtualWorld(actorid)
// 0x479890
static cell AMX_NATIVE_CALL n_GetActorVirtualWorld(AMX *amx, cell *params)
{
	if(!pNetGame) return 0;

	if (pNetGame->GetActorPool()->GetSlotState((WORD)params[1]))
	{
		return pNetGame->GetActorPool()->GetVirtualWorld((WORD)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native ApplyActorAnimation(actorid, animlib[], animname[], Float:fDelta, loop, lockx, locky, freeze, time)
// 0x4798d0
static cell AMX_NATIVE_CALL n_ApplyActorAnimation(AMX *amx, cell *params)
{
	CActorPool *pActorPool = pNetGame->GetActorPool();
	if(!pActorPool) return 0;
	if(!pActorPool->GetSlotState((WORD)params[1])) return 0;

	char *szAnimLib;
	char *szAnimName;
	amx_StrParam(amx, params[2], szAnimLib);
	amx_StrParam(amx, params[3], szAnimName);
	if(!szAnimLib || !szAnimName) return 0;

	CActor *pActor = pActorPool->GetAt((WORD)params[1]);
	if(!pActor) return 0;

	pActor->ApplyAnimation(szAnimLib, szAnimName, amx_ctof(params[4]), params[5] != 0, params[6] != 0, params[7] != 0, params[8] != 0, params[9]);

	return 1;
}

//----------------------------------------------------------------------------------

// native ClearActorAnimations(actorid)
// 0x479a30
static cell AMX_NATIVE_CALL n_ClearActorAnimations(AMX *amx, cell *params)
{
	if(pNetGame->GetActorPool())
	{
		if(pNetGame->GetActorPool()->GetSlotState((WORD)params[1]))
		{
			pNetGame->GetActorPool()->GetAt((WORD)params[1])->ClearAnimations();

			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetActorHealth(actorid, &Float:health)
// 0x479a90
static cell AMX_NATIVE_CALL n_GetActorHealth(AMX *amx, cell *params)
{
	if(!pNetGame->GetActorPool()) return 0;

	CActor *pActor = pNetGame->GetActorPool()->GetAt((WORD)params[1]);
	if(pActor)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pActor->m_fHealth);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetActorHealth(actorid, Float:health)
// 0x479af0
static cell AMX_NATIVE_CALL n_SetActorHealth(AMX *amx, cell *params)
{
	if(pNetGame->GetActorPool())
	{
		CActor *pActor = pNetGame->GetActorPool()->GetAt((WORD)params[1]);
		if(pActor)
		{
			pActor->SetHealth(amx_ctof(params[2]));

			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsValidActor(actorid)
// 0x479b30
static cell AMX_NATIVE_CALL n_IsValidActor(AMX *amx, cell *params)
{
	if(pNetGame->GetActorPool())
	{
		if(pNetGame->GetActorPool()->GetSlotState((WORD)params[1]))
		{
			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetActorInvulnerable(actorid, invulnerable = true)
// 0x479b70
static cell AMX_NATIVE_CALL n_SetActorInvulnerable(AMX *amx, cell *params)
{
	if(pNetGame->GetActorPool())
	{
		CActor *pActor = pNetGame->GetActorPool()->GetAt((WORD)params[1]);
		if(pActor)
		{
			pActor->m_bInvulnerable = (params[2] != 0);

			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsActorInvulnerable(actorid)
// 0x479bb0
static cell AMX_NATIVE_CALL n_IsActorInvulnerable(AMX *amx, cell *params)
{
	if(pNetGame->GetActorPool())
	{
		CActor *pActor = pNetGame->GetActorPool()->GetAt((WORD)params[1]);
		if(pActor)
		{
			return (pActor->m_bInvulnerable != false);
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native AddCharModel(baseid, newid, dffname[], txdname[])
// 0x479bf0
static cell AMX_NATIVE_CALL n_AddCharModel(AMX *amx, cell *params)
{
	if(!pArtwork) return 0;

	int iBaseID = params[1];
	int iNewID = params[2];
	char *szDffName;
	char *szTxdName;

	amx_StrParam(amx, params[3], szDffName);
	if(!szDffName) return 0;
	amx_StrParam(amx, params[4], szTxdName);
	if(!szTxdName) return 0;

	return pArtwork->AddModel(ARTWORK_TYPE_CHAR, -1, iBaseID, iNewID, szDffName, szTxdName, 0, 0);
}

//----------------------------------------------------------------------------------

// native AddSimpleModel(virtualworld, baseid, newid, dffname[], txdname[])
// 0x479cf0
static cell AMX_NATIVE_CALL n_AddSimpleModel(AMX *amx, cell *params)
{
	if(!pArtwork) return 0;

	int iVirtualWorld = params[1];
	int iBaseID = params[2];
	int iNewID = params[3];
	char *szDffName;
	char *szTxdName;

	amx_StrParam(amx, params[4], szDffName);
	if(!szDffName) return 0;
	amx_StrParam(amx, params[5], szTxdName);
	if(!szTxdName) return 0;

	return pArtwork->AddModel(ARTWORK_TYPE_SIMPLE, iVirtualWorld, iBaseID, iNewID, szDffName, szTxdName, 0, 0);
}

//----------------------------------------------------------------------------------

// native AddSimpleModelTimed(virtualworld, baseid, newid, dffname[], txdname[], timeon, timeoff)
// 0x479df0
static cell AMX_NATIVE_CALL n_AddSimpleModelTimed(AMX *amx, cell *params)
{
	if(!pArtwork) return 0;

	int iVirtualWorld = params[1];
	int iBaseID = params[2];
	int iNewID = params[3];
	char *szDffName;
	char *szTxdName;

	amx_StrParam(amx, params[4], szDffName);
	if(!szDffName) return 0;
	amx_StrParam(amx, params[5], szTxdName);
	if(!szTxdName) return 0;

	BYTE byteTimeOn = (BYTE)params[6];
	BYTE byteTimeOff = (BYTE)params[7];

	return pArtwork->AddModel(ARTWORK_TYPE_SIMPLE, iVirtualWorld, iBaseID, iNewID, szDffName, szTxdName, byteTimeOn, byteTimeOff);
}

//----------------------------------------------------------------------------------

// native FindModelFileNameFromCRC(crc, retstr[], retstr_size)
// 0x479f10
static cell AMX_NATIVE_CALL n_FindModelFileNameFromCRC(AMX *amx, cell *params)
{
	if(!pArtwork) return 0;

	DWORD dwChecksum = (DWORD)params[1];
	ARTWORK_MODEL *pModel = pArtwork->FindByDff(dwChecksum);
	if(pModel)
	{
		cell *cptr;
		amx_GetAddr(amx, params[2], &cptr);
		amx_SetString(cptr, pModel->szDffName, 0, 0, params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native FindTextureFileNameFromCRC(crc, retstr[], retstr_size)
// 0x479f70
static cell AMX_NATIVE_CALL n_FindTextureFileNameFromCRC(AMX *amx, cell *params)
{
	if(!pArtwork) return 0;

	DWORD dwChecksum = (DWORD)params[1];
	ARTWORK_MODEL *pModel = pArtwork->FindByTxd(dwChecksum);
	if(pModel)
	{
		cell *cptr;
		amx_GetAddr(amx, params[2], &cptr);
		amx_SetString(cptr, pModel->szTxdName, 0, 0, params[3]);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native RedirectDownload(playerid, url[])
// 0x479fe0
static cell AMX_NATIVE_CALL n_RedirectDownload(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(!pArtwork || !pPlayer) return 0;

	char *szUrl;
	amx_StrParam(amx, params[2], szUrl);
	if(!szUrl) return 0;

	pPlayer->m_pFileTransfer->SendUrl(szUrl);

	return 1;
}

//----------------------------------------------------------------------------------

// native GetPlayerCustomSkin(playerid)
// 0x47a0c0
static cell AMX_NATIVE_CALL n_GetPlayerCustomSkin(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(pPlayer)
		{
			return pPlayer->GetSpawnInfo()->iCustomModel;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native LinkVehicleToInterior(vehicleid, interiorid)
// 0x47a120
static cell AMX_NATIVE_CALL n_LinkVehicleToInterior(AMX *amx, cell *params)
{
	CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1]);
	if(pVehicle != NULL)
	{
		pVehicle->SetVehicleInterior(params[2]);

		RakNet::BitStream bsData;
		bsData.Write((VEHICLEID)params[1]);
		bsData.Write((BYTE)params[2]);
		pNetGame->BroadcastVehicleRPC(RPC_ScrLinkVehicleToInterior, &bsData, (VEHICLEID)params[1], INVALID_PLAYER_ID);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerWorldBounds(playerid, Float:x_max, Float:x_min, Float:y_max, Float:y_min)
// 0x47a230
static cell AMX_NATIVE_CALL n_SetPlayerWorldBounds(AMX *amx, cell *params)
{
	RakNet::BitStream bsBounds;
	float fBounds[4];

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(!pPlayer) return 0;

	fBounds[0] = amx_ctof(params[2]);
	fBounds[1] = amx_ctof(params[3]);
	fBounds[2] = amx_ctof(params[4]);
	fBounds[3] = amx_ctof(params[5]);

	bsBounds.Write(fBounds[0]);
	bsBounds.Write(fBounds[1]);
	bsBounds.Write(fBounds[2]);
	bsBounds.Write(fBounds[3]);
	pNetGame->SendRPC(RPC_ScrSetPlayerWorldBounds, &bsBounds, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SpawnPlayer(playerid)
// 0x47a380
static cell AMX_NATIVE_CALL n_SpawnPlayer(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(pPlayer) pPlayer->m_bSpawnRequested = TRUE;

		RakNet::BitStream bsData;
		bsData.Write((int)2); // 2 - overwrite default behaviour
		pNetGame->SendRPC(RPC_RequestSpawn, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerName(playerid, name[])
// 0x47a490
static cell AMX_NATIVE_CALL n_SetPlayerName(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		char *szNewNick;
		char szOldNick[MAX_PLAYER_NAME+1];
		amx_StrParam(amx, params[2], szNewNick);

		if(ContainsInvalidNickChars(szNewNick)) return -1;

		PLAYERID PlayerID = (PLAYERID)params[1];
		BYTE byteNickLen = strlen(szNewNick);
		BYTE byteSuccess;

		if(byteNickLen > MAX_PLAYER_NAME) return -1;

		strncpy(szOldNick, pNetGame->GetPlayerPool()->GetPlayerName(PlayerID), MAX_PLAYER_NAME);

		if(byteNickLen == 0 || pNetGame->GetPlayerPool()->IsNickInUse(szNewNick)) {
			byteSuccess = 0;
		} else {
			byteSuccess = 1;
		}

		RakNet::BitStream bsData;
		bsData.Write(PlayerID);
		bsData.Write(byteNickLen);
		bsData.Write(szNewNick, byteNickLen);
		bsData.Write(byteSuccess);

		if(byteSuccess) {
			pNetGame->GetPlayerPool()->SetPlayerName(PlayerID, szNewNick);
			if(pConsole && pConsole->GetIntVariable("chatlogging")) {
				logprintf("[nick] %s nick changed to %s", szOldNick, szNewNick);
			}
			pNetGame->BroadcastRPC(RPC_ScrSetPlayerName, &bsData, INVALID_PLAYER_ID);
		}

		return byteSuccess;
	}
	else return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerSkin(playerid, skinid)
// 0x47a6b0
static cell AMX_NATIVE_CALL n_SetPlayerSkin(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()) return 0;
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		int iSkin = params[2];
		int iBaseSkin;
		if(pArtwork && iSkin > 20000 && (iBaseSkin = pArtwork->GetBaseID(iSkin)) != -1) {
			pPlayer->m_SpawnInfo.iSkin = iBaseSkin;
			pPlayer->m_SpawnInfo.iCustomModel = iSkin;
		} else {
			pPlayer->m_SpawnInfo.iSkin = iSkin;
			pPlayer->m_SpawnInfo.iCustomModel = 0;
		}

		if(pPlayer->m_bHasSpawnInfo)
		{
			RakNet::BitStream bsData;
			bsData.Write((PLAYERID)params[1]);
			bsData.Write(pPlayer->m_SpawnInfo.iSkin);
			bsData.Write(pPlayer->m_SpawnInfo.iCustomModel);
			pNetGame->BroadcastPlayerRPC(RPC_ScrSetPlayerSkin, &bsData, (PLAYERID)params[1]);
			pNetGame->SendRPC(RPC_ScrSetPlayerSkin, &bsData, (PLAYERID)params[1], 2);

			bsData.Reset();
			bsData.Write((char *)&pPlayer->m_SpawnInfo, sizeof(PLAYER_SPAWN_INFO));
			pNetGame->SendRPC(RPC_ScrSetSpawnInfo, &bsData, (PLAYERID)params[1], 2);
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native TogglePlayerSpectating(playerid, toggle)
// 0x47a8a0
static cell AMX_NATIVE_CALL n_TogglePlayerSpectating(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		pPlayer->m_SpectateID = 0xFFFFFFFF;
		pPlayer->m_byteSpectateType = SPECTATE_TYPE_NONE;

		RakNet::BitStream bsData;
		bsData.Write(params[2]);
		pNetGame->SendRPC(RPC_ScrTogglePlayerSpectating, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerSpectateVehicle(playerid, targetvehicleid, mode)
// 0x47a9b0
static cell AMX_NATIVE_CALL n_PlayerSpectateVehicle(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]) && pNetGame->GetVehiclePool()->GetSlotState((VEHICLEID)params[2]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		pPlayer->m_SpectateID = (VEHICLEID)params[2];
		pPlayer->m_byteSpectateType = SPECTATE_TYPE_VEHICLE;

		CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[2]);
		pPlayer->UpdatePosition(pVehicle->m_matWorld.pos.X, pVehicle->m_matWorld.pos.Y, pVehicle->m_matWorld.pos.Z, true);
		pPlayer->SetExpectedPosition(pVehicle->m_matWorld.pos.X, pVehicle->m_matWorld.pos.Y, pVehicle->m_matWorld.pos.Z);
		pPlayer->SetState(PLAYER_STATE_SPECTATING);

		RakNet::BitStream bsData;
		bsData.Write((VEHICLEID)params[2]);
		bsData.Write((BYTE)params[3]);
		pNetGame->SendRPC(RPC_ScrPlayerSpectateVehicle, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerSpectatePlayer(playerid, targetplayerid, mode)
// 0x47ab50
static cell AMX_NATIVE_CALL n_PlayerSpectatePlayer(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]) && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[2]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		pPlayer->m_SpectateID = (PLAYERID)params[2];
		pPlayer->m_byteSpectateType = SPECTATE_TYPE_PLAYER;

		CPlayer *pTarget = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[2]);
		pPlayer->UpdatePosition(pTarget->m_vecPos.X, pTarget->m_vecPos.Y, pTarget->m_vecPos.Z, true);
		pPlayer->SetExpectedPosition(pTarget->m_vecPos.X, pTarget->m_vecPos.Y, pTarget->m_vecPos.Z);
		pPlayer->SetState(PLAYER_STATE_SPECTATING);

		RakNet::BitStream bsData;
		bsData.Write((PLAYERID)params[2]);
		bsData.Write((BYTE)params[3]);
		pNetGame->SendRPC(RPC_ScrPlayerSpectatePlayer, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerTeam(playerid, teamid)
// 0x47ad00
static cell AMX_NATIVE_CALL n_SetPlayerTeam(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		pPlayer->m_SpawnInfo.byteTeam = (BYTE)params[2];

		RakNet::BitStream bsData;
		bsData.Write((PLAYERID)params[1]);
		bsData.Write((BYTE)params[2]);
		pNetGame->BroadcastRPC(RPC_ScrSetPlayerTeam, &bsData, INVALID_PLAYER_ID);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerPos(playerid, Float:x, Float:y, Float:z)
// 0x47ae30
static cell AMX_NATIVE_CALL n_SetPlayerPos(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		VECTOR vecPos;
		vecPos.X = amx_ctof(params[2]);
		vecPos.Y = amx_ctof(params[3]);
		vecPos.Z = amx_ctof(params[4]);

		RakNet::BitStream bsData;
		bsData.Write(vecPos.X);
		bsData.Write(vecPos.Y);
		bsData.Write(vecPos.Z);
		pNetGame->SendRPC(RPC_ScrSetPlayerPosition, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerPosFindZ(playerid, Float:x, Float:y, Float:z)
// 0x47af60
static cell AMX_NATIVE_CALL n_SetPlayerPosFindZ(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		VECTOR vecPos;
		vecPos.X = amx_ctof(params[2]);
		vecPos.Y = amx_ctof(params[3]);
		vecPos.Z = amx_ctof(params[4]);

		RakNet::BitStream bsData;
		bsData.Write(vecPos.X);
		bsData.Write(vecPos.Y);
		bsData.Write(vecPos.Z);
		pNetGame->SendRPC(RPC_ScrSetPlayerPositionFindZ, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerHealth(playerid, Float:health)
// 0x47b090
static cell AMX_NATIVE_CALL n_SetPlayerHealth(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{

		float fHealth = amx_ctof(params[2]);
		RakNet::BitStream bsData;
		bsData.Write(fHealth);
		pNetGame->SendRPC(RPC_ScrSetPlayerHealth, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PutPlayerInVehicle(playerid, vehicleid, seatid)
// 0x47b180
static cell AMX_NATIVE_CALL n_PutPlayerInVehicle(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool() || !pNetGame->GetVehiclePool()) return 0;
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]) ||
		!pNetGame->GetVehiclePool()->GetSlotState((VEHICLEID)params[2])) return 0;

	RakNet::BitStream bsData;
	bsData.Write((VEHICLEID)params[2]);
	bsData.Write((BYTE)params[3]);

	CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[2]);
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(!pVehicle || !pPlayer) return 0;

	pPlayer->StreamVehicleIn((VEHICLEID)params[2], false);
	if((WORD)params[3] == 0) pVehicle->m_DriverID = (PLAYERID)params[1];
	pPlayer->m_VehicleID = (VEHICLEID)params[2];
	pPlayer->UpdatePosition(pVehicle->m_matWorld.pos.X, pVehicle->m_matWorld.pos.Y, pVehicle->m_matWorld.pos.Z, true);
	pPlayer->SetExpectedPosition(pVehicle->m_matWorld.pos.X, pVehicle->m_matWorld.pos.Y, pVehicle->m_matWorld.pos.Z);

	pNetGame->SendRPC(RPC_ScrPutPlayerInVehicle, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SendPlayerMessageToPlayer(playerid, senderid, message[])
// 0x47b370
static cell AMX_NATIVE_CALL n_SendPlayerMessageToPlayer(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		if(!pPlayerPool->GetSlotState((PLAYERID)params[2])) return 0;

		char *szMessage;
		amx_StrParam(amx, params[3], szMessage);
		if(!szMessage) szMessage = szEmptyString;

		BYTE byteTextLen = strlen(szMessage);
		RakNet::BitStream bsData;
		bsData.Write((PLAYERID)params[2]);
		bsData.Write(byteTextLen);
		bsData.Write(szMessage, byteTextLen);
		pNetGame->SendRPC(RPC_Chat, &bsData, (PLAYERID)params[1], 3);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SendPlayerMessageToAll(senderid, message[])
// 0x47b4f0
static cell AMX_NATIVE_CALL n_SendPlayerMessageToAll(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		char *szMessage;
		amx_StrParam(amx, params[2], szMessage);
		if(!szMessage) szMessage = szEmptyString;

		BYTE byteTextLen = strlen(szMessage);
		RakNet::BitStream bsData;
		bsData.Write((PLAYERID)params[1]);
		bsData.Write(byteTextLen);
		bsData.Write(szMessage, byteTextLen);
		pNetGame->BroadcastRPC(RPC_Chat, &bsData, INVALID_PLAYER_ID, 3);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SendDeathMessage(killer, killee, weapon)
// 0x47b650
static cell AMX_NATIVE_CALL n_SendDeathMessage(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	bsData.Write((PLAYERID)params[1]);
	bsData.Write((PLAYERID)params[2]);
	bsData.Write((BYTE)params[3]);
	pNetGame->BroadcastRPC(RPC_ScrDeathMessage, &bsData, INVALID_PLAYER_ID, 3);
	return 1;
}

//----------------------------------------------------------------------------------

// native SendDeathMessageToPlayer(playerid, killer, killee, weapon)
// 0x47b730
static cell AMX_NATIVE_CALL n_SendDeathMessageToPlayer(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	bsData.Write((PLAYERID)params[2]);
	bsData.Write((PLAYERID)params[3]);
	bsData.Write((BYTE)params[4]);
	pNetGame->SendRPC(RPC_ScrDeathMessage, &bsData, (PLAYERID)params[1], 3);
	return 1;
}

//----------------------------------------------------------------------------------

// native GameTextForAll(const string[], time, style)
// 0x47b810
static cell AMX_NATIVE_CALL n_GameTextForAll(AMX *amx, cell *params)
{
	char *szMessage;
	int iLength;
	int iTime;
	int iStyle;

	amx_StrParam(amx, params[1], szMessage);
	iTime = params[2];
	iStyle = params[3];
	if(!szMessage) szMessage = szEmptyString;
	iLength = strlen(szMessage);
	if(!iLength) return 0;

	RakNet::BitStream bsData;
	bsData.Write(iStyle);
	bsData.Write(iTime);
	bsData.Write(iLength);
	bsData.Write(szMessage, iLength);
	pNetGame->BroadcastRPC(RPC_ScrDisplayGametext, &bsData, INVALID_PLAYER_ID, 3);
	return 1;
}

//----------------------------------------------------------------------------------

// native GameTextForPlayer(playerid, const string[], time, style)
// 0x47b970
static cell AMX_NATIVE_CALL n_GameTextForPlayer(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
		{
			char *szMessage;
			int iLength;
			int iTime;
			int iStyle;

			amx_StrParam(amx, params[2], szMessage);
			iTime = params[3];
			iStyle = params[4];
			if(!szMessage) szMessage = szEmptyString;
			iLength = strlen(szMessage);
			if(iLength)
			{
				RakNet::BitStream bsData;
				bsData.Write(iStyle);
				bsData.Write(iTime);
				bsData.Write(iLength);
				bsData.Write(szMessage, iLength);
				pNetGame->SendRPC(RPC_ScrDisplayGametext, &bsData, (PLAYERID)params[1], 3);
				return 1;
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerInterior(playerid, interiorid)
// 0x47bb00
static cell AMX_NATIVE_CALL n_SetPlayerInterior(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	bsData.Write((BYTE)params[2]);
	pNetGame->SendRPC(RPC_ScrSetPlayerInterior, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerSpecialAction(playerid, actionid)
// 0x47bbe0
static cell AMX_NATIVE_CALL n_SetPlayerSpecialAction(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	bsData.Write((BYTE)params[2]);
	pNetGame->SendRPC(RPC_ScrSetPlayerSpecialAction, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerCameraPos(playerid, Float:x, Float:y, Float:z)
// 0x47bcc0
static cell AMX_NATIVE_CALL n_SetPlayerCameraPos(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);
	bsData.Write(vecPos.X);
	bsData.Write(vecPos.Y);
	bsData.Write(vecPos.Z);
	pNetGame->SendRPC(RPC_ScrSetPlayerCameraPosition, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerCameraLookAt(playerid, Float:x, Float:y, Float:z, cut)
// 0x47bde0
static cell AMX_NATIVE_CALL n_SetPlayerCameraLookAt(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);
	BYTE byteCutType = (BYTE)params[5];
	if(byteCutType < 1 || byteCutType > 2) byteCutType = 2;
	bsData.Write(vecPos.X);
	bsData.Write(vecPos.Y);
	bsData.Write(vecPos.Z);
	bsData.Write(byteCutType);
	pNetGame->SendRPC(RPC_ScrSetPlayerCameraLookAt, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native AttachCameraToObject(playerid, objectid)
// 0x47bf20
static cell AMX_NATIVE_CALL n_AttachCameraToObject(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;
	if(!pNetGame->GetObjectPool()->GetAt((WORD)params[2])) return 0;

	RakNet::BitStream bsData;
	bsData.Write((WORD)params[2]);
	pNetGame->SendRPC(RPC_ScrAttachCameraToObject, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native AttachCameraToPlayerObject(playerid, playerobjectid)
// 0x47c020
static cell AMX_NATIVE_CALL n_AttachCameraToPlayerObject(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;
	if(!pNetGame->GetObjectPool()->GetAtIndividual((PLAYERID)params[1], (WORD)params[2])) return 0;

	RakNet::BitStream bsData;
	bsData.Write((WORD)params[2]);
	pNetGame->SendRPC(RPC_ScrAttachCameraToObject, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native InterpolateCameraPos(playerid, Float:FromX, Float:FromY, Float:FromZ, Float:ToX, Float:ToY, Float:ToZ, time, cut)
// 0x47c130
static cell AMX_NATIVE_CALL n_InterpolateCameraPos(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	VECTOR vecFrom, vecTo;
	vecFrom.X = amx_ctof(params[2]);
	vecFrom.Y = amx_ctof(params[3]);
	vecFrom.Z = amx_ctof(params[4]);
	vecTo.X = amx_ctof(params[5]);
	vecTo.Y = amx_ctof(params[6]);
	vecTo.Z = amx_ctof(params[7]);
	int iTime = params[8];
	BYTE byteCutType = (BYTE)params[9];
	if(byteCutType < 1 || byteCutType > 2) byteCutType = 2;

	bsData.Write(true);
	bsData.Write(vecFrom.X);
	bsData.Write(vecFrom.Y);
	bsData.Write(vecFrom.Z);
	bsData.Write(vecTo.X);
	bsData.Write(vecTo.Y);
	bsData.Write(vecTo.Z);
	bsData.Write(iTime);
	bsData.Write(byteCutType);
	pNetGame->SendRPC(RPC_ScrInterpolateCamera, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native InterpolateCameraLookAt(playerid, Float:FromX, Float:FromY, Float:FromZ, Float:ToX, Float:ToY, Float:ToZ, time, cut)
// 0x47c300
static cell AMX_NATIVE_CALL n_InterpolateCameraLookAt(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	VECTOR vecFrom, vecTo;
	vecFrom.X = amx_ctof(params[2]);
	vecFrom.Y = amx_ctof(params[3]);
	vecFrom.Z = amx_ctof(params[4]);
	vecTo.X = amx_ctof(params[5]);
	vecTo.Y = amx_ctof(params[6]);
	vecTo.Z = amx_ctof(params[7]);
	int iTime = params[8];
	BYTE byteCutType = (BYTE)params[9];
	if(byteCutType < 1 || byteCutType > 2) byteCutType = 2;

	bsData.Write(false);
	bsData.Write(vecFrom.X);
	bsData.Write(vecFrom.Y);
	bsData.Write(vecFrom.Z);
	bsData.Write(vecTo.X);
	bsData.Write(vecTo.Y);
	bsData.Write(vecTo.Z);
	bsData.Write(iTime);
	bsData.Write(byteCutType);
	pNetGame->SendRPC(RPC_ScrInterpolateCamera, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native TogglePlayerControllable(playerid, toggle)
// 0x47c4d0
static cell AMX_NATIVE_CALL n_TogglePlayerControllable(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

	CPlayer *pPlayer = pPlayerPool->GetAt((PLAYERID)params[1]);
	if(pPlayer) pPlayer->m_iControllable = (params[2] != 0);

	RakNet::BitStream bsData;
	bsData.Write((BYTE)params[2]);
	pNetGame->SendRPC(RPC_ScrTogglePlayerControllable, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetVehicleParamsForPlayer(vehicleid, playerid, objective, doorslocked)
// 0x47c5d0
static cell AMX_NATIVE_CALL n_SetVehicleParamsForPlayer(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[2]))
	{
		if(pNetGame->GetVehiclePool()->GetSlotState((VEHICLEID)params[1]))
		{
			RakNet::BitStream bsData;
			bsData.Write((VEHICLEID)params[1]);
			bsData.Write((BYTE)params[3]);
			bsData.Write((BYTE)params[4]);
			pNetGame->SendRPC(RPC_ScrSetVehicleParamsForPlayer, &bsData, (PLAYERID)params[2], 2);
			return 1;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GivePlayerMoney(playerid, money)
// 0x47c710
static cell AMX_NATIVE_CALL n_GivePlayerMoney(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	bsData.Write(params[2]);

	if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		pNetGame->GetPlayerPool()->SetPlayerMoney((PLAYERID)params[1], pNetGame->GetPlayerPool()->GetPlayerMoney((PLAYERID)params[1]) + params[2]);
		pNetGame->SendRPC(RPC_ScrGivePlayerMoney, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerAmmo(playerid, weaponslot, ammo)
// 0x47c820
static cell AMX_NATIVE_CALL n_SetPlayerAmmo(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];
	if(pNetGame->GetPlayerPool()->GetSlotState(PlayerID))
	{
		RakNet::BitStream bsData;
		bsData.Write((BYTE)params[2]);
		bsData.Write((WORD)params[3]);
		pNetGame->SendRPC(RPC_ScrSetPlayerAmmo, &bsData, PlayerID, 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerFacingAngle(playerid, Float:ang)
// 0x47c920
static cell AMX_NATIVE_CALL n_SetPlayerFacingAngle(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	bsData.Write(params[2]);
	pNetGame->SendRPC(RPC_ScrSetPlayerFacingAngle, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native GivePlayerWeapon(playerid, weaponid, ammo)
// 0x47ca00
static cell AMX_NATIVE_CALL n_GivePlayerWeapon(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	bsData.Write(params[2]);
	bsData.Write(params[3]);
	pNetGame->SendRPC(RPC_ScrGivePlayerWeapon, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerArmedWeapon(playerid, weaponid)
// 0x47caf0
static cell AMX_NATIVE_CALL n_SetPlayerArmedWeapon(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	bsData.Write(params[2]);
	pNetGame->SendRPC(RPC_ScrSetPlayerArmedWeapon, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetVehicleZAngle(vehicleid, Float:z_angle)
// 0x47cbd0
static cell AMX_NATIVE_CALL n_SetVehicleZAngle(AMX *amx, cell *params)
{
	if(!pNetGame->GetVehiclePool()) return 0;

	CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt((VEHICLEID)params[1]);
	if(pVehicle)
	{
		if(pVehicle->m_DriverID != INVALID_PLAYER_ID)
		{
			RakNet::BitStream bsData;
			bsData.Write((VEHICLEID)params[1]);
			bsData.Write(params[2]);
			pNetGame->SendRPC(RPC_ScrSetVehicleZAngle, &bsData, pVehicle->m_DriverID, 2);
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayerPlaySound(playerid, soundid, Float:x, Float:y, Float:z)
// 0x47ccf0
static cell AMX_NATIVE_CALL n_PlayerPlaySound(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	bsData.Write(params[2]);
	bsData.Write(params[3]);
	bsData.Write(params[4]);
	bsData.Write(params[5]);
	pNetGame->SendRPC(RPC_ScrPlaySound, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native ShowPlayerNameTagForPlayer(playerid, showplayerid, show)
// 0x47ce10
static cell AMX_NATIVE_CALL n_ShowPlayerNameTagForPlayer(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]) ||
		!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[2])) return 0;

	RakNet::BitStream bsData;
	bsData.Write((PLAYERID)params[2]);
	bsData.Write((BYTE)params[3]);
	pNetGame->SendRPC(RPC_ScrShowPlayerNametagForPlayer, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerArmour(playerid, Float:armour)
// 0x47cf30
static cell AMX_NATIVE_CALL n_SetPlayerArmour(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	float fArmour = amx_ctof(params[2]);
	RakNet::BitStream bsData;
	bsData.Write(fArmour);
	pNetGame->SendRPC(RPC_ScrSetPlayerArmor, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerMarkerForPlayer(playerid, showplayerid, color)
// 0x47d010
static cell AMX_NATIVE_CALL n_SetPlayerMarkerForPlayer(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]) ||
		!pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[2])) return 0;

	RakNet::BitStream bsData;
	bsData.Write((PLAYERID)params[2]);
	bsData.Write(params[3]);
	pNetGame->SendRPC(RPC_ScrSetPlayerColor, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerMapIcon(playerid, iconid, Float:x, Float:y, Float:z, markertype, color, style)
// 0x47d130
static cell AMX_NATIVE_CALL n_SetPlayerMapIcon(AMX *amx, cell *params)
{
	if((BYTE)params[2] >= 100) return 0;

	RakNet::BitStream bsData;
	if(!pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])) return 0;

	bsData.Write((BYTE)params[2]);
	bsData.Write(params[3]);
	bsData.Write(params[4]);
	bsData.Write(params[5]);
	bsData.Write((BYTE)params[6]);
	bsData.Write(params[7]);
	bsData.Write((BYTE)params[8]);
	pNetGame->SendRPC(RPC_ScrSetPlayerMapIcon, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native RemovePlayerMapIcon(playerid, iconid)
// 0x47d2c0
static cell AMX_NATIVE_CALL n_RemovePlayerMapIcon(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]))
	{
		if((BYTE)params[2] >= 100) return 0;

		RakNet::BitStream bsData;
		bsData.Write((BYTE)params[2]);
		pNetGame->SendRPC(RPC_ScrRemovePlayerMapIcon, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerWeather(playerid, weatherid)
// 0x47d3b0
static cell AMX_NATIVE_CALL n_SetPlayerWeather(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	bsData.Write((BYTE)params[2]);
	pNetGame->SendRPC(RPC_ScrSetWeather, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native ApplyAnimation(playerid, animlib[], animname[], Float:fDelta, loop, lockx, locky, freeze, time, forcesync)
// 0x47d490
static cell AMX_NATIVE_CALL n_ApplyAnimation(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	char *szAnimLib;
	char *szAnimName;
	BYTE byteAnimLibLen;
	BYTE byteAnimNameLen;

	if(!pPlayerPool || !pPlayerPool->GetSlotState((PLAYERID)params[1])) return 1;

	amx_StrParam(amx, params[2], szAnimLib);
	amx_StrParam(amx, params[3], szAnimName);

	byteAnimLibLen = strlen(szAnimLib);
	byteAnimNameLen = strlen(szAnimName);

	float fS = amx_ctof(params[4]);
	bool bLoop = params[5] != 0;
	bool bLockX = params[6] != 0;
	bool bLockY = params[7] != 0;
	bool bFreeze = params[8] != 0;
	int iTime = params[9];
	int iForceSync = params[10];

	bsData.Write((PLAYERID)params[1]);
	bsData.Write(byteAnimLibLen);
	bsData.Write(szAnimLib, byteAnimLibLen);
	bsData.Write(byteAnimNameLen);
	bsData.Write(szAnimName, byteAnimNameLen);
	bsData.Write(fS);
	bsData.Write(bLoop);
	bsData.Write(bLockX);
	bsData.Write(bLockY);
	bsData.Write(bFreeze);
	bsData.Write(iTime);

	if(iForceSync || pPlayerPool->IsNPC((PLAYERID)params[1])) {
		pNetGame->BroadcastPlayerRPC(RPC_ScrApplyAnimation, &bsData, (PLAYERID)params[1]);
	}
	if(iForceSync == 0 || iForceSync == 1) {
		pNetGame->SendRPC(RPC_ScrApplyAnimation, &bsData, (PLAYERID)params[1], 2);
	}
	return 1;
}

//----------------------------------------------------------------------------------

// native ClearAnimations(playerid, forcesync)
// 0x47d7a0
static cell AMX_NATIVE_CALL n_ClearAnimations(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool || !pPlayerPool->GetSlotState((PLAYERID)params[1])) return 1;

	int iForceSync = params[2];
	bsData.Write((PLAYERID)params[1]);

	if(iForceSync || pPlayerPool->IsNPC((PLAYERID)params[1])) {
		pNetGame->BroadcastPlayerRPC(RPC_ScrClearAnimations, &bsData, (PLAYERID)params[1]);
	}
	pNetGame->SendRPC(RPC_ScrClearAnimations, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native AttachTrailerToVehicle(trailerid, vehicleid)
// 0x47d8a0
static cell AMX_NATIVE_CALL n_AttachTrailerToVehicle(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	if(pVehiclePool->GetAt((VEHICLEID)params[1]) && pVehiclePool->GetAt((VEHICLEID)params[2]))
	{
		RakNet::BitStream bsData;
		bsData.Write((VEHICLEID)params[1]);
		bsData.Write((VEHICLEID)params[2]);
		pNetGame->BroadcastVehicleRPC(RPC_ScrAttachTrailerToVehicle, &bsData, (VEHICLEID)params[1], INVALID_PLAYER_ID);
	}
	return 1;
}

//----------------------------------------------------------------------------------

// native DetachTrailerFromVehicle(vehicleid)
// 0x47d9d0
static cell AMX_NATIVE_CALL n_DetachTrailerFromVehicle(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	if(pVehiclePool->GetAt((VEHICLEID)params[1]))
	{
		RakNet::BitStream bsData;
		bsData.Write((VEHICLEID)params[1]);
		pNetGame->BroadcastVehicleRPC(RPC_ScrDetachTrailerFromVehicle, &bsData, (VEHICLEID)params[1], INVALID_PLAYER_ID);
	}
	return 1;
}

//----------------------------------------------------------------------------------

// native SetObjectPos(objectid, Float:X, Float:Y, Float:Z)
// 0x47dab0
static cell AMX_NATIVE_CALL n_SetObjectPos(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	CObject *pObject = pObjectPool->GetAt((WORD)params[1]);
	if(pObject)
	{
		VECTOR vecPos;
		vecPos.X = amx_ctof(params[2]);
		vecPos.Y = amx_ctof(params[3]);
		vecPos.Z = amx_ctof(params[4]);

		pObject->m_matWorld.pos.X = vecPos.X;
		pObject->m_matWorld.pos.Y = vecPos.Y;
		pObject->m_matWorld.pos.Z = vecPos.Z;

		RakNet::BitStream bsData;
		bsData.Write((WORD)params[1]);
		bsData.Write(vecPos.X);
		bsData.Write(vecPos.Y);
		bsData.Write(vecPos.Z);
		pNetGame->BroadcastRPC(RPC_ScrSetObjectPosition, &bsData, INVALID_PLAYER_ID);
	}
	return 1;
}

//----------------------------------------------------------------------------------

// native SetObjectRot(objectid, Float:RotX, Float:RotY, Float:RotZ)
// 0x47dc10
static cell AMX_NATIVE_CALL n_SetObjectRot(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	CObject *pObject = pObjectPool->GetAt((WORD)params[1]);

	VECTOR vecRot;
	vecRot.X = amx_ctof(params[2]);
	vecRot.Y = amx_ctof(params[3]);
	vecRot.Z = amx_ctof(params[4]);

	if(pObject)
	{
		pObject->SetRotation(&vecRot);

		RakNet::BitStream bsData;
		bsData.Write((WORD)params[1]);
		bsData.Write(vecRot.X);
		bsData.Write(vecRot.Y);
		bsData.Write(vecRot.Z);
		pNetGame->BroadcastRPC(RPC_ScrSetObjectRotation, &bsData, INVALID_PLAYER_ID);
	}
	return 1;
}

//----------------------------------------------------------------------------------

// native DestroyObject(objectid)
// 0x47dd60
static cell AMX_NATIVE_CALL n_DestroyObject(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	if(pObjectPool->GetAt((WORD)params[1]))
	{
		pObjectPool->Delete((WORD)params[1]);

		RakNet::BitStream bsData;
		bsData.Write((WORD)params[1]);
		pNetGame->BroadcastRPC(RPC_ScrDestroyObject, &bsData, INVALID_PLAYER_ID);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native MoveObject(objectid, Float:X, Float:Y, Float:Z, Float:Speed, Float:RotX, Float:RotY, Float:RotZ)
// 0x47de70
static cell AMX_NATIVE_CALL n_MoveObject(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	WORD wObjectID = (WORD)params[1];
	CObject *pObject = pObjectPool->GetAt(wObjectID);
	float ret = 0.0f;

	if(pObject)
	{
		if(pObject->IsMoving())
		{
			pObject->Stop();
			RakNet::BitStream bsStop;
			bsStop.Write(wObjectID);
			pNetGame->BroadcastRPC(RPC_ScrStopObject, &bsStop, INVALID_PLAYER_ID);
		}

		RakNet::BitStream bsData;
		float x = amx_ctof(params[2]);
		float y = amx_ctof(params[3]);
		float z = amx_ctof(params[4]);
		float s = amx_ctof(params[5]);
		float rx = amx_ctof(params[6]);
		float ry = amx_ctof(params[7]);
		float rz = amx_ctof(params[8]);

		bsData.Write(wObjectID);
		bsData.Write(pObject->m_matWorld.pos.X);
		bsData.Write(pObject->m_matWorld.pos.Y);
		bsData.Write(pObject->m_matWorld.pos.Z);
		bsData.Write(x);
		bsData.Write(y);
		bsData.Write(z);
		bsData.Write(s);
		bsData.Write(rx);
		bsData.Write(ry);
		bsData.Write(rz);
		pNetGame->BroadcastRPC(RPC_ScrMoveObject, &bsData, INVALID_PLAYER_ID);

		ret = pObject->MoveTo(x, y, z, s, rx, ry, rz);
	}
	return (int)(ret * 1000.0f);
}

//----------------------------------------------------------------------------------

// native StopObject(objectid)
// 0x47e140
static cell AMX_NATIVE_CALL n_StopObject(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	WORD wObjectID = (WORD)params[1];
	CObject *pObject = pObjectPool->GetAt(wObjectID);
	if(pObject && pObject->IsMoving())
	{
		pObject->Stop();

		RakNet::BitStream bsData;
		bsData.Write(wObjectID);
		pNetGame->BroadcastRPC(RPC_ScrStopObject, &bsData, INVALID_PLAYER_ID);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native EditObject(playerid, objectid)
// 0x47e250
static cell AMX_NATIVE_CALL n_EditObject(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		if(!pObjectPool) return 0;

		PLAYERID PlayerID = (PLAYERID)params[1];
		WORD wObjectID = (WORD)params[2];
		CObject *pObject = pObjectPool->GetAt(wObjectID);
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(PlayerID);
		if(pPlayer && pObject)
	{
			RakNet::BitStream bsData;
			bsData.Write(false);
			bsData.Write(wObjectID);
			pNetGame->SendRPC(RPC_EditObject, &bsData, (PLAYERID)params[1], 2);
			pPlayer->m_bEditingObject = TRUE;
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native EditPlayerObject(playerid, objectid)
// 0x47e390
static cell AMX_NATIVE_CALL n_EditPlayerObject(AMX *amx, cell *params)
{
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		if(!pObjectPool) return 0;

		PLAYERID PlayerID = (PLAYERID)params[1];
		WORD wObjectID = (WORD)params[2];
		CObject *pObject = pObjectPool->GetAtIndividual(PlayerID, wObjectID);
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(PlayerID);
		if(pPlayer && pObject)
	{
			RakNet::BitStream bsData;
			bsData.Write(true);
			bsData.Write(wObjectID);
			pNetGame->SendRPC(RPC_EditObject, &bsData, (PLAYERID)params[1], 2);
			pPlayer->m_bEditingObject = TRUE;
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerObjectPos(playerid, objectid, Float:X, Float:Y, Float:Z)
// 0x47e4d0
static cell AMX_NATIVE_CALL n_SetPlayerObjectPos(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool() || !pNetGame->GetObjectPool()) return 0;
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]) ||
		!pNetGame->GetObjectPool()->GetPlayerSlotState((PLAYERID)params[1], (WORD)params[2])) return 0;

	VECTOR vecPos;
	vecPos.X = amx_ctof(params[3]);
	vecPos.Y = amx_ctof(params[4]);
	vecPos.Z = amx_ctof(params[5]);

	RakNet::BitStream bsData;
	bsData.Write((WORD)params[2]);
	bsData.Write(vecPos.X);
	bsData.Write(vecPos.Y);
	bsData.Write(vecPos.Z);
	pNetGame->SendRPC(RPC_ScrSetObjectPosition, &bsData, (PLAYERID)params[1], 2);

	CObject *pObject = pNetGame->GetObjectPool()->GetAtIndividual((PLAYERID)params[1], (WORD)params[2]);
	pObject->m_matWorld.pos.X = vecPos.X;
	pObject->m_matWorld.pos.Y = vecPos.Y;
	pObject->m_matWorld.pos.Z = vecPos.Z;
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerObjectRot(playerid, objectid, Float:RotX, Float:RotY, Float:RotZ)
// 0x47e690
static cell AMX_NATIVE_CALL n_SetPlayerObjectRot(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]) ||
		!pNetGame->GetObjectPool()->GetPlayerSlotState((PLAYERID)params[1], (WORD)params[2])) return 0;

	VECTOR vecRot;
	vecRot.X = amx_ctof(params[3]);
	vecRot.Y = amx_ctof(params[4]);
	vecRot.Z = amx_ctof(params[5]);

	RakNet::BitStream bsData;
	bsData.Write((WORD)params[2]);
	bsData.Write(vecRot.X);
	bsData.Write(vecRot.Y);
	bsData.Write(vecRot.Z);
	pNetGame->SendRPC(RPC_ScrSetObjectRotation, &bsData, (PLAYERID)params[1], 2);

	CObject *pObject = pNetGame->GetObjectPool()->GetAtIndividual((PLAYERID)params[1], (WORD)params[2]);
	if(pObject) pObject->SetRotation(&vecRot);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetPlayerObjectNoCameraCol(playerid, objectid)
// 0x47e860
static cell AMX_NATIVE_CALL n_SetPlayerObjectNoCameraCol(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		if(!pNetGame->GetObjectPool()) return 0;

		CObject *pObject = pNetGame->GetObjectPool()->GetAtIndividual((PLAYERID)params[1], (WORD)params[2]);
		if(!pObject) return 0;

		pObject->m_byteNoCameraCollision = 1;

		RakNet::BitStream bsData;
		bsData.Write((WORD)params[2]);
		pNetGame->SendRPC(RPC_ScrStopObjectCameraCollision, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native DestroyPlayerObject(playerid, objectid)
// 0x47e980
static cell AMX_NATIVE_CALL n_DestroyPlayerObject(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CObjectPool *pObjectPool = pNetGame->GetObjectPool();
		if(pObjectPool->GetAtIndividual((PLAYERID)params[1], (WORD)params[2]) &&
			pObjectPool->DeleteForPlayer((PLAYERID)params[1], (WORD)params[2]))
	{
			RakNet::BitStream bsData;
			bsData.Write((WORD)params[2]);
			pNetGame->SendRPC(RPC_ScrDestroyObject, &bsData, (PLAYERID)params[1], 2);
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native MovePlayerObject(playerid, objectid, Float:X, Float:Y, Float:Z, Float:Speed, Float:RotX, Float:RotY, Float:RotZ)
// 0x47eab0
static cell AMX_NATIVE_CALL n_MovePlayerObject(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	PLAYERID PlayerID = (PLAYERID)params[1];
	WORD wObjectID = (WORD)params[2];
	CObject *pObject = pObjectPool->GetAtIndividual(PlayerID, wObjectID);
	float ret = 0.0f;

	if(pObject)
	{
		if(pObject->IsMoving())
		{
			pObject->Stop();
			RakNet::BitStream bsStop;
			bsStop.Write(wObjectID);
			pNetGame->SendRPC(RPC_ScrStopObject, &bsStop, PlayerID, 2);
		}

		RakNet::BitStream bsData;
		float x = amx_ctof(params[3]);
		float y = amx_ctof(params[4]);
		float z = amx_ctof(params[5]);
		float s = amx_ctof(params[6]);
		float rx = amx_ctof(params[7]);
		float ry = amx_ctof(params[8]);
		float rz = amx_ctof(params[9]);

		if(rx < -999.0f) rx = pObject->m_vecRotation.X;
		if(ry < -999.0f) ry = pObject->m_vecRotation.Y;
		if(rz < -999.0f) rz = pObject->m_vecRotation.Z;

		bsData.Write(wObjectID);
		bsData.Write(pObject->m_matWorld.pos.X);
		bsData.Write(pObject->m_matWorld.pos.Y);
		bsData.Write(pObject->m_matWorld.pos.Z);
		bsData.Write(x);
		bsData.Write(y);
		bsData.Write(z);
		bsData.Write(s);
		bsData.Write(rx);
		bsData.Write(ry);
		bsData.Write(rz);
		pNetGame->SendRPC(RPC_ScrMoveObject, &bsData, PlayerID, 2);

		ret = pObject->MoveTo(x, y, z, s, rx, ry, rz);
	}
	return (int)(ret * 1000.0f);
}

//----------------------------------------------------------------------------------

// native StopPlayerObject(playerid, objectid)
// 0x47edf0
static cell AMX_NATIVE_CALL n_StopPlayerObject(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	PLAYERID PlayerID = (PLAYERID)params[1];
	WORD wObjectID = (WORD)params[2];
	CObject *pObject = pObjectPool->GetAtIndividual(PlayerID, wObjectID);
	if(pObject && pObject->IsMoving())
	{
		pObject->Stop();

		RakNet::BitStream bsData;
		bsData.Write(wObjectID);
		pNetGame->SendRPC(RPC_ScrStopObject, &bsData, PlayerID, 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerObjectMaterial(playerid, objectid, materialindex, modelid, txdname[], texturename[], materialcolor)
// 0x47ef20
static cell AMX_NATIVE_CALL n_SetPlayerObjectMaterial(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(pObjectPool)
	{
		WORD wObjectID = (WORD)params[2];
		BYTE byteSlot = (BYTE)params[3];
		WORD wModel = (WORD)params[4];
		char *szTxdName;
		char *szTextureName;
		amx_StrParam(amx, params[5], szTxdName);
		if(!szTxdName) szTxdName = szEmptyString;
		amx_StrParam(amx, params[6], szTextureName);
		if(!szTextureName) szTextureName = szEmptyString;

		CObject *pObject = pObjectPool->GetAtIndividual((PLAYERID)params[1], wObjectID);

		if(!szTxdName || !strlen(szTxdName) || strlen(szTxdName) > 32) return 0;
		if(!szTextureName || !strlen(szTextureName) || strlen(szTextureName) > 32) return 0;

		DWORD dwColor = (DWORD)params[7];
		dwColor = ARGB_TO_ABGR(dwColor);
		if(!pObject) return 0;

		RakNet::BitStream bsData;
		bsData.Write(wObjectID);
		bsData.Write((BYTE)OBJECT_MATERIAL_TEXTURE);
		bsData.Write(byteSlot);
		bsData.Write(wModel);
		BYTE byteLen = strlen(szTxdName);
		bsData.Write(byteLen);
		bsData.Write(szTxdName, byteLen);
		byteLen = strlen(szTextureName);
		bsData.Write(byteLen);
		bsData.Write(szTextureName, byteLen);
		bsData.Write(dwColor);
		pNetGame->SendRPC(RPC_ScrSetObjectMaterial, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerObjectMaterialText(playerid, objectid, text[], materialindex, materialsize, fontface[], fontsize, bold, fontcolor, backcolor, textalignment)
// 0x47f270
static cell AMX_NATIVE_CALL n_SetPlayerObjectMaterialText(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if(!pObjectPool) return 0;

	WORD wObjectID = (WORD)params[2];
	char *szText;
	char *szFontName;
	amx_StrParam(amx, params[3], szText);
	if(!szText || !strlen(szText) || strlen(szText) > 2048) return 0;

	BYTE byteSlot = (BYTE)params[4];
	BYTE byteMaterialSize = (BYTE)params[5];
	amx_StrParam(amx, params[6], szFontName);
	if(!szFontName || !strlen(szFontName) || strlen(szFontName) > 32) return 0;

	BYTE byteFontSize = (BYTE)params[7];
	BYTE byteBold = (BYTE)params[8];
	DWORD dwFontColor = params[9];
	DWORD dwBackColor = params[10];
	BYTE byteAlignment = (BYTE)params[11];

	CObject *pObject = pObjectPool->GetAtIndividual((PLAYERID)params[1], wObjectID);
	if(!pObject) return 0;

	RakNet::BitStream bsData;
	bsData.Write(wObjectID);
	bsData.Write((BYTE)OBJECT_MATERIAL_TEXT);
	bsData.Write(byteSlot);
	bsData.Write(byteMaterialSize);
	BYTE byteLen = strlen(szFontName);
	bsData.Write(byteLen);
	bsData.Write(szFontName, byteLen);
	bsData.Write(byteFontSize);
	bsData.Write(byteBold);
	bsData.Write(dwFontColor);
	bsData.Write(dwBackColor);
	bsData.Write(byteAlignment);
	stringCompressor->EncodeString(szText, strlen(szText) + 1, &bsData);
	pNetGame->SendRPC(RPC_ScrSetObjectMaterial, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native CreateExplosion(Float:X, Float:Y, Float:Z, type, Float:Radius)
// 0x47f5d0
static cell AMX_NATIVE_CALL n_CreateExplosion(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	bsData.Write(params[1]);
	bsData.Write(params[2]);
	bsData.Write(params[3]);
	bsData.Write(params[4]);
	bsData.Write(params[5]);
	pNetGame->BroadcastRPC(RPC_ScrCreateExplosion, &bsData, INVALID_PLAYER_ID);
	return 1;
}

//----------------------------------------------------------------------------------

// native CreateExplosionForPlayer(playerid, Float:X, Float:Y, Float:Z, type, Float:Radius)
// 0x47f6d0
static cell AMX_NATIVE_CALL n_CreateExplosionForPlayer(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	bsData.Write(params[2]);
	bsData.Write(params[3]);
	bsData.Write(params[4]);
	bsData.Write(params[5]);
	bsData.Write(params[6]);
	pNetGame->SendRPC(RPC_ScrCreateExplosion, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native AttachObjectToPlayer(objectid, playerid, Float:OffsetX, Float:OffsetY, Float:OffsetZ, Float:rX, Float:rY, Float:rZ)
// 0x47f7e0
static cell AMX_NATIVE_CALL n_AttachObjectToPlayer(AMX *amx, cell *params)
{
	if(pNetGame->GetObjectPool()->GetAt((WORD)params[1]) &&
		pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[2]))
	{
		RakNet::BitStream bsData;
		bsData.Write((WORD)params[1]);
		bsData.Write((PLAYERID)params[2]);

		VECTOR vecOffsets, vecRotations;
		vecOffsets.X = amx_ctof(params[3]);
		vecOffsets.Y = amx_ctof(params[4]);
		vecOffsets.Z = amx_ctof(params[5]);
		vecRotations.X = amx_ctof(params[6]);
		vecRotations.Y = amx_ctof(params[7]);
		vecRotations.Z = amx_ctof(params[8]);

		bsData.Write(vecOffsets.X);
		bsData.Write(vecOffsets.Y);
		bsData.Write(vecOffsets.Z);
		bsData.Write(vecRotations.X);
		bsData.Write(vecRotations.Y);
		bsData.Write(vecRotations.Z);

		pNetGame->BroadcastPlayerRPC(RPC_ScrAttachObjectToPlayer, &bsData, (PLAYERID)params[2]);
		pNetGame->SendRPC(RPC_ScrAttachObjectToPlayer, &bsData, (PLAYERID)params[2], 2);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerWantedLevel(playerid, level)
// 0x47f9d0
static cell AMX_NATIVE_CALL n_SetPlayerWantedLevel(AMX *amx, cell *params)
{
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
	if(pPlayer)
	{
		pPlayer->SetWantedLevel((BYTE)params[2]);

		RakNet::BitStream bsData;
		bsData.Write((BYTE)params[2]);
		pNetGame->SendRPC(RPC_ScrSetPlayerWantedLevel, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerFightingStyle(playerid, style)
// 0x47fac0
static cell AMX_NATIVE_CALL n_SetPlayerFightingStyle(AMX *amx, cell *params)
{
	PLAYERID PlayerID = (PLAYERID)params[1];
	BYTE byteStyle = (BYTE)params[2];

	if(!pNetGame->GetPlayerPool()) return 0;
	if(byteStyle != 4 && byteStyle != 5 && byteStyle != 6 &&
		byteStyle != 7 && byteStyle != 15 && byteStyle != 16) return 0;

	if(pNetGame->GetPlayerPool()->GetSlotState(PlayerID))
	{
		pNetGame->GetPlayerPool()->GetAt(PlayerID)->m_byteFightingStyle = byteStyle;

		RakNet::BitStream bsData;
		bsData.Write(PlayerID);
		bsData.Write(byteStyle);
		pNetGame->BroadcastPlayerRPC(RPC_ScrSetPlayerFightingStyle, &bsData, (PLAYERID)params[1]);
		pNetGame->SendRPC(RPC_ScrSetPlayerFightingStyle, &bsData, (PLAYERID)params[1], 2);
	}
	return 1;
}

//----------------------------------------------------------------------------------

// native SelectTextDraw(playerid, hovercolor)
// 0x47fc10
static cell AMX_NATIVE_CALL n_SelectTextDraw(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(pPlayer)
	{
			RakNet::BitStream bsData;
			bsData.Write(true);
			bsData.Write(params[2]);
			pNetGame->SendRPC(RPC_ClickTextDraw, &bsData, (PLAYERID)params[1], 2);
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native CancelSelectTextDraw(playerid)
// 0x47fd20
static cell AMX_NATIVE_CALL n_CancelSelectTextDraw(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(pPlayer)
	{
			RakNet::BitStream bsData;
			bsData.Write(false);
			bsData.Write((int)0);
			pNetGame->SendRPC(RPC_ClickTextDraw, &bsData, (PLAYERID)params[1], 2);
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerVelocity(playerid, Float:X, Float:Y, Float:Z)
// 0x47fe30
static cell AMX_NATIVE_CALL n_SetPlayerVelocity(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1])) return 0;

	RakNet::BitStream bsData;
	bsData.Write(params[2]);
	bsData.Write(params[3]);
	bsData.Write(params[4]);
	pNetGame->SendRPC(RPC_ScrSetPlayerVelocity, &bsData, (PLAYERID)params[1], 2);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetVehicleVelocity(vehicleid, Float:X, Float:Y, Float:Z)
// 0x47ff40
static cell AMX_NATIVE_CALL n_SetVehicleVelocity(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(pVehicle && pVehicle->m_DriverID != INVALID_PLAYER_ID)
	{
		RakNet::BitStream bsData;
		bsData.Write((BYTE)0);
		bsData.Write(params[2]);
		bsData.Write(params[3]);
		bsData.Write(params[4]);
		pNetGame->SendRPC(RPC_ScrSetVehicleVelocity, &bsData, pVehicle->m_DriverID, 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetVehicleAngularVelocity(vehicleid, Float:X, Float:Y, Float:Z)
// 0x480090
static cell AMX_NATIVE_CALL n_SetVehicleAngularVelocity(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(!pVehiclePool) return 0;

	CVehicle *pVehicle = pVehiclePool->GetAt((VEHICLEID)params[1]);
	if(pVehicle && pVehicle->m_DriverID != INVALID_PLAYER_ID)
	{
		RakNet::BitStream bsData;
		bsData.Write((BYTE)1);
		bsData.Write(params[2]);
		bsData.Write(params[3]);
		bsData.Write(params[4]);
		pNetGame->SendRPC(RPC_ScrSetVehicleVelocity, &bsData, pVehicle->m_DriverID, 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerDrunkLevel(playerid, level)
// 0x4801e0
static cell AMX_NATIVE_CALL n_SetPlayerDrunkLevel(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		RakNet::BitStream bsData;
		bsData.Write(params[2]);
		pNetGame->SendRPC(RPC_ScrSetPlayerDrunkLevel, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetPlayerChatBubble(playerid, text[], color, Float:drawdistance, expiretime)
// 0x4802d0
static cell AMX_NATIVE_CALL n_SetPlayerChatBubble(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool())
	{
		if(pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
		{
			CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
			if(pPlayer)
			{
				if(pPlayer->IsActive())
				{
					char *szText;
					amx_StrParam(amx, params[2], szText);
					if(!szText) szText = szEmptyString;

					DWORD dwColor = params[3];
					float fDrawDistance = amx_ctof(params[4]);
					int iExpireTime = params[5];
					BYTE byteTextLen = strlen(szText);
					if(byteTextLen <= 144)
					{
						RakNet::BitStream bsData;
						bsData.Write((PLAYERID)params[1]);
						bsData.Write(dwColor);
						bsData.Write(fDrawDistance);
						bsData.Write(iExpireTime);
						bsData.Write(byteTextLen);
						bsData.Write(szText, byteTextLen);
						pNetGame->BroadcastPlayerRPC(RPC_ScrChatBubble, &bsData, (PLAYERID)params[1]);
						return 1;
					}
					return 0;
				}
				return 0;
			}
			return 0;
		}
		return 0;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayCrimeReportForPlayer(playerid, suspectid, crime)
// 0x4804d0
static cell AMX_NATIVE_CALL n_PlayCrimeReportForPlayer(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	int iCrime = params[3];

	if(pNetGame)
	{
		if(!pNetGame->GetPlayerPool()) return 0;
		if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]) || !pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[2])) return 0;
		PLAYERID SuspectID = (PLAYERID)params[2];

		CPlayer *pSuspect = pNetGame->GetPlayerPool()->GetAt(SuspectID);
		if(!pSuspect) return 0;

		if(pSuspect->GetState() == PLAYER_STATE_DRIVER || pSuspect->GetState() == PLAYER_STATE_PASSENGER)
		{
			CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
			if(!pVehiclePool) return 0;
			if(!pVehiclePool->GetSlotState(pSuspect->m_VehicleID)) return 0;

			CVehicle *pVehicle = pVehiclePool->GetAt(pSuspect->m_VehicleID);
			if(pVehicle)
			{
				int iColor1 = pVehicle->m_CarModInfo.iColor0;
				int iVehicleType = pVehicle->m_SpawnInfo.iVehicleType;
				if(iColor1 == -1) iColor1 = pVehicle->m_SpawnInfo.iColor1;

				bsData.Write(SuspectID);
				bsData.Write((int)1);
				bsData.Write(iVehicleType);
				bsData.Write(iColor1);
				bsData.Write(iCrime);
				bsData.Write(pVehicle->m_vecPos.X);
				bsData.Write(pVehicle->m_vecPos.Y);
				bsData.Write(pVehicle->m_vecPos.Z);
				pNetGame->SendRPC(RPC_ScrPlayCrimeReport, &bsData, (PLAYERID)params[1], 2);
				return 1;
			}
		}
		else if(pSuspect->GetState() == PLAYER_STATE_ONFOOT)
		{
			bsData.Write(SuspectID);
			bsData.Write((int)0);
			bsData.Write((int)0);
			bsData.Write((int)0);
			bsData.Write(iCrime);
			bsData.Write(pSuspect->m_vecPos.X);
			bsData.Write(pSuspect->m_vecPos.Y);
			bsData.Write(pSuspect->m_vecPos.Z);
			pNetGame->SendRPC(RPC_ScrPlayCrimeReport, &bsData, (PLAYERID)params[1], 2);
			return 1;
		}
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native PlayAudioStreamForPlayer(playerid, url[], Float:posX, Float:posY, Float:posZ, Float:distance, usepos)
// 0x4807f0
static cell AMX_NATIVE_CALL n_PlayAudioStreamForPlayer(AMX *amx, cell *params)
{
	if(pNetGame)
	{
		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(!pPlayerPool) return 0;
		if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

		RakNet::BitStream bsData;
		char *szUrl;
		amx_StrParam(amx, params[2], szUrl);
		if(!szUrl) szUrl = szEmptyString;

		BYTE byteUrlLen = strlen(szUrl);
		VECTOR vecPos;
		vecPos.X = amx_ctof(params[3]);
		vecPos.Y = amx_ctof(params[4]);
		vecPos.Z = amx_ctof(params[5]);
		float fDistance = amx_ctof(params[6]);
		BYTE byteUsePos = (BYTE)params[7];

		bsData.Write(byteUrlLen);
		bsData.Write(szUrl, byteUrlLen);
		bsData.Write(vecPos.X);
		bsData.Write(vecPos.Y);
		bsData.Write(vecPos.Z);
		bsData.Write(fDistance);
		bsData.Write(byteUsePos);
		pNetGame->SendRPC(RPC_ScrPlayAudioStream, &bsData, (PLAYERID)params[1], 2);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native ShowPlayerDialog(playerid, dialogid, style, caption[], info[], button1[], button2[])
// 0x4809f0
static cell AMX_NATIVE_CALL n_ShowPlayerDialog(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(!pPlayerPool) return 0;

	if(pPlayerPool->GetSlotState((PLAYERID)params[1]))
	{
		PLAYERID PlayerID = (PLAYERID)params[1];
		WORD wDialogID = (WORD)params[2];
		BYTE byteStyle = (BYTE)params[3];
		char *szCaption;
		char *szInfo;
		char *szButton1;
		char *szButton2;
		BYTE byteCaptionLen;
		BYTE byteButton1Len;
		BYTE byteButton2Len;

		amx_StrParam(amx, params[4], szCaption);
		if(!szCaption) szCaption = szEmptyString;
		byteCaptionLen = strlen(szCaption);

		amx_StrParam(amx, params[6], szButton1);
		if(!szButton1) szButton1 = szEmptyString;
		byteButton1Len = strlen(szButton1);

		amx_StrParam(amx, params[7], szButton2);
		if(!szButton2) szButton2 = szEmptyString;
		byteButton2Len = strlen(szButton2);

		amx_StrParam(amx, params[5], szInfo);
		if(!szInfo) szInfo = szEmptyString;

		bsData.Write(wDialogID);
		bsData.Write(byteStyle);
		bsData.Write(byteCaptionLen);
		bsData.Write(szCaption, byteCaptionLen);
		bsData.Write(byteButton1Len);
		bsData.Write(szButton1, byteButton1Len);
		bsData.Write(byteButton2Len);
		bsData.Write(szButton2, byteButton2Len);
		stringCompressor->EncodeString(szInfo, strlen(szInfo) + 1, &bsData);
		pNetGame->SendRPC(RPC_ScrShowDialog, &bsData, PlayerID, 2);

		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(PlayerID);
		if(pPlayer) pPlayer->m_wDialogID = wDialogID;

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native RemoveBuildingForPlayer(playerid, modelid, Float:fX, Float:fY, Float:fZ, Float:fRadius)
// 0x480d70
static cell AMX_NATIVE_CALL n_RemoveBuildingForPlayer(AMX *amx, cell *params)
{
	if(!pNetGame) return 0;

	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool)
	{
		if(!pPlayerPool->GetSlotState((PLAYERID)params[1])) return 0;

		int iModel = params[2];
		RakNet::BitStream bsData;
		float fX = amx_ctof(params[3]);
		float fY = amx_ctof(params[4]);
		float fZ = amx_ctof(params[5]);
		float fRadius = amx_ctof(params[6]);

		bsData.Write(iModel);
		bsData.Write(fX);
		bsData.Write(fY);
		bsData.Write(fZ);
		bsData.Write(fRadius);
		pNetGame->SendRPC(RPC_ScrRemoveBuildingForPlayer, &bsData, (PLAYERID)params[1], 2);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native EditAttachedObject(playerid, index)
// 0x480ed0
static cell AMX_NATIVE_CALL n_EditAttachedObject(AMX *amx, cell *params)
{
	if(pNetGame->GetPlayerPool() && pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1]))
	{
		CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((PLAYERID)params[1]);
		if(pPlayer)
		{
			if(pPlayer->IsAttachedObjectSlotUsed(params[2]))
	{
				RakNet::BitStream bsData;
				bsData.Write(params[2]);
				pNetGame->SendRPC(RPC_EditAttachedObject, &bsData, (PLAYERID)params[1], 2);
				pPlayer->m_bEditingAttachedObject = TRUE;
			}
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetActorPos(actorid, Float:X, Float:Y, Float:Z)
// 0x480ff0
static cell AMX_NATIVE_CALL n_SetActorPos(AMX *amx, cell *params)
{
	if(!pNetGame->GetActorPool()) return 0;

	CActor *pActor = pNetGame->GetActorPool()->GetAt((WORD)params[1]);
	if(pActor)
	{
		VECTOR vecPos;
		vecPos.X = amx_ctof(params[2]);
		vecPos.Y = amx_ctof(params[3]);
		vecPos.Z = amx_ctof(params[4]);
		pActor->SetPosition(vecPos.X, vecPos.Y, vecPos.Z);

		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(!pPlayerPool) return 0;

		RakNet::BitStream bsData;
		bsData.Write((WORD)params[1]);
		bsData.Write(vecPos.X);
		bsData.Write(vecPos.Y);
		bsData.Write(vecPos.Z);

		int i = 0;
		int iLast = pNetGame->GetPlayerPool()->GetLastPlayerID();
		while(i <= iLast)
		{
			if(pPlayerPool->GetSlotState(i))
			{
				CPlayer *pPlayer = pPlayerPool->GetAt(i);
				if(pPlayer && pPlayer->IsActorStreamedIn((WORD)params[1]))
					pNetGame->SendRPC(RPC_ScrSetActorPosition, &bsData, i, 2);
			}
			i++;
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native SetActorFacingAngle(actorid, Float:ang)
// 0x4811e0
static cell AMX_NATIVE_CALL n_SetActorFacingAngle(AMX *amx, cell *params)
{
	if(!pNetGame->GetActorPool()) return 0;

	CActor *pActor = pNetGame->GetActorPool()->GetAt((WORD)params[1]);
	if(pActor)
	{
		pActor->SetRotation(amx_ctof(params[2]));

		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if(!pPlayerPool) return 0;

		RakNet::BitStream bsData;
		bsData.Write((WORD)params[1]);
		bsData.Write(params[2]);

		int i = 0;
		int iLast = pNetGame->GetPlayerPool()->GetLastPlayerID();
		while(i <= iLast)
		{
			if(pPlayerPool->GetSlotState(i))
			{
				CPlayer *pPlayer = pPlayerPool->GetAt(i);
				if(pPlayer && pPlayer->IsActorStreamedIn((WORD)params[1]))
					pNetGame->SendRPC(RPC_ScrSetActorRotation, &bsData, i, 2);
			}
			i++;
		}
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

AMX_NATIVE_INFO custom_Natives[] =
{
	{ "gpci",						n_gpci },
	{ "GetPlayerPoolSize",			n_GetPlayerPoolSize },
	{ "GetVehiclePoolSize",			n_GetVehiclePoolSize },
	{ "GetActorPoolSize",			n_GetActorPoolSize },
	{ "print",						n_print },
	{ "printf",						n_printf },
	{ "format",						n_format },
	{ "SetTimer",					n_SetTimer },
	{ "KillTimer",					n_KillTimer },
	{ "GetTickCount",				n_GetTickCount },
	{ "GetMaxPlayers",				n_GetMaxPlayers },
	{ "SetTimerEx",					n_SetTimerEx },
	{ "LimitGlobalChatRadius",		n_LimitGlobalChatRadius },
	{ "LimitPlayerMarkerRadius",		n_LimitPlayerMarkerRadius },
	{ "SetWeather",					n_SetWeather },
	{ "SetPlayerWeather",			n_SetPlayerWeather },
	{ "CallRemoteFunction",			n_CallRemoteFunction },
	{ "CallLocalFunction",			n_CallLocalFunction },
	{ "VectorSize",					n_VectorSize },
	{ "asin",						n_asin },
	{ "acos",						n_acos },
	{ "atan2",						n_atan2 },
	{ "atan",						n_atan },
	{ "SHA256_PassHash",				n_SHA256_PassHash },
	{ "SetSVarInt",					n_SetSVarInt },
	{ "SetSVarString",				n_SetSVarString },
	{ "SetSVarFloat",				n_SetSVarFloat },
	{ "GetSVarInt",					n_GetSVarInt },
	{ "GetSVarString",				n_GetSVarString },
	{ "GetSVarFloat",				n_GetSVarFloat },
	{ "DeleteSVar",					n_DeleteSVar },
	{ "GetSVarType",					n_GetSVarType },
	{ "GetSVarNameAtIndex",			n_GetSVarNameAtIndex },
	{ "GetSVarsUpperIndex",			n_GetSVarsUpperIndex },
	{ "GameModeExit",				n_GameModeExit },
	{ "SetGameModeText",				n_SetGameModeText },
	{ "SetTeamCount",				n_SetTeamCount },
	{ "AddPlayerClass",				n_AddPlayerClass },
	{ "AddPlayerClassEx",			n_AddPlayerClassEx },
	{ "AddStaticVehicle",			n_AddStaticVehicle },
	{ "AddStaticVehicleEx",			n_AddStaticVehicleEx },
	{ "AddStaticPickup",				n_AddStaticPickup },
	{ "CreatePickup",				n_CreatePickup },
	{ "DestroyPickup",				n_DestroyPickup },
	{ "SetPlayerWorldBounds",		n_SetPlayerWorldBounds },
	{ "ShowNameTags",				n_ShowNameTags },
	{ "ShowPlayerMarkers",			n_ShowPlayerMarkers },
	{ "SetWorldTime",				n_SetWorldTime },
	{ "GetWeaponName",				n_GetWeaponName },
	{ "EnableTirePopping",			n_EnableTirePopping },
	{ "EnableVehicleFriendlyFire",	n_EnableVehicleFriendlyFire },
	{ "AllowInteriorWeapons",		n_AllowInteriorWeapons },
	{ "SetGravity",					n_SetGravity },
	{ "GetGravity",					n_GetGravity },
	{ "AllowAdminTeleport",			n_AllowAdminTeleport },
	{ "SetDeathDropAmount",			n_SetDeathDropAmount },
	{ "CreateExplosion",				n_CreateExplosion },
	{ "CreateExplosionForPlayer",	n_CreateExplosionForPlayer },
	{ "SetDisabledWeapons",			n_SetDisabledWeapons },
	{ "UsePlayerPedAnims",			n_UsePlayerPedAnims },
	{ "DisableInteriorEnterExits",	n_DisableInteriorEnterExits },
	{ "SetNameTagDrawDistance",		n_SetNameTagDrawDistance },
	{ "DisableNameTagLOS",			n_DisableNameTagLOS },
	{ "ConnectNPC",					n_ConnectNPC },
	{ "IsPlayerNPC",					n_IsPlayerNPC },
	{ "Create3DTextLabel",			n_Create3DTextLabel },
	{ "Delete3DTextLabel",			n_Delete3DTextLabel },
	{ "Attach3DTextLabelToPlayer",	n_Attach3DTextLabelToPlayer },
	{ "Attach3DTextLabelToVehicle",	n_Attach3DTextLabelToVehicle },
	{ "Update3DTextLabelText",		n_Update3DTextLabelText },
	{ "CreatePlayer3DTextLabel",		n_CreatePlayer3DTextLabel },
	{ "DeletePlayer3DTextLabel",		n_DeletePlayer3DTextLabel },
	{ "UpdatePlayer3DTextLabelText",	n_UpdatePlayer3DTextLabelText },
	{ "ShowPlayerDialog",			n_ShowPlayerDialog },
	{ "EnableZoneNames",				n_EnableZoneNames },
	{ "GangZoneCreate",				n_GangZoneCreate },
	{ "GangZoneDestroy",				n_GangZoneDestroy },
	{ "GangZoneShowForPlayer",		n_GangZoneShowForPlayer },
	{ "GangZoneShowForAll",			n_GangZoneShowForAll },
	{ "GangZoneHideForPlayer",		n_GangZoneHideForPlayer },
	{ "GangZoneHideForAll",			n_GangZoneHideForAll },
	{ "GangZoneFlashForPlayer",		n_GangZoneFlashForPlayer },
	{ "GangZoneFlashForAll",			n_GangZoneFlashForAll },
	{ "GangZoneStopFlashForPlayer",	n_GangZoneStopFlashForPlayer },
	{ "GangZoneStopFlashForAll",		n_GangZoneStopFlashForAll },
	{ "IsPlayerAdmin",				n_IsPlayerAdmin },
	{ "Kick",						n_Kick },
	{ "Ban",							n_Ban },
	{ "BanEx",						n_BanEx },
	{ "SendRconCommand",				n_SendRconCommand },
	{ "GetServerVarAsString",		n_GetServerVarAsString },
	{ "GetServerVarAsInt",			n_GetServerVarAsInt },
	{ "GetServerVarAsBool",			n_GetServerVarAsBool },
	{ "GetConsoleVarAsString",		n_GetServerVarAsString },
	{ "GetConsoleVarAsInt",			n_GetServerVarAsInt },
	{ "GetConsoleVarAsBool",			n_GetServerVarAsBool },
	{ "GetPlayerNetworkStats",		n_GetPlayerNetworkStats },
	{ "GetNetworkStats",				n_GetNetworkStats },
	{ "GetPlayerVersion",			n_GetPlayerVersion },
	{ "BlockIpAddress",				n_BlockIpAddress },
	{ "UnBlockIpAddress",			n_UnBlockIpAddress },
	{ "GetServerTickRate",			n_GetServerTickRate },
	{ "NetStats_GetConnectedTime",	n_NetStats_GetConnectedTime },
	{ "NetStats_MessagesReceived",	n_NetStats_MessagesReceived },
	{ "NetStats_BytesReceived",		n_NetStats_BytesReceived },
	{ "NetStats_MessagesSent",		n_NetStats_MessagesSent },
	{ "NetStats_BytesSent",			n_NetStats_BytesSent },
	{ "NetStats_MessagesRecvPerSecond",	n_NetStats_MessagesRecvPerSecond },
	{ "NetStats_PacketLossPercent",	n_NetStats_PacketLossPercent },
	{ "NetStats_ConnectionStatus",	n_NetStats_ConnectionStatus },
	{ "NetStats_GetIpPort",			n_NetStats_GetIpPort },
	{ "SetSpawnInfo",				n_SetSpawnInfo },
	{ "SpawnPlayer",					n_SpawnPlayer },
	{ "SetPlayerTeam",				n_SetPlayerTeam },
	{ "GetPlayerTeam",				n_GetPlayerTeam },
	{ "SetPlayerName",				n_SetPlayerName },
	{ "SetPlayerSkin",				n_SetPlayerSkin },
	{ "GetPlayerSkin",				n_GetPlayerSkin },
	{ "GetPlayerPos",				n_GetPlayerPos },
	{ "SetPlayerPos",				n_SetPlayerPos },
	{ "SetPlayerPosFindZ",			n_SetPlayerPosFindZ },
	{ "GetPlayerLastShotVectors",	n_GetPlayerLastShotVectors },
	{ "GetPlayerHealth",				n_GetPlayerHealth },
	{ "SetPlayerHealth",				n_SetPlayerHealth },
	{ "SetPlayerColor",				n_SetPlayerColor },
	{ "GetPlayerColor",				n_GetPlayerColor },
	{ "GetPlayerVehicleID",			n_GetPlayerVehicleID },
	{ "GetPlayerVehicleSeat",		n_GetPlayerVehicleSeat },
	{ "GetPlayerSurfingVehicleID",	n_GetPlayerSurfingVehicleID },
	{ "GetPlayerSurfingObjectID",	n_GetPlayerSurfingObjectID },
	{ "PutPlayerInVehicle",			n_PutPlayerInVehicle },
	{ "RemovePlayerFromVehicle",		n_RemovePlayerFromVehicle },
	{ "IsPlayerInVehicle",			n_IsPlayerInVehicle },
	{ "IsPlayerInAnyVehicle",		n_IsPlayerInAnyVehicle },
	{ "GetPlayerName",				n_GetPlayerName },
	{ "SetPlayerCheckpoint",			n_SetPlayerCheckpoint },
	{ "DisablePlayerCheckpoint",		n_DisablePlayerCheckpoint },
	{ "IsPlayerInCheckpoint",		n_IsPlayerInCheckpoint },
	{ "SetPlayerRaceCheckpoint",		n_SetPlayerRaceCheckpoint },
	{ "DisablePlayerRaceCheckpoint",	n_DisablePlayerRaceCheckpoint },
	{ "IsPlayerInRaceCheckpoint",	n_IsPlayerInRaceCheckpoint },
	{ "SetPlayerInterior",			n_SetPlayerInterior },
	{ "GetPlayerInterior",			n_GetPlayerInterior },
	{ "SetPlayerAttachedObject",		n_SetPlayerAttachedObject },
	{ "RemovePlayerAttachedObject",	n_RemovePlayerAttachedObject },
	{ "SetPlayerAttachedObject",		n_SetPlayerAttachedObject },
	{ "IsPlayerAttachedObjectSlotUsed",	n_IsPlayerAttachedObjectSlotUsed },
	{ "EditAttachedObject",			n_EditAttachedObject },
	{ "SendClientCheck",				n_SendClientCheck },
	{ "SetPlayerCameraLookAt",		n_SetPlayerCameraLookAt },
	{ "SetPlayerCameraPos",			n_SetPlayerCameraPos },
	{ "SetCameraBehindPlayer",		n_SetCameraBehindPlayer },
	{ "GetPlayerCameraMode",			n_GetPlayerCameraMode },
	{ "GetPlayerCameraAspectRatio",	n_GetPlayerCameraAspectRatio },
	{ "GetPlayerCameraZoom",			n_GetPlayerCameraZoom },
	{ "GetPlayerCameraPos",			n_GetPlayerCameraPos },
	{ "GetPlayerCameraFrontVector",	n_GetPlayerCameraFrontVector },
	{ "EnablePlayerCameraTarget",	n_EnablePlayerCameraTarget },
	{ "GetPlayerCameraTargetObject",	n_GetPlayerCameraTargetObject },
	{ "GetPlayerCameraTargetVehicle",	n_GetPlayerCameraTargetVehicle },
	{ "GetPlayerCameraTargetPlayer",	n_GetPlayerCameraTargetPlayer },
	{ "GetPlayerCameraTargetActor",	n_GetPlayerCameraTargetActor },
	{ "AttachCameraToObject",		n_AttachCameraToObject },
	{ "AttachCameraToPlayerObject",	n_AttachCameraToPlayerObject },
	{ "InterpolateCameraPos",		n_InterpolateCameraPos },
	{ "InterpolateCameraLookAt",		n_InterpolateCameraLookAt },
	{ "TogglePlayerControllable",	n_TogglePlayerControllable },
	{ "PlayerPlaySound",				n_PlayerPlaySound },
	{ "SetPlayerScore",				n_SetPlayerScore },
	{ "GetPlayerScore",				n_GetPlayerScore },
	{ "SetPlayerFacingAngle",		n_SetPlayerFacingAngle },
	{ "GetPlayerFacingAngle",		n_GetPlayerFacingAngle },
	{ "GivePlayerMoney",				n_GivePlayerMoney },
	{ "GetPlayerMoney",				n_GetPlayerMoney },
	{ "ResetPlayerMoney",			n_ResetPlayerMoney },
	{ "IsPlayerConnected",			n_IsPlayerConnected },
	{ "GetPlayerState",				n_GetPlayerState },
	{ "ResetPlayerWeapons",			n_ResetPlayerWeapons },
	{ "GivePlayerWeapon",			n_GivePlayerWeapon },
	{ "SetPlayerArmedWeapon",		n_SetPlayerArmedWeapon },
	{ "GetPlayerIp",					n_GetPlayerIp },
	{ "GetPlayerPing",				n_GetPlayerPing },
	{ "GetPlayerWeapon",				n_GetPlayerWeapon },
	{ "SetPlayerArmour",				n_SetPlayerArmour },
	{ "GetPlayerArmour",				n_GetPlayerArmour },
	{ "SetPlayerMapIcon",			n_SetPlayerMapIcon },
	{ "RemovePlayerMapIcon",			n_RemovePlayerMapIcon },
	{ "GetPlayerKeys",				n_GetPlayerKeys },
	{ "SetPlayerMarkerForPlayer",	n_SetPlayerMarkerForPlayer },
	{ "GetPlayerAmmo",				n_GetPlayerAmmo },
	{ "SetPlayerAmmo",				n_SetPlayerAmmo },
	{ "GetPlayerTargetPlayer",		n_GetPlayerTargetPlayer },
	{ "GetPlayerTargetActor",		n_GetPlayerTargetActor },
	{ "GetPlayerWeaponData",			n_GetPlayerWeaponData },
	{ "GetPlayerWeaponState",		n_GetPlayerWeaponState },
	{ "AllowPlayerTeleport",			n_AllowPlayerTeleport },
	{ "ForceClassSelection",			n_ForceClassSelection },
	{ "SetPlayerWantedLevel",		n_SetPlayerWantedLevel },
	{ "GetPlayerWantedLevel",		n_GetPlayerWantedLevel },
	{ "GetPlayerFightingStyle",		n_GetPlayerFightingStyle },
	{ "SetPlayerFightingStyle",		n_SetPlayerFightingStyle },
	{ "GetPlayerVelocity",			n_GetPlayerVelocity },
	{ "SetPlayerVelocity",			n_SetPlayerVelocity },
	{ "IsPlayerInRangeOfPoint",		n_IsPlayerInRangeOfPoint },
	{ "GetPlayerDistanceFromPoint",	n_GetPlayerDistanceFromPoint },
	{ "IsPlayerStreamedIn",			n_IsPlayerStreamedIn },
	{ "IsVehicleStreamedIn",			n_IsVehicleStreamedIn },
	{ "IsActorStreamedIn",			n_IsActorStreamedIn },
	{ "SetPlayerVirtualWorld",		n_SetPlayerVirtualWorld },
	{ "GetPlayerVirtualWorld",		n_GetPlayerVirtualWorld },
	{ "ShowPlayerNameTagForPlayer",	n_ShowPlayerNameTagForPlayer },
	{ "EnableStuntBonusForAll",		n_EnableStuntBonusForAll },
	{ "EnableStuntBonusForPlayer",	n_EnableStuntBonusForPlayer },
	{ "TogglePlayerSpectating",		n_TogglePlayerSpectating },
	{ "GetPlayerDrunkLevel",			n_GetPlayerDrunkLevel },
	{ "SetPlayerDrunkLevel",			n_SetPlayerDrunkLevel },
	{ "PlayerSpectateVehicle",		n_PlayerSpectateVehicle },
	{ "PlayerSpectatePlayer",		n_PlayerSpectatePlayer },
	{ "ApplyAnimation",				n_ApplyAnimation },
	{ "ClearAnimations",				n_ClearAnimations },
	{ "GetPlayerAnimationIndex",		n_GetPlayerAnimationIndex },
	{ "GetAnimationName",			n_GetAnimationName },
	{ "SetPlayerSpecialAction",		n_SetPlayerSpecialAction },
	{ "GetPlayerSpecialAction",		n_GetPlayerSpecialAction },
	{ "StartRecordingPlayerData",	n_StartRecordingPlayerData },
	{ "StopRecordingPlayerData",		n_StopRecordingPlayerData },
	{ "PlayCrimeReportForPlayer",	n_PlayCrimeReportForPlayer },
	{ "PlayAudioStreamForPlayer",	n_PlayAudioStreamForPlayer },
	{ "StopAudioStreamForPlayer",	n_StopAudioStreamForPlayer },
	{ "RemoveBuildingForPlayer",		n_RemoveBuildingForPlayer },
	{ "SetPlayerShopName",			n_SetPlayerShopName },
	{ "SetPlayerSkillLevel",			n_SetPlayerSkillLevel },
	{ "SetPlayerChatBubble",			n_SetPlayerChatBubble },
	{ "SelectTextDraw",				n_SelectTextDraw },
	{ "CancelSelectTextDraw",		n_CancelSelectTextDraw },
	{ "DisableRemoteVehicleCollisions",	n_DisableRemoteVehicleCollisions },
	{ "SetPVarInt",					n_SetPVarInt },
	{ "SetPVarString",				n_SetPVarString },
	{ "SetPVarFloat",				n_SetPVarFloat },
	{ "GetPVarInt",					n_GetPVarInt },
	{ "GetPVarString",				n_GetPVarString },
	{ "GetPVarFloat",				n_GetPVarFloat },
	{ "DeletePVar",					n_DeletePVar },
	{ "GetPVarType",					n_GetPVarType },
	{ "GetPVarNameAtIndex",			n_GetPVarNameAtIndex },
	{ "GetPVarsUpperIndex",			n_GetPVarsUpperIndex },
	{ "CreatePlayerTextDraw",		n_CreatePlayerTextDraw },
	{ "PlayerTextDrawSetString",		n_PlayerTextDrawSetString },
	{ "PlayerTextDrawLetterSize",	n_PlayerTextDrawLetterSize },
	{ "PlayerTextDrawTextSize",		n_PlayerTextDrawTextSize },
	{ "PlayerTextDrawAlignment",		n_PlayerTextDrawAlignment },
	{ "PlayerTextDrawColor",			n_PlayerTextDrawColor },
	{ "PlayerTextDrawUseBox",		n_PlayerTextDrawUseBox },
	{ "PlayerTextDrawBoxColor",		n_PlayerTextDrawBoxColor },
	{ "PlayerTextDrawSetShadow",		n_PlayerTextDrawSetShadow },
	{ "PlayerTextDrawSetOutline",	n_PlayerTextDrawSetOutline },
	{ "PlayerTextDrawBackgroundColor",	n_PlayerTextDrawBackgroundColor },
	{ "PlayerTextDrawFont",			n_PlayerTextDrawFont },
	{ "PlayerTextDrawSetProportional",	n_PlayerTextDrawSetProportional },
	{ "PlayerTextDrawSetSelectable",	n_PlayerTextDrawSetSelectable },
	{ "PlayerTextDrawSetPreviewModel",	n_PlayerTextDrawSetPreviewModel },
	{ "PlayerTextDrawSetPreviewRot",	n_PlayerTextDrawSetPreviewRot },
	{ "PlayerTextDrawSetPreviewVehCol",	n_PlayerTextDrawSetPreviewVehCol },
	{ "PlayerTextDrawShow",			n_PlayerTextDrawShow },
	{ "PlayerTextDrawHide",			n_PlayerTextDrawHide },
	{ "PlayerTextDrawDestroy",		n_PlayerTextDrawDestroy },
	{ "IsValidVehicle",				n_IsValidVehicle },
	{ "CreateVehicle",				n_CreateVehicle },
	{ "DestroyVehicle",				n_DestroyVehicle },
	{ "GetVehiclePos",				n_GetVehiclePos },
	{ "SetVehiclePos",				n_SetVehiclePos },
	{ "GetVehicleZAngle",			n_GetVehicleZAngle },
	{ "GetVehicleRotationQuat",		n_GetVehicleRotationQuat },
	{ "GetVehicleDistanceFromPoint",	n_GetVehicleDistanceFromPoint },
	{ "SetVehicleZAngle",			n_SetVehicleZAngle },
	{ "SetVehicleParamsForPlayer",	n_SetVehicleParamsForPlayer },
	{ "ManualVehicleEngineAndLights",	n_ManualVehicleEngineAndLights },
	{ "SetVehicleParamsEx",			n_SetVehicleParamsEx },
	{ "GetVehicleParamsEx",			n_GetVehicleParamsEx },
	{ "SetVehicleParamsCarDoors",	n_SetVehicleParamsCarDoors },
	{ "GetVehicleParamsCarDoors",	n_GetVehicleParamsCarDoors },
	{ "SetVehicleParamsCarWindows",	n_SetVehicleParamsCarWindows },
	{ "GetVehicleParamsCarWindows",	n_GetVehicleParamsCarWindows },
	{ "SetVehicleToRespawn",			n_SetVehicleToRespawn },
	{ "GetVehicleModelInfo",			n_GetVehicleModelInfo },
	{ "RepairVehicle",				n_RepairVehicle },
	{ "AddVehicleComponent",			n_AddVehicleComponent },
	{ "RemoveVehicleComponent",		n_RemoveVehicleComponent },
	{ "ChangeVehicleColor",			n_ChangeVehicleColor },
	{ "ChangeVehiclePaintjob",		n_ChangeVehiclePaintjob },
	{ "LinkVehicleToInterior",		n_LinkVehicleToInterior },
	{ "SetVehicleHealth",			n_SetVehicleHealth },
	{ "GetVehicleHealth",			n_GetVehicleHealth },
	{ "AttachTrailerToVehicle",		n_AttachTrailerToVehicle },
	{ "DetachTrailerFromVehicle",	n_DetachTrailerFromVehicle },
	{ "IsTrailerAttachedToVehicle",	n_IsTrailerAttachedToVehicle },
	{ "GetVehicleTrailer",			n_GetVehicleTrailer },
	{ "SetVehicleNumberPlate",		n_SetVehicleNumberPlate },
	{ "GetVehicleModel",				n_GetVehicleModel },
	{ "GetVehicleParamsSirenState",	n_GetVehicleParamsSirenState },
	{ "GetVehicleComponentInSlot",	n_GetVehicleComponentInSlot },
	{ "GetVehicleComponentType",		n_GetVehicleComponentType },
	{ "GetVehicleVelocity",			n_GetVehicleVelocity },
	{ "SetVehicleVelocity",			n_SetVehicleVelocity },
	{ "SetVehicleAngularVelocity",	n_SetVehicleAngularVelocity },
	{ "GetVehicleDamageStatus",		n_GetVehicleDamageStatus },
	{ "UpdateVehicleDamageStatus",	n_UpdateVehicleDamageStatus },
	{ "SetVehicleVirtualWorld",		n_SetVehicleVirtualWorld },
	{ "GetVehicleVirtualWorld",		n_GetVehicleVirtualWorld },
	{ "SendClientMessage",			n_SendClientMessage },
	{ "SendClientMessageToAll",		n_SendClientMessageToAll },
	{ "SendDeathMessage",			n_SendDeathMessage },
	{ "SendDeathMessageToPlayer",	n_SendDeathMessageToPlayer },
	{ "GameTextForAll",				n_GameTextForAll },
	{ "GameTextForPlayer",			n_GameTextForPlayer },
	{ "SendPlayerMessageToPlayer",	n_SendPlayerMessageToPlayer },
	{ "SendPlayerMessageToAll",		n_SendPlayerMessageToAll },
	{ "TextDrawCreate",				n_TextDrawCreate },
	{ "TextDrawSetString",			n_TextDrawSetString },
	{ "TextDrawLetterSize",			n_TextDrawLetterSize },
	{ "TextDrawTextSize",			n_TextDrawTextSize },
	{ "TextDrawAlignment",			n_TextDrawAlignment },
	{ "TextDrawColor",				n_TextDrawColor },
	{ "TextDrawUseBox",				n_TextDrawUseBox },
	{ "TextDrawBoxColor",			n_TextDrawBoxColor },
	{ "TextDrawSetShadow",			n_TextDrawSetShadow },
	{ "TextDrawSetOutline",			n_TextDrawSetOutline },
	{ "TextDrawBackgroundColor",		n_TextDrawBackgroundColor },
	{ "TextDrawFont",				n_TextDrawFont },
	{ "TextDrawSetProportional",		n_TextDrawSetProportional },
	{ "TextDrawSetSelectable",		n_TextDrawSetSelectable },
	{ "TextDrawSetPreviewModel",		n_TextDrawSetPreviewModel },
	{ "TextDrawSetPreviewRot",		n_TextDrawSetPreviewRot },
	{ "TextDrawSetPreviewVehCol",	n_TextDrawSetPreviewVehCol },
	{ "TextDrawShowForPlayer",		n_TextDrawShowForPlayer },
	{ "TextDrawShowForAll",			n_TextDrawShowForAll },
	{ "TextDrawHideForPlayer",		n_TextDrawHideForPlayer },
	{ "TextDrawHideForAll",			n_TextDrawHideForAll },
	{ "TextDrawDestroy",				n_TextDrawDestroy },
	{ "CreateObject",				n_CreateObject },
	{ "AttachObjectToVehicle",		n_AttachObjectToVehicle },
	{ "AttachPlayerObjectToVehicle",	n_AttachPlayerObjectToVehicle },
	{ "AttachObjectToObject",		n_AttachObjectToObject },
	{ "SetObjectPos",				n_SetObjectPos },
	{ "SetObjectRot",				n_SetObjectRot },
	{ "GetObjectPos",				n_GetObjectPos },
	{ "GetObjectRot",				n_GetObjectRot },
	{ "GetObjectModel",				n_GetObjectModel },
	{ "SetObjectNoCameraCol",		n_SetObjectNoCameraCol },
	{ "IsValidObject",				n_IsValidObject },
	{ "DestroyObject",				n_DestroyObject },
	{ "IsObjectMoving",				n_IsObjectMoving },
	{ "MoveObject",					n_MoveObject },
	{ "StopObject",					n_StopObject },
	{ "EditObject",					n_EditObject },
	{ "EditPlayerObject",			n_EditPlayerObject },
	{ "SelectObject",				n_SelectObject },
	{ "CancelEdit",					n_CancelEdit },
	{ "SetObjectMaterial",			n_SetObjectMaterial },
	{ "SetObjectMaterialText",		n_SetObjectMaterialText },
	{ "CreatePlayerObject",			n_CreatePlayerObject },
	{ "SetPlayerObjectPos",			n_SetPlayerObjectPos },
	{ "SetPlayerObjectRot",			n_SetPlayerObjectRot },
	{ "GetPlayerObjectPos",			n_GetPlayerObjectPos },
	{ "GetPlayerObjectRot",			n_GetPlayerObjectRot },
	{ "GetPlayerObjectModel",		n_GetPlayerObjectModel },
	{ "SetPlayerObjectNoCameraCol",	n_SetPlayerObjectNoCameraCol },
	{ "IsValidPlayerObject",			n_IsValidPlayerObject },
	{ "DestroyPlayerObject",			n_DestroyPlayerObject },
	{ "IsPlayerObjectMoving",		n_IsPlayerObjectMoving },
	{ "MovePlayerObject",			n_MovePlayerObject },
	{ "StopPlayerObject",			n_StopPlayerObject },
	{ "SetPlayerObjectMaterial",		n_SetPlayerObjectMaterial },
	{ "SetPlayerObjectMaterialText",	n_SetPlayerObjectMaterialText },
	{ "AttachObjectToPlayer",		n_AttachObjectToPlayer },
	{ "AttachPlayerObjectToPlayer",	n_AttachPlayerObjectToPlayer },
	{ "SetObjectsDefaultCameraCol",	n_SetObjectsDefaultCameraCol },
	{ "CreateActor",					n_CreateActor },
	{ "DestroyActor",				n_DestroyActor },
	{ "SetActorPos",					n_SetActorPos },
	{ "GetActorPos",					n_GetActorPos },
	{ "SetActorVirtualWorld",		n_SetActorVirtualWorld },
	{ "GetActorVirtualWorld",		n_GetActorVirtualWorld },
	{ "ApplyActorAnimation",			n_ApplyActorAnimation },
	{ "ClearActorAnimations",		n_ClearActorAnimations },
	{ "SetActorFacingAngle",			n_SetActorFacingAngle },
	{ "GetActorFacingAngle",			n_GetActorFacingAngle },
	{ "GetActorHealth",				n_GetActorHealth },
	{ "SetActorHealth",				n_SetActorHealth },
	{ "IsValidActor",				n_IsValidActor },
	{ "SetActorInvulnerable",		n_SetActorInvulnerable },
	{ "IsActorInvulnerable",			n_IsActorInvulnerable },
	{ "CreateMenu",					n_CreateMenu },
	{ "DestroyMenu",					n_DestroyMenu },
	{ "AddMenuItem",					n_AddMenuItem },
	{ "SetMenuColumnHeader",			n_SetMenuColumnHeader },
	{ "ShowMenuForPlayer",			n_ShowMenuForPlayer },
	{ "HideMenuForPlayer",			n_HideMenuForPlayer },
	{ "IsValidMenu",					n_IsValidMenu },
	{ "DisableMenu",					n_DisableMenu },
	{ "DisableMenuRow",				n_DisableMenuRow },
	{ "GetPlayerMenu",				n_GetPlayerMenu },
	{ "SetPlayerTime",				n_SetPlayerTime },
	{ "TogglePlayerClock",			n_TogglePlayerClock },
	{ "GetPlayerTime",				n_GetPlayerTime },
	{ "HTTP",						n_HTTP },
	{ "AddCharModel",				n_AddCharModel },
	{ "AddSimpleModel",				n_AddSimpleModel },
	{ "AddSimpleModelTimed",			n_AddSimpleModelTimed },
	{ "FindModelFileNameFromCRC",	n_FindModelFileNameFromCRC },
	{ "FindTextureFileNameFromCRC",	n_FindTextureFileNameFromCRC },
	{ "RedirectDownload",			n_RedirectDownload },
	{ "GetPlayerCustomSkin",			n_GetPlayerCustomSkin },
	{ NULL, NULL }
};

//----------------------------------------------------------------------------------

// 0x47a100
int amx_CustomInit(AMX *amx)
{
	return amx_Register(amx, custom_Natives, -1);
}

//----------------------------------------------------------------------------------
