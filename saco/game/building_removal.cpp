#include "main.h"
#include "game/building_removal.h"

#include "game/debug.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/util.h"
#include "gui/gui.h"

#include <stdio.h>
#include <string.h>

#include <math.h>
// strides of the game pools
#define GAME_BUILDING_SIZE 0x38
#define GAME_OBJECT_SIZE 0x19c

// 0x00188df8
BuildingRemovalRecord g_buildingRemovalRecords[1000] = {0};
// 0x0018dc18
int g_buildingRemovalCount = 0;

// 0x0009ca80
void GameHideObjectEntity(GameEntity* entity)
{
    entity->interior = 1;
    entity->position.z -= 2000.0f;
    CMatrix* matrix = entity->matrix;
    if (matrix)
        matrix->position.z -= 2000.0f;
}

// 0x0009cab0
void GameHideBuildingEntity(GameEntity* entity)
{
    if (!entity)
        return;
    entity->interior = 1;
    entity->position.z -= 2000.0f;
    CMatrix* matrix = entity->matrix;
    if (matrix)
        matrix->position.z -= 2000.0f;
}

// 0x0009cae0
BOOL GameShouldSuppressMarker(int model, float x, float y, float z)
{
    for (int i = 0; i != g_buildingRemovalCount; i++)
    {
        if (g_buildingRemovalRecords[i].model == -1 || model == g_buildingRemovalRecords[i].model)
        {
            if (GameDistanceBetweenPoints(x, y, z, g_buildingRemovalRecords[i].x, g_buildingRemovalRecords[i].y, g_buildingRemovalRecords[i].z) <= g_buildingRemovalRecords[i].radius)
                return TRUE;
        }
    }
    return FALSE;
}

// 0x0009cb50
void GameRemoveLodBuildings(float x, float y, float z, float radius)
{
    // GTA SA virtual addresses: count 0x00c73f98, inline 18-byte records 0x00c73fa0
    int count = *(int*)0xc73f98;
    short* record = (short*)0xc73fa0;
    for (int i = 0; i < count; i++, record += 9)
    {
        if (GameDistanceBetweenPoints(record[0] * 0.25f, record[1] * 0.25f, record[2] * 0.25f, x, y, z) < radius)
        {
            record[0] = 0;
            record[1] = 0;
            record[2] = 0;
            record[3] = 0;
            record[4] = 0;
            record[5] = 0;
        }
    }
}

// 0x0009cc10
void GameRemoveBuildingsInRange(int model, float x, float y, float z, float radius)
{
    BYTE* pool = (BYTE*)GamePoolBuildingGetArray();
    int i;
    GameRemoveLodBuildings(x, y, z, 500.0f);
    for (i = 0; i < 20000; i++)
    {
        GameEntity* entity = (GameEntity*)(pool + i * GAME_BUILDING_SIZE);
        DWORD vtable = entity->vtable;
        // GTA SA virtual address: skipped backend type
        if (vtable && vtable != 0x863c40 && (entity->model == model || model == -1))
        {
            CMatrix* matrix = entity->matrix;
            float distance;
            if (matrix)
                distance = GameDistanceBetweenPoints(matrix->position.x, matrix->position.y, matrix->position.z, x, y, z);
            else
                distance = GameDistanceBetweenPoints(entity->position.x, entity->position.y, entity->position.z, x, y, z);
            if (distance <= radius)
                GameHideBuildingEntity(entity);
        }
    }

    pool = (BYTE*)GamePoolDummyGetArray();
    for (i = 0; i < 4000; i++)
    {
        GameEntity* entity = (GameEntity*)(pool + i * GAME_BUILDING_SIZE);
        DWORD vtable = entity->vtable;
        // GTA SA virtual address: skipped backend type
        if (vtable && vtable != 0x863c40 && (entity->model == model || model == -1))
        {
            CMatrix* matrix = entity->matrix;
            float distance;
            if (matrix)
                distance = GameDistanceBetweenPoints(matrix->position.x, matrix->position.y, matrix->position.z, x, y, z);
            else
                distance = GameDistanceBetweenPoints(entity->position.x, entity->position.y, entity->position.z, x, y, z);
            if (distance <= radius)
                GameHideBuildingEntity(entity);
        }
    }

    pool = (BYTE*)GamePoolObjectGetArray();
    for (i = 0; i < 3000; i++)
    {
        GameEntity* entity = (GameEntity*)(pool + i * GAME_OBJECT_SIZE);
        DWORD vtable = entity->vtable;
        // GTA SA virtual address: skipped backend type
        if (vtable && vtable != 0x863c40 && (entity->model == model || model == -1))
        {
            CMatrix* matrix = entity->matrix;
            float distance;
            if (matrix)
                distance = GameDistanceBetweenPoints(matrix->position.x, matrix->position.y, matrix->position.z, x, y, z);
            else
                distance = GameDistanceBetweenPoints(entity->position.x, entity->position.y, entity->position.z, x, y, z);
            if (distance <= radius)
                GameHideObjectEntity(entity);
        }
    }
}
// 0x0009cdd0
void GameHideAllWorldEntities()
{
    BYTE* cursor = (BYTE*)GamePoolBuildingGetArray();
    for (int count = 20000; count; --count, cursor += GAME_BUILDING_SIZE)
        if (((GameEntity*)cursor)->vtable && ((GameEntity*)cursor)->vtable != 0x863c40)
            GameHideBuildingEntity((GameEntity*)cursor);
    cursor = (BYTE*)GamePoolDummyGetArray();
    for (int count = 4000; count; --count, cursor += GAME_BUILDING_SIZE)
        if (((GameEntity*)cursor)->vtable && ((GameEntity*)cursor)->vtable != 0x863c40)
            GameHideBuildingEntity((GameEntity*)cursor);
    cursor = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3000; count; --count, cursor += GAME_OBJECT_SIZE)
        if (((GameEntity*)cursor)->vtable && ((GameEntity*)cursor)->vtable != 0x863c40)
            GameHideObjectEntity((GameEntity*)cursor);
    g_hookSuppressAllMarkers = 1;
}

// CRT helper uses x87 ST0 for its argument/result, rather than a C stack argument.
// 0x000fce60
extern "C" void __cdecl _CIasin();

// 0x0009d210
void GameRemoveBuilding(int model, float x, float y, float z, float radius)
{
    GameRemoveBuildingsInRange(model, x, y, z, radius);
    g_buildingRemovalRecords[g_buildingRemovalCount].model = model;
    g_buildingRemovalRecords[g_buildingRemovalCount].x = x;
    g_buildingRemovalRecords[g_buildingRemovalCount].y = y;
    g_buildingRemovalRecords[g_buildingRemovalCount].z = z;
    g_buildingRemovalRecords[g_buildingRemovalCount].radius = radius;
    g_buildingRemovalCount++;
}
