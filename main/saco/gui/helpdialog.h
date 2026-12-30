#ifndef HELPDIALOG_H
#define HELPDIALOG_H

#include <windows.h>
struct IDirect3DDevice9;
class CHelpDialog
{
public:
    IDirect3DDevice9* m_pD3DDevice;
    // 0x0006b560
    CHelpDialog(IDirect3DDevice9* device);
    // 0x0006b570
    void Draw();
};
// 0x0011c498
#define szHelpDialogText "{BB9999}F1\t{BBBBBB}Display this help dialog\n{BB9999}Tab\t{BBBBBB}Display the scoreboard\n{BB9999}F4\t{BBBBBB}Allows you to change class next time you "     "respawn\n{BB9999}F5\t{BBBBBB}Show bandwidth statistics\n{BB9999}F7\t{BBBBBB}Toggle the chat box\n{BB9999}F8\t{BBBBBB}Take a screenshot\n{BB9999}F9\t{BBBBBB}Toggle the "     "deathwindow\n{BB9999}T/F6\t{BBBBBB}Allows you to enter a chat message\n{BB9999}G\t{BBBBBB}Enter vehicle as passenger\n"

#endif // HELPDIALOG_H
