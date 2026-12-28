/*

SA:MP Multiplayer Modification
Copyright 2004-2017 SA:MP Team

	file:
		playerobjects.cpp
	desc:
		Objects of one player with own ids, nothing uses it

*/

#include "main.h"
#include "playerobjects.h"

extern CNetGame *pNetGame;

//----------------------------------------------------

void CPlayerObjects::Process(float fElapsedTime)
{
	if(!pNetGame->GetPlayerPool()) return;

	DWORD i = 0;
	DWORD dwCount = m_Objects.GetCount();

	// never gets to the next one
	while(i != dwCount)
	{
		CObject *pObject = m_Objects.Get(i);
		if(pObject && pObject->Process(fElapsedTime) & 1)
		{
			pNetGame->GetFilterScripts()->OnObjectMoved(PLAYER_OBJECT_BASE_ID - i);
			if(pNetGame->GetGameMode()) pNetGame->GetGameMode()->OnObjectMoved(PLAYER_OBJECT_BASE_ID - i);
		}
	}
}

//----------------------------------------------------

BOOL CPlayerObjects::Delete(WORD wObjectID)
{
	DWORD dwIndex = PLAYER_OBJECT_BASE_ID - wObjectID;
	CObject *pObject = m_Objects.Get(dwIndex);
	if(!pObject) return FALSE;

	m_Objects.Remove(dwIndex);
	delete pObject;
	return TRUE;
}

//----------------------------------------------------

WORD CPlayerObjects::New(int iModel, VECTOR *vecPos, VECTOR *vecRot, float fDrawDistance)
{
	CObject *pObject = new CObject(iModel,vecPos,vecRot,fDrawDistance);
	DWORD dwIndex = m_Objects.Insert(pObject);
	if(!m_Objects.Get(dwIndex)) return 0xFFFF;

	pObject->SetID(PLAYER_OBJECT_BASE_ID + dwIndex);
	return PLAYER_OBJECT_BASE_ID + dwIndex;
}

//----------------------------------------------------

CPlayerObjects::~CPlayerObjects()
{
	DWORD dwCount = m_Objects.GetCount();
	for(DWORD i = 0; i != dwCount; i++)
	{
		CObject *pObject = m_Objects.Get(i);
		if(pObject) {
			m_Objects.Remove(i);
			delete pObject;
		}
	}
}

//----------------------------------------------------

CPlayerObjects::CPlayerObjects()
{
}

//----------------------------------------------------
