#include "main.h"
#include "events.h"

#include "game/patches.h"
#include "game/playerped.h"
#include "game/vehicle.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <static_assert.h>

// 0x00156980
CPlayerPed* pDriverPed = 0;
// 0x00156984
DWORD g_unused156984 = 0;
// 0x00156988
DWORD dwParams[4] = {0};
// 0x00156998
BOOL IsDriving = 0;
// 0x0015699c
void* ScmInst = 0;

// 0x00001aa0
void ProcessIncommingEvent(WORD player, DWORD eventType, WORD vehicle, DWORD param2, DWORD param3)
{
    if (!pNetGame || g_localSkipInitialState)
        return;
    CNetGamePools* pools = pNetGame->m_pPools;
    CVehiclePool* vehicles = pools->m_pVehiclePool;
    CPlayerPool* players = pools->m_pPlayerPool;
    if (!players || !vehicles)
        return;
    CVehicle* car;
    switch (eventType)
    {
        case 1:
            car = vehicles->GetAt(vehicle);
            if (car)
                car->SetPaintjob((BYTE)param2);
            break;
        case 2:
            car = vehicles->GetAt(vehicle);
            if (car)
                car->AddComponent((WORD)param2);
            break;
        case 3:
            car = vehicles->GetAt(vehicle);
            if (car)
                car->SetColor((int)param2, (int)param3);
            break;
        case 4:
            if (player <= 1004)
            {
                CRemotePlayer* remote = players->GetAt(player);
                CLocalPlayer* local = players->GetLocalPlayer();
                car = vehicles->GetAt(vehicle);
                if (!car || !remote || !local)
                    return;
                CPlayerPed* localPed = local->m_state.m_pPlayerPed;
                CPlayerPed* remotePed = remote->GetPlayerPed();
                if (!localPed || !remotePed)
                    return;
                if (!remotePed->IsInVehicle() || !localPed->IsInVehicle() || remotePed->IsAPassenger() || !localPed->IsAPassenger())
                    return;
                DWORD remoteRef = remotePed->GetCurrentVehicleID();
                if (remoteRef != localPed->GetCurrentVehicleID())
                    return;
                CVehicle* remoteVehicle = remote->m_state.m_pCurrentVehicle;
                if (param2)
                {
                    if (remoteVehicle)
                        remoteVehicle->LinkToInterior(param3);
                    localPed->SetInterior((BYTE)param3, FALSE);
                    localPed->TogglePlayerControllable(FALSE);
                }
                else
                {
                    if (remoteVehicle)
                        remoteVehicle->LinkToInterior(0);
                    localPed->SetInterior(0, FALSE);
                    localPed->TogglePlayerControllable(TRUE);
                }
            }
            break;
    }
}
#pragma pack(push, 1)
struct ScmPoolsView
{
    BYTE unknown00[0xc];
    CVehiclePool* vehicles;
};
struct ScmNetGameView
{
    BYTE unknown00[0x3de];
    ScmPoolsView* pools;
};
#pragma pack(pop)
STATIC_ASSERT(offsetof(ScmNetGameView, pools) == 0x3de);
// 0x00001d10
void ProcessOutgoingEvent(DWORD vehicleHandle, DWORD param2, DWORD param3, DWORD eventType)
{
    if (!pNetGame)
        return;

    int id;
    CVehicle* vehicle;
    CVehiclePool* pool = ((ScmNetGameView*)pNetGame)->pools->vehicles;
    RakNet::BitStream stream;

    switch (eventType)
    {
    case 1:
        id = pool->FindIDFromGtaPtr(GamePool_Vehicle_GetAt((int)vehicleHandle));
        if (id != 0xffff)
        {
            stream.Write(id);
            stream.Write(param2);
            stream.Write(param3);
            stream.Write(eventType);
            pNetGame->GetRakClient()->RPC(RPC_ScmEvent, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        }
        break;

    case 2:
        id = pool->FindIDFromGtaPtr(GamePool_Vehicle_GetAt((int)vehicleHandle));
        if (id != 0xffff)
        {
            stream.Write(id);
            stream.Write(param2);
            stream.Write(param3);
            stream.Write(eventType);
            pNetGame->GetRakClient()->RPC(RPC_ScmEvent, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        }
        break;

    case 3:
        id = pool->FindIDFromGtaPtr(GamePool_Vehicle_GetAt((int)vehicleHandle));
        if (id != 0xffff)
        {
            stream.Write(id);
            stream.Write(param2);
            stream.Write(param3);
            stream.Write(eventType);
            pNetGame->GetRakClient()->RPC(RPC_ScmEvent, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
            vehicle = pool->GetAt(id);
            if (vehicle)
                vehicle->SetColor((int)param2, (int)param3);
        }
        break;

    case 4:
        id = pool->FindIDFromGtaPtr(GamePool_Vehicle_GetAt((int)vehicleHandle));
        vehicle = pool->GetAt(id);
        if (id != 0xffff)
        {
            stream.Write(id);
            stream.Write(param2);
            stream.Write(param3);
            stream.Write(eventType);
            pNetGame->GetRakClient()->RPC(RPC_ScmEvent, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
            if (vehicle && vehicle->m_pVehicle)
            {
                if (param2)
                {
                    vehicle->m_bInModShop = TRUE;
                }
                else
                {
                    vehicle->SetColor(vehicle->m_pVehicle->byteColor1, vehicle->m_pVehicle->byteColor2);
                    vehicle->m_bInModShop = FALSE;
                }
            }
        }
        break;
    }
}

// 0x000020c0
__declspec(naked) void SetEventCustomOpcode()
{
    // clang-format off
    __asm {
        pushad
        push 4
        mov ecx,esi
        mov ebx,0x464080
        call ebx
    }
    // clang-format on

    dwParams[1] = *(DWORD*)0xa43c7c;
    dwParams[2] = *(DWORD*)0xa43c80;
    dwParams[3] = *(DWORD*)0xa43c84;
    dwParams[0] = *(DWORD*)0xa43c78;
    ProcessOutgoingEvent(dwParams[1], dwParams[2], dwParams[3], dwParams[0]);

    // clang-format off
    __asm {
        popad
        mov ebx,0x47bf2b
        jmp ebx
    }
    // clang-format on
}

// 0x00001c60
__declspec(naked) void PlayerDriverCustomOpcode()
{
    // clang-format off
    __asm {
        pushad
        mov ScmInst,esi
        mov IsDriving,1
        cmp pGame,0
        je compare
        mov ecx,pGame
        call CGame::FindPlayerPed
        mov pDriverPed,eax
        mov ecx,pDriverPed
        call CPlayerPed::IsInVehicle
        test eax,eax
        je compare
        mov ecx,pDriverPed
        call CPlayerPed::IsAPassenger
        test eax,eax
        jne compare
        mov IsDriving,0
    compare:
        push IsDriving
        mov ecx,ScmInst
        mov ebx,0x4859d0
        call ebx
        popad
        mov ebx,0x47bf2b
        jmp ebx
    }
    // clang-format on
}

// 0x00002130
void InstallSCMEventsProcessor()
{
    *(DWORD*)0x47bf54 = (DWORD)SetEventCustomOpcode;
    *(DWORD*)0x47bf88 = (DWORD)PlayerDriverCustomOpcode;
}
