#include "gui/objectedit.h"

#include "d3dhook/IDirect3DDevice9Hook.h"
#include "filehooks.h"
#include "game/entity.h"
#include "game/object.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "main.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <string.h>

#if defined(MATCHING)
#include <math.h>
#if defined(MATCHING)
// asm takes these by address
#undef g_quaternionMatrixOne
extern const float g_quaternionMatrixOne;
#endif
#endif
#if !defined(MATCHING)
extern const char g_objectEditGlyphYRotation[];
extern const char g_objectEditGlyphZRotation[];
#endif
#if !defined(MATCHING)
extern const char g_objectEditGlyphDefault[];
#endif
#if !defined(MATCHING)
extern const char g_objectEditGlyphYPosition[];
#endif
#if !defined(MATCHING)
extern const char g_objectEditGlyphYScale[];
#endif
#if !defined(MATCHING)
extern const char g_objectEditGlyphSave[];
#endif
// 0x00118388
#if !defined(MATCHING)
const char g_objectEditGlyphMax[4] = "C";
#endif
#if !defined(MATCHING)
extern const char g_objectEditGlyphXScale[];
#endif
#if !defined(MATCHING)
extern const char g_objectEditGlyphZPosition[];
#endif
#if !defined(MATCHING)
extern const char g_objectEditGlyphZScale[];
#endif
// 0x0011c33c
#if !defined(MATCHING)
const char g_objectEditGlyphXRotation[4] = "3";
#endif
// 0x0011c340
#if !defined(MATCHING)
const char g_objectEditGlyphXPosition[4] = "6";
#endif
// 0x0011c344
#if !defined(MATCHING)
const char g_objectEditGlyphScale[4] = "1";
#endif
// 0x0011c310
#if !defined(MATCHING)
extern const int g_inputCommandRpcId;
#else
#define g_inputCommandRpcId (*(const int*)"2")
#endif

#if !defined(MATCHING)
// 0x00117f2c
const int g_objectEditRpc = 117;
#endif
#if !defined(MATCHING)
// 0x00117f30
const int g_objectEditAttachedRpc = 116;
#endif

// 0x00071600
CObjectEdit::CObjectEdit(IDirect3DDevice9* value)
{
    device = value;
    unknown7c = 0;
    unknown113 = 0xffffffff;
    editing = 0;
    unknown84 = 0;
    unknown78 = 0;
    flags[1] = 0;
    flags[2] = 0;
    flags[3] = 0;
    flags[4] = 0;
    flags[0] = 0;
    objectId = 0xffff;
    lastTick = GetTickCount();
    D3DXCreateLine(value, &line);
    D3DXCreateFontA(value, 22, 0, 400, 1, FALSE, SYMBOL_CHARSET, 0, 0, 0, "SAMPAUX3", &smallFont);
    D3DXCreateFontA(value, 28, 0, 400, 1, FALSE, SYMBOL_CHARSET, 0, 0, 0, "SAMPAUX3", &largeFont);
}

// 0x000716c0
float CObjectEdit::WorldToScreen(const CVector* position, float* screen)
{
    CVector point = *position;
    D3DVIEWPORT9 viewport;
    device->GetViewport(&viewport);
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DXVECTOR3 projected;
    D3DXVec3Project(&projected, (const D3DXVECTOR3*)&point, &viewport, (const D3DXMATRIX*)&g_deviceProjectionMatrix, (const D3DXMATRIX*)&g_deviceViewMatrix, &identity);
    D3DXVECTOR2 out;
    out.x = projected.x;
    out.y = projected.y;
    screen[0] = out.x;
    screen[1] = out.y;
    return projected.z;
}

// 0x000717c0
int CObjectEdit::RenderAxes(const CMatrix* matrix, float axisSize)
{
    if (!line)
        return 0;
    line->SetAntialias(TRUE);
    CVector delta, point;
    float vertices[2][2];
    delta.x = axisSize;
    delta.y = 0;
    delta.z = 0;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[0]) > g_quaternionMatrixOne)
        return 0;
    delta.x = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > g_quaternionMatrixOne)
        return 0;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xffcc9999);
    line->End();
    delta.x = 0;
    delta.y = axisSize;
    delta.z = 0;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[0]) > g_quaternionMatrixOne)
        return 0;
    delta.y = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > g_quaternionMatrixOne)
        return 0;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xffcc9999);
    line->End();
    delta.x = 0;
    delta.y = 0;
    delta.z = axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[0]) > g_quaternionMatrixOne)
        return 0;
    delta.z = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > g_quaternionMatrixOne)
        return 0;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xffcc9999);
    line->End();
    return 1;
}

// 0x00071a30
const char* CObjectEdit::GetMaxSizeChar()
{
    return g_objectEditGlyphMax;
}

// 0x00071a40
const char* CObjectEdit::GetRenderChar(int axis)
{
    if (axis == 0)
    {
        if (unknown7c == 0)
            return g_objectEditGlyphXPosition;
        if (unknown7c == 1)
            return g_objectEditGlyphXRotation;
        if (unknown7c == 2)
            return g_objectEditGlyphXScale;
    }
    else if (axis == 1)
    {
        if (unknown7c == 0)
            return g_objectEditGlyphYPosition;
        if (unknown7c == 1)
            return g_objectEditGlyphYRotation;
        if (unknown7c == 2)
            return g_objectEditGlyphYScale;
    }
    else if (axis == 2)
    {
        if (unknown7c == 0)
            return g_objectEditGlyphZPosition;
        if (unknown7c == 1)
            return g_objectEditGlyphZRotation;
        if (unknown7c == 2)
            return g_objectEditGlyphZScale;
    }
    return g_objectEditGlyphDefault;
}

// 0x00071ae0
void CObjectEdit::CenterButtonRect(RECT* out, const POINT* center)
{
    LONG width = *(LONG*)unknown00;
    LONG half = width / 2;
    out->left = (LONG)((DWORD)center->x - (DWORD)half);
    out->right = (LONG)(*(DWORD*)unknown00 + (DWORD)out->left);
    LONG height = *(LONG*)(unknown00 + 4);
    half = height / 2;
    out->top = (LONG)((DWORD)center->y - (DWORD)half);
    out->bottom = (LONG)(*(DWORD*)(unknown00 + 4) + (DWORD)out->top);
}

// 0x00071b20
void CObjectEdit::ClearButtonRect(RECT* out)
{
    out->left = 0;
    out->right = 0;
    out->top = 0;
    out->bottom = 0;
}
// 0x00071b40
void CObjectEdit::TryChangeProcessType()
{
    POINT point;
    GetCursorPos(&point);
    ScreenToClient((*(HWND*)0x00c97c1c), &point);
    if (!unknown84)
    {
        unknown113 = 0xffffffff;
        return;
    }
    if (!g_pGame->m_nCursorMode)
    {
        unknown113 = 0xffffffff;
        return;
    }
    BYTE* state = (BYTE*)this;
    if (PtInRect((RECT*)(state + 0x8), point))
        unknown113 = 0;
    else if (PtInRect((RECT*)(state + 0x18), point))
        unknown113 = 1;
    else if (PtInRect((RECT*)(state + 0x28), point))
        unknown113 = 2;
    else if (PtInRect((RECT*)(state + 0x38), point))
        unknown113 = 3;
    else if (PtInRect((RECT*)(state + 0x48), point))
        unknown113 = 4;
    else if (PtInRect((RECT*)(state + 0x58), point))
        unknown113 = 5;
    else if (PtInRect((RECT*)(state + 0x68), point))
        unknown113 = 10;
    else
        unknown113 = 0xffffffff;
}

// 0x00071c90
void CObjectEdit::SetEditMode(int mode)
{
    if (unknown78 == 1 && mode == 2)
        mode = 0;
    unknown7c = mode;
}

// 0x00071cb0
void CObjectEdit::ApplyAttachedChanges(int axis, float difference)
{
    int slot = *(int*)((BYTE*)this + 0x8a);
    CPed* ped = g_pGame->GetPlayerPed();
    if (slot < 0 || slot >= 10 || !ped->m_accessoryOccupied[slot])
        return;
    PedAccessoryState* info = &ped->m_accessoryInfo[slot];
    if (!info)
        return;
    if (axis == 0)
    {
        if (unknown7c == 0)
            info->offset.x = difference * 0.1f + info->offset.x;
        else if (unknown7c == 1)
            info->rotation.x = GameNormalizeAngle(difference * 10.0f + info->rotation.x);
        else if (unknown7c == 2)
        {
            info->scale.x = difference * 0.1f + info->scale.x;
            if (info->scale.x < 0.0f)
                info->scale.x = 0.0f;
        }
    }
    else if (axis == 1)
    {
        if (unknown7c == 0)
            info->offset.y = difference * 0.1f + info->offset.y;
        else if (unknown7c == 1)
            info->rotation.y = GameNormalizeAngle(difference * 10.0f + info->rotation.y);
        else if (unknown7c == 2)
        {
            info->scale.y = difference * 0.1f + info->scale.y;
            if (info->scale.y < 0.0f)
                info->scale.y = 0.0f;
        }
    }
    else if (axis == 2)
    {
        if (unknown7c == 0)
            info->offset.z = difference * 0.1f + info->offset.z;
        else if (unknown7c == 1)
            info->rotation.z = GameNormalizeAngle(difference * 10.0f + info->rotation.z);
        else if (unknown7c == 2)
        {
            info->scale.z = difference * 0.1f + info->scale.z;
            if (info->scale.z < 0.0f)
                info->scale.z = 0.0f;
        }
    }
}

// 0x00071e60
void CObjectEdit::ResetMousePos()
{
    RECT rect;
    GetClientRect((*(HWND*)0x00c97c1c), &rect);
    int x = (LONG)((DWORD)rect.right - (DWORD)rect.left) / 2, y = (LONG)((DWORD)rect.bottom - (DWORD)rect.top) / 2;
    BYTE* state = (BYTE*)this;
    *(int*)(state + 0xa7) = x;
    *(int*)(state + 0xab) = y;
    SetCursorPos(x, y);
}

// 0x00071ec0
void CObjectEdit::EnterEditObject(WORD id, BOOL playerObject)
{
    editing = 1;
    unknown78 = 1;
    SetEditMode(0);
    objectId = id;
    *(BOOL*)((BYTE*)this + 0x8e) = playerObject;
    flags[0] = 0;
    g_pGame->SetCursorMode(0, TRUE);
    g_pGame->m_nInputEnableWaitFrames = 0;
    g_pGame->ProcessInputEnabling();
    if (!g_pNetGame)
        return;
    BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14);
    // The original also accepts object ID 2100.
    if (id > 2100 || !*(DWORD*)(pool + 4 + id * 4))
        return;
    BYTE* object = *(BYTE**)(pool + 0x20d4 + id * 4);
    if (!object)
        return;
    CVector* saved = (CVector*)((BYTE*)this + 0x92);
    saved->x = ((CObject*)object)->GetRotation()->x;
    saved->y = ((CObject*)object)->GetRotation()->y;
    saved->z = ((CObject*)object)->GetRotation()->z;
}

// 0x00071f80
void CObjectEdit::EnterEditAttachedObject(int index)
{
    editing = 1;
    unknown78 = 2;
    SetEditMode(0);
    *(int*)((BYTE*)this + 0x8a) = index;
    objectId = 0xffff;
    flags[0] = 1;
    g_pGame->SetCursorMode(0, TRUE);
    g_pGame->m_nInputEnableWaitFrames = 0;
    g_pGame->ProcessInputEnabling();
}

// Also used as the string "2" by the native editor; share the existing RPC storage.
// 0x00071fe0
void CObjectEdit::DrawButton(int processType, RECT rect)
{
    DWORD background = 0x99222222;
    if (processType == 0)
    {
        if (unknown113 == 0)
            background = flags[1] ? 0xff774444 : 0xffaaaaaa;
        largeFont->DrawTextA(0, g_objectEditGlyphMax, 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, GetRenderChar(0), 1, &rect, 0x105, 0xff9999cc);
        CenterButtonRect((RECT*)((BYTE*)this + 0x8), (const POINT*)&rect);
    }
    else if (processType == 1)
    {
        if (unknown113 == 1)
            background = flags[1] ? 0xff774444 : 0xffaaaaaa;
        largeFont->DrawTextA(0, g_objectEditGlyphMax, 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, GetRenderChar(1), 1, &rect, 0x105, 0xffcc9999);
        CenterButtonRect((RECT*)((BYTE*)this + 0x18), (const POINT*)&rect);
    }
    else if (processType == 2)
    {
        if (unknown113 == 2)
            background = flags[1] ? 0xff774444 : 0xffaaaaaa;
        largeFont->DrawTextA(0, g_objectEditGlyphMax, 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, GetRenderChar(2), 1, &rect, 0x105, 0xff99cc99);
        CenterButtonRect((RECT*)((BYTE*)this + 0x28), (const POINT*)&rect);
    }
    else if (processType == 3)
    {
        if (unknown113 == 3)
            background = 0xffaaaaaa;
        if (unknown7c == 0)
            background = 0xff774444;
        largeFont->DrawTextA(0, g_objectEditGlyphMax, 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, (const char*)&g_inputCommandRpcId, 1, &rect, 0x105, 0xff999999);
        CenterButtonRect((RECT*)((BYTE*)this + 0x38), (const POINT*)&rect);
    }
    else if (processType == 4)
    {
        if (unknown113 == 4)
            background = 0xffaaaaaa;
        if (unknown7c == 1)
            background = 0xff774444;
        largeFont->DrawTextA(0, g_objectEditGlyphMax, 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, g_objectEditGlyphDefault, 1, &rect, 0x105, 0xff999999);
        CenterButtonRect((RECT*)((BYTE*)this + 0x48), (const POINT*)&rect);
    }
    else if (processType == 5)
    {
        if (unknown113 == 5)
            background = 0xffaaaaaa;
        if (unknown7c == 2)
            background = 0xff774444;
        largeFont->DrawTextA(0, g_objectEditGlyphMax, 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, g_objectEditGlyphScale, 1, &rect, 0x105, 0xff999999);
        CenterButtonRect((RECT*)((BYTE*)this + 0x58), (const POINT*)&rect);
    }
    else if (processType == 10)
    {
        if (unknown113 == 10)
            background = 0xffaaaaaa;
        largeFont->DrawTextA(0, g_objectEditGlyphMax, 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, g_objectEditGlyphSave, 1, &rect, 0x105, 0xff999999);
        CenterButtonRect((RECT*)((BYTE*)this + 0x68), (const POINT*)&rect);
    }
}

// 0x00072350
void CObjectEdit::SendEditEndNotification(int status)
{
    CObjectPool* pool = *(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14);
    CEntity* object = pool->Get(objectId);
    if (!object)
        return;
    if (status == 2 && (LONG)(GetTickCount() - lastTick) < 250)
        return;
    lastTick = GetTickCount();
    float rx = rotation.x, ry = rotation.y, rz = rotation.z;
    CMatrix matrix;
    object->GetMatrix(&matrix);
    RakNet::BitStream stream;
    if (*(DWORD*)((BYTE*)this + 0x8e))
        stream.Write1();
    else
        stream.Write0();
    {
        WORD value = objectId;
        stream.WriteBits((const BYTE*)&value, 16, true);
    }
    {
        int value = status;
        stream.WriteBits((const BYTE*)&value, 32, true);
    }
    {
        float value = matrix.position.x;
        stream.WriteBits((const BYTE*)&value, 32, true);
    }
    {
        float value = matrix.position.y;
        stream.WriteBits((const BYTE*)&value, 32, true);
    }
    {
        float value = matrix.position.z;
        stream.WriteBits((const BYTE*)&value, 32, true);
    }
    {
        float value = rx;
        stream.WriteBits((const BYTE*)&value, 32, true);
    }
    {
        float value = ry;
        stream.WriteBits((const BYTE*)&value, 32, true);
    }
    {
        float value = rz;
        stream.WriteBits((const BYTE*)&value, 32, true);
    }
    (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC((int*)&g_objectEditRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00072560
void CObjectEdit::SendAttachedEditEndNotification(int status)
{
    RakNet::BitStream stream;
    int index = *(int*)((BYTE*)this + 0x8a);
    CPed* ped = g_pGame->GetPlayerPed();
    // Inline native occupancy/bounds lookup; the 52-byte record remains live.
    PedAccessoryState* info = index >= 0 && index < 10 && ped->m_accessoryOccupied[index] ? &ped->m_accessoryInfo[index] : 0;
    DWORD value = status;
    stream.WriteBits((const BYTE*)&value, 32, true);
    value = *(DWORD*)((BYTE*)this + 0x8a);
    stream.WriteBits((const BYTE*)&value, 32, true);
    stream.Write((const char*)info, 52);
    (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC((int*)&g_objectEditAttachedRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00072660
void CObjectEdit::Disable(BOOL send)
{
    BOOL notify = FALSE;
    if (send)
        notify = TRUE;
    editing = 0;
    g_pGame->SetCursorMode(0, TRUE);
    if (g_pInput->m_bEnabled)
    {
        g_pInput->Close();
        g_pInput->Open();
    }
    if (unknown78 == 2)
        SendAttachedEditEndNotification(notify);
    if (unknown78 == 1)
        SendEditEndNotification(notify);
}

// 0x000726d0
BOOL CObjectEdit::RenderControlsForObject(const CMatrix* matrix, float axisSize)
{
    if (!line)
        return FALSE;
    RECT measured;
    if (largeFont)
        largeFont->DrawTextA(0, GetMaxSizeChar(), -1, &measured, 0x505, 0xff000000);
    *(DWORD*)unknown00 = measured.right - measured.left;
    *(DWORD*)(unknown00 + 4) = measured.bottom - measured.top;
    line->SetAntialias(TRUE);
    float vertices[2][2];
    CVector delta, point;
    delta.x = axisSize;
    delta.y = 0;
    delta.z = 0;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[0]) > g_quaternionMatrixOne)
        return FALSE;
    delta.x = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > g_quaternionMatrixOne)
        return FALSE;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xff9999cc);
    line->End();
    if (!flags[1])
    {
        if (abs(vertices[0][0] - vertices[1][0]) > abs(vertices[0][1] - vertices[1][1]))
        {
            if (vertices[0][0] < vertices[1][0])
                flags[2 + 0] = 1;
            else
                flags[2 + 0] = 0;
            *(DWORD*)((BYTE*)this + 0xb7) = 0;
        }
        else
        {
            if (vertices[0][1] < vertices[1][1])
                flags[2 + 0] = 1;
            else
                flags[2 + 0] = 0;
            *(DWORD*)((BYTE*)this + 0xb7) = 1;
        }
    }
    {
        LONG x = (LONG)vertices[0][0], y = (LONG)vertices[0][1];
        RECT rect;
        rect.left = x;
        rect.top = y;
        rect.right = rect.left + 1;
        rect.bottom = rect.top + 1;
        DrawButton(0, rect);
    }
    delta.x = 0;
    delta.y = axisSize;
    delta.z = 0;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[0]) > g_quaternionMatrixOne)
        return FALSE;
    delta.y = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > g_quaternionMatrixOne)
        return FALSE;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xffcc9999);
    line->End();
    if (!flags[1])
    {
        if (abs(vertices[0][0] - vertices[1][0]) > abs(vertices[0][1] - vertices[1][1]))
        {
            if (vertices[0][0] < vertices[1][0])
                flags[2 + 1] = 1;
            else
                flags[2 + 1] = 0;
            *(DWORD*)((BYTE*)this + 0xbb) = 0;
        }
        else
        {
            if (vertices[0][1] < vertices[1][1])
                flags[2 + 1] = 1;
            else
                flags[2 + 1] = 0;
            *(DWORD*)((BYTE*)this + 0xbb) = 1;
        }
    }
    {
        LONG x = (LONG)vertices[0][0], y = (LONG)vertices[0][1];
        RECT rect;
        rect.left = x;
        rect.top = y;
        rect.right = rect.left + 1;
        rect.bottom = rect.top + 1;
        DrawButton(1, rect);
    }
    delta.x = 0;
    delta.y = 0;
    delta.z = axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[0]) > g_quaternionMatrixOne)
        return FALSE;
    delta.z = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > g_quaternionMatrixOne)
        return FALSE;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xff99cc99);
    line->End();
    if (!flags[1])
    {
        if (abs(vertices[0][0] - vertices[1][0]) > abs(vertices[0][1] - vertices[1][1]))
        {
            if (vertices[0][0] < vertices[1][0])
                flags[2 + 2] = 1;
            else
                flags[2 + 2] = 0;
            *(DWORD*)((BYTE*)this + 0xbf) = 0;
        }
        else
        {
            if (vertices[0][1] < vertices[1][1])
                flags[2 + 2] = 1;
            else
                flags[2 + 2] = 0;
            *(DWORD*)((BYTE*)this + 0xbf) = 1;
        }
    }
    {
        LONG x = (LONG)vertices[0][0], y = (LONG)vertices[0][1];
        RECT rect;
        rect.left = x;
        rect.top = y;
        rect.right = rect.left + 1;
        rect.bottom = rect.top + 1;
        DrawButton(2, rect);
    }
    LONG x = (LONG)vertices[1][0], y = (LONG)vertices[1][1];
    RECT rect;
    rect.left = x;
    rect.top = y;
    rect.right = rect.left + 1;
    rect.bottom = rect.top + 1;
    DrawButton(10, rect);
    if (flags[0])
    {
        rect.left += -2 - *(int*)unknown00;
        rect.right += -2 - *(int*)unknown00;
        DrawButton(5, rect);
    }
    else
        ClearButtonRect((RECT*)((BYTE*)this + 0x58));
    rect.left += -2 - *(int*)unknown00;
    rect.right += -2 - *(int*)unknown00;
    DrawButton(4, rect);
    rect.left += -2 - *(int*)unknown00;
    rect.right += -2 - *(int*)unknown00;
    DrawButton(3, rect);
    return TRUE;
}

// 0x00072ca0
BOOL CObjectEdit::RenderControls(const CMatrix* matrix, float axisSize)
{
    return RenderControlsForObject(matrix, axisSize);
}

// 0x00072cb0
void CObjectEdit::ApplyObjectChanges(int axis, float difference)
{
    CVector position = {0, 0, 0};
    CVector delta = {0, 0, 0};
    CObjectPool* pool = *(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14);
    CObject* object = (CObject*)pool->Get(objectId);
    if (!object)
        return;
    float x, y, z;
    object->GetEulerInverted(&x, &y, &z);
    object->ClearBackendFlag8();
    CMatrix matrix;
    memcpy(&matrix, (BYTE*)this + 0xc3, 64);
    position = matrix.position;
    if (axis == 0)
    {
        if (unknown7c == 0)
        {
            delta.x = difference;
            GameTransformPoint(&position, &matrix, &delta);
            matrix.position = position;
            object->Move(position.x, position.y, position.z, 1.0f, -1000.0f, -1000.0f, -1000.0f);
        }
        else if (unknown7c == 1)
        {
            rotation.x = GameNormalizeAngle(difference * 10.0f + rotation.x);
            object->SetRotation(&rotation);
        }
    }
    else if (axis == 1)
    {
        if (unknown7c == 0)
        {
            delta.y = difference;
            GameTransformPoint(&position, &matrix, &delta);
            matrix.position = position;
            object->Move(position.x, position.y, position.z, 1.0f, -1000.0f, -1000.0f, -1000.0f);
        }
        else if (unknown7c == 1)
        {
            rotation.y = GameNormalizeAngle(difference * 10.0f + rotation.y);
            object->SetRotation(&rotation);
        }
    }
    else if (axis == 2)
    {
        if (unknown7c == 0)
        {
            delta.z = difference;
            GameTransformPoint(&position, &matrix, &delta);
            matrix.position = position;
            object->Move(position.x, position.y, position.z, 1.0f, -1000.0f, -1000.0f, -1000.0f);
        }
        else if (unknown7c == 1)
        {
            rotation.z = GameNormalizeAngle(difference * 10.0f + rotation.z);
            object->SetRotation(&rotation);
        }
    }
    SendEditEndNotification(2);
    memcpy((BYTE*)this + 0xc3, &matrix, 64);
}

// 0x00072f00
void CObjectEdit::ApplyChanges(int axis, float difference)
{
    if (unknown78 == 1)
        ApplyObjectChanges(axis, difference);
    else if (unknown78 == 2)
        ApplyAttachedChanges(axis, difference);
}

// 0x00072f20
void CObjectEdit::ProcessMouseMove()
{
    POINT point;
    DWORD vertical = 0;
    GetCursorPos(&point);
    BYTE* state = (BYTE*)this;
    int axis = (int)unknown113;
    BYTE reverse = 0;
    if (axis == 0)
    {
        reverse = state[0xa4];
        vertical = *(DWORD*)(state + 0xb7);
    }
    else if (axis == 1)
    {
        reverse = state[0xa5];
        vertical = *(DWORD*)(state + 0xbb);
    }
    else if (axis == 2)
    {
        reverse = state[0xa6];
        vertical = *(DWORD*)(state + 0xbf);
    }
    int delta;
    if (unknown7c == 1)
    {
        if (vertical)
            goto horizontal;
    }
    else if (!vertical)
        goto horizontal;
    if (reverse)
        delta = *(int*)(state + 0xab) - point.y;
    else
        delta = point.y - *(int*)(state + 0xab);
    goto apply;
horizontal:
    if (reverse)
        delta = *(int*)(state + 0xa7) - point.x;
    else
        delta = point.x - *(int*)(state + 0xa7);
apply:
    if (delta)
    {
        ApplyChanges(axis, (float)delta * 0.01f);
        ResetMousePos();
    }
}

// 0x00072ff0
BOOL CObjectEdit::MsgProc(UINT message, WPARAM, LPARAM)
{
    BYTE* state = (BYTE*)this;
    if (!editing)
        return FALSE;
    if (message == WM_LBUTTONDOWN)
    {
        if (!state[0xa3] && unknown113 != -1 && (unknown113 == 0 || unknown113 == 1 || unknown113 == 2))
        {
            state[0xa3] = 1;
            GetCursorPos((POINT*)(state + 0xa7));
            GetCursorPos((POINT*)(state + 0xaf));
            ScreenToClient((*(HWND*)0x00c97c1c), (POINT*)(state + 0xaf));
            SetCapture((*(HWND*)0x00c97c1c));
            ((int(WINAPI*)(BOOL))g_archiveRealShowCursor)(FALSE);
            ClipCursor(0);
            CObjectPool* pool = *(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14);
            CEntity* object = pool->Get(objectId);
            if (object)
                object->GetMatrix((CMatrix*)(state + 0xc3));
            return TRUE;
        }
    }
    else if (message == WM_LBUTTONUP)
    {
        if (state[0xa3])
        {
            state[0xa3] = 0;
            ReleaseCapture();
            ((int(WINAPI*)(BOOL))g_archiveRealShowCursor)(TRUE);
            POINT point;
            if (unknown113 == 0)
                point = *(POINT*)(state + 8);
            else if (unknown113 == 1)
                point = *(POINT*)(state + 0x18);
            else if (unknown113 == 2)
                point = *(POINT*)(state + 0x28);
            else
                point = *(POINT*)(state + 0xaf);
            ClientToScreen((*(HWND*)0x00c97c1c), &point);
            SetCursorPos(point.x, point.y);
            TryChangeProcessType();
            return TRUE;
        }
        if (unknown113 == 3)
        {
            SetEditMode(0);
            return TRUE;
        }
        if (unknown113 == 4)
        {
            SetEditMode(1);
            return TRUE;
        }
        if (unknown113 == 5)
        {
            SetEditMode(2);
            return TRUE;
        }
        if (unknown113 == 10)
        {
            Disable(TRUE);
            return TRUE;
        }
    }
    else if (message == WM_MOUSEMOVE && state[0xa3])
    {
        ProcessMouseMove();
        return TRUE;
    }
    return FALSE;
}

// 0x00073220
void CObjectEdit::Render()
{
    unknown84 = 0;
    if (!editing)
        return;
    WORD leftRight, upDown;
    WORD keys = g_pGame->GetPlayerPed()->GetKeys(&leftRight, &upDown);
    if (flags[1])
        g_gameD3DDevice->ShowCursor(FALSE);
    else if (keys & 8)
        g_pGame->SetCursorMode(0, TRUE);
    else
    {
        g_gameD3DDevice->ShowCursor(TRUE);
        g_pGame->SetCursorMode(3, TRUE);
    }
    if (!g_pNetGame)
        return;
    CMatrix matrix;
    if (unknown78 == 1)
    {
        CObjectPool* pool = *(CObjectPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14);
        CEntity* object = pool->Get(objectId);
        if (object)
        {
            object->GetMatrix(&matrix);
            if (RenderControls(&matrix, object->GetDistanceToCamera() * 0.125f))
                unknown84 = 1;
        }
    }
    else if (unknown78 == 2)
    {
        CEntity* object = (CEntity*)g_pGame->GetPlayerPed()->GetAccessory(*(int*)((BYTE*)this + 0x8a));
        PedAccessoryState* info = g_pGame->GetPlayerPed()->GetAccessoryInfo(*(int*)((BYTE*)this + 0x8a));
        if (object)
        {
            object->GetMatrix(&matrix);
            float distance = object->GetDistanceToCamera();
            if (!unknown7c)
            {
                CMatrix boneMatrix;
                g_pGame->GetPlayerPed()->GetBoneMatrix(&boneMatrix, info->bone);
                matrix.up = boneMatrix.up;
                matrix.right = boneMatrix.right;
                matrix.at = boneMatrix.at;
            }
            if (RenderControls(&matrix, distance * 0.125f))
                unknown84 = 1;
        }
    }
    if (!flags[1])
        TryChangeProcessType();
}
