#ifndef TEXTDRAWSELECTION_H
#define TEXTDRAWSELECTION_H

#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
class CTextDrawSelection
{
public:
    // 0x000c5120
    CTextDrawSelection()
    {
        enabled = 0;
        unknown08 = 0xffff;
        unknown04 = 0xffffffff;
    }
    // 0x0000e420
    DWORD IsEnabled()
    {
        return enabled;
    }
    DWORD enabled, unknown04;
    WORD unknown08;
    // 0x00070ee0
    void Enable(DWORD color);
    // 0x00070db0
    void UpdateHovered();
    // 0x00070f20
    void SendNotification();
    // 0x00070d50
    void ResetTextDraws();
    // 0x00071010
    BOOL MsgProc(UINT message, WPARAM wparam, LPARAM lparam);
    // 0x00070fc0
    void Disable();
    // 0x00070eb0
    void Process();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CTextDrawSelection) == 10);
// 0x001182f8
extern const int g_textDrawClickRpc;
#if defined(MATCHING)
#define g_textDrawClickRpc (*(const int*)"S")
#endif

#endif // TEXTDRAWSELECTION_H
