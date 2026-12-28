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
void GameHideObjectEntity(ENTITY_TYPE* entity)
{
    entity->interior = 1;
    entity->position.z -= 2000.0f;
    MATRIX4X4* matrix = entity->matrix;
    if (matrix)
        matrix->position.z -= 2000.0f;
}

// 0x0009cab0
void GameHideBuildingEntity(ENTITY_TYPE* entity)
{
    if (!entity)
        return;
    entity->interior = 1;
    entity->position.z -= 2000.0f;
    MATRIX4X4* matrix = entity->matrix;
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
            if (DistanceBetweenPoints(x, y, z, g_buildingRemovalRecords[i].x, g_buildingRemovalRecords[i].y, g_buildingRemovalRecords[i].z) <= g_buildingRemovalRecords[i].radius)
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
        // GTA SA virtual address: skipped backend type
        if (vtable && vtable != 0x863c40 && (entity->model == model || model == -1))
        {
            MATRIX4X4* matrix = entity->matrix;
            float distance;
            if (matrix)
                distance = DistanceBetweenPoints(matrix->position.x, matrix->position.y, matrix->position.z, x, y, z);
            else
                distance = DistanceBetweenPoints(entity->position.x, entity->position.y, entity->position.z, x, y, z);
            if (distance <= radius)
                GameHideBuildingEntity(entity);
        }
    }

    pool = (BYTE*)GamePoolDummyGetArray();
    for (i = 0; i < 16000; i++)
    {
        ENTITY_TYPE* entity = (ENTITY_TYPE*)(pool + i * GAME_BUILDING_SIZE);
        DWORD vtable = entity->vtable;
        // GTA SA virtual address: skipped backend type
        if (vtable && vtable != 0x863c40 && (entity->model == model || model == -1))
        {
            MATRIX4X4* matrix = entity->matrix;
            float distance;
            if (matrix)
                distance = DistanceBetweenPoints(matrix->position.x, matrix->position.y, matrix->position.z, x, y, z);
            else
                distance = DistanceBetweenPoints(entity->position.x, entity->position.y, entity->position.z, x, y, z);
            if (distance <= radius)
                GameHideBuildingEntity(entity);
        }
    }

    pool = (BYTE*)GamePoolObjectGetArray();
    for (i = 0; i < 3100; i++)
    {
        ENTITY_TYPE* entity = (ENTITY_TYPE*)(pool + i * GAME_OBJECT_SIZE);
        DWORD vtable = entity->vtable;
        // GTA SA virtual address: skipped backend type
        if (vtable && vtable != 0x863c40 && (entity->model == model || model == -1))
        {
            MATRIX4X4* matrix = entity->matrix;
            float distance;
            if (matrix)
                distance = DistanceBetweenPoints(matrix->position.x, matrix->position.y, matrix->position.z, x, y, z);
            else
                distance = DistanceBetweenPoints(entity->position.x, entity->position.y, entity->position.z, x, y, z);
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
    for (int count = 16000; count; --count, cursor += GAME_BUILDING_SIZE)
        if (((ENTITY_TYPE*)cursor)->vtable && ((ENTITY_TYPE*)cursor)->vtable != 0x863c40)
            GameHideBuildingEntity((ENTITY_TYPE*)cursor);
    cursor = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3100; count; --count, cursor += GAME_OBJECT_SIZE)
        if (((ENTITY_TYPE*)cursor)->vtable && ((ENTITY_TYPE*)cursor)->vtable != 0x863c40)
            GameHideObjectEntity((ENTITY_TYPE*)cursor);
    g_hookSuppressAllMarkers = 1;
}

// 0x0009ce60
void GameDebugWriteEntityPlacement(ENTITY_TYPE* entity, FILE* file)
{
    if (!entity)
        return;
    float heading;
    VECTOR position;
    if (entity->matrix)
    {
        heading = (float)atan2(-entity->matrix->up.x, entity->matrix->up.y) * 57.295776f;
        if (heading < 0.0f)
            heading += 360.0f;
        else if (heading >= 360.0f)
            heading -= 360.0f;
        position.x = entity->matrix->position.x;
        position.y = entity->matrix->position.y;
        position.z = entity->matrix->position.z;
    }
    else
    {
        heading = entity->heading * 57.295776f;
        position.x = entity->position.x;
        position.y = entity->position.y;
        position.z = entity->position.z;
    }
    float distance = GameGetModelDrawDistance(GameGetModelInfo(entity->model));
    if (distance <= 299.0f && position.z < 500.0f)
        fprintf(file, "%u,%.5f,%.5f,%.5f,0.0,0.0,%.5f,%.5f\n", (int)entity->model, position.x, position.y, position.z, heading, distance);
}

// CRT helper uses x87 ST0 for its argument/result, rather than a C stack argument.
// 0x000fce60
extern "C" void __cdecl _CIasin();

// 0x0009cf80
void GameDebugExportWorldPlacements()
{
    FILE* file = fopen("c:\\0\\AllBuildingsLC2SA_1_raw_nolod_noint.txt", "w");
    if (!file)
        return;
    BYTE* cursor = (BYTE*)GamePoolBuildingGetArray();
    for (int count = 20000; count; --count, cursor += GAME_BUILDING_SIZE)
        if (((ENTITY_TYPE*)cursor)->vtable && ((ENTITY_TYPE*)cursor)->vtable != 0x863c40)
            GameDebugWriteEntityPlacement((ENTITY_TYPE*)cursor, file);
    cursor = (BYTE*)GamePoolDummyGetArray();
    for (int count = 16000; count; --count, cursor += GAME_BUILDING_SIZE)
        if (((ENTITY_TYPE*)cursor)->vtable && ((ENTITY_TYPE*)cursor)->vtable != 0x863c40)
            GameDebugWriteEntityPlacement((ENTITY_TYPE*)cursor, file);
    cursor = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3100; count; --count, cursor += GAME_OBJECT_SIZE)
        if (((ENTITY_TYPE*)cursor)->vtable && ((ENTITY_TYPE*)cursor)->vtable != 0x863c40)
            GameDebugWriteEntityPlacement((ENTITY_TYPE*)cursor, file);
    fclose(file);
}

// Native scalar x,y,z,w inputs; double output order and x87 spill boundaries matter.
// 0x0009d040
void GameQuaternionDoubleToEuler(double x, double y, double z, double w, double* roll, double* pitch, double* yaw)
{
    double yy = y * y;
    *roll = atan2(2.0 * (y * z + x * w), 1.0 - 2.0 * (x * x + yy));
    double sinp = 2.0 * (y * w - x * z);
    if (abs(sinp) >= 1.0)
        *pitch = sin(sinp) * 1.5707963705062866;
    else
        *pitch = asin(sinp);
    *yaw = atan2(2.0 * (x * y + z * w), 1.0 - 2.0 * (z * z + yy));
}

// 0x0009d100
int GameDebugWritePlacementRecord(const GameDebugPlacementRecord* record)
{
    if (!g_debugPlacementFile)
    {
        g_debugPlacementFile = fopen("c:\\0\\lc2sa_LoadObjectInstance_1_noipllods_Zonly_Q2E.txt", "w");
        if (!g_debugPlacementFile)
            return 0;
    }
    double roll, pitch, yaw;
    struct
    {
        double x, y, z, w;
    } qd;
    qd.x = record->qx;
    qd.y = record->qy;
    qd.z = record->qz;
    qd.w = record->qw;
    GameQuaternionDoubleToEuler(qd.x, qd.y, qd.z, qd.w, &roll, &pitch, &yaw);
    VECTOR rot;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = (float)(yaw * -1.0);
    float distance = GameGetModelDrawDistance(GameGetModelInfo(record->model));
    WORD flags = GameGetModelFlagsWord(record->model);
    int nonnegative = 0;
    if (record->raw24 >= 0)
        nonnegative = 1;
    float angle = rot.z * 57.2957763671875f;
    fprintf(g_debugPlacementFile, "%d,%.7f,%.7f,%.7f,%.5f,%.5f,%.5f,%.2f,%u,%X\n", record->model, record->x, record->y, record->z,
            rot.x, rot.y, angle, distance, nonnegative, flags);
    return 0;
}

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
