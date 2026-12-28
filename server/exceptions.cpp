//----------------------------------------------------
//
// SA:MP Multiplayer Modification For GTA:SA
// Copyright 2004-2005 SA:MP team
//
// Version: $Id: exceptions.cpp,v 1.11 2006/05/08 17:35:55 kyeman Exp $
//
//----------------------------------------------------

#ifdef WIN32

#include "main.h"
#include "runutil.h"
#include <Tlhelp32.h>

PCONTEXT pContextRecord;	// 0x4f72f4
HANDLE	 hInstance;
CHAR	 szErrorString[16384];	// 0x4f72f8

//----------------------------------------------------

// 0x467d00
void DumpLoadedModules(char * szOutput)
{
	char s[16384];
	MODULEENTRY32 me32;

	HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,GetCurrentProcessId());

	strcpy(szOutput,"\r\nLoaded Modules:\r\n");

	if(hSnapshot == INVALID_HANDLE_VALUE) {
		strcat(szOutput,"-FailedCreate-\r\n");
		return;
	}

	me32.dwSize = sizeof(MODULEENTRY32);

	if(!Module32First(hSnapshot,&me32)) {
		strcat(szOutput,"-FailedFirst-");
		CloseHandle(hSnapshot);
		return;
	}

	do {
		if(me32.szModule[0] != 'f' && me32.szModule[1] != 'l' && me32.szModule[2] != 'a') {
			sprintf(s,"%s\tA: 0x%08X - 0x%08X\t(%s)\r\n",me32.szModule,me32.modBaseAddr,
				me32.modBaseAddr + me32.modBaseSize,me32.szExePath);
			strcat(szOutput,s);
		}
	} while(Module32Next(hSnapshot,&me32));

	CloseHandle(hSnapshot);
}

//----------------------------------------------------

// 0x467e90
void GetModuleNameFromAddress(DWORD dwAddress, char * szOutput)
{
	MODULEENTRY32 me32;

	if(!szOutput) return;
	sprintf(szOutput,"(Unknown)");

	HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,GetCurrentProcessId());
	if(hSnapshot == INVALID_HANDLE_VALUE) return;

	me32.dwSize = sizeof(MODULEENTRY32);

	if(!Module32First(hSnapshot,&me32)) {
		CloseHandle(hSnapshot);
		return;
	}

	do {
		if(dwAddress >= (DWORD)me32.modBaseAddr &&
			dwAddress <= (DWORD)me32.modBaseAddr + me32.modBaseSize)
		{
			sprintf(szOutput,"(%s)",me32.szModule);
			CloseHandle(hSnapshot);
			return;
		}
	} while(Module32Next(hSnapshot,&me32));

	CloseHandle(hSnapshot);
}

//----------------------------------------------------

// 0x467f60
void DumpMemory(const BYTE *pData, int iCount, char * szOutput, BOOL bDwords)
{
	char s[16384];

	if(bDwords) {
		for(int i=0;i<iCount;i+=16) {
			const DWORD *pdw = (const DWORD *)(pData + i);
			sprintf(s,"+%04X: 0x%08X   0x%08X   0x%08X   0x%08X\r\n",i,pdw[0],pdw[1],pdw[2],pdw[3]);
			strcat(szOutput,s);
		}
	} else {
		for(int i=0;i<iCount;i+=16) {
			const BYTE *p = pData + i;
			sprintf(s,"+%04X: %02X %02X %02X %02X   %02X %02X %02X %02X   %02X %02X %02X %02X   %02X %02X %02X %02X\r\n",
				i,p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],
				p[8],p[9],p[10],p[11],p[12],p[13],p[14],p[15]);
			strcat(szOutput,s);
		}
	}
}

//----------------------------------------------------

// 0x4680f0
void DumpCrashInfo(char * szFileName)
{
	char szModuleName[MAX_PATH+1];

	FILE *f = fopen(szFileName,"a");
	if(!f) return; // nothing we can do

	fputs("\r\n--------------------------\r\n",f);

	GetModuleNameFromAddress(pContextRecord->Eip,szModuleName);

	sprintf(szErrorString,
		"SA-MP Server: %s\r\n\r\n"
		"Exception At Address: 0x%08X Module: %s\r\n\r\n"
		"Registers:\r\n"
		"EAX: 0x%08X\tEBX: 0x%08X\tECX: 0x%08X\tEDX: 0x%08X\r\n"
		"ESI: 0x%08X\tEDI: 0x%08X\tEBP: 0x%08X\tESP: 0x%08X\r\n"
		"EFLAGS: 0x%08X\r\n\r\nStack:\r\n",
		SAMP_VERSION,
		pContextRecord->Eip,
		szModuleName,
		pContextRecord->Eax,
		pContextRecord->Ebx,
		pContextRecord->Ecx,
		pContextRecord->Edx,
		pContextRecord->Esi,
		pContextRecord->Edi,
		pContextRecord->Ebp,
		pContextRecord->Esp,
		pContextRecord->EFlags);

	DumpMemory((const BYTE *)pContextRecord->Esp,320,szErrorString,TRUE);
	fputs(szErrorString,f);

	fputs("\r\n--------------------------\r\n",f);

	DumpLoadedModules(szErrorString);
	fputs(szErrorString,f);

	fclose(f);
}

//----------------------------------------------------

// 0x468200
LONG WINAPI exc_handler(_EXCEPTION_POINTERS* exc_inf)
{
	pContextRecord = exc_inf->ContextRecord;

	DumpCrashInfo("crashinfo.txt");

	return EXCEPTION_EXECUTE_HANDLER;
}

//----------------------------------------------------

#endif
