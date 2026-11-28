#ifndef SAMP_GAME_BUILDING_REMOVAL_H
#define SAMP_GAME_BUILDING_REMOVAL_H

void GameHideObjectEntity(void* entity);

void GameRemoveBuilding(int model, float x, float y, float z, float radius);

float __stdcall GameDistanceBetweenPoints(float x, float y, float z, float otherX, float otherY, float otherZ);

BOOL GameShouldSuppressMarker(int model, float x, float y, float z);

void GameRestoreBuildingRemovals();

void GameHideAllWorldEntities();

#endif
