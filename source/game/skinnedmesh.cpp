#include "game/skinnedmesh.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "main.h"

#include <new>
#include <stdio.h>
#include <string.h>
#if defined(MATCHING)
// asm takes these by address
#undef g_anglePeriod
extern const float g_anglePeriod;
#undef g_entityRadiansToDegrees
extern const float g_entityRadiansToDegrees;
#undef g_objectDegreesToRadians
extern const float g_objectDegreesToRadians;
#undef g_objectScaleLowerBound
extern const float g_objectScaleLowerBound;
#endif

// 0x000b8bc0
CSkinnedMesh::CSkinnedMesh(IDirect3DDevice9* inputDevice) : device(inputDevice)
{
    root = 0;
    boneMatrices = 0;
    center = D3DXVECTOR3(0, 0, 0);
    radius = 0;
    currentAnimation = 0xffffffff;
    animationCapacity = 0;
    maximumBones = 0;
    controller = 0;
    mesh = 0;
}

// 0x000b9340
inline CSkinHierarchyAllocator::CSkinHierarchyAllocator() {}

// 0x000b8c30
void CSkinnedMesh::SetupBonePointers(SkinFrame* frame, const D3DXMATRIX* parent)
{
    do
    {
        SkinMeshContainer* container = (SkinMeshContainer*)frame->pMeshContainer;
        if (container)
        {
            if (!mesh)
                mesh = container;
            if (container->pSkinInfo)
            {
                container->MeshData.pMesh->CloneMeshFVF(0x220, container->MeshData.pMesh->GetFVF(), device, &container->workingMesh);
                if (maximumBones < container->pSkinInfo->GetNumBones())
                    maximumBones = container->pSkinInfo->GetNumBones();
                for (DWORD i = 0; i < container->pSkinInfo->GetNumBones(); ++i)
                {
                    const char* name = container->pSkinInfo->GetBoneName(i);
                    D3DXFRAME* found = D3DXFrameFind(root, name);
                    container->boneFrames[i] = (D3DXMATRIX*)((DWORD)found + 0x50);
                }
            }
        }
        if (frame->pFrameSibling)
            SetupBonePointers((SkinFrame*)frame->pFrameSibling, parent);

        SkinFrame* child = (SkinFrame*)frame->pFrameFirstChild;
        if (!child)
            break;
        parent = &frame->combined;
        frame = child;
    }
    while (true);
}

// 0x000b8d10
void CSkinnedMesh::SetAnimation(DWORD index)
{
    if (index == currentAnimation || index >= animationCapacity)
        return;
    currentAnimation = index;
    ID3DXAnimationSet* set = 0;
    controller->GetAnimationSet(index, &set);
    controller->SetTrackAnimationSet(0, set);
    if (set)
        set->Release();
}

// 0x000b8d60
int CSkinnedMesh::Render(const CMatrix* matrix)
{
    SkinMeshContainer* container = mesh;
    if (!device)
        return 1;
    if (!container)
        return 2;
    DWORD oldRenderState = 0;
    GameRwInvokeEngineSlot24(30, (DWORD)&oldRenderState);
    ClientSetRenderState(6, 1);
    ClientSetRenderState(8, 1);
    ClientSetRenderState(7, 2);
    ClientSetRenderState(20, 0);
    float angle = (float)atan2(-matrix->up.x, matrix->up.y) * g_entityRadiansToDegrees;
    if (angle < g_objectScaleLowerBound)
        angle += g_anglePeriod;
    else if (angle >= g_anglePeriod)
        angle -= g_anglePeriod;
    // Degrees to radians, on a copy of the wrapped angle.
    float radians = angle;
    radians *= 0.01745329238474369f;
    D3DXMATRIX rotation, translation, product, world, oldWorld;
    D3DXMatrixIdentity(&rotation);
    D3DXMatrixRotationZ(&rotation, radians);
    D3DXMatrixIdentity(&translation);
    D3DXMatrixTranslation(&translation, matrix->position.x, matrix->position.y, matrix->position.z);
    D3DXMatrixIdentity(&world);
    D3DXMatrixMultiply(&product, &rotation, &translation);
    memcpy(&world, &product, 64);
    device->GetTransform(D3DTS_WORLD, &oldWorld);
    device->SetTransform(D3DTS_WORLD, &world);
    do
    {
        ID3DXMesh* draw = container->pSkinInfo ? container->workingMesh : container->MeshData.pMesh;
        for (DWORD i = 0; i < container->NumMaterials; ++i)
        {
            container->materialStorage[i].Ambient.r = 1.0f;
            container->materialStorage[i].Ambient.g = 1.0f;
            container->materialStorage[i].Ambient.b = 1.0f;
            container->materialStorage[i].Ambient.a = 1.0f;
            container->materialStorage[i].Diffuse.r = 1.0f;
            container->materialStorage[i].Diffuse.g = 1.0f;
            container->materialStorage[i].Diffuse.b = 1.0f;
            container->materialStorage[i].Diffuse.a = 1.0f;
            container->materialStorage[i].Emissive.r = 1.0f;
            container->materialStorage[i].Emissive.g = 1.0f;
            container->materialStorage[i].Emissive.b = 1.0f;
            container->materialStorage[i].Emissive.a = 1.0f;
            device->SetMaterial(container->materialStorage + i);
            device->SetTexture(0, container->textures[i]);
            draw->DrawSubset(i);
        }
        container = (SkinMeshContainer*)container->pNextMeshContainer;
    }
    while (container);
    device->SetTransform(D3DTS_WORLD, &oldWorld);
    ClientSetRenderState(30, oldRenderState);
    return 0;
}

// 0x000b9190
void CSkinnedMesh::DrawFrame(SkinFrame* frame)
{
    for (;;)
    {
        for (SkinMeshContainer* container = (SkinMeshContainer*)frame->pMeshContainer; container; container = (SkinMeshContainer*)container->pNextMeshContainer)
        {
            ID3DXMesh* draw = container->pSkinInfo ? container->workingMesh : container->MeshData.pMesh;
            for (DWORD i = 0; i < container->NumMaterials; ++i)
            {
                device->SetMaterial(container->materialStorage + i);
                device->SetTexture(0, container->textures[i]);
                draw->DrawSubset(i);
            }
        }
        if (frame->pFrameSibling)
            DrawFrame((SkinFrame*)frame->pFrameSibling);
        SkinFrame* child = (SkinFrame*)frame->pFrameFirstChild;
        if (!child)
            break;
        frame = child;
    }
}

// 0x000b9250
void CSkinnedMesh::NativeNoOp3Words(DWORD, DWORD, DWORD) {}

// 0x000b9260
void CSkinnedMesh::DumpBones()
{
    if (!root || !mesh || !mesh->pSkinInfo)
        return;
    SkinMeshContainer* container = mesh;
    DWORD count = container->pSkinInfo->GetNumBones();
    if (g_pChat)
        g_pChat->AddDebugMessage("Num bones: %u", count);
    for (DWORD i = 0; i < count; ++i)
        if (g_pChat)
        {
            const char* name = container->pSkinInfo->GetBoneName(i);
            g_pChat->AddDebugMessage("Bone(%u) name: %s", i, name);
        }
}

// 0x000b9350
int CSkinnedMesh::Load(const char* filename)
{
    CSkinHierarchyAllocator allocator;
    if (FAILED(D3DXLoadMeshHierarchyFromXA(filename, 0x220, device, &allocator, 0, (D3DXFRAME**)&root, &controller)))
        return 1;
    if (controller)
        animationCapacity = controller->GetMaxNumAnimationSets();
    if (root)
    {
        SetupBonePointers(root, 0);
        boneMatrices = new D3DXMATRIX[maximumBones];
        memset(boneMatrices, 0, maximumBones * 64);
        D3DXFrameCalculateBoundingSphere(root, &center, &radius);
    }
    return 0;
}

// 0x000b9450
void CSkinnedMesh::UpdateSkin(DWORD)
{
    if (!root)
        return;
    UpdateFrameMatrices(root, 0);
    SkinMeshContainer* container = mesh;
    if (!container || !container->pSkinInfo)
        return;
    DWORD count = container->pSkinInfo->GetNumBones();
    for (DWORD i = 0; i < count; ++i)
        D3DXMatrixMultiply(boneMatrices + i, container->boneOffsets + i, container->boneFrames[i]);
    void *source, *destination;
    container->MeshData.pMesh->LockVertexBuffer(0x10, &source);
    container->workingMesh->LockVertexBuffer(0, &destination);
    container->pSkinInfo->UpdateSkinnedMesh(boneMatrices, 0, source, destination);
    container->workingMesh->UnlockVertexBuffer();
    container->MeshData.pMesh->UnlockVertexBuffer();
}

// 0x000b92e0
void CSkinnedMesh::UpdateFrameMatrices(SkinFrame* frame, const D3DXMATRIX* parent)
{
    for (;;)
    {
        if (parent)
            D3DXMatrixMultiply(&frame->combined, &frame->TransformationMatrix, parent);
        else
            memcpy(&frame->combined, &frame->TransformationMatrix, 64);
        if (frame->pFrameSibling)
            UpdateFrameMatrices((SkinFrame*)frame->pFrameSibling, parent);
        SkinFrame* child = (SkinFrame*)frame->pFrameFirstChild;
        if (!child)
            break;
        parent = &frame->combined;
        frame = child;
    }
}

// 0x000b9510
CSkinnedMesh::~CSkinnedMesh()
{
    if (controller)
    {
        controller->Release();
        controller = 0;
    }
    if (root)
    {
        CSkinHierarchyAllocator allocator;
        D3DXFrameDestroy(root, &allocator);
        root = 0;
    }
    if (boneMatrices)
    {
        ::operator delete[](boneMatrices);
        boneMatrices = 0;
    }
    device = 0;
}
