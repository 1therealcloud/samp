#ifndef ACTORPOOL_H
#define ACTORPOOL_H

#include "game/actor.h"

#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
// Packed native creation request; custom model is separate from constructor model.
struct ActorCreateInfo
{
    WORD id;
    int model, customModel;
    VECTOR position;
    float heading, health;
    BYTE invulnerable;
};
STATIC_ASSERT(sizeof(ActorCreateInfo) == 31);
class CActorPool
{
    STATIC_ASSERT(offsetof(CActor, m_pPed) == 0x48);
    STATIC_ASSERT(offsetof(CActor, m_byteInvulnerable) == 0x55);
    int m_iLargestID;
    CActor* m_pActors[1000];
    DWORD m_bActorSlotState[1000];
    void* m_pGTAActors[1000];
    // The constructor leaves both arrays untouched.
    DWORD m_bState2ee4[1000];
    DWORD m_bState3e84[1000];

public:
    // 0x00001610
    CActor* GetAt(WORD id)
    {
        return id < 1000 && m_bActorSlotState[id] ? m_pActors[id] : 0;
    }
    // Raw active DWORD, not normalized to bool.
    // 0x00001640
    BOOL GetSlotState(WORD id)
    {
        if (id >= 1000)
            return FALSE;
        return m_bActorSlotState[id];
    }
    // Copies the fourth float directly into the ray records.
    // 0x00001770
    WORD FindInRay(float maxCameraDistance, const VECTOR* origin, const VECTOR* end, float rayValue);
    // 0x00001900
    BOOL New(const ActorCreateInfo* info);
    // 0x000016c0
    CActorPool();
    // 0x000018e0
    ~CActorPool();
    // 0x00001660
    void UpdateLargestId();
    // 0x000016f0
    BOOL Delete(WORD id);
    // ID in AX; native failure preserves the high half of the EAX counter.
    // 0x000018b0
    WORD FindIDFromGtaPtr(void* ped);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CActorPool) == 0x4e24);

#endif // ACTORPOOL_H
