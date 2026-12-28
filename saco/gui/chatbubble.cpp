#include "gui/chatbubble.h"

#include "game/game.h"
#include "game/playerped.h"
#include "gui/gui.h"
#include "gui/label.h"
#include "main.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"

#include <string.h>

// 0x00066860
CChatBubble::CChatBubble()
{
    memset(entries, 0, sizeof(entries));
}

// 0x00066880
CChatBubble::~CChatBubble() {}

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
    if (!pGame->FindPlayerPed())
        return;
    if (!pNetGame)
        return;
    CPlayerPool* players = pNetGame->GetPlayerPool();
    DWORD now = GetTickCount();
    if (pLabel)
        pLabel->Begin();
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
        if (!players->GetSlotState((WORD)player))
            continue;
        CRemotePlayer* remote = players->GetAt((WORD)player);
        // Preserve inconsistent-record/null remote dereference before validation.
        CPlayerPed* ped = remote->GetPlayerPed();
        if (!ped || !remote->GetState())
            continue;
        remote = players->GetAt((WORD)player);
        ped = remote->GetPlayerPed();
        if (!ped)
            continue;
        if (ped->GetDistanceFromLocalPlayerPed() <= entry->drawDistance)
        {
            VECTOR bone;
            ped->GetBonePosition(8, &bone);
            VECTOR position = bone;
            float padding = (int)(entry->rows - 1) * 0.02f;
            float factor = (int)(entry->rows - 1) * 0.0125f;
            position.Z = (ped->GetDistanceToCamera() * (factor + 0.065f) + padding) + position.Z + 0.2f;
            pLabel->Draw(&position, entry->text, entry->color, TRUE, FALSE);
        }
    }
    if (pLabel)
        pLabel->End();
}
