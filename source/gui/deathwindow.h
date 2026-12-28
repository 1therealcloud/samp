#ifndef DEATHWINDOW_H
#define DEATHWINDOW_H

#include <d3dx9.h>

#include <stddef.h>

#include <static_assert.h>

#pragma pack(push, 1)
struct DEATH_WINDOW_ENTRY
{
    char szKiller[25], szKillee[25];
    DWORD dwKillerColor, dwKilleeColor;
    BYTE byteWeaponType;
};
class CDeathWindow
{
public:
    // Raw initialization DWORD, without normalization.
    // 0x0006c720
    BOOL AreAuxiliaryFontsInitialized()
    {
        return m_bAuxiliaryFontsInitialized;
    }
    // 0x00069580
    ~CDeathWindow();
    // 0x000695f0
    void CreateAuxiliaryFonts();
    BOOL m_bEnabled;
    DEATH_WINDOW_ENTRY m_DeathWindowEntries[5];
    int m_iLongestNickLength, m_iWeaponWidth, m_iWeaponHeight;
    ID3DXFont *m_pD3DFont, *m_pWeaponFont, *m_pWeaponBackgroundFont;
    ID3DXSprite* m_pSprite;
    IDirect3DDevice9* m_pD3DDevice;
    BOOL m_bAuxiliaryFontsInitialized;
    ID3DXFont *m_pAuxiliaryFont, *m_pAuxiliaryBackgroundFont;
    // 0x00060d70
    void ToggleEnabled()
    {
        m_bEnabled = !m_bEnabled;
    }
    // 0x00069660
    void PushBack();
    // 0x00069680
    void RenderText(const char* text, RECT rect, DWORD color, int format);
    // 0x00069780
    void RenderWeaponSprite(const char* glyph, RECT rect, DWORD color);
    // Native returns the caller-provided output pointer in EAX.
    // 0x00069810
    SIZE GetWeaponSpriteRectSize();
    // 0x00069890
    const char* SpriteIDForWeapon(BYTE weapon);
    // 0x0006a010
    void AddToDeathWindowBuffer(const char* killer, const char* victim, DWORD killerColor, DWORD victimColor, BYTE weapon);
    // 0x0006a0f0
    void AddMessage(const char* killer, const char* victim, DWORD killerColor, DWORD victimColor, BYTE weapon);
    // 0x0006a090
    CDeathWindow(IDirect3DDevice9* device);
    // 0x00069b90
    void CreateFonts();
    // 0x00069d20
    void Draw();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(DEATH_WINDOW_ENTRY) == 59);
STATIC_ASSERT(sizeof(CDeathWindow) == 0x157);
STATIC_ASSERT(offsetof(CDeathWindow, m_pD3DFont) == 0x137);

#endif // DEATHWINDOW_H
