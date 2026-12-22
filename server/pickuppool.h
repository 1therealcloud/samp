#ifndef SAMPSRV_PICKUPPOOL_H
#define SAMPSRV_PICKUPPOOL_H

#define MAX_PICKUPS 100

#pragma pack(1)
typedef struct _PICKUP
{
	int iModel;
	int iType;
	float fX;
	float fY;
	float fZ;
} PICKUP;

//----------------------------------------------------

class CPickupPool
{
private:

	PICKUP  m_Pickups[MAX_PICKUPS];
	int		m_iPickupCount;

public:

	CPickupPool() {
		memset(&m_Pickups[0],0,sizeof(PICKUP) * MAX_PICKUPS);
		m_iPickupCount = 0;
	};

	~CPickupPool() {};

	void New(int iModel, int iType, float fX, float fY, float fZ);
	void InitForPlayer(BYTE bytePlayerID);
};

//----------------------------------------------------

#endif
