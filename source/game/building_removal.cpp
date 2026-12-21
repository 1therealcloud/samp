#include "main.h"
#include "game/building_removal.h"

#include "game/debug.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/util.h"
#include "gui/gui.h"

#include <stdio.h>
#include <string.h>

#if defined(MATCHING)
#include <math.h>
#if defined(MATCHING)
// asm takes these by address
#undef g_aimVectorHalfPi
extern const double g_aimVectorHalfPi;
#undef g_pedParachuteOne
extern const double g_pedParachuteOne;
#undef g_pedParachuteZero
extern const double g_pedParachuteZero;
#endif
#if defined(MATCHING)
// asm takes the address of the pooled "w" the rpc id shares
#undef g_renderMapClickRpc
#pragma comment(linker, "/alternatename:?g_renderMapClickRpc@@3HB=??_C@_01NOFIACDB@w?$AA@")
#endif
#endif
#if defined(MATCHING)
#define g_debugAllBuildingsFilename "c:\\0\\AllBuildingsLC2SA_1_raw_nolod_noint.txt"
#endif
// 0x00188df8
BuildingRemovalRecord g_buildingRemovalRecords[1000] = {0};
// 0x0018dc18
int g_buildingRemovalCount = 0;

// 0x0009ca80
void GameHideObjectEntity(void* entity)
{
    BYTE* object = (BYTE*)entity;
    object[0x2f] = 1;
    *(float*)(object + 0xc) -= 2000.0f;
    BYTE* matrix = *(BYTE**)(object + 0x14);
    if (matrix)
        *(float*)(matrix + 0x38) -= 2000.0f;
#if defined(MATCHING)
    // the original emits the double abs inline at the head of this object
    if (sizeof(int) == 0)
        abs(0.0);
#endif
}

// 0x0009cab0
void GameHideBuildingEntity(void* entity)
{
    BYTE* building = (BYTE*)entity;
    if (!building)
        return;
    building[0x2f] = 1;
    *(float*)(building + 0xc) -= 2000.0f;
    BYTE* matrix = *(BYTE**)(building + 0x14);
    if (matrix)
        *(float*)(matrix + 0x38) -= 2000.0f;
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
        BYTE* entity = pool + i * 0x38;
        DWORD vtable = *(DWORD*)entity;
        // GTA SA virtual address: skipped backend type
        if (vtable && vtable != 0x863c40 && (*(short*)(entity + 0x22) == model || model == -1))
        {
            BYTE* matrix = *(BYTE**)(entity + 0x14);
            float distance;
            if (matrix)
                distance = GameDistanceBetweenPoints(*(float*)(matrix + 0x30), *(float*)(matrix + 0x34), *(float*)(matrix + 0x38), x, y, z);
            else
                distance = GameDistanceBetweenPoints(*(float*)(entity + 4), *(float*)(entity + 8), *(float*)(entity + 0xc), x, y, z);
            if (distance <= radius)
                GameHideBuildingEntity(entity);
        }
    }

    pool = (BYTE*)GamePoolDummyGetArray();
    for (i = 0; i < 16000; i++)
    {
        BYTE* entity = pool + i * 0x38;
        DWORD vtable = *(DWORD*)entity;
        // GTA SA virtual address: skipped backend type
        if (vtable && vtable != 0x863c40 && (*(short*)(entity + 0x22) == model || model == -1))
        {
            BYTE* matrix = *(BYTE**)(entity + 0x14);
            float distance;
            if (matrix)
                distance = GameDistanceBetweenPoints(*(float*)(matrix + 0x30), *(float*)(matrix + 0x34), *(float*)(matrix + 0x38), x, y, z);
            else
                distance = GameDistanceBetweenPoints(*(float*)(entity + 4), *(float*)(entity + 8), *(float*)(entity + 0xc), x, y, z);
            if (distance <= radius)
                GameHideBuildingEntity(entity);
        }
    }

    pool = (BYTE*)GamePoolObjectGetArray();
    for (i = 0; i < 3100; i++)
    {
        BYTE* entity = pool + i * 0x19c;
        DWORD vtable = *(DWORD*)entity;
        // GTA SA virtual address: skipped backend type
        if (vtable && vtable != 0x863c40 && (*(short*)(entity + 0x22) == model || model == -1))
        {
            BYTE* matrix = *(BYTE**)(entity + 0x14);
            float distance;
            if (matrix)
                distance = GameDistanceBetweenPoints(*(float*)(matrix + 0x30), *(float*)(matrix + 0x34), *(float*)(matrix + 0x38), x, y, z);
            else
                distance = GameDistanceBetweenPoints(*(float*)(entity + 4), *(float*)(entity + 8), *(float*)(entity + 0xc), x, y, z);
            if (distance <= radius)
                GameHideObjectEntity(entity);
        }
    }
}
// 0x0009cdd0
void GameHideAllWorldEntities()
{
    BYTE* cursor = (BYTE*)GamePoolBuildingGetArray();
    for (int count = 20000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideBuildingEntity(cursor);
    cursor = (BYTE*)GamePoolDummyGetArray();
    for (int count = 16000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideBuildingEntity(cursor);
    cursor = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3100; count; --count, cursor += 412)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideObjectEntity(cursor);
    g_hookSuppressAllMarkers = 1;
}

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

// CRT helper uses x87 ST0 for its argument/result, rather than a C stack argument.
// 0x000fce60
extern "C" void __cdecl _CIasin();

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
#pragma comment(linker, "/alternatename:_real_bff0000000000000=__real@bff0000000000000")
extern "C" const double real_bff0000000000000;
#endif
extern "C" const float real_42652ee0;
#pragma comment(linker, "/alternatename:_real_42652ee0=__real@42652ee0")
// 0x0009d100
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) int GameDebugWritePlacementRecord(const GameDebugPlacementRecord* record)
{
#if defined(MATCHING)
    static const char g_debugPlacementFormat[] = "%d,%.7f,%.7f,%.7f,%.5f,%.5f,%.5f,%.2f,%u,%X\n";
    static const char g_debugPlacementFilename[] = "c:\\0\\lc2sa_LoadObjectInstance_1_noipllods_Zonly_Q2E.txt";
#endif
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
