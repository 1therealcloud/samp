#ifndef MODELFILE_H
#define MODELFILE_H

#include <stddef.h>
#include <stdio.h>
#include <vector>
#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
struct CModelFileStream
{
    // Borrowed buffer; scratch/compression fields start cleared.
    // 0x000b3630
    CModelFileStream(BYTE* buffer, DWORD size)
    {
        data = buffer;
        length = size;
        position = 0;
        ended = 0;
        owned = 0;
        compressed = 0;
        scratchLength = 0;
        scratch = 0;
    }
    // 0x000b3660
    float ReadFloat()
    {
        float value = 0;
        Read(&value, 4);
        return value;
    }
    // 0x000b3680
    int ReadInt()
    {
        int value = 0;
        Read(&value, 4);
        return value;
    }

    // 0x000bb040
    void SetBuffer(BYTE* buffer, DWORD size)
    {
        data = buffer;
        length = size;
        position = 0;
        ended = 0;
        owned = 0;
    }
    // 0x000bb060
    DWORD WriteByte(BYTE value)
    {
        return Write(&value, 1);
    }
    // 0x000bb070
    WORD ReadWord();
    // 0x000bb090
    BYTE* GetBuffer()
    {
        return data;
    }
    // 0x000bb0a0
    DWORD GetLength()
    {
        return length;
    }
    BYTE* data;
    DWORD position, length;
    BYTE ended, owned;
    BYTE* scratch;
    DWORD scratchLength;
    BYTE compressed;
    // 0x0000b800
    CModelFileStream()
    {
        data = 0;
        length = 0;
        position = 0;
        ended = 0;
        owned = 0;
        compressed = 0;
        scratchLength = 0;
        scratch = 0;
    }
    // 0x0000b820
    ~CModelFileStream()
    {
        if (owned && data)
        {
            free(data);
            data = 0;
        }
    }
    // 0x000bc250
    int Compress();
    // 0x000bc300
    int Decompress(DWORD outputLength);
    // 0x000bc060
    DWORD WriteFileChunks(FILE* file);
    // 0x000bc0c0
    DWORD SaveFile(const char* filename);
    // 0x000bc100
    DWORD SaveHandle(FILE* file);
    // 0x000bc110
    bool CopyBuffer();
    // 0x000bc150
    DWORD Write(const void* input, DWORD count);
    // 0x000bc1d0
    DWORD Read(void* output, DWORD count);
    // 0x000bc390
    DWORD LoadFile(const char* filename);
    // Equivalent native forwarding entry at RVA 0x000b9590; original duplicate identity unknown.
    // 0x000bc450
    DWORD WriteDword(DWORD value)
    {
        return Write(&value, 4);
    }
    // 0x000bc460
    DWORD WriteWord(WORD value)
    {
        return Write(&value, 2);
    }
    // 0x000bc470
    DWORD ReadDword()
    {
        DWORD value = 0;
        Read(&value, 4);
        return value;
    }
    // 0x000b36a0
    BYTE ReadByte()
    {
        BYTE value = 0;
        Read(&value, 1);
        return value;
    }
    // 0x000bc490
    BYTE* Current()
    {
        return data + position;
    }
    // 0x000bc4a0
    DWORD Remaining()
    {
        return length - position;
    }
    // 0x000b36c0
    DWORD Skip(DWORD count)
    {
        DWORD next = position + count;
        if (next < length)
        {
            position = next;
            return next;
        }
        position = length;
        ended = 1;
        return length;
    }
    // 0x000b36f0
    void Reset()
    {
        position = 0;
        ended = 0;
    }
    // Returns the raw BYTE EOF flag.
    // 0x000b3700
    BYTE HasEnded()
    {
        return ended;
    }
};
struct CModelFileChunk
{
    // 0x000bb0b0
    CModelFileChunk()
    {
        type = 0;
        length = 0;
        build = 0xffff;
        version = 0x1803;
    }
    // 0x000bb0e0
    void SetBuffer(BYTE* buffer, DWORD size)
    {
        stream.data = buffer;
        stream.length = size;
        stream.position = 0;
        stream.ended = 0;
        stream.owned = 0;
    }
    // 0x000bb100
    void UpdateLength()
    {
        length = stream.length;
    }
    DWORD type, length;
    WORD build, version;
    CModelFileStream stream;
    // 0x0000b850
    ~CModelFileChunk()
    {
        // The stream member performs the native owned-buffer cleanup.
    }
    // 0x0000b8a0
    DWORD GetType()
    {
        return type;
    }
    // 0x0000b8b0
    DWORD GetLength()
    {
        return length;
    }
};
// d3d9 texture native header as read from a txd
struct CModelTextureNative
{
    DWORD platform;
    DWORD filtering;
    char name[32];
    char mask[32];
    DWORD rasterFormat;
    DWORD format;
    WORD width, height;
    BYTE depth, levels, type, compression;
};
STATIC_ASSERT(sizeof(CModelTextureNative) == 88);
struct CTxdFile
{
    DWORD error;
    CModelFileStream stream;
    DWORD fileLength;
    CModelFileChunk *root, *structure;
    WORD textureCount, parsedCount;
    // 0x0000b8c0
    CTxdFile()
    {
        error = 0;
        fileLength = 0;
        root = 0;
        structure = 0;
        textureCount = 0;
        parsedCount = 0;
    }
    // 0x0000b8f0
    ~CTxdFile()
    {
        if (structure)
        {
            delete structure;
            structure = 0;
        }
        if (root)
        {
            delete root;
            root = 0;
        }
    }
    // 0x0000b970
    DWORD GetTextureCount()
    {
        return textureCount;
    }
    // 0x0000b980
    DWORD GetError()
    {
        return error;
    }
    // 0x000bda10
    CModelFileChunk* ReadChunk(CModelFileStream* input);
    // 0x000bdb20
    DWORD ReadStructure(CModelFileChunk* chunk);
    // 0x000bdb60
    DWORD ReadTexture(CModelFileChunk* chunk);
    // 0x000bdd80
    DWORD ReadChildren(CModelFileChunk* chunk);
    // 0x000bde10
    DWORD LoadFile(const char* filename);
};
struct CModelGeometry;
// One pointer-array template behind the model arrays: each instantiation has
// its own Resize/Insert copy in the original (the names are ours).
template <class T>
struct CModelArray
{
    // inline
    CModelArray()
    {
        items = 0;
        count = 0;
    }
    // inline
    T Get(DWORD index)
    {
        if (index >= count)
            return 0;
        return items[index];
    }
    // inline
    DWORD GetCount()
    {
        return count;
    }
    // 0x0000cf80 (geometry), 0x0000cfa0 (material), 0x0000cfb0 (mesh)
    void Clear()
    {
        Resize(0);
    }
    // 0x0000d610 (geometry), 0x0000d5f0 (material), 0x0000d600 (mesh)
    ~CModelArray()
    {
        Resize(0);
    }

    T* items;
    DWORD count;
    // 0x0000c630 (geometry), 0x0000c550 (material), 0x0000c5c0 (mesh)
    bool Resize(DWORD size);
    // 0x000bbe20 (geometry), 0x000bcdb0 (material), 0x000bce10 (mesh)
    DWORD Insert(T value);
};

template <class T>
bool CModelArray<T>::Resize(DWORD size)
{
    if (!size)
    {
        if (items)
        {
            free(items);
            items = 0;
        }
        count = 0;
        return true;
    }
    T* replacement = (T*)realloc(items, size * 4);
    if (!replacement)
        return false;
    items = replacement;
    DWORD i = count;
    if (i < size)
    {
        do
        {
            items[i] = 0;
        }
        while (++i != size);
    }
    count = size;
    return true;
}

template <class T>
DWORD CModelArray<T>::Insert(T value)
{
    DWORD previous = count, index = 0;
    if (previous)
    {
        T* entries = items;
        T* slot = entries;
        do
        {
            if (!*slot)
            {
                if ((LONG)index >= 0)
                {
                    entries[index] = value;
                    return index;
                }
                break;
            }
            ++index;
            ++slot;
        }
        while (index != previous);
    }
    if (!Resize(previous + 1))
        return 0xffffffff;
    items[previous] = value;
    return previous;
}

typedef CModelArray<CModelGeometry*> CModelGeometryArray;
typedef CModelArray<void*> CModelMaterialArray;
typedef CModelArray<BYTE*> CModelMeshArray;
struct CModelMaterialRecord
{
    DWORD values[7];
    struct Texture
    {
        DWORD flags;
        char name[32], mask[32];
    } textures[2];
};
struct CModelSkin
{
    BYTE boneCount, usedBoneCount, maxWeights, unknown3;
    void *usedBones, *indices, *weights, *matrices;
    DWORD unknown14, unknown18, unknown1c;
    void *unknown20, *unknown24, *unknown28;
};
struct CModelGeometry
{
    // 0x000bc710
    DWORD AppendChunk(CModelFileChunk* parent, const CModelFileChunk* child);
    // 0x000bc900
    CModelFileChunk* BuildStructure();
    // 0x000bca90
    bool RemoveExtension(DWORD type);
    // 0x000bcbc0
    bool CopySecondaryColors(const CModelGeometry* other);
    // 0x000bcc40
    CModelFileChunk* BuildChunk();
    BYTE modified, modifiedOther;
    DWORD error, detail;
    WORD flags, textureSets;
    int triangleCount, vertexCount, morphCount;
    BYTE hasColors, unknown1b;
    void *colors, *unknown20, *uv, *triangles;
    float sphere[4];
    DWORD hasVertices, hasNormals;
    void *vertices, *normals;
    CModelFileChunk *material, *extension;
    int materialCount;
    CModelMaterialArray materials;
    BYTE unknown60;
    DWORD unknown61, unknown65, unknown69;
    CModelMeshArray meshes;
    union
    {
        BYTE opaque75[44];
        CModelSkin skin;
    };
    // 0x000bbe80
    CModelGeometry();
    // 0x0000d620
    ~CModelGeometry()
    {
        if (normals)
        {
            free(normals);
            normals = 0;
        }
        if (vertices)
        {
            free(vertices);
            vertices = 0;
        }
        if (triangles)
        {
            free(triangles);
            triangles = 0;
        }
        if (uv)
        {
            free(uv);
            uv = 0;
        }
        if (colors)
        {
            free(colors);
            colors = 0;
        }
        if (unknown20)
        {
            free(unknown20);
            unknown20 = 0;
        }
        if (skin.usedBones)
        {
            free(skin.usedBones);
            skin.usedBones = 0;
        }
        if (skin.indices)
        {
            free(skin.indices);
            skin.indices = 0;
        }
        if (skin.weights)
        {
            free(skin.weights);
            skin.weights = 0;
        }
        if (skin.matrices)
        {
            free(skin.matrices);
            skin.matrices = 0;
        }
        if (skin.unknown20)
        {
            free(skin.unknown20);
            skin.unknown20 = 0;
        }
        if (skin.unknown24)
        {
            free(skin.unknown24);
            skin.unknown24 = 0;
        }
        if (skin.unknown28)
        {
            free(skin.unknown28);
            skin.unknown28 = 0;
        }
        DWORD materialCount = materials.count;
        for (DWORD j = 0; j != materialCount; ++j)
            if (j < materials.count && materials.items[j])
                free(materials.items[j]);
        DWORD meshCount = meshes.count;
        for (DWORD k = 0; k != meshCount; ++k)
        {
            if (k < meshes.count && meshes.items[k])
            {
                BYTE* mesh = meshes.items[k];
                void*& indices = *(void**)(mesh + 8);
                if (indices)
                {
                    free(indices);
                    indices = 0;
                }
                free(mesh);
            }
        }
        if (material)
        {
            delete material;
            material = 0;
        }
        if (extension)
        {
            delete extension;
            extension = 0;
        }
        // Member destructors clear meshes, then materials, matching native order.
    }
    // 0x000bb110
    bool IsModified()
    {
        if (modified || modifiedOther)
            return true;
        return false;
    }
    // 0x000bb130
    DWORD GetError()
    {
        return error;
    }
    // 0x000bb140
    DWORD GetDetail()
    {
        return detail;
    }
    // 0x000bc4b0
    void SetError(DWORD value);
    // 0x000bc4d0
    void SetDetail(DWORD value)
    {
        detail = value;
    }
    // 0x000bc4e0
    int GetVertexCount()
    {
        return vertexCount;
    }
    // 0x000bc4f0
    BYTE HasVertexColors()
    {
        return hasColors;
    }
    // 0x000bc500
    void* GetVertexColors()
    {
        return colors;
    }
    // 0x000bc510
    DWORD SetRepeatedVertexColors(const BYTE* first, const BYTE* second);
    // 0x000bc600
    CModelFileChunk* ReadChunk(CModelFileStream* input);
    // 0x000bd180
    bool ReadMaterial(CModelFileStream* input);
    // 0x000bd5f0
    bool ReadMaterials(CModelFileStream* input);
    // 0x000bc760
    bool ReadSkin(CModelFileStream* input);
    // 0x000bce70
    bool ReadExtensions(CModelFileStream* input);
    // 0x000bd700
    bool Read(CModelFileStream* input, WORD version);
};
struct CDffFile
{
    // 0x000bbcc0
    bool RebuildGeometryList();
    // 0x000bb640
    DWORD SaveFile(const char* filename);
    // 0x000bb820
    DWORD SaveCompressedFile(const char* filename);
    // 0x000bb150
    void SetError(DWORD value)
    {
        if (!error)
            error = value;
    }
    // 0x000bb160
    void SetDetail(DWORD value)
    {
        detail = value;
    }
    // 0x000bb940
    DWORD AppendChunk(CModelFileChunk* parent, const CModelFileChunk* child)
    {
        if (!parent || !child)
            return 0;
        parent->stream.Write(child, 12);
        parent->stream.Write(child->stream.data, child->stream.length);
        parent->length += child->stream.length + 12;
        return 1;
    }
    // 0x000bb990
    DWORD AppendCollisionFile(const char* filename);
    DWORD error, detail;
    CModelFileStream stream;
    DWORD fileLength;
    BYTE hasCollision;
    CModelGeometryArray geometries;
    CModelFileChunk *root, *structure, *frames, *geometryList, *atomic, *extension;
    DWORD unknown44;
    void* frameData;
    // 0x0000d820
    CDffFile()
    {
        error = 0;
        detail = 0;
        fileLength = 0;
        root = 0;
        structure = 0;
        frames = 0;
        geometryList = 0;
        atomic = 0;
        extension = 0;
        hasCollision = 0;
        unknown44 = 0;
        frameData = 0;
    }
    // 0x0000d8f0
    ~CDffFile()
    {
        if (extension)
        {
            delete extension;
            extension = 0;
        }
        if (atomic)
        {
            delete atomic;
            atomic = 0;
        }
        if (geometryList)
        {
            delete geometryList;
            geometryList = 0;
        }
        if (frames)
        {
            delete frames;
            frames = 0;
        }
        if (structure)
        {
            delete structure;
            structure = 0;
        }
        if (root)
        {
            delete root;
            root = 0;
        }
        if (frameData)
        {
            ::operator delete(frameData);
            frameData = 0;
        }
        int count = (int)geometries.count;
        for (DWORD i = 0; (int)i < count; ++i)
            if (i < geometries.count && geometries.items[i])
                delete geometries.items[i];
        // Native explicit clear precedes the geometry-array member destructor.
        geometries.Resize(0);
    }
    // Native dereferences every indexed geometry without a null check.
    // 0x000bbc80
    bool IsModified();
    // 0x000bb170
    CModelFileChunk* ReadChunk(CModelFileStream* input);
    // 0x000bb280
    DWORD StoreFrames(CModelFileChunk* chunk)
    {
        if (!frames)
        {
            frames = chunk;
            return 1;
        }
        return 0;
    }
    // 0x000bb2a0
    DWORD StoreGeometryList(CModelFileChunk* chunk)
    {
        if (!geometryList)
        {
            geometryList = chunk;
            return 1;
        }
        return 0;
    }
    // 0x000bb2c0
    DWORD StoreAtomic(CModelFileChunk* chunk)
    {
        if (!atomic)
        {
            atomic = chunk;
            return 1;
        }
        return 0;
    }
    // 0x000bb2e0
    DWORD StoreStructure(CModelFileChunk* chunk)
    {
        if (!structure)
        {
            structure = chunk;
            return 1;
        }
        return 0;
    }
    // 0x000bb300
    DWORD StoreExtension(CModelFileChunk* chunk)
    {
        if (!extension)
        {
            extension = chunk;
            return 1;
        }
        return 0;
    }
    // 0x000bb320
    DWORD ReadChildren(CModelFileChunk* chunk);
    // 0x000bb460
    DWORD LoadFile(const char* filename);
    // 0x000bb520
    DWORD LoadCollisionFile(const char* filename);
    // 0x000bbaa0
    DWORD VerifyFrameExtension(CModelFileChunk* chunk);
    // 0x000bbb30
    DWORD ReadFrames();
    // 0x000bbf00
    DWORD ReadGeometries();
};
// Collision conversion records; coordinates are signed fixed-point /128.
struct ModelCollisionVertex
{
    SHORT values[3];
};
struct ModelCollisionTriangle
{
    WORD vertices[3];
    BYTE surface, lighting;
};
struct ModelCollisionBounds
{
    float minimum[3], maximum[3];
};
struct ModelCollisionFaceGroup
{
    ModelCollisionBounds bounds;
    WORD first, last;
};
struct ModelCollisionBox
{
    ModelCollisionBounds bounds;
    BYTE data[4];
};
struct ModelCollisionSphere
{
    BYTE data[20];
};
// Observed collision-file view only. Full construction/allocation/ownership is
// not established; writer/group methods do not make this a complete owning type.
class CModelCollisionFile
{
public:
    BYTE nativeState[0xa0];
    // Returns1 even if the final file save fails; secondary API results ignored.
    // 0x000b9d50
    DWORD SaveFile(const char* filename, const char* modelName);
    // Reorders the existing triangle buffer and replaces the group pointer.
    // 0x000baec0
    DWORD BuildFaceGroups();
    // Pointer publication only; no copy, validation or cleanup on insert failure.
    // 0x000ba190
    DWORD AddSphere(ModelCollisionSphere* sphere);
    // 0x000ba1a0
    DWORD AddBox(ModelCollisionBox* box);
    // Creates one28-byte box from bounds; ignores bounds/insert failure results.
    // 0x000ba240
    DWORD BuildBoxFromGeometry(const CModelGeometry* geometry);
    // 0x000b95d0
    DWORD SetInitialHeaderSize();
    // Native entry does not consume this. Writes sentinel bounds before checking vertices.
    // 0x000b95e0
    DWORD CalculateGeometryBounds(const CModelGeometry* geometry, float* minimum, float* maximum);
    // 0x000b96e0
    DWORD SetGeometryBounds(const CModelGeometry* geometry);
    // 0x000b9710
    DWORD BuildGeometry(const CModelGeometry* geometry);
    // 0x000b98a0
    bool ContainsVertex(const ModelCollisionVertex* vertex, const ModelCollisionBounds* bounds);
    // Tests any vertex inside, not full triangle/box intersection.
    // 0x000b9950
    bool TriangleHasVertexInBounds(const ModelCollisionTriangle* triangle, const ModelCollisionBounds* bounds);
};
typedef std::vector<ModelCollisionTriangle> ModelCollisionTriangleVector;
struct CModelCollisionNode
{
    ModelCollisionBounds bounds;
    DWORD unknown18;
    CModelCollisionNode *left, *right;
    ModelCollisionTriangleVector triangles;
    // Leaves bounds, unknown18 and vector allocator byte untouched.
    // 0x000bab60
    CModelCollisionNode()
    {
        right = 0;
        left = 0;
    }
    // 0x000ba750
    ~CModelCollisionNode();
    // Asymmetric traversal assumes paired children; no added null-right guard.
    // 0x000b9d10
    void CountLeaves(DWORD* count);
    // 0x000ba320
    void WriteLeaves(CModelCollisionFile* file);
    // No added depth limit or progress guard; native recurses for child count>80.
    // 0x000babf0
    void Split(CModelCollisionFile* file);
};
// Native tail adapters establish boxes at78 and spheres at80. Original template
// identifiers and owning lifecycle remain unestablished; both arrays hold pointers.
struct CModelCollisionBoxArray
{
    void** items;
    DWORD count;
    // 0x000b9a40
    void* Get(DWORD index);
    // 0x000b9a60
    DWORD GetCount();
    // 0x000b9b70
    bool Resize(DWORD size);
    // 0x000ba040
    DWORD Insert(void* value);
};
struct CModelCollisionSphereArray
{
    void** items;
    DWORD count;
    // 0x000b9a70
    void* Get(DWORD index);
    // 0x000b9a90
    DWORD GetCount();
    // 0x000b9be0
    bool Resize(DWORD size);
    // 0x000ba0a0
    DWORD Insert(void* value);
};
// Does not use incoming ECX.
// 0x000b99c0
void __stdcall ModelCollisionMinVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value);
// 0x000b9a00
void __stdcall ModelCollisionMaxVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value);
#pragma pack(pop)

STATIC_ASSERT(sizeof(ModelCollisionVertex) == 6);
STATIC_ASSERT(sizeof(ModelCollisionTriangle) == 8);
STATIC_ASSERT(sizeof(ModelCollisionBounds) == 24);
STATIC_ASSERT(sizeof(ModelCollisionFaceGroup) == 28);
STATIC_ASSERT(sizeof(ModelCollisionBox) == 28);
STATIC_ASSERT(sizeof(ModelCollisionSphere) == 20);
STATIC_ASSERT(sizeof(ModelCollisionTriangleVector) == 16);
STATIC_ASSERT(sizeof(CModelCollisionNode) == 0x34);
STATIC_ASSERT(offsetof(CModelCollisionNode, left) == 0x1c);
STATIC_ASSERT(offsetof(CModelCollisionNode, triangles) == 0x24);
STATIC_ASSERT(sizeof(CModelCollisionBoxArray) == 8);
STATIC_ASSERT(sizeof(CModelCollisionSphereArray) == 8);
// 0x0011f8d8
extern const float g_modelCollisionVertexScale;
// 0x0011f8dc
extern const float g_modelCollisionVertexInvScale;
STATIC_ASSERT(sizeof(CModelFileStream) == 0x17);
STATIC_ASSERT(sizeof(CModelFileChunk) == 0x23);
STATIC_ASSERT(sizeof(CTxdFile) == 0x2b);
STATIC_ASSERT(sizeof(CDffFile) == 0x4c);
STATIC_ASSERT(sizeof(CModelGeometry) == 0xa1);
STATIC_ASSERT(sizeof(CModelMaterialRecord) == 0xa4);
STATIC_ASSERT(sizeof(CModelSkin) == 44);
STATIC_ASSERT(offsetof(CModelGeometry, materials) == 0x58);
STATIC_ASSERT(offsetof(CModelGeometry, meshes) == 0x6d);
STATIC_ASSERT(offsetof(CDffFile, frames) == 0x34);
STATIC_ASSERT(offsetof(CModelFileStream, owned) == 0xd);
// 0x00117c9c
extern const char g_customTxdVerifyError[];
// 0x00117c60
extern const char g_customTxdCountError[];
// 0x00117dac
extern const char g_customDffVerifyError[];
// 0x00117d68
extern const char g_customDffParseError[];
// 0x00155470
extern const BYTE g_modelLzmaProperties[5];
// Uses the selected LZMA backend and allocator; preserves the native stdcall adapter.
// 0x000c5040
int __stdcall ModelLzmaEncode(BYTE* destination, DWORD* destinationLength, const BYTE* source, DWORD sourceLength, BYTE* properties, DWORD* propertySize, int level,
                              DWORD dictionary, int lc, int lp, int pb, int fastBytes, int threads);
// Does not use incoming ECX.
// 0x000bb5a0
DWORD __stdcall ModelSaveChunk(const CModelFileChunk* chunk, const char* filename);
// Other model editing/writing paths remain under recovery.
// 0x000b6610
void GameParseStreamData(const void* data, DWORD length, void* destination);

#endif // MODELFILE_H
