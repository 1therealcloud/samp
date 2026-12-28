#include "main.h"
#include "cmdprocs.h"

#include "config.h"
#include "game/debug.h"
#include "game/hooks.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"
#include "gui/scoreboard.h"
#include "net/localplayer.h"

#include <BitStream.h>
#include <DXUT.h>
#include <DXUTgui.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// 0x0011bdd0
const SCRIPT_COMMAND get_car_z_angle = {0x174, "iv"};
// 0x0011bde4
const SCRIPT_COMMAND g_commandGetInterior = {0x77e, "v"};
// 0x0011bdf8
const SCRIPT_COMMAND get_actor_z_angle = {0x172, "iv"};

// 0x001407f0
DWORD g_unused1407F0 = 1;

// 0x00067f50
void cmdDefaultCmdProc(char* params)
{
    if (pNetGame)
    {
        CNetGamePools* pools = pNetGame->m_pPools;
        CPlayerPool* players = pools->m_pPlayerPool;
        players->m_pLocalPlayer->Say(params);
    }
}

// 0x00067f70
void cmdTestDeathWindow(char*)
{
    if (!pDeathWindow)
        return;
    pDeathWindow->AddMessage("Pooper", "Pooper333", 0xffffffff, 0xffffffff, 1);
    pDeathWindow->AddMessage("Pooper", "Pooper", 0xffffffff, 0xffffffff, 5);
    pDeathWindow->AddMessage("Pooper", "Pooper", 0xffffffff, 0xffffffff, 15);
    pDeathWindow->AddMessage("Pooper", "Pooper", 0xffffffff, 0xffffffff, 14);
    pDeathWindow->AddMessage("Pooper", "Pooper", 0xffffffff, 0xffffffff, 2);
    pDeathWindow->AddMessage(0, "PooperPooperPooper0001", 0xffffffff, 0xffffffff, 5);
    pDeathWindow->AddMessage(0, "Pooper", 0xffffffff, 0xffffffff, 255);
    pDeathWindow->AddMessage("Pooper", "PooperPooperPooper0001", 0xffffffff, 0xffffffff, 0);
}

// 0x00068050
void cmdCameraTargetLabels(char*)
{
    g_commandCameraTargetLabels = g_commandCameraTargetLabels == 0;
}

// 0x00068060
void cmdPageSize(char* params)
{
    int size;
    if (!strlen(params) || (size = atoi(params)) < 10 || size > 20)
    {
        if (pChatWindow)
            pChatWindow->AddDebugMessage("pagesize [10-20] (lines)");
        return;
    }
    if (pChatWindow)
        pChatWindow->SetPageSize(size);
    if (g_pConfig)
        g_pConfig->WriteIntValue("pagesize", size, FALSE);
}

// 0x000680e0
void cmdFontSize(char* params)
{
    if (strlen(params))
    {
        int size = atoi(params);
        if (size >= -3 && size <= 5)
        {
            if (g_pConfig)
                g_pConfig->WriteIntValue("fontsize", size, FALSE);
            if (pDefaultFont)
                pDefaultFont->CreateFonts();
            if (pChatWindow)
            {
                pChatWindow->RestoreDeviceObjects();
                pChatWindow->ScrollBarPosFromCurrentPage();
            }
            if (pDeathWindow)
                pDeathWindow->CreateFonts();
            ClientRefreshGuiFonts();
            return;
        }
    }
    if (pChatWindow)
        pChatWindow->AddDebugMessage("Valid fontsize: -3 to 5");
}

// 0x00068190
void cmdNameTagStatus(char*)
{
    if (pNetGame)
        pNetGame->ToggleNameTagStatus();
}

// 0x000681a0
void cmdTimestamp(char*)
{
    CChatWindow* chat = pChatWindow;
    if (chat)
    {
        if (chat->GetTimestamps())
        {
            chat->SetTimestamps(0);
            if (g_pConfig)
                g_pConfig->WriteIntValue("timestamp", 0, FALSE);
        }
        else
        {
            chat->SetTimestamps(1);
            if (g_pConfig)
                g_pConfig->WriteIntValue("timestamp", 1, FALSE);
        }
    }
}

// 0x00068200
void cmdAudioMsg(char*)
{
    if (g_pConfig->GetIntValue("audiomsgoff") == 1)
    {
        g_pConfig->WriteIntValue("audiomsgoff", 0, FALSE);
        if (pChatWindow)
            pChatWindow->AddInfoMessage("Audio messages: On");
    }
    else
    {
        g_pConfig->WriteIntValue("audiomsgoff", 1, FALSE);
        if (pChatWindow)
            pChatWindow->AddInfoMessage("Audio messages: Off");
    }
}

// 0x00068270
void cmdLogUrls(char*)
{
    if (g_pConfig->GetIntValue("logurls") == 1)
    {
        g_pConfig->WriteIntValue("logurls", 0, FALSE);
        if (pChatWindow)
            pChatWindow->AddInfoMessage("URL messages: Off");
    }
    else
    {
        g_pConfig->WriteIntValue("logurls", 1, FALSE);
        if (pChatWindow)
            pChatWindow->AddInfoMessage("URL messages: On");
    }
}

// 0x000682e0
void cmdHudScaleFix(char*)
{
    if (g_hookHudAspectFix)
    {
        g_hookHudAspectFix = 0;
        g_pConfig->WriteIntValue("nohudscalefix", 1, FALSE);
    }
    else
    {
        g_hookHudAspectFix = 1;
        g_pConfig->WriteIntValue("nohudscalefix", 0, FALSE);
    }
}

// 0x000682f0
void cmdMem(char*)
{
    // GTA SA virtual address: 0x008a5a80.
    pChatWindow->AddDebugMessage("Memory: %u", *(DWORD*)0x8a5a80);
}

// 0x00068310
void cmdSetFrameLimit(char* params)
{
    if (strlen(params))
    {
        DWORD value = atoi(params);
        if (value >= 20 && value <= 90)
        {
            pGame->SetFrameLimiter(value);
            if (g_pConfig)
                g_pConfig->WriteIntValue("fpslimit", value, FALSE);
            pChatWindow->AddInfoMessage("-> Frame Limiter: %u", value);
        }
        else
            pChatWindow->AddInfoMessage("-> Frame Limiter: valid amounts are 20-90", value);
    }
}

// 0x000683a0
void cmdHeadMove(char*)
{
    if (pGame)
    {
        if (pGame->m_bHeadMove)
        {
            pGame->SetHeadMovement(FALSE);
            if (g_pConfig)
                g_pConfig->WriteIntValue("disableheadmove", 1, FALSE);
            pChatWindow->AddInfoMessage("-> Head movements disabled");
        }
        else
        {
            pGame->SetHeadMovement(TRUE);
            if (g_pConfig)
                g_pConfig->WriteIntValue("disableheadmove", 0, FALSE);
            pChatWindow->AddInfoMessage("-> Head movements enabled");
        }
    }
}

// 0x00068420
void cmdQuit(char*)
{
    QuitGame();
}

// Native empty callback, not a substitute for missing behavior.
// 0x00068430
void cmdCmpStat(char*) {}

// 0x00068440
void cmdSavePos(char* params)
{
    CPlayerPed* ped = pGame->FindPlayerPed();
    FILE* file;
    DWORD vehicleId;
    float angle;
    char path[260];

    sprintf(path, "%s\\savedpositions.txt", ClientGetDataDirectory());
    file = fopen(path, "a");
    if (!file)
    {
        pChatWindow->AddDebugMessage("I can't open the savepositions.txt file for append.");
        return;
    }

    if (ped->IsInVehicle())
    {
        VEHICLE_TYPE* vehicle = ped->GetGtaVehicle();

        vehicleId = GamePool_Vehicle_GetIndex(vehicle);
        ScriptCommand(&get_car_z_angle, vehicleId, &angle);

        MATRIX4X4* matrix = vehicle->mat;
        fprintf(file, "AddStaticVehicle(%u,%.4f,%.4f,%.4f,%.4f,%u,%u); // %s\n", (int)vehicle->nModelIndex, matrix->pos.X, matrix->pos.Y, matrix->pos.Z, angle, vehicle->byteColor1,
                vehicle->byteColor2, params);

        fclose(file);

        pChatWindow->AddInfoMessage("-> InCar position saved");

        return;
    }

    PED_TYPE* actor = ped->m_pPed;
    ScriptCommand(&get_actor_z_angle, ped->m_dwGTAId, &angle);

    MATRIX4X4* matrix = actor->mat;
    fprintf(file, "AddPlayerClass(%u,%.4f,%.4f,%.4f,%.4f,0,0,0,0,0,0); // %s\n", ped->GetModelIndex(), matrix->pos.X, matrix->pos.Y, matrix->pos.Z, angle, params);

    fclose(file);

    pChatWindow->AddInfoMessage("-> OnFoot position saved");
}

// 0x000685c0
void cmdRawSave(char* params)
{
    CPlayerPed* ped = pGame->FindPlayerPed();
    float angle;
    if (ped->IsInVehicle())
    {
        FILE* file = fopen("rawvehicles.txt", "a");
        if (!file)
        {
            pChatWindow->AddDebugMessage("I can't open the rawvehicles.txt file for append.");
            return;
        }
        VEHICLE_TYPE* vehicle = ped->GetGtaVehicle();
        DWORD vehicleIndex = GamePool_Vehicle_GetIndex(vehicle);
        ScriptCommand(&get_car_z_angle, vehicleIndex, &angle);
        MATRIX4X4* matrix = vehicle->mat;
        fprintf(file, "%u,%.4f,%.4f,%.4f,%.4f,%u,%u ; %s\n", (int)vehicle->nModelIndex, matrix->pos.X, matrix->pos.Y, matrix->pos.Z, angle, (unsigned)vehicle->byteColor1,
                (unsigned)vehicle->byteColor2, params);
        fclose(file);
        pChatWindow->AddDebugMessage("-> InCar pos saved");
    }
    else
    {
        PED_TYPE* backend = ped->m_pPed;
        ScriptCommand(&get_actor_z_angle, ped->m_dwGTAId, &angle);
        char path[260];
        sprintf(path, "%s\\rawpositions.txt", ClientGetDataDirectory());
        FILE* file = fopen(path, "a");
        if (!file)
        {
            pChatWindow->AddDebugMessage("I can't open the rawvehicles.txt file for append.");
            return;
        }
        MATRIX4X4* matrix = backend->mat;
        fprintf(file, "%.4f,%.4f,%.4f,%.4f ; %s\n", matrix->pos.X, matrix->pos.Y, matrix->pos.Z, angle, params);
        fclose(file);
        pChatWindow->AddDebugMessage("-> OnFoot pos saved");
    }
}

// 0x00068740
void cmdPlayerSkin(char* params)
{
    if (!tSettings.bDebug)
        return;
    if (!strlen(params))
    {
        pChatWindow->AddDebugMessage("Usage: player_skin (skin number).");
        return;
    }
    int model = atoi(params);
    if (!pGame->IsGameLoaded())
        return;
    CPlayerPed* ped = pGame->FindPlayerPed();
    if (ped)
        ped->SetModelIndex(model);
}

// 0x000687b0
void cmdCreateVehicle(char* params)
{
    if (!tSettings.bDebug)
        return;

    if (!strlen(params))
    {
        pChatWindow->AddDebugMessage("Usage: /v (vehicle id).");
        return;
    }
    int model = atoi(params);

    if (pGame->IsGameLoaded())
    {
        pGame->RequestModel(model, 2);
        pGame->LoadRequestedModels();

        CPlayerPed* ped = pGame->FindPlayerPed();
        if (ped)
        {
            MATRIX4X4 matrix;
            ped->GetMatrix(&matrix);
            char blank[9] = "";
            sprintf(blank, "TYPE_%d", model);
            CVehicle* vehicle = pGame->NewVehicle(model, matrix.pos.X - 5.0f, matrix.pos.Y - 5.0f, matrix.pos.Z + 1.0f, 0, FALSE);
            vehicle->Add();
            return;
        }
        else
        {
            pChatWindow->AddDebugMessage("I couldn't find the player actor.");
            return;
        }
    }
    else
    {
        pChatWindow->AddDebugMessage("game not loaded.");
    }
}

// 0x000688f0
void cmdSelectVehicle(char*)
{
    if (tSettings.bDebug)
        GameDebugEntity(0, 0, 10);
}

// 0x00068910
void cmdSetWeather(char* params)
{
    if (!strlen(params))
    {
        pChatWindow->AddDebugMessage("Usage: set_weather (weather number)");
        return;
    }
    pGame->SetWorldWeather(atoi(params));
}

// 0x00068960
void cmdSetTime(char* params)
{
    if (!strlen(params))
    {
        pChatWindow->AddDebugMessage("Usage: set_time (hour) (minute)");
        return;
    }
    int hour = 0, minute = 0;
    sscanf(params, "%d%d", &hour, &minute);
    if (hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59)
    {
        pGame->SetWorldTime(hour, minute);
        return;
    }
    pChatWindow->AddDebugMessage("Invalid Time. Use /set_time (hour 0-23) (minute 0-59)");
}

// 0x00068a10
void cmdShowInterior(char*)
{
    int interior;
    ScriptCommand(&g_commandGetInterior, &interior);
    pChatWindow->AddDebugMessage("Current Interior: %u", interior);
}

// 0x00068a40
void cmdToggleObjectLight(char*)
{
    g_commandObjectLighting = g_commandObjectLighting == 0;
}

// 0x00068a60
void cmdDebugLabels(char*)
{
    g_renderShowVehicleInfo = g_renderShowVehicleInfo == 0;
}

// 0x00068a70
void cmdRcon(char* params)
{
    if (!params || !pNetGame)
        return;
    RakNet::BitStream stream;
    BYTE packet = 201;
    stream.Write(packet);
    DWORD length = (DWORD)strlen(params);
    stream.Write(length);
    stream.Write(params, (int)length);
    pNetGame->GetRakClient()->Send(&stream, HIGH_PRIORITY, RELIABLE, 0);
}

// 0x00068b50
void SetupCommands()
{
    pCmdWindow->AddDefaultCmdProc(cmdDefaultCmdProc);
    pCmdWindow->AddCmdProc("quit", cmdQuit);
    pCmdWindow->AddCmdProc("q", cmdQuit);
    pCmdWindow->AddCmdProc("save", cmdSavePos);
    pCmdWindow->AddCmdProc("rs", cmdRawSave);
    pCmdWindow->AddCmdProc("rcon", cmdRcon);
    pCmdWindow->AddCmdProc("mem", cmdMem);
    pCmdWindow->AddCmdProc("fpslimit", cmdSetFrameLimit);
    pCmdWindow->AddCmdProc("pagesize", cmdPageSize);
    pCmdWindow->AddCmdProc("fontsize", cmdFontSize);
    pCmdWindow->AddCmdProc("nametagstatus", cmdNameTagStatus);
    pCmdWindow->AddCmdProc("timestamp", cmdTimestamp);
    pCmdWindow->AddCmdProc("headmove", cmdHeadMove);
    pCmdWindow->AddCmdProc("hudscalefix", cmdHudScaleFix);
    pCmdWindow->AddCmdProc("testdw", cmdTestDeathWindow);
    if (tSettings.bDebug)
    {
        pCmdWindow->AddCmdProc("vsel", cmdSelectVehicle);
        pCmdWindow->AddCmdProc("v", cmdCreateVehicle);
        pCmdWindow->AddCmdProc("vehicle", cmdCreateVehicle);
        pCmdWindow->AddCmdProc("player_skin", cmdPlayerSkin);
        pCmdWindow->AddCmdProc("set_weather", cmdSetWeather);
        pCmdWindow->AddCmdProc("set_time", cmdSetTime);
    }
    pCmdWindow->AddCmdProc("interior", cmdShowInterior);
    pCmdWindow->AddCmdProc("togobjlight", cmdToggleObjectLight);
    pCmdWindow->AddCmdProc("cmpstat", cmdCmpStat);
    pCmdWindow->AddCmdProc("dl", cmdDebugLabels);
    pCmdWindow->AddCmdProc("ctd", cmdCameraTargetLabels);
    pCmdWindow->AddCmdProc("audiomsg", cmdAudioMsg);
    pCmdWindow->AddCmdProc("logurls", cmdLogUrls);
}
