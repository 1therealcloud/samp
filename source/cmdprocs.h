#ifndef CMDPROCS_H
#define CMDPROCS_H

#include "game/scripting.h"
// 0x00067f50
void cmdDefaultCmdProc(char* params);
// 0x00067f70
void cmdTestDeathWindow(char* params);
// 0x00068050
void cmdCameraTargetLabels(char* params);
// 0x00068060
void cmdPageSize(char* params);
// 0x000680e0
void cmdFontSize(char* params);
// 0x00068190
void cmdNameTagStatus(char* params);
// 0x000681a0
void cmdTimestamp(char* params);
// 0x00068200
void cmdAudioMsg(char* params);
// 0x00068270
void cmdLogUrls(char* params);
// 0x000682e0
void cmdHudScaleFix(char* params);
// 0x000682f0
void cmdMem(char* params);
// 0x00068310
void cmdSetFrameLimit(char* params);
// 0x000683a0
void cmdHeadMove(char* params);
// 0x00068420
void cmdQuit(char* params);
// 0x00068430
void cmdCmpStat(char* params);
// 0x00068440
void cmdSavePos(char* params);
// 0x000685c0
void cmdRawSave(char* params);
// 0x00068740
void cmdPlayerSkin(char* params);
// 0x000687b0
void cmdCreateVehicle(char* params);
// 0x000688f0
void cmdSelectVehicle(char* params);
// 0x00068910
void cmdSetWeather(char* params);
// 0x00068960
void cmdSetTime(char* params);
// 0x00068a10
void cmdShowInterior(char* params);
// 0x00068a40
void cmdToggleObjectLight(char* params);
// 0x00068a60
void cmdDebugLabels(char* params);
// 0x00068a70
void cmdRcon(char* params);
// 0x00068b50
void SetupCommands();
// 0x000c5550
void QuitGame();
// 0x00156ac8
extern BYTE g_commandCameraTargetLabels;
// 0x00154698
extern DWORD g_commandObjectLighting;
// 0x0011bde4
extern const SCRIPT_COMMAND g_commandGetInterior;
// 0x0011bdd0
extern const SCRIPT_COMMAND get_car_z_angle;
// 0x0011bdf8
extern const SCRIPT_COMMAND get_actor_z_angle;

#endif // CMDPROCS_H
