#ifndef FILECHECKS_H
#define FILECHECKS_H

#include <windows.h>

#include <static_assert.h>

// 0x00140378
extern DWORD dwCustomCrcTable[256];
// 0x000628a0
DWORD __cdecl CustomModelCrc(DWORD seed, const void* data, DWORD length);
// loops on EOF only, a read error never ends it
// 0x000628e0
DWORD __cdecl CustomModelFileCrc(const char* filename);

// 0x00062b00
char* GetSHA1Result(unsigned int* digest, char* buffer);

#include "archivesha1.h"

// handling.cfg, weapon.dat and melee.dat
// 0x0014033c
extern DWORD dwArchiveTrackedNameDigests[3][5];
// 0x00062500
void ArchivePublishNameDigest(const DWORD* digest);
// the 32K buffer leaks when the file does not open
// 0x00062950
void ArchiveComputeFileDigest(const char* filename, DWORD* digest);
// 0x00062a60
void ArchiveComputeNameDigest(const void* data, DWORD length, DWORD* digest);

#endif // FILECHECKS_H
