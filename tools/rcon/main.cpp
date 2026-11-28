#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "ws2_32.lib")

void logprintf(const char* format, ...);
void SendCommand(const char* szCommand);

//--------------------------------------------------

volatile bool bQuitApp = false;
SOCKET s = INVALID_SOCKET;
WORD wPort = 0;
char* szPassword = NULL;
sockaddr_in to;
BYTE ipblock[4] = {0};

const int PACKET_HEADER_SIZE = 11;
const DWORD PACKET_MAGIC = 0x504D4153; // "SAMP"

//--------------------------------------------------

void logprintf(const char* format, ...)
{
    va_list ap;
    va_start(ap, format);
    char buffer[512];
    vsnprintf(buffer, sizeof(buffer), format, ap);
    buffer[sizeof(buffer) - 1] = 0;
    va_end(ap);
    puts(buffer);
}

//--------------------------------------------------

BOOL WINAPI CtrlHandler(DWORD dwType)
{
    switch (dwType)
    {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT:
            bQuitApp = true;
            return TRUE;
    }
    return FALSE;
}

//--------------------------------------------------

DWORD WINAPI NetworkPumpThread(void* pParam)
{
    char buf[1024];
    int len;
    while (!bQuitApp)
    {
        sockaddr_in from;
        int from_size = sizeof(from);

        len = recvfrom(s, buf, sizeof(buf), 0, (sockaddr*)&from, &from_size);
        if (len == SOCKET_ERROR)
        {
            if (bQuitApp)
                break;
            Sleep(100);
            continue;
        }

        if (from.sin_addr.s_addr != to.sin_addr.s_addr || from.sin_port != to.sin_port)
            continue;

        if (len > PACKET_HEADER_SIZE + (int)sizeof(WORD))
        {
            char* buf_ptr = &buf[PACKET_HEADER_SIZE];
            WORD wStrLen = *(WORD*)buf_ptr;
            buf_ptr += sizeof(WORD);

            if (wStrLen > len - (PACKET_HEADER_SIZE + (int)sizeof(WORD)))
                continue;

            char* szMsg = (char*)malloc(wStrLen + 1);
            if (!szMsg)
                continue;
            memcpy(szMsg, buf_ptr, wStrLen);
            szMsg[wStrLen] = 0;
            logprintf("%s", szMsg);
            free(szMsg);
        }
    }
    return 0;
}

//--------------------------------------------------

DWORD WINAPI ConsoleInputThread(void* pParam)
{
    while (!bQuitApp)
    {
        char buf[512];
        DWORD dwRead = 0;
        if (!ReadConsoleA(GetStdHandle(STD_INPUT_HANDLE), buf, sizeof(buf) - 1, &dwRead, NULL))
        {
            break;
        }

        while (dwRead > 0 && (buf[dwRead - 1] == '\r' || buf[dwRead - 1] == '\n'))
            dwRead--;
        buf[dwRead] = 0;

        if (dwRead > 0)
        {
            SendCommand(buf);
        }
    }
    return 0;
}

//--------------------------------------------------

void SendCommand(const char* szCommand)
{
    size_t cmdLen = strlen(szCommand);
    size_t pwdLen = strlen(szPassword);

    if (cmdLen > 0xFFFF || pwdLen > 0xFFFF)
    {
        logprintf("ERROR: Command or password too long.");
        return;
    }

    char* newdata = (char*)malloc(11 + cmdLen + pwdLen + (sizeof(WORD) * 2));
    if (!newdata)
    {
        logprintf("ERROR: Out of memory.");
        return;
    }
    char* keep_ptr = newdata;
    *(DWORD*)newdata = PACKET_MAGIC;
    newdata += sizeof(DWORD);
    *(BYTE*)newdata = ipblock[0];
    newdata += sizeof(BYTE);
    *(BYTE*)newdata = ipblock[1];
    newdata += sizeof(BYTE);
    *(BYTE*)newdata = ipblock[2];
    newdata += sizeof(BYTE);
    *(BYTE*)newdata = ipblock[3];
    newdata += sizeof(BYTE);
    *(WORD*)newdata = wPort;
    newdata += sizeof(WORD);
    *newdata = 'x';
    newdata++;

    WORD wStrLen = (WORD)pwdLen;
    *(WORD*)newdata = wStrLen;
    newdata += sizeof(WORD);
    memcpy(newdata, szPassword, wStrLen);
    newdata += wStrLen;

    wStrLen = (WORD)cmdLen;
    *(WORD*)newdata = wStrLen;
    newdata += sizeof(WORD);
    memcpy(newdata, szCommand, wStrLen);
    newdata += wStrLen;

    if (sendto(s, keep_ptr, (int)(newdata - keep_ptr), 0, (sockaddr*)&to, sizeof(to)) == SOCKET_ERROR)
    {
        logprintf("ERROR: sendto failed (%d).", WSAGetLastError());
    }
    free(keep_ptr);
}

//--------------------------------------------------

int main(int argc, char** argv)
{
    WSADATA wsaData;
    if (WSAStartup(0x0202, &wsaData) != 0)
    {
        logprintf("ERROR: WSAStartup failed.");
        return 1;
    }

    // Print welcome message.
    puts("\n SA:MP Command Line Remote Console Client");
    puts(" ----------------------------------------");
    puts(" (C) Copyright 2005-2006 SA:MP Team, v1.0\n");

    // If there's not enough command line args, print usage.
    if (argc < 4)
    {
        puts(" Usage:");
        puts("   rcon <ip/host> <port> <password>");
        WSACleanup();
        return 0;
    }

    char* szHost = argv[1];

    hostent* he = gethostbyname(szHost);
    if (he)
    {
        in_addr in;
        memcpy(&in, he->h_addr, he->h_length);
        szHost = inet_ntoa(in);
    }

    unsigned long ip = inet_addr(szHost);
    if (ip == INADDR_NONE)
    {
        logprintf("ERROR: Bad host.");
        WSACleanup();
        return 0;
    }

    // %d would write 4 bytes into 1-byte BYTE elements, so use temporaries.
    unsigned int ip0, ip1, ip2, ip3;
    if (sscanf_s(szHost, "%u.%u.%u.%u", &ip0, &ip1, &ip2, &ip3) != 4 || ip0 > 255 || ip1 > 255 || ip2 > 255 || ip3 > 255)
    {
        logprintf("ERROR: Bad host.");
        WSACleanup();
        return 0;
    }
    ipblock[0] = (BYTE)ip0;
    ipblock[1] = (BYTE)ip1;
    ipblock[2] = (BYTE)ip2;
    ipblock[3] = (BYTE)ip3;

    int port = atoi(argv[2]);
    if (port <= 0 || port > 65535)
    {
        logprintf("ERROR: Bad port.");
        WSACleanup();
        return 0;
    }
    wPort = (WORD)port;
    szPassword = argv[3];
    logprintf("Remote Console: %d.%d.%d.%d:%d...\n", ipblock[0], ipblock[1], ipblock[2], ipblock[3], wPort);

    to.sin_family = AF_INET;
    to.sin_port = htons(wPort);
    to.sin_addr.s_addr = ip;

    s = socket(PF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (s == INVALID_SOCKET)
    {
        logprintf("ERROR: Can't create socket (%d).", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    sockaddr_in s_in;
    memset(&s_in, 0, sizeof(s_in));
    s_in.sin_addr.S_un.S_addr = INADDR_ANY;
    s_in.sin_family = AF_INET;
    s_in.sin_port = 0;
    if (bind(s, (sockaddr*)&s_in, sizeof(s_in)) == SOCKET_ERROR)
    {
        logprintf("ERROR: Can't bind socket (%d).", WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }

    // Setup the console
    SetConsoleCtrlHandler(CtrlHandler, TRUE);
    DWORD dwThreadId;
    HANDLE hConsoleThread = CreateThread(NULL, 0, ConsoleInputThread, NULL, 0, &dwThreadId);
    HANDLE hNetworkThread = CreateThread(NULL, 0, NetworkPumpThread, NULL, 0, &dwThreadId);

    SendCommand("echo RCON admin connected to server.");

    // While not wanting to quit...
    while (!bQuitApp)
    {
        Sleep(100);
    }

    closesocket(s);
    if (hNetworkThread)
    {
        WaitForSingleObject(hNetworkThread, 1000);
        CloseHandle(hNetworkThread);
    }
    if (hConsoleThread)
        CloseHandle(hConsoleThread);
    WSACleanup();

    return 0;
}

//--------------------------------------------------
// EOF
