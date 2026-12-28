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
const SCRIPT_COMMAND toggle_widescreen = {0x2a3, "i"};
// 0x00118288
const SCRIPT_COMMAND g_rpcAttachObjectToPlayerCommand = {0x69b, "iiffffff"};
// 0x0011829c
const SCRIPT_COMMAND create_explosion_with_radius = {0x948, "fffii"};
// 0x001182b0
const SCRIPT_COMMAND g_rpcDrunkVisualsCommand = {0x52c, "ii"};
// 0x001182c4
const SCRIPT_COMMAND g_rpcDrunkHandlingCommand = {0x3fd, "ii"};

// 0x00017860
void ScrEnableStuntBonus(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool enabled;
    stream.Read(enabled);
    pGame->EnableStuntBonus((BYTE)enabled);
}

// 0x000178f0
void ScrDisableVehicleCollisions(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool disabled = false;
    stream.Read(disabled);
    if (pNetGame)
        pNetGame->m_byteDisableVehicleCollisions = (BYTE)disabled;
}

// Unreferenced in the original binary.
// 0x00017950
void ScrStub00017950(RPCParameters*)
{
}

// 0x00017960
void ScrSetPlayerShopName(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    char name[33];
    memset(name, 0, sizeof(name));
    stream.Read(name, 32);
    CPlayerPed* ped = pGame->FindPlayerPed();
    if (ped)
    {
        if (!strlen(name))
        {
            ped->SetShoppingName(0);
            ped->LoadShoppingDataSubsection("");
        }
        else
        {
            ped->SetShoppingName(name);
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
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    BYTE info[sizeof(PLAYER_SPAWN_INFO)];
    stream.Read((char*)info, sizeof(info));
    pool->GetLocalPlayer()->SetSpawnInfo(info);
}

// 0x00017b00
void ScrRemovePlayerFromVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* players = pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    local->GetPlayerPed()->ExitCurrentVehicle();
}

// 0x00017b90
void ScrSetCameraBehindPlayer(RPCParameters* parameters)
{
    (void)parameters;
    pGame->GetCamera()->Restore();
}

// 0x00017ba0
void ScrResetMoney(RPCParameters* parameters)
{
    (void)parameters;
    pGame->ResetLocalMoney();
}

// 0x00017bb0
void ScrResetPlayerWeapons(RPCParameters* parameters)
{
    (void)parameters;
    CPlayerPool* players = pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    local->GetPlayerPed()->ClearAllWeapons();
}

// The original returns immediately.
// 0x00017bd0
void ScrRpc125(RPCParameters* parameters)
{
    (void)parameters;
}

// 0x00017be0
void ScrForceSpawnSelection(RPCParameters* parameters)
{
    (void)parameters;
    CPlayerPool* players = pNetGame->GetPlayerPool();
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
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerDrunkVisuals);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerDrunkHandling);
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
    client->UnregisterAsRemoteProcedureCall(RPC_ScrSetPlayerVirtualWorld);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrInitMenu);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrShowMenu);
    client->UnregisterAsRemoteProcedureCall(RPC_ScrHideMenu);
}

// 0x00018090
void ScrClearAnimations(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    MATRIX4X4 matrix;
    CPlayerPool* pool = NULL;
    CPlayerPed* ped = NULL;
    pool = pNetGame->GetPlayerPool();
    if (pool)
    {
        if (id == pool->GetLocalPlayerID())
            ped = pool->GetLocalPlayer()->GetPlayerPed();
        else
        {
            if (pool->GetSlotState(id))
            {
                CRemotePlayer* remote = pool->GetAt(id);
                if (remote)
                {
                    ped = remote->GetPlayerPed();
                    remote->m_dwScriptedAnimation = 0;
                }
            }
        }
        if (ped)
        {
            ped->GetMatrix(&matrix);
            ped->TeleportTo(matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
        }
    }
}

// 0x000181a0
void ScrSetSpecialAction(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE action;
    stream.Read(action);
    CPlayerPool* players = pNetGame->GetPlayerPool();
    if (players)
        players->GetLocalPlayer()->ApplySpecialAction(action);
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
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    if (pool)
    {
        CPlayerPed* ped;
        if (id == pool->GetLocalPlayerID())
            ped = pool->GetLocalPlayer()->GetPlayerPed();
        else
        {
            if (!pool->GetSlotState(id))
                return;
            CRemotePlayer* remote = pool->GetAt(id);
            ped = remote->GetPlayerPed();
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
    VECTOR velocity;
    stream.Read(velocity.X);
    stream.Read(velocity.Y);
    stream.Read(velocity.Z);
    CPlayerPed* ped = pGame->FindPlayerPed();
    if (ped)
    {
        if (ped->IsOnGround())
            ped->SetStateFlags(ped->GetStateFlags() ^ 3);
        ped->SetMoveSpeedVector(velocity);
    }
}

// 0x00018450
void ScrSetVehicleVelocity(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE type = 0;
    VECTOR velocity;
    stream.Read(type);
    stream.Read(velocity.X);
    stream.Read(velocity.Y);
    stream.Read(velocity.Z);
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    CPlayerPed* ped = pGame->FindPlayerPed();
    if (ped && ped->IsInVehicle())
    {
        WORD id = pool->FindIDFromGtaPtr(ped->GetGtaVehicle());
        if (id != 0xffff)
        {
            CVehicle* vehicle = pool->GetAt(id);
            if (vehicle)
            {
                if (type == 0)
                    vehicle->SetMoveSpeedVector(velocity);
                else if (type == 1)
                    vehicle->SetTurnSpeedVector(velocity);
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
    pChatWindow->AddDebugMessage("Widescreen = %i", (int)enabled);
    ScriptCommand(&toggle_widescreen, (int)enabled);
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
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    CVehicle* vehicle = pool->GetAt(id);
    if (pool && vehicle)
        vehicle->SetWheelPopped(tires);
}

// 0x00018750
void ScrSetPlayerDrunkVisuals(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD value;
    stream.Read(value);
    if (pGame->FindPlayerPed())
        ScriptCommand(&g_rpcDrunkVisualsCommand, 0, value);
}

// 0x00018800
void ScrSetPlayerDrunkHandling(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD value;
    stream.Read(value);
    if (pGame->FindPlayerPed())
        ScriptCommand(&g_rpcDrunkHandlingCommand, 0, value);
}

// 0x000188b0
void ScrSetPlayerDrunkLevel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    DWORD level;
    stream.Read(level);
    CPlayerPed* ped = pGame->FindPlayerPed();
    if (ped)
        ped->SetDrunkLevel(level);
}

// 0x00018950
void ScrSetPlayerArmedWeapon(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPed* ped = pGame->FindPlayerPed();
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
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    if (!pool)
        return;
    CPlayerPed* ped;
    if (player == pool->GetLocalPlayerID())
        ped = pool->GetLocalPlayer()->GetPlayerPed();
    else
    {
        if (!pool->GetSlotState(player))
            return;
        CRemotePlayer* remote = pool->m_pPlayers[player] ? pool->m_pPlayers[player]->m_pPlayer : 0;
        ped = remote->GetPlayerPed();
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
    VECTOR position;
    stream.Read(unused);
    stream.Read(useVehicle);
    stream.Read(model);
    stream.Read(color);
    stream.Read(first);
    stream.Read(position.X);
    stream.Read(position.Y);
    stream.Read(position.Z);
    // Native passes a pointer to the three-word vector, not its first DWORD.
    pGame->ApplyPreviewAnimation(first, (DWORD)&position, useVehicle, model, color);
}

// 0x00018c80
void ScrSetPlayerSkin(RPCParameters* parameters)
{
    int model = 0;
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    if (!pool)
        return;
    DWORD id;
    stream.Read(id);
    stream.Read(model);
    int skin = model;
    if (!GameIsPedModel(skin))
    {
        if (pChatWindow)
            pChatWindow->AddInfoMessage("Warning: SetPlayerSkin %d isn't a valid ped model.", skin);
        return;
    }
    if (id == pool->GetLocalPlayerID())
        pool->GetLocalPlayer()->GetPlayerPed()->SetModelIndex(skin);
    else if (pool->GetSlotState((WORD)id))
    {
        CRemotePlayer* remote = pool->GetAt((WORD)id);
        if (remote->IsActive())
        {
            CPlayerPed* ped = pool->GetAt((WORD)id)->GetPlayerPed();
            if (ped)
                ped->SetModelIndex(skin);
        }
    }
}

// 0x00018e50
void ScrSetPlayerPos(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* players = pNetGame->GetPlayerPool();
    if (!players)
        return;
    CLocalPlayer* local = players->GetLocalPlayer();
    if (!local)
        return;
    VECTOR position;
    stream.Read(position.X);
    stream.Read(position.Y);
    stream.Read(position.Z);
    local->m_bSurfingMode = 0;
    local->SetSurfingEntity(0, 0);
    local->GetPlayerPed()->TeleportTo(position.X, position.Y, position.Z);
}

// 0x00018f70
void ScrSetPlayerPosFindZ(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* players = pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    VECTOR position;
    stream.Read(position.X);
    stream.Read(position.Y);
    stream.Read(position.Z);
    position.Z = pGame->FindGroundZForCoord(position.X, position.Y, position.Z) + 1.5f;
    local->m_bSurfingMode = 0;
    local->SetSurfingEntity(0, 0);
    local->GetPlayerPed()->TeleportTo(position.X, position.Y, position.Z);
}

// 0x00019080
void ScrSetPlayerHealth(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CPlayerPool* players = pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float health;
    stream.Read(health);
    local->GetPlayerPed()->SetHealth(health);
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
    DWORD ref = pNetGame->GetVehiclePool()->GetRef((int)id);
    CVehicle* vehicle = pNetGame->GetVehiclePool()->GetAt(id);
    if (ref && vehicle)
        pGame->FindPlayerPed()->PutDirectlyInVehicle(ref, seat);
}

// 0x00019240
void ScrSetPlayerTeam(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    WORD id;
    BYTE team;
    stream.Read(id);
    stream.Read(team);
    if (id == pool->GetLocalPlayerID())
        pool->GetLocalPlayer()->SetTeam(team);
    else if (id <= 1004)
    {
        CPlayerInfo* info = pool->m_pPlayers[id];
        if (info && info->m_pPlayer)
            info->m_pPlayer->SetTeam(team);
    }
}

// 0x00019330
void ScrSetPlayerColor(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    WORD player;
    DWORD color;
    stream.Read(player);
    stream.Read(color);
    if (player == pool->GetLocalPlayerID())
        pool->GetLocalPlayer()->SetPlayerColor(color);
    // The original also accepts player ID 1004.
    else if (player <= 1004)
    {
        CPlayerInfo* info = pool->m_pPlayers[player];
        if (info && info->m_pPlayer)
            info->m_pPlayer->SetPlayerColor(color);
    }
}

// 0x00019420
void ScrDisplayGameText(RPCParameters* parameters)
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
        pGame->DisplayGameText(text, time, style);
    }
}

// 0x00019530
void ScrSetInterior(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE interior;
    stream.Read(interior);
    pGame->FindPlayerPed()->SetInterior(interior, TRUE);
}

// 0x000195d0
void ScrSetCameraPos(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    VECTOR position;
    stream.Read(position.X);
    stream.Read(position.Y);
    stream.Read(position.Z);
    pGame->GetCamera()->SetPosition(position.X, position.Y, position.Z, 0.0f, 0.0f, 0.0f);
}

// 0x000196a0
void ScrSetCameraLookAt(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    VECTOR position;
    BYTE style = 0;
    stream.Read(position.X);
    stream.Read(position.Y);
    stream.Read(position.Z);
    stream.Read(style);
    if (style < 1 || style > 2)
        style = 2;
    pGame->GetCamera()->LookAtPoint(position.X, position.Y, position.Z, style);
}

// 0x000197a0
void ScrSetVehiclePos(RPCParameters* parameters)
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
    if (pNetGame)
    {
        CVehiclePool* pool = pNetGame->GetVehiclePool();
        if (pool && pool->GetSlotState(id))
            pNetGame->GetVehiclePool()->GetAt(id)->TeleportTo(x, y, z);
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
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    if (pool && id < 2000 && pool->m_bVehicleSlotState[id])
        pool->m_pVehicles[id]->SetRotation(angle);
}

// 0x00019990
void ScrVehicleParams(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE objective, locked;
    stream.Read(id);
    stream.Read(objective);
    stream.Read(locked);
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    if (pool)
        pool->AssignSpecialParamsToVehicle(id, objective, locked);
}

// 0x00019a60
void ScrLinkVehicle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE interior;
    stream.Read(id);
    stream.Read(interior);
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    pool->LinkToInterior(id, interior);
}

// 0x00019b20
void ScrAttachCameraToObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CObjectPool* pool = pNetGame->GetObjectPool();
    if (id <= 1000 && pool->m_bObjectSlotState[id])
    {
        CPlayerPool* players = pNetGame->GetPlayerPool();
        CLocalPlayer* local = players->GetLocalPlayer();
        local->m_bSpectateProcessed = 1;
        CEntity* object = pNetGame->GetObjectPool()->GetAt(id);
        pGame->GetCamera()->Attach(object);
    }
}

// 0x00019c20
void ScrInterpolateCamera(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    bool move = true;
    VECTOR from, to;
    int time;
    BYTE mode;
    stream.Read(move);
    stream.Read(from.X);
    stream.Read(from.Y);
    stream.Read(from.Z);
    stream.Read(to.X);
    stream.Read(to.Y);
    stream.Read(to.Z);
    stream.Read(time);
    stream.Read(mode);
    if (mode < 1 || mode > 2)
        mode = 2;
    if (time > 0)
    {
        CPlayerPool* players = pNetGame->GetPlayerPool();
        CLocalPlayer* local = players->GetLocalPlayer();
        local->m_bSpectateProcessed = 1;
        if (move)
            pGame->GetCamera()->SetMoveVector(&from, &to, time, mode);
        else
            pGame->GetCamera()->SetTrackVector(&from, &to, time, mode);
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
    pGame->FindPlayerPed()->TogglePlayerControllable(enabled);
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
    pGame->GetAudio()->Play(sound, x, y, z);
}

// 0x00019f40
void ScrSetWorldBounds(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    stream.Read(pNetGame->m_pSettings->m_WorldBounds[0]);
    stream.Read(pNetGame->m_pSettings->m_WorldBounds[1]);
    stream.Read(pNetGame->m_pSettings->m_WorldBounds[2]);
    stream.Read(pNetGame->m_pSettings->m_WorldBounds[3]);
}

// 0x0001a030
void ScrHaveSomeMoney(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    int amount;
    stream.Read(amount);
    pGame->AddToLocalMoney(amount);
}

// 0x0001a0d0
void ScrSetPlayerFacingAngle(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float angle;
    stream.Read(angle);
    pGame->FindPlayerPed()->SetTargetRotation(angle);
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
    CPlayerPool* players = pNetGame->GetPlayerPool();
    players->GetLocalPlayer()->GetPlayerPed()->GiveWeapon(weapon, ammo);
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
void ScrSetMapIcon(RPCParameters* parameters)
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
    pNetGame->SetMapIcon(id, position[0], position[1], position[2], icon, color, type);
}

// 0x0001a3e0
void ScrDisableMapIcon(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE id;
    stream.Read(id);
    pNetGame->DisableMapIcon(id);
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
    CPlayerPed* ped = NULL;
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
    pool = pNetGame->GetPlayerPool();
    if (pool)
    {
        if (id == pool->GetLocalPlayerID())
            ped = pool->GetLocalPlayer()->GetPlayerPed();
        else
        {
            if (pool->GetSlotState(id))
            {
                CRemotePlayer* remote = pool->GetAt(id);
                if (remote)
                {
                    ped = remote->GetPlayerPed();
                    remote->m_dwScriptedAnimation = 1;
                }
            }
        }
        if (ped)
            ped->ApplyAnimation(name, library, speed, (int)loop, (int)lockX, (int)lockY, (int)freeze, (int)time);
    }
}

// 0x0001a690
void ScrSetPlayerArmour(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CPlayerPool* players = pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float armour;
    stream.Read(armour);
    local->GetPlayerPed()->SetArmour(armour);
}

// 0x0001a740
void ScrSetWeaponAmmo(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CLocalPlayer* local = pNetGame->GetPlayerPool()->GetLocalPlayer();
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE weapon;
    WORD ammo;
    stream.Read(weapon);
    stream.Read(ammo);
    local->GetPlayerPed()->SetAmmo(weapon, ammo);
}

// 0x0001a800
void ScrSetGravity(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    float gravity;
    stream.Read(gravity);
    pGame->SetGravity(gravity);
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
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    if (pool && pool->GetSlotState(id))
    {
        CVehicle* vehicle = pNetGame->GetVehiclePool()->GetAt(id);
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
    if (!pNetGame->GetVehiclePool())
        return;
    WORD trailerId, tractorId;
    stream.Read(trailerId);
    stream.Read(tractorId);
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    CVehicle *trailer = pool->GetAt(trailerId), *tractor = pool->GetAt(tractorId);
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
    if (!pNetGame->GetVehiclePool())
        return;
    RakNet::BitStream stream((char*)input, (int)bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CVehicle* vehicle = pNetGame->GetVehiclePool()->GetAt(id);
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
    VECTOR position = {0, 0, 0}, rotation = {0, 0, 0};
    float distance = 0;
    WORD vehicle = 0xffff, attachedObject = 0xffff;
    VECTOR offset = {0, 0, 0}, attachedRotation = {0, 0, 0};
    BYTE syncRotation = 0, materials = 0, noCameraCollision = 0;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    stream.Read(id);
    stream.Read(model);
    stream.Read(position.X);
    stream.Read(position.Y);
    stream.Read(position.Z);
    stream.Read(rotation.X);
    stream.Read(rotation.Y);
    stream.Read(rotation.Z);
    stream.Read(distance);
    stream.Read(noCameraCollision);
    stream.Read(vehicle);
    stream.Read(attachedObject);
    if (vehicle != 0xffff || attachedObject != 0xffff)
    {
        stream.Read(offset.X);
        stream.Read(offset.Y);
        stream.Read(offset.Z);
        stream.Read(attachedRotation.X);
        stream.Read(attachedRotation.Y);
        stream.Read(attachedRotation.Z);
        stream.Read(syncRotation);
    }
    stream.Read(materials);
    CObjectPool* pool = pNetGame->GetObjectPool();
    pool->New(id, model, position, rotation, distance);
    CObject* object = pool->GetAt(id);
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
        object->DisableCameraCollision();
}

// 0x0001b1d0
void ScrSetObjectMaterial(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CObjectPool* pool = pNetGame->GetObjectPool();
    WORD id;
    stream.Read(id);
    CObject* object = pool->GetAt(id);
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
void ScrSetObjectPos(RPCParameters* parameters)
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
    CEntity* object = pNetGame->GetObjectPool()->GetAt(id);
    if (object)
        object->TeleportTo(x, y, z);
}

// 0x0001b650
void ScrSetObjectRotation(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    VECTOR rotation;
    stream.Read(id);
    stream.Read(rotation.X);
    stream.Read(rotation.Y);
    stream.Read(rotation.Z);
    CObjectPool* pool = pNetGame->GetObjectPool();
    if (pool)
    {
        CObject* object = pool->GetAt(id);
        if (object)
            object->InstantRotate(&rotation);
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
    CObjectPool* pool = pNetGame->GetObjectPool();
    CPlayerPool* players = pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    CEntity* object = pool->GetAt(id);
    if (object)
    {
        if (local && local->m_pSurfingEntity == object)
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
    ScriptCommand(&create_explosion_with_radius, (double)x, (double)y, (double)z, type, (double)radius);
}

// 0x0001b950
void ScrShowNameTag(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    BYTE show;
    stream.Read(id);
    stream.Read(show);
    if (pNetGame->GetPlayerPool()->GetSlotState(id))
        pNetGame->GetPlayerPool()->GetAt(id)->ShowNameTag(show);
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
    CObjectEdit* edit = g_deviceObjectEdit;
    if (edit && edit->editing && edit->GetObjectId() == id)
        return;
    CObject* object = pNetGame->GetObjectPool()->GetAt(id);
    if (object)
        object->MoveTo(x, y, z, speed, rotationX, rotationY, rotationZ);
}

// 0x0001bbe0
void ScrStopObject(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CObject* object = pNetGame->GetObjectPool()->GetAt(id);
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
    CObject* object = pNetGame->GetObjectPool()->GetAt(id);
    if (object)
        object->DisableCameraCollision();
}

// 0x0001bd60
void ScrNumberPlate(RPCParameters* parameters)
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
        CVehiclePool* pool = pNetGame->GetVehiclePool();
        if (pool && id < 2000 && pool->m_bVehicleSlotState[id])
            pool->m_pVehicles[id]->SetLicensePlateText(text);
    }
}

// 0x0001be80
void ScrTogglePlayerSpectating(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CPlayerPool* players = pNetGame->GetPlayerPool();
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
    CPlayerPool* players = pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    local->m_byteSpectateMode = mode;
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
    CPlayerPool* players = pNetGame->GetPlayerPool();
    CLocalPlayer* local = players->GetLocalPlayer();
    local->m_byteSpectateMode = mode;
    local->SpectateVehicle(id);
}

// 0x0001c0f0
void ScrRemoveComponent(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    if (!pool)
        return;
    WORD id, component;
    stream.Read(id);
    stream.Read(component);
    if (pool->GetSlotState(id))
        pool->GetAt(id)->RemoveComponent(component);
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
    CObject* object = pNetGame->GetObjectPool()->GetAt(id);
    if (!object)
        return;
    if (player == pNetGame->GetPlayerPool()->GetLocalPlayerID())
    {
        CPlayerPed* ped = pNetGame->GetPlayerPool()->GetLocalPlayer()->GetPlayerPed();
        ScriptCommand(&g_rpcAttachObjectToPlayerCommand, object->m_dwGTAId, ped->m_dwGTAId, (double)offsetX, (double)offsetY, (double)offsetZ, (double)rotationX, (double)rotationY,
                      (double)rotationZ);
    }
    else
    {
        CRemotePlayer* remote = pNetGame->GetPlayerPool()->GetAt(player);
        if (!remote)
            return;
        CPlayerPed* ped = remote->GetPlayerPed();
        ScriptCommand(&g_rpcAttachObjectToPlayerCommand, object->m_dwGTAId, ped->m_dwGTAId, (double)offsetX, (double)offsetY, (double)offsetZ, (double)rotationX, (double)rotationY,
                      (double)rotationZ);
    }
}

// 0x0001c390
char g_menuText[257] = "";

void ScrInitMenu(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!pNetGame)
        return;
    CMenuPool* pool = pNetGame->GetMenuPool();
    BYTE id;
    BOOL twoColumns;
    float x;
    float y;
    float width1;
    float width2 = 0.0f;
    MENU_INT interaction;
    stream.Read(id);
    stream.Read(twoColumns);
    memset(g_menuText, 0, sizeof(g_menuText));
    stream.Read(g_menuText, 32);
    stream.Read(x);
    stream.Read(y);
    stream.Read(width1);
    if (twoColumns)
        stream.Read(width2);
    stream.Read(interaction.bMenu);
    for (BYTE i = 0; i < 12; i++)
        stream.Read(interaction.bRow[i]);
    CMenu* menu;
    if (pool->GetSlotState(id))
        pool->Delete(id);
    menu = pool->New(id, x, y, ((BYTE)twoColumns) + 1, width1, width2, &interaction);
    if (!menu)
        return;
    BYTE count;
    menu->SetTitle(g_menuText);
    memset(g_menuText, 0, sizeof(g_menuText));
    stream.Read(g_menuText, 32);
    menu->SetColumnTitle(0, g_menuText);
    stream.Read(count);
    if (count > 12)
        return;
    for (BYTE row = 0; row < count; row++)
    {
        memset(g_menuText, 0, sizeof(g_menuText));
        stream.Read(g_menuText, 32);
        menu->AddMenuItem(0, row, g_menuText);
    }
    if (twoColumns)
    {
        memset(g_menuText, 0, sizeof(g_menuText));
        stream.Read(g_menuText, 32);
        menu->SetColumnTitle(1, g_menuText);
        stream.Read(count);
        if (count > 12)
            return;
        for (BYTE row = 0; row < count; row++)
        {
            memset(g_menuText, 0, sizeof(g_menuText));
            stream.Read(g_menuText, 32);
            menu->AddMenuItem(1, row, g_menuText);
        }
    }
}

// 0x0001c650
void ScrShowMenu(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!pNetGame)
        return;
    BYTE id;
    stream.Read(id);
    CMenuPool* menus = pNetGame->GetMenuPool();
    menus->ShowMenu(id);
}

// 0x0001c700
void ScrHideMenu(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!pNetGame)
        return;
    BYTE id;
    stream.Read(id);
    CMenuPool* menus = pNetGame->GetMenuPool();
    menus->HideMenu(id);
}

// 0x0001c7b0
void ScrSetPlayerWantedLevel(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    if (!pGame)
        return;
    BYTE level;
    stream.Read(level);
    pGame->SetWantedLevel(level);
}

// 0x0001c850
void ScrShowTextDraw(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD length = 0;
    CTextDrawPool* pool = pNetGame->GetTextDrawPool();
    if (pool)
    {
        WORD id;
        TEXT_DRAW_TRANSMIT info;
        char text[800];
        stream.Read(id);
        stream.Read((char*)&info, 63);
        stream.Read(length);
        if (length >= 800)
        {
            if (pChatWindow)
                pChatWindow->AddInfoMessage("Warning: ignoring large TextDraw size=%u", (unsigned)length);
        }
        else
        {
            stream.Read(text, length);
            text[length] = 0;
            pool->New(id, &info, text);
        }
    }
}

// 0x0001c980
void ScrHideTextDraw(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CTextDrawPool* pool = pNetGame->GetTextDrawPool();
    if (pool)
    {
        WORD id;
        stream.Read(id);
        pool->Delete(id);
    }
}

// 0x0001ca30
void ScrEditTextDraw(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    WORD length = 0;
    CTextDrawPool* pool = pNetGame->GetTextDrawPool();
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
            CTextDraw* draw = pool->GetAt(id);
            if (draw)
                draw->SetText(text);
        }
    }
}

// 0x0001cb40
void ScrAddGangZone(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = pNetGame->GetGangZonePool();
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
        zones->New(id, minX, minY, maxX, maxY, color);
    }
}

// 0x0001cc60
void ScrRemoveGangZone(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = pNetGame->GetGangZonePool();
    if (zones)
    {
        WORD id;
        stream.Read(id);
        zones->Delete(id);
    }
}

// 0x0001cd10
void ScrFlashGangZone(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = pNetGame->GetGangZonePool();
    if (zones)
    {
        WORD id;
        DWORD color;
        stream.Read(id);
        stream.Read(color);
        zones->Flash(id, color);
    }
}

// 0x0001cdd0
void ScrStopFlashGangZone(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CGangZonePool* zones = pNetGame->GetGangZonePool();
    if (zones)
    {
        WORD id;
        stream.Read(id);
        zones->StopFlash(id);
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
    VECTOR position = {0, 0, 0};
    float radius = 0;
    bool spatial = false;
    stream.Read(length);
    stream.Read(url, length);
    stream.Read(position.X);
    stream.Read(position.Y);
    stream.Read(position.Z);
    stream.Read(radius);
    stream.ReadBits((BYTE*)&spatial, 8, true);
    if (g_renderAudioStream)
        g_renderAudioStream->Play(url, position.X, position.Y, position.Z, radius, spatial);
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
    CObjectEdit* edit = g_deviceObjectEdit;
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
    CActorPool* pool = pNetGame->GetActorPool();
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
        CActor* actor = pool->GetAt(id);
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
    CActorPool* pool = pNetGame->GetActorPool();
    if (pool)
    {
        CActor* actor = pool->GetAt(id);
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
    CActorPool* pool = pNetGame->GetActorPool();
    if (pool)
    {
        CActor* actor = pool->GetAt(id);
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
    VECTOR position;
    stream.Read(id);
    stream.Read(position.X);
    stream.Read(position.Y);
    stream.Read(position.Z);
    CActorPool* pool = pNetGame->GetActorPool();
    if (pool)
    {
        CActor* actor = pool->GetAt(id);
        if (actor)
            actor->TeleportTo(position.X, position.Y, position.Z);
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
    CActorPool* pool = pNetGame->GetActorPool();
    if (pool)
    {
        CActor* actor = pool->GetAt(id);
        if (actor)
            actor->SetHealth(health);
    }
}

// 0x0001d780
void ScrSetPlayerVirtualWorld(RPCParameters* parameters)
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
    CPlayerPool* pool = pNetGame->GetPlayerPool();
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
        if (pool->GetLocalPlayerID() == killer)
        {
            killerName = pool->GetLocalPlayerName();
            killerColor = pool->GetLocalPlayer()->GetPlayerColorAsARGB();
        }
        else
        {
            if (pool->GetSlotState(killer))
            {
                killerName = pool->GetPlayerName(killer);
                killerColor = pool->GetAt(killer)->GetPlayerColorAsARGB();
            }
            else
            {
                killerName = NULL;
                killerColor = 0;
            }
        }
    }
    if (pool->GetLocalPlayerID() == victim)
    {
        victimName = pool->GetLocalPlayerName();
        victimColor = pool->GetLocalPlayer()->GetPlayerColorAsARGB();
    }
    else
    {
        if (pool->GetSlotState(victim))
        {
            victimName = pool->GetPlayerName(victim);
            victimColor = pool->GetAt(victim)->GetPlayerColorAsARGB();
        }
        else
        {
            victimName = NULL;
            victimColor = 0;
        }
    }
    if (pDeathWindow)
        pDeathWindow->AddMessage(killerName, victimName, killerColor, victimColor, weapon);
}
// 0x0001da90
void ScrSetPlayerName(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = pNetGame->GetPlayerPool();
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
            pool->SetPlayerName(id, name);
        if (pool->GetLocalPlayerID() == id)
            pool->m_strLocalPlayerName.assign(name, strlen(name));
    }
}

// 0x0001dbf0
void RegisterScriptRPCs(RakClientInterface* client)
{
    client->RegisterAsRemoteProcedureCall(RPC_ScrDisableVehicleCollisions, ScrDisableVehicleCollisions);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerMapIcon, ScrSetMapIcon);
    client->RegisterAsRemoteProcedureCall(RPC_ScrRemovePlayerMapIcon, ScrDisableMapIcon);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerAmmo, ScrSetWeaponAmmo);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetGravity, ScrSetGravity);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleHealth, ScrSetVehicleHealth);
    client->RegisterAsRemoteProcedureCall(RPC_ScrAttachTrailerToVehicle, ScrAttachTrailerToVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDetachTrailerFromVehicle, ScrDetachTrailerFromVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrCreateObject, ScrCreateObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetObjectPosition, ScrSetObjectPos);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetObjectRotation, ScrSetObjectRotation);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDestroyObject, ScrDestroyObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrCreateExplosion, ScrCreateExplosion);
    client->RegisterAsRemoteProcedureCall(RPC_ScrShowPlayerNametagForPlayer, ScrShowNameTag);
    client->RegisterAsRemoteProcedureCall(RPC_ScrMoveObject, ScrMoveObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrStopObject, ScrStopObject);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetNumberPlate, ScrNumberPlate);
    client->RegisterAsRemoteProcedureCall(RPC_ScrTogglePlayerSpectating, ScrTogglePlayerSpectating);
    client->RegisterAsRemoteProcedureCall(RPC_Unknown125, ScrRpc125);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPlayerSpectatePlayer, ScrPlayerSpectatePlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPlayerSpectateVehicle, ScrPlayerSpectateVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrMoveVehicleComponent, ScrRemoveComponent);
    client->RegisterAsRemoteProcedureCall(RPC_ScrForceClassSelection, ScrForceSpawnSelection);
    client->RegisterAsRemoteProcedureCall(RPC_ScrAttachObjectToPlayer, ScrAttachObjectToPlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerWantedLevel, ScrSetPlayerWantedLevel);
    client->RegisterAsRemoteProcedureCall(RPC_ScrShowTextDraw, ScrShowTextDraw);
    client->RegisterAsRemoteProcedureCall(RPC_ScrHideTextDrawForPlayer, ScrHideTextDraw);
    client->RegisterAsRemoteProcedureCall(RPC_ScrTextDrawSetString, ScrEditTextDraw);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneCreate, ScrAddGangZone);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneDestroy, ScrRemoveGangZone);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneFlash, ScrFlashGangZone);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGangZoneStopFlash, ScrStopFlashGangZone);
    client->RegisterAsRemoteProcedureCall(RPC_ScrApplyAnimation, ScrApplyAnimation);
    client->RegisterAsRemoteProcedureCall(RPC_ScrClearAnimations, ScrClearAnimations);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerSpecialAction, ScrSetSpecialAction);
    client->RegisterAsRemoteProcedureCall(RPC_ScrEnableStuntBonusForPlayer, ScrEnableStuntBonus);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerFightingStyle, ScrSetPlayerFightingStyle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerVelocity, ScrSetPlayerVelocity);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleVelocity, ScrSetVehicleVelocity);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerWidescreen, ScrSetPlayerWidescreen);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleTires, ScrSetVehicleTires);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerDrunkVisuals, ScrSetPlayerDrunkVisuals);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerDrunkHandling, ScrSetPlayerDrunkHandling);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPlayCrimeReport, ScrPlayCrimeReport);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetSpawnInfo, ScrSetSpawnInfo);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerTeam, ScrSetPlayerTeam);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerSkin, ScrSetPlayerSkin);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerName, ScrSetPlayerName);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerPosition, ScrSetPlayerPos);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerPositionFindZ, ScrSetPlayerPosFindZ);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerHealth, ScrSetPlayerHealth);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPutPlayerInVehicle, ScrPutPlayerInVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrRemovePlayerFromVehicle, ScrRemovePlayerFromVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerColor, ScrSetPlayerColor);
    client->RegisterAsRemoteProcedureCall(RPC_ScrDisplayGametext, ScrDisplayGameText);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerInterior, ScrSetInterior);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraPosition, ScrSetCameraPos);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerCameraLookAt, ScrSetCameraLookAt);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehiclePosition, ScrSetVehiclePos);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleZAngle, ScrSetVehicleZAngle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetVehicleParamsForPlayer, ScrVehicleParams);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetCameraBehindPlayer, ScrSetCameraBehindPlayer);
    client->RegisterAsRemoteProcedureCall(RPC_ScrTogglePlayerControllable, ScrTogglePlayerControllable);
    client->RegisterAsRemoteProcedureCall(RPC_ScrPlaySound, ScrPlaySound);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerWorldBounds, ScrSetWorldBounds);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGivePlayerMoney, ScrHaveSomeMoney);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerFacingAngle, ScrSetPlayerFacingAngle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrResetPlayerMoney, ScrResetMoney);
    client->RegisterAsRemoteProcedureCall(RPC_ScrResetPlayerWeapons, ScrResetPlayerWeapons);
    client->RegisterAsRemoteProcedureCall(RPC_ScrGivePlayerWeapon, ScrGivePlayerWeapon);
    client->RegisterAsRemoteProcedureCall(RPC_Unknown64, ScrRpc64);
    client->RegisterAsRemoteProcedureCall(RPC_ScrLinkVehicleToInterior, ScrLinkVehicle);
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerArmor, ScrSetPlayerArmour);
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
    client->RegisterAsRemoteProcedureCall(RPC_ScrSetPlayerVirtualWorld, ScrSetPlayerVirtualWorld);
    client->RegisterAsRemoteProcedureCall(RPC_ScrInitMenu, ScrInitMenu);
    client->RegisterAsRemoteProcedureCall(RPC_ScrShowMenu, ScrShowMenu);
    client->RegisterAsRemoteProcedureCall(RPC_ScrHideMenu, ScrHideMenu);
}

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
        ((CPlayerPool*)0)->SetPlayerName(0, 0);
    return value;
}
