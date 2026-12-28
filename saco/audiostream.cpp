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

#include "../bass/bass.h"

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
VECTOR g_audioStreamPosition = {0};
// 0x0016c7e0
BYTE g_audioStreamSpatial = 0;
// 0x0016c7e4
DWORD g_unused16C7E4 = 0;
// 0x0016c7e8
DWORD g_unused16C7E8 = 0;
// 0x0016c7ec
DWORD g_unused16C7EC = 0;
// 0x0016c7f0
DWORD g_unused16C7F0 = 0;

// the original emits an unreferenced this getter here
// 0x00065ef0
CAudioStream* CAudioStream::Self()
{
    return this;
}

// 0x00065f00
BOOL CAudioStream::Reset()
{
    g_audioStreamHandle = 0;
    BASS_Free();
    if (BASS_Init(-1, 44100, 0, 0, 0))
    {
        BASS_SetConfigPtr(16, g_audioStreamAgent);
        DWORD volume = (DWORD)(__int64)(pGame->m_pAudio->GetRadioVolume() * 7000.0f);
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

// 0x00065fe0
// Out of line in samp.dll: Play calls it rather than expanding it.
__declspec(noinline) BOOL CAudioStream::Stop(bool wait)
{
    if (!initialized)
        return FALSE;
    if (!g_audioStreamRadioActive)
        return FALSE;
    g_audioStreamStopRequested = 1;
    while (wait && g_audioStreamRadioActive)
        Sleep(2);
    BASS_StreamFree(g_audioStreamHandle);
    g_audioStreamHandle = 0;
    return TRUE;
}

// 0x00066040
void CAudioStream::ReadMetadata()
{
    memset(g_audioStreamTitle, 0, 257);
    const char* tags = BASS_ChannelGetTags(g_audioStreamHandle, 5);
    if (tags)
    {
        const char* title = strstr(tags, "StreamTitle='");
        if (title)
        {
            char* copy = strdup(title + 13);
            // Original assumes allocation and a trailing quote/semicolon are present.
            char* separator = strchr(copy, ';');
            separator[-1] = 0;
            _snprintf(g_audioStreamTitle, 256, "%s", copy);
            free(copy);
        }
        return;
    }
    const char* list = BASS_ChannelGetTags(g_audioStreamHandle, 2);
    if (!list)
        return;
    const char *artist = 0, *title = 0;
    for (const char* tag = list; *tag; tag += strlen(tag) + 1)
    {
        if (!strnicmp(tag, "artist=", 7))
            artist = tag + 7;
        if (!strnicmp(tag, "title=", 6))
            title = tag + 6;
    }
    if (artist)
        _snprintf(g_audioStreamTitle, 256, "%s - %s", artist, title);
    else if (title)
        _snprintf(g_audioStreamTitle, 256, "%s", title);
}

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
            if (!strnicmp(tags, "icy-name:", 9))
                _snprintf(g_audioStreamStation, 256, "%s", tags + 9);
            if (!strnicmp(tags, "icy-url:", 8))
                _snprintf(g_audioStreamStationUrl, 256, "%s", tags + 8);
            tags += strlen(tags) + 1;
        }
    ReadMetadata();
    BASS_ChannelSetSync(g_audioStreamHandle, 4, 0, MetadataSync, 0);
    BASS_ChannelSetSync(g_audioStreamHandle, 12, 0, MetadataSync, 0);
    while (!*(volatile BYTE*)&g_audioStreamStopRequested)
    {
        BASS_StreamGetFilePosition(g_audioStreamHandle, 4);
        if (!pGame->IsMenuActive())
        {
            HWND window = (*(HWND*)0x00c97c1c);
            if (GetForegroundWindow() == window)
            {
                if (g_audioStreamSpatial)
                {
                    int baseVolume = (int)(pGame->m_pAudio->GetRadioVolume() * 8000.0f);
                    int volume = 0;
                    CPlayerPed* ped = pGame->FindPlayerPed();
                    if (ped)
                    {
                        const float distance = ped->GetDistanceFromPoint(g_audioStreamPosition.X, g_audioStreamPosition.Y, g_audioStreamPosition.Z);
                        if (distance < g_audioStreamRadius)
                            volume = (int)(baseVolume * (1.0f - distance / g_audioStreamRadius));
                    }
                    BASS_SetConfig(5, (DWORD)volume);
                }
                else
                {
                    BASS_SetConfig(5, (DWORD)(int)(pGame->m_pAudio->GetRadioVolume() * 7000.0f));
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
    if (pGame->m_pAudio->GetRadioVolume() <= 0.0f)
        return FALSE;
    memset(g_audioStreamUrl, 0, 257);
    strncpy(g_audioStreamUrl, url, 256);
    memset(g_audioStreamTitle, 0, 257);
    memset(g_audioStreamStation, 0, 257);
    memset(g_audioStreamStationUrl, 0, 257);
    memcpy(&g_audioStreamPosition.X, &x, 4);
    memcpy(&g_audioStreamPosition.Y, &y, 4);
    memcpy(&g_audioStreamPosition.Z, &z, 4);
    memcpy(&g_audioStreamRadius, &radius, 4);
    g_audioStreamSpatial = spatial;
    if (!g_pConfig->GetIntValue("audiomsgoff"))
        pChatWindow->AddInfoMessage("Audio stream: %s", g_audioStreamUrl);
    g_audioStreamStopRequested = 0;
    _beginthread(Worker, 0, 0);
    return TRUE;
}

// 0x00066500
void CAudioStream::ControlGameRadio()
{
    if (initialized && g_audioStreamRadioActive)
    {
        pGame->m_pAudio->StartRadio(-1);
        pGame->m_pAudio->StopRadio();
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
    _snprintf(text, 256, "%s - %s", g_audioStreamTitle, g_audioStreamStation);
    DWORD height = pGame->GetScreenHeight(), width = pGame->GetScreenWidth();
    RECT rect;
    rect.left = 15;
    rect.top = (LONG)(height - 20);
    rect.bottom = (LONG)((DWORD)rect.top + 30);
    rect.right = (LONG)width;
    pDefaultFont->RenderLittleText(0, text, rect, 0x100, 0x99ffffff, FALSE);
}

// 0x00066610
void __cdecl AudioStreamSwapYZNegateX(const VECTOR* input, VECTOR* output)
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
void __cdecl AudioStreamSwapNegateYZ(const VECTOR* input, VECTOR* output)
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

// 0x00066650
void CAudioStream::Update3D()
{
    CPlayerPed* ped = pGame->FindPlayerPed();
    if (!ped)
        return;
    const VECTOR* camera = (VECTOR*)ped->GetCameraAim();
    {
        VECTOR converted, velocity, offset, aim[3];
        aim[0].X = camera[0].X;
        aim[0].Y = camera[0].Y;
        aim[0].Z = camera[0].Z;
        aim[1].X = camera[1].X;
        aim[1].Y = camera[1].Y;
        aim[1].Z = camera[1].Z;
        AudioStreamSwapNegateYZ(&aim[0], &converted);
        aim[2] = converted;
        AudioStreamSwapYZNegateX(&aim[1], &converted);
        aim[0] = converted;
        AudioStreamSwapYZNegateX(&g_audioStreamPosition, &converted);
        memset(&velocity, 0, sizeof(velocity));
        if (ped->IsInVehicle())
        {
            VEHICLE_TYPE* vehicle = ped->GetGtaVehicle();
            if (!vehicle)
                return;
            velocity.X = vehicle->vecMoveSpeed.X;
            velocity.Y = vehicle->vecMoveSpeed.Y;
            velocity.Z = vehicle->vecMoveSpeed.Z;
        }
        else
        {
            PED_TYPE* native = ped->m_pPed;
            velocity.X = native->vecMoveSpeed.X;
            velocity.Y = native->vecMoveSpeed.Y;
            velocity.Z = native->vecMoveSpeed.Z;
        }
        BASS_Set3DFactors(1.0f, 1.0f, 2.0f);
        BASS_Set3DPosition(0, (const BASS_3DVECTOR*)&velocity, (const BASS_3DVECTOR*)&aim[2], 0);
        if (g_audioStreamHandle && g_audioStreamSpatial)
        {
            offset.X = aim[0].X - converted.X;
            offset.Y = aim[0].Y - converted.Y;
            offset.Z = aim[0].Z - converted.Z;
            pChatWindow->AddDebugMessage("BASS_ChannelSet3DAttributes offset: %f %f %f", offset.X, offset.Y, offset.Z);
            if (!BASS_ChannelSet3DAttributes(g_audioStreamHandle, 1, 10.0f, 100.0f, 360, 360, 1.0f))
                pChatWindow->AddDebugMessage("BASS_ChannelSet3DAttributes Error");
            if (!BASS_ChannelSet3DPosition(g_audioStreamHandle, (const BASS_3DVECTOR*)&offset, 0, 0))
                pChatWindow->AddDebugMessage("BASS_ChannelSet3DPosition Error");
        }
        BASS_Apply3D();
    }
}
