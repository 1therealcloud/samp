#ifndef FILECHECKS_H
#define FILECHECKS_H

#include <windows.h>

#include <static_assert.h>

// 0x00140378
extern const DWORD g_customCrcTable[256];
// 0x000628a0
DWORD __cdecl CustomModelCrc(DWORD seed, const void* data, DWORD length);
// Native loops on FILE EOF flag, without an ferror escape.
// 0x000628e0
DWORD __cdecl CustomModelFileCrc(const char* filename);

// 0x00062b00
char* GetSHA1Result(unsigned int* digest, char* buffer);

#include "archivesha1.h"

// Three independent native digest comparisons: handling.cfg, weapon.dat,
// melee.dat. Publication increments CGame's observed DWORD at offset 0x55.
// 0x0014033c
extern DWORD g_archiveTrackedNameDigests[3][5];
// 0x00062500
void ArchivePublishNameDigest(const DWORD* digest);
// Leaves output zero on allocation/open failure; failed open leaks the32K buffer.
// 0x00062950
void ArchiveComputeFileDigest(const char* filename, DWORD* digest);
// 0x00062a60
void ArchiveComputeNameDigest(const void* data, DWORD length, DWORD* digest);

#endif // FILECHECKS_H
