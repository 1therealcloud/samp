#ifndef KEYSTUFF_H
#define KEYSTUFF_H

#include <windows.h>

#include <static_assert.h>

struct GameControllerState
{
    WORD leftStickX;
    WORD leftStickY;
    WORD rightStickX;
    WORD rightStickY;
    WORD leftShoulder1;
    WORD leftShoulder2;
    WORD rightShoulder1;
    WORD rightShoulder2;
    WORD dpadUp;
    WORD dpadDown;
    WORD dpadLeft;
    WORD dpadRight;
    WORD start;
    WORD select;
    WORD square;
    WORD triangle;
    WORD cross;
    WORD circle;
    WORD leftShock;
    WORD rightShock;
    WORD chatIndicated;
    WORD pedWalk;
    WORD vehicleMouseLook;
    WORD radioTrackSkip;
};
STATIC_ASSERT(sizeof(GameControllerState) == 48);
struct GTA_CONTROLSET
{
    GameControllerState current, previous;
    short SteeringLeftRightBuffer[10];
    int DrunkDrivingBufferUsed;
    GameControllerState PCTempKeyState, PCTempJoyState, PCTempMouseState;
    BYTE Phase;
    BYTE _pad109;
    WORD Mode;
    short ShakeDur;
    WORD DisablePlayerControls;
    BYTE ShakeFreq;
    BYTE HornHistory[5];
    BYTE CurrHornHistory;
    BYTE JustOutOfFrontEnd;
    BYTE bApplyBrakes;
    BYTE bDisablePlayerEnterCar;
    BYTE bDisablePlayerDuck;
    BYTE bDisablePlayerFireWeapon;
    BYTE bDisablePlayerFireWeaponWithL1;
    BYTE bDisablePlayerCycleWeapon;
    BYTE bDisablePlayerJump;
    BYTE bDisablePlayerDisplayVitalStats;
    DWORD LastTimeTouched;
    int AverageWeapon;
    int AverageEntries;
    DWORD NoShakeBeforeThis;
    BYTE NoShakeFreq;
    BYTE _pad131[3];
};
STATIC_ASSERT(sizeof(GTA_CONTROLSET) == 308);
// 0x00152ac0
extern GTA_CONTROLSET* pGcsInternalKeys;
// 0x00152ac4
extern BYTE* pbyteDriveByLeft;
// 0x00152ac8
extern BYTE* pbyteDriveByRight;
// 0x00190660
extern GTA_CONTROLSET GcsLocalPlayerKeys;
// 0x00190798
extern GTA_CONTROLSET GcsRemotePlayerKeys[210];
// 0x001a0440
extern BYTE byteSaveDriveByLeft;
// 0x001a0441
extern BYTE byteSaveDriveByRight;
// 0x000a6fe0
void GameKeyStatesInit();
// 0x000a7000
void GameStoreLocalPlayerKeys();
// 0x000a7040
void GameSetLocalPlayerKeys();
// 0x000a7080
void GameStoreRemotePlayerKeys(int player, const GTA_CONTROLSET* keys);
// 0x000a70a0
void GameSetRemotePlayerKeys(int player);
// 0x000a70f0
GTA_CONTROLSET* GameGetInternalKeys();
// 0x000a7100
GTA_CONTROLSET* GameGetLocalPlayerKeys();
// 0x000a7110
GTA_CONTROLSET* GameGetPlayerKeys(int player);
// 0x000a7120
void GameResetPlayerKeys(int player);
// 0x000a7140
void GameResetInternalKeys();

#endif // KEYSTUFF_H
