#include "main.h"
#include "game/util.h"
#include "gui/gui.h"

#include <DXUTgui.h>

#include <stdlib.h>
// Native label text uses the CRT calloc/free entries.
#include <string.h>

#if defined(MATCHING)
// the original's merged 0.05f literal sits with the first user
// 0x00117668
const float g_pedDrunkSpeedThreshold = 0.05f;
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

#if defined(MATCHING)
// 0x00001350
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CLabelPool::Draw()
{
    // clang-format off
    __asm {
        sub esp, 0x80
        push edi
        mov edi, ecx
        mov ecx, dword ptr [g_pGame]
        call CGame::GetPlayerPed
        test eax, eax
        mov dword ptr [esp + 0x10], eax
        je L15cc
        mov eax, dword ptr [g_pNetGame]
        test eax, eax
        je L15cc
        mov eax, dword ptr [eax + 0x3de]
        mov ecx, dword ptr [g_deviceLabel]
        test ecx, ecx
        push ebx
        push ebp
        mov ebp, dword ptr [eax + 8]
        mov eax, dword ptr [eax + 0xc]
        push esi
        mov dword ptr [esp + 0x10], eax
        je L139f
        call CLabel::Begin
    L139f:
        lea esi, [edi + 0x19]
        add edi, 0xe800
        mov dword ptr [esp + 0x14], edi
        mov dword ptr [esp + 0x18], 0x800
    L13b4:
        cmp dword ptr [edi], 0
        je L159d
        mov edi, dword ptr [esi - 0x15]
        mov eax, dword ptr [esi - 0x19]
        and edi, 0xff000000
        sub edi, 0xff000000
        neg edi
        sbb edi, edi
        inc edi
        test eax, eax
        je L159d
        cmp byte ptr [eax], 0
        je L159d
        mov bx, word ptr [esi]
        _emit 0x66
        _emit 0x81
        _emit 0xfb
        _emit 0xff
        _emit 0xff // cmp bx, 0xffff
        je L1498
        cmp bx, 0x3ec
        jae L159d
        movzx ecx, bx
        mov eax, dword ptr [ebp + ecx*4 + 0xfd6]
        test eax, eax
        je L159d
        push ebx
        mov ecx, ebp
        call CPlayerPool::GetPlayer
        mov ecx, eax
        call CRemotePlayer::IsActive
        test eax, eax
        je L159d
        push ebx
        mov ecx, ebp
        call CPlayerPool::GetPlayer
        mov ebx, dword ptr [eax + 4]
        test ebx, ebx
        je L159d
        mov ecx, ebx
        call CEntity::GetDistanceToLocalPlayer
        fcomp dword ptr [esi - 5]
        fnstsw ax
        test ah, 0x41
        jp L159d
        lea edx, [esp + 0x2c]
        push edx
        push 8
        mov ecx, ebx
        call CPed::GetBonePosition
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esi - 0x11]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, ebx
        mov dword ptr [esp + 0x28], eax
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esi - 0xd]
        fstp dword ptr [esp + 0x24]
        call CEntity::GetDistanceToCamera
        fmul dword ptr [g_pedDrunkSpeedThreshold]
        fadd dword ptr [esi - 9]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x28]
        jmp L157e
    L1498:
        xor ebx, ebx
        mov bx, word ptr [esi + 2]
        _emit 0x66
        _emit 0x81
        _emit 0xfb
        _emit 0xff
        _emit 0xff // cmp bx, 0xffff
        je L154a
        mov ecx, dword ptr [esp + 0x10]
        push ebx
        call CVehiclePool::DoesExist
        test eax, eax
        je L159d
        mov ecx, dword ptr [esp + 0x10]
        push ebx
        call CVehiclePool::Get
        mov ebx, eax
        test ebx, ebx
        je L159d
        mov ecx, ebx
        call CEntity::GetDistanceToLocalPlayer
        fcomp dword ptr [esi - 5]
        fnstsw ax
        test ah, 0x41
        jp L159d
        lea edx, [esp + 0x50]
        push edx
        mov ecx, ebx
        call CEntity::GetMatrix
        mov eax, dword ptr [esi - 0x11]
        mov ecx, dword ptr [esi - 0xd]
        mov edx, dword ptr [esi - 9]
        mov dword ptr [esp + 0x38], eax
        lea eax, [esp + 0x38]
        mov dword ptr [esp + 0x3c], ecx
        push eax
        lea ecx, [esp + 0x54]
        mov dword ptr [esp + 0x44], edx
        push ecx
        lea edx, [esp + 0x4c]
        push edx
        call GameTransformPoint
        mov eax, dword ptr [esp + 0x50]
        mov ecx, dword ptr [esp + 0x54]
        mov edx, dword ptr [esp + 0x58]
        add esp, 0xc
        mov dword ptr [esp + 0x20], eax
        xor eax, eax
        mov al, byte ptr [esi - 1]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esi - 0x15]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esi - 0x19]
        push eax
        push edi
        push ecx
        push edx
        lea eax, [esp + 0x30]
        push eax
        jmp L1592
    L154a:
        mov ecx, dword ptr [esi - 9]
        mov edx, dword ptr [esi - 0xd]
        mov eax, dword ptr [esi - 0x11]
        push ecx
        mov ecx, dword ptr [esp + 0x20]
        push edx
        push eax
        call CEntity::GetDistanceToPoint
        fcomp dword ptr [esi - 5]
        fnstsw ax
        test ah, 0x41
        jp L159d
        mov ecx, dword ptr [esi - 0x11]
        mov edx, dword ptr [esi - 0xd]
        mov eax, dword ptr [esi - 9]
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x28], eax
    L157e:
        mov edx, dword ptr [esi - 0x15]
        mov eax, dword ptr [esi - 0x19]
        xor ecx, ecx
        mov cl, byte ptr [esi - 1]
        push ecx
        push edi
        push edx
        lea ecx, [esp + 0x2c]
        push eax
        push ecx
    L1592:
        mov ecx, dword ptr [g_deviceLabel]
        call CLabel::Draw
    L159d:
        mov edi, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x18]
        add edi, 4
        add esi, 0x1d
        dec eax
        mov dword ptr [esp + 0x14], edi
        mov dword ptr [esp + 0x18], eax
        jne L13b4
        mov ecx, dword ptr [g_deviceLabel]
        test ecx, ecx
        pop esi
        pop ebp
        pop ebx
        je L15cc
        call CLabel::End
    L15cc:
        pop edi
        add esp, 0x80
        ret
    }
    // clang-format on
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        CPed* local = g_pGame->GetPlayerPed();
        if (!local || !g_pNetGame)
            goto c_end;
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
                CVector offset = entry->position;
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
            }
            // Per-label Draw remains unconditional even when Begin was skipped.
            g_deviceLabel->Draw((CVector*)&position, entry->text, entry->color, shadow, entry->behindWalls);
        }
        if (g_deviceLabel)
            g_deviceLabel->End();
        // the original also emits CRemotePlayer::GetVehicle here, called from nothing
        ((CRemotePlayer*)0)->GetVehicle();
    c_end:;
    }
}
#else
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
            CVector offset = entry->position;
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
        }
        // Per-label Draw remains unconditional even when Begin was skipped.
        g_deviceLabel->Draw((CVector*)&position, entry->text, entry->color, shadow, entry->behindWalls);
    }
    if (g_deviceLabel)
        g_deviceLabel->End();
}
#endif
