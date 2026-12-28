#include "main.h"
#include "game/util.h"
#include "gui/gui.h"

#include <DXUTgui.h>

#include <stdlib.h>
// Native label text uses the CRT calloc/free entries.
#include <string.h>

// 0x00001190
CLabelPool::CLabelPool()
{
    for (int id = 0; id < 2048; id++)
    {
        memset(&m_Labels[id], 0, sizeof(TextLabel));
        m_bSlotState[id] = 0;
    }
}

// 0x000015e0
CLabelPool::~CLabelPool()
{
    for (WORD id = 0; id < 2048; id++)
        if (m_bSlotState[id])
            Delete(id);
}

// 0x000011d0
void CLabelPool::New(WORD id, const char* text, DWORD color, float x, float y, float z, float drawDistance, BYTE behindWalls, WORD player, WORD vehicle)
{
    if (id >= 2048)
        return;
    if (m_bSlotState[id])
    {
        if (m_Labels[id].text)
            free(m_Labels[id].text);
        memset(&m_Labels[id], 0, sizeof(TextLabel));
    }
    color = (color << 24) | (color >> 8);
    m_Labels[id].text = (char*)calloc(1, strlen(text) + 1);
    strcpy(m_Labels[id].text, text);
    TextLabel* entry = &m_Labels[id];
    if (strlen(entry->text) < 400)
        ChatPrepareMessage(entry->text, 399);
    entry->color = color;
    entry->position.X = x;
    entry->position.Y = y;
    entry->position.Z = z;
    memcpy(&entry->drawDistance, &drawDistance, 4);
    entry->behindWalls = behindWalls;
    entry->attachedPlayer = player;
    entry->attachedVehicle = vehicle;
    m_bSlotState[id] = 1;
}

// 0x000012e0
BOOL CLabelPool::Delete(WORD id)
{
    if (id >= 2048)
        return FALSE;
    if (!m_bSlotState[id])
        return FALSE;
    if (m_Labels[id].text)
        free(m_Labels[id].text);
    memset(&m_Labels[id], 0, sizeof(TextLabel));
    m_bSlotState[id] = 0;
    return TRUE;
}

// 0x00001350
void CLabelPool::Draw()
{
    CPlayerPed* local = pGame->FindPlayerPed();
    if (!local || !pNetGame)
        return;
    CPlayerPool* players = pNetGame->GetPlayerPool();
    CVehiclePool* vehicles = pNetGame->GetVehiclePool();
    if (pLabel)
        pLabel->Begin();
    for (int id = 0; id < 2048; id++)
    {
        if (!m_bSlotState[id])
            continue;
        TextLabel* entry = &m_Labels[id];
        BOOL shadow = (entry->color & 0xff000000) == 0xff000000;
        if (!entry->text || !*entry->text)
            continue;
        D3DXVECTOR3 position;
        if (entry->attachedPlayer != 0xffff)
        {
            if (!players->GetSlotState(entry->attachedPlayer))
                continue;
            // Native calls the predicate before a separate live lookup.
            if (!players->GetAt(entry->attachedPlayer)->IsActive())
                continue;
            CPlayerPed* ped = players->GetAt(entry->attachedPlayer)->GetPlayerPed();
            if (!ped)
                continue;
            // result unused, but the original references it here
            players->GetAt(entry->attachedPlayer)->GetVehicle();
            if (!(ped->GetDistanceFromLocalPlayerPed() <= entry->drawDistance))
                continue;
            VECTOR bone;
            ped->GetBonePosition(8, &bone);
            position.x = bone.X + entry->position.X;
            position.y = bone.Y + entry->position.Y;
            position.z = bone.Z;
            position.z += ped->GetDistanceToCamera() * 0.05f + entry->position.Z;
        }
        else if (entry->attachedVehicle != 0xffff)
        {
            WORD vehicle = entry->attachedVehicle;
            if (!vehicles->GetSlotState(vehicle))
                continue;
            CVehicle* object = vehicles->GetAt(vehicle);
            if (!object)
                continue;
            if (!(object->GetDistanceFromLocalPlayerPed() <= entry->drawDistance))
                continue;
            MATRIX4X4 matrix;
            object->GetMatrix(&matrix);
            VECTOR offset;
            offset.X = entry->position.X;
            offset.Y = entry->position.Y;
            offset.Z = entry->position.Z;
            VECTOR world;
            GameTransformPoint(&world, &matrix, &offset);
            position.x = world.X;
            position.y = world.Y;
            position.z = world.Z;
            pLabel->Draw((VECTOR*)&position, entry->text, entry->color, shadow, entry->behindWalls);
            continue;
        }
        else
        {
            if (!(local->GetDistanceFromPoint(entry->position.X, entry->position.Y, entry->position.Z) <= entry->drawDistance))
                continue;
            position.x = entry->position.X;
            position.y = entry->position.Y;
            position.z = entry->position.Z;
            pLabel->Draw((VECTOR*)&position, entry->text, entry->color, shadow, entry->behindWalls);
            continue;
        }
        // Per-label Draw remains unconditional even when Begin was skipped.
        pLabel->Draw((VECTOR*)&position, entry->text, entry->color, shadow, entry->behindWalls);
    }
    if (pLabel)
        pLabel->End();
}
