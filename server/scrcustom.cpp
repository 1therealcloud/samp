#include "main.h"

#define CHECK_PARAMS(n) { if (params[0] != (n * sizeof(cell))) { logprintf("SCRIPT: Bad parameter count (%d != %d): ", params[0], n); return 0; } }

char* format_amxstring(AMX *amx, cell *params, int parm, int &len);
int set_amxstring(AMX *amx,cell amx_addr,const char *source,int max);

extern BOOL bGameModeFinished;
extern CNetGame* pNetGame;

//----------------------------------------------------------------------------------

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

static cell AMX_NATIVE_CALL n_SetGameModeText(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	char* szGameModeText;
	amx_StrParam(amx, params[1], szGameModeText);
	pConsole->SetStringVariable("gamemodetext", szGameModeText);

	return 0;
}

//----------------------------------------------------------------------------------

static cell AMX_NATIVE_CALL n_SetTeamCount(AMX *amx, cell *params)
{
	return 0;
}

//----------------------------------------------------------------------------------

static cell AMX_NATIVE_CALL n_AddPlayerClass(AMX *amx, cell *params)
{
	PLAYER_SPAWN_INFO Spawn;

	Spawn.byteTeam = 255; // Auto team assignment for the old AddPlayerClass
	Spawn.iSkin = (int)params[1];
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

	pNetGame->AddSpawn(&Spawn);

	return 0;
}

//----------------------------------------------------------------------------------

static cell AMX_NATIVE_CALL n_AddPlayerClassEx(AMX *amx, cell *params)
{
	PLAYER_SPAWN_INFO Spawn;

	// BASE INFO
	Spawn.byteTeam = (BYTE)params[1];
	Spawn.iSkin = (int)params[2];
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

	pNetGame->AddSpawn(&Spawn);

	return 0;
}

//----------------------------------------------------------------------------------

static cell AMX_NATIVE_CALL n_AddStaticVehicle(AMX *amx, cell *params)
{
	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	return pNetGame->GetVehiclePool()->New((int)params[1], &vecPos, amx_ctof(params[5]),
		(int)params[6], (int)params[7], 120000);
}

//----------------------------------------------------------------------------------

static cell AMX_NATIVE_CALL n_AddStaticVehicleEx(AMX *amx, cell *params)
{
	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	return pNetGame->GetVehiclePool()->New((int)params[1], &vecPos, amx_ctof(params[5]),
		(int)params[6], (int)params[7], ((int)params[8]) * 1000);
}

//----------------------------------------------------------------------------------

static cell AMX_NATIVE_CALL n_SetVehicleToRespawn(AMX *amx, cell *params)
{
	RakNet::BitStream bsData;
	bsData.Write((BYTE)params[1]);

	RakServerInterface* pRak = pNetGame->GetRakServer();
	pRak->RPC("ScrRespawnVehicle", &bsData, HIGH_PRIORITY, RELIABLE, 0, UNASSIGNED_PLAYER_ID, true, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native AddVehicleComponent(vehicleid, componentid);

static cell AMX_NATIVE_CALL n_AddVehicleComponent(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	if (pNetGame->GetVehiclePool()->GetSlotState((BYTE)params[1]))
	{
		RakNet::BitStream bsData;
		bsData.Write((int)EVENT_TYPE_CARCOMPONENT);
		bsData.Write((DWORD)params[1]);
		bsData.Write((DWORD)params[2]);

		RakServerInterface* pRak = pNetGame->GetRakServer();
		pRak->RPC("ScmEvent", &bsData, HIGH_PRIORITY, RELIABLE, 0, UNASSIGNED_PLAYER_ID, true, false);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------
// native ChangeVehicleColor(vehicleid, color1, color2);

static cell AMX_NATIVE_CALL n_ChangeVehicleColor(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);

	if (pNetGame->GetVehiclePool()->GetSlotState((BYTE)params[1]))
	{
		RakNet::BitStream bsData;
		bsData.Write((int)EVENT_TYPE_CARCOLOR);
		bsData.Write((DWORD)params[1]);
		bsData.Write((DWORD)params[2]);
		bsData.Write((DWORD)params[3]);

		RakServerInterface* pRak = pNetGame->GetRakServer();
		pRak->RPC("ScmEvent", &bsData, HIGH_PRIORITY, RELIABLE, 0, UNASSIGNED_PLAYER_ID, true, false);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------
// native ChangeVehiclePaintjob(vehicleid, paintjobid);

static cell AMX_NATIVE_CALL n_ChangeVehiclePaintjob(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	if (pNetGame->GetVehiclePool()->GetSlotState((BYTE)params[1]))
	{
		RakNet::BitStream bsData;
		bsData.Write((int)EVENT_TYPE_PAINTJOB);
		bsData.Write((DWORD)params[1]);
		bsData.Write((DWORD)params[2]);

		RakServerInterface* pRak = pNetGame->GetRakServer();
		pRak->RPC("ScmEvent", &bsData, HIGH_PRIORITY, RELIABLE, 0, UNASSIGNED_PLAYER_ID, true, false);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------
// native AddStaticPickup(model,type,Float:X,Float:Y,Float:Z);

static cell AMX_NATIVE_CALL n_AddStaticPickup(AMX *amx, cell *params)
{
	VECTOR vecPos;
	vecPos.X = amx_ctof(params[3]);
	vecPos.Y = amx_ctof(params[4]);
	vecPos.Z = amx_ctof(params[5]);

	pNetGame->GetPickupPool()->New(params[1],params[2],vecPos.X,vecPos.Y,vecPos.Z);

	return 1;
}

//----------------------------------------------------------------------------------
// native SetPlayerWorldBounds(playerid,Float:x_max,Float:y_max,Float:x_min,Float:y_min);

static cell AMX_NATIVE_CALL n_SetPlayerWorldBounds(AMX *amx, cell *params)
{
	RakNet::BitStream bsBounds;
	float fBounds[4];

	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);
	if(!pPlayer) return 0;

	fBounds[0] = amx_ctof(params[2]);
	fBounds[1] = amx_ctof(params[3]);
	fBounds[2] = amx_ctof(params[4]);
	fBounds[3] = amx_ctof(params[5]);

	bsBounds.Write(fBounds[0]);
	bsBounds.Write(fBounds[1]);
	bsBounds.Write(fBounds[2]);
	bsBounds.Write(fBounds[3]);

	RakServerInterface* pRak = pNetGame->GetRakServer();
	pRak->RPC("ScrSetWorldBounds", &bsBounds, HIGH_PRIORITY,
		RELIABLE, 0, pRak->GetPlayerIDFromIndex(params[1]), false, false);

	return 0;
}

//----------------------------------------------------------------------------------
// native Kick(playerid)

static cell AMX_NATIVE_CALL n_Kick(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	if (pNetGame->GetPlayerPool()->GetSlotState((BYTE)params[1])) {
		pNetGame->KickPlayer((BYTE)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------
// native Ban(playerid)

static cell AMX_NATIVE_CALL n_Ban(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	if (pNetGame->GetPlayerPool()->GetSlotState((BYTE)params[1])) {
		RakServerInterface* pRak = pNetGame->GetRakServer();
		PlayerID Player = pRak->GetPlayerIDFromIndex(params[1]);

		in_addr in;
		in.s_addr = Player.binaryAddress;
		pNetGame->AddBan(inet_ntoa(in));
		pNetGame->KickPlayer((BYTE)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------
// native IsPlayerAdmin(playerid)

static cell AMX_NATIVE_CALL n_IsPlayerAdmin(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	return pNetGame->GetPlayerPool()->IsAdmin((BYTE)params[1]);
}

//----------------------------------------------------------------------------------
// native SetSpawnInfo(playerid, team, skin, Float:x, Float:y, Float:z, Float:rotation, weapon1, weapon1_ammo, weapon2, weapon2_ammo, weapon3, weapon3_ammo)

static cell AMX_NATIVE_CALL n_SetSpawnInfo(AMX *amx, cell *params)
{
	CHECK_PARAMS(13);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);
	if (pPlayer)
	{
		PLAYER_SPAWN_INFO SpawnInfo;
		SpawnInfo.byteTeam = (BYTE)params[2];
		SpawnInfo.iSkin = (int)params[3];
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
		RakNet::BitStream bsData;
		bsData.Write((PCHAR)&SpawnInfo, sizeof(PLAYER_SPAWN_INFO));
		RakServerInterface *pRak = pNetGame->GetRakServer();
		pRak->RPC("ScrSetSpawnInfo", &bsData, HIGH_PRIORITY, RELIABLE, 0, pRak->GetPlayerIDFromIndex((int)params[1]), false, false);
		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------
// native SetSpawnInfo(playerid)

static cell AMX_NATIVE_CALL n_SpawnPlayer(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	if (pNetGame->GetPlayerPool()->GetSlotState((BYTE)params[1]))
	{
		RakNet::BitStream bsData;
		RakServerInterface *pRak = pNetGame->GetRakServer();
		pRak->RPC("RequestSpawn", &bsData, HIGH_PRIORITY, RELIABLE, 0, pRak->GetPlayerIDFromIndex((int)params[1]), false, false);
		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------
// native GetPlayerTeam(playerid)

static cell AMX_NATIVE_CALL n_GetPlayerTeam(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	CPlayerPool* pPlayerPool = pNetGame->GetPlayerPool();

	if(pPlayerPool->GetSlotState(BYTE(params[1])))
	{
		return pPlayerPool->GetAt(BYTE(params[1]))->GetTeam();
	} else {
		return -1;
	}
}

//----------------------------------------------------------------------------------
// native SetPlayerSkin(playerid, skin)

static cell AMX_NATIVE_CALL n_SetPlayerSkin(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	RakNet::BitStream bsData;
	bsData.Write((int)params[1]); // player id
	bsData.Write((int)params[2]); // skin id
	RakServerInterface *pRak = pNetGame->GetRakServer();
	pRak->RPC("ScrSetPlayerSkin", &bsData, HIGH_PRIORITY, RELIABLE, 0, UNASSIGNED_PLAYER_ID, true, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native SetPlayerTeam(playerid, team)

static cell AMX_NATIVE_CALL n_SetPlayerTeam(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	CPlayerPool* pPlayerPool = pNetGame->GetPlayerPool();

	if(pPlayerPool->GetSlotState(BYTE(params[1])))
	{
		RakNet::BitStream bsParams;
		bsParams.Write((int)params[1]); // playerid
		bsParams.Write((int)params[2]); // team id
		RakServerInterface* pRak = pNetGame->GetRakServer();
		pRak->RPC("ScrSetPlayerTeam", &bsParams, HIGH_PRIORITY, RELIABLE, 0, UNASSIGNED_PLAYER_ID, true, false);
		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------
// native GetPlayerPos(playerid, &Float:x, &Float:y, &Float:z)

static cell AMX_NATIVE_CALL n_GetPlayerPos(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);

	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);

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
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------
// native SetPlayerPos(playerid, Float:x, Float:y, Float:z)

static cell AMX_NATIVE_CALL n_SetPlayerPos(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);

	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	RakNet::BitStream bsParams;
	bsParams.Write(vecPos.X);	// X
	bsParams.Write(vecPos.Y);	// Y
	bsParams.Write(vecPos.Z);	// Z

	RakServerInterface* pRak = pNetGame->GetRakServer();
	pRak->RPC("ScrSetPlayerPos", &bsParams, HIGH_PRIORITY, RELIABLE, 0,
		pRak->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native GetPlayerHealth(playerid, &Float:health)

static cell AMX_NATIVE_CALL n_GetPlayerHealth(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);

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
// native SetPlayerHealth(playerid,Float:health)

static cell AMX_NATIVE_CALL n_SetPlayerHealth(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	float fHealth = amx_ctof(params[2]);

	RakNet::BitStream bsHealth;
	bsHealth.Write(fHealth);

	//logprintf("Setting health of %d to %f:", params[1], fHealth);

	pNetGame->GetRakServer()->RPC("ScrSetPlayerHealth", &bsHealth, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native PutPlayerInVehicle(playerid, vehicleid, seatid)

static cell AMX_NATIVE_CALL n_PutPlayerInVehicle(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);

	RakNet::BitStream bsParams;
	bsParams.Write((int)params[2]);	// vehicleid
	bsParams.Write((int)params[3]);	// seatid

	RakServerInterface *pRak = pNetGame->GetRakServer();
	pRak->RPC("ScrPutPlayerInVehicle", &bsParams, HIGH_PRIORITY,
		RELIABLE, 0, pRak->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native RemovePlayerFromVehicle(playerid)

static cell AMX_NATIVE_CALL n_RemovePlayerFromVehicle(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	RakNet::BitStream bsParams;

	RakServerInterface *pRak = pNetGame->GetRakServer();
	pNetGame->GetRakServer()->RPC("ScrRemovePlayerFromVehicle", &bsParams, HIGH_PRIORITY,
		RELIABLE, 0, pRak->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native IsPlayerInVehicle(playerid, vehicleid)

static cell AMX_NATIVE_CALL n_IsPlayerInVehicle(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);
	BYTE byteState = pPlayer->GetState();
	if ((byteState == PLAYER_STATE_DRIVER) || (byteState == PLAYER_STATE_PASSENGER))
	{
		if (pPlayer->m_byteVehicleID == params[2])
		{
			return 1;
		}
	}

	return 0;
}

//----------------------------------------------------------------------------------
// native IsPlayerInAnyVehicle(playerid)

static cell AMX_NATIVE_CALL n_IsPlayerInAnyVehicle(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	BYTE byteState = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1])->GetState();

	if ((byteState == PLAYER_STATE_DRIVER) || (byteState == PLAYER_STATE_PASSENGER))
	{
		return 1;
	}

	return 0;
}

//----------------------------------------------------------------------------------
// native GetPlayerName(playerid, const name[], len)

static cell AMX_NATIVE_CALL n_GetPlayerName(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);

	return set_amxstring(amx, params[2], pNetGame->GetPlayerPool()->GetPlayerName((BYTE)params[1]), params[3]);
}

//----------------------------------------------------------------------------------
// native GetWeaponName(weaponid, const name[], len)

static cell AMX_NATIVE_CALL n_GetWeaponName(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	if(params[1] > WEAPON_COLLISION) return 0;

	return set_amxstring(amx,params[2],pNetGame->GetWeaponName(params[1]),params[3]);
}

//----------------------------------------------------------------------------------
// native CreateVehicle(vehicletype, Float:x, Float:y, Float:z, Float:rotation, color1, color2, respawndelay)

static cell AMX_NATIVE_CALL n_CreateVehicle(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);

	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	return pNetGame->GetVehiclePool()->New((int)params[1], &vecPos, amx_ctof(params[5]),
		(int)params[6], (int)params[7], ((int)params[8]) * 1000);
}

//----------------------------------------------------------------------------------
// native GetVehiclePos(vehicleid, &Float:x, &Float:y, &Float:z)

static cell AMX_NATIVE_CALL n_GetVehiclePos(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);

	CVehicle* pVehicle = pNetGame->GetVehiclePool()->GetAt((BYTE)params[1]);

	if (pVehicle)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pVehicle->m_matWorld.pos.X);
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = amx_ftoc(pVehicle->m_matWorld.pos.Y);
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = amx_ftoc(pVehicle->m_matWorld.pos.Z);

		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------
// native SetVehiclePos(vehicleid, Float:x, Float:y, Float:z)

static cell AMX_NATIVE_CALL n_SetVehiclePos(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);

	CVehicle* pVehicle = pNetGame->GetVehiclePool()->GetAt((BYTE)params[1]);

	if (pVehicle)
	{
		if (pVehicle->m_byteDriverID != INVALID_ID)
		{
			RakNet::BitStream bsParams;
			bsParams.Write((int)params[1]);
			bsParams.Write(amx_ctof(params[2]));
			bsParams.Write(amx_ctof(params[3]));
			bsParams.Write(amx_ctof(params[4]));
			RakServerInterface* pRak = pNetGame->GetRakServer();
			pRak->RPC("ScrSetVehiclePos", &bsParams, HIGH_PRIORITY,
				RELIABLE, 0, pRak->GetPlayerIDFromIndex(pVehicle->m_byteDriverID), false, false);
		}

		pVehicle->m_matWorld.pos.X = amx_ctof(params[2]);
		pVehicle->m_matWorld.pos.Y = amx_ctof(params[3]);
		pVehicle->m_matWorld.pos.Z = amx_ctof(params[4]);

		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------
// native SendClientMessage(playerid, color, const message[])

static cell AMX_NATIVE_CALL n_SendClientMessage(AMX *amx, cell *params)
{
	PlayerID pidPlayer = pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]);
	char* szMessage;
	amx_StrParam(amx, params[3], szMessage);
	pNetGame->SendClientMessage(pidPlayer,params[2],szMessage);

	return 1;
}

//----------------------------------------------------------------------------------
// native SendClientMessageToAll(color, const message[])

static cell AMX_NATIVE_CALL n_SendClientMessageToAll(AMX *amx, cell *params)
{
	char* szMessage;
	amx_StrParam(amx, params[2], szMessage);
	pNetGame->SendClientMessageToAll(params[1],szMessage);

	return 1;
}

//----------------------------------------------------------------------------------
// native SendDeathMessage(killer,killee,weapon)

static cell AMX_NATIVE_CALL n_SendDeathMessage(AMX *amx, cell *params)
{
	RakServerInterface* pRak = pNetGame->GetRakServer();
	RakNet::BitStream bsDM;
	bsDM.Write((BYTE)params[1]);
	bsDM.Write((BYTE)params[2]);
	bsDM.Write((BYTE)params[3]);

	pRak->RPC("ScrDeathMessage", &bsDM, HIGH_PRIORITY,
		RELIABLE, 0, UNASSIGNED_PLAYER_ID, true, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native SetPlayerColor(playerid, color)

static cell AMX_NATIVE_CALL n_SetPlayerColor(AMX *amx, cell *params)
{
	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);
	if(pPlayer) {
		pPlayer->SetPlayerColor(params[2]);
	}

	return 1;
}

//----------------------------------------------------------------------------------
// native GetPlayerColor(playerid)

static cell AMX_NATIVE_CALL n_GetPlayerColor(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);
	if(pPlayer) {
		return pPlayer->GetPlayerColor();
	}

	return 0;
}

//----------------------------------------------------------------------------------
// native GetPlayerVehicleID(playerid)

static cell AMX_NATIVE_CALL n_GetPlayerVehicleID(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);
	if(pPlayer) {
		return pPlayer->m_byteVehicleID;
	}
	return 0;
}

//----------------------------------------------------------------------------------
// native SetPlayerCheckpoint(playerid, Float:x, Float:y, Float:z, Float:size)

static cell AMX_NATIVE_CALL n_SetPlayerCheckpoint(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);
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

static cell AMX_NATIVE_CALL n_DisablePlayerCheckpoint(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);
	if (pPlayer)
	{
		pPlayer->ToggleCheckpoint(FALSE);

		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------
// native IsPlayerInCheckpoint(playerid)

static cell AMX_NATIVE_CALL n_IsPlayerInCheckpoint(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);
	if (pPlayer)
	{
		return pPlayer->IsInCheckpoint();
	}
	return 0;
}

//----------------------------------------------------------------------------------
// native GameTextForAll(strtext,displaytime,style)

static cell AMX_NATIVE_CALL n_GameTextForAll(AMX *amx, cell *params)
{
	char *szMessage;
	int iLength;
	int iTime;
	int iStyle;

	amx_StrParam(amx, params[1], szMessage);
	iTime = params[2];
	iStyle = params[3];
	iLength = strlen(szMessage);

	if(!iLength) return 0;

	RakNet::BitStream bsParams;
	bsParams.Write(iStyle);
	bsParams.Write(iTime);
	bsParams.Write(iLength);
	bsParams.Write(szMessage,iLength);
	pNetGame->GetRakServer()->RPC("ScrDisplayGameText", &bsParams, HIGH_PRIORITY,
		RELIABLE, 0, UNASSIGNED_PLAYER_ID, true, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native GameTextForPlayer(playerid,strtext,displaytime,style)

static cell AMX_NATIVE_CALL n_GameTextForPlayer(AMX *amx, cell *params)
{
	char *szMessage;
	int iLength;
	int iTime;
	int iStyle;

	amx_StrParam(amx, params[2], szMessage);
	iTime = params[3];
	iStyle = params[4];
	iLength = strlen(szMessage);

	if(!iLength) return 0;

	RakNet::BitStream bsParams;
	bsParams.Write(iStyle);
	bsParams.Write(iTime);
	bsParams.Write(iLength);
	bsParams.Write(szMessage,iLength);
	pNetGame->GetRakServer()->RPC("ScrDisplayGameText", &bsParams, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native SetPlayerInterior(playerid,interiorid)

static cell AMX_NATIVE_CALL n_SetPlayerInterior(AMX *amx, cell *params)
{
	RakNet::BitStream bsParams;
	BYTE byteInteriorID = (BYTE)params[2];
	bsParams.Write(byteInteriorID);

	pNetGame->GetRakServer()->RPC("ScrSetInterior", &bsParams, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native SetPlayerCameraPos(playerid,x,y,z)

static cell AMX_NATIVE_CALL n_SetPlayerCameraPos(AMX *amx, cell *params)
{
	RakNet::BitStream bsParams;

	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	bsParams.Write(vecPos.X);
	bsParams.Write(vecPos.Y);
	bsParams.Write(vecPos.Z);

	pNetGame->GetRakServer()->RPC("ScrSetCameraPos", &bsParams, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native SetPlayerCameraLookAt(playerid,x,y,z)

static cell AMX_NATIVE_CALL n_SetPlayerCameraLookAt(AMX *amx, cell *params)
{
	RakNet::BitStream bsParams;

	VECTOR vecPos;
	vecPos.X = amx_ctof(params[2]);
	vecPos.Y = amx_ctof(params[3]);
	vecPos.Z = amx_ctof(params[4]);

	bsParams.Write(vecPos.X);
	bsParams.Write(vecPos.Y);
	bsParams.Write(vecPos.Z);

	pNetGame->GetRakServer()->RPC("ScrSetCameraLookAt", &bsParams, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native SetCameraBehindPlayer(playerid)

static cell AMX_NATIVE_CALL n_SetCameraBehindPlayer(AMX *amx, cell *params)
{
	RakNet::BitStream bsParams;
	RakServerInterface* pRak = pNetGame->GetRakServer();
	pRak->RPC("ScrSetCameraBehindPlayer", &bsParams, HIGH_PRIORITY, RELIABLE, 0,
		pRak->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native TogglePlayerControllable(playerid, toggle);

static cell AMX_NATIVE_CALL n_TogglePlayerControllable(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	RakNet::BitStream bsParams;
	RakServerInterface* pRak = pNetGame->GetRakServer();
	bsParams.Write((int)params[2]);
	pRak->RPC("ScrTogglePlayerControllable", &bsParams, HIGH_PRIORITY, RELIABLE, 0,
		pRak->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native SetVehicleParametersForPlayer(vehicleid,playerid,objective,doorslocked)

static cell AMX_NATIVE_CALL n_SetVehicleParamsForPlayer(AMX *amx, cell *params)
{
	RakNet::BitStream bsParams;
	BYTE byteVehicleID = (BYTE)params[1];
	BYTE byteObjectiveVehicle = (BYTE)params[3];
	BYTE byteDoorsLocked = (BYTE)params[4];

	bsParams.Write(byteVehicleID);
	bsParams.Write(byteObjectiveVehicle);
	bsParams.Write(byteDoorsLocked);

	pNetGame->GetRakServer()->RPC("ScrVehicleParams", &bsParams, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[2]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native SetPlayerScore(playerid,score)

static cell AMX_NATIVE_CALL n_SetPlayerScore(AMX *amx, cell *params)
{
	BYTE bytePlayerID = (BYTE)params[1];
	int iScore = (int)params[2];

	if(pNetGame->GetPlayerPool()->GetSlotState(bytePlayerID)) {
		pNetGame->GetPlayerPool()->SetPlayerScore(bytePlayerID,iScore);
	}

	return 1;
}

//----------------------------------------------------------------------------------
// native GetPlayerScore(playerid)

static cell AMX_NATIVE_CALL n_GetPlayerScore(AMX *amx, cell *params)
{
	BYTE bytePlayerID = (BYTE)params[1];

	return pNetGame->GetPlayerPool()->GetPlayerScore(bytePlayerID);
}

//----------------------------------------------------------------------------------
// native GivePlayerMoney(playerid,money)

static cell AMX_NATIVE_CALL n_GivePlayerMoney(AMX *amx, cell *params)
{
	RakNet::BitStream bsMoney;
	bsMoney.Write((int)params[2]);

	CPlayerPool *pPool = pNetGame->GetPlayerPool();

	if( pPool->GetSlotState((BYTE)params[1]) ) {
		pPool->SetPlayerMoney((BYTE)params[1], pPool->GetPlayerMoney((BYTE)params[1]) + params[2]);
	}

	pNetGame->GetRakServer()->RPC("ScrHaveSomeMoney", &bsMoney, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native GetPlayerMoney(playerid)

static cell AMX_NATIVE_CALL n_GetPlayerMoney(AMX *amx, cell *params)
{
	BYTE bytePlayerID = (BYTE)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(pPlayerPool->GetSlotState(bytePlayerID)) {
		return pPlayerPool->GetPlayerMoney(bytePlayerID);
	}

	return 0;
}

//----------------------------------------------------------------------------------
// native ResetPlayerMoney(playerid)

static cell AMX_NATIVE_CALL n_ResetPlayerMoney(AMX *amx, cell *params)
{
	RakNet::BitStream bsMoney;

	BYTE bytePlayerID = (BYTE)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if(pPlayerPool->GetSlotState(bytePlayerID)) {
		pPlayerPool->SetPlayerMoney(bytePlayerID,0);
		pNetGame->GetRakServer()->RPC("ScrResetMoney", &bsMoney, HIGH_PRIORITY,
			RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(bytePlayerID), false, false);
	}

	return 1;
}

//----------------------------------------------------------------------------------
// native IsPlayerConnected(playerid)

static cell AMX_NATIVE_CALL n_IsPlayerConnected(AMX *amx, cell *params)
{
	BYTE bytePlayerID = (BYTE)params[1];
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	if (pPlayerPool->GetSlotState(bytePlayerID)) {
		return 1;
	}

	return 0;
}

//----------------------------------------------------------------------------------
// native GetPlayerState(playerid)

static cell AMX_NATIVE_CALL n_GetPlayerState(AMX *amx, cell *params)
{
	BYTE bytePlayerID = (BYTE)params[1];
	CPlayer *pPlayer = pNetGame->GetPlayerPool()->GetAt(bytePlayerID);

	if(pPlayer) {
		return pPlayer->GetState();
	}

	return PLAYER_STATE_NONE;
}

//----------------------------------------------------------------------------------
// native SetPlayerFacingAngle(playerid,Float:ang);

static cell AMX_NATIVE_CALL n_SetPlayerFacingAngle(AMX *amx, cell *params)
{
	RakNet::BitStream bsFace;
	float fFace = amx_ctof(params[2]);
	bsFace.Write(fFace);
	pNetGame->GetRakServer()->RPC("ScrSetPlayerFacingAngle", &bsFace, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native GetPlayerFacingAngle(playerid,&Float:ang);

static cell AMX_NATIVE_CALL n_GetPlayerFacingAngle(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	CPlayer* pPlayer = pNetGame->GetPlayerPool()->GetAt((BYTE)params[1]);

	if (pPlayer)
	{
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = amx_ftoc(pPlayer->m_fRotation);

		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------
// native ResetPlayerWeapons(playerid);

static cell AMX_NATIVE_CALL n_ResetPlayerWeapons(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	RakNet::BitStream bsData;
	pNetGame->GetRakServer()->RPC("ScrResetPlayerWeapons", &bsData, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);
	return 1;
}

//----------------------------------------------------------------------------------
// native GivePlayerWeapon(playerid,weaponid,ammo);

static cell AMX_NATIVE_CALL n_GivePlayerWeapon(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);

	RakNet::BitStream bsData;
	bsData.Write((int)params[2]); // weaponid
	bsData.Write((int)params[3]); // ammo
	pNetGame->GetRakServer()->RPC("ScrGivePlayerWeapon", &bsData, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);
	return 1;
}

//----------------------------------------------------------------------------------
// native SetWorldTime(hour)

static cell AMX_NATIVE_CALL n_SetWorldTime(AMX *amx, cell *params)
{
	BYTE byteHour = (BYTE)params[1];
	pNetGame->SetWorldTime(byteHour);
	return 1;
}

//----------------------------------------------------------------------------------
// native print(const string[])

static cell AMX_NATIVE_CALL n_print(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	char* msg;
	amx_StrParam(amx, params[1], msg);
	logprintf(msg);
	return 0;
}

//----------------------------------------------------------------------------------
// native printf(const format[], {Float,_}:...)

static cell AMX_NATIVE_CALL n_printf(AMX *amx, cell *params)
{
	int len;
	logprintf(format_amxstring(amx, params, 1, len));

	return 0;
}

//----------------------------------------------------------------------------------
// native format(output[], len, const format[], {Float,_}:...)

static cell AMX_NATIVE_CALL n_format(AMX *amx, cell *params)
{
  int len;
  return set_amxstring(amx, params[1], format_amxstring(amx, params, 3, len), params[2]);
}

//----------------------------------------------------------------------------------
// native SetTimer(funcname[], interval, repeating)

static cell AMX_NATIVE_CALL n_SetTimer(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);

	char* szFuncName;
	amx_StrParam(amx, params[1], szFuncName);
	return pNetGame->GetGameMode()->GetTimers()->New(szFuncName, params[2], params[3], amx);
}

//----------------------------------------------------------------------------------
// native KillTimer(timerid)

static cell AMX_NATIVE_CALL n_KillTimer(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);

	pNetGame->GetGameMode()->GetTimers()->Delete(params[1]);

	return 1;
}

//----------------------------------------------------------------------------------
// native GetTickCount()

static cell AMX_NATIVE_CALL n_GetTickCount(AMX *amx, cell *params)
{
	CHECK_PARAMS(0);

#ifdef WIN32
	return GetTickCount();
#else
	return 0;
#endif
}

//----------------------------------------------------------------------------------
// native GetMaxPlayers()

static cell AMX_NATIVE_CALL n_GetMaxPlayers(AMX *amx, cell *params)
{
	CHECK_PARAMS(0);

	return pConsole->GetIntVariable("maxplayers");
}

//----------------------------------------------------------------------------------
// native SetVehicleZAngle(vehicleid, Float:z_angle)

static cell AMX_NATIVE_CALL n_SetVehicleZAngle(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);

	CVehicle* pVehicle = pNetGame->GetVehiclePool()->GetAt((BYTE)params[1]);

	if (pVehicle)
	{
		if (pVehicle->m_byteDriverID != INVALID_ID)
		{
			RakNet::BitStream bsParams;
			bsParams.Write((int)params[1]);
			bsParams.Write(amx_ctof(params[2]));

			RakServerInterface* pRak = pNetGame->GetRakServer();
			pRak->RPC("ScrSetVehicleZAngle", &bsParams, HIGH_PRIORITY,
				RELIABLE, 0, pRak->GetPlayerIDFromIndex(pVehicle->m_byteDriverID), false, false);
		}
		return 1;
	} else {
		return 0;
	}
}

//----------------------------------------------------------------------------------
// native PlayerPlaySound(playerid, soundid, Float:x, Float:y, Float:z)

static cell AMX_NATIVE_CALL n_PlayerPlaySound(AMX *amx, cell *params)
{
	RakNet::BitStream bsParams;

	bsParams.Write(params[2]);
	bsParams.Write(amx_ctof(params[3]));
	bsParams.Write(amx_ctof(params[4]));
	bsParams.Write(amx_ctof(params[5]));

	pNetGame->GetRakServer()->RPC("ScrPlaySound", &bsParams, HIGH_PRIORITY,
		RELIABLE, 0, pNetGame->GetRakServer()->GetPlayerIDFromIndex(params[1]), false, false);

	return 1;
}

//----------------------------------------------------------------------------------
// native ShowNameTags(show)

static cell AMX_NATIVE_CALL n_ShowNameTags(AMX *amx, cell *params)
{
	pNetGame->m_byteShowNameTags = (BYTE)params[1];
	return 1;
}

//----------------------------------------------------------------------------------
// native ShowPlayerMarkers(show)

static cell AMX_NATIVE_CALL n_ShowPlayerMarkers(AMX *amx, cell *params)
{
	pNetGame->m_byteShowPlayerMarkers = (BYTE)params[1];
	return 1;
}

//----------------------------------------------------------------------------------

AMX_NATIVE_INFO custom_Natives[] =
{
	{ "print",						n_print },
	{ "printf",						n_printf },
	{ "format",						n_format },
	{ "SetTimer",					n_SetTimer },
	{ "KillTimer",					n_KillTimer },
	{ "GetTickCount",				n_GetTickCount },
	{ "GetMaxPlayers",				n_GetMaxPlayers },
	{ "GameModeExit",				n_GameModeExit },
	{ "GameTextForAll",				n_GameTextForAll },
	{ "GameTextForPlayer",			n_GameTextForPlayer },
	{ "SetGameModeText",			n_SetGameModeText },
	{ "SetTeamCount",				n_SetTeamCount },
	{ "AddPlayerClass",				n_AddPlayerClass },
	{ "AddPlayerClassEx",			n_AddPlayerClassEx },
	{ "AddStaticVehicle",			n_AddStaticVehicle },
	{ "AddStaticVehicleEx",			n_AddStaticVehicleEx },
	{ "AddStaticPickup",			n_AddStaticPickup },
	{ "SetPlayerWorldBounds",		n_SetPlayerWorldBounds },
	{ "ShowNameTags",				n_ShowNameTags },
	{ "ShowPlayerMarkers",			n_ShowPlayerMarkers },
	{ "SetWorldTime",				n_SetWorldTime },
	{ "GetWeaponName",				n_GetWeaponName },
	{ "IsPlayerAdmin",				n_IsPlayerAdmin },
	{ "Kick",						n_Kick },
	{ "Ban",						n_Ban },
	{ "SetSpawnInfo",				n_SetSpawnInfo },
	{ "SpawnPlayer",				n_SpawnPlayer },
	{ "SetPlayerTeam",				n_SetPlayerTeam },
	{ "GetPlayerTeam",				n_GetPlayerTeam },
	{ "SetPlayerSkin",				n_SetPlayerSkin },
	{ "GetPlayerPos",				n_GetPlayerPos },
	{ "SetPlayerPos",				n_SetPlayerPos },
	{ "GetPlayerHealth",			n_GetPlayerHealth },
	{ "SetPlayerHealth",			n_SetPlayerHealth },
	{ "SetPlayerColor",				n_SetPlayerColor },
	{ "GetPlayerColor",				n_GetPlayerColor },
	{ "GetPlayerVehicleID",			n_GetPlayerVehicleID },
	{ "PutPlayerInVehicle",			n_PutPlayerInVehicle },
	{ "RemovePlayerFromVehicle",	n_RemovePlayerFromVehicle },
	{ "IsPlayerInVehicle",			n_IsPlayerInVehicle },
	{ "IsPlayerInAnyVehicle",		n_IsPlayerInAnyVehicle },
	{ "GetPlayerName",				n_GetPlayerName },
	{ "SetPlayerColor",				n_SetPlayerColor },
	{ "GetPlayerColor",				n_GetPlayerColor },
	{ "GetPlayerVehicleID",			n_GetPlayerVehicleID },
	{ "SetPlayerCheckpoint",		n_SetPlayerCheckpoint },
	{ "DisablePlayerCheckpoint",	n_DisablePlayerCheckpoint },
	{ "IsPlayerInCheckpoint",		n_IsPlayerInCheckpoint },
	{ "SetPlayerInterior",			n_SetPlayerInterior },
	{ "SetPlayerCameraLookAt",		n_SetPlayerCameraLookAt },
	{ "SetPlayerCameraPos",			n_SetPlayerCameraPos },
	{ "SetCameraBehindPlayer",		n_SetCameraBehindPlayer },
	{ "TogglePlayerControllable",	n_TogglePlayerControllable },
	{ "PlayerPlaySound",			n_PlayerPlaySound },
	{ "SetPlayerScore",				n_SetPlayerScore },
	{ "GetPlayerScore",				n_GetPlayerScore },
	{ "SetPlayerFacingAngle",		n_SetPlayerFacingAngle },
	{ "GetPlayerFacingAngle",		n_GetPlayerFacingAngle },
	{ "GivePlayerMoney",			n_GivePlayerMoney },
	{ "GetPlayerMoney",				n_GetPlayerMoney },
	{ "ResetPlayerMoney",			n_ResetPlayerMoney },
	{ "IsPlayerConnected",			n_IsPlayerConnected },
	{ "GetPlayerState",				n_GetPlayerState },
	{ "ResetPlayerWeapons",			n_ResetPlayerWeapons },
	{ "GivePlayerWeapon",			n_GivePlayerWeapon },
	{ "CreateVehicle",				n_CreateVehicle },
	{ "GetVehiclePos",				n_GetVehiclePos },
	{ "SetVehiclePos",				n_SetVehiclePos },
	{ "SetVehicleZAngle",			n_SetVehicleZAngle },
	{ "SetVehicleParamsForPlayer",	n_SetVehicleParamsForPlayer },
	{ "SetVehicleToRespawn",		n_SetVehicleToRespawn },
	{ "AddVehicleComponent",		n_AddVehicleComponent },
	{ "ChangeVehicleColor",			n_ChangeVehicleColor },
	{ "ChangeVehiclePaintjob",		n_ChangeVehiclePaintjob },
	{ "SendClientMessage",			n_SendClientMessage },
	{ "SendClientMessageToAll",		n_SendClientMessageToAll },
	{ "SendDeathMessage",			n_SendDeathMessage },
	{ "GameTextForAll",				n_GameTextForAll },
	{ "GameTextForPlayer",			n_GameTextForPlayer },
	{ NULL,							NULL }
};

//----------------------------------------------------------------------------------

int amx_CustomInit(AMX *amx)
{
	return amx_Register(amx, custom_Natives, -1);
}

//----------------------------------------------------------------------------------
