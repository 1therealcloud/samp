#include "main.h"
#include "net/pickuppool.h"

#include "game/game.h"
#include "game/scripting.h"
#include "net/netgame.h"
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <stddef.h>
#include <string.h>

#include <static_assert.h>

// 0x00118144
const SCRIPT_COMMAND is_pickup_picked_up = {0x214, "i"};
// 0x00118158
const SCRIPT_COMMAND destroy_pickup = {0x215, "i"};

// 0x00013080
void CPickupPool::CreateWeapon(int model, float x, float y, float z, int ammo, WORD owner)
{
    if (count >= Capacity)
        return;
    int id = 0;
    while (id < Capacity && handles[id])
        ++id;
    if (id == Capacity)
        return;
    pickups[id].model = model;
    pickups[id].type = 4;
    pickups[id].x = x;
    pickups[id].y = y;
    pickups[id].z = z;
    handles[id] = pGame->CreateWeaponPickup(model, ammo, x, y, z);
    weapons[id].enabled = 1;
    weapons[id].owner = owner;
    cooldown[id] = 0;
    indices[id] = -1;
    ++count;
}

// 0x00013170
void CPickupPool::Create(const PICKUP* pickup, int id)
{
    if (count >= Capacity || id < 0 || id >= Capacity)
        return;
    if (handles[id])
        ScriptCommand(&destroy_pickup, handles[id]);
    memcpy(&pickups[id], pickup, sizeof(PICKUP));
    weapons[id].enabled = 0;
    DWORD index;
    DWORD handle = pGame->CreatePickup(pickup->model, pickup->type, pickup->x, pickup->y, pickup->z, &index);
    handles[id] = handle;
    indices[id] = (int)index;
    ++count;
}

// 0x00013220
void CPickupPool::Delete(int id)
{
    if (count <= 0 || id < 0 || id >= Capacity || !handles[id])
        return;
    ScriptCommand(&destroy_pickup, handles[id]);
    handles[id] = 0;
    cooldown[id] = 0;
    indices[id] = -1;
    --count;
}

// 0x00013280
void CPickupPool::DeleteWeapon(WORD owner)
{
    for (int i = 0; i < Capacity; ++i)
    {
        if (handles[i] && weapons[i].enabled && weapons[i].owner == owner)
        {
            ScriptCommand(&destroy_pickup, handles[i]);
            handles[i] = 0;
            cooldown[i] = 0;
            --count;
        }
    }
}

// 0x000132e0
int CPickupPool::GetIndex(int index)
{
    for (int i = 0; i != Capacity; ++i)
        if (indices[i] == index)
            return i;
    return -1;
}

STATIC_ASSERT(HIGH_PRIORITY == 1 && RELIABLE_ORDERED == 9 && RELIABLE_SEQUENCED == 10);
// 0x00013310
CPickupPool::~CPickupPool()
{
    for (int i = 0; i < Capacity; ++i)
    {
        if (handles[i])
            ScriptCommand(&destroy_pickup, handles[i]);
    }
}

// 0x00013340
void CPickupPool::SendNotification(int index)
{
    int id = GetIndex(index);
    if (id == -1 || !handles[id] || cooldown[id] || weapons[id].enabled)
        return;
    RakNet::BitStream stream;
    stream.Write(id);
    pNetGame->rakClient->RPC(RPC_PickupCollected, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    cooldown[id] = 15;
}

// 0x00013420
void CPickupPool::Process()
{
    for (int i = 0; i < Capacity; ++i)
    {
        if (!handles[i])
            continue;
        if (!weapons[i].enabled && pickups[i].type != 14)
        {
            if (cooldown[i] > 0)
                --cooldown[i];
            continue;
        }
        if (!ScriptCommand(&is_pickup_picked_up, handles[i]))
            continue;
        RakNet::BitStream stream;
        if (weapons[i].enabled)
        {
            stream.Write(weapons[i].owner);
            pNetGame->rakClient->RPC(RPC_WeaponPickupCollected, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        }
        else
        {
            stream.Write(i);
            pNetGame->rakClient->RPC(RPC_PickupCollected, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        }
    }
}

// the original emits the gta actor getter here, unreferenced
void* CPlayerPed::GetGtaActorOutOfLine()
{
    if (sizeof(m_pGamePed) == 0)
        ((RakNet::BitStream*)0)->Write((WORD)0);
    return m_pGamePed;
}
