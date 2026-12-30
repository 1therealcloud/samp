#include "DffFormatDll.h"

#include "clump.h"
#include "collision.h"

#include <stdio.h>
#include <windows.h>

// 0x000022f0
BOOL WINAPI DllMain(HINSTANCE Instance, DWORD Reason, LPVOID Reserved)
{
    return TRUE;
}

// 0x000025a0
int __cdecl GenerateColFromDff(const char* SourceDff, int Mode, const char* DestinationCol)
{
    CClump Clump;
    CColModel Col;
    if (Clump.Load(SourceDff) <= 0)
    {
        OutputDebugStringA("[kdffdll:error:read] Could not load the dff file.");
        return 1;
    }
    if (!Clump.ReadGeometry())
    {
        OutputDebugStringA("[kdffdll:error:read] Couldn't read the geometry.");
        return 2;
    }
    if (Mode == 0)
    {
        if (!Col.GenerateEmpty(Clump.Geometries.Get(0)))
        {
            OutputDebugStringA("[kdffdll:error:genempty] Couldn't generate the col.");
            return 4;
        }
    }
    else if (Mode == 1)
    {
        if (!Col.GenerateBox(Clump.Geometries.Get(0)))
        {
            OutputDebugStringA("[kdffdll:error:genbox] Couldn't generate the col.");
            return 4;
        }
    }
    else if (Mode == 2)
    {
        if (!Col.GenerateFaces(Clump.Geometries.Get(0)))
        {
            OutputDebugStringA("[kdffdll:error:genfaces] Couldn't generate the col.");
            return 4;
        }
    }
    if (Col.Save(DestinationCol, "samp") <= 0)
    {
        OutputDebugStringA("[kdffdll:error:save] Couldn't save the col.");
        return 5;
    }
    return 0;
}

// 0x00002780
int __cdecl AppendColToDff(const char* SourceDff, const char* SourceCol, const char* DestinationDff)
{
    CClump Clump;
    if (Clump.Load(SourceDff) <= 0)
    {
        OutputDebugStringA("[kdffdll:error:read] Could not load the dff file.");
        return 1;
    }
    if (Clump.HasCol)
    {
        OutputDebugStringA("[kdffdll:error:read] File already has a col.");
        return 6;
    }
    int Result = Clump.AppendCol(SourceCol);
    if (Result <= 0)
    {
        char Buffer[513];
        _snprintf(Buffer, 512, "[kdffdll:error:appendcol] Could not append col to file. Error: %d", Result);
        OutputDebugStringA(Buffer);
        return 7;
    }
    if (Clump.Save(DestinationDff) <= 0)
    {
        printf("[kdffdll:error:savedff] Could not save clump to file.");
        return 5;
    }
    return 0;
}

// 0x000028d0
int __cdecl ImportNVCFromDff(const char* SourceDff, const char* NightDff, const char* DestinationDff)
{
    CClump Source, Night;
    if (Source.Load(SourceDff) <= 0)
        return 1;
    if (Night.Load(NightDff) <= 0)
        return 2;
    if (!Source.ReadGeometry())
        return 4;
    if (!Night.ReadGeometry())
        return 5;
    CGeometry* Geometry = Source.Geometries.Get(0);
    CGeometry* NightGeometry = Night.Geometries.Get(0);
    if (!Geometry)
        return 4;
    if (!NightGeometry)
        return 5;
    if (!Geometry->ImportNightColors(NightGeometry))
        return 9;
    if (!Source.RebuildGeometry())
        return 7;
    if (Source.Save(DestinationDff) <= 0)
        return 8;
    return 0;
}

// 0x00002a70
int __cdecl EasyVertexColors(const char* SourceDff, unsigned int DayColor, unsigned int NightColor, float DayX, float DayY, float DayZ, float NightX, float NightY, float NightZ,
                             float Minimum, float Maximum, const char* DestinationDff)
{
    CClump Source, Unused;
    RwColor Day, Night;
    Day.a = 0xff;
    Day.b = static_cast<unsigned char>(DayColor >> 16);
    Day.g = static_cast<unsigned char>(DayColor >> 8);
    Day.r = static_cast<unsigned char>(DayColor);
    Night.a = 0xff;
    Night.b = static_cast<unsigned char>(NightColor >> 16);
    Night.g = static_cast<unsigned char>(NightColor >> 8);
    Night.r = static_cast<unsigned char>(NightColor);
    if (Source.Load(SourceDff) <= 0)
        return 1;
    if (!Source.ReadGeometry())
        return 4;
    CGeometry* Geometry = Source.Geometries.Get(0);
    if (!Geometry)
        return 4;
    CVector DayDirection = {DayX, DayY, DayZ};
    CVector NightDirection = {NightX, NightY, NightZ};
    Geometry->GenerateNormals();
    Geometry->SetColors(&Day, &Night, &DayDirection, &NightDirection, Minimum, Maximum);
    if (!Source.RebuildGeometry())
        return 7;
    if (Source.Save(DestinationDff) <= 0)
        return 8;
    return 0;
}
