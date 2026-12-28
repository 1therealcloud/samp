#ifndef CMDWINDOW_H
#define CMDWINDOW_H

#include <d3d9.h>

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

class CDXUTDialog;
class CDXUTEditBox;
typedef void(__cdecl* InputCommand)(char*);
// inline
struct InputRect : RECT
{
    InputRect()
    {
        left = 0;
        top = 0;
        right = 0;
        bottom = 0;
    }
};
#pragma pack(push, 1)
class CCmdWindow
{
public:
    // Returns the raw DWORD; distinct from the AL bool getter IsActive.
    // 0x00002e80
    DWORD isEnabled()
    {
        return m_bEnabled;
    }
    IDirect3DDevice9* m_pD3DDevice;
    CDXUTDialog* m_pGameUI;
    CDXUTEditBox* m_pEditControl;
    InputCommand m_pCmds[144];
    char m_szCmdNames[144][33];
    int m_iCmdCount;
    BOOL m_bEnabled;
    char m_szInputBuffer[129], m_szRecallBuffer[10][129], m_szCurBuffer[129];
    int m_iCurrentRecallAt, m_iTotalRecalls;
    InputCommand m_pDefaultCmd;
    // 0x00068e10
    CCmdWindow(IDirect3DDevice9*);
    // 0x00068e80
    InputRect* GetRect(InputRect*);
    // 0x00068ec0
    void Enable();
    // 0x00068fc0
    void Disable();
    // 0x00069010
    void AddToRecallBuffer(const char*);
    // 0x00069070
    void RecallUp();
    // 0x000690e0
    void RecallDown();
    // 0x00069130
    void EnableCursor();
    // 0x00069150
    InputCommand GetCmdHandler(const char*);
    // 0x000691a0
    void AddDefaultCmdProc(InputCommand);
    // 0x000691b0
    void AddCmdProc(const char*, InputCommand);
    // 0x00069210
    BOOL MsgProc(int, int, int);
    // 0x00069280
    void ResetDialogControls(CDXUTDialog*);
    // 0x00069340
    void SendToServer(const char*);
    // 0x00069410
    void ProcessInput();
    // 0x00069250
    bool IsActive();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CCmdWindow) == 0x1afc);
STATIC_ASSERT(offsetof(CCmdWindow, m_bEnabled) == 0x14e0);
STATIC_ASSERT(offsetof(CCmdWindow, m_szRecallBuffer) == 0x1565);

#endif // CMDWINDOW_H
