#ifndef CHATWINDOW_H
#define CHATWINDOW_H

// Native x86 layout. Names come from references; offsets are checked below.
#include <d3dx9.h>

#include <stddef.h>
#include <windows.h>

class CDXUTDialog;
class CDXUTEditBox;
class CDXUTScrollBar;
#include "render/fontrender.h"

#include <static_assert.h>

#pragma pack(push, 1)
class CChatWindow
{
public:
    // 0x00068e00
    LONG GetChatWindowBottom()
    {
        return m_nWindowBottom;
    }
    // Stores the raw timestamp byte and always requests redraw.
    // 0x00067f20
    void SetTimestamps(BYTE enabled)
    {
        *(BYTE*)&m_bTimestamps = enabled;
        m_bRedraw = TRUE;
    }
    // 0x00067f40
    BYTE GetTimestamps()
    {
        return m_bTimestamps;
    }
    enum EntryType
    {
        ENTRY_TYPE_NONE = 0,
        ENTRY_TYPE_CHAT = 2,
        ENTRY_TYPE_INFO = 4,
        ENTRY_TYPE_DEBUG = 8
    };
    enum DisplayMode
    {
        DISPLAY_MODE_OFF = 0,
        DISPLAY_MODE_NOSHADOW = 1,
        DISPLAY_MODE_NORMAL = 2
    };
    enum
    {
        MAX_MESSAGES = 100,
        MAX_LINE_LENGTH = 72,
        MAX_MESSAGE_LENGTH = 144
    };
    struct CHAT_WINDOW_ENTRY
    {
        long timestamp;
        char prefix[28];
        char text[144];
        char unused[64];
        int type;
        D3DCOLOR textColor, prefixColor;
    };
    unsigned int m_nPageSize;
    char* m_szLastMessage;
    int m_nMode;
    bool m_bTimestamps;
    BOOL m_bDoesLogExist;
    char m_szLogPath[261];
    CDXUTDialog* m_pGameUi;
    CDXUTEditBox* m_pEditbox;
    CDXUTScrollBar* m_pScrollbar;
    D3DCOLOR m_textColor, m_infoColor, m_debugColor;
    long m_nWindowBottom;
    CHAT_WINDOW_ENTRY m_entry[MAX_MESSAGES];
    CFontRender* m_pFontRenderer;
    ID3DXSprite *m_pTextSprite, *m_pSprite;
    IDirect3DDevice9* m_pDevice;
    BOOL m_bRenderToSurface;
    ID3DXRenderToSurface* m_pRenderToSurface;
    IDirect3DTexture9* m_pTexture;
    IDirect3DSurface9* m_pSurface;
    D3DDISPLAYMODE m_displayMode;
    DWORD m_lastSurfaceUpdate;
    BOOL m_bSurfaceValid;
    BOOL m_bRedraw;
    long m_nScrollbarPos, m_nCharHeight, m_nTimestampWidth;

    // 0x00067df0
    CChatWindow(IDirect3DDevice9*, CFontRender*, const char*);
    // 0x00060d30
    int GetMode()
    {
        return m_nMode;
    }
    // 0x00060d40
    void SwitchMode()
    {
        int mode = m_nMode;
        m_bRedraw = TRUE;
        if (mode == DISPLAY_MODE_OFF)
        {
            m_nMode = DISPLAY_MODE_NORMAL;
            return;
        }
        if (mode == DISPLAY_MODE_NOSHADOW)
        {
            m_nMode = DISPLAY_MODE_OFF;
            return;
        }
        if (mode == DISPLAY_MODE_NORMAL)
            m_nMode = DISPLAY_MODE_NOSHADOW;
    }
    // 0x00066b90
    void RecalcFontSize();
    // 0x00066c10
    void OnLostDevice();
    // 0x00066c70
    void UpdateScrollbar();
    // 0x00066d10
    void SetPageSize(int);
    // 0x00066d40
    void PageUp();
    // 0x00066da0
    void PageDown();
    // 0x00066e00
    void ScrollToBottom();
    // 0x00066e30
    void Scroll(int);
    // 0x00066e80
    void OnDestroyDevice();
    // 0x00066e90
    void FilterOutInvalidChars(char*);
    // 0x00066ec0
    void PushBack();
    // 0x00067240
    void Log(int, const char*, const char*);
    // 0x00067310
    void ResetDialogControls(CDXUTDialog*);
    // 0x00067650
    void AddEntry(int, const char*, const char*, D3DCOLOR, D3DCOLOR);
    // 0x00067a90
    void AddChatMessage(const char*, D3DCOLOR, char*);
    // 0x00067be0
    void AddMessage(D3DCOLOR, char*);
    // 0x00067ae0
    void AddInfoMessage(const char*, ...);
    // 0x00067b60
    void AddDebugMessage(const char*, ...);

    // Rendering is reconstructed too; exact-match status is per method.
    // 0x00066ee0
    void RenderEntry(const char*, RECT, D3DCOLOR);
    // 0x000673b0
    void Render();
    // 0x00067870
    void Draw();
    // 0x00067940
    void RenderToSurface();
    // 0x00067c40
    void OnResetDevice();
};
#pragma pack(pop)

STATIC_ASSERT(sizeof(void*) == 4);
STATIC_ASSERT(sizeof(CChatWindow::CHAT_WINDOW_ENTRY) == 0xfc);
STATIC_ASSERT(sizeof(CChatWindow) == 0x63ea);
STATIC_ASSERT(offsetof(CChatWindow, m_nMode) == 8);
STATIC_ASSERT(offsetof(CChatWindow, m_bTimestamps) == 0xc);
STATIC_ASSERT(offsetof(CChatWindow, m_bDoesLogExist) == 0xd);
STATIC_ASSERT(offsetof(CChatWindow, m_szLogPath) == 0x11);
STATIC_ASSERT(offsetof(CChatWindow, m_pGameUi) == 0x116);
STATIC_ASSERT(offsetof(CChatWindow, m_pScrollbar) == 0x11e);
STATIC_ASSERT(offsetof(CChatWindow, m_textColor) == 0x122);
STATIC_ASSERT(offsetof(CChatWindow, m_infoColor) == 0x126);
STATIC_ASSERT(offsetof(CChatWindow, m_debugColor) == 0x12a);
STATIC_ASSERT(offsetof(CChatWindow, m_nWindowBottom) == 0x12e);
STATIC_ASSERT(offsetof(CChatWindow, m_entry) == 0x132);
STATIC_ASSERT(offsetof(CChatWindow::CHAT_WINDOW_ENTRY, text) == 0x20);
STATIC_ASSERT(offsetof(CChatWindow::CHAT_WINDOW_ENTRY, type) == 0xf0);
STATIC_ASSERT(offsetof(CChatWindow, m_pFontRenderer) == 0x63a2);
STATIC_ASSERT(offsetof(CChatWindow, m_pTextSprite) == 0x63a6);
STATIC_ASSERT(offsetof(CChatWindow, m_pSprite) == 0x63aa);
STATIC_ASSERT(offsetof(CChatWindow, m_pDevice) == 0x63ae);
STATIC_ASSERT(offsetof(CChatWindow, m_bRenderToSurface) == 0x63b2);
STATIC_ASSERT(offsetof(CChatWindow, m_pRenderToSurface) == 0x63b6);
STATIC_ASSERT(offsetof(CChatWindow, m_pTexture) == 0x63ba);
STATIC_ASSERT(offsetof(CChatWindow, m_pSurface) == 0x63be);
STATIC_ASSERT(offsetof(CChatWindow, m_displayMode) == 0x63c2);
STATIC_ASSERT(offsetof(CChatWindow, m_lastSurfaceUpdate) == 0x63d2);
STATIC_ASSERT(offsetof(CChatWindow, m_bSurfaceValid) == 0x63d6);
STATIC_ASSERT(offsetof(CChatWindow, m_bRedraw) == 0x63da);
STATIC_ASSERT(offsetof(CChatWindow, m_nScrollbarPos) == 0x63de);
STATIC_ASSERT(offsetof(CChatWindow, m_nCharHeight) == 0x63e2);
STATIC_ASSERT(offsetof(CChatWindow, m_nTimestampWidth) == 0x63e6);

// 0x000b5950
int ChatIsHexDigit(char value);
// 0x000b59c0
unsigned long ChatParseColorTag(char* text);
// 0x000b5c00
void ChatStripColorTags(char* text);
// 0x000b5c40
int ChatPrepareMessage(char* text, int maximumLength);

#endif // CHATWINDOW_H
