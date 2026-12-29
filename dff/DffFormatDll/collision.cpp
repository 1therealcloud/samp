#include "collision.h"

#include <stdlib.h>
#include <string.h>
#include <vector>

// a guess: nothing calls it, but the originals were linked with dead functions like this
void CColModel::Clear()
{
    unsigned int i;
    for (i = 0; i != Boxes.Count; i++)
        if (Boxes.Items[i])
            delete Boxes.Items[i];
    for (i = 0; i != Spheres.Count; i++)
        if (Spheres.Items[i])
            delete Spheres.Items[i];
    if (Faces)
        free(Faces);
    Faces = 0;
    FaceCount = 0;
    if (Vertices)
        free(Vertices);
    Vertices = 0;
    VertexCount = 0;
}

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

// a guess: nothing calls it, but the originals were linked with dead functions like this
int CColModel::Read(CMemoryStream* Input)
{
    Input->Read(&Header, 0x78);
    unsigned int i;
    Input->Position = Header.SphereOffset + 4;
    Spheres.Resize(Header.SphereCount);
    for (i = 0; i != Header.SphereCount; i++)
    {
        ColSphere* Item = new ColSphere;
        Input->Read(Item, 20);
        Spheres.Items[i] = Item;
    }
    Input->Position = Header.BoxOffset + 4;
    Boxes.Resize(Header.BoxCount);
    for (i = 0; i != Header.BoxCount; i++)
    {
        ColBox* Item = new ColBox;
        Input->Read(Item, 28);
        Boxes.Items[i] = Item;
    }
    FaceCount = Header.FaceCount;
    Faces = static_cast<ColFace*>(calloc(FaceCount, 8));
    Input->Position = Header.FaceOffset + 4;
    Input->Read(Faces, FaceCount * 8);
    return 1;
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

// a guess: nothing calls it, but the originals were linked with dead functions like this
int CColModel::GenerateSphere(CGeometry* Geometry)
{
    GetGeometryBounds(Geometry, &Header.Min, &Header.Max);
    Header.Radius = Geometry->Morph.Radius;
    ColSphere* Sphere = static_cast<ColSphere*>(calloc(1, sizeof(ColSphere)));
    Sphere->Radius = Header.Radius;
    Sphere->Brightness = 0xff;
    Sphere->Light = 0xff;
    Sphere->Material = 0;
    Spheres.Add(Sphere);
    return 1;
}

// a guess: nothing calls it, but the originals were linked with dead functions like this
void CColModel::Offset(CVector* Value)
{
    for (unsigned int i = 0; i != VertexCount; i++)
    {
        Vertices[i].x += static_cast<short>(Value->x * 128.0f);
        Vertices[i].y += static_cast<short>(Value->y * 128.0f);
        Vertices[i].z += static_cast<short>(Value->z * 128.0f);
    }
}

// a guess: nothing calls it, but the originals were linked with dead functions like this
int CColModel::GenerateGroups()
{
    std::vector<ColGroup> List;
    unsigned int i;
    CVector* Points = new CVector[VertexCount];
    for (i = 0; i != VertexCount; i++)
    {
        Points[i].x = Vertices[i].x / 128.0f;
        Points[i].y = Vertices[i].y / 128.0f;
        Points[i].z = Vertices[i].z / 128.0f;
    }
    for (i = 0; i < FaceCount; i += 50)
    {
        ColGroup Group;
        Group.Min = Header.Max;
        Group.Max = Header.Min;
        Group.First = static_cast<unsigned short>(i);
        Group.Last = static_cast<unsigned short>(i + 50 < FaceCount ? i + 49 : FaceCount - 1);
        for (unsigned int j = Group.First; j <= Group.Last; j++)
        {
            const unsigned short* Index = &Faces[j].a;
            for (unsigned int k = 0; k != 3; k++)
            {
                CVector* Point = &Points[Index[k]];
                if (Point->x < Group.Min.x)
                    Group.Min.x = Point->x;
                if (Point->y < Group.Min.y)
                    Group.Min.y = Point->y;
                if (Point->z < Group.Min.z)
                    Group.Min.z = Point->z;
                if (Point->x > Group.Max.x)
                    Group.Max.x = Point->x;
                if (Point->y > Group.Max.y)
                    Group.Max.y = Point->y;
                if (Point->z > Group.Max.z)
                    Group.Max.z = Point->z;
            }
        }
        List.push_back(Group);
    }
    delete[] Points;
    GroupCount = List.size();
    Groups = malloc(GroupCount * sizeof(ColGroup));
    memcpy(Groups, &List[0], GroupCount * sizeof(ColGroup));
    return 1;
}
