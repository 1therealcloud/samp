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
    CMenu* m_pMenus[128];
    DWORD m_bMenuSlotState[128];
    // pendingClose is intentionally untouched by native construction.
    BYTE m_byteCurrentMenu, m_byteExited;

public:
    // Native includes ID128, reading a DWORD at400 across the allocation edge.
    // 0x000177b0
    DWORD GetSlotState(BYTE id)
    {
        if (id > 128)
            return 0;
        return m_bMenuSlotState[id];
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
    CMenu* New(BYTE id, const char* title, float x, float y, BYTE columns, float width1, float width2, const void* interaction);
    // 0x00007c60
    BOOL Delete(BYTE id);
    // 0x00007cb0
    void ShowMenu(BYTE id);
    // 0x00007d10
    void HideMenu(BYTE id);
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CMenuPool) == 0x402);

#endif // MENUPOOL_H
