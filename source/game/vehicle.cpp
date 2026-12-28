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
extern const SCRIPT_COMMAND is_car_wrecked;
extern const SCRIPT_COMMAND lock_car;
extern DWORD g_vehicleDetachingTrailer;

// 0x000b6bd0
void CVehicle::ChangeInterior(int interior)
{
    if (GamePool_Vehicle_GetAt(m_nHandle))
        ScriptCommand(&link_vehicle_to_interior, m_nHandle, interior);
}

// 0x000b6c00
void CVehicle::ResetPointers()
{
    if (m_pGameVehicle)
    {
        m_pGameVehicle = GamePool_Vehicle_GetAt(m_nHandle);
        m_pGameEntity = m_pGameVehicle;
    }
}

// 0x000b6c20
BOOL CVehicle::HasDriver()
{
    if (m_pGameVehicle && GamePool_Vehicle_GetAt(m_nHandle) && m_pGameVehicle)
    {
        PED_TYPE* driver = m_pGameVehicle->driver;
        if (driver && (driver->stateFlags & 0x100) && !driver->type)
            return TRUE;
    }
    return FALSE;
}

// 0x000b6c70
BOOL CVehicle::IsOccupied()
{
    if (m_pGameVehicle)
    {
        void** occupants = (void**)((BYTE*)m_pGameVehicle + 0x460);
        if (occupants[0] || occupants[1] || occupants[2] || occupants[3] || occupants[4] || occupants[5] || occupants[6] || occupants[7])
            return TRUE;
    }
    return FALSE;
}

// 0x000b6cd0
void CVehicle::SetInvulnerable(BOOL enabled)
{
    if (m_pGameVehicle && GamePool_Vehicle_GetAt(m_nHandle) && m_pGameVehicle->vtable != 0x863c40)
    {
        if (enabled)
        {
            ScriptCommand(&set_car_immunities, m_nHandle, 1, 1, 1, 1, 1);
            ScriptCommand(&toggle_car_tires_vulnerable, m_nHandle, 0);
            m_dwInvulnerable = 1;
        }
        else
        {
            ScriptCommand(&set_car_immunities, m_nHandle, 0, 0, 0, 0, 0);
            ScriptCommand(&toggle_car_tires_vulnerable, m_nHandle, 1);
            m_dwInvulnerable = 0;
        }
    }
}

// 0x000b6d70
void CVehicle::SetLocked(BOOL locked)
{
    if (m_pGameVehicle)
    {
        if (locked)
            ScriptCommand(&lock_car, m_nHandle, 1);
        else
            ScriptCommand(&lock_car, m_nHandle, 0);
    }
}

// 0x000b6db0
void CVehicle::SetHandbrake(BOOL enabled)
{
    if (m_pGameVehicle)
    {
        if (!enabled)
            m_pGameVehicle->vehicleFlags[0] &= 0xdf;
        else
            m_pGameVehicle->vehicleFlags[0] |= 0x20;
    }
}

// 0x000b6de0
float CVehicle::GetHealth()
{
    return m_pGameVehicle ? m_pGameVehicle->health : 0.0f;
}

// 0x000b6e00
void CVehicle::SetHealth(float health)
{
    if (m_pGameVehicle)
        m_pGameVehicle->health = health;
}

// 0x000b6e20
void CVehicle::SetColor(int primary, int secondary)
{
    BYTE color = (BYTE)secondary;
    if (m_pGameVehicle && GamePool_Vehicle_GetAt(m_nHandle))
    {
        m_pGameVehicle->color1 = (BYTE)primary;
        m_pGameVehicle->color2 = color;
    }
    m_nSecondaryColor = color;
    m_nPrimaryColor = (BYTE)primary;
    m_bColorChanged = TRUE;
}

// 0x000b6e70
void CVehicle::UpdateColor()
{
    if (m_pGameVehicle && GamePool_Vehicle_GetAt(m_nHandle) && m_bColorChanged && !m_bInModShop)
    {
        if (m_nPrimaryColor != m_pGameVehicle->color1 || m_nSecondaryColor != m_pGameVehicle->color2)
        {
            m_pGameVehicle->color1 = m_nPrimaryColor;
            m_pGameVehicle->color2 = m_nSecondaryColor;
        }
    }
}

// 0x000b6ed0
int CVehicle::GetSubtype()
{
    return m_pGameVehicle ? GameGetVehicleSubtype(m_pGameVehicle) : 0;
}

// 0x000b6ef0
DWORD CVehicle::IsSunk()
{
    if (!m_pGameVehicle)
        return 0;
    return ScriptCommand(&has_car_sunk, m_nHandle);
}

// 0x000b6f10
BOOL CVehicle::IsWrecked()
{
    if (!m_pGameVehicle)
        return FALSE;
    return ScriptCommand(&is_car_wrecked, m_nHandle);
}

// 0x000b6f30
BOOL CVehicle::DriverIsPlayerPed()
{
    if (m_pGameVehicle)
    {
        PED_TYPE* ped = GamePool_FindPlayerPed();
        if (m_pGameVehicle->driver == ped)
            return TRUE;
    }
    return FALSE;
}

// 0x000b6f60
BOOL CVehicle::HasPlayerPed()
{
    if (m_pGameVehicle)
    {
        PED_TYPE* ped = GamePool_FindPlayerPed();
        if (ped && (ped->stateFlags & 0x100) && m_pGameVehicle == ped->vehicle)
            return TRUE;
    }
    return FALSE;
}

// 0x000b6fa0
BOOL CVehicle::IsTrainPart()
{
    if (m_pGameVehicle)
    {
        int model = m_pGameVehicle->model;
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
void CVehicle::SetHorn(BYTE value)
{
    if (m_pGameVehicle && GamePool_Vehicle_GetAt(m_nHandle))
    {
        if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 4)
            return;
        if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 5)
            return;
        if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 3)
            return;
        m_pGameVehicle->horn = value;
        m_pGameVehicle->horn2 = value;
    }
}

// 0x000b7080
void CVehicle::EnableSiren(int enabled)
{
    VEHICLE_TYPE* vehicle = m_pGameVehicle;
    vehicle->vehicleFlags[5] = (BYTE)((vehicle->vehicleFlags[5] & 0x7f) | (enabled << 7));
}

// 0x000b70a0
BOOL CVehicle::SirenEnabled()
{
    return (BYTE)(m_pGameVehicle->vehicleFlags[5] & 0x80) == 0x80;
}

// 0x000b70c0
void CVehicle::SetAlarmState(WORD value)
{
    m_pGameVehicle->alarmState = value;
}

// 0x000b70e0
void CVehicle::SetLandingGearState(int state)
{
    if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 5)
    {
        VEHICLE_TYPE* backend = m_pGameVehicle;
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
    if (!m_pGameVehicle)
        return FALSE;
    if (GameGetVehicleSubtype(m_pGameVehicle) != 5)
        return FALSE;
    VEHICLE_TYPE* backend = m_pGameVehicle;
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
    if (m_pGameVehicle)
        m_pGameVehicle->hydraThrusters = value;
}

// 0x000b7200
DWORD CVehicle::GetHydraThrusters()
{
    return m_pGameVehicle ? m_pGameVehicle->hydraThrusters : 0;
}

// Raw wrapper views do not establish the full allocation extent.
// 0x000b7220
void CVehicle::ProcessMarkers()
{
    if (!m_pGameVehicle)
        return;
    if (m_byteObjective)
    {
        if (!m_dwObjectiveMarker)
        {
            if (m_dwMarker)
            {
                ScriptCommand(&g_vehicleDestroyMarkerCommand, m_dwMarker);
                m_dwMarker = 0;
            }
            ScriptCommand(&tie_marker_to_car, m_nHandle, 1, 3, &m_dwMarker);
            ScriptCommand(&g_vehicleMarkerColorCommand, m_dwMarker, 0x3ee);
            ScriptCommand(&g_vehicleMarkerModeCommand, m_dwMarker, 3);
            m_dwObjectiveMarker = 1;
        }
        return;
    }
    if (m_dwObjectiveMarker && m_dwMarker)
    {
        ScriptCommand(&g_vehicleDestroyMarkerCommand, m_dwMarker);
        m_dwObjectiveMarker = 0;
        m_dwMarker = 0;
    }
    if (GetDistanceToLocalPlayer() < 200.0f && !IsOccupied())
    {
        if (!m_dwMarker)
        {
            ScriptCommand(&tie_marker_to_car, m_nHandle, 1, 2, &m_dwMarker);
            ScriptCommand(&g_vehicleMarkerColorCommand, m_dwMarker, 0x3ec);
        }
        return;
    }
    if ((IsOccupied() || GetDistanceToLocalPlayer() >= 200.0f) && m_dwMarker)
    {
        ScriptCommand(&g_vehicleDestroyMarkerCommand, m_dwMarker);
        m_dwMarker = 0;
    }
}

// 0x000b7380
void CVehicle::Lock(BOOL locked)
{
    if (locked)
    {
        m_pGameVehicle->doorsLocked = 2;
        m_dwLocked = 1;
    }
    else
    {
        m_pGameVehicle->doorsLocked = 0;
        m_dwLocked = 0;
    }
}

// 0x000b73b0
BOOL CVehicle::UpdateLastDrivenTime()
{
    if (m_pGameVehicle && m_pGameVehicle->driver)
    {
        m_dwHasBeenDriven = 1;
        m_dwLastDrivenTime = GetTickCount();
        return TRUE;
    }
    return FALSE;
}

// 0x000b73e0
void CVehicle::SetTurretRotation(float first, float second)
{
    memcpy((BYTE*)m_pGameVehicle + 0x94c, &first, 4);
    memcpy((BYTE*)m_pGameVehicle + 0x950, &second, 4);
}

// 0x000b7400
float CVehicle::GetTurretRotationX()
{
    return m_pGameVehicle->tankRotationX;
}

// 0x000b7410
float CVehicle::GetTurretRotationY()
{
    return m_pGameVehicle->tankRotationY;
}

// 0x000b7420
float CVehicle::GetTrainSpeed()
{
    if (!m_pGameVehicle)
        return 0.0f;
    DWORD speed = *(DWORD*)&m_pGameVehicle->trainSpeed;
    return *(float*)&speed;
}

// 0x000b7440
void CVehicle::SetTrainSpeed(float speed)
{
    // The native bounds checks allow unordered inputs.
    if (!(speed > 100.0f) && !(speed < -100.0f) && m_pGameVehicle)
        m_pGameVehicle->trainSpeed = speed;
}

// 0x000b7480
void CVehicle::SetTires(BYTE tires)
{
    if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 1)
    {
        if (tires & 1)
            m_pGameVehicle->wheelPopped[3] = 1;
        else
            m_pGameVehicle->wheelPopped[3] = 0;
        tires >>= 1;
        if (tires & 1)
            m_pGameVehicle->wheelPopped[2] = 1;
        else
            m_pGameVehicle->wheelPopped[2] = 0;
        tires >>= 1;
        if (tires & 1)
            m_pGameVehicle->wheelPopped[1] = 1;
        else
            m_pGameVehicle->wheelPopped[1] = 0;
        if (tires & 2)
            m_pGameVehicle->wheelPopped[0] = 1;
        else
            m_pGameVehicle->wheelPopped[0] = 0;
        return;
    }
    if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 2)
    {
        if (tires & 1)
            m_pGameVehicle->bikeWheelPopped[1] = 1;
        else
            m_pGameVehicle->bikeWheelPopped[1] = 0;
        if (tires & 2)
            m_pGameVehicle->bikeWheelPopped[0] = 1;
        else
            m_pGameVehicle->bikeWheelPopped[0] = 0;
    }
}

// 0x000b7570
BYTE CVehicle::GetTires()
{
    BYTE result = 0;
    if (!m_pGameVehicle)
        return 0;
    if (GameGetVehicleSubtype(m_pGameVehicle) == 1)
    {
        VEHICLE_TYPE* backend = m_pGameVehicle;
        if (backend->wheelPopped[0])
            result = 1;
        result <<= 1;
        if (backend->wheelPopped[1])
            result |= 1;
        result <<= 1;
        if (backend->wheelPopped[2])
            result |= 1;
        result <<= 1;
        if (backend->wheelPopped[3])
            result |= 1;
    }
    else if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 2)
    {
        VEHICLE_TYPE* backend = m_pGameVehicle;
        if (backend->bikeWheelPopped[0])
            result = 1;
        result <<= 1;
        if (backend->bikeWheelPopped[1])
            result |= 1;
    }
    return result;
}

// 0x000b7600
void CVehicle::UpdateDamage(DWORD panels, DWORD doors, BYTE lights)
{
    if (!m_pGameVehicle)
        return;
    if (GameGetVehicleSubtype(m_pGameVehicle) != 1)
    {
        if (!m_pGameVehicle || GameGetVehicleSubtype(m_pGameVehicle) != 5)
            return;
    }
    if (!panels && !doors && !lights && (m_pGameVehicle->panelsDamage || m_pGameVehicle->doorsDamage || m_pGameVehicle->lightsDamage))
    {
        VEHICLE_TYPE* backend = m_pGameVehicle;
        // clang-format off
        __asm { mov ecx,backend
            mov edx,0x6a3440
            call edx }
        // clang-format on
        return;
    }
    m_pGameVehicle->panelsDamage = panels;
    m_pGameVehicle->doorsDamage = doors;
    m_pGameVehicle->lightsDamage = lights;
    VEHICLE_TYPE* backend = m_pGameVehicle;
    // clang-format off
    __asm { mov ecx,backend
        mov edx,0x6b3e90
        call edx }
    // clang-format on
}

// 0x000b76c0
DWORD CVehicle::GetPanelsDamage()
{
    if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 1)
        return m_pGameVehicle->panelsDamage;
    return 0;
}

// 0x000b76f0
DWORD CVehicle::GetDoorsDamage()
{
    if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 1)
        return m_pGameVehicle->doorsDamage;
    return 0;
}

// 0x000b7720
BYTE CVehicle::GetLightsDamage()
{
    if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 1)
        return (BYTE)m_pGameVehicle->lightsDamage;
    return 0;
}

// 0x000b7750
void CVehicle::AttachTrailer()
{
    CVehicle* trailer = m_pTrailer;
    if (trailer)
        ScriptCommand(&put_trailer_on_cab, trailer->m_nHandle, m_nHandle);
}

// 0x000b7770
void CVehicle::DetachTrailer()
{
    g_vehicleDetachingTrailer = 1;
    if (m_pTrailer && m_pTrailer->m_nHandle && GamePool_Vehicle_GetAt(m_pTrailer->m_nHandle) && m_pTrailer->m_pGameVehicle)
    {
        ScriptCommand(&detach_trailer_from_cab, m_pTrailer->m_nHandle, m_nHandle);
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
    if (!m_pGameVehicle)
        return 0;
    VEHICLE_TYPE* backend = m_pGameVehicle->trailer;
    if (backend && pNetGame)
    {
        CNetGamePools* pools = pNetGame->pools;
        CVehiclePool* pool = pools->vehicles;
        WORD id = pool->Find(backend);
        if (id != 0xffff && pool->DoesExist(id))
            return pool->Get(id);
    }
    return 0;
}

// 0x000b7830
CVehicle* CVehicle::GetTractor()
{
    if (!m_pGameVehicle)
        return 0;
    int subtype = GameGetVehicleSubtype(m_pGameVehicle);
    if (subtype == 2 || subtype == 4 || subtype == 7 || subtype == 6)
        return 0;
    VEHICLE_TYPE* backend = m_pGameVehicle->tractor;
    if (backend && pNetGame)
    {
        CNetGamePools* pools = pNetGame->pools;
        CVehiclePool* pool = pools->vehicles;
        WORD id = pool->Find(backend);
        if (id != 0xffff && pool->DoesExist(id))
            return pool->Get(id);
    }
    return 0;
}

// 0x000b78b0
BOOL CVehicle::IsTrailer()
{
    if (!m_pGameVehicle)
        return FALSE;
    if (!GamePool_Vehicle_GetAt(m_nHandle))
        return FALSE;
    short model = m_pGameVehicle->model;
    return model == 0x1b3 || model == 0x1c2 || model == 0x248 || model == 0x24f || model == 0x25e || model == 0x25f || model == 0x260 || model == 0x262 || model == 0x263;
}

// 0x000b7910
BOOL CVehicle::IsTowtruck()
{
    if (!m_pGameVehicle)
        return FALSE;
    if (!GamePool_Vehicle_GetAt(m_nHandle))
        return FALSE;
    if (m_pGameVehicle->model == 0x20d)
        return TRUE;
    return FALSE;
}

// 0x000b7940
BOOL CVehicle::IsRC()
{
    if (!m_pGameVehicle)
        return FALSE;
    if (!GamePool_Vehicle_GetAt(m_nHandle))
        return FALSE;
    short model = m_pGameVehicle->model;
    return model == 0x1b9 || model == 0x1d0 || model == 0x1d1 || model == 0x252 || model == 0x1f5 || model == 0x234;
}

// 0x000b7990
void CVehicle::EnableLights(BYTE enabled)
{
    if (m_pGameVehicle && GamePool_Vehicle_GetAt(m_nHandle))
    {
        if (!enabled)
        {
            m_pGameVehicle->lightFlags |= 8;
            m_pGameVehicle->vehicleFlags[0] &= 0xbf;
        }
        else
        {
            m_pGameVehicle->lightFlags &= 0xf7;
            m_pGameVehicle->vehicleFlags[0] |= 0x40;
        }
    }
}

// 0x001181a0

// 0x000b79f0
BYTE CVehicle::GetLightsDisabledFlag()
{
    if (!m_pGameVehicle)
        return 1;
    if (!GamePool_Vehicle_GetAt(m_nHandle))
        return 1;
    if ((m_pGameVehicle->lightFlags & 8))
        return 1;
    return 0;
}

// 0x000b7a20
void CVehicle::RemovePassengers()
{
    if (!m_pGameVehicle || !GamePool_Vehicle_GetAt(m_nHandle))
        return;
    const MATRIX4X4* matrix = m_pGameVehicle->matrix;
    float x = matrix->position.x;
    float y = matrix->position.y;
    float z = matrix->position.z;
    if (m_pGameVehicle->driver)
    {
        int handle = GamePool_Ped_GetIndex(m_pGameVehicle->driver);
        ScriptCommand(&g_vehicleWarpPedCommand, handle, (double)x, (double)y, (double)(z + 2.0f));
    }
    for (int i = 0; i < 7; i++)
    {
        PED_TYPE* ped = m_pGameVehicle->passengers[i];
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
    if (!m_pGameVehicle)
        return FALSE;
    if (!GamePool_Vehicle_GetAt(m_nHandle))
        return FALSE;
    if ((m_pGameVehicle ? GameGetVehicleSubtype(m_pGameVehicle) : 0) != 1)
        return FALSE;
    unsigned int model = component;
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
        ScriptCommand(&add_car_component, m_nHandle, model, &result);
        return TRUE;
    }
    return FALSE;
}

// 0x000b7be0
BOOL CVehicle::RemoveComponent(WORD component)
{
    if (!m_pGameVehicle)
    {
    unavailable:
        return FALSE;
    }
    if (!GamePool_Vehicle_GetAt(m_nHandle))
        goto unavailable;
    ScriptCommand(&remove_component, m_nHandle, (unsigned int)component);
    return TRUE;
}

// 0x000b7c20
void CVehicle::SetPaintjob(BYTE paintjob)
{
    if (m_pGameVehicle && GamePool_Vehicle_GetAt(m_nHandle) && m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 1 && paintjob <= 3)
    {
        ScriptCommand(&change_car_skin, m_nHandle, (unsigned int)paintjob);
    }
}

// 0x000b7c70
BOOL CVehicle::DoesExist()
{
    return GamePool_Vehicle_GetAt(m_nHandle) != 0;
}

// 0x000b7c80
void CVehicle::SetLicensePlateText(const char* text)
{
    strncpy(m_szLicensePlateText, text, 32);
}

// 0x000b7ca0
void CVehicle::SetRotation(float angle)
{
    if (GamePool_Vehicle_GetAt(m_nHandle))
        ScriptCommand(&set_car_z_angle, m_nHandle, (double)angle);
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
    if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 1)
    {
        VEHICLE_TYPE* backend = m_pGameVehicle;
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
    return m_pGameVehicle && GamePool_Vehicle_GetAt(m_nHandle) ? m_pGameVehicle->bikeLean : 0.0f;
}

// 0x000b7e10
void CVehicle::SetBikeLeanTarget(float speed)
{
    if (!m_pGameVehicle || !GamePool_Vehicle_GetAt(m_nHandle))
        return;
    if (!(speed > 1.0f) && !(speed < -1.0f))
        m_pGameVehicle->bikeLeanTarget = speed;
}

// 0x000b7e60
BOOL CVehicle::HasSiren()
{
    return m_dwSiren != 0;
}

// 0x000b7e70
BYTE CVehicle::GetMaxPassengers()
{
    if (m_pGameVehicle && GamePool_Vehicle_GetAt(m_nHandle))
        return m_pGameVehicle->maxPassengers;
    return 0;
}

// 0x000b7ea0
void CVehicle::SetWindowOpenFlag(BYTE window)
{
    if (m_pGameVehicle)
    {
        VEHICLE_TYPE* backend = m_pGameVehicle;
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
    if (m_pGameVehicle)
    {
        VEHICLE_TYPE* backend = m_pGameVehicle;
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
    m_pGameVehicle = 0;
    m_nHandle = 0;
    m_pTrailer = 0;
    if (model != 0x21a && model != 0x219 && model != 0x23a && model != 0x239 && model != 0x1c1)
    {
        if (!pGame->IsModelAvailable(model))
        {
            pGame->RequestModel(model, 2);
            pGame->LoadRequestedModels();
            while (!pGame->IsModelAvailable(model))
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
        m_pGameVehicle = GamePool_Vehicle_GetAt(handle);
        m_pGameEntity = m_pGameVehicle;
        m_nHandle = handle;
        if (!m_pGameVehicle)
        {
            pChatWindow->AddDebugMessage("Warning: couldn't create vehicle type: %u", (unsigned int)model);
            return;
        }
        dwLastCreatedVehicleID = handle;
        m_pGameVehicle->doorsLocked = 0;
        m_pGameVehicle->dirtLevel = 0.0f;
        m_dwUnknown5c = 0;
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        // Keep both paths on x87 through the final float store.
        matrix.position.z = (float)(GetSubtype() != 2 && GetSubtype() != 6 ? (double)(z + 0.25f) : (double)z);
        matrix.position.x = x;
        matrix.position.y = y;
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
        while (!pGame->IsModelAvailable(0x21a))
            Sleep(0);
        while (!pGame->IsModelAvailable(0x23a))
            Sleep(0);
        while (!pGame->IsModelAvailable(0x219))
            Sleep(0);
        while (!pGame->IsModelAvailable(0x239))
            Sleep(0);
        while (!pGame->IsModelAvailable(0x1c1))
            Sleep(0);
        ScriptCommand(&create_train, model, (double)x, (double)y, (double)z, direction, &handle);
        m_pGameVehicle = GamePool_Vehicle_GetAt(handle);
        m_pGameEntity = m_pGameVehicle;
        m_nHandle = handle;
        dwLastCreatedVehicleID = handle;
        g_vehicleTrainCursor = m_pGameVehicle;
        GameRemoveDriverByState598(m_pGameVehicle);
    }
    else if (model == 0x23a || model == 0x239)
    {
        if (!g_vehicleTrainCursor)
        {
            m_pGameEntity = 0;
            m_pGameVehicle = 0;
            g_vehicleTrainCursor = 0;
            return;
        }
        m_pGameVehicle = g_vehicleTrainCursor->nextCarriage;
        if (!m_pGameVehicle)
        {
            pChatWindow->AddDebugMessage("Warning: bad train carriages");
            m_pGameEntity = 0;
            m_pGameVehicle = 0;
            g_vehicleTrainCursor = 0;
            return;
        }
        handle = GamePool_Vehicle_GetIndex(m_pGameVehicle);
        m_nHandle = handle;
        m_pGameEntity = m_pGameVehicle;
        dwLastCreatedVehicleID = handle;
        g_vehicleTrainCursor = m_pGameVehicle;
    }
    m_dwInvulnerable = 0;
    m_byteObjective = 0;
    m_dwObjectiveMarker = 0;
    m_dwMarker = 0;
    m_dwHasBeenDriven = 0;
    m_dwLastDrivenTime = GetTickCount();
    m_dwEngineState = 0xffffffff;
    m_dwLightsState = 0xffffffff;
    m_dwLocked = 0;
    m_bColorChanged = FALSE;
    m_bInModShop = FALSE;
    m_dwEngineOverride75 = 0;
    m_pLicensePlateTexture = 0;
    memset(m_szLicensePlateText, 0, 33);
}

// 0x000b8420
CVehicle::~CVehicle()
{
    m_pGameVehicle = GamePool_Vehicle_GetAt(m_nHandle);
    if (m_pGameVehicle)
    {
        if (m_dwMarker)
        {
            ScriptCommand(&g_vehicleDestroyMarkerCommand, m_dwMarker);
            m_dwMarker = 0;
        }
        RemovePassengers();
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
        short model = m_pGameVehicle->model;
        if (model != 0x21a && model != 0x219)
        {
            int modelSnapshot = model;
            ScriptCommand(&destroy_car, m_nHandle);
            if (GameGetModelReferenceCount(modelSnapshot) == 0 && !m_dwKeepLoaded && pGame->CountLoadedVehicleModels() > 80 && pGame->IsModelAvailable(modelSnapshot))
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
            ScriptCommand(&g_vehicleDestroyTrainCommand, m_nHandle);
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
    if (!m_pGameVehicle)
        return;
    VEHICLE_TYPE* initial = m_pGameVehicle;
    if (!enabled)
    {
        initial->vehicleFlags[0] &= 0xef;
        if (!m_pGameVehicle || GameGetVehicleSubtype(m_pGameVehicle) != 3 || !m_dwEngineOverride75)
            return;
        VEHICLE_TYPE* current = m_pGameVehicle;
        if (current && current->health > 0.0f)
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
        initial->vehicleFlags[0] |= 0x10;
        if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 3 && HasDriver() && !DriverIsPlayerPed())
            m_dwEngineOverride75 = 1;
    }
}
