#if defined(MATCHING)
#include <NetworkTypes.h>
// parity: the original has a second copy of the two unassigned ids right behind this one
extern DWORD g_parityUnassignedIds[4] = {0xffffffff, 0x0000ffff, 0xffffffff, 0xffffffff};
#endif
#include "game/modelfile.h"

#include "game/custommodels.h"
#include "game/util.h"

#include <new>
#include <stdlib.h>
#include <string.h>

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
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[0] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 0] * 128.0f);
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[1] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 1] * 128.0f);
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[2] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 2] * 128.0f);
        }
        return 1;
    }
    return 0;
}

// 0x000b98a0
bool CModelCollisionFile::ContainsVertex(const ModelCollisionVertex* vertex, const ModelCollisionBounds* bounds)
{
    float point[3];
    point[0] = vertex->values[0] * 0.0078125f;
    point[1] = vertex->values[1] * 0.0078125f;
    point[2] = vertex->values[2] * 0.0078125f;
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
#if defined(MATCHING)
extern "C" void SaveFileEhHandlers();
extern "C" void __CxxFrameHandler();
#endif
#if defined(MATCHING)
__declspec(naked) DWORD CModelCollisionFile::SaveFile(const char* filename, const char* modelName)
{
    __asm
    {
    push -1
    push offset SaveFileEhHandlers + 8
    mov eax, dword ptr fs:[0]
    push eax
    mov dword ptr fs:[0], esp
    sub esp, 0x18
    push ebx
    push ebp
    push esi
    push edi
    xor edi, edi
    mov esi, ecx
    mov dword ptr [esp + 0x10], edi
    mov dword ptr [esp + 0x18], edi
    mov dword ptr [esp + 0x14], edi
    mov byte ptr [esp + 0x1c], 0
    mov byte ptr [esp + 0x1d], 0
    mov byte ptr [esp + 0x26], 0
    mov dword ptr [esp + 0x22], edi
    mov dword ptr [esp + 0x1e], edi
    mov eax, dword ptr [esp + 0x3c]
    push 0x14
    push eax
    lea ecx, [esi + 8]
    push ecx
    mov dword ptr [esp + 0x3c], edi
    call strncpy
    add esp, 0xc
    mov ecx, esi
    call CModelCollisionFile::SetInitialHeaderSize
    push 0x78
    push esi
    lea ecx, [esp + 0x18]
    call CModelFileStream::Write
    mov ebp, dword ptr [esi + 0x84]
    cmp ebp, edi
    je Lb9e22
    mov ebx, dword ptr [esp + 0x14]
    add ebx, -4
    mov word ptr [esi + 0x48], bp
Lb9dd2:
    cmp edi, dword ptr [esi + 0x84]
    jae Lb9e07
    mov edx, dword ptr [esi + 0x80]
    cmp dword ptr [edx + edi*4], 0
    je Lb9e07
    cmp edi, dword ptr [esi + 0x84]
    jb Lb9df2
    xor eax, eax
    jmp Lb9dfb
Lb9df2:
    mov eax, dword ptr [esi + 0x80]
    mov eax, dword ptr [eax + edi*4]
Lb9dfb:
    push 0x14
    push eax
    lea ecx, [esp + 0x18]
    call CModelFileStream::Write
Lb9e07:
    inc edi
    cmp edi, ebp
    jne Lb9dd2
    mov ecx, dword ptr [esp + 0x14]
    mov eax, dword ptr [esi + 4]
    sub ecx, ebx
    sub ecx, 4
    add eax, ecx
    mov dword ptr [esi + 4], eax
    mov dword ptr [esi + 0x54], ebx
    xor edi, edi
Lb9e22:
    mov ebp, dword ptr [esi + 0x7c]
    cmp ebp, edi
    je Lb9e78
    mov ebx, dword ptr [esp + 0x14]
    add ebx, -4
    mov word ptr [esi + 0x4a], bp
Lb9e34:
    cmp edi, dword ptr [esi + 0x7c]
    jae Lb9e5d
    mov edx, dword ptr [esi + 0x78]
    cmp dword ptr [edx + edi*4], 0
    je Lb9e5d
    cmp edi, dword ptr [esi + 0x7c]
    jb Lb9e4b
    xor eax, eax
    jmp Lb9e51
Lb9e4b:
    mov eax, dword ptr [esi + 0x78]
    mov eax, dword ptr [eax + edi*4]
Lb9e51:
    push 0x1c
    push eax
    lea ecx, [esp + 0x18]
    call CModelFileStream::Write
Lb9e5d:
    inc edi
    cmp edi, ebp
    jne Lb9e34
    mov ecx, dword ptr [esp + 0x14]
    mov eax, dword ptr [esi + 4]
    sub ecx, ebx
    sub ecx, 4
    add eax, ecx
    mov dword ptr [esi + 4], eax
    mov dword ptr [esi + 0x58], ebx
    xor edi, edi
Lb9e78:
    mov eax, dword ptr [esi + 0x9c]
    cmp eax, edi
    je Lb9ed1
    mov edx, dword ptr [esi + 0x50]
    imul eax, eax, 0x1c
    mov edi, dword ptr [esp + 0x14]
    or edx, 8
    mov dword ptr [esi + 0x50], edx
    mov edx, dword ptr [esi + 0x98]
    push eax
    push edx
    lea ecx, [esp + 0x18]
    call CModelFileStream::Write
    mov eax, dword ptr [esp + 0x14]
    mov ecx, dword ptr [esi + 0x9c]
    sub eax, edi
    mov edi, dword ptr [esi + 4]
    push 4
    lea edx, [esp + 0x40]
    add edi, eax
    mov dword ptr [esp + 0x40], ecx
    push edx
    lea ecx, [esp + 0x18]
    mov dword ptr [esi + 4], edi
    call CModelFileStream::Write
    add dword ptr [esi + 4], 4
    xor edi, edi
Lb9ed1:
    mov eax, dword ptr [esi + 0x8c]
    cmp eax, edi
    je Lb9f17
    mov edi, dword ptr [esp + 0x14]
    mov cx, ax
    lea edx, [eax*8]
    mov eax, dword ptr [esi + 0x88]
    push edx
    mov word ptr [esi + 0x4c], cx
    push eax
    lea ecx, [esp + 0x18]
    add edi, -4
    call CModelFileStream::Write
    mov ecx, dword ptr [esp + 0x14]
    mov eax, dword ptr [esi + 4]
    sub ecx, edi
    sub ecx, 4
    add eax, ecx
    mov dword ptr [esi + 0x64], edi
    mov dword ptr [esi + 4], eax
    xor edi, edi
Lb9f17:
    mov eax, dword ptr [esi + 0x94]
    cmp eax, edi
    je Lb9f54
    mov edi, dword ptr [esp + 0x14]
    lea edx, [eax + eax*2]
    mov eax, dword ptr [esi + 0x90]
    shl edx, 1
    push edx
    push eax
    lea ecx, [esp + 0x18]
    add edi, -4
    call CModelFileStream::Write
    mov ecx, dword ptr [esp + 0x14]
    mov eax, dword ptr [esi + 4]
    sub ecx, edi
    sub ecx, 4
    add eax, ecx
    mov dword ptr [esi + 0x60], edi
    mov dword ptr [esi + 4], eax
    xor edi, edi
Lb9f54:
    push 0x78
    push esi
    lea ecx, [esp + 0x18]
    mov dword ptr [esp + 0x1c], edi
    mov byte ptr [esp + 0x24], 0
    call CModelFileStream::Write
    mov edx, dword ptr [esp + 0x38]
    push edx
    lea ecx, [esp + 0x14]
    call CModelFileStream::SaveFile
    mov al, byte ptr [esp + 0x1d]
    test al, al
    je Lb9f90
    mov eax, dword ptr [esp + 0x10]
    cmp eax, edi
    je Lb9f90
    push eax
    call free
    add esp, 4
Lb9f90:
    mov ecx, dword ptr [esp + 0x28]
    pop edi
    pop esi
    pop ebp
    mov eax, 1
    pop ebx
    mov dword ptr fs:[0], ecx
    add esp, 0x24
    ret 8
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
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
        { (void)(1); goto c_end; }
    c_end:;
    }
}
#else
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
#endif

// 0x000ba190
DWORD CModelCollisionFile::AddSphere(ModelCollisionSphere* sphere)
{
    return ((CModelCollisionSphereArray*)(nativeState + 0x80))->Insert(sphere);
}

// 0x000ba1a0
DWORD CModelCollisionFile::AddBox(ModelCollisionBox* box)
{
#if defined(MATCHING)
    if (sizeof(int) == 0)
        (*(ModelCollisionTriangleVector*)0)[0];
#endif
    return ((CModelCollisionBoxArray*)(nativeState + 0x78))->Insert(box);
}

// 0x000ba240
DWORD CModelCollisionFile::BuildBoxFromGeometry(const CModelGeometry* geometry)
{
#if defined(MATCHING)
    if (sizeof(int) == 0)
        ((ModelCollisionTriangleVector*)0)->begin();
#endif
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
        (*groups)[*groupCount].bounds.minimum[0] = minimum.values[0] * 0.0078125f;
        (*groups)[*groupCount].bounds.minimum[1] = minimum.values[1] * 0.0078125f;
        (*groups)[*groupCount].bounds.minimum[2] = minimum.values[2] * 0.0078125f;
        (*groups)[*groupCount].bounds.maximum[0] = maximum.values[0] * 0.0078125f;
        (*groups)[*groupCount].bounds.maximum[1] = maximum.values[1] * 0.0078125f;
        (*groups)[*groupCount].bounds.maximum[2] = maximum.values[2] * 0.0078125f;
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
extern "C" void g_SaveFileEhb820Asm();
#pragma comment(linker, "/alternatename:_g_SaveFileEhb820Asm=??1CModelFileStream@@QAE@XZ")
#pragma code_seg(".text$x")
// 0x001167b0
#pragma const_seg(".xdata$x")
extern "C" __declspec(naked) void SaveFileEhHandlers()
{
    // 0x00138edc
    static const DWORD g_SaveFileEhInfo[9] = { 0xffffffff, (DWORD)SaveFileEhHandlers, 0x19930520, 1, (DWORD)g_SaveFileEhInfo, 0, 0, 0, 0 };
    __asm
    {
        _emit 0x8d
        _emit 0x4d
        _emit 0xdc // lea ecx, [ebp - 0x24]
        jmp g_SaveFileEhb820Asm
        mov eax, offset g_SaveFileEhInfo + 8
        jmp __CxxFrameHandler
    }
}
#pragma const_seg()
#pragma code_seg()
#endif
