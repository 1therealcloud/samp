#ifndef GANGZONEPOOL_H
#define GANGZONEPOOL_H

#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
struct GANG_ZONE
{
    float fPos[4];
    DWORD dwColor, dwAltColor;
};
class CGangZonePool
{
    GANG_ZONE* m_pGangZone[1024];
    DWORD m_bSlotState[1024];

public:
    // 0x00002150
    CGangZonePool();
    // 0x00002180
    ~CGangZonePool();
    // 0x000021b0
    void New(WORD id, float minX, float minY, float maxX, float maxY, DWORD color);
    // 0x00002230
    void Flash(WORD id, DWORD color);
    // 0x00002250
    void StopFlash(WORD id);
    // 0x00002270
    void Delete(WORD id);
    // 0x000022a0
    void Draw();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(GANG_ZONE) == 24);
STATIC_ASSERT(sizeof(CGangZonePool) == 0x2000);
// 0x001569a0
extern BYTE byteGangZoneFlashPhase;
// 0x001569a4
extern DWORD dwGangZoneFlashTick;

#endif // GANGZONEPOOL_H
