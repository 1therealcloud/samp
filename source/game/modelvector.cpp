#include "game/modelvector.h"

#include <math.h>

// 0.3.7 only: the normals of a model are not rebuilt in 0.3.DL
#if !defined(DL_BUILD)
float ModelDotProduct(const CVector* a, const CVector* b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

void ModelCrossProduct(CVector* result, const CVector* a, const CVector* b)
{
    float yz = a->y * b->z;
    float zy = a->z * b->y;
    result->x = yz - zy;
    float zx = a->z * b->x;
    float xz = a->x * b->z;
    result->y = zx - xz;
    float xy = a->x * b->y;
    float yx = a->y * b->x;
    result->z = xy - yx;
}

void ModelSubtract(CVector* result, const CVector* a, const CVector* b)
{
    result->x = a->x - b->x;
    result->y = a->y - b->y;
    result->z = a->z - b->z;
}

void ModelAdd(CVector* result, const CVector* a, const CVector* b)
{
    result->x = a->x + b->x;
    result->y = a->y + b->y;
    result->z = a->z + b->z;
}

float ModelLength(const CVector* value)
{
    return (float)sqrt(value->z * value->z + value->y * value->y + value->x * value->x);
}

void ModelNormalize(CVector* result, const CVector* value)
{
    float scale = 1.0f / ModelLength(value);
    result->x = scale * value->x;
    result->y = scale * value->y;
    result->z = scale * value->z;
}
#endif // DL_BUILD
