#ifndef SVRNETSTATS_H
#define SVRNETSTATS_H

#include <windows.h>
struct IDirect3DDevice9;
class CSrvNetStats
{
public:
    DWORD lastTotalSent, lastTotalReceived, lastUpdateTick;
    DWORD uploadRate, downloadRate;
    IDirect3DDevice9* device;
    // 0x00070cc0
    CSrvNetStats(IDirect3DDevice9* device);
    // 0x00070d00
    void Draw();
};
// 0x0016c7f8
extern DWORD g_srvNetStatsHistory[74];

#endif // SVRNETSTATS_H
