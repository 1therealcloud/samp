//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: playerped.h,v 1.28 2006/05/07 15:38:35 kyeman Exp $
//
//----------------------------------------------------------

#pragma once

#include "game.h"
#include "aimstuff.h"
#include "entity.h"

#define FALL_SKYDIVE		1
#define FALL_SKYDIVE_ACCEL	2
#define PARA_DECEL			3
#define PARA_FLOAT			4

//-----------------------------------------------------------

class CPlayerPed : public CEntity
{
public:


	void SetInitialState();

	void  SetKeys(WORD wKeys, WORD lrAnalog, WORD udAnalog);
	WORD  GetKeys(WORD * lrAnalog, WORD * udAnalog);
	
	CAMERA_AIM * GetCurrentAim();
	void SetCurrentAim(CAMERA_AIM *pAim);

	BYTE GetCameraMode() {
		return GameGetLocalPlayerCameraMode();
	};

	void SetCameraMode(BYTE byteCamMode) {
		GameSetPlayerCameraMode(byteCamMode,m_bytePlayerNumber);
	};



	void  Destroy();
	void  SetVisible(BOOL bVisible);
	BYTE  GetCurrentWeapon();
	int   GetCurrentVehicleID();
	float GetHealth();
	void  SetHealth(float fHealth);
	float GetArmour();
	void  SetArmour(float fArmour);
	DWORD GetStateFlags();
	void  SetStateFlags(DWORD dwStateFlags);
	BOOL  IsDead();
	BOOL  IsInVehicle();
	BYTE  GetActionTrigger();
	void  SetActionTrigger(BYTE byteTrigger);

	float GetTargetRotation();
	void  SetTargetRotation(float fRotation);

	void GiveWeapon(int iWeaponID, int iAmmo);
	void ClearAllWeapons();
	void SetArmedWeapon(int iWeaponType);
	WEAPON_SLOT_TYPE * GetCurrentWeaponSlot();
	BOOL HasAmmoForCurrentWeapon();

	void SetImmunities(BOOL bBullet, BOOL bFire, BOOL bExplosion, BOOL bDamage, BOOL bUnknown);
	
	void PutDirectlyInVehicle(int iVehicleID, int iSeat);
	void EnterVehicle(int iVehicleID, BOOL bPassenger);
	void ExitCurrentVehicle();
	void RemoveFromVehicleAndPutAt(float fX, float fY, float fZ);

	BOOL IsAPassenger();

	VEHICLE_TYPE * GetGtaVehicle();
	PED_TYPE * GetGtaActor() { return m_pPed; };


	int GetVehicleSeatID();
	void TogglePlayerControllable(int iControllable);
	BYTE FindDeathReasonAndResponsiblePlayer(BYTE * nPlayer);
	void RestartIfWastedAt(VECTOR *vecRestart, float fRotation);

	void StartJetpack();
	void StopJetpack();
	BOOL IsInJetpackMode();

	BOOL StartPassengerDriveByMode();


	void SetModelIndex(UINT uiModel);
	void SetDead();
	void ApplyAnimation(char *szAnimName, char *szAnimFile, float fT,
						int opt1, int opt2, int opt3, int opt4, int iUnk);
	void SetCollisionChecking(int iCheck);
	void SetAnimationSet(PCHAR szAnim);
	void SetMoney(int iAmount);
	BOOL IsPerformingAnimation(char *szAnimName);

	void SetInterior(BYTE byteID);
	BOOL IsOnGround();
	void ResetDamageEntity();

	// Constructor/Destructor.	
	CPlayerPed();
	CPlayerPed(int iPlayerNumber, int iSkin, float fPosX, float fPosY, float fPosZ, float fRotation = 0.0f, BYTE byteCreateMarker = 1);
	~CPlayerPed();


	void		ProcessParachutes();
	void		ProcessParachuteSkydiving();
	void		ProcessParachuting();

	
	
	


	





	float		GetAimZ();
	void		SetAimZ(float fAimZ);

	PED_TYPE    *m_pPed;
	BYTE		m_bytePlayerNumber;
	DWORD		m_dwMarkerID;

	int			m_iParachuteState;
	DWORD		m_dwParachuteObject;
	int			m_iParachuteAnim;
};

//-----------------------------------------------------------
