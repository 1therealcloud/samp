#include "main.h"
#include "gui/svrnetstats.h"

#include <string.h>
// 0x0016c7f8
DWORD g_srvNetStatsHistory[74] = {0};
// 0x0016c920
char szSvrDispBuf[16384] = {0};
// 0x00170920
char szSvrStatBuf[16384] = {0};
// 0x00174920
char szSvrDrawLine[1024] = {0};
// 0x00070cc0
CSrvNetStats::CSrvNetStats(IDirect3DDevice9* device)
{
    lastUpdateTick = GetTickCount();
    lastTotalReceived = 0;
    lastTotalSent = 0;
    downloadRate = 0;
    uploadRate = 0;
    this->device = device;
    memset(g_srvNetStatsHistory, 0, sizeof(g_srvNetStatsHistory));
}

// The original returns without drawing.
// 0x00070d00
void CSrvNetStats::Draw() {}
