#include "game/keystuff.h"

#include <string.h>
// 0x00152ac0
GTA_CONTROLSET* pGcsInternalKeys = (GTA_CONTROLSET*)0xb73458;
// 0x00152ac4
BYTE* pbyteDriveByLeft = (BYTE*)0xb6f1a4;
// 0x00152ac8
BYTE* pbyteDriveByRight = (BYTE*)0xb6f1a5;
// 0x00190660
GTA_CONTROLSET GcsLocalPlayerKeys = {0};
// 0x00190798
GTA_CONTROLSET GcsRemotePlayerKeys[210] = {0};
// 0x001a0440
BYTE byteSaveDriveByLeft = 0;
// 0x001a0441
BYTE byteSaveDriveByRight = 0;
// 0x000a6fe0
void GameKeyStatesInit()
{
    memset(&GcsLocalPlayerKeys, 0, sizeof(GcsLocalPlayerKeys));
    memset(GcsRemotePlayerKeys, 0, sizeof(GcsRemotePlayerKeys));
}

// 0x000a7000
void GameStoreLocalPlayerKeys()
{
    memcpy(&GcsLocalPlayerKeys, pGcsInternalKeys, sizeof(GTA_CONTROLSET));
    byteSaveDriveByLeft = *pbyteDriveByLeft;
    byteSaveDriveByRight = *pbyteDriveByRight;
}

// 0x000a7040
void GameSetLocalPlayerKeys()
{
    memcpy(pGcsInternalKeys, &GcsLocalPlayerKeys, sizeof(GTA_CONTROLSET));
    *pbyteDriveByLeft = byteSaveDriveByLeft;
    *pbyteDriveByRight = byteSaveDriveByRight;
}

// 0x000a7080
void GameStoreRemotePlayerKeys(int player, const GTA_CONTROLSET* keys)
{
    memcpy(&GcsRemotePlayerKeys[player], keys, sizeof(GTA_CONTROLSET));
}

// 0x000a70a0
void GameSetRemotePlayerKeys(int player)
{
    memcpy(pGcsInternalKeys, &GcsRemotePlayerKeys[player], sizeof(GTA_CONTROLSET));
    *pbyteDriveByLeft = GcsRemotePlayerKeys[player].current.leftShoulder2 != 0;
    *pbyteDriveByRight = GcsRemotePlayerKeys[player].current.rightShoulder2 != 0;
}

// 0x000a70f0
GTA_CONTROLSET* GameGetInternalKeys()
{
    return pGcsInternalKeys;
}

// 0x000a7100
GTA_CONTROLSET* GameGetLocalPlayerKeys()
{
    return &GcsLocalPlayerKeys;
}

// 0x000a7110
GTA_CONTROLSET* GameGetPlayerKeys(int player)
{
    return &GcsRemotePlayerKeys[player];
}

// 0x000a7120
void GameResetPlayerKeys(int player)
{
    memset(&GcsRemotePlayerKeys[player], 0, sizeof(GTA_CONTROLSET));
}

// 0x000a7140
void GameResetInternalKeys()
{
    memset(pGcsInternalKeys, 0, sizeof(GameControllerState) * 2);
}
