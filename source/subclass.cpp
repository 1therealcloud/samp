#include "main.h"
#include "cmdprocs.h"
#include "game/game.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"

#include <DXUT.h>
#include <DXUTgui.h>
#include <d3dx9.h>

#include <stdio.h>

#ifdef GetSystemMetrics
#undef GetSystemMetrics
#endif
// 0x0016be78
WNDPROC hOldProc = 0;
// 0x0016be7c
DWORD g_bTakeScreenshot = 0;
// 0x0016be80
DWORD g_deviceResetMarker = 0;
// 0x0016be84
DWORD g_clientInputOutsideClick = 0;
// 0x0016be88
DWORD g_clientScoreboardOutsideClick = 0;
// 0x0016be8c
DWORD g_unused16BE8C = 0;
// 0x0016be90
DWORD g_unused16BE90 = 0;
// 0x0016be94
DWORD g_unused16BE94 = 0;

// 0x000610d0
LRESULT CALLBACK NewWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (g_clientIntegrityFailures > 10)
        return 0;
    if (message == WM_ACTIVATEAPP && wparam == 1 && pGame && pD3DDevice && !pGame->IsMenuActive() && !pGame->GetCursorMode())
        pD3DDevice->ShowCursor(FALSE);
    if (pCmdWindow)
        pCmdWindow->MsgProc(message, wparam, lparam);
    if (g_renderDialog)
        g_renderDialog->MsgProc(message, wparam, lparam);
    if (pGameUI && pCmdWindow && pCmdWindow->m_bEnabled && !pGame->IsMenuActive())
    {
        if (pGameUI->MsgProc(window, message, wparam, lparam))
            return 0;
        if ((message == WM_KEYUP || message == WM_KEYDOWN) && wparam == VK_RETURN)
            return 0;
        if (message == WM_CHAR && wparam == 10)
            return 0;
    }
    else if (pScoreBoard && g_guiScoreboardDialog)
    {
        if (!pGame->IsMenuActive() && message == WM_KEYUP && wparam == VK_TAB)
        {
            if (pScoreBoard->m_bEnabled)
                pScoreBoard->Disable(true);
            else if (!g_renderPanel->IsShown())
                pScoreBoard->Enable();
        }
        if (pScoreBoard->m_bEnabled && !pGame->IsMenuActive())
            g_guiScoreboardDialog->MsgProc(window, message, wparam, lparam);
    }
    if (g_renderSecondDialog && g_renderSecondDialog->GetVisible() && !pGame->IsMenuActive())
        g_renderSecondDialog->MsgProc(window, message, wparam, lparam);
    if (g_renderDialog && g_guiServerDialog && g_renderDialog->active && !pScoreBoard->m_bEnabled && !pCmdWindow->m_bEnabled &&
        !pGame->IsMenuActive() && g_guiServerDialog->MsgProc(window, message, wparam, lparam))
    {
        if (message == WM_CHAR && wparam == VK_ESCAPE && !g_renderDialog->IsInputHidden())
            g_renderDialog->Close(0);
        return 0;
    }
    if (g_deviceObjectEdit)
    {
        if (g_deviceObjectEdit->MsgProc(message, wparam, lparam))
            return 0;
        if (g_deviceObjectEdit->editing && message == WM_CHAR && wparam == VK_ESCAPE)
        {
            g_deviceObjectEdit->Disable(FALSE);
            return 0;
        }
    }
    if (g_renderObjectSelection)
    {
        if (g_renderObjectSelection->MsgProc(message, wparam, lparam))
            return 0;
        if (g_renderObjectSelection->enabled && message == WM_CHAR && wparam == VK_ESCAPE)
        {
            g_renderObjectSelection->Enable(FALSE);
            return 0;
        }
    }
    if (g_renderTextDrawSelection)
    {
        if (g_renderTextDrawSelection->MsgProc(message, wparam, lparam))
            return 0;
        if (g_renderTextDrawSelection->enabled && message == WM_CHAR && wparam == VK_ESCAPE)
        {
            g_renderTextDrawSelection->Disable();
            return 0;
        }
    }
    if (g_renderPanel && g_guiPanelDialog && g_renderPanel->IsShown() && !pScoreBoard->m_bEnabled && !pCmdWindow->m_bEnabled && !pGame->IsMenuActive() &&
        g_guiPanelDialog->MsgProc(window, message, wparam, lparam))
        return 0;
    // Native snapshots these five pointers before its message switch.
    CCmdWindow* input = pCmdWindow;
    CScoreBoard* scoreboard = pScoreBoard;
    CObjectEdit* edit = g_deviceObjectEdit;
    CObjectSelection* selection = g_renderObjectSelection;
    CTextDrawSelection* text = g_renderTextDrawSelection;
    switch (message)
    {
        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE)
            {
                if (input && input->m_bEnabled)
                    return 0;
                if (scoreboard && scoreboard->m_bEnabled)
                    return 0;
                if (g_renderDialog && g_renderDialog->active)
                    return 0;
                if (g_renderPanel && g_renderPanel->IsShown())
                    return 0;
                if (g_renderSecondDialog && g_renderSecondDialog->GetVisible())
                    return 0;
                if (edit && edit->editing)
                    return 0;
                if (selection && selection->enabled)
                    return 0;
                if (text && text->enabled)
                    return 0;
            }
            break;
        // 0x00060de0
        case WM_KEYUP:
            HandleKeyPress(wparam);
            break;
        case WM_SETCURSOR:
            if (!g_deviceResetMarker)
            {
                SetCursor(0);
                g_deviceResetMarker = 1;
            }
            return 1;
        case WM_KILLFOCUS:
            if (scoreboard && scoreboard->m_bEnabled)
                scoreboard->Disable(true);
            if (pCmdWindow && pCmdWindow->m_bEnabled)
                pCmdWindow->Disable();
            if (g_renderSecondDialog && g_renderSecondDialog->GetVisible())
                pGame->SetCursorMode(0, TRUE);
            pGame->ProcessInputDisabling();
            break;
        // 0x00061010
        case WM_CHAR:
            HandleCharacterInput(wparam);
            break;
        case WM_LBUTTONDOWN:
        {
            RECT rect;
            if (scoreboard && scoreboard->m_bEnabled)
            {
                int x = (short)LOWORD(lparam), y = (short)HIWORD(lparam);
                scoreboard->GetRect(&rect);
                if (x < rect.left || x > rect.right || y < rect.top || y > rect.bottom)
                {
                    g_clientScoreboardOutsideClick = 1;
                    return 0;
                }
            }
            else if (input && input->m_bEnabled && !edit->editing && !selection->enabled)
            {
                int x = (short)LOWORD(lparam), y = (short)HIWORD(lparam);
                input->GetRect((InputRect*)&rect);
                if (x < rect.left || x > rect.right || y < rect.top || y > rect.bottom)
                {
                    g_clientInputOutsideClick = 1;
                    return 0;
                }
            }
            break;
        }
        case WM_SYSKEYUP:
            if (wparam == VK_RETURN)
                SwitchWindowedMode();
            break;
        case WM_LBUTTONUP:
            if (g_clientInputOutsideClick)
            {
                if (input && input->m_bEnabled)
                    input->Disable();
                g_clientInputOutsideClick = 0;
                return 0;
            }
            if (g_clientScoreboardOutsideClick)
            {
                if (scoreboard && scoreboard->m_bEnabled)
                    scoreboard->Disable(true);
                g_clientScoreboardOutsideClick = 0;
                return 0;
            }
            break;
        case WM_MOUSEWHEEL:
            if (input->m_bEnabled && pChatWindow->GetMode())
            {
                pChatWindow->Scroll((short)HIWORD(wparam) / 120);
                return 0;
            }
            break;
    }
    return CallWindowProcA(hOldProc, window, message, wparam, lparam);
}

// 0x00060d90
void SwitchWindowedMode()
{
    // GTA SA virtual addresses: current mode C97C18, mode table C97C48, change-mode 745C70.
    int* current = (int*)0xc97c18;
    int mode = *current;
    DWORD* entry = (DWORD*)(*(DWORD*)0xc97c48 + mode * 20);
    entry[4] = entry[4] == 0;
    *current = -1;
    // clang-format off
    __asm {
        mov eax, 0x745c70
        push mode
        call eax
        add esp, 4
    }
    // clang-format on
    *current = mode;
}

// 0x00061cf0
int GetScreenshotFileName(std::string* path)
{
    path->assign(ClientGetDataDirectory());
    char candidate[260] = {0};
    int index;
    for (index = 0; index < 1000; index++)
    {
        sprintf(candidate, (*path + "\\screens\\sa-mp-%03i.png").c_str(), index);
        WIN32_FIND_DATAA data;
        HANDLE found = FindFirstFileA(candidate, &data);
        if (found == INVALID_HANDLE_VALUE)
            break;
        FindClose(found);
    }
    path->assign(candidate);
    // If all names exist, native reports1000 but retains the final999 filename.
    return index;
}

// 0x00061940
void ClientRefreshWindowProcedure()
{
    HWND window = (*(HWND*)0x00c97c1c);
    if (window)
    {
        hOldProc = (WNDPROC)GetWindowLongA(window, GWL_WNDPROC);
        if (hOldProc != NewWndProc)
            SetWindowLongA(window, GWL_WNDPROC, (LONG)NewWndProc);
    }
}

// 0x00061970
BOOL SubclassGameWindow()
{
    HWND window = (*(HWND*)0x00c97c1c);
    if (window)
    {
        SetClassLongA(window, GCL_STYLE, GetClassLongA(window, GCL_STYLE) | CS_DBLCLKS);
        HWND current = (*(HWND*)0x00c97c1c);
        if (current)
        {
            hOldProc = (WNDPROC)GetWindowLongA(current, GWL_WNDPROC);
            if (hOldProc != NewWndProc)
                SetWindowLongA(current, GWL_WNDPROC, (LONG)NewWndProc);
        }
        SetWindowTextA(window, "GTA:SA:MP");
        IsWindowUnicode(window);
        return TRUE;
    }
    return FALSE;
}

// 0x00060de0
BOOL HandleKeyPress(unsigned int key)
{
    switch (key)
    {
        case VK_RETURN:
            if (g_renderDialog && g_renderDialog->active)
            {
                g_renderDialog->Close(1);
                return FALSE;
            }
            break;
        case VK_F6:
            if (!pCmdWindow->m_bEnabled)
                pCmdWindow->Enable();
            else
                pCmdWindow->Disable();
            return FALSE;
        case VK_F7:
            pChatWindow->CycleMode();
            return FALSE;
        // 0x0016be7c
        case VK_F8:
            g_bTakeScreenshot = 1;
            return FALSE;
        case VK_F9:
            pDeathWindow->ToggleEnabled();
            return FALSE;
        case VK_PRIOR:
            if (pNetGame && pChatWindow && !pCmdWindow->IsActive())
            {
                pChatWindow->PageUp();
                return FALSE;
            }
            break;
        case VK_NEXT:
            if (pNetGame && pChatWindow && !pCmdWindow->IsActive())
            {
                pChatWindow->PageDown();
                return FALSE;
            }
            break;
        case VK_SUBTRACT:
            if (tSettings.bDebug)
            {
                cmdRawSave("");
                return FALSE;
            }
            break;
        case VK_ESCAPE:
            if (pCmdWindow->m_bEnabled && !pCmdWindow->IsActive())
            {
                pCmdWindow->Disable();
                return FALSE;
            }
            break;
        case VK_UP:
            if (pCmdWindow->m_bEnabled && !pCmdWindow->IsActive())
            {
                pCmdWindow->RecallUp();
                return FALSE;
            }
            break;
        case VK_DOWN:
            if (pCmdWindow->m_bEnabled && !pCmdWindow->IsActive())
                pCmdWindow->RecallDown();
            break;
    }
    return FALSE;
}

// 0x00061010
BOOL HandleCharacterInput(unsigned int character)
{
    if (pCmdWindow && pCmdWindow->m_bEnabled)
    {
        if (character == 27)
        {
            pCmdWindow->Disable();
            return TRUE;
        }
    }
    else if (pScoreBoard && pScoreBoard->m_bEnabled)
    {
        if (character == 27)
        {
            pScoreBoard->Disable(true);
            return TRUE;
        }
    }
    else if (g_renderDialog && g_renderDialog->active)
    {
        if (character == 27)
        {
            g_renderDialog->Close(0);
            return TRUE;
        }
    }
    else if ((character == 'T' || character == '`' || character == 't') && pCmdWindow && (!g_renderDialog || !g_renderDialog->active) &&
             !pGame->IsMenuActive())
    {
        pCmdWindow->Enable();
        return TRUE;
    }
    return FALSE;
}
