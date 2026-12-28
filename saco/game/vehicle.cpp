#include "game/vehicle.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/entity.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/scripting.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/vehiclepool.h"

#include <string.h>
// 0x0011f5ec
const SCRIPT_COMMAND create_car = {0xa5, {0x69, 0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f600
const SCRIPT_COMMAND destroy_car = {0xa6, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f614
const SCRIPT_COMMAND set_car_z_angle = {0x175, {0x69, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f628
const SCRIPT_COMMAND tie_marker_to_car = {0x161, {0x69, 0x69, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f63c
const SCRIPT_COMMAND g_vehicleDestroyMarkerCommand = {0x164, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f650
const SCRIPT_COMMAND g_vehicleMarkerColorCommand = {0x165, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f664
const SCRIPT_COMMAND g_vehicleMarkerModeCommand = {0x168, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f678
const SCRIPT_COMMAND has_car_sunk = {0x2bf, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f68c
extern const SCRIPT_COMMAND is_car_wrecked = {0x119, "i"};
// 0x0011f6a0
const SCRIPT_COMMAND set_car_immunities = {0x2ac, {0x69, 0x69, 0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6b4
const SCRIPT_COMMAND g_vehicleWarpPedCommand = {0x362, {0x69, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6c8
const SCRIPT_COMMAND create_train = {0x6d8, {0x69, 0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6dc
const SCRIPT_COMMAND g_vehicleDestroyTrainCommand = {0x7bd, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6f0
const SCRIPT_COMMAND car_gas_tank_explosion = {0x9c4, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f704
extern const SCRIPT_COMMAND lock_car = {0x519, "ii"};
// 0x0011f718
const SCRIPT_COMMAND set_car_hydraulics = {0x7ff, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f72c
const SCRIPT_COMMAND change_car_skin = {0x6ed, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f740
const SCRIPT_COMMAND add_car_component = {0x6e7, {0x69, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f754
const SCRIPT_COMMAND is_component_available = {0x6ea, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f768
const SCRIPT_COMMAND request_car_component = {0x6e9, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f77c
const SCRIPT_COMMAND remove_component = {0x6e8, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f790
const SCRIPT_COMMAND toggle_car_tires_vulnerable = {0x53f, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f7a4
const SCRIPT_COMMAND link_vehicle_to_interior = {0x840, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f7b8
const SCRIPT_COMMAND put_trailer_on_cab = {0x893, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f7cc
const SCRIPT_COMMAND detach_trailer_from_cab = {0x7ac, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x00155404
GameEntityCollisionBackend g_entityCollisionBackend = (GameEntityCollisionBackend)0x419f00; // GTA SA virtual address.
// 0x00155408
void** g_entityCollisionContextSlot = (void**)0x9655cc; // GTA SA virtual address.
// 0x002abe58
BYTE g_gameLineSphereResult = 0;
// 0x002abe5c
void* g_entityCollisionSavedContext = 0;
// 0x002abe60
BYTE g_entityCollisionResult = 0;
// 0x002abe64
VEHICLE_TYPE* g_vehicleTrainCursor = 0;
// 0x002abe68
DWORD dwLastCreatedVehicleID = 0;
// 0x002abe6c
DWORD dwNumVehicles = 0;
WORD g_vehicleLastComponent = 0;
extern const SCRIPT_COMMAND is_car_wrecked;
extern const SCRIPT_COMMAND lock_car;
extern DWORD g_vehicleDetachingTrailer;

// 0x000b6bd0
void CVehicle::LinkToInterior(int interior)
{
    if (GamePool_Vehicle_GetAt(m_dwGTAId))
        ScriptCommand(&link_vehicle_to_interior, m_dwGTAId, interior);
}

// 0x000b6c00
void CVehicle::ResetPointers()
{
    if (m_pVehicle)
    {
        m_pVehicle = GamePool_Vehicle_GetAt(m_dwGTAId);
        m_pEntity = m_pVehicle;
    }
}

// 0x000b6c20
BOOL CVehicle::HasADriver()
{
    if (m_pVehicle && GamePool_Vehicle_GetAt(m_dwGTAId) && m_pVehicle)
    {
        PED_TYPE* driver = m_pVehicle->pDriver;
        if (driver && (driver->dwStateFlags & 0x100) && !driver->dwPedType)
            return TRUE;
    }
    return FALSE;
}

// 0x000b6c70
BOOL CVehicle::IsOccupied()
{
    if (m_pVehicle)
    {
        void** occupants = (void**)((BYTE*)m_pVehicle + 0x460);
        if (occupants[0] || occupants[1] || occupants[2] || occupants[3] || occupants[4] || occupants[5] || occupants[6] || occupants[7])
            return TRUE;
    }
    return FALSE;
}

// 0x000b6cd0
void CVehicle::SetInvulnerable(BOOL enabled)
{
    if (m_pVehicle && GamePool_Vehicle_GetAt(m_dwGTAId) && m_pVehicle->vtable != 0x863c40)
    {
        if (enabled)
        {
            ScriptCommand(&set_car_immunities, m_dwGTAId, 1, 1, 1, 1, 1);
            ScriptCommand(&toggle_car_tires_vulnerable, m_dwGTAId, 0);
            m_bIsInvulnerable = 1;
        }
        else
        {
            ScriptCommand(&set_car_immunities, m_dwGTAId, 0, 0, 0, 0, 0);
            ScriptCommand(&toggle_car_tires_vulnerable, m_dwGTAId, 1);
            m_bIsInvulnerable = 0;
        }
    }
}

// 0x000b6d70
void CVehicle::SetLockedState(BOOL locked)
{
    if (m_pVehicle)
    {
        if (locked)
            ScriptCommand(&lock_car, m_dwGTAId, 1);
        else
            ScriptCommand(&lock_car, m_dwGTAId, 0);
    }
}

// 0x000b6db0
void CVehicle::SetHandbrake(BOOL enabled)
{
    if (m_pVehicle)
    {
        if (!enabled)
            m_pVehicle->byteVehicleFlags[0] &= 0xdf;
        else
            m_pVehicle->byteVehicleFlags[0] |= 0x20;
    }
}

// 0x000b6de0
float CVehicle::GetHealth()
{
    return m_pVehicle ? m_pVehicle->fHealth : 0.0f;
}

// 0x000b6e00
void CVehicle::SetHealth(float health)
{
    if (m_pVehicle)
        m_pVehicle->fHealth = health;
}

// 0x000b6e20
void CVehicle::SetColor(int primary, int secondary)
{
    BYTE color = (BYTE)secondary;
    if (m_pVehicle && GamePool_Vehicle_GetAt(m_dwGTAId))
    {
        m_pVehicle->byteColor1 = (BYTE)primary;
        m_pVehicle->byteColor2 = color;
    }
    m_byteColor2 = color;
    m_byteColor1 = (BYTE)primary;
    m_bColorChanged = TRUE;
}

// 0x000b6e70
void CVehicle::UpdateColor()
{
    if (m_pVehicle && GamePool_Vehicle_GetAt(m_dwGTAId) && m_bColorChanged && !m_bInModShop)
    {
        if (m_byteColor1 != m_pVehicle->byteColor1 || m_byteColor2 != m_pVehicle->byteColor2)
        {
            m_pVehicle->byteColor1 = m_byteColor1;
            m_pVehicle->byteColor2 = m_byteColor2;
        }
    }
}

// 0x000b6ed0
int CVehicle::GetVehicleSubtype()
{
    return m_pVehicle ? GameGetVehicleSubtype(m_pVehicle) : 0;
}

// 0x000b6ef0
DWORD CVehicle::HasSunk()
{
    if (!m_pVehicle)
        return 0;
    return ScriptCommand(&has_car_sunk, m_dwGTAId);
}

// 0x000b6f10
BOOL CVehicle::IsWrecked()
{
    if (!m_pVehicle)
        return FALSE;
    return ScriptCommand(&is_car_wrecked, m_dwGTAId);
}

// 0x000b6f30
BOOL CVehicle::IsDriverLocalPlayer()
{
    if (m_pVehicle)
    {
        PED_TYPE* ped = GamePool_FindPlayerPed();
        if (m_pVehicle->pDriver == ped)
            return TRUE;
    }
    return FALSE;
}

// 0x000b6f60
BOOL CVehicle::HasPlayerPed()
{
    if (m_pVehicle)
    {
        PED_TYPE* ped = GamePool_FindPlayerPed();
        if (ped && (ped->dwStateFlags & 0x100) && m_pVehicle == ped->pVehicle)
            return TRUE;
    }
    return FALSE;
}

// 0x000b6fa0
BOOL CVehicle::IsATrainPart()
{
    if (m_pVehicle)
    {
        int model = m_pVehicle->nModelIndex;
        if (model == 0x21a || model == 0x23a || model == 0x219 || model == 0x239 || model == 0x1c1)
            return TRUE;
    }
    return FALSE;
}

// 0x000b6fe0
BOOL CVehicle::HasTurret()
{
    int model = GetModelIndex();
    return model == 0x1b0 || model == 0x234 || model == 0x197 || model == 0x259;
}

// 0x000b7010
void CVehicle::SetHornState(BYTE value)
{
    if (m_pVehicle && GamePool_Vehicle_GetAt(m_dwGTAId))
    {
        if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 4)
            return;
        if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 5)
            return;
        if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 3)
            return;
        m_pVehicle->byteHorn = value;
        m_pVehicle->byteHorn2 = value;
    }
}

// 0x000b7080
void CVehicle::SetSirenOn(int enabled)
{
    VEHICLE_TYPE* vehicle = m_pVehicle;
    vehicle->byteVehicleFlags[5] = (BYTE)((vehicle->byteVehicleFlags[5] & 0x7f) | (enabled << 7));
}

// 0x000b70a0
BOOL CVehicle::IsSirenOn()
{
    return (BYTE)(m_pVehicle->byteVehicleFlags[5] & 0x80) == 0x80;
}

// 0x000b70c0
void CVehicle::SetAlarmState(WORD value)
{
    m_pVehicle->wAlarmState = value;
}

// 0x000b70e0
void CVehicle::SetLandingGearState(int state)
{
    if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 5)
    {
        VEHICLE_TYPE* backend = m_pVehicle;
        float position = 0.0f;
        // clang-format off
        __asm {
            mov eax,backend
            mov edx,[eax + 0x9cc]
            mov position,edx
        }
        // clang-format on
        // Invalid state must not load/compare the float in x87.
        if (state == 1)
        {
            if (position == 0.0f)
            {
                // clang-format off
                __asm {
                    mov ecx,backend
                    mov edx,0x6cac20
                    call edx
                }
                // clang-format on
            }
        }
        else if (state == 0 && position == 1.0f)
        {
            // clang-format off
            __asm {
                mov ecx,backend
                mov edx,0x6cac70
                call edx
            }
            // clang-format on
        }
    }
}

// 0x000b7170
BOOL CVehicle::GetLandingGearState()
{
    if (!m_pVehicle)
        return FALSE;
    if (GameGetVehicleSubtype(m_pVehicle) != 5)
        return FALSE;
    VEHICLE_TYPE* backend = m_pVehicle;
    float position = 0.0f;
    // clang-format off
    __asm {
        mov eax,backend
        mov edx,[eax + 0x9cc]
        mov position,edx
    }
    // clang-format on
    if (position == 0.0f) return FALSE;
    return TRUE;
}

// Unreferenced in the original binary.
// 0x000b71d0
int GameVehicleStub000b71d0()
{
    return 0;
}

// 0x000b71e0
void CVehicle::SetHydraThrusters(DWORD value)
{
    if (m_pVehicle)
        m_pVehicle->dwHydraThrusters = value;
}

// 0x000b7200
DWORD CVehicle::GetHydraThrusters()
{
    return m_pVehicle ? m_pVehicle->dwHydraThrusters : 0;
}

// Raw wrapper views do not establish the full allocation extent.
// 0x000b7220
void CVehicle::ProcessMarkers()
{
    if (!m_pVehicle)
        return;
    if (m_byteObjectiveVehicle)
    {
        if (!m_dwObjectiveMarkerID)
        {
            if (m_dwMarkerID)
            {
                ScriptCommand(&g_vehicleDestroyMarkerCommand, m_dwMarkerID);
                m_dwMarkerID = 0;
            }
            ScriptCommand(&tie_marker_to_car, m_dwGTAId, 1, 3, &m_dwMarkerID);
            ScriptCommand(&g_vehicleMarkerColorCommand, m_dwMarkerID, 0x3ee);
            ScriptCommand(&g_vehicleMarkerModeCommand, m_dwMarkerID, 3);
            m_dwObjectiveMarkerID = 1;
        }
        return;
    }
    if (m_dwObjectiveMarkerID && m_dwMarkerID)
    {
        ScriptCommand(&g_vehicleDestroyMarkerCommand, m_dwMarkerID);
        m_dwObjectiveMarkerID = 0;
        m_dwMarkerID = 0;
    }
    if (GetDistanceFromLocalPlayerPed() < 200.0f && !IsOccupied())
    {
        if (!m_dwMarkerID)
        {
            ScriptCommand(&tie_marker_to_car, m_dwGTAId, 1, 2, &m_dwMarkerID);
            ScriptCommand(&g_vehicleMarkerColorCommand, m_dwMarkerID, 0x3ec);
        }
        return;
    }
    if ((IsOccupied() || GetDistanceFromLocalPlayerPed() >= 200.0f) && m_dwMarkerID)
    {
        ScriptCommand(&g_vehicleDestroyMarkerCommand, m_dwMarkerID);
        m_dwMarkerID = 0;
    }
}

// 0x000b7380
void CVehicle::SetDoorState(BOOL locked)
{
    if (locked)
    {
        m_pVehicle->dwDoorsLocked = 2;
        m_bIsLocked = 1;
    }
    else
    {
        m_pVehicle->dwDoorsLocked = 0;
        m_bIsLocked = 0;
    }
}

// 0x000b73b0
BOOL CVehicle::UpdateLastDrivenTime()
{
    if (m_pVehicle && m_pVehicle->pDriver)
    {
        m_bHasBeenDriven = 1;
        m_dwTimeSinceLastDriven = GetTickCount();
        return TRUE;
    }
    return FALSE;
}

// 0x000b73e0
void CVehicle::SetTankRot(float first, float second)
{
    memcpy((BYTE*)m_pVehicle + 0x94c, &first, 4);
    memcpy((BYTE*)m_pVehicle + 0x950, &second, 4);
}

// 0x000b7400
float CVehicle::GetTankRotX()
{
    return m_pVehicle->fTankRotX;
}

// 0x000b7410
float CVehicle::GetTankRotY()
{
    return m_pVehicle->fTankRotY;
}

// 0x000b7420
float CVehicle::GetTrainSpeed()
{
    if (!m_pVehicle)
        return 0.0f;
    DWORD speed = *(DWORD*)&m_pVehicle->fTrainSpeed;
    return *(float*)&speed;
}

// 0x000b7440
void CVehicle::SetTrainSpeed(float speed)
{
    // The native bounds checks allow unordered inputs.
    if (!(speed > 100.0f) && !(speed < -100.0f) && m_pVehicle)
        m_pVehicle->fTrainSpeed = speed;
}

// 0x000b7480
void CVehicle::SetWheelPopped(BYTE tires)
{
    if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 1)
    {
        if (tires & 1)
            m_pVehicle->bCarWheelPopped[3] = 1;
        else
            m_pVehicle->bCarWheelPopped[3] = 0;
        tires >>= 1;
        if (tires & 1)
            m_pVehicle->bCarWheelPopped[2] = 1;
        else
            m_pVehicle->bCarWheelPopped[2] = 0;
        tires >>= 1;
        if (tires & 1)
            m_pVehicle->bCarWheelPopped[1] = 1;
        else
            m_pVehicle->bCarWheelPopped[1] = 0;
        if (tires & 2)
            m_pVehicle->bCarWheelPopped[0] = 1;
        else
            m_pVehicle->bCarWheelPopped[0] = 0;
        return;
    }
    if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 2)
    {
        if (tires & 1)
            m_pVehicle->bBikeWheelPopped[1] = 1;
        else
            m_pVehicle->bBikeWheelPopped[1] = 0;
        if (tires & 2)
            m_pVehicle->bBikeWheelPopped[0] = 1;
        else
            m_pVehicle->bBikeWheelPopped[0] = 0;
    }
}

// 0x000b7570
BYTE CVehicle::GetWheelPopped()
{
    BYTE result = 0;
    if (!m_pVehicle)
        return 0;
    if (GameGetVehicleSubtype(m_pVehicle) == 1)
    {
        VEHICLE_TYPE* backend = m_pVehicle;
        if (backend->bCarWheelPopped[0])
            result = 1;
        result <<= 1;
        if (backend->bCarWheelPopped[1])
            result |= 1;
        result <<= 1;
        if (backend->bCarWheelPopped[2])
            result |= 1;
        result <<= 1;
        if (backend->bCarWheelPopped[3])
            result |= 1;
    }
    else if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 2)
    {
        VEHICLE_TYPE* backend = m_pVehicle;
        if (backend->bBikeWheelPopped[0])
            result = 1;
        result <<= 1;
        if (backend->bBikeWheelPopped[1])
            result |= 1;
    }
    return result;
}

// 0x000b7600
void CVehicle::UpdateDamage(DWORD panels, DWORD doors, BYTE lights)
{
    if (!m_pVehicle)
        return;
    if (GameGetVehicleSubtype(m_pVehicle) != 1)
    {
        if (!m_pVehicle || GameGetVehicleSubtype(m_pVehicle) != 5)
            return;
    }
    if (!panels && !doors && !lights && (m_pVehicle->dwPanelsDamage || m_pVehicle->dwDoorsDamage || m_pVehicle->dwLightsDamage))
    {
        VEHICLE_TYPE* backend = m_pVehicle;
        // clang-format off
        __asm { mov ecx,backend
            mov edx,0x6a3440
            call edx }
        // clang-format on
        return;
    }
    m_pVehicle->dwPanelsDamage = panels;
    m_pVehicle->dwDoorsDamage = doors;
    m_pVehicle->dwLightsDamage = lights;
    VEHICLE_TYPE* backend = m_pVehicle;
    // clang-format off
    __asm { mov ecx,backend
        mov edx,0x6b3e90
        call edx }
    // clang-format on
}

// 0x000b76c0
DWORD CVehicle::GetPanelsDamage()
{
    if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 1)
        return m_pVehicle->dwPanelsDamage;
    return 0;
}

// 0x000b76f0
DWORD CVehicle::GetDoorsDamage()
{
    if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 1)
        return m_pVehicle->dwDoorsDamage;
    return 0;
}

// 0x000b7720
BYTE CVehicle::GetLightsDamage()
{
    if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 1)
        return (BYTE)m_pVehicle->dwLightsDamage;
    return 0;
}

// 0x000b7750
void CVehicle::AttachTrailer()
{
    CVehicle* trailer = m_pTrailer;
    if (trailer)
        ScriptCommand(&put_trailer_on_cab, trailer->m_dwGTAId, m_dwGTAId);
}

// 0x000b7770
void CVehicle::DetachTrailer()
{
    g_vehicleDetachingTrailer = 1;
    if (m_pTrailer && m_pTrailer->m_dwGTAId && GamePool_Vehicle_GetAt(m_pTrailer->m_dwGTAId) && m_pTrailer->m_pVehicle)
    {
        ScriptCommand(&detach_trailer_from_cab, m_pTrailer->m_dwGTAId, m_dwGTAId);
    }
    g_vehicleDetachingTrailer = 0;
}

// 0x000b77c0
void CVehicle::SetTrailer(CVehicle* trailer)
{
    m_pTrailer = trailer;
}

// 0x000b77d0
CVehicle* CVehicle::GetTrailer()
{
    if (!m_pVehicle)
        return 0;
    VEHICLE_TYPE* backend = m_pVehicle->pTrailer;
    if (backend && pNetGame)
    {
        CNetGamePools* pools = pNetGame->m_pPools;
        CVehiclePool* pool = pools->m_pVehiclePool;
        WORD id = pool->FindIDFromGtaPtr(backend);
        if (id != 0xffff && pool->GetSlotState(id))
            return pool->GetAt(id);
    }
    return 0;
}

// 0x000b7830
CVehicle* CVehicle::GetTractor()
{
    if (!m_pVehicle)
        return 0;
    int subtype = GameGetVehicleSubtype(m_pVehicle);
    if (subtype == 2 || subtype == 4 || subtype == 7 || subtype == 6)
        return 0;
    VEHICLE_TYPE* backend = m_pVehicle->pTractor;
    if (backend && pNetGame)
    {
        CNetGamePools* pools = pNetGame->m_pPools;
        CVehiclePool* pool = pools->m_pVehiclePool;
        WORD id = pool->FindIDFromGtaPtr(backend);
        if (id != 0xffff && pool->GetSlotState(id))
            return pool->GetAt(id);
    }
    return 0;
}

// 0x000b78b0
BOOL CVehicle::IsTrailer()
{
    if (!m_pVehicle)
        return FALSE;
    if (!GamePool_Vehicle_GetAt(m_dwGTAId))
        return FALSE;
    WORD model = m_pVehicle->nModelIndex;
    return model == 0x1b3 || model == 0x1c2 || model == 0x248 || model == 0x24f || model == 0x25e || model == 0x25f || model == 0x260 || model == 0x262 || model == 0x263;
}

// 0x000b7910
BOOL CVehicle::IsTowtruck()
{
    if (!m_pVehicle)
        return FALSE;
    if (!GamePool_Vehicle_GetAt(m_dwGTAId))
        return FALSE;
    if (m_pVehicle->nModelIndex == 0x20d)
        return TRUE;
    return FALSE;
}

// 0x000b7940
BOOL CVehicle::IsRCVehicle()
{
    if (!m_pVehicle)
        return FALSE;
    if (!GamePool_Vehicle_GetAt(m_dwGTAId))
        return FALSE;
    WORD model = m_pVehicle->nModelIndex;
    return model == 0x1b9 || model == 0x1d0 || model == 0x1d1 || model == 0x252 || model == 0x1f5 || model == 0x234;
}

// 0x000b7990
void CVehicle::EnableLights(BYTE enabled)
{
    if (m_pVehicle && GamePool_Vehicle_GetAt(m_dwGTAId))
    {
        if (!enabled)
        {
            m_pVehicle->byteLightFlags |= 8;
            m_pVehicle->byteVehicleFlags[0] &= 0xbf;
        }
        else
        {
            m_pVehicle->byteLightFlags &= 0xf7;
            m_pVehicle->byteVehicleFlags[0] |= 0x40;
        }
    }
}

// 0x001181a0

// 0x000b79f0
BYTE CVehicle::GetLightsDisabledFlag()
{
    if (!m_pVehicle)
        return 1;
    if (!GamePool_Vehicle_GetAt(m_dwGTAId))
        return 1;
    if ((m_pVehicle->byteLightFlags & 8))
        return 1;
    return 0;
}

// 0x000b7a20
void CVehicle::RemoveEveryoneFromVehicle()
{
    if (!m_pVehicle || !GamePool_Vehicle_GetAt(m_dwGTAId))
        return;
    const MATRIX4X4* matrix = m_pVehicle->mat;
    float x = matrix->pos.X;
    float y = matrix->pos.Y;
    float z = matrix->pos.Z;
    if (m_pVehicle->pDriver)
    {
        int handle = GamePool_Ped_GetIndex(m_pVehicle->pDriver);
        ScriptCommand(&g_vehicleWarpPedCommand, handle, (double)x, (double)y, (double)(z + 2.0f));
    }
    for (int i = 0; i < 7; i++)
    {
        PED_TYPE* ped = m_pVehicle->pPassengers[i];
        if (ped)
        {
            int handle = GamePool_Ped_GetIndex(ped);
            ScriptCommand(&g_vehicleWarpPedCommand, handle, (double)x, (double)y, (double)(z + 2.0f));
        }
    }
}

// 0x000b7b00
BOOL CVehicle::AddComponent(WORD component)
{
    DWORD result;
    if (!m_pVehicle)
        return FALSE;
    if (!GamePool_Vehicle_GetAt(m_dwGTAId))
        return FALSE;
    if ((m_pVehicle ? GameGetVehicleSubtype(m_pVehicle) : 0) != 1)
        return FALSE;
    unsigned int model = component;
    g_vehicleLastComponent = component;
    if (!ScriptCommand(&is_component_available, model))
    {
        pGame->RequestModel(model, 2);
        pGame->LoadRequestedModels();
        ScriptCommand(&request_car_component, model);
        for (int attempts = 20; attempts != 0; --attempts)
        {
            if (ScriptCommand(&is_component_available, model))
                break;
            Sleep(1);
        }
    }
    if (ScriptCommand(&is_component_available, model))
    {
        ScriptCommand(&add_car_component, m_dwGTAId, model, &result);
        return TRUE;
    }
    return FALSE;
}

// 0x000b7be0
BOOL CVehicle::RemoveComponent(WORD component)
{
    if (!m_pVehicle)
    {
    unavailable:
        return FALSE;
    }
    if (!GamePool_Vehicle_GetAt(m_dwGTAId))
        goto unavailable;
    ScriptCommand(&remove_component, m_dwGTAId, (unsigned int)component);
    return TRUE;
}

// 0x000b7c20
void CVehicle::SetPaintjob(BYTE paintjob)
{
    if (m_pVehicle && GamePool_Vehicle_GetAt(m_dwGTAId) && m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 1 && paintjob <= 3)
    {
        ScriptCommand(&change_car_skin, m_dwGTAId, (unsigned int)paintjob);
    }
}

// 0x000b7c70
BOOL CVehicle::DoesExist()
{
    return GamePool_Vehicle_GetAt(m_dwGTAId) != 0;
}

// 0x000b7c80
void CVehicle::SetLicensePlateText(const char* text)
{
    strncpy(m_szLicensePlateText, text, 32);
}

// 0x000b7ca0
void CVehicle::SetRotation(float angle)
{
    if (GamePool_Vehicle_GetAt(m_dwGTAId))
        ScriptCommand(&set_car_z_angle, m_dwGTAId, (double)angle);
}

// 0x000b7cd0
void CVehicle::ConstructLicensePlate()
{
    if (!m_pLicensePlateTexture)
    {
        const char* text = m_szLicensePlateText;
        if (strlen(text))
            m_pLicensePlateTexture = g_devicePlateManager->Create(text);
    }
}

// 0x000b7d20
void CVehicle::ShutdownLicensePlate()
{
    IDirect3DTexture9** texture = &m_pLicensePlateTexture;
    if (*texture)
    {
        (*texture)->Release();
        *texture = 0;
    }
}

// 0x000b7d40
void CVehicle::SetEngineState(DWORD value)
{
    m_dwEngineState = value;
}

// 0x000b7d50
DWORD CVehicle::GetEngineState()
{
    return m_dwEngineState;
}

// 0x000b7d60
void CVehicle::SetLightsState(DWORD value)
{
    m_dwLightsState = value;
}

// 0x000b7d70
DWORD CVehicle::GetLightsState()
{
    return m_dwLightsState;
}

// 0x000b7d80
void CVehicle::OpenDoor(DWORD first, DWORD second, DWORD third)
{
    if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 1)
    {
        VEHICLE_TYPE* backend = m_pVehicle;
        int enable = 1;
        int mode = 0;
        // clang-format off
        __asm {
            push enable
            push third
            push first
            push second
            push mode
            mov ecx,backend
            mov ebx,0x6a6ae0
            call ebx
        }
        // clang-format on
    }
}

// 0x000b7de0
float CVehicle::GetBikeLean()
{
    return m_pVehicle && GamePool_Vehicle_GetAt(m_dwGTAId) ? m_pVehicle->fBikeLean : 0.0f;
}

// 0x000b7e10
void CVehicle::SetBikeLeanTarget(float speed)
{
    if (!m_pVehicle || !GamePool_Vehicle_GetAt(m_dwGTAId))
        return;
    if (!(speed > 1.0f) && !(speed < -1.0f))
        m_pVehicle->fBikeLeanTarget = speed;
}

// 0x000b7e60
BOOL CVehicle::HasSiren()
{
    return m_dwSiren != 0;
}

// 0x000b7e70
BYTE CVehicle::GetPassengersMax()
{
    if (m_pVehicle && GamePool_Vehicle_GetAt(m_dwGTAId))
        return m_pVehicle->byteMaxPassengers;
    return 0;
}

// 0x000b7ea0
void CVehicle::SetWindowOpenFlag(BYTE window)
{
    if (m_pVehicle)
    {
        VEHICLE_TYPE* backend = m_pVehicle;
        // clang-format off
        __asm {
            mov ecx,backend
            xor edx,edx
            mov dl,window
            push edx
            mov edx,0x6d3080
            call edx
        }
        // clang-format on
    }
}

// 0x000b7ed0
void CVehicle::ClearWindowOpenFlag(BYTE window)
{
    if (m_pVehicle)
    {
        VEHICLE_TYPE* backend = m_pVehicle;
        // clang-format off
        __asm {
            mov ecx,backend
            xor edx,edx
            mov dl,window
            push edx
            mov edx,0x6d30b0
            call edx
        }
        // clang-format on
    }
}

// 0x000b7f00
CVehicle::CVehicle(int model, float x, float y, float z, float rotation, DWORD keepLoaded, BOOL siren)
{
    DWORD handle = 0;
    m_pVehicle = 0;
    m_dwGTAId = 0;
    m_pTrailer = 0;
    if (model != 0x21a && model != 0x219 && model != 0x23a && model != 0x239 && model != 0x1c1)
    {
        if (!pGame->IsModelLoaded(model))
        {
            pGame->RequestModel(model, 2);
            pGame->LoadRequestedModels();
            while (!pGame->IsModelLoaded(model))
                Sleep(0);
        }
        if (siren)
        {
            g_hookSirenOnce = 1;
            m_dwSiren = 1;
        }
        else
            m_dwSiren = 0;
        ScriptCommand(&create_car, model, (double)x, (double)y, (double)z, &handle);
        ScriptCommand(&set_car_z_angle, handle, (double)rotation);
        ScriptCommand(&car_gas_tank_explosion, handle, 0);
        ScriptCommand(&set_car_hydraulics, handle, 0);
        ScriptCommand(&toggle_car_tires_vulnerable, handle, 0);
        m_pVehicle = GamePool_Vehicle_GetAt(handle);
        m_pEntity = m_pVehicle;
        m_dwGTAId = handle;
        if (!m_pVehicle)
        {
            pChatWindow->AddDebugMessage("Warning: couldn't create vehicle type: %u", (unsigned int)model);
            return;
        }
        dwLastCreatedVehicleID = handle;
        m_pVehicle->dwDoorsLocked = 0;
        m_pVehicle->fDirtLevel = 0.0f;
        m_dwUnknown5c = 0;
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        // Keep both paths on x87 through the final float store.
        matrix.pos.Z = (float)(GetVehicleSubtype() != 2 && GetVehicleSubtype() != 6 ? (double)(z + 0.25f) : (double)z);
        matrix.pos.X = x;
        matrix.pos.Y = y;
        SetMatrix(matrix);
        m_dwKeepLoaded = keepLoaded;
    }
    else if (model == 0x21a || model == 0x219 || model == 0x1c1)
    {
        if (model == 0x21a)
            model = 5;
        else if (model == 0x219)
            model = 3;
        else if (model == 0x1c1)
            model = 9;
        DWORD direction = 0;
        if (rotation > 180.0f)
            direction = 1;
        pGame->RequestModel(0x21a, 2);
        pGame->RequestModel(0x23a, 2);
        pGame->RequestModel(0x219, 2);
        pGame->RequestModel(0x239, 2);
        pGame->RequestModel(0x1c1, 2);
        pGame->LoadRequestedModels();
        while (!pGame->IsModelLoaded(0x21a))
            Sleep(0);
        while (!pGame->IsModelLoaded(0x23a))
            Sleep(0);
        while (!pGame->IsModelLoaded(0x219))
            Sleep(0);
        while (!pGame->IsModelLoaded(0x239))
            Sleep(0);
        while (!pGame->IsModelLoaded(0x1c1))
            Sleep(0);
        ScriptCommand(&create_train, model, (double)x, (double)y, (double)z, direction, &handle);
        m_pVehicle = GamePool_Vehicle_GetAt(handle);
        m_pEntity = m_pVehicle;
        m_dwGTAId = handle;
        dwLastCreatedVehicleID = handle;
        g_vehicleTrainCursor = m_pVehicle;
        GameRemoveDriverByState598(m_pVehicle);
    }
    else if (model == 0x23a || model == 0x239)
    {
        if (!g_vehicleTrainCursor)
        {
            m_pEntity = 0;
            m_pVehicle = 0;
            g_vehicleTrainCursor = 0;
            return;
        }
        m_pVehicle = g_vehicleTrainCursor->pNextCarriage;
        if (!m_pVehicle)
        {
            pChatWindow->AddDebugMessage("Warning: bad train carriages");
            m_pEntity = 0;
            m_pVehicle = 0;
            g_vehicleTrainCursor = 0;
            return;
        }
        handle = GamePool_Vehicle_GetIndex(m_pVehicle);
        m_dwGTAId = handle;
        m_pEntity = m_pVehicle;
        dwLastCreatedVehicleID = handle;
        g_vehicleTrainCursor = m_pVehicle;
    }
    m_bIsInvulnerable = 0;
    m_byteObjectiveVehicle = 0;
    m_dwObjectiveMarkerID = 0;
    m_dwMarkerID = 0;
    m_bHasBeenDriven = 0;
    m_dwTimeSinceLastDriven = GetTickCount();
    m_dwEngineState = 0xffffffff;
    m_dwLightsState = 0xffffffff;
    m_bIsLocked = 0;
    m_bColorChanged = FALSE;
    m_bInModShop = FALSE;
    m_dwEngineOverride75 = 0;
    m_pLicensePlateTexture = 0;
    memset(m_szLicensePlateText, 0, 33);
}

// 0x000b8420
CVehicle::~CVehicle()
{
    m_pVehicle = GamePool_Vehicle_GetAt(m_dwGTAId);
    if (m_pVehicle)
    {
        if (m_dwMarkerID)
        {
            ScriptCommand(&g_vehicleDestroyMarkerCommand, m_dwMarkerID);
            m_dwMarkerID = 0;
        }
        RemoveEveryoneFromVehicle();
        if (m_pTrailer)
        {
            DetachTrailer();
            m_pTrailer = 0;
        }
        if (m_pLicensePlateTexture)
        {
            m_pLicensePlateTexture->Release();
            m_pLicensePlateTexture = 0;
        }
        WORD model = m_pVehicle->nModelIndex;
        if (model != 0x21a && model != 0x219)
        {
            int modelSnapshot = model;
            ScriptCommand(&destroy_car, m_dwGTAId);
            if (GameGetModelReferenceCount(modelSnapshot) == 0 && !m_dwKeepLoaded && pGame->CountLoadedVehicleModels() > 80 && pGame->IsModelLoaded(modelSnapshot))
            {
                // clang-format off
                __asm {
                    push modelSnapshot
                    mov edx,0x4089a0
                    call edx
                    pop edx
                }
                // clang-format on
            }
        }
        else
            ScriptCommand(&g_vehicleDestroyTrainCommand, m_dwGTAId);
    }
}

// Preserve base qualification and virtual dispatch to an existing trailer.
// 0x000b8540
void CVehicle::Add()
{
    if (!CEntity::DoesExist())
    {
        CEntity::Add();
        CVehicle* trailer = GetTrailer();
        if (trailer)
            trailer->Add();
    }
}

// Trailer is removed before the qualified base vehicle removal.
// 0x000b8570
void CVehicle::Remove()
{
    if (CEntity::DoesExist())
    {
        CVehicle* trailer = GetTrailer();
        if (trailer)
            trailer->Remove();
        CEntity::Remove();
    }
}

// GTA SA backend: 0x004FCF40, ECX=original backend+138.
// GTA SA shared word 0x00B6B990 is saved only around that backend call.
// 0x000b85a0
void CVehicle::EnableEngine(BOOL enabled)
{
    if (!m_pVehicle)
        return;
    VEHICLE_TYPE* initial = m_pVehicle;
    if (!enabled)
    {
        initial->byteVehicleFlags[0] &= 0xef;
        if (!m_pVehicle || GameGetVehicleSubtype(m_pVehicle) != 3 || !m_dwEngineOverride75)
            return;
        VEHICLE_TYPE* current = m_pVehicle;
        if (current && current->fHealth > 0.0f)
        {
            DWORD saved = *(DWORD*)0xb6b990;
            // clang-format off
            __asm {
                mov eax,initial
                lea ecx,[eax+0x138]
                mov edx,0x4fcf40
                call edx
            }
            // clang-format on
            *(DWORD*)0xb6b990 = saved;
        }
        m_dwEngineOverride75 = 0;
    }
    else
    {
        initial->byteVehicleFlags[0] |= 0x10;
        if (m_pVehicle && GameGetVehicleSubtype(m_pVehicle) == 3 && HasADriver() && !IsDriverLocalPlayer())
            m_dwEngineOverride75 = 1;
    }
}
