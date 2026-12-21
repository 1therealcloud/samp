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

#if defined(MATCHING)
// 0x0015541c
DWORD g_unused15541C = 0xb7cd74;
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

#if defined(MATCHING)
// the original emits two unreferenced this getters in this object
struct SkinUnreferenced
{
    SkinUnreferenced* First();
    SkinUnreferenced* Second();
};

// 0x000b86b0
SkinUnreferenced* SkinUnreferenced::First()
{
    return this;
}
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

// 0x000b9340
CSkinHierarchyAllocator::CSkinHierarchyAllocator() {}

#if defined(MATCHING)
extern "C" void fn_75d0f219b4();
#pragma comment(linker, "/alternatename:_fn_75d0f219b4=??2@YAPAXI@Z")
extern "C" void fn_a1d09f8b32();
#pragma comment(linker, "/alternatename:_fn_a1d09f8b32=??_U@YAPAXI@Z")
// 0x000b8800
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) HRESULT __stdcall CSkinHierarchyAllocator::CreateMeshContainer(LPCSTR name, const D3DXMESHDATA* mesh, const D3DXMATERIAL* materials, const D3DXEFFECTINSTANCE* effects,
                                                               DWORD materialCount, const DWORD* adjacency, ID3DXSkinInfo* skin, D3DXMESHCONTAINER** out)
{
#if defined(MATCHING)
    static const char g_skinTextureLoaded[] = "LOADED texture: %s";
    static const char g_skinTextureFailed[] = "FAILED texture: %s";
    static const char g_skinTextureDirectory[] = "C:\\Users\\New\\Desktop\\SAMP_037_Desktop\\Matite2014\\newskins\\ponz\\";
#endif
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        and esp, 0xfffffff8
        sub esp, 0x41c
        push ebx
        push esi
        push edi
        push 0x40
        call fn_75d0f219b4
        mov ebx, eax
        xor eax, eax
        mov ecx, 0x10
        mov edi, ebx
        rep stosd
        mov ecx, 0x100
        lea edi, [esp + 0x24]
        rep stosd
        stosb
        mov edi, dword ptr [ebp + 0xc]
        mov eax, dword ptr [ebp + 0x28]
        add esp, 4
        test edi, edi
        mov dword ptr [eax], 0
        je Lb8874
        mov eax, edi
        lea edx, [eax + 1]
    Lb8847:
        mov cl, byte ptr [eax]
        inc eax
        test cl, cl
        jne Lb8847
        sub eax, edx
        lea esi, [eax + 1]
        push esi
        call fn_a1d09f8b32
        mov ecx, esi
        mov edx, ecx
        mov esi, edi
        shr ecx, 2
        mov dword ptr [ebx], eax
        mov edi, eax
        rep movsd
        mov ecx, edx
        add esp, 4
        and ecx, 3
        rep movsb
        jmp Lb887a
    Lb8874:
        mov dword ptr [ebx], 0
    Lb887a:
        mov eax, dword ptr [ebp + 0x10]
        mov dword ptr [ebx + 4], 1
        mov eax, dword ptr [eax + 4]
        mov ecx, dword ptr [eax]
        push eax
        call dword ptr [ecx + 0x10]
        mov esi, eax
        mov eax, dword ptr [ebp + 0x1c]
        mov dword ptr [ebx + 0x14], eax
        imul eax, eax, 0x44
        push eax
        call fn_a1d09f8b32
        lea esi, [esi + esi*2]
        shl esi, 2
        push esi
        mov dword ptr [ebx + 0x28], eax
        call fn_a1d09f8b32
        mov ecx, esi
        mov esi, dword ptr [ebp + 0x20]
        mov edx, ecx
        shr ecx, 2
        mov dword ptr [ebx + 0x18], eax
        mov edi, eax
        rep movsd
        mov ecx, edx
        and ecx, 3
        rep movsb
        mov esi, dword ptr [ebp + 0x10]
        mov eax, dword ptr [esi + 4]
        add esp, 8
        lea edx, [esp + 0x18]
        push edx
        mov dword ptr [esp + 0x1c], 0
        mov ecx, dword ptr [eax]
        push eax
        call dword ptr [ecx + 0x28]
        mov eax, dword ptr [esi + 4]
        mov ecx, eax
        mov edi, dword ptr [ecx]
        mov ecx, dword ptr [esp + 0x18]
        lea edx, [ebx + 8]
        push edx
        mov edx, dword ptr [eax]
        push ecx
        push eax
        call dword ptr [edx + 0x18]
        push eax
        mov eax, dword ptr [esi + 4]
        push 0x220
        push eax
        call dword ptr [edi + 0x2c]
        mov esi, dword ptr [ebp + 0x1c]
        lea ecx, [esi*4]
        push ecx
        call fn_a1d09f8b32
        mov dword ptr [ebx + 0x24], eax
        xor edi, edi
        xor eax, eax
        add esp, 4
        cmp esi, edi
        mov dword ptr [esp + 0x14], eax
        jbe Lb8a04
        mov edx, dword ptr [ebp + 0x14]
        add edx, 0x44
        mov dword ptr [esp + 0x10], edx
        jmp Lb8940
        _emit 0x8d
        _emit 0xa4
        _emit 0x24
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00 // lea esp, [esp]
        _emit 0x8d
        _emit 0x49
        _emit 0x00 // lea ecx, [ecx]
    Lb8940:
        mov ecx, dword ptr [esp + 0x10]
        lea edi, [eax*4]
        mov eax, dword ptr [ebx + 0x24]
        mov dword ptr [edi + eax], 0
        mov esi, dword ptr [ecx]
        test esi, esi
        je Lb89e3
        mov eax, esi
        lea edx, [eax + 1]
    Lb8964:
        mov cl, byte ptr [eax]
        inc eax
        test cl, cl
        jne Lb8964
        sub eax, edx
        mov dword ptr [esp + 0x1c], eax
        je Lb89e3
        push esi
        push offset g_skinTextureDirectory
        lea edx, [esp + 0x28]
        push offset g_skinTexturePathFormat
        push edx
        call sprintf
        mov eax, dword ptr [ebx + 0x24]
        mov edx, dword ptr [esp + 0x28]
        add esp, 0x10
        add eax, edi
        push eax
        lea ecx, [esp + 0x24]
        push ecx
        push edx
        call D3DXCreateTextureFromFileA
        test eax, eax
        jge Lb89c5
        mov eax, dword ptr [ebx + 0x24]
        mov dword ptr [edi + eax], 0
        mov eax, dword ptr [g_pChat]
        test eax, eax
        je Lb89e3
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [ecx]
        push edx
        push offset g_skinTextureFailed
        jmp Lb89da
    Lb89c5:
        mov eax, dword ptr [g_pChat]
        test eax, eax
        je Lb89e3
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [ecx]
        push edx
        push offset g_skinTextureLoaded
    Lb89da:
        push eax
        call CChat::AddDebugMessage
        add esp, 0xc
    Lb89e3:
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x10]
        mov ecx, dword ptr [ebp + 0x1c]
        inc eax
        add edx, 0x48
        cmp eax, ecx
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x10], edx
        jb Lb8940
        xor edi, edi
    Lb8a04:
        mov eax, dword ptr [esp + 0x18]
        cmp eax, edi
        je Lb8a16
        mov ecx, dword ptr [eax]
        push eax
        call dword ptr [ecx + 8]
        mov dword ptr [esp + 0x18], edi
    Lb8a16:
        mov esi, dword ptr [ebp + 0x24]
        cmp esi, edi
        je Lb8aa3
        mov dword ptr [ebx + 0x1c], esi
        mov edx, dword ptr [esi]
        push esi
        call dword ptr [edx + 4]
        mov eax, dword ptr [esi]
        push esi
        call dword ptr [eax + 0x24]
        mov esi, eax
        mov ecx, esi
        shl ecx, 6
        push ecx
        mov dword ptr [esp + 0x20], esi
        call fn_a1d09f8b32
        lea edx, [esi*4]
        push edx
        mov dword ptr [ebx + 0x30], eax
        call fn_a1d09f8b32
        add esp, 8
        cmp esi, edi
        mov dword ptr [ebx + 0x34], eax
        mov dword ptr [esp + 0x10], edi
        jbe Lb8aaf
        mov dword ptr [esp + 0x14], edi
    Lb8a63:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [ebx + 0x1c]
        mov ecx, dword ptr [eax]
        push edx
        push eax
        call dword ptr [ecx + 0x44]
        mov ecx, dword ptr [esp + 0x14]
        mov edi, dword ptr [ebx + 0x30]
        mov edx, dword ptr [esp + 0x14]
        add edi, ecx
        mov esi, eax
        mov eax, dword ptr [esp + 0x10]
        mov ecx, 0x10
        rep movsd
        mov ecx, dword ptr [esp + 0x1c]
        inc eax
        add edx, 0x40
        cmp eax, ecx
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x14], edx
        jb Lb8a63
        xor edi, edi
        jmp Lb8aaf
    Lb8aa3:
        mov dword ptr [ebx + 0x1c], edi
        mov dword ptr [ebx + 0x30], edi
        mov dword ptr [ebx + 0x2c], edi
        mov dword ptr [ebx + 0x34], edi
    Lb8aaf:
        mov eax, dword ptr [ebp + 0x28]
        mov dword ptr [ebx + 0xc], edi
        mov dword ptr [ebx + 0x10], edi
        pop edi
        mov dword ptr [eax], ebx
        pop esi
        xor eax, eax
        pop ebx
        mov esp, ebp
        pop ebp
        ret 0x24
    }
    // clang-format on
}
#else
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
#endif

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

#if defined(MATCHING)
// 0x000b8c20
SkinUnreferenced* SkinUnreferenced::Second()
{
    return this;
}
#endif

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
