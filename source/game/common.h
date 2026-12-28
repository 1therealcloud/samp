#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

struct CVector
{
    float x, y, z;
};

class CMatrix
{
public:
    CVector right;
    DWORD flags;
    CVector up;
    DWORD pad1;
    CVector at;
    DWORD pad2;
    CVector position;
    DWORD pad3;
};

// objects of the game itself, only the fields the client uses have names
#pragma pack(push, 1)
struct GameEntity
{
    DWORD vtable;
    // used when there is no matrix
    CVector position;
    float heading;
    CMatrix* matrix;
    DWORD* rwObject;
    DWORD flags;
    BYTE unknown20[2];
    short model;
    BYTE unknown24[11];
    BYTE interior;
    BYTE unknown30[6];
    // type in the low 3 bits, status in the others
    BYTE entityType;
    BYTE unknown37[9];
    DWORD physicalFlags;
    CVector speed;
    CVector turnSpeed;
    BYTE unknown5c[88];
    // set while the entity is in the world
    DWORD movingList;
};

struct GameCollision
{
    CVector minimum, maximum;
    CVector centre;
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

struct GamePed;
struct GameVehicle;

struct GamePedTasks
{
    GamePed* ped;
    DWORD* damage;
    DWORD* fallEnterExit;
    DWORD* swimWasted;
    DWORD* jumpJetpack;
    DWORD* action;
    DWORD* fighting;
    DWORD* crouching;
    DWORD* say;
    DWORD* facial;
    DWORD* partialAnim;
    DWORD* ik;
};

struct GameWeaponSlot
{
    DWORD type;
    DWORD state;
    DWORD ammoInClip;
    DWORD ammo;
    BYTE unknown10[12];
};

struct GamePedBone
{
    BYTE unknown00[0x14];
    int id;
};

// the few RenderWare fields that are read directly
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
};

struct GameRwMaterial
{
    GameRwTexture* texture;
};

struct GameRwGeometry
{
    BYTE unknown00[0x20];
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
    CVector translation;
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
    CVector position;
    BYTE unknown0c[40];
};

struct GameProjectileInfo
{
    DWORD weapon;
    GameEntity* creator;
};

// 2d effects of a custom model
struct GameLightEffect
{
    CVector position;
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
    CVector position;
    DWORD type;
    CVector bottom, top, end;
    BYTE goingUp;
};

struct GameDamageResponse
{
    GameEntity* entity;
    float damage;
    DWORD bodyPart;
    DWORD weapon;
};

// one object line of an ipl file
struct GameObjectInstance
{
    CVector position;
    float rotation[4];
    int model;
};

struct GameCam
{
    BYTE unknown000[0x19c];
    CVector source;
};

struct GamePed : GameEntity
{
    BYTE unknownb8[948];
    // 0x100 is set in a vehicle
    DWORD stateFlags;
    DWORD immunityFlags;
    BYTE unknown474[8];
    GamePedTasks* tasks;
    void* playerData;
    BYTE unknown484[12];
    GamePedBone* bones[19];
    BYTE unknown4dc[36];
    void* goggles;
    BYTE unknown504[44];
    DWORD state;
    BYTE unknown534[12];
    float health;
    float maxHealth;
    float armour;
    BYTE unknown54c[12];
    float rotation;
    float targetRotation;
    BYTE unknown560[8];
    GameVehicle* contactVehicle;
    BYTE unknown56c[24];
    GameEntity* contactEntity;
    BYTE unknown588[4];
    GameVehicle* vehicle;
    BYTE unknown590[8];
    DWORD type;
    BYTE unknown59c[4];
    GameWeaponSlot weapons[13];
    BYTE unknown70c[12];
    BYTE currentWeaponSlot;
    BYTE unknown719[23];
    void* fire;
    BYTE unknown734[44];
    DWORD damageWeapon;
    GameEntity* damageEntity;
    BYTE unknown768[52];
    GamePed* target;
};

struct GameVehicle : GameEntity
{
    BYTE unknownb8[318];
    BYTE horn;
    BYTE unknown1f7[561];
    BYTE vehicleFlags[8];
    BYTE unknown430[4];
    BYTE color1;
    BYTE color2;
    BYTE unknown436[38];
    WORD alarmState;
    BYTE unknown45e[2];
    GamePed* driver;
    GamePed* passengers[8];
    BYTE unknown484[4];
    BYTE maxPassengers;
    BYTE unknown489[7];
    void* fire;
    BYTE unknown494[20];
    BYTE lightFlags;
    BYTE unknown4a9[7];
    float dirtLevel;
    BYTE unknown4b4[12];
    float health;
    GameVehicle* tractor;
    GameVehicle* trailer;
    BYTE unknown4cc[44];
    DWORD doorsLocked;
    BYTE unknown4fc[24];
    BYTE horn2;
    BYTE unknown515[143];
    union
    {
        float trainSpeed;
        struct
        {
            BYTE unknown5a4;
            BYTE wheelPopped[4];
            DWORD doorsDamage;
        };
    };
    BYTE unknown5ad[3];
    DWORD lightsDamage;
    DWORD panelsDamage;
    BYTE unknown5b8[28];
    GameVehicle* nextCarriage;
    BYTE unknown5d8[112];
    float bikeLean;
    float bikeLeanTarget;
    BYTE unknown650[12];
    BYTE bikeWheelPopped[2];
    BYTE unknown65e[526];
    DWORD hydraThrusters;
    BYTE unknown870[220];
    float tankRotationX;
    float tankRotationY;
};
#pragma pack(pop)

STATIC_ASSERT(offsetof(GameEntity, matrix) == 0x14);
STATIC_ASSERT(offsetof(GameEntity, model) == 0x22);
STATIC_ASSERT(offsetof(GameEntity, interior) == 0x2f);
STATIC_ASSERT(offsetof(GameEntity, entityType) == 0x36);
STATIC_ASSERT(offsetof(GameEntity, physicalFlags) == 0x40);
STATIC_ASSERT(offsetof(GameEntity, speed) == 0x44);
STATIC_ASSERT(offsetof(GameEntity, movingList) == 0xb4);
STATIC_ASSERT(sizeof(GameEntity) == 0xb8);
STATIC_ASSERT(offsetof(GameCollision, data) == 0x2c);
STATIC_ASSERT(offsetof(GameModelInfo, flags) == 0x12);
STATIC_ASSERT(offsetof(GameModelInfo, drawDistance) == 0x18);
STATIC_ASSERT(sizeof(GameModelInfo) == 0x20);
STATIC_ASSERT(sizeof(GamePedModelInfo) == 0x44);
STATIC_ASSERT(sizeof(GamePedTasks) == 0x30);
STATIC_ASSERT(offsetof(GameObjectInstance, model) == 0x1c);
STATIC_ASSERT(offsetof(GameCam, source) == 0x19c);
STATIC_ASSERT(offsetof(GameRwTexture, name) == 0x10);
STATIC_ASSERT(offsetof(GameRwGeometry, materialCount) == 0x24);
STATIC_ASSERT(offsetof(GameRwGeometry, effects) == 0x78);
STATIC_ASSERT(offsetof(GameRwAtomic, geometry) == 0x18);
STATIC_ASSERT(offsetof(GameRwAtomic, renderCallback) == 0x48);
STATIC_ASSERT(offsetof(GameAnimInterpolator, frames) == 0x4c);
STATIC_ASSERT(sizeof(GameLightEffect) == 56);
STATIC_ASSERT(sizeof(GameEscalatorEffect) == 53);
STATIC_ASSERT(sizeof(GameWeaponSlot) == 28);
STATIC_ASSERT(offsetof(GamePed, stateFlags) == 0x46c);
STATIC_ASSERT(offsetof(GamePed, tasks) == 0x47c);
STATIC_ASSERT(offsetof(GamePed, bones) == 0x490);
STATIC_ASSERT(offsetof(GamePed, goggles) == 0x500);
STATIC_ASSERT(offsetof(GamePed, state) == 0x530);
STATIC_ASSERT(offsetof(GamePed, health) == 0x540);
STATIC_ASSERT(offsetof(GamePed, rotation) == 0x558);
STATIC_ASSERT(offsetof(GamePed, contactVehicle) == 0x568);
STATIC_ASSERT(offsetof(GamePed, contactEntity) == 0x584);
STATIC_ASSERT(offsetof(GamePed, vehicle) == 0x58c);
STATIC_ASSERT(offsetof(GamePed, type) == 0x598);
STATIC_ASSERT(offsetof(GamePed, weapons) == 0x5a0);
STATIC_ASSERT(offsetof(GamePed, currentWeaponSlot) == 0x718);
STATIC_ASSERT(offsetof(GamePed, fire) == 0x730);
STATIC_ASSERT(offsetof(GamePed, damageWeapon) == 0x760);
STATIC_ASSERT(offsetof(GamePed, target) == 0x79c);
STATIC_ASSERT(offsetof(GameVehicle, horn) == 0x1f6);
STATIC_ASSERT(offsetof(GameVehicle, vehicleFlags) == 0x428);
STATIC_ASSERT(offsetof(GameVehicle, color1) == 0x434);
STATIC_ASSERT(offsetof(GameVehicle, alarmState) == 0x45c);
STATIC_ASSERT(offsetof(GameVehicle, driver) == 0x460);
STATIC_ASSERT(offsetof(GameVehicle, maxPassengers) == 0x488);
STATIC_ASSERT(offsetof(GameVehicle, fire) == 0x490);
STATIC_ASSERT(offsetof(GameVehicle, lightFlags) == 0x4a8);
STATIC_ASSERT(offsetof(GameVehicle, dirtLevel) == 0x4b0);
STATIC_ASSERT(offsetof(GameVehicle, health) == 0x4c0);
STATIC_ASSERT(offsetof(GameVehicle, doorsLocked) == 0x4f8);
STATIC_ASSERT(offsetof(GameVehicle, horn2) == 0x514);
STATIC_ASSERT(offsetof(GameVehicle, trainSpeed) == 0x5a4);
STATIC_ASSERT(offsetof(GameVehicle, doorsDamage) == 0x5a9);
STATIC_ASSERT(offsetof(GameVehicle, lightsDamage) == 0x5b0);
STATIC_ASSERT(offsetof(GameVehicle, nextCarriage) == 0x5d4);
STATIC_ASSERT(offsetof(GameVehicle, bikeLean) == 0x648);
STATIC_ASSERT(offsetof(GameVehicle, bikeWheelPopped) == 0x65c);
STATIC_ASSERT(offsetof(GameVehicle, hydraThrusters) == 0x86c);
STATIC_ASSERT(offsetof(GameVehicle, tankRotationX) == 0x94c);

#endif // COMMON_H
