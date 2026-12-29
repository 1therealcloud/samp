// link.exe 7.10 folds identical functions (icf) and keeps a copy that depends on its unstable sort
// of all the functions in the program, the unused ones too. the pads bring the choice of the original back

#ifndef SAMPSRV_LINKPAD_H
#define SAMPSRV_LINKPAD_H

extern class CNetGame *pNetGame;
extern class CConsole *pConsole;
extern class CPlugins *pPlugins;

#define PAD3(f,n) int linkpad_##f##n() { return 0; }
#define PAD6(f,n) int linkpad_##f##n() { return (int)pNetGame; }
#define PAD50(f,n) int linkpad_##f##n(int a) { pNetGame = (CNetGame*)(a^0x12345); a += 0x23456; a ^= 0x24567; a += 0x25678; \
	a ^= 0x26789; a += 0x27900; pConsole = (CConsole*)a; return a+1; }
#define PAD14(f,n) int linkpad_##f##n(int a) { return (a^0x12345)*3+7; }
#define PAD65(f,n) int linkpad_##f##n(int a) { pNetGame = (CNetGame*)(a^0x12345); a += 0x23456; pConsole = (CConsole*)a; a ^= 0x24567; a += 0x25678; \
	a ^= 0x26789; a += 0x27900; a ^= 0x28900; a += 0x29900; pPlugins = (CPlugins*)a; return a+1; }

#endif
