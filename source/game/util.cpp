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

__declspec(naked) DWORD GameRwInvokeEngineSlot24(DWORD first, DWORD second)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push ebx
        push dword ptr [ebp+0xc]
        push dword ptr [ebp+8]
        mov ebx,0xc97b24
        mov eax,dword ptr [ebx]
        call dword ptr [eax+0x24]
        add esp,8
        pop ebx
        pop ebp
        ret
    }
    // clang-format on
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

// Shared fields are views into the existing native backing span, not new globals.
// GTA SA virtual addresses: USA 7F2720; all other version values use 7F2760.

void __cdecl GameQueryRwMatrixAngle(const CMatrix* matrix, int axis, float* angle)
{
    CVector* queryAxis = (CVector*)(g_entityCollisionScratch + 0x101c);
    *queryAxis = g_rwRotationAxes[axis];
    DWORD target = g_gameVersion == 1 ? 0x7f2720 : 0x7f2760;
    typedef void(__cdecl * BackendFn)(const CMatrix*, CVector*, float*, CVector*);
    reinterpret_cast<BackendFn>(target)(matrix, queryAxis, &g_rwQueryAngle, (CVector*)(g_entityCollisionScratch + 0x1010));
    *angle = g_rwQueryAngle;
}

// GTA SA virtual addresses: USA 7EBA80; all other version values use 7EBAC0.

void __cdecl GameQueryRwQuaternionAngle(const void* quaternion, CVector* axis, float* angle)
{
    DWORD target = g_gameVersion == 1 ? 0x7eba80 : 0x7ebac0;
    typedef void(__cdecl * BackendFn)(void*, void*, void*);
    reinterpret_cast<BackendFn>(target)((void*)quaternion, (void*)axis, (void*)angle);
}

// GTA SA virtual addresses: USA 7F1FD0; all other version values use 7F2010.

void __cdecl GameRotateRwMatrix(CMatrix* matrix, const CVector* axis, float angle)
{
    const CVector* direction = axis;
    DWORD target = g_gameVersion == 1 ? 0x7f1fd0 : 0x7f2010;
    // Native captures the axis before reusing its argument home for the target.
    typedef void(__cdecl * BackendFn)(void*, void*, float, DWORD);
    reinterpret_cast<BackendFn>(target)((void*)matrix, (void*)direction, angle, 1);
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

// GTA SA virtual address: 0x0059C910, ECX receives the vector.

void GameNormalizeVector(CVector* vector)
{
    typedef void(__fastcall * BackendFn)(void*, int);
    reinterpret_cast<BackendFn>(0x59c910)((void*)vector, 0);
}
// GTA SA virtual address: 0x0059C730, cdecl out/left/right, returns out in EAX.

CVector* GameVectorCrossProduct(CVector* out, const CVector* left, const CVector* right)
{
    return ((CVector * (__cdecl*)(CVector*, const CVector*, const CVector*))0x59c730)(out, left, right);
}
// GTA SA virtual address: 0x0059C810, cdecl out/vector/matrix.

CVector* GameTransformVectorByTranspose(CVector* out, const CVector* vector, const CMatrix* matrix)
{
    return ((CVector * (__cdecl*)(CVector*, const CVector*, const CMatrix*))0x59c810)(out, vector, matrix);
}

// Backend quaternion layout is deliberately opaque, as in the other RW adapters.
// GTA SA virtual addresses: USA 0x007EB5C0; all other values use 0x007EB600.

void GameRwQuaternionFromMatrix(void* quaternion, const CMatrix* matrix)
{
    DWORD target = g_gameVersion == 1 ? 0x7eb5c0 : 0x7eb600;
    typedef void(__cdecl * BackendFn)(void*, void*);
    reinterpret_cast<BackendFn>(target)(quaternion, (void*)matrix);
}

// GTA SA virtual address: 0x007EDDC0, fixed vector transform (no translation).

CVector* GameTransformRwVector(CVector* out, const CVector* vector, const CMatrix* matrix)
{
    return ((CVector * (__cdecl*)(CVector*, const CVector*, const CMatrix*))0x7eddc0)(out, vector, matrix);
}

// The version-2 switch is sticky: other versions do not reset this pointer.
// GTA SA virtual addresses: initial 0x007EDD90, version-2 target 0x007EDDD0.

CVector* GameTransformRwPoint(CVector* out, const CVector* point, const CMatrix* matrix)
{
    if (g_gameVersion == 2)
        g_rwPointTransformBackend = (GameRwPointTransformBackend)0x7eddd0;
    return g_rwPointTransformBackend(out, point, 1, matrix);
}

// Raw register-preserving native ABI; shared fields are existing arena views.
// Input +1000, output +1004, target +1008 (native RVAs 2ABE18/1C/20).

__declspec(naked) void GameRepeatRwMatrixInvert()
{
    // clang-format off
    __asm {
        push ebx
        push esi
        push edi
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
        ret
    }
    // clang-format on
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

// GTA SA virtual address: 0x007498E0 (fixed).

int GameRwCountClumpAtomics(void* clump)
{
    int result = 0;
    typedef DWORD(__cdecl * BackendFn)(void*);
    result = (int)reinterpret_cast<BackendFn>(0x7498e0)(clump);
    return result;
}

// GTA SA virtual address: 0x00749B70 (fixed).

void* GameRwForAllAtomics(void* clump, GameRwObjectCallback callback, void* data)
{
    void* result = 0;
    DWORD target = 0x749b70;
    // clang-format off
    __asm {
        push data
        push callback
        push clump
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

// GTA SA virtual address: 0x007F3820; every non-USA version uses +0x40.

void GameRwDestroyTexture(void* texture)
{
    DWORD target = g_gameVersion == 1 ? 0x7f3820 : 0x7f3860;
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(target)(texture);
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

// GTA SA virtual address: 0x007FB020; every non-USA version uses +0x40.

void GameRwDestroyRaster(void* raster)
{
    DWORD target = g_gameVersion == 1 ? 0x7fb020 : 0x7fb060;
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(target)(raster);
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

// GTA SA virtual address: 0x0074A4F0; every non-USA version uses +0x50.

void GameRwAddClumpLight(void* clump, void* light)
{
    DWORD target = g_gameVersion == 1 ? 0x74a4f0 : 0x74a540;
    void* result;
    // Native captures the backend return word but does not expose it.
    typedef void*(__cdecl * BackendFn)(void*, void*);
    result = (void*)reinterpret_cast<BackendFn>(target)(clump, light);
}

// GTA SA virtual address: 0x00751A70 (fixed).

void GameRwSetLightRadius(void* light, float radius)
{
    DWORD target = 0x751a70;
    typedef void(__cdecl * BackendFn)(void*, float);
    reinterpret_cast<BackendFn>(target)(light, radius);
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

// GTA SA virtual backend: 0x00751300 (fixed for every version).

void GameRwWorldAddClump(void* clump)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        typedef void(__cdecl * BackendFn)(void*, void*);
        reinterpret_cast<BackendFn>(0x751300)((void*)world, clump);
    }
}

// GTA SA virtual backend: 0x00751460 (fixed for every version).

void GameRwWorldRemoveClump(void* clump)
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        typedef void(__cdecl * BackendFn)(void*, void*);
        reinterpret_cast<BackendFn>(0x751460)((void*)world, clump);
    }
}

// GTA SA virtual backend: 0x0074F570 (fixed for every version).

void GameRwWorldRender()
{
    void* world = *(void**)0xc17038;
    if (world)
    {
        typedef void(__cdecl * BackendFn)(void*);
        reinterpret_cast<BackendFn>(0x74f570)((void*)world);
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

// GTA SA virtual address: 0x00749F70, fixed even for non-USA version values.

void* GameRwCloneClump(void* clump)
{
    void* result = 0;
    if (!clump)
        return 0;
    typedef void*(__cdecl * BackendFn)(void*);
    result = (void*)reinterpret_cast<BackendFn>(0x749f70)(clump);
    return result;
}

// Raw return ABI: stack cleanup POPs intentionally overwrite backend EAX.
// GTA SA engine slot C97B24, entry+20; slot purpose remains unresolved.
// Two raw words are passed, and the final popped second word is returned.

__declspec(naked) DWORD GameRwInvokeEngineSlot20(DWORD first, DWORD second)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        mov edx,0xc97b24
        mov eax,dword ptr [edx]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [eax + 0x20]
        pop eax
        pop eax
        pop ebp
        ret
    }
    // clang-format on
}

// GTA SA virtual address74C800. Return input word, not backend result.

__declspec(naked) void* GameRwUnlockGeometry(void* geometry)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push dword ptr [ebp + 0x8]
        mov eax,0x74c800
        call eax
        pop eax
        pop ebp
        ret
    }
    // clang-format on
}

// GTA SA virtual address74C7D0. Pass lock maskFFF, then return that word.

__declspec(naked) DWORD GameRwLockGeometry(void* geometry)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push 0xfff
        push dword ptr [ebp + 0x8]
        mov eax,0x74c7d0
        call eax
        pop eax
        pop eax
        pop ebp
        ret
    }
    // clang-format on
}

// GTA SA virtual address: 0x007328C0, static visibility camera setter.

void GameRwSetVisibilityCamera(void* camera)
{
    typedef void(__cdecl * BackendFn)(void*);
    reinterpret_cast<BackendFn>(0x7328c0)(camera);
}
// GTA SA virtual addresses: hierarchy lookup734A40, matrix update7C51D0.
// No additional null hierarchy guard is native.

void GameRwUpdateClumpHierarchy(void* clump)
{
    // clang-format off
    __asm {
        push clump
        mov edx,0x734a40
        call edx
        pop edx
        push eax
        mov edx,0x7c51d0
        call edx
        pop edx
    }
    // clang-format on
}
// GTA SA virtual address: 0x004D34F0; full native on-screen word is forwarded.

void GameRwUpdateClumpAnimations(void* clump, float timeStep, DWORD onScreen)
{
    typedef void(__cdecl * BackendFn)(void*, float, DWORD);
    reinterpret_cast<BackendFn>(0x4d34f0)(clump, timeStep, onScreen);
}

// Return the address at +7C, not the pointer stored there; tag1 only.

void* GameRwQueryAtomic7c(void* object)
{
    BYTE* bytes = (BYTE*)object;
    return bytes && *bytes == 1 ? bytes + 0x7c : 0;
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

// Native scans exactly 3100 records of 412 bytes, independent of pool metadata.
// Preserve the signed model-word comparison and the 863C40 vtable exclusion.
// GTA SA virtual address: object-pool pointer B7449C.

bool GamePoolHasObjectModel(int model)
{
    DWORD address = (DWORD) * *(void***)0xb7449c;
    for (DWORD index = 0; index < 3100; ++index, address += 0x19c)
    {
        if (address && *(DWORD*)address && *(DWORD*)address != 0x863c40 && *(short*)(address + 0x22) == model)
            return true;
    }
    return false;
}

// GTA SA virtual addresses: scan A9C068 inclusive through AAE948 exclusive.
// Exactly 19000 DWORD slots; do not use the relocated/custom SA-MP bank here.

int GameCountEmptyBackendModelSlots()
{
    int count = 0;
    for (DWORD* slot = (DWORD*)0xa9c068; slot != (DWORD*)0xaae948; ++slot)
    {
        if (*slot == 0)
            ++count;
    }
    return count;
}

// Shared scratch views only; no independent global storage is introduced.
// RVAs 2ABE40, 2ABE48 and 2ABE4C.
#define SCENE_SOURCE_RASTER (*(void**)(g_entityCollisionScratch + 0x1028))
#define SCENE_COLOR_RASTER (*(void**)(g_entityCollisionScratch + 0x1030))
#define SCENE_DEPTH_RASTER (*(void**)(g_entityCollisionScratch + 0x1034))

// Allocate only when both raster slots are null. A partial success is retained.
// GTA SA virtual addresses: source raster slot C402D8; RwRasterCreate 7FB230.

void GameCreateSceneRasters()
{
    if (SCENE_COLOR_RASTER || SCENE_DEPTH_RASTER)
        return;
    SCENE_SOURCE_RASTER = *(void**)0xc402d8;
    BYTE* source = (BYTE*)SCENE_SOURCE_RASTER;
    g_sceneRasterDepthAndWidth[0] = *(int*)(source + 0x14);
    g_rwImageHeight = *(int*)(source + 0x10);
    g_sceneRasterDepthAndWidth[1] = *(int*)(source + 0xc);
    SCENE_COLOR_RASTER = ((void*(__cdecl*)(int, int, int, int))0x7fb230)(2048, 1024, g_sceneRasterDepthAndWidth[0], 5);
    SCENE_DEPTH_RASTER = ((void*(__cdecl*)(int, int, int, int))0x7fb230)(2048, 1024, g_sceneRasterDepthAndWidth[0], 1);
}

// Preserve all PUSHAD registers, camera publication, call order and saved-slot
// reloads. Shared saved slots at RVAs 2ABE50/54 make this path non-reentrant.
// GTA SA virtual address C9BCC0 is written but not restored by the native body.

__declspec(naked) void GameRenderWithSceneRasters()
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push ecx
        push ebx
        push esi
        push edi
        pushad
        call GameCreateSceneRasters
        mov eax,g_rwSceneCameraSlot
        mov eax,dword ptr [eax]
        mov dword ptr [ebp + -0x4],eax
        mov dword ptr ds:[0x00c9bcc0],eax
        mov ebx,dword ptr [ebp + -0x4]
        mov edx,dword ptr [ebx + 0x60]
        mov dword ptr [g_entityCollisionScratch+0x1038],edx
        mov edx,dword ptr [ebx + 0x64]
        mov dword ptr [g_entityCollisionScratch+0x103c],edx
        mov edx,dword ptr [g_entityCollisionScratch+0x1030]
        mov dword ptr [ebx + 0x60],edx
        mov edx,dword ptr [g_entityCollisionScratch+0x1034]
        mov dword ptr [ebx + 0x64],edx
        mov edx,0x734650
        call edx
        mov edx,0x53df40
        call edx
        mov edx,0x732f30
        call edx
        mov ebx,dword ptr [ebp + -0x4]
        mov edx,dword ptr [g_entityCollisionScratch+0x1038]
        mov dword ptr [ebx + 0x60],edx
        mov edx,dword ptr [g_entityCollisionScratch+0x103c]
        mov dword ptr [ebx + 0x64],edx
        popad
        pop edi
        pop esi
        pop ebx
        mov esp,ebp
        pop ebp
        ret
    }
    // clang-format on
}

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

void __stdcall GameRwReplaceField34(void* object, void* replacement)
{
    IUnknown* previous = 0;
    if (object)
    {
        // clang-format off
        __asm {
            mov eax,object
            mov edx,0x34
            lea esi,[edx+eax]
            mov eax,[esi]
            mov previous,eax
        }
        // clang-format on
        if (previous)
        {
            previous->Release();
            // clang-format off
            __asm {
                mov eax,object
                mov edx,0x34
                lea esi,[edx+eax]
                mov eax,replacement
                mov [esi],eax
            }
            // clang-format on
        }
    }
}

void* GameRwDumpAtomicMaterials(void* object, void* data)
{
    BYTE* atomic = (BYTE*)object;
    if (atomic[0] == 1)
    {
        if (*(void**)(atomic + 0x18))
        {
            int count = *(int*)(*(BYTE**)(atomic + 0x18) + 0x24);
            if (g_pChat)
                g_pChat->AddDebugMessage(g_rwMaterialCountText, count);
            for (int i = 0; i < count; ++i)
            {
                BYTE* geometry = *(BYTE**)(atomic + 0x18);
                BYTE* material = (*(BYTE***)(geometry + 0x20))[i];
                if (material)
                {
                    BYTE* texture = *(BYTE**)material;
                    if (texture)
                    {
                        if (g_pChat)
                            g_pChat->AddDebugMessage(g_rwMaterialNameText, i, (char*)texture + 0x10);
                    }
                    else if (g_pChat)
                        g_pChat->AddDebugMessage(g_rwMaterialNullText, i);
                }
            }
        }
    }
    return object;
}

void* __stdcall GameRwDumpObjectFrameMaterials(void* object)
{
    void* frame = *(void**)((BYTE*)object + 4);
    if (frame)
        frame = GameRwForAllFrameObjects(frame, GameRwDumpAtomicMaterials, 0);
    return frame;
}

void* GameRwKeepType1Object(void* object, void* data)
{
    return *(BYTE*)object == 1 ? object : 0;
}

void* __stdcall GameRwEnumerateObjectFrameType1(void* object)
{
    void* frame = *(void**)((BYTE*)object + 4);
    if (!frame)
        return frame;
    return GameRwForAllFrameObjects(frame, GameRwKeepType1Object, 0);
}

void* GameRwGetObjectFrame(const void* object)
{
    if (!object)
        return (void*)object;
    return *(void**)((const BYTE*)object + 4);
}

void* GameRwGetClumpWord8Minus64(void* clump, int index)
{
    int count = GameRwCountClumpAtomics(clump);
    if (!count || index > count)
        return 0;
    void* result = 0;
    // clang-format off
    __asm {
        mov eax,clump
        mov edx,[eax+8]
        lea eax,[edx-0x40]
        mov result,eax
    }
    // clang-format on
    return result;
}

float GameApproximateSqrt(float value)
{
    int bits;
    memcpy(&bits, &value, sizeof(bits));
    const DWORD estimateBits = 0x5f3759d5u - (DWORD)(bits >> 1);

    float estimate;
    memcpy(&estimate, &estimateBits, sizeof(estimate));
    const double correction = g_dialogLineScale - (double)value * g_textDrawHalf * estimate * estimate;
    return (float)(value * (correction * estimate));
}

BOOL GameCopyBackendBoneMatrix(void* entity, CMatrix* out, int bone)
{
    if (!entity || *(DWORD*)entity == 0x863c40)
        return FALSE;
    void* clump = *(void**)((BYTE*)entity + 0x18);
    if (!clump)
        return FALSE;
    // GTA SA virtual addresses; select index backend before the first callback.
    DWORD indexTarget = g_gameVersion == 1 ? 0x7c51a0 : 0x7c51e0;
    void* hierarchy = ((void*(__cdecl*)(void*))0x734a40)(clump);
    DWORD index = ((DWORD(__cdecl*)(void*, int))indexTarget)(hierarchy, bone);
    DWORD matrices = *(DWORD*)((BYTE*)hierarchy + 8);
    memcpy(out, (void*)(matrices + (index << 6)), 64);
    return TRUE;
}

// Preserves raw EAX from the fixed GTA backend; argument meaning unresolved.
// GTA SA virtual address: 0x00705B60.

DWORD GameCall705B60(DWORD argument)
{
    return ((DWORD(__cdecl*)(DWORD))0x705b60)(argument);
}

// Backend consumes three stack DWORDs (RET12); semantic types are unknown.
// GTA SA virtual address: 0x0059C790.

DWORD GameCall59C790(DWORD first, DWORD second, DWORD third)
{
    return ((DWORD(__stdcall*)(DWORD, DWORD, DWORD))0x59c790)(first, second, third);
}

void GameReplaceBuildingPoolModels(int model, int replacement)
{
    CEntity temporary;
    // GTA SA virtual address: pool global0x00B74498; native starts at pool+4.
    // Preserve this observed slot instead of substituting the pool array getter.
    DWORD cursor = *(DWORD*)(*(DWORD*)0xb74498 + 4);
    for (int remaining = 0x36b0; remaining; --remaining, cursor += 0x38)
    {
        if (cursor && *(short*)(cursor + 0x22) == model)
        {
            temporary.m_pGameEntity = (void*)cursor;
            temporary.Remove();
            temporary.SetModelIndex(replacement);
        }
    }
}

// Returns the unspilled extended difference.

float GameSubtractFloats(float first, float second)
{
    return first - second;
}

// dy squared plus dx squared, no intermediate float spill.

float __stdcall GameSquaredDistance2D(float x, float y, float otherX, float otherY)
{
    return (y - otherY) * (y - otherY) + (x - otherX) * (x - otherX);
}

// Square root of dy squared plus dx squared.

float __stdcall GameDistance2D(float x, float y, float otherX, float otherY)
{
    return (float)sqrt((y - otherY) * (y - otherY) + (x - otherX) * (x - otherX));
}

// dz squared plus dy squared then dx squared.

float __stdcall GameSquaredDistance3D(float x, float y, float z, float otherX, float otherY, float otherZ)
{
    const float dx = x - otherX;
    const float dy = y - otherY;
    const float dz = z - otherZ;
    return dz * dz + dy * dy + dx * dx;
}

// dx squared plus dy squared then dz squared; RET8.

float __stdcall GameSquaredDistanceVectors(const CVector* first, const CVector* second)
{
    const float dz = first->z - second->z;
    const float dy = first->y - second->y;
    const float dx = first->x - second->x;
    return dx * dx + dy * dy + dz * dz;
}

// x squared plus y squared then z squared.

float GameVectorLengthSquared(const CVector* vector)
{
    return D3DXVec3LengthSq((const D3DXVECTOR3*)vector);
}

// Inclusive signed unit bounds for all components; unordered values rejected.

bool GameIsVectorWithinUnitBounds(const CVector* vector)
{
    return vector->x <= 1.0f && vector->x >= -1.0f && vector->y <= 1.0f && vector->y >= -1.0f && vector->z <= 1.0f && vector->z >= -1.0f;
}

// Sequential stores and input reloads preserve native alias behavior.

void GameVectorCrossProductLocal(CVector* out, const CVector* left, const CVector* right)
{
    out->x = left->y * right->z - left->z * right->y;
    out->y = left->z * right->x - left->x * right->z;
    out->z = left->x * right->y - left->y * right->x;
}

// Square root of x squared plus y squared then z squared.

float GameVectorLength(const CVector* vector)
{
    return D3DXVec3Length((const D3DXVECTOR3*)vector);
}

// Separate native entry, same arithmetic as RVA000B4640; original name unknown.

float GameVectorLengthSquared4820(const CVector* vector)
{
    return D3DXVec3LengthSq((const D3DXVECTOR3*)vector);
}

// x squared plus y squared then z squared; cdecl.

float GameLengthSquared3D(float x, float y, float z)
{
    return (x * x + y * y) + z * z;
}

// z products plus y products then x products.

float GameVectorDotProduct(const CVector* first, const CVector* second)
{
    return D3DXVec3Dot((const D3DXVECTOR3*)first, (const D3DXVECTOR3*)second);
}

// Three sequential component stores; native input/output alias behavior.

void GameScaleVector(CVector* out, const CVector* vector, float scale)
{
    out->x = scale * vector->x;
    out->y = scale * vector->y;
    out->z = scale * vector->z;
}

// Native inclusive0..360 gate accepts NaN; preserves branch arithmetic.

float GameHeadingToRadiansBounded(float heading)
{
    if (heading > g_anglePeriod || heading < g_objectScaleLowerBound)
        return g_objectScaleLowerBound;
    if (heading > g_angleUpperBound)
        return (float)(-((double)g_headingPi - ((double)heading - g_angleUpperBound) * g_headingPi * g_headingInverseHalfTurn) * g_entityEulerSign);
    return (float)((double)heading * g_headingPi * g_headingInverseHalfTurn * g_entityEulerSign);
}

DWORD GameCountNonzeroPoolBytesB7449C()
{
    // GTA SA virtual address: pool global. Bytes are inline at +4, not indirect.
    BYTE* pool = *(BYTE**)0xb7449c;
    int capacity = *(int*)(pool + 8);
    DWORD count = 0;
    for (int index = 0; index < capacity; ++index)
        if (pool[index + 4])
            ++count;
    return count;
}

DWORD GameCountNonzeroPoolBytesC8800C()
{
    // GTA SA virtual address: pool global. Preserve the same raw inline-byte scan.
    BYTE* pool = *(BYTE**)0xc8800c;
    int capacity = *(int*)(pool + 8);
    DWORD count = 0;
    for (int index = 0; index < capacity; ++index)
        if (pool[index + 4])
            ++count;
    return count;
}

void __stdcall GameReplaceAtomicModelInfoVtableWithClump(void* entity)
{
    // GTA SA virtual addresses: source and replacement vtables.
    if (entity && *(DWORD*)entity == 0x85bbf0)
        *(DWORD*)entity = 0x85bd30;
}

void GameSetCollisionPluginCurrentModel(DWORD value)
{
    *(DWORD*)0x9689e0 = value;
}
// CRT helper consumes and returns ST0, not a C stack argument.

extern "C" void __cdecl _CIasin();

float GameAsin(float value)
{
    return (float)asin(value);
}

// Raw GTA backend, sequential position publication and live matrix reloads.

void GameGetBackendPositionAndHeading(void* entity, CVector* position, float* heading)
{
    BYTE* backend = static_cast<BYTE*>(entity);
    BYTE** matrix = reinterpret_cast<BYTE**>(backend + 0x14);
    if (*matrix)
    {
        memcpy(&position->x, *matrix + 0x30, sizeof(float));
        memcpy(&position->y, *matrix + 0x34, sizeof(float));
        memcpy(&position->z, *matrix + 0x38, sizeof(float));
        const float* right = reinterpret_cast<float*>(*matrix + 0x10);
        double degrees = atan2(-(double)right[0], (double)right[1]) * g_entityRadiansToDegrees;
        if (degrees < g_objectScaleLowerBound)
            degrees += g_anglePeriod;
        else if (degrees >= g_anglePeriod)
            degrees -= g_anglePeriod;
        *heading = (float)degrees;
        return;
    }

    memcpy(&position->x, backend + 4, sizeof(float));
    memcpy(&position->y, backend + 8, sizeof(float));
    memcpy(&position->z, backend + 0x0c, sizeof(float));
    memcpy(heading, backend + 0x10, sizeof(float));
}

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

// GTA SA virtual addresses: GetPad 0x0053FB70; Clear 0x00541A70.
// VC7 ABI bridge: GetPad(0), then ECX=pad and two unmodified argument words.

__declspec(naked) void GameClearLocalPad(DWORD first, DWORD second)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push 0x0
        mov edx,0x53fb70
        call edx
        mov ecx,eax
        pop edx
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        mov edx,0x541a70
        call edx
        pop ebp
        ret
    }
    // clang-format on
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

void GameTxdRemoveRef(int index)
{
    typedef void(__cdecl * BackendFn)(DWORD);
    reinterpret_cast<BackendFn>(0x731a30)((DWORD)index);
}

void GameTxdRemove(int index)
{
    if (index != -1)
        ((void(__cdecl*)(int))0x731e90)(index);
}

void GameTxdRemoveSlot(int index)
{
    if (index != -1)
        ((void(__cdecl*)(int))0x731cd0)(index);
}

DWORD GameTxdGetReferenceCount(int index)
{
    return index == -1 ? 0xffffffffu : ((DWORD(__cdecl*)(int))0x731aa0)(index);
}

// Native performs name lookup, then removes the slot only when it is not -1.

void GameTxdRemoveSlotByName(const char* name)
{
    int index = GameTxdFind(name);
    if (index != -1)
        ((void(__cdecl*)(int))0x731cd0)(index);
}

// GTA SA virtual addresses: USA7C7550, fallback7C7590. Exactly one argument.

void* GameRwGetGeometrySkin(void* geometry)
{
    DWORD target = g_gameVersion == 1 ? 0x7c7550 : 0x7c7590;
    return ((void*(__cdecl*)(void*))target)(geometry);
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

// GTA SA virtual addresses: USA7F3560, fallback7F35A0; fixed enable argument1.

void GameRwEnableAutoMipmapping()
{
    DWORD target = g_gameVersion == 1 ? 0x7f3560 : 0x7f35a0;
    ((void(__cdecl*)(DWORD))target)(1);
}

// GTA SA virtual addresses: USA734820, all other version values734880 (+60).

void* GameRwGetFirstAtomic(void* clump)
{
    DWORD target = g_gameVersion == 1 ? 0x734820 : 0x734880;
    return ((void*(__cdecl*)(void*))target)(clump);
}

// GTA SA virtual address: 0x00734B10, exactly one clump argument.

void* GameRwGetClumpAnimHierarchy(void* clump)
{
    return ((void*(__cdecl*)(void*))0x734b10)(clump);
}

// GTA SA virtual address: 0x004D60E0, exactly one hierarchy argument.

void* GameRwCreateHierarchyAnimation(void* hierarchy)
{
    return ((void*(__cdecl*)(void*))0x4d60e0)(hierarchy);
}

void* GameRwGetClumpSkin(void* clump)
{
    void* atomic = GameRwGetFirstAtomic(clump);
    return GameRwGetGeometrySkin(*(void**)((BYTE*)atomic + 0x18));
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
