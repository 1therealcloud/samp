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
// 0x0011e370
// 0x0011e3a8
// 0x0011e3d8
// 0x0011e508
// 0x001518d0
DWORD dwDebugHeightmapTileEnd = 900;
// 0x001518d4
DWORD iSelection = 400;
// 0x0018dc48
char sz2[256] = {0};
// 0x0018dd48
GTA_CONTROLSET* pControls = 0;
// 0x0018dd4c
CCamera* pCam = 0;
// 0x0018dd50
float fDebugHeightmapStartX = 0;
// 0x0018dd58
char* screen_buf[35] = {0};
// 0x0018dde4
float fDebugHeightmapStartY = 0;
// 0x0018dde8
DWORD iGameDebugType = 0;
// 0x0018ddec
DWORD dwDebugEntity1 = 0;
// 0x0018ddf0
DWORD dwDebugEntity2 = 0;
// 0x0018ddf4
DWORD debug_draw_top = 0;
// 0x0018ddf8
DWORD dwDebugUnused2 = 0;
// 0x0018ddfc
DWORD dwDebugUnused3 = 0;
// 0x0018de00
DWORD dwDebugUnused4 = 0;
// 0x0018de04
DWORD dwDebugUnused5 = 0;
// 0x0018de08
DWORD dwDebugUnused6 = 0;
// 0x0018de0c
DWORD dwDebugUnused7 = 0;
// 0x0018de10
DWORD dwDebugUnused8 = 0;
// 0x0018de14
DWORD dwDebugUnused9 = 0;
// 0x0018de18
DWORD dwDebugHeightmapStage = 0;
// 0x0018de1c
DWORD dwDebugHeightmapFinished = 0;
// 0x0018de20
DWORD dwDebugHeightmapTilePrepared = 0;
// 0x0018de24
DWORD dwDebugHeightmapWaitFrames = 0;
// 0x0018de28
DWORD dwDebugHeightmapFlagCopy = 0;
// 0x0018de2c
FILE* pDebugHeightmapFile = 0;
// 0x0018de30
DWORD bSelVehicleInit = 0;
// 0x0018de34
CVehicle* pVehicle = 0;


// 0x0009db90
__declspec(noinline) void GameMarkStartupStage()
{
    dwStartupMarker = 1;
}

// 0x0009dba0
void GameDebugSelectHeightmapBlock(int index)
{
    int row = 0;
    if (index > 29)
        row = index / 30;
    int column = index - row * 30;
    fDebugHeightmapStartX = (float)(column * 200) - 3000.0f;
    fDebugHeightmapStartY = 3000.0f - (float)(row * 200);
    pChatWindow->AddDebugMessage("HM Setup Block: %d Row/Col: %d,%d XY: %.2f,%.2f", index, row, column, fDebugHeightmapStartX, fDebugHeightmapStartY);
}

// 0x0009dc30
void GameDebugMoveToHeightmapBlock()
{
    GameDebugSelectHeightmapBlock((int)dwDebugHeightmapFlagCopy);
    CPlayerPed* ped = pGame->FindPlayerPed();
    ped->TeleportTo(fDebugHeightmapStartX + 100.0f, fDebugHeightmapStartY - 100.0f, 540.0f);
}

// 0x0009dc80
float GameDebugGroundHeight(const VECTOR* position)
{
    // ray straight down to z = -100
    DWORD x = *(const DWORD*)&position->X, y = *(const DWORD*)&position->Y;
    VECTOR end;
    end.Z = -100.0f;
    *(DWORD*)&end.X = x;
    *(DWORD*)&end.Y = y;
    GameColPoint collision;
    ProcessLineOfSight(position, &end, &collision, (void**)&position, 1, 0, 0, 1, 1, 1, 0, 0);
    return collision.position.Z;
}

// 0x0009dcd0
void GameDebugWriteHeightmap()
{
    float firstX = fDebugHeightmapStartX;
    if (!pDebugHeightmapFile)
        return;
    VECTOR start;
    start.Y = fDebugHeightmapStartY;
    start.Z = 530.0f;
    for (int row = 0; row < 200; ++row)
    {
        start.X = firstX;
        for (int column = 0; column < 200; ++column)
        {
            VECTOR end;
            end.X = start.X;
            end.Y = start.Y;
            end.Z = -100.0f;
            GameColPoint collision;
            void* entity;
            ProcessLineOfSight(&start, &end, &collision, &entity, 1, 0, 0, 1, 1, 1, 0, 0);
            float height = collision.position.Z;
            fwrite(&height, 1, 4, pDebugHeightmapFile);
            start.X += 1.0f;
        }
        start.Y -= 1.0f;
    }
}

// 0x0009dda0
void GameDebugOpenHeightmap()
{
    pDebugHeightmapFile = fopen("c:\\blocks\\SA2_bos.hmap", "wb");
    dwDebugHeightmapFlagCopy = dwDebugEntity1;
    dwDebugHeightmapStage = 1;
}

// returns the collision z even when nothing was hit
// 0x0009ddd0
void GameDebugProcessHeightmap()
{
    if (!dwDebugHeightmapStage)
    {
        GameDebugOpenHeightmap();
        return;
    }
    if (dwDebugHeightmapFinished)
    {
        pChatWindow->AddDebugMessage("Finished HM");
        fclose(pDebugHeightmapFile);
        CPlayerPed* ped = pGame->FindPlayerPed();
        ped->SetCollisionProcessed(TRUE);
        ped->SetCollisionFlag(TRUE);
        return;
    }
    CPlayerPed* ped = pGame->FindPlayerPed();
    ped->SetCollisionProcessed(FALSE);
    ped->SetCollisionFlag(FALSE);
    if (!dwDebugHeightmapTilePrepared)
    {
        GameDebugMoveToHeightmapBlock();
        dwDebugHeightmapTilePrepared = 1;
        dwDebugHeightmapWaitFrames = 110;
        return;
    }
    if (!dwDebugHeightmapWaitFrames)
    {
        GameDebugWriteHeightmap();
        DWORD next = dwDebugHeightmapFlagCopy + 1;
        dwDebugHeightmapTilePrepared = 0;
        dwDebugHeightmapFlagCopy = next;
        if (next == dwDebugHeightmapTileEnd)
            dwDebugHeightmapFinished = 1;
        return;
    }
    --dwDebugHeightmapWaitFrames;
}

// 0x0009dee0
void GameDebugEntity(DWORD first, DWORD second, DWORD stage)
{
    iGameDebugType = stage;
    dwDebugEntity1 = first;
    dwDebugEntity2 = second;
}

// 0x0009df00
void GameDebugScreensOff()
{
    iGameDebugType = 0;
}

// 0x0009df10
void GameBuildRecreateVehicle()
{
    if (pVehicle)
        delete pVehicle;
    pVehicle = pGame->NewVehicle(iSelection, 5, 5, 500, 0, FALSE);
}

// 0x0009df50
void GameDrawDebugEntities()
{
    if (!bSelVehicleInit)
    {
        pControls = GameGetInternalKeys();
        pCam = pGame->m_pGameCamera;
        pCam->SetPosition(-4.0f, -4.0f, 502.0f, 0.0f, 0.0f, 0.0f);
        pCam->LookAtPoint(5.0f, 5.0f, 500.0f, 1);
        pGame->FindPlayerPed()->TogglePlayerControllable(FALSE);
        pGame->DisplayGameText("Vehicle Select", 4000, 6);
        GameBuildRecreateVehicle();
        bSelVehicleInit = 1;
    }
    pGame->DisplayHud(FALSE);
    CVehicle* preview = pVehicle;
    if (preview && preview->m_pEntity)
    {
        VECTOR turn = {0, 0, 0.03f}, speed = {0, 0, 0};
        preview->SetTurnSpeedVector(turn);
        pVehicle->SetMoveSpeedVector(speed);
        MATRIX4X4 matrix;
        pVehicle->GetMatrix(&matrix);
        matrix.pos.X = 5.0f;
        matrix.pos.Y = 5.0f;
        matrix.pos.Z = 500.0f;
        pVehicle->SetMatrix(matrix);
        preview = pVehicle;
    }
    WORD* keys = (WORD*)pControls;
    if (keys[0x1c / 2] && !keys[0x4c / 2])
    {
        --iSelection;
        if (iSelection == 538)
            iSelection = 536;
        else if (iSelection == 399)
            iSelection = 611;
        GameBuildRecreateVehicle();
        return;
    }
    if (keys[0x20 / 2] && !keys[0x50 / 2])
    {
        ++iSelection;
        if (iSelection == 537)
            iSelection = 539;
        else if (iSelection == 612)
            iSelection = 400;
        GameBuildRecreateVehicle();
        return;
    }
    if (keys[0x1e / 2] && !keys[0x4e / 2])
    {
        if (preview)
            delete preview;
        pVehicle = 0;
        pCam->Restore();
        iGameDebugType = 0;
        dwDebugEntity1 = 0;
        dwDebugEntity2 = 0;
        CPlayerPed* ped = pGame->FindPlayerPed();
        if (ped)
        {
            MATRIX4X4 matrix;
            ped->GetMatrix(&matrix);
            char type[9] = {0};
            sprintf(type, "TYPE_%d", iSelection);
            CVehicle* created = pGame->NewVehicle(iSelection, matrix.pos.X - 5.0f, matrix.pos.Y - 5.0f, matrix.pos.Z + 1.0f, 0, FALSE);
            if (created)
                ped->PutDirectlyInVehicle(created->m_dwGTAId, 0);
        }
        pCam->Detach();
        pCam->Restore();
        pGame->FindPlayerPed()->TogglePlayerControllable(TRUE);
        pGame->DisplayHud(TRUE);
        bSelVehicleInit = 0;
    }
}

// 0x0009e2d0
void GameDebugDrawDebugScreens()
{
    DWORD stage = iGameDebugType;
    if (stage && stage == 10)
        GameDrawDebugEntities();
}
