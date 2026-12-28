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
#include "net/samprpc.h"

#include <BitStream.h>
#include <GetTime.h>
#include <RakClientInterface.h>
#include <StringCompressor.h>

#include <string.h>

// 0x0000e430
void DisableCheckpoint(RPCParameters* parameters)
{
    (void)parameters;
    pGame->m_checkpoints.m_bCheckpointsEnabled = 0;
}

// 0x0000e440
void DisableRaceCheckpoint(RPCParameters* parameters)
{
    (void)parameters;
    pGame->m_checkpoints.m_bRaceCheckpointsEnabled = 0;
}

// 0x0000e450
void SvrStats(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    stream.Read((char*)RakServerStats, 0x128);
}

// 0x0000e4e0
void GameModeRestart(RPCParameters* parameters)
{
    (void)parameters;
    pNetGame->ShutdownForGameModeRestart();
}

// 0x0000e4f0
void GameLoadRequestedModelsAndEndThread()
{
    pGame->LoadRequestedModels();
    _endthread();
}

// 0x0000e500
void WorldVehicleAdd(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    if (!pool)
        return;
    VEHICLE_SPAWN_INFO entry;
    memset(&entry, 0, sizeof(entry));
#pragma pack(push, 1)
    struct
    {
        BYTE components[14];
        BYTE paintjob;
        int color1, color2;
    } tuning;
#pragma pack(pop)
    memset(&tuning, 0, sizeof(tuning));
    stream.Read((char*)&entry, 40);
    stream.Read((char*)&tuning, sizeof(tuning));
    RakNet::GetTimeNS();
    if (entry.iVehicleType < 400 || entry.iVehicleType > 611)
        return;
    pool->New(&entry);
    CVehicle* vehicle = pool->GetAt(entry.VehicleID);
    if (!vehicle)
        return;
    if (entry.iVehicleType == 537)
    {
        entry.iVehicleType = 569;
        ++entry.VehicleID;
        pool->New(&entry);
        ++entry.VehicleID;
        pool->New(&entry);
        ++entry.VehicleID;
        pool->New(&entry);
    }
    else if (entry.iVehicleType == 538)
    {
        entry.iVehicleType = 570;
        ++entry.VehicleID;
        pool->New(&entry);
        ++entry.VehicleID;
        pool->New(&entry);
        ++entry.VehicleID;
        pool->New(&entry);
    }
    if (vehicle->GetVehicleSubtype() == 1)
    {
        for (int i = 0; i < 14; ++i)
            if (tuning.components[i])
                vehicle->AddComponent((WORD)(tuning.components[i] + 999));
        if (tuning.paintjob)
            vehicle->SetPaintjob((BYTE)(tuning.paintjob - 1));
    }
    if (tuning.color1 != -1 || tuning.color2 != -1)
        vehicle->SetColor(tuning.color1, tuning.color2);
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
    CObjectEdit* edit = g_deviceObjectEdit;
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
    CObjectEdit* edit = g_deviceObjectEdit;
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
    if (pNetGame)
        pNetGame->m_byteUpdateCameraTarget = (BYTE)enabled;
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
void ScrCreateActor(RPCParameters* parameters)
{
    char* input = (char*)parameters->input;
    int bitCount = parameters->numberOfBitsOfData;
    RakNet::BitStream stream(input, bitCount / 8 + 1, false);
    CActorPool* pool = pNetGame->GetActorPool();
    if (!pool)
        return;
    ActorCreateInfo info;
    memset(&info, 0, sizeof(info));
    stream.Read((char*)&info, sizeof(info));
    if (GameIsPedModel(info.model))
    {
        pool->New(&info);
        CActor* actor = pool->GetAt(info.id);
        if (!actor)
            return;
    }
}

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
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetIngameTimer);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrWorldPlayerAdd);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrWorldPlayerDeath);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrWorldPlayerRemove);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrWorldVehicleAdd);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrWorldVehicleRemove);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleParamsEx);
    client->UnregisterAsRemoteProcedureCall(RPC_RequestClass);
    client->UnregisterAsRemoteProcedureCall(RPC_RequestSpawn);
    client->UnregisterAsRemoteProcedureCall(RPC_DamageVehicle);
    client->UnregisterAsRemoteProcedureCall(RPC_EnterVehicle);
    client->UnregisterAsRemoteProcedureCall(RPC_ExitVehicle);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerSkillLevel);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrCreate3DTextLabel);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDestroy3DTextLabel);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrChatBubble);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrShowDialog);
    client->UnregisterAsRemoteProcedureCall(RPC_ServerJoin);
    client->UnregisterAsRemoteProcedureCall(RPC_ServerQuit);
    client->UnregisterAsRemoteProcedureCall(RPC_InitGame);
    client->UnregisterAsRemoteProcedureCall(RPC_Chat);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetCheckpoint);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDisableCheckpoint);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetRaceCheckpoint);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDisableRaceCheckpoint);
    client->UnregisterAsRemoteProcedureCall(RPC_UpdateScoresPingsIPs);
    client->UnregisterAsRemoteProcedureCall(RPC_SrvNetStats);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrGamemodeRestart);
    client->UnregisterAsRemoteProcedureCall(RPC_ConnectionRejected);
    client->UnregisterAsRemoteProcedureCall(RPC_ClientMessage);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetWorldTime);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrCreatePickup);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDestroyPickup);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDestroyWeaponPickup);
    client->UnregisterAsRemoteProcedureCall(RPC_ScmEvent);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetWeather);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerTime);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrToggleClock);
    client->UnregisterAsRemoteProcedureCall(RPC_EditAttachedObject);
    client->UnregisterAsRemoteProcedureCall(RPC_EditObject);
    client->UnregisterAsRemoteProcedureCall(RPC_SelectObject);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrCancelEdit);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrUpdateCameraTarget);
    client->UnregisterAsRemoteProcedureCall(RPC_ClientCheck);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrCreateActor);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDestroyActor);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrModelInfo);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrCustomModelsReset);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrModelFile);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrFinishedDownloading);
}

// The original handlers use signed bits/8+1, including an extra byte for aligned data.
// Read failures are deliberately ignored; uninitialized native output locals stay so.
// 0x0000edc0
void WorldTime(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE hour;
    stream.Read(hour);
    pNetGame->m_pSettings->m_byteWorldTime = hour;
}

// 0x0000ee60
void ClientMessage(RPCParameters* parameters)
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
    pChatWindow->AddClientMessage(color, text);
}

// 0x0000ef50
void Pickup(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int id;
    PICKUP pickup;
    stream.Read(id);
    stream.Read((char*)&pickup, sizeof(pickup));
    CPickupPool* pool = pNetGame->GetPickupPool();
    if (pool)
        pool->New(&pickup, id);
}

// 0x0000f010
void DestroyPickup(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int id;
    stream.Read(id);
    CPickupPool* pool = pNetGame->GetPickupPool();
    if (pool)
        pool->Destroy(id);
}

// 0x0000f0b0
void DestroyWeaponPickup(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE owner;
    stream.Read(owner);
    pNetGame->GetPickupPool()->DestroyDropped(owner);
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
    ProcessIncommingEvent(player, eventType, (WORD)vehicle, param2, param3);
}

// 0x0000f240
void Weather(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE weather;
    stream.Read(weather);
    pNetGame->m_pSettings->m_byteWeather = weather;
    pGame->SetWorldWeather(weather);
}

// 0x0000f2f0
void SetTimeEx(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE hour, minute;
    stream.Read(hour);
    stream.Read(minute);
    pGame->SetWorldTime(hour, minute);
    pNetGame->m_pSettings->m_byteWorldTime = hour;
    pNetGame->m_pSettings->m_byteWorldMinute = minute;
}

// 0x0000f3d0
void ToggleClock(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool enabled;
    stream.Read((BYTE&)enabled);
    pGame->EnableClock(enabled);
    if (enabled)
        pNetGame->m_pSettings->m_byteHoldTime = 0;
    else
    {
        pNetGame->m_pSettings->m_byteHoldTime = 1;
        CNetGameSettings* settings = pNetGame->m_pSettings;
        pGame->GetWorldTime(&settings->m_byteWorldTime, &settings->m_byteWorldMinute);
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
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    if (pool)
    {
        if (player == pool->GetLocalPlayerID())
        {
            CPlayerPed* ped = pGame->FindPlayerPed();
            if (ped)
                ped->SetWeaponSkill(skill, value);
        }
        else if (pool->GetSlotState(player) && pool->m_pPlayers[player])
        {
            CRemotePlayer* remote = pool->m_pPlayers[player]->m_pPlayer;
            if (remote && remote->m_state.m_pPlayerPed && remote->m_state.m_byteState)
                remote->GetPlayerPed()->SetWeaponSkill(skill, value);
        }
    }
}

// 0x0000f5e0
void ScrCreate3DTextLabel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CLabelPool* pool = pNetGame->GetLabelPool();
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
            pool->New(id, text, color, x, y, z, distance, behindWalls, player, vehicle);
    }
}

// 0x0000f790
void ScrDestroy3DTextLabel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CLabelPool* pool = pNetGame->GetLabelPool();
    if (!pool)
        return;
    WORD id;
    stream.Read(id);
    if (pool->GetSlotState(id))
        pool->Delete(id);
}

// 0x0000f850
void ScrChatBubble(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!pNetGame)
        return;
    CPlayerPool* pool = pNetGame->GetPlayerPool();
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
        if (pool->GetSlotState(player))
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


// 0x0000fbb0
void ServerJoin(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = pNetGame->GetPlayerPool();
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
        pool->New(player, name, npcFlag);
        if (color && pool->GetSlotState(player))
            pool->GetAt(player)->SetPlayerColor(color);
    }
}

// 0x0000fd40
void ServerQuit(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = pNetGame->GetPlayerPool();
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
    pGame->SetTimer(timer);
}

// 0x0000fea0
void RequestClass(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE outcome = 0;
    CLocalPlayer* local = pNetGame->GetPlayerPool()->GetLocalPlayer();
    BYTE info[LocalSpawnInfoWireSize];
    stream.Read(outcome);
    stream.Read((char*)info, sizeof(info));
    if (outcome)
    {
        local->SetSpawnInfo(info);
        local->HandleClassSelectionOutcome(TRUE);
    }
    else
        local->HandleClassSelectionOutcome(FALSE);
}

// 0x0000ff70
void RequestSpawn(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    BYTE outcome = 0;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    stream.Read(outcome);
    CLocalPlayer* local = pNetGame->GetPlayerPool()->GetLocalPlayer();
    if (outcome == 2 || (outcome && local->m_state.m_bWaitingForSpawnRequestReply))
        local->Spawn();
    else
        local->m_state.m_bWaitingForSpawnRequestReply = 0;
}

// 0x00010040
void SetCheckpoint(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float x, y, z, radius;
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(radius);
    VECTOR position = {x, y, z};
    VECTOR size = {radius, radius, radius};
    pGame->SetCheckpointInformation(&position, &size);
    pGame->m_checkpoints.m_bCheckpointsEnabled = 1;
}

// 0x00010150
void SetRaceCheckpoint(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float x, y, z;
    BYTE type;
    VECTOR position, next;
    stream.Read(type);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    position.X = x;
    position.Y = y;
    position.Z = z;
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    next.X = x;
    next.Y = y;
    next.Z = z;
    stream.Read(x);
    pGame->SetRaceCheckpointInformation(type, &position, &next, x);
    pGame->m_checkpoints.m_bRaceCheckpointsEnabled = 1;
}

// 0x000102b0
void UpdateScoresPingsIPs(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    unsigned bytes = (int)parameters->numberOfBitsOfData / 8;
    RakNet::BitStream stream((char*)input, bytes + 1, false);
    if (bytes)
    {
        unsigned count = bytes / 10;
        CPlayerPool* pool = pNetGame->GetPlayerPool();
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
                pool->UpdateScore(id, score);
                pool->UpdatePing(id, ping);
            }
        }
        if (pScoreBoard)
            pScoreBoard->UpdateList();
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
        pChatWindow->AddInfoMessage("CONNECTION REJECTED: Incorrect Version.");
    else if (reason == 2)
    {
        pChatWindow->AddInfoMessage("CONNECTION REJECTED: Unacceptable NickName");
        pChatWindow->AddInfoMessage("Please choose another nick between and 3-20 characters");
        pChatWindow->AddInfoMessage("Please use only a-z, A-Z, 0-9");
        pChatWindow->AddInfoMessage("Use /quit to exit or press ESC and select Quit Game");
    }
    else if (reason == 3)
        pChatWindow->AddInfoMessage("CONNECTION REJECTED: Bad mod version.");
    else if (reason == 4)
        pChatWindow->AddInfoMessage("CONNECTION REJECTED: Unable to allocate a player slot.");
    pNetGame->m_pRakClient->Disconnect(500, 0);
}

// 0x00010530
void InitGame(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* players = pNetGame->GetPlayerPool();
    DWORD mode = 0;
    WORD player;
    BYTE stunt, holdTime, length, models[212];
    stream.Read(*(bool*)&pNetGame->m_pSettings->m_bZoneNames);
    stream.Read(*(bool*)&pNetGame->m_pSettings->m_bUseCJWalk);
    stream.Read(*(bool*)&pNetGame->m_pSettings->unknown15);
    stream.Read(*(bool*)&pNetGame->m_pSettings->unknown39);
    stream.Read(pNetGame->m_pSettings->unknown34);
    stream.Read(*(bool*)&stunt);
    stream.Read(pNetGame->m_pSettings->m_fNameTagDrawDistance);
    stream.Read(*(bool*)&pNetGame->m_pSettings->m_bDisableEnterExits);
    stream.Read(*(bool*)&pNetGame->m_pSettings->m_bNameTagLineOfSight);
    pNetGame->m_pSettings->m_bNameTagLineOfSight = 1;
    stream.Read(*(bool*)&pNetGame->m_pSettings->m_bManualVehicleControl);
    stream.Read(pNetGame->m_pSettings->m_iSpawnsAvailable);
    stream.Read(player);
    stream.Read(*(bool*)&pNetGame->m_pSettings->m_bShowPlayerTags);
    stream.Read(pNetGame->m_pSettings->m_iPlayerMarkersMode);
    stream.Read(pNetGame->m_pSettings->m_byteWorldTime);
    stream.Read(pNetGame->m_pSettings->m_byteWeather);
    stream.Read(pNetGame->m_pSettings->m_fGravity);
    stream.Read(*(bool*)&holdTime);
    stream.Read(pNetGame->m_pSettings->m_iDeathDropMoney);
    stream.Read(*(bool*)&pNetGame->m_pSettings->m_bInstagib);
    stream.Read(g_localOnFootSendRate);
    stream.Read(g_localInCarSendRate);
    stream.Read(g_localAimSendRate);
    stream.Read(g_localSendMultiplier);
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
        if (pGame)
            pGame->DisableAutoAiming();
    }
    stream.ReadBits(&length, 8, true);
    if (length)
    {
        memset(pNetGame->m_szHostName, 0, 257);
        stream.Read(pNetGame->m_szHostName, length);
    }
    pNetGame->m_szHostName[length] = 0;
    stream.Read((char*)models, 212);
    pGame->SetRequiredVehicleModels(models);
    stream.Read(pNetGame->m_pSettings->m_bVehicleDamageFilter);
    players->SetLocalPlayerID(player);
    pGame->EnableStuntBonus(stunt);
    if (holdTime)
        pNetGame->SetLanMode(1);
    pNetGame->InitGameLogic();
    pGame->SetGravity(pNetGame->m_pSettings->m_fGravity);
    if (pNetGame->m_pSettings->m_bDisableEnterExits)
        pGame->DisableEnterExits();
    if (pNetGame->m_pSettings->m_bVehicleDamageFilter)
        GameInstallVehicleDamageFilter();
    pGame->SetWorldWeather(pNetGame->m_pSettings->m_byteWeather);
    pChatWindow->AddDebugMessage("Connected to {B9C9BF}%.64s", pNetGame->m_szHostName);
    pNetGame->m_iGameState = CNetGame::StateConnected;
    players->GetLocalPlayer()->HandleClassSelection();
}

// 0x000109d0
void WorldPlayerAdd(RPCParameters* parameters)
{
    char* input = (char*)parameters->input;
    int bitCount = parameters->numberOfBitsOfData;
    RakNet::BitStream stream(input, bitCount / 8 + 1, false);
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    WORD id;
    VECTOR position;
    BYTE style = 4;
    BYTE team = 0;
    int model = 0;
    int customModel = 0;
    float rotation = 0;
    DWORD color = 0;
    WORD skills[11];
    stream.Read(id);
    stream.Read(team);
    stream.Read(model);
    stream.Read(customModel);
    stream.Read(position.X);
    stream.Read(position.Y);
    stream.Read(position.Z);
    stream.Read(rotation);
    stream.Read(color);
    stream.Read(style);
    stream.Read((char*)skills, 22);
    if (!pool || id >= 1004 || !pool->m_bPlayerSlotState[id] || !pool->m_pPlayers[id] || !pool->m_pPlayers[id]->m_pPlayer)
        return;
    CRemotePlayer* remote = pool->m_pPlayers[id]->m_pPlayer;
    BOOL local1 = remote->Spawn(team, model, customModel, &position, rotation, color, style);
    if (!local1)
    {
        if (pChatWindow)
            pChatWindow->AddDebugMessage("Warning: Couldn't spawn player(%u)", (unsigned)id);
        return;
    }
    CPlayerPed* ped = remote->GetPlayerPed();
    if (ped)
        for (int i = 0; i != 11; ++i)
            ped->SetWeaponSkill(i, skills[i]);
    if (team != 0xff)
        remote->SetTeam(team);
    if (pool->GetPlayerInfoFlag(id))
    {
        ped = remote->GetPlayerPed();
        if (ped)
            ped->SetImmunities(0, 1, 1, 0, 0);
    }
}

// 0x00010c20
void WorldPlayerDeath(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    WORD player;
    stream.Read(player);
    if (pool && player <= 1004 && pool->m_pPlayers[player] && pool->m_pPlayers[player]->m_pPlayer)
        pool->m_pPlayers[player]->m_pPlayer->HandleDeath();
}

// 0x00010ce0
void WorldPlayerRemove(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD player = 0;
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    stream.Read((WORD&)player);
    if (pool)
    {
        CRemotePlayer* remote = pNetGame->GetPlayerPool()->GetAt((WORD)player);
        if (remote)
            remote->Remove();
    }
}

// 0x00010dc0
void WorldVehicleRemove(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!vehicles)
        return;
    WORD id;
    stream.Read(id);
    CVehicle* vehicle = vehicles->GetAt(id);
    CPlayerPool* players = pNetGame->GetPlayerPool();
    if (!vehicle || !players)
        return;
    CLocalPlayer* local = players->GetLocalPlayer();
    if (pGame->FindPlayerPed()->IsInVehicle())
    {
        if (vehicles->FindIDFromGtaPtr(pGame->FindPlayerPed()->GetGtaVehicle()) == id)
        {
            MATRIX4X4 matrix;
            pGame->FindPlayerPed()->GetMatrix(&matrix);
            pGame->FindPlayerPed()->RemoveFromVehicleAndPutAt(matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
            g_clientSkipGameFrame = 1;
        }
    }
    if (local)
    {
        CEntity* surfing = local->GetSurfingEntity();
        if (surfing == vehicles->GetAt(id))
            local->ClearSurfingState();
    }
    for (WORD player = 0; player != 1004; ++player)
        if (players->GetSlotState(player))
        {
            CRemotePlayer* remote = players->m_pPlayers[player] ? players->m_pPlayers[player]->m_pPlayer : 0;
            if (remote->GetPlayerPed() && remote->m_state.m_byteState && remote->m_state.m_pCurrentVehicle == vehicle)
                remote->OnExitVehicle();
        }
    for (WORD other = 1; other != 2000; ++other)
        if (vehicles->GetSlotState(other) && other != id)
        {
            CVehicle* car = vehicles->GetAt(other);
            if (car->GetTrailerLink() == vehicle)
            {
                vehicles->GetAt(other)->DetachTrailer();
                vehicles->GetAt(other)->SetTrailer(0);
            }
        }
    int model = vehicles->GetAt(id)->GetModelIndex();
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
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    CVehicle* vehicle = pool->GetAt(id);
    if (vehicle)
    {
        vehicle->UpdateDamage(panels, doors, lights);
        vehicle->SetWheelPopped(tires);
    }
}

// 0x000111c0
void ScrSetVehicleParamsEx(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!pNetGame->GetVehiclePool())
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
    CVehicle* vehicle = pNetGame->GetVehiclePool()->GetAt(id);
    if (vehicle)
    {
        if (params.engine == 0)
            vehicle->SetEngineState(0);
        else if (params.engine == 1)
            vehicle->SetEngineState(1);
        if (params.lights == 0)
            vehicle->SetLightsState(0);
        else if (params.lights == 1)
            vehicle->SetLightsState(1);
        if (params.doors == 0)
            vehicle->SetDoorState(0);
        else if (params.doors == 1)
            vehicle->SetDoorState(1);
        if (params.objective == 0)
            vehicle->SetObjective(0);
        else if (params.objective == 1)
            vehicle->SetObjective(1);
        if (params.boot == 0)
            vehicle->OpenDoor(1, 0x11, 0);
        else if (params.boot == 1)
            vehicle->OpenDoor(1, 0x11, 0x3f800000);
        if (params.bonnet == 0)
            vehicle->OpenDoor(0, 0x10, 0);
        else if (params.bonnet == 1)
            vehicle->OpenDoor(0, 0x10, 0x3f800000);
        if (params.alarm == 0)
        {
            vehicle->SetSirenOn(0);
            vehicle->SetAlarmState(0);
        }
        else if (params.alarm == 1)
        {
            vehicle->SetSirenOn(1);
            vehicle->SetAlarmState(20000);
        }
        if (params.siren == 0)
            vehicle->SetSirenOn(0);
        else if (params.siren == 1)
            vehicle->SetSirenOn(1);
        if (params.doorDriver == 0)
            vehicle->OpenDoor(2, 10, 0);
        else if (params.doorDriver == 1)
            vehicle->OpenDoor(2, 10, 0x3f800000);
        if (params.doorPassenger == 0)
            vehicle->OpenDoor(3, 8, 0);
        else if (params.doorPassenger == 1)
            vehicle->OpenDoor(3, 8, 0x3f800000);
        if (params.doorBackLeft == 0)
            vehicle->OpenDoor(4, 11, 0);
        else if (params.doorBackLeft == 1)
            vehicle->OpenDoor(4, 11, 0x3f800000);
        if (params.doorBackRight == 0)
            vehicle->OpenDoor(5, 9, 0);
        else if (params.doorBackRight == 1)
            vehicle->OpenDoor(5, 9, 0x3f800000);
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
    CRemotePlayer* remote = pNetGame->GetPlayerPool()->GetAt(player);
    if (remote && remote->GetDistanceFromLocalPlayer() < 200.0f)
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
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    if (player <= 1004 && pool->m_pPlayers[player] && pool->m_pPlayers[player]->m_pPlayer)
    {
        CRemotePlayer* remote = pool->m_pPlayers[player]->m_pPlayer;
        if (remote->GetDistanceFromLocalPlayer() < 200.0f)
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
    g_deviceObjectEdit->EnterEditAttachedObject(index);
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
        g_deviceObjectEdit->EnterEditObject(id, TRUE);
    else
        g_deviceObjectEdit->EnterEditObject(id, FALSE);
}

// 0x00011860
void SendClientCheckResponse(BYTE type, DWORD argument, BYTE result)
{
    RakNet::BitStream stream;
    stream.Write(type);
    stream.Write(argument);
    stream.Write(result);
    pNetGame->m_pRakClient->RPC(RPC_ClientCheck, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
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
        if (pGame->FindPlayerPed())
        {
            if (pGame->FindPlayerPed()->IsInVehicle() && !pGame->FindPlayerPed()->IsAPassenger())
            {
                VEHICLE_TYPE* vehicle = pGame->FindPlayerPed()->m_pPed->pVehicle;
                if (vehicle)
                {
                    argument = vehicle->dwPhysicalFlags;
                    result = 2;
                }
            }
            else
            {
                PED_TYPE* backend = pGame->FindPlayerPed()->m_pPed;
                if (backend)
                {
                    argument = backend->dwPhysicalFlags;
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
            if (!pGame->IsModelLoaded(argument))
            {
                pGame->RequestModel(argument, 2);
                pGame->LoadRequestedModels();
                while (!pGame->IsModelLoaded(argument))
                {
                    if (++waits > 1000)
                        break;
                    Sleep(1);
                }
            }
            if (pGame->IsModelLoaded(argument))
            {
                void* collision = GameGetModelCollision(argument);
                if (collision)
                    result = ClientCheckChecksum((void*)((DWORD)collision + (WORD)offset), (WORD)length);
                if (!GameGetModelReferenceCount(argument))
                    pGame->RemoveModel(argument, 0);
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
        DWORD address = (DWORD)hInstance + argument;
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
    CActorPool* pool = pNetGame->GetActorPool();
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
    CustomModelRecord record;
    memset(&record, 0, sizeof(record));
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
    stream.Read(record.type);
    stream.Read(record.virtualWorld);
    stream.Read(record.baseModel);
    stream.Read(record.model);
    stream.Read(record.dffHash);
    stream.Read(record.txdHash);
    stream.Read(record.dffSize);
    stream.Read(record.txdSize);
    stream.Read(record.firstHour);
    stream.Read(record.lastHour);
    g_customModels->AddRecord(index, &record);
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
    if (pNetGame->m_iGameState != CNetGame::StateConnected)
        return;
    char text[256];
    memset(text, 0, 256);
    stream.Read(player);
    stream.Read(length);
    stream.Read(text, length);
    text[length] = 0;
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    if (player == pool->GetLocalPlayerID())
        pChatWindow->AddChatMessage(pool->GetLocalPlayerName(), pool->GetLocalPlayer()->GetPlayerColorAsARGB(), text);
    else if (player <= 1004 && pool->m_pPlayers[player] && pool->m_pPlayers[player]->m_pPlayer)
        pool->m_pPlayers[player]->m_pPlayer->Say(text);
}

// 0x00012310
void RegisterRPCs(RakClientInterface* client)
{
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerSkillLevel, ScrSetPlayerSkillLevel);
    client->RegisterAsRemoteProcedureCall(RPC_ScrCreate3DTextLabel, ScrCreate3DTextLabel);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDestroy3DTextLabel, ScrDestroy3DTextLabel);
    client->RegisterAsRemoteProcedureCall(RPC_ScrChatBubble, ScrChatBubble);
    client->RegisterAsRemoteProcedureCall(RPC_ScrShowDialog, ScrShowDialog);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetCheckpoint, SetCheckpoint);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDisableCheckpoint, DisableCheckpoint);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetRaceCheckpoint, SetRaceCheckpoint);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDisableRaceCheckpoint, DisableRaceCheckpoint);
    client->RegisterAsRemoteProcedureCall(RPC_UpdateScoresPingsIPs, UpdateScoresPingsIPs);
    client->RegisterAsRemoteProcedureCall(RPC_SrvNetStats, SvrStats);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGamemodeRestart, GameModeRestart);
    client->RegisterAsRemoteProcedureCall(RPC_ConnectionRejected, ConnectionRejected);
    client->RegisterAsRemoteProcedureCall(RPC_ClientMessage, ClientMessage);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetWorldTime, WorldTime);
    client->RegisterAsRemoteProcedureCall(RPC_ScrCreatePickup, Pickup);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDestroyPickup, DestroyPickup);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDestroyWeaponPickup, DestroyWeaponPickup);
    client->RegisterAsRemoteProcedureCall(RPC_ScmEvent, ScmEvent);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetWeather, Weather);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerTime, SetTimeEx);
    client->RegisterAsRemoteProcedureCall(RPC_ScrToggleClock, ToggleClock);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetIngameTimer, ScrSetIngameTimer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrWorldPlayerAdd, WorldPlayerAdd);
    client->RegisterAsRemoteProcedureCall(RPC_ScrWorldPlayerDeath, WorldPlayerDeath);
    client->RegisterAsRemoteProcedureCall(RPC_ScrWorldPlayerRemove, WorldPlayerRemove);
    client->RegisterAsRemoteProcedureCall(RPC_ScrWorldVehicleAdd, WorldVehicleAdd);
    client->RegisterAsRemoteProcedureCall(RPC_ScrWorldVehicleRemove, WorldVehicleRemove);
    client->RegisterAsRemoteProcedureCall(RPC_DamageVehicle, DamageVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleParamsEx, ScrSetVehicleParamsEx);
    client->RegisterAsRemoteProcedureCall(RPC_EnterVehicle, EnterVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ExitVehicle, ExitVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ServerJoin, ServerJoin);
    client->RegisterAsRemoteProcedureCall(RPC_ServerQuit, ServerQuit);
    client->RegisterAsRemoteProcedureCall(RPC_InitGame, InitGame);
    client->RegisterAsRemoteProcedureCall(RPC_Chat, Chat);
    client->RegisterAsRemoteProcedureCall(RPC_RequestClass, RequestClass);
    client->RegisterAsRemoteProcedureCall(RPC_RequestSpawn, RequestSpawn);
    client->RegisterAsRemoteProcedureCall(RPC_EditAttachedObject, EditAttachedObject);
    client->RegisterAsRemoteProcedureCall(RPC_EditObject, EditObject);
    client->RegisterAsRemoteProcedureCall(RPC_SelectObject, EnterEditObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrCancelEdit, ScrCancelEdit);
    client->RegisterAsRemoteProcedureCall(RPC_ScrUpdateCameraTarget, ScrUpdateCameraTarget);
    client->RegisterAsRemoteProcedureCall(RPC_ClientCheck, ClientCheck);
    client->RegisterAsRemoteProcedureCall(RPC_ScrCreateActor, ScrCreateActor);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDestroyActor, ScrDestroyActor);
    client->RegisterAsRemoteProcedureCall(RPC_ScrModelInfo, ScrCustomModelRecord);
    client->RegisterAsRemoteProcedureCall(RPC_ScrCustomModelsReset, ScrCustomModelsReset);
    client->RegisterAsRemoteProcedureCall(RPC_ScrModelFile, ScrCustomModelDownload);
    client->RegisterAsRemoteProcedureCall(RPC_ScrFinishedDownloading, ScrCustomModelsComplete);
}
