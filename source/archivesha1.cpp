#include "archivesha1.h"

// 0x00063550
ArchiveNameSha1::~ArchiveNameSha1() {}

// 0x00063560
void ArchiveNameSha1::Reset()
{
    lengthLow = 0;
    lengthHigh = 0;
    blockIndex = 0;
    state[0] = 0x67452301;
    state[1] = 0xefcdab89;
    state[2] = 0x98badcfe;
    state[3] = 0x10325476;
    state[4] = 0xc3d2e1f0;
    computed = false;
    corrupted = false;
}

// 0x000635a0
DWORD ArchiveNameSha1::CircularShift(int bits, DWORD word)
{
    return ((word << bits) & 0xffffffff) | ((word & 0xffffffff) >> (32 - bits));
}

// 0x000635c0
ArchiveNameSha1::ArchiveNameSha1()
{
    Reset();
}

// 0x000635f0
void ArchiveNameSha1::ProcessBlock()
{
    const DWORD K[] = {0x5a827999, 0x6ed9eba1, 0x8f1bbcdc, 0xca62c1d6};
    int t;
    DWORD temp;
    DWORD W[80];
    DWORD A, B, C, D, E;

    for (t = 0; t < 16; t++)
    {
        W[t] = ((DWORD)block[t * 4]) << 24;
        W[t] |= ((DWORD)block[t * 4 + 1]) << 16;
        W[t] |= ((DWORD)block[t * 4 + 2]) << 8;
        W[t] |= ((DWORD)block[t * 4 + 3]);
    }
    for (t = 16; t < 80; t++)
    {
        temp = W[t - 3] ^ W[t - 8] ^ W[t - 14] ^ W[t - 16];
        W[t] = (temp << 1) | (temp >> 31);
    }

    A = state[0];
    B = state[1];
    C = state[2];
    D = state[3];
    E = state[4];

    for (t = 0; t < 20; t++)
    {
        temp = ((A << 5) | (A >> 27)) + ((B & C) | ((~B) & D)) + E + W[t] + K[0];
        temp &= 0xffffffff;
        E = D;
        D = C;
        C = ((B << 30) | (B >> 2));
        B = A;
        A = temp;
    }

    for (t = 20; t < 40; t++)
    {
        temp = ((A << 5) | (A >> 27)) + (B ^ C ^ D) + E + W[t] + K[1];
        temp &= 0xffffffff;
        E = D;
        D = C;
        C = ((B << 30) | (B >> 2));
        B = A;
        A = temp;
    }

    for (t = 40; t < 60; t++)
    {
        temp = ((A << 5) | (A >> 27)) + ((B & C) | (B & D) | (C & D)) + E + W[t] + K[2];
        temp &= 0xffffffff;
        E = D;
        D = C;
        C = ((B << 30) | (B >> 2));
        B = A;
        A = temp;
    }

    for (t = 60; t < 80; t++)
    {
        temp = ((A << 5) | (A >> 27)) + (B ^ C ^ D) + E + W[t] + K[3];
        temp &= 0xffffffff;
        E = D;
        D = C;
        C = ((B << 30) | (B >> 2));
        B = A;
        A = temp;
    }

    state[0] = (state[0] + A) & 0xffffffff;
    state[1] = (state[1] + B) & 0xffffffff;
    state[2] = (state[2] + C) & 0xffffffff;
    state[3] = (state[3] + D) & 0xffffffff;
    state[4] = (state[4] + E) & 0xffffffff;

    blockIndex = 0;
}

// 0x00063c20
void ArchiveNameSha1::Pad()
{
    if (blockIndex > 55)
    {
        block[blockIndex++] = 0x80;
        while (blockIndex < 64)
            block[blockIndex++] = 0;
        ProcessBlock();
        while (blockIndex < 56)
            block[blockIndex++] = 0;
    }
    else
    {
        block[blockIndex++] = 0x80;
        while (blockIndex < 56)
            block[blockIndex++] = 0;
    }
    block[56] = (lengthHigh >> 24) & 0xff;
    block[57] = (lengthHigh >> 16) & 0xff;
    block[58] = (lengthHigh >> 8) & 0xff;
    block[59] = lengthHigh & 0xff;
    block[60] = (lengthLow >> 24) & 0xff;
    block[61] = (lengthLow >> 16) & 0xff;
    block[62] = (lengthLow >> 8) & 0xff;
    block[63] = lengthLow & 0xff;
    ProcessBlock();
}

// 0x00063ce0
bool ArchiveNameSha1::Result(DWORD* digest)
{
    if (corrupted)
        return false;
    if (!computed)
    {
        Pad();
        computed = true;
    }
    for (int i = 0; i < 5; i++)
        digest[i] = state[i];
    return true;
}

// 0x00063d30
void ArchiveNameSha1::Input(const BYTE* data, DWORD length)
{
    if (!length)
        return;
    if (computed || corrupted)
    {
        corrupted = true;
        return;
    }
    do
    {
        --length;
        if (corrupted)
            return;
        block[blockIndex++] = *data;
        lengthLow += 8;
        if (!lengthLow)
        {
            ++lengthHigh;
            if (!lengthHigh)
                corrupted = true;
        }
        if (blockIndex == 64)
            ProcessBlock();
        ++data;
    }
    while (length);
}

// 0x00063da0
void ArchiveNameSha1::Input(const char* data, DWORD length)
{
    Input((const BYTE*)data, length);
}

// 0x00063db0
void ArchiveNameSha1::Input(BYTE value)
{
    Input(&value, 1);
}

// 0x00063dc0
void ArchiveNameSha1::Input(char value)
{
    Input((const BYTE*)&value, 1);
}

// 0x00063dd0
ArchiveNameSha1& ArchiveNameSha1::operator<<(const char* text)
{
    while (*text)
    {
        Input(*text);
        ++text;
    }
    return *this;
}

// 0x00063e00
ArchiveNameSha1& ArchiveNameSha1::operator<<(const BYTE* text)
{
    while (*text)
    {
        Input(*text);
        ++text;
    }
    return *this;
}

// 0x00063e30
ArchiveNameSha1& ArchiveNameSha1::operator<<(char value)
{
    Input((const BYTE*)&value, 1);
    return *this;
}

// 0x00063e50
ArchiveNameSha1& ArchiveNameSha1::operator<<(BYTE value)
{
    Input(&value, 1);
    return *this;
}
