#include "main.h"
#include "game/game.h"

#include "game/aimstuff.h"
#include "game/animation.h"
#include "game/custommodels.h"
#include "game/entity.h"
#include "game/hooks.h"
#include "game/keystuff.h"
#include "game/modelfile.h"
#include "game/object.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/scripting.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "gui/gui.h"

#include <GetTime.h>

#include <process.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern IDirect3DDevice9* pD3DDevice;
extern int iGtaVersion;
// 0x00151908
BYTE g_gameUnusedCodeA[5] = {0x90, 0x90, 0x90, 0x6a, 0x00};
// 0x00151910
BYTE g_gameUnusedCodeB[5] = {0x8d, 0x44, 0x24, 0x13, 0x50};
// 0x00151918
BYTE g_gameKeyCall[5] = {0xe8, 0x46, 0xf3, 0xfe, 0xff};
// 0x00151920
BYTE g_gameMouseCallEU[5] = {0xe8, 0x04, 0x7b, 0x20, 0x00};
// 0x00151928
BYTE g_gameMouseCallUS[5] = {0xe8, 0xb4, 0x7a, 0x20, 0x00};
// 0x0018de80
DWORD dwPlayerPedPtrs[210] = {0};
// 0x0018e1c8
DWORD g_gameMouseDummy = 0;
// 0x0018e1cc
char* szGameTextMessage = 0;
// 0x0018e1d0
HWND g_gameInputCooperativeWindow = 0;
// 0x0018e1d8
BOOL g_gameUsedPlayerSlots[210] = {0};
// 0x0018e520
BYTE g_frameKeyCycle = 0;
// 0x0018e524
DWORD g_frameKeyCycleTick = 0;
// 0x0018e528
DWORD g_frameSampleCount = 0;
// 0x0018e52c
DWORD g_frameSampleTick = 0;
// 0x0018e530
DWORD g_frameSleepTick = 0;
// 0x0018e534
float g_frameScale = 0;
// 0x0018e538
IUnknown* g_gameLastReleasedResource = 0;
// 0x0018e53c
BYTE g_gameTimerOverridden = 0;

// 0x0011e664
const SCRIPT_COMMAND request_model = {0x247, "i"};
// 0x0011e678
const SCRIPT_COMMAND load_requested_models = {0x38b, ""};
// 0x0011e68c
const SCRIPT_COMMAND set_current_time = {0xc0, "ii"};
// 0x0011e6a0
const SCRIPT_COMMAND is_model_available = {0x248, "i"};
// 0x0011e6b4
const SCRIPT_COMMAND g_gameDeleteMarkerCommand = {0x164, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e6c8
const SCRIPT_COMMAND g_gameMarkerColorCommand = {0x165, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e6dc
const SCRIPT_COMMAND create_radar_marker_without_sphere = {0x4ce, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e6f0
const SCRIPT_COMMAND g_gameMarkerModeCommand = {0x168, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e704
const SCRIPT_COMMAND create_icon_marker_sphere = {0x2a7, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e718
const SCRIPT_COMMAND g_gameCreateMarkerType1Command = {0x2a8, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e72c
const SCRIPT_COMMAND is_actor_near_point_3d = {0xfe, {0x69, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e740
const SCRIPT_COMMAND add_to_player_money = {0x109, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e754
const SCRIPT_COMMAND get_ground_z = {0x2ce, {0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e768
const SCRIPT_COMMAND create_racing_checkpoint = {0x6d5, {0x69, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e77c
const SCRIPT_COMMAND destroy_racing_checkpoint = {0x6d6, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e790
const SCRIPT_COMMAND enable_train_traffic = {0x6d7, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e7a4
const SCRIPT_COMMAND release_model = {0x249, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e7b8
const SCRIPT_COMMAND g_gameCurrentInteriorCommand = {0x77e, "v"};
// 0x0011e7cc
const SCRIPT_COMMAND g_gameRefreshRendererCommand = {0x4e4, {0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e7e0
const SCRIPT_COMMAND request_animation = {0x4ed, {0x73, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e7f4
const SCRIPT_COMMAND is_animation_loaded = {0x4ee, {0x73, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e808
const SCRIPT_COMMAND release_animation = {0x4ef, "s"};
// 0x0011e81c
const SCRIPT_COMMAND text_clear_all = {0xbe, {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e830
const SCRIPT_COMMAND create_pickup = {0x213, {0x69, 0x69, 0x66, 0x66, 0x66, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e844
const SCRIPT_COMMAND create_pickup_with_ammo = {0x32b, "iiifffv"};
// 0x0011e858
const SCRIPT_COMMAND create_radar_marker_icon = {0x570, {0x66, 0x66, 0x66, 0x69, 0x76, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011e86c
const SCRIPT_COMMAND enable_zone_names = {0x9ba, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eaac
// 0x0011eab4
// 0x0011eabc
// 0x0011eac4
// 0x0011eae4
extern char g_gameFrameNodeError[];
extern float fFarClip;

#define CALL_GTA_CLEAR_MOUSE_DELTA() __asm { mov edx, 0x541bd0 } __asm { call edx }
#define CALL_GTA_UPDATE_MOUSE() __asm { mov edx, 0x541dd0 } __asm { call edx }

// 0x0009fdc0
CGame::CGame()
{
    m_pAudio = new CAudio;
    m_pGameCamera = new CCamera;
    m_pGamePlayer = 0;
    m_checkpoints.m_bCheckpointsEnabled = 0;
    m_checkpoints.m_bRaceCheckpointsEnabled = 0;
    m_checkpoints.m_dwRaceCheckpointHandle = 0;
    m_iCursorMode = 0;
    m_iInputEnableWaitFrames = 0;
    m_bClockEnabled = FALSE;
    unknown6d = 0;
    memset(g_gameUsedPlayerSlots, 0, sizeof(g_gameUsedPlayerSlots));
    memset(m_bKeepLoadedVehicleModels, 0, sizeof(m_bKeepLoadedVehicleModels));
    m_dwTrackedNameDigestMatches = 0;
    m_bHeadMove = TRUE;
    m_iFrameLimiter = 90;
}

// 0x0009fe50
void CGame::UpdateKeyCycle()
{
    DWORD now = RakNet::GetTime();
    if (!g_frameKeyCycleTick)
    {
        g_frameKeyCycleTick = now;
        return;
    }
    if ((LONG)(now - g_frameKeyCycleTick) > 30)
    {
        ++g_frameKeyCycle;
        if (g_frameKeyCycle == 5)
            g_frameKeyCycle = 0;
        g_frameKeyCycleTick = now;
    }
    *(BYTE*)0xb7356e = g_frameKeyCycle;
}

// 0x0009fea0
void CGame::SetTimeScale(float scale)
{
    *(float*)0xb7cb5c = scale;
    *(float*)0xb7cb58 = scale;
    g_gamePatchValue1546f0 = scale * 3.0f;
}

// 0x0009fed0
void CGame::Sleep(int elapsed, int limit)
{
    if (elapsed && limit)
    {
        int period = 1000 / limit;
        if (elapsed < period)
            ::Sleep((DWORD)period - (DWORD)elapsed - 1u);
    }
}

// 0x0009ff00
inline BYTE CGame::FindFreePlayerSlot()
{
    for (BYTE player = 2; player != 210; player++)
    {
        if (g_gameUsedPlayerSlots[player] != 1)
            return player;
    }
    return 0;
}

// 0x0009ff30
BYTE CGame::CountUsedPlayerSlots()
{
    BYTE count = 0;
    const BOOL* slot = g_gameUsedPlayerSlots + 2;
    int remaining = 208;
    do
    {
        if (*slot == 1)
            ++count;
        ++slot;
    }
    while (--remaining);
    return count;
}

// 0x0009ff50
CPlayerPed* CGame::NewPlayer(int model, float x, float y, float z, float rotation, DWORD, BOOL playerFlag)
{
    BYTE slot = FindFreePlayerSlot();
    if (!slot)
        return 0;
    CPlayerPed* ped = new CPlayerPed(slot, model, x, y, z, rotation);
    if (ped && ped->m_pPed)
    {
        g_gameUsedPlayerSlots[slot] = 1;
        if (playerFlag)
            GameSetPlayerFlag(slot, 1);
        else
            GameSetPlayerFlag(slot, 0);
    }
    // Native returns an allocated wrapper even when its GTA backend is null.
    return ped;
}

// 0x000a0050
BOOL CGame::RemovePed(CPlayerPed* ped)
{
    if (ped)
    {
        BYTE player = ped->m_bytePlayerNumber;
        delete ped;
        g_gameUsedPlayerSlots[player] = FALSE;
        return TRUE;
    }
    return FALSE;
}

// 0x000a0090
CVehicle* CGame::NewVehicle(int model, float x, float y, float z, float rotation, BOOL siren)
{
    // Native indexes this+model-0x122 without a model-range check.
    DWORD keepLoaded = 0;
    if (m_bKeepLoadedVehicleModels[model - 400])
        keepLoaded = 1;
    CVehicle* vehicle = new CVehicle(model, x, y, z, rotation, keepLoaded, siren);
    // Native dereferences even a null allocation; failed backend creation leaks this wrapper.
    return vehicle->m_pVehicle ? vehicle : 0;
}

// 0x000a0120
void CGame::SetEightByteName(const char* name)
{
    if (name && *name && strlen(name) <= 8)
        GameSetEightByteName(name);
}

// 0x000a0150
BOOL CGame::DeleteEntity(CEntity* entity)
{
    if (entity)
    {
        delete entity;
        return TRUE;
    }
    return FALSE;
}

// 0x000a0170
CObject* CGame::NewObject(int model, float x, float y, float z, VECTOR rotation, float drawDistance, BYTE firstHour, BYTE lastHour)
{
    return new CObject(model, x, y, z, rotation, drawDistance, 0, firstHour, lastHour);
}

// 0x000a0210
int CGame::GetWeaponModelIDFromWeapon(int weapon)
{
    return GameGetWeaponModelIDFromWeaponID(weapon);
}

// 0x000a0220
BOOL CGame::IsKeyPressed(int key)
{
    GTA_CONTROLSET* keys = GameGetInternalKeys();
    return *((WORD*)keys + key) != 0;
}

// 0x000a0240
float CGame::FindGroundZForCoord(float x, float y, float z)
{
    ScriptCommand(&get_ground_z, (double)x, (double)y, (double)z, &z);
    return z;
}

// 0x000a0280
void GameReleaseRenderResource()
{
    IUnknown* resource = *(IUnknown**)0xc8cfa4;
    g_gameLastReleasedResource = resource;
    if (resource)
    {
        resource->Release();
        *(IUnknown**)0xc8cfa4 = 0;
    }
}

// 0x000a02a0
void GameReacquireInputDevice()
{
    // GTA SA virtual addresses: DirectInput device slot and main HWND.
    g_gameLastReleasedResource = *(IUnknown**)0xc8cfa4;
    g_gameInputCooperativeWindow = *(HWND*)0xc97c1c;
    if (g_gameLastReleasedResource && g_gameInputCooperativeWindow)
    {
        // Native COM slots20/34/1C: Unacquire, SetCooperativeLevel, Acquire.
        IUnknown* device = g_gameLastReleasedResource;
        ((HRESULT(WINAPI*)(IUnknown*))(*(DWORD**)device)[8])(device);
        device = g_gameLastReleasedResource;
        ((HRESULT(WINAPI*)(IUnknown*, HWND, DWORD))(*(DWORD**)device)[13])(device, g_gameInputCooperativeWindow, 6);
        device = g_gameLastReleasedResource;
        ((HRESULT(WINAPI*)(IUnknown*))(*(DWORD**)device)[7])(device);
    }
}

// 0x000a02f0
void GameClearMouseDelta()
{
    *(DWORD*)0xb73424 = 0;
    *(DWORD*)0xb73428 = 0;
    // clang-format off
    CALL_GTA_CLEAR_MOUSE_DELTA()
    // clang-format on
}

// 0x000a0310
void GameUpdateMouse()
{
    // clang-format off
    CALL_GTA_UPDATE_MOUSE()
    // clang-format on
}

// 0x000a0320
void GameDisableMousePointers()
{
    memset((void*)0xb7340c, 0, 12);
    UnFuck((void*)0x53f47a, 4);
    UnFuck((void*)0x53f49a, 4);
    UnFuck((void*)0x53f4b3, 4);
    *(DWORD*)0x53f47a = (DWORD)&g_gameMouseDummy;
    *(DWORD*)0x53f49a = (DWORD)&g_gameMouseDummy;
    *(DWORD*)0x53f4b3 = (DWORD)&g_gameMouseDummy;
}

// 0x000a0370
void GameRestoreMousePointers()
{
    UnFuck((void*)0x53f47a, 4);
    UnFuck((void*)0x53f49a, 4);
    UnFuck((void*)0x53f4b3, 4);
    *(DWORD*)0x53f47a = 0xb73410;
    *(DWORD*)0x53f49a = 0xb73414;
    *(DWORD*)0x53f4b3 = 0xb7340c;
}

// 0x000a03c0
void GameDisableMouseCalls()
{
    UnFuck((void*)0x53f417, 5);
    memset((void*)0x53f417, 0x90, 5);
    UnFuck((void*)0x53f41f, 4);
    *(BYTE*)0x53f41f = 0x33;
    *(BYTE*)0x53f420 = 0xc0;
    *(BYTE*)0x53f421 = 0x0f;
    *(BYTE*)0x53f422 = 0x84;
}

// 0x000a0410
void CGame::ProcessInputDisabling()
{
    CGame* state = this;
    if (state->m_iCursorMode == 0)
    {
        if (state->m_iInputEnableWaitFrames == 0)
        {
            UnFuck((void*)0x541df5, 5);
            memcpy((void*)0x541df5, g_gameKeyCall, 5);
            if (iGtaVersion == 1)
            {
                UnFuck((void*)0x53f417, 5);
                memcpy((void*)0x53f417, g_gameMouseCallUS, 5);
            }
            else
            {
                UnFuck((void*)0x53f417, 5);
                memcpy((void*)0x53f417, g_gameMouseCallEU, 5);
            }
            GameRestoreMousePointers();
            // Native changes protection at +2, then writes the four-byte instruction.
            UnFuck((void*)0x53f421, 4);
            *(BYTE*)0x53f41f = 0x85;
            *(BYTE*)0x53f420 = 0xc0;
            *(BYTE*)0x53f421 = 0x0f;
            *(BYTE*)0x53f422 = 0x8c;
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            CALL_GTA_UPDATE_MOUSE()
            // clang-format on
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            // clang-format on
            UnFuck((void*)0x6194a0, 1);
            *(BYTE*)0x6194a0 = 0xe9;
            pD3DDevice->ShowCursor(FALSE);
            --state->m_iInputEnableWaitFrames;
        }
        else if (state->m_iInputEnableWaitFrames > 0)
            --state->m_iInputEnableWaitFrames;
    }
}

// 0x000a0530
void CGame::SetCursorMode(int mode, BOOL immediately)
{
    CGame* state = this;
    if (mode == 2)
    {
        UnFuck((void*)0x541df5, 5);
        memset((void*)0x541df5, 0x90, 5);
        GameDisableMouseCalls();
        *(DWORD*)0xb73424 = 0;
        *(DWORD*)0xb73428 = 0;
        // clang-format off
        CALL_GTA_CLEAR_MOUSE_DELTA()
        CALL_GTA_UPDATE_MOUSE()
        // clang-format on
        UnFuck((void*)0x6194a0, 1);
        *(BYTE*)0x6194a0 = 0xc3;
        pD3DDevice->ShowCursor(TRUE);
        state->m_iCursorMode = 2;
    }
    else if (mode == 1)
    {
        if (state->m_iCursorMode != 1)
        {
            UnFuck((void*)0x541df5, 5);
            memset((void*)0x541df5, 0x90, 5);
            state->m_iCursorMode = 1;
        }
    }
    else if (mode == 3)
    {
        if (state->m_iCursorMode != 3)
        {
            GameDisableMouseCalls();
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            CALL_GTA_UPDATE_MOUSE()
            // clang-format on
            UnFuck((void*)0x6194a0, 1);
            *(BYTE*)0x6194a0 = 0xc3;
            pD3DDevice->ShowCursor(TRUE);
            state->m_iCursorMode = 3;
        }
    }
    else if (mode == 4)
    {
        if (state->m_iCursorMode != 4)
        {
            GameDisableMousePointers();
            *(DWORD*)0xb73424 = 0;
            *(DWORD*)0xb73428 = 0;
            // clang-format off
            CALL_GTA_CLEAR_MOUSE_DELTA()
            CALL_GTA_UPDATE_MOUSE()
            // clang-format on
            UnFuck((void*)0x6194a0, 1);
            *(BYTE*)0x6194a0 = 0xc3;
            state->m_iCursorMode = 4;
        }
    }
    else if (mode == 0 && state->m_iCursorMode != 0)
    {
        state->m_iInputEnableWaitFrames = immediately ? 0 : 10;
        pD3DDevice->ShowCursor(FALSE);
        state->m_iCursorMode = 0;
    }
}

// 0x000a06d0
void CGame::InitGame()
{
    szGameTextMessage = (char*)calloc(1, 513);
    GameKeyStatesInit();
    GameAimSyncInit();
    GameResetRadarColors();
    if (!ApplyPreGamePatches())
    {
        MessageBoxA(0, "I can't determine your GTA version.\r\nSA-MP only supports GTA:SA v1.0 USA/EU", "Version Error", MB_ICONWARNING);
        ExitProcess(1);
    }
}

// 0x000a0720
void CGame::StartGame()
{
    ApplyInGamePatches();
    GameInstallHooks();
    InitScripting();
    GameInitializeAnimationKeys();
    *(DWORD*)0xc8d4c0 = 8;
    *(BYTE*)0xba6831 = 1;
    *(BYTE*)0xba67a4 = 0;
    *(BYTE*)0xba677b = 0;
}

// 0x000a0760
BOOL CGame::IsMenuActive()
{
    return *(DWORD*)0xba67a4 != 0;
}

// 0x000a0770
BOOL CGame::IsGameLoaded()
{
    return *(BYTE*)0xba6831 == 0;
}

// 0x000a0780
void CGame::RequestModel(int model, int loadingStream)
{
    (void)loadingStream;
    ScriptCommand(&request_model, model);
}

// 0x000a07a0
void CGame::LoadRequestedModels()
{
    ScriptCommand(&load_requested_models);
}

// Invalid IDs report TRUE. Preserve the inclusive upper bound and raw result.
// 0x000a07b0
BOOL CGame::IsModelLoaded(int model)
{
    if (model <= 20000 && model >= 0)
        return ScriptCommand(&is_model_available, model);
    return TRUE;
}

// 0x000a07e0
void CGame::RemoveModel(int model, BYTE force)
{
    if (model >= 0)
    {
        if (model >= 20000)
            return;
        if (force)
        {
            if (ScriptCommand(&is_model_available, model))
            {
                // GTA SA virtual address: 0x004089a0, cdecl model argument.
                // clang-format off
                __asm
                {
                    push model
                    mov edx, 0x4089a0
                    call edx
                    pop edx
                }
                // clang-format on
            }
        }
        else if (ScriptCommand(&is_model_available, model))
        {
            ScriptCommand(&release_model, model);
        }
    }
    else if (g_customModels && g_customModels->IsObjectEntry(model) && !GamePoolHasObjectModel(model))
    {
        g_customModels->ReleaseObjectEntry(model);
    }
}

// 0x000a0870
BOOL CGame::LoadModelNow(int model)
{
    DWORD offset = (DWORD)model * 20;
    if (model > 20000 || model < 0)
        return TRUE;
    if (ScriptCommand(&is_model_available, model))
        return TRUE;
    // GTA SA virtual addresses: request/load are direct cdecl backends here.
    // clang-format off
    __asm
    {
        push 2
        push model
        mov edx, 0x4087e0
        call edx
        pop edx
        pop edx
        push 0
        mov edx, 0x40ea10
        call edx
        pop edx
    }
    // clang-format on
    if (*(BYTE*)(0x8e4cd0 + offset) == 1)
    {
        if (*(BYTE*)(0x8e4cc6 + offset) & 2)
        {
            // clang-format off
            __asm
            {
                push model
                mov edx, 0x409c10
                call edx
                pop edx
                push model
                mov edx, 0x409c70
                call edx
                pop edx
            }
            // clang-format on
        }
        return TRUE;
    }
    return FALSE;
}

// 0x000a08f0
void CGame::SetWorldTime(int hour, int minute)
{
    // GTA SA virtual addresses: minute 0x00b70152, hour 0x00b70153.
    *(BYTE*)0xb70152 = (BYTE)minute;
    *(BYTE*)0xb70153 = (BYTE)hour;
    ScriptCommand(&set_current_time, hour, minute);
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a0920
void CGame::GetWorldTime(BYTE* hour, BYTE* minute)
{
    *minute = *(BYTE*)0xb70152;
    *hour = *(BYTE*)0xb70153;
}

// 0x000a0940
void CGame::ToggleThePassingOfTime(char enabled)
{
    UnFuck((void*)0x52cf10, 1);
    if (enabled)
    {
        *(BYTE*)0x52cf10 = 0x56;
        m_bClockEnabled = TRUE;
    }
    else
    {
        *(BYTE*)0x52cf10 = 0xc3;
        m_bClockEnabled = FALSE;
    }
}

// 0x000a0980
void CGame::SetWorldWeather(int weather)
{
    // GTA SA virtual addresses: 0x00c81318, 0x00c8131c, 0x00c81320.
    if (m_bClockEnabled)
        *(DWORD*)0xc81318 = weather;
    else
    {
        *(DWORD*)0xc81318 = weather;
        *(DWORD*)0xc8131c = weather;
        *(DWORD*)0xc81320 = weather;
    }
}

// 0x000a09a0
DWORD CGame::GetWeather()
{
    // GTA SA virtual address: raw weather DWORD.
    return *(DWORD*)0xc81318;
}

// 0x000a09b0
BYTE CGame::IsHudEnabled()
{
    return *(BYTE*)0xba6769;
}

// 0x000a09c0
void __stdcall GameStub000a09c0(int)
{
}

// 0x000a09d0
BOOL CGame::IsFrontendFlagBA6794Set()
{
    // GTA SA virtual address: frontend flag, normalized to BOOL.
    return *(BYTE*)0xba6794 != 0;
}

// 0x000a09e0
void CGame::SetFrontendFlagBA6794()
{
    // GTA SA virtual address: native writes exactly one byte.
    *(BYTE*)0xba6794 = 1;
}

// 0x000a09f0
void CGame::SetFrameLimiter(int value)
{
    m_iFrameLimiter = value;
    UnFuck((void*)0xc1704c, 4);
    *(DWORD*)0xc1704c = 200;
}

// 0x000a0a20
void CGame::SetMaxStats()
{
    // clang-format off
    __asm
    {
        mov eax, 0x4399d0
        call eax
        mov eax, 0x439940
        call eax
    }
    // clang-format on
    UnFuck((void*)0x55a070, 1);
    *(BYTE*)0x55a070 = 0xc3;
}

// 0x000a0a50
void CGame::DisableTrainTraffic()
{
    ScriptCommand(&enable_train_traffic, 0);
}

// 0x000a0a60
void CGame::RefreshStreamingAt(float x, float y)
{
    ScriptCommand(&g_gameRefreshRendererCommand, (double)x, (double)y);
}

// 0x000a0a90
void CGame::RequestAnimation(const char* name)
{
    ScriptCommand(&request_animation, name);
}

// 0x000a0ab0
DWORD CGame::IsAnimationLoaded(const char* name)
{
    return ScriptCommand(&is_animation_loaded, name);
}

// 0x000a0ad0
void CGame::ReleaseAnimation(const char* name)
{
    if (ScriptCommand(&is_animation_loaded, name))
        ScriptCommand(&release_animation, name);
}

// 0x000a0b00
void CGame::ToggleRadar(BOOL enabled)
{
    // GTA SA virtual address: radar-disable byte.
    *(BYTE*)0xbaa3fb = enabled == 0;
}

// 0x000a0b20
void CGame::DisplayGameText(const char* text, int time, int style)
{
    if (style <= 200)
    {
        ScriptCommand(&text_clear_all);
        *(DWORD*)szGameTextMessage = 0;
        strncpy(szGameTextMessage, text, 512);
        for (char* cursor = szGameTextMessage; *cursor; ++cursor)
        {
            if ((BYTE)*cursor >= 1 && (BYTE)*cursor < 32 && *cursor != '\n')
                *cursor = ' ';
        }
        // GTA SA virtual address: 0x0069f2b0, cdecl.
        // clang-format off
        __asm
        {
            push style
            push time
            push szGameTextMessage
            mov eax, 0x69f2b0
            call eax
            add esp, 12
        }
        // clang-format on
    }
}

// 0x000a0b80
void CGame::DisableRaceCheckpoint()
{
    if (m_checkpoints.m_dwRaceCheckpointHandle)
    {
        ScriptCommand(&destroy_racing_checkpoint, m_checkpoints.m_dwRaceCheckpointHandle);
        m_checkpoints.m_dwRaceCheckpointHandle = 0;
    }
    m_checkpoints.m_bRaceCheckpointsEnabled = 0;
}

// 0x000a0bb0
DWORD CGame::CreateRadarMarkerIcon(int icon, float x, float y, float z, DWORD color, int type)
{
    DWORD marker = 0;
    if (type == 0)
        ScriptCommand(&create_radar_marker_without_sphere, (double)x, (double)y, (double)z, icon, &marker);
    else if (type == 1)
        ScriptCommand(&g_gameCreateMarkerType1Command, (double)x, (double)y, (double)z, icon, &marker);
    else if (type == 2)
        ScriptCommand(&create_radar_marker_icon, (double)x, (double)y, (double)z, icon, &marker);
    else if (type == 3)
        ScriptCommand(&create_icon_marker_sphere, (double)x, (double)y, (double)z, icon, &marker);
    else
        ScriptCommand(&create_radar_marker_without_sphere, (double)x, (double)y, (double)z, icon, &marker);
    if (icon == 0)
    {
        if (color < 1004u)
        {
            ScriptCommand(&g_gameMarkerColorCommand, marker, color);
            ScriptCommand(&g_gameMarkerModeCommand, marker, 2);
        }
        else
        {
            ScriptCommand(&g_gameMarkerColorCommand, marker, color);
            ScriptCommand(&g_gameMarkerModeCommand, marker, 3);
        }
    }
    return marker;
}

// 0x000a0ce0
void CGame::DisableMarker(DWORD marker)
{
    ScriptCommand(&g_gameDeleteMarkerCommand, marker);
}

// 0x000a0d00
BYTE CGame::GetActiveInterior()
{
    DWORD interior;
    ScriptCommand(&g_gameCurrentInteriorCommand, &interior);
    return (BYTE)interior;
}

// 0x000a0d20
void CGame::UpdateFarClippingPlane()
{
    ENTITY_TYPE* ped = (ENTITY_TYPE*)GamePool_FindPlayerPed();
    if (ped)
    {
        DWORD interior;
        ScriptCommand(&g_gameCurrentInteriorCommand, &interior);
        if ((BYTE)interior == 0)
        {
            fFarClip = 1250.0f - ped->mat->pos.Z * 2.0f;
            if (fFarClip < 700.0f)
                fFarClip = 700.0f;
        }
        else
            fFarClip = 400.0f;
    }
    else
        fFarClip = 1250.0f;
}

// 0x000a0d90
void CGame::AddToLocalMoney(int amount)
{
    ScriptCommand(&add_to_player_money, 0, amount);
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a0db0
int CGame::GetLocalMoney()
{
    return *(int*)0xb7ce50;
}

// 0x000a0dc0
const char* CGame::GetWeaponName(int weapon)
{
    switch (weapon)
    {
        case 1:
            return "Brass Knuckles";
        case 2:
            return "Golf Club";
        case 3:
            return "Nite Stick";
        case 4:
            return "Knife";
        case 5:
            return "Baseball Bat";
        case 6:
            return "Shovel";
        case 7:
            return "Pool Cue";
        case 8:
            return "Katana";
        case 9:
            return "Chainsaw";
        case 10:
        case 11:
            return "Dildo";
        case 12:
        case 13:
            return "Vibrator";
        case 14:
            return "Flowers";
        case 15:
            return "Cane";
        case 16:
            return "Grenade";
        case 17:
            return "Teargas";
        case 18:
            return "Molotov";
        case 19:
        case 20:
        case 21:
        case 44:
        case 45:
        case 47:
        case 48:
        case 50:
        case 51:
        case 52:
            return "";
        case 22:
            return "Colt 45";
        case 23:
            return "Silenced Pistol";
        case 24:
            return "Desert Eagle";
        case 25:
            return "Shotgun";
        case 26:
            return "Sawn-off Shotgun";
        case 27:
            return "Combat Shotgun";
        case 28:
            return "UZI";
        case 29:
            return "MP5";
        case 30:
            return "AK47";
        case 31:
            return "M4";
        case 32:
            return "TEC9";
        case 33:
            return "Rifle";
        case 34:
            return "Sniper Rifle";
        case 35:
            return "Rocket Launcher";
        case 36:
            return "Heat Seaker";
        case 37:
            return "Flamethrower";
        case 38:
            return "Minigun";
        case 39:
            return "Satchel Explosives";
        case 40:
            return "Bomb";
        case 41:
            return "Spray Can";
        case 42:
            return "Fire Extinguisher";
        case 43:
            return "Camera";
        case 46:
            return "Parachute";
        case 49:
            return "Vehicle";
        case 53:
            return "Drowned";
        case 54:
            return "Splat";
        default:
            return "";
    }
}

// inlined counterpart of CGame::IsModelLoaded
#define GameIsModelLoaded(model) \
    ((model) <= 20000 && (model) >= 0 ? ScriptCommand(&is_model_available, (model)) : TRUE)

// 0x000a1010
DWORD CGame::CreatePickup(int model, int type, float x, float y, float z, DWORD* index)
{
    DWORD handle;
    if (!GameIsModelInfoValid(model))
        model = 18631;
    if (!GameIsModelLoaded(model))
    {
        ScriptCommand(&request_model, model);
        ScriptCommand(&load_requested_models);
        while (!GameIsModelLoaded(model))
            ::Sleep(1);
    }
    ScriptCommand(&create_pickup, model, type, (double)x, (double)y, (double)z, &handle);
    int pickupOffset = (handle & 0xffff) * 32;
    if (pickupOffset)
        pickupOffset /= 32;
    if (index)
        *index = pickupOffset;
    return handle;
}

// 0x000a10f0
DWORD CGame::CreateWeaponPickup(int model, int ammo, float x, float y, float z)
{
    DWORD handle;
    if (!GameIsModelLoaded(model))
    {
        ScriptCommand(&request_model, model);
        ScriptCommand(&load_requested_models);
        while (!GameIsModelLoaded(model))
            ::Sleep(5);
    }
    ScriptCommand(&create_pickup_with_ammo, model, 4, ammo, (double)x, (double)y, (double)z, &handle);
    return handle;
}

// 0x000a1190
IDirect3DDevice9* CGame::GetD3DDevice()
{
    // Legacy 0.2x source matches this native body; both RenderWare calls take no stack arguments.
    IDirect3DDevice9* device = 0;
    if (iGtaVersion == 1)
    {
        // clang-format off
        __asm mov edx,0x7f9d50
        __asm call edx
        __asm mov device,eax
        // clang-format on
    }
    else if (iGtaVersion == 2)
    {
        // clang-format off
        __asm mov edx,0x7f9d90
        __asm call edx
        __asm mov device,eax
        // clang-format on
    }
    return device;
}

// GTA's mouse routines are also called directly from the cursor handlers.
// clang-format off
// clang-format on

// 0x000a11d0
void CGame::RestartEverything()
{
    // GTA SA virtual addresses: restart flags and three no-argument backend calls.
    *(BYTE*)0xba67a5 = 1;
    *(BYTE*)0xba67a6 = 1;
    // clang-format off
    __asm
    {
        mov edx, 0x53c550
        call edx
        mov edx, 0x561aa0
        call edx
        mov edx, 0x53c680
        call edx
    }
    // clang-format on
    *(BYTE*)0xba6831 = 1;
}

// 0x000a1200
void* CGame::GetWeaponInfo(int weapon, int skill)
{
    // GTA SA virtual address: 0x00743c60, cdecl; raw backend pointer.
    void* info;
    // clang-format off
    __asm
    {
        push skill
        push weapon
        mov edx, 0x743c60
        call edx
        pop ecx
        pop ecx
        mov info, eax
    }
    // clang-format on
    return info;
}

// 0x000a1220
void CGame::SetGravity(float gravity)
{
    // GTA SA virtual address: 0x00863984; store raw float bits without x87 conversion.
    UnFuck((void*)0x863984, 4);
    *(DWORD*)0x863984 = *(DWORD*)&gravity;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a1240
void CGame::SetWantedLevel(BYTE level)
{
    *(BYTE*)0x58db60 = level;
}

// 0x000a1250
void CGame::SetGameTextCount(WORD value)
{
    *(WORD*)0xa44b68 = value;
}

// 0x000a1260
void CGame::DrawGangZone(const float* position, DWORD color)
{
    // GTA SA virtual addresses: radar flag0x00ba67a4 and cdecl draw0x005853d0.
    ((void(__cdecl*)(const float*, DWORD*, BYTE))0x5853d0)(position, &color, *(BYTE*)0xba67a4);
}

// 0x000a1280
void CGame::EnableClock(bool enable)
{
    char format[] = {'%', '0', '2', 'd', ':', '%', '0', '2', 'd', '\0'};
    UnFuck((void*)0x859a6c, 10);
    if (enable)
    {
        UnFuck((void*)0x52cf10, 1);
        *(BYTE*)0x52cf10 = 0x56;
        m_bClockEnabled = TRUE;
        memcpy((void*)0x859a6c, format, sizeof(format));
    }
    else
    {
        UnFuck((void*)0x52cf10, 1);
        *(BYTE*)0x52cf10 = 0xc3;
        m_bClockEnabled = FALSE;
        memset((void*)0x859a6c, 0, 10);
    }
}

// 0x000a1340
void CGame::EnableZoneNames(BYTE enabled)
{
    ScriptCommand(&enable_zone_names, (DWORD)enabled);
}

// 0x000a1360
void CGame::EnableStuntBonus(BYTE enabled)
{
    // GTA SA virtual address: 0x00a4a474.
    UnFuck((void*)0xa4a474, 4);
    *(DWORD*)0xa4a474 = enabled;
}

// 0x000a1380
void CGame::DisableEnterExits()
{
    // GTA SA virtual address: 0x0096a7d8; unchecked native array/count prefix.
    DWORD pool = *(DWORD*)0x96a7d8;
    DWORD entries = *(DWORD*)pool;
    int count = 0;
    int index = 0;
    // clang-format off
    __asm
    {
        mov ecx, pool
        mov eax, [ecx + 8]
        mov count, eax
    }
    // clang-format on
    BYTE* slot;
    while (index != count)
    {
        slot = (BYTE*)entries + 60 * index;
        // clang-format off
        __asm
        {
            mov eax, slot
            and word ptr [eax + 48], 0
        }
        // clang-format on
        ++index;
    }
}

// 0x000a13d0
void CGame::LoadScene(const char* name)
{
    // GTA SA virtual address: 0x005b8700, cdecl.
    // clang-format off
    __asm
    {
        push name
        mov ebx, 0x5b8700
        call ebx
        pop ebx
    }
    // clang-format on
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a13f0
DWORD CGame::GetUsedMemory()
{
    return *(DWORD*)0x8e4cb4;
}

// GTA SA virtual addresses: direct original game storage; no SA-MP-owned alias.
// 0x000a1400
DWORD CGame::GetStreamingMemory()
{
    return *(DWORD*)0x8a5a80;
}

// GTA SA virtual addresses: fixed range8E6C10..8E7C8C, stride20 (211 records).
// Tests the entire DWORD, never substitute a live vehicle-pool count.
// 0x000a1410
int CGame::CountLoadedVehicleModels()
{
    int count = 0;
    for (DWORD address = 0x8e6c10; address != 0x8e7c8c; address += 20)
    {
        if (*(DWORD*)address)
            ++count;
    }
    return count;
}

// 0x000a1430
void CGame::SetRequiredVehicleModels(BYTE* priorities)
{
    memset(m_bKeepLoadedVehicleModels, 0, sizeof(m_bKeepLoadedVehicleModels));
    int model = 400;
    do
    {
        if (model >= 0)
        {
            if (model < 20000 && ScriptCommand(&is_model_available, model))
                ScriptCommand(&release_model, model);
        }
        else if (g_customModels && g_customModels->IsObjectEntry(model) && !GamePoolHasObjectModel(model))
            g_customModels->ReleaseObjectEntry(model);
    }
    while (++model != 612);
    int models[212];
    int i = 0;
    do
    {
        models[i] = 400 + i;
    }
    while (++i != 212);
    for (int pass = 211; pass > 0; pass--)
    {
        for (int j = 0; j < pass; j++)
        {
            if (priorities[j + 1] > priorities[j])
            {
                BYTE priority = priorities[j];
                int model = models[j];
                priorities[j] = priorities[j + 1];
                models[j] = models[j + 1];
                priorities[j + 1] = priority;
                models[j + 1] = model;
            }
        }
    }
    i = 0;
    do
    {
        if (priorities[i] > 0)
        {
            int model = models[i];
            ScriptCommand(&request_model, model);
            ScriptCommand(&load_requested_models);
            m_bKeepLoadedVehicleModels[model - 400] = true;
        }
    }
    while (++i != 80);
}

// 0x000a1570
void CGame::SetTimer(DWORD value)
{
    if (m_bClockEnabled)
        return;
    // GTA SA virtual address: native timer word, upper two bits stripped.
    *(DWORD*)0xb7cb84 = value & 0x3fffffff;
    g_gameTimerOverridden = 1;
}

// 0x000a1590
int CGame::GetTimer()
{
    return *(int*)0xb7cb84;
}

// 0x000a15a0
DWORD CGame::GetRwObjectCount()
{
    return *(DWORD*)0xb71804;
}

// 0x000a15b0
void CGame::ApplyPreviewAnimation(DWORD first, DWORD second, BOOL useVehicle, int model, DWORD color)
{
    CVehicle* vehicle = 0;
    memset(g_gamePreviewPed, 0, sizeof(g_gamePreviewPed));
    // GTA SA virtual address: native permanent39-byte NOP patch, no restoration.
    UnFuck((void*)0x4e7529, 39);
    memset((void*)0x4e7529, 0x90, 39);
    PED_TYPE* local = GamePool_FindPlayerPed();
    if (useVehicle && model >= 400 && model < 612)
    {
        vehicle = new CVehicle(model, 0, 0, 0, 0, 0, 0);
        // Native does not handle a failed allocation before this call.
        vehicle->SetColor((int)color, -1);
        vehicle->Remove();
        // Native aliases within the same preview-ped storage, not new globals.
        // samp.dll RVAs: vehicle pointer0018f124, flags0018f004.
        g_gamePreviewPed[0x58c / 4] = (DWORD)vehicle->m_pVehicle;
        g_gamePreviewPed[0x46c / 4] |= 0x100;
    }
    if (local)
    {
        void* playerData = local->pPlayerInfo;
        // clang-format off
        // GTA SA virtual address: thiscall backend(receiver,A4,first,second).
        __asm {
            mov ecx,playerData
            mov eax,[ecx]
            lea ecx,[eax + 0x21c]
            push second
            push first
            push 0a4h
            mov edx,4e71e0h
            call edx
        }
        // clang-format on
    }
    if (vehicle)
        delete vehicle;
}

// 0x000a16c0
void CGame::LoadAnimationsAndModels()
{
    if (!ScriptCommand(&is_animation_loaded, "PARACHUTE"))
        ScriptCommand(&request_animation, "PARACHUTE");
    if (!ScriptCommand(&is_animation_loaded, "BAR"))
        ScriptCommand(&request_animation, "BAR");
    if (!ScriptCommand(&is_animation_loaded, "GANGS"))
        ScriptCommand(&request_animation, "GANGS");
    if (!ScriptCommand(&is_animation_loaded, "PAULNMAC"))
        ScriptCommand(&request_animation, "PAULNMAC");
    if (!ScriptCommand(&is_animation_loaded, "VENDING"))
        ScriptCommand(&request_animation, "VENDING");
    if (!ScriptCommand(&is_animation_loaded, "FIGHT_B"))
        ScriptCommand(&request_animation, "FIGHT_B");
    if (!ScriptCommand(&is_animation_loaded, "FIGHT_C"))
        ScriptCommand(&request_animation, "FIGHT_C");
    if (!ScriptCommand(&is_animation_loaded, "FIGHT_D"))
        ScriptCommand(&request_animation, "FIGHT_D");
    if (!ScriptCommand(&is_animation_loaded, "FIGHT_E"))
        ScriptCommand(&request_animation, "FIGHT_E");
    if (!ScriptCommand(&is_model_available, 3131))
        ScriptCommand(&request_model, 3131);
    if (!ScriptCommand(&is_model_available, 1485))
        ScriptCommand(&request_model, 1485);
    if (!ScriptCommand(&is_model_available, 1486))
        ScriptCommand(&request_model, 1486);
    if (!ScriptCommand(&is_model_available, 1543))
        ScriptCommand(&request_model, 1543);
    if (!ScriptCommand(&is_model_available, 1546))
        ScriptCommand(&request_model, 1546);
    if (!ScriptCommand(&is_model_available, 343))
        ScriptCommand(&request_model, 343);
    if (!ScriptCommand(&is_model_available, 342))
        ScriptCommand(&request_model, 342);
    if (!ScriptCommand(&is_model_available, 344))
        ScriptCommand(&request_model, 344);
    if (!ScriptCommand(&is_model_available, 330))
        ScriptCommand(&request_model, 330);
}

// 0x000a19a0
void CGame::LoadCollisionFile(const char* name)
{
    // GTA SA virtual address: 0x005b4e60, cdecl; native second argument is zero.
    // clang-format off
    __asm
    {
        push 0
        push name
        mov edx, 0x5b4e60
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

// 0x000a19c0
void CGame::LoadCullZone(const char* name)
{
    // GTA SA virtual address: 0x005b4b40, cdecl.
    // clang-format off
    __asm
    {
        push name
        mov edx, 0x5b4b40
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000a19e0
BOOL CGame::UsingGamepad()
{
    return *(BYTE*)0xba6818 != 0;
}

// 0x000a19f0
void CGame::DisableAutoAiming()
{
    // GTA SA virtual addresses: 0x0060dc50 and 0x0060e530..0x0060e532.
    UnFuck((void*)0x60dc50, 1);
    *(BYTE*)0x60dc50 = 0xc3;
    UnFuck((void*)0x60e530, 3);
    *(BYTE*)0x60e530 = 0xc2;
    *(BYTE*)0x60e531 = 8;
    *(BYTE*)0x60e532 = 0;
}

// 0x000a1a30
void CGame::ProcessFrameLimiter()
{
    DWORD now = RakNet::GetTime();
    if (!g_frameSampleTick)
    {
        *(DWORD*)0xb7cb5c = 0x3f800000;
        *(DWORD*)0xb7cb58 = 0x3f800000;
        g_gamePatchValue1546f0 = 3.0f;
        g_frameSampleTick = RakNet::GetTime();
        g_frameSleepTick = g_frameSampleTick;
        return;
    }
    UpdateKeyCycle();
    ++g_frameSampleCount;
    if ((LONG)(now - g_frameSampleTick) > 250)
    {
        LONG frames = (LONG)(g_frameSampleCount * 4u - 4u);
        g_frameScale = frames > 16 ? 50.0f / frames : 3.0f;
        float scale = g_frameScale;
        *(float*)0xb7cb5c = g_frameScale;
        *(float*)0xb7cb58 = scale;
        g_gamePatchValue1546f0 = scale * 3.0f;
        g_frameSampleTick = RakNet::GetTime();
        g_frameSampleCount = 0;
    }
    CPlayerPed* ped = FindPlayerPed();
    DWORD elapsed;
    if (ped && FindPlayerPed()->HasTaskType268())
    {
        if (*(BYTE*)0xba6794 && (DWORD)m_iFrameLimiter <= 45)
        {
            Sleep((int)(now - g_frameSleepTick), m_iFrameLimiter);
        }
        else
        {
            elapsed = now - g_frameSleepTick;
            if (elapsed && (LONG)elapsed < 22)
                ::Sleep(21u - elapsed);
        }
    }
    else
    {
        if (*(BYTE*)0xba6794)
        {
            elapsed = now - g_frameSleepTick;
            int limit = m_iFrameLimiter;
            if (elapsed && limit)
            {
                int period = 1000 / limit;
                if ((LONG)elapsed < period)
                {
                    ::Sleep((DWORD)period - elapsed - 1u);
                    g_frameSleepTick = RakNet::GetTime();
                    return;
                }
            }
        }
        else
        {
            elapsed = now - g_frameSleepTick;
            if (elapsed && (LONG)elapsed < 11)
                ::Sleep(10u - elapsed);
        }
    }
    g_frameSleepTick = RakNet::GetTime();
}

// 0x000a1bd0
void CGame::DisplayHud(BOOL enabled)
{
    if (enabled)
    {
        *(BYTE*)0xba6769 = 1;
        *(BYTE*)0xbaa3fb = 0;
    }
    else
    {
        *(BYTE*)0xba6769 = 0;
        *(BYTE*)0xbaa3fb = 1;
    }
}

// 0x000a1c00
void CGame::SetCheckpointInformation(const VECTOR* position, const VECTOR* size)
{
    GameCheckpointState* s = &m_checkpoints;
    s->m_vecCheckpointPos = *position;
    s->m_vecCheckpointExtent = *size;
    if (s->m_dwCheckpointMarker)
    {
        ScriptCommand(&g_gameDeleteMarkerCommand, s->m_dwCheckpointMarker);
        s->m_dwCheckpointMarker = 0;
        DWORD marker = 0;
        ScriptCommand(&create_radar_marker_without_sphere, (double)s->m_vecCheckpointPos.X, (double)s->m_vecCheckpointPos.Y, (double)s->m_vecCheckpointPos.Z, 0, &marker);
        ScriptCommand(&g_gameMarkerColorCommand, marker, 1005);
        ScriptCommand(&g_gameMarkerModeCommand, marker, 3);
        s->m_dwCheckpointMarker = marker;
    }
}

// 0x000a1cc0
void CGame::MakeRaceCheckpoint()
{
    GameCheckpointState* s = &m_checkpoints;
    if (s->m_dwRaceCheckpointHandle)
    {
        ScriptCommand(&destroy_racing_checkpoint, s->m_dwRaceCheckpointHandle);
        s->m_dwRaceCheckpointHandle = 0;
    }
    s->m_bRaceCheckpointsEnabled = 0;
    ScriptCommand(&create_racing_checkpoint, (DWORD)s->m_byteRaceType, (double)s->m_vecRaceCheckpointPos.X, (double)s->m_vecRaceCheckpointPos.Y,
                  (double)s->m_vecRaceCheckpointPos.Z, (double)s->m_vecRaceCheckpointNext.X, (double)s->m_vecRaceCheckpointNext.Y, (double)s->m_vecRaceCheckpointNext.Z,
                  (double)s->m_fRaceCheckpointSize, &s->m_dwRaceCheckpointHandle);
    s->m_bRaceCheckpointsEnabled = 1;
}

// 0x000a1d40
void CGame::UpdateCheckpoints()
{
    GameCheckpointState* s = &m_checkpoints;
    if (s->m_bCheckpointsEnabled)
    {
        CPlayerPed* ped = FindPlayerPed();
        if (ped)
        {
            ScriptCommand(&is_actor_near_point_3d, ped->m_dwGTAId, (double)s->m_vecCheckpointPos.X, (double)s->m_vecCheckpointPos.Y, (double)s->m_vecCheckpointPos.Z,
                          (double)s->m_vecCheckpointExtent.X, (double)s->m_vecCheckpointExtent.Y, (double)s->m_vecCheckpointExtent.Z, 1);
            if (!s->m_dwCheckpointMarker)
            {
                DWORD marker = 0;
                ScriptCommand(&create_radar_marker_without_sphere, (double)s->m_vecCheckpointPos.X, (double)s->m_vecCheckpointPos.Y, (double)s->m_vecCheckpointPos.Z, 0, &marker);
                ScriptCommand(&g_gameMarkerColorCommand, marker, 1005);
                ScriptCommand(&g_gameMarkerModeCommand, marker, 3);
                s->m_dwCheckpointMarker = marker;
            }
        }
    }
    else if (s->m_dwCheckpointMarker)
    {
        ScriptCommand(&g_gameDeleteMarkerCommand, s->m_dwCheckpointMarker);
        s->m_dwCheckpointMarker = 0;
    }
    if (s->m_bRaceCheckpointsEnabled)
    {
        if (FindPlayerPed() && !s->m_dwRaceCheckpointMarker)
        {
            DWORD marker = 0;
            ScriptCommand(&create_radar_marker_without_sphere, (double)s->m_vecRaceCheckpointPos.X, (double)s->m_vecRaceCheckpointPos.Y, (double)s->m_vecRaceCheckpointPos.Z, 0,
                          &marker);
            ScriptCommand(&g_gameMarkerColorCommand, marker, 1005);
            ScriptCommand(&g_gameMarkerModeCommand, marker, 3);
            s->m_dwRaceCheckpointMarker = marker;
        }
    }
    else if (s->m_dwRaceCheckpointMarker)
    {
        ScriptCommand(&g_gameDeleteMarkerCommand, s->m_dwRaceCheckpointMarker);
        if (s->m_dwRaceCheckpointHandle)
        {
            ScriptCommand(&destroy_racing_checkpoint, s->m_dwRaceCheckpointHandle);
            s->m_dwRaceCheckpointHandle = 0;
        }
        s->m_bRaceCheckpointsEnabled = 0;
        s->m_dwRaceCheckpointMarker = 0;
    }
}

// 0x000a1ee0
void CGame::ResetLocalMoney()
{
    // GTA SA virtual address: 0x00b7ce50; native abs/negation also preserves INT_MIN on x86.
    int money = *(int*)0xb7ce50;
    if (money)
    {
        if (money < 0)
            ScriptCommand(&add_to_player_money, 0, abs(money));
        else
            ScriptCommand(&add_to_player_money, 0, -money);
    }
}

// 0x000a1f20
void CGame::SetRaceCheckpointInformation(BYTE type, const VECTOR* position, const VECTOR* next, float size)
{
    m_checkpoints.m_vecRaceCheckpointPos = *position;
    m_checkpoints.m_vecRaceCheckpointNext = *next;
    m_checkpoints.m_fRaceCheckpointSize = size;
    m_checkpoints.m_byteRaceType = type;
    if (m_checkpoints.m_dwRaceCheckpointMarker)
    {
        ScriptCommand(&g_gameDeleteMarkerCommand, m_checkpoints.m_dwRaceCheckpointMarker);
        m_checkpoints.m_dwRaceCheckpointMarker = 0;
        DWORD marker = 0;
        ScriptCommand(&create_radar_marker_without_sphere, (double)m_checkpoints.m_vecRaceCheckpointPos.X, (double)m_checkpoints.m_vecRaceCheckpointPos.Y,
                      (double)m_checkpoints.m_vecRaceCheckpointPos.Z, 0, &marker);
        ScriptCommand(&g_gameMarkerColorCommand, marker, 1005);
        ScriptCommand(&g_gameMarkerModeCommand, marker, 3);
        m_checkpoints.m_dwRaceCheckpointMarker = marker;
    }
    MakeRaceCheckpoint();
}

// Eight bytes are read by the native getter; the wrapper also permits8 chars
// plus the terminating NUL. Longer native-helper overflow adjacency is unproven.

