#ifndef ANTICHEAT_H
#define ANTICHEAT_H

#include <windows.h>
// 0x0018dc24
extern DWORD dwIntegrityVehicleChecksum;
// 0x0018dc28
extern DWORD dwIntegrityPedChecksum;
// 0x0018dc2c
extern DWORD dwIntegrityComparisons;
// 0x0018dc30
extern DWORD dwIntegrityPending;
// 0x0018dc34
extern BYTE byteIntegritySuppressCount;
// 0x0009d690
DWORD* GameIntegrityVehicleArray();
// 0x0009d6b0
DWORD* GameIntegrityPedArray();
// 0x0009d6d0
DWORD GameIntegrityXor(const DWORD* data, DWORD count);
// 0x000c5c10
DWORD __stdcall GameIntegrityMismatch(DWORD code, DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f);
// 0x0009d6f0
void GameDeviceIntegrityCycle();
// 0x000c5b00
double __cdecl ClientGetFrameElapsed();
// 0x000c5d90
DWORD __cdecl ClientIntegrityFrame(BYTE check);
// 0x0015548c
extern DWORD dwIntegrityFrameMarker;
// 0x002aca78
extern DWORD dwIntegrityFramePrevious;
// 0x002aca7c
extern DWORD dwIntegrityFrameFirst;
// 0x002aca80
extern DWORD dwIntegrityFrameCounter;

#endif // ANTICHEAT_H
