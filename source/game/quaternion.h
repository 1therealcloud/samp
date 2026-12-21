#ifndef SAMP_GAME_QUATERNION_H
#define SAMP_GAME_QUATERNION_H
#include "game/entity.h"
struct GameQuaternion
{
    float w, x, y, z;
};
// 0x000b4d50
void GameQuaternionFromMatrix(const CMatrix* matrix, GameQuaternion* out);
// 0x000b5040
void GameQuaternionNormalize(GameQuaternion* quaternion);
// Writes the nine basis floats only; position and padding remain untouched.
// 0x000b4e40
void GameQuaternionToMatrixBody(const GameQuaternion* quaternion, CMatrix* matrix);
// Native forwarding entry.
// 0x000b4fb0
void GameQuaternionToMatrix(const GameQuaternion* quaternion, CMatrix* matrix);
// 0x001181a8
#if !defined(MATCHING)
extern const float g_quaternionMatrixTwo;
#else
#define g_quaternionMatrixTwo 2.0f
#endif
// 0x00117b9c
#if !defined(MATCHING)
extern const float g_quaternionMatrixOne;
#else
#define g_quaternionMatrixOne 1.0f
#endif
// 0x000b4fc0
void GameQuaternionSlerp(GameQuaternion* out, const GameQuaternion* from, const GameQuaternion* to, float amount);
// 0x000b50a0
void GameQuaternionFromEuler(const CVector* angles, GameQuaternion* quaternion);
// 0x000b5160
void GameQuaternionToEuler(const GameQuaternion* quaternion, CVector* angles);
// Shared native constant, existing storage in game/textdraw.cpp.
// 0x00117884
#if !defined(MATCHING)
extern const float g_textDrawHalf;
#else
#define g_textDrawHalf 0.5f
#endif
// 0x0011d7c8
#if !defined(MATCHING)
extern const float g_quaternionEulerNegativeTwo;
#else
#define g_quaternionEulerNegativeTwo -2.0f
#endif
// Scalar-component conversion; no implicit normalization.
// 0x000b4a50
void GameQuaternionComponentsToMatrix(float w, float x, float y, float z, float* m00, float* m01, float* m02, float* m10, float* m11, float* m12, float* m20, float* m21,
                                      float* m22);
// Native adapter to the scalar-component builder; no implicit normalization.
// 0x000b65c0
void GameQuaternionToMatrixComponents(const GameQuaternion* quaternion, CMatrix* matrix);
// 0x000b48b0
void GameMatrixComponentsToQuaternion(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22, float* w, float* x, float* y, float* z);
// 0x000b4df0
void GameQuaternionFromMatrixComponents(const CMatrix* matrix, GameQuaternion* out);
// 0x000b4b60
void GameQuaternionFromVectors(GameQuaternion* out, const CVector* from, const CVector* to);
// 0x0011f588
#if !defined(MATCHING)
extern const float g_quaternionOppositeThreshold;
#else
#define g_quaternionOppositeThreshold 0.0001f
#endif
#endif

// Shared original double1 storage from ped code.
// 0x0011a928
#if !defined(MATCHING)
extern const double g_pedParachuteOne;
#else
#define g_pedParachuteOne 1.0
#endif
// Native double scalar helper; saturation intentionally uses FSIN, not copysign.
// 0x0009d040
void GameQuaternionDoubleToEuler(double x, double y, double z, double w, double* roll, double* pitch, double* yaw);

// No near-opposite fallback; input snapshot precedes output and normalization.
// 0x000b6530
void GameQuaternionFromVectorsHalf(GameQuaternion* out, const CVector* from, const CVector* to);

// x squared plus y squared plus z squared then w squared.
// 0x000b4cc0
float GameQuaternionLengthSquared(const GameQuaternion* quaternion);

// 0x000b4da0
void GameQuaternionFromMatrixComponents4DA0(const CMatrix* matrix, GameQuaternion* out);
// 0x000b4f60
void GameQuaternionToMatrixComponents4F60(const GameQuaternion* quaternion, CMatrix* matrix);
