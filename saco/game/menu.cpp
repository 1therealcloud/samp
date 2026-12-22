#include "main.h"
#include "game/menu.h"

#include "game/scripting.h"

#include <string.h>
// 0x0011ec7c
const Scripting::OpcodeInfo g_menuHideCommand = {0x8da, "i"};
// 0x0011ec90
const Scripting::OpcodeInfo g_menuCreateCommand = {0x8d4, "sfffiiiiv"};
// 0x0011eca4
const Scripting::OpcodeInfo g_menuItemsCommand = {0x8db, "iisssssssssssss"};
// 0x0011ecb8
const Scripting::OpcodeInfo g_menuWidthCommand = {0x9db, "iii"};
// 0x0011eccc
const Scripting::OpcodeInfo g_menuRowCommand = {0x8d9, "iii"};
// 0x0011ece0
const Scripting::OpcodeInfo g_menuSelectionCommand = {0x8d7, "iv"};


// 0x000a7160
CMenu::CMenu(float x, float y, BYTE columns, float width1, float width2, const void* interaction)
{
    for (int row = 0; row < 12; ++row)
    {
        memset(items[row][0], 0, 33);
        memset(items[row][1], 0, 33);
    }
    memset(columnTitles[0], 0, 33);
    memset(columnTitles[1], 0, 33);
    memset(title, 0, 33);
    this->x = x;
    this->y = y;
    widths[0] = width1;
    widths[1] = width2;
    this->columns = columns == 2 ? 2 : 1;
    this->interaction = *(const CMenuInteraction*)interaction;
    handle = 0;
}

void CMenu::SetTitle(const char* text)
{
    if (strlen(text) > 32)
        return;
    memset(title, 0, 33);
    strcpy(title, text);
}

// 0x000a7200
void CMenu::AddItem(BYTE column, BYTE row, const char* text)
{
    if (strlen(text) > 32)
        return;
    if (column < 2 && row < 12)
    {
        memset(items[row][column], 0, 33);
        strcpy(items[row][column], text);
    }
}

// 0x000a7230
void CMenu::SetColumnTitle(BYTE column, const char* text)
{
    if (strlen(text) > 32)
        return;
    if (column < 2)
    {
        memset(columnTitles[column], 0, 33);
        strcpy(columnTitles[column], text);
    }
}

// 0x000a7260
void CMenu::Hide()
{
    Scripting::ProcessCommand(&g_menuHideCommand, handle);
}

// 0x000a7280
char* CMenu::GetItem(BYTE column, BYTE row)
{
    return items[row][column];
}

// 0x000a72a0
char* CMenu::GetTitle()
{
    return title;
}

// 0x000a72b0
char* CMenu::GetColumnTitle(BYTE column)
{
    return columnTitles[column];
}

// 0x000a72d0
const char* CMenu::MS(BYTE row, BYTE column)
{
    int index = column + row * 2;
    return ((char*)items)[index * 33] ? ((const char*)g_menuItemKeys) + index * 33 : "DUMMY";
}

// 0x000a7300
BYTE CMenu::GetActiveRow()
{
    if (!interaction.enabled)
        return 0xff;
    DWORD row;
    Scripting::ProcessCommand(&g_menuSelectionCommand, handle, &row);
    return (BYTE)row;
}

// 0x000a7330
void CMenu::Show()
{
    Scripting::ProcessCommand(&g_menuCreateCommand, title[0] ? "SAMPHED" : "DUMMY", (double)x, (double)y, (widths[0] + widths[1]) / columns, (int)columns,
                              interaction.enabled, 1, 1, &handle);
    Scripting::ProcessCommand(&g_menuItemsCommand, handle, 0, columnTitles[0][0] ? "SAMPRW1" : "DUMMY", MS(0, 0), MS(1, 0), MS(2, 0), MS(3, 0), MS(4, 0), MS(5, 0),
                              MS(6, 0), MS(7, 0), MS(8, 0), MS(9, 0), MS(10, 0), MS(11, 0));
    // Native uses column-zero width for both columns and VC7's _ftol2 conversion.
    Scripting::ProcessCommand(&g_menuWidthCommand, handle, 0, (int)widths[0]);
    if (columns == 2)
    {
        Scripting::ProcessCommand(&g_menuItemsCommand, handle, 1, columnTitles[1][0] ? "SAMPRW2" : "DUMMY", MS(0, 1), MS(1, 1), MS(2, 1), MS(3, 1), MS(4, 1), MS(5, 1),
                                  MS(6, 1), MS(7, 1), MS(8, 1), MS(9, 1), MS(10, 1), MS(11, 1));
        Scripting::ProcessCommand(&g_menuWidthCommand, handle, 1, (int)widths[0]);
    }
    for (BYTE row = 0; row < 12; ++row)
        Scripting::ProcessCommand(&g_menuRowCommand, handle, row, interaction.rows[row]);
}
