#include "main.h"
#include "game/debug.h"

#include "game/game.h"
#include "game/hooks.h"
#include "game/keystuff.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"

#include <stdio.h>
#include <string.h>
// 0x0011f56c
const char g_taskNoneName[5] = "None";
// 0x001518d4
DWORD g_debugSelectedVehicleModel = 400;
// 0x0018dd48
KeyPad* g_debugVehicleKeys;
// 0x0018dd4c
CCamera* g_debugVehicleCamera;
// 0x0018de30
DWORD g_debugVehicleSelectionActive;
// 0x0018de34
CVehicle* g_debugSelectedVehicle;
// 0x0018ddec
DWORD g_debugSelectionFlagA;
// 0x0018ddf0
DWORD g_debugSelectionFlagB;
// 0x0011e530
const char g_debugVehicleSelectText[15] = "Vehicle Select";
// 0x0011c198
const char g_debugVehicleTypeFormat[8] = "TYPE_%d";
// 0x0018dc20
BYTE g_nativeDebugFlag18DC20 = 0;
// 0x0018dd50
float g_debugHeightmapStartX = 0;
// 0x0018dde4
float g_debugHeightmapStartY = 0;
// 0x0018de18
DWORD g_debugHeightmapStage = 0;
// 0x0018de28
DWORD g_debugHeightmapFlagCopy = 0;
// 0x0018de2c
FILE* g_debugHeightmapFile = 0;
// 0x0011e50c
const char g_debugHeightmapFilename[] = "c:\\blocks\\SA2_bos.hmap";
// 0x0018dc1c
FILE* g_debugPlacementFile = 0;
// 0x0011e3d8
const char g_debugPlacementFilename[] = "c:\\0\\lc2sa_LoadObjectInstance_1_noipllods_Zonly_Q2E.txt";
// 0x0011e3a8
const char g_debugPlacementFormat[] = "%d,%.7f,%.7f,%.7f,%.5f,%.5f,%.5f,%.2f,%u,%X\n";
// 0x0011e340
const char g_debugEntityPlacementFormat[] = "%u,%.5f,%.5f,%.5f,0.0,0.0,%.5f,%.5f\n";
// 0x0011d7c0
const double g_debugEulerNegativeOne = -1.0;
// 0x0011e36c
const float g_debugPlacementMaxDrawDistance = 299.0f;
// 0x0011e368
const float g_debugPlacementMaxZ = 500.0f;
// 0x001518d0
DWORD g_debugHeightmapTileEnd = 900;
// 0x0018de1c
DWORD g_debugHeightmapFinished = 0;
// 0x0018de20
DWORD g_debugHeightmapTilePrepared = 0;
// 0x0018de24
DWORD g_debugHeightmapWaitFrames = 0;
// 0x0011e4d8
const char g_debugHeightmapBlockFormat[] = "HM Setup Block: %d Row/Col: %d,%d XY: %.2f,%.2f";
// 0x0011e524
const char g_debugHeightmapFinishedText[] = "Finished HM";

// 0x0011e370
const char g_debugAllBuildingsFilename[] = "c:\\0\\AllBuildingsLC2SA_1_raw_nolod_noint.txt";
// 0x0011f594
const char g_debugRasterMissingText[] = "No texture!";
// 0x0011f5cc
const char g_debugRasterFirstFilename[] = "Raster1.bmp";
// 0x0011f5a0
const char g_debugRasterSecondFilename[] = "Raster2.bmp";
// 0x0011f5ac
const char g_debugRasterDimensionsFormat[] = "Width %u Height: %u Depth: %u";

// Native returns this constant even for a null task; no task dereference.
#pragma bss_seg(".pstate$g")
// 0x002aae10
void* g_rwImageScratch;
#pragma bss_seg()

// CRT helper uses x87 ST0 for its argument/result, rather than a C stack argument.
// 0x000fce60
extern "C" void __cdecl _CIasin();

// 0x0009ce60
void GameDebugWriteEntityPlacement(void* entity, FILE* file)
{
    if (!entity)
        return;
    BYTE* backend = (BYTE*)entity;
    float heading;
    CVector position;
    if (*(BYTE**)(backend + 0x14))
    {
        heading = (float)atan2(-*(float*)(*(BYTE**)(backend + 0x14) + 0x10), *(float*)(*(BYTE**)(backend + 0x14) + 0x14)) * 57.295776f;
        if (heading < 0.0f)
            heading += 360.0f;
        else if (heading >= 360.0f)
            heading -= 360.0f;
        position.x = *(float*)(*(BYTE**)(backend + 0x14) + 0x30);
        position.y = *(float*)(*(BYTE**)(backend + 0x14) + 0x34);
        position.z = *(float*)(*(BYTE**)(backend + 0x14) + 0x38);
    }
    else
    {
        heading = *(float*)(backend + 0x10) * 57.295776f;
        position.x = *(float*)(backend + 4);
        position.y = *(float*)(backend + 8);
        position.z = *(float*)(backend + 0xc);
    }
    float distance = GameGetModelDrawDistance(GameGetModelInfo(*(short*)(backend + 0x22)));
    if (distance <= g_debugPlacementMaxDrawDistance && position.z < g_debugPlacementMaxZ)
        fprintf(file, g_debugEntityPlacementFormat, (int)*(short*)(backend + 0x22), position.x, position.y, position.z, heading, distance);
}

// 0x0009cf80
void GameDebugExportWorldPlacements()
{
    FILE* file = fopen(g_debugAllBuildingsFilename, (const char*)&g_renderMapClickRpc);
    if (!file)
        return;
    BYTE* cursor = (BYTE*)GamePoolBuildingGetArray();
    for (int count = 20000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameDebugWriteEntityPlacement(cursor, file);
    cursor = (BYTE*)GamePoolDummyGetArray();
    for (int count = 16000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameDebugWriteEntityPlacement(cursor, file);
    cursor = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3100; count; --count, cursor += 412)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameDebugWriteEntityPlacement(cursor, file);
    fclose(file);
}

// Native scalar x,y,z,w inputs; double output order and x87 spill boundaries matter.
// 0x0009d040
__declspec(naked) void GameQuaternionDoubleToEuler(double x, double y, double z, double w, double* roll, double* pitch, double* yaw)
{
    // clang-format off
    __asm {
        sub esp, 0x10
        fld qword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x34]
        fmul qword ptr [esp + 0x1c]
        fstp qword ptr [esp + 8]
        fld qword ptr [esp + 0x1c]
        fmul qword ptr [esp + 0x24]
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x2c]
        faddp st(1),st
        fadd st(0), st(0)
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x14]
        fadd qword ptr [esp + 8]
        fadd st(0), st(0)
        fsubr g_pedParachuteOne
        fpatan
        fstp qword ptr [eax]
        fld qword ptr [esp + 0x1c]
        fmul qword ptr [esp + 0x2c]
        fld qword ptr [esp + 0x14]
        fmul qword ptr [esp + 0x24]
        fsubp st(1),st
        fadd st(0), st(0)
        fst qword ptr [esp]
        fabs
        fcomp g_pedParachuteOne
        fld qword ptr [esp]
        fnstsw ax
        test ah, 1
        jne native_0009d0b8
        fsin
        mov ecx, dword ptr [esp + 0x38]
        fmul g_aimVectorHalfPi
        fstp qword ptr [ecx]
        jmp native_0009d0c3
    native_0009d0b8:
        call _CIasin
        mov edx, dword ptr [esp + 0x38]
        fstp qword ptr [edx]
    native_0009d0c3:
        fld qword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x3c]
        fmul qword ptr [esp + 0x1c]
        fld qword ptr [esp + 0x24]
        fmul qword ptr [esp + 0x2c]
        faddp st(1),st
        fadd st(0), st(0)
        fld qword ptr [esp + 0x24]
        fmul qword ptr [esp + 0x24]
        fadd qword ptr [esp + 8]
        fadd st(0), st(0)
        fsubr g_pedParachuteOne
        fpatan
        fstp qword ptr [eax]
        add esp, 0x10
        ret
    }
    // clang-format on
}

#if defined(MATCHING)
#ifndef STUB_real_bff0000000000000
#define STUB_real_bff0000000000000
static const unsigned __int64 real_bff0000000000000 = 0xbff0000000000000;
#endif
extern "C" const float real_42652ee0;
#pragma comment(linker, "/alternatename:_real_42652ee0=__real@42652ee0")
// 0x0009d100
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) int GameDebugWritePlacementRecord(const GameDebugPlacementRecord* record)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        and esp, 0xfffffff8
        sub esp, 0x24
        mov eax, dword ptr [g_debugPlacementFile]
        test eax, eax
        push esi
        jne L9d132
        push offset g_renderMapClickRpc
        push offset g_debugPlacementFilename
        call fopen
        add esp, 8
        test eax, eax
        mov dword ptr [g_debugPlacementFile], eax
        je L9d1ff
    L9d132:
        mov esi, dword ptr [ebp + 8]
        fld dword ptr [esi + 0xc]
        lea eax, [esp + 8]
        fld dword ptr [esi + 0x10]
        push eax
        fld dword ptr [esi + 0x14]
        lea ecx, [esp + 0x14]
        fld dword ptr [esi + 0x18]
        push ecx
        lea edx, [esp + 0x20]
        push edx
        sub esp, 0x20
        fstp qword ptr [esp + 0x18]
        fstp qword ptr [esp + 0x10]
        fstp qword ptr [esp + 8]
        fstp qword ptr [esp]
        call GameQuaternionDoubleToEuler
        fld qword ptr [esp + 0x34]
        mov eax, dword ptr [esi + 0x1c]
        fmul qword ptr [real_bff0000000000000]
        add esp, 0x2c
        push eax
        fstp dword ptr [esp + 0x24]
        call GameGetModelInfo
        push eax
        call GameGetModelDrawDistance
        fstp dword ptr [esp + 8]
        mov ecx, dword ptr [esi + 0x1c]
        push ecx
        call GameGetModelFlagsWord
        mov edx, dword ptr [esi + 0x24]
        xor ecx, ecx
        test edx, edx
        jl L9d1a2
        mov ecx, 1
    L9d1a2:
        fld dword ptr [esp + 8]
        movzx edx, ax
        push edx
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        sub esp, 0x38
        mov ecx, dword ptr [g_debugPlacementFile]
        fstp qword ptr [esp + 0x30]
        fld dword ptr [esp + 0x60]
        fmul dword ptr [real_42652ee0]
        fstp qword ptr [esp + 0x28]
        fld qword ptr [g_pedParachuteZero]
        fstp qword ptr [esp + 0x20]
        fld qword ptr [g_pedParachuteZero]
        fstp qword ptr [esp + 0x18]
        fld dword ptr [esi + 8]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esi + 4]
        fstp qword ptr [esp + 8]
        fld dword ptr [esi]
        fstp qword ptr [esp]
        push eax
        push offset g_debugPlacementFormat
        push ecx
        call fprintf
        add esp, 0x4c
    L9d1ff:
        xor eax, eax
        pop esi
        mov esp, ebp
        pop ebp
        ret
    }
    // clang-format on
}
#else
// 0x0009d100
int GameDebugWritePlacementRecord(const GameDebugPlacementRecord* record)
{
    if (!g_debugPlacementFile)
    {
        // Native mode address11BBD4 shares its bytes with RPC integer119 ("w").
        g_debugPlacementFile = fopen(g_debugPlacementFilename, (const char*)&g_renderMapClickRpc);
        if (!g_debugPlacementFile)
            return 0;
    }
    double roll, pitch, yaw;
    GameQuaternionDoubleToEuler(record->qx, record->qy, record->qz, record->qw, &roll, &pitch, &yaw);
    float heading;
    // clang-format off
    __asm {
        fld yaw
        fmul g_debugEulerNegativeOne
        fstp heading
    }
    // clang-format on
    float distance = GameGetModelDrawDistance(GameGetModelInfo(record->model));
    WORD flags = GameGetModelFlagsWord(record->model);
    DWORD nonnegative = record->raw24 >= 0 ? 1 : 0;
    double angle;
    // clang-format off
    __asm {
        fld heading
        fmul g_entityRadiansToDegrees
        fstp angle
    }
    // clang-format on
    fprintf(g_debugPlacementFile, g_debugPlacementFormat, record->model, (double)record->x, (double)record->y, (double)record->z, g_pedParachuteZero, g_pedParachuteZero, angle,
            (double)distance, nonnegative, (DWORD)flags);
    return 0;
}
#endif

// 0x0009d3a0
void __stdcall GameSetNativeDebugFlag18DC20(BYTE value)
{
    g_nativeDebugFlag18DC20 = value;
}

// 0x0009dba0
void GameDebugSelectHeightmapBlock(int index)
{
    int row = 0;
    if (index > 29)
        row = index / 30;
    int column = index - row * 30;
    g_debugHeightmapStartX = (float)(column * 200) - g_hookCollisionBoundHigh;
    g_debugHeightmapStartY = g_hookCollisionBoundHigh - (float)(row * 200);
    g_pChat->AddDebugMessage(g_debugHeightmapBlockFormat, index, row, column, g_debugHeightmapStartX, g_debugHeightmapStartY);
}

// 0x0009dc30
void GameDebugMoveToHeightmapBlock()
{
    GameDebugSelectHeightmapBlock((int)g_debugHeightmapFlagCopy);
    CPed* ped = g_pGame->GetPlayerPed();
    ped->Teleport(g_debugHeightmapStartX + g_vehicleTrainSpeedMaximum, g_debugHeightmapStartY - g_vehicleTrainSpeedMaximum, 540.0f);
}

#if defined(MATCHING)
// 0x0009dc80
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) float GameDebugGroundHeight(const CVector* position)
{
    // clang-format off
    __asm {
        sub esp, 0x40
        mov eax, dword ptr [esp + 0x44]
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [eax + 4]
        push 0
        push 0
        push 1
        push 1
        push 1
        push 0
        push 0
        mov dword ptr [esp + 0x1c], ecx
        push 1
        lea ecx, [esp + 0x64]
        push ecx
        mov dword ptr [esp + 0x28], edx
        lea edx, [esp + 0x30]
        push edx
        lea ecx, [esp + 0x28]
        push ecx
        push eax
        mov dword ptr [esp + 0x38], 0xc2c80000
        call GameProcessLineOfSightRaw
        fld dword ptr [esp + 0x44]
        add esp, 0x70
        ret
    }
    // clang-format on
}
#else
// 0x0009dc80
float GameDebugGroundHeight(const CVector* position)
{
    CVector end;
    memcpy(&end, position, 8);
    end.z = -100.0f;
    BYTE collision[52];
    GameProcessLineOfSightRaw(position, &end, collision, (void**)&position, 1, 0, 0, 1, 1, 1, 0, 0);
    return *(float*)(collision + 8);
}
#endif

// 0x0009dcd0
void GameDebugWriteHeightmap()
{
    float firstX = g_debugHeightmapStartX;
    if (!g_debugHeightmapFile)
        return;
    CVector start;
    start.y = g_debugHeightmapStartY;
    start.z = 530.0f;
    for (int row = 0; row < 200; ++row)
    {
        start.x = firstX;
        for (int column = 0; column < 200; ++column)
        {
            CVector end;
            end.x = start.x;
            end.y = start.y;
            end.z = -100.0f;
            BYTE collision[52];
            void* entity;
            GameProcessLineOfSightRaw(&start, &end, collision, &entity, 1, 0, 0, 1, 1, 1, 0, 0);
            float height = *(float*)(collision + 8);
            fwrite(&height, 1, 4, g_debugHeightmapFile);
            start.x += 1.0f;
        }
        start.y -= 1.0f;
    }
}

// 0x0009dda0
void GameDebugOpenHeightmap()
{
    g_debugHeightmapFile = fopen(g_debugHeightmapFilename, g_customDownloadWriteMode);
    g_debugHeightmapFlagCopy = g_debugSelectionFlagA;
    g_debugHeightmapStage = 1;
}

// Ignores GTA result and returns raw collision-position Z, even on failure.
// 0x0009ddd0
void GameDebugProcessHeightmap()
{
    if (!g_debugHeightmapStage)
    {
        GameDebugOpenHeightmap();
        return;
    }
    if (g_debugHeightmapFinished)
    {
        // Native leaves stage, completion flag and the closed FILE pointer intact.
        g_pChat->AddDebugMessage(g_debugHeightmapFinishedText);
        fclose(g_debugHeightmapFile);
        CPed* ped = g_pGame->GetPlayerPed();
        ped->SetCollisionProcessed(TRUE);
        ped->SetCollisionFlag(TRUE);
        return;
    }
    CPed* ped = g_pGame->GetPlayerPed();
    ped->SetCollisionProcessed(FALSE);
    ped->SetCollisionFlag(FALSE);
    if (!g_debugHeightmapTilePrepared)
    {
        GameDebugMoveToHeightmapBlock();
        g_debugHeightmapTilePrepared = 1;
        g_debugHeightmapWaitFrames = 110;
        return;
    }
    if (!g_debugHeightmapWaitFrames)
    {
        GameDebugWriteHeightmap();
        DWORD next = g_debugHeightmapFlagCopy + 1;
        g_debugHeightmapTilePrepared = 0;
        g_debugHeightmapFlagCopy = next;
        if (next == g_debugHeightmapTileEnd)
            g_debugHeightmapFinished = 1;
        return;
    }
    --g_debugHeightmapWaitFrames;
}

// 0x0009dee0
void GameSetDebugState(DWORD first, DWORD second, DWORD stage)
{
    g_gameDebugStage = stage;
    g_debugSelectionFlagA = first;
    g_debugSelectionFlagB = second;
}

// 0x0009df00
void GameClearDebugState()
{
    g_gameDebugStage = 0;
}

// 0x0009df10
void GameRebuildDebugVehicle()
{
    if (g_debugSelectedVehicle)
        delete g_debugSelectedVehicle;
    g_debugSelectedVehicle = g_pGame->CreateVehicle(g_debugSelectedVehicleModel, 5, 5, 500, 0, FALSE);
}

// 0x0009df50
void GameDrawDebugEntities()
{
    if (!g_debugVehicleSelectionActive)
    {
        g_debugVehicleKeys = KeyStuff::GetInternalKeys();
        g_debugVehicleCamera = g_pGame->m_pCamera;
        g_debugVehicleCamera->SetPosition(-4.0f, -4.0f, 502.0f, 0.0f, 0.0f, 0.0f);
        g_debugVehicleCamera->LookAtPoint(5.0f, 5.0f, 500.0f, 1);
        g_pGame->GetPlayerPed()->SetControllable(FALSE);
        g_pGame->DisplayGameText(g_debugVehicleSelectText, 4000, 6);
        GameRebuildDebugVehicle();
        g_debugVehicleSelectionActive = 1;
    }
    g_pGame->EnableHUD(FALSE);
    CVehicle* preview = g_debugSelectedVehicle;
    if (preview && preview->m_pGameEntity)
    {
        CVector turn = {0, 0, 0.03f}, speed = {0, 0, 0};
        preview->SetTurnSpeed(turn);
        g_debugSelectedVehicle->SetSpeed(speed);
        CMatrix matrix;
        g_debugSelectedVehicle->GetMatrix(&matrix);
        matrix.position.x = 5.0f;
        matrix.position.y = 5.0f;
        matrix.position.z = 500.0f;
        g_debugSelectedVehicle->SetMatrix(matrix);
        preview = g_debugSelectedVehicle;
    }
    WORD* keys = (WORD*)g_debugVehicleKeys;
    if (keys[0x1c / 2] && !keys[0x4c / 2])
    {
        --g_debugSelectedVehicleModel;
        if (g_debugSelectedVehicleModel == 538)
            g_debugSelectedVehicleModel = 536;
        else if (g_debugSelectedVehicleModel == 399)
            g_debugSelectedVehicleModel = 611;
        GameRebuildDebugVehicle();
        return;
    }
    if (keys[0x20 / 2] && !keys[0x50 / 2])
    {
        ++g_debugSelectedVehicleModel;
        if (g_debugSelectedVehicleModel == 537)
            g_debugSelectedVehicleModel = 539;
        else if (g_debugSelectedVehicleModel == 612)
            g_debugSelectedVehicleModel = 400;
        GameRebuildDebugVehicle();
        return;
    }
    if (keys[0x1e / 2] && !keys[0x4e / 2])
    {
        if (preview)
            delete preview;
        g_debugSelectedVehicle = 0;
        g_debugVehicleCamera->Restore();
        g_gameDebugStage = 0;
        g_debugSelectionFlagA = 0;
        g_debugSelectionFlagB = 0;
        CPed* ped = g_pGame->GetPlayerPed();
        if (ped)
        {
            CMatrix matrix;
            ped->GetMatrix(&matrix);
            // Native still formats this unused temporary model label.
            char type[9] = {0};
            sprintf(type, g_debugVehicleTypeFormat, g_debugSelectedVehicleModel);
            CVehicle* created = g_pGame->CreateVehicle(g_debugSelectedVehicleModel, matrix.position.x - 5.0f, matrix.position.y - 5.0f, matrix.position.z + 1.0f, 0, FALSE);
            if (created)
                ped->PutIntoVehicle(created->m_nHandle, 0);
        }
        g_debugVehicleCamera->Detach();
        g_debugVehicleCamera->Restore();
        g_pGame->GetPlayerPed()->SetControllable(TRUE);
        g_pGame->EnableHUD(TRUE);
        g_debugVehicleSelectionActive = 0;
    }
}

// 0x000b3a00
DWORD __stdcall GameCountUnusedModelSlots()
{
    DWORD count = 0;
    // GTA SA virtual addresses: native model slots1000..19999.
    for (DWORD address = 0xa9c068; address != 0xaae948; address += 4)
        if (!*(DWORD*)address)
            ++count;
    return count;
}

// 0x000b3c50
void* GameGetTaskChild(void* task)
{
    void* result = 0;
    if (task)
    {
        DWORD table = *(DWORD*)task;
        if (table >= 0x800000 && table <= 0x900000)
        {
            // clang-format off
            // GTA SA virtual interface: preserve caller registers across the call.
            __asm {
                pushad
                mov edx,task
                mov ebx,[edx]
                mov edx,[ebx+8]
                mov ecx,task
                call edx
                mov result,eax
                popad
            }
            // clang-format on
            return result;
        }
    }
    return 0;
}

// 0x000b3ca0
DWORD GameGetTaskType(void* task)
{
    DWORD result = 0;
    if (task)
    {
        DWORD table = *(DWORD*)task;
        if (table >= 0x800000 && table <= 0x900000)
        {
            // clang-format off
            __asm {
                pushad
                mov edx,task
                mov ebx,[edx]
                mov edx,[ebx+0x10]
                mov ecx,task
                call edx
                mov result,eax
                popad
            }
            // clang-format on
            return result;
        }
    }
    return 0;
}

// 0x002abe40
#define g_debugRasterSource (*(void**)(g_entityCollisionScratch + 0x1028))
// 0x002abe44
#define g_debugRasterResult (*(void**)(g_entityCollisionScratch + 0x102c))
// 0x002abe48
#define g_debugRasterAlternate (*(void**)(g_entityCollisionScratch + 0x1030))
// 0x000b3cf0
const char* GameGetTaskName(void* task)
{
    (void)task;
    return g_taskNoneName;
}

// 0x000b5610
void GameDebugBindRasterResult()
{
    void* volatile& result = g_debugRasterResult;
    // clang-format off
    __asm {
        mov eax, 0xc402d8
        mov ebx, [eax]
        mov dword ptr [g_entityCollisionScratch + 0x1028], ebx
        push dword ptr [g_entityCollisionScratch + 0x1028]
        mov edx, 0x7f37c0
        call edx
        pop edx
        mov dword ptr [g_entityCollisionScratch + 0x102c], eax
    }
    // clang-format on
    if (!result)
        g_pChat->AddDebugMessage(g_debugRasterMissingText);
    // Native live result reloads: raw GTA globals, including publication of NULL.
    *(void**)0xb4e690 = result;
    *(void**)0xb4e68c = result;
    *(void**)0xb4e47c = result;
    *(void**)0xb4e3ec = result;
    *(DWORD*)0x8a7780 = 0x40000000;
}

// 0x000b5690
void GameDebugWriteRasterImage(void* raster, const char* filename)
{
    // clang-format off
    __asm {
        push dword ptr [g_gamePlayerTableUnknown2A9D98]
        push g_rwImageHeight
        push dword ptr [g_gamePlayerTableUnknown2A9D98 + 4]
        mov edx, 0x8026e0
        call edx
        mov g_rwImageScratch, eax
        pop edx
        pop edx
        pop edx
        push g_rwImageScratch
        mov edx, 0x8027a0
        call edx
        pop edx
        push raster
        push g_rwImageScratch
        mov edx, 0x804250
        call edx
        pop edx
        pop edx
        push filename
        push g_rwImageScratch
        mov edx, 0x7ce990
        call edx
        pop edx
        pop edx
        push g_rwImageScratch
        mov edx, 0x802740
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000b5700
void GameDebugDumpRasterImages()
{
    // clang-format off
    __asm {
        mov eax, 0xc402d8
        mov ebx, [eax]
        mov dword ptr [g_entityCollisionScratch + 0x1028], ebx
        mov esi, dword ptr [g_entityCollisionScratch + 0x1028]
        mov eax, [esi + 0x14]
        mov dword ptr [g_gamePlayerTableUnknown2A9D98], eax
        mov eax, [esi + 0x10]
        mov g_rwImageHeight, eax
        mov eax, [esi + 0xc]
        mov dword ptr [g_gamePlayerTableUnknown2A9D98 + 4], eax
    }
    // clang-format on
    if (g_debugRasterSource)
    {
        GameDebugWriteRasterImage(g_debugRasterSource, g_debugRasterFirstFilename);
        g_pChat->AddDebugMessage(g_debugRasterDimensionsFormat, g_gamePlayerTableUnknown2A9D98[1], g_rwImageHeight, g_gamePlayerTableUnknown2A9D98[0]);
    }
    if (g_debugRasterAlternate)
    {
        // clang-format off
        __asm {
            mov esi, dword ptr [g_entityCollisionScratch + 0x1030]
            mov eax, [esi + 0x14]
            mov dword ptr [g_gamePlayerTableUnknown2A9D98], eax
            mov eax, [esi + 0x10]
            mov g_rwImageHeight, eax
            mov eax, [esi + 0xc]
            mov dword ptr [g_gamePlayerTableUnknown2A9D98 + 4], eax
        }
        // clang-format on
        if (g_debugRasterAlternate)
        {
            GameDebugWriteRasterImage(g_debugRasterAlternate, g_debugRasterSecondFilename);
            g_pChat->AddDebugMessage(g_debugRasterDimensionsFormat, g_gamePlayerTableUnknown2A9D98[1], g_rwImageHeight, g_gamePlayerTableUnknown2A9D98[0]);
        }
    }
}
