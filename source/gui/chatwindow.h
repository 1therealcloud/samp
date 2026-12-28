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
        return m_lChatWindowBottom;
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
        long lTimestamp;
        char szNick[28];
        char szMessage[144];
        char szUnused[64];
        int eType;
        D3DCOLOR dwTextColor, dwNickColor;
    };
    unsigned int m_iPageSize;
    char* m_szLastMessage;
    int m_iEnabled;
    bool m_bTimestamps;
    BOOL m_bDoesLogExist;
    char m_szLogPath[261];
    CDXUTDialog* m_pGameUI;
    CDXUTEditBox* m_pEditBackground;
    CDXUTScrollBar* m_pScrollBar;
    D3DCOLOR m_dwChatTextColor, m_dwChatInfoColor, m_dwChatDebugColor;
    long m_lChatWindowBottom;
    CHAT_WINDOW_ENTRY m_ChatWindowEntries[MAX_MESSAGES];
    CFontRender* m_pFontRenderer;
    ID3DXSprite *m_pChatTextSprite, *m_pSprite;
    IDirect3DDevice9* m_pD3DDevice;
    BOOL m_bRenderToSurface;
    ID3DXRenderToSurface* m_pRenderToSurface;
    IDirect3DTexture9* m_pTexture;
    IDirect3DSurface9* m_pSurface;
    D3DDISPLAYMODE m_DisplayMode;
    DWORD m_dwLastSurfaceUpdate;
    BOOL m_bSurfaceValid;
    BOOL m_bRedraw;
    long m_lScrollBarPos, m_lFontSizeY, m_lTimestampWidth;

    // 0x00067df0
    CChatWindow(IDirect3DDevice9*, CFontRender*, const char*);
    // 0x00060d30
    int GetMode()
    {
        return m_iEnabled;
    }
    // 0x00060d40
    void CycleMode()
    {
        int mode = m_iEnabled;
        m_bRedraw = TRUE;
        if (mode == DISPLAY_MODE_OFF)
        {
            m_iEnabled = DISPLAY_MODE_NORMAL;
            return;
        }
        if (mode == DISPLAY_MODE_NOSHADOW)
        {
            m_iEnabled = DISPLAY_MODE_OFF;
            return;
        }
        if (mode == DISPLAY_MODE_NORMAL)
            m_iEnabled = DISPLAY_MODE_NOSHADOW;
    }
    // 0x00066b90
    void RecalcFontSize();
    // 0x00066c10
    void DeleteDeviceObjects();
    // 0x00066c70
    void ScrollBarPosFromCurrentPage();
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
    void FilterInvalidChars(char*);
    // 0x00066ec0
    void PushBack();
    // 0x00067240
    void Log(int, const char*, const char*);
    // 0x00067310
    void ResetDialogControls(CDXUTDialog*);
    // 0x00067650
    void AddToChatWindowBuffer(int, const char*, const char*, D3DCOLOR, D3DCOLOR);
    // 0x00067a90
    void AddChatMessage(const char*, D3DCOLOR, char*);
    // 0x00067be0
    void AddClientMessage(D3DCOLOR, char*);
    // 0x00067ae0
    void AddInfoMessage(const char*, ...);
    // 0x00067b60
    void AddDebugMessage(const char*, ...);

    // Rendering is reconstructed too; exact-match status is per method.
    // 0x00066ee0
    void RenderText(const char*, RECT, D3DCOLOR);
    // 0x000673b0
    void Render();
    // 0x00067870
    void Draw();
    // 0x00067940
    void RenderToSurface();
    // 0x00067c40
    void RestoreDeviceObjects();
};
#pragma pack(pop)

STATIC_ASSERT(sizeof(void*) == 4);
STATIC_ASSERT(sizeof(CChatWindow::CHAT_WINDOW_ENTRY) == 0xfc);
STATIC_ASSERT(sizeof(CChatWindow) == 0x63ea);
STATIC_ASSERT(offsetof(CChatWindow, m_iEnabled) == 8);
STATIC_ASSERT(offsetof(CChatWindow, m_bTimestamps) == 0xc);
STATIC_ASSERT(offsetof(CChatWindow, m_bDoesLogExist) == 0xd);
STATIC_ASSERT(offsetof(CChatWindow, m_szLogPath) == 0x11);
STATIC_ASSERT(offsetof(CChatWindow, m_pGameUI) == 0x116);
STATIC_ASSERT(offsetof(CChatWindow, m_pScrollBar) == 0x11e);
STATIC_ASSERT(offsetof(CChatWindow, m_dwChatTextColor) == 0x122);
STATIC_ASSERT(offsetof(CChatWindow, m_dwChatInfoColor) == 0x126);
STATIC_ASSERT(offsetof(CChatWindow, m_dwChatDebugColor) == 0x12a);
STATIC_ASSERT(offsetof(CChatWindow, m_lChatWindowBottom) == 0x12e);
STATIC_ASSERT(offsetof(CChatWindow, m_ChatWindowEntries) == 0x132);
STATIC_ASSERT(offsetof(CChatWindow::CHAT_WINDOW_ENTRY, szMessage) == 0x20);
STATIC_ASSERT(offsetof(CChatWindow::CHAT_WINDOW_ENTRY, eType) == 0xf0);
STATIC_ASSERT(offsetof(CChatWindow, m_pFontRenderer) == 0x63a2);
STATIC_ASSERT(offsetof(CChatWindow, m_pChatTextSprite) == 0x63a6);
STATIC_ASSERT(offsetof(CChatWindow, m_pSprite) == 0x63aa);
STATIC_ASSERT(offsetof(CChatWindow, m_pD3DDevice) == 0x63ae);
STATIC_ASSERT(offsetof(CChatWindow, m_bRenderToSurface) == 0x63b2);
STATIC_ASSERT(offsetof(CChatWindow, m_pRenderToSurface) == 0x63b6);
STATIC_ASSERT(offsetof(CChatWindow, m_pTexture) == 0x63ba);
STATIC_ASSERT(offsetof(CChatWindow, m_pSurface) == 0x63be);
STATIC_ASSERT(offsetof(CChatWindow, m_DisplayMode) == 0x63c2);
STATIC_ASSERT(offsetof(CChatWindow, m_dwLastSurfaceUpdate) == 0x63d2);
STATIC_ASSERT(offsetof(CChatWindow, m_bSurfaceValid) == 0x63d6);
STATIC_ASSERT(offsetof(CChatWindow, m_bRedraw) == 0x63da);
STATIC_ASSERT(offsetof(CChatWindow, m_lScrollBarPos) == 0x63de);
STATIC_ASSERT(offsetof(CChatWindow, m_lFontSizeY) == 0x63e2);
STATIC_ASSERT(offsetof(CChatWindow, m_lTimestampWidth) == 0x63e6);

// 0x000b5950
int ChatIsHexDigit(char value);
// 0x000b59c0
unsigned long ChatParseColorTag(char* text);
// 0x000b5c00
void ChatStripColorTags(char* text);
// 0x000b5c40
int ChatPrepareMessage(char* text, int maximumLength);

#endif // CHATWINDOW_H
