#include <NetworkTypes.h>
#include "game/aimstuff.h"

#include "game/util.h"

#include <d3dx9.h>

#include <string.h>
// 0x001419b0
CAMERA_AIM* pcaInternalAim = (CAMERA_AIM*)0xb6f32c;
// 0x001419b4
float* g_aimInternalStats = (float*)0xb79380;
// 0x001419b8
float* g_aimInternalAspect = (float*)0xc3efa4;
// 0x001419bc
float* pfCameraExtZoom = (float*)0xb6f250;
// 0x00181e60
float fLocalCameraExtZoom = 0;
// 0x00181e68
BYTE byteCameraMode[210] = {0};
// 0x00181f40
float fCameraExtZoom[210] = {0};
// 0x00182288
CAMERA_AIM caLocalPlayerAim = {0};
// 0x001822b8
CAMERA_AIM caRemotePlayerAim[210] = {0};
// 0x00184a18
float g_aimLocalAspect = 0;
// 0x00184a1c
float g_aimLocalSkills[11] = {0};
// 0x00184a48
float g_aimPlayerAspect[210] = {0};
// 0x00184d90
float g_aimPlayerSkills[210][11] = {0};
// 0x0009c240
void __stdcall GameStoreLocalPlayerCameraExtZoom()
{
    memcpy(&fLocalCameraExtZoom, pfCameraExtZoom, 4);
    memcpy(&g_aimLocalAspect, g_aimInternalAspect, 4);
}

// 0x0009c260
void __stdcall GameSetLocalPlayerCameraExtZoom()
{
    *pfCameraExtZoom = fLocalCameraExtZoom;
    *g_aimInternalAspect = g_aimLocalAspect;
}

// 0x0009c280
void __stdcall GameSetPlayerCameraExtZoom(BYTE player, float zoom, float aspect)
{
    memcpy(&fCameraExtZoom[player], &zoom, 4);
    memcpy(&g_aimPlayerAspect[player], &aspect, 4);
}

// 0x0009c2a0
float __stdcall GameGetLocalPlayerCameraAspectRatio()
{
    return *g_aimInternalAspect - 1.0f;
}

// 0x0009c2b0
float __stdcall GameGetLocalPlayerCameraExtZoom()
{
    return (*pfCameraExtZoom - 35.0f) / 35.0f;
}

// 0x0009c2d0
void __stdcall GameSetRemotePlayerCameraExtZoom(BYTE player)
{
    float zoom = fCameraExtZoom[player] * 35.0f;
    *pfCameraExtZoom = zoom + 35.0f;
    *g_aimInternalAspect = g_aimPlayerAspect[player] + 1.0f;
}

// 0x0009c310
void __stdcall GameSetPlayerCameraMode(BYTE mode, BYTE player)
{
    byteCameraMode[player] = mode;
}

// 0x0009c330
BYTE __stdcall GameGetPlayerCameraMode(BYTE player)
{
    return byteCameraMode[player];
}

// 0x0009c340
BYTE __stdcall GameGetLocalPlayerCameraMode()
{
    return *pbyteCameraMode;
}

// 0x0009c350
void __stdcall GameAimSyncInit()
{
    memset(&caLocalPlayerAim, 0, sizeof(caLocalPlayerAim));
    memset(caRemotePlayerAim, 0, sizeof(caRemotePlayerAim));
    memset(byteCameraMode, 4, sizeof(byteCameraMode));
    for (int i = 0; i < 210; i++)
    {
        for (int skill = 0; skill < 11; skill++)
            g_aimPlayerSkills[i][skill] = 999.0f;
    }
    for (int p = 0; p < 210; p++)
        g_aimPlayerAspect[p] = 0.333333f;
    for (int n = 0; n < 210; n++)
        fCameraExtZoom[n] = 1.0f;
}

// 0x0009c3c0
void __stdcall GameStoreLocalPlayerAim()
{
    memcpy(&caLocalPlayerAim, pcaInternalAim, sizeof(CAMERA_AIM));
}

// 0x0009c3e0
void __stdcall GameSetLocalPlayerAim()
{
    memcpy(pcaInternalAim, &caLocalPlayerAim, sizeof(CAMERA_AIM));
}

// 0x0009c400
CAMERA_AIM* __stdcall GameGetInternalAim()
{
    return pcaInternalAim;
}

// 0x0009c410
void __stdcall GameStoreRemotePlayerAim(int player, const CAMERA_AIM* aim)
{
    memcpy(&caRemotePlayerAim[player], aim, sizeof(CAMERA_AIM));
}

// 0x0009c440
void __stdcall GameSetRemotePlayerAim(int player)
{
    memcpy(pcaInternalAim, &caRemotePlayerAim[player], sizeof(CAMERA_AIM));
}

// 0x0009c470
CAMERA_AIM* __stdcall GameGetRemotePlayerAim(int player)
{
    return &caRemotePlayerAim[player];
}

// 0x0009c490
void __stdcall GameSetRemotePlayerSkillLevel(int player, int skill, WORD value)
{
    if (skill < 11 && player < 210)
        g_aimPlayerSkills[player][skill] = (float)value;
}

// 0x0009c4c0
void __stdcall GameSetLocalPlayerSkillLevel(int skill, WORD value)
{
    if (skill < 11)
    {
        float converted = (float)value;
        g_aimLocalSkills[skill] = converted;
        g_aimInternalStats[69 + skill] = converted;
    }
}

// 0x0009c4f0
void GameAimLookAtPartial(CAMERA_AIM* aim, float x, float y, float z)
{
    VECTOR direction;
    D3DXVECTOR3 eye(aim->source.x, aim->source.y, aim->source.z);
    D3DXVECTOR3 target(x, y, z);
    D3DXVECTOR3 vertical(0, 0, 1);
    D3DXMATRIX matrix;
    D3DXMatrixLookAtRH(&matrix, &eye, &target, &vertical);
    VECTOR up;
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
void __stdcall GameStoreLocalPlayerSkills()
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
void __stdcall GameSetLocalPlayerSkills()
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
void __stdcall GameResetLocalPlayerSkills()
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
    GameStoreLocalPlayerSkills();
}

// 0x0009c7a0
void __stdcall GameSetRemotePlayerSkills(int player)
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
