#if defined(MATCHING)
#include <NetworkTypes.h>
#endif
#include "game/audio.h"

#include "game/scripting.h"
// 0x0011eaf0
const Scripting::OpcodeInfo g_audioPlay = {0x18c, {0x66, 0x66, 0x66, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb04
const Scripting::OpcodeInfo g_audioLoad = {0x3cf, {0x69, 0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb18
const Scripting::OpcodeInfo g_audioIsLoaded = {0x3d0, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb2c
const Scripting::OpcodeInfo g_audioStart = {0x3d1, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb40
const Scripting::OpcodeInfo g_audioUnload = {0x40d, {0x69, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x0011eb54
const Scripting::OpcodeInfo g_audioSetPosition = {0x3d7, {0x69, 0x66, 0x66, 0x66, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}};
// 0x000a1ff0
void CAudio::Process()
{
    if (m_bSoundLoaded && m_bSoundLoaded == 1 && Scripting::ProcessCommand(&g_audioIsLoaded, 1))
    {
        Scripting::ProcessCommand(&g_audioStart, 1);
        m_bSoundLoaded = 2;
    }
}

// 0x000a2030
int CAudio::GetRadioStation()
{
    // GTA SA radio manager VA: 0x008cb6f8; station byte is at +0xe9.
    int station = 0;
    // clang-format off
    __asm {
        mov ecx,0x8cb6f8
        xor eax,eax
        mov al,byte ptr [ecx+0xe9]
        mov station,eax
    }
    // clang-format on
    if (station < 0 || station > 12) return -1;
    return station;
}

// 0x000a2060
void CAudio::StartRadio(int station)
{
    // clang-format off
    __asm {
        push 0
        push station
        mov ecx,0xb6bc90
        mov edx,0x507dc0
        call edx
    }
    // clang-format on
}

// 0x000a2080
void CAudio::StopRadio()
{
    // clang-format off
    __asm {
        push 0
        push 0
        mov ecx,0xb6bc90
        mov edx,0x506f70
        call edx
    }
    // clang-format on
}

// 0x000a20a0
float CAudio::GetRadioVolume()
{
    return *(float*)0xb5fcc8;
}

// 0x000a20b0
void CAudio::StopOutdoorAmbienceTrack()
{
    // clang-format off
    __asm {
        mov ecx,0x8ac15c
        mov edx,0x4d6d60
        call edx
    }
    // clang-format on
}

// 0x000a20c0
void CAudio::SetOutdoorAmbienceTrack(int track)
{
    // clang-format off
    __asm {
        push track
        mov ecx,0x8ac15c
        mov edx,0x4d6d50
        call edx
    }
    // clang-format on
}

// 0x000a20e0
void CAudio::Play(int sound, float x, float y, float z)
{
    if (sound == 0)
    {
        if (m_bSoundLoaded)
        {
            Scripting::ProcessCommand(&g_audioUnload, 1);
            m_bSoundLoaded = FALSE;
        }
        StopOutdoorAmbienceTrack();
        m_bOutdoorAmbienceTrackDisabled = false;
    }
    else if (sound == 1)
        m_bOutdoorAmbienceTrackDisabled = true;
    else if (sound < 1000)
        SetOutdoorAmbienceTrack(sound);
    else if (sound < 2000)
        Scripting::ProcessCommand(&g_audioPlay, (double)x, (double)y, (double)z, sound);
    else
    {
        Scripting::ProcessCommand(&g_audioUnload, 1);
        Scripting::ProcessCommand(&g_audioLoad, 1, sound);
        Scripting::ProcessCommand(&g_audioSetPosition, 1, (double)x, (double)y, (double)z);
        m_bSoundLoaded = TRUE;
    }
}

// 0x000a21c0
bool CAudio::IsOutdoorAmbienceTrackDisabled()
{
    return m_bOutdoorAmbienceTrackDisabled;
}

#if defined(MATCHING)
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/remoteplayer.h"

// the original emits the team getters here, unreferenced
BYTE CLocalPlayer::GetTeamOutOfLine()
{
    return m_state.team;
}

// 0x000a21e0
BYTE CRemotePlayer::GetTeam()
{
    return m_state.team;
}

DWORD CNetGame::GetSettingsByte0OutOfLine()
{
    return settings->useCJWalk;
}
#endif
