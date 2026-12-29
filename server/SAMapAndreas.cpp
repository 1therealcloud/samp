/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		SAMapAndreas.cpp
	desc:
		Ground height from the MapAndreas data, nothing uses it

*/

#include "main.h"
#include "SAMapAndreas.h"

#ifdef _WIN32
#include "linkpad.h"
PAD6(samapandreas,0)
PAD50(samapandreas,1)
PAD50(samapandreas,2)
#endif

//----------------------------------------------------

CMapAndreas::CMapAndreas()
{
	m_iOperatingMode = MAP_ANDREAS_MODE_NONE;
	pPointData = NULL;
}

//----------------------------------------------------

CMapAndreas::~CMapAndreas()
{
	m_iOperatingMode = MAP_ANDREAS_MODE_NONE;
	if(pPointData) free(pPointData);
	pPointData = NULL;
}

//----------------------------------------------------

int CMapAndreas::Init(int iMode)
{
	if(m_iOperatingMode != MAP_ANDREAS_MODE_NONE) return MAP_ANDREAS_ERROR_SUCCESS;

	if(iMode == MAP_ANDREAS_MODE_FULL)
	{
		FILE *fileData;
		int iDataCounter;

		pPointData = (unsigned short *)calloc((6000*6000),sizeof(unsigned short));
		if(pPointData == NULL) return MAP_ANDREAS_ERROR_MEMORY;

		fileData = fopen(FULL_FILE,"rb");
		if(fileData == NULL) return MAP_ANDREAS_ERROR_DATA_FILES;

		for(iDataCounter = 0; iDataCounter < (6000*6000); iDataCounter++) {
			fread(&pPointData[iDataCounter],1,sizeof(unsigned short),fileData);
		}

		fclose(fileData);
		m_iOperatingMode = MAP_ANDREAS_MODE_FULL;
		return MAP_ANDREAS_ERROR_SUCCESS;
	}

	return MAP_ANDREAS_ERROR_FAILURE;
}

//----------------------------------------------------

float CMapAndreas::FindZ_For2DCoord(float X, float Y)
{
	if(X < -3000.0f || X > 3000.0f || Y > 3000.0f || Y < -3000.0f) return 0.0f;

	// row and column on the 6000x6000 grid
	int iGridX = ((int)X) + 3000;
	int iGridY = (((int)Y) - 3000) * -1;
	int iDataPos;

	if(m_iOperatingMode == MAP_ANDREAS_MODE_FULL)
	{
		iDataPos = (iGridY * 6000) + iGridX;
		return (float)pPointData[iDataPos] / 100.0f;
	}
	return 0.0f;
}

//----------------------------------------------------
