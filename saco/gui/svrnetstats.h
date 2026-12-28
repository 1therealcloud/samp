#ifndef SVRNETSTATS_H
#define SVRNETSTATS_H

#include <windows.h>
struct IDirect3DDevice9;
class CSvrNetStats
{
public:
    DWORD m_dwLastTotalBytesSent, m_dwLastTotalBytesRecv, m_dwLastUpdateTick;
    DWORD m_dwBPSUpload, m_dwBPSDownload;
    IDirect3DDevice9* m_pD3DDevice;
    // 0x00070cc0
    CSvrNetStats(IDirect3DDevice9* device);
    // 0x00070d00
    void Draw();
};
// 0x0016c7f8
extern DWORD RakServerStats[74];

#endif // SVRNETSTATS_H
