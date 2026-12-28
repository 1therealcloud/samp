/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		mathutil.cpp
	desc:
		Vector and quaternion helpers

*/

#include "main.h"
#include <float.h>

#ifdef WIN32
#define copysign _copysign
#endif

//----------------------------------------------------
// 0x48ed50

bool IsValidPosition(VECTOR *vec)
{
	if (vec->X < 20000.0f && vec->X > -20000.0f &&
		vec->Y < 20000.0f && vec->Y > -20000.0f &&
		vec->Z < 200000.0f && vec->Z > -1000.0f) return true;
	return false;
}

//----------------------------------------------------
// 0x48edc0

bool IsValidVelocity(VECTOR *vec)
{
	if (vec->X < 100.0f && vec->X > -100.0f &&
		vec->Y < 100.0f && vec->Y > -100.0f &&
		vec->Z < 100.0f && vec->Z > -100.0f) return true;
	return false;
}

//----------------------------------------------------
// 0x48ee30

float VectorMagnitude(VECTOR *vec)
{
	float fZ = vec->Z;
	float fY = vec->Y;
	float fX = vec->X;
	return (float)sqrt(fX * fX + fY * fY + fZ * fZ);
}

//----------------------------------------------------
// 0x48ee60

void MatrixToQuat(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22, float *w, float *x, float *y, float *z)
{
	double qw, qx, qy, qz;
	float fTmp;

	fTmp = m00 + m11 + m22 + 1.0f;
	if (fTmp < 0.0f) fTmp = 0.0f;
	qw = sqrt(fTmp) * 0.5f;
	fTmp = 1.0f + m00 - m11 - m22;
	if (fTmp < 0.0f) fTmp = 0.0f;
	qx = sqrt(fTmp) * 0.5f;
	fTmp = 1.0f - m00 + m11 - m22;
	if (fTmp < 0.0f) fTmp = 0.0f;
	qy = sqrt(fTmp) * 0.5f;
	fTmp = 1.0f - m00 - m11 + m22;
	if (fTmp < 0.0f) fTmp = 0.0f;
	qz = sqrt(fTmp) * 0.5f;

	if (qw < 0.0) qw = 0.0;
	if (qx < 0.0) qx = 0.0;
	if (qy < 0.0) qy = 0.0;
	if (qz < 0.0) qz = 0.0;

	qx = copysign(qx, m21 - m12);
	qy = copysign(qy, m02 - m20);
	qz = copysign(qz, m10 - m01);

	*w = (float)qw;
	*x = (float)qx;
	*y = (float)qy;
	*z = (float)qz;
}

//----------------------------------------------------
// 0x48f000

void QuatToMatrix(float w, float x, float y, float z, float *m00, float *m01, float *m02, float *m10, float *m11, float *m12, float *m20, float *m21, float *m22)
{
	double sqw = (float)((double)w * w);
	double sqx = (float)((double)x * x);
	double sqy = (float)((double)y * y);
	double sqz = (float)((double)z * z);
	*m00 = (float)(sqx - sqy - sqz + sqw);
	*m11 = (float)(-sqx + sqy - sqz + sqw);
	*m22 = (float)(-sqx - sqy + sqz + sqw);

	float tmp1 = x * y;
	float tmp2 = z * w;
	*m10 = 2.0f * (tmp1 + tmp2);
	*m01 = 2.0f * (tmp1 - tmp2);

	tmp1 = x * z;
	tmp2 = y * w;
	*m20 = 2.0f * (tmp1 - tmp2);
	*m02 = 2.0f * (tmp1 + tmp2);
	tmp1 = y * z;
	tmp2 = x * w;
	*m21 = 2.0f * (tmp1 + tmp2);
	*m12 = 2.0f * (tmp1 - tmp2);
}

//----------------------------------------------------
// 0x48f0d0

void MatrixToQuaternion(MATRIX4X4 *mat, QUATERNION *quat)
{
	MatrixToQuat(mat->right.X, mat->right.Y, mat->right.Z,
		mat->up.X, mat->up.Y, mat->up.Z,
		mat->at.X, mat->at.Y, mat->at.Z,
		&quat->w, &quat->x, &quat->y, &quat->z);
}

//----------------------------------------------------
// 0x48f120

void QuaternionToMatrix(QUATERNION *quat, MATRIX4X4 *mat)
{
	QuatToMatrix(quat->w, quat->x, quat->y, quat->z,
		&mat->right.X, &mat->right.Y, &mat->right.Z,
		&mat->up.X, &mat->up.Y, &mat->up.Z,
		&mat->at.X, &mat->at.Y, &mat->at.Z);
}

//----------------------------------------------------
// 0x48f170

float VectorSquareMagnitude(VECTOR *vec)
{
	float fZ = vec->Z;
	float fY = vec->Y;
	float fX = vec->X;
	return fX * fX + fY * fY + fZ * fZ;
}
