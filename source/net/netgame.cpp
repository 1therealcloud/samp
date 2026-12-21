#include "main.h"
#include "net/netgame.h"

#include "anticheat.h"
#include "archive/ArchiveFS.h"
#include "config.h"
#include "filechecks.h"
#include "game/aimstuff.h"
#include "game/camera.h"
#include "game/custommodels.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "net/actorpool.h"
#include "net/gangzonepool.h"
#include "net/labelpool.h"
#include "net/localplayer.h"
#include "net/auth.h"
#include "net/menupool.h"
#include "net/netrpc.h"
#include "net/objectpool.h"
#include "net/pickuppool.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/scriptrpc.h"
#include "net/textdrawpool.h"
#include "net/vehiclepool.h"

#include <BitStream.h>
#include <GetTime.h>
#include <NetworkTypes.h>
#include <RakClientInterface.h>
#include <RakNetworkFactory.h>
#include <DatagramEncryption.h>
#include <stdlib.h>
#include <string.h>

#include <static_assert.h>

// 0x001179c8
const Scripting::OpcodeInfo g_netRemoveMapIconCommand = {0x164, "i"};
// 0x00117a39
#if !defined(MATCHING)
extern const char g_pedEmptyDanceAnimation[1] = {0x0};
#else
#define g_pedEmptyDanceAnimation ""
#endif
#if !defined(MATCHING)
// 0x00117a39
const char g_netEmptyShoppingSubsection[] = "";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_netEmptyShoppingSubsection@@3QBDB=??_C@_00CNPNBAHC@?$AA@")
#define g_netEmptyShoppingSubsection ""
#endif
#if defined(DL_BUILD)
#else
// 0x000E5B8C (0.3.7-r5 samp.dll)
const char "0.3.DL-R1"[] = "0.3.7-R5";
#endif
#if !defined(MATCHING)
// 0x00117bf8
const int g_netJoinRpc = 25;
#endif

// 0x00156b2c
DWORD g_netVehicleProcessCounter = 0;
// 0x00156b30
DWORD g_netPickupProcessCounter = 0;
#if defined(MATCHING)
// 0x00156b34
BYTE g_unused156B34[4] = {0};
#endif
// 0x00156b38
DWORD g_netPlayersInfoTick = 0;
#if defined(MATCHING)
// 0x00156b3c
BYTE g_unused156B3C[8] = {0};
#endif
#if defined(DL_BUILD)
#else  // DL_BUILD
// 0x000E596C (0.3.7-r5 samp.dll)
const char "{FFFFFF}SA-MP {B9C9BF}0.3.DL-R1 {FFFFFF}Started"[] = "{FFFFFF}SA-MP {B9C9BF}0.3.7-R5 {FFFFFF}Started";
#endif // DL_BUILD
#if !defined(MATCHING)
// 0x00117b98
const int g_netPlayersInfoRpc = 155;
#endif
#if !defined(MATCHING)
// 0x00117b9c
extern const float g_quaternionMatrixOne = 1.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_quaternionMatrixOne@@3MB=__real@3f800000")
#define g_quaternionMatrixOne (1.0f)
#endif

// 0x0000b610
CNetGame::CNetGame(const char* host, int port, const char* nickname, const char* password)
{
    settings = (CNetGameSettings*)calloc(1, sizeof(CNetGameSettings));
    memset(hostName, 0, 256);
    memset(hostOrIp, 0, 256);
    memcpy(hostName, "SA-MP", 6);
    strncpy(hostOrIp, host, 257);
    serverPort = port;
    rakClient = RakNetworkFactory::GetRakClientInterface();
    InitializePools();
    pools->players->SetLocalPlayerName(nickname);
#if defined(MATCHING)
    // the original also emits std::locale::id's constructor here, its user is unknown
    if (0)
        std::locale::id localeId(0);
#endif
    // Sets the key of the datagram encoding (RakNet DatagramEncryption.cpp, 0x0001f1d0).
    SetDatagramPort((unsigned short)port);

    RegisterRPCs(rakClient);
    RegisterScriptRPCs(rakClient);
    rakClient->SetPassword(password);
    for (int i = 0; i < 100; i++)
        mapIcons[i] = 0;
    g_pGame->EnableClock(false);
    g_pGame->EnableZoneDisplaying(0);
    settings->unknown01 = 0;
    settings->spawnsAvailable = 0;
    settings->nameTagLineOfSight = 1;
    settings->holdWorldTime = 1;
    settings->useCJWalk = 0;
    settings->disableEnterExits = 0;
    settings->zoneNames = 0;
    settings->instantKill = 0;
    *(DWORD*)&settings->nameTagDrawDistance = 0x42700000;
    settings->unknown22 = 1;
    settings->worldHour = 12;
    settings->worldMinute = 0;
    settings->weather = 1;
    *(DWORD*)&settings->gravity = 0x3c03126f;
    showNameTagStatus = 1;
    if (g_pConfig && g_pConfig->GetIntValue("nonametagstatus"))
        showNameTagStatus = 0;
    disableVehicleCollisions = 0;
    updateCameraTarget = 0;
    lastConnectAttempt = GetTickCount();
    SetGameState(StateWaitingToConnect);
    lanMode = 0;
    modelWaitActive = 0;
    if (g_pChat)
        g_pChat->AddDebugMessage("{FFFFFF}SA-MP {B9C9BF}0.3.DL-R1 {FFFFFF}Started");
}

// 0x00008230
void CNetGame::InitializePools()
{
    pools = (CNetGamePools*)calloc(1, sizeof(CNetGamePools));
    CObjectPool* objects = new CObjectPool;
    pools->objects = objects;
    CMenuPool* menus = new CMenuPool;
    pools->menus = menus;
    CLabelPool* labels = new CLabelPool;
    pools->labels = labels;
    CTextDrawPool* textDraws = new CTextDrawPool;
    pools->textDraws = textDraws;
    CGangZonePool* gangZones = new CGangZonePool;
    pools->gangZones = gangZones;
    CPlayerPool* players = new CPlayerPool;
    pools->players = players;
    CVehiclePool* vehicles = new CVehiclePool;
    pools->vehicles = vehicles;
    CPickupPool* pickups = new CPickupPool;
    pools->pickups = pickups;
    CActorPool* actors = new CActorPool;
    pools->actors = actors;
}

// 0x00008450
void CNetGame::InitialNotification()
{
    if (g_pChat)
        g_pChat->AddDebugMessage("{FFFFFF}SA-MP {B9C9BF}0.3.DL-R1 {FFFFFF}Started");
}

// 0x00009570
CNetGame::~CNetGame()
{
    rakClient->Disconnect(0, 0);
    UnRegisterRPCs(rakClient);
    UnRegisterScriptRPCs(rakClient);
    RakNetworkFactory::DestroyRakClientInterface(rakClient);
    CPlayerPool* players = pools->players;
    if (players)
    {
        delete players;
        pools->players = 0;
    }
    CVehiclePool* vehicles = pools->vehicles;
    if (vehicles)
    {
        delete vehicles;
        pools->vehicles = 0;
    }
    CActorPool* actors = pools->actors;
    if (actors)
    {
        delete actors;
        pools->actors = 0;
    }
    CTextDrawPool* textDraws = pools->textDraws;
    if (textDraws)
    {
        delete textDraws;
        pools->textDraws = 0;
    }
    CGangZonePool* gangZones = pools->gangZones;
    if (gangZones)
    {
        delete gangZones;
        pools->gangZones = 0;
    }
    CLabelPool* labels = pools->labels;
    if (labels)
    {
        delete labels;
        pools->labels = 0;
    }
    CPickupPool* pickups = pools->pickups;
    if (pickups)
    {
        delete pickups;
        pools->pickups = 0;
    }
    CObjectPool* objects = pools->objects;
    if (objects)
    {
        delete objects;
        pools->objects = 0;
    }
    CMenuPool* menus = pools->menus;
    if (menus)
    {
        delete menus;
        pools->menus = 0;
    }
    if (pools)
    {
        operator delete(pools);
        pools = 0;
    }
    void* savedSettings = settings;
    if (savedSettings)
    {
        operator delete(savedSettings);
        settings = 0;
    }
}

// 0x00008590
inline BYTE CNetGame::GetPacketID(Packet* packet)
{
    if (!packet)
        return 0xff;
    BYTE id = packet->data[0];
    if (id == 40)
        return packet->data[5];
    return id;
}

// 0x000085b0
BYTE CNetGame::IsTimestampedPacket(Packet* packet)
{
    if (!packet)
        return 0;
    return packet->data[0] == 40;
}

// 0x000085d0
__declspec(naked) __int64 CNetGame::GetCounter()
{
    // clang-format off
    // Do not zero-extend a typed32-bit return: native forwards both registers.
    __asm jmp RakNet::GetTime
    // clang-format on
}

// 0x000085e0
void CNetGame::InitializeGameLogic()
{
    if (settings->manualVehicleControl)
        GameApplyManualVehicleControlPatches();
    *(DWORD*)&settings->worldBounds[0] = 0x469c4000;
    *(DWORD*)&settings->worldBounds[1] = 0xc69c4000;
    *(DWORD*)&settings->worldBounds[2] = 0x469c4000;
    *(DWORD*)&settings->worldBounds[3] = 0xc69c4000;
}

// 0x00008630
void CNetGame::Connect()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    if (tick() - lastConnectAttempt > 3000)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("Connecting to %s:%d...", hostOrIp, serverPort);
        rakClient->Connect(hostOrIp, (WORD)serverPort, 0, 0, 2);
        lastConnectAttempt = tick();
        SetGameState(StateConnecting);
    }
}

// 0x000086a0
void CNetGame::SpawnScreen()
{
    if (g_pGame->GetPlayerPed()->IsInVehicle())
        g_pGame->GetPlayerPed()->WarpFromVehicle(1093.4000244140625f, -2036.5f, 82.710601806640625f);
    else
        g_pGame->GetPlayerPed()->Teleport(1133.0504150390625f, -2038.4034423828125f, 69.09999847412109375f);
    g_pGame->GetCamera()->SetPosition(1093.0f, -2036.0f, 90.0f, 0.0f, 0.0f, 0.0f);
    g_pGame->GetCamera()->LookAtPoint(384.0f, -1557.0f, 20.0f, 2);
    g_pGame->SetWorldWeather(1);
    g_pGame->EnableHUD(FALSE);
}

// 0x00008750
void CNetGame::ProcessCustomModelWait()
{
    if (g_customModels && !modelWaitActive && pools->players->GetLocalPlayer()->GetActiveState() && g_customModels->GetActiveVirtualWorld() && g_customModels->MarkResourceRequests() > 0)
    {
        modelWaitActive = 1;
        g_pGame->GetPlayerPed()->SetControllable(FALSE);
        g_pGame->GetPlayerPed()->SetCollisionFlag(FALSE);
        g_pGame->GetPlayerPed()->SetCollisionProcessed(FALSE);
        g_pGame->m_pCamera->Restore();
    }
    g_pGame->EnableHUD(FALSE);
    if (modelWaitActive)
        modelWaitTick = (DWORD)RakNet::GetTime();
}

// 0x00008810
void CNetGame::ProcessPools()
{
    if (modelWaitActive)
    {
        if ((DWORD)RakNet::GetTime() - modelWaitTick <= 1000)
            return;
        modelWaitActive = 0;
        if (GetPlayerPool()->GetLocalPlayer()->m_state.active)
        {
            g_pGame->GetPlayerPed()->SetControllable(TRUE);
            g_pGame->GetPlayerPed()->SetCollisionFlag(TRUE);
            g_pGame->GetPlayerPed()->SetCollisionProcessed(TRUE);
        }
    }
    if (settings->disableEnterExits)
    {
        CPed* ped = g_pGame->GetPlayerPed();
        if (ped && !ped->GetBackendShoppingName() && strlen(ped->GetLoadedShoppingDataSubsection()))
            ped->LoadShoppingDataSubsection(g_netEmptyShoppingSubsection);
    }
    if (GetPlayerPool())
        GetPlayerPool()->Process();
    if (GetVehiclePool() && (LONG)g_netVehicleProcessCounter > 2)
    {
        __try
        {
            GetVehiclePool()->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s004"))
        {
            // Native continues to the counter reset after a handled error.
        }
        g_netVehicleProcessCounter = 0;
    }
    else
        ++g_netVehicleProcessCounter;
    if (GetPickupPool() && (LONG)g_netPickupProcessCounter > 5)
    {
        __try
        {
            GetPickupPool()->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s005"))
        {
            // Native continues to the counter reset after a handled error.
        }
        g_netPickupProcessCounter = 0;
    }
    else
        ++g_netPickupProcessCounter;
    if (GetMenuPool())
    {
        __try
        {
            GetMenuPool()->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s006"))
        {
            // Native menu handler returns without additional cleanup.
        }
    }
}

// 0x00008a40
inline void CNetGame::Packet_RSAPublicKeyMismatch(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("Failed to initialize encryption.");
}

// 0x00008a60
inline void CNetGame::Packet_ConnectionBanned(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("You are banned from this server.");
}

// 0x00008a80
void CNetGame::Packet_ConnectionRequestAccepted(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("Server has accepted the connection.");
}
// 0x00008aa0
inline void CNetGame::Packet_NoFreeIncomingConnections(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("The server is full. Retrying...");
    SetGameState(StateWaitingToConnect);
}

// 0x00008ad0
void CNetGame::Packet_DisconnectionNotification(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("Server closed the connection.");
    if (g_renderAudioStream)
        g_renderAudioStream->Stop(true);
    rakClient->Disconnect(2000, 0);
}
STATIC_ASSERT(offsetof(Packet, length) == 8);
STATIC_ASSERT(offsetof(Packet, data) == 16);

// 0x00008b10
inline void CNetGame::Packet_InvalidPassword(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("Wrong server password.");
    rakClient->Disconnect(0, 0);
}

// 0x00008b40
void CNetGame::Packet_ModifiedPacket(Packet* packet)
{
}

// 0x00008b50
inline void CNetGame::Packet_ConnectionAttemptFailed(Packet* packet)
{
    (void)packet;
    g_pChat->AddDebugMessage("The server didn't respond. Retrying..");
    SetGameState(StateWaitingToConnect);
}

// 0x00008b80
void CNetGame::ToggleNameTagStatus()
{
    if (!showNameTagStatus)
    {
        g_pChat->AddInfoMessage("NameTag Player Status: ON");
        if (g_pConfig)
            g_pConfig->WriteIntValue("nonametagstatus", 0, FALSE);
        showNameTagStatus = 1;
    }
    else
    {
        g_pChat->AddInfoMessage("NameTag Player Status: OFF");
        if (g_pConfig)
            g_pConfig->WriteIntValue("nonametagstatus", 1, FALSE);
        showNameTagStatus = 0;
    }
}

// 0x00008c00
void CNetGame::UpdatePlayersInfo()
{
    if (GetTickCount() - g_netPlayersInfoTick > 3000)
    {
        g_netPlayersInfoTick = GetTickCount();
        RakNet::BitStream stream;
        if (rakClient)
            rakClient->RPC((int*)&g_netPlayersInfoRpc, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
    }
}

// 0x00009730
void CNetGame::Packet_UnoccupiedSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (gameState != StateConnected)
        return;
    WORD player;
    UnoccupiedSyncData data;
    memset(&data, 0, sizeof(UnoccupiedSyncData));
    stream.Read(packetId);
    stream.Read(player);
    stream.Read((char*)&data, sizeof(UnoccupiedSyncData));
    CRemotePlayer* remote = GetPlayerPool()->GetPlayer(player);
    if (remote)
        remote->UpdateUnoccupied(&data);
}

// 0x00009830
void CNetGame::Packet_BulletSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    if (gameState != StateConnected)
        return;
    BYTE packetId = 0;
    BulletSyncData data;
    DWORD player = 0;
    stream.Read(packetId);
    stream.ReadBits((BYTE*)&player, 16, true);
    stream.Read((char*)&data, 40);
    if (GetPlayerPool()->IsConnected((WORD)player))
    {
        CRemotePlayer* remote = GetPlayerPool()->GetPlayer((WORD)player);
        if (remote)
            remote->UpdateBullet(&data);
    }
}
// 0x00009930
void CNetGame::Packet_AimSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (gameState != StateConnected)
        return;
    WORD player;
    LocalAimSyncData data;
    stream.Read(packetId);
    stream.Read(player);
    stream.Read((char*)&data, 31);
    CRemotePlayer* remote = pools->players->GetPlayer(player);
    if (remote)
        remote->UpdateAim(&data);
}

// 0x00009a20
void CNetGame::Packet_PassengerSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (gameState != StateConnected)
        return;
    WORD player;
    LocalPassengerSyncData data;
    stream.Read(packetId);
    stream.Read(player);
    stream.Read((char*)&data, 24);
    CRemotePlayer* remote = pools->players->GetPlayer(player);
    if (remote)
        remote->UpdatePassenger(&data);
}

// 0x00009b10
void CNetGame::Packet_TrailerSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    if (gameState != StateConnected)
        return;
    BYTE packetId = 0;
    LocalTrailerSyncData data;
    WORD player;
    stream.Read(packetId);
    stream.Read(player);
    stream.Read((char*)&data, 54);
    CRemotePlayer* remote = pools->players->GetPlayer(player);
    if (remote)
        remote->UpdateTrailer(&data);
}

// 0x0000a1e0
void CNetGame::ResetPools()
{
    ResetVehiclePool();
    ResetActorPool();
    ResetTextDrawPool();
    ResetGangZonePool();
    ResetLabelPool();
    ResetMapIcons();
    ResetPickupPool();
    ResetObjectPool();
    ResetMenuPool();
}

// 0x0000a230
void CNetGame::ShutdownForRestart()
{
    for (WORD id = 0; id < 1004; ++id)
    {
        CRemotePlayer* remote = pools->players->GetPlayer(id);
        if (remote)
        {
            remote->SetTeam(0xff);
            remote->ResetData();
        }
    }
    pools->players->GetLocalPlayer()->ResetData();
    pools->players->GetLocalPlayer()->ToggleSpectating(FALSE);
    AimStuff::ResetLocalSkills();
    SetGameState(StateRestarting);
    pools->players->Deactivate();
    pools->players->Process();
    ResetVehiclePool();
    ResetActorPool();
    ResetTextDrawPool();
    ResetGangZonePool();
    ResetLabelPool();
    ResetMapIcons();
    ResetPickupPool();
    ResetObjectPool();
    ResetMenuPool();
    settings->disableEnterExits = 0;
    *(DWORD*)&settings->nameTagDrawDistance = 0x42700000;
    settings->worldHour = 12;
    settings->worldMinute = 0;
    settings->weather = 1;
    settings->holdWorldTime = 1;
    settings->nameTagLineOfSight = 1;
    settings->useCJWalk = 0;
    *(DWORD*)&settings->gravity = 0x3c03126f;
    settings->unknown01 = 0;
    g_pGame->SetCheckpointEnabled(0);
    g_pGame->SetRacingCheckpointEnabled(0);
    g_pGame->GetPlayerPed()->LinkToInterior(0, TRUE);
    g_pGame->ResetMoney();
    g_pGame->GetPlayerPed()->Kill();
    g_pGame->GetPlayerPed()->SetArmour(0.0f);
    g_pGame->EnableZoneDisplaying(0);
    settings->zoneNames = 0;
    PlayerColors::Initialize();
    g_pGame->SetWorldGravity(settings->gravity);
    g_pGame->SetWantedLevel(0);
    g_pGame->EnableClock(false);
    g_pChat->AddInfoMessage("The server is restarting..");
}

// 0x0000a420
#if defined(MATCHING)
extern "C" void g_OnfootSyncEhHandlersAsm();
#pragma comment(linker, "/alternatename:_g_OnfootSyncEhHandlersAsm=_OnfootSyncEhHandlers")
#endif
#if defined(MATCHING)
extern "C" void fn_15b4ed7389();
#pragma comment(linker, "/alternatename:_fn_15b4ed7389=??$ReadVector@M@BitStream@RakNet@@QAE_NAAM00@Z")
extern "C" void fn_1fc908ae3b();
#pragma comment(linker, "/alternatename:_fn_1fc908ae3b=?Read@BitStream@RakNet@@QAE_NPADH@Z")
extern "C" void fn_71cbf694c5();
#pragma comment(linker, "/alternatename:_fn_71cbf694c5=??0BitStream@RakNet@@QAE@PADI_N@Z")
extern "C" void fn_b84e6faa19();
#pragma comment(linker, "/alternatename:_fn_b84e6faa19=??1BitStream@RakNet@@QAE@XZ")
extern "C" void fn_eca8bc8aa6();
#pragma comment(linker, "/alternatename:_fn_eca8bc8aa6=?ReadBits@BitStream@RakNet@@QAE_NPAEH_N@Z")
extern "C" void fn_ee0debc7a5();
#pragma comment(linker, "/alternatename:_fn_ee0debc7a5=??$Read@_N@BitStream@RakNet@@QAE_NAA_N@Z")
extern "C" void fn_feba52e005();
#pragma comment(linker, "/alternatename:_fn_feba52e005=??$ReadNormQuat@M@BitStream@RakNet@@QAE_NAAM000@Z")
__declspec(naked) void CNetGame::Packet_OnfootSync(Packet* packet)
{
    __asm
    {
    push -1
    push offset g_OnfootSyncEhHandlersAsm + 11
    mov eax, dword ptr fs:[0]
    push eax
    mov dword ptr fs:[0], esp
    sub esp, 0x168
    push ebx
    push ebp
    push esi
    mov esi, dword ptr [esp + 0x184]
    mov eax, dword ptr [esi + 8]
    xor ebx, ebx
    push ebx
    mov ebp, ecx
    mov ecx, dword ptr [esi + 0x10]
    push eax
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_71cbf694c5
    cmp dword ptr [ebp + 0x3cd], 5
    mov dword ptr [esp + 0x17c], ebx
    mov byte ptr [esp + 0x12], bl
    mov byte ptr [esp + 0xf], bl
    mov byte ptr [esp + 0x10], bl
    jne La6bd
    mov edx, dword ptr [esi + 0x10]
    push edi
    xor eax, eax
    mov ecx, 0x11
    lea edi, [esp + 0x20]
    rep stosd
    mov dword ptr [esp + 0x1c], ebx
    cmp byte ptr [edx], 0x28
    pop edi
    jne La4ba
    push 1
    push 8
    lea eax, [esp + 0x1a]
    push eax
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 1
    push 0x20
    lea ecx, [esp + 0x20]
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
La4ba:
    push 1
    push 8
    lea edx, [esp + 0x1a]
    push edx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 1
    push 0x10
    lea eax, [esp + 0x1c]
    push eax
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    lea ecx, [esp + 0xe]
    push ecx
    lea ecx, [esp + 0x64]
    call fn_ee0debc7a5
    cmp byte ptr [esp + 0xe], bl
    je La504
    push 1
    push 0x10
    lea edx, [esp + 0x24]
    push edx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
La504:
    lea eax, [esp + 0xe]
    push eax
    lea ecx, [esp + 0x64]
    call fn_ee0debc7a5
    cmp byte ptr [esp + 0xe], bl
    je La52a
    push 1
    push 0x10
    lea ecx, [esp + 0x26]
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
La52a:
    push 1
    push 0x10
    lea edx, [esp + 0x28]
    push edx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 0xc
    lea eax, [esp + 0x26]
    push eax
    lea ecx, [esp + 0x68]
    call fn_1fc908ae3b
    lea ecx, [esp + 0x3a]
    push ecx
    lea edx, [esp + 0x3a]
    push edx
    lea eax, [esp + 0x3a]
    push eax
    lea ecx, [esp + 0x3a]
    push ecx
    lea ecx, [esp + 0x70]
    call fn_feba52e005
    push 1
    push 8
    lea edx, [esp + 0x1b]
    push edx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    mov cl, byte ptr [esp + 0x13]
    mov al, cl
    and al, 0xf
    shr cl, 4
    cmp al, 0xf
    mov dl, 0x64
    jne La592
    mov byte ptr [esp + 0x3f], dl
    jmp La5a6
La592:
    cmp al, bl
    jne La59c
    mov byte ptr [esp + 0x3f], bl
    jmp La5a6
La59c:
    mov bl, 7
    imul bl
    mov byte ptr [esp + 0x3f], al
    xor ebx, ebx
La5a6:
    cmp cl, 0xf
    jne La5b1
    mov byte ptr [esp + 0x3e], dl
    jmp La5c5
La5b1:
    cmp cl, bl
    jne La5bb
    mov byte ptr [esp + 0x3e], bl
    jmp La5c5
La5bb:
    mov al, cl
    mov cl, 7
    imul cl
    mov byte ptr [esp + 0x3e], al
La5c5:
    push 1
    push 8
    lea edx, [esp + 0x19]
    push edx
    lea ecx, [esp + 0x6c]
    mov byte ptr [esp + 0x1d], bl
    call fn_eca8bc8aa6
    mov al, byte ptr [esp + 0x40]
    mov dl, byte ptr [esp + 0x11]
    mov cl, al
    xor cl, dl
    push 1
    and cl, 0x3f
    xor al, cl
    push 8
    lea edx, [esp + 0x49]
    push edx
    lea ecx, [esp + 0x6c]
    mov byte ptr [esp + 0x4c], al
    call fn_eca8bc8aa6
    lea eax, [esp + 0x4a]
    push eax
    lea ecx, [esp + 0x4a]
    push ecx
    lea edx, [esp + 0x4a]
    push edx
    lea ecx, [esp + 0x6c]
    call fn_15b4ed7389
    lea eax, [esp + 0xf]
    push eax
    lea ecx, [esp + 0x64]
    call fn_ee0debc7a5
    cmp byte ptr [esp + 0xf], bl
    je La652
    push 1
    push 0x10
    lea ecx, [esp + 0x62]
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 0xc
    lea edx, [esp + 0x52]
    push edx
    lea ecx, [esp + 0x68]
    call fn_1fc908ae3b
    jmp La659
La652:
    mov word ptr [esp + 0x5a], 0xffff
La659:
    lea eax, [esp + 0x10]
    push eax
    lea ecx, [esp + 0x64]
    call fn_ee0debc7a5
    cmp byte ptr [esp + 0x10], bl
    je La681
    push 1
    push 0x20
    lea ecx, [esp + 0x64]
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    jmp La685
La681:
    mov dword ptr [esp + 0x5c], ebx
La685:
    mov cx, word ptr [esp + 0x14]
    cmp cx, 0x3ec
    mov edx, dword ptr [ebp + 0x3de]
    mov eax, dword ptr [edx + 8]
    ja La6bd
    movzx ecx, cx
    mov eax, dword ptr [eax + ecx*4 + 0x26]
    cmp eax, ebx
    je La6bd
    mov eax, dword ptr [eax + 8]
    cmp eax, ebx
    je La6bd
    mov edx, dword ptr [esp + 0x18]
    push edx
    lea ecx, [esp + 0x20]
    push ecx
    mov ecx, eax
    call CRemotePlayer::UpdateOnfoot
La6bd:
    lea ecx, [esp + 0x60]
    mov dword ptr [esp + 0x17c], 0xffffffff
    call fn_b84e6faa19
    mov ecx, dword ptr [esp + 0x174]
    pop esi
    pop ebp
    pop ebx
    mov dword ptr fs:[0], ecx
    add esp, 0x174
    ret 4
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
        BYTE packetId = 0;
        bool animation = false, surfing = false;
        if (gameState != StateConnected)
            goto c_end;
        LocalOnfootSyncData data;
        memset(&data, 0, sizeof(LocalOnfootSyncData));
        long timestamp = 0;
        WORD player;
        bool present;
        BYTE health;
        if (packet->data[0] == 40)
        {
            stream.Read(packetId);
            stream.Read(timestamp);
        }
        stream.Read(packetId);
        stream.Read(player);
        stream.Read(present);
        if (present)
            stream.Read(data.leftRight);
        stream.Read(present);
        if (present)
            stream.Read(data.upDown);
        stream.Read(data.keys);
        stream.Read((char*)&data.position, 12);
        stream.ReadNormQuat(data.rotation.w, data.rotation.x, data.rotation.y, data.rotation.z);
        stream.Read(health);
        BYTE armour = health & 15, pedHealth = health >> 4;
        if (armour == 15)
            data.armour = 100;
        else if (armour == 0)
            data.armour = 0;
        else
            data.armour = armour * 7;
        if (pedHealth == 15)
            data.health = 100;
        else if (pedHealth == 0)
            data.health = 0;
        else
            data.health = pedHealth * 7;
        BYTE weapon = 0;
        stream.Read(weapon);
        data.weapon = weapon;
        stream.ReadBits((BYTE*)&data.specialAction, 8, true);
        stream.ReadVector(data.speed.x, data.speed.y, data.speed.z);
        stream.Read(surfing);
        if (surfing)
        {
            stream.Read(data.surfingVehicle);
            stream.Read((char*)&data.surfingOffset, 12);
        }
        else
            data.surfingVehicle = 0xffff;
        stream.Read(animation);
        if (animation)
            stream.Read(data.animation);
        else
            data.animation = 0;
        CRemotePlayer* remote = pools->players->GetPlayer(player);
        if (remote)
            remote->UpdateOnfoot(&data, timestamp);
    c_end:;
    }
}
#else
// 0x0000a420
void CNetGame::Packet_OnfootSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    bool animation = false, surfing = false;
    if (gameState != StateConnected)
        return;
    LocalOnfootSyncData data;
    memset(&data, 0, sizeof(LocalOnfootSyncData));
    long timestamp = 0;
    WORD player;
    bool present;
    BYTE health;
    if (packet->data[0] == 40)
    {
        stream.Read(packetId);
        stream.Read(timestamp);
    }
    stream.Read(packetId);
    stream.Read(player);
    stream.Read(present);
    if (present)
        stream.Read(data.leftRight);
    stream.Read(present);
    if (present)
        stream.Read(data.upDown);
    stream.Read(data.keys);
    stream.Read((char*)&data.position, 12);
    stream.ReadNormQuat(data.rotation.w, data.rotation.x, data.rotation.y, data.rotation.z);
    stream.Read(health);
    BYTE armour = health & 15, pedHealth = health >> 4;
    if (armour == 15)
        data.armour = 100;
    else if (armour == 0)
        data.armour = 0;
    else
        data.armour = armour * 7;
    if (pedHealth == 15)
        data.health = 100;
    else if (pedHealth == 0)
        data.health = 0;
    else
        data.health = pedHealth * 7;
    BYTE weapon = 0;
    stream.Read(weapon);
    data.weapon = weapon;
    stream.ReadBits((BYTE*)&data.specialAction, 8, true);
    stream.ReadVector(data.speed.x, data.speed.y, data.speed.z);
    stream.Read(surfing);
    if (surfing)
    {
        stream.Read(data.surfingVehicle);
        stream.Read((char*)&data.surfingOffset, 12);
    }
    else
        data.surfingVehicle = 0xffff;
    stream.Read(animation);
    if (animation)
        stream.Read(data.animation);
    else
        data.animation = 0;
    CRemotePlayer* remote = pools->players->GetPlayer(player);
    if (remote)
        remote->UpdateOnfoot(&data, timestamp);
}
#endif

// 0x0000a6f0
#if defined(MATCHING)
extern "C" void g_IncarSyncEhHandlersAsm();
#pragma comment(linker, "/alternatename:_g_IncarSyncEhHandlersAsm=_IncarSyncEhHandlers")
#endif
#if defined(MATCHING)
__declspec(naked) void CNetGame::Packet_IncarSync(Packet* packet)
{
    __asm
    {
    push -1
    push offset g_IncarSyncEhHandlersAsm + 11
    mov eax, dword ptr fs:[0]
    push eax
    mov dword ptr fs:[0], esp
    sub esp, 0x168
    push ebx
    push ebp
    push esi
    mov esi, dword ptr [esp + 0x184]
    mov eax, dword ptr [esi + 8]
    xor ebx, ebx
    push ebx
    mov ebp, ecx
    mov ecx, dword ptr [esi + 0x10]
    push eax
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_71cbf694c5
    cmp dword ptr [ebp + 0x3cd], 5
    mov dword ptr [esp + 0x17c], ebx
    mov byte ptr [esp + 0xe], bl
    jne La996
    mov edx, dword ptr [esi + 0x10]
    push edi
    xor eax, eax
    mov ecx, 0xf
    lea edi, [esp + 0x24]
    rep stosd
    stosw
    stosb
    mov dword ptr [esp + 0x1c], ebx
    cmp byte ptr [edx], 0x28
    pop edi
    jne La785
    push 1
    push 8
    lea eax, [esp + 0x16]
    push eax
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 1
    push 0x20
    lea ecx, [esp + 0x20]
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
La785:
    push 1
    push 8
    lea edx, [esp + 0x16]
    push edx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 1
    push 0x10
    lea eax, [esp + 0x1c]
    push eax
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 1
    push 0x10
    lea ecx, [esp + 0x28]
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 1
    push 0x10
    lea edx, [esp + 0x2a]
    push edx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 1
    push 0x10
    lea eax, [esp + 0x2c]
    push eax
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    push 1
    push 0x10
    lea ecx, [esp + 0x2e]
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    lea edx, [esp + 0x34]
    push edx
    lea eax, [esp + 0x34]
    push eax
    lea ecx, [esp + 0x34]
    push ecx
    lea edx, [esp + 0x34]
    push edx
    lea ecx, [esp + 0x70]
    call fn_feba52e005
    push 0xc
    lea eax, [esp + 0x3c]
    push eax
    lea ecx, [esp + 0x68]
    call fn_1fc908ae3b
    lea ecx, [esp + 0x4c]
    push ecx
    lea edx, [esp + 0x4c]
    push edx
    lea eax, [esp + 0x4c]
    push eax
    lea ecx, [esp + 0x6c]
    call fn_15b4ed7389
    push 1
    push 0x10
    lea ecx, [esp + 0x18]
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
    movzx edx, word ptr [esp + 0x10]
    mov dword ptr [esp + 0x1c], edx
    push 1
    push 8
    fild dword ptr [esp + 0x24]
    lea eax, [esp + 0x17]
    push eax
    lea ecx, [esp + 0x6c]
    fstp dword ptr [esp + 0x5c]
    call fn_eca8bc8aa6
    mov cl, byte ptr [esp + 0xf]
    mov al, cl
    and al, 0xf
    shr cl, 4
    mov dl, 0x64
    cmp al, 0xf
    jne La882
    mov byte ptr [esp + 0x55], dl
    jmp La896
La882:
    cmp al, bl
    jne La88c
    mov byte ptr [esp + 0x55], bl
    jmp La896
La88c:
    mov bl, 7
    imul bl
    mov byte ptr [esp + 0x55], al
    xor ebx, ebx
La896:
    cmp cl, 0xf
    jne La8a1
    mov byte ptr [esp + 0x54], dl
    jmp La8b5
La8a1:
    cmp cl, bl
    jne La8ab
    mov byte ptr [esp + 0x54], bl
    jmp La8b5
La8ab:
    mov al, cl
    mov cl, 7
    imul cl
    mov byte ptr [esp + 0x54], al
La8b5:
    push 1
    push 8
    lea edx, [esp + 0x15]
    push edx
    lea ecx, [esp + 0x6c]
    mov byte ptr [esp + 0x19], bl
    call fn_eca8bc8aa6
    mov al, byte ptr [esp + 0x56]
    mov dl, byte ptr [esp + 0xd]
    mov cl, al
    xor cl, dl
    and cl, 0x3f
    xor al, cl
    lea edx, [esp + 0xc]
    push edx
    lea ecx, [esp + 0x64]
    mov byte ptr [esp + 0x5a], al
    call fn_ee0debc7a5
    cmp byte ptr [esp + 0xc], bl
    je La8f9
    mov byte ptr [esp + 0x57], 1
La8f9:
    lea eax, [esp + 0xc]
    push eax
    lea ecx, [esp + 0x64]
    call fn_ee0debc7a5
    cmp byte ptr [esp + 0xc], bl
    je La912
    mov byte ptr [esp + 0x58], 1
La912:
    lea ecx, [esp + 0xc]
    push ecx
    lea ecx, [esp + 0x64]
    call fn_ee0debc7a5
    cmp byte ptr [esp + 0xc], bl
    je La938
    push 1
    push 0x20
    lea edx, [esp + 0x63]
    push edx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
La938:
    lea eax, [esp + 0xc]
    push eax
    lea ecx, [esp + 0x64]
    call fn_ee0debc7a5
    cmp byte ptr [esp + 0xc], bl
    je La95e
    push 1
    push 0x10
    lea ecx, [esp + 0x61]
    push ecx
    lea ecx, [esp + 0x6c]
    call fn_eca8bc8aa6
La95e:
    mov cx, word ptr [esp + 0x14]
    cmp cx, 0x3ec
    mov edx, dword ptr [ebp + 0x3de]
    mov eax, dword ptr [edx + 8]
    ja La996
    movzx ecx, cx
    mov eax, dword ptr [eax + ecx*4 + 0x26]
    cmp eax, ebx
    je La996
    mov eax, dword ptr [eax + 8]
    cmp eax, ebx
    je La996
    mov edx, dword ptr [esp + 0x18]
    push edx
    lea ecx, [esp + 0x24]
    push ecx
    mov ecx, eax
    call CRemotePlayer::UpdateIncar
La996:
    lea ecx, [esp + 0x60]
    mov dword ptr [esp + 0x17c], 0xffffffff
    call fn_b84e6faa19
    mov ecx, dword ptr [esp + 0x174]
    pop esi
    pop ebp
    pop ebx
    mov dword ptr fs:[0], ecx
    add esp, 0x174
    ret 4
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
        BYTE weapon = 0;
        BYTE packetId = 0;
        if (gameState != StateConnected)
            goto c_end;
        LocalIncarSyncData data;
        memset(&data, 0, sizeof(LocalIncarSyncData));
        long timestamp = 0;
        WORD player, vehicleHealth;
        BYTE health;
        bool present;
        if (packet->data[0] == 40)
        {
            stream.Read(packetId);
            stream.Read(timestamp);
        }
        stream.Read(packetId);
        stream.Read(player);
        stream.Read(data.vehicle);
        stream.Read(data.leftRight);
        stream.Read(data.upDown);
        stream.Read(data.keys);
        stream.ReadNormQuat(data.rotation.w, data.rotation.x, data.rotation.y, data.rotation.z);
        stream.Read((char*)&data.position, 12);
        stream.ReadVector(data.speed.x, data.speed.y, data.speed.z);
        stream.Read(vehicleHealth);
        data.health = (float)vehicleHealth;
        stream.Read(health);
        BYTE armour = health & 15, pedHealth = health >> 4;
        if (armour == 15)
            data.armour = 100;
        else if (armour == 0)
            data.armour = 0;
        else
            data.armour = armour * 7;
        if (pedHealth == 15)
            data.pedHealth = 100;
        else if (pedHealth == 0)
            data.pedHealth = 0;
        else
            data.pedHealth = pedHealth * 7;
        stream.Read(weapon);
        data.weapon = weapon;
        stream.Read(present);
        if (present)
            data.siren = 1;
        stream.Read(present);
        if (present)
            data.landingGear = 1;
        stream.Read(present);
        if (present)
            stream.Read(data.modelData);
        stream.Read(present);
        if (present)
            stream.Read(data.trailer);
        CRemotePlayer* remote = pools->players->GetPlayer(player);
        if (remote)
            remote->UpdateIncar(&data, timestamp);
    c_end:;
    }
}
#else
// 0x0000a6f0
void CNetGame::Packet_IncarSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE weapon = 0;
    BYTE packetId = 0;
    if (gameState != StateConnected)
        return;
    LocalIncarSyncData data;
    memset(&data, 0, sizeof(LocalIncarSyncData));
    long timestamp = 0;
    WORD player, vehicleHealth;
    BYTE health;
    bool present;
    if (packet->data[0] == 40)
    {
        stream.Read(packetId);
        stream.Read(timestamp);
    }
    stream.Read(packetId);
    stream.Read(player);
    stream.Read(data.vehicle);
    stream.Read(data.leftRight);
    stream.Read(data.upDown);
    stream.Read(data.keys);
    stream.ReadNormQuat(data.rotation.w, data.rotation.x, data.rotation.y, data.rotation.z);
    stream.Read((char*)&data.position, 12);
    stream.ReadVector(data.speed.x, data.speed.y, data.speed.z);
    stream.Read(vehicleHealth);
    data.health = (float)vehicleHealth;
    stream.Read(health);
    BYTE armour = health & 15, pedHealth = health >> 4;
    if (armour == 15)
        data.armour = 100;
    else if (armour == 0)
        data.armour = 0;
    else
        data.armour = armour * 7;
    if (pedHealth == 15)
        data.pedHealth = 100;
    else if (pedHealth == 0)
        data.pedHealth = 0;
    else
        data.pedHealth = pedHealth * 7;
    stream.Read(weapon);
    data.weapon = weapon;
    stream.Read(present);
    if (present)
        data.siren = 1;
    stream.Read(present);
    if (present)
        data.landingGear = 1;
    stream.Read(present);
    if (present)
        stream.Read(data.modelData);
    stream.Read(present);
    if (present)
        stream.Read(data.trailer);
    CRemotePlayer* remote = pools->players->GetPlayer(player);
    if (remote)
        remote->UpdateIncar(&data, timestamp);
}
#endif

// 0x00009c00
void CNetGame::Packet_MarkersSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    if (gameState != StateConnected)
        return;
    BYTE packetId = 0;
    int count = 0, i = 0;
    WORD player;
    bool active;
    short x, y, z;
    CPlayerPool* players = GetPlayerPool();
    stream.Read(packetId);
    stream.Read(count);
    for (; i != count; i++)
    {
        stream.Read(player);
        stream.Read(active);
        if (active)
        {
            stream.Read(x);
            stream.Read(y);
            stream.Read(z);
        }
        if (players->IsConnected(player))
        {
            CRemotePlayer* remote = players->GetPlayer(player);
            if (!active)
                remote->SetMarkerState(FALSE);
            else
                remote->SetMarkerPosition(x, y, z);
        }
    }
}

// 0x00009df0
void CNetGame::Packet_AuthKey(Packet* packet)
{
    RakNet::BitStream input((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (gameState < 1 || gameState > 6)
        return;
    BYTE length = 0;
    char challenge[260];
    char response[260];
    input.Read(packetId);
    input.Read(length);
    input.Read(challenge, length);
    challenge[length] = 0;
    NetGenerateAuthKey(response, challenge);
    BYTE responseLength = (BYTE)strlen(response);
    RakNet::BitStream output;
    output.Write((BYTE)12);
    output.Write(responseLength);
    output.Write(response, responseLength);
    rakClient->Send(&output, SYSTEM_PRIORITY, RELIABLE, 0);
}

#if defined(MATCHING)
extern "C" void __CxxFrameHandler();
extern "C" void g_OnfootSyncEh1f390Asm();
#pragma comment(linker, "/alternatename:_g_OnfootSyncEh1f390Asm=??1BitStream@RakNet@@QAE@XZ")
#pragma code_seg(".text$x")
#pragma const_seg(".xdata$x")
// 0x00112bf0
extern "C" __declspec(naked) void OnfootSyncEhHandlers()
{
    // 0x00134bd8
    static const DWORD g_OnfootSyncEhInfo[9] = { 0xffffffff, (DWORD)OnfootSyncEhHandlers, 0x19930520, 1, (DWORD)g_OnfootSyncEhInfo, 0, 0, 0, 0 };
    // naming a deferred function defers this too, like the original handler
    static void (CNetGame::*const after)(Packet*) = &CNetGame::Packet_AuthKey;
    __asm
    {
        _emit 0x8d
        _emit 0x8d
        _emit 0xe0
        _emit 0xfe
        _emit 0xff
        _emit 0xff // lea ecx, [ebp - 0x120]
        jmp g_OnfootSyncEh1f390Asm
        mov eax, offset g_OnfootSyncEhInfo + 8
        jmp __CxxFrameHandler
    }
}
#pragma const_seg()
#pragma code_seg()
#endif
#if defined(MATCHING)
extern "C" void __CxxFrameHandler();
extern "C" void g_IncarSyncEh1f390Asm();
#pragma comment(linker, "/alternatename:_g_IncarSyncEh1f390Asm=??1BitStream@RakNet@@QAE@XZ")
#pragma code_seg(".text$x")
#pragma const_seg(".xdata$x")
// 0x00112c10
extern "C" __declspec(naked) void IncarSyncEhHandlers()
{
    // 0x00134bfc
    static const DWORD g_IncarSyncEhInfo[9] = { 0xffffffff, (DWORD)IncarSyncEhHandlers, 0x19930520, 1, (DWORD)g_IncarSyncEhInfo, 0, 0, 0, 0 };
    static void (CNetGame::*const after)(Packet*) = &CNetGame::Packet_AuthKey;
    __asm
    {
        _emit 0x8d
        _emit 0x8d
        _emit 0xe0
        _emit 0xfe
        _emit 0xff
        _emit 0xff // lea ecx, [ebp - 0x120]
        jmp g_IncarSyncEh1f390Asm
        mov eax, offset g_IncarSyncEhInfo + 8
        jmp __CxxFrameHandler
    }
}
#pragma const_seg()
#pragma code_seg()
#endif

// 0x00009fb0
void CNetGame::ResetMapIcons()
{
    for (BYTE index = 0; index < 100; index++)
    {
        if (mapIcons[index])
            RemoveMapIcon(index);
    }
}

// 0x00009ff0
void CNetGame::CreateMapIcon(BYTE index, float x, float y, float z, BYTE icon, DWORD color, int type)
{
#if defined(MATCHING)
    if (sizeof(int) == 0)
        ((std::string*)0)->erase();
#endif
    if (index >= 100)
        return;
    if (mapIcons[index])
        RemoveMapIcon(index);
    mapIcons[index] = g_pGame->CreateMarker(icon, x, y, z, color, type);
}

// 0x00008ca0
inline void CNetGame::RemoveMapIcon(BYTE index)
{
    if (index < 100)
    {
        Scripting::ProcessCommand(&g_netRemoveMapIconCommand, mapIcons[index]);
        mapIcons[index] = 0;
    }
}

// 0x00008cd0
void CNetGame::ResetPlayerPool()
{
    CPlayerPool* old = pools->players;
    if (old)
        delete old;
    CPlayerPool* created = new CPlayerPool;
    pools->players = created;
}
// 0x00008d70
void CNetGame::ResetVehiclePool()
{
    CVehiclePool* old = pools->vehicles;
    if (old)
        delete old;
    CVehiclePool* created = new CVehiclePool;
    pools->vehicles = created;
}

// 0x00008e10
void CNetGame::ResetTextDrawPool()
{
    CTextDrawPool* old = pools->textDraws;
    if (old)
        delete old;
    CTextDrawPool* created = new CTextDrawPool;
    pools->textDraws = created;
}

// 0x00008eb0
void CNetGame::ResetObjectPool()
{
    CObjectPool* old = pools->objects;
    if (old)
        delete old;
    CObjectPool* created = new CObjectPool;
    pools->objects = created;
}
// 0x00008f50
void CNetGame::ResetGangZonePool()
{
    CGangZonePool* old = pools->gangZones;
    if (old)
        delete old;
    CGangZonePool* created = new CGangZonePool;
    pools->gangZones = created;
}

// 0x00008ff0
void CNetGame::ResetPickupPool()
{
    CPickupPool* old = pools->pickups;
    if (old)
        delete old;
    CPickupPool* created = new CPickupPool;
    pools->pickups = created;
}

// 0x00009050
void CNetGame::ResetMenuPool()
{
    CMenuPool* old = pools->menus;
    if (old)
        delete old;
    CMenuPool* created = new CMenuPool;
    pools->menus = created;
}

// 0x000090e0
void CNetGame::ResetLabelPool()
{
    CLabelPool* old = pools->labels;
    if (old)
        delete old;
    CLabelPool* created = new CLabelPool;
    pools->labels = created;
}

// 0x00009180
void CNetGame::ResetActorPool()
{
    CActorPool* old = pools->actors;
    if (old)
        delete old;
    CActorPool* created = new CActorPool;
    pools->actors = created;
}

// 0x0000a9d0
void CNetGame::Packet_ConnectionLost(Packet* packet)
{
    (void)packet;
    RakClientInterface* client = rakClient;
    if (client)
        client->Disconnect(0, 0);
    g_pChat->AddDebugMessage("Lost connection to the server. Reconnecting..");
    ShutdownForRestart();
    if (pools->players)
        for (DWORD i = 0; i != 1004; ++i)
        {
            if (GetPlayerPool()->IsConnected((WORD)i))
                GetPlayerPool()->Delete((WORD)i, 0);
        }
    if (g_renderAudioStream)
        g_renderAudioStream->Stop(true);
    SetGameState(StateWaitingToConnect);
}

// 0x0000aa60
void CNetGame::Packet_ConnectionSucceeded(Packet* packet)
{
    RakNet::BitStream input((char*)packet->data, (int)packet->length, true);
    char serial[101];
    memset(serial, 0, sizeof(serial));
    BYTE packetId = 0;
    unsigned int address = 0;
    unsigned short port = 0;
    WORD player = 0;
    unsigned int challenge = 0;
    input.Read(packetId);
    input.Read(address);
    input.Read(port);
    input.Read(player);
    input.Read(challenge);
#if defined(DL_BUILD)
    challenge ^= 4062; // 0xfde
#else                  // DL_BUILD
    challenge ^= 4057; // 0xfd9
#endif                 // DL_BUILD
    if (g_pChat)
        g_pChat->AddDebugMessage("Connected. Joining the game...");
    SetGameState(StateAwaitingInit);
#if defined(DL_BUILD)
    int version = 4062; // 0xfde
#else                   // DL_BUILD
    int version = 4057; // 0xfd9
#endif                  // DL_BUILD
    BYTE mod = 1;
    BYTE nameLength = (BYTE)strlen(GetPlayerPool()->GetLocalPlayerName());
    RakNet::BitStream output;
    output.Write(version);
    output.Write(mod);
    output.Write(nameLength);
    output.Write(GetPlayerPool()->GetLocalPlayerName(), nameLength);
    output.Write(challenge);
    // GTA SA virtual address: 0x00c9236c, original serial seed string.
    NetGenerateGpci(serial, (const char*)0xc9236c, 1001);
    BYTE serialLength = (BYTE)strlen(serial);
    output.Write(serialLength);
    output.Write(serial, serialLength);
#if defined(DL_BUILD)
    output.Write((BYTE)9);
    output.Write("0.3.DL-R1", 9);
#else  // DL_BUILD
    output.Write((BYTE)8);
    output.Write("0.3.DL-R1", 8);
#endif // DL_BUILD
    output.Write(challenge);
    rakClient->RPC((int*)&g_netJoinRpc, &output, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x0000af40
void CNetGame::UpdateNetwork()
{
#if defined(MATCHING)
    if (sizeof(int) == 0)
        ((std::string*)0)->erase(0, 0);
#endif
    Packet* packet = rakClient->Receive();
    while (packet)
    {
        BYTE id = GetPacketID(packet);
        switch (id)
        {
            case 207:
                Packet_OnfootSync(packet);
                break;
            case 200:
                Packet_IncarSync(packet);
                break;
            case 211:
                Packet_PassengerSync(packet);
                break;
            case 206:
                Packet_BulletSync(packet);
                break;
            case 203:
                Packet_AimSync(packet);
                break;
            case 210:
                Packet_TrailerSync(packet);
                break;
            case 209:
                Packet_UnoccupiedSync(packet);
                break;
            case 208:
                Packet_MarkersSync(packet);
                break;
            case 12:
                Packet_AuthKey(packet);
                break;
            case 38:
                Packet_ModifiedPacket(packet);
                break;
            case 36:
                Packet_ConnectionBanned(packet);
                break;
            case 35:
                Packet_RSAPublicKeyMismatch(packet);
                break;
            case 31:
                Packet_NoFreeIncomingConnections(packet);
                break;
            case 32:
                Packet_DisconnectionNotification(packet);
                break;
            case 33:
                Packet_ConnectionLost(packet);
                break;
            case 37:
                Packet_InvalidPassword(packet);
                break;
            case 29:
                Packet_ConnectionAttemptFailed(packet);
                break;
            case 34:
                Packet_ConnectionSucceeded(packet);
                break;
        }
        rakClient->DeallocatePacket(packet);
        packet = rakClient->Receive();
    }
}

// 0x0000b290
void CNetGame::Process()
{
    ClientGetFrameElapsed();
    DWORD start = ClientIntegrityFrame(1);
    UpdateNetwork();
    CNetGameSettings* settings = this->settings;
    if (settings->holdWorldTime)
        g_pGame->SetWorldTime(settings->worldHour, settings->worldMinute);
    g_pGame->LoadAnimationsAndModels();
    if (gameState == StateConnected)
    {
        if (g_customModels && !g_customModels->GetStopFlag())
        {
            g_customModels->Process();
            ProcessCustomModelWait();
        }
        else
        {
            if (g_renderDownloadWindow && g_renderDownloadWindow->IsShown())
                g_renderDownloadWindow->Hide();
            ProcessPools();
        }
    }
    else
        SpawnScreen();
    if (gameState == StateWaitingToConnect)
        Connect();
    if ((int)(ClientIntegrityFrame(0) - start) < 1 && GameIntegrityMismatch(69, 1, 6, 12, 17, 2, 50) != 69)
        exit(0);
    if (g_clientIntegrityFrameMarker == 69 && GameIntegrityMismatch(77, 1, 6, 12, 17, 2, 50) != 69)
        exit(0);
}
