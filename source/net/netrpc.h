#ifndef NETRPC_H
#define NETRPC_H

class RakClientInterface;
struct RPCParameters;
// 0x00012310
void RegisterRPCs(RakClientInterface* client);
#if defined(DL_BUILD)
// 0x00011d80
void ScrCustomModelRecord(RPCParameters* parameters);
// 0x0000ea40
void ScrCustomModelsReset(RPCParameters* parameters);
// 0x0000ead0
void ScrCustomModelsComplete(RPCParameters* parameters);
#endif // DL_BUILD
// 0x00010530
void ScrInitGame(RPCParameters* parameters);
// 0x0013c0b4
extern unsigned long g_localSendMultiplier;
// 0x0000e4e0
void ScrGamemodeRestart(RPCParameters* parameters);
// 0x000109d0
void ScrWorldPlayerAdd(RPCParameters* parameters);
// 0x0000e500
void ScrWorldVehicleAdd(RPCParameters* parameters);
// 0x00010dc0
void ScrWorldVehicleRemove(RPCParameters* parameters);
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
void ScrWorldPlayerDeath(RPCParameters* parameters);
// 0x00010ce0
void ScrWorldPlayerRemove(RPCParameters* parameters);
// 0x000102b0
void UpdateScoresPingsIps(RPCParameters* parameters);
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
void ScrClientMessage(RPCParameters* parameters);
// 0x0000fbb0
void ScrServerJoin(RPCParameters* parameters);
// 0x0000fd40
void ScrServerQuit(RPCParameters* parameters);
// 0x0000e450
void SrvNetStats(RPCParameters* parameters);
// 0x00010040
void ScrSetCheckpoint(RPCParameters* parameters);
// 0x00010150
void ScrSetRaceCheckpoint(RPCParameters* parameters);
// 0x0000ef50
void ScrCreatePickup(RPCParameters* parameters);
// 0x0000f010
void ScrDestroyPickup(RPCParameters* parameters);
// 0x0000f0b0
void ScrDestroyWeaponPickup(RPCParameters* parameters);
// 0x0000edc0
void ScrSetWorldTime(RPCParameters* parameters);
// 0x0000f240
void ScrSetWeather(RPCParameters* parameters);
// 0x0000f2f0
void ScrSetPlayerTime(RPCParameters* parameters);
// 0x0000f3d0
void ScrToggleClock(RPCParameters* parameters);
// 0x0000fe00
void ScrSetIngameTimer(RPCParameters* parameters);
// 0x0000e430
void ScrDisableCheckpoint(RPCParameters* parameters);
// 0x0000e440
void ScrDisableRaceCheckpoint(RPCParameters* parameters);
// 0x0000eb60
void UnRegisterRPCs(RakClientInterface* client);
// 0x00011f80
void ScrCustomModelDownload(RPCParameters* parameters);

#endif // NETRPC_H
