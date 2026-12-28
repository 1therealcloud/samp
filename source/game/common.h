#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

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
    WORD RandomSeed;
    short nModelIndex;
    void* pReferences;
    void* m_pLastRenderedLink;
    WORD m_nScanCode;
    BYTE m_iplIndex;
    BYTE byteInterior;
    ENTITY_TYPE* m_pLod;
    BYTE numLodChildren;
    char numLodChildrenRendered;
    // type in the low 3 bits, status in the others
    BYTE nControlFlags;
    BYTE _pad37;
    float m_fPrevDistFromCam;
    DWORD m_LastCollisionTime;
    DWORD dwPhysicalFlags;
    VECTOR vecMoveSpeed;
    VECTOR vecTurnSpeed;
    VECTOR m_vecMoveFriction;
    VECTOR m_vecTurnFriction;
    VECTOR m_vecAverageMoveSpeed;
    VECTOR m_vecAverageTurnSpeed;
    float m_fMass;
    float m_fTurnMass;
    float m_fMassMultiplier;
    float m_fAirResistance;
    float m_fElasticity;
    float m_fBuoyancyConstant;
    VECTOR m_vecCOM;
    void* m_listEntryInfo;
    // set while the entity is in the world
    DWORD dwMovingList;
};

// rest of CPhysical, common to peds and vehicles
struct PHYSICAL_TYPE : ENTITY_TYPE
{
    BYTE m_nNoOfStaticFrames;
    BYTE m_nNoOfCollisionRecords;
    BYTE m_LastMaterialToHaveBeenStandingOn;
    BYTE _padbb;
    ENTITY_TYPE* m_aCollisionRecordPtrs[6];
    float m_fTrueDistanceTravelled;
    float m_fDamageImpulseMagnitude;
    ENTITY_TYPE* m_pDamageEntity;
    VECTOR m_vecDamageNormal;
    VECTOR m_vecDamagePos;
    WORD m_nDamagedPieceType;
    BYTE _padfa[2];
    ENTITY_TYPE* m_pAttachToEntity;
    VECTOR m_vecAttachPosnOffset;
    VECTOR m_vecAttachTiltOffset;
    float m_AttachQuat[4];
    ENTITY_TYPE* m_pNOCollisionVehicle;
    float m_lightingFromCollision;
    float m_lightingFromPointLights;
    void* m_pRealTimeShadow;
};

struct GameCollision
{
    VECTOR minimum, maximum;
    VECTOR centre;
    float radius;
    BYTE level;
    BYTE flags;
    BYTE _pad2a[2];
    void* data;
};

struct GameModelInfo
{
    DWORD vtable;
    DWORD nameHash;
    WORD referenceCount;
    WORD txdIndex;
    BYTE alpha;
    BYTE num2dEffects;
    short n2dEffects;
    short dynamicIndex;
    WORD flags;
    GameCollision* collision;
    float drawDistance;
    void* rwObject;
};

struct GamePedModelInfo : GameModelInfo
{
    int animFileIndex;
    DWORD motionAnimGroup;
    DWORD defaultPedType;
    DWORD defaultPedStats;
    WORD drivesWhichCars;
    WORD pedFlags;
    GameCollision* hitColModel;
    char radio1, radio2;
    BYTE race;
    BYTE _pad3b;
    short audioPedType;
    short firstVoice, lastVoice, nextVoice;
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
    DWORD* pdwSay;
    DWORD* pdwFacialComplex;
    DWORD* pdwPartialAnim;
    DWORD* pdwIK;
};

struct WEAPON_SLOT_TYPE
{
    DWORD dwType;
    DWORD dwState;
    DWORD dwAmmoInClip;
    DWORD dwAmmo;
    DWORD m_nTimer;
    BYTE m_bFirstPersonWeaponModeSelected;
    BYTE m_bDontPlaceInHand;
    BYTE _pad16[2];
    void* m_pWeaponFxSys;
};

struct GamePedBone
{
    DWORD flags;
    VECTOR posn;
    void* frame;
    int boneTag;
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
    void* dict;
    void* lInDictionary[2];
    char name[32];
    char mask[32];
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
    GameRwObject object;
    DWORD flags;
    WORD lockedSinceLastInst;
    short refCount;
    int numTriangles;
    int numVertices;
    int numMorphTargets;
    int numTexCoordSets;
    GameRwMaterial** materials;
    int materialCount;
    int materialSpace;
    void* triangles;
    GameRwColor* preLitLum;
    void* texCoords[8];
    void* mesh;
    void* repEntry;
    void* morphTarget;
    BYTE pluginData[0x18];
    // 2d effect plugin
    void* effects;
};

struct GameRwAtomic : GameRwObject
{
    void* lFrame[2];
    void* sync;
    void* repEntry;
    GameRwGeometry* geometry;
    float boundingSphere[4];
    float worldBoundingSphere[4];
    void* clump;
    void* inClumpLink[2];
    void* renderCallback;
};

struct GameAnimFrame
{
    float rotation[4];
    VECTOR translation;
};

struct GameAnimInterpolator
{
    void* currentAnim;
    float currentTime;
    void* nextFrame;
    void* animCallBack;
    void* animCallBackData;
    float animCallBackTime;
    void* animLoopCallBack;
    void* animLoopCallBackData;
    int maxInterpKeyFrameSize;
    DWORD frameSize;
    int currentAnimKeyFrameSize;
    int numNodes;
    int isSubInterpolator;
    int offsetInParent;
    GameAnimInterpolator* parentAnimation;
    void* keyFrameApplyCB;
    void* keyFrameBlendCB;
    void* keyFrameInterpolateCB;
    void* keyFrameAddCB;
    BYTE frames[1];
};

struct GameAnimHierarchy
{
    int flags;
    int numNodes;
    void* matrixArray;
    void* matrixArrayUnaligned;
    void* nodeInfo;
    void* parentFrame;
    GameAnimHierarchy* parentHierarchy;
    int rootParentOffset;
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
    float _pad0c;
    VECTOR normal;
    float _pad1c;
    BYTE dataA[4];
    BYTE dataB[4];
    float depth;
    // the game's own ends here
    BYTE _pad2c[8];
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
    BYTE _pad2e[2];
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
    bool bBelowMinDist, bBehindPlayerDesired;
    bool m_bCamLookingAtVector, m_bCollisionChecksOn, m_bFixingBeta;
    bool m_bTheHeightFixerVehicleIsATrain;
    bool LookBehindCamWasInFront, LookingBehind, LookingLeft, LookingRight;
    bool ResetStatics, Rotating;
    short Mode;
    BYTE _pad0e[2];
    DWORD m_uiFinishTime;
    int m_iDoCollisionChecksOnFrameNum, m_iDoCollisionCheckEveryNumOfFrames, m_iFrameNumWereAt;
    BYTE _pad20[8];
    int DirectionWasLooking;
    float field_2c;
    float field_30;
    float field_34;
    float m_fSyphonModeTargetZOffSet;
    BYTE _pad3c[4];
    float m_fAlphaSpeedOverOneFrame;
    float m_fBetaSpeedOverOneFrame;
    float field_48;
    float field_4c;
    float field_50;
    float m_fCamBufferedHeight;
    float m_fCamBufferedHeightSpeed;
    float m_fCloseInPedHeightOffset;
    float m_fCloseInPedHeightOffsetSpeed;
    float m_fCloseInCarHeightOffset;
    float m_fCloseInCarHeightOffsetSpeed;
    float field_6c;
    float m_fDistanceBeforeChanges;
    float m_fFovSpeedOverOneFrame;
    BYTE _pad78[4];
    float field_7c;
    float m_fPlayerInFrontSyphonAngleOffSet;
    float m_fRadiusForDead;
    float m_fRealGroundDist;
    float field_8c;
    float m_fTimeElapsedFloat;
    float m_fTilt;
    float m_fTiltSpeed;
    float m_fTransitionBeta;
    float m_fTrueBeta;
    float m_fTrueAlpha;
    float m_fInitialPlayerOrientation;
    float Alpha;
    float AlphaSpeed;
    float FOV;
    float FOVSpeed;
    float Beta;
    float BetaSpeed;
    float Distance;
    float DistanceSpeed;
    float CA_MIN_DISTANCE;
    float CA_MAX_DISTANCE;
    float SpeedVar;
    float m_fCameraHeightMultiplier;
    float m_fTargetZoomGroundOne;
    float m_fTargetZoomGroundTwo;
    float m_fTargetZoomGroundThree;
    float m_fTargetZoomOneZExtra;
    float m_fTargetZoomTwoZExtra;
    float m_fTargetZoomTwoInteriorZExtra;
    float m_fTargetZoomThreeZExtra;
    float m_fTargetZoomZCloseIn;
    float m_fMinRealGroundDist;
    float m_fTargetCloseInDist;
    float Beta_Targeting;
    float X_Targetting;
    float Y_Targetting;
    int CarWeAreFocussingOn;
    float CarWeAreFocussingOnI;
    float m_fCamBumpedHorz;
    float m_fCamBumpedVert;
    int m_nCamBumpedTime;
    VECTOR m_cvecSourceSpeedOverOneFrame;
    VECTOR m_cvecTargetSpeedOverOneFrame;
    VECTOR m_cvecUpOverOneFrame;
    VECTOR m_cvecTargetCoorsForFudgeInter;
    VECTOR m_cvecCamFixedModeVector;
    VECTOR m_cvecCamFixedModeSource;
    VECTOR m_cvecCamFixedModeUpOffSet;
    VECTOR m_vecLastAboveWaterCamPosition;
    VECTOR m_vecBufferedPlayerBodyOffset;
    VECTOR Front;
    VECTOR source;
};

struct PED_TYPE : PHYSICAL_TYPE
{
    BYTE m_PedAudioEntity[0x15c];
    BYTE m_PedSpeechAudioEntity[0x100];
    BYTE m_PedWeaponAudioEntity[0xa8];
    BYTE m_storedCollPoly[0x2c];
    float m_distTravelledSinceLastHeightCheck;
    // 0x100 is set in a vehicle
    DWORD dwStateFlags;
    DWORD dwInvulFlags;
    DWORD dwPedFlags3, dwPedFlags4;
    PED_TASKS_TYPE* Tasks;
    void* pPlayerInfo;
    BYTE CharCreatedBy;
    BYTE _pad485[3];
    GamePedBone* m_aPedFrames[19];
    DWORD m_motionAnimGroup;
    float m_extractedVelocity[2];
    DWORD m_acquaintances[5];
    void* m_pWeaponClump;
    void* m_pWeaponFlashFrame;
    void* m_pGogglesClump;
    BYTE* m_pbGogglesEffect;
    short m_nGunFlashBlendAmount;
    short m_nGunFlashBlendOutRate;
    short m_nGunFlashBlendAmount2;
    short m_nGunFlashBlendOutRate2;
    BYTE m_ik[0x20];
    DWORD m_nAntiSpazTimer;
    DWORD dwAction;
    DWORD m_eMoveState;
    DWORD m_eMoveStateAnim;
    DWORD m_eStoredMoveState;
    float fHealth;
    float fMaxHealth;
    float fArmour;
    DWORD DontUseSmallerRemovalRange;
    float fMoveRot1;
    float fMoveRot2;
    float fRotation1;
    float fRotation2;
    float m_fHeadingChangeRate;
    float m_fHeadingChangeRateAccel;
    VEHICLE_TYPE* pContactVehicle;
    VECTOR m_vecGroundOffset;
    VECTOR m_vecGroundNormal;
    ENTITY_TYPE* pContactEntity;
    float m_fHitHeadHeight;
    VEHICLE_TYPE* pVehicle;
    VEHICLE_TYPE* m_pMyAccidentVehicle;
    void* m_pAccident;
    DWORD dwPedType;
    void* m_pPedStats;
    WEAPON_SLOT_TYPE WeaponSlots[13];
    DWORD m_eStoredWeapon;
    DWORD m_eDelayedWeapon;
    DWORD m_delayedAmmo;
    BYTE byteCurWeaponSlot;
    BYTE m_nShootRate;
    BYTE m_nShootingAccuracy;
    BYTE _pad71b;
    ENTITY_TYPE* m_pEntLockOnTarget;
    VECTOR m_vecWeaponPrevPos;
    BYTE m_nWeaponSkill;
    BYTE m_nExtraMeleeCombo;
    BYTE m_nExtraMeleeComboFlags;
    BYTE BleedingFrames;
    void* pFireObject;
    float FireDamageMultiplier;
    ENTITY_TYPE* m_pEntLookEntity;
    float m_fLookHeading;
    int WeaponModelInHand;
    DWORD m_nUnconsciousTimer;
    DWORD m_nLookTimer;
    DWORD m_nAttackTimer;
    DWORD m_nTimeOfDeath;
    char m_nLimbRemoveIndex;
    BYTE _pad755;
    WORD m_MoneyCarried;
    float m_wobble;
    float m_wobbleSpeed;
    DWORD dwWeaponUsed;
    ENTITY_TYPE* pdwDamageEntity;
    DWORD LastDamagedTime;
    VECTOR m_vecAttachOffset;
    WORD m_nAttachLookDirn;
    BYTE _pad77a[2];
    float m_fAttachHeadingLimit;
    float m_fAttachVerticalLimit;
    int m_nOriginalWeaponAmmo;
    void* m_pCoverPoint;
    void* m_pLastEntryExit;
    float fRemoveRangeMultiplier;
    short StreamedScriptBrainToLoad;
    BYTE _pad796[2];
    DWORD LastTalkSfx;
    PED_TYPE* pTarget;
};

struct VEHICLE_TYPE : PHYSICAL_TYPE
{
    // CAEVehicleAudioEntity up to 0x384
    BYTE m_VehicleAudioEntity[0xbe];
    BYTE byteHorn;
    BYTE _pad1f7[0xb9];
    int iHornLevel;
    int iSirenLevel;
    BYTE _pad2b8[0xc4];
    BYTE bNitroOn;
    BYTE _pad37d[7];
    void* pHandling;
    void* pFlyingHandling;
    DWORD hFlagsLocal;
    BYTE AutoPilot[0x98];
    BYTE byteVehicleFlags[8];
    DWORD m_TimeOfCreation;
    BYTE byteColor1;
    BYTE byteColor2;
    BYTE m_colour3;
    BYTE m_colour4;
    char m_comp1;
    char m_comp2;
    short m_upgrades[15];
    float m_wheelScale;
    WORD wAlarmState;
    WORD ForcedRandomSeed;
    PED_TYPE* pDriver;
    PED_TYPE* pPassengers[8];
    BYTE m_nNumPassengers;
    BYTE m_nNumGettingIn;
    BYTE m_nGettingInFlags;
    BYTE m_nGettingOutFlags;
    BYTE byteMaxPassengers;
    BYTE m_windowsOpenFlags;
    char m_nNitroBoosts;
    char m_nSpecialColModel;
    ENTITY_TYPE* pEntityWeAreOnForVisibilityCheck;
    void* pFireObject;
    float fSteerAngle1;
    float fSteerAngle2;
    float fAcceleratorPedal;
    float fBrakePedal;
    BYTE VehicleCreatedBy;
    BYTE _pad4a5;
    short ExtendedRemovalRange;
    BYTE byteLightFlags;
    BYTE byteLightFlags2;
    BYTE nUsedForCover;
    BYTE AmmoInClip;
    BYTE PacMansCollected;
    BYTE PedsPositionForRoadBlock;
    BYTE NumPedsForRoadBlock;
    BYTE _pad4af;
    float fDirtLevel;
    BYTE m_nCurrentGear;
    BYTE _pad4b5[3];
    float m_fGearChangeCount;
    float m_fWheelSpinForAudio;
    float fHealth;
    VEHICLE_TYPE* pTractor;
    VEHICLE_TYPE* pTrailer;
    ENTITY_TYPE* pBombOwner;
    DWORD DontUseSmallerRemovalRange;
    DWORD TimeOfLastShotFired;
    DWORD m_nTimeOfDeath;
    WORD GetOutOfCarTimer;
    WORD DelayedExplosion;
    ENTITY_TYPE* pDelayedExplosionInflictor;
    float LastFrontHeight;
    float LastRearHeight;
    BYTE NumOilSpillsToDo;
    BYTE _pad4ed[3];
    float OilSpillLastX;
    float OilSpillLastY;
    DWORD dwDoorsLocked;
    DWORD m_LastTimePrimaryFired;
    DWORD m_LastTimeSecondaryFired;
    DWORD m_LastTimeGunFired;
    char LastDamagedWeaponType;
    BYTE _pad509[3];
    ENTITY_TYPE* pLastDamageEntity;
    BYTE m_nRadioStation;
    BYTE m_nRainHitCount;
    BYTE m_nSoundIndex;
    BYTE m_SelectedWeapon;
    BYTE byteHorn2;
    BYTE _pad515[3];
    BYTE m_nHornPattern;
    BYTE m_NoHornCount;
    BYTE ComedyControlsState;
    BYTE m_hassleStatus;
    BYTE StoredCollPolys[2][0x2c];
    BYTE m_storedCollisionLighting[4];
    void* m_fxSysEngOverheat;
    void* m_fxSysEngFire;
    void* m_fxSysHeliDust;
    DWORD m_nRenderLightFlags;
    void* pCustomPlateTexture;
    float fSteer;
    int m_baseVehicleType;
    int m_vehicleType;
    short m_remapTxdIndex;
    short m_newRemapTxdIndex;
    void* m_pRemapTexture;
    // cars, bikes and trains have their own fields from here on, the pads hide them
    float fWheelDamageEffect;
    union
    {
        float fTrainSpeed;
        struct
        {
            BYTE m_Engine;
            BYTE bCarWheelPopped[4];
            DWORD dwDoorsDamage;
        };
    };
    BYTE byteRearDoorsDamage[2];
    BYTE _pad5af;
    DWORD dwLightsDamage;
    DWORD dwPanelsDamage;
    BYTE _pad5b8[28];
    VEHICLE_TYPE* pNextCarriage;
    BYTE _pad5d8[112];
    float fBikeLean;
    float fBikeLeanTarget;
    BYTE _pad650[12];
    BYTE bBikeWheelPopped[2];
    BYTE _pad65e[526];
    DWORD dwHydraThrusters;
    BYTE _pad870[220];
    float fTankRotX;
    float fTankRotY;
};
#pragma pack(pop)

STATIC_ASSERT(offsetof(ENTITY_TYPE, mat) == 0x14);
STATIC_ASSERT(offsetof(ENTITY_TYPE, nModelIndex) == 0x22);
STATIC_ASSERT(offsetof(ENTITY_TYPE, byteInterior) == 0x2f);
STATIC_ASSERT(offsetof(ENTITY_TYPE, nControlFlags) == 0x36);
STATIC_ASSERT(offsetof(ENTITY_TYPE, dwPhysicalFlags) == 0x40);
STATIC_ASSERT(offsetof(ENTITY_TYPE, vecMoveSpeed) == 0x44);
STATIC_ASSERT(offsetof(ENTITY_TYPE, dwMovingList) == 0xb4);
STATIC_ASSERT(sizeof(ENTITY_TYPE) == 0xb8);
STATIC_ASSERT(offsetof(GameCollision, data) == 0x2c);
STATIC_ASSERT(offsetof(GameModelInfo, flags) == 0x12);
STATIC_ASSERT(offsetof(GameModelInfo, drawDistance) == 0x18);
STATIC_ASSERT(sizeof(GameModelInfo) == 0x20);
STATIC_ASSERT(sizeof(GamePedModelInfo) == 0x44);
STATIC_ASSERT(sizeof(PED_TASKS_TYPE) == 0x30);
STATIC_ASSERT(offsetof(GameObjectInstance, model) == 0x1c);
STATIC_ASSERT(offsetof(GameCam, source) == 0x19c);
STATIC_ASSERT(offsetof(GameRwTexture, name) == 0x10);
STATIC_ASSERT(offsetof(GameRwTexture, filterAddressing) == 0x50);
STATIC_ASSERT(sizeof(GameRwMaterial) == 0x18);
STATIC_ASSERT(offsetof(GameRwGeometry, materialCount) == 0x24);
STATIC_ASSERT(offsetof(GameRwGeometry, effects) == 0x78);
STATIC_ASSERT(offsetof(GameRwAtomic, geometry) == 0x18);
STATIC_ASSERT(offsetof(GameRwAtomic, renderCallback) == 0x48);
STATIC_ASSERT(offsetof(GameAnimInterpolator, frames) == 0x4c);
STATIC_ASSERT(sizeof(GameLightEffect) == 56);
STATIC_ASSERT(sizeof(GameEscalatorEffect) == 53);
STATIC_ASSERT(sizeof(WEAPON_SLOT_TYPE) == 28);
STATIC_ASSERT(offsetof(PED_TYPE, dwStateFlags) == 0x46c);
STATIC_ASSERT(offsetof(PED_TYPE, Tasks) == 0x47c);
STATIC_ASSERT(offsetof(PED_TYPE, m_aPedFrames) == 0x488);
STATIC_ASSERT(offsetof(PED_TYPE, m_pbGogglesEffect) == 0x500);
STATIC_ASSERT(offsetof(PED_TYPE, dwAction) == 0x530);
STATIC_ASSERT(offsetof(PED_TYPE, fHealth) == 0x540);
STATIC_ASSERT(offsetof(PED_TYPE, fRotation1) == 0x558);
STATIC_ASSERT(offsetof(PED_TYPE, pContactVehicle) == 0x568);
STATIC_ASSERT(offsetof(PED_TYPE, pContactEntity) == 0x584);
STATIC_ASSERT(offsetof(PED_TYPE, pVehicle) == 0x58c);
STATIC_ASSERT(offsetof(PED_TYPE, dwPedType) == 0x598);
STATIC_ASSERT(offsetof(PED_TYPE, WeaponSlots) == 0x5a0);
STATIC_ASSERT(offsetof(PED_TYPE, byteCurWeaponSlot) == 0x718);
STATIC_ASSERT(offsetof(PED_TYPE, pFireObject) == 0x730);
STATIC_ASSERT(offsetof(PED_TYPE, dwWeaponUsed) == 0x760);
STATIC_ASSERT(offsetof(PED_TYPE, pTarget) == 0x79c);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, byteHorn) == 0x1f6);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, byteVehicleFlags) == 0x428);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, byteColor1) == 0x434);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, wAlarmState) == 0x45c);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, pDriver) == 0x460);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, byteMaxPassengers) == 0x488);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, pFireObject) == 0x490);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, byteLightFlags) == 0x4a8);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, fDirtLevel) == 0x4b0);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, fHealth) == 0x4c0);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, dwDoorsLocked) == 0x4f8);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, byteHorn2) == 0x514);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, fTrainSpeed) == 0x5a4);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, dwDoorsDamage) == 0x5a9);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, dwLightsDamage) == 0x5b0);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, pNextCarriage) == 0x5d4);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, fBikeLean) == 0x648);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, bBikeWheelPopped) == 0x65c);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, dwHydraThrusters) == 0x86c);
STATIC_ASSERT(offsetof(VEHICLE_TYPE, fTankRotX) == 0x94c);

#endif // COMMON_H
