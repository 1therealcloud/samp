#ifndef PICKUPPOOL_H
#define PICKUPPOOL_H

#include <stddef.h>
#include <string.h>
#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
struct Pickup
{
    int model, type;
    float x, y, z;
};
struct WeaponPickupState
{
    BYTE enabled;
    WORD owner;
};
class CPickupPool
{
    enum
    {
        Capacity = 4096
    };
    int count;
    DWORD handles[Capacity];
    int indices[Capacity];
    DWORD cooldown[Capacity];
    WeaponPickupState weapons[Capacity];
    Pickup pickups[Capacity];

public:
    // 0x00013080
    void CreateWeapon(int model, float x, float y, float z, int ammo, WORD owner);
    // 0x00013340
    void SendNotification(int index);
    // 0x00013420
    void Process();
    // 0x00008190
    CPickupPool()
    {
        STATIC_ASSERT(offsetof(CPickupPool, count) == 0);
        STATIC_ASSERT(offsetof(CPickupPool, handles) == 4);
        STATIC_ASSERT(offsetof(CPickupPool, indices) == 0x4004);
        STATIC_ASSERT(offsetof(CPickupPool, cooldown) == 0x8004);
        STATIC_ASSERT(offsetof(CPickupPool, weapons) == 0xc004);
        STATIC_ASSERT(offsetof(CPickupPool, pickups) == 0xf004);
        // Native deliberately leaves the weapon-owner records untouched.
        memset(pickups, 0, sizeof(pickups));
        count = 0;
        for (int i = 0; i < Capacity; ++i)
        {
            handles[i] = 0;
            cooldown[i] = 0;
            indices[i] = -1;
        }
    }
    // 0x00013310
    ~CPickupPool();
    // 0x00013170
    void Create(const Pickup* pickup, int id);
    // 0x00013220
    void Delete(int id);
    // 0x00013280
    void DeleteWeapon(WORD owner);
    // 0x000132e0
    int GetIndex(int index);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(Pickup) == 20);
STATIC_ASSERT(sizeof(WeaponPickupState) == 3);
STATIC_ASSERT(sizeof(CPickupPool) == 0x23004);
// 0x0011816c
extern const int g_pickupCollectedRpc;
#if defined(MATCHING)
#define g_pickupCollectedRpc (*(const int*)"\x83")
#endif
// 0x00118170
extern const int g_weaponPickupCollectedRpc;
#if defined(MATCHING)
#define g_weaponPickupCollectedRpc (*(const int*)"a")
#endif

#endif // PICKUPPOOL_H
