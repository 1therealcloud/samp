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

#include <BitStream.h>
#include <RakClientInterface.h>
#include <StringCompressor.h>

#include <string.h>
#if !defined(MATCHING)
// 0x00117694
const int g_rpcScrDestroyObject = 47;
#endif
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
// 0x001182d8
#if !defined(MATCHING)
extern const char g_objectEditGlyphDefault[4] = "0";
#endif
#if !defined(MATCHING)
// 0x001182d8
const int g_rpcUnknown001182D8 = 48;
#endif
#if !defined(MATCHING)
// 0x001182dc
const int g_rpcScrSetActorHealth = 178;
#endif
#if !defined(MATCHING)
// 0x001182e0
const int g_rpcScrSetActorPosition = 176;
#endif
#if !defined(MATCHING)
// 0x001182e4
const int g_rpcScrSetActorRotation = 175;
#endif
#if !defined(MATCHING)
// 0x001182e8
const int g_rpcScrClearActorAnimations = 174;
#endif
#if !defined(MATCHING)
// 0x001182ec
const int g_rpcScrSetActorAnimation = 173;
#endif
#if !defined(MATCHING)
// 0x001182f0
const int g_rpcScrStopObjectCameraCollision = 169;
#endif
#if !defined(MATCHING)
// 0x001182f4
const int g_rpcScrSetObjectMaterial = 84;
#endif
#if !defined(MATCHING)
// 0x001182f8
extern const int g_textDrawClickRpc = 83;
#endif
#if !defined(MATCHING)
// 0x001182fc
const int g_rpcScrInterpolateCamera = 82;
#endif
#if !defined(MATCHING)
// 0x00118300
const int g_rpcScrAttachCameraToObject = 81;
#endif
// 0x00118304
#if !defined(MATCHING)
extern const char g_objectEditGlyphYPosition[4] = "7";
#endif
#if !defined(MATCHING)
// 0x00118304
const int g_rpcScrDeathMessage = 55;
#endif
// 0x00118308
#if !defined(MATCHING)
extern const char g_objectEditGlyphYScale[4] = "A";
#endif
#if !defined(MATCHING)
// 0x00118308
const int g_rpcScrLinkVehicleToInterior = 65;
#endif
#if !defined(MATCHING)
// 0x0011830c
const int g_rpcUnknown0011830C = 64;
#endif
#if !defined(MATCHING)
// 0x00118310
const int g_rpcScrGivePlayerWeapon = 22;
#endif
#if !defined(MATCHING)
// 0x00118314
const int g_rpcScrResetPlayerWeapons = 21;
#endif
#if !defined(MATCHING)
// 0x00118318
const int g_rpcScrResetPlayerMoney = 20;
#endif
#if !defined(MATCHING)
// 0x0011831c
const int g_rpcScrSetPlayerFacingAngle = 19;
#endif
#if !defined(MATCHING)
// 0x00118320
const int g_rpcScrGivePlayerMoney = 18;
#endif
#if !defined(MATCHING)
// 0x00118324
const int g_rpcScrSetPlayerWorldBounds = 17;
#endif
#if !defined(MATCHING)
// 0x00118328
const int g_rpcScrPlaySound = 16;
#endif
#if !defined(MATCHING)
// 0x0011832c
const int g_rpcScrTogglePlayerControllable = 15;
#endif
#if !defined(MATCHING)
// 0x00118330
const int g_rpcScrSetCameraBehindPlayer = 162;
#endif
#if !defined(MATCHING)
// 0x00118334
const int g_rpcScrSetVehicleParamsForPlayer = 161;
#endif
#if !defined(MATCHING)
// 0x00118338
const int g_rpcScrSetVehicleZAngle = 160;
#endif
#if !defined(MATCHING)
// 0x0011833c
const int g_rpcScrSetVehiclePosition = 159;
#endif
#if !defined(MATCHING)
// 0x00118340
const int g_rpcScrSetPlayerCameraLookAt = 158;
#endif
#if !defined(MATCHING)
// 0x00118344
const int g_rpcScrSetPlayerCameraPosition = 157;
#endif
#if !defined(MATCHING)
// 0x00118348
const int g_rpcScrSetPlayerInterior = 156;
#endif
#if !defined(MATCHING)
// 0x0011834c
const int g_rpcScrDisplayGametext = 73;
#endif
// 0x00118350
#if !defined(MATCHING)
extern const char g_objectEditGlyphSave[4] = "H";
#endif
#if !defined(MATCHING)
// 0x00118350
const int g_rpcScrSetPlayerColor = 72;
#endif
// 0x00118354
#if !defined(MATCHING)
extern const char g_deathWeaponBackgroundGlyph[2] = "G";
#endif
#if !defined(MATCHING)
// 0x00118354
const int g_rpcScrRemovePlayerFromVehicle = 71;
#endif
#if !defined(MATCHING)
// 0x00118358
const int g_rpcScrPutPlayerInVehicle = 70;
#endif
#if !defined(MATCHING)
// 0x0011835c
const int g_rpcScrSetPlayerHealth = 14;
#endif
#if !defined(MATCHING)
// 0x00118360
const int g_rpcScrSetPlayerPositionFindZ = 13;
#endif
#if !defined(MATCHING)
// 0x00118364
const int g_rpcScrSetPlayerPosition = 12;
#endif
#if !defined(MATCHING)
// 0x00118368
const int g_rpcScrSetPlayerSkin = 153;
#endif
#if !defined(MATCHING)
// 0x0011836c
const int g_rpcScrSetPlayerName = 11;
#endif
// 0x00118370
#if !defined(MATCHING)
extern const char g_playerTagStatusFront[2] = "E";
#else
// playertags asm takes it by address
#pragma comment(linker, "/alternatename:?g_playerTagStatusFront@@3QBDB=??_C@_01DDCIFGEA@E?$AA@")
#endif
#if !defined(MATCHING)
// 0x00118370
const int g_rpcScrSetPlayerTeam = 69;
#endif
#if !defined(MATCHING)
// 0x00118374
const int g_rpcScrSetSpawnInfo = 68;
#endif
#if !defined(MATCHING)
// 0x00118378
const int g_rpcScrRemoveBuildingForPlayer = 43;
#endif
#if !defined(MATCHING)
// 0x0011837c
const int g_rpcScrStopAudioStream = 42;
#endif
#if !defined(MATCHING)
// 0x00118380
const int g_rpcScrPlayAudioStream = 41;
#endif
#if !defined(MATCHING)
// 0x00118384
const int g_rpcScrSetPlayerAttachedObject = 113;
#endif
#if !defined(MATCHING)
// 0x00118388
const int g_rpcScrSetPlayerArmedWeapon = 67;
#endif
#if !defined(MATCHING)
// 0x0011838c
const int g_rpcScrSetPlayerDrunkLevel = 35;
#endif
#if !defined(MATCHING)
// 0x00118390
const int g_rpcScrSetPlayerShopName = 33;
#endif
// 0x00118394
#if !defined(MATCHING)
extern const char g_objectEditGlyphXScale[4] = "9";
#endif
#if !defined(MATCHING)
// 0x00118394
const int g_rpcScrMoveVehicleComponent = 57;
#endif
#if !defined(MATCHING)
// 0x00118398
const int g_rpcScrPlayerSpectateVehicle = 127;
#endif
#if !defined(MATCHING)
// 0x0011839c
const int g_rpcScrPlayerSpectatePlayer = 126;
#endif
#if !defined(MATCHING)
// 0x001183a0
const int g_rpcUnknown001183A0 = 125;
#endif
#if !defined(MATCHING)
// 0x001183a4
const int g_rpcScrTogglePlayerSpectating = 124;
#endif
#if !defined(MATCHING)
// 0x001183a8
const int g_rpcScrSetNumberPlate = 123;
#endif
#if !defined(MATCHING)
// 0x001183ac
const int g_rpcScrStopObject = 122;
#endif
#if !defined(MATCHING)
// 0x001183b0
const int g_rpcScrMoveObject = 99;
#endif
#if !defined(MATCHING)
// 0x001183b4
const int g_rpcScrShowPlayerNametagForPlayer = 80;
#endif
#if !defined(MATCHING)
// 0x001183b8
const int g_rpcScrCreateExplosion = 79;
#endif
#if !defined(MATCHING)
// 0x001183bc
const int g_rpcScrSetObjectRotation = 46;
#endif
#if !defined(MATCHING)
// 0x001183c0
const int g_rpcScrSetObjectPosition = 45;
#endif
#if !defined(MATCHING)
// 0x001183c4
const int g_rpcScrCreateObject = 44;
#endif
#if !defined(MATCHING)
// 0x001183c8
const int g_rpcScrDetachTrailerFromVehicle = 149;
#endif
#if !defined(MATCHING)
// 0x001183cc
const int g_rpcScrAttachTrailerToVehicle = 148;
#endif
#if !defined(MATCHING)
// 0x001183d0
const int g_rpcScrSetVehicleHealth = 147;
#endif
#if !defined(MATCHING)
// 0x001183d4
const int g_rpcScrSetGravity = 146;
#endif
#if !defined(MATCHING)
// 0x001183d8
const int g_rpcScrSetPlayerAmmo = 145;
#endif
#if !defined(MATCHING)
// 0x001183dc
const int g_rpcScrRemovePlayerMapIcon = 144;
#endif
// 0x001183e0
#if !defined(MATCHING)
extern const char g_objectEditGlyphZPosition[4] = "8";
#endif
#if !defined(MATCHING)
// 0x001183e0
const int g_rpcScrSetPlayerMapIcon = 56;
#endif
#if !defined(MATCHING)
// 0x001183e4
const int g_rpcScrPlayCrimeReport = 112;
#endif
#if !defined(MATCHING)
// 0x001183e8
const int g_rpcUnknown001183E8 = 150;
#endif
#if !defined(MATCHING)
// 0x001183ec
const int g_rpcUnknown001183EC = 92;
#endif
#if !defined(MATCHING)
// 0x001183f0
const int g_rpcScrSetVehicleTires = 98;
#endif
#if !defined(MATCHING)
// 0x001183f4
const int g_rpcScrSetPlayerWidescreen = 111;
#endif
#if !defined(MATCHING)
// 0x001183f8
const int g_rpcScrSetVehicleVelocity = 91;
#endif
#if !defined(MATCHING)
// 0x001183fc
const int g_rpcScrSetPlayerVelocity = 90;
#endif
// 0x00118400
#if !defined(MATCHING)
extern const char g_fontMeasureProbe[2] = "Y";
#endif
#if !defined(MATCHING)
// 0x00118400
const int g_rpcScrSetPlayerFightingStyle = 89;
#endif
#if !defined(MATCHING)
// 0x00118404
const int g_rpcScrEnableStuntBonusForPlayer = 104;
#endif
#if !defined(MATCHING)
// 0x00118408
const int g_rpcScrSetPlayerSpecialAction = 88;
#endif
#if !defined(MATCHING)
// 0x0011840c
const int g_rpcScrClearAnimations = 87;
#endif
#if !defined(MATCHING)
// 0x00118410
const int g_rpcScrApplyAnimation = 86;
#endif
#if !defined(MATCHING)
// 0x00118414
const int g_rpcScrGangZoneStopFlash = 85;
#endif
#if !defined(MATCHING)
// 0x00118418
const int g_rpcScrGangZoneFlash = 121;
#endif
#if !defined(MATCHING)
// 0x0011841c
const int g_rpcScrGangZoneDestroy = 120;
#endif
#if !defined(MATCHING)
// 0x00118420
const int g_rpcScrGangZoneCreate = 108;
#endif
#if !defined(MATCHING)
// 0x00118424
const int g_rpcScrTextDrawSetString = 105;
#endif
#if !defined(MATCHING)
// 0x00118428
const int g_rpcScrHideTextDrawForPlayer = 135;
#endif
#if !defined(MATCHING)
// 0x0011842c
const int g_rpcScrShowTextDraw = 134;
#endif
#if !defined(MATCHING)
// 0x00118430
const int g_rpcScrSetPlayerWantedLevel = 133;
#endif
#if !defined(MATCHING)
// 0x00118434
const int g_rpcScrHideMenu = 78;
#endif
#if !defined(MATCHING)
// 0x00118438
const int g_rpcScrShowMenu = 77;
#endif
#if !defined(MATCHING)
// 0x0011843c
const int g_rpcScrInitMenu = 76;
#endif
#if !defined(MATCHING)
// 0x00118440
const int g_rpcScrAttachObjectToPlayer = 75;
#endif
#if !defined(MATCHING)
// 0x00118444
const int g_rpcScrForceClassSelection = 74;
#endif
#if !defined(MATCHING)
// 0x00118448
const int g_rpcScrDisableVehicleCollisions = 167;
#endif
#if !defined(MATCHING)
// 0x00118490
extern const float g_dialogLineScale = 1.5f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_dialogLineScale@@3MB=__real@3fc00000")
#define g_dialogLineScale (1.5f)
#endif
// 0x001184c0
#if !defined(MATCHING)
extern const char g_objectEditGlyphZScale[4] = "B";
#endif
#if !defined(MATCHING)
// 0x001184c0
const int g_rpcScrSetPlayerArmor = 66;
#endif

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
        ((CNetGame*)g_pNetGame)->disableVehicleCollisions = (BYTE)disabled;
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
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableVehicleCollisions));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrForceClassSelection));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrAttachObjectToPlayer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrInitMenu));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowMenu));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrHideMenu));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerWantedLevel));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowTextDraw));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrHideTextDrawForPlayer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrTextDrawSetString));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGangZoneCreate));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGangZoneDestroy));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGangZoneFlash));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGangZoneStopFlash));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrApplyAnimation));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrClearAnimations));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerSpecialAction));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrEnableStuntBonusForPlayer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerFightingStyle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerVelocity));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleVelocity));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerWidescreen));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleTires));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown001183EC));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown001183E8));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlayCrimeReport));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerMapIcon));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrRemovePlayerMapIcon));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerAmmo));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetGravity));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleHealth));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrAttachTrailerToVehicle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDetachTrailerFromVehicle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreateObject));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetObjectPosition));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetObjectRotation));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyObject));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreateExplosion));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowPlayerNametagForPlayer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrMoveObject));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrStopObject));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetNumberPlate));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrTogglePlayerSpectating));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown001183A0));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlayerSpectatePlayer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlayerSpectateVehicle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrMoveVehicleComponent));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerShopName));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerDrunkLevel));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerArmedWeapon));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerAttachedObject));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlayAudioStream));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrStopAudioStream));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrRemoveBuildingForPlayer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetSpawnInfo));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerTeam));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerName));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerSkin));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerPosition));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerPositionFindZ));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerHealth));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPutPlayerInVehicle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrRemovePlayerFromVehicle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerColor));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisplayGametext));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerInterior));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerCameraPosition));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerCameraLookAt));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehiclePosition));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleZAngle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleParamsForPlayer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetCameraBehindPlayer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrTogglePlayerControllable));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlaySound));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerWorldBounds));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGivePlayerMoney));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerFacingAngle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrResetPlayerMoney));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrResetPlayerWeapons));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGivePlayerWeapon));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown0011830C));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrLinkVehicleToInterior));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDeathMessage));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrAttachCameraToObject));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrInterpolateCamera));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_textDrawClickRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetObjectMaterial));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrStopObjectCameraCollision));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetActorAnimation));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrClearActorAnimations));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetActorRotation));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetActorPosition));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetActorHealth));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown001182D8));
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
    pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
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
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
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
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    DWORD ref = ((CNetGame*)g_pNetGame)->GetVehiclePool()->GetRef((int)id);
    CVehicle* vehicle = ((CNetGame*)g_pNetGame)->GetVehiclePool()->Get(id);
    if (ref && vehicle)
        g_pGame->GetPlayerPed()->PutIntoVehicle(ref, seat);
}

// 0x00019240
void ScrSetPlayerTeam(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
        CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
        if (pool && pool->DoesExist(id))
            ((CNetGame*)g_pNetGame)->GetVehiclePool()->Get(id)->Teleport(x, y, z);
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
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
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
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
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
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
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
    CObjectPool* pool = ((CNetGame*)g_pNetGame)->GetObjectPool();
    if (id <= 2100 && pool->active[id])
    {
        CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
        CLocalPlayer* local = players->GetLocalPlayer();
        local->m_state.spectateProcessed = 1;
        CEntity* object = ((CNetGame*)g_pNetGame)->GetObjectPool()->Get(id);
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
        CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldBounds[0]);
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldBounds[1]);
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldBounds[2]);
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldBounds[3]);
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    ((CNetGame*)g_pNetGame)->CreateMapIcon(id, position[0], position[1], position[2], icon, color, type);
}

// 0x0001a3e0
void ScrRemovePlayerMapIcon(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)input, bits / 8 + 1, false);
    BYTE id;
    stream.Read(id);
    ((CNetGame*)g_pNetGame)->RemoveMapIcon(id);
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
    pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CLocalPlayer* local = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalPlayer();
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
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    if (pool && pool->DoesExist(id))
    {
        CVehicle* vehicle = ((CNetGame*)g_pNetGame)->GetVehiclePool()->Get(id);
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
    if (!((CNetGame*)g_pNetGame)->GetVehiclePool())
        return;
    WORD trailerId, tractorId;
    stream.Read(trailerId);
    stream.Read(tractorId);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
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
    if (!((CNetGame*)g_pNetGame)->GetVehiclePool())
        return;
    RakNet::BitStream stream((char*)input, (int)bits / 8 + 1, false);
    WORD id;
    stream.Read(id);
    CVehicle* vehicle = ((CNetGame*)g_pNetGame)->GetVehiclePool()->Get(id);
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
    CObjectPool* pool = ((CNetGame*)g_pNetGame)->GetObjectPool();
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
    CObjectPool* pool = ((CNetGame*)g_pNetGame)->GetObjectPool();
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
    CEntity* object = ((CNetGame*)g_pNetGame)->GetObjectPool()->Get(id);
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
    CObjectPool* pool = ((CNetGame*)g_pNetGame)->GetObjectPool();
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
    CObjectPool* pool = ((CNetGame*)g_pNetGame)->GetObjectPool();
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    if (((CNetGame*)g_pNetGame)->GetPlayerPool()->IsConnected(id))
        ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetPlayer(id)->ShowNameTag(show);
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
    CObject* object = (CObject*)((CNetGame*)g_pNetGame)->GetObjectPool()->Get(id);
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
    CObject* object = (CObject*)((CNetGame*)g_pNetGame)->GetObjectPool()->Get(id);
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
    CEntity* object = ((CNetGame*)g_pNetGame)->GetObjectPool()->Get(id);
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
        CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
        if (pool && id < 2000 && pool->m_bNotEmpty[id])
            pool->m_pObjects[id]->SetLicensePlateText(text);
    }
}

// 0x0001be80
void ScrTogglePlayerSpectating(RPCParameters* parameters)
{
    unsigned char* input = parameters->input;
    const int bits = (int)parameters->numberOfBitsOfData;
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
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
    CObject* object = (CObject*)((CNetGame*)g_pNetGame)->GetObjectPool()->Get(id);
    if (!object)
        return;
    if (player == ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalId())
    {
        CPed* ped = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalPlayer()->GetPed();
        Scripting::ProcessCommand(&g_rpcAttachObjectToPlayerCommand, *(DWORD*)((BYTE*)object + 0x44), *(DWORD*)((BYTE*)ped + 0x44), (double)offsetX, (double)offsetY,
                              (double)offsetZ, (double)rotationX, (double)rotationY, (double)rotationZ);
    }
    else
    {
        CRemotePlayer* remote = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetPlayer(player);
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
    CMenuPool* pool = ((CNetGame*)g_pNetGame)->GetMenuPool();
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
    CMenuPool* menus = ((CNetGame*)g_pNetGame)->GetMenuPool();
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
    CMenuPool* menus = ((CNetGame*)g_pNetGame)->GetMenuPool();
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
    CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->GetTextDrawPool();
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
    CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->GetTextDrawPool();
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
    CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->GetTextDrawPool();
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
    CGangZonePool* zones = ((CNetGame*)g_pNetGame)->GetGangZonePool();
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
    CGangZonePool* zones = ((CNetGame*)g_pNetGame)->GetGangZonePool();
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
    CGangZonePool* zones = ((CNetGame*)g_pNetGame)->GetGangZonePool();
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
    CGangZonePool* zones = ((CNetGame*)g_pNetGame)->GetGangZonePool();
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
    CActorPool* pool = ((CNetGame*)g_pNetGame)->GetActorPool();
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
    CActorPool* pool = ((CNetGame*)g_pNetGame)->GetActorPool();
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
    CActorPool* pool = ((CNetGame*)g_pNetGame)->GetActorPool();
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
    CActorPool* pool = ((CNetGame*)g_pNetGame)->GetActorPool();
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
    CActorPool* pool = ((CNetGame*)g_pNetGame)->GetActorPool();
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
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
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
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableVehicleCollisions), ScrDisableVehicleCollisions);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerMapIcon), ScrSetPlayerMapIcon);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrRemovePlayerMapIcon), ScrRemovePlayerMapIcon);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerAmmo), ScrSetPlayerAmmo);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetGravity), ScrSetGravity);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleHealth), ScrSetVehicleHealth);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrAttachTrailerToVehicle), ScrAttachTrailerToVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDetachTrailerFromVehicle), ScrDetachTrailerFromVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreateObject), ScrCreateObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetObjectPosition), ScrSetObjectPosition);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetObjectRotation), ScrSetObjectRotation);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyObject), ScrDestroyObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreateExplosion), ScrCreateExplosion);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowPlayerNametagForPlayer), ScrShowPlayerNametagForPlayer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrMoveObject), ScrMoveObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrStopObject), ScrStopObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetNumberPlate), ScrSetNumberPlate);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrTogglePlayerSpectating), ScrTogglePlayerSpectating);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown001183A0), ScrRpc125);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlayerSpectatePlayer), ScrPlayerSpectatePlayer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlayerSpectateVehicle), ScrPlayerSpectateVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrMoveVehicleComponent), ScrMoveVehicleComponent);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrForceClassSelection), ScrForceClassSelection);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrAttachObjectToPlayer), ScrAttachObjectToPlayer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrInitMenu), ScrInitMenu);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowMenu), ScrShowMenu);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrHideMenu), ScrHideMenu);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerWantedLevel), ScrSetPlayerWantedLevel);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowTextDraw), ScrShowTextDraw);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrHideTextDrawForPlayer), ScrHideTextDrawForPlayer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrTextDrawSetString), ScrTextDrawSetString);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGangZoneCreate), ScrGangZoneCreate);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGangZoneDestroy), ScrGangZoneDestroy);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGangZoneFlash), ScrGangZoneFlash);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGangZoneStopFlash), ScrGangZoneStopFlash);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrApplyAnimation), ScrApplyAnimation);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrClearAnimations), ScrClearAnimations);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerSpecialAction), ScrSetPlayerSpecialAction);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrEnableStuntBonusForPlayer), ScrEnableStuntBonusForPlayer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerFightingStyle), ScrSetPlayerFightingStyle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerVelocity), ScrSetPlayerVelocity);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleVelocity), ScrSetVehicleVelocity);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerWidescreen), ScrSetPlayerWidescreen);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleTires), ScrSetVehicleTires);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown001183EC), ScrPlayerOpcode052C);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown001183E8), ScrPlayerOpcode03FD);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlayCrimeReport), ScrPlayCrimeReport);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetSpawnInfo), ScrSetSpawnInfo);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerTeam), ScrSetPlayerTeam);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerSkin), ScrSetPlayerSkin);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerName), ScrSetPlayerName);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerPosition), ScrSetPlayerPosition);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerPositionFindZ), ScrSetPlayerPositionFindZ);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerHealth), ScrSetPlayerHealth);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPutPlayerInVehicle), ScrPutPlayerInVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrRemovePlayerFromVehicle), ScrRemovePlayerFromVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerColor), ScrSetPlayerColor);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisplayGametext), ScrDisplayGametext);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerInterior), ScrSetPlayerInterior);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerCameraPosition), ScrSetPlayerCameraPosition);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerCameraLookAt), ScrSetPlayerCameraLookAt);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehiclePosition), ScrSetVehiclePosition);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleZAngle), ScrSetVehicleZAngle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleParamsForPlayer), ScrSetVehicleParamsForPlayer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetCameraBehindPlayer), ScrSetCameraBehindPlayer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrTogglePlayerControllable), ScrTogglePlayerControllable);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlaySound), ScrPlaySound);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerWorldBounds), ScrSetPlayerWorldBounds);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGivePlayerMoney), ScrGivePlayerMoney);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerFacingAngle), ScrSetPlayerFacingAngle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrResetPlayerMoney), ScrResetPlayerMoney);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrResetPlayerWeapons), ScrResetPlayerWeapons);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGivePlayerWeapon), ScrGivePlayerWeapon);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown0011830C), ScrRpc64);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrLinkVehicleToInterior), ScrLinkVehicleToInterior);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerArmor), ScrSetPlayerArmor);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDeathMessage), ScrDeathMessage);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerShopName), ScrSetPlayerShopName);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerDrunkLevel), ScrSetPlayerDrunkLevel);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerArmedWeapon), ScrSetPlayerArmedWeapon);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerAttachedObject), ScrSetPlayerAttachedObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrPlayAudioStream), ScrPlayAudioStream);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrStopAudioStream), ScrStopAudioStream);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrRemoveBuildingForPlayer), ScrRemoveBuildingForPlayer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrAttachCameraToObject), ScrAttachCameraToObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrInterpolateCamera), ScrInterpolateCamera);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>((int*)&g_textDrawClickRpc), ClickTextDraw);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetObjectMaterial), ScrSetObjectMaterial);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrStopObjectCameraCollision), ScrStopObjectCameraCollision);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetActorAnimation), ScrSetActorAnimation);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrClearActorAnimations), ScrClearActorAnimations);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetActorRotation), ScrSetActorRotation);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetActorPosition), ScrSetActorPosition);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetActorHealth), ScrSetActorHealth);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcUnknown001182D8), ScrRpc48);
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
