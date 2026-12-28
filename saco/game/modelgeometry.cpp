#include "game/modelfile.h"

#include "game/custommodels.h"
#include "game/modelvector.h"
#include "game/util.h"

#include <Alloc.h>
#include <LzmaDec.h>
#include <LzmaEnc.h>

#include <new>
#include <stdlib.h>
#include <string.h>
extern "C" __int64 __cdecl _ftol2();

struct ModelGeometryTriangle
{
    WORD first, second, material, third;
};

void ModelLightColor(BYTE* result, const BYTE* color, const CVector* normal, const CVector* direction, float minimum, float maximum)
{
    if (direction->x == 0 && direction->y == 0 && direction->z == 0)
    {
        result[0] = color[0];
        result[1] = color[1];
        result[2] = color[2];
        return;
    }
    float brightness = ModelDotProduct(normal, direction) > 0 ? ModelDotProduct(normal, direction) : 0;
    if (brightness > maximum)
        brightness = maximum;
    if (brightness < minimum)
        brightness = minimum;
    result[0] = (BYTE)(int)(color[0] * brightness);
    result[1] = (BYTE)(int)(color[1] * brightness);
    result[2] = (BYTE)(int)(color[2] * brightness);
}

void CModelGeometry::CalculateNormals()
{
    CVector a, b, normal;
    int i = 0;
    while (i != triangleCount)
    {
        CVector* first = &((CVector*)vertices)[((ModelGeometryTriangle*)triangles)[i].first];
        CVector* second = &((CVector*)vertices)[((ModelGeometryTriangle*)triangles)[i].second];
        CVector* third = &((CVector*)vertices)[((ModelGeometryTriangle*)triangles)[i].third];
        ModelSubtract(&a, first, second);
        ModelSubtract(&b, third, second);
        ModelCrossProduct(&normal, &a, &b);
        CVector* target = &((CVector*)normals)[((ModelGeometryTriangle*)triangles)[i].first];
        ModelAdd(target, target, &normal);
        target = &((CVector*)normals)[((ModelGeometryTriangle*)triangles)[i].second];
        ModelAdd(target, target, &normal);
        target = &((CVector*)normals)[((ModelGeometryTriangle*)triangles)[i].third];
        ModelAdd(target, target, &normal);
        i++;
    }
    i = 0;
    while (i != vertexCount)
    {
        ModelNormalize(&((CVector*)normals)[i], &((CVector*)normals)[i]);
        i++;
    }
}

DWORD CModelGeometry::GenerateNormals()
{
    if (!(flags & 0x10) && !hasNormals && !normals)
    {
        flags |= 0x10;
        hasNormals = 1;
        normals = calloc(vertexCount, 12);
        CalculateNormals();
        return 1;
    }
    return 0;
}

DWORD CModelGeometry::SetRepeatedVertexColors(const BYTE* first, const BYTE* second, const CVector* firstDirection, const CVector* secondDirection, float minimum, float maximum)
{
    modified = 1;
    flags = (WORD)((flags & 0xffdf) | 8);
    if (colors)
    {
        free(colors);
        colors = 0;
    }
    if (nightColors)
    {
        free(nightColors);
        nightColors = 0;
    }
    hasColors = 1;
    hasNightColors = 1;
    colors = calloc(vertexCount, 4);
    nightColors = calloc(vertexCount, 4);
    int i;
    CVector normal;
    i = 0;
    while (i != vertexCount)
    {
        ((BYTE*)colors)[i * 4] = first[0];
        ((BYTE*)colors)[i * 4 + 1] = first[1];
        ((BYTE*)colors)[i * 4 + 2] = first[2];
        ((BYTE*)colors)[i * 4 + 3] = first[3];
        if (hasNormals && firstDirection)
        {
            normal.x = ((CVector*)normals)[i].x;
            normal.y = ((CVector*)normals)[i].y;
            normal.z = ((CVector*)normals)[i].z;
            ModelLightColor((BYTE*)colors + i * 4, first, &normal, firstDirection, minimum, maximum);
        }
        i++;
    }
    i = 0;
    while (i != vertexCount)
    {
        ((BYTE*)nightColors)[i * 4] = second[0];
        ((BYTE*)nightColors)[i * 4 + 1] = second[1];
        ((BYTE*)nightColors)[i * 4 + 2] = second[2];
        ((BYTE*)nightColors)[i * 4 + 3] = second[3];
        if (hasNormals && secondDirection)
        {
            normal.x = ((CVector*)normals)[i].x;
            normal.y = ((CVector*)normals)[i].y;
            normal.z = ((CVector*)normals)[i].z;
            ModelLightColor((BYTE*)nightColors + i * 4, second, &normal, secondDirection, minimum, maximum);
        }
        i++;
    }
    return 1;
}

// 0x000bc600
CModelFileChunk* CModelGeometry::ReadChunk(CModelFileStream* input)
{
    if (!input->length)
        return 0;
    if (input->ended)
        return 0;
    CModelFileChunk* chunk = new CModelFileChunk;
    chunk->type = input->ReadDword();
    chunk->length = input->ReadDword();
    chunk->build = input->ReadWord();
    chunk->version = input->ReadWord();
    chunk->stream.SetBuffer(input->data + input->position, chunk->length);
    input->Skip(chunk->length);
    return chunk;
}

// 0x000bc710
DWORD CModelGeometry::AppendChunk(CModelFileChunk* parent, const CModelFileChunk* child)
{
    if (!parent || !child)
        return 0;
    parent->stream.Write(child, 12);
    parent->stream.Write(child->stream.data, child->stream.length);
    parent->length += child->stream.length + 12;
    return 1;
}

// 0x000bc760
bool CModelGeometry::ReadSkin(CModelFileStream* input)
{
    if (vertexCount <= 0)
        return false;
    skin.boneCount = input->ReadByte();
    skin.usedBoneCount = input->ReadByte();
    skin.maxWeights = input->ReadByte();
    skin.unknown3 = input->ReadByte();
    if (skin.boneCount >= 64 || skin.usedBoneCount > skin.boneCount)
        return false;
    skin.usedBones = calloc(skin.usedBoneCount, 1);
    input->Read(skin.usedBones, skin.usedBoneCount);
    skin.indices = calloc(vertexCount, 4);
    input->Read(skin.indices, (DWORD)vertexCount * 4);
    skin.weights = calloc(vertexCount, 16);
    input->Read(skin.weights, (DWORD)vertexCount * 16);
    skin.matrices = calloc(skin.boneCount, 64);
    input->Read(skin.matrices, (DWORD)skin.boneCount * 64);
    skin.boneLimit = input->ReadDword();
    skin.splitMeshCount = input->ReadDword();
    skin.splitRunCount = input->ReadDword();
    if (skin.boneLimit > 0 || skin.splitMeshCount > 0 || skin.splitRunCount > 0)
        return false;
    return true;
}

// 0x000bc900
CModelFileChunk* CModelGeometry::BuildStructure()
{
    CModelFileChunk* chunk = new CModelFileChunk;
    chunk->type = 1;
    {
        // inlined here, the stream keeps an out of line copy
        WORD value = flags;
        chunk->stream.Write(&value, 2);
    }
    {
        // inlined here, the stream keeps an out of line copy
        WORD value = textureSets;
        chunk->stream.Write(&value, 2);
    }
    chunk->stream.WriteDword((DWORD)triangleCount);
    chunk->stream.WriteDword((DWORD)vertexCount);
    chunk->stream.WriteDword((DWORD)morphCount);
    if ((flags & 8) && hasColors)
        chunk->stream.Write(colors, (DWORD)vertexCount * 4);
    if (flags & 0x84)
        chunk->stream.Write(uv, (DWORD)vertexCount * 8);
    chunk->stream.Write(triangles, (DWORD)triangleCount * 8);
    chunk->stream.Write(sphere, 16);
    chunk->stream.WriteDword(hasVertices);
    chunk->stream.WriteDword(hasNormals);
    if (hasVertices && vertices)
        chunk->stream.Write(vertices, (DWORD)vertexCount * 12);
    if ((flags & 0x10) && normals)
        chunk->stream.Write(normals, (DWORD)vertexCount * 12);
    chunk->length = chunk->stream.length;
    return chunk;
}

// 0x000bca90
bool CModelGeometry::RemoveExtension(DWORD type)
{
    CModelFileChunk* replacement = new CModelFileChunk;
    replacement->type = 3;
    extension->stream.Reset();
    while (extension->stream.Remaining() >= 12)
    {
        DWORD header[3];
        extension->stream.Read(header, 12);
        if (header[0] != type)
        {
            replacement->stream.Write(header, 12);
            replacement->stream.Write(extension->stream.Current(), header[1]);
        }
        extension->stream.Skip(header[1]);
    }
    replacement->length = replacement->stream.length;
    if (extension)
    {
        delete extension;
        extension = 0;
    }
    extension = replacement;
    return true;
}

// 0x000bcbc0
bool CModelGeometry::CopySecondaryColors(const CModelGeometry* other)
{
    if (!other->HasVertexColors())
        return false;
    if (nightColors)
    {
        free(nightColors);
        nightColors = 0;
    }
    nightColors = calloc(vertexCount, 4);
    memcpy(nightColors, colors, (DWORD)vertexCount * 4);
    int count = other->GetVertexCount();
    if (count > vertexCount)
        count = vertexCount;
    memcpy(nightColors, other->GetVertexColors(), (DWORD)count * 4);
    hasNightColors = 1;
    modified = 1;
    return true;
}

// 0x000bcc40
CModelFileChunk* CModelGeometry::BuildChunk()
{
    CModelFileChunk* chunk = new CModelFileChunk;
    CModelFileChunk* structure = BuildStructure();
    chunk->type = 0xf;
    AppendChunk(chunk, structure);
    if (structure)
        delete structure;
    AppendChunk(chunk, material);
    if (nightColors)
    {
        CModelFileChunk* secondary = new CModelFileChunk;
        secondary->type = 0x253f2f9;
        secondary->stream.WriteDword(0x37505050);
        secondary->stream.Write(nightColors, (DWORD)vertexCount * 4);
        secondary->length = secondary->stream.length;
        RemoveExtension(0x253f2f9);
        AppendChunk(extension, secondary);
        delete secondary;
    }
    AppendChunk(chunk, extension);
    return chunk;
}

// 0x000bce70
bool CModelGeometry::ReadExtensions(CModelFileStream* input)
{
    extension = ReadChunk(input);
    if (extension->type == 3)
    {
        while (extension->stream.Remaining() > 12)
        {
            DWORD header[3];
            extension->stream.Read(header, 12);
            if (header[0] == 0x50e)
            {
                hasMeshes = 1;
                DWORD value = 0;
                extension->stream.Read(&value, 4);
                meshFlags = value;
                value = 0;
                extension->stream.Read(&value, 4);
                meshCount = value;
                value = 0;
                extension->stream.Read(&value, 4);
                meshIndexCount = value;
                if (meshCount >= 100000)
                {
                    SetError(0xabe5);
                    return false;
                }
                for (DWORD i = 0; i < meshCount; ++i)
                {
                    CModelMesh* mesh = (CModelMesh*)calloc(1, sizeof(CModelMesh));
                    value = 0;
                    extension->stream.Read(&value, 4);
                    mesh->indexCount = value;
                    value = 0;
                    extension->stream.Read(&value, 4);
                    mesh->material = value;
                    void* indices = calloc(mesh->indexCount, 4);
                    mesh->indices = indices;
                    extension->stream.Read(indices, mesh->indexCount * 4);
                    meshes.Insert(mesh);
                }
            }
            else if (header[0] == 0x253f2fd)
            {
                extension->stream.Skip(header[1]);
            }
            else if (header[0] == 0x253f2f9)
            {
                if (((header[1] - 4) >> 2) == (DWORD)vertexCount)
                {
                    hasNightColors = 1;
                    extension->stream.Skip(4);
                    nightColors = calloc(vertexCount, 4);
                    if (!nightColors || extension->stream.Remaining() < (DWORD)vertexCount * 4)
                    {
                        SetError(0xabe1);
                        SetDetail(0x253f2f9);
                        return false;
                    }
                    extension->stream.Read(nightColors, (DWORD)vertexCount * 4);
                }
            }
            else if (header[0] == 0x116)
            {
                DWORD previous = extension->stream.position;
                if (!ReadSkin(&extension->stream) || header[1] != extension->stream.position - previous)
                {
                    SetError(0xabe7);
                    SetDetail(0x116);
                    return false;
                }
            }
            else if (header[0] == 0x105)
            {
                extension->stream.Skip(header[1]);
            }
            else if (header[0] == 0x253f2f8)
            {
                extension->stream.Skip(header[1]);
            }
            else
            {
                SetError(0xabe2);
                SetDetail(header[0]);
                return false;
            }
        }
        return true;
    }
    SetError(0xabf2);
    SetDetail(0);
    return false;
}

// 0x000bd180
bool CModelGeometry::ReadMaterial(CModelFileStream* input)
{
    CModelMaterialRecord* record = (CModelMaterialRecord*)calloc(1, 0xa4);
    DWORD header[3], texture[3], structure[3], string[3], extension[3], nested[3];
    input->Read(header, 12);
    if (header[0] == 1 && header[1] == 28)
    {
        record->values[0] = input->ReadDword();
        record->values[1] = input->ReadDword();
        record->values[2] = input->ReadDword();
        record->values[3] = input->ReadDword();
        {
            float value = 0;
            input->Read(&value, 4);
            record->ambient = value;
        }
        {
            float value = 0;
            input->Read(&value, 4);
            record->specular = value;
        }
        {
            float value = 0;
            input->Read(&value, 4);
            record->diffuse = value;
        }
        if (record->values[3] > 2)
        {
            SetError(0xabe8);
            SetDetail(record->values[3]);
            free(record);
            return false;
        }
        for (DWORD i = 0; i != record->values[3]; ++i)
        {
            input->Read(texture, 12);
            if (texture[0] == 6)
            {
                input->Read(structure, 12);
                if (structure[0] != 1 || structure[1] != 4)
                {
                    SetError(0xabe7);
                    SetDetail(4);
                    free(record);
                    return false;
                }
                record->textures[i].flags = input->ReadDword();
                input->Read(string, 12);
                if (string[0] != 2 || string[1] > 32)
                {
                    SetError(0xabe7);
                    SetDetail(5);
                    free(record);
                    return false;
                }
                input->Read(record->textures[i].name, string[1]);
                input->Read(string, 12);
                if (string[0] != 2 || string[1] > 32)
                {
                    SetError(0xabe7);
                    SetDetail(6);
                    free(record);
                    return false;
                }
                input->Read(record->textures[i].mask, string[1]);
                input->Read(extension, 12);
                if (extension[0] == 3)
                {
                    if (extension[1])
                        input->Skip(extension[1]);
                }
                else if (extension[1])
                {
                    SetError(0xabe7);
                    SetDetail(7);
                    free(record);
                    return false;
                }
            }
        }
        input->Read(extension, 12);
        if (extension[0] == 3)
        {
            DWORD remaining = extension[1];
            while (remaining)
            {
                input->Read(nested, 12);
                remaining -= 12;
                if (nested[0] == 0x253f2fc)
                {
                    input->Skip(nested[1]);
                    remaining -= nested[1];
                    continue;
                }
                if (nested[0] == 0x253f2f6)
                {
                    input->Skip(nested[1]);
                    remaining -= nested[1];
                    continue;
                }
                if (nested[0] == 0x120)
                {
                    input->Skip(nested[1]);
                    remaining -= nested[1];
                    continue;
                }
                if (nested[0] == 0x135)
                {
                    input->Skip(nested[1]);
                    remaining -= nested[1];
                    continue;
                }
                SetError(0xabe2);
                SetDetail(nested[0]);
                free(record);
                return false;
            }
            materials.Insert(record);
            return true;
        }
        SetError(0xabe7);
        SetDetail(8);
        free(record);
        return false;
    }
    SetError(0xabe7);
    SetDetail(9);
    if (record)
        free(record);
    return false;
}

// 0x000bd5f0
bool CModelGeometry::ReadMaterials(CModelFileStream* input)
{
    material = ReadChunk(input);
    if (material->type == 8)
    {
        DWORD header[3], entry[3];
        material->stream.Read(header, 12);
        if (header[0] == 1)
        {
            materialCount = material->stream.ReadDword();
            material->stream.Skip(header[1] - 4);
            if (materialCount <= 0 || materialCount >= 256)
            {
                SetError(0xabe9);
                return false;
            }
            for (int i = 0; i < materialCount; ++i)
            {
                material->stream.Read(entry, 12);
                if (entry[0] == 7)
                {
                    if (!ReadMaterial(&material->stream))
                    {
                        SetError(0xabe9);
                        return false;
                    }
                }
            }
        }
        return true;
    }
    else
    {
        SetError(0xabf3);
        return false;
    }
}

// 0x000bd700
bool CModelGeometry::Read(CModelFileStream* input, WORD version)
{
    DWORD flagsValue = 0;
    input->Read(&flagsValue, 2);
    flags = (WORD)flagsValue;
    DWORD value = 0;
    input->Read(&value, 2);
    textureSets = (WORD)value;
    value = 0;
    input->Read(&value, 4);
    triangleCount = (int)value;
    value = 0;
    input->Read(&value, 4);
    vertexCount = (int)value;
    value = 0;
    input->Read(&value, 4);
    morphCount = (int)value;
    if ((WORD)((version >> 6) + 0x300) < 0x340)
    {
        input->ReadDword();
        input->ReadDword();
        input->ReadDword();
    }
    if (input->ended)
    {
        SetError(0xabe1);
        return false;
    }
    if (triangleCount < 0 || triangleCount > 100000)
    {
        SetError(0xabe5);
        return false;
    }
    if (vertexCount < 0 || vertexCount > 200000)
    {
        SetError(0xabe4);
        return false;
    }
    if (flags & 8)
    {
        hasColors = 1;
        colors = calloc(vertexCount, 4);
        if (!colors || input->Remaining() < (DWORD)vertexCount * 4)
        {
            SetError(0xabe1);
            return false;
        }
        input->Read(colors, (DWORD)vertexCount * 4);
    }
    if (flags & 0x84)
    {
        uv = calloc(vertexCount, 8);
        if (!uv || input->Remaining() < (DWORD)vertexCount * 8)
        {
            SetError(0xabe1);
            return false;
        }
        input->Read(uv, (DWORD)vertexCount * 8);
    }
    triangles = calloc(triangleCount, 8);
    if (!triangles || input->Remaining() < (DWORD)triangleCount * 8)
    {
        SetError(0xabe1);
        return false;
    }
    input->Read(triangles, (DWORD)triangleCount * 8);
    if (input->ended)
    {
        SetError(0xabe1);
        return false;
    }
    input->Read(sphere, 16);
    hasVertices = input->ReadDwordOutOfLine();
    hasNormals = input->ReadDwordOutOfLine();
    if (hasVertices)
    {
        vertices = calloc(vertexCount, 12);
        if (!vertices || input->Remaining() < (DWORD)vertexCount * 12)
        {
            SetError(0xabe1);
            return false;
        }
        input->Read(vertices, (DWORD)vertexCount * 12);
    }
    if (flags & 0x10)
    {
        normals = calloc(vertexCount, 12);
        if (!normals || input->Remaining() < (DWORD)vertexCount * 12)
        {
            SetError(0xabe1);
            return false;
        }
        input->Read(normals, (DWORD)vertexCount * 12);
    }
    if (!ReadMaterials(input))
    {
        SetError(0xabea);
        return false;
    }
    if (!ReadExtensions(input))
    {
        SetError(0xabeb);
        return false;
    }
    return true;
}
