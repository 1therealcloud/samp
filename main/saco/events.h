#ifndef EVENTS_H
#define EVENTS_H

#include <windows.h>
// 0x00156988
extern DWORD dwParams[4];
// 0x00001aa0
void ProcessIncommingEvent(WORD player, DWORD eventType, WORD vehicle, DWORD dwParam2, DWORD dwParam3);
// 0x00001d10
void ProcessOutgoingEvent(DWORD vehicleHandle, DWORD dwParam2, DWORD dwParam3, DWORD eventType);
// esi is the script thread, jumps back into the game at 0x47bf2b
// 0x000020c0
void SetEventCustomOpcode();
#endif

#ifndef SAMP_RECOVERED_DRIVER_OPCODE_H
#define SAMP_RECOVERED_DRIVER_OPCODE_H
#include "game/playerped.h"
// 0x00156980
extern CPlayerPed* pDriverPed;
// 0x00156998
extern BOOL IsDriving;
// 0x0015699c
extern void* ScmInst;

#endif // EVENTS_H
