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

#if !defined(MATCHING)
// 0x0011c92c
const char g_skinTexturePathFormat[] = "%s%s";
// 0x0011f838
const char g_skinTextureLoaded[] = "LOADED texture: %s";
// 0x0011f84c
const char g_skinTextureFailed[] = "FAILED texture: %s";
// 0x0011f860
const char g_skinTextureDirectory[] = "C:\\Users\\New\\Desktop\\SAMP_037_Desktop\\Matite2014\\newskins\\ponz\\";
#else
#pragma comment(linker, "/alternatename:?g_skinTexturePathFormat@@3QBDB=??_C@_04HDOCAJNK@?$CFs?$CFs?$AA@")
extern const char g_skinTexturePathFormat[];
#endif

// 0x000b86b0
HRESULT __stdcall CSkinHierarchyAllocator::DestroyFrame(D3DXFRAME* frame)
{
    if (frame->Name)
    {
        ::operator delete[](frame->Name);
        frame->Name = 0;
    }
    ::operator delete(frame);
    return S_OK;
}

// 0x000b86e0
HRESULT __stdcall CSkinHierarchyAllocator::DestroyMeshContainer(D3DXMESHCONTAINER* base)
{
    SkinMeshContainer* container = (SkinMeshContainer*)base;
    if (container->Name)
    {
        ::operator delete[](container->Name);
        container->Name = 0;
    }
    if (container->materialStorage)
    {
        ::operator delete[](container->materialStorage);
        container->materialStorage = 0;
    }
    if (container->textures)
    {
        for (DWORD i = 0; i < container->NumMaterials; ++i)
            if (container->textures[i])
            {
                container->textures[i]->Release();
                container->textures[i] = 0;
            }
    }
    if (container->textures)
    {
        ::operator delete[](container->textures);
        container->textures = 0;
    }
    if (container->pAdjacency)
    {
        ::operator delete[](container->pAdjacency);
        container->pAdjacency = 0;
    }
    if (container->boneOffsets)
    {
        ::operator delete[](container->boneOffsets);
        container->boneOffsets = 0;
    }
    if (container->boneFrames)
    {
        ::operator delete[](container->boneFrames);
        container->boneFrames = 0;
    }
    if (container->unknown38)
    {
        ::operator delete[](container->unknown38);
        container->unknown38 = 0;
    }
    if (container->workingMesh)
    {
        container->workingMesh->Release();
        container->workingMesh = 0;
    }
    if (container->MeshData.pMesh)
    {
        container->MeshData.pMesh->Release();
        container->MeshData.pMesh = 0;
    }
    if (container->pSkinInfo)
    {
        container->pSkinInfo->Release();
        container->pSkinInfo = 0;
    }
    ::operator delete(container);
    return S_OK;
}

// 0x000b8800
HRESULT __stdcall CSkinHierarchyAllocator::CreateMeshContainer(LPCSTR name, const D3DXMESHDATA* mesh, const D3DXMATERIAL* materials, const D3DXEFFECTINSTANCE* effects,
                                                               DWORD materialCount, const DWORD* adjacency, ID3DXSkinInfo* skin, D3DXMESHCONTAINER** out)
{
    SkinMeshContainer* container = (SkinMeshContainer*)::operator new(sizeof(SkinMeshContainer));
    memset(container, 0, sizeof(SkinMeshContainer));
    char texturePath[1025];
    memset(texturePath, 0, sizeof(texturePath));
    *out = 0;
    if (name)
    {
        size_t length = strlen(name) + 1;
        container->Name = (char*)::operator new[](length);
        memcpy(container->Name, name, length);
    }
    else
        container->Name = 0;
    container->MeshData.Type = D3DXMESHTYPE_MESH;
    DWORD faceCount = mesh->pMesh->GetNumFaces();
    container->NumMaterials = materialCount;
    // left uninitialized, the supplied materials are not copied
    container->materialStorage = (D3DMATERIAL9*)::operator new[](materialCount * 68);
    container->pAdjacency = (DWORD*)::operator new[](faceCount * 3 * 4);
    memcpy(container->pAdjacency, adjacency, faceCount * 3 * 4);
    IDirect3DDevice9* device = 0;
    mesh->pMesh->GetDevice(&device);
    mesh->pMesh->CloneMeshFVF(0x220, mesh->pMesh->GetFVF(), device, &container->MeshData.pMesh);
    container->textures = (IDirect3DTexture9**)::operator new[](materialCount * 4);
    for (DWORD i = 0; i < materialCount; ++i)
    {
        container->textures[i] = 0;
        const char* texture = materials[i].pTextureFilename;
        if (texture && strlen(texture))
        {
            sprintf(texturePath, g_skinTexturePathFormat, "C:\\Users\\New\\Desktop\\SAMP_037_Desktop\\Matite2014\\newskins\\ponz\\", texture);
            HRESULT result = D3DXCreateTextureFromFileA(device, texturePath, &container->textures[i]);
            if (FAILED(result))
            {
                container->textures[i] = 0;
                if (g_pChat)
                    g_pChat->AddDebugMessage("FAILED texture: %s", materials[i].pTextureFilename);
            }
            else if (g_pChat)
                g_pChat->AddDebugMessage("LOADED texture: %s", materials[i].pTextureFilename);
        }
    }
    if (device)
    {
        device->Release();
        device = 0;
    }
    if (skin)
    {
        container->pSkinInfo = skin;
        skin->AddRef();
        DWORD bones = skin->GetNumBones();
        container->boneOffsets = new D3DXMATRIX[bones];
        container->boneFrames = new D3DXMATRIX*[bones];
        for (DWORD i = 0; i < bones; ++i)
            memcpy(container->boneOffsets + i, container->pSkinInfo->GetBoneOffsetMatrix(i), 64);
    }
    else
    {
        container->pSkinInfo = 0;
        container->boneOffsets = 0;
        container->workingMesh = 0;
        container->boneFrames = 0;
    }
    container->pMaterials = 0;
    container->pEffects = 0;
    *out = container;
    return S_OK;
}

// 0x000b8ad0
HRESULT __stdcall CSkinHierarchyAllocator::CreateFrame(LPCSTR name, D3DXFRAME** out)
{
    SkinFrame* frame = new SkinFrame;
    memset(frame, 0, sizeof(SkinFrame));
    *out = 0;
    if (name)
    {
        size_t length = strlen(name) + 1;
        frame->Name = (char*)::operator new[](length);
        memcpy(frame->Name, name, length);
    }
    else
        frame->Name = 0;
    frame->pFrameFirstChild = 0;
    frame->pFrameSibling = 0;
    frame->pMeshContainer = 0;
    D3DXMatrixIdentity(&frame->combined);
    D3DXMatrixIdentity(&frame->TransformationMatrix);
    *out = frame;
    return S_OK;
}
