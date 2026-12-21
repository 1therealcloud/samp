#ifndef SCRIPTRPC_H
#define SCRIPTRPC_H

class RakClientInterface;
struct RPCParameters;
namespace Scripting
{
struct OpcodeInfo;
}
namespace RakNet
{
class BitStream;
}
class CObject;
// Reads count material records from an existing borrowed stream.
// 0x0001aba0
void ObjectReadMaterials(unsigned char count, CObject* object, RakNet::BitStream* stream);
// 0x0001ae70
void ScrCreateObject(RPCParameters* parameters);
// 0x0001b1d0
void ScrSetObjectMaterial(RPCParameters* parameters);
// 0x0001c1d0
void ScrAttachObjectToPlayer(RPCParameters* parameters);
// 0x00018a00
void ScrSetPlayerAttachedObject(RPCParameters* parameters);
// Native updates custom-model state; higher-level name remains unestablished.
// 0x0001d780
void ScrRpc48(RPCParameters* parameters);
// 0x00118288
extern const Scripting::OpcodeInfo g_rpcAttachObjectToPlayerCommand;
// 0x0001da90
void ScrSetPlayerName(RPCParameters* parameters);
// 0x000188b0
void ScrSetPlayerDrunkLevel(RPCParameters* parameters);
// 0x00018950
void ScrSetPlayerArmedWeapon(RPCParameters* parameters);
// 0x00019b20
void ScrAttachCameraToObject(RPCParameters* parameters);
// 0x00019c20
void ScrInterpolateCamera(RPCParameters* parameters);
// 0x0001d110
void ClickTextDraw(RPCParameters* parameters);
// 0x0001bca0
void ScrStopObjectCameraCollision(RPCParameters* parameters);
// 0x0001cff0
void ScrRemoveBuildingForPlayer(RPCParameters* parameters);
// 0x00018b40
void ScrPlayCrimeReport(RPCParameters* parameters);
// 0x00018750
void ScrPlayerOpcode052C(RPCParameters* parameters);
// 0x00018800
void ScrPlayerOpcode03FD(RPCParameters* parameters);
// The original returns immediately.
// 0x00017bd0
void ScrRpc125(RPCParameters* parameters);
// Native consumes and discards a WORD, with stream construction/destruction.
// 0x0001a230
void ScrRpc64(RPCParameters* parameters);
// 0x001182b0
extern const Scripting::OpcodeInfo g_rpcPlayerOpcode052cCommand;
// 0x001182c4
extern const Scripting::OpcodeInfo g_rpcPlayerOpcode03fdCommand;
// 0x00017a60
void ScrSetSpawnInfo(RPCParameters* parameters);
// 0x00018250
void ScrSetPlayerFightingStyle(RPCParameters* parameters);
// 0x0001a740
void ScrSetPlayerAmmo(RPCParameters* parameters);
// 0x00019240
void ScrSetPlayerTeam(RPCParameters* parameters);
// 0x00018c80
void ScrSetPlayerSkin(RPCParameters* parameters);
// 0x0001a480
void ScrApplyAnimation(RPCParameters* parameters);
// 0x00018090
void ScrClearAnimations(RPCParameters* parameters);
// 0x0001c0f0
void ScrMoveVehicleComponent(RPCParameters* parameters);
// 0x000185c0
void ScrSetPlayerWidescreen(RPCParameters* parameters);
// 0x00018670
void ScrSetVehicleTires(RPCParameters* parameters);
// 0x00118274
extern const Scripting::OpcodeInfo g_rpcWidescreenCommand;
// 0x0011829c
extern const Scripting::OpcodeInfo g_rpcExplosionCommand;
// 0x0001b540
void ScrSetObjectPosition(RPCParameters* parameters);
// 0x0001b650
void ScrSetObjectRotation(RPCParameters* parameters);
// 0x0001b750
void ScrDestroyObject(RPCParameters* parameters);
// 0x0001ba30
void ScrMoveObject(RPCParameters* parameters);
// 0x0001bbe0
void ScrStopObject(RPCParameters* parameters);
// 0x0001d210
void ScrSetActorAnimation(RPCParameters* parameters);
// 0x0001d3f0
void ScrClearActorAnimations(RPCParameters* parameters);
// 0x0001d4b0
void ScrSetActorRotation(RPCParameters* parameters);
// 0x0001d590
void ScrSetActorPosition(RPCParameters* parameters);
// 0x0001d6a0
void ScrSetActorHealth(RPCParameters* parameters);
// 0x0001a2c0
void ScrSetPlayerMapIcon(RPCParameters* parameters);
// 0x0001a3e0
void ScrRemovePlayerMapIcon(RPCParameters* parameters);
// 0x0001b840
void ScrCreateExplosion(RPCParameters* parameters);
// 0x0001b950
void ScrShowPlayerNametagForPlayer(RPCParameters* parameters);
// 0x000197a0
void ScrSetVehiclePosition(RPCParameters* parameters);
// 0x000198b0
void ScrSetVehicleZAngle(RPCParameters* parameters);
// 0x00019990
void ScrSetVehicleParamsForPlayer(RPCParameters* parameters);
// 0x00019a60
void ScrLinkVehicleToInterior(RPCParameters* parameters);
// 0x0001a8a0
void ScrSetVehicleHealth(RPCParameters* parameters);
// 0x0001a980
void ScrAttachTrailerToVehicle(RPCParameters* parameters);
// 0x0001aac0
void ScrDetachTrailerFromVehicle(RPCParameters* parameters);
// 0x00018450
void ScrSetVehicleVelocity(RPCParameters* parameters);
// 0x0001bd60
void ScrSetNumberPlate(RPCParameters* parameters);
// 0x0001be80
void ScrTogglePlayerSpectating(RPCParameters* parameters);
// 0x0001bf30
void ScrPlayerSpectatePlayer(RPCParameters* parameters);
// 0x0001c010
void ScrPlayerSpectateVehicle(RPCParameters* parameters);
// 0x00019130
void ScrPutPlayerInVehicle(RPCParameters* parameters);
// 0x00017b00
void ScrRemovePlayerFromVehicle(RPCParameters* parameters);
// 0x00019420
void ScrDisplayGametext(RPCParameters* parameters);
// 0x00017960
void ScrSetPlayerShopName(RPCParameters* parameters);
// 0x00019330
void ScrSetPlayerColor(RPCParameters* parameters);
// 0x0001d830
void ScrDeathMessage(RPCParameters* parameters);
// 0x0001c390
void ScrInitMenu(RPCParameters* parameters);
// 0x0001c650
void ScrShowMenu(RPCParameters* parameters);
// 0x0001c700
void ScrHideMenu(RPCParameters* parameters);
// 0x0001c850
void ScrShowTextDraw(RPCParameters* parameters);
// 0x0001c980
void ScrHideTextDrawForPlayer(RPCParameters* parameters);
// 0x0001ca30
void ScrTextDrawSetString(RPCParameters* parameters);
// 0x00019e60
void ScrPlaySound(RPCParameters* parameters);
// 0x0001ce80
void ScrPlayAudioStream(RPCParameters* parameters);
// 0x00017c00
void ScrStopAudioStream(RPCParameters* parameters);
// 0x000195d0
void ScrSetPlayerCameraPosition(RPCParameters* parameters);
// 0x000196a0
void ScrSetPlayerCameraLookAt(RPCParameters* parameters);
// 0x00017b90
void ScrSetCameraBehindPlayer(RPCParameters* parameters);
// 0x00018e50
void ScrSetPlayerPosition(RPCParameters* parameters);
// 0x00018f70
void ScrSetPlayerPositionFindZ(RPCParameters* parameters);
// 0x00018350
void ScrSetPlayerVelocity(RPCParameters* parameters);
// 0x00019f40
void ScrSetPlayerWorldBounds(RPCParameters* parameters);
// 0x0001a0d0
void ScrSetPlayerFacingAngle(RPCParameters* parameters);
// 0x00017860
void ScrEnableStuntBonusForPlayer(RPCParameters* parameters);
// 0x00017be0
void ScrForceClassSelection(RPCParameters* parameters);
// 0x00017bb0
void ScrResetPlayerWeapons(RPCParameters* parameters);
// 0x0001a170
void ScrGivePlayerWeapon(RPCParameters* parameters);
// 0x0001cb40
void ScrGangZoneCreate(RPCParameters* parameters);
// 0x0001cc60
void ScrGangZoneDestroy(RPCParameters* parameters);
// 0x0001cd10
void ScrGangZoneFlash(RPCParameters* parameters);
// 0x0001cdd0
void ScrGangZoneStopFlash(RPCParameters* parameters);
// 0x000178f0
void ScrDisableVehicleCollisions(RPCParameters* parameters);
// 0x0001a800
void ScrSetGravity(RPCParameters* parameters);
// 0x0001c7b0
void ScrSetPlayerWantedLevel(RPCParameters* parameters);
// 0x00019080
void ScrSetPlayerHealth(RPCParameters* parameters);
// 0x0001a690
void ScrSetPlayerArmor(RPCParameters* parameters);
// 0x00019530
void ScrSetPlayerInterior(RPCParameters* parameters);
// 0x0001a030
void ScrGivePlayerMoney(RPCParameters* parameters);
// 0x00017ba0
void ScrResetPlayerMoney(RPCParameters* parameters);
// 0x000181a0
void ScrSetPlayerSpecialAction(RPCParameters* parameters);
// 0x00019dc0
void ScrTogglePlayerControllable(RPCParameters* parameters);
// 0x001184c0
extern const int g_rpcScrSetPlayerArmor;
#if defined(MATCHING)
#define g_rpcScrSetPlayerArmor (*(const int*)"B")
#endif
// 0x0001dbf0
void RegisterScriptRPCs(RakClientInterface* client);
// 0x00017c20
void UnRegisterScriptRPCs(RakClientInterface* client);
// 0x00118448
extern const int g_rpcScrDisableVehicleCollisions;
#if defined(MATCHING)
#define g_rpcScrDisableVehicleCollisions (*(const int*)"\xa7")
#endif
// 0x00118444
extern const int g_rpcScrForceClassSelection;
#if defined(MATCHING)
#define g_rpcScrForceClassSelection (*(const int*)"J")
#endif
// 0x00118440
extern const int g_rpcScrAttachObjectToPlayer;
#if defined(MATCHING)
#define g_rpcScrAttachObjectToPlayer (*(const int*)"K")
#endif
// 0x0011843c
extern const int g_rpcScrInitMenu;
#if defined(MATCHING)
#define g_rpcScrInitMenu (*(const int*)"L")
#endif
// 0x00118438
extern const int g_rpcScrShowMenu;
#if defined(MATCHING)
#define g_rpcScrShowMenu (*(const int*)"M")
#endif
// 0x00118434
extern const int g_rpcScrHideMenu;
#if defined(MATCHING)
#define g_rpcScrHideMenu (*(const int*)"N")
#endif
// 0x00118430
extern const int g_rpcScrSetPlayerWantedLevel;
#if defined(MATCHING)
#define g_rpcScrSetPlayerWantedLevel (*(const int*)"\x85")
#endif
// 0x0011842c
extern const int g_rpcScrShowTextDraw;
#if defined(MATCHING)
#define g_rpcScrShowTextDraw (*(const int*)"\x86")
#endif
// 0x00118428
extern const int g_rpcScrHideTextDrawForPlayer;
#if defined(MATCHING)
#define g_rpcScrHideTextDrawForPlayer (*(const int*)"\x87")
#endif
// 0x00118424
extern const int g_rpcScrTextDrawSetString;
#if defined(MATCHING)
#define g_rpcScrTextDrawSetString (*(const int*)"i")
#endif
// 0x00118420
extern const int g_rpcScrGangZoneCreate;
#if defined(MATCHING)
#define g_rpcScrGangZoneCreate (*(const int*)"l")
#endif
// 0x0011841c
extern const int g_rpcScrGangZoneDestroy;
#if defined(MATCHING)
#define g_rpcScrGangZoneDestroy (*(const int*)"x")
#endif
// 0x00118418
extern const int g_rpcScrGangZoneFlash;
#if defined(MATCHING)
#define g_rpcScrGangZoneFlash (*(const int*)"y")
#endif
// 0x00118414
extern const int g_rpcScrGangZoneStopFlash;
#if defined(MATCHING)
#define g_rpcScrGangZoneStopFlash (*(const int*)"U")
#endif
// 0x00118410
extern const int g_rpcScrApplyAnimation;
#if defined(MATCHING)
#define g_rpcScrApplyAnimation (*(const int*)"V")
#endif
// 0x0011840c
extern const int g_rpcScrClearAnimations;
#if defined(MATCHING)
#define g_rpcScrClearAnimations (*(const int*)"W")
#endif
// 0x00118408
extern const int g_rpcScrSetPlayerSpecialAction;
#if defined(MATCHING)
#define g_rpcScrSetPlayerSpecialAction (*(const int*)"X")
#endif
// 0x00118404
extern const int g_rpcScrEnableStuntBonusForPlayer;
#if defined(MATCHING)
#define g_rpcScrEnableStuntBonusForPlayer (*(const int*)"h")
#endif
// 0x00118400
extern const int g_rpcScrSetPlayerFightingStyle;
#if defined(MATCHING)
#define g_rpcScrSetPlayerFightingStyle (*(const int*)"Y")
#endif
// 0x001183fc
extern const int g_rpcScrSetPlayerVelocity;
#if defined(MATCHING)
#define g_rpcScrSetPlayerVelocity (*(const int*)"Z")
#endif
// 0x001183f8
extern const int g_rpcScrSetVehicleVelocity;
#if defined(MATCHING)
#define g_rpcScrSetVehicleVelocity (*(const int*)"\x5b")
#endif
// 0x001183f4
extern const int g_rpcScrSetPlayerWidescreen;
#if defined(MATCHING)
#define g_rpcScrSetPlayerWidescreen (*(const int*)"o")
#endif
// 0x001183f0
extern const int g_rpcScrSetVehicleTires;
#if defined(MATCHING)
#define g_rpcScrSetVehicleTires (*(const int*)"b")
#endif
// 0x001183ec
extern const int g_rpcUnknown001183EC;
#if defined(MATCHING)
#define g_rpcUnknown001183EC (*(const int*)"\x5c")
#endif
// 0x001183e8
extern const int g_rpcUnknown001183E8;
#if defined(MATCHING)
#define g_rpcUnknown001183E8 (*(const int*)"\x96")
#endif
// 0x001183e4
extern const int g_rpcScrPlayCrimeReport;
#if defined(MATCHING)
#define g_rpcScrPlayCrimeReport (*(const int*)"p")
#endif
// 0x001183e0
extern const int g_rpcScrSetPlayerMapIcon;
#if defined(MATCHING)
#define g_rpcScrSetPlayerMapIcon (*(const int*)"8")
#endif
// 0x001183dc
extern const int g_rpcScrRemovePlayerMapIcon;
#if defined(MATCHING)
#define g_rpcScrRemovePlayerMapIcon (*(const int*)"\x90")
#endif
// 0x001183d8
extern const int g_rpcScrSetPlayerAmmo;
#if defined(MATCHING)
#define g_rpcScrSetPlayerAmmo (*(const int*)"\x91")
#endif
// 0x001183d4
extern const int g_rpcScrSetGravity;
#if defined(MATCHING)
#define g_rpcScrSetGravity (*(const int*)"\x92")
#endif
// 0x001183d0
extern const int g_rpcScrSetVehicleHealth;
#if defined(MATCHING)
#define g_rpcScrSetVehicleHealth (*(const int*)"\x93")
#endif
// 0x001183cc
extern const int g_rpcScrAttachTrailerToVehicle;
#if defined(MATCHING)
#define g_rpcScrAttachTrailerToVehicle (*(const int*)"\x94")
#endif
// 0x001183c8
extern const int g_rpcScrDetachTrailerFromVehicle;
#if defined(MATCHING)
#define g_rpcScrDetachTrailerFromVehicle (*(const int*)"\x95")
#endif
// 0x001183c4
extern const int g_rpcScrCreateObject;
#if defined(MATCHING)
#define g_rpcScrCreateObject (*(const int*)"\x2c")
#endif
// 0x001183c0
extern const int g_rpcScrSetObjectPosition;
#if defined(MATCHING)
#define g_rpcScrSetObjectPosition (*(const int*)"\x2d")
#endif
// 0x001183bc
extern const int g_rpcScrSetObjectRotation;
#if defined(MATCHING)
#define g_rpcScrSetObjectRotation (*(const int*)"\x2e")
#endif
// 0x00117694
extern const int g_rpcScrDestroyObject;
#if defined(MATCHING)
#define g_rpcScrDestroyObject (*(const int*)"\x2f")
#endif
// 0x001183b8
extern const int g_rpcScrCreateExplosion;
#if defined(MATCHING)
#define g_rpcScrCreateExplosion (*(const int*)"O")
#endif
// 0x001183b4
extern const int g_rpcScrShowPlayerNametagForPlayer;
#if defined(MATCHING)
#define g_rpcScrShowPlayerNametagForPlayer (*(const int*)"P")
#endif
// 0x001183b0
extern const int g_rpcScrMoveObject;
#if defined(MATCHING)
#define g_rpcScrMoveObject (*(const int*)"c")
#endif
// 0x001183ac
extern const int g_rpcScrStopObject;
#if defined(MATCHING)
#define g_rpcScrStopObject (*(const int*)"z")
#endif
// 0x001183a8
extern const int g_rpcScrSetNumberPlate;
#if defined(MATCHING)
#define g_rpcScrSetNumberPlate (*(const int*)"\x7b")
#endif
// 0x001183a4
extern const int g_rpcScrTogglePlayerSpectating;
#if defined(MATCHING)
#define g_rpcScrTogglePlayerSpectating (*(const int*)"\x7c")
#endif
// 0x001183a0
extern const int g_rpcUnknown001183A0;
#if defined(MATCHING)
#define g_rpcUnknown001183A0 (*(const int*)"\x7d")
#endif
// 0x0011839c
extern const int g_rpcScrPlayerSpectatePlayer;
#if defined(MATCHING)
#define g_rpcScrPlayerSpectatePlayer (*(const int*)"\x7e")
#endif
// 0x00118398
extern const int g_rpcScrPlayerSpectateVehicle;
#if defined(MATCHING)
#define g_rpcScrPlayerSpectateVehicle (*(const int*)"\x7f")
#endif
// 0x00118394
extern const int g_rpcScrMoveVehicleComponent;
#if defined(MATCHING)
#define g_rpcScrMoveVehicleComponent (*(const int*)"9")
#endif
// 0x00118390
extern const int g_rpcScrSetPlayerShopName;
#if defined(MATCHING)
#define g_rpcScrSetPlayerShopName (*(const int*)"\x21")
#endif
// 0x0011838c
extern const int g_rpcScrSetPlayerDrunkLevel;
#if defined(MATCHING)
#define g_rpcScrSetPlayerDrunkLevel (*(const int*)"\x23")
#endif
// 0x00118388
extern const int g_rpcScrSetPlayerArmedWeapon;
#if defined(MATCHING)
#define g_rpcScrSetPlayerArmedWeapon (*(const int*)"C")
#endif
// 0x00118384
extern const int g_rpcScrSetPlayerAttachedObject;
#if defined(MATCHING)
#define g_rpcScrSetPlayerAttachedObject (*(const int*)"q")
#endif
// 0x00118380
extern const int g_rpcScrPlayAudioStream;
#if defined(MATCHING)
#define g_rpcScrPlayAudioStream (*(const int*)"\x29")
#endif
// 0x0011837c
extern const int g_rpcScrStopAudioStream;
#if defined(MATCHING)
#define g_rpcScrStopAudioStream (*(const int*)"\x2a")
#endif
// 0x00118378
extern const int g_rpcScrRemoveBuildingForPlayer;
#if defined(MATCHING)
#define g_rpcScrRemoveBuildingForPlayer (*(const int*)"\x2b")
#endif
// 0x00118374
extern const int g_rpcScrSetSpawnInfo;
#if defined(MATCHING)
#define g_rpcScrSetSpawnInfo (*(const int*)"D")
#endif
// 0x00118370
extern const int g_rpcScrSetPlayerTeam;
#if defined(MATCHING)
#define g_rpcScrSetPlayerTeam (*(const int*)"E")
#endif
// 0x0011836c
extern const int g_rpcScrSetPlayerName;
#if defined(MATCHING)
#define g_rpcScrSetPlayerName (*(const int*)"\x0b")
#endif
// 0x00118368
extern const int g_rpcScrSetPlayerSkin;
#if defined(MATCHING)
#define g_rpcScrSetPlayerSkin (*(const int*)"\x99")
#endif
// 0x00118364
extern const int g_rpcScrSetPlayerPosition;
#if defined(MATCHING)
#define g_rpcScrSetPlayerPosition (*(const int*)"\x0c")
#endif
// 0x00118360
extern const int g_rpcScrSetPlayerPositionFindZ;
#if defined(MATCHING)
#define g_rpcScrSetPlayerPositionFindZ (*(const int*)"\x0d")
#endif
// 0x0011835c
extern const int g_rpcScrSetPlayerHealth;
#if defined(MATCHING)
#define g_rpcScrSetPlayerHealth (*(const int*)"\x0e")
#endif
// 0x00118358
extern const int g_rpcScrPutPlayerInVehicle;
#if defined(MATCHING)
#define g_rpcScrPutPlayerInVehicle (*(const int*)"F")
#endif
// 0x00118354
extern const int g_rpcScrRemovePlayerFromVehicle;
#if defined(MATCHING)
#define g_rpcScrRemovePlayerFromVehicle (*(const int*)"G")
#endif
// 0x00118350
extern const int g_rpcScrSetPlayerColor;
#if defined(MATCHING)
#define g_rpcScrSetPlayerColor (*(const int*)"H")
#endif
// 0x0011834c
extern const int g_rpcScrDisplayGametext;
#if defined(MATCHING)
#define g_rpcScrDisplayGametext (*(const int*)"I")
#endif
// 0x00118348
extern const int g_rpcScrSetPlayerInterior;
#if defined(MATCHING)
#define g_rpcScrSetPlayerInterior (*(const int*)"\x9c")
#endif
// 0x00118344
extern const int g_rpcScrSetPlayerCameraPosition;
#if defined(MATCHING)
#define g_rpcScrSetPlayerCameraPosition (*(const int*)"\x9d")
#endif
// 0x00118340
extern const int g_rpcScrSetPlayerCameraLookAt;
#if defined(MATCHING)
#define g_rpcScrSetPlayerCameraLookAt (*(const int*)"\x9e")
#endif
// 0x0011833c
extern const int g_rpcScrSetVehiclePosition;
#if defined(MATCHING)
#define g_rpcScrSetVehiclePosition (*(const int*)"\x9f")
#endif
// 0x00118338
extern const int g_rpcScrSetVehicleZAngle;
#if defined(MATCHING)
#define g_rpcScrSetVehicleZAngle (*(const int*)"\xa0")
#endif
// 0x00118334
extern const int g_rpcScrSetVehicleParamsForPlayer;
#if defined(MATCHING)
#define g_rpcScrSetVehicleParamsForPlayer (*(const int*)"\xa1")
#endif
// 0x00118330
extern const int g_rpcScrSetCameraBehindPlayer;
#if defined(MATCHING)
#define g_rpcScrSetCameraBehindPlayer (*(const int*)"\xa2")
#endif
// 0x0011832c
extern const int g_rpcScrTogglePlayerControllable;
#if defined(MATCHING)
#define g_rpcScrTogglePlayerControllable (*(const int*)"\x0f")
#endif
// 0x00118328
extern const int g_rpcScrPlaySound;
#if defined(MATCHING)
#define g_rpcScrPlaySound (*(const int*)"\x10")
#endif
// 0x00118324
extern const int g_rpcScrSetPlayerWorldBounds;
#if defined(MATCHING)
#define g_rpcScrSetPlayerWorldBounds (*(const int*)"\x11")
#endif
// 0x00118320
extern const int g_rpcScrGivePlayerMoney;
#if defined(MATCHING)
#define g_rpcScrGivePlayerMoney (*(const int*)"\x12")
#endif
// 0x0011831c
extern const int g_rpcScrSetPlayerFacingAngle;
#if defined(MATCHING)
#define g_rpcScrSetPlayerFacingAngle (*(const int*)"\x13")
#endif
// 0x00118318
extern const int g_rpcScrResetPlayerMoney;
#if defined(MATCHING)
#define g_rpcScrResetPlayerMoney (*(const int*)"\x14")
#endif
// 0x00118314
extern const int g_rpcScrResetPlayerWeapons;
#if defined(MATCHING)
#define g_rpcScrResetPlayerWeapons (*(const int*)"\x15")
#endif
// 0x00118310
extern const int g_rpcScrGivePlayerWeapon;
#if defined(MATCHING)
#define g_rpcScrGivePlayerWeapon (*(const int*)"\x16")
#endif
// 0x0011830c
extern const int g_rpcUnknown0011830C;
#if defined(MATCHING)
#define g_rpcUnknown0011830C (*(const int*)"\x40")
#endif
// 0x00118308
extern const int g_rpcScrLinkVehicleToInterior;
#if defined(MATCHING)
#define g_rpcScrLinkVehicleToInterior (*(const int*)"A")
#endif
// 0x00118304
extern const int g_rpcScrDeathMessage;
#if defined(MATCHING)
#define g_rpcScrDeathMessage (*(const int*)"7")
#endif
// 0x00118300
extern const int g_rpcScrAttachCameraToObject;
#if defined(MATCHING)
#define g_rpcScrAttachCameraToObject (*(const int*)"Q")
#endif
// 0x001182fc
extern const int g_rpcScrInterpolateCamera;
#if defined(MATCHING)
#define g_rpcScrInterpolateCamera (*(const int*)"R")
#endif
// 0x001182f4
extern const int g_rpcScrSetObjectMaterial;
#if defined(MATCHING)
#define g_rpcScrSetObjectMaterial (*(const int*)"T")
#endif
// 0x001182f0
extern const int g_rpcScrStopObjectCameraCollision;
#if defined(MATCHING)
#define g_rpcScrStopObjectCameraCollision (*(const int*)"\xa9")
#endif
// 0x001182ec
extern const int g_rpcScrSetActorAnimation;
#if defined(MATCHING)
#define g_rpcScrSetActorAnimation (*(const int*)"\xad")
#endif
// 0x001182e8
extern const int g_rpcScrClearActorAnimations;
#if defined(MATCHING)
#define g_rpcScrClearActorAnimations (*(const int*)"\xae")
#endif
// 0x001182e4
extern const int g_rpcScrSetActorRotation;
#if defined(MATCHING)
#define g_rpcScrSetActorRotation (*(const int*)"\xaf")
#endif
// 0x001182e0
extern const int g_rpcScrSetActorPosition;
#if defined(MATCHING)
#define g_rpcScrSetActorPosition (*(const int*)"\xb0")
#endif
// 0x001182dc
extern const int g_rpcScrSetActorHealth;
#if defined(MATCHING)
#define g_rpcScrSetActorHealth (*(const int*)"\xb2")
#endif
// 0x001182d8
extern const int g_rpcUnknown001182D8;
#if defined(MATCHING)
#define g_rpcUnknown001182D8 (*(const int*)"0")
#endif

#endif // SCRIPTRPC_H
