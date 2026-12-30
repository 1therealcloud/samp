/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		scrcustom.cpp
	desc:
		Script functions of the npc.

*/

#include "main.h"

#define CHECK_PARAMS(n) { if (params[0] != (n * sizeof(cell))) { logprintf("SCRIPT: Bad parameter count (Count is %d, Should be %d): ", params[0] / sizeof(cell), n); return 0; } }

char* format_amxstring(AMX *amx, cell *params, int parm, int &len);
int set_amxstring(AMX *amx,cell amx_addr,const char *source,int max);

//----------------------------------------------------------------------------------

// native print(const string[])
// 0x41ba40
static cell AMX_NATIVE_CALL n_print(AMX *amx, cell *params)
{
	char* msg;
	amx_StrParam(amx, params[1], msg);
	return 0;
}

//----------------------------------------------------------------------------------

// native printf(const format[], {Float,_}:...)
// 0x41baa0
static cell AMX_NATIVE_CALL n_printf(AMX *amx, cell *params)
{
	return 0;
}

//----------------------------------------------------------------------------------

// native format(output[], len, const format[], {Float,_}:...)
// 0x41bab0
static cell AMX_NATIVE_CALL n_format(AMX *amx, cell *params)
{
	int len;
	return set_amxstring(amx, params[1], format_amxstring(amx, params, 3, len), params[2]);
}

//----------------------------------------------------------------------------------

// native SetTimer(funcname[], interval, repeating)
// 0x41bae0
static cell AMX_NATIVE_CALL n_SetTimer(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	char* szFuncName;
	amx_StrParam(amx, params[1], szFuncName);
	return pNetGame->GetTimers()->New(szFuncName, params[2], params[3], amx);
}

//----------------------------------------------------------------------------------

// native KillTimer(timerid)
// 0x41bb90
static cell AMX_NATIVE_CALL n_KillTimer(AMX *amx, cell *params)
{
	pNetGame->GetTimers()->Kill(params[1]);
	return 1;
}

//----------------------------------------------------------------------------------

// native GetTickCount()
// 0x41bbb0
static cell AMX_NATIVE_CALL n_GetTickCount(AMX *amx, cell *params)
{
	CHECK_PARAMS(0);
	return (cell)GetTickCount();
}

//----------------------------------------------------------------------------------

// native asin(Float:value)
// 0x41bbe0
static cell AMX_NATIVE_CALL n_asin(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	float fResult = (float)(asin(amx_ctof(params[1])) * 180.0f / 3.1415927f);
	return amx_ftoc(fResult);
}

//----------------------------------------------------------------------------------

// native acos(Float:value)
// 0x41bc20
static cell AMX_NATIVE_CALL n_acos(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	float fResult = (float)(acos(amx_ctof(params[1])) * 180.0f / 3.1415927f);
	return amx_ftoc(fResult);
}

//----------------------------------------------------------------------------------

// native atan(Float:value)
// 0x41bc60
static cell AMX_NATIVE_CALL n_atan(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	float fResult = (float)(atan(amx_ctof(params[1])) * 180.0f / 3.1415927f);
	return amx_ftoc(fResult);
}

//----------------------------------------------------------------------------------

// native atan2(Float:x, Float:y)
// 0x41bca0
static cell AMX_NATIVE_CALL n_atan2(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	float fResult = (float)(atan2(amx_ctof(params[1]), amx_ctof(params[2])) * 180.0f / 3.1415927f);
	return amx_ftoc(fResult);
}

//----------------------------------------------------------------------------------

// native StartRecordingPlayback(playbacktype, recordname[])
// 0x41bce0
static cell AMX_NATIVE_CALL n_StartRecordingPlayback(AMX *amx, cell *params)
{
	char* szName;
	amx_StrParam(amx, params[2], szName);

	if(params[1] == RECORDING_TYPE_DRIVER || params[1] == RECORDING_TYPE_ONFOOT) {
		pNetGame->StartPlayback(params[1], szName);
	}
	return 1;
}

//----------------------------------------------------------------------------------

// native StopRecordingPlayback()
// 0x41bd70
static cell AMX_NATIVE_CALL n_StopRecordingPlayback(AMX *amx, cell *params)
{
	pNetGame->StopPlayback();
	return 1;
}

//----------------------------------------------------------------------------------

// native PauseRecordingPlayback()
// 0x41bd90
static cell AMX_NATIVE_CALL n_PauseRecordingPlayback(AMX *amx, cell *params)
{
	pNetGame->PausePlayback();
	return 1;
}

//----------------------------------------------------------------------------------

// native ResumeRecordingPlayback()
// 0x41bdb0
static cell AMX_NATIVE_CALL n_ResumeRecordingPlayback(AMX *amx, cell *params)
{
	pNetGame->ResumePlayback();
	return 1;
}

//----------------------------------------------------------------------------------

// native SendChat(text[])
// 0x41bdd0
static cell AMX_NATIVE_CALL n_SendChat(AMX *amx, cell *params)
{
	char* szText;
	amx_StrParam(amx, params[1], szText);

	if(pNetGame) pNetGame->SendChat(szText);
	return 1;
}

//----------------------------------------------------------------------------------

// native SendCommand(text[])
// 0x41be50
static cell AMX_NATIVE_CALL n_SendCommand(AMX *amx, cell *params)
{
	char* szText;
	amx_StrParam(amx, params[1], szText);

	if(pNetGame) pNetGame->SendCommand(szText);
	return 1;
}

//----------------------------------------------------------------------------------

// native GetPlayerState(playerid)
// 0x41bed0
static cell AMX_NATIVE_CALL n_GetPlayerState(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		return pNetGame->GetPlayerState((PLAYERID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerPos(playerid, &Float:x, &Float:y, &Float:z)
// 0x41bf00
static cell AMX_NATIVE_CALL n_GetPlayerPos(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()) return 0;
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	VECTOR vecPos;
	if(pNetGame->GetPlayerPos((PLAYERID)params[1], &vecPos)) {
		cell* cptr;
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

// native GetPlayerVehicleID(playerid)
// 0x41bfb0
static cell AMX_NATIVE_CALL n_GetPlayerVehicleID(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		return pNetGame->GetPlayerVehicleID((PLAYERID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerArmedWeapon(playerid)
// 0x41bfe0
static cell AMX_NATIVE_CALL n_GetPlayerArmedWeapon(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		return pNetGame->GetPlayerArmedWeapon((PLAYERID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerHealth(playerid)
// 0x41c010
static cell AMX_NATIVE_CALL n_GetPlayerHealth(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		return pNetGame->GetPlayerHealth((PLAYERID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerArmour(playerid)
// 0x41c040
static cell AMX_NATIVE_CALL n_GetPlayerArmour(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		return pNetGame->GetPlayerArmour((PLAYERID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerSpecialAction(playerid)
// 0x41c070
static cell AMX_NATIVE_CALL n_GetPlayerSpecialAction(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		return pNetGame->GetPlayerSpecialAction((PLAYERID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsPlayerStreamedIn(playerid)
// 0x41c0a0
static cell AMX_NATIVE_CALL n_IsPlayerStreamedIn(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		return pNetGame->IsPlayerAdded((PLAYERID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native IsVehicleStreamedIn(vehicleid)
// 0x41c0d0
static cell AMX_NATIVE_CALL n_IsVehicleStreamedIn(AMX *amx, cell *params)
{
	CVehiclePool *pVehiclePool = pNetGame->GetVehiclePool();
	if(pVehiclePool->GetSlotState((VEHICLEID)params[1])) {
		return pNetGame->IsVehicleAdded((VEHICLEID)params[1]);
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerKeys(playerid, &keys, &updown, &leftright)
// 0x41c110
static cell AMX_NATIVE_CALL n_GetPlayerKeys(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	WORD wKeys=0, udAnalog=0, lrAnalog=0;
	if(pPlayerPool->GetSlotState((PLAYERID)params[1]) && pNetGame->GetPlayerKeys((PLAYERID)params[1], &udAnalog, &lrAnalog, &wKeys)) {
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		*cptr = (cell)wKeys;
		amx_GetAddr(amx, params[3], &cptr);
		*cptr = (cell)(short)udAnalog;
		amx_GetAddr(amx, params[4], &cptr);
		*cptr = (cell)(short)lrAnalog;
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerFacingAngle(playerid, &Float:angle)
// not registered
static cell AMX_NATIVE_CALL n_GetPlayerFacingAngle(AMX *amx, cell *params)
{
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
	if(pPlayerPool->GetSlotState((PLAYERID)params[1])) {
		cell* cptr;
		amx_GetAddr(amx, params[2], &cptr);
		float fAngle = pNetGame->GetPlayerFacingAngle((PLAYERID)params[1]);
		*cptr = amx_ftoc(fAngle);
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetMyPos(&Float:x, &Float:y, &Float:z)
// 0x41c1d0
static cell AMX_NATIVE_CALL n_GetMyPos(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()) return 0;

	VECTOR vecPos;
	pNetGame->GetMyPos(&vecPos);

	cell* cptr;
	amx_GetAddr(amx, params[1], &cptr);
	*cptr = amx_ftoc(vecPos.X);
	amx_GetAddr(amx, params[2], &cptr);
	*cptr = amx_ftoc(vecPos.Y);
	amx_GetAddr(amx, params[3], &cptr);
	*cptr = amx_ftoc(vecPos.Z);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetMyPos(Float:x, Float:y, Float:z)
// 0x41c260
static cell AMX_NATIVE_CALL n_SetMyPos(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()) return 0;

	VECTOR vecPos;
	vecPos.X = amx_ctof(params[1]);
	vecPos.Y = amx_ctof(params[2]);
	vecPos.Z = amx_ctof(params[3]);

	pNetGame->SetMyPos(&vecPos);
	return 1;
}

//----------------------------------------------------------------------------------

// native GetMyFacingAngle(&Float:angle)
// 0x41c2a0
static cell AMX_NATIVE_CALL n_GetMyFacingAngle(AMX *amx, cell *params)
{
	cell* cptr;
	amx_GetAddr(amx, params[1], &cptr);
	float fAngle = pNetGame->GetMyFacingAngle();
	*cptr = amx_ftoc(fAngle);
	return 1;
}

//----------------------------------------------------------------------------------

// native SetMyFacingAngle(Float:angle)
// 0x41c2e0
static cell AMX_NATIVE_CALL n_SetMyFacingAngle(AMX *amx, cell *params)
{
	pNetGame->SetMyFacingAngle(amx_ctof(params[1]));
	return 1;
}

//----------------------------------------------------------------------------------

// native GetDistanceFromMeToPoint(Float:X, Float:Y, Float:Z, &Float:Distance)
// 0x41c300
static cell AMX_NATIVE_CALL n_GetDistanceFromMeToPoint(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()) return 0;

	VECTOR vecPos;
	vecPos.X = amx_ctof(params[1]);
	vecPos.Y = amx_ctof(params[2]);
	vecPos.Z = amx_ctof(params[3]);

	float fDistance = pNetGame->GetDistanceFromMeToPoint(&vecPos);

	cell* cptr;
	amx_GetAddr(amx, params[4], &cptr);
	*cptr = amx_ftoc(fDistance);
	return 1;
}

//----------------------------------------------------------------------------------

// native IsPlayerInRangeOfPoint(playerid, Float:range, Float:x, Float:y, Float:z)
// 0x41c370
static cell AMX_NATIVE_CALL n_IsPlayerInRangeOfPoint(AMX *amx, cell *params)
{
	if(!pNetGame->GetPlayerPool()) return 0;
	if(!pNetGame->GetPlayerPool()->GetSlotState((PLAYERID)params[1])) return 0;

	VECTOR vecPos;
	if(pNetGame->GetPlayerPos((PLAYERID)params[1], &vecPos)) {
		float fRange = amx_ctof(params[2]);
		fRange *= fRange;
		float fX = amx_ctof(params[3]);
		float fY = amx_ctof(params[4]);
		float fZ = amx_ctof(params[5]);
		float fDistance = (vecPos.X - fX) * (vecPos.X - fX) + (vecPos.Y - fY) * (vecPos.Y - fY) +
			(vecPos.Z - fZ) * (vecPos.Z - fZ);
		if(fDistance <= fRange) return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

// native GetPlayerName(playerid, name[], len)
// 0x41c410
static cell AMX_NATIVE_CALL n_GetPlayerName(AMX *amx, cell *params)
{
	PLAYERID playerId = (PLAYERID)params[1];
	if(playerId >= MAX_PLAYERS || !pNetGame->GetPlayerPool()->GetSlotState(playerId)) return 0;
	return set_amxstring(amx, params[2], pNetGame->GetPlayerPool()->GetPlayerName(playerId), params[3]);
}

//----------------------------------------------------------------------------------

// native IsPlayerConnected(playerid)
// 0x41c460
static cell AMX_NATIVE_CALL n_IsPlayerConnected(AMX *amx, cell *params)
{
	PLAYERID playerId = (PLAYERID)params[1];
	if(playerId < MAX_PLAYERS && pNetGame->GetPlayerPool()->GetSlotState(playerId)) {
		return 1;
	}
	return 0;
}

//----------------------------------------------------------------------------------

AMX_NATIVE_INFO custom_Natives[] =
{
	{ "print",					n_print },
	{ "printf",					n_printf },
	{ "format",					n_format },
	{ "SetTimer",				n_SetTimer },
	{ "KillTimer",				n_KillTimer },
	{ "GetTickCount",			n_GetTickCount },
	{ "asin",					n_asin },
	{ "acos",					n_acos },
	{ "atan2",					n_atan2 },
	{ "atan",					n_atan },
	{ "StartRecordingPlayback",	n_StartRecordingPlayback },
	{ "StopRecordingPlayback",	n_StopRecordingPlayback },
	{ "PauseRecordingPlayback",	n_PauseRecordingPlayback },
	{ "ResumeRecordingPlayback",	n_ResumeRecordingPlayback },
	{ "SendChat",				n_SendChat },
	{ "SendCommand",				n_SendCommand },
	{ "GetPlayerState",			n_GetPlayerState },
	{ "GetPlayerPos",			n_GetPlayerPos },
	{ "GetPlayerVehicleID",		n_GetPlayerVehicleID },
	{ "GetPlayerArmedWeapon",	n_GetPlayerArmedWeapon },
	{ "GetPlayerHealth",			n_GetPlayerHealth },
	{ "GetPlayerArmour",			n_GetPlayerArmour },
	{ "GetPlayerSpecialAction",	n_GetPlayerSpecialAction },
	{ "IsPlayerStreamedIn",		n_IsPlayerStreamedIn },
	{ "IsVehicleStreamedIn",		n_IsVehicleStreamedIn },
	{ "GetPlayerKeys",			n_GetPlayerKeys },
	{ "GetMyPos",				n_GetMyPos },
	{ "SetMyPos",				n_SetMyPos },
	{ "GetMyFacingAngle",		n_GetMyFacingAngle },
	{ "SetMyFacingAngle",		n_SetMyFacingAngle },
	{ "GetDistanceFromMeToPoint",	n_GetDistanceFromMeToPoint },
	{ "IsPlayerInRangeOfPoint",	n_IsPlayerInRangeOfPoint },
	{ "GetPlayerName",			n_GetPlayerName },
	{ "IsPlayerConnected",		n_IsPlayerConnected },
	{ NULL, NULL }
};

//----------------------------------------------------------------------------------

// 0x41c490
int amx_CustomInit(AMX *amx)
{
	return amx_Register(amx, custom_Natives, -1);
}

//----------------------------------------------------------------------------------
