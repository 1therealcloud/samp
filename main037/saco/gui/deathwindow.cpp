#include "main.h"
#include "gui/deathwindow.h"

#include "gui/playertags.h"
#include "render/fontrender.h"

#include <string.h>

// 0x00069580
CDeathWindow::~CDeathWindow()
{
    if (m_pD3DFont)
    {
        m_pD3DFont->Release();
        m_pD3DFont = 0;
    }
    if (m_pWeaponFont)
    {
        m_pWeaponFont->Release();
        m_pWeaponFont = 0;
    }
    if (m_pWeaponBackgroundFont)
    {
        m_pWeaponBackgroundFont->Release();
        m_pWeaponBackgroundFont = 0;
    }
    if (m_pSprite)
    {
        m_pSprite->Release();
        m_pSprite = 0;
    }
    // the auxiliary fonts are not released
}

// 0x000695f0
void CDeathWindow::CreateAuxiliaryFonts()
{
    D3DXCreateFontA(m_pD3DDevice, 20, 0, 400, 1, FALSE, 2, 0, 0, 0, "SAMPAUX3", &m_pAuxiliaryFont);
    D3DXCreateFontA(m_pD3DDevice, 22, 0, 400, 1, FALSE, 2, 0, 0, 0, "SAMPAUX3", &m_pAuxiliaryBackgroundFont);
    m_bAuxiliaryFontsInitialized = 1;
}

// 0x00069660
void CDeathWindow::PushBack()
{
    for (size_t i = 0; i < 4 * sizeof(DEATH_WINDOW_ENTRY); ++i)
        ((BYTE*)m_DeathWindowEntries)[i] = ((BYTE*)(m_DeathWindowEntries + 1))[i];
}

// 0x00069680
void CDeathWindow::RenderText(const char* text, RECT rect, DWORD color, int format)
{
    rect.top--;
    m_pD3DFont->DrawTextA(m_pSprite, text, -1, &rect, format | 0x100, 0xff000000);
    rect.top += 2;
    m_pD3DFont->DrawTextA(m_pSprite, text, -1, &rect, format | 0x100, 0xff000000);
    rect.top--;
    rect.left--;
    m_pD3DFont->DrawTextA(m_pSprite, text, -1, &rect, format | 0x100, 0xff000000);
    rect.left += 2;
    m_pD3DFont->DrawTextA(m_pSprite, text, -1, &rect, format | 0x100, 0xff000000);
    rect.left--;
    m_pD3DFont->DrawTextA(m_pSprite, text, -1, &rect, format | 0x100, color);
}

// 0x00069780
void CDeathWindow::RenderWeaponSprite(const char* glyph, RECT rect, DWORD color)
{
    rect.top -= 5;
    m_pWeaponBackgroundFont->DrawTextA(m_pSprite, "G", -1, &rect, 0x100, 0xff000000);
    m_pWeaponBackgroundFont->DrawTextA(m_pSprite, "G", -1, &rect, 0x500, 0xff000000);
    m_pWeaponFont->DrawTextA(m_pSprite, glyph, -1, &rect, 0x105, color);
}

// 0x00069810
SIZE CDeathWindow::GetWeaponSpriteRectSize()
{
    RECT rect;
    rect.top = 0;
    rect.bottom = 100;
    rect.left = 0;
    rect.right = 100;
    if (m_pWeaponBackgroundFont)
        m_pWeaponBackgroundFont->DrawTextA(0, "G", -1, &rect, 0x504, 0xff000000);
    SIZE size;
    size.cx = rect.right - rect.left;
    size.cy = rect.bottom - rect.top;
    return size;
}

// 0x00069890
const char* CDeathWindow::SpriteIDForWeapon(BYTE weapon)
{
    switch (weapon)
    {
        case 0:
            return "%";
        case 1:
            return "B";
        case 2:
            return ">";
        case 3:
            return "(";
        case 4:
            return "C";
        case 5:
            return "?";
        case 6:
            return "&";
        case 7:
            return "\"";
        case 8:
            return "!";
        case 9:
            return "1";
        case 10:
        case 11:
        case 12:
        case 13:
            return "E";
        case 14:
            return "$";
        case 15:
            return "#";
        case 16:
            return "@";
        case 17:
            return "D";
        case 22:
            return "6";
        case 23:
            return "2";
        case 24:
            return "3";
        case 25:
            return "=";
        case 26:
            return "0";
        case 27:
            return "+";
        case 28:
            return "I";
        case 29:
            return "8";
        case 30:
            return "H";
        case 31:
            return "5";
        case 32:
            return "7";
        case 33:
            return ".";
        case 34:
            return "A";
        case 35:
            return "4";
        case 36:
            return ")";
        case 37:
            return "P";
        case 38:
            return "F";
        case 39:
            return "<";
        case 40:
            return ";";
        case 41:
            return "/";
        case 42:
            return ",";
        case 46:
            return ":";
        case 49:
            return "L";
        case 50:
            return "R";
        case 51:
            return "Q";
        case 53:
            return "J";
        case 54:
            return "K";
        case 200:
        case 201:
            return "N";
        default:
            return "J";
    }
}

// 0x00069b90
void CDeathWindow::CreateFonts()
{
    if (!m_pD3DDevice)
        return;
    RECT longest = {0, 0, 0, 0};
    if (m_pD3DFont)
    {
        m_pD3DFont->Release();
        m_pD3DFont = 0;
    }
    if (m_pWeaponFont)
    {
        m_pWeaponFont->Release();
        m_pWeaponFont = 0;
    }
    if (m_pWeaponBackgroundFont)
    {
        m_pWeaponBackgroundFont->Release();
        m_pWeaponBackgroundFont = 0;
    }
    if (m_pSprite)
    {
        m_pSprite->Release();
        m_pSprite = 0;
    }
    int height = FontGetDeathWindowHeight();
    D3DXCreateSprite(m_pD3DDevice, &m_pSprite);
    D3DXCreateFontA(m_pD3DDevice, height, 0, FontGetWeight(), 1, FALSE, 1, 0, 0, 0, FontGetFace(), &m_pD3DFont);
    if (m_pD3DFont)
        m_pD3DFont->DrawTextA(0, "LONGESTNICKNICK_NICKNICK", -1, &longest, 0x400, 0xff000000);
    m_iLongestNickLength = longest.right - longest.left;
    D3DXCreateFontA(m_pD3DDevice, height + 8, 0, 400, 1, FALSE, 2, 0, 0, 0, "GTAWEAPON3", &m_pWeaponFont);
    D3DXCreateFontA(m_pD3DDevice, height + 12, 0, 400, 1, FALSE, 2, 0, 0, 0, "GTAWEAPON3", &m_pWeaponBackgroundFont);
    m_iWeaponWidth = GetWeaponSpriteRectSize().cx;
    m_iWeaponHeight = GetWeaponSpriteRectSize().cy;
}

// 0x00069d20
void CDeathWindow::Draw()
{
    RECT rect;
    RECT nickSize;
    int verticalBase = (int)(*(int*)0xc17048 * 0.3f);
    int horizontalBase = (int)(*(int*)0xc17044 * 0.75f);
    int totalWidth = m_iWeaponWidth + m_iLongestNickLength * 2;
    if (horizontalBase + totalWidth > *(int*)0xc17044)
        horizontalBase = *(int*)0xc17044 - totalWidth;
    rect.top = verticalBase;
    rect.left = horizontalBase;
    rect.bottom = rect.top + 30;
    rect.right = rect.left + 60;
    if (m_pD3DFont && m_pWeaponFont && m_bEnabled)
    {
        m_pSprite->Begin(0x10);
        for (int i = 0; i < 5; i++)
        {
            if (strlen(m_DeathWindowEntries[i].szKiller) && strlen(m_DeathWindowEntries[i].szKillee))
            {
                m_pD3DFont->DrawTextA(0, m_DeathWindowEntries[i].szKiller, -1, &nickSize, 0x400, 0xffffffff);
                rect.left += m_iLongestNickLength - (nickSize.right - nickSize.left);
                RenderText(m_DeathWindowEntries[i].szKiller, rect, m_DeathWindowEntries[i].dwKillerColor, 0);
                rect.left = horizontalBase + m_iLongestNickLength + 3;
                rect.right = rect.left + 35;
                RenderWeaponSprite(SpriteIDForWeapon(m_DeathWindowEntries[i].byteWeaponType), rect, 0xffffffff);
                rect.left += m_iWeaponWidth;
                rect.right += m_iWeaponWidth;
                RenderText(m_DeathWindowEntries[i].szKillee, rect, m_DeathWindowEntries[i].dwKilleeColor, 0);
            }
            else if (!strlen(m_DeathWindowEntries[i].szKiller) && strlen(m_DeathWindowEntries[i].szKillee))
            {
                DWORD color = 0xffffffff;
                m_pD3DFont->DrawTextA(0, m_DeathWindowEntries[i].szKillee, -1, &nickSize, 0x400, 0xff000000);
                rect.left += m_iLongestNickLength - (nickSize.right - nickSize.left);
                RenderText(m_DeathWindowEntries[i].szKillee, rect, m_DeathWindowEntries[i].dwKilleeColor, 0);
                rect.left = horizontalBase + m_iLongestNickLength + 3;
                rect.right = rect.left + 35;
                if (m_DeathWindowEntries[i].byteWeaponType == 200)
                    color = 0xff1111aa;
                else if (m_DeathWindowEntries[i].byteWeaponType == 201)
                    color = 0xffaa1111;
                RenderWeaponSprite(SpriteIDForWeapon(m_DeathWindowEntries[i].byteWeaponType), rect, color);
            }
            rect.top += m_iWeaponHeight + 5;
            rect.bottom += m_iWeaponHeight + 5;
            rect.left = horizontalBase;
            rect.right = rect.left + 60;
        }
        m_pSprite->End();
    }
}

// 0x0006a010
void CDeathWindow::AddToDeathWindowBuffer(const char* killer, const char* victim, DWORD killerColor, DWORD victimColor, BYTE weapon)
{
    int n = 4;
    PushBack();
    m_DeathWindowEntries[n].byteWeaponType = weapon;
    m_DeathWindowEntries[n].dwKilleeColor = victimColor;
    m_DeathWindowEntries[n].dwKillerColor = killerColor;
    if (killer)
        strcpy(m_DeathWindowEntries[n].szKiller, killer);
    else
        m_DeathWindowEntries[n].szKiller[0] = 0;
    if (victim)
        strcpy(m_DeathWindowEntries[n].szKillee, victim);
    else
        m_DeathWindowEntries[n].szKillee[0] = 0;
}

// 0x0006a090
CDeathWindow::CDeathWindow(IDirect3DDevice9* device)
{
    m_pD3DFont = 0;
    m_pWeaponFont = 0;
    m_pWeaponBackgroundFont = 0;
    m_pSprite = 0;
    m_bAuxiliaryFontsInitialized = 0;
    m_pAuxiliaryFont = 0;
    m_pAuxiliaryBackgroundFont = 0;
    m_bEnabled = 1;
    this->m_pD3DDevice = device;
    CreateFonts();
    memset(m_DeathWindowEntries, 0, sizeof(m_DeathWindowEntries));
}

// 0x0006a0f0
void CDeathWindow::AddMessage(const char* killer, const char* victim, DWORD killerColor, DWORD victimColor, BYTE weapon)
{
    AddToDeathWindowBuffer(killer, victim, killerColor, victimColor, weapon);
}

