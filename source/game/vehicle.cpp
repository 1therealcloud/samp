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
const Scripting::OpcodeInfo g_vehicleCreateCommand = {0xa5, {0x69, 0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f600
const Scripting::OpcodeInfo g_vehicleDestroyCommand = {0xa6, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f614
const Scripting::OpcodeInfo g_vehicleRotationCommand = {0x175, {0x69, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f628
const Scripting::OpcodeInfo g_vehicleCreateMarkerCommand = {0x161, {0x69, 0x69, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f63c
const Scripting::OpcodeInfo g_vehicleDestroyMarkerCommand = {0x164, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f650
const Scripting::OpcodeInfo g_vehicleMarkerColorCommand = {0x165, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f664
const Scripting::OpcodeInfo g_vehicleMarkerModeCommand = {0x168, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f678
const Scripting::OpcodeInfo g_vehicleIsSunkCommand = {0x2bf, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f68c
extern const Scripting::OpcodeInfo g_vehicleWreckedCommand = {0x119, "i"};
// 0x0011f6a0
const Scripting::OpcodeInfo g_vehicleProofsCommand = {0x2ac, {0x69, 0x69, 0x69, 0x69, 0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6b4
const Scripting::OpcodeInfo g_vehicleWarpPedCommand = {0x362, {0x69, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6c8
const Scripting::OpcodeInfo g_vehicleCreateTrainCommand = {0x6d8, {0x69, 0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6dc
const Scripting::OpcodeInfo g_vehicleDestroyTrainCommand = {0x7bd, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f6f0
const Scripting::OpcodeInfo g_vehicleGasTankExplosionCommand = {0x9c4, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f704
extern const Scripting::OpcodeInfo g_vehicleLockedCommand = {0x519, "ii"};
// 0x0011f718
const Scripting::OpcodeInfo g_vehicleHydraulicsCommand = {0x7ff, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f72c
const Scripting::OpcodeInfo g_vehiclePaintjobCommand = {0x6ed, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f740
const Scripting::OpcodeInfo g_vehicleAddComponentCommand = {0x6e7, {0x69, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f754
const Scripting::OpcodeInfo g_vehicleComponentLoadedCommand = {0x6ea, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f768
const Scripting::OpcodeInfo g_vehicleRequestComponentCommand = {0x6e9, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f77c
const Scripting::OpcodeInfo g_vehicleRemoveComponentCommand = {0x6e8, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f790
const Scripting::OpcodeInfo g_vehicleDamageableCommand = {0x53f, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f7a4
const Scripting::OpcodeInfo g_vehicleChangeInteriorCommand = {0x840, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f7b8
const Scripting::OpcodeInfo g_vehicleAttachTrailerCommand = {0x893, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011f7cc
const Scripting::OpcodeInfo g_vehicleDetachTrailerCommand = {0x7ac, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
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
GameVehicle* g_vehicleTrainCursor = 0;
// 0x002abe68
DWORD g_vehicleLastCreatedHandle = 0;
// 0x002abe6c
DWORD dwNumVehicles = 0;
extern const Scripting::OpcodeInfo g_vehicleWreckedCommand;
extern const Scripting::OpcodeInfo g_vehicleLockedCommand;
extern DWORD g_vehicleDetachingTrailer;

// 0x000b6bd0
void CVehicle::ChangeInterior(int interior)
{
    if (GamePoolVehicleGetAt(m_nHandle))
        Scripting::ProcessCommand(&g_vehicleChangeInteriorCommand, m_nHandle, interior);
}

// 0x000b6c00
void CVehicle::ResetPointers()
{
    if (m_pGameVehicle)
    {
        m_pGameVehicle = GamePoolVehicleGetAt(m_nHandle);
        m_pGameEntity = m_pGameVehicle;
    }
}

// 0x000b6c20
BOOL CVehicle::HasDriver()
{
    if (m_pGameVehicle && GamePoolVehicleGetAt(m_nHandle) && m_pGameVehicle)
    {
        GamePed* driver = m_pGameVehicle->driver;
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
    if (m_pGameVehicle && GamePoolVehicleGetAt(m_nHandle) && m_pGameVehicle->vtable != 0x863c40)
    {
        if (enabled)
        {
            Scripting::ProcessCommand(&g_vehicleProofsCommand, m_nHandle, 1, 1, 1, 1, 1);
            Scripting::ProcessCommand(&g_vehicleDamageableCommand, m_nHandle, 0);
            m_dwInvulnerable = 1;
        }
        else
        {
            Scripting::ProcessCommand(&g_vehicleProofsCommand, m_nHandle, 0, 0, 0, 0, 0);
            Scripting::ProcessCommand(&g_vehicleDamageableCommand, m_nHandle, 1);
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
            Scripting::ProcessCommand(&g_vehicleLockedCommand, m_nHandle, 1);
        else
            Scripting::ProcessCommand(&g_vehicleLockedCommand, m_nHandle, 0);
    }
}

// 0x000b6db0
void CVehicle::SetBackendFlag428Bit5(BOOL enabled)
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
    if (m_pGameVehicle && GamePoolVehicleGetAt(m_nHandle))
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
    if (m_pGameVehicle && GamePoolVehicleGetAt(m_nHandle) && m_bColorChanged && !m_bInModShop)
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
    return Scripting::ProcessCommand(&g_vehicleIsSunkCommand, m_nHandle);
}

// 0x000b6f10
BOOL CVehicle::IsWrecked()
{
    if (!m_pGameVehicle)
        return FALSE;
    return Scripting::ProcessCommand(&g_vehicleWreckedCommand, m_nHandle);
}

// 0x000b6f30
BOOL CVehicle::DriverIsPlayerPed()
{
    if (m_pGameVehicle)
    {
        GamePed* ped = GameFindLocalPed();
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
        GamePed* ped = GameFindLocalPed();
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
    int model = ((CEntity*)this)->GetModelIndex();
    return model == 0x1b0 || model == 0x234 || model == 0x197 || model == 0x259;
}

// 0x000b7010
void CVehicle::SetBackendBytes1f6And514(BYTE value)
{
    if (m_pGameVehicle && GamePoolVehicleGetAt(m_nHandle))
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
    GameVehicle* vehicle = m_pGameVehicle;
    vehicle->vehicleFlags[5] = (BYTE)((vehicle->vehicleFlags[5] & 0x7f) | (enabled << 7));
}

// 0x000b70a0
BOOL CVehicle::SirenEnabled()
{
    return (BYTE)(m_pGameVehicle->vehicleFlags[5] & 0x80) == 0x80;
}

// 0x000b70c0
void CVehicle::SetBackendWord45c(WORD value)
{
    m_pGameVehicle->alarmState = value;
}

// 0x000b70e0
void CVehicle::SetLandingGearState(int state)
{
    if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 5)
    {
        GameVehicle* backend = m_pGameVehicle;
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
    GameVehicle* backend = m_pGameVehicle;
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
                Scripting::ProcessCommand(&g_vehicleDestroyMarkerCommand, m_dwMarker);
                m_dwMarker = 0;
            }
            Scripting::ProcessCommand(&g_vehicleCreateMarkerCommand, m_nHandle, 1, 3, &m_dwMarker);
            Scripting::ProcessCommand(&g_vehicleMarkerColorCommand, m_dwMarker, 0x3ee);
            Scripting::ProcessCommand(&g_vehicleMarkerModeCommand, m_dwMarker, 3);
            m_dwObjectiveMarker = 1;
        }
        return;
    }
    if (m_dwObjectiveMarker && m_dwMarker)
    {
        Scripting::ProcessCommand(&g_vehicleDestroyMarkerCommand, m_dwMarker);
        m_dwObjectiveMarker = 0;
        m_dwMarker = 0;
    }
    if (GetDistanceToLocalPlayer() < 200.0f && !IsOccupied())
    {
        if (!m_dwMarker)
        {
            Scripting::ProcessCommand(&g_vehicleCreateMarkerCommand, m_nHandle, 1, 2, &m_dwMarker);
            Scripting::ProcessCommand(&g_vehicleMarkerColorCommand, m_dwMarker, 0x3ec);
        }
        return;
    }
    if ((IsOccupied() || GetDistanceToLocalPlayer() >= 200.0f) && m_dwMarker)
    {
        Scripting::ProcessCommand(&g_vehicleDestroyMarkerCommand, m_dwMarker);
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
void CVehicle::SetBackendFloat94CAnd950(float first, float second)
{
    memcpy((BYTE*)m_pGameVehicle + 0x94c, &first, 4);
    memcpy((BYTE*)m_pGameVehicle + 0x950, &second, 4);
}

// 0x000b7400
float CVehicle::GetBackendFloat94C()
{
    return m_pGameVehicle->tankRotationX;
}

// 0x000b7410
float CVehicle::GetBackendFloat950()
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
        GameVehicle* backend = m_pGameVehicle;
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
        GameVehicle* backend = m_pGameVehicle;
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
        GameVehicle* backend = m_pGameVehicle;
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
    GameVehicle* backend = m_pGameVehicle;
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
        Scripting::ProcessCommand(&g_vehicleAttachTrailerCommand, trailer->m_nHandle, m_nHandle);
}

// 0x000b7770
void CVehicle::DetachTrailer()
{
    g_vehicleDetachingTrailer = 1;
    if (m_pTrailer && m_pTrailer->m_nHandle && GamePoolVehicleGetAt(m_pTrailer->m_nHandle) && m_pTrailer->m_pGameVehicle)
    {
        Scripting::ProcessCommand(&g_vehicleDetachTrailerCommand, m_pTrailer->m_nHandle, m_nHandle);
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
    GameVehicle* backend = m_pGameVehicle->trailer;
    if (backend && g_pNetGame)
    {
        CNetGamePools* pools = g_pNetGame->pools;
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
    GameVehicle* backend = m_pGameVehicle->tractor;
    if (backend && g_pNetGame)
    {
        CNetGamePools* pools = g_pNetGame->pools;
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
    if (!GamePoolVehicleGetAt(m_nHandle))
        return FALSE;
    short model = m_pGameVehicle->model;
    return model == 0x1b3 || model == 0x1c2 || model == 0x248 || model == 0x24f || model == 0x25e || model == 0x25f || model == 0x260 || model == 0x262 || model == 0x263;
}

// 0x000b7910
BOOL CVehicle::IsTowtruck()
{
    if (!m_pGameVehicle)
        return FALSE;
    if (!GamePoolVehicleGetAt(m_nHandle))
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
    if (!GamePoolVehicleGetAt(m_nHandle))
        return FALSE;
    short model = m_pGameVehicle->model;
    return model == 0x1b9 || model == 0x1d0 || model == 0x1d1 || model == 0x252 || model == 0x1f5 || model == 0x234;
}

// 0x000b7990
void CVehicle::EnableLights(BYTE enabled)
{
    if (m_pGameVehicle && GamePoolVehicleGetAt(m_nHandle))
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
BYTE CVehicle::GetBackendLightsDisabledFlag()
{
    if (!m_pGameVehicle)
        return 1;
    if (!GamePoolVehicleGetAt(m_nHandle))
        return 1;
    if ((m_pGameVehicle->lightFlags & 8))
        return 1;
    return 0;
}

// 0x000b7a20
void CVehicle::RemovePassengers()
{
    if (!m_pGameVehicle || !GamePoolVehicleGetAt(m_nHandle))
        return;
    const CMatrix* matrix = m_pGameVehicle->matrix;
    float x = matrix->position.x;
    float y = matrix->position.y;
    float z = matrix->position.z;
    if (m_pGameVehicle->driver)
    {
        int handle = GamePoolPedGetIndex(m_pGameVehicle->driver);
        Scripting::ProcessCommand(&g_vehicleWarpPedCommand, handle, (double)x, (double)y, (double)(z + 2.0f));
    }
    for (int offset = 0x464; offset < 0x480; offset += 4)
    {
        void* ped = *(void**)((BYTE*)m_pGameVehicle + offset);
        if (ped)
        {
            int handle = GamePoolPedGetIndex(ped);
            Scripting::ProcessCommand(&g_vehicleWarpPedCommand, handle, (double)x, (double)y, (double)(z + 2.0f));
        }
    }
}

// 0x000b7b00
BOOL CVehicle::AddComponent(WORD component)
{
    DWORD result;
    if (!m_pGameVehicle)
        return FALSE;
    if (!GamePoolVehicleGetAt(m_nHandle))
        return FALSE;
    if ((m_pGameVehicle ? GameGetVehicleSubtype(m_pGameVehicle) : 0) != 1)
        return FALSE;
    unsigned int model = component;
    if (!Scripting::ProcessCommand(&g_vehicleComponentLoadedCommand, model))
    {
        g_pGame->RequestModel(model, 2);
        g_pGame->LoadRequestedModels();
        Scripting::ProcessCommand(&g_vehicleRequestComponentCommand, model);
        for (int attempts = 20; attempts != 0; --attempts)
        {
            if (Scripting::ProcessCommand(&g_vehicleComponentLoadedCommand, model))
                break;
            Sleep(1);
        }
    }
    if (Scripting::ProcessCommand(&g_vehicleComponentLoadedCommand, model))
    {
        Scripting::ProcessCommand(&g_vehicleAddComponentCommand, m_nHandle, model, &result);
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
    if (!GamePoolVehicleGetAt(m_nHandle))
        goto unavailable;
    Scripting::ProcessCommand(&g_vehicleRemoveComponentCommand, m_nHandle, (unsigned int)component);
    return TRUE;
}

// 0x000b7c20
void CVehicle::SetPaintjob(BYTE paintjob)
{
    if (m_pGameVehicle && GamePoolVehicleGetAt(m_nHandle) && m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 1 && paintjob <= 3)
    {
        Scripting::ProcessCommand(&g_vehiclePaintjobCommand, m_nHandle, (unsigned int)paintjob);
    }
}

// 0x000b7c70
BOOL CVehicle::DoesExist()
{
    return GamePoolVehicleGetAt(m_nHandle) != 0;
}

// 0x000b7c80
void CVehicle::SetLicensePlateText(const char* text)
{
    strncpy(m_szLicensePlateText, text, 32);
}

// 0x000b7ca0
void CVehicle::SetRotation(float angle)
{
    if (GamePoolVehicleGetAt(m_nHandle))
        Scripting::ProcessCommand(&g_vehicleRotationCommand, m_nHandle, (double)angle);
}

// 0x000b7cd0
void CVehicle::ConstructLicensePlate()
{
    if (!m_pLicensePlateTexture)
    {
        const char* text = m_szLicensePlateText;
        if (strlen(text))
            m_pLicensePlateTexture = ((CLicensePlate*)g_devicePlateManager)->Create(text);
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
void CVehicle::SetField50(DWORD value)
{
    m_dwField50 = value;
}

// 0x000b7d50
DWORD CVehicle::GetField50()
{
    return m_dwField50;
}

// 0x000b7d60
void CVehicle::SetField54(DWORD value)
{
    m_dwField54 = value;
}

// 0x000b7d70
DWORD CVehicle::GetField54()
{
    return m_dwField54;
}

// 0x000b7d80
void CVehicle::CallBackend6a6ae0(DWORD first, DWORD second, DWORD third)
{
    if (m_pGameVehicle && GameGetVehicleSubtype(m_pGameVehicle) == 1)
    {
        GameVehicle* backend = m_pGameVehicle;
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
float CVehicle::GetBackendFloat648()
{
    return m_pGameVehicle && GamePoolVehicleGetAt(m_nHandle) ? m_pGameVehicle->bikeLean : 0.0f;
}

// 0x000b7e10
void CVehicle::SetBackendFloat64c(float speed)
{
    if (!m_pGameVehicle || !GamePoolVehicleGetAt(m_nHandle))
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
    if (m_pGameVehicle && GamePoolVehicleGetAt(m_nHandle))
        return m_pGameVehicle->maxPassengers;
    return 0;
}

// 0x000b7ea0
void CVehicle::SetWindowOpenFlag(BYTE window)
{
    if (m_pGameVehicle)
    {
        GameVehicle* backend = m_pGameVehicle;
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
        GameVehicle* backend = m_pGameVehicle;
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
        if (!g_pGame->IsModelAvailable(model))
        {
            g_pGame->RequestModel(model, 2);
            g_pGame->LoadRequestedModels();
            while (!g_pGame->IsModelAvailable(model))
                Sleep(0);
        }
        if (siren)
        {
            g_hookSirenOnce = 1;
            m_dwSiren = 1;
        }
        else
            m_dwSiren = 0;
        Scripting::ProcessCommand(&g_vehicleCreateCommand, model, (double)x, (double)y, (double)z, &handle);
        Scripting::ProcessCommand(&g_vehicleRotationCommand, handle, (double)rotation);
        Scripting::ProcessCommand(&g_vehicleGasTankExplosionCommand, handle, 0);
        Scripting::ProcessCommand(&g_vehicleHydraulicsCommand, handle, 0);
        Scripting::ProcessCommand(&g_vehicleDamageableCommand, handle, 0);
        m_pGameVehicle = GamePoolVehicleGetAt(handle);
        m_pGameEntity = m_pGameVehicle;
        m_nHandle = handle;
        if (!m_pGameVehicle)
        {
            g_pChat->AddDebugMessage("Warning: couldn't create vehicle type: %u", (unsigned int)model);
            return;
        }
        g_vehicleLastCreatedHandle = handle;
        m_pGameVehicle->doorsLocked = 0;
        m_pGameVehicle->dirtLevel = 0.0f;
        m_dwUnknown5c = 0;
        CMatrix matrix;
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
        g_pGame->RequestModel(0x21a, 2);
        g_pGame->RequestModel(0x23a, 2);
        g_pGame->RequestModel(0x219, 2);
        g_pGame->RequestModel(0x239, 2);
        g_pGame->RequestModel(0x1c1, 2);
        g_pGame->LoadRequestedModels();
        while (!g_pGame->IsModelAvailable(0x21a))
            Sleep(0);
        while (!g_pGame->IsModelAvailable(0x23a))
            Sleep(0);
        while (!g_pGame->IsModelAvailable(0x219))
            Sleep(0);
        while (!g_pGame->IsModelAvailable(0x239))
            Sleep(0);
        while (!g_pGame->IsModelAvailable(0x1c1))
            Sleep(0);
        Scripting::ProcessCommand(&g_vehicleCreateTrainCommand, model, (double)x, (double)y, (double)z, direction, &handle);
        m_pGameVehicle = GamePoolVehicleGetAt(handle);
        m_pGameEntity = m_pGameVehicle;
        m_nHandle = handle;
        g_vehicleLastCreatedHandle = handle;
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
            g_pChat->AddDebugMessage("Warning: bad train carriages");
            m_pGameEntity = 0;
            m_pGameVehicle = 0;
            g_vehicleTrainCursor = 0;
            return;
        }
        handle = GamePoolVehicleGetIndex(m_pGameVehicle);
        m_nHandle = handle;
        m_pGameEntity = m_pGameVehicle;
        g_vehicleLastCreatedHandle = handle;
        g_vehicleTrainCursor = m_pGameVehicle;
    }
    m_dwInvulnerable = 0;
    m_byteObjective = 0;
    m_dwObjectiveMarker = 0;
    m_dwMarker = 0;
    m_dwHasBeenDriven = 0;
    m_dwLastDrivenTime = GetTickCount();
    m_dwField50 = 0xffffffff;
    m_dwField54 = 0xffffffff;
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
    m_pGameVehicle = GamePoolVehicleGetAt(m_nHandle);
    if (m_pGameVehicle)
    {
        if (m_dwMarker)
        {
            Scripting::ProcessCommand(&g_vehicleDestroyMarkerCommand, m_dwMarker);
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
            Scripting::ProcessCommand(&g_vehicleDestroyCommand, m_nHandle);
            if (GameGetModelReferenceCount(modelSnapshot) == 0 && !m_dwKeepLoaded && g_pGame->CountBackendVehicleModelRecords() > 80 && g_pGame->IsModelAvailable(modelSnapshot))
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
            Scripting::ProcessCommand(&g_vehicleDestroyTrainCommand, m_nHandle);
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
    GameVehicle* initial = m_pGameVehicle;
    if (!enabled)
    {
        initial->vehicleFlags[0] &= 0xef;
        if (!m_pGameVehicle || GameGetVehicleSubtype(m_pGameVehicle) != 3 || !m_dwEngineOverride75)
            return;
        GameVehicle* current = m_pGameVehicle;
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
