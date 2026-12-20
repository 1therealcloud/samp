#ifndef PLAYERINFO_H
#define PLAYERINFO_H

#include <stddef.h>
#include <string.h>
#include <string>
#include <windows.h>

#include <static_assert.h>

#include "net/remoteplayer.h"
#pragma pack(push, 1)
class CPlayerInfo
{
public:
    // 0x0006e270
    int GetScore()
    {
        return score;
    }
    // 0x0006e280
    DWORD GetPing()
    {
        return ping;
    }
    // Native VC7 string length is at info+24; no terminator scan.
    // 0x0006e300
    DWORD GetNameLength()
    {
        return (DWORD)name.size();
    }
    // 0x000170c0
    const char* GetName()
    {
        return name.c_str();
    }
    // 0x0000e2d0
    DWORD GetNpcFlag()
    {
        return npc;
    }
    // 0x0000e2e0
    void SetScore(int value)
    {
        score = value;
    }
    // 0x0000e2f0
    void SetPing(DWORD value)
    {
        ping = value;
    }

    int score;
    DWORD npc;
    CRemotePlayer* remote;
    DWORD ping;
    std::string name;
    // 0x0001da20
    void SetName(const char* text)
    {
        name.assign(text, strlen(text));
    }
    // 0x00014060
    CPlayerInfo(const char* text, DWORD isNpc)
    {
        npc = isNpc;
        ping = 0;
        score = 0;
        name.assign(text, strlen(text));
        remote = new CRemotePlayer;
    }
    // 0x00013e10
    ~CPlayerInfo()
    {
        if (remote)
        {
            delete remote;
            remote = 0;
        }
    }
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(std::string) == 28);
STATIC_ASSERT(offsetof(CPlayerInfo, name) == 0x10);
STATIC_ASSERT(sizeof(CPlayerInfo) == 0x2c);

#endif // PLAYERINFO_H
