#include "main.h"
#include "net/vehiclepool.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/game.h"
#include "game/object.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/playerpool.h"
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <string.h>

// 0x0001e470
void CVehiclePool::UpdateLargestId()
{
    int largest = 0;
    for (int i = 0; i < 2000; i++)
        if (m_bVehicleSlotState[i])
            largest = i;
    m_iLargestID = largest;
}
// 0x0001e4d0
CVehiclePool::CVehiclePool()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    for (int i = 0; i < 2000; i++)
    {
        m_bVehicleSlotState[i] = FALSE;
        m_pVehicles[i] = 0;
        m_pGTAVehicles[i] = 0;
        m_dwLastTick[i] = tick();
    }
    memset(m_bSpawnInfoActive, 0, sizeof(m_bSpawnInfoActive));
    m_iLargestID = 0;
    m_bLicensePlatesReady = 1;
}
// 0x0001e540
BOOL CVehiclePool::Delete(WORD id)
{
    if (id >= 2000 || !m_bVehicleSlotState[id] || !m_pVehicles[id])
        return FALSE;
    m_pVehicles[id]->ShutdownLicensePlate();
    CVehicle* vehicle = m_pVehicles[id];
    m_bVehicleSlotState[id] = FALSE;
    delete vehicle;
    m_pVehicles[id] = 0;
    m_pGTAVehicles[id] = 0;
    UpdateLargestId();
    return TRUE;
}

// 0x0001e5c0
void CVehiclePool::LinkToInterior(WORD id, int interior)
{
    if (m_bVehicleSlotState[id])
        m_pVehicles[id]->LinkToInterior(interior);
}

// 0x0001e5f0
void CVehiclePool::AssignSpecialParamsToVehicle(WORD id, BYTE objective, BYTE locked)
{
    if (id >= 2000 || !m_bVehicleSlotState[id])
        return;
    CVehicle* vehicle = m_pVehicles[id];
    if (!vehicle || !m_bIsActive[id])
        return;
    if (objective)
    {
        vehicle->m_byteObjectiveVehicle = 1;
        vehicle->m_dwObjectiveMarkerID = 0;
    }
    vehicle->SetDoorState(locked);
}

// 0x0001e650
WORD CVehiclePool::FindIDFromGtaPtr(void* gameObject)
{
    for (int i = 1; i <= m_iLargestID; i++)
        if (gameObject == m_pGTAVehicles[i])
            return (WORD)i;
    return 0xffff;
}

// 0x0001e680
DWORD CVehiclePool::GetRef(int id)
{
    return m_pGTAVehicles[id] ? GamePool_Vehicle_GetIndex(m_pGTAVehicles[id]) : 0xffff;
}

// 0x0001e6a0
DWORD CVehiclePool::GetRef(void* backend)
{
    return backend ? GamePool_Vehicle_GetIndex(backend) : 0xffff;
}

// 0x0001e6c0
int CVehiclePool::FindNearestToLocalPlayerPed()
{
    float leastDistance = 10000.0f;
    float thisDistance;
    WORD closest = 0xffff;

    WORD x = 0;
    while (x <= m_iLargestID)
    {
        if (GetSlotState(x) && m_bIsActive[x])
        {
            thisDistance = m_pVehicles[x]->GetDistanceFromLocalPlayerPed();
            if (thisDistance < leastDistance)
            {
                leastDistance = thisDistance;
                closest = x;
            }
        }
        x++;
    }

    return closest;
}

// 0x0001e730
int CVehiclePool::FindNearestToPoint(float x, float y, float z)
{
    float leastDistance = 20000.0f;
    float thisDistance;
    WORD closest = 0xffff;

    WORD id = 0;
    while (id <= m_iLargestID)
    {
        if (m_bVehicleSlotState[id] && m_bIsActive[id])
        {
            thisDistance = m_pVehicles[id]->GetDistanceFromPoint(x, y, z);
            if (thisDistance < leastDistance)
            {
                leastDistance = thisDistance;
                closest = id;
            }
        }
        id++;
    }

    return closest;
}

// 0x0001e7d0
void CVehiclePool::Queue(const VEHICLE_SPAWN_INFO* entry)
{
    int slot = 0;
    do
    {
        if (!m_bSpawnInfoActive[slot])
            break;
    }
    while (++slot != 100);
    if (slot == 100)
    {
        pChatWindow->AddDebugMessage("All vehicle waiting slots are consumed!");
        return;
    }
    m_bSpawnInfoActive[slot] = 1;
    m_SpawnInfo[slot] = *entry;
}

// 0x0001e830
void CVehiclePool::ConstructLicensePlates()
{
    if (!m_bLicensePlatesReady)
        return;
    if (g_devicePlateManager && !g_devicePlateManager->defaultTexture)
    {
        IDirect3DTexture9* created = g_devicePlateManager->Create("XYZSR998");
        g_devicePlateManager->defaultTexture = created;
    }
    DWORD counter = 0;
    if ((int)(WORD)counter <= m_iLargestID)
    {
        do
        {
            WORD slot = (WORD)counter;
            if (m_bVehicleSlotState[slot])
                m_pVehicles[slot]->ConstructLicensePlate();
        }
        while ((int)(WORD)++counter <= m_iLargestID);
    }
}

// 0x0001e8a0
void CVehiclePool::ShutdownLicensePlates()
{
    DWORD counter = 0;
    if ((int)(WORD)counter <= m_iLargestID)
    {
        do
        {
            WORD slot = (WORD)counter;
            if (m_bVehicleSlotState[slot])
                m_pVehicles[slot]->ShutdownLicensePlate();
        }
        while ((int)(WORD)++counter <= m_iLargestID);
    }
}
// 0x0001e8e0
bool CVehiclePool::TestCollisionShapes(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second)
{
    for (int index = 0; index <= m_iLargestID; index++)
    {
        if (!m_bVehicleSlotState[index])
            continue;
        CVehicle* vehicle = m_pVehicles[index];
        if (!vehicle || !vehicle->CEntity::DoesExist())
            continue;
        if (!(vehicle->GetDistanceToCamera() < 300.0f) || vehicle->IsIgnored())
            continue;
        if (vehicle->TestCollisionShapes(first, second, 1))
            return true;
    }
    return false;
}

// 0x0001e970
WORD CVehiclePool::FindInLine(DWORD unused, const VECTOR* origin, const VECTOR* end)
{
    BYTE collision[52];
    void* entity = 0;
    ProcessLineOfSight(origin, end, collision, &entity, 0, 1, 0, 0, 0, 0, 0, 0);
    if (!entity)
        return 0xffff;
    return FindIDFromGtaPtr(entity);
}

// 0x0001e9f0
WORD CVehiclePool::FindInRay(float maxCameraDistance, const VECTOR* origin, const VECTOR* end, float radius)
{
    struct RaySphere
    {
        VECTOR centre;
        float radius;
        DWORD surface; // never set
    };
    RaySphere from, to;
    from.centre.X = origin->X;
    from.centre.Y = origin->Y;
    from.centre.Z = origin->Z;
    from.radius = radius;
    to.centre.X = end->X;
    to.centre.Y = end->Y;
    to.centre.Z = end->Z;
    to.radius = radius;
    float closest = 100000.0f;
    int selected = 0xffff;
    for (int i = 0; i <= m_iLargestID; i++)
    {
        if (!m_bVehicleSlotState[i])
            continue;
        CVehicle* vehicle = m_pVehicles[i];
        if (!vehicle || !vehicle->CEntity::DoesExist())
            continue;
        if (!(vehicle->GetDistanceToCamera() < maxCameraDistance) || vehicle->HasPlayerPed())
            continue;
        VECTOR centre;
        vehicle->GetBoundCentre(&centre);
        if (!GameTestEntityLineSphere(&from.centre, &to.centre, vehicle->m_pEntity, &centre, 1.0f, 1))
            continue;
        float distance = vehicle->GetDistanceFromPoint(origin->X, origin->Y, origin->Z);
        if (distance < closest)
        {
            closest = distance;
            selected = i;
        }
    }
    return selected;
}

// 0x0001eb20
CVehiclePool::~CVehiclePool()
{
    for (WORD id = 0; id < 2000; id++)
        Delete(id);
}

// 0x0001eb40
BOOL CVehiclePool::New(const VEHICLE_SPAWN_INFO* entry)
{
    if (m_pVehicles[entry->VehicleID])
    {
        pChatWindow->AddDebugMessage("Warning: vehicle %u was not deleted", (unsigned)entry->VehicleID);
        Delete(entry->VehicleID);
    }
    m_pVehicles[entry->VehicleID] = pGame->NewVehicle(entry->iVehicleType, entry->vecPos.X, entry->vecPos.Y, entry->vecPos.Z, entry->fRotation, entry->byteSiren);
    if (m_pVehicles[entry->VehicleID])
    {
        if (entry->cColor1 != -1 || entry->cColor2 != -1)
            m_pVehicles[entry->VehicleID]->SetColor(entry->cColor1, entry->cColor2);
        m_pVehicles[entry->VehicleID]->SetHealth(entry->fHealth);
        m_pGTAVehicles[entry->VehicleID] = m_pVehicles[entry->VehicleID]->m_pVehicle;
        m_bVehicleSlotState[entry->VehicleID] = TRUE;
        m_vecSpawnPosition[entry->VehicleID].X = entry->vecPos.X;
        m_vecSpawnPosition[entry->VehicleID].Y = entry->vecPos.Y;
        m_vecSpawnPosition[entry->VehicleID].Z = entry->vecPos.Z;
        if (entry->byteInterior > 0 && m_bVehicleSlotState[entry->VehicleID])
            m_pVehicles[entry->VehicleID]->LinkToInterior(entry->byteInterior);
        if (entry->dwPanels || entry->dwDoors || entry->byteLights)
            m_pVehicles[entry->VehicleID]->UpdateDamage(entry->dwPanels, entry->dwDoors, entry->byteLights);
        m_pVehicles[entry->VehicleID]->SetWheelPopped(entry->byteTires);
        m_bIsActive[entry->VehicleID] = 1;
        m_bIsWasted[entry->VehicleID] = 0;
        m_dwDestroyTick[entry->VehicleID] = 0;
        UpdateLargestId();
        return TRUE;
    }
    return FALSE;
}

// 0x0001ecf0
void CVehiclePool::NotifyVehicleDeath(WORD id)
{
    CLocalPlayer* local = pNetGame->GetPlayerPool()->GetLocalPlayer();
    if (local->m_state.m_LastVehicle == id)
    {
        RakNet::BitStream stream;
        WORD vehicleId = id;
        stream.WriteBits((const BYTE*)&vehicleId, 16, true);
        pNetGame->GetRakClient()->RPC(RPC_VehicleDestroyed, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        local = pNetGame->GetPlayerPool()->GetLocalPlayer();
        local->m_state.m_LastVehicle = 0xffff;
    }
}

// 0x0001edc0
void CVehiclePool::ProcessWaitingList()
{
    for (int i = 0; i < 100; ++i)
        if (m_bSpawnInfoActive[i] && pGame->IsModelLoaded(m_SpawnInfo[i].iVehicleType))
        {
            VEHICLE_SPAWN_INFO* entry = m_SpawnInfo + i;
            New(entry);
            if (entry->iVehicleType == 537)
            {
                ++entry->VehicleID;
                entry->iVehicleType = 569;
                New(entry);
                ++entry->VehicleID;
                New(entry);
                ++entry->VehicleID;
                New(entry);
            }
            if (entry->iVehicleType == 538)
            {
                ++entry->VehicleID;
                entry->iVehicleType = 570;
                New(entry);
                ++entry->VehicleID;
                New(entry);
                ++entry->VehicleID;
                New(entry);
            }
            m_bSpawnInfoActive[i] = 0;
        }
}

// 0x0001ee80
void CVehiclePool::Process()
{
    DWORD now = GetTickCount();
    int sent = 0;
    CLocalPlayer* local = pNetGame->GetPlayerPool()->GetLocalPlayer();
    for (WORD id = 0; id <= m_iLargestID; ++id)
    {
        if (id < 2000 && m_bVehicleSlotState[id] == 1)
        {
            CVehicle* vehicle = m_pVehicles[id];
            if (m_bIsActive[id])
            {
                if (m_bIsWasted[id] && (int)(now - m_dwDestroyTick[id]) > 15000)
                {
                    Delete(id);
                    continue;
                }
                if (vehicle->IsDriverLocalPlayer())
                    vehicle->SetInvulnerable(FALSE);
                else
                    vehicle->SetInvulnerable(TRUE);
                if (vehicle->GetHealth() == 0.0f)
                {
                    NotifyVehicleDeath(id);
                    if (!m_bIsWasted[id])
                    {
                        m_bIsWasted[id] = 1;
                        m_dwDestroyTick[id] = GetTickCount();
                    }
                    continue;
                }
                float distance = vehicle->GetDistanceFromLocalPlayerPed();
                if (vehicle->GetVehicleSubtype() != 4 && distance < 200.0f && vehicle->HasSunk())
                {
                    NotifyVehicleDeath(id);
                    continue;
                }
                if (!vehicle->IsATrainPart() && (!vehicle->IsTrailer() || !vehicle->GetTractor()) && sent < 3 && (int)(now - m_dwLastTick[id]) > 100)
                {
                    if (local->ProcessUnoccupiedSync(id, vehicle))
                    {
                        m_dwLastTick[id] = GetTickCount();
                        ++sent;
                    }
                }
                CNetGameSettings* settings = pNetGame->m_pSettings;
                if (!settings->m_bManualVehicleControl)
                {
                    if (vehicle->GetEngineState() == 0xffffffff)
                    {
                        if (vehicle->HasADriver())
                            vehicle->EnableEngine(TRUE);
                        else
                            vehicle->EnableEngine(FALSE);
                    }
                    else if (vehicle->GetEngineState() == 0)
                        vehicle->EnableEngine(FALSE);
                    else if (vehicle->GetEngineState() == 1)
                        vehicle->EnableEngine(TRUE);
                    if (vehicle->GetLightsState() == 0)
                        vehicle->EnableLights(0);
                    else if (vehicle->GetLightsState() == 1)
                        vehicle->EnableLights(1);
                }
                else
                {
                    if ((int)vehicle->GetEngineState() <= 0)
                        vehicle->EnableEngine(FALSE);
                    else
                        vehicle->EnableEngine(TRUE);
                    if ((int)vehicle->GetLightsState() <= 0)
                        vehicle->EnableLights(0);
                    else
                        vehicle->EnableLights(1);
                }
                if (vehicle->m_pVehicle != m_pGTAVehicles[id])
                    m_pGTAVehicles[id] = vehicle->m_pVehicle;
                vehicle->UpdateColor();
                vehicle->ProcessMarkers();
            }
        }
    }
}
