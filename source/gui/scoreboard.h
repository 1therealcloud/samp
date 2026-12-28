#ifndef SCOREBOARD_H
#define SCOREBOARD_H

#include <DXUTgui.h>
#include <d3dx9.h>

#include <static_assert.h>

#include "net/playerpool.h"

#pragma pack(push, 1)
struct PLAYER_SCORE_INFO
{
    DWORD color;
    char name[29];
    DWORD id;
    int score;
    DWORD ping;
};
class CScoreBoard
{
public:
    BOOL enabled;
    int playerCount;
    float x, y, scale, width, height, headerHeight;
    DWORD unknown20;
    float idWidthRatio, scoreWidthRatio, nameWidthRatio;
    IDirect3DDevice9* device;
    CDXUTDialog* dialog;
    CDXUTListBox* list;
    DWORD unknown3c;
    int sortMode;
    // 0x0006e460
    CScoreBoard(IDirect3DDevice9* device);
    // 0x0006e360
    void Recalc();
    // 0x0006e3c0
    void GetRect(RECT* rect);
    // 0x0006e410
    void Close(bool restoreCursor);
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
