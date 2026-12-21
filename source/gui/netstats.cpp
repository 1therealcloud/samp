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
char g_netStatsLine[1024];
// 0x00163e78
char g_netStatsScratch[16384];
// 0x00167e78
char g_netStatsDisplay[16384];
// 0x00156ab0
DWORD g_netStatsShotCompMode;
// 0x0011b7b4
const char g_netStatsTitle[21] = "Client Network Stats";
// 0x0011b7cc
const char g_netStatsProcessFormat[37] = "Process Mem: %uKB Working Set: %uKB\n";
// 0x0011b7f4
const char g_netStatsMemoryFormat[46] = "Streaming Mem: %uMB Total: %uMB System: %uMB\n";
// 0x0011b824
const char g_netStatsInCarFormat[21] = "InCar Send Rate: %u\n";
// 0x0011b83c
const char g_netStatsOnFootFormat[22] = "OnFoot Send Rate: %u\n";
// 0x0011b858
const char g_netStatsModelsFormat[140] =
    "Vehicles: %u\nVehicle Models: %u\nVehicle Models Loaded: %u\nRWObjects: %u\nPedSlotsUsed: %u\nObjectSlotsUsed: %u\nShotCompMode: %u\nFreeIDEs: %u\n";
// 0x0011b8e4
const char g_netStatsRatesFormat[49] = "Download Rate: %.2f KB/s\nUpload Rate: %.2f KB/s\n";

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
    if (!g_pNetGame)
        return;
    RakClientInterface* client = *(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c);
    if (!client || !client->IsConnected())
        return;
    RakNetStatisticsStruct* stats = (*(RakClientInterface**)((BYTE*)g_pNetGame + 0x2c))->GetStatistics();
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
    BYTE* pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CLocalPlayer* local = *(CLocalPlayer**)(*(BYTE**)(pools + 8) + 0x1e);
    CPed* ped = *(CPed**)local;
    sprintf(g_netStatsDisplay, g_netStatsRatesFormat, down, up);
    BYTE modelCounts[212];
    memset(modelCounts, 0, sizeof(modelCounts));
    pools = *(BYTE**)((BYTE*)g_pNetGame + 0x3de);
    CVehiclePool* vehicles = *(CVehiclePool**)(pools + 0xc);
    CObjectPool* objects = *(CObjectPool**)(pools + 0x14);
    DWORD vehicleCount = 0, uniqueModels = 0, objectCount = 0;
    if (objects)
        objectCount = objects->GetCount();
    if (vehicles)
    {
        int loadedModels = g_pGame->CountBackendVehicleModelRecords();
        for (int id = 0; id != 2000; id++)
        {
            if (vehicles->DoesExist(id))
            {
                vehicleCount++;
                if (vehicles->Get(id)->m_pGameVehicle)
                {
#if defined(MATCHING)
                    // the original inlines this second Get too, ours runs out of inline budget
                    WORD vehicleId = (WORD)id;
                    CVehicle* vehicle = vehicleId < 2000 && vehicles->m_bNotEmpty[vehicleId] ? vehicles->m_pObjects[vehicleId] : 0;
                    int model = *(short*)((BYTE*)vehicle->m_pGameVehicle + 0x22);
#else
                    int model = *(short*)((BYTE*)vehicles->Get(id)->m_pGameVehicle + 0x22);
#endif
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
        sprintf(text, g_netStatsModelsFormat, vehicleCount, uniqueModels, loadedModels, g_pGame->GetBackendWordB71804(), g_pGame->CountUsedPlayerSlots(), objectCount, g_netStatsShotCompMode, GameCountUnusedModelSlots());
        strcat(g_netStatsDisplay, text);
    }
    if (ped)
    {
        if (!ped->IsInVehicle())
            sprintf(g_netStatsScratch, g_netStatsOnFootFormat, local->GetOnFootSendRate());
        else
            sprintf(g_netStatsScratch, g_netStatsInCarFormat, local->GetInCarSendRate());
        strcat(g_netStatsDisplay, g_netStatsScratch);
    }
    if (g_pGame)
    {
        DWORD used = g_pGame->GetUsedMemory();
        DWORD total = g_pGame->GetStreamingMemory();
        if (used && total)
            sprintf(g_netStatsScratch, g_netStatsMemoryFormat, used >> 20, total >> 20, g_gamePhysicalMegabytes);
        // Native appends the previous scratch contents when either value is0.
        strcat(g_netStatsDisplay, g_netStatsScratch);
    }
    PROCESS_MEMORY_COUNTERS memory;
    memset(&memory, 0, sizeof(memory));
    if (GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory)))
    {
        sprintf(g_netStatsScratch, g_netStatsProcessFormat, memory.PagefileUsage >> 10, memory.WorkingSetSize >> 10);
        strcat(g_netStatsDisplay, g_netStatsScratch);
    }
    StatisticsToString(stats, g_netStatsScratch, 4);
    strcat(g_netStatsDisplay, g_netStatsScratch);
    SIZE fullSize = g_deviceFonts->GetTextScreenSize(g_netStatsDisplay, 0);
    SIZE probe = g_deviceFonts->GetTextScreenSize(g_fontMeasureProbe, 0);
    RECT rect;
    rect.top = 10;
    // GTA SA virtual address: screen width 0x00C17044
    rect.right = g_pGame->GetScreenWidth() - 150;
    rect.left = 10;
    rect.bottom = rect.top + probe.cy;
    char* text = g_netStatsDisplay;
    int x = 0;
    g_deviceFonts->DrawText(0, g_netStatsTitle, rect, 0xff8888ee, TRUE);
    rect.top += probe.cy;
    rect.bottom += probe.cy;
    while (*text)
    {
        g_netStatsLine[x] = *text;
        if (g_netStatsLine[x] == '\n')
        {
            g_netStatsLine[x] = 0;
            g_deviceFonts->DrawText(0, g_netStatsLine, rect, 0xffffffff, TRUE);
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
