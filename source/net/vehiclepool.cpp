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

#include <BitStream.h>
#include <RakClientInterface.h>

#include <string.h>
#if defined(MATCHING)
// asm takes these by address
#undef g_objectScaleLowerBound
extern const float g_objectScaleLowerBound;
#undef g_vehicleMarkerDistance
extern const float g_vehicleMarkerDistance;
#endif
#if !defined(MATCHING)
// 0x0011851c
const int g_vehiclePoolDestroyRpc = 136;
#endif

// 0x0001e470
void CVehiclePool::UpdateLargestId()
{
    int largest = 0;
    for (int i = 0; i < 2000; i++)
        if (m_bNotEmpty[i])
            largest = i;
    m_nLargestId = largest;
}
// 0x0001e4d0
CVehiclePool::CVehiclePool()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    for (int i = 0; i < 2000; i++)
    {
        m_bNotEmpty[i] = FALSE;
        m_pObjects[i] = 0;
        m_pGameObjects[i] = 0;
        lastTick[i] = tick();
    }
    memset(queueActive, 0, sizeof(queueActive));
    m_nLargestId = 0;
    licensePlatesReady = 1;
}
// 0x0001e540
BOOL CVehiclePool::Delete(WORD id)
{
    if (id >= 2000 || !m_bNotEmpty[id] || !m_pObjects[id])
        return FALSE;
    m_pObjects[id]->ShutdownLicensePlate();
    CVehicle* vehicle = m_pObjects[id];
    m_bNotEmpty[id] = FALSE;
    delete vehicle;
    m_pObjects[id] = 0;
    m_pGameObjects[id] = 0;
    UpdateLargestId();
    return TRUE;
}

// 0x0001e5c0
void CVehiclePool::ChangeInterior(WORD id, int interior)
{
    if (m_bNotEmpty[id])
        m_pObjects[id]->ChangeInterior(interior);
}

// 0x0001e5f0
void CVehiclePool::AssignSpecialParams(WORD id, BYTE objective, BYTE locked)
{
    if (id >= 2000 || !m_bNotEmpty[id])
        return;
    CVehicle* vehicle = m_pObjects[id];
    if (!vehicle || !stateBD14[id])
        return;
    if (objective)
    {
        vehicle->m_byteObjective = 1;
        vehicle->m_dwObjectiveMarker = 0;
    }
    vehicle->Lock(locked);
}

// 0x0001e650
WORD CVehiclePool::Find(void* gameObject)
{
    for (int i = 1; i <= m_nLargestId; i++)
        if (gameObject == m_pGameObjects[i])
            return (WORD)i;
    return 0xffff;
}

// 0x0001e680
DWORD CVehiclePool::GetRef(int id)
{
    return m_pGameObjects[id] ? GamePoolVehicleGetIndex(m_pGameObjects[id]) : 0xffff;
}

// 0x0001e6a0
DWORD CVehiclePool::GetRef(void* backend)
{
    return backend ? GamePoolVehicleGetIndex(backend) : 0xffff;
}

// 0x0001e6c0
int CVehiclePool::FindNearestToLocalPlayer()
{
    float leastDistance = 10000.0f;
    float thisDistance;
    WORD closest = 0xffff;

    WORD x = 0;
    while (x <= m_nLargestId)
    {
        if (DoesExist(x) && stateBD14[x])
        {
            thisDistance = m_pObjects[x]->GetDistanceToLocalPlayer();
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
    while (id <= m_nLargestId)
    {
        if (m_bNotEmpty[id] && stateBD14[id])
        {
            thisDistance = m_pObjects[id]->GetDistanceToPoint(x, y, z);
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
void CVehiclePool::Queue(const VehiclePoolQueueEntry* entry)
{
    int slot = 0;
    do
    {
        if (!queueActive[slot])
            break;
    }
    while (++slot != 100);
    if (slot == 100)
    {
        g_pChat->AddDebugMessage("All vehicle waiting slots are consumed!");
        return;
    }
    queueActive[slot] = 1;
    queue[slot] = *entry;
}

// 0x0001e830
void CVehiclePool::ConstructLicensePlates()
{
    BYTE* state = (BYTE*)this;
    if (!*(DWORD*)(state + 0x17894))
        return;
    if (g_devicePlateManager && !((CLicensePlate*)g_devicePlateManager)->defaultTexture)
    {
        IDirect3DTexture9* created = ((CLicensePlate*)g_devicePlateManager)->Create("XYZSR998");
        ((CLicensePlate*)g_devicePlateManager)->defaultTexture = created;
    }
    DWORD counter = 0;
    if ((int)(WORD)counter <= m_nLargestId)
    {
        do
        {
            WORD slot = (WORD)counter;
            if (*(DWORD*)(state + 0x3074 + slot * 4))
                (*(CVehicle**)(state + 0x1134 + slot * 4))->ConstructLicensePlate();
        }
        while ((int)(WORD)++counter <= m_nLargestId);
    }
}

// 0x0001e8a0
void CVehiclePool::ShutdownLicensePlates()
{
    BYTE* state = (BYTE*)this;
    DWORD counter = 0;
    if ((int)(WORD)counter <= m_nLargestId)
    {
        do
        {
            WORD slot = (WORD)counter;
            if (*(DWORD*)(state + 0x3074 + slot * 4))
                (*(CVehicle**)(state + 0x1134 + slot * 4))->ShutdownLicensePlate();
        }
        while ((int)(WORD)++counter <= m_nLargestId);
    }
}
// 0x0001e8e0
bool CVehiclePool::TestCollisionShapes(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second)
{
    for (int index = 0; index <= m_nLargestId; index++)
    {
        if (!m_bNotEmpty[index])
            continue;
        CVehicle* vehicle = m_pObjects[index];
        if (!vehicle || !vehicle->CEntity::DoesExist())
            continue;
        if (!(vehicle->GetDistanceToCamera() < g_objectStreamingNearDistance) || vehicle->IsIgnored())
            continue;
        if (vehicle->TestCollisionShapes(first, second, 1))
            return true;
    }
    return false;
}

// 0x0001e970
WORD CVehiclePool::FindInLine(DWORD unused, const CVector* origin, const CVector* end)
{
    BYTE collision[52];
    void* entity = 0;
    GameProcessLineOfSightRaw(origin, end, collision, &entity, 0, 1, 0, 0, 0, 0, 0, 0);
    if (!entity)
        return 0xffff;
    return Find(entity);
}

#if defined(MATCHING)
// 0x0001e9f0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) WORD CVehiclePool::FindInRay(float maxCameraDistance, const CVector* origin, const CVector* end, DWORD rayWord)
{
    // clang-format off
    __asm {
        sub esp, 0x38
        push ebx
        mov ebx, dword ptr [esp + 0x44]
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [ebx + 4]
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [ebx + 8]
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x34], edx
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 8]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [ecx]
        push edi
        mov dword ptr [esp + 0x20], eax
        mov eax, 0xffff
        xor edi, edi
        test edx, edx
        mov dword ptr [esp + 8], ecx
        mov dword ptr [esp + 0x50], 0x47c35000
        mov dword ptr [esp + 0x48], eax
        jl L1eb12
        push ebp
        push esi
        lea ebp, [ecx + 0x1134]
        mov edi, edi
    L1ea60:
        mov eax, dword ptr [ebp + 0x1f40]
        test eax, eax
        je L1eaf9
        mov esi, dword ptr [ebp]
        test esi, esi
        je L1eaf9
        mov ecx, esi
        call CEntity::DoesExist
        test eax, eax
        je L1eaf9
        mov ecx, esi
        call CEntity::GetDistanceToCamera
        fcomp dword ptr [esp + 0x4c]
        fnstsw ax
        test ah, 5
        jp L1eaf9
        mov ecx, esi
        call CVehicle::HasPlayerPed
        test eax, eax
        jne L1eaf9
        lea eax, [esp + 0x14]
        push eax
        mov ecx, esi
        call CEntity::GetBoundCentre
        mov edx, dword ptr [esi + 0x40]
        push 1
        push 0x3f800000
        lea ecx, [esp + 0x1c]
        push ecx
        push edx
        lea eax, [esp + 0x30]
        push eax
        lea ecx, [esp + 0x48]
        push ecx
        call GameTestEntityLineSphere
        test al, al
        je L1eaf9
        mov edx, dword ptr [ebx + 8]
        mov eax, dword ptr [ebx + 4]
        mov ecx, dword ptr [ebx]
        push edx
        push eax
        push ecx
        mov ecx, esi
        call CEntity::GetDistanceToPoint
        fcom dword ptr [esp + 0x58]
        fnstsw ax
        test ah, 5
        jp L1eaf7
        fstp dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x50], edi
        jmp L1eaf9
    L1eaf7:
        fstp st(0)
    L1eaf9:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx]
        inc edi
        add ebp, 4
        cmp edi, eax
        jle L1ea60
        mov ax, word ptr [esp + 0x50]
        pop esi
        pop ebp
    L1eb12:
        pop edi
        pop ebx
        add esp, 0x38
        ret 0x10
    }
    // clang-format on
}
#else
// 0x0001e9f0
WORD CVehiclePool::FindInRay(float maxCameraDistance, const CVector* origin, const CVector* end, DWORD rayWord)
{
    struct RayPoint
    {
        CVector point;
        DWORD word;
    };
    RayPoint from = {*origin, rayWord}, to = {*end, rayWord};
    WORD selected = 0xffff;
    float closest = 100000.0f;
    for (int i = 0; i <= m_nLargestId; ++i)
    {
        if (!m_bNotEmpty[i])
            continue;
        CVehicle* vehicle = m_pObjects[i];
        if (!vehicle || !vehicle->CEntity::DoesExist())
            continue;
        BYTE nearer;
        // clang-format off
        __asm {
            mov ecx,vehicle
            call CEntity::GetDistanceToCamera
            fcomp maxCameraDistance
            fnstsw ax
            test ah,5
            setnp nearer
        }
        // clang-format on
        if (!nearer || vehicle->HasPlayerPed()) continue;
        CVector centre;
        vehicle->GetBoundCentre(&centre);
        if (!GameTestEntityLineSphere(&from.point, &to.point, vehicle->m_pGameEntity, &centre, 1.0f, 1))
            continue;
        // clang-format off
        __asm {
            mov eax,origin
            push dword ptr [eax+8]
            push dword ptr [eax+4]
            push dword ptr [eax]
            mov ecx,vehicle
            call CEntity::GetDistanceToPoint
            fcom closest
            fnstsw ax
            test ah,5
            jp vehicle_ray_not_closer
            fstp closest
            mov nearer,1
            jmp vehicle_ray_distance_done
        vehicle_ray_not_closer:
            fstp st(0)
            mov nearer,0
        vehicle_ray_distance_done:
        }
        // clang-format on
        if (nearer) selected = (WORD)i;
    }
    return selected;
}
#endif

// 0x0001eb20
CVehiclePool::~CVehiclePool()
{
    for (WORD id = 0; id < 2000; id++)
        Delete(id);
}

// 0x0001eb40
BOOL CVehiclePool::Create(const VehiclePoolQueueEntry* entry)
{
    if (m_pObjects[entry->id])
    {
        g_pChat->AddDebugMessage("Warning: vehicle %u was not deleted", (unsigned)entry->id);
        Delete(entry->id);
    }
    m_pObjects[entry->id] = g_pGame->CreateVehicle(entry->model, entry->position.x, entry->position.y, entry->position.z, entry->rotation, entry->siren);
    if (m_pObjects[entry->id])
    {
        if (entry->primaryColor != -1 || entry->secondaryColor != -1)
            m_pObjects[entry->id]->SetColor(entry->primaryColor, entry->secondaryColor);
        m_pObjects[entry->id]->SetHealth(entry->health);
        m_pGameObjects[entry->id] = m_pObjects[entry->id]->m_pGameVehicle;
        m_bNotEmpty[entry->id] = TRUE;
        BYTE* state = (BYTE*)this;
        *(float*)(state + 0x11ad4 + entry->id * 12) = entry->position.x;
        *(float*)(state + 0x11ad8 + entry->id * 12) = entry->position.y;
        *(float*)(state + 0x11adc + entry->id * 12) = entry->position.z;
        if (entry->interior > 0 && m_bNotEmpty[entry->id])
            m_pObjects[entry->id]->ChangeInterior(entry->interior);
        if (entry->panels || entry->doors || entry->lights)
            m_pObjects[entry->id]->UpdateDamage(entry->panels, entry->doors, entry->lights);
        m_pObjects[entry->id]->SetTires(entry->tires);
        stateBD14[entry->id] = 1;
        *(DWORD*)(state + 0xdc54 + entry->id * 4) = 0;
        *(DWORD*)(state + 0xfb94 + entry->id * 4) = 0;
        UpdateLargestId();
        return TRUE;
    }
    return FALSE;
}

// 0x0001ecf0
void CVehiclePool::SendDestroyNotification(WORD id)
{
    CLocalPlayer* local = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalPlayer();
    if (local->m_state.lastVehicle == id)
    {
        RakNet::BitStream stream;
        WORD vehicleId = id;
        stream.WriteBits((const BYTE*)&vehicleId, 16, true);
        (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC((int*)&g_vehiclePoolDestroyRpc, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        local = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalPlayer();
        local->m_state.lastVehicle = 0xffff;
    }
}

// 0x0001edc0
void CVehiclePool::ProcessWaitingList()
{
    for (int i = 0; i < 100; ++i)
        if (queueActive[i] && g_pGame->IsModelAvailable(queue[i].model))
        {
            VehiclePoolQueueEntry* entry = queue + i;
            Create(entry);
            if (entry->model == 537)
            {
                ++entry->id;
                entry->model = 569;
                Create(entry);
                ++entry->id;
                Create(entry);
                ++entry->id;
                Create(entry);
            }
            if (entry->model == 538)
            {
                ++entry->id;
                entry->model = 570;
                Create(entry);
                ++entry->id;
                Create(entry);
                ++entry->id;
                Create(entry);
            }
            queueActive[i] = 0;
        }
}

#if defined(MATCHING)
// 0x0001ee80
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CVehiclePool::Process()
{
    // clang-format off
    __asm {
        sub esp, 0x10
        push ebx
        push ebp
        push edi
        mov edi, ecx
        call dword ptr [GetTickCount]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [g_pNetGame]
        mov ecx, dword ptr [eax + 0x3de]
        mov edx, dword ptr [ecx + 8]
        mov eax, dword ptr [edx + 0x1e]
        xor ebx, ebx
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [edi]
        xor ebp, ebp
        cmp eax, ebx
        mov dword ptr [esp + 0xc], ebx
        jl L1f0ba
        push esi
        _emit 0x8d
        _emit 0x9b
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00 // lea ebx, [ebx]
    L1eec0:
        cmp bp, 0x7d0
        jae L1f0ab
        cmp dword ptr [edi + ebx*4 + 0x3074], 1
        jne L1f0ab
        mov eax, dword ptr [edi + ebx*4 + 0xbd14]
        test eax, eax
        mov esi, dword ptr [edi + ebx*4 + 0x1134]
        je L1f0ab
        mov eax, dword ptr [edi + ebx*4 + 0xdc54]
        test eax, eax
        je L1ef1a
        mov ecx, dword ptr [esp + 0x14]
        sub ecx, dword ptr [edi + ebx*4 + 0xfb94]
        cmp ecx, 0x3a98
        jle L1ef1a
        push ebp
        mov ecx, edi
        call CVehiclePool::Delete
        jmp L1f0ab
    L1ef1a:
        mov ecx, esi
        call CVehicle::DriverIsPlayerPed
        test eax, eax
        mov ecx, esi
        je L1ef2b
        push 0
        jmp L1ef2d
    L1ef2b:
        push 1
    L1ef2d:
        call CVehicle::SetInvulnerable
        mov ecx, esi
        call CVehicle::GetHealth
        fld dword ptr [g_objectScaleLowerBound]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L1ef7c
        push ebp
        mov ecx, edi
        call CVehiclePool::SendDestroyNotification
        mov eax, dword ptr [edi + ebx*4 + 0xdc54]
        test eax, eax
        jne L1f0ab
        mov dword ptr [edi + ebx*4 + 0xdc54], 1
        call dword ptr [GetTickCount]
        mov dword ptr [edi + ebx*4 + 0xfb94], eax
        jmp L1f0ab
    L1ef7c:
        mov ecx, esi
        call CEntity::GetDistanceToLocalPlayer
        fstp dword ptr [esp + 0x18]
        mov ecx, esi
        call CVehicle::GetSubtype
        cmp eax, 4
        je L1efbc
        fld dword ptr [esp + 0x18]
        fcomp dword ptr [g_vehicleMarkerDistance]
        fnstsw ax
        test ah, 5
        jp L1efbc
        mov ecx, esi
        call CVehicle::IsSunk
        test eax, eax
        je L1efbc
        push ebp
        mov ecx, edi
        call CVehiclePool::SendDestroyNotification
        jmp L1f0ab
    L1efbc:
        mov ecx, esi
        call CVehicle::IsTrainPart
        test eax, eax
        jne L1f014
        mov ecx, esi
        call CVehicle::IsTrailer
        test eax, eax
        je L1efdd
        mov ecx, esi
        call CVehicle::GetTractor
        test eax, eax
        jne L1f014
    L1efdd:
        cmp dword ptr [esp + 0x10], 3
        jge L1f014
        mov edx, dword ptr [esp + 0x14]
        sub edx, dword ptr [edi + ebx*4 + 0x9dd4]
        cmp edx, 0x64
        jle L1f014
        mov ecx, dword ptr [esp + 0x1c]
        push esi
        push ebp
        call CLocalPlayer::ProcessUnoccupiedSync
        test al, al
        je L1f014
        call dword ptr [GetTickCount]
        mov dword ptr [edi + ebx*4 + 0x9dd4], eax
        inc dword ptr [esp + 0x10]
    L1f014:
        mov eax, dword ptr [g_pNetGame]
        mov ecx, dword ptr [eax + 0x3d5]
        mov al, byte ptr [ecx + 0x2b]
        test al, al
        mov ecx, esi
        jne L1f0c1
        call CVehicle::GetField50
        cmp eax, -1
        mov ecx, esi
        jne L1f046
        call CVehicle::HasDriver
        test eax, eax
        mov ecx, esi
        jne L1f060
        push eax
        jmp L1f062
    L1f046:
        call CVehicle::GetField50
        test eax, eax
        mov ecx, esi
        jne L1f054
        push eax
        jmp L1f062
    L1f054:
        call CVehicle::GetField50
        cmp eax, 1
        jne L1f067
        mov ecx, esi
    L1f060:
        push 1
    L1f062:
        call CVehicle::EnableEngine
    L1f067:
        mov ecx, esi
        call CVehicle::GetField54
        test eax, eax
        mov ecx, esi
        jne L1f077
        push eax
        jmp L1f085
    L1f077:
        call CVehicle::GetField54
        cmp eax, 1
        jne L1f08a
    L1f081:
        push 1
    L1f083:
        mov ecx, esi
    L1f085:
        call CVehicle::EnableLights
    L1f08a:
        mov eax, dword ptr [esi + 0x4c]
        cmp eax, dword ptr [edi + ebx*4 + 0x4fb4]
        je L1f09d
        mov dword ptr [edi + ebx*4 + 0x4fb4], eax
    L1f09d:
        mov ecx, esi
        call CVehicle::UpdateColor
        mov ecx, esi
        call CVehicle::ProcessMarkers
    L1f0ab:
        mov eax, dword ptr [edi]
        inc ebp
        movzx ebx, bp
        cmp ebx, eax
        jle L1eec0
        pop esi
    L1f0ba:
        pop edi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    L1f0c1:
        call CVehicle::GetField50
        test eax, eax
        mov ecx, esi
        jg L1f0d0
        push 0
        jmp L1f0d2
    L1f0d0:
        push 1
    L1f0d2:
        call CVehicle::EnableEngine
        mov ecx, esi
        call CVehicle::GetField54
        test eax, eax
        jg L1f081
        push 0
        jmp L1f083
    }
    // clang-format on
}
#else
// 0x0001ee80
void CVehiclePool::Process()
{
    DWORD now = GetTickCount();
    CLocalPlayer* local = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalPlayer();
    int sent = 0;
    if (m_nLargestId < 0)
        return;
    WORD id = 0;
    do
    {
        if (id < 2000 && m_bNotEmpty[id] == 1)
        {
            CVehicle* vehicle = m_pObjects[id];
            if (stateBD14[id])
            {
                BYTE* state = (BYTE*)this;
                if (*(DWORD*)(state + 0xdc54 + id * 4) && (int)(now - *(DWORD*)(state + 0xfb94 + id * 4)) > 15000)
                {
                    Delete(id);
                    goto next_vehicle;
                }
                vehicle->SetInvulnerable(vehicle->DriverIsPlayerPed() ? FALSE : TRUE);
                int destroyed = 0;
                // clang-format off
                __asm {
                    mov ecx,vehicle
                    call CVehicle::GetHealth
                    fld dword ptr [g_objectScaleLowerBound]
                    fucompp
                    fnstsw ax
                    test ah,44h
                    jp health_not_zero
                    mov destroyed,1
                health_not_zero:
                }
                // clang-format on
                if (destroyed)
                {
                    SendDestroyNotification(id);
                    if (!*(DWORD*)(state + 0xdc54 + id * 4))
                    {
                        *(DWORD*)(state + 0xdc54 + id * 4) = 1;
                        *(DWORD*)(state + 0xfb94 + id * 4) = GetTickCount();
                    }
                    goto next_vehicle;
                }
                volatile float distance = vehicle->GetDistanceToLocalPlayer();
                if (vehicle->GetSubtype() != 4 && distance < g_vehicleMarkerDistance && vehicle->IsSunk())
                {
                    SendDestroyNotification(id);
                    goto next_vehicle;
                }
                if (!vehicle->HasPlayerPed() && (!vehicle->IsTrailer() || !vehicle->GetTractor()) && sent < 3 && (int)(now - lastTick[id]) > 100)
                {
                    if (local->ProcessUnoccupiedSync(id, vehicle))
                    {
                        lastTick[id] = GetTickCount();
                        ++sent;
                    }
                }
                BYTE* settings = *(BYTE**)((BYTE*)g_pNetGame + 0x3d5);
                if (settings[0x2b])
                {
                    vehicle->EnableEngine((int)vehicle->GetField50() > 0);
                    vehicle->EnableLights((BYTE)((int)vehicle->GetField54() > 0));
                }
                else
                {
                    if (vehicle->GetField50() == 0xffffffff)
                        vehicle->EnableEngine(vehicle->HasDriver() ? TRUE : FALSE);
                    else if (vehicle->GetField50() == 0)
                        vehicle->EnableEngine(FALSE);
                    else if (vehicle->GetField50() == 1)
                        vehicle->EnableEngine(TRUE);
                    if (vehicle->GetField54() == 0)
                        vehicle->EnableLights(0);
                    else if (vehicle->GetField54() == 1)
                        vehicle->EnableLights(1);
                }
                if (vehicle->m_pGameVehicle != m_pGameObjects[id])
                    m_pGameObjects[id] = vehicle->m_pGameVehicle;
                vehicle->UpdateColor();
                vehicle->ProcessMarkers();
            }
        }
    next_vehicle:
        ++id;
    }
    while ((int)id <= m_nLargestId);
}
#endif
