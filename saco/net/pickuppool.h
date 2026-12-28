#ifndef PICKUPPOOL_H
#define PICKUPPOOL_H

#include <stddef.h>
#include <string.h>
#include <windows.h>

#pragma pack(push, 1)
struct PICKUP
{
    int iModel, iType;
    float fX, fY, fZ;
};
struct DROPPED_WEAPON
{
    BYTE bDroppedWeapon;
    WORD wPlayerID;
};
class CPickupPool
{
    enum
    {
        Capacity = 4096
    };
    int m_iPickupCount;
    DWORD m_dwHnd[Capacity];
    int m_iIndex[Capacity];
    DWORD m_iTimer[Capacity];
    DROPPED_WEAPON m_droppedWeapon[Capacity];
    PICKUP m_Pickups[Capacity];

public:
    // 0x00013080
    void New(int model, float x, float y, float z, int ammo, WORD owner);
    // 0x00013340
    void PickedUp(int index);
    // 0x00013420
    void Process();
    // 0x00008190
    CPickupPool()
    {
        // Native deliberately leaves the weapon-owner records untouched.
        memset(m_Pickups, 0, sizeof(m_Pickups));
        m_iPickupCount = 0;
        for (int i = 0; i < Capacity; ++i)
        {
            m_dwHnd[i] = 0;
            m_iTimer[i] = 0;
            m_iIndex[i] = -1;
        }
    }
    // 0x00013310
    ~CPickupPool();
    // 0x00013170
    void New(const PICKUP* pickup, int id);
    // 0x00013220
    void Destroy(int id);
    // 0x00013280
    void DestroyDropped(WORD owner);
    // 0x000132e0
    int GetIndex(int index);
};
#pragma pack(pop)

#endif // PICKUPPOOL_H
