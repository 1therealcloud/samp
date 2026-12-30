#include "game/modelvector.h"

#include <math.h>

float ModelDotProduct(const VECTOR* a, const VECTOR* b)
{
    return a->X * b->X + a->Y * b->Y + a->Z * b->Z;
}

void ModelCrossProduct(VECTOR* result, const VECTOR* a, const VECTOR* b)
{
    float yz = a->Y * b->Z;
    float zy = a->Z * b->Y;
    result->X = yz - zy;
    float zx = a->Z * b->X;
    float xz = a->X * b->Z;
    result->Y = zx - xz;
    float xy = a->X * b->Y;
    float yx = a->Y * b->X;
    result->Z = xy - yx;
}

void ModelSubtract(VECTOR* result, const VECTOR* a, const VECTOR* b)
{
    result->X = a->X - b->X;
    result->Y = a->Y - b->Y;
    result->Z = a->Z - b->Z;
}

void ModelAdd(VECTOR* result, const VECTOR* a, const VECTOR* b)
{
    result->X = a->X + b->X;
    result->Y = a->Y + b->Y;
    result->Z = a->Z + b->Z;
}

float ModelLength(const VECTOR* value)
{
    return (float)sqrt(value->Z * value->Z + value->Y * value->Y + value->X * value->X);
}

void ModelNormalize(VECTOR* result, const VECTOR* value)
{
    float scale = 1.0f / ModelLength(value);
    result->X = scale * value->X;
    result->Y = scale * value->Y;
    result->Z = scale * value->Z;
}
