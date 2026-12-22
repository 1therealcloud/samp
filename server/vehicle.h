#ifndef SAMPSRV_VEHICLE_H
#define SAMPSRV_VEHICLE_H

#pragma pack(1)
typedef struct _VEHICLE_SPAWN_INFO
{
	int iVehicleType;
	VECTOR vecPos;
	float fRotation;
	int iColor1;
	int iColor2;
	int iRespawnDelay;
} VEHICLE_SPAWN_INFO;

//----------------------------------------------------

#pragma pack(1)
class CVehicle
{
public:

	BYTE					m_byteVehicleID;
	BYTE					m_byteDriverID;
	BYTE					m_bytePassengers[7];
	BOOL					m_bIsActive;
	BOOL					m_bIsWasted;
	VEHICLE_SPAWN_INFO		m_SpawnInfo;
	MATRIX4X4				m_matWorld;
	VECTOR					m_vecMoveSpeed;
	VECTOR					m_vecTurnSpeed;
	float					m_fHealth;
	BOOL					m_bHasHadUpdate;

	CVehicle(int iModel,VECTOR *vecPos,float fRotation,int iColor1,int iColor2, int iRespawnTime);
	~CVehicle(){};

	BOOL IsActive() { return m_bIsActive; };
	BOOL IsWasted() { return m_bIsWasted; };

	void SetID(BYTE byteVehicleID) { m_byteVehicleID = byteVehicleID; };

	void SpawnForPlayer(BYTE byteForPlayerID);

	void Update(BYTE bytePlayerID, MATRIX4X4 * matWorld, VECTOR * vecMoveSpeed, VECTOR * vecTurnSpeed, float fHealth);
};

#endif
