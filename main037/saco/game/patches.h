#ifndef PATCHES_H
#define PATCHES_H

#include <windows.h>
// 0x000a6f00
void GameInstallVehicleDamageFilter();
// 0x000a6d50
void GameInstallShotHooks();
// 0x002a9278
extern DWORD dwVehicleControlPatched;
// 0x002a927c
extern DWORD dwManualVehicleControl;
// 0x000aa800
void GameApplyManualVehicleControlPatches();
// 0x001546c0
extern BYTE pbyteTrainDelrailmentPatch[7];
// 0x001546c8
extern DWORD dwBoundsMax;
// 0x001546cc
extern DWORD dwBoundsMin;
// 0x001546f0
extern float fScaledTimeLimit;
// 0x001546f4
extern DWORD dwPickupVisibleDistanceSq;
// 0x0018f498
extern DWORD dwFarClipHookAddr;
// 0x0018f49c
extern DWORD dwFarClipReturnAddr;
// 0x000aaad0
void ApplyInGamePatches();
// 0x00002130
void InstallSCMEventsProcessor();
// 0x000020c0
void SetEventCustomOpcode();
// 0x00001c60
void PlayerDriverCustomOpcode();

#pragma pack(push, 1)
struct PED_MODEL
{
    DWORD func_tbl;
    BYTE data[64];
};
struct GameModelRecord32
{
    DWORD vtable;
    BYTE data[28];
};
#pragma pack(pop)
// 0x001e04b0
extern DWORD dwScanList[40000];
// 0x002075b0
extern PED_MODEL PedModels[319];
// 0x0020ca70
extern GameModelRecord32 ModelRecords[20000];
// 0x002a8e70
extern BYTE byteModelFlags[1024];
// 0x000aa6a0
void GameRelocateScanList();
// 0x000aa5e0
void GameRelocatePedModels();
// 0x000aa630
void GameRelocateModelRecords();
// 0x000aa980
void GameRelocateModelFlags();
// 0x000aa180
void GameIncreasePoolLimits();
// 0x001546b0
extern BYTE pbyteVehiclePoolAllocPatch[7];
// 0x001546b8
extern BYTE pbyteCollisionPoolAllocPatch[5];
// 0x001546f8
extern DWORD dwModelReferenceSites[14];
// 0x00154730
extern DWORD dwScanDirectUSA[14];
// 0x00154768
extern DWORD dwScanDirectEU[14];
// 0x001547a0
extern DWORD dwScanOperandUSA[56];
// 0x00154880
extern DWORD dwScanOperandEU[56];
// 0x00154960
extern DWORD dwScanSecondSites[11];
// 0x0015498c
extern DWORD dwPedReferenceSites[4];
// 0x001549a0
extern BYTE byteDefaultModelFlags[1024];

// 0x000a9d10
void _patch(DWORD address, BYTE* data, int byteCount);

// 0x000a9d60
void SetIPLs(int iIPLs, int iGtaVersion);
// 0x000a9e70
void SetTimedObjects(int iTimedObjects);

// 0x001546d0
extern DWORD dwCount44OperandSites[7];
// 0x000aa0d0
void GamePatchCount44(DWORD count);
// 0x000aa130
void GameSetFontPatchBytes3();
// 0x000aaa50
void ApplyDebugLevelPatches();

#endif // PATCHES_H
