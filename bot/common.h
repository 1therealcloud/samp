/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		common.h
	desc:
		Structures and defines shared with the server.

*/

#ifndef SAMPBOT_COMMON_H
#define SAMPBOT_COMMON_H

#define PLAYER_STATE_NONE						0
#define PLAYER_STATE_ONFOOT						1
#define PLAYER_STATE_DRIVER						2
#define PLAYER_STATE_PASSENGER					3

#define REJECT_REASON_BAD_VERSION				1
#define REJECT_REASON_BAD_NICKNAME				2

#define RECORDING_TYPE_NONE						0
#define RECORDING_TYPE_DRIVER					1
#define RECORDING_TYPE_ONFOOT					2

#pragma pack(1)
typedef struct _QUATERNION
{
	float w,x,y,z;
} QUATERNION;

#pragma pack(1)
typedef struct _PLAYER_SPAWN_INFO
{
	BYTE byteTeam;
	int iSkin;
	int iCustomModel;
	BYTE byteUnused;
	VECTOR vecPos;
	float fRotation;
	int iSpawnWeapons[3];
	int iSpawnWeaponsAmmo[3];
} PLAYER_SPAWN_INFO;

#pragma pack(1)
typedef struct _ONFOOT_SYNC_DATA
{
	WORD lrAnalog;
	WORD udAnalog;
	WORD wKeys;
	VECTOR vecPos;
	QUATERNION quatRotation;
	BYTE byteHealth;
	BYTE byteArmour;
	BYTE byteCurrentWeapon : 6;
	BYTE byteAim : 2;
	BYTE byteSpecialAction;
	VECTOR vecMoveSpeed;
	VECTOR vecSurfOffsets;
	VEHICLEID SurfVehicleId;
	DWORD dwAnimation;
} ONFOOT_SYNC_DATA;

#pragma pack(1)
typedef struct _INCAR_SYNC_DATA
{
	VEHICLEID VehicleID;
	WORD lrAnalog;
	WORD udAnalog;
	WORD wKeys;
	QUATERNION quatRotation;
	VECTOR vecPos;
	VECTOR vecMoveSpeed;
	float fCarHealth;
	BYTE bytePlayerHealth;
	BYTE bytePlayerArmour;
	BYTE byteCurrentWeapon : 6;
	BYTE byteAim : 2;
	BYTE byteSirenOn;
	BYTE byteLandingGearState;
	VEHICLEID TrailerID;
	union
	{
		DWORD dwModelData;	// hydra thrust angle, bike lean
		float fTrainSpeed;
	};
} INCAR_SYNC_DATA;

#pragma pack(1)
typedef struct _AIM_SYNC_DATA
{
	BYTE byteCamMode;
	VECTOR vecAimf1;
	VECTOR vecAimPos;
	float fAimZ;
	BYTE byteCamExtZoom : 6;	// 0-63 normalized
	BYTE byteWeaponState : 2;	// see eWeaponState
	BYTE byteAspectRatio;
} AIM_SYNC_DATA;

#pragma pack(1)
typedef struct _TRAILER_SYNC_DATA
{
	VEHICLEID TrailerID;
	VECTOR vecPos;
	QUATERNION quatRotation;
	VECTOR vecMoveSpeed;
	VECTOR vecTurnSpeed;
} TRAILER_SYNC_DATA;

#pragma pack(1)
typedef struct _PASSENGER_SYNC_DATA
{
	VEHICLEID VehicleID;
	BYTE byteSeatFlags : 6;
	BYTE byteDriveBy : 1;
	BYTE byteCuffed : 1;
	BYTE byteCurrentWeapon : 6;
	BYTE byteAim : 2;
	BYTE bytePlayerHealth;
	BYTE bytePlayerArmour;
	WORD lrAnalog;
	WORD udAnalog;
	WORD wKeys;
	VECTOR vecPos;
} PASSENGER_SYNC_DATA;

#pragma pack(1)
typedef struct _VEHICLE_SPAWN_INFO
{
	int iVehicleType;
	VECTOR vecPos;
	float fRotation;
	int iColor1;
	int iColor2;
	int iRespawnDelay;
	int iInterior;
} VEHICLE_SPAWN_INFO;

#pragma pack(1)
typedef struct _NEW_VEHICLE
{
	VEHICLEID VehicleID;
	int iVehicleType;
	VECTOR vecPos;
	float fRotation;
	BYTE byteColor1;
	BYTE byteColor2;
	float fHealth;
	BYTE byteInterior;
	DWORD dwDoorDamageStatus;
	DWORD dwPanelDamageStatus;
	BYTE byteLightDamageStatus;
	BYTE byteTireDamageStatus;
	BYTE byteAddSiren;
} NEW_VEHICLE;

#endif
