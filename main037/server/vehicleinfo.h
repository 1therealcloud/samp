//----------------------------------------------------------
//
//	San Andreas Multiplayer Modification For GTA:SA
//	Copyright 2004-2010 SA-MP Team
//
//----------------------------------------------------------

#ifndef SAMPSRV_VEHICLEINFO_H
#define SAMPSRV_VEHICLEINFO_H

#define VEHICLE_MODEL_INFO_SIZE					1
#define VEHICLE_MODEL_INFO_FRONTSEAT			2
#define VEHICLE_MODEL_INFO_REARSEAT				3
#define VEHICLE_MODEL_INFO_PETROLCAP			4
#define VEHICLE_MODEL_INFO_WHEELSFRONT			5
#define VEHICLE_MODEL_INFO_WHEELSREAR			6
#define VEHICLE_MODEL_INFO_WHEELSMID			7
#define VEHICLE_MODEL_INFO_FRONT_BUMPER_Z		8
#define VEHICLE_MODEL_INFO_REAR_BUMPER_Z		9

#pragma pack(1)
typedef struct _VEHICLE_MODEL_INFO
{
	VECTOR vecSize;
	VECTOR vecFrontSeat;
	VECTOR vecRearSeat;
	VECTOR vecPetrolCap;
	VECTOR vecWheelsFront;
	VECTOR vecWheelsRear;
	VECTOR vecWheelsMid;
	float fFrontBumperZ;
	float fRearBumperZ;
} VEHICLE_MODEL_INFO;

VECTOR * GetVehicleModelInfo(int iModel, int iInfoType);

#endif
