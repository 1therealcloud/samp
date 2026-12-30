/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		botmode.h
	desc:
		Script of the npc, header file.

*/

#ifndef SAMPBOT_BOTMODE_H
#define SAMPBOT_BOTMODE_H

extern char szGameModeFileName[256];

//----------------------------------------------------------------------------------

#pragma pack(1)
class CBotMode
{
private:
	AMX m_amx;
	bool m_bInitialised;
	bool m_bSleeping;
	float m_fSleepTime;

public:
	CBotMode();
	~CBotMode();

	char* GetFileName() { return &szGameModeFileName[0]; };

	bool Load(char* pFileName);
	void Unload();
	void Frame(float fElapsedTime);

	int CallPublic(char* szFunctionName);
	int OnNPCConnect(cell myplayerid);
	int OnNPCDisconnect(unsigned char * szReason);
	int OnNPCSpawn();
	int OnNPCEnterVehicle(cell vehicleid, cell seatid);
	int OnNPCExitVehicle();
	int OnClientMessage(cell color, unsigned char * szText);
	int OnPlayerDeath(cell playerid);
	int OnPlayerText(cell playerid, unsigned char * szText);
	int OnPlayerStreamIn(cell playerid);
	int OnPlayerStreamOut(cell playerid);
	int OnVehicleStreamIn(cell vehicleid);
	int OnVehicleStreamOut(cell vehicleid);
	int OnRecordingPlaybackEnd();
};

//----------------------------------------------------------------------------------

#endif
