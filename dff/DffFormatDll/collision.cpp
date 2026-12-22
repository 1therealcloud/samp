#include "collision.h"

#include <stdlib.h>
#include <string.h>

// 0x000010a0
int CColModel::GetGeometryBounds(CGeometry* Geometry, CVector* Min, CVector* Max)
{
    Min->x = 100000.0f;
    Min->y = 100000.0f;
    Min->z = 100000.0f;
    Max->x = -100000.0f;
    Max->y = -100000.0f;
    Max->z = -100000.0f;
    if (!Geometry->Morph.Vertices)
        return 0;
    int i = 0;
    while (i != Geometry->VertexCount)
    {
        if (Geometry->Morph.Vertices[i].x < Min->x)
            Min->x = Geometry->Morph.Vertices[i].x;
        if (Geometry->Morph.Vertices[i].y < Min->y)
            Min->y = Geometry->Morph.Vertices[i].y;
        if (Geometry->Morph.Vertices[i].z < Min->z)
            Min->z = Geometry->Morph.Vertices[i].z;
        if (Geometry->Morph.Vertices[i].x > Max->x)
            Max->x = Geometry->Morph.Vertices[i].x;
        if (Geometry->Morph.Vertices[i].y > Max->y)
            Max->y = Geometry->Morph.Vertices[i].y;
        if (Geometry->Morph.Vertices[i].z > Max->z)
            Max->z = Geometry->Morph.Vertices[i].z;
        i++;
    }
    return 1;
}

// 0x000011a0
int CColModel::GenerateEmpty(CGeometry* Geometry)
{
    GetGeometryBounds(Geometry, &Header.Min, &Header.Max);
    Header.Radius = Geometry->Morph.Radius;
    return 1;
}

// 0x000011d0
int CColModel::GenerateFaces(CGeometry* Geometry)
{
    GetGeometryBounds(Geometry, &Header.Min, &Header.Max);
    Header.Radius = Geometry->Morph.Radius;
    if (Geometry->Morph.HasVertices)
    {
        if (Faces)
        {
            free(Faces);
            Faces = 0;
        }
        Faces = static_cast<ColFace*>(calloc(Geometry->TriangleCount, 8));
        FaceCount = Geometry->TriangleCount;
        for (unsigned int i = 0; i != Geometry->TriangleCount; i++)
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
        for (unsigned int i = 0; i != Geometry->VertexCount; i++)
        {
            // Native x87 product goes directly into CRT _ftol2 (truncate).
            Vertices[i].x = static_cast<short>(static_cast<int>(Geometry->Morph.Vertices[i].x * 128.0f));
            Vertices[i].y = static_cast<short>(static_cast<int>(Geometry->Morph.Vertices[i].y * 128.0f));
            Vertices[i].z = static_cast<short>(static_cast<int>(Geometry->Morph.Vertices[i].z * 128.0f));
        }
        return 1;
    }
    return 0;
}

// 0x00001360
int CColModel::Save(const char* FileName, const char* ModelName)
{
    CMemoryStream Output;
    strncpy(Header.Name, ModelName, 20);
    Header.Size = 0x74;
    Output.Write(&Header, 0x78);
    unsigned int i;
    unsigned int Count = Spheres.Count;
    if (Count)
    {
        unsigned int Offset = Output.Position - 4;
        Header.SphereCount = static_cast<unsigned short>(Count);
        for (i = 0; i != Count; i++)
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
        for (i = 0; i != Count; i++)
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
        Output.WriteUInt(GroupCount);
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
    Output.Rewind();
    Output.Write(&Header, 0x78);
    Output.Save(FileName);
    // Original writer ignores the underlying file-save result.
    return 1;
}

// 0x000015c0
int CColModel::GenerateBox(CGeometry* Geometry)
{
    GetGeometryBounds(Geometry, &Header.Min, &Header.Max);
    Header.Radius = Geometry->Morph.Radius;
    ColBox* Box = static_cast<ColBox*>(calloc(1, sizeof(ColBox)));
    Box->Min = Header.Min;
    Box->Max = Header.Max;
    Box->Brightness = 0xff;
    Box->Light = 0xff;
    Box->Material = 0;
    Boxes.Add(Box);
    return 1;
}
