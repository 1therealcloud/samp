#include "gui/objectselection.h"

#include "game/playerped.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "gui/objectedit.h"
#include "main.h"
#include "net/objectpool.h"
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <string.h>

// 0x0006d440
CObjectSelection::CObjectSelection()
{
    enabled = 0;
    objectId = 0xffff;
}

// 0x0006d450
WORD CObjectSelection::DefineObject()
{
    if (!pNetGame)
        return 0xffff;
    VECTOR origin, end;
    ObjectEditBuildCursorRay(150.0f, &origin, &end);
    // Reload the network/pool globals after the cursor-ray helper.
    CObjectPool* pool = pNetGame->GetObjectPool();
    return pool->FindInRay(150.0f, &origin, &end);
}

// 0x0006d4a0
void CObjectSelection::DrawLabels()
{
    if (!pNetGame)
        return;
    CObjectPool* pool = pNetGame->GetObjectPool();
    if (!pool->GetSlotState(objectId))
        return;
    CObject* object = pool->GetAt(objectId);
    if (!object)
        return;
    if (!(object->GetDistanceToCamera() <= 150.0f))
        return;
    MATRIX4X4 matrix;
    object->GetMatrix(&matrix);
    VECTOR position;
    memcpy(&position, &matrix.pos, 12);
    g_deviceObjectEdit->RenderAxes(&matrix, 1.0f);
    char text[260];
    sprintf(text, "[id: %d, type: %d]\nDistance: %.2fm\n", (unsigned)objectId, object->GetModelIndex(), object->GetDistanceToCamera());
    pLabel->Begin();
    pLabel->Draw(&position, text, 0xffd47b75, TRUE, FALSE);
    pLabel->End();
}

// 0x0006d5c0
void CObjectSelection::Enable(BOOL on)
{
    if (enabled)
    {
        if (!on)
        {
            pGame->SetCursorMode(0, TRUE);
            if (pCmdWindow->m_bEnabled)
            {
                pCmdWindow->Disable();
                pCmdWindow->Enable();
            }
        }
        if (enabled)
        {
            enabled = on;
            return;
        }
    }
    if (on)
    {
        pGame->SetCursorMode(0, TRUE);
        pGame->ResetInputEnableWait();
        pGame->ProcessInputDisabling();
    }
    enabled = on;
}

// 0x0006d640
void CObjectSelection::Draw()
{
    if (!enabled)
        return;
    WORD leftRight, upDown;
    WORD keys = pGame->FindPlayerPed()->GetKeys(&leftRight, &upDown);
    if (keys & 8)
        pGame->SetCursorMode(0, TRUE);
    else
    {
        pD3DDevice->ShowCursor(TRUE);
        pGame->SetCursorMode(3, FALSE);
    }
    objectId = 0xffff;
    if (!pGame->m_iCursorMode)
        return;
    WORD id = DefineObject();
    if (id == 0xffff)
        return;
    CObjectPool* pool = pNetGame->GetObjectPool();
    if (id > 2100 || !pool->m_bObjectSlotState[id])
        return;
    CEntity* object = pool->GetAt(id);
    if (!object)
        return;
    if (object->GetDistanceToCamera() <= 150.0f)
    {
        objectId = id;
        DrawLabels();
    }
}

// 0x0006d710
void CObjectSelection::SendNotification()
{
    CObjectPool* pool = pNetGame->GetObjectPool();
    CObject* object = pool->GetAt(objectId);
    if (!object)
        return;
    MATRIX4X4 matrix;
    object->GetMatrix(&matrix);
    RakNet::BitStream stream;
    stream.Write((int)0);
    stream.Write(objectId);
    stream.Write(object->GetModelIndex());
    stream.Write(matrix.pos.X);
    stream.Write(matrix.pos.Y);
    stream.Write(matrix.pos.Z);
    pNetGame->GetRakClient()->RPC(RPC_SelectObject, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x0006d880
BOOL CObjectSelection::MsgProc(UINT message, WPARAM, LPARAM)
{
    if (enabled && message == WM_LBUTTONUP)
    {
        SendNotification();
        return TRUE;
    }
    return FALSE;
}
