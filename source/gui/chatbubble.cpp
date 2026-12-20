#include "gui/chatbubble.h"

#include "game/game.h"
#include "game/playerped.h"
#include "gui/gui.h"
#include "gui/label.h"
#include "main.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"

#include <string.h>
// 0x0011bcd0
const float g_chatBubbleLineDistanceScale = 0.0125f;
// 0x0011bccc
const float g_chatBubbleDistanceBase = 0.065f;
// 0x0011bcc8
const float g_chatBubbleHeightLift = 0.2f;

#if defined(MATCHING)
// 0x000171a0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) int FormatChatBubbleText(char* text, int width, int tolerance)
{
    // clang-format off
    __asm {
        sub esp, 0x20c
        push ebx
        mov ebx, dword ptr [esp + 0x214]
        push ebp
        push esi
        mov eax, ebx
        push edi
        lea edx, [eax + 1]
    L171b6:
        mov cl, byte ptr [eax]
        inc eax
        test cl, cl
        jne L171b6
        mov ebp, dword ptr [esp + 0x224]
        sub eax, edx
        mov dword ptr [esp + 0x10], eax
        xor edx, edx
        xor eax, eax
        mov ecx, 0x80
        lea edi, [esp + 0x18]
        rep stosd
        stosb
        mov eax, ebx
        mov dword ptr [esp + 0x14], 1
        lea esi, [eax + 1]
    L171e7:
        mov cl, byte ptr [eax]
        inc eax
        test cl, cl
        jne L171e7
        sub eax, esi
        cmp eax, 0x200
        jbe L17205
        pop edi
        pop esi
        pop ebp
        or eax, 0xffffffff
        pop ebx
        add esp, 0x20c
        ret
    L17205:
        mov ecx, dword ptr [esp + 0x224]
        cmp dword ptr [esp + 0x10], ecx
        jle L172ce
    L17216:
        lea esi, [ebx + ecx]
        cmp byte ptr [esi + edx], 0x20
        mov eax, ecx
        je L1722f
    L17221:
        test eax, eax
        je L1722f
        dec eax
        lea esi, [edx + eax]
        cmp byte ptr [esi + ebx], 0x20
        jne L17221
    L1722f:
        mov edi, dword ptr [esp + 0x228]
        mov esi, ebp
        sub esi, edx
        sub esi, eax
        cmp esi, edi
        jle L172a6
        lea edx, [ebx + ebp]
        lea esi, [esp + 0x18]
        mov eax, edx
        sub esi, edx
        jmp L17250
        _emit 0x8d
        _emit 0x49
        _emit 0x00 // lea ecx, [ecx]
    L17250:
        mov cl, byte ptr [eax]
        mov byte ptr [esi + eax], cl
        inc eax
        test cl, cl
        jne L17250
        lea eax, [esp + 0x18]
        mov byte ptr [ebx + ebp + 1], cl
        mov byte ptr [edx], 0xa
        mov ecx, eax
    L17267:
        mov dl, byte ptr [eax]
        inc eax
        test dl, dl
        jne L17267
        mov edi, ebx
        sub eax, ecx
        mov esi, ecx
        dec edi
    L17275:
        mov cl, byte ptr [edi + 1]
        inc edi
        test cl, cl
        jne L17275
        mov ecx, eax
        shr ecx, 2
        rep movsd
        mov ecx, eax
        mov eax, dword ptr [esp + 0x224]
        and ecx, 3
        rep movsb
        mov ecx, dword ptr [esp + 0x10]
        sub ecx, eax
        lea edx, [ebp + 1]
        mov dword ptr [esp + 0x10], ecx
        lea ebp, [edx + eax]
        mov ecx, eax
        jmp L172b9
    L172a6:
        mov esi, dword ptr [esp + 0x10]
        add edx, eax
        sub esi, eax
        mov byte ptr [edx + ebx], 0xa
        mov dword ptr [esp + 0x10], esi
        lea ebp, [edx + ecx]
    L172b9:
        mov esi, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x10]
        inc esi
        cmp eax, ecx
        mov dword ptr [esp + 0x14], esi
        jg L17216
    L172ce:
        mov eax, dword ptr [esp + 0x14]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20c
        ret
    }
    // clang-format on
}
#else
// 0x000171a0
int FormatChatBubbleText(char* text, int width, int tolerance)
{
    int remaining = (int)strlen(text);
    int base = 0, cursor = width, rows = 1;
    char temporary[513];
    memset(temporary, 0, sizeof(temporary));
    if (strlen(text) > 512)
        return -1;
    while (remaining > width)
    {
        int boundary = width;
        while (text[base + boundary] != ' ' && boundary)
            --boundary;
        if (cursor - base - boundary > tolerance)
        {
            strcpy(temporary, text + cursor);
            text[cursor + 1] = 0;
            text[cursor] = '\n';
            strcat(text, temporary);
            remaining -= width;
            base = cursor + 1;
            cursor = base + width;
        }
        else
        {
            base += boundary;
            text[base] = '\n';
            remaining -= boundary;
            cursor = base + width;
        }
        ++rows;
    }
    return rows;
}
#endif

// 0x00066860
CChatBubble::CChatBubble()
{
    memset(entries, 0, sizeof(entries));
}

// 0x00066890
void CChatBubble::Add(WORD player, const char* text, DWORD color, float drawDistance, int lifespan)
{
    if (player >= 1004)
        return;
    ChatBubbleEntry* entry = &entries[player];
    memset(entry, 0, sizeof(*entry));
    if (strlen(text) > 144)
        return;
    DWORD converted = (color >> 8) | 0xff000000;
    // Native copies only after clearing and validating the source length.
    strcpy(entries[player].text, text);
    entry->rows = FormatChatBubbleText(entry->text, 36, 12);
    entry->color = converted;
    memcpy(&entry->drawDistance, &drawDistance, 4);
    entry->lifespan = (DWORD)lifespan;
    entry->created = GetTickCount();
    entry->active = 1;
}

// 0x00066950
void CChatBubble::Draw()
{
    if (!g_pGame->GetPlayerPed())
        return;
    if (!g_pNetGame)
        return;
    CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 8);
    DWORD now = GetTickCount();
    if (g_deviceLabel)
        g_deviceLabel->Begin();
    for (int player = 0; player < 1004; player++)
    {
        ChatBubbleEntry* entry = &entries[player];
        if (!entry->active)
            continue;
        // Native compares unsigned absolute sums, including tick overflow.
        if (now > entry->created + entry->lifespan)
        {
            entry->active = 0;
            continue;
        }
        if (!players->IsConnected((WORD)player))
            continue;
        CRemotePlayer* remote = players->GetPlayer((WORD)player);
        // Preserve inconsistent-record/null remote dereference before validation.
        CPed* ped = *(CPed**)((BYTE*)remote + 4);
        if (!ped || !((BYTE*)remote)[0x1a])
            continue;
        remote = players->GetPlayer((WORD)player);
        ped = *(CPed**)((BYTE*)remote + 4);
        if (!ped)
            continue;
        if (ped->GetDistanceToLocalPlayer() <= entry->drawDistance)
        {
            CVector bone;
            ped->GetBonePosition(8, &bone);
            CVector position = bone;
            float padding = (int)(entry->rows - 1) * g_pedDrunkShakeScale;
            float factor = (int)(entry->rows - 1) * g_chatBubbleLineDistanceScale;
            position.z = (ped->GetDistanceToCamera() * (factor + g_chatBubbleDistanceBase) + padding) + position.z + g_chatBubbleHeightLift;
            g_deviceLabel->Draw(&position, entry->text, entry->color, TRUE, FALSE);
        }
    }
    if (g_deviceLabel)
        g_deviceLabel->End();
}
