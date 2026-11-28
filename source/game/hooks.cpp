#include "game/hooks.h"

#include "cmdprocs.h"
#include "exceptions.h"
#include "game/aimstuff.h"
#include "game/animation.h"
#include "game/building_removal.h"
#include "game/game.h"
#include "game/keystuff.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/scripting.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/actorpool.h"
#include "net/gangzonepool.h"
#include "net/localplayer.h"
#include "net/menupool.h"
#include "net/netgame.h"
#include "net/pickuppool.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"

#include <stdlib.h>
#include <string.h>

BYTE g_gameCustomModelHookJump[6] = {0xff, 0x25, 0xd7, 0x87, 0x40, 0x00};

CPlayerPool* g_hookDamagePlayerPool;

WORD g_hookDamagePlayerId = 0xffff;

DWORD g_hookVehicleDamageAttacker;

DWORD g_hookVehicleDamageReceiver;

DWORD g_hookVehicleDamageWord;

DWORD g_hookVehicleDamageBlocked;

DWORD g_hookVehicleDamageReturn;

void* g_hookBulletHitEntity;

PedBulletData g_hookBulletHitData;

CMatrix g_hookBulletInverseMatrix;

CMatrix g_hookBulletOrthoMatrix;

DWORD g_hookShotArguments[8];

CVector g_hookAdjustedShotPoint;

DWORD g_hookShotLineResult;

DWORD g_gameLoopAddress;

DWORD g_gameHookFarClipReturn;

BYTE g_gameHookJump00151a10[10] = {0xff, 0x25, 0x34, 0x39, 0x4d, 0x00, 0x90, 0x90, 0x90, 0x90};

BYTE g_gameHookJump00151a1c[7] = {0xff, 0x25, 0x09, 0x46, 0x4d, 0x00, 0x90};

BYTE g_gameHookJump0015197c[7] = {0xff, 0x25, 0xbb, 0x19, 0x69, 0x00, 0x90};

BYTE g_gameHookJump00151984[7] = {0xff, 0x25, 0xba, 0xb8, 0x63, 0x00, 0x90};

BYTE g_gameHookJump00151994[7] = {0xff, 0x25, 0xaa, 0x85, 0x43, 0x00, 0x90};

BYTE g_gameHookJump0015198c[7] = {0xff, 0x25, 0x79, 0x4a, 0x58, 0x00, 0x90};

BYTE g_gameHookJump001519b0[7] = {0xff, 0x25, 0xf1, 0xc8, 0x53, 0x00, 0x90};

BYTE g_gameHookJump001519b8[6] = {0xff, 0x25, 0xbc, 0x5a, 0x4b, 0x00};

BYTE g_gameHookJump001519e8[6] = {0xff, 0x25, 0x1b, 0x8b, 0x73, 0x00};

BYTE g_gameHookJump001519f0[6] = {0xff, 0x25, 0x5b, 0x88, 0x73, 0x00};

BYTE g_gameHookJump001519d4[9] = {0xff, 0x25, 0x43, 0x00, 0x6a, 0x00, 0x90, 0x90, 0x90};

BYTE g_gameHookJump00151a34[6] = {0xff, 0x25, 0x21, 0xc7, 0x59, 0x00};

BYTE g_gameHookJump00151a3c[7] = {0xff, 0x25, 0x84, 0x80, 0x53, 0x00, 0x90};

BYTE g_gameHookJump00151a44[9] = {0xff, 0x25, 0xa6, 0x34, 0x55, 0x00, 0x90, 0x90, 0x90};

BYTE g_gameHookJump00151a50[6] = {0xff, 0x25, 0x33, 0x34, 0x4b, 0x00};

BYTE g_gameHookJump00151a68[6] = {0xff, 0x25, 0xdb, 0x74, 0x56, 0x00};

DWORD g_hookRadarIndex;

DWORD g_hookCheatFunction;

DWORD g_hookCameraPed;

DWORD g_hookRenderEsi;

DWORD g_hookRenderEbx;

DWORD g_hookFreedBuffer;

DWORD g_hookKeepBuffer = 1;

DWORD g_hookCachedBuffer;

DWORD g_hookAllocateFunction = 0x7fb270;

DWORD g_hookSavedEsi;

DWORD g_hookRenderReturn;

BYTE g_hookRenderRestore[3] = {0xff, 0x52, 0x20};

DWORD g_hookSavedFontA;

DWORD g_hookSavedFontB;

DWORD g_hookHudScaleY;

float g_hookHudWidth;

float g_hookHudHeight;

BYTE g_hookHudAspectFix = 1;

const float g_hookHudAspectThreshold = 1.6f;

const float g_hookHudScaleNumerator = 0.00221999991f;

DWORD g_hookFogEnabled;

DWORD g_hookDisableFog;

DWORD g_hookCollisionPed;

DWORD g_hookSavedMatrix[16];

DWORD g_hookSavedSpeed[3];

DWORD g_hookHornArgument;

DWORD g_hookHornThis;

DWORD g_hookHornVehicle;

BYTE g_hookHornStatus;

DWORD g_hookAnimationReturn;

DWORD g_hookAnimationClump;

DWORD g_hookAnimationGroup;

DWORD g_hookAnimationId;

DWORD g_hookAnimationBlend;

DWORD g_hookAnimationPed;

DWORD g_hookAnimationLocalClump;

DWORD g_hookAnimationType;

DWORD g_hookQueuedAnimationGroup;

DWORD g_hookQueuedAnimationId;

DWORD g_hookQueuedAnimationBlend;

DWORD g_hookAnimationContinueA = 0x4d3aaa;

DWORD g_hookAnimationContinueB = 0x4d4617;

DWORD g_hookRenderObject;

BYTE g_hookObjectRestore[5] = {0xe8, 0x3c, 0xff, 0xff, 0xff};

DWORD g_hookSuppressAllMarkers;
BYTE g_hookCameraHudPrepared;

DWORD g_hookAudioSavedState;

DWORD g_hookAudioArgument0;

DWORD g_hookAudioArgument1;
CObjectPool* g_debugObjectPool;

WORD* g_hookCameraModeWord = (WORD*)0xb6f858;

BYTE g_hookSavedPlayer;

BYTE g_hookPlayerIndex;

DWORD g_hookPedControlThis;

DWORD g_hookWeaponResult;

DWORD g_hookRestoreSkills;

DWORD g_hookLocalPedControl;

DWORD g_hookRestoreKeys;

BYTE g_hookSavedCameraMode;

WORD g_hookSavedCameraModeWord;

DWORD g_hookVehicleProcess;

DWORD g_hookControlVehicle;

DWORD g_hookVehicleVtable;

DWORD g_hookVehicleKeys;

BYTE g_hookVehicleStatus;

DWORD g_hookVehicleLean;

DWORD g_hookVehicleLeanTarget;

int g_gameVehicleModel;

DWORD g_gameLinkedVehicle;

float g_gameVehicleDistanceSquared;

const float g_gameStreamingDistanceSquared = 40000.0f;

DWORD g_hookContactOther;

DWORD g_hookContactReturn;

DWORD g_hookSirenVehicle;

BYTE g_hookSirenResult;

DWORD g_hookSirenOnce;

WORD g_hookSirenVehicleId = 0xffff;

DWORD g_hookPedQueryThis;

DWORD g_hookPedQueryPed;

DWORD g_hookPickupBackend;

DWORD g_hookMenuTextResult;

CVector g_hookPassengerCameraPosition;

DWORD g_hookTrailerBackend;

CVehiclePool* g_hookTrailerPool;

WORD g_hookTrailerId;

CVehicle* g_hookTrailerVehicle;

DWORD g_hookObjectSavedStack;

DWORD g_hookObjectBackend;

DWORD g_hookObjectResult;

CObject* g_hookObjectRotationWrapper;

CObjectPool* g_hookObjectDrawPool;

DWORD g_hookObjectDrawBackend;

CObject* g_hookObjectDrawWrapper;

DWORD g_hookMaterialReturn;

DWORD g_hookMaterialBackend;

CPlayerPool* g_hookMaterialPlayerPool;

DWORD g_hookSurfingIndex;

CRemotePlayer* g_hookSurfingRemote;

GameEntityCollisionShape g_hookCollisionFirst;

GameEntityCollisionShape g_hookCollisionSecond;

BYTE g_hookCollisionResult;

const float g_hookCollisionBoundHigh = 3000.0f;

const float g_hookCollisionBoundLow = -3000.0f;

DWORD g_hookGate18F4D0;

DWORD g_hookRandomReturn;

DWORD g_hookVehicleSetClumpCaller;

DWORD g_hookCapturedObject;

const char g_hookGamepadAimFormat[] = "Joypad: %d LocalContext: %u UpdateCameraAim: %f %f %f";

DWORD g_hookPedAnimationRequestContinue = 0x4d4417;

DWORD g_hookResolveAnimationContinue = 0x4d3b30;

WORD g_hookResolvedAnimationIndex = 0xffff;

WORD g_hookVehicleFlagId = 0xffff;

DWORD g_hookCameraTargetThis;

DWORD g_hookSpeechForceAudible;

DWORD g_hookCapture0018E564;

DWORD g_hookSavedGunTaskParameter;

DWORD g_hookCapture0018E58C;

DWORD g_hookCapture0018E5C4;

DWORD g_hookCapture0018E5D8;

CVector g_hookAimRayTarget;

DWORD g_hookCapture0018E814;

DWORD g_hookCameraTargetSourceOut;

DWORD g_hookCapture0018E86C;

DWORD g_hookCameraTargetOriginY;

DWORD g_hookSpeechContext;

DWORD g_hookCapture0018E8D4;

DWORD g_hookCameraTargetDestinationOut;

DWORD g_hookSpeechFrontEnd;

CVector g_hookAimRayOrigin;

DWORD g_hookCameraTargetOriginX;

DWORD g_hookSpeechProbability;

DWORD g_hookDoorAnimationCaller;

DWORD g_hookCapture0018EAB0;

DWORD g_hookCapture0018EB1C;

DWORD g_hookCameraTargetOriginZ;

DWORD g_hookCapture0018EB78;

DWORD g_hookCapture0018EB8C;

DWORD g_hookSpeechOverrideSilence;

DWORD g_hookSpeechStartDelay;

DWORD g_hookCapture0018F34C;

DWORD g_hookCapture0018F350;

DWORD g_hookCapture0018F354;

DWORD g_hookCameraTargetRange;

DWORD g_hookCapture0018F368;

DWORD g_hookGunTaskResult;

DWORD g_hookCapture0018F558;

DWORD g_hookResolvedAnimationKey;

DWORD g_hookDoorAnimationPed;

DWORD g_hookVehicleFlagGameVehicle;

DWORD g_hookVehicleFlagPool;

DWORD g_hookVehicleFlagWrapper;

DWORD g_hookCapture0018F5E4;

DWORD g_hookGamepadInputThis;

DWORD g_hookGamepadAimVector;

DWORD g_hookGamepadAimThis;

CMatrix g_hookAimOffsetMatrix;

CMatrix g_hookMountedMatrix;

DWORD g_hookVisibilityCameraPosition[3] = {0x0, 0x0, 0x41700000};

BYTE g_hookVisibilityCheckOriginalCode[22] = {0x8b, 0xce, 0xe8, 0x79, 0x1, 0xfe, 0xff, 0x84, 0xc0, 0x74, 0xb5, 0x8b, 0xce, 0xe8, 0xe, 0xb7, 0x1c, 0x0, 0x84, 0xc0, 0x75, 0xaa};

WORD g_hookVisibilityBranchOriginalCode = 0x4774;

DWORD g_hookCapture0018E548;

DWORD g_hookCapture0018E54C;

DWORD g_hookSavedRendererCameraX;

DWORD g_hookSavedRendererCameraY;

DWORD g_hookSavedRendererCameraZ;

DWORD g_hookVehicleAimCamera;

DWORD g_hookCapture0018E92C;

DWORD g_hookStreamingFileBuffer;

DWORD g_hookVehicleAimInternalAim;

DWORD g_hookCapture0018F338;

DWORD g_hookStreamingThirdStackWord;

DWORD g_hookVisibilityDistanceOut;

DWORD g_hookCapture0018F358;

DWORD g_hookVehicleAimCaller;

DWORD g_hookCapture0018F364;

DWORD g_hookVehicleAimVehicle;

DWORD g_hookRemoteSkillTask;

DWORD g_hookStreamingModelId;

DWORD g_hookVisibilityOverrideEntity;

DWORD g_hookVisibilityEntity;

DWORD g_hookVisibilityResult;

DWORD g_clientRenderCaller;

DWORD g_clientRenderState;

DWORD g_clientRenderValue;

DWORD g_hookExitTask;

CVehiclePool* g_hookEventVehiclePool;

WORD g_hookEventVehicleId;

CVehicle* g_hookExitVehicle;

CLocalPlayer* g_hookEventLocalPlayer;

CMatrix g_hookExitMatrix;

DWORD g_hookExitTaskArgument = 0xffffffff;

const float g_hookTrainExitOffset = 2.5f;

DWORD g_hookQuitDeadline;

DWORD g_hookDamageResponse;

DWORD g_hookDamagePed;

DWORD g_hookPedControlField540;

CPlayerPool* g_hookFaultPlayerPool;

WORD g_hookFaultPlayerId = 0xffff;

CRemotePlayer* g_hookFaultRemotePlayer;

const BYTE g_hookPedRestoreA[6] = {0xd9, 0x96, 0x5c, 0x05, 0, 0};

const BYTE g_hookPedRestoreB[6] = {0xd9, 0x96, 0x5c, 0x05, 0, 0};

const BYTE g_hookPedRemoteRestore[5] = {0xe8, 0x17, 0x88, 0xff, 0xff};

const char g_hookPedExceptionLabel[10] = "playerped";

const char g_hookPedRemovedMessage[32] = "Removed player %u due to error.";

// GTA CWeather::Update adapter. No native caller has been established.

DWORD g_hookHudScaleX;

DWORD g_hookContactThis;

CVehicle* g_hookEnterVehicle;

const char g_hookPedSayFormat[] = "CPed::Say(%u,%u,%f,%u,%u,%u)";

DWORD g_clientPreviousRenderState;

DWORD g_hookIgnoreNextExit;

static int g_gameFastloadPreviousSplash = 1;

static void __cdecl GameHookFastloadAdvanceSplash()
{
    volatile int* splash = (volatile int*)0x8d093c;
    int current = *splash;
    g_gameFastloadPreviousSplash = current + 1;
    if (++current >= 7)
        current = 1;
    *splash = current;
}

void GameInstallFastloadHooks()
{
    const DWORD skipFastloadCall = g_gameVersion == 1 ? 0x748cf6 : 0x748d46;
    const DWORD forceFastloadStateAddress = g_gameVersion == 1 ? 0x748aa8 : 0x748af8;

    *(DWORD*)0xc8d4c0 = 5;
    UnFuck((void*)skipFastloadCall, 5);
    memset((void*)skipFastloadCall, 0x90, 5);
    UnFuck((void*)forceFastloadStateAddress, 10);
    memset((void*)forceFastloadStateAddress, 0x90, 6);
    static const BYTE forceFastloadState[] = {0xc7, 0x05, 0xc0, 0xd4, 0xc8, 0x00, 0x05, 0x00, 0x00, 0x00};
    memcpy((void*)forceFastloadStateAddress, forceFastloadState, sizeof(forceFastloadState));

    // skip the splash fade
    UnFuck((void*)0x590ae4, 5);
    static const BYTE skipSplashFade[] = {0xe9, 0xb5, 0x01, 0x00, 0x00};
    memcpy((void*)0x590ae4, skipSplashFade, sizeof(skipSplashFade));
    UnFuck((void*)0x590ade, 5);
    *(BYTE*)0x590ade = 0xe8;
    *(DWORD*)0x590adf = (DWORD)GameHookFastloadAdvanceSplash - 0x590ae3;
    *(BYTE*)0x590ae3 = 0x90;

    const DWORD previousSplashOperands[] = {0x590044, 0x59059d, 0x590b23, 0x590bf7, 0x590c6a};
    for (DWORD address : previousSplashOperands)
    {
        UnFuck((void*)address, sizeof(DWORD));
        *(DWORD*)address = (DWORD)&g_gameFastloadPreviousSplash;
    }

    static float fastloadTime = 0.1f;
    UnFuck((void*)0x590da6, sizeof(DWORD));
    *(DWORD*)0x590da6 = (DWORD)&fastloadTime;
    UnFuck((void*)0x5905b4, 5);
    memset((void*)0x5905b4, 0x90, 5);
    UnFuck((void*)0x590d9f, 5);
    static const BYTE skipLoadScreen[] = {0xc3, 0x90, 0x90, 0x90, 0x90};
    memcpy((void*)0x590d9f, skipLoadScreen, sizeof(skipLoadScreen));
}

__declspec(naked) void GameUpdateWeather()
{
    // clang-format off
    __asm {
        mov edx, 0x72b850
        call edx
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookValidateCustomModelIndex()
{
    // clang-format off
    __asm {
        cmp ebp,0
        jl custom_model_negative
        push esi
        push edi
        lea edi,[ebp+ebp*4]
        mov eax,0x4087f0
        jmp eax
    custom_model_negative:
        pop ebp
        pop ebx
        ret
    }
    // clang-format on
}

void GameInstallModelInfoHook()
{
    GameInstallHook(0x4087ea, (DWORD)GameHookValidateCustomModelIndex, 0x4087d7, g_gameCustomModelHookJump, 6);
}

// Raw installed callback: EAX returns the preview-ped backing storage.

__declspec(naked) void GameHookGetPreviewPedBuffer()
{
    // clang-format off
    __asm {
        mov eax,offset g_gamePreviewPed
        ret
    }
    // clang-format on
}

void GameInstallHook(DWORD address, DWORD function, DWORD storage, const BYTE* jumpCode, int size)
{
    DWORD oldProtect, ignored;
    VirtualProtect((void*)storage, 4, PAGE_EXECUTE_READWRITE, &oldProtect);
    *(DWORD*)storage = function;
    VirtualProtect((void*)storage, 4, oldProtect, &ignored);
    VirtualProtect((void*)address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    memcpy((void*)address, jumpCode, size);
    VirtualProtect((void*)address, size, oldProtect, &ignored);
}

static __declspec(naked) void* __cdecl GameOriginalLoadObjectInstance(const void*, const char*)
{
    __asm
    {
        push -1
        push 0x83c931
        mov eax, 0x538097
        jmp eax
    }
}

static void* __cdecl GameHookLoadObjectInstance(const void* instance, const char* name)
{
    void* entity = GameOriginalLoadObjectInstance(instance, name);
    if (entity)
    {
        const float* position = (const float*)instance;
        int model = *(const int*)((const BYTE*)instance + 0x1c);
        if (GameShouldSuppressMarker(model, position[0], position[1], position[2]))
            GameHideObjectEntity(entity);
    }
    return entity;
}

void GamePrepareHooks()
{
    DWORD local_8;
    DWORD local_4;

    UnFuck((void*)0x53eb13, 4);
    *(DWORD*)0x0053eb13 = g_gameLoopAddress - 0x53eb17;
    VirtualProtect((void*)0x0058fc53, 5, 0x40, &local_8);
    *(BYTE*)0x0058fc53 = 0xe8;
    *(DWORD*)0x0058fc54 = (DWORD)GameHookDrawScaledRadar - 0x58fc58;
    VirtualProtect((void*)0x0058fc53, 5, local_8, &local_4);
    VirtualProtect((void*)0x0058fbbf, 5, 0x40, &local_8);
    *(BYTE*)0x0058fbbf = 0xe8;
    *(DWORD*)0x0058fbc0 = (DWORD)GameHookDrawScaledCrosshair - 0x58fbc4;
    VirtualProtect((void*)0x0058fbbf, 5, local_8, &local_4);
    VirtualProtect((void*)0x0053c104, 5, 0x40, &local_8);
    *(BYTE*)0x0053c104 = 0xe8;
    *(DWORD*)0x0053c105 = (DWORD)GameHookUpdateCameraOwner - 0x53c109;
    VirtualProtect((void*)0x0053c104, 5, local_8, &local_4);
    VirtualProtect((void*)0x0053e981, 5, 0x40, &local_8);
    *(BYTE*)0x0053e981 = 0xe8;
    *(DWORD*)0x0053e982 = (DWORD)GameHookProcessMultiplayerFrame - 0x53e986;
    VirtualProtect((void*)0x0053e981, 5, local_8, &local_4);
    VirtualProtect((void*)0x0086d1b0, 4, 0x40, &local_8);
    *(DWORD*)0x0086d1b0 = (DWORD)GameHookOverrideFogDuringRender;
    VirtualProtect((void*)0x0086d1b0, 4, local_8, &local_4);
    VirtualProtect((void*)0x0086c0f0, 4, 0x40, &local_8);
    *(DWORD*)0x0086c0f0 = (DWORD)GameHookOverrideFogDuringRender;
    VirtualProtect((void*)0x0086c0f0, 4, local_8, &local_4);
    VirtualProtect((void*)0x0086c168, 4, 0x40, &local_8);
    *(DWORD*)0x0086c168 = (DWORD)GameHookOverrideFogDuringRender;
    VirtualProtect((void*)0x0086c168, 4, local_8, &local_4);
    VirtualProtect((void*)0x0086c248, 4, 0x40, &local_8);
    *(DWORD*)0x0086c248 = (DWORD)GameHookOverrideFogDuringRender;
    VirtualProtect((void*)0x0086c248, 4, local_8, &local_4);
    VirtualProtect((void*)0x0086c3a0, 4, 0x40, &local_8);
    *(DWORD*)0x0086c3a0 = (DWORD)GameHookOverrideFogDuringRender;
    VirtualProtect((void*)0x0086c3a0, 4, local_8, &local_4);
    VirtualProtect((void*)0x0053e930, 5, 0x40, &local_8);
    *(BYTE*)0x0053e930 = 0xe8;
    *(DWORD*)0x0053e931 = (DWORD)GameHookYieldBeforeWorldUpdate - 0x53e935;
    VirtualProtect((void*)0x0053e930, 5, local_8, &local_4);
    return;
}

// CAnimBlendAssocGroup::CopyAnimation: an animation without a hierarchy crashes
// the game, replace it with the closest valid one of the same group.
static int __cdecl GameFixCopyAnimationId(BYTE* group, int animId)
{
    BYTE* associations = group ? *(BYTE**)(group + 4) : NULL;
    if (!associations)
        return animId;

    int numAnimations = *(int*)(group + 8);
    int idOffset = *(int*)(group + 12);
    int useAnimId = animId - idOffset;

    if (*(DWORD*)(associations + useAnimId * 0x14 + 0x10) == 0)
    {
        int newAnimId = useAnimId;
        for (int i = 0; i < numAnimations; i++)
        {
            if (*(DWORD*)(associations + i * 0x14 + 0x10) && (abs(useAnimId - i) < abs(useAnimId - newAnimId) || newAnimId == useAnimId))
                newAnimId = i;
        }
        useAnimId = newAnimId;
    }
    return useAnimId + idOffset;
}

// 0x5d9a6e: material without envmap plugin data in the vehicle render callback.
static __declspec(naked) void GameHookGuardEnvMapMaterial()
{
    // clang-format off
    __asm { mov eax,[esp+0x18]
        test eax,eax
        je cont
        mov eax,dword ptr ds:[0x8d12cc]
        mov ecx,[eax+esi]
        test ecx,ecx
        jne cont
        xor ecx,ecx
    cont:
        push 0x5d9a74
        ret }
    // clang-format on
}

// 0x6b18b0: vehicle without colmodel, coldata or suspension lines.
static __declspec(naked) void GameHookGuardVehicleSuspensionLines()
{
    // clang-format off
    __asm { test eax,eax
        je cont
        mov eax,[eax+0x2c]
        test eax,eax
        je cont
        mov ebx,[eax+0x10]
        test ebx,ebx
        je cont
        mov cl,byte ptr [esi+0x429]
        push 0x6b18b9
        ret
    cont:
        push 0x6b3775
        ret }
    // clang-format on
}

// 0x5df949: ped model info without the data SetPedPositionInCar needs.
// Goes through GameGetModelInfo because the model info table is relocated.
static __declspec(naked) void GameHookGuardPedPositionInCarModel()
{
    // clang-format off
    __asm { push eax
        push ecx
        push edx
        push ecx
        call GameGetModelInfo
        mov edi,eax
        pop edx
        pop ecx
        pop eax
        test edi,edi
        je cont
        cmp dword ptr [edi+0x5c],0
        je cont
        push 0x5df950
        ret
    cont:
        pop edi
        push 0x5dfcc4
        ret }
    // clang-format on
}

// 0x4d1750: FrameUpdateCallBackSkinnedWithVelocityExtraction without anim data.
static __declspec(naked) void GameHookGuardSkinnedAnimVelocity()
{
    // clang-format off
    __asm { test ecx,ecx
        je cont
        mov eax,[ecx+0x10]
        test eax,eax
        push 0x4d1755
        ret
    cont:
        push 0x4d1a44
        ret }
    // clang-format on
}

// 0x417bf8: CCollision::ProcessVerticalLine with a model without colmodel.
static __declspec(naked) void GameHookGuardColModelVerticalLine()
{
    // clang-format off
    __asm { test ecx,ecx
        je cont
        mov esi,[ecx+0x2c]
        test esi,esi
        push 0x417bfd
        ret
    cont:
        push 0x417bff
        ret }
    // clang-format on
}

// 0x73485d: 2dfx atomic callback without the 2dfx plugin.
static __declspec(naked) void GameHookGuard2dEffectPlugin()
{
    // clang-format off
    __asm { test ecx,ecx
        je cont
        mov ecx,[edx+ecx]
        test ecx,ecx
        push 0x734862
        ret
    cont:
        push 0x734871
        ret }
    // clang-format on
}

// 0x4d2c62: FrameUpdateCallBackSkinned without anim data.
static __declspec(naked) void GameHookGuardSkinnedAnim()
{
    // clang-format off
    __asm { test ecx,ecx
        je cont
        mov eax,[ecx+0x10]
        test eax,eax
        push 0x4d2c67
        ret
    cont:
        push 0x4d2e03
        ret }
    // clang-format on
}

// 0x4d464e: invalid result of CAnimBlendAssocGroup::GetAnimation (0x4ce090).
static __declspec(naked) void GameHookGuardAnimCacheRemoval()
{
    // clang-format off
    __asm { cmp eax,0x2480
        jb cont
        mov al,byte ptr [eax+0xa]
        shr al,5
        push 0x4d4654
        ret
    cont:
        push 0x4d4764
        ret }
    // clang-format on
}

// 0x4c7dad: GetWheelPosn for a vehicle without the wheel frame.
static __declspec(naked) void GameHookGuardWheelFrame()
{
    // clang-format off
    __asm { cmp ebp,0
        je cont
        mov edx,[ebp+0x40]
        mov eax,[esp+0x10]
        push 0x4c7db4
        ret
    cont:
        mov edx,0
        mov eax,[esp+0x10]
        mov [eax],edx
        mov [eax+4],edx
        pop esi
        mov [eax+8],edx
        pop ebp
        ret 0xc }
    // clang-format on
}

// 0x648ee0: CTaskSimpleCarFallOut::FinishAnimFallOutCB with an already destroyed
// task (the task destructor doesn't unregister the finish callback).
static __declspec(naked) void GameHookGuardFallOutFinishTask()
{
    // clang-format off
    __asm { mov eax,[esp+8]
        test eax,eax
        je skip
        cmp dword ptr [eax],0x86efd0
        jne skip
        mov ecx,[eax+0x10]
        push 0x648ee7
        ret
    skip:
        ret }
    // clang-format on
}

// 0x4cef08: CAnimBlendAssociation::Init with an invalid animation array.
static __declspec(naked) void GameHookGuardAssociationInit()
{
    // clang-format off
    __asm { mov edx,[edi+0xc]
        cmp edx,0x480
        jb altcode
    lp1:
        mov edx,[edi+0xc]
        mov edx,[edx+eax*4]
        mov ebx,[esi+0x10]
        mov [ebx+ecx+0x10],edx
        mov edx,[esi+0x10]
        mov [edx+ecx+0x14],esi
        movsx edx,word ptr [esi+0xc]
        inc eax
        add ecx,0x18
        cmp eax,edx
        jl lp1
        push 0x4cef25
        ret
    altcode:
        mov edx,0
        mov ebx,[esi+0x10]
        mov [ebx+ecx+0x10],edx
        mov [ebx+ecx+0x14],edx
        movsx edx,word ptr [esi+0xc]
        inc eax
        add ecx,0x18
        cmp eax,edx
        jl altcode
        push 0x4cef25
        ret }
    // clang-format on
}

// 0x6e3d10: door index out of range.
static __declspec(naked) void GameHookClampCarDoorIndex()
{
    // clang-format off
    __asm { mov edx,[esp+8]
        cmp edx,16
        jb ok
        mov edx,0
        mov [esp+8],edx
    ok:
        mov edx,[esp+8]
        lea eax,[edx+edx*2]
        push 0x6e3d17
        ret }
    // clang-format on
}

// 0x646026: car door opening callback after the vehicle is gone.
static __declspec(naked) void GameHookGuardOpenDoorFinishVehicle()
{
    // clang-format off
    __asm { mov eax,[esi+0x10]
        cmp eax,0
        jz fix
        lea eax,[esp+0x10]
        push eax
        push 0x64602b
        ret
    fix:
        pop esi
        pop ecx
        ret }
    // clang-format on
}

// 0x739fa0: CShotInfo::Update for a shot whose creator has no intelligence.
static __declspec(naked) void GameHookGuardShotCreator()
{
    // clang-format off
    __asm { cmp ebx,0x130
        jz fix
        mov edi,[ebx+ebp*4]
        dec ebp
        test edi,edi
        push 0x739fa6
        ret
    fix:
        mov edi,0
        dec ebp
        test edi,edi
        push 0x739fa6
        ret }
    // clang-format on
}

// 0x4ce130: CAnimBlendAssocGroup::CopyAnimation, picks a valid animation id.
static __declspec(naked) void GameHookSubstituteInvalidAnimId()
{
    // clang-format off
    __asm { pushad
        push [esp+32+4*1]
        push ecx
        call GameFixCopyAnimationId
        add esp,4*2
        mov [esp+32+4*1],eax
        popad
        mov eax,fs:0
        push 0x4ce136
        ret }
    // clang-format on
}

void GameInstallHooks()
{
    DWORD local_8;
    DWORD local_4;

    GamePrepareHooks();
    GameInstallHook(0x4d3aa0, (DWORD)GameHookAddPedAnimation, 0x4d3934, g_gameHookJump00151a10, 10);
    GameInstallHook(0x4d4610, (DWORD)GameHookBlendPedAnimation, 0x4d4609, g_gameHookJump00151a1c, 7);
    VirtualProtect((void*)0x0086d190, 4, 0x40, &local_8);
    *(DWORD*)0x0086d190 = (DWORD)GameHookProcessPedControl;
    VirtualProtect((void*)0x0086d190, 4, local_8, &local_4);
    VirtualProtect((void*)0x0086c0d0, 4, 0x40, &local_8);
    *(DWORD*)0x0086c0d0 = (DWORD)GameHookPreservePedTransform;
    VirtualProtect((void*)0x0086c0d0, 4, local_8, &local_4);
    VirtualProtect((void*)0x0086d744, 4, 0x40, &local_8);
    *(DWORD*)0x0086d744 = (DWORD)GameHookProcessRemoteGunTask;
    VirtualProtect((void*)0x0086d744, 4, local_8, &local_4);
    VirtualProtect((void*)0x007330a2, 5, 0x40, &local_8);
    *(BYTE*)0x007330a2 = 0xe8;
    *(DWORD*)0x007330a3 = (DWORD)GameHookApplyRemoteWeaponSkills - 0x7330a7;
    VirtualProtect((void*)0x007330a2, 5, local_8, &local_4);
    VirtualProtect((void*)0x0086d194, 4, 0x40, &local_8);
    *(DWORD*)0x0086d194 = (DWORD)GameHookGuardPhysicalProcessCollision;
    VirtualProtect((void*)0x0086d194, 4, local_8, &local_4);
    VirtualProtect((void*)0x005689fd, 5, 0x40, &local_8);
    *(BYTE*)0x005689fd = 0xe8;
    *(DWORD*)0x005689fe = (DWORD)GameHookUpdateSurfingAttachment - 0x568a02;
    VirtualProtect((void*)0x005689fd, 5, local_8, &local_4);
    VirtualProtect((void*)0x0053ea03, 5, 0x40, &local_8);
    *(BYTE*)0x0053ea03 = 0xe8;
    *(DWORD*)0x0053ea04 = (DWORD)GameHookPostProcessRemotePeds - 0x53ea08;
    VirtualProtect((void*)0x0053ea03, 5, local_8, &local_4);
    VirtualProtect((void*)0x00871148, 4, 0x40, &local_8);
    *(DWORD*)0x00871148 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x00871148, 4, local_8, &local_4);
    VirtualProtect((void*)0x008721c8, 4, 0x40, &local_8);
    *(DWORD*)0x008721c8 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x008721c8, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871388, 4, 0x40, &local_8);
    *(DWORD*)0x00871388 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x00871388, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871970, 4, 0x40, &local_8);
    *(DWORD*)0x00871970 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x00871970, 4, local_8, &local_4);
    VirtualProtect((void*)0x008716a8, 4, 0x40, &local_8);
    *(DWORD*)0x008716a8 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x008716a8, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871550, 4, 0x40, &local_8);
    *(DWORD*)0x00871550 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x00871550, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871800, 4, 0x40, &local_8);
    *(DWORD*)0x00871800 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x00871800, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871b10, 4, 0x40, &local_8);
    *(DWORD*)0x00871b10 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x00871b10, 4, local_8, &local_4);
    VirtualProtect((void*)0x00872398, 4, 0x40, &local_8);
    *(DWORD*)0x00872398 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x00872398, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871c50, 4, 0x40, &local_8);
    *(DWORD*)0x00871c50 = (DWORD)GameHookProcessRemoteVehicleControl;
    VirtualProtect((void*)0x00871c50, 4, local_8, &local_4);
    VirtualProtect((void*)0x00501b1d, 5, 0x40, &local_8);
    *(BYTE*)0x00501b1d = 0xe8;
    *(DWORD*)0x00501b1e = (DWORD)GameHookHandleVehicleHorn - 0x501b22;
    VirtualProtect((void*)0x00501b1d, 5, local_8, &local_4);
    VirtualProtect((void*)0x00501b42, 5, 0x40, &local_8);
    *(BYTE*)0x00501b42 = 0xe8;
    *(DWORD*)0x00501b43 = (DWORD)GameHookHandleVehicleHorn - 0x501b47;
    VirtualProtect((void*)0x00501b42, 5, local_8, &local_4);
    VirtualProtect((void*)0x00501fc2, 5, 0x40, &local_8);
    *(BYTE*)0x00501fc2 = 0xe8;
    *(DWORD*)0x00501fc3 = (DWORD)GameHookHandleVehicleHorn - 0x501fc7;
    VirtualProtect((void*)0x00501fc2, 5, local_8, &local_4);
    VirtualProtect((void*)0x00502067, 5, 0x40, &local_8);
    *(BYTE*)0x00502067 = 0xe8;
    *(DWORD*)0x00502068 = (DWORD)GameHookHandleVehicleHorn - 0x50206c;
    VirtualProtect((void*)0x00502067, 5, local_8, &local_4);
    VirtualProtect((void*)0x005021ae, 5, 0x40, &local_8);
    *(BYTE*)0x005021ae = 0xe8;
    *(DWORD*)0x005021af = (DWORD)GameHookHandleVehicleHorn - 0x5021b3;
    VirtualProtect((void*)0x005021ae, 5, local_8, &local_4);
    VirtualProtect((void*)0x005869bf, 5, 0x40, &local_8);
    *(BYTE*)0x005869bf = 0xe8;
    *(DWORD*)0x005869c0 = (DWORD)GameHookDrawGangZones - 0x5869c4;
    VirtualProtect((void*)0x005869bf, 5, local_8, &local_4);
    VirtualProtect((void*)0x005759e4, 5, 0x40, &local_8);
    *(BYTE*)0x005759e4 = 0xe8;
    *(DWORD*)0x005759e5 = (DWORD)GameHookDrawGangZones - 0x5759e9;
    VirtualProtect((void*)0x005759e4, 5, local_8, &local_4);
    VirtualProtect((void*)0x00609a4e, 5, 0x40, &local_8);
    *(BYTE*)0x00609a4e = 0xe8;
    *(DWORD*)0x00609a4f = (DWORD)GameHookMarkRemotePedState - 0x609a53;
    VirtualProtect((void*)0x00609a4e, 5, local_8, &local_4);
    VirtualProtect((void*)0x004579c6, 5, 0x40, &local_8);
    *(BYTE*)0x004579c6 = 0xe9;
    *(DWORD*)0x004579c7 = (DWORD)GameHookNotifyPickupCollected - 0x4579cb;
    VirtualProtect((void*)0x004579c6, 5, local_8, &local_4);
    VirtualProtect((void*)0x0073c252, 5, 0x40, &local_8);
    *(BYTE*)0x0073c252 = 0xe9;
    *(DWORD*)0x0073c253 = (DWORD)GameHookSetLocalCameraFlags - 0x73c257;
    VirtualProtect((void*)0x0073c252, 5, local_8, &local_4);
    VirtualProtect((void*)0x0073ace2, 5, 0x40, &local_8);
    *(BYTE*)0x0073ace2 = 0xe8;
    *(DWORD*)0x0073ace3 = (DWORD)GameHookDisableSniperCameraShake - 0x73ace7;
    VirtualProtect((void*)0x0073ace2, 5, local_8, &local_4);
    VirtualProtect((void*)0x006f8cf8, 5, 0x40, &local_8);
    *(BYTE*)0x006f8cf8 = 0xe8;
    *(DWORD*)0x006f8cf9 = (DWORD)GameHookPreserveTrainSpeedOnDerailment - 0x6f8cfd;
    VirtualProtect((void*)0x006f8cf8, 5, local_8, &local_4);
    GameInstallHook(0x6402f0, (DWORD)GameHookNotifyVehicleEnter, 0x6919bb, g_gameHookJump0015197c, 7);
    GameInstallHook(0x63b8c0, (DWORD)GameHookNotifyVehicleExit, 0x63b8ba, g_gameHookJump00151984, 7);
    GameInstallHook(0x438576, (DWORD)GameHookDisableCheatProcessing, 0x4385aa, g_gameHookJump00151994, 7);
    GameInstallHook(0x584770, (DWORD)GameHookTranslateRadarColor, 0x584a79, g_gameHookJump0015198c, 7);
    GameInstallHook(0x53c900, (DWORD)GameHookDeferGameShutdown, 0x53c8f1, g_gameHookJump001519b0, 7);
    GameInstallHook(0x4b5ac0, (DWORD)GameHookNotifyPedDamage, 0x4b5abc, g_gameHookJump001519b8, 6);
    VirtualProtect((void*)0x004d41c0, 5, 0x40, &local_8);
    *(BYTE*)0x004d41c0 = 0xe9;
    *(DWORD*)0x004d41c1 = (DWORD)GameHookGuardAnimationDecompression - 0x4d41c5;
    VirtualProtect((void*)0x004d41c0, 5, local_8, &local_4);
    VirtualProtect((void*)0x004e7427, 5, 0x40, &local_8);
    *(BYTE*)0x004e7427 = 0xe8;
    *(DWORD*)0x004e7428 = (DWORD)GameHookGetPreviewPedBuffer - 0x4e742c;
    VirtualProtect((void*)0x004e7427, 5, local_8, &local_4);
    GameInstallHook(0x738f3a, (DWORD)GameHookGuardMissingRenderMaterial, 0x738b1b, g_gameHookJump001519e8, 6);
    GameInstallHook(0x738877, (DWORD)GameHookFilterRenderStateType, 0x73885b, g_gameHookJump001519f0, 6);
    GameInstallHook(0x6a0050, (DWORD)GameHookResolveMultiplayerMenuText, 0x6a0043, g_gameHookJump001519d4, 9);
    VirtualProtect((void*)0x006fded6, 5, 0x40, &local_8);
    *(BYTE*)0x006fded6 = 0xe8;
    *(DWORD*)0x006fded7 = (DWORD)GameHookAllocateCachedRenderBuffer - 0x6fdedb;
    VirtualProtect((void*)0x006fded6, 5, local_8, &local_4);
    if (g_gameVersion == 1)
    {
        GameInstallHook(0x7fb020, (DWORD)GameHookPreserveCachedRenderBuffer, 0x59c721, g_gameHookJump00151a34, 6);
        g_gameHookFarClipReturn = 0x7fb026;
    }
    else
    {
        GameInstallHook(0x7fb060, (DWORD)GameHookPreserveCachedRenderBuffer, 0x59c721, g_gameHookJump00151a34, 6);
        g_gameHookFarClipReturn = 0x7fb066;
    }
    VirtualProtect((void*)0x006d0e7e, 5, 0x40, &local_8);
    *(BYTE*)0x006d0e7e = 0xe8;
    *(DWORD*)0x006d0e7f = (DWORD)GameHookCaptureRenderEsi - 0x6d0e83;
    VirtualProtect((void*)0x006d0e7e, 5, local_8, &local_4);
    VirtualProtect((void*)0x00866fa8, 4, 0x40, &local_8);
    *(DWORD*)0x00866fa8 = (DWORD)GameHookApplyCustomObjectMaterials;
    VirtualProtect((void*)0x00866fa8, 4, local_8, &local_4);
    VirtualProtect((void*)0x00586c0a, 5, 0x40, &local_8);
    *(BYTE*)0x00586c0a = 0xe8;
    *(DWORD*)0x00586c0b = (DWORD)GameHookGetContextPlayerSpeed - 0x586c0f;
    VirtualProtect((void*)0x00586c0a, 5, local_8, &local_4);
    GameInstallHook(0x538090, (DWORD)GameHookLoadObjectInstance, 0x538084, g_gameHookJump00151a3c, 7);
    VirtualProtect((void*)0x00718599, 5, 0x40, &local_8);
    *(BYTE*)0x00718599 = 0xe8;
    *(DWORD*)0x0071859a = (DWORD)GameHookAdjustFontScale - 0x71859e;
    VirtualProtect((void*)0x00718599, 5, local_8, &local_4);
    VirtualProtect((void*)0x00866f7c, 4, 0x40, &local_8);
    *(DWORD*)0x00866f7c = (DWORD)GameHookPatchRenderCallback;
    VirtualProtect((void*)0x00866f7c, 4, local_8, &local_4);
    VirtualProtect((void*)0x00866f80, 4, 0x40, &local_8);
    *(DWORD*)0x00866f80 = (DWORD)GameHookRenderCustomObjects;
    VirtualProtect((void*)0x00866f80, 4, local_8, &local_4);
    VirtualProtect((void*)0x008585e8, 4, 0x40, &local_8);
    *(DWORD*)0x008585e8 = (DWORD)GameHookRenderCustomObjects;
    VirtualProtect((void*)0x008585e8, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871218, 4, 0x40, &local_8);
    *(DWORD*)0x00871218 = (DWORD)GameHookHandleVehicleTowLink;
    VirtualProtect((void*)0x00871218, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871778, 4, 0x40, &local_8);
    *(DWORD*)0x00871778 = (DWORD)GameHookHandleVehicleTowLink;
    VirtualProtect((void*)0x00871778, 4, local_8, &local_4);
    VirtualProtect((void*)0x008718d0, 4, 0x40, &local_8);
    *(DWORD*)0x008718d0 = (DWORD)GameHookHandleVehicleTowLink;
    VirtualProtect((void*)0x008718d0, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871a40, 4, 0x40, &local_8);
    *(DWORD*)0x00871a40 = (DWORD)GameHookHandleVehicleTowLink;
    VirtualProtect((void*)0x00871a40, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871be0, 4, 0x40, &local_8);
    *(DWORD*)0x00871be0 = (DWORD)GameHookHandleVehicleTowLink;
    VirtualProtect((void*)0x00871be0, 4, local_8, &local_4);
    VirtualProtect((void*)0x005648d3, 5, 0x40, &local_8);
    *(BYTE*)0x005648d3 = 0xe8;
    *(DWORD*)0x005648d4 = (DWORD)GameHookUpdateAttachedObjectRotation - 0x5648d8;
    VirtualProtect((void*)0x005648d3, 5, local_8, &local_4);
    VirtualProtect((void*)0x0053dfdd, 5, 0x40, &local_8);
    *(BYTE*)0x0053dfdd = 0xe8;
    *(DWORD*)0x0053dfde = (DWORD)GameHookRenderMultiplayerObjects - 0x53dfe2;
    VirtualProtect((void*)0x0053dfdd, 5, local_8, &local_4);
    VirtualProtect((void*)0x0053e019, 5, 0x40, &local_8);
    *(BYTE*)0x0053e019 = 0xe8;
    *(DWORD*)0x0053e01a = (DWORD)GameHookRenderLateMultiplayerObjects - 0x53e01e;
    VirtualProtect((void*)0x0053e019, 5, local_8, &local_4);
    GameInstallHook(0x5534b0, (DWORD)GameHookFilterObjectRenderList, 0x5534a6, g_gameHookJump00151a44, 9);
    VirtualProtect((void*)0x005342f9, 5, 0x40, &local_8);
    *(BYTE*)0x005342f9 = 0xe8;
    *(DWORD*)0x005342fa = (DWORD)GameHookGuardNullVehicleArgument - 0x5342fe;
    VirtualProtect((void*)0x005342f9, 5, local_8, &local_4);
    GameInstallHook(0x4b35a0, (DWORD)GameHookResolvePedPlayerContext, 0x4b3433, g_gameHookJump00151a50, 6);
    VirtualProtect((void*)0x0041b02e, 5, 0x40, &local_8);
    *(BYTE*)0x0041b02e = 0xe8;
    *(DWORD*)0x0041b02f = (DWORD)GameHookTestMultiplayerCollisionShapes - 0x41b033;
    VirtualProtect((void*)0x0041b02e, 5, local_8, &local_4);
    VirtualProtect((void*)0x0041af80, 5, 0x40, &local_8);
    *(BYTE*)0x0041af80 = 0xe8;
    *(DWORD*)0x0041af81 = (DWORD)GameHookFilterCollisionTest - 0x41af85;
    VirtualProtect((void*)0x0041af80, 5, local_8, &local_4);
    VirtualProtect((void*)0x0041ab78, 5, 0x40, &local_8);
    *(BYTE*)0x0041ab78 = 0xe8;
    *(DWORD*)0x0041ab79 = (DWORD)GameHookFilterCameraIgnoredObject - 0x41ab7d;
    VirtualProtect((void*)0x0041ab78, 5, local_8, &local_4);
    VirtualProtect((void*)0x00871178, 4, 0x40, &local_8);
    *(DWORD*)0x00871178 = (DWORD)GameHookFilterAutomobileCollision;
    VirtualProtect((void*)0x00871178, 4, local_8, &local_4);
    VirtualProtect((void*)0x008716d8, 4, 0x40, &local_8);
    *(DWORD*)0x008716d8 = (DWORD)GameHookFilterAutomobileCollision;
    VirtualProtect((void*)0x008716d8, 4, local_8, &local_4);
    VirtualProtect((void*)0x008719a0, 4, 0x40, &local_8);
    *(DWORD*)0x008719a0 = (DWORD)GameHookFilterAutomobileCollision;
    VirtualProtect((void*)0x008719a0, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871b40, 4, 0x40, &local_8);
    *(DWORD*)0x00871b40 = (DWORD)GameHookFilterAutomobileCollision;
    VirtualProtect((void*)0x00871b40, 4, local_8, &local_4);
    VirtualProtect((void*)0x008713b8, 4, 0x40, &local_8);
    *(DWORD*)0x008713b8 = (DWORD)GameHookFilterBikeCollision;
    VirtualProtect((void*)0x008713b8, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871580, 4, 0x40, &local_8);
    *(DWORD*)0x00871580 = (DWORD)GameHookFilterBikeCollision;
    VirtualProtect((void*)0x00871580, 4, local_8, &local_4);
    VirtualProtect((void*)0x00871830, 4, 0x40, &local_8);
    *(DWORD*)0x00871830 = (DWORD)GameHookFilterBoatCollision;
    VirtualProtect((void*)0x00871830, 4, local_8, &local_4);
    VirtualProtect((void*)0x008721f8, 4, 0x40, &local_8);
    *(DWORD*)0x008721f8 = (DWORD)GameHookFilterPhysicalEntityCollision;
    VirtualProtect((void*)0x008721f8, 4, local_8, &local_4);
    VirtualProtect((void*)0x006e0954, 5, 0x40, &local_8);
    *(BYTE*)0x006e0954 = 0xe8;
    *(DWORD*)0x006e0955 = (DWORD)GameHookOverrideVehicleSiren - 0x6e0959;
    VirtualProtect((void*)0x006e0954, 5, local_8, &local_4);
    VirtualProtect((void*)0x006b2bcb, 5, 0x40, &local_8);
    *(BYTE*)0x006b2bcb = 0xe8;
    *(DWORD*)0x006b2bcc = (DWORD)GameHookOverrideVehicleSiren - 0x6b2bd0;
    VirtualProtect((void*)0x006b2bcb, 5, local_8, &local_4);
    VirtualProtect((void*)0x004f77da, 5, 0x40, &local_8);
    *(BYTE*)0x004f77da = 0xe8;
    *(DWORD*)0x004f77db = (DWORD)GameHookOverrideVehicleSiren - 0x4f77df;
    VirtualProtect((void*)0x004f77da, 5, local_8, &local_4);
    VirtualProtect((void*)0x00872a74, 4, 0x40, &local_8);
    *(DWORD*)0x00872a74 = (DWORD)GameHookOverrideVehicleAudioState;
    VirtualProtect((void*)0x00872a74, 4, local_8, &local_4);
    GameInstallHook(0x5674e0, (DWORD)GameHookOverrideVerticalLineCollisionFlags, 0x5674db, g_gameHookJump00151a68, 6);
    VirtualProtect((void*)0x005d9a6e, 5, 0x40, &local_8);
    *(BYTE*)0x005d9a6e = 0xe9;
    *(DWORD*)0x005d9a6f = (DWORD)GameHookGuardEnvMapMaterial - 0x5d9a73;
    VirtualProtect((void*)0x005d9a6e, 5, local_8, &local_4);
    VirtualProtect((void*)0x006b18b0, 5, 0x40, &local_8);
    *(BYTE*)0x006b18b0 = 0xe9;
    *(DWORD*)0x006b18b1 = (DWORD)GameHookGuardVehicleSuspensionLines - 0x6b18b5;
    VirtualProtect((void*)0x006b18b0, 5, local_8, &local_4);
    VirtualProtect((void*)0x005df949, 5, 0x40, &local_8);
    *(BYTE*)0x005df949 = 0xe9;
    *(DWORD*)0x005df94a = (DWORD)GameHookGuardPedPositionInCarModel - 0x5df94e;
    VirtualProtect((void*)0x005df949, 5, local_8, &local_4);
    VirtualProtect((void*)0x004d1750, 5, 0x40, &local_8);
    *(BYTE*)0x004d1750 = 0xe9;
    *(DWORD*)0x004d1751 = (DWORD)GameHookGuardSkinnedAnimVelocity - 0x4d1755;
    VirtualProtect((void*)0x004d1750, 5, local_8, &local_4);
    VirtualProtect((void*)0x00417bf8, 5, 0x40, &local_8);
    *(BYTE*)0x00417bf8 = 0xe9;
    *(DWORD*)0x00417bf9 = (DWORD)GameHookGuardColModelVerticalLine - 0x417bfd;
    VirtualProtect((void*)0x00417bf8, 5, local_8, &local_4);
    VirtualProtect((void*)0x0073485d, 5, 0x40, &local_8);
    *(BYTE*)0x0073485d = 0xe9;
    *(DWORD*)0x0073485e = (DWORD)GameHookGuard2dEffectPlugin - 0x734862;
    VirtualProtect((void*)0x0073485d, 5, local_8, &local_4);
    VirtualProtect((void*)0x004d2c62, 5, 0x40, &local_8);
    *(BYTE*)0x004d2c62 = 0xe9;
    *(DWORD*)0x004d2c63 = (DWORD)GameHookGuardSkinnedAnim - 0x4d2c67;
    VirtualProtect((void*)0x004d2c62, 5, local_8, &local_4);
    VirtualProtect((void*)0x004d464e, 5, 0x40, &local_8);
    *(BYTE*)0x004d464e = 0xe9;
    *(DWORD*)0x004d464f = (DWORD)GameHookGuardAnimCacheRemoval - 0x4d4653;
    VirtualProtect((void*)0x004d464e, 5, local_8, &local_4);
    VirtualProtect((void*)0x004c7dad, 5, 0x40, &local_8);
    *(BYTE*)0x004c7dad = 0xe9;
    *(DWORD*)0x004c7dae = (DWORD)GameHookGuardWheelFrame - 0x4c7db2;
    VirtualProtect((void*)0x004c7dad, 5, local_8, &local_4);
    VirtualProtect((void*)0x00648ee0, 5, 0x40, &local_8);
    *(BYTE*)0x00648ee0 = 0xe9;
    *(DWORD*)0x00648ee1 = (DWORD)GameHookGuardFallOutFinishTask - 0x648ee5;
    VirtualProtect((void*)0x00648ee0, 5, local_8, &local_4);
    VirtualProtect((void*)0x004cef08, 5, 0x40, &local_8);
    *(BYTE*)0x004cef08 = 0xe9;
    *(DWORD*)0x004cef09 = (DWORD)GameHookGuardAssociationInit - 0x4cef0d;
    VirtualProtect((void*)0x004cef08, 5, local_8, &local_4);
    VirtualProtect((void*)0x006e3d10, 5, 0x40, &local_8);
    *(BYTE*)0x006e3d10 = 0xe9;
    *(DWORD*)0x006e3d11 = (DWORD)GameHookClampCarDoorIndex - 0x6e3d15;
    VirtualProtect((void*)0x006e3d10, 5, local_8, &local_4);
    VirtualProtect((void*)0x00646026, 5, 0x40, &local_8);
    *(BYTE*)0x00646026 = 0xe9;
    *(DWORD*)0x00646027 = (DWORD)GameHookGuardOpenDoorFinishVehicle - 0x64602b;
    VirtualProtect((void*)0x00646026, 5, local_8, &local_4);
    VirtualProtect((void*)0x00739fa0, 5, 0x40, &local_8);
    *(BYTE*)0x00739fa0 = 0xe9;
    *(DWORD*)0x00739fa1 = (DWORD)GameHookGuardShotCreator - 0x739fa5;
    VirtualProtect((void*)0x00739fa0, 5, local_8, &local_4);
    VirtualProtect((void*)0x004ce130, 5, 0x40, &local_8);
    *(BYTE*)0x004ce130 = 0xe9;
    *(DWORD*)0x004ce131 = (DWORD)GameHookSubstituteInvalidAnimId - 0x4ce135;
    VirtualProtect((void*)0x004ce130, 5, local_8, &local_4);
    return;
}

// Yield before entering the original game update routine.

__declspec(naked) void GameHookYieldBeforeWorldUpdate()
{
    // clang-format off
    __asm { push 1
        call dword ptr [Sleep]
        mov edx,0x561a80
        jmp edx }
    // clang-format on
}
// The original argument remains on the caller's stack; Get consumes its copy.

__declspec(naked) void GameHookTranslateRadarColor()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        mov g_hookRadarIndex,eax
        mov eax,g_hookRadarIndex
        push eax
        call PlayerColors::Get
        ret }
    // clang-format on
}

__declspec(naked) void GameHookDisableCheatProcessing()
{
    // clang-format off
    __asm { mov g_hookCheatFunction,eax
        pushad
        mov edx,0x96918c
        mov byte ptr [edx],1
        popad
        mov edx,0x438581
        cmp eax,0
        jmp edx }
    // clang-format on
}
// clang-format off
// Intentional native one-RET callback, not a replacement for an unknown body.

__declspec(naked) void GameHookDisableSniperCameraShake() { __asm ret }
// clang-format on

__declspec(naked) void GameHookSetLocalCameraFlags()
{
    // clang-format off
    __asm { mov ebx,[esp+8]
        mov g_hookCameraPed,ebx
        pushad
        call GameFindLocalPed
        cmp g_hookCameraPed,eax
        jne original
        mov byte ptr ds:[0xc8a7c0],1
        mov byte ptr ds:[0xc8a7c1],1
    original:
        popad
        mov ebx,0x73c260
        jmp ebx }
    // clang-format on
}
// Preserve the sign bit while replacing the remaining float bits by 1.0f.

__declspec(naked) void GameHookPreserveTrainSpeedOnDerailment()
{
    // clang-format off
    __asm { mov eax,[esi+0x5a4]
        and eax,0x80000000
        or eax,0x3f800000
        mov [esi+0x5a4],eax
        ret }
    // clang-format on
}
// The non-null branch continues after GTA's original PUSH EDI prologue.

__declspec(naked) void GameHookGuardAnimationDecompression()
{
    // clang-format off
    __asm { push edi
        mov edi,[esp+8]
        test edi,edi
        jz missing
        mov eax,0x4d41c5
        jmp eax
    missing:
        pop edi
        ret }
    // clang-format on
}

__declspec(naked) void GameHookGuardMissingRenderMaterial()
{
    // clang-format off
    __asm { mov g_hookRenderEsi,esi
        mov g_hookRenderEbx,ebx
        pushad
        mov eax,g_hookRenderEbx
        mov ecx,[eax+4]
        test ecx,ecx
        jnz present
        push g_hookRenderEsi
        mov eax,0x739a40
        call eax
        add esp,4
        popad
        mov dl,0xff
        jmp resume
    present:
        popad
        mov ecx,[ebx+4]
        mov dl,[ecx+0x36]
    resume:
        push 0x738f40
        ret }
    // clang-format on
}
// EBP is an incoming GTA frame pointer, not a compiler-owned C++ frame.

__declspec(naked) void GameHookFilterRenderStateType()
{
    // clang-format off
    __asm { cmp dword ptr [esi-0x20],0x27
        mov edi,[ebp]
        jne fallback
        mov eax,[esp]
        cmp [esi-0x1c],eax
        jne fallback
        mov eax,0x738880
        jmp eax
    fallback:
        mov eax,0x7388db
        jmp eax }
    // clang-format on
}

__declspec(naked) void GameHookGuardPhysicalProcessCollision()
{
    // clang-format off
    __asm { test ecx,ecx
        jnz present
        ret
    present:
        mov eax,[ecx+0x1c]
        shr eax,31
        cmp eax,1
        jne original
        ret
    original:
        mov edx,0x54dfb0
        jmp edx }
    // clang-format on
}

__declspec(naked) void GameHookPreserveCachedRenderBuffer()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        mov g_hookFreedBuffer,eax
        pushad
        cmp g_hookKeepBuffer,0
        je original
        cmp g_hookCachedBuffer,0
        je original
        mov eax,g_hookFreedBuffer
        cmp eax,g_hookCachedBuffer
        jne original
        popad
        mov eax,1
        ret
    original:
        popad
        push esi
        mov esi,[esp+8]
        push esi
        mov edx,g_gameHookFarClipReturn
        jmp edx }
    // clang-format on
}
// Preserve the native sticky allocator selection and four POP EBX operations.

__declspec(naked) void GameHookAllocateCachedRenderBuffer()
{
    // clang-format off
    __asm { mov eax,g_hookCachedBuffer
        test eax,eax
        jnz cached
        cmp g_gameVersion,1
        jne allocate
        mov g_hookAllocateFunction,0x7fb230
    allocate:
        push 0x604
        push 0x20
        push 0x10
        push 0x40
        mov ebx,g_hookAllocateFunction
        call ebx
        mov g_hookCachedBuffer,eax
        pop ebx
        pop ebx
        pop ebx
        pop ebx
    cached:
        mov eax,g_hookCachedBuffer
        ret }
    // clang-format on
}
// clang-format off

__declspec(naked) void GameHookCaptureRenderEsi() { __asm { mov g_hookSavedEsi,esi
        ret } }
// clang-format on

__declspec(naked) void GameHookPatchRenderCallback()
{
    // clang-format off
    __asm { mov eax,[esp]
        mov g_hookRenderReturn,eax
        pushad
        push 3
        push 0x4096aa
        call UnFuck
        mov eax,0x90909090
        mov ecx,0x4096aa
        mov word ptr [ecx],ax
        add esp,8
        mov byte ptr [ecx+2],al
        popad
        mov eax,0x533d30
        call eax
        pushad
        mov ax,word ptr g_hookRenderRestore
        mov edx,0x4096aa
        mov word ptr [edx],ax
        mov cl,byte ptr g_hookRenderRestore[2]
        mov byte ptr [edx+2],cl
        popad
        ret }
    // clang-format on
}

__declspec(naked) void GameHookAdjustFontScale()
{
    // clang-format off
    __asm { pushad
        push 4
        push 0x858ba4
        call UnFuck
        push 4
        push 0x858f84
        call UnFuck
        mov eax,dword ptr ds:[0x858ba4]
        mov g_hookSavedFontA,eax
        mov ecx,dword ptr ds:[0x858f84]
        mov g_hookSavedFontB,ecx
        mov dword ptr ds:[0x858ba4],0x42200000
        add esp,16
        mov dword ptr ds:[0x858f84],0x42480000
        popad
        mov eax,0x717d30
        call eax
        pushad
        mov edx,g_hookSavedFontA
        mov dword ptr ds:[0x858ba4],edx
        mov eax,g_hookSavedFontB
        mov dword ptr ds:[0x858f84],eax
        popad
        ret }
    // clang-format on
}

__declspec(naked) void GameHookGuardNullVehicleArgument()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        test eax,eax
        jz missing
        mov eax,0x6ff350
        jmp eax
    missing:
        ret }
    // clang-format on
}

__declspec(naked) void GameHookFilterCameraIgnoredObject()
{
    // clang-format off
    __asm { mov eax,[esp+4]
        test eax,eax
        jz skip
        mov ecx,[eax+0xfc]
        cmp ecx,0
        jne skip
        mov edx,0x563f40
        jmp edx
    skip:
        mov eax,1
        ret }
    // clang-format on
}
// Continue into GTA after its 44-byte local-frame allocation, forwarding the
// observed argument-byte override rather than translating this into a C++ call.

__declspec(naked) void GameHookOverrideVerticalLineCollisionFlags()
{
    // clang-format off
    __asm { mov eax,[esp+0x14]
        test eax,eax
        jz original
        mov byte ptr [esp+0x20],1
    original:
        sub esp,0x2c
        mov eax,0x407c37
        jmp eax }
    // clang-format on
}

static void RestoreVehicleVerticalSpeed()
{
    float speed;
    memcpy(&speed, &g_hookSavedSpeed[2], sizeof(speed));
    *(float*)(g_hookControlVehicle + 0x4c) = speed;
}

static void RestoreVehicleLean()
{
    BYTE* vehicle = (BYTE*)g_hookControlVehicle;
    float* lean = (float*)(vehicle + 0x648);
    float* target = (float*)(vehicle + 0x64c);
    memcpy(lean, &g_hookVehicleLean, sizeof(float));
    float desired;
    memcpy(&desired, &g_hookVehicleLeanTarget, sizeof(desired));
    *target = desired;

    if (*target > *lean)
        *lean = (float)(((double)*target - *lean) * g_textDrawHalf + *lean);
    else if (*target < *lean)
        *lean = (float)(*lean - ((double)*lean - *target) * g_textDrawHalf);
}

static bool IsVehicleWithinStreamingDistance(const CMatrix* player, const CMatrix* vehicle)
{
    const double x = (double)player->position.x - vehicle->position.x;
    const double y = (double)player->position.y - vehicle->position.y;
    const double distanceSquared = x * x + y * y;
    g_gameVehicleDistanceSquared = (float)distanceSquared;
    return distanceSquared <= g_gameStreamingDistanceSquared;
}

static bool HasTrailerHealth(const BYTE* trailer)
{
    return *(const float*)(trailer + 0x4c0) > g_objectScaleLowerBound;
}

static bool IsObjectDrawDistanceFar(const BYTE* object)
{
    return *(const float*)(object + 0x54) > g_objectStreamingNearDistance;
}

static bool IsCollisionPointWithinBounds(const float* point)
{
    return !(point[0] > g_hookCollisionBoundHigh || point[0] < g_hookCollisionBoundLow || point[1] > g_hookCollisionBoundHigh || point[1] < g_hookCollisionBoundLow);
}

static void ScaleShotRayPoint(float* point)
{
    point[0] *= g_frameScaleNumerator;
    point[1] *= g_frameScaleNumerator;
    point[2] *= g_frameScaleNumerator;
}

static void TranslateShotPoint(const PedBulletData* shot)
{
    const CMatrix* matrix = *(const CMatrix* const*)((const BYTE*)shot->entity + 0x14);
    g_hookAdjustedShotPoint.x = matrix->position.x + shot->offset.x;
    g_hookAdjustedShotPoint.y = matrix->position.y + shot->offset.y;
    g_hookAdjustedShotPoint.z = matrix->position.z + shot->offset.z;
}

static void ExtendShotEndpoint(const CVector* origin, CVector* end)
{
    const CVector& point = g_hookAdjustedShotPoint;
    end->x = (float)(((double)point.x - origin->x) + point.x);
    end->y = (float)(((double)point.y - origin->y) + point.y);
    end->z = (float)(((double)point.z - origin->z) + point.z);
}

void GamePrepareHudDraw()
{
    g_hookHudScaleX = *(DWORD*)0x859520;
    g_hookHudScaleY = *(DWORD*)0x859524;
    BYTE enabled = g_hookHudAspectFix;
    g_hookHudWidth = (float)*(int*)0xc17044;
    g_hookHudHeight = (float)*(int*)0xc17048;
    if (enabled && (double)g_hookHudWidth / g_hookHudHeight >= g_hookHudAspectThreshold)
    {
        *(DWORD*)0x859524 = 0x3b1e98dd;
        *(float*)0x859520 = (float)(g_hookHudScaleNumerator / ((double)g_hookHudWidth / g_hookHudHeight));
    }
}

void GameSetupD3DFog(DWORD enabled)
{
    if (g_hookDisableFog)
        enabled = 0;
    if (g_gameD3DDevice)
    {
        g_gameD3DDevice->SetRenderState(D3DRS_FOGENABLE, enabled);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    }
}

__declspec(naked) void GameHookDrawScaledRadar()
{
    // clang-format off
    __asm {
        pushad
        call GamePrepareHudDraw
        popad
        mov edx,0x58a330
        call edx
        pushad
        mov eax,g_hookHudScaleX
        mov dword ptr ds:[0x859520],eax
        mov ecx,g_hookHudScaleY
        mov dword ptr ds:[0x859524],ecx
        popad
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookPreservePedTransform()
{
    // clang-format off
    __asm {
        mov g_hookCameraPed,ecx
        pushad
        mov ecx,g_hookCameraPed
        mov edx,ecx
        mov g_hookCollisionPed,edx
        mov eax,[ecx+0x40]
        xor ebx,ebx
        test eax,0x40000
        jz save
        test eax,0x800000
        jz save
        test eax,0x200000
        jz save
        mov [ecx+0x44],ebx
        mov eax,g_hookCollisionPed
        mov [eax+0x48],ebx
        mov edx,g_hookCollisionPed
    save:
        mov esi,[edx+0x14]
        cmp esi,ebx
        jz original
        mov ecx,16
        mov edi,offset g_hookSavedMatrix
        rep movsd
        mov ecx,[edx+0x44]
        mov g_hookSavedSpeed[0],ecx
        mov eax,[edx+0x48]
        mov g_hookSavedSpeed[4],eax
        mov ecx,[edx+0x4c]
        mov g_hookSavedSpeed[8],ecx
    original:
        mov ecx,g_hookCameraPed
        mov edx,0x5ddbf0
        call edx
        mov ecx,g_hookCollisionPed
        mov eax,[ecx+0x40]
        test eax,0x40000
        jz done
        test eax,0x800000
        jz done
        test eax,0x200000
        jz done
        mov eax,[ecx+0x14]
        cmp eax,ebx
        jz zero_speed
        mov edx,g_hookSavedMatrix[48]
        mov [eax+0x30],edx
        mov eax,g_hookCollisionPed
        mov ecx,[eax+0x14]
        mov edx,g_hookSavedMatrix[52]
        mov [ecx+0x34],edx
        mov eax,g_hookCollisionPed
        mov ecx,[eax+0x14]
        mov edx,g_hookSavedMatrix[56]
        mov [ecx+0x38],edx
        mov ecx,g_hookCollisionPed
    zero_speed:
        mov [ecx+0x44],ebx
        mov eax,g_hookCollisionPed
        mov [eax+0x48],ebx
    done:
        popad
        ret
    }
    // clang-format on
}
// Original thiscall consumes one stack argument and restores only the status
// byte it saved, leaving the GTA callee's other results intact.

__declspec(naked) void GameHookHandleVehicleHorn()
{
    // clang-format off
    __asm {
        mov g_hookHornThis,ecx
        mov edx,[esp+4]
        mov g_hookHornArgument,edx
        mov eax,[edx+0x10]
        mov g_hookHornVehicle,eax
        mov eax,g_hookHornVehicle
        mov cl,[eax+0x36]
        mov g_hookHornStatus,cl
        mov ecx,[eax+0x460]
        test ecx,ecx
        jz non_player
        mov edx,[ecx+0x46c]
        test dh,1
        jz non_player
        mov byte ptr [eax+0x36],2
        jmp original
    non_player:
        mov byte ptr [eax+0x36],0x22
    original:
        push g_hookHornArgument
        mov ecx,g_hookHornThis
        mov edx,0x5002c0
        call edx
        mov edx,g_hookHornVehicle
        mov al,g_hookHornStatus
        mov [edx+0x36],al
        ret 4
    }
    // clang-format on
}

__declspec(naked) void GameHookOverrideFogDuringRender()
{
    // clang-format off
    __asm {
        pushad
        push 0
        call GameSetupD3DFog
        add esp,4
        popad
        mov edx,0x5e7680
        call edx
        pushad
        mov eax,g_hookFogEnabled
        test eax,eax
        jz disabled
        push 1
        jmp restore
    disabled:
        push 0
    restore:
        call GameSetupD3DFog
        add esp,4
        popad
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookAddPedAnimation()
{
    // clang-format off
    __asm {
        mov edx,[esp]
        mov g_hookAnimationReturn,edx
        mov edx,[esp+4]
        mov g_hookAnimationClump,edx
        mov edx,[esp+8]
        mov g_hookAnimationGroup,edx
        mov edx,[esp+12]
        mov g_hookAnimationId,edx
        pushad
        call GameFindLocalPed
        mov g_hookAnimationPed,eax
        cmp g_hookAnimationPed,0
        jz missing
        mov eax,g_hookAnimationPed
        mov ecx,[eax+0x18]
        mov g_hookAnimationLocalClump,ecx
        jmp test_clump
    missing:
        mov g_hookAnimationLocalClump,0
    test_clump:
        mov edx,g_hookAnimationClump
        cmp edx,g_hookAnimationLocalClump
        jne original
        cmp g_hookAnimationGroup,0
        jne queue
        cmp g_hookAnimationId,0xa0
        je original
    queue:
        mov g_hookAnimationType,1
        mov eax,g_hookAnimationGroup
        mov g_hookQueuedAnimationGroup,eax
        mov ecx,g_hookAnimationId
        mov g_hookQueuedAnimationId,ecx
    original:
        popad
        mov eax,[esp+12]
        mov edx,dword ptr ds:[0xb4ea34]
        jmp dword ptr [g_hookAnimationContinueA]
    }
    // clang-format on
}

__declspec(naked) void GameHookBlendPedAnimation()
{
    // clang-format off
    __asm {
        mov edx,[esp]
        mov g_hookAnimationReturn,edx
        mov edx,[esp+4]
        mov g_hookAnimationClump,edx
        mov edx,[esp+8]
        mov g_hookAnimationGroup,edx
        mov edx,[esp+12]
        mov g_hookAnimationId,edx
        mov edx,[esp+16]
        mov g_hookAnimationBlend,edx
        pushad
        call GameFindLocalPed
        mov g_hookAnimationPed,eax
        cmp g_hookAnimationPed,0
        jz missing
        mov eax,g_hookAnimationPed
        mov ecx,[eax+0x18]
        mov g_hookAnimationLocalClump,ecx
        jmp test_clump
    missing:
        mov g_hookAnimationLocalClump,0
    test_clump:
        mov edx,g_hookAnimationClump
        cmp edx,g_hookAnimationLocalClump
        jne original
        cmp g_hookAnimationGroup,0
        jne queue
        cmp g_hookAnimationId,0xa0
        je original
    queue:
        mov g_hookAnimationType,2
        mov eax,g_hookAnimationGroup
        mov g_hookQueuedAnimationGroup,eax
        mov ecx,g_hookAnimationId
        mov g_hookQueuedAnimationId,ecx
        mov edx,g_hookAnimationBlend
        mov g_hookQueuedAnimationBlend,edx
    original:
        popad
        sub esp,0x14
        mov ecx,[esp+0x18]
        jmp dword ptr [g_hookAnimationContinueB]
    }
    // clang-format on
}

__declspec(naked) void GameHookRenderCustomObjects()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov g_hookRenderReturn,eax
        mov g_hookRenderObject,ecx
        pushad
        mov eax,g_hookRenderObject
        movsx ecx,word ptr [eax+0x22]
        cmp ecx,0xe02
        je patch
        mov edx,g_hookRenderObject
        movsx eax,word ptr [edx+0x22]
        cmp eax,0xe9f
        je patch
        mov ecx,g_hookRenderObject
        movsx edx,word ptr [ecx+0x22]
        cmp edx,0x2314
        je patch
        mov eax,g_hookRenderObject
        movsx ecx,word ptr [eax+0x22]
        cmp ecx,0x2313
        jne original
    patch:
        push 5
        push 0x71791f
        call UnFuck
        add esp,8
        mov edx,0x90909090
        mov eax,0x71791f
        mov [eax],edx
        mov [eax+4],dl
        popad
        mov eax,0x534030
        call eax
        pushad
        mov ecx,0x71791f
        mov edx,dword ptr g_hookObjectRestore
        mov [ecx],edx
        mov al,byte ptr g_hookObjectRestore[4]
        mov [ecx+4],al
        popad
        ret
    original:
        popad
        mov eax,0x534030
        jmp eax
    }
    // clang-format on
}

// Raw GTA entry ABIs: preserve live registers and native CALL/JMP/RET behavior.

__declspec(naked) void GameHookDrawScaledCrosshair()
{
    // clang-format off
    __asm {
        pushad
        mov ecx,g_pGame
        test ecx,ecx
        mov g_hookCameraHudPrepared,0
        jz draw
        call CGame::GetPlayerPed
        test eax,eax
        jz draw
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        mov al,[eax+0x2b0]
        test al,al
        jnz player_mode
        call AimStuff::GetCameraMode
        jmp check_mode
    player_mode:
        push eax
        call AimStuff::GetPlayerCameraMode
    check_mode:
        cmp al,0x35
        jne draw
        call GamePrepareHudDraw
        mov g_hookCameraHudPrepared,1
    draw:
        popad
        mov edx,0x58e020
        call edx
        pushad
        mov al,g_hookCameraHudPrepared
        test al,al
        jz finish
        mov eax,g_hookHudScaleX
        mov dword ptr ds:[0x859520],eax
        mov ecx,g_hookHudScaleY
        mov dword ptr ds:[0x859524],ecx
        mov g_hookCameraHudPrepared,0
    finish:
        popad
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookPostProcessRemotePeds()
{
    // clang-format off
    __asm {
        mov edx,0x563430
        call edx
        pushad
        mov eax,g_pNetGame
        test eax,eax
        jz finish
        mov eax,[eax+0x3de]
        mov ecx,[eax+8]
        test ecx,ecx
        jz finish
        call CPlayerPool::ProcessPlayerPosesAndAccessories
    finish:
        popad
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookUpdateCameraOwner()
{
    // clang-format off
    __asm {
        pushad
        cmp g_pGame,0
        je continue_game
        mov ecx,g_pGame
        call CGame::GetCamera
        mov ecx,eax
        call CCamera::SetToOwner
    continue_game:
        popad
        mov eax,0x52b730
        jmp eax
    }
    // clang-format on
}

__declspec(naked) void GameHookOverrideVehicleAudioState()
{
    // clang-format off
    __asm {
        mov edx,[esp+4]
        mov g_hookAudioArgument0,edx
        mov edx,[esp+8]
        mov g_hookAudioArgument1,edx
        mov eax,dword ptr ds:[0xb72914]
        mov g_hookAudioSavedState,eax
        mov eax,g_pGame
        test eax,eax
        jz play
        mov ecx,[eax]
        mov al,[ecx+4]
        test al,al
        jz play
        mov dword ptr ds:[0xb72914],1
    play:
        push g_hookAudioArgument1
        push g_hookAudioArgument0
        mov edx,0x505a00
        call edx
        mov edx,g_hookAudioSavedState
        mov dword ptr ds:[0xb72914],edx
        ret 8
    }
    // clang-format on
}

void GameHookProcessMultiplayerFrame()
{
    if (g_pGame)
        g_pGame->ProcessFrameLimiter();
    if (g_pNetGame)
    {
        CObjectPool* objects = *(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14);
        if (objects)
        {
            __try
            {
                objects->Process();
            }
            __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s003"))
            {}
        }
    }
    if (g_debugObjectPool)
    {
        __try
        {
            g_debugObjectPool->Process();
        }
        __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s003d"))
        {}
    }
    if (g_pNetGame)
    {
        CVehiclePool* vehicles = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
        if (vehicles)
            vehicles->ConstructLicensePlates();
    }
    if (g_pNetGame)
    {
        CObjectPool* objects = *(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14);
        if (objects)
            objects->ConstructMaterials();
    }
    if (g_pChat)
        g_pChat->RenderToSurface();
    __try
    {
        ((void(__cdecl*)())0x53bee0)();
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "s007"))
    {}
    if (g_pNetGame)
    {
        CTextDrawPool* textdraws = *(CTextDrawPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x20);
        if (textdraws)
            textdraws->PrepareModelPreviews();
    }
}

using AimStuff::ApplyLocalAim;
using AimStuff::ApplyLocalCamera;
using AimStuff::ApplyLocalSkills;
using AimStuff::ApplyPlayerAim;
using AimStuff::ApplyPlayerCamera;
using AimStuff::ApplyPlayerSkills;
using AimStuff::GetPlayerCameraMode;
using AimStuff::UpdateAim;
using AimStuff::UpdateCamera;
using AimStuff::UpdateLocalSkills;
using KeyStuff::ApplyLocalKeys;
using KeyStuff::ApplyPlayerKeys;
using KeyStuff::GetInternalKeys;
using KeyStuff::UpdateKeys;
// Raw entry ABI: weapon ECX=ped; ped control ECX=this, [ESP+4]=ped;
// vehicle ECX=vehicle. Vehicle control preserves PUSHAD registers.

BYTE __stdcall GameFindPlayerPedIndex(void* ped)
{
    for (BYTE player = 0; player != 210; ++player)
        if (g_gamePlayerPeds[player] == ped)
            return player;
    return 0;
}

BOOL __stdcall GameIsTrainVehicle(void* vehicle)
{
    if (vehicle)
    {
        g_gameVehicleModel = *(short*)((BYTE*)vehicle + 0x22);
        if (g_gameVehicleModel == 0x21a || g_gameVehicleModel == 0x23a || g_gameVehicleModel == 0x219 || g_gameVehicleModel == 0x239 || g_gameVehicleModel == 0x1c1)
            return TRUE;
    }
    return FALSE;
}

BOOL __stdcall GameHasOccupiedLinkedVehicle(void* vehicle)
{
    if (!vehicle)
        return FALSE;
    BYTE* linked = *(BYTE**)((BYTE*)vehicle + 0x4c4);
    if (!linked)
        return FALSE;
    g_gameLinkedVehicle = (DWORD)linked;
    BYTE* driver = *(BYTE**)(linked + 0x460);
    return driver && (*(DWORD*)(driver + 0x46c) & 0x100) ? TRUE : FALSE;
}

__declspec(naked) void GameHookApplyRemoteWeaponSkills()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookCameraPed],ecx
        mov eax,[g_hookCameraPed]
        mov ecx,dword ptr [g_clientCrashPedContext]
        mov [g_hookCollisionPed],eax
        mov dl,byte ptr [ecx]
        push eax
        mov byte ptr [g_hookSavedPlayer],dl
        call GameFindPlayerPedIndex
        mov ecx,dword ptr [g_hookCameraPed]
        test ecx,ecx
        mov [g_hookPlayerIndex],al
        jz branch_100a2b0c
        test al,al
        jz branch_100a2b0c
        mov al,[g_hookSavedPlayer]
        test al,al
        jnz branch_100a2b0c
        call UpdateLocalSkills
        movzx eax,byte ptr [g_hookPlayerIndex]
        push eax
        call ApplyPlayerSkills
        mov dword ptr [g_hookRestoreSkills],0x1
    branch_100a2b0c:
        mov ecx,dword ptr [g_hookCameraPed]
        movsx eax,byte ptr [ecx + 0x718]
        imul eax,eax,0x1c
        mov eax,dword ptr [eax + ecx*0x1 + 0x5a0]
        push eax
        mov edx,0x5e3b60
        call edx
        mov [g_hookWeaponResult],eax
        mov eax,[g_hookRestoreSkills]
        test eax,eax
        jz branch_100a2b48
        call ApplyLocalSkills
        mov dword ptr [g_hookRestoreSkills],0x0
    branch_100a2b48:
        mov eax,[g_hookWeaponResult]
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookProcessRemoteGunTask()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookPedControlThis],ecx
        mov eax,dword ptr [esp + 0x4]
        mov [g_hookCameraPed],eax
        mov eax,[g_clientCrashPedContext]
        mov edx,dword ptr [g_hookCameraPed]
        mov cl,byte ptr [eax]
        push edx
        mov byte ptr [g_hookSavedPlayer],cl
        call GameFindPlayerPedIndex
        mov ecx,dword ptr [g_hookCameraPed]
        test ecx,ecx
        mov [g_hookPlayerIndex],al
        jz branch_100a2ca4
        test al,al
        jz branch_100a2ca4
        mov al,[g_hookSavedPlayer]
        test al,al
        jnz branch_100a2ca4
        call UpdateKeys
        movzx eax,byte ptr [g_hookPlayerIndex]
        push eax
        call ApplyPlayerKeys
        mov ecx,dword ptr [g_aimInternalCameraMode]
        mov dl,byte ptr [ecx]
        xor eax,eax
        mov al,[g_hookPlayerIndex]
        add esp,0x4
        mov byte ptr [g_hookSavedCameraMode],dl
        push eax
        call GetPlayerCameraMode
        mov ecx,dword ptr [g_aimInternalCameraMode]
        mov byte ptr [ecx],al
        mov edx,dword ptr [g_hookCameraModeWord]
        mov ax,word ptr [edx]
        xor ecx,ecx
        mov cl,byte ptr [g_hookPlayerIndex]
        mov [g_hookSavedCameraModeWord],ax
        push ecx
        call GetPlayerCameraMode
        movzx dx,al
        mov eax,[g_hookCameraModeWord]
        mov word ptr [eax],dx
        mov eax,[g_hookCameraModeWord]
        cmp word ptr [eax],0x4
        jnz branch_100a2c11
        mov word ptr [eax],0x0
    branch_100a2c11:
        call UpdateCamera
        xor ecx,ecx
        mov cl,byte ptr [g_hookPlayerIndex]
        push ecx
        call ApplyPlayerCamera
        call UpdateAim
        movzx edx,byte ptr [g_hookPlayerIndex]
        push edx
        call ApplyPlayerAim
        call UpdateLocalSkills
        movzx eax,byte ptr [g_hookPlayerIndex]
        push eax
        call ApplyPlayerSkills
        mov ecx,dword ptr [g_clientCrashPedContext]
        mov dl,byte ptr [g_hookPlayerIndex]
        mov byte ptr [ecx],dl
        mov ecx,dword ptr [g_hookPedControlThis]
        push dword ptr [g_hookCameraPed]
        mov eax,0x624ed0
        call eax
        mov al,[g_hookSavedCameraMode]
        mov ecx,dword ptr [g_aimInternalCameraMode]
        mov byte ptr [ecx],al
        mov dx,word ptr [g_hookSavedCameraModeWord]
        mov eax,[g_hookCameraModeWord]
        mov word ptr [eax],dx
        call ApplyLocalSkills
        call ApplyLocalCamera
        mov ecx,dword ptr [g_clientCrashPedContext]
        mov byte ptr [ecx],0x0
        call ApplyLocalAim
        call ApplyLocalKeys
        jmp branch_100a2ccb
    branch_100a2ca4:
        mov dword ptr [g_hookLocalPedControl],0x1
        mov ecx,dword ptr [g_hookPedControlThis]
        push dword ptr [g_hookCameraPed]
        mov eax,0x624ed0
        call eax
        mov dword ptr [g_hookLocalPedControl],0x0
    branch_100a2ccb:
        ret 0x4
    }
    // clang-format on
}

__declspec(naked) void GameHookProcessRemoteVehicleControl()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookControlVehicle],ecx
        mov eax,dword ptr [ecx]
        mov [g_hookVehicleVtable],eax
        pushad
        mov eax,[g_hookVehicleVtable]
        cmp eax,0x871120
        mov edi,0x871680
        jnz branch_100a2e9e
        mov dword ptr [g_hookVehicleProcess],0x6b1880
        jmp branch_100a2f4a
    branch_100a2e9e:
        cmp eax,0x8721a0
        jnz branch_100a2eb4
        mov dword ptr [g_hookVehicleProcess],0x6f1770
        jmp branch_100a2f4a
    branch_100a2eb4:
        cmp eax,0x871360
        jnz branch_100a2eca
        mov dword ptr [g_hookVehicleProcess],0x6b9250
        jmp branch_100a2f4a
    branch_100a2eca:
        cmp eax,0x871948
        jnz branch_100a2edd
        mov dword ptr [g_hookVehicleProcess],0x6c9260
        jmp branch_100a2f4a
    branch_100a2edd:
        cmp eax,edi
        jnz branch_100a2eed
        mov dword ptr [g_hookVehicleProcess],0x6c7050
        jmp branch_100a2f4a
    branch_100a2eed:
        cmp eax,0x871528
        jnz branch_100a2f00
        mov dword ptr [g_hookVehicleProcess],0x6bfa30
        jmp branch_100a2f4a
    branch_100a2f00:
        cmp eax,0x8717d8
        jnz branch_100a2f13
        mov dword ptr [g_hookVehicleProcess],0x6c8250
        jmp branch_100a2f4a
    branch_100a2f13:
        cmp eax,0x871ae8
        jnz branch_100a2f26
        mov dword ptr [g_hookVehicleProcess],0x6cdcc0
        jmp branch_100a2f4a
    branch_100a2f26:
        cmp eax,0x872370
        jnz branch_100a2f39
        mov dword ptr [g_hookVehicleProcess],0x6f86a0
        jmp branch_100a2f4a
    branch_100a2f39:
        cmp eax,0x871c28
        jnz branch_100a2f4a
        mov dword ptr [g_hookVehicleProcess],0x6ced20
    branch_100a2f4a:
        mov al,ds:[0x00b7cd74]
        mov ecx,dword ptr [g_hookControlVehicle]
        mov [g_hookSavedPlayer],al
        mov esi,dword ptr [ecx + 0x460]
        xor ebx,ebx
        cmp esi,ebx
        jz branch_100a3331
        cmp dword ptr [esi + 0x598],ebx
        jnz branch_100a327a
        call GameFindLocalPed
        cmp esi,eax
        jz branch_100a3274
        cmp byte ptr [g_hookSavedPlayer],bl
        jnz branch_100a3274
        push esi
        call GameFindPlayerPedIndex
        mov [g_hookPlayerIndex],al
        call UpdateKeys
        movzx ecx,byte ptr [g_hookPlayerIndex]
        push ecx
        call ApplyPlayerKeys
        mov edx,dword ptr [g_aimInternalCameraMode]
        mov al,byte ptr [edx]
        xor ecx,ecx
        mov cl,byte ptr [g_hookPlayerIndex]
        add esp,0x4
        mov [g_hookSavedCameraMode],al
        push ecx
        call GetPlayerCameraMode
        mov edx,dword ptr [g_aimInternalCameraMode]
        mov byte ptr [edx],al
        mov eax,[g_hookCameraModeWord]
        mov cx,word ptr [eax]
        xor edx,edx
        mov dl,byte ptr [g_hookPlayerIndex]
        mov word ptr [g_hookSavedCameraModeWord],cx
        push edx
        call GetPlayerCameraMode
        mov ecx,dword ptr [g_hookCameraModeWord]
        movzx ax,al
        mov word ptr [ecx],ax
        mov eax,[g_hookCameraModeWord]
        cmp word ptr [eax],0x4
        jnz branch_100a300a
        mov word ptr [eax],bx
    branch_100a300a:
        call UpdateAim
        movzx edx,byte ptr [g_hookPlayerIndex]
        push edx
        call ApplyPlayerAim
        mov eax,[g_hookControlVehicle]
        test byte ptr [eax + 0x428],0x10
        jnz branch_100a3063
        cmp dword ptr [g_hookVehicleVtable],edi
        jnz branch_100a3036
        or byte ptr [eax + 0x36],0x20
    branch_100a3036:
        call GetInternalKeys
        mov [g_hookVehicleKeys],eax
        mov word ptr [eax + 0x1c],bx
        mov eax,[g_hookVehicleKeys]
        mov word ptr [eax + 0x4c],bx
        mov ecx,dword ptr [g_hookVehicleKeys]
        mov word ptr [ecx + 0x20],bx
        mov edx,dword ptr [g_hookVehicleKeys]
        mov word ptr [edx + 0x50],bx
        jmp branch_100a3067
    branch_100a3063:
        and byte ptr [eax + 0x36],0xdf
    branch_100a3067:
        mov eax,[g_hookControlVehicle]
        mov ecx,dword ptr [eax + 0x648]
        mov dword ptr [g_hookVehicleLean],ecx
        mov edx,dword ptr [eax + 0x64c]
        mov eax,[g_clientCrashPedContext]
        mov dword ptr [g_hookVehicleLeanTarget],edx
        mov byte ptr [eax],bl
        mov ecx,dword ptr [g_hookControlVehicle]
        mov edx,dword ptr [ecx + 0x460]
        mov dword ptr [edx + 0x598],0x4
        mov eax,[g_hookControlVehicle]
        mov cl,byte ptr [eax + 0x36]
        mov byte ptr [g_hookVehicleStatus],cl
        mov byte ptr [eax + 0x36],0x1a
        mov edx,dword ptr [g_hookControlVehicle]
        lea ecx,[edx + 0x138]
        mov edx,0x502280
        call edx
        mov al,[g_hookVehicleStatus]
        mov edx,dword ptr [g_hookControlVehicle]
        mov byte ptr [edx + 0x36],al
        mov ecx,dword ptr [g_hookControlVehicle]
        mov edx,dword ptr [ecx + 0x460]
        mov dword ptr [edx + 0x598],ebx
        mov al,[g_hookPlayerIndex]
        mov ecx,dword ptr [g_clientCrashPedContext]
        mov byte ptr [ecx],al
        mov eax,[g_hookControlVehicle]
        mov esi,dword ptr [eax + 0x14]
        cmp esi,ebx
        jz branch_100a3126
        mov ecx,0x10
        mov edi,offset g_hookSavedMatrix
        rep movsd
        mov edx,dword ptr [eax + 0x44]
        mov dword ptr [g_hookSavedSpeed],edx
        mov ecx,dword ptr [eax + 0x48]
        mov dword ptr [g_hookSavedSpeed+4],ecx
        mov edx,dword ptr [eax + 0x4c]
        mov dword ptr [g_hookSavedSpeed+8],edx
    branch_100a3126:
        mov ecx,dword ptr [g_hookControlVehicle]
        mov eax,[g_hookVehicleProcess]
        call eax
        mov eax,[g_hookControlVehicle]
        cmp dword ptr [eax + 0x14],ebx
        jz branch_100a3169
        push eax
        call GameIsVehicleInStreamingArea
        test eax,eax
        jnz branch_100a3169
        mov eax,[g_hookControlVehicle]
        push eax
        call GameIsTrainVehicle
        test eax,eax
        jnz branch_100a3169
        mov ecx,dword ptr [g_hookControlVehicle]
        mov edx,dword ptr [ecx + 0x14]
        mov eax,[g_hookSavedMatrix+56]
        mov dword ptr [edx + 0x38],eax
        jmp branch_100a3198
    branch_100a3169:
        mov edx,dword ptr [g_hookControlVehicle]
        mov ecx,dword ptr [edx + 0x14]
        cmp ecx,ebx
        jz branch_100a31a7
        mov eax,[g_hookVehicleProcess]
        cmp eax,0x6f1770
        jz branch_100a3190
        cmp eax,0x6c9260
        jz branch_100a3190
        cmp eax,0x6c7050
        jnz branch_100a31ac
    branch_100a3190:
        mov eax,[g_hookSavedMatrix+56]
        mov dword ptr [ecx + 0x38],eax
    branch_100a3198:
        call RestoreVehicleVerticalSpeed
    branch_100a31a7:
        mov eax,[g_hookVehicleProcess]
    branch_100a31ac:
        cmp eax,0x6bfa30
        jz branch_100a31be
        cmp eax,0x6b9250
        jnz branch_100a323f
    branch_100a31be:
        call RestoreVehicleLean
    branch_100a323f:
        mov edx,dword ptr [g_clientCrashPedContext]
        mov byte ptr [edx],bl
        call ApplyLocalKeys
        mov al,[g_hookSavedCameraMode]
        mov ecx,dword ptr [g_aimInternalCameraMode]
        mov byte ptr [ecx],al
        mov dx,word ptr [g_hookSavedCameraModeWord]
        mov eax,[g_hookCameraModeWord]
        mov word ptr [eax],dx
        call ApplyLocalAim
        popad
        ret
    branch_100a3274:
        mov ecx,dword ptr [g_hookControlVehicle]
    branch_100a327a:
        cmp esi,ebx
        jz branch_100a3331
        cmp dword ptr [esi + 0x598],ebx
        jnz branch_100a3331
        call GameFindLocalPed
        mov ecx,dword ptr [g_hookControlVehicle]
        cmp dword ptr [ecx + 0x460],eax
        jnz branch_100a3331
        test byte ptr [ecx + 0x428],0x10
        jnz branch_100a32f6
        cmp dword ptr [g_hookVehicleVtable],edi
        jnz branch_100a32ba
        or byte ptr [ecx + 0x36],0x20
    branch_100a32ba:
        mov dword ptr [g_hookRestoreKeys],0x1
        call UpdateKeys
        call GetInternalKeys
        mov [g_hookVehicleKeys],eax
        mov word ptr [eax + 0x1c],bx
        mov ecx,dword ptr [g_hookVehicleKeys]
        mov word ptr [ecx + 0x4c],bx
        mov edx,dword ptr [g_hookVehicleKeys]
        mov word ptr [edx + 0x20],bx
        mov eax,[g_hookVehicleKeys]
        mov word ptr [eax + 0x50],bx
        jmp branch_100a32fa
    branch_100a32f6:
        and byte ptr [ecx + 0x36],0xdf
    branch_100a32fa:
        mov edx,dword ptr [g_hookControlVehicle]
        lea ecx,[edx + 0x138]
        mov edx,0x502280
        call edx
        mov ecx,dword ptr [g_hookControlVehicle]
        mov eax,[g_hookVehicleProcess]
        call eax
        cmp dword ptr [g_hookRestoreKeys],ebx
        jz branch_100a332d
        mov dword ptr [g_hookRestoreKeys],ebx
        call ApplyLocalKeys
    branch_100a332d:
        popad
        ret
    branch_100a3331:
        push ecx
        call GameHasOccupiedLinkedVehicle
        test eax,eax
        jnz branch_100a335b
        mov ecx,dword ptr [g_hookControlVehicle]
        push ecx
        call GameIsTrainVehicle
        test eax,eax
        jnz branch_100a335b
        mov edx,dword ptr [g_hookControlVehicle]
        push edx
        call GameIsVehicleInStreamingArea
        test eax,eax
        jz branch_100a33ad
    branch_100a335b:
        mov eax,[g_hookControlVehicle]
        mov esi,dword ptr [eax + 0x14]
        cmp esi,ebx
        jz branch_100a338d
        mov ecx,0x10
        mov edi,offset g_hookSavedMatrix
        rep movsd
        mov ecx,dword ptr [eax + 0x44]
        mov dword ptr [g_hookSavedSpeed],ecx
        mov edx,dword ptr [eax + 0x48]
        mov dword ptr [g_hookSavedSpeed+4],edx
        mov eax,dword ptr [eax + 0x4c]
        mov [g_hookSavedSpeed+8],eax
    branch_100a338d:
        mov edx,dword ptr [g_hookControlVehicle]
        lea ecx,[edx + 0x138]
        mov edx,0x502280
        call edx
        mov ecx,dword ptr [g_hookControlVehicle]
        mov eax,[g_hookVehicleProcess]
        call eax
    branch_100a33ad:
        popad
        ret
    }
    // clang-format on
}
// Retain the unrounded x87 threshold test and native argument cleanup.

__declspec(naked) BOOL __stdcall GameIsVehicleInStreamingArea(void* vehicle)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push ecx
        mov eax,ds:[0x00b7cd98]
        mov eax,dword ptr [eax + 0x14]
        test eax,eax
        mov ecx,dword ptr [ebp + 0x8]
        mov [g_gameLocalPedMatrix],eax
        mov ecx,dword ptr [ecx + 0x14]
        mov dword ptr [g_gameVehicleMatrix],ecx
        jz branch_100b6519
        test ecx,ecx
        jz branch_100b6519
        mov edx,dword ptr [eax + 0x34]
        mov dword ptr [ebp + 0x8],edx
        push ecx
        push ecx
        push eax
        call IsVehicleWithinStreamingDistance
        add esp,8
        pop ecx
        test al,al
        jz branch_100b6519
        add ecx,0x30
        mov dword ptr [ebp + -0x4],ecx
        mov byte ptr [ebp + 0xb],0x0
        push 0x0
        push dword ptr [ebp + -0x4]
        mov edx,0x410ce0
        call edx
        mov byte ptr [ebp + 0xb],al
        pop edx
        pop edx
        mov al,byte ptr [ebp + 0xb]
        test al,al
        jz branch_100b6519
        mov eax,0x1
        mov esp,ebp
        pop ebp
        ret 0x4
    branch_100b6519:
        xor eax,eax
        mov esp,ebp
        pop ebp
        ret 0x4
    }
    // clang-format on
}

// Raw GTA collision method ABI; suppression returns with RET8.

__declspec(naked) void GameHookFilterAutomobileCollision()
{
    // clang-format off
    __asm {
        mov g_hookContactThis,ecx
        mov edx,[esp]
        mov g_hookContactReturn,edx
        mov edx,[esp+4]
        mov g_hookContactOther,edx
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        cmp g_hookContactThis,0
        je original
        cmp g_hookContactOther,0
        je original
        mov edx,g_hookContactOther
        movsx eax,word ptr [edx+0x22]
        cmp eax,400
        jl original
        mov ecx,g_hookContactOther
        movsx edx,word ptr [ecx+0x22]
        cmp edx,611
        jg original
        mov eax,g_hookContactThis
        cmp dword ptr [eax+0x460],0
        je original
        mov ecx,g_hookContactOther
        cmp dword ptr [ecx+0x460],0
        je original
        popad
        mov eax,0
        ret 8
    original:
        popad
        mov edx,0x6ace70
        jmp edx
    }
    // clang-format on
}

// Raw GTA collision method ABI; suppression returns with RET8.

__declspec(naked) void GameHookFilterBikeCollision()
{
    // clang-format off
    __asm {
        mov g_hookContactThis,ecx
        mov edx,[esp]
        mov g_hookContactReturn,edx
        mov edx,[esp+4]
        mov g_hookContactOther,edx
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        cmp g_hookContactThis,0
        je original
        cmp g_hookContactOther,0
        je original
        mov edx,g_hookContactOther
        movsx eax,word ptr [edx+0x22]
        cmp eax,400
        jl original
        mov ecx,g_hookContactOther
        movsx edx,word ptr [ecx+0x22]
        cmp edx,611
        jg original
        mov eax,g_hookContactThis
        cmp dword ptr [eax+0x460],0
        je original
        mov ecx,g_hookContactOther
        cmp dword ptr [ecx+0x460],0
        je original
        popad
        mov eax,0
        ret 8
    original:
        popad
        mov edx,0x6bdea0
        jmp edx
    }
    // clang-format on
}

// Raw GTA collision method ABI; suppression returns with RET8.

__declspec(naked) void GameHookFilterBoatCollision()
{
    // clang-format off
    __asm {
        mov g_hookContactThis,ecx
        mov edx,[esp]
        mov g_hookContactReturn,edx
        mov edx,[esp+4]
        mov g_hookContactOther,edx
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        cmp g_hookContactThis,0
        je original
        cmp g_hookContactOther,0
        je original
        mov edx,g_hookContactOther
        movsx eax,word ptr [edx+0x22]
        cmp eax,400
        jl original
        mov ecx,g_hookContactOther
        movsx edx,word ptr [ecx+0x22]
        cmp edx,611
        jg original
        mov eax,g_hookContactThis
        cmp dword ptr [eax+0x460],0
        je original
        mov ecx,g_hookContactOther
        cmp dword ptr [ecx+0x460],0
        je original
        popad
        mov eax,0
        ret 8
    original:
        popad
        mov edx,0x6c8ae0
        jmp edx
    }
    // clang-format on
}

// Raw GTA collision method ABI; suppression returns with RET8.

__declspec(naked) void GameHookFilterPhysicalEntityCollision()
{
    // clang-format off
    __asm {
        mov g_hookContactThis,ecx
        mov edx,[esp]
        mov g_hookContactReturn,edx
        mov edx,[esp+4]
        mov g_hookContactOther,edx
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        cmp g_hookContactThis,0
        je original
        cmp g_hookContactOther,0
        je original
        mov edx,g_hookContactOther
        movsx eax,word ptr [edx+0x22]
        cmp eax,400
        jl original
        mov ecx,g_hookContactOther
        movsx edx,word ptr [ecx+0x22]
        cmp edx,611
        jg original
        mov eax,g_hookContactThis
        cmp dword ptr [eax+0x460],0
        je original
        mov ecx,g_hookContactOther
        cmp dword ptr [ecx+0x460],0
        je original
        popad
        mov eax,0
        ret 8
    original:
        popad
        mov edx,0x546d00
        jmp edx
    }
    // clang-format on
}

__declspec(naked) void GameHookFilterCollisionTest()
{
    // clang-format off
    __asm {
        pushad
        cmp g_pNetGame,0
        je original
        mov eax,g_pNetGame
        movzx ecx,byte ptr [eax+0x232]
        test ecx,ecx
        je original
        popad
        xor eax,eax
        ret
    original:
        popad
        mov eax,0x41a990
        jmp eax
    }
    // clang-format on
}

__declspec(naked) void GameHookResolvePedPlayerContext()
{
    // clang-format off
    __asm {
        mov g_hookPedQueryThis,ecx
        mov eax,[esp+4]
        mov g_hookPedQueryPed,eax
        pushad
        cmp g_pNetGame,0
        je original
        call GameFindLocalPed
        cmp g_hookPedQueryPed,eax
        jne original
        mov eax,g_clientCrashPedContext
        movzx ecx,byte ptr [eax]
        test ecx,ecx
        je original
        popad
        xor eax,eax
        mov al,1
        ret 4
    original:
        popad
        sub esp,12
        push esi
        mov esi,ecx
        mov eax,0x4b35a6
        jmp eax
    }
    // clang-format on
}
// Raw siren query returns AL. The one-shot path deliberately leaves upper EAX.

__declspec(naked) void GameHookOverrideVehicleSiren()
{
    // clang-format off
    __asm {
        mov eax,g_hookSirenOnce
        test eax,eax
        je backend
        mov g_hookSirenOnce,0
        mov al,1
        ret
    backend:
        mov g_hookSirenVehicle,ecx
        mov edx,0x6d8470
        call edx
        mov g_hookSirenResult,al
        mov al,g_hookSirenResult
        test al,al
        jne finish
        pushad
        mov eax,g_pNetGame
        test eax,eax
        je restore
        mov eax,[eax+0x3de]
        mov ecx,[eax+0xc]
        test ecx,ecx
        je restore
        mov edx,g_hookSirenVehicle
        push edx
        call CVehiclePool::Find
        cmp ax,0xffff
        mov g_hookSirenVehicleId,ax
        je restore
        mov ecx,g_pNetGame
        mov edx,[ecx+0x3de]
        mov ecx,[edx+0xc]
        push eax
        call CVehiclePool::Get
        mov ecx,eax
        call CVehicle::HasSiren
        test eax,eax
        je restore
        mov g_hookSirenResult,1
    restore:
        popad
    finish:
        mov al,g_hookSirenResult
        ret
    }
    // clang-format on
}

BOOL GameNotifyEnterVehicle()
{
    if (!g_pNetGame)
        return TRUE;
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    g_hookEventVehiclePool = *(CVehiclePool**)(pools + 0xc);
    CPlayerPool* players = *(CPlayerPool**)(pools + 8);
    g_hookEventLocalPlayer = *(CLocalPlayer**)((BYTE*)players + 0x1e);
    g_hookEventVehicleId = g_hookEventVehiclePool->Find((void*)g_hookControlVehicle);
    WORD id = g_hookEventVehicleId;
    if (id == 0xffff || id >= 2000 || !g_hookEventVehiclePool->m_bNotEmpty[id])
        return FALSE;
    g_hookEnterVehicle = g_hookEventVehiclePool->m_pObjects[id];
    if (g_hookEnterVehicle->m_dwLocked || *(short*)((BYTE*)g_hookEnterVehicle->m_pGameVehicle + 0x22) == 0x23a)
        return FALSE;
    if (g_hookEventLocalPlayer)
    {
        CPed* ped = *(CPed**)g_hookEventLocalPlayer;
        if (ped && ped->HasDanceState())
            return FALSE;
        if (g_hookEventLocalPlayer)
        {
            ped = *(CPed**)g_hookEventLocalPlayer;
            if (ped && ped->HasDanceStyle())
                return FALSE;
        }
    }
    BYTE* driver = *(BYTE**)((BYTE*)g_hookEnterVehicle->m_pGameVehicle + 0x460);
    if (driver)
    {
        if (*(DWORD*)(driver + 0x598))
            return FALSE;
        WORD player = players->Find(driver);
        if (players->IsConnected(player) && players->GetPlayerInfoFlag(player))
            return FALSE;
    }
    // Native deliberately has no local-player null guard on this final path.
    CPed* ped = *(CPed**)g_hookEventLocalPlayer;
    if (ped && ped->GetCurrentWeapon() == 46)
    {
        ped = *(CPed**)g_hookEventLocalPlayer;
        ped->SetArmedWeapon(0, 0);
    }
    g_hookEventLocalPlayer->EnterVehicle(g_hookEventVehicleId, FALSE);
    return TRUE;
}

WORD GameResolveDamagePlayer(void* entity)
{
    if (!entity)
        return 0xffff;
    CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
    WORD result = players->Find(entity);
    if (result == 0xffff)
    {
        CVehiclePool* vehicles = *(CVehiclePool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0xc);
        WORD vehicle = vehicles->Find(entity);
        if (vehicle != 0xffff)
        {
            BYTE* state = (BYTE*)players;
            LONG last = *(LONG*)(state + 0x22);
            for (DWORD slot = 0; (LONG)slot <= last; ++slot)
            {
                WORD player = (WORD)slot;
                if (player < 1004 && *(DWORD*)(state + 0xfd6 + player * 4))
                {
                    BYTE* entry = *(BYTE**)(state + 0x26 + player * 4);
                    BYTE* remote = entry ? *(BYTE**)(entry + 8) : 0;
                    if (*(WORD*)(remote + 2) == vehicle)
                    {
                        result = player;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

WORD GameResolveDamageActor(void* entity)
{
    if (!entity)
        return 0xffff;
    CActorPool* actors = *(CActorPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 4);
    return actors->Find(entity);
}
// Observed first four DWORDs only, not a complete native allocation layout.
struct GameDamageResponsePrefix
{
    void* entity;
    float damage;
    DWORD bodyPart, weapon;
};

BOOL __stdcall GameNotifyPedDamage(void* response, void* ped)
{
    void* local = GameFindLocalPed();
    if (!g_pNetGame)
        return FALSE;
    GameDamageResponsePrefix* damage = (GameDamageResponsePrefix*)response;
    void* attacker = damage->entity;
    if (attacker != local && ped && *(DWORD*)ped == 0x86c0a8)
        return TRUE;
    bool taken = ped == local;
    if (!taken && attacker != local)
        return FALSE;
    CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
    WORD player;
    if (taken)
    {
        BYTE* localPlayer = *(BYTE**)((BYTE*)players + 0x1e);
        BYTE* protectedObject = *(BYTE**)(localPlayer + 0x2de);
        if (protectedObject)
        {
            if (*(void**)(protectedObject + 0x40) == attacker || damage->weapon == 54)
                return TRUE;
        }
        player = GameResolveDamagePlayer(attacker);
        (*(CLocalPlayer**)((BYTE*)players + 0x1e))->SendTakeDamage(player, damage->damage, damage->weapon, damage->bodyPart);
    }
    else
    {
        player = GameResolveDamagePlayer(ped);
        if (player == 0xffff)
        {
            WORD actor = GameResolveDamageActor(ped);
            if (actor != 0xffff)
            {
                (*(CLocalPlayer**)((BYTE*)players + 0x1e))->SendActorDamage(actor, damage->damage, damage->weapon, damage->bodyPart);
                return TRUE;
            }
        }
        else
        {
            (*(CLocalPlayer**)((BYTE*)players + 0x1e))->SendGiveDamage(player, damage->damage, damage->weapon, damage->bodyPart);
            if (*(DWORD*)((BYTE*)players->GetPlayer(player) + 0x1c))
                return TRUE;
        }
    }
    BYTE* settings = *(BYTE**)((BYTE*)g_pNetGame + 0x3d5);
    if (settings[0x22])
    {
        BYTE team = (*(BYTE**)((BYTE*)players + 0x1e))[0x130];
        if (team != 0xff && player != 0xffff)
        {
            CPlayerPool* reloaded = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
            if (((BYTE*)reloaded->GetPlayer(player))[0x19] == team)
                return TRUE;
        }
    }
    return FALSE;
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookDrawGangZones()
{
    // clang-format off
    __asm {
        pushad
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a3c60_a3c7c
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0x18]
        test ecx, ecx
        je hook_a3c60_a3c7c
        call CGangZonePool::Draw
    hook_a3c60_a3c7c:
        popad
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookMarkRemotePedState()
{
    // clang-format off
    __asm {
        pushad
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a3c80_a3c9e
        mov eax, dword ptr [eax + 0x3d5]
        cmp byte ptr [eax], 0
        je hook_a3c80_a3c9e
        popad
        mov dword ptr [esi + 0x4d4], eax
        jmp hook_a3c80_a3c9f
    hook_a3c80_a3c9e:
        popad
    hook_a3c80_a3c9f:
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookNotifyPickupCollected()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookPickupBackend], esi
        pushad
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a3ca0_a3cd2
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0x10]
        test ecx, ecx
        je hook_a3ca0_a3cd2
        mov edx, dword ptr [g_hookPickupBackend]
        add edx, 0xff687740
        shr edx, 5
        push edx
        call CPickupPool::SendNotification
    hook_a3ca0_a3cd2:
        popad
        mov al, byte ptr [esi + 0x1c]
        cmp al, 6
        push 0x4579cb
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookResolveMultiplayerMenuText()
{
    // clang-format off
    __asm {
        sub esp, 0x20
        push esi
        push edi
        mov edi, dword ptr [esp + 0x2c]
        pushad
        mov dword ptr [g_hookPedControlThis], edi
        mov dword ptr [g_hookMenuTextResult], 0
        cmp dword ptr [g_pNetGame], 0
        je hook_a3d90_a3e1c
        mov eax, dword ptr [g_hookPedControlThis]
        movsx ecx, byte ptr [eax]
        cmp ecx, 0x53
        jne hook_a3d90_a3e1c
        mov edx, dword ptr [g_hookPedControlThis]
        movsx eax, byte ptr [edx + 1]
        cmp eax, 0x41
        jne hook_a3d90_a3e1c
        mov ecx, dword ptr [g_hookPedControlThis]
        movsx edx, byte ptr [ecx + 2]
        cmp edx, 0x4d
        jne hook_a3d90_a3e1c
        mov eax, dword ptr [g_hookPedControlThis]
        movsx ecx, byte ptr [eax + 3]
        cmp ecx, 0x50
        jne hook_a3d90_a3e1c
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetMenuPool
        test eax, eax
        je hook_a3d90_a3e1c
        mov edx, dword ptr [g_hookPedControlThis]
        add edx, 4
        push edx
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetMenuPool
        mov ecx, eax
        call CMenuPool::GetTextPointer
        mov dword ptr [g_hookMenuTextResult], eax
    hook_a3d90_a3e1c:
        popad
        cmp dword ptr [g_hookMenuTextResult], 0
        je hook_a3d90_a3e33
        mov eax, dword ptr [g_hookMenuTextResult]
        pop edi
        pop esi
        add esp, 0x20
        ret 4
    hook_a3d90_a3e33:
        mov eax, 0x6a0059
        jmp eax
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookGetContextPlayerSpeed()
{
    // clang-format off
    __asm {
        cmp dword ptr [g_pGame], 0
        je hook_a4770_a47bb
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        test eax, eax
        je hook_a4770_a47bb
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::IsInVehicle
        test eax, eax
        je hook_a4770_a47bb
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::IsPassenger
        test eax, eax
        je hook_a4770_a47bb
        lea eax, [g_hookPassengerCameraPosition]
        ret
    hook_a4770_a47bb:
        mov edx, 0x56e090
        jmp edx
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookHandleVehicleTowLink()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookTrailerBackend], ecx
        pushad
        cmp dword ptr [g_pNetGame], 0
        je hook_a49d0_a4a90
        cmp dword ptr [g_vehicleDetachingTrailer], 0
        jne hook_a49d0_a4a90
        cmp dword ptr [g_hookTrailerBackend], 0
        je hook_a49d0_a4a90
        mov eax, dword ptr [g_hookTrailerBackend]
        push eax
        call HasTrailerHealth
        add esp, 4
        test al, al
        je hook_a49d0_a4a90
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetVehiclePool
        mov dword ptr [g_hookTrailerPool], eax
        mov ecx, dword ptr [g_hookTrailerBackend]
        mov edx, dword ptr [ecx + 0x4c4]
        push edx
        mov ecx, dword ptr [g_hookTrailerPool]
        call CVehiclePool::Find
        mov word ptr [g_hookTrailerId], ax
        movzx eax, word ptr [g_hookTrailerId]
        cmp eax, 0xffff
        je hook_a49d0_a4a90
        mov cx, word ptr [g_hookTrailerId]
        push ecx
        mov ecx, dword ptr [g_hookTrailerPool]
        call CVehiclePool::Get
        mov dword ptr [g_hookTrailerVehicle], eax
        cmp dword ptr [g_hookTrailerVehicle], 0
        je hook_a49d0_a4a90
        mov ecx, dword ptr [g_hookTrailerVehicle]
        call CVehicle::DriverIsPlayerPed
        test eax, eax
        jne hook_a49d0_a4a90
        mov edx, dword ptr [g_hookTrailerVehicle]
        cmp dword ptr [edx + 0x48], 0
        je hook_a49d0_a4a90
        popad
        ret
    hook_a49d0_a4a90:
        popad
        mov eax, 0x6a4400
        jmp eax
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookUpdateAttachedObjectRotation()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookObjectSavedStack], esp
        mov dword ptr [g_hookObjectBackend], ecx
        pushad
        mov ecx, dword ptr [g_hookObjectBackend]
        mov ebx, 0x546ff0
        call ebx
        mov dword ptr [g_hookObjectResult], eax
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a4c30_a4c81
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0x14]
        test ecx, ecx
        je hook_a4c30_a4c81
        mov edx, dword ptr [g_hookObjectBackend]
        push edx
        call CObjectPool::Find
        test eax, eax
        mov dword ptr [g_hookObjectRotationWrapper], eax
        je hook_a4c30_a4c81
        mov ecx, eax
        call CObject::UpdateAttachedObjectRotation
    hook_a4c30_a4c81:
        popad
        mov eax, dword ptr [g_hookObjectResult]
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookRenderMultiplayerObjects()
{
    // clang-format off
    __asm {
        mov eax, 0x553aa0
        call eax
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a4df0_a4e18
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0x14]
        test ecx, ecx
        mov dword ptr [g_hookObjectDrawPool], ecx
        je hook_a4df0_a4e18
        call CObjectPool::Draw
    hook_a4df0_a4e18:
        mov ecx, dword ptr [g_debugObjectPool]
        test ecx, ecx
        je hook_a4df0_a4e27
        call CObjectPool::Draw
    hook_a4df0_a4e27:
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookRenderLateMultiplayerObjects()
{
    // clang-format off
    __asm {
        mov eax, 0x5531e0
        call eax
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je hook_a4e30_a4e58
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [eax + 0x14]
        test ecx, ecx
        mov dword ptr [g_hookObjectDrawPool], ecx
        je hook_a4e30_a4e58
        call CObjectPool::DrawLast
    hook_a4e30_a4e58:
        mov ecx, dword ptr [g_debugObjectPool]
        test ecx, ecx
        je hook_a4e30_a4e67
        call CObjectPool::DrawLast
    hook_a4e30_a4e67:
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an address declaration only.

__declspec(naked) void GameHookFilterObjectRenderList()
{
    // clang-format off
    __asm {
        push esi
        mov esi, dword ptr [esp + 8]
        mov dword ptr [g_hookObjectDrawBackend], esi
        pushad
        cmp dword ptr [g_pNetGame], 0
        je hook_a4e70_a4f0e
        cmp dword ptr [g_hookObjectDrawBackend], 0
        je hook_a4e70_a4f0e
        mov eax, dword ptr [g_hookObjectDrawBackend]
        cmp dword ptr [eax], 0x866f60
        jne hook_a4e70_a4f0e
        mov ecx, dword ptr [g_hookObjectDrawBackend]
        mov edx, dword ptr [ecx + 0x1c]
        and edx, 0x80000000
        je hook_a4e70_a4f0e
        mov eax, dword ptr [g_hookObjectDrawBackend]
        push eax
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetObjectPool
        mov ecx, eax
        call CObjectPool::Find
        mov dword ptr [g_hookObjectDrawWrapper], eax
        cmp dword ptr [g_hookObjectDrawWrapper], 0
        je hook_a4e70_a4f0e
        mov ecx, dword ptr [g_hookObjectDrawWrapper]
        cmp dword ptr [ecx + 0x118b], 0
        jne hook_a4e70_a4f0b
        mov edx, dword ptr [g_hookObjectDrawWrapper]
        push edx
        call IsObjectDrawDistanceFar
        add esp, 4
        test al, al
        jne hook_a4e70_a4f0b
        mov eax, dword ptr [g_hookObjectDrawWrapper]
        movzx ecx, byte ptr [eax + 0x1199]
        test ecx, ecx
        je hook_a4e70_a4f0e
    hook_a4e70_a4f0b:
        popad
        pop esi
        ret
    hook_a4e70_a4f0e:
        cmp dword ptr [g_debugObjectPool], 0
        je hook_a4e70_a4f85
        cmp dword ptr [g_hookObjectDrawBackend], 0
        je hook_a4e70_a4f85
        mov edx, dword ptr [g_hookObjectDrawBackend]
        cmp dword ptr [edx], 0x866f60
        jne hook_a4e70_a4f85
        mov eax, dword ptr [g_hookObjectDrawBackend]
        mov ecx, dword ptr [eax + 0x1c]
        and ecx, 0x80000000
        je hook_a4e70_a4f85
        mov edx, dword ptr [g_hookObjectDrawBackend]
        push edx
        mov ecx, dword ptr [g_debugObjectPool]
        call CObjectPool::Find
        mov dword ptr [g_hookObjectDrawWrapper], eax
        cmp dword ptr [g_hookObjectDrawWrapper], 0
        je hook_a4e70_a4f85
        mov eax, dword ptr [g_hookObjectDrawWrapper]
        cmp dword ptr [eax + 0x118b], 0
        jne hook_a4e70_a4f82
        mov ecx, dword ptr [g_hookObjectDrawWrapper]
        push ecx
        call IsObjectDrawDistanceFar
        add esp, 4
        test al, al
        je hook_a4e70_a4f85
    hook_a4e70_a4f82:
        popad
        pop esi
        ret
    hook_a4e70_a4f85:
        popad
        mov esi, dword ptr [g_hookObjectDrawBackend]
        movsx eax, word ptr [esi + 0x22]
        mov edx, 0x5534b9
        jmp edx
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.

__declspec(naked) void GameHookApplyCustomObjectMaterials()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookMaterialReturn], eax
        mov dword ptr [g_hookMaterialBackend], ecx
        pushad
        mov eax, dword ptr [g_hookMaterialBackend]
        test eax, eax
        je hook_a42d0_a42f3
        mov cx, word ptr [eax + 0x22]
        mov word ptr [g_clientCrashLastRenderedObject], cx
    hook_a42d0_a42f3:
        mov ecx, dword ptr [g_pNetGame]
        test ecx, ecx
        mov dword ptr [g_hookObjectDrawWrapper], 0
        mov esi, 0x80000000
        je hook_a42d0_a4366
        test eax, eax
        je hook_a42d0_a4366
        test dword ptr [eax + 0x1c], esi
        je hook_a42d0_a4366
        mov edx, dword ptr [ecx + 0x3de]
        mov ecx, dword ptr [edx + 0x14]
        push eax
        call CObjectPool::Find
        test eax, eax
        mov dword ptr [g_hookObjectDrawWrapper], eax
        jne hook_a42d0_a435a
        mov eax, dword ptr [g_pNetGame]
        mov ecx, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [ecx + 8]
        test ecx, ecx
        mov dword ptr [g_hookMaterialPlayerPool], ecx
        je hook_a42d0_a4361
        mov edx, dword ptr [g_hookMaterialBackend]
        push edx
        call CPlayerPool::FindAccessory
        test eax, eax
        mov dword ptr [g_hookObjectDrawWrapper], eax
        je hook_a42d0_a4361
    hook_a42d0_a435a:
        mov ecx, eax
        call CObject::BeforeMaterialRender
    hook_a42d0_a4361:
        mov eax, dword ptr [g_hookMaterialBackend]
    hook_a42d0_a4366:
        mov ecx, dword ptr [g_debugObjectPool]
        test ecx, ecx
        je hook_a42d0_a438f
        test eax, eax
        je hook_a42d0_a438f
        test dword ptr [eax + 0x1c], esi
        je hook_a42d0_a438f
        push eax
        call CObjectPool::Find
        test eax, eax
        mov dword ptr [g_hookObjectDrawWrapper], eax
        je hook_a42d0_a438f
        mov ecx, eax
        call CObject::BeforeMaterialRender
    hook_a42d0_a438f:
        popad
        mov eax, 0x59f180
        call eax
        pushad
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        mov ecx, dword ptr [g_hookObjectDrawWrapper]
        je hook_a42d0_a43b6
        test ecx, ecx
        je hook_a42d0_a43b6
        call CObject::AfterMaterialRender
        mov ecx, dword ptr [g_hookObjectDrawWrapper]
    hook_a42d0_a43b6:
        mov eax, dword ptr [g_debugObjectPool]
        test eax, eax
        je hook_a42d0_a43c8
        test ecx, ecx
        je hook_a42d0_a43c8
        call CObject::AfterMaterialRender
    hook_a42d0_a43c8:
        popad
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.

__declspec(naked) void GameHookUpdateSurfingAttachment()
{
    // clang-format off
    __asm {
        mov edx, 0x5647f0
        call edx
        pushad
        mov esi, dword ptr [g_pNetGame]
        test esi, esi
        je hook_a46b0_a4768
        mov eax, dword ptr [esi + 0x3de]
        mov eax, dword ptr [eax + 8]
        test eax, eax
        je hook_a46b0_a46e1
        mov ecx, dword ptr [eax + 0x1e]
        call CLocalPlayer::ApplySurfingPhysics
        mov esi, dword ptr [g_pNetGame]
    hook_a46b0_a46e1:
        test esi, esi
        je hook_a46b0_a4768
        mov ecx, dword ptr [esi + 0x3de]
        mov eax, dword ptr [ecx + 8]
        test eax, eax
        je hook_a46b0_a4768
        xor edx, edx
        mov dword ptr [g_hookSurfingIndex], edx
        mov edi, edi
    hook_a46b0_a4700:
        cmp dx, 0x3ec
        jae hook_a46b0_a4759
        mov eax, dword ptr [esi + 0x3de]
        mov ecx, dword ptr [eax + 8]
        movzx eax, dx
        shl eax, 2
        mov edi, dword ptr [eax + ecx + 0xfd6]
        test edi, edi
        je hook_a46b0_a4759
        mov eax, dword ptr [eax + ecx + 0x26]
        test eax, eax
        je hook_a46b0_a472e
        mov ecx, dword ptr [eax + 8]
        jmp hook_a46b0_a4730
    hook_a46b0_a472e:
        xor ecx, ecx
    hook_a46b0_a4730:
        test ecx, ecx
        mov dword ptr [g_hookSurfingRemote], ecx
        je hook_a46b0_a4759
        mov eax, dword ptr [ecx + 4]
        test eax, eax
        je hook_a46b0_a4759
        mov al, byte ptr [ecx + 0x1a]
        test al, al
        je hook_a46b0_a4759
        call CRemotePlayer::ApplySurfingMatrix
        mov esi, dword ptr [g_pNetGame]
        mov edx, dword ptr [g_hookSurfingIndex]
    hook_a46b0_a4759:
        inc edx
        cmp edx, 0x3ec
        mov dword ptr [g_hookSurfingIndex], edx
        jne hook_a46b0_a4700
    hook_a46b0_a4768:
        popad
        ret
    }
    // clang-format on
}

// Raw installed GTA ABI; void() is an installation-address type only.

__declspec(naked) void GameHookTestMultiplayerCollisionShapes()
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        mov eax, dword ptr [ebp + 8]
        mov ecx, dword ptr [eax]
        mov dword ptr [g_hookCollisionFirst], ecx
        mov edx, dword ptr [eax + 4]
        mov dword ptr [g_hookCollisionFirst+4], edx
        mov ecx, dword ptr [eax + 8]
        mov dword ptr [g_hookCollisionFirst+8], ecx
        mov edx, dword ptr [eax + 0xc]
        mov dword ptr [g_hookCollisionFirst+12], edx
        mov eax, dword ptr [eax + 0x10]
        push esi
        mov esi, dword ptr [ebp + 0xc]
        mov dword ptr [g_hookCollisionFirst+16], eax
        mov ecx, esi
        mov edx, dword ptr [ecx]
        mov dword ptr [g_hookCollisionSecond], edx
        mov eax, dword ptr [ecx + 4]
        mov dword ptr [g_hookCollisionSecond+4], eax
        mov edx, dword ptr [ecx + 8]
        mov dword ptr [g_hookCollisionSecond+8], edx
        mov eax, dword ptr [ecx + 0xc]
        mov dword ptr [g_hookCollisionSecond+12], eax
        mov ecx, dword ptr [ecx + 0x10]
        mov dword ptr [g_hookCollisionSecond+16], ecx
        mov byte ptr [g_hookCollisionResult], 0
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 8]
        mov edx, 0x41ac40
        call edx
        mov byte ptr [g_hookCollisionResult], al
        pop edx
        pop edx
        push esi
        call IsCollisionPointWithinBounds
        add esp, 4
        test al, al
        jne hook_a56b0_a5818
        mov ecx, dword ptr [g_pNetGame]
        test ecx, ecx
        mov al, byte ptr [g_hookCollisionResult]
        je hook_a56b0_a57ab
        test al, al
        jne hook_a56b0_a57ab
        mov edx, dword ptr [ecx + 0x3de]
        mov ecx, dword ptr [edx + 0x14]
        push g_hookCollisionSecond
        push g_hookCollisionFirst
        call CObjectPool::TestCollisionShapes
        test al, al
        je hook_a56b0_a57a6
        mov al, 1
        mov byte ptr [g_hookCollisionResult], al
        jmp hook_a56b0_a57ab
    hook_a56b0_a57a6:
        mov al, byte ptr [g_hookCollisionResult]
    hook_a56b0_a57ab:
        mov ecx, dword ptr [g_debugObjectPool]
        test ecx, ecx
        je hook_a56b0_a57da
        test al, al
        jne hook_a56b0_a57da
        push g_hookCollisionSecond
        push g_hookCollisionFirst
        call CObjectPool::TestCollisionShapes
        test al, al
        je hook_a56b0_a57d5
        mov al, 1
        mov byte ptr [g_hookCollisionResult], al
        jmp hook_a56b0_a57da
    hook_a56b0_a57d5:
        mov al, byte ptr [g_hookCollisionResult]
    hook_a56b0_a57da:
        mov ecx, dword ptr [g_pNetGame]
        test ecx, ecx
        je hook_a56b0_a581d
        mov dl, byte ptr [ecx + 0x232]
        test dl, dl
        jne hook_a56b0_a581d
        test al, al
        jne hook_a56b0_a581d
        mov eax, dword ptr [ecx + 0x3de]
        mov ecx, dword ptr [eax + 0xc]
        push g_hookCollisionSecond
        push g_hookCollisionFirst
        call CVehiclePool::TestCollisionShapes
        test al, al
        je hook_a56b0_a5818
        mov al, 1
        mov byte ptr [g_hookCollisionResult], al
        pop esi
        pop ebp
        ret
    hook_a56b0_a5818:
        mov al, byte ptr [g_hookCollisionResult]
    hook_a56b0_a581d:
        pop esi
        pop ebp
        ret
    }
    // clang-format on
}

BOOL GameShouldBlockVehicleDamage(void* vehicle, void* attacker, DWORD unused)
{
    (void)unused;
    if (!g_pNetGame || !g_pGame || !g_pGame->GetPlayerPed() || !g_pGame->GetPlayerPed()->IsInVehicle() || g_pGame->GetPlayerPed()->IsPassenger() ||
        g_pGame->GetPlayerPed()->GetVehicle() != vehicle)
        return FALSE;
    WORD id = GameResolveDamagePlayer(attacker);
    g_hookDamagePlayerId = id;
    if (id == 0xffff)
        return FALSE;
    CNetGame* net = (CNetGame*)g_pNetGame;
    CPlayerPool* players = net->pools->players;
    g_hookDamagePlayerPool = players;
    if (!players)
        return FALSE;
    if (!(*(BYTE**)(net->nativeState + 0x3d5))[0x22])
        return FALSE;
    BYTE team = players->local->m_state.team;
    if (team == 0xff)
        return FALSE;
    return net->pools->players->GetPlayer(id)->nativeState[0x19] == team ? TRUE : FALSE;
}

__declspec(naked) void GameHookFilterVehicleDamage()
{
    // clang-format off
    __asm {
        mov g_hookVehicleDamageReceiver,ecx
        mov eax,[esp]
        mov g_hookVehicleDamageReturn,eax
        mov eax,[esp+4]
        mov g_hookVehicleDamageAttacker,eax
        mov eax,[esp+8]
        mov g_hookVehicleDamageWord,eax
        pushad
        push g_hookVehicleDamageWord
        push g_hookVehicleDamageAttacker
        push g_hookVehicleDamageReceiver
        call GameShouldBlockVehicleDamage
        add esp,0ch
        mov g_hookVehicleDamageBlocked,eax
        popad
        cmp g_hookVehicleDamageBlocked,0
        je vehicle_damage_continue
        xor eax,eax
        ret 18h
    vehicle_damage_continue:
        cmp g_gameVersion,1
        jne vehicle_damage_eu
        push -1
        mov eax,404cdch
        jmp eax
    vehicle_damage_eu:
        push -1
        mov eax,404ce3h
        jmp eax
    }
    // clang-format on
}

void __stdcall GameRecordBulletHit(const CVector* origin, const CVector* target, const CVector* collision, void** entity)
{
    (void)target;
    memset(&g_hookBulletHitData, 0, sizeof(g_hookBulletHitData));
    memcpy(&g_hookBulletHitData.origin, origin, 12);
    memcpy(&g_hookBulletHitData.target, collision, 12);
    if (entity)
    {
        void* hit = *entity;
        g_hookBulletHitEntity = hit;
        if (hit && *(CMatrix**)((BYTE*)hit + 0x14))
        {
            if (!g_netStatsShotCompMode)
            {
                memset(&g_hookBulletInverseMatrix, 0, sizeof(g_hookBulletInverseMatrix));
                memset(&g_hookBulletOrthoMatrix, 0, sizeof(g_hookBulletOrthoMatrix));
                GameOrthoNormalizeRwMatrix(&g_hookBulletOrthoMatrix, *(CMatrix**)((BYTE*)hit + 0x14));
                GameInvertRwMatrix(&g_hookBulletInverseMatrix, &g_hookBulletOrthoMatrix);
                GameTransformPoint(&g_hookBulletHitData.offset, &g_hookBulletInverseMatrix, collision);
                hit = g_hookBulletHitEntity;
            }
            else
            {
                CMatrix* const* matrix = (CMatrix* const*)((BYTE*)hit + 0x14);
                g_hookBulletHitData.offset.x = collision->x - (*matrix)->position.x;
                g_hookBulletHitData.offset.y = collision->y - (*matrix)->position.y;
                g_hookBulletHitData.offset.z = collision->z - (*matrix)->position.z;
            }
            g_hookBulletHitData.entity = hit;
        }
    }
    g_pGame->GetPlayerPed()->SetBulletData(&g_hookBulletHitData);
}

__declspec(naked) void GameHookProcessShotLineOfSight()
{
    // clang-format off
    __asm {
        mov eax,[esp+4]
        mov g_hookShotArguments,eax
        mov eax,[esp+8]
        mov [g_hookShotArguments+4],eax
        mov eax,[esp+0ch]
        mov [g_hookShotArguments+8],eax
        mov eax,[esp+10h]
        mov [g_hookShotArguments+12],eax
        mov eax,[esp+14h]
        mov [g_hookShotArguments+16],eax
        mov eax,[esp+18h]
        mov [g_hookShotArguments+20],eax
        mov eax,[esp+1ch]
        mov [g_hookShotArguments+24],eax
        mov eax,[esp+20h]
        mov [g_hookShotArguments+28],eax
        pushad
        call GameFindLocalPed
        cmp g_hookShotArguments,eax
        je shot_with_collision
        popad
        ret 20h
    shot_with_collision:
        mov eax,g_pNetGame
        test eax,eax
        je shot_fire_local
        mov eax,[eax+3deh]
        mov ecx,[eax+8]
        test ecx,ecx
        je shot_fire_local
        call CPlayerPool::ForceCollision
    shot_fire_local:
        mov ecx,g_pGame
        test ecx,ecx
        je shot_restore_collision
        call CGame::GetPlayerPed
        test eax,eax
        je shot_restore_collision
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        mov ecx,eax
        call CPed::FireWeapon
    shot_restore_collision:
        mov eax,g_pNetGame
        test eax,eax
        je shot_finished
        mov ecx,[eax+3deh]
        mov ecx,[ecx+8]
        test ecx,ecx
        je shot_finished
        call CPlayerPool::RestoreCollision
    shot_finished:
        popad
        ret 20h
    }
    // clang-format on
}

__declspec(naked) void GameHookProcessShotLineOfSightSimple()
{
    // clang-format off
    __asm {
        mov eax,[esp+4]
        mov g_hookShotArguments,eax
        pushad
        call GameFindLocalPed
        cmp g_hookShotArguments,eax
        je shot_three_local
        popad
        ret 0ch
    shot_three_local:
        mov ecx,g_pGame
        test ecx,ecx
        je shot_three_finished
        call CGame::GetPlayerPed
        test eax,eax
        je shot_three_finished
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        mov ecx,eax
        call CPed::FireWeapon
    shot_three_finished:
        popad
        ret 0ch
    }
    // clang-format on
}

__declspec(naked) void GameHookAdjustShotRayPoint()
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        pushfd
        pushad
        lea eax,[ebp+1ch]
        push eax
        call ScaleShotRayPoint
        add esp,4
        popad
        popfd
        push dword ptr [ebp+24h]
        push dword ptr [ebp+20h]
        push dword ptr [ebp+1ch]
        push dword ptr [ebp+18h]
        push dword ptr [ebp+14h]
        push dword ptr [ebp+10h]
        push dword ptr [ebp+0ch]
        push dword ptr [ebp+8]
        mov edx,736010h
        call edx
        add esp,20h
        mov edx,7360d0h
        call edx
        pop ebp
        ret
    }
    // clang-format on
}

__declspec(naked) DWORD GameProcessShotLineOfSight(const CVector* origin, CVector* target, void* collision, void** entity, DWORD buildings, DWORD vehicles, DWORD peds,
                                                   DWORD objects, DWORD dummies, DWORD seeThrough, DWORD cameraIgnore, DWORD shootThrough)
{
    // clang-format off
    __asm {
        cmp g_netStatsShotCompMode,2
        push ebx
        mov ebx,[esp+0ch]
        push ebp
        mov ebp,[esp+0ch]
        push esi
        push edi
        je shot_los_backend
        mov eax,g_pedFiringContext
        test eax,eax
        je shot_los_backend
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        cmp g_pedFiringContext,eax
        je shot_los_backend
        mov eax,g_pedFiringData
        test eax,eax
        je shot_los_backend
        mov ecx,[eax+28h]
        test ecx,ecx
        je shot_los_backend
        cmp dword ptr [ecx],863c40h
        je shot_los_backend
        mov ecx,[ecx+14h]
        test ecx,ecx
        je shot_los_backend
        mov edx,g_netStatsShotCompMode
        test edx,edx
        jne shot_los_translation
        add eax,1ch
        push eax
        push ecx
        push offset g_hookAdjustedShotPoint
        call GameTransformPoint
        add esp,0ch
        jmp shot_los_endpoint
    shot_los_translation:
        push eax
        call TranslateShotPoint
        add esp,4
    shot_los_endpoint:
        push ebx
        push ebp
        call ExtendShotEndpoint
        add esp,8
    shot_los_backend:
        mov eax,[esp+40h]
        mov ecx,[esp+3ch]
        mov edx,[esp+38h]
        mov edi,[esp+20h]
        mov esi,[esp+1ch]
        push eax
        mov eax,[esp+38h]
        push ecx
        mov ecx,[esp+38h]
        push edx
        mov edx,[esp+38h]
        push eax
        mov eax,[esp+38h]
        push ecx
        mov ecx,[esp+38h]
        push edx
        push eax
        push ecx
        push edi
        push esi
        push ebx
        push ebp
        call GameProcessLineOfSightRaw
        mov g_hookShotLineResult,eax
        mov eax,g_netStatsShotCompMode
        add esp,30h
        cmp eax,2
        je shot_los_record_local
        mov eax,g_pedFiringContext
        test eax,eax
        je shot_los_return
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        cmp g_pedFiringContext,eax
        je shot_los_record_local
        mov eax,g_pedFiringData
        test eax,eax
        je shot_los_record_local
        mov ecx,[eax+28h]
        test ecx,ecx
        jne shot_los_record_local
        call GameFindLocalPed
        cmp [edi],eax
        je shot_los_clear_hit
        call GameFindLocalPed
        mov ecx,[eax+46ch]
        test ch,1
        je shot_los_record_local
        call GameFindLocalPed
        mov edx,[edi]
        cmp edx,[eax+58ch]
        jne shot_los_record_local
    shot_los_clear_hit:
        xor eax,eax
        mov [edi],eax
        pop edi
        mov [esi],eax
        mov [esi+4],eax
        mov [esi+8],eax
        pop esi
        pop ebp
        pop ebx
        ret
    shot_los_record_local:
        mov eax,g_pedFiringContext
        test eax,eax
        je shot_los_return
        mov ecx,g_pGame
        call CGame::GetPlayerPed
        cmp g_pedFiringContext,eax
        jne shot_los_return
        push edi
        push esi
        push ebx
        push ebp
        call GameRecordBulletHit
    shot_los_return:
        mov eax,g_hookShotLineResult
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
    // clang-format on
}

// Native leaves the cache published during the hooked raster-destroy call.

void GameReleaseCachedRasterBuffer()
{
    DWORD target = g_gameVersion == 1 ? 0x7fb020 : 0x7fb060;
    if (g_hookCachedBuffer)
        ((DWORD(__cdecl*)(DWORD))target)(g_hookCachedBuffer);
    g_hookCachedBuffer = 0;
}

void GameDisablePedRemoteCall()
{
    // GTA SA virtual address: five-byte call site; page remains writable.
    UnFuck((void*)0x5e92f4, 5);
    *(DWORD*)0x5e92f4 = 0x90909090;
    *(BYTE*)0x5e92f8 = 0x90;
}

void GameRestorePedRemoteCall()
{
    // Native restore does not call VirtualProtect or flush the instruction cache.
    *(DWORD*)0x5e92f4 = *(const DWORD*)g_hookPedRemoteRestore;
    *(BYTE*)0x5e92f8 = g_hookPedRemoteRestore[4];
}

void GameWriteProtectedDword(DWORD address, DWORD value)
{
    BOOL(WINAPI * protect)(LPVOID, SIZE_T, DWORD, PDWORD) = VirtualProtect;
    DWORD oldProtection, ignoredProtection;
    protect((void*)address, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)address = value;
    protect((void*)address, 4, oldProtection, &ignoredProtection);
}

// Opcode byte is passed through without restricting it to CALL/JMP.

void GameWriteProtectedRelativeBranch(DWORD address, DWORD target, BYTE opcode)
{
    BOOL(WINAPI * protect)(LPVOID, SIZE_T, DWORD, PDWORD) = VirtualProtect;
    DWORD oldProtection, ignoredProtection;
    protect((void*)address, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)address = opcode;
    *(DWORD*)(address + 1) = target - address - 5;
    protect((void*)address, 5, oldProtection, &ignoredProtection);
}

__declspec(naked) void GameRestoreHudDraw()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [g_hookHudScaleX]
        mov dword ptr ds:[0x859520], eax
        mov ecx, dword ptr [g_hookHudScaleY]
        mov dword ptr ds:[0x859524], ecx
        ret
    }
    // clang-format on
}

__declspec(naked) void GameDisablePedControlCalls()
{
    // clang-format off
    __asm {
        mov eax, 0x90909090
        mov ecx, 0x6884c4
        mov dword ptr [ecx], eax
        mov word ptr [ecx + 4], ax
        mov edx, eax
        mov eax, 0x688200
        mov dword ptr [eax], edx
        mov word ptr [eax + 4], dx
        ret
    }
    // clang-format on
}

__declspec(naked) void GameRestorePedControlCalls()
{
    // clang-format off
    __asm {
        mov ecx, dword ptr [g_hookPedRestoreA]
        mov eax, 0x6884c4
        mov dword ptr [eax], ecx
        mov dx, word ptr [g_hookPedRestoreA+4]
        mov word ptr [eax + 4], dx
        mov ecx, dword ptr [g_hookPedRestoreB]
        mov eax, 0x688200
        mov dword ptr [eax], ecx
        mov dx, word ptr [g_hookPedRestoreB+4]
        mov word ptr [eax + 4], dx
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookFilterVehicleCreation()
{
    // clang-format off
    __asm {
        pushad
        cmp dword ptr [g_hookGate18F4D0], 0
        jne hook_a378e
        popad
        xor eax, eax
        ret
    hook_a378e:
        popad
        mov eax, 0x421446
        jmp eax
    }
    // clang-format on
}

static float GetFarClipDistanceForHook()
{
    return g_gameFarClipDistance;
}

__declspec(naked) void GameHookOverrideFarClipDistance()
{
    // clang-format off
    __asm {
        pushfd
        pushad
        call GetFarClipDistanceForHook
        popad
        popfd
        push esi
        mov esi, dword ptr [esp + 8]
        mov edx, dword ptr [g_gameVersionAddressB]
        jmp edx
    }
    // clang-format on
}

__declspec(naked) void GameHookGuardGameWindowState()
{
    // clang-format off
    __asm {
        mov eax, dword ptr ds:[0xc17054]
        test eax, eax
        je hook_a3b50
        push 0x746929
        ret
    hook_a3b50:
        xor eax, eax
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookGuardNullPedTask()
{
    // clang-format off
    __asm {
        push esi
        test ecx, ecx
        je hook_a3d64
        mov esi, dword ptr ss:[esp + 8]
        mov eax, dword ptr ds:[esi]
        mov edx, 0x63a047
        jmp edx
    hook_a3d64:
        mov esi, 0x63a04d
        jmp esi
    }
    // clang-format on
}

__declspec(naked) void GameHookGuardVehicleColorAccess()
{
    // clang-format off
    __asm {
        test eax, eax
        je hook_a3d82
        mov ecx, 0x47eab8
        mov cl, byte ptr ds:[0xa43c7c]
        jmp ecx
    hook_a3d82:
        mov esi, 0x47eaca
        jmp esi
    }
    // clang-format on
}

__declspec(naked) void GameHookCaptureRandomResult()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookRandomReturn], eax
        call rand
        ret
    }
    // clang-format on
}

__declspec(naked) void* GameAllocateHookBuffer()
{
    // clang-format off
    __asm {
        cmp dword ptr [g_gameVersion], 1
        push ebx
        jne hook_a4254
        mov dword ptr [g_hookAllocateFunction], 0x7fb230
    hook_a4254:
        push 0x604
        push 0x20
        push 0x10
        push 0x40
        mov ebx, dword ptr [g_hookAllocateFunction]
        call ebx
        mov dword ptr [g_hookCachedBuffer], eax
        pop ebx
        pop ebx
        pop ebx
        pop ebx
        pop ebx
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookApplyFrameLimiter()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        push eax
        mov eax, 0x5618d0
        call eax
        pop edx
        pushad
        mov ecx, dword ptr [g_pGame]
        test ecx, ecx
        je hook_a4c2d
        call CGame::ProcessFrameLimiter
    hook_a4c2d:
        popad
        ret
    }
    // clang-format on
}

__declspec(naked) void GameHookGuardMenuState()
{
    // clang-format off
    __asm {
        mov ecx, dword ptr [g_pGame]
        call CGame::IsMenuVisible
        test eax, eax
        je hook_a4ca0
        ret
    hook_a4ca0:
        mov edx, 0x69efc0
        jmp edx
    }
    // clang-format on
}

__declspec(naked) void GameHookSetGunMoveAnimation()
{
    // clang-format off
    __asm {
        pushad
        popad
        mov eax, 0x61e3f0
        jmp eax
    }
    // clang-format on
}

__declspec(naked) void GameHookCaptureVehicleSetClumpCaller()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookVehicleSetClumpCaller], eax
        pushad
        popad
        mov eax, 0x4c95c0
        jmp eax
    }
    // clang-format on
}

__declspec(naked) void GameHookCaptureObjectCall()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookRenderReturn], eax
        mov dword ptr [g_hookCapturedObject], ecx
        pushad
        popad
        mov eax, 0x5a2bd0
        jmp eax
    }
    // clang-format on
}

__declspec(naked) void GameHookOverrideGunTaskParameter()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookPedControlThis], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraPed], eax
        push 4
        push 0x858ef0
        call UnFuck
        mov eax, dword ptr ds:[0x858ef0]
        mov dword ptr [g_hookSavedGunTaskParameter], eax
        add esp, 8
        mov dword ptr ds:[0x858ef0], 0x40000000
        mov ecx, dword ptr [g_hookPedControlThis]
        push dword ptr [g_hookCameraPed]
        mov eax, 0x62a380
        call eax
        mov dword ptr [g_hookGunTaskResult], eax
        mov ecx, dword ptr [g_hookSavedGunTaskParameter]
        mov dword ptr ds:[0x858ef0], ecx
        mov eax, dword ptr [g_hookGunTaskResult]
        ret 4
    }
    // clang-format on
}

__declspec(naked) void GameHookAllocatePedTask()
{
    // clang-format off
    __asm {
        mov edi, dword ptr [esp + 4]
        mov dword ptr [g_hookPickupBackend], edi
        mov dword ptr [g_hookCapture0018EB8C], ecx
        pushad
        mov edx, dword ptr [edi]
        mov ecx, edi
        call dword ptr [edx + 4]
        mov dword ptr [g_hookCapture0018E58C], eax
        popad
        mov eax, dword ptr fs:[0]
        mov edx, 0x4c3876
        jmp edx
    }
    // clang-format on
}

static void LogPedSpeech()
{
    if (g_hookSpeechContext == 0x2d || !g_pChat)
        return;
    float probability;
    memcpy(&probability, &g_hookSpeechProbability, sizeof(probability));
    g_pChat->AddDebugMessage(g_hookPedSayFormat, g_hookSpeechContext, g_hookSpeechStartDelay, (double)probability, g_hookSpeechOverrideSilence, g_hookSpeechForceAudible,
                             g_hookSpeechFrontEnd);
}

__declspec(naked) void GameHookLogPedSpeech()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookSpeechContext], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookSpeechStartDelay], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookSpeechProbability], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookSpeechOverrideSilence], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [g_hookSpeechForceAudible], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [g_hookSpeechFrontEnd], eax
        pushad
        call LogPedSpeech
        popad
        mov eax, dword ptr [esp + 4]
        test ax, ax
        mov edx, 0x5effe7
        jmp edx
    }
    // clang-format on
}

__declspec(naked) void GameHookTemporarilyBypassRenderInit()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018EAB0], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018F350], eax
        push 1
        push 0x6d64f0
        call UnFuck
        add esp, 8
        mov byte ptr ds:[0x6d64f0], 0xc3
        push 0
        push dword ptr [g_hookCapture0018EAB0]
        mov edx, 0x811c80
        call edx
        pop edx
        pop edx
        mov edx, 0x4c8848
        cmp byte ptr [esp + 8], 0xff
        jmp edx
    }
    // clang-format on
}

__declspec(naked) void GameHookCapturePedAnimationRequest()
{
    // clang-format off
    __asm {
        mov edx, dword ptr [esp]
        mov dword ptr [g_hookAnimationReturn], edx
        mov edx, dword ptr [esp + 4]
        mov dword ptr [g_hookAnimationClump], edx
        mov edx, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018EB1C], edx
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [g_hookAnimationId], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [g_hookAnimationBlend], edx
        pushad
        call GameFindLocalPed
        mov dword ptr [g_hookAnimationPed], eax
        cmp dword ptr [g_hookAnimationPed], 0
        je raw_a40f5
        mov eax, dword ptr [g_hookAnimationPed]
        mov ecx, dword ptr [eax + 0x18]
        mov dword ptr [g_hookAnimationLocalClump], ecx
        jmp raw_a40ff
    raw_a40f5:
        mov dword ptr [g_hookAnimationLocalClump], 0
    raw_a40ff:
        popad
        push -1
        push 0x83bd6b
        jmp dword ptr [g_hookPedAnimationRequestContinue]
    }
    // clang-format on
}

__declspec(naked) void GameHookResolveAnimationByKey()
{
    // clang-format off
    __asm {
        mov edx, dword ptr [esp + 4]
        mov dword ptr [g_hookAnimationClump], edx
        mov edx, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018F558], edx
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [g_hookAnimationGroup], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [g_hookAnimationId], edx
        pushad
        mov eax, dword ptr [g_hookAnimationId]
        push eax
        mov ecx, dword ptr [g_hookAnimationGroup]
        push ecx
        call GameGetAnimationGroupKey
        mov dword ptr [g_hookResolvedAnimationKey], eax
        mov edx, dword ptr [g_hookResolvedAnimationKey]
        push edx
        call GameFindAnimationByKey
        add esp, 4
        mov word ptr [g_hookResolvedAnimationIndex], ax
        popad
        jmp dword ptr [g_hookResolveAnimationContinue]
    }
    // clang-format on
}

__declspec(naked) void GameHookSkipVehicleDoorWhenDancing()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookDoorAnimationCaller], eax
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookDoorAnimationPed], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018EB78], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018E5C4], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookCapture0018E5D8], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [g_hookCapture0018F354], eax
        pushad
        call GameFindLocalPed
        cmp dword ptr [g_hookDoorAnimationPed], eax
        jne raw_a4444
        cmp dword ptr [g_pNetGame], 0
        je raw_a4444
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetPlayerPool
        mov ecx, eax
        call CPlayerPool::GetLocalPlayer
        mov ecx, eax
        call CLocalPlayer::GetPed
        mov ecx, eax
        call CPed::HasDanceState
        test eax, eax
        je raw_a4444
        popad
        ret 0x14
    raw_a4444:
        popad
        mov eax, 0x6a6ae0
        jmp eax
    }
    // clang-format on
}

__declspec(naked) void GameHookUpdateVehicleStateFlags()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookVehicleFlagGameVehicle], esi
        pushad
        cmp dword ptr [g_pNetGame], 0
        je raw_a4505
        mov ecx, dword ptr [g_pNetGame]
        call CNetGame::GetVehiclePool
        mov dword ptr [g_hookVehicleFlagPool], eax
        mov eax, dword ptr [g_hookVehicleFlagGameVehicle]
        push eax
        mov ecx, dword ptr [g_hookVehicleFlagPool]
        call CVehiclePool::Find
        mov word ptr [g_hookVehicleFlagId], ax
        movzx ecx, word ptr [g_hookVehicleFlagId]
        cmp ecx, 0xffff
        je raw_a4505
        mov dx, word ptr [g_hookVehicleFlagId]
        push edx
        mov ecx, dword ptr [g_hookVehicleFlagPool]
        call CVehiclePool::Get
        mov dword ptr [g_hookVehicleFlagWrapper], eax
        cmp dword ptr [g_hookVehicleFlagWrapper], 0
        je raw_a4505
        mov ecx, dword ptr [g_hookVehicleFlagWrapper]
        call CVehicle::GetLightsState
        test eax, eax
        je raw_a44e7
        mov eax, dword ptr [g_hookVehicleFlagGameVehicle]
        movzx ecx, byte ptr [eax + 0x428]
        or ecx, 0x40
        mov edx, dword ptr [g_hookVehicleFlagGameVehicle]
        mov byte ptr [edx + 0x428], cl
        jmp raw_a4505
    raw_a44e7:
        mov eax, dword ptr [g_hookVehicleFlagGameVehicle]
        movzx ecx, byte ptr [eax + 0x428]
        and ecx, 0xbf
        mov edx, dword ptr [g_hookVehicleFlagGameVehicle]
        mov byte ptr [edx + 0x428], cl
    raw_a4505:
        popad
        mov eax, 0x6d55c0
        jmp eax
    }
    // clang-format on
}

__declspec(naked) void GameHookCaptureThirdPersonCameraTarget()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookCameraTargetThis], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraTargetRange], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCameraTargetOriginX], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCameraTargetOriginY], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookCameraTargetOriginZ], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [g_hookCameraTargetSourceOut], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [g_hookCameraTargetDestinationOut], eax
        pushad
        popad
        push dword ptr [g_hookCameraTargetDestinationOut]
        push dword ptr [g_hookCameraTargetSourceOut]
        push dword ptr [g_hookCameraTargetOriginZ]
        push dword ptr [g_hookCameraTargetOriginY]
        push dword ptr [g_hookCameraTargetOriginX]
        push dword ptr [g_hookCameraTargetRange]
        mov ecx, dword ptr [g_hookCameraTargetThis]
        mov eax, 0x514970
        call eax
        pushad
        popad
        ret 0x18
    }
    // clang-format on
}

__declspec(naked) void GameHookCaptureWeaponAimRay()
{
    // clang-format off
    __asm {
        mov ebx, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018F5E4], ebx
        mov ebx, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018E564], ebx
        mov ebx, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018E814], ebx
        pushad
        cmp dword ptr [g_pGame], 0
        je raw_a4b73
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        test eax, eax
        je raw_a4b73
        push offset g_hookAimRayTarget
        push offset g_hookAimRayOrigin
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::GetCameraAimRay
    raw_a4b73:
        popad
        mov ebx, 0x742300
        jmp ebx
    }
    // clang-format on
}

__declspec(naked) void GameHookCaptureCameraAimRay()
{
    // clang-format off
    __asm {
        mov ebx, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018F5E4], ebx
        mov ebx, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018E564], ebx
        mov ebx, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018E814], ebx
        mov ebx, dword ptr [esp + 0x10]
        mov dword ptr [g_hookCapture0018E8D4], ebx
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr [g_hookCapture0018F34C], ebx
        mov ebx, dword ptr [esp + 0x18]
        mov dword ptr [g_hookCapture0018E86C], ebx
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [g_hookCapture0018F368], ebx
        pushad
        cmp dword ptr [g_pGame], 0
        je raw_a4bfb
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        test eax, eax
        je raw_a4bfb
        push offset g_hookAimRayTarget
        push offset g_hookAimRayOrigin
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::GetCameraAimRay
    raw_a4bfb:
        popad
        mov ebx, 0x73fb10
        jmp ebx
    }
    // clang-format on
}

__declspec(naked) void GameHookSkipGamepadInputPath()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookGamepadInputThis], ecx
        pushad
        mov ecx, dword ptr [g_pGame]
        test ecx, ecx
        je raw_a52b2
        call CGame::UsingGamepad
        test eax, eax
        je raw_a52b2
        popad
        mov ecx, dword ptr [g_hookGamepadInputThis]
        ret
    raw_a52b2:
        mov ecx, dword ptr [g_hookGamepadInputThis]
        mov edx, 0x60dc50
        call edx
        popad
        mov ecx, dword ptr [g_hookGamepadInputThis]
        ret
    }
    // clang-format on
}

static void LogGamepadAim()
{
    if (!g_pNetGame || !g_pChat)
        return;
    const CVector* aim = (const CVector*)g_hookGamepadAimVector;
    const double z = aim->z, y = aim->y, x = aim->x;
    const DWORD localControl = g_hookLocalPedControl;
    const BOOL usingGamepad = g_pGame->UsingGamepad();
    g_pChat->AddDebugMessage(g_hookGamepadAimFormat, usingGamepad, localControl, x, y, z);
}

__declspec(naked) void GameHookLogGamepadAimUpdate()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookGamepadAimThis], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookGamepadAimVector], eax
        pushad
        call LogGamepadAim
        mov ecx, dword ptr [g_hookGamepadAimThis]
        push dword ptr [g_hookGamepadAimVector]
        mov eax, 0x50cb10
        call eax
        popad
        ret 4
    }
    // clang-format on
}

// Additional native control/camera/patch callbacks and their shared aggregates.

__declspec(naked) void GameHookApplyRemoteSkillContextA()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookRemoteSkillTask], ecx
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraPed], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018E548], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018F364], eax
        mov eax, dword ptr [g_clientCrashPedContext]
        mov edx, dword ptr [g_hookCameraPed]
        mov cl, byte ptr [eax]
        push edx
        mov byte ptr [g_hookSavedPlayer], cl
        call GameFindPlayerPedIndex
        mov ecx, dword ptr [g_hookCameraPed]
        test ecx, ecx
        mov byte ptr [g_hookPlayerIndex], al
        je context_a2dbe
        test al, al
        je context_a2dbe
        mov al, byte ptr [g_hookSavedPlayer]
        test al, al
        jne context_a2dbe
        call AimStuff::UpdateLocalSkills
        movzx eax, byte ptr [g_hookPlayerIndex]
        push eax
        call AimStuff::ApplyPlayerSkills
        push dword ptr [g_hookCapture0018F364]
        push dword ptr [g_hookCapture0018E548]
        push dword ptr [g_hookCameraPed]
        mov ecx, dword ptr [g_hookRemoteSkillTask]
        mov edx, 0x6857e0
        call edx
        call AimStuff::ApplyLocalSkills
        jmp context_a2ddd
    context_a2dbe:
        push dword ptr [g_hookCapture0018F364]
        push dword ptr [g_hookCapture0018E548]
        push dword ptr [g_hookCameraPed]
        mov ecx, dword ptr [g_hookRemoteSkillTask]
        mov edx, 0x6857e0
        call edx
    context_a2ddd:
        ret 0xc
    }
    // clang-format on
}

__declspec(naked) void GameHookApplyRemoteSkillContextB()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCameraPed], eax
        mov dword ptr [g_hookRemoteSkillTask], ecx
        mov eax, dword ptr [g_clientCrashPedContext]
        mov edx, dword ptr [g_hookCameraPed]
        mov cl, byte ptr [eax]
        push edx
        mov byte ptr [g_hookSavedPlayer], cl
        call GameFindPlayerPedIndex
        mov ecx, dword ptr [g_hookCameraPed]
        test ecx, ecx
        mov byte ptr [g_hookPlayerIndex], al
        je context_a2e50
        test al, al
        je context_a2e50
        mov al, byte ptr [g_hookSavedPlayer]
        test al, al
        jne context_a2e50
        call AimStuff::UpdateLocalSkills
        movzx eax, byte ptr [g_hookPlayerIndex]
        push eax
        call AimStuff::ApplyPlayerSkills
        push dword ptr [g_hookCameraPed]
        mov ecx, dword ptr [g_hookRemoteSkillTask]
        mov edx, 0x688810
        call edx
        call AimStuff::ApplyLocalSkills
        jmp context_a2e63
    context_a2e50:
        push dword ptr [g_hookCameraPed]
        mov ecx, dword ptr [g_hookRemoteSkillTask]
        mov edx, 0x688810
        call edx
    context_a2e63:
        ret 4
    }
    // clang-format on
}

static void PublishMountedVehicleAim(CameraAim* aim)
{
    g_hookVehicleAimInternalAim = (DWORD)aim;
    memcpy(&aim->front.x, &g_hookMountedMatrix.right.x, sizeof(float));
    aim->front.y = g_hookMountedMatrix.right.y;
    aim->front.z = g_hookMountedMatrix.right.z;
    aim->up.x = g_hookMountedMatrix.up.x;
    aim->up.y = g_hookMountedMatrix.up.y;
    aim->up.z = g_hookMountedMatrix.up.z;
}

static void PublishVehicleAimOffset()
{
    CVector* offset = (CVector*)(g_hookVehicleAimCamera + 0x19c);
    offset->x = g_hookAimOffsetMatrix.position.x;
    offset->y = g_hookAimOffsetMatrix.position.y;
    offset->z = g_hookAimOffsetMatrix.position.z;
}

__declspec(naked) void GameHookAdjustVehicleAimMatrix()
{
    // clang-format off
    __asm {
        mov dword ptr [g_hookVehicleAimCamera], ecx
        mov eax, dword ptr [esp]
        mov dword ptr [g_hookVehicleAimCaller], eax
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookCapture0018F358], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookCapture0018E54C], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookCapture0018E92C], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [g_hookCapture0018F338], eax
        pushad
        push dword ptr [g_hookCapture0018F338]
        push dword ptr [g_hookCapture0018E92C]
        push dword ptr [g_hookCapture0018E54C]
        push dword ptr [g_hookCapture0018F358]
        mov ecx, dword ptr [g_hookVehicleAimCamera]
        mov edx, 0x521500
        call edx
        mov ecx, dword ptr [g_pGame]
        push offset g_hookAimOffsetMatrix
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::GetAimOffsetMatrix
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::IsInVehicle
        test eax, eax
        je context_a4647
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        mov ecx, eax
        call CPed::GetVehicle
        test eax, eax
        mov dword ptr [g_hookVehicleAimVehicle], eax
        je context_a4647
        mov esi, dword ptr [eax + 0x14]
        push 0x42b40000
        push 2
        mov ecx, 0x10
        mov edi, offset g_hookMountedMatrix
        push offset g_hookMountedMatrix
        rep movsd
        call GameRotateRwMatrixOnAxis
        push 0x42b40000
        push 0
        push offset g_hookMountedMatrix
        call GameRotateRwMatrixOnAxis
        add esp, 0x18
        call AimStuff::GetInternalAim
        push eax
        call PublishMountedVehicleAim
        add esp, 4
    context_a4647:
        call PublishVehicleAimOffset
        popad
        ret 0x10
    }
    // clang-format on
}

__declspec(naked) void GameHookCaptureStreamingConversion()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov dword ptr [g_hookStreamingFileBuffer], eax
        mov eax, dword ptr [esp + 8]
        mov dword ptr [g_hookStreamingModelId], eax
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [g_hookStreamingThirdStackWord], eax
        pushad
        popad
        mov eax, 0x40c6b0
        jmp eax
    }
    // clang-format on
}

__declspec(naked) void GameHookPatchCustomObjectRenderPath()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov edx, dword ptr [g_hookVisibilityOverrideEntity]
        cmp eax, edx
        je context_a4cd5
        mov edx, 0x554230
        jmp edx
    context_a4cd5:
        mov edx, dword ptr [esp + 4]
        mov dword ptr [g_hookVisibilityEntity], edx
        mov edx, dword ptr [esp + 8]
        mov dword ptr [g_hookVisibilityDistanceOut], edx
        pushad
        mov eax, 0xb76870
        mov ecx, dword ptr [eax]
        mov dword ptr [g_hookSavedRendererCameraX], ecx
        mov edx, dword ptr [eax + 4]
        mov dword ptr [g_hookSavedRendererCameraY], edx
        mov eax, dword ptr [eax + 8]
        mov dword ptr [g_hookSavedRendererCameraZ], eax
        mov ecx, 0xb76870
        mov edx, dword ptr [g_hookVisibilityCameraPosition]
        mov dword ptr [ecx], edx
        mov eax, dword ptr [g_hookVisibilityCameraPosition+0x4]
        mov dword ptr [ecx + 4], eax
        mov edx, dword ptr [g_hookVisibilityCameraPosition+0x8]
        mov dword ptr [ecx + 8], edx
        push 0x20
        push 0x5543c0
        call UnFuck
        add esp, 8
        mov eax, 0x90909090
        mov ecx, 0x5543c0
        mov dword ptr [ecx], eax
        mov dword ptr [ecx + 4], eax
        mov dword ptr [ecx + 8], eax
        mov dword ptr [ecx + 0xc], eax
        mov dword ptr [ecx + 0x10], eax
        mov word ptr [ecx + 0x14], ax
        mov edx, 0x90909090
        mov eax, 0x5543dc
        mov word ptr [eax], dx
        push dword ptr [g_hookVisibilityDistanceOut]
        push dword ptr [g_hookVisibilityEntity]
        mov edx, 0x554230
        call edx
        mov dword ptr [g_hookVisibilityResult], eax
        pop edx
        pop edx
        mov ecx, 0xb76870
        mov edx, dword ptr [g_hookSavedRendererCameraX]
        mov dword ptr [ecx], edx
        mov eax, dword ptr [g_hookSavedRendererCameraY]
        mov dword ptr [ecx + 4], eax
        mov edx, dword ptr [g_hookSavedRendererCameraZ]
        mov dword ptr [ecx + 8], edx
        mov eax, 0x5543c0
        mov ecx, dword ptr [g_hookVisibilityCheckOriginalCode]
        mov dword ptr [eax], ecx
        mov edx, dword ptr [g_hookVisibilityCheckOriginalCode+0x4]
        mov dword ptr [eax + 4], edx
        mov ecx, dword ptr [g_hookVisibilityCheckOriginalCode+0x8]
        mov dword ptr [eax + 8], ecx
        mov edx, dword ptr [g_hookVisibilityCheckOriginalCode+0xc]
        mov dword ptr [eax + 0xc], edx
        mov ecx, dword ptr [g_hookVisibilityCheckOriginalCode+0x10]
        mov dword ptr [eax + 0x10], ecx
        mov dx, word ptr [g_hookVisibilityCheckOriginalCode+0x14]
        mov word ptr [eax + 0x14], dx
        mov ax, word ptr [g_hookVisibilityBranchOriginalCode]
        mov word ptr ds:[0x5543dc], ax
        popad
        mov eax, dword ptr [g_hookVisibilityResult]
        ret
    }
    // clang-format on
}

void ClientInstallRenderStateHook()
{
    // GTA SA VA: 0x00c97b24; capture the engine table once, as native does.
    BYTE* table = *(BYTE**)0xc97b24;
    g_clientPreviousRenderState = *(DWORD*)(table + 0x20);
    *(DWORD*)(table + 0x20) = (DWORD)ClientRenderStateHook;
}

__declspec(naked) void ClientRenderStateHook()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov g_clientRenderCaller,eax
        mov eax,[esp+4]
        mov g_clientRenderState,eax
        mov eax,[esp+8]
        mov g_clientRenderValue,eax
        cmp g_clientRenderState,14
        jne forward
        cmp g_clientRenderValue,0
        je fog_off
        push 1
        call GameSetupD3DFog
        add esp,4
        mov g_hookFogEnabled,1
        jmp clear_fog
    fog_off:
        push 0
        call GameSetupD3DFog
        add esp,4
        mov g_hookFogEnabled,0
    clear_fog:
        mov byte ptr [esp+8],0
    forward:
        mov eax,g_clientPreviousRenderState
        jmp eax
    }
    // clang-format on
}

// Raw GTA task ABI: continuation jumps and original constructor stack words.

__declspec(naked) void GameHookNotifyVehicleEnter()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov g_hookAnimationReturn,eax
        mov eax,[esp+4]
        mov g_hookControlVehicle,eax
        pushad
        cmp g_hookAnimationReturn,0x570a20
        je notify
        cmp g_hookAnimationReturn,0x570a99
        jne original
    notify:
        call GameNotifyEnterVehicle
        test eax,eax
        jne original
        popad
        mov ebx,[ecx]
        test ebx,ebx
        jz cancelled
        push 1
        call dword ptr [ebx]
    cancelled:
        pop eax
        pop eax
        mov eax,0x570a9e
        jmp eax
    original:
        popad
        mov eax,[esp+4]
        push esi
        push 0
        mov ebx,0x6402f7
        jmp ebx
    }
    // clang-format on
}

static void WarpLocalPlayerFromTrain()
{
    const CVector& position = g_hookExitMatrix.position;
    const float x = position.x + g_hookTrainExitOffset;
    const float y = position.y + g_hookTrainExitOffset;
    const float z = position.z;
    g_hookEventLocalPlayer->GetPed()->WarpFromVehicle(x, y, z);
}

__declspec(naked) void GameHookNotifyVehicleExit()
{
    // clang-format off
    __asm {
        mov ebp,esp
        mov g_hookExitTask,ecx
        mov eax,[ebp]
        mov g_hookAnimationReturn,eax
        mov eax,[ebp+4]
        mov g_hookControlVehicle,eax
        mov g_hookExitTaskArgument,0xffffffff
        cmp g_hookIgnoreNextExit,0
        jne clear_ignore
        cmp g_hookAnimationReturn,0x5704a1
        je notify
        cmp g_hookAnimationReturn,0x5703fc
        jne clear_ignore
    notify:
        cmp g_pNetGame,0
        je done
        call GameFindLocalPed
        mov eax,[eax+0x58c]
        cmp eax,g_hookControlVehicle
        jne done
        mov ecx,g_pNetGame
        call CNetGame::GetVehiclePool
        mov g_hookEventVehiclePool,eax
        call GameFindLocalPed
        mov ecx,[eax+0x58c]
        push ecx
        mov ecx,g_hookEventVehiclePool
        call CVehiclePool::Find
        mov g_hookEventVehicleId,ax
        movzx edx,g_hookEventVehicleId
        cmp edx,0xffff
        je done
        mov ax,g_hookEventVehicleId
        push eax
        mov ecx,g_hookEventVehiclePool
        call CVehiclePool::Get
        mov g_hookExitVehicle,eax
        mov ecx,g_pNetGame
        call CNetGame::GetPlayerPool
        mov ecx,eax
        call CPlayerPool::GetLocalPlayer
        mov g_hookEventLocalPlayer,eax
        cmp g_hookExitVehicle,0
        je done
        cmp g_hookEventLocalPlayer,0
        je done
        mov ecx,g_hookExitVehicle
        call CVehicle::IsTrainPart
        test eax,eax
        je send_exit
        mov g_hookExitTaskArgument,1
        push offset g_hookExitMatrix
        mov ecx,g_hookExitVehicle
        call CEntity::GetMatrix
        call WarpLocalPlayerFromTrain
        jmp done
    send_exit:
        mov dx,g_hookEventVehicleId
        push edx
        mov ecx,g_hookEventLocalPlayer
        call CLocalPlayer::ExitVehicle
        jmp done
    clear_ignore:
        mov g_hookIgnoreNextExit,0
    done:
        push g_hookExitTaskArgument
        push 0x841618
        mov ecx,g_hookExitTask
        mov edx,0x63b8c0
        add edx,7
        jmp edx
    }
    // clang-format on
}

__declspec(naked) void GameHookNotifyPedDamage()
{
    // clang-format off
    __asm {
        mov eax,fs:[0]
        test ecx,ecx
        jz original
        mov g_hookDamageResponse,ecx
        mov ebx,[esp+4]
        test ebx,ebx
        jz original
        mov g_hookDamagePed,ebx
        pushad
        mov eax,g_hookDamagePed
        push eax
        mov ecx,g_hookDamageResponse
        push ecx
        call GameNotifyPedDamage
        test eax,eax
        jz continue_original
        popad
        ret 12
    continue_original:
        popad
    original:
        mov edx,0x4b5ac6
        jmp edx
    }
    // clang-format on
}
// Native does not return. Preserve its unsigned deadline comparison/wrap behavior.

__declspec(naked) void GameHookDeferGameShutdown()
{
    // clang-format off
    __asm {
        mov esi,dword ptr [GetTickCount]
        call esi
        add eax,2000
        mov g_hookQuitDeadline,eax
        call ClientRequestQuit
        call esi
        cmp eax,g_hookQuitDeadline
        jae exit_game
        mov edi,dword ptr [Sleep]
    wait_loop:
        push 100
        call edi
        call esi
        cmp eax,g_hookQuitDeadline
        jb wait_loop
    exit_game:
        push 0
        call dword ptr [ExitProcess]
    }
    // clang-format on
}

void GameRunPedControlBackend()
{
    __try
    {
        // GTA SA thiscall backend, ECX=the current saved ped.
        ((void(__fastcall*)(void*, void*))0x60ea90)((void*)g_hookCameraPed, 0);
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), g_hookPedExceptionLabel))
    {
        if (*g_clientCrashPedContext && g_pNetGame)
        {
            g_hookFaultPlayerPool = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
            if (g_hookFaultPlayerPool)
            {
                WORD id = g_hookFaultPlayerPool->Find((void*)g_hookCameraPed);
                g_hookFaultPlayerId = id;
                if (id != 0xffff)
                {
                    g_hookFaultRemotePlayer = g_hookFaultPlayerPool->GetPlayer(id);
                    if (g_hookFaultRemotePlayer)
                    {
                        g_hookFaultRemotePlayer->Remove();
                        id = g_hookFaultPlayerId;
                    }
                    if (g_pChat)
                        g_pChat->AddDebugMessage(g_hookPedRemovedMessage, (unsigned)id);
                }
            }
        }
    }
}

void GameProcessPedControlBody()
{
    g_hookCollisionPed = g_hookCameraPed;
    g_hookSavedPlayer = *g_clientCrashPedContext;
    g_hookPlayerIndex = GameFindPlayerPedIndex((void*)g_hookCameraPed);
    if (g_hookCameraPed && g_hookPlayerIndex && !g_hookSavedPlayer)
    {
        KeyStuff::UpdateKeys();
        KeyStuff::ApplyPlayerKeys(g_hookPlayerIndex);
        g_hookSavedCameraMode = *g_aimInternalCameraMode;
        *g_aimInternalCameraMode = AimStuff::GetPlayerCameraMode(g_hookPlayerIndex);
        g_hookSavedCameraModeWord = *g_hookCameraModeWord;
        *g_hookCameraModeWord = AimStuff::GetPlayerCameraMode(g_hookPlayerIndex);
        if (*g_hookCameraModeWord == 4)
            *g_hookCameraModeWord = 0;
        AimStuff::UpdateCamera();
        AimStuff::ApplyPlayerCamera(g_hookPlayerIndex);
        AimStuff::UpdateAim();
        AimStuff::ApplyPlayerAim(g_hookPlayerIndex);
        AimStuff::UpdateLocalSkills();
        AimStuff::ApplyPlayerSkills(g_hookPlayerIndex);
        *g_clientCrashPedContext = g_hookPlayerIndex;
        g_hookPedControlField540 = *(DWORD*)(g_hookCollisionPed + 0x540);
        UnFuck((void*)0x5e92f4, 5);
        *(DWORD*)0x5e92f4 = 0x90909090;
        *(BYTE*)0x5e92f8 = 0x90;
        GameRunPedControlBackend();
        memcpy((void*)0x5e92f4, g_hookPedRemoteRestore, 5);
        AimStuff::ApplyLocalSkills();
        *g_aimInternalCameraMode = g_hookSavedCameraMode;
        *g_hookCameraModeWord = g_hookSavedCameraModeWord;
        AimStuff::ApplyLocalCamera();
        *g_clientCrashPedContext = 0;
        KeyStuff::ApplyLocalKeys();
        AimStuff::ApplyLocalAim();
    }
    else
    {
        if (g_pNetGame && *(DWORD*)(*(BYTE**)(*(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8) + 0x1e) + 0xf4))
        {
            BYTE* settings = *(BYTE**)((BYTE*)g_pNetGame + 0x3d5);
            float positiveX = *(float*)(settings + 5), negativeX = *(float*)(settings + 9);
            float positiveY = *(float*)(settings + 0xd), negativeY = *(float*)(settings + 0x11);
            if (g_pGame->GetPlayerPed()->HasExceededWorldBoundries(positiveX, negativeX, positiveY, negativeY) && !g_pGame->GetCurrentInterior() &&
                !(*(DWORD*)(g_hookCollisionPed + 0x46c) & 0x100) && (*(DWORD*)(g_hookCollisionPed + 0x46c) & 3))
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x1c) = 0xff;
                *(WORD*)(g_hookVehicleKeys + 0x4c) = 0;
            }
        }
        if (g_pGame->GetPlayerPed())
        {
            if (g_pGame->GetPlayerPed()->m_blockPedInputAt24)
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x24) = 0;
                *(WORD*)(g_hookVehicleKeys + 0x54) = 0;
            }
            if (g_pGame->GetPlayerPed()->m_blockPedInputAt1C)
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x1c) = 0;
                *(WORD*)(g_hookVehicleKeys + 0x4c) = 0;
            }
            if (g_pGame->GetPlayerPed()->m_blockPedInputAt20)
            {
                g_hookVehicleKeys = (DWORD)KeyStuff::GetInternalKeys();
                *(WORD*)(g_hookVehicleKeys + 0x20) = 0;
                *(WORD*)(g_hookVehicleKeys + 0x50) = 0;
            }
        }
        memcpy((void*)0x6884c4, g_hookPedRestoreA, 6);
        memcpy((void*)0x688200, g_hookPedRestoreB, 6);
        ((void(__fastcall*)(void*, void*))0x60ea90)((void*)g_hookCameraPed, 0);
        memset((void*)0x6884c4, 0x90, 6);
        memset((void*)0x688200, 0x90, 6);
    }
}
// Raw entry: ECX=GTA ped; original preserves all PUSHAD registers and returns.

__declspec(naked) void GameHookProcessPedControl()
{
    // clang-format off
    __asm {
        mov g_hookCameraPed,ecx
        pushad
        call GameProcessPedControlBody
        popad
        ret
    }
    // clang-format on
}
