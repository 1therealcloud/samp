#ifndef NETRPC_H
#define NETRPC_H

class RakClientInterface;
struct RPCParameters;
// 0x00012310
void RegisterRPCs(RakClientInterface* client);
// 0x00011d80
void ScrCustomModelRecord(RPCParameters* parameters);
// 0x0000ea40
void ScrCustomModelsReset(RPCParameters* parameters);
// 0x0000ead0
void ScrCustomModelsComplete(RPCParameters* parameters);
// 0x00010530
void InitGame(RPCParameters* parameters);
// 0x0013c0b4
extern unsigned long iNetModeSendMultiplier;
// 0x0000e4e0
void GameModeRestart(RPCParameters* parameters);
// 0x000109d0
void WorldPlayerAdd(RPCParameters* parameters);
// 0x0000e500
void WorldVehicleAdd(RPCParameters* parameters);
// 0x00010dc0
void WorldVehicleRemove(RPCParameters* parameters);
// 0x0000f150
void ScmEvent(RPCParameters* parameters);
// 0x0000e910
unsigned char ClientCheckChecksum(const void* data, unsigned short length);
// 0x00011860
void SendClientCheckResponse(unsigned char type, unsigned long argument, unsigned char result);
// 0x00011930
void ClientCheck(RPCParameters* parameters);
// 0x0000fea0
void RequestClass(RPCParameters* parameters);
// 0x0000ff70
void RequestSpawn(RPCParameters* parameters);
// 0x00010410
void ConnectionRejected(RPCParameters* parameters);
// 0x000114a0
void EnterVehicle(RPCParameters* parameters);
// 0x000115c0
void ExitVehicle(RPCParameters* parameters);
// 0x000121c0
void Chat(RPCParameters* parameters);
// 0x00010c20
void WorldPlayerDeath(RPCParameters* parameters);
// 0x00010ce0
void WorldPlayerRemove(RPCParameters* parameters);
// 0x000102b0
void UpdateScoresPingsIPs(RPCParameters* parameters);
// 0x0000e740
void EnterEditObject(RPCParameters* parameters);
// 0x0000e800
void ScrCancelEdit(RPCParameters* parameters);
// 0x0000e8b0
void ScrUpdateCameraTarget(RPCParameters* parameters);
// 0x000116b0
void EditAttachedObject(RPCParameters* parameters);
// 0x00011770
void EditObject(RPCParameters* parameters);
// 0x0000e940
void ScrCreateActor(RPCParameters* parameters);
// 0x00011cd0
void ScrDestroyActor(RPCParameters* parameters);
// 0x00011090
void DamageVehicle(RPCParameters* parameters);
// 0x000111c0
void ScrSetVehicleParamsEx(RPCParameters* parameters);
// 0x0000f4b0
void ScrSetPlayerSkillLevel(RPCParameters* parameters);
// 0x0000f5e0
void ScrCreate3DTextLabel(RPCParameters* parameters);
// 0x0000f790
void ScrDestroy3DTextLabel(RPCParameters* parameters);
// 0x0000f850
void ScrChatBubble(RPCParameters* parameters);
// 0x0000f9c0
void ScrShowDialog(RPCParameters* parameters);
// 0x0000ee60
void ClientMessage(RPCParameters* parameters);
// 0x0000fbb0
void ServerJoin(RPCParameters* parameters);
// 0x0000fd40
void ServerQuit(RPCParameters* parameters);
// 0x0000e450
void SvrStats(RPCParameters* parameters);
// 0x00010040
void SetCheckpoint(RPCParameters* parameters);
// 0x00010150
void SetRaceCheckpoint(RPCParameters* parameters);
// 0x0000ef50
void Pickup(RPCParameters* parameters);
// 0x0000f010
void DestroyPickup(RPCParameters* parameters);
// 0x0000f0b0
void DestroyWeaponPickup(RPCParameters* parameters);
// 0x0000edc0
void WorldTime(RPCParameters* parameters);
// 0x0000f240
void Weather(RPCParameters* parameters);
// 0x0000f2f0
void SetTimeEx(RPCParameters* parameters);
// 0x0000f3d0
void ToggleClock(RPCParameters* parameters);
// 0x0000fe00
void ScrSetIngameTimer(RPCParameters* parameters);
// 0x0000e430
void DisableCheckpoint(RPCParameters* parameters);
// 0x0000e440
void DisableRaceCheckpoint(RPCParameters* parameters);
// 0x0000eb60
void UnRegisterRPCs(RakClientInterface* client);
// 0x00011f80
void ScrCustomModelDownload(RPCParameters* parameters);

#endif // NETRPC_H
