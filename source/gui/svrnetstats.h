#ifndef SVRNETSTATS_H
#define SVRNETSTATS_H

#include <windows.h>
struct IDirect3DDevice9;
class CSvrNetStats
{
public:
    DWORD lastTotalSent, lastTotalReceived, lastUpdateTick;
    DWORD uploadRate, downloadRate;
    IDirect3DDevice9* device;
    // 0x00070cc0
    CSvrNetStats(IDirect3DDevice9* device);
    // 0x00070d00
    void Draw();
};
// 0x0016c7f8
extern DWORD RakServerStats[74];

#endif // SVRNETSTATS_H
