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
    m_pDevice = device;
    m_nCommandCount = 0;
    m_nTotalRecall = 0;
    m_pEditbox = 0;
    m_nCurrentRecall = -1;
    memset(m_szRecallBuffer, 0, sizeof(m_szRecallBuffer));
    memset(m_szInput, 0, sizeof(m_szInput));
    memset(m_szCurrentBuffer, 0, sizeof(m_szCurrentBuffer));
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
    if (m_pGameUi)
    {
        rect->right = m_pGameUi->GetWidth();
        rect->bottom = m_pGameUi->GetHeight();
    }
    return rect;
}

// 0x00068ec0
void CCmdWindow::Open()
{
    if (!m_bEnabled)
    {
        if (m_pEditbox)
        {
            RECT rect;
            GetClientRect((*(HWND*)0x00c97c1c), &rect);
            int width = (int)(rect.right * 0.6f);
            if (width > 800)
                width = 800;
            m_pEditbox->SetEnabled(true);
            m_pEditbox->SetVisible(true);
            m_pEditbox->SetLocation(40, pChatWindow->GetChatWindowBottom());
            m_pEditbox->SetSize(width, 14 - (int)(m_pGameUi->GetFont(0)->nHeight * -1.5f));
            m_pGameUi->RequestFocus(m_pEditbox);
            m_pEditbox->OnFocusIn();
            int bottom = pChatWindow->GetChatWindowBottom();
            m_pGameUi->SetSize(width + 100, bottom + 50);
        }
        m_bEnabled = TRUE;
    }
}

// 0x00068fc0
void CCmdWindow::Close()
{
    if (m_bEnabled)
    {
        if (m_pEditbox)
        {
            m_pEditbox->OnFocusOut();
            m_pEditbox->SetEnabled(false);
            m_pEditbox->SetVisible(false);
        }
        pGame->SetCursorMode(0, TRUE);
        m_bEnabled = FALSE;
    }
}

// 0x00069010
void CCmdWindow::AddRecall(const char* text)
{
    for (int i = 8; i >= 0; --i)
        strcpy(m_szRecallBuffer[i + 1], m_szRecallBuffer[i]);
    strcpy(m_szRecallBuffer[0], text);
    if (m_nTotalRecall < 10)
        ++m_nTotalRecall;
}

// 0x00069070
void CCmdWindow::RecallUp()
{
    if (m_nCurrentRecall < m_nTotalRecall - 1)
    {
        if (m_nCurrentRecall == -1)
        {
            strncpy(m_szCurrentBuffer, m_pEditbox->GetText(), 128);
            m_szCurrentBuffer[128] = 0;
        }
        ++m_nCurrentRecall;
        m_pEditbox->SetText(m_szRecallBuffer[m_nCurrentRecall], false);
    }
}

// 0x000690e0
void CCmdWindow::RecallDown()
{
    --m_nCurrentRecall;
    if (m_nCurrentRecall >= 0)
    {
        m_pEditbox->SetText(m_szRecallBuffer[m_nCurrentRecall], false);
        return;
    }
    if (m_nCurrentRecall == -1)
        m_pEditbox->SetText(m_szCurrentBuffer, false);
    m_nCurrentRecall = -1;
}

// 0x00069130
void CCmdWindow::EnableCursor()
{
    if (m_bEnabled)
        pGame->SetCursorMode(2, FALSE);
}

// 0x00069150
InputCommand CCmdWindow::GetCommandHandler(const char* name)
{
    for (int i = 0; i != m_nCommandCount; ++i)
        if (!stricmp(name, m_szCommandName[i]))
            return m_pCommandProc[i];
    return 0;
}

// 0x000691a0
void CCmdWindow::SetDefaultCommand(InputCommand command)
{
    m_pDefaultCommand = command;
}

// 0x000691b0
void CCmdWindow::AddCommand(const char* name, InputCommand command)
{
    if (m_nCommandCount < 144 && strlen(name) < 32)
    {
        m_pCommandProc[m_nCommandCount] = command;
        strcpy(m_szCommandName[m_nCommandCount], name);
        ++m_nCommandCount;
    }
}

// 0x00069210
BOOL CCmdWindow::MsgProc(int message, int wparam, int lparam)
{
    if (m_bEnabled && m_pEditbox && CDXUTIMEEditBox::StaticMsgProc(message, wparam, lparam))
        return TRUE;
    return FALSE;
}

// 0x00069250
bool CCmdWindow::IsActive()
{
    if (m_pEditbox)
        return ChatImeActive();
    return false;
}

// 0x00069280
void CCmdWindow::ResetDialogControls(CDXUTDialog* dialog)
{
    m_pGameUi = dialog;
    if (dialog)
    {
        dialog->AddIMEEditBox(1, "", 10, 175, 570, 40, true, (CDXUTIMEEditBox**)&m_pEditbox);
        if (g_pConfig->GetIntValue("ime"))
        {
            CDXUTIMEEditBox::EnableImeSystem(true);
            CDXUTIMEEditBox::StaticOnCreateDevice();
        }
        m_pEditbox->GetElement(0)->TextureColor.Init(0xf0050505, 0xc8808080, 0);
        m_pEditbox->SetTextColor(0xffffffff);
        m_pEditbox->SetCaretColor(0xff969696);
        m_pEditbox->SetSelectedBackColor(0xffb92228);
        m_pEditbox->SetSelectedTextColor(0xff0a0a0f);
        m_pEditbox->SetEnabled(false);
        m_pEditbox->SetVisible(false);
    }
}

// The input length excludes the trailing NUL.
// 0x00069340
void CCmdWindow::Send(const char* text)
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

    if (!m_pEditbox)
        return;

    strncpy(m_szInput, m_pEditbox->GetText(), 128);
    m_szInput[128] = 0;

    if (!strlen(m_szInput))
    {
        if (m_bEnabled)
        {
            if (pChatWindow)
                pChatWindow->ScrollToBottom();
            Close();
        }
        return;
    }

    AddRecall(m_szInput);
    m_nCurrentRecall = -1;

    if (*m_szInput != '/')
    {
        if (m_pDefaultCommand)
            m_pDefaultCommand(m_szInput);
    }
    else
    {
        end = m_szInput + 1;
        while (*end && *end != ' ')
            end++;
        if (*end == 0)
        {
            command = GetCommandHandler(m_szInput + 1);
            if (command)
            {
                command("");
            }
            else
            {
                if (pNetGame)
                    Send(m_szInput);
                else
                    pChatWindow->AddDebugMessage("I don't know that command.");
            }
        }
        else
        {
            char full[129];
            strcpy(full, m_szInput);
            *end = 0;
            end++;
            command = GetCommandHandler(m_szInput + 1);
            if (command)
            {
                command(end);
            }
            else
            {
                if (pNetGame)
                    Send(full);
                else
                    pChatWindow->AddDebugMessage("I don't know that command.");
            }
        }
    }

    *m_szInput = 0;
    m_pEditbox->SetText("", false);

    if (m_bEnabled)
    {
        if (pChatWindow)
            pChatWindow->ScrollToBottom();
        Close();
    }
}
