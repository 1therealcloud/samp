#include "main.h"
#include "game/scripting.h"

#include "gui/chatwindow.h"

#include <stdarg.h>
#include <string.h>
// 0x00155390
FARPROC ProcessOneCommand = (FARPROC)0x469eb0;
// 0x002a92a8
DWORD* pdwParamVars[18] = {0};
// 0x002a92f0
BYTE ScriptBuf[256] = {0};
// 0x002a93f0
GAME_SCRIPT_THREAD* gst = 0;
// 0x002a93f4
DWORD dwScmOpcodeDebug = 0;
// 0x002a93f8
BOOL bScmLocalDebug = 0;


// 0x000b1ed0
DWORD ExecuteScriptBuf()
{
    bScmLocalDebug = TRUE;
    // clang-format off
    __asm
    {
        mov eax, OFFSET ScriptBuf
        mov ecx, gst
        mov [ecx + 0x14], eax
        call ProcessOneCommand
        mov ecx, gst
        mov eax, [ecx + 0xC5] // the thread's condition flag
    }
    // clang-format on
    bScmLocalDebug = FALSE;
}

// 0x000b1f10
DWORD __cdecl ScriptCommand(const SCRIPT_COMMAND* command, ...)
{
    va_list args;
    const char* p = command->Params;
    va_start(args, command);
    memcpy(ScriptBuf, &command->OpCode, 2);
    int position = 2;
    WORD variables = 0;

    for (int i = 0; i < 18; i++)
        gst->dwLocalVar[i] = 0;

    dwScmOpcodeDebug = command->OpCode;

    while (*p)
    {
        switch (*p)
        {
            case 'i':
            {
                int i = va_arg(args, int);
                ScriptBuf[position] = 1;
                position++;
                memcpy(&ScriptBuf[position], &i, 4);
                position += 4;
                break;
            }
            case 'f':
            {
                float f = (float)va_arg(args, double);
                ScriptBuf[position] = 6;
                position++;
                memcpy(&ScriptBuf[position], &f, 4);
                position += 4;
                break;
            }
            case 'v':
            {
                DWORD* v = va_arg(args, DWORD*);
                ScriptBuf[position] = 3;
                position++;
                pdwParamVars[variables] = v;
                gst->dwLocalVar[variables] = *v;
                memcpy(&ScriptBuf[position], &variables, 2);
                position += 2;
                variables++;
                break;
            }
            case 's':
            {
                char* sz = va_arg(args, char*);
                unsigned char length = strlen(sz);
                ScriptBuf[position] = 14;
                position++;
                ScriptBuf[position] = length;
                position++;
                memcpy(&ScriptBuf[position], sz, length);
                position += length;
                break;
            }
            case 'z':
            {
                ScriptBuf[position] = 0;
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
        result = ExecuteScriptBuf();
        if (variables)
        {
            for (int i = 0; i < variables; i++)
                *pdwParamVars[i] = gst->dwLocalVar[i];
        }
    }
    __except (GameExceptionFilter(GetExceptionCode(), GetExceptionInformation(), "opcode")) {}

    return result;
}

// 0x000b2150
void InitScripting()
{
    gst = (GAME_SCRIPT_THREAD*)operator new(224);
    memset(gst, 0, 224);
}
