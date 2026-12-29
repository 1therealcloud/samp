/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		SAMapAndreas.h
	desc:
		Ground height from the MapAndreas data, nothing uses it

*/

#ifndef SAMPSRV_SAMAPANDREAS_H
#define SAMPSRV_SAMAPANDREAS_H

#define MAP_ANDREAS_MODE_NONE			0
#define MAP_ANDREAS_MODE_MINIMAL		1
#define MAP_ANDREAS_MODE_FULL			2

#define MAP_ANDREAS_ERROR_SUCCESS		0
#define MAP_ANDREAS_ERROR_FAILURE		1
#define MAP_ANDREAS_ERROR_MEMORY		2
#define MAP_ANDREAS_ERROR_DATA_FILES	3

#define FULL_FILE		"scriptfiles/SAfull.hmap"

//----------------------------------------------------

class CMapAndreas
{
public:

	int				m_iOperatingMode;
	unsigned short	*pPointData;

	CMapAndreas();
	~CMapAndreas();

	int Init(int iMode);
	float FindZ_For2DCoord(float X, float Y);
};

//----------------------------------------------------

#endif
