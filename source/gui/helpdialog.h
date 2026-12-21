#ifndef HELPDIALOG_H
#define HELPDIALOG_H

#include <windows.h>
struct IDirect3DDevice9;
class CHelpDialog
{
public:
    BYTE nativeState[0x4];
    // 0x0006b560
    CHelpDialog(IDirect3DDevice9* device);
    // 0x0006b570
    void Show();
};
// 0x0011c498
extern const char g_helpDialogText[420];

#endif // HELPDIALOG_H
