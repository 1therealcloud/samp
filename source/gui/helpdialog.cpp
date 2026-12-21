#include "main.h"
#include "gui/helpdialog.h"

#include "game/scripting.h"
#include "gui/gui.h"

#if !defined(MATCHING)
// 0x0011c498
const char g_helpDialogText[420] =
    "{BB9999}F1\t{BBBBBB}Display this help dialog\n{BB9999}Tab\t{BBBBBB}Display the scoreboard\n{BB9999}F4\t{BBBBBB}Allows you to change class next time you "
    "respawn\n{BB9999}F5\t{BBBBBB}Show bandwidth statistics\n{BB9999}F7\t{BBBBBB}Toggle the chat box\n{BB9999}F8\t{BBBBBB}Take a screenshot\n{BB9999}F9\t{BBBBBB}Toggle the "
    "deathwindow\n{BB9999}T/F6\t{BBBBBB}Allows you to enter a chat message\n{BB9999}G\t{BBBBBB}Enter vehicle as passenger\n";
#else
#define g_helpDialogText "{BB9999}F1\t{BBBBBB}Display this help dialog\n{BB9999}Tab\t{BBBBBB}Display the scoreboard\n{BB9999}F4\t{BBBBBB}Allows you to change class next time you "     "respawn\n{BB9999}F5\t{BBBBBB}Show bandwidth statistics\n{BB9999}F7\t{BBBBBB}Toggle the chat box\n{BB9999}F8\t{BBBBBB}Take a screenshot\n{BB9999}F9\t{BBBBBB}Toggle the "     "deathwindow\n{BB9999}T/F6\t{BBBBBB}Allows you to enter a chat message\n{BB9999}G\t{BBBBBB}Enter vehicle as passenger\n"
#endif

// 0x0006b560
CHelpDialog::CHelpDialog(IDirect3DDevice9* device)
{
    *(IDirect3DDevice9**)nativeState = device;
}

// 0x0006b570
void CHelpDialog::Show()
{
    if (!*(DWORD*)(g_renderDialog->nativeState + 0x28))
        g_renderDialog->Show(1, 0, "SA-MP Keys:", g_helpDialogText, "OK", g_pedEmptyDanceAnimation, FALSE);
}
