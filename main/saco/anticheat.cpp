#include "anticheat.h"

#include "game/util.h"
#include "main.h"
#include "runutil.h" // CheckDuplicateD3D9Dlls (legacy)

#include <stdlib.h>
#include <tlhelp32.h> // CheckDuplicateD3D9Dlls (legacy)

extern DWORD dwIntegrityFrameCounter;
extern DWORD dwIntegrityFrameFirst;
extern DWORD dwIntegrityFramePrevious;
// 0x0018dc1c
FILE* pDebugPlacementFile = 0;
// 0x0018dc20
BYTE byteUnusedDebugFlag = 0;
// 0x0018dc24
DWORD dwIntegrityVehicleChecksum = 0;
// 0x0018dc28
DWORD dwIntegrityPedChecksum = 0;
// 0x0018dc2c
DWORD dwIntegrityComparisons = 0;
// 0x0018dc30
DWORD dwIntegrityPending = 0;
// 0x0018dc34
BYTE byteIntegritySuppressCount = 0;
// 0x0018dc38
DWORD dwStartupMarker = 0;
// 0x0018dc3c
unsigned long dwD3D9DllBaseAddr = 0; // CheckDuplicateD3D9Dlls (legacy)
// 0x0018dc40
unsigned long dwD3D9DllSize = 0; // CheckDuplicateD3D9Dlls (legacy)

// 0x0009d690
DWORD* GameIntegrityVehicleArray()
{
    DWORD* result;
    // clang-format off
    __asm {
        mov eax, 0xb74494
        mov edx, [eax]
        mov eax, [edx]
        mov result, eax
    }
    // clang-format on
    return result;
}

// 0x0009d6b0
DWORD* GameIntegrityPedArray()
{
    DWORD* result;
    // clang-format off
    __asm {
        mov eax, 0xb74490
        mov edx, [eax]
        mov eax, [edx]
        mov result, eax
    }
    // clang-format on
    return result;
}

// 0x0009d6d0
DWORD GameIntegrityXor(const DWORD* data, DWORD count)
{
    DWORD value = 0;
    for (DWORD i = 0; i != count; ++i)
        value ^= data[i];
    return value;
}

// 0x0009d6f0
void GameDeviceIntegrityCycle()
{
    DWORD vehicles = 0, peds = 0;
    DWORD* data;
    if (!dwIntegrityPending)
    {
        data = GameIntegrityVehicleArray();
        dwIntegrityVehicleChecksum = data ? GameIntegrityXor(data, 2000) : 0;
        data = GameIntegrityPedArray();
        dwIntegrityPedChecksum = data ? GameIntegrityXor(data, 500) : 0;
        dwIntegrityPending = 1;
    }
    else
    {
        data = GameIntegrityVehicleArray();
        if (data)
            vehicles = GameIntegrityXor(data, 2000);
        data = GameIntegrityPedArray();
        if (data)
            peds = GameIntegrityXor(data, 500);
        if (dwIntegrityVehicleChecksum)
        {
            if (dwIntegrityVehicleChecksum != vehicles)
            {
                ++dwIntegrityFailures;
                if (GameIntegrityMismatch(12, 1, 6, 12, 17, 2, 50) != 69)
                    exit(0);
            }
            if (!byteIntegritySuppressCount)
                ++dwIntegrityComparisons;
        }
        if (dwIntegrityPedChecksum)
        {
            if (dwIntegrityPedChecksum != peds)
            {
                ++dwIntegrityFailures;
                if (GameIntegrityMismatch(11, 1, 6, 12, 17, 2, 50) != 69)
                    exit(0);
            }
            if (!byteIntegritySuppressCount)
                ++dwIntegrityComparisons;
        }
        dwIntegrityPending = 0;
    }
}

// 0x0009d840
void K_EncodeString(char* szInput, char* szOutput)
{
    char b;

    while (*szInput)
    {
        b = *szInput;
        // clang-format off
		_asm mov bl, b
		_asm ror bl, 3
		_asm mov b, bl
                // clang-format on
                *szOutput = b;
        szInput++;
        szOutput++;
    }
    *szOutput = 0;
}

// 0x0009d880
char* K_DecodeString(unsigned char* szInput)
{
    char b;
    char* st = (char*)szInput;

    while (*szInput)
    {
        b = *szInput;
        // clang-format off
		_asm mov bl, b
		_asm rol bl, 3
		_asm mov b, bl
                // clang-format on
                *szInput = b;
        szInput++;
    }

    return st;
}

// 0x0009d8c0
unsigned long CheckDuplicateD3D9Dlls() // legacy
{
    unsigned long matches = 0;
    char moduleName[MAX_PATH + 1];
    unsigned char d3d9[] = {0x8c, 0x66, 0x8c, 0x27, 0xc5, 0x8c, 0x8d, 0x8d, 0x0};
    char* d3d9Name = K_DecodeString(d3d9);
    unsigned char kernel[] = {0x6d, 0xac, 0x4e, 0xcd, 0xac, 0x8d, 0x66, 0x46, 0xc5, 0x8c, 0x8d, 0x8d, 0x0};
    char* kernelName = K_DecodeString(kernel);
    unsigned char snapshot[] = {0x68, 0x4e, 0xac, 0x2c, 0x8e, 0xac, 0x8a, 0xed, 0xed, 0x8d, 0xd, 0xac, 0x8d, 0xe, 0x66, 0x46, 0x6a, 0xcd, 0x2c, 0xe, 0x6e, 0xd, 0xed, 0x8e, 0x0};
    unsigned char first[] = {0xa9, 0xed, 0x8c, 0xae, 0x8d, 0xac, 0x66, 0x46, 0xc8, 0x2d, 0x4e, 0x6e, 0x8e, 0x0};
    unsigned char next[] = {0xa9, 0xed, 0x8c, 0xae, 0x8d, 0xac, 0x66, 0x46, 0xc9, 0xac, 0xf, 0x8e, 0x0};
    HMODULE kernelModule = GetModuleHandleA(kernelName);
    char* snapshotName = K_DecodeString(snapshot);
    typedef HANDLE(WINAPI * SnapshotFunction)(DWORD, DWORD);
    typedef BOOL(WINAPI * ModuleFunction)(HANDLE, LPMODULEENTRY32);
    SnapshotFunction createSnapshot = (SnapshotFunction)GetProcAddress(kernelModule, snapshotName);
    ModuleFunction firstModule = (ModuleFunction)GetProcAddress(kernelModule, K_DecodeString(first));
    ModuleFunction nextModule = (ModuleFunction)GetProcAddress(kernelModule, K_DecodeString(next));
    HANDLE handle = createSnapshot(8, GetCurrentProcessId());
    if (handle == INVALID_HANDLE_VALUE)
        return 0;
    MODULEENTRY32 entry;
    entry.dwSize = sizeof(MODULEENTRY32);
    if (!firstModule(handle, &entry))
    {
        CloseHandle(handle);
        return 0;
    }
    do
    {
        strcpy(moduleName, entry.szModule);
        if (!strcmp(d3d9Name, moduleName))
        {
            dwD3D9DllBaseAddr = (unsigned long)entry.modBaseAddr ^ 0xacacacac;
            dwD3D9DllSize = entry.modBaseSize;
            ++matches;
        }
    }
    while (nextModule(handle, &entry));
    CloseHandle(handle);
    return matches;
}
