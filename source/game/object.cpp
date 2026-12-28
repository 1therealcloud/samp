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
extern const SCRIPT_COMMAND g_objectCreateCommand = {0x107, "ifffv"};
// 0x0011edfc
const SCRIPT_COMMAND set_object_rotation = {0x453, "ifff"};
// 0x0011ee10
extern const SCRIPT_COMMAND g_objectAttachVehicleCommand = {0x681, "iiffffff"};
// 0x0011ee24
extern const SCRIPT_COMMAND g_objectIsAttachedCommand = {0x685, "i"};
// 0x0011ee38
extern const SCRIPT_COMMAND g_objectAttachObjectCommand = {0x69a, "iiffffff"};
// 0x0011ee4c
extern const SCRIPT_COMMAND g_objectDestroyCommand = {0x108, "i"};
// 0x00154698
DWORD g_commandObjectLighting = 1;
// 0x001e0450
MATRIX4X4 g_objectAttachmentMatrix = {0};
// 0x001e0490
BOOL g_deviceMaterialOverrideEnabled = 0;
// 0x001e0494
CObject* g_deviceMaterialOverrides = 0;
// 0x001e0498
void* g_objectSharedMaterialTexture = 0;
// 0x001e049c
VECTOR g_objectAttachmentZeroSpeed = {0, 0, 0};
// 0x001e04a8
BYTE g_objectRenderFlag = 0;

// 0x000a79a0
void CObject::Add()
{
    // GTA SA virtual address: excluded backend vtable 0x00863c40.
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
        WorldAddEntity(m_pEntity);
}

// 0x000a79c0
BOOL CObject::IsAdded()
{
    // GTA SA virtual address: excluded backend vtable 0x00863c40.
    return m_pEntity && m_pEntity->vtable != 0x863c40 && m_pEntity->pdwRenderWare && m_byteBackendCreationMarker ? TRUE : FALSE;
}

// 0x000a79f0
void CObject::Remove()
{
    // GTA SA virtual address: excluded backend vtable 0x00863c40.
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
        WorldRemoveEntity(m_pEntity);
}
// 0x000a7a10
void CObject::UpdateAttachedObjectRotation()
{
    if (m_wAttachedObject == 0xffff || m_byteAttachmentRotationSync)
        return;
    GetMatrix(&g_objectAttachmentMatrix);
    g_objectAttachmentMatrix.right = m_matBase.right;
    g_objectAttachmentMatrix.up = m_matBase.up;
    g_objectAttachmentMatrix.at = m_matBase.at;
    GameRotateRwMatrixOnAxis(&g_objectAttachmentMatrix, 0, m_vecAttachmentRotation.X);
    GameRotateRwMatrixOnAxis(&g_objectAttachmentMatrix, 1, m_vecAttachmentRotation.Y);
    GameRotateRwMatrixOnAxis(&g_objectAttachmentMatrix, 2, m_vecAttachmentRotation.Z);
    SetMatrix(g_objectAttachmentMatrix);
    SetTurnSpeedVector(g_objectAttachmentZeroSpeed);
    SetMoveSpeedVector(g_objectAttachmentZeroSpeed);
}

// 0x000a7b40
bool CObject::IsTimeVisible()
{
    BYTE hour = 0, minute = 0;
    if (m_byteTimeVisibilityEnabled)
    {
        if (pGame)
            pGame->GetWorldTime(&hour, &minute);
        if (m_byteVisibilityEndHour > m_byteVisibilityStartHour)
        {
            if (hour >= m_byteVisibilityStartHour && hour < m_byteVisibilityEndHour)
                return true;
        }
        else if (m_byteVisibilityEndHour < m_byteVisibilityStartHour)
        {
            if (hour >= m_byteVisibilityStartHour || hour < m_byteVisibilityEndHour)
                return true;
        }
    }
    return false;
}

// Keep differences/products in x87 registers through sqrt, returning ST0.
// 0x000a7bb0
float CObject::DistanceRemaining(const MATRIX4X4* matrix)
{
    float z = matrix->pos.Z - m_matTarget.pos.Z;
    float y = matrix->pos.Y - m_matTarget.pos.Y;
    float x = matrix->pos.X - m_matTarget.pos.X;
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
    VECTOR zero = {0, 0, 0};
    SetMoveSpeedVector(zero);
    SetTurnSpeedVector(zero);
    m_byteMoving &= 0xfe;
}

// 0x000a7c90
void CObject::InstantRotate(const VECTOR* rotation)
{
    if (m_pEntity && GamePool_Object_GetAt(m_dwGTAId))
    {
        ScriptCommand(&set_object_rotation, m_dwGTAId, (double)rotation->X, (double)rotation->Y, (double)rotation->Z);
        memcpy(&m_vecEulerRotation.X, &rotation->X, 4);
        memcpy(&m_vecEulerRotation.Y, &rotation->Y, 4);
        memcpy(&m_vecEulerRotation.Z, &rotation->Z, 4);
    }
}

// 0x000a7d00
void CObject::SetAttachedVehicle(WORD id, const VECTOR* offset, const VECTOR* rotation)
{
    if (id == 0xffff)
    {
        m_wAttachedVehicle = id;
        for (int i = 0; i < 6; ++i)
            ((DWORD*)&m_vecAttachmentOffset)[i] = 0;
        return;
    }
    m_wAttachedVehicle = id;
    for (int i = 0; i < 3; ++i)
        ((DWORD*)&m_vecAttachmentOffset)[i] = *(const DWORD*)((const BYTE*)offset + i * 4);
    for (int i = 0; i < 3; ++i)
        ((DWORD*)&m_vecAttachmentRotation)[i] = *(const DWORD*)((const BYTE*)rotation + i * 4);
}

// 0x000a7d90
void CObject::SetAttachedObject(WORD id, const VECTOR* offset, const VECTOR* rotation, BYTE flag)
{
    if (id == 0xffff)
    {
        m_wAttachedObject = id;
        for (int i = 0; i < 5; ++i)
            ((DWORD*)&m_vecAttachmentOffset)[i] = 0;
        m_byteAttachmentRotationSync = 1;
        *(DWORD*)&m_vecAttachmentRotation.Z = 0;
        return;
    }
    m_wAttachedObject = id;
    for (int i = 0; i < 3; ++i)
        ((DWORD*)&m_vecAttachmentOffset)[i] = *(const DWORD*)((const BYTE*)offset + i * 4);
    for (int i = 0; i < 2; ++i)
        ((DWORD*)&m_vecAttachmentRotation)[i] = *(const DWORD*)((const BYTE*)rotation + i * 4);
    DWORD last = *(const DWORD*)((const BYTE*)rotation + 8);
    m_byteAttachmentRotationSync = flag;
    *(DWORD*)&m_vecAttachmentRotation.Z = last;
}

// 0x000a7e30
void CObject::AttachToVehicle(CVehicle* vehicle)
{
    if (!ScriptCommand(&g_objectIsAttachedCommand, m_dwGTAId))
    {
        ScriptCommand(&g_objectAttachVehicleCommand, m_dwGTAId, vehicle->m_dwGTAId, (double)m_vecAttachmentOffset.X, (double)m_vecAttachmentOffset.Y,
                                  (double)m_vecAttachmentOffset.Z, (double)m_vecAttachmentRotation.X, (double)m_vecAttachmentRotation.Y, (double)m_vecAttachmentRotation.Z);
    }
}

// 0x000a7eb0
void CObject::AttachToObject(CObject* object)
{
    if (!ScriptCommand(&g_objectIsAttachedCommand, m_dwGTAId))
    {
        ScriptCommand(&g_objectAttachObjectCommand, m_dwGTAId, object->m_dwGTAId, (double)m_vecAttachmentOffset.X, (double)m_vecAttachmentOffset.Y, (double)m_vecAttachmentOffset.Z,
                                  (double)m_vecAttachmentRotation.X, (double)m_vecAttachmentRotation.Y, (double)m_vecAttachmentRotation.Z);
    }
}

// 0x000a7f30
void CObject::AttachToGameEntity(void* target, const VECTOR* offset, const VECTOR* rotation)
{
    DWORD entity = (DWORD)m_pEntity;
    DWORD other = (DWORD)target;
    if (!entity || !other)
        return;
    float rx = rotation->X * 0.017453292f;
    float ry = rotation->Y * 0.017453292f;
    float rz = rotation->Z * 0.017453292f;
    float x = offset->X, y = offset->Y, z = offset->Z;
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
    m_vecEulerRotation.X = x;
    m_vecEulerRotation.Y = y;
    m_vecEulerRotation.Z = z;
    x *= 0.017453292f;
    y *= 0.017453292f;
    z *= 0.017453292f;
    float cx = (float)cos(x), sx = (float)sin(x);
    float cy = (float)cos(y), sy = (float)sin(y);
    float cz = (float)cos(z), sz = (float)sin(z);
    float sxsz = sx * sz, sxcz = sx * cz;
    m_matTarget.right.X = cz * cy - sxsz * sy;
    m_matTarget.right.Y = sxcz * sy + sz * cy;
    m_matTarget.right.Z = -sy * cx;
    m_matTarget.up.X = -sz * cx;
    m_matTarget.up.Y = cz * cx;
    m_matTarget.up.Z = sx;
    m_matTarget.at.X = sxsz * cy + cz * sy;
    m_matTarget.at.Y = sz * sy - sxcz * cy;
    m_matTarget.at.Z = cy * cx;
}

// 0x000a80b0
BOOL CObject::IsMoving()
{
    WORD object = m_wAttachedObject;
    if (object != 0xffff)
    {
        if (pNetGame)
        {
            CNetGamePools* pools = pNetGame->m_pPools;
            CObjectPool* pool = pools->m_pObjectPool;
            // The original also accepts object ID 2100.
            if (pool && object <= 2100 && pool->m_bObjectSlotState[object])
            {
                CObject* attached = pool->m_pObjects[object];
                if (attached && (attached->m_byteMoving & 1))
                    return TRUE;
            }
        }
        return FALSE;
    }
    if (m_wAttachedVehicle != 0xffff)
        return TRUE;
    if (m_byteMoving & 1)
        return TRUE;
    return FALSE;
}

// 0x000a8120
void CObject::SetMaterial(int model, int index, const char* dictionary, const char* texture, DWORD color)
{
    if (index > 16)
        return;
    if (model > 0 && !GameIsModelInfoValid(model))
        return;
    if (m_Materials.textures[index])
    {
        GameDestroyTextDrawTexture(m_Materials.textures[index]);
        IDirect3DTexture9* raster = m_Materials.dxTextures[index];
        m_Materials.textures[index] = 0;
        if (raster)
            m_Materials.dxTextures[index] = 0;
    }
    if (model > 0)
    {
        if (pGame->IsModelLoaded(model))
        {
            m_Materials.textures[index] = GameLoadDictionaryTexture(dictionary, texture);
        }
        else
        {
            pGame->RequestModel(model, 2);
            pGame->LoadRequestedModels();
            int waits = 0;
            while (!pGame->IsModelLoaded(model))
            {
                if (++waits > 250)
                {
                    m_Materials.textures[index] = 0;
                    goto releaseModel;
                }
                Sleep(2);
            }
            m_Materials.textures[index] = GameLoadDictionaryTexture(dictionary, texture);
        }
    releaseModel:
        if (!GameGetModelReferenceCount(model) && pGame->IsModelLoaded(model))
            pGame->RemoveModel(model, 0);
    }
    else if (model == 0)
    {
        if (!g_objectSharedMaterialTexture)
        {
            GameLoadTextureDictionary("blanktex", "blanktex", 1);
            g_objectSharedMaterialTexture = GameLoadDictionaryTexture("blanktex", "blanktex");
        }
        m_Materials.textures[index] = g_objectSharedMaterialTexture;
    }
    m_Materials.colors[index] = color;
    m_Materials.types[index] = 1;
    m_bHasMaterials = 1;
}

// 0x000a82a0
void CObject::SetMaterialText(int index, const char* text, BYTE size, const char* font, BYTE fontSize, BYTE bold, DWORD fontColor, DWORD backgroundColor, BYTE alignment)
{
    if (index > 16)
        return;
    void** texture = &m_Materials.textures[index];
    if (*texture)
    {
        GameDestroyTextDrawTexture(*texture);
        IDirect3DTexture9* raster = m_Materials.dxTextures[index];
        *texture = 0;
        if (raster)
            m_Materials.dxTextures[index] = 0;
    }
    IDirect3DTexture9** rendered = &m_Materials.renderedText[index];
    if (*rendered)
    {
        (*rendered)->Release();
        *rendered = 0;
        m_Materials.textProcessed[index] = 0;
    }
    char** stored = &m_Materials.text[index];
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
    m_Materials.textInfo[index].index = (BYTE)index;
    m_Materials.textInfo[index].size = size;
    strcpy(m_Materials.textInfo[index].font, font);
    m_Materials.textInfo[index].fontSize = fontSize;
    m_Materials.textInfo[index].bold = bold != 0;
    m_Materials.textInfo[index].fontColor = fontColor;
    m_Materials.textInfo[index].backgroundColor = backgroundColor;
    m_Materials.textInfo[index].alignment = alignment;
    void* materialTexture = *texture;
    m_Materials.colors[index] = 0;
    m_Materials.types[index] = 2;
    void* raster = ((ObjectRwTexturePrefix*)materialTexture)->raster;
    if (raster)
        m_Materials.dxTextures[index] = (IDirect3DTexture9*)GameRwGetRasterTexture(raster);
    m_bHasMaterials = 1;
}

// 0x000a8430
void* __cdecl ObjectApplyMaterials(void* atomic, void* object)
{
    ObjectRwAtomicPrefix* rwAtomic = (ObjectRwAtomicPrefix*)atomic;
    CObject* state = (CObject*)object;
    if (rwAtomic->object.type != ObjectRwAtomicType)
        return atomic;
    if (rwAtomic->geometry && state)
    {
        int i = 0;
        int count = rwAtomic->geometry->materialList.count;
        if (count > 16)
            count = 16;
        for (i = 0; i < count; ++i)
        {
            ObjectRwMaterialPrefix* material = rwAtomic->geometry->materialList.materials[i];
            if (!material)
                continue;
            void* texture = state->m_Materials.textures[i];
            if (texture)
            {
                material->texture = texture;
                state->m_Materials.texturesChanged = 1;
            }
            if (state->m_Materials.colors[i])
            {
                rwAtomic->geometry->flags |= ObjectRwGeometryModulateMaterialColor;
                rwAtomic->geometry->flags &= ~ObjectRwGeometryPrelit;
                material->surface.ambient = 1.0f;
                material->surface.specular = 0.0f;
                material->surface.diffuse = 1.0f;
                memcpy(&material->color, &state->m_Materials.colors[i], sizeof(material->color));
                state->m_Materials.colorsChanged = 1;
            }
        }
    }
    return rwAtomic;
}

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
    state->m_Materials.savedGeometryFlags = a->geometry->flags;
    for (int i = 0; i < count; ++i)
    {
        ObjectRwMaterialPrefix* material = a->geometry->materialList.materials[i];
        if (!material)
            continue;
        state->m_Materials.savedTextures[i] = material->texture;
        memcpy(&state->m_Materials.savedColors[i], &material->color, sizeof(material->color));
    }
    state->m_Materials.snapshotValid = 1;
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
        if (state->m_Materials.textures[i] && material->texture != state->m_Materials.savedTextures[i])
            material->texture = state->m_Materials.savedTextures[i];
        if (state->m_Materials.colorsChanged && state->m_Materials.colors[i])
            memcpy(&material->color, &state->m_Materials.savedColors[i], sizeof(material->color));
    }
    a->geometry->flags = state->m_Materials.savedGeometryFlags;
    state->m_Materials.colorsChanged = 0;
    state->m_Materials.texturesChanged = 0;
    return atomic;
}

// 0x000a87f0
void CObject::ProcessMaterials()
{
    if (!m_bHasMaterials)
        return;
    BYTE* rw = (BYTE*)GetRwObject();
    if (!rw)
        return;
    if (m_Materials.rwObject != rw)
    {
        m_Materials.snapshotValid = 0;
        void* frame = ((ObjectRwObjectPrefix*)rw)->parent;
        if (!frame)
            return;
        GameRwForAllFrameObjects(frame, ObjectSaveMaterials, this);
        m_Materials.rwObject = rw;
        m_dwMaterialPassState = 0;
        return;
    }
    g_deviceMaterialOverrideEnabled = 1;
    g_deviceMaterialOverrides = this;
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
        IDirect3DTexture9*& texture = m_Materials.renderedText[i];
        if (texture)
        {
            texture->Release();
            texture = 0;
            m_Materials.textProcessed[i] = 0;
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
    if (!rw || m_Materials.frameObjectsProcessed)
        return;
    void* frame = ((ObjectRwObjectPrefix*)rw)->parent;
    if (!frame)
        return;
    GameRwForAllFrameObjects(frame, ObjectFrameIdentity, this);
    m_Materials.frameObjectsProcessed = 1;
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
    ENTITY_TYPE* backend = m_pEntity;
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
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
    {
        GameModelInfo* info = GameGetModelInfo(m_iModelIndex);
        if (info)
            *(DWORD*)&info->flags &= ~1;
    }
}

// 0x000a8bc0
void CObject::UpdateCachedCentre()
{
    // GTA SA virtual address: excluded backend vtable 0x00863c40.
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
    {
        MATRIX4X4 matrix;
        GetMatrix(&matrix);
        VECTOR centre;
        if (GameGetModelCollisionCentre(m_iModelIndex, &centre))
            GameTransformPoint(&m_vecWorldCentre, &matrix, &centre);
        else
        {
            m_vecWorldCentre.X = matrix.pos.X;
            m_vecWorldCentre.Y = matrix.pos.Y;
            m_vecWorldCentre.Z = matrix.pos.Z;
        }
    }
}

// 0x000a8c30
void CObject::SetupLighting()
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40)
    {
        m_pEntity->dwProcessingFlags |= 0x10000000;
        DWORD table = m_pEntity->vtable;
        ENTITY_TYPE* backend = m_pEntity;
        // GTA SetupLighting(slot19); reload backend after publishing bLightObject.
        // clang-format off
        __asm {
            mov eax,table
            mov ecx,backend
            call dword ptr [eax+0x4c]
        }
        // clang-format on
        // This marks entering the call, regardless of the GTA boolean result.
        m_byteLightingPassEntered = 1;
    }
}

// 0x000a8c70
void CObject::RemoveLighting()
{
    if (m_pEntity && m_pEntity->vtable != 0x863c40 && m_byteLightingPassEntered)
    {
        DWORD table = m_pEntity->vtable;
        ENTITY_TYPE* backend = m_pEntity;
        // GTA RemoveLighting(slot20), with native callee-popped reset word1.
        // clang-format off
        __asm {
            push 1
            mov eax,table
            mov ecx,backend
            call dword ptr [eax+0x50]
        }
        // clang-format on
        m_byteLightingPassEntered = 0;
    }
}

// 0x000a8cc0
bool CObject::HasRwFrameFlag8()
{
    if (!m_pEntity || m_pEntity->vtable == 0x863c40)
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
CObject::CObject(int model, float x, float y, float z, VECTOR rotation, float drawDistance, BYTE lightingRequest, BYTE firstHour, BYTE lastHour) : CEntity()
{
    DWORD handle = 0;
    m_wAttachedVehicle = 0xffff;
    m_wAttachedObject = 0xffff;
    m_byteLightingPassRequested = lightingRequest;
    m_pEntity = 0;
    m_dwGTAId = 0;
    m_vecAttachmentOffset.X = 0;
    m_vecAttachmentOffset.Y = 0;
    m_vecAttachmentOffset.Z = 0;
    m_vecAttachmentRotation.X = 0;
    m_vecAttachmentRotation.Y = 0;
    m_vecAttachmentRotation.Z = 0;
    m_byteAttachmentRotationSync = 1;
    unknown1b4 = 0;
    m_byteLightingPassEntered = 0;
    unknownb9 = 0;
    unknownba = 0;
    m_byteCameraCollisionDisabled = 0;
    m_byteTimeVisibilityEnabled = 0;
    m_byteVisibilityStartHour = 0;
    m_byteVisibilityEndHour = 0;
    if (firstHour || lastHour)
    {
        m_byteTimeVisibilityEnabled = 1;
        m_byteVisibilityStartHour = firstHour;
        m_byteVisibilityEndHour = lastHour;
    }
    if (!GameIsModelInfoValid(model))
        model = 18631;
    GameModelInfo* info = GameGetModelInfo(model);
    m_byteDrawLast = (GameGetModelFlagsByte(model) >> 1) & 1;
    if (drawDistance != 0.0f && info && GameIsObjectModelInfo(info))
        GameSetModelDrawDistance(info, drawDistance);
    if (model < 0)
    {
        // GTA SA virtual address: native negative-model create patch.
        UnFuck((void*)0x46977f, 1);
        *(BYTE*)0x46977f = 0x75;
    }
    ScriptCommand(&g_objectCreateCommand, model, (double)x, (double)y, (double)z, &handle);
    if (model < 0)
        *(BYTE*)0x46977f = 0x7d;
    if (handle && GamePool_Object_GetAt(handle))
    {
        m_pEntity = GamePool_Object_GetAt(handle);
        m_dwGTAId = handle;
        m_byteBackendCreationMarker = 1;
        m_byteMoving = 0;
        m_fMoveSpeed = 0.0f;
        unknown1b6[0] = 0;
        m_dwLastMoveTick = 0;
        m_iModelIndex = model;
        if (GameIsObjectModelInfo(info))
        {
            m_byteUsesModelDrawDistance = 1;
            m_fStreamingDistance = GameGetModelDrawDistance(info);
        }
        else
        {
            m_byteUsesModelDrawDistance = 0;
            memcpy(&m_fStreamingDistance, &drawDistance, 4);
        }
        GetMatrix(&m_matBase);
        m_matBase.pos.X = x;
        m_matBase.pos.Y = y;
        m_matBase.pos.Z = z;
        SetMatrix(m_matBase);
        InstantRotate(&rotation);
        SetTunnelTransition();
        m_byteRenderReady = 0;
        m_dwStreamingHideCount = 0;
        m_fCollisionRadius = GameGetModelCollisionRadius(model);
        UpdateCachedCentre();
    }
    m_dwMaterialPassState = 0;
    m_Materials.frameObjectsProcessed = 0;
    m_bHasMaterials = 0;
    m_Materials.snapshotValid = 0;
    m_Materials.rwObject = 0;
    m_Materials.texturesChanged = 0;
    m_Materials.colorsChanged = 0;
    m_Materials.savedGeometryFlags = 0;
    unknown1195 = 0;
    for (int i = 0; i < 16; ++i)
    {
        m_Materials.savedTextures[i] = 0;
        m_Materials.textures[i] = 0;
        m_Materials.colors[i] = 0;
        m_Materials.savedColors[i] = 0;
        m_Materials.types[i] = 0;
        m_Materials.textProcessed[i] = 0;
        memset(&m_Materials.textInfo[i], 0, sizeof(m_Materials.textInfo[i]));
        m_Materials.text[i] = 0;
        m_Materials.dxTextures[i] = 0;
        m_Materials.renderedText[i] = 0;
    }
}

// 0x000a9020
CObject::~CObject()
{
    m_pEntity = GamePool_Object_GetAt(m_dwGTAId);
    // Native deliberately skips resource cleanup with no valid backend or on quit.
    if (!m_pEntity || m_pEntity->vtable == 0x863c40 || bQuitGame)
        return;
    if (GetRwObject())
        DeleteRwObject();
    ScriptCommand(&g_objectDestroyCommand, m_dwGTAId);
    int model = m_iModelIndex;
    if (model < 0 || !GameGetModelReferenceCount(model))
        pGame->RemoveModel(m_iModelIndex, 0);
    if (m_bHasMaterials)
    {
        ShutdownMaterialText();
        for (int i = 0; i < 16; ++i)
        {
            void** texture = &m_Materials.textures[i];
            if (*texture && *texture != g_objectSharedMaterialTexture)
            {
                GameDestroyTextDrawTexture(*texture);
                IDirect3DTexture9* raster = m_Materials.dxTextures[i];
                *texture = 0;
                if (raster)
                    m_Materials.dxTextures[i] = 0;
            }
            char** text = &m_Materials.text[i];
            if (*text)
            {
                free(*text);
                *text = 0;
            }
        }
        if (g_deviceMaterialOverrides == this)
        {
            g_deviceMaterialOverrides = 0;
            g_deviceMaterialOverrideEnabled = 0;
        }
    }
}

// 0x000a9150
void CObject::ProcessStreaming()
{
    m_byteRenderReady = 0;
    bool timeHidden = false;
    if (m_byteTimeVisibilityEnabled && !IsTimeVisible())
        timeHidden = true;
    m_fCameraDistance = GetDistanceToCamera();
    if (!(m_fCameraDistance > m_fStreamingDistance) && !timeHidden)
    {
        if (!GetRwObject())
        {
            if (!pGame->IsModelLoaded(m_iModelIndex))
            {
                pGame->RequestModel(m_iModelIndex, 2);
                return;
            }
            SetModelIndex(m_iModelIndex);
        }
        if (GetRwObject())
        {
            m_byteRenderReady = 1;
            m_dwStreamingHideCount = 0;
            ClearModelFlag0();
        }
    }
    else if (GetRwObject())
    {
        DWORD count = ++m_dwStreamingHideCount;
        if (count == 1000)
        {
            DeleteRwObject();
            m_dwStreamingHideCount = 0;
            int model = m_iModelIndex;
            if (model > 0 && !GameGetModelReferenceCount(model))
                pGame->RemoveModel(m_iModelIndex, 0);
        }
    }
}

// 0x000a9240
void CObject::Process(float elapsedSeconds)
{
    if (!m_bHasMaterials && !(m_fStreamingDistance > 300.0f) && !m_byteTimeVisibilityEnabled)
    {
        if (!GetRwObject() && pGame->FindPlayerPed()->IsInVehicle())
        {
            if (GetDistanceToCamera() < m_fStreamingDistance - 30.0f && !pGame->IsModelLoaded(m_iModelIndex))
                pGame->RequestModel(m_iModelIndex, 2);
        }
    }
    else
        ProcessStreaming();
    WORD vehicle = m_wAttachedVehicle;
    if (vehicle != 0xffff)
    {
        if (!pNetGame)
            return;
        CNetGamePools* pools = pNetGame->m_pPools;
        CVehiclePool* pool = pools->m_pVehiclePool;
        if (!pool || vehicle >= 2000 || !pool->m_bVehicleSlotState[vehicle])
            return;
        CVehicle* attached = pool->m_pVehicles[vehicle];
        if (attached && attached->CEntity::DoesExist())
            AttachToVehicle(attached);
        return;
    }
    WORD object = m_wAttachedObject;
    if (object != 0xffff)
    {
        if (!pNetGame)
            return;
        CNetGamePools* pools = pNetGame->m_pPools;
        CObjectPool* pool = pools->m_pObjectPool;
        if (!pool)
            return;
        CObject* attached = pool->GetAt(object);
        if (attached)
            AttachToObject(attached);
        return;
    }
    if (!(m_byteMoving & 1))
        return;
    MATRIX4X4 matrix;
    VECTOR old;
    float step, remaining, clockDistance, travelled;
    {
        VECTOR zero = {0, 0, 0};
        GetMatrix(&matrix);
        step = elapsedSeconds * m_fMoveSpeed;
        remaining = DistanceRemaining(&matrix);
        DWORD now = RakNet::GetTime();
        int elapsedTicks = (int)(now - m_dwMoveStartTick);
        clockDistance = ((float)elapsedTicks * 0.001f) * m_fMoveSpeed;
        m_dwLastMoveTick = now;
        old = matrix.pos;
        travelled = m_fMoveDistance - remaining;
        if (step >= remaining)
        {
            SetMoveSpeedVector(zero);
            SetTurnSpeedVector(zero);
            matrix.pos.X = m_matTarget.pos.X;
            matrix.pos.Y = m_matTarget.pos.Y;
            matrix.pos.Z = m_matTarget.pos.Z;
            if (m_byteRotationEnabled)
                GameQuaternionToMatrix(&m_quatTargetQuaternion, &matrix);
            ApplyMatrix(matrix);
            Stop();
            return;
        }
    }
    if (!(elapsedSeconds > 0.0))
        return;
    float reciprocal = 1.0f / (remaining / step);
    {
        VECTOR delta;
        delta.X = (m_matTarget.pos.X - matrix.pos.X) * reciprocal;
        delta.Y = (m_matTarget.pos.Y - matrix.pos.Y) * reciprocal;
        delta.Z = (m_matTarget.pos.Z - matrix.pos.Z) * reciprocal;
        delta.X += matrix.pos.X;
        matrix.pos.X = delta.X;
        delta.Y += matrix.pos.Y;
        matrix.pos.Y = delta.Y;
        delta.Z += matrix.pos.Z;
        matrix.pos.Z = delta.Z;
    }
    float progress = 1.0f - remaining / m_fMoveDistance;
    float remainingFraction = remaining / m_fMoveDistance;
    VECTOR speed;
    float inverseElapsed = 1.0f / elapsedSeconds;
    speed.X = (matrix.pos.X - old.X) * inverseElapsed;
    speed.Y = (matrix.pos.Y - old.Y) * inverseElapsed;
    speed.Z = (matrix.pos.Z - old.Z) * inverseElapsed;
    speed.X *= 0.02f;
    speed.Y *= 0.02f;
    speed.Z *= 0.02f;
    if (FloatOffset(clockDistance, travelled) > 0.1f)
    {
        if (clockDistance > travelled)
        {
            float correction = (clockDistance - travelled) * 0.1f + 1.0f;
            speed.X *= correction;
            speed.Y *= correction;
            speed.Z *= correction;
        }
        else if (travelled > clockDistance)
        {
            float correction = 1.0f - (travelled - clockDistance) * 0.1f;
            speed.X *= correction;
            speed.Y *= correction;
            speed.Z *= correction;
        }
    }
    SetMoveSpeedVector(speed);
    ApplyMoveSpeed();
    MATRIX4X4 current;
    if (m_byteRotationEnabled)
    {
        float x, y, z;
        GetEulerInverted(&x, &y, &z);
        float desired = m_vecTargetEuler.Z - remainingFraction * m_vecAngleDelta.Z;
        VECTOR turn;
        turn.Z = GetAngleDifference(z, desired) * 0.01f;
        turn.X = 0;
        turn.Y = 0;
        if (turn.Z > 0.001f)
            turn.Z = 0.001f;
        else if (turn.Z < (-0.001f))
            turn.Z = (-0.001f);
        SetTurnSpeedVector(turn);
        GetMatrix(&current);
        GameQuaternionSlerp(&m_quatInterpolatedQuaternion, &m_quatStartQuaternion, &m_quatTargetQuaternion, progress);
        GameQuaternionNormalize(&m_quatInterpolatedQuaternion);
        GameQuaternionToMatrix(&m_quatInterpolatedQuaternion, &current);
        ApplyMatrix(current);
    }
    else
    {
        GetMatrix(&current);
        ApplyMatrix(current);
    }
}

// 0x000a97c0
void CObject::MoveTo(float x, float y, float z, float speed, float rotationX, float rotationY, float rotationZ)
{
    MATRIX4X4 matrix;
    GetMatrix(&matrix);
    if (m_byteMoving & 1)
    {
        Stop();
        matrix.pos.X = m_matTarget.pos.X;
        matrix.pos.Y = m_matTarget.pos.Y;
        matrix.pos.Z = m_matTarget.pos.Z;
        if (m_byteRotationEnabled)
            GameQuaternionToMatrix(&m_quatTargetQuaternion, &matrix);
        ApplyMatrix(matrix);
    }
    DWORD tick = RakNet::GetTime();
    m_dwMoveStartTick = tick;
    m_matTarget.pos.X = x;
    m_matTarget.pos.Y = y;
    m_matTarget.pos.Z = z;
    m_fMoveSpeed = speed;
    m_byteMoving |= 1;
    if (rotationX > (-999.0f) && rotationY > (-999.0f) && rotationZ > (-999.0f))
    {
        m_byteRotationEnabled = 1;
        float currentX, currentY, currentZ;
        GetEulerInverted(&currentX, &currentY, &currentZ);
        m_vecTargetEuler.X = GameNormalizeAngle(rotationY);
        m_vecTargetEuler.Y = GameNormalizeAngle(rotationX);
        m_vecTargetEuler.Z = GameNormalizeAngle(rotationZ);
        m_vecAngleDelta.X = GetAngleDifference(currentX, m_vecTargetEuler.X);
        m_vecAngleDelta.Y = GetAngleDifference(currentY, m_vecTargetEuler.Y);
        m_vecAngleDelta.Z = GetAngleDifference(currentZ, m_vecTargetEuler.Z);
        Rotate(rotationX, rotationY, rotationZ);
        MATRIX4X4 rotated;
        GetMatrix(&rotated);
        GameQuaternionFromMatrix(&rotated, &m_quatStartQuaternion);
        GameQuaternionFromMatrix(&m_matTarget, &m_quatTargetQuaternion);
        GameQuaternionNormalize(&m_quatStartQuaternion);
        GameQuaternionNormalize(&m_quatTargetQuaternion);
    }
    else
        m_byteRotationEnabled = 0;
    m_fMoveDistance = GetDistanceFromPoint(m_matTarget.pos.X, m_matTarget.pos.Y, m_matTarget.pos.Z);
    if (pNetGame)
    {
        CNetGamePools* pools = pNetGame->m_pPools;
        CPlayerPool* players = pools->m_pPlayerPool;
        if (players)
            players->GetLocalPlayer()->UpdateSurfing();
    }
    ClearCollidable();
}

// 0x000a9a20
void CObject::BeforeMaterialRender()
{
    if (m_bHasMaterials && m_dwMaterialPassState)
    {
        ProcessMaterials();
        if (m_byteLightingPassRequested)
            SetupLighting();
    }
    m_dwMaterialPassState = 1;
}

// 0x000a9a60
void CObject::AfterMaterialRender()
{
    if (!m_bHasMaterials)
        return;
    if (m_byteLightingPassRequested)
        RemoveLighting();
    g_deviceMaterialOverrideEnabled = 0;
    g_deviceMaterialOverrides = 0;
    if (!m_Materials.texturesChanged && !m_Materials.colorsChanged)
        return;
    BYTE* rw = (BYTE*)GetRwObject();
    if (!rw || m_Materials.rwObject != rw)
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
        ObjectMaterialTextInfo& info = m_Materials.textInfo[i];
        if (m_Materials.textures[i] && m_Materials.types[i] == 2 && !m_Materials.textProcessed[i])
        {
            int width, height;
            if (GetMaterialSize(info.size, &width, &height))
            {
                m_Materials.renderedText[i] =
                    g_deviceMaterialText->Create(m_Materials.text[i], info.font, info.fontSize, width, height, info.fontColor, info.backgroundColor, info.bold, info.alignment);
                // Native records the attempt even if Create returned NULL.
                m_Materials.textProcessed[i] = 1;
            }
        }
    }
}

// Name follows the DL API map; original SA-MP spelling unconfirmed.
// 0x000a9b80
void CObject::Draw()
{
    // GTA SA virtual address: excluded backend vtable.
    if (!m_pEntity || m_pEntity->vtable == 0x863c40 || !GetRwObject())
        return;
    UpdateCachedCentre();
    CCamera* camera = *(CCamera**)((BYTE*)pGame + 4);
    VECTOR* centre = &m_vecWorldCentre;
    float* radius = &m_fCollisionRadius;
    if (!(camera->GetDistanceToPoint(centre) < *radius) && !GameTestCameraSphere(centre, *radius))
        return;
    if (m_byteDrawLast)
    {
        // GTA SA virtual address: native weather/render state gate.
        if (*(DWORD*)0xb72914 || (GameGetModelFlagsByte(m_iModelIndex) & 8))
            CallRwRenderStateSet(30, 0);
        else
            CallRwRenderStateSet(30, 100);
    }
    if (GameGetModelFlagsByte(m_iModelIndex) & 0x40)
        CallRwRenderStateSet(20, 2);
    else
        CallRwRenderStateSet(20, 1);
    if (m_bHasMaterials && m_dwMaterialPassState)
        ProcessMaterials();
    SetupD3DFog(1);
    if (m_bHasMaterials && m_Materials.colorsChanged)
    {
        if (m_fCameraDistance < 600.0f)
        {
            SetupLighting();
            GameRwRenderObject(GetRwObject());
            RemoveLighting();
        }
        else
            GameRwRenderObject(GetRwObject());
    }
    else if (m_fCameraDistance < 600.0f)
        Render();
    else
        GameRwRenderObject(GetRwObject());
    if (m_bHasMaterials && m_dwMaterialPassState)
        AfterMaterialRender();
    g_objectRenderFlag = 0;
    m_dwMaterialPassState = 1;
}
