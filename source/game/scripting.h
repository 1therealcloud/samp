#ifndef SCRIPTING_H
#define SCRIPTING_H

#include <windows.h>
struct GAME_SCRIPT_THREAD
{
    GAME_SCRIPT_THREAD* pNext;
    GAME_SCRIPT_THREAD* pPrevious;
    char ScriptName[8];
    BYTE* BaseAddressOfThisScript;
    BYTE* PCPointer;
    BYTE* PCStack[8];
    WORD StackDepth;
    BYTE _pad3a[2];
    // the last two are timers
    DWORD dwLocalVar[34];
    BYTE bActive;
    BYTE CmpFlag;
    BYTE IsThisAMissionScript;
    BYTE bIsThisAStreamedScript;
    BYTE bIsThisAMiniGameScript;
    char ScriptBrainType;
    BYTE _padca[2];
    DWORD ActivateTime;
    WORD AndOrState;
    BYTE NotForLatestExpression;
    BYTE DeatharrestCheckEnabled;
    BYTE DoneDeatharrest;
    BYTE _padd5[3];
    int EndOfScriptedCutscenePC;
    BYTE ThisMustBeTheOnlyMissionRunning;
    BYTE _paddd[3];
};
// 0x002a93f0
extern GAME_SCRIPT_THREAD* gst;
#pragma pack(push, 1)
struct SCRIPT_COMMAND
{
    WORD OpCode;
    char Params[16];
};
#pragma pack(pop)
// 0x000b2150
void InitScripting();
// 0x000b1ed0
DWORD ExecuteScriptBuf();
// 0x000b1f10
DWORD __cdecl ScriptCommand(const SCRIPT_COMMAND* command, ...);
// 0x002a92f0
extern BYTE ScriptBuf[256];
// 0x002a92a8
extern DWORD* pdwParamVars[18];
// 0x002a93f4
extern DWORD dwScmOpcodeDebug;
// 0x002a93f8
extern BOOL bScmLocalDebug;
// 0x00155390
extern FARPROC ProcessOneCommand;
// 0x00163a70
extern int iExceptMessageDisplayed;
// 0x00060470
int __stdcall GameExceptionFilter(DWORD code, EXCEPTION_POINTERS* pointers, const char* warning);
#endif

#ifndef SAMP_PED_COMMANDS_H
#define SAMP_PED_COMMANDS_H
// 0x0011f0d0
extern const SCRIPT_COMMAND set_actor_weapon_droppable;
// 0x0011ef90
extern const SCRIPT_COMMAND g_pedCriticalHitsCommand;
// 0x0011e604
extern const SCRIPT_COMMAND put_train_at;
// 0x0011f15c
extern const SCRIPT_COMMAND disassociate_object;
// 0x0011f148
extern const SCRIPT_COMMAND destroy_object_with_fade;
// 0x0011f238
extern const SCRIPT_COMMAND g_pedDropStuff;
// 0x0011efcc
extern const SCRIPT_COMMAND g_pedWarpFromVehicle;
// 0x0011ef54
extern const SCRIPT_COMMAND get_actor_armed_weapon;
// 0x0011ef40
extern const SCRIPT_COMMAND set_actor_armed_weapon;
// 0x0011f1c0
extern const SCRIPT_COMMAND set_fighting_style;
// 0x0011f198
extern const SCRIPT_COMMAND toggle_actor_cellphone;
// 0x0011eef0
extern const SCRIPT_COMMAND g_pedDeleteArrowCommand;
// 0x0011ef18
extern const SCRIPT_COMMAND restart_if_wasted_at;
// 0x0011f1ac
extern const SCRIPT_COMMAND actor_task_handsup;
// 0x0011ef7c
extern const SCRIPT_COMMAND g_pedImmunitiesCommand;
// 0x0011f01c
extern const SCRIPT_COMMAND g_pedRotationCommand;
// 0x0011f1d4
extern const SCRIPT_COMMAND g_pedParachuteCleanupCommand;
// 0x0011ee8c
extern const SCRIPT_COMMAND create_arrow_above_actor;
// 0x0011ef04
extern const SCRIPT_COMMAND g_pedArrowColorCommand;
// 0x0011f184
extern const SCRIPT_COMMAND show_on_radar2;
// 0x0011ae68
// 0x0011f1e8
extern const SCRIPT_COMMAND destroy_particle;
// 0x0011f008
extern const SCRIPT_COMMAND make_actor_leave_car;
// 0x0011f0a8
extern const SCRIPT_COMMAND g_pedApplyAnimationCommand;
// 0x0011f0bc
extern const SCRIPT_COMMAND is_actor_performing_anim;
// 0x0011e324
// 0x00154db0
extern char DanceStyleLibs[4][16];
// 0x00154df0
extern char DanceIdleLoops[4][16];
// 0x00154e30
extern char g_pedDanceMoveTables[3][16][16];
// 0x00117a39
// 0x0011eec8
extern const SCRIPT_COMMAND select_interior;
// 0x0011f0f8
extern const SCRIPT_COMMAND link_actor_to_interior;
// 0x0011f058
extern const SCRIPT_COMMAND g_pedRefreshInteriorCommand;
// 0x0011ef2c
extern const SCRIPT_COMMAND freeze_player;
// 0x0011f044
extern const SCRIPT_COMMAND lock_actor;
// 0x0011f080
extern const SCRIPT_COMMAND g_pedKillCommand;
// 0x0011f06c
extern const SCRIPT_COMMAND put_actor_in_car2;
// 0x0011eff4
extern const SCRIPT_COMMAND send_actor_to_car_passenger;
// 0x0011efe0
extern const SCRIPT_COMMAND send_actor_to_car_driverseat;
// 0x0011f1fc
extern const SCRIPT_COMMAND attach_particle_to_actor2;
// 0x0011f210
extern const SCRIPT_COMMAND make_particle_visible;
// 0x0011eacc
// 0x0011f378
// 0x0011f354
// 0x0011ef68
extern const SCRIPT_COMMAND put_actor_in_car;
// 0x0011eedc
extern const SCRIPT_COMMAND g_pedTrainCameraCommand;
// 0x0011ead8
// 0x0011f348
// 0x0011eae0
// 0x0011f338
// 0x0011f328
// 0x0011f224
extern const SCRIPT_COMMAND g_pedDrunkShakeCommand;
#endif

#ifndef SAMP_WRAPPER_COMMANDS_H
#define SAMP_WRAPPER_COMMANDS_H
// 0x0011edfc
extern const SCRIPT_COMMAND set_object_rotation;
// 0x0011e410
extern const SCRIPT_COMMAND fade;
// 0x0011e424
extern const SCRIPT_COMMAND set_camera_behind_player;
// 0x0011e438
extern const SCRIPT_COMMAND point_camera;
// 0x0011e44c
extern const SCRIPT_COMMAND restore_camera_jumpcut;
// 0x0011e460
extern const SCRIPT_COMMAND set_camera_position;
// 0x0011e474
extern const SCRIPT_COMMAND g_cameraStop;
// 0x0011e488
extern const SCRIPT_COMMAND g_cameraMove;
// 0x0011e49c
extern const SCRIPT_COMMAND g_cameraTrack;
// 0x0011e4b0
extern const SCRIPT_COMMAND g_cameraPersistTrack;
// 0x0011e4c4
extern const SCRIPT_COMMAND g_cameraPersistPosition;
// 0x0011eaf0
extern const SCRIPT_COMMAND g_audioPlay;
// 0x0011eb04
extern const SCRIPT_COMMAND g_audioLoad;
// 0x0011eb40
extern const SCRIPT_COMMAND g_audioUnload;
// 0x0011eb54
extern const SCRIPT_COMMAND g_audioSetPosition;
// 0x0011eb18
extern const SCRIPT_COMMAND g_audioIsLoaded;
// 0x0011eb2c
extern const SCRIPT_COMMAND g_audioStart;
// 0x0011e68c
extern const SCRIPT_COMMAND set_current_time;
// 0x0011f7a4
extern const SCRIPT_COMMAND link_vehicle_to_interior;
// 0x0011f678
extern const SCRIPT_COMMAND has_car_sunk;
// 0x0011f7b8
extern const SCRIPT_COMMAND put_trailer_on_cab;
// 0x0011f7cc
extern const SCRIPT_COMMAND detach_trailer_from_cab;
// 0x0011f77c
extern const SCRIPT_COMMAND remove_component;
// 0x0011f72c
extern const SCRIPT_COMMAND change_car_skin;
// 0x0011f614
extern const SCRIPT_COMMAND set_car_z_angle;
// 0x0011f6a0
extern const SCRIPT_COMMAND set_car_immunities;
// 0x0011f790
extern const SCRIPT_COMMAND toggle_car_tires_vulnerable;
// 0x0011f6b4
extern const SCRIPT_COMMAND g_vehicleWarpPedCommand;
// 0x0011f740
extern const SCRIPT_COMMAND add_car_component;
// 0x0011f754
extern const SCRIPT_COMMAND is_component_available;
// 0x0011f768
extern const SCRIPT_COMMAND request_car_component;
// 0x0011f628
extern const SCRIPT_COMMAND tie_marker_to_car;
// 0x0011f63c
extern const SCRIPT_COMMAND g_vehicleDestroyMarkerCommand;
// 0x0011f650
extern const SCRIPT_COMMAND g_vehicleMarkerColorCommand;
// 0x0011f664
extern const SCRIPT_COMMAND g_vehicleMarkerModeCommand;
// 0x0011f600
extern const SCRIPT_COMMAND destroy_car;
// 0x0011f6dc
extern const SCRIPT_COMMAND g_vehicleDestroyTrainCommand;
// 0x0011f5ec
extern const SCRIPT_COMMAND create_car;
// 0x0011f6f0
extern const SCRIPT_COMMAND car_gas_tank_explosion;
// 0x0011f718
extern const SCRIPT_COMMAND set_car_hydraulics;
// 0x0011f6c8
extern const SCRIPT_COMMAND create_train;
// 0x0011e790
extern const SCRIPT_COMMAND enable_train_traffic;
// 0x0011e7e0
extern const SCRIPT_COMMAND request_animation;
// 0x0011e7f4
extern const SCRIPT_COMMAND is_animation_loaded;
// 0x0011e6b4
extern const SCRIPT_COMMAND g_gameDeleteMarkerCommand;
// 0x0011e740
extern const SCRIPT_COMMAND add_to_player_money;
// 0x0011e86c
extern const SCRIPT_COMMAND enable_zone_names;
// 0x0011e754
extern const SCRIPT_COMMAND get_ground_z;
// 0x0011e7cc
extern const SCRIPT_COMMAND g_gameRefreshRendererCommand;
// 0x0011e77c
extern const SCRIPT_COMMAND destroy_racing_checkpoint;
// 0x0011e6dc
extern const SCRIPT_COMMAND create_radar_marker_without_sphere;
// 0x0011e718
extern const SCRIPT_COMMAND g_gameCreateMarkerType1Command;
// 0x0011e858
extern const SCRIPT_COMMAND create_radar_marker_icon;
// 0x0011e704
extern const SCRIPT_COMMAND create_icon_marker_sphere;
// 0x0011e6c8
extern const SCRIPT_COMMAND g_gameMarkerColorCommand;
// 0x0011e6f0
extern const SCRIPT_COMMAND g_gameMarkerModeCommand;
// 0x0011e768
extern const SCRIPT_COMMAND create_racing_checkpoint;
// 0x0011e72c
extern const SCRIPT_COMMAND is_actor_near_point_3d;
// 0x0011e81c
extern const SCRIPT_COMMAND text_clear_all;
// 0x0011e830
extern const SCRIPT_COMMAND create_pickup;
// 0x0011e7a4
extern const SCRIPT_COMMAND release_model;
// 0x0011eae4
// 0x00118224
// 0x0011eac4
// 0x0011eabc
// 0x0011eab4
// 0x0011eaac

#endif // SCRIPTING_H
