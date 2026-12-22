#ifndef MENU_H
#define MENU_H

#include <stddef.h>
#include <windows.h>

#pragma pack(push, 1)
// Sixteen native DWORDs copied verbatim; only the first thirteen have known uses.
struct CMenuInteraction
{
    DWORD enabled;
    DWORD rows[12];
    DWORD unknown[3];
};
// Native layout; unknown00 and unknown3cd remain untouched by construction.
class CMenu
{
public:
    BYTE unknown00;
    char title[33];
    char items[12][2][33];
    char columnTitles[2][33];
    float x, y, widths[2];
    BYTE columns;
    CMenuInteraction interaction;
    BYTE unknown3cd[2];
    DWORD handle;
    // 0x000a7260
    void Hide();
    // 0x000a72d0
    const char* MS(BYTE row, BYTE column);
    // 0x000a7300
    BYTE GetActiveRow();
    // 0x000a7330
    void Show();
    // 0x000a7160
    CMenu(float x, float y, BYTE columns, float width1, float width2, const void* interaction);
    // 0x00007b30
    ~CMenu()
    {
    }
    void SetTitle(const char* text);
    // 0x000a7200
    void AddItem(BYTE column, BYTE row, const char* text);
    // 0x000a7230
    void SetColumnTitle(BYTE column, const char* text);
    // 0x000a7280
    char* GetItem(BYTE column, BYTE row);
    // 0x000a72a0
    char* GetTitle();
    // 0x000a72b0
    char* GetColumnTitle(BYTE column);
};
#pragma pack(pop)
// 0x0013c0c8
extern char g_menuItemKeys[24][33];

#endif // MENU_H
