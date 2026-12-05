#ifndef PLAYERINFO_H
#define PLAYERINFO_H

#include <stddef.h>
#include <string>

class CRemotePlayer;
class CPlayerInfo
{
public:
    int score;
    DWORD npc;
    CRemotePlayer* remote;
    DWORD ping;
    std::string name;
#ifndef _DEBUG
    BYTE namePadding[4]; // Preserve the native record size.
#endif

    CPlayerInfo(const char* name, DWORD npc);

    ~CPlayerInfo();
};
#ifdef _DEBUG
static_assert(sizeof(std::string) == 28);
#else
static_assert(sizeof(std::string) == 24);
#endif
static_assert(offsetof(CPlayerInfo, name) == 0x10);
static_assert(sizeof(CPlayerInfo) == 0x2c);

#endif // PLAYERINFO_H
