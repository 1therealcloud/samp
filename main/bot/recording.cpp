/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		recording.cpp
	desc:
		Converter for the recordings of the older versions.

*/

#include "main.h"

#pragma pack(1)
typedef struct _OLD_INCAR_SYNC_DATA
{
	VEHICLEID VehicleID;
	WORD lrAnalog;
	WORD udAnalog;
	WORD wKeys;
	VECTOR vecRoll;
	VECTOR vecDirection;
	VECTOR vecPos;
	VECTOR vecMoveSpeed;
	float fCarHealth;
	BYTE bytePlayerHealth;
	BYTE bytePlayerArmour;
	BYTE byteCurrentWeapon;
	BYTE byteSirenOn;
	BYTE byteLandingGearState;
	VEHICLEID TrailerID;
	DWORD dwModelData;
} OLD_INCAR_SYNC_DATA;

#pragma pack(1)
typedef struct _OLD_ONFOOT_SYNC_DATA
{
	BYTE byteData[52];
} OLD_ONFOOT_SYNC_DATA;

static DWORD *pdwRecordTimes = NULL;
static OLD_ONFOOT_SYNC_DATA *pOnFootRecords = NULL;
static OLD_INCAR_SYNC_DATA *pInCarRecords = NULL;
static DWORD dwRecordCount = 0;

//----------------------------------------------------

// 0x41d730
BOOL LoadOldInCarRecords(FILE *f, DWORD dwSize)
{
	int i = 0;
	DWORD dwCount = 0;

	dwCount = dwSize / (sizeof(DWORD) + sizeof(OLD_INCAR_SYNC_DATA));
	if(dwCount * (sizeof(DWORD) + sizeof(OLD_INCAR_SYNC_DATA)) != dwSize) return FALSE;

	dwRecordCount = dwCount;

	if(pInCarRecords) free(pInCarRecords);
	if(pdwRecordTimes) free(pdwRecordTimes);

	pInCarRecords = (OLD_INCAR_SYNC_DATA *)calloc(1,dwRecordCount * sizeof(OLD_INCAR_SYNC_DATA));
	pdwRecordTimes = (DWORD *)calloc(1,dwRecordCount * sizeof(DWORD));

	while(!feof(f)) {
		fread(&pdwRecordTimes[i],1,sizeof(DWORD),f);
		fread(&pInCarRecords[i],1,sizeof(OLD_INCAR_SYNC_DATA),f);
		i++;
	}

	return TRUE;
}

//----------------------------------------------------

// 0x41d810
BOOL LoadOldOnFootRecords(FILE *f, DWORD dwSize)
{
	int i = 0;
	DWORD dwCount = 0;

	dwCount = dwSize / (sizeof(DWORD) + sizeof(OLD_ONFOOT_SYNC_DATA));
	if(dwCount * (sizeof(DWORD) + sizeof(OLD_ONFOOT_SYNC_DATA)) != dwSize) return FALSE;

	dwRecordCount = dwCount;

	if(pOnFootRecords) free(pOnFootRecords);
	if(pdwRecordTimes) free(pdwRecordTimes);

	pOnFootRecords = (OLD_ONFOOT_SYNC_DATA *)calloc(1,dwRecordCount * sizeof(OLD_ONFOOT_SYNC_DATA));
	pdwRecordTimes = (DWORD *)calloc(1,dwRecordCount * sizeof(DWORD));

	while(!feof(f)) {
		fread(&pdwRecordTimes[i],1,sizeof(DWORD),f);
		fread(&pOnFootRecords[i],1,sizeof(OLD_ONFOOT_SYNC_DATA),f);
		i++;
	}

	return TRUE;
}

//----------------------------------------------------

// 0x41d8f0
BOOL SaveInCarRecords(char *szFileName)
{
	FILE *f = fopen(szFileName,"wb");
	if(!f) return FALSE;

	int iVersion = RECORDING_VERSION;
	int iType = RECORDING_TYPE_DRIVER;
	fwrite(&iVersion,1,sizeof(int),f);
	fwrite(&iType,1,sizeof(int),f);

	INCAR_SYNC_DATA icSync;
	MATRIX4X4 mat;
	QUATERNION quat;
	VECTOR vecRoll, vecDirection, vecCross;

	memset(&icSync,0,sizeof(INCAR_SYNC_DATA));

	DWORD i = 0;
	while(i != dwRecordCount) {
		icSync.VehicleID = pInCarRecords[i].VehicleID;
		icSync.lrAnalog = pInCarRecords[i].lrAnalog;
		icSync.udAnalog = pInCarRecords[i].udAnalog;
		icSync.wKeys = pInCarRecords[i].wKeys;
		icSync.byteCurrentWeapon = pInCarRecords[i].byteCurrentWeapon;
		icSync.byteLandingGearState = 0;
		icSync.bytePlayerHealth = pInCarRecords[i].bytePlayerHealth;
		icSync.bytePlayerArmour = pInCarRecords[i].bytePlayerArmour;
		icSync.byteSirenOn = pInCarRecords[i].byteSirenOn;
		icSync.fCarHealth = pInCarRecords[i].fCarHealth;
		icSync.dwModelData = pInCarRecords[i].dwModelData;
		icSync.vecPos = pInCarRecords[i].vecPos;
		icSync.vecMoveSpeed = pInCarRecords[i].vecMoveSpeed;
		icSync.TrailerID = 0;

		vecRoll = pInCarRecords[i].vecRoll;
		vecDirection = pInCarRecords[i].vecDirection;
		CrossProduct(&vecCross,&vecDirection,&vecRoll);

		vecCross.X *= -1.0f;
		vecCross.Y *= -1.0f;
		vecCross.Z *= -1.0f;

		mat.right = vecRoll;
		mat.up = vecDirection;
		mat.at = vecCross;

		MatrixToQuaternion(&mat,&quat);

		icSync.quatRotation = quat;

		fwrite(&pdwRecordTimes[i],1,sizeof(DWORD),f);
		fwrite(&icSync,1,sizeof(INCAR_SYNC_DATA),f);
		i++;
	}

	fclose(f);
	return TRUE;
}

//----------------------------------------------------

// 0x41db80
BOOL SaveOnFootRecords(char *szFileName)
{
	FILE *f = fopen(szFileName,"wb");
	if(!f) return FALSE;

	int iVersion = RECORDING_VERSION;
	int iType = RECORDING_TYPE_ONFOOT;
	fwrite(&iVersion,1,sizeof(int),f);
	fwrite(&iType,1,sizeof(int),f);

	DWORD i = 0;
	while(i != dwRecordCount) {
		fwrite(&pdwRecordTimes[i],1,sizeof(DWORD),f);
		// reads past the old record, as in the original
		fwrite(&pOnFootRecords[i],1,sizeof(ONFOOT_SYNC_DATA),f);
		i++;
	}

	fclose(f);
	return TRUE;
}

//----------------------------------------------------

// 0x41dc30
BOOL ConvertRecording(char *szFileName, DWORD dwSize, int iType)
{
	FILE *f = fopen(szFileName,"rb");
	if(!f) return FALSE;

	if(iType == RECORDING_TYPE_DRIVER) {
		if(!LoadOldInCarRecords(f,dwSize)) {
			fclose(f);
			return FALSE;
		}
		fclose(f);
		if(!SaveInCarRecords(szFileName)) return FALSE;
		return TRUE;
	}
	else if(iType == RECORDING_TYPE_ONFOOT) {
		if(!LoadOldOnFootRecords(f,dwSize)) {
			fclose(f);
			return FALSE;
		}
		fclose(f);
		if(!SaveOnFootRecords(szFileName)) return FALSE;
		return TRUE;
	}

	return FALSE;
}

//----------------------------------------------------
