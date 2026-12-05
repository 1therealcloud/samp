#ifndef SAMP_GAME_DEBUG_H
#define SAMP_GAME_DEBUG_H

extern const char g_taskNoneName[5];

DWORD GameGetTaskType(void* task);
// Validates the raw GTA vtable range before calling virtual slot +8.

void* GameGetTaskChild(void* task);
struct CVector;
struct KeyPad;
class CCamera;
class CVehicle;

void GameSetDebugState(DWORD first, DWORD second, DWORD stage);

extern DWORD g_debugSelectedVehicleModel;

extern KeyPad* g_debugVehicleKeys;

extern CCamera* g_debugVehicleCamera;

extern DWORD g_debugVehicleSelectionActive;

extern CVehicle* g_debugSelectedVehicle;

extern DWORD g_debugSelectionFlagA;

extern DWORD g_debugSelectionFlagB;

extern const char g_debugVehicleSelectText[15];

void GameRebuildDebugVehicle();
// Historical public name; the body is the native vehicle selector.

void GameDrawDebugEntities();

DWORD __stdcall GameCountUnusedModelSlots();

extern BYTE g_nativeDebugFlag18DC20;

#endif
