#include "game/skinnedmesh.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "main.h"

#include <new>
#include <stdio.h>
#include <string.h>

// 0x0011f860
const char g_skinTextureDirectory[] = "C:\\Users\\New\\Desktop\\SAMP_037_Desktop\\Matite2014\\newskins\\ponz\\";
// 0x0011f84c
const char g_skinTextureFailed[] = "FAILED texture: %s";
// 0x0011f838
const char g_skinTextureLoaded[] = "LOADED texture: %s";
// 0x0011c92c
const char g_skinTexturePathFormat[] = "%s%s";
// 0x0011f8a4
const char g_skinBoneNameFormat[] = "Bone(%u) name: %s";
// 0x0011f8b8
const char g_skinBoneCountFormat[] = "Num bones: %u";

// 0x000b9340
CSkinHierarchyAllocator::CSkinHierarchyAllocator() {}

// 0x000b8ad0
HRESULT __stdcall CSkinHierarchyAllocator::CreateFrame(LPCSTR name, D3DXFRAME** out)
{
    SkinFrame* frame = (SkinFrame*)::operator new(sizeof(SkinFrame));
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

// 0x000b8800
HRESULT __stdcall CSkinHierarchyAllocator::CreateMeshContainer(LPCSTR name, const D3DXMESHDATA* mesh, const D3DXMATERIAL* materials, const D3DXEFFECTINSTANCE* effects,
                                                               DWORD materialCount, const DWORD* adjacency, ID3DXSkinInfo* skin, D3DXMESHCONTAINER** out)
{
    SkinMeshContainer* container = (SkinMeshContainer*)::operator new(sizeof(SkinMeshContainer));
    memset(container, 0, sizeof(SkinMeshContainer));
    char texturePath[1025] = {0};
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
    // This separate68-byte array is deliberately left uninitialized. Native does
    // not copy the supplied materials or set the base pMaterials/pEffects fields.
    container->materialStorage = (D3DMATERIAL9*)::operator new[](materialCount * 68);
    container->pAdjacency = (DWORD*)::operator new[](faceCount * 3 * 4);
    memcpy(container->pAdjacency, adjacency, faceCount * 3 * 4);
    IDirect3DDevice9* device = 0;
    mesh->pMesh->GetDevice(&device);
    // Native captures the clone slot before GetFVF, then reloads the mesh this.
    typedef HRESULT(WINAPI * CloneMeshFunction)(ID3DXMesh*, DWORD, DWORD, IDirect3DDevice9*, ID3DXMesh**);
    CloneMeshFunction clone = (CloneMeshFunction)(*(void***)mesh->pMesh)[11];
    IDirect3DDevice9* cloneDevice = device;
    DWORD fvf = mesh->pMesh->GetFVF();
    clone(mesh->pMesh, 0x220, fvf, cloneDevice, &container->MeshData.pMesh);
    container->textures = (IDirect3DTexture9**)::operator new[](materialCount * 4);
    for (DWORD i = 0; i < materialCount; ++i)
    {
        container->textures[i] = 0;
        const char* texture = materials[i].pTextureFilename;
        if (texture && strlen(texture))
        {
            sprintf(texturePath, g_skinTexturePathFormat, g_skinTextureDirectory, texture);
            HRESULT result = D3DXCreateTextureFromFileA(device, texturePath, &container->textures[i]);
            if (FAILED(result))
            {
                container->textures[i] = 0;
                if (g_pChat)
                    g_pChat->AddDebugMessage(g_skinTextureFailed, materials[i].pTextureFilename);
            }
            else if (g_pChat)
                g_pChat->AddDebugMessage(g_skinTextureLoaded, materials[i].pTextureFilename);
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
        container->boneOffsets = (D3DXMATRIX*)::operator new[](bones * 64);
        container->boneFrames = (D3DXMATRIX**)::operator new[](bones * 4);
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

// 0x000b8bc0
CSkinnedMesh::CSkinnedMesh(IDirect3DDevice9* inputDevice)
{
    device = inputDevice;
    center = D3DXVECTOR3(0, 0, 0);
    root = 0;
    boneMatrices = 0;
    radius = 0;
    currentAnimation = 0xffffffff;
    animationCapacity = 0;
    maximumBones = 0;
    controller = 0;
    mesh = 0;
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
        g_pChat->AddDebugMessage(g_skinBoneCountFormat, count);
    for (DWORD i = 0; i < count; ++i)
        if (g_pChat)
        {
            const char* name = container->pSkinInfo->GetBoneName(i);
            g_pChat->AddDebugMessage(g_skinBoneNameFormat, i, name);
        }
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

#if defined(MATCHING)
// 0x000b8d60
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) int CSkinnedMesh::Render(const CMatrix* matrix)
{
    // clang-format off
    __asm {
        sub esp, 0x14c
        push ebx
        push ebp
        mov ebp, ecx
        mov eax, dword ptr [ebp + 4]
        test eax, eax
        mov ebx, dword ptr [ebp + 8]
        mov dword ptr [esp + 8], ebp
        jne Lb8d88
        pop ebp
        mov eax, 1
        pop ebx
        add esp, 0x14c
        ret 4
    Lb8d88:
        test ebx, ebx
        jne Lb8d9c
        pop ebp
        mov eax, 2
        pop ebx
        add esp, 0x14c
        ret 4
    Lb8d9c:
        push esi
        push edi
        lea eax, [esp + 0x18]
        push eax
        push 0x1e
        mov dword ptr [esp + 0x20], 0
        call GameRwInvokeEngineSlot24
        push 1
        push 6
        call ClientSetRenderState
        push 1
        push 8
        call ClientSetRenderState
        push 2
        push 7
        call ClientSetRenderState
        push 0
        push 0x14
        call ClientSetRenderState
        mov esi, dword ptr [esp + 0x188]
        fld dword ptr [esi + 0x10]
        add esp, 0x28
        fchs
        fld dword ptr [esi + 0x14]
        fpatan
        fmul dword ptr [g_entityRadiansToDegrees]
        fcom dword ptr [g_objectScaleLowerBound]
        fnstsw ax
        test ah, 5
        jp Lb8e05
        fadd dword ptr [g_anglePeriod]
        jmp Lb8e18
    Lb8e05:
        fcom dword ptr [g_anglePeriod]
        fnstsw ax
        test ah, 1
        jne Lb8e18
        fsub dword ptr [g_anglePeriod]
    Lb8e18:
        fmul dword ptr [g_objectDegreesToRadians]
        push ecx
        lea ecx, [esp + 0xa0]
        mov dword ptr [esp + 0xd8], 0
        fstp dword ptr [esp]
        push ecx
        mov dword ptr [esp + 0xd8], 0
        mov dword ptr [esp + 0xd4], 0
        mov dword ptr [esp + 0xd0], 0
        mov dword ptr [esp + 0xc8], 0
        mov dword ptr [esp + 0xc4], 0
        mov dword ptr [esp + 0xc0], 0
        mov dword ptr [esp + 0xbc], 0
        mov dword ptr [esp + 0xb4], 0
        mov dword ptr [esp + 0xb0], 0
        mov dword ptr [esp + 0xac], 0
        mov dword ptr [esp + 0xa8], 0
        mov dword ptr [esp + 0xe0], 0x3f800000
        mov dword ptr [esp + 0xcc], 0x3f800000
        mov dword ptr [esp + 0xb8], 0x3f800000
        mov dword ptr [esp + 0xa4], 0x3f800000
        call D3DXMatrixRotationZ
        mov edx, dword ptr [esi + 0x38]
        mov eax, dword ptr [esi + 0x34]
        mov ecx, dword ptr [esi + 0x30]
        push edx
        push eax
        push ecx
        lea edx, [esp + 0x28]
        push edx
        mov dword ptr [esp + 0x64], 0
        mov dword ptr [esp + 0x60], 0
        mov dword ptr [esp + 0x5c], 0
        mov dword ptr [esp + 0x58], 0
        mov dword ptr [esp + 0x50], 0
        mov dword ptr [esp + 0x4c], 0
        mov dword ptr [esp + 0x48], 0
        mov dword ptr [esp + 0x44], 0
        mov dword ptr [esp + 0x3c], 0
        mov dword ptr [esp + 0x38], 0
        mov dword ptr [esp + 0x34], 0
        mov dword ptr [esp + 0x30], 0
        mov dword ptr [esp + 0x68], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3f800000
        mov dword ptr [esp + 0x2c], 0x3f800000
        call D3DXMatrixTranslation
        lea eax, [esp + 0x1c]
        push eax
        lea ecx, [esp + 0xa0]
        push ecx
        lea edx, [esp + 0xe4]
        push edx
        mov dword ptr [esp + 0xa0], 0
        mov dword ptr [esp + 0x9c], 0
        mov dword ptr [esp + 0x98], 0
        mov dword ptr [esp + 0x94], 0
        mov dword ptr [esp + 0x8c], 0
        mov dword ptr [esp + 0x88], 0
        mov dword ptr [esp + 0x84], 0
        mov dword ptr [esp + 0x80], 0
        mov dword ptr [esp + 0x78], 0
        mov dword ptr [esp + 0x74], 0
        mov dword ptr [esp + 0x70], 0
        mov dword ptr [esp + 0x6c], 0
        mov dword ptr [esp + 0xa4], 0x3f800000
        mov dword ptr [esp + 0x90], 0x3f800000
        mov dword ptr [esp + 0x7c], 0x3f800000
        mov dword ptr [esp + 0x68], 0x3f800000
        call D3DXMatrixMultiply
        mov eax, dword ptr [ebp + 4]
        lea edx, [esp + 0x11c]
        push edx
        mov ecx, 0x10
        lea esi, [esp + 0xe0]
        lea edi, [esp + 0x60]
        push 0x100
        rep movsd
        mov ecx, dword ptr [eax]
        push eax
        call dword ptr [ecx + 0xb4]
        mov ebp, dword ptr [ebp + 4]
        mov eax, dword ptr [ebp]
        lea ecx, [esp + 0x5c]
        push ecx
        push 0x100
        push ebp
        call dword ptr [eax + 0xb0]
        mov edi, 0x3f800000
    Lb9074:
        mov eax, dword ptr [ebx + 0x1c]
        test eax, eax
        je Lb9084
        mov edx, dword ptr [ebx + 0x2c]
        mov dword ptr [esp + 0x14], edx
        jmp Lb908b
    Lb9084:
        mov eax, dword ptr [ebx + 8]
        mov dword ptr [esp + 0x14], eax
    Lb908b:
        mov eax, dword ptr [ebx + 0x14]
        xor ebp, ebp
        test eax, eax
        jbe Lb913c
        xor esi, esi
        _emit 0x8d
        _emit 0x9b
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00 // lea ebx, [ebx]
    Lb90a0:
        mov ecx, dword ptr [ebx + 0x28]
        mov dword ptr [esi + ecx + 0x10], edi
        mov edx, dword ptr [ebx + 0x28]
        mov dword ptr [esi + edx + 0x14], edi
        mov eax, dword ptr [ebx + 0x28]
        mov dword ptr [esi + eax + 0x18], edi
        mov ecx, dword ptr [ebx + 0x28]
        mov dword ptr [esi + ecx + 0x1c], edi
        mov edx, dword ptr [ebx + 0x28]
        mov dword ptr [esi + edx], edi
        mov eax, dword ptr [ebx + 0x28]
        mov dword ptr [esi + eax + 4], edi
        mov ecx, dword ptr [ebx + 0x28]
        mov dword ptr [esi + ecx + 8], edi
        mov edx, dword ptr [ebx + 0x28]
        mov dword ptr [esi + edx + 0xc], edi
        mov eax, dword ptr [ebx + 0x28]
        mov dword ptr [esi + eax + 0x30], edi
        mov ecx, dword ptr [ebx + 0x28]
        mov dword ptr [esi + ecx + 0x34], edi
        mov edx, dword ptr [ebx + 0x28]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [esi + edx + 0x38], edi
        mov eax, dword ptr [ebx + 0x28]
        mov dword ptr [esi + eax + 0x3c], edi
        mov eax, dword ptr [ecx + 4]
        mov ecx, dword ptr [ebx + 0x28]
        mov edx, dword ptr [eax]
        add ecx, esi
        push ecx
        push eax
        call dword ptr [edx + 0xc4]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + 4]
        mov edx, dword ptr [ebx + 0x24]
        mov edx, dword ptr [edx + ebp*4]
        mov ecx, dword ptr [eax]
        push edx
        push 0
        push eax
        call dword ptr [ecx + 0x104]
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax]
        push ebp
        push eax
        call dword ptr [ecx + 0xc]
        mov eax, dword ptr [ebx + 0x14]
        inc ebp
        add esi, 0x44
        cmp ebp, eax
        jb Lb90a0
    Lb913c:
        mov ebx, dword ptr [ebx + 0x20]
        test ebx, ebx
        jne Lb9074
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + 4]
        mov ecx, dword ptr [eax]
        lea edx, [esp + 0x11c]
        push edx
        push 0x100
        push eax
        call dword ptr [ecx + 0xb0]
        mov eax, dword ptr [esp + 0x18]
        push eax
        push 0x1e
        call ClientSetRenderState
        add esp, 8
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x14c
        ret 4
    }
    // clang-format on
}
#else
// 0x000b8d60
int CSkinnedMesh::Render(const CMatrix* matrix)
{
    if (!device)
        return 1;
    SkinMeshContainer* container = mesh;
    if (!container)
        return 2;
    DWORD oldRenderState = 0;
    GameRwInvokeEngineSlot24(30, (DWORD)&oldRenderState);
    ClientSetRenderState(6, 1);
    ClientSetRenderState(8, 1);
    ClientSetRenderState(7, 2);
    ClientSetRenderState(20, 0);
    float angle;
    // clang-format off
    __asm {
        mov ecx,matrix
        fld dword ptr [ecx+0x10]
        fchs
        fld dword ptr [ecx+0x14]
        fpatan
        fmul dword ptr g_entityRadiansToDegrees
        fcom dword ptr g_objectScaleLowerBound
        fnstsw ax
        test ah,5
        jp skin_render_check_upper
        fadd dword ptr g_anglePeriod
        jmp skin_render_angle_done
    skin_render_check_upper:
        fcom dword ptr g_anglePeriod
        fnstsw ax
        test ah,1
        jne skin_render_angle_done
        fsub dword ptr g_anglePeriod
    skin_render_angle_done:
        fmul dword ptr g_objectDegreesToRadians
        fstp angle
    }
    // clang-format on
    D3DXMATRIX rotation, translation, product, world, oldWorld;
    D3DXMatrixIdentity(&rotation);
    D3DXMatrixRotationZ(&rotation, angle);
    D3DXMatrixIdentity(&translation);
    D3DXMatrixTranslation(&translation, matrix->position.x, matrix->position.y, matrix->position.z);
    D3DXMatrixIdentity(&product);
    D3DXMatrixMultiply(&product, &rotation, &translation);
    memcpy(&world, &product, 64);
    device->GetTransform(D3DTS_WORLD, &oldWorld);
    device->SetTransform(D3DTS_WORLD, &world);
    do
    {
        ID3DXMesh* draw = container->pSkinInfo ? container->workingMesh : container->MeshData.pMesh;
        for (DWORD i = 0; i < container->NumMaterials; ++i)
        {
            D3DMATERIAL9* material = container->materialStorage + i;
            material->Ambient.r = 1.0f;
            material->Ambient.g = 1.0f;
            material->Ambient.b = 1.0f;
            material->Ambient.a = 1.0f;
            material->Diffuse.r = 1.0f;
            material->Diffuse.g = 1.0f;
            material->Diffuse.b = 1.0f;
            material->Diffuse.a = 1.0f;
            material->Emissive.r = 1.0f;
            material->Emissive.g = 1.0f;
            material->Emissive.b = 1.0f;
            material->Emissive.a = 1.0f;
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
#endif
