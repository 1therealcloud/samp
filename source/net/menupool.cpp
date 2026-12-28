#include "main.h"
#include "net/menupool.h"

#include "game/keystuff.h"
#include "net/netgame.h"
#include "net/samprpc.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <string.h>

#include <static_assert.h>

// 0x0013c0c8
char g_szMenuItems[24][32] = {"SAMP000", "SAMP100", "SAMP001", "SAMP101", "SAMP002", "SAMP102", "SAMP003", "SAMP103", "SAMP004", "SAMP104", "SAMP005", "SAMP105",
                                            "SAMP006", "SAMP106", "SAMP007", "SAMP107", "SAMP008", "SAMP108", "SAMP009", "SAMP109", "SAMP010", "SAMP110", "SAMP011", "SAMP111"};
// 0x00156ac0
DWORD iNumPlayersInRange = 0;
// 0x00156ac4
DWORD iCyclesUntilNextCount = 0;
// 0x00156ac8
BYTE g_commandCameraTargetLabels = 0;
// 0x00156ad0
char szMenuText[92] = {0};

// 0x00007b40
CMenuPool::CMenuPool()
{
    for (BYTE i = 0; i < 128; ++i)
    {
        m_bMenuSlotState[i] = 0;
        m_pMenus[i] = 0;
    }
    m_byteCurrentMenu = 128;
}

// 0x00007eb0
CMenuPool::~CMenuPool()
{
    if (m_byteCurrentMenu != 128)
        m_pMenus[m_byteCurrentMenu]->Hide();
    for (BYTE i = 0; i < 128; ++i)
        if (m_pMenus[i])
        {
            delete m_pMenus[i];
            m_pMenus[i] = 0;
        }
}

STATIC_ASSERT(HIGH_PRIORITY == 1 && RELIABLE == 8);

// 0x00007b90
CMenu* CMenuPool::New(BYTE id, const char* title, float x, float y, BYTE columns, float width1, float width2, const void* interaction)
{
    if (m_pMenus[id])
    {
        delete m_pMenus[id];
        m_pMenus[id] = 0;
    }
    m_bMenuSlotState[id] = 0;
    CMenu* menu = new CMenu(title, x, y, columns, width1, width2, interaction);
    if (menu)
    {
        m_bMenuSlotState[id] = 1;
        m_pMenus[id] = menu;
        return menu;
    }
    return 0;
}

// 0x00007c60
BOOL CMenuPool::Delete(BYTE id)
{
    if (!m_bMenuSlotState[id] || !m_pMenus[id])
        return FALSE;
    m_bMenuSlotState[id] = 0;
    delete m_pMenus[id];
    m_pMenus[id] = 0;
    return TRUE;
}

// 0x00007cb0
void CMenuPool::ShowMenu(BYTE id)
{
    if (id >= 128 || !m_bMenuSlotState[id] || !m_pMenus[id])
        return;
    if (m_byteCurrentMenu != 128)
        m_pMenus[m_byteCurrentMenu]->Hide();
    m_pMenus[id]->Show();
    m_byteCurrentMenu = id;
    m_byteExited = 0;
}

// 0x00007d10
void CMenuPool::HideMenu(BYTE id)
{
    if (id >= 128 || m_byteCurrentMenu == 128 || !m_bMenuSlotState[id] || !m_pMenus[id])
        return;
    m_pMenus[id]->Hide();
    m_byteCurrentMenu = 128;
}

// 0x00007d50
char* CMenuPool::GetTextPointer(const char* suffix)
{
    if (m_byteCurrentMenu == 128)
        return 0;
    CMenu* menu = m_pMenus[m_byteCurrentMenu];
    if (!menu)
        return 0;
    // Native string RVAs: HED 0x001179bc, RW1 0x001179b8, RW2 0x001179b4.
    if (!strcmp(suffix, "HED"))
        return menu->GetMenuTitle();
    if (!strcmp(suffix, "RW1"))
        return menu->GetMenuHeader(0);
    if (!strcmp(suffix, "RW2"))
        return menu->GetMenuHeader(1);
    for (BYTE row = 0; row < 12; ++row)
    {
        if (!strcmp(suffix, ((const char*)g_szMenuItems) + row * 64 + 4))
            return menu->GetMenuItem(0, row);
        if (!strcmp(suffix, ((const char*)g_szMenuItems) + row * 64 + 36))
            return menu->GetMenuItem(1, row);
    }
    return 0;
}

// 0x00007ef0
void CMenuPool::Process()
{
    if (m_byteCurrentMenu == 128)
        return;
    GTA_CONTROLSET* keys = GameGetInternalKeys();
    RakClientInterface* client = pNetGame->m_pRakClient;
    if (keys->current.cross && !keys->previous.cross)
    {
        BYTE row = m_pMenus[m_byteCurrentMenu]->GetSelectedRow();
        if (row != 0xff)
        {
            m_byteExited = 1;
            RakNet::BitStream stream;
            stream.Write(row);
            client->RPC(RPC_MenuSelected, &stream, HIGH_PRIORITY, RELIABLE, 0, false);
        }
    }
    else if (keys->current.triangle && !keys->previous.triangle)
    {
        m_byteExited = 1;
        client->RPC(RPC_MenuExited, (RakNet::BitStream*)0, HIGH_PRIORITY, RELIABLE, 0, false);
    }
    else if (m_byteExited)
    {
        HideMenu(m_byteCurrentMenu);
        m_byteExited = 0;
    }
}
