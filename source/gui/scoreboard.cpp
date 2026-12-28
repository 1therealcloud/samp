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
void SwapPlayerInfo(PLAYER_SCORE_INFO* first, PLAYER_SCORE_INFO* second)
{
    PLAYER_SCORE_INFO temporary;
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
void CScoreBoard::Recalc()
{
    RECT rect;
    GetClientRect((*(HWND*)0x00c97c1c), &rect);
    m_fScalar = 1.0f;
    m_fScreenOffsetX = (float)rect.right * 0.5f - m_fWidth * 0.5f;
    m_fScreenOffsetY = (float)rect.bottom * 0.5f - m_fHeight * 0.5f;
}

// 0x0006e3c0
void CScoreBoard::GetRect(RECT* rect)
{
    int left = (int)m_fScreenOffsetX;
    rect->left = left;
    rect->right = left + (int)m_fWidth;
    int top = (int)m_fScreenOffsetY;
    rect->top = top;
    rect->bottom = top + (int)m_fHeight;
}

// 0x0006e410
void CScoreBoard::Disable(bool restoreCursor)
{
    if (m_bEnabled && m_pGameUI)
    {
        m_pGameUI->SetVisible(false);
        m_pListBox->SetEnabled(false);
        m_pListBox->SetVisible(false);
        if (restoreCursor)
            pGame->SetCursorMode(0, FALSE);
        m_bEnabled = 0;
    }
}

// 0x0006e460
CScoreBoard::CScoreBoard(IDirect3DDevice9* device)
{
    this->m_pDevice = device;
    m_pGameUI = 0;
    m_pListBox = 0;
    unknown3c = 0;
    m_iSortMode = 0;
    m_iPlayerCount = 0;
    if (!pGame || (*(int*)0x00c17044) <= 800)
    {
        m_fWidth = 640.0f;
        m_fHeight = 480.0f;
    }
    else
    {
        m_fWidth = 800.0f;
        m_fHeight = 600.0f;
    }
    m_fHeaderHeight = 60.0f;
    unknown20 = 0;
    m_fIdWidthRatio = 0.085f;
    m_fScoreWidthRatio = 0.265625f;
    m_fNameWidthRatio = 0.4375f;
    Recalc();
    m_bEnabled = 0;
}

// 0x0006e4e0
void CScoreBoard::ResetDialogControls(CDXUTDialog* parent)
{
    m_pGameUI = parent;
    if (!parent)
        return;
    parent->SetSize((int)m_fWidth, (int)m_fHeight);
    m_pListBox = new CDXUTListBox(m_pGameUI);
    m_pGameUI->AddControl(m_pListBox);
    m_pListBox->SetLocation(0, (int)m_fHeaderHeight);
    m_pListBox->SetSize((int)m_fWidth, (int)(m_fHeight - m_fHeaderHeight));
    m_pListBox->OnInit();
    m_pListBox->GetElement(0)->TextureColor.Init(0xc8ffffff, 0xc8808080, 0);
    m_pListBox->m_nColumnCount = 3;
    m_pListBox->m_nColumnWidth[0] = (int)(m_fIdWidthRatio * m_fWidth);
    m_pListBox->m_nColumnWidth[2] = (int)(m_fScoreWidthRatio * m_fWidth);
    m_pListBox->m_nColumnWidth[1] = (int)(m_fNameWidthRatio * m_fWidth);
    m_pListBox->SetEnabled(false);
    m_pListBox->SetVisible(false);
    Recalc();
}

// 0x0006e640
void CScoreBoard::SendNotification()
{
    if (!m_bEnabled || !m_pGameUI)
        return;
    DXUTListBoxItem* item = m_pListBox->GetSelectedItem();
    if (item)
    {
        WORD player = (WORD)atoi(item->strText);
        RakNet::BitStream stream;
        stream.Write(player);
        stream.Write((BYTE)0);
        pNetGame->GetRakClient()->RPC(RPC_ClickPlayer, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    }
    Disable(true);
}

// 0x0006e760
void CScoreBoard::UpdateList()
{
    if (!pNetGame)
        return;
    CPlayerPool* players = pNetGame->GetPlayerPool();
    if (!players || !m_bEnabled || !m_pGameUI)
        return;
    int selected = m_pListBox->GetSelectedIndex(-1);
    CDXUTScrollBar* scroll = m_pListBox->GetScrollBar();
    int position = scroll->GetTrackPos();
    m_pListBox->RemoveAllItems();
    players = pNetGame->GetPlayerPool();
    int count = players->GetCount(FALSE) + 1;
    DWORD localId = players->m_wLocalPlayerID;
    PLAYER_SCORE_INFO* rows = (PLAYER_SCORE_INFO*)calloc(count, sizeof(PLAYER_SCORE_INFO));
    // Native has no allocation failure branch and copies names without a bound.
    strcpy(rows[0].szName, players->GetLocalPlayerName());
    rows[0].dwColor = players->GetLocalPlayer()->GetPlayerColorAsARGB();
    rows[0].iScore = players->GetLocalPlayerScore();
    rows[0].dwPing = players->GetLocalPlayerPing();
    rows[0].dwId = players->m_wLocalPlayerID;
    int index = 1;
    for (int id = 0; id < 1004; id++)
    {
        if (players->GetSlotState((WORD)id) == 1 && (DWORD)id != localId && !players->GetPlayerInfoFlag((WORD)id))
        {
            rows[index].dwPing = players->GetPlayerPing((WORD)id);
            strcpy(rows[index].szName, players->GetPlayerName((WORD)id));
            rows[index].iScore = players->GetPlayerScore((WORD)id);
            rows[index].dwColor = players->GetAt((WORD)id)->GetPlayerColorAsARGB();
            rows[index].dwId = id;
            index++;
        }
    }
    if (m_iSortMode == 1)
    {
        for (int pass = 0; pass < count - 1; pass++)
        {
            for (int i = 0; i < count - 1 - pass; i++)
            {
                if (strcmp(rows[i + 1].szName, rows[i].szName) < 0)
                    SwapPlayerInfo(&rows[i], &rows[i + 1]);
            }
        }
    }
    else if (m_iSortMode == 2)
    {
        for (int pass = 0; pass < count - 1; pass++)
        {
            for (int i = 0; i < count - 1 - pass; i++)
            {
                if (rows[i + 1].iScore > rows[i].iScore)
                    SwapPlayerInfo(&rows[i], &rows[i + 1]);
            }
        }
    }
    char text[260];
    for (int i = 0; i < count; i++)
    {
        sprintf(text, "%u", rows[i].dwId);
        m_pListBox->AddItem(text, (void*)rows[i].dwId, rows[i].dwColor);
        if (m_pListBox->GetItem(i) && rows[i].szName[0])
        {
            m_pListBox->SetSubItemText(i, 0, rows[i].szName);
            sprintf(text, "%d", rows[i].iScore);
            m_pListBox->SetSubItemText(i, 1, text);
            sprintf(text, "%u", rows[i].dwPing);
            m_pListBox->SetSubItemText(i, 2, text);
        }
    }
    if (selected >= 0)
        m_pListBox->SelectItem(selected);
    else
        m_pListBox->SelectItem(-1);
    free(rows);
    scroll->SetTrackPos(position);
}

// 0x0006eaf0
void CScoreBoard::Draw()
{
    if (!m_bEnabled)
        return;
    if (pNetGame)
    {
        CPlayerPool* players = pNetGame->GetPlayerPool();
        int count = players->GetCount(FALSE) + 1;
        if (count != m_iPlayerCount)
        {
            m_iPlayerCount = count;
            UpdateList();
        }
        pNetGame->UpdatePlayerScoresAndPings();
    }
    if (m_pGameUI)
    {
        // GTA SA virtual addresses: screen width 0x00c17044, height 0x00c17048.
        int screenWidth = *(int*)0xc17044;
        if (screenWidth > 0)
        {
            int screenHeight = *(int*)0xc17048;
            if (screenHeight > 0)
                m_pGameUI->SetLocation(screenWidth / 2 - (int)m_fWidth / 2, screenHeight / 2 - (int)m_fHeight / 2);
        }
        m_pGameUI->OnRender(10.0f);
    }
    int count = 0;
    if (pNetGame)
    {
        CPlayerPool* players = pNetGame->GetPlayerPool();
        if (players)
            count = players->GetCount(FALSE) + 1;
    }
    char counter[64];
    sprintf(counter, "Players: %d", count);
    RECT rect;
    rect.left = (LONG)(m_fScreenOffsetX + 5.0f);
    rect.top = (LONG)(m_fScreenOffsetY + 5.0f);
    rect.right = (LONG)(m_fScreenOffsetX + m_fWidth);
    rect.bottom = (LONG)(m_fHeaderHeight + m_fScreenOffsetY);
    // Native reaches this dereference even after the nullable earlier net gates.
    pDefaultFont->RenderLittleText(0, pNetGame->m_szHostName, rect, 0x120, 0xffbebebe, TRUE);
    SIZE size = pDefaultFont->MeasureLittleText("Players: 10000", 0);
    rect.left = (LONG)((m_fWidth - size.cx) + m_fScreenOffsetX);
    rect.right = (LONG)(m_fScreenOffsetX + m_fWidth);
    pDefaultFont->RenderLittleText(0, counter, rect, 0x120, 0xffbebebe, TRUE);
    rect.left = (LONG)((m_fScalar * 10.0f) + m_fScreenOffsetX);
    rect.right = (LONG)(m_fScalar * 56.0f + m_fScreenOffsetX);
    int header = (int)m_fHeaderHeight;
    rect.top = (LONG)((float)(header - pDefaultFont->GetLittleFontHeight() - 3) + m_fScreenOffsetY);
    rect.bottom = (LONG)(header + m_fScreenOffsetY);
    pDefaultFont->RenderLittleText(0, "id", rect, 0x120, 0xff95b0d0, TRUE);
    int advance = (int)(m_fIdWidthRatio * m_fWidth);
    rect.left += advance;
    rect.right += advance;
    pDefaultFont->RenderLittleText(0, "name", rect, 0x120, 0xff95b0d0, TRUE);
    advance = (int)(m_fNameWidthRatio * m_fWidth);
    rect.left += advance;
    rect.right += advance;
    pDefaultFont->RenderLittleText(0, "score", rect, 0x120, 0xff95b0d0, TRUE);
    advance = (int)(m_fScoreWidthRatio * m_fWidth);
    rect.left += advance;
    rect.right += advance;
    pDefaultFont->RenderLittleText(0, "ping", rect, 0x120, 0xff95b0d0, TRUE);
}

// 0x0006ee10
void CScoreBoard::Enable()
{
    if (!m_bEnabled && m_pGameUI)
    {
        m_pGameUI->SetVisible(true);
        m_pListBox->SetEnabled(true);
        m_pListBox->UpdateRects();
        m_pListBox->SetVisible(true);
        UpdateList();
        pGame->SetCursorMode(3, FALSE);
        m_bEnabled = 1;
    }
}
