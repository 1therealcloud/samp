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
#if !defined(MATCHING)
// 0x0011c198
const char g_debugVehicleTypeFormat[8] = "TYPE_%d";
#else
#define g_debugVehicleTypeFormat "TYPE_%d"
#endif
#if !defined(MATCHING)
// 0x0011d7c0
const double g_debugEulerNegativeOne = -1.0;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_debugEulerNegativeOne@@3NB=__real@bff0000000000000")
#define g_debugEulerNegativeOne (-1.0)
#endif
#if !defined(MATCHING)
// 0x0011e340
const char g_debugEntityPlacementFormat[] = "%u,%.5f,%.5f,%.5f,0.0,0.0,%.5f,%.5f\n";
#else
#define g_debugEntityPlacementFormat "%u,%.5f,%.5f,%.5f,0.0,0.0,%.5f,%.5f\n"
#endif
#if !defined(MATCHING)
// 0x0011e368
const float g_debugPlacementMaxZ = 500.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_debugPlacementMaxZ@@3MB=__real@43fa0000")
#define g_debugPlacementMaxZ (500.0f)
#endif
#if !defined(MATCHING)
// 0x0011e36c
const float g_debugPlacementMaxDrawDistance = 299.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_debugPlacementMaxDrawDistance@@3MB=__real@43958000")
#define g_debugPlacementMaxDrawDistance (299.0f)
#endif
// 0x0011e370
#if !defined(MATCHING)
const char g_debugAllBuildingsFilename[] = "c:\\0\\AllBuildingsLC2SA_1_raw_nolod_noint.txt";
#endif
#if !defined(MATCHING)
// 0x0011e3a0
extern const double g_aimVectorHalfPi = 1.5707963705062866;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_aimVectorHalfPi@@3NB=__real@3ff921fb60000000")
#endif
// 0x0011e3a8
#if !defined(MATCHING)
const char g_debugPlacementFormat[] = "%d,%.7f,%.7f,%.7f,%.5f,%.5f,%.5f,%.2f,%u,%X\n";
#endif
// 0x0011e3d8
#if !defined(MATCHING)
const char g_debugPlacementFilename[] = "c:\\0\\lc2sa_LoadObjectInstance_1_noipllods_Zonly_Q2E.txt";
#endif
// 0x0011e508
#if !defined(MATCHING)
extern const float g_hookCollisionBoundHigh = 3000.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_hookCollisionBoundHigh@@3MB=__real@453b8000")
#define g_hookCollisionBoundHigh (3000.0f)
#endif
#if !defined(MATCHING)
// 0x0011f56c
const char g_taskNoneName[5] = "None";
#else
#define g_taskNoneName "None"
#endif
#if !defined(MATCHING)
// 0x0011f594
const char g_debugRasterMissingText[] = "No texture!";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_debugRasterMissingText@@3QBDB=??_C@_0M@JJPOMKEN@No?5texture?$CB?$AA@")
#define g_debugRasterMissingText "No texture!"
#endif
#if !defined(MATCHING)
// 0x0011f5a0
const char g_debugRasterSecondFilename[] = "Raster2.bmp";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_debugRasterSecondFilename@@3QBDB=??_C@_0M@FPKBFOKK@Raster2?4bmp?$AA@")
#define g_debugRasterSecondFilename "Raster2.bmp"
#endif
#if !defined(MATCHING)
// 0x0011f5ac
const char g_debugRasterDimensionsFormat[] = "Width %u Height: %u Depth: %u";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_debugRasterDimensionsFormat@@3QBDB=??_C@_0BO@GCODKEBD@Width?5?$CFu?5Height?3?5?$CFu?5Depth?3?5?$CFu?$AA@")
#define g_debugRasterDimensionsFormat "Width %u Height: %u Depth: %u"
#endif
#if !defined(MATCHING)
// 0x0011f5cc
const char g_debugRasterFirstFilename[] = "Raster1.bmp";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_debugRasterFirstFilename@@3QBDB=??_C@_0M@NJDFCMAE@Raster1?4bmp?$AA@")
#define g_debugRasterFirstFilename "Raster1.bmp"
#endif
// 0x001518d0
DWORD g_debugHeightmapTileEnd = 900;
// 0x001518d4
DWORD g_debugSelectedVehicleModel = 400;
// 0x0018dd48
KeyPad* g_debugVehicleKeys = 0;
// 0x0018dd4c
CCamera* g_debugVehicleCamera = 0;
// 0x0018dd50
float g_debugHeightmapStartX = 0;
#if defined(MATCHING)
// 0x0018dd54
BYTE g_unused18DD54[60] = {0};
// 0x0018dd90
BYTE g_unused18DD90[60] = {0};
// 0x0018ddcc
BYTE g_unused18DDCC[24] = {0};
#endif
// 0x0018dde4
float g_debugHeightmapStartY = 0;
// 0x0018dde8
DWORD g_gameDebugStage = 0;
// 0x0018ddec
DWORD g_debugSelectionFlagA = 0;
// 0x0018ddf0
DWORD g_debugSelectionFlagB = 0;
#if defined(MATCHING)
// 0x0018ddf4
BYTE g_unused18DDF4[36] = {0};
#endif
// 0x0018de18
DWORD g_debugHeightmapStage = 0;
// 0x0018de1c
DWORD g_debugHeightmapFinished = 0;
// 0x0018de20
DWORD g_debugHeightmapTilePrepared = 0;
// 0x0018de24
DWORD g_debugHeightmapWaitFrames = 0;
// 0x0018de28
DWORD g_debugHeightmapFlagCopy = 0;
// 0x0018de2c
FILE* g_debugHeightmapFile = 0;
// 0x0018de30
DWORD g_debugVehicleSelectionActive = 0;
// 0x0018de34
CVehicle* g_debugSelectedVehicle = 0;


// Native returns this constant even for a null task; no task dereference.
#pragma bss_seg(".pstate$g")
#pragma bss_seg()


// 0x0009db90
__declspec(noinline) void GameMarkStartupStage()
{
    g_clientStartupMarker = 1;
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
    g_pChat->AddDebugMessage("HM Setup Block: %d Row/Col: %d,%d XY: %.2f,%.2f", index, row, column, g_debugHeightmapStartX, g_debugHeightmapStartY);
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
    g_debugHeightmapFile = fopen("c:\\blocks\\SA2_bos.hmap", g_customDownloadWriteMode);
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
        g_pChat->AddDebugMessage("Finished HM");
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
        g_pGame->DisplayGameText("Vehicle Select", 4000, 6);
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

// 0x0009e2d0
void GameDebugDraw()
{
    DWORD stage = g_gameDebugStage;
    if (stage && stage == 10)
        GameDrawDebugEntities();
}
