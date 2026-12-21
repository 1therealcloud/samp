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
extern unsigned long g_rpcInitValue13C0B4;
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
// 0x00117fa8
extern const int g_rpcScrSetIngameTimer;
#if defined(MATCHING)
#define g_rpcScrSetIngameTimer (*(const int*)"\x3c")
#endif
// 0x00117fa4
extern const int g_rpcScrWorldPlayerAdd;
#if defined(MATCHING)
#define g_rpcScrWorldPlayerAdd (*(const int*)"\x20")
#endif
// 0x00117fa0
extern const int g_rpcScrWorldPlayerDeath;
#if defined(MATCHING)
#define g_rpcScrWorldPlayerDeath (*(const int*)"\xa6")
#endif
// 0x00117f9c
extern const int g_rpcScrWorldPlayerRemove;
#if defined(MATCHING)
#define g_rpcScrWorldPlayerRemove (*(const int*)"\xa3")
#endif
// 0x00117f98
extern const int g_rpcScrWorldVehicleAdd;
#if defined(MATCHING)
#define g_rpcScrWorldVehicleAdd (*(const int*)"\xa4")
#endif
// 0x00117f94
extern const int g_rpcScrWorldVehicleRemove;
#if defined(MATCHING)
#define g_rpcScrWorldVehicleRemove (*(const int*)"\xa5")
#endif
// 0x00117f90
extern const int g_rpcScrSetVehicleParamsEx;
#if defined(MATCHING)
#define g_rpcScrSetVehicleParamsEx (*(const int*)"\x18")
#endif
// 0x00117968
extern const int g_rpcDamageVehicle;
#if defined(MATCHING)
#define g_rpcDamageVehicle (*(const int*)"j")
#endif
// 0x00117f8c
extern const int g_rpcScrSetPlayerSkillLevel;
#if defined(MATCHING)
#define g_rpcScrSetPlayerSkillLevel (*(const int*)"\x22")
#endif
// 0x00117f88
extern const int g_rpcScrCreate3DTextLabel;
#if defined(MATCHING)
#define g_rpcScrCreate3DTextLabel (*(const int*)"\x24")
#endif
// 0x00117f84
extern const int g_rpcScrDestroy3DTextLabel;
#if defined(MATCHING)
#define g_rpcScrDestroy3DTextLabel (*(const int*)"\x3a")
#endif
// 0x00117f80
extern const int g_rpcScrChatBubble;
#if defined(MATCHING)
#define g_rpcScrChatBubble (*(const int*)"\x3b")
#endif
// 0x00117f7c
extern const int g_rpcScrShowDialog;
#if defined(MATCHING)
#define g_rpcScrShowDialog (*(const int*)"\x3d")
#endif
// 0x00117f78
extern const int g_rpcScrServerJoin;
#if defined(MATCHING)
#define g_rpcScrServerJoin (*(const int*)"\x89")
#endif
// 0x00117f74
extern const int g_rpcScrServerQuit;
#if defined(MATCHING)
#define g_rpcScrServerQuit (*(const int*)"\x8a")
#endif
// 0x00117f70
extern const int g_rpcScrInitGame;
#if defined(MATCHING)
#define g_rpcScrInitGame (*(const int*)"\x8b")
#endif
// 0x00117f6c
extern const int g_rpcScrSetCheckpoint;
#if defined(MATCHING)
#define g_rpcScrSetCheckpoint (*(const int*)"k")
#endif
// 0x00117f68
extern const int g_rpcScrDisableCheckpoint;
#if defined(MATCHING)
#define g_rpcScrDisableCheckpoint (*(const int*)"\x25")
#endif
// 0x00117f64
extern const int g_rpcScrSetRaceCheckpoint;
#if defined(MATCHING)
#define g_rpcScrSetRaceCheckpoint (*(const int*)"\x26")
#endif
// 0x00117f60
extern const int g_rpcScrDisableRaceCheckpoint;
#if defined(MATCHING)
#define g_rpcScrDisableRaceCheckpoint (*(const int*)"\x27")
#endif
// 0x00117f5c
extern const int g_rpcSrvNetStats;
#if defined(MATCHING)
#define g_rpcSrvNetStats (*(const int*)"f")
#endif
// 0x00117f58
extern const int g_rpcScrGamemodeRestart;
#if defined(MATCHING)
#define g_rpcScrGamemodeRestart (*(const int*)"\x28")
#endif
// 0x00117f54
extern const int g_rpcConnectionRejected;
#if defined(MATCHING)
#define g_rpcConnectionRejected (*(const int*)"\x82")
#endif
// 0x00117f50
extern const int g_rpcScrClientMessage;
#if defined(MATCHING)
#define g_rpcScrClientMessage (*(const int*)"\x5d")
#endif
// 0x00117f4c
extern const int g_rpcScrSetWorldTime;
#if defined(MATCHING)
#define g_rpcScrSetWorldTime (*(const int*)"\x5e")
#endif
// 0x00117f48
extern const int g_rpcScrCreatePickup;
#if defined(MATCHING)
#define g_rpcScrCreatePickup (*(const int*)"\x5f")
#endif
// 0x00117f44
extern const int g_rpcScrDestroyPickup;
#if defined(MATCHING)
#define g_rpcScrDestroyPickup (*(const int*)"\x3f")
#endif
// 0x00117f40
extern const int g_rpcScrDestroyWeaponPickup;
#if defined(MATCHING)
#define g_rpcScrDestroyWeaponPickup (*(const int*)"\x97")
#endif
// 0x00117f3c
extern const int g_rpcScrSetWeather;
#if defined(MATCHING)
#define g_rpcScrSetWeather (*(const int*)"\x98")
#endif
// 0x00117f38
extern const int g_rpcScrSetPlayerTime;
#if defined(MATCHING)
#define g_rpcScrSetPlayerTime (*(const int*)"\x1d")
#endif
// 0x00117f34
extern const int g_rpcScrToggleClock;
#if defined(MATCHING)
#define g_rpcScrToggleClock (*(const int*)"\x1e")
#endif
// 0x00117f24
extern const int g_rpcScrCancelEdit;
#if defined(MATCHING)
#define g_rpcScrCancelEdit (*(const int*)"\x1c")
#endif
// 0x00117f20
extern const int g_rpcScrUpdateCameraTarget;
#if defined(MATCHING)
#define g_rpcScrUpdateCameraTarget (*(const int*)"\xaa")
#endif
// 0x00117f1c
extern const int g_rpcClientCheck;
#if defined(MATCHING)
#define g_rpcClientCheck (*(const int*)"g")
#endif
// 0x00117f18
extern const int g_rpcScrCreateActor;
#if defined(MATCHING)
#define g_rpcScrCreateActor (*(const int*)"\xab")
#endif
// 0x00117f14
extern const int g_rpcScrDestroyActor;
#if defined(MATCHING)
#define g_rpcScrDestroyActor (*(const int*)"\xac")
#endif
#if defined(DL_BUILD)
// 0x00117f10
extern const int g_rpcScrModelInfo;
#if defined(MATCHING)
#define g_rpcScrModelInfo (*(const int*)"\xb3")
#endif
// 0x00117f0c
extern const int g_rpcScrCustomModelsReset;
#if defined(MATCHING)
#define g_rpcScrCustomModelsReset (*(const int*)"\xb4")
#endif
// 0x00117f08
extern const int g_rpcScrModelFile;
#if defined(MATCHING)
#define g_rpcScrModelFile (*(const int*)"\xb7")
#endif
// 0x00117f04
extern const int g_rpcScrFinishedDownloading;
#if defined(MATCHING)
#define g_rpcScrFinishedDownloading (*(const int*)"\xb9")
#endif
#endif // DL_BUILD

#endif // NETRPC_H
