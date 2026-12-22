#include "main.h"
#include "net/scriptrpc.h"

#include "game/actor.h"
#include "game/audio.h"
#include "game/building_removal.h"
#include "game/camera.h"
#include "game/custommodels.h"
#include "game/playerped.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "gui/textdrawselection.h"
#include "net/actorpool.h"
#include "net/gangzonepool.h"
#include "net/localplayer.h"
#include "net/menupool.h"
#include "net/netgame.h"
#include "net/netrpc.h"
#include "net/objectpool.h"
#include "net/playerinfo.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/textdrawpool.h"
#include "net/vehiclepool.h"
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>
#include <StringCompressor.h>

#include <string.h>
// 0x00118274
const Scripting::OpcodeInfo g_rpcWidescreenCommand = {0x2a3, "i"};
// 0x00118288
const Scripting::OpcodeInfo g_rpcAttachObjectToPlayerCommand = {0x69b, "iiffffff"};
// 0x0011829c
const Scripting::OpcodeInfo g_rpcExplosionCommand = {0x948, "fffii"};
// 0x001182b0
const Scripting::OpcodeInfo g_rpcPlayerOpcode052cCommand = {0x52c, "ii"};
// 0x001182c4
const Scripting::OpcodeInfo g_rpcPlayerOpcode03fdCommand = {0x3fd, "ii"};

// 0x00017860
void ScrEnableStuntBonusForPlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool enabled;
    stream.Read(enabled);
    g_pGame->EnableStuntBonus((BYTE)enabled);
}

// 0x000178f0
void ScrDisableVehicleCollisions(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool disabled = false;
    stream.Read(disabled);
    if (g_pNetGame)
        g_pNetGame->disableVehicleCollisions = (BYTE)disabled;
}

#if defined(MATCHING)
// Unreferenced in the original binary.
// 0x00017950
void ScrStub00017950(RPCParameters*)
{
}
#endif

// 0x00017960
void ScrSetPlayerShopName(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    char name[33];
    memset(name, 0, sizeof(name));
    stream.Read(name, 32);
    CPed* ped = g_pGame->GetPlayerPed();
    if (ped)
    {
        if (!strlen(name))
        {
            ped->SetBackendShoppingName(0);
            ped->LoadShoppingDataSubsection("");
        }
        else
        {
            ped->SetBackendShoppingName(name);
            ped->LoadShoppingDataSubsection(name);
        }
    }
}

// 0x00017a60
void ScrSetSpawnInfo(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = g_pNetGame->GetPlayerPool();
    BYTE info[LocalSpawnInfoWireSize];
    stream.Read((char*)info, sizeof(info));
    pool->GetLocalPlayer()->SetSpawnInfo(info);
}

// 0x00017b00
void ScrRemovePlayerFromVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    local->GetPed()->ExitVehicle();
}

// 0x00017b90
void ScrSetCameraBehindPlayer(RPCParameters* parameters)
{
    (void)parameters;
    g_pGame->GetCamera()->Restore();
}

// 0x00017ba0
void ScrResetPlayerMoney(RPCParameters* parameters)
{
    (void)parameters;
    g_pGame->ResetMoney();
}

// 0x00017bb0
void ScrResetPlayerWeapons(RPCParameters* parameters)
{
    (void)parameters;
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    local->GetPed()->ClearWeapons();
}

// The original returns immediately.
// 0x00017bd0
void ScrRpc125(RPCParameters* parameters)
{
    (void)parameters;
}

// 0x00017be0
void ScrForceClassSelection(RPCParameters* parameters)
{
    (void)parameters;
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    local->ReturnToClassSelection();
}

// 0x00017c00
void ScrStopAudioStream(RPCParameters* parameters)
{
    (void)parameters;
    if (g_renderAudioStream)
        g_renderAudioStream->Stop(false);
}

// 0x00017c20
void UnRegisterScriptRPCs(RakClientInterface* client)
{
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDisableVehicleCollisions);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrForceClassSelection);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrAttachObjectToPlayer);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrInitMenu);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrShowMenu);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrHideMenu);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerWantedLevel);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrShowTextDraw);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrHideTextDrawForPlayer);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrTextDrawSetString);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrGangZoneCreate);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrGangZoneDestroy);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrGangZoneFlash);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrGangZoneStopFlash);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrApplyAnimation);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrClearAnimations);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerSpecialAction);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrEnableStuntBonusForPlayer);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerFightingStyle);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerVelocity);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleVelocity);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerWidescreen);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleTires);
    client->UnregisterAsRemoteProcedureCall(RPC_Unknown92);
    client->UnregisterAsRemoteProcedureCall(RPC_Unknown150);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrPlayCrimeReport);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerMapIcon);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrRemovePlayerMapIcon);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerAmmo);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetGravity);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleHealth);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrAttachTrailerToVehicle);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDetachTrailerFromVehicle);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrCreateObject);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetObjectPosition);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetObjectRotation);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDestroyObject);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrCreateExplosion);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrShowPlayerNametagForPlayer);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrMoveObject);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrStopObject);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetNumberPlate);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrTogglePlayerSpectating);
    client->UnregisterAsRemoteProcedureCall(RPC_Unknown125);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrPlayerSpectatePlayer);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrPlayerSpectateVehicle);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrMoveVehicleComponent);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerShopName);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerDrunkLevel);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerArmedWeapon);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerAttachedObject);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrPlayAudioStream);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrStopAudioStream);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrRemoveBuildingForPlayer);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetSpawnInfo);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerTeam);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerName);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerSkin);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerPosition);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerPositionFindZ);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerHealth);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrPutPlayerInVehicle);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrRemovePlayerFromVehicle);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerColor);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDisplayGametext);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerInterior);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraPosition);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraLookAt);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehiclePosition);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleZAngle);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetVehicleParamsForPlayer);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetCameraBehindPlayer);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrTogglePlayerControllable);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrPlaySound);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerWorldBounds);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrGivePlayerMoney);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerFacingAngle);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrResetPlayerMoney);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrResetPlayerWeapons);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrGivePlayerWeapon);
    client->UnregisterAsRemoteProcedureCall(RPC_Unknown64);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrLinkVehicleToInterior);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrDeathMessage);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrAttachCameraToObject);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrInterpolateCamera);
    client->UnregisterAsRemoteProcedureCall(RPC_ClickTextDraw);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetObjectMaterial);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrStopObjectCameraCollision);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetActorAnimation);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrClearActorAnimations);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetActorRotation);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetActorPosition);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetActorHealth);
    client->UnregisterAsRemoteProcedureCall(RPC_Unknown48);
}

// 0x00018090
void ScrClearAnimations(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CMatrix matrix;
    CPlayerPool* pool = NULL;
    CPed* ped = NULL;
    pool = g_pNetGame->GetPlayerPool();
    if (pool)
    {
        if (id == pool->GetLocalId())
            ped = pool->GetLocalPlayer()->GetPed();
        else
        {
            if (pool->IsConnected(id))
            {
                CRemotePlayer* remote = pool->GetPlayer(id);
                if (remote)
                {
                    ped = remote->GetPed();
                    remote->m_state.scriptedAnimation = 0;
                }
            }
        }
        if (ped)
        {
            ped->GetMatrix(&matrix);
            ped->Teleport(matrix.position.x, matrix.position.y, matrix.position.z);
        }
    }
}

// 0x000181a0
void ScrSetPlayerSpecialAction(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE action;
    stream.Read(action);
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    if (players)
        players->GetLocalPlayer()->SetSpecialAction(action);
}

// 0x00018250
void ScrSetPlayerFightingStyle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE style = 0;
    stream.Read(id);
    stream.Read(style);
    CPlayerPool* pool = g_pNetGame->GetPlayerPool();
    if (pool)
    {
        CPed* ped;
        if (id == pool->GetLocalId())
            ped = pool->GetLocalPlayer()->GetPed();
        else
        {
            if (!pool->IsConnected(id))
                return;
            CRemotePlayer* remote = pool->GetPlayer(id);
            ped = remote->GetPed();
        }
        if (ped)
            ped->SetFightingStyle(style);
    }
}

// 0x00018350
void ScrSetPlayerVelocity(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CVector velocity;
    stream.Read(velocity.x);
    stream.Read(velocity.y);
    stream.Read(velocity.z);
    CPed* ped = g_pGame->GetPlayerPed();
    if (ped)
    {
        if (ped->IsOnGround())
            ped->SetFlags(ped->GetFlags() ^ 3);
        ped->SetSpeed(velocity);
    }
}

// 0x00018450
void ScrSetVehicleVelocity(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE type = 0;
    CVector velocity;
    stream.Read(type);
    stream.Read(velocity.x);
    stream.Read(velocity.y);
    stream.Read(velocity.z);
    CVehiclePool* pool = g_pNetGame->GetVehiclePool();
    CPed* ped = g_pGame->GetPlayerPed();
    if (ped && ped->IsInVehicle())
    {
        WORD id = pool->Find(ped->GetVehicle());
        if (id != 0xffff)
        {
            CVehicle* vehicle = pool->Get(id);
            if (vehicle)
            {
                if (type == 0)
                    vehicle->SetSpeed(velocity);
                else if (type == 1)
                    vehicle->SetTurnSpeed(velocity);
            }
        }
    }
}

// 0x000185c0
void ScrSetPlayerWidescreen(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE enabled;
    stream.Read(enabled);
    g_pChat->AddDebugMessage("Widescreen = %i", (int)enabled);
    Scripting::ProcessCommand(&g_rpcWidescreenCommand, (int)enabled);
}

// 0x00018670
void ScrSetVehicleTires(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE tires;
    stream.Read(id);
    stream.Read(tires);
    CVehiclePool* pool = g_pNetGame->GetVehiclePool();
    CVehicle* vehicle = pool->Get(id);
    if (pool && vehicle)
        vehicle->SetTires(tires);
}

// 0x00018750
void ScrPlayerOpcode052C(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD value;
    stream.Read(value);
    if (g_pGame->GetPlayerPed())
        Scripting::ProcessCommand(&g_rpcPlayerOpcode052cCommand, 0, value);
}

// 0x00018800
void ScrPlayerOpcode03FD(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD value;
    stream.Read(value);
    if (g_pGame->GetPlayerPed())
        Scripting::ProcessCommand(&g_rpcPlayerOpcode03fdCommand, 0, value);
}

// 0x000188b0
void ScrSetPlayerDrunkLevel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD level;
    stream.Read(level);
    CPed* ped = g_pGame->GetPlayerPed();
    if (ped)
        ped->SetDrunkLevel(level);
}

// 0x00018950
void ScrSetPlayerArmedWeapon(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPed* ped = g_pGame->GetPlayerPed();
    if (!ped)
        return;
    int weapon;
    stream.Read(weapon);
    if (weapon >= 0 && weapon <= 46)
        ped->SetArmedWeapon(weapon, 0);
}

// 0x00018a00
void ScrSetPlayerAttachedObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    PedAccessoryState info;
    memset(&info, 0, sizeof(info));
    WORD player;
    int index;
    bool create;
    stream.Read(player);
    stream.Read(index);
    stream.Read(create);
    if (create)
        stream.Read((char*)&info, 52);
    CPlayerPool* pool = g_pNetGame->GetPlayerPool();
    if (!pool)
        return;
    CPed* ped;
    if (player == pool->GetLocalId())
        ped = pool->GetLocalPlayer()->GetPed();
    else
    {
        if (!pool->IsConnected(player))
            return;
        CRemotePlayer* remote = pool->players[player] ? pool->players[player]->remote : 0;
        ped = remote->GetPed();
    }
    if (ped)
    {
        if (!create)
            ped->DeleteAccessory(index);
        else
            ped->AddAccessory(index, &info);
    }
}

// 0x00018b40
void ScrPlayCrimeReport(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD unused;
    BOOL useVehicle = 0;
    int model = 0;
    DWORD color = 0, first = 0;
    CVector position;
    stream.Read(unused);
    stream.Read(useVehicle);
    stream.Read(model);
    stream.Read(color);
    stream.Read(first);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    // Native passes a pointer to the three-word vector, not its first DWORD.
    g_pGame->ApplyPreviewAnimation(first, (DWORD)&position, useVehicle, model, color);
}

// 0x00018c80
void ScrSetPlayerSkin(RPCParameters* parameters)
{
    int model = 0;
    unsigned char* input = parameters->input;
#if defined(DL_BUILD)
    int customModel = 0;
#endif // DL_BUILD
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = g_pNetGame->GetPlayerPool();
    if (!pool)
        return;
#if defined(DL_BUILD)
    WORD id;
#else  // DL_BUILD
    DWORD id;
#endif // DL_BUILD
    stream.Read(id);
    stream.Read(model);
#if defined(DL_BUILD)
    stream.Read(customModel);
    int skin = model;
    if (customModel > 20000 && (GameIsPedModel(customModel) || (g_customModels && g_customModels->DoesExist(customModel))))
        skin = customModel;
#else  // DL_BUILD
    int skin = model;
#endif // DL_BUILD
    if (!GameIsPedModel(skin))
    {
        if (g_pChat)
            g_pChat->AddInfoMessage("Warning: SetPlayerSkin %d isn't a valid ped model.", skin);
        return;
    }
    if (id == pool->GetLocalId())
        pool->GetLocalPlayer()->GetPed()->SetModelIndex(skin);
    else if (pool->IsConnected((WORD)id))
    {
        CRemotePlayer* remote = pool->GetPlayer((WORD)id);
        if (remote->GetPed() && remote->m_state.playerState)
        {
            CPed* ped = pool->GetPlayer((WORD)id)->GetPed();
            if (ped)
                ped->SetModelIndex(skin);
        }
    }
}

// 0x00018e50
void ScrSetPlayerPosition(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    if (!players)
        return;
    CLocalPlayer* local = players->GetLocalPlayer();
    if (!local)
        return;
    CVector position;
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    local->m_state.surfingMode = 0;
    local->SetSurfingEntity(0, 0);
    local->GetPed()->Teleport(position.x, position.y, position.z);
}

// 0x00018f70
void ScrSetPlayerPositionFindZ(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    CVector position;
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    position.z = g_pGame->FindGroundZ(position.x, position.y, position.z) + 1.5f;
    local->m_state.surfingMode = 0;
    local->SetSurfingEntity(0, 0);
    local->GetPed()->Teleport(position.x, position.y, position.z);
}

// 0x00019080
void ScrSetPlayerHealth(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float health;
    stream.Read(health);
    local->GetPed()->SetHealth(health);
}

// 0x00019130
void ScrPutPlayerInVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE seat;
    stream.Read(id);
    stream.Read(seat);
    DWORD ref = g_pNetGame->GetVehiclePool()->GetRef((int)id);
    CVehicle* vehicle = g_pNetGame->GetVehiclePool()->Get(id);
    if (ref && vehicle)
        g_pGame->GetPlayerPed()->PutIntoVehicle(ref, seat);
}

// 0x00019240
void ScrSetPlayerTeam(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = g_pNetGame->GetPlayerPool();
    WORD id;
    BYTE team;
    stream.Read(id);
    stream.Read(team);
    if (id == pool->GetLocalId())
        pool->GetLocalPlayer()->SetTeam(team);
    else if (id <= 1004)
    {
        CPlayerInfo* info = pool->players[id];
        if (info && info->remote)
            info->remote->SetTeam(team);
    }
}

// 0x00019330
void ScrSetPlayerColor(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = g_pNetGame->GetPlayerPool();
    WORD player;
    DWORD color;
    stream.Read(player);
    stream.Read(color);
    if (player == pool->GetLocalId())
        pool->GetLocalPlayer()->SetColor(color);
    // The original also accepts player ID 1004.
    else if (player <= 1004)
    {
        CPlayerInfo* info = pool->players[player];
        if (info && info->remote)
            info->remote->SetColor(color);
    }
}

// 0x00019420
void ScrDisplayGametext(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    char text[256];
    memset(text, 0, sizeof(text));
    int style, time, length;
    stream.Read(style);
    stream.Read(time);
    stream.Read(length);
    if (length >= 1 && length <= 200)
    {
        stream.Read(text, length);
        text[length] = 0;
        g_pGame->DisplayGameText(text, time, style);
    }
}

// 0x00019530
void ScrSetPlayerInterior(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE interior;
    stream.Read(interior);
    g_pGame->GetPlayerPed()->LinkToInterior(interior, TRUE);
}

// 0x000195d0
void ScrSetPlayerCameraPosition(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CVector position;
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    g_pGame->GetCamera()->SetPosition(position.x, position.y, position.z, 0.0f, 0.0f, 0.0f);
}

// 0x000196a0
void ScrSetPlayerCameraLookAt(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CVector position;
    BYTE style = 0;
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    stream.Read(style);
    if (style < 1 || style > 2)
        style = 2;
    g_pGame->GetCamera()->LookAtPoint(position.x, position.y, position.z, style);
}

// 0x000197a0
void ScrSetVehiclePosition(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    float x;
    float y;
    float z;
    stream.Read(id);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    if (g_pNetGame)
    {
        CVehiclePool* pool = g_pNetGame->GetVehiclePool();
        if (pool && pool->DoesExist(id))
            g_pNetGame->GetVehiclePool()->Get(id)->Teleport(x, y, z);
    }
}

// 0x000198b0
void ScrSetVehicleZAngle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    float angle;
    stream.Read(id);
    stream.Read(angle);
    CVehiclePool* pool = g_pNetGame->GetVehiclePool();
    if (pool && id < 2000 && pool->m_bNotEmpty[id])
        pool->m_pObjects[id]->SetRotation(angle);
}

// 0x00019990
void ScrSetVehicleParamsForPlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE objective, locked;
    stream.Read(id);
    stream.Read(objective);
    stream.Read(locked);
    CVehiclePool* pool = g_pNetGame->GetVehiclePool();
    if (pool)
        pool->AssignSpecialParams(id, objective, locked);
}

// 0x00019a60
void ScrLinkVehicleToInterior(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE interior;
    stream.Read(id);
    stream.Read(interior);
    CVehiclePool* pool = g_pNetGame->GetVehiclePool();
    pool->ChangeInterior(id, interior);
}

// 0x00019b20
void ScrAttachCameraToObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CObjectPool* pool = g_pNetGame->GetObjectPool();
    if (id <= 2100 && pool->active[id])
    {
        CPlayerPool* players = g_pNetGame->GetPlayerPool();
        CLocalPlayer* local = players->GetLocalPlayer();
        local->m_state.spectateProcessed = 1;
        CEntity* object = g_pNetGame->GetObjectPool()->Get(id);
        g_pGame->GetCamera()->Attach(object);
    }
}

// 0x00019c20
void ScrInterpolateCamera(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool move = true;
    CVector from, to;
    int time;
    BYTE mode;
    stream.Read(move);
    stream.Read(from.x);
    stream.Read(from.y);
    stream.Read(from.z);
    stream.Read(to.x);
    stream.Read(to.y);
    stream.Read(to.z);
    stream.Read(time);
    stream.Read(mode);
    if (mode < 1 || mode > 2)
        mode = 2;
    if (time > 0)
    {
        CPlayerPool* players = g_pNetGame->GetPlayerPool();
        CLocalPlayer* local = players->GetLocalPlayer();
        local->m_state.spectateProcessed = 1;
        if (move)
            g_pGame->GetCamera()->SetMoveVector(&from, &to, time, mode);
        else
            g_pGame->GetCamera()->SetTrackVector(&from, &to, time, mode);
    }
}

// 0x00019dc0
void ScrTogglePlayerControllable(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE enabled;
    stream.Read(enabled);
    g_pGame->GetPlayerPed()->SetControllable(enabled);
}

// 0x00019e60
void ScrPlaySound(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int sound;
    float x;
    float y;
    float z;
    stream.Read(sound);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    g_pGame->GetAudio()->Play(sound, x, y, z);
}

// 0x00019f40
void ScrSetPlayerWorldBounds(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    stream.Read(g_pNetGame->settings->worldBounds[0]);
    stream.Read(g_pNetGame->settings->worldBounds[1]);
    stream.Read(g_pNetGame->settings->worldBounds[2]);
    stream.Read(g_pNetGame->settings->worldBounds[3]);
}

// 0x0001a030
void ScrGivePlayerMoney(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int amount;
    stream.Read(amount);
    g_pGame->IncreasePlayerMoney(amount);
}

// 0x0001a0d0
void ScrSetPlayerFacingAngle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float angle;
    stream.Read(angle);
    g_pGame->GetPlayerPed()->SetRotation(angle);
}

// 0x0001a170
void ScrGivePlayerWeapon(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int weapon, ammo;
    stream.Read(weapon);
    stream.Read(ammo);
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    players->GetLocalPlayer()->GetPed()->GiveWeapon(weapon, ammo);
}

// 0x0001a230
void ScrRpc64(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD ignored;
    stream.Read(ignored);
}

// 0x0001a2c0
void ScrSetPlayerMapIcon(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE id;
    BYTE icon;
    DWORD color;
    float position[3];
    BYTE type;
    stream.Read(id);
    stream.Read(position[0]);
    stream.Read(position[1]);
    stream.Read(position[2]);
    stream.Read(icon);
    stream.Read(color);
    stream.Read(type);
    g_pNetGame->CreateMapIcon(id, position[0], position[1], position[2], icon, color, type);
}

// 0x0001a3e0
void ScrRemovePlayerMapIcon(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE id;
    stream.Read(id);
    g_pNetGame->RemoveMapIcon(id);
}

// 0x0001a480
void ScrApplyAnimation(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE libraryLength;
    BYTE nameLength;
    char library[256];
    char name[256];
    float speed;
    bool loop, lockX, lockY, freeze;
    int time;
    CPlayerPool* pool = NULL;
    CPed* ped = NULL;
    memset(library, 0, 256);
    memset(name, 0, 256);
    stream.Read(id);
    stream.Read(libraryLength);
    stream.Read(library, libraryLength);
    stream.Read(nameLength);
    stream.Read(name, nameLength);
    stream.Read(speed);
    stream.Read(loop);
    stream.Read(lockX);
    stream.Read(lockY);
    stream.Read(freeze);
    stream.Read(time);
    library[libraryLength] = 0;
    name[nameLength] = 0;
    pool = g_pNetGame->GetPlayerPool();
    if (pool)
    {
        if (id == pool->GetLocalId())
            ped = pool->GetLocalPlayer()->GetPed();
        else
        {
            if (pool->IsConnected(id))
            {
                CRemotePlayer* remote = pool->GetPlayer(id);
                if (remote)
                {
                    ped = remote->GetPed();
                    remote->m_state.scriptedAnimation = 1;
                }
            }
        }
        if (ped)
            ped->ApplyAnimation(name, library, speed, (int)loop, (int)lockX, (int)lockY, (int)freeze, (int)time);
    }
}

// 0x0001a690
void ScrSetPlayerArmor(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float armour;
    stream.Read(armour);
    local->GetPed()->SetArmour(armour);
}

// 0x0001a740
void ScrSetPlayerAmmo(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CLocalPlayer* local = g_pNetGame->GetPlayerPool()->GetLocalPlayer();
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE weapon;
    WORD ammo;
    stream.Read(weapon);
    stream.Read(ammo);
    local->GetPed()->SetWeaponAmmo(weapon, ammo);
}

// 0x0001a800
void ScrSetGravity(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float gravity;
    stream.Read(gravity);
    g_pGame->SetWorldGravity(gravity);
}

// 0x0001a8a0
void ScrSetVehicleHealth(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    float health;
    stream.Read(id);
    stream.Read(health);
    CVehiclePool* pool = g_pNetGame->GetVehiclePool();
    if (pool && pool->DoesExist(id))
    {
        CVehicle* vehicle = g_pNetGame->GetVehiclePool()->Get(id);
        if (vehicle)
            vehicle->SetHealth(health);
    }
}

// 0x0001a980
void ScrAttachTrailerToVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!g_pNetGame->GetVehiclePool())
        return;
    WORD trailerId, tractorId;
    stream.Read(trailerId);
    stream.Read(tractorId);
    CVehiclePool* pool = g_pNetGame->GetVehiclePool();
    CVehicle *trailer = pool->Get(trailerId), *tractor = pool->Get(tractorId);
    if (trailer && tractor)
    {
        tractor->SetTrailer(trailer);
        tractor->AttachTrailer();
    }
}

// 0x0001aac0
void ScrDetachTrailerFromVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    unsigned bits = parameters->numberOfBitsOfData;
    if (!g_pNetGame->GetVehiclePool())
        return;
    RakNet::BitStream stream((char*)input, (int)bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CVehicle* vehicle = g_pNetGame->GetVehiclePool()->Get(id);
    if (vehicle)
    {
        vehicle->DetachTrailer();
        vehicle->SetTrailer(0);
    }
}

// 0x0001aba0
void ObjectReadMaterials(BYTE count, CObject* object, RakNet::BitStream* stream)
{
    DWORD color = 0;
    BYTE length = 0, type, index, size, fontSize, bold, alignment;
    WORD model;
    DWORD fontColor, backgroundColor;
    char dictionary[257], texture[257], font[257], text[2049];
    for (unsigned left = count; left; --left)
    {
        memset(dictionary, 0, sizeof(dictionary));
        memset(texture, 0, sizeof(texture));
        memset(font, 0, sizeof(font));
        memset(text, 0, sizeof(text));
        stream->Read(type);
        if (type == 1)
        {
            stream->Read(index);
            stream->Read(model);
            stream->Read(length);
            stream->Read(dictionary, length);
            stream->Read(length);
            stream->Read(texture, length);
            stream->Read(color);
            if (strlen(dictionary) < 32 && strlen(texture) < 32)
            {
                int materialModel = model;
                if (materialModel == 0xffff || materialModel > 20000)
                    materialModel = -1;
                if (object)
                    object->SetMaterial(materialModel, index, dictionary, texture, color);
            }
        }
        else if (type == 2)
        {
            stream->Read(index);
            stream->Read(size);
            stream->Read(length);
            stream->Read(font, length);
            stream->Read(fontSize);
            stream->Read(bold);
            stream->Read(fontColor);
            stream->Read(backgroundColor);
            stream->Read(alignment);
            StringCompressor::Instance()->DecodeString(text, 2048, stream, 0);
            if (strlen(font) < 32 && strlen(text) && object)
                object->SetMaterialText(index, text, size, font, fontSize, bold, fontColor, backgroundColor, alignment);
        }
    }
}

// 0x0001ae70
void ScrCreateObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    WORD id = 0xffff;
    int model = -1;
    CVector position = {0, 0, 0}, rotation = {0, 0, 0};
    float distance = 0;
    WORD vehicle = 0xffff, attachedObject = 0xffff;
    CVector offset = {0, 0, 0}, attachedRotation = {0, 0, 0};
    BYTE syncRotation = 0, materials = 0, noCameraCollision = 0;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    stream.Read(id);
    stream.Read(model);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    stream.Read(rotation.x);
    stream.Read(rotation.y);
    stream.Read(rotation.z);
    stream.Read(distance);
    stream.Read(noCameraCollision);
    stream.Read(vehicle);
    stream.Read(attachedObject);
    if (vehicle != 0xffff || attachedObject != 0xffff)
    {
        stream.Read(offset.x);
        stream.Read(offset.y);
        stream.Read(offset.z);
        stream.Read(attachedRotation.x);
        stream.Read(attachedRotation.y);
        stream.Read(attachedRotation.z);
        stream.Read(syncRotation);
    }
    stream.Read(materials);
    CObjectPool* pool = g_pNetGame->GetObjectPool();
    pool->Create(id, model, position, rotation, distance);
    CObject* object = (CObject*)pool->Get(id);
    if (vehicle != 0xffff)
    {
        if (object)
            object->SetAttachedVehicle(vehicle, &offset, &attachedRotation);
    }
    else if (attachedObject != 0xffff && object)
        object->SetAttachedObject(attachedObject, &offset, &attachedRotation, syncRotation);
    if (materials > 0)
        ObjectReadMaterials(materials, object, &stream);
    if (object && noCameraCollision)
        ((CObject*)object)->DisableCameraCollision();
}

// 0x0001b1d0
void ScrSetObjectMaterial(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CObjectPool* pool = g_pNetGame->GetObjectPool();
    WORD id;
    stream.Read(id);
    CObject* object = (CObject*)pool->Get(id);
    char dictionary[257], texture[257], font[257], text[2049];
    memset(dictionary, 0, sizeof(dictionary));
    memset(texture, 0, sizeof(texture));
    memset(font, 0, sizeof(font));
    memset(text, 0, sizeof(text));
    BYTE length = 0, type, index, size, fontSize, bold, alignment;
    DWORD color = 0, fontColor, backgroundColor;
    WORD model;
    stream.Read(type);
    if (type == 1)
    {
        stream.Read(index);
        stream.Read(model);
        stream.Read(length);
        stream.Read(dictionary, length);
        stream.Read(length);
        stream.Read(texture, length);
        stream.Read(color);
        if (strlen(dictionary) < 32 && strlen(texture) < 32)
        {
            int materialModel = model;
            if (materialModel == 0xffff)
                materialModel = -1;
            if (object)
                object->SetMaterial(materialModel, index, dictionary, texture, color);
        }
    }
    else if (type == 2)
    {
        stream.Read(index);
        stream.Read(size);
        stream.Read(length);
        stream.Read(font, length);
        stream.Read(fontSize);
        stream.Read(bold);
        stream.Read(fontColor);
        stream.Read(backgroundColor);
        stream.Read(alignment);
        StringCompressor::Instance()->DecodeString(text, 2048, &stream, 0);
        if (strlen(font) < 32 && strlen(text) && object)
            object->SetMaterialText(index, text, size, font, fontSize, bold, fontColor, backgroundColor, alignment);
    }
}

// 0x0001b540
void ScrSetObjectPosition(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    float x, y, z;
    float unusedRotation;
    stream.Read(id);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(unusedRotation);
    CEntity* object = g_pNetGame->GetObjectPool()->Get(id);
    if (object)
        object->Teleport(x, y, z);
}

// 0x0001b650
void ScrSetObjectRotation(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    CVector rotation;
    stream.Read(id);
    stream.Read(rotation.x);
    stream.Read(rotation.y);
    stream.Read(rotation.z);
    CObjectPool* pool = g_pNetGame->GetObjectPool();
    if (pool)
    {
        CObject* object = (CObject*)pool->Get(id);
        if (object)
            object->SetRotation(&rotation);
    }
}

// 0x0001b750
void ScrDestroyObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CObjectPool* pool = g_pNetGame->GetObjectPool();
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    CEntity* object = pool->Get(id);
    if (object)
    {
        if (local && local->m_state.surfingEntity == object)
        {
            local->ClearSurfingEntityAndMode();
        }
        pool->Delete(id);
    }
}

// 0x0001b840
void ScrCreateExplosion(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float x;
    float y;
    float z;
    int type;
    float radius;
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(type);
    stream.Read(radius);
    // Preserve native descriptor "fffii" despite its double-promoted radius argument.
    Scripting::ProcessCommand(&g_rpcExplosionCommand, (double)x, (double)y, (double)z, type, (double)radius);
}

// 0x0001b950
void ScrShowPlayerNametagForPlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE show;
    stream.Read(id);
    stream.Read(show);
    if (g_pNetGame->GetPlayerPool()->IsConnected(id))
        g_pNetGame->GetPlayerPool()->GetPlayer(id)->ShowNameTag(show);
}

// 0x0001ba30
void ScrMoveObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    float currentX, currentY, currentZ;
    float x, y, z, speed;
    float rotationX, rotationY, rotationZ;
    stream.Read(id);
    stream.Read(currentX);
    stream.Read(currentY);
    stream.Read(currentZ);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(speed);
    stream.Read(rotationX);
    stream.Read(rotationY);
    stream.Read(rotationZ);
    CObjectEdit* edit = (CObjectEdit*)g_deviceObjectEdit;
    if (edit && edit->editing && edit->GetObjectId() == id)
        return;
    CObject* object = (CObject*)g_pNetGame->GetObjectPool()->Get(id);
    if (object)
        object->Move(x, y, z, speed, rotationX, rotationY, rotationZ);
}

// 0x0001bbe0
void ScrStopObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CObject* object = (CObject*)g_pNetGame->GetObjectPool()->Get(id);
    if (object)
        object->Stop();
}

// 0x0001bca0
void ScrStopObjectCameraCollision(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CEntity* object = g_pNetGame->GetObjectPool()->Get(id);
    if (object)
        ((CObject*)object)->DisableCameraCollision();
}

// 0x0001bd60
void ScrSetNumberPlate(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE length = 0;
    char text[33];
    memset(text, 0, sizeof(text));
    stream.Read(id);
    stream.Read(length);
    if (length <= 32)
    {
        stream.Read(text, length);
        CVehiclePool* pool = g_pNetGame->GetVehiclePool();
        if (pool && id < 2000 && pool->m_bNotEmpty[id])
            pool->m_pObjects[id]->SetLicensePlateText(text);
    }
}

// 0x0001be80
void ScrTogglePlayerSpectating(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BOOL enabled;
    stream.Read(enabled);
    players->GetLocalPlayer()->ToggleSpectating(enabled);
}

// 0x0001bf30
void ScrPlayerSpectatePlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE mode;
    stream.Read(id);
    stream.Read(mode);
    switch (mode)
    {
    case 2:
        mode = 15;
        break;
    case 3:
        mode = 14;
        break;
    default:
        mode = 4;
    }
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    local->m_state.spectateCameraMode = mode;
    local->SpectatePlayer(id);
}

// 0x0001c010
void ScrPlayerSpectateVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE mode;
    stream.Read(id);
    stream.Read(mode);
    switch (mode)
    {
    case 2:
        mode = 15;
        break;
    case 3:
        mode = 14;
        break;
    default:
        mode = 3;
    }
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    local->m_state.spectateCameraMode = mode;
    local->SpectateVehicle(id);
}

// 0x0001c0f0
void ScrMoveVehicleComponent(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CVehiclePool* pool = g_pNetGame->GetVehiclePool();
    if (!pool)
        return;
    WORD id, component;
    stream.Read(id);
    stream.Read(component);
    if (pool->DoesExist(id))
        pool->Get(id)->RemoveComponent(component);
}

// 0x0001c1d0
void ScrAttachObjectToPlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id, player;
    float offsetX, offsetY, offsetZ, rotationX, rotationY, rotationZ;
    stream.Read(id);
    stream.Read(player);
    stream.Read(offsetX);
    stream.Read(offsetY);
    stream.Read(offsetZ);
    stream.Read(rotationX);
    stream.Read(rotationY);
    stream.Read(rotationZ);
    CObject* object = (CObject*)g_pNetGame->GetObjectPool()->Get(id);
    if (!object)
        return;
    if (player == g_pNetGame->GetPlayerPool()->GetLocalId())
    {
        CPed* ped = g_pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPed();
        Scripting::ProcessCommand(&g_rpcAttachObjectToPlayerCommand, *(DWORD*)((BYTE*)object + 0x44), *(DWORD*)((BYTE*)ped + 0x44), (double)offsetX, (double)offsetY,
                              (double)offsetZ, (double)rotationX, (double)rotationY, (double)rotationZ);
    }
    else
    {
        CRemotePlayer* remote = g_pNetGame->GetPlayerPool()->GetPlayer(player);
        if (!remote)
            return;
        CPed* ped = remote->GetPed();
        Scripting::ProcessCommand(&g_rpcAttachObjectToPlayerCommand, *(DWORD*)((BYTE*)object + 0x44), *(DWORD*)((BYTE*)ped + 0x44), (double)offsetX, (double)offsetY,
                              (double)offsetZ, (double)rotationX, (double)rotationY, (double)rotationZ);
    }
}

// 0x0001c390
void ScrInitMenu(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!g_pNetGame)
        return;
    CMenuPool* pool = g_pNetGame->GetMenuPool();
    BYTE id;
    BOOL twoColumns;
    char text[32];
    float x;
    float y;
    float width1;
    float width2 = 0.0f;
    CMenuInteraction interaction;
    stream.Read(id);
    stream.Read(twoColumns);
    stream.Read(text, 32);
    stream.Read(x);
    stream.Read(y);
    stream.Read(width1);
    if (twoColumns)
        stream.Read(width2);
    stream.Read(interaction.enabled);
    for (BYTE i = 0; i < 12; i++)
        stream.Read(interaction.rows[i]);
    CMenu* menu;
    if (pool->GetActiveState(id))
        pool->Delete(id);
    menu = pool->Create(id, text, x, y, ((BYTE)twoColumns) + 1, width1, width2, &interaction);
    if (!menu)
        return;
    BYTE count;
    stream.Read(text, 32);
    menu->SetColumnTitle(0, text);
    stream.Read(count);
    for (BYTE row = 0; row < count; row++)
    {
        stream.Read(text, 32);
        menu->AddItem(0, row, text);
    }
    if (twoColumns)
    {
        stream.Read(text, 32);
        menu->SetColumnTitle(1, text);
        stream.Read(count);
        for (BYTE row = 0; row < count; row++)
        {
            stream.Read(text, 32);
            menu->AddItem(1, row, text);
        }
    }
}

// 0x0001c650
void ScrShowMenu(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!g_pNetGame)
        return;
    BYTE id;
    stream.Read(id);
    CMenuPool* menus = g_pNetGame->GetMenuPool();
    menus->Show(id);
}

// 0x0001c700
void ScrHideMenu(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!g_pNetGame)
        return;
    BYTE id;
    stream.Read(id);
    CMenuPool* menus = g_pNetGame->GetMenuPool();
    menus->Hide(id);
}

// 0x0001c7b0
void ScrSetPlayerWantedLevel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!g_pGame)
        return;
    BYTE level;
    stream.Read(level);
    g_pGame->SetWantedLevel(level);
}

// 0x0001c850
void ScrShowTextDraw(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD length = 0;
    CTextDrawPool* pool = g_pNetGame->GetTextDrawPool();
    if (pool)
    {
        WORD id;
        TextDrawTransmit info;
        char text[800];
        stream.Read(id);
        stream.Read((char*)&info, 63);
        stream.Read(length);
        if (length >= 800)
        {
            if (g_pChat)
                g_pChat->AddInfoMessage("Warning: ignoring large TextDraw size=%u", (unsigned)length);
        }
        else
        {
            stream.Read(text, length);
            text[length] = 0;
            pool->Create(id, &info, text);
        }
    }
}

// 0x0001c980
void ScrHideTextDrawForPlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CTextDrawPool* pool = g_pNetGame->GetTextDrawPool();
    if (pool)
    {
        WORD id;
        stream.Read(id);
        pool->Delete(id);
    }
}

// 0x0001ca30
void ScrTextDrawSetString(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD length = 0;
    CTextDrawPool* pool = g_pNetGame->GetTextDrawPool();
    if (pool)
    {
        WORD id;
        char text[800];
        stream.Read(id);
        stream.Read(length);
        // Native accepts800 and writes its terminator one byte beyond this buffer.
        if (length <= 800)
        {
            stream.Read(text, length);
            text[length] = 0;
            CTextDraw* draw = pool->Get(id);
            if (draw)
                draw->SetText(text);
        }
    }
}

// 0x0001cb40
void ScrGangZoneCreate(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = g_pNetGame->GetGangZonePool();
    if (zones)
    {
        WORD id;
        float minX, minY, maxX, maxY;
        DWORD color;
        stream.Read(id);
        stream.Read(minX);
        stream.Read(minY);
        stream.Read(maxX);
        stream.Read(maxY);
        stream.Read(color);
        zones->Create(id, minX, minY, maxX, maxY, color);
    }
}

// 0x0001cc60
void ScrGangZoneDestroy(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = g_pNetGame->GetGangZonePool();
    if (zones)
    {
        WORD id;
        stream.Read(id);
        zones->Delete(id);
    }
}

// 0x0001cd10
void ScrGangZoneFlash(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = g_pNetGame->GetGangZonePool();
    if (zones)
    {
        WORD id;
        DWORD color;
        stream.Read(id);
        stream.Read(color);
        zones->StartFlashing(id, color);
    }
}

// 0x0001cdd0
void ScrGangZoneStopFlash(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = g_pNetGame->GetGangZonePool();
    if (zones)
    {
        WORD id;
        stream.Read(id);
        zones->StopFlashing(id);
    }
}

// 0x0001ce80
void ScrPlayAudioStream(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    char url[257];
    memset(url, 0, sizeof(url));
    BYTE length = 0;
    CVector position = {0, 0, 0};
    float radius = 0;
    bool spatial = false;
    stream.Read(length);
    stream.Read(url, length);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    stream.Read(radius);
    stream.ReadBits((BYTE*)&spatial, 8, true);
    if (g_renderAudioStream)
        g_renderAudioStream->Play(url, position.x, position.y, position.z, radius, spatial);
}

// 0x0001cff0
void ScrRemoveBuildingForPlayer(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int model = 0;
    float x = 0, y = 0, z = 0, radius = 0;
    stream.Read(model);
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(radius);
    GameRemoveBuilding(model, x, y, z, radius);
}

// 0x0001d110
void ClickTextDraw(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool enabled = false;
    DWORD color = 0;
    stream.Read(enabled);
    stream.Read(color);
    if (g_renderObjectSelection && g_renderObjectSelection->enabled)
        g_renderObjectSelection->Enable(FALSE);
    CObjectEdit* edit = (CObjectEdit*)g_deviceObjectEdit;
    if (edit && edit->editing)
        edit->Disable(FALSE);
    if (enabled)
    {
        if (g_renderTextDrawSelection)
            g_renderTextDrawSelection->Enable(color);
    }
    else if (g_renderTextDrawSelection)
        g_renderTextDrawSelection->Disable();
}

// 0x0001d210
void ScrSetActorAnimation(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CActorPool* pool = g_pNetGame->GetActorPool();
    if (pool)
    {
        WORD id;
        BYTE libraryLength;
        BYTE nameLength;
        char library[256];
        char name[256];
        float speed;
        bool loop, lockX, lockY, freeze;
        int time;
        memset(library, 0, 256);
        memset(name, 0, 256);
        stream.Read(id);
        stream.Read(libraryLength);
        stream.Read(library, libraryLength);
        stream.Read(nameLength);
        stream.Read(name, nameLength);
        stream.Read(speed);
        stream.Read(loop);
        stream.Read(lockX);
        stream.Read(lockY);
        stream.Read(freeze);
        stream.Read(time);
        library[libraryLength] = 0;
        name[nameLength] = 0;
        CActor* actor = pool->Get(id);
        if (actor)
            actor->PerformAnimation(name, library, speed, (int)loop, (int)lockX, (int)lockY, (int)freeze, (int)time);
    }
}

// 0x0001d3f0
void ScrClearActorAnimations(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CActorPool* pool = g_pNetGame->GetActorPool();
    if (pool)
    {
        CActor* actor = pool->Get(id);
        if (actor)
            actor->ClearTasks();
    }
}

// 0x0001d4b0
void ScrSetActorRotation(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    float angle;
    stream.Read(id);
    stream.Read(angle);
    CActorPool* pool = g_pNetGame->GetActorPool();
    if (pool)
    {
        CActor* actor = pool->Get(id);
        if (actor)
            actor->SetRotation(angle);
    }
}

// 0x0001d590
void ScrSetActorPosition(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    CVector position;
    stream.Read(id);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    CActorPool* pool = g_pNetGame->GetActorPool();
    if (pool)
    {
        CActor* actor = pool->Get(id);
        if (actor)
            actor->Teleport(position.x, position.y, position.z);
    }
}

// 0x0001d6a0
void ScrSetActorHealth(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    float health;
    stream.Read(id);
    stream.Read(health);
    CActorPool* pool = g_pNetGame->GetActorPool();
    if (pool)
    {
        CActor* actor = pool->Get(id);
        if (actor)
            actor->SetHealth(health);
    }
}

// 0x0001d780
void ScrRpc48(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD value = 0;
    stream.Read(value);
    if (g_customModels)
        g_customModels->SetActiveVirtualWorld(value);
}

// 0x0001d830
void ScrDeathMessage(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    WORD killer, victim;
    BYTE weapon;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = g_pNetGame->GetPlayerPool();
    const char* killerName = NULL;
    const char* victimName = NULL;
    DWORD killerColor = 0;
    DWORD victimColor = 0;
    stream.Read(killer);
    stream.Read(victim);
    stream.Read(weapon);
    if (victim == 0xffff)
        return;
    if (killer == 0xffff)
    {
        killerName = NULL;
        killerColor = 0;
    }
    else
    {
        if (pool->GetLocalId() == killer)
        {
            killerName = pool->GetLocalPlayerName();
            killerColor = pool->GetLocalPlayer()->GetColorAsARGB();
        }
        else
        {
            if (pool->IsConnected(killer))
            {
                killerName = pool->GetName(killer);
                killerColor = pool->GetPlayer(killer)->GetColorAsARGB();
            }
            else
            {
                killerName = NULL;
                killerColor = 0;
            }
        }
    }
    if (pool->GetLocalId() == victim)
    {
        victimName = pool->GetLocalPlayerName();
        victimColor = pool->GetLocalPlayer()->GetColorAsARGB();
    }
    else
    {
        if (pool->IsConnected(victim))
        {
            victimName = pool->GetName(victim);
            victimColor = pool->GetPlayer(victim)->GetColorAsARGB();
        }
        else
        {
            victimName = NULL;
            victimColor = 0;
        }
    }
    if (g_deviceDeathWindow)
        ((CDeathWindow*)g_deviceDeathWindow)->AddMessage(killerName, victimName, killerColor, victimColor, weapon);
}
// 0x0001da90
void ScrSetPlayerName(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = g_pNetGame->GetPlayerPool();
    WORD id;
    BYTE length, status;
    char name[25];
    stream.Read(id);
    stream.Read(length);
    if (length <= 24)
    {
        stream.Read(name, length);
        stream.Read(status);
        name[length] = 0;
        if (status == 1)
            pool->SetName(id, name);
        if (pool->GetLocalId() == id)
            pool->localName.assign(name, strlen(name));
    }
}

// 0x0001dbf0
void RegisterScriptRPCs(RakClientInterface* client)
{
    client->RegisterAsRemoteProcedureCall(RPC_ScrDisableVehicleCollisions, ScrDisableVehicleCollisions);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerMapIcon, ScrSetPlayerMapIcon);
    client->RegisterAsRemoteProcedureCall(RPC_ScrRemovePlayerMapIcon, ScrRemovePlayerMapIcon);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerAmmo, ScrSetPlayerAmmo);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetGravity, ScrSetGravity);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleHealth, ScrSetVehicleHealth);
    client->RegisterAsRemoteProcedureCall(RPC_ScrAttachTrailerToVehicle, ScrAttachTrailerToVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDetachTrailerFromVehicle, ScrDetachTrailerFromVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrCreateObject, ScrCreateObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetObjectPosition, ScrSetObjectPosition);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetObjectRotation, ScrSetObjectRotation);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDestroyObject, ScrDestroyObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrCreateExplosion, ScrCreateExplosion);
    client->RegisterAsRemoteProcedureCall(RPC_ScrShowPlayerNametagForPlayer, ScrShowPlayerNametagForPlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrMoveObject, ScrMoveObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrStopObject, ScrStopObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetNumberPlate, ScrSetNumberPlate);
    client->RegisterAsRemoteProcedureCall(RPC_ScrTogglePlayerSpectating, ScrTogglePlayerSpectating);
    client->RegisterAsRemoteProcedureCall(RPC_Unknown125, ScrRpc125);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPlayerSpectatePlayer, ScrPlayerSpectatePlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPlayerSpectateVehicle, ScrPlayerSpectateVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrMoveVehicleComponent, ScrMoveVehicleComponent);
    client->RegisterAsRemoteProcedureCall(RPC_ScrForceClassSelection, ScrForceClassSelection);
    client->RegisterAsRemoteProcedureCall(RPC_ScrAttachObjectToPlayer, ScrAttachObjectToPlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrInitMenu, ScrInitMenu);
    client->RegisterAsRemoteProcedureCall(RPC_ScrShowMenu, ScrShowMenu);
    client->RegisterAsRemoteProcedureCall(RPC_ScrHideMenu, ScrHideMenu);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerWantedLevel, ScrSetPlayerWantedLevel);
    client->RegisterAsRemoteProcedureCall(RPC_ScrShowTextDraw, ScrShowTextDraw);
    client->RegisterAsRemoteProcedureCall(RPC_ScrHideTextDrawForPlayer, ScrHideTextDrawForPlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrTextDrawSetString, ScrTextDrawSetString);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneCreate, ScrGangZoneCreate);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneDestroy, ScrGangZoneDestroy);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneFlash, ScrGangZoneFlash);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneStopFlash, ScrGangZoneStopFlash);
    client->RegisterAsRemoteProcedureCall(RPC_ScrApplyAnimation, ScrApplyAnimation);
    client->RegisterAsRemoteProcedureCall(RPC_ScrClearAnimations, ScrClearAnimations);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerSpecialAction, ScrSetPlayerSpecialAction);
    client->RegisterAsRemoteProcedureCall(RPC_ScrEnableStuntBonusForPlayer, ScrEnableStuntBonusForPlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerFightingStyle, ScrSetPlayerFightingStyle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerVelocity, ScrSetPlayerVelocity);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleVelocity, ScrSetVehicleVelocity);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerWidescreen, ScrSetPlayerWidescreen);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleTires, ScrSetVehicleTires);
    client->RegisterAsRemoteProcedureCall(RPC_Unknown92, ScrPlayerOpcode052C);
    client->RegisterAsRemoteProcedureCall(RPC_Unknown150, ScrPlayerOpcode03FD);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPlayCrimeReport, ScrPlayCrimeReport);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetSpawnInfo, ScrSetSpawnInfo);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerTeam, ScrSetPlayerTeam);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerSkin, ScrSetPlayerSkin);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerName, ScrSetPlayerName);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerPosition, ScrSetPlayerPosition);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerPositionFindZ, ScrSetPlayerPositionFindZ);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerHealth, ScrSetPlayerHealth);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPutPlayerInVehicle, ScrPutPlayerInVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrRemovePlayerFromVehicle, ScrRemovePlayerFromVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerColor, ScrSetPlayerColor);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDisplayGametext, ScrDisplayGametext);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerInterior, ScrSetPlayerInterior);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraPosition, ScrSetPlayerCameraPosition);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraLookAt, ScrSetPlayerCameraLookAt);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehiclePosition, ScrSetVehiclePosition);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleZAngle, ScrSetVehicleZAngle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleParamsForPlayer, ScrSetVehicleParamsForPlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetCameraBehindPlayer, ScrSetCameraBehindPlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrTogglePlayerControllable, ScrTogglePlayerControllable);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPlaySound, ScrPlaySound);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerWorldBounds, ScrSetPlayerWorldBounds);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGivePlayerMoney, ScrGivePlayerMoney);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerFacingAngle, ScrSetPlayerFacingAngle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrResetPlayerMoney, ScrResetPlayerMoney);
    client->RegisterAsRemoteProcedureCall(RPC_ScrResetPlayerWeapons, ScrResetPlayerWeapons);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGivePlayerWeapon, ScrGivePlayerWeapon);
    client->RegisterAsRemoteProcedureCall(RPC_Unknown64, ScrRpc64);
    client->RegisterAsRemoteProcedureCall(RPC_ScrLinkVehicleToInterior, ScrLinkVehicleToInterior);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerArmor, ScrSetPlayerArmor);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDeathMessage, ScrDeathMessage);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerShopName, ScrSetPlayerShopName);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerDrunkLevel, ScrSetPlayerDrunkLevel);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerArmedWeapon, ScrSetPlayerArmedWeapon);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerAttachedObject, ScrSetPlayerAttachedObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPlayAudioStream, ScrPlayAudioStream);
    client->RegisterAsRemoteProcedureCall(RPC_ScrStopAudioStream, ScrStopAudioStream);
    client->RegisterAsRemoteProcedureCall(RPC_ScrRemoveBuildingForPlayer, ScrRemoveBuildingForPlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrAttachCameraToObject, ScrAttachCameraToObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrInterpolateCamera, ScrInterpolateCamera);
    client->RegisterAsRemoteProcedureCall(RPC_ClickTextDraw, ClickTextDraw);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetObjectMaterial, ScrSetObjectMaterial);
    client->RegisterAsRemoteProcedureCall(RPC_ScrStopObjectCameraCollision, ScrStopObjectCameraCollision);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetActorAnimation, ScrSetActorAnimation);
    client->RegisterAsRemoteProcedureCall(RPC_ScrClearActorAnimations, ScrClearActorAnimations);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetActorRotation, ScrSetActorRotation);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetActorPosition, ScrSetActorPosition);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetActorHealth, ScrSetActorHealth);
    client->RegisterAsRemoteProcedureCall(RPC_Unknown48, ScrRpc48);
}

#if defined(MATCHING)
// the original emits an unreferenced first dword getter here
struct ScriptRpcLeadingDword
{
    DWORD value;
    DWORD Get();
};

// 0x0001e250
DWORD ScriptRpcLeadingDword::Get()
{
    if (sizeof(value) == 0)
        ((CPlayerPool*)0)->SetName(0, 0);
    return value;
}
#endif
