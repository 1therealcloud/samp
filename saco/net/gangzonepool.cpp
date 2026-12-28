#include "main.h"
#include "net/gangzonepool.h"

#include "game/game.h"

#include <stdlib.h>
#include <string.h>
// Native record allocation is malloc; release calls operator delete.
// 0x001569a0
BYTE g_gangZoneFlashPhase = 0;
// 0x001569a4
DWORD g_gangZoneFlashTick = 0;
// 0x00002150
CGangZonePool::CGangZonePool()
{
    for (WORD i = 0; i < 1024; ++i)
    {
        m_pGangZone[i] = 0;
        m_bSlotState[i] = 0;
    }
}

// 0x00002180
CGangZonePool::~CGangZonePool()
{
    for (WORD i = 0; i < 1024; ++i)
        if (m_pGangZone[i])
        {
            delete m_pGangZone[i];
            m_pGangZone[i] = 0;
        }
}

// 0x000021b0
void CGangZonePool::New(WORD id, float minX, float minY, float maxX, float maxY, DWORD color)
{
    if (m_pGangZone[id])
    {
        delete m_pGangZone[id];
        m_pGangZone[id] = 0;
        m_bSlotState[id] = 0;
    }
    GANG_ZONE* zone = (GANG_ZONE*)malloc(24);
    if (!zone)
        return;
    memcpy(zone->fPos, &minX, 4);
    memcpy(zone->fPos + 1, &maxY, 4);
    memcpy(zone->fPos + 2, &maxX, 4);
    memcpy(zone->fPos + 3, &minY, 4);
    zone->dwColor = color;
    zone->dwAltColor = color;
    m_pGangZone[id] = zone;
    m_bSlotState[id] = 1;
}

// 0x00002230
void CGangZonePool::Flash(WORD id, DWORD color)
{
    if (m_pGangZone[id])
        m_pGangZone[id]->dwAltColor = color;
}

// 0x00002250
void CGangZonePool::StopFlash(WORD id)
{
    if (m_pGangZone[id])
        m_pGangZone[id]->dwAltColor = m_pGangZone[id]->dwColor;
}

// 0x00002270
void CGangZonePool::Delete(WORD id)
{
    if (m_pGangZone[id])
    {
        delete m_pGangZone[id];
        m_pGangZone[id] = 0;
        m_bSlotState[id] = 0;
    }
}

// 0x000022a0
void CGangZonePool::Draw()
{
    DWORD now = GetTickCount();
    if ((LONG)(now - g_gangZoneFlashTick) >= 500)
    {
        g_gangZoneFlashPhase = (BYTE)~g_gangZoneFlashPhase;
        g_gangZoneFlashTick = now;
    }
    for (WORD i = 0; i < 1024; ++i)
        if (m_bSlotState[i])
        {
            GANG_ZONE* zone = m_pGangZone[i];
            pGame->DrawGangZone(zone->fPos, g_gangZoneFlashPhase ? zone->dwAltColor : zone->dwColor);
        }
}
