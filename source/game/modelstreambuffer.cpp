#if defined(MATCHING)
#include <NetworkTypes.h>
#endif
#include "game/modelfile.h"

#if defined(MATCHING)
// the original keeps this setter in its own object, unreferenced
// 0x000bb040
// clang-format off
__declspec(naked) void CModelFileStream::SetBuffer(BYTE*, DWORD)
{
    __asm {
        mov eax, [esp + 4]
        xor edx, edx
        mov [ecx], eax
        mov eax, [esp + 8]
        mov [ecx + 8], eax
        mov [ecx + 4], edx
        mov [ecx + 0xc], dl
        mov [ecx + 0xd], dl
        ret 8
    }
}
// clang-format on
#endif
