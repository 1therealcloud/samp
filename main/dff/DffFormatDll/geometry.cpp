#include "geometry.h"

#include <math.h>
#include <stdio.h>

// folded with CClump::ReadChunk
CRwChunk* CGeometry::ReadChunk(CMemoryStream* Stream)
{
    if (Stream->Size == 0)
        return 0;
    if (Stream->End)
        return 0;
    CRwChunk* Chunk = new CRwChunk;
    Chunk->Header.Type = Stream->ReadUInt();
    Chunk->Header.Size = Stream->ReadUInt();
    Chunk->Header.Build = Stream->ReadWord();
    Chunk->Header.Version = Stream->ReadWord();
    Chunk->Stream.Attach(Stream->Current(), Chunk->Header.Size);
    Stream->Skip(Chunk->Header.Size);
    return Chunk;
}

// folded with CClump::AppendChunk
int CGeometry::AppendChunk(CRwChunk* Destination, CRwChunk* Source)
{
    if (!Destination || !Source)
        return 0;
    Destination->Stream.Write(&Source->Header, 12);
    Destination->Stream.Write(Source->Stream.Data, Source->Stream.Size);
    Destination->Header.Size += Source->Stream.Size + 12;
    return 1;
}

// 0x00003050
void LightColor(RwColor* Result, const RwColor* Color, const CVector* Normal, const CVector* Direction, float Minimum, float Maximum)
{
    if (Direction->x == 0 && Direction->y == 0 && Direction->z == 0)
    {
        Result->r = Color->r;
        Result->g = Color->g;
        Result->b = Color->b;
        return;
    }
    float Brightness = DotProduct(Normal, Direction) > 0 ? DotProduct(Normal, Direction) : 0;
    if (Brightness > Maximum)
        Brightness = Maximum;
    if (Brightness < Minimum)
        Brightness = Minimum;
    Result->r = static_cast<unsigned char>(static_cast<int>(Color->r * Brightness));
    Result->g = static_cast<unsigned char>(static_cast<int>(Color->g * Brightness));
    Result->b = static_cast<unsigned char>(static_cast<int>(Color->b * Brightness));
}

// 0x00003150
void CGeometry::CalculateNormals()
{
    CVector A, B, Normal;
    int i = 0;
    while (i != TriangleCount)
    {
        CVector* V1 = &Morph.Vertices[Triangles[i].Vertex1];
        CVector* V2 = &Morph.Vertices[Triangles[i].Vertex2];
        CVector* V3 = &Morph.Vertices[Triangles[i].Vertex3];
        Subtract(&A, V1, V2);
        Subtract(&B, V3, V2);
        CrossProduct(&Normal, &A, &B);
        Add(&Morph.Normals[Triangles[i].Vertex1], &Morph.Normals[Triangles[i].Vertex1], &Normal);
        Add(&Morph.Normals[Triangles[i].Vertex2], &Morph.Normals[Triangles[i].Vertex2], &Normal);
        Add(&Morph.Normals[Triangles[i].Vertex3], &Morph.Normals[Triangles[i].Vertex3], &Normal);
        i++;
    }
    i = 0;
    while (i != VertexCount)
    {
        Normalize(&Morph.Normals[i], &Morph.Normals[i]);
        i++;
    }
}

// 0x00003260
int CGeometry::GenerateNormals()
{
    if (!(Flags & 0x10) && !Morph.HasNormals && !Morph.Normals)
    {
        Flags |= 0x10;
        Morph.HasNormals = 1;
        Morph.Normals = static_cast<CVector*>(calloc(VertexCount, 12));
        CalculateNormals();
        return true;
    }
    return false;
}

// 0x000032b0
int CGeometry::SetColors(const RwColor* Day, const RwColor* Night, const CVector* DayDirection, const CVector* NightDirection, float Minimum, float Maximum)
{
    Modified = true;
    Flags = (Flags & 0xffdf) | 8;
    if (Colors)
    {
        free(Colors);
        Colors = 0;
    }
    if (NightColors)
    {
        free(NightColors);
        NightColors = 0;
    }
    HasColors = true;
    HasNightColors = true;
    Colors = static_cast<RwColor*>(calloc(VertexCount, 4));
    NightColors = static_cast<RwColor*>(calloc(VertexCount, 4));
    int i;
    CVector Normal;
    i = 0;
    while (i != VertexCount)
    {
        Colors[i].r = Day->r;
        Colors[i].g = Day->g;
        Colors[i].b = Day->b;
        Colors[i].a = Day->a;
        if (Morph.HasNormals && DayDirection)
        {
            Normal.x = Morph.Normals[i].x;
            Normal.y = Morph.Normals[i].y;
            Normal.z = Morph.Normals[i].z;
            LightColor(&Colors[i], Day, &Normal, DayDirection, Minimum, Maximum);
        }
        i++;
    }
    i = 0;
    while (i != VertexCount)
    {
        NightColors[i].r = Night->r;
        NightColors[i].g = Night->g;
        NightColors[i].b = Night->b;
        NightColors[i].a = Night->a;
        if (Morph.HasNormals && NightDirection)
        {
            Normal.x = Morph.Normals[i].x;
            Normal.y = Morph.Normals[i].y;
            Normal.z = Morph.Normals[i].z;
            LightColor(&NightColors[i], Night, &Normal, NightDirection, Minimum, Maximum);
        }
        i++;
    }
    return true;
}

// 0x00003470
bool CGeometry::ReadSkin(CMemoryStream* Stream)
{
    if (VertexCount <= 0)
        return false;
    Skin.BoneCount = Stream->ReadByte();
    Skin.UsedBoneCount = Stream->ReadByte();
    Skin.MaxWeights = Stream->ReadByte();
    Skin.Padding = Stream->ReadByte();
    if (Skin.BoneCount >= 64 || Skin.UsedBoneCount > Skin.BoneCount)
        return false;
    Skin.Bones = static_cast<unsigned char*>(calloc(Skin.UsedBoneCount, 1));
    Stream->Read(Skin.Bones, Skin.UsedBoneCount);
    Skin.Indices = static_cast<unsigned int*>(calloc(VertexCount, 4));
    Stream->Read(Skin.Indices, VertexCount * 4);
    Skin.Weights = static_cast<float*>(calloc(VertexCount, 16));
    Stream->Read(Skin.Weights, VertexCount * 16);
    Skin.Matrices = static_cast<float*>(calloc(Skin.BoneCount, 64));
    Stream->Read(Skin.Matrices, Skin.BoneCount * 64);
    Skin.BoneLimit = Stream->ReadUInt();
    Skin.MeshCount = Stream->ReadUInt();
    Skin.RleCount = Stream->ReadUInt();
    if (Skin.BoneLimit > 0 || Skin.MeshCount > 0 || Skin.RleCount > 0)
        return false;
    return true;
}

// 0x00003610
CRwChunk* CGeometry::WriteStruct()
{
    CRwChunk* Chunk = new CRwChunk;
    Chunk->Header.Type = 1;
    Chunk->Stream.WriteWord(Flags);
    Chunk->Stream.WriteWord(Format);
    Chunk->Stream.WriteUInt(TriangleCount);
    Chunk->Stream.WriteUInt(VertexCount);
    Chunk->Stream.WriteUInt(MorphCount);
    if ((Flags & 8) && HasColors)
        Chunk->Stream.Write(Colors, VertexCount * 4);
    if (Flags & 0x84)
        Chunk->Stream.Write(UV, VertexCount * 8);
    Chunk->Stream.Write(Triangles, TriangleCount * 8);
    Chunk->Stream.Write(&Morph.Center, 16);
    Chunk->Stream.WriteUInt(Morph.HasVertices);
    Chunk->Stream.WriteUInt(Morph.HasNormals);
    if (Morph.HasVertices && Morph.Vertices)
        Chunk->Stream.Write(Morph.Vertices, VertexCount * 12);
    if ((Flags & 0x10) && Morph.Normals)
        Chunk->Stream.Write(Morph.Normals, VertexCount * 12);
    Chunk->Header.Size = Chunk->Stream.Size;
    return Chunk;
}

// 0x000037a0
bool CGeometry::RemoveExtension(unsigned int Type)
{
    CRwChunk* Replacement = new CRwChunk;
    Replacement->Header.Type = 3;
    ExtensionChunk->Stream.Rewind();
    while (ExtensionChunk->Stream.Remaining() >= 12)
    {
        RwChunkHeader Header;
        ExtensionChunk->Stream.Read(&Header, 12);
        if (Header.Type != Type)
        {
            Replacement->Stream.Write(&Header, 12);
            Replacement->Stream.Write(ExtensionChunk->Stream.Current(), Header.Size);
        }
        ExtensionChunk->Stream.Skip(Header.Size);
    }
    Replacement->Header.Size = Replacement->Stream.Size;
    if (ExtensionChunk)
    {
        delete ExtensionChunk;
        ExtensionChunk = 0;
    }
    ExtensionChunk = Replacement;
    return true;
}

// 0x000038d0
bool CGeometry::ImportNightColors(CGeometry* Source)
{
    if (!Source->HasColors)
        return false;
    if (NightColors)
    {
        free(NightColors);
        NightColors = 0;
    }
    NightColors = static_cast<RwColor*>(calloc(VertexCount, 4));
    memcpy(NightColors, Colors, VertexCount * 4);
    int Count = Source->VertexCount;
    if (Count > VertexCount)
        Count = VertexCount;
    memcpy(NightColors, Source->Colors, Count * 4);
    HasNightColors = true;
    Modified = true;
    return true;
}

// 0x00003950
CRwChunk* CGeometry::Write()
{
    CRwChunk* Chunk = new CRwChunk;
    CRwChunk* Struct = WriteStruct();
    Chunk->Header.Type = 0xf;
    if (Struct)
    {
        Chunk->Append(Struct);
        delete Struct;
    }
    if (MaterialChunk)
        Chunk->Append(MaterialChunk);
    if (NightColors)
    {
        CRwChunk* Night = new CRwChunk;
        Night->Header.Type = 0x253f2f9;
        Night->Stream.WriteUInt(0x37505050);
        Night->Stream.Write(NightColors, VertexCount * 4);
        Night->Header.Size = Night->Stream.Size;
        RemoveExtension(0x253f2f9);
        AppendChunk(ExtensionChunk, Night);
        delete Night;
    }
    if (ExtensionChunk)
        Chunk->Append(ExtensionChunk);
    return Chunk;
}

// 0x00003b90
bool CGeometry::ReadExtensions(CMemoryStream* Stream)
{
    ExtensionChunk = ReadChunk(Stream);
    if (ExtensionChunk->Header.Type == 3)
    {
        while (ExtensionChunk->Stream.Remaining() > 12)
        {
            RwChunkHeader Header;
            ExtensionChunk->Stream.Read(&Header, 12);
            if (Header.Type == 0x50e)
            {
                HasBinMesh = true;
                BinMeshFlags = ExtensionChunk->Stream.ReadUInt();
                SplitCount = ExtensionChunk->Stream.ReadUInt();
                IndexCount = ExtensionChunk->Stream.ReadUInt();
                if (SplitCount >= 100000)
                {
                    SetError(0xabe5);
                    return false;
                }
                for (unsigned int i = 0; i < SplitCount; i++)
                {
                    RwSplit* Split = (RwSplit*)calloc(1, sizeof(RwSplit));
                    Split->IndexCount = ExtensionChunk->Stream.ReadUInt();
                    Split->Material = ExtensionChunk->Stream.ReadUInt();
                    Split->Indices = (unsigned int*)calloc(Split->IndexCount, 4);
                    ExtensionChunk->Stream.Read(Split->Indices, Split->IndexCount * 4);
                    Splits.Add(Split);
                }
            }
            else if (Header.Type == 0x253f2fd)
            {
                ExtensionChunk->Stream.Skip(Header.Size);
            }
            else if (Header.Type == 0x253f2f9)
            {
                if ((Header.Size - 4) / 4 == VertexCount)
                {
                    HasNightColors = true;
                    ExtensionChunk->Stream.Skip(4);
                    NightColors = (RwColor*)calloc(VertexCount, 4);
                    if (!NightColors || ExtensionChunk->Stream.Remaining() < VertexCount * 4)
                    {
                        SetError(0xabe1);
                        ErrorDetail = 0x253f2f9;
                        return false;
                    }
                    ExtensionChunk->Stream.Read(NightColors, VertexCount * 4);
                }
            }
            else if (Header.Type == 0x116)
            {
                unsigned int Start = ExtensionChunk->Stream.Position;
                if (!ReadSkin(&ExtensionChunk->Stream) || Header.Size != ExtensionChunk->Stream.Position - Start)
                {
                    SetError(0xabe7);
                    ErrorDetail = 0x116;
                    return false;
                }
            }
            else if (Header.Type == 0x105)
            {
                ExtensionChunk->Stream.Skip(Header.Size);
            }
            else if (Header.Type == 0x253f2f8)
            {
                ExtensionChunk->Stream.Skip(Header.Size);
            }
            else
            {
                SetError(0xabe2);
                ErrorDetail = Header.Type;
                return false;
            }
        }
        return true;
    }
    SetError(0xabf2);
    ErrorDetail = 0;
    return false;
}

// 0x00003ea0
bool CGeometry::ReadMaterial(CMemoryStream* Stream)
{
    RwChunkHeader MaterialHeader, TextureHeader, StructHeader, StringHeader, ExtensionHeader, PluginHeader;
    RwMaterial* Material = (RwMaterial*)calloc(1, sizeof(RwMaterial));
    Stream->Read(&StructHeader, 12);
    if (StructHeader.Type == 1 && StructHeader.Size == 28)
    {
        Material->Flags = Stream->ReadUInt();
        *(unsigned int*)&Material->Color = Stream->ReadUInt();
        Material->Unused = Stream->ReadUInt();
        Material->TextureCount = Stream->ReadUInt();
        Material->Surface[0] = Stream->ReadFloat();
        Material->Surface[1] = Stream->ReadFloat();
        Material->Surface[2] = Stream->ReadFloat();
        if (Material->TextureCount > 2)
        {
            SetError(0xabe8);
            ErrorDetail = Material->TextureCount;
            free(Material);
            return false;
        }
        for (unsigned int i = 0; i != Material->TextureCount; i++)
        {
            Stream->Read(&MaterialHeader, 12);
            if (MaterialHeader.Type == 6)
            {
                Stream->Read(&TextureHeader, 12);
                if (TextureHeader.Type == 1 && TextureHeader.Size == 4)
                {
                    Material->Textures[i].Filter = Stream->ReadUInt();
                    Stream->Read(&StringHeader, 12);
                    if (StringHeader.Type == 2 && StringHeader.Size <= 32)
                    {
                        Stream->Read(Material->Textures[i].Name, StringHeader.Size);
                        Stream->Read(&StringHeader, 12);
                        if (StringHeader.Type == 2 && StringHeader.Size <= 32)
                        {
                            Stream->Read(Material->Textures[i].Mask, StringHeader.Size);
                            Stream->Read(&ExtensionHeader, 12);
                            if (ExtensionHeader.Type == 3)
                            {
                                if (ExtensionHeader.Size)
                                    Stream->Skip(ExtensionHeader.Size);
                            }
                            else if (ExtensionHeader.Size)
                            {
                                SetError(0xabe7);
                                ErrorDetail = 7;
                                free(Material);
                                return false;
                            }
                        }
                        else
                        {
                            SetError(0xabe7);
                            ErrorDetail = 6;
                            free(Material);
                            return false;
                        }
                    }
                    else
                    {
                        SetError(0xabe7);
                        ErrorDetail = 5;
                        free(Material);
                        return false;
                    }
                }
                else
                {
                    SetError(0xabe7);
                    ErrorDetail = 4;
                    free(Material);
                    return false;
                }
            }
        }
        Stream->Read(&ExtensionHeader, 12);
        if (ExtensionHeader.Type == 3)
        {
            int Remaining = ExtensionHeader.Size;
            while (Remaining)
            {
                Stream->Read(&PluginHeader, 12);
                Remaining -= 12;
                if (PluginHeader.Type == 0x253f2fc)
                {
                    Stream->Skip(PluginHeader.Size);
                    Remaining -= PluginHeader.Size;
                }
                else if (PluginHeader.Type == 0x253f2f6)
                {
                    Stream->Skip(PluginHeader.Size);
                    Remaining -= PluginHeader.Size;
                }
                else if (PluginHeader.Type == 0x120)
                {
                    Stream->Skip(PluginHeader.Size);
                    Remaining -= PluginHeader.Size;
                }
                else if (PluginHeader.Type == 0x135)
                {
                    Stream->Skip(PluginHeader.Size);
                    Remaining -= PluginHeader.Size;
                }
                else
                {
                    SetError(0xabe2);
                    ErrorDetail = PluginHeader.Type;
                    free(Material);
                    return false;
                }
            }
            Materials.Add(Material);
            return true;
        }
        else
        {
            SetError(0xabe7);
            ErrorDetail = 8;
            free(Material);
            return false;
        }
    }
    SetError(0xabe7);
    ErrorDetail = 9;
    if (Material)
        free(Material);
    return false;
}

// 0x00004310
bool CGeometry::ReadMaterials(CMemoryStream* Stream)
{
    RwChunkHeader Header, MaterialHeader;
    MaterialChunk = ReadChunk(Stream);
    if (MaterialChunk->Header.Type == 8)
    {
        MaterialChunk->Stream.Read(&Header, 12);
        if (Header.Type == 1)
        {
            MaterialCount = MaterialChunk->Stream.ReadInt();
            MaterialChunk->Stream.Skip(Header.Size - 4);
            if (MaterialCount > 0 && MaterialCount < 256)
            {
                for (int i = 0; i < MaterialCount; i++)
                {
                    MaterialChunk->Stream.Read(&MaterialHeader, 12);
                    if (MaterialHeader.Type == 7)
                    {
                        if (!ReadMaterial(&MaterialChunk->Stream))
                        {
                            SetError(0xabe9);
                            return false;
                        }
                    }
                }
            }
            else
            {
                SetError(0xabe9);
                return false;
            }
        }
        return true;
    }
    SetError(0xabf3);
    return false;
}

// 0x00004420
bool CGeometry::Read(CMemoryStream* Stream, unsigned short Version)
{
    Flags = Stream->ReadWord();
    Format = Stream->ReadWord();
    TriangleCount = Stream->ReadInt();
    VertexCount = Stream->ReadInt();
    MorphCount = Stream->ReadInt();
    if (static_cast<unsigned short>((Version >> 6) + 0x300) < 0x340)
    {
        Stream->ReadUInt();
        Stream->ReadUInt();
        Stream->ReadUInt();
    }
    if (Stream->End)
    {
        SetError(0xabe1);
        return false;
    }
    if (TriangleCount < 0 || TriangleCount > 100000)
    {
        SetError(0xabe5);
        return false;
    }
    if (VertexCount < 0 || VertexCount > 200000)
    {
        SetError(0xabe4);
        return false;
    }
    if (Flags & 8)
    {
        HasColors = true;
        Colors = static_cast<RwColor*>(calloc(VertexCount, 4));
        if (!Colors || Stream->Remaining() < VertexCount * 4)
        {
            SetError(0xabe1);
            return false;
        }
        Stream->Read(Colors, VertexCount * 4);
    }
    if (Flags & 0x84)
    {
        UV = static_cast<RwUV*>(calloc(VertexCount, 8));
        if (!UV || Stream->Remaining() < VertexCount * 8)
        {
            SetError(0xabe1);
            return false;
        }
        Stream->Read(UV, VertexCount * 8);
    }
    Triangles = static_cast<RwTriangle*>(calloc(TriangleCount, 8));
    if (!Triangles || Stream->Remaining() < TriangleCount * 8)
    {
        SetError(0xabe1);
        return false;
    }
    Stream->Read(Triangles, TriangleCount * 8);
    if (Stream->End)
    {
        SetError(0xabe1);
        return false;
    }
    Stream->Read(&Morph.Center, 16);
    Morph.HasVertices = Stream->ReadInt();
    Morph.HasNormals = Stream->ReadInt();
    if (Morph.HasVertices)
    {
        Morph.Vertices = static_cast<CVector*>(calloc(VertexCount, 12));
        if (!Morph.Vertices || Stream->Remaining() < VertexCount * 12)
        {
            SetError(0xabe1);
            return false;
        }
        Stream->Read(Morph.Vertices, VertexCount * 12);
    }
    if (Flags & 0x10)
    {
        Morph.Normals = static_cast<CVector*>(calloc(VertexCount, 12));
        if (!Morph.Normals || Stream->Remaining() < VertexCount * 12)
        {
            SetError(0xabe1);
            return false;
        }
        Stream->Read(Morph.Normals, VertexCount * 12);
    }
    if (!ReadMaterials(Stream))
    {
        SetError(0xabea);
        return false;
    }
    if (!ReadExtensions(Stream))
    {
        SetError(0xabeb);
        return false;
    }
    return true;
}

// a guess: nothing calls it, but the originals were linked with dead functions like this
void CGeometry::RemoveNightColors()
{
    if (NightColors)
        free(NightColors);
    NightColors = 0;
    HasNightColors = false;
    Modified = true;
}

// a guess: nothing calls it, but the originals were linked with dead functions like this
void CGeometry::Print()
{
    printf("flags: %u\n", Flags);
    printf("format: %u\n", Format);
    printf("triangles: %d\n", TriangleCount);
    printf("vertices: %d\n", VertexCount);
    printf("morph targets: %d\n", MorphCount);
    printf("colors: %d\n", HasColors);
    printf("night colors: %d\n", HasNightColors);
    printf("center: %f %f %f\n", Morph.Center.x, Morph.Center.y, Morph.Center.z);
    printf("radius: %f\n", Morph.Radius);
    printf("has vertices: %d\n", Morph.HasVertices);
    printf("has normals: %d\n", Morph.HasNormals);
    printf("materials: %d\n", MaterialCount);
    printf("bin mesh: %d\n", HasBinMesh);
    printf("bin mesh flags: %u\n", BinMeshFlags);
    printf("splits: %u\n", SplitCount);
    printf("indices: %u\n", IndexCount);
    printf("bones: %u\n", Skin.BoneCount);
    printf("used bones: %u\n", Skin.UsedBoneCount);
    printf("max weights: %u\n", Skin.MaxWeights);
    printf("bone limit: %u\n", Skin.BoneLimit);
    printf("skin meshes: %u\n", Skin.MeshCount);
    printf("skin rle: %u\n", Skin.RleCount);
    printf("error: %u\n", Error);
    printf("error detail: %u\n", ErrorDetail);
}
