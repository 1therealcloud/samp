#include "main.h"
#include "game/game.h"
#include "game/util.h"

#include <string.h>

// 0x0015535c
CVector g_rwPreviewAxes[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
// Raw return ABI: stack cleanup POPs intentionally overwrite backend EAX.
// GTA SA engine slot C97B24, entry+20; slot purpose remains unresolved.
// Two raw words are passed, and the final popped second word is returned.
// 0x000b0ff0
__declspec(naked) DWORD GameRwInvokeEngineSlot20(DWORD first, DWORD second)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        mov edx,0xc97b24
        mov eax,dword ptr [edx]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [eax + 0x20]
        pop eax
        pop eax
        pop ebp
        ret
    }
    // clang-format on
}

// GTA SA virtual address: 0x007498E0 (fixed).
// 0x000b1010
int GameRwCountClumpAtomics(void* clump)
{
    int result = 0;
    // clang-format off
    __asm {
        push clump
        mov edx,0x7498e0
        call edx
        pop edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// Native object tag must be1 before the raw +48 field is read.
// B5E30 establishes this field as the atomic render callback; keep raw view.
// 0x000b1030
void* GameRwQueryAtomic48(const void* object)
{
    const BYTE* bytes = (const BYTE*)object;
    return bytes && *bytes == 1 ? *(void* const*)(bytes + 0x48) : 0;
}

// Return the address at +7C, not the pointer stored there; tag1 only.
// 0x000b1050
void* GameRwQueryAtomic7c(void* object)
{
    BYTE* bytes = (BYTE*)object;
    return bytes && *bytes == 1 ? bytes + 0x7c : 0;
}

// Clear the observed collision slot only; no destructor or release is native.
// 0x000b1070
void GameClearModelCollision(int model)
{
    BYTE* info = (BYTE*)GameGetModelInfo(model);
    if (info)
        *(void**)(info + 0x14) = 0;
}

// GTA SA virtual address: 0x00749B70 (fixed).
// 0x000b1090
void* GameRwForAllAtomics(void* clump, GameRwObjectCallback callback, void* data)
{
    void* result = 0;
    DWORD target = 0x749b70;
    // clang-format off
    __asm {
        push data
        push callback
        push clump
        mov eax,target
        call eax
        mov result,eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual address: 0x007F1200; every non-USA version uses +0x40.
// 0x000b10c0
void* GameRwForAllFrameObjects(void* frame, GameRwObjectCallback callback, void* data)
{
    DWORD target = g_gameVersion == 1 ? 0x7f1200 : 0x7f1240;
    void* result;
    // clang-format off
    __asm {
        push data
        push callback
        push frame
        mov eax,target
        call eax
        mov result,eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual address74C800. Return input word, not backend result.
// 0x000b1100
__declspec(naked) void* GameRwUnlockGeometry(void* geometry)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push dword ptr [ebp + 0x8]
        mov eax,0x74c800
        call eax
        pop eax
        pop ebp
        ret
    }
    // clang-format on
}

// GTA SA virtual address74C7D0. Pass lock maskFFF, then return that word.
// 0x000b1110
__declspec(naked) DWORD GameRwLockGeometry(void* geometry)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push 0xfff
        push dword ptr [ebp + 0x8]
        mov eax,0x74c7d0
        call eax
        pop eax
        pop eax
        pop ebp
        ret
    }
    // clang-format on
}

// Nullable raw +34 read; no full backend object layout is inferred.
// 0x000b1130
void* __stdcall GameRwReadField34(const void* object)
{
    void* result = 0;
    if (object)
    {
        // Native RenderWare memory adapter; the backend slot is still opaque.
        // clang-format off
        __asm {
            mov eax,object
            mov edx,0x34
            lea esi,[edx+eax]
            mov eax,[esi]
            mov result,eax
        }
        // clang-format on
        return result;
    }
    return 0;
}

// 0x000b1170
void __stdcall GameRwReplaceField34(void* object, void* replacement)
{
    IUnknown* previous = 0;
    if (object)
    {
        // clang-format off
        __asm {
            mov eax,object
            mov edx,0x34
            lea esi,[edx+eax]
            mov eax,[esi]
            mov previous,eax
        }
        // clang-format on
        if (previous)
        {
            previous->Release();
            // clang-format off
            __asm {
                mov eax,object
                mov edx,0x34
                lea esi,[edx+eax]
                mov eax,replacement
                mov [esi],eax
            }
            // clang-format on
        }
    }
}

// 0x000b11c0
void* GameRwDumpAtomicMaterials(void* object, void* data)
{
    BYTE* atomic = (BYTE*)object;
    if (atomic[0] == 1)
    {
        if (*(void**)(atomic + 0x18))
        {
            int count = *(int*)(*(BYTE**)(atomic + 0x18) + 0x24);
            if (g_pChat)
                g_pChat->AddDebugMessage(g_rwMaterialCountText, count);
            for (int i = 0; i < count; ++i)
            {
                BYTE* geometry = *(BYTE**)(atomic + 0x18);
                BYTE* material = (*(BYTE***)(geometry + 0x20))[i];
                if (material)
                {
                    BYTE* texture = *(BYTE**)material;
                    if (texture)
                    {
                        if (g_pChat)
                            g_pChat->AddDebugMessage(g_rwMaterialNameText, i, (char*)texture + 0x10);
                    }
                    else if (g_pChat)
                        g_pChat->AddDebugMessage(g_rwMaterialNullText, i);
                }
            }
        }
    }
    return object;
}

// 0x000b1260
void* __stdcall GameRwDumpObjectFrameMaterials(void* object)
{
    void* frame = *(void**)((BYTE*)object + 4);
    if (frame)
        frame = GameRwForAllFrameObjects(frame, GameRwDumpAtomicMaterials, 0);
    return frame;
}

// 0x000b1280
void* GameRwKeepType1Object(void* object, void* data)
{
    return *(BYTE*)object == 1 ? object : 0;
}

// 0x000b12a0
void* __stdcall GameRwEnumerateObjectFrameType1(void* object)
{
    void* frame = *(void**)((BYTE*)object + 4);
    if (!frame)
        return frame;
    return GameRwForAllFrameObjects(frame, GameRwKeepType1Object, 0);
}

// 0x000b12d0
void* GameRwCreateRaster(int width, int height, int depth, int flags)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7fb230 : 0x7fb270;
    // clang-format off
    __asm {
        push flags
        push depth
        push height
        push width
        mov edx,target
        call edx
        mov result,eax
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

// 0x000b1320
void* GameRwCreateTexture(void* raster)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7f37c0 : 0x7f3800;
    // clang-format off
    __asm {
        push raster
        mov edx,target
        call edx
        mov result,eax
        pop edx
    }
    // clang-format on
    return result;
}

// GTA SA virtual address: 0x007F3820; every non-USA version uses +0x40.
// 0x000b1360
void GameRwDestroyTexture(void* texture)
{
    DWORD target = g_gameVersion == 1 ? 0x7f3820 : 0x7f3860;
    // clang-format off
    __asm {
        push texture
        mov edx,target
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000b1390
void* GameRwCreateFrame()
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7f0410 : 0x7f0450;
    // clang-format off
    __asm {
        mov edx,target
        call edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual address: 0x007F05A0; every non-USA version uses +0x40.
// 0x000b13d0
void GameRwDestroyFrame(void* frame)
{
    DWORD target = g_gameVersion == 1 ? 0x7f05a0 : 0x7f05e0;
    // clang-format off
    __asm {
        push frame
        mov edx,target
        call edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual address: 0x00749DC0; every non-USA version uses +0x50.
// 0x000b1400
void GameRwDestroyAtomic(void* atomic)
{
    DWORD target = g_gameVersion == 1 ? 0x749dc0 : 0x749e10;
    // clang-format off
    __asm {
        push atomic
        mov edx,target
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000b1430
void* GameRwCreateCamera()
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7ee4f0 : 0x7ee530;
    // clang-format off
    __asm {
        mov edx,target
        call edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual address: 0x007FB020; every non-USA version uses +0x40.
// 0x000b1470
void GameRwDestroyRaster(void* raster)
{
    DWORD target = g_gameVersion == 1 ? 0x7fb020 : 0x7fb060;
    // clang-format off
    __asm {
        push raster
        mov edx,target
        call edx
        pop edx
    }
    // clang-format on
}

// Preserves raw EAX from the fixed GTA backend; argument meaning unresolved.
// GTA SA virtual address: 0x00705B60.
// 0x000b14a0
#pragma warning(push)
#pragma warning(disable : 4035)
DWORD GameCall705B60(DWORD argument)
{
    // result is left in eax
    // clang-format off
    __asm {
        push argument
        mov edx, 0x705b60
        call edx
        pop edx
    }
    // clang-format on
}

// Each entry snapshots GTA world slot C17038 once, and tests only that world.
// GTA SA virtual backend: 0x00750F20; non-USA fallback +0x50.
// 0x000b14b0
void GameRwWorldAddCamera(void* camera)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        DWORD target = g_gameVersion == 1 ? 0x750f20 : 0x750f70;
        // clang-format off
        __asm {
            push camera
            push world
            mov edx,target
            call edx
            pop edx
            pop edx
        }
        // clang-format on
    }
}

// GTA SA virtual address: 0x007EE340; every non-USA version uses +0x40.
// 0x000b14f0
void GameRwClearCamera(void* camera, const void* color, DWORD flags)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee340 : 0x7ee380;
    // clang-format off
    __asm {
        push flags
        push color
        push camera
        mov edx,target
        call edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual address: 0x007EE190; every non-USA version uses +0x40.
// 0x000b1520
void GameRwBeginCameraUpdate(void* camera)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee190 : 0x7ee1d0;
    // clang-format off
    __asm {
        push camera
        mov edx,target
        call edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual address: 0x007EE180; every non-USA version uses +0x40.
// 0x000b1550
void GameRwEndCameraUpdate(void* camera)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee180 : 0x7ee1c0;
    // clang-format off
    __asm {
        push camera
        mov edx,target
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000b1580
void GameRwSetObjectFrame(void* object, void* frame)
{
    DWORD target = g_gameVersion == 1 ? 0x804ef0 : 0x804f30;
    // clang-format off
    __asm {
        push frame
        push object
        mov edx,target
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b15b0
void GameRwSetCameraRasters(void* camera, void* color, void* depth)
{
    // clang-format off
    __asm {
        mov ebx,camera
        mov edx,color
        mov [ebx+0x60],edx
        mov edx,depth
        mov [ebx+0x64],edx
    }
    // clang-format on
}

// GTA SA virtual address: 0x00749B20; every non-USA version uses +0x50.
// 0x000b15d0
void GameRwRenderClump(void* clump)
{
    DWORD target = g_gameVersion == 1 ? 0x749b20 : 0x749b70;
    // clang-format off
    __asm {
        push clump
        mov edx,target
        call edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual backend: 0x00751300 (fixed for every version).
// 0x000b1600
void GameRwWorldAddClump(void* clump)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        // clang-format off
        __asm {
            push clump
            push world
            mov edx,0x751300
            call edx
            pop edx
            pop edx
        }
        // clang-format on
    }
}

// GTA SA virtual backend: 0x00751460 (fixed for every version).
// 0x000b1630
void GameRwWorldRemoveClump(void* clump)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        // clang-format off
        __asm {
            push clump
            push world
            mov edx,0x751460
            call edx
            pop edx
            pop edx
        }
        // clang-format on
    }
}

// GTA SA virtual backend: 0x0074F570 (fixed for every version).
// 0x000b1660
void GameRwWorldRender()
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        // clang-format off
        __asm {
            push world
            mov edx,0x74f570
            call edx
            pop edx
        }
        // clang-format on
    }
}

// 0x000b1680
void GameRwSetClipDistances(void* camera, float farClip, float nearClip)
{
    DWORD farAddress, nearAddress;
    if (g_gameVersion == 1)
    {
        farAddress = 0x7ee2a0;
        nearAddress = 0x7ee1d0;
    }
    else
    {
        farAddress = 0x7ee2e0;
        nearAddress = 0x7ee210;
    }
    // clang-format off
    __asm {
        push farClip
        push camera
        mov edx,farAddress
        call edx
        pop edx
        pop edx
        push nearClip
        push camera
        mov edx,nearAddress
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b16d0
void GameRwSetViewWindow(void* camera, const float* window)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee410 : 0x7ee450;
    // clang-format off
    __asm {
        push window
        push camera
        mov edx,target
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b1700
void* GameRwCreateLight(int lightType)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x752110 : 0x752160;
    // clang-format off
    __asm {
        push lightType
        mov edx,target
        call edx
        pop edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual address: 0x0074A4F0; every non-USA version uses +0x50.
// 0x000b1740
void GameRwAddClumpLight(void* clump, void* light)
{
    DWORD target = g_gameVersion == 1 ? 0x74a4f0 : 0x74a540;
    void* result;
    // Native captures the backend return word but does not expose it.
    // clang-format off
    __asm {
        push light
        push clump
        mov edx,target
        call edx
        pop edx
        pop edx
        mov result,eax
    }
    // clang-format on
}

// 0x000b1770
void GameRwSetLightColor(void* light, const float* rgba)
{
    DWORD target = g_gameVersion == 1 ? 0x751a90 : 0x751ae0;
    // clang-format off
    __asm {
        push rgba
        push light
        mov edx,target
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual address: 0x00751A70 (fixed).
// 0x000b17a0
void GameRwSetLightRadius(void* light, float radius)
{
    DWORD target = 0x751a70;
    // clang-format off
    __asm {
        push radius
        push light
        mov edx,target
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual backend: 0x00751910; non-USA fallback +0x50.
// 0x000b17c0
void GameRwWorldAddLight(void* light)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        DWORD target = g_gameVersion == 1 ? 0x751910 : 0x751960;
        // clang-format off
        __asm {
            push light
            push world
            mov edx,target
            call edx
            pop edx
            pop edx
        }
        // clang-format on
    }
}

// GTA SA virtual backend: 0x00751960; non-USA fallback +0x50.
// 0x000b1800
void GameRwWorldRemoveLight(void* light)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        DWORD target = g_gameVersion == 1 ? 0x751960 : 0x7519b0;
        // clang-format off
        __asm {
            push light
            push world
            mov edx,target
            call edx
            pop edx
            pop edx
        }
        // clang-format on
    }
}

// GTA SA virtual address: 0x007328C0, static visibility camera setter.
// 0x000b1840
void GameRwSetVisibilityCamera(void* camera)
{
    // clang-format off
    __asm {
        push camera
        mov edx,0x7328c0
        call edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual address: 0x00749F70, fixed even for non-USA version values.
// 0x000b1850
void* GameRwCloneClump(void* clump)
{
    void* result = 0;
    if (!clump)
        return 0;
    // clang-format off
    __asm {
        push clump
        mov edx,0x749f70
        call edx
        pop edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual address: 0x0074A310; every non-USA version uses +0x50.
// 0x000b1880
BOOL GameRwDestroyClump(void* clump)
{
    int result = 0;
    DWORD target = g_gameVersion == 1 ? 0x74a310 : 0x74a360;
    // clang-format off
    __asm {
        push clump
        mov eax,target
        call eax
        mov result,eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b18c0
void GameRwSetProjection(void* camera, int projection)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee3a0 : 0x7ee3e0;
    // clang-format off
    __asm {
        push projection
        push camera
        mov edx,target
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b18f0
void GameRwTranslateFrame(void* frame, const CVector* position, int combine)
{
    DWORD target = g_gameVersion == 1 ? 0x7f0e30 : 0x7f0e70;
    // clang-format off
    __asm {
        push combine
        push position
        push frame
        mov edx,target
        call edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b1920
void GameRwRotateFrame(void* frame, int axis, float angle)
{
    const CVector* direction = g_rwPreviewAxes + axis;
    DWORD target = g_gameVersion == 1 ? 0x7f1010 : 0x7f1050;
    // clang-format off
    __asm {
        push 1
        push angle
        push direction
        push frame
        mov edx,target
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b1970
void* GameRwGetObjectFrame(const void* object)
{
    if (!object)
        return (void*)object;
    return *(void**)((const BYTE*)object + 4);
}

// GTA SA virtual addresses: hierarchy lookup734A40, matrix update7C51D0.
// No additional null hierarchy guard is native.
// 0x000b1980
void GameRwUpdateClumpHierarchy(void* clump)
{
    // clang-format off
    __asm {
        push clump
        mov edx,0x734a40
        call edx
        pop edx
        push eax
        mov edx,0x7c51d0
        call edx
        pop edx
    }
    // clang-format on
}

// GTA SA virtual address: 0x004D34F0; full native on-screen word is forwarded.
// 0x000b19a0
void GameRwUpdateClumpAnimations(void* clump, float timeStep, DWORD onScreen)
{
    // clang-format off
    __asm {
        push onScreen
        push timeStep
        push clump
        mov edx,0x4d34f0
        call edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000b19c0
void* GameRwStreamOpen(int streamType, int access, const void* data)
{
    void* result = 0;
    // GTA SA virtual addresses; every version other than 1 uses the EU path.
    DWORD target = g_gameVersion == 1 ? 0x7ecef0 : 0x7ecf30;
    // clang-format off
    __asm {
        push data
        push access
        push streamType
        mov eax, target
        call eax
        mov result, eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1a00
BOOL GameRwStreamClose(void* stream, void* data)
{
    BOOL result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7ece20 : 0x7ece60;
    // clang-format off
    __asm {
        push data
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1a40
DWORD GameReadStream(void* stream, void* buffer, DWORD dataLength)
{
    DWORD result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7ec9d0 : 0x7eca10;
    // clang-format off
    __asm {
        push dataLength
        push buffer
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1a80
BOOL GameRwFindChunk(void* stream, DWORD chunkType, DWORD* chunkLength, DWORD* version)
{
    BOOL result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7ed2d0 : 0x7ed310;
    // clang-format off
    __asm {
        push version
        push chunkLength
        push chunkType
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1ad0
void* GameRwReadClump(void* stream)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x74b420 : 0x74b470;
    // clang-format off
    __asm {
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1b10
void* GameLoadPedDff(const char* path)
{
    void* stream = GameRwStreamOpen(2, 1, path);
    if (!stream)
        return 0;
    // GTA SA virtual address, restored to the native fixed byte, not a snapshot
    UnFuck((BYTE*)0x41b1d0, 1);
    *(BYTE*)0x41b1d0 = 0xc3;
    g_gameCustomStreamRead = true;
    if (GameRwFindChunk(stream, 0x10, 0, 0))
    {
        void* clump = GameRwReadClump(stream);
        GameRwStreamClose(stream, 0);
        *(BYTE*)0x41b1d0 = 0x64;
        g_gameCustomStreamRead = false;
        return clump;
    }
    GameRwStreamClose(stream, 0);
    *(BYTE*)0x41b1d0 = 0x64;
    g_gameCustomStreamRead = false;
    return 0;
}

// 0x000b1ba0
DWORD GameLoadAtomicStream(void* stream, int model)
{
    DWORD result;
    // clang-format off
    __asm {
        push model
        push stream
        mov edx, 0x5371f0
        call edx
        movzx edx, al
        mov result, edx
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

// 0x000b1bc0
BOOL GameLoadObjectDff(const char* path, int model)
{
    void* stream = GameRwStreamOpen(2, 1, path);
    if (!stream)
        return FALSE;
    UnFuck((BYTE*)0x41b1d0, 1);
    *(BYTE*)0x41b1d0 = 0xc3;
    g_gameCustomStreamRead = true;
    if (!GameLoadAtomicStream(stream, model))
    {
        // Native failure leaves the stream open.
        *(BYTE*)0x41b1d0 = 0x64;
        g_gameCustomStreamRead = false;
        return FALSE;
    }
    GameRwStreamClose(stream, 0);
    GameSetModelField8(model, 0);
    *(BYTE*)0x41b1d0 = 0x64;
    g_gameCustomStreamRead = false;
    return TRUE;
}

// Native preserves the first model-info pointer across the second lookup made
// by the TXD-index helper. Backend call is ECX, no added failure cleanup.
// 0x000b1c40
BOOL GameCleanupModelAndTxd(int model)
{
    void* info = GameGetModelInfo(model);
    if (!info)
        return FALSE;
    int index = (int)GameGetModelTxdIndex(model);
    // clang-format off
    __asm {
        mov ecx,info
        mov edx,0x4c4d50
        call edx
    }
    // clang-format on
    if (GameTxdGetReferenceCount(index) == 0)
    {
        GameTxdRemove(index);
        GameTxdRemoveSlot(index);
    }
    return TRUE;
}

// GTA SA virtual addresses: USA734820, all other version values734880 (+60).
// 0x000b1ca0
void* GameRwGetFirstAtomic(void* clump)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x734820 : 0x734880;
    // clang-format off
    __asm {
        push clump
        mov eax, target
        call eax
        mov result, eax
        pop eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual addresses: USA7C7550, fallback7C7590. Exactly one argument.
// 0x000b1ce0
void* GameRwGetGeometrySkin(void* geometry)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7c7550 : 0x7c7590;
    // clang-format off
    __asm {
        push geometry
        mov eax, target
        call eax
        mov result, eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1d20
void* GameRwGetClumpSkin(void* clump)
{
    void* atomic = GameRwGetFirstAtomic(clump);
    return GameRwGetGeometrySkin(*(void**)((BYTE*)atomic + 0x18));
}

// GTA SA virtual address: 0x00734B10, exactly one clump argument.
// 0x000b1d40
void* GameRwGetClumpAnimHierarchy(void* clump)
{
    void* result = 0;
    DWORD target = 0x734b10;
    // clang-format off
    __asm {
        push clump
        mov eax, target
        call eax
        mov result, eax
        pop eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual address: 0x004D60E0, exactly one hierarchy argument.
// 0x000b1d70
void* GameRwCreateHierarchyAnimation(void* hierarchy)
{
    void* result = 0;
    // clang-format off
    __asm {
        push hierarchy
        mov edx, 0x4d60e0
        call edx
        mov result, eax
        pop edx
    }
    // clang-format on
    return result;
}

// GTA SA virtual addresses: backend74BDD0/+50; initialization flag C97B20.
// Callback addresses are opaque GTA code pointers; no invented callable types.
#if defined(MATCHING)
// Unreferenced in the original binary.
// 0x000b1d90
int GameRwStub000b1d90()
{
    return 0;
}
#endif

// 0x000b1da0
int GameRwRegisterClumpPlugin(DWORD pluginId)
{
    int result = 0;
    DWORD target = g_gameVersion == 1 ? 0x74bdd0 : 0x74be20;
    *(DWORD*)0xc97b20 = 0;
    // clang-format off
    __asm {
        push 0x41b1b0
        push 0x41b1c0
        push 0x41b1a0
        push pluginId
        push 0
        mov edx, target
        call edx
        mov result, eax
        pop edx
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
    *(DWORD*)0xc97b20 = 1;
    return result;
}

// GTA SA virtual addresses: backend74BE70/+50, callbacks41B2F0/41B300.
// Native forces the flag back to1, not to its previous value, even on failure.
// 0x000b1e00
int GameRwRegisterClumpPluginStream(DWORD pluginId, DWORD readCallback)
{
    int result = 0;
    DWORD target = g_gameVersion == 1 ? 0x74be70 : 0x74bec0;
    *(DWORD*)0xc97b20 = 0;
    // clang-format off
    __asm {
        push 0x41b300
        push 0x41b2f0
        push readCallback
        push pluginId
        mov edx, target
        call edx
        mov result, eax
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
    *(DWORD*)0xc97b20 = 1;
    return result;
}

// GTA SA virtual addresses: USA7F3560, fallback7F35A0; fixed enable argument1.
// 0x000b1e60
void GameRwEnableAutoMipmapping()
{
    DWORD target = g_gameVersion == 1 ? 0x7f3560 : 0x7f35a0;
    // clang-format off
    __asm {
        push 1
        mov edx, target
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000b1e90
void* GameRwGetClumpWord8Minus64(void* clump, int index)
{
    int count = GameRwCountClumpAtomics(clump);
    if (!count || index > count)
        return 0;
    void* result = 0;
    // clang-format off
    __asm {
        mov eax,clump
        mov edx,[eax+8]
        lea eax,[edx-0x40]
        mov result,eax
    }
    // clang-format on
    return result;
}
