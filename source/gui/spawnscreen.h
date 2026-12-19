#ifndef SPAWNSCREEN_H
#define SPAWNSCREEN_H

#include "render/fontrender.h"

#include <d3dx9.h>

#include <static_assert.h>

struct CVector;
#pragma pack(push, 1)
class CSpawnScreen
{
public:
    // 0x00070630
    void SetText(const char* text);
    // 0x00070990
    CSpawnScreen(IDirect3DDevice9* device);
    // 0x000709d0
    ~CSpawnScreen();
    // 0x00070a30
    void Draw();
    BOOL enabled;
    char* text;
    CFonts* fonts;
    IDirect3DDevice9* device;
    IDirect3DTexture9* texture;
    IDirect3DStateBlock9* states[2];
    DWORD unknown1c;
    // 0x00070940
    void OnLostDevice();
    // 0x00070690
    void OnResetDevice();
};
#pragma pack(pop)
// 0x0011c74c
extern const char g_spawnVersionText[];

#endif // SPAWNSCREEN_H
