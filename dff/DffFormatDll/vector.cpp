#include "vector.h"

#include <math.h>

// 0x00002c50
float DotProduct(const CVector* A, const CVector* B)
{
    return A->x * B->x + A->y * B->y + A->z * B->z;
}

// 0x00002c70
void CrossProduct(CVector* Result, const CVector* A, const CVector* B)
{
    float YZ = A->y * B->z;
    float ZY = A->z * B->y;
    Result->x = YZ - ZY;
    float ZX = A->z * B->x;
    float XZ = A->x * B->z;
    Result->y = ZX - XZ;
    float XY = A->x * B->y;
    float YX = A->y * B->x;
    Result->z = XY - YX;
}

// 0x00002cb0
void Subtract(CVector* Result, const CVector* A, const CVector* B)
{
    Result->x = A->x - B->x;
    Result->y = A->y - B->y;
    Result->z = A->z - B->z;
}

// 0x00002ce0
void Add(CVector* Result, const CVector* A, const CVector* B)
{
    Result->x = A->x + B->x;
    Result->y = A->y + B->y;
    Result->z = A->z + B->z;
}

// 0x00002d10
void Normalize(CVector* Result, const CVector* Value)
{
    float Scale = 1.0f / static_cast<float>(sqrt(Value->z * Value->z + Value->y * Value->y + Value->x * Value->x));
    Result->x = Scale * Value->x;
    Result->y = Scale * Value->y;
    Result->z = Scale * Value->z;
}

// a guess: nothing calls it, but the originals were linked with dead functions like this
float Distance(const CVector* A, const CVector* B)
{
    CVector Delta;
    Subtract(&Delta, A, B);
    return static_cast<float>(sqrt(DotProduct(&Delta, &Delta)));
}
