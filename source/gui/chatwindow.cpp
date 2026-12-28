#include "main.h"
#include "config.h"
#include "gui/cmdwindow.h"
#include "runutil.h"

#include <DXUT.h>
#include <DXUTgui.h>
#include <DXUTmisc.h>

#include <assert.h>
#include <new>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
// Reconstructed from 0.3.DL-R1 machine code; 0.2x is structural context only.
// Build with the pinned VC++ 2003 flags. See analysis/chat-build-v51-O2-Ob2.json.
#include "gui/chatwindow.h"
extern CGame* pGame;

// 0x00066b90
void CChatWindow::RecalcFontSize()
{
    RECT rect;
    m_pFontRenderer->m_pD3DFont->DrawTextA(0, "Y", -1, &rect, DT_CALCRECT | DT_SINGLELINE, 0xff000000);
    m_lFontSizeY = rect.bottom - rect.top;
    m_pFontRenderer->m_pD3DFont->DrawTextA(0, "[19:58:34]", -1, &rect, DT_CALCRECT | DT_SINGLELINE, 0xff000000);
    m_lTimestampWidth = rect.right - rect.left;
}

// 0x00066c10
void CChatWindow::DeleteDeviceObjects()
{
    if (m_pSurface)
    {
        m_pSurface->Release();
        m_pSurface = 0;
    }
    if (m_pTexture)
    {
        m_pTexture->Release();
        m_pTexture = 0;
    }
    if (m_pRenderToSurface)
    {
        m_pRenderToSurface->Release();
        m_pRenderToSurface = 0;
    }
}

// 0x00066c70
void CChatWindow::ScrollBarPosFromCurrentPage()
{
    if (m_pScrollBar)
    {
        m_pScrollBar->SetLocation(10, 40);
        m_pScrollBar->SetSize(20, (m_lFontSizeY + 1) * m_iPageSize - 60);
        m_pScrollBar->SetTrackRange(1, 100);
        m_pScrollBar->SetPageSize(m_iPageSize);
        m_pScrollBar->SetTrackPos(100 - m_iPageSize);
    }
}

// These declarations do not call back into the original DLL.

// 0x00066d10
void CChatWindow::SetPageSize(int size)
{
    if (size >= 10 && size <= 100)
    {
        m_iPageSize = size;
        ScrollBarPosFromCurrentPage();
        m_bRedraw = TRUE;
    }
}

// 0x00066d40
void CChatWindow::PageUp()
{
    if (m_iEnabled && m_pScrollBar && !pGame->IsMenuActive() && !pCmdWindow->IsActive())
    {
        int pos = m_pScrollBar->GetTrackPos() - m_iPageSize;
        if (pos < 1)
            pos = 1;
        m_pScrollBar->SetTrackPos(pos);
    }
}

// 0x00066da0
void CChatWindow::PageDown()
{
    if (m_iEnabled && m_pScrollBar && !pGame->IsMenuActive() && !pCmdWindow->IsActive())
    {
        int pos = m_pScrollBar->GetTrackPos();
        if (pos == 1)
            pos = m_iPageSize;
        else
            pos += m_iPageSize;
        if (pos > 100)
            pos = 100;
        m_pScrollBar->SetTrackPos(pos);
    }
}

// 0x00066e00
void CChatWindow::ScrollToBottom()
{
    if (m_pScrollBar)
        m_pScrollBar->SetTrackPos(90);
}

// 0x00066e30
void CChatWindow::Scroll(int delta)
{
    if (m_iEnabled && m_pScrollBar)
    {
        unsigned int lines;
        SystemParametersInfoA(0x68, 0, &lines, 0);
        m_pScrollBar->Scroll(-(lines * delta));
    }
}

// 0x00066e80
void CChatWindow::OnDestroyDevice()
{
    DeleteDeviceObjects();
}

// 0x00066e90
void CChatWindow::FilterInvalidChars(char* text)
{
    while (*text)
    {
        if (*text > 0 && *text < ' ')
            *text = ' ';
        ++text;
    }
}

// 0x00066ec0
void CChatWindow::PushBack()
{
    // Native quirk: forward REP MOVSD copies 100 entries, reading one entry
    // past the history, including 180 bytes beyond this object. Do not shorten
    // to 99. This preserves target behavior, not portable memcpy semantics.
    // Group the address expressions to preserve VC++ 2003 instruction ordering.
    struct CopyAddresses
    {
        void* destination;
        void* source;
    } copy = {m_ChatWindowEntries, m_ChatWindowEntries + 1};
    memcpy(copy.destination, copy.source, sizeof(m_ChatWindowEntries));
}

// 0x00066ee0
void CChatWindow::RenderText(const char* text, RECT rect, D3DCOLOR color)
{
    ID3DXFont* shadow = m_pFontRenderer->m_pShadow;
    ID3DXFont* font = m_pFontRenderer->m_pD3DFont;
    int length = strlen(text);
    if (m_iEnabled == DISPLAY_MODE_NORMAL)
    {
        char plain[512] = {0};
        strncpy(plain, text, 511);
        ChatStripColorTags(plain);
        int plainLength = strlen(plain);
        if ((*(int*)0x00c17044) > 1280)
        {
            rect.top -= 2;
            rect.bottom -= 2;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            ++rect.top;
            ++rect.bottom;
            --rect.left;
            --rect.right;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            ++rect.left;
            ++rect.right;
            ++rect.left;
            ++rect.right;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            --rect.left;
            --rect.right;
            ++rect.top;
            ++rect.bottom;
            rect.top += 2;
            rect.bottom += 2;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            --rect.top;
            --rect.bottom;
            --rect.left;
            --rect.right;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            ++rect.left;
            ++rect.right;
            ++rect.left;
            ++rect.right;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            --rect.left;
            --rect.right;
            --rect.top;
            --rect.bottom;
            rect.left -= 2;
            rect.right -= 2;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            rect.left += 2;
            rect.right += 2;
            rect.left += 2;
            rect.right += 2;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            rect.left -= 2;
            rect.right -= 2;
        }
        else
        {
            --rect.top;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            ++rect.top;
            ++rect.top;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            --rect.top;
            --rect.left;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            rect.left += 2;
            shadow->DrawTextA(m_pChatTextSprite, plain, plainLength, (RECT*)&rect, 0x120, 0xff000000);
            --rect.left;
        }
    }
    font->DrawTextA(m_pChatTextSprite, text, length, (RECT*)&rect, 0x120, color | 0xff000000);
}

// 0x00067240
void CChatWindow::Log(int type, const char* text, const char* prefix)
{
    time_t now = time(0);
    char stamp[65];
    if (m_bDoesLogExist)
    {
        FILE* file = fopen(m_szLogPath, "a");
        if (file)
        {
            strftime(stamp, 64, "[%H:%M:%S]", localtime(&now));
            switch (type)
            {
                case ENTRY_TYPE_CHAT:
                    fprintf(file, "%s <%s> %s\r\n", stamp, prefix, text);
                    break;
                case ENTRY_TYPE_INFO:
                case ENTRY_TYPE_DEBUG:
                    fprintf(file, "%s %s\r\n", stamp, text);
                    break;
            }
            fclose(file);
        }
    }
}

// 0x00067310
void CChatWindow::ResetDialogControls(CDXUTDialog* dialog)
{
    m_pGameUI = dialog;
    if (dialog)
    {
        m_pScrollBar = new CDXUTScrollBar(dialog);
        dialog->AddControl(m_pScrollBar);
        m_pScrollBar->SetVisible(true);
        m_pScrollBar->SetEnabled(true);
        ScrollBarPosFromCurrentPage();
    }
}

// 0x000673b0
void CChatWindow::Render()
{
    RECT rect, measure;
    // Keep the two native cursor slots in order for the VC++ 2003 stack layout.
    struct Cursor
    {
        int line;
        int length;
    } cursor;
    cursor.line = 0;
    char stamp[65];
    memset(stamp, 0, 64);
    rect.top = 10;
    rect.left = 45;
    rect.bottom = 110;
    rect.right = 550;
    if (m_pScrollBar->GetTrackPos() < 1)
        m_pScrollBar->SetTrackPos(1);
    int pos = m_pScrollBar->GetTrackPos();
    if (pos < 1)
        pos = 1;
    while (cursor.line != m_iPageSize)
    {
        CHAT_WINDOW_ENTRY& entry = m_ChatWindowEntries[pos];
        if (m_bTimestamps)
        {
            tm* timeInfo = localtime(&entry.lTimestamp);
            memset(stamp, 0, 64);
            if (timeInfo)
                strftime(stamp, 64, "[%H:%M:%S]", timeInfo);
        }
        switch (entry.eType)
        {
            case ENTRY_TYPE_CHAT:
                if (m_bTimestamps && (cursor.length = strlen(stamp)) && entry.szNick[0])
                {
                    RenderText(stamp, rect, entry.dwTextColor);
                    rect.left = m_lTimestampWidth + 50;
                }
                cursor.length = strlen(entry.szNick);
                if (cursor.length)
                {
                    m_pFontRenderer->m_pD3DFont->DrawTextA(0, entry.szNick, -1, &measure, DT_CALCRECT, 0xff000000);
                    RenderText(entry.szNick, rect, entry.dwNickColor);
                    rect.left += measure.right - measure.left + 5;
                }
                RenderText(entry.szMessage, rect, entry.dwTextColor);
                break;
            case ENTRY_TYPE_INFO:
            case ENTRY_TYPE_DEBUG:
                if (m_bTimestamps && (cursor.length = strlen(stamp)))
                {
                    RenderText(stamp, rect, entry.dwTextColor);
                    rect.left = m_lTimestampWidth + 50;
                }
                RenderText(entry.szMessage, rect, entry.dwTextColor);
                break;
        }
        rect.top += m_lFontSizeY + 1;
        rect.bottom = rect.top + m_lFontSizeY + 1;
        rect.left = 45;
        ++pos;
        ++cursor.line;
    }
    m_lChatWindowBottom = rect.bottom;
}

// 0x00067650
void CChatWindow::AddToChatWindowBuffer(int type, const char* text, const char* prefix, D3DCOLOR color, D3DCOLOR prefixColor)
{
    int split = 0;
    PushBack();
    if (prefix && strlen(prefix) > 24)
        return;
    CHAT_WINDOW_ENTRY& entry = m_ChatWindowEntries[99];
    entry.eType = type;
    entry.dwTextColor = color;
    entry.dwNickColor = prefixColor;
    entry.lTimestamp = time(0);
    if (prefix)
    {
        strcpy(entry.szNick, prefix);
        strcat(entry.szNick, ":");
    }
    else
        entry.szNick[0] = 0;
    Log(type, text, prefix);
    if (entry.eType == ENTRY_TYPE_CHAT && strlen(text) > MAX_LINE_LENGTH)
    {
        split = MAX_LINE_LENGTH;
        while (text[split] != ' ' && split)
            --split;
        if (MAX_LINE_LENGTH - split > 12)
        {
            strncpy(entry.szMessage, text, MAX_LINE_LENGTH);
            entry.szMessage[MAX_LINE_LENGTH] = 0;
            PushBack();
            entry.eType = type;
            entry.dwTextColor = color;
            entry.dwNickColor = prefixColor;
            entry.szNick[0] = 0;
            strcpy(entry.szMessage, text + MAX_LINE_LENGTH);
        }
        else
        {
            strncpy(entry.szMessage, text, split);
            entry.szMessage[split] = 0;
            PushBack();
            entry.eType = type;
            entry.dwTextColor = color;
            entry.dwNickColor = prefixColor;
            entry.szNick[0] = 0;
            strcpy(entry.szMessage, text + split + 1);
        }
    }
    else
    {
        strncpy(entry.szMessage, text, MAX_MESSAGE_LENGTH);
        entry.szMessage[MAX_MESSAGE_LENGTH] = 0;
    }
    m_bRedraw = TRUE;
}

// 0x00067870
void CChatWindow::Draw()
{
    if (m_pScrollBar)
    {
        if (m_iEnabled == 0 || (m_pScrollBar->GetTrackPos() == 100 - m_iPageSize && !pCmdWindow->m_bEnabled))
            m_pScrollBar->SetVisible(false);
        else
            m_pScrollBar->SetVisible(true);
        if (m_iEnabled)
        {
            if (m_bRenderToSurface && m_bSurfaceValid)
            {
                m_pSprite->Begin(D3DXSPRITE_ALPHABLEND);
                m_pSprite->Draw(m_pTexture, 0, 0, 0, 0xffffffff);
                m_pSprite->End();
                return;
            }
            m_pChatTextSprite->Begin(D3DXSPRITE_ALPHABLEND);
            Render();
            m_pChatTextSprite->End();
        }
    }
}

// 0x00067940
void CChatWindow::RenderToSurface()
{
    if (m_bRenderToSurface && m_pD3DDevice && m_pRenderToSurface && m_pTexture && m_pSurface && m_pFontRenderer->m_pD3DFont)
    {
        if (pGame->IsMenuActive())
        {
            m_bSurfaceValid = FALSE;
            m_bRedraw = TRUE;
            return;
        }
        if (m_iEnabled && (m_bRedraw || m_lScrollBarPos != m_pScrollBar->GetTrackPos()))
        {
            m_pRenderToSurface->BeginScene(m_pSurface, 0);
            m_pD3DDevice->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 0.0f, 0);
            m_pChatTextSprite->Begin(D3DXSPRITE_ALPHABLEND);
            m_pD3DDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_BLENDFACTOR);
            Render();
            m_pChatTextSprite->End();
            m_pRenderToSurface->EndScene(0);
            m_bRedraw = FALSE;
            m_bSurfaceValid = TRUE;
            m_dwLastSurfaceUpdate = GetTickCount();
            m_lScrollBarPos = m_pScrollBar->GetTrackPos();
        }
    }
}

// 0x00067a90
void CChatWindow::AddChatMessage(const char* prefix, D3DCOLOR prefixColor, char* text)
{
    FilterInvalidChars(text);
    AddToChatWindowBuffer(ENTRY_TYPE_CHAT, text, prefix, m_dwChatTextColor, prefixColor);
}

// 0x00067ae0
void CChatWindow::AddInfoMessage(const char* format, ...)
{
    char text[512];
    memset(text, 0, sizeof(text));
    va_list args;
    va_start(args, format);
    vsprintf(text, format, args);
    va_end(args);
    FilterInvalidChars(text);
    AddToChatWindowBuffer(ENTRY_TYPE_INFO, text, 0, m_dwChatInfoColor, 0);
}

// 0x00067b60
void CChatWindow::AddDebugMessage(const char* format, ...)
{
    char text[512];
    memset(text, 0, sizeof(text));
    va_list args;
    va_start(args, format);
    vsprintf(text, format, args);
    va_end(args);
    FilterInvalidChars(text);
    AddToChatWindowBuffer(ENTRY_TYPE_DEBUG, text, 0, m_dwChatDebugColor, 0);
}

// 0x00067be0
void CChatWindow::AddClientMessage(D3DCOLOR color, char* text)
{
    if (strlen(text) <= MAX_MESSAGE_LENGTH)
    {
        ChatPrepareMessage(text, 255);
        FilterInvalidChars(text);
        AddToChatWindowBuffer(ENTRY_TYPE_INFO, text, 0, (color >> 8) | 0xff000000, 0);
    }
}

// 0x00067c40
void CChatWindow::RestoreDeviceObjects()
{
    m_bRenderToSurface = TRUE;
    if (m_pSurface)
    {
        m_pSurface->Release();
        m_pSurface = 0;
    }
    if (m_pTexture)
    {
        m_pTexture->Release();
        m_pTexture = 0;
    }
    if (m_pRenderToSurface)
    {
        m_pRenderToSurface->Release();
        m_pRenderToSurface = 0;
    }
    m_pD3DDevice->GetDisplayMode(0, &m_DisplayMode);
    if (g_pConfig->GetIntValue("directmode"))
    {
        AddDebugMessage("ChatWindow: Using direct drawing mode.");
        RecalcFontSize();
        m_bRenderToSurface = FALSE;
        return;
    }
    HRESULT result;
    if (m_DisplayMode.Width <= 1024)
        result = D3DXCreateTexture(m_pD3DDevice, 1024, 512, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &m_pTexture);
    else
        result = D3DXCreateTexture(m_pD3DDevice, 2048, 1024, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &m_pTexture);
    if (FAILED(result))
    {
        AddDebugMessage("ChatWindow: Can't create a render surface texture. Will use direct mode.");
        m_bRenderToSurface = FALSE;
        return;
    }
    m_pTexture->GetSurfaceLevel(0, &m_pSurface);
    D3DSURFACE_DESC desc;
    m_pSurface->GetDesc(&desc);
    result = D3DXCreateRenderToSurface(m_pD3DDevice, desc.Width, desc.Height, desc.Format, TRUE, D3DFMT_D16, &m_pRenderToSurface);
    if (FAILED(result))
    {
        AddDebugMessage("ChatWindow: Can't create a render to surface. Will use direct mode.");
        RecalcFontSize();
        m_bRenderToSurface = FALSE;
        return;
    }
    RecalcFontSize();
    m_bSurfaceValid = FALSE;
    m_bRedraw = TRUE;
}

// 0x00067df0
CChatWindow::CChatWindow(IDirect3DDevice9* device, CFontRender* fonts, const char* path)
{
    m_pD3DDevice = device;
    m_pFontRenderer = fonts;
    m_iEnabled = DISPLAY_MODE_NORMAL;
    D3DXCreateSprite(device, &m_pChatTextSprite);
    D3DXCreateSprite(device, &m_pSprite);
    struct ClearRange
    {
        void* destination;
        size_t length;
    } clear = {m_ChatWindowEntries, sizeof(m_ChatWindowEntries)};
    memset(clear.destination, 0, clear.length);
    m_dwChatTextColor = 0xffffffff;
    m_dwChatInfoColor = 0xff88aa62;
    m_dwChatDebugColor = 0xffa9c4e4;
    m_iPageSize = 10;
    m_bTimestamps = false;
    if (path && strlen(path))
    {
        memset(m_szLogPath, 0, sizeof(m_szLogPath));
        strncpy(m_szLogPath, path, 260);
        FILE* file = fopen(m_szLogPath, "w");
        if (file)
        {
            m_bDoesLogExist = TRUE;
            fclose(file);
        }
    }
    m_pSurface = 0;
    m_pTexture = 0;
    m_pRenderToSurface = 0;
    m_dwLastSurfaceUpdate = GetTickCount();
    m_lScrollBarPos = 1;
    m_pScrollBar = 0;
    m_pGameUI = 0;
    m_pEditBackground = 0;
    RestoreDeviceObjects();
}

