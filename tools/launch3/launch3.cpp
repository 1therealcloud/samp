#include "stdafx.h"

#include "launch3Dlg.h"
#include "resource.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR cmdLine, int)
{
    while (*cmdLine == ' ' || *cmdLine == '\t')
        cmdLine++;

    // -c / -d on the command line: launch the game right away, no dialog
    if (cmdLine[0] == '-' && (cmdLine[1] == 'c' || cmdLine[1] == 'd') && (cmdLine[2] == 0 || cmdLine[2] == ' ' || cmdLine[2] == '\t'))
    {
        return LaunchGameFromCommandLine(cmdLine) ? 0 : 1;
    }

    return static_cast<int>(DialogBoxParamA(instance, MAKEINTRESOURCEA(IDD_LAUNCH3_DIALOG), nullptr, LaunchDialogProc, reinterpret_cast<LPARAM>(instance)));
}
