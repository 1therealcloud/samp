#include "anticheat.h"

#include "game/util.h"
#include "main.h"
#include "runutil.h" // CheckDuplicateD3D9Dlls (legacy)

#include <stdlib.h>
#include <tlhelp32.h> // CheckDuplicateD3D9Dlls (legacy)

extern DWORD g_clientTimerFrequencyAttempted;
extern DWORD g_clientTimerUsePerformanceCounter;
extern __int64 g_clientTimerFrequency;
extern DWORD g_clientTimerFlags;
extern __int64 g_clientTimerPreviousCounter;
extern double g_clientTimerPreviousSeconds;
extern DWORD g_clientIntegrityFrameCounter;
extern DWORD g_clientIntegrityFrameFirst;
extern DWORD g_clientIntegrityFramePrevious;
// 0x0018dc1c
FILE* g_debugPlacementFile = 0;
// 0x0018dc20
BYTE g_nativeDebugFlag18DC20 = 0;
// 0x0018dc24
DWORD g_integrityVehicleChecksum = 0;
// 0x0018dc28
DWORD g_integrityPedChecksum = 0;
// 0x0018dc2c
DWORD g_integrityComparisons = 0;
// 0x0018dc30
DWORD g_integrityPending = 0;
// 0x0018dc34
BYTE g_integritySuppressCount = 0;
// 0x0018dc38
DWORD g_clientStartupMarker = 0;
// 0x0018dc3c
unsigned long g_clientD3D9BaseEncoded = 0; // CheckDuplicateD3D9Dlls (legacy)
// 0x0018dc40
unsigned long g_clientD3D9ImageSize = 0; // CheckDuplicateD3D9Dlls (legacy)
#if defined(MATCHING)
// 0x0018dc44
BYTE g_unused18DC44[60] = {0};
// 0x0018dc80
BYTE g_unused18DC80[60] = {0};
// 0x0018dcbc
BYTE g_unused18DCBC[60] = {0};
// 0x0018dcf8
BYTE g_unused18DCF8[60] = {0};
// 0x0018dd34
BYTE g_unused18DD34[20] = {0};
#endif

#if !defined(MATCHING)
// 0x0011a920
const double g_clientTimerUnsignedBias = 4294967296.0;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_clientTimerUnsignedBias@@3NB=__real@41f0000000000000")
static const double g_clientTimerUnsignedBias_value = 4294967296.0;
#define g_clientTimerUnsignedBias g_clientTimerUnsignedBias_value
#endif
#if !defined(MATCHING)
// 0x0011a928
extern const double g_pedParachuteOne = 1.0;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_pedParachuteOne@@3NB=__real@3ff0000000000000")
static const double g_pedParachuteOne_value = 1.0;
#define g_pedParachuteOne g_pedParachuteOne_value
#endif
#if !defined(MATCHING)
// 0x0011a930
const double g_clientTimerMillisecondScale = 0.001;
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_clientTimerMillisecondScale@@3NB=__real@3f50624dd2f1a9fc")
static const double g_clientTimerMillisecondScale_value = 0.001;
#define g_clientTimerMillisecondScale g_clientTimerMillisecondScale_value
#endif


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
    if (!g_integrityPending)
    {
        data = GameIntegrityVehicleArray();
        g_integrityVehicleChecksum = data ? GameIntegrityXor(data, 2000) : 0;
        data = GameIntegrityPedArray();
        g_integrityPedChecksum = data ? GameIntegrityXor(data, 500) : 0;
        g_integrityPending = 1;
    }
    else
    {
        data = GameIntegrityVehicleArray();
        if (data)
            vehicles = GameIntegrityXor(data, 2000);
        data = GameIntegrityPedArray();
        if (data)
            peds = GameIntegrityXor(data, 500);
        if (g_integrityVehicleChecksum)
        {
            if (g_integrityVehicleChecksum != vehicles)
            {
                ++g_clientIntegrityFailures;
                if (GameIntegrityMismatch(12, 1, 6, 12, 17, 2, 50) != 69)
                    exit(0);
            }
            if (!g_integritySuppressCount)
                ++g_integrityComparisons;
        }
        if (g_integrityPedChecksum)
        {
            if (g_integrityPedChecksum != peds)
            {
                ++g_clientIntegrityFailures;
                if (GameIntegrityMismatch(11, 1, 6, 12, 17, 2, 50) != 69)
                    exit(0);
            }
            if (!g_integritySuppressCount)
                ++g_integrityComparisons;
        }
        g_integrityPending = 0;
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
        // Native keeps this unbounded intermediate copy before its exact strcmp.
        strcpy(moduleName, entry.szModule);
        if (!strcmp(d3d9Name, moduleName))
        {
            g_clientD3D9BaseEncoded = (unsigned long)entry.modBaseAddr ^ 0xacacacac;
            g_clientD3D9ImageSize = entry.modBaseSize;
            ++matches;
        }
    }
    while (nextModule(handle, &entry));
    CloseHandle(handle);
    return matches;
}
