#include "gui/downloadwindow.h"

#include "game/vehicle.h"
#include "gui/gui.h"
#include "gui/objectedit.h"
#include "render/fontrender.h"

#include <DXUTgui.h>
#include <GetTime.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x0006a190
int __stdcall DownloadWindowStub0006a190(int, int, int)
{
    return 0;
}

// 0x0006aa10
CDownloadWindow::CDownloadWindow(IDirect3DDevice9* device)
{
    this->device = device;
    dialog = 0;
    shown = 0;
    width = 640;
    height = 300;
    buttonWidth = 210;
    buttonHeight = 30;
    columnCount = 3;
    strcpy(columnTitles[0], "Type");
    strcpy(columnTitles[1], "ID");
    strcpy(columnTitles[2], "Progress");
    columnWidths[0] = 180;
    columnWidths[1] = 220;
    completedCount = 0;
    requestedCount = -1;
    DWORD started = RakNet::GetTime();
    speed = 0.0f;
    speedBytes = 0;
    speedTick = started;
}

// 0x0006ab10
void CDownloadWindow::Hide()
{
    dialog->SetVisible(false);
    shown = 0;
    ClearRecords();
    completedCount = 0;
    requestedCount = -1;
}

// 0x0006a1a0
void CDownloadWindow::ResetFonts()
{
    dialog->SetSize(width, height);
    RECT client;
    GetClientRect((*(HWND*)0x00c97c1c), &client);
    int left = client.right / 2 - width / 2;
    int top = client.bottom / 2 - height / 2;
    x = left;
    y = top;
    dialog->SetLocation(left, top);
    contentHeight = height - dialog->GetCaptionHeight();
    SIZE measured = g_deviceFonts->GetLittleTextScreenSize("Y", 0);
    list->SetLocation(2, measured.cy + 2);
    int listHeight = contentHeight - measured.cy - 4;
    int listWidth = width - 4;
    list->SetSize(listWidth, listHeight);
}

// 0x0006a280
void CDownloadWindow::GetRect(RECT* out)
{
    out->left = x;
    out->right = out->left + width;
    out->top = y;
    out->bottom = out->top + height;
}

// 0x0006a2b0
void CDownloadWindow::Show(int count)
{
    requestedCount = count;
    SIZE measured = g_deviceFonts->GetTextScreenSize("Y", 0);
    dialog->SetCaptionText("Updating models..");
    dialog->EnableCaption(true);
    dialog->SetCaptionHeight(measured.cy + 4);
    dialog->EnableKeyboardInput(false);
    dialog->EnableMouseInput(false);
    dialog->SetVisible(true);
    if (list)
    {
        list->SetVisible(true);
        list->SetEnabled(true);
    }
    ResetFonts();
    shown = 1;
}

// 0x0006a350
void CDownloadWindow::Draw()
{
    if (!shown)
        return;
    if (dialog)
        dialog->OnRender(10.0f);
    RECT rect;
    GetRect(&rect);
    rect.top = rect.top + dialog->GetCaptionHeight() + 3;
    rect.left = rect.left + 16;
    int column = 0;
    if (columnCount > 0)
    {
        const int* columnWidth = columnWidths;
        const char* title = columnTitles[0];
        do
        {
            g_deviceFonts->DrawLittleText(0, title, rect, 0x120, 0xffa9c4e4, TRUE);
            rect.left = rect.left + *columnWidth;
            ++column;
            ++columnWidth;
            title += 129;
        }
        while (column < columnCount);
    }
}

// 0x0006a500
void CDownloadWindow::ResetDialogControls(CDXUTDialog* parent)
{
    dialog = parent;
    if (!parent)
        return;
    list = new CDXUTListBox(dialog);
    dialog->AddControl(list);
    list->SetLocation(2, 2);
    list->SetSize(width - 4, height - 35);
    list->OnInit();
    list->GetElement(0)->TextureColor.Init(0xc8ffffff, 0xc8808080, 0);
    list->SetEnabled(false);
    list->SetVisible(false);
    list->SetColumnCount(2);
    list->SetColumnWidth(0, columnWidths[0]);
    list->SetColumnWidth(1, columnWidths[1]);
}

// 0x0006a610
int CDownloadWindow::FindRecord(DWORD id)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; ++i)
        if (records.Get(i)->id == id)
            return (int)i;
    return -1;
}

// 0x0006a6e0
void CDownloadWindow::ClearRecords()
{
    int count = (int)records.GetCount();
    for (int i = 0; i < count; i++)
    {
        DownloadRecord* record = records.Get(i);
        if (record)
        {
            free(record);
            records.Remove(i);
        }
    }
    list->RemoveAllItems();
}

// 0x0006a720
void CDownloadWindow::UpdateRecord(BYTE type, DWORD id, BYTE status, DWORD downloaded, DWORD total, int error, const char* detail)
{
    int index = FindRecord(id);
    DownloadRecord* record;
    DWORD delta;
    BYTE currentStatus;
    char text[68];
    if (index == -1)
    {
        record = (DownloadRecord*)calloc(1, sizeof(DownloadRecord));
        record->type = type;
        record->id = id;
        record->status = status;
        record->downloaded = downloaded;
        delta = downloaded;
        record->total = total;
        if (type == 1)
            _snprintf(text, 64, "Model");
        else
            _snprintf(text, 64, "Texture");
        list->AddItem(text, (void*)0xffffffff, -1);
        record->row = records.GetCount();
        records.Insert(record);
        _snprintf(text, 64, "0x%X", id);
        list->SetSubItemText(record->row, 0, text);
        list->SelectItem(record->row);
        currentStatus = status;
        list->GetItem(record->row)->bNoHighlight = true;
    }
    else
    {
        record = records.Get(index);
        DWORD previousDownloaded = record->downloaded;
        currentStatus = status;
        record->status = currentStatus;
        delta = downloaded - previousDownloaded;
        record->downloaded = downloaded;
    }
    float percentage = 0.0f;
    if (downloaded > 0 && record->total > 0)
        percentage = (float)downloaded * 100.0f / (float)record->total;
    speedBytes += delta;
    if ((LONG)(RakNet::GetTime() - speedTick) > 1000)
    {
        speedTick = RakNet::GetTime();
        DWORD bytes = speedBytes;
        speed = 0.0f;
        if (bytes > 0)
        {
            speed = (float)bytes * 0.0009765625f;
        }
        speedBytes = 0;
    }
    if (currentStatus == 0)
        _snprintf(text, 64, "0%%");
    else if (currentStatus == 1)
        _snprintf(text, 64, "%.0f%%", (double)percentage);
    else if (currentStatus == 3)
    {
        if (detail)
            _snprintf(text, 64, "{CC8888}(%d) %.16s..", error, detail);
        else
            _snprintf(text, 64, "{CC8888}Error(%d) %d/%d", error, record->downloaded, record->total);
    }
    else if (currentStatus == 4)
    {
        completedCount++;
        _snprintf(text, 64, "{77AA77}%.0f%%", (double)percentage);
    }
    // Other native statuses leave the previous or untouched local text in place.
    list->SetSubItemText(record->row, 1, text);
    if (requestedCount > 0)
    {
        char title[68];
        _snprintf(title, 64, "Updating models.. [%d/%d] (%.2f KB/s)", completedCount, requestedCount, (double)speed);
        dialog->SetCaptionText(title);
    }
}
