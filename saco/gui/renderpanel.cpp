#include "gui/renderpanel.h"

#include "gui/gui.h"
#include "gui/objectedit.h"
#include "net/objectpool.h"
#include "render/fontrender.h"

#include <DXUT.h>
#include <DXUTgui.h>

#include <string.h>
// 0x0011c75c
const char g_renderPanelTitle[10] = "Transform";
// 0x000710d0
void CDXUTSlider::SetColorOverride(D3DXCOLOR color)
{
    m_bColorOverride = true;
    m_ColorOverride = color;
}

// 0x00071100
CRenderPanel::CRenderPanel(IDirect3DDevice9* device)
{
    this->device = device;
    dialog = 0;
    shown = 0;
    width = 280;
    height = 150;
    sliderWidth = 210;
    sliderHeight = 30;
    rowHeight = 38;
}

// 0x00071140
void CRenderPanel::ResetDialogControls(CDXUTDialog* parent)
{
    dialog = parent;
    if (!parent)
        return;
    dialog->AddSlider(30, 50, 10, sliderWidth, sliderHeight, -100, 100, 0, false, 0);
    dialog->GetSlider(30)->SetColorOverride(D3DXCOLOR(0xff9999cc));
    int secondY = rowHeight + 10;
    dialog->AddSlider(32, 50, secondY, sliderWidth, sliderHeight, -100, 100, 0, false, 0);
    dialog->GetSlider(32)->SetColorOverride(D3DXCOLOR(0xffcc9999));
    int thirdY = rowHeight + secondY;
    dialog->AddSlider(34, 50, thirdY, sliderWidth, sliderHeight, -100, 100, 0, false, 0);
    dialog->GetSlider(34)->SetColorOverride(D3DXCOLOR(0xff99cc99));
}

// Unreferenced in the original binary.
// 0x000712b0
int __stdcall RenderPanelStub000712b0(int, int, int)
{
    return 0;
}

// 0x000712c0
void CRenderPanel::UpdateLayout()
{
    dialog->SetSize(width, height);
    RECT rect;
    GetClientRect((*(HWND*)0x00c97c1c), &rect);
    x = rect.right - width - 5;
    y = rect.bottom - height - 10;
    dialog->SetLocation(x, y);
}

// 0x00071320
void CRenderPanel::GetRect(RECT* out)
{
    out->left = x;
    out->right = width + out->left;
    out->top = y;
    out->bottom = height + out->top;
}

// 0x00071350
void CRenderPanel::Show()
{
    SIZE measured = g_deviceFonts->GetTextScreenSize("Y", 0);
    dialog->SetCaptionText(g_renderPanelTitle);
    dialog->EnableCaption(true);
    dialog->SetCaptionHeight(measured.cy + 4);
    dialog->SetVisible(true);
    UpdateLayout();
    shown = 1;
}

// 0x000713c0
void CRenderPanel::Hide()
{
    dialog->SetVisible(false);
    shown = 0;
}

// 0x000713d0
void CRenderPanel::ProcessControls()
{
    if (!dialog)
        return;
    int value;
    value = dialog->GetSlider(30)->GetValue();
    if (value)
        g_deviceObjectEdit->ApplyChanges(0, value * 0.001f);
    value = dialog->GetSlider(32)->GetValue();
    if (value)
        g_deviceObjectEdit->ApplyChanges(1, value * 0.001f);
    value = dialog->GetSlider(34)->GetValue();
    if (value)
        g_deviceObjectEdit->ApplyChanges(2, value * 0.001f);
}

// 0x00071480
void CRenderPanel::DrawLabels()
{
    CObjectEdit* editor = g_deviceObjectEdit;
    ID3DXFont* font = editor->smallFont;
    if (!font)
        return;
    RECT rect;
    rect.left = x + 25;
    rect.top = y + dialog->GetCaptionHeight() + 30;
    rect.right = rect.left + 1;
    rect.bottom = rect.top + 1;
    font->DrawTextA(0, editor->GetRenderChar(0), 1, &rect, 0x105, 0xff9999cc);
    rect.top = rect.top + rowHeight;
    rect.bottom = rect.top + 1;
    font->DrawTextA(0, g_deviceObjectEdit->GetRenderChar(1), 1, &rect, 0x105, 0xffcc9999);
    rect.top = rect.top + rowHeight;
    rect.bottom = rect.top + 1;
    font->DrawTextA(0, g_deviceObjectEdit->GetRenderChar(2), 1, &rect, 0x105, 0xff99cc99);
}

// 0x00071560
void CRenderPanel::Draw()
{
    if (!shown)
        return;
    ProcessControls();
    if (dialog)
        dialog->OnRender(10.0f);
    DrawLabels();
}
