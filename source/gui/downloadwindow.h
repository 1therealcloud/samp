#ifndef DOWNLOADWINDOW_H
#define DOWNLOADWINDOW_H

#include <windows.h>

#include <static_assert.h>

struct IDirect3DDevice9;
class CDXUTDialog;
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
// The record storage is the first subobject of the window.
template <class T>
struct DownloadRecordStorage
{
    BYTE nativeState[0x260];

    // 0x0006a410
    inline DownloadRecordStorage();
    // 0x0006aa00
    ~DownloadRecordStorage();
    // first two dwords are a pointer array
    // 0x0006a420
    T* GetRecord(DWORD index);
    // 0x0006a440
    int GetFilesCount();
    // 0x0006a450
    __declspec(noinline) bool ResizeRecords(DWORD count);
};

class CDownloadWindow : public DownloadRecordStorage<DownloadRecord>
{
public:
    // 0x00008220
    DWORD IsShown()
    {
        return *(DWORD*)(nativeState + 0x30);
    }
    // 0x0006a4c0
    void TrimRecords();
    // 0x0006a610
    int FindRecord(DWORD id);
    // 0x0006a640
    void ResetRecordStorage();
    // 0x0006a650
    int AddRecord(DownloadRecord* record);
    // 0x0006a6b0
    bool RemoveRecord(DWORD index);
    // 0x0006a6e0
    void ClearRecords();
    // 0x0006a720
    void UpdateRecord(BYTE type, DWORD id, BYTE status, DWORD downloaded, DWORD total, int error, const char* detail);
    // 0x0006ab10
    void Hide();
    // 0x0006aa10
    CDownloadWindow(IDirect3DDevice9* device);
    // Also lays out the dialog and list control.
    // 0x0006a1a0
    void ResetFonts();
    // 0x0006a280
    void GetRect(RECT* out);
    // 0x0006a2b0
    void Show(DWORD mode);
    // 0x0006a350
    void Draw();
    // 0x0006a500
    void ResetDialogControls(CDXUTDialog* dialog);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CDownloadWindow) == 0x260);
// 0x0011b918
extern const float g_downloadKilobytesPerByte;

#endif // DOWNLOADWINDOW_H
