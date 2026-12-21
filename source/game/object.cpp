#include "main.h"
#include "game/object.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/camera.h"
#include "game/custommodels.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/scripting.h"
#include "game/textdraw.h"
#include "game/util.h"
#include "gui/gui.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/objectpool.h"
#include "net/playerpool.h"
#include "net/vehiclepool.h"

#include <GetTime.h>

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <static_assert.h>

// Only the observed RenderWare prefixes used by these callbacks are described.
enum ObjectRwObservedFlags
{
    ObjectRwAtomicType = 1,
    ObjectRwGeometryPrelit = 0x08,
    ObjectRwGeometryModulateMaterialColor = 0x40
};
struct ObjectRwObjectPrefix
{
    BYTE type, subType, flags, privateFlags;
    void* parent;
};
STATIC_ASSERT(sizeof(ObjectRwObjectPrefix) == 8);
STATIC_ASSERT(offsetof(ObjectRwObjectPrefix, parent) == 4);
struct ObjectRwTexturePrefix
{
    void* raster;
    BYTE unknown04[0x4c];
    // Whole raw filtering/addressing word; native increments all32 bits.
    DWORD filterAddressing;
};
STATIC_ASSERT(offsetof(ObjectRwTexturePrefix, raster) == 0);
STATIC_ASSERT(offsetof(ObjectRwTexturePrefix, filterAddressing) == 0x50);
struct ObjectRwColor
{
    BYTE red, green, blue, alpha;
};
struct ObjectRwSurface
{
    float ambient, specular, diffuse;
};
struct ObjectRwMaterialPrefix
{
    void* texture;
    ObjectRwColor color;
    void* pipeline;
    ObjectRwSurface surface;
};
struct ObjectRwMaterialListPrefix
{
    ObjectRwMaterialPrefix** materials;
    int count;
};
struct ObjectRwGeometryPrefix
{
    BYTE unknown00[8];
    unsigned int flags; // RenderWare RwUInt32.
    BYTE unknown0c[20];
    ObjectRwMaterialListPrefix materialList;
};
struct ObjectRwAtomicPrefix
{
    ObjectRwObjectPrefix object;
    BYTE unknown08[0x10];
    ObjectRwGeometryPrefix* geometry;
};
STATIC_ASSERT(sizeof(ObjectRwColor) == 4);
STATIC_ASSERT(sizeof(ObjectRwSurface) == 12);
STATIC_ASSERT(offsetof(ObjectRwMaterialPrefix, texture) == 0);
STATIC_ASSERT(offsetof(ObjectRwMaterialPrefix, color) == 4);
STATIC_ASSERT(offsetof(ObjectRwMaterialPrefix, surface.ambient) == 0xc && offsetof(ObjectRwMaterialPrefix, surface.specular) == 0x10 &&
              offsetof(ObjectRwMaterialPrefix, surface.diffuse) == 0x14);
STATIC_ASSERT(offsetof(ObjectRwGeometryPrefix, flags) == 8 && offsetof(ObjectRwGeometryPrefix, materialList.materials) == 0x20 &&
              offsetof(ObjectRwGeometryPrefix, materialList.count) == 0x24);
STATIC_ASSERT(offsetof(ObjectRwAtomicPrefix, geometry) == 0x18);

// 0x0011ede8
extern const Scripting::OpcodeInfo g_objectCreateCommand = {0x107, "ifffv"};
// 0x0011edfc
const Scripting::OpcodeInfo g_objectSetRotationCommand = {0x453, "ifff"};
// 0x0011ee10
extern const Scripting::OpcodeInfo g_objectAttachVehicleCommand = {0x681, "iiffffff"};
// 0x0011ee24
extern const Scripting::OpcodeInfo g_objectIsAttachedCommand = {0x685, "i"};
// 0x0011ee38
extern const Scripting::OpcodeInfo g_objectAttachObjectCommand = {0x69a, "iiffffff"};
// 0x0011ee4c
extern const Scripting::OpcodeInfo g_objectDestroyCommand = {0x108, "i"};
#if !defined(MATCHING)
// 0x0011e648
extern const float g_objectDegreesToRadians = 0.01745329238474369f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectDegreesToRadians@@3MB=__real@3c8efa35")
#define g_objectDegreesToRadians 0.01745329238474369f
#endif
#if !defined(MATCHING)
extern const float g_objectStreamingNearDistance;
#else
#define g_objectStreamingNearDistance 300.0f
#endif
#if !defined(MATCHING)
#if !defined(MATCHING)
// 0x00117878
extern const float g_objectStreamingVehicleMargin = 30.0f;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectStreamingVehicleMargin@@3MB=__real@41f00000")
#define g_objectStreamingVehicleMargin (30.0f)
#endif
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_objectStreamingVehicleMargin@@3MB=__real@41f00000")
#define g_objectStreamingVehicleMargin (30.0f)
#endif
#if !defined(MATCHING)
extern const float g_objectTurnVelocityScale;
#else
#define g_objectTurnVelocityScale 0.01f
#endif
// 0x00154698
DWORD g_commandObjectLighting = 1;
// 0x001e0450
CMatrix g_objectAttachmentMatrix = {0};
// 0x001e0490
BOOL g_deviceMaterialOverrideEnabled = 0;
// 0x001e0494
BYTE* g_deviceMaterialOverrides = 0;
// 0x001e0498
void* g_objectSharedMaterialTexture = 0;
// 0x001e049c
CVector g_objectAttachmentZeroSpeed = {0, 0, 0};
// 0x001e04a8
BYTE g_objectRenderFlag = 0;

// 0x000a79a0
void CObject::Add()
{
    // GTA SA virtual address: excluded backend vtable 0x00863c40.
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40)
        GameWorldAdd(m_pGameEntity);
}

// 0x000a79c0
BOOL CObject::IsAdded()
{
    // GTA SA virtual address: excluded backend vtable 0x00863c40.
    return m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40 && *(DWORD*)((BYTE*)m_pGameEntity + 0x18) && backendCreationMarker ? TRUE : FALSE;
}

// 0x000a79f0
void CObject::Remove()
{
    // GTA SA virtual address: excluded backend vtable 0x00863c40.
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40)
        GameWorldRemove(m_pGameEntity);
}
// 0x000a7a10
void CObject::UpdateAttachedObjectRotation()
{
    if (attachedObject == 0xffff || attachmentRotationSync)
        return;
    GetMatrix(&g_objectAttachmentMatrix);
    g_objectAttachmentMatrix.right = baseMatrix.right;
    g_objectAttachmentMatrix.up = baseMatrix.up;
    g_objectAttachmentMatrix.at = baseMatrix.at;
    GameRotateRwMatrixOnAxis(&g_objectAttachmentMatrix, 0, attachmentRotation.x);
    GameRotateRwMatrixOnAxis(&g_objectAttachmentMatrix, 1, attachmentRotation.y);
    GameRotateRwMatrixOnAxis(&g_objectAttachmentMatrix, 2, attachmentRotation.z);
    SetMatrix(g_objectAttachmentMatrix);
    SetTurnSpeed(g_objectAttachmentZeroSpeed);
    SetSpeed(g_objectAttachmentZeroSpeed);
}

// 0x000a7b40
bool CObject::IsTimeVisible()
{
    BYTE hour = 0, minute = 0;
    if (timeVisibilityEnabled)
    {
        if (g_pGame)
            g_pGame->GetWorldTime(&hour, &minute);
        if (visibilityEndHour > visibilityStartHour)
        {
            if (hour >= visibilityStartHour && hour < visibilityEndHour)
                return true;
        }
        else if (visibilityEndHour < visibilityStartHour)
        {
            if (hour >= visibilityStartHour || hour < visibilityEndHour)
                return true;
        }
    }
    return false;
}

// Keep differences/products in x87 registers through sqrt, returning ST0.
// 0x000a7bb0
float CObject::GetDistanceToTarget(const CMatrix* matrix)
{
    float z = matrix->position.z - targetMatrix.position.z;
    float y = matrix->position.y - targetMatrix.position.y;
    float x = matrix->position.x - targetMatrix.position.x;
    return (float)sqrt(x * x + y * y + z * z);
}

// 0x000a7bf0
float CObject::GetAngleDifference(float from, float to)
{
    to = GameNormalizeAngle(to);
    to -= from;
    return GameNormalizeAngle(to);
}

// 0x000a7c20
void CObject::Stop()
{
    CVector zero = {0, 0, 0};
    SetSpeed(zero);
    SetTurnSpeed(zero);
    motionFlags &= 0xfe;
}

// 0x000a7c90
void CObject::SetRotation(const CVector* rotation)
{
    if (m_pGameEntity && GamePoolObjectGetAt(m_nHandle))
    {
        Scripting::ProcessCommand(&g_objectSetRotationCommand, m_nHandle, (double)rotation->x, (double)rotation->y, (double)rotation->z);
        memcpy(&eulerRotation.x, &rotation->x, 4);
        memcpy(&eulerRotation.y, &rotation->y, 4);
        memcpy(&eulerRotation.z, &rotation->z, 4);
    }
}

// 0x000a7d00
void CObject::SetAttachedVehicle(WORD id, const CVector* offset, const CVector* rotation)
{
    if (id == 0xffff)
    {
        attachedVehicle = id;
        for (int i = 0; i < 6; ++i)
            ((DWORD*)&attachmentOffset)[i] = 0;
        return;
    }
    attachedVehicle = id;
    for (int i = 0; i < 3; ++i)
        ((DWORD*)&attachmentOffset)[i] = *(const DWORD*)((const BYTE*)offset + i * 4);
    for (int i = 0; i < 3; ++i)
        ((DWORD*)&attachmentRotation)[i] = *(const DWORD*)((const BYTE*)rotation + i * 4);
}

// 0x000a7d90
void CObject::SetAttachedObject(WORD id, const CVector* offset, const CVector* rotation, BYTE flag)
{
    if (id == 0xffff)
    {
        attachedObject = id;
        for (int i = 0; i < 5; ++i)
            ((DWORD*)&attachmentOffset)[i] = 0;
        attachmentRotationSync = 1;
        *(DWORD*)&attachmentRotation.z = 0;
        return;
    }
    attachedObject = id;
    for (int i = 0; i < 3; ++i)
        ((DWORD*)&attachmentOffset)[i] = *(const DWORD*)((const BYTE*)offset + i * 4);
    for (int i = 0; i < 2; ++i)
        ((DWORD*)&attachmentRotation)[i] = *(const DWORD*)((const BYTE*)rotation + i * 4);
    DWORD last = *(const DWORD*)((const BYTE*)rotation + 8);
    attachmentRotationSync = flag;
    *(DWORD*)&attachmentRotation.z = last;
}

// 0x000a7e30
void CObject::AttachToVehicle(CVehicle* vehicle)
{
    if (!Scripting::ProcessCommand(&g_objectIsAttachedCommand, m_nHandle))
    {
        Scripting::ProcessCommand(&g_objectAttachVehicleCommand, m_nHandle, ((CEntity*)vehicle)->m_nHandle, (double)attachmentOffset.x, (double)attachmentOffset.y,
                                  (double)attachmentOffset.z, (double)attachmentRotation.x, (double)attachmentRotation.y, (double)attachmentRotation.z);
    }
}

// 0x000a7eb0
void CObject::AttachToObject(CObject* object)
{
    if (!Scripting::ProcessCommand(&g_objectIsAttachedCommand, m_nHandle))
    {
        Scripting::ProcessCommand(&g_objectAttachObjectCommand, m_nHandle, object->m_nHandle, (double)attachmentOffset.x, (double)attachmentOffset.y, (double)attachmentOffset.z,
                                  (double)attachmentRotation.x, (double)attachmentRotation.y, (double)attachmentRotation.z);
    }
}

// 0x000a7f30
void CObject::AttachToBackend(void* target, const CVector* offset, const CVector* rotation)
{
    DWORD entity = (DWORD)m_pGameEntity;
    DWORD other = (DWORD)target;
    if (!entity || !other)
        return;
    float rx = rotation->x * g_objectDegreesToRadians;
    float ry = rotation->y * g_objectDegreesToRadians;
    float rz = rotation->z * g_objectDegreesToRadians;
    float x = offset->x, y = offset->y, z = offset->z;
    // GTA SA virtual address54D570: ECX receiver, seven callee-popped words.
    // clang-format off
    __asm {
        push rz
        push ry
        push rx
        push z
        push y
        push x
        push other
        mov ecx,entity
        mov edx,0x54d570
        call edx
    }
    // clang-format on
}

// Keep the native x87 trigonometry and float spill boundaries. Only the nine
// rotation coefficients are written; matrix padding and position are untouched.
// 0x000a7fb0
void CObject::Rotate(float x, float y, float z)
{
    eulerRotation.x = x;
    eulerRotation.y = y;
    eulerRotation.z = z;
    x *= g_objectDegreesToRadians;
    y *= g_objectDegreesToRadians;
    z *= g_objectDegreesToRadians;
    float cx = (float)cos(x), sx = (float)sin(x);
    float cy = (float)cos(y), sy = (float)sin(y);
    float cz = (float)cos(z), sz = (float)sin(z);
    float sxsz = sx * sz, sxcz = sx * cz;
    targetMatrix.right.x = cz * cy - sxsz * sy;
    targetMatrix.right.y = sxcz * sy + sz * cy;
    targetMatrix.right.z = -sy * cx;
    targetMatrix.up.x = -sz * cx;
    targetMatrix.up.y = cz * cx;
    targetMatrix.up.z = sx;
    targetMatrix.at.x = sxsz * cy + cz * sy;
    targetMatrix.at.y = sz * sy - sxcz * cy;
    targetMatrix.at.z = cy * cx;
}

// 0x000a80b0
BOOL CObject::IsMoving()
{
    WORD object = attachedObject;
    if (object != 0xffff)
    {
        if (g_pNetGame)
        {
            CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
            BYTE* pool = (BYTE*)pools->objects;
            // The original also accepts object ID 2100.
            if (pool && object <= 2100 && *(DWORD*)(pool + 4 + object * 4))
            {
                CObject* attached = *(CObject**)(pool + 0x20d4 + object * 4);
                if (attached && (attached->motionFlags & 1))
                    return TRUE;
            }
        }
        return FALSE;
    }
    if (attachedVehicle != 0xffff)
        return TRUE;
    if (motionFlags & 1)
        return TRUE;
    return FALSE;
}

#if defined(MATCHING)
// 0x000a8120
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CObject::SetMaterial(int model, int index, const char* dictionary, const char* texture, DWORD color)
{
    static const char str_e71a3f46a4[] = "blanktex";
    // clang-format off
    __asm {
        push ebx
        mov ebx, dword ptr [esp + 0xc]
        cmp ebx, 0x10
        push ebp
        mov ebp, ecx
        jg La8291
        push esi
        mov esi, dword ptr [esp + 0x10]
        push edi
        xor edi, edi
        cmp esi, edi
        jle La814b
        push esi
        call GameModelQueryB4170
        test eax, eax
        je La828f
    La814b:
        mov eax, dword ptr [ebp + ebx*4 + 0x217]
        cmp eax, edi
        je La8178
        push eax
        call GameDestroyTextDrawTexture
        mov eax, dword ptr [ebp + ebx*4 + 0x110b]
        add esp, 4
        cmp eax, edi
        mov dword ptr [ebp + ebx*4 + 0x217], edi
        je La8178
        mov dword ptr [ebp + ebx*4 + 0x110b], edi
    La8178:
        cmp esi, edi
        jle La8238
        mov ecx, dword ptr [g_pGame]
        push esi
        call CGame::IsModelAvailable
        test eax, eax
        jne La81e1
        mov ecx, dword ptr [g_pGame]
        push 2
        push esi
        call CGame::RequestModel
        mov ecx, dword ptr [g_pGame]
        call CGame::LoadRequestedModels
        mov ecx, dword ptr [g_pGame]
        push esi
        call CGame::IsModelAvailable
        test eax, eax
        jne La81e1
        mov ebx, dword ptr [Sleep]
        nop
    La81c0:
        inc edi
        cmp edi, 0xfa
        jg La8225
        push 2
        call ebx
        mov ecx, dword ptr [g_pGame]
        push esi
        call CGame::IsModelAvailable
        test eax, eax
        je La81c0
        mov ebx, dword ptr [esp + 0x18]
    La81e1:
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        call GameLoadDictionaryTexture
        add esp, 8
        mov dword ptr [ebp + ebx*4 + 0x217], eax
    La81fa:
        push esi
        call GameGetModelReferenceCount
        test ax, ax
        jne La8272
        mov ecx, dword ptr [g_pGame]
        push esi
        call CGame::IsModelAvailable
        test eax, eax
        je La8272
        mov ecx, dword ptr [g_pGame]
        push 0
        push esi
        call CGame::ReleaseModel
        jmp La8272
    La8225:
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [ebp + edx*4 + 0x217], 0
        mov ebx, edx
        jmp La81fa
    La8238:
        jne La8272
        mov eax, dword ptr [g_objectSharedMaterialTexture]
        cmp eax, edi
        jne La826b
        push 1
        push offset str_e71a3f46a4
        push offset str_e71a3f46a4
        call GameLoadTextureDictionary
        push offset str_e71a3f46a4
        push offset str_e71a3f46a4
        call GameLoadDictionaryTexture
        add esp, 0x14
        mov dword ptr [g_objectSharedMaterialTexture], eax
    La826b:
        mov dword ptr [ebp + ebx*4 + 0x217], eax
    La8272:
        mov edx, dword ptr [esp + 0x24]
        mov eax, 1
        mov dword ptr [ebp + ebx*4 + 0x257], edx
        mov dword ptr [ebp + ebx*4 + 0x2db], eax
        mov dword ptr [ebp + 0x118b], eax
    La828f:
        pop edi
        pop esi
    La8291:
        pop ebp
        pop ebx
        ret 0x14
    }
    // clang-format on
}
#else
// 0x000a8120
void CObject::SetMaterial(int model, int index, const char* dictionary, const char* texture, DWORD color)
{
    if (index > 16)
        return;
    if (model > 0 && !GameModelQueryB4170(model))
        return;
    if (materials.textures[index])
    {
        GameDestroyTextDrawTexture(materials.textures[index]);
        IDirect3DTexture9* raster = materials.rasterField34[index];
        materials.textures[index] = 0;
        if (raster)
            materials.rasterField34[index] = 0;
    }
    if (model > 0)
    {
        if (!g_pGame->IsModelAvailable(model))
        {
            g_pGame->RequestModel(model, 2);
            g_pGame->LoadRequestedModels();
            int waits = 0;
            while (!g_pGame->IsModelAvailable(model))
            {
                if (++waits > 250)
                {
                    materials.textures[index] = 0;
                    goto releaseModel;
                }
                Sleep(2);
            }
        }
        materials.textures[index] = GameLoadDictionaryTexture(dictionary, texture);
    releaseModel:
        if (!GameGetModelReferenceCount(model) && g_pGame->IsModelAvailable(model))
            g_pGame->ReleaseModel(model, 0);
    }
    else if (model == 0)
    {
        if (!g_objectSharedMaterialTexture)
        {
            GameLoadTextureDictionary("blanktex", "blanktex", 1);
            g_objectSharedMaterialTexture = GameLoadDictionaryTexture("blanktex", "blanktex");
        }
        materials.textures[index] = g_objectSharedMaterialTexture;
    }
    materials.colors[index] = color;
    materials.types[index] = 1;
    hasMaterials = 1;
}
#endif

// 0x000a82a0
void CObject::SetMaterialText(int index, const char* text, BYTE size, const char* font, BYTE fontSize, BYTE bold, DWORD fontColor, DWORD backgroundColor, BYTE alignment)
{
    if (index > 16)
        return;
    void** texture = &materials.textures[index];
    if (*texture)
    {
        GameDestroyTextDrawTexture(*texture);
        IDirect3DTexture9* raster = materials.rasterField34[index];
        *texture = 0;
        if (raster)
            materials.rasterField34[index] = 0;
    }
    IDirect3DTexture9** rendered = &materials.renderedText[index];
    if (*rendered)
    {
        (*rendered)->Release();
        *rendered = 0;
        materials.textProcessed[index] = 0;
    }
    char** stored = &materials.text[index];
    if (*stored)
    {
        free(*stored);
        *stored = 0;
    }
    *texture = GameRwCreateTexture(GameRwCreateRaster(2, 2, 0, 0));
    if (!*texture)
        return;
    ++((ObjectRwTexturePrefix*)*texture)->filterAddressing;
    *stored = (char*)calloc(1, strlen(text) + 1);
    strcpy(*stored, text);
    materials.textInfo[index].index = (BYTE)index;
    materials.textInfo[index].size = size;
    strcpy(materials.textInfo[index].font, font);
    materials.textInfo[index].fontSize = fontSize;
    materials.textInfo[index].bold = bold != 0;
    materials.textInfo[index].fontColor = fontColor;
    materials.textInfo[index].backgroundColor = backgroundColor;
    materials.textInfo[index].alignment = alignment;
    void* materialTexture = *texture;
    materials.colors[index] = 0;
    materials.types[index] = 2;
    void* raster = ((ObjectRwTexturePrefix*)materialTexture)->raster;
    if (raster)
        materials.rasterField34[index] = (IDirect3DTexture9*)GameRwReadField34(raster);
    hasMaterials = 1;
}

#if defined(MATCHING)
// 0x000a8430
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void* __cdecl ObjectApplyMaterials(void* atomic, void* object)
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        mov cl, byte ptr [eax]
        sub esp, 0x10
        cmp cl, 1
        jne La86b2
        mov ecx, dword ptr [eax + 0x18]
        push ebx
        xor ebx, ebx
        cmp ecx, ebx
        je La86b1
        mov edx, dword ptr [esp + 0x1c]
        cmp edx, ebx
        je La86b1
        push esi
        mov esi, dword ptr [ecx + 0x24]
        cmp esi, 0x10
        mov dword ptr [esp + 0x20], esi
        jle La8475
        mov dword ptr [esp + 0x20], 0x10
        mov esi, dword ptr [esp + 0x20]
    La8475:
        push ebp
        xor ecx, ecx
        cmp esi, 4
        push edi
        mov dword ptr [esp + 0x10], ecx
        mov ebp, 0x3f800000
        jl La862a
        mov edi, 0xfffffdb1
        sub edi, edx
        mov dword ptr [esp + 0x18], edi
        mov edi, 0xfffffdb5
        sub edi, edx
        add esi, -4
        mov dword ptr [esp + 0x1c], edi
        mov edi, 0xfffffda9
        sub edi, edx
        shr esi, 2
        inc esi
        mov dword ptr [esp + 0x14], esi
        shl esi, 2
        lea ecx, [edx + 0x257]
        mov dword ptr [esp + 0x24], edi
        mov dword ptr [esp + 0x10], esi
        jmp La84d0
    La84c6:
        mov edi, dword ptr [esp + 0x24]
        _emit 0x8d
        _emit 0x9b
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00 // lea ebx, [ebx]
    La84d0:
        lea esi, [edi + ecx]
        mov edi, dword ptr [eax + 0x18]
        mov edi, dword ptr [edi + 0x20]
        mov esi, dword ptr [esi + edi]
        cmp esi, ebx
        je La851d
        mov edi, dword ptr [ecx - 0x40]
        cmp edi, ebx
        je La84f3
        mov dword ptr [esi], edi
        mov dword ptr [edx + 0x1cb], 1
    La84f3:
        cmp dword ptr [ecx], ebx
        je La851d
        mov edi, dword ptr [eax + 0x18]
        or dword ptr [edi + 8], 0x40
        mov edi, dword ptr [eax + 0x18]
        and dword ptr [edi + 8], 0xfffffff7
        mov dword ptr [esi + 0xc], ebp
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x14], ebp
        mov edi, dword ptr [ecx]
        mov dword ptr [esi + 4], edi
        mov dword ptr [edx + 0x1cf], 1
    La851d:
        mov esi, dword ptr [eax + 0x18]
        mov edi, dword ptr [esi + 0x20]
        mov esi, dword ptr [esp + 0x24]
        add esi, ecx
        mov esi, dword ptr [edi + esi + 4]
        cmp esi, ebx
        je La8570
        mov edi, dword ptr [ecx - 0x3c]
        cmp edi, ebx
        je La8544
        mov dword ptr [esi], edi
        mov dword ptr [edx + 0x1cb], 1
    La8544:
        cmp dword ptr [ecx + 4], ebx
        je La8570
        mov edi, dword ptr [eax + 0x18]
        or dword ptr [edi + 8], 0x40
        mov edi, dword ptr [eax + 0x18]
        and dword ptr [edi + 8], 0xfffffff7
        mov dword ptr [esi + 0xc], ebp
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x14], ebp
        mov edi, dword ptr [ecx + 4]
        mov dword ptr [esi + 4], edi
        mov dword ptr [edx + 0x1cf], 1
    La8570:
        mov esi, dword ptr [eax + 0x18]
        mov esi, dword ptr [esi + 0x20]
        add esi, dword ptr [esp + 0x18]
        mov esi, dword ptr [esi + ecx]
        cmp esi, ebx
        je La85c0
        mov edi, dword ptr [ecx - 0x38]
        cmp edi, ebx
        je La8594
        mov dword ptr [esi], edi
        mov dword ptr [edx + 0x1cb], 1
    La8594:
        cmp dword ptr [ecx + 8], ebx
        je La85c0
        mov edi, dword ptr [eax + 0x18]
        or dword ptr [edi + 8], 0x40
        mov edi, dword ptr [eax + 0x18]
        and dword ptr [edi + 8], 0xfffffff7
        mov dword ptr [esi + 0xc], ebp
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x14], ebp
        mov edi, dword ptr [ecx + 8]
        mov dword ptr [esi + 4], edi
        mov dword ptr [edx + 0x1cf], 1
    La85c0:
        mov esi, dword ptr [eax + 0x18]
        mov esi, dword ptr [esi + 0x20]
        add esi, dword ptr [esp + 0x1c]
        mov esi, dword ptr [esi + ecx]
        cmp esi, ebx
        je La8610
        mov edi, dword ptr [ecx - 0x34]
        cmp edi, ebx
        je La85e4
        mov dword ptr [esi], edi
        mov dword ptr [edx + 0x1cb], 1
    La85e4:
        cmp dword ptr [ecx + 0xc], ebx
        je La8610
        mov edi, dword ptr [eax + 0x18]
        or dword ptr [edi + 8], 0x40
        mov edi, dword ptr [eax + 0x18]
        and dword ptr [edi + 8], 0xfffffff7
        mov dword ptr [esi + 0xc], ebp
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x14], ebp
        mov edi, dword ptr [ecx + 0xc]
        mov dword ptr [esi + 4], edi
        mov dword ptr [edx + 0x1cf], 1
    La8610:
        mov esi, dword ptr [esp + 0x14]
        add ecx, 0x10
        dec esi
        mov dword ptr [esp + 0x14], esi
        jne La84c6
        mov esi, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x10]
    La862a:
        cmp ecx, esi
        _emit 0x0f
        _emit 0x8d
        _emit 0x7c
        _emit 0x00
        _emit 0x00
        _emit 0x00 // jge La86ae
        lea edi, [edx + ecx*4 + 0x257]
        mov ecx, 0xfffffda9
        sub ecx, edx
        mov dword ptr [esp + 0x24], ecx
        sub esi, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x28], esi
        _emit 0x8d
        _emit 0x64
        _emit 0x24
        _emit 0x00 // lea esp, [esp]
    La8650:
        mov ecx, dword ptr [eax + 0x18]
        mov ecx, dword ptr [ecx + 0x20]
        mov esi, dword ptr [esp + 0x24]
        add ecx, edi
        mov ecx, dword ptr [ecx + esi]
        cmp ecx, ebx
        je La86a0
        mov esi, dword ptr [edi - 0x40]
        cmp esi, ebx
        je La8676
        mov dword ptr [ecx], esi
        mov dword ptr [edx + 0x1cb], 1
    La8676:
        cmp dword ptr [edi], ebx
        je La86a0
        mov esi, dword ptr [eax + 0x18]
        or dword ptr [esi + 8], 0x40
        mov esi, dword ptr [eax + 0x18]
        and dword ptr [esi + 8], 0xfffffff7
        mov dword ptr [ecx + 0xc], ebp
        mov dword ptr [ecx + 0x10], ebx
        mov dword ptr [ecx + 0x14], ebp
        mov esi, dword ptr [edi]
        mov dword ptr [ecx + 4], esi
        mov dword ptr [edx + 0x1cf], 1
    La86a0:
        mov ecx, dword ptr [esp + 0x28]
        add edi, 4
        dec ecx
        mov dword ptr [esp + 0x28], ecx
        jne La8650
    La86ae:
        pop edi
        pop ebp
        pop esi
    La86b1:
        pop ebx
    La86b2:
        add esp, 0x10
        ret
    }
    // clang-format on
}
#else
// 0x000a8430
void* __cdecl ObjectApplyMaterials(void* atomic, void* object)
{
    ObjectRwAtomicPrefix* a = (ObjectRwAtomicPrefix*)atomic;
    if (a->object.type != ObjectRwAtomicType)
        return atomic;
    if (a->geometry)
    {
        CObject* state = (CObject*)object;
        if (state)
        {
            int count = a->geometry->materialList.count;
            if (count > 16)
                count = 16;
            for (int i = 0; i < count; ++i)
            {
                ObjectRwMaterialPrefix* material = a->geometry->materialList.materials[i];
                if (!material)
                    continue;
                void* texture = state->materials.textures[i];
                if (texture)
                {
                    material->texture = texture;
                    state->materials.texturesChanged = 1;
                }
                if (state->materials.colors[i])
                {
                    a->geometry->flags |= ObjectRwGeometryModulateMaterialColor;
                    a->geometry->flags &= ~ObjectRwGeometryPrelit;
                    material->surface.ambient = 1.0f;
                    material->surface.specular = 0.0f;
                    material->surface.diffuse = 1.0f;
                    memcpy(&material->color, &state->materials.colors[i], sizeof(material->color));
                    state->materials.colorsChanged = 1;
                }
            }
        }
    }
    return atomic;
}
#endif

// 0x000a86c0
void* __cdecl ObjectSaveMaterials(void* atomic, void* object)
{
    ObjectRwAtomicPrefix* a = (ObjectRwAtomicPrefix*)atomic;
    if (a->object.type != ObjectRwAtomicType || !a->geometry)
        return atomic;
    CObject* state = (CObject*)object;
    if (!state)
        return atomic;
    int count = a->geometry->materialList.count;
    if (count > 16)
        count = 16;
    state->materials.savedGeometryFlags = a->geometry->flags;
    for (int i = 0; i < count; ++i)
    {
        ObjectRwMaterialPrefix* material = a->geometry->materialList.materials[i];
        if (!material)
            continue;
        state->materials.savedTextures[i] = material->texture;
        memcpy(&state->materials.savedColors[i], &material->color, sizeof(material->color));
    }
    state->materials.snapshotValid = 1;
    return atomic;
}

// 0x000a8740
void* __cdecl ObjectRestoreMaterials(void* atomic, void* object)
{
    ObjectRwAtomicPrefix* a = (ObjectRwAtomicPrefix*)atomic;
    if (a->object.type != ObjectRwAtomicType || !a->geometry)
        return atomic;
    CObject* state = (CObject*)object;
    if (!state)
        return atomic;
    int count = a->geometry->materialList.count;
    if (count > 16)
        count = 16;
    for (int i = 0; i < count; ++i)
    {
        ObjectRwMaterialPrefix* material = a->geometry->materialList.materials[i];
        if (!material)
            continue;
        if (state->materials.textures[i] && material->texture != state->materials.savedTextures[i])
            material->texture = state->materials.savedTextures[i];
        if (state->materials.colorsChanged && state->materials.colors[i])
            memcpy(&material->color, &state->materials.savedColors[i], sizeof(material->color));
    }
    a->geometry->flags = state->materials.savedGeometryFlags;
    state->materials.colorsChanged = 0;
    state->materials.texturesChanged = 0;
    return atomic;
}

// 0x000a87f0
void CObject::ProcessMaterials()
{
    BYTE* state = (BYTE*)this;
    if (!hasMaterials)
        return;
    BYTE* rw = (BYTE*)GetRwObject();
    if (!rw)
        return;
    if (materials.rwObject != rw)
    {
        materials.snapshotValid = 0;
        void* frame = ((ObjectRwObjectPrefix*)rw)->parent;
        if (!frame)
            return;
        GameRwForAllFrameObjects(frame, ObjectSaveMaterials, this);
        materials.rwObject = rw;
        materialPassState = 0;
        return;
    }
    g_deviceMaterialOverrideEnabled = 1;
    g_deviceMaterialOverrides = state;
    void* frame = ((ObjectRwObjectPrefix*)rw)->parent;
    if (frame)
        GameRwForAllFrameObjects(frame, ObjectApplyMaterials, this);
}

// 0x000a8870
bool CObject::GetMaterialSize(int code, int* width, int* height)
{
    switch (code)
    {
        case 10:
            *width = 32;
            *height = 32;
            return true;
        case 20:
            *width = 64;
            *height = 32;
            return true;
        case 30:
            *width = 64;
            *height = 64;
            return true;
        case 40:
            *width = 128;
            *height = 32;
            return true;
        case 50:
            *width = 128;
            *height = 64;
            return true;
        case 60:
            *width = 128;
            *height = 128;
            return true;
        case 70:
            *width = 256;
            *height = 32;
            return true;
        case 80:
            *width = 256;
            *height = 64;
            return true;
        case 90:
            *width = 256;
            *height = 128;
            return true;
        case 100:
            *width = 256;
            *height = 256;
            return true;
        case 110:
            *width = 512;
            *height = 64;
            return true;
        case 120:
            *width = 512;
            *height = 128;
            return true;
        case 130:
            *width = 512;
            *height = 256;
            return true;
        case 140:
            *width = 512;
            *height = 512;
            return true;
        default:
            return false;
    }
}

// 0x000a8ac0
void CObject::ShutdownMaterialText()
{
    for (int i = 0; i < 16; ++i)
    {
        IDirect3DTexture9*& texture = materials.renderedText[i];
        if (texture)
        {
            texture->Release();
            texture = 0;
            materials.textProcessed[i] = 0;
        }
    }
}

// 0x000a8b00
void* __cdecl ObjectFrameIdentity(void* object, void*)
{
    return object;
}

// 0x000a8b10
void CObject::ProcessFrameObjectsOnce()
{
    BYTE* rw = (BYTE*)GetRwObject();
    if (!rw || materials.frameObjectsProcessed)
        return;
    void* frame = ((ObjectRwObjectPrefix*)rw)->parent;
    if (!frame)
        return;
    GameRwForAllFrameObjects(frame, ObjectFrameIdentity, this);
    materials.frameObjectsProcessed = 1;
}

// Name follows the DL API map; original SA-MP spelling unconfirmed.
// 0x000a8b50
void CObject::Render()
{
    if (!m_pEntity)
        return;
    DWORD vtable = m_pEntity->vtable;
    if (vtable == 0x863c40)
        return;
    DWORD table = vtable;
    void* backend = m_pGameEntity;
    // GTA PreRender(slot17), then CRenderer::RenderOneNonRoad on the captured backend.
    // clang-format off
    __asm {
        mov eax,table
        mov ecx,backend
        call dword ptr [eax+0x44]
        push backend
        mov edx,0x553260
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000a8b90
void CObject::ClearModelFlag0()
{
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40)
    {
        BYTE* info = (BYTE*)GameGetModelInfo(modelIndex);
        if (info)
            *(DWORD*)(info + 0x12) &= 0xfffffffe;
    }
}

// 0x000a8bc0
void CObject::UpdateCachedCentre()
{
    // GTA SA virtual address: excluded backend vtable 0x00863c40.
    if (m_pGameEntity && *(DWORD*)m_pGameEntity != 0x863c40)
    {
        CMatrix matrix;
        GetMatrix(&matrix);
        CVector centre;
        if (GameGetModelCollisionCentre(modelIndex, &centre))
            GameTransformPoint(&worldCentre, &matrix, &centre);
        else
        {
            worldCentre.x = matrix.position.x;
            worldCentre.y = matrix.position.y;
            worldCentre.z = matrix.position.z;
        }
    }
}

// 0x000a8c30
void CObject::SetupLighting()
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
    {
        *(DWORD*)((BYTE*)m_pGameEntity + 0x1c) |= 0x10000000;
        DWORD table = m_pEntity->vtable;
        void* backend = m_pGameEntity;
        // GTA SetupLighting(slot19); reload backend after publishing bLightObject.
        // clang-format off
        __asm {
            mov eax,table
            mov ecx,backend
            call dword ptr [eax+0x4c]
        }
        // clang-format on
        // This marks entering the call, regardless of the GTA boolean result.
        lightingPassEntered = 1;
    }
}

// 0x000a8c70
void CObject::RemoveLighting()
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40 && lightingPassEntered)
    {
        DWORD table = m_pEntity->vtable;
        void* backend = m_pGameEntity;
        // GTA RemoveLighting(slot20), with native callee-popped reset word1.
        // clang-format off
        __asm {
            push 1
            mov eax,table
            mov ecx,backend
            call dword ptr [eax+0x50]
        }
        // clang-format on
        lightingPassEntered = 0;
    }
}

// 0x000a8cc0
bool CObject::HasRwFrameFlag8()
{
    if (!m_pGameEntity || *(DWORD*)m_pGameEntity == 0x863c40)
        return false;
    BYTE* rw = (BYTE*)GetRwObject();
    if (!rw)
        return false;
    // Native follows parent, then requires an atomic (type1), not a frame(type0).
    // Preserve that unusual path instead of treating the parent as a normal RwFrame.
    ObjectRwAtomicPrefix* parent = (ObjectRwAtomicPrefix*)((ObjectRwObjectPrefix*)rw)->parent;
    if (!parent || parent->object.type != ObjectRwAtomicType)
        return false;
    ObjectRwGeometryPrefix* geometry = parent->geometry;
    if (geometry && (geometry->flags & ObjectRwGeometryPrelit))
        return true;
    return false;
}

// 0x000a8d00
CObject::CObject(int model, float x, float y, float z, CVector rotation, float drawDistance, BYTE lightingRequest, BYTE firstHour, BYTE lastHour) : CEntity()
{
    DWORD handle = 0;
    attachedVehicle = 0xffff;
    attachedObject = 0xffff;
    lightingPassRequested = lightingRequest;
    m_pGameEntity = 0;
    m_nHandle = 0;
    attachmentOffset.x = 0;
    attachmentOffset.y = 0;
    attachmentOffset.z = 0;
    attachmentRotation.x = 0;
    attachmentRotation.y = 0;
    attachmentRotation.z = 0;
    attachmentRotationSync = 1;
    unknown1b4 = 0;
    lightingPassEntered = 0;
    unknownb9 = 0;
    unknownba = 0;
    cameraCollisionDisabled = 0;
    timeVisibilityEnabled = 0;
    visibilityStartHour = 0;
    visibilityEndHour = 0;
    if (firstHour || lastHour)
    {
        timeVisibilityEnabled = 1;
        visibilityStartHour = firstHour;
        visibilityEndHour = lastHour;
    }
    if (!GameModelQueryB4170(model))
        model = 18631;
    void* info = GameGetModelInfo(model);
    drawLast = (GameGetModelFlagsByte(model) >> 1) & 1;
    if (drawDistance != 0.0f && info && GameIsObjectModelInfo(info))
        GameSetModelDrawDistance(info, drawDistance);
    if (model < 0)
    {
        // GTA SA virtual address: native negative-model create patch.
        UnFuck((void*)0x46977f, 1);
        *(BYTE*)0x46977f = 0x75;
    }
    Scripting::ProcessCommand(&g_objectCreateCommand, model, (double)x, (double)y, (double)z, &handle);
    if (model < 0)
        *(BYTE*)0x46977f = 0x7d;
    if (handle && GamePoolObjectGetAt(handle))
    {
        m_pGameEntity = GamePoolObjectGetAt(handle);
        m_nHandle = handle;
        backendCreationMarker = 1;
        motionFlags = 0;
        moveSpeed = 0.0f;
        unknown1b6[0] = 0;
        lastMoveTick = 0;
        modelIndex = model;
        if (GameIsObjectModelInfo(info))
        {
            usesModelDrawDistance = 1;
            streamingDistance = GameGetModelDrawDistance(info);
        }
        else
        {
            usesModelDrawDistance = 0;
            memcpy(&streamingDistance, &drawDistance, 4);
        }
        GetMatrix(&baseMatrix);
        baseMatrix.position.x = x;
        baseMatrix.position.y = y;
        baseMatrix.position.z = z;
        SetMatrix(baseMatrix);
        SetRotation(&rotation);
        SetBackendHighFlag();
        renderReady = 0;
        streamingHideCount = 0;
        collisionRadius = GameGetModelCollisionRadius(model);
        UpdateCachedCentre();
    }
    materialPassState = 0;
    materials.frameObjectsProcessed = 0;
    hasMaterials = 0;
    materials.snapshotValid = 0;
    materials.rwObject = 0;
    materials.texturesChanged = 0;
    materials.colorsChanged = 0;
    materials.savedGeometryFlags = 0;
    unknown1195 = 0;
    for (int i = 0; i < 16; ++i)
    {
        materials.savedTextures[i] = 0;
        materials.textures[i] = 0;
        materials.colors[i] = 0;
        materials.savedColors[i] = 0;
        materials.types[i] = 0;
        materials.textProcessed[i] = 0;
        memset(&materials.textInfo[i], 0, sizeof(materials.textInfo[i]));
        materials.text[i] = 0;
        materials.rasterField34[i] = 0;
        materials.renderedText[i] = 0;
    }
}

// 0x000a9020
CObject::~CObject()
{
    BYTE* state = (BYTE*)this;
    m_pGameEntity = GamePoolObjectGetAt(m_nHandle);
    // Native deliberately skips resource cleanup with no valid backend or on quit.
    if (!m_pGameEntity || *(DWORD*)m_pGameEntity == 0x863c40 || g_clientQuitRequested)
        return;
    if (GetRwObject())
        DeleteRwObject();
    Scripting::ProcessCommand(&g_objectDestroyCommand, m_nHandle);
    int model = modelIndex;
    if (model < 0 || !GameGetModelReferenceCount(model))
        g_pGame->ReleaseModel(modelIndex, 0);
    if (hasMaterials)
    {
        ShutdownMaterialText();
        for (int i = 0; i < 16; ++i)
        {
            void** texture = &materials.textures[i];
            if (*texture && *texture != g_objectSharedMaterialTexture)
            {
                GameDestroyTextDrawTexture(*texture);
                IDirect3DTexture9* raster = materials.rasterField34[i];
                *texture = 0;
                if (raster)
                    materials.rasterField34[i] = 0;
            }
            char** text = &materials.text[i];
            if (*text)
            {
                free(*text);
                *text = 0;
            }
        }
        if (g_deviceMaterialOverrides == state)
        {
            g_deviceMaterialOverrides = 0;
            g_deviceMaterialOverrideEnabled = 0;
        }
    }
}

// 0x000a9150
void CObject::ProcessStreaming()
{
    renderReady = 0;
    bool timeHidden = false;
    if (timeVisibilityEnabled && !IsTimeVisible())
        timeHidden = true;
    cameraDistance = GetDistanceToCamera();
    if (!(cameraDistance > streamingDistance) && !timeHidden)
    {
        if (!GetRwObject())
        {
            if (!g_pGame->IsModelAvailable(modelIndex))
            {
                g_pGame->RequestModel(modelIndex, 2);
                return;
            }
            SetModelIndex(modelIndex);
        }
        if (GetRwObject())
        {
            renderReady = 1;
            streamingHideCount = 0;
            ClearModelFlag0();
        }
    }
    else if (GetRwObject())
    {
        DWORD count = ++streamingHideCount;
        if (count == 1000)
        {
            DeleteRwObject();
            streamingHideCount = 0;
            int model = modelIndex;
            if (model > 0 && !GameGetModelReferenceCount(model))
                g_pGame->ReleaseModel(modelIndex, 0);
        }
    }
}

// 0x000a9240
void CObject::Process(float elapsedSeconds)
{
    if (!hasMaterials && !(streamingDistance > g_objectStreamingNearDistance) && !timeVisibilityEnabled)
    {
        if (!GetRwObject() && g_pGame->GetPlayerPed()->IsInVehicle())
        {
            if (GetDistanceToCamera() < streamingDistance - g_objectStreamingVehicleMargin && !g_pGame->IsModelAvailable(modelIndex))
                g_pGame->RequestModel(modelIndex, 2);
        }
    }
    else
        ProcessStreaming();
    WORD vehicle = attachedVehicle;
    if (vehicle != 0xffff)
    {
        if (!g_pNetGame)
            return;
        CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
        CVehiclePool* pool = pools->vehicles;
        if (!pool || vehicle >= 2000 || !pool->m_bNotEmpty[vehicle])
            return;
        CVehicle* attached = pool->m_pObjects[vehicle];
        if (attached && ((CEntity*)attached)->DoesExist())
            AttachToVehicle(attached);
        return;
    }
    WORD object = attachedObject;
    if (object != 0xffff)
    {
        if (!g_pNetGame)
            return;
        CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
        CObjectPool* pool = pools->objects;
        if (!pool)
            return;
        CObject* attached = (CObject*)pool->Get(object);
        if (attached)
            AttachToObject(attached);
        return;
    }
    if (!(motionFlags & 1))
        return;
    CMatrix matrix;
    CVector old;
    float step, remaining, clockDistance, travelled;
    {
        CVector zero = {0, 0, 0};
        GetMatrix(&matrix);
        step = elapsedSeconds * moveSpeed;
        remaining = GetDistanceToTarget(&matrix);
        DWORD now = RakNet::GetTime();
        int elapsedTicks = (int)(now - moveStartTick);
        clockDistance = ((float)elapsedTicks * 0.001f) * moveSpeed;
        lastMoveTick = now;
        old = matrix.position;
        travelled = moveDistance - remaining;
        if (step >= remaining)
        {
            SetSpeed(zero);
            SetTurnSpeed(zero);
            matrix.position.x = targetMatrix.position.x;
            matrix.position.y = targetMatrix.position.y;
            matrix.position.z = targetMatrix.position.z;
            if (rotationEnabled)
                GameQuaternionToMatrix(&targetQuaternion, &matrix);
            ApplyMatrix(matrix);
            Stop();
            return;
        }
    }
    if (!(elapsedSeconds > 0.0))
        return;
    float reciprocal = 1.0f / (remaining / step);
    {
        CVector delta;
        delta.x = (targetMatrix.position.x - matrix.position.x) * reciprocal;
        delta.y = (targetMatrix.position.y - matrix.position.y) * reciprocal;
        delta.z = (targetMatrix.position.z - matrix.position.z) * reciprocal;
        delta.x += matrix.position.x;
        matrix.position.x = delta.x;
        delta.y += matrix.position.y;
        matrix.position.y = delta.y;
        delta.z += matrix.position.z;
        matrix.position.z = delta.z;
    }
    float progress = 1.0f - remaining / moveDistance;
    float remainingFraction = remaining / moveDistance;
    CVector speed;
    float inverseElapsed = 1.0f / elapsedSeconds;
    speed.x = (matrix.position.x - old.x) * inverseElapsed;
    speed.y = (matrix.position.y - old.y) * inverseElapsed;
    speed.z = (matrix.position.z - old.z) * inverseElapsed;
    speed.x *= 0.02f;
    speed.y *= 0.02f;
    speed.z *= 0.02f;
    if (FloatOffset(clockDistance, travelled) > 0.1f)
    {
        if (clockDistance > travelled)
        {
            float correction = (clockDistance - travelled) * 0.1f + 1.0f;
            speed.x *= correction;
            speed.y *= correction;
            speed.z *= correction;
        }
        else if (travelled > clockDistance)
        {
            float correction = 1.0f - (travelled - clockDistance) * 0.1f;
            speed.x *= correction;
            speed.y *= correction;
            speed.z *= correction;
        }
    }
    SetSpeed(speed);
    ApplyLinearSpeed();
    CMatrix current;
    if (rotationEnabled)
    {
        float x, y, z;
        GetEulerInverted(&x, &y, &z);
        float desired = targetEuler.z - remainingFraction * angleDelta.z;
        CVector turn;
        turn.z = GetAngleDifference(z, desired) * g_objectTurnVelocityScale;
        turn.x = 0;
        turn.y = 0;
        if (turn.z > 0.001f)
            turn.z = 0.001f;
        else if (turn.z < (-0.001f))
            turn.z = (-0.001f);
        SetTurnSpeed(turn);
        GetMatrix(&current);
        GameQuaternionSlerp(&interpolatedQuaternion, &startQuaternion, &targetQuaternion, progress);
        GameQuaternionNormalize(&interpolatedQuaternion);
        GameQuaternionToMatrix(&interpolatedQuaternion, &current);
        ApplyMatrix(current);
    }
    else
    {
        GetMatrix(&current);
        ApplyMatrix(current);
    }
}

// 0x000a97c0
void CObject::Move(float x, float y, float z, float speed, float rotationX, float rotationY, float rotationZ)
{
    CMatrix matrix;
    GetMatrix(&matrix);
    if (motionFlags & 1)
    {
        Stop();
        matrix.position.x = targetMatrix.position.x;
        matrix.position.y = targetMatrix.position.y;
        matrix.position.z = targetMatrix.position.z;
        if (rotationEnabled)
            GameQuaternionToMatrix(&targetQuaternion, &matrix);
        ApplyMatrix(matrix);
    }
    DWORD tick = RakNet::GetTime();
    moveStartTick = tick;
    targetMatrix.position.x = x;
    targetMatrix.position.y = y;
    targetMatrix.position.z = z;
    moveSpeed = speed;
    motionFlags |= 1;
    if (rotationX > (-999.0f) && rotationY > (-999.0f) && rotationZ > (-999.0f))
    {
        rotationEnabled = 1;
        float currentX, currentY, currentZ;
        GetEulerInverted(&currentX, &currentY, &currentZ);
        targetEuler.x = GameNormalizeAngle(rotationY);
        targetEuler.y = GameNormalizeAngle(rotationX);
        targetEuler.z = GameNormalizeAngle(rotationZ);
        angleDelta.x = GetAngleDifference(currentX, targetEuler.x);
        angleDelta.y = GetAngleDifference(currentY, targetEuler.y);
        angleDelta.z = GetAngleDifference(currentZ, targetEuler.z);
        Rotate(rotationX, rotationY, rotationZ);
        CMatrix rotated;
        GetMatrix(&rotated);
        GameQuaternionFromMatrix(&rotated, &startQuaternion);
        GameQuaternionFromMatrix(&targetMatrix, &targetQuaternion);
        GameQuaternionNormalize(&startQuaternion);
        GameQuaternionNormalize(&targetQuaternion);
    }
    else
        rotationEnabled = 0;
    moveDistance = GetDistanceToPoint(targetMatrix.position.x, targetMatrix.position.y, targetMatrix.position.z);
    if (g_pNetGame)
    {
        CNetGamePools* pools = ((CNetGame*)g_pNetGame)->pools;
        CPlayerPool* players = pools->players;
        if (players)
            players->GetLocalPlayer()->ProcessSurfing();
    }
    ClearBackendFlag8();
}

// 0x000a9a20
void CObject::BeforeMaterialRender()
{
    if (hasMaterials && materialPassState)
    {
        ProcessMaterials();
        if (lightingPassRequested)
            SetupLighting();
    }
    materialPassState = 1;
}

// 0x000a9a60
void CObject::AfterMaterialRender()
{
    if (!hasMaterials)
        return;
    if (lightingPassRequested)
        RemoveLighting();
    g_deviceMaterialOverrideEnabled = 0;
    g_deviceMaterialOverrides = 0;
    if (!materials.texturesChanged && !materials.colorsChanged)
        return;
    BYTE* rw = (BYTE*)GetRwObject();
    if (!rw || materials.rwObject != rw)
        return;
    void* frame = ((ObjectRwObjectPrefix*)rw)->parent;
    if (frame)
        GameRwForAllFrameObjects(frame, ObjectRestoreMaterials, this);
}

// 0x000a9ad0
void CObject::ConstructMaterialText()
{
    for (int i = 0; i < 16; ++i)
    {
        ObjectMaterialTextInfo& info = materials.textInfo[i];
        if (materials.textures[i] && materials.types[i] == 2 && !materials.textProcessed[i])
        {
            int width, height;
            if (GetMaterialSize(info.size, &width, &height))
            {
                materials.renderedText[i] =
                    g_deviceMaterialText->Create(materials.text[i], info.font, info.fontSize, width, height, info.fontColor, info.backgroundColor, info.bold, info.alignment);
                // Native records the attempt even if Create returned NULL.
                materials.textProcessed[i] = 1;
            }
        }
    }
}

// Name follows the DL API map; original SA-MP spelling unconfirmed.
// 0x000a9b80
void CObject::Draw()
{
    // GTA SA virtual address: excluded backend vtable.
    if (!m_pGameEntity || *(DWORD*)m_pGameEntity == 0x863c40 || !GetRwObject())
        return;
    UpdateCachedCentre();
    CCamera* camera = *(CCamera**)((BYTE*)g_pGame + 4);
    CVector* centre = &worldCentre;
    float* radius = &collisionRadius;
    if (!(camera->GetDistanceToPoint(centre) < *radius) && !GameTestCameraSphere(centre, *radius))
        return;
    if (drawLast)
    {
        // GTA SA virtual address: native weather/render state gate.
        if (*(DWORD*)0xb72914 || (GameGetModelFlagsByte(modelIndex) & 8))
            ClientSetRenderState(30, 0);
        else
            ClientSetRenderState(30, 100);
    }
    if (GameGetModelFlagsByte(modelIndex) & 0x40)
        ClientSetRenderState(20, 2);
    else
        ClientSetRenderState(20, 1);
    if (hasMaterials && materialPassState)
        ProcessMaterials();
    GameSetupD3DFog(1);
    if (hasMaterials && materials.colorsChanged)
    {
        if (cameraDistance < 600.0f)
        {
            SetupLighting();
            GameRwRenderObject(GetRwObject());
            RemoveLighting();
        }
        else
            GameRwRenderObject(GetRwObject());
    }
    else if (cameraDistance < 600.0f)
        Render();
    else
        GameRwRenderObject(GetRwObject());
    if (hasMaterials && materialPassState)
        AfterMaterialRender();
    g_objectRenderFlag = 0;
    materialPassState = 1;
}
