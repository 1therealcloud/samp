#pragma once

#include <windows.h>

INT_PTR CALLBACK LaunchDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL LaunchGameFromCommandLine(LPCSTR arguments);
