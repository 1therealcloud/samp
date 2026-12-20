#if defined(MATCHING)
// this object keeps the stream buffer setter copy the linker uses
#define MODELFILE_STREAM_SETBUFFER_ASM
#endif
#include "game/modelfile.h"

#include "game/custommodels.h"
#include "game/util.h"

#include <new>
#include <stdlib.h>
#include <string.h>
// 0x0011f8d8
const float g_modelCollisionVertexScale = 128.0f;
// 0x0011f8dc
const float g_modelCollisionVertexInvScale = 0.0078125f;

// 0x000b95d0
DWORD CModelCollisionFile::SetInitialHeaderSize()
{
    *(DWORD*)(nativeState + 4) = 0x74;
    return 1;
}

// 0x000b95e0
DWORD CModelCollisionFile::CalculateGeometryBounds(const CModelGeometry* geometry, float* minimum, float* maximum)
{
    minimum[0] = 100000.0f;
    minimum[1] = 100000.0f;
    minimum[2] = 100000.0f;
    maximum[0] = -100000.0f;
    maximum[1] = -100000.0f;
    maximum[2] = -100000.0f;
    if (!geometry->vertices)
        return 0;
    for (DWORD i = 0; i != (DWORD)geometry->vertexCount; ++i)
    {
        if (((float*)geometry->vertices)[i * 3] < minimum[0])
            minimum[0] = ((float*)geometry->vertices)[i * 3];
        if (((float*)geometry->vertices)[i * 3 + 1] < minimum[1])
            minimum[1] = ((float*)geometry->vertices)[i * 3 + 1];
        if (((float*)geometry->vertices)[i * 3 + 2] < minimum[2])
            minimum[2] = ((float*)geometry->vertices)[i * 3 + 2];
        if (((float*)geometry->vertices)[i * 3] > maximum[0])
            maximum[0] = ((float*)geometry->vertices)[i * 3];
        if (((float*)geometry->vertices)[i * 3 + 1] > maximum[1])
            maximum[1] = ((float*)geometry->vertices)[i * 3 + 1];
        if (((float*)geometry->vertices)[i * 3 + 2] > maximum[2])
            maximum[2] = ((float*)geometry->vertices)[i * 3 + 2];
    }
    return 1;
}

// 0x000b96e0
DWORD CModelCollisionFile::SetGeometryBounds(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, (float*)(nativeState + 0x20), (float*)(nativeState + 0x2c));
    memcpy(nativeState + 0x44, geometry->sphere + 3, 4);
    return 1;
}

// 0x000b9710
DWORD CModelCollisionFile::BuildGeometry(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, (float*)(nativeState + 0x20), (float*)(nativeState + 0x2c));
    memcpy(nativeState + 0x44, geometry->sphere + 3, 4);
    if (geometry->hasVertices)
    {
        if (*(void**)(nativeState + 0x88))
        {
            free(*(void**)(nativeState + 0x88));
            *(void**)(nativeState + 0x88) = 0;
        }
        *(void**)(nativeState + 0x88) = calloc(geometry->triangleCount, 8);
        *(DWORD*)(nativeState + 0x8c) = geometry->triangleCount;
        for (DWORD i = 0; i != (DWORD)geometry->triangleCount; ++i)
        {
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].vertices[0] = ((WORD*)geometry->triangles)[i * 4 + 3];
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].vertices[1] = ((WORD*)geometry->triangles)[i * 4];
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].vertices[2] = ((WORD*)geometry->triangles)[i * 4 + 1];
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].surface = 0;
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].lighting = 255;
        }
        if (*(void**)(nativeState + 0x90))
        {
            free(*(void**)(nativeState + 0x90));
            *(void**)(nativeState + 0x90) = 0;
        }
        *(void**)(nativeState + 0x90) = calloc(geometry->vertexCount, 6);
        *(DWORD*)(nativeState + 0x94) = geometry->vertexCount;
        for (DWORD i = 0; i != (DWORD)geometry->vertexCount; ++i)
        {
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[0] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 0] * g_modelCollisionVertexScale);
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[1] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 1] * g_modelCollisionVertexScale);
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[2] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 2] * g_modelCollisionVertexScale);
        }
        return 1;
    }
    return 0;
}

// 0x000b98a0
bool CModelCollisionFile::ContainsVertex(const ModelCollisionVertex* vertex, const ModelCollisionBounds* bounds)
{
    float point[3];
    point[0] = vertex->values[0] * g_modelCollisionVertexInvScale;
    point[1] = vertex->values[1] * g_modelCollisionVertexInvScale;
    point[2] = vertex->values[2] * g_modelCollisionVertexInvScale;
    if (point[0] >= bounds->minimum[0] && point[0] <= bounds->maximum[0] && point[1] >= bounds->minimum[1] && point[1] <= bounds->maximum[1] && point[2] >= bounds->minimum[2] &&
        point[2] <= bounds->maximum[2])
        return true;
    return false;
}

// 0x000b9950
bool CModelCollisionFile::TriangleHasVertexInBounds(const ModelCollisionTriangle* triangle, const ModelCollisionBounds* bounds)
{
    ModelCollisionVertex* vertices = *(ModelCollisionVertex**)(nativeState + 0x90);
    if (ContainsVertex(vertices + triangle->vertices[0], bounds) || ContainsVertex(vertices + triangle->vertices[1], bounds) ||
        ContainsVertex(vertices + triangle->vertices[2], bounds))
        return true;
    return false;
}

// 0x000b99c0
void CModelCollisionFile::MinVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value)
{
    if (value->values[0] < target->values[0])
        target->values[0] = value->values[0];
    if (value->values[1] < target->values[1])
        target->values[1] = value->values[1];
    if (value->values[2] < target->values[2])
        target->values[2] = value->values[2];
}

// 0x000b9a00
void CModelCollisionFile::MaxVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value)
{
    if (value->values[0] > target->values[0])
        target->values[0] = value->values[0];
    if (value->values[1] > target->values[1])
        target->values[1] = value->values[1];
    if (value->values[2] > target->values[2])
        target->values[2] = value->values[2];
}

// 0x000b9d10
void CModelCollisionNode::CountLeaves(DWORD* count)
{
    if (left)
    {
        left->CountLeaves(count);
        right->CountLeaves(count);
        return;
    }
    if (triangles.size() > 0)
        ++*count;
}

// 0x000b9d50
DWORD CModelCollisionFile::SaveFile(const char* filename, const char* modelName)
{
    CModelFileStream output;
    DWORD i;
    strncpy((char*)nativeState + 8, modelName, 20);
    SetInitialHeaderSize();
    output.Write(nativeState, 0x78);
    CModelCollisionSphereArray* spheres = (CModelCollisionSphereArray*)(nativeState + 0x80);
    CModelCollisionBoxArray* boxes = (CModelCollisionBoxArray*)(nativeState + 0x78);
    DWORD total = spheres->GetCount();
    if (total)
    {
        DWORD offset = output.GetPosition() - 4;
        *(WORD*)(nativeState + 0x48) = (WORD)total;
        for (i = 0; i != total; ++i)
            if (i < *(DWORD*)(nativeState + 0x80 + 4) && (*(DWORD**)(nativeState + 0x80))[i])
                output.Write(spheres->Get(i), 20);
        *(DWORD*)(nativeState + 4) += output.GetPosition() - offset - 4;
        *(DWORD*)(nativeState + 0x54) = offset;
    }
    total = boxes->GetCount();
    if (total)
    {
        DWORD offset = output.GetPosition() - 4;
        *(WORD*)(nativeState + 0x4a) = (WORD)total;
        for (i = 0; i != total; ++i)
            if (i < *(DWORD*)(nativeState + 0x78 + 4) && (*(DWORD**)(nativeState + 0x78))[i])
                output.Write(boxes->Get(i), 28);
        *(DWORD*)(nativeState + 4) += output.GetPosition() - offset - 4;
        *(DWORD*)(nativeState + 0x58) = offset;
    }
    if (*(DWORD*)(nativeState + 0x9c))
    {
        DWORD offset = output.GetPosition();
        *(DWORD*)(nativeState + 0x50) |= 8;
        output.Write(*(void**)(nativeState + 0x98), *(DWORD*)(nativeState + 0x9c) * 28);
        *(DWORD*)(nativeState + 4) += output.GetPosition() - offset;
        output.WriteDword(*(DWORD*)(nativeState + 0x9c));
        *(DWORD*)(nativeState + 4) += 4;
    }
    if (*(DWORD*)(nativeState + 0x8c))
    {
        DWORD offset = output.GetPosition() - 4;
        CModelArray<DWORD>* faces = (CModelArray<DWORD>*)(nativeState + 0x88);
        DWORD faceCount = faces->count;
        output.Write(faces->items, faceCount * 8);
        *(WORD*)(nativeState + 0x4c) = (WORD)faceCount;
        *(DWORD*)(nativeState + 4) += output.GetPosition() - offset - 4;
        *(DWORD*)(nativeState + 0x64) = offset;
    }
    if (*(DWORD*)(nativeState + 0x94))
    {
        DWORD offset = output.GetPosition() - 4;
        CModelArray<DWORD>* vertices = (CModelArray<DWORD>*)(nativeState + 0x90);
        output.Write(vertices->items, vertices->count * 6);
        *(DWORD*)(nativeState + 4) += output.GetPosition() - offset - 4;
        *(DWORD*)(nativeState + 0x60) = offset;
    }
    output.position = 0;
    output.ended = 0;
    output.Write(nativeState, 0x78);
    output.SaveFile(filename);
    return 1;
}

// 0x000ba190
DWORD CModelCollisionFile::AddSphere(ModelCollisionSphere* sphere)
{
    return ((CModelCollisionSphereArray*)(nativeState + 0x80))->Insert(sphere);
}

// 0x000ba1a0
DWORD CModelCollisionFile::AddBox(ModelCollisionBox* box)
{
    return ((CModelCollisionBoxArray*)(nativeState + 0x78))->Insert(box);
}

// 0x000ba240
DWORD CModelCollisionFile::BuildBoxFromGeometry(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, (float*)(nativeState + 0x20), (float*)(nativeState + 0x2c));
    memcpy(nativeState + 0x44, geometry->sphere + 3, 4);
    ModelCollisionBox* box = (ModelCollisionBox*)calloc(1, 28);
    memcpy(box->bounds.minimum, nativeState + 0x20, 12);
    memcpy(box->bounds.maximum, nativeState + 0x2c, 12);
    box->data[3] = box->data[2] = 255;
    box->data[0] = 0;
    AddBox(box);
    return 1;
}

// 0x000ba320
void CModelCollisionNode::WriteLeaves(CModelCollisionFile* file)
{
    if (left)
    {
        left->WriteLeaves(file);
        right->WriteLeaves(file);
    }
    else if (triangles.size() > 0)
    {
        ModelCollisionFaceGroup** groups = (ModelCollisionFaceGroup**)(file->nativeState + 0x98);
        DWORD* groupCount = (DWORD*)(file->nativeState + 0x9c);
        DWORD* triangleCount = (DWORD*)(file->nativeState + 0x8c);
        (*groups)[*groupCount].first = (WORD)*triangleCount;
        (*groups)[*groupCount].last = (WORD)(*triangleCount + triangles.size() - 1);
        ModelCollisionVertex* vertices = *(ModelCollisionVertex**)(file->nativeState + 0x90);
        ModelCollisionVertex minimum = vertices[triangles[0].vertices[0]];
        ModelCollisionVertex maximum = vertices[triangles[0].vertices[0]];
        for (DWORD i = 0; i < triangles.size(); i++)
        {
            (*(ModelCollisionTriangle**)(file->nativeState + 0x88))[*triangleCount + i] = triangles[i];
            vertices = *(ModelCollisionVertex**)(file->nativeState + 0x90);
            file->MinVertex(&minimum, &vertices[triangles[i].vertices[0]]);
            file->MinVertex(&minimum, &vertices[triangles[i].vertices[1]]);
            file->MinVertex(&minimum, &vertices[triangles[i].vertices[2]]);
            file->MaxVertex(&maximum, &vertices[triangles[i].vertices[0]]);
            file->MaxVertex(&maximum, &vertices[triangles[i].vertices[1]]);
            file->MaxVertex(&maximum, &vertices[triangles[i].vertices[2]]);
        }
        (*groups)[*groupCount].bounds.minimum[0] = minimum.values[0] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.minimum[1] = minimum.values[1] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.minimum[2] = minimum.values[2] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.maximum[0] = maximum.values[0] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.maximum[1] = maximum.values[1] * g_modelCollisionVertexInvScale;
        (*groups)[*groupCount].bounds.maximum[2] = maximum.values[2] * g_modelCollisionVertexInvScale;
        ++*groupCount;
        *triangleCount += triangles.size();
    }
}

#if defined(MATCHING)
// the original emits a second copy of the triangle vector destructor body
struct ModelCollisionTriangleStorage : ModelCollisionTriangleVector
{
    void Free();
};

// 0x000ba720
void ModelCollisionTriangleStorage::Free()
{
    if (sizeof(int) == 0)
        ((ModelCollisionTriangleVector*)0)->begin();
    if (_Myfirst)
        ::operator delete(_Myfirst);
    _Myfirst = 0;
    _Mylast = 0;
    _Myend = 0;
}
#endif

// 0x000ba750
CModelCollisionNode::~CModelCollisionNode()
{
    delete left;
    delete right;
}

// 0x000babf0
void CModelCollisionNode::Split(CModelCollisionFile* file)
{
    left = new CModelCollisionNode;
    right = new CModelCollisionNode;
    memcpy(left->bounds.minimum, bounds.minimum, 12);
    memcpy(left->bounds.maximum, bounds.maximum, 12);
    memcpy(right->bounds.minimum, bounds.minimum, 12);
    memcpy(right->bounds.maximum, bounds.maximum, 12);
    float size[3];
    size[0] = bounds.maximum[0] - bounds.minimum[0];
    size[1] = bounds.maximum[1] - bounds.minimum[1];
    size[2] = bounds.maximum[2] - bounds.minimum[2];
    if (size[0] > size[1] && size[0] > size[2])
    {
        left->bounds.maximum[0] = bounds.minimum[0] + size[0] * 0.5f;
        right->bounds.minimum[0] = bounds.minimum[0] + size[0] * 0.5f;
    }
    else if (size[1] > size[2])
    {
        left->bounds.maximum[1] = bounds.minimum[1] + size[1] * 0.5f;
        right->bounds.minimum[1] = bounds.minimum[1] + size[1] * 0.5f;
    }
    else
    {
        left->bounds.maximum[2] = bounds.minimum[2] + size[2] * 0.5f;
        right->bounds.minimum[2] = bounds.minimum[2] + size[2] * 0.5f;
    }
    for (DWORD i = 0; i < triangles.size(); ++i)
    {
        if (file->TriangleHasVertexInBounds(&triangles[i], &left->bounds))
            left->triangles.push_back(triangles[i]);
        else
            right->triangles.push_back(triangles[i]);
    }
    // frees the storage too, leaving an empty vector
    triangles.ModelCollisionTriangleVector::~ModelCollisionTriangleVector();
    if (left->triangles.size() > 80)
        left->Split(file);
    if (right->triangles.size() > 80)
        right->Split(file);
}

// 0x000baec0
DWORD CModelCollisionFile::BuildFaceGroups()
{
    CModelCollisionNode root;
    for (DWORD i = 0; i < *(DWORD*)(nativeState + 0x8c); ++i)
        root.triangles.push_back((*(ModelCollisionTriangle**)(nativeState + 0x88))[i]);
    memcpy(&root.bounds.maximum, nativeState + 0x2c, 12);
    memcpy(&root.bounds.minimum, nativeState + 0x20, 12);
    root.Split(this);
    DWORD count = 0;
    if (root.left)
    {
        root.left->CountLeaves(&count);
        root.right->CountLeaves(&count);
    }
    else if (root.triangles.size() > 0)
        count = 1;
    *(void**)(nativeState + 0x98) = calloc(count, 28);
    *(DWORD*)(nativeState + 0x9c) = 0;
    *(DWORD*)(nativeState + 0x8c) = 0;
    root.WriteLeaves(this);
    return count;
}

#if defined(MATCHING)
// its register use differs from the c version in the header
// 0x000bb040
// clang-format off
__declspec(naked) inline void CModelFileStream::SetBuffer(BYTE*, DWORD)
{
    __asm {
        mov eax, [esp + 4]
        xor edx, edx
        mov [ecx], eax
        mov eax, [esp + 8]
        mov [ecx + 8], eax
        mov [ecx + 4], edx
        mov [ecx + 0xc], dl
        mov [ecx + 0xd], dl
        ret 8
    }
}
// clang-format on
#endif
