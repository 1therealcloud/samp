#ifndef AUDIOSTREAM_H
#define AUDIOSTREAM_H

#include <windows.h>
struct VECTOR;
class CAudioStream
{
public:
    BYTE initialized;
    CAudioStream() { initialized = 0; }
    CAudioStream* Self();
    // 0x00065f00
    BOOL Reset();
    // 0x00066650
    static void Update3D();
    // 0x000663e0
    BOOL Play(const char* url, float x, float y, float z, float radius, bool spatial);
    // 0x00066180
    static void __cdecl Worker(void* argument);
    // 0x00065fe0
    BOOL Stop(bool wait);
    // 0x00066040
    static void ReadMetadata();
    // 0x00066170
    static void CALLBACK MetadataSync(DWORD handle, DWORD channel, DWORD data, void* user);
    // 0x00066530
    void DrawInfo();
    // 0x00066500
    void ControlGameRadio();
};
// 0x00066610
void __cdecl AudioStreamSwapYZNegateX(const VECTOR* input, VECTOR* output);
// 0x00066630
void __cdecl AudioStreamSwapNegateYZ(const VECTOR* input, VECTOR* output);
// 0x0016c5c0
extern char szAudioStreamTitle[257];
// 0x0016c3b0
extern char szAudioStreamStation[257];
// 0x0016c7cc
extern DWORD dwAudioStreamHandle;
// 0x001407b0
extern char szAudioStreamAgent[10];
// 0x0016c7d0
extern BYTE byteAudioStreamRadioActive;
// 0x001407ba
extern BYTE byteAudioStreamStopRequested;
// 0x0016c4b8
extern char szAudioStreamUrl[257];
// 0x0016c6c8
extern char szAudioStreamStationUrl[257];
// 0x0016c7d4
extern VECTOR vecAudioStreamPosition;
// 0x0016c7e0
extern BYTE byteAudioStreamSpatial;
// 0x001407bc
extern float fAudioStreamRadius;
// 0x0011bc98
extern const char szAudioStreamOffsetFormat[45];
// 0x0011bc74
extern const char szAudioStreamAttributesError[34];
// 0x0011bc54
extern const char szAudioStreamPositionError[32];

#endif // AUDIOSTREAM_H
