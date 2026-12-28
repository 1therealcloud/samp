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

// 0x0013c498
float fOnFootCorrectionMultiplier = 0.1f;
// 0x0013c49c
float fInCarCorrectionMultiplier = 0.06f;
// 0x0013c4a0
DWORD g_remoteClampTurnSpeed = 1;

// 0x00014220
BYTE CRemotePlayer::GetSpecialAction()
{
    return m_byteSpecialAction;
}

// 0x00014230
DWORD CRemotePlayer::IsNpc()
{
    return m_bIsNPC;
}

// 0x00014240
void CRemotePlayer::ProcessHead()
{
    CPlayerPed* ped = m_pPlayerPed;
    if (!ped || !ped->DoesExist() || m_bIsNPC)
        return;
    if (pGame && !pGame->DoesHeadMoves())
        return;
    if (m_pPlayerPed->GetStuff())
        return;
    MATRIX4X4 matrix;
    m_pPlayerPed->GetMatrix(&matrix);
    DWORD now = GetTickCount();
    if (now - m_dwLastHeadUpdate > 1000)
    {
        CAMERA_AIM* aim = GameGetRemotePlayerAim(m_pPlayerPed->m_bytePlayerNumber);
        VECTOR look;
        look.X = aim->front.x * 20.0f + matrix.pos.X;
        look.Y = aim->front.y * 20.0f + matrix.pos.Y;
        look.Z = aim->front.z * 20.0f + matrix.pos.Z;
        m_dwLastHeadUpdate = now;
        m_vecHeadDirection.X = look.X - matrix.pos.X;
        m_vecHeadDirection.Y = look.Y - matrix.pos.Y;
        m_vecHeadDirection.Z = look.Z - matrix.pos.Z;
    }
    if (now - m_dwLastHeadTaskTick > 200)
    {
        VECTOR target;
        target.X = matrix.pos.X + m_vecHeadDirection.X;
        target.Y = matrix.pos.Y + m_vecHeadDirection.Y;
        target.Z = matrix.pos.Z + m_vecHeadDirection.Z;
        m_pPlayerPed->ApplyCommandTask("FollowPedSA", 0, 1000, -1, &target, 0, 0.1f, 500, 3, 0);
        m_dwLastHeadTaskTick = now;
    }
}

// 0x00014390
void CRemotePlayer::SetMarkerState(BOOL enabled)
{
    if (!enabled)
    {
        DWORD marker = m_dwMarkerID;
        if (marker)
        {
            pGame->DisableMarker(marker);
            m_dwMarkerID = 0;
        }
    }
    m_bMarkerEnabled = enabled;
}

// 0x000143d0
void CRemotePlayer::SetMarkerPosition(short x, short y, short z)
{
    m_bMarkerEnabled = 1;
    DWORD marker = m_dwMarkerID;
    if (marker)
    {
        pGame->DisableMarker(marker);
        m_dwMarkerID = 0;
    }
    if (m_pPlayerPed)
        return;
    marker = pGame->CreateRadarMarkerIcon(0, (float)x, (float)y, (float)z, m_PlayerID, 0);
    m_iMarkerZ = z;
    m_iMarkerX = x;
    m_iMarkerY = y;
    m_dwMarkerID = marker;
}

// 0x00014470
BOOL CRemotePlayer::HasSurfingTarget()
{
    if (m_byteState != 17)
        return FALSE;
    WORD id = m_ofSync.SurfVehicleId;
    return id && id != 0xffff && id < 3000 ? TRUE : FALSE;
}

// 0x000144a0
BOOL CRemotePlayer::SurfingOnObject()
{
    if (m_byteState != 17)
        return FALSE;
    WORD id = m_ofSync.SurfVehicleId;
    return id && id != 0xffff && id >= 2000 && id < 3000 ? TRUE : FALSE;
}

// 0x000144d0
void CRemotePlayer::ApplySurfingMatrix()
{
    if (m_byteState != 17)
        return;
    WORD id = m_ofSync.SurfVehicleId;
    if (!id || id == 0xffff || id >= 3000)
        return;
    CNetGamePools* pools = pNetGame->m_pPools;
    CVehiclePool* vehicles = pools->m_pVehiclePool;
    CObjectPool* objects = pools->m_pObjectPool;
    CEntity* entity = 0;
    if (id < 2000)
    {
        if (vehicles->m_bVehicleSlotState[id])
            entity = vehicles->m_pVehicles[id];
    }
    else
    {
        WORD object = id - 2000;
        if (object <= 1000 && objects->m_bObjectSlotState[object])
            entity = objects->m_pObjects[object];
    }
    if (!entity)
        return;
    if (m_ofSync.vecSurfOffsets.X > 100.0f || m_ofSync.vecSurfOffsets.X < -100.0f || m_ofSync.vecSurfOffsets.Y > 100.0f || m_ofSync.vecSurfOffsets.Y < -100.0f ||
        m_ofSync.vecSurfOffsets.Z > 100.0f || m_ofSync.vecSurfOffsets.Z < -100.0f)
        return;
    MATRIX4X4 entityMatrix, pedMatrix;
    VECTOR speed, turnSpeed, position;
    entity->GetMatrix(&entityMatrix);
    entity->GetMoveSpeedVector(&speed);
    entity->GetTurnSpeedVector(&turnSpeed);
    m_pPlayerPed->GetMatrix(&pedMatrix);
    GameTransformPoint(&position, &entityMatrix, &m_ofSync.vecSurfOffsets);
    memcpy(&pedMatrix.pos, &position, 12);
    m_pPlayerPed->ApplyMatrix(pedMatrix);
}

// 0x00014660
void CRemotePlayer::OnEnterVehicle()
{
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    CPlayerPed* ped = m_pPlayerPed;
    if (!ped || ped->IsInVehicle())
        return;
    CVehicle* vehicle = vehicles->GetAt(m_VehicleID);
    if (!vehicle)
        return;
    BYTE weapon = m_byteSeatID ? m_psSync.byteCurrentWeapon : m_icSync.byteCurrentWeapon;
    if (m_pPlayerPed->GetCurrentWeapon() != weapon)
    {
        m_pPlayerPed->SetArmedWeapon(weapon, 0);
        if (m_pPlayerPed->GetCurrentWeapon() != weapon)
        {
            m_pPlayerPed->GiveWeapon(weapon, 9999);
            m_pPlayerPed->SetArmedWeapon(weapon, 0);
        }
    }
    DWORD ref = vehicles->GetRef((int)m_VehicleID);
    BYTE seat = m_byteSeatID;
    m_pPlayerPed->PutDirectlyInVehicle(ref, seat);
}

// 0x00014730
void CRemotePlayer::OnExitVehicle()
{
    CPlayerPed* ped = m_pPlayerPed;
    if (ped && ped->IsInVehicle())
    {
        MATRIX4X4 matrix;
        m_pPlayerPed->GetMatrix(&matrix);
        m_pPlayerPed->RemoveFromVehicleAndPutAt(matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
        m_pCurrentVehicle = 0;
    }
}

// 0x00014780
void CRemotePlayer::ProcessSpecialActions()
{
    CPlayerPed* ped = m_pPlayerPed;
    if (!ped || !ped->DoesExist())
        return;
    if (m_byteSpecialAction == 1 && !m_pPlayerPed->IsDucking())
    {
        m_pPlayerPed->ClearTasksIfOnFoot();
        return;
    }
    if (m_byteSpecialAction != 1 && m_pPlayerPed->IsDucking())
        m_pPlayerPed->ClearDuckingFlag();
    if (m_byteSpecialAction == 11 && !m_pPlayerPed->IsCellphoneEnabled())
    {
        m_pPlayerPed->ToggleCellphone(TRUE);
        return;
    }
    if (m_byteSpecialAction != 11 && m_pPlayerPed->IsCellphoneEnabled())
    {
        m_pPlayerPed->ToggleCellphone(FALSE);
        return;
    }
    if (m_byteSpecialAction == 2 && !m_pPlayerPed->IsInJetpackMode())
    {
        m_dwJetpackState = 1;
        m_pPlayerPed->StartJetpack();
        return;
    }
    if (m_byteSpecialAction != 2 && m_pPlayerPed->IsInJetpackMode())
    {
        m_dwJetpackState = 0;
        m_pPlayerPed->StopJetpack();
        return;
    }
    if (m_byteSpecialAction == 10 && !m_pPlayerPed->HasHandsUp())
        m_pPlayerPed->HandsUp();
    if (m_byteSpecialAction != 10 && m_pPlayerPed->HasHandsUp())
        m_pPlayerPed->StopDancing();
    if (!m_pPlayerPed->IsPissing() && m_byteSpecialAction == 68)
        m_pPlayerPed->StartPissing();
    if (m_pPlayerPed->IsPissing() && m_byteSpecialAction != 68)
        m_pPlayerPed->StopPissing();
    if (m_byteSpecialAction == 20 && m_pPlayerPed->GetStuff() != 1)
        m_pPlayerPed->GiveStuff(1);
    if (m_byteSpecialAction == 22 && m_pPlayerPed->GetStuff() != 2)
        m_pPlayerPed->GiveStuff(2);
    if (m_byteSpecialAction == 23 && m_pPlayerPed->GetStuff() != 3)
        m_pPlayerPed->GiveStuff(3);
    if (m_byteSpecialAction == 21 && m_pPlayerPed->GetStuff() != 4)
        m_pPlayerPed->GiveStuff(4);
    if (m_pPlayerPed->GetStuff())
    {
        BYTE action = m_byteSpecialAction;
        if (action == 20 || action == 22 || action == 23 || action == 21)
            m_pPlayerPed->ApplyStuff();
        else
            m_pPlayerPed->DropStuff();
    }
    if (!m_pPlayerPed->IsCuffed() && m_byteSpecialAction == 24)
        m_pPlayerPed->SetCuffed(1);
    if (m_pPlayerPed->IsCuffed() && m_byteSpecialAction != 24 && m_byteSpecialAction != 3 && m_byteSpecialAction != 4)
        m_pPlayerPed->SetCuffed(0);
    if (!m_pPlayerPed->IsCarrying() && m_byteSpecialAction == 25)
        m_pPlayerPed->SetCarrying(1);
    if (m_pPlayerPed->IsCarrying() && m_byteSpecialAction != 25 && m_byteSpecialAction != 3 && m_byteSpecialAction != 4)
        m_pPlayerPed->SetCarrying(0);
    m_pPlayerPed->CheckParachuteWeapon();
}

// 0x000149f0
void CRemotePlayer::UpdateOnFootPositionAndSpeed()
{
    MATRIX4X4 matrix;
    if (!m_pPlayerPed)
        return;
    m_pPlayerPed->GetMatrix(&matrix);
    if (!m_pPlayerPed->DoesExist())
    {
        matrix.pos.X = m_vecOnfootTargetPos.X;
        matrix.pos.Y = m_vecOnfootTargetPos.Y;
        matrix.pos.Z = m_vecOnfootTargetPos.Z;
        m_pPlayerPed->SetMatrix(matrix);
        return;
    }
    m_vecPositionInaccuracy.X = FloatOffset(m_vecOnfootTargetPos.X, matrix.pos.X);
    m_vecPositionInaccuracy.Y = FloatOffset(m_vecOnfootTargetPos.Y, matrix.pos.Y);
    m_vecPositionInaccuracy.Z = FloatOffset(m_vecOnfootTargetPos.Z, matrix.pos.Z);
    if (m_vecPositionInaccuracy.X <= 0.00001f && m_vecPositionInaccuracy.Y <= 0.00001f && m_vecPositionInaccuracy.Z <= 0.00001f)
        return;
    if (m_vecPositionInaccuracy.X > 2.0f || m_vecPositionInaccuracy.Y > 2.0f || m_vecPositionInaccuracy.Z > 1.0f)
    {
        matrix.pos.X = m_vecOnfootTargetPos.X;
        matrix.pos.Y = m_vecOnfootTargetPos.Y;
        matrix.pos.Z = m_vecOnfootTargetPos.Z;
        m_pPlayerPed->SetMatrix(matrix);
        return;
    }
    VECTOR speed;
    m_pPlayerPed->GetMoveSpeedVector(&speed);
    float multiply = fOnFootCorrectionMultiplier;
    if (m_vecPositionInaccuracy.X > 0.00001f)
        speed.X += (m_vecOnfootTargetPos.X - matrix.pos.X) * multiply;
    if (m_vecPositionInaccuracy.Y > 0.00001f)
        speed.Y += (m_vecOnfootTargetPos.Y - matrix.pos.Y) * multiply;
    if (m_vecPositionInaccuracy.Z > 0.00001f)
        speed.Z += (m_vecOnfootTargetPos.Z - matrix.pos.Z) * multiply;
    m_pPlayerPed->SetMoveSpeedVector(speed);
}

// 0x00014c00
void CRemotePlayer::UpdateOnfootXYSpeedAndPosition()
{
    MATRIX4X4 matrix;
    if (!m_pPlayerPed)
        return;
    m_pPlayerPed->GetMatrix(&matrix);
    if (!m_pPlayerPed->DoesExist())
    {
        matrix.pos.X = m_vecOnfootTargetPos.X;
        matrix.pos.Y = m_vecOnfootTargetPos.Y;
        m_pPlayerPed->SetMatrix(matrix);
        return;
    }
    m_vecPositionInaccuracy.X = FloatOffset(m_vecOnfootTargetPos.X, matrix.pos.X);
    m_vecPositionInaccuracy.Y = FloatOffset(m_vecOnfootTargetPos.Y, matrix.pos.Y);
    if (m_vecPositionInaccuracy.X <= 0.01f && m_vecPositionInaccuracy.Y <= 0.01f)
        return;
    if (m_vecPositionInaccuracy.X > 2.0f || m_vecPositionInaccuracy.Y > 2.0f)
    {
        matrix.pos.X = m_vecOnfootTargetPos.X;
        matrix.pos.Y = m_vecOnfootTargetPos.Y;
        m_pPlayerPed->SetMatrix(matrix);
        return;
    }
    VECTOR speed;
    m_pPlayerPed->GetMoveSpeedVector(&speed);
    if (m_vecPositionInaccuracy.X > 0.001f)
        speed.X += (m_vecOnfootTargetPos.X - matrix.pos.X) * 0.1f;
    if (m_vecPositionInaccuracy.Y > 0.001f)
        speed.Y += (m_vecOnfootTargetPos.Y - matrix.pos.Y) * 0.1f;
    m_pPlayerPed->SetMoveSpeedVector(speed);
}

// 0x00014d80
void CRemotePlayer::UpdateOnfootRotation()
{
    CPlayerPed* ped = m_pPlayerPed;
    if (!ped)
        return;
    MATRIX4X4 matrix;
    GameQuaternion current, result;
    ped->GetMatrix(&matrix);
    GameQuaternionFromMatrixComponents(&matrix, &current);
    GameQuaternionSlerp(&result, &m_ofSync.quatRotation, &current, 0.75f);
    GameQuaternionToMatrixComponents(&result, &matrix);
    m_pPlayerPed->SetMatrix(matrix);
    float angle = atan2(-matrix.up.X, matrix.up.Y) * 57.295776f;
    if (angle < 0.0f)
        angle += 360.0f;
    else if (angle >= 360.0f)
        angle -= 360.0f;
    m_pPlayerPed->ForceTargetRotation(angle);
}

// 0x00014e50
void CRemotePlayer::UpdateOnfootTargetPosition(const VECTOR* position, const VECTOR* speed)
{
    m_vecOnfootTargetPos.X = position->X;
    m_vecOnfootTargetPos.Y = position->Y;
    m_vecOnfootTargetPos.Z = position->Z;
    m_vecOnfootTargetSpeed.X = speed->X;
    m_vecOnfootTargetSpeed.Y = speed->Y;
    m_vecOnfootTargetSpeed.Z = speed->Z;
    m_pPlayerPed->SetMoveSpeedVector(m_vecOnfootTargetSpeed);
}

// 0x00014ec0
void CRemotePlayer::UpdateInCarMatrixAndSpeed()
{
    MATRIX4X4 matrix;
    VECTOR speed = {0, 0, 0};
    if (!m_pCurrentVehicle)
        return;
    m_pCurrentVehicle->GetMatrix(&matrix);
    if (!m_pCurrentVehicle->CEntity::DoesExist())
    {
        matrix.pos.X = m_vecIncarTargetPos.X;
        matrix.pos.Y = m_vecIncarTargetPos.Y;
        matrix.pos.Z = m_vecIncarTargetPos.Z;
        m_pCurrentVehicle->SetMatrix(matrix);
        return;
    }
    m_vecPositionInaccuracy.X = FloatOffset(m_vecIncarTargetPos.X, matrix.pos.X);
    m_vecPositionInaccuracy.Y = FloatOffset(m_vecIncarTargetPos.Y, matrix.pos.Y);
    m_vecPositionInaccuracy.Z = FloatOffset(m_vecIncarTargetPos.Z, matrix.pos.Z);
    if (m_vecPositionInaccuracy.X <= 0.05f && m_vecPositionInaccuracy.Y <= 0.05f && m_vecPositionInaccuracy.Z <= 0.05f)
        return;
    float zLimit = 0.5f;
    if (m_pCurrentVehicle->GetVehicleSubtype() == 4 || m_pCurrentVehicle->GetVehicleSubtype() == 5 || m_pCurrentVehicle->GetVehicleSubtype() == 3)
        zLimit = 2.0f;
    if (m_vecPositionInaccuracy.X > 8.0f || m_vecPositionInaccuracy.Y > 8.0f || m_vecPositionInaccuracy.Z > zLimit)
    {
        matrix.pos.X = m_vecIncarTargetPos.X;
        matrix.pos.Y = m_vecIncarTargetPos.Y;
        matrix.pos.Z = m_vecIncarTargetPos.Z;
        m_pCurrentVehicle->SetMatrix(matrix);
        m_pCurrentVehicle->SetMoveSpeedVector(m_vecIncarTargetSpeed);
        return;
    }
    m_pCurrentVehicle->GetMoveSpeedVector(&speed);
    if (m_vecPositionInaccuracy.X > 0.05f)
        speed.X += (m_vecIncarTargetPos.X - matrix.pos.X) * fInCarCorrectionMultiplier;
    if (m_vecPositionInaccuracy.Y > 0.05f)
        speed.Y += (m_vecIncarTargetPos.Y - matrix.pos.Y) * fInCarCorrectionMultiplier;
    if (m_vecPositionInaccuracy.Z > 0.05f)
        speed.Z += (m_vecIncarTargetPos.Z - matrix.pos.Z) * fInCarCorrectionMultiplier;
    if (FloatOffset(speed.X, 0) > 0.01f || FloatOffset(speed.Y, 0) > 0.01f || FloatOffset(speed.Z, 0) > 0.01f)
        m_pCurrentVehicle->SetMoveSpeedVector(speed);
}

// 0x000151c0
void CRemotePlayer::UpdateIncarRotation()
{
    VECTOR turnSpeed = {0, 0, 0};
    CVehicle* vehicle = m_pCurrentVehicle;
    if (!vehicle)
        return;
    if (g_remoteClampTurnSpeed)
    {
        vehicle->GetTurnSpeedVector(&turnSpeed);
        float* values = (float*)&turnSpeed;
        for (int i = 0; i < 3; ++i)
        {
            if (values[i] > 0.02f)
                values[i] = 0.02f;
            else if (values[i] < (-0.02f))
                values[i] = (-0.02f);
        }
        m_pCurrentVehicle->SetTurnSpeedVector(turnSpeed);
    }
    MATRIX4X4 matrix;
    GameQuaternion current, result;
    m_pCurrentVehicle->GetMatrix(&matrix);
    GameQuaternionFromMatrix(&matrix, &current);
    GameQuaternionSlerp(&result, &m_quatIncarTargetRotation, &current, 0.75f);
    GameQuaternionNormalize(&result);
    GameQuaternionToMatrix(&result, &matrix);
    m_pCurrentVehicle->SetMatrix(matrix);
}

// 0x00015330
void CRemotePlayer::UpdateIncarTargetPosition(const MATRIX4X4* matrix, const VECTOR* position, const VECTOR* speed)
{
    GameQuaternionFromMatrix(matrix, &m_quatIncarTargetRotation);
    memcpy(&m_vecIncarTargetPos, position, sizeof(VECTOR));
    memcpy(&m_vecIncarTargetSpeed, speed, sizeof(VECTOR));
    m_pCurrentVehicle->SetMoveSpeedVector(*speed);
}

// 0x000153a0
void CRemotePlayer::UpdateTrainDriverMatrixAndSpeed(const MATRIX4X4* target, const VECTOR* targetSpeed, float trainSpeed)
{
    MATRIX4X4 current;
    VECTOR speed;
    BOOL teleport = FALSE;
    float difference;
    if (!m_pPlayerPed || !m_pCurrentVehicle)
        return;
    m_pCurrentVehicle->GetMatrix(&current);
    if (target->pos.X >= current.pos.X)
        difference = target->pos.X - current.pos.X;
    else
        difference = current.pos.X - target->pos.X;
    if (difference > 10.0f)
        teleport = TRUE;
    if (target->pos.Y >= current.pos.Y)
        difference = target->pos.Y - current.pos.Y;
    else
        difference = current.pos.Y - target->pos.Y;
    if (difference > 10.0f)
        teleport = TRUE;
    if (teleport)
        m_pCurrentVehicle->TeleportTo(target->pos.X, target->pos.Y, target->pos.Z);
    m_pCurrentVehicle->GetMoveSpeedVector(&speed);
    speed.X = targetSpeed->X;
    speed.Y = targetSpeed->Y;
    speed.Z = targetSpeed->Z;
    m_pCurrentVehicle->SetMoveSpeedVector(speed);
    m_pCurrentVehicle->SetTrainSpeed(trainSpeed);
}

// 0x000154a0
void CRemotePlayer::UpdateAimFromSyncData(const void* data)
{
    const AIM_SYNC_DATA* sync = (const AIM_SYNC_DATA*)data;
    CPlayerPed* ped = m_pPlayerPed;
    if (!ped)
        return;
    m_pPlayerPed->SetCameraMode(sync->byteCamMode);
    CAMERA_AIM aim;
    VECTOR up = {0, 0, 0};
    aim.front.x = sync->vecAimf1.X;
    aim.front.y = sync->vecAimf1.Y;
    aim.front.z = sync->vecAimf1.Z;
    VECTOR direction;
    direction.X = sync->vecAimf1.X;
    direction.Y = sync->vecAimf1.Y;
    direction.Z = sync->vecAimf1.Z;
    GameBuildAimUpVector(&direction, &up);
    aim.up.x = up.X;
    aim.up.y = up.Y;
    aim.up.z = up.Z;
    aim.source.x = sync->vecAimPos.X;
    aim.source.y = sync->vecAimPos.Y;
    aim.source.z = sync->vecAimPos.Z;
    aim.sourceBeforeLookBehind.x = sync->vecAimPos.X;
    aim.sourceBeforeLookBehind.y = sync->vecAimPos.Y;
    aim.sourceBeforeLookBehind.z = sync->vecAimPos.Z;
    m_pPlayerPed->SetCurrentAim(&aim);
    m_pPlayerPed->SetAimZ(sync->fAimZ);
    m_pPlayerPed->SetCameraExtendedZoom((float)sync->byteCamExtZoom * 0.01587301678955555f, (float)sync->byteAspectRatio * 0.003921568859368563f);
    WEAPON_SLOT_TYPE* slot = m_pPlayerPed->GetCurrentWeaponSlot();
    if (sync->byteWeaponState == 3)
        slot->dwState = 2;
    else if (sync->byteWeaponState != 2)
        slot->dwAmmoInClip = sync->byteWeaponState;
    else if (slot->dwAmmoInClip < 2)
        slot->dwAmmoInClip = 2;
}

// 0x00015600
void CRemotePlayer::StoreUnoccupiedSyncData(const void* data)
{
    const UnoccupiedSyncData* sync = (const UnoccupiedSyncData*)data;
    WORD id = sync->wVehicle;
    if (!id || id == 0xffff)
        return;
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    if (!vehicles)
        return;
    CVehicle* vehicle = vehicles->GetAt(id);
    // Native publishes the owner even for an invalid/nonexistent vehicle index.
    vehicles->SetUnoccupiedSyncOwner(id, m_PlayerID);
    if (!vehicle || vehicle->HasADriver() || vehicle->GetTractor())
        return;
    if (!GameIsVectorWithinUnitBounds(&sync->vecUp) || !GameIsVectorWithinUnitBounds(&sync->vecRight) || !GameIsCameraPointValid(&sync->vecPosition) ||
        !GameIsSpeedValid(&sync->vecSpeed) || !GameIsSpeedValid(&sync->vecTurnSpeed))
        return;
    MATRIX4X4 matrix;
    vehicle->GetMatrix(&matrix);
    matrix.up.X = sync->vecUp.X;
    matrix.up.Y = sync->vecUp.Y;
    matrix.up.Z = sync->vecUp.Z;
    matrix.right.X = sync->vecRight.X;
    matrix.right.Y = sync->vecRight.Y;
    matrix.right.Z = sync->vecRight.Z;
    if (FloatOffset(sync->vecPosition.X, matrix.pos.X) <= 0.1f && FloatOffset(sync->vecPosition.Y, matrix.pos.Y) <= 0.1f && FloatOffset(sync->vecPosition.Z, matrix.pos.Z) <= 0.1f)
        return;
    if (FloatOffset(sync->vecPosition.X, matrix.pos.X) > 6.0f || FloatOffset(sync->vecPosition.Y, matrix.pos.Y) > 6.0f || FloatOffset(sync->vecPosition.Z, matrix.pos.Z) > 3.0f)
    {
        matrix.pos.X = sync->vecPosition.X;
        matrix.pos.Y = sync->vecPosition.Y;
        matrix.pos.Z = sync->vecPosition.Z;
        vehicle->SetMatrix(matrix);
        vehicle->SetMoveSpeedVector(sync->vecSpeed);
        vehicle->SetTurnSpeedVector(sync->vecTurnSpeed);
    }
    else
    {
        vehicle->SetMatrix(matrix);
        vehicle->SetMoveSpeedVector(sync->vecSpeed);
        vehicle->SetTurnSpeedVector(sync->vecTurnSpeed);
        VECTOR speed = {0, 0, 0};
        vehicle->GetMoveSpeedVector(&speed);
        if (FloatOffset(sync->vecPosition.X, matrix.pos.X) > 0.05)
            speed.X += (sync->vecPosition.X - matrix.pos.X) * fInCarCorrectionMultiplier;
        if (FloatOffset(sync->vecPosition.Y, matrix.pos.Y) > 0.05)
            speed.Y += (sync->vecPosition.Y - matrix.pos.Y) * fInCarCorrectionMultiplier;
        if (FloatOffset(sync->vecPosition.Z, matrix.pos.Z) > 0.05)
            speed.Z += (sync->vecPosition.Z - matrix.pos.Z) * fInCarCorrectionMultiplier;
        vehicle->SetMoveSpeedVector(speed);
        vehicle->m_dwRemoteUnoccupiedSync = 1;
    }
}

// 0x00015950
void CRemotePlayer::StoreTrailerFullSyncData(const void* data)
{
    const TRAILER_SYNC_DATA* sync = (const TRAILER_SYNC_DATA*)data;
    WORD id = sync->TrailerID;
    if (!id || id == 0xffff)
        return;
    CVehicle* trailer = pNetGame->GetVehiclePool()->GetAt(id);
    CVehicle* tractor = m_pCurrentVehicle;
    if (!tractor || !trailer)
        return;
    if (!trailer->IsTrailer() && !tractor->IsTowtruck())
        return;
    if (tractor->GetTrailer() != trailer)
    {
        tractor->SetTrailer(trailer);
        tractor->AttachTrailer();
    }
    MATRIX4X4 matrix;
    trailer->GetMatrix(&matrix);
    GameQuaternionToMatrixComponents(&sync->quatRotation, &matrix);
    if (FloatOffset(sync->vecPos.X, matrix.pos.X) <= 0.5f && FloatOffset(sync->vecPos.Y, matrix.pos.Y) <= 0.5f && FloatOffset(sync->vecPos.Z, matrix.pos.Z) <= 0.5f)
        return;
    if (FloatOffset(sync->vecPos.X, matrix.pos.X) > 6.0f || FloatOffset(sync->vecPos.Y, matrix.pos.Y) > 6.0f || FloatOffset(sync->vecPos.Z, matrix.pos.Z) > 3.0f)
    {
        matrix.pos.X = sync->vecPos.X;
        matrix.pos.Y = sync->vecPos.Y;
        matrix.pos.Z = sync->vecPos.Z;
        trailer->SetMatrix(matrix);
        trailer->SetMoveSpeedVector(sync->vecMoveSpeed);
        trailer->SetTurnSpeedVector(sync->vecTurnSpeed);
    }
    else
    {
        trailer->SetMatrix(matrix);
        trailer->SetTurnSpeedVector(sync->vecTurnSpeed);
        VECTOR speed = {0, 0, 0};
        trailer->GetMoveSpeedVector(&speed);
        if (FloatOffset(sync->vecPos.X, matrix.pos.X) > 0.05f)
            speed.X += (sync->vecPos.X - matrix.pos.X) * 0.025f;
        if (FloatOffset(sync->vecPos.Y, matrix.pos.Y) > 0.05f)
            speed.Y += (sync->vecPos.Y - matrix.pos.Y) * 0.025f;
        if (FloatOffset(sync->vecPos.Z, matrix.pos.Z) > 0.05f)
            speed.Z += (sync->vecPos.Z - matrix.pos.Z) * 0.025f;
        trailer->SetMoveSpeedVector(speed);
    }
}

// 0x00015c60
void CRemotePlayer::ResetAllSyncAttributes()
{
    m_VehicleID = 0;
    *(DWORD*)&m_fReportedHealth = 0;
    *(DWORD*)&m_fReportedArmour = 0;
    m_pCurrentVehicle = 0;
    m_byteSeatID = 0;
    m_bPassengerDriveByMode = 0;
    m_iMarkerX = 0;
    m_iMarkerY = 0;
    m_iMarkerZ = 0;
    m_byteSpecialAction = 0;
    m_dwAppliedAnimation = 0;
    m_dwStatus = 2;
    memset(&m_ofSync, 0, 68);
    memset(&m_icSync, 0, 63);
    memset(&m_psSync, 0, 24);
    memset(&aim, 0, sizeof(aim));
    memset(&m_vecHeadDirection, 0, 12);
    DWORD marker = m_dwMarkerID;
    if (marker)
    {
        pGame->DisableMarker(marker);
        m_dwMarkerID = 0;
    }
    m_bMarkerEnabled = 0;
    if (pNetGame)
        m_dwLastNetworkTimestamp = (DWORD)pNetGame->GetCounter();
}

// 0x00015d50
float CRemotePlayer::GetDistanceFromRemotePlayer(CRemotePlayer* other)
{
    if (!m_pPlayerPed)
        return 10000.0f;
    MATRIX4X4 a, b;
    m_pPlayerPed->GetMatrix(&a);
    other->m_pPlayerPed->GetMatrix(&b);
    float dz = a.pos.Z - b.pos.Z;
    float dy = a.pos.Y - b.pos.Y;
    float dx = a.pos.X - b.pos.X;
    return (float)sqrt(dx * dx + dy * dy + dz * dz);
}

// 0x00015dd0
float CRemotePlayer::GetDistanceFromLocalPlayer()
{
    if (!m_pPlayerPed)
        return 10000.0f;
    CEntity* entity = m_pPlayerPed;
    if (m_byteState == 0x13 && m_pCurrentVehicle)
        entity = m_pCurrentVehicle;
    return entity->GetDistanceFromLocalPlayerPed();
}

// 0x00015e00
void CRemotePlayer::SetPlayerColor(DWORD color)
{
    SetRadarColor(m_PlayerID, color);
}

// 0x00015e20
DWORD CRemotePlayer::GetPlayerColorAsRGBA()
{
    return TranslateColorCodeToRGBA(m_PlayerID);
}

// 0x00015e30
DWORD CRemotePlayer::GetPlayerColorAsARGB()
{
    return (TranslateColorCodeToRGBA(m_PlayerID) >> 8) | 0xff000000;
}

// 0x00015e50
void CRemotePlayer::EnterVehicle(WORD id, BOOL passenger)
{
    CNetGamePools* pools = pNetGame->m_pPools;
    CVehiclePool* vehicles = pools->m_pVehiclePool;
    CVehicle* vehicle = vehicles->GetAt(id);
    CPlayerPed* ped = m_pPlayerPed;
    if (!ped || !vehicle || ped->IsInVehicle())
        return;
    DWORD ref = vehicles->GetRef((int)id);
    if (!ref || ref == 0xffff)
        return;
    m_pPlayerPed->SetKeys(0, 0, 0);
    m_pPlayerPed->EnterVehicle(ref, passenger);
}

// 0x00015ee0
void CRemotePlayer::ExitVehicle()
{
    CPlayerPed* ped = m_pPlayerPed;
    if (!ped || !ped->IsInVehicle())
        return;
    m_pPlayerPed->SetKeys(0, 0, 0);
    m_pPlayerPed->ExitCurrentVehicle();
}

// 0x00015f10
void CRemotePlayer::StateChange(BYTE newState, BYTE oldState)
{
    if (newState != 19 || oldState != 17)
        return;
    CPlayerPed* ped = pGame->FindPlayerPed();
    if (!ped || !ped->IsInVehicle() || ped->IsAPassenger())
        return;
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    WORD id = vehicles->FindIDFromGtaPtr(ped->GetGtaVehicle());
    if (id != m_VehicleID)
        return;
    MATRIX4X4 matrix;
    ped->GetMatrix(&matrix);
    float z = matrix.pos.Z + 1.0f;
    ped->RemoveFromVehicleAndPutAt(matrix.pos.X, matrix.pos.Y, z);
    pGame->DisplayGameText("~r~Car Jacked~w~!", 1000, 5);
}

// 0x00015fd0
int CRemotePlayer::GetStatus()
{
    if (!m_pPlayerPed || !m_pPlayerPed->DoesExist() || m_pPlayerPed->GetVehicleTransitionTaskState() || m_pPlayerPed->HasTaskType704())
        return 0;
    return (int)m_dwStatus;
}

// 0x00016010
void CRemotePlayer::StoreBulletSyncData(const void* data)
{
    CPlayerPed* ped = m_pPlayerPed;
    if (!ped || !ped->DoesExist())
        return;
    const BulletSyncData* sync = (const BulletSyncData*)data;
    PedBulletData bullet;
    memset(&bullet, 0, sizeof(bullet));
    bullet.origin.X = sync->vecOrigin.X;
    bullet.origin.Y = sync->vecOrigin.Y;
    bullet.origin.Z = sync->vecOrigin.Z;
    bullet.target.X = sync->vecTarget.X;
    bullet.target.Y = sync->vecTarget.Y;
    bullet.target.Z = sync->vecTarget.Z;
    bullet.offset.X = sync->vecOffset.X;
    bullet.offset.Y = sync->vecOffset.Y;
    bullet.offset.Z = sync->vecOffset.Z;
    BYTE type = sync->byteType;
    if (type)
    {
        if (bullet.offset.X > 300.0f || bullet.offset.X < -300.0f || bullet.offset.Y > 300.0f || bullet.offset.Y < -300.0f || bullet.offset.Z > 300.0f || bullet.offset.Z < -300.0f)
            return;
        if (type == 1)
        {
            CPlayerPool* players = pNetGame->GetPlayerPool();
            if (players)
            {
                WORD player = sync->wTargetId;
                if (player == players->GetLocalPlayerID())
                    bullet.entity = pGame->FindPlayerPed()->m_pPed;
                else
                {
                    if (player == m_PlayerID)
                        return;
                    if (players->GetSlotState(player))
                    {
                        CPlayerPed* target = players->GetAt(player)->m_pPlayerPed;
                        if (target)
                            bullet.entity = target->m_pPed;
                    }
                }
            }
        }
        else if (type == 2)
        {
            CVehiclePool* vehicles = pNetGame->GetVehiclePool();
            if (vehicles)
            {
                WORD vehicle = sync->wTargetId;
                if (vehicles->GetSlotState(vehicle))
                    bullet.entity = vehicles->GetAt(vehicle)->m_pVehicle;
            }
        }
    }
    if (m_pPlayerPed->DoesExist())
    {
        BYTE weapon = sync->byteWeapon;
        if (m_pPlayerPed->GetCurrentWeapon() != weapon)
        {
            m_pPlayerPed->SetArmedWeapon(weapon, 1);
            weapon = sync->byteWeapon;
            if (m_pPlayerPed->GetCurrentWeapon() != weapon)
            {
                m_pPlayerPed->GiveWeapon(weapon, 9999);
                m_pPlayerPed->SetArmedWeapon(sync->byteWeapon, 1);
            }
        }
    }
    m_pPlayerPed->SetBulletData(&bullet);
    m_pPlayerPed->FireWeapon();
}

// 0x00016230
inline void CRemotePlayer::SetState(BYTE state)
{
    if (state != m_byteState)
    {
        StateChange(state, m_byteState);
        m_byteState = state;
    }
}

// 0x00016250
CRemotePlayer::CRemotePlayer()
{
    DWORD(WINAPI * tick)() = GetTickCount;
    m_VehicleID = 0;
    m_byteState = 0;
    m_PlayerID = 0xffff;
    m_pPlayerPed = 0;
    m_byteUpdateFromNetwork = 0;
    m_byteTeam = 0xff;
    m_bShowNameTag = 1;
    unknown00 = 0;
    m_dwJetpackState = 0;
    m_dwMarkerID = 0;
    m_byteSpecialAction = 0;
    m_bIsNPC = 0;
    m_dwScriptedAnimation = 0;
    m_dwLastHeadUpdate = tick();
    m_dwLastHeadTaskTick = tick();
    m_dwLastUpdateTick = tick();
    ResetAllSyncAttributes();
}

// 0x000162c0
CRemotePlayer::~CRemotePlayer()
{
    DWORD marker = m_dwMarkerID;
    if (marker)
    {
        pGame->DisableMarker(marker);
        m_dwMarkerID = 0;
    }
    CPlayerPed* ped = m_pPlayerPed;
    m_bMarkerEnabled = 0;
    if (ped)
    {
        pGame->RemovePed(ped);
        m_pPlayerPed = 0;
    }
}

// 0x00016310
void CRemotePlayer::Process()
{
    MATRIX4X4 matrix;
    if (m_pPlayerPed && m_byteState)
    {
        DWORD elapsed = GetTickCount() - m_dwLastUpdateTick;
        if (m_byteState == 17 && m_byteUpdateFromNetwork == 16 && !m_pPlayerPed->IsInVehicle())
        {
            if (!HasSurfingTarget())
            {
                UpdateOnfootTargetPosition(&m_ofSync.vecPos, &m_ofSync.vecMoveSpeed);
                UpdateOnFootPositionAndSpeed();
            }
            else
                UpdateOnfootTargetPosition(&m_ofSync.vecPos, &m_ofSync.vecMoveSpeed);
            if (m_pPlayerPed->DoesExist())
            {
                if (m_pPlayerPed->GetCurrentWeapon() != m_ofSync.byteCurrentWeapon)
                {
                    m_pPlayerPed->SetArmedWeapon(m_ofSync.byteCurrentWeapon, 0);
                    if (m_pPlayerPed->GetCurrentWeapon() != m_ofSync.byteCurrentWeapon)
                    {
                        m_pPlayerPed->GiveWeapon(m_ofSync.byteCurrentWeapon, 9999);
                        m_pPlayerPed->SetArmedWeapon(m_ofSync.byteCurrentWeapon, 0);
                    }
                }
            }
            if (*(BYTE*)&m_ofSync.wKeys & 0x80)
            {
                if (m_pPlayerPed->GetCurrentWeapon() == 34 || m_pPlayerPed->GetCurrentWeapon() == 35 || m_pPlayerPed->GetCurrentWeapon() == 36)
                    m_pPlayerPed->SetActionTrigger(12);
            }
            else if (m_pPlayerPed->GetActionTrigger() == 12)
                m_pPlayerPed->SetActionTrigger(1);
            DWORD animation = m_ofSync.dwAnimation;
            if (m_dwAppliedAnimation != animation)
            {
                if (animation)
                    m_pPlayerPed->ApplyPackedAnimation(animation);
                if (!m_ofSync.dwAnimation && m_dwAppliedAnimation == 0x1804067c)
                {
                    m_pPlayerPed->ApplyAnimation("VEND_EAT_P", "VENDING", 4.0f, 0, 0, 0, 0, -1);
                    m_ofSync.dwAnimation = 0xffffffff;
                }
                animation = m_ofSync.dwAnimation;
                m_dwAppliedAnimation = animation;
                m_dwScriptedAnimation = 0;
            }
            if (!m_dwScriptedAnimation && !animation && m_pPlayerPed->HasTaskType401())
                m_pPlayerPed->ApplyAnimation("crry_prtial", "CARRY", 4.0f, 0, 0, 0, 0, 0);
            m_pCurrentVehicle = 0;
            m_byteUpdateFromNetwork = 0;
        }
        else if (m_byteState == 19 && m_byteUpdateFromNetwork == 17 && m_pPlayerPed->IsInVehicle())
        {
            CVehicle* vehicle = m_pCurrentVehicle;
            if (!vehicle || !vehicle->DoesExist())
                return;
            GameQuaternion* rotation = &m_icSync.quatRotation;
            GameQuaternionNormalize(rotation);
            GameQuaternionToMatrixComponents(rotation, &matrix);
            matrix.pos = m_icSync.vecPos;
            if (m_pCurrentVehicle->GetModelIndex() != 538 && m_pCurrentVehicle->GetModelIndex() != 537 && m_pCurrentVehicle->GetModelIndex() != 449)
            {
                UpdateIncarTargetPosition(&matrix, &m_icSync.vecPos, &m_icSync.vecMoveSpeed);
                UpdateInCarMatrixAndSpeed();
            }
            else
            {
                DWORD speed = m_icSync.dwModelData;
                UpdateTrainDriverMatrixAndSpeed(&matrix, &m_icSync.vecMoveSpeed, *(float*)&speed);
            }
            if (m_pCurrentVehicle->GetModelIndex() == 520)
                m_pCurrentVehicle->SetHydraThrusters(m_icSync.dwModelData);
            if (m_pCurrentVehicle->GetVehicleSubtype() == 2 || m_pCurrentVehicle->GetVehicleSubtype() == 6)
            {
                DWORD speed = m_icSync.dwModelData;
                m_pCurrentVehicle->SetBikeLeanTarget(*(float*)&speed);
            }
            m_pCurrentVehicle->SetSirenOn(m_icSync.byteSirenOn);
            m_pCurrentVehicle->SetLandingGearState(m_icSync.byteLandingGearState);
            m_pCurrentVehicle->SetHealth(m_icSync.fCarHealth);
            WORD trailer = m_icSync.TrailerID;
            if (!trailer || trailer >= 2000)
            {
                if (m_pCurrentVehicle->GetTrailer())
                {
                    m_pCurrentVehicle->DetachTrailer();
                    m_pCurrentVehicle->SetTrailer(0);
                }
            }
            if (m_pPlayerPed->GetCurrentWeapon() != m_icSync.byteCurrentWeapon)
            {
                m_pPlayerPed->SetArmedWeapon(m_icSync.byteCurrentWeapon, 0);
                if (m_pPlayerPed->GetCurrentWeapon() != m_icSync.byteCurrentWeapon)
                {
                    m_pPlayerPed->GiveWeapon(m_icSync.byteCurrentWeapon, 9999);
                    m_pPlayerPed->SetArmedWeapon(m_icSync.byteCurrentWeapon, 0);
                }
            }
            m_byteUpdateFromNetwork = 0;
        }
        else if (m_byteState == 18 && m_byteUpdateFromNetwork == 18 && m_pPlayerPed->IsInVehicle())
        {
            CVehicle* vehicle = m_pCurrentVehicle;
            if (!vehicle || !vehicle->DoesExist())
                return;
            if (m_pPlayerPed->DoesExist())
            {
                if (m_pPlayerPed->GetCurrentWeapon() != m_psSync.byteCurrentWeapon)
                {
                    m_pPlayerPed->SetArmedWeapon(m_psSync.byteCurrentWeapon, 0);
                    if (m_pPlayerPed->GetCurrentWeapon() != m_psSync.byteCurrentWeapon)
                    {
                        m_pPlayerPed->GiveWeapon(m_psSync.byteCurrentWeapon, 9999);
                        m_pPlayerPed->SetArmedWeapon(m_psSync.byteCurrentWeapon, 0);
                    }
                }
            }
            if (m_pPlayerPed->GetActionTrigger() == 50)
            {
                if (m_psSync.byteDriveBy && !m_pPlayerPed->IsDoingDriveby() && m_pPlayerPed->DoesExist() && m_pPlayerPed->StartPassengerDriveByMode())
                    m_bPassengerDriveByMode = 1;
                if (!m_psSync.byteDriveBy && m_pPlayerPed->IsDoingDriveby() && m_pPlayerPed->DoesExist())
                {
                    m_pPlayerPed->StopDriveby();
                    m_bPassengerDriveByMode = 0;
                }
            }
            if (m_psSync.byteCuffed && !m_pPlayerPed->IsCuffed())
                m_pPlayerPed->SetCuffed(1);
            else if (!m_psSync.byteCuffed && m_pPlayerPed->IsCuffed())
                m_pPlayerPed->SetCuffed(0);
            m_byteUpdateFromNetwork = 0;
        }
        if (m_byteState == 17 && !m_pPlayerPed->IsInVehicle())
        {
            UpdateOnfootRotation();
            ProcessHead();
            ProcessSpecialActions();
            m_bPassengerDriveByMode = 0;
            m_pPlayerPed->SetKeys(m_ofSync.wKeys, m_ofSync.lrAnalog, m_ofSync.udAnalog);
            if (HasSurfingTarget())
            {
                if (m_ofSync.SurfVehicleId < 2000)
                {
                    m_pPlayerPed->SetCollisionProcessed(FALSE);
                    m_pPlayerPed->SetCollisionFlag(FALSE);
                }
            }
            else if (m_byteSpecialAction == 3)
            {
                m_pPlayerPed->SetCollisionProcessed(FALSE);
                m_pPlayerPed->SetCollisionFlag(FALSE);
            }
            else
            {
                m_pPlayerPed->SetCollisionProcessed(TRUE);
                m_pPlayerPed->SetCollisionFlag(TRUE);
            }
            if (m_ofSync.vecMoveSpeed.X == 0 && m_ofSync.vecMoveSpeed.Y == 0 && m_ofSync.vecMoveSpeed.Z == 0)
            {
                m_pPlayerPed->SetMoveSpeedVector(m_ofSync.vecMoveSpeed);
                if (m_dwStatus != 2 && (int)elapsed >= 3000)
                    m_dwStatus = 2;
            }
            else if (m_dwStatus != 2 && (int)elapsed >= 1500)
                m_dwStatus = 2;
            if (GetTickCount() - m_dwLastUpdateTick > 3000)
            {
                VECTOR zero = {0, 0, 0};
                m_ofSync.lrAnalog = 0;
                m_ofSync.udAnalog = 0;
                m_pPlayerPed->SetMoveSpeedVector(zero);
                MATRIX4X4 pedMatrix;
                m_pPlayerPed->GetMatrix(&pedMatrix);
                pedMatrix.pos.X = m_ofSync.vecPos.X;
                pedMatrix.pos.Y = m_ofSync.vecPos.Y;
                pedMatrix.pos.Z = m_ofSync.vecPos.Z;
                m_pPlayerPed->SetMatrix(pedMatrix);
            }
        }
        else if (m_byteState == 19 && m_pPlayerPed->IsInVehicle())
        {
            if (m_pCurrentVehicle && m_pCurrentVehicle->GetModelIndex() != 538 && m_pCurrentVehicle->GetModelIndex() != 537 && m_pCurrentVehicle->GetModelIndex() != 449)
                UpdateIncarRotation();
            m_bPassengerDriveByMode = 0;
            m_pPlayerPed->DestroyParachute();
            if (m_pCurrentVehicle && m_pCurrentVehicle->IsRCVehicle())
                m_pPlayerPed->Remove();
            if (m_bIsNPC && m_icSync.vecMoveSpeed.X == 0 && m_icSync.vecMoveSpeed.Y == 0 && m_icSync.vecMoveSpeed.Z == 0 && m_pCurrentVehicle)
                m_pCurrentVehicle->SetMoveSpeedVector(m_icSync.vecMoveSpeed);
            m_pPlayerPed->SetKeys(m_icSync.wKeys, m_icSync.lrAnalog, m_icSync.udAnalog);
            m_pPlayerPed->ProcessVehicleHorn();
            if (m_icSync.vecMoveSpeed.X == 0 && m_icSync.vecMoveSpeed.Y == 0 && m_icSync.vecMoveSpeed.Z == 0)
            {
                if (m_dwStatus != 2 && (int)elapsed > 3000)
                    m_dwStatus = 2;
            }
            else if (m_dwStatus != 2 && (int)elapsed > 1500)
                m_dwStatus = 2;
            ProcessHead();
        }
        else if (m_byteState == 18 && m_pPlayerPed->IsInVehicle())
        {
            m_pPlayerPed->DestroyParachute();
            m_pPlayerPed->SetKeys(m_psSync.wKeys, 0, 0);
            if (m_dwStatus != 2 && (int)elapsed >= 3000)
                m_dwStatus = 2;
            ProcessHead();
        }
        else
        {
            VECTOR zero = {0, 0, 0};
            m_pPlayerPed->SetMoveSpeedVector(zero);
            m_pPlayerPed->SetKeys(0, 0, 0);
            m_bPassengerDriveByMode = 0;
        }
        if (m_byteState != 32)
            m_pPlayerPed->SetHealth(1000.0f);
        if (m_dwStatus == 2 && (int)elapsed < 1500)
            m_dwStatus = 0;
    }
    else if (m_pPlayerPed)
    {
        ResetAllSyncAttributes();
        pGame->RemovePed(m_pPlayerPed);
        m_pPlayerPed = 0;
    }
}

// 0x00016c50
BOOL CRemotePlayer::Spawn(BYTE team, int model, int customModel, const VECTOR* position, float rotation, DWORD color, BYTE fightingStyle)
{
    (void)team;
    if (!pGame->IsGameLoaded())
        return FALSE;
    CPlayerPed* ped = m_pPlayerPed;
    if (ped)
    {
        pGame->RemovePed(ped);
        m_pPlayerPed = 0;
    }
    ped = pGame->NewPlayer(model, position->X, position->Y, position->Z, rotation, 1, (BOOL)m_bIsNPC);
    if (ped)
    {
        if (color)
            SetRadarColor(m_PlayerID, color);
        DWORD marker = m_dwMarkerID;
        if (marker)
        {
            pGame->DisableMarker(marker);
            m_dwMarkerID = 0;
        }
        if (pNetGame->m_pSettings->m_iPlayerMarkersMode)
            ped->ShowMarker(m_PlayerID);
        m_pPlayerPed = ped;
        m_fReportedHealth = 100.0f;
        ped->SetKeys(0, 0, 0);
        if (fightingStyle != 4)
            ped->SetFightingStyle(fightingStyle);
        if (m_byteState != 33)
            m_byteState = 33;
        return TRUE;
    }
    if (m_byteState)
        m_byteState = 0;
    return FALSE;
}

// 0x00016da0
void CRemotePlayer::StoreOnFootFullSyncData(const void* data, DWORD timestamp)
{
    const ONFOOT_SYNC_DATA* sync = (const ONFOOT_SYNC_DATA*)data;
    m_pCurrentVehicle = 0;
    if (timestamp && (int)(timestamp - m_dwLastNetworkTimestamp) < 0)
        return;
    m_dwLastNetworkTimestamp = timestamp;
    memcpy(&m_ofSync, sync, sizeof(ONFOOT_SYNC_DATA));
    m_fReportedHealth = (float)sync->byteHealth;
    m_fReportedArmour = (float)sync->byteArmour;
    m_byteUpdateFromNetwork = 16;
    m_dwLastUpdateTick = GetTickCount();
    m_byteSpecialAction = sync->byteSpecialAction;
    if (m_ofSync.dwAnimation & 0x80000000)
        m_ofSync.dwAnimation = 0;
    CPlayerPed* ped = m_pPlayerPed;
    if (ped && ped->IsInVehicle() && m_byteSpecialAction != 3 && m_byteSpecialAction != 4 && !m_pPlayerPed->HasTaskType704())
        OnExitVehicle();
    if (m_byteState != 17)
        m_byteState = 17;
}

// 0x00016e70
void CRemotePlayer::StoreInCarFullSyncData(const void* data, DWORD timestamp)
{
    const INCAR_SYNC_DATA* sync = (const INCAR_SYNC_DATA*)data;
    if (timestamp && (int)(timestamp - m_dwLastNetworkTimestamp) < 0)
        return;
    m_dwLastNetworkTimestamp = timestamp;
    memcpy(&m_icSync, sync, sizeof(INCAR_SYNC_DATA));
    m_VehicleID = sync->VehicleID;
    m_pCurrentVehicle = pNetGame->GetVehiclePool()->GetAt(m_VehicleID);
    m_byteSeatID = 0;
    m_fReportedHealth = (float)sync->bytePlayerHealth;
    m_fReportedArmour = (float)sync->bytePlayerArmour;
    m_byteUpdateFromNetwork = 17;
    m_dwLastUpdateTick = GetTickCount();
    m_byteSpecialAction = 0;
    CPlayerPed* ped = m_pPlayerPed;
    if (ped && !ped->IsInVehicle())
        OnEnterVehicle();
    SetState(19);
}

// 0x00016f60
void CRemotePlayer::StorePassengerFullSyncData(const void* data)
{
    const PASSENGER_SYNC_DATA* sync = (const PASSENGER_SYNC_DATA*)data;
    memcpy(&m_psSync, sync, sizeof(PASSENGER_SYNC_DATA));
    m_VehicleID = sync->VehicleID;
    m_byteSeatID = sync->byteSeatFlags;
    m_pCurrentVehicle = pNetGame->GetVehiclePool()->GetAt(m_VehicleID);
    m_fReportedHealth = (float)sync->bytePlayerHealth;
    m_fReportedArmour = (float)sync->bytePlayerArmour;
    m_byteUpdateFromNetwork = 18;
    m_dwLastUpdateTick = GetTickCount();
    m_byteSpecialAction = 0;
    CPlayerPed* ped = m_pPlayerPed;
    if (ped && !ped->IsInVehicle())
        OnEnterVehicle();
    if (m_byteState != 18)
        m_byteState = 18;
}

// 0x00017040
void CRemotePlayer::Remove()
{
    if (m_pPlayerPed)
    {
        ResetAllSyncAttributes();
        pGame->RemovePed(m_pPlayerPed);
        m_pPlayerPed = 0;
    }
    m_byteState = 0;
    m_bShowNameTag = 1;
}

// 0x00017080
void CRemotePlayer::HandleDeath()
{
    if (m_pPlayerPed)
    {
        m_pPlayerPed->SetKeys(0, 0, 0);
        m_pPlayerPed->SetDead();
    }
    if (m_byteState != 32)
        m_byteState = 32;
    ResetAllSyncAttributes();
}

// 0x00017120
void CRemotePlayer::Say(char* text)
{
    CPlayerPool* players = pNetGame->GetPlayerPool();
    WORD id = m_PlayerID;
    pChatWindow->AddChatMessage(players->GetPlayerName(id), (TranslateColorCodeToRGBA(id) >> 8) | 0xff000000, text);
}

