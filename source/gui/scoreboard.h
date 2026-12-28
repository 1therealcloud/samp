#ifndef SCOREBOARD_H
#define SCOREBOARD_H

#include <DXUTgui.h>
#include <d3dx9.h>

#include <static_assert.h>

#include "net/playerpool.h"

#pragma pack(push, 1)
struct PLAYER_SCORE_INFO
{
    DWORD dwColor;
    char szName[29];
    DWORD dwId;
    int iScore;
    DWORD dwPing;
};
class CScoreBoard
{
public:
    BOOL m_bEnabled;
    int m_iPlayerCount;
    float m_fScreenOffsetX, m_fScreenOffsetY, m_fScalar, m_fWidth, m_fHeight, m_fHeaderHeight;
    DWORD unknown20;
    float m_fIdWidthRatio, m_fScoreWidthRatio, m_fNameWidthRatio;
    IDirect3DDevice9* m_pDevice;
    CDXUTDialog* m_pGameUI;
    CDXUTListBox* m_pListBox;
    DWORD unknown3c;
    int m_iSortMode;
    // 0x0006e460
    CScoreBoard(IDirect3DDevice9* device);
    // 0x0006e360
    void Recalc();
    // 0x0006e3c0
    void GetRect(RECT* rect);
    // 0x0006e410
    void Disable(bool restoreCursor);
    // 0x0006ee10
    void Enable();
    // 0x0006e4e0
    void ResetDialogControls(CDXUTDialog* parent);
    // 0x0006e640
    void SendNotification();
    // 0x0006e760
    void UpdateList();
    // 0x0006eaf0
    void Draw();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CScoreBoard) == 0x44);
STATIC_ASSERT(sizeof(PLAYER_SCORE_INFO) == 45);
// 0x0006e310
void SwapPlayerInfo(PLAYER_SCORE_INFO* first, PLAYER_SCORE_INFO* second);

#endif // SCOREBOARD_H
