/*

SA:MP Multiplayer Modification
Copyright 2004-2005 SA:MP Team

Version: $Id: vehicle.cpp,v 1.5 2006/05/07 15:35:32 kyeman Exp $

*/

#include "main.h"

#ifdef _WIN32
#include "linkpad.h"
PAD14(object,0)
PAD65(object,1)
#endif
extern CNetGame *pNetGame;

//----------------------------------------------------------
// 0x49d770

CObject::CObject(int iModel, VECTOR * vecPos, VECTOR * vecRot, float fDrawDistance)
{
	// Set the initial pos
	memset(&m_matWorld,0,sizeof(MATRIX4X4));

	m_vecRotation.X = vecRot->X;
	m_vecRotation.Y = vecRot->Y;
	m_vecRotation.Z = vecRot->Z;

	m_matWorld.pos.X = vecPos->X;
	m_matWorld.pos.Y = vecPos->Y;
	m_matWorld.pos.Z = vecPos->Z;

	m_fDrawDistance = fDrawDistance;

	m_byteMoving = 0;

	if(pNetGame && pNetGame->m_bObjectsNoCameraCol) m_byteNoCameraCollision = 1;
	else m_byteNoCameraCollision = 0;

	m_iModel = iModel;

	m_bIsActive = TRUE;

	m_AttachedVehicleID = INVALID_ID;
	m_wAttachedObjectID = INVALID_ID;
	m_vecAttachedOffset.X = 0.0f;
	m_vecAttachedOffset.Y = 0.0f;
	m_vecAttachedOffset.Z = 0.0f;
	m_vecAttachedRotation.X = 0.0f;
	m_vecAttachedRotation.Y = 0.0f;
	m_vecAttachedRotation.Z = 0.0f;
	m_byteSyncRotation = 0;

	m_iMaterialCount = 0;
	int i = 0;
	while(i != MAX_OBJECT_MATERIALS)
	{
		m_szMaterialText[i] = NULL;
		memset(&m_Materials[i],0,sizeof(OBJECT_MATERIAL));
		i++;
	}
}

//----------------------------------------------------------
// 0x49d870

CObject::~CObject()
{
	int i = 0;
	while(i != MAX_OBJECT_MATERIALS)
	{
		if(m_szMaterialText[i]) free(m_szMaterialText[i]);
		m_szMaterialText[i] = NULL;
		i++;
	}
}

//----------------------------------------------------------
// 0x49d8a0

void CObject::SetRotation(VECTOR *vecRot)
{
	m_vecRotation.X = vecRot->X;
	m_vecRotation.Y = vecRot->Y;
	m_vecRotation.Z = vecRot->Z;
}

//----------------------------------------------------------
// 0x49d8c0

VECTOR* CObject::GetRotation()
{
	return &m_vecRotation;
}

//----------------------------------------------------------

// This is the method used for spawning players that
// already exist in the world when the client connects.
// 0x49dfc0

void CObject::SpawnForPlayer(PLAYERID ForPlayerID)
{
	RakNet::BitStream bsObjectSpawn;

	bsObjectSpawn.Write(m_wObjectID);
	bsObjectSpawn.Write(m_iModel);
	bsObjectSpawn.Write(m_matWorld.pos.X);
	bsObjectSpawn.Write(m_matWorld.pos.Y);
	bsObjectSpawn.Write(m_matWorld.pos.Z);
	bsObjectSpawn.Write(m_vecRotation.X);
	bsObjectSpawn.Write(m_vecRotation.Y);
	bsObjectSpawn.Write(m_vecRotation.Z);
	bsObjectSpawn.Write(m_fDrawDistance);
	bsObjectSpawn.Write(m_byteNoCameraCollision);
	bsObjectSpawn.Write(m_AttachedVehicleID);
	bsObjectSpawn.Write(m_wAttachedObjectID);

	if(m_AttachedVehicleID != INVALID_ID || m_wAttachedObjectID != INVALID_ID)
	{
		bsObjectSpawn.Write(m_vecAttachedOffset.X);
		bsObjectSpawn.Write(m_vecAttachedOffset.Y);
		bsObjectSpawn.Write(m_vecAttachedOffset.Z);
		bsObjectSpawn.Write(m_vecAttachedRotation.X);
		bsObjectSpawn.Write(m_vecAttachedRotation.Y);
		bsObjectSpawn.Write(m_vecAttachedRotation.Z);
		BYTE byteSyncRotationV = m_byteSyncRotation;
		bsObjectSpawn.Write(byteSyncRotationV);
	}

	bsObjectSpawn.Write((BYTE)m_iMaterialCount);
	if(m_iMaterialCount > 0)
	{
		int i;
		i = 0;
		while(i != m_iMaterialCount)
		{
			WriteMaterial(i, &bsObjectSpawn);
			i++;
		}
	}

	pNetGame->SendRPC(RPC_ScrCreateObject, &bsObjectSpawn, ForPlayerID, 2);
}

//----------------------------------------------------
// 0x49dcc0

int CObject::Process(float fElapsedTime)
{
	int ret = 0;
	if (m_byteMoving & 1)
	{
		// Calculate new position based on elapsed time (interpolate)
		// distance = speed * time
		// time = fElapsedTime
		// speed = m_fMoveSpeed
		float distance = fElapsedTime * m_fMoveSpeed;
		float remaining = DistanceRemaining();
		if (distance >= remaining)
		{
			ret |= 1; // The object will reach it's destination
			m_byteMoving &= ~1; // Stop it moving
			m_matWorld.pos.X = m_matTarget.pos.X;
			m_matWorld.pos.Y = m_matTarget.pos.Y;
			m_matWorld.pos.Z = m_matTarget.pos.Z;
			// Force the final location so we don't overshoot slightly
		}
		else
		{
			// Else interpolate the new position between the current and final positions
			remaining /= distance; // Calculate ratio
			m_matWorld.pos.X += (m_matTarget.pos.X - m_matWorld.pos.X) / remaining;
			m_matWorld.pos.Y += (m_matTarget.pos.Y - m_matWorld.pos.Y) / remaining;
			m_matWorld.pos.Z += (m_matTarget.pos.Z - m_matWorld.pos.Z) / remaining;
		}
	}
	return ret;
}

//----------------------------------------------------------
// 0x49d8d0

float CObject::DistanceRemaining()
{
	float	fSX,fSY,fSZ;
	fSX = (m_matWorld.pos.X - m_matTarget.pos.X) * (m_matWorld.pos.X - m_matTarget.pos.X);
	fSY = (m_matWorld.pos.Y - m_matTarget.pos.Y) * (m_matWorld.pos.Y - m_matTarget.pos.Y);
	fSZ = (m_matWorld.pos.Z - m_matTarget.pos.Z) * (m_matWorld.pos.Z - m_matTarget.pos.Z);
	return (float)sqrt(fSX + fSY + fSZ);
}

//----------------------------------------------------------
// 0x49d910

float CObject::MoveTo(float X, float Y, float Z, float speed, float fRotX, float fRotY, float fRotZ)
{
	m_matTarget.pos.X = X;
	m_matTarget.pos.Y = Y;
	m_matTarget.pos.Z = Z;
	m_fMoveSpeed = speed;

	if(fRotX > -999.0f && fRotY > -999.0f && fRotZ > -999.0f)
	{
		m_vecRotation.X = fRotX;
		m_vecRotation.Y = fRotY;
		m_vecRotation.Z = fRotZ;
	}

	m_byteMoving |= 1;

	float	fSX,fSY,fSZ;
	fSX = (X - m_matWorld.pos.X) * (X - m_matWorld.pos.X);
	fSY = (Y - m_matWorld.pos.Y) * (Y - m_matWorld.pos.Y);
	fSZ = (Z - m_matWorld.pos.Z) * (Z - m_matWorld.pos.Z);

	return (float)(sqrt(fSX + fSY + fSZ) / speed);
}

//----------------------------------------------------------
// 0x49d9d0

void CObject::AttachToVehicle(VEHICLEID VehicleID, VECTOR *vecOffset, VECTOR *vecRotation)
{
	if(VehicleID == INVALID_ID)
	{
		m_AttachedVehicleID = INVALID_ID;
		m_vecAttachedOffset.X = 0.0f;
		m_vecAttachedOffset.Y = 0.0f;
		m_vecAttachedOffset.Z = 0.0f;
		m_vecAttachedRotation.X = 0.0f;
		m_vecAttachedRotation.Y = 0.0f;
		m_vecAttachedRotation.Z = 0.0f;
		return;
	}

	m_AttachedVehicleID = VehicleID;
	m_vecAttachedOffset.X = vecOffset->X;
	m_vecAttachedOffset.Y = vecOffset->Y;
	m_vecAttachedOffset.Z = vecOffset->Z;
	m_vecAttachedRotation.X = vecRotation->X;
	m_vecAttachedRotation.Y = vecRotation->Y;
	m_vecAttachedRotation.Z = vecRotation->Z;
}

//----------------------------------------------------------
// 0x49da60

void CObject::AttachToObject(WORD wObjectID, VECTOR *vecOffset, VECTOR *vecRotation, BYTE byteSyncRotation)
{
	if(wObjectID == INVALID_ID)
	{
		m_wAttachedObjectID = INVALID_ID;
		m_vecAttachedOffset.X = 0.0f;
		m_vecAttachedOffset.Y = 0.0f;
		m_vecAttachedOffset.Z = 0.0f;
		m_vecAttachedRotation.X = 0.0f;
		m_vecAttachedRotation.Y = 0.0f;
		m_vecAttachedRotation.Z = 0.0f;
		m_byteSyncRotation = 1;
		return;
	}

	m_wAttachedObjectID = wObjectID;
	m_vecAttachedOffset.X = vecOffset->X;
	m_vecAttachedOffset.Y = vecOffset->Y;
	m_vecAttachedOffset.Z = vecOffset->Z;
	m_vecAttachedRotation.X = vecRotation->X;
	m_vecAttachedRotation.Y = vecRotation->Y;
	m_vecAttachedRotation.Z = vecRotation->Z;
	m_byteSyncRotation = byteSyncRotation;
}

//----------------------------------------------------------
// 0x49db00

void CObject::SetMaterial(BYTE byteSlot, WORD wModel, char *szTxdName, char *szTextureName, DWORD dwColor)
{
	int i = m_iMaterialCount;
	if(i >= MAX_OBJECT_MATERIALS) return;

	if(m_szMaterialText[i]) free(m_szMaterialText[i]);
	m_szMaterialText[i] = NULL;

	memset(&m_Materials[i],0,sizeof(OBJECT_MATERIAL));
	m_Materials[i].byteType = OBJECT_MATERIAL_TEXTURE;
	m_Materials[i].byteSlot = byteSlot;
	m_Materials[i].wModel = wModel;
	m_Materials[i].dwColor = dwColor;
	strncpy(m_Materials[i].szTxdName, szTxdName, 64);
	strncpy(m_Materials[i].szTextureName, szTextureName, 64);

	m_iMaterialCount++;
}

//----------------------------------------------------------
// 0x49dbb0

void CObject::SetMaterialText(BYTE byteSlot, char *szText, BYTE byteMaterialSize, char *szFontName, BYTE byteFontSize, BYTE byteBold, DWORD dwFontColor, DWORD dwBackColor, BYTE byteAlignment)
{
	int i = m_iMaterialCount;
	if(i >= MAX_OBJECT_MATERIALS) return;

	if(m_szMaterialText[i]) free(m_szMaterialText[i]);
	m_szMaterialText[i] = NULL;

	memset(&m_Materials[i],0,sizeof(OBJECT_MATERIAL));
	m_szMaterialText[i] = (char *)calloc(1, strlen(szText) + 1);
	strcpy(m_szMaterialText[i], szText);
	m_Materials[i].byteType = OBJECT_MATERIAL_TEXT;
	m_Materials[i].byteSlot = byteSlot;
	m_Materials[i].byteMaterialSize = byteMaterialSize;
	strncpy(m_Materials[i].szFontName, szFontName, 64);
	m_Materials[i].byteFontSize = byteFontSize;
	m_Materials[i].byteBold = byteBold;
	m_Materials[i].dwFontColor = dwFontColor;
	m_Materials[i].dwBackColor = dwBackColor;
	m_Materials[i].byteAlignment = byteAlignment;

	m_iMaterialCount++;
}
//----------------------------------------------------------

// 0x49dd70

void CObject::WriteMaterial(int iMaterial, RakNet::BitStream *bitStream)
{
	BYTE byteLen;

	if(m_Materials[iMaterial].byteType == OBJECT_MATERIAL_TEXTURE)
	{
		bitStream->Write((BYTE)OBJECT_MATERIAL_TEXTURE);
		bitStream->Write(m_Materials[iMaterial].byteSlot);
		bitStream->Write(m_Materials[iMaterial].wModel);
		byteLen = strlen(m_Materials[iMaterial].szTxdName);
		bitStream->Write(byteLen);
		bitStream->Write(m_Materials[iMaterial].szTxdName, byteLen);
		byteLen = strlen(m_Materials[iMaterial].szTextureName);
		bitStream->Write(byteLen);
		bitStream->Write(m_Materials[iMaterial].szTextureName, byteLen);
		bitStream->Write(m_Materials[iMaterial].dwColor);
	}
	else if(m_Materials[iMaterial].byteType == OBJECT_MATERIAL_TEXT)
	{
		bitStream->Write((BYTE)OBJECT_MATERIAL_TEXT);
		bitStream->Write(m_Materials[iMaterial].byteSlot);
		bitStream->Write(m_Materials[iMaterial].byteMaterialSize);
		byteLen = strlen(m_Materials[iMaterial].szFontName);
		bitStream->Write(byteLen);
		bitStream->Write(m_Materials[iMaterial].szFontName, byteLen);
		bitStream->Write(m_Materials[iMaterial].byteFontSize);
		bitStream->Write(m_Materials[iMaterial].byteBold);
		bitStream->Write(m_Materials[iMaterial].dwFontColor);
		bitStream->Write(m_Materials[iMaterial].dwBackColor);
		bitStream->Write(m_Materials[iMaterial].byteAlignment);
		stringCompressor->EncodeString(m_szMaterialText[iMaterial], strlen(m_szMaterialText[iMaterial]) + 1, bitStream);
	}
}

