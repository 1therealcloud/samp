#include "main.h"
#include "net/netrpc.h"

#include "events.h"
#include "game/custommodels.h"
#include "game/game.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/vehicle.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "gui/objectedit.h"
#include "gui/objectselection.h"
#include "gui/scoreboard.h"
#include "gui/svrnetstats.h"
#include "net/actorpool.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/pickuppool.h"
#include "net/playerinfo.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"

#include <BitStream.h>
#include <GetTime.h>
#include <RakClientInterface.h>
#include <StringCompressor.h>

#include <string.h>
#if !defined(MATCHING)
extern const int g_rpcDamageVehicle;
#endif
#if !defined(MATCHING)
// 0x00117f04
const int g_rpcScrFinishedDownloading = 185;
#endif
#if !defined(MATCHING)
// 0x00117f08
const int g_rpcScrModelFile = 183;
#endif
#if !defined(MATCHING)
// 0x00117f0c
const int g_rpcScrCustomModelsReset = 180;
#endif
#if !defined(MATCHING)
// 0x00117f10
const int g_rpcScrModelInfo = 179;
#endif
#if !defined(MATCHING)
// 0x00117f14
const int g_rpcScrDestroyActor = 172;
#endif
#if !defined(MATCHING)
// 0x00117f18
const int g_rpcScrCreateActor = 171;
#endif
#if !defined(MATCHING)
// 0x00117f1c
const int g_rpcClientCheck = 103;
#endif
#if !defined(MATCHING)
// 0x00117f20
const int g_rpcScrUpdateCameraTarget = 170;
#endif
#if !defined(MATCHING)
// 0x00117f24
const int g_rpcScrCancelEdit = 28;
#endif
#if !defined(MATCHING)
// 0x00117f34
const int g_rpcScrToggleClock = 30;
#endif
#if !defined(MATCHING)
// 0x00117f38
const int g_rpcScrSetPlayerTime = 29;
#endif
#if !defined(MATCHING)
// 0x00117f3c
const int g_rpcScrSetWeather = 152;
#endif
#if !defined(MATCHING)
// 0x00117f40
const int g_rpcScrDestroyWeaponPickup = 151;
#endif
#if !defined(MATCHING)
// 0x00117f44
const int g_rpcScrDestroyPickup = 63;
#endif
#if !defined(MATCHING)
// 0x00117f48
const int g_rpcScrCreatePickup = 95;
#endif
#if !defined(MATCHING)
// 0x00117f4c
const int g_rpcScrSetWorldTime = 94;
#endif
#if !defined(MATCHING)
// 0x00117f50
const int g_rpcScrClientMessage = 93;
#endif
#if !defined(MATCHING)
// 0x00117f54
const int g_rpcConnectionRejected = 130;
#endif
#if !defined(MATCHING)
// 0x00117f58
const int g_rpcScrGamemodeRestart = 40;
#endif
#if !defined(MATCHING)
// 0x00117f5c
const int g_rpcSrvNetStats = 102;
#endif
#if !defined(MATCHING)
// 0x00117f60
const int g_rpcScrDisableRaceCheckpoint = 39;
#endif
#if !defined(MATCHING)
// 0x00117f64
const int g_rpcScrSetRaceCheckpoint = 38;
#endif
#if !defined(MATCHING)
// 0x00117f68
const int g_rpcScrDisableCheckpoint = 37;
#endif
#if !defined(MATCHING)
// 0x00117f6c
const int g_rpcScrSetCheckpoint = 107;
#endif
#if !defined(MATCHING)
// 0x00117f70
const int g_rpcScrInitGame = 139;
#endif
#if !defined(MATCHING)
// 0x00117f74
const int g_rpcScrServerQuit = 138;
#endif
#if !defined(MATCHING)
// 0x00117f78
const int g_rpcScrServerJoin = 137;
#endif
#if !defined(MATCHING)
// 0x00117f7c
const int g_rpcScrShowDialog = 61;
#endif
#if !defined(MATCHING)
// 0x00117f80
const int g_rpcScrChatBubble = 59;
#endif
#if !defined(MATCHING)
// 0x00117f84
const int g_rpcScrDestroy3DTextLabel = 58;
#endif
#if !defined(MATCHING)
// 0x00117f88
const int g_rpcScrCreate3DTextLabel = 36;
#endif
#if !defined(MATCHING)
// 0x00117f8c
const int g_rpcScrSetPlayerSkillLevel = 34;
#endif
#if !defined(MATCHING)
// 0x00117f90
const int g_rpcScrSetVehicleParamsEx = 24;
#endif
#if !defined(MATCHING)
// 0x00117f94
const int g_rpcScrWorldVehicleRemove = 165;
#endif
#if !defined(MATCHING)
// 0x00117f98
const int g_rpcScrWorldVehicleAdd = 164;
#endif
#if !defined(MATCHING)
// 0x00117f9c
const int g_rpcScrWorldPlayerRemove = 163;
#endif
#if !defined(MATCHING)
// 0x00117fa0
const int g_rpcScrWorldPlayerDeath = 166;
#endif
#if !defined(MATCHING)
// 0x00117fa4
const int g_rpcScrWorldPlayerAdd = 32;
#endif
#if !defined(MATCHING)
// 0x00117fa8
const int g_rpcScrSetIngameTimer = 60;
#endif
#if defined(DL_BUILD)
#endif // DL_BUILD

// 0x0000e430
void ScrDisableCheckpoint(RPCParameters* parameters)
{
    (void)parameters;
    g_pGame->m_checkpoints.enabled = 0;
}

// 0x0000e440
void ScrDisableRaceCheckpoint(RPCParameters* parameters)
{
    (void)parameters;
    g_pGame->m_checkpoints.raceEnabled = 0;
}

#if defined(DL_BUILD)
// 0x0000e450
void SrvNetStats(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    stream.Read((char*)g_srvNetStatsHistory, 0x128);
}

// 0x0000e4e0
void ScrGamemodeRestart(RPCParameters* parameters)
{
    (void)parameters;
    ((CNetGame*)g_pNetGame)->ShutdownForRestart();
}

// 0x0000e4f0
void GameLoadRequestedModelsAndEndThread()
{
    g_pGame->LoadRequestedModels();
    _endthread();
}
#endif // DL_BUILD

// 0x0000e500
void ScrWorldVehicleAdd(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    if (!pool)
        return;
    VehiclePoolQueueEntry entry;
    memset(&entry, 0, sizeof(entry));
    BYTE tuning[23];
    memset(tuning, 0, sizeof(tuning));
    stream.Read((char*)&entry, 40);
    stream.Read((char*)tuning, 23);
    RakNet::GetTimeNS();
    if (entry.model < 400 || entry.model > 611)
        return;
    pool->Create(&entry);
    CVehicle* vehicle = pool->Get(entry.id);
    if (!vehicle)
        return;
    if (entry.model == 537)
    {
        entry.model = 569;
        ++entry.id;
        pool->Create(&entry);
        ++entry.id;
        pool->Create(&entry);
        ++entry.id;
        pool->Create(&entry);
    }
    else if (entry.model == 538)
    {
        entry.model = 570;
        ++entry.id;
        pool->Create(&entry);
        ++entry.id;
        pool->Create(&entry);
        ++entry.id;
        pool->Create(&entry);
    }
    if (vehicle->GetSubtype() == 1)
    {
        for (int i = 0; i < 14; ++i)
            if (tuning[i])
                vehicle->AddComponent((WORD)(tuning[i] + 999));
        if (tuning[14])
            vehicle->SetPaintjob((BYTE)(tuning[14] - 1));
    }
    int first = *(int*)(tuning + 15), second = *(int*)(tuning + 19);
    if (first != -1 || second != -1)
        vehicle->SetColor(first, second);
    RakNet::GetTimeNS();
}

// 0x0000e740
void EnterEditObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (g_renderTextDrawSelection && g_renderTextDrawSelection->IsEnabled())
        g_renderTextDrawSelection->Disable();
    CObjectEdit* edit = (CObjectEdit*)g_deviceObjectEdit;
    if (edit && edit->editing)
        edit->Disable(FALSE);
    if (g_renderObjectSelection)
        g_renderObjectSelection->Enable(TRUE);
}

// 0x0000e800
void ScrCancelEdit(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CObjectEdit* edit = (CObjectEdit*)g_deviceObjectEdit;
    if (edit && edit->editing)
        edit->Disable(FALSE);
    if (g_renderObjectSelection && g_renderObjectSelection->IsEnabled())
        g_renderObjectSelection->Enable(FALSE);
}

// 0x0000e8b0
void ScrUpdateCameraTarget(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool enabled = false;
    stream.Read(enabled);
    if (g_pNetGame)
        ((CNetGame*)g_pNetGame)->updateCameraTarget = (BYTE)enabled;
}

// 0x0000e910
BYTE ClientCheckChecksum(const void* data, WORD length)
{
    BYTE result = 0;
    const BYTE* bytes = (const BYTE*)data;
    for (int i = 0; i != length; ++i)
        result ^= bytes[i] & 0xcc;
    return result;
}

// 0x0000e940
#if defined(MATCHING)
extern "C" void g_CreateActorEhHandlersAsm();
#pragma comment(linker, "/alternatename:_g_CreateActorEhHandlersAsm=_CreateActorEhHandlers")
#endif
#if defined(MATCHING)
extern "C" void fn_1fc908ae3b();
#pragma comment(linker, "/alternatename:_fn_1fc908ae3b=?Read@BitStream@RakNet@@QAE_NPADH@Z")
extern "C" void* fn_6bb765ddf4;
#pragma comment(linker, "/alternatename:_fn_6bb765ddf4=?g_pNetGame@@3PAXA")
extern "C" void fn_71cbf694c5();
#pragma comment(linker, "/alternatename:_fn_71cbf694c5=??0BitStream@RakNet@@QAE@PADI_N@Z")
extern "C" void fn_b84e6faa19();
#pragma comment(linker, "/alternatename:_fn_b84e6faa19=??1BitStream@RakNet@@QAE@XZ")
__declspec(naked) void ScrCreateActor(RPCParameters* parameters)
{
    __asm
    {
    push -1
    push offset g_CreateActorEhHandlersAsm + 11
    mov eax, dword ptr fs:[0]
    push eax
    mov dword ptr fs:[0], esp
    sub esp, 0x134
    mov eax, dword ptr [esp + 0x144]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [eax + 4]
    cdq
    and edx, 7
    add eax, edx
    push esi
    sar eax, 3
    push 0
    inc eax
    push eax
    push ecx
    lea ecx, [esp + 0x30]
    call fn_71cbf694c5
    mov eax, dword ptr [fn_6bb765ddf4]
    mov ecx, dword ptr [eax + 0x3de]
    mov esi, dword ptr [ecx + 4]
    test esi, esi
    mov dword ptr [esp + 0x140], 0
    lea ecx, [esp + 0x24]
    je Lea0e
    xor edx, edx
    mov dword ptr [esp + 4], edx
    mov dword ptr [esp + 8], edx
    mov dword ptr [esp + 0xc], edx
    mov dword ptr [esp + 0x10], edx
    mov dword ptr [esp + 0x14], edx
    mov dword ptr [esp + 0x18], edx
    mov dword ptr [esp + 0x1c], edx
    push 0x1f
    lea eax, [esp + 8]
    mov word ptr [esp + 0x24], dx
    push eax
    mov byte ptr [esp + 0x2a], dl
    call fn_1fc908ae3b
    mov ecx, dword ptr [esp + 6]
    push ecx
    call GameIsPedModel
    test eax, eax
    je Lea0a
    lea edx, [esp + 4]
    push edx
    mov ecx, esi
    call CActorPool::Create
    mov ax, word ptr [esp + 4]
    cmp ax, 0x3e8
    jae Lea0a
    movzx eax, ax
    mov ecx, dword ptr [esi + eax*4 + 0xfa4]
    test ecx, ecx
    je Lea0a
    mov ecx, dword ptr [esi + eax*4 + 4]
Lea0a:
    lea ecx, [esp + 0x24]
Lea0e:
    mov dword ptr [esp + 0x140], 0xffffffff
    call fn_b84e6faa19
    mov ecx, dword ptr [esp + 0x138]
    pop esi
    mov dword ptr fs:[0], ecx
    add esp, 0x140
    ret
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        unsigned char* input = parameters->input;
        const int bits = (int)parameters->numberOfBitsOfData;
        RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
        CActorPool* pool = ((CNetGame*)g_pNetGame)->GetActorPool();
        if (pool)
        {
            ActorCreateInfo info;
            memset(&info, 0, sizeof(info));
    #if defined(DL_BUILD)
            stream.Read((char*)&info, sizeof(info));
    #else  // DL_BUILD
            ActorCreateInfoR5 packet = {0};
            stream.Read((char*)&packet, sizeof(packet));
            info.id = packet.id;
            info.model = packet.model;
            info.position = packet.position;
            info.heading = packet.heading;
            info.health = packet.health;
            info.invulnerable = packet.invulnerable;
    #endif // DL_BUILD
            if (GameIsPedModel(info.model))
            {
                pool->Create(&info);
    #if defined(MATCHING)
                CActor* volatile actor = pool->Get(info.id);
    #endif
            }
        }
    c_end:;
    }
}
#else
// 0x0000e940
void ScrCreateActor(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CActorPool* pool = ((CNetGame*)g_pNetGame)->GetActorPool();
    if (pool)
    {
        ActorCreateInfo info;
        memset(&info, 0, sizeof(info));
#if defined(DL_BUILD)
        stream.Read((char*)&info, sizeof(info));
#else  // DL_BUILD
        ActorCreateInfoR5 packet = {0};
        stream.Read((char*)&packet, sizeof(packet));
        info.id = packet.id;
        info.model = packet.model;
        info.position = packet.position;
        info.heading = packet.heading;
        info.health = packet.health;
        info.invulnerable = packet.invulnerable;
#endif // DL_BUILD
        if (GameIsPedModel(info.model))
        {
            pool->Create(&info);
#if defined(MATCHING)
            CActor* volatile actor = pool->Get(info.id);
#endif
        }
    }
}
#endif
#if defined(MATCHING)
extern "C" void __CxxFrameHandler();
extern "C" void g_CreateActorEh1f390Asm();
#pragma comment(linker, "/alternatename:_g_CreateActorEh1f390Asm=??1BitStream@RakNet@@QAE@XZ")
#pragma code_seg(".text$x")
// 0x00112d60
#pragma const_seg(".xdata$x")
extern "C" __declspec(naked) void CreateActorEhHandlers()
{
    // 0x00134df0
    static const DWORD g_CreateActorEhInfo[9] = { 0xffffffff, (DWORD)CreateActorEhHandlers, 0x19930520, 1, (DWORD)g_CreateActorEhInfo, 0, 0, 0, 0 };
    __asm
    {
        _emit 0x8d
        _emit 0x8d
        _emit 0xe0
        _emit 0xfe
        _emit 0xff
        _emit 0xff // lea ecx, [ebp - 0x120]
        jmp g_CreateActorEh1f390Asm
        mov eax, offset g_CreateActorEhInfo + 8
        jmp __CxxFrameHandler
    }
}
#pragma const_seg()
#pragma code_seg()
#endif

// 0x0000ea40
void ScrCustomModelsReset(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CCustomModels* models = g_customModels;
    if (models)
    {
        models->Initialize();
        g_customModels->DeleteRecord(0);
    }
}

// 0x0000ead0
void ScrCustomModelsComplete(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (g_customModels)
        g_customModels->RequestStop();
}

// 0x0000eb60
void UnRegisterRPCs(RakClientInterface* client)
{
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetIngameTimer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerAdd));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerDeath));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerRemove));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldVehicleAdd));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldVehicleRemove));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleParamsEx));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localRequestClassRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localSpawnRequestRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcDamageVehicle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localEnterVehicleRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localExitVehicleRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerSkillLevel));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreate3DTextLabel));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroy3DTextLabel));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrChatBubble));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowDialog));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrServerJoin));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrServerQuit));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrInitGame));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localChatRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetCheckpoint));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableCheckpoint));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetRaceCheckpoint));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableRaceCheckpoint));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_netPlayersInfoRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcSrvNetStats));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGamemodeRestart));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcConnectionRejected));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrClientMessage));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetWorldTime));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreatePickup));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyPickup));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyWeaponPickup));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_scmEventRpcId));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetWeather));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerTime));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrToggleClock));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_objectEditAttachedRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_objectEditRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_objectSelectionRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCancelEdit));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrUpdateCameraTarget));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcClientCheck));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreateActor));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyActor));
#if defined(DL_BUILD)
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrModelInfo));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCustomModelsReset));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrModelFile));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrFinishedDownloading));
#endif // DL_BUILD
}

// The original handlers use signed bits/8+1, including an extra byte for aligned data.
// Read failures are deliberately ignored; uninitialized native output locals stay so.
// 0x0000edc0
void ScrSetWorldTime(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE hour;
    stream.Read(hour);
    ((CNetGame*)g_pNetGame)->settings->worldHour = hour;
}

// 0x0000ee60
void ScrClientMessage(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    char text[256];
    memset(text, 0, sizeof(text));
    DWORD color, length;
    stream.Read(color);
    stream.Read(length);
    if (length > 255)
        return;
    stream.Read(text, length);
    text[length] = 0;
    g_pChat->AddMessage(color, text);
}

// 0x0000ef50
void ScrCreatePickup(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int id;
    Pickup pickup;
    stream.Read(id);
    stream.Read((char*)&pickup, sizeof(pickup));
    CPickupPool* pool = ((CNetGame*)g_pNetGame)->GetPickupPool();
    if (pool)
        pool->Create(&pickup, id);
}

// 0x0000f010
void ScrDestroyPickup(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int id;
    stream.Read(id);
    CPickupPool* pool = ((CNetGame*)g_pNetGame)->GetPickupPool();
    if (pool)
        pool->Delete(id);
}

// 0x0000f0b0
void ScrDestroyWeaponPickup(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE owner;
    stream.Read(owner);
    ((CNetGame*)g_pNetGame)->GetPickupPool()->DeleteWeapon(owner);
}

// 0x0000f150
void ScmEvent(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD player;
    DWORD eventType, vehicle, param2, param3;
    stream.Read(player);
    stream.Read(eventType);
    stream.Read(vehicle);
    stream.Read(param2);
    stream.Read(param3);
    GameProcessIncomingEvent(player, eventType, (WORD)vehicle, param2, param3);
}

// 0x0000f240
void ScrSetWeather(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE weather;
    stream.Read(weather);
    ((CNetGame*)g_pNetGame)->settings->weather = weather;
    g_pGame->SetWorldWeather(weather);
}

// 0x0000f2f0
void ScrSetPlayerTime(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE hour, minute;
    stream.Read(hour);
    stream.Read(minute);
    g_pGame->SetWorldTime(hour, minute);
    ((CNetGame*)g_pNetGame)->settings->worldHour = hour;
    ((CNetGame*)g_pNetGame)->settings->worldMinute = minute;
}

// 0x0000f3d0
void ScrToggleClock(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool enabled;
    stream.Read((BYTE&)enabled);
    g_pGame->EnableClock(enabled);
    if (enabled)
        ((CNetGame*)g_pNetGame)->settings->holdWorldTime = 0;
    else
    {
        ((CNetGame*)g_pNetGame)->settings->holdWorldTime = 1;
        CNetGameSettings* settings = ((CNetGame*)g_pNetGame)->settings;
        g_pGame->GetWorldTime(&settings->worldHour, &settings->worldMinute);
    }
}

// 0x0000f4b0
void ScrSetPlayerSkillLevel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD player, value;
    int skill;
    stream.Read(player);
    stream.Read(skill);
    stream.Read(value);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    if (pool)
    {
        if (player == pool->GetLocalId())
        {
            CPed* ped = g_pGame->GetPlayerPed();
            if (ped)
                ped->SetWeaponSkill(skill, value);
        }
        else if (pool->IsConnected(player) && pool->players[player])
        {
            CRemotePlayer* remote = pool->players[player]->remote;
            if (remote && remote->m_state.ped && remote->m_state.playerState)
                remote->GetPed()->SetWeaponSkill(skill, value);
        }
    }
}

// 0x0000f5e0
void ScrCreate3DTextLabel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CLabelPool* pool = ((CNetGame*)g_pNetGame)->GetLabelPool();
    if (pool)
    {
        BYTE behindWalls = 0;
        char text[2049];
        memset(text, 0, sizeof(text));
        WORD id, player, vehicle;
        DWORD color;
        float x, y, z;
        float distance;
        stream.Read(id);
        stream.Read(color);
        stream.Read(x);
        stream.Read(y);
        stream.Read(z);
        stream.Read(distance);
        stream.Read(behindWalls);
        stream.Read(player);
        stream.Read(vehicle);
        StringCompressor::Instance()->DecodeString(text, 2048, &stream, 0);
        if (id < 2048)
            pool->Create(id, text, color, x, y, z, distance, behindWalls, player, vehicle);
    }
}

// 0x0000f790
void ScrDestroy3DTextLabel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CLabelPool* pool = ((CNetGame*)g_pNetGame)->GetLabelPool();
    if (!pool)
        return;
    WORD id;
    stream.Read(id);
    if (pool->IsActive(id))
        pool->Delete(id);
}

// 0x0000f850
void ScrChatBubble(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!g_pNetGame)
        return;
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    if (!pool)
        return;
    char text[257];
    memset(text, 0, sizeof(text));
    WORD player;
    DWORD color;
    float distance;
    int lifespan;
    BYTE length;
    stream.Read(player);
    stream.Read(color);
    stream.Read(distance);
    stream.Read(lifespan);
    stream.Read(length);
    if (length <= 144)
    {
        stream.Read(text, length);
        text[length] = 0;
        if (pool->IsConnected(player))
            g_renderChatBubble->Add(player, text, color, distance, lifespan);
    }
}

// 0x0000f9c0
void ScrShowDialog(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    char title[257];
    memset(title, 0, sizeof(title));
    char button1[257];
    memset(button1, 0, sizeof(button1));
    char button2[257];
    memset(button2, 0, sizeof(button2));
    char text[4097];
    memset(text, 0, sizeof(text));
    short id;
    BYTE type, length;
    stream.Read(id);
    stream.Read(type);
    stream.Read(length);
    stream.Read(title, length);
    stream.Read(length);
    stream.Read(button1, length);
    stream.Read(length);
    stream.Read(button2, length);
    StringCompressor::Instance()->DecodeString(text, 4096, &stream, 0);
    if (strlen(title) && strlen(text))
        g_renderDialog->Show(id, type, title, text, button1, button2, TRUE);
}

#ifndef DL_BUILD
#pragma pack(push, 1)
struct ActorCreateInfoR5
{
    WORD id;
    int model;
    CVector position;
    float heading, health;
    BYTE invulnerable;
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(ActorCreateInfoR5) == 27);
#endif // DL_BUILD

// 0x0000fbb0
void ScrServerJoin(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    char name[256];
    WORD player;
    DWORD color;
    BYTE length = 0;
    BYTE npc = 0;
    DWORD npcFlag = 0;
    memset(name, 0, sizeof(name));
    stream.Read(player);
    stream.Read(color);
    stream.Read(npc);
    stream.Read(length);
    stream.Read(name, length);
    name[length] = 0;
    if (strlen(name) <= 24)
    {
        if (npc)
            npcFlag = 1;
        pool->Create(player, name, npcFlag);
        if (color && pool->IsConnected(player))
            pool->GetPlayer(player)->SetColor(color);
    }
}

// 0x0000fd40
void ScrServerQuit(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    WORD player;
    BYTE reason;
    stream.Read(player);
    stream.Read(reason);
    pool->Delete(player, reason);
}

// 0x0000fe00
void ScrSetIngameTimer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD timer = 0;
    stream.Read(timer);
    g_pGame->SetTimer(timer);
}

// 0x0000fea0
void RequestClass(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE outcome = 0;
    CLocalPlayer* local = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalPlayer();
    BYTE info[LocalSpawnInfoWireSize];
    stream.Read(outcome);
    stream.Read((char*)info, sizeof(info));
    if (outcome)
    {
        local->SetSpawnInfo(info);
        local->PrepareForClassSelection_Outcome(TRUE);
    }
    else
        local->PrepareForClassSelection_Outcome(FALSE);
}

// 0x0000ff70
void RequestSpawn(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    BYTE outcome = 0;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    stream.Read(outcome);
    CLocalPlayer* local = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalPlayer();
    if (outcome == 2 || (outcome && local->m_state.waitingForSpawnReply))
        local->Spawn();
    else
        local->m_state.waitingForSpawnReply = 0;
}

// 0x00010040
void ScrSetCheckpoint(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float x, y, z, radius;
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(radius);
    CVector position = {x, y, z};
    CVector size = {radius, radius, radius};
    g_pGame->SetCheckpoint(&position, &size);
    g_pGame->m_checkpoints.enabled = 1;
}

// 0x00010150
void ScrSetRaceCheckpoint(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float x, y, z;
    BYTE type;
    CVector position, next;
    stream.Read(type);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    position.x = x;
    position.y = y;
    position.z = z;
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    next.x = x;
    next.y = y;
    next.z = z;
    stream.Read(x);
    g_pGame->SetRacingCheckpoint(type, &position, &next, x);
    g_pGame->m_checkpoints.raceEnabled = 1;
}

// 0x000102b0
void UpdateScoresPingsIps(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    unsigned bytes = (int)parameters->numberOfBitsOfData / 8;
    RakNet::BitStream stream((char*)input, bytes + 1, false);
    if (bytes)
    {
        unsigned count = bytes / 10;
        CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
        WORD id;
        int score;
        DWORD ping;
        for (WORD i = 0; (unsigned)i < count; i++)
        {
            stream.Read(id);
            stream.Read(score);
            stream.Read(ping);
            if (id < 1004)
            {
                pool->SetScore(id, score);
                pool->SetPing(id, ping);
            }
        }
        if (g_deviceScoreboard)
            g_deviceScoreboard->UpdateList();
    }
}

// 0x00010410
void ConnectionRejected(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE reason;
    stream.Read(reason);
    if (reason == 1)
        g_pChat->AddInfoMessage("CONNECTION REJECTED: Incorrect Version.");
    else if (reason == 2)
    {
        g_pChat->AddInfoMessage("CONNECTION REJECTED: Unacceptable NickName");
        g_pChat->AddInfoMessage("Please choose another nick between and 3-20 characters");
        g_pChat->AddInfoMessage("Please use only a-z, A-Z, 0-9");
        g_pChat->AddInfoMessage("Use /quit to exit or press ESC and select Quit Game");
    }
    else if (reason == 3)
        g_pChat->AddInfoMessage("CONNECTION REJECTED: Bad mod version.");
    else if (reason == 4)
        g_pChat->AddInfoMessage("CONNECTION REJECTED: Unable to allocate a player slot.");
    ((CNetGame*)g_pNetGame)->rakClient->Disconnect(500, 0);
}


// 0x00010530
void ScrInitGame(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    DWORD mode = 0;
    WORD player;
    BYTE stunt, holdTime, length, models[212];
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->zoneNames);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->useCJWalk);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->unknown15);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->unknown39);
    stream.Read(((CNetGame*)g_pNetGame)->settings->unknown34);
    stream.Read(*(bool*)&stunt);
    stream.Read(((CNetGame*)g_pNetGame)->settings->nameTagDrawDistance);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->disableEnterExits);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight);
    ((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight = 1;
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->manualVehicleControl);
    stream.Read(((CNetGame*)g_pNetGame)->settings->spawnsAvailable);
    stream.Read(player);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->showNameTags);
    stream.Read(((CNetGame*)g_pNetGame)->settings->playerMarkersMode);
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldHour);
    stream.Read(((CNetGame*)g_pNetGame)->settings->weather);
    stream.Read(((CNetGame*)g_pNetGame)->settings->gravity);
    stream.Read(*(bool*)&holdTime);
    stream.Read(((CNetGame*)g_pNetGame)->settings->unknown01);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->instantKill);
    stream.Read(g_localOnFootSendRate);
    stream.Read(g_localInCarSendRate);
    stream.Read(g_localAimSendRate);
    stream.Read(g_rpcInitValue13C0B4);
    stream.Read(mode);
    if (mode == 1)
        g_netStatsShotCompMode = 0;
    else if (mode == 2)
        g_netStatsShotCompMode = 1;
    else
        g_netStatsShotCompMode = 2;
    if (mode == 1 || mode == 2)
    {
        GameInstallShotHooks();
        if (g_pGame)
            g_pGame->DisableAutoAiming();
    }
    stream.ReadBits(&length, 8, true);
    if (length)
    {
        memset(((CNetGame*)g_pNetGame)->hostName, 0, 257);
        stream.Read(((CNetGame*)g_pNetGame)->hostName, length);
    }
    ((CNetGame*)g_pNetGame)->hostName[length] = 0;
    stream.Read((char*)models, 212);
    g_pGame->SetRequiredVehicleModels(models);
    stream.Read(((CNetGame*)g_pNetGame)->settings->vehicleDamageFilter);
    players->SetLocalId(player);
    g_pGame->EnableStuntBonus(stunt);
    if (holdTime)
        ((CNetGame*)g_pNetGame)->SetLanMode(1);
    ((CNetGame*)g_pNetGame)->InitializeGameLogic();
    g_pGame->SetWorldGravity(((CNetGame*)g_pNetGame)->settings->gravity);
    if (((CNetGame*)g_pNetGame)->settings->disableEnterExits)
        g_pGame->DisableEnterExits();
    if (((CNetGame*)g_pNetGame)->settings->vehicleDamageFilter)
        GameInstallVehicleDamageFilter();
    g_pGame->SetWorldWeather(((CNetGame*)g_pNetGame)->settings->weather);
    g_pChat->AddDebugMessage("Connected to {B9C9BF}%.64s", ((CNetGame*)g_pNetGame)->hostName);
    ((CNetGame*)g_pNetGame)->gameState = CNetGame::StateConnected;
    players->GetLocalPlayer()->PrepareForClassSelection();
}

#if defined(MATCHING)
extern "C" void __CxxFrameHandler();
extern "C" void g_WorldPlayerAddEh1f390Asm();
#pragma comment(linker, "/alternatename:_g_WorldPlayerAddEh1f390Asm=??1BitStream@RakNet@@QAE@XZ")
#pragma code_seg(".text$x")
// 0x001130c0
#pragma const_seg(".xdata$x")
extern "C" __declspec(naked) void WorldPlayerAddEhHandlers()
{
    // 0x001351bc
    static const DWORD g_WorldPlayerAddEhInfo[9] = { 0xffffffff, (DWORD)WorldPlayerAddEhHandlers, 0x19930520, 1, (DWORD)g_WorldPlayerAddEhInfo, 0, 0, 0, 0 };
    __asm
    {
        _emit 0x8d
        _emit 0x8d
        _emit 0xe0
        _emit 0xfe
        _emit 0xff
        _emit 0xff // lea ecx, [ebp - 0x120]
        jmp g_WorldPlayerAddEh1f390Asm
        mov eax, offset g_WorldPlayerAddEhInfo + 8
        jmp __CxxFrameHandler
    }
    // naming a deferred function defers this too, like the original handler
    static void (*const after)(RPCParameters*) = ScrInitGame;
}
#pragma const_seg()
#pragma code_seg()
#endif

// 0x000109d0
#if defined(MATCHING)
extern "C" void g_WorldPlayerAddEhHandlersAsm();
#pragma comment(linker, "/alternatename:_g_WorldPlayerAddEhHandlersAsm=_WorldPlayerAddEhHandlers")
#endif
#if defined(MATCHING)
extern "C" void* fn_d134332113;
#pragma comment(linker, "/alternatename:_fn_d134332113=?g_pChat@@3PAVCChat@@A")
extern "C" void fn_eca8bc8aa6();
#pragma comment(linker, "/alternatename:_fn_eca8bc8aa6=?ReadBits@BitStream@RakNet@@QAE_NPAEH_N@Z")
__declspec(naked) void ScrWorldPlayerAdd(RPCParameters* parameters)
{
    static const char str_df4dd77234[] = "Warning: Couldn't spawn player(%u)";
    __asm
    {
    push -1
    push offset g_WorldPlayerAddEhHandlersAsm + 11
    mov eax, dword ptr fs:[0]
    push eax
    mov dword ptr fs:[0], esp
    sub esp, 0x158
    mov eax, dword ptr [esp + 0x168]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [eax + 4]
    cdq
    push ebx
    push esi
    and edx, 7
    add eax, edx
    push edi
    xor ebx, ebx
    sar eax, 3
    push ebx
    inc eax
    push eax
    push ecx
    lea ecx, [esp + 0x5c]
    call fn_71cbf694c5
    mov eax, dword ptr [fn_6bb765ddf4]
    mov ecx, dword ptr [eax + 0x3de]
    mov esi, dword ptr [ecx + 8]
    push 1
    push 0x10
    lea edx, [esp + 0x18]
    push edx
    lea ecx, [esp + 0x5c]
    mov dword ptr [esp + 0x178], ebx
    mov dword ptr [esp + 0x34], esi
    mov byte ptr [esp + 0x28], 4
    mov byte ptr [esp + 0x18], bl
    mov dword ptr [esp + 0x24], ebx
    mov dword ptr [esp + 0x20], ebx
    mov dword ptr [esp + 0x2c], ebx
    mov dword ptr [esp + 0x30], ebx
    call fn_eca8bc8aa6
    push 1
    push 8
    lea eax, [esp + 0x14]
    push eax
    lea ecx, [esp + 0x5c]
    call fn_eca8bc8aa6
    push 1
    push 0x20
    lea ecx, [esp + 0x20]
    push ecx
    lea ecx, [esp + 0x5c]
    call fn_eca8bc8aa6
    push 1
    push 0x20
    lea edx, [esp + 0x1c]
    push edx
    lea ecx, [esp + 0x5c]
    call fn_eca8bc8aa6
    push 1
    push 0x20
    lea eax, [esp + 0x34]
    push eax
    lea ecx, [esp + 0x5c]
    call fn_eca8bc8aa6
    push 1
    push 0x20
    lea ecx, [esp + 0x38]
    push ecx
    lea ecx, [esp + 0x5c]
    call fn_eca8bc8aa6
    push 1
    push 0x20
    lea edx, [esp + 0x3c]
    push edx
    lea ecx, [esp + 0x5c]
    call fn_eca8bc8aa6
    push 1
    push 0x20
    lea eax, [esp + 0x28]
    push eax
    lea ecx, [esp + 0x5c]
    call fn_eca8bc8aa6
    push 1
    push 0x20
    lea ecx, [esp + 0x2c]
    push ecx
    lea ecx, [esp + 0x5c]
    call fn_eca8bc8aa6
    push 1
    push 8
    lea edx, [esp + 0x24]
    push edx
    lea ecx, [esp + 0x5c]
    call fn_eca8bc8aa6
    push 0x16
    lea eax, [esp + 0x3c]
    push eax
    lea ecx, [esp + 0x58]
    call fn_1fc908ae3b
    cmp esi, ebx
    je L10beb
    mov eax, dword ptr [esp + 0x10]
    cmp ax, 0x3ec
    jae L10beb
    movzx ecx, ax
    lea eax, [esi + ecx*4]
    cmp dword ptr [eax + 0xfd6], ebx
    je L10beb
    mov eax, dword ptr [eax + 0x26]
    cmp eax, ebx
    je L10beb
    mov edi, dword ptr [eax + 8]
    cmp edi, ebx
    je L10beb
    mov edx, dword ptr [esp + 0x1c]
    mov eax, dword ptr [esp + 0x24]
    mov ecx, dword ptr [esp + 0x20]
    push edx
    push eax
    mov eax, dword ptr [esp + 0x1c]
    push ecx
    mov ecx, dword ptr [esp + 0x24]
    lea edx, [esp + 0x38]
    push edx
    mov edx, dword ptr [esp + 0x1c]
    push eax
    push ecx
    push edx
    mov ecx, edi
    call CRemotePlayer::Spawn
    cmp eax, ebx
    jne L10b93
    mov eax, dword ptr [fn_d134332113]
    cmp eax, ebx
    je L10beb
    movzx ecx, word ptr [esp + 0x10]
    push ecx
    push offset str_df4dd77234
    push eax
    call CChat::AddDebugMessage
    add esp, 0xc
    jmp L10beb
L10b93:
    push ebp
    mov ebp, dword ptr [edi + 4]
    cmp ebp, ebx
    je L10bba
    xor esi, esi
    _emit 0x8d
    _emit 0x49
    _emit 0x00 // lea ecx, [ecx]
L10ba0:
    xor edx, edx
    mov dx, word ptr [esp + esi*2 + 0x3c]
    mov ecx, ebp
    push edx
    push esi
    call CPed::SetWeaponSkill
    inc esi
    cmp esi, 0xb
    jne L10ba0
    mov esi, dword ptr [esp + 0x2c]
L10bba:
    mov al, byte ptr [esp + 0x10]
    cmp al, 0xff
    pop ebp
    je L10bc6
    mov byte ptr [edi + 0x19], al
L10bc6:
    mov eax, dword ptr [esp + 0x10]
    push eax
    mov ecx, esi
    call CPlayerPool::GetPlayerInfoFlag
    test eax, eax
    je L10beb
    mov edi, dword ptr [edi + 4]
    cmp edi, ebx
    je L10beb
    push ebx
    push ebx
    push 1
    push 1
    push ebx
    mov ecx, edi
    call CPed::SetImmunities
L10beb:
    lea ecx, [esp + 0x50]
    mov dword ptr [esp + 0x16c], 0xffffffff
    call fn_b84e6faa19
    mov ecx, dword ptr [esp + 0x164]
    pop edi
    pop esi
    pop ebx
    mov dword ptr fs:[0], ecx
    add esp, 0x164
    ret
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        unsigned char* input = parameters->input;
        const int bits = (int)parameters->numberOfBitsOfData;
        RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
        CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
        WORD id;
        BYTE style = 4;
        BYTE team = 0;
        int model = 0, customModel = 0;
        CVector position;
        float rotation = 0;
        DWORD color = 0;
        WORD skills[11];
        stream.Read(id);
        stream.Read(team);
        stream.Read(model);
    #if defined(DL_BUILD)
        stream.Read(customModel);
    #endif // DL_BUILD
        stream.Read(position.x);
        stream.Read(position.y);
        stream.Read(position.z);
        stream.Read(rotation);
        stream.Read(color);
        stream.Read(style);
        stream.Read((char*)skills, 22);
        if (!pool || !pool->IsConnected(id) || !pool->players[id] || !pool->players[id]->remote)
            goto c_end;
        CRemotePlayer* remote = pool->players[id]->remote;
        BOOL spawned = remote->Spawn(team, model, customModel, &position, rotation, color, style);
        if (!spawned)
        {
            if (g_pChat)
                g_pChat->AddDebugMessage("Warning: Couldn't spawn player(%u)", (unsigned)id);
            goto c_end;
        }
        CPed* ped = remote->GetPed();
        if (ped)
            for (int i = 0; i != 11; ++i)
                ped->SetWeaponSkill(i, skills[i]);
        if (team != 0xff)
            remote->m_state.team = team;
        if (pool->GetPlayerInfoFlag(id))
        {
            ped = remote->GetPed();
            if (ped)
                ped->SetImmunities(0, 1, 1, 0, 0);
        }
    c_end:;
    }
}
#else
// 0x000109d0
void ScrWorldPlayerAdd(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    WORD id;
    BYTE style = 4;
    BYTE team = 0;
    int model = 0, customModel = 0;
    CVector position;
    float rotation = 0;
    DWORD color = 0;
    WORD skills[11];
    stream.Read(id);
    stream.Read(team);
    stream.Read(model);
#if defined(DL_BUILD)
    stream.Read(customModel);
#endif // DL_BUILD
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    stream.Read(rotation);
    stream.Read(color);
    stream.Read(style);
    stream.Read((char*)skills, 22);
    if (!pool || !pool->IsConnected(id) || !pool->players[id] || !pool->players[id]->remote)
        return;
    CRemotePlayer* remote = pool->players[id]->remote;
    BOOL spawned = remote->Spawn(team, model, customModel, &position, rotation, color, style);
    if (!spawned)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("Warning: Couldn't spawn player(%u)", (unsigned)id);
        return;
    }
    CPed* ped = remote->GetPed();
    if (ped)
        for (int i = 0; i != 11; ++i)
            ped->SetWeaponSkill(i, skills[i]);
    if (team != 0xff)
        remote->m_state.team = team;
    if (pool->GetPlayerInfoFlag(id))
    {
        ped = remote->GetPed();
        if (ped)
            ped->SetImmunities(0, 1, 1, 0, 0);
    }
}
#endif

// 0x00010c20
void ScrWorldPlayerDeath(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    WORD player;
    stream.Read(player);
    if (pool && player <= 1004 && pool->players[player] && pool->players[player]->remote)
        pool->players[player]->remote->Kill();
}

// 0x00010ce0
void ScrWorldPlayerRemove(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD player = 0;
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    stream.Read((WORD&)player);
    if (pool)
    {
        CRemotePlayer* remote = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetPlayer((WORD)player);
        if (remote)
            remote->Remove();
    }
}

// 0x00010dc0
void ScrWorldVehicleRemove(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!vehicles)
        return;
    WORD id;
    stream.Read(id);
    CVehicle* vehicle = vehicles->Get(id);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    if (!vehicle || !players)
        return;
    CLocalPlayer* local = players->GetLocalPlayer();
    if (g_pGame->GetPlayerPed()->IsInVehicle())
    {
        if (vehicles->Find(g_pGame->GetPlayerPed()->GetVehicle()) == id)
        {
            CMatrix matrix;
            g_pGame->GetPlayerPed()->GetMatrix(&matrix);
            g_pGame->GetPlayerPed()->WarpFromVehicle(matrix.position.x, matrix.position.y, matrix.position.z);
            g_clientSkipGameFrame = 1;
        }
    }
    if (local)
    {
        CEntity* surfing = local->GetSurfingEntity();
        if (surfing == vehicles->Get(id))
            local->ClearSurfingState();
    }
    for (WORD player = 0; player != 1004; ++player)
        if (players->IsConnected(player))
        {
            CRemotePlayer* remote = players->players[player] ? players->players[player]->remote : 0;
            if (remote->GetPed() && remote->m_state.playerState && remote->m_state.vehicle == vehicle)
                remote->OnExitVehicle();
        }
    for (WORD other = 1; other != 2000; ++other)
        if (vehicles->DoesExist(other) && other != id)
        {
            CVehicle* car = vehicles->Get(other);
            if (car->GetTrailerLink() == vehicle)
            {
                vehicles->Get(other)->DetachTrailer();
                vehicles->Get(other)->SetTrailer(0);
            }
        }
    int model = vehicles->Get(id)->GetModelIndex();
    vehicles->Delete(id);
    if (model == 537 || model == 538)
    {
        vehicles->Delete((WORD)(id + 1));
        vehicles->Delete((WORD)(id + 2));
        vehicles->Delete((WORD)(id + 3));
    }
}

// 0x00011090
void DamageVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    DWORD panels, doors;
    BYTE lights, tires;
    stream.Read(id);
    stream.Read(panels);
    stream.Read(doors);
    stream.Read(lights);
    stream.Read(tires);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    CVehicle* vehicle = pool->Get(id);
    if (vehicle)
    {
        vehicle->UpdateDamage(panels, doors, lights);
        vehicle->SetTires(tires);
    }
}

// 0x000111c0
void ScrSetVehicleParamsEx(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!((CNetGame*)g_pNetGame)->GetVehiclePool())
        return;
    WORD id;
    struct
    {
        BYTE engine;
        BYTE lights;
        BYTE alarm;
        BYTE doors;
        BYTE bonnet;
        BYTE boot;
        BYTE objective;
        BYTE siren;
        BYTE doorDriver;
        BYTE doorPassenger;
        BYTE doorBackLeft;
        BYTE doorBackRight;
        BYTE windowDriver;
        BYTE windowPassenger;
        BYTE windowBackLeft;
        BYTE windowBackRight;
    } params;
    stream.Read(id);
    stream.Read((char*)&params, 16);
    CVehicle* vehicle = ((CNetGame*)g_pNetGame)->GetVehiclePool()->Get(id);
    if (vehicle)
    {
        if (params.engine == 0)
            vehicle->SetField50(0);
        else if (params.engine == 1)
            vehicle->SetField50(1);
        if (params.lights == 0)
            vehicle->SetField54(0);
        else if (params.lights == 1)
            vehicle->SetField54(1);
        if (params.doors == 0)
            vehicle->Lock(0);
        else if (params.doors == 1)
            vehicle->Lock(1);
        if (params.objective == 0)
            vehicle->SetObjective(0);
        else if (params.objective == 1)
            vehicle->SetObjective(1);
        if (params.boot == 0)
            vehicle->CallBackend6a6ae0(1, 0x11, 0);
        else if (params.boot == 1)
            vehicle->CallBackend6a6ae0(1, 0x11, 0x3f800000);
        if (params.bonnet == 0)
            vehicle->CallBackend6a6ae0(0, 0x10, 0);
        else if (params.bonnet == 1)
            vehicle->CallBackend6a6ae0(0, 0x10, 0x3f800000);
        if (params.alarm == 0)
        {
            vehicle->EnableSiren(0);
            vehicle->SetBackendWord45c(0);
        }
        else if (params.alarm == 1)
        {
            vehicle->EnableSiren(1);
            vehicle->SetBackendWord45c(20000);
        }
        if (params.siren == 0)
            vehicle->EnableSiren(0);
        else if (params.siren == 1)
            vehicle->EnableSiren(1);
        if (params.doorDriver == 0)
            vehicle->CallBackend6a6ae0(2, 10, 0);
        else if (params.doorDriver == 1)
            vehicle->CallBackend6a6ae0(2, 10, 0x3f800000);
        if (params.doorPassenger == 0)
            vehicle->CallBackend6a6ae0(3, 8, 0);
        else if (params.doorPassenger == 1)
            vehicle->CallBackend6a6ae0(3, 8, 0x3f800000);
        if (params.doorBackLeft == 0)
            vehicle->CallBackend6a6ae0(4, 11, 0);
        else if (params.doorBackLeft == 1)
            vehicle->CallBackend6a6ae0(4, 11, 0x3f800000);
        if (params.doorBackRight == 0)
            vehicle->CallBackend6a6ae0(5, 9, 0);
        else if (params.doorBackRight == 1)
            vehicle->CallBackend6a6ae0(5, 9, 0x3f800000);
        if (params.windowDriver == 0)
            vehicle->SetWindowOpenFlag(10);
        else if (params.windowDriver == 1)
            vehicle->ClearWindowOpenFlag(10);
        if (params.windowPassenger == 0)
            vehicle->SetWindowOpenFlag(8);
        else if (params.windowPassenger == 1)
            vehicle->ClearWindowOpenFlag(8);
        if (params.windowBackLeft == 0)
            vehicle->SetWindowOpenFlag(11);
        else if (params.windowBackLeft == 1)
            vehicle->ClearWindowOpenFlag(11);
        if (params.windowBackRight == 0)
            vehicle->SetWindowOpenFlag(9);
        else if (params.windowBackRight == 1)
            vehicle->ClearWindowOpenFlag(9);
    }
}

// 0x000114a0
void EnterVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD player;
    DWORD vehicle = 0;
    BYTE passenger = 0;
    BOOL passengerFlag = FALSE;
    stream.Read(player);
    stream.ReadBits((unsigned char*)&vehicle, 16, true);
    stream.Read(passenger);
    if (passenger)
        passengerFlag = TRUE;
    CRemotePlayer* remote = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetPlayer(player);
    if (remote && remote->GetDistanceToLocalPlayer() < g_vehicleMarkerDistance)
        remote->EnterVehicle((WORD)vehicle, passengerFlag);
}

// 0x000115c0
void ExitVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD player;
    DWORD vehicle = 0;
    stream.Read(player);
    stream.ReadBits((unsigned char*)&vehicle, 16, true);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    if (player <= 1004 && pool->players[player] && pool->players[player]->remote)
    {
        CRemotePlayer* remote = pool->players[player]->remote;
        if (remote->GetDistanceToLocalPlayer() < g_vehicleMarkerDistance)
            remote->ExitVehicle();
    }
}

// 0x000116b0
void EditAttachedObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int index = 0;
    stream.Read(index);
    if (g_renderObjectSelection && g_renderObjectSelection->IsEnabled())
        g_renderObjectSelection->Enable(FALSE);
    ((CObjectEdit*)g_deviceObjectEdit)->EnterEditAttachedObject(index);
}

// 0x00011770
void EditObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool playerObject = false;
    WORD id = 0xffff;
    stream.Read(playerObject);
    stream.Read(id);
    if (g_renderObjectSelection && g_renderObjectSelection->IsEnabled())
        g_renderObjectSelection->Enable(FALSE);
    if (g_renderTextDrawSelection && g_renderTextDrawSelection->IsEnabled())
        g_renderTextDrawSelection->Disable();
    if (playerObject)
        ((CObjectEdit*)g_deviceObjectEdit)->EnterEditObject(id, TRUE);
    else
        ((CObjectEdit*)g_deviceObjectEdit)->EnterEditObject(id, FALSE);
}

// 0x00011860
void SendClientCheckResponse(BYTE type, DWORD argument, BYTE result)
{
    RakNet::BitStream stream;
    stream.Write(type);
    stream.Write(argument);
    stream.Write(result);
    ((CNetGame*)g_pNetGame)->rakClient->RPC(const_cast<int*>(&g_rpcClientCheck), &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00011930
void ClientCheck(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE type = 0;
    DWORD offset = 0;
    DWORD length = 0;
    BYTE result = 0;
    DWORD argument = 0;
    stream.Read(type);
    stream.Read(argument);
    stream.ReadBits((unsigned char*)&offset, 16, true);
    stream.ReadBits((unsigned char*)&length, 16, true);
    if ((WORD)offset > 256 || (WORD)length > 256 || (WORD)length < 2)
        return;
    if (type == 0x46)
    {
        if (GameHasModelInfo(argument))
        {
            void* info = GameGetModelInfo(argument);
            if (info)
                result = ClientCheckChecksum((void*)((DWORD)info + (WORD)offset), (WORD)length);
        }
        SendClientCheckResponse(0x46, argument, result);
        return;
    }
    else if (type == 2)
    {
        if (g_pGame->GetPlayerPed())
        {
            if (g_pGame->GetPlayerPed()->IsInVehicle() && !g_pGame->GetPlayerPed()->IsPassenger())
            {
                BYTE* vehicle = *(BYTE**)(*(BYTE**)((BYTE*)g_pGame->GetPlayerPed() + 0x2a4) + 0x58c);
                if (vehicle)
                {
                    argument = *(DWORD*)(vehicle + 0x40);
                    result = 2;
                }
            }
            else
            {
                BYTE* backend = *(BYTE**)((BYTE*)g_pGame->GetPlayerPed() + 0x2a4);
                if (backend)
                {
                    argument = *(DWORD*)(backend + 0x40);
                    result = 1;
                }
            }
        }
        SendClientCheckResponse(2, argument, result);
        return;
    }
    else if (type == 0x47)
    {
        if (GameHasModelInfo(argument))
        {
            int waits = 0;
            if (!g_pGame->IsModelAvailable(argument))
            {
                g_pGame->RequestModel(argument, 2);
                g_pGame->LoadRequestedModels();
                while (!g_pGame->IsModelAvailable(argument))
                {
                    if (++waits > 1000)
                        break;
                    Sleep(1);
                }
            }
            if (g_pGame->IsModelAvailable(argument))
            {
                void* collision = GameGetModelCollision(argument);
                if (collision)
                    result = ClientCheckChecksum((void*)((DWORD)collision + (WORD)offset), (WORD)length);
                if (!GameGetModelReferenceCount(argument))
                    g_pGame->ReleaseModel(argument, 0);
            }
        }
        SendClientCheckResponse(0x47, argument, result);
        return;
    }
    else if (type == 5)
    {
        if (argument < 0x400000 || argument > 0x856e00)
            return;
        if (argument)
            result = ClientCheckChecksum((void*)(argument + (WORD)offset), (WORD)length);
        SendClientCheckResponse(5, argument, result);
        return;
    }
    else if (type == 0x45)
    {
        if (argument > 800000)
            return;
        DWORD address = (DWORD)g_clientModule + argument;
        if (address)
            result = ClientCheckChecksum((void*)(address + (WORD)offset), (WORD)length);
        SendClientCheckResponse(0x45, argument, result);
        return;
    }
    else if (type == 0x48)
    {
        SendClientCheckResponse(0x48, RakNet::GetTime(), 0);
        return;
    }
}

// 0x00011cd0
void ScrDestroyActor(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CActorPool* pool = ((CNetGame*)g_pNetGame)->GetActorPool();
    if (!pool)
        return;
    WORD id;
    stream.Read(id);
    pool->Delete(id);
}

// 0x00011d80
void ScrCustomModelRecord(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE record[94];
    memset(record, 0, sizeof(record));
    DWORD index = 0, count = 0;
    if (!g_customModels)
    {
        CCustomModels* models = new CCustomModels;
        g_customModels = models;
        models->Initialize();
        if (!g_customModels)
            return;
    }
    stream.Read(index);
    stream.Read(count);
    stream.ReadBits(record + 7, 8, true);
    stream.ReadBits(record + 8, 32, true);
    stream.ReadBits(record + 0xc, 32, true);
    stream.ReadBits(record + 0x10, 32, true);
    stream.ReadBits(record + 0x46, 32, true);
    stream.ReadBits(record + 0x4a, 32, true);
    stream.ReadBits(record + 0x4e, 32, true);
    stream.ReadBits(record + 0x52, 32, true);
    stream.ReadBits(record + 0x56, 8, true);
    stream.ReadBits(record + 0x57, 8, true);
    g_customModels->AddRecord(index, record);
    g_customModels->SetExpectedRecordCount(count);
}

// 0x00011f80
void ScrCustomModelDownload(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    char url[257];
    memset(url, 0, sizeof(url));
    BYTE status = 0;
    BYTE stage = 0;
    int length = 0;
    DWORD unpackedLength = 0;
    BYTE urlLength = 0;
    BYTE type = 0;
    DWORD hash = 0;
    BYTE chunk[4096];
    stream.Read(status);
    if (status == 0)
    {
        g_customModels->ResumeReadyWorker();
        g_customModels->AbortDownload(0, 6001, 0);
    }
    else if (status == 2)
        g_customModels->FinishDownload(0);
    else if (status == 6)
    {
        stream.Read(type);
        stream.Read(hash);
        stream.Read(urlLength);
        stream.Read(url, (int)urlLength);
        g_customModels->ResumeReadyWorker();
        g_customModels->BeginUrlDownload(type, hash, url);
    }
    else if (status == 5)
    {
        stream.Read(type);
        stream.Read(hash);
        g_customModels->ResumeReadyWorker();
        g_customModels->BeginDirectDownload(type, hash);
    }
    else if (status == 1)
    {
        stream.Read(stage);
        stream.Read(unpackedLength);
        stream.Read(length);
        if (length < 0 || length > 4096)
            return;
        stream.Read((char*)chunk, length);
        g_customModels->ProcessCompressedChunk(stage, unpackedLength, chunk, (DWORD)length);
    }
}
// 0x000121c0
void Chat(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD player;
    BYTE length;
    if (((CNetGame*)g_pNetGame)->gameState != CNetGame::StateConnected)
        return;
    char text[256];
    memset(text, 0, 256);
    stream.Read(player);
    stream.Read(length);
    stream.Read(text, length);
    text[length] = 0;
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    if (player == pool->GetLocalId())
        g_pChat->AddChatMessage(pool->GetLocalPlayerName(), pool->GetLocalPlayer()->GetColorAsARGB(), text);
    else if (player <= 1004 && pool->players[player] && pool->players[player]->remote)
        pool->players[player]->remote->Chat(text);
}

// 0x00012310
void RegisterRPCs(RakClientInterface* client)
{
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerSkillLevel), ScrSetPlayerSkillLevel);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreate3DTextLabel), ScrCreate3DTextLabel);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroy3DTextLabel), ScrDestroy3DTextLabel);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrChatBubble), ScrChatBubble);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowDialog), ScrShowDialog);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetCheckpoint), ScrSetCheckpoint);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableCheckpoint), ScrDisableCheckpoint);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetRaceCheckpoint), ScrSetRaceCheckpoint);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableRaceCheckpoint), ScrDisableRaceCheckpoint);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_netPlayersInfoRpc), UpdateScoresPingsIps);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcSrvNetStats), SrvNetStats);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGamemodeRestart), ScrGamemodeRestart);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcConnectionRejected), ConnectionRejected);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrClientMessage), ScrClientMessage);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetWorldTime), ScrSetWorldTime);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreatePickup), ScrCreatePickup);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyPickup), ScrDestroyPickup);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyWeaponPickup), ScrDestroyWeaponPickup);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_scmEventRpcId), ScmEvent);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetWeather), ScrSetWeather);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerTime), ScrSetPlayerTime);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrToggleClock), ScrToggleClock);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetIngameTimer), ScrSetIngameTimer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerAdd), ScrWorldPlayerAdd);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerDeath), ScrWorldPlayerDeath);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerRemove), ScrWorldPlayerRemove);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldVehicleAdd), ScrWorldVehicleAdd);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldVehicleRemove), ScrWorldVehicleRemove);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcDamageVehicle), DamageVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleParamsEx), ScrSetVehicleParamsEx);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localEnterVehicleRpc), EnterVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localExitVehicleRpc), ExitVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrServerJoin), ScrServerJoin);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrServerQuit), ScrServerQuit);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrInitGame), ScrInitGame);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localChatRpc), Chat);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localRequestClassRpc), RequestClass);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_localSpawnRequestRpc), RequestSpawn);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_objectEditAttachedRpc), EditAttachedObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_objectEditRpc), EditObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_objectSelectionRpc), EnterEditObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCancelEdit), ScrCancelEdit);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrUpdateCameraTarget), ScrUpdateCameraTarget);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcClientCheck), ClientCheck);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreateActor), ScrCreateActor);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyActor), ScrDestroyActor);
#if defined(DL_BUILD)
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrModelInfo), ScrCustomModelRecord);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCustomModelsReset), ScrCustomModelsReset);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrModelFile), ScrCustomModelDownload);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrFinishedDownloading), ScrCustomModelsComplete);
#endif // DL_BUILD
}
