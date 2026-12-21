#include "main.h"
#include "net/localplayer.h"

#include "cmdprocs.h"
#include "game/actor.h"
#include "game/aimstuff.h"
#include "game/camera.h"
#include "game/custommodels.h"
#include "game/game.h"
#include "game/keystuff.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "net/actorpool.h"
#include "net/objectpool.h"
#include "net/playerinfo.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <string.h>

#include <static_assert.h>
#if defined(MATCHING)
// asm takes these by address
#undef g_objectStreamingVehicleMargin
extern const float g_objectStreamingVehicleMargin;
#endif

// 0x00117840
const Scripting::OpcodeInfo g_localTrainCameraCommand = {0x158, "iii"};
// 0x00117854
const Scripting::OpcodeInfo g_localPedCameraCommand = {0x159, "iii"};
#if !defined(MATCHING)
// 0x00117868
const char g_remoteHeadTask[] = "FollowPedSA";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_remoteHeadTask@@3QBDB=??_C@_0M@KHFAPNLB@FollowPedSA?$AA@")
#define g_remoteHeadTask "FollowPedSA"
#endif
#if !defined(MATCHING)
// 0x0011787c
const int g_localSpawnRequestRpc = 129;
#endif
#if !defined(MATCHING)
// 0x00117880
const int g_localSpawnRpc = 52;
#endif
#if !defined(MATCHING)
// 0x001178b0
const int g_localCameraTargetRpc = 168;
#endif
#if !defined(MATCHING)
// 0x00117944
const float g_localQuaternionSyncThreshold = 0.00001f;
#endif
#if !defined(MATCHING)
// 0x00117950
const int g_localWastedRpc = 53;
#endif
#if !defined(MATCHING)
// 0x00117954
const int g_localRequestClassRpc = 128;
#endif
#if !defined(MATCHING)
// 0x00117958
const int g_localInteriorChangeRpc = 118;
#endif
#if !defined(MATCHING)
// 0x0011795c
const int g_localChatRpc = 101;
#endif
#if !defined(MATCHING)
// 0x00117960
const int g_localEnterVehicleRpc = 26;
#endif
#if !defined(MATCHING)
// 0x00117964
const int g_localExitVehicleRpc = 154;
#endif
#if !defined(MATCHING)
// 0x00117968
const int g_localVehicleDamageRpc = 106;
#endif
#if !defined(MATCHING)
// 0x0011796c
const int g_localPlayerDamageRpc = 115;
#endif
#if !defined(MATCHING)
// 0x00117974
const int g_localActorDamageRpc = 177;
#endif
#if !defined(MATCHING)
// 0x00117980
const char g_localClassSelectionMessage[] = "Returning to class selection after next death";
#endif
// 0x0013c0a0
DWORD g_localSkipInitialState = 1;
// 0x0013c0a4
DWORD g_localTrainCameraTick = 0xffffffff;
// 0x0013c0a8
DWORD g_localOnFootSendRate = 30;
// 0x0013c0ac
DWORD g_localInCarSendRate = 30;
// 0x0013c0b0
DWORD g_localAimSendRate = 30;
// 0x0013c0b4
DWORD g_rpcInitValue13C0B4 = 2;
// 0x001569a8
CVector g_localSurfPedTurnSpeed = {0};
// 0x001569b8
CMatrix g_localSurfPedMatrix = {0};
// 0x001569f8
CVector g_localSurfEntitySpeed = {0};
#if defined(MATCHING)
// 0x00156a04
BYTE g_unused156A04[4] = {0};
#endif
// 0x00156a08
CMatrix g_localSurfInverseMatrix = {0};
// 0x00156a48
CVector g_localSurfPedSpeed = {0};
#if defined(MATCHING)
// 0x00156a54
BYTE g_unused156A54[4] = {0};
#endif
// 0x00156a58
CMatrix g_localSurfEntityMatrix = {0};
#if defined(MATCHING)
// 0x00156a98
BYTE g_unused156A98[12] = {0};
#endif
// 0x00156aa4
CVector g_localSurfEntityTurnSpeed = {0};
// 0x00156ab0
DWORD g_netStatsShotCompMode = 0;
#if defined(MATCHING)
// 0x00156ab4
BYTE g_unused156AB4[12] = {0};
#endif
#if !defined(MATCHING)
// 0x00117880
extern const char g_objectEditGlyphYRotation[4] = "4";
#endif
#if !defined(MATCHING)
// 0x00117968
extern const int g_rpcDamageVehicle = 106;
#endif
#if !defined(MATCHING)
// 0x00117950
extern const char g_objectEditGlyphZRotation[4] = "5";
#endif


// 0x00004af0
CLocalPlayer::CLocalPlayer()
{
    m_state.classSelectionTick = GetTickCount();
    m_state.headUpdateTick = GetTickCount();
    m_state.headTaskTick = GetTickCount();
    m_state.rcMode = 0;
    m_state.surfingMode = 0;
    m_state.surfingTick = GetTickCount();
    m_state.rawSurfState2fa = 0;
    m_state.ped = g_pGame->GetPlayerPed();
    m_state.active = 0;
    m_state.wasted = 0;
    m_state.unknown131 = 0;
    m_state.zoneDisplayTick = 0;
    m_state.lastSendTick = GetTickCount();
    m_state.lastSpectatorSendTick = GetTickCount();
    m_state.lastChangedDataTick = GetTickCount();
    m_state.lastAimSendTick = m_state.lastSendTick;
    m_state.lastStatsSendTick = m_state.lastSendTick;
    m_state.spectating = 0;
    m_state.spectateType = 0;
    m_state.spectateId = 0xffffffff;
    m_state.rawFlag30a = 0;
    ResetData();
    BYTE i;
    for (i = 0; i < 13; i++)
    {
        m_state.lastWeapons[i] = 0;
        m_state.lastAmmo[i] = 0;
    }
    m_state.team = 0xff;
}

#if defined(MATCHING)
// the original emits one more inline copy here that only returns 1, owner unknown
// 0x00002eb0
inline BOOL LocalPlayerUnknownTrue()
{
    return TRUE;
}
#endif

// 0x00002ec0
void CLocalPlayer::ResetData()
{
#if defined(MATCHING)
    if (0)
        LocalPlayerUnknownTrue();
#endif
    m_state.hasSpawnInfo = 0;
    m_state.wantsAnotherClass = 0;
    m_state.waitingForSpawnReply = 0;
    *(DWORD*)&m_state.selectedClass = 0;
    m_state.interior = 0;
    m_state.lastVehicle = 0xffff;
    m_state.rcMode = 0;
    m_state.damageVehicle = 0xffff;
    m_state.cameraTargets[0] = 0xffff;
    m_state.cameraTargets[1] = 0xffff;
    m_state.cameraTargets[2] = 0xffff;
    memset(&m_state.headDirection, 0, 12);
    memset(&m_state.aim, 0, 31);
    memset(&m_state.trailer, 0, 54);
    memset(&m_state.onfoot, 0, 68);
    memset(&m_state.incar, 0, 63);
    DWORD(WINAPI * tick)() = GetTickCount;
    memset(&m_state.passenger, 0, 24);
    m_state.animation = 0;
    m_state.animationSent = 0;
    m_state.aimedPlayer = 0xffff;
    m_state.aimedActor = 0xffff;
    m_state.weaponsUpdateTick = tick();
    m_state.currentWeapon = 0;
    DWORD last = tick();
    m_state.surfingEntity = 0;
    m_state.surfingLocked = 0;
    m_state.cameraTargetTick = last;
}

// 0x00002fd0
void CLocalPlayer::ProcessHead()
{
    CPed* ped = m_state.ped;
    if (!ped)
        return;
    if (g_pGame && !g_pGame->DoesHeadMoves())
        return;
    if (ped->GetStuff())
        return;
    if (g_deviceObjectEdit && ((CObjectEdit*)g_deviceObjectEdit)->IsEditing())
        return;
    CMatrix matrix;
    m_state.ped->GetMatrix(&matrix);
    DWORD now = GetTickCount();
    if (now - m_state.headUpdateTick > 1000)
    {
        CameraAim* aim = AimStuff::GetInternalAim();
        CVector lookAt;
        lookAt.x = aim->front.x * 20.0f + matrix.position.x;
        lookAt.y = aim->front.y * 20.0f + matrix.position.y;
        lookAt.z = aim->front.z * 20.0f + matrix.position.z;
        m_state.headUpdateTick = now;
        m_state.headDirection.x = lookAt.x - matrix.position.x;
        m_state.headDirection.y = lookAt.y - matrix.position.y;
        m_state.headDirection.z = lookAt.z - matrix.position.z;
    }
    if (now - m_state.headTaskTick > 200)
    {
        CVector target;
        target.x = matrix.position.x + m_state.headDirection.x;
        target.y = matrix.position.y + m_state.headDirection.y;
        target.z = matrix.position.z + m_state.headDirection.z;
        m_state.ped->ApplyCommandTask(g_remoteHeadTask, 0, 2000, -1, &target, 0, 0.1f, 500, 3, 0);
        m_state.headTaskTick = now;
    }
}

// 0x00003110
void CLocalPlayer::SetSpecialAction(BYTE action)
{
    switch (action)
    {
        case 0:
            if (GetPed()->DoesDancing())
                GetPed()->StopDancing();
            if (GetPed()->UsingCellphone())
                GetPed()->EnableCellphone(FALSE);
            if (GetPed()->DoesUrinating())
                GetPed()->StopUrinating();
            if (GetPed()->GetStuff())
                GetPed()->DropStuff();
            if (GetPed()->HasJetpack())
                GetPed()->DisableJetpack();
            if (GetPed()->HasDanceState())
                GetPed()->SetDancePoseState(0);
            if (GetPed()->HasDanceStyle())
                GetPed()->SetSecondaryPoseState(0);
            break;
        case 2:
            if (!GetPed()->HasJetpack())
                GetPed()->EnableJetpack();
            break;
        case 5:
            GetPed()->StartDancing(0);
            break;
        case 6:
            GetPed()->StartDancing(1);
            break;
        case 7:
            GetPed()->StartDancing(2);
            break;
        case 8:
            GetPed()->StartDancing(3);
            break;
        case 10:
            GetPed()->HandsUp();
            break;
        case 11:
            if (!GetPed()->IsInVehicle())
                GetPed()->EnableCellphone(TRUE);
            break;
        case 13:
            if (GetPed()->UsingCellphone())
                GetPed()->EnableCellphone(FALSE);
            break;
        case 68:
            if (!GetPed()->IsInVehicle())
                GetPed()->StartUrinating();
            break;
        case 20:
            if (!GetPed()->IsInVehicle())
                GetPed()->GiveStuff(1);
            break;
        case 22:
            if (!GetPed()->IsInVehicle())
                GetPed()->GiveStuff(2);
            break;
        case 23:
            if (!GetPed()->IsInVehicle())
                GetPed()->GiveStuff(3);
            break;
        case 21:
            if (!GetPed()->IsInVehicle())
                GetPed()->GiveStuff(4);
            break;
        case 24:
            if (!GetPed()->HasDanceState())
                GetPed()->SetDancePoseState(1);
            break;
        case 25:
            if (!GetPed()->HasDanceStyle())
                GetPed()->SetSecondaryPoseState(1);
            break;
    }
}

// 0x00003390
BYTE CLocalPlayer::GetSpecialAction()
{
    if (GetPed()->HasJetpack())
        return 2;
    if (GetPed()->DoesDancing())
    {
        switch (*(DWORD*)((BYTE*)GetPed() + 0x2d6))
        {
        case 0:
            return 5;
        case 1:
            return 6;
        case 2:
            return 7;
        case 3:
            return 8;
        }
    }
    if (GetPed()->DoesHandsUp())
        return 10;
    if (GetPed()->UsingCellphone())
        return 11;
    if (GetPed()->DoesUrinating())
        return 68;
    if (GetPed()->IsDucking())
        return 1;
    if (GetPed()->GetVehicleTransitionTaskState())
        return 3;
    if (GetPed()->HasTaskType704())
        return 4;
    if (GetPed()->GetStuff())
    {
        if (GetPed()->GetStuff() == 1)
            return 20;
        if (GetPed()->GetStuff() == 2)
            return 22;
        if (GetPed()->GetStuff() == 3)
            return 23;
        if (GetPed()->GetStuff() == 4)
            return 21;
    }
    if (GetPed()->HasDanceState())
        return 24;
    if (GetPed()->HasDanceStyle())
        return 25;
    return 0;
}
// 0x000034b0
void CLocalPlayer::ApplySurfingPhysics()
{
    if (!m_state.surfingEntity)
        return;
    m_state.surfingEntity->GetMatrix(&g_localSurfEntityMatrix);
    m_state.ped->GetMatrix(&g_localSurfPedMatrix);
    m_state.surfingEntity->GetSpeed(&g_localSurfEntitySpeed);
    m_state.surfingEntity->GetTurnSpeed(&g_localSurfEntityTurnSpeed);
    WORD leftRight, upDown;
    m_state.ped->GetKeys(&leftRight, &upDown);
    KeyStuff::GetInternalKeys();
    if (m_state.surfingLocked && !leftRight && !upDown && !m_state.ped->HasTaskType211())
    {
        GameTransformPoint(&g_localSurfPedMatrix.position, &g_localSurfEntityMatrix, &m_state.surfingOffset);
        m_state.ped->ApplyMatrix(g_localSurfPedMatrix);
        m_state.ped->GetSpeed(&g_localSurfPedSpeed);
        g_localSurfPedSpeed.x = g_localSurfEntitySpeed.x;
        g_localSurfPedSpeed.y = g_localSurfEntitySpeed.y;
        m_state.ped->SetSpeed(g_localSurfPedSpeed);
        m_state.ped->GetTurnSpeed(&g_localSurfPedTurnSpeed);
        g_localSurfPedTurnSpeed.z = g_localSurfEntityTurnSpeed.z;
        m_state.ped->SetTurnSpeed(g_localSurfPedTurnSpeed);
    }
    else
    {
        GameInvertRwMatrix(&g_localSurfInverseMatrix, &g_localSurfEntityMatrix);
        GameTransformPoint(&m_state.surfingOffset, &g_localSurfInverseMatrix, &g_localSurfPedMatrix.position);
    }
}

// 0x00003630
__declspec(noinline) void CLocalPlayer::SetSurfingEntity(CEntity* entity, DWORD locked)
{
    m_state.surfingEntity = entity;
    m_state.surfingLocked = locked;
}

#if defined(MATCHING)
// 0x00003650
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CLocalPlayer::ProcessSurfing()
{
#if defined(MATCHING)
    // the original pools this literal here
    static const float g_localSurfVehicleMargin = 30.0f;
#endif
    // clang-format off
    __asm {
        sub esp, 0xc
        push ebx
        push ebp
        push esi
        mov esi, ecx
        mov ecx, dword ptr [esi]
        push edi
        call CPed::GetFloor
        mov edi, eax
        test edi, edi
        mov eax, dword ptr [g_pNetGame]
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0xc]
        mov edx, dword ptr [eax + 0x14]
        mov ebx, 0xffff
        mov ebp, ebx
        mov dword ptr [esp + 0x18], 0
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], edx
        je L3750
        push edi
        call CVehiclePool::Find
        mov ebx, eax
        test bx, bx
        je L3717
        cmp bx, bp
        je L3717
        cmp bx, 0x7d0
        jae L3750
        mov ecx, dword ptr [esp + 0x10]
        movzx eax, bx
        mov edx, dword ptr [ecx + eax*4 + 0x3074]
        test edx, edx
        je L3750
        mov edx, ecx
        mov edi, dword ptr [edx + eax*4 + 0x1134]
        test edi, edi
        je L3750
        mov ecx, edi
        call CVehicle::HasDriver
        test eax, eax
        jne L36f9
        mov ecx, edi
        call CEntity::GetModelIndex
        cmp eax, 0x239
        je L36f9
        mov ecx, edi
        call CEntity::GetModelIndex
        cmp eax, 0x23a
        jne L3750
    L36f9:
        mov ecx, edi
        call CEntity::GetDistanceToLocalPlayer
        fcomp dword ptr [g_localSurfVehicleMargin]
        fnstsw ax
        test ah, 5
        jp L3750
        mov dword ptr [esp + 0x18], 1
        jmp L3750
    L3717:
        mov ecx, dword ptr [esp + 0x14]
        push edi
        call CObjectPool::GetId
        mov ebp, eax
        test bp, bp
        je L3750
        _emit 0x66
        _emit 0x81
        _emit 0xfd
        _emit 0xff
        _emit 0xff // cmp bp, 0xffff
        je L3750
        mov ecx, dword ptr [esp + 0x14]
        push ebp
        call CObjectPool::Get
        test eax, eax
        je L3750
        mov ecx, eax
        call CObject::IsMoving
        test eax, eax
        je L3750
        mov dword ptr [esp + 0x18], 2
    L3750:
        mov ecx, dword ptr [esi]
        call CPed::HasTaskType208
        test eax, eax
        jne L394f
        mov ecx, dword ptr [esi]
        call CPed::HasTaskType704
        test eax, eax
        jne L394f
        mov ecx, dword ptr [esi]
        call CPed::GetVehicleTransitionTaskState
        test eax, eax
        jne L394f
        mov eax, dword ptr [esp + 0x18]
        xor edi, edi
        cmp eax, edi
        jne L3867
        mov eax, dword ptr [esi + 0x2e6]
        cmp eax, edi
        jne L37af
        mov dword ptr [esi + 0x2fa], edi
        mov dword ptr [esi + 0x2de], edi
        mov dword ptr [esi + 0x2e2], edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L37af:
        mov ebx, dword ptr [GetTickCount]
        mov ebp, 1
        cmp eax, ebp
        jne L3800
        call ebx
        sub eax, dword ptr [esi + 0x2da]
        cmp eax, 0x7d0
        jb L3800
        mov dword ptr [esi + 0x2e6], edi
        mov dword ptr [esi + 0x2ea], edi
        mov dword ptr [esi + 0x2ee], edi
        mov dword ptr [esi + 0x2f2], edi
        mov word ptr [esi + 0x2d8], 0xffff
        mov dword ptr [esi + 0x2de], edi
        mov dword ptr [esi + 0x2e2], edi
        mov dword ptr [esi + 0x2fa], edi
    L3800:
        cmp dword ptr [esi + 0x2e6], ebp
        jne L393d
        call ebx
        sub eax, dword ptr [esi + 0x2da]
        cmp eax, 0x7d0
        jae L393d
        xor eax, eax
        mov ax, word ptr [esi + 0x2d8]
        cmp ax, 0x7d0
        jae L383a
        mov ecx, dword ptr [esp + 0x10]
        push eax
        call CVehiclePool::Get
        jmp L3849
    L383a:
        mov ecx, dword ptr [esp + 0x14]
        add eax, 0xfffff830
        push eax
        call CObjectPool::Get
    L3849:
        cmp eax, edi
        je L3859
        mov dword ptr [esi + 0x2de], eax
        mov dword ptr [esi + 0x2e2], ebp
    L3859:
        pop edi
        mov dword ptr [esi + 0x2fa], ebp
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L3867:
        cmp eax, 1
        jne L38b7
        mov word ptr [esi + 0x2d8], bx
        call dword ptr [GetTickCount]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x2da], eax
        xor eax, eax
        mov ax, word ptr [esi + 0x2d8]
        push eax
        call CVehiclePool::Get
        mov ebx, eax
        cmp dword ptr [esi + 0x2e6], edi
        jne L38af
        mov ecx, esi
        mov dword ptr [esi + 0x2de], ebx
        mov dword ptr [esi + 0x2e2], edi
        call CLocalPlayer::ApplySurfingPhysics
    L38af:
        mov dword ptr [esi + 0x2de], ebx
        jmp L391a
    L38b7:
        cmp eax, 2
        jne L392b
        add ebp, 0x7d0
        mov word ptr [esi + 0x2d8], bp
        call dword ptr [GetTickCount]
        xor ecx, ecx
        mov cx, word ptr [esi + 0x2d8]
        sub cx, 0x7d0
        mov dword ptr [esi + 0x2da], eax
        push ecx
        mov ecx, dword ptr [esp + 0x18]
        call CObjectPool::Get
        mov edi, eax
        test edi, edi
        je L392b
        mov eax, dword ptr [esi + 0x2e6]
        test eax, eax
        jne L3914
        mov ecx, esi
        mov dword ptr [esi + 0x2de], edi
        mov dword ptr [esi + 0x2e2], 0
        call CLocalPlayer::ApplySurfingPhysics
    L3914:
        mov dword ptr [esi + 0x2de], edi
    L391a:
        mov eax, 1
        mov dword ptr [esi + 0x2e6], eax
        mov dword ptr [esi + 0x2e2], eax
    L392b:
        pop edi
        mov dword ptr [esi + 0x2fa], 2
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L393d:
        pop edi
        mov dword ptr [esi + 0x2fa], 0xffffffff
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L394f:
        xor eax, eax
        pop edi
        mov dword ptr [esi + 0x2fa], eax
        mov dword ptr [esi + 0x2de], eax
        mov dword ptr [esi + 0x2e2], eax
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    }
    // clang-format on
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        void* floor = m_state.ped->GetFloor();
        WORD vehicleId = 0xffff, objectId = 0xffff;
        int mode = 0;
        BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
        CVehiclePool* vehicles = *(CVehiclePool**)(pools + 0xc);
        CObjectPool* objects = *(CObjectPool**)(pools + 0x14);
        if (floor)
        {
            vehicleId = vehicles->Find(floor);
            if (vehicleId && vehicleId != 0xffff)
            {
                if (vehicleId < 2000 && vehicles->m_bNotEmpty[vehicleId])
                {
                    CVehicle* vehicle = vehicles->m_pObjects[vehicleId];
                    if (vehicle && (vehicle->HasDriver() || vehicle->GetModelIndex() == 569 || vehicle->GetModelIndex() == 570))
                    {
                        if (vehicle->GetDistanceToLocalPlayer() < g_objectStreamingVehicleMargin)
                            mode = 1;
                    }
                }
            }
            else
            {
                objectId = objects->GetId(floor);
                if (objectId && objectId != 0xffff)
                {
                    CObject* object = (CObject*)objects->Get(objectId);
                    if (object && object->IsMoving())
                        mode = 2;
                }
            }
        }
        if (m_state.ped->HasTaskType208() || m_state.ped->HasTaskType704() || m_state.ped->GetVehicleTransitionTaskState())
        {
            m_state.rawSurfState2fa = 0;
            m_state.surfingEntity = 0;
            m_state.surfingLocked = 0;
            goto c_end;
        }
        if (!mode)
        {
            if (!m_state.surfingMode)
            {
                m_state.rawSurfState2fa = 0;
                m_state.surfingEntity = 0;
                m_state.surfingLocked = 0;
                goto c_end;
            }
            if (m_state.surfingMode == 1 && GetTickCount() - m_state.surfingTick >= 2000)
            {
                m_state.surfingMode = 0;
                m_state.surfingOffset.x = 0.0f;
                m_state.surfingOffset.y = 0.0f;
                m_state.surfingOffset.z = 0.0f;
                m_state.surfingId = 0xffff;
                m_state.surfingEntity = 0;
                m_state.surfingLocked = 0;
                m_state.rawSurfState2fa = 0;
            }
            if (m_state.surfingMode == 1 && GetTickCount() - m_state.surfingTick < 2000)
            {
                WORD id = m_state.surfingId;
                CEntity* entity = id < 2000 ? (CEntity*)vehicles->Get(id) : objects->Get((WORD)(id - 2000));
                if (entity)
                {
                    m_state.surfingEntity = entity;
                    m_state.surfingLocked = 1;
                }
                m_state.rawSurfState2fa = 1;
                goto c_end;
            }
        }
        else
        {
            if (mode == 1)
            {
                m_state.surfingId = vehicleId;
                m_state.surfingTick = GetTickCount();
                CEntity* entity = vehicles->Get(m_state.surfingId);
                if (!m_state.surfingMode)
                {
                    m_state.surfingEntity = entity;
                    m_state.surfingLocked = 0;
                    ApplySurfingPhysics();
                }
                m_state.surfingEntity = entity;
                m_state.surfingMode = 1;
                m_state.surfingLocked = 1;
            }
            else if (mode == 2)
            {
                m_state.surfingId = (WORD)(objectId + 2000);
                m_state.surfingTick = GetTickCount();
                CEntity* entity = objects->Get((WORD)(m_state.surfingId - 2000));
                if (entity)
                {
                    if (!m_state.surfingMode)
                    {
                        m_state.surfingEntity = entity;
                        m_state.surfingLocked = 0;
                        ApplySurfingPhysics();
                    }
                    m_state.surfingEntity = entity;
                    m_state.surfingMode = 1;
                    m_state.surfingLocked = 1;
                }
            }
            m_state.rawSurfState2fa = 2;
            goto c_end;
        }
        m_state.rawSurfState2fa = 0xffffffff;
    c_end:;
    }
}
#else
// 0x00003650
void CLocalPlayer::ProcessSurfing()
{
    void* floor = m_state.ped->GetFloor();
    WORD vehicleId = 0xffff, objectId = 0xffff;
    int mode = 0;
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CVehiclePool* vehicles = *(CVehiclePool**)(pools + 0xc);
    CObjectPool* objects = *(CObjectPool**)(pools + 0x14);
    if (floor)
    {
        vehicleId = vehicles->Find(floor);
        if (vehicleId && vehicleId != 0xffff)
        {
            if (vehicleId < 2000 && vehicles->m_bNotEmpty[vehicleId])
            {
                CVehicle* vehicle = vehicles->m_pObjects[vehicleId];
                if (vehicle && (vehicle->HasDriver() || vehicle->GetModelIndex() == 569 || vehicle->GetModelIndex() == 570))
                {
                    if (vehicle->GetDistanceToLocalPlayer() < g_objectStreamingVehicleMargin)
                        mode = 1;
                }
            }
        }
        else
        {
            objectId = objects->GetId(floor);
            if (objectId && objectId != 0xffff)
            {
                CObject* object = (CObject*)objects->Get(objectId);
                if (object && object->IsMoving())
                    mode = 2;
            }
        }
    }
    if (m_state.ped->HasTaskType208() || m_state.ped->HasTaskType704() || m_state.ped->GetVehicleTransitionTaskState())
    {
        m_state.rawSurfState2fa = 0;
        m_state.surfingEntity = 0;
        m_state.surfingLocked = 0;
        return;
    }
    if (!mode)
    {
        if (!m_state.surfingMode)
        {
            m_state.rawSurfState2fa = 0;
            m_state.surfingEntity = 0;
            m_state.surfingLocked = 0;
            return;
        }
        if (m_state.surfingMode == 1 && GetTickCount() - m_state.surfingTick >= 2000)
        {
            m_state.surfingMode = 0;
            m_state.surfingOffset.x = 0.0f;
            m_state.surfingOffset.y = 0.0f;
            m_state.surfingOffset.z = 0.0f;
            m_state.surfingId = 0xffff;
            m_state.surfingEntity = 0;
            m_state.surfingLocked = 0;
            m_state.rawSurfState2fa = 0;
        }
        if (m_state.surfingMode == 1 && GetTickCount() - m_state.surfingTick < 2000)
        {
            WORD id = m_state.surfingId;
            CEntity* entity = id < 2000 ? (CEntity*)vehicles->Get(id) : objects->Get((WORD)(id - 2000));
            if (entity)
            {
                m_state.surfingEntity = entity;
                m_state.surfingLocked = 1;
            }
            m_state.rawSurfState2fa = 1;
            return;
        }
    }
    else
    {
        if (mode == 1)
        {
            m_state.surfingId = vehicleId;
            m_state.surfingTick = GetTickCount();
            CEntity* entity = vehicles->Get(m_state.surfingId);
            if (!m_state.surfingMode)
            {
                m_state.surfingEntity = entity;
                m_state.surfingLocked = 0;
                ApplySurfingPhysics();
            }
            m_state.surfingEntity = entity;
            m_state.surfingMode = 1;
            m_state.surfingLocked = 1;
        }
        else if (mode == 2)
        {
            m_state.surfingId = (WORD)(objectId + 2000);
            m_state.surfingTick = GetTickCount();
            CEntity* entity = objects->Get((WORD)(m_state.surfingId - 2000));
            if (entity)
            {
                if (!m_state.surfingMode)
                {
                    m_state.surfingEntity = entity;
                    m_state.surfingLocked = 0;
                    ApplySurfingPhysics();
                }
                m_state.surfingEntity = entity;
                m_state.surfingMode = 1;
                m_state.surfingLocked = 1;
            }
        }
        m_state.rawSurfState2fa = 2;
        return;
    }
    m_state.rawSurfState2fa = 0xffffffff;
}
#endif


// 0x00003970
inline DWORD CLocalPlayer::HasDataChanged(const void* previous, const void* current, DWORD length)
{
    DWORD changed = 0;
    if (GetTickCount() - m_state.lastChangedDataTick > 500 || memcmp(previous, current, length))
    {
        m_state.lastChangedDataTick = GetTickCount();
        changed = 1;
    }
    return changed;
}

// 0x000039c0
DWORD CLocalPlayer::GetInCarSendRate()
{
    if (m_state.ped)
    {
        if (((CNetGame*)g_pNetGame)->LanMode())
            return 15;
        return g_pGame->CountUsedPlayerSlots() + g_localInCarSendRate;
    }
    return 1000;
}

// 0x00003a00
DWORD CLocalPlayer::GetOnFootSendRate()
{
    if (m_state.ped)
    {
        if (((CNetGame*)g_pNetGame)->LanMode())
            return 15;
        return g_pGame->CountUsedPlayerSlots() + g_localOnFootSendRate;
    }
    return 1000;
}

// 0x00003a40
DWORD CLocalPlayer::GetSendRate()
{
    if (m_state.ped)
    {
        if (m_state.ped->IsInVehicle())
            return GetInCarSendRate();
        return GetOnFootSendRate();
    }
    return 1000;
}


// 0x00003a70
void CLocalPlayer::SendSpawnRequest()
{
    RakNet::BitStream stream;
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localSpawnRequestRpc, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00003af0
void CLocalPlayer::SetSpawnInfo(const void* info)
{
#if defined(DL_BUILD)
    memcpy(&m_state.spawnInfo, info, sizeof(LocalSpawnInfo));
#else  // DL_BUILD
    const BYTE* data = (const BYTE*)info;
    BYTE* spawn = (BYTE*)&m_state.spawnInfo;
    const size_t customModelOffset = offsetof(LocalSpawnInfo, customModel);
    const size_t tailOffset = offsetof(LocalSpawnInfo, unknown09);
    memcpy(spawn, data, customModelOffset);
    m_state.spawnInfo.customModel = 0;
    memcpy(spawn + tailOffset, data + customModelOffset, LocalSpawnInfoWireSize - customModelOffset);
#endif // DL_BUILD
    m_state.hasSpawnInfo = 1;
}


// 0x00003b20
BOOL CLocalPlayer::Spawn()
{
    if (!m_state.hasSpawnInfo)
        return FALSE;
    if (m_state.rawFlag30a == 1)
    {
        m_state.rawFlag30a = 0;
        if (g_renderSecondDialog)
            g_renderSecondDialog->SetVisible(false);
        g_pGame->SetCursorMode(0, FALSE);
    }
    CCamera* camera = g_pGame->m_pCamera;
    camera->Detach();
    camera->Restore();
    g_pGame->EnableHUD(TRUE);
    m_state.ped->SetControllable(TRUE);
    if (!g_localSkipInitialState)
        m_state.ped->SetInitialState();
    else
        g_localSkipInitialState = 0;
    g_pGame->RefreshRenderer(m_state.spawnInfo.position.x, m_state.spawnInfo.position.y);
    if (m_state.ped->HasDanceState())
        m_state.ped->SetDancePoseState(0);
    m_state.ped->SetSpawnInfo(&m_state.spawnInfo.position, m_state.spawnInfo.rotation);
    if (g_customModels && m_state.spawnInfo.customModel > 20000)
    {
        if (GameIsPedModel(m_state.spawnInfo.customModel))
            m_state.ped->SetModelIndex(m_state.spawnInfo.customModel);
        else if (g_customModels->DoesExist(m_state.spawnInfo.customModel))
            m_state.ped->SetModelIndex(m_state.spawnInfo.customModel);
        else
            m_state.ped->SetModelIndex(0);
    }
    else
        m_state.ped->SetModelIndex(m_state.spawnInfo.model);
    m_state.ped->ClearWeapons();
    m_state.ped->ResetDamageEntity();
    SetSpecialAction(0);
    int weapon = m_state.spawnInfo.weapons[2];
    m_state.surfingMode = 0;
    *(DWORD*)&m_state.surfingOffset = 0;
    *(DWORD*)&m_state.surfingOffset.y = 0;
    *(DWORD*)&m_state.surfingOffset.z = 0;
    m_state.surfingId = 0xffff;
    m_state.surfingEntity = 0;
    m_state.surfingLocked = 0;
    if (weapon != -1)
        m_state.ped->GiveWeapon(weapon, m_state.spawnInfo.ammo[2]);
    weapon = m_state.spawnInfo.weapons[1];
    if (weapon != -1)
        m_state.ped->GiveWeapon(weapon, m_state.spawnInfo.ammo[1]);
    weapon = m_state.spawnInfo.weapons[0];
    if (weapon != -1)
        m_state.ped->GiveWeapon(weapon, m_state.spawnInfo.ammo[0]);
    g_pGame->DisableTrainTraffic();
    UnFuck((void*)0x50ac20, 3);
    // GTA SA virtual addresses: native three-byte permanent RET8 patch.
    *(BYTE*)0x50ac20 = 0xc2;
    *(BYTE*)0x50ac21 = 8;
    *(BYTE*)0x50ac22 = 0;
    m_state.ped->Teleport(m_state.spawnInfo.position.x, m_state.spawnInfo.position.y, m_state.spawnInfo.position.z + 0.5f);
    m_state.ped->SetRotation(m_state.spawnInfo.rotation);
    m_state.wasted = 0;
    m_state.active = 1;
    m_state.waitingForSpawnReply = 0;
    RakNet::BitStream stream;
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localSpawnRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    m_state.zoneDisplayTick = GetTickCount() + 1000;
    return TRUE;
}

// 0x00003de0
void CLocalPlayer::SetColor(DWORD color)
{
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    PlayerColors::Set(*(WORD*)pool, color);
}

// 0x00003e00
DWORD CLocalPlayer::GetColorAsRGBA()
{
    return PlayerColors::Get(((CNetGame*)g_pNetGame)->GetPlayerPool()->GetLocalId());
}

// 0x00003e20
DWORD CLocalPlayer::GetColorAsARGB()
{
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    WORD player = players->GetLocalId();
    DWORD color = PlayerColors::Get(player);
    return (color >> 8) | 0xff000000;
}

// 0x00003e40
void CLocalPlayer::ProcessWorldBoundaries()
{
    if (g_pGame->GetCurrentInterior())
        return;
    CNetGameSettings* settings = ((CNetGame*)g_pNetGame)->settings;
    if (m_state.ped->EnforceWorldBoundries(settings->worldBounds[0], settings->worldBounds[1], settings->worldBounds[2], settings->worldBounds[3]))
    {
        m_state.ped->SetArmedWeapon(0, 0);
        g_pGame->DisplayGameText("Stay within the ~r~world boundries", 1000, 5);
    }
}

// 0x00003ea0
void CLocalPlayer::ProcessVehicleWorldBoundaries()
{
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    WORD id = vehicles->Find(m_state.ped->GetVehicle());
    if (g_pGame->GetCurrentInterior() || id == 0xffff || id >= 2000 || !vehicles->m_bNotEmpty[id])
        return;
    CVehicle* vehicle = vehicles->m_pObjects[id];
    if (!vehicle)
        return;
    CNetGameSettings* settings = ((CNetGame*)g_pNetGame)->settings;
    if (vehicle->EnforceWorldBoundries(settings->worldBounds[0], settings->worldBounds[1], settings->worldBounds[2], settings->worldBounds[3]))
        g_pGame->DisplayGameText("Stay within the ~r~world boundries", 1000, 5);
}

// 0x00003f40
void CLocalPlayer::RequestSpawn()
{
    if (m_state.rawFlag30a)
    {
        SendSpawnRequest();
        m_state.waitingForSpawnReply = 1;
    }
}

// 0x00003f60
void CLocalPlayer::PrepareForClassSelection()
{
    CPed* ped = m_state.ped;
    m_state.spawnPermission = 0;
    if (ped)
    {
        ped->SetInitialState();
        m_state.ped->SetHealth(100.0f);
        m_state.ped->SetControllable(FALSE);
    }
    DWORD(WINAPI * tick)() = GetTickCount;
    m_state.initialSelectionTick = tick();
    m_state.classSelectionTick = tick();
}

// 0x00003fb0
void CLocalPlayer::PrepareForClassSelection_Outcome(BOOL outcome)
{
    if (outcome)
    {
        CPed* ped = m_state.ped;
        if (ped)
        {
            ped->ClearWeapons();
            m_state.ped->SetModelIndex(m_state.spawnInfo.model);
        }
        m_state.spawnPermission = 1;
    }
}

// Does not use ECX or stack arguments.
// 0x00003ff0
DWORD GetCachedActivePlayerCount()
{
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    WORD id = 0;
    if (g_activePlayerCountCountdown)
    {
        g_activePlayerCountCountdown--;
        return g_cachedActivePlayerCount;
    }
    g_activePlayerCountCountdown = 30;
    g_cachedActivePlayerCount = 0;
    if (pool)
    {
        int largest = pool->GetLargestId();
        while (id <= largest)
        {
            if (pool->IsConnected(id) && pool->GetPlayer(id)->IsActive())
                g_cachedActivePlayerCount++;
            id++;
        }
    }
    return g_cachedActivePlayerCount;
}

// 0x00004080
void CLocalPlayer::ToggleSpectating(BOOL enabled)
{
    if (m_state.spectating && !m_state.wantsAnotherClass && !enabled)
        Spawn();
    else if (m_state.wantsAnotherClass && !enabled)
    {
        m_state.active = 0;
        m_state.hasSpawnInfo = 0;
    }
    m_state.spectating = enabled;
    m_state.spectateType = 0;
    m_state.spectateProcessed = 0;
    m_state.spectateId = 0xffffffff;
}

// 0x000040f0
void CLocalPlayer::SpectateVehicle(WORD id)
{
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    if (pool && id < 2000 && pool->m_bNotEmpty[id])
    {
        m_state.spectateType = 2;
        m_state.spectateId = id;
        m_state.spectateProcessed = 0;
    }
}

// 0x00004140
void CLocalPlayer::SpectatePlayer(WORD id)
{
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    if (!pool || !pool->IsConnected(id))
        return;
    CRemotePlayer* remote = pool->GetPlayer(id);
    BYTE state = *((BYTE*)remote + 0x1a);
    if (state && *((BYTE*)pool->GetPlayer(id) + 0x1a) != 32)
    {
        m_state.spectateType = 1;
        m_state.spectateId = id;
        m_state.spectateProcessed = 0;
    }
}

// 0x000041c0
DWORD CLocalPlayer::NeedsToSendOnfootData(WORD keys, WORD upDown, WORD leftRight)
{
    return keys != m_state.onfoot.keys || upDown != m_state.onfoot.upDown || leftRight != m_state.onfoot.leftRight ? 1 : 0;
}

// 0x000041f0
DWORD CLocalPlayer::NeedsToSendIncarData(WORD keys, WORD upDown, WORD leftRight)
{
    return keys != m_state.incar.keys || upDown != m_state.incar.upDown || leftRight != m_state.incar.leftRight ? 1 : 0;
}

// 0x00004230
BYTE CLocalPlayer::GetAimTargetOffset(WORD* id, CVector* offset)
{
    CVector hit;
    void* entity = m_state.ped->GetCameraAimHit(&hit);
    BYTE kind = 0;
    WORD selected = 0xffff;
    if (!entity)
        return 0;
    CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
    CObjectPool* objects = pools->objects;
    CPlayerPool* players = pools->players;
    CVehiclePool* vehicles = pools->vehicles;
    WORD player = players->Find(entity);
    if (player != 0xffff)
    {
        kind = 1;
        selected = player;
    }
    else
    {
        WORD vehicle = vehicles->Find(entity);
        if (vehicle != 0xffff)
        {
            kind = 2;
            selected = vehicle;
        }
        else
        {
            WORD object = objects->GetId(entity);
            if (object != 0xffff)
            {
                kind = 3;
                selected = object;
            }
        }
    }
    if (selected == 0)
        return 0;
    offset->x = hit.x - (*(CMatrix**)((BYTE*)entity + 0x14))->position.x;
    offset->y = hit.y - (*(CMatrix**)((BYTE*)entity + 0x14))->position.y;
    offset->z = hit.z - (*(CMatrix**)((BYTE*)entity + 0x14))->position.z;
    *id = selected;
    return kind;
}

#if defined(MATCHING)
// 0x00004300
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) bool CLocalPlayer::GetCameraTarget(WORD* targets)
{
    static const DWORD real_428c0000 = 0x428c0000;
    // clang-format off
    __asm {
        sub esp, 0x50
        push esi
        push edi
        call AimStuff::GetInternalAim
        mov esi, eax
        mov dword ptr [esp + 8], 0
        fld dword ptr [esi]
        fadd dword ptr [esi + 0xc]
        mov edi, dword ptr [esp + 0x5c]
        push 0
        push 0
        fstp dword ptr [esp + 0x20]
        push 0
        fld dword ptr [esi + 4]
        push 0
        fadd dword ptr [esi + 0x10]
        push 0
        push 0
        push 0
        fstp dword ptr [esp + 0x38]
        push 1
        fld dword ptr [esi + 8]
        lea eax, [esp + 0x28]
        fadd dword ptr [esi + 0x14]
        push eax
        lea ecx, [esp + 0x48]
        push ecx
        fstp dword ptr [esp + 0x48]
        lea edx, [esp + 0x34]
        fld dword ptr [esi]
        push edx
        fmul dword ptr [real_428c0000]
        lea eax, [esp + 0x44]
        push eax
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esi + 4]
        fmul dword ptr [real_428c0000]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 8]
        mov word ptr [edi], 0xffff
        fmul dword ptr [real_428c0000]
        mov word ptr [edi + 2], 0xffff
        mov word ptr [edi + 4], 0xffff
        mov word ptr [edi + 6], 0xffff
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esi]
        fmul dword ptr [real_428c0000]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esi + 4]
        fmul dword ptr [real_428c0000]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 8]
        fmul dword ptr [real_428c0000]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esp + 0x44]
        call GameProcessLineOfSightRaw
        mov eax, dword ptr [esp + 0x38]
        add esp, 0x30
        test eax, eax
        je L43f9
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0xc], ecx
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x14], eax
    L43f9:
        mov ecx, dword ptr [g_pNetGame]
        mov edx, dword ptr [ecx + 0x3de]
        mov ecx, dword ptr [edx + 0x14]
        lea eax, [esp + 0xc]
        push eax
        lea edx, [esp + 0x1c]
        push edx
        push 0x42200000
        call CObjectPool::FindInRay
        cmp ax, 0xffff
        je L4425
        mov word ptr [edi], ax
    L4425:
        fld dword ptr [esi]
        push 0
        fmul dword ptr [real_428c0000]
        push 0
        push 0
        push 0
        fadd dword ptr [esi + 0xc]
        push 1
        push 0
        fstp dword ptr [esp + 0x24]
        push 0
        fld dword ptr [esi + 4]
        push 1
        fmul dword ptr [real_428c0000]
        lea eax, [esp + 0x28]
        push eax
        lea ecx, [esp + 0x48]
        fadd dword ptr [esi + 0x10]
        push ecx
        lea edx, [esp + 0x34]
        fstp dword ptr [esp + 0x38]
        push edx
        fld dword ptr [esi + 8]
        lea eax, [esp + 0x44]
        fmul dword ptr [real_428c0000]
        push eax
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esp + 0x44]
        call GameProcessLineOfSightRaw
        mov eax, dword ptr [esp + 0x38]
        add esp, 0x30
        test eax, eax
        je L44a0
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0xc], ecx
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x14], eax
    L44a0:
        mov ecx, dword ptr [g_pNetGame]
        mov edx, dword ptr [ecx + 0x3de]
        mov ecx, dword ptr [edx + 0xc]
        push 0x3f800000
        lea eax, [esp + 0x10]
        push eax
        lea edx, [esp + 0x20]
        push edx
        push 0x42200000
        call CVehiclePool::FindInRay
        cmp ax, 0xffff
        je L44d2
        mov word ptr [edi + 2], ax
    L44d2:
        fld dword ptr [esi]
        push 0
        fmul dword ptr [real_428c0000]
        push 0
        push 0
        push 0
        fadd dword ptr [esi + 0xc]
        push 1
        push 0
        fstp dword ptr [esp + 0x24]
        push 1
        fld dword ptr [esi + 4]
        push 1
        fmul dword ptr [real_428c0000]
        lea eax, [esp + 0x28]
        push eax
        lea ecx, [esp + 0x48]
        fadd dword ptr [esi + 0x10]
        push ecx
        lea edx, [esp + 0x34]
        fstp dword ptr [esp + 0x38]
        push edx
        fld dword ptr [esi + 8]
        lea eax, [esp + 0x44]
        fmul dword ptr [real_428c0000]
        push eax
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esp + 0x44]
        call GameProcessLineOfSightRaw
        mov eax, dword ptr [esp + 0x38]
        add esp, 0x30
        test eax, eax
        je L454d
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0xc], ecx
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x14], eax
    L454d:
        mov ecx, dword ptr [g_pNetGame]
        mov edx, dword ptr [ecx + 0x3de]
        mov ecx, dword ptr [edx + 8]
        push 0x3f400000
        lea eax, [esp + 0x10]
        push eax
        lea edx, [esp + 0x20]
        push edx
        push 0x41a00000
        call CPlayerPool::FindInRay
        cmp ax, 0xffff
        je L457f
        mov word ptr [edi + 4], ax
    L457f:
        mov eax, dword ptr [g_pNetGame]
        mov ecx, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [ecx + 4]
        push 0x3f400000
        lea edx, [esp + 0x10]
        push edx
        lea eax, [esp + 0x20]
        push eax
        push 0x41a00000
        call CActorPool::FindInRay
        cmp ax, 0xffff
        je L45b0
        mov word ptr [edi + 6], ax
    L45b0:
        pop edi
        mov al, 1
        pop esi
        add esp, 0x50
        ret 4
    }
    // clang-format on
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        CameraAim* aim = AimStuff::GetInternalAim();
        CVector origin, end;
        void* entity = 0;
        BYTE collision[0x34];
        origin.x = aim->front.x + aim->source.x;
        origin.y = aim->front.y + aim->source.y;
        origin.z = aim->front.z + aim->source.z;
        end.x = aim->front.x * 70.0f + origin.x;
        end.y = aim->front.y * 70.0f + origin.y;
        end.z = aim->front.z * 70.0f + origin.z;
        targets[0] = 0xffff;
        targets[1] = 0xffff;
        targets[2] = 0xffff;
        targets[3] = 0xffff;
        end.x = aim->front.x * 70.0f + aim->source.x;
        end.y = aim->front.y * 70.0f + aim->source.y;
        end.z = aim->front.z * 70.0f + aim->source.z;
        GameProcessLineOfSightRaw(&origin, &end, collision, &entity, 1, 0, 0, 0, 0, 0, 0, 0);
        if (entity)
            memcpy(&end, collision, sizeof(CVector));
        WORD id = ((CNetGame*)g_pNetGame)->GetObjectPool()->FindInRay(40.0f, &origin, &end);
        if (id != 0xffff)
            targets[0] = id;
        end.x = aim->front.x * 70.0f + aim->source.x;
        end.y = aim->front.y * 70.0f + aim->source.y;
        end.z = aim->front.z * 70.0f + aim->source.z;
        GameProcessLineOfSightRaw(&origin, &end, collision, &entity, 1, 0, 0, 1, 0, 0, 0, 0);
        if (entity)
            memcpy(&end, collision, sizeof(CVector));
        id = ((CNetGame*)g_pNetGame)->GetVehiclePool()->FindInRay(40.0f, &origin, &end, 0x3f800000);
        if (id != 0xffff)
            targets[1] = id;
        end.x = aim->front.x * 70.0f + aim->source.x;
        end.y = aim->front.y * 70.0f + aim->source.y;
        end.z = aim->front.z * 70.0f + aim->source.z;
        GameProcessLineOfSightRaw(&origin, &end, collision, &entity, 1, 1, 0, 1, 0, 0, 0, 0);
        if (entity)
            memcpy(&end, collision, sizeof(CVector));
        id = ((CNetGame*)g_pNetGame)->GetPlayerPool()->FindInRay(20.0f, &origin, &end, 0x3f400000);
        if (id != 0xffff)
            targets[2] = id;
        id = ((CNetGame*)g_pNetGame)->GetActorPool()->FindInRay(20.0f, &origin, &end, 0.75f);
        if (id != 0xffff)
            targets[3] = id;
        { (void)(true); goto c_end; }
    c_end:;
    }
}
#else
// 0x00004300
bool CLocalPlayer::GetCameraTarget(WORD* targets)
{
    CameraAim* aim = AimStuff::GetInternalAim();
    CVector origin, end;
    void* entity = 0;
    BYTE collision[0x34];
    origin.x = aim->front.x + aim->source.x;
    origin.y = aim->front.y + aim->source.y;
    origin.z = aim->front.z + aim->source.z;
    end.x = aim->front.x * 70.0f + origin.x;
    end.y = aim->front.y * 70.0f + origin.y;
    end.z = aim->front.z * 70.0f + origin.z;
    targets[0] = 0xffff;
    targets[1] = 0xffff;
    targets[2] = 0xffff;
    targets[3] = 0xffff;
    end.x = aim->front.x * 70.0f + aim->source.x;
    end.y = aim->front.y * 70.0f + aim->source.y;
    end.z = aim->front.z * 70.0f + aim->source.z;
    GameProcessLineOfSightRaw(&origin, &end, collision, &entity, 1, 0, 0, 0, 0, 0, 0, 0);
    if (entity)
        memcpy(&end, collision, sizeof(CVector));
    WORD id = ((CNetGame*)g_pNetGame)->GetObjectPool()->FindInRay(40.0f, &origin, &end);
    if (id != 0xffff)
        targets[0] = id;
    end.x = aim->front.x * 70.0f + aim->source.x;
    end.y = aim->front.y * 70.0f + aim->source.y;
    end.z = aim->front.z * 70.0f + aim->source.z;
    GameProcessLineOfSightRaw(&origin, &end, collision, &entity, 1, 0, 0, 1, 0, 0, 0, 0);
    if (entity)
        memcpy(&end, collision, sizeof(CVector));
    id = ((CNetGame*)g_pNetGame)->GetVehiclePool()->FindInRay(40.0f, &origin, &end, 0x3f800000);
    if (id != 0xffff)
        targets[1] = id;
    end.x = aim->front.x * 70.0f + aim->source.x;
    end.y = aim->front.y * 70.0f + aim->source.y;
    end.z = aim->front.z * 70.0f + aim->source.z;
    GameProcessLineOfSightRaw(&origin, &end, collision, &entity, 1, 1, 0, 1, 0, 0, 0, 0);
    if (entity)
        memcpy(&end, collision, sizeof(CVector));
    id = ((CNetGame*)g_pNetGame)->GetPlayerPool()->FindInRay(20.0f, &origin, &end, 0x3f400000);
    if (id != 0xffff)
        targets[2] = id;
    id = ((CNetGame*)g_pNetGame)->GetActorPool()->FindInRay(20.0f, &origin, &end, 0.75f);
    if (id != 0xffff)
        targets[3] = id;
    return true;
}
#endif

// 0x000045c0
void CLocalPlayer::UpdateCameraTarget()
{
    if (!((CNetGame*)g_pNetGame)->updateCameraTarget)
    {
        m_state.cameraTargets[0] = 0xffff;
        m_state.cameraTargets[1] = 0xffff;
        m_state.cameraTargets[2] = 0xffff;
        m_state.cameraTargets[3] = 0xffff;
        return;
    }
    DWORD(WINAPI * tick)() = GetTickCount;
    if (tick() - m_state.cameraTargetTick <= 100)
        return;
    WORD targets[4];
    GetCameraTarget(targets);
    if (targets[0] != m_state.cameraTargets[0] || targets[1] != m_state.cameraTargets[1] || targets[2] != m_state.cameraTargets[2] || targets[3] != m_state.cameraTargets[3])
    {
        RakNet::BitStream stream;
        stream.Write((const char*)targets, 8);
        ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localCameraTargetRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
        memcpy(m_state.cameraTargets, targets, 8);
    }
    m_state.cameraTargetTick = tick();
}
// The selected RakNet dependency uses SA-MP's shifted reliability enumeration.
STATIC_ASSERT(HIGH_PRIORITY == 1 && RELIABLE_ORDERED == 9 && RELIABLE_SEQUENCED == 10);

// 0x00004710
void CLocalPlayer::DrawCameraTargetLabels()
{
    if (!g_commandCameraTargetLabels)
        return;
    char text[257];
    memset(text, 0, sizeof(text));
    g_deviceLabel->Begin();
    if (m_state.cameraTargets[0] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_OBJECT: ID(%u)", m_state.cameraTargets[0]);
        CObjectPool* objects = ((CNetGame*)g_pNetGame)->GetObjectPool();
        CEntity* entity = objects->Get(m_state.cameraTargets[0]);
        if (entity)
        {
            CMatrix matrix;
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                ((CObjectEdit*)g_deviceObjectEdit)->RenderAxes(&matrix, 1.0f);
            CVector position = matrix.position;
            g_deviceLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    if (m_state.cameraTargets[1] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_VEHICLE: ID(%u)", m_state.cameraTargets[1]);
        CEntity* entity = ((CNetGame*)g_pNetGame)->GetVehiclePool()->Get(m_state.cameraTargets[1]);
        if (entity)
        {
            CMatrix matrix;
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                ((CObjectEdit*)g_deviceObjectEdit)->RenderAxes(&matrix, 1.0f);
            CVector position = matrix.position;
            g_deviceLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    if (m_state.cameraTargets[2] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_PLAYER: ID(%u)", m_state.cameraTargets[2]);
        CRemotePlayer* remote = ((CNetGame*)g_pNetGame)->GetPlayerPool()->GetPlayer(m_state.cameraTargets[2]);
        CPed* entity;
        if (remote && (entity = remote->GetPed()) != 0)
        {
            CMatrix matrix;
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                ((CObjectEdit*)g_deviceObjectEdit)->RenderAxes(&matrix, 1.0f);
            CVector position = matrix.position;
            g_deviceLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    if (m_state.cameraTargets[3] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_ACTOR: ID(%u)", m_state.cameraTargets[3]);
        CEntity* entity = ((CNetGame*)g_pNetGame)->GetActorPool()->Get(m_state.cameraTargets[3]);
        if (entity)
        {
            CMatrix matrix;
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                ((CObjectEdit*)g_deviceObjectEdit)->RenderAxes(&matrix, 1.0f);
            CVector position = matrix.position;
            g_deviceLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    g_deviceLabel->End();
}

// 0x00004a30
inline WORD CLocalPlayer::GetAimedPlayer()
{
    if (!m_state.ped)
        return 0xffff;
    void* target = m_state.ped->GetAimedPed();
    if (!target)
        return 0xffff;
    if (!((CNetGame*)g_pNetGame)->GetPlayerPool())
        return 0xffff;
    return ((CNetGame*)g_pNetGame)->GetPlayerPool()->Find(target);
}

// 0x00004a60
inline WORD CLocalPlayer::GetAimedActor()
{
    if (!m_state.ped)
        return 0xffff;
    void* target = m_state.ped->GetAimedPed();
    if (!target)
        return 0xffff;
    if (!((CNetGame*)g_pNetGame)->GetActorPool())
        return 0xffff;
    return ((CNetGame*)g_pNetGame)->GetActorPool()->Find(target);
}

// 0x00004bd0
void CLocalPlayer::SendUnoccupiedData(WORD id, BYTE seat)
{
    CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
    CPlayerPool* players = pools->players;
    CVehiclePool* vehicles = pools->vehicles;
    if (id >= 2000 || !vehicles->m_bNotEmpty[id])
        return;
    CVehicle* vehicle = vehicles->m_pObjects[id];
    RakNet::BitStream stream;
    CMatrix matrix;
    CVector speed, turnSpeed;
    vehicle->GetMatrix(&matrix);
    vehicle->GetSpeed(&speed);
    vehicle->GetTurnSpeed(&turnSpeed);
    UnoccupiedSyncData data;
    data.vehicle = id;
    data.right = matrix.right;
    data.up = matrix.up;
    data.position = matrix.position;
    data.speed = speed;
    data.turnSpeed = turnSpeed;
    data.seat = seat;
    data.health = vehicle->GetHealth();
    stream.Write((BYTE)209);
    stream.Write((char*)&data, 67);
    ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
    vehicles->SetUnoccupiedSyncOwner(id, players->GetLocalId());
    vehicle->m_dwLocalUnoccupiedSync = 1;
}

// 0x00004db0
void CLocalPlayer::SendOnfootData()
{
    RakNet::BitStream stream;
    WORD leftRight, upDown;
    WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
    BYTE aim = m_state.ped->GetAim();
    CMatrix matrix;
    CVector speed;
    m_state.ped->GetMatrix(&matrix);
    m_state.ped->GetSpeed(&speed);
    LocalOnfootSyncData data;
    data.leftRight = leftRight;
    data.upDown = upDown;
    data.keys = keys;
    data.aim = aim;
    data.position = matrix.position;
    GameQuaternionFromMatrixComponents(&matrix, &data.rotation);
    GameQuaternionNormalize(&data.rotation);
    if (FloatOffset(data.rotation.w, m_state.onfoot.rotation.w) < 0.00001f &&
        FloatOffset(data.rotation.x, m_state.onfoot.rotation.x) < 0.00001f &&
        FloatOffset(data.rotation.y, m_state.onfoot.rotation.y) < 0.00001f &&
        FloatOffset(data.rotation.z, m_state.onfoot.rotation.z) < 0.00001f)
    {
        data.rotation = m_state.onfoot.rotation;
    }
    data.health = (BYTE)m_state.ped->GetHealth();
    data.armour = (BYTE)m_state.ped->GetArmour();
    data.weapon = m_state.ped->GetCurrentWeapon();
    data.specialAction = GetSpecialAction();
    data.speed = speed;
    if (m_state.surfingMode)
    {
        data.surfingOffset.x = m_state.surfingOffset.x;
        data.surfingOffset.y = m_state.surfingOffset.y;
        data.surfingOffset.z = m_state.surfingOffset.z;
        data.surfingVehicle = m_state.surfingId;
    }
    else
    {
        data.surfingOffset.x = 0;
        data.surfingOffset.y = 0;
        data.surfingOffset.z = 0;
        data.surfingVehicle = 0;
    }
    data.animation = m_state.animation;
    m_state.animationSent = 1;
    if (HasDataChanged(&m_state.onfoot, &data, 68))
    {
        stream.Write((BYTE)207);
        stream.Write((char*)&data, 68);
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_state.onfoot, &data, 68);
    }
}

// 0x00005090
void CLocalPlayer::SendAimData()
{
    RakNet::BitStream stream;
    CameraAim* aim = GetPed()->GetCameraAim();
    LocalAimSyncData data;
    data.cameraMode = GetPed()->GetCameraMode();
    memcpy(&data.front, aim, 24);
    data.aimZ = GetPed()->GetAimZ();
    float zoom, aspect;
    AimStuff::GetCameraExtZoomAndAspectRatio(&zoom, &aspect);
    data.aspect = (BYTE)(aspect * 255.0f);
    data.zoom = (BYTE)(zoom * 63.0f);
    DWORD* slot = (DWORD*)GetPed()->GetCurrentWeaponSlot();
    if (slot[1] == 2)
        data.weaponState = 3;
    else
        data.weaponState = (BYTE)(slot[2] > 1 ? 2 : slot[2]);
    if (HasDataChanged(&m_state.aim, &data, 31))
    {
        stream.Write((BYTE)203);
        stream.Write((char*)&data, 31);
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_state.aim, &data, 31);
    }
}

// 0x00005240
void CLocalPlayer::SendTrailerData(WORD id)
{
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    CVehicle* vehicle = vehicles->Get(id);
    if (!vehicle)
        return;
    CMatrix matrix;
    GameQuaternion rotation;
    vehicle->GetMatrix(&matrix);
    GameQuaternionFromMatrixComponents(&matrix, &rotation);
    GameQuaternionNormalize(&rotation);
    LocalTrailerSyncData data;
    data.vehicle = id;
    data.rotation = rotation;
    data.position = matrix.position;
    vehicle->GetSpeed(&data.speed);
    vehicle->GetTurnSpeed(&data.turnSpeed);
    if (HasDataChanged(&m_state.trailer, &data, 54))
    {
        RakNet::BitStream stream;
        stream.Write((BYTE)210);
        stream.Write((char*)&data, 54);
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_state.trailer, &data, 54);
    }
}

// 0x00005400
void CLocalPlayer::SendPassengerData()
{
    RakNet::BitStream stream;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    WORD leftRight, upDown;
    WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
    BYTE aim = m_state.ped->GetAim();
    LocalPassengerSyncData data;
    memset(&data, 0, sizeof(LocalPassengerSyncData));
    data.vehicle = vehicles->Find(m_state.ped->GetVehicle());
    if (data.vehicle == 0xffff)
        return;
    data.leftRight = leftRight;
    data.upDown = upDown;
    data.aim = aim;
    data.keys = keys;
    data.health = (BYTE)m_state.ped->GetHealth();
    data.armour = (BYTE)m_state.ped->GetArmour();
    data.seat = m_state.ped->GetVehicleSeatIndex();
    if (m_state.ped->HasDanceState())
        data.cuffed = 1;
    else
        data.cuffed = 0;
    data.driveBy = m_state.passengerDriveby;
    data.weapon = m_state.ped->GetCurrentWeapon();
    CMatrix matrix;
    m_state.ped->GetMatrix(&matrix);
    memcpy(&data.position, &matrix.position, sizeof(CVector));
    if (HasDataChanged(&m_state.passenger, &data, 24))
    {
        stream.Write((BYTE)211);
        stream.Write((char*)&data, 24);
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_state.passenger, &data, 24);
    }
    DWORD delay = 1000;
    if (m_state.passengerDriveby)
        delay = 100;
    if (GetTickCount() - m_state.lastAimSendTick > delay)
    {
        m_state.lastAimSendTick = GetTickCount();
        SendAimData();
    }
}

// 0x00005660
void CLocalPlayer::WastedNotification()
{
    RakNet::BitStream stream;
    WORD killer;
    BYTE reason = GetPed()->GetDeathInfo(&killer);
    stream.Write(reason);
    stream.Write(killer);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localWastedRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00005720
void CLocalPlayer::RequestClass(int selection)
{
    RakNet::BitStream stream;
    stream.Write(selection);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localRequestClassRpc, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x000057c0
void CLocalPlayer::SendInteriorChange(BYTE interior)
{
    ((BYTE*)this)[0x1d3] = interior;
    RakNet::BitStream stream;
    stream.Write(interior);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localInteriorChangeRpc, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005860
void CLocalPlayer::Chat(char* text)
{
    BYTE length = (BYTE)strlen(text);
    RakNet::BitStream stream;
    stream.Write(length);
    stream.Write(text, length);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localChatRpc, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005920
void CLocalPlayer::EnterVehicle(WORD vehicle, BOOL passenger)
{
    RakNet::BitStream stream;
    BYTE flag = 0;
    if (passenger)
        flag = 1;
    stream.Write(vehicle);
    stream.Write(flag);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localEnterVehicleRpc, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    CVehicle* object = vehicles->Get(vehicle);
    if (object && object->IsTrainPart())
    {
        DWORD handle = object->m_nHandle;
        Scripting::ProcessCommand(&g_localTrainCameraCommand, handle, 3, 2);
        g_localTrainCameraTick = GetTickCount();
    }
}

// Shared native surfing work buffers; matrix.position aliases are not new globals.

// 0x00005a40
void CLocalPlayer::ExitVehicle(WORD vehicle)
{
    RakNet::BitStream stream;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    CVehicle* object = vehicles->Get(vehicle);
    if (object)
    {
        if (!GetPed()->IsPassenger())
            m_state.lastVehicle = vehicle;
        if (object->IsTrainPart())
            g_pGame->m_pCamera->Restore();
        if (!object->IsRC())
        {
            stream.Write(vehicle);
            ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localExitVehicleRpc, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        }
    }
}

// 0x00005b50
void CLocalPlayer::SendStats()
{
    RakNet::BitStream stream;
    int money = g_pGame->GetPlayerMoney();
    DWORD drunk = GetPed()->GetDrunkLevel();
    stream.Write((BYTE)205);
    stream.Write(money);
    stream.Write(drunk);
    ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 0);
}

// 0x00005c20
void CLocalPlayer::ProcessVehicleDamage(WORD id)
{
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    if (id >= 2000 || !vehicles->m_bNotEmpty[id])
        return;
    CVehicle* vehicle = vehicles->m_pObjects[id];
    if (!vehicle)
        return;
    if (id != m_state.damageVehicle)
    {
        m_state.panelsDamage = vehicle->GetPanelsDamage();
        m_state.doorsDamage = vehicle->GetDoorsDamage();
        m_state.lightsDamage = vehicle->GetLightsDamage();
        m_state.tiresDamage = vehicle->GetTires();
        m_state.damageVehicle = id;
        return;
    }
    if (m_state.panelsDamage == vehicle->GetPanelsDamage() && m_state.doorsDamage == vehicle->GetDoorsDamage() && m_state.lightsDamage == vehicle->GetLightsDamage() &&
        m_state.tiresDamage == vehicle->GetTires())
        return;
    m_state.panelsDamage = vehicle->GetPanelsDamage();
    m_state.doorsDamage = vehicle->GetDoorsDamage();
    m_state.lightsDamage = vehicle->GetLightsDamage();
    m_state.tiresDamage = vehicle->GetTires();
    RakNet::BitStream stream;
    WORD sentId = m_state.damageVehicle;
    stream.Write(sentId);
    DWORD panels = m_state.panelsDamage;
    stream.Write(panels);
    DWORD doors = m_state.doorsDamage;
    stream.Write(doors);
    BYTE lights = m_state.lightsDamage;
    stream.Write(lights);
    BYTE tires = m_state.tiresDamage;
    stream.Write(tires);
    STATIC_ASSERT(HIGH_PRIORITY == 1 && RELIABLE == 8);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localVehicleDamageRpc, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005e30
void CLocalPlayer::NextClass()
{
    if (m_state.rawFlag30a)
    {
        m_state.spawnPermission = 0;
        CMatrix matrix;
        m_state.ped->GetMatrix(&matrix);
        if (m_state.selectedClass == (int)((CNetGame*)g_pNetGame)->settings->spawnsAvailable - 1)
            m_state.selectedClass = 0;
        else
            m_state.selectedClass++;
        g_pGame->GetAudio()->Play(1052, matrix.position.x, matrix.position.y, matrix.position.z);
        RequestClass(m_state.selectedClass);
    }
}

// 0x00005ec0
void CLocalPlayer::PrevClass()
{
    if (m_state.rawFlag30a)
    {
        m_state.spawnPermission = 0;
        CMatrix matrix;
        m_state.ped->GetMatrix(&matrix);
        if (m_state.selectedClass == 0)
            m_state.selectedClass = ((CNetGame*)g_pNetGame)->settings->spawnsAvailable - 1;
        else
            m_state.selectedClass--;
        g_pGame->GetAudio()->Play(1053, matrix.position.x, matrix.position.y, matrix.position.z);
        RequestClass(m_state.selectedClass);
    }
}

// 0x00005f40
void CLocalPlayer::ProcessClassSelection()
{
    if (!g_pGame->IsMenuVisible())
    {
        g_pGame->EnableHUD(FALSE);
        g_pGame->SetCursorMode(2, FALSE);
    }
    if (g_renderDialog && g_renderDialog->IsActive())
        return;
    if (!m_state.rawFlag30a)
    {
        g_renderSecondDialog->SetVisible(true);
        RECT rectangle;
        GetClientRect((HWND)g_pGame->GetWindowHandle(), &rectangle);
        g_renderSecondDialog->SetLocation(rectangle.right / 2 - g_renderSecondDialog->GetWidth() / 2, rectangle.bottom - g_renderSecondDialog->GetHeight() - 50);
        m_state.rawFlag30a = 1;
        RequestClass(m_state.selectedClass);
        return;
    }
    if (GetTickCount() - m_state.initialSelectionTick < 2000)
        return;
    if (!m_state.waitingForSpawnReply)
    {
        if (!GetSpawnPermission())
            return;
        if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) && !g_pInput->GetEnabledState())
        {
            RequestSpawn();
            return;
        }
    }
    if (!m_state.spawnPermission)
        return;
    DWORD elapsed = GetTickCount() - m_state.classSelectionTick;
    if ((GetAsyncKeyState(VK_LEFT) & 0x8000) && elapsed > 250)
    {
        m_state.classSelectionTick = GetTickCount();
        PrevClass();
        return;
    }
    if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) && elapsed > 250)
    {
        m_state.classSelectionTick = GetTickCount();
        NextClass();
    }
}

// 0x000060d0
void CLocalPlayer::UpdateWeapons()
{
    BYTE weapon = m_state.ped->GetCurrentWeapon();
    bool changed = false;
    WORD player = GetAimedPlayer();
    WORD actor = GetAimedActor();
    if (player != m_state.aimedPlayer || actor != m_state.aimedActor)
    {
        m_state.aimedPlayer = player;
        m_state.aimedActor = actor;
        changed = true;
    }
    else if (weapon == m_state.currentWeapon && GetTickCount() - m_state.weaponsUpdateTick < 100)
        return;
    if (weapon != m_state.currentWeapon)
        m_state.currentWeapon = weapon;
    RakNet::BitStream stream;
    stream.Write((BYTE)204);
    stream.Write(m_state.aimedPlayer);
    stream.Write(m_state.aimedActor);
    for (BYTE i = 0; i < 13; i++)
    {
        BYTE* slot = (BYTE*)m_state.ped->m_pGamePed + i * 0x1c;
        if (m_state.lastWeapons[i] != *(DWORD*)(slot + 0x5a0) || m_state.lastAmmo[i] != *(DWORD*)(slot + 0x5ac))
        {
            m_state.lastWeapons[i] = (BYTE)*(DWORD*)(slot + 0x5a0);
            m_state.lastAmmo[i] = *(DWORD*)((BYTE*)m_state.ped->m_pGamePed + i * 0x1c + 0x5ac);
            stream.Write(i);
            stream.Write(m_state.lastWeapons[i]);
            stream.Write((WORD)m_state.lastAmmo[i]);
            changed = true;
        }
    }
    if (changed)
    {
        m_state.weaponsUpdateTick = GetTickCount();
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 0);
    }
}

// 0x00006360
#if defined(MATCHING)
extern "C" void SpectatingEhHandlers();
extern "C" void __CxxFrameHandler();
#endif
#if defined(MATCHING)
extern "C" void fn_012c0dabb8();
#pragma comment(linker, "/alternatename:_fn_012c0dabb8=?Write@BitStream@RakNet@@QAEXPBDH@Z")
extern "C" void fn_6712370bef();
#pragma comment(linker, "/alternatename:_fn_6712370bef=?WriteBits@BitStream@RakNet@@QAEXPBEH_N@Z")
extern "C" void* fn_6bb765ddf4;
#pragma comment(linker, "/alternatename:_fn_6bb765ddf4=?g_pNetGame@@3PAXA")
extern "C" void* fn_7ebefb2416;
#pragma comment(linker, "/alternatename:_fn_7ebefb2416=?g_localTrainCameraCommand@@3UOpcodeInfo@Scripting@@B")
extern "C" void fn_8986ea64a1();
#pragma comment(linker, "/alternatename:_fn_8986ea64a1=??0BitStream@RakNet@@QAE@XZ")
extern "C" void fn_b84e6faa19();
#pragma comment(linker, "/alternatename:_fn_b84e6faa19=??1BitStream@RakNet@@QAE@XZ")
extern "C" void* fn_f1fec87baf;
#pragma comment(linker, "/alternatename:_fn_f1fec87baf=?g_localPedCameraCommand@@3UOpcodeInfo@Scripting@@B")
extern "C" void* fn_fd4553962f;
#pragma comment(linker, "/alternatename:_fn_fd4553962f=?g_pGame@@3PAVCGame@@A")
extern "C" const float real_41a00000;
#pragma comment(linker, "/alternatename:_real_41a00000=__real@41a00000")
__declspec(naked) void CLocalPlayer::ProcessSpectating()
{
    __asm
    {
    push -1
    push offset SpectatingEhHandlers + 11
    mov eax, dword ptr fs:[0]
    push eax
    mov dword ptr fs:[0], esp
    sub esp, 0x178
    push ebx
    push esi
    mov esi, ecx
    push edi
    lea ecx, [esp + 0x70]
    call fn_8986ea64a1
    lea eax, [esp + 0x14]
    push eax
    lea ecx, [esp + 0x14]
    push ecx
    mov ecx, dword ptr [esi]
    mov dword ptr [esp + 0x194], 0
    call CPed::GetKeys
    mov edx, dword ptr [fn_fd4553962f]
    mov ecx, dword ptr [edx + 4]
    mov ebx, eax
    lea eax, [esp + 0x30]
    push eax
    call CCamera::GetMatrix
    mov ecx, dword ptr [fn_6bb765ddf4]
    mov eax, dword ptr [ecx + 0x3de]
    mov edi, dword ptr [eax + 8]
    test edi, edi
    mov eax, dword ptr [eax + 0xc]
    mov dword ptr [esp + 0x2c], eax
    je L6677
    test eax, eax
    je L6677
    mov edx, dword ptr [esp + 0x60]
    mov eax, dword ptr [esp + 0x64]
    mov ecx, dword ptr [esp + 0x68]
    mov dword ptr [esp + 0x1e], edx
    mov dx, word ptr [esp + 0x10]
    mov dword ptr [esp + 0x22], eax
    mov ax, word ptr [esp + 0x14]
    mov dword ptr [esp + 0x26], ecx
    push ebp
    mov ecx, esi
    mov word ptr [esp + 0x1c], dx
    mov word ptr [esp + 0x1e], ax
    mov word ptr [esp + 0x20], bx
    call CLocalPlayer::GetOnFootSendRate
    mov ebp, dword ptr [GetTickCount]
    mov ebx, eax
    call ebp
    sub eax, dword ptr [esi + 0x137]
    cmp eax, ebx
    jbe L64a0
    call ebp
    push 1
    push 8
    lea ecx, [esp + 0x18]
    push ecx
    lea ecx, [esp + 0x80]
    mov dword ptr [esi + 0x137], eax
    mov byte ptr [esp + 0x1c], 0xd4
    call fn_6712370bef
    push 0x12
    lea edx, [esp + 0x20]
    push edx
    lea ecx, [esp + 0x7c]
    call fn_012c0dabb8
    mov eax, dword ptr [fn_6bb765ddf4]
    mov ecx, dword ptr [eax + 0x2c]
    mov edx, dword ptr [ecx]
    push 1
    push 6
    push 1
    lea eax, [esp + 0x80]
    push eax
    call dword ptr [edx + 0x18]
    mov ecx, esi
    call CLocalPlayer::GetOnFootSendRate
    mov ebx, eax
    shl ebx, 1
    call ebp
    sub eax, dword ptr [esi + 0x13b]
    cmp eax, ebx
    jbe L64a0
    call ebp
    mov ecx, esi
    mov dword ptr [esi + 0x13b], eax
    call CLocalPlayer::SendAimData
L64a0:
    mov ecx, dword ptr [fn_fd4553962f]
    xor ebx, ebx
    push ebx
    call CGame::EnableHUD
    mov ecx, dword ptr [esi]
    push 0x42c80000
    call CPed::SetHealth
    fld dword ptr [esp + 0x2a]
    mov ecx, dword ptr [esi]
    fadd dword ptr [real_41a00000]
    mov edx, dword ptr [esp + 0x26]
    mov eax, dword ptr [esp + 0x22]
    push ecx
    fstp dword ptr [esp]
    push edx
    push eax
    call CEntity::Teleport
    cmp byte ptr [esi + 0x313], 1
    jne L6558
    mov ax, word ptr [esi + 0x314]
    cmp ax, 0x3ec
    jae L64fb
    movzx ecx, ax
    cmp dword ptr [edi + ecx*4 + 0xfd6], ebx
    jne L6507
L64fb:
    mov byte ptr [esi + 0x313], bl
    mov dword ptr [esi + 0x318], ebx
L6507:
    cmp byte ptr [esi + 0x313], 1
    jne L6558
    xor ebp, ebp
    mov bp, word ptr [esi + 0x314]
    cmp bp, 0x3ec
    jae L6558
    movzx edx, bp
    cmp dword ptr [edi + edx*4 + 0xfd6], ebx
    je L6558
    push ebp
    mov ecx, edi
    call CPlayerPool::GetPlayer
    cmp dword ptr [eax + 4], ebx
    je L654c
    cmp byte ptr [eax + 0x1a], bl
    je L654c
    push ebp
    mov ecx, edi
    call CPlayerPool::GetPlayer
    cmp byte ptr [eax + 0x1a], 0x20
    jne L6558
L654c:
    mov byte ptr [esi + 0x313], bl
    mov dword ptr [esi + 0x318], ebx
L6558:
    cmp dword ptr [esi + 0x318], ebx
    jne L664a
    mov al, byte ptr [esi + 0x313]
    cmp al, bl
    jne L65bf
    mov ecx, dword ptr [esi]
    push 0x41200000
    push ebx
    push ebx
    call CPed::WarpFromVehicle
    mov eax, dword ptr [fn_fd4553962f]
    mov ecx, dword ptr [eax + 4]
    push ebx
    push ebx
    push ebx
    push 0x42480000
    push 0x42480000
    push 0x42480000
    call CCamera::SetPosition
    mov ecx, dword ptr [fn_fd4553962f]
    mov ecx, dword ptr [ecx + 4]
    push 2
    push 0x42480000
    push 0x42700000
    push 0x42700000
    call CCamera::LookAtPoint
    jmp L6640
L65bf:
    cmp al, 1
    jne L65fc
    xor ebp, ebp
    mov bp, word ptr [esi + 0x314]
    mov ecx, edi
    push ebp
    call CPlayerPool::IsConnected
    test eax, eax
    je L664a
    push ebp
    mov ecx, edi
    call CPlayerPool::GetPlayer
    mov eax, dword ptr [eax + 4]
    cmp eax, ebx
    je L664a
    movzx edx, byte ptr [esi + 0x312]
    mov eax, dword ptr [eax + 0x44]
    push 2
    push edx
    push eax
    push offset fn_f1fec87baf
    jmp L6638
L65fc:
    cmp al, 2
    jne L664a
    mov ebp, dword ptr [esp + 0x30]
    xor edi, edi
    mov di, word ptr [esi + 0x314]
    mov ecx, ebp
    push edi
    call CVehiclePool::DoesExist
    test eax, eax
    je L664a
    push edi
    mov ecx, ebp
    call CVehiclePool::Get
    cmp eax, ebx
    je L664a
    movzx ecx, byte ptr [esi + 0x312]
    mov eax, dword ptr [eax + 0x44]
    push 2
    push ecx
    push eax
    push offset fn_7ebefb2416
L6638:
    call Scripting::ProcessCommand
    add esp, 0x10
L6640:
    mov dword ptr [esi + 0x318], 1
L664a:
    lea ecx, [esp + 0x74]
    mov dword ptr [esp + 0x190], 0xffffffff
    call fn_b84e6faa19
    pop ebp
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [esp + 0x178]
    mov dword ptr fs:[0], ecx
    add esp, 0x184
    ret
L6677:
    lea ecx, [esp + 0x70]
    mov dword ptr [esp + 0x18c], 0xffffffff
    call fn_b84e6faa19
    mov ecx, dword ptr [esp + 0x184]
    pop edi
    pop esi
    pop ebx
    mov dword ptr fs:[0], ecx
    add esp, 0x184
    ret
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        RakNet::BitStream stream;
        LocalSpectatorSyncData data;
        CMatrix matrix;
        WORD leftRight, upDown;
        WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
        g_pGame->GetCamera()->GetMatrix(&matrix);
        CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
        CPlayerPool* players = pools->players;
        CVehiclePool* vehicles = pools->vehicles;
        if (!players || !vehicles)
            goto c_end;
        data.position.x = matrix.position.x;
        data.position.y = matrix.position.y;
        data.position.z = matrix.position.z;
        data.leftRight = leftRight;
        data.upDown = upDown;
        data.keys = keys;
        if (GetTickCount() - m_state.lastSpectatorSendTick > GetOnFootSendRate())
        {
            m_state.lastSpectatorSendTick = GetTickCount();
            BYTE packet = 212;
            stream.Write(packet);
            stream.Write((const char*)&data, sizeof(LocalSpectatorSyncData));
            ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 1);
            if (GetTickCount() - m_state.lastAimSendTick > GetOnFootSendRate() * 2)
            {
                m_state.lastAimSendTick = GetTickCount();
                SendAimData();
            }
        }
        g_pGame->EnableHUD(FALSE);
        m_state.ped->SetHealth(100.0f);
        m_state.ped->Teleport(data.position.x, data.position.y, data.position.z + 20.0f);
        if (m_state.spectateType == 1)
        {
            WORD id = *(WORD*)&m_state.spectateId;
            if (!players->IsConnected(id))
            {
                m_state.spectateType = 0;
                m_state.spectateProcessed = 0;
            }
        }
        if (m_state.spectateType == 1)
        {
            WORD id = *(WORD*)&m_state.spectateId;
            if (players->IsConnected(id))
            {
                CRemotePlayer* remote = players->GetPlayer(id);
                if (!remote->m_state.ped || !remote->GetState() || players->GetPlayer(id)->GetState() == 32)
                {
                    m_state.spectateType = 0;
                    m_state.spectateProcessed = 0;
                }
            }
        }
        if (m_state.spectateProcessed)
            goto c_end;
        if (!m_state.spectateType)
        {
            m_state.ped->WarpFromVehicle(0.0f, 0.0f, 10.0f);
            g_pGame->GetCamera()->SetPosition(50.0f, 50.0f, 50.0f, 0.0f, 0.0f, 0.0f);
            g_pGame->GetCamera()->LookAtPoint(60.0f, 60.0f, 50.0f, 2);
            m_state.spectateProcessed = 1;
        }
        else if (m_state.spectateType == 1)
        {
            WORD id = *(WORD*)&m_state.spectateId;
            if (!players->IsConnected(id))
                goto c_end;
            CPed* ped = players->GetPlayer(id)->m_state.ped;
            if (!ped)
                goto c_end;
            Scripting::ProcessCommand(&g_localPedCameraCommand, ped->m_nHandle, (DWORD)m_state.spectateCameraMode, 2);
            m_state.spectateProcessed = 1;
        }
        else if (m_state.spectateType == 2)
        {
            WORD id = *(WORD*)&m_state.spectateId;
            if (!vehicles->DoesExist(id))
                goto c_end;
            CVehicle* vehicle = vehicles->Get(id);
            if (!vehicle)
                goto c_end;
            Scripting::ProcessCommand(&g_localTrainCameraCommand, vehicle->m_nHandle, (DWORD)m_state.spectateCameraMode, 2);
            m_state.spectateProcessed = 1;
        }
    c_end:;
    }
}
#else
// 0x00006360
void CLocalPlayer::ProcessSpectating()
{
    RakNet::BitStream stream;
    LocalSpectatorSyncData data;
    CMatrix matrix;
    WORD leftRight, upDown;
    WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
    g_pGame->GetCamera()->GetMatrix(&matrix);
    CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
    CPlayerPool* players = pools->players;
    CVehiclePool* vehicles = pools->vehicles;
    if (!players || !vehicles)
        return;
    data.position.x = matrix.position.x;
    data.position.y = matrix.position.y;
    data.position.z = matrix.position.z;
    data.leftRight = leftRight;
    data.upDown = upDown;
    data.keys = keys;
    if (GetTickCount() - m_state.lastSpectatorSendTick > GetOnFootSendRate())
    {
        m_state.lastSpectatorSendTick = GetTickCount();
        BYTE packet = 212;
        stream.Write(packet);
        stream.Write((const char*)&data, sizeof(LocalSpectatorSyncData));
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 1);
        if (GetTickCount() - m_state.lastAimSendTick > GetOnFootSendRate() * 2)
        {
            m_state.lastAimSendTick = GetTickCount();
            SendAimData();
        }
    }
    g_pGame->EnableHUD(FALSE);
    m_state.ped->SetHealth(100.0f);
    m_state.ped->Teleport(data.position.x, data.position.y, data.position.z + 20.0f);
    if (m_state.spectateType == 1)
    {
        WORD id = *(WORD*)&m_state.spectateId;
        if (!players->IsConnected(id))
        {
            m_state.spectateType = 0;
            m_state.spectateProcessed = 0;
        }
    }
    if (m_state.spectateType == 1)
    {
        WORD id = *(WORD*)&m_state.spectateId;
        if (players->IsConnected(id))
        {
            CRemotePlayer* remote = players->GetPlayer(id);
            if (!remote->m_state.ped || !remote->GetState() || players->GetPlayer(id)->GetState() == 32)
            {
                m_state.spectateType = 0;
                m_state.spectateProcessed = 0;
            }
        }
    }
    if (m_state.spectateProcessed)
        return;
    if (!m_state.spectateType)
    {
        m_state.ped->WarpFromVehicle(0.0f, 0.0f, 10.0f);
        g_pGame->GetCamera()->SetPosition(50.0f, 50.0f, 50.0f, 0.0f, 0.0f, 0.0f);
        g_pGame->GetCamera()->LookAtPoint(60.0f, 60.0f, 50.0f, 2);
        m_state.spectateProcessed = 1;
    }
    else if (m_state.spectateType == 1)
    {
        WORD id = *(WORD*)&m_state.spectateId;
        if (!players->IsConnected(id))
            return;
        CPed* ped = players->GetPlayer(id)->m_state.ped;
        if (!ped)
            return;
        Scripting::ProcessCommand(&g_localPedCameraCommand, ped->m_nHandle, (DWORD)m_state.spectateCameraMode, 2);
        m_state.spectateProcessed = 1;
    }
    else if (m_state.spectateType == 2)
    {
        WORD id = *(WORD*)&m_state.spectateId;
        if (!vehicles->DoesExist(id))
            return;
        CVehicle* vehicle = vehicles->Get(id);
        if (!vehicle)
            return;
        Scripting::ProcessCommand(&g_localTrainCameraCommand, vehicle->m_nHandle, (DWORD)m_state.spectateCameraMode, 2);
        m_state.spectateProcessed = 1;
    }
}
#endif

// 0x000066b0
void CLocalPlayer::SendTakeDamage(WORD player, float damage, DWORD weapon, DWORD bodyPart)
{
    // Native scales and stores the float before constructing the stream.
    damage *= 0.33f;
    RakNet::BitStream stream;
    stream.Write(true);
    stream.Write(player);
    stream.Write(damage);
    stream.Write(weapon);
    stream.Write(bodyPart);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localPlayerDamageRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x000067c0
void CLocalPlayer::SendGiveDamage(WORD player, float damage, DWORD weapon, DWORD bodyPart)
{
    damage *= 0.33f;
    RakNet::BitStream stream;
    stream.Write(false);
    stream.Write(player);
    stream.Write(damage);
    stream.Write(weapon);
    stream.Write(bodyPart);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localPlayerDamageRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x000068d0
void CLocalPlayer::SendActorDamage(WORD actor, float damage, DWORD weapon, DWORD bodyPart)
{
    RakNet::BitStream stream;
    stream.Write(false);
    stream.Write(actor);
    stream.Write(damage);
    stream.Write(weapon);
    stream.Write(bodyPart);
    ((CNetGame*)g_pNetGame)->rakClient->RPC((int*)&g_localActorDamageRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x000069d0
void CLocalPlayer::SendBullet(PedBulletData* data)
{
    if (!m_state.ped)
        return;
    BYTE type = 0;
    WORD id = 0xffff;
    BulletSyncData payload;
    memset(&payload, 0, sizeof(BulletSyncData));
    if (m_state.ped->GetCurrentWeapon() == 34 && !data->entity)
        return;
    if (data->entity)
    {
        CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
        CPlayerPool* players = pools->players;
        CVehiclePool* vehicles = pools->vehicles;
        CObjectPool* objects = pools->objects;
        if (players && vehicles)
        {
            WORD player = players->Find(data->entity);
            if (player != 0xffff)
            {
                type = 1;
                id = player;
            }
            else
            {
                WORD vehicle = vehicles->Find(data->entity);
                if (vehicle != 0xffff)
                {
                    type = 2;
                    id = vehicle;
                }
                else
                {
                    WORD object = objects->GetId(data->entity);
                    if (object != 0xffff)
                    {
                        type = 3;
                        id = object;
                    }
                    else
                    {
                        BYTE* backend = (BYTE*)data->entity;
                        CVector world;
                        world.x = 0;
                        world.y = 0;
                        world.z = 0;
                        CMatrix* matrix = *(CMatrix**)(backend + 0x14);
                        if (matrix)
                        {
                            GameTransformPoint(&world, matrix, &data->offset);
                            data->offset.x = world.x;
                            data->offset.y = world.y;
                            data->offset.z = world.z;
                        }
                        else
                        {
                            data->offset.x = *(float*)(backend + 4) + data->offset.x;
                            data->offset.y = *(float*)(backend + 8) + data->offset.y;
                            data->offset.z = *(float*)(backend + 0xc) + data->offset.z;
                        }
                    }
                }
            }
        }
    }
    payload.type = type;
    payload.targetId = id;
    payload.origin.x = data->origin.x;
    payload.origin.y = data->origin.y;
    payload.origin.z = data->origin.z;
    payload.target.x = data->target.x;
    payload.target.y = data->target.y;
    payload.target.z = data->target.z;
    payload.offset.x = data->offset.x;
    payload.offset.y = data->offset.y;
    payload.offset.z = data->offset.z;
    payload.weapon = m_state.ped->GetCurrentWeapon();
    RakNet::BitStream stream;
    stream.Write((BYTE)206);
    stream.Write((const char*)&payload, 40);
    ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 0);
}

#if defined(MATCHING)
// 0x00006c10
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) bool CLocalPlayer::ProcessUnoccupiedSync(WORD id, CVehicle* vehicle)
{
    static const DWORD real_42b40000 = 0x42b40000;
    // clang-format off
    __asm {
        sub esp, 0xc
        push ebx
        push ebp
        push esi
        push edi
        mov dword ptr [esp + 0x14], ecx
        call dword ptr [GetTickCount]
        mov edi, dword ptr [esp + 0x24]
        mov eax, dword ptr [g_pNetGame]
        mov esi, dword ptr [edi + 0x4c]
        mov ecx, dword ptr [eax + 0x3de]
        mov ebp, dword ptr [ecx + 8]
        xor ebx, ebx
        cmp esi, ebx
        je L6dce
        mov edx, dword ptr [esp + 0x14]
        cmp dword ptr [edx], ebx
        je L6dce
        mov ecx, edi
        call CVehicle::IsTrainPart
        test eax, eax
        jne L6dce
        mov eax, dword ptr [esi + 0x460]
        cmp eax, ebx
        je L6c74
        mov ecx, dword ptr [eax + 0x46c]
        test ch, 1
        jne L6dc5
    L6c74:
        mov ecx, edi
        call CEntity::GetDistanceToLocalPlayer
        fcomp dword ptr [real_42b40000]
        fnstsw ax
        test ah, 0x41
        je L6dc5
        mov ecx, edi
        call CEntity::IsStationary
        test eax, eax
        jne L6dc5
        mov ecx, edi
        call CVehicle::GetTractor
        test eax, eax
        jne L6dc5
        lea edx, [esi + 0x464]
    L6cb0:
        mov ecx, dword ptr [edx]
        cmp ecx, ebx
        je L6cbe
        cmp dword ptr [ecx + 0x598], ebx
        je L6d00
    L6cbe:
        inc eax
        add edx, 4
        cmp eax, 7
        jle L6cb0
        movzx eax, word ptr [ebp]
        mov dword ptr [esp + 0x18], ebx
        mov ebx, dword ptr [ebp + 0x22]
        cmp ebx, eax
        mov dword ptr [esp + 0x10], 0x47c35000
        jge L6ce0
        mov ebx, eax
    L6ce0:
        xor esi, esi
        test ebx, ebx
        jl L6d8e
        _emit 0x8d
        _emit 0x9b
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00 // lea ebx, [ebx]
    L6cf0:
        movzx ecx, word ptr [ebp]
        cmp esi, ecx
        jne L6d2d
        mov edx, dword ptr [esp + 0x14]
        mov edi, dword ptr [edx]
        jmp L6d49
    L6d00:
        mov edx, dword ptr [esp + 0x14]
        mov esi, dword ptr [edx]
        cmp ecx, dword ptr [esi + 0x2a4]
        jne L6dce
        inc al
        mov ecx, edx
        push eax
        mov eax, dword ptr [esp + 0x24]
        push eax
        call CLocalPlayer::SendUnoccupiedData
        pop edi
        pop esi
        pop ebp
        mov al, 1
        pop ebx
        add esp, 0xc
        ret 8
    L6d2d:
        cmp si, 0x3ec
        ja L6d85
        movzx eax, si
        mov eax, dword ptr [ebp + eax*4 + 0x26]
        test eax, eax
        je L6d85
        mov eax, dword ptr [eax + 8]
        test eax, eax
        je L6d85
        mov edi, dword ptr [eax + 4]
    L6d49:
        test edi, edi
        je L6d85
        mov ecx, edi
        call CEntity::DoesExist
        test eax, eax
        je L6d85
        mov ecx, dword ptr [esp + 0x24]
        push ecx
        mov ecx, edi
        call CPed::GetDistanceToEntity
        test esi, esi
        je L6d7d
        fcom dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 5
        jp L6d83
        fstp dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x18], esi
        jmp L6d85
    L6d7d:
        fstp dword ptr [esp + 0x10]
        jmp L6d85
    L6d83:
        fstp st(0)
    L6d85:
        inc esi
        cmp esi, ebx
        jle L6cf0
    L6d8e:
        movzx edx, word ptr [ebp]
        cmp dword ptr [esp + 0x18], edx
        jne L6dce
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [real_42b40000]
        fnstsw ax
        test ah, 0x41
        jp L6dce
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x14]
        push 0
        push eax
        call CLocalPlayer::SendUnoccupiedData
        pop edi
        pop esi
        pop ebp
        mov al, 1
        pop ebx
        add esp, 0xc
        ret 8
    L6dc5:
        mov dword ptr [edi + 0x7f], ebx
        mov dword ptr [edi + 0x83], ebx
    L6dce:
        pop edi
        pop esi
        pop ebp
        xor al, al
        pop ebx
        add esp, 0xc
        ret 8
    }
    // clang-format on
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        GetTickCount();
        BYTE* backend = (BYTE*)vehicle->m_pGameVehicle;
        CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
        if (!backend || !m_state.ped || vehicle->IsTrainPart())
            { (void)(false); goto c_end; }
        BYTE* driver = *(BYTE**)(backend + 0x460);
        if ((driver && (*(DWORD*)(driver + 0x46c) & 0x100)) || vehicle->GetDistanceToLocalPlayer() > 90.0f ||
            vehicle->IsStationary() || vehicle->GetTractor())
        {
            vehicle->m_dwLocalUnoccupiedSync = 0;
            vehicle->m_dwRemoteUnoccupiedSync = 0;
            { (void)(false); goto c_end; }
        }
        for (int seat = 0; seat <= 7; seat++)
        {
            BYTE* passenger = *(BYTE**)(backend + 0x464 + seat * 4);
            if (passenger && !*(DWORD*)(passenger + 0x598))
            {
                if (passenger == *(BYTE**)((BYTE*)m_state.ped + 0x2a4))
                {
                    SendUnoccupiedData(id, (BYTE)(seat + 1));
                    { (void)(true); goto c_end; }
                }
                { (void)(false); goto c_end; }
            }
        }
        int closest = 0;
        int largest = players->GetLargestId();
        if (largest < players->GetLocalId())
            largest = players->GetLocalId();
        float best = 100000.0f;
        for (int index = 0; index <= largest; index++)
        {
            CPed* ped;
            if (index == players->GetLocalId())
                ped = m_state.ped;
            else
            {
                CRemotePlayer* remote = players->GetPlayer((WORD)index);
                if (!remote)
                    continue;
                ped = remote->GetPed();
            }
            if (ped && ped->DoesExist())
            {
                float distance = ped->GetDistanceToEntity(vehicle);
                if (index)
                {
                    if (distance < best)
                    {
                        best = distance;
                        closest = index;
                    }
                }
                else
                    best = distance;
            }
        }
        if (closest == players->GetLocalId() && best <= 90.0f)
        {
            SendUnoccupiedData(id, 0);
            { (void)(true); goto c_end; }
        }
        { (void)(false); goto c_end; }
    c_end:;
    }
}
#else
// 0x00006c10
bool CLocalPlayer::ProcessUnoccupiedSync(WORD id, CVehicle* vehicle)
{
    GetTickCount();
    BYTE* backend = (BYTE*)vehicle->m_pGameVehicle;
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    if (!backend || !m_state.ped || vehicle->IsTrainPart())
        return false;
    BYTE* driver = *(BYTE**)(backend + 0x460);
    if ((driver && (*(DWORD*)(driver + 0x46c) & 0x100)) || vehicle->GetDistanceToLocalPlayer() > 90.0f ||
        vehicle->IsStationary() || vehicle->GetTractor())
    {
        vehicle->m_dwLocalUnoccupiedSync = 0;
        vehicle->m_dwRemoteUnoccupiedSync = 0;
        return false;
    }
    for (int seat = 0; seat <= 7; seat++)
    {
        BYTE* passenger = *(BYTE**)(backend + 0x464 + seat * 4);
        if (passenger && !*(DWORD*)(passenger + 0x598))
        {
            if (passenger == *(BYTE**)((BYTE*)m_state.ped + 0x2a4))
            {
                SendUnoccupiedData(id, (BYTE)(seat + 1));
                return true;
            }
            return false;
        }
    }
    int closest = 0;
    int largest = players->GetLargestId();
    if (largest < players->GetLocalId())
        largest = players->GetLocalId();
    float best = 100000.0f;
    for (int index = 0; index <= largest; index++)
    {
        CPed* ped;
        if (index == players->GetLocalId())
            ped = m_state.ped;
        else
        {
            CRemotePlayer* remote = players->GetPlayer((WORD)index);
            if (!remote)
                continue;
            ped = remote->GetPed();
        }
        if (ped && ped->DoesExist())
        {
            float distance = ped->GetDistanceToEntity(vehicle);
            if (index)
            {
                if (distance < best)
                {
                    best = distance;
                    closest = index;
                }
            }
            else
                best = distance;
        }
    }
    if (closest == players->GetLocalId() && best <= 90.0f)
    {
        SendUnoccupiedData(id, 0);
        return true;
    }
    return false;
}
#endif

// 0x00006de0
void CLocalPlayer::ProcessPassengerEntry()
{
    KeyPad* keys = KeyStuff::GetInternalKeys();
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    if (keys->keys1[8] && !keys->keys2[8])
    {
        WORD id = vehicles->FindNearestToLocalPlayer();
        if (id < 2000 && vehicles->m_bNotEmpty[id])
        {
            CVehicle* vehicle = vehicles->Get(id);
            if (vehicle->GetDistanceToLocalPlayer() < 8.0f)
            {
                if (m_state.ped->GetCurrentWeapon() == 46)
                    m_state.ped->SetArmedWeapon(0, 0);
                m_state.ped->EnterVehicle(vehicle->m_nHandle, TRUE);
                EnterVehicle(id, TRUE);
            }
        }
    }
}

// 0x00006e80
void CLocalPlayer::SendIncarData()
{
    RakNet::BitStream stream;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    WORD leftRight, upDown;
    WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
    BYTE aim = m_state.ped->GetAim();
    LocalIncarSyncData data;
    memset(&data, 0, sizeof(LocalIncarSyncData));
    if (!m_state.ped)
        return;
    data.vehicle = vehicles->Find(m_state.ped->GetVehicle());
    if (data.vehicle == 0xffff)
        return;
    data.leftRight = leftRight;
    data.upDown = upDown;
    data.keys = keys;
    data.aim = aim;
    CVehicle* vehicle = vehicles->Get(data.vehicle);
    if (!vehicle)
        return;
    CMatrix matrix;
    CVector speed;
    GameQuaternion rotation;
    vehicle->GetMatrix(&matrix);
    vehicle->GetSpeed(&speed);
    GameQuaternionFromMatrixComponents(&matrix, &rotation);
    GameQuaternionNormalize(&rotation);
    data.rotation = rotation;
    if (FloatOffset(data.rotation.w, m_state.incar.rotation.w) < 0.00001f &&
        FloatOffset(data.rotation.x, m_state.incar.rotation.x) < 0.00001f &&
        FloatOffset(data.rotation.y, m_state.incar.rotation.y) < 0.00001f &&
        FloatOffset(data.rotation.z, m_state.incar.rotation.z) < 0.00001f)
    {
        data.rotation = m_state.incar.rotation;
    }
    data.position = matrix.position;
    data.speed = speed;
    data.health = vehicle->GetHealth();
    data.pedHealth = (BYTE)m_state.ped->GetHealth();
    data.armour = (BYTE)m_state.ped->GetArmour();
    data.weapon = m_state.ped->GetCurrentWeapon();
    data.trailer = 0;
    CVehicle* trailer = vehicle->GetTrailer();
    if (trailer && trailer->m_pGameVehicle && trailer->GetTractor() == vehicle)
    {
        vehicle->SetTrailer(trailer);
        data.trailer = vehicles->Find(trailer->m_pGameVehicle);
    }
    else
        vehicle->SetTrailer(0);
    if (vehicle->GetModelIndex() == 520)
        data.modelData = vehicle->GetHydraThrusters();
    else if (vehicle->GetModelIndex() == 538 || vehicle->GetModelIndex() == 537 || vehicle->GetModelIndex() == 449)
        *(float*)&data.modelData = vehicle->GetTrainSpeed();
    else if (vehicle->GetSubtype() == 2 || vehicle->GetSubtype() == 6)
        *(float*)&data.modelData = vehicle->GetBackendFloat648();
    else
        data.modelData = 0;
    data.siren = vehicle->SirenEnabled() != 0;
    data.landingGear = vehicle->GetLandingGearState() != 0;
    if (HasDataChanged(&m_state.incar, &data, 63))
    {
        stream.Write((BYTE)200);
        stream.Write((char*)&data, 63);
        ((CNetGame*)g_pNetGame)->rakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_state.incar, &data, 63);
    }
    if (data.trailer && data.trailer < 2000)
        SendTrailerData(data.trailer);
    if (vehicle->HasTurret() || GetTickCount() - m_state.lastAimSendTick > 1000)
    {
        m_state.lastAimSendTick = GetTickCount();
        SendAimData();
    }
}

#if defined(MATCHING)
// the original only has the pooled 0.0f literal
extern "C" const DWORD real_00000000;
#pragma comment(linker, "/alternatename:_real_00000000=__real@00000000")
#endif
#if defined(MATCHING)
// 0x000072d0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) BOOL CLocalPlayer::Process()
{
    // 0x00117980
    static const char g_localClassSelectionMessage[] = "Returning to class selection after next death";
    // clang-format off
    __asm {
        sub esp, 0x10
        push ebx
        push ebp
        push esi
        mov esi, ecx
        mov eax, dword ptr [esi + 0xf4]
        xor ebp, ebp
        cmp eax, ebp
        je L77c0
        cmp dword ptr [esi], ebp
        je L77b8
        mov ecx, dword ptr [g_deviceSpawnScreen]
        push ebp
        call CSpawnScreen::SetText
        cmp dword ptr [esi + 0xf8], ebp
        jne L730f
        mov ecx, dword ptr [esi]
        call CPed::GetState
        cmp al, 0x36
        je L731e
    L730f:
        mov ecx, dword ptr [esi]
        call CPed::IsDead
        test eax, eax
        je L744d
    L731e:
        cmp dword ptr [esi + 0x12c], ebp
        mov eax, dword ptr [esi + 0x2fe]
        je L7339
        cmp eax, ebp
        jne L733d
        mov ecx, esi
        call CLocalPlayer::Spawn
        jmp L7349
    L7339:
        cmp eax, ebp
        je L7349
    L733d:
        mov dword ptr [esi + 0xf4], ebp
        mov dword ptr [esi + 0x181], ebp
    L7349:
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x12c], ebp
        mov byte ptr [esi + 0x313], 0
        mov dword ptr [esi + 0x314], 0xffffffff
        mov dword ptr [esi + 0x318], ebp
        call CPed::DoesDancing
        test eax, eax
        je L7378
        mov ecx, dword ptr [esi]
        call CPed::StopDancing
    L7378:
        mov ecx, dword ptr [esi]
        call CPed::UsingCellphone
        test eax, eax
        je L738b
        mov ecx, dword ptr [esi]
        push ebp
        call CPed::EnableCellphone
    L738b:
        mov ecx, dword ptr [esi]
        call CPed::DoesUrinating
        test eax, eax
        je L739d
        mov ecx, dword ptr [esi]
        call CPed::StopUrinating
    L739d:
        mov ecx, dword ptr [esi]
        call CPed::GetStuff
        test eax, eax
        je L73af
        mov ecx, dword ptr [esi]
        call CPed::DropStuff
    L73af:
        mov ecx, dword ptr [esi]
        push ebp
        call CPed::SetDrunkLevel
        mov ecx, dword ptr [esi]
        push 1
        call CPed::SetControllable
        cmp dword ptr [esi + 0x1d4], ebp
        je L73d5
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x1d4], ebp
        mov eax, dword ptr [ecx]
        call dword ptr [eax + 4]
    L73d5:
        mov ecx, dword ptr [esi]
        call CPed::IsInVehicle
        test eax, eax
        je L7417
        mov ecx, dword ptr [esi]
        call CPed::IsPassenger
        test eax, eax
        jne L7417
        mov ecx, esi
        call CLocalPlayer::SendIncarData
        mov ecx, dword ptr [g_pNetGame]
        mov edx, dword ptr [ecx + 0x3de]
        mov ecx, dword ptr [esi]
        mov ebx, dword ptr [edx + 0xc]
        call CPed::GetVehicle
        push eax
        mov ecx, ebx
        call CVehiclePool::Find
        mov word ptr [esi + 0xfe], ax
    L7417:
        mov ecx, dword ptr [esi]
        call CPed::CallBackend730AndVehicle490
        mov ecx, esi
        call CLocalPlayer::WastedNotification
        mov dword ptr [esi + 0xf4], ebp
        mov dword ptr [esi + 0xf8], 1
        mov ecx, dword ptr [g_pGame]
        push ebp
        call CGame::EnableZoneDisplaying
        pop esi
        pop ebp
        mov eax, 1
        pop ebx
        add esp, 0x10
        ret
    L744d:
        lea eax, [esp + 0x18]
        push eax
        lea ecx, [esp + 0x18]
        push ecx
        mov ecx, dword ptr [esi]
        call CPed::GetKeys
        mov ecx, esi
        mov dword ptr [esp + 0xc], eax
        call CLocalPlayer::DrawCameraTargetLabels
        mov ecx, dword ptr [esi]
        call CPed::DoesDancing
        test eax, eax
        je L7499
        mov ecx, dword ptr [g_pGame]
        push ebp
        call CGame::EnableHUD
        mov ecx, dword ptr [esi]
        call CPed::ProcessDancing
        call KeyStuff::GetInternalKeys
        cmp word ptr [eax + 0x1e], bp
        je L7499
        mov ecx, dword ptr [esi]
        call CPed::StopDancing
    L7499:
        mov ecx, dword ptr [esi]
        call CPed::HasDanceState
        test eax, eax
        je L74ab
        mov ecx, dword ptr [esi]
        call CPed::ProcessDancePoseWeapon
    L74ab:
        mov ecx, dword ptr [esi]
        call CPed::HasDanceStyle
        test eax, eax
        je L74bd
        mov ecx, dword ptr [esi]
        call CPed::ProcessSecondaryPoseWeapon
    L74bd:
        mov ecx, dword ptr [esi]
        call CPed::DoesHandsUp
        test eax, eax
        je L74dc
        call KeyStuff::GetInternalKeys
        cmp word ptr [eax + 0x1e], bp
        je L74dc
        mov ecx, dword ptr [esi]
        push 1
        call CPed::SetControllable
    L74dc:
        mov ecx, dword ptr [esi]
        call CPed::DoesUrinating
        test eax, eax
        je L74f2
        call KeyStuff::GetInternalKeys
        cmp word ptr [eax + 0x1e], bp
        jne L7508
    L74f2:
        mov ecx, dword ptr [esi]
        call CPed::DoesUrinating
        test eax, eax
        je L750f
        mov ecx, dword ptr [esi]
        call CPed::IsInVehicle
        test eax, eax
        je L750f
    L7508:
        mov ecx, dword ptr [esi]
        call CPed::StopUrinating
    L750f:
        mov ecx, dword ptr [esi]
        call CPed::GetStuff
        test eax, eax
        je L7540
        call KeyStuff::GetInternalKeys
        cmp word ptr [eax + 0x1e], bp
        jne L7539
        mov ecx, dword ptr [esi]
        call CPed::IsInVehicle
        test eax, eax
        jne L7539
        mov ecx, dword ptr [esi]
        call CPed::ApplyStuff
        jmp L7540
    L7539:
        mov ecx, dword ptr [esi]
        call CPed::DropStuff
    L7540:
        mov ecx, dword ptr [esi]
        call CPed::ProcessDrunk
        mov ecx, dword ptr [esi]
        call CPed::IsInVehicle
        test eax, eax
        je L7564
        mov ecx, dword ptr [esi]
        call CPed::DoesDancing
        test eax, eax
        je L7564
        mov ecx, dword ptr [esi]
        call CPed::StopDancing
    L7564:
        mov ecx, dword ptr [esi]
        call CPed::ResetLocalControlWord
        mov ecx, dword ptr [esi]
        call CPed::GetPackedAnimation
        cmp eax, ebp
        jne L758e
        cmp dword ptr [esi + 0x100], ebp
        je L759a
        cmp dword ptr [esi + 0x104], ebp
        je L759a
        mov dword ptr [esi + 0x100], ebp
        jmp L759a
    L758e:
        mov dword ptr [esi + 0x100], eax
        mov dword ptr [esi + 0x104], ebp
    L759a:
        push edi
        mov edi, dword ptr [GetTickCount]
        call edi
        mov ebx, eax
        mov eax, dword ptr [g_localTrainCameraTick]
        cmp eax, -1
        je L75dd
        mov edx, ebx
        sub edx, eax
        cmp edx, 0x1388
        jbe L75dd
        mov ecx, dword ptr [esi]
        call CPed::IsInVehicle
        test eax, eax
        jne L75dd
        mov eax, dword ptr [g_pGame]
        mov ecx, dword ptr [eax + 4]
        call CCamera::Restore
        mov dword ptr [g_localTrainCameraTick], 0xffffffff
    L75dd:
        cmp ebx, dword ptr [esi + 0x30e]
        jl L7602
        mov ecx, dword ptr [g_pNetGame]
        mov edx, dword ptr [ecx + 0x3d5]
        mov ecx, dword ptr [g_pGame]
        xor eax, eax
        mov al, byte ptr [edx + 0x21]
        push eax
        call CGame::EnableZoneDisplaying
    L7602:
        mov ecx, dword ptr [g_pGame]
        call CGame::ProcessCheckpoints
        mov edx, dword ptr [esi + 0x13f]
        mov ecx, ebx
        sub ecx, edx
        cmp ecx, 0x3e8
        jbe L762c
        mov ecx, esi
        call CLocalPlayer::SendStats
        mov dword ptr [esi + 0x13f], ebx
    L762c:
        mov ecx, esi
        call CLocalPlayer::UpdateWeapons
        mov ecx, dword ptr [g_pGame]
        call CGame::GetCurrentInterior
        cmp al, byte ptr [esi + 0x1d3]
        mov byte ptr [esp + 0x14], al
        je L7656
        mov edx, dword ptr [esp + 0x14]
        push edx
        mov ecx, esi
        call CLocalPlayer::SendInteriorChange
    L7656:
        mov ecx, esi
        call CLocalPlayer::UpdateCameraTarget
        cmp dword ptr [esi + 0x12c], ebp
        je L7677
        mov ecx, esi
        call CLocalPlayer::ProcessSpectating
        mov dword ptr [esi + 0x1cf], ebp
        jmp L77b7
    L7677:
        mov ecx, dword ptr [esi]
        call CPed::GetState
        cmp al, 0x32
        jne L7832
        mov ecx, dword ptr [esi]
        call CPed::IsPassenger
        test eax, eax
        jne L7832
        mov ecx, dword ptr [esi]
        call CPed::RemoveWeaponWhenEnteringVehicle
        mov ecx, esi
        call CLocalPlayer::ProcessHead
        mov ecx, esi
        call CLocalPlayer::ProcessVehicleWorldBoundaries
        mov edx, dword ptr [esi + 0x13b]
        mov eax, ebx
        sub eax, edx
        cmp eax, 0x3e8
        jbe L76c8
        mov ecx, esi
        mov dword ptr [esi + 0x13b], ebx
        call CLocalPlayer::SendAimData
    L76c8:
        mov ecx, dword ptr [g_pNetGame]
        mov edx, dword ptr [ecx + 0x3de]
        mov ebp, dword ptr [edx + 0xc]
        test ebp, ebp
        je L76f1
        mov ecx, dword ptr [esi]
        call CPed::GetVehicle
        push eax
        mov ecx, ebp
        call CVehiclePool::Find
        mov word ptr [esi + 0xfc], ax
    L76f1:
        xor edi, edi
        mov di, word ptr [esi + 0xfc]
        mov ecx, ebp
        push edi
        call CVehiclePool::Get
        push edi
        mov ecx, esi
        mov ebp, eax
        call CLocalPlayer::ProcessVehicleDamage
        test ebp, ebp
        je L7736
        mov eax, dword ptr [esi + 0x1d4]
        test eax, eax
        jne L7740
        mov ecx, ebp
        call CVehicle::IsRC
        test eax, eax
        je L7736
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx]
        call dword ptr [eax + 8]
        mov dword ptr [esi + 0x1d4], 1
    L7736:
        mov eax, dword ptr [esi + 0x1d4]
        test eax, eax
        je L7787
    L7740:
        test ebp, ebp
        jne L7753
        mov ecx, dword ptr [esi]
        push ebp
        call CPed::SetHealth
        mov ecx, dword ptr [esi]
        call CPed::Kill
    L7753:
        mov eax, dword ptr [esi + 0x1d4]
        test eax, eax
        je L7787
        test ebp, ebp
        je L7787
        mov ecx, ebp
        call CVehicle::GetHealth
        fld dword ptr [real_00000000]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L7787
        mov ecx, dword ptr [esi]
        push 0
        call CPed::SetHealth
        mov ecx, dword ptr [esi]
        call CPed::Kill
    L7787:
        mov ecx, esi
        call CLocalPlayer::GetInCarSendRate
        sub ebx, dword ptr [esi + 0x133]
        cmp ebx, eax
        jbe L77ab
        call dword ptr [GetTickCount]
        mov ecx, esi
        mov dword ptr [esi + 0x133], eax
        call CLocalPlayer::SendIncarData
    L77ab:
        mov dword ptr [esi + 0x1cf], 0
    L77b5:
        xor ebp, ebp
    L77b7:
        pop edi
    L77b8:
        cmp dword ptr [esi + 0xf4], ebp
        jne L77de
    L77c0:
        mov ecx, dword ptr [esi]
        cmp ecx, ebp
        je L77de
        call CPed::GetDrunkLevel
        test eax, eax
        jle L77de
        mov ecx, dword ptr [esi]
        push ebp
        call CPed::SetDrunkLevel
        mov ecx, dword ptr [esi]
        call CPed::ProcessDrunk
    L77de:
        cmp dword ptr [esi + 0x12c], ebp
        je L79fb
        cmp dword ptr [esi + 0xf4], ebp
        jne L79fb
        cmp dword ptr [esi + 0x30a], 1
        jne L781f
        mov dword ptr [esi + 0x30a], ebp
        mov eax, dword ptr [g_renderSecondDialog]
        cmp eax, ebp
        je L7812
        mov byte ptr [eax + 0x13], 0
    L7812:
        mov ecx, dword ptr [g_pGame]
        push ebp
        push ebp
        call CGame::SetCursorMode
    L781f:
        mov ecx, esi
        call CLocalPlayer::ProcessSpectating
        pop esi
        pop ebp
        mov eax, 1
        pop ebx
        add esp, 0x10
        ret
    L7832:
        mov ecx, dword ptr [esi]
        call CPed::GetState
        cmp al, 1
        je L791a
        mov ecx, dword ptr [esi]
        call CPed::GetState
        cmp al, 0xc
        je L791a
        mov ecx, dword ptr [esi]
        call CPed::GetState
        cmp al, 0x32
        jne L77b7
        mov ecx, dword ptr [esi]
        call CPed::IsPassenger
        test eax, eax
        je L77b7
        mov ecx, esi
        call CLocalPlayer::ProcessHead
        cmp dword ptr [esi + 0x1d4], ebp
        je L788a
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x1d4], ebp
        mov edx, dword ptr [ecx]
        call dword ptr [edx + 4]
    L788a:
        call KeyStuff::GetInternalKeys
        mov ecx, dword ptr [esi]
        mov ebp, eax
        call CPed::GetCurrentWeapon
        mov eax, dword ptr [esi + 0x1cf]
        test eax, eax
        jne L78c0
        cmp word ptr [ebp + 0x24], 0
        je L78f1
        mov ecx, dword ptr [esi]
        call CPed::EnablePassengerDrivebyMode
        test eax, eax
        je L78f1
        mov dword ptr [esi + 0x1cf], 1
        jmp L78f1
    L78c0:
        mov ecx, dword ptr [esi]
        call CPed::GetCurrentWeapon
        test al, al
        je L78d6
        mov ecx, dword ptr [esi]
        call CPed::CurrentWeaponHasAmmo
        test eax, eax
        jne L78f1
    L78d6:
        mov eax, dword ptr [esi + 0x1cf]
        test eax, eax
        je L78f1
        mov ecx, dword ptr [esi]
        call CPed::StopTaskType1022
        mov dword ptr [esi + 0x1cf], 0
    L78f1:
        mov ecx, esi
        call CLocalPlayer::GetInCarSendRate
        sub ebx, dword ptr [esi + 0x133]
        cmp ebx, eax
        jbe L77b5
        call edi
        mov ecx, esi
        mov dword ptr [esi + 0x133], eax
        call CLocalPlayer::SendPassengerData
        jmp L77b5
    L791a:
        mov ecx, esi
        call CLocalPlayer::ProcessSurfing
        mov ecx, esi
        call CLocalPlayer::ProcessHead
        cmp dword ptr [esi + 0x1d4], ebp
        je L793d
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x1d4], ebp
        mov eax, dword ptr [ecx]
        call dword ptr [eax + 4]
    L793d:
        mov ecx, esi
        call CLocalPlayer::ProcessPassengerEntry
        mov ecx, esi
        call CLocalPlayer::ProcessWorldBoundaries
        mov ax, word ptr [esi + 0xfc]
        cmp ax, 0xffff
        je L7968
        mov word ptr [esi + 0xfe], ax
        mov word ptr [esi + 0xfc], 0xffff
    L7968:
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x10]
        push ecx
        push edx
        push eax
        mov ecx, esi
        call CLocalPlayer::NeedsToSendOnfootData
        test eax, eax
        jne L7995
        call CLocalPlayer::GetOnFootSendRate
        mov edx, dword ptr [esi + 0x133]
        mov ecx, ebx
        sub ecx, edx
        cmp ecx, eax
        jbe L79a4
    L7995:
        call edi
        mov ecx, esi
        mov dword ptr [esi + 0x133], eax
        call CLocalPlayer::SendOnfootData
    L79a4:
        test byte ptr [esp + 0x10], 0x84
        jne L79bd
        mov ecx, dword ptr [esi + 0x13b]
        mov edx, ebx
        sub edx, ecx
        cmp edx, 0x3e8
        jmp L79e1
    L79bd:
        cmp dword ptr [g_netStatsShotCompMode], 2
        mov edx, dword ptr [esi + 0x13b]
        jne L79da
        mov ecx, dword ptr [g_localAimSendRate]
        mov eax, ebx
        sub eax, edx
        cmp eax, ecx
        jmp L79e1
    L79da:
        mov ecx, ebx
        sub ecx, edx
        cmp ecx, 0x64
    L79e1:
        jbe L79f0
        mov ecx, esi
        mov dword ptr [esi + 0x13b], ebx
        call CLocalPlayer::SendAimData
    L79f0:
        mov dword ptr [esi + 0x1cf], ebp
        jmp L77b7
    L79fb:
        cmp dword ptr [esi + 0x2fe], ebp
        jne L7a2e
        push 0x73
        call dword ptr [GetAsyncKeyState]
        test ax, ax
        je L7a2e
        mov dword ptr [esi + 0x2fe], 1
        mov edx, dword ptr [g_pChat]
        push offset g_localClassSelectionMessage
        push edx
        call CChat::AddInfoMessage
        add esp, 8
    L7a2e:
        cmp dword ptr [esi + 0xf8], ebp
        je L7ae1
        mov ecx, dword ptr [esi]
        call CPed::GetState
        cmp al, 0x37
        je L7ae1
        mov ecx, dword ptr [esi]
        call CPed::GetState
        cmp al, 0x36
        je L7ae1
        mov ecx, dword ptr [esi]
        call CPed::HasAccessory
        test eax, eax
        je L7a6a
        mov ecx, dword ptr [esi]
        call CPed::DeleteAllAccessories
    L7a6a:
        mov ecx, dword ptr [esi]
        call CPed::HasDanceState
        test eax, eax
        je L7a7d
        mov ecx, dword ptr [esi]
        push ebp
        call CPed::SetDancePoseState
    L7a7d:
        cmp dword ptr [esi + 0x143], ebp
        je L7ac2
        cmp dword ptr [esi + 0x2fe], ebp
        jne L7ac2
        mov eax, dword ptr [g_pNetGame]
        cmp dword ptr [eax + 0x3cd], 5
        jne L7ac2
        mov ecx, dword ptr [esi]
        call CPed::GetHealth
        fcomp dword ptr [real_00000000]
        fnstsw ax
        test ah, 0x41
        jne L7b1d
        mov ecx, esi
        call CLocalPlayer::Spawn
        pop esi
        pop ebp
        mov eax, 1
        pop ebx
        add esp, 0x10
        ret
    L7ac2:
        mov ecx, esi
        mov dword ptr [esi + 0xf8], ebp
        call CLocalPlayer::PrepareForClassSelection
        mov dword ptr [esi + 0x2fe], ebp
        pop esi
        pop ebp
        mov eax, 1
        pop ebx
        add esp, 0x10
        ret
    L7ae1:
        mov ecx, dword ptr [esi]
        call CPed::GetState
        cmp al, 0x37
        je L7b1d
        mov ecx, dword ptr [esi]
        call CPed::GetState
        cmp al, 0x36
        je L7b1d
        mov ecx, dword ptr [g_pNetGame]
        cmp dword ptr [ecx + 0x3cd], 5
        jne L7b1d
        cmp dword ptr [esi + 0xf4], ebp
        jne L7b1d
        cmp dword ptr [esi + 0x12c], ebp
        jne L7b1d
        mov ecx, esi
        call CLocalPlayer::ProcessClassSelection
    L7b1d:
        pop esi
        pop ebp
        mov eax, 1
        pop ebx
        add esp, 0x10
        ret
    }
    // clang-format on
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        if (m_state.active && m_state.ped)
        {
            g_deviceSpawnScreen->SetText(0);
            if ((!m_state.wasted && m_state.ped->GetState() == 54) || m_state.ped->IsDead())
            {
                DWORD classSelection = m_state.wantsAnotherClass;
                if (m_state.spectating && !classSelection)
                    Spawn();
                else if (classSelection)
                {
                    m_state.active = 0;
                    m_state.hasSpawnInfo = 0;
                }
                m_state.spectating = 0;
                m_state.spectateType = 0;
                m_state.spectateId = 0xffffffff;
                m_state.spectateProcessed = 0;
                if (m_state.ped->DoesDancing())
                    m_state.ped->StopDancing();
                if (m_state.ped->UsingCellphone())
                    m_state.ped->EnableCellphone(FALSE);
                if (m_state.ped->DoesUrinating())
                    m_state.ped->StopUrinating();
                if (m_state.ped->GetStuff())
                    m_state.ped->DropStuff();
                m_state.ped->SetDrunkLevel(0);
                m_state.ped->SetControllable(TRUE);
                if (m_state.rcMode)
                {
                    m_state.rcMode = 0;
                    m_state.ped->Add();
                }
                if (m_state.ped->IsInVehicle() && !m_state.ped->IsPassenger())
                {
                    SendIncarData();
                    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
                    m_state.lastVehicle = vehicles->Find(m_state.ped->GetVehicle());
                }
                m_state.ped->CallBackend730AndVehicle490();
                WastedNotification();
                m_state.active = 0;
                m_state.wasted = 1;
                g_pGame->EnableZoneDisplaying(0);
                { (void)(TRUE); goto c_end; }
            }
            WORD leftRight, upDown;
            WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
            DrawCameraTargetLabels();
            if (m_state.ped->DoesDancing())
            {
                g_pGame->EnableHUD(FALSE);
                m_state.ped->ProcessDancing();
                if (*(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e))
                    m_state.ped->StopDancing();
            }
            if (m_state.ped->HasDanceState())
                m_state.ped->ProcessDancePoseWeapon();
            if (m_state.ped->HasDanceStyle())
                m_state.ped->ProcessSecondaryPoseWeapon();
            if (m_state.ped->DoesHandsUp() && *(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e))
                m_state.ped->SetControllable(TRUE);
            if ((m_state.ped->DoesUrinating() && *(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e)) || (m_state.ped->DoesUrinating() && m_state.ped->IsInVehicle()))
                m_state.ped->StopUrinating();
            if (m_state.ped->GetStuff())
            {
                if (!*(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e) && !m_state.ped->IsInVehicle())
                    m_state.ped->ApplyStuff();
                else
                    m_state.ped->DropStuff();
            }
            m_state.ped->ProcessDrunk();
            if (m_state.ped->IsInVehicle() && m_state.ped->DoesDancing())
                m_state.ped->StopDancing();
            m_state.ped->ResetLocalControlWord();
            DWORD animation = m_state.ped->GetPackedAnimation();
            if (!animation)
            {
                if (m_state.animation && m_state.animationSent)
                    m_state.animation = 0;
            }
            else
            {
                m_state.animation = animation;
                m_state.animationSent = 0;
            }
            DWORD now = GetTickCount();
            if (g_localTrainCameraTick != 0xffffffff && now - g_localTrainCameraTick > 5000 && !m_state.ped->IsInVehicle())
            {
                g_pGame->m_pCamera->Restore();
                g_localTrainCameraTick = 0xffffffff;
            }
            if ((int)now >= *(int*)&m_state.zoneDisplayTick)
                g_pGame->EnableZoneDisplaying(((CNetGame*)g_pNetGame)->settings->zoneNames);
            g_pGame->ProcessCheckpoints();
            if (now - m_state.lastStatsSendTick > 1000)
            {
                SendStats();
                m_state.lastStatsSendTick = now;
            }
            UpdateWeapons();
            BYTE interior = g_pGame->GetCurrentInterior();
            if (interior != m_state.interior)
                SendInteriorChange(interior);
            UpdateCameraTarget();
            if (m_state.spectating)
            {
                ProcessSpectating();
                m_state.passengerDriveby = 0;
            }
            else if (m_state.ped->GetState() == 50 && !m_state.ped->IsPassenger())
            {
                m_state.ped->RemoveWeaponWhenEnteringVehicle();
                ProcessHead();
                ProcessVehicleWorldBoundaries();
                if (now - m_state.lastAimSendTick > 1000)
                {
                    m_state.lastAimSendTick = now;
                    SendAimData();
                }
                CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
                if (vehicles)
                    m_state.currentVehicle = vehicles->Find(m_state.ped->GetVehicle());
                WORD id = m_state.currentVehicle;
                CVehicle* vehicle = vehicles->Get(id);
                ProcessVehicleDamage(id);
                if (vehicle && !m_state.rcMode && vehicle->IsRC())
                {
                    m_state.ped->Remove();
                    m_state.rcMode = 1;
                }
                if (m_state.rcMode)
                {
                    if (!vehicle)
                    {
                        m_state.ped->SetHealth(0.0f);
                        m_state.ped->Kill();
                    }
                    if (m_state.rcMode && vehicle && vehicle->GetHealth() == 0.0f)
                    {
                        m_state.ped->SetHealth(0.0f);
                        m_state.ped->Kill();
                    }
                }
                DWORD rate = GetInCarSendRate();
                if (now - m_state.lastSendTick > rate)
                {
                    m_state.lastSendTick = GetTickCount();
                    SendIncarData();
                }
                m_state.passengerDriveby = 0;
            }
            else if (m_state.ped->GetState() == 1 || m_state.ped->GetState() == 12)
            {
                ProcessSurfing();
                ProcessHead();
                if (m_state.rcMode)
                {
                    m_state.rcMode = 0;
                    m_state.ped->Add();
                }
                ProcessPassengerEntry();
                ProcessWorldBoundaries();
                if (m_state.currentVehicle != 0xffff)
                {
                    m_state.lastVehicle = m_state.currentVehicle;
                    m_state.currentVehicle = 0xffff;
                }
                if (NeedsToSendOnfootData(keys, upDown, leftRight) || now - m_state.lastSendTick > GetOnFootSendRate())
                {
                    m_state.lastSendTick = GetTickCount();
                    SendOnfootData();
                }
                bool send;
                if (!(keys & 0x84))
                    send = now - m_state.lastAimSendTick > 1000;
                else if (g_netStatsShotCompMode == 2)
                    send = now - m_state.lastAimSendTick > g_localAimSendRate;
                else
                    send = now - m_state.lastAimSendTick > 100;
                if (send)
                {
                    m_state.lastAimSendTick = now;
                    SendAimData();
                }
                m_state.passengerDriveby = 0;
            }
            else if (m_state.ped->GetState() == 50 && m_state.ped->IsPassenger())
            {
                ProcessHead();
                if (m_state.rcMode)
                {
                    m_state.rcMode = 0;
                    m_state.ped->Add();
                }
                BYTE* pad = (BYTE*)KeyStuff::GetInternalKeys();
                m_state.ped->GetCurrentWeapon();
                if (!m_state.passengerDriveby)
                {
                    if (*(WORD*)(pad + 0x24) && m_state.ped->EnablePassengerDrivebyMode())
                        m_state.passengerDriveby = 1;
                }
                else if (m_state.ped->GetCurrentWeapon() == 0 || !m_state.ped->CurrentWeaponHasAmmo())
                {
                    if (m_state.passengerDriveby)
                    {
                        m_state.ped->StopTaskType1022();
                        m_state.passengerDriveby = 0;
                    }
                }
                DWORD rate = GetInCarSendRate();
                if (now - m_state.lastSendTick > rate)
                {
                    m_state.lastSendTick = GetTickCount();
                    SendPassengerData();
                }
            }
        }
        if (!m_state.active && m_state.ped && (int)m_state.ped->GetDrunkLevel() > 0)
        {
            m_state.ped->SetDrunkLevel(0);
            m_state.ped->ProcessDrunk();
        }
        if (m_state.spectating && !m_state.active)
        {
            if (m_state.rawFlag30a == 1)
            {
                m_state.rawFlag30a = 0;
                if (g_renderSecondDialog)
                    g_renderSecondDialog->SetVisible(false);
                g_pGame->SetCursorMode(0, FALSE);
            }
            ProcessSpectating();
            { (void)(TRUE); goto c_end; }
        }
        if (!m_state.wantsAnotherClass && GetAsyncKeyState(VK_F4) != 0)
        {
            m_state.wantsAnotherClass = 1;
#if defined(MATCHING)
            g_pChat->AddInfoMessage("Returning to class selection after next death");
#else
            g_pChat->AddInfoMessage(g_localClassSelectionMessage);
#endif
        }
        if (m_state.wasted && m_state.ped->GetState() != 55 && m_state.ped->GetState() != 54)
        {
            if (m_state.ped->HasAccessory())
                m_state.ped->DeleteAllAccessories();
            if (m_state.ped->HasDanceState())
                m_state.ped->SetDancePoseState(0);
            if (m_state.spawnPermission && !m_state.wantsAnotherClass && ((CNetGame*)g_pNetGame)->GetState() == CNetGame::StateConnected)
            {
                if (m_state.ped->GetHealth() > 0.0f)
                    Spawn();
                { (void)(TRUE); goto c_end; }
            }
            m_state.wasted = 0;
            PrepareForClassSelection();
            m_state.wantsAnotherClass = 0;
            { (void)(TRUE); goto c_end; }
        }
        if (m_state.ped->GetState() != 55 && m_state.ped->GetState() != 54 && ((CNetGame*)g_pNetGame)->GetState() == CNetGame::StateConnected && !m_state.active && !m_state.spectating)
            ProcessClassSelection();
        { (void)(TRUE); goto c_end; }
    c_end:;
    }
}
#else
// 0x000072d0
BOOL CLocalPlayer::Process()
{
    if (m_state.active && m_state.ped)
    {
        g_deviceSpawnScreen->SetText(0);
        if ((!m_state.wasted && m_state.ped->GetState() == 54) || m_state.ped->IsDead())
        {
            DWORD classSelection = m_state.wantsAnotherClass;
            if (m_state.spectating && !classSelection)
                Spawn();
            else if (classSelection)
            {
                m_state.active = 0;
                m_state.hasSpawnInfo = 0;
            }
            m_state.spectating = 0;
            m_state.spectateType = 0;
            m_state.spectateId = 0xffffffff;
            m_state.spectateProcessed = 0;
            if (m_state.ped->DoesDancing())
                m_state.ped->StopDancing();
            if (m_state.ped->UsingCellphone())
                m_state.ped->EnableCellphone(FALSE);
            if (m_state.ped->DoesUrinating())
                m_state.ped->StopUrinating();
            if (m_state.ped->GetStuff())
                m_state.ped->DropStuff();
            m_state.ped->SetDrunkLevel(0);
            m_state.ped->SetControllable(TRUE);
            if (m_state.rcMode)
            {
                m_state.rcMode = 0;
                m_state.ped->Add();
            }
            if (m_state.ped->IsInVehicle() && !m_state.ped->IsPassenger())
            {
                SendIncarData();
                CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
                m_state.lastVehicle = vehicles->Find(m_state.ped->GetVehicle());
            }
            m_state.ped->CallBackend730AndVehicle490();
            WastedNotification();
            m_state.active = 0;
            m_state.wasted = 1;
            g_pGame->EnableZoneDisplaying(0);
            return TRUE;
        }
        WORD leftRight, upDown;
        WORD keys = m_state.ped->GetKeys(&leftRight, &upDown);
        DrawCameraTargetLabels();
        if (m_state.ped->DoesDancing())
        {
            g_pGame->EnableHUD(FALSE);
            m_state.ped->ProcessDancing();
            if (*(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e))
                m_state.ped->StopDancing();
        }
        if (m_state.ped->HasDanceState())
            m_state.ped->ProcessDancePoseWeapon();
        if (m_state.ped->HasDanceStyle())
            m_state.ped->ProcessSecondaryPoseWeapon();
        if (m_state.ped->DoesHandsUp() && *(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e))
            m_state.ped->SetControllable(TRUE);
        if ((m_state.ped->DoesUrinating() && *(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e)) || (m_state.ped->DoesUrinating() && m_state.ped->IsInVehicle()))
            m_state.ped->StopUrinating();
        if (m_state.ped->GetStuff())
        {
            if (!*(WORD*)((BYTE*)KeyStuff::GetInternalKeys() + 0x1e) && !m_state.ped->IsInVehicle())
                m_state.ped->ApplyStuff();
            else
                m_state.ped->DropStuff();
        }
        m_state.ped->ProcessDrunk();
        if (m_state.ped->IsInVehicle() && m_state.ped->DoesDancing())
            m_state.ped->StopDancing();
        m_state.ped->ResetLocalControlWord();
        DWORD animation = m_state.ped->GetPackedAnimation();
        if (!animation)
        {
            if (m_state.animation && m_state.animationSent)
                m_state.animation = 0;
        }
        else
        {
            m_state.animation = animation;
            m_state.animationSent = 0;
        }
        DWORD now = GetTickCount();
        if (g_localTrainCameraTick != 0xffffffff && now - g_localTrainCameraTick > 5000 && !m_state.ped->IsInVehicle())
        {
            g_pGame->m_pCamera->Restore();
            g_localTrainCameraTick = 0xffffffff;
        }
        if ((int)now >= *(int*)&m_state.zoneDisplayTick)
            g_pGame->EnableZoneDisplaying(((CNetGame*)g_pNetGame)->settings->zoneNames);
        g_pGame->ProcessCheckpoints();
        if (now - m_state.lastStatsSendTick > 1000)
        {
            SendStats();
            m_state.lastStatsSendTick = now;
        }
        UpdateWeapons();
        BYTE interior = g_pGame->GetCurrentInterior();
        if (interior != m_state.interior)
            SendInteriorChange(interior);
        UpdateCameraTarget();
        if (m_state.spectating)
        {
            ProcessSpectating();
            m_state.passengerDriveby = 0;
        }
        else if (m_state.ped->GetState() == 50 && !m_state.ped->IsPassenger())
        {
            m_state.ped->RemoveWeaponWhenEnteringVehicle();
            ProcessHead();
            ProcessVehicleWorldBoundaries();
            if (now - m_state.lastAimSendTick > 1000)
            {
                m_state.lastAimSendTick = now;
                SendAimData();
            }
            CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
            if (vehicles)
                m_state.currentVehicle = vehicles->Find(m_state.ped->GetVehicle());
            WORD id = m_state.currentVehicle;
            CVehicle* vehicle = vehicles->Get(id);
            ProcessVehicleDamage(id);
            if (vehicle && !m_state.rcMode && vehicle->IsRC())
            {
                m_state.ped->Remove();
                m_state.rcMode = 1;
            }
            if (m_state.rcMode)
            {
                if (!vehicle)
                {
                    m_state.ped->SetHealth(0.0f);
                    m_state.ped->Kill();
                }
                if (m_state.rcMode && vehicle && vehicle->GetHealth() == 0.0f)
                {
                    m_state.ped->SetHealth(0.0f);
                    m_state.ped->Kill();
                }
            }
            DWORD rate = GetInCarSendRate();
            if (now - m_state.lastSendTick > rate)
            {
                m_state.lastSendTick = GetTickCount();
                SendIncarData();
            }
            m_state.passengerDriveby = 0;
        }
        else if (m_state.ped->GetState() == 1 || m_state.ped->GetState() == 12)
        {
            ProcessSurfing();
            ProcessHead();
            if (m_state.rcMode)
            {
                m_state.rcMode = 0;
                m_state.ped->Add();
            }
            ProcessPassengerEntry();
            ProcessWorldBoundaries();
            if (m_state.currentVehicle != 0xffff)
            {
                m_state.lastVehicle = m_state.currentVehicle;
                m_state.currentVehicle = 0xffff;
            }
            if (NeedsToSendOnfootData(keys, upDown, leftRight) || now - m_state.lastSendTick > GetOnFootSendRate())
            {
                m_state.lastSendTick = GetTickCount();
                SendOnfootData();
            }
            bool send;
            if (!(keys & 0x84))
                send = now - m_state.lastAimSendTick > 1000;
            else if (g_netStatsShotCompMode == 2)
                send = now - m_state.lastAimSendTick > g_localAimSendRate;
            else
                send = now - m_state.lastAimSendTick > 100;
            if (send)
            {
                m_state.lastAimSendTick = now;
                SendAimData();
            }
            m_state.passengerDriveby = 0;
        }
        else if (m_state.ped->GetState() == 50 && m_state.ped->IsPassenger())
        {
            ProcessHead();
            if (m_state.rcMode)
            {
                m_state.rcMode = 0;
                m_state.ped->Add();
            }
            BYTE* pad = (BYTE*)KeyStuff::GetInternalKeys();
            m_state.ped->GetCurrentWeapon();
            if (!m_state.passengerDriveby)
            {
                if (*(WORD*)(pad + 0x24) && m_state.ped->EnablePassengerDrivebyMode())
                    m_state.passengerDriveby = 1;
            }
            else if (m_state.ped->GetCurrentWeapon() == 0 || !m_state.ped->CurrentWeaponHasAmmo())
            {
                if (m_state.passengerDriveby)
                {
                    m_state.ped->StopTaskType1022();
                    m_state.passengerDriveby = 0;
                }
            }
            DWORD rate = GetInCarSendRate();
            if (now - m_state.lastSendTick > rate)
            {
                m_state.lastSendTick = GetTickCount();
                SendPassengerData();
            }
        }
    }
    if (!m_state.active && m_state.ped && (int)m_state.ped->GetDrunkLevel() > 0)
    {
        m_state.ped->SetDrunkLevel(0);
        m_state.ped->ProcessDrunk();
    }
    if (m_state.spectating && !m_state.active)
    {
        if (m_state.rawFlag30a == 1)
        {
            m_state.rawFlag30a = 0;
            if (g_renderSecondDialog)
                g_renderSecondDialog->SetVisible(false);
            g_pGame->SetCursorMode(0, FALSE);
        }
        ProcessSpectating();
        return TRUE;
    }
    if (!m_state.wantsAnotherClass && GetAsyncKeyState(VK_F4) != 0)
    {
        m_state.wantsAnotherClass = 1;
#if defined(MATCHING)
        g_pChat->AddInfoMessage("Returning to class selection after next death");
#else
        g_pChat->AddInfoMessage(g_localClassSelectionMessage);
#endif
    }
    if (m_state.wasted && m_state.ped->GetState() != 55 && m_state.ped->GetState() != 54)
    {
        if (m_state.ped->HasAccessory())
            m_state.ped->DeleteAllAccessories();
        if (m_state.ped->HasDanceState())
            m_state.ped->SetDancePoseState(0);
        if (m_state.spawnPermission && !m_state.wantsAnotherClass && ((CNetGame*)g_pNetGame)->GetState() == CNetGame::StateConnected)
        {
            if (m_state.ped->GetHealth() > 0.0f)
                Spawn();
            return TRUE;
        }
        m_state.wasted = 0;
        PrepareForClassSelection();
        m_state.wantsAnotherClass = 0;
        return TRUE;
    }
    if (m_state.ped->GetState() != 55 && m_state.ped->GetState() != 54 && ((CNetGame*)g_pNetGame)->GetState() == CNetGame::StateConnected && !m_state.active && !m_state.spectating)
        ProcessClassSelection();
    return TRUE;
}
#endif

#if defined(MATCHING)
extern "C" void g_SpectatingEh1f390Asm();
#pragma comment(linker, "/alternatename:_g_SpectatingEh1f390Asm=??1BitStream@RakNet@@QAE@XZ")
extern "C" const DWORD g_SpectatingEhInfo[9];
#pragma code_seg(".text$x")
// 0x00112880
extern "C" __declspec(naked) void SpectatingEhHandlers()
{
    __asm
    {
        _emit 0x8d
        _emit 0x8d
        _emit 0xe0
        _emit 0xfe
        _emit 0xff
        _emit 0xff // lea ecx, [ebp - 0x120]
        jmp g_SpectatingEh1f390Asm
        mov eax, offset g_SpectatingEhInfo + 8
        jmp __CxxFrameHandler
    }
}
#pragma code_seg()
#pragma const_seg(".xdata$x")
// 0x00134814
extern "C" const DWORD g_SpectatingEhInfo[9] = { 0xffffffff, (DWORD)SpectatingEhHandlers, 0x19930520, 1, (DWORD)g_SpectatingEhInfo, 0, 0, 0, 0 };
#pragma const_seg()
#endif
