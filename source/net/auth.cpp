#include "main.h"
#include "net/auth.h"

#include "archive/ArchiveFS.h"
#include "filechecks.h"
#include "game/camera.h"
#include "game/playerped.h"
#include "game/util.h"
#include "net/netgame.h"

// ttmath asserts are compiled in: the original throws RuntimeError with ttmath's own line numbers
#define TTMATH_DEBUG
#include <ttmath.h>

#include <string.h>

// 0x00057160
int __cdecl NetHexDigit(int value)
{
    value += 0x30;
    if (value > 0x39)
        value += 7;
    return value;
}

// 0x00057170
void __cdecl NetDigestToHex(char* output, const BYTE* digest)
{
    int offset = 0;
    while (offset < 40)
    {
        output[offset++] = (char)NetHexDigit(*digest >> 4);
        output[offset++] = (char)NetHexDigit(*digest & 15);
        digest++;
    }
    output[offset] = 0;
}

// 0x0005fa60
void __cdecl NetGenerateGpci(char* output, const char* seed, DWORD factor)
{
    ArchiveNameSha1 sha;
    DWORD digest[5];
    memset(digest, 0, sizeof(digest));
    sha.Input((const BYTE*)seed, (DWORD)strlen(seed));
    sha.Result(digest);
    BYTE transformed[20];
    memcpy(transformed, digest, 20);
    for (int i = 0; i != 20; ++i)
    {
        BYTE value = transformed[i], a = value & 3, b = (value >> 2) & 3, c = (value >> 4) & 3, d = value >> 6;
        BYTE low = a > b ? (BYTE)((a << 2) | b) : (BYTE)((b << 2) | a);
        BYTE high = c > d ? (BYTE)((c << 2) | d) : (BYTE)((d << 2) | c);
        transformed[i] = (BYTE)((high << 4) | low);
    }
    if (!g_pNetGame)
        --factor;
    char hex[41];
    NetDigestToHex(hex, transformed);
    ttmath::UInt<100> value;
    value.FromString(hex, 16, 0, 0);
    value.MulInt(factor);
    strcpy(output, value.ToString(16).c_str());
}

// 0x000571b0
void __cdecl NetGenerateAuthKey(char* output, const char* challenge)
{
    ArchiveNameSha1 sha;
    if (!g_pGame)
        return;
    if (!GameFindLocalPed())
        return;
    g_pGame->GetCamera()->SetPosition(1093.0f, -2036.0f, 90.0f, 0.0f, 0.0f, 0.0f);
    g_pGame->GetCamera()->LookAtPoint(384.0f, -1557.0f, 20.0f, 2);
    DWORD digest[5];
    memset(digest, 0, sizeof(digest));
    sha.Input((const BYTE*)challenge, (DWORD)strlen(challenge));
    sha.Result(digest);
    BYTE result[20];
    memcpy(result, digest, 20);
    g_pGame->GetPlayerPed()->GetDistanceToCamera();
    DWORD index = g_pArchive->GetFileIndex((DWORD)0xbaddea6b);
    if (index != 0xffffffff)
    {
        BYTE* data = g_pArchive->GetFileData(index);
        int i = 0;
        for (; i != 5; i++)
            for (int j = 0; j != 100; j++)
                result[i] = data[j] ^ result[i] ^ 0x2f;
        for (; i != 10; i++)
            for (int j = 0; j != 100; j++)
                result[i] = data[j] ^ result[i] ^ 0x45;
        for (; i != 15; i++)
            for (int j = 0; j != 100; j++)
                result[i] = data[j] ^ result[i] ^ 0x6f;
        for (; i != 20; i++)
            for (int j = 0; j != 100; j++)
                result[i] = data[j] ^ result[i] ^ 0xdb;
        // GTA SA virtual address: 0x004d3aa0; native changes protection and leaves it changed.
        UnFuck((void*)0x4d3aa0, 20);
#if defined(MATCHING)
        BYTE code[40];
#else
        BYTE code[20];
#endif
        memcpy(code, (const void*)0x4d3aa0, 20);
        for (i = 0; i != 20; i++)
            result[i] ^= code[i];
    }
    NetDigestToHex(output, result);
}
