#ifndef KDFF_COLLISION_H
#define KDFF_COLLISION_H

#include "geometry.h"

#pragma pack(push, 1)
struct ColHeader
{
    unsigned int Magic, Size;
    char Name[20];
    unsigned short ModelId, Unknown1e;
    CVector Min, Max, Center;
    float Radius;
    unsigned short SphereCount, BoxCount, FaceCount;
    unsigned char LineCount, Unknown4f;
    unsigned int Flags;
    unsigned int SphereOffset, BoxOffset, LineOffset, VertexOffset, FaceOffset, PlaneOffset;
    unsigned int ShadowFaceCount, ShadowVertexOffset, ShadowFaceOffset;
};
struct ColFace
{
    unsigned short a, b, c;
    unsigned char Material, Light;
};
struct ColVertex
{
    short x, y, z;
};
struct ColBox
{
    CVector Min, Max;
    unsigned char Material, Flags, Brightness, Light;
};
struct ColSphere
{
    CVector Center;
    float Radius;
    unsigned char Material, Flags, Brightness, Light;
};
struct ColGroup
{
    CVector Min, Max;
    unsigned short First, Last;
};
class CColModel
{
public:
    ColHeader Header;
    CPointerArray<ColBox> Boxes;
    CPointerArray<ColSphere> Spheres;
    ColFace* Faces;
    unsigned int FaceCount;
    ColVertex* Vertices;
    unsigned int VertexCount;
    void* Groups;
    unsigned int GroupCount;

    // 0x00002350
    CColModel()
    {
        memset(&Header, 0, sizeof(Header));
        Header.Unknown1e = 0xffff;
        Header.Magic = 0x334c4f43;
        Faces = 0;
        FaceCount = 0;
        Vertices = 0;
        VertexCount = 0;
        GroupCount = 0;
        // Groups is not initialized
    }
    // 0x000023b0, implicit destructor

    // 0x000010a0
    int GetGeometryBounds(CGeometry* Geometry, CVector* Min, CVector* Max);
    // 0x000011a0
    int GenerateEmpty(CGeometry* Geometry);
    // 0x000011d0
    int GenerateFaces(CGeometry* Geometry);
    // 0x000015c0
    int GenerateBox(CGeometry* Geometry);
    void Clear();
    int Read(CMemoryStream* Input);
    int GenerateSphere(CGeometry* Geometry);
    void Offset(CVector* Value);
    int GenerateGroups();
    // 0x00001360
    int Save(const char* FileName, const char* ModelName);
};
#pragma pack(pop)

#endif
