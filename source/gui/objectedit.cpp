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
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <string.h>

#include <math.h>

// 0x00071600
CObjectEdit::CObjectEdit(IDirect3DDevice9* value)
{
    device = value;
    editMode = 0;
    hoveredButton = -1;
    editing = 0;
    controlsVisible = 0;
    entityType = 0;
    dragging = 0;
    axisReversed[0] = 0;
    axisReversed[1] = 0;
    axisReversed[2] = 0;
    canScale = 0;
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
    if (WorldToScreen(&point, (float*)&vertices[0]) > 1.0f)
        return 0;
    delta.x = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > 1.0f)
        return 0;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xffcc9999);
    line->End();
    delta.x = 0;
    delta.y = axisSize;
    delta.z = 0;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[0]) > 1.0f)
        return 0;
    delta.y = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > 1.0f)
        return 0;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xffcc9999);
    line->End();
    delta.x = 0;
    delta.y = 0;
    delta.z = axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[0]) > 1.0f)
        return 0;
    delta.z = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > 1.0f)
        return 0;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xffcc9999);
    line->End();
    return 1;
}

// 0x00071a30
const char* CObjectEdit::GetMaxSizeChar()
{
    return "C";
}

// 0x00071a40
const char* CObjectEdit::GetRenderChar(int axis)
{
    if (axis == 0)
    {
        if (editMode == 0)
            return "6";
        if (editMode == 1)
            return "3";
        if (editMode == 2)
            return "9";
    }
    else if (axis == 1)
    {
        if (editMode == 0)
            return "7";
        if (editMode == 1)
            return "4";
        if (editMode == 2)
            return "A";
    }
    else if (axis == 2)
    {
        if (editMode == 0)
            return "8";
        if (editMode == 1)
            return "5";
        if (editMode == 2)
            return "B";
    }
    return "0";
}

// 0x00071ae0
void CObjectEdit::CenterButtonRect(RECT* out, const POINT* center)
{
    LONG width = buttonSize.cx;
    LONG half = width / 2;
    out->left = (LONG)((DWORD)center->x - (DWORD)half);
    out->right = (LONG)(buttonSize.cx + (DWORD)out->left);
    LONG height = buttonSize.cy;
    half = height / 2;
    out->top = (LONG)((DWORD)center->y - (DWORD)half);
    out->bottom = (LONG)(buttonSize.cy + (DWORD)out->top);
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
    if (!controlsVisible)
    {
        hoveredButton = -1;
        return;
    }
    if (!g_pGame->m_nCursorMode)
    {
        hoveredButton = -1;
        return;
    }
    if (PtInRect(&buttonRects[0], point))
        hoveredButton = 0;
    else if (PtInRect(&buttonRects[1], point))
        hoveredButton = 1;
    else if (PtInRect(&buttonRects[2], point))
        hoveredButton = 2;
    else if (PtInRect(&buttonRects[3], point))
        hoveredButton = 3;
    else if (PtInRect(&buttonRects[4], point))
        hoveredButton = 4;
    else if (PtInRect(&buttonRects[5], point))
        hoveredButton = 5;
    else if (PtInRect(&buttonRects[6], point))
        hoveredButton = 10;
    else
        hoveredButton = -1;
}

// 0x00071c90
void CObjectEdit::SetEditMode(int mode)
{
    if (entityType == 1 && mode == 2)
        mode = 0;
    editMode = mode;
}

// 0x00071cb0
void CObjectEdit::ApplyAttachedChanges(int axis, float difference)
{
    int slot = attachedSlot;
    CPed* ped = g_pGame->GetPlayerPed();
    if (slot < 0 || slot >= 10 || !ped->m_accessoryOccupied[slot])
        return;
    PedAccessoryState* info = &ped->m_accessoryInfo[slot];
    if (!info)
        return;
    if (axis == 0)
    {
        if (editMode == 0)
            info->offset.x = difference * 0.1f + info->offset.x;
        else if (editMode == 1)
            info->rotation.x = GameNormalizeAngle(difference * 10.0f + info->rotation.x);
        else if (editMode == 2)
        {
            info->scale.x = difference * 0.1f + info->scale.x;
            if (info->scale.x < 0.0f)
                info->scale.x = 0.0f;
        }
    }
    else if (axis == 1)
    {
        if (editMode == 0)
            info->offset.y = difference * 0.1f + info->offset.y;
        else if (editMode == 1)
            info->rotation.y = GameNormalizeAngle(difference * 10.0f + info->rotation.y);
        else if (editMode == 2)
        {
            info->scale.y = difference * 0.1f + info->scale.y;
            if (info->scale.y < 0.0f)
                info->scale.y = 0.0f;
        }
    }
    else if (axis == 2)
    {
        if (editMode == 0)
            info->offset.z = difference * 0.1f + info->offset.z;
        else if (editMode == 1)
            info->rotation.z = GameNormalizeAngle(difference * 10.0f + info->rotation.z);
        else if (editMode == 2)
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
    mousePosition.x = x;
    mousePosition.y = y;
    SetCursorPos(x, y);
}

// 0x00071ec0
void CObjectEdit::EnterEditObject(WORD id, BOOL playerObject)
{
    editing = 1;
    entityType = 1;
    SetEditMode(0);
    objectId = id;
    this->playerObject = playerObject;
    canScale = 0;
    g_pGame->SetCursorMode(0, TRUE);
    g_pGame->m_nInputEnableWaitFrames = 0;
    g_pGame->ProcessInputEnabling();
    if (!g_pNetGame)
        return;
    CObject* object = (CObject*)g_pNetGame->GetObjectPool()->Get(id);
    if (!object)
        return;
    rotation.x = object->GetRotation()->x;
    rotation.y = object->GetRotation()->y;
    rotation.z = object->GetRotation()->z;
}

// 0x00071f80
void CObjectEdit::EnterEditAttachedObject(int index)
{
    editing = 1;
    entityType = 2;
    SetEditMode(0);
    attachedSlot = index;
    objectId = 0xffff;
    canScale = 1;
    g_pGame->SetCursorMode(0, TRUE);
    g_pGame->m_nInputEnableWaitFrames = 0;
    g_pGame->ProcessInputEnabling();
}

// 0x00071fe0
void CObjectEdit::DrawButton(int processType, RECT rect)
{
    DWORD background = 0x99222222;
    if (processType == 0)
    {
        if (hoveredButton == 0)
            background = dragging ? 0xff774444 : 0xffaaaaaa;
        largeFont->DrawTextA(0, "C", 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, GetRenderChar(0), 1, &rect, 0x105, 0xff9999cc);
        CenterButtonRect(&buttonRects[0], (const POINT*)&rect);
    }
    else if (processType == 1)
    {
        if (hoveredButton == 1)
            background = dragging ? 0xff774444 : 0xffaaaaaa;
        largeFont->DrawTextA(0, "C", 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, GetRenderChar(1), 1, &rect, 0x105, 0xffcc9999);
        CenterButtonRect(&buttonRects[1], (const POINT*)&rect);
    }
    else if (processType == 2)
    {
        if (hoveredButton == 2)
            background = dragging ? 0xff774444 : 0xffaaaaaa;
        largeFont->DrawTextA(0, "C", 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, GetRenderChar(2), 1, &rect, 0x105, 0xff99cc99);
        CenterButtonRect(&buttonRects[2], (const POINT*)&rect);
    }
    else if (processType == 3)
    {
        if (hoveredButton == 3)
            background = 0xffaaaaaa;
        if (editMode == 0)
            background = 0xff774444;
        largeFont->DrawTextA(0, "C", 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, "2", 1, &rect, 0x105, 0xff999999);
        CenterButtonRect(&buttonRects[3], (const POINT*)&rect);
    }
    else if (processType == 4)
    {
        if (hoveredButton == 4)
            background = 0xffaaaaaa;
        if (editMode == 1)
            background = 0xff774444;
        largeFont->DrawTextA(0, "C", 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, "0", 1, &rect, 0x105, 0xff999999);
        CenterButtonRect(&buttonRects[4], (const POINT*)&rect);
    }
    else if (processType == 5)
    {
        if (hoveredButton == 5)
            background = 0xffaaaaaa;
        if (editMode == 2)
            background = 0xff774444;
        largeFont->DrawTextA(0, "C", 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, "1", 1, &rect, 0x105, 0xff999999);
        CenterButtonRect(&buttonRects[5], (const POINT*)&rect);
    }
    else if (processType == 10)
    {
        if (hoveredButton == 10)
            background = 0xffaaaaaa;
        largeFont->DrawTextA(0, "C", 1, &rect, 0x105, background);
        smallFont->DrawTextA(0, "H", 1, &rect, 0x105, 0xff999999);
        CenterButtonRect(&buttonRects[6], (const POINT*)&rect);
    }
}

// 0x00072350
void CObjectEdit::SendEditEndNotification(int status)
{
    CObjectPool* pool = g_pNetGame->GetObjectPool();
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
    if (playerObject)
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
    g_pNetGame->GetRakClient()->RPC(RPC_EditObject, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00072560
void CObjectEdit::SendAttachedEditEndNotification(int status)
{
    RakNet::BitStream stream;
    int index = attachedSlot;
    CPed* ped = g_pGame->GetPlayerPed();
    // Inline native occupancy/bounds lookup; the 52-byte record remains live.
    PedAccessoryState* info = index >= 0 && index < 10 && ped->m_accessoryOccupied[index] ? &ped->m_accessoryInfo[index] : 0;
    DWORD value = status;
    stream.WriteBits((const BYTE*)&value, 32, true);
    value = attachedSlot;
    stream.WriteBits((const BYTE*)&value, 32, true);
    stream.Write((const char*)info, 52);
    g_pNetGame->GetRakClient()->RPC(RPC_EditAttachedObject, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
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
    if (entityType == 2)
        SendAttachedEditEndNotification(notify);
    if (entityType == 1)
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
    buttonSize.cx = measured.right - measured.left;
    buttonSize.cy = measured.bottom - measured.top;
    line->SetAntialias(TRUE);
    float vertices[2][2];
    CVector delta, point;
    delta.x = axisSize;
    delta.y = 0;
    delta.z = 0;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[0]) > 1.0f)
        return FALSE;
    delta.x = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > 1.0f)
        return FALSE;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xff9999cc);
    line->End();
    if (!dragging)
    {
        if (abs(vertices[0][0] - vertices[1][0]) > abs(vertices[0][1] - vertices[1][1]))
        {
            if (vertices[0][0] < vertices[1][0])
                axisReversed[0] = 1;
            else
                axisReversed[0] = 0;
            axisVertical[0] = 0;
        }
        else
        {
            if (vertices[0][1] < vertices[1][1])
                axisReversed[0] = 1;
            else
                axisReversed[0] = 0;
            axisVertical[0] = 1;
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
    if (WorldToScreen(&point, (float*)&vertices[0]) > 1.0f)
        return FALSE;
    delta.y = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > 1.0f)
        return FALSE;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xffcc9999);
    line->End();
    if (!dragging)
    {
        if (abs(vertices[0][0] - vertices[1][0]) > abs(vertices[0][1] - vertices[1][1]))
        {
            if (vertices[0][0] < vertices[1][0])
                axisReversed[1] = 1;
            else
                axisReversed[1] = 0;
            axisVertical[1] = 0;
        }
        else
        {
            if (vertices[0][1] < vertices[1][1])
                axisReversed[1] = 1;
            else
                axisReversed[1] = 0;
            axisVertical[1] = 1;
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
    if (WorldToScreen(&point, (float*)&vertices[0]) > 1.0f)
        return FALSE;
    delta.z = -axisSize;
    GameTransformPoint(&point, matrix, &delta);
    if (WorldToScreen(&point, (float*)&vertices[1]) > 1.0f)
        return FALSE;
    line->Begin();
    line->Draw((D3DXVECTOR2*)vertices, 2, 0xff99cc99);
    line->End();
    if (!dragging)
    {
        if (abs(vertices[0][0] - vertices[1][0]) > abs(vertices[0][1] - vertices[1][1]))
        {
            if (vertices[0][0] < vertices[1][0])
                axisReversed[2] = 1;
            else
                axisReversed[2] = 0;
            axisVertical[2] = 0;
        }
        else
        {
            if (vertices[0][1] < vertices[1][1])
                axisReversed[2] = 1;
            else
                axisReversed[2] = 0;
            axisVertical[2] = 1;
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
    if (canScale)
    {
        rect.left += -2 - buttonSize.cx;
        rect.right += -2 - buttonSize.cx;
        DrawButton(5, rect);
    }
    else
        ClearButtonRect(&buttonRects[5]);
    rect.left += -2 - buttonSize.cx;
    rect.right += -2 - buttonSize.cx;
    DrawButton(4, rect);
    rect.left += -2 - buttonSize.cx;
    rect.right += -2 - buttonSize.cx;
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
    CObjectPool* pool = g_pNetGame->GetObjectPool();
    CObject* object = (CObject*)pool->Get(objectId);
    if (!object)
        return;
    float x, y, z;
    object->GetEulerInverted(&x, &y, &z);
    object->ClearBackendFlag8();
    CMatrix matrix;
    memcpy(&matrix, &dragMatrix, 64);
    position = matrix.position;
    if (axis == 0)
    {
        if (editMode == 0)
        {
            delta.x = difference;
            GameTransformPoint(&position, &matrix, &delta);
            matrix.position = position;
            object->Move(position.x, position.y, position.z, 1.0f, -1000.0f, -1000.0f, -1000.0f);
        }
        else if (editMode == 1)
        {
            rotation.x = GameNormalizeAngle(difference * 10.0f + rotation.x);
            object->SetRotation(&rotation);
        }
    }
    else if (axis == 1)
    {
        if (editMode == 0)
        {
            delta.y = difference;
            GameTransformPoint(&position, &matrix, &delta);
            matrix.position = position;
            object->Move(position.x, position.y, position.z, 1.0f, -1000.0f, -1000.0f, -1000.0f);
        }
        else if (editMode == 1)
        {
            rotation.y = GameNormalizeAngle(difference * 10.0f + rotation.y);
            object->SetRotation(&rotation);
        }
    }
    else if (axis == 2)
    {
        if (editMode == 0)
        {
            delta.z = difference;
            GameTransformPoint(&position, &matrix, &delta);
            matrix.position = position;
            object->Move(position.x, position.y, position.z, 1.0f, -1000.0f, -1000.0f, -1000.0f);
        }
        else if (editMode == 1)
        {
            rotation.z = GameNormalizeAngle(difference * 10.0f + rotation.z);
            object->SetRotation(&rotation);
        }
    }
    SendEditEndNotification(2);
    memcpy(&dragMatrix, &matrix, 64);
}

// 0x00072f00
void CObjectEdit::ApplyChanges(int axis, float difference)
{
    if (entityType == 1)
        ApplyObjectChanges(axis, difference);
    else if (entityType == 2)
        ApplyAttachedChanges(axis, difference);
}

// 0x00072f20
void CObjectEdit::ProcessMouseMove()
{
    POINT point;
    BOOL vertical = FALSE;
    GetCursorPos(&point);
    int axis = hoveredButton;
    BYTE reverse = 0;
    if (axis == 0)
    {
        reverse = axisReversed[0];
        vertical = axisVertical[0];
    }
    else if (axis == 1)
    {
        reverse = axisReversed[1];
        vertical = axisVertical[1];
    }
    else if (axis == 2)
    {
        reverse = axisReversed[2];
        vertical = axisVertical[2];
    }
    int delta;
    if (editMode == 1)
    {
        if (vertical)
            goto horizontal;
    }
    else if (!vertical)
        goto horizontal;
    if (reverse)
        delta = mousePosition.y - point.y;
    else
        delta = point.y - mousePosition.y;
    goto apply;
horizontal:
    if (reverse)
        delta = mousePosition.x - point.x;
    else
        delta = point.x - mousePosition.x;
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
    if (!editing)
        return FALSE;
    if (message == WM_LBUTTONDOWN)
    {
        if (!dragging && hoveredButton != -1 && (hoveredButton == 0 || hoveredButton == 1 || hoveredButton == 2))
        {
            dragging = 1;
            GetCursorPos(&mousePosition);
            GetCursorPos(&clickPosition);
            ScreenToClient((*(HWND*)0x00c97c1c), &clickPosition);
            SetCapture((*(HWND*)0x00c97c1c));
            ((int(WINAPI*)(BOOL))g_archiveRealShowCursor)(FALSE);
            ClipCursor(0);
            CObjectPool* pool = g_pNetGame->GetObjectPool();
            CEntity* object = pool->Get(objectId);
            if (object)
                object->GetMatrix(&dragMatrix);
            return TRUE;
        }
    }
    else if (message == WM_LBUTTONUP)
    {
        if (dragging)
        {
            dragging = 0;
            ReleaseCapture();
            ((int(WINAPI*)(BOOL))g_archiveRealShowCursor)(TRUE);
            POINT point;
            if (hoveredButton == 0)
                point = *(POINT*)&buttonRects[0];
            else if (hoveredButton == 1)
                point = *(POINT*)&buttonRects[1];
            else if (hoveredButton == 2)
                point = *(POINT*)&buttonRects[2];
            else
                point = clickPosition;
            ClientToScreen((*(HWND*)0x00c97c1c), &point);
            SetCursorPos(point.x, point.y);
            TryChangeProcessType();
            return TRUE;
        }
        if (hoveredButton == 3)
        {
            SetEditMode(0);
            return TRUE;
        }
        if (hoveredButton == 4)
        {
            SetEditMode(1);
            return TRUE;
        }
        if (hoveredButton == 5)
        {
            SetEditMode(2);
            return TRUE;
        }
        if (hoveredButton == 10)
        {
            Disable(TRUE);
            return TRUE;
        }
    }
    else if (message == WM_MOUSEMOVE && dragging)
    {
        ProcessMouseMove();
        return TRUE;
    }
    return FALSE;
}

// 0x00073220
void CObjectEdit::Render()
{
    controlsVisible = 0;
    if (!editing)
        return;
    WORD leftRight, upDown;
    WORD keys = g_pGame->GetPlayerPed()->GetKeys(&leftRight, &upDown);
    if (dragging)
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
    if (entityType == 1)
    {
        CObjectPool* pool = g_pNetGame->GetObjectPool();
        CEntity* object = pool->Get(objectId);
        if (object)
        {
            object->GetMatrix(&matrix);
            if (RenderControls(&matrix, object->GetDistanceToCamera() * 0.125f))
                controlsVisible = 1;
        }
    }
    else if (entityType == 2)
    {
        CEntity* object = (CEntity*)g_pGame->GetPlayerPed()->GetAccessory(attachedSlot);
        PedAccessoryState* info = g_pGame->GetPlayerPed()->GetAccessoryInfo(attachedSlot);
        if (object)
        {
            object->GetMatrix(&matrix);
            float distance = object->GetDistanceToCamera();
            if (!editMode)
            {
                CMatrix boneMatrix;
                g_pGame->GetPlayerPed()->GetBoneMatrix(&boneMatrix, info->bone);
                matrix.up = boneMatrix.up;
                matrix.right = boneMatrix.right;
                matrix.at = boneMatrix.at;
            }
            if (RenderControls(&matrix, distance * 0.125f))
                controlsVisible = 1;
        }
    }
    if (!dragging)
        TryChangeProcessType();
}
