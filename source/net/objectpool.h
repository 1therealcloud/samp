#ifndef OBJECTPOOL_H
#define OBJECTPOOL_H

#include "game/object.h"

#include <windows.h>

#include <static_assert.h>

struct RPCParameters;
#pragma pack(push, 1)
class CObjectPool
{
    STATIC_ASSERT(offsetof(CObject, m_byteRenderReady) == 0x49);
    STATIC_ASSERT(offsetof(CObject, m_byteCameraCollisionDisabled) == 0x53);
    STATIC_ASSERT(offsetof(CObject, m_byteDrawLast) == 0x6c);
    STATIC_ASSERT(offsetof(CObject, m_vecEulerRotation) == 0xad);
    STATIC_ASSERT(offsetof(CObject, m_wAttachedVehicle) == 0xbe);
    STATIC_ASSERT(offsetof(CObject, m_wAttachedObject) == 0xc0);
    STATIC_ASSERT(offsetof(CObject, m_vecAttachmentOffset) == 0xc2);
    STATIC_ASSERT(offsetof(CObject, m_vecAttachmentRotation) == 0xce);
    STATIC_ASSERT(offsetof(CObject, m_byteAttachmentRotationSync) == 0xda);
    STATIC_ASSERT(offsetof(CObject, m_matTarget) == 0xdb);
    STATIC_ASSERT(offsetof(CObject, m_matBase) == 0x11b);
    STATIC_ASSERT(offsetof(CObject, m_fMoveDistance) == 0x15b);
    STATIC_ASSERT(offsetof(CObject, m_dwMoveStartTick) == 0x15f);
    STATIC_ASSERT(offsetof(CObject, m_dwLastMoveTick) == 0x163);
    STATIC_ASSERT(offsetof(CObject, m_quatTargetQuaternion) == 0x167);
    STATIC_ASSERT(offsetof(CObject, m_quatInterpolatedQuaternion) == 0x177);
    STATIC_ASSERT(offsetof(CObject, m_quatStartQuaternion) == 0x187);
    STATIC_ASSERT(offsetof(CObject, m_vecTargetEuler) == 0x197);
    STATIC_ASSERT(offsetof(CObject, m_vecAngleDelta) == 0x1a3);
    STATIC_ASSERT(offsetof(CObject, m_byteMoving) == 0x1af);
    STATIC_ASSERT(offsetof(CObject, m_fMoveSpeed) == 0x1b0);
    STATIC_ASSERT(offsetof(CObject, m_byteRotationEnabled) == 0x1b5);
    STATIC_ASSERT(offsetof(CObject, m_dwStreamingHideCount) == 0x4a);
    STATIC_ASSERT(offsetof(CObject, m_iModelIndex) == 0x4e);
    STATIC_ASSERT(offsetof(CObject, m_byteUsesModelDrawDistance) == 0x52);
    STATIC_ASSERT(offsetof(CObject, m_fStreamingDistance) == 0x54);
    STATIC_ASSERT(offsetof(CObject, m_fCollisionRadius) == 0x58);
    STATIC_ASSERT(offsetof(CObject, m_vecWorldCentre) == 0x5c);
    STATIC_ASSERT(offsetof(CObject, m_fCameraDistance) == 0x68);
    STATIC_ASSERT(offsetof(CObject, m_byteTimeVisibilityEnabled) == 0x1199);
    STATIC_ASSERT(offsetof(CObject, m_byteVisibilityStartHour) == 0x119a);
    STATIC_ASSERT(offsetof(CObject, m_byteVisibilityEndHour) == 0x119b);
    STATIC_ASSERT(offsetof(CObject, m_Materials) == 0x1c3);
    STATIC_ASSERT(offsetof(CObject, m_dwMaterialPassState) == 0x118f);
    STATIC_ASSERT(offsetof(CObject, m_bHasMaterials) == 0x118b);
    // 0x00019b20
    friend void ScrAttachCameraToObject(RPCParameters* parameters);
    friend class CRemotePlayer;

public:
    int m_iLargestID;
    DWORD m_bObjectSlotState[2100];
    CObject* m_pObjects[2100];
    // 0x00012670
    int GetLargestId()
    {
        return m_iLargestID;
    }
    // 0x00012680
    DWORD GetSlotState(WORD id)
    {
        if (id > 2100)
            return 0;
        return m_bObjectSlotState[id];
    }
    // 0x000129d0
    void UpdateAttachedObjectRotations();

    // 0x00012d70
    WORD FindInRay(float maxDistance, const VECTOR* origin, const VECTOR* end);
    // 0x00012ce0
    bool TestCollisionShapes(const GameEntityCollisionShape* first, const GameEntityCollisionShape* second);
    // 0x00012a90
    void Draw();
    // 0x00012ad0
    void DrawLast();
    // Native Create has no ID bounds guard.
    // 0x000127d0
    BOOL New(WORD id, int model, VECTOR position, VECTOR rotation, float drawDistance);
    // 0x00012700
    CObjectPool();
    // 0x00013060
    ~CObjectPool();
    // 0x000126a0
    void UpdateLargestId();
    // 0x00012730
    int GetCount();
    // The original also accepts object ID 2100.
    // 0x00012750
    BOOL Delete(WORD id);
    // Starts at slot1, snapshots largest ID and ignores active flags.
    // 0x000128d0
    CObject* GetFromGtaPtr(void* backend);
    // 0x00012910
    int FindIDFromGtaPtr(void* backend);
    // 0x00002e10 (out-of-line copy where it is not inlined)
    CObject* GetAt(WORD id)
    {
        if (id <= 2100 && m_bObjectSlotState[id])
            return m_pObjects[id];
        return 0;
    }
    // 0x00012950
    void Process();
    // 0x00012a10
    void ConstructMaterials();
    // 0x00012a50
    void ShutdownMaterials();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CObjectPool) == 0x41a4);
// Native copies all five words; the fifth is intentionally uninitialized stack data.
// 0x00156b5c
extern GameEntityCollisionShape g_objectPoolRayOrigin;
// 0x00156b48
extern GameEntityCollisionShape g_objectPoolRayEnd;
// 0x00156b70
extern CObject* g_objectPoolRayDebugObject;
// No this pointer is consumed; class ownership and callers are not established.
// 0x00012f50
void DrawObjectPoolCollisionDebug();
// 0x00156b74
extern DWORD g_objectPoolLastTick;
// 0x00118130

#endif // OBJECTPOOL_H
