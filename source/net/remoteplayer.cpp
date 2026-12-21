#include "main.h"
#include "net/remoteplayer.h"

#include "game/aimstuff.h"
#include "game/custommodels.h"
#include "game/game.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/objectpool.h"
#include "net/playerpool.h"
#include "net/vehiclepool.h"

#include <string.h>
#if defined(MATCHING)
// asm takes these by address
#pragma comment(linker, "/alternatename:?g_frameScaleMultiplierAsm@@3MB=__real@40400000")
extern const float g_frameScaleMultiplierAsm;
#define g_frameScaleMultiplier (3.0f)
#pragma comment(linker, "/alternatename:?g_remoteVehicleAxisTeleportDistanceAsm@@3MB=__real@40c00000")
extern const float g_remoteVehicleAxisTeleportDistanceAsm;
#undef g_textDrawHalf
extern const float g_textDrawHalf;
#endif
#if !defined(MATCHING)
// 0x00117874
extern const float g_playerTagOuterLeft = 20.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_playerTagOuterLeft@@3MB=__real@41a00000")
#define g_playerTagOuterLeft (20.0f)
#endif
#if !defined(MATCHING)
// 0x0011797c
const float g_remoteIncarTeleportDistance = 8.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_remoteIncarTeleportDistance@@3MB=__real@41000000")
#define g_remoteIncarTeleportDistance (8.0f)
#endif
#if !defined(MATCHING)
// 0x001181dc
const float g_remoteVehicleAxisTeleportDistance = 6.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_remoteVehicleAxisTeleportDistance@@3MB=__real@40c00000")
#define g_remoteVehicleAxisTeleportDistance (6.0f)
#endif
#if !defined(MATCHING)
// 0x001181e0
const float g_remoteTrailerCorrection = 0.025f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_remoteTrailerCorrection@@3MB=__real@3ccccccd")
#define g_remoteTrailerCorrection (0.025f)
#endif
#if !defined(MATCHING)
// 0x001181e4
const float g_remoteAbsentDistance = 10000.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_remoteAbsentDistance@@3MB=__real@461c4000")
#define g_remoteAbsentDistance (10000.0f)
#endif
#if !defined(MATCHING)
// 0x001181fc
const float g_remoteBulletOffsetMinimum = -300.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_remoteBulletOffsetMinimum@@3MB=__real@c3960000")
#define g_remoteBulletOffsetMinimum (-300.0f)
#endif
#if !defined(MATCHING)
// 0x00118200
extern const float g_objectStreamingNearDistance = 300.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectStreamingNearDistance@@3MB=__real@43960000")
#define g_objectStreamingNearDistance (300.0f)
#endif
#if !defined(MATCHING)
// 0x00118200
const float g_remoteBulletOffsetMaximum = 300.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_remoteBulletOffsetMaximum@@3MB=__real@43960000")
#define g_remoteBulletOffsetMaximum (300.0f)
#endif
#if !defined(MATCHING)
// 0x00118204
const char g_remoteCarryAnimation[] = "crry_prtial";
// 0x00118210
const char g_remoteCarryLibrary[] = "CARRY";
// 0x00118218
const char g_remoteVendingAnimation[] = "VEND_EAT_P";
#endif
#if !defined(MATCHING)
// 0x00118224
extern const char g_gameVendingLibrary[8] = {0x56, 0x45, 0x4e, 0x44, 0x49, 0x4e, 0x47, 0x0};
#endif
// 0x00118224
#if !defined(MATCHING)
const char g_remoteVendingLibrary[] = "VENDING";
#else
// one string with the game copy
#endif

#if defined(MATCHING)
// asm takes these by address
#else
#define g_remoteVehicleAxisTeleportDistanceAsm g_remoteVehicleAxisTeleportDistance
#define g_remoteTrailerCorrectionAsm g_remoteTrailerCorrection
#define g_remoteAbsentDistanceAsm g_remoteAbsentDistance
#endif

// 0x0013c498
float g_remoteOnfootCorrection = 0.1f;
// 0x0013c49c
float g_remoteIncarCorrection = 0.06f;
// 0x0013c4a0
DWORD g_remoteClampTurnSpeed = 1;

// 0x00014220
BYTE CRemotePlayer::GetSpecialAction()
{
    return m_state.specialAction;
}

// 0x00014230
DWORD CRemotePlayer::GetRawFlag1C()
{
    return m_state.rawFlag1c;
}

// 0x00014240
void CRemotePlayer::ProcessHead()
{
    CPed* ped = m_state.ped;
    if (!ped || !ped->DoesExist() || m_state.rawFlag1c)
        return;
    if (g_pGame && !*(DWORD*)((BYTE*)g_pGame + 0x59))
        return;
    if (m_state.ped->GetStuff())
        return;
    CMatrix matrix;
    m_state.ped->GetMatrix(&matrix);
    DWORD now = GetTickCount();
    if (now - m_state.lastHeadUpdateTick > 1000)
    {
        CameraAim* aim = AimStuff::GetPlayerAim(*((BYTE*)m_state.ped + 0x2b0));
        CVector look;
        look.x = aim->front.x * 20.0f + matrix.position.x;
        look.y = aim->front.y * 20.0f + matrix.position.y;
        look.z = aim->front.z * 20.0f + matrix.position.z;
        m_state.lastHeadUpdateTick = now;
        m_state.headDirection.x = look.x - matrix.position.x;
        m_state.headDirection.y = look.y - matrix.position.y;
        m_state.headDirection.z = look.z - matrix.position.z;
    }
    if (now - m_state.lastHeadTaskTick > 200)
    {
        CVector target;
        target.x = matrix.position.x + m_state.headDirection.x;
        target.y = matrix.position.y + m_state.headDirection.y;
        target.z = matrix.position.z + m_state.headDirection.z;
        m_state.ped->ApplyCommandTask(g_remoteHeadTask, 0, 1000, -1, &target, 0, 0.1f, 500, 3, 0);
        m_state.lastHeadTaskTick = now;
    }
}

// 0x00014390
void CRemotePlayer::SetMarkerState(BOOL enabled)
{
    if (!enabled)
    {
        DWORD marker = m_state.marker;
        if (marker)
        {
            g_pGame->DeleteMarker(marker);
            m_state.marker = 0;
        }
    }
    m_state.markerEnabled = enabled;
}

// 0x000143d0
void CRemotePlayer::SetMarkerPosition(short x, short y, short z)
{
    m_state.markerEnabled = 1;
    DWORD marker = m_state.marker;
    if (marker)
    {
        g_pGame->DeleteMarker(marker);
        m_state.marker = 0;
    }
    if (m_state.ped)
        return;
    marker = g_pGame->CreateMarker(0, (float)x, (float)y, (float)z, m_state.id, 0);
    m_state.markerZ = z;
    m_state.markerX = x;
    m_state.markerY = y;
    m_state.marker = marker;
}

// 0x00014470
BOOL CRemotePlayer::HasSurfingTarget()
{
    if (m_state.playerState != 17)
        return FALSE;
    WORD id = m_state.onfoot.surfingVehicle;
    return id && id != 0xffff && id < 4100 ? TRUE : FALSE;
}

// 0x000144a0
BOOL CRemotePlayer::SurfingOnObject()
{
    if (m_state.playerState != 17)
        return FALSE;
    WORD id = m_state.onfoot.surfingVehicle;
    return id && id != 0xffff && id >= 2000 && id < 4100 ? TRUE : FALSE;
}

// 0x000144d0
void CRemotePlayer::ApplySurfingMatrix()
{
    if (m_state.playerState != 17)
        return;
    WORD id = m_state.onfoot.surfingVehicle;
    if (!id || id == 0xffff || id >= 4100)
        return;
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CVehiclePool* vehicles = *(CVehiclePool**)(pools + 0xc);
    CObjectPool* objects = *(CObjectPool**)(pools + 0x14);
    CEntity* entity = 0;
    if (id < 2000)
    {
        if (vehicles->m_bNotEmpty[id])
            entity = vehicles->m_pObjects[id];
    }
    else
    {
        WORD object = id - 2000;
        if (object <= 2100 && objects->active[object])
            entity = (CEntity*)objects->objects[object];
    }
    if (!entity)
        return;
    if (m_state.onfoot.surfingOffset.x > g_vehicleTrainSpeedMaximum || m_state.onfoot.surfingOffset.x < g_vehicleTrainSpeedMinimum ||
        m_state.onfoot.surfingOffset.y > g_vehicleTrainSpeedMaximum || m_state.onfoot.surfingOffset.y < g_vehicleTrainSpeedMinimum ||
        m_state.onfoot.surfingOffset.z > g_vehicleTrainSpeedMaximum || m_state.onfoot.surfingOffset.z < g_vehicleTrainSpeedMinimum)
        return;
    CMatrix entityMatrix, pedMatrix;
    CVector speed, turnSpeed, position;
    entity->GetMatrix(&entityMatrix);
    entity->GetSpeed(&speed);
    entity->GetTurnSpeed(&turnSpeed);
    m_state.ped->GetMatrix(&pedMatrix);
    GameTransformPoint(&position, &entityMatrix, &m_state.onfoot.surfingOffset);
    memcpy(&pedMatrix.position, &position, 12);
    m_state.ped->ApplyMatrix(pedMatrix);
}

// 0x00014660
void CRemotePlayer::OnEnterVehicle()
{
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    CPed* ped = m_state.ped;
    if (!ped || ped->IsInVehicle())
        return;
    CVehicle* vehicle = vehicles->Get(m_state.vehicleId);
    if (!vehicle)
        return;
    BYTE weapon = m_state.seat ? m_state.passenger.weapon : m_state.incar.weapon;
    if (m_state.ped->GetCurrentWeapon() != weapon)
    {
        m_state.ped->SetArmedWeapon(weapon, 0);
        if (m_state.ped->GetCurrentWeapon() != weapon)
        {
            m_state.ped->GiveWeapon(weapon, 9999);
            m_state.ped->SetArmedWeapon(weapon, 0);
        }
    }
    DWORD ref = vehicles->GetRef((int)m_state.vehicleId);
    BYTE seat = m_state.seat;
    m_state.ped->PutIntoVehicle(ref, seat);
}

// 0x00014730
void CRemotePlayer::OnExitVehicle()
{
    CPed* ped = m_state.ped;
    if (ped && ped->IsInVehicle())
    {
        CMatrix matrix;
        m_state.ped->GetMatrix(&matrix);
        m_state.ped->WarpFromVehicle(matrix.position.x, matrix.position.y, matrix.position.z);
        m_state.vehicle = 0;
    }
}

// 0x00014780
void CRemotePlayer::ProcessSpecialAction()
{
    CPed* ped = m_state.ped;
    if (!ped || !ped->DoesExist())
        return;
    if (m_state.specialAction == 1 && !m_state.ped->IsDucking())
    {
        m_state.ped->ClearTasksIfOnFoot();
        return;
    }
    if (m_state.specialAction != 1 && m_state.ped->IsDucking())
        m_state.ped->ClearDuckingFlag();
    if (m_state.specialAction == 11 && !m_state.ped->UsingCellphone())
    {
        m_state.ped->EnableCellphone(TRUE);
        return;
    }
    if (m_state.specialAction != 11 && m_state.ped->UsingCellphone())
    {
        m_state.ped->EnableCellphone(FALSE);
        return;
    }
    if (m_state.specialAction == 2 && !m_state.ped->HasJetpack())
    {
        m_state.jetpackState = 1;
        m_state.ped->EnableJetpack();
        return;
    }
    if (m_state.specialAction != 2 && m_state.ped->HasJetpack())
    {
        m_state.jetpackState = 0;
        m_state.ped->DisableJetpack();
        return;
    }
    if (m_state.specialAction == 10 && !m_state.ped->DoesHandsUp())
        m_state.ped->HandsUp();
    if (m_state.specialAction != 10 && m_state.ped->DoesHandsUp())
        m_state.ped->StopDancing();
    if (!m_state.ped->DoesUrinating() && m_state.specialAction == 68)
        m_state.ped->StartUrinating();
    if (m_state.ped->DoesUrinating() && m_state.specialAction != 68)
        m_state.ped->StopUrinating();
    if (m_state.specialAction == 20 && m_state.ped->GetStuff() != 1)
        m_state.ped->GiveStuff(1);
    if (m_state.specialAction == 22 && m_state.ped->GetStuff() != 2)
        m_state.ped->GiveStuff(2);
    if (m_state.specialAction == 23 && m_state.ped->GetStuff() != 3)
        m_state.ped->GiveStuff(3);
    if (m_state.specialAction == 21 && m_state.ped->GetStuff() != 4)
        m_state.ped->GiveStuff(4);
    if (m_state.ped->GetStuff())
    {
        BYTE action = m_state.specialAction;
        if (action == 20 || action == 22 || action == 23 || action == 21)
            m_state.ped->ApplyStuff();
        else
            m_state.ped->DropStuff();
    }
    if (!m_state.ped->HasDanceState() && m_state.specialAction == 24)
        m_state.ped->SetDancePoseState(1);
    if (m_state.ped->HasDanceState() && m_state.specialAction != 24 && m_state.specialAction != 3 && m_state.specialAction != 4)
        m_state.ped->SetDancePoseState(0);
    if (!m_state.ped->HasDanceStyle() && m_state.specialAction == 25)
        m_state.ped->SetSecondaryPoseState(1);
    if (m_state.ped->HasDanceStyle() && m_state.specialAction != 25 && m_state.specialAction != 3 && m_state.specialAction != 4)
        m_state.ped->SetSecondaryPoseState(0);
    m_state.ped->CheckParachuteWeapon();
}

// 0x000149f0
void CRemotePlayer::UpdateOnfootSpeedAndPosition()
{
    CMatrix matrix;
    if (!m_state.ped)
        return;
    m_state.ped->GetMatrix(&matrix);
    if (!m_state.ped->DoesExist())
    {
        matrix.position.x = m_state.onfootTargetPosition.x;
        matrix.position.y = m_state.onfootTargetPosition.y;
        matrix.position.z = m_state.onfootTargetPosition.z;
        m_state.ped->SetMatrix(matrix);
        return;
    }
    m_state.positionInaccuracy.x = FloatOffset(m_state.onfootTargetPosition.x, matrix.position.x);
    m_state.positionInaccuracy.y = FloatOffset(m_state.onfootTargetPosition.y, matrix.position.y);
    m_state.positionInaccuracy.z = FloatOffset(m_state.onfootTargetPosition.z, matrix.position.z);
    if (m_state.positionInaccuracy.x <= 0.00001f &&
        m_state.positionInaccuracy.y <= 0.00001f &&
        m_state.positionInaccuracy.z <= 0.00001f)
        return;
    if (m_state.positionInaccuracy.x > 2.0f ||
        m_state.positionInaccuracy.y > 2.0f ||
        m_state.positionInaccuracy.z > 1.0f)
    {
        matrix.position.x = m_state.onfootTargetPosition.x;
        matrix.position.y = m_state.onfootTargetPosition.y;
        matrix.position.z = m_state.onfootTargetPosition.z;
        m_state.ped->SetMatrix(matrix);
        return;
    }
    CVector speed;
    m_state.ped->GetSpeed(&speed);
    float multiply = g_remoteOnfootCorrection;
    if (m_state.positionInaccuracy.x > 0.00001f)
        speed.x += (m_state.onfootTargetPosition.x - matrix.position.x) * multiply;
    if (m_state.positionInaccuracy.y > 0.00001f)
        speed.y += (m_state.onfootTargetPosition.y - matrix.position.y) * multiply;
    if (m_state.positionInaccuracy.z > 0.00001f)
        speed.z += (m_state.onfootTargetPosition.z - matrix.position.z) * multiply;
    m_state.ped->SetSpeed(speed);
}

// 0x00014c00
void CRemotePlayer::UpdateOnfootXYSpeedAndPosition()
{
    CMatrix matrix;
    if (!m_state.ped)
        return;
    m_state.ped->GetMatrix(&matrix);
    if (!m_state.ped->DoesExist())
    {
        matrix.position.x = m_state.onfootTargetPosition.x;
        matrix.position.y = m_state.onfootTargetPosition.y;
        m_state.ped->SetMatrix(matrix);
        return;
    }
    m_state.positionInaccuracy.x = FloatOffset(m_state.onfootTargetPosition.x, matrix.position.x);
    m_state.positionInaccuracy.y = FloatOffset(m_state.onfootTargetPosition.y, matrix.position.y);
    if (m_state.positionInaccuracy.x <= 0.01f && m_state.positionInaccuracy.y <= 0.01f)
        return;
    if (m_state.positionInaccuracy.x > 2.0f || m_state.positionInaccuracy.y > 2.0f)
    {
        matrix.position.x = m_state.onfootTargetPosition.x;
        matrix.position.y = m_state.onfootTargetPosition.y;
        m_state.ped->SetMatrix(matrix);
        return;
    }
    CVector speed;
    m_state.ped->GetSpeed(&speed);
    if (m_state.positionInaccuracy.x > 0.001f)
        speed.x += (m_state.onfootTargetPosition.x - matrix.position.x) * 0.1f;
    if (m_state.positionInaccuracy.y > 0.001f)
        speed.y += (m_state.onfootTargetPosition.y - matrix.position.y) * 0.1f;
    m_state.ped->SetSpeed(speed);
}

// 0x00014d80
void CRemotePlayer::UpdateOnfootRotation()
{
    CPed* ped = m_state.ped;
    if (!ped)
        return;
    CMatrix matrix;
    GameQuaternion current, result;
    ped->GetMatrix(&matrix);
    GameQuaternionFromMatrixComponents(&matrix, &current);
    GameQuaternionSlerp(&result, &m_state.onfoot.rotation, &current, 0.75f);
    GameQuaternionToMatrixComponents(&result, &matrix);
    m_state.ped->SetMatrix(matrix);
    float angle = atan2(-matrix.up.x, matrix.up.y) * 57.295776f;
    if (angle < 0.0f)
        angle += 360.0f;
    else if (angle >= 360.0f)
        angle -= 360.0f;
    m_state.ped->ForceRotation(angle);
}

// 0x00014e50
void CRemotePlayer::SetOnfootTarget(const CVector* position, const CVector* speed)
{
    m_state.onfootTargetPosition.x = position->x;
    m_state.onfootTargetPosition.y = position->y;
    m_state.onfootTargetPosition.z = position->z;
    m_state.onfootTargetSpeed.x = speed->x;
    m_state.onfootTargetSpeed.y = speed->y;
    m_state.onfootTargetSpeed.z = speed->z;
    m_state.ped->SetSpeed(m_state.onfootTargetSpeed);
}

// 0x00014ec0
void CRemotePlayer::UpdateIncarSpeedAndPosition()
{
    CMatrix matrix;
    CVector speed = {0, 0, 0};
    if (!m_state.vehicle)
        return;
    m_state.vehicle->GetMatrix(&matrix);
    if (!m_state.vehicle->CEntity::DoesExist())
    {
        matrix.position.x = m_state.incarTargetPosition.x;
        matrix.position.y = m_state.incarTargetPosition.y;
        matrix.position.z = m_state.incarTargetPosition.z;
        m_state.vehicle->SetMatrix(matrix);
        return;
    }
    m_state.positionInaccuracy.x = FloatOffset(m_state.incarTargetPosition.x, matrix.position.x);
    m_state.positionInaccuracy.y = FloatOffset(m_state.incarTargetPosition.y, matrix.position.y);
    m_state.positionInaccuracy.z = FloatOffset(m_state.incarTargetPosition.z, matrix.position.z);
    if (m_state.positionInaccuracy.x <= g_pedDrunkSpeedThreshold &&
        m_state.positionInaccuracy.y <= g_pedDrunkSpeedThreshold &&
        m_state.positionInaccuracy.z <= g_pedDrunkSpeedThreshold)
        return;
    float zLimit = 0.5f;
    if (m_state.vehicle->GetSubtype() == 4 || m_state.vehicle->GetSubtype() == 5 || m_state.vehicle->GetSubtype() == 3)
        zLimit = 2.0f;
    if (m_state.positionInaccuracy.x > 8.0f ||
        m_state.positionInaccuracy.y > 8.0f ||
        m_state.positionInaccuracy.z > zLimit)
    {
        matrix.position.x = m_state.incarTargetPosition.x;
        matrix.position.y = m_state.incarTargetPosition.y;
        matrix.position.z = m_state.incarTargetPosition.z;
        m_state.vehicle->SetMatrix(matrix);
        m_state.vehicle->SetSpeed(m_state.incarTargetSpeed);
        return;
    }
    m_state.vehicle->GetSpeed(&speed);
    if (m_state.positionInaccuracy.x > g_pedDrunkSpeedThreshold)
        speed.x += (m_state.incarTargetPosition.x - matrix.position.x) * g_remoteIncarCorrection;
    if (m_state.positionInaccuracy.y > g_pedDrunkSpeedThreshold)
        speed.y += (m_state.incarTargetPosition.y - matrix.position.y) * g_remoteIncarCorrection;
    if (m_state.positionInaccuracy.z > g_pedDrunkSpeedThreshold)
        speed.z += (m_state.incarTargetPosition.z - matrix.position.z) * g_remoteIncarCorrection;
    if (FloatOffset(speed.x, 0) > 0.01f || FloatOffset(speed.y, 0) > 0.01f || FloatOffset(speed.z, 0) > 0.01f)
        m_state.vehicle->SetSpeed(speed);
}

// 0x000151c0
void CRemotePlayer::UpdateIncarRotation()
{
    CVector turnSpeed = {0, 0, 0};
    CVehicle* vehicle = m_state.vehicle;
    if (!vehicle)
        return;
    if (g_remoteClampTurnSpeed)
    {
        vehicle->GetTurnSpeed(&turnSpeed);
        float* values = (float*)&turnSpeed;
        for (int i = 0; i < 3; ++i)
        {
            if (values[i] > g_pedDrunkShakeScale)
                values[i] = 0.02f;
            else if (values[i] < (-0.02f))
                values[i] = (-0.02f);
        }
        m_state.vehicle->SetTurnSpeed(turnSpeed);
    }
    CMatrix matrix;
    GameQuaternion current, result;
    m_state.vehicle->GetMatrix(&matrix);
    GameQuaternionFromMatrix(&matrix, &current);
    GameQuaternionSlerp(&result, &m_state.incarTargetRotation, &current, 0.75f);
    GameQuaternionNormalize(&result);
    GameQuaternionToMatrix(&result, &matrix);
    m_state.vehicle->SetMatrix(matrix);
}

// 0x00015330
void CRemotePlayer::SetIncarTarget(const CMatrix* matrix, const CVector* position, const CVector* speed)
{
    GameQuaternionFromMatrix(matrix, &m_state.incarTargetRotation);
    memcpy(&m_state.incarTargetPosition, position, sizeof(CVector));
    memcpy(&m_state.incarTargetSpeed, speed, sizeof(CVector));
    m_state.vehicle->SetSpeed(*speed);
}

// 0x000153a0
void CRemotePlayer::UpdateTrain(const CMatrix* target, const CVector* targetSpeed, float trainSpeed)
{
    CMatrix current;
    CVector speed;
    BOOL teleport = FALSE;
    float difference;
    if (!m_state.ped || !m_state.vehicle)
        return;
    m_state.vehicle->GetMatrix(&current);
    if (target->position.x >= current.position.x)
        difference = target->position.x - current.position.x;
    else
        difference = current.position.x - target->position.x;
    if (difference > g_objectRotationFactor)
        teleport = TRUE;
    if (target->position.y >= current.position.y)
        difference = target->position.y - current.position.y;
    else
        difference = current.position.y - target->position.y;
    if (difference > g_objectRotationFactor)
        teleport = TRUE;
    if (teleport)
        m_state.vehicle->Teleport(target->position.x, target->position.y, target->position.z);
    m_state.vehicle->GetSpeed(&speed);
    speed.x = targetSpeed->x;
    speed.y = targetSpeed->y;
    speed.z = targetSpeed->z;
    m_state.vehicle->SetSpeed(speed);
    m_state.vehicle->SetTrainSpeed(trainSpeed);
}

// 0x000154a0
void CRemotePlayer::UpdateAim(const void* data)
{
    const LocalAimSyncData* sync = (const LocalAimSyncData*)data;
    CPed* ped = m_state.ped;
    if (!ped)
        return;
    m_state.ped->SetCameraMode(sync->cameraMode);
    CameraAim aim;
    CVector up = {0, 0, 0};
    aim.front.x = sync->front.x;
    aim.front.y = sync->front.y;
    aim.front.z = sync->front.z;
    CVector direction;
    direction.x = sync->front.x;
    direction.y = sync->front.y;
    direction.z = sync->front.z;
    GameBuildAimUpVector(&direction, &up);
    aim.up.x = up.x;
    aim.up.y = up.y;
    aim.up.z = up.z;
    aim.source.x = sync->position.x;
    aim.source.y = sync->position.y;
    aim.source.z = sync->position.z;
    aim.sourceBeforeLookBehind.x = sync->position.x;
    aim.sourceBeforeLookBehind.y = sync->position.y;
    aim.sourceBeforeLookBehind.z = sync->position.z;
    m_state.ped->SetAim(&aim);
    m_state.ped->SetAimZ(sync->aimZ);
    m_state.ped->SetCameraExtZoomAndAspectRatio((float)sync->zoom * 0.01587301678955555f, (float)sync->aspect * 0.003921568859368563f);
    DWORD* slot = (DWORD*)m_state.ped->GetCurrentWeaponSlot();
    if (sync->weaponState == 3)
        slot[1] = 2;
    else if (sync->weaponState != 2)
        slot[2] = sync->weaponState;
    else if (slot[2] < 2)
        slot[2] = 2;
}

// 0x00015600
void CRemotePlayer::UpdateUnoccupied(const void* data)
{
    const UnoccupiedSyncData* sync = (const UnoccupiedSyncData*)data;
    WORD id = sync->vehicle;
    if (!id || id == 0xffff)
        return;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    if (!vehicles)
        return;
    CVehicle* vehicle = vehicles->Get(id);
    // Native publishes the owner even for an invalid/nonexistent vehicle index.
    vehicles->SetUnoccupiedSyncOwner(id, m_state.id);
    if (!vehicle || vehicle->HasDriver() || vehicle->GetTractor())
        return;
    CMatrix matrix;
    vehicle->GetMatrix(&matrix);
    matrix.up.x = sync->up.x;
    matrix.up.y = sync->up.y;
    matrix.up.z = sync->up.z;
    matrix.right.x = sync->right.x;
    matrix.right.y = sync->right.y;
    matrix.right.z = sync->right.z;
    if (FloatOffset(sync->position.x, matrix.position.x) <= g_objectMutationStep &&
        FloatOffset(sync->position.y, matrix.position.y) <= g_objectMutationStep &&
        FloatOffset(sync->position.z, matrix.position.z) <= g_objectMutationStep)
        return;
    if (FloatOffset(sync->position.x, matrix.position.x) > g_remoteVehicleAxisTeleportDistance ||
        FloatOffset(sync->position.y, matrix.position.y) > g_remoteVehicleAxisTeleportDistance ||
        FloatOffset(sync->position.z, matrix.position.z) > g_frameScaleMultiplier)
    {
        matrix.position = sync->position;
        vehicle->SetMatrix(matrix);
        vehicle->SetSpeed(sync->speed);
        vehicle->SetTurnSpeed(sync->turnSpeed);
    }
    else
    {
        vehicle->SetMatrix(matrix);
        vehicle->SetSpeed(sync->speed);
        vehicle->SetTurnSpeed(sync->turnSpeed);
        CVector speed = {0, 0, 0};
        vehicle->GetSpeed(&speed);
        if (FloatOffset(sync->position.x, matrix.position.x) > 0.05)
            speed.x += (sync->position.x - matrix.position.x) * g_remoteIncarCorrection;
        if (FloatOffset(sync->position.y, matrix.position.y) > 0.05)
            speed.y += (sync->position.y - matrix.position.y) * g_remoteIncarCorrection;
        if (FloatOffset(sync->position.z, matrix.position.z) > 0.05)
            speed.z += (sync->position.z - matrix.position.z) * g_remoteIncarCorrection;
        vehicle->SetSpeed(speed);
        vehicle->m_dwRemoteUnoccupiedSync = 1;
    }
}

#if defined(MATCHING)
// 0x00015950
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CRemotePlayer::UpdateTrailer(const void* data)
{
#if defined(MATCHING)
    static const float g_remoteTrailerCorrectionAsm = 0.025f;
#endif
    // clang-format off
    __asm {
        sub esp, 0x4c
        push ebx
        mov ebx, dword ptr [esp + 0x54]
        mov ax, word ptr [ebx]
        test ax, ax
        push ebp
        push esi
        push edi
        je L15c51
        cmp ax, 0xffff
        je L15c51
        cmp ax, 0x7d0
        mov edx, dword ptr [g_pNetGame]
        mov edx, dword ptr [edx + 0x3de]
        mov edx, dword ptr [edx + 0xc]
        jae L1599d
        movzx eax, ax
        mov esi, dword ptr [edx + eax*4 + 0x3074]
        test esi, esi
        je L1599d
        mov ebp, dword ptr [edx + eax*4 + 0x1134]
        jmp L1599f
    L1599d:
        xor ebp, ebp
    L1599f:
        mov esi, dword ptr [ecx + 8]
        test esi, esi
        je L15c51
        test ebp, ebp
        je L15c51
        mov ecx, ebp
        call CVehicle::IsTrailer
        test eax, eax
        jne L159cc
        mov ecx, esi
        call CVehicle::IsTowtruck
        test eax, eax
        je L15c51
    L159cc:
        mov ecx, esi
        call CVehicle::GetTrailer
        cmp eax, ebp
        je L159e6
        push ebp
        mov ecx, esi
        call CVehicle::SetTrailer
        mov ecx, esi
        call CVehicle::AttachTrailer
    L159e6:
        lea eax, [esp + 0x1c]
        push eax
        mov ecx, ebp
        call CEntity::GetMatrix
        lea ecx, [esp + 0x1c]
        push ecx
        lea edx, [ebx + 0xe]
        push edx
        call GameQuaternionToMatrixComponents
        mov eax, dword ptr [esp + 0x54]
        mov ecx, dword ptr [ebx + 2]
        push eax
        push ecx
        call FloatOffset
        fcomp dword ptr [g_textDrawHalf]
        add esp, 0x10
        fnstsw ax
        test ah, 0x41
        jp L15a5e
        mov edx, dword ptr [esp + 0x50]
        mov eax, dword ptr [ebx + 6]
        push edx
        push eax
        call FloatOffset
        fcomp dword ptr [g_textDrawHalf]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        jp L15a5e
        mov ecx, dword ptr [esp + 0x54]
        mov edx, dword ptr [ebx + 0xa]
        push ecx
        push edx
        call FloatOffset
        fcomp dword ptr [g_textDrawHalf]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        jnp L15c51
    L15a5e:
        mov eax, dword ptr [esp + 0x4c]
        mov ecx, dword ptr [ebx + 2]
        push eax
        push ecx
        call FloatOffset
        fcomp dword ptr [g_remoteVehicleAxisTeleportDistanceAsm]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        je L15be1
        mov edx, dword ptr [esp + 0x50]
        mov eax, dword ptr [ebx + 6]
        push edx
        push eax
        call FloatOffset
        fcomp dword ptr [g_remoteVehicleAxisTeleportDistanceAsm]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        je L15be1
        mov ecx, dword ptr [esp + 0x54]
        mov edx, dword ptr [ebx + 0xa]
        push ecx
        push edx
        call FloatOffset
        fcomp dword ptr [g_frameScaleMultiplierAsm]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        je L15be1
        sub esp, 0x40
        mov edi, esp
        mov ecx, 0x10
        lea esi, [esp + 0x5c]
        rep movsd
        mov ecx, ebp
        call CEntity::SetMatrix
        lea eax, [ebx + 0x2a]
        mov edx, dword ptr [eax]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 4]
        mov eax, dword ptr [eax + 8]
        mov dword ptr [ecx + 4], edx
        mov dword ptr [ecx + 8], eax
        mov ecx, ebp
        call CEntity::SetTurnSpeed
        lea ecx, [esp + 0x10]
        push ecx
        mov ecx, ebp
        mov dword ptr [esp + 0x14], 0
        mov dword ptr [esp + 0x18], 0
        mov dword ptr [esp + 0x1c], 0
        call CEntity::GetSpeed
        mov edx, dword ptr [esp + 0x4c]
        mov eax, dword ptr [ebx + 2]
        push edx
        push eax
        call FloatOffset
        fcomp dword ptr [g_pedDrunkSpeedThreshold]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        jne L15b51
        fld dword ptr [ebx + 2]
        fsub dword ptr [esp + 0x4c]
        fmul dword ptr [g_remoteTrailerCorrectionAsm]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
    L15b51:
        mov ecx, dword ptr [esp + 0x50]
        mov edx, dword ptr [ebx + 6]
        push ecx
        push edx
        call FloatOffset
        fcomp dword ptr [g_pedDrunkSpeedThreshold]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        jne L15b84
        fld dword ptr [ebx + 6]
        fsub dword ptr [esp + 0x50]
        fmul dword ptr [g_remoteTrailerCorrectionAsm]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
    L15b84:
        mov eax, dword ptr [esp + 0x54]
        mov ecx, dword ptr [ebx + 0xa]
        push eax
        push ecx
        call FloatOffset
        fcomp dword ptr [g_pedDrunkSpeedThreshold]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        jne L15bb7
        fld dword ptr [ebx + 0xa]
        fsub dword ptr [esp + 0x54]
        fmul dword ptr [g_remoteTrailerCorrectionAsm]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
    L15bb7:
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x14]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [edx + 4], ecx
        mov ecx, ebp
        mov dword ptr [edx + 8], eax
        call CEntity::SetSpeed
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x4c
        ret 4
    L15be1:
        mov ecx, dword ptr [ebx + 2]
        mov edx, dword ptr [ebx + 6]
        mov eax, dword ptr [ebx + 0xa]
        mov dword ptr [esp + 0x4c], ecx
        sub esp, 0x40
        mov edi, esp
        mov dword ptr [esp + 0x90], edx
        mov dword ptr [esp + 0x94], eax
        mov ecx, 0x10
        lea esi, [esp + 0x5c]
        rep movsd
        mov ecx, ebp
        call CEntity::SetMatrix
        lea ecx, [ebx + 0x1e]
        mov eax, dword ptr [ecx]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 4]
        mov ecx, dword ptr [ecx + 8]
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], ecx
        mov ecx, ebp
        call CEntity::SetSpeed
        add ebx, 0x2a
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [ebx + 4]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [ebx + 8]
        mov dword ptr [edx + 4], ecx
        mov ecx, ebp
        mov dword ptr [edx + 8], eax
        call CEntity::SetTurnSpeed
    L15c51:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x4c
        ret 4
    }
    // clang-format on
}
#else
// 0x00015950
void CRemotePlayer::UpdateTrailer(const void* data)
{
    const LocalTrailerSyncData* sync = (const LocalTrailerSyncData*)data;
    WORD id = sync->vehicle;
    if (!id || id == 0xffff)
        return;
    CVehicle* trailer = ((CNetGame*)g_pNetGame)->GetVehiclePool()->Get(id);
    CVehicle* tractor = m_state.vehicle;
    if (!tractor || !trailer)
        return;
    if (!trailer->IsTrailer() && !tractor->IsTowtruck())
        return;
    if (tractor->GetTrailer() != trailer)
    {
        tractor->SetTrailer(trailer);
        tractor->AttachTrailer();
    }
    CMatrix matrix;
    trailer->GetMatrix(&matrix);
    GameQuaternionToMatrixComponents(&sync->rotation, &matrix);
    if (FloatOffset(sync->position.x, matrix.position.x) <= g_textDrawHalf &&
        FloatOffset(sync->position.y, matrix.position.y) <= g_textDrawHalf &&
        FloatOffset(sync->position.z, matrix.position.z) <= g_textDrawHalf)
        return;
    if (FloatOffset(sync->position.x, matrix.position.x) > g_remoteVehicleAxisTeleportDistance ||
        FloatOffset(sync->position.y, matrix.position.y) > g_remoteVehicleAxisTeleportDistance ||
        FloatOffset(sync->position.z, matrix.position.z) > g_frameScaleMultiplier)
    {
        matrix.position = sync->position;
        trailer->SetMatrix(matrix);
        trailer->SetSpeed(sync->speed);
        trailer->SetTurnSpeed(sync->turnSpeed);
    }
    else
    {
        trailer->SetMatrix(matrix);
        trailer->SetTurnSpeed(sync->turnSpeed);
        CVector speed = {0, 0, 0};
        trailer->GetSpeed(&speed);
        if (FloatOffset(sync->position.x, matrix.position.x) > g_pedDrunkSpeedThreshold)
            speed.x += (sync->position.x - matrix.position.x) * g_remoteTrailerCorrection;
        if (FloatOffset(sync->position.y, matrix.position.y) > g_pedDrunkSpeedThreshold)
            speed.y += (sync->position.y - matrix.position.y) * g_remoteTrailerCorrection;
        if (FloatOffset(sync->position.z, matrix.position.z) > g_pedDrunkSpeedThreshold)
            speed.z += (sync->position.z - matrix.position.z) * g_remoteTrailerCorrection;
        trailer->SetSpeed(speed);
    }
}
#endif

// 0x00015c60
void CRemotePlayer::ResetData()
{
    m_state.vehicleId = 0;
    *(DWORD*)&m_state.reportedHealth = 0;
    *(DWORD*)&m_state.reportedArmour = 0;
    m_state.vehicle = 0;
    m_state.seat = 0;
    m_state.passengerDriveby = 0;
    m_state.markerX = 0;
    m_state.markerY = 0;
    m_state.markerZ = 0;
    m_state.specialAction = 0;
    m_state.appliedAnimation = 0;
    m_state.status = 2;
    memset(&m_state.onfoot, 0, 68);
    memset(&m_state.incar, 0, 63);
    memset(&m_state.passenger, 0, 24);
    memset(m_state.unknownf5, 0, 31);
    memset(&m_state.headDirection, 0, 12);
    DWORD marker = m_state.marker;
    if (marker)
    {
        g_pGame->DeleteMarker(marker);
        m_state.marker = 0;
    }
    m_state.markerEnabled = 0;
    if (g_pNetGame)
        m_state.lastNetworkTimestamp = (DWORD)((CNetGame*)g_pNetGame)->GetCounter();
}

// 0x00015d50
__declspec(naked) float CRemotePlayer::GetDistanceToPlayer(CRemotePlayer* other)
{
#if defined(MATCHING)
    static const float g_remoteAbsentDistanceAsm = 10000.0f;
#endif
    // clang-format off
    __asm {
        mov ecx,dword ptr [ecx+4]
        sub esp,80h
        test ecx,ecx
        jnz have_ped
        fld g_remoteAbsentDistanceAsm
        add esp,80h
        ret 4
    have_ped:
        lea eax,[esp]
        push eax
        call CEntity::GetMatrix
        mov edx,dword ptr [esp+84h]
        lea ecx,[esp+40h]
        push ecx
        mov ecx,dword ptr [edx+4]
        call CEntity::GetMatrix
        fld dword ptr [esp+38h]
        fsub dword ptr [esp+78h]
        fld dword ptr [esp+34h]
        fsub dword ptr [esp+74h]
        fld dword ptr [esp+30h]
        fsub dword ptr [esp+70h]
        fld st(0)
        fmul st,st(1)
        fld st(2)
        fmul st,st(3)
        faddp st(1),st
        fld st(3)
        fmul st,st(4)
        faddp st(1),st
        fsqrt
        fstp st(3)
        fstp st(0)
        fstp st(0)
        add esp,80h
        ret 4
    }
    // clang-format on
}

// 0x00015dd0
__declspec(naked) float CRemotePlayer::GetDistanceToLocalPlayer()
{
#if defined(MATCHING)
    static const float g_remoteAbsentDistanceAsm = 10000.0f;
#endif
    // clang-format off
    __asm {
        mov eax,ecx
        mov ecx,dword ptr [eax+4]
        test ecx,ecx
        jnz select_entity
        fld g_remoteAbsentDistanceAsm
        ret
    select_entity:
        cmp byte ptr [eax+1ah],13h
        jne selected
        mov eax,dword ptr [eax+8]
        test eax,eax
        jz selected
        mov ecx,eax
    selected:
        jmp CEntity::GetDistanceToLocalPlayer
    }
    // clang-format on
}

// 0x00015e00
void CRemotePlayer::SetColor(DWORD color)
{
    PlayerColors::Set(m_state.id, color);
}

// 0x00015e20
DWORD CRemotePlayer::GetColorAsRGBA()
{
    return PlayerColors::Get(m_state.id);
}

// 0x00015e30
DWORD CRemotePlayer::GetColorAsARGB()
{
    return (PlayerColors::Get(m_state.id) >> 8) | 0xff000000;
}

// 0x00015e50
void CRemotePlayer::EnterVehicle(WORD id, BOOL passenger)
{
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CVehiclePool* vehicles = *(CVehiclePool**)(pools + 0xc);
    CVehicle* vehicle = vehicles->Get(id);
    CPed* ped = m_state.ped;
    if (!ped || !vehicle || ped->IsInVehicle())
        return;
    DWORD ref = vehicles->GetRef((int)id);
    if (!ref || ref == 0xffff)
        return;
    m_state.ped->SetKeys(0, 0, 0);
    m_state.ped->EnterVehicle(ref, passenger);
}

// 0x00015ee0
void CRemotePlayer::ExitVehicle()
{
    CPed* ped = m_state.ped;
    if (!ped || !ped->IsInVehicle())
        return;
    m_state.ped->SetKeys(0, 0, 0);
    m_state.ped->ExitVehicle();
}

// 0x00015f10
void CRemotePlayer::ChangeState(BYTE newState, BYTE oldState)
{
    if (newState != 19 || oldState != 17)
        return;
    CPed* ped = g_pGame->GetPlayerPed();
    if (!ped || !ped->IsInVehicle() || ped->IsPassenger())
        return;
    CVehiclePool* vehicles = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
    WORD id = vehicles->Find(ped->GetVehicle());
    if (id != *(WORD*)((BYTE*)this + 2))
        return;
    CMatrix matrix;
    ped->GetMatrix(&matrix);
    float z = matrix.position.z + 1.0f;
    ped->WarpFromVehicle(matrix.position.x, matrix.position.y, z);
    g_pGame->DisplayGameText("~r~Car Jacked~w~!", 1000, 5);
}

// 0x00015fd0
int CRemotePlayer::GetStatus()
{
    if (!m_state.ped || !m_state.ped->DoesExist() || m_state.ped->GetVehicleTransitionTaskState() || m_state.ped->HasTaskType704())
        return 0;
    return (int)m_state.status;
}

// 0x00016010
void CRemotePlayer::UpdateBullet(const void* data)
{
    CPed* ped = m_state.ped;
    if (!ped || !ped->DoesExist())
        return;
    const BulletSyncData* sync = (const BulletSyncData*)data;
    PedBulletData bullet;
    memset(&bullet, 0, sizeof(bullet));
    bullet.origin.x = sync->origin.x;
    bullet.origin.y = sync->origin.y;
    bullet.origin.z = sync->origin.z;
    bullet.target.x = sync->target.x;
    bullet.target.y = sync->target.y;
    bullet.target.z = sync->target.z;
    bullet.offset.x = sync->offset.x;
    bullet.offset.y = sync->offset.y;
    bullet.offset.z = sync->offset.z;
    BYTE type = sync->type;
    if (type)
    {
        if (bullet.offset.x > g_remoteBulletOffsetMaximum || bullet.offset.x < g_remoteBulletOffsetMinimum ||
            bullet.offset.y > g_remoteBulletOffsetMaximum || bullet.offset.y < g_remoteBulletOffsetMinimum ||
            bullet.offset.z > g_remoteBulletOffsetMaximum || bullet.offset.z < g_remoteBulletOffsetMinimum)
            return;
        if (type == 1)
        {
            CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
            if (players)
            {
                WORD player = sync->targetId;
                if (player == players->GetLocalId())
                    bullet.entity = g_pGame->GetPlayerPed()->m_pGamePed;
                else
                {
                    if (player == m_state.id)
                        return;
                    if (players->IsConnected(player))
                    {
                        CPed* target = players->GetPlayer(player)->m_state.ped;
                        if (target)
                            bullet.entity = target->m_pGamePed;
                    }
                }
            }
        }
        else if (type == 2)
        {
            CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
            if (vehicles)
            {
                WORD vehicle = sync->targetId;
                if (vehicles->DoesExist(vehicle))
                    bullet.entity = vehicles->Get(vehicle)->m_pGameVehicle;
            }
        }
    }
    if (m_state.ped->DoesExist())
    {
        BYTE weapon = sync->weapon;
        if (m_state.ped->GetCurrentWeapon() != weapon)
        {
            m_state.ped->SetArmedWeapon(weapon, 1);
            weapon = sync->weapon;
            if (m_state.ped->GetCurrentWeapon() != weapon)
            {
                m_state.ped->GiveWeapon(weapon, 9999);
                m_state.ped->SetArmedWeapon(sync->weapon, 1);
            }
        }
    }
    m_state.ped->SetBulletData(&bullet);
    m_state.ped->FireWeapon();
}

// 0x00016230
inline void CRemotePlayer::SetState(BYTE state)
{
    if (state != m_state.playerState)
    {
        ChangeState(state, m_state.playerState);
        m_state.playerState = state;
    }
}

// 0x00016250
CRemotePlayer::CRemotePlayer()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    m_state.vehicleId = 0;
    m_state.playerState = 0;
    m_state.id = 0xffff;
    m_state.ped = 0;
    m_state.updateType = 0;
    m_state.team = 0xff;
    m_state.showNameTag = 1;
    m_state.unknown0c = 0;
    m_state.jetpackState = 0;
    m_state.marker = 0;
    m_state.specialAction = 0;
    m_state.rawFlag1c = 0;
    m_state.scriptedAnimation = 0;
    m_state.lastHeadUpdateTick = tick();
    m_state.lastHeadTaskTick = tick();
    m_state.lastUpdateTick = tick();
    ResetData();
}

// 0x000162c0
CRemotePlayer::~CRemotePlayer()
{
    DWORD marker = m_state.marker;
    if (marker)
    {
        g_pGame->DeleteMarker(marker);
        m_state.marker = 0;
    }
    CPed* ped = m_state.ped;
    m_state.markerEnabled = 0;
    if (ped)
    {
        g_pGame->RemovePed(ped);
        m_state.ped = 0;
    }
}

#if defined(MATCHING)
extern "C" const float real_00000000;
#pragma comment(linker, "/alternatename:_real_00000000=__real@00000000")
// 0x00016310
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CRemotePlayer::Process()
{
#if defined(MATCHING)
    static const char g_remoteCarryAnimation[] = "crry_prtial";
    static const char g_remoteCarryLibrary[] = "CARRY";
    static const char g_remoteVendingAnimation[] = "VEND_EAT_P";
    static const char g_remoteVendingLibrary[] = "VENDING";
#endif
    // clang-format off
    __asm {
        sub esp, 0x90
        push ebx
        push ebp
        push esi
        mov ebp, ecx
        mov eax, dword ptr [ebp + 4]
        push edi
        xor edi, edi
        cmp eax, edi
        je L16c3c
        mov cl, byte ptr [ebp + 0x1a]
        test cl, cl
        je L16c1f
        call dword ptr [GetTickCount]
        mov ecx, dword ptr [ebp + 0x1c5]
        mov esi, eax
        mov al, byte ptr [ebp + 0x1a]
        sub esi, ecx
        cmp al, 0x11
        mov dword ptr [esp + 0x1c], esi
        mov ebx, 2
        jne L164ea
        cmp byte ptr [ebp + 0x1c4], 0x10
        jne L164ea
        mov ecx, dword ptr [ebp + 4]
        call CPed::IsInVehicle
        test eax, eax
        jne L164ea
        mov ecx, ebp
        call CRemotePlayer::HasSurfingTarget
        test eax, eax
        jne L16398
        lea eax, [ebp + 0x62]
        push eax
        lea ecx, [ebp + 0x42]
        push ecx
        mov ecx, ebp
        call CRemotePlayer::SetOnfootTarget
        mov ecx, ebp
        call CRemotePlayer::UpdateOnfootSpeedAndPosition
        jmp L163a7
    L16398:
        lea edx, [ebp + 0x62]
        push edx
        lea eax, [ebp + 0x42]
        push eax
        mov ecx, ebp
        call CRemotePlayer::SetOnfootTarget
    L163a7:
        mov ecx, dword ptr [ebp + 4]
        call CEntity::DoesExist
        test eax, eax
        je L16410
        mov ecx, dword ptr [ebp + 4]
        mov bl, byte ptr [ebp + 0x60]
        call CPed::GetCurrentWeapon
        mov cl, bl
        and cl, 0x3f
        cmp al, cl
        je L1640b
        mov ecx, dword ptr [ebp + 4]
        push edi
        and ebx, 0x3f
        push ebx
        call CPed::SetArmedWeapon
        mov ecx, dword ptr [ebp + 4]
        mov bl, byte ptr [ebp + 0x60]
        call CPed::GetCurrentWeapon
        mov dl, bl
        and dl, 0x3f
        cmp al, dl
        je L1640b
        mov ecx, dword ptr [ebp + 4]
        push 0x270f
        and ebx, 0x3f
        push ebx
        call CPed::GiveWeapon
        mov ecx, dword ptr [ebp + 4]
        xor eax, eax
        mov al, byte ptr [ebp + 0x60]
        push edi
        and eax, 0x3f
        push eax
        call CPed::SetArmedWeapon
    L1640b:
        mov ebx, 2
    L16410:
        mov al, byte ptr [ebp + 0x40]
        test al, al
        mov ecx, dword ptr [ebp + 4]
        jns L1643f
        call CPed::GetCurrentWeapon
        cmp al, 0x22
        je L1643b
        mov ecx, dword ptr [ebp + 4]
        call CPed::GetCurrentWeapon
        cmp al, 0x23
        je L1643b
        mov ecx, dword ptr [ebp + 4]
        call CPed::GetCurrentWeapon
        cmp al, 0x24
        jne L16452
    L1643b:
        push 0xc
        jmp L1644a
    L1643f:
        call CPed::GetState
        cmp al, 0xc
        jne L16452
        push 1
    L1644a:
        mov ecx, dword ptr [ebp + 4]
        call CPed::SetState
    L16452:
        mov eax, dword ptr [ebp + 0x7c]
        cmp dword ptr [ebp + 0x1c0], eax
        je L164ae
        cmp eax, edi
        je L1646a
        mov ecx, dword ptr [ebp + 4]
        push eax
        call CPed::ApplyPackedAnimation
    L1646a:
        cmp dword ptr [ebp + 0x7c], edi
        jne L1649f
        cmp dword ptr [ebp + 0x1c0], 0x1804067c
        jne L1649f
        mov ecx, dword ptr [ebp + 4]
        push -1
        push edi
        push edi
        push edi
        push edi
        push 0x40800000
        push offset g_remoteVendingLibrary
        push offset g_remoteVendingAnimation
        call CPed::ApplyAnimation
        mov dword ptr [ebp + 0x7c], 0xffffffff
    L1649f:
        mov eax, dword ptr [ebp + 0x7c]
        mov dword ptr [ebp + 0x1c0], eax
        mov dword ptr [ebp + 0x1cd], edi
    L164ae:
        cmp dword ptr [ebp + 0x1cd], edi
        jne L164e2
        cmp eax, edi
        jne L164e2
        mov ecx, dword ptr [ebp + 4]
        call CPed::HasTaskType401
        test eax, eax
        je L164e2
        mov ecx, dword ptr [ebp + 4]
        push edi
        push edi
        push edi
        push edi
        push edi
        push 0x40800000
        push offset g_remoteCarryLibrary
        push offset g_remoteCarryAnimation
        call CPed::ApplyAnimation
    L164e2:
        mov dword ptr [ebp + 8], edi
        jmp L16815
    L164ea:
        cmp byte ptr [ebp + 0x1a], 0x13
        jne L166d2
        cmp byte ptr [ebp + 0x1c4], 0x11
        jne L166d2
        mov ecx, dword ptr [ebp + 4]
        call CPed::IsInVehicle
        test eax, eax
        je L166d2
        mov ecx, dword ptr [ebp + 8]
        cmp ecx, edi
        je L16c3c
        call CVehicle::DoesExist
        test eax, eax
        je L16c3c
        lea esi, [ebp + 0x88]
        push esi
        call GameQuaternionNormalize
        lea ecx, [esp + 0x24]
        push ecx
        push esi
        call GameQuaternionToMatrixComponents
        lea esi, [ebp + 0x98]
        mov edx, esi
        mov eax, dword ptr [edx]
        mov ecx, dword ptr [edx + 4]
        mov edx, dword ptr [edx + 8]
        mov dword ptr [esp + 0x60], ecx
        mov ecx, dword ptr [ebp + 8]
        add esp, 0xc
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x58], edx
        call CEntity::GetModelIndex
        cmp eax, 0x21a
        je L165a9
        mov ecx, dword ptr [ebp + 8]
        call CEntity::GetModelIndex
        cmp eax, 0x219
        je L165a9
        mov ecx, dword ptr [ebp + 8]
        call CEntity::GetModelIndex
        cmp eax, 0x1c1
        je L165a9
        lea eax, [ebp + 0xa4]
        push eax
        push esi
        lea ecx, [esp + 0x28]
        push ecx
        mov ecx, ebp
        call CRemotePlayer::SetIncarTarget
        mov ecx, ebp
        call CRemotePlayer::UpdateIncarSpeedAndPosition
        jmp L165c3
    L165a9:
        mov eax, dword ptr [ebp + 0xbb]
        push eax
        lea edx, [ebp + 0xa4]
        push edx
        lea eax, [esp + 0x28]
        push eax
        mov ecx, ebp
        call CRemotePlayer::UpdateTrain
    L165c3:
        mov ecx, dword ptr [ebp + 8]
        call CEntity::GetModelIndex
        cmp eax, 0x208
        jne L165e1
        mov ecx, dword ptr [ebp + 0xbb]
        push ecx
        mov ecx, dword ptr [ebp + 8]
        call CVehicle::SetHydraThrusters
    L165e1:
        mov ecx, dword ptr [ebp + 8]
        call CVehicle::GetSubtype
        cmp eax, 2
        je L165fb
        mov ecx, dword ptr [ebp + 8]
        call CVehicle::GetSubtype
        cmp eax, 6
        jne L1660a
    L165fb:
        mov eax, dword ptr [ebp + 0xbb]
        mov ecx, dword ptr [ebp + 8]
        push eax
        call CVehicle::SetBackendFloat64c
    L1660a:
        movzx edx, byte ptr [ebp + 0xb7]
        mov ecx, dword ptr [ebp + 8]
        push edx
        call CVehicle::EnableSiren
        movzx eax, byte ptr [ebp + 0xb8]
        mov ecx, dword ptr [ebp + 8]
        push eax
        call CVehicle::SetLandingGearState
        mov ecx, dword ptr [ebp + 0xb0]
        push ecx
        mov ecx, dword ptr [ebp + 8]
        call CVehicle::SetHealth
        mov ax, word ptr [ebp + 0xb9]
        cmp ax, di
        je L1664b
        cmp ax, 0x7d0
        jb L16668
    L1664b:
        mov ecx, dword ptr [ebp + 8]
        call CVehicle::GetTrailer
        test eax, eax
        je L16668
        mov ecx, dword ptr [ebp + 8]
        call CVehicle::DetachTrailer
        mov ecx, dword ptr [ebp + 8]
        push edi
        call CVehicle::SetTrailer
    L16668:
        mov ecx, dword ptr [ebp + 4]
        mov bl, byte ptr [ebp + 0xb6]
        call CPed::GetCurrentWeapon
        mov dl, bl
        and dl, 0x3f
        cmp al, dl
        je L166c9
        mov ecx, dword ptr [ebp + 4]
        push edi
        and ebx, 0x3f
        push ebx
        call CPed::SetArmedWeapon
        mov ecx, dword ptr [ebp + 4]
        mov bl, byte ptr [ebp + 0xb6]
        call CPed::GetCurrentWeapon
        mov cl, bl
        and cl, 0x3f
        cmp al, cl
        je L166c9
        mov ecx, dword ptr [ebp + 4]
        push 0x270f
        and ebx, 0x3f
        push ebx
        call CPed::GiveWeapon
        mov ecx, dword ptr [ebp + 4]
        xor edx, edx
        mov dl, byte ptr [ebp + 0xb6]
        push edi
        and edx, 0x3f
        push edx
        call CPed::SetArmedWeapon
    L166c9:
        mov esi, dword ptr [esp + 0x1c]
        jmp L16810
    L166d2:
        cmp byte ptr [ebp + 0x1a], 0x12
        jne L1681c
        cmp byte ptr [ebp + 0x1c4], 0x12
        jne L1681c
        mov ecx, dword ptr [ebp + 4]
        call CPed::IsInVehicle
        test eax, eax
        je L1681c
        mov ecx, dword ptr [ebp + 8]
        cmp ecx, edi
        je L16c3c
        call CVehicle::DoesExist
        test eax, eax
        je L16c3c
        mov ecx, dword ptr [ebp + 4]
        call CEntity::DoesExist
        test eax, eax
        je L16775
        mov ecx, dword ptr [ebp + 4]
        mov bl, byte ptr [ebp + 0x27]
        call CPed::GetCurrentWeapon
        mov cl, bl
        and cl, 0x3f
        cmp al, cl
        je L16775
        mov ecx, dword ptr [ebp + 4]
        push edi
        and ebx, 0x3f
        push ebx
        call CPed::SetArmedWeapon
        mov ecx, dword ptr [ebp + 4]
        mov bl, byte ptr [ebp + 0x27]
        call CPed::GetCurrentWeapon
        mov dl, bl
        and dl, 0x3f
        cmp al, dl
        je L16775
        mov ecx, dword ptr [ebp + 4]
        push 0x270f
        and ebx, 0x3f
        push ebx
        call CPed::GiveWeapon
        mov ecx, dword ptr [ebp + 4]
        xor eax, eax
        mov al, byte ptr [ebp + 0x27]
        push edi
        and eax, 0x3f
        push eax
        call CPed::SetArmedWeapon
    L16775:
        mov ecx, dword ptr [ebp + 4]
        call CPed::GetState
        cmp al, 0x32
        jne L167dd
        mov al, byte ptr [ebp + 0x26]
        mov bl, 0x40
        _emit 0x84
        _emit 0xc3 // test bl, al
        je L167ba
        mov ecx, dword ptr [ebp + 4]
        call CPed::HasTaskType1022
        test eax, eax
        jne L167b5
        mov ecx, dword ptr [ebp + 4]
        call CEntity::DoesExist
        test eax, eax
        je L167b5
        mov ecx, dword ptr [ebp + 4]
        call CPed::EnablePassengerDrivebyMode
        test eax, eax
        je L167b5
        mov dword ptr [ebp + 0x20], 1
    L167b5:
        test byte ptr [ebp + 0x26], bl
        jne L167dd
    L167ba:
        mov ecx, dword ptr [ebp + 4]
        call CPed::HasTaskType1022
        test eax, eax
        je L167dd
        mov ecx, dword ptr [ebp + 4]
        call CEntity::DoesExist
        test eax, eax
        je L167dd
        mov ecx, dword ptr [ebp + 4]
        call CPed::StopTaskType1022
        mov dword ptr [ebp + 0x20], edi
    L167dd:
        mov al, byte ptr [ebp + 0x26]
        mov bl, 0x80
        _emit 0x84
        _emit 0xc3 // test bl, al
        je L167fb
        mov ecx, dword ptr [ebp + 4]
        call CPed::HasDanceState
        test eax, eax
        jne L167f6
        push 1
        jmp L16808
    L167f6:
        test byte ptr [ebp + 0x26], bl
        jne L16810
    L167fb:
        mov ecx, dword ptr [ebp + 4]
        call CPed::HasDanceState
        test eax, eax
        je L16810
        push edi
    L16808:
        mov ecx, dword ptr [ebp + 4]
        call CPed::SetDancePoseState
    L16810:
        mov ebx, 2
    L16815:
        mov byte ptr [ebp + 0x1c4], 0
    L1681c:
        cmp byte ptr [ebp + 0x1a], 0x11
        jne L169d7
        mov ecx, dword ptr [ebp + 4]
        call CPed::IsInVehicle
        test eax, eax
        jne L169d7
        mov ecx, ebp
        call CRemotePlayer::UpdateOnfootRotation
        mov ecx, ebp
        call CRemotePlayer::ProcessHead
        mov ecx, ebp
        call CRemotePlayer::ProcessSpecialAction
        xor ecx, ecx
        mov cx, word ptr [ebp + 0x3e]
        xor edx, edx
        mov dx, word ptr [ebp + 0x3c]
        xor eax, eax
        mov ax, word ptr [ebp + 0x40]
        mov dword ptr [ebp + 0x20], edi
        push ecx
        mov ecx, dword ptr [ebp + 4]
        push edx
        push eax
        call CPed::SetKeys
        mov ecx, ebp
        call CRemotePlayer::HasSurfingTarget
        test eax, eax
        je L1688a
        cmp word ptr [ebp + 0x7a], 0x7d0
        jae L168ad
        mov ecx, dword ptr [ebp + 4]
        push edi
        call CEntity::SetCollisionProcessed
        push edi
        jmp L168a5
    L1688a:
        cmp byte ptr [ebp + 0x18], 3
        mov ecx, dword ptr [ebp + 4]
        jne L1689c
        push edi
        call CEntity::SetCollisionProcessed
        push edi
        jmp L168a5
    L1689c:
        push 1
        call CEntity::SetCollisionProcessed
        push 1
    L168a5:
        mov ecx, dword ptr [ebp + 4]
        call CEntity::SetCollisionFlag
    L168ad:
        fld dword ptr [real_00000000]
        fld dword ptr [ebp + 0x62]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L16911
        fld dword ptr [real_00000000]
        fld dword ptr [ebp + 0x66]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L16911
        fld dword ptr [real_00000000]
        fld dword ptr [ebp + 0x6a]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L16911
        mov edx, dword ptr [ebp + 0x62]
        mov eax, dword ptr [ebp + 0x66]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [ebp + 0x6a]
        mov dword ptr [ecx + 4], eax
        mov dword ptr [ecx + 8], edx
        mov ecx, dword ptr [ebp + 4]
        call CEntity::SetSpeed
        cmp dword ptr [ebp + 0x1d1], ebx
        je L16927
        cmp esi, 0xbb8
        jmp L1691f
    L16911:
        cmp dword ptr [ebp + 0x1d1], ebx
        je L16927
        cmp esi, 0x5dc
    L1691f:
        jl L16927
        mov dword ptr [ebp + 0x1d1], ebx
    L16927:
        call dword ptr [GetTickCount]
        sub eax, dword ptr [ebp + 0x1c5]
        cmp eax, 0xbb8
        jbe L16beb
        xor eax, eax
        mov word ptr [ebp + 0x3c], ax
        mov word ptr [ebp + 0x3e], ax
        sub esp, 0xc
        mov dword ptr [esp + 0x1c], 0
        mov ecx, dword ptr [esp + 0x1c]
        mov eax, esp
        mov dword ptr [eax], ecx
        mov dword ptr [esp + 0x20], 0
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], 0
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [eax + 4], edx
        mov dword ptr [eax + 8], ecx
        mov ecx, dword ptr [ebp + 4]
        call CEntity::SetSpeed
        mov ecx, dword ptr [ebp + 4]
        lea edx, [esp + 0x60]
        push edx
        call CEntity::GetMatrix
        mov ecx, dword ptr [ebp + 0x46]
        mov eax, dword ptr [ebp + 0x42]
        mov edx, dword ptr [ebp + 0x4a]
        mov dword ptr [esp + 0x94], ecx
        sub esp, 0x40
        mov edi, esp
        mov dword ptr [esp + 0xd0], eax
        mov dword ptr [esp + 0xd8], edx
        mov ecx, 0x10
        lea esi, [esp + 0xa0]
        rep movsd
        mov ecx, dword ptr [ebp + 4]
        call CEntity::SetMatrix
        mov esi, dword ptr [esp + 0x1c]
        xor edi, edi
        mov ebx, 2
        jmp L16beb
    L169d7:
        cmp byte ptr [ebp + 0x1a], 0x13
        jne L16b5a
        mov ecx, dword ptr [ebp + 4]
        call CPed::IsInVehicle
        test eax, eax
        je L16b5a
        mov ecx, dword ptr [ebp + 8]
        cmp ecx, edi
        je L16a29
        call CEntity::GetModelIndex
        cmp eax, 0x21a
        je L16a29
        mov ecx, dword ptr [ebp + 8]
        call CEntity::GetModelIndex
        cmp eax, 0x219
        je L16a29
        mov ecx, dword ptr [ebp + 8]
        call CEntity::GetModelIndex
        cmp eax, 0x1c1
        je L16a29
        mov ecx, ebp
        call CRemotePlayer::UpdateIncarRotation
    L16a29:
        mov ecx, dword ptr [ebp + 4]
        mov dword ptr [ebp + 0x20], edi
        call CPed::DestroyParachute
        mov ecx, dword ptr [ebp + 8]
        cmp ecx, edi
        je L16a4c
        call CVehicle::IsRC
        test eax, eax
        je L16a4c
        mov ecx, dword ptr [ebp + 4]
        mov eax, dword ptr [ecx]
        call dword ptr [eax + 8]
    L16a4c:
        cmp dword ptr [ebp + 0x1c], edi
        je L16abb
        fld dword ptr [real_00000000]
        fld dword ptr [ebp + 0xa4]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L16abb
        fld dword ptr [real_00000000]
        fld dword ptr [ebp + 0xa8]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L16abb
        fld dword ptr [real_00000000]
        fld dword ptr [ebp + 0xac]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L16abb
        mov ecx, dword ptr [ebp + 8]
        cmp ecx, edi
        je L16abb
        mov eax, dword ptr [ebp + 0xa4]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [ebp + 0xa8]
        mov dword ptr [edx + 4], eax
        mov eax, dword ptr [ebp + 0xac]
        mov dword ptr [edx + 8], eax
        call CEntity::SetSpeed
    L16abb:
        xor ecx, ecx
        mov cx, word ptr [ebp + 0x84]
        xor edx, edx
        mov dx, word ptr [ebp + 0x82]
        xor eax, eax
        mov ax, word ptr [ebp + 0x86]
        push ecx
        mov ecx, dword ptr [ebp + 4]
        push edx
        push eax
        call CPed::SetKeys
        mov ecx, dword ptr [ebp + 4]
        call CPed::ProcessVehicleHorn
        fld dword ptr [real_00000000]
        fld dword ptr [ebp + 0xa4]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L16b38
        fld dword ptr [real_00000000]
        fld dword ptr [ebp + 0xa8]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L16b38
        fld dword ptr [real_00000000]
        fld dword ptr [ebp + 0xac]
        fucompp
        fnstsw ax
        test ah, 0x44
        jp L16b38
        cmp dword ptr [ebp + 0x1d1], ebx
        je L16b4e
        cmp esi, 0xbb8
        jmp L16b46
    L16b38:
        cmp dword ptr [ebp + 0x1d1], ebx
        je L16b4e
        cmp esi, 0x5dc
    L16b46:
        jle L16b4e
        mov dword ptr [ebp + 0x1d1], ebx
    L16b4e:
        mov ecx, ebp
        call CRemotePlayer::ProcessHead
        jmp L16beb
    L16b5a:
        cmp byte ptr [ebp + 0x1a], 0x12
        jne L16ba4
        mov ecx, dword ptr [ebp + 4]
        call CPed::IsInVehicle
        test eax, eax
        je L16ba4
        mov ecx, dword ptr [ebp + 4]
        call CPed::DestroyParachute
        xor ecx, ecx
        mov cx, word ptr [ebp + 0x2e]
        push edi
        push edi
        push ecx
        mov ecx, dword ptr [ebp + 4]
        call CPed::SetKeys
        cmp dword ptr [ebp + 0x1d1], ebx
        je L16b9b
        cmp esi, 0xbb8
        jl L16b9b
        mov dword ptr [ebp + 0x1d1], ebx
    L16b9b:
        mov ecx, ebp
        call CRemotePlayer::ProcessHead
        jmp L16beb
    L16ba4:
        sub esp, 0xc
        mov dword ptr [esp + 0x1c], 0
        mov eax, dword ptr [esp + 0x1c]
        mov edx, esp
        mov dword ptr [edx], eax
        mov dword ptr [esp + 0x20], 0
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [edx + 4], ecx
        mov ecx, dword ptr [ebp + 4]
        mov dword ptr [esp + 0x24], 0
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [edx + 8], eax
        call CEntity::SetSpeed
        mov ecx, dword ptr [ebp + 4]
        push edi
        push edi
        push edi
        call CPed::SetKeys
        mov dword ptr [ebp + 0x20], edi
    L16beb:
        cmp byte ptr [ebp + 0x1a], 0x20
        je L16bfe
        mov ecx, dword ptr [ebp + 4]
        push 0x447a0000
        call CPed::SetHealth
    L16bfe:
        cmp dword ptr [ebp + 0x1d1], ebx
        jne L16c3c
        cmp esi, 0x5dc
        jge L16c3c
        mov dword ptr [ebp + 0x1d1], edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L16c1f:
        cmp eax, edi
        je L16c3c
        mov ecx, ebp
        call CRemotePlayer::ResetData
        mov ecx, dword ptr [ebp + 4]
        push ecx
        mov ecx, dword ptr [g_pGame]
        call CGame::RemovePed
        mov dword ptr [ebp + 4], edi
    L16c3c:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    }
    // clang-format on
}
#else
// 0x00016310
void CRemotePlayer::Process()
{
    CMatrix matrix;
    if (m_state.ped && m_state.playerState)
    {
        DWORD elapsed = GetTickCount() - m_state.lastUpdateTick;
        if (m_state.playerState == 17 && m_state.updateType == 16 && !m_state.ped->IsInVehicle())
        {
            if (!HasSurfingTarget())
            {
                SetOnfootTarget(&m_state.onfoot.position, &m_state.onfoot.speed);
                UpdateOnfootSpeedAndPosition();
            }
            else
                SetOnfootTarget(&m_state.onfoot.position, &m_state.onfoot.speed);
            if (m_state.ped->DoesExist())
            {
                if (m_state.ped->GetCurrentWeapon() != m_state.onfoot.weapon)
                {
                    m_state.ped->SetArmedWeapon(m_state.onfoot.weapon, 0);
                    if (m_state.ped->GetCurrentWeapon() != m_state.onfoot.weapon)
                    {
                        m_state.ped->GiveWeapon(m_state.onfoot.weapon, 9999);
                        m_state.ped->SetArmedWeapon(m_state.onfoot.weapon, 0);
                    }
                }
            }
            if (*(BYTE*)&m_state.onfoot.keys & 0x80)
            {
                if (m_state.ped->GetCurrentWeapon() == 34 || m_state.ped->GetCurrentWeapon() == 35 || m_state.ped->GetCurrentWeapon() == 36)
                    m_state.ped->SetState(12);
            }
            else if (m_state.ped->GetState() == 12)
                m_state.ped->SetState(1);
            DWORD animation = m_state.onfoot.animation;
            if (m_state.appliedAnimation != animation)
            {
                if (animation)
                    m_state.ped->ApplyPackedAnimation(animation);
                if (!m_state.onfoot.animation && m_state.appliedAnimation == 0x1804067c)
                {
                    m_state.ped->ApplyAnimation(g_remoteVendingAnimation, g_remoteVendingLibrary, 4.0f, 0, 0, 0, 0, -1);
                    m_state.onfoot.animation = 0xffffffff;
                }
                animation = m_state.onfoot.animation;
                m_state.appliedAnimation = animation;
                m_state.scriptedAnimation = 0;
            }
            if (!m_state.scriptedAnimation && !animation && m_state.ped->HasTaskType401())
                m_state.ped->ApplyAnimation(g_remoteCarryAnimation, g_remoteCarryLibrary, 4.0f, 0, 0, 0, 0, 0);
            m_state.vehicle = 0;
            m_state.updateType = 0;
        }
        else if (m_state.playerState == 19 && m_state.updateType == 17 && m_state.ped->IsInVehicle())
        {
            CVehicle* vehicle = m_state.vehicle;
            if (!vehicle || !vehicle->DoesExist())
                return;
            GameQuaternion* rotation = &m_state.incar.rotation;
            GameQuaternionNormalize(rotation);
            GameQuaternionToMatrixComponents(rotation, &matrix);
            matrix.position = m_state.incar.position;
            if (m_state.vehicle->GetModelIndex() != 538 && m_state.vehicle->GetModelIndex() != 537 && m_state.vehicle->GetModelIndex() != 449)
            {
                SetIncarTarget(&matrix, &m_state.incar.position, &m_state.incar.speed);
                UpdateIncarSpeedAndPosition();
            }
            else
                UpdateTrain(&matrix, &m_state.incar.speed, m_state.incar.trainSpeed);
            if (m_state.vehicle->GetModelIndex() == 520)
                m_state.vehicle->SetHydraThrusters(m_state.incar.modelData);
            if (m_state.vehicle->GetSubtype() == 2 || m_state.vehicle->GetSubtype() == 6)
                m_state.vehicle->SetBackendFloat64c(m_state.incar.trainSpeed);
            m_state.vehicle->EnableSiren(m_state.incar.siren);
            m_state.vehicle->SetLandingGearState(m_state.incar.landingGear);
            m_state.vehicle->SetHealth(m_state.incar.health);
            WORD trailer = m_state.incar.trailer;
            if (!trailer || trailer >= 2000)
            {
                if (m_state.vehicle->GetTrailer())
                {
                    m_state.vehicle->DetachTrailer();
                    m_state.vehicle->SetTrailer(0);
                }
            }
            if (m_state.ped->GetCurrentWeapon() != m_state.incar.weapon)
            {
                m_state.ped->SetArmedWeapon(m_state.incar.weapon, 0);
                if (m_state.ped->GetCurrentWeapon() != m_state.incar.weapon)
                {
                    m_state.ped->GiveWeapon(m_state.incar.weapon, 9999);
                    m_state.ped->SetArmedWeapon(m_state.incar.weapon, 0);
                }
            }
            m_state.updateType = 0;
        }
        else if (m_state.playerState == 18 && m_state.updateType == 18 && m_state.ped->IsInVehicle())
        {
            CVehicle* vehicle = m_state.vehicle;
            if (!vehicle || !vehicle->DoesExist())
                return;
            if (m_state.ped->DoesExist())
            {
                if (m_state.ped->GetCurrentWeapon() != m_state.passenger.weapon)
                {
                    m_state.ped->SetArmedWeapon(m_state.passenger.weapon, 0);
                    if (m_state.ped->GetCurrentWeapon() != m_state.passenger.weapon)
                    {
                        m_state.ped->GiveWeapon(m_state.passenger.weapon, 9999);
                        m_state.ped->SetArmedWeapon(m_state.passenger.weapon, 0);
                    }
                }
            }
            if (m_state.ped->GetState() == 50)
            {
                if (m_state.passenger.driveBy && !m_state.ped->HasTaskType1022() && m_state.ped->DoesExist() && m_state.ped->EnablePassengerDrivebyMode())
                    m_state.passengerDriveby = 1;
                if (!m_state.passenger.driveBy && m_state.ped->HasTaskType1022() && m_state.ped->DoesExist())
                {
                    m_state.ped->StopTaskType1022();
                    m_state.passengerDriveby = 0;
                }
            }
            if (m_state.passenger.cuffed && !m_state.ped->HasDanceState())
                m_state.ped->SetDancePoseState(1);
            else if (!m_state.passenger.cuffed && m_state.ped->HasDanceState())
                m_state.ped->SetDancePoseState(0);
            m_state.updateType = 0;
        }
        if (m_state.playerState == 17 && !m_state.ped->IsInVehicle())
        {
            UpdateOnfootRotation();
            ProcessHead();
            ProcessSpecialAction();
            m_state.passengerDriveby = 0;
            m_state.ped->SetKeys(m_state.onfoot.keys, m_state.onfoot.leftRight, m_state.onfoot.upDown);
            if (HasSurfingTarget())
            {
                if (m_state.onfoot.surfingVehicle < 2000)
                {
                    m_state.ped->SetCollisionProcessed(FALSE);
                    m_state.ped->SetCollisionFlag(FALSE);
                }
            }
            else if (m_state.specialAction == 3)
            {
                m_state.ped->SetCollisionProcessed(FALSE);
                m_state.ped->SetCollisionFlag(FALSE);
            }
            else
            {
                m_state.ped->SetCollisionProcessed(TRUE);
                m_state.ped->SetCollisionFlag(TRUE);
            }
            if (m_state.onfoot.speed.x == 0 && m_state.onfoot.speed.y == 0 && m_state.onfoot.speed.z == 0)
            {
                m_state.ped->SetSpeed(m_state.onfoot.speed);
                if (m_state.status != 2 && (int)elapsed >= 3000)
                    m_state.status = 2;
            }
            else if (m_state.status != 2 && (int)elapsed >= 1500)
                m_state.status = 2;
            if (GetTickCount() - m_state.lastUpdateTick > 3000)
            {
                CVector zero = {0, 0, 0};
                m_state.onfoot.leftRight = 0;
                m_state.onfoot.upDown = 0;
                m_state.ped->SetSpeed(zero);
                CMatrix pedMatrix;
                m_state.ped->GetMatrix(&pedMatrix);
                pedMatrix.position.x = m_state.onfoot.position.x;
                pedMatrix.position.y = m_state.onfoot.position.y;
                pedMatrix.position.z = m_state.onfoot.position.z;
                m_state.ped->SetMatrix(pedMatrix);
            }
        }
        else if (m_state.playerState == 19 && m_state.ped->IsInVehicle())
        {
            if (m_state.vehicle && m_state.vehicle->GetModelIndex() != 538 && m_state.vehicle->GetModelIndex() != 537 && m_state.vehicle->GetModelIndex() != 449)
                UpdateIncarRotation();
            m_state.passengerDriveby = 0;
            m_state.ped->DestroyParachute();
            if (m_state.vehicle && m_state.vehicle->IsRC())
                m_state.ped->Remove();
            if (m_state.rawFlag1c && m_state.incar.speed.x == 0 && m_state.incar.speed.y == 0 && m_state.incar.speed.z == 0 && m_state.vehicle)
                m_state.vehicle->SetSpeed(m_state.incar.speed);
            m_state.ped->SetKeys(m_state.incar.keys, m_state.incar.leftRight, m_state.incar.upDown);
            m_state.ped->ProcessVehicleHorn();
            if (m_state.incar.speed.x == 0 && m_state.incar.speed.y == 0 && m_state.incar.speed.z == 0)
            {
                if (m_state.status != 2 && (int)elapsed > 3000)
                    m_state.status = 2;
            }
            else if (m_state.status != 2 && (int)elapsed > 1500)
                m_state.status = 2;
            ProcessHead();
        }
        else if (m_state.playerState == 18 && m_state.ped->IsInVehicle())
        {
            m_state.ped->DestroyParachute();
            m_state.ped->SetKeys(m_state.passenger.keys, 0, 0);
            if (m_state.status != 2 && (int)elapsed >= 3000)
                m_state.status = 2;
            ProcessHead();
        }
        else
        {
            CVector zero = {0, 0, 0};
            m_state.ped->SetSpeed(zero);
            m_state.ped->SetKeys(0, 0, 0);
            m_state.passengerDriveby = 0;
        }
        if (m_state.playerState != 32)
            m_state.ped->SetHealth(1000.0f);
        if (m_state.status == 2 && (int)elapsed < 1500)
            m_state.status = 0;
    }
    else if (m_state.ped)
    {
        ResetData();
        g_pGame->RemovePed(m_state.ped);
        m_state.ped = 0;
    }
}
#endif

// 0x00016c50
BOOL CRemotePlayer::Spawn(BYTE team, int model, int customModel, const CVector* position, float rotation, DWORD color, BYTE fightingStyle)
{
    (void)team;
    if (!g_pGame->IsStarted())
        return FALSE;
    CPed* ped = m_state.ped;
    if (ped)
    {
        g_pGame->RemovePed(ped);
        m_state.ped = 0;
    }
    ped = g_pGame->CreatePed(model, position->x, position->y, position->z, rotation, 1, (BOOL)m_state.rawFlag1c);
    if (ped)
    {
        if (g_customModels && customModel > 20000)
        {
            if (GameIsPedModel(customModel))
                ped->SetModelIndex(customModel);
            else if (g_customModels->DoesExist(customModel))
                ped->SetModelIndex(customModel);
        }
        if (color)
            PlayerColors::Set(m_state.id, color);
        DWORD marker = m_state.marker;
        if (marker)
        {
            g_pGame->DeleteMarker(marker);
            m_state.marker = 0;
        }
        if (*(DWORD*)(*(BYTE**)((BYTE*)g_pNetGame + 0x3d5) + 0x30))
            ped->CreateArrow(m_state.id);
        m_state.ped = ped;
        m_state.reportedHealth = 100.0f;
        ped->SetKeys(0, 0, 0);
        if (fightingStyle != 4)
            ped->SetFightingStyle(fightingStyle);
        if (m_state.playerState != 33)
            m_state.playerState = 33;
        return TRUE;
    }
    if (m_state.playerState)
        m_state.playerState = 0;
    return FALSE;
}

// 0x00016da0
void CRemotePlayer::UpdateOnfoot(const void* data, DWORD timestamp)
{
    const LocalOnfootSyncData* sync = (const LocalOnfootSyncData*)data;
    m_state.vehicle = 0;
    if (timestamp && (int)(timestamp - m_state.lastNetworkTimestamp) < 0)
        return;
    m_state.lastNetworkTimestamp = timestamp;
    memcpy(&m_state.onfoot, sync, sizeof(LocalOnfootSyncData));
    m_state.reportedHealth = (float)sync->health;
    m_state.reportedArmour = (float)sync->armour;
    m_state.updateType = 16;
    m_state.lastUpdateTick = GetTickCount();
    m_state.specialAction = sync->specialAction;
    if (m_state.onfoot.animation & 0x80000000)
        m_state.onfoot.animation = 0;
    CPed* ped = m_state.ped;
    if (ped && ped->IsInVehicle() && m_state.specialAction != 3 && m_state.specialAction != 4 && !m_state.ped->HasTaskType704())
        OnExitVehicle();
    if (m_state.playerState != 17)
        m_state.playerState = 17;
}

// 0x00016e70
void CRemotePlayer::UpdateIncar(const void* data, DWORD timestamp)
{
    const LocalIncarSyncData* sync = (const LocalIncarSyncData*)data;
    if (timestamp && (int)(timestamp - m_state.lastNetworkTimestamp) < 0)
        return;
    m_state.lastNetworkTimestamp = timestamp;
    memcpy(&m_state.incar, sync, sizeof(LocalIncarSyncData));
    m_state.vehicleId = sync->vehicle;
    m_state.vehicle = ((CNetGame*)g_pNetGame)->GetVehiclePool()->Get(m_state.vehicleId);
    m_state.seat = 0;
    m_state.reportedHealth = (float)sync->pedHealth;
    m_state.reportedArmour = (float)sync->armour;
    m_state.updateType = 17;
    m_state.lastUpdateTick = GetTickCount();
    m_state.specialAction = 0;
    CPed* ped = m_state.ped;
    if (ped && !ped->IsInVehicle())
        OnEnterVehicle();
    SetState(19);
}

// 0x00016f60
void CRemotePlayer::UpdatePassenger(const void* data)
{
    const LocalPassengerSyncData* sync = (const LocalPassengerSyncData*)data;
    memcpy(&m_state.passenger, sync, sizeof(LocalPassengerSyncData));
    m_state.vehicleId = sync->vehicle;
    m_state.seat = sync->seat;
    m_state.vehicle = ((CNetGame*)g_pNetGame)->GetVehiclePool()->Get(m_state.vehicleId);
    m_state.reportedHealth = (float)sync->health;
    m_state.reportedArmour = (float)sync->armour;
    m_state.updateType = 18;
    m_state.lastUpdateTick = GetTickCount();
    m_state.specialAction = 0;
    CPed* ped = m_state.ped;
    if (ped && !ped->IsInVehicle())
        OnEnterVehicle();
    if (m_state.playerState != 18)
        m_state.playerState = 18;
}

// 0x00017040
void CRemotePlayer::Remove()
{
    if (m_state.ped)
    {
        ResetData();
        g_pGame->RemovePed(m_state.ped);
        m_state.ped = 0;
    }
    m_state.playerState = 0;
    m_state.showNameTag = 1;
}

// 0x00017080
void CRemotePlayer::Kill()
{
    if (m_state.ped)
    {
        m_state.ped->SetKeys(0, 0, 0);
        m_state.ped->Kill();
    }
    if (m_state.playerState != 32)
        m_state.playerState = 32;
    ResetData();
}

// 0x00017120
void CRemotePlayer::Chat(char* text)
{
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    WORD id = m_state.id;
    g_pChat->AddChatMessage(players->GetName(id), (PlayerColors::Get(id) >> 8) | 0xff000000, text);
}

#if !defined(MATCHING)
// 0x000a21e0
BYTE CRemotePlayer::GetTeam()
{
    return m_state.team;
}
#endif

