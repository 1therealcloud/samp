#ifndef KDFF_GEOMETRY_H
#define KDFF_GEOMETRY_H

#include "array.h"
#include "stream.h"
#include "vector.h"

#include <string.h>

#pragma pack(push, 1)
struct RwTriangle
{
    unsigned short Vertex1, Vertex2, Material, Vertex3;
};
struct RwColor
{
    unsigned char r, g, b, a;
};
struct RwUV
{
    float u, v;
};
struct RwTexture
{
    unsigned int Filter;
    char Name[32], Mask[32];
};
struct RwMaterial
{
    unsigned int Flags;
    RwColor Color;
    unsigned int Unused, TextureCount;
    float Surface[3];
    RwTexture Textures[2];
};
struct RwSplit
{
    unsigned int IndexCount, Material;
    unsigned int* Indices;
};
struct RwSkin
{
    unsigned char BoneCount, UsedBoneCount, MaxWeights, Padding;
    unsigned char* Bones;
    unsigned int* Indices;
    float* Weights;
    float* Matrices;
    unsigned int BoneLimit, MeshCount, RleCount;
    void* SplitBoneRemap;
    void* SplitRunCounts;
    void* SplitRuns;
};

struct RwMorphTarget
{
    CVector Center;
    float Radius;
    int HasVertices, HasNormals;
    CVector* Vertices;
    CVector* Normals;
};

// Instance size 0xa1, field names are descriptive.
class CGeometry
{
public:
    bool Modified, ModifiedOther;
    unsigned int Error, ErrorDetail;
    unsigned short Flags, Format;
    int TriangleCount, VertexCount, MorphCount;
    bool HasColors, HasNightColors;
    RwColor* Colors;
    RwColor* NightColors;
    RwUV* UV;
    RwTriangle* Triangles;
    RwMorphTarget Morph;
    CRwChunk* MaterialChunk;
    CRwChunk* ExtensionChunk;
    int MaterialCount;
    CPointerArray<RwMaterial> Materials;
    bool HasBinMesh;
    unsigned int BinMeshFlags, SplitCount, IndexCount;
    CPointerArray<RwSplit> Splits;
    RwSkin Skin;

    // 0x00001ee0
    CGeometry()
    {
        Error = 0;
        ErrorDetail = 0;
        Flags = 0;
        Format = 0;
        TriangleCount = 0;
        VertexCount = 0;
        MorphCount = 0;
        HasColors = false;
        Colors = 0;
        HasNightColors = false;
        NightColors = 0;
        UV = 0;
        Triangles = 0;
        memset(&Morph, 0, sizeof(Morph));
        MaterialCount = 0;
        HasBinMesh = false;
        BinMeshFlags = 0;
        SplitCount = 0;
        IndexCount = 0;
        Modified = false;
        ModifiedOther = false;
        memset(&Skin, 0, sizeof(Skin));
        MaterialChunk = 0;
        ExtensionChunk = 0;
    }

    // 0x00001f60
    ~CGeometry()
    {
        if (Morph.Normals)
        {
            free(Morph.Normals);
            Morph.Normals = 0;
        }
        if (Morph.Vertices)
        {
            free(Morph.Vertices);
            Morph.Vertices = 0;
        }
        if (Triangles)
        {
            free(Triangles);
            Triangles = 0;
        }
        if (UV)
        {
            free(UV);
            UV = 0;
        }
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
        if (Skin.Bones)
        {
            free(Skin.Bones);
            Skin.Bones = 0;
        }
        if (Skin.Indices)
        {
            free(Skin.Indices);
            Skin.Indices = 0;
        }
        if (Skin.Weights)
        {
            free(Skin.Weights);
            Skin.Weights = 0;
        }
        if (Skin.Matrices)
        {
            free(Skin.Matrices);
            Skin.Matrices = 0;
        }
        if (Skin.SplitBoneRemap)
        {
            free(Skin.SplitBoneRemap);
            Skin.SplitBoneRemap = 0;
        }
        if (Skin.SplitRunCounts)
        {
            free(Skin.SplitRunCounts);
            Skin.SplitRunCounts = 0;
        }
        if (Skin.SplitRuns)
        {
            free(Skin.SplitRuns);
            Skin.SplitRuns = 0;
        }
        unsigned int i;
        unsigned int Count = Materials.Count;
        for (i = 0; i != Count; i++)
        {
            RwMaterial* Material = Materials.Get(i);
            if (Material)
                free(Material);
        }
        Count = Splits.Count;
        for (i = 0; i != Count; i++)
        {
            RwSplit* Split = Splits.Get(i);
            if (Split)
            {
                if (Split->Indices)
                {
                    free(Split->Indices);
                    Split->Indices = 0;
                }
                free(Split);
            }
        }
        if (MaterialChunk)
        {
            delete MaterialChunk;
            MaterialChunk = 0;
        }
        if (ExtensionChunk)
        {
            delete ExtensionChunk;
            ExtensionChunk = 0;
        }
    }

    CRwChunk* ReadChunk(CMemoryStream* Stream);
    int AppendChunk(CRwChunk* Destination, CRwChunk* Source);
    // 0x00004420
    bool Read(CMemoryStream* Stream, unsigned short Version);
    // 0x00004310
    bool ReadMaterials(CMemoryStream* Stream);
    // 0x00003ea0
    bool ReadMaterial(CMemoryStream* Stream);
    // 0x00003b90
    bool ReadExtensions(CMemoryStream* Stream);
    // 0x00003470
    bool ReadSkin(CMemoryStream* Stream);
    // 0x00003610
    CRwChunk* WriteStruct();
    // 0x000037a0
    bool RemoveExtension(unsigned int Type);
    // 0x000038d0
    bool ImportNightColors(CGeometry* Source);
    // 0x00003950
    CRwChunk* Write();
    // 0x00003150
    void CalculateNormals();
    // 0x00003260
    int GenerateNormals();
    // 0x000032b0
    int SetColors(const RwColor* Day, const RwColor* Night, const CVector* DayDirection, const CVector* NightDirection, float Minimum, float Maximum);
    void RemoveNightColors();
    void Print();
};
#pragma pack(pop)

// 0x00003050
void LightColor(RwColor* Result, const RwColor* Color, const CVector* Normal, const CVector* Direction, float Minimum, float Maximum);

#endif
