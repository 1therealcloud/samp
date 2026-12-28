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
    lastUpdateTick = GetTickCount();
    lastTotalReceived = 0;
    lastTotalSent = 0;
    downloadRate = 0;
    uploadRate = 0;
    device = value;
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
    if (GetTickCount() - lastUpdateTick > 1000)
    {
        lastUpdateTick = GetTickCount();
        downloadRate = (DWORD)(stats->bitsReceived >> 3) - lastTotalReceived;
        lastTotalReceived = (DWORD)(stats->bitsReceived >> 3);
        uploadRate = (DWORD)(stats->totalBitsSent >> 3) - lastTotalSent;
        lastTotalSent = (DWORD)(stats->totalBitsSent >> 3);
    }
    float down, up;
    if (downloadRate != 0)
        down = (float)downloadRate / 1024;
    else
        down = 0.0f;
    if (uploadRate != 0)
        up = (float)uploadRate / 1024;
    else
        up = 0.0f;
    CNetGamePools* pools = pNetGame->pools;
    CLocalPlayer* local = pools->players->local;
    CPlayerPed* ped = *(CPlayerPed**)local;
    sprintf(szDispBuf, "Download Rate: %.2f KB/s\nUpload Rate: %.2f KB/s\n", down, up);
    BYTE modelCounts[212];
    memset(modelCounts, 0, sizeof(modelCounts));
    pools = pNetGame->pools;
    CVehiclePool* vehicles = pools->vehicles;
    CObjectPool* objects = pools->objects;
    DWORD vehicleCount = 0, uniqueModels = 0, objectCount = 0;
    if (objects)
        objectCount = objects->GetCount();
    if (vehicles)
    {
        int loadedModels = pGame->CountLoadedVehicleModels();
        for (int id = 0; id != 2000; id++)
        {
            if (vehicles->DoesExist(id))
            {
                vehicleCount++;
                if (vehicles->Get(id)->m_pGameVehicle)
                {
                    // the original inlines this second Get too, ours runs out of inline budget
                    WORD vehicleId = (WORD)id;
                    CVehicle* vehicle = vehicleId < 2000 && vehicles->m_bNotEmpty[vehicleId] ? vehicles->m_pObjects[vehicleId] : 0;
                    int model = vehicle->m_pGameVehicle->model;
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
        sprintf(text, "Vehicles: %u\nVehicle Models: %u\nVehicle Models Loaded: %u\nRWObjects: %u\nPedSlotsUsed: %u\nObjectSlotsUsed: %u\nShotCompMode: %u\nFreeIDEs: %u\n", vehicleCount, uniqueModels, loadedModels, pGame->GetRwObjectCount(), pGame->CountUsedPlayerSlots(), objectCount, g_netStatsShotCompMode, GameCountUnusedModelSlots());
        strcat(szDispBuf, text);
    }
    if (ped)
    {
        if (!ped->IsInVehicle())
            sprintf(szStatBuf, "OnFoot Send Rate: %u\n", local->GetOnFootSendRate());
        else
            sprintf(szStatBuf, "InCar Send Rate: %u\n", local->GetInCarSendRate());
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
    SIZE fullSize = pDefaultFont->GetTextScreenSize(szDispBuf, 0);
    SIZE probe = pDefaultFont->GetTextScreenSize("Y", 0);
    RECT rect;
    rect.top = 10;
    // GTA SA virtual address: screen width 0x00C17044
    rect.right = pGame->GetScreenWidth() - 150;
    rect.left = 10;
    rect.bottom = rect.top + probe.cy;
    char* text = szDispBuf;
    int x = 0;
    pDefaultFont->DrawText(0, "Client Network Stats", rect, 0xff8888ee, TRUE);
    rect.top += probe.cy;
    rect.bottom += probe.cy;
    while (*text)
    {
        szDrawLine[x] = *text;
        if (szDrawLine[x] == '\n')
        {
            szDrawLine[x] = 0;
            pDefaultFont->DrawText(0, szDrawLine, rect, 0xffffffff, TRUE);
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
