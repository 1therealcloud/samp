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
        m_bEnabled = 0;
        m_wHoverID = 0xffff;
        m_dwHoverColor = 0xffffffff;
    }
    // 0x0000e420
    DWORD IsEnabled()
    {
        return m_bEnabled;
    }
    DWORD m_bEnabled, m_dwHoverColor;
    WORD m_wHoverID;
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

#endif // TEXTDRAWSELECTION_H
