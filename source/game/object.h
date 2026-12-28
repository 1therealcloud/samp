#ifndef OBJECT_H
#define OBJECT_H

#include "game/entity.h"
#include "game/quaternion.h"

#include <static_assert.h>

class CVehicle;
struct IDirect3DTexture9;
#pragma pack(push, 1)
struct ObjectMaterialTextInfo
{
    BYTE _pad00, index;
    BYTE _pad02[0x88];
    BYTE size;
    char font[65];
    BYTE fontSize, bold;
    DWORD fontColor, backgroundColor;
    BYTE alignment;
};
struct ObjectMaterialState
{
    DWORD frameObjectsProcessed, snapshotValid, texturesChanged, colorsChanged;
    void* rwObject;
    void* savedTextures[16];
    void* textures[16];
    DWORD colors[16], savedColors[16], savedGeometryFlags;
    int types[16];
    DWORD textProcessed[16];
    ObjectMaterialTextInfo textInfo[16];
    char* text[16];
    IDirect3DTexture9* dxTextures[16];
    IDirect3DTexture9* renderedText[16];
};
class CObject : public CEntity
{
public:
    BYTE m_byteBackendCreationMarker;
    BYTE m_byteRenderReady;
    DWORD m_dwStreamingHideCount;
    int m_iModelIndex;
    BYTE m_byteUsesModelDrawDistance;
    BYTE m_byteCameraCollisionDisabled;
    float m_fStreamingDistance, m_fCollisionRadius;
    VECTOR m_vecWorldCentre;
    float m_fCameraDistance;
    BYTE m_byteDrawLast;
    MATRIX4X4 m_matCurrent;
    VECTOR m_vecEulerRotation;
    BYTE m_byteAttached; // a guess
    DWORD m_dwAttachedGTAId; // a guess
    WORD m_wAttachedVehicle, m_wAttachedObject;
    VECTOR m_vecAttachmentOffset, m_vecAttachmentRotation;
    BYTE m_byteAttachmentRotationSync;
    MATRIX4X4 m_matTarget, m_matBase;
    float m_fMoveDistance;
    DWORD m_dwMoveStartTick, m_dwLastMoveTick;
    GameQuaternion m_quatTargetQuaternion, m_quatInterpolatedQuaternion, m_quatStartQuaternion;
    // input order is y, x, z
    VECTOR m_vecTargetEuler, m_vecAngleDelta;
    BYTE m_byteMoving;
    float m_fMoveSpeed;
    BYTE m_byteRotating; // a guess
    BYTE m_byteRotationEnabled;
    BYTE m_bIsPlayerSurfing;
    VECTOR m_vecPlayerSurfOffs;
    ObjectMaterialState m_Materials;
    BOOL m_bHasMaterials;
    DWORD m_dwMaterialPassState;
    BYTE m_byteLightingPassRequested, m_byteLightingPassEntered;
    DWORD m_dwMaterialCount; // a guess
    BYTE m_byteTimeVisibilityEnabled, m_byteVisibilityStartHour, m_byteVisibilityEndHour;

    // 0x000715c0
    VECTOR* GetRotation()
    {
        return &m_vecEulerRotation;
    }
    // 0x00017750
    void DisableCameraCollision()
    {
        m_byteCameraCollisionDisabled = 1;
    }
    // 0x000a8d00
    CObject(int model, float x, float y, float z, VECTOR rotation, float drawDistance, BYTE lightingRequest, BYTE firstHour, BYTE lastHour);
    // 0x000a9020
    virtual ~CObject();
    // 0x000a79a0
    virtual void Add();
    // 0x000a79f0
    virtual void Remove();
    // 0x000a7f30
    void AttachToGameEntity(void* target, const VECTOR* offset, const VECTOR* rotation);
    // 0x000a8b10
    void ProcessFrameObjectsOnce();
    // 0x000a8b50
    void Render();
    // 0x000a9b80
    void Draw();
    // 0x000a7a10
    void UpdateAttachedObjectRotation();
    // 0x000a7d00
    void SetAttachedVehicle(WORD id, const VECTOR* offset, const VECTOR* rotation);
    // 0x000a7d90
    void SetAttachedObject(WORD id, const VECTOR* offset, const VECTOR* rotation, BYTE flag);
    // 0x000a80b0
    BOOL IsMoving();
    // 0x000a79c0
    BOOL IsAdded();
    // 0x000a8c30
    void SetupLighting();
    // 0x000a8c70
    void RemoveLighting();
    // 0x000a8cc0
    bool HasRwFrameFlag8();
    // 0x000a8bc0
    void UpdateCachedCentre();
    // 0x000a7b40
    bool IsTimeVisible();
    // 0x000a8b90
    void ClearModelFlag0();
    // 0x000a9150
    void ProcessStreaming();
    // 0x000a7bb0
    float DistanceRemaining(const MATRIX4X4* matrix);
    // 0x000a7e30
    void AttachToVehicle(CVehicle* vehicle);
    // 0x000a7eb0
    void AttachToObject(CObject* object);
    // 0x000a9240
    void Process(float elapsedSeconds);
    // 0x000a8120
    void SetMaterial(int model, int index, const char* dictionary, const char* texture, DWORD color);
    // 0x000a82a0
    void SetMaterialText(int index, const char* text, BYTE size, const char* font, BYTE fontSize, BYTE bold, DWORD fontColor, DWORD backgroundColor, BYTE alignment);
    // 0x000a9a20
    void BeforeMaterialRender();
    // 0x000a9a60
    void AfterMaterialRender();
    // 0x000a87f0
    void ProcessMaterials();
    // 0x000a8870
    bool GetMaterialSize(int code, int* width, int* height);
    // 0x000a9ad0
    void ConstructMaterialText();
    // 0x000a8ac0
    void ShutdownMaterialText();
    // 0x000a7c90
    void InstantRotate(const VECTOR* rotation);
    // 0x000a7c20
    void Stop();
    // 0x000a7bf0
    float GetAngleDifference(float from, float to);
    // 0x000a7fb0
    void Rotate(float x, float y, float z);
    // 0x000a97c0
    void MoveTo(float x, float y, float z, float speed, float rotationX, float rotationY, float rotationZ);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(ObjectMaterialTextInfo) == 0xd7);
STATIC_ASSERT(offsetof(ObjectMaterialTextInfo, size) == 0x8a);
STATIC_ASSERT(offsetof(ObjectMaterialTextInfo, font) == 0x8b);
STATIC_ASSERT(offsetof(ObjectMaterialTextInfo, fontColor) == 0xce);
STATIC_ASSERT(offsetof(ObjectMaterialTextInfo, alignment) == 0xd6);
STATIC_ASSERT(sizeof(ObjectMaterialState) == 0xfc8);
STATIC_ASSERT(offsetof(ObjectMaterialState, textures) == 0x54);
STATIC_ASSERT(offsetof(ObjectMaterialState, colors) == 0x94);
STATIC_ASSERT(offsetof(ObjectMaterialState, types) == 0x118);
STATIC_ASSERT(offsetof(ObjectMaterialState, textInfo) == 0x198);
STATIC_ASSERT(offsetof(ObjectMaterialState, text) == 0xf08);
STATIC_ASSERT(offsetof(ObjectMaterialState, dxTextures) == 0xf48);
STATIC_ASSERT(offsetof(ObjectMaterialState, renderedText) == 0xf88);
STATIC_ASSERT(sizeof(CObject) == 0x119c);
// 0x00118200
// 0x00117878
// 0x001181b0
// 0x001e04a8
extern BYTE g_objectRenderFlag;
// 0x001e0450
extern MATRIX4X4 g_objectAttachmentMatrix;
// 0x001e049c
extern VECTOR g_objectAttachmentZeroSpeed;
// 0x001e0498
extern void* g_objectSharedMaterialTexture;
// 0x000b3830
ENTITY_TYPE* __stdcall GamePool_Object_GetAt(int handle);
// 0x000a8b00
void* __cdecl ObjectFrameIdentity(void* object, void* data);
// 0x000a8430
void* __cdecl ObjectApplyMaterials(void* atomic, void* object);
// 0x000a86c0
void* __cdecl ObjectSaveMaterials(void* atomic, void* object);
// 0x000a8740
void* __cdecl ObjectRestoreMaterials(void* atomic, void* object);

#endif // OBJECT_H
