#include "main.h"
#include "game/util.h"

#include <string.h>

// 0x000b3480
int GameTxdFind(const char* name)
{
    int result;
    // Native GTA adapter: preserve the EDX call target and caller cleanup.
    // clang-format off
    __asm {
        push name
        mov edx,0x731850
        call edx
        pop edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000b34a0
int GameTxdAdd(const char* name)
{
    int result;
    // clang-format off
    __asm {
        push name
        mov edx,0x731c80
        call edx
        pop edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000b34c0
DWORD GameTxdLoad(int index, const char* path)
{
    BYTE result = 0;
    // Native supplies EAX=0 and takes only the backend AL result.
    // clang-format off
    __asm {
        xor eax,eax
        push path
        push index
        mov edx,0x7320b0
        call edx
        mov result,al
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

// Texture dictionary reference/slot adapters. Only the native -1 gates are
// applied; other indices pass through unchanged to their GTA backends.
// 0x000b34f0
void GameTxdAddRef(int index)
{
    // clang-format off
    __asm {
        push index
        mov edx,0x731a00
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000b3500
void GameTxdRemoveRef(int index)
{
    // clang-format off
    __asm {
        push index
        mov edx,0x731a30
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000b3510
void GameTxdPush()
{
    // clang-format off
    __asm {
        mov edx,0x7316a0
        call edx
    }
    // clang-format on
}

// 0x000b3520
void GameTxdPop()
{
    // clang-format off
    __asm {
        mov edx,0x7316b0
        call edx
    }
    // clang-format on
}

// 0x000b3530
void GameTxdSetCurrent(int index)
{
    // clang-format off
    __asm {
        push index
        mov edx,0x7319c0
        call edx
        pop edx
    }
    // clang-format on
}

// 0x000b3540
void* GameTxdReadTexture(const char* name)
{
    // Native constructs a one-pointer CSprite2d on the stack; this is an out-object, not the EAX result.
    void* texture = 0;
    // clang-format off
    __asm push name
    __asm lea ecx,texture
    __asm mov edx,0x727270
    __asm call edx
        // clang-format on
        return texture;
}

// 0x000b3560
__declspec(noinline) void GameDestroyTextDrawTexture(void* texture)
{
    void* spriteTexture = texture;
    // GTA CSprite2d deletion receives the address of a one-pointer local.
    // clang-format off
    __asm {
        lea ecx,spriteTexture
        mov edx,0x7281e0
        call edx
    }
    // clang-format on
}

// Native performs name lookup, then removes the slot only when it is not -1.
// 0x000b3580
void GameTxdRemoveSlotByName(const char* name)
{
    int index = GameTxdFind(name);
    if (index != -1)
    {
        // clang-format off
        __asm {
            push index
            mov edx, 0x731cd0
            call edx
            pop edx
        }
        // clang-format on
    }
}

// 0x000b35b0
void GameTxdRemove(int index)
{
    if (index != -1)
    {
        // clang-format off
        __asm {
            push index
            mov edx, 0x731e90
            call edx
            pop edx
        }
        // clang-format on
    }
}

// 0x000b35d0
void GameTxdRemoveSlot(int index)
{
    if (index != -1)
    {
        // clang-format off
        __asm {
            push index
            mov edx, 0x731cd0
            call edx
            pop edx
        }
        // clang-format on
    }
}

// 0x000b35f0
DWORD GameTxdGetReferenceCount(int index)
{
    DWORD result = 0xffffffff;
    if (index != -1)
    {
        // clang-format off
        __asm {
            push index
            mov edx, 0x731aa0
            call edx
            mov result, eax
            pop edx
        }
        // clang-format on
    }
    return result;
}
