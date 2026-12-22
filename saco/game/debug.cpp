//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: debug.cpp,v 1.27 2006/05/08 20:33:58 kyeman Exp $
//
//----------------------------------------------------------

#include <windows.h>
#include <stdio.h>

#include "../main.h"
#include "debug.h"
#include "util.h"
#include "keystuff.h"
#include "aimstuff.h"

extern CChatWindow   *pChatWindow;
extern CCmdWindow	 *pCmdWindow;
extern CNetGame		 *pNetGame;
extern CGame		 *pGame;

ID3DXFont	*pDebugFont;

int		iGameDebugType=0;
DWORD	dwDebugEntity1=0;
DWORD	dwDebugEntity2=0;

int debug_draw_top=0;

// screen buffer for debug text
#define NUM_SCREEN_LINES 35
PCHAR screen_buf[NUM_SCREEN_LINES];

extern CAMERA_AIM * pcaInternalAim;
extern BYTE	* pbyteCameraMode;

extern INCAR_SYNC_DATA DebugSync;
extern BOOL bDebugUpdate;

extern char *aScanListMemory;

extern float fFarClip;

//----------------------------------------------------------

void GameDebugDrawNextLine(PCHAR szText, DWORD dwColor)
{	
	RECT rect;
	rect.top		= debug_draw_top;
	rect.left		= 30;
	rect.bottom		= debug_draw_top+16;
	rect.right		= 600;

	pDebugFont->DrawText(NULL,szText,-1,&rect,DT_LEFT,D3DCOLOR_ARGB(175,0,0,0));
	rect.top -= 1; rect.left -= 1;
	pDebugFont->DrawText(NULL,szText,-1,&rect,DT_LEFT,dwColor);

	debug_draw_top+=16;
}

//----------------------------------------------------------

void GameDebugDrawActorInfo()
{

	CHAR line_buffer[512];
	PED_TYPE *actor=0;
	CHAR s[256];

	// init position for drawing
	debug_draw_top = 50;

	if(dwDebugEntity1 != 0) {
		actor = GamePool_Ped_GetAt((dwDebugEntity1 << 8) + 1);
	}
	else {
		actor = GamePool_FindPlayerPed();
	}

	if(actor)
	{		

		sprintf(line_buffer,"PlayerPed %u",dwDebugEntity1);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(255,90,90,255));

		sprintf(line_buffer,"vtbl: 0x%X",actor->entity.vtable);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"right: %f %f %f = %f",
			actor->entity.mat->right.X,actor->entity.mat->right.Y,actor->entity.mat->right.Z,
			(actor->entity.mat->right.X * actor->entity.mat->right.X) +
			(actor->entity.mat->right.Y * actor->entity.mat->right.Y) + 
			(actor->entity.mat->right.Z * actor->entity.mat->right.Z));
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"up: %f %f %f = %f",
			actor->entity.mat->up.X,actor->entity.mat->up.Y,actor->entity.mat->up.Z,
			(actor->entity.mat->up.X * actor->entity.mat->up.X) +
			(actor->entity.mat->up.Y * actor->entity.mat->up.Y) + 
			(actor->entity.mat->up.Z * actor->entity.mat->up.Z));
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"at: %f %f %f",
			actor->entity.mat->at.X,actor->entity.mat->at.Y,actor->entity.mat->at.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"pos: %f %f %f",
			actor->entity.mat->pos.X,actor->entity.mat->pos.Y,actor->entity.mat->pos.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
			
		sprintf(line_buffer,"Move: %f %f %f",
			actor->entity.vecMoveSpeed.X,actor->entity.vecMoveSpeed.Y,actor->entity.vecMoveSpeed.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Turn: %f %f %f",
			actor->entity.vecTurnSpeed.X,actor->entity.vecTurnSpeed.Y,actor->entity.vecTurnSpeed.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Control Flags: 0x%X",actor->entity.nControlFlags);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Model Index: %u",actor->entity.nModelIndex);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"RW: 0x%X",actor->entity.pdwRenderWare);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		_itoa(actor->dwStateFlags,s,2);
		sprintf(line_buffer,"StateFlags: %s",s);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		_itoa(actor->entity.byteImmunities,s,2);
		sprintf(line_buffer,"Immunities: %s",s);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Vehicle: 0x%X Intelligence: 0x%X",actor->pVehicle,actor->Tasks);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Rot: %f",actor->fRotation1);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Health: %f",actor->fHealth);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Action: %u",actor->dwAction);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		DWORD dwPlayerInfo = actor->dwPlayerInfoOffset;
		float fAimZ;

		_asm mov eax, dwPlayerInfo
		_asm mov ebx, [eax+84]
		_asm mov fAimZ, ebx

		if(actor->Tasks->pdwFighting) {
			sprintf(line_buffer,"FightVtbl: 0x%X PlayerInfoAim: %f",
				*actor->Tasks->pdwFighting,fAimZ);
			GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		}

		WEAPON_SLOT_TYPE * Weapon = &actor->WeaponSlots[actor->byteCurWeaponSlot];
		sprintf(line_buffer,"Weap: %u Sta: %u Clip: %u Ammo: %u",
			Weapon->dwType, Weapon->dwState, Weapon->dwAmmoInClip, Weapon->dwAmmo );
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Target: %u Jetpack: %u",actor->pTarget,pGame->FindPlayerPed()->IsInJetpackMode());
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Cam1: %f %f %f = %f",
			pcaInternalAim->f1x,pcaInternalAim->f1y,pcaInternalAim->f1z,
			(pcaInternalAim->f1x * pcaInternalAim->f1x) +
			(pcaInternalAim->f1y * pcaInternalAim->f1y) + 
			(pcaInternalAim->f1z * pcaInternalAim->f1z)
			);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
	
		sprintf(line_buffer,"Cam2: %f %f %f = %f",
			pcaInternalAim->f2x,pcaInternalAim->f2y,pcaInternalAim->f2z,
			(pcaInternalAim->f2x * pcaInternalAim->f2x) +
			(pcaInternalAim->f2y * pcaInternalAim->f2y) + 
			(pcaInternalAim->f2z * pcaInternalAim->f2z)
			);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Campos: %f %f %f PosFromPlayer: %f %f %f",
			pcaInternalAim->pos1x,
			pcaInternalAim->pos1y,
			pcaInternalAim->pos1z,
			(pcaInternalAim->pos1x - actor->entity.mat->pos.X),
			(pcaInternalAim->pos1y - actor->entity.mat->pos.Y),
			(pcaInternalAim->pos1z - actor->entity.mat->pos.Z));			

		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"CamMode: %u FarClip: %f",*pbyteCameraMode,fFarClip);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"dwWeaponUsed: %u pdwDamageEnt: 0x%X",actor->dwWeaponUsed,actor->pdwDamageEntity);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		DWORD dwRet;
		ScriptCommand(&get_active_interior,&dwRet);
		sprintf(line_buffer,"Current Player Interior: %u",dwRet);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		WORD lr,ud;
		pGame->FindPlayerPed()->GetKeys(&lr,&ud);
		sprintf(line_buffer,"Analog1LR: %d Analog1UD: %d",lr,ud);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
	}
}

//----------------------------------------------------------

void GameDebugDrawVehicleInfo()
{
	CHAR line_buffer[512];
	VEHICLE_TYPE *vehicle=0;
	
	// init position for drawing
	debug_draw_top = 50;

	if(iGameDebugType != 3)
	{
		CVehicle *pVehicle = pNetGame->GetVehiclePool()->GetAt((BYTE)dwDebugEntity1);
		if(pVehicle) {
			vehicle = pVehicle->m_pVehicle;
		}
	}
	else
	{
		// get player's vehicle
		vehicle = (VEHICLE_TYPE *)GamePool_FindPlayerPed()->pVehicle;
	} 

	if(vehicle)
	{
		sprintf(line_buffer,"Vehicle %u",dwDebugEntity1);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(255,255,90,90));
		
		sprintf(line_buffer,"addr: 0x%X",vehicle);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"vtbl: 0x%X",vehicle->entity.vtable);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Roll: %f %f %f",
			vehicle->entity.mat->right.X,vehicle->entity.mat->right.Y,vehicle->entity.mat->right.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Direction: %f %f %f",
			vehicle->entity.mat->up.X,vehicle->entity.mat->up.Y,vehicle->entity.mat->up.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Scale: %f %f %f",
			vehicle->entity.mat->at.X,vehicle->entity.mat->at.Y,vehicle->entity.mat->at.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Position: %f %f %f",
			vehicle->entity.mat->pos.X,vehicle->entity.mat->pos.Y,vehicle->entity.mat->pos.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Move: %f %f %f",
			vehicle->entity.vecMoveSpeed.X,vehicle->entity.vecMoveSpeed.Y,vehicle->entity.vecMoveSpeed.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Turn: %f %f %f",
			vehicle->entity.vecTurnSpeed.X,vehicle->entity.vecTurnSpeed.Y,vehicle->entity.vecTurnSpeed.Z);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Control Flags: 0x%X",vehicle->entity.nControlFlags);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Model Index: %u",vehicle->entity.nModelIndex);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Renderware: 0x%X",vehicle->entity.pdwRenderWare);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"dwUnkModelRel: 0x%X",vehicle->entity.dwUnkModelRel);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		char s[256];

		_itoa(vehicle->entity.byteImmunities,s,2);
		sprintf(line_buffer,"Immunities: %s",s);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Driver: 0x%X",vehicle->pDriver);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Health: %f",vehicle->fHealth);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
			
		sprintf(line_buffer,"mat: 0x%X",vehicle->entity.mat);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"RadioPed: 0x%X 0x%X",*(PDWORD)0xB6B98C,*(PDWORD)0xB6B99C);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Flags: 0x%X",vehicle->byteFlags);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Steer1: %f",vehicle->fSteerAngle1);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Steer2: %f",vehicle->fSteerAngle2);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
				
		sprintf(line_buffer,"Accel: %f",vehicle->fAcceleratorPedal);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Brake: %f",vehicle->fBrakePedal);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Hydra: %u",vehicle->dwHydraThrusters);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		sprintf(line_buffer,"Color1: %u",vehicle->byteColor1);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
		
		sprintf(line_buffer,"Color2: %u",vehicle->byteColor2);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		BYTE byte164;
		BYTE byte165;
		BYTE byte166;
		BYTE byte167;

		_asm mov eax, vehicle
		_asm lea edx, [eax+312]

		_asm mov al, [edx+164]
		_asm mov byte164, al
		_asm mov al, [edx+165]
		_asm mov byte165, al
		_asm mov al, [edx+166]
		_asm mov byte166, al
		_asm mov al, [edx+167]
		_asm mov byte167, al

		sprintf(line_buffer,"164:%u 165:%u 166:%u 167:%u",byte164,byte165,byte166,byte167);
		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));
	}	
}

//----------------------------------------------------------

void GameDebugInitTextScreen()
{
	int x=0;
	while(x != NUM_SCREEN_LINES)
	{
		screen_buf[x] = (PCHAR)malloc(256);
		memset(screen_buf[x],0,256);
		x++;
	}
}

//----------------------------------------------------------

void GameDebugAddMessage(char *szFormat, ...)
{
	char tmp_buf[512];
	int x=0;

	// free the last message
	free(screen_buf[0]);
	// shift the rest down
	while(x!=(NUM_SCREEN_LINES - 1)) {
		screen_buf[x] = screen_buf[x + 1];
		x++;
	}

	va_list args;
	va_start(args, szFormat);
	vsprintf(tmp_buf, szFormat, args);
	va_end(args);

	// move in the new line
	screen_buf[NUM_SCREEN_LINES - 1] = (PCHAR)malloc(256);
	strcpy(screen_buf[NUM_SCREEN_LINES - 1],tmp_buf);	
}

//----------------------------------------------------------

void GameDrawDebugTextInfo()
{
	int x=0;

	while(x!=NUM_SCREEN_LINES)
	{
		GameDebugDrawNextLine(screen_buf[x],D3DCOLOR_ARGB(255,255,255,255));
		x++;
	}
}

//----------------------------------------------------------

void GameDrawMemoryInfo()
{

	CHAR line_buffer[512];
	BYTE memory_data[512];
	int x=0,y=0;
	
	// init position for drawing
	debug_draw_top = 20;

	sprintf(line_buffer,"Displaying 512 Bytes From Address 0x%X + %u",dwDebugEntity1,dwDebugEntity2);
	GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(255,255,10,10));

	if(IsBadReadPtr((PVOID)(dwDebugEntity1+dwDebugEntity2),512)) return;
	memcpy(memory_data,(PVOID)(dwDebugEntity1+dwDebugEntity2),512);

	while(x!=32)
	{
		sprintf(line_buffer,"%.3u: %.2X %.2X %.2X %.2X %.2X %.2X %.2X %.2X %.2X %.2X %.2X %.2X %.2X %.2X %.2X %.2X",
			((x*16)+dwDebugEntity2),
			memory_data[y],
			memory_data[y+1],
			memory_data[y+2],
			memory_data[y+3],
			memory_data[y+4],
			memory_data[y+5],
			memory_data[y+6],
			memory_data[y+7],
			memory_data[y+8],
			memory_data[y+9],
			memory_data[y+10],
			memory_data[y+11],
			memory_data[y+12],
			memory_data[y+13],
			memory_data[y+14],
			memory_data[y+15]	
			);

		y+=16;

		GameDebugDrawNextLine(line_buffer,D3DCOLOR_ARGB(150,255,255,255));

		x++;
	}
}

//--------------------------------------------------------------

int sync_inited=0;
CVehicle * pv[2];
CPlayerPed * pActor;
CPlayerPed * pPlayer;
WORD w1,w2,w3;
BOOL bOffFrame=FALSE;

void GameDoVehicleSyncTest()
{
	/*
	if(!sync_inited) {

		pv[0] = pNetGame->GetVehiclePool()->GetAt(1);
		pv[1] = pNetGame->GetVehiclePool()->GetAt(2);
		pActor = pGame->NewPlayer(3,190,1655.105f,-1044.467f,23.61058f,0.0f);

		pActor->PutDirectlyInVehicle(pv[1]->m_dwGTAId);
		pGame->FindPlayerPed()->PutDirectlyInVehicle(pv[0]->m_dwGTAId);

		//ScriptCommand(&create_actor,24,0,1655.105f,-1044.467f,23.61058f,&iActor);
		//ScriptCommand(&put_actor_in_car,iActor,pv[1]->m_dwGTAId);
		sync_inited++;
		return;
	}

	if(bDebugUpdate) {

		MATRIX4X4 matV;

		pv[1]->GetMatrix(&matV);

		matV.right.X = DebugSync.vecRoll.X;
		matV.right.Y = DebugSync.vecRoll.Y;
		matV.right.Z = DebugSync.vecRoll.Z;
		matV.up.X = DebugSync.vecDirection.X;
		matV.up.Y = DebugSync.vecDirection.Y;
		matV.up.Z = DebugSync.vecDirection.Z;
		matV.pos.X = DebugSync.vecPos.X;
		matV.pos.Y = DebugSync.vecPos.Y;
		matV.pos.Z = DebugSync.vecPos.Z;

		matV.pos.X -= 5.0f;
		matV.pos.Y -= 5.0f;

		pv[1]->m_pVehicle->byteFlags = pv[0]->m_pVehicle->byteFlags;

		pv[1]->SetMatrixAndSpeedForUpdate(matV,DebugSync.vecMoveSpeed);
		pActor->SetKeys(DebugSync.wKeys,DebugSync.lrAnalog,DebugSync.udAnalog);

		bDebugUpdate = FALSE;
	}

	/*
	pv[1]->m_pVehicle->steer_angle1=pv[0]->m_pVehicle->steer_angle1;
	pv[1]->m_pVehicle->accelerator_pedal=pv[0]->m_pVehicle->accelerator_pedal;
	pv[1]->m_pVehicle->brake_pedal=pv[0]->m_pVehicle->brake_pedal;
	pv[1]->m_pVehicle->flags=pv[0]->m_pVehicle->flags;*/

}

//----------------------------------------------------------
// Switches on the debug screen for debugging raw vehicles/actors

void GameDebugEntity(DWORD dwEnt1, DWORD dwEnt2, int type)
{
	pDebugFont=pChatWindow->m_pD3DFont;
	iGameDebugType=type;
	dwDebugEntity1=dwEnt1;
	dwDebugEntity2=dwEnt2;
}

//----------------------------------------------------------
// Switches off any driver debug screen or sync sequence

void GameDebugScreensOff()
{
	iGameDebugType=0;
}

//----------------------------------------------------------

BOOL bSelVehicleInit=FALSE;
CVehicle *pVehicle=NULL;
int iSelection = 400;
GTA_CONTROLSET *pControls;
CCamera *pCam;

void GameBuildRecreateVehicle()
{
	if(pVehicle) delete pVehicle;

	pVehicle = pGame->NewVehicle(iSelection,5.0f,5.0f,500.0f,0.0f);
	pVehicle->Add();
}

void GameBuildSelectVehicle()
{
	if(!bSelVehicleInit) {
		pControls = GameGetInternalKeys();
		pCam = pGame->GetCamera();
		pCam->SetPosition(-4.0f,-4.0f,502.0f,0.0f,0.0f,0.0f);
		pCam->LookAtPoint(5.0f,5.0f,500.0f,1);
		pGame->FindPlayerPed()->TogglePlayerControllable(0);
		pGame->DisplayGameText("Vehicle Select",4000,6);
		GameBuildRecreateVehicle();
		bSelVehicleInit = TRUE;
	}

	pGame->DisplayHud(FALSE);

	if(pVehicle && pVehicle->m_pEntity) {
		VECTOR vecTurn = { 0.0f, 0.0f, 0.03f };
		VECTOR vecMove = { 0.0f, 0.0f, 0.0f };
		pVehicle->SetTurnSpeedVector(vecTurn);
		pVehicle->SetMoveSpeedVector(vecMove);

		MATRIX4X4 mat;
		pVehicle->GetMatrix(&mat);
		mat.pos.X = 5.0f;
		mat.pos.Y = 5.0f;
		mat.pos.Z = 500.0f;
		pVehicle->SetMatrix(mat);
	}

	if(pControls->wKeys1[14] && !pControls->wKeys2[14]) {
		iSelection--;
		if(iSelection==538) iSelection-=2; // trains
		if(iSelection==399) iSelection=611;
		GameBuildRecreateVehicle();
		return;
	}
	
	if(pControls->wKeys1[16] && !pControls->wKeys2[16]) {
		iSelection++;
		if(iSelection==537) iSelection+=2;  // trains
		if(iSelection==612) iSelection=400;
		GameBuildRecreateVehicle();
		return;
	}
		
	if(pControls->wKeys1[15] && !pControls->wKeys2[15]) {

		delete pVehicle;
		pVehicle = NULL;

		pCam->SetBehindPlayer();
		GameDebugEntity(0,0,0);

		// place this vehicle near the player.
		CPlayerPed *pPlayer = pGame->FindPlayerPed();

		if(pPlayer) 
		{
			MATRIX4X4 matPlayer;
			pPlayer->GetMatrix(&matPlayer);

			pGame->NewVehicle(iSelection,
				(matPlayer.pos.X - 5.0f), (matPlayer.pos.Y - 5.0f),
				matPlayer.pos.Z+1.0f,0.0f)->Add();
		}

		pCam->Restore();
		pCam->SetBehindPlayer();	
		pGame->FindPlayerPed()->TogglePlayerControllable(1);
		pGame->DisplayHud(TRUE);
		bSelVehicleInit=FALSE;

		return;
	}
}

//----------------------------------------------------------

void GameDebugDrawDebugScreens()
{
	if(!iGameDebugType) return;

	if(iGameDebugType==1)
	{
		GameDebugDrawActorInfo();
		return;
	}
	
	if(iGameDebugType==2 || iGameDebugType==3)
	{
		GameDebugDrawVehicleInfo();
		return;
	}

	if(iGameDebugType==5)
	{
		GameDrawMemoryInfo();
		return;
	}

	if(iGameDebugType==6)
	{
		GameDrawDebugTextInfo();
		return;
	}

	if(iGameDebugType==7)
	{
		GameDoVehicleSyncTest();
		return;
	}

	if(iGameDebugType==10)
	{
		GameBuildSelectVehicle();
		return;
	}
}

//----------------------------------------------------------