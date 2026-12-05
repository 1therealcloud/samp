#include "game/util.h"

#include "game/custommodels.h"
#include "game/debug.h"
#include "game/game.h"
#include "game/modelfile.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "gui/chatwindow.h"
#include "main.h"

#include <d3dx9math.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

static_assert(sizeof(CVector) == sizeof(D3DXVECTOR3));
static_assert(offsetof(CVector, x) == offsetof(D3DXVECTOR3, x));
static_assert(offsetof(CVector, y) == offsetof(D3DXVECTOR3, y));
static_assert(offsetof(CVector, z) == offsetof(D3DXVECTOR3, z));

const double g_aimVectorHalfPi = 1.5707963705062866;

extern const float g_objectRotationFactor = 10.0f;

extern const float g_angleUpperBound = 180.0f;

extern const float g_angleLowerBound = -180.0f;

extern const float g_anglePeriod = 360.0f;

extern const float g_objectScaleLowerBound = 0.0f;

const CVector g_rwRotationAxes[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};

GameRwPointTransformBackend g_rwPointTransformBackend = (GameRwPointTransformBackend)0x7edd90;

GameRwAxisRotateBackend g_rwAxisRotateBackend = (GameRwAxisRotateBackend)0x7f1fd0;

const float g_headingInverseHalfTurn = 0.0055555556900799274f;

const float g_headingPi = 3.1415927410125732f;

int g_rwImageHeight;

void** g_rwSceneCameraSlot = (void**)0xc1703c;

const char g_rwMaterialCountText[] = "NumMaterials = %d";

const char g_rwMaterialNameText[] = "Material Index: %d TextureName: %s";

const char g_rwMaterialNullText[] = "Material Index: %d Texture: NULL";

DWORD g_playerColors[1000];

const CVector g_rwPreviewAxes[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

float g_rwQueryAngle;

extern const float g_objectMutationStep = 0.1f;

BYTE g_entityCollisionScratch[0x1044];

DWORD g_playerDefaultColors[1000] = {
    0xff8c13ff, 0xc715ffff, 0x20b2aaff, 0xdc143cff, 0x6495edff, 0xf0e68cff, 0x778899ff, 0xff1493ff, 0xf4a460ff, 0xee82eeff, 0xffd720ff, 0x8b4513ff, 0x4949a0ff, 0x148b8bff,
    0x14ff7fff, 0x556b2fff, 0x0fd9faff, 0x10dc29ff, 0x534081ff, 0x0495cdff, 0xef6ce8ff, 0xbd34daff, 0x247c1bff, 0x0c8e5dff, 0x635b03ff, 0xcb7ed3ff, 0x65adebff, 0x5c1accff,
    0xf2f853ff, 0x11f891ff, 0x7b39aaff, 0x53eb10ff, 0x54137dff, 0x275222ff, 0xf09f5bff, 0x3d0a4fff, 0x22f767ff, 0xd63034ff, 0x9a6980ff, 0xdfb935ff, 0x3793faff, 0x90239dff,
    0xe9ab2fff, 0xaf2ff3ff, 0x057f94ff, 0xb98519ff, 0x388eeaff, 0x028151ff, 0xa55043ff, 0x0de018ff, 0x93ab1cff, 0x95baf0ff, 0x369976ff, 0x18f71fff, 0x4b8987ff, 0x491b9eff,
    0x829dc7ff, 0xbce635ff, 0xcea6dfff, 0x20d4adff, 0x2d74fdff, 0x3c1c0dff, 0x12d6d4ff, 0x48c000ff, 0x2a51e2ff, 0xe3ac12ff, 0xfc42a8ff, 0x2fc827ff, 0x1a30bfff, 0xb740c2ff,
    0x42acf5ff, 0x2fd9deff, 0xfafb71ff, 0x05d1cdff, 0xc471bdff, 0x94436eff, 0xc1f7ecff, 0xce79eeff, 0xbd1ef2ff, 0x93b7e4ff, 0x3214aaff, 0x184d3bff, 0xae4b99ff, 0x7e49d7ff,
    0x4c436eff, 0xfa24ccff, 0xce76beff, 0xa04e0aff, 0x9f945cff, 0xdcde3dff, 0x10c9c5ff, 0x70524dff, 0x0be472ff, 0x8a2cd7ff, 0x6152c2ff, 0xcf72a9ff, 0xe59338ff, 0xeedc2dff,
    0xd8c762ff, 0x3fe65cff, 0xff8c13ff, 0xc715ffff, 0x20b2aaff, 0xdc143cff, 0x6495edff, 0xf0e68cff, 0x778899ff, 0xff1493ff, 0xf4a460ff, 0xee82eeff, 0xffd720ff, 0x8b4513ff,
    0x4949a0ff, 0x148b8bff, 0x14ff7fff, 0x556b2fff, 0x0fd9faff, 0x10dc29ff, 0x534081ff, 0x0495cdff, 0xef6ce8ff, 0xbd34daff, 0x247c1bff, 0x0c8e5dff, 0x635b03ff, 0xcb7ed3ff,
    0x65adebff, 0x5c1accff, 0xf2f853ff, 0x11f891ff, 0x7b39aaff, 0x53eb10ff, 0x54137dff, 0x275222ff, 0xf09f5bff, 0x3d0a4fff, 0x22f767ff, 0xd63034ff, 0x9a6980ff, 0xdfb935ff,
    0x3793faff, 0x90239dff, 0xe9ab2fff, 0xaf2ff3ff, 0x057f94ff, 0xb98519ff, 0x388eeaff, 0x028151ff, 0xa55043ff, 0x0de018ff, 0x93ab1cff, 0x95baf0ff, 0x369976ff, 0x18f71fff,
    0x4b8987ff, 0x491b9eff, 0x829dc7ff, 0xbce635ff, 0xcea6dfff, 0x20d4adff, 0x2d74fdff, 0x3c1c0dff, 0x12d6d4ff, 0x48c000ff, 0x2a51e2ff, 0xe3ac12ff, 0xfc42a8ff, 0x2fc827ff,
    0x1a30bfff, 0xb740c2ff, 0x42acf5ff, 0x2fd9deff, 0xfafb71ff, 0x05d1cdff, 0xc471bdff, 0x94436eff, 0xc1f7ecff, 0xce79eeff, 0xbd1ef2ff, 0x93b7e4ff, 0x3214aaff, 0x184d3bff,
    0xae4b99ff, 0x7e49d7ff, 0x4c436eff, 0xfa24ccff, 0xce76beff, 0xa04e0aff, 0x9f945cff, 0xdcde3dff, 0x10c9c5ff, 0x70524dff, 0x0be472ff, 0x8a2cd7ff, 0x6152c2ff, 0xcf72a9ff,
    0xe59338ff, 0xeedc2dff, 0xd8c762ff, 0x3fe65cff, 0xff8c13ff, 0xc715ffff, 0x20b2aaff, 0xdc143cff, 0x6495edff, 0xf0e68cff, 0x778899ff, 0xff1493ff, 0xf4a460ff, 0xee82eeff,
    0xffd720ff, 0x8b4513ff, 0x4949a0ff, 0x148b8bff, 0x14ff7fff, 0x556b2fff, 0x0fd9faff, 0x10dc29ff, 0x534081ff, 0x0495cdff, 0xef6ce8ff, 0xbd34daff, 0x247c1bff, 0x0c8e5dff,
    0x635b03ff, 0xcb7ed3ff, 0x65adebff, 0x5c1accff, 0xf2f853ff, 0x11f891ff, 0x7b39aaff, 0x53eb10ff, 0x54137dff, 0x275222ff, 0xf09f5bff, 0x3d0a4fff, 0x22f767ff, 0xd63034ff,
    0x9a6980ff, 0xdfb935ff, 0x3793faff, 0x90239dff, 0xe9ab2fff, 0xaf2ff3ff, 0x057f94ff, 0xb98519ff, 0x388eeaff, 0x028151ff, 0xa55043ff, 0x0de018ff, 0x93ab1cff, 0x95baf0ff,
    0x369976ff, 0x18f71fff, 0x4b8987ff, 0x491b9eff, 0x829dc7ff, 0xbce635ff, 0xcea6dfff, 0x20d4adff, 0x2d74fdff, 0x3c1c0dff, 0x12d6d4ff, 0x48c000ff, 0x2a51e2ff, 0xe3ac12ff,
    0xfc42a8ff, 0x2fc827ff, 0x1a30bfff, 0xb740c2ff, 0x42acf5ff, 0x2fd9deff, 0xfafb71ff, 0x05d1cdff, 0xc471bdff, 0x94436eff, 0xc1f7ecff, 0xce79eeff, 0xbd1ef2ff, 0x93b7e4ff,
    0x3214aaff, 0x184d3bff, 0xae4b99ff, 0x7e49d7ff, 0x4c436eff, 0xfa24ccff, 0xce76beff, 0xa04e0aff, 0x9f945cff, 0xdcde3dff, 0x10c9c5ff, 0x70524dff, 0x0be472ff, 0x8a2cd7ff,
    0x6152c2ff, 0xcf72a9ff, 0xe59338ff, 0xeedc2dff, 0xd8c762ff, 0x3fe65cff, 0xff8c13ff, 0xc715ffff, 0x20b2aaff, 0xdc143cff, 0x6495edff, 0xf0e68cff, 0x778899ff, 0xff1493ff,
    0xf4a460ff, 0xee82eeff, 0xffd720ff, 0x8b4513ff, 0x4949a0ff, 0x148b8bff, 0x14ff7fff, 0x556b2fff, 0x0fd9faff, 0x10dc29ff, 0x534081ff, 0x0495cdff, 0xef6ce8ff, 0xbd34daff,
    0x247c1bff, 0x0c8e5dff, 0x635b03ff, 0xcb7ed3ff, 0x65adebff, 0x5c1accff, 0xf2f853ff, 0x11f891ff, 0x7b39aaff, 0x53eb10ff, 0x54137dff, 0x275222ff, 0xf09f5bff, 0x3d0a4fff,
    0x22f767ff, 0xd63034ff, 0x9a6980ff, 0xdfb935ff, 0x3793faff, 0x90239dff, 0xe9ab2fff, 0xaf2ff3ff, 0x057f94ff, 0xb98519ff, 0x388eeaff, 0x028151ff, 0xa55043ff, 0x0de018ff,
    0x93ab1cff, 0x95baf0ff, 0x369976ff, 0x18f71fff, 0x4b8987ff, 0x491b9eff, 0x829dc7ff, 0xbce635ff, 0xcea6dfff, 0x20d4adff, 0x2d74fdff, 0x3c1c0dff, 0x12d6d4ff, 0x48c000ff,
    0x2a51e2ff, 0xe3ac12ff, 0xfc42a8ff, 0x2fc827ff, 0x1a30bfff, 0xb740c2ff, 0x42acf5ff, 0x2fd9deff, 0xfafb71ff, 0x05d1cdff, 0xc471bdff, 0x94436eff, 0xc1f7ecff, 0xce79eeff,
    0xbd1ef2ff, 0x93b7e4ff, 0x3214aaff, 0x184d3bff, 0xae4b99ff, 0x7e49d7ff, 0x4c436eff, 0xfa24ccff, 0xce76beff, 0xa04e0aff, 0x9f945cff, 0xdcde3dff, 0x10c9c5ff, 0x70524dff,
    0x0be472ff, 0x8a2cd7ff, 0x6152c2ff, 0xcf72a9ff, 0xe59338ff, 0xeedc2dff, 0xd8c762ff, 0x3fe65cff, 0xff8c13ff, 0xc715ffff, 0x20b2aaff, 0xdc143cff, 0x6495edff, 0xf0e68cff,
    0x778899ff, 0xff1493ff, 0xf4a460ff, 0xee82eeff, 0xffd720ff, 0x8b4513ff, 0x4949a0ff, 0x148b8bff, 0x14ff7fff, 0x556b2fff, 0x0fd9faff, 0x10dc29ff, 0x534081ff, 0x0495cdff,
    0xef6ce8ff, 0xbd34daff, 0x247c1bff, 0x0c8e5dff, 0x635b03ff, 0xcb7ed3ff, 0x65adebff, 0x5c1accff, 0xf2f853ff, 0x11f891ff, 0x7b39aaff, 0x53eb10ff, 0x54137dff, 0x275222ff,
    0xf09f5bff, 0x3d0a4fff, 0x22f767ff, 0xd63034ff, 0x9a6980ff, 0xdfb935ff, 0x3793faff, 0x90239dff, 0xe9ab2fff, 0xaf2ff3ff, 0x057f94ff, 0xb98519ff, 0x388eeaff, 0x028151ff,
    0xa55043ff, 0x0de018ff, 0x93ab1cff, 0x95baf0ff, 0x369976ff, 0x18f71fff, 0x4b8987ff, 0x491b9eff, 0x829dc7ff, 0xbce635ff, 0xcea6dfff, 0x20d4adff, 0x2d74fdff, 0x3c1c0dff,
    0x12d6d4ff, 0x48c000ff, 0x2a51e2ff, 0xe3ac12ff, 0xfc42a8ff, 0x2fc827ff, 0x1a30bfff, 0xb740c2ff, 0x42acf5ff, 0x2fd9deff, 0xfafb71ff, 0x05d1cdff, 0xc471bdff, 0x94436eff,
    0xc1f7ecff, 0xce79eeff, 0xbd1ef2ff, 0x93b7e4ff, 0x3214aaff, 0x184d3bff, 0xae4b99ff, 0x7e49d7ff, 0x4c436eff, 0xfa24ccff, 0xce76beff, 0xa04e0aff, 0x9f945cff, 0xdcde3dff,
    0x10c9c5ff, 0x70524dff, 0x0be472ff, 0x8a2cd7ff, 0x6152c2ff, 0xcf72a9ff, 0xe59338ff, 0xeedc2dff, 0xd8c762ff, 0x3fe65cff, 0xff8c13ff, 0xc715ffff, 0x20b2aaff, 0xdc143cff,
    0x6495edff, 0xf0e68cff, 0x778899ff, 0xff1493ff, 0xf4a460ff, 0xee82eeff, 0xffd720ff, 0x8b4513ff, 0x4949a0ff, 0x148b8bff, 0x14ff7fff, 0x556b2fff, 0x0fd9faff, 0x10dc29ff,
    0x534081ff, 0x0495cdff, 0xef6ce8ff, 0xbd34daff, 0x247c1bff, 0x0c8e5dff, 0x635b03ff, 0xcb7ed3ff, 0x65adebff, 0x5c1accff, 0xf2f853ff, 0x11f891ff, 0x7b39aaff, 0x53eb10ff,
    0x54137dff, 0x275222ff, 0xf09f5bff, 0x3d0a4fff, 0x22f767ff, 0xd63034ff, 0x9a6980ff, 0xdfb935ff, 0x3793faff, 0x90239dff, 0xe9ab2fff, 0xaf2ff3ff, 0x057f94ff, 0xb98519ff,
    0x388eeaff, 0x028151ff, 0xa55043ff, 0x0de018ff, 0x93ab1cff, 0x95baf0ff, 0x369976ff, 0x18f71fff, 0x4b8987ff, 0x491b9eff, 0x829dc7ff, 0xbce635ff, 0xcea6dfff, 0x20d4adff,
    0x2d74fdff, 0x3c1c0dff, 0x12d6d4ff, 0x48c000ff, 0x2a51e2ff, 0xe3ac12ff, 0xfc42a8ff, 0x2fc827ff, 0x1a30bfff, 0xb740c2ff, 0x42acf5ff, 0x2fd9deff, 0xfafb71ff, 0x05d1cdff,
    0xc471bdff, 0x94436eff, 0xc1f7ecff, 0xce79eeff, 0xbd1ef2ff, 0x93b7e4ff, 0x3214aaff, 0x184d3bff, 0xae4b99ff, 0x7e49d7ff, 0x4c436eff, 0xfa24ccff, 0xce76beff, 0xa04e0aff,
    0x9f945cff, 0xdcde3dff, 0x10c9c5ff, 0x70524dff, 0x0be472ff, 0x8a2cd7ff, 0x6152c2ff, 0xcf72a9ff, 0xe59338ff, 0xeedc2dff, 0xd8c762ff, 0x3fe65cff, 0xff8c13ff, 0xc715ffff,
    0x20b2aaff, 0xdc143cff, 0x6495edff, 0xf0e68cff, 0x778899ff, 0xff1493ff, 0xf4a460ff, 0xee82eeff, 0xffd720ff, 0x8b4513ff, 0x4949a0ff, 0x148b8bff, 0x14ff7fff, 0x556b2fff,
    0x0fd9faff, 0x10dc29ff, 0x534081ff, 0x0495cdff, 0xef6ce8ff, 0xbd34daff, 0x247c1bff, 0x0c8e5dff, 0x635b03ff, 0xcb7ed3ff, 0x65adebff, 0x5c1accff, 0xf2f853ff, 0x11f891ff,
    0x7b39aaff, 0x53eb10ff, 0x54137dff, 0x275222ff, 0xf09f5bff, 0x3d0a4fff, 0x22f767ff, 0xd63034ff, 0x9a6980ff, 0xdfb935ff, 0x3793faff, 0x90239dff, 0xe9ab2fff, 0xaf2ff3ff,
    0x057f94ff, 0xb98519ff, 0x388eeaff, 0x028151ff, 0xa55043ff, 0x0de018ff, 0x93ab1cff, 0x95baf0ff, 0x369976ff, 0x18f71fff, 0x4b8987ff, 0x491b9eff, 0x829dc7ff, 0xbce635ff,
    0xcea6dfff, 0x20d4adff, 0x2d74fdff, 0x3c1c0dff, 0x12d6d4ff, 0x48c000ff, 0x2a51e2ff, 0xe3ac12ff, 0xfc42a8ff, 0x2fc827ff, 0x1a30bfff, 0xb740c2ff, 0x42acf5ff, 0x2fd9deff,
    0xfafb71ff, 0x05d1cdff, 0xc471bdff, 0x94436eff, 0xc1f7ecff, 0xce79eeff, 0xbd1ef2ff, 0x93b7e4ff, 0x3214aaff, 0x184d3bff, 0xae4b99ff, 0x7e49d7ff, 0x4c436eff, 0xfa24ccff,
    0xce76beff, 0xa04e0aff, 0x9f945cff, 0xdcde3dff, 0x10c9c5ff, 0x70524dff, 0x0be472ff, 0x8a2cd7ff, 0x6152c2ff, 0xcf72a9ff, 0xe59338ff, 0xeedc2dff, 0xd8c762ff, 0x3fe65cff,
    0xff8c13ff, 0xc715ffff, 0x20b2aaff, 0xdc143cff, 0x6495edff, 0xf0e68cff, 0x778899ff, 0xff1493ff, 0xf4a460ff, 0xee82eeff, 0xffd720ff, 0x8b4513ff, 0x4949a0ff, 0x148b8bff,
    0x14ff7fff, 0x556b2fff, 0x0fd9faff, 0x10dc29ff, 0x534081ff, 0x0495cdff, 0xef6ce8ff, 0xbd34daff, 0x247c1bff, 0x0c8e5dff, 0x635b03ff, 0xcb7ed3ff, 0x65adebff, 0x5c1accff,
    0xf2f853ff, 0x11f891ff, 0x7b39aaff, 0x53eb10ff, 0x54137dff, 0x275222ff, 0xf09f5bff, 0x3d0a4fff, 0x22f767ff, 0xd63034ff, 0x9a6980ff, 0xdfb935ff, 0x3793faff, 0x90239dff,
    0xe9ab2fff, 0xaf2ff3ff, 0x057f94ff, 0xb98519ff, 0x388eeaff, 0x028151ff, 0xa55043ff, 0x0de018ff, 0x93ab1cff, 0x95baf0ff, 0x369976ff, 0x18f71fff, 0x4b8987ff, 0x491b9eff,
    0x829dc7ff, 0xbce635ff, 0xcea6dfff, 0x20d4adff, 0x2d74fdff, 0x3c1c0dff, 0x12d6d4ff, 0x48c000ff, 0x2a51e2ff, 0xe3ac12ff, 0xfc42a8ff, 0x2fc827ff, 0x1a30bfff, 0xb740c2ff,
    0x42acf5ff, 0x2fd9deff, 0xfafb71ff, 0x05d1cdff, 0xc471bdff, 0x94436eff, 0xc1f7ecff, 0xce79eeff, 0xbd1ef2ff, 0x93b7e4ff, 0x3214aaff, 0x184d3bff, 0xae4b99ff, 0x7e49d7ff,
    0x4c436eff, 0xfa24ccff, 0xce76beff, 0xa04e0aff, 0x9f945cff, 0xdcde3dff, 0x10c9c5ff, 0x70524dff, 0x0be472ff, 0x8a2cd7ff, 0x6152c2ff, 0xcf72a9ff, 0xe59338ff, 0xeedc2dff,
    0xd8c762ff, 0x3fe65cff, 0xff8c13ff, 0xc715ffff, 0x20b2aaff, 0xdc143cff, 0x6495edff, 0xf0e68cff, 0x778899ff, 0xff1493ff, 0xf4a460ff, 0xee82eeff, 0xffd720ff, 0x8b4513ff,
    0x4949a0ff, 0x148b8bff, 0x14ff7fff, 0x556b2fff, 0x0fd9faff, 0x10dc29ff, 0x534081ff, 0x0495cdff, 0xef6ce8ff, 0xbd34daff, 0x247c1bff, 0x0c8e5dff, 0x635b03ff, 0xcb7ed3ff,
    0x65adebff, 0x5c1accff, 0xf2f853ff, 0x11f891ff, 0x7b39aaff, 0x53eb10ff, 0x54137dff, 0x275222ff, 0xf09f5bff, 0x3d0a4fff, 0x22f767ff, 0xd63034ff, 0x9a6980ff, 0xdfb935ff,
    0x3793faff, 0x90239dff, 0xe9ab2fff, 0xaf2ff3ff, 0x057f94ff, 0xb98519ff, 0x388eeaff, 0x028151ff, 0xa55043ff, 0x0de018ff, 0x93ab1cff, 0x95baf0ff, 0x369976ff, 0x18f71fff,
    0x4b8987ff, 0x491b9eff, 0x829dc7ff, 0xbce635ff, 0xcea6dfff, 0x20d4adff, 0x2d74fdff, 0x3c1c0dff, 0x12d6d4ff, 0x48c000ff, 0x2a51e2ff, 0xe3ac12ff, 0xfc42a8ff, 0x2fc827ff,
    0x1a30bfff, 0xb740c2ff, 0x42acf5ff, 0x2fd9deff, 0xfafb71ff, 0x05d1cdff, 0xc471bdff, 0x94436eff, 0xc1f7ecff, 0xce79eeff, 0xbd1ef2ff, 0x93b7e4ff, 0x3214aaff, 0x184d3bff,
    0xae4b99ff, 0x7e49d7ff, 0x4c436eff, 0xfa24ccff, 0xce76beff, 0xa04e0aff, 0x9f945cff, 0xdcde3dff, 0x10c9c5ff, 0x70524dff, 0x0be472ff, 0x8a2cd7ff, 0x6152c2ff, 0xcf72a9ff,
    0xe59338ff, 0xeedc2dff, 0xd8c762ff, 0x3fe65cff, 0xff8c13ff, 0xc715ffff, 0x20b2aaff, 0xdc143cff, 0x6495edff, 0xf0e68cff, 0x778899ff, 0xff1493ff, 0xf4a460ff, 0xee82eeff,
    0xffd720ff, 0x8b4513ff, 0x4949a0ff, 0x148b8bff, 0x14ff7fff, 0x556b2fff, 0x0fd9faff, 0x10dc29ff, 0x534081ff, 0x0495cdff, 0xef6ce8ff, 0xbd34daff, 0x247c1bff, 0x0c8e5dff,
    0x635b03ff, 0xcb7ed3ff, 0x65adebff, 0x5c1accff, 0xf2f853ff, 0x11f891ff, 0x7b39aaff, 0x53eb10ff, 0x54137dff, 0x275222ff, 0xf09f5bff, 0x3d0a4fff, 0x22f767ff, 0xd63034ff,
    0x9a6980ff, 0xdfb935ff, 0x3793faff, 0x90239dff, 0xe9ab2fff, 0xaf2ff3ff, 0x057f94ff, 0xb98519ff, 0x388eeaff, 0x028151ff, 0xa55043ff, 0x0de018ff, 0x93ab1cff, 0x95baf0ff,
    0x369976ff, 0x18f71fff, 0x4b8987ff, 0x491b9eff, 0x829dc7ff, 0xbce635ff, 0xcea6dfff, 0x20d4adff, 0x2d74fdff, 0x3c1c0dff, 0x12d6d4ff, 0x48c000ff, 0x2a51e2ff, 0xe3ac12ff,
    0xfc42a8ff, 0x2fc827ff, 0x1a30bfff, 0xb740c2ff, 0x42acf5ff, 0x2fd9deff, 0xfafb71ff, 0x05d1cdff, 0xc471bdff, 0x94436eff, 0xc1f7ecff, 0xce79eeff, 0xbd1ef2ff, 0x93b7e4ff,
    0x3214aaff, 0x184d3bff, 0xae4b99ff, 0x7e49d7ff, 0x4c436eff, 0xfa24ccff, 0xce76beff, 0xa04e0aff, 0x9f945cff, 0xdcde3dff, 0x10c9c5ff, 0x70524dff, 0x0be472ff, 0x8a2cd7ff,
    0x6152c2ff, 0xcf72a9ff, 0xe59338ff, 0xeedc2dff, 0xd8c762ff, 0x3fe65cff,
};

IDirect3DDevice9* GameGetCurrentD3DDevice()
{
    return *(IDirect3DDevice9**)0xc97c28;
}

void __stdcall GameBuildAimUpVector(const CVector* direction, CVector* up)
{
    const double angle = atan2((double)direction->x, (double)direction->y) - g_aimVectorHalfPi;
    const double sinAngle = sin(angle);
    const double cosAngle = cos(angle);
    up->x = (float)(direction->y * g_objectScaleLowerBound - cosAngle * direction->z);
    up->y = (float)(sinAngle * direction->z - direction->x * g_objectScaleLowerBound);
    up->z = (float)(cosAngle * direction->x - sinAngle * direction->y);
}

float __cdecl GameNormalizeAngle(float angle)
{
    double normalized = angle;
    if (normalized > g_angleUpperBound)
        normalized -= g_anglePeriod;
    if (normalized < g_angleLowerBound)
        normalized += g_anglePeriod;
    return (float)normalized;
}

void GameTransformPoint(CVector* out, const CMatrix* matrix, const CVector* delta)
{
    out->x = ((matrix->at.x * delta->z + matrix->up.x * delta->y) + matrix->right.x * delta->x) + matrix->position.x;
    out->y = ((matrix->at.y * delta->z + matrix->up.y * delta->y) + matrix->right.y * delta->x) + matrix->position.y;
    out->z = ((matrix->at.z * delta->z + matrix->up.z * delta->y) + matrix->right.z * delta->x) + matrix->position.z;
}

float FloatOffset(float first, float second)
{
    if (first >= second)
        return first - second;
    return second - first;
}

// GTA SA virtual addresses: USA 7EB7C0; all other version values use 7EB800.

void __cdecl GameRotateRwQuaternion(void* quaternion, int axis, float angle, int combine)
{
    const CVector* direction = &g_rwRotationAxes[axis];
    DWORD target = g_gameVersion == 1 ? 0x7eb7c0 : 0x7eb800;
    // Native cdecl GTA bridge keeps the four argument words and EDX call target.
    typedef void(__cdecl * BackendFn)(void*, void*, float, DWORD);
    reinterpret_cast<BackendFn>(target)(quaternion, (void*)direction, angle, (DWORD)combine);
}

// GTA SA virtual addresses: USA 7EBA80; all other version values use 7EBAC0.

void __cdecl GameQueryRwQuaternionAngle(const void* quaternion, CVector* axis, float* angle)
{
    DWORD target = g_gameVersion == 1 ? 0x7eba80 : 0x7ebac0;
    typedef void(__cdecl * BackendFn)(void*, void*, void*);
    reinterpret_cast<BackendFn>(target)((void*)quaternion, (void*)axis, (void*)angle);
}

// GTA SA virtual addresses: USA 7F1920; all other version values use 7F1960.

void __cdecl GameOrthoNormalizeRwMatrix(CMatrix* out, const CMatrix* matrix)
{
    DWORD target = g_gameVersion == 1 ? 0x7f1920 : 0x7f1960;
    typedef void(__cdecl * BackendFn)(void*, void*);
    reinterpret_cast<BackendFn>(target)((void*)out, (void*)matrix);
}

// GTA SA virtual addresses: USA 7F22C0; all other version values use 7F2300.

void __cdecl GameScaleRwMatrix(CMatrix* matrix, const CVector* scale)
{
    DWORD target = g_gameVersion == 1 ? 0x7f22c0 : 0x7f2300;
    typedef void(__cdecl * BackendFn)(void*, void*, DWORD);
    reinterpret_cast<BackendFn>(target)((void*)matrix, (void*)scale, 1);
}

// Raw register-preserving native ABI; shared fields are existing arena views.
// Input +1000, output +1004, target +1008 (native RVAs 2ABE18/1C/20).

__declspec(naked) void GameInvertRwMatrix(CMatrix* out, const CMatrix* matrix)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        mov eax,g_gameVersion
        mov ecx,dword ptr [ebp + 0xc]
        mov edx,dword ptr [ebp + 0x8]
        dec eax
        neg eax
        sbb eax,eax
        push ebx
        and eax,0x40
        push esi
        add eax,0x7f2070
        push edi
        mov dword ptr [g_entityCollisionScratch + 0x1008],eax
        mov dword ptr [g_entityCollisionScratch + 0x1000],ecx
        mov dword ptr [g_entityCollisionScratch + 0x1004],edx
        pushad
        push dword ptr [g_entityCollisionScratch + 0x1000]
        push dword ptr [g_entityCollisionScratch + 0x1004]
        mov edx,dword ptr [g_entityCollisionScratch + 0x1008]
        call edx
        pop edx
        pop edx
        popad
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
    // clang-format on
}

float GameHeadingToRadians(float heading)
{
    if (heading > g_anglePeriod || heading < g_objectScaleLowerBound)
        return g_objectScaleLowerBound;
    if (heading > g_angleUpperBound)
        return (float)(-((double)g_headingPi - ((double)heading - g_angleUpperBound) * g_headingPi * g_headingInverseHalfTurn));
    return (float)((double)heading * g_headingPi * g_headingInverseHalfTurn);
}

// Native unbounded axis lookup; target publication occurs before the call.
// GTA SA virtual addresses: USA 0x007F1FD0, fallback 0x007F2010.

void GameRotateRwMatrixOnAxis(CMatrix* matrix, int axis, float angle)
{
    const CVector* direction = &g_rwRotationAxes[axis];
    g_rwAxisRotateBackend = (GameRwAxisRotateBackend)(g_gameVersion == 1 ? 0x7f1fd0 : 0x7f2010);
    // Native reloads the published target into saved EBX after pushing arguments.
    typedef void(__cdecl * BackendFn)(void*, void*, float, DWORD);
    reinterpret_cast<BackendFn>(g_rwAxisRotateBackend)((void*)matrix, (void*)direction, angle, 1);
}

// GTA SA virtual address: 0x007F1200; every non-USA version uses +0x40.

void* GameRwForAllFrameObjects(void* frame, GameRwObjectCallback callback, void* data)
{
    DWORD target = g_gameVersion == 1 ? 0x7f1200 : 0x7f1240;
    void* result;
    // clang-format off
    __asm {
        push data
        push callback
        push frame
        mov eax,target
        call eax
        mov result,eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// GTA SA virtual address: 0x007F05A0; every non-USA version uses +0x40.

void GameRwDestroyFrame(void* frame)
{
    DWORD target = g_gameVersion == 1 ? 0x7f05a0 : 0x7f05e0;
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(target)(frame);
}

// GTA SA virtual address: 0x00749DC0; every non-USA version uses +0x50.

void GameRwDestroyAtomic(void* atomic)
{
    DWORD target = g_gameVersion == 1 ? 0x749dc0 : 0x749e10;
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(target)(atomic);
}

// GTA SA virtual address: 0x007EE340; every non-USA version uses +0x40.

void GameRwClearCamera(void* camera, const void* color, DWORD flags)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee340 : 0x7ee380;
    typedef void(__cdecl * BackendFn)(void*, void*, DWORD);
    reinterpret_cast<BackendFn>(target)(camera, (void*)color, flags);
}

// GTA SA virtual address: 0x007EE190; every non-USA version uses +0x40.

void GameRwBeginCameraUpdate(void* camera)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee190 : 0x7ee1d0;
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(target)(camera);
}

// GTA SA virtual address: 0x007EE180; every non-USA version uses +0x40.

void GameRwEndCameraUpdate(void* camera)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee180 : 0x7ee1c0;
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(target)(camera);
}

// GTA SA virtual address: 0x00749B20; every non-USA version uses +0x50.

void GameRwRenderClump(void* clump)
{
    DWORD target = g_gameVersion == 1 ? 0x749b20 : 0x749b70;
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(target)(clump);
}

// GTA SA virtual address: 0x0074A310; every non-USA version uses +0x50.

BOOL GameRwDestroyClump(void* clump)
{
    int result = 0;
    DWORD target = g_gameVersion == 1 ? 0x74a310 : 0x74a360;
    typedef DWORD(__cdecl * BackendFn)(void*);
    result = (int)reinterpret_cast<BackendFn>(target)(clump);
    return result;
}

// Native object tag must be1 before the raw +48 field is read.
// B5E30 establishes this field as the atomic render callback; keep raw view.

void* GameRwQueryAtomic48(const void* object)
{
    const BYTE* bytes = (const BYTE*)object;
    return bytes && *bytes == 1 ? *(void* const*)(bytes + 0x48) : 0;
}

// Nullable raw +34 read; no full backend object layout is inferred.

void* __stdcall GameRwReadField34(const void* object)
{
    void* result = 0;
    if (object)
    {
        // Native RenderWare memory adapter; the backend slot is still opaque.
        // clang-format off
        __asm {
            mov eax,object
            mov edx,0x34
            lea esi,[edx+eax]
            mov eax,[esi]
            mov result,eax
        }
        // clang-format on
        return result;
    }
    return 0;
}

// Each entry snapshots GTA world slot C17038 once, and tests only that world.
// GTA SA virtual backend: 0x00750F20; non-USA fallback +0x50.

void GameRwWorldAddCamera(void* camera)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        DWORD target = g_gameVersion == 1 ? 0x750f20 : 0x750f70;
        typedef void(__cdecl * BackendFn)(void*, void*);
        reinterpret_cast<BackendFn>(target)((void*)world, camera);
    }
}

// GTA SA virtual backend: 0x00751910; non-USA fallback +0x50.

void GameRwWorldAddLight(void* light)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        DWORD target = g_gameVersion == 1 ? 0x751910 : 0x751960;
        typedef void(__cdecl * BackendFn)(void*, void*);
        reinterpret_cast<BackendFn>(target)((void*)world, light);
    }
}

// GTA SA virtual backend: 0x00751960; non-USA fallback +0x50.

void GameRwWorldRemoveLight(void* light)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        DWORD target = g_gameVersion == 1 ? 0x751960 : 0x7519b0;
        typedef void(__cdecl * BackendFn)(void*, void*);
        reinterpret_cast<BackendFn>(target)((void*)world, light);
    }
}

// GTA SA virtual address: 0x007328C0, static visibility camera setter.

void GameRwSetVisibilityCamera(void* camera)
{
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(0x7328c0)(camera);
}
// GTA SA virtual address: 0x004D34F0; full native on-screen word is forwarded.

void GameRwUpdateClumpAnimations(void* clump, float timeStep, DWORD onScreen)
{
    typedef void(__cdecl * BackendFn)(void*, float, DWORD);
    reinterpret_cast<BackendFn>(0x4d34f0)(clump, timeStep, onScreen);
}

// Snapshot frame before atomic destruction; clump path has no frame teardown.

void GameRwDestroyObject(void* object)
{
    if (!object)
        return;
    BYTE type = *(BYTE*)object;
    if (type == 1)
    {
        void* frame = *(void**)((BYTE*)object + 4);
        GameRwDestroyAtomic(object);
        if (frame)
            GameRwDestroyFrame(frame);
    }
    else if (type == 2)
        GameRwDestroyClump(object);
}

// Native callback is cdecl, unchecked, and its return value is ignored.

BOOL __stdcall GameRwRenderAtomic(void* object)
{
    if (!object || *(BYTE*)object != 1)
        return FALSE;
    void* callback = GameRwQueryAtomic48(object);
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(callback)(object);
    return TRUE;
}

// Dispatch opaque backend tags1/2 only; native entry pops its one argument.

void __stdcall GameRwRenderObject(void* object)
{
    if (!object)
        return;
    BYTE type = *(BYTE*)object;
    if (type == 1)
        GameRwRenderAtomic(object);
    else if (type == 2)
        GameRwRenderClump(object);
}

// GTA SA virtual addresses: pool slot B74490, thiscall backend 4442D0.

int __stdcall GamePoolPedGetIndex(void* ped)
{
    int result;
    typedef DWORD(__fastcall * BackendFn)(void*, int, void*);
    result = (int)reinterpret_cast<BackendFn>(0x4442d0)(*(void**)0xb74490, 0, ped);
    return result;
}

int GameGetVehicleSubtype(void* vehicle)
{
    if (!vehicle)
        return 0;
    // GTA SA virtual vtable addresses.
    DWORD vtable = *(DWORD*)vehicle;
    if (vtable == 0x871120)
        return 1;
    if (vtable == 0x8721a0)
        return 4;
    if (vtable == 0x871360)
        return 2;
    if (vtable == 0x871948)
        return 5;
    if (vtable == 0x871680)
        return 3;
    if (vtable == 0x871528)
        return 6;
    return vtable == 0x872370 ? 7 : 0;
}

// GTA SA virtual addresses: pool slot B74494, thiscall backend 4048E0.

void* __stdcall GamePoolVehicleGetAt(int handle)
{
    void* result;
    typedef void*(__fastcall * BackendFn)(void*, int, DWORD);
    result = (void*)reinterpret_cast<BackendFn>(0x4048e0)(*(void**)0xb74494, 0, (DWORD)handle);
    return result;
}

// GTA SA virtual addresses: pool slot B74494, thiscall backend 424160.

DWORD __stdcall GamePoolVehicleGetIndex(void* vehicle)
{
    DWORD result = 0;
    typedef DWORD(__fastcall * BackendFn)(void*, int, void*);
    result = (DWORD) reinterpret_cast<BackendFn>(0x424160)(*(void**)0xb74494, 0, vehicle);
    return result;
}

// GTA SA virtual pool-pointer address: 0x00B74498.

void* GamePoolBuildingGetArray()
{
    void* array;
    // clang-format off
    __asm {
        mov eax,0xb74498
        mov edx,[eax]
        mov eax,[edx]
        mov array,eax
    }
    // clang-format on
    return array;
}

// GTA SA virtual pool-pointer address: 0x00B744A0.

void* GamePoolDummyGetArray()
{
    void* array;
    // clang-format off
    __asm {
        mov eax,0xb744a0
        mov edx,[eax]
        mov eax,[edx]
        mov array,eax
    }
    // clang-format on
    return array;
}

// GTA SA virtual pool-pointer address: 0x00B7449C.

void* GamePoolObjectGetArray()
{
    void* array;
    // clang-format off
    __asm {
        mov eax,0xb7449c
        mov edx,[eax]
        mov eax,[edx]
        mov array,eax
    }
    // clang-format on
    return array;
}

// Shared scratch views only; no independent global storage is introduced.
// RVAs 2ABE40, 2ABE48 and 2ABE4C.
#define SCENE_SOURCE_RASTER (*(void**)(g_entityCollisionScratch + 0x1028))
#define SCENE_COLOR_RASTER (*(void**)(g_entityCollisionScratch + 0x1030))
#define SCENE_DEPTH_RASTER (*(void**)(g_entityCollisionScratch + 0x1034))

DWORD __stdcall GameTestCameraSphere(const CVector* centre, float radius)
{
    DWORD sphere[4];
    memcpy(sphere, centre, 12);
    memcpy(sphere + 3, &radius, 4);
    // GTA SA virtual address: current RenderWare camera pointer.
    void* camera = *(void**)0xc1703c;
    if (!camera)
        return 0;
    DWORD target = g_gameVersion == 1 ? 0x7ee2d0 : 0x7ee310;
    return ((DWORD(__cdecl*)(void*, const void*))target)(camera, sphere);
}

// CRT helper consumes and returns ST0, not a C stack argument.

extern "C" void __cdecl _CIasin();

void __stdcall GameWorldAdd(void* entity)
{
    // GTA SA cdecl backend, one caller-popped pointer.
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(0x563220)(entity);
}

void __stdcall GameWorldRemove(void* entity)
{
    // GTA SA cdecl backend, one caller-popped pointer.
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(0x563280)(entity);
}

void* __stdcall GamePoolObjectGetAt(int handle)
{
    void* result;
    // GTA SA object pool B7449C and lookup465040, native thiscall bridge.
    typedef void*(__fastcall * BackendFn)(void*, int, DWORD);
    result = (void*)reinterpret_cast<BackendFn>(0x465040)(*(void**)0xb7449c, 0, (DWORD)handle);
    return result;
}

// VC7 cannot express a free-function __thiscall pointer. These thin native
// adapters set ECX and keep the backend callee-pop and raw AL return intact.

// GTA SA virtual address: 0x0073FB10.

__declspec(naked) bool __stdcall GameWeaponFireInstantHit(void* weapon, void* shooter, const CVector* origin, const CVector* muzzle, void* victim, const CVector* target,
                                                          const CVector* driveBy, DWORD crossHair, DWORD effects)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push dword ptr [ebp + 0x28]
        push dword ptr [ebp + 0x24]
        push dword ptr [ebp + 0x20]
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        mov ecx,dword ptr [ebp + 0x8]
        mov edx,0x73fb10
        call edx
        pop ebp
        ret 0x24
    }
    // clang-format on
}

// GTA SA virtual address: 0x0073AAC0.

__declspec(naked) bool __stdcall GameWeaponFireSniper(void* weapon, void* shooter)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push 0x0
        push 0x0
        push dword ptr [ebp + 0xc]
        mov ecx,dword ptr [ebp + 0x8]
        mov edx,0x73aac0
        call edx
        pop ebp
        ret 0x8
    }
    // clang-format on
}

void PlayerColors::Initialize()
{
    memcpy(g_playerColors, g_playerDefaultColors, sizeof(g_playerColors));
}

void __stdcall PlayerColors::Set(DWORD index, DWORD color)
{
    if (index < sizeof(g_playerColors))
        g_playerColors[index] = color;
}

DWORD __stdcall PlayerColors::Get(DWORD index)
{
    if (index == 1004)
        return 0x89a4c440;
    if (index == 1005)
        return 0xaa0000ff;
    if (index == 1006)
        return 0xe2c063ff;
    if (index < sizeof(g_playerColors))
        return g_playerColors[index];
    return index;
}

void* GameRwCreateLight(int lightType)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x752110 : 0x752160;
    typedef void*(__cdecl * BackendFn)(DWORD);
    result = (void*)reinterpret_cast<BackendFn>(target)((DWORD)lightType);
    return result;
}

void GameRwSetLightColor(void* light, const float* rgba)
{
    DWORD target = g_gameVersion == 1 ? 0x751a90 : 0x751ae0;
    typedef void(__cdecl * BackendFn)(void*, void*);
    reinterpret_cast<BackendFn>(target)(light, (void*)rgba);
}

void* GameRwCreateRaster(int width, int height, int depth, int flags)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7fb230 : 0x7fb270;
    typedef void*(__cdecl * BackendFn)(DWORD, DWORD, DWORD, DWORD);
    result = (void*)reinterpret_cast<BackendFn>(target)((DWORD)width, (DWORD)height, (DWORD)depth, (DWORD)flags);
    return result;
}

void* GameRwCreateCamera()
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7ee4f0 : 0x7ee530;
    typedef void*(__cdecl * BackendFn)(void);
    result = (void*)reinterpret_cast<BackendFn>(target)();
    return result;
}

void* GameRwCreateFrame()
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7f0410 : 0x7f0450;
    typedef void*(__cdecl * BackendFn)(void);
    result = (void*)reinterpret_cast<BackendFn>(target)();
    return result;
}

void GameRwTranslateFrame(void* frame, const CVector* position, int combine)
{
    DWORD target = g_gameVersion == 1 ? 0x7f0e30 : 0x7f0e70;
    typedef void(__cdecl * BackendFn)(void*, void*, DWORD);
    reinterpret_cast<BackendFn>(target)(frame, (void*)position, (DWORD)combine);
}

void GameRwRotateFrame(void* frame, int axis, float angle)
{
    const CVector* direction = g_rwPreviewAxes + axis;
    DWORD target = g_gameVersion == 1 ? 0x7f1010 : 0x7f1050;
    typedef void(__cdecl * BackendFn)(void*, void*, float, DWORD);
    reinterpret_cast<BackendFn>(target)(frame, (void*)direction, angle, 1);
}

void GameRwSetCameraRasters(void* camera, void* color, void* depth)
{
    // clang-format off
    __asm {
        mov ebx,camera
        mov edx,color
        mov [ebx+0x60],edx
        mov edx,depth
        mov [ebx+0x64],edx
    }
    // clang-format on
}

void GameRwSetObjectFrame(void* object, void* frame)
{
    DWORD target = g_gameVersion == 1 ? 0x804ef0 : 0x804f30;
    typedef void(__cdecl * BackendFn)(void*, void*);
    reinterpret_cast<BackendFn>(target)(object, frame);
}

void GameRwSetClipDistances(void* camera, float farClip, float nearClip)
{
    DWORD farAddress, nearAddress;
    if (g_gameVersion == 1)
    {
        farAddress = 0x7ee2a0;
        nearAddress = 0x7ee1d0;
    }
    else
    {
        farAddress = 0x7ee2e0;
        nearAddress = 0x7ee210;
    }
    // clang-format off
    __asm {
        push farClip
        push camera
        mov edx,farAddress
        call edx
        pop edx
        pop edx
        push nearClip
        push camera
        mov edx,nearAddress
        call edx
        pop edx
        pop edx
    }
    // clang-format on
}

void GameRwSetViewWindow(void* camera, const float* window)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee410 : 0x7ee450;
    typedef void(__cdecl * BackendFn)(void*, void*);
    reinterpret_cast<BackendFn>(target)(camera, (void*)window);
}

void GameRwSetProjection(void* camera, int projection)
{
    DWORD target = g_gameVersion == 1 ? 0x7ee3a0 : 0x7ee3e0;
    typedef void(__cdecl * BackendFn)(void*, DWORD);
    reinterpret_cast<BackendFn>(target)(camera, (DWORD)projection);
}

void* GameRwCreateTexture(void* raster)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7f37c0 : 0x7f3800;
    typedef void*(__cdecl * BackendFn)(void*);
    result = (void*)reinterpret_cast<BackendFn>(target)(raster);
    return result;
}

BOOL GameLoadTextureDictionary(const char* name, const char* filename, BYTE fromSamp)
{
    char directory[65], path[129];
    if (fromSamp)
        strncpy_s(directory, "SAMP\\", _TRUNCATE);
    else
        strncpy_s(directory, "models\\txd", _TRUNCATE);
    int index = GameTxdFind(name);
    if (index != -1)
        return TRUE;
    index = GameTxdAdd(name);
    snprintf(path, sizeof(path), "%s\\%s.txd", directory, filename);
    if (GameFileExists(path))
    {
        GameTxdLoad(index, path);
        GameTxdAddRef(index);
        return TRUE;
    }
    return FALSE;
}

void* GameLoadDictionaryTexture(const char* dictionary, const char* name)
{
    int index = GameTxdFind(dictionary);
    if (index == -1)
        return 0;
    GameTxdPush();
    GameTxdSetCurrent(index);
    void* texture = GameTxdReadTexture(name);
    GameTxdPop();
    return texture;
}

int GameTxdFind(const char* name)
{
    int result;
    // Native GTA adapter: preserve the EDX call target and caller cleanup.
    typedef DWORD(__cdecl * BackendFn)(void*);
    result = (int)reinterpret_cast<BackendFn>(0x731850)((void*)name);
    return result;
}

void GameTxdPush()
{
    typedef void(__cdecl * BackendFn)(void);
    reinterpret_cast<BackendFn>(0x7316a0)();
}

void GameTxdPop()
{
    typedef void(__cdecl * BackendFn)(void);
    reinterpret_cast<BackendFn>(0x7316b0)();
}

void GameTxdSetCurrent(int index)
{
    typedef void(__cdecl * BackendFn)(DWORD);
    reinterpret_cast<BackendFn>(0x7319c0)((DWORD)index);
}

void* GameTxdReadTexture(const char* name)
{
    // Native constructs a one-pointer CSprite2d on the stack; this is an out-object, not the EAX result.
    void* texture = 0;
    // clang-format off
    __asm push name
    __asm lea ecx,texture
    __asm mov edx,0x727270
    __asm call edx
        // clang-format on
        return texture;
}

// Texture dictionary reference/slot adapters. Only the native -1 gates are
// applied; other indices pass through unchanged to their GTA backends.

void GameTxdAddRef(int index)
{
    typedef void(__cdecl * BackendFn)(DWORD);
    reinterpret_cast<BackendFn>(0x731a00)((DWORD)index);
}

// GTA SA virtual addresses: backend74BDD0/+50; initialization flag C97B20.
// Callback addresses are opaque GTA code pointers; no invented callable types.

int GameRwRegisterClumpPlugin(DWORD pluginId)
{
    DWORD target = g_gameVersion == 1 ? 0x74bdd0 : 0x74be20;
    *(DWORD*)0xc97b20 = 0;
    int result = ((int(__cdecl*)(DWORD, DWORD, DWORD, DWORD, DWORD))target)(0, pluginId, 0x41b1a0, 0x41b1c0, 0x41b1b0);
    *(DWORD*)0xc97b20 = 1;
    return result;
}

// GTA SA virtual addresses: backend74BE70/+50, callbacks41B2F0/41B300.
// Native forces the flag back to1, not to its previous value, even on failure.

int GameRwRegisterClumpPluginStream(DWORD pluginId, DWORD readCallback)
{
    DWORD target = g_gameVersion == 1 ? 0x74be70 : 0x74bec0;
    *(DWORD*)0xc97b20 = 0;
    int result = ((int(__cdecl*)(DWORD, DWORD, DWORD, DWORD))target)(pluginId, readCallback, 0x41b2f0, 0x41b300);
    *(DWORD*)0xc97b20 = 1;
    return result;
}

void* __stdcall GameGetModelInfo(int model)
{
    if (g_gameUseCustomModelInfo)
        return g_gameModelInfoTable[model];
    if (model >= 0 && model <= 20000)
        return ((void**)0xa9b0c8)[model];
    return 0;
}

void* __stdcall GameFindLocalPed()
{
    return *(void**)0xb7cd98;
}

void __stdcall GameAssignPlayerPed(BYTE player, void* ped)
{
    g_gamePlayerPeds[player] = ped;
    memset(g_gamePlayerControllerState[player], 0, 16);
}
