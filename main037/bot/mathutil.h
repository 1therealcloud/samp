/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		mathutil.h
	desc:
		Vector and quaternion helpers

*/

#ifndef SAMPBOT_MATHUTIL_H
#define SAMPBOT_MATHUTIL_H

//----------------------------------------------------

bool IsValidNormal(VECTOR *vec);
bool IsValidPosition(VECTOR *vec);
bool IsValidVelocity(VECTOR *vec);
float VectorMagnitude(VECTOR *vec);
float VectorSquareMagnitude(VECTOR *vec);
void CrossProduct(VECTOR *vecOut, VECTOR *vecA, VECTOR *vecB);
void ProjectMatrix(VECTOR *vecOut, MATRIX4X4 *mat, VECTOR *vecPos);

void MatrixToQuat(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22, float *w, float *x, float *y, float *z);
void QuatToMatrix(float w, float x, float y, float z, float *m00, float *m01, float *m02, float *m10, float *m11, float *m12, float *m20, float *m21, float *m22);
void MatrixToQuaternion(MATRIX4X4 *mat, QUATERNION *quat);
void QuaternionToMatrix(QUATERNION *quat, MATRIX4X4 *mat);
void EulerToQuaternion(VECTOR *vecRot, QUATERNION *quat);
void QuaternionToEuler(QUATERNION *quat, VECTOR *vecRot);
void RotationMatrix(MATRIX4X4 *mat, float x, float y, float z);

//----------------------------------------------------

#endif
