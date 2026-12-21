#include "game/model_preview.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/object.h"
#include "game/playerped.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "main.h"

#include <string.h>
extern CModelPreview* g_modelPreview;
#if !defined(MATCHING)
// 0x0011c65c
extern const float g_hookTrainExitOffset = 2.5f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_hookTrainExitOffset@@3MB=__real@40200000")
#define g_hookTrainExitOffset (2.5f)
#endif
#if !defined(MATCHING)
// 0x0011c660
extern const float g_entityEulerSign = -1.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_entityEulerSign@@3MB=__real@bf800000")
#define g_entityEulerSign (-1.0f)
#endif
#if !defined(MATCHING)
// 0x0011c664
extern const float g_frameScaleNumerator = 50.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_frameScaleNumerator@@3MB=__real@42480000")
#define g_frameScaleNumerator (50.0f)
#endif
#if !defined(MATCHING)
// 0x0011c668
const float g_previewObjectDistance = -0.1f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_previewObjectDistance@@3MB=__real@bdcccccd")
#define g_previewObjectDistance (-0.1f)
#endif
#if !defined(MATCHING)
// 0x0011c66c
const float g_previewObjectRadiusScale = 2.25f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_previewObjectRadiusScale@@3MB=__real@40100000")
#define g_previewObjectRadiusScale (2.25f)
#endif

#if defined(MATCHING)
// asm takes these by address
#pragma comment(linker, "/alternatename:?g_previewObjectDistanceAsm@@3MB=__real@bdcccccd")
extern const float g_previewObjectDistanceAsm;
#pragma comment(linker, "/alternatename:?g_previewObjectRadiusScaleAsm@@3MB=__real@40100000")
extern const float g_previewObjectRadiusScaleAsm;
#else
#define g_previewObjectDistanceAsm g_previewObjectDistance
#define g_previewObjectRadiusScaleAsm g_previewObjectRadiusScale
#endif
// 0x0006c700
CModelPreview::CModelPreview()
{
    camera = 0;
    frame = 0;
    texture = 0;
    unknown18 = 0;
    light = 0;
    Reset();
}

#if defined(MATCHING)
#include "gui/deathwindow.h"

// the original emits this here, unreferenced
// 0x0006c720
BOOL CDeathWindow::AreAuxiliaryFontsInitialized()
{
    if (sizeof(int) == 0)
        ((CModelPreview*)0)->Reset();
    return auxiliaryFontsInitialized;
}
#endif

// 0x0006b880
bool CModelPreview::Reset()
{
    light = GameRwCreateLight(2);
    if (light)
    {
        const float rgba[4] = {1, 1, 1, 1};
        GameRwSetLightColor(light, rgba);
        colorRaster = GameRwCreateRaster(256, 256, 0, 0x505);
        depthRaster = GameRwCreateRaster(256, 256, 0, 1);
        camera = GameRwCreateCamera();
        frame = GameRwCreateFrame();
        const CVector position = {0, 0, 50};
        GameRwTranslateFrame(frame, &position, 1);
        GameRwRotateFrame(frame, 0, 90.0f);
        if (camera && frame && colorRaster && depthRaster)
        {
            GameRwSetCameraRasters(camera, colorRaster, depthRaster);
            GameRwSetObjectFrame(camera, frame);
            GameRwSetClipDistances(camera, 300.0f, 0.01f);
            const float window[2] = {0.5f, 0.5f};
            GameRwSetViewWindow(camera, window);
            GameRwSetProjection(camera, 1);
            GameRwWorldAddCamera(camera);
            texture = GameRwCreateTexture(colorRaster);
            return true;
        }
    }
    return false;
}

// 0x0006b9d0
void CModelPreview::RenderTestScene(int model)
{
    CVector initialRotation = {0, 0, 0};
    if (!g_pGame->IsStarted() || !camera)
        return;
    DWORD background = 0xff330033;
    GameRwSetVisibilityCamera(camera);
    GameRwClearCamera(camera, &background, 3);
    GameRwBeginCameraUpdate(camera);
    GameRwWorldAddLight(light);
    ClientSetRenderState(6, 1);
    ClientSetRenderState(8, 1);
    ClientSetRenderState(7, 2);
    CVector position = {0, 0, 70.0f};
    CObject* object = new CObject(model, position.x, position.y, position.z, initialRotation, 200.0f, 0, 0, 0);
    object->Add();
    object->Teleport(0.0f, 0.0f, 40.0f);
    // GetMatrix deliberately leaves the four padding/flag words untouched.
    CMatrix matrix;
    object->GetMatrix(&matrix);
    GameRotateRwMatrixOnAxis(&matrix, 0, 50.0f);
    GameRotateRwMatrixOnAxis(&matrix, 2, -40.0f);
    object->ApplyMatrix(matrix);
    object->SetModelIndex(model);
    object->Native009f960();
    delete object;
    GameRwEndCameraUpdate(camera);
    GameRwWorldRemoveLight(light);
}

// 0x0006bb80
void* CModelPreview::RenderPed(int model, DWORD background, const CVector* rotation, float zoom)
{
    void* raster = GameRwCreateRaster(256, 256, 0, 0x505);
    void* result = GameRwCreateTexture(raster);
    CPed* ped = new CPed(208, 0, 0.0f, 0.0f, 0.0f, 0.0f);
    if (!raster || !result || !ped)
        return 0;
    // Native special height is DWORD 0x42489999 (the lower neighbour of 50.15f).
    ped->Teleport(0, zoom * (-2.25f), model != 162 ? 50.05f : 50.149997711181640625f);
    ped->SetModelIndex(model);
    ped->SetCollisionProcessed(FALSE);
    ped->SetCollisionFlag(FALSE);
    CMatrix matrix;
    memset(&matrix, 0, sizeof(matrix));
    ped->GetMatrix(&matrix);
    if (rotation->x != 0.0f)
        GameRotateRwMatrixOnAxis(&matrix, 0, rotation->x);
    if (rotation->y != 0.0f)
        GameRotateRwMatrixOnAxis(&matrix, 1, rotation->y);
    if (rotation->z != 0.0f)
        GameRotateRwMatrixOnAxis(&matrix, 2, rotation->z);
    ped->ApplyMatrix(matrix);
    GameRwSetCameraRasters(camera, raster, depthRaster);
    GameRwSetVisibilityCamera(camera);
    GameRwClearCamera(camera, &background, 3);
    GameRwBeginCameraUpdate(camera);
    GameRwWorldAddLight(light);
    ClientSetRenderState(6, 1);
    ClientSetRenderState(8, 1);
    ClientSetRenderState(7, 2);
    ClientSetRenderState(14, 0);
    ped->Add();
    ped->UpdateClumpAnimations(100.0f, 1);
    ped->Native009f960();
    GameRwEndCameraUpdate(camera);
    GameRwWorldRemoveLight(light);
    ped->Remove();
    delete ped;
    if (!GameGetModelReferenceCount(model))
        g_pGame->ReleaseModel(model, 0);
    return result;
}

// 0x0006be00
void* CModelPreview::RenderVehicle(int model, DWORD background, const CVector* rotation, float zoom, int primary, int secondary)
{
    void* raster = GameRwCreateRaster(256, 256, 0, 0x505);
    void* result = GameRwCreateTexture(raster);
    if (model == 570)
        model = 538;
    else if (model == 569)
        model = 537;
    CVehicle* vehicle = new CVehicle(model, 0, 0, 50.0f, 0, 0, FALSE);
    if (!raster || !result || !vehicle)
        return 0;
    vehicle->SetCollisionProcessed(FALSE);
    vehicle->SetCollisionFlag(FALSE);
    float distance = ((-1.0f) - 2.0f * GameGetModelCollisionRadius(model)) * zoom;
    if (vehicle->GetSubtype() == 4)
    {
        distance = (-5.5f) - 2.5f * GameGetModelCollisionRadius(model);
    }
    vehicle->Teleport(0, distance, 50.0f);
    if (primary != -1 && secondary != -1)
        vehicle->SetColor(primary, secondary);
    CMatrix matrix;
    memset(&matrix, 0, sizeof(matrix));
    vehicle->GetMatrix(&matrix);
    if (rotation->x != 0.0f)
        GameRotateRwMatrixOnAxis(&matrix, 0, rotation->x);
    if (rotation->y != 0.0f)
        GameRotateRwMatrixOnAxis(&matrix, 1, rotation->y);
    if (rotation->z != 0.0f)
        GameRotateRwMatrixOnAxis(&matrix, 2, rotation->z);
    vehicle->ApplyMatrix(matrix);
    GameRwSetCameraRasters(camera, raster, depthRaster);
    GameRwSetVisibilityCamera(camera);
    GameRwClearCamera(camera, &background, 3);
    GameRwBeginCameraUpdate(camera);
    GameRwWorldAddLight(light);
    ClientSetRenderState(6, 1);
    ClientSetRenderState(8, 1);
    ClientSetRenderState(7, 2);
    ClientSetRenderState(14, 0);
    vehicle->Add();
    g_hookDisableFog = 1;
    vehicle->Native009f960();
    g_hookDisableFog = 0;
    GameRwEndCameraUpdate(camera);
    GameRwWorldRemoveLight(light);
    delete vehicle;
    return result;
}

// 0x0006c0b0
void* CModelPreview::RenderObjectEntity(int model, DWORD background, const CVector* rotation, float zoom)
{
    CVector initialRotation = {0, 0, 0};
    void* raster = GameRwCreateRaster(256, 256, 0, 0x505);
    void* result = GameRwCreateTexture(raster);
    if (!raster || !result)
        return 0;
    if (model == 1373 || model == 3118 || model == 3552 || model == 3553)
        model = 18631;
    CVector initialPosition = {0, 0, 50.0f};
    CObject* object = new CObject(model, initialPosition.x, initialPosition.y, initialPosition.z, initialRotation, 0, 0, 0, 0);
    if (!object || !object->m_pGameEntity)
        return result;
    float distance = (g_previewObjectDistance - g_previewObjectRadiusScale * GameGetModelCollisionRadius(model)) * zoom;
    CMatrix matrix;
    memset(&matrix, 0, sizeof(matrix));
    object->GetMatrix(&matrix);
    if (model == 18631)
        GameRotateRwMatrixOnAxis(&matrix, 2, 180.0f);
    else
    {
        if (rotation->x != 0.0f)
            GameRotateRwMatrixOnAxis(&matrix, 0, rotation->x);
        if (rotation->y != 0.0f)
            GameRotateRwMatrixOnAxis(&matrix, 1, rotation->y);
        if (rotation->z != 0.0f)
            GameRotateRwMatrixOnAxis(&matrix, 2, rotation->z);
    }
    object->ApplyMatrix(matrix);
    CVector centre;
    object->GetBoundCentre(&centre);
    float height = 50.0f - (centre.z - 50.0f);
    object->Teleport(-centre.x, distance, height);
    BOOL changed = FALSE;
    if (!object->GetRwObject())
        changed = object->SetModelIndex(model);
    GameRwSetCameraRasters(camera, raster, depthRaster);
    GameRwSetVisibilityCamera(camera);
    GameRwClearCamera(camera, &background, 3);
    GameRwBeginCameraUpdate(camera);
    GameRwWorldAddLight(light);
    ClientSetRenderState(6, 1);
    ClientSetRenderState(8, 1);
    ClientSetRenderState(7, 2);
    ClientSetRenderState(14, 0);
    if (object->GetRwObject())
        object->Native009f960();
    GameGetModelInfo(model);
    GameRwEndCameraUpdate(camera);
    GameRwWorldRemoveLight(light);
    delete object;
    if (changed && !GameGetModelReferenceCount(model))
        g_pGame->ReleaseModel(model, 0);
    return result;
}

#if defined(MATCHING)
extern "C" const float real_00000000;
#pragma comment(linker, "/alternatename:_real_00000000=__real@00000000")
extern "C" const float real_42480000;
#pragma comment(linker, "/alternatename:_real_42480000=__real@42480000")
// 0x0006c3f0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void* CModelPreview::RenderObject(int model, DWORD background, const CVector* rotation, float zoom)
{
    // clang-format off
    __asm {
        sub esp, 0x20
        push ebx
        push esi
        push edi
        push 0x505
        push 0
        push 0x100
        push 0x100
        mov edi, ecx
        call GameRwCreateRaster
        mov esi, eax
        push esi
        mov dword ptr [esp + 0x20], esi
        call GameRwCreateTexture
        add esp, 0x14
        test esi, esi
        mov ebx, eax
        mov dword ptr [esp + 0x10], ebx
        je L6c69b
        test ebx, ebx
        je L6c69b
        mov esi, dword ptr [esp + 0x30]
        cmp esi, 0x55d
        je L6c457
        cmp esi, 0xc2e
        je L6c457
        cmp esi, 0xde0
        je L6c457
        cmp esi, 0xde1
        jne L6c45c
    L6c457:
        mov esi, 0x48c7
    L6c45c:
        mov ecx, dword ptr [g_pGame]
        push ebp
        push esi
        mov dword ptr [esp + 0x38], 0
        call CGame::IsModelAvailable
        test eax, eax
        jne L6c4c4
        mov ecx, dword ptr [g_pGame]
        push 2
        push esi
        mov dword ptr [esp + 0x3c], 1
        call CGame::RequestModel
        mov ecx, dword ptr [g_pGame]
        call CGame::LoadRequestedModels
        mov ecx, dword ptr [g_pGame]
        push esi
        call CGame::IsModelAvailable
        test eax, eax
        jne L6c4c4
        mov ebp, dword ptr [Sleep]
        _emit 0x8d
        _emit 0x64
        _emit 0x24
        _emit 0x00 // lea esp, [esp]
    L6c4b0:
        push 1
        call ebp
        mov ecx, dword ptr [g_pGame]
        push esi
        call CGame::IsModelAvailable
        test eax, eax
        je L6c4b0
    L6c4c4:
        push esi
        call GameQueryModelVirtual2c
        mov ebp, eax
        add esp, 4
        test ebp, ebp
        jne L6c4df
        pop ebp
        pop edi
        pop esi
        mov eax, ebx
        pop ebx
        add esp, 0x20
        ret 0x10
    L6c4df:
        push esi
        call GameGetModelCollisionRadius
        fmul dword ptr [g_previewObjectRadiusScaleAsm]
        lea eax, [esp + 0x1c]
        push eax
        fsubr dword ptr [g_previewObjectDistanceAsm]
        push esi
        mov dword ptr [esp + 0x24], 0
        fmul dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x28], 0
        mov dword ptr [esp + 0x2c], 0
        fstp dword ptr [esp + 0x4c]
        call GameGetModelCollisionCentre
        mov ebx, dword ptr [ebp + 4]
        add esp, 0xc
        test ebx, ebx
        je L6c5d6
        fld dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x40]
        fchs
        push 1
        fstp dword ptr [esp + 0x28]
        lea edx, [esp + 0x28]
        fld dword ptr [real_42480000]
        push edx
        fsub dword ptr [esp + 0x28]
        push ebx
        mov dword ptr [esp + 0x34], ecx
        fstp dword ptr [esp + 0x38]
        call GameRwTranslateFrame
        add esp, 0xc
        cmp esi, 0x48c7
        jne L6c569
        push 0x43340000
        jmp L6c5cb
    L6c569:
        fld dword ptr [real_00000000]
        mov ecx, dword ptr [esp + 0x3c]
        fld dword ptr [ecx]
        fucompp
        fnstsw ax
        test ah, 0x44
        jnp L6c590
        mov eax, dword ptr [ecx]
        push eax
        push 0
        push ebx
        call GameRwRotateFrame
        mov ecx, dword ptr [esp + 0x48]
        add esp, 0xc
    L6c590:
        fld dword ptr [real_00000000]
        fld dword ptr [ecx + 4]
        fucompp
        fnstsw ax
        test ah, 0x44
        jnp L6c5b5
        mov ecx, dword ptr [ecx + 4]
        push ecx
        push 1
        push ebx
        call GameRwRotateFrame
        mov ecx, dword ptr [esp + 0x48]
        add esp, 0xc
    L6c5b5:
        fld dword ptr [real_00000000]
        fld dword ptr [ecx + 8]
        fucompp
        fnstsw ax
        test ah, 0x44
        jnp L6c5d6
        mov edx, dword ptr [ecx + 8]
        push edx
    L6c5cb:
        push 2
        push ebx
        call GameRwRotateFrame
        add esp, 0xc
    L6c5d6:
        mov eax, dword ptr [edi + 0x14]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [edi]
        push eax
        push ecx
        push edx
        call GameRwSetCameraRasters
        mov eax, dword ptr [edi]
        push eax
        call GameRwSetVisibilityCamera
        mov edx, dword ptr [edi]
        push 3
        lea ecx, [esp + 0x4c]
        push ecx
        push edx
        call GameRwClearCamera
        mov eax, dword ptr [edi]
        push eax
        call GameRwBeginCameraUpdate
        mov ecx, dword ptr [edi + 8]
        push ecx
        call GameRwWorldAddLight
        push 1
        push 6
        call ClientSetRenderState
        push 1
        push 8
        call ClientSetRenderState
        push 2
        push 7
        call ClientSetRenderState
        push 0
        push 0x1e
        call ClientSetRenderState
        add esp, 0x44
        push 0
        push 0x14
        call ClientSetRenderState
        push 0
        push 0xe
        call ClientSetRenderState
        add esp, 0x10
        push ebp
        call GameRwRenderObject
        push esi
        call GameGetModelInfo
        push eax
        call GameReadBackendDword
        mov edx, dword ptr [edi]
        push edx
        call GameRwEndCameraUpdate
        mov eax, dword ptr [edi + 8]
        push eax
        call GameRwWorldRemoveLight
        push ebp
        call GameRwDestroyObject
        mov eax, dword ptr [esp + 0x40]
        add esp, 0xc
        test eax, eax
        je L6c68d
        mov ecx, dword ptr [g_pGame]
        push 0
        push esi
        call CGame::ReleaseModel
    L6c68d:
        mov eax, dword ptr [esp + 0x14]
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 0x20
        ret 0x10
    L6c69b:
        pop edi
        pop esi
        xor eax, eax
        pop ebx
        add esp, 0x20
        ret 0x10
    }
    // clang-format on
}
#else
// 0x0006c3f0
void* CModelPreview::RenderObject(int model, DWORD background, const CVector* rotation, float zoom)
{
    void* raster = GameRwCreateRaster(256, 256, 0, 0x505);
    void* result = GameRwCreateTexture(raster);
    if (!raster || !result)
        return 0;
    if (model == 1373 || model == 3118 || model == 3552 || model == 3553)
        model = 18631;
    BOOL requested = FALSE;
    if (!g_pGame->IsModelAvailable(model))
    {
        requested = TRUE;
        g_pGame->RequestModel(model, 2);
        g_pGame->LoadRequestedModels();
        while (!g_pGame->IsModelAvailable(model))
            Sleep(1);
    }
    void* object = (void*)GameQueryModelVirtual2c(model);
    if (!object)
        return result;
    const float distance = (g_previewObjectDistance - g_previewObjectRadiusScale * GameGetModelCollisionRadius(model)) * zoom;
    CVector centre = {0, 0, 0};
    GameGetModelCollisionCentre(model, &centre);
    void* objectFrame = *(void**)((BYTE*)object + 4);
    if (objectFrame)
    {
        CVector position = {-centre.x, distance, 50.0f - centre.z};
        GameRwTranslateFrame(objectFrame, &position, 1);
        if (model == 18631)
            GameRwRotateFrame(objectFrame, 2, 180.0f);
        else
        {
            if (rotation->x != 0.0f)
                GameRwRotateFrame(objectFrame, 0, rotation->x);
            if (rotation->y != 0.0f)
                GameRwRotateFrame(objectFrame, 1, rotation->y);
            if (rotation->z != 0.0f)
                GameRwRotateFrame(objectFrame, 2, rotation->z);
        }
    }
    GameRwSetCameraRasters(camera, raster, depthRaster);
    GameRwSetVisibilityCamera(camera);
    GameRwClearCamera(camera, &background, 3);
    GameRwBeginCameraUpdate(camera);
    GameRwWorldAddLight(light);
    ClientSetRenderState(6, 1);
    ClientSetRenderState(8, 1);
    ClientSetRenderState(7, 2);
    ClientSetRenderState(30, 0);
    ClientSetRenderState(20, 0);
    ClientSetRenderState(14, 0);
    GameRwRenderObject(object);
    GameReadBackendDword(GameGetModelInfo(model));
    GameRwEndCameraUpdate(camera);
    GameRwWorldRemoveLight(light);
    GameRwDestroyObject(object);
    if (requested)
        g_pGame->ReleaseModel(model, 0);
    return result;
}
#endif

// 0x0006c6b0
void CModelPreview::Draw()
{
    if (texture)
    {
        DWORD color = 0xffffffff;
        TextDrawRect rect;
        rect.left = 0;
        rect.top = 0;
        rect.right = 512;
        rect.bottom = 512;
        GameDrawTextDrawTexture(texture, &rect, &color);
    }
}

