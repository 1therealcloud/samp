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
// not used by the server

bool IsValidNormal(VECTOR *vec)
{
	if (vec->X <= 1.0f && vec->X >= -1.0f &&
		vec->Y <= 1.0f && vec->Y >= -1.0f &&
		vec->Z <= 1.0f && vec->Z >= -1.0f) return true;
	return false;
}

//----------------------------------------------------
// 0x4896b0

bool IsValidPosition(VECTOR *vec)
{
	if (vec->X < 20000.0f && vec->X > -20000.0f &&
		vec->Y < 20000.0f && vec->Y > -20000.0f &&
		vec->Z < 200000.0f && vec->Z > -1000.0f) return true;
	return false;
}

//----------------------------------------------------
// 0x489720

bool IsValidVelocity(VECTOR *vec)
{
	if (vec->X < 100.0f && vec->X > -100.0f &&
		vec->Y < 100.0f && vec->Y > -100.0f &&
		vec->Z < 100.0f && vec->Z > -100.0f) return true;
	return false;
}

//----------------------------------------------------
// 0x489790

float VectorMagnitude(VECTOR *vec)
{
	return (float)sqrt(vec->X * vec->X + vec->Y * vec->Y + vec->Z * vec->Z);
}

//----------------------------------------------------
// not used by the server

void CrossProduct(VECTOR *vecOut, VECTOR *vecA, VECTOR *vecB)
{
	vecOut->X = vecA->Y * vecB->Z - vecA->Z * vecB->Y;
	vecOut->Y = vecA->Z * vecB->X - vecA->X * vecB->Z;
	vecOut->Z = vecA->X * vecB->Y - vecA->Y * vecB->X;
}

//----------------------------------------------------
// not used by the server

void ProjectMatrix(VECTOR *vecOut, MATRIX4X4 *mat, VECTOR *vecPos)
{
	vecOut->X = mat->pos.X + (mat->at.X * vecPos->Z + mat->up.X * vecPos->Y + mat->right.X * vecPos->X);
	vecOut->Y = mat->at.Y * vecPos->Z + mat->right.Y * vecPos->X + mat->up.Y * vecPos->Y + mat->pos.Y;
	vecOut->Z = mat->at.Z * vecPos->Z + mat->right.Z * vecPos->X + mat->up.Z * vecPos->Y + mat->pos.Z;
}

//----------------------------------------------------
// 0x4897c0

void MatrixToQuat(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22, float *w, float *x, float *y, float *z)
{
	double qw, qx, qy, qz;
	float fTmp;

	fTmp = 1.0f + m00 + m11 + m22;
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
// 0x489960

void QuatToMatrix(float w, float x, float y, float z, float *m00, float *m01, float *m02, float *m10, float *m11, float *m12, float *m20, float *m21, float *m22)
{
	double sqw = (double)w * w;
	double sqx = (double)x * x;
	double sqy = (double)y * y;
	double sqz = (double)z * z;
	*m00 = (float)(sqx - sqy - sqz + sqw);
	*m11 = (float)(-sqx + sqy - sqz + sqw);
	*m22 = (float)(-sqx - sqy + sqz + sqw);

	double tmp1 = (double)x * y;
	double tmp2 = (double)z * w;
	*m10 = (float)(2.0 * (tmp1 + tmp2));
	*m01 = (float)(2.0 * (tmp1 - tmp2));

	tmp1 = (double)x * z;
	tmp2 = (double)y * w;
	*m20 = (float)(2.0 * (tmp1 - tmp2));
	*m02 = (float)(2.0 * (tmp1 + tmp2));
	tmp1 = (double)y * z;
	tmp2 = (double)x * w;
	*m21 = (float)(2.0 * (tmp1 + tmp2));
	*m12 = (float)(2.0 * (tmp1 - tmp2));
}

//----------------------------------------------------
// 0x489a30

void MatrixToQuaternion(MATRIX4X4 *mat, QUATERNION *quat)
{
	MatrixToQuat(mat->right.X, mat->right.Y, mat->right.Z,
		mat->up.X, mat->up.Y, mat->up.Z,
		mat->at.X, mat->at.Y, mat->at.Z,
		&quat->w, &quat->x, &quat->y, &quat->z);
}

//----------------------------------------------------
// 0x489a80

void QuaternionToMatrix(QUATERNION *quat, MATRIX4X4 *mat)
{
	QuatToMatrix(quat->w, quat->x, quat->y, quat->z,
		&mat->right.X, &mat->right.Y, &mat->right.Z,
		&mat->up.X, &mat->up.Y, &mat->up.Z,
		&mat->at.X, &mat->at.Y, &mat->at.Z);
}

//----------------------------------------------------
// not used by the server

void EulerToQuaternion(VECTOR *vecRot, QUATERNION *quat)
{
	float c1 = cosf(vecRot->Z * 0.5f);
	float c2 = cosf(vecRot->Y * 0.5f);
	float c3 = cosf(vecRot->X * 0.5f);
	float s1 = sinf(vecRot->Z * 0.5f);
	float s2 = sinf(vecRot->Y * 0.5f);
	float s3 = sinf(vecRot->X * 0.5f);

	quat->w = c1 * c2 * c3 + s1 * s2 * s3;
	quat->x = c1 * c2 * s3 - s1 * s2 * c3;
	quat->y = c1 * s2 * c3 + s1 * c2 * s3;
	quat->z = c3 * (s1 * c2) - c1 * s2 * s3;
}

//----------------------------------------------------
// not used by the server

void QuaternionToEuler(QUATERNION *quat, VECTOR *vecRot)
{
	float sqw = quat->w * quat->w;
	float sqx = quat->x * quat->x;
	float sqy = quat->y * quat->y;
	float sqz = quat->z * quat->z;

	vecRot->X = atan2f(2.0f * (quat->x * quat->y + quat->z * quat->w), sqx - sqy - sqz + sqw);
	vecRot->Y = asinf(-2.0f * (quat->x * quat->z - quat->y * quat->w));
	vecRot->Z = atan2f(2.0f * (quat->y * quat->z + quat->x * quat->w), -sqx - sqy + sqz + sqw);
}

//----------------------------------------------------
// not used by the server

void RotationMatrix(MATRIX4X4 *mat, float x, float y, float z)
{
	float cx = cosf(x);
	float sx = sinf(x);
	float cy = cosf(y);
	float sy = sinf(y);
	float cz = cosf(z);
	float sz = sinf(z);

	mat->right.X = cy * cz - sx * sz * sy;
	mat->right.Y = sx * cz * sy + cy * sz;
	mat->right.Z = -(sy * cx);
	mat->up.X = -(sz * cx);
	mat->up.Y = cx * cz;
	mat->up.Z = sx;
	mat->at.X = sx * sz * cy + cz * sy;
	mat->at.Y = sz * sy - cz * sx * cy;
	mat->at.Z = cy * cx;
}

//----------------------------------------------------
// 0x489ad0

float VectorSquareMagnitude(VECTOR *vec)
{
	return vec->X * vec->X + vec->Y * vec->Y + vec->Z * vec->Z;
}
