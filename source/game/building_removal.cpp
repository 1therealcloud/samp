#include "game/building_removal.h"

#include "game/hooks.h"
#include "game/util.h"

#include <stdint.h>

#include <math.h>
#include <string.h>


struct BuildingRemovalRecord
{
    int model;
    float x, y, z, radius;
};
static_assert(sizeof(BuildingRemovalRecord) == 20);

struct BuildingRemovalSnapshot
{
    BYTE valid;
    BYTE generation;
    BYTE area;
    BYTE reserved;
    float placementZ;
    float position[3];
};

struct BuildingRemovalPool
{
    uintptr_t address;
    int stride;
    int capacity;
    int snapshotOffset;
};

static const BuildingRemovalPool g_buildingRemovalPools[] = {
    {0x00b74498, 0x38, 20000, 0},
    {0x00b744a0, 0x38, 16000, 20000},
    {0x00b7449c, 0x19c, 3100, 36000},
};

static BuildingRemovalRecord g_buildingRemovalRecords[1000];
static const float g_buildingRemovalDrop = 2000.0f;
static const float g_buildingLodCoordinateScale = 0.25f;
static int g_buildingRemovalCount;
static BuildingRemovalSnapshot g_buildingSnapshots[39100];
static BYTE g_savedLodValid[1000];
static BYTE g_savedLodRecords[1000][12];

static int GameFindBuildingSnapshot(void* entity, BYTE* generation)
{
    uintptr_t address = (uintptr_t)entity;
    for (int i = 0; i < 3; ++i)
    {
        const BuildingRemovalPool& definition = g_buildingRemovalPools[i];
        BYTE* pool = *(BYTE**)definition.address;
        if (!pool)
            continue;

        BYTE* storage = *(BYTE**)pool;
        BYTE* states = *(BYTE**)(pool + 4);
        int capacity = *(int*)(pool + 8);
        if (!storage || !states || capacity <= 0 || capacity > definition.capacity)
            continue;

        uintptr_t base = (uintptr_t)storage;
        uintptr_t span = (uintptr_t)definition.stride * capacity;
        if (address < base || address - base >= span || (address - base) % definition.stride)
            continue;

        int slot = (int)((address - base) / definition.stride);
        *generation = states[slot];
        if (*generation & 0x80)
            return -1;
        return definition.snapshotOffset + slot;
    }
    return -1;
}

void GameHideObjectEntity(void* entity)
{
    BYTE* object = static_cast<BYTE*>(entity);
    if (!*(DWORD*)object || *(DWORD*)object == 0x863c40)
        return;

    BYTE generation;
    int index = GameFindBuildingSnapshot(entity, &generation);
    if (index < 0)
        return;

    BuildingRemovalSnapshot& saved = g_buildingSnapshots[index];
    if (saved.valid && saved.generation == generation)
        return;

    BYTE* matrix = *reinterpret_cast<BYTE**>(object + 0x14);
    float* position = reinterpret_cast<float*>(matrix ? matrix + 0x30 : object + 4);
    saved.generation = generation;
    saved.area = object[0x2f];
    saved.placementZ = *reinterpret_cast<float*>(object + 0x0c);
    memcpy(saved.position, position, sizeof(saved.position));
    saved.valid = 1;

    object[0x2f] = 1;
    *reinterpret_cast<float*>(object + 0x0c) -= g_buildingRemovalDrop;
    if (matrix)
        *reinterpret_cast<float*>(matrix + 0x38) -= g_buildingRemovalDrop;

    typedef void(__thiscall * UpdateEntityFn)(void*);
    reinterpret_cast<UpdateEntityFn>(0x446f90)(object);
    reinterpret_cast<UpdateEntityFn>(0x532b00)(object);
}

static void GameRemoveLodBuildings(float x, float y, float z, float radius)
{
    // GTA SA virtual addresses: count0x00c73f98, inline18-byte records0x00c73fa0.
    int count = *(int*)0xc73f98;
    if (count < 0)
        count = 0;
    if (count > 1000)
        count = 1000;
    BYTE* record = (BYTE*)0xc73fa0;
    for (int i = 0; i < count; i++, record += 18)
    {
        float px = (float)*(short*)record * g_buildingLodCoordinateScale;
        float py = (float)*(short*)(record + 2) * g_buildingLodCoordinateScale;
        float pz = (float)*(short*)(record + 4) * g_buildingLodCoordinateScale;
        if (GameDistanceBetweenPoints(px, py, pz, x, y, z) < radius)
        {
            if (!g_savedLodValid[i])
            {
                memcpy(g_savedLodRecords[i], record, sizeof(g_savedLodRecords[i]));
                g_savedLodValid[i] = 1;
            }
            memset(record, 0, sizeof(g_savedLodRecords[i]));
        }
    }
    *(DWORD*)0x00c73cc0 = 0;
}

static void GameRemoveBuildingsInRange(int model, float x, float y, float z, float radius)
{
    BYTE* pool = (BYTE*)GamePoolBuildingGetArray();
    GameRemoveLodBuildings(x, y, z, 500.0f);
    for (int kind = 0; kind < 3; kind++)
    {
        if (kind == 1)
            pool = (BYTE*)GamePoolDummyGetArray();
        else if (kind == 2)
            pool = (BYTE*)GamePoolObjectGetArray();
        int count = kind == 0 ? 20000 : kind == 1 ? 16000 : 3100;
        int stride = kind == 2 ? 0x19c : 0x38;
        for (int i = 0; i < count; i++, pool += stride)
        {
            DWORD vtable = *(DWORD*)pool;
            // GTA SA virtual address0x00863c40 identifies the skipped backend type.
            if (!vtable || vtable == 0x863c40)
                continue;
            if ((int)*(short*)(pool + 0x22) != model && model != -1)
                continue;
            BYTE* matrix = *(BYTE**)(pool + 0x14);
            float* point = (float*)(matrix ? matrix + 0x30 : pool + 4);
            if (GameDistanceBetweenPoints(point[0], point[1], point[2], x, y, z) <= radius)
                GameHideObjectEntity(pool);
        }
    }
}

void GameRemoveBuilding(int model, float x, float y, float z, float radius)
{
    int count = g_buildingRemovalCount;
    if (count < 0 || count >= 1000)
        return;
    GameRemoveBuildingsInRange(model, x, y, z, radius);
    BuildingRemovalRecord* record = (BuildingRemovalRecord*)((BYTE*)g_buildingRemovalRecords + (DWORD)count * 20);
    record->model = model;
    memcpy(&record->x, &x, 4);
    memcpy(&record->y, &y, 4);
    memcpy(&record->z, &z, 4);
    memcpy(&record->radius, &radius, 4);
    g_buildingRemovalCount = (int)((DWORD)count + 1);
}
// Keep the accumulation order for radius-boundary comparisons.

float __stdcall GameDistanceBetweenPoints(float x, float y, float z, float otherX, float otherY, float otherZ)
{
    const float dx = x - otherX;
    const float dy = y - otherY;
    const float dz = z - otherZ;
    return (float)sqrt(dz * dz + dy * dy + dx * dx);
}

BOOL GameShouldSuppressMarker(int model, float x, float y, float z)
{
    if (g_hookSuppressAllMarkers)
        return TRUE;

    int count = g_buildingRemovalCount;
    if (count < 0)
        count = 0;
    if (count > 1000)
        count = 1000;

    for (int index = 0; index < count; ++index)
    {
        const BuildingRemovalRecord& entry = g_buildingRemovalRecords[index];
        if ((entry.model == -1 || entry.model == model) && GameDistanceBetweenPoints(x, y, z, entry.x, entry.y, entry.z) <= entry.radius)
            return TRUE;
    }
    return FALSE;
}

void GameRestoreBuildingRemovals()
{
    g_buildingRemovalCount = 0;
    g_hookSuppressAllMarkers = 0;

    for (int kind = 0; kind < 3; ++kind)
    {
        const BuildingRemovalPool& definition = g_buildingRemovalPools[kind];
        BYTE* pool = *(BYTE**)definition.address;
        if (!pool)
            continue;

        BYTE* storage = *(BYTE**)pool;
        BYTE* states = *(BYTE**)(pool + 4);
        int capacity = *(int*)(pool + 8);
        if (!storage || !states || capacity <= 0 || capacity > definition.capacity)
            continue;

        for (int slot = 0; slot < capacity; ++slot)
        {
            BuildingRemovalSnapshot& saved = g_buildingSnapshots[definition.snapshotOffset + slot];
            if (!saved.valid || (states[slot] & 0x80) || states[slot] != saved.generation)
                continue;

            BYTE* entity = storage + definition.stride * slot;
            entity[0x2f] = saved.area;
            *reinterpret_cast<float*>(entity + 0x0c) = saved.placementZ;
            BYTE* matrix = *reinterpret_cast<BYTE**>(entity + 0x14);
            memcpy(matrix ? matrix + 0x30 : entity + 4, saved.position, sizeof(saved.position));

            typedef void(__thiscall * UpdateEntityFn)(void*);
            reinterpret_cast<UpdateEntityFn>(0x446f90)(entity);
            reinterpret_cast<UpdateEntityFn>(0x532b00)(entity);
        }
    }
    memset(g_buildingSnapshots, 0, sizeof(g_buildingSnapshots));

    int count = *(int*)0x00c73f98;
    if (count < 0)
        count = 0;
    if (count > 1000)
        count = 1000;
    BYTE* records = (BYTE*)0x00c73fa0;
    static const BYTE zeroes[12] = {};
    for (int i = 0; i < count; ++i)
        if (g_savedLodValid[i] && !memcmp(records + i * 18, zeroes, sizeof(zeroes)))
            memcpy(records + i * 18, g_savedLodRecords[i], sizeof(g_savedLodRecords[i]));
    memset(g_savedLodValid, 0, sizeof(g_savedLodValid));
    *(DWORD*)0x00c73cc0 = 0;
}

void GameHideAllWorldEntities()
{
    BYTE* cursor = (BYTE*)GamePoolBuildingGetArray();
    for (int count = 20000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideObjectEntity(cursor);
    cursor = (BYTE*)GamePoolDummyGetArray();
    for (int count = 16000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideObjectEntity(cursor);
    cursor = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3100; count; --count, cursor += 412)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideObjectEntity(cursor);
    g_hookSuppressAllMarkers = 1;
}
