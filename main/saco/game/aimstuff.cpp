#include <NetworkTypes.h>
#include "game/aimstuff.h"

#include "game/util.h"

#include <d3dx9.h>

#include <string.h>
// 0x001419b0
CAMERA_AIM* pcaInternalAim = (CAMERA_AIM*)0xb6f32c;
// 0x001419b4
float* pfStats = (float*)0xb79380;
// 0x001419b8
float* pfAspectRatio = (float*)0xc3efa4;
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
float fLocalAspectRatio = 0;
// 0x00184a1c
float fLocalWeaponSkills[11] = {0};
// 0x00184a48
float fAspectRatio[210] = {0};
// 0x00184d90
float fWeaponSkills[210][11] = {0};
// 0x0009c240
void __stdcall GameStoreLocalPlayerCameraExtZoom()
{
    memcpy(&fLocalCameraExtZoom, pfCameraExtZoom, 4);
    memcpy(&fLocalAspectRatio, pfAspectRatio, 4);
}

// 0x0009c260
void __stdcall GameSetLocalPlayerCameraExtZoom()
{
    *pfCameraExtZoom = fLocalCameraExtZoom;
    *pfAspectRatio = fLocalAspectRatio;
}

// 0x0009c280
void __stdcall GameSetPlayerCameraExtZoom(BYTE player, float zoom, float aspect)
{
    memcpy(&fCameraExtZoom[player], &zoom, 4);
    memcpy(&fAspectRatio[player], &aspect, 4);
}

// 0x0009c2a0
float __stdcall GameGetLocalPlayerCameraAspectRatio()
{
    return *pfAspectRatio - 1.0f;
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
    *pfAspectRatio = fAspectRatio[player] + 1.0f;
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
            fWeaponSkills[i][skill] = 999.0f;
    }
    for (int p = 0; p < 210; p++)
        fAspectRatio[p] = 0.333333f;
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
        fWeaponSkills[player][skill] = (float)value;
}

// 0x0009c4c0
void __stdcall GameSetLocalPlayerSkillLevel(int skill, WORD value)
{
    if (skill < 11)
    {
        float converted = (float)value;
        fLocalWeaponSkills[skill] = converted;
        pfStats[69 + skill] = converted;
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
    direction.X = -matrix._13;
    direction.Y = -matrix._23;
    direction.Z = -matrix._33;
    GameBuildAimUpVector(&direction, &up);
    memcpy(&aim->front.x, &direction.Y, 4);
    memcpy(&aim->front.z, &direction.Z, 4);
    memcpy(&aim->up.x, &up.Y, 4);
    memcpy(&aim->up.z, &up.Z, 4);
}

// 0x0009c5b0
void __stdcall GameStoreLocalPlayerSkills()
{
    fLocalWeaponSkills[0] = pfStats[69];
    fLocalWeaponSkills[1] = pfStats[70];
    fLocalWeaponSkills[2] = pfStats[71];
    fLocalWeaponSkills[3] = pfStats[72];
    fLocalWeaponSkills[4] = pfStats[73];
    fLocalWeaponSkills[5] = pfStats[74];
    fLocalWeaponSkills[6] = pfStats[75];
    fLocalWeaponSkills[7] = pfStats[76];
    fLocalWeaponSkills[8] = pfStats[77];
    fLocalWeaponSkills[9] = pfStats[78];
    fLocalWeaponSkills[10] = pfStats[79];
}

// 0x0009c640
void __stdcall GameSetLocalPlayerSkills()
{
    pfStats[69] = fLocalWeaponSkills[0];
    pfStats[70] = fLocalWeaponSkills[1];
    pfStats[71] = fLocalWeaponSkills[2];
    pfStats[72] = fLocalWeaponSkills[3];
    pfStats[73] = fLocalWeaponSkills[4];
    pfStats[74] = fLocalWeaponSkills[5];
    pfStats[75] = fLocalWeaponSkills[6];
    pfStats[76] = fLocalWeaponSkills[7];
    pfStats[77] = fLocalWeaponSkills[8];
    pfStats[78] = fLocalWeaponSkills[9];
    pfStats[79] = fLocalWeaponSkills[10];
}

// 0x0009c710
void __stdcall GameResetLocalPlayerSkills()
{
    pfStats[69] = 999.0f;
    pfStats[70] = 999.0f;
    pfStats[71] = 999.0f;
    pfStats[72] = 999.0f;
    pfStats[73] = 999.0f;
    pfStats[74] = 999.0f;
    pfStats[75] = 999.0f;
    pfStats[76] = 999.0f;
    pfStats[77] = 999.0f;
    pfStats[78] = 999.0f;
    pfStats[79] = 999.0f;
    GameStoreLocalPlayerSkills();
}

// 0x0009c7a0
void __stdcall GameSetRemotePlayerSkills(int player)
{
    pfStats[69] = fWeaponSkills[player][0];
    pfStats[70] = fWeaponSkills[player][1];
    pfStats[71] = fWeaponSkills[player][2];
    pfStats[72] = fWeaponSkills[player][3];
    pfStats[73] = fWeaponSkills[player][4];
    pfStats[74] = fWeaponSkills[player][5];
    pfStats[75] = fWeaponSkills[player][6];
    pfStats[76] = fWeaponSkills[player][7];
    pfStats[77] = fWeaponSkills[player][8];
    pfStats[78] = fWeaponSkills[player][9];
    pfStats[79] = fWeaponSkills[player][10];
}
