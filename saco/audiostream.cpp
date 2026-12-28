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
char szAudioStreamAgent[10] = "SA-MP/0.3";
// 0x001407ba
BYTE byteAudioStreamStopRequested = 1;
// 0x001407bc
float fAudioStreamRadius = 50.0f;
// 0x0016c3b0
char szAudioStreamStation[257] = {0};
// 0x0016c4b8
char szAudioStreamUrl[257] = {0};
// 0x0016c5c0
char szAudioStreamTitle[257] = {0};
// 0x0016c6c8
char szAudioStreamStationUrl[257] = {0};
// 0x0016c7cc
DWORD dwAudioStreamHandle = 0;
// 0x0016c7d0
BYTE byteAudioStreamRadioActive = 0;
// 0x0016c7d4
VECTOR vecAudioStreamPosition = {0};
// 0x0016c7e0
BYTE byteAudioStreamSpatial = 0;
// 0x0016c7e4
DWORD dwAudioUnused1 = 0;
// 0x0016c7e8
DWORD dwAudioUnused2 = 0;
// 0x0016c7ec
DWORD dwAudioUnused3 = 0;
// 0x0016c7f0
DWORD dwAudioUnused4 = 0;

// the original emits an unreferenced this getter here
// 0x00065ef0
CAudioStream* CAudioStream::Self()
{
    return this;
}

// 0x00065f00
BOOL CAudioStream::Reset()
{
    dwAudioStreamHandle = 0;
    BASS_Free();
    if (BASS_Init(-1, 44100, 0, 0, 0))
    {
        BASS_SetConfigPtr(16, szAudioStreamAgent);
        DWORD volume = (DWORD)(__int64)(pGame->m_pAudio->GetRadioVolume() * 7000.0f);
        BASS_SetConfig(5, volume);
        BASS_SetConfig(21, 1);
        BASS_SetConfig(11, 10000);
        if (!pConfig->DoesExist("audioproxyoff"))
            pConfig->WriteIntValue("audioproxyoff", 0, FALSE);
        if (pConfig->GetIntValue("audioproxyoff"))
            BASS_SetConfigPtr(17, 0);
        BASS_SetEAXParameters(-1, 0.0f, -1.0f, -1.0f);
        initialized = 1;
        return TRUE;
    }
    return FALSE;
}

// 0x00065fe0
__declspec(noinline) BOOL CAudioStream::Stop(bool wait)
{
    if (!initialized)
        return FALSE;
    if (!byteAudioStreamRadioActive)
        return FALSE;
    byteAudioStreamStopRequested = 1;
    while (wait && byteAudioStreamRadioActive)
        Sleep(2);
    BASS_StreamFree(dwAudioStreamHandle);
    dwAudioStreamHandle = 0;
    return TRUE;
}

// 0x00066040
void CAudioStream::ReadMetadata()
{
    memset(szAudioStreamTitle, 0, 257);
    const char* tags = BASS_ChannelGetTags(dwAudioStreamHandle, 5);
    if (tags)
    {
        const char* title = strstr(tags, "StreamTitle='");
        if (title)
        {
            char* copy = strdup(title + 13);
            // expects the closing quote and semicolon to be there
            char* separator = strchr(copy, ';');
            separator[-1] = 0;
            _snprintf(szAudioStreamTitle, 256, "%s", copy);
            free(copy);
        }
        return;
    }
    const char* list = BASS_ChannelGetTags(dwAudioStreamHandle, 2);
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
        _snprintf(szAudioStreamTitle, 256, "%s - %s", artist, title);
    else if (title)
        _snprintf(szAudioStreamTitle, 256, "%s", title);
}

// 0x00066170
void CALLBACK CAudioStream::MetadataSync(DWORD, DWORD, DWORD, void*)
{
    ReadMetadata();
}

// 0x00066180
void __cdecl CAudioStream::Worker(void*)
{
    byteAudioStreamRadioActive = 1;
    if (dwAudioStreamHandle)
    {
        BASS_ChannelStop(dwAudioStreamHandle);
        dwAudioStreamHandle = 0;
    }
    dwAudioStreamHandle = BASS_StreamCreateURL(szAudioStreamUrl, 0, 0x940000, 0, 0);
    BASS_ChannelPlay(dwAudioStreamHandle, FALSE);
    memset(szAudioStreamStation, 0, 257);
    memset(szAudioStreamStationUrl, 0, 257);
    const char* tags = BASS_ChannelGetTags(dwAudioStreamHandle, 4);
    if (!tags)
        tags = BASS_ChannelGetTags(dwAudioStreamHandle, 3);
    if (tags)
        while (*tags)
        {
            if (!strnicmp(tags, "icy-name:", 9))
                _snprintf(szAudioStreamStation, 256, "%s", tags + 9);
            if (!strnicmp(tags, "icy-url:", 8))
                _snprintf(szAudioStreamStationUrl, 256, "%s", tags + 8);
            tags += strlen(tags) + 1;
        }
    ReadMetadata();
    BASS_ChannelSetSync(dwAudioStreamHandle, 4, 0, MetadataSync, 0);
    BASS_ChannelSetSync(dwAudioStreamHandle, 12, 0, MetadataSync, 0);
    while (!*(volatile BYTE*)&byteAudioStreamStopRequested)
    {
        BASS_StreamGetFilePosition(dwAudioStreamHandle, 4);
        if (!pGame->IsMenuActive())
        {
            HWND window = (*(HWND*)0x00c97c1c);
            if (GetForegroundWindow() == window)
            {
                if (byteAudioStreamSpatial)
                {
                    int baseVolume = (int)(pGame->m_pAudio->GetRadioVolume() * 8000.0f);
                    int volume = 0;
                    CPlayerPed* ped = pGame->FindPlayerPed();
                    if (ped)
                    {
                        const float distance = ped->GetDistanceFromPoint(vecAudioStreamPosition.X, vecAudioStreamPosition.Y, vecAudioStreamPosition.Z);
                        if (distance < fAudioStreamRadius)
                            volume = (int)(baseVolume * (1.0f - distance / fAudioStreamRadius));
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
    BASS_ChannelStop(dwAudioStreamHandle);
    dwAudioStreamHandle = 0;
    byteAudioStreamRadioActive = 0;
}

// 0x000663e0
BOOL CAudioStream::Play(const char* url, float x, float y, float z, float radius, bool spatial)
{
    if (!initialized)
        return FALSE;
    Stop(true);
    if (dwAudioStreamHandle)
    {
        BASS_ChannelStop(dwAudioStreamHandle);
        dwAudioStreamHandle = 0;
    }
    if (pGame->m_pAudio->GetRadioVolume() <= 0.0f)
        return FALSE;
    memset(szAudioStreamUrl, 0, 257);
    strncpy(szAudioStreamUrl, url, 256);
    memset(szAudioStreamTitle, 0, 257);
    memset(szAudioStreamStation, 0, 257);
    memset(szAudioStreamStationUrl, 0, 257);
    memcpy(&vecAudioStreamPosition.X, &x, 4);
    memcpy(&vecAudioStreamPosition.Y, &y, 4);
    memcpy(&vecAudioStreamPosition.Z, &z, 4);
    memcpy(&fAudioStreamRadius, &radius, 4);
    byteAudioStreamSpatial = spatial;
    if (!pConfig->GetIntValue("audiomsgoff"))
        pChatWindow->AddInfoMessage("Audio stream: %s", szAudioStreamUrl);
    byteAudioStreamStopRequested = 0;
    _beginthread(Worker, 0, 0);
    return TRUE;
}

// 0x00066500
void CAudioStream::ControlGameRadio()
{
    if (initialized && byteAudioStreamRadioActive)
    {
        pGame->m_pAudio->StartRadio(-1);
        pGame->m_pAudio->StopRadio();
    }
}

// 0x00066530
void CAudioStream::DrawInfo()
{
    if (!initialized || !byteAudioStreamRadioActive)
        return;
    char text[257];
    memset(text, 0, sizeof(text));
    if (!strlen(szAudioStreamTitle) || !strlen(szAudioStreamStation))
        return;
    _snprintf(text, 256, "%s - %s", szAudioStreamTitle, szAudioStreamStation);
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
    output->X = -input->X;
    output->Y = input->Z;
    output->Z = input->Y;
}

// 0x00066630
void __cdecl AudioStreamSwapNegateYZ(const VECTOR* input, VECTOR* output)
{
    output->X = input->X;
    output->Y = -input->Z;
    output->Z = -input->Y;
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
        AudioStreamSwapYZNegateX(&vecAudioStreamPosition, &converted);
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
        if (dwAudioStreamHandle && byteAudioStreamSpatial)
        {
            offset.X = aim[0].X - converted.X;
            offset.Y = aim[0].Y - converted.Y;
            offset.Z = aim[0].Z - converted.Z;
            pChatWindow->AddDebugMessage("BASS_ChannelSet3DAttributes offset: %f %f %f", offset.X, offset.Y, offset.Z);
            if (!BASS_ChannelSet3DAttributes(dwAudioStreamHandle, 1, 10.0f, 100.0f, 360, 360, 1.0f))
                pChatWindow->AddDebugMessage("BASS_ChannelSet3DAttributes Error");
            if (!BASS_ChannelSet3DPosition(dwAudioStreamHandle, (const BASS_3DVECTOR*)&offset, 0, 0))
                pChatWindow->AddDebugMessage("BASS_ChannelSet3DPosition Error");
        }
        BASS_Apply3D();
    }
}
