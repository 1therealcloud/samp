#ifndef OBJECTPOOL_H
#define OBJECTPOOL_H

#include "game/object.h"

#include <windows.h>

struct RPCParameters;
#pragma pack(push, 1)
class CObjectPool
{
    // 0x00019b20
    friend void ScrAttachCameraToObject(RPCParameters* parameters);
    friend class CRemotePlayer;

public:
    int m_iLargestID;
    DWORD m_bObjectSlotState[1000];
    CObject* m_pObjects[1000];
    // 0x00012670
    int GetLargestId()
    {
        return m_iLargestID;
    }
    // 0x00012680
    DWORD GetSlotState(WORD id)
    {
        if (id > 1000)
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
    // The original also accepts object ID 1000.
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
        if (id <= 1000 && m_bObjectSlotState[id])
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
