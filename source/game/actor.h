#ifndef ACTOR_H
#define ACTOR_H

#include "game/entity.h"

#include <static_assert.h>

#pragma pack(push, 1)
// Observed GTA SA ped-backend prefix, not the complete GTA allocation/type.
// Field names describe only the accesses used by this SA-MP wrapper.
// Native SA-MP allocation is0x56; bytes4C..54 remain untouched/unresolved.
// samp.dll vtable RVA: 0x0011e318
class CActor : public CEntity
{
    friend class CActorPool;
    GamePed* m_pGamePed;
    BYTE unknown4c[9];
    BYTE invulnerable;

public:
    // Five native stack DWORDs; scalar coordinates preserve the 20-byte ABI.
    // 0x0009bd30
    CActor(int model, float x, float y, float z, float heading);
    // 0x0009bee0
    void PerformAnimation(const char* name, const char* library, float speed, DWORD loop, DWORD lockX, DWORD lockY, DWORD freeze, int time);
    // 0x0009bfd0
    void ClearTasks();
    // 0x0009c1d0
    virtual ~CActor();
    // 0x0009be80
    void Destroy();
    // 0x0009bff0
    void SetRotation(float heading);
    // 0x0009c030
    float GetHealth();
    // 0x0009c050
    void SetHealth(float health);
    // 0x0009c090
    float GetArmour();
    // 0x0009c0b0
    void SetArmour(float armour);
    // 0x0009c0d0
    DWORD GetBackendFlags();
    // 0x0009c0e0
    void SetBackendFlags(DWORD flags);
    // 0x0009c100
    BOOL IsDead();
    // 0x0009c130
    BYTE GetBackendByte530();
    // 0x0009c140
    void SetBackendByte530(BYTE value);
    // 0x0009c160
    DWORD HasBackendFlag100();
    // 0x0009c180
    void SetInvulnerable(BYTE enabled);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CActor) == 0x56);
// 0x00181e5c
extern void* g_actorTaskBackend;
// 0x0009bfb0
DWORD GameClearActorTasks();

#endif // ACTOR_H
