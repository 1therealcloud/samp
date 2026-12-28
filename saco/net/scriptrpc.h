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
void ScrSetPlayerVirtualWorld(RPCParameters* parameters);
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
void ScrSetPlayerDrunkVisuals(RPCParameters* parameters);
// 0x00018800
void ScrSetPlayerDrunkHandling(RPCParameters* parameters);
// The original returns immediately.
// 0x00017bd0
void ScrRpc125(RPCParameters* parameters);
// Native consumes and discards a WORD, with stream construction/destruction.
// 0x0001a230
void ScrRpc64(RPCParameters* parameters);
// 0x001182b0
extern const Scripting::OpcodeInfo g_rpcDrunkVisualsCommand;
// 0x001182c4
extern const Scripting::OpcodeInfo g_rpcDrunkHandlingCommand;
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
// 0x0001dbf0
void RegisterScriptRPCs(RakClientInterface* client);
// 0x00017c20
void UnRegisterScriptRPCs(RakClientInterface* client);

#endif // SCRIPTRPC_H
