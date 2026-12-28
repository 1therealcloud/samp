#ifndef DOWNLOADWINDOW_H
#define DOWNLOADWINDOW_H

#include <windows.h>

#include <static_assert.h>

#include "game/modelarray.h"

struct IDirect3DDevice9;
class CDXUTDialog;
class CDXUTListBox;
#pragma pack(push, 1)
// Packed download record.
struct DownloadRecord
{
    DWORD row;
    BYTE type;
    DWORD id;
    BYTE status;
    DWORD downloaded, total;
};
STATIC_ASSERT(sizeof(DownloadRecord) == 18);
class CDownloadWindow
{
public:
    CModelArray<DownloadRecord*> records;
    IDirect3DDevice9* device;
    int x, y, width, height;
    int buttonWidth, buttonHeight; // never used
    int contentHeight;
    CDXUTDialog* dialog;
    CDXUTListBox* list;
    BOOL shown;
    int columnCount;
    char columnTitles[4][129];
    int columnWidths[4];
    int completedCount, requestedCount;
    DWORD speedTick, speedBytes;
    float speed; // KB/s

    // 0x00008220
    BOOL IsShown()
    {
        return shown;
    }
    // 0x0006a610
    int FindRecord(DWORD id);
    // 0x0006a6e0
    void ClearRecords();
    // 0x0006a720
    void UpdateRecord(BYTE type, DWORD id, BYTE status, DWORD downloaded, DWORD total, int error, const char* detail);
    // 0x0006ab10
    void Hide();
    // 0x0006aa10
    CDownloadWindow(IDirect3DDevice9* device);
    // inline
    ~CDownloadWindow()
    {
        records.Clear();
    }
    // Also lays out the dialog and list control.
    // 0x0006a1a0
    void ResetFonts();
    // 0x0006a280
    void GetRect(RECT* out);
    // 0x0006a2b0
    void Show(int count);
    // 0x0006a350
    void Draw();
    // 0x0006a500
    void ResetDialogControls(CDXUTDialog* dialog);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CDownloadWindow) == 0x260);

#endif // DOWNLOADWINDOW_H
