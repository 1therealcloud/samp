#include "main.h"
#include "net/textdrawpool.h"

#include "game/textdraw.h"
#include "gui/gui.h"
// 0x0001e260
CTextDrawPool::CTextDrawPool()
{
    for (int i = 0; i != 2304; ++i)
    {
        m_pTextDraw[i] = 0;
        m_bSlotState[i] = 0;
    }
    GameInitializeTextDrawTextures();
}

// 0x0001e390
CTextDrawPool::~CTextDrawPool()
{
    for (int i = 0; i < 2304; ++i)
    {
        CTextDraw* draw = m_pTextDraw[i];
        if (!draw)
            continue;
        delete draw;
        m_pTextDraw[i] = 0;
        m_bSlotState[i] = 0;
    }
}

// 0x0001e3d0
CTextDraw* CTextDrawPool::New(WORD id, const TEXT_DRAW_TRANSMIT* info, const char* text)
{
    DWORD index = id;
    if (m_pTextDraw[index])
        Delete(id);
    CTextDraw* draw = new CTextDraw(info, text);
    if (draw)
    {
        m_pTextDraw[index] = draw;
        m_bSlotState[index] = 1;
        return draw;
    }
    return 0;
}

// 0x0001e2b0
void CTextDrawPool::Delete(WORD id)
{
    CTextDraw* draw = m_pTextDraw[id];
    if (!draw)
        return;
    delete draw;
    m_pTextDraw[id] = 0;
    m_bSlotState[id] = 0;
}

// 0x0001e2f0
void CTextDrawPool::Draw()
{
    int i = 0;
    if (!pScoreBoard || !pScoreBoard->m_bEnabled)
    {
        do
        {
            if (m_bSlotState[i])
                m_pTextDraw[i]->Draw();
        }
        while (++i != 2304);
    }
}

// 0x0001e330
void CTextDrawPool::PrepareModelPreviews()
{
    for (int i = 0; i != 2304; i++)
        if (m_bSlotState[i])
            m_pTextDraw[i]->PrepareModelPreview();
}

// 0x0001e360
void CTextDrawPool::DeleteDeviceObjects()
{
    for (int i = 0; i != 2304; i++)
        if (m_bSlotState[i])
            m_pTextDraw[i]->DeleteDeviceObjects();
}
