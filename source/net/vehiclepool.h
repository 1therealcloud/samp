#ifndef VEHICLEPOOL_H
#define VEHICLEPOOL_H

#include "game/vehicle.h"

#include <static_assert.h>

#pragma pack(push, 1)
struct VEHICLE_SPAWN_INFO
{
    union
    {
        DWORD dwWords[10];
        struct
        {
            WORD VehicleID;
            int iVehicleType;
            VECTOR vecPos;
            float fRotation;
            signed char cColor1, cColor2;
            float fHealth;
            BYTE byteInterior;
            DWORD dwDoors, dwPanels;
            BYTE byteLights, byteTires, byteSiren;
        };
    };
};
class CVehiclePool
{
public:
    // 0x0001e970
    WORD FindInLine(DWORD unused, const VECTOR* origin, const VECTOR* end);

    // 0x0001e9f0
    WORD FindInRay(float maxCameraDistance, const VECTOR* origin, const VECTOR* end, float radius);
    // 0x0001ee80
    void Process();
    // no bounds check
    // 0x0001eb40
    BOOL New(const VEHICLE_SPAWN_INFO* entry);
    // clears the flag even on failure
    // 0x0001edc0
    void ProcessWaitingList();
    // 0x0001ecf0
    void NotifyVehicleDeath(WORD id);
    // 0x0001e470
    void UpdateLargestId();
    // 0x0001e4d0
    CVehiclePool();
    // 0x0001eb20
    ~CVehiclePool();
    // 0x0001e540
    BOOL Delete(WORD id);
    // no bounds check
    // 0x0001e5c0
    void LinkToInterior(WORD id, int interior);
    // 0x0001e5f0
    void AssignSpecialParamsToVehicle(WORD id, BYTE objective, BYTE locked);
    // 0x0001e6c0
    int FindNearestToLocalPlayerPed();
    // 0x0001e730
    int FindNearestToPoint(float x, float y, float z);
    // 0x0001e7d0
    void Queue(const VEHICLE_SPAWN_INFO* entry);
    // no bounds check
    // 0x0001e680
    DWORD GetRef(int id);
    // 0x0001e6a0
    DWORD GetRef(void* backend);
    // 0x0001e8e0
    bool TestCollisionShapes(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second);
    int m_iLargestID;
    VEHICLE_SPAWN_INFO m_SpawnInfo[100];
    DWORD m_bSpawnInfoActive[100];
    CVehicle* m_pVehicles[2000];
    BOOL m_bVehicleSlotState[2000];
    void* m_pGTAVehicles[2000];
    DWORD unknown6ef4[2000];
    // the name is ours
    WORD m_wUnoccupiedSyncOwner[2000];
    DWORD m_dwLastTick[2000];
    BOOL m_bIsActive[2000];
    BOOL m_bIsWasted[2000];
    DWORD m_dwDestroyTick[2000];
    VECTOR m_vecSpawnPosition[2000];
    DWORD m_bLicensePlatesReady;
    // 0x00002df0
    void SetUnoccupiedSyncOwner(WORD vehicle, WORD player)
    {
        m_wUnoccupiedSyncOwner[vehicle] = player;
    }
    // 0x00001120
    CVehicle* GetAt(WORD id)
    {
        return id < 2000 && m_bVehicleSlotState[id] ? m_pVehicles[id] : 0;
    }
    // 0x00001150
    BOOL GetSlotState(WORD id)
    {
        if (id >= 2000)
            return FALSE;
        return m_bVehicleSlotState[id];
    }
    // 0x0001e650
    WORD FindIDFromGtaPtr(void* gameObject);
    // 0x0001e8a0
    void ShutdownLicensePlates();
    // 0x0001e830
    void ConstructLicensePlates();
};
#pragma pack(pop)
STATIC_ASSERT(offsetof(CVehiclePool, m_pVehicles) == 0x1134);
STATIC_ASSERT(offsetof(CVehiclePool, m_bVehicleSlotState) == 0x3074);
STATIC_ASSERT(offsetof(CVehiclePool, m_pGTAVehicles) == 0x4fb4);
STATIC_ASSERT(offsetof(CVehiclePool, m_bSpawnInfoActive) == 0xfa4);
STATIC_ASSERT(offsetof(CVehiclePool, m_wUnoccupiedSyncOwner) == 0x8e34);
STATIC_ASSERT(offsetof(CVehiclePool, m_dwLastTick) == 0x9dd4);
STATIC_ASSERT(offsetof(CVehiclePool, m_bIsActive) == 0xbd14);
STATIC_ASSERT(offsetof(CVehiclePool, m_bLicensePlatesReady) == 0x17894);
STATIC_ASSERT(sizeof(CVehiclePool) == 0x17898);
STATIC_ASSERT(sizeof(VEHICLE_SPAWN_INFO) == 40);
STATIC_ASSERT(offsetof(VEHICLE_SPAWN_INFO, iVehicleType) == 2);
STATIC_ASSERT(offsetof(VEHICLE_SPAWN_INFO, fHealth) == 0x18);
STATIC_ASSERT(offsetof(VEHICLE_SPAWN_INFO, byteSiren) == 0x27);

#endif // VEHICLEPOOL_H
