#ifndef NETSTATS_H
#define NETSTATS_H

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

struct IDirect3DDevice9;
class CNetStats
{
public:
    DWORD lastTotalSent, lastTotalReceived, lastUpdateTick, uploadRate, downloadRate;
    IDirect3DDevice9* device;
    // 0x000607c0
    CNetStats(IDirect3DDevice9* device);
    // 0x000607f0
    void Draw();
};
STATIC_ASSERT(sizeof(CNetStats) == 24);
STATIC_ASSERT(offsetof(CNetStats, lastUpdateTick) == 8);
// Native buffers have unsafe writes/concatenations; overflow adjacency is unproven.
// 0x00163a78
extern char g_netStatsLine[1024];
// 0x00163e78
extern char g_netStatsScratch[16384];
// 0x00167e78
extern char g_netStatsDisplay[16384];
// 0x00156ab0
extern DWORD g_netStatsShotCompMode;
// 0x0011b858
#if !defined(MATCHING)
extern const char g_netStatsModelsFormat[140];
#endif

#endif // NETSTATS_H
