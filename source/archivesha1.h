#ifndef ARCHIVESHA1_H
#define ARCHIVESHA1_H

#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
// Compiled-reference match: Paul E. Jones SHA-1 family; exact release unknown.
// Distinct from RakNet's CSHA1. Native output consists of five host-order
// DWORDs; this is not a 20-byte big-endian SHA-1 serialization.
class ArchiveNameSha1
{
public:
    DWORD state[5], lengthLow, lengthHigh;
    BYTE block[64];
    int blockIndex;
    bool computed, corrupted;
    // 0x000635c0
    ArchiveNameSha1();
    // 0x00063550
    virtual ~ArchiveNameSha1();
    // 0x00063560
    void Reset();
    // 0x00063d30
    void Input(const BYTE* data, DWORD length);
    // 0x00063da0
    void Input(const char* data, DWORD length);
    // 0x00063db0
    void Input(BYTE value);
    // 0x00063dc0
    void Input(char value);
    // String forms stop before NUL; single-byte forms also consume zero.
    // 0x00063dd0
    ArchiveNameSha1& operator<<(const char* text);
    // 0x00063e00
    ArchiveNameSha1& operator<<(const BYTE* text);
    // 0x00063e30
    ArchiveNameSha1& operator<<(char value);
    // 0x00063e50
    ArchiveNameSha1& operator<<(BYTE value);
    // 0x000635a0
    DWORD CircularShift(int bits, DWORD word);
    // 0x00063ce0
    bool Result(DWORD* digest);
    // 0x00063c20
    void Pad();
    // 0x000635f0
    void ProcessBlock();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(ArchiveNameSha1) == 102);

#endif // ARCHIVESHA1_H
