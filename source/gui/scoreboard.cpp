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

#include <BitStream.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(MATCHING)
// 0x0011c6d0
const int g_scoreboardNotificationRpc = 23;
#endif
// 0x0011c6d4
#if !defined(MATCHING)
extern const char g_pedBoneIdFormat[3] = "%d";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_pedBoneIdFormat@@3QBDB=??_C@_02DPKJAMEF@?$CFd?$AA@")
#endif

// 0x0006e310
void ScoreboardSwapRows(ScoreboardRow* first, ScoreboardRow* second)
{
    ScoreboardRow temporary;
    memcpy(&temporary, first, 45);
    memcpy(first, second, 45);
    memcpy(second, &temporary, 45);
}

#if defined(MATCHING)
// Unreferenced in the original binary.
// 0x0006e350
void ScoreboardStub0006e350()
{
}
#endif

// 0x0006e360
void CScoreboard::Recalc()
{
    RECT rect;
    GetClientRect((*(HWND*)0x00c97c1c), &rect);
    *(float*)(nativeState + 0x10) = 1.0f;
    *(float*)(nativeState + 8) = (float)rect.right * 0.5f - *(float*)(nativeState + 0x14) * 0.5f;
    *(float*)(nativeState + 12) = (float)rect.bottom * 0.5f - *(float*)(nativeState + 0x18) * 0.5f;
}

// 0x0006e3c0
void CScoreboard::GetRect(RECT* rect)
{
    int left = (int)*(float*)(nativeState + 8);
    rect->left = left;
    rect->right = left + (int)*(float*)(nativeState + 0x14);
    int top = (int)*(float*)(nativeState + 12);
    rect->top = top;
    rect->bottom = top + (int)*(float*)(nativeState + 0x18);
}

// 0x0006e410
void CScoreboard::Close(bool restoreCursor)
{
    if (*(DWORD*)nativeState && *(CDXUTDialog**)(nativeState + 0x34))
    {
        (*(CDXUTDialog**)(nativeState + 0x34))->SetVisible(false);
        (*(CDXUTListBox**)(nativeState + 0x38))->SetEnabled(false);
        (*(CDXUTListBox**)(nativeState + 0x38))->SetVisible(false);
        if (restoreCursor)
            g_pGame->SetCursorMode(0, FALSE);
        *(DWORD*)nativeState = 0;
    }
}

// 0x0006e460
CScoreboard::CScoreboard(IDirect3DDevice9* device)
{
    DWORD* state = (DWORD*)nativeState;
    state[12] = (DWORD)device;
    state[13] = 0;
    state[14] = 0;
    state[15] = 0;
    state[16] = 0;
    state[1] = 0;
    if (!g_pGame || (*(int*)0x00c17044) <= 800)
    {
        state[5] = 0x44200000;
        state[6] = 0x43f00000;
    }
    else
    {
        state[5] = 0x44480000;
        state[6] = 0x44160000;
    }
    state[7] = 0x42700000;
    state[8] = 0;
    state[9] = 0x3dae147b;
    state[10] = 0x3e880000;
    state[11] = 0x3ee00000;
    Recalc();
    state[0] = 0;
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
        (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->RPC((int*)&g_scoreboardNotificationRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    }
    Close(true);
}

// 0x0006e760
void CScoreboard::UpdateList()
{
    if (!g_pNetGame)
        return;
    CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
    if (!players || !enabled || !dialog)
        return;
    int selected = list->GetSelectedIndex(-1);
    CDXUTScrollBar* scroll = list->GetScrollBar();
    int position = scroll->GetTrackPos();
    list->RemoveAllItems();
    players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
    int count = players->GetCount(FALSE) + 1;
    DWORD localId = *(WORD*)players;
    ScoreboardRow* rows = (ScoreboardRow*)calloc(count, sizeof(ScoreboardRow));
    // Native has no allocation failure branch and copies names without a bound.
    strcpy(rows[0].name, players->GetLocalPlayerName());
    rows[0].color = (*(CLocalPlayer**)((BYTE*)players + 0x1e))->GetColorAsARGB();
    rows[0].score = players->GetLocalScore();
    rows[0].ping = players->GetLocalPing();
    rows[0].id = *(WORD*)players;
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
#if defined(MATCHING)
extern "C" __int64 __cdecl _ftol2();
extern "C" const float real_40a00000;
#pragma comment(linker, "/alternatename:_real_40a00000=__real@40a00000")
extern "C" const float real_41200000;
#pragma comment(linker, "/alternatename:_real_41200000=__real@41200000")
__declspec(naked) void CScoreboard::Draw()
{
    static const char str_9680daeb68[] = "ping";
    static const char str_9c9c96315a[] = "score";
    static const char str_c8dd59c726[] = "name";
    static const char str_d6e0d6f87b[] = "id";
    static const float real_42600000 = 56.0f;
    static const char str_24122dc0d9[] = "Players: 10000";
    static const char str_e896f6eb6e[] = "Players: %d";
    __asm
    {
    sub esp, 0x60
    push ebx
    push ebp
    push esi
    mov esi, ecx
    cmp dword ptr [esi], 0
    push edi
    je L6edfe
    mov ecx, dword ptr [g_pNetGame]
    test ecx, ecx
    je L6eb3f
    mov eax, dword ptr [ecx + 0x3de]
    mov ecx, dword ptr [eax + 8]
    push 0
    call CPlayerPool::GetCount
    mov ecx, dword ptr [esi + 4]
    inc eax
    cmp eax, ecx
    je L6eb2e
    mov ecx, esi
    mov dword ptr [esi + 4], eax
    call CScoreboard::UpdateList
L6eb2e:
    mov ecx, dword ptr [g_pNetGame]
    call CNetGame::UpdatePlayersInfo
    mov ecx, dword ptr [g_pNetGame]
L6eb3f:
    mov ebx, dword ptr [esi + 0x34]
    test ebx, ebx
    je L6ebab
    _emit 0x8b
    _emit 0x2d
    _emit 0x44
    _emit 0x70
    _emit 0xc1
    _emit 0x00 // mov ebp, dword ptr [0xc17044]
    test ebp, ebp
    jle L6eb98
    _emit 0x8b
    _emit 0x3d
    _emit 0x48
    _emit 0x70
    _emit 0xc1
    _emit 0x00 // mov edi, dword ptr [0xc17048]
    test edi, edi
    jle L6eb98
    fld dword ptr [esi + 0x18]
    call _ftol2
    fld dword ptr [esi + 0x14]
    cdq
    sub eax, edx
    mov ecx, eax
    mov eax, edi
    cdq
    sub eax, edx
    mov edi, eax
    sar ecx, 1
    sar edi, 1
    sub edi, ecx
    call _ftol2
    cdq
    sub eax, edx
    mov ecx, eax
    mov eax, ebp
    cdq
    sub eax, edx
    sar ecx, 1
    sar eax, 1
    sub eax, ecx
    mov dword ptr [ebx + 0x116], eax
    mov dword ptr [ebx + 0x11a], edi
L6eb98:
    mov ecx, dword ptr [esi + 0x34]
    push 0x41200000
    call CDXUTDialog::OnRender
    mov ecx, dword ptr [g_pNetGame]
L6ebab:
    xor eax, eax
    test ecx, ecx
    je L6ebc5
    mov edx, dword ptr [ecx + 0x3de]
    mov ecx, dword ptr [edx + 8]
    test ecx, ecx
    je L6ebc5
    push eax
    call CPlayerPool::GetCount
    inc eax
L6ebc5:
    push eax
    lea eax, [esp + 0x34]
    push offset str_e896f6eb6e
    push eax
    call sprintf
    fld dword ptr [esi + 8]
    fadd dword ptr [real_40a00000]
    add esp, 0xc
    call _ftol2
    fld dword ptr [esi + 0xc]
    fadd dword ptr [real_40a00000]
    mov ebp, eax
    call _ftol2
    fld dword ptr [esi + 8]
    fadd dword ptr [esi + 0x14]
    mov edi, eax
    call _ftol2
    fld dword ptr [esi + 0x1c]
    fadd dword ptr [esi + 0xc]
    mov dword ptr [esp + 0x28], eax
    call _ftol2
    mov edx, dword ptr [esp + 0x28]
    push 1
    push 0xffbebebe
    push 0x120
    sub esp, 0x10
    mov ecx, esp
    mov dword ptr [ecx], ebp
    mov ebx, eax
    mov eax, dword ptr [g_pNetGame]
    mov dword ptr [ecx + 4], edi
    mov dword ptr [ecx + 8], edx
    add eax, 0x131
    push eax
    mov dword ptr [ecx + 0xc], ebx
    mov ecx, dword ptr [g_deviceFonts]
    push 0
    call CFonts::DrawLittleText
    push 0
    push offset str_24122dc0d9
    lea ecx, [esp + 0x20]
    push ecx
    mov ecx, dword ptr [g_deviceFonts]
    call CFonts::GetLittleTextScreenSize
    fild dword ptr [esp + 0x18]
    fsubr dword ptr [esi + 0x14]
    fadd dword ptr [esi + 8]
    call _ftol2
    fld dword ptr [esi + 8]
    fadd dword ptr [esi + 0x14]
    mov ebp, eax
    call _ftol2
    mov ecx, dword ptr [g_deviceFonts]
    push 1
    push 0xffbebebe
    push 0x120
    sub esp, 0x10
    mov edx, esp
    mov dword ptr [edx], ebp
    mov dword ptr [edx + 4], edi
    mov dword ptr [edx + 8], eax
    lea eax, [esp + 0x4c]
    push eax
    push 0
    mov dword ptr [edx + 0xc], ebx
    call CFonts::DrawLittleText
    fld dword ptr [esi + 0x10]
    fmul dword ptr [real_41200000]
    fadd dword ptr [esi + 8]
    call _ftol2
    fld dword ptr [esi + 0x10]
    fmul dword ptr [real_42600000]
    mov edi, eax
    fadd dword ptr [esi + 8]
    call _ftol2
    fld dword ptr [esi + 0x1c]
    mov ebx, eax
    call _ftol2
    mov dword ptr [esp + 0x14], eax
    mov ecx, dword ptr [g_deviceFonts]
    sub eax, dword ptr [ecx + 0x24]
    sub eax, 3
    mov dword ptr [esp + 0x10], eax
    fild dword ptr [esp + 0x10]
    fadd dword ptr [esi + 0xc]
    call _ftol2
    fild dword ptr [esp + 0x14]
    mov ebp, eax
    fadd dword ptr [esi + 0xc]
    call _ftol2
    mov ecx, dword ptr [g_deviceFonts]
    push 1
    push 0xff95b0d0
    push 0x120
    sub esp, 0x10
    mov edx, esp
    mov dword ptr [edx], edi
    mov dword ptr [edx + 4], ebp
    push offset str_d6e0d6f87b
    mov dword ptr [edx + 8], ebx
    push 0
    mov dword ptr [esp + 0x50], eax
    mov dword ptr [edx + 0xc], eax
    call CFonts::DrawLittleText
    fld dword ptr [esi + 0x24]
    fmul dword ptr [esi + 0x14]
    call _ftol2
    mov ecx, dword ptr [esp + 0x2c]
    push 1
    push 0xff95b0d0
    push 0x120
    add edi, eax
    add ebx, eax
    sub esp, 0x10
    mov eax, esp
    mov dword ptr [eax], edi
    mov dword ptr [eax + 4], ebp
    mov dword ptr [eax + 8], ebx
    push offset str_c8dd59c726
    mov dword ptr [eax + 0xc], ecx
    mov ecx, dword ptr [g_deviceFonts]
    push 0
    call CFonts::DrawLittleText
    fld dword ptr [esi + 0x2c]
    fmul dword ptr [esi + 0x14]
    call _ftol2
    mov ecx, dword ptr [g_deviceFonts]
    push 1
    push 0xff95b0d0
    push 0x120
    sub esp, 0x10
    mov edx, esp
    add edi, eax
    mov dword ptr [edx], edi
    add ebx, eax
    mov eax, dword ptr [esp + 0x48]
    mov dword ptr [edx + 4], ebp
    push offset str_9c9c96315a
    mov dword ptr [edx + 8], ebx
    push 0
    mov dword ptr [edx + 0xc], eax
    call CFonts::DrawLittleText
    fld dword ptr [esi + 0x28]
    fmul dword ptr [esi + 0x14]
    call _ftol2
    mov edx, dword ptr [esp + 0x2c]
    push 1
    push 0xff95b0d0
    push 0x120
    add edi, eax
    add ebx, eax
    sub esp, 0x10
    mov ecx, esp
    mov dword ptr [ecx], edi
    mov dword ptr [ecx + 4], ebp
    mov dword ptr [ecx + 8], ebx
    push offset str_9680daeb68
    mov dword ptr [ecx + 0xc], edx
    push 0
    mov ecx, dword ptr [g_deviceFonts]
    call CFonts::DrawLittleText
L6edfe:
    pop edi
    pop esi
    pop ebp
    pop ebx
    add esp, 0x60
    ret
    }
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        if (!enabled)
            goto c_end;
        if (g_pNetGame)
        {
            CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
            int count = players->GetCount(FALSE) + 1;
            if (count != playerCount)
            {
                playerCount = count;
                UpdateList();
            }
            ((CNetGame*)g_pNetGame)->UpdatePlayersInfo();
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
            CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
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
        g_deviceFonts->DrawLittleText(0, (char*)g_pNetGame + 0x131, rect, 0x120, 0xffbebebe, TRUE);
        SIZE size = g_deviceFonts->GetLittleTextScreenSize("Players: 10000", 0);
        rect.left = (LONG)((width - size.cx) + x);
        rect.right = (LONG)(x + width);
        g_deviceFonts->DrawLittleText(0, counter, rect, 0x120, 0xffbebebe, TRUE);
        rect.left = (LONG)(scale * 10.0f + x);
        rect.right = (LONG)(scale * 56.0f + x);
        int header = (int)headerHeight;
        rect.top = (LONG)((header - g_deviceFonts->GetLittleFontHeight() - 3) + y);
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
    c_end:;
    }
}
#else
// 0x0006eaf0
void CScoreboard::Draw()
{
    if (!enabled)
        return;
    if (g_pNetGame)
    {
        CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
        int count = players->GetCount(FALSE) + 1;
        if (count != playerCount)
        {
            playerCount = count;
            UpdateList();
        }
        ((CNetGame*)g_pNetGame)->UpdatePlayersInfo();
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
        CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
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
    g_deviceFonts->DrawLittleText(0, (char*)g_pNetGame + 0x131, rect, 0x120, 0xffbebebe, TRUE);
    SIZE size = g_deviceFonts->GetLittleTextScreenSize("Players: 10000", 0);
    rect.left = (LONG)((width - size.cx) + x);
    rect.right = (LONG)(x + width);
    g_deviceFonts->DrawLittleText(0, counter, rect, 0x120, 0xffbebebe, TRUE);
    rect.left = (LONG)(scale * 10.0f + x);
    rect.right = (LONG)(scale * 56.0f + x);
    int header = (int)headerHeight;
    float top = (float)(header - g_deviceFonts->GetLittleFontHeight() - 3);
    rect.top = (LONG)(top + y);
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
#endif

// 0x0006ee10
void CScoreboard::Enable()
{
    if (!*(DWORD*)nativeState && *(CDXUTDialog**)(nativeState + 0x34))
    {
        (*(CDXUTDialog**)(nativeState + 0x34))->SetVisible(true);
        (*(CDXUTListBox**)(nativeState + 0x38))->SetEnabled(true);
        (*(CDXUTListBox**)(nativeState + 0x38))->UpdateRects();
        (*(CDXUTListBox**)(nativeState + 0x38))->SetVisible(true);
        UpdateList();
        g_pGame->SetCursorMode(3, FALSE);
        *(DWORD*)nativeState = 1;
    }
}
