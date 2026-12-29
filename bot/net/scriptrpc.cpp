/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		net/scriptrpc.cpp
	desc:
		RPC handlers of the script functions.

*/

#include "../main.h"

//----------------------------------------------------

// 0x419790
void ScrSetSpawnInfo(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	PLAYER_SPAWN_INFO SpawnInfo;
	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();

	bsData.Read((PCHAR)&SpawnInfo,sizeof(PLAYER_SPAWN_INFO));
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerTeam(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerName(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerSkin(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x419b80
void ScrSetPlayerPos(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	bsData.Read(ofSync.vecPos.X);
	bsData.Read(ofSync.vecPos.Y);
	bsData.Read(ofSync.vecPos.Z);
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerPositionFindZ(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerHealth(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x419c30
void ScrPutPlayerInVehicle(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	VEHICLEID VehicleID;
	BYTE byteSeatID;
	bsData.Read(VehicleID);
	bsData.Read(byteSeatID);

	wCurrentVehicleID = VehicleID;
	byteCurrentSeatID = byteSeatID;

	if(pNetGame->GetBotMode()) pNetGame->GetBotMode()->OnNPCEnterVehicle(VehicleID,byteSeatID);
}

//----------------------------------------------------

// 0x419820
void ScrRemovePlayerFromVehicle(RPCParameters *rpcParams)
{
	wCurrentVehicleID = INVALID_VEHICLE_ID;
	byteCurrentSeatID = 0;

	if(pNetGame->GetBotMode()) pNetGame->GetBotMode()->OnNPCExitVehicle();
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerColor(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x419d00
void ScrDisplayGameText(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	char szMessage[512];
	int iType,iTime,iLength;

	bsData.Read(iType);
	bsData.Read(iTime);
	bsData.Read(iLength);

	if(iLength > 512) return;

	bsData.Read(szMessage,iLength);
	szMessage[iLength] = '\0';
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerInterior(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerCameraPosition(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerCameraLookAt(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetVehiclePosition(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetVehicleZAngle(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetVehicleParamsForPlayer(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrLinkVehicleToInterior(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetCameraBehindPlayer(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrTogglePlayerControllable(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrPlaySound(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerWorldBounds(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrGivePlayerMoney(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x419dd0
void ScrSetPlayerFacingAngle(RPCParameters *rpcParams)
{
	unsigned char *Data = rpcParams->input;
	int iBitLength = rpcParams->numberOfBitsOfData;
	PlayerID sender = rpcParams->sender;

	RakNet::BitStream bsData((PCHAR)Data,(iBitLength/8)+1,false);
	float fAngle;
	bsData.Read(fAngle);

	pNetGame->SetMyFacingAngle(fAngle);
}

//----------------------------------------------------

// 0x418590
void ScrResetPlayerMoney(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrResetPlayerWeapons(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrGivePlayerWeapon(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void Nop64(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrDeathMessage(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerMapIcon(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrRemovePlayerMapIcon(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerArmor(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerAmmo(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetGravity(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetVehicleHealth(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrAttachTrailerToVehicle(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrDetachTrailerFromVehicle(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrCreateObject(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetObjectPosition(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetObjectRotation(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrDestroyObject(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerVirtualWorld(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetVehicleVirtualWorld(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrCreateExplosion(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrShowPlayerNametagForPlayer(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrMoveObject(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrStopObject(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetNumberPlate(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrTogglePlayerSpectating(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void Nop125(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrPlayerSpectatePlayer(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrPlayerSpectateVehicle(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrMoveVehicleComponent(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrForceClassSelection(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrAttachObjectToPlayer(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrInitMenu(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrShowMenu(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrHideMenu(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerWantedLevel(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrShowTextDraw(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrHideTextDrawForPlayer(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrGangZoneCreate(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrGangZoneDestroy(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrGangZoneFlash(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrGangZoneStopFlash(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrApplyAnimation(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrClearAnimations(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x418590
void ScrSetPlayerSpecialAction(RPCParameters *rpcParams)
{
}

//----------------------------------------------------

// 0x419e70
void RegisterScriptRPCs(RakClientInterface * pRakClient)
{
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetSpawnInfo,ScrSetSpawnInfo);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerTeam,ScrSetPlayerTeam);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerSkin,ScrSetPlayerSkin);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerName,ScrSetPlayerName);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerPosition,ScrSetPlayerPos);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerPositionFindZ,ScrSetPlayerPositionFindZ);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerHealth,ScrSetPlayerHealth);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrPutPlayerInVehicle,ScrPutPlayerInVehicle);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrRemovePlayerFromVehicle,ScrRemovePlayerFromVehicle);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerColor,ScrSetPlayerColor);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrDisplayGametext,ScrDisplayGameText);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerInterior,ScrSetPlayerInterior);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraPosition,ScrSetPlayerCameraPosition);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraLookAt,ScrSetPlayerCameraLookAt);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetVehiclePosition,ScrSetVehiclePosition);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleZAngle,ScrSetVehicleZAngle);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleParamsForPlayer,ScrSetVehicleParamsForPlayer);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetCameraBehindPlayer,ScrSetCameraBehindPlayer);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrTogglePlayerControllable,ScrTogglePlayerControllable);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrPlaySound,ScrPlaySound);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerWorldBounds,ScrSetPlayerWorldBounds);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrGivePlayerMoney,ScrGivePlayerMoney);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerFacingAngle,ScrSetPlayerFacingAngle);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrResetPlayerMoney,ScrResetPlayerMoney);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrResetPlayerWeapons,ScrResetPlayerWeapons);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrGivePlayerWeapon,ScrGivePlayerWeapon);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_Nop64,Nop64);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrLinkVehicleToInterior,ScrLinkVehicleToInterior);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerArmor,ScrSetPlayerArmor);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrDeathMessage,ScrDeathMessage);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerMapIcon,ScrSetPlayerMapIcon);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrRemovePlayerMapIcon,ScrRemovePlayerMapIcon);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerAmmo,ScrSetPlayerAmmo);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetGravity,ScrSetGravity);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleHealth,ScrSetVehicleHealth);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrAttachTrailerToVehicle,ScrAttachTrailerToVehicle);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrDetachTrailerFromVehicle,ScrDetachTrailerFromVehicle);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrCreateObject,ScrCreateObject);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetObjectPosition,ScrSetObjectPosition);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetObjectRotation,ScrSetObjectRotation);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrDestroyObject,ScrDestroyObject);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerVirtualWorld,ScrSetPlayerVirtualWorld);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleVirtualWorld,ScrSetVehicleVirtualWorld);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrCreateExplosion,ScrCreateExplosion);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrShowPlayerNametagForPlayer,ScrShowPlayerNametagForPlayer);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrMoveObject,ScrMoveObject);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrStopObject,ScrStopObject);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetNumberPlate,ScrSetNumberPlate);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrTogglePlayerSpectating,ScrTogglePlayerSpectating);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_Nop125,Nop125);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrPlayerSpectatePlayer,ScrPlayerSpectatePlayer);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrPlayerSpectateVehicle,ScrPlayerSpectateVehicle);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrMoveVehicleComponent,ScrMoveVehicleComponent);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrForceClassSelection,ScrForceClassSelection);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrAttachObjectToPlayer,ScrAttachObjectToPlayer);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrInitMenu,ScrInitMenu);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrShowMenu,ScrShowMenu);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrHideMenu,ScrHideMenu);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerWantedLevel,ScrSetPlayerWantedLevel);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrShowTextDraw,ScrShowTextDraw);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrHideTextDrawForPlayer,ScrHideTextDrawForPlayer);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneCreate,ScrGangZoneCreate);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneDestroy,ScrGangZoneDestroy);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneFlash,ScrGangZoneFlash);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneStopFlash,ScrGangZoneStopFlash);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrApplyAnimation,ScrApplyAnimation);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrClearAnimations,ScrClearAnimations);
	pRakClient->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerSpecialAction,ScrSetPlayerSpecialAction);
}

//----------------------------------------------------

// 0x419850
void UnRegisterScriptRPCs(RakClientInterface * pRakClient)
{
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetSpawnInfo);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerTeam);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerName);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerSkin);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerPosition);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerPositionFindZ);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerHealth);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrPutPlayerInVehicle);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrRemovePlayerFromVehicle);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerColor);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrDisplayGametext);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerInterior);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraPosition);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraLookAt);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehiclePosition);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleZAngle);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleParamsForPlayer);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetCameraBehindPlayer);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrTogglePlayerControllable);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrPlaySound);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerWorldBounds);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrGivePlayerMoney);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerFacingAngle);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrResetPlayerMoney);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrResetPlayerWeapons);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrGivePlayerWeapon);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_Nop64);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrLinkVehicleToInterior);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrDeathMessage);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerMapIcon);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrRemovePlayerMapIcon);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerAmmo);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetGravity);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleHealth);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrAttachTrailerToVehicle);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrDetachTrailerFromVehicle);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrCreateObject);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetObjectPosition);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetObjectRotation);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrDestroyObject);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerVirtualWorld);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleVirtualWorld);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrCreateExplosion);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrShowPlayerNametagForPlayer);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrMoveObject);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrStopObject);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetNumberPlate);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrTogglePlayerSpectating);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_Nop125);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrPlayerSpectatePlayer);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrPlayerSpectateVehicle);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrMoveVehicleComponent);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrForceClassSelection);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrAttachObjectToPlayer);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrInitMenu);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrShowMenu);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrHideMenu);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerWantedLevel);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrShowTextDraw);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrHideTextDrawForPlayer);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrGangZoneCreate);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrGangZoneDestroy);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrGangZoneFlash);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrGangZoneStopFlash);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrApplyAnimation);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrClearAnimations);
	pRakClient->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerSpecialAction);
}

//----------------------------------------------------
