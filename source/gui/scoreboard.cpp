#include "gui/scoreboard.h"

#include "game/game.h"
#include "game/util.h"
#include "gui/gui.h"
#include "main.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "render/fontrender.h"
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x0006e310
void ScoreboardSwapRows(ScoreboardRow* first, ScoreboardRow* second)
{
    ScoreboardRow temporary;
    memcpy(&temporary, first, 45);
    memcpy(first, second, 45);
    memcpy(second, &temporary, 45);
}

// Unreferenced in the original binary.
// 0x0006e350
void ScoreboardStub0006e350()
{
}

// 0x0006e360
void CScoreboard::Recalc()
{
    RECT rect;
    GetClientRect((*(HWND*)0x00c97c1c), &rect);
    scale = 1.0f;
    x = (float)rect.right * 0.5f - width * 0.5f;
    y = (float)rect.bottom * 0.5f - height * 0.5f;
}

// 0x0006e3c0
void CScoreboard::GetRect(RECT* rect)
{
    int left = (int)x;
    rect->left = left;
    rect->right = left + (int)width;
    int top = (int)y;
    rect->top = top;
    rect->bottom = top + (int)height;
}

// 0x0006e410
void CScoreboard::Close(bool restoreCursor)
{
    if (enabled && dialog)
    {
        dialog->SetVisible(false);
        list->SetEnabled(false);
        list->SetVisible(false);
        if (restoreCursor)
            g_pGame->SetCursorMode(0, FALSE);
        enabled = 0;
    }
}

// 0x0006e460
CScoreboard::CScoreboard(IDirect3DDevice9* device)
{
    this->device = device;
    dialog = 0;
    list = 0;
    unknown3c = 0;
    sortMode = 0;
    playerCount = 0;
    if (!g_pGame || (*(int*)0x00c17044) <= 800)
    {
        width = 640.0f;
        height = 480.0f;
    }
    else
    {
        width = 800.0f;
        height = 600.0f;
    }
    headerHeight = 60.0f;
    unknown20 = 0;
    idWidthRatio = 0.085f;
    scoreWidthRatio = 0.265625f;
    nameWidthRatio = 0.4375f;
    Recalc();
    enabled = 0;
}

// 0x0006e4e0
void CScoreboard::ResetDialogControls(CDXUTDialog* parent)
{
    dialog = parent;
    if (!parent)
        return;
    parent->SetSize((int)width, (int)height);
    list = new CDXUTListBox(dialog);
    dialog->AddControl(list);
    list->SetLocation(0, (int)headerHeight);
    list->SetSize((int)width, (int)(height - headerHeight));
    list->OnInit();
    list->GetElement(0)->TextureColor.Init(0xc8ffffff, 0xc8808080, 0);
    list->m_nColumnCount = 3;
    list->m_nColumnWidth[0] = (int)(idWidthRatio * width);
    list->m_nColumnWidth[2] = (int)(scoreWidthRatio * width);
    list->m_nColumnWidth[1] = (int)(nameWidthRatio * width);
    list->SetEnabled(false);
    list->SetVisible(false);
    Recalc();
}

// 0x0006e640
void CScoreboard::SendNotification()
{
    if (!enabled || !dialog)
        return;
    DXUTListBoxItem* item = list->GetSelectedItem();
    if (item)
    {
        WORD player = (WORD)atoi(item->strText);
        RakNet::BitStream stream;
        stream.Write(player);
        stream.Write((BYTE)0);
        g_pNetGame->GetRakClient()->RPC(RPC_ClickPlayer, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    }
    Close(true);
}

// 0x0006e760
void CScoreboard::UpdateList()
{
    if (!g_pNetGame)
        return;
    CPlayerPool* players = g_pNetGame->GetPlayerPool();
    if (!players || !enabled || !dialog)
        return;
    int selected = list->GetSelectedIndex(-1);
    CDXUTScrollBar* scroll = list->GetScrollBar();
    int position = scroll->GetTrackPos();
    list->RemoveAllItems();
    players = g_pNetGame->GetPlayerPool();
    int count = players->GetCount(FALSE) + 1;
    DWORD localId = players->localId;
    ScoreboardRow* rows = (ScoreboardRow*)calloc(count, sizeof(ScoreboardRow));
    // Native has no allocation failure branch and copies names without a bound.
    strcpy(rows[0].name, players->GetLocalPlayerName());
    rows[0].color = players->GetLocalPlayer()->GetColorAsARGB();
    rows[0].score = players->GetLocalScore();
    rows[0].ping = players->GetLocalPing();
    rows[0].id = players->localId;
    int index = 1;
    for (int id = 0; id < 1004; id++)
    {
        if (players->IsConnected((WORD)id) == 1 && (DWORD)id != localId && !players->GetPlayerInfoFlag((WORD)id))
        {
            rows[index].ping = players->GetPing((WORD)id);
            strcpy(rows[index].name, players->GetName((WORD)id));
            rows[index].score = players->GetScore((WORD)id);
            rows[index].color = players->GetPlayer((WORD)id)->GetColorAsARGB();
            rows[index].id = id;
            index++;
        }
    }
    if (sortMode == 1)
    {
        for (int pass = 0; pass < count - 1; pass++)
        {
            for (int i = 0; i < count - 1 - pass; i++)
            {
                if (strcmp(rows[i + 1].name, rows[i].name) < 0)
                    ScoreboardSwapRows(&rows[i], &rows[i + 1]);
            }
        }
    }
    else if (sortMode == 2)
    {
        for (int pass = 0; pass < count - 1; pass++)
        {
            for (int i = 0; i < count - 1 - pass; i++)
            {
                if (rows[i + 1].score > rows[i].score)
                    ScoreboardSwapRows(&rows[i], &rows[i + 1]);
            }
        }
    }
    char text[260];
    for (int i = 0; i < count; i++)
    {
        sprintf(text, "%u", rows[i].id);
        list->AddItem(text, (void*)rows[i].id, rows[i].color);
        if (list->GetItem(i) && rows[i].name[0])
        {
            list->SetSubItemText(i, 0, rows[i].name);
            sprintf(text, "%d", rows[i].score);
            list->SetSubItemText(i, 1, text);
            sprintf(text, "%u", rows[i].ping);
            list->SetSubItemText(i, 2, text);
        }
    }
    if (selected >= 0)
        list->SelectItem(selected);
    else
        list->SelectItem(-1);
    free(rows);
    scroll->SetTrackPos(position);
}

// 0x0006eaf0
void CScoreboard::Draw()
{
    if (!enabled)
        return;
    if (g_pNetGame)
    {
        CPlayerPool* players = g_pNetGame->GetPlayerPool();
        int count = players->GetCount(FALSE) + 1;
        if (count != playerCount)
        {
            playerCount = count;
            UpdateList();
        }
        g_pNetGame->UpdatePlayersInfo();
    }
    if (dialog)
    {
        // GTA SA virtual addresses: screen width 0x00c17044, height 0x00c17048.
        int screenWidth = *(int*)0xc17044;
        if (screenWidth > 0)
        {
            int screenHeight = *(int*)0xc17048;
            if (screenHeight > 0)
                dialog->SetLocation(screenWidth / 2 - (int)width / 2, screenHeight / 2 - (int)height / 2);
        }
        dialog->OnRender(10.0f);
    }
    int count = 0;
    if (g_pNetGame)
    {
        CPlayerPool* players = g_pNetGame->GetPlayerPool();
        if (players)
            count = players->GetCount(FALSE) + 1;
    }
    char counter[64];
    sprintf(counter, "Players: %d", count);
    RECT rect;
    rect.left = (LONG)(x + 5.0f);
    rect.top = (LONG)(y + 5.0f);
    rect.right = (LONG)(x + width);
    rect.bottom = (LONG)(headerHeight + y);
    // Native reaches this dereference even after the nullable earlier net gates.
    g_deviceFonts->DrawLittleText(0, g_pNetGame->hostName, rect, 0x120, 0xffbebebe, TRUE);
    SIZE size = g_deviceFonts->GetLittleTextScreenSize("Players: 10000", 0);
    rect.left = (LONG)((width - size.cx) + x);
    rect.right = (LONG)(x + width);
    g_deviceFonts->DrawLittleText(0, counter, rect, 0x120, 0xffbebebe, TRUE);
    rect.left = (LONG)((scale * 10.0f) + x);
    rect.right = (LONG)(scale * 56.0f + x);
    int header = (int)headerHeight;
    rect.top = (LONG)((float)(header - g_deviceFonts->GetLittleFontHeight() - 3) + y);
    rect.bottom = (LONG)(header + y);
    g_deviceFonts->DrawLittleText(0, "id", rect, 0x120, 0xff95b0d0, TRUE);
    int advance = (int)(idWidthRatio * width);
    rect.left += advance;
    rect.right += advance;
    g_deviceFonts->DrawLittleText(0, "name", rect, 0x120, 0xff95b0d0, TRUE);
    advance = (int)(nameWidthRatio * width);
    rect.left += advance;
    rect.right += advance;
    g_deviceFonts->DrawLittleText(0, "score", rect, 0x120, 0xff95b0d0, TRUE);
    advance = (int)(scoreWidthRatio * width);
    rect.left += advance;
    rect.right += advance;
    g_deviceFonts->DrawLittleText(0, "ping", rect, 0x120, 0xff95b0d0, TRUE);
}

// 0x0006ee10
void CScoreboard::Enable()
{
    if (!enabled && dialog)
    {
        dialog->SetVisible(true);
        list->SetEnabled(true);
        list->UpdateRects();
        list->SetVisible(true);
        UpdateList();
        g_pGame->SetCursorMode(3, FALSE);
        enabled = 1;
    }
}
