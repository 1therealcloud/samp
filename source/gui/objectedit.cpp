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
// 0x00118388
const char g_objectEditGlyphMax[4] = "C";
// 0x0011c340
const char g_objectEditGlyphXPosition[4] = "6";
// 0x0011c33c
const char g_objectEditGlyphXRotation[4] = "3";
// 0x00118394
const char g_objectEditGlyphXScale[4] = "9";
// 0x00118304
const char g_objectEditGlyphYPosition[4] = "7";
// 0x00117880
const char g_objectEditGlyphYRotation[4] = "4";
// 0x00118308
const char g_objectEditGlyphYScale[4] = "A";
// 0x001183e0
const char g_objectEditGlyphZPosition[4] = "8";
// 0x00117950
const char g_objectEditGlyphZRotation[4] = "5";
// 0x001184c0
const char g_objectEditGlyphZScale[4] = "B";
// 0x001182d8
const char g_objectEditGlyphDefault[4] = "0";
// 0x0011c310
extern int g_inputCommandRpcId;
// 0x0011c344
const char g_objectEditGlyphScale[4] = "1";
// 0x00118350
const char g_objectEditGlyphSave[4] = "H";

// 0x0011c768
const float g_objectEditDistanceScale = 0.125f;
// 0x00117f2c
int g_objectEditRpc = 117;
// 0x00117f30
int g_objectEditAttachedRpc = 116;

// 0x00072ff0
BOOL CObjectEdit::MsgProc(UINT message, WPARAM, LPARAM)
{
    BYTE* state = (BYTE*)this;
    if (!unknown80)
        return FALSE;
    if (message == WM_LBUTTONDOWN)
    {
        DWORD type = unknown113;
        if (!state[0xa3] && (type == 0 || type == 1 || type == 2))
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

// 0x00071600
CObjectEdit::CObjectEdit(IDirect3DDevice9* value)
{
    device = value;
    unknown7c = 0;
    unknown113 = 0xffffffff;
    unknown80 = 0;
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
    screen[0] = projected.x;
    screen[1] = projected.y;
    return projected.z;
}

// 0x000717c0
int CObjectEdit::RenderAxes(const CMatrix* matrix, float axisSize)
{
    if (!line)
        return 0;
    line->SetAntialias(TRUE);
    CVector delta, point;
    D3DXVECTOR2 vertices[2];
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
    line->Draw(vertices, 2, 0xffcc9999);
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
    line->Draw(vertices, 2, 0xffcc9999);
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
    line->Draw(vertices, 2, 0xffcc9999);
    line->End();
    return 1;
}

// 0x000739e0
void __cdecl ObjectEditBuildCursorRay(float rayLength, CVector* origin, CVector* end)
{
    IDirect3DSurface9* surface = 0;
    D3DSURFACE_DESC description;
    g_gameD3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &surface);
    surface->GetDesc(&description);
    surface->Release();
    POINT point;
    GetCursorPos(&point);
    ScreenToClient((*(HWND*)0x00c97c1c), &point);
    const D3DXMATRIX* projection = (const D3DXMATRIX*)&g_deviceProjectionMatrix;
    D3DXVECTOR3 v;
    v.x = (((2.0f * point.x) / description.Width) - 1) / projection->_11;
    v.y = -(((2.0f * point.y) / description.Height) - 1) / projection->_22;
    v.z = 1.0f;
    D3DXMATRIX worldView = *(const D3DXMATRIX*)&g_deviceWorldMatrix * *(const D3DXMATRIX*)&g_deviceViewMatrix;
    D3DXMATRIX m;
    D3DXMatrixInverse(&m, 0, &worldView);
    end->x = v.x * m._11 + v.y * m._21 + v.z * m._31;
    end->y = v.x * m._12 + v.y * m._22 + v.z * m._32;
    end->z = v.x * m._13 + v.y * m._23 + v.z * m._33;
    origin->x = m._41;
    origin->y = m._42;
    origin->z = m._43;
    end->x = rayLength * end->x + origin->x;
    end->y = rayLength * end->y + origin->y;
    end->z = rayLength * end->z + origin->z;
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

// 0x00071ec0
void CObjectEdit::EnterEditObject(WORD id, BOOL playerObject)
{
    unknown80 = 1;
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
    *(DWORD*)((BYTE*)this + 0x92) = *(DWORD*)(object + 0xad);
    *(DWORD*)((BYTE*)this + 0x96) = *(DWORD*)(object + 0xb1);
    *(DWORD*)((BYTE*)this + 0x9a) = *(DWORD*)(object + 0xb5);
}

// 0x00071f80
void CObjectEdit::EnterEditAttachedObject(int index)
{
    unknown80 = 1;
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

// 0x000726d0
BOOL CObjectEdit::RenderControlsForObject(const CMatrix* matrix, float axisSize)
{
    if (!line)
        return FALSE;
    RECT measured; // Native does not initialize this, including the null-font path.
    if (largeFont)
        largeFont->DrawTextA(0, GetMaxSizeChar(), -1, &measured, 0x505, 0xff000000);
    *(DWORD*)unknown00 = (DWORD)measured.right - (DWORD)measured.left;
    *(DWORD*)(unknown00 + 4) = (DWORD)measured.bottom - (DWORD)measured.top;
    line->SetAntialias(TRUE);
    D3DXVECTOR2 vertices[2];
    const DWORD colors[3] = {0xff9999cc, 0xffcc9999, 0xff99cc99};
    float negativeSize;
    for (int axis = 0; axis < 3; axis++)
    {
        CVector delta = {0, 0, 0}, point;
        memcpy((float*)&delta + axis, &axisSize, 4);
        GameTransformPoint(&point, matrix, &delta);
        const CVector* position = &point;
        float* screen = (float*)&vertices[0];
        BYTE visible;
        // clang-format off
        __asm {
            push screen
            push position
            mov ecx,this
            call CObjectEdit::WorldToScreen
            fcomp g_quaternionMatrixOne
            fnstsw ax
            test ah,41h
            setnz visible
        }
        // clang-format on
        if (!visible) return FALSE;
        if (axis == 0)
        {
            // clang-format off
            __asm {
                fld axisSize
                fchs
                fstp negativeSize
            }
            // clang-format on
        }
        memcpy((float*)&delta + axis, &negativeSize, 4);
        GameTransformPoint(&point, matrix, &delta);
        screen = (float*)&vertices[1];
        // clang-format off
        __asm {
            push screen
            push position
            mov ecx,this
            call CObjectEdit::WorldToScreen
            fcomp g_quaternionMatrixOne
            fnstsw ax
            test ah,41h
            setnz visible
        }
        // clang-format on
        if (!visible) return FALSE;
        line->Begin();
        line->Draw(vertices, 2, colors[axis]);
        line->End();
        if (!flags[1])
        {
            float* values = (float*)vertices;
            BYTE horizontal, reverse;
            // clang-format off
            // Keep differences extended; unordered/tied magnitudes choose vertical.
            __asm {
                mov ecx,values
                fld dword ptr [ecx]
                fsub dword ptr [ecx+8]
                fabs
                fld dword ptr [ecx+4]
                fsub dword ptr [ecx+12]
                fabs
                fcompp
                fnstsw ax
                test ah,5
                setnp horizontal
            }
            // clang-format on
            float* coordinate = values + (horizontal ? 0 : 1);
            // clang-format off
            __asm {
                mov ecx,coordinate
                fld dword ptr [ecx]
                fcomp dword ptr [ecx+8]
                fnstsw ax
                test ah,5
                setnp reverse
            }
            // clang-format on
            *((BYTE*)this + 0xa4 + axis) = reverse;
            *(DWORD*)((BYTE*)this + 0xb7 + axis * 4) = horizontal ? 0 : 1;
        }
        LONG x = (LONG)vertices[0].x, y = (LONG)vertices[0].y;
        RECT rect = {x, y, (LONG)((DWORD)x + 1), (LONG)((DWORD)y + 1)};
        DrawButton(axis, rect);
    }
    LONG x = (LONG)vertices[1].x, y = (LONG)vertices[1].y;
    RECT rect = {x, y, (LONG)((DWORD)x + 1), (LONG)((DWORD)y + 1)};
    DrawButton(10, rect);
    if (flags[0])
    {
        DWORD shift = 0xfffffffe - *(DWORD*)unknown00;
        rect.left = (LONG)((DWORD)rect.left + shift);
        rect.right = (LONG)((DWORD)rect.right + shift);
        DrawButton(5, rect);
    }
    else
        ClearButtonRect((RECT*)((BYTE*)this + 0x58));
    DWORD shift = 0xfffffffe - *(DWORD*)unknown00;
    rect.left = (LONG)((DWORD)rect.left + shift);
    rect.right = (LONG)((DWORD)rect.right + shift);
    DrawButton(4, rect);
    shift = 0xfffffffe - *(DWORD*)unknown00;
    rect.left = (LONG)((DWORD)rect.left + shift);
    rect.right = (LONG)((DWORD)rect.right + shift);
    DrawButton(3, rect);
    return TRUE;
}

// 0x00072ca0
BOOL CObjectEdit::RenderControls(const CMatrix* matrix, float axisSize)
{
    return RenderControlsForObject(matrix, axisSize);
}

// 0x00073220
void CObjectEdit::Render()
{
    unknown84 = 0;
    if (!unknown80)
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
    if (unknown78 == 1)
    {
        WORD id = objectId;
        BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14);
        if (id <= 2100 && *(DWORD*)(pool + 4 + id * 4))
        {
            CEntity* object = *(CEntity**)(pool + 0x20d4 + id * 4);
            if (object)
            {
                CMatrix matrix;
                object->GetMatrix(&matrix);
                float distance;
                // clang-format off
                __asm {
                    mov ecx,object
                    call CEntity::GetDistanceToCamera
                    fmul g_objectEditDistanceScale
                    fstp distance
                }
                // clang-format on
                if (RenderControls(&matrix, distance)) unknown84 = 1;
            }
        }
    }
    else if (unknown78 == 2)
    {
        int index = *(int*)((BYTE*)this + 0x8a);
        CEntity* object = (CEntity*)g_pGame->GetPlayerPed()->GetAccessory(index);
        // Reload the index and player after the first call, even when object is null.
        PedAccessoryState* info = g_pGame->GetPlayerPed()->GetAccessoryInfo(*(int*)((BYTE*)this + 0x8a));
        if (object)
        {
            CMatrix matrix;
            object->GetMatrix(&matrix);
            float distance;
            // clang-format off
            __asm {
                mov ecx,object
                call CEntity::GetDistanceToCamera
                fstp distance
            }
            // clang-format on
            if (!unknown7c)
            {
                CMatrix boneMatrix;
                g_pGame->GetPlayerPed()->GetBoneMatrix(&boneMatrix, *(int*)((BYTE*)info + 4));
                // Preserve matrix position and all three untouched padding DWORDs.
                memcpy(&matrix.up, &boneMatrix.up, 12);
                memcpy(&matrix.right, &boneMatrix.right, 12);
                memcpy(&matrix.at, &boneMatrix.at, 12);
            }
            // clang-format off
            __asm {
                fld distance
                fmul g_objectEditDistanceScale
                fstp distance
            }
            // clang-format on
            if (RenderControls(&matrix, distance)) unknown84 = 1;
        }
    }
    if (!flags[1])
        TryChangeProcessType();
}

// 0x00072350
void CObjectEdit::SendEditEndNotification(int status)
{
    BYTE* pool = *(BYTE**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 0x14);
    WORD id = objectId;
    if (id > 2100 || !*(DWORD*)(pool + 4 + id * 4))
        return;
    CEntity* object = *(CEntity**)(pool + 0x20d4 + id * 4);
    if (!object)
        return;
    if (status == 2 && (LONG)(GetTickCount() - lastTick) < 250)
        return;
    DWORD tick = GetTickCount();
    DWORD rotation[3];
    rotation[0] = *(DWORD*)((BYTE*)this + 0x92);
    rotation[2] = *(DWORD*)((BYTE*)this + 0x9a);
    lastTick = tick;
    rotation[1] = *(DWORD*)((BYTE*)this + 0x96);
    CMatrix matrix;
    object->GetMatrix(&matrix);
    RakNet::BitStream stream;
    if (*(DWORD*)((BYTE*)this + 0x8e))
        stream.Write1();
    else
        stream.Write0();
    DWORD value = objectId;
    stream.WriteBits((const BYTE*)&value, 16, true);
    value = status;
    stream.WriteBits((const BYTE*)&value, 32, true);
    memcpy(&value, &matrix.position.x, 4);
    stream.WriteBits((const BYTE*)&value, 32, true);
    memcpy(&value, &matrix.position.y, 4);
    stream.WriteBits((const BYTE*)&value, 32, true);
    memcpy(&value, &matrix.position.z, 4);
    stream.WriteBits((const BYTE*)&value, 32, true);
    value = rotation[0];
    stream.WriteBits((const BYTE*)&value, 32, true);
    value = rotation[1];
    stream.WriteBits((const BYTE*)&value, 32, true);
    value = rotation[2];
    stream.WriteBits((const BYTE*)&value, 32, true);
    (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC(&g_objectEditRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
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
    (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC(&g_objectEditAttachedRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00072660
void CObjectEdit::Disable(BOOL send)
{
    BOOL notify = FALSE;
    if (send)
        notify = TRUE;
    unknown80 = 0;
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

// 0x00002ea0
DWORD __fastcall NativeReadDword0080(const void* object)
{
    return *(const DWORD*)((const BYTE*)object + 0x80);
}
