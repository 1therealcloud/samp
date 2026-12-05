#ifndef UTIL_H
#define UTIL_H

#include "game/entity.h"

#include <d3d9.h>

// GTA SA VA: 0x00c97c28; returns the current global, including an installed proxy.

IDirect3DDevice9* GameGetCurrentD3DDevice();

extern const float g_objectMotionRotationSentinel;

extern const float g_objectMutationStep;

extern const float g_objectRotationFactor;

extern const float g_angleUpperBound;

extern const float g_angleLowerBound;

extern const float g_anglePeriod;

extern const float g_objectScaleLowerBound;
// Native ST0 retains extended precision until the caller chooses its store.

float __cdecl GameNormalizeAngle(float angle);
// Output may alias the matrix or input; native stores each component before reading the next.

void GameTransformPoint(CVector* out, const CMatrix* matrix, const CVector* delta);

float FloatOffset(float first, float second);
// Descriptive native helper; preserves repeated input reads when output aliases it.

void __stdcall GameBuildAimUpVector(const CVector* direction, CVector* up);

extern const double g_aimVectorHalfPi;

// Native axis table is indexed without a bounds check.

extern const CVector g_rwRotationAxes[3];

extern float g_rwQueryAngle;
// Quaternion layout here belongs to the GTA/RenderWare backend; it is opaque.
// Do not substitute the maintained w,x,y,z GameQuaternion layout implicitly.

void __cdecl GameRotateRwQuaternion(void* quaternion, int axis, float angle, int combine);

void __cdecl GameQueryRwQuaternionAngle(const void* quaternion, CVector* axis, float* angle);

void __cdecl GameOrthoNormalizeRwMatrix(CMatrix* out, const CMatrix* matrix);

void __cdecl GameScaleRwMatrix(CMatrix* matrix, const CVector* scale);

typedef CVector*(__cdecl* GameRwPointTransformBackend)(CVector*, const CVector*, int, const CMatrix*);
typedef void(__cdecl* GameRwAxisRotateBackend)(CMatrix*, const CVector*, float, int);

extern GameRwPointTransformBackend g_rwPointTransformBackend;

extern GameRwAxisRotateBackend g_rwAxisRotateBackend;

extern const float g_headingInverseHalfTurn;

extern const float g_headingPi;

void GameInvertRwMatrix(CMatrix* out, const CMatrix* matrix);

void GameRotateRwMatrixOnAxis(CMatrix* matrix, int axis, float angle);

float GameHeadingToRadians(float heading);

// Opaque GTA/RenderWare objects, not SA-MP CEntity/CCamera wrapper pointers.
typedef void*(__cdecl* GameRwObjectCallback)(void* object, void* data);

void* GameRwForAllFrameObjects(void* frame, GameRwObjectCallback callback, void* data);

void GameRwDestroyFrame(void* frame);

void GameRwDestroyAtomic(void* atomic);

void GameRwClearCamera(void* camera, const void* color, DWORD flags);

void GameRwBeginCameraUpdate(void* camera);

void GameRwEndCameraUpdate(void* camera);

void GameRwRenderClump(void* clump);

BOOL GameRwDestroyClump(void* clump);

void* GameRwQueryAtomic48(const void* object);

void* __stdcall GameRwReadField34(const void* object);

void GameRwWorldAddCamera(void* camera);

void GameRwWorldAddLight(void* light);

void GameRwWorldRemoveLight(void* light);

void GameRwSetVisibilityCamera(void* camera);

void GameRwUpdateClumpAnimations(void* clump, float timeStep, DWORD onScreen);

void GameRwDestroyObject(void* object);

BOOL __stdcall GameRwRenderAtomic(void* object);

void __stdcall GameRwRenderObject(void* object);

// Opaque GTA backend pointers; these are not SA-MP pool/wrapper objects.

int __stdcall GamePoolPedGetIndex(void* ped);

DWORD __stdcall GamePoolVehicleGetIndex(void* vehicle);

void* GamePoolBuildingGetArray();

void* GamePoolDummyGetArray();

void* GamePoolObjectGetArray();

extern int g_rwImageHeight;

extern void* g_rwImageScratch;

extern void** g_rwSceneCameraSlot;

// Shared physical native BSS span. Collision and rotation adapters use views
// inside it; this is not one established typed collision object.

extern BYTE g_entityCollisionScratch[0x1044];

extern const CVector g_rwPreviewAxes[3];

void* GameRwCreateLight(int type);

void GameRwSetLightColor(void* light, const float* rgba);

void* GameRwCreateRaster(int width, int height, int depth, int flags);

void* GameRwCreateCamera();

void* GameRwCreateFrame();

void GameRwTranslateFrame(void* frame, const CVector* position, int combine);

void GameRwRotateFrame(void* frame, int axis, float angle);

void GameRwSetCameraRasters(void* camera, void* color, void* depth);

void GameRwSetObjectFrame(void* object, void* frame);

void GameRwSetClipDistances(void* camera, float farClip, float nearClip);

void GameRwSetViewWindow(void* camera, const float* window);

void GameRwSetProjection(void* camera, int projection);

void* GameRwCreateTexture(void* raster);
// Opaque GTA backend objects, not maintained CEntity/CPed wrapper instances.
// Flag arguments retain full native DWORD words while the backend consumes bools.

bool __stdcall GameWeaponFireInstantHit(void* weapon, void* shooter, const CVector* origin, const CVector* muzzle, void* victim, const CVector* target, const CVector* driveBy,
                                        DWORD crossHair, DWORD effects);

bool __stdcall GameWeaponFireSniper(void* weapon, void* shooter);

extern DWORD g_playerDefaultColors[1000];

extern DWORD g_playerColors[1000];
namespace PlayerColors
{
void Initialize();

void __stdcall Set(DWORD index, DWORD color);

DWORD __stdcall Get(DWORD index);
} // namespace PlayerColors
// The effects parser uses the same23-byte native stream as DFF/TXD parsing.
// Its single implementation,including borrowed-buffer lifecycle,is in modelfile.

BOOL GameLoadTextureDictionary(const char* name, const char* filename, BYTE fromSamp);

void* GameLoadDictionaryTexture(const char* dictionary, const char* name);

int GameTxdFind(const char* name);

void GameTxdPush();

void GameTxdPop();

void GameTxdSetCurrent(int index);

void* GameTxdReadTexture(const char* name);

void GameTxdAddRef(int index);

int GameRwRegisterClumpPlugin(DWORD pluginId);

int GameRwRegisterClumpPluginStream(DWORD pluginId, DWORD readCallback);

DWORD __stdcall GameTestCameraSphere(const CVector* centre, float radius);

// Shared original float storage, already defined by textdraw/dialog units.

extern const float g_textDrawHalf;

extern const float g_dialogLineScale;

extern const char g_rwMaterialCountText[];

extern const char g_rwMaterialNameText[];

extern const char g_rwMaterialNullText[];

#endif // UTIL_H
