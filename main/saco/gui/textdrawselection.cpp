#include "gui/textdrawselection.h"

#include "gui/cmdwindow.h"
#include "main.h"
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>

// 0x00070d50
void CTextDrawSelection::ResetTextDraws()
{
    if (!pNetGame)
        return;
    CTextDrawPool* pool = pNetGame->GetTextDrawPool();
    if (!pool)
        return;
    for (int i = 0; i != 2304; ++i)
    {
        CTextDraw* draw = pool->GetAt(i);
        if (draw)
            draw->SetHover(0, 0);
    }
}

// 0x00070db0
void CTextDrawSelection::UpdateHovered()
{
    POINT point;
    GetCursorPos(&point);
    ScreenToClient(*(HWND*)0xc97c1c, &point);
    if (!pNetGame)
        return;
    CTextDrawPool* pool = pNetGame->GetTextDrawPool();
    if (!pool)
        return;
    int i = 0;
    m_wHoverID = 0xffff;
    for (; i != 2304; ++i)
    {
        CTextDraw* draw = pool->GetAt(i);
        if (draw)
        {
            draw->SetHover(0, 0);
            RECT* rect = pool->GetAt(i)->GetSelectableRect();
            if (rect && PtInRect(rect, point))
            {
                m_wHoverID = i;
                pool->GetAt(i)->SetHover(1, m_dwHoverColor);
            }
        }
    }
}

// 0x00070eb0
void CTextDrawSelection::Process()
{
    if (!m_bEnabled)
        return;
    pGame->SetCursorMode(2, FALSE);
    pGame->DisplayHud(FALSE);
    UpdateHovered();
}

// 0x00070ee0
void CTextDrawSelection::Enable(DWORD color)
{
    m_bEnabled = 1;
    m_dwHoverColor = ((color & 0xff) << 24) | ((color & 0xff00) << 8) | ((color & 0xff0000) >> 8) | ((color & 0xff000000) >> 24);
    m_wHoverID = 0xffff;
}

// 0x00070f20
void CTextDrawSelection::SendNotification()
{
    RakNet::BitStream stream;
    stream.Write(m_wHoverID);
    pNetGame->GetRakClient()->RPC(RPC_ClickTextDraw, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00070fc0
void CTextDrawSelection::Disable()
{
    m_bEnabled = 0;
    pGame->SetCursorMode(0, FALSE);
    if (pCmdWindow->m_bEnabled)
    {
        pCmdWindow->Disable();
        pCmdWindow->Enable();
    }
    m_wHoverID = 0xffff;
    SendNotification();
    ResetTextDraws();
}

// 0x00071010
BOOL CTextDrawSelection::MsgProc(UINT message, WPARAM, LPARAM)
{
    if (m_bEnabled && message == WM_LBUTTONUP)
    {
        if (m_wHoverID != 0xffff)
            SendNotification();
        return TRUE;
    }
    return FALSE;
}
