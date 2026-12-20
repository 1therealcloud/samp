#include "gui/dialog.h"

#include "config.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/scripting.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "runutil.h"

#include <BitStream.h>
#include <DXUT.h>
#include <DXUTgui.h>
#include <DXUTmisc.h>
#include <RakClientInterface.h>

#include <assert.h>
#include <new>
#include <stdlib.h>
#include <string.h>

#include <static_assert.h>

struct DialogControlAccess : CDXUTControl
{
    using CDXUTControl::UpdateRects;
};

// 0x0011c304
const float g_dialogNegativeLineScale = -1.5f;
// 0x00118490
const float g_dialogLineScale = 1.5f;
// 0x0011c724
const float g_dialogEditPadding = 14.0f;
// 0x0011c348
int g_dialogResponseRpcId = 62;

// 0x0006eeb0
inline void CDXUTEditBox::SetPasswordMode(bool enabled)
{
    m_nativeFlag126 = enabled;
    m_Buffer.m_nativeMaskText = enabled;
}

// 0x0006eec0
CDialog::CDialog(IDirect3DDevice9* device)
{
    DWORD* state = (DWORD*)nativeState;
    state[0] = (DWORD)device;
    state[7] = 0;
    state[10] = 0;
    state[13] = 0;
    state[12] = 0;
    state[11] = 0;
    state[3] = 600;
    state[4] = 300;
    state[5] = 100;
    state[6] = 30;
    for (int i = 0; i < 0x204; ++i)
        nativeState[0x89 + i] = 0;
}

// 0x0006ef10
bool CDialog::MsgProc(UINT message, WPARAM wparam, LPARAM lparam)
{
    return CDXUTIMEEditBox::StaticMsgProc(message, wparam, lparam) != false;
}

// 0x0006ef30
bool CDialog::IsInputHidden()
{
    if (*(DWORD*)(nativeState + 0x24))
        return ChatImeActive();
    return false;
}

// 0x0006f0f0
RECT* CDialog::GetRect(RECT* rect)
{
    int left = x;
    rect->left = left;
    rect->right = width + left;
    int top = y;
    rect->top = top;
    rect->bottom = height + top;
    return rect;
}

// 0x0006f120
int CDialog::GetTextWidth(const char* value)
{
    ID3DXFont* font = dialog->GetFont(1)->pFont;
    RECT rect = {0, 0, 0, 0};
    char buffer[129];
    if (value && strlen(value) && font)
    {
        strcpy(buffer, value);
        ChatStripColorTags(buffer);
        font->DrawTextA(0, buffer, -1, &rect, 0x540, 0xffffffff);
        return rect.right - rect.left;
    }
    return -1;
}

// 0x0006f1e0
int CDialog::GetFontHeight()
{
    return dialog->GetFont(1)->nHeight;
}

// 0x0006f200
const char* CDialog::CopyColumn(const char* value, char* output, int limit)
{
    while (*value == '\t')
        ++value;
    int copied = 0;
    while (*value && copied < limit && *value != '\n' && *value != '\t')
    {
        output[copied] = *value;
        ++copied;
        ++value;
    }
    output[copied] = 0;
    if (!*value || *value == '\n')
        return 0;
    return value;
}

// 0x0006f260
const char* CDialog::CopyLine(const char* value, char* output, int limit)
{
    int copied = 0;
    while (*value && copied < limit && *value != '\n')
    {
        output[copied] = *value;
        ++copied;
        ++value;
    }
    output[copied] = 0;
    return *value ? value : 0;
}

// 0x0006f2a0
void CDialog::Hide()
{
    g_pGame->SetCursorMode(0, FALSE);
    dialog->SetVisible(false);
    active = FALSE;
}

// 0x0006ef40
void CDialog::Recalc()
{
    if (width < buttonWidth * 2 + 30)
        width = buttonWidth * 2 + 30;
    dialog->SetSize(width, height);
    RECT client;
    GetClientRect((*(HWND*)0x00c97c1c), &client);
    x = client.right / 2 - width / 2;
    y = client.bottom / 2 - height / 2;
    dialog->SetLocation(x, y);
    int contentHeight = height - dialog->GetCaptionHeight();
    CDXUTControl* button;
    if (dialog->GetControl(21, 0)->GetVisible())
    {
        button = dialog->GetControl(20, 0);
        button->SetLocation(width / 2 - buttonWidth - 10, contentHeight - buttonHeight - 5);
        button = dialog->GetControl(21, 0);
        button->SetLocation(width / 2 + 10, contentHeight - buttonHeight - 5);
    }
    else
    {
        button = dialog->GetControl(20, 0);
        button->SetLocation(width / 2 - buttonWidth / 2, contentHeight - buttonHeight - 5);
    }
    int editHeight = 14 - (int)(dialog->GetFont(0)->nHeight * g_dialogNegativeLineScale);
    input->SetSize(width - 10, editHeight);
    int editFontOffset = (int)(dialog->GetFont(0)->nHeight * g_dialogLineScale);
    input->SetLocation(5, contentHeight - editFontOffset - buttonHeight - 24);
}

// 0x0006f2d0
void CDialog::Draw()
{
    if (!active || g_pInput->m_bEnabled || *(DWORD*)g_deviceScoreboard->nativeState)
        return;
    g_pGame->SetCursorMode(2, FALSE);
    if (!dialog)
        return;
    dialog->OnRender(10.0f);
    RECT rect;
    GetRect(&rect);
    if (text && (type == 1 || type == 0 || type == 3))
    {
        rect.left += 20;
        rect.top += dialog->GetCaptionHeight() + 5;
        g_deviceFonts->DrawLittleText(0, text, rect, 0x140, 0xffa9c4e4, TRUE);
        return;
    }
    if (type == 5)
    {
        rect.top += dialog->GetCaptionHeight() + 3;
        int left = rect.left + 16;
        for (int i = 0; i < columnCount; ++i)
        {
            rect.left = left;
            g_deviceFonts->DrawLittleText(0, columnTitles[i], rect, 0x120, 0xffa9c4e4, TRUE);
            left += columnWidths[i];
        }
    }
}

// 0x0006f630
BOOL CDialog::PopulateList(const char* value, SIZE* size)
{
    list->RemoveAllItems();
    list->m_nColumnCount = 0;
    int row = 0;
    int widest = 0;
    int totalHeight = 0;
    while (value && *value)
    {
        char line[MAX_PATH];
        memset(line, 0, 256);
        value = CopyLine(value, line, 256);
        if (strlen(line))
        {
            int measured = GetTextWidth(line);
            if (measured > widest)
                widest = measured;
            totalHeight += GetFontHeight();
            list->AddItem(line, (void*)row, -1);
            ++row;
        }
        if (!value)
            break;
        if (*value == '\n')
            ++value;
    }
    if (size)
    {
        size->cx = widest + 20;
        size->cy = totalHeight;
    }
    return TRUE;
}

// 0x0006f730
int CDialog::PopulateTable(const char* value, SIZE* size, BOOL header)
{
    list->RemoveAllItems();
    list->m_nColumnCount = 0;
    const char* cursor = value;
    int columns = 0;
    int totalHeight = 0;
    int widths[4];
    widths[3] = 0;
    widths[0] = 0;
    widths[1] = 0;
    widths[2] = 0;
    char line[MAX_PATH];
    memset(line, 0, 256);
    char cell[129];
    if ((BYTE)header)
        cursor = CopyLine(value, line, 256);
    else
        CopyLine(value, line, 256);
    if (strlen(line))
    {
        const char* column = line;
        do
        {
            if (columns >= 4)
                break;
            memset(cell, 0, sizeof(cell));
            column = CopyColumn(column, cell, 128);
            memset(columnTitles[columns], 0, 129);
            if ((BYTE)header)
            {
                strncpy(columnTitles[columns], cell, 128);
                int measured = GetTextWidth(cell);
                if (measured > widths[columns])
                    widths[columns] = measured;
            }
            ++columns;
        }
        while (column);
        columnCount = columns;
        list->m_nColumnCount = columns - 1;
        int row = 0;
        while (cursor && *cursor)
        {
            memset(line, 0, 256);
            cursor = CopyLine(cursor, line, 256);
            bool added = false;
            if (strlen(line))
            {
                int col = 0;
                column = line;
                do
                {
                    if (col > columnCount)
                        break;
                    memset(cell, 0, sizeof(cell));
                    column = CopyColumn(column, cell, 128);
                    int measured = GetTextWidth(cell);
                    if (measured > widths[col])
                        widths[col] = measured;
                    if (col == 0)
                    {
                        list->AddItem(cell, (void*)row, -1);
                        added = true;
                        totalHeight += GetFontHeight();
                    }
                    else
                        list->SetSubItemText(row, col - 1, cell);
                    ++col;
                }
                while (column);
            }
            if (added)
                ++row;
            if (!cursor)
                break;
            if (*cursor == '\n')
                ++cursor;
        }
        for (int i = 0; i < 3; ++i)
        {
            list->m_nColumnWidth[i] = widths[i] + 20;
            columnWidths[i] = widths[i] + 20;
        }
        int width = 0;
        for (int i = 0; i < 4; ++i)
            width += widths[i] + 20;
        if (size)
        {
            size->cx = width;
            size->cy = totalHeight;
        }
        return 1;
    }
    return -1;
}

// 0x0006fa50
void CDialog::Show(int requestId, int style, const char* caption, const char* value, const char* firstButton, const char* secondButton, BOOL remote)
{
    if (requestId < 0)
    {
        if (active)
            Hide();
        return;
    }
    if (g_pInput && g_pInput->m_bEnabled)
        g_pInput->Close();
    id = requestId;
    type = style;
    serverSide = remote;
    memset(title, 0, sizeof(title));
    strncpy(title, caption, 64);
    if (text)
        free(text);
    text = (char*)calloc(1, strlen(value) + 64);
    strcpy(text, value);
    textSize = g_deviceFonts->GetLittleTextScreenSize(text, 0x40);
    if (strlen(caption))
    {
        SIZE titleSize = g_deviceFonts->GetTextScreenSize(g_fontMeasureProbe, 0);
        // Native copies the original, untruncated caption and leaves stale caption
        // state untouched when the input caption is empty.
        strcpy((char*)dialog + 0x16, caption);
        *(BYTE*)((BYTE*)dialog + 0x14) = 1;
        dialog->SetCaptionHeight(titleSize.cy + 4);
    }
    SIZE size = {0, 0};
    switch (type)
    {
        case 0:
            width = textSize.cx + 40;
            height = dialog->GetCaptionHeight() + textSize.cy + buttonHeight + 25;
            input->SetVisible(false);
            input->SetEnabled(false);
            ((CDXUTControl*)list)->SetVisible(false);
            ((CDXUTControl*)list)->SetEnabled(false);
            break;
        case 1:
        {
            width = textSize.cx + 40;
            int captionHeight = dialog->GetCaptionHeight();
            height = (int)(dialog->GetFont(1)->nHeight * g_hookHudAspectThreshold + g_dialogEditPadding) + textSize.cy + buttonHeight + captionHeight + 25;
            input->SetVisible(true);
            input->SetEnabled(true);
            input->SetPasswordMode(false);
            input->SetText(g_pedEmptyDanceAnimation, false);
            ((CDXUTControl*)list)->SetVisible(false);
            ((CDXUTControl*)list)->SetEnabled(false);
            break;
        }
        case 3:
        {
            width = textSize.cx + 40;
            int captionHeight = dialog->GetCaptionHeight();
            height = (int)(dialog->GetFont(1)->nHeight * g_hookHudAspectThreshold + g_dialogEditPadding) + textSize.cy + buttonHeight + captionHeight + 25;
            input->SetVisible(true);
            input->SetEnabled(true);
            input->SetPasswordMode(true);
            input->SetText(g_pedEmptyDanceAnimation, false);
            ((CDXUTControl*)list)->SetVisible(false);
            ((CDXUTControl*)list)->SetEnabled(false);
            break;
        }
        case 2:
        {
            PopulateList(text, &size);
            width = size.cx + 40;
            if (width < 400)
                width = 400;
            if (width > 800)
                width = 800;
            if (width < buttonWidth * 2 + 30)
                width = buttonWidth * 2 + 30;
            int listHeight = size.cy + list->m_nBorder * 2;
            if (listHeight < 200)
                listHeight = 200;
            else if (listHeight > 400)
                listHeight = 400;
            height = dialog->GetCaptionHeight() + buttonHeight + listHeight + 15;
            ((CDXUTControl*)list)->SetLocation(5, 5);
            ((CDXUTControl*)list)->SetSize(width - 10, listHeight);
            input->SetVisible(false);
            input->SetEnabled(false);
            ((CDXUTControl*)list)->SetVisible(true);
            ((CDXUTControl*)list)->SetEnabled(true);
            ((DialogControlAccess*)list)->UpdateRects();
            break;
        }
        case 4:
        {
            PopulateTable(text, &size, FALSE);
            width = size.cx + 40;
            if (width < 400)
            {
                width = 400;
                int columns = list->m_nColumnCount;
                if (columns > 0)
                {
                    int i = 0;
                    int extra = (360 - size.cx) / columns;
                    for (; i != list->m_nColumnCount; i++)
                    {
                        int a = columnWidths[i] + extra;
                        int b = list->m_nColumnWidth[i] + extra;
                        columnWidths[i] = a;
                        list->m_nColumnWidth[i] = b;
                    }
                }
            }
            if (width < buttonWidth * 2 + 30)
                width = buttonWidth * 2 + 30;
            int listHeight = size.cy + list->m_nBorder * 2;
            if (listHeight < 200)
                listHeight = 200;
            else if (listHeight > 400)
                listHeight = 400;
            height = dialog->GetCaptionHeight() + buttonHeight + listHeight + 15;
            ((CDXUTControl*)list)->SetLocation(5, 5);
            ((CDXUTControl*)list)->SetSize(width - 10, listHeight);
            input->SetVisible(false);
            input->SetEnabled(false);
            ((CDXUTControl*)list)->SetVisible(true);
            ((CDXUTControl*)list)->SetEnabled(true);
            ((DialogControlAccess*)list)->UpdateRects();
            break;
        }
        case 5:
        {
            PopulateTable(text, &size, TRUE);
            width = size.cx + 40;
            if (width < 400)
            {
                width = 400;
                int columns = list->m_nColumnCount;
                if (columns > 0)
                {
                    int i = 0;
                    int extra = (360 - size.cx) / columns;
                    for (; i != list->m_nColumnCount; i++)
                    {
                        int a = columnWidths[i] + extra;
                        int b = list->m_nColumnWidth[i] + extra;
                        columnWidths[i] = a;
                        list->m_nColumnWidth[i] = b;
                    }
                }
            }
            if (width < buttonWidth * 2 + 30)
                width = buttonWidth * 2 + 30;
            int listHeight = size.cy + list->m_nBorder * 2;
            if (listHeight < 200)
                listHeight = 200;
            else if (listHeight > 400)
                listHeight = 400;
            SIZE headerSize = g_deviceFonts->GetLittleTextScreenSize(g_fontMeasureProbe, 0);
            height = dialog->GetCaptionHeight() + buttonHeight + headerSize.cy + listHeight + 15;
            ((CDXUTControl*)list)->SetLocation(5, headerSize.cy + 5);
            ((CDXUTControl*)list)->SetSize(width - 10, listHeight);
            input->SetVisible(false);
            input->SetEnabled(false);
            ((CDXUTControl*)list)->SetVisible(true);
            ((CDXUTControl*)list)->SetEnabled(true);
            ((DialogControlAccess*)list)->UpdateRects();
            break;
        }
    }
    if (strlen(secondButton))
    {
        ((CDXUTStatic*)dialog->GetControl(20, 0))->SetText(firstButton);
        ((CDXUTStatic*)dialog->GetControl(21, 0))->SetText(secondButton);
        dialog->GetControl(21, 0)->SetVisible(true);
    }
    else
    {
        ((CDXUTStatic*)dialog->GetControl(20, 0))->SetText(firstButton);
        ((CDXUTStatic*)dialog->GetControl(21, 0))->SetText(g_pedEmptyDanceAnimation);
        dialog->GetControl(21, 0)->SetVisible(false);
    }
    dialog->SetVisible(true);
    if (type == 1 || type == 3)
        dialog->RequestFocus(input);
    if (type == 2 || type == 4 || type == 5)
    {
        dialog->RequestFocus((CDXUTControl*)list);
        list->SelectItem(0);
    }
    Recalc();
    active = TRUE;
}

// 0x000700d0
void CDialog::Close(char response)
{
    if (!active)
        return;
    WORD dialogId = (WORD)id;
    int selection = -1;
    char reply[129];
    memset(reply, 0, sizeof(reply));
    BYTE length = 0;
    if (type == 2 || type == 4 || type == 5)
    {
        selection = list->GetSelectedIndex(-1);
        CDXUTListBox* selectedList = list;
        DXUTListBoxItem* item = selectedList->GetItem(selectedList->GetSelectedIndex(-1));
        if (item)
        {
            strncpy(reply, item->strText, 128);
        }
        ChatStripColorTags(reply);
        length = (BYTE)strlen(reply);
    }
    else if (type == 1 || type == 3)
    {
        strncpy(reply, input->GetText(), 128);
        length = (BYTE)strlen(reply);
    }
    if (serverSide)
    {
        RakNet::BitStream stream;
        stream.Write(dialogId);
        BYTE button = (BYTE)response;
        stream.Write(button);
        stream.Write((WORD)selection);
        stream.Write(length);
        if (length)
            stream.Write(reply, length);
        (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC(&g_dialogResponseRpcId, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    }
    Hide();
}

// 0x0006f460
void CDialog::ResetDialogControls(CDXUTDialog* parent)
{
    dialog = parent;
    if (!parent)
        return;
    list = new CDXUTListBox(dialog);
    dialog->AddControl((CDXUTControl*)list);
    ((CDXUTControl*)list)->SetLocation(10, 10);
    ((CDXUTControl*)list)->SetSize(width, height - 100);
    ((CDXUTControl*)list)->OnInit();
    ((CDXUTControl*)list)->GetElement(0)->TextureColor.Init(0xc8ffffff, 0xc8808080, 0);
    list->m_nColumnCount = 0;
    ((CDXUTControl*)list)->SetEnabled(false);
    ((CDXUTControl*)list)->SetVisible(false);
    dialog->AddButton(20, "BUTTON1", 10, 5, buttonWidth, buttonHeight, 0, false, 0);
    dialog->AddButton(21, "BUTTON2", 110, 5, buttonWidth, buttonHeight, 0, false, 0);
    dialog->AddIMEEditBox(19, g_pedEmptyDanceAnimation, 10, 175, 570, 40, true, &input);
    if (g_pConfig->GetIntValue("ime"))
    {
        CDXUTIMEEditBox::EnableImeSystem(true);
        CDXUTIMEEditBox::StaticOnCreateDevice();
    }
    input->GetElement(0)->TextureColor.Init(0xf0050505, 0xc8808080, 0);
    input->SetTextColor(0xffffffff);
    input->SetCaretColor(0xff969696);
    input->SetSelectedBackColor(0xffb92228);
    input->SetSelectedTextColor(0xff0a0a0f);
    input->SetEnabled(false);
    input->SetVisible(false);
}
