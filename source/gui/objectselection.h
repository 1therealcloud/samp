#ifndef OBJECTSELECTION_H
#define OBJECTSELECTION_H

#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
class CObjectSelection
{
public:
    // 0x0000e410
    DWORD IsEnabled()
    {
        return enabled;
    }
    DWORD enabled;
    WORD objectId;
    // 0x0006d450
    WORD DefineObject();
    // 0x0006d4a0
    void DrawLabels();
    // 0x0006d710
    void SendNotification();
    // 0x0006d880
    BOOL MsgProc(UINT message, WPARAM wparam, LPARAM lparam);
    // 0x0006d5c0
    void Enable(BOOL enabled);
    // 0x0006d440
    CObjectSelection();
    // 0x0006d640
    void Draw();
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(CObjectSelection) == 6);
// 0x0011c6b0
extern const float g_objectSelectionMaxDistance;
// 0x0011c68c
extern const char g_objectSelectionLabelFormat[36];
// 0x00117f28
extern const int g_objectSelectionRpc;

#endif // OBJECTSELECTION_H
