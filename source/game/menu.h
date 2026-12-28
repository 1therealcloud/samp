#ifndef MENU_H
#define MENU_H

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
// Sixteen native DWORDs copied verbatim; only the first thirteen have known uses.
struct MENU_INT
{
    DWORD bMenu;
    DWORD bRow[12];
    DWORD bPadding[3];
};
// Native layout; unknown00 and unknown3b2 remain untouched by construction.
class CMenu
{
public:
    BYTE unknown00;
    char m_charTitle[32];
    char m_charItems[12][2][32];
    char m_charHeader[2][32];
    float m_fXPos, m_fYPos, m_fColWidth[2];
    BYTE m_byteColumns;
    MENU_INT m_MenuInteraction;
    BYTE unknown3b2[2];
    DWORD m_dwPanel;
    // 0x000a7260
    void Hide();
    // 0x000a72d0
    const char* MS(BYTE row, BYTE column);
    // 0x000a7300
    BYTE GetSelectedRow();
    // 0x000a7330
    void Show();
    // 0x000a7160
    CMenu(const char* title, float x, float y, BYTE columns, float width1, float width2, const void* interaction);
    // 0x00007b30
    ~CMenu()
    {
    }
    // 0x000a7200
    void AddMenuItem(BYTE column, BYTE row, const char* text);
    // 0x000a7230
    void SetColumnTitle(BYTE column, const char* text);
    // 0x000a7280
    char* GetMenuItem(BYTE column, BYTE row);
    // 0x000a72a0
    char* GetMenuTitle();
    // 0x000a72b0
    char* GetMenuHeader(BYTE column);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(MENU_INT) == 64);
STATIC_ASSERT(sizeof(CMenu) == 0x3b8);
STATIC_ASSERT(offsetof(CMenu, m_charTitle) == 1);
STATIC_ASSERT(offsetof(CMenu, m_charItems) == 0x21);
STATIC_ASSERT(offsetof(CMenu, m_charHeader) == 0x321);
STATIC_ASSERT(offsetof(CMenu, m_fXPos) == 0x361);
STATIC_ASSERT(offsetof(CMenu, m_fColWidth) == 0x369);
STATIC_ASSERT(offsetof(CMenu, m_byteColumns) == 0x371);
STATIC_ASSERT(offsetof(CMenu, m_MenuInteraction) == 0x372);
STATIC_ASSERT(offsetof(CMenu, m_dwPanel) == 0x3b4);
// 0x0013c0c8
extern char g_szMenuItems[24][32];

#endif // MENU_H
