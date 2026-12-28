#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <windows.h>
// 0x0015fa68
extern CONTEXT* pContextRecord;
// 0x0015fa70
extern char szErrorString[16384];
// 0x00151960
extern BYTE* pbyteCurrentPlayer;
// 0x0018f584
extern WORD g_clientCrashLastRenderedObject;
// 0x00060430
LONG WINAPI exc_handler(EXCEPTION_POINTERS* exception);
// 0x00060330
INT_PTR CALLBACK GuiDlgProcMain(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
// 0x00060070
void DumpMain(BOOL includeModules);
// 0x0005fd50
void ClientDumpMemory(const BYTE* data, int count, char* text, BOOL asDwords);
// Observed pool prefixes only; no complete pool/class layout claim.
// 0x0005fc20
void DumpNetworkStateInformation(char* text);
// 0x0005fee0
void DumpLoadedModules(char* text);
// 0x00060260
void DoCrashReportingStuff();

#endif // EXCEPTIONS_H
