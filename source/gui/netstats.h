#ifndef NETSTATS_H
#define NETSTATS_H

#include <stddef.h>
#include <windows.h>

#include <static_assert.h>

struct IDirect3DDevice9;
class CNetStats
{
public:
    DWORD m_dwLastTotalBytesSent, m_dwLastTotalBytesRecv, m_dwLastUpdateTick, m_dwBPSUpload, m_dwBPSDownload;
    IDirect3DDevice9* m_pD3DDevice;
    // 0x000607c0
    CNetStats(IDirect3DDevice9* device);
    // 0x000607f0
    void Draw();
};
STATIC_ASSERT(sizeof(CNetStats) == 24);
STATIC_ASSERT(offsetof(CNetStats, m_dwLastUpdateTick) == 8);
// Native buffers have unsafe writes/concatenations; overflow adjacency is unproven.
// 0x00163a78
extern char szDrawLine[1024];
// 0x00163e78
extern char szStatBuf[16384];
// 0x00167e78
extern char szDispBuf[16384];
// 0x00156ab0
extern DWORD g_netStatsShotCompMode;
// 0x0011b858

#endif // NETSTATS_H
