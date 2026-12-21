#if defined(MATCHING)
#include <NetworkTypes.h>
#endif
#include "game/aimstuff.h"

#include "game/util.h"

#include <d3dx9.h>

#include <string.h>
#if !defined(MATCHING)
// 0x00117b9c
static const float g_aimCameraAspectBase = 1.0f;
// 0x0011e32c
static const float g_aimCameraZoomRange = 35.0f;
#else
// the asm takes the pooled literals
#pragma comment(linker, "/alternatename:?g_aimCameraAspectBaseAsm@@3MB=__real@3f800000")
extern const float g_aimCameraAspectBaseAsm;
#define g_aimCameraAspectBase g_aimCameraAspectBaseAsm
#pragma comment(linker, "/alternatename:?g_aimCameraZoomRangeAsm@@3MB=__real@420c0000")
extern const float g_aimCameraZoomRangeAsm;
#define g_aimCameraZoomRange g_aimCameraZoomRangeAsm
#endif
// 0x001419b0
CameraAim* g_aimInternal = (CameraAim*)0xb6f32c;
// 0x001419b4
float* g_aimInternalStats = (float*)0xb79380;
// 0x001419b8
float* g_aimInternalAspect = (float*)0xc3efa4;
// 0x001419bc
float* g_aimInternalZoom = (float*)0xb6f250;
// 0x00181e60
float g_aimLocalZoom = 0;
// 0x00181e68
BYTE g_aimPlayerCameraMode[210] = {0};
// 0x00181f40
float g_aimPlayerZoom[210] = {0};
// 0x00182288
CameraAim g_aimLocal = {0};
// 0x001822b8
CameraAim g_aimPlayers[210] = {0};
// 0x00184a18
float g_aimLocalAspect = 0;
// 0x00184a1c
float g_aimLocalSkills[11] = {0};
// 0x00184a48
float g_aimPlayerAspect[210] = {0};
// 0x00184d90
float g_aimPlayerSkills[210][11] = {0};
// 0x0009c240
void __stdcall AimStuff::UpdateCamera()
{
    memcpy(&g_aimLocalZoom, g_aimInternalZoom, 4);
    memcpy(&g_aimLocalAspect, g_aimInternalAspect, 4);
}

// 0x0009c260
void __stdcall AimStuff::ApplyLocalCamera()
{
    *g_aimInternalZoom = g_aimLocalZoom;
    *g_aimInternalAspect = g_aimLocalAspect;
}

// 0x0009c280
void __stdcall AimStuff::SetPlayerCamera(BYTE player, float zoom, float aspect)
{
    memcpy(&g_aimPlayerZoom[player], &zoom, 4);
    memcpy(&g_aimPlayerAspect[player], &aspect, 4);
}

// 0x0009c2a0
float __stdcall AimStuff::GetAspectRatio()
{
    return *g_aimInternalAspect - 1.0f;
}

// 0x0009c2b0
float __stdcall AimStuff::GetCameraExtZoom()
{
    return (*g_aimInternalZoom - 35.0f) / 35.0f;
}

// 0x0009c2d0
void __stdcall AimStuff::ApplyPlayerCamera(BYTE player)
{
    // clang-format off
    // VC7 reassociates zoom*35+35 into (zoom+1)*35 under /O2.
    // Preserve native x87 order, including the caller's precision control.
    __asm {
        movzx eax,player
        mov ecx,g_aimInternalZoom
        shl eax,2
        fld dword ptr g_aimPlayerZoom[eax]
        fmul g_aimCameraZoomRange
        fadd g_aimCameraZoomRange
        fstp dword ptr [ecx]
        mov edx,g_aimInternalAspect
        fld dword ptr g_aimPlayerAspect[eax]
        fadd g_aimCameraAspectBase
        fstp dword ptr [edx]
    }
    // clang-format on
}

// 0x0009c310
void __stdcall AimStuff::SetPlayerCameraMode(BYTE mode, BYTE player)
{
    g_aimPlayerCameraMode[player] = mode;
}

// 0x0009c330
BYTE __stdcall AimStuff::GetPlayerCameraMode(BYTE player)
{
    return g_aimPlayerCameraMode[player];
}

// 0x0009c340
BYTE __stdcall AimStuff::GetCameraMode()
{
    return *g_aimInternalCameraMode;
}

// 0x0009c350
void __stdcall AimStuff::Initialize()
{
    memset(&g_aimLocal, 0, sizeof(g_aimLocal));
    memset(g_aimPlayers, 0, sizeof(g_aimPlayers));
    memset(g_aimPlayerCameraMode, 4, sizeof(g_aimPlayerCameraMode));
    for (int i = 0; i < 210; i++)
    {
        for (int skill = 0; skill < 11; skill++)
            g_aimPlayerSkills[i][skill] = 999.0f;
    }
    for (int p = 0; p < 210; p++)
        g_aimPlayerAspect[p] = 0.333333f;
    for (int n = 0; n < 210; n++)
        g_aimPlayerZoom[n] = 1.0f;
}

// 0x0009c3c0
void __stdcall AimStuff::UpdateAim()
{
    memcpy(&g_aimLocal, g_aimInternal, sizeof(CameraAim));
}

// 0x0009c3e0
void __stdcall AimStuff::ApplyLocalAim()
{
    memcpy(g_aimInternal, &g_aimLocal, sizeof(CameraAim));
}

// 0x0009c400
CameraAim* __stdcall AimStuff::GetInternalAim()
{
    return g_aimInternal;
}

// 0x0009c410
void __stdcall AimStuff::SetAim(int player, const CameraAim* aim)
{
    memcpy(&g_aimPlayers[player], aim, sizeof(CameraAim));
}

// 0x0009c440
void __stdcall AimStuff::ApplyPlayerAim(int player)
{
    memcpy(g_aimInternal, &g_aimPlayers[player], sizeof(CameraAim));
}

// 0x0009c470
CameraAim* __stdcall AimStuff::GetPlayerAim(int player)
{
    return &g_aimPlayers[player];
}

// 0x0009c490
void __stdcall AimStuff::SetPlayerSkill(int player, int skill, WORD value)
{
    if (skill < 11 && player < 210)
        g_aimPlayerSkills[player][skill] = (float)value;
}

// 0x0009c4c0
void __stdcall AimStuff::SetLocalSkill(int skill, WORD value)
{
    if (skill < 11)
    {
        float converted = (float)value;
        g_aimLocalSkills[skill] = converted;
        *(float*)((BYTE*)g_aimInternalStats + 0x114 + skill * 4) = converted;
    }
}

// 0x0009c4f0
void GameAimLookAtPartial(CameraAim* aim, float x, float y, float z)
{
    CVector direction;
    D3DXVECTOR3 eye(aim->source.x, aim->source.y, aim->source.z);
    D3DXVECTOR3 target(x, y, z);
    D3DXVECTOR3 vertical(0, 0, 1);
    D3DXMATRIX matrix;
    D3DXMatrixLookAtRH(&matrix, &eye, &target, &vertical);
    CVector up;
    direction.x = -matrix._13;
    direction.y = -matrix._23;
    direction.z = -matrix._33;
    GameBuildAimUpVector(&direction, &up);
    // Preserve the four observed DWORD publications, including shifted Y sources.
    memcpy(&aim->front.x, &direction.y, 4);
    memcpy(&aim->front.z, &direction.z, 4);
    memcpy(&aim->up.x, &up.y, 4);
    memcpy(&aim->up.z, &up.z, 4);
}

// 0x0009c5b0
void __stdcall AimStuff::UpdateLocalSkills()
{
    g_aimLocalSkills[0] = g_aimInternalStats[69];
    g_aimLocalSkills[1] = g_aimInternalStats[70];
    g_aimLocalSkills[2] = g_aimInternalStats[71];
    g_aimLocalSkills[3] = g_aimInternalStats[72];
    g_aimLocalSkills[4] = g_aimInternalStats[73];
    g_aimLocalSkills[5] = g_aimInternalStats[74];
    g_aimLocalSkills[6] = g_aimInternalStats[75];
    g_aimLocalSkills[7] = g_aimInternalStats[76];
    g_aimLocalSkills[8] = g_aimInternalStats[77];
    g_aimLocalSkills[9] = g_aimInternalStats[78];
    g_aimLocalSkills[10] = g_aimInternalStats[79];
}

// 0x0009c640
void __stdcall AimStuff::ApplyLocalSkills()
{
    g_aimInternalStats[69] = g_aimLocalSkills[0];
    g_aimInternalStats[70] = g_aimLocalSkills[1];
    g_aimInternalStats[71] = g_aimLocalSkills[2];
    g_aimInternalStats[72] = g_aimLocalSkills[3];
    g_aimInternalStats[73] = g_aimLocalSkills[4];
    g_aimInternalStats[74] = g_aimLocalSkills[5];
    g_aimInternalStats[75] = g_aimLocalSkills[6];
    g_aimInternalStats[76] = g_aimLocalSkills[7];
    g_aimInternalStats[77] = g_aimLocalSkills[8];
    g_aimInternalStats[78] = g_aimLocalSkills[9];
    g_aimInternalStats[79] = g_aimLocalSkills[10];
}

// 0x0009c710
void __stdcall AimStuff::ResetLocalSkills()
{
    g_aimInternalStats[69] = 999.0f;
    g_aimInternalStats[70] = 999.0f;
    g_aimInternalStats[71] = 999.0f;
    g_aimInternalStats[72] = 999.0f;
    g_aimInternalStats[73] = 999.0f;
    g_aimInternalStats[74] = 999.0f;
    g_aimInternalStats[75] = 999.0f;
    g_aimInternalStats[76] = 999.0f;
    g_aimInternalStats[77] = 999.0f;
    g_aimInternalStats[78] = 999.0f;
    g_aimInternalStats[79] = 999.0f;
    UpdateLocalSkills();
}

// 0x0009c7a0
void __stdcall AimStuff::ApplyPlayerSkills(int player)
{
    g_aimInternalStats[69] = g_aimPlayerSkills[player][0];
    g_aimInternalStats[70] = g_aimPlayerSkills[player][1];
    g_aimInternalStats[71] = g_aimPlayerSkills[player][2];
    g_aimInternalStats[72] = g_aimPlayerSkills[player][3];
    g_aimInternalStats[73] = g_aimPlayerSkills[player][4];
    g_aimInternalStats[74] = g_aimPlayerSkills[player][5];
    g_aimInternalStats[75] = g_aimPlayerSkills[player][6];
    g_aimInternalStats[76] = g_aimPlayerSkills[player][7];
    g_aimInternalStats[77] = g_aimPlayerSkills[player][8];
    g_aimInternalStats[78] = g_aimPlayerSkills[player][9];
    g_aimInternalStats[79] = g_aimPlayerSkills[player][10];
}
