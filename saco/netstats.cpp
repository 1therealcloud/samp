//
// Version: $Id: netstats.cpp,v 1.4 2006/04/15 22:43:03 kyeman Exp $
//

#include "main.h"
#include <stdio.h>

extern CGame* pGame;
extern CNetGame* pNetGame;
extern GAME_SETTINGS tSettings;
extern CChatWindow *pChatWindow;

CNetStats::CNetStats(IDirect3DDevice9 *pD3DDevice)
{
	m_dwLastUpdateTick = GetTickCount();
	m_dwLastTotalBytesRecv = 0;
	m_dwLastTotalBytesSent = 0;
	m_dwBPSDownload = 0;
	m_dwBPSUpload = 0;
	m_pD3DDevice = pD3DDevice;
}

void CNetStats::Draw()
{
	char szDispBuf[2048];
	char szStatBuf[2048];
	D3DDISPLAYMODE dDisplayMode;
	RECT rect;
	RakNetStatisticsStruct *pRakStats = pNetGame->GetRakClient()->GetStatistics();
	float fDown,fUp;

	if((GetTickCount() - m_dwLastUpdateTick) > 1000) {
		m_dwLastUpdateTick = GetTickCount();
		
		m_dwBPSDownload = ((UINT)(pRakStats->bitsReceived / 8)) - m_dwLastTotalBytesRecv;
		m_dwLastTotalBytesRecv = (UINT)(pRakStats->bitsReceived / 8);

		m_dwBPSUpload = ((UINT)(pRakStats->totalBitsSent / 8)) - m_dwLastTotalBytesSent;
		m_dwLastTotalBytesSent = (UINT)(pRakStats->totalBitsSent / 8);
	}

	if(m_dwBPSDownload != 0) {
		fDown = (float)m_dwBPSDownload / 1024;
	} else {
		fDown = 0.0f;
	}

	if(m_dwBPSUpload != 0) {
		fUp = (float)m_dwBPSUpload / 1024;
	} else {
		fUp = 0.0f;
	}

	CLocalPlayer *pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();
	CPlayerPed *pPlayerPed = pLocalPlayer->GetPlayerPed();

	sprintf(szDispBuf,"--- Network Stats ---\n\nDownload Rate: %.2f kbps\nUpload Rate: %.2f kbps\n",
		fDown,fUp);

	if(pPlayerPed) {
		if(!pPlayerPed->IsInVehicle()) {
			sprintf(szStatBuf,"OnFoot Send Rate: %u\n\n",pLocalPlayer->GetOptimumOnFootSendRate());
		} else {
			sprintf(szStatBuf,"InCar Send Rate: %u\n\n",pLocalPlayer->GetOptimumInCarSendRate());
		}
		strcat(szDispBuf,szStatBuf);
	}

	m_pD3DDevice->GetDisplayMode(0,&dDisplayMode);

	rect.top		= 150;
	rect.bottom		= 600;
	rect.left		= (dDisplayMode.Width / 2) - 200;
	rect.right		= (dDisplayMode.Width / 2) + 400;

	pChatWindow->m_pD3DFont->DrawText(NULL,szDispBuf,-1,&rect,DT_LEFT,0xFF000000);
	rect.top -= 1; rect.left -= 1;
	pChatWindow->m_pD3DFont->DrawText(NULL,szDispBuf,-1,&rect,DT_LEFT,0xFFFFFFFF);
}
