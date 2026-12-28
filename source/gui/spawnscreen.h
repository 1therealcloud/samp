#ifndef SPAWNSCREEN_H
#define SPAWNSCREEN_H

#include "render/fontrender.h"

#include <d3dx9.h>

#include <static_assert.h>

#pragma pack(push, 1)
class CSpawnScreen
{
public:
    // 0x00070630
    void SetSpawnText(const char* text);
    // 0x00070990
    CSpawnScreen(IDirect3DDevice9* device);
    // 0x000709d0
    ~CSpawnScreen();
    // 0x00070a30
    void Draw();
    BOOL m_bEnabled;
    char* m_szSpawnText;
    CFontRender* m_pFont;
    IDirect3DDevice9* m_pD3DDevice;
    IDirect3DTexture9* m_pTexture;
    IDirect3DStateBlock9* m_pStateBlockSaved;
    IDirect3DStateBlock9* m_pStateBlockDraw;
    ID3DXSprite* m_mySprite;
    // 0x00070940
    void DeleteDeviceObjects();
    // 0x00070690
    void RestoreDeviceObjects();
};
#pragma pack(pop)

#endif // SPAWNSCREEN_H
