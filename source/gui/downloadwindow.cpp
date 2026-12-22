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


#if defined(MATCHING)
// 0x0006a190
int __stdcall DownloadWindowStub0006a190(int, int, int)
{
    return 0;
}
#endif

// 0x0006aa10
CDownloadWindow::CDownloadWindow(IDirect3DDevice9* device)
{
    DWORD* state = (DWORD*)this;
    state[2] = (DWORD)device;
    state[10] = 0;
    state[12] = 0;
    state[5] = 640;
    state[6] = 300;
    state[7] = 210;
    state[8] = 30;
    state[13] = 3;
    memcpy((BYTE*)this + 0x38, "Type", 5);
    memcpy((BYTE*)this + 0xb9, "ID", 3);
    memcpy((BYTE*)this + 0x13a, "Progress", 9);
    state[0x8f] = 180;
    state[0x90] = 220;
    state[0x93] = 0;
    state[0x94] = 0xffffffff;
    DWORD started = RakNet::GetTime();
    state[0x97] = 0;
    state[0x96] = 0;
    state[0x95] = started;
}

// 0x0006ab10
void CDownloadWindow::Hide()
{
    DWORD* state = (DWORD*)this;
    ((BYTE*)state[10])[0x13] = 0;
    state[12] = 0;
    ClearRecords();
    state[0x93] = 0;
    state[0x94] = 0xffffffff;
}

// 0x0006a1a0
void CDownloadWindow::ResetFonts()
{
    DWORD* state = (DWORD*)this;
    ((CDXUTDialog*)state[10])->SetSize((int)state[5], (int)state[6]);
    RECT client;
    GetClientRect((*(HWND*)0x00c97c1c), &client);
    DWORD left = (DWORD)(client.right / 2) - (DWORD)((LONG)state[5] / 2);
    DWORD top = (DWORD)(*(const volatile LONG*)&client.bottom / 2) - (DWORD)((LONG)state[6] / 2);
    state[3] = left;
    state[4] = top;
    ((CDXUTDialog*)state[10])->SetLocation((int)left, (int)top);
    state[9] = state[6] - ((CDXUTDialog*)state[10])->GetCaptionHeight();
    SIZE measured = g_deviceFonts->GetLittleTextScreenSize(g_fontMeasureProbe, 0);
    CDXUTControl* list = (CDXUTControl*)state[11];
    list->SetLocation(2, (LONG)((DWORD)measured.cy + 2));
    DWORD listHeight = state[9] - (DWORD)measured.cy - 4;
    DWORD listWidth = state[5] - 4;
    list = (CDXUTControl*)state[11];
    list->SetSize((LONG)listWidth, (LONG)listHeight);
}

// 0x0006a280
void CDownloadWindow::GetRect(RECT* out)
{
    DWORD* state = (DWORD*)this;
    out->left = state[3];
    out->right = (LONG)(state[5] + (DWORD)out->left);
    out->top = state[4];
    out->bottom = (LONG)(state[6] + (DWORD)out->top);
}

// 0x0006a2b0
void CDownloadWindow::Show(DWORD mode)
{
    DWORD* state = (DWORD*)this;
    state[0x94] = mode;
    SIZE measured = g_deviceFonts->GetTextScreenSize(g_fontMeasureProbe, 0);
    ((CDXUTDialog*)state[10])->SetCaptionText("Updating models..");
    ((CDXUTDialog*)state[10])->EnableCaption(true);
    ((CDXUTDialog*)state[10])->SetCaptionHeight(measured.cy + 4);
    ((CDXUTDialog*)state[10])->EnableKeyboardInput(false);
    ((CDXUTDialog*)state[10])->EnableMouseInput(false);
    ((CDXUTDialog*)state[10])->SetVisible(true);
    if (state[11])
    {
        ((CDXUTControl*)state[11])->SetVisible(true);
        ((CDXUTControl*)state[11])->SetEnabled(true);
    }
    ResetFonts();
    state[12] = 1;
}

// 0x0006a350
void CDownloadWindow::Draw()
{
    DWORD* state = (DWORD*)this;
    if (!state[12])
        return;
    CDXUTDialog* dialog = (CDXUTDialog*)state[10];
    if (dialog)
        dialog->OnRender(10.0f);
    RECT rect;
    GetRect(&rect);
    rect.top = (LONG)((DWORD)rect.top + ((CDXUTDialog*)state[10])->GetCaptionHeight() + 3);
    rect.left = (LONG)((DWORD)rect.left + 16);
    int column = 0;
    if ((LONG)state[13] > 0)
    {
        const DWORD* width = (const DWORD*)((BYTE*)this + 0x23c);
        const char* title = (const char*)this + 0x38;
        do
        {
            g_deviceFonts->DrawLittleText(0, title, rect, 0x120, 0xffa9c4e4, TRUE);
            rect.left = (LONG)((DWORD)rect.left + *width);
            ++column;
            ++width;
            title += 129;
        }
        while (column < (LONG)state[13]);
    }
}

// 0x0006a500
void CDownloadWindow::ResetDialogControls(CDXUTDialog* dialog)
{
    DWORD* state = (DWORD*)this;
    state[10] = (DWORD)dialog;
    if (!dialog)
        return;
    CDXUTListBox* created = new CDXUTListBox((CDXUTDialog*)state[10]);
    state[11] = (DWORD)created;
    ((CDXUTDialog*)state[10])->AddControl(created);
    ((CDXUTControl*)state[11])->SetLocation(2, 2);
    ((CDXUTControl*)state[11])->SetSize((LONG)(state[5] - 4), (LONG)(state[6] - 35));
    ((CDXUTControl*)state[11])->OnInit();
    ((CDXUTListBox*)state[11])->GetElement(0)->TextureColor.Init(0xc8ffffff, 0xc8808080, 0);
    ((CDXUTControl*)state[11])->SetEnabled(false);
    ((CDXUTControl*)state[11])->SetVisible(false);
    ((CDXUTListBox*)state[11])->SetColumnCount(2);
    ((CDXUTListBox*)state[11])->SetColumnWidth(0, (int)state[0x8f]);
    ((CDXUTListBox*)state[11])->SetColumnWidth(1, (int)state[0x90]);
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
    ((CDXUTListBox*)((DWORD*)this)[11])->RemoveAllItems();
}

// 0x0006a720
void CDownloadWindow::UpdateRecord(BYTE type, DWORD id, BYTE status, DWORD downloaded, DWORD total, int error, const char* detail)
{
    DWORD* state = (DWORD*)this;
    int index = FindRecord(id);
    DownloadRecord* record;
    DWORD delta;
    BYTE currentStatus;
    char text[68];
    if (index == -1)
    {
        record = (DownloadRecord*)calloc(1, 18);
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
        ((CDXUTListBox*)state[11])->AddItem(text, (void*)0xffffffff, -1);
        record->row = records.GetCount();
        records.Insert(record);
        _snprintf(text, 64, "0x%X", id);
        ((CDXUTListBox*)state[11])->SetSubItemText(record->row, 0, text);
        ((CDXUTListBox*)state[11])->SelectItem(record->row);
        currentStatus = status;
        ((CDXUTListBox*)state[11])->GetItem(record->row)->bNoHighlight = true;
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
        percentage = (float)downloaded * g_vehicleTrainSpeedMaximum / (float)record->total;
    state[0x96] += delta;
    if ((LONG)(RakNet::GetTime() - state[0x95]) > 1000)
    {
        state[0x95] = RakNet::GetTime();
        DWORD bytes = state[0x96];
        state[0x97] = 0;
        if (bytes > 0)
        {
            float speed = (float)bytes * 0.0009765625f;
            memcpy(&state[0x97], &speed, 4);
        }
        state[0x96] = 0;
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
        state[0x93]++;
        _snprintf(text, 64, "{77AA77}%.0f%%", (double)percentage);
    }
    // Other native statuses leave the previous or untouched local text in place.
    ((CDXUTListBox*)state[11])->SetSubItemText(record->row, 1, text);
    if ((LONG)state[0x94] > 0)
    {
        char title[68];
        _snprintf(title, 64, "Updating models.. [%d/%d] (%.2f KB/s)", state[0x93], state[0x94], (double)*(const float*)&state[0x97]);
        strcpy((char*)state[10] + 0x16, title);
    }
}
