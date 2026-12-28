#ifndef SAMP_RECOVERED_AIMSTUFF_H
#define SAMP_RECOVERED_AIMSTUFF_H
#include <windows.h>

#include <static_assert.h>

struct AimVector
{
    float x, y, z;
};
struct CAMERA_AIM
{
    AimVector front, source, sourceBeforeLookBehind, up;
};
STATIC_ASSERT(sizeof(CAMERA_AIM) == 48);
// 0x001419b0
extern CAMERA_AIM* pcaInternalAim;
// 0x001419b4
extern float* g_aimInternalStats;
// 0x001419b8
extern float* g_aimInternalAspect;
// 0x001419bc
extern float* pfCameraExtZoom;
// 0x0015195c
extern BYTE* pbyteCameraMode;
// 0x00182288
extern CAMERA_AIM caLocalPlayerAim;
// 0x001822b8
extern CAMERA_AIM caRemotePlayerAim[210];
// 0x00181e60
extern float fLocalCameraExtZoom;
// 0x00184a18
extern float g_aimLocalAspect;
// 0x00181f40
extern float fCameraExtZoom[210];
// 0x00184a48
extern float g_aimPlayerAspect[210];
// 0x00181e68
extern BYTE byteCameraMode[210];
// 0x00184a1c
extern float g_aimLocalSkills[11];
// 0x00184d90
extern float g_aimPlayerSkills[210][11];
// 0x0009c240
void __stdcall GameStoreLocalPlayerCameraExtZoom();
// 0x0009c260
void __stdcall GameSetLocalPlayerCameraExtZoom();
// 0x0009c280
void __stdcall GameSetPlayerCameraExtZoom(BYTE player, float zoom, float aspect);
// 0x0009c2a0
float __stdcall GameGetLocalPlayerCameraAspectRatio();
// 0x0009c2b0
float __stdcall GameGetLocalPlayerCameraExtZoom();
// 0x00002d20
inline void __stdcall GameGetLocalPlayerCameraExtZoomAndAspectRatio(float* zoom, float* aspect)
{
    *zoom = GameGetLocalPlayerCameraExtZoom();
    *aspect = GameGetLocalPlayerCameraAspectRatio();
}

// 0x0009c2d0
void __stdcall GameSetRemotePlayerCameraExtZoom(BYTE player);
// 0x0009c310
void __stdcall GameSetPlayerCameraMode(BYTE mode, BYTE player);
// 0x0009c330
BYTE __stdcall GameGetPlayerCameraMode(BYTE player);
// 0x0009c340
BYTE __stdcall GameGetLocalPlayerCameraMode();
// 0x0009c350
void __stdcall GameAimSyncInit();
// 0x0009c3c0
void __stdcall GameStoreLocalPlayerAim();
// 0x0009c3e0
void __stdcall GameSetLocalPlayerAim();
// 0x0009c400
CAMERA_AIM* __stdcall GameGetInternalAim();
// 0x0009c410
void __stdcall GameStoreRemotePlayerAim(int player, const CAMERA_AIM* aim);
// 0x0009c440
void __stdcall GameSetRemotePlayerAim(int player);
// 0x0009c470
CAMERA_AIM* __stdcall GameGetRemotePlayerAim(int player);
// 0x0009c490
void __stdcall GameSetRemotePlayerSkillLevel(int player, int skill, WORD value);
// Native checks only skill<11, including negative indices.
// 0x0009c4c0
void __stdcall GameSetLocalPlayerSkillLevel(int skill, WORD value);
// 0x0009c5b0
void __stdcall GameStoreLocalPlayerSkills();
// 0x0009c640
void __stdcall GameSetLocalPlayerSkills();
// 0x0009c710
void __stdcall GameResetLocalPlayerSkills();
// 0x0009c7a0
void __stdcall GameSetRemotePlayerSkills(int player);
#endif

// Native writes only front.x/front.z and up.x/up.z; other aim words are untouched.
// 0x0009c4f0
void GameAimLookAtPartial(CAMERA_AIM* aim, float x, float y, float z);
