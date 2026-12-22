//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: cmdprocs.cpp,v 1.51 2006/05/07 15:38:35 kyeman Exp $
//
//----------------------------------------------------------

#include "main.h"
#include "game/util.h"

extern CGame		 *pGame;
extern CChatWindow   *pChatWindow;
extern CCmdWindow	 *pCmdWindow;
extern CNetGame		 *pNetGame;
extern GAME_SETTINGS tSettings;

//----------------------------------------------------

void cmdDefaultCmdProc(PCHAR szCmd)
{
	if(pNetGame) {
		CLocalPlayer *pLocalPlayer;
		pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();
		pLocalPlayer->Say(szCmd);
	}
}

//----------------------------------------------------

void cmdMsg(PCHAR szCmd)
{
	if (!strlen(szCmd)) return;
	
	char * szDestination;
	char * szMsg;

	szDestination = strtok(szCmd, " ");
	if (!IsNumeric(szDestination)) {
		pChatWindow->AddInfoMessage("Enter a valid player ID!");
		return;
	}

	szMsg = strtok(NULL, "");
	if (!strlen(szMsg)) return;

	if(pNetGame) {
		CLocalPlayer *pLocalPlayer;
		pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();
		pLocalPlayer->Msg((BYTE)atoi(szDestination), szMsg);
	}
}

//----------------------------------------------------

void cmdTeamMsg(PCHAR szCmd)
{
	if (!strlen(szCmd)) return;
	if(pNetGame) {
		CLocalPlayer *pLocalPlayer;
		pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();
		pLocalPlayer->TeamMsg(szCmd);
	}
}

//----------------------------------------------------

void cmdQuit(PCHAR szCmd)
{
	QuitGame();
}

//----------------------------------------------------

void cmdKill(PCHAR szCmd)
{
	pGame->FindPlayerPed()->ResetDamageEntity();
	pGame->FindPlayerPed()->SetDead();
}

//----------------------------------------------------

void cmdRcon(PCHAR szCmd)
{
	if (!szCmd) return;

	RakNet::BitStream bsCommand;
	bsCommand.Write((BYTE)ID_RCON_COMMAND);
	DWORD dwCmdLen = (DWORD)strlen(szCmd);
	bsCommand.Write(dwCmdLen);
	bsCommand.Write(szCmd, dwCmdLen);
	pNetGame->GetRakClient()->Send(&bsCommand, HIGH_PRIORITY, RELIABLE, 0);
}

//----------------------------------------------------

void cmdSavePos(PCHAR szCmd)
{
	CPlayerPed *pPlayer = pGame->FindPlayerPed();
	FILE *fileOut;
	DWORD dwVehicleID;
	float fZAngle;

	fileOut = fopen("savedpositions.txt","a");
	if(!fileOut) {
		pChatWindow->AddDebugMessage("I can't open the savepositions.txt file for append.");
		return;
	}

	// incar savepos

	if(pPlayer->IsInVehicle()) {

		VEHICLE_TYPE *pVehicle = pPlayer->GetGtaVehicle();
	
		dwVehicleID = GamePool_Vehicle_GetIndex(pVehicle);
		ScriptCommand(&get_car_z_angle,dwVehicleID,&fZAngle);

		fprintf(fileOut,"AddStaticVehicle(%u,%.4f,%.4f,%.4f,%.4f,%u,%u); // %s\n",
			pVehicle->entity.nModelIndex,pVehicle->entity.mat->pos.X,pVehicle->entity.mat->pos.Y,pVehicle->entity.mat->pos.Z,
			fZAngle,pVehicle->byteColor1,pVehicle->byteColor2,szCmd);

		fclose(fileOut);

		return;
	}

	// onfoot savepos

	PED_TYPE *pActor = pPlayer->GetGtaActor();
	ScriptCommand(&get_actor_z_angle,pPlayer->m_dwGTAId,&fZAngle);

	fprintf(fileOut,"AddPlayerClass(%u,%.4f,%.4f,%.4f,%.4f,0,0,0,0,0,0); // %s\n",pPlayer->GetModelIndex(),
		pActor->entity.mat->pos.X,pActor->entity.mat->pos.Y,pActor->entity.mat->pos.Z,fZAngle,szCmd);

	fclose(fileOut);
}

//----------------------------------------------------

void cmdPlayerSkin(PCHAR szCmd)
{
	if(!tSettings.bDebug) return;

	if(!strlen(szCmd)){	
		pChatWindow->AddDebugMessage("Usage: player_skin (skin number).");
		return;
	}
	int iPlayerSkin = atoi(szCmd);

	if(pGame->IsGameLoaded())
	{
		CPlayerPed *pPlayer = pGame->FindPlayerPed();

		if(pPlayer)
		{
			// Ok, now we can set the model.
			pPlayer->SetModelIndex(iPlayerSkin);
		}
		else
		{
			return;
		}		
	}
	else //! game loaded
	{
		return;
	}
}

//----------------------------------------------------

void cmdCreateVehicle(PCHAR szCmd)
{
	if(!tSettings.bDebug) return;

	if(!strlen(szCmd)){
		pChatWindow->AddDebugMessage("Usage: /v (vehicle id).");
		return;
	}	
	int iVehicleType = atoi(szCmd);

	if(pGame->IsGameLoaded())
	{
		pGame->RequestModel(iVehicleType);
		pGame->LoadRequestedModels();

		// place this actor near the player.
		CPlayerPed *pPlayer = pGame->FindPlayerPed();

		if(pPlayer) 
		{
			MATRIX4X4 matPlayer;
			pPlayer->GetMatrix(&matPlayer);
			CVehicle *pTestVehicle = pGame->NewVehicle(iVehicleType,
				(matPlayer.pos.X - 5.0f), (matPlayer.pos.Y - 5.0f),
				(matPlayer.pos.Z + 1.0f), 0.0f);

			pTestVehicle->Add();
		}
		else
		{
			pChatWindow->AddDebugMessage("I couldn't find the player actor.");
		}
	}
	else //! game loaded
	{
		pChatWindow->AddDebugMessage("game not loaded.");
	}
}

//----------------------------------------------------

void cmdSelectVehicle(PCHAR szCmd)
{
	if(!tSettings.bDebug) return;

	GameDebugEntity(0,0,10);
}

//----------------------------------------------------

void cmdInterior(PCHAR szCmd)
{
	int iInterior;

	ScriptCommand(&get_active_interior,&iInterior);
	pChatWindow->AddDebugMessage("Current Interior: %u",iInterior);
}

//----------------------------------------------------

void SetupCommands()
{
	pCmdWindow->AddDefaultCmdProc(cmdDefaultCmdProc);

	pCmdWindow->AddCmdProc("quit",cmdQuit);
	pCmdWindow->AddCmdProc("q",cmdQuit);
	pCmdWindow->AddCmdProc("kill",cmdKill);
	pCmdWindow->AddCmdProc("save",cmdSavePos);
	pCmdWindow->AddCmdProc("rcon",cmdRcon);
	pCmdWindow->AddCmdProc("vsel",cmdSelectVehicle);
	pCmdWindow->AddCmdProc("v",cmdCreateVehicle);
	pCmdWindow->AddCmdProc("vehicle",cmdCreateVehicle);
	pCmdWindow->AddCmdProc("player_skin",cmdPlayerSkin);
	pCmdWindow->AddCmdProc("msg",cmdMsg);
	pCmdWindow->AddCmdProc("pm",cmdMsg);
	pCmdWindow->AddCmdProc("tmsg",cmdTeamMsg);
	pCmdWindow->AddCmdProc("tpm",cmdTeamMsg);
	pCmdWindow->AddCmdProc("interior",cmdInterior);
}

//----------------------------------------------------
// EOF
