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
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <string.h>

#include <static_assert.h>

// 0x00117840
const SCRIPT_COMMAND g_localTrainCameraCommand = {0x158, "iii"};
// 0x00117854
const SCRIPT_COMMAND camera_on_actor = {0x159, "iii"};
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
DWORD g_localSendMultiplier = 2;
// 0x001569a8
VECTOR g_localSurfPedTurnSpeed = {0};
// 0x001569b8
MATRIX4X4 g_localSurfPedMatrix = {0};
// 0x001569f8
VECTOR g_localSurfEntitySpeed = {0};
// 0x00156a08
MATRIX4X4 g_localSurfInverseMatrix = {0};
// 0x00156a48
VECTOR g_localSurfPedSpeed = {0};
// 0x00156a58
MATRIX4X4 g_localSurfEntityMatrix = {0};
// 0x00156a98
VECTOR g_localSurfUnusedVector = {0};
// 0x00156aa4
VECTOR g_localSurfEntityTurnSpeed = {0};
// 0x00156ab0
DWORD g_netStatsShotCompMode = 0;
// 0x00156ab4
DWORD g_unused156AB4 = 0;
// 0x00156ab8
DWORD g_unused156AB8 = 0;
// 0x00156abc
DWORD g_unused156ABC = 0;

// 0x00004af0
CLocalPlayer::CLocalPlayer()
{
    m_dwLastSpawnSelectionTick = GetTickCount();
    m_dwHeadUpdateTick = GetTickCount();
    m_dwHeadTaskTick = GetTickCount();
    m_bInRCMode = 0;
    m_bSurfingMode = 0;
    m_dwSurfingTick = GetTickCount();
    m_dwSurfState2fa = 0;
    m_pPlayerPed = pGame->FindPlayerPed();
    m_bIsActive = 0;
    m_bIsWasted = 0;
    unknown131 = 0;
    m_iDisplayZoneTick = 0;
    m_dwLastSendTick = GetTickCount();
    m_dwLastSendSpecTick = GetTickCount();
    m_dwLastChangedDataTick = GetTickCount();
    m_dwLastAimSendTick = m_dwLastSendTick;
    m_dwLastStatsUpdateTick = m_dwLastSendTick;
    m_bIsSpectating = 0;
    m_byteSpectateType = 0;
    m_SpectateID = 0xffffffff;
    m_dwFlag30a = 0;
    ResetAllSyncAttributes();
    BYTE i;
    for (i = 0; i < 13; i++)
    {
        m_byteLastWeapon[i] = 0;
        m_dwLastAmmo[i] = 0;
    }
    m_byteTeam = 0xff;
}

// 0x00002ec0
void CLocalPlayer::ResetAllSyncAttributes()
{
    m_bHasSpawnInfo = 0;
    m_bWantsAnotherClass = 0;
    m_bWaitingForSpawnRequestReply = 0;
    *(DWORD*)&m_iSelectedClass = 0;
    m_byteCurInterior = 0;
    m_LastVehicle = 0xffff;
    m_bInRCMode = 0;
    m_DamageVehicle = 0xffff;
    m_wCameraTargets[0] = 0xffff;
    m_wCameraTargets[1] = 0xffff;
    m_wCameraTargets[2] = 0xffff;
    memset(&m_vecHeadDirection, 0, 12);
    memset(&m_aimSync, 0, 31);
    memset(&m_trSync, 0, 54);
    memset(&m_ofSync, 0, 68);
    memset(&m_icSync, 0, 63);
    DWORD(WINAPI * tick)() = GetTickCount;
    memset(&m_psSync, 0, 24);
    m_dwAnimation = 0;
    m_dwAnimationSent = 0;
    m_wAimedPlayer = 0xffff;
    m_wAimedActor = 0xffff;
    m_dwWeaponsUpdateTick = tick();
    m_byteCurrentWeapon = 0;
    DWORD last = tick();
    m_pSurfingEntity = 0;
    m_bSurfingLocked = 0;
    m_dwCameraTargetTick = last;
}

// 0x00002fd0
void CLocalPlayer::ProcessHead()
{
    CPlayerPed* ped = m_pPlayerPed;
    if (!ped)
        return;
    if (pGame && !pGame->DoesHeadMoves())
        return;
    if (ped->GetStuff())
        return;
    CObjectEdit* edit = g_deviceObjectEdit;
    if (edit && edit->IsAvailable() && edit->IsEditing())
        return;
    MATRIX4X4 matrix;
    m_pPlayerPed->GetMatrix(&matrix);
    DWORD now = GetTickCount();
    if (now - m_dwHeadUpdateTick > 1000)
    {
        CAMERA_AIM* aim = GameGetInternalAim();
        VECTOR lookAt;
        lookAt.X = aim->front.x * 20.0f + matrix.pos.X;
        lookAt.Y = aim->front.y * 20.0f + matrix.pos.Y;
        lookAt.Z = aim->front.z * 20.0f + matrix.pos.Z;
        m_dwHeadUpdateTick = now;
        m_vecHeadDirection.X = lookAt.X - matrix.pos.X;
        m_vecHeadDirection.Y = lookAt.Y - matrix.pos.Y;
        m_vecHeadDirection.Z = lookAt.Z - matrix.pos.Z;
    }
    if (now - m_dwHeadTaskTick > 200)
    {
        VECTOR target;
        target.X = matrix.pos.X + m_vecHeadDirection.X;
        target.Y = matrix.pos.Y + m_vecHeadDirection.Y;
        target.Z = matrix.pos.Z + m_vecHeadDirection.Z;
        m_pPlayerPed->ApplyCommandTask("FollowPedSA", 0, 2000, -1, &target, 0, 0.1f, 500, 3, 0);
        m_dwHeadTaskTick = now;
    }
}

// 0x00003110
void CLocalPlayer::ApplySpecialAction(BYTE action)
{
    switch (action)
    {
        case 0:
            if (GetPlayerPed()->IsDancing())
                GetPlayerPed()->StopDancing();
            if (GetPlayerPed()->IsCellphoneEnabled())
                GetPlayerPed()->ToggleCellphone(FALSE);
            if (GetPlayerPed()->IsPissing())
                GetPlayerPed()->StopPissing();
            if (GetPlayerPed()->GetStuff())
                GetPlayerPed()->DropStuff();
            if (GetPlayerPed()->IsInJetpackMode())
                GetPlayerPed()->StopJetpack();
            if (GetPlayerPed()->IsCuffed())
                GetPlayerPed()->SetCuffed(0);
            if (GetPlayerPed()->IsCarrying())
                GetPlayerPed()->SetCarrying(0);
            break;
        case 2:
            if (!GetPlayerPed()->IsInJetpackMode())
                GetPlayerPed()->StartJetpack();
            break;
        case 5:
            GetPlayerPed()->StartDancing(0);
            break;
        case 6:
            GetPlayerPed()->StartDancing(1);
            break;
        case 7:
            GetPlayerPed()->StartDancing(2);
            break;
        case 8:
            GetPlayerPed()->StartDancing(3);
            break;
        case 10:
            GetPlayerPed()->HandsUp();
            break;
        case 11:
            if (!GetPlayerPed()->IsInVehicle())
                GetPlayerPed()->ToggleCellphone(TRUE);
            break;
        case 13:
            if (GetPlayerPed()->IsCellphoneEnabled())
                GetPlayerPed()->ToggleCellphone(FALSE);
            break;
        case 68:
            if (!GetPlayerPed()->IsInVehicle())
                GetPlayerPed()->StartPissing();
            break;
        case 20:
            if (!GetPlayerPed()->IsInVehicle())
                GetPlayerPed()->GiveStuff(1);
            break;
        case 22:
            if (!GetPlayerPed()->IsInVehicle())
                GetPlayerPed()->GiveStuff(2);
            break;
        case 23:
            if (!GetPlayerPed()->IsInVehicle())
                GetPlayerPed()->GiveStuff(3);
            break;
        case 21:
            if (!GetPlayerPed()->IsInVehicle())
                GetPlayerPed()->GiveStuff(4);
            break;
        case 24:
            if (!GetPlayerPed()->IsCuffed())
                GetPlayerPed()->SetCuffed(1);
            break;
        case 25:
            if (!GetPlayerPed()->IsCarrying())
                GetPlayerPed()->SetCarrying(1);
            break;
    }
}

// 0x00003390
BYTE CLocalPlayer::GetSpecialAction()
{
    if (GetPlayerPed()->IsInJetpackMode())
        return 2;
    if (GetPlayerPed()->IsDancing())
    {
        switch (GetPlayerPed()->m_iDanceStyle)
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
    if (GetPlayerPed()->HasHandsUp())
        return 10;
    if (GetPlayerPed()->IsCellphoneEnabled())
        return 11;
    if (GetPlayerPed()->IsPissing())
        return 68;
    if (GetPlayerPed()->IsDucking())
        return 1;
    if (GetPlayerPed()->GetVehicleTransitionTaskState())
        return 3;
    if (GetPlayerPed()->HasTaskType704())
        return 4;
    if (GetPlayerPed()->GetStuff())
    {
        if (GetPlayerPed()->GetStuff() == 1)
            return 20;
        if (GetPlayerPed()->GetStuff() == 2)
            return 22;
        if (GetPlayerPed()->GetStuff() == 3)
            return 23;
        if (GetPlayerPed()->GetStuff() == 4)
            return 21;
    }
    if (GetPlayerPed()->IsCuffed())
        return 24;
    if (GetPlayerPed()->IsCarrying())
        return 25;
    return 0;
}
// 0x000034b0
void CLocalPlayer::ApplySurfingPhysics()
{
    if (!m_pSurfingEntity)
        return;
    m_pSurfingEntity->GetMatrix(&g_localSurfEntityMatrix);
    m_pPlayerPed->GetMatrix(&g_localSurfPedMatrix);
    m_pSurfingEntity->GetMoveSpeedVector(&g_localSurfEntitySpeed);
    m_pSurfingEntity->GetTurnSpeedVector(&g_localSurfEntityTurnSpeed);
    WORD leftRight, upDown;
    m_pPlayerPed->GetKeys(&leftRight, &upDown);
    GameGetInternalKeys();
    if (m_bSurfingLocked && !leftRight && !upDown && !m_pPlayerPed->HasTaskType211())
    {
        GameTransformPoint(&g_localSurfPedMatrix.pos, &g_localSurfEntityMatrix, &m_vecLockedSurfingOffsets);
        m_pPlayerPed->ApplyMatrix(g_localSurfPedMatrix);
        m_pPlayerPed->GetMoveSpeedVector(&g_localSurfPedSpeed);
        g_localSurfPedSpeed.X = g_localSurfEntitySpeed.X;
        g_localSurfPedSpeed.Y = g_localSurfEntitySpeed.Y;
        m_pPlayerPed->SetMoveSpeedVector(g_localSurfPedSpeed);
        m_pPlayerPed->GetTurnSpeedVector(&g_localSurfPedTurnSpeed);
        g_localSurfPedTurnSpeed.Z = g_localSurfEntityTurnSpeed.Z;
        m_pPlayerPed->SetTurnSpeedVector(g_localSurfPedTurnSpeed);
    }
    else
    {
        GameInvertRwMatrix(&g_localSurfInverseMatrix, &g_localSurfEntityMatrix);
        GameTransformPoint(&m_vecLockedSurfingOffsets, &g_localSurfInverseMatrix, &g_localSurfPedMatrix.pos);
    }
}

// 0x00003630
__declspec(noinline) void CLocalPlayer::SetSurfingEntity(CEntity* entity, DWORD locked)
{
    m_pSurfingEntity = entity;
    m_bSurfingLocked = locked;
}

// 0x00003650
void CLocalPlayer::UpdateSurfing()
{
    void* floor = m_pPlayerPed->GetFloor();
    WORD vehicleId = 0xffff, objectId = 0xffff;
    int mode = 0;
    CNetGamePools* pools = pNetGame->m_pPools;
    CVehiclePool* vehicles = pools->m_pVehiclePool;
    CObjectPool* objects = pools->m_pObjectPool;
    if (floor)
    {
        vehicleId = vehicles->FindIDFromGtaPtr(floor);
        if (vehicleId && vehicleId != 0xffff)
        {
            if (vehicleId < 2000 && vehicles->m_bVehicleSlotState[vehicleId])
            {
                CVehicle* vehicle = vehicles->m_pVehicles[vehicleId];
                if (vehicle && (vehicle->HasADriver() || vehicle->GetModelIndex() == 569 || vehicle->GetModelIndex() == 570))
                {
                    if (vehicle->GetDistanceFromLocalPlayerPed() < 30.0f)
                        mode = 1;
                }
            }
        }
        else
        {
            objectId = objects->FindIDFromGtaPtr(floor);
            if (objectId && objectId != 0xffff)
            {
                CObject* object = objects->GetAt(objectId);
                if (object && object->IsMoving())
                    mode = 2;
            }
        }
    }
    if (m_pPlayerPed->HasTaskType208() || m_pPlayerPed->HasTaskType704() || m_pPlayerPed->GetVehicleTransitionTaskState())
    {
        m_dwSurfState2fa = 0;
        m_pSurfingEntity = 0;
        m_bSurfingLocked = 0;
        return;
    }
    if (!mode)
    {
        if (!m_bSurfingMode)
        {
            m_dwSurfState2fa = 0;
            m_pSurfingEntity = 0;
            m_bSurfingLocked = 0;
            return;
        }
        if (m_bSurfingMode == 1 && GetTickCount() - m_dwSurfingTick >= 2000)
        {
            m_bSurfingMode = 0;
            m_vecLockedSurfingOffsets.X = 0.0f;
            m_vecLockedSurfingOffsets.Y = 0.0f;
            m_vecLockedSurfingOffsets.Z = 0.0f;
            m_SurfingID = 0xffff;
            m_pSurfingEntity = 0;
            m_bSurfingLocked = 0;
            m_dwSurfState2fa = 0;
        }
        if (m_bSurfingMode == 1 && GetTickCount() - m_dwSurfingTick < 2000)
        {
            WORD id = m_SurfingID;
            CEntity* entity = id < 2000 ? (CEntity*)vehicles->GetAt(id) : objects->GetAt((WORD)(id - 2000));
            if (entity)
            {
                m_pSurfingEntity = entity;
                m_bSurfingLocked = 1;
            }
            m_dwSurfState2fa = 1;
            return;
        }
    }
    else
    {
        if (mode == 1)
        {
            m_SurfingID = vehicleId;
            m_dwSurfingTick = GetTickCount();
            CEntity* entity = vehicles->GetAt(m_SurfingID);
            if (!m_bSurfingMode)
            {
                m_pSurfingEntity = entity;
                m_bSurfingLocked = 0;
                ApplySurfingPhysics();
            }
            m_pSurfingEntity = entity;
            m_bSurfingMode = 1;
            m_bSurfingLocked = 1;
        }
        else if (mode == 2)
        {
            m_SurfingID = (WORD)(objectId + 2000);
            m_dwSurfingTick = GetTickCount();
            CEntity* entity = objects->GetAt((WORD)(m_SurfingID - 2000));
            if (entity)
            {
                if (!m_bSurfingMode)
                {
                    m_pSurfingEntity = entity;
                    m_bSurfingLocked = 0;
                    ApplySurfingPhysics();
                }
                m_pSurfingEntity = entity;
                m_bSurfingMode = 1;
                m_bSurfingLocked = 1;
            }
        }
    }
    if (mode)
    {
        m_dwSurfState2fa = 2;
        return;
    }
    m_dwSurfState2fa = 0xffffffff;
}

// 0x00003970
inline DWORD CLocalPlayer::HasDataChanged(const void* previous, const void* current, DWORD length)
{
    DWORD changed = 0;
    if (GetTickCount() - m_dwLastChangedDataTick > 500 || memcmp(previous, current, length))
    {
        m_dwLastChangedDataTick = GetTickCount();
        changed = 1;
    }
    return changed;
}

// 0x000039c0
DWORD CLocalPlayer::GetOptimumInCarSendRate()
{
    if (m_pPlayerPed)
    {
        if (pNetGame->IsLanMode())
            return 15;
        return pGame->CountUsedPlayerSlots() + g_localInCarSendRate;
    }
    return 1000;
}

// 0x00003a00
DWORD CLocalPlayer::GetOptimumOnFootSendRate()
{
    if (m_pPlayerPed)
    {
        if (pNetGame->IsLanMode())
            return 15;
        return pGame->CountUsedPlayerSlots() + g_localOnFootSendRate;
    }
    return 1000;
}

// 0x00003a40
DWORD CLocalPlayer::GetSendRate()
{
    if (m_pPlayerPed)
    {
        if (m_pPlayerPed->IsInVehicle())
            return GetOptimumInCarSendRate();
        return GetOptimumOnFootSendRate();
    }
    return 1000;
}

// 0x00003a70
void CLocalPlayer::SendSpawnRequest()
{
    RakNet::BitStream stream;
    pNetGame->m_pRakClient->RPC(RPC_RequestSpawn, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00003af0
void CLocalPlayer::SetSpawnInfo(const void* info)
{
    memcpy(&m_SpawnInfo, info, sizeof(PLAYER_SPAWN_INFO));
    m_bHasSpawnInfo = 1;
}

// 0x00003b20
BOOL CLocalPlayer::Spawn()
{
    if (!m_bHasSpawnInfo)
        return FALSE;
    if (m_dwFlag30a == 1)
    {
        m_dwFlag30a = 0;
        if (g_renderSecondDialog)
            g_renderSecondDialog->SetVisible(false);
        pGame->SetCursorMode(0, FALSE);
    }
    CCamera* camera = pGame->m_pGameCamera;
    camera->Detach();
    camera->Restore();
    pGame->DisplayHud(TRUE);
    m_pPlayerPed->TogglePlayerControllable(TRUE);
    if (!g_localSkipInitialState)
        m_pPlayerPed->SetInitialState();
    else
        g_localSkipInitialState = 0;
    pGame->RefreshStreamingAt(m_SpawnInfo.vecPos.X, m_SpawnInfo.vecPos.Y);
    if (m_pPlayerPed->IsCuffed())
        m_pPlayerPed->SetCuffed(0);
    m_pPlayerPed->RestartIfWastedAt(&m_SpawnInfo.vecPos, m_SpawnInfo.fRotation);
    if (g_customModels && m_SpawnInfo.iCustomModel > 20000)
    {
        if (GameIsPedModel(m_SpawnInfo.iCustomModel))
            m_pPlayerPed->SetModelIndex(m_SpawnInfo.iCustomModel);
        else if (g_customModels->DoesExist(m_SpawnInfo.iCustomModel))
            m_pPlayerPed->SetModelIndex(m_SpawnInfo.iCustomModel);
        else
            m_pPlayerPed->SetModelIndex(0);
    }
    else
        m_pPlayerPed->SetModelIndex(m_SpawnInfo.iSkin);
    m_pPlayerPed->ClearAllWeapons();
    m_pPlayerPed->ResetDamageEntity();
    ApplySpecialAction(0);
    int weapon = m_SpawnInfo.iSpawnWeapons[2];
    m_bSurfingMode = 0;
    *(DWORD*)&m_vecLockedSurfingOffsets = 0;
    *(DWORD*)&m_vecLockedSurfingOffsets.Y = 0;
    *(DWORD*)&m_vecLockedSurfingOffsets.Z = 0;
    m_SurfingID = 0xffff;
    m_pSurfingEntity = 0;
    m_bSurfingLocked = 0;
    if (weapon != -1)
        m_pPlayerPed->GiveWeapon(weapon, m_SpawnInfo.iSpawnWeaponsAmmo[2]);
    weapon = m_SpawnInfo.iSpawnWeapons[1];
    if (weapon != -1)
        m_pPlayerPed->GiveWeapon(weapon, m_SpawnInfo.iSpawnWeaponsAmmo[1]);
    weapon = m_SpawnInfo.iSpawnWeapons[0];
    if (weapon != -1)
        m_pPlayerPed->GiveWeapon(weapon, m_SpawnInfo.iSpawnWeaponsAmmo[0]);
    pGame->DisableTrainTraffic();
    UnFuck((void*)0x50ac20, 3);
    // GTA SA virtual addresses: native three-byte permanent RET8 patch.
    *(BYTE*)0x50ac20 = 0xc2;
    *(BYTE*)0x50ac21 = 8;
    *(BYTE*)0x50ac22 = 0;
    m_pPlayerPed->TeleportTo(m_SpawnInfo.vecPos.X, m_SpawnInfo.vecPos.Y, m_SpawnInfo.vecPos.Z + 0.5f);
    m_pPlayerPed->SetTargetRotation(m_SpawnInfo.fRotation);
    m_bIsWasted = 0;
    m_bIsActive = 1;
    m_bWaitingForSpawnRequestReply = 0;
    RakNet::BitStream stream;
    pNetGame->m_pRakClient->RPC(RPC_Spawn, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    m_iDisplayZoneTick = GetTickCount() + 1000;
    return TRUE;
}

// 0x00003de0
void CLocalPlayer::SetPlayerColor(DWORD color)
{
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    SetRadarColor(pool->m_wLocalPlayerID, color);
}

// 0x00003e00
DWORD CLocalPlayer::GetPlayerColorAsRGBA()
{
    return TranslateColorCodeToRGBA(pNetGame->GetPlayerPool()->GetLocalPlayerID());
}

// 0x00003e20
DWORD CLocalPlayer::GetPlayerColorAsARGB()
{
    CPlayerPool* players = pNetGame->GetPlayerPool();
    WORD player = players->GetLocalPlayerID();
    DWORD color = TranslateColorCodeToRGBA(player);
    return (color >> 8) | 0xff000000;
}

// 0x00003e40
void CLocalPlayer::ProcessOnFootWorldBounds()
{
    if (pGame->GetActiveInterior())
        return;
    CNetGameSettings* settings = pNetGame->m_pSettings;
    if (m_pPlayerPed->EnforceWorldBoundries(settings->m_WorldBounds[0], settings->m_WorldBounds[1], settings->m_WorldBounds[2], settings->m_WorldBounds[3]))
    {
        m_pPlayerPed->SetArmedWeapon(0, 0);
        pGame->DisplayGameText("Stay within the ~r~world boundries", 1000, 5);
    }
}

// 0x00003ea0
void CLocalPlayer::ProcessInCarWorldBounds()
{
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    WORD id = vehicles->FindIDFromGtaPtr(m_pPlayerPed->GetGtaVehicle());
    if (pGame->GetActiveInterior() || id == 0xffff || id >= 2000 || !vehicles->m_bVehicleSlotState[id])
        return;
    CVehicle* vehicle = vehicles->m_pVehicles[id];
    if (!vehicle)
        return;
    CNetGameSettings* settings = pNetGame->m_pSettings;
    if (vehicle->EnforceWorldBoundries(settings->m_WorldBounds[0], settings->m_WorldBounds[1], settings->m_WorldBounds[2], settings->m_WorldBounds[3]))
        pGame->DisplayGameText("Stay within the ~r~world boundries", 1000, 5);
}

// 0x00003f40
void CLocalPlayer::RequestSpawn()
{
    if (m_dwFlag30a)
    {
        SendSpawnRequest();
        m_bWaitingForSpawnRequestReply = 1;
    }
}

// 0x00003f60
void CLocalPlayer::HandleClassSelection()
{
    CPlayerPed* ped = m_pPlayerPed;
    m_bClearedToSpawn = 0;
    if (ped)
    {
        ped->SetInitialState();
        m_pPlayerPed->SetHealth(100.0f);
        m_pPlayerPed->TogglePlayerControllable(FALSE);
    }
    DWORD(WINAPI * tick)() = GetTickCount;
    m_dwInitialSelectionTick = tick();
    m_dwLastSpawnSelectionTick = tick();
}

// 0x00003fb0
void CLocalPlayer::HandleClassSelectionOutcome(BOOL outcome)
{
    if (outcome)
    {
        CPlayerPed* ped = m_pPlayerPed;
        if (ped)
        {
            ped->ClearAllWeapons();
            m_pPlayerPed->SetModelIndex(m_SpawnInfo.iSkin);
        }
        m_bClearedToSpawn = 1;
    }
}

// Does not use ECX or stack arguments.
// 0x00003ff0
DWORD GetCachedActivePlayerCount()
{
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    WORD id = 0;
    if (iCyclesUntilNextCount)
    {
        iCyclesUntilNextCount--;
        return iNumPlayersInRange;
    }
    iCyclesUntilNextCount = 30;
    iNumPlayersInRange = 0;
    if (pool)
    {
        int largest = pool->GetLargestId();
        while (id <= largest)
        {
            if (pool->GetSlotState(id) && pool->GetAt(id)->IsActive())
                iNumPlayersInRange++;
            id++;
        }
    }
    return iNumPlayersInRange;
}

// 0x00004080
void CLocalPlayer::ToggleSpectating(BOOL enabled)
{
    if (m_bIsSpectating && !m_bWantsAnotherClass && !enabled)
        Spawn();
    else if (m_bWantsAnotherClass && !enabled)
    {
        m_bIsActive = 0;
        m_bHasSpawnInfo = 0;
    }
    m_bIsSpectating = enabled;
    m_byteSpectateType = 0;
    m_bSpectateProcessed = 0;
    m_SpectateID = 0xffffffff;
}

// 0x000040f0
void CLocalPlayer::SpectateVehicle(WORD id)
{
    CVehiclePool* pool = pNetGame->GetVehiclePool();
    if (pool && id < 2000 && pool->m_bVehicleSlotState[id])
    {
        m_byteSpectateType = 2;
        m_SpectateID = id;
        m_bSpectateProcessed = 0;
    }
}

// 0x00004140
void CLocalPlayer::SpectatePlayer(WORD id)
{
    CPlayerPool* pool = pNetGame->GetPlayerPool();
    if (!pool || !pool->GetSlotState(id))
        return;
    CRemotePlayer* remote = pool->GetAt(id);
    BYTE state = remote->m_byteState;
    if (state && pool->GetAt(id)->m_byteState != 32)
    {
        m_byteSpectateType = 1;
        m_SpectateID = id;
        m_bSpectateProcessed = 0;
    }
}

// 0x000041c0
DWORD CLocalPlayer::NeedsToSendOnfootData(WORD keys, WORD upDown, WORD leftRight)
{
    return keys != m_ofSync.wKeys || upDown != m_ofSync.udAnalog || leftRight != m_ofSync.lrAnalog ? 1 : 0;
}

// 0x000041f0
DWORD CLocalPlayer::NeedsToSendIncarData(WORD keys, WORD upDown, WORD leftRight)
{
    return keys != m_icSync.wKeys || upDown != m_icSync.udAnalog || leftRight != m_icSync.lrAnalog ? 1 : 0;
}

// 0x00004230
BYTE CLocalPlayer::GetAimTargetOffset(WORD* id, VECTOR* offset)
{
    VECTOR hit;
    void* entity = m_pPlayerPed->GetCameraAimHit(&hit);
    BYTE kind = 0;
    WORD selected = 0xffff;
    if (!entity)
        return 0;
    CNetGamePools* pools = pNetGame->m_pPools;
    CObjectPool* objects = pools->m_pObjectPool;
    CPlayerPool* players = pools->m_pPlayerPool;
    CVehiclePool* vehicles = pools->m_pVehiclePool;
    WORD player = players->FindRemotePlayerIDFromGtaPtr(entity);
    if (player != 0xffff)
    {
        kind = 1;
        selected = player;
    }
    else
    {
        WORD vehicle = vehicles->FindIDFromGtaPtr(entity);
        if (vehicle != 0xffff)
        {
            kind = 2;
            selected = vehicle;
        }
        else
        {
            WORD object = objects->FindIDFromGtaPtr(entity);
            if (object != 0xffff)
            {
                kind = 3;
                selected = object;
            }
        }
    }
    if (selected == 0)
        return 0;
    offset->X = hit.X - ((ENTITY_TYPE*)entity)->mat->pos.X;
    offset->Y = hit.Y - ((ENTITY_TYPE*)entity)->mat->pos.Y;
    offset->Z = hit.Z - ((ENTITY_TYPE*)entity)->mat->pos.Z;
    *id = selected;
    return kind;
}

// 0x00004300
bool CLocalPlayer::GetCameraTarget(WORD* targets)
{
    CAMERA_AIM* aim = GameGetInternalAim();
    VECTOR origin, end;
    void* entity = 0;
    BYTE collision[0x34];
    origin.X = aim->front.x + aim->source.x;
    origin.Y = aim->front.y + aim->source.y;
    origin.Z = aim->front.z + aim->source.z;
    end.X = (float)(aim->front.x * 70.0f) + origin.X;
    end.Y = (float)(aim->front.y * 70.0f) + origin.Y;
    end.Z = (float)(aim->front.z * 70.0f) + origin.Z;
    targets[0] = 0xffff;
    targets[1] = 0xffff;
    targets[2] = 0xffff;
    targets[3] = 0xffff;
    end.X = (float)(aim->front.x * 70.0f) + aim->source.x;
    end.Y = (float)(aim->front.y * 70.0f) + aim->source.y;
    end.Z = (float)(aim->front.z * 70.0f) + aim->source.z;
    ProcessLineOfSight(&origin, &end, collision, &entity, 1, 0, 0, 0, 0, 0, 0, 0);
    if (entity)
        memcpy(&end, collision, sizeof(VECTOR));
    WORD id = pNetGame->GetObjectPool()->FindInRay(40.0f, &origin, &end);
    if (id != 0xffff)
        targets[0] = id;
    end.X = (float)(aim->front.x * 70.0f) + aim->source.x;
    end.Y = (float)(aim->front.y * 70.0f) + aim->source.y;
    end.Z = (float)(aim->front.z * 70.0f) + aim->source.z;
    ProcessLineOfSight(&origin, &end, collision, &entity, 1, 0, 0, 1, 0, 0, 0, 0);
    if (entity)
        memcpy(&end, collision, sizeof(VECTOR));
    id = pNetGame->GetVehiclePool()->FindInRay(40.0f, &origin, &end, 1.0f);
    if (id != 0xffff)
        targets[1] = id;
    end.X = (float)(aim->front.x * 70.0f) + aim->source.x;
    end.Y = (float)(aim->front.y * 70.0f) + aim->source.y;
    end.Z = (float)(aim->front.z * 70.0f) + aim->source.z;
    ProcessLineOfSight(&origin, &end, collision, &entity, 1, 1, 0, 1, 0, 0, 0, 0);
    if (entity)
        memcpy(&end, collision, sizeof(VECTOR));
    id = pNetGame->GetPlayerPool()->FindInRay(20.0f, &origin, &end, 0.75f);
    if (id != 0xffff)
        targets[2] = id;
    id = pNetGame->GetActorPool()->FindInRay(20.0f, &origin, &end, 0.75f);
    if (id != 0xffff)
        targets[3] = id;
    return true;
}

// 0x000045c0
void CLocalPlayer::UpdateCameraTarget()
{
    if (!pNetGame->m_byteUpdateCameraTarget)
    {
        m_wCameraTargets[0] = 0xffff;
        m_wCameraTargets[1] = 0xffff;
        m_wCameraTargets[2] = 0xffff;
        m_wCameraTargets[3] = 0xffff;
        return;
    }
    DWORD(WINAPI * tick)() = GetTickCount;
    if (tick() - m_dwCameraTargetTick <= 100)
        return;
    WORD targets[4];
    GetCameraTarget(targets);
    if (targets[0] != m_wCameraTargets[0] || targets[1] != m_wCameraTargets[1] || targets[2] != m_wCameraTargets[2] || targets[3] != m_wCameraTargets[3])
    {
        RakNet::BitStream stream;
        stream.Write((const char*)targets, 8);
        pNetGame->m_pRakClient->RPC(RPC_CameraTarget, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
        memcpy(m_wCameraTargets, targets, 8);
    }
    m_dwCameraTargetTick = tick();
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
    pLabel->Begin();
    if (m_wCameraTargets[0] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_OBJECT: ID(%u)", m_wCameraTargets[0]);
        CObjectPool* objects = pNetGame->GetObjectPool();
        CEntity* entity = objects->GetAt(m_wCameraTargets[0]);
        if (entity)
        {
            MATRIX4X4 matrix;
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                g_deviceObjectEdit->RenderAxes(&matrix, 1.0f);
            VECTOR position = matrix.pos;
            pLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    if (m_wCameraTargets[1] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_VEHICLE: ID(%u)", m_wCameraTargets[1]);
        CEntity* entity = pNetGame->GetVehiclePool()->GetAt(m_wCameraTargets[1]);
        if (entity)
        {
            MATRIX4X4 matrix;
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                g_deviceObjectEdit->RenderAxes(&matrix, 1.0f);
            VECTOR position = matrix.pos;
            pLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    if (m_wCameraTargets[2] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_PLAYER: ID(%u)", m_wCameraTargets[2]);
        CRemotePlayer* remote = pNetGame->GetPlayerPool()->GetAt(m_wCameraTargets[2]);
        CPlayerPed* entity;
        if (remote && (entity = remote->GetPlayerPed()) != 0)
        {
            MATRIX4X4 matrix;
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                g_deviceObjectEdit->RenderAxes(&matrix, 1.0f);
            VECTOR position = matrix.pos;
            pLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    if (m_wCameraTargets[3] != 0xffff)
    {
        sprintf(text, "CAMERA_TARGET_TYPE_ACTOR: ID(%u)", m_wCameraTargets[3]);
        CEntity* entity = pNetGame->GetActorPool()->GetAt(m_wCameraTargets[3]);
        if (entity)
        {
            MATRIX4X4 matrix;
            entity->GetMatrix(&matrix);
            if (g_deviceObjectEdit)
                g_deviceObjectEdit->RenderAxes(&matrix, 1.0f);
            VECTOR position = matrix.pos;
            pLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
        }
    }
    pLabel->End();
}

// 0x00004a30
inline WORD CLocalPlayer::GetAimedPlayer()
{
    if (!m_pPlayerPed)
        return 0xffff;
    void* target = m_pPlayerPed->GetAimedPed();
    if (!target)
        return 0xffff;
    if (!pNetGame->GetPlayerPool())
        return 0xffff;
    return pNetGame->GetPlayerPool()->FindRemotePlayerIDFromGtaPtr(target);
}

// 0x00004a60
inline WORD CLocalPlayer::GetAimedActor()
{
    if (!m_pPlayerPed)
        return 0xffff;
    void* target = m_pPlayerPed->GetAimedPed();
    if (!target)
        return 0xffff;
    if (!pNetGame->GetActorPool())
        return 0xffff;
    return pNetGame->GetActorPool()->FindIDFromGtaPtr(target);
}

// 0x00004bd0
void CLocalPlayer::SendUnoccupiedSyncData(WORD id, BYTE seat)
{
    CNetGamePools* pools = pNetGame->m_pPools;
    CPlayerPool* players = pools->m_pPlayerPool;
    CVehiclePool* vehicles = pools->m_pVehiclePool;
    if (id >= 2000 || !vehicles->m_bVehicleSlotState[id])
        return;
    CVehicle* vehicle = vehicles->m_pVehicles[id];
    RakNet::BitStream stream;
    MATRIX4X4 matrix;
    VECTOR speed, turnSpeed;
    vehicle->GetMatrix(&matrix);
    vehicle->GetMoveSpeedVector(&speed);
    vehicle->GetTurnSpeedVector(&turnSpeed);
    UnoccupiedSyncData data;
    data.wVehicle = id;
    data.vecRight = matrix.right;
    data.vecUp = matrix.up;
    data.vecPosition = matrix.pos;
    data.vecSpeed = speed;
    data.vecTurnSpeed = turnSpeed;
    data.byteSeat = seat;
    data.fHealth = vehicle->GetHealth();
    stream.Write((BYTE)209);
    stream.Write((char*)&data, 67);
    pNetGame->m_pRakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
    vehicles->SetUnoccupiedSyncOwner(id, players->GetLocalPlayerID());
    vehicle->m_dwLocalUnoccupiedSync = 1;
}

// 0x00004db0
void CLocalPlayer::SendOnFootFullSyncData()
{
    RakNet::BitStream stream;
    WORD leftRight, upDown;
    WORD keys = m_pPlayerPed->GetKeys(&leftRight, &upDown);
    BYTE aim = m_pPlayerPed->GetCurrentAim();
    MATRIX4X4 matrix;
    VECTOR speed;
    m_pPlayerPed->GetMatrix(&matrix);
    m_pPlayerPed->GetMoveSpeedVector(&speed);
    ONFOOT_SYNC_DATA data;
    data.lrAnalog = leftRight;
    data.udAnalog = upDown;
    data.wKeys = keys;
    data.byteAim = aim;
    data.vecPos = matrix.pos;
    GameQuaternionFromMatrixComponents(&matrix, &data.quatRotation);
    GameQuaternionNormalize(&data.quatRotation);
    if (FloatOffset(data.quatRotation.w, m_ofSync.quatRotation.w) < 0.00001f && FloatOffset(data.quatRotation.x, m_ofSync.quatRotation.x) < 0.00001f &&
        FloatOffset(data.quatRotation.y, m_ofSync.quatRotation.y) < 0.00001f && FloatOffset(data.quatRotation.z, m_ofSync.quatRotation.z) < 0.00001f)
    {
        data.quatRotation = m_ofSync.quatRotation;
    }
    data.byteHealth = (BYTE)m_pPlayerPed->GetHealth();
    data.byteArmour = (BYTE)m_pPlayerPed->GetArmour();
    data.byteCurrentWeapon = m_pPlayerPed->GetCurrentWeapon();
    data.byteSpecialAction = GetSpecialAction();
    data.vecMoveSpeed = speed;
    if (m_bSurfingMode)
    {
        data.vecSurfOffsets.X = m_vecLockedSurfingOffsets.X;
        data.vecSurfOffsets.Y = m_vecLockedSurfingOffsets.Y;
        data.vecSurfOffsets.Z = m_vecLockedSurfingOffsets.Z;
        data.SurfVehicleId = m_SurfingID;
    }
    else
    {
        data.vecSurfOffsets.X = 0;
        data.vecSurfOffsets.Y = 0;
        data.vecSurfOffsets.Z = 0;
        data.SurfVehicleId = 0;
    }
    data.dwAnimation = m_dwAnimation;
    m_dwAnimationSent = 1;
    if (HasDataChanged(&m_ofSync, &data, 68))
    {
        stream.Write((BYTE)207);
        stream.Write((char*)&data, 68);
        pNetGame->m_pRakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_ofSync, &data, 68);
    }
}

// 0x00005090
void CLocalPlayer::SendAimSyncData()
{
    RakNet::BitStream stream;
    CAMERA_AIM* aim = GetPlayerPed()->GetCameraAim();
    AIM_SYNC_DATA data;
    data.byteCamMode = GetPlayerPed()->GetCameraMode();
    memcpy(&data.vecAimf1, aim, 24);
    data.fAimZ = GetPlayerPed()->GetAimZ();
    float zoom, aspect;
    GameGetLocalPlayerCameraExtZoomAndAspectRatio(&zoom, &aspect);
    data.byteAspectRatio = (BYTE)(aspect * 255.0f);
    data.byteCamExtZoom = (BYTE)(zoom * 63.0f);
    WEAPON_SLOT_TYPE* slot = GetPlayerPed()->GetCurrentWeaponSlot();
    if (slot->dwState == 2)
        data.byteWeaponState = 3;
    else
        data.byteWeaponState = (BYTE)(slot->dwAmmoInClip > 1 ? 2 : slot->dwAmmoInClip);
    if (HasDataChanged(&m_aimSync, &data, 31))
    {
        stream.Write((BYTE)203);
        stream.Write((char*)&data, 31);
        pNetGame->m_pRakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_aimSync, &data, 31);
    }
}

// 0x00005240
void CLocalPlayer::SendTrailerFullSyncData(WORD id)
{
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    CVehicle* vehicle = vehicles->GetAt(id);
    if (!vehicle)
        return;
    MATRIX4X4 matrix;
    GameQuaternion rotation;
    vehicle->GetMatrix(&matrix);
    GameQuaternionFromMatrixComponents(&matrix, &rotation);
    GameQuaternionNormalize(&rotation);
    TRAILER_SYNC_DATA data;
    data.TrailerID = id;
    data.quatRotation = rotation;
    data.vecPos = matrix.pos;
    vehicle->GetMoveSpeedVector(&data.vecMoveSpeed);
    vehicle->GetTurnSpeedVector(&data.vecTurnSpeed);
    if (HasDataChanged(&m_trSync, &data, 54))
    {
        RakNet::BitStream stream;
        stream.Write((BYTE)210);
        stream.Write((char*)&data, 54);
        pNetGame->m_pRakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_trSync, &data, 54);
    }
}

// 0x00005400
void CLocalPlayer::SendPassengerFullSyncData()
{
    RakNet::BitStream stream;
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    WORD leftRight, upDown;
    WORD keys = m_pPlayerPed->GetKeys(&leftRight, &upDown);
    BYTE aim = m_pPlayerPed->GetCurrentAim();
    PASSENGER_SYNC_DATA data;
    memset(&data, 0, sizeof(PASSENGER_SYNC_DATA));
    data.VehicleID = vehicles->FindIDFromGtaPtr(m_pPlayerPed->GetGtaVehicle());
    if (data.VehicleID == 0xffff)
        return;
    data.lrAnalog = leftRight;
    data.udAnalog = upDown;
    data.byteAim = aim;
    data.wKeys = keys;
    data.bytePlayerHealth = (BYTE)m_pPlayerPed->GetHealth();
    data.bytePlayerArmour = (BYTE)m_pPlayerPed->GetArmour();
    data.byteSeatFlags = m_pPlayerPed->GetVehicleSeatID();
    if (m_pPlayerPed->IsCuffed())
        data.byteCuffed = 1;
    else
        data.byteCuffed = 0;
    data.byteDriveBy = m_bPassengerDriveByMode;
    data.byteCurrentWeapon = m_pPlayerPed->GetCurrentWeapon();
    MATRIX4X4 matrix;
    m_pPlayerPed->GetMatrix(&matrix);
    memcpy(&data.vecPos, &matrix.pos, sizeof(VECTOR));
    if (HasDataChanged(&m_psSync, &data, 24))
    {
        stream.Write((BYTE)211);
        stream.Write((char*)&data, 24);
        pNetGame->m_pRakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_psSync, &data, 24);
    }
    DWORD delay = 1000;
    if (m_bPassengerDriveByMode)
        delay = 100;
    if (GetTickCount() - m_dwLastAimSendTick > delay)
    {
        m_dwLastAimSendTick = GetTickCount();
        SendAimSyncData();
    }
}

// 0x00005660
void CLocalPlayer::SendWastedNotification()
{
    RakNet::BitStream stream;
    WORD killer;
    BYTE reason = GetPlayerPed()->FindDeathReasonAndResponsiblePlayer(&killer);
    stream.Write(reason);
    stream.Write(killer);
    pNetGame->m_pRakClient->RPC(RPC_Death, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00005720
void CLocalPlayer::RequestClass(int selection)
{
    RakNet::BitStream stream;
    stream.Write(selection);
    pNetGame->m_pRakClient->RPC(RPC_RequestClass, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x000057c0
void CLocalPlayer::UpdateRemoteInterior(BYTE interior)
{
    m_byteCurInterior = interior;
    RakNet::BitStream stream;
    stream.Write(interior);
    pNetGame->m_pRakClient->RPC(RPC_InteriorChange, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005860
void CLocalPlayer::Say(char* text)
{
    BYTE length = (BYTE)strlen(text);
    RakNet::BitStream stream;
    stream.Write(length);
    stream.Write(text, length);
    pNetGame->m_pRakClient->RPC(RPC_Chat, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005920
void CLocalPlayer::SendEnterVehicleNotification(WORD vehicle, BOOL passenger)
{
    RakNet::BitStream stream;
    BYTE flag = 0;
    if (passenger)
        flag = 1;
    stream.Write(vehicle);
    stream.Write(flag);
    pNetGame->m_pRakClient->RPC(RPC_EnterVehicle, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    CVehicle* object = vehicles->GetAt(vehicle);
    if (object && object->IsATrainPart())
    {
        DWORD handle = object->m_dwGTAId;
        ScriptCommand(&g_localTrainCameraCommand, handle, 3, 2);
        g_localTrainCameraTick = GetTickCount();
    }
}

// Shared native surfing work buffers; matrix.position aliases are not new globals.

// 0x00005a40
void CLocalPlayer::SendExitVehicleNotification(WORD vehicle)
{
    RakNet::BitStream stream;
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    CVehicle* object = vehicles->GetAt(vehicle);
    if (object)
    {
        if (!GetPlayerPed()->IsAPassenger())
            m_LastVehicle = vehicle;
        if (object->IsATrainPart())
            pGame->m_pGameCamera->Restore();
        if (!object->IsRCVehicle())
        {
            stream.Write(vehicle);
            pNetGame->m_pRakClient->RPC(RPC_ExitVehicle, &stream, HIGH_PRIORITY, RELIABLE_SEQUENCED, 0, false);
        }
    }
}

// 0x00005b50
void CLocalPlayer::SendStatsUpdate()
{
    RakNet::BitStream stream;
    int money = pGame->GetLocalMoney();
    DWORD drunk = GetPlayerPed()->GetDrunkLevel();
    stream.Write((BYTE)205);
    stream.Write(money);
    stream.Write(drunk);
    pNetGame->m_pRakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 0);
}

// 0x00005c20
void CLocalPlayer::ProcessVehicleDamage(WORD id)
{
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    if (id >= 2000 || !vehicles->m_bVehicleSlotState[id])
        return;
    CVehicle* vehicle = vehicles->m_pVehicles[id];
    if (!vehicle)
        return;
    if (id != m_DamageVehicle)
    {
        m_dwPanelsDamage = vehicle->GetPanelsDamage();
        m_dwDoorsDamage = vehicle->GetDoorsDamage();
        m_byteLightsDamage = vehicle->GetLightsDamage();
        m_byteTiresDamage = vehicle->GetWheelPopped();
        m_DamageVehicle = id;
        return;
    }
    if (m_dwPanelsDamage == vehicle->GetPanelsDamage() && m_dwDoorsDamage == vehicle->GetDoorsDamage() && m_byteLightsDamage == vehicle->GetLightsDamage() &&
        m_byteTiresDamage == vehicle->GetWheelPopped())
        return;
    m_dwPanelsDamage = vehicle->GetPanelsDamage();
    m_dwDoorsDamage = vehicle->GetDoorsDamage();
    m_byteLightsDamage = vehicle->GetLightsDamage();
    m_byteTiresDamage = vehicle->GetWheelPopped();
    RakNet::BitStream stream;
    WORD sentId = m_DamageVehicle;
    stream.Write(sentId);
    DWORD panels = m_dwPanelsDamage;
    stream.Write(panels);
    DWORD doors = m_dwDoorsDamage;
    stream.Write(doors);
    BYTE lights = m_byteLightsDamage;
    stream.Write(lights);
    BYTE tires = m_byteTiresDamage;
    stream.Write(tires);
    STATIC_ASSERT(HIGH_PRIORITY == 1 && RELIABLE == 8);
    pNetGame->m_pRakClient->RPC(RPC_DamageVehicle, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
}

// 0x00005e30
void CLocalPlayer::NextClass()
{
    if (m_dwFlag30a)
    {
        m_bClearedToSpawn = 0;
        MATRIX4X4 matrix;
        m_pPlayerPed->GetMatrix(&matrix);
        if (m_iSelectedClass == (int)pNetGame->m_pSettings->m_iSpawnsAvailable - 1)
            m_iSelectedClass = 0;
        else
            m_iSelectedClass++;
        pGame->GetAudio()->Play(1052, matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
        RequestClass(m_iSelectedClass);
    }
}

// 0x00005ec0
void CLocalPlayer::PrevClass()
{
    if (m_dwFlag30a)
    {
        m_bClearedToSpawn = 0;
        MATRIX4X4 matrix;
        m_pPlayerPed->GetMatrix(&matrix);
        if (m_iSelectedClass == 0)
            m_iSelectedClass = pNetGame->m_pSettings->m_iSpawnsAvailable - 1;
        else
            m_iSelectedClass--;
        pGame->GetAudio()->Play(1053, matrix.pos.X, matrix.pos.Y, matrix.pos.Z);
        RequestClass(m_iSelectedClass);
    }
}

// 0x00005f40
void CLocalPlayer::ProcessClassSelection()
{
    if (!pGame->IsMenuActive())
    {
        pGame->DisplayHud(FALSE);
        pGame->SetCursorMode(2, FALSE);
    }
    if (g_renderDialog && g_renderDialog->IsActive())
        return;
    if (!m_dwFlag30a)
    {
        g_renderSecondDialog->SetVisible(true);
        RECT rectangle;
        GetClientRect((HWND)pGame->GetMainWindowHwnd(), &rectangle);
        g_renderSecondDialog->SetLocation(rectangle.right / 2 - g_renderSecondDialog->GetWidth() / 2, rectangle.bottom - g_renderSecondDialog->GetHeight() - 50);
        m_dwFlag30a = 1;
        RequestClass(m_iSelectedClass);
        return;
    }
    if (GetTickCount() - m_dwInitialSelectionTick < 2000)
        return;
    if (!m_bWaitingForSpawnRequestReply)
    {
        if (!IsClearedToSpawn())
            return;
        if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) && !pCmdWindow->isEnabled())
        {
            RequestSpawn();
            return;
        }
    }
    if (!m_bClearedToSpawn)
        return;
    DWORD elapsed = GetTickCount() - m_dwLastSpawnSelectionTick;
    if ((GetAsyncKeyState(VK_LEFT) & 0x8000) && elapsed > 250)
    {
        m_dwLastSpawnSelectionTick = GetTickCount();
        PrevClass();
        return;
    }
    if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) && elapsed > 250)
    {
        m_dwLastSpawnSelectionTick = GetTickCount();
        NextClass();
    }
}

// 0x000060d0
void CLocalPlayer::CheckWeapons()
{
    BYTE weapon = m_pPlayerPed->GetCurrentWeapon();
    bool changed = false;
    WORD player = GetAimedPlayer();
    WORD actor = GetAimedActor();
    if (player != m_wAimedPlayer || actor != m_wAimedActor)
    {
        m_wAimedPlayer = player;
        m_wAimedActor = actor;
        changed = true;
    }
    else if (weapon == m_byteCurrentWeapon && GetTickCount() - m_dwWeaponsUpdateTick < 100)
        return;
    if (weapon != m_byteCurrentWeapon)
        m_byteCurrentWeapon = weapon;
    RakNet::BitStream stream;
    stream.Write((BYTE)204);
    stream.Write(m_wAimedPlayer);
    stream.Write(m_wAimedActor);
    for (BYTE i = 0; i < 13; i++)
    {
        if (m_byteLastWeapon[i] != m_pPlayerPed->m_pPed->WeaponSlots[i].dwType || m_dwLastAmmo[i] != m_pPlayerPed->m_pPed->WeaponSlots[i].dwAmmo)
        {
            m_byteLastWeapon[i] = (BYTE)m_pPlayerPed->m_pPed->WeaponSlots[i].dwType;
            m_dwLastAmmo[i] = m_pPlayerPed->m_pPed->WeaponSlots[i].dwAmmo;
            stream.Write(i);
            stream.Write(m_byteLastWeapon[i]);
            stream.Write((WORD)m_dwLastAmmo[i]);
            changed = true;
        }
    }
    if (changed)
    {
        m_dwWeaponsUpdateTick = GetTickCount();
        pNetGame->m_pRakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 0);
    }
}

// 0x00006360
void CLocalPlayer::ProcessSpectating()
{
    RakNet::BitStream stream;
    WORD leftRight, upDown;
    WORD keys = m_pPlayerPed->GetKeys(&leftRight, &upDown);
    MATRIX4X4 matrix;
    CCamera* camera = pGame->GetCamera();
    camera->GetMatrix(&matrix);
    CNetGamePools* pools = pNetGame->m_pPools;
    CPlayerPool* players = pools->m_pPlayerPool;
    CVehiclePool* vehicles = pools->m_pVehiclePool;
    if (!players || !vehicles)
        return;
    SPECTATOR_SYNC_DATA data;
    data.vecPos = matrix.pos;
    data.lrAnalog = leftRight;
    data.udAnalog = upDown;
    data.wKeys = keys;
    if (GetTickCount() - m_dwLastSendSpecTick > GetOptimumOnFootSendRate())
    {
        m_dwLastSendSpecTick = GetTickCount();
        stream.Write((BYTE)212);
        stream.Write((char*)&data, sizeof(data));
        pNetGame->GetRakClient()->Send(&stream, HIGH_PRIORITY, UNRELIABLE, 1);
        if (GetTickCount() - m_dwLastAimSendTick > GetOptimumOnFootSendRate() * 2)
        {
            m_dwLastAimSendTick = GetTickCount();
            SendAimSyncData();
        }
    }
    pGame->DisplayHud(FALSE);
    m_pPlayerPed->SetHealth(100.0f);
    GetPlayerPed()->TeleportTo(data.vecPos.X, data.vecPos.Y, data.vecPos.Z + 20.0f);
    if (m_byteSpectateType == 1 && !players->GetSlotState((WORD)m_SpectateID))
    {
        m_byteSpectateType = 0;
        m_bSpectateProcessed = 0;
    }
    if (m_byteSpectateType == 1)
    {
        WORD id = (WORD)m_SpectateID;
        if (players->GetSlotState(id) && (!players->GetAt(id)->IsActive() || players->GetAt(id)->GetState() == 32))
        {
            m_byteSpectateType = 0;
            m_bSpectateProcessed = 0;
        }
    }
    if (!m_bSpectateProcessed)
    {
        if (m_byteSpectateType == 0)
        {
            m_pPlayerPed->RemoveFromVehicleAndPutAt(0.0f, 0.0f, 10.0f);
            pGame->GetCamera()->SetPosition(50.0f, 50.0f, 50.0f, 0.0f, 0.0f, 0.0f);
            pGame->GetCamera()->LookAtPoint(60.0f, 60.0f, 50.0f, 2);
            m_bSpectateProcessed = 1;
        }
        else if (m_byteSpectateType == 1)
        {
            WORD id = (WORD)m_SpectateID;
            if (players->GetSlotState(id))
            {
                CPlayerPed* ped = players->GetAt(id)->GetPlayerPed();
                if (ped)
                {
                    ScriptCommand(&camera_on_actor, ped->m_dwGTAId, (DWORD)m_byteSpectateMode, 2);
                    m_bSpectateProcessed = 1;
                }
            }
        }
        else if (m_byteSpectateType == 2)
        {
            WORD id = (WORD)m_SpectateID;
            if (vehicles->GetSlotState(id))
            {
                CVehicle* vehicle = vehicles->GetAt(id);
                if (vehicle)
                {
                    DWORD local2 = vehicle->m_dwGTAId;
                    ScriptCommand(&g_localTrainCameraCommand, local2, (DWORD)m_byteSpectateMode, 2);
                    m_bSpectateProcessed = 1;
                }
            }
        }
    }
}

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
    pNetGame->m_pRakClient->RPC(RPC_PlayerDamage, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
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
    pNetGame->m_pRakClient->RPC(RPC_PlayerDamage, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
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
    pNetGame->m_pRakClient->RPC(RPC_ActorDamage, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x000069d0
void CLocalPlayer::SendBulletSyncData(PedBulletData* data)
{
    if (!m_pPlayerPed)
        return;
    BYTE type = 0;
    WORD id = 0xffff;
    BulletSyncData payload;
    memset(&payload, 0, sizeof(BulletSyncData));
    if (m_pPlayerPed->GetCurrentWeapon() == 34 && !data->entity)
        return;
    if (data->entity)
    {
        CNetGamePools* pools = pNetGame->m_pPools;
        CPlayerPool* players = pools->m_pPlayerPool;
        CVehiclePool* vehicles = pools->m_pVehiclePool;
        CObjectPool* objects = pools->m_pObjectPool;
        if (players && vehicles)
        {
            WORD player = players->FindRemotePlayerIDFromGtaPtr(data->entity);
            if (player != 0xffff)
            {
                type = 1;
                id = player;
            }
            else
            {
                WORD vehicle = vehicles->FindIDFromGtaPtr(data->entity);
                if (vehicle != 0xffff)
                {
                    type = 2;
                    id = vehicle;
                }
                else
                {
                    WORD object = objects->FindIDFromGtaPtr(data->entity);
                    if (object != 0xffff)
                    {
                        type = 3;
                        id = object;
                    }
                    else
                    {
                        ENTITY_TYPE* backend = (ENTITY_TYPE*)data->entity;
                        VECTOR world;
                        world.X = 0;
                        world.Y = 0;
                        world.Z = 0;
                        MATRIX4X4* matrix = backend->mat;
                        if (matrix)
                        {
                            GameTransformPoint(&world, matrix, &data->offset);
                            data->offset.X = world.X;
                            data->offset.Y = world.Y;
                            data->offset.Z = world.Z;
                        }
                        else
                        {
                            data->offset.X = backend->vecPosition.X + data->offset.X;
                            data->offset.Y = backend->vecPosition.Y + data->offset.Y;
                            data->offset.Z = backend->vecPosition.Z + data->offset.Z;
                        }
                    }
                }
            }
        }
    }
    payload.byteType = type;
    payload.wTargetId = id;
    payload.vecOrigin.X = data->origin.X;
    payload.vecOrigin.Y = data->origin.Y;
    payload.vecOrigin.Z = data->origin.Z;
    payload.vecTarget.X = data->target.X;
    payload.vecTarget.Y = data->target.Y;
    payload.vecTarget.Z = data->target.Z;
    payload.vecOffset.X = data->offset.X;
    payload.vecOffset.Y = data->offset.Y;
    payload.vecOffset.Z = data->offset.Z;
    payload.byteWeapon = m_pPlayerPed->GetCurrentWeapon();
    RakNet::BitStream stream;
    stream.Write((BYTE)206);
    stream.Write((const char*)&payload, 40);
    pNetGame->m_pRakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 0);
}

// 0x00006c10
bool CLocalPlayer::ProcessUnoccupiedSync(WORD id, CVehicle* vehicle)
{
    GetTickCount();
    VEHICLE_TYPE* backend = vehicle->m_pVehicle;
    CPlayerPool* players = pNetGame->GetPlayerPool();
    if (!backend || !m_pPlayerPed || vehicle->IsATrainPart())
        return false;
    PED_TYPE* driver = backend->pDriver;
    // driven by someone else or out of range
    if ((driver && (driver->dwStateFlags & 0x100)) || vehicle->GetDistanceFromLocalPlayerPed() > 90.0f)
    {
        vehicle->m_dwLocalUnoccupiedSync = 0;
        vehicle->m_dwRemoteUnoccupiedSync = 0;
        return false;
    }
    // parked or being towed
    if (vehicle->IsStationary() || vehicle->GetTractor())
    {
        vehicle->m_dwLocalUnoccupiedSync = 0;
        vehicle->m_dwRemoteUnoccupiedSync = 0;
        return false;
    }
    for (int seat = 0; seat <= 7; ++seat)
    {
        PED_TYPE* passenger = backend->pPassengers[seat];
        if (passenger && !passenger->dwPedType)
        {
            if (passenger == m_pPlayerPed->m_pPed)
            {
                SendUnoccupiedSyncData(id, (BYTE)(seat + 1));
                return true;
            }
            return false;
        }
    }
    int closest = 0, largest = players->GetLargestId();
    float best = 100000.0f;
    if (largest < players->GetLocalPlayerID())
        largest = players->GetLocalPlayerID();
    for (int index = 0; index <= largest; ++index)
    {
        CPlayerPed* ped;
        if (index == players->GetLocalPlayerID())
            ped = m_pPlayerPed;
        else
        {
            WORD player = (WORD)index;
            if (player > 1004 || !players->m_pPlayers[player] || !players->m_pPlayers[player]->m_pPlayer)
                continue;
            ped = players->m_pPlayers[player]->m_pPlayer->GetPlayerPed();
        }
        if (!ped || !ped->DoesExist())
            continue;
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
    if (closest == players->GetLocalPlayerID() && best <= 90.0f)
    {
        SendUnoccupiedSyncData(id, 0);
        return true;
    }
    return false;
}

// 0x00006de0
void CLocalPlayer::HandlePassengerEntry()
{
    GTA_CONTROLSET* keys = GameGetInternalKeys();
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    if (keys->current.dpadUp && !keys->previous.dpadUp)
    {
        WORD id = vehicles->FindNearestToLocalPlayerPed();
        if (id < 2000 && vehicles->m_bVehicleSlotState[id])
        {
            CVehicle* vehicle = vehicles->GetAt(id);
            if (vehicle->GetDistanceFromLocalPlayerPed() < 8.0f)
            {
                if (m_pPlayerPed->GetCurrentWeapon() == 46)
                    m_pPlayerPed->SetArmedWeapon(0, 0);
                m_pPlayerPed->EnterVehicle(vehicle->m_dwGTAId, TRUE);
                SendEnterVehicleNotification(id, TRUE);
            }
        }
    }
}

// 0x00006e80
void CLocalPlayer::SendInCarFullSyncData()
{
    RakNet::BitStream stream;
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    WORD leftRight, upDown;
    WORD keys = m_pPlayerPed->GetKeys(&leftRight, &upDown);
    BYTE aim = m_pPlayerPed->GetCurrentAim();
    INCAR_SYNC_DATA data;
    memset(&data, 0, sizeof(INCAR_SYNC_DATA));
    if (!m_pPlayerPed)
        return;
    data.VehicleID = vehicles->FindIDFromGtaPtr(m_pPlayerPed->GetGtaVehicle());
    if (data.VehicleID == 0xffff)
        return;
    data.lrAnalog = leftRight;
    data.udAnalog = upDown;
    data.wKeys = keys;
    data.byteAim = aim;
    CVehicle* vehicle = vehicles->GetAt(data.VehicleID);
    if (!vehicle)
        return;
    MATRIX4X4 matrix;
    VECTOR speed;
    GameQuaternion rotation;
    vehicle->GetMatrix(&matrix);
    vehicle->GetMoveSpeedVector(&speed);
    GameQuaternionFromMatrixComponents(&matrix, &rotation);
    GameQuaternionNormalize(&rotation);
    data.quatRotation = rotation;
    if (FloatOffset(data.quatRotation.w, m_icSync.quatRotation.w) < 0.00001f && FloatOffset(data.quatRotation.x, m_icSync.quatRotation.x) < 0.00001f &&
        FloatOffset(data.quatRotation.y, m_icSync.quatRotation.y) < 0.00001f && FloatOffset(data.quatRotation.z, m_icSync.quatRotation.z) < 0.00001f)
    {
        data.quatRotation = m_icSync.quatRotation;
    }
    data.vecPos = matrix.pos;
    data.vecMoveSpeed = speed;
    data.fCarHealth = vehicle->GetHealth();
    data.bytePlayerHealth = (BYTE)m_pPlayerPed->GetHealth();
    data.bytePlayerArmour = (BYTE)m_pPlayerPed->GetArmour();
    data.byteCurrentWeapon = m_pPlayerPed->GetCurrentWeapon();
    data.TrailerID = 0;
    CVehicle* trailer = vehicle->GetTrailer();
    if (trailer && trailer->m_pVehicle && trailer->GetTractor() == vehicle)
    {
        vehicle->SetTrailer(trailer);
        data.TrailerID = vehicles->FindIDFromGtaPtr(trailer->m_pVehicle);
    }
    else
        vehicle->SetTrailer(0);
    if (vehicle->GetModelIndex() == 520)
        data.dwModelData = vehicle->GetHydraThrusters();
    else if (vehicle->GetModelIndex() == 538 || vehicle->GetModelIndex() == 537 || vehicle->GetModelIndex() == 449)
        *(float*)&data.dwModelData = vehicle->GetTrainSpeed();
    else if (vehicle->GetVehicleSubtype() == 2 || vehicle->GetVehicleSubtype() == 6)
        *(float*)&data.dwModelData = vehicle->GetBikeLean();
    else
        data.dwModelData = 0;
    data.byteSirenOn = vehicle->IsSirenOn() != 0;
    data.byteLandingGearState = vehicle->GetLandingGearState() != 0;
    if (HasDataChanged(&m_icSync, &data, 63))
    {
        stream.Write((BYTE)200);
        stream.Write((char*)&data, 63);
        pNetGame->m_pRakClient->Send(&stream, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
        memcpy(&m_icSync, &data, 63);
    }
    if (data.TrailerID && data.TrailerID < 2000)
        SendTrailerFullSyncData(data.TrailerID);
    if (vehicle->HasTurret() || GetTickCount() - m_dwLastAimSendTick > 1000)
    {
        m_dwLastAimSendTick = GetTickCount();
        SendAimSyncData();
    }
}

// 0x000072d0
BOOL CLocalPlayer::Process()
{
    if (m_bIsActive && m_pPlayerPed)
    {
        pSpawnScreen->SetSpawnText(0);
        if ((!m_bIsWasted && m_pPlayerPed->GetActionTrigger() == 54) || m_pPlayerPed->IsDead())
        {
            DWORD classSelection = m_bWantsAnotherClass;
            if (m_bIsSpectating && !classSelection)
                Spawn();
            else if (classSelection)
            {
                m_bIsActive = 0;
                m_bHasSpawnInfo = 0;
            }
            m_bIsSpectating = 0;
            m_byteSpectateType = 0;
            m_SpectateID = 0xffffffff;
            m_bSpectateProcessed = 0;
            if (m_pPlayerPed->IsDancing())
                m_pPlayerPed->StopDancing();
            if (m_pPlayerPed->IsCellphoneEnabled())
                m_pPlayerPed->ToggleCellphone(FALSE);
            if (m_pPlayerPed->IsPissing())
                m_pPlayerPed->StopPissing();
            if (m_pPlayerPed->GetStuff())
                m_pPlayerPed->DropStuff();
            m_pPlayerPed->SetDrunkLevel(0);
            m_pPlayerPed->TogglePlayerControllable(TRUE);
            if (m_bInRCMode)
            {
                m_bInRCMode = 0;
                m_pPlayerPed->Add();
            }
            if (m_pPlayerPed->IsInVehicle() && !m_pPlayerPed->IsAPassenger())
            {
                SendInCarFullSyncData();
                CVehiclePool* vehicles = pNetGame->GetVehiclePool();
                m_LastVehicle = vehicles->FindIDFromGtaPtr(m_pPlayerPed->GetGtaVehicle());
            }
            m_pPlayerPed->ExtinguishFire();
            SendWastedNotification();
            m_bIsActive = 0;
            m_bIsWasted = 1;
            pGame->EnableZoneNames(0);
            return TRUE;
        }
        WORD leftRight, upDown;
        WORD keys = m_pPlayerPed->GetKeys(&leftRight, &upDown);
        DrawCameraTargetLabels();
        if (m_pPlayerPed->IsDancing())
        {
            pGame->DisplayHud(FALSE);
            m_pPlayerPed->ProcessDancing();
            if (GameGetInternalKeys()->current.triangle)
                m_pPlayerPed->StopDancing();
        }
        if (m_pPlayerPed->IsCuffed())
            m_pPlayerPed->ProcessCuffed();
        if (m_pPlayerPed->IsCarrying())
            m_pPlayerPed->ProcessCarrying();
        if (m_pPlayerPed->HasHandsUp() && GameGetInternalKeys()->current.triangle)
            m_pPlayerPed->TogglePlayerControllable(TRUE);
        if ((m_pPlayerPed->IsPissing() && GameGetInternalKeys()->current.triangle) || (m_pPlayerPed->IsPissing() && m_pPlayerPed->IsInVehicle()))
            m_pPlayerPed->StopPissing();
        if (m_pPlayerPed->GetStuff())
        {
            if (!GameGetInternalKeys()->current.triangle && !m_pPlayerPed->IsInVehicle())
                m_pPlayerPed->ApplyStuff();
            else
                m_pPlayerPed->DropStuff();
        }
        m_pPlayerPed->ProcessDrunk();
        if (m_pPlayerPed->IsInVehicle() && m_pPlayerPed->IsDancing())
            m_pPlayerPed->StopDancing();
        m_pPlayerPed->ResetLocalControlWord();
        DWORD animation = m_pPlayerPed->GetPackedAnimation();
        if (!animation)
        {
            if (m_dwAnimation && m_dwAnimationSent)
                m_dwAnimation = 0;
        }
        else
        {
            m_dwAnimation = animation;
            m_dwAnimationSent = 0;
        }
        DWORD now = GetTickCount();
        if (g_localTrainCameraTick != 0xffffffff && now - g_localTrainCameraTick > 5000 && !m_pPlayerPed->IsInVehicle())
        {
            pGame->m_pGameCamera->Restore();
            g_localTrainCameraTick = 0xffffffff;
        }
        if ((int)now >= *(int*)&m_iDisplayZoneTick)
            pGame->EnableZoneNames(pNetGame->m_pSettings->m_bZoneNames);
        pGame->UpdateCheckpoints();
        if (now - m_dwLastStatsUpdateTick > 1000)
        {
            SendStatsUpdate();
            m_dwLastStatsUpdateTick = now;
        }
        CheckWeapons();
        BYTE interior = pGame->GetActiveInterior();
        if (interior != m_byteCurInterior)
            UpdateRemoteInterior(interior);
        UpdateCameraTarget();
        if (m_bIsSpectating)
        {
            ProcessSpectating();
            m_bPassengerDriveByMode = 0;
        }
        else if (m_pPlayerPed->GetActionTrigger() == 50 && !m_pPlayerPed->IsAPassenger())
        {
            m_pPlayerPed->RemoveWeaponWhenEnteringVehicle();
            ProcessHead();
            ProcessInCarWorldBounds();
            if (now - m_dwLastAimSendTick > 1000)
            {
                m_dwLastAimSendTick = now;
                SendAimSyncData();
            }
            CVehiclePool* vehicles = pNetGame->GetVehiclePool();
            if (vehicles)
                m_CurrentVehicle = vehicles->FindIDFromGtaPtr(m_pPlayerPed->GetGtaVehicle());
            WORD id = m_CurrentVehicle;
            CVehicle* vehicle = vehicles->GetAt(id);
            ProcessVehicleDamage(id);
            if (vehicle && !m_bInRCMode && vehicle->IsRCVehicle())
            {
                m_pPlayerPed->Remove();
                m_bInRCMode = 1;
            }
            if (m_bInRCMode)
            {
                if (!vehicle)
                {
                    m_pPlayerPed->SetHealth(0.0f);
                    m_pPlayerPed->SetDead();
                }
                if (m_bInRCMode && vehicle && vehicle->GetHealth() == 0.0f)
                {
                    m_pPlayerPed->SetHealth(0.0f);
                    m_pPlayerPed->SetDead();
                }
            }
            DWORD rate = GetOptimumInCarSendRate();
            if (now - m_dwLastSendTick > rate)
            {
                m_dwLastSendTick = GetTickCount();
                SendInCarFullSyncData();
            }
            m_bPassengerDriveByMode = 0;
        }
        else if (m_pPlayerPed->GetActionTrigger() == 1 || m_pPlayerPed->GetActionTrigger() == 12)
        {
            UpdateSurfing();
            ProcessHead();
            if (m_bInRCMode)
            {
                m_bInRCMode = 0;
                m_pPlayerPed->Add();
            }
            HandlePassengerEntry();
            ProcessOnFootWorldBounds();
            if (m_CurrentVehicle != 0xffff)
            {
                m_LastVehicle = m_CurrentVehicle;
                m_CurrentVehicle = 0xffff;
            }
            if (NeedsToSendOnfootData(keys, upDown, leftRight) || now - m_dwLastSendTick > GetOptimumOnFootSendRate())
            {
                m_dwLastSendTick = GetTickCount();
                SendOnFootFullSyncData();
            }
            if (!(keys & 0x84))
            {
                if (now - m_dwLastAimSendTick <= 1000)
                    goto aimDone;
            }
            else if (g_netStatsShotCompMode == 2)
            {
                if (now - m_dwLastAimSendTick <= g_localAimSendRate)
                    goto aimDone;
            }
            else if (now - m_dwLastAimSendTick <= 100)
                goto aimDone;
            m_dwLastAimSendTick = now;
            SendAimSyncData();
        aimDone:
            m_bPassengerDriveByMode = 0;
        }
        else if (m_pPlayerPed->GetActionTrigger() == 50 && m_pPlayerPed->IsAPassenger())
        {
            ProcessHead();
            if (m_bInRCMode)
            {
                m_bInRCMode = 0;
                m_pPlayerPed->Add();
            }
            GTA_CONTROLSET* pad = GameGetInternalKeys();
            m_pPlayerPed->GetCurrentWeapon();
            if (!m_bPassengerDriveByMode)
            {
                if (pad->current.leftShock && m_pPlayerPed->StartPassengerDriveByMode())
                    m_bPassengerDriveByMode = 1;
            }
            else if (m_pPlayerPed->GetCurrentWeapon() == 0 || !m_pPlayerPed->HasAmmoForCurrentWeapon())
            {
                if (m_bPassengerDriveByMode)
                {
                    m_pPlayerPed->StopDriveby();
                    m_bPassengerDriveByMode = 0;
                }
            }
            DWORD rate = GetOptimumInCarSendRate();
            if (now - m_dwLastSendTick > rate)
            {
                m_dwLastSendTick = GetTickCount();
                SendPassengerFullSyncData();
            }
        }
    }
    if (!m_bIsActive && m_pPlayerPed && (int)m_pPlayerPed->GetDrunkLevel() > 0)
    {
        m_pPlayerPed->SetDrunkLevel(0);
        m_pPlayerPed->ProcessDrunk();
    }
    if (m_bIsSpectating && !m_bIsActive)
    {
        if (m_dwFlag30a == 1)
        {
            m_dwFlag30a = 0;
            if (g_renderSecondDialog)
                g_renderSecondDialog->SetVisible(false);
            pGame->SetCursorMode(0, FALSE);
        }
        ProcessSpectating();
        return TRUE;
    }
    if (!m_bWantsAnotherClass && GetAsyncKeyState(VK_F4) != 0)
    {
        m_bWantsAnotherClass = 1;
        pChatWindow->AddInfoMessage("Returning to class selection after next death");
    }
    if (m_bIsWasted && m_pPlayerPed->GetActionTrigger() != 55 && m_pPlayerPed->GetActionTrigger() != 54)
    {
        if (m_pPlayerPed->HasAccessory())
            m_pPlayerPed->DeleteAllAccessories();
        if (m_pPlayerPed->IsCuffed())
            m_pPlayerPed->SetCuffed(0);
        if (m_bClearedToSpawn && !m_bWantsAnotherClass && pNetGame->GetGameState() == CNetGame::StateConnected)
        {
            if (m_pPlayerPed->GetHealth() > 0.0f)
                Spawn();
            return TRUE;
        }
        m_bIsWasted = 0;
        HandleClassSelection();
        m_bWantsAnotherClass = 0;
        return TRUE;
    }
    if (m_pPlayerPed->GetActionTrigger() != 55 && m_pPlayerPed->GetActionTrigger() != 54 && pNetGame->GetGameState() == CNetGame::StateConnected && !m_bIsActive &&
        !m_bIsSpectating)
        ProcessClassSelection();
    return TRUE;
}

