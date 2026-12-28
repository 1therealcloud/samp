#include "game/debugscript.h"

#include "game/building_removal.h"
#include "game/game.h"
#include "game/playerped.h"
#include "game/vehicle.h"
#include "gui/chatwindow.h"
#include "main.h"
#include "net/objectpool.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// 0x0018de38
VECTOR vecDebugScriptCameraPosition = {0};
// 0x0018de44
CObjectPool* pDebugScriptObjects = 0;
// 0x0018de48
WORD wDebugScriptObjectCount = 0;

// 0x0009e2f0
char* DebugScript::GetCommandParams(char* line)
{
    char* open = strchr(line, '(');
    char* close = strchr(line, ')');
    if (open && close)
    {
        strncpy(line, open + 1, close - open - 1);
        line[close - open] = 0;
        return line;
    }
    return 0;
}

// 0x0009e340
void DebugScript::CreateObject(const char* params)
{
    if (!params)
        return;
    int model = atoi(strtok((char*)params, ","));
    VECTOR position, rotation;
    position.X = (float)atof(strtok(0, ","));
    position.Y = (float)atof(strtok(0, ","));
    position.Z = (float)atof(strtok(0, ","));
    rotation.X = (float)atof(strtok(0, ","));
    rotation.Y = (float)atof(strtok(0, ","));
    rotation.Z = (float)atof(strtok(0, ","));
    if (pDebugScriptObjects)
    {
        pDebugScriptObjects->New(wDebugScriptObjectCount, model, position, rotation, 599.0f);
        wDebugScriptObjectCount++;
    }
}

// 0x0009e450
void DebugScript::CreateVehicle(const char* params)
{
    if (!params)
        return;
    int model = atoi(strtok((char*)params, ","));
    float x = (float)atof(strtok(0, ",")), y = (float)atof(strtok(0, ",")), z = (float)atof(strtok(0, ","));
    float rotation = (float)atof(strtok(0, ","));
    // both colors are parsed but never applied
    atoi(strtok(0, ","));
    atoi(strtok(0, ","));
    new CVehicle(model, x, y, z, rotation, 0, FALSE);
}

// 0x0009e560
void DebugScript::SetPlayerCameraPos(const char* params)
{
    if (!params)
        return;
    strtok((char*)params, ",");
    float x = (float)atof(strtok(0, ",")), y = (float)atof(strtok(0, ","));
    vecDebugScriptCameraPosition.Z = (float)atof(strtok(0, ","));
    vecDebugScriptCameraPosition.X = x;
    vecDebugScriptCameraPosition.Y = y;
}

// 0x0009e5d0
void DebugScript::RemoveBuildingForPlayer(const char* params)
{
    if (!params)
        return;
    strtok((char*)params, ",");
    int model = atoi(strtok(0, ","));
    float x = (float)atof(strtok(0, ",")), y = (float)atof(strtok(0, ",")), z = (float)atof(strtok(0, ","));
    float radius = (float)atof(strtok(0, ","));
    GameRemoveBuilding(model, x, y, z, radius);
}

// 0x0009e680
void DebugScript::SetPlayerCameraLookAt(const char*) {}

// 0x0009e690
void DebugScript::SetPlayerInterior(const char* params)
{
    if (!params)
        return;
    strtok((char*)params, ",");
    int interior = atoi(strtok(0, ","));
    CPlayerPed* ped = pGame->FindPlayerPed();
    if (ped)
        ped->SetInterior((BYTE)interior, TRUE);
}

// 0x0009e6e0
void DebugScript::ProcessLine(const char* line)
{
    if (!strncmp(line, "CreateObject", 12))
        CreateObject(GetCommandParams((char*)line));
    else if (!strncmp(line, "CreateVehicle", 13) || !strncmp(line, "AddStaticVehicle", 16))
        CreateVehicle(GetCommandParams((char*)line));
    else if (!strncmp(line, "SetPlayerCameraPos", 18))
        SetPlayerCameraPos(GetCommandParams((char*)line));
    else if (!strncmp(line, "SetPlayerCameraLookAt", 21))
        SetPlayerCameraLookAt(GetCommandParams((char*)line));
    else if (!strncmp(line, "RemoveBuildingForPlayer", 23))
        RemoveBuildingForPlayer(GetCommandParams((char*)line));
    else if (!strncmp(line, "SetPlayerInterior", 17))
        SetPlayerInterior(GetCommandParams((char*)line));
}

// 0x0009e7f0
void DebugScript::Initialize(const char* filename)
{
    pGame->SetWorldTime(12, 0);
    pChatWindow->AddDebugMessage("DEBUGSCRIPT: Loading %s", filename);
    pDebugScriptObjects = new CObjectPool;
    FILE* file = fopen(filename, "r");
    if (!file)
    {
        pChatWindow->AddDebugMessage("DEBUGSCRIPT: I can't open %s", filename);
        return;
    }
    char line[MAX_PATH];
    // fgets failure is not checked
    while (!feof(file))
    {
        fgets(line, 256, file);
        ProcessLine(line);
    }
    fclose(file);
    CPlayerPed* ped = pGame->FindPlayerPed();
    if (ped)
        ped->TeleportTo(vecDebugScriptCameraPosition.X, vecDebugScriptCameraPosition.Y, vecDebugScriptCameraPosition.Z);
}
