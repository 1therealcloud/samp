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

// 0x0006c3f0
void* CModelPreview::RenderObject(int model, DWORD background, const CVector* rotation, float zoom)
{
    void* raster = GameRwCreateRaster(256, 256, 0, 0x505);
    void* result = GameRwCreateTexture(raster);
    if (!raster || !result)
        return 0;
    if (model == 1373)
        model = 18631;
    else if (model == 3118)
        model = 18631;
    else if (model == 3552)
        model = 18631;
    else if (model == 3553)
        model = 18631;
    BOOL requested = 0;
    if (!g_pGame->IsModelAvailable(model))
    {
        requested = 1;
        g_pGame->RequestModel(model, 2);
        g_pGame->LoadRequestedModels();
        while (!g_pGame->IsModelAvailable(model))
            Sleep(1);
    }
    void* object = (void*)GameQueryModelVirtual2c(model);
    if (!object)
        return result;
    float distance = GameGetModelCollisionRadius(model) * 2.25f;
    distance = (-0.1f - distance) * zoom;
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

