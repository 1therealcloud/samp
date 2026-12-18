#include "gui/textdrawselection.h"

#include "gui/cmdwindow.h"
#include "main.h"

#include <BitStream.h>
#include <RakClientInterface.h>
// 0x001182f8
int g_textDrawClickRpc = 83;

// 0x000c5120
CTextDrawSelection::CTextDrawSelection()
{
    enabled = 0;
    unknown08 = 0xffff;
    unknown04 = 0xffffffff;
}

// 0x00071010
BOOL CTextDrawSelection::MsgProc(UINT message, WPARAM, LPARAM)
{
    if (enabled && message == WM_LBUTTONUP)
    {
        if (unknown08 != 0xffff)
            SendNotification();
        return TRUE;
    }
    return FALSE;
}

// 0x00070fc0
void CTextDrawSelection::Disable()
{
    enabled = 0;
    g_pGame->SetCursorMode(0, FALSE);
    if (g_pInput->m_bEnabled)
    {
        g_pInput->Close();
        g_pInput->Open();
    }
    unknown08 = 0xffff;
    SendNotification();
    ResetTextDraws();
}

// 0x00070ee0
void CTextDrawSelection::Enable(DWORD color)
{
    enabled = 1;
    unknown04 = ((color & 0xff) << 24) | ((color & 0xff00) << 8) | ((color & 0xff0000) >> 8) | ((color & 0xff000000) >> 24);
    unknown08 = 0xffff;
}

// 0x00070d50
void CTextDrawSelection::ResetTextDraws()
{
    if (!g_pNetGame)
        return;
    CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->GetTextDrawPool();
    if (!pool)
        return;
    for (int i = 0; i != 2304; ++i)
    {
        CTextDraw* draw = pool->Get(i);
        if (draw)
            draw->SetHover(0, 0);
    }
}

// 0x00070db0
void CTextDrawSelection::UpdateHovered()
{
    // GTA SA VA: 0x00c97c1c (game window handle, outside samp.dll).
    POINT point;
    GetCursorPos(&point);
    ScreenToClient(*(HWND*)0xc97c1c, &point);
    if (!g_pNetGame)
        return;
    CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->GetTextDrawPool();
    if (!pool)
        return;
    int i = 0;
    unknown08 = 0xffff;
    for (; i != 2304; ++i)
    {
        CTextDraw* draw = pool->Get(i);
        if (draw)
        {
            draw->SetHover(0, 0);
            RECT* rect = pool->Get(i)->GetSelectableRect();
            if (rect && PtInRect(rect, point))
            {
                unknown08 = i;
                pool->Get(i)->SetHover(1, unknown04);
            }
        }
    }
}

// 0x00070eb0
void CTextDrawSelection::Process()
{
    if (!enabled)
        return;
    g_pGame->SetCursorMode(2, FALSE);
    g_pGame->EnableHUD(FALSE);
    UpdateHovered();
}

// 0x00070f20
void CTextDrawSelection::SendNotification()
{
    RakNet::BitStream stream;
    stream.Write(unknown08);
    (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC(&g_textDrawClickRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}
