#include "gui/renderpanel.h"

#include "gui/gui.h"
#include "gui/objectedit.h"
#include "net/objectpool.h"
#include "render/fontrender.h"

#include <DXUT.h>
#include <DXUTgui.h>

#include <string.h>

const char g_renderPanelTitle[10] = "Transform";

CRenderPanel::CRenderPanel(IDirect3DDevice9* device)
{
    DWORD* state = (DWORD*)nativeState;
    state[0] = (DWORD)device;
    state[8] = 0;
    state[9] = 0;
    state[3] = 280;
    state[4] = 150;
    state[5] = 210;
    state[6] = 30;
    state[7] = 38;
}

void CDXUTSlider::SetColorOverride(D3DXCOLOR color)
{
    BYTE* slider = (BYTE*)this;
    slider[0x76] = 1;
    memcpy(slider + 0x77, &color, sizeof(color));
}

void CRenderPanel::ResetDialogControls(CDXUTDialog* dialog)
{
    DWORD* state = (DWORD*)nativeState;
    state[8] = (DWORD)dialog;
    if (!dialog)
        return;
    const float low = 0.6f;
    const float high = 0.80000007f;
    dialog->AddSlider(30, 50, 10, state[5], state[6], -100, 100, 0, false, 0);
    ((CDXUTDialog*)state[8])->GetSlider(30)->SetColorOverride(D3DXCOLOR(low, low, high, 1.0f));
    int secondY = (LONG)(state[7] + 10);
    ((CDXUTDialog*)state[8])->AddSlider(32, 50, secondY, state[5], state[6], -100, 100, 0, false, 0);
    ((CDXUTDialog*)state[8])->GetSlider(32)->SetColorOverride(D3DXCOLOR(high, low, low, 1.0f));
    int thirdY = (LONG)(state[7] + (DWORD)secondY);
    ((CDXUTDialog*)state[8])->AddSlider(34, 50, thirdY, state[5], state[6], -100, 100, 0, false, 0);
    ((CDXUTDialog*)state[8])->GetSlider(34)->SetColorOverride(D3DXCOLOR(low, high, low, 1.0f));
}

void CRenderPanel::ProcessControls()
{
    DWORD* state = (DWORD*)nativeState;
    if (!state[8])
        return;
    int value;
    value = *(int*)((BYTE*)((CDXUTDialog*)state[8])->GetControl(30, 5) + 0x4d);
    if (value)
        ((CObjectEdit*)g_deviceObjectEdit)->ApplyChanges(0, value * g_objectPoolSecondsPerTick);
    value = *(int*)((BYTE*)((CDXUTDialog*)state[8])->GetControl(32, 5) + 0x4d);
    if (value)
        ((CObjectEdit*)g_deviceObjectEdit)->ApplyChanges(1, value * g_objectPoolSecondsPerTick);
    value = *(int*)((BYTE*)((CDXUTDialog*)state[8])->GetControl(34, 5) + 0x4d);
    if (value)
        ((CObjectEdit*)g_deviceObjectEdit)->ApplyChanges(2, value * g_objectPoolSecondsPerTick);
}

void CRenderPanel::DrawLabels()
{
    CObjectEdit* editor = (CObjectEdit*)g_deviceObjectEdit;
    ID3DXFont* font = editor->smallFont;
    if (!font)
        return;
    DWORD* state = (DWORD*)nativeState;
    RECT rect;
    rect.left = (LONG)(state[1] + 25);
    rect.top = (LONG)(state[2] + *(DWORD*)((BYTE*)state[8] + 0x126) + 30);
    rect.right = (LONG)((DWORD)rect.left + 1);
    rect.bottom = (LONG)((DWORD)rect.top + 1);
    font->DrawTextA(0, editor->GetRenderChar(0), 1, &rect, 0x105, 0xff9999cc);
    rect.top = (LONG)((DWORD)rect.top + state[7]);
    rect.bottom = (LONG)((DWORD)rect.top + 1);
    font->DrawTextA(0, ((CObjectEdit*)g_deviceObjectEdit)->GetRenderChar(1), 1, &rect, 0x105, 0xffcc9999);
    rect.top = (LONG)((DWORD)rect.top + state[7]);
    rect.bottom = (LONG)((DWORD)rect.top + 1);
    font->DrawTextA(0, ((CObjectEdit*)g_deviceObjectEdit)->GetRenderChar(2), 1, &rect, 0x105, 0xff99cc99);
}

void CRenderPanel::Draw()
{
    DWORD* state = (DWORD*)nativeState;
    if (!state[9])
        return;
    ProcessControls();
    CDXUTDialog* dialog = (CDXUTDialog*)state[8];
    if (dialog)
        dialog->OnRender(10.0f);
    DrawLabels();
}
