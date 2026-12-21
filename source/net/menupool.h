#ifndef MENUPOOL_H
#define MENUPOOL_H

#include "game/menu.h"

#include <static_assert.h>

struct RPCParameters;
#pragma pack(push, 1)
// Native allocation is0x402 bytes; current-menu sentinel is128.
class CMenuPool
{
    // 0x0001c390
    friend void ScrInitMenu(RPCParameters* parameters);
    CMenu* menus[128];
    DWORD active[128];
    // pendingClose is intentionally untouched by native construction.
    BYTE currentMenu, pendingClose;

public:
    // Native includes ID128, reading a DWORD at400 across the allocation edge.
    // 0x000177b0
    DWORD GetActiveState(BYTE id)
    {
        if (id > 128)
            return 0;
        return *(DWORD*)((BYTE*)this + 0x200 + id * 4);
    }
    // 0x00007ef0
    void Process();
    // 0x00007d50
    char* GetTextPointer(const char* suffix);
    // 0x00007b40
    CMenuPool();
    // 0x00007eb0
    ~CMenuPool();
    // 0x00007b90
    CMenu* Create(BYTE id, const char* title, float x, float y, BYTE columns, float width1, float width2, const void* interaction);
    // 0x00007c60
    BOOL Delete(BYTE id);
    // 0x00007cb0
    void Show(BYTE id);
    // 0x00007d10
    void Hide(BYTE id);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CMenuPool) == 0x402);
// 0x001179c4
extern const int g_menuSelectedRpc;
#if defined(MATCHING)
#define g_menuSelectedRpc (*(const int*)"\x84")
#endif
// 0x001179c0
extern const int g_menuExitedRpc;
#if defined(MATCHING)
#define g_menuExitedRpc (*(const int*)"\x8c")
#endif

#endif // MENUPOOL_H
