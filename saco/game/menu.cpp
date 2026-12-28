#include "main.h"
#include "game/menu.h"

#include "game/scripting.h"

#include <string.h>
// 0x0011ec7c
const SCRIPT_COMMAND remove_panel = {0x8da, "i"};
// 0x0011ec90
const SCRIPT_COMMAND create_panel = {0x8d4, "sfffiiiiv"};
// 0x0011eca4
const SCRIPT_COMMAND set_panel_column_data = {0x8db, "iisssssssssssss"};
// 0x0011ecb8
const SCRIPT_COMMAND set_panel_column_width = {0x9db, "iii"};
// 0x0011eccc
const SCRIPT_COMMAND set_panel_row_enable = {0x8d9, "iii"};
// 0x0011ece0
const SCRIPT_COMMAND get_panel_active_row = {0x8d7, "iv"};


// 0x000a7160
CMenu::CMenu(float x, float y, BYTE columns, float width1, float width2, const void* interaction)
{
    for (int row = 0; row < 12; ++row)
    {
        memset(m_charItems[row][0], 0, 33);
        memset(m_charItems[row][1], 0, 33);
    }
    memset(m_charHeader[0], 0, 33);
    memset(m_charHeader[1], 0, 33);
    memset(m_charTitle, 0, 33);
    this->m_fXPos = x;
    this->m_fYPos = y;
    m_fColWidth[0] = width1;
    m_fColWidth[1] = width2;
    this->m_byteColumns = columns == 2 ? 2 : 1;
    this->m_MenuInteraction = *(const MENU_INT*)interaction;
    m_dwPanel = 0;
}

void CMenu::SetTitle(const char* text)
{
    if (strlen(text) > 32)
        return;
    memset(m_charTitle, 0, 33);
    strcpy(m_charTitle, text);
}

// 0x000a7200
void CMenu::AddMenuItem(BYTE column, BYTE row, const char* text)
{
    if (strlen(text) > 32)
        return;
    if (column < 2 && row < 12)
    {
        memset(m_charItems[row][column], 0, 33);
        strcpy(m_charItems[row][column], text);
    }
}

// 0x000a7230
void CMenu::SetColumnTitle(BYTE column, const char* text)
{
    if (strlen(text) > 32)
        return;
    if (column < 2)
    {
        memset(m_charHeader[column], 0, 33);
        strcpy(m_charHeader[column], text);
    }
}

// 0x000a7260
void CMenu::Hide()
{
    ScriptCommand(&remove_panel, m_dwPanel);
}

// 0x000a7280
char* CMenu::GetMenuItem(BYTE column, BYTE row)
{
    return m_charItems[row][column];
}

// 0x000a72a0
char* CMenu::GetMenuTitle()
{
    return m_charTitle;
}

// 0x000a72b0
char* CMenu::GetMenuHeader(BYTE column)
{
    return m_charHeader[column];
}

// 0x000a72d0
const char* CMenu::MS(BYTE row, BYTE column)
{
    int index = column + row * 2;
    return ((char*)m_charItems)[index * 33] ? ((const char*)g_szMenuItems) + index * 33 : "DUMMY";
}

// 0x000a7300
BYTE CMenu::GetSelectedRow()
{
    if (!m_MenuInteraction.bMenu)
        return 0xff;
    DWORD row;
    ScriptCommand(&get_panel_active_row, m_dwPanel, &row);
    return (BYTE)row;
}

// 0x000a7330
void CMenu::Show()
{
    ScriptCommand(&create_panel, m_charTitle[0] ? "SAMPHED" : "DUMMY", (double)m_fXPos, (double)m_fYPos, (m_fColWidth[0] + m_fColWidth[1]) / m_byteColumns, (int)m_byteColumns,
                  m_MenuInteraction.bMenu, 1, 1, &m_dwPanel);
    ScriptCommand(&set_panel_column_data, m_dwPanel, 0, m_charHeader[0][0] ? "SAMPRW1" : "DUMMY", MS(0, 0), MS(1, 0), MS(2, 0), MS(3, 0), MS(4, 0), MS(5, 0), MS(6, 0), MS(7, 0),
                  MS(8, 0), MS(9, 0), MS(10, 0), MS(11, 0));
    // Native uses column-zero width for both columns and VC7's _ftol2 conversion.
    ScriptCommand(&set_panel_column_width, m_dwPanel, 0, (int)m_fColWidth[0]);
    if (m_byteColumns == 2)
    {
        ScriptCommand(&set_panel_column_data, m_dwPanel, 1, m_charHeader[1][0] ? "SAMPRW2" : "DUMMY", MS(0, 1), MS(1, 1), MS(2, 1), MS(3, 1), MS(4, 1), MS(5, 1), MS(6, 1),
                      MS(7, 1), MS(8, 1), MS(9, 1), MS(10, 1), MS(11, 1));
        ScriptCommand(&set_panel_column_width, m_dwPanel, 1, (int)m_fColWidth[0]);
    }
    for (BYTE row = 0; row < 12; ++row)
        ScriptCommand(&set_panel_row_enable, m_dwPanel, row, m_MenuInteraction.bRow[row]);
}
