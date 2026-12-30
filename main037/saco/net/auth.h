#ifndef AUTH_H
#define AUTH_H

// 0x00057160
int __cdecl NetHexDigit(int value);
// 0x00057170
void __cdecl NetDigestToHex(char* output, const BYTE* digest);
// 0x000571b0
void __cdecl NetGenerateAuthKey(char* output, const char* challenge);
// 0x0005fa60
void __cdecl NetGenerateGpci(char* output, const char* seed, DWORD factor);

#endif
