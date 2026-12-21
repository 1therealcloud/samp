#include "main.h"
#include "game/util.h"
#include "gui/gui.h"

#include <DXUTgui.h>

#include <stdlib.h>
// Native label text uses the CRT calloc/free entries.
#include <string.h>

#if defined(MATCHING)
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_pedDrunkSpeedThreshold@@3MB=__real@3d4ccccd")
#define g_pedDrunkSpeedThreshold (0.05f)
#endif

// 0x00001190
CLabelPool::CLabelPool()
{
    for (int id = 0; id < 2048; id++)
    {
        memset(&labels[id], 0, sizeof(TextLabel));
        active[id] = 0;
    }
}

// 0x000015e0
CLabelPool::~CLabelPool()
{
    for (WORD id = 0; id < 2048; id++)
        if (active[id])
            Delete(id);
}

// 0x000011d0
void CLabelPool::Create(WORD id, const char* text, DWORD color, float x, float y, float z, float drawDistance, BYTE behindWalls, WORD player, WORD vehicle)
{
    if (id >= 2048)
        return;
    if (active[id])
    {
        if (labels[id].text)
            free(labels[id].text);
        memset(&labels[id], 0, sizeof(TextLabel));
    }
    color = (color << 24) | (color >> 8);
    labels[id].text = (char*)calloc(1, strlen(text) + 1);
    strcpy(labels[id].text, text);
    TextLabel* entry = &labels[id];
    if (strlen(entry->text) < 400)
        ChatPrepareMessage(entry->text, 399);
    entry->color = color;
    entry->position.x = x;
    entry->position.y = y;
    entry->position.z = z;
    memcpy(&entry->drawDistance, &drawDistance, 4);
    entry->behindWalls = behindWalls;
    entry->attachedPlayer = player;
    entry->attachedVehicle = vehicle;
    active[id] = 1;
}

// 0x000012e0
BOOL CLabelPool::Delete(WORD id)
{
    if (id >= 2048)
        return FALSE;
    if (!active[id])
        return FALSE;
    if (labels[id].text)
        free(labels[id].text);
    memset(&labels[id], 0, sizeof(TextLabel));
    active[id] = 0;
    return TRUE;
}

// 0x00001350
void CLabelPool::Draw()
{
    CPed* local = g_pGame->GetPlayerPed();
    if (!local || !g_pNetGame)
        return;
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->GetPlayerPool();
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->GetVehiclePool();
    if (g_deviceLabel)
        g_deviceLabel->Begin();
    for (int id = 0; id < 2048; id++)
    {
        if (!active[id])
            continue;
        TextLabel* entry = &labels[id];
        BOOL shadow = (entry->color & 0xff000000) == 0xff000000;
        if (!entry->text || !*entry->text)
            continue;
        D3DXVECTOR3 position;
        if (entry->attachedPlayer != 0xffff)
        {
            if (!players->IsConnected(entry->attachedPlayer))
                continue;
            // Native calls the predicate before a separate live lookup.
            if (!players->GetPlayer(entry->attachedPlayer)->IsActive())
                continue;
            CPed* ped = players->GetPlayer(entry->attachedPlayer)->GetPed();
            if (!ped)
                continue;
            // result unused, but the original references it here
            players->GetPlayer(entry->attachedPlayer)->GetVehicle();
            if (!(ped->GetDistanceToLocalPlayer() <= entry->drawDistance))
                continue;
            CVector bone;
            ped->GetBonePosition(8, &bone);
            position.x = bone.x + entry->position.x;
            position.y = bone.y + entry->position.y;
            position.z = bone.z;
            position.z += ped->GetDistanceToCamera() * g_pedDrunkSpeedThreshold + entry->position.z;
        }
        else if (entry->attachedVehicle != 0xffff)
        {
            WORD vehicle = entry->attachedVehicle;
            if (!vehicles->DoesExist(vehicle))
                continue;
            CVehicle* object = vehicles->Get(vehicle);
            if (!object)
                continue;
            if (!(object->GetDistanceToLocalPlayer() <= entry->drawDistance))
                continue;
            CMatrix matrix;
            object->GetMatrix(&matrix);
            CVector offset;
            offset.x = entry->position.x;
            offset.y = entry->position.y;
            offset.z = entry->position.z;
            CVector world;
            GameTransformPoint(&world, &matrix, &offset);
            position.x = world.x;
            position.y = world.y;
            position.z = world.z;
            g_deviceLabel->Draw((CVector*)&position, entry->text, entry->color, shadow, entry->behindWalls);
            continue;
        }
        else
        {
            if (!(local->GetDistanceToPoint(entry->position.x, entry->position.y, entry->position.z) <= entry->drawDistance))
                continue;
            position.x = entry->position.x;
            position.y = entry->position.y;
            position.z = entry->position.z;
            g_deviceLabel->Draw((CVector*)&position, entry->text, entry->color, shadow, entry->behindWalls);
            continue;
        }
        // Per-label Draw remains unconditional even when Begin was skipped.
        g_deviceLabel->Draw((CVector*)&position, entry->text, entry->color, shadow, entry->behindWalls);
    }
    if (g_deviceLabel)
        g_deviceLabel->End();
}
