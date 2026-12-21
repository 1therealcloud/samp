#if defined(MATCHING)
#define MATCHING_NO_NETWORK_IDS
#endif
#include "game/util.h"

#include "game/custommodels.h"
#include "game/debug.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/modelfile.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "gui/chatwindow.h"
#include "main.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <d3dx9math.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <static_assert.h>
#if defined(MATCHING)
// asm takes these by address
#undef g_aimVectorHalfPi
extern const double g_aimVectorHalfPi;
#undef g_dialogLineScale
extern const float g_dialogLineScale;
#undef g_entityRadiansToDegrees
extern const float g_entityRadiansToDegrees;
#undef g_objectScaleLowerBound
extern const float g_objectScaleLowerBound;
#undef g_quaternionMatrixOne
extern const float g_quaternionMatrixOne;
#undef g_textDrawHalf
extern const float g_textDrawHalf;
#endif

extern "C" void __cdecl _CIasin();

extern const float g_quaternionMatrixOne;
#if !defined(MATCHING)
// 0x001181a8
const float g_quaternionMatrixTwo = 2.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_quaternionMatrixTwo@@3MB=__real@40000000")
#define g_quaternionMatrixTwo (2.0f)
#endif
#if !defined(MATCHING)
// 0x0011d7c8
const float g_quaternionEulerNegativeTwo = -2.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_quaternionEulerNegativeTwo@@3MB=__real@c0000000")
#define g_quaternionEulerNegativeTwo (-2.0f)
#endif
extern const double g_aimVectorHalfPi;
#if !defined(MATCHING)
// 0x0011f3cc
const char g_rwMaterialNullText[] = "Material Index: %d Texture: NULL";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_rwMaterialNullText@@3QBDB=??_C@_0CB@HEPJFPLB@Material?5Index?3?5?$CFd?5Texture?3?5NULL@")
#define g_rwMaterialNullText "Material Index: %d Texture: NULL"
#endif
#if !defined(MATCHING)
// 0x0011f3f0
const char g_rwMaterialNameText[] = "Material Index: %d TextureName: %s";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_rwMaterialNameText@@3QBDB=??_C@_0CD@IJKLCAIJ@Material?5Index?3?5?$CFd?5TextureName?3?5@")
#define g_rwMaterialNameText "Material Index: %d TextureName: %s"
#endif
#if !defined(MATCHING)
// 0x0011f414
const char g_rwMaterialCountText[] = "NumMaterials = %d";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_rwMaterialCountText@@3QBDB=??_C@_0BC@CNJGAHOE@NumMaterials?5?$DN?5?$CFd?$AA@")
#define g_rwMaterialCountText "NumMaterials = %d"
#endif
#if !defined(MATCHING)
// 0x0011f588
const float g_quaternionOppositeThreshold = 0.0001f;
#else
// the original only has the pooled literal
#endif
#if !defined(MATCHING)
#if !defined(MATCHING)
// 0x0011f58c
const float g_headingInverseHalfTurn = 0.0055555556900799274f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_headingInverseHalfTurn@@3MB=__real@3bb60b61")
#define g_headingInverseHalfTurn (0.0055555556900799274f)
#endif
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_headingInverseHalfTurn@@3MB=__real@3bb60b61")
#define g_headingInverseHalfTurn (0.0055555556900799274f)
#endif
#if !defined(MATCHING)
#if !defined(MATCHING)
// 0x0011f590
const float g_headingPi = 3.1415927410125732f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_headingPi@@3MB=__real@40490fdb")
#define g_headingPi (3.1415927410125732f)
#endif
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_headingPi@@3MB=__real@40490fdb")
#define g_headingPi (3.1415927410125732f)
#endif

#define g_debugRasterSource (*(void**)(g_entityCollisionScratch + 0x1028))
#define g_debugRasterResult (*(void**)(g_entityCollisionScratch + 0x102c))
#define g_debugRasterAlternate (*(void**)(g_entityCollisionScratch + 0x1030))
#define SCENE_SOURCE_RASTER (*(void**)(g_entityCollisionScratch + 0x1028))
#define SCENE_COLOR_RASTER (*(void**)(g_entityCollisionScratch + 0x1030))
#define SCENE_DEPTH_RASTER (*(void**)(g_entityCollisionScratch + 0x1034))

// Selected static CRT helper, not a recovered SA-MP implementation.
// 0x000fd048
extern "C" double __cdecl _copysign(double magnitude, double sign);


// 0x002abe40
// 0x002abe44
// 0x002abe48

STATIC_ASSERT(sizeof(CVector) == sizeof(D3DXVECTOR3));
STATIC_ASSERT(offsetof(CVector, x) == offsetof(D3DXVECTOR3, x));
STATIC_ASSERT(offsetof(CVector, y) == offsetof(D3DXVECTOR3, y));
STATIC_ASSERT(offsetof(CVector, z) == offsetof(D3DXVECTOR3, z));

#if !defined(MATCHING)
#if !defined(MATCHING)
// 0x001181c4
extern const float g_objectRotationFactor = 10.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectRotationFactor@@3MB=__real@41200000")
#define g_objectRotationFactor (10.0f)
#endif
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectRotationFactor@@3MB=__real@41200000")
#define g_objectRotationFactor (10.0f)
#endif
#if !defined(MATCHING)
#if !defined(MATCHING)
// 0x0011f578
extern const float g_angleUpperBound = 180.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_angleUpperBound@@3MB=__real@43340000")
#define g_angleUpperBound (180.0f)
#endif
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_angleUpperBound@@3MB=__real@43340000")
#define g_angleUpperBound (180.0f)
#endif
#if !defined(MATCHING)
// 0x0011f574
extern const float g_angleLowerBound = -180.0f;
#else
// the original only has the pooled literal
#endif
#if !defined(MATCHING)
#if !defined(MATCHING)
// 0x001181b4
extern const float g_anglePeriod = 360.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_anglePeriod@@3MB=__real@43b40000")
#define g_anglePeriod (360.0f)
#endif
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_anglePeriod@@3MB=__real@43b40000")
#define g_anglePeriod (360.0f)
#endif
#if !defined(MATCHING)
#if !defined(MATCHING)
// 0x001179b0
extern const float g_objectScaleLowerBound = 0.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectScaleLowerBound@@3MB=__real@00000000")
#define g_objectScaleLowerBound (0.0f)
#endif
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectScaleLowerBound@@3MB=__real@00000000")
#define g_objectScaleLowerBound (0.0f)
#endif
#if !defined(MATCHING)
// 0x001553d8
const CVector g_rwRotationAxes[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
#endif

// 0x001553d4
GameRwPointTransformBackend g_rwPointTransformBackend = (GameRwPointTransformBackend)0x7edd90;
#if defined(MATCHING)
// 0x001553d8
CVector g_rwRotationAxes[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
#endif
// 0x001553fc
GameRwAxisRotateBackend g_rwAxisRotateBackend = (GameRwAxisRotateBackend)0x7f1fd0;
// 0x00155400
void** g_rwSceneCameraSlot = (void**)0xc1703c;
// 0x002a9a40
int g_rwImageHeight = 0;
// 0x002a9a44
int g_gameVehicleModel = 0;
// 0x002a9a48
DWORD g_gameLinkedVehicle = 0;
// 0x002a9a4c
float g_gameVehicleDistanceSquared = 0;
// 0x002a9a50
DWORD g_gamePlayerFlags[210] = {0};
// 0x002a9d98
DWORD g_gamePlayerTableUnknown2A9D98[2] = {0};
// 0x002a9da0
DWORD g_gameLocalPedMatrix = 0;
// 0x002a9da4
DWORD g_gameVehicleMatrix = 0;
// 0x002a9da8
void* g_gamePlayerPeds[210] = {0};
// 0x002aa0f0
BYTE g_gamePlayerControllerState[210][16] = {0};
// 0x002aae10
void* g_rwImageScratch = 0;
// 0x002aae14
float g_rwQueryAngle = 0;
// 0x002aae18
BYTE g_entityCollisionScratch[0x1040] = {0};

#pragma bss_seg(".pstate$h")
#pragma bss_seg()

#if !defined(MATCHING)
#if !defined(MATCHING)
// 0x001181ac
extern const float g_objectMutationStep = 0.1f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectMutationStep@@3MB=__real@3dcccccd")
#define g_objectMutationStep (0.1f)
#endif
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectMutationStep@@3MB=__real@3dcccccd")
#define g_objectMutationStep (0.1f)
#endif
#if !defined(MATCHING)
#if !defined(MATCHING)
// 0x001181b0
extern const float g_objectTurnVelocityScale = 0.01f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectTurnVelocityScale@@3MB=__real@3c23d70a")
#define g_objectTurnVelocityScale (0.01f)
#endif
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectTurnVelocityScale@@3MB=__real@3c23d70a")
#define g_objectTurnVelocityScale (0.01f)
#endif
#if defined(MATCHING)
// asm takes these by address
#pragma comment(linker, "/alternatename:?g_quaternionMatrixTwoAsm@@3MB=__real@40000000")
extern const float g_quaternionMatrixTwoAsm;
#pragma comment(linker, "/alternatename:?g_angleUpperBoundAsm@@3MB=__real@43340000")
extern const float g_angleUpperBoundAsm;
#pragma comment(linker, "/alternatename:?g_angleUpperBoundAsm@@3MB=__real@43340000")
extern const float g_angleUpperBoundAsm;
#pragma comment(linker, "/alternatename:?g_anglePeriodAsm@@3MB=__real@43b40000")
extern const float g_anglePeriodAsm;
#pragma comment(linker, "/alternatename:?g_anglePeriodAsm@@3MB=__real@43b40000")
extern const float g_anglePeriodAsm;
#pragma comment(linker, "/alternatename:?g_objectScaleLowerBoundAsm@@3MB=__real@00000000")
extern const float g_objectScaleLowerBoundAsm;
#pragma comment(linker, "/alternatename:?g_objectScaleLowerBoundAsm@@3MB=__real@00000000")
extern const float g_objectScaleLowerBoundAsm;
#else
#define g_quaternionMatrixTwoAsm g_quaternionMatrixTwo
#define g_angleUpperBoundAsm g_angleUpperBound
#define g_angleUpperBoundAsm g_angleUpperBound
#define g_anglePeriodAsm g_anglePeriod
#define g_anglePeriodAsm g_anglePeriod
#define g_objectScaleLowerBoundAsm g_objectScaleLowerBound
#define g_objectScaleLowerBoundAsm g_objectScaleLowerBound
#endif


// GTA SA virtual address: 0x0059C730, cdecl out/left/right, returns out in EAX.
#pragma warning(push)
#pragma warning(disable : 4035)
#pragma warning(pop)
// GTA SA virtual address: 0x0059C810, cdecl out/vector/matrix.
#pragma warning(push)
#pragma warning(disable : 4035)
#pragma warning(pop)

// GTA SA virtual address: 0x007EDDC0, fixed vector transform (no translation).
#pragma warning(push)
#pragma warning(disable : 4035)
#pragma warning(pop)

// The version-2 switch is sticky: other versions do not reset this pointer.
// GTA SA virtual addresses: initial 0x007EDD90, version-2 target 0x007EDDD0.
#pragma warning(push)
#pragma warning(disable : 4035)
#pragma warning(pop)

// GTA SA virtual address: 0x0056BA00. Native is a transparent tail bridge:
// preserve caller argument copies and the backend's raw AL return.
// 0x000b3710
__declspec(naked) BYTE GameProcessLineOfSightRaw(const CVector* origin, const CVector* target, void* colPoint, void** entity, DWORD buildings, DWORD vehicles, DWORD peds,
                                                 DWORD objects, DWORD dummies, DWORD seeThrough, DWORD cameraIgnore, DWORD shootThrough)
{
    // clang-format off
    __asm {
        mov eax,0x56ba00
        jmp eax
    }
    // clang-format on
}

// 0x000b3720
void __stdcall GameWorldAdd(void* entity)
{
    // GTA SA cdecl backend, one caller-popped pointer.
    // clang-format off
    __asm {
        push entity
        mov ebx,0x563220
        call ebx
        pop ebx
    }
    // clang-format on
}

// Native scans exactly 3100 records of 412 bytes, independent of pool metadata.
// Preserve the signed model-word comparison and the 863C40 vtable exclusion.
// GTA SA virtual address: object-pool pointer B7449C.
// 0x000b3740
void __stdcall GameWorldRemove(void* entity)
{
    // GTA SA cdecl backend, one caller-popped pointer.
    // clang-format off
    __asm {
        push entity
        mov ebx,0x563280
        call ebx
        pop ebx
    }
    // clang-format on
}

#if defined(MATCHING)
// 0x000b3760
void GameStub000b3760()
{
}
#endif

// 0x000b3770
__declspec(noinline) void* __stdcall GamePoolPedGetAt(int handle)
{
    void* result;
    // GTA SA thiscall backend. The pool goes in ECX and the handle on the stack.
    // clang-format off
    __asm {
        mov ebx,0xb74490
        mov ecx,[ebx]
        push handle
        mov ebx,0x404910
        call ebx
        mov result,eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual addresses: pool slot B74490, thiscall backend 4442D0.
// 0x000b37a0
int __stdcall GamePoolPedGetIndex(void* ped)
{
    int result;
    // clang-format off
    __asm {
        mov ebx,0xb74490
        mov ecx,dword ptr [ebx]
        push ped
        mov ebx,0x4442d0
        call ebx
        mov result,eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual addresses: pool slot B74494, thiscall backend 4048E0.
// 0x000b37d0
void* __stdcall GamePoolVehicleGetAt(int handle)
{
    void* result;
    // clang-format off
    __asm {
        mov ebx,0xb74494
        mov ecx,dword ptr [ebx]
        push handle
        mov ebx,0x4048e0
        call ebx
        mov result,eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual addresses: pool slot B74494, thiscall backend 424160.
// 0x000b3800
DWORD __stdcall GamePoolVehicleGetIndex(void* vehicle)
{
    DWORD result = 0;
    // clang-format off
    __asm {
        mov eax,0xb74494
        mov ecx,dword ptr [eax]
        push vehicle
        mov edx,0x424160
        call edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000b3830
void* __stdcall GamePoolObjectGetAt(int handle)
{
    void* result;
    // GTA SA object pool B7449C and lookup465040, native thiscall bridge.
    // clang-format off
    __asm {
        mov ebx,0xb7449c
        mov ecx,[ebx]
        push handle
        mov ebx,0x465040
        call ebx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000b3860
void* __stdcall GameFindLocalPed()
{
    return *(void**)0xb7cd98;
}

// GTA SA virtual pool-pointer address: 0x00B74498.
// 0x000b3870
void* GamePoolBuildingGetArray()
{
    void* array;
    // clang-format off
    __asm {
        mov eax,0xb74498
        mov edx,[eax]
        mov eax,[edx]
        mov array,eax
    }
    // clang-format on
    return array;
}

// GTA SA virtual pool-pointer address: 0x00B744A0.
// 0x000b3890
void* GamePoolDummyGetArray()
{
    void* array;
    // clang-format off
    __asm {
        mov eax,0xb744a0
        mov edx,[eax]
        mov eax,[edx]
        mov array,eax
    }
    // clang-format on
    return array;
}

// GTA SA virtual pool-pointer address: 0x00B7449C.
// 0x000b38b0
void* GamePoolObjectGetArray()
{
    void* array;
    // clang-format off
    __asm {
        mov eax,0xb7449c
        mov edx,[eax]
        mov eax,[edx]
        mov array,eax
    }
    // clang-format on
    return array;
}

#if defined(MATCHING)
// 0x000b38d0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) DWORD GameCountNonzeroPoolBytesB7449C()
{
    // clang-format off
    __asm {
        mov ecx, 0xb7449c
        mov edx, dword ptr [ecx]
        push esi
        mov esi, dword ptr [edx + 8]
        xor eax, eax
        xor ecx, ecx
        test esi, esi
        jle Lb38f3
        push ebx
    Lb38e4:
        mov bl, byte ptr [edx + ecx + 4]
        test bl, bl
        jbe Lb38ed
        inc eax
    Lb38ed:
        inc ecx
        cmp ecx, esi
        jl Lb38e4
        pop ebx
    Lb38f3:
        pop esi
        ret
    }
    // clang-format on
}
#else
// 0x000b38d0
DWORD GameCountNonzeroPoolBytesB7449C()
{
    // GTA SA virtual address: pool global. Bytes are inline at +4, not indirect.
    BYTE* pool = *(BYTE**)0xb7449c;
    int capacity = *(int*)(pool + 8);
    DWORD count = 0;
    for (int index = 0; index < capacity; ++index)
        if (pool[index + 4] > 0)
            ++count;
    return count;
}
#endif

#if defined(MATCHING)
// 0x000b3900
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) DWORD GameCountNonzeroPoolBytesC8800C()
{
    // clang-format off
    __asm {
        mov ecx, 0xc8800c
        mov edx, dword ptr [ecx]
        push esi
        mov esi, dword ptr [edx + 8]
        xor eax, eax
        xor ecx, ecx
        test esi, esi
        jle Lb3923
        push ebx
    Lb3914:
        mov bl, byte ptr [edx + ecx + 4]
        test bl, bl
        jbe Lb391d
        inc eax
    Lb391d:
        inc ecx
        cmp ecx, esi
        jl Lb3914
        pop ebx
    Lb3923:
        pop esi
        ret
    }
    // clang-format on
}
#else
// 0x000b3900
DWORD GameCountNonzeroPoolBytesC8800C()
{
    // GTA SA virtual address: pool global. Preserve the same raw inline-byte scan.
    BYTE* pool = *(BYTE**)0xc8800c;
    int capacity = *(int*)(pool + 8);
    DWORD count = 0;
    for (int index = 0; index < capacity; ++index)
        if (pool[index + 4] > 0)
            ++count;
    return count;
}
#endif

// Shared scratch views only; no independent global storage is introduced.
// RVAs 2ABE40, 2ABE48 and 2ABE4C.

#if defined(MATCHING)
// 0x000b3930
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) bool GamePoolHasObjectModel(int model)
{
    // clang-format off
    __asm {
        push ecx
        push esi
        mov eax, 0xb7449c
        mov edx, dword ptr [eax]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 4], eax
        mov eax, dword ptr [esp + 4]
        mov esi, dword ptr [esp + 0xc]
        xor edx, edx
        _emit 0x8d
        _emit 0xa4
        _emit 0x24
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00 // lea esp, [esp]
    Lb3950:
        test eax, eax
        je Lb396a
        mov ecx, dword ptr [eax]
        test ecx, ecx
        je Lb396a
        cmp ecx, 0x863c40
        je Lb396a
        movsx ecx, word ptr [eax + 0x22]
        cmp ecx, esi
        je Lb397d
    Lb396a:
        inc edx
        add eax, 0x19c
        cmp edx, 0xc1c
        jne Lb3950
        xor al, al
        pop esi
        pop ecx
        ret
    Lb397d:
        mov al, 1
        pop esi
        pop ecx
        ret
    }
    // clang-format on
}
#else
// 0x000b3930
bool GamePoolHasObjectModel(int model)
{
    DWORD address;
    // clang-format off
    __asm {
        mov eax, 0xb7449c
        mov edx, [eax]
        mov eax, [edx]
        mov address, eax
    }
    // clang-format on
    for (DWORD index = 0; index != 3100; ++index, address += 0x19c)
    {
        if (address && *(DWORD*)address && *(DWORD*)address != 0x863c40 && *(short*)(address + 0x22) == model)
            return true;
    }
    return false;
}
#endif

// GTA SA virtual address: 0x00403EC0; ECX is the opaque GTA entity.
// Native forwards the complete argument word; backend reads its low model WORD.
// 0x000b3990
void GameChangeBackendEntityModel(void* entity, DWORD model)
{
    // clang-format off
    __asm {
        push model
        mov ecx,entity
        mov edx,0x403ec0
        call edx
    }
    // clang-format on
}

// 0x000b39b0
BOOL __stdcall GameHasModelInfo(int model)
{
    return GameGetModelInfo(model) != 0;
}

// 0x000b39d0
BOOL __stdcall GameIsPedModel(int model)
{
    if (model >= 0 && model <= 30000)
    {
        void* info = GameGetModelInfo(model);
        // GTA SA virtual vtable address, not a samp.dll RVA.
        if (info && *(DWORD*)info == 0x85bdc0)
            return TRUE;
    }
    return FALSE;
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

// 0x000b3a20
int __stdcall GameGetWeaponModel(int weapon)
{
    switch (weapon)
    {
        case 1:
            return 331;
        case 2:
            return 333;
        case 3:
            return 334;
        case 4:
            return 335;
        case 5:
            return 336;
        case 6:
            return 337;
        case 7:
            return 338;
        case 8:
            return 339;
        case 9:
            return 341;
        case 10:
            return 321;
        case 11:
            return 322;
        case 12:
            return 323;
        case 13:
            return 324;
        case 14:
            return 325;
        case 15:
            return 326;
        case 16:
            return 342;
        case 17:
            return 343;
        case 18:
            return 344;
        case 22:
            return 346;
        case 23:
            return 347;
        case 24:
            return 348;
        case 25:
            return 349;
        case 26:
            return 350;
        case 27:
            return 351;
        case 28:
            return 352;
        case 29:
            return 353;
        case 30:
            return 355;
        case 31:
            return 356;
        case 32:
            return 372;
        case 33:
            return 357;
        case 34:
            return 358;
        case 35:
            return 359;
        case 36:
            return 360;
        case 37:
            return 361;
        case 38:
            return 362;
        case 39:
            return 363;
        case 40:
            return 364;
        case 41:
            return 365;
        case 42:
            return 366;
        case 43:
            return 367;
        case 44:
            return 368;
        case 45:
            return 369;
        case 46:
            return 371;
        default:
            return -1;
    }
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

// 0x000b3cf0
const char* GameGetTaskName(void* task)
{
    (void)task;
    return g_taskNoneName;
}

// 0x000b3d00
DWORD __cdecl GameReadPedModelTable28(int model)
{
    BOOL isPed = FALSE;
    if (model >= 0 && model <= 30000)
    {
        void* info = GameGetModelInfo(model);
        // GTA SA virtual address: ped model info vtable
        if (info && *(DWORD*)info == 0x85bdc0)
            isPed = TRUE;
    }
    if (!isPed)
        return 0;
    return *(DWORD*)(*(BYTE**)GameGetModelInfo(model) + 0x28);
}

// 0x000b3d40
DWORD __cdecl GameReadPedModelTable2c(int model)
{
    BOOL isPed = FALSE;
    if (model >= 0 && model <= 30000)
    {
        void* info = GameGetModelInfo(model);
        // GTA SA virtual address: ped model info vtable
        if (info && *(DWORD*)info == 0x85bdc0)
            isPed = TRUE;
    }
    if (!isPed)
        return 0;
    return *(DWORD*)(*(BYTE**)GameGetModelInfo(model) + 0x2c);
}

// 0x000b3d80
DWORD __cdecl GameReadPedModelTable24(int model)
{
    BOOL isPed = FALSE;
    if (model >= 0 && model <= 30000)
    {
        void* info = GameGetModelInfo(model);
        // GTA SA virtual address: ped model info vtable
        if (info && *(DWORD*)info == 0x85bdc0)
            isPed = TRUE;
    }
    if (!isPed)
        return 0;
    return *(DWORD*)(*(BYTE**)GameGetModelInfo(model) + 0x24);
}

// 0x000b3dc0
BOOL __stdcall GameIsBackendOnScreen(void* backend)
{
    // GTA SA virtual address: thiscall backend, raw EAX normalized to BOOL.
    int result = 0;
    // clang-format off
    __asm {
        mov ecx,backend
        mov edx,534540h
        call edx
        mov result,eax
    }
    // clang-format on
    return result != 0;
}

// 0x000b3df0
int __cdecl GameCameraSphereQuery(const void* sphere)
{
    int result = 0;
    DWORD target;
    void* camera = *(void**)0xc1703c;
    if (!camera)
        return 0;
    target = g_gameVersion == 1 ? 0x7ee2d0 : 0x7ee310;
    // clang-format off
    __asm {
        push sphere
        push camera
        mov edx, target
        call edx
        pop edx
        pop edx
        mov result, eax
    }
    // clang-format on
    return result;
}

#pragma warning(pop)

// 0x000b3e40
DWORD __stdcall GameTestCameraSphere(const CVector* centre, float radius)
{
    DWORD sphere[4];
    memcpy(sphere, centre, 12);
    memcpy(sphere + 3, &radius, 4);
    DWORD* spherePointer = sphere;
    DWORD result = 0;
    // GTA SA virtual address: current RenderWare camera pointer
    void* camera = *(void**)0xc1703c;
    if (!camera)
        return 0;
    DWORD target = g_gameVersion == 1 ? 0x7ee2d0 : 0x7ee310;
    // clang-format off
    __asm {
        push spherePointer
        push camera
        mov edx, target
        call edx
        pop edx
        pop edx
        mov result, eax
    }
    // clang-format on
    return result;
}

// Raw GTA driver interface, no complete ped/vtable allocation is inferred.
// 0x000b3eb0
void __stdcall GameRemoveDriverByState598(void* vehicle)
{
    if (!vehicle)
        return;
    void* driver;
    if (!*(void**)((BYTE*)vehicle + 0x460))
        return;
    DWORD state = *(DWORD*)(*(BYTE**)((BYTE*)vehicle + 0x460) + 0x598);
    if (!state || state == 1)
        return;
    driver = *(void**)((BYTE*)vehicle + 0x460);
    // clang-format off
    __asm {
        mov ecx,driver
        mov ebx,dword ptr [ecx]
        push 1
        call dword ptr [ebx]
    }
    // clang-format on
    *(void**)((BYTE*)vehicle + 0x460) = 0;
}

// 0x000b3f00
void GameInitializePlayerPedTables()
{
    memset(g_gamePlayerPeds, 0, sizeof(g_gamePlayerPeds));
    memset(g_gamePlayerControllerState, 0, sizeof(g_gamePlayerControllerState));
}

// 0x000b3f20
void __stdcall GameAssignPlayerPed(BYTE player, void* ped)
{
    g_gamePlayerPeds[player] = ped;
    memset(g_gamePlayerControllerState[player], 0, 16);
}

// Native byte index is unchecked;210..255 reaches the adjacent controller state.
// 0x000b3f50
void* __stdcall GameGetPlayerPedUnchecked(BYTE player)
{
    return g_gamePlayerPeds[player];
}

// 0x000b3f60
BYTE __stdcall GameFindPlayerPedIndex(void* ped)
{
    for (BYTE player = 0; player != 210; ++player)
        if (g_gamePlayerPeds[player] == ped)
            return player;
    return 0;
}

// 0x000b3f90
void __stdcall GameSetPlayerControllerWords(BYTE player, DWORD first, DWORD second, DWORD third, DWORD fourth)
{
    if (player < 210)
    {
        *(DWORD*)&g_gamePlayerControllerState[player][0] = first;
        *(DWORD*)&g_gamePlayerControllerState[player][4] = second;
        *(DWORD*)&g_gamePlayerControllerState[player][8] = third;
        *(DWORD*)&g_gamePlayerControllerState[player][12] = fourth;
    }
}

// 0x000b3fd0
BYTE* __stdcall GameGetPlayerControlFlags(BYTE player)
{
    return player < 210 ? g_gamePlayerControllerState[player] : 0;
}

// 0x000b3ff0
BYTE __stdcall GameFindPlayerIndexByClump(void* clump)
{
    BYTE player = 0;
    do
    {
        void* ped = g_gamePlayerPeds[player];
        if (ped)
        {
            void* object = *(void**)((BYTE*)ped + 0x18);
            if (object && object == clump)
                return player;
        }
        ++player;
    }
    while (player != 210);
    return 0;
}

// 0x000b4030
DWORD __stdcall GameGetAnimationGroupKey(int group, int animation)
{
    void* entry = 0;
    DWORD result = 0;
    // GTA SA virtual address: lookup returns an opaque association descriptor
    // clang-format off
    __asm {
        push animation
        push group
        mov edx, 0x4d3a60
        call edx
        mov entry, eax
        pop edx
        pop edx
    }
    // clang-format on
    if (entry)
    {
        // clang-format off
        __asm {
            mov edx, [eax+0x10]
            mov eax, [edx]
            mov result, eax
        }
        // clang-format on
    }
    return result;
}

// 0x000b4080
DWORD __stdcall GameAnimationKey(const char* name)
{
    DWORD result = 0;
    // clang-format off
    __asm {
        push name
        mov edx, 0x53cf30
        call edx
        mov result, eax
        pop edx
    }
    // clang-format on
    return result;
}

// Native byte index is unchecked, unlike the existing bounded flags getter.
// 0x000b40b0
DWORD __stdcall GameGetPlayerFlagsUnchecked(BYTE player)
{
    return g_gamePlayerFlags[player];
}

// 0x000b40c0
void __stdcall GameSetPlayerFlag(BYTE player, DWORD value)
{
    g_gamePlayerFlags[player] = value;
}

// 0x000b40e0
BOOL __stdcall GameIsObjectModelInfo(void* info)
{
    if (info)
    {
        // GTA SA vtable virtual addresses.
        DWORD table = *(DWORD*)info;
        if (table == 0x85bbf0 || table == 0x85bc30 || table == 0x85bc70 || table == 0x85bcb0 || table == 0x85bcf0)
            return TRUE;
    }
    return FALSE;
}

// Caller context/semantic object type is not established; raw first DWORD only.
// 0x000b4120
DWORD __stdcall GameReadBackendDword(const void* backend)
{
    return *(const DWORD*)backend;
}

// 0x000b4130
void __stdcall GameReplaceBackendVtable85BBF0(void* entity)
{
    // GTA SA virtual addresses: source and replacement vtables.
    if (entity && *(DWORD*)entity == 0x85bbf0)
        *(DWORD*)entity = 0x85bd30;
}

// These helpers receive an existing backend model-info pointer, not a model ID.
// 0x000b4150
void __stdcall GameSetModelDrawDistance(void* info, float distance)
{
    *(float*)((BYTE*)info + 0x18) = distance;
}

// 0x000b4160
float __stdcall GameGetModelDrawDistance(const void* info)
{
    return *(const float*)((const BYTE*)info + 0x18);
}

// 0x000b4170
BOOL __stdcall GameModelQueryB4170(int model)
{
    void* info = GameGetModelInfo(model);
    return info && (*(DWORD*)info + 0x14u) != 0;
}

// 0x000b41a0
DWORD __stdcall GameGetModelData1c(int model)
{
    void* info = GameGetModelInfo(model);
    DWORD result = 0;
    // clang-format off
    __asm {
        mov eax, info
        mov edx, [eax+0x1c]
        mov result, edx
    }
    // clang-format on
    return result;
}

// 0x000b41d0
void __stdcall GamePublishPedClump(int model, void* clump)
{
    void* info = GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx, info
        mov edx, clump
        mov [ecx+0x1c], edx
        push clump
        mov edx, [ecx]
        call dword ptr [edx+0x40]
    }
    // clang-format on
}

// Native writes +1C before invoking the backend virtual slot. Its meaning
// remains unresolved; preserve the unchecked model lookup and callee-pop call.
// 0x000b4200
void __stdcall GameSetModelRenderObjectCall3c(int model, void* object)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx,info
        mov edx,object
        mov dword ptr [ecx+0x1c],edx
        push object
        mov edx,dword ptr [ecx]
        call dword ptr [edx+0x3c]
    }
    // clang-format on
}

// GTA SA virtual address: 0x004C4BC0; ECX=model info, initPairedModel=0.
// 0x000b4230
void __stdcall GameSetModelCollision(int model, void* collision)
{
    void* info = GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx,info
        push 0
        push collision
        mov edx,0x4c4bc0
        call edx
    }
    // clang-format on
}

// 0x000b4260
void __stdcall GameSetModelTxd(int model, int index)
{
    void* info = GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov edx, info
        mov eax, index
        mov word ptr [edx+0xa], ax
    }
    // clang-format on
}

// Native zero-extends the WORD, including FFFF -> 65535; lookup failure -> -1.
// 0x000b4280
DWORD __stdcall GameGetModelTxdIndex(int model)
{
    DWORD result = 0xffffffff;
    void* info = GameGetModelInfo(model);
    if (info)
    {
        // clang-format off
        __asm {
            mov edx, info
            xor eax, eax
            mov ax, [edx+0xa]
            mov result, eax
        }
        // clang-format on
    }
    return result;
}

// 0x000b42c0
void GameWriteGlobal9689E0(DWORD value)
{
    *(DWORD*)0x9689e0 = value;
}

// No null check is present in either of the following native entries.
// 0x000b42d0
void* __stdcall GameGetModelCollision(int model)
{
    void* info = GameGetModelInfo(model);
    DWORD result = 0;
    // clang-format off
    __asm {
        mov eax, info
        mov edx, [eax+0x14]
        mov result, edx
    }
    // clang-format on
    return (void*)result;
}

// 0x000b4300
WORD __stdcall GameGetModelReferenceCount(int model)
{
    const void* info = GameGetModelInfo(model);
    DWORD result = 0;
    // Native reads the backend WORD without a null guard and returns raw AX.
    // clang-format off
    __asm {
        mov edx,info
        mov bx,word ptr [edx+8]
        mov word ptr result,bx
    }
    // clang-format on
    return (WORD)result;
}

// 0x000b4330
void __stdcall GameSetModelField8(int model, WORD value)
{
    void* info = GameGetModelInfo(model);
    if (info)
    {
        // clang-format off
        __asm {
            mov edx, info
            mov bx, value
            mov word ptr [edx+8], bx
        }
        // clang-format on
    }
}

// 0x000b4360
void GameReplaceBuildingPoolModels(int model, int replacement)
{
    CEntity temporary;
    DWORD cursor;
    // clang-format off
    __asm {
        mov ebx, 0xb74498
        mov eax, [ebx]
        mov ebx, [eax + 4]
        mov cursor, ebx
    }
    // clang-format on
    BYTE* entity = (BYTE*)cursor;
    for (int remaining = 0x36b0; remaining; --remaining, entity += 0x38)
    {
        if (entity && model == *(short*)(entity + 0x22))
        {
            temporary.m_pGameEntity = entity;
            temporary.Remove();
            temporary.SetModelIndex(replacement);
        }
    }
}

// GTA SA virtual address: 0x00410CE0; exact query semantics remain unresolved.
// Native forwards the input pointer plus a literal zero and returns raw AL.
// 0x000b43f0
BYTE GameQueryBackend410ce0(const void* data)
{
    BYTE result = 0;
    // clang-format off
    __asm {
        push 0
        push data
        mov edx, 0x410ce0
        call edx
        mov result, al
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

// 0x000b4410
BOOL __stdcall GameIsTrainVehicle(void* vehicle)
{
    if (vehicle)
    {
        g_gameVehicleModel = *(short*)((BYTE*)vehicle + 0x22);
        if (g_gameVehicleModel == 0x21a || g_gameVehicleModel == 0x23a || g_gameVehicleModel == 0x219 || g_gameVehicleModel == 0x239 || g_gameVehicleModel == 0x1c1)
            return TRUE;
    }
    return FALSE;
}

// 0x000b4460
BOOL __stdcall GameHasOccupiedLinkedVehicle(void* vehicle)
{
    if (!vehicle)
        return FALSE;
    BYTE* linked = *(BYTE**)((BYTE*)vehicle + 0x4c4);
    if (!linked)
        return FALSE;
    g_gameLinkedVehicle = (DWORD)linked;
    BYTE* driver = *(BYTE**)(linked + 0x460);
    return driver && (*(DWORD*)(driver + 0x46c) & 0x100) ? TRUE : FALSE;
}

// Returns the unspilled extended difference.
// 0x000b44a0
float GameSubtractFloats(float first, float second)
{
    return first - second;
}

// 0x000b44b0
float FloatOffset(float first, float second)
{
    if (first >= second)
        return first - second;
    return second - first;
}

// 0x000b44e0
__declspec(naked) float __cdecl GameNormalizeAngle(float angle)
{
#if defined(MATCHING)
#undef g_angleLowerBound
    static const float g_angleLowerBound = -180.0f;
#endif
    // clang-format off
    // Explicit x87 preserves the native extended ST0 result and unordered comparisons.
    __asm {
        fld dword ptr [esp+4]
        fcom g_angleUpperBoundAsm
        fnstsw ax
        test ah,41h
        jnz lower
        fsub g_anglePeriodAsm
    lower:
        fcom g_angleLowerBound
        fnstsw ax
        test ah,5
        jp done
        fadd g_anglePeriodAsm
    done:
        ret
    }
    // clang-format on
}

// dy squared plus dx squared, no intermediate float spill.
// 0x000b4510
float __stdcall GameSquaredDistance2D(float x, float y, float otherX, float otherY)
{
    return (y - otherY) * (y - otherY) + (x - otherX) * (x - otherX);
}

// Square root of dy squared plus dx squared.
// 0x000b4540
float __stdcall GameDistance2D(float x, float y, float otherX, float otherY)
{
    return (float)sqrt((y - otherY) * (y - otherY) + (x - otherX) * (x - otherX));
}

// 0x000b4570
float __stdcall GameDistanceBetweenPoints(float x, float y, float z, float otherX, float otherY, float otherZ)
{
    float dx = x - otherX;
    float dy = y - otherY;
    float dz = z - otherZ;
    return (float)sqrt(dz * dz + dy * dy + dx * dx);
}

// dz squared plus dy squared then dx squared.
// 0x000b45b0
float __stdcall GameSquaredDistance3D(float x, float y, float z, float otherX, float otherY, float otherZ)
{
    float dx = x - otherX;
    float dy = y - otherY;
    float dz = z - otherZ;
    return dz * dz + dy * dy + dx * dx;
}

// dx squared plus dy squared then dz squared; RET8.
// 0x000b45f0
float __stdcall GameSquaredDistanceVectors(const CVector* first, const CVector* second)
{
    float dz = first->z - second->z;
    float dy = first->y - second->y;
    float dx = first->x - second->x;
    return dx * dx + dy * dy + dz * dz;
}

// GTA SA virtual address: 0x0059C910, ECX receives the vector.
// 0x000b4630
void GameNormalizeVector(CVector* vector)
{
    // clang-format off
    __asm {
        mov ecx,vector
        mov edx,0x59c910
        call edx
    }
    // clang-format on
}

// x squared plus y squared then z squared.
// 0x000b4640
float GameVectorLengthSquared(const CVector* vector)
{
    return D3DXVec3LengthSq((const D3DXVECTOR3*)vector);
}

// Inclusive signed unit bounds for all components; unordered values rejected.
// 0x000b4670
bool GameIsVectorWithinUnitBounds(const CVector* vector)
{
    if (vector->x <= 1.0f && vector->x >= -1.0f && vector->y <= 1.0f && vector->y >= -1.0f && vector->z <= 1.0f && vector->z >= -1.0f)
        return true;
    return false;
}

// Strict bounds, ordered comparisons. Native returns AL, not a WORD or BOOL.
// 0x000b46e0
BYTE __cdecl GameIsCameraPointValid(const CVector* point)
{
    return point->x < 20000.0f && point->x > -20000.0f && point->y < 20000.0f && point->y > -20000.0f && point->z < 100000.0f && point->z > -10000.0f;
}

// 0x000b4750
CVector* GameVectorCrossProduct(CVector* out, const CVector* left, const CVector* right)
{
    // clang-format off
    __asm {
        push right
        push left
        push out
        mov edx, 0x59c730
        call edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// Backend consumes three stack DWORDs (RET12); semantic types are unknown.
// GTA SA virtual address: 0x0059C790.
// 0x000b4770
#pragma warning(push)
#pragma warning(disable : 4035)
DWORD GameCall59C790(DWORD first, DWORD second, DWORD third)
{
    // stdcall backend, result is left in eax
    // clang-format off
    __asm {
        push third
        push second
        push first
        mov edx, 0x59c790
        call edx
    }
    // clang-format on
}
#pragma warning(pop)

// 0x000b4790
CVector* GameTransformVectorByTranspose(CVector* out, const CVector* vector, const CMatrix* matrix)
{
    // clang-format off
    __asm {
        push matrix
        push vector
        push out
        mov edx, 0x59c810
        call edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// Sequential stores and input reloads preserve native alias behavior.
// 0x000b47b0
__declspec(naked) void GameVectorCrossProductLocal(CVector* out, const CVector* left, const CVector* right)
{
    // clang-format off
    __asm {
        mov ecx, dword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 8]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax + 4]
        mov edx, dword ptr [esp + 4]
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax + 8]
        fsubp st(1),st
        fstp dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [eax + 8]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax]
        fsubp st(1),st
        fstp dword ptr [edx + 4]
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax]
        fld dword ptr [ecx]
        fmul dword ptr [eax + 4]
        fsubp st(1),st
        fstp dword ptr [edx + 8]
        ret
    }
    // clang-format on
}
// Square root of x squared plus y squared then z squared.
// 0x000b47f0
float GameVectorLength(const CVector* vector)
{
    return D3DXVec3Length((const D3DXVECTOR3*)vector);
}

// Separate native entry, same arithmetic as RVA000B4640; original name unknown.
// 0x000b4820
float GameVectorLengthSquared4820(const CVector* vector)
{
    return D3DXVec3LengthSq((const D3DXVECTOR3*)vector);
}

// 0x000b4850
void GameTransformPoint(CVector* out, const CMatrix* matrix, const CVector* delta)
{
    out->x = ((matrix->at.x * delta->z + matrix->up.x * delta->y) + matrix->right.x * delta->x) + matrix->position.x;
    out->y = ((matrix->at.y * delta->z + matrix->up.y * delta->y) + matrix->right.y * delta->x) + matrix->position.y;
    out->z = ((matrix->at.z * delta->z + matrix->up.z * delta->y) + matrix->right.z * delta->x) + matrix->position.z;
}

// Native register/spill boundaries and unordered comparisons are observable.
// Square-root terms are clamped with the original x87 status tests, then signs
// are copied from the three antisymmetric differences by the selected CRT.
// 0x000b48b0
void GameMatrixComponentsToQuaternion(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22, float* w, float* x, float* y, float* z)
{
    float term = m00 + m11 + m22 + 1.0f;
    if (term < 0.0f)
        term = 0.0f;
    float qw = (float)(sqrt(term) * 0.5f);
    term = m00 + 1.0f - m11 - m22;
    if (term < 0.0f)
        term = 0.0f;
    float qx = (float)(sqrt(term) * 0.5f);
    term = 1.0f - m00 + m11 - m22;
    if (term < 0.0f)
        term = 0.0f;
    float qy = (float)(sqrt(term) * 0.5f);
    term = 1.0f - m00 - m11 + m22;
    if (term < 0.0f)
        term = 0.0f;
    float qz = (float)(sqrt(term) * 0.5f);
    if (qw < 0.0f)
        qw = 0.0f;
    if (qx < 0.0f)
        qx = 0.0f;
    if (qy < 0.0f)
        qy = 0.0f;
    if (qz < 0.0f)
        qz = 0.0f;
    float sx = (float)_copysign(qx, (double)(m21 - m12));
    float sy = (float)_copysign(qy, (double)(m02 - m20));
    float sz = (float)_copysign(qz, (double)(m10 - m01));
    *w = qw;
    *x = sx;
    *y = sy;
    *z = sz;
}

#if defined(MATCHING)
// 0x000b4a50
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void GameQuaternionComponentsToMatrix(float w, float x, float y, float z, float* m00, float* m01, float* m02, float* m10, float* m11, float* m12, float* m20, float* m21,
                                      float* m22)
{
    // clang-format off
    __asm {
        fld dword ptr [esp + 4]
        mov eax, dword ptr [esp + 0x14]
        fmul dword ptr [esp + 4]
        mov ecx, dword ptr [esp + 0x24]
        fld dword ptr [esp + 8]
        mov edx, dword ptr [esp + 0x34]
        fmul dword ptr [esp + 8]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        _emit 0xd9
        _emit 0xc2 // fld st(2)
        _emit 0xd8
        _emit 0xe2 // fsub st(2)
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xd8
        _emit 0xc4 // fadd st(4)
        fstp dword ptr [eax]
        _emit 0xd9
        _emit 0xc1 // fld st(1)
        mov eax, dword ptr [esp + 0x20]
        _emit 0xd8
        _emit 0xe3 // fsub st(3)
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xd8
        _emit 0xc4 // fadd st(4)
        fstp dword ptr [ecx]
        _emit 0xd9
        _emit 0xc9 // fxch st(1)
        mov ecx, dword ptr [esp + 0x18]
        _emit 0xd8
        _emit 0xc2 // fadd st(2)
        _emit 0xd8
        _emit 0xe9 // fsubr st(1)
        _emit 0xd8
        _emit 0xc3 // fadd st(3)
        fstp dword ptr [edx]
        mov edx, dword ptr [esp + 0x2c]
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        fld dword ptr [esp + 8]
        fmul dword ptr [esp + 0xc]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0x10]
        _emit 0xd9
        _emit 0xc0 // fld st(0)
        _emit 0xd8
        _emit 0xc2 // fadd st(2)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [eax]
        _emit 0xd9
        _emit 0xc9 // fxch st(1)
        mov eax, dword ptr [esp + 0x1c]
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [ecx]
        mov ecx, dword ptr [esp + 0x30]
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        fld dword ptr [esp + 8]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0xc]
        _emit 0xd9
        _emit 0xc1 // fld st(1)
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [edx]
        _emit 0xd8
        _emit 0xc1 // fadd st(1)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [eax]
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 8]
        _emit 0xd9
        _emit 0xc0 // fld st(0)
        _emit 0xd8
        _emit 0xc2 // fadd st(2)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        fstp dword ptr [ecx]
        _emit 0xd9
        _emit 0xc9 // fxch st(1)
        _emit 0xd8
        _emit 0xe1 // fsub st(1)
        _emit 0xdc
        _emit 0xc0 // fadd st(0), st(0)
        mov edx, dword ptr [esp + 0x28]
        fstp dword ptr [edx]
        _emit 0xdd
        _emit 0xd8 // fstp st(0)
        ret
    }
    // clang-format on
}
#else
// 0x000b4a50
void GameQuaternionComponentsToMatrix(float w, float x, float y, float z, float* m00, float* m01, float* m02, float* m10, float* m11, float* m12, float* m20, float* m21,
                                      float* m22)
{
    float ww = w * w, xx = x * x, yy = y * y, zz = z * z;
    *m00 = ((xx - yy) - zz) + ww;
    *m11 = ((yy - xx) - zz) + ww;
    *m22 = (zz - (xx + yy)) + ww;
    float xy = x * y, wz = w * z;
    *m10 = 2.0f * (wz + xy);
    *m01 = 2.0f * (xy - wz);
    float xz = x * z, wy = w * y;
    *m20 = 2.0f * (xz - wy);
    *m02 = 2.0f * (wy + xz);
    float yz = y * z, wx = w * x;
    *m21 = 2.0f * (wx + yz);
    *m12 = 2.0f * (yz - wx);
}
#endif

// x squared plus y squared then z squared; cdecl.
// 0x000b4b20
float GameLengthSquared3D(float x, float y, float z)
{
    return (x * x + y * y) + z * z;
}

// z products plus y products then x products.
// 0x000b4b40
float GameVectorDotProduct(const CVector* first, const CVector* second)
{
    return D3DXVec3Dot((const D3DXVECTOR3*)first, (const D3DXVECTOR3*)second);
}

// Inputs are snapshotted before output. Preserve the original near-opposite
// fallback (-from.z,from.y,from.x), float spills, and final x,y,z,w store order.
// There is no additional zero-length guard.
// 0x000b4b60
__declspec(naked) void GameQuaternionFromVectors(GameQuaternion* out, const CVector* from, const CVector* to)
{
#if defined(MATCHING)
#undef g_quaternionOppositeThreshold
    static const float g_quaternionOppositeThreshold = 0.0001f;
#endif
    // clang-format off
    __asm {
        sub esp,0x18
        mov eax,dword ptr [esp + 0x20]
        mov ecx,dword ptr [eax]
        mov edx,dword ptr [eax + 0x4]
        mov eax,dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x20],eax
        mov eax,dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x4],ecx
        mov ecx,dword ptr [eax]
        mov dword ptr [esp],edx
        mov edx,dword ptr [eax + 0x4]
        mov eax,dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x24],eax
        fld float ptr [esp + 0x24]
        mov dword ptr [esp + 0x8],edx
        fmul float ptr [esp]
        mov dword ptr [esp + 0xc],ecx
        fld float ptr [esp + 0x8]
        fmul float ptr [esp + 0x20]
        fsubp st(1),st(0)
        fld float ptr [esp + 0xc]
        fmul float ptr [esp + 0x20]
        fld float ptr [esp + 0x24]
        fmul float ptr [esp + 0x4]
        fsubp st(1),st(0)
        fstp float ptr [esp + 0x10]
        fld float ptr [esp + 0x8]
        fmul float ptr [esp + 0x4]
        fld float ptr [esp + 0xc]
        fmul float ptr [esp]
        fsubp st(1),st(0)
        fstp float ptr [esp + 0x14]
        fld float ptr [esp + 0x24]
        fmul float ptr [esp + 0x24]
        fld float ptr [esp + 0x8]
        fmul float ptr [esp + 0x8]
        faddp st(1),st(0)
        fld float ptr [esp + 0xc]
        fmul float ptr [esp + 0xc]
        faddp st(1),st(0)
        fld float ptr [esp + 0x20]
        fmul float ptr [esp + 0x20]
        fld float ptr [esp]
        fmul float ptr [esp]
        faddp st(1),st(0)
        fld float ptr [esp + 0x4]
        fmul float ptr [esp + 0x4]
        faddp st(1),st(0)
        fmulp st(1),st(0)
        fsqrt
        fld float ptr [esp + 0x24]
        fmul float ptr [esp + 0x20]
        fld float ptr [esp + 0x8]
        fmul float ptr [esp]
        faddp st(1),st(0)
        fld float ptr [esp + 0xc]
        fmul float ptr [esp + 0x4]
        faddp st(1),st(0)
        faddp st(1),st(0)
        fst float ptr [esp + 0x24]
        fcomp float ptr g_quaternionOppositeThreshold
        fnstsw ax
        test ah,0x5
        jp q_vectors_normalize
        mov ecx,dword ptr [esp]
        fstp st(0)
        fld float ptr [esp + 0x20]
        mov edx,dword ptr [esp + 0x4]
        fchs
        mov dword ptr [esp + 0x10],ecx
        mov dword ptr [esp + 0x14],edx
        mov dword ptr [esp + 0x24],0x0
q_vectors_normalize:
        fld float ptr [esp + 0x24]
        mov eax,dword ptr [esp + 0x1c]
        fmul float ptr [esp + 0x24]
        fld float ptr [esp + 0x14]
        fmul float ptr [esp + 0x14]
        faddp st(1),st(0)
        fld float ptr [esp + 0x10]
        fmul float ptr [esp + 0x10]
        faddp st(1),st(0)
        fld st(1)
        fmul st(0),st(2)
        faddp st(1),st(0)
        fsqrt
        fld float ptr g_quaternionMatrixOne
        fdiv st(0),st(1)
        fstp float ptr [esp + 0x20]
        fstp st(0)
        fld float ptr [esp + 0x20]
        fmul st(0),st(1)
        fstp float ptr [eax + 0x4]
        fstp st(0)
        fld float ptr [esp + 0x20]
        fmul float ptr [esp + 0x10]
        fstp float ptr [eax + 0x8]
        fld float ptr [esp + 0x20]
        fmul float ptr [esp + 0x14]
        fstp float ptr [eax + 0xc]
        fld float ptr [esp + 0x20]
        fmul float ptr [esp + 0x24]
        fstp float ptr [eax]
        add esp,0x18
        ret
    }
    // clang-format on
}

// x squared plus y squared plus z squared then w squared.
// 0x000b4cc0
__declspec(naked) float GameQuaternionLengthSquared(const GameQuaternion* quaternion)
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        fld dword ptr [eax + 0xc]
        fld dword ptr [eax + 8]
        fld dword ptr [eax + 4]
        fld dword ptr [eax]
        fld st(1)
        fmul st(0),st(2)
        fld st(3)
        fmul st(0),st(4)
        faddp st(1),st
        fld st(4)
        fmul st(0),st(5)
        faddp st(1),st
        fld st(1)
        fmul st(0),st(2)
        faddp st(1),st
        fstp st(4)
        fstp st(0)
        fstp st(0)
        fstp st(0)
        ret
    }
    // clang-format on
}

// Three sequential component stores; native input/output alias behavior.
// 0x000b4cf0
void GameScaleVector(CVector* out, const CVector* vector, float scale)
{
    out->x = scale * vector->x;
    out->y = scale * vector->y;
    out->z = scale * vector->z;
}

// Backend quaternion layout is deliberately opaque, as in the other RW adapters.
// GTA SA virtual addresses: USA 0x007EB5C0; all other values use 0x007EB600.
// 0x000b4d20
void GameRwQuaternionFromMatrix(void* quaternion, const CMatrix* matrix)
{
    DWORD target = g_gameVersion == 1 ? 0x7eb5c0 : 0x7eb600;
    // clang-format off
    __asm {
        push matrix
        push quaternion
        mov eax,target
        call eax
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b4d50
void GameQuaternionFromMatrix(const CMatrix* matrix, GameQuaternion* out)
{
    D3DXQUATERNION quaternion;
    D3DXQUATERNION* result = &quaternion;
    // GTA SA virtual addresses: USA 7EB5C0; all other version values use EU 7EB600
    DWORD target = g_gameVersion == 1 ? 0x7eb5c0 : 0x7eb600;
    // clang-format off
    __asm {
        push matrix
        push result
        mov eax, target
        call eax
        pop edx
        pop edx
    }
    // clang-format on
    out->w = quaternion.w;
    out->x = quaternion.x;
    out->y = quaternion.y;
    out->z = quaternion.z;
}

// Separate identical native adapter; original distinct name is unresolved.
// 0x000b4da0
void GameQuaternionFromMatrixComponents4DA0(const CMatrix* matrix, GameQuaternion* out)
{
    GameMatrixComponentsToQuaternion(matrix->right.x, matrix->right.y, matrix->right.z, matrix->up.x, matrix->up.y, matrix->up.z, matrix->at.x, matrix->at.y, matrix->at.z, &out->w,
                                     &out->x, &out->y, &out->z);
}

// Inputs are passed by value before the conversion publishes w,x,y,z.
// 0x000b4df0
void GameQuaternionFromMatrixComponents(const CMatrix* matrix, GameQuaternion* out)
{
    GameMatrixComponentsToQuaternion(matrix->right.x, matrix->right.y, matrix->right.z, matrix->up.x, matrix->up.y, matrix->up.z, matrix->at.x, matrix->at.y, matrix->at.z, &out->w,
                                     &out->x, &out->y, &out->z);
}

// The original keeps sx, sz, xz and xy in x87 registers but spills other
// products to float. VC7 C++ reschedules/spills these differently; explicit x87
// preserves the native rounding boundaries and caller precision control.
// Flags, padding and translation are untouched; zero input is not special-cased.
// 0x000b4e40
__declspec(naked) void GameQuaternionToMatrixBody(const GameQuaternion* quaternion, CMatrix* matrix)
{
    // clang-format off
    __asm {
        // Raw cdecl frame; x,y,z are retained while scale is computed.
        sub esp,0x30
        mov eax,dword ptr [esp + 0x34]
        fld float ptr [eax + 0x4]
        mov ecx,dword ptr [eax]
        fld float ptr [eax + 0x8]
        mov dword ptr [esp + 0x34],ecx
        fld float ptr [eax + 0xc]
        fld float ptr [eax + 0xc]
        fld float ptr [eax + 0x8]
        fld float ptr [eax + 0x4]
        fld st(0)
        fmul st(0),st(1)
        fld st(2)
        fmul st(0),st(3)
        faddp st(1),st(0)
        fld st(3)
        fmul st(0),st(4)
        faddp st(1),st(0)
        fld float ptr [esp + 0x34]
        fmul float ptr [esp + 0x34]
        // scale = float(2 / (((x*x+y*y)+z*z)+w*w)).
        faddp st(1),st(0)
        fdivr float ptr g_quaternionMatrixTwoAsm
        fstp float ptr [esp + 0x34]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        // sx and sz remain extended; only sy is rounded to float here.
        fld float ptr [esp + 0x34]
        fmul st(0),st(3)
        fld float ptr [esp + 0x34]
        fmul st(0),st(3)
        fstp float ptr [esp + 0x1c]
        fld float ptr [esp + 0x34]
        fmul st(0),st(2)
        fld float ptr [eax]
        mov eax,dword ptr [esp + 0x38]
        fld st(0)
        // wx,wy,wz,xx,yy,zz,yz have native float-store boundaries.
        fmul st(0),st(3)
        fstp float ptr [esp]
        fld float ptr [esp + 0x1c]
        fmul st(0),st(1)
        fstp float ptr [esp + 0x4]
        fmul st(0),st(1)
        fstp float ptr [esp + 0x8]
        fld st(1)
        fmul st(0),st(5)
        fstp float ptr [esp + 0xc]
        fld float ptr [esp + 0x1c]
        fmul st(0),st(4)
        fstp float ptr [esp + 0x10]
        fld st(0)
        fmul st(0),st(3)
        fstp float ptr [esp + 0x14]
        fmul st(0),st(3)
        fstp float ptr [esp + 0x24]
        fmul st(0),st(1)
        fstp st(2)
        fstp st(0)
        fld float ptr [esp + 0x1c]
        fmul st(0),st(2)
        fld float ptr [esp + 0x14]
        fadd float ptr [esp + 0x10]
        fsubr float ptr g_quaternionMatrixOne
        // Publish nine basis components in native order; xz and xy stay extended.
        fstp float ptr [eax]
        fld float ptr [esp + 0x8]
        fadd st(0),st(1)
        fstp float ptr [eax + 0x4]
        fld st(1)
        fsub float ptr [esp + 0x4]
        fstp float ptr [eax + 0x8]
        fsub float ptr [esp + 0x8]
        fstp float ptr [eax + 0x10]
        fld float ptr [esp + 0x14]
        fadd float ptr [esp + 0xc]
        fsubr float ptr g_quaternionMatrixOne
        fstp float ptr [eax + 0x14]
        fld float ptr [esp]
        fadd float ptr [esp + 0x24]
        fstp float ptr [eax + 0x18]
        fld float ptr [esp + 0x4]
        fadd st(0),st(1)
        fstp float ptr [eax + 0x20]
        fstp st(0)
        fstp st(0)
        fld float ptr [esp + 0x24]
        fsub float ptr [esp]
        fstp float ptr [eax + 0x24]
        fld float ptr [esp + 0x10]
        fadd float ptr [esp + 0xc]
        fsubr float ptr g_quaternionMatrixOne
        fstp float ptr [eax + 0x28]
        add esp,0x30
        ret
    }
    // clang-format on
}

// Separate identical native adapter, no implicit normalization.
// 0x000b4f60
void GameQuaternionToMatrixComponents4F60(const GameQuaternion* quaternion, CMatrix* matrix)
{
    GameQuaternionComponentsToMatrix(quaternion->w, quaternion->x, quaternion->y, quaternion->z, &matrix->right.x, &matrix->right.y, &matrix->right.z, &matrix->up.x, &matrix->up.y,
                                     &matrix->up.z, &matrix->at.x, &matrix->at.y, &matrix->at.z);
}

// Native forwarding entry shares the cdecl argument frame with the body.
// 0x000b4fb0
__declspec(naked) void GameQuaternionToMatrix(const GameQuaternion* quaternion, CMatrix* matrix)
{
    // clang-format off
    __asm { jmp GameQuaternionToMatrixBody }
    // clang-format on
}

// Snapshot both inputs in D3DX x,y,z,w order before publishing the result.
// 0x000b4fc0
void GameQuaternionSlerp(GameQuaternion* out, const GameQuaternion* from, const GameQuaternion* to, float amount)
{
    D3DXQUATERNION first, second, result;
    first.w = from->w;
    first.x = from->x;
    first.y = from->y;
    first.z = from->z;
    second.w = to->w;
    second.x = to->x;
    second.y = to->y;
    second.z = to->z;
    D3DXQuaternionSlerp(&result, &first, &second, amount);
    out->w = result.w;
    out->x = result.x;
    out->y = result.y;
    out->z = result.z;
}

// The four input components are passed by value, without normalization.
// Keep products in x87 registers until the native output stores. Output order
// is 00,11,22,10,01,20,02,21,12; output pointers may alias.
// 0x000b5040
void GameQuaternionNormalize(GameQuaternion* quaternion)
{
    D3DXQUATERNION input, output;
    input.w = quaternion->w;
    input.x = quaternion->x;
    input.y = quaternion->y;
    input.z = quaternion->z;
    D3DXQuaternionNormalize(&output, &input);
    quaternion->w = output.w;
    quaternion->x = output.x;
    quaternion->y = output.y;
    quaternion->z = output.z;
}

// Euler inputs are radians. Native FSIN/FCOS and mixed float/x87 intermediates
// implement the half-angle rotation; all inputs are consumed before output stores.
// 0x000b50a0
__declspec(naked) void GameQuaternionFromEuler(const CVector* angles, GameQuaternion* quaternion)
{
    // clang-format off
    __asm {
        sub esp,0x10
        mov eax,dword ptr [esp + 0x14]
        fld float ptr [eax + 0x8]
        fmul float ptr g_textDrawHalf
        fld st(0)
        fcos
        fld float ptr [eax + 0x4]
        fmul float ptr g_textDrawHalf
        fld st(0)
        fcos
        fstp float ptr [esp + 0x4]
        fld float ptr [eax]
        mov eax,dword ptr [esp + 0x18]
        fmul float ptr g_textDrawHalf
        fld st(0)
        fcos
        fstp float ptr [esp]
        fxch st(3)
        fsin
        fstp float ptr [esp + 0x14]
        fsin
        fstp float ptr [esp + 0x8]
        fxch st(1)
        fsin
        fxch st(1)
        fld float ptr [esp + 0x8]
        fmul st(0),st(2)
        fstp float ptr [esp + 0xc]
        fld float ptr [esp]
        fmul float ptr [esp + 0x4]
        fmul st(0),st(1)
        fld float ptr [esp + 0xc]
        fmul float ptr [esp + 0x14]
        faddp st(1),st(0)
        fstp float ptr [eax]
        fld float ptr [esp + 0x4]
        fmul st(0),st(2)
        fmul st(0),st(1)
        fld float ptr [esp + 0x8]
        fmul float ptr [esp + 0x14]
        fmul float ptr [esp]
        fsubp st(1),st(0)
        fstp float ptr [eax + 0x4]
        fxch st(1)
        fmul float ptr [esp + 0x14]
        fmul float ptr [esp + 0x4]
        fld float ptr [esp + 0x8]
        fmul float ptr [esp]
        fmul st(0),st(2)
        faddp st(1),st(0)
        fstp float ptr [eax + 0x8]
        fld float ptr [esp + 0x14]
        fmul float ptr [esp]
        fmul float ptr [esp + 0x4]
        fld float ptr [esp + 0xc]
        fmul st(0),st(2)
        fsubp st(1),st(0)
        fstp float ptr [eax + 0xc]
        fstp st(0)
        add esp,0x10
        ret
    }
    // clang-format on
}

// Native FPATAN and CRT asin return radians, without clamping or normalization.
// Inputs are re-read after each output store; overlapping buffers follow that order.
// 0x000b5160
void GameQuaternionToEuler(const GameQuaternion* quaternion, CVector* angles)
{
    float ww = quaternion->w * quaternion->w;
    float xx = quaternion->x * quaternion->x;
    float yy = quaternion->y * quaternion->y;
    float zz = quaternion->z * quaternion->z;
    angles->x = (float)atan2(2.0f * (quaternion->y * quaternion->x + quaternion->z * quaternion->w), xx - yy - zz + ww);
    angles->y = asinf(-2.0f * (quaternion->z * quaternion->x - quaternion->y * quaternion->w));
    angles->z = (float)atan2(2.0f * (quaternion->z * quaternion->y + quaternion->x * quaternion->w), zz - (yy + xx) + ww);
}

// 0x000b5210
CVector* GameTransformRwVector(CVector* out, const CVector* vector, const CMatrix* matrix)
{
    // clang-format off
    __asm {
        push matrix
        push vector
        push out
        mov edx, 0x7eddc0
        call edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b5230
CVector* GameTransformRwPoint(CVector* out, const CVector* point, const CMatrix* matrix)
{
    if (g_gameVersion == 2)
        g_rwPointTransformBackend = (GameRwPointTransformBackend)0x7eddd0;
    // clang-format off
    __asm {
        push matrix
        push 1
        push point
        push out
        mov edx, g_rwPointTransformBackend
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// Raw register-preserving native ABI; shared fields are existing arena views.
// Input +1000, output +1004, target +1008 (native RVAs 2ABE18/1C/20).
// 0x000b5260
__declspec(naked) void GameRepeatRwMatrixInvert()
{
    // clang-format off
    __asm {
        push ebx
        push esi
        push edi
        pushad
        push dword ptr [g_entityCollisionScratch + 0x1000]
        push dword ptr [g_entityCollisionScratch + 0x1004]
        mov edx,dword ptr [g_entityCollisionScratch + 0x1008]
        call edx
        pop edx
        pop edx
        popad
        pop edi
        pop esi
        pop ebx
        ret
    }
    // clang-format on
}

// Raw register-preserving native ABI; shared fields are existing arena views.
// Input +1000, output +1004, target +1008 (native RVAs 2ABE18/1C/20).
// 0x000b5280
__declspec(naked) void GameInvertRwMatrix(CMatrix* out, const CMatrix* matrix)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        mov eax,g_gameVersion
        mov ecx,dword ptr [ebp + 0xc]
        mov edx,dword ptr [ebp + 0x8]
        dec eax
        neg eax
        sbb eax,eax
        push ebx
        and eax,0x40
        push esi
        add eax,0x7f2070
        push edi
        mov dword ptr [g_entityCollisionScratch + 0x1008],eax
        mov dword ptr [g_entityCollisionScratch + 0x1000],ecx
        mov dword ptr [g_entityCollisionScratch + 0x1004],edx
        pushad
        push dword ptr [g_entityCollisionScratch + 0x1000]
        push dword ptr [g_entityCollisionScratch + 0x1004]
        mov edx,dword ptr [g_entityCollisionScratch + 0x1008]
        call edx
        pop edx
        pop edx
        popad
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
    // clang-format on
}

// Native unbounded axis lookup; target publication occurs before the call.
// GTA SA virtual addresses: USA 0x007F1FD0, fallback 0x007F2010.
// 0x000b52d0
void GameRotateRwMatrixOnAxis(CMatrix* matrix, int axis, float angle)
{
    const CVector* direction = &g_rwRotationAxes[axis];
    g_rwAxisRotateBackend = (GameRwAxisRotateBackend)(g_gameVersion == 1 ? 0x7f1fd0 : 0x7f2010);
    // Native reloads the published target into saved EBX after pushing arguments.
    // clang-format off
    __asm {
        push 1
        push angle
        push direction
        push matrix
        mov ebx,g_rwAxisRotateBackend
        call ebx
        pop ebx
        pop ebx
        pop ebx
        pop ebx
    }
    // clang-format on
}

// GTA SA virtual addresses: USA 7EB7C0; all other version values use 7EB800.
// 0x000b5320
void __cdecl GameRotateRwQuaternion(void* quaternion, int axis, float angle, int combine)
{
    const CVector* direction = &g_rwRotationAxes[axis];
    DWORD target = g_gameVersion == 1 ? 0x7eb7c0 : 0x7eb800;
    // Native cdecl GTA bridge keeps the four argument words and EDX call target.
    // clang-format off
    __asm {
        push combine
        push angle
        push direction
        push quaternion
        mov edx,target
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// Shared fields are views into the existing native backing span, not new globals.
// GTA SA virtual addresses: USA 7F2720; all other version values use 7F2760.
// 0x000b5370
void __cdecl GameQueryRwMatrixAngle(const CMatrix* matrix, int axis, float* angle)
{
    CVector* queryAxis = (CVector*)(g_entityCollisionScratch + 0x101c);
    *queryAxis = g_rwRotationAxes[axis];
    DWORD target = g_gameVersion == 1 ? 0x7f2720 : 0x7f2760;
    // Shared axis/centre/result storage and native x87 publication are retained.
    // clang-format off
    __asm {
        lea eax,[g_entityCollisionScratch + 0x1010]
        push eax
        lea eax,g_rwQueryAngle
        push eax
        lea eax,[g_entityCollisionScratch + 0x101c]
        push eax
        push matrix
        mov edx,target
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
        fld g_rwQueryAngle
        mov eax,angle
        fstp dword ptr [eax]
    }
    // clang-format on
}

// GTA SA virtual addresses: USA 7EBA80; all other version values use 7EBAC0.
// 0x000b53e0
void __cdecl GameQueryRwQuaternionAngle(const void* quaternion, CVector* axis, float* angle)
{
    DWORD target = g_gameVersion == 1 ? 0x7eba80 : 0x7ebac0;
    // clang-format off
    __asm {
        push angle
        push axis
        push quaternion
        mov edx,target
        call edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual addresses: USA 7F1FD0; all other version values use 7F2010.
// 0x000b5410
void __cdecl GameRotateRwMatrix(CMatrix* matrix, const CVector* axis, float angle)
{
    const CVector* direction = axis;
    DWORD target = g_gameVersion == 1 ? 0x7f1fd0 : 0x7f2010;
    // Native captures the axis before reusing its argument home for the target.
    // clang-format off
    __asm {
        push 1
        push angle
        push direction
        push matrix
        mov edx,target
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// CRT helper consumes and returns ST0, not a C stack argument.
// 0x000fce60
extern "C" void __cdecl _CIasin();
// GTA SA virtual addresses: USA 7F1920; all other version values use 7F1960.
// 0x000b5450
void __cdecl GameOrthoNormalizeRwMatrix(CMatrix* out, const CMatrix* matrix)
{
    DWORD target = g_gameVersion == 1 ? 0x7f1920 : 0x7f1960;
    // clang-format off
    __asm {
        push matrix
        push out
        mov edx,target
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual addresses: USA 7F22C0; all other version values use 7F2300.
// 0x000b5480
void __cdecl GameScaleRwMatrix(CMatrix* matrix, const CVector* scale)
{
    DWORD target = g_gameVersion == 1 ? 0x7f22c0 : 0x7f2300;
    // clang-format off
    __asm {
        push 1
        push scale
        push matrix
        mov edx,target
        call edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b54b0
float GameHeadingToRadians(float heading)
{
    if (heading > 360.0f || heading < 0.0f)
        return 0.0f;
    if (heading > 180.0f)
        return -(3.1415927f - (((heading - 180.0f) * 3.1415927f) / 180.0f));
    return (heading * 3.1415927f) / 180.0f;
}

// 0x000b5520
float GameHeadingToRadiansBounded(float heading)
{
    if (heading > 360.0f || heading < 0.0f)
        return 0.0f;
    float radians;
    if (heading > 180.0f)
        radians = -(3.1415927f - (((heading - 180.0f) * 3.1415927f) / 180.0f));
    else
        radians = (heading * 3.1415927f) / 180.0f;
    return radians * g_entityEulerSign;
}

// Native x87 intermediate precision, spill locations and input bit pattern matter.
// 0x000b55a0
__declspec(naked) float GameApproximateSqrt(float value)
{
    // clang-format off
    __asm {
        fld dword ptr [esp+4]
        mov eax,dword ptr [esp+4]
        fld dword ptr [esp+4]
        sar eax,1
        fmul g_textDrawHalf
        mov ecx,0x5f3759d5
        sub ecx,eax
        mov dword ptr [esp+4],ecx
        fmul dword ptr [esp+4]
        fmul dword ptr [esp+4]
        fsubr g_dialogLineScale
        fmul dword ptr [esp+4]
        fmulp st(1),st
        ret
    }
    // clang-format on
}

// 0x000b55e0
bool Util_IsDecimal(const char* text)
{
    while (*text)
    {
        if (*text < '0' || *text > '9')
            return false;
        ++text;
    }
    return true;
}

// VC7 cannot express a free-function __thiscall pointer. These thin native
// adapters set ECX and keep the backend callee-pop and raw AL return intact.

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

// Allocate only when both raster slots are null. A partial success is retained.
// GTA SA virtual addresses: source raster slot C402D8; RwRasterCreate 7FB230.
// 0x000b57d0
void GameCreateSceneRasters()
{
    if (SCENE_COLOR_RASTER || SCENE_DEPTH_RASTER)
        return;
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
        push 5
        push dword ptr [g_gamePlayerTableUnknown2A9D98]
        push 0x400
        push 0x800
        mov edx, 0x7fb230
        call edx
        mov dword ptr [g_entityCollisionScratch + 0x1030], eax
        add esp, 0x10
        push 1
        push dword ptr [g_gamePlayerTableUnknown2A9D98]
        push 0x400
        push 0x800
        mov edx, 0x7fb230
        call edx
        mov dword ptr [g_entityCollisionScratch + 0x1034], eax
        add esp, 0x10
    }
    // clang-format on
}

// 0x000b5860
void GameRenderWithSceneRasters()
{
    // clang-format off
    __asm pushad
    // clang-format on
    GameCreateSceneRasters();
    BYTE* camera = *(BYTE**)g_rwSceneCameraSlot;
    // GTA SA virtual address: current RenderWare camera
    *(BYTE**)0xc9bcc0 = camera;
    // clang-format off
    __asm {
        mov ebx,camera
        mov edx,dword ptr [ebx + 0x60]
        mov dword ptr [g_entityCollisionScratch+0x1038],edx
        mov edx,dword ptr [ebx + 0x64]
        mov dword ptr [g_entityCollisionScratch+0x103c],edx
        mov edx,dword ptr [g_entityCollisionScratch+0x1030]
        mov dword ptr [ebx + 0x60],edx
        mov edx,dword ptr [g_entityCollisionScratch+0x1034]
        mov dword ptr [ebx + 0x64],edx
        mov edx,0x734650
        call edx
        mov edx,0x53df40
        call edx
        mov edx,0x732f30
        call edx
        mov ebx,camera
        mov edx,dword ptr [g_entityCollisionScratch+0x1038]
        mov dword ptr [ebx + 0x60],edx
        mov edx,dword ptr [g_entityCollisionScratch+0x103c]
        mov dword ptr [ebx + 0x64],edx
        popad
    }
    // clang-format on
}

// GTA SA virtual addresses: GetPad 0x0053FB70; Clear 0x00541A70.
// VC7 ABI bridge: GetPad(0), then ECX=pad and two unmodified argument words.
// 0x000b58e0
__declspec(naked) void GameClearLocalPad(DWORD first, DWORD second)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push 0x0
        mov edx,0x53fb70
        call edx
        mov ecx,eax
        pop edx
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        mov edx,0x541a70
        call edx
        pop ebp
        ret
    }
    // clang-format on
}

// 0x000b5900
BOOL GameFileExists(const char* path)
{
    struct _stat state;
    return _stat(path, &state) == 0;
}

// 0x000b5920
void Util_SanitizeAscii(char* text)
{
    while (*text)
    {
        unsigned char value = (unsigned char)*text;
        if (value > 0x7f || value < 0x20)
            *text = ' ';
        ++text;
    }
}

// 0x000b5950
int ChatIsHexDigit(char value)
{
    if ((value >= '0' && value <= '9') || (value >= 'A' && value <= 'F') || (value >= 'a' && value <= 'f'))
        return 1;
    return 0;
}

// 0x000b5980
int FontIsWideHexDigit(unsigned short value)
{
    return (value >= '0' && value <= '9') || (value >= 'A' && value <= 'F') || (value >= 'a' && value <= 'f');
}

// 0x000b59c0
unsigned long ChatParseColorTag(char* text)
{
    if (text[0] && text[0] == '{' && text[1] && ((text[1] >= '0' && text[1] <= '9') || (text[1] >= 'A' && text[1] <= 'F') || (text[1] >= 'a' && text[1] <= 'f')) && text[2] && ChatIsHexDigit(text[2]) && text[3] && ChatIsHexDigit(text[3]) && text[4] &&
        ChatIsHexDigit(text[4]) && text[5] && ChatIsHexDigit(text[5]) && text[6] && ChatIsHexDigit(text[6]) && text[7] && text[7] == '}')
    {
        char digits[17];
        memset(digits, 0, sizeof(digits));
        strncpy(digits, text + 1, 6);
        return strtoul(digits, 0, 16);
    }
    return 0xffffffff;
}

// 0x000b5ad0
unsigned long FontParseWideColorTag(const wchar_t* text)
{
    if (text[0] && text[0] == L'{' && text[1] && FontIsWideHexDigit(text[1]) && text[2] && FontIsWideHexDigit(text[2]) && text[3] && FontIsWideHexDigit(text[3]) && text[4] &&
        FontIsWideHexDigit(text[4]) && text[5] && FontIsWideHexDigit(text[5]) && text[6] && FontIsWideHexDigit(text[6]) && text[7] && text[7] == L'}')
    {
        wchar_t digits[17];
        memset(digits, 0, sizeof(digits));
        wcsncpy(digits, text + 1, 6);
        return wcstoul(digits, 0, 16);
    }
    return 0xffffffff;
}

// 0x000b5c00
void ChatStripColorTags(char* text)
{
    while (*text)
    {
        if (ChatParseColorTag(text) != 0xffffffff)
            strcpy(text, text + 8);
        else
            ++text;
    }
    *text = 0;
}

// 0x000b5c40
int ChatPrepareMessage(char* text, int maximumLength)
{
    char buffer[2049];
    memset(buffer, 0, sizeof(buffer));
    if (text && strlen(text) < 400 && strstr(text, "~k~"))
    {
        strcpy(buffer, text);
        // clang-format off
        // GTA SA's key-token expansion routine, outside samp.dll.
        // Native GTA bridge preserves the target's register/stack convention.
        __asm lea edx, buffer
        __asm push edx
        __asm mov edx, 0x69e160
        __asm call edx
        __asm pop edx
            // clang-format on
            if ((int)strlen(buffer) <= maximumLength)
        {
            strcpy(text, buffer);
            return (int)strlen(buffer);
        }
    }
    return 0;
}

// GTA SA virtual address: 0x00745C70; no additional validation is native.
// 0x000b5d10
void GameSetVideoMode(DWORD mode)
{
    // clang-format off
    __asm {
        mov eax, 0x745c70
        push mode
        call eax
        pop edx
    }
    // clang-format on
}

// 0x000b5d20
int GameGetVehicleSubtype(void* vehicle)
{
    if (!vehicle)
        return 0;
    // GTA SA virtual vtable addresses.
    DWORD vtable = *(DWORD*)vehicle;
    if (vtable == 0x871120)
        return 1;
    if (vtable == 0x8721a0)
        return 4;
    if (vtable == 0x871360)
        return 2;
    if (vtable == 0x871948)
        return 5;
    if (vtable == 0x871680)
        return 3;
    if (vtable == 0x871528)
        return 6;
    return vtable == 0x872370 ? 7 : 0;
}

// Vtable slot semantics remain unknown; do not relabel this as model type.
// Both successful lookup checks are native, including the second null guard.
// 0x000b5d90
DWORD __cdecl GameQueryModelVirtual2c(int model)
{
    DWORD result = 0;
    void* info;
    DWORD vtable;
    if (!g_pGame)
        return 0;
    if (!GameGetModelInfo(model))
        return 0;
    info = GameGetModelInfo(model);
    if (!info)
        return 0;
    vtable = *(DWORD*)info;
    // clang-format off
    __asm {
        mov edx, vtable
        mov ecx, info
        call dword ptr [edx+0x2c]
        mov result, eax
    }
    // clang-format on
    return result;
}

// Snapshot frame before atomic destruction; clump path has no frame teardown.
// 0x000b5df0
void GameRwDestroyObject(void* object)
{
    if (!object)
        return;
    BYTE type = *(BYTE*)object;
    if (type == 1)
    {
        void* frame = *(void**)((BYTE*)object + 4);
        GameRwDestroyAtomic(object);
        if (frame)
            GameRwDestroyFrame(frame);
    }
    else if (type == 2)
        GameRwDestroyClump(object);
}

// Native callback is cdecl, unchecked, and its return value is ignored.
// 0x000b5e30
BOOL __stdcall GameRwRenderAtomic(void* object)
{
    if (!object || *(BYTE*)object != 1)
        return FALSE;
    void* callback = GameRwQueryAtomic48(object);
    // clang-format off
    __asm {
        push object
        mov ebx,callback
        call ebx
        pop ebx
    }
    // clang-format on
    return TRUE;
}

// Dispatch opaque backend tags1/2 only; native entry pops its one argument.
// 0x000b5e70
void __stdcall GameRwRenderObject(void* object)
{
    if (!object)
        return;
    BYTE type = *(BYTE*)object;
    if (type == 1)
        GameRwRenderAtomic(object);
    else if (type == 2)
        GameRwRenderClump(object);
}

// 0x000b5ea0
__declspec(naked) float __cdecl GameGetModelCollisionRadius(int model)
{
    // clang-format off
    __asm {
        sub esp,0x8
        push esi
        mov esi,dword ptr [esp + 0x10]
        push esi
        call GameGetModelInfo
        test eax,eax
        jz branch_100b5ed7
        push esi
        call GameGetModelInfo
        mov dword ptr [esp + 0x8],eax
        mov dword ptr [esp + 0x4],0x0
        mov eax,dword ptr [esp + 0x8]
        mov edx,dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x4],edx
        mov eax,dword ptr [esp + 0x4]
        test eax,eax
        jnz branch_100b5ee2
    branch_100b5ed7:
        fld float ptr g_objectScaleLowerBoundAsm
        pop esi
        add esp,0x8
        ret
    branch_100b5ee2:
        fld float ptr [eax + 0x24]
        pop esi
        add esp,0x8
        ret
    }
    // clang-format on
}

// Preserve the second lookup: its result is deliberately not null-checked again.
// 0x000b5ef0
float __cdecl GameSetModelCollisionRadius(int model, float radius)
{
    if (!GameGetModelInfo(model))
        return g_objectScaleLowerBound;
    void* info = GameGetModelInfo(model);
    BYTE* collision = 0;
    // clang-format off
    __asm {
        mov eax, info
        mov edx, [eax+0x14]
        mov collision, edx
    }
    // clang-format on
    if (!collision)
        return g_objectScaleLowerBound;
    *(float*)(collision + 0x24) = radius;
    return radius;
}

// Publish one raw DWORD at a time, preserving alias order and NaN payload bits.
// 0x000b5f50
BOOL __cdecl GameGetModelCollisionCentre(int model, CVector* centre)
{
    if (!GameGetModelInfo(model))
        return FALSE;
    void* info = GameGetModelInfo(model);
    BYTE* collision = 0;
    // clang-format off
    __asm {
        mov eax, info
        mov edx, [eax+0x14]
        mov collision, edx
    }
    // clang-format on
    if (!collision)
        return FALSE;
    *(DWORD*)&centre->x = *(DWORD*)(collision + 0x18);
    *(DWORD*)&centre->y = *(DWORD*)(collision + 0x1c);
    *(DWORD*)&centre->z = *(DWORD*)(collision + 0x20);
    return TRUE;
}

// Native exposes only AL; no meaning is assigned to individual flag bits.
#if defined(MATCHING)
// 0x000b5fb0
#if defined(MATCHING)
__declspec(naked) WORD GameStub000b5fb0(void* entity)
{
    __asm
    {
    push ecx
    mov eax, dword ptr [esp + 8]
    test eax, eax
    jne Lb5fbe
    xor ax, ax
    pop ecx
    ret
Lb5fbe:
    mov dword ptr [esp], 0
    lea edx, [esp + 8]
    xor eax, eax
    mov ax, word ptr [edx + 0x12]
    mov word ptr [esp], ax
    mov ax, word ptr [esp]
    pop ecx
    ret
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        if (!entity)
            { (void)(0); goto c_end; }
        volatile union
        {
            DWORD dword;
            WORD word;
        } value;
        value.dword = 0;
        value.word = *(WORD*)((BYTE*)&entity + 0x12);
        { (void)(value.word); goto c_end; }
    c_end:;
    }
}
#else
// 0x000b5fb0
WORD GameStub000b5fb0(void* entity)
{
    if (!entity)
        return 0;
    volatile union
    {
        DWORD dword;
        WORD word;
    } value;
    value.dword = 0;
    value.word = *(WORD*)((BYTE*)&entity + 0x12);
    return value.word;
}
#endif
#endif

// 0x000b5fe0
BYTE __stdcall GameGetModelFlagsByte(int model)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    BYTE flags = 0;
    if (info)
        flags = info[0x12];
    return flags;
}

// Native exposes AX; this reads the full overlapping two-byte field.
// 0x000b6000
WORD __stdcall GameGetModelFlagsWord(int model)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    WORD flags = 0;
    if (info)
        flags = *(WORD*)(info + 0x12);
    return flags;
}

// GTA SA virtual address: 0x0073FB10.
// 0x000b6020
__declspec(naked) bool __stdcall GameWeaponFireInstantHit(void* weapon, void* shooter, const CVector* origin, const CVector* muzzle, void* victim, const CVector* target,
                                                          const CVector* driveBy, DWORD crossHair, DWORD effects)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push dword ptr [ebp + 0x28]
        push dword ptr [ebp + 0x24]
        push dword ptr [ebp + 0x20]
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        mov ecx,dword ptr [ebp + 0x8]
        mov edx,0x73fb10
        call edx
        pop ebp
        ret 0x24
    }
    // clang-format on
}

// GTA SA virtual address: 0x0073AAC0.
// 0x000b6050
__declspec(naked) bool __stdcall GameWeaponFireSniper(void* weapon, void* shooter)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push 0x0
        push 0x0
        push dword ptr [ebp + 0xc]
        mov ecx,dword ptr [ebp + 0x8]
        mov edx,0x73aac0
        call edx
        pop ebp
        ret 0x8
    }
    // clang-format on
}

// 0x000b6070
__declspec(naked) bool __stdcall GameEntityCollisionQueryDirect(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second, void* entity)
{
    // clang-format off
    __asm {
        mov eax,dword ptr [esp + 0xc]
        mov ecx,dword ptr [esp + 0x8]
        mov edx,dword ptr [esp + 0x4]
        push eax
        push ecx
        push edx
        call dword ptr g_entityCollisionBackend
        add esp,0xc
        ret 0xc
    }
    // clang-format on
}

// 0x000b6090
__declspec(naked) bool __stdcall GameEntityCollisionQueryScoped(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second, void* entity)
{
    // clang-format off
    __asm {
        mov eax,g_entityCollisionContextSlot
        mov ecx,dword ptr [eax]
        mov edx,dword ptr [esp + 0xc]
        mov dword ptr g_entityCollisionSavedContext,ecx
        mov ecx,dword ptr [esp + 0x4]
        mov dword ptr [eax],offset g_entityCollisionScratch
        mov eax,dword ptr [esp + 0x8]
        push edx
        push eax
        push ecx
        call dword ptr g_entityCollisionBackend
        mov edx,dword ptr g_entityCollisionSavedContext
        mov g_entityCollisionResult,al
        mov eax,g_entityCollisionContextSlot
        mov dword ptr [eax],edx
        mov al,g_entityCollisionResult
        add esp,0xc
        ret 0xc
    }
    // clang-format on
}

// GTA SA virtual address: 0x00411E70; exactly two cdecl arguments.
// 0x000b60e0
BOOL GameTestCollisionSpheres(const GameCollisionSphere* first, const GameCollisionSphere* second)
{
    BOOL result = 0;
    // clang-format off
    __asm {
        push second
        push first
        mov edx, 0x411e70
        call edx
        mov result, eax
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

#if defined(MATCHING)
#ifndef STUB_real_3f000000
#define STUB_real_3f000000
#pragma comment(linker, "/alternatename:_real_3f000000=__real@3f000000")
extern "C" const float real_3f000000;
#endif
#ifndef STUB_real_3f800000
#define STUB_real_3f800000
#pragma comment(linker, "/alternatename:_real_3f800000=__real@3f800000")
extern "C" const float real_3f800000;
#endif
#ifndef STUB_real_3fc00000
#define STUB_real_3fc00000
#pragma comment(linker, "/alternatename:_real_3fc00000=__real@3fc00000")
extern "C" const float real_3fc00000;
#endif
// 0x000b6110
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) BYTE __stdcall GameTestEntityLineSphere(const CVector* origin, const CVector* end, void* backend, const CVector* centre, float scale, BYTE cameraCheck)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x4c
        mov eax, dword ptr [ebp + 0x10]
        test eax, eax
        push esi
        push edi
        je Lb6252
        mov ecx, dword ptr [eax + 0x14]
        test ecx, ecx
        je Lb6252
        movsx eax, word ptr [eax + 0x22]
        xor edx, edx
        mov dword ptr [ebp - 0x4c], edx
        mov dword ptr [ebp - 0x48], edx
        mov dword ptr [ebp - 0x44], edx
        mov dword ptr [ebp - 0x40], edx
        mov dword ptr [ebp - 0x3c], edx
        mov dword ptr [ebp - 0x38], edx
        lea ecx, [ebp - 0x4c]
        mov dword ptr [ebp - 0x34], edx
        push eax
        mov dword ptr [ebp - 8], ecx
        mov dword ptr [ebp - 0x30], edx
        call GameGetModelInfo
        mov dword ptr [ebp - 4], eax
        mov dword ptr [ebp + 0x10], 0
        mov eax, dword ptr [ebp - 4]
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [ebp + 0x10], edx
        mov edi, dword ptr [ebp + 0x10]
        test edi, edi
        je Lb6252
        mov al, byte ptr [ebp + 0x1c]
        test al, al
        mov esi, dword ptr [ebp + 0x14]
        je Lb61ab
        mov ecx, dword ptr [esi + 4]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esi + 8]
        mov dword ptr [ebp - 0x14], ecx
        mov dword ptr [ebp - 0x18], eax
        mov eax, dword ptr [edi + 0x24]
        lea ecx, [ebp - 0x18]
        push ecx
        mov dword ptr [ebp - 0x10], edx
        mov dword ptr [ebp - 0xc], eax
        call GameCameraSphereQuery
        add esp, 4
        test eax, eax
        je Lb6252
    Lb61ab:
        mov eax, dword ptr [ebp + 8]
        fld dword ptr [eax]
        mov dword ptr [ebp - 0x2c], 0
        fsub dword ptr [esi]
        mov dword ptr [ebp - 0x28], 0
        mov dword ptr [ebp - 0x24], 0
        lea edx, [ebp - 0x2c]
        fstp dword ptr [ebp - 0x4c]
        mov dword ptr [ebp + 0x1c], edx
        fld dword ptr [eax + 4]
        fsub dword ptr [esi + 4]
        fstp dword ptr [ebp - 0x48]
        fld dword ptr [eax + 8]
        mov eax, dword ptr [ebp + 0xc]
        fsub dword ptr [esi + 8]
        fstp dword ptr [ebp - 0x44]
        fld dword ptr [eax]
        fsub dword ptr [esi]
        fstp dword ptr [ebp - 0x3c]
        fld dword ptr [eax + 4]
        fsub dword ptr [esi + 4]
        fstp dword ptr [ebp - 0x38]
        fld dword ptr [eax + 8]
        fsub dword ptr [esi + 8]
        fstp dword ptr [ebp - 0x34]
        fld dword ptr [edi + 0x24]
        fcom dword ptr [real_3f000000]
        fnstsw ax
        test ah, 5
        jp Lb6218
        fstp st(0)
        fld dword ptr [real_3f000000]
        jmp Lb6225
    Lb6218:
        fcom dword ptr [real_3f800000]
        fnstsw ax
        test ah, 5
        jp Lb622b
    Lb6225:
        fmul dword ptr [real_3fc00000]
    Lb622b:
        fmul dword ptr [ebp + 0x18]
        fstp dword ptr [ebp - 0x20]
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp - 8]
        mov edx, 0x417470
        call edx
        pop edx
        pop edx
        mov byte ptr [g_gameLineSphereResult], al
        mov al, byte ptr [g_gameLineSphereResult]
        pop edi
        pop esi
        mov esp, ebp
        pop ebp
        ret 0x18
    Lb6252:
        pop edi
        xor al, al
        pop esi
        mov esp, ebp
        pop ebp
        ret 0x18
    }
    // clang-format on
}
#else
// 0x000b6110
BYTE __stdcall GameTestEntityLineSphere(const CVector* origin, const CVector* end, void* backend, const CVector* centre, float scale, BYTE cameraCheck)
{
    struct Sphere
    {
        CVector centre;
        float radius;
    };
    struct ColSphere
    {
        CVector centre;
        float radius;
        BYTE surface, piece, lighting, light;
    };
    if (!backend || !*(void**)((BYTE*)backend + 0x14))
        return false;
    float line[8];
    float* pLine = line;
    memset(line, 0, sizeof(line));
    void* modelInfo = GameGetModelInfo(*(short*)((BYTE*)backend + 0x22));
    BYTE* collision = 0;
    // clang-format off
    __asm
    {
        mov eax, modelInfo
        mov edx, [eax+0x14]
        mov collision, edx
    }
    // clang-format on
    if (!collision)
        return false;
    ColSphere sphere;
    Sphere cameraSphere;
    if (cameraCheck)
    {
        cameraSphere.centre.x = centre->x;
        cameraSphere.centre.y = centre->y;
        cameraSphere.centre.z = centre->z;
        cameraSphere.radius = *(float*)(collision + 0x24);
        if (!GameCameraSphereQuery(&cameraSphere))
            return false;
    }
    line[0] = origin->x - centre->x;
    sphere.centre.x = 0;
    sphere.centre.y = 0;
    sphere.centre.z = 0;
    ColSphere* pSphere = &sphere;
    line[1] = origin->y - centre->y;
    line[2] = origin->z - centre->z;
    line[4] = end->x - centre->x;
    line[5] = end->y - centre->y;
    line[6] = end->z - centre->z;
    float radius = *(float*)(collision + 0x24);
    if (radius < 0.5f)
        radius = 0.5f;
    if (radius < 1.0f)
        radius *= 1.5f;
    sphere.radius = radius * scale;
    // clang-format off
    __asm
    {
        push pSphere
        push pLine
        mov edx, 0x417470
        call edx
        pop edx
        pop edx
        mov g_gameLineSphereResult, al
    }
    // clang-format on
    return g_gameLineSphereResult;
}
#endif

// Raw GTA backend, sequential position publication and live matrix reloads.
// 0x000b6260
__declspec(naked) void GameGetBackendPositionAndHeading(void* entity, CVector* position, float* heading)
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov ecx, dword ptr [eax + 0x14]
        test ecx, ecx
        je placement_b62cd
        mov edx, dword ptr [ecx + 0x30]
        mov ecx, dword ptr [esp + 8]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x14]
        mov edx, dword ptr [edx + 0x34]
        mov dword ptr [ecx + 4], edx
        mov edx, dword ptr [eax + 0x14]
        mov edx, dword ptr [edx + 0x38]
        mov dword ptr [ecx + 8], edx
        mov eax, dword ptr [eax + 0x14]
        fld dword ptr [eax + 0x10]
        fchs
        fld dword ptr [eax + 0x14]
        fpatan
        fmul g_entityRadiansToDegrees
        fcom g_objectScaleLowerBoundAsm
        fnstsw ax
        test ah, 5
        jp placement_b62b3
        fadd g_anglePeriodAsm
        mov eax, dword ptr [esp + 0xc]
        fstp dword ptr [eax]
        ret
    placement_b62b3:
        fcom g_anglePeriodAsm
        fnstsw ax
        test ah, 1
        jne placement_b62c6
        fsub g_anglePeriodAsm
    placement_b62c6:
        mov eax, dword ptr [esp + 0xc]
        fstp dword ptr [eax]
        ret
    placement_b62cd:
        mov edx, dword ptr [eax + 4]
        mov ecx, dword ptr [esp + 8]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 8]
        mov dword ptr [ecx + 4], edx
        mov edx, dword ptr [eax + 0xc]
        mov dword ptr [ecx + 8], edx
        mov eax, dword ptr [eax + 0x10]
        mov ecx, dword ptr [esp + 0xc]
        mov dword ptr [ecx], eax
        ret
    }
    // clang-format on
}

#if defined(MATCHING)
// 0x000b62f0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) BOOL GameCopyBackendBoneMatrix(void* entity, CMatrix* out, int bone)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x14
        mov eax, dword ptr [ebp + 8]
        test eax, eax
        push esi
        push edi
        je Lb630e
        cmp dword ptr [eax], 0x863c40
        je Lb630e
        mov eax, dword ptr [eax + 0x18]
        test eax, eax
        jne Lb6316
    Lb630e:
        xor eax, eax
        pop edi
        pop esi
        mov esp, ebp
        pop ebp
        ret
    Lb6316:
        mov dword ptr [ebp - 0xc], eax
        cmp dword ptr [g_gameVersion], 1
        mov dword ptr [ebp - 8], 0
        mov dword ptr [ebp - 4], 0x734a40
        mov dword ptr [ebp + 8], 0x7c51a0
        je Lb633e
        mov dword ptr [ebp + 8], 0x7c51e0
    Lb633e:
        push dword ptr [ebp - 0xc]
        mov edx, dword ptr [ebp - 4]
        call edx
        pop edx
        mov dword ptr [ebp - 8], eax
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp - 8]
        mov edx, dword ptr [ebp + 8]
        call edx
        pop edx
        pop edx
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp - 8]
        mov edx, dword ptr [eax + 8]
        mov dword ptr [ebp - 0x14], edx
        mov eax, dword ptr [ebp - 0x10]
        mov esi, dword ptr [ebp - 0x14]
        mov edi, dword ptr [ebp + 0xc]
        shl eax, 6
        add esi, eax
        mov ecx, 0x10
        rep movsd
        pop edi
        mov eax, 1
        pop esi
        mov esp, ebp
        pop ebp
        ret
    }
    // clang-format on
}
#else
// 0x000b62f0
BOOL GameCopyBackendBoneMatrix(void* entity, CMatrix* out, int bone)
{
    if (!entity || *(DWORD*)entity == 0x863c40)
        return FALSE;
    void* clump = *(void**)((BYTE*)entity + 0x18);
    if (!clump)
        return FALSE;
    DWORD getter = 0x734a40;
    BYTE* hierarchy = 0;
    // GTA SA virtual addresses
    DWORD indexTarget = 0x7c51a0;
    if (g_gameVersion != 1)
        indexTarget = 0x7c51e0;
    DWORD index;
    DWORD matrices;
    // clang-format off
    __asm {
        push clump
        mov edx, getter
        call edx
        pop edx
        mov hierarchy, eax
        push bone
        push hierarchy
        mov edx, indexTarget
        call edx
        pop edx
        pop edx
        mov index, eax
        mov eax, hierarchy
        mov edx, [eax + 8]
        mov matrices, edx
    }
    // clang-format on
    memcpy(out, (BYTE*)matrices + index * 64, 64);
    return TRUE;
}
#endif

// 0x000b6390
void* __cdecl GameCreateCollisionModel()
{
    void* collision = 0;
    // GTA SA virtual addresses: allocator 0x0040fc30 and thiscall constructor 0x0040fb60
    // clang-format off
    __asm {
        push 0x30
        mov edx, 0x40fc30
        call edx
        mov collision, eax
        pop edx
        mov ecx, eax
        mov edx, 0x40fb60
        call edx
    }
    // clang-format on
    return collision;
}

#if defined(MATCHING)
// 0x000b63c0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) BOOL __cdecl GameLoadCollisionData(const void* data, DWORD dataLength, void* collision)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        mov eax, dword ptr [ebp + 8]
        mov eax, dword ptr [eax + 4]
        cmp eax, dword ptr [ebp + 0xc]
        jbe Lb63d2
        xor eax, eax
        pop ebp
        ret
    Lb63d2:
        sub eax, 0x18
        mov dword ptr [ebp + 0xc], eax
        add dword ptr [ebp + 8], 0x20
        push 0
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 8]
        mov edx, 0x537ce0
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
        mov eax, 1
        pop ebp
        ret
    }
    // clang-format on
}
#else
// 0x000b63c0
BOOL __cdecl GameLoadCollisionData(const void* data, DWORD dataLength, void* collision)
{
    DWORD encoded = *((const DWORD*)data + 1);
    if (encoded > dataLength)
        return FALSE;
    // native subtraction may underflow
    dataLength = encoded - 0x18;
    data = (const BYTE*)data + 0x20;
    // clang-format off
    __asm {
        push 0
        push collision
        push dataLength
        push data
        mov edx, 0x537ce0
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
    return TRUE;
}
#endif

// 0x000b6610
#if defined(MATCHING)
extern "C" void fn_4fd143b53a();
#pragma comment(linker, "/alternatename:_fn_4fd143b53a=??3@YAXPAX@Z")
extern "C" void fn_75d0f219b4();
#pragma comment(linker, "/alternatename:_fn_75d0f219b4=??2@YAPAXI@Z")
__declspec(naked) void GameParseStreamData(const void* data, DWORD length, void* destination)
{
    static const char str_73b9375bd9[] = "particle";
    __asm
    {
    sub esp, 0x130
    push ebx
    push ebp
    push esi
    push 0x17
    call fn_75d0f219b4
    xor ebx, ebx
    add esp, 4
    cmp eax, ebx
    je Lb6652
    mov ecx, dword ptr [esp + 0x140]
    mov edx, dword ptr [esp + 0x144]
    mov dword ptr [eax], ecx
    mov dword ptr [eax + 8], edx
    mov dword ptr [eax + 4], ebx
    mov byte ptr [eax + 0xc], bl
    mov byte ptr [eax + 0xd], bl
    mov byte ptr [eax + 0x16], bl
    mov dword ptr [eax + 0x12], ebx
    mov dword ptr [eax + 0xe], ebx
    mov ebp, eax
    jmp Lb6654
Lb6652:
    xor ebp, ebp
Lb6654:
    push 4
    lea eax, [esp + 0x18]
    xor esi, esi
    mov dword ptr [esp + 0x18], esi
    push eax
    mov ecx, ebp
    mov dword ptr [esp + 0x1c], ebx
    call CModelFileStream::Read
    mov eax, dword ptr [esp + 0x14]
    cmp eax, ebx
    je Lb6b9e
    cmp eax, 0x80
    ja Lb6b9e
    push edi
    mov edi, eax
Lb6686:
    cmp byte ptr [ebp + 0xc], bl
    jne Lb66f9
    push 0xc
    lea ecx, [esp + 0x40]
    push ecx
    mov ecx, ebp
    call CModelFileStream::Read
    push 4
    lea edx, [esp + 0x1c]
    push edx
    mov ecx, ebp
    mov dword ptr [esp + 0x20], ebx
    call CModelFileStream::Read
    push 4
    lea eax, [esp + 0x20]
    push eax
    mov ecx, ebp
    mov dword ptr [esp + 0x24], ebx
    call CModelFileStream::Read
    mov eax, dword ptr [esp + 0x18]
    cmp eax, ebx
    mov ecx, dword ptr [esp + 0x1c]
    jne Lb66d3
    cmp ecx, 0x50
    je Lb66dd
    cmp ecx, 0x4c
    jmp Lb66db
Lb66d3:
    cmp eax, 0xa
    jne Lb66de
    cmp ecx, 0x28
Lb66db:
    jne Lb66de
Lb66dd:
    inc esi
Lb66de:
    mov eax, dword ptr [ebp + 4]
    add eax, ecx
    mov ecx, dword ptr [ebp + 8]
    cmp eax, ecx
    jae Lb66ef
    mov dword ptr [ebp + 4], eax
    jmp Lb66f6
Lb66ef:
    mov dword ptr [ebp + 4], ecx
    mov byte ptr [ebp + 0xc], 1
Lb66f6:
    dec edi
    jne Lb6686
Lb66f9:
    cmp esi, ebx
    mov dword ptr [esp + 0x18], esi
    je Lb6b93
    mov ecx, esi
    shl ecx, 6
    add ecx, 4
    push ecx
    push 1
    call calloc
    add esp, 8
    mov edi, eax
    mov dword ptr [edi], esi
    push 4
    lea edx, [esp + 0x28]
    push edx
    mov ecx, ebp
    mov dword ptr [esp + 0x40], edi
    lea esi, [edi + 4]
    mov dword ptr [esp + 0x28], ebx
    mov dword ptr [ebp + 4], ebx
    mov byte ptr [ebp + 0xc], bl
    mov dword ptr [esp + 0x2c], ebx
    call CModelFileStream::Read
    mov dword ptr [esp + 0x1c], esi
Lb6743:
    cmp byte ptr [ebp + 0xc], bl
    jne Lb6b53
    push 0xc
    lea eax, [esp + 0x40]
    push eax
    mov ecx, ebp
    call CModelFileStream::Read
    push 4
    lea ecx, [esp + 0x38]
    push ecx
    mov ecx, ebp
    mov dword ptr [esp + 0x3c], ebx
    call CModelFileStream::Read
    push 4
    lea edx, [esp + 0x18]
    push edx
    mov ecx, ebp
    mov dword ptr [esp + 0x1c], ebx
    call CModelFileStream::Read
    mov eax, dword ptr [esp + 0x34]
    cmp eax, ebx
    mov esi, dword ptr [esp + 0x14]
    jne Lb6a74
    cmp esi, 0x50
    je Lb679c
    cmp esi, 0x4c
    jne Lb6b2d
Lb679c:
    mov edx, dword ptr [esp + 0x44]
    xor eax, eax
    mov ecx, 0xe
    lea edi, [esp + 0x48]
    rep stosd
    mov eax, dword ptr [esp + 0x3c]
    mov ecx, dword ptr [esp + 0x40]
    mov dword ptr [esp + 0x48], eax
    push 4
    lea eax, [esp + 0x18]
    mov dword ptr [esp + 0x50], ecx
    push eax
    mov ecx, ebp
    mov dword ptr [esp + 0x58], edx
    mov dword ptr [esp + 0x5c], ebx
    mov dword ptr [esp + 0x1c], ebx
    call CModelFileStream::Read
    mov ecx, dword ptr [esp + 0x14]
    push 4
    lea edx, [esp + 0x34]
    mov dword ptr [esp + 0x5c], ecx
    push edx
    mov ecx, ebp
    mov dword ptr [esp + 0x38], 0
    call CModelFileStream::Read
    mov eax, dword ptr [esp + 0x30]
    push 4
    lea ecx, [esp + 0x2c]
    push ecx
    mov ecx, ebp
    mov dword ptr [esp + 0x64], eax
    mov dword ptr [esp + 0x30], 0
    call CModelFileStream::Read
    mov edx, dword ptr [esp + 0x28]
    push 4
    lea eax, [esp + 0x30]
    push eax
    mov ecx, ebp
    mov dword ptr [esp + 0x68], edx
    mov dword ptr [esp + 0x34], 0
    call CModelFileStream::Read
    mov ecx, dword ptr [esp + 0x2c]
    push 4
    lea edx, [esp + 0x28]
    mov dword ptr [esp + 0x68], ecx
    push edx
    mov ecx, ebp
    mov dword ptr [esp + 0x2c], 0
    call CModelFileStream::Read
    mov eax, dword ptr [esp + 0x24]
    push 1
    lea ecx, [esp + 0x17]
    push ecx
    mov ecx, ebp
    mov dword ptr [esp + 0x70], eax
    mov byte ptr [esp + 0x1b], bl
    call CModelFileStream::Read
    mov dl, byte ptr [esp + 0x13]
    push 1
    lea eax, [esp + 0x17]
    push eax
    mov ecx, ebp
    mov byte ptr [esp + 0x76], dl
    mov byte ptr [esp + 0x1b], bl
    call CModelFileStream::Read
    mov cl, byte ptr [esp + 0x13]
    push 1
    lea edx, [esp + 0x17]
    mov byte ptr [esp + 0x73], cl
    push edx
    mov ecx, ebp
    mov byte ptr [esp + 0x1b], bl
    call CModelFileStream::Read
    mov al, byte ptr [esp + 0x13]
    push 1
    lea ecx, [esp + 0x17]
    push ecx
    mov ecx, ebp
    mov byte ptr [esp + 0x78], al
    mov byte ptr [esp + 0x1b], bl
    call CModelFileStream::Read
    mov dl, byte ptr [esp + 0x13]
    push 1
    lea eax, [esp + 0x16]
    push eax
    mov ecx, ebp
    mov byte ptr [esp + 0x79], dl
    mov byte ptr [esp + 0x1a], bl
    call CModelFileStream::Read
    xor eax, eax
    mov ecx, 0x10
    lea edi, [esp + 0xb8]
    rep stosd
    stosb
    xor eax, eax
    mov ecx, 0x10
    lea edi, [esp + 0xfc]
    rep stosd
    push 0x18
    lea ecx, [esp + 0xbc]
    push ecx
    mov ecx, ebp
    stosb
    call CModelFileStream::Read
    push 0x18
    lea edx, [esp + 0x100]
    push edx
    mov ecx, ebp
    call CModelFileStream::Read
    push 1
    lea eax, [esp + 0x17]
    push eax
    mov ecx, ebp
    mov byte ptr [esp + 0x1b], bl
    call CModelFileStream::Read
    mov cl, byte ptr [esp + 0x13]
    push 1
    lea edx, [esp + 0x17]
    mov byte ptr [esp + 0x76], cl
    push edx
    mov ecx, ebp
    mov byte ptr [esp + 0x1b], bl
    call CModelFileStream::Read
    movzx ax, byte ptr [esp + 0x13]
    movzx cx, byte ptr [esp + 0x12]
    push 1
    mov byte ptr [esp + 0x16], bl
    shl eax, 8
    add eax, ecx
    cmp esi, 0x50
    mov word ptr [esp + 0x70], ax
    jne Lb69c9
    lea edx, [esp + 0x16]
    push edx
    mov ecx, ebp
    call CModelFileStream::Read
    mov al, byte ptr [esp + 0x12]
    push 1
    lea ecx, [esp + 0x16]
    push ecx
    mov ecx, ebp
    mov byte ptr [esp + 0x7b], al
    mov byte ptr [esp + 0x1a], bl
    call CModelFileStream::Read
    mov dl, byte ptr [esp + 0x12]
    push 1
    lea eax, [esp + 0x16]
    push eax
    mov ecx, ebp
    mov byte ptr [esp + 0x7c], dl
    mov byte ptr [esp + 0x1a], bl
    call CModelFileStream::Read
    mov cl, byte ptr [esp + 0x12]
    push 1
    lea edx, [esp + 0x16]
    mov byte ptr [esp + 0x79], cl
    push edx
    mov ecx, ebp
    mov byte ptr [esp + 0x1a], bl
    call CModelFileStream::Read
    push 1
    lea eax, [esp + 0x16]
    mov byte ptr [esp + 0x16], bl
    push eax
    jmp Lb69db
Lb69c9:
    lea ecx, [esp + 0x16]
    mov byte ptr [esp + 0x77], bl
    mov byte ptr [esp + 0x78], bl
    mov byte ptr [esp + 0x79], 0x64
    push ecx
Lb69db:
    mov ecx, ebp
    call CModelFileStream::Read
    lea eax, [esp + 0xb8]
    lea edx, [eax + 1]
    _emit 0x8d
    _emit 0x64
    _emit 0x24
    _emit 0x00 // lea esp, [esp]
Lb69f0:
    mov cl, byte ptr [eax]
    inc eax
    cmp cl, bl
    jne Lb69f0
    sub eax, edx
    mov dword ptr [esp + 0x14], eax
    je Lb6a18
    lea edx, [esp + 0xb8]
    push edx
    push offset str_73b9375bd9
    call GameLoadDictionaryTexture
    add esp, 8
    mov dword ptr [esp + 0x78], eax
Lb6a18:
    lea eax, [esp + 0xfc]
    lea edx, [eax + 1]
Lb6a22:
    mov cl, byte ptr [eax]
    inc eax
    cmp cl, bl
    jne Lb6a22
    sub eax, edx
    mov dword ptr [esp + 0x14], eax
    je Lb6a4a
    lea eax, [esp + 0xfc]
    push eax
    push offset str_73b9375bd9
    call GameLoadDictionaryTexture
    add esp, 8
    mov dword ptr [esp + 0x7c], eax
Lb6a4a:
    mov eax, dword ptr [esp + 0x1c]
    mov ecx, 0xe
    lea esi, [esp + 0x48]
    mov edi, eax
    rep movsd
Lb6a5b:
    mov edx, dword ptr [esp + 0x20]
    mov edi, dword ptr [esp + 0x38]
    inc edx
    add eax, 0x40
    mov dword ptr [esp + 0x20], edx
    mov dword ptr [esp + 0x1c], eax
    jmp Lb6b45
Lb6a74:
    cmp eax, 0xa
    jne Lb6b2d
    cmp esi, 0x28
    jne Lb6b2d
    mov edx, dword ptr [esp + 0x40]
    xor eax, eax
    mov ecx, 0xd
    lea edi, [esp + 0x80]
    rep stosd
    mov ecx, dword ptr [esp + 0x3c]
    stosb
    mov eax, dword ptr [esp + 0x44]
    mov dword ptr [esp + 0x80], ecx
    push 0xc
    lea ecx, [esp + 0x94]
    push ecx
    mov ecx, ebp
    mov dword ptr [esp + 0x8c], edx
    mov dword ptr [esp + 0x90], eax
    mov dword ptr [esp + 0x94], 0xa
    call CModelFileStream::Read
    push 0xc
    lea edx, [esp + 0xa0]
    push edx
    mov ecx, ebp
    call CModelFileStream::Read
    push 0xc
    lea eax, [esp + 0xac]
    push eax
    mov ecx, ebp
    call CModelFileStream::Read
    push 4
    lea ecx, [esp + 0x18]
    push ecx
    mov ecx, ebp
    mov dword ptr [esp + 0x1c], ebx
    call CModelFileStream::Read
    mov eax, dword ptr [esp + 0x1c]
    mov dl, byte ptr [esp + 0x14]
    mov byte ptr [esp + 0xb4], dl
    mov ecx, 0xd
    lea esi, [esp + 0x80]
    mov edi, eax
    rep movsd
    movsb
    jmp Lb6a5b
Lb6b2d:
    mov eax, dword ptr [ebp + 4]
    mov ecx, dword ptr [ebp + 8]
    add eax, esi
    cmp eax, ecx
    jae Lb6b3e
    mov dword ptr [ebp + 4], eax
    jmp Lb6b45
Lb6b3e:
    mov dword ptr [ebp + 4], ecx
    mov byte ptr [ebp + 0xc], 1
Lb6b45:
    mov eax, dword ptr [esp + 0x18]
    cmp dword ptr [esp + 0x20], eax
    jne Lb6743
Lb6b53:
    mov eax, dword ptr [esp + 0x20]
    cmp eax, ebx
    jbe Lb6b69
    mov ecx, dword ptr [esp + 0x14c]
    mov dword ptr [edi], eax
    mov dword ptr [ecx + 0x78], edi
    jmp Lb6b72
Lb6b69:
    push edi
    call free
    add esp, 4
Lb6b72:
    cmp byte ptr [ebp + 0xd], bl
    je Lb6b8a
    mov eax, dword ptr [ebp]
    cmp eax, ebx
    je Lb6b8a
    push eax
    call free
    add esp, 4
    mov dword ptr [ebp], ebx
Lb6b8a:
    push ebp
    call fn_4fd143b53a
    add esp, 4
Lb6b93:
    pop edi
Lb6b94:
    pop esi
    pop ebp
    pop ebx
    add esp, 0x130
    ret
Lb6b9e:
    cmp ebp, ebx
    je Lb6b94
    cmp byte ptr [ebp + 0xd], bl
    je Lb6bba
    mov eax, dword ptr [ebp]
    cmp eax, ebx
    je Lb6bba
    push eax
    call free
    add esp, 4
    mov dword ptr [ebp], ebx
Lb6bba:
    push ebp
    call fn_4fd143b53a
    add esp, 4
    pop esi
    pop ebp
    pop ebx
    add esp, 0x130
    ret
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        CModelFileStream* reader = new CModelFileStream((BYTE*)data, length);
        DWORD selected = 0;
        DWORD count = reader->ReadDword();
        if (count == 0 || count > 128)
        {
            delete reader;
            goto c_end;
        }
        for (DWORD i = count; i != 0; i--)
        {
            if (reader->HasEnded())
                break;
            BYTE position[12];
            reader->Read(position, 12);
            DWORD type = reader->ReadDword();
            DWORD size = reader->ReadDword();
            if (type == 0)
            {
                if (size == 80 || size == 76)
                    ++selected;
            }
            else if (type == 10 && size == 40)
                ++selected;
            reader->Skip(size);
        }
        if (!selected)
            goto c_end; // native leaks the reader on this path
        BYTE* result = (BYTE*)calloc(1, selected * 64 + 4);
        *(DWORD*)result = selected;
        BYTE* entries = result + 4;
        DWORD written = 0;
        reader->Reset();
        reader->ReadDword();
        do
        {
            if (reader->HasEnded())
                break;
            BYTE position[12];
            reader->Read(position, 12);
            DWORD type = reader->ReadDword();
            DWORD size = reader->ReadDword();
            if (type == 0 && (size == 80 || size == 76))
            {
                BYTE effect[56];
                memset(effect, 0, sizeof(effect));
                memcpy(effect, position, 12);
                *(DWORD*)(effect + 12) = type;
                *(DWORD*)(effect + 16) = reader->ReadDword(); // color
                *(float*)(effect + 20) = reader->ReadFloat();
                *(float*)(effect + 24) = reader->ReadFloat();
                *(float*)(effect + 28) = reader->ReadFloat();
                *(float*)(effect + 32) = reader->ReadFloat();
                effect[38] = reader->ReadByte();
                effect[39] = reader->ReadByte();
                effect[40] = reader->ReadByte();
                effect[41] = reader->ReadByte();
                BYTE low = reader->ReadByte();
                char first[65], second[65];
                memset(first, 0, sizeof(first));
                memset(second, 0, sizeof(second));
                reader->Read(first, 24);
                reader->Read(second, 24);
                effect[42] = reader->ReadByte();
                BYTE high = reader->ReadByte();
                *(WORD*)(effect + 36) = (high << 8) + low;
                if (size == 80)
                {
                    effect[43] = reader->ReadByte();
                    effect[44] = reader->ReadByte();
                    effect[45] = reader->ReadByte();
                    reader->ReadByte();
                }
                else
                {
                    effect[43] = 0;
                    effect[44] = 0;
                    effect[45] = 100;
                }
                reader->ReadByte();
                if (strlen(first))
                    *(void**)(effect + 48) = GameLoadDictionaryTexture("particle", first);
                if (strlen(second))
                    *(void**)(effect + 52) = GameLoadDictionaryTexture("particle", second);
                memcpy(entries + written * 64, effect, 56);
                ++written;
            }
            else if (type == 10 && size == 40)
            {
                BYTE effect[53];
                memset(effect, 0, sizeof(effect));
                memcpy(effect, position, 12);
                *(DWORD*)(effect + 12) = 10;
                reader->Read(effect + 16, 12);
                reader->Read(effect + 28, 12);
                reader->Read(effect + 40, 12);
                effect[52] = (BYTE)reader->ReadDword();
                memcpy(entries + written * 64, effect, 53);
                ++written;
            }
            else
                reader->Skip(size);
        }
        while (written != selected);
        if (written > 0)
        {
            *(DWORD*)result = written;
            *(void**)((BYTE*)destination + 0x78) = result;
        }
        else
            free(result);
        delete reader;
    c_end:;
    }
}
#else
// 0x000b6610
void GameParseStreamData(const void* data, DWORD length, void* destination)
{
    CModelFileStream* reader = new CModelFileStream((BYTE*)data, length);
    DWORD selected = 0;
    DWORD count = reader->ReadDword();
    if (count == 0 || count > 128)
    {
        delete reader;
        return;
    }
    for (DWORD i = count; i != 0; i--)
    {
        if (reader->HasEnded())
            break;
        BYTE position[12];
        reader->Read(position, 12);
        DWORD type = reader->ReadDword();
        DWORD size = reader->ReadDword();
        if (type == 0)
        {
            if (size == 80 || size == 76)
                ++selected;
        }
        else if (type == 10 && size == 40)
            ++selected;
        reader->Skip(size);
    }
    if (!selected)
        return; // native leaks the reader on this path
    BYTE* result = (BYTE*)calloc(1, selected * 64 + 4);
    *(DWORD*)result = selected;
    BYTE* entries = result + 4;
    DWORD written = 0;
    reader->Reset();
    reader->ReadDword();
    do
    {
        if (reader->HasEnded())
            break;
        BYTE position[12];
        reader->Read(position, 12);
        DWORD type = reader->ReadDword();
        DWORD size = reader->ReadDword();
        if (type == 0 && (size == 80 || size == 76))
        {
            BYTE effect[56];
            memset(effect, 0, sizeof(effect));
            memcpy(effect, position, 12);
            *(DWORD*)(effect + 12) = type;
            *(DWORD*)(effect + 16) = reader->ReadDword(); // color
            *(float*)(effect + 20) = reader->ReadFloat();
            *(float*)(effect + 24) = reader->ReadFloat();
            *(float*)(effect + 28) = reader->ReadFloat();
            *(float*)(effect + 32) = reader->ReadFloat();
            effect[38] = reader->ReadByte();
            effect[39] = reader->ReadByte();
            effect[40] = reader->ReadByte();
            effect[41] = reader->ReadByte();
            BYTE low = reader->ReadByte();
            char first[65], second[65];
            memset(first, 0, sizeof(first));
            memset(second, 0, sizeof(second));
            reader->Read(first, 24);
            reader->Read(second, 24);
            effect[42] = reader->ReadByte();
            BYTE high = reader->ReadByte();
            *(WORD*)(effect + 36) = (high << 8) + low;
            if (size == 80)
            {
                effect[43] = reader->ReadByte();
                effect[44] = reader->ReadByte();
                effect[45] = reader->ReadByte();
                reader->ReadByte();
            }
            else
            {
                effect[43] = 0;
                effect[44] = 0;
                effect[45] = 100;
            }
            reader->ReadByte();
            if (strlen(first))
                *(void**)(effect + 48) = GameLoadDictionaryTexture("particle", first);
            if (strlen(second))
                *(void**)(effect + 52) = GameLoadDictionaryTexture("particle", second);
            memcpy(entries + written * 64, effect, 56);
            ++written;
        }
        else if (type == 10 && size == 40)
        {
            BYTE effect[53];
            memset(effect, 0, sizeof(effect));
            memcpy(effect, position, 12);
            *(DWORD*)(effect + 12) = 10;
            reader->Read(effect + 16, 12);
            reader->Read(effect + 28, 12);
            reader->Read(effect + 40, 12);
            effect[52] = (BYTE)reader->ReadDword();
            memcpy(entries + written * 64, effect, 53);
            ++written;
        }
        else
            reader->Skip(size);
    }
    while (written != selected);
    if (written > 0)
    {
        *(DWORD*)result = written;
        *(void**)((BYTE*)destination + 0x78) = result;
    }
    else
        free(result);
    delete reader;
}
#endif

// 0x000b6440
__declspec(naked) void __stdcall GameBuildAimUpVector(const CVector* direction, CVector* up)
{
    // clang-format off
    __asm {
        mov ecx,[esp+4]
        fld dword ptr [ecx]
        mov eax,[esp+8]
        fld dword ptr [ecx+4]
        fpatan
        fsub qword ptr [g_aimVectorHalfPi]
        fld st(0)
        fsin
        fxch st(1)
        fcos
        fld dword ptr [ecx+4]
        fmul dword ptr [g_objectScaleLowerBoundAsm]
        fld st(1)
        fmul dword ptr [ecx+8]
        fsubp st(1),st(0)
        fstp dword ptr [eax]
        fld st(1)
        fmul dword ptr [ecx+8]
        fld dword ptr [ecx]
        fmul dword ptr [g_objectScaleLowerBoundAsm]
        fsubp st(1),st(0)
        fstp dword ptr [eax+4]
        fmul dword ptr [ecx]
        fxch st(1)
        fmul dword ptr [ecx+4]
        fsubp st(1),st(0)
        fstp dword ptr [eax+8]
        ret 8
    }
    // clang-format on
}

// 0x000b6490
BOOL __stdcall GameIsVehicleInStreamingArea(void* vehicle)
{
    g_gameLocalPedMatrix = *(DWORD*)(*(DWORD*)0xb7cd98 + 0x14);
    g_gameVehicleMatrix = *(DWORD*)((BYTE*)vehicle + 0x14);
    if (g_gameLocalPedMatrix && g_gameVehicleMatrix)
    {
        float* local = (float*)(g_gameLocalPedMatrix + 0x30);
        float* position = (float*)(g_gameVehicleMatrix + 0x30);
        float y1 = position[1], x1 = position[0], y2 = local[1], x2 = local[0];
        g_gameVehicleDistanceSquared = (x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1);
        if (g_gameVehicleDistanceSquared <= g_gameStreamingDistanceSquared)
        {
            float* target = position;
            BYTE visible = 0;
            // clang-format off
            __asm {
                push 0
                push target
                mov edx, 0x410ce0
                call edx
                mov visible, al
                pop edx
                pop edx
            }
            // clang-format on
            if (visible)
                return TRUE;
        }
    }
    return FALSE;
}

// Half cross-product and half(1+dot), then normalization; no opposite fallback.
// 0x000b6530
__declspec(naked) void GameQuaternionFromVectorsHalf(GameQuaternion* out, const CVector* from, const CVector* to)
{
    // clang-format off
    __asm {
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax + 4]
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax + 8]
        fsubp st(1),st
        fld dword ptr [ecx]
        fmul dword ptr [eax + 8]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax]
        fsubp st(1),st
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax]
        fld dword ptr [ecx]
        fmul dword ptr [eax + 4]
        fsubp st(1),st
        fstp dword ptr [esp + 8]
        fld dword ptr [eax]
        fmul dword ptr [ecx]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax + 8]
        faddp st(1),st
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax + 4]
        mov eax, dword ptr [esp + 0x10]
        push eax
        faddp st(1),st
        fstp dword ptr [esp + 0x18]
        fxch st(1)
        fmul g_textDrawHalf
        fstp dword ptr [eax + 4]
        fmul g_textDrawHalf
        fstp dword ptr [eax + 8]
        fld dword ptr [esp + 0xc]
        fmul g_textDrawHalf
        fstp dword ptr [eax + 0xc]
        fld dword ptr [esp + 0x18]
        fadd g_quaternionMatrixOne
        fmul g_textDrawHalf
        fstp dword ptr [eax]
        call GameQuaternionNormalize
        add esp, 0x10
        ret
    }
    // clang-format on
}

// 0x000b65c0
void GameQuaternionToMatrixComponents(const GameQuaternion* quaternion, CMatrix* matrix)
{
    GameQuaternionComponentsToMatrix(quaternion->w, quaternion->x, quaternion->y, quaternion->z, &matrix->right.x, &matrix->right.y, &matrix->right.z, &matrix->up.x, &matrix->up.y,
                                     &matrix->up.z, &matrix->at.x, &matrix->at.y, &matrix->at.z);
}

