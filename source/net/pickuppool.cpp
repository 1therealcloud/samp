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
void CPickupPool::New(int model, float x, float y, float z, int ammo, WORD owner)
{
    if (m_iPickupCount >= Capacity)
        return;
    int id = 0;
    while (id < Capacity && m_dwHnd[id])
        ++id;
    if (id == Capacity)
        return;
    m_Pickups[id].iModel = model;
    m_Pickups[id].iType = 4;
    m_Pickups[id].fX = x;
    m_Pickups[id].fY = y;
    m_Pickups[id].fZ = z;
    m_dwHnd[id] = pGame->CreateWeaponPickup(model, ammo, x, y, z);
    m_droppedWeapon[id].bDroppedWeapon = 1;
    m_droppedWeapon[id].wPlayerID = owner;
    m_iTimer[id] = 0;
    m_iIndex[id] = -1;
    ++m_iPickupCount;
}

// 0x00013170
void CPickupPool::New(const PICKUP* pickup, int id)
{
    if (m_iPickupCount >= Capacity || id < 0 || id >= Capacity)
        return;
    if (m_dwHnd[id])
        ScriptCommand(&destroy_pickup, m_dwHnd[id]);
    memcpy(&m_Pickups[id], pickup, sizeof(PICKUP));
    m_droppedWeapon[id].bDroppedWeapon = 0;
    DWORD index;
    DWORD handle = pGame->CreatePickup(pickup->iModel, pickup->iType, pickup->fX, pickup->fY, pickup->fZ, &index);
    m_dwHnd[id] = handle;
    m_iIndex[id] = (int)index;
    ++m_iPickupCount;
}

// 0x00013220
void CPickupPool::Destroy(int id)
{
    if (m_iPickupCount <= 0 || id < 0 || id >= Capacity || !m_dwHnd[id])
        return;
    ScriptCommand(&destroy_pickup, m_dwHnd[id]);
    m_dwHnd[id] = 0;
    m_iTimer[id] = 0;
    m_iIndex[id] = -1;
    --m_iPickupCount;
}

// 0x00013280
void CPickupPool::DestroyDropped(WORD owner)
{
    for (int i = 0; i < Capacity; ++i)
    {
        if (m_dwHnd[i] && m_droppedWeapon[i].bDroppedWeapon && m_droppedWeapon[i].wPlayerID == owner)
        {
            ScriptCommand(&destroy_pickup, m_dwHnd[i]);
            m_dwHnd[i] = 0;
            m_iTimer[i] = 0;
            --m_iPickupCount;
        }
    }
}

// 0x000132e0
int CPickupPool::GetIndex(int index)
{
    for (int i = 0; i != Capacity; ++i)
        if (m_iIndex[i] == index)
            return i;
    return -1;
}

STATIC_ASSERT(HIGH_PRIORITY == 1 && RELIABLE_ORDERED == 9 && RELIABLE_SEQUENCED == 10);
// 0x00013310
CPickupPool::~CPickupPool()
{
    for (int i = 0; i < Capacity; ++i)
    {
        if (m_dwHnd[i])
            ScriptCommand(&destroy_pickup, m_dwHnd[i]);
    }
}

// 0x00013340
void CPickupPool::PickedUp(int index)
{
    int id = GetIndex(index);
    if (id == -1 || !m_dwHnd[id] || m_iTimer[id] || m_droppedWeapon[id].bDroppedWeapon)
        return;
    RakNet::BitStream stream;
    stream.Write(id);
    pNetGame->m_pRakClient->RPC(RPC_PickupCollected, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    m_iTimer[id] = 15;
}

// 0x00013420
void CPickupPool::Process()
{
    for (int i = 0; i < Capacity; ++i)
    {
        if (!m_dwHnd[i])
            continue;
        if (!m_droppedWeapon[i].bDroppedWeapon && m_Pickups[i].iType != 14)
        {
            if (m_iTimer[i] > 0)
                --m_iTimer[i];
            continue;
        }
        if (!ScriptCommand(&is_pickup_picked_up, m_dwHnd[i]))
            continue;
        RakNet::BitStream stream;
        if (m_droppedWeapon[i].bDroppedWeapon)
        {
            stream.Write(m_droppedWeapon[i].wPlayerID);
            pNetGame->m_pRakClient->RPC(RPC_WeaponPickupCollected, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        }
        else
        {
            stream.Write(i);
            pNetGame->m_pRakClient->RPC(RPC_PickupCollected, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        }
    }
}

// the original emits the gta actor getter here, unreferenced
void* CPlayerPed::GetGtaPed()
{
    if (sizeof(m_pPed) == 0)
        ((RakNet::BitStream*)0)->Write((WORD)0);
    return m_pPed;
}
