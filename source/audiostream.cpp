#include "audiostream.h"

#include "config.h"
#include "game/entity.h"
#include "game/game.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "render/fontrender.h"

#include <bass.h>

#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// 0x001407b0
char g_audioStreamAgent[10] = "SA-MP/0.3";
// 0x001407ba
BYTE g_audioStreamStopRequested = 1;
// 0x001407bc
float g_audioStreamRadius = 50.0f;
// 0x0016c3b0
char g_audioStreamStation[257] = {0};
// 0x0016c4b8
char g_audioStreamUrl[257] = {0};
// 0x0016c5c0
char g_audioStreamTitle[257] = {0};
// 0x0016c6c8
char g_audioStreamStationUrl[257] = {0};
// 0x0016c7cc
DWORD g_audioStreamHandle = 0;
// 0x0016c7d0
BYTE g_audioStreamRadioActive = 0;
// 0x0016c7d4
CVector g_audioStreamPosition = {0};
// 0x0016c7e0
BYTE g_audioStreamSpatial = 0;
#if defined(MATCHING)
// 0x0016c7e4
BYTE g_unused16C7E4[16] = {0};
#endif
#if !defined(MATCHING)
// 0x001185d8
const char g_audioStreamStringFormat[3] = "%s";
// 0x0011bbf0
const char g_audioStreamInfoFormat[8] = "%s - %s";
// 0x0011bbf8
const char g_audioStreamTitleMarker[7] = "title=";
// 0x0011bc00
const char g_audioStreamArtistMarker[8] = "artist=";
// 0x0011bc08
const char g_audioStreamIcyTitleMarker[14] = "StreamTitle='";
// 0x0011bc54
const char g_audioStreamPositionError[32] = "BASS_ChannelSet3DPosition Error";
// 0x0011bc74
const char g_audioStreamAttributesError[34] = "BASS_ChannelSet3DAttributes Error";
// 0x0011bc98
const char g_audioStreamOffsetFormat[45] = "BASS_ChannelSet3DAttributes offset: %f %f %f";
#endif



#if defined(MATCHING)
// the original emits an unreferenced this getter here
// 0x00065ef0
CAudioStream* CAudioStream::Self()
{
    return this;
}
#endif

// 0x00065f00
BOOL CAudioStream::Reset()
{
    g_audioStreamHandle = 0;
    BASS_Free();
    if (BASS_Init(-1, 44100, 0, 0, 0))
    {
        BASS_SetConfigPtr(16, g_audioStreamAgent);
        DWORD volume = (DWORD)(__int64)(g_pGame->m_pAudio->GetRadioVolume() * 7000.0f);
        BASS_SetConfig(5, volume);
        BASS_SetConfig(21, 1);
        BASS_SetConfig(11, 10000);
        if (!g_pConfig->DoesExist("audioproxyoff"))
            g_pConfig->WriteIntValue("audioproxyoff", 0, FALSE);
        if (g_pConfig->GetIntValue("audioproxyoff"))
            BASS_SetConfigPtr(17, 0);
        BASS_SetEAXParameters(-1, 0.0f, -1.0f, -1.0f);
        initialized = 1;
        return TRUE;
    }
    return FALSE;
}

#if defined(MATCHING)
// 0x00065fe0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) BOOL CAudioStream::Stop(bool wait)
{
    // clang-format off
    __asm {
        cmp byte ptr [ecx], 0
        je L65fee
        mov al, byte ptr [g_audioStreamRadioActive]
        test al, al
        jne L65ff3
    L65fee:
        xor eax, eax
        ret 4
    L65ff3:
        mov al, byte ptr [esp + 4]
        test al, al
        mov byte ptr [g_audioStreamStopRequested], 1
        je L66020
        push esi
        mov esi, dword ptr [Sleep]
        _emit 0x8d
        _emit 0xa4
        _emit 0x24
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00 // lea esp, [esp]
    L66010:
        mov al, byte ptr [g_audioStreamRadioActive]
        test al, al
        je L6601f
        push 2
        call esi
        jmp L66010
    L6601f:
        pop esi
    L66020:
        mov eax, dword ptr [g_audioStreamHandle]
        push eax
        call BASS_StreamFree
        mov dword ptr [g_audioStreamHandle], 0
        mov eax, 1
        ret 4
    }
    // clang-format on
}
#else
// 0x00065fe0
BOOL CAudioStream::Stop(bool wait)
{
    if (!initialized || !g_audioStreamRadioActive)
        return FALSE;
    g_audioStreamStopRequested = 1;
    if (wait)
        while (*(volatile BYTE*)&g_audioStreamRadioActive)
            Sleep(2);
    BASS_StreamFree(g_audioStreamHandle);
    g_audioStreamHandle = 0;
    return TRUE;
}
#endif

#if defined(MATCHING)
// 0x00066040
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CAudioStream::ReadMetadata()
{
    static const char g_audioStreamTitleMarker[7] = "title=";
    static const char g_audioStreamArtistMarker[8] = "artist=";
    static const char g_audioStreamIcyTitleMarker[14] = "StreamTitle='";
    // clang-format off
    __asm {
        push esi
        push edi
        xor eax, eax
        mov ecx, 0x40
        mov edi, offset g_audioStreamTitle
        rep stosd
        stosb
        mov eax, dword ptr [g_audioStreamHandle]
        push 5
        push eax
        call BASS_ChannelGetTags
        test eax, eax
        je L660b0
        push offset g_audioStreamIcyTitleMarker
        push eax
        call strstr
        add esp, 8
        test eax, eax
        je L66160
        add eax, 0xd
        push eax
        call strdup
        mov esi, eax
        push 0x3b
        push esi
        call strchr
        push esi
        push offset g_audioStreamStringFormat
        push 0x100
        push offset g_audioStreamTitle
        mov byte ptr [eax - 1], 0
        call _snprintf
        push esi
        call free
        add esp, 0x20
        pop edi
        pop esi
        ret
    L660b0:
        mov ecx, dword ptr [g_audioStreamHandle]
        push 2
        push ecx
        call BASS_ChannelGetTags
        test eax, eax
        je L66160
        mov cl, byte ptr [eax]
        push ebx
        xor ebx, ebx
        xor edi, edi
        test cl, cl
        mov esi, eax
        je L6615f
    L660d7:
        push 7
        push offset g_audioStreamArtistMarker
        push esi
        call _strnicmp
        add esp, 0xc
        test eax, eax
        jne L660ee
        lea ebx, [esi + 7]
    L660ee:
        push 6
        push offset g_audioStreamTitleMarker
        push esi
        call _strnicmp
        add esp, 0xc
        test eax, eax
        jne L66105
        lea edi, [esi + 6]
    L66105:
        mov eax, esi
        lea edx, [eax + 1]
        _emit 0x8d
        _emit 0x9b
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00 // lea ebx, [ebx]
    L66110:
        mov cl, byte ptr [eax]
        inc eax
        test cl, cl
        jne L66110
        sub eax, edx
        lea esi, [esi + eax + 1]
        cmp byte ptr [esi], 0
        jne L660d7
        test ebx, ebx
        je L66143
        push edi
        push ebx
        push offset g_audioStreamInfoFormat
        push 0x100
        push offset g_audioStreamTitle
        call _snprintf
        add esp, 0x14
        pop ebx
        pop edi
        pop esi
        ret
    L66143:
        test edi, edi
        je L6615f
        push edi
        push offset g_audioStreamStringFormat
        push 0x100
        push offset g_audioStreamTitle
        call _snprintf
        add esp, 0x10
    L6615f:
        pop ebx
    L66160:
        pop edi
        pop esi
        ret
    }
    // clang-format on
}
#else
// 0x00066040
void CAudioStream::ReadMetadata()
{
    memset(g_audioStreamTitle, 0, 257);
    const char* tags = BASS_ChannelGetTags(g_audioStreamHandle, 5);
    if (tags)
    {
        const char* title = strstr(tags, g_audioStreamIcyTitleMarker);
        if (title)
        {
            char* copy = strdup(title + 13);
            // Original assumes allocation and a trailing quote/semicolon are present.
            char* separator = strchr(copy, ';');
            separator[-1] = 0;
            _snprintf(g_audioStreamTitle, 256, g_audioStreamStringFormat, copy);
            free(copy);
        }
        return;
    }
    tags = BASS_ChannelGetTags(g_audioStreamHandle, 2);
    if (!tags)
        return;
    const char *artist = 0, *title = 0;
    while (*tags)
    {
        if (!_strnicmp(tags, g_audioStreamArtistMarker, 7))
            artist = tags + 7;
        if (!_strnicmp(tags, g_audioStreamTitleMarker, 6))
            title = tags + 6;
        tags += strlen(tags) + 1;
    }
    if (artist)
        _snprintf(g_audioStreamTitle, 256, g_audioStreamInfoFormat, artist, title);
    else if (title)
        _snprintf(g_audioStreamTitle, 256, g_audioStreamStringFormat, title);
}
#endif
#if defined(MATCHING)
// the c code below uses the pooled literals, the asm above takes them by these names
#define g_audioStreamStringFormat "%s"
#define g_audioStreamInfoFormat "%s - %s"
#pragma comment(linker, "/alternatename:?g_audioStreamStringFormat@@3QBDB=??_C@_02DKCKIIND@?$CFs?$AA@")
#pragma comment(linker, "/alternatename:?g_audioStreamInfoFormat@@3QBDB=??_C@_07FCJAGJJB@?$CFs?5?9?5?$CFs?$AA@")
#endif

// 0x00066170
void CALLBACK CAudioStream::MetadataSync(DWORD, DWORD, DWORD, void*)
{
    ReadMetadata();
}

// 0x00066180
void __cdecl CAudioStream::Worker(void*)
{
    g_audioStreamRadioActive = 1;
    if (g_audioStreamHandle)
    {
        BASS_ChannelStop(g_audioStreamHandle);
        g_audioStreamHandle = 0;
    }
    g_audioStreamHandle = BASS_StreamCreateURL(g_audioStreamUrl, 0, 0x940000, 0, 0);
    BASS_ChannelPlay(g_audioStreamHandle, FALSE);
    memset(g_audioStreamStation, 0, 257);
    memset(g_audioStreamStationUrl, 0, 257);
    const char* tags = BASS_ChannelGetTags(g_audioStreamHandle, 4);
    if (!tags)
        tags = BASS_ChannelGetTags(g_audioStreamHandle, 3);
    if (tags)
        while (*tags)
        {
            if (!_strnicmp(tags, "icy-name:", 9))
                _snprintf(g_audioStreamStation, 256, g_audioStreamStringFormat, tags + 9);
            if (!_strnicmp(tags, "icy-url:", 8))
                _snprintf(g_audioStreamStationUrl, 256, g_audioStreamStringFormat, tags + 8);
            tags += strlen(tags) + 1;
        }
    ReadMetadata();
    BASS_ChannelSetSync(g_audioStreamHandle, 4, 0, MetadataSync, 0);
    BASS_ChannelSetSync(g_audioStreamHandle, 12, 0, MetadataSync, 0);
    while (!*(volatile BYTE*)&g_audioStreamStopRequested)
    {
        BASS_StreamGetFilePosition(g_audioStreamHandle, 4);
        if (!g_pGame->IsMenuVisible())
        {
            HWND window = (*(HWND*)0x00c97c1c);
            if (GetForegroundWindow() == window)
            {
                if (g_audioStreamSpatial)
                {
                    int baseVolume = (int)(g_pGame->m_pAudio->GetRadioVolume() * 8000.0f);
                    int volume = 0;
                    CPed* ped = g_pGame->GetPlayerPed();
                    if (ped)
                    {
                        const float distance = ped->GetDistanceToPoint(g_audioStreamPosition.x, g_audioStreamPosition.y, g_audioStreamPosition.z);
                        if (distance < g_audioStreamRadius)
                            volume = (int)(baseVolume * (g_quaternionMatrixOne - distance / g_audioStreamRadius));
                    }
                    BASS_SetConfig(5, (DWORD)volume);
                }
                else
                {
                    BASS_SetConfig(5, (DWORD)(int)(g_pGame->m_pAudio->GetRadioVolume() * 7000.0f));
                }
            }
            else
                BASS_SetConfig(5, 0);
        }
        else
            BASS_SetConfig(5, 0);
        Sleep(20);
    }
    BASS_ChannelStop(g_audioStreamHandle);
    g_audioStreamHandle = 0;
    g_audioStreamRadioActive = 0;
}

// 0x000663e0
BOOL CAudioStream::Play(const char* url, float x, float y, float z, float radius, bool spatial)
{
    if (!initialized)
        return FALSE;
    Stop(true);
    if (g_audioStreamHandle)
    {
        BASS_ChannelStop(g_audioStreamHandle);
        g_audioStreamHandle = 0;
    }
    if (g_pGame->m_pAudio->GetRadioVolume() <= g_objectScaleLowerBound)
        return FALSE;
    memset(g_audioStreamUrl, 0, 257);
    strncpy(g_audioStreamUrl, url, 256);
    memset(g_audioStreamTitle, 0, 257);
    memset(g_audioStreamStation, 0, 257);
    memset(g_audioStreamStationUrl, 0, 257);
    memcpy(&g_audioStreamPosition.x, &x, 4);
    memcpy(&g_audioStreamPosition.y, &y, 4);
    memcpy(&g_audioStreamPosition.z, &z, 4);
    memcpy(&g_audioStreamRadius, &radius, 4);
    g_audioStreamSpatial = spatial;
    if (!g_pConfig->GetIntValue("audiomsgoff"))
        g_pChat->AddInfoMessage("Audio stream: %s", g_audioStreamUrl);
    g_audioStreamStopRequested = 0;
    _beginthread(Worker, 0, 0);
    return TRUE;
}

// 0x00066500
void CAudioStream::ControlGameRadio()
{
    if (initialized && g_audioStreamRadioActive)
    {
        g_pGame->m_pAudio->StartRadio(-1);
        g_pGame->m_pAudio->StopRadio();
    }
}

// 0x00066530
void CAudioStream::DrawInfo()
{
    if (!initialized || !g_audioStreamRadioActive)
        return;
    char text[257];
    memset(text, 0, sizeof(text));
    if (!strlen(g_audioStreamTitle) || !strlen(g_audioStreamStation))
        return;
    _snprintf(text, 256, g_audioStreamInfoFormat, g_audioStreamTitle, g_audioStreamStation);
    DWORD height = g_pGame->GetScreenHeight(), width = g_pGame->GetScreenWidth();
    RECT rect;
    rect.left = 15;
    rect.top = (LONG)(height - 20);
    rect.bottom = (LONG)((DWORD)rect.top + 30);
    rect.right = (LONG)width;
    g_deviceFonts->DrawLittleText(0, text, rect, 0x100, 0x99ffffff, FALSE);
}

// 0x00066610
void __cdecl AudioStreamSwapYZNegateX(const CVector* input, CVector* output)
{
    // clang-format off
    __asm {
        mov eax,input
        fld dword ptr [eax]
        mov ecx,output
        fchs
        fstp dword ptr [ecx]
        mov edx,dword ptr [eax+8]
        mov dword ptr [ecx+4],edx
        mov eax,dword ptr [eax+4]
        mov dword ptr [ecx+8],eax
    }
    // clang-format on
}

// 0x00066630
void __cdecl AudioStreamSwapNegateYZ(const CVector* input, CVector* output)
{
    // clang-format off
    __asm {
        mov eax,input
        mov edx,dword ptr [eax]
        mov ecx,output
        mov dword ptr [ecx],edx
        fld dword ptr [eax+8]
        fchs
        fstp dword ptr [ecx+4]
        fld dword ptr [eax+4]
        fchs
        fstp dword ptr [ecx+8]
    }
    // clang-format on
}

#if defined(MATCHING)
// 0x00066650
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CAudioStream::Update3D()
{
#if defined(MATCHING)
    static const char g_audioStreamPositionError[32] = "BASS_ChannelSet3DPosition Error";
    static const char g_audioStreamAttributesError[34] = "BASS_ChannelSet3DAttributes Error";
    static const char g_audioStreamOffsetFormat[45] = "BASS_ChannelSet3DAttributes offset: %f %f %f";
#endif
    // clang-format off
    __asm {
        mov ecx, dword ptr [g_pGame]
        sub esp, 0x48
        push esi
        call CGame::GetPlayerPed
        mov esi, eax
        test esi, esi
        je L6684e
        mov ecx, esi
        call CPed::GetCameraAim
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [eax + 4]
        mov dword ptr [esp + 0x28], ecx
        mov ecx, dword ptr [eax + 8]
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [eax + 0xc]
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x34], edx
        mov edx, dword ptr [eax + 0x14]
        lea eax, [esp + 4]
        mov dword ptr [esp + 0x38], ecx
        push eax
        lea ecx, [esp + 0x2c]
        push ecx
        mov dword ptr [esp + 0x44], edx
        call AudioStreamSwapNegateYZ
        mov edx, dword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x48], edx
        lea edx, [esp + 0xc]
        mov dword ptr [esp + 0x4c], eax
        push edx
        lea eax, [esp + 0x40]
        push eax
        mov dword ptr [esp + 0x58], ecx
        call AudioStreamSwapYZNegateX
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x38], ecx
        lea ecx, [esp + 0x14]
        push ecx
        push offset g_audioStreamPosition
        mov dword ptr [esp + 0x44], edx
        mov dword ptr [esp + 0x48], eax
        call AudioStreamSwapYZNegateX
        xor edx, edx
        mov dword ptr [esp + 0x28], edx
        mov dword ptr [esp + 0x2c], edx
        add esp, 0x18
        mov ecx, esi
        mov dword ptr [esp + 0x18], edx
        call CPed::IsInVehicle
        test eax, eax
        je L66734
        mov ecx, esi
        call CPed::GetVehicle
        test eax, eax
        je L6684e
        mov ecx, dword ptr [eax + 0x44]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x48]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x4c]
        jmp L6674b
    L66734:
        mov esi, dword ptr [esi + 0x2a4]
        mov ecx, dword ptr [esi + 0x44]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [esi + 0x48]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [esi + 0x4c]
    L6674b:
        push 0x40000000
        push 0x3f800000
        push 0x3f800000
        mov dword ptr [esp + 0x24], eax
        call BASS_Set3DFactors
        push 0
        lea ecx, [esp + 0x44]
        push ecx
        lea edx, [esp + 0x18]
        push edx
        push 0
        call BASS_Set3DPosition
        mov eax, dword ptr [g_audioStreamHandle]
        test eax, eax
        je L66849
        mov al, byte ptr [g_audioStreamSpatial]
        test al, al
        je L66849
        fld dword ptr [esp + 0x28]
        mov eax, dword ptr [g_pChat]
        fsub dword ptr [esp + 4]
        sub esp, 0x18
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x44]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [esp + 0x24]
        fst dword ptr [esp + 0x3c]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esp + 0x38]
        fstp qword ptr [esp + 8]
        fld dword ptr [esp + 0x34]
        fstp qword ptr [esp]
        push offset g_audioStreamOffsetFormat
        push eax
        call CChat::AddDebugMessage
        mov ecx, dword ptr [g_audioStreamHandle]
        add esp, 0x20
        push 0x3f800000
        push 0x168
        push 0x168
        push 0x42c80000
        push 0x41200000
        push 1
        push ecx
        call BASS_ChannelSet3DAttributes
        test eax, eax
        jne L6681c
        mov edx, dword ptr [g_pChat]
        push offset g_audioStreamAttributesError
        push edx
        call CChat::AddDebugMessage
        add esp, 8
    L6681c:
        mov ecx, dword ptr [g_audioStreamHandle]
        push 0
        push 0
        lea eax, [esp + 0x24]
        push eax
        push ecx
        call BASS_ChannelSet3DPosition
        test eax, eax
        jne L66849
        mov edx, dword ptr [g_pChat]
        push offset g_audioStreamPositionError
        push edx
        call CChat::AddDebugMessage
        add esp, 8
    L66849:
        call BASS_Apply3D
    L6684e:
        pop esi
        add esp, 0x48
        ret
    }
    // clang-format on
}
#else
// 0x00066650
void CAudioStream::Update3D()
{
    CPed* ped = g_pGame->GetPlayerPed();
    if (!ped)
        return;
    CVector aim[2];
    memcpy(aim, ped->GetCameraAim(), 24);
    CVector front, listener, source;
    AudioStreamSwapNegateYZ(&aim[0], &front);
    AudioStreamSwapYZNegateX(&aim[1], &listener);
    AudioStreamSwapYZNegateX(&g_audioStreamPosition, &source);
    CVector velocity = {0, 0, 0};
    BYTE* backend;
    if (ped->IsInVehicle())
    {
        backend = (BYTE*)ped->GetVehicle();
        if (!backend)
            return;
    }
    else
        backend = (BYTE*)ped->m_pGamePed;
    memcpy(&velocity, backend + 0x44, 12);
    BASS_Set3DFactors(1.0f, 1.0f, 2.0f);
    BASS_Set3DPosition(0, (const BASS_3DVECTOR*)&velocity, (const BASS_3DVECTOR*)&front, 0);
    if (g_audioStreamHandle && g_audioStreamSpatial)
    {
        CChat* chat = g_pChat;
        CVector offset;
        double debugX, debugY, debugZ;
        const float *listenerData = (const float*)&listener, *sourceData = (const float*)&source;
        float* offsetData = (float*)&offset;
        // clang-format off
        __asm {
            mov ecx,listenerData
            mov edx,sourceData
            mov eax,offsetData
            fld dword ptr [ecx]
            fsub dword ptr [edx]
            fstp dword ptr [eax]
            fld dword ptr [ecx+4]
            fsub dword ptr [edx+4]
            fstp dword ptr [eax+4]
            fld dword ptr [ecx+8]
            fsub dword ptr [edx+8]
            fst dword ptr [eax+8]
            fstp debugZ
            fld dword ptr [eax+4]
            fstp debugY
            fld dword ptr [eax]
            fstp debugX
        }
        // clang-format on
        // Native Z debug value retains the difference before its float store.
        chat->AddDebugMessage(g_audioStreamOffsetFormat, debugX, debugY, debugZ);
        if (!BASS_ChannelSet3DAttributes(g_audioStreamHandle, 1, 10.0f, 100.0f, 360, 360, 1.0f))
            g_pChat->AddDebugMessage(g_audioStreamAttributesError);
        if (!BASS_ChannelSet3DPosition(g_audioStreamHandle, (const BASS_3DVECTOR*)&offset, 0, 0))
            g_pChat->AddDebugMessage(g_audioStreamPositionError);
    }
    BASS_Apply3D();
}
#endif
