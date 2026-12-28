#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>
#include <windows.h>

struct VECTOR
{
    float X, Y, Z;
};

class MATRIX4X4
{
public:
    VECTOR right;
    DWORD flags;
    VECTOR up;
    DWORD pad_u;
    VECTOR at;
    DWORD pad_a;
    VECTOR pos;
    DWORD pad_p;
};

// objects of the game itself, only the fields the client uses have names
#pragma pack(push, 1)
struct ENTITY_TYPE
{
    DWORD vtable;
    // used when there is no matrix
    VECTOR vecPosition;
    float fRotZBeforeMat;
    MATRIX4X4* mat;
    DWORD* pdwRenderWare;
    DWORD dwProcessingFlags;
    BYTE unknown20[2];
    short nModelIndex;
    BYTE unknown24[11];
    BYTE byteInterior;
    BYTE unknown30[6];
    // type in the low 3 bits, status in the others
    BYTE nControlFlags;
    BYTE unknown37[9];
    DWORD dwPhysicalFlags;
    VECTOR vecMoveSpeed;
    VECTOR vecTurnSpeed;
    BYTE unknown5c[88];
    // set while the entity is in the world
    DWORD dwMovingList;
};

struct GameCollision
{
    VECTOR minimum, maximum;
    VECTOR centre;
    float radius;
    BYTE unknown28[4];
    void* data;
};

struct GameModelInfo
{
    DWORD vtable;
    DWORD nameHash;
    WORD referenceCount;
    WORD txdIndex;
    BYTE unknown0c[6];
    WORD flags;
    GameCollision* collision;
    float drawDistance;
    void* rwObject;
};

struct GamePedModelInfo : GameModelInfo
{
    BYTE unknown20[36];
};

struct PED_TYPE;
struct VEHICLE_TYPE;

struct PED_TASKS_TYPE
{
    PED_TYPE* pdwPed;
    DWORD* pdwDamage;
    DWORD* pdwFallEnterExit;
    DWORD* pdwSwimWasted;
    DWORD* pdwJumpJetPack;
    DWORD* pdwAction;
    DWORD* pdwFighting;
    DWORD* pdwCrouching;
    DWORD* pdwExtUnk1;
    DWORD* pdwExtUnk2;
    DWORD* pdwExtUnk3;
    DWORD* pdwExtUnk4;
};

struct WEAPON_SLOT_TYPE
{
    DWORD dwType;
    DWORD dwState;
    DWORD dwAmmoInClip;
    DWORD dwAmmo;
    BYTE unknown10[12];
};

struct GamePedBone
{
    BYTE unknown00[0x14];
    int id;
};

// the few RenderWare fields that are read directly
enum
{
    RW_ATOMIC = 1,
    RW_GEOMETRY_PRELIT = 8,
    RW_GEOMETRY_MODULATE = 0x40
};

struct GameRwObject
{
    BYTE type;
    BYTE subType;
    BYTE flags;
    BYTE privateFlags;
    void* frame;
};

struct GameRwTexture
{
    void* raster;
    BYTE unknown04[12];
    char name[32];
    BYTE unknown30[32];
    DWORD filterAddressing;
};

struct GameRwColor
{
    BYTE red, green, blue, alpha;
};

struct GameRwSurface
{
    float ambient, specular, diffuse;
};

struct GameRwMaterial
{
    GameRwTexture* texture;
    GameRwColor color;
    void* pipeline;
    GameRwSurface surface;
};

struct GameRwGeometry
{
    BYTE unknown00[8];
    DWORD flags;
    BYTE unknown0c[20];
    GameRwMaterial** materials;
    int materialCount;
    BYTE unknown28[0x50];
    // 2d effect plugin
    void* effects;
};

struct GameRwAtomic : GameRwObject
{
    BYTE unknown08[0x10];
    GameRwGeometry* geometry;
    BYTE unknown1c[0x2c];
    void* renderCallback;
};

struct GameAnimFrame
{
    float rotation[4];
    VECTOR translation;
};

struct GameAnimInterpolator
{
    BYTE unknown00[0x24];
    DWORD frameSize;
    BYTE unknown28[0x24];
    BYTE frames[1];
};

struct GameAnimHierarchy
{
    BYTE unknown00[0x20];
    GameAnimInterpolator* animation;
};

struct GamePool
{
    void* objects;
    BYTE* flags;
    int size;
};

struct GameColPoint
{
    VECTOR position;
    BYTE unknown0c[40];
};

struct GameProjectileInfo
{
    DWORD weapon;
    ENTITY_TYPE* creator;
};

// 2d effects of a custom model
struct GameLightEffect
{
    VECTOR position;
    DWORD type;
    DWORD color;
    float coronaFarClip;
    float pointLightRange;
    float coronaSize;
    float shadowSize;
    WORD flags;
    BYTE coronaShowMode;
    BYTE coronaReflection;
    BYTE coronaFlareType;
    BYTE shadowColorMultiplier;
    BYTE shadowZDistance;
    BYTE lookDirection[3];
    BYTE unknown2e[2];
    void* coronaTexture;
    void* shadowTexture;
};

struct GameEscalatorEffect
{
    VECTOR position;
    DWORD type;
    VECTOR bottom, top, end;
    BYTE goingUp;
};

struct GameDamageResponse
{
    ENTITY_TYPE* entity;
    float damage;
    DWORD bodyPart;
    DWORD weapon;
};

// one object line of an ipl file
struct GameObjectInstance
{
    VECTOR position;
    float rotation[4];
    int model;
};

struct GameCam
{
    BYTE unknown000[0x19c];
    VECTOR source;
};

struct PED_TYPE : ENTITY_TYPE
{
    BYTE unknownb8[948];
    // 0x100 is set in a vehicle
    DWORD dwStateFlags;
    DWORD dwInvulFlags;
    BYTE unknown474[8];
    PED_TASKS_TYPE* Tasks;
    void* pPlayerInfo;
    BYTE unknown484[12];
    GamePedBone* pBones[19];
    BYTE unknown4dc[36];
    void* pGoggles;
    BYTE unknown504[44];
    DWORD dwAction;
    BYTE unknown534[12];
    float fHealth;
    float fMaxHealth;
    float fArmour;
    BYTE unknown54c[12];
    float fRotation1;
    float fRotation2;
    BYTE unknown560[8];
    VEHICLE_TYPE* pContactVehicle;
    BYTE unknown56c[24];
    ENTITY_TYPE* pContactEntity;
    BYTE unknown588[4];
    VEHICLE_TYPE* pVehicle;
    BYTE unknown590[8];
    DWORD dwPedType;
    BYTE unknown59c[4];
    WEAPON_SLOT_TYPE WeaponSlots[13];
    BYTE unknown70c[12];
    BYTE byteCurWeaponSlot;
    BYTE unknown719[23];
    void* pFireObject;
    BYTE unknown734[44];
    DWORD dwWeaponUsed;
    ENTITY_TYPE* pdwDamageEntity;
    BYTE unknown768[52];
    PED_TYPE* pTarget;
};

struct VEHICLE_TYPE : ENTITY_TYPE
{
    BYTE unknownb8[318];
    BYTE byteHorn;
    BYTE unknown1f7[561];
    BYTE byteVehicleFlags[8];
    BYTE unknown430[4];
    BYTE byteColor1;
    BYTE byteColor2;
    BYTE unknown436[38];
    WORD wAlarmState;
    BYTE unknown45e[2];
    PED_TYPE* pDriver;
    PED_TYPE* pPassengers[8];
    BYTE unknown484[4];
    BYTE byteMaxPassengers;
    BYTE unknown489[7];
    void* pFireObject;
    BYTE unknown494[20];
    BYTE byteLightFlags;
    BYTE unknown4a9[7];
    float fDirtLevel;
    BYTE unknown4b4[12];
    float fHealth;
    VEHICLE_TYPE* pTractor;
    VEHICLE_TYPE* pTrailer;
    BYTE unknown4cc[44];
    DWORD dwDoorsLocked;
    BYTE unknown4fc[24];
    BYTE byteHorn2;
    BYTE unknown515[143];
    union
    {
        float fTrainSpeed;
        struct
        {
            BYTE unknown5a4;
            BYTE bCarWheelPopped[4];
            DWORD dwDoorsDamage;
        };
    };
    BYTE unknown5ad[3];
    DWORD dwLightsDamage;
    DWORD dwPanelsDamage;
    BYTE unknown5b8[28];
    VEHICLE_TYPE* pNextCarriage;
    BYTE unknown5d8[112];
    float fBikeLean;
    float fBikeLeanTarget;
    BYTE unknown650[12];
    BYTE bBikeWheelPopped[2];
    BYTE unknown65e[526];
    DWORD dwHydraThrusters;
    BYTE unknown870[220];
    float fTankRotX;
    float fTankRotY;
};
#pragma pack(pop)


#endif // COMMON_H
