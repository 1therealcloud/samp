#include "main.h"
#include "gui/netstats.h"

#include "game/debug.h"
#include "game/playerped.h"
#include "gui/gui.h"
#include "net/localplayer.h"
#include "net/objectpool.h"
#include "net/vehiclepool.h"
#include "render/fontrender.h"

#include <RakClientInterface.h>
#include <RakNetStatistics.h>

#include <psapi.h>
#include <stdio.h>
#include <string.h>

#include <static_assert.h>

// 0x00163a78
char szDrawLine[1024] = {0};
// 0x00163e78
char szStatBuf[16384] = {0};
// 0x00167e78
char szDispBuf[16384] = {0};
// 0x0011b858

// 0x000607c0
CNetStats::CNetStats(IDirect3DDevice9* value)
{
    m_dwLastUpdateTick = GetTickCount();
    m_dwLastTotalBytesRecv = 0;
    m_dwLastTotalBytesSent = 0;
    m_dwBPSDownload = 0;
    m_dwBPSUpload = 0;
    m_pD3DDevice = value;
}

// 0x000607f0
void CNetStats::Draw()
{
    if (!pNetGame)
        return;
    RakClientInterface* client = pNetGame->GetRakClient();
    if (!client || !client->IsConnected())
        return;
    RakNetStatisticsStruct* stats = pNetGame->GetRakClient()->GetStatistics();
    if (GetTickCount() - m_dwLastUpdateTick > 1000)
    {
        m_dwLastUpdateTick = GetTickCount();
        m_dwBPSDownload = (DWORD)(stats->bitsReceived >> 3) - m_dwLastTotalBytesRecv;
        m_dwLastTotalBytesRecv = (DWORD)(stats->bitsReceived >> 3);
        m_dwBPSUpload = (DWORD)(stats->totalBitsSent >> 3) - m_dwLastTotalBytesSent;
        m_dwLastTotalBytesSent = (DWORD)(stats->totalBitsSent >> 3);
    }
    float down, up;
    if (m_dwBPSDownload != 0)
        down = (float)m_dwBPSDownload / 1024;
    else
        down = 0.0f;
    if (m_dwBPSUpload != 0)
        up = (float)m_dwBPSUpload / 1024;
    else
        up = 0.0f;
    CNetGamePools* pools = pNetGame->m_pPools;
    CLocalPlayer* local = pools->m_pPlayerPool->m_pLocalPlayer;
    CPlayerPed* ped = *(CPlayerPed**)local;
    sprintf(szDispBuf, "Download Rate: %.2f KB/s\nUpload Rate: %.2f KB/s\n", down, up);
    BYTE modelCounts[212];
    memset(modelCounts, 0, sizeof(modelCounts));
    pools = pNetGame->m_pPools;
    CVehiclePool* vehicles = pools->m_pVehiclePool;
    CObjectPool* objects = pools->m_pObjectPool;
    DWORD vehicleCount = 0, uniqueModels = 0, objectCount = 0;
    if (objects)
        objectCount = objects->GetCount();
    if (vehicles)
    {
        int loadedModels = pGame->CountLoadedVehicleModels();
        for (int id = 0; id != 2000; id++)
        {
            if (vehicles->GetSlotState(id))
            {
                vehicleCount++;
                if (vehicles->GetAt(id)->m_pVehicle)
                {
                    // the original inlines this second Get too, ours runs out of inline budget
                    WORD vehicleId = (WORD)id;
                    CVehicle* vehicle = vehicleId < 2000 && vehicles->m_bVehicleSlotState[vehicleId] ? vehicles->m_pVehicles[vehicleId] : 0;
                    int model = vehicle->m_pVehicle->nModelIndex;
                    modelCounts[model - 400]++;
                }
            }
        }
        for (int model = 0; model != 212; model++)
        {
            if (modelCounts[model])
                uniqueModels++;
        }
        char text[256];
        sprintf(text, "Vehicles: %u\nVehicle Models: %u\nVehicle Models Loaded: %u\nRWObjects: %u\nPedSlotsUsed: %u\nObjectSlotsUsed: %u\nShotCompMode: %u\nFreeIDEs: %u\n",
                vehicleCount, uniqueModels, loadedModels, pGame->GetRwObjectCount(), pGame->CountUsedPlayerSlots(), objectCount, g_netStatsShotCompMode,
                GameCountUnusedModelSlots());
        strcat(szDispBuf, text);
    }
    if (ped)
    {
        if (!ped->IsInVehicle())
            sprintf(szStatBuf, "OnFoot Send Rate: %u\n", local->GetOptimumOnFootSendRate());
        else
            sprintf(szStatBuf, "InCar Send Rate: %u\n", local->GetOptimumInCarSendRate());
        strcat(szDispBuf, szStatBuf);
    }
    if (pGame)
    {
        DWORD used = pGame->GetUsedMemory();
        DWORD total = pGame->GetStreamingMemory();
        if (used && total)
            sprintf(szStatBuf, "Streaming Mem: %uMB Total: %uMB System: %uMB\n", used >> 20, total >> 20, g_gamePhysicalMegabytes);
        // Native appends the previous scratch contents when either value is0.
        strcat(szDispBuf, szStatBuf);
    }
    PROCESS_MEMORY_COUNTERS memory;
    memset(&memory, 0, sizeof(memory));
    if (GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory)))
    {
        sprintf(szStatBuf, "Process Mem: %uKB Working Set: %uKB\n", memory.PagefileUsage >> 10, memory.WorkingSetSize >> 10);
        strcat(szDispBuf, szStatBuf);
    }
    StatisticsToString(stats, szStatBuf, 4);
    strcat(szDispBuf, szStatBuf);
    SIZE fullSize = pDefaultFont->MeasureText(szDispBuf, 0);
    SIZE probe = pDefaultFont->MeasureText("Y", 0);
    RECT rect;
    rect.top = 10;
    // GTA SA virtual address: screen width 0x00C17044
    rect.right = pGame->GetScreenWidth() - 150;
    rect.left = 10;
    rect.bottom = rect.top + probe.cy;
    char* text = szDispBuf;
    int x = 0;
    pDefaultFont->RenderText(0, "Client Network Stats", rect, 0xff8888ee, TRUE);
    rect.top += probe.cy;
    rect.bottom += probe.cy;
    while (*text)
    {
        szDrawLine[x] = *text;
        if (szDrawLine[x] == '\n')
        {
            szDrawLine[x] = 0;
            pDefaultFont->RenderText(0, szDrawLine, rect, 0xffffffff, TRUE);
            rect.top += probe.cy;
            rect.bottom += probe.cy;
            x = 0;
        }
        else
        {
            x++;
        }
        text++;
    }
}
