#ifndef TASK_H
#define TASK_H

#include <stddef.h>

class CPed;
struct CVector;
// samp.dll vtable RVA: 0x0011f434; seven slots, allocated extent 16 bytes.
class CTask
{
public:
    BOOL m_bSelfCreated;
    CPed* m_pPlayerPed;
    BYTE* m_pTaskType;

    virtual ~CTask();
};
static_assert(sizeof(CTask) == 16);
static_assert(offsetof(CTask, m_pTaskType) == 12);
static_assert(offsetof(CTask, m_pPlayerPed) == 8);
// samp.dll vtable RVA: 0x0011f450
class CTaskJetpack : public CTask
{
public:
    virtual ~CTaskJetpack();
};
// samp.dll vtable RVA: 0x0011f46c
class CTaskTakeDamageFall : public CTask
{
public:
    virtual ~CTaskTakeDamageFall();
};
static_assert(sizeof(CTaskJetpack) == 16);
static_assert(sizeof(CTaskTakeDamageFall) == 16);
// samp.dll vtable RVA: 0x0011f488
class CTaskUseGoggles : public CTask
{
public:
    virtual ~CTaskUseGoggles();
};
// samp.dll vtable RVA: 0x0011f4a4
class CTaskGoToPoint : public CTask
{
public:
    virtual ~CTaskGoToPoint();
};
// samp.dll vtable RVA: 0x0011f4c0
class CTaskKillPedOnFootArmed : public CTask
{
public:
    virtual ~CTaskKillPedOnFootArmed();
};
static_assert(sizeof(CTaskUseGoggles) == 16);
static_assert(sizeof(CTaskGoToPoint) == 16);
static_assert(sizeof(CTaskKillPedOnFootArmed) == 16);

#endif // TASK_H
