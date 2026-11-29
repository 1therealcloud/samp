#include "collision.h"

#include <stdlib.h>
#include <string.h>

CColModel::CColModel() : Faces(0), FaceCount(0), Vertices(0), VertexCount(0), GroupCount(0)
{
    memset(&Header, 0, sizeof(Header));
    Header.Unknown1e = 0xffff;
    Header.Magic = 0x334c4f43;
    // Native constructor leaves Groups untouched while GroupCount is zero.
}

CColModel::~CColModel()
{
    for (unsigned int i = 0; i < Spheres.Count; ++i)
        free(Spheres.Get(i));
    for (unsigned int i = 0; i < Boxes.Count; ++i)
        free(Boxes.Get(i));
    Spheres.Resize(0);
    Boxes.Resize(0);
    free(Faces);
    free(Vertices);
}

bool CColModel::GenerateEmpty(const CGeometry* Geometry)
{
    GetGeometryBounds(Geometry, &Header.Min, &Header.Max);
    Header.Center = Geometry->Center;
    Header.Radius = Geometry->Radius;
    return true;
}

bool CColModel::GenerateFaces(const CGeometry* Geometry)
{
    GetGeometryBounds(Geometry, &Header.Min, &Header.Max);
    Header.Center = Geometry->Center;
    Header.Radius = Geometry->Radius;
    if (!Geometry->HasVertices || Geometry->TriangleCount > 0xffff)
        return false;
    if (Faces)
    {
        free(Faces);
        Faces = 0;
    }
    Faces = static_cast<ColFace*>(calloc(Geometry->TriangleCount, 8));
    FaceCount = Geometry->TriangleCount;
    for (unsigned int i = 0; i < Geometry->TriangleCount; ++i)
    {
        Faces[i].a = Geometry->Triangles[i].Vertex3;
        Faces[i].b = Geometry->Triangles[i].Vertex1;
        Faces[i].c = Geometry->Triangles[i].Vertex2;
        Faces[i].Material = 0;
        Faces[i].Light = 0xff;
    }
    if (Vertices)
    {
        free(Vertices);
        Vertices = 0;
    }
    Vertices = static_cast<ColVertex*>(calloc(Geometry->VertexCount, 6));
    VertexCount = Geometry->VertexCount;
    for (unsigned int i = 0; i < Geometry->VertexCount; ++i)
    {
        // Native x87 product goes directly into CRT _ftol2 (truncate).
        int x = static_cast<int>(Geometry->Vertices[i].x * 128.0f);
        int y = static_cast<int>(Geometry->Vertices[i].y * 128.0f);
        int z = static_cast<int>(Geometry->Vertices[i].z * 128.0f);
        if (x < -32768 || x > 32767 || y < -32768 || y > 32767 || z < -32768 || z > 32767)
            return false;
        Vertices[i].x = static_cast<short>(x);
        Vertices[i].y = static_cast<short>(y);
        Vertices[i].z = static_cast<short>(z);
    }
    return true;
}

bool CColModel::GenerateBox(const CGeometry* Geometry)
{
    GetGeometryBounds(Geometry, &Header.Min, &Header.Max);
    Header.Center = Geometry->Center;
    Header.Radius = Geometry->Radius;
    ColBox* Box = static_cast<ColBox*>(calloc(1, sizeof(ColBox)));
    Box->Min = Header.Min;
    Box->Max = Header.Max;
    Box->Brightness = 0xff;
    Box->Light = 0xff;
    Box->Material = 0;
    Boxes.Add(Box);
    return true;
}

bool CColModel::Save(const char* FileName, const char* ModelName)
{
    CMemoryStream Output;
    const size_t nameLength = strnlen(ModelName, sizeof(Header.Name));
    memset(Header.Name, 0, sizeof(Header.Name));
    memcpy(Header.Name, ModelName, nameLength);
    Header.Size = 0x74;
    Output.Write(&Header, 0x78);
    unsigned int i;
    unsigned int Count = Spheres.Count;
    if (Count)
    {
        unsigned int Offset = Output.Position - 4;
        Header.SphereCount = static_cast<unsigned short>(Count);
        for (i = 0; i < Count; ++i)
            if (Spheres.Get(i))
                Output.Write(Spheres.Get(i), 20);
        Header.Size += Output.Position - Offset - 4;
        Header.SphereOffset = Offset;
    }
    Count = Boxes.Count;
    if (Count)
    {
        unsigned int Offset = Output.Position - 4;
        Header.BoxCount = static_cast<unsigned short>(Count);
        for (i = 0; i < Count; ++i)
            if (Boxes.Get(i))
                Output.Write(Boxes.Get(i), 28);
        Header.Size += Output.Position - Offset - 4;
        Header.BoxOffset = Offset;
    }
    if (GroupCount)
    {
        unsigned int Start = Output.Position;
        Header.Flags |= 8;
        Output.Write(Groups, GroupCount * 28);
        Header.Size += Output.Position - Start;
        Output.Write(&GroupCount, 4);
        Header.Size += 4;
    }
    if (FaceCount)
    {
        Header.FaceCount = static_cast<unsigned short>(FaceCount);
        unsigned int Offset = Output.Position - 4;
        Output.Write(Faces, FaceCount * 8);
        Header.FaceOffset = Offset;
        Header.Size += Output.Position - Offset - 4;
    }
    if (VertexCount)
    {
        unsigned int Offset = Output.Position - 4;
        Output.Write(Vertices, VertexCount * 6);
        Header.VertexOffset = Offset;
        Header.Size += Output.Position - Offset - 4;
    }
    Output.Position = 0;
    Output.End = false;
    Output.Write(&Header, 0x78);
    return Output.Save(FileName) != 0;
}
