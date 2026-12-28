#ifndef TEXTDRAWPOOL_H
#define TEXTDRAWPOOL_H

#include "game/textdraw.h"

#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
class CTextDrawPool
{
    DWORD m_bSlotState[2304];
    CTextDraw* m_pTextDraw[2304];

public:
    // 0x000177d0
    CTextDraw* GetAt(WORD id)
    {
        if (id >= 2304)
            return 0;
        DWORD index = id;
        if (m_bSlotState[index] == 0)
            return 0;
        return m_pTextDraw[index];
    }
    // 0x0001e260
    CTextDrawPool();
    // 0x0001e390
    ~CTextDrawPool();
    // 0x0001e2b0
    void Delete(WORD id);
    // 0x0001e3d0
    CTextDraw* New(WORD id, const TEXT_DRAW_TRANSMIT* info, const char* text);
    // 0x0001e2f0
    void Draw();
    // 0x0001e330
    void PrepareModelPreviews();
    // 0x0001e360
    void DeleteDeviceObjects();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CTextDrawPool) == 0x4800);

#endif // TEXTDRAWPOOL_H
