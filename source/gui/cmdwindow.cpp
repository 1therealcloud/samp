#include "main.h"
#include "gui/cmdwindow.h"

#include "config.h"
#include "gui/chatwindow.h"
#include "runutil.h"
#include "net/samprpc.h"

#include <BitStream.h>
#include <DXUT.h>
#include <DXUTgui.h>
#include <DXUTmisc.h>
#include <RakClientInterface.h>

#include <assert.h>
#include <new>
#include <string.h>

#include <static_assert.h>

// 0x00068e10
CCmdWindow::CCmdWindow(IDirect3DDevice9* device)
{
    m_bEnabled = FALSE;
    m_pD3DDevice = device;
    m_iCmdCount = 0;
    m_iTotalRecalls = 0;
    m_pEditControl = 0;
    m_iCurrentRecallAt = -1;
    memset(m_szRecallBuffer, 0, sizeof(m_szRecallBuffer));
    memset(m_szInputBuffer, 0, sizeof(m_szInputBuffer));
    memset(m_szCurBuffer, 0, sizeof(m_szCurBuffer));
}

// Unreferenced in the original binary.
// 0x00068e70
void InputStub00068e70()
{
}

// 0x00068e80
InputRect* CCmdWindow::GetRect(InputRect* rect)
{
    memset(rect, 0, sizeof(*rect));
    if (m_pGameUI)
    {
        rect->right = m_pGameUI->GetWidth();
        rect->bottom = m_pGameUI->GetHeight();
    }
    return rect;
}

// 0x00068ec0
void CCmdWindow::Enable()
{
    if (!m_bEnabled)
    {
        if (m_pEditControl)
        {
            RECT rect;
            GetClientRect((*(HWND*)0x00c97c1c), &rect);
            int width = (int)(rect.right * 0.6f);
            if (width > 800)
                width = 800;
            m_pEditControl->SetEnabled(true);
            m_pEditControl->SetVisible(true);
            m_pEditControl->SetLocation(40, pChatWindow->GetChatWindowBottom());
            m_pEditControl->SetSize(width, 14 - (int)(m_pGameUI->GetFont(0)->nHeight * -1.5f));
            m_pGameUI->RequestFocus(m_pEditControl);
            m_pEditControl->OnFocusIn();
            int bottom = pChatWindow->GetChatWindowBottom();
            m_pGameUI->SetSize(width + 100, bottom + 50);
        }
        m_bEnabled = TRUE;
    }
}

// 0x00068fc0
void CCmdWindow::Disable()
{
    if (m_bEnabled)
    {
        if (m_pEditControl)
        {
            m_pEditControl->OnFocusOut();
            m_pEditControl->SetEnabled(false);
            m_pEditControl->SetVisible(false);
        }
        pGame->SetCursorMode(0, TRUE);
        m_bEnabled = FALSE;
    }
}

// 0x00069010
void CCmdWindow::AddToRecallBuffer(const char* text)
{
    for (int i = 8; i >= 0; --i)
        strcpy(m_szRecallBuffer[i + 1], m_szRecallBuffer[i]);
    strcpy(m_szRecallBuffer[0], text);
    if (m_iTotalRecalls < 10)
        ++m_iTotalRecalls;
}

// 0x00069070
void CCmdWindow::RecallUp()
{
    if (m_iCurrentRecallAt < m_iTotalRecalls - 1)
    {
        if (m_iCurrentRecallAt == -1)
        {
            strncpy(m_szCurBuffer, m_pEditControl->GetText(), 128);
            m_szCurBuffer[128] = 0;
        }
        ++m_iCurrentRecallAt;
        m_pEditControl->SetText(m_szRecallBuffer[m_iCurrentRecallAt], false);
    }
}

// 0x000690e0
void CCmdWindow::RecallDown()
{
    --m_iCurrentRecallAt;
    if (m_iCurrentRecallAt >= 0)
    {
        m_pEditControl->SetText(m_szRecallBuffer[m_iCurrentRecallAt], false);
        return;
    }
    if (m_iCurrentRecallAt == -1)
        m_pEditControl->SetText(m_szCurBuffer, false);
    m_iCurrentRecallAt = -1;
}

// 0x00069130
void CCmdWindow::EnableCursor()
{
    if (m_bEnabled)
        pGame->SetCursorMode(2, FALSE);
}

// 0x00069150
InputCommand CCmdWindow::GetCmdHandler(const char* name)
{
    for (int i = 0; i != m_iCmdCount; ++i)
        if (!stricmp(name, m_szCmdNames[i]))
            return m_pCmds[i];
    return 0;
}

// 0x000691a0
void CCmdWindow::AddDefaultCmdProc(InputCommand command)
{
    m_pDefaultCmd = command;
}

// 0x000691b0
void CCmdWindow::AddCmdProc(const char* name, InputCommand command)
{
    if (m_iCmdCount < 144 && strlen(name) < 32)
    {
        m_pCmds[m_iCmdCount] = command;
        strcpy(m_szCmdNames[m_iCmdCount], name);
        ++m_iCmdCount;
    }
}

// 0x00069210
BOOL CCmdWindow::MsgProc(int message, int wparam, int lparam)
{
    if (m_bEnabled && m_pEditControl && CDXUTIMEEditBox::StaticMsgProc(message, wparam, lparam))
        return TRUE;
    return FALSE;
}

// 0x00069250
bool CCmdWindow::IsActive()
{
    if (m_pEditControl)
        return ChatImeActive();
    return false;
}

// 0x00069280
void CCmdWindow::ResetDialogControls(CDXUTDialog* dialog)
{
    m_pGameUI = dialog;
    if (dialog)
    {
        dialog->AddIMEEditBox(1, "", 10, 175, 570, 40, true, (CDXUTIMEEditBox**)&m_pEditControl);
        if (g_pConfig->GetIntValue("ime"))
        {
            CDXUTIMEEditBox::EnableImeSystem(true);
            CDXUTIMEEditBox::StaticOnCreateDevice();
        }
        m_pEditControl->GetElement(0)->TextureColor.Init(0xf0050505, 0xc8808080, 0);
        m_pEditControl->SetTextColor(0xffffffff);
        m_pEditControl->SetCaretColor(0xff969696);
        m_pEditControl->SetSelectedBackColor(0xffb92228);
        m_pEditControl->SetSelectedTextColor(0xff0a0a0f);
        m_pEditControl->SetEnabled(false);
        m_pEditControl->SetVisible(false);
    }
}

// The input length excludes the trailing NUL.
// 0x00069340
void CCmdWindow::SendToServer(const char* text)
{
    if (pNetGame)
    {
        RakNet::BitStream stream;
        int length = (int)strlen(text);
        stream.Write(length);
        stream.Write(text, length);
        pNetGame->GetRakClient()->RPC(RPC_ServerCommand, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
    }
}

// 0x00069410
void CCmdWindow::ProcessInput()
{
    char* end;
    InputCommand command;

    if (!m_pEditControl)
        return;

    strncpy(m_szInputBuffer, m_pEditControl->GetText(), 128);
    m_szInputBuffer[128] = 0;

    if (!strlen(m_szInputBuffer))
    {
        if (m_bEnabled)
        {
            if (pChatWindow)
                pChatWindow->ScrollToBottom();
            Disable();
        }
        return;
    }

    AddToRecallBuffer(m_szInputBuffer);
    m_iCurrentRecallAt = -1;

    if (*m_szInputBuffer != '/')
    {
        if (m_pDefaultCmd)
            m_pDefaultCmd(m_szInputBuffer);
    }
    else
    {
        end = m_szInputBuffer + 1;
        while (*end && *end != ' ')
            end++;
        if (*end == 0)
        {
            command = GetCmdHandler(m_szInputBuffer + 1);
            if (command)
            {
                command("");
            }
            else
            {
                if (pNetGame)
                    SendToServer(m_szInputBuffer);
                else
                    pChatWindow->AddDebugMessage("I don't know that command.");
            }
        }
        else
        {
            char full[129];
            strcpy(full, m_szInputBuffer);
            *end = 0;
            end++;
            command = GetCmdHandler(m_szInputBuffer + 1);
            if (command)
            {
                command(end);
            }
            else
            {
                if (pNetGame)
                    SendToServer(full);
                else
                    pChatWindow->AddDebugMessage("I don't know that command.");
            }
        }
    }

    *m_szInputBuffer = 0;
    m_pEditControl->SetText("", false);

    if (m_bEnabled)
    {
        if (pChatWindow)
            pChatWindow->ScrollToBottom();
        Disable();
    }
}
