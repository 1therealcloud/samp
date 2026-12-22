#include "game/modelfile.h"

#include "game/custommodels.h"
#include "game/util.h"

#include <new>
#include <stdlib.h>
#include <string.h>

// 0x000b95d0
DWORD CModelCollisionFile::SetInitialHeaderSize()
{
    size = 0x74;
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
    CalculateGeometryBounds(geometry, minimum, maximum);
    memcpy(&radius, geometry->sphere + 3, 4);
    return 1;
}

// 0x000b9710
DWORD CModelCollisionFile::BuildGeometry(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, minimum, maximum);
    memcpy(&radius, geometry->sphere + 3, 4);
    if (geometry->hasVertices)
    {
        if (triangles)
        {
            free(triangles);
            triangles = 0;
        }
        triangles = (ModelCollisionTriangle*)calloc(geometry->triangleCount, 8);
        triangleCount = geometry->triangleCount;
        for (DWORD i = 0; i != (DWORD)geometry->triangleCount; ++i)
        {
            triangles[i].vertices[0] = ((WORD*)geometry->triangles)[i * 4 + 3];
            triangles[i].vertices[1] = ((WORD*)geometry->triangles)[i * 4];
            triangles[i].vertices[2] = ((WORD*)geometry->triangles)[i * 4 + 1];
            triangles[i].surface = 0;
            triangles[i].lighting = 255;
        }
        if (vertices)
        {
            free(vertices);
            vertices = 0;
        }
        vertices = (ModelCollisionVertex*)calloc(geometry->vertexCount, 6);
        vertexCount = geometry->vertexCount;
        for (DWORD i = 0; i != (DWORD)geometry->vertexCount; ++i)
        {
            vertices[i].values[0] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 0] * 128.0f);
            vertices[i].values[1] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 1] * 128.0f);
            vertices[i].values[2] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 2] * 128.0f);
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
    strncpy(name, modelName, 20);
    SetInitialHeaderSize();
    output.Write(&magic, 0x78);
    DWORD total = spheres.GetCount();
    if (total)
    {
        DWORD offset = output.GetPosition() - 4;
        sphereCount = (WORD)total;
        for (i = 0; i != total; ++i)
            if (spheres.Get(i))
                output.Write(spheres.Get(i), 20);
        size += output.GetPosition() - offset - 4;
        sphereOffset = offset;
    }
    total = boxes.GetCount();
    if (total)
    {
        DWORD offset = output.GetPosition() - 4;
        boxCount = (WORD)total;
        for (i = 0; i != total; ++i)
            if (boxes.Get(i))
                output.Write(boxes.Get(i), 28);
        size += output.GetPosition() - offset - 4;
        boxOffset = offset;
    }
    if (groupCount)
    {
        DWORD offset = output.GetPosition();
        flags |= 8;
        output.Write(groups, groupCount * 28);
        size += output.GetPosition() - offset;
        output.WriteDword(groupCount);
        size += 4;
    }
    if (triangleCount)
    {
        DWORD offset = output.GetPosition() - 4;
        faceCount = (WORD)triangleCount;
        output.Write(triangles, triangleCount * 8);
        size += output.GetPosition() - offset - 4;
        faceOffset = offset;
    }
    if (vertexCount)
    {
        DWORD offset = output.GetPosition() - 4;
        output.Write(vertices, vertexCount * 6);
        size += output.GetPosition() - offset - 4;
        vertexOffset = offset;
    }
    output.position = 0;
    output.ended = 0;
    output.Write(&magic, 0x78);
    output.SaveFile(filename);
    return 1;
}

// 0x000ba190
DWORD CModelCollisionFile::AddSphere(ModelCollisionSphere* sphere)
{
    return spheres.Insert(sphere);
}

// 0x000ba240
DWORD CModelCollisionFile::BuildBoxFromGeometry(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, minimum, maximum);
    memcpy(&radius, geometry->sphere + 3, 4);
    ModelCollisionBox* box = (ModelCollisionBox*)calloc(1, 28);
    memcpy(box->bounds.minimum, minimum, 12);
    memcpy(box->bounds.maximum, maximum, 12);
    box->data[3] = box->data[2] = 255;
    box->data[0] = 0;
    AddBox(box);
    return 1;
}

// 0x000ba1a0
DWORD CModelCollisionFile::AddBox(ModelCollisionBox* box)
{
    return boxes.Insert(box);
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
        file->groups[file->groupCount].first = (WORD)file->triangleCount;
        file->groups[file->groupCount].last = (WORD)(file->triangleCount + triangles.size() - 1);
        ModelCollisionVertex* vertices = file->vertices;
        ModelCollisionVertex minimum = vertices[triangles[0].vertices[0]];
        ModelCollisionVertex maximum = vertices[triangles[0].vertices[0]];
        for (DWORD i = 0; i < triangles.size(); i++)
        {
            file->triangles[file->triangleCount + i] = triangles[i];
            vertices = file->vertices;
            file->MinVertex(&minimum, &vertices[triangles[i].vertices[0]]);
            file->MinVertex(&minimum, &vertices[triangles[i].vertices[1]]);
            file->MinVertex(&minimum, &vertices[triangles[i].vertices[2]]);
            file->MaxVertex(&maximum, &vertices[triangles[i].vertices[0]]);
            file->MaxVertex(&maximum, &vertices[triangles[i].vertices[1]]);
            file->MaxVertex(&maximum, &vertices[triangles[i].vertices[2]]);
        }
        file->groups[file->groupCount].bounds.minimum[0] = minimum.values[0] * 0.0078125f;
        file->groups[file->groupCount].bounds.minimum[1] = minimum.values[1] * 0.0078125f;
        file->groups[file->groupCount].bounds.minimum[2] = minimum.values[2] * 0.0078125f;
        file->groups[file->groupCount].bounds.maximum[0] = maximum.values[0] * 0.0078125f;
        file->groups[file->groupCount].bounds.maximum[1] = maximum.values[1] * 0.0078125f;
        file->groups[file->groupCount].bounds.maximum[2] = maximum.values[2] * 0.0078125f;
        ++file->groupCount;
        file->triangleCount += triangles.size();
    }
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
    triangles.clear();
    if (left->triangles.size() > 80)
        left->Split(file);
    if (right->triangles.size() > 80)
        right->Split(file);
}

// 0x000baec0
DWORD CModelCollisionFile::BuildFaceGroups()
{
    CModelCollisionNode root;
    for (DWORD i = 0; i < triangleCount; ++i)
        root.triangles.push_back(triangles[i]);
    memcpy(&root.bounds.maximum, maximum, 12);
    memcpy(&root.bounds.minimum, minimum, 12);
    root.Split(this);
    DWORD count = 0;
    if (root.left)
    {
        root.left->CountLeaves(&count);
        root.right->CountLeaves(&count);
    }
    else if (root.triangles.size() > 0)
        count = 1;
    groups = (ModelCollisionFaceGroup*)calloc(count, 28);
    groupCount = 0;
    triangleCount = 0;
    root.WriteLeaves(this);
    return count;
}

