#include "game/task.h"

#include "exceptions.h"
#include "game/playerped.h"

// Native destruction only resets the vptr; Destroy is a separate operation.

CTask::~CTask() {}

// Clear the attached ped's jetpack task slot before the explicit Destroy call.
// No backend/manager null guards beyond the native wrapper-ped check.

CTaskJetpack::~CTaskJetpack()
{
    if (m_pPlayerPed)
    {
        BYTE* manager = *(BYTE**)((BYTE*)m_pPlayerPed->m_pGamePed + 0x47c);
        *(DWORD*)(manager + 0x10) = 0;
    }
}
// Native thunk delegates to base destruction only; it does not call Destroy.

CTaskTakeDamageFall::~CTaskTakeDamageFall() {}

// Native thunk only resets the base vptr; does not call Destroy.

CTaskUseGoggles::~CTaskUseGoggles() {}

CTaskGoToPoint::~CTaskGoToPoint() {}

CTaskKillPedOnFootArmed::~CTaskKillPedOnFootArmed() {}
