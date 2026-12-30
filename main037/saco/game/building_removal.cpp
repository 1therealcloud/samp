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
BuildingRemovalRecord BuildingRemovalRecords[1000] = {0};
// 0x0018dc18
int iBuildingRemovalCount = 0;

// 0x0009ca80
void GameHideObjectEntity(ENTITY_TYPE* entity)
{
    entity->byteInterior = 1;
    entity->vecPosition.Z -= 2000.0f;
    MATRIX4X4* matrix = entity->mat;
    if (matrix)
        matrix->pos.Z -= 2000.0f;
}

// 0x0009cab0
void GameHideBuildingEntity(ENTITY_TYPE* entity)
{
    if (!entity)
        return;
    entity->byteInterior = 1;
    entity->vecPosition.Z -= 2000.0f;
    MATRIX4X4* matrix = entity->mat;
    if (matrix)
        matrix->pos.Z -= 2000.0f;
}

// 0x0009cae0
BOOL GameShouldSuppressMarker(int model, float x, float y, float z)
{
    for (int i = 0; i != iBuildingRemovalCount; i++)
    {
        if (BuildingRemovalRecords[i].model == -1 || model == BuildingRemovalRecords[i].model)
        {
            if (DistanceBetweenPoints(x, y, z, BuildingRemovalRecords[i].x, BuildingRemovalRecords[i].y, BuildingRemovalRecords[i].z) <= BuildingRemovalRecords[i].radius)
                return TRUE;
        }
    }
    return FALSE;
}

// 0x0009cb50
void GameRemoveLodBuildings(float x, float y, float z, float radius)
{
    int count = *(int*)0xc73f98;
    short* record = (short*)0xc73fa0;
    for (int i = 0; i < count; i++, record += 9)
    {
        if (DistanceBetweenPoints(record[0] * 0.25f, record[1] * 0.25f, record[2] * 0.25f, x, y, z) < radius)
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
        ENTITY_TYPE* entity = (ENTITY_TYPE*)(pool + i * GAME_BUILDING_SIZE);
        DWORD vtable = entity->vtable;
        if (vtable && vtable != 0x863c40 && (entity->nModelIndex == model || model == -1))
        {
            MATRIX4X4* matrix = entity->mat;
            float distance;
            if (matrix)
                distance = DistanceBetweenPoints(matrix->pos.X, matrix->pos.Y, matrix->pos.Z, x, y, z);
            else
                distance = DistanceBetweenPoints(entity->vecPosition.X, entity->vecPosition.Y, entity->vecPosition.Z, x, y, z);
            if (distance <= radius)
                GameHideBuildingEntity(entity);
        }
    }

    pool = (BYTE*)GamePoolDummyGetArray();
    for (i = 0; i < 4000; i++)
    {
        ENTITY_TYPE* entity = (ENTITY_TYPE*)(pool + i * GAME_BUILDING_SIZE);
        DWORD vtable = entity->vtable;
        if (vtable && vtable != 0x863c40 && (entity->nModelIndex == model || model == -1))
        {
            MATRIX4X4* matrix = entity->mat;
            float distance;
            if (matrix)
                distance = DistanceBetweenPoints(matrix->pos.X, matrix->pos.Y, matrix->pos.Z, x, y, z);
            else
                distance = DistanceBetweenPoints(entity->vecPosition.X, entity->vecPosition.Y, entity->vecPosition.Z, x, y, z);
            if (distance <= radius)
                GameHideBuildingEntity(entity);
        }
    }

    pool = (BYTE*)GamePoolObjectGetArray();
    for (i = 0; i < 3000; i++)
    {
        ENTITY_TYPE* entity = (ENTITY_TYPE*)(pool + i * GAME_OBJECT_SIZE);
        DWORD vtable = entity->vtable;
        if (vtable && vtable != 0x863c40 && (entity->nModelIndex == model || model == -1))
        {
            MATRIX4X4* matrix = entity->mat;
            float distance;
            if (matrix)
                distance = DistanceBetweenPoints(matrix->pos.X, matrix->pos.Y, matrix->pos.Z, x, y, z);
            else
                distance = DistanceBetweenPoints(entity->vecPosition.X, entity->vecPosition.Y, entity->vecPosition.Z, x, y, z);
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
        if (((ENTITY_TYPE*)cursor)->vtable && ((ENTITY_TYPE*)cursor)->vtable != 0x863c40)
            GameHideBuildingEntity((ENTITY_TYPE*)cursor);
    cursor = (BYTE*)GamePoolDummyGetArray();
    for (int count = 4000; count; --count, cursor += GAME_BUILDING_SIZE)
        if (((ENTITY_TYPE*)cursor)->vtable && ((ENTITY_TYPE*)cursor)->vtable != 0x863c40)
            GameHideBuildingEntity((ENTITY_TYPE*)cursor);
    cursor = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3000; count; --count, cursor += GAME_OBJECT_SIZE)
        if (((ENTITY_TYPE*)cursor)->vtable && ((ENTITY_TYPE*)cursor)->vtable != 0x863c40)
            GameHideObjectEntity((ENTITY_TYPE*)cursor);
    dwSuppressAllMarkers = 1;
}

// 0x000fce60
extern "C" void __cdecl _CIasin();

// 0x0009d210
void GameRemoveBuilding(int model, float x, float y, float z, float radius)
{
    GameRemoveBuildingsInRange(model, x, y, z, radius);
    BuildingRemovalRecords[iBuildingRemovalCount].model = model;
    BuildingRemovalRecords[iBuildingRemovalCount].x = x;
    BuildingRemovalRecords[iBuildingRemovalCount].y = y;
    BuildingRemovalRecords[iBuildingRemovalCount].z = z;
    BuildingRemovalRecords[iBuildingRemovalCount].radius = radius;
    iBuildingRemovalCount++;
}
