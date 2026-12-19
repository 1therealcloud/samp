#include "main.h"
#include "game/scripting.h"

#include "gui/chatwindow.h"

#include <stdarg.h>
#include <string.h>
// 0x002a93f0
CRunningScript* g_scriptThread;
// 0x002a92f0
BYTE g_scriptBuffer[256];
// 0x002a92a8
DWORD* g_scriptVariables[18];
// 0x002a93f4
DWORD g_scriptLastOpcode;
// 0x002a93f8
BOOL g_scriptLocalDebug;

// 0x00155390
FARPROC g_scriptProcessOneCommand = (FARPROC)0x469eb0;
// 0x00163a70
int g_gameExceptionCount;

// 0x000b2150
void Scripting::Initialize()
{
    g_scriptThread = (CRunningScript*)operator new(224);
    memset(g_scriptThread, 0, 224);
}

// 0x00060470
int __stdcall GameExceptionFilter(DWORD code, EXCEPTION_POINTERS* pointers, const char* warning)
{
    if (g_pChat)
    {
        if (!strcmp(warning, "opcode"))
            g_pChat->AddDebugMessage("Warning(opcode 0x%X): Exception 0x%X at 0x%X", g_scriptLastOpcode, code, pointers->ContextRecord->Eip);
        else
            g_pChat->AddDebugMessage("Warning(%s): Exception 0x%X at 0x%X", warning, code, pointers->ContextRecord->Eip);
    }
    if (g_gameExceptionCount < 10)
    {
        ++g_gameExceptionCount;
        return EXCEPTION_EXECUTE_HANDLER;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

// 0x000b1ed0
__declspec(naked) DWORD Scripting::ExecBuffer()
{
    // The backend receives the script thread in ECX and can replace it.
    // clang-format off
    __asm {
        mov dword ptr [g_scriptLocalDebug],1
        mov eax,offset g_scriptBuffer
        mov ecx,g_scriptThread
        mov [ecx+0x14],eax
        call g_scriptProcessOneCommand
        mov ecx,g_scriptThread
        mov eax,[ecx+0xc5]
        mov dword ptr [g_scriptLocalDebug],0
        ret
    }
    // clang-format on
}

// 0x000b1f10
DWORD __cdecl Scripting::ProcessCommand(const OpcodeInfo* command, ...)
{
    va_list args;
    const char* p = command->parameters;
    va_start(args, command);
    memcpy(g_scriptBuffer, &command->opcode, 2);
    int position = 2;
    WORD variables = 0;

    for (int i = 0; i < 18; i++)
        g_scriptThread->localVars[i] = 0;

    g_scriptLastOpcode = command->opcode;

    while (*p)
    {
        switch (*p)
        {
            case 'i':
            {
                int i = va_arg(args, int);
                g_scriptBuffer[position] = 1;
                position++;
                memcpy(&g_scriptBuffer[position], &i, 4);
                position += 4;
                break;
            }
            case 'f':
            {
                float f = (float)va_arg(args, double);
                g_scriptBuffer[position] = 6;
                position++;
                memcpy(&g_scriptBuffer[position], &f, 4);
                position += 4;
                break;
            }
            case 'v':
            {
                DWORD* v = va_arg(args, DWORD*);
                g_scriptBuffer[position] = 3;
                position++;
                g_scriptVariables[variables] = v;
                g_scriptThread->localVars[variables] = *v;
                memcpy(&g_scriptBuffer[position], &variables, 2);
                position += 2;
                variables++;
                break;
            }
            case 's':
            {
                char* sz = va_arg(args, char*);
                unsigned char length = strlen(sz);
                g_scriptBuffer[position] = 14;
                position++;
                g_scriptBuffer[position] = length;
                position++;
                memcpy(&g_scriptBuffer[position], sz, length);
                position += length;
                break;
            }
            case 'z':
            {
                g_scriptBuffer[position] = 0;
                position++;
                break;
            }
            default:
            {
                return 0;
            }
        }
        ++p;
    }
    va_end(args);

    DWORD result = 0;

    __try
    {
        result = ExecBuffer();
        if (variables)
        {
            for (int i = 0; i < variables; i++)
                *g_scriptVariables[i] = g_scriptThread->localVars[i];
        }
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "opcode")) {}

    return result;
}
