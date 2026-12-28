#ifndef RENDERPANEL_H
#define RENDERPANEL_H

#include <windows.h>

#include <static_assert.h>

struct IDirect3DDevice9;
class CDXUTDialog;
#pragma pack(push, 1)
class CRenderPanel
{
public:
    IDirect3DDevice9* device;
    int x, y, width, height;
    int sliderWidth, sliderHeight, rowHeight;
    CDXUTDialog* dialog;
    BOOL shown;
    // 0x00060d80
    BOOL IsShown()
    {
        return shown;
    }
    // 0x00071100
    CRenderPanel(IDirect3DDevice9* device);
    // 0x00071140
    void ResetDialogControls(CDXUTDialog* dialog);
    // 0x000712c0
    void UpdateLayout();
    // 0x00071320
    void GetRect(RECT* out);
    // 0x00071350
    void Show();
    // 0x000713c0
    void Hide();
    // 0x000713d0
    void ProcessControls();
    // 0x00071480
    void DrawLabels();
    // 0x00071560
    void Draw();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CRenderPanel) == 0x28);

#endif // RENDERPANEL_H
