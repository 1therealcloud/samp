//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: game.h,v 1.26 2006/05/07 15:38:35 kyeman Exp $
//
//----------------------------------------------------------

#pragma once

#include "address.h"
#include "common.h"
#include "debug.h"
#include "vehicle.h"
#include "playerped.h"
#include "camera.h"
#include "scripting.h"

#define NO_TEAM 255

typedef int (_cdecl *CWorld_ProcessLineOfSight_t)(
	VECTOR *vecShotOrigin,
	VECTOR *vecShotVector,
	VECTOR *colPoint,
	DWORD *pHitEntity,
	BOOL bCheckBuildings,
	BOOL bCheckVehicles,
	BOOL bCheckPeds,
	BOOL bCheckObjects,
	BOOL bCheckDummies,
	BOOL bSeeThroughStuff,
	BOOL bIgnoreSomeObjectsForCamera,
	void* pUnknownPtr
);

//-----------------------------------------------------------

class CGame
{
private:

	CCamera			*m_pGameCamera;
	CPlayerPed		*m_pGamePlayer;

	VECTOR			m_vecCheckpointPos;
	VECTOR			m_vecCheckpointExtent;
	BOOL			m_bCheckpointsEnabled;
	DWORD			m_dwCheckpointMarker;

public:	

	CPlayerPed *NewPlayer(int iPlayerID, int iSkin,float fPosX,float fPosY,float fPosZ,float fRotation,BYTE byteCreateMarker = 1);
	CVehicle *NewVehicle(int iType,float fPosX,float fPosY,float fPosZ,float fRotation);
	float	FindGroundZForCoord(float x, float y, float z);
	void	ToggleKeyInputsDisabled(BOOL bDisable);
	void	StartGame();
	void	InitGame();
	BOOL	IsMenuActive();
	BOOL	IsGameLoaded();
	void	RequestModel(int iModelID);
	void	LoadRequestedModels();
	BOOL	IsModelLoaded(int iModelID);
	void    RemoveModel(int iModelID);
	void	SetWorldTime(int iHour, int iMinute);
	void	DisplayHud(BOOL bDisp);
	void	SetFrameLimiterOn(BOOL bLimiter);
	void	SetMaxStats();
	void	DisableTrainTraffic();
	void	RefreshStreamingAt(float x, float y);
	void    RequestAnimation(char *szAnimFile);
	int		IsAnimationLoaded(char *szAnimFile);
	void	ReleaseAnimation(char *szAnimFile);
	void	ToggleRadar(int iToggle);
	void	DisplayGameText(char *szStr,int iTime,int iSize);
	void	PlaySound(int iSound, float fX, float fY, float fZ);
	
	void   UpdateCheckpoints();
	void   ToggleCheckpoints(BOOL bEnabled){ m_bCheckpointsEnabled = bEnabled; };
	void   SetCheckpointInformation(VECTOR *pos, VECTOR *extent);
	
	
	DWORD	CreateRadarMarkerIcon(int iMarkerType, float fX, float fY, float fZ);
	void	DisableMarker(DWORD dwMarkerID);

	void   AddToLocalMoney(int iAmount);
	void   ResetLocalMoney();
	int	   GetLocalMoney();

	BYTE   GetActiveInterior();
		
	DWORD	GetD3DDevice();

	void	SetD3DDevice(DWORD pD3DDevice) { *(DWORD *)ADDR_ID3D9DEVICE = pD3DDevice; };
	DWORD	GetD3D() { return *(DWORD *)ADDR_ID3D9DEVICE; };
	void	SetD3D(DWORD pD3D) {	*(DWORD *)ADDR_ID3D9 = pD3D; };
	HWND	GetMainWindowHwnd() { return *(HWND *)ADDR_HWND; };

	void	ProcessInputDisabling();

	//-----------------------------------------------------------

	CCamera     *GetCamera() {	return m_pGameCamera; };

	void ClearScanCodes() {
		_asm mov eax, 0x563470
		_asm call eax
	};
		
	CPlayerPed  *FindPlayerPed() {
		if(m_pGamePlayer==NULL)	m_pGamePlayer = new CPlayerPed();
		return m_pGamePlayer;
	};

	const PCHAR GetWeaponName(int iWeaponID);

	DWORD CreatePickup(int iModel, int iType, float fX, float fY, float fZ);

	int GetScreenWidth() { return *(int*)0xC17044; };
	int GetScreenHeight() { return *(int*)0xC17048; };
	float GetHudVertScale() { return *(float *)0x859524; };
	float GetHudHorizScale() { return *(float *)0x859520; };



	CGame();
	~CGame() {};
};

//-----------------------------------------------------------
