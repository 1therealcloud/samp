//----------------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: hooks.cpp,v 1.45 2006/05/08 17:35:55 kyeman Exp $
//
//----------------------------------------------------------

#include "../main.h"
#include "game.h"
#include "util.h"
#include "keystuff.h"
#include "aimstuff.h"

extern CNetGame* pNetGame;
extern CGame* pGame;
extern CChatWindow *pChatWindow;

extern DWORD dwGraphicsLoop; // Used for the external dll game loop.
extern DWORD dwGameLoop; // Used for the external dll game loop.

void DoCheatDataComparing();

#define NUDE void _declspec(naked) 

//-----------------------------------------------------------
// Globals which are used to avoid stack frame alteration
// inside the following hook procedures.

GTA_CONTROLSET *pGcsKeys;

DWORD	dwFarClipHookAddr=0;
DWORD	dwFarClipReturnAddr=0;

// used generically
PED_TYPE	*_pPlayer;
VEHICLE_TYPE *_pVehicle;
DWORD		TaskPtr;
int			iVehicleID;
BOOL		bUsePassenger=FALSE;
CLocalPlayer *pLocalPlayer;
CVehiclePool *pVehiclePool;
CVehicle	 *pVehicleClass;

BOOL	bIgnoreNextEntry=FALSE;
BOOL	bIgnoreNextExit=FALSE;

int opt1,opt2,opt3,opt4; // for vehicle entry/exit.
 
BYTE	byteInternalPlayer=0;
DWORD	dwCurPlayerActor=0;
BYTE	byteCurPlayer=0;
BYTE	byteSavedCameraMode;
WORD	wSavedCameraMode2;
BYTE	*pbyteCameraMode = (BYTE *)0xB6F1A8;
BYTE	*pbyteCurrentPlayer = (BYTE *)0xB7CD74;
WORD    *wCameraMode2 = (WORD*)0xB6F858;

DWORD   dwRGBARadar=0;
DWORD	dwStackFrame=0;
DWORD	dwSavedEcx=0;
DWORD	dwRetAddr=0;
int		iRadarColor1=0;
DWORD	dwSavedCheatFn=0;

float   fHealth;

BOOL	bAllowVehicleCreation=FALSE;
BOOL    bVehicleProcessControlLocal=FALSE;

DWORD	vtbl;
DWORD	call_addr;

char s[256];

DWORD dwPedDamagePed=0;
DWORD dwPedDamage1=0;
DWORD dwIgnoreDamage=0;

float fFarClip=1600.0f;
float fBakUnk;
char *vt;

DWORD dwParam1;
DWORD dwParam2;
DWORD dwParamThis;

//-----------------------------------------------------------
// x86 codes to perform our unconditional jmp for detour entries. 

BYTE GraphicsLoop_HookJmpCode[]	= {0xFF,0x25,0x2C,0xE2,0x53,0x00,0x90,0x90}; //53E22C
BYTE GameProcess_HookJmpCode[]	= {0xFF,0x25,0xD1,0xBE,0x53,0x00}; //53BED1
BYTE TaskEnterVehicleDriver_HookJmpCode[]	= {0xFF,0x25,0xBB,0x19,0x69,0x00,0x90};//0x6919BB
BYTE TaskExitVehicle_HookJmpCode[]	= {0xFF,0x25,0xBA,0xB8,0x63,0x00,0x90};//0x63B8BA
BYTE RadarTranslateColor_HookJmpCode[] = {0xFF,0x25,0x79,0x4A,0x58,0x00,0x90}; // 584A79
BYTE CheatProcessHook_JmpCode[] = {0xFF,0x25,0xAA,0x85,0x43,0x00,0x90}; // 4385AA
BYTE AddVehicleHook_HookJmpCode[] = {0xFF,0x25,0x33,0x14,0x42,0x00}; // 421433
BYTE SetFarClip_HookJmpCode[] = {0xFF,0x25,0x61,0x36,0x53,0x00,0x90,0x90,0x90}; // 533661
BYTE CGameShutdown_HookJmpCode[] = {0xFF,0x25,0xF1,0xC8,0x53,0x00,0x90}; // 53C8F1
BYTE PedDamage_HookJmpCode[] = {0xFF,0x25,0xBC,0x5A,0x4B,0x00}; // 4B5ABC
BYTE VehicleAudio_HookJmpCode[] = {0xFF,0x25,0x74,0x22,0x50,0x00,0x90,0x90,0x90,0x90}; // 502274
BYTE bytePatchRadioForPlayer[5] = {0xE8,0x9F,0x37,0xFF,0xFF};

//-----------------------------------------------------------

NUDE GraphicsLoopHook()
{
	_asm sub esp, 24
	_asm mov dwStackFrame, esp
	_asm mov edx, dwGraphicsLoop
	_asm call edx
	_asm mov esp, dwStackFrame

	_asm mov edx, 0xC97B24
	_asm mov eax, [edx]
	_asm mov edx, ADDR_RENDER2DSTUFF
	_asm add edx, 8
	_asm jmp edx
}

//-----------------------------------------------------------

NUDE GameProcessHook()
{
	_asm sub esp, 12
	_asm push ebx
	_asm push esi
	_asm push edi

	_asm mov edx, dwGameLoop
	_asm call edx

	_asm pushad
	DoCheatDataComparing();
	_asm popad

	_asm mov edx, ADDR_GAME_PROCESS
	_asm add edx, 6
	_asm jmp edx
}

//-----------------------------------------------------------
// A hook function that switches keys for
// CPlayerPed::ProcessControl(void)

NUDE CPlayerPed_ProcessControl_Hook()
{
	_asm mov dwCurPlayerActor, ecx // store the passed actor
	_asm pushad

	_pPlayer = (PED_TYPE *)dwCurPlayerActor;
	byteInternalPlayer = *pbyteCurrentPlayer; // get the current internal player number
	byteCurPlayer = FindPlayerNumFromPedPtr(dwCurPlayerActor); // get the ordinal of the passed actor

	if( dwCurPlayerActor && 
		(byteCurPlayer != 0) &&
		(byteInternalPlayer == 0) ) // not local player and local player's keys set.
	{	
		// key switching
		GameStoreLocalPlayerKeys(); // remember local player's keys
		GameSetRemotePlayerKeys(byteCurPlayer); // set remote player's keys

		// save the internal cammode, apply the context.
		byteSavedCameraMode = *pbyteCameraMode;
		*pbyteCameraMode = GameGetPlayerCameraMode(byteCurPlayer);

		// save the second internal cammode, apply the context
		wSavedCameraMode2 = *wCameraMode2;
		*wCameraMode2 = GameGetPlayerCameraMode(byteCurPlayer);
		if(*wCameraMode2 == 4) *wCameraMode2 = 0;

		// aim switching
		GameStoreLocalPlayerAim();
		GameSetRemotePlayerAim(byteCurPlayer);

		*pbyteCurrentPlayer = byteCurPlayer; // Set the internal player to the passed actor

		fHealth = _pPlayer->fHealth;
       
		// call the internal CPlayerPed:ProcessControl
		_asm popad
		_asm mov edx, 0x60EA90
		_asm call edx
		_asm pushad

		// restore the camera modes.
		*pbyteCameraMode = byteSavedCameraMode;
		*wCameraMode2 = wSavedCameraMode2;
		
		// restore the local player's keys and the internal ID.
		*pbyteCurrentPlayer = 0;
		GameSetLocalPlayerKeys();
		GameSetLocalPlayerAim();
	}
	else // it's the local player or keys have already been set.
	{

		if( pNetGame &&
			pNetGame->GetPlayerPool()->GetLocalPlayer()->IsActive() && 
			pGame->FindPlayerPed()->HasExceededWorldBoundries(
				pNetGame->m_WorldBounds[0],pNetGame->m_WorldBounds[1],
				pNetGame->m_WorldBounds[2],pNetGame->m_WorldBounds[3]) &&
			(pGame->GetActiveInterior() == 0)
			)
		{

			// Make them jump so they're effected by movespeed
			if(!IN_VEHICLE(_pPlayer) && (_pPlayer->dwStateFlags & 3)) {
				pGcsKeys = GameGetInternalKeys();
				pGcsKeys->wKeys1[14] = 0xFF;
				pGcsKeys->wKeys2[14] = 0;
			}

		}

		_asm popad
		_asm mov edx, 0x60EA90
		_asm call edx
		_asm pushad
	}
	
	_asm popad
	_asm ret
}

//-----------------------------------------------------------
// For switching the camera aim per context

NUDE TaskUseGun_Hook()
{
	//_asm mov dwStackFrame, esp
	_asm mov dwSavedEcx, ecx
	_asm mov eax, [esp+4]
	_asm mov dwCurPlayerActor, eax // store the passed actor

	byteInternalPlayer = *pbyteCurrentPlayer; // get the current internal player number
	byteCurPlayer = FindPlayerNumFromPedPtr(dwCurPlayerActor); // get the ordinal of the passed actor

	//OutputDebugString("TaskUseGun");

	if( dwCurPlayerActor && 
		(byteCurPlayer != 0) &&
		(byteInternalPlayer == 0) ) // not local player and local player's keys set.
	{	
		// key switching
		GameStoreLocalPlayerKeys(); // remember local player's keys
		GameSetRemotePlayerKeys(byteCurPlayer); // set remote player's keys

		// save the internal cammode, apply the context.
		byteSavedCameraMode = *pbyteCameraMode;
		*pbyteCameraMode = GameGetPlayerCameraMode(byteCurPlayer);

		// save the second internal cammode, apply the context
		wSavedCameraMode2 = *wCameraMode2;
		*wCameraMode2 = GameGetPlayerCameraMode(byteCurPlayer);
		if(*wCameraMode2 == 4) *wCameraMode2 = 0;

		// aim switching
		GameStoreLocalPlayerAim();
		GameSetRemotePlayerAim(byteCurPlayer);
		*pbyteCurrentPlayer = byteCurPlayer; // Set the internal player to the passed actor

		// call the internal TaskUseGun
		_asm mov ecx, dwSavedEcx
		_asm push dwCurPlayerActor
		_asm mov eax, 0x624ED0
		_asm call eax

		// restore the camera modes, internal id and local player's aim
		*pbyteCameraMode = byteSavedCameraMode;
		*wCameraMode2 = wSavedCameraMode2;

		*pbyteCurrentPlayer = 0;
		GameSetLocalPlayerAim();
		GameSetLocalPlayerKeys();
	}
	else // it's the local player or keys have already been set.
	{
		_asm mov ecx, dwSavedEcx
		_asm push dwCurPlayerActor
		_asm mov eax, 0x624ED0
		_asm call eax
	}

	_asm retn 4
}

//-----------------------------------------------------------

NUDE AllVehicles_ProcessControl_Hook()
{
	_asm mov _pVehicle, ecx
	_asm mov eax, [ecx]
	_asm mov vtbl, eax

	if(vtbl == 0x871120) { // AUTOMOBILE
		call_addr = 0x6B1880;
	}
	else if(vtbl == 0x8721A0) { // BOAT
		call_addr = 0x6F1770;
	}
	else if(vtbl == 0x871360) {	// MOTORBIKE
		call_addr = 0x6B9250;
	}
	else if(vtbl == 0x871948) { // PLANE
		call_addr = 0x6C9260;
	}
	else if(vtbl == 0x871680) { // HELI
		call_addr = 0x6C7050;
	}
	else if(vtbl == 0x871528) { // PUSHBIKE (BMX?)
		call_addr = 0x6BFA30;
	}
	else if(vtbl == 0x8717d8) { // UNKNOWN2
		call_addr = 0x6C8250;
	}
	else if(vtbl == 0x871AE8) { // UNKNOWN1
		call_addr = 0x6CDCC0;
	}
	else if(vtbl == 0x872370) { // TRAIN
		call_addr = 0x6F86A0;
	}

	byteInternalPlayer = *(BYTE *)0xB7CD74;
	
	if( (_pVehicle->pDriver) &&
		(_pVehicle->pDriver != GamePool_FindPlayerPed()) &&
		(byteInternalPlayer==0) ) // not player's car
	{	
		byteCurPlayer = FindPlayerNumFromPedPtr((DWORD)_pVehicle->pDriver);

		GameStoreLocalPlayerKeys(); // save local player keys
		GameSetRemotePlayerKeys(byteCurPlayer); // set remote player keys.
	
		// VEHICLE ENGINE AUDIO/RADIO
		*pbyteCurrentPlayer = 0;
		_pVehicle->pDriver->dwPedType = 4; // So CPed::IsPlayer returns FALSE
		
		_asm mov edx, _pVehicle
		_asm lea ecx, [edx+312]
		_asm mov edx, 0x502280 // ProcessVehicleAudio
		_asm call edx

		_pVehicle->pDriver->dwPedType = 0;
	
		*pbyteCurrentPlayer = byteCurPlayer;

		// CVehicle*::ProcessControl
		_asm mov ecx, _pVehicle
		_asm mov eax, call_addr
		_asm call eax

		*pbyteCurrentPlayer = 0;
		GameSetLocalPlayerKeys();

		_asm ret
	}
	else
	{	
		// VEHICLE ENGINE AUDIO/RADIO
		_asm mov edx, _pVehicle
		_asm lea ecx, [edx+312]
		_asm mov edx, 0x502280
		_asm call edx

		// CVehicle*::ProcessControl
		_asm mov ecx, _pVehicle
		_asm mov eax, call_addr
		_asm call eax
		_asm ret
	}
}

//-----------------------------------------------------------

VEHICLE_TYPE *_pHornVehicle;
int _iHasSetHornHookFix = 0;
BYTE _byteSavedControlFlags = 0;
DWORD _dwVehicleParams = 0;
DWORD _dwAudioClass = 0;

//-----------------------------------------------------------
// Returns FALSE if the entering should be cancelled.

BOOL NotifyEnterVehicle()
{
	if(pNetGame) {
		pVehiclePool=pNetGame->GetVehiclePool();
		iVehicleID=pVehiclePool->FindIDFromGtaPtr(_pVehicle);

		if(iVehicleID == -1) return FALSE;
		if(pVehiclePool->GetAt(iVehicleID)->m_bDoorsLocked) return FALSE;

		pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();

		if(pLocalPlayer->GetPlayerPed()->GetCurrentWeapon() == WEAPON_PARACHUTE) {
			pLocalPlayer->GetPlayerPed()->SetArmedWeapon(0);
		}

		pLocalPlayer->SendEnterVehicleNotification(iVehicleID,FALSE);
	}

	return TRUE;
}

//-----------------------------------------------------------
// Used for gaining an event as to when the player enters
// a vehicle gracefully.

NUDE TaskEnterVehicleDriver_Hook()
{
	_asm mov eax, [esp]
	_asm mov dwRetAddr, eax
	_asm mov eax, [esp+4]
	_asm mov _pVehicle, eax

	_asm pushad

	if(dwRetAddr == 0x570A20 || dwRetAddr == 0x570A99) {
		// It's coming from CPlayerInfo::Process, so do some upcalls
		if(!NotifyEnterVehicle()) {
			_asm popad
			_asm mov ebx, [ecx]
			_asm test ebx, ebx
			_asm jz no_destruct
			_asm push 1
			_asm call [ebx] ; destroy the task
no_destruct:
			_asm pop eax ; param thiscall
			_asm pop eax ; param thiscall
			_asm mov eax, 0x570A9E ; after vehicle entering
			_asm jmp eax ; bye now
		}
	}

	_asm popad

	_asm mov eax, [esp+4]
	_asm push esi
	_asm push 0
	_asm mov ebx, 0x6402F7
	_asm jmp ebx
}

//-----------------------------------------------------------

NUDE TaskExitVehicle()
{
	_asm mov ebp, esp

	_asm mov TaskPtr, ecx
	_asm mov eax, [ebp]
	_asm mov dwRetAddr, eax
	_asm mov eax, [ebp+4]
	_asm mov _pVehicle, eax

	if(!bIgnoreNextExit && (dwRetAddr == 0x5704A1 || dwRetAddr == 0x5703FC)) {
		if(pNetGame) {
			if(GamePool_FindPlayerPed()->pVehicle == (DWORD)_pVehicle) {
				pVehiclePool=pNetGame->GetVehiclePool();
				iVehicleID=pVehiclePool->FindIDFromGtaPtr((VEHICLE_TYPE *)GamePool_FindPlayerPed()->pVehicle);
				pLocalPlayer = pNetGame->GetPlayerPool()->GetLocalPlayer();
				pLocalPlayer->SendExitVehicleNotification(iVehicleID);
			}
		}
	} else {
		bIgnoreNextExit = FALSE;
	}

	_asm push 0xFFFFFFFF
	_asm push 0x841618
	_asm mov ecx, TaskPtr
	_asm mov edx, 0x63B8C0
	_asm add edx, 7
	_asm jmp edx
}

//-----------------------------------------------------------

NUDE RadarTranslateColor()
{
	_asm mov eax, [esp+4]
	_asm mov iRadarColor1, eax
	TranslateColorCodeToRGBA(iRadarColor1); // return will still be in eax.
	_asm ret
}

//-----------------------------------------------------------

NUDE CheatProcessorHook()
{
	_asm mov dwSavedCheatFn, eax
	_asm pushad

	//sprintf(s,"CheatFn: 0x%X\n",dwSavedCheatFn);
	//OutputDebugString(s);

	_asm mov edx, 0x96918C
	_asm mov byte ptr [edx], 1
	_asm popad
	//_asm mov edx, 0x43857D ;(process cheat)
	_asm mov edx, 0x438581 ;(don't process cheat)
	_asm cmp eax, 0
	_asm jmp edx
}

//-----------------------------------------------------------
// We use this to trap and exit the game

DWORD dwShutDownTick;
void QuitGame();

NUDE CGameShutdownHook()
{
	dwShutDownTick = GetTickCount() + 2000;
	QuitGame();

	while(GetTickCount() < dwShutDownTick) {
		Sleep(100);
	}

	ExitProcess(0);
}

//-----------------------------------------------------------

//-----------------------------------------------------------

void InstallMethodHook(	DWORD dwInstallAddress,
						DWORD dwHookFunction )
{
	DWORD oldProt, oldProt2;
	VirtualProtect((LPVOID)dwInstallAddress,4,PAGE_EXECUTE_READWRITE,&oldProt);
	*(PDWORD)dwInstallAddress = (DWORD)dwHookFunction;
	VirtualProtect((LPVOID)dwInstallAddress,4,oldProt,&oldProt2);
}

//-----------------------------------------------------------

void InstallHook( DWORD dwInstallAddress,
				  DWORD dwHookFunction,
				  DWORD dwHookStorage,
				  BYTE * pbyteJmpCode,
				  int iJmpCodeSize )
{
	DWORD oldProt, oldProt2;

	// Install the pointer to procaddr.
	VirtualProtect((PVOID)dwHookStorage,4,PAGE_EXECUTE_READWRITE,&oldProt);
	*(PDWORD)dwHookStorage = (DWORD)dwHookFunction;
	VirtualProtect((PVOID)dwHookStorage,4,oldProt,&oldProt2);

	// Install the Jmp code.
	VirtualProtect((PVOID)dwInstallAddress,iJmpCodeSize,PAGE_EXECUTE_READWRITE,&oldProt);		
	memcpy((PVOID)dwInstallAddress,pbyteJmpCode,iJmpCodeSize);
	VirtualProtect((PVOID)dwInstallAddress,iJmpCodeSize,oldProt,&oldProt2);	
}

//-----------------------------------------------------------

void GameInstallHooks()
{
	InstallHook(ADDR_RENDER2DSTUFF,(DWORD)GraphicsLoopHook,
		ADDR_RENDER2DSTUFF_STORAGE,GraphicsLoop_HookJmpCode,
		sizeof(GraphicsLoop_HookJmpCode));

	InstallHook(ADDR_GAME_PROCESS,(DWORD)GameProcessHook,
		ADDR_GAME_PROCESS_STORAGE,GameProcess_HookJmpCode,
		sizeof(GameProcess_HookJmpCode));

	InstallMethodHook(0x86D190,(DWORD)CPlayerPed_ProcessControl_Hook);
	InstallMethodHook(0x86D744,(DWORD)TaskUseGun_Hook);

	InstallMethodHook(0x871148,(DWORD)AllVehicles_ProcessControl_Hook); // Automobile
	InstallMethodHook(0x8721C8,(DWORD)AllVehicles_ProcessControl_Hook); // boat
	InstallMethodHook(0x871388,(DWORD)AllVehicles_ProcessControl_Hook); // motorbike1
	InstallMethodHook(0x871970,(DWORD)AllVehicles_ProcessControl_Hook); // plane
	InstallMethodHook(0x8716A8,(DWORD)AllVehicles_ProcessControl_Hook); // heli
	InstallMethodHook(0x871550,(DWORD)AllVehicles_ProcessControl_Hook); // pushbike
	InstallMethodHook(0x871800,(DWORD)AllVehicles_ProcessControl_Hook); // truck
	InstallMethodHook(0x871B10,(DWORD)AllVehicles_ProcessControl_Hook); // quad
	InstallMethodHook(0x872398,(DWORD)AllVehicles_ProcessControl_Hook); // train

	InstallHook(0x6402F0,(DWORD)TaskEnterVehicleDriver_Hook,
		0x6919BB,TaskEnterVehicleDriver_HookJmpCode,sizeof(TaskEnterVehicleDriver_HookJmpCode));

	InstallHook(0x63B8C0,(DWORD)TaskExitVehicle,
		0x63B8BA,TaskExitVehicle_HookJmpCode,sizeof(TaskExitVehicle_HookJmpCode));

	InstallHook(0x438576,(DWORD)CheatProcessorHook,
		0x4385AA,CheatProcessHook_JmpCode,sizeof(CheatProcessHook_JmpCode));

	InstallHook(0x584770,(DWORD)RadarTranslateColor,0x584A79,
		RadarTranslateColor_HookJmpCode,sizeof(RadarTranslateColor_HookJmpCode));

	InstallHook(0x53C900,(DWORD)CGameShutdownHook,0x53C8F1,
		CGameShutdown_HookJmpCode,sizeof(CGameShutdown_HookJmpCode));
}

//-----------------------------------------------------------