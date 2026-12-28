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
        return m_iPlayerScore;
    }
    // 0x0006e280
    DWORD GetPing()
    {
        return m_dwPlayerPing;
    }
    // Native VC7 string length is at info+24; no terminator scan.
    // 0x0006e300
    DWORD GetNameLength()
    {
        return (DWORD)m_strPlayerName.size();
    }
    // 0x000170c0
    const char* GetName()
    {
        return m_strPlayerName.c_str();
    }
    // 0x0000e2d0
    DWORD GetNpcFlag()
    {
        return m_bNPC;
    }
    // 0x0000e2e0
    void SetScore(int value)
    {
        m_iPlayerScore = value;
    }
    // 0x0000e2f0
    void SetPing(DWORD value)
    {
        m_dwPlayerPing = value;
    }

    int m_iPlayerScore;
    DWORD m_bNPC;
    CRemotePlayer* m_pPlayer;
    DWORD m_dwPlayerPing;
    std::string m_strPlayerName;
    // 0x0001da20
    void SetName(const char* text)
    {
        m_strPlayerName = text;
    }
    // 0x00014060
    CPlayerInfo(const char* text, DWORD isNpc)
    {
        m_bNPC = isNpc;
        m_dwPlayerPing = 0;
        m_iPlayerScore = 0;
        m_strPlayerName = text;
        m_pPlayer = new CRemotePlayer;
    }
    // 0x00013e10
    ~CPlayerInfo()
    {
        if (m_pPlayer)
        {
            delete m_pPlayer;
            m_pPlayer = 0;
        }
    }
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(std::string) == 28);
STATIC_ASSERT(offsetof(CPlayerInfo, m_strPlayerName) == 0x10);
STATIC_ASSERT(sizeof(CPlayerInfo) == 0x2c);

#endif // PLAYERINFO_H
