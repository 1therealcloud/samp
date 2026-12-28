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
#include "net/samprpc.h"

#include <BitStream.h>
#include <GetTime.h>
#include <NetworkTypes.h>
#include <RakClientInterface.h>
#include <RakNetworkFactory.h>
#include <DatagramEncryption.h>
#include <ttmathuint.h>
#include <stdlib.h>
#include <string.h>

#include <static_assert.h>

// 0x001179c8
const SCRIPT_COMMAND g_netRemoveMapIconCommand = {0x164, "i"};
// 0x00117a39

// 0x00156b2c
DWORD iVehiclePoolProcessFlag = 0;
// 0x00156b30
DWORD iPickupPoolProcessFlag = 0;
// 0x00156b34
DWORD g_unused156B34 = 0;
// 0x00156b38
DWORD g_netPlayersInfoTick = 0;

// 0x0000b610
CNetGame::CNetGame(const char* host, int port, const char* nickname, const char* password)
{
    m_pSettings = (CNetGameSettings*)calloc(1, sizeof(CNetGameSettings));
    memset(m_szHostName, 0, 256);
    memset(m_szHostOrIp, 0, 256);
    memcpy(m_szHostName, "SA-MP", 6);
    strncpy(m_szHostOrIp, host, 257);
    m_iPort = port;
    m_pRakClient = RakNetworkFactory::GetRakClientInterface();
    InitializePools();
    m_pPools->m_pPlayerPool->SetLocalPlayerName(nickname);
    // Sets the key of the datagram encoding (RakNet DatagramEncryption.cpp, 0x0001f1d0).
    SetDatagramPort((unsigned short)port);

    RegisterRPCs(m_pRakClient);
    RegisterScriptRPCs(m_pRakClient);
    m_pRakClient->SetPassword(password);
    for (int i = 0; i < 100; i++)
        m_dwMapIcon[i] = 0;
    pGame->EnableClock(false);
    pGame->EnableZoneNames(0);
    m_pSettings->m_iDeathDropMoney = 0;
    m_pSettings->m_iSpawnsAvailable = 0;
    m_pSettings->m_bNameTagLineOfSight = 1;
    m_pSettings->m_byteHoldTime = 1;
    m_pSettings->m_bUseCJWalk = 0;
    m_pSettings->m_bDisableEnterExits = 0;
    m_pSettings->m_bZoneNames = 0;
    m_pSettings->m_bInstagib = 0;
    *(DWORD*)&m_pSettings->m_fNameTagDrawDistance = 0x42700000;
    m_pSettings->unknown22 = 1;
    m_pSettings->m_byteWorldTime = 12;
    m_pSettings->m_byteWorldMinute = 0;
    m_pSettings->m_byteWeather = 1;
    *(DWORD*)&m_pSettings->m_fGravity = 0x3c03126f;
    m_byteShowNameTagStatus = 1;
    if (g_pConfig && g_pConfig->GetIntValue("nonametagstatus"))
        m_byteShowNameTagStatus = 0;
    m_byteDisableVehicleCollisions = 0;
    m_byteUpdateCameraTarget = 0;
    m_dwLastConnectAttempt = GetTickCount();
    SetGameState(StateWaitingToConnect);
    m_bLanMode = 0;
    m_byteModelWaitActive = 0;
    if (pChatWindow)
        pChatWindow->AddDebugMessage("{FFFFFF}SA-MP {B9C9BF}0.3.DL-R1 {FFFFFF}Started");
}

// 0x00008230
void CNetGame::InitializePools()
{
    m_pPools = (CNetGamePools*)calloc(1, sizeof(CNetGamePools));
    CObjectPool* objects = new CObjectPool;
    m_pPools->m_pObjectPool = objects;
    CMenuPool* menus = new CMenuPool;
    m_pPools->m_pMenuPool = menus;
    CLabelPool* labels = new CLabelPool;
    m_pPools->m_pLabelPool = labels;
    CTextDrawPool* textDraws = new CTextDrawPool;
    m_pPools->m_pTextDrawPool = textDraws;
    CGangZonePool* gangZones = new CGangZonePool;
    m_pPools->m_pGangZonePool = gangZones;
    CPlayerPool* players = new CPlayerPool;
    m_pPools->m_pPlayerPool = players;
    CVehiclePool* vehicles = new CVehiclePool;
    m_pPools->m_pVehiclePool = vehicles;
    CPickupPool* pickups = new CPickupPool;
    m_pPools->m_pPickupPool = pickups;
    CActorPool* actors = new CActorPool;
    m_pPools->m_pActorPool = actors;
}

// 0x00008450
void CNetGame::InitialNotification()
{
    if (pChatWindow)
        pChatWindow->AddDebugMessage("{FFFFFF}SA-MP {B9C9BF}0.3.DL-R1 {FFFFFF}Started");
}

// 0x00009570
CNetGame::~CNetGame()
{
    m_pRakClient->Disconnect(0, 0);
    UnRegisterRPCs(m_pRakClient);
    UnRegisterScriptRPCs(m_pRakClient);
    RakNetworkFactory::DestroyRakClientInterface(m_pRakClient);
    CPlayerPool* players = m_pPools->m_pPlayerPool;
    if (players)
    {
        delete players;
        m_pPools->m_pPlayerPool = 0;
    }
    CVehiclePool* vehicles = m_pPools->m_pVehiclePool;
    if (vehicles)
    {
        delete vehicles;
        m_pPools->m_pVehiclePool = 0;
    }
    CActorPool* actors = m_pPools->m_pActorPool;
    if (actors)
    {
        delete actors;
        m_pPools->m_pActorPool = 0;
    }
    CTextDrawPool* textDraws = m_pPools->m_pTextDrawPool;
    if (textDraws)
    {
        delete textDraws;
        m_pPools->m_pTextDrawPool = 0;
    }
    CGangZonePool* gangZones = m_pPools->m_pGangZonePool;
    if (gangZones)
    {
        delete gangZones;
        m_pPools->m_pGangZonePool = 0;
    }
    CLabelPool* labels = m_pPools->m_pLabelPool;
    if (labels)
    {
        delete labels;
        m_pPools->m_pLabelPool = 0;
    }
    CPickupPool* pickups = m_pPools->m_pPickupPool;
    if (pickups)
    {
        delete pickups;
        m_pPools->m_pPickupPool = 0;
    }
    CObjectPool* objects = m_pPools->m_pObjectPool;
    if (objects)
    {
        delete objects;
        m_pPools->m_pObjectPool = 0;
    }
    CMenuPool* menus = m_pPools->m_pMenuPool;
    if (menus)
    {
        delete menus;
        m_pPools->m_pMenuPool = 0;
    }
    if (m_pPools)
    {
        operator delete(m_pPools);
        m_pPools = 0;
    }
    void* savedSettings = m_pSettings;
    if (savedSettings)
    {
        operator delete(savedSettings);
        m_pSettings = 0;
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
void CNetGame::InitGameLogic()
{
    if (m_pSettings->m_bManualVehicleControl)
        GameApplyManualVehicleControlPatches();
    *(DWORD*)&m_pSettings->m_WorldBounds[0] = 0x469c4000;
    *(DWORD*)&m_pSettings->m_WorldBounds[1] = 0xc69c4000;
    *(DWORD*)&m_pSettings->m_WorldBounds[2] = 0x469c4000;
    *(DWORD*)&m_pSettings->m_WorldBounds[3] = 0xc69c4000;
}

// 0x0000b290
void CNetGame::Process()
{
    ClientGetFrameElapsed();
    DWORD start = ClientIntegrityFrame(1);
    UpdateNetwork();
    CNetGameSettings* settings = this->m_pSettings;
    if (settings->m_byteHoldTime)
        pGame->SetWorldTime(settings->m_byteWorldTime, settings->m_byteWorldMinute);
    pGame->LoadAnimationsAndModels();
    if (m_iGameState == StateConnected)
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
    if (m_iGameState == StateWaitingToConnect)
        Connect();
    if ((int)(ClientIntegrityFrame(0) - start) < 1 && GameIntegrityMismatch(69, 1, 6, 12, 17, 2, 50) != 69)
        exit(0);
    if (g_clientIntegrityFrameMarker == 69 && GameIntegrityMismatch(77, 1, 6, 12, 17, 2, 50) != 69)
        exit(0);
}

// 0x0000af40
void CNetGame::UpdateNetwork()
{
    Packet* packet = m_pRakClient->Receive();
    while (packet)
    {
        BYTE id = GetPacketID(packet);
        switch (id)
        {
            case 207:
                Packet_PlayerSync(packet);
                break;
            case 200:
                Packet_VehicleSync(packet);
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
                Packet_ConnectAttemptFailed(packet);
                break;
            case 34:
                Packet_ConnectionSucceeded(packet);
                break;
        }
        m_pRakClient->DeallocatePacket(packet);
        packet = m_pRakClient->Receive();
    }
}

// 0x00008630
void CNetGame::Connect()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    if (tick() - m_dwLastConnectAttempt > 3000)
    {
        if (pChatWindow)
            pChatWindow->AddDebugMessage("Connecting to %s:%d...", m_szHostOrIp, m_iPort);
        m_pRakClient->Connect(m_szHostOrIp, (WORD)m_iPort, 0, 0, 2);
        m_dwLastConnectAttempt = tick();
        SetGameState(StateConnecting);
    }
}

// 0x000086a0
void CNetGame::SpawnScreen()
{
    if (pGame->FindPlayerPed()->IsInVehicle())
        pGame->FindPlayerPed()->RemoveFromVehicleAndPutAt(1093.4000244140625f, -2036.5f, 82.710601806640625f);
    else
        pGame->FindPlayerPed()->TeleportTo(1133.0504150390625f, -2038.4034423828125f, 69.09999847412109375f);
    pGame->GetCamera()->SetPosition(1093.0f, -2036.0f, 90.0f, 0.0f, 0.0f, 0.0f);
    pGame->GetCamera()->LookAtPoint(384.0f, -1557.0f, 20.0f, 2);
    pGame->SetWorldWeather(1);
    pGame->DisplayHud(FALSE);
}

// 0x00008750
void CNetGame::ProcessCustomModelWait()
{
    if (g_customModels && !m_byteModelWaitActive && m_pPools->m_pPlayerPool->GetLocalPlayer()->IsActive() && g_customModels->GetActiveVirtualWorld() && g_customModels->MarkResourceRequests() > 0)
    {
        m_byteModelWaitActive = 1;
        pGame->FindPlayerPed()->TogglePlayerControllable(FALSE);
        pGame->FindPlayerPed()->SetCollisionFlag(FALSE);
        pGame->FindPlayerPed()->SetCollisionProcessed(FALSE);
        pGame->m_pGameCamera->Restore();
    }
    pGame->DisplayHud(FALSE);
    if (m_byteModelWaitActive)
        m_dwModelWaitTick = (DWORD)RakNet::GetTime();
}

// 0x00008810
void CNetGame::ProcessPools()
{
    if (m_byteModelWaitActive)
    {
        if ((DWORD)RakNet::GetTime() - m_dwModelWaitTick <= 1000)
            return;
        m_byteModelWaitActive = 0;
        if (GetPlayerPool()->GetLocalPlayer()->m_state.m_bIsActive)
        {
            pGame->FindPlayerPed()->TogglePlayerControllable(TRUE);
            pGame->FindPlayerPed()->SetCollisionFlag(TRUE);
            pGame->FindPlayerPed()->SetCollisionProcessed(TRUE);
        }
    }
    if (m_pSettings->m_bDisableEnterExits)
    {
        CPlayerPed* ped = pGame->FindPlayerPed();
        if (ped && !ped->GetShoppingName() && strlen(ped->GetLoadedShoppingDataSubsection()))
            ped->LoadShoppingDataSubsection("");
    }
    if (GetPlayerPool())
        GetPlayerPool()->Process();
    if (GetVehiclePool() && (LONG)iVehiclePoolProcessFlag > 2)
    {
        __try
        {
            GetVehiclePool()->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s004"))
        {
            // Native continues to the counter reset after a handled error.
        }
        iVehiclePoolProcessFlag = 0;
    }
    else
        ++iVehiclePoolProcessFlag;
    if (GetPickupPool() && (LONG)iPickupPoolProcessFlag > 5)
    {
        __try
        {
            GetPickupPool()->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s005"))
        {
            // Native continues to the counter reset after a handled error.
        }
        iPickupPoolProcessFlag = 0;
    }
    else
        ++iPickupPoolProcessFlag;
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
    pChatWindow->AddDebugMessage("Failed to initialize encryption.");
}

// 0x00008a60
inline void CNetGame::Packet_ConnectionBanned(Packet* packet)
{
    (void)packet;
    pChatWindow->AddDebugMessage("You are banned from this server.");
}

// 0x00008a80
void CNetGame::Packet_ConnectionRequestAccepted(Packet* packet)
{
    (void)packet;
    pChatWindow->AddDebugMessage("Server has accepted the connection.");
}
// 0x00008aa0
inline void CNetGame::Packet_NoFreeIncomingConnections(Packet* packet)
{
    (void)packet;
    pChatWindow->AddDebugMessage("The server is full. Retrying...");
    SetGameState(StateWaitingToConnect);
}

// 0x00008ad0
void CNetGame::Packet_DisconnectionNotification(Packet* packet)
{
    (void)packet;
    pChatWindow->AddDebugMessage("Server closed the connection.");
    if (g_renderAudioStream)
        g_renderAudioStream->Stop(true);
    m_pRakClient->Disconnect(2000, 0);
}
STATIC_ASSERT(offsetof(Packet, length) == 8);
STATIC_ASSERT(offsetof(Packet, data) == 16);

// 0x00008b10
inline void CNetGame::Packet_InvalidPassword(Packet* packet)
{
    (void)packet;
    pChatWindow->AddDebugMessage("Wrong server password.");
    m_pRakClient->Disconnect(0, 0);
}

// 0x00008b40
void CNetGame::Packet_ModifiedPacket(Packet* packet)
{
}

// 0x00008b50
inline void CNetGame::Packet_ConnectAttemptFailed(Packet* packet)
{
    (void)packet;
    pChatWindow->AddDebugMessage("The server didn't respond. Retrying..");
    SetGameState(StateWaitingToConnect);
}

// 0x00008b80
void CNetGame::ToggleNameTagStatus()
{
    if (!m_byteShowNameTagStatus)
    {
        pChatWindow->AddInfoMessage("NameTag Player Status: ON");
        if (g_pConfig)
            g_pConfig->WriteIntValue("nonametagstatus", 0, FALSE);
        m_byteShowNameTagStatus = 1;
    }
    else
    {
        pChatWindow->AddInfoMessage("NameTag Player Status: OFF");
        if (g_pConfig)
            g_pConfig->WriteIntValue("nonametagstatus", 1, FALSE);
        m_byteShowNameTagStatus = 0;
    }
}

// 0x00008c00
void CNetGame::UpdatePlayerScoresAndPings()
{
    if (GetTickCount() - g_netPlayersInfoTick > 3000)
    {
        g_netPlayersInfoTick = GetTickCount();
        RakNet::BitStream stream;
        if (m_pRakClient)
            m_pRakClient->RPC(RPC_UpdateScoresPingsIPs, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
    }
}

// 0x00009730
void CNetGame::Packet_UnoccupiedSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (m_iGameState != StateConnected)
        return;
    WORD player;
    UnoccupiedSyncData data;
    memset(&data, 0, sizeof(UnoccupiedSyncData));
    stream.Read(packetId);
    stream.Read(player);
    stream.Read((char*)&data, sizeof(UnoccupiedSyncData));
    CRemotePlayer* remote = GetPlayerPool()->GetAt(player);
    if (remote)
        remote->StoreUnoccupiedSyncData(&data);
}

// 0x00009830
void CNetGame::Packet_BulletSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    if (m_iGameState != StateConnected)
        return;
    BYTE packetId = 0;
    BulletSyncData data;
    DWORD player = 0;
    stream.Read(packetId);
    stream.ReadBits((BYTE*)&player, 16, true);
    stream.Read((char*)&data, 40);
    if (GetPlayerPool()->GetSlotState((WORD)player))
    {
        CRemotePlayer* remote = GetPlayerPool()->GetAt((WORD)player);
        if (remote)
            remote->StoreBulletSyncData(&data);
    }
}
// 0x00009930
void CNetGame::Packet_AimSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (m_iGameState != StateConnected)
        return;
    WORD player;
    AIM_SYNC_DATA data;
    stream.Read(packetId);
    stream.Read(player);
    stream.Read((char*)&data, 31);
    CRemotePlayer* remote = m_pPools->m_pPlayerPool->GetAt(player);
    if (remote)
        remote->UpdateAimFromSyncData(&data);
}

// 0x00009a20
void CNetGame::Packet_PassengerSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (m_iGameState != StateConnected)
        return;
    WORD player;
    PASSENGER_SYNC_DATA data;
    stream.Read(packetId);
    stream.Read(player);
    stream.Read((char*)&data, 24);
    CRemotePlayer* remote = m_pPools->m_pPlayerPool->GetAt(player);
    if (remote)
        remote->StorePassengerFullSyncData(&data);
}

// 0x00009b10
void CNetGame::Packet_TrailerSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    if (m_iGameState != StateConnected)
        return;
    BYTE packetId = 0;
    TRAILER_SYNC_DATA data;
    WORD player;
    stream.Read(packetId);
    stream.Read(player);
    stream.Read((char*)&data, 54);
    CRemotePlayer* remote = m_pPools->m_pPlayerPool->GetAt(player);
    if (remote)
        remote->StoreTrailerFullSyncData(&data);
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
void CNetGame::ShutdownForGameModeRestart()
{
    for (WORD id = 0; id < 1004; ++id)
    {
        CRemotePlayer* remote = m_pPools->m_pPlayerPool->GetAt(id);
        if (remote)
        {
            remote->SetTeam(0xff);
            remote->ResetAllSyncAttributes();
        }
    }
    m_pPools->m_pPlayerPool->GetLocalPlayer()->ResetAllSyncAttributes();
    m_pPools->m_pPlayerPool->GetLocalPlayer()->ToggleSpectating(FALSE);
    GameResetLocalPlayerSkills();
    SetGameState(StateRestarting);
    m_pPools->m_pPlayerPool->DeactivateAll();
    m_pPools->m_pPlayerPool->Process();
    ResetVehiclePool();
    ResetActorPool();
    ResetTextDrawPool();
    ResetGangZonePool();
    ResetLabelPool();
    ResetMapIcons();
    ResetPickupPool();
    ResetObjectPool();
    ResetMenuPool();
    m_pSettings->m_bDisableEnterExits = 0;
    *(DWORD*)&m_pSettings->m_fNameTagDrawDistance = 0x42700000;
    m_pSettings->m_byteWorldTime = 12;
    m_pSettings->m_byteWorldMinute = 0;
    m_pSettings->m_byteWeather = 1;
    m_pSettings->m_byteHoldTime = 1;
    m_pSettings->m_bNameTagLineOfSight = 1;
    m_pSettings->m_bUseCJWalk = 0;
    *(DWORD*)&m_pSettings->m_fGravity = 0x3c03126f;
    m_pSettings->m_iDeathDropMoney = 0;
    pGame->ToggleCheckpoints(0);
    pGame->ToggleRaceCheckpoints(0);
    pGame->FindPlayerPed()->SetInterior(0, TRUE);
    pGame->ResetLocalMoney();
    pGame->FindPlayerPed()->SetDead();
    pGame->FindPlayerPed()->SetArmour(0.0f);
    pGame->EnableZoneNames(0);
    m_pSettings->m_bZoneNames = 0;
    GameResetRadarColors();
    pGame->SetGravity(m_pSettings->m_fGravity);
    pGame->SetWantedLevel(0);
    pGame->EnableClock(false);
    pChatWindow->AddInfoMessage("The server is restarting..");
}

// 0x0000a420
void CNetGame::Packet_PlayerSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    bool surfing = false, animation = false;
    if (m_iGameState != StateConnected)
        return;
    ONFOOT_SYNC_DATA data;
    memset(&data, 0, sizeof(ONFOOT_SYNC_DATA));
    long timestamp = 0;
    WORD player;
    bool hasLeftRight, hasUpDown;
    BYTE health;
    if (packet->data[0] == 40)
    {
        stream.Read(packetId);
        stream.Read(timestamp);
    }
    stream.Read(packetId);
    stream.Read(player);
    stream.Read(hasLeftRight);
    if (hasLeftRight)
        stream.Read(data.lrAnalog);
    stream.Read(hasUpDown);
    if (hasUpDown)
        stream.Read(data.udAnalog);
    stream.Read(data.wKeys);
    stream.Read((char*)&data.vecPos, 12);
    stream.ReadNormQuat(data.quatRotation.w, data.quatRotation.x, data.quatRotation.y, data.quatRotation.z);
    stream.Read(health);
    BYTE armour = health & 15, pedHealth = health >> 4;
    if (armour == 15)
        data.byteArmour = 100;
    else if (armour == 0)
        data.byteArmour = 0;
    else
        data.byteArmour = armour * 7;
    if (pedHealth == 15)
        data.byteHealth = 100;
    else if (pedHealth == 0)
        data.byteHealth = 0;
    else
        data.byteHealth = pedHealth * 7;
    BYTE weapon = 0;
    stream.Read(weapon);
    data.byteCurrentWeapon = weapon;
    stream.ReadBits((BYTE*)&data.byteSpecialAction, 8, true);
    stream.ReadVector(data.vecMoveSpeed.X, data.vecMoveSpeed.Y, data.vecMoveSpeed.Z);
    stream.Read(surfing);
    if (surfing)
    {
        stream.Read(data.SurfVehicleId);
        stream.Read((char*)&data.vecSurfOffsets, 12);
    }
    else
        data.SurfVehicleId = 0xffff;
    stream.Read(animation);
    if (animation)
        stream.Read(data.dwAnimation);
    else
        data.dwAnimation = 0;
    CRemotePlayer* remote = m_pPools->m_pPlayerPool->GetAt(player);
    if (remote)
        remote->StoreOnFootFullSyncData(&data, timestamp);
}

// 0x0000a6f0
void CNetGame::Packet_VehicleSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    BYTE packetId = 0;
    if (m_iGameState != StateConnected)
        return;
    INCAR_SYNC_DATA data;
    memset(&data, 0, sizeof(INCAR_SYNC_DATA));
    long timestamp = 0;
    WORD player, vehicleHealth;
    BYTE health;
    bool hasSiren, hasLandingGear, hasModelData, hasTrailer;
    if (packet->data[0] == 40)
    {
        stream.Read(packetId);
        stream.Read(timestamp);
    }
    stream.Read(packetId);
    stream.Read(player);
    stream.Read(data.VehicleID);
    stream.Read(data.lrAnalog);
    stream.Read(data.udAnalog);
    stream.Read(data.wKeys);
    stream.ReadNormQuat(data.quatRotation.w, data.quatRotation.x, data.quatRotation.y, data.quatRotation.z);
    stream.Read((char*)&data.vecPos, 12);
    stream.ReadVector(data.vecMoveSpeed.X, data.vecMoveSpeed.Y, data.vecMoveSpeed.Z);
    stream.Read(vehicleHealth);
    data.fCarHealth = (float)vehicleHealth;
    stream.Read(health);
    BYTE armour = health & 15, pedHealth = health >> 4;
    if (armour == 15)
        data.bytePlayerArmour = 100;
    else if (armour == 0)
        data.bytePlayerArmour = 0;
    else
        data.bytePlayerArmour = armour * 7;
    if (pedHealth == 15)
        data.bytePlayerHealth = 100;
    else if (pedHealth == 0)
        data.bytePlayerHealth = 0;
    else
        data.bytePlayerHealth = pedHealth * 7;
    BYTE weapon = 0;
    stream.Read(weapon);
    data.byteCurrentWeapon = weapon;
    stream.Read(hasSiren);
    if (hasSiren)
        data.byteSirenOn = 1;
    stream.Read(hasLandingGear);
    if (hasLandingGear)
        data.byteLandingGearState = 1;
    stream.Read(hasModelData);
    if (hasModelData)
        stream.Read(data.dwModelData);
    stream.Read(hasTrailer);
    if (hasTrailer)
        stream.Read(data.TrailerID);
    CRemotePlayer* remote = m_pPools->m_pPlayerPool->GetAt(player);
    if (remote)
        remote->StoreInCarFullSyncData(&data, timestamp);
}

// 0x00009c00
void CNetGame::Packet_MarkersSync(Packet* packet)
{
    RakNet::BitStream stream((char*)packet->data, (int)packet->length, false);
    if (m_iGameState != StateConnected)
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
        if (players->GetSlotState(player))
        {
            CRemotePlayer* remote = players->GetAt(player);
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
    if (m_iGameState < 1 || m_iGameState > 6)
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
    m_pRakClient->Send(&output, SYSTEM_PRIORITY, RELIABLE, 0);
}

// 0x00009fb0
void CNetGame::ResetMapIcons()
{
    for (BYTE index = 0; index < 100; index++)
    {
        if (m_dwMapIcon[index])
            DisableMapIcon(index);
    }
}

// 0x00009ff0
void CNetGame::SetMapIcon(BYTE index, float x, float y, float z, BYTE icon, DWORD color, int type)
{
    if (index >= 100)
        return;
    if (m_dwMapIcon[index])
        DisableMapIcon(index);
    m_dwMapIcon[index] = pGame->CreateRadarMarkerIcon(icon, x, y, z, color, type);
}

// 0x00008ca0
inline void CNetGame::DisableMapIcon(BYTE index)
{
    if (index < 100)
    {
        ScriptCommand(&g_netRemoveMapIconCommand, m_dwMapIcon[index]);
        m_dwMapIcon[index] = 0;
    }
}

// 0x00008cd0
void CNetGame::ResetPlayerPool()
{
    CPlayerPool* old = m_pPools->m_pPlayerPool;
    if (old)
        delete old;
    CPlayerPool* created = new CPlayerPool;
    m_pPools->m_pPlayerPool = created;
}
// 0x00008d70
void CNetGame::ResetVehiclePool()
{
    CVehiclePool* old = m_pPools->m_pVehiclePool;
    if (old)
        delete old;
    CVehiclePool* created = new CVehiclePool;
    m_pPools->m_pVehiclePool = created;
}

// 0x00008e10
void CNetGame::ResetTextDrawPool()
{
    CTextDrawPool* old = m_pPools->m_pTextDrawPool;
    if (old)
        delete old;
    CTextDrawPool* created = new CTextDrawPool;
    m_pPools->m_pTextDrawPool = created;
}

// 0x00008eb0
void CNetGame::ResetObjectPool()
{
    CObjectPool* old = m_pPools->m_pObjectPool;
    if (old)
        delete old;
    CObjectPool* created = new CObjectPool;
    m_pPools->m_pObjectPool = created;
}
// 0x00008f50
void CNetGame::ResetGangZonePool()
{
    CGangZonePool* old = m_pPools->m_pGangZonePool;
    if (old)
        delete old;
    CGangZonePool* created = new CGangZonePool;
    m_pPools->m_pGangZonePool = created;
}

// 0x00008ff0
void CNetGame::ResetPickupPool()
{
    CPickupPool* old = m_pPools->m_pPickupPool;
    if (old)
        delete old;
    CPickupPool* created = new CPickupPool;
    m_pPools->m_pPickupPool = created;
}

// 0x00009050
void CNetGame::ResetMenuPool()
{
    CMenuPool* old = m_pPools->m_pMenuPool;
    if (old)
        delete old;
    CMenuPool* created = new CMenuPool;
    m_pPools->m_pMenuPool = created;
}

// 0x000090e0
void CNetGame::ResetLabelPool()
{
    CLabelPool* old = m_pPools->m_pLabelPool;
    if (old)
        delete old;
    CLabelPool* created = new CLabelPool;
    m_pPools->m_pLabelPool = created;
}

// 0x00009180
void CNetGame::ResetActorPool()
{
    CActorPool* old = m_pPools->m_pActorPool;
    if (old)
        delete old;
    CActorPool* created = new CActorPool;
    m_pPools->m_pActorPool = created;
}

// 0x0000a9d0
void CNetGame::Packet_ConnectionLost(Packet* packet)
{
    (void)packet;
    RakClientInterface* client = m_pRakClient;
    if (client)
        client->Disconnect(0, 0);
    pChatWindow->AddDebugMessage("Lost connection to the server. Reconnecting..");
    ShutdownForGameModeRestart();
    if (m_pPools->m_pPlayerPool)
        for (DWORD i = 0; i != 1004; ++i)
        {
            if (GetPlayerPool()->GetSlotState((WORD)i))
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
    challenge ^= 4062; // 0xfde
    if (pChatWindow)
        pChatWindow->AddDebugMessage("Connected. Joining the game...");
    SetGameState(StateAwaitingInit);
    int version = 4062; // 0xfde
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
    output.Write((BYTE)9);
    output.Write("0.3.DL-R1", 9);
    output.Write(challenge);
    m_pRakClient->RPC(RPC_ClientJoin, &output, HIGH_PRIORITY, RELIABLE, 0, false);
}
