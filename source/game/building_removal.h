#ifndef SAMP_GAME_BUILDING_REMOVAL_H
#define SAMP_GAME_BUILDING_REMOVAL_H
#include <windows.h>

#include <static_assert.h>

struct BuildingRemovalRecord
{
    int model;
    float x, y, z, radius;
};
STATIC_ASSERT(sizeof(BuildingRemovalRecord) == 20);
// 0x0009ca80
void GameHideObjectEntity(ENTITY_TYPE* entity);
// 0x0009cab0
void GameHideBuildingEntity(ENTITY_TYPE* entity);
// 0x0009cb50
void GameRemoveLodBuildings(float x, float y, float z, float radius);
// 0x0009cc10
void GameRemoveBuildingsInRange(int model, float x, float y, float z, float radius);
// 0x0009d210
void GameRemoveBuilding(int model, float x, float y, float z, float radius);
// no bounds check on the 1000 records
// 0x00188df8
extern BuildingRemovalRecord g_buildingRemovalRecords[1000];
// 0x0018dc18
extern int g_buildingRemovalCount;
// 0x0009cae0
BOOL GameShouldSuppressMarker(int model, float x, float y, float z);
#endif

// 0x0009cdd0
void GameHideAllWorldEntities();
