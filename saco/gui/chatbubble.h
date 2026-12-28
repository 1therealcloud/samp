#ifndef CHATBUBBLE_H
#define CHATBUBBLE_H

#include <stddef.h>
#include <windows.h>

#pragma pack(push, 1)
struct ChatBubbleEntry
{
    BOOL active;
    char text[256];
    DWORD created, lifespan, color;
    float drawDistance;
    int rows;
};
class CChatBubble
{
public:
    ChatBubbleEntry entries[1004];
    // 0x00066860
    CChatBubble();
    // 0x00066880
    ~CChatBubble();
    // color is rgba
    // 0x00066890
    void Add(WORD player, const char* text, DWORD color, float drawDistance, int lifespan);
    // 0x00066950
    void Draw();
};
#pragma pack(pop)
// changes the text in place
// 0x000171a0
int FormatChatBubbleText(char* text, int width, int tolerance);
// 0x0011bcc8

#endif // CHATBUBBLE_H
