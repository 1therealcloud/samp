/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		playerobjects.h
	desc:
		Objects of one player with own ids, nothing uses it

*/

#ifndef SAMPSRV_PLAYEROBJECTS_H
#define SAMPSRV_PLAYEROBJECTS_H

#include "../saco/game/modelarray.h"

// the ids are above the ones of the object pool
#define PLAYER_OBJECT_BASE_ID	50000

//----------------------------------------------------

class CPlayerObjects
{
public:

	CModelArray<CObject *> m_Objects;

	CPlayerObjects();
	~CPlayerObjects();

	WORD New(int iModel, VECTOR *vecPos, VECTOR *vecRot, float fDrawDistance);
	BOOL Delete(WORD wObjectID);
	void Process(float fElapsedTime);
};

//----------------------------------------------------

#endif
