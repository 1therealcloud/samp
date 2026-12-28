#include "main.h"
#include "gui/svrnetstats.h"

#include <string.h>
// 0x0016c7f8
DWORD RakServerStats[74] = {0};
// 0x0016c920
char szSvrDispBuf[16384] = {0};
// 0x00170920
char szSvrStatBuf[16384] = {0};
// 0x00174920
char szSvrDrawLine[1024] = {0};
// 0x00070cc0
CSvrNetStats::CSvrNetStats(IDirect3DDevice9* device)
{
    m_dwLastUpdateTick = GetTickCount();
    m_dwLastTotalBytesRecv = 0;
    m_dwLastTotalBytesSent = 0;
    m_dwBPSDownload = 0;
    m_dwBPSUpload = 0;
    this->m_pD3DDevice = device;
    memset(RakServerStats, 0, sizeof(RakServerStats));
}

// The original returns without drawing.
// 0x00070d00
void CSvrNetStats::Draw() {}
