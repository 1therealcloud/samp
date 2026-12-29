/*

SA:MP Multiplayer Modification
Copyright 2004-2005 SA:MP Team

file:
vehicle.h
desc:
Vehicle handling header file.

Version: $Id: vehicle.h,v 1.3 2006/04/12 19:26:45 mike Exp $

*/

#ifndef SAMPSRV_OBJECT_H
#define SAMPSRV_OBJECT_H

#define MAX_OBJECT_MATERIALS	16

#define OBJECT_MATERIAL_NONE	0
#define OBJECT_MATERIAL_TEXTURE	1
#define OBJECT_MATERIAL_TEXT	2

#pragma pack(1)
typedef struct _OBJECT_MATERIAL
{
	BYTE	byteType;
	BYTE	byteSlot;

	// texture
	WORD	wModel;
	DWORD	dwColor;
	char	szTxdName[65];
	char	szTextureName[65];

	// text, the string itself is kept in the object
	BYTE	byteMaterialSize;
	char	szFontName[65];
	BYTE	byteFontSize;
	BYTE	byteBold;
	DWORD	dwFontColor;
	DWORD	dwBackColor;
	BYTE	byteAlignment;
} OBJECT_MATERIAL;

//----------------------------------------------------

#pragma pack(1)
class CObject
{
public:

	WORD					m_wObjectID;
	int						m_iModel;
	BOOL					m_bIsActive;
	MATRIX4X4				m_matWorld;
	VECTOR					m_vecRotation;
	MATRIX4X4				m_matTarget;
	BYTE					m_byteMoving;
	BYTE					m_byteNoCameraCollision;
	float					m_fMoveSpeed;
	float					m_fRotation;
	float					m_fDrawDistance;
	VEHICLEID				m_AttachedVehicleID;
	WORD					m_wAttachedObjectID;
	VECTOR					m_vecAttachedOffset;
	VECTOR					m_vecAttachedRotation;
	BYTE					m_byteSyncRotation;
	int						m_iMaterialCount;
	OBJECT_MATERIAL			m_Materials[MAX_OBJECT_MATERIALS];
	char					*m_szMaterialText[MAX_OBJECT_MATERIALS];

	CObject(int iModel, VECTOR * vecPos, VECTOR * vecRot, float fDrawDistance);
	~CObject();

	BOOL IsActive() { return m_bIsActive; }

	void SetID(WORD wObjectID) { m_wObjectID = wObjectID; };

	void SpawnForPlayer(PLAYERID ForPlayerID);
	int Process(float fElapsedTime);
	void Stop() { m_byteMoving &= ~1; };
	BOOL IsMoving() { return m_byteMoving & 1; };
	float DistanceRemaining();
	
	float MoveTo(float X, float Y, float Z, float speed, float fRotX, float fRotY, float fRotZ);
	void SetRotation(VECTOR *vecRot);
	VECTOR* GetRotation();

	void AttachToVehicle(VEHICLEID VehicleID, VECTOR *vecOffset, VECTOR *vecRotation);
	void AttachToObject(WORD wObjectID, VECTOR *vecOffset, VECTOR *vecRotation, BYTE byteSyncRotation);

	void SetMaterial(BYTE byteSlot, WORD wModel, char *szTxdName, char *szTextureName, DWORD dwColor);
	void SetMaterialText(BYTE byteSlot, char *szText, BYTE byteMaterialSize, char *szFontName, BYTE byteFontSize, BYTE byteBold, DWORD dwFontColor, DWORD dwBackColor, BYTE byteAlignment);
	void WriteMaterial(int iMaterial, RakNet::BitStream *bitStream);
};

#endif
