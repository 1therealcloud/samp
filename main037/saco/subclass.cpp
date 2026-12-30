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
DWORD bTakeScreenshot = 0;
// 0x0016be80
DWORD dwResetMarker = 0;
// 0x0016be84
DWORD dwInputOutsideClick = 0;
// 0x0016be88
DWORD dwScoreboardOutsideClick = 0;
// 0x0016be8c
DWORD dwSubclassUnused1 = 0;
// 0x0016be90
DWORD dwSubclassUnused2 = 0;
// 0x0016be94
DWORD dwSubclassUnused3 = 0;

// 0x000610d0
LRESULT CALLBACK NewWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (dwIntegrityFailures > 10)
        return 0;
    if (message == WM_ACTIVATEAPP && wparam == 1 && pGame && pD3DDevice && !pGame->IsMenuActive() && !pGame->GetCursorMode())
        pD3DDevice->ShowCursor(FALSE);
    if (pCmdWindow)
        pCmdWindow->MsgProc(message, wparam, lparam);
    if (pDialog)
        pDialog->MsgProc(message, wparam, lparam);
    if (pGameUI && pCmdWindow && pCmdWindow->m_bEnabled && !pGame->IsMenuActive())
    {
        if (pGameUI->MsgProc(window, message, wparam, lparam))
            return 0;
        if ((message == WM_KEYUP || message == WM_KEYDOWN) && wparam == VK_RETURN)
            return 0;
        if (message == WM_CHAR && wparam == 10)
            return 0;
    }
    else if (pScoreBoard && pScoreBoardUI)
    {
        if (!pGame->IsMenuActive() && message == WM_KEYUP && wparam == VK_TAB)
        {
            if (pScoreBoard->m_bEnabled)
                pScoreBoard->Disable(true);
            else if (!pRenderPanel->IsShown())
                pScoreBoard->Enable();
        }
        if (pScoreBoard->m_bEnabled && !pGame->IsMenuActive())
            pScoreBoardUI->MsgProc(window, message, wparam, lparam);
    }
    if (pDialogUI && pDialogUI->GetVisible() && !pGame->IsMenuActive())
        pDialogUI->MsgProc(window, message, wparam, lparam);
    if (pDialog && pServerUI && pDialog->active && !pScoreBoard->m_bEnabled && !pCmdWindow->m_bEnabled && !pGame->IsMenuActive() &&
        pServerUI->MsgProc(window, message, wparam, lparam))
    {
        if (message == WM_CHAR && wparam == VK_ESCAPE && !pDialog->IsInputHidden())
            pDialog->Close(0);
        return 0;
    }
    if (pObjectEdit)
    {
        if (pObjectEdit->MsgProc(message, wparam, lparam))
            return 0;
        if (pObjectEdit->editing && message == WM_CHAR && wparam == VK_ESCAPE)
        {
            pObjectEdit->Disable(FALSE);
            return 0;
        }
    }
    if (pObjectSelection)
    {
        if (pObjectSelection->MsgProc(message, wparam, lparam))
            return 0;
        if (pObjectSelection->enabled && message == WM_CHAR && wparam == VK_ESCAPE)
        {
            pObjectSelection->Enable(FALSE);
            return 0;
        }
    }
    if (pTextDrawSelection)
    {
        if (pTextDrawSelection->MsgProc(message, wparam, lparam))
            return 0;
        if (pTextDrawSelection->m_bEnabled && message == WM_CHAR && wparam == VK_ESCAPE)
        {
            pTextDrawSelection->Disable();
            return 0;
        }
    }
    if (pRenderPanel && pPanelUI && pRenderPanel->IsShown() && !pScoreBoard->m_bEnabled && !pCmdWindow->m_bEnabled && !pGame->IsMenuActive() &&
        pPanelUI->MsgProc(window, message, wparam, lparam))
        return 0;
    CCmdWindow* input = pCmdWindow;
    CScoreBoard* scoreboard = pScoreBoard;
    CObjectEdit* edit = pObjectEdit;
    CObjectSelection* selection = pObjectSelection;
    CTextDrawSelection* text = pTextDrawSelection;
    switch (message)
    {
        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE)
            {
                if (input && input->m_bEnabled)
                    return 0;
                if (scoreboard && scoreboard->m_bEnabled)
                    return 0;
                if (pDialog && pDialog->active)
                    return 0;
                if (pRenderPanel && pRenderPanel->IsShown())
                    return 0;
                if (pDialogUI && pDialogUI->GetVisible())
                    return 0;
                if (edit && edit->editing)
                    return 0;
                if (selection && selection->enabled)
                    return 0;
                if (text && text->m_bEnabled)
                    return 0;
            }
            break;
        // 0x00060de0
        case WM_KEYUP:
            HandleKeyPress(wparam);
            break;
        case WM_SETCURSOR:
            if (!dwResetMarker)
            {
                SetCursor(0);
                dwResetMarker = 1;
            }
            return 1;
        case WM_KILLFOCUS:
            if (scoreboard && scoreboard->m_bEnabled)
                scoreboard->Disable(true);
            if (pCmdWindow && pCmdWindow->m_bEnabled)
                pCmdWindow->Disable();
            if (pDialogUI && pDialogUI->GetVisible())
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
                    dwScoreboardOutsideClick = 1;
                    return 0;
                }
            }
            else if (input && input->m_bEnabled && !edit->editing && !selection->enabled)
            {
                int x = (short)LOWORD(lparam), y = (short)HIWORD(lparam);
                input->GetRect((InputRect*)&rect);
                if (x < rect.left || x > rect.right || y < rect.top || y > rect.bottom)
                {
                    dwInputOutsideClick = 1;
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
            if (dwInputOutsideClick)
            {
                if (input && input->m_bEnabled)
                    input->Disable();
                dwInputOutsideClick = 0;
                return 0;
            }
            if (dwScoreboardOutsideClick)
            {
                if (scoreboard && scoreboard->m_bEnabled)
                    scoreboard->Disable(true);
                dwScoreboardOutsideClick = 0;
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
    // if all names exist it reports 1000 but keeps 999 in the name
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
            if (pDialog && pDialog->active)
            {
                pDialog->Close(1);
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
            bTakeScreenshot = 1;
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
    else if (pDialog && pDialog->active)
    {
        if (character == 27)
        {
            pDialog->Close(0);
            return TRUE;
        }
    }
    else if ((character == 'T' || character == '`' || character == 't') && pCmdWindow && (!pDialog || !pDialog->active) && !pGame->IsMenuActive())
    {
        pCmdWindow->Enable();
        return TRUE;
    }
    return FALSE;
}
