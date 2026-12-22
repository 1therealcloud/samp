#include "DffFormatDll/clump.h"
#include "DffFormatDll/collision.h"

#include <direct.h>

#include <stdio.h>
#include <string.h>
#include <windows.h>

// Addresses are those of kdff.exe.

#pragma pack(push, 1)
struct CommandLine
{
    unsigned char Mode;
    char Dff[261], Other[261], Output[261], GenerationMode[65];
};
#pragma pack(pop)

// 0x00012f20
CommandLine Options;

// 0x00003a50
void ReadQuoted(const char* Input, char* Output)
{
    while (*Input != '"')
        ++Input;
    ++Input;
    while (*Input && *Input != '"')
        *Output++ = *Input++;
    *Output = 0;
}

// 0x00003a90
void ReadValue(const char* Input, char* Output)
{
    while (*Input == ' ')
        ++Input;
    if (*Input)
    {
        if (*Input == '"')
        {
            ReadQuoted(Input, Output);
            return;
        }
        while (*Input)
        {
            if (*Input == ' ' || *Input == '-' || *Input == '/')
                break;
            *Output++ = *Input++;
        }
    }
    *Output = 0;
}

// 0x00003af0
void ParseCommandLine()
{
    const char* Input = GetCommandLineA();
    memset(&Options, 0, sizeof(Options));
    while (*Input)
    {
        if (*Input == '-' || *Input == '/')
        {
            ++Input;
            switch (*Input)
            {
                case 'a':
                    Options.Mode = 2;
                    break;
                case 'i':
                    Options.Mode = 1;
                    break;
                case 'p':
                    Options.Mode = 6;
                    break;
                case 'v':
                    Options.Mode = 7;
                    break;
                case 'g':
                    Options.Mode = 4;
                    ReadValue(++Input, Options.GenerationMode);
                    break;
                case 'd':
                    ReadValue(++Input, Options.Dff);
                    break;
                case 'c':
                case 'n':
                    ReadValue(++Input, Options.Other);
                    break;
                case 'o':
                    ReadValue(++Input, Options.Output);
                    break;
            }
        }
        ++Input;
    }
}

// 0x00003bd0
bool ChangeExtension(const char* FileName, char* Output, const char* Extension)
{
    char Path[264];
    strcpy(Path, FileName);
    char* Dot = strrchr(Path, '.');
    if (!Dot)
        return false;
    *Dot = 0;
    sprintf(Output, "%s.%s", Path, Extension);
    return true;
}

// 0x00003c60
void Usage()
{
    printf("[usage] Modes: -i (info) -a (append col) -p (process all) -v (night vertex)\n");
    printf("[usage] Modes: -g [mode] (generate col for dff) -g modes: empty, box, mesh\n");
    printf("[usage] Input: -d [dff file] -c [collision file] (col ver3) -o [output file]\n");
    printf("[usage] Example (append col to dff):  kdff.exe -a -d MyHouse.dff -c MyHouse.col -o MyHouseC.dff\n");
    printf("[usage] Example (show info for dff):  kdff.exe -i -d MyHouse.dff\n");
    printf("[usage] Example (generate empty col): kdff.exe -g empty -d MyHouse.dff -o MyHouse.col\n");
    printf("[usage] Example (import NVC from -n): kdff.exe -v -d MyHouseDT.dff -n MyHouseNT.dff -o MyHouseNVC.dff\n");
    printf("[usage] Example (all in current dir): kdff.exe -p (process *.dff in cwd and attach *.col)\n");
}

// 0x00003eb0
int ProcessFile(const char* Dff, const char* Col)
{
    CClump Clump;
    if (Clump.Load(Dff) <= 0)
    {
        printf("[error] Could not load the dff file: %s\n", Dff);
        return 0;
    }
    if (Clump.HasCol)
    {
        printf("[error] File already has a collision: %s\n", Dff);
        return 0;
    }
    int Result = Clump.AppendCol(Col);
    if (Result <= 0)
    {
        printf("[error] Could not append col to file: %s error: %d\n", Col, Result);
        return 0;
    }
    if (Clump.Save(Dff) <= 0)
    {
        printf("[error] Could not save clump to file: %s\n", Dff);
        return 0;
    }
    return 1;
}

// 0x00004010
void ProcessAll()
{
    char Directory[264], Col[264];
    getcwd(Directory, 260);
    int Count = 0;
    WIN32_FIND_DATAA Data;
    HANDLE Find = FindFirstFileA("*.dff", &Data);
    if (Find != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(Data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                ChangeExtension(Data.cFileName, Col, "col");
                ProcessFile(Data.cFileName, Col);
                ++Count;
            }
        }
        while (FindNextFileA(Find, &Data));
        FindClose(Find);
    }
    printf("[info] Processed %d files", Count);
}

// 0x000040d0
void Append()
{
    CClump Clump;
    if (Clump.Load(Options.Dff) <= 0)
    {
        printf("[error] Could not load the dff file: %s\n", Options.Dff);
        return;
    }
    if (Clump.HasCol)
    {
        printf("[error] File already has a collision: %s\n", Options.Dff);
        return;
    }
    int Result = Clump.AppendCol(Options.Other);
    if (Result <= 0)
    {
        printf("[error] Could not append col to file: %s error: %d\n", Options.Other, Result);
        return;
    }
    if (Clump.Save(Options.Output) <= 0)
    {
        printf("[error] Could not save clump to file: %s\n", Options.Output);
        return;
    }
    printf("[success] Model file was appended with collision data\n");
}

// 0x00004200
void Info()
{
    CClump Clump;
    if (Clump.Load(Options.Dff) <= 0)
    {
        printf("[error] Could not load the dff file: %s\n", Options.Dff);
        return;
    }
    Clump.ReadFrames();
    Clump.ReadGeometry();
    if (Clump.HasCol)
        printf("[info] File has a collision\n");
    else
        printf("[info] File doesn't have a collision\n");
}

// 0x000042f0
void ImportNightColors()
{
    CClump Source, Night;
    if (Source.Load(Options.Dff) <= 0)
    {
        printf("[error] Could not load the dff(1) file: %s\n", Options.Dff);
        return;
    }
    if (Night.Load(Options.Other) <= 0)
    {
        printf("[error] Could not load the dff(2) file: %s\n", Options.Other);
        return;
    }
    if (!Source.ReadGeometry())
    {
        printf("[error] Could read geometry of dff(1): %s\n", Options.Dff);
        return;
    }
    if (!Night.ReadGeometry())
    {
        printf("[error] Could read geometry of dff(2): %s\n", Options.Other);
        return;
    }
    CGeometry* Geometry = Source.Geometries.Get(0);
    CGeometry* NightGeometry = Night.Geometries.Get(0);
    if (!Geometry)
    {
        printf("[error] Could read geometry of dff(1): %s\n", Options.Dff);
        return;
    }
    if (!NightGeometry)
    {
        printf("[error] Could read geometry of dff(2): %s\n", Options.Other);
        return;
    }
    if (!Geometry->ImportNightColors(NightGeometry))
    {
        printf("[error] failed to copy vertex colors.\n");
        return;
    }
    if (!Source.RebuildGeometry())
    {
        printf("[error] couldn't rebuild the geometry list.\n");
        return;
    }
    if (Source.Save(Options.Output) <= 0)
    {
        printf("[error] Could not save clump to file: %s\n", Options.Output);
        return;
    }
}

// 0x00004500
void GenerateEmptyCol()
{
    CClump Clump;
    CColModel Col;
    if (Clump.Load(Options.Dff) <= 0)
    {
        printf("[error] Could not load the dff file: %s\n", Options.Dff);
        return;
    }
    if (!Clump.ReadGeometry())
    {
        printf("[error] Couldn't read the geometry for: %s\n", Options.Dff);
        return;
    }
    if (!Col.GenerateEmpty(Clump.Geometries.Get(0)))
    {
        printf("[error] Couldn't generate the col");
        return;
    }
    if (Col.Save(Options.Output, "samp") <= 0)
    {
        printf("[error] Could not save col to file: %s\n", Options.Output);
        return;
    }
}

// 0x00004700
void GenerateBoxCol()
{
    CClump Clump;
    CColModel Col;
    if (Clump.Load(Options.Dff) <= 0)
    {
        printf("[error] Could not load the dff file: %s\n", Options.Dff);
        return;
    }
    if (!Clump.ReadGeometry())
    {
        printf("[error] Couldn't read the geometry for: %s\n", Options.Dff);
        return;
    }
    if (!Col.GenerateBox(Clump.Geometries.Get(0)))
    {
        printf("[error] Couldn't generate the col");
        return;
    }
    if (Col.Save(Options.Output, "samp") <= 0)
    {
        printf("[error] Could not save col to file: %s\n", Options.Output);
        return;
    }
}

// 0x00004900
void GenerateMeshCol()
{
    CClump Clump;
    CColModel Col;
    if (Clump.Load(Options.Dff) <= 0)
    {
        printf("[error] Could not load the dff file: %s\n", Options.Dff);
        return;
    }
    if (!Clump.ReadGeometry())
    {
        printf("[error] Couldn't read the geometry for: %s\n", Options.Dff);
        return;
    }
    if (!Col.GenerateFaces(Clump.Geometries.Get(0)))
    {
        printf("[error] Couldn't generate the col");
        return;
    }
    if (Col.Save(Options.Output, "samp") <= 0)
    {
        printf("[error] Could not save col to file: %s\n", Options.Output);
        return;
    }
}

// 0x00004b00
int main()
{
    ParseCommandLine();
    if (Options.Mode == 2)
    {
        if (strlen(Options.Dff) && strlen(Options.Other) && strlen(Options.Output))
        {
            Append();
            return 0;
        }
    }
    else if (Options.Mode == 6)
    {
        ProcessAll();
        return 0;
    }
    else if (Options.Mode == 1)
    {
        if (strlen(Options.Dff))
        {
            Info();
            return 0;
        }
    }
    else if (Options.Mode == 7)
    {
        if (strlen(Options.Dff) && strlen(Options.Other) && strlen(Options.Output))
        {
            ImportNightColors();
            return 0;
        }
    }
    else if (Options.Mode == 4)
    {
        if (strlen(Options.GenerationMode) && strlen(Options.Output) && strlen(Options.Dff))
        {
            if (!stricmp(Options.GenerationMode, "empty"))
            {
                GenerateEmptyCol();
                return 0;
            }
            if (!stricmp(Options.GenerationMode, "box"))
            {
                GenerateBoxCol();
                return 0;
            }
            if (!stricmp(Options.GenerationMode, "mesh"))
            {
                GenerateMeshCol();
                return 0;
            }
        }
    }
    Usage();
    return 0;
}
