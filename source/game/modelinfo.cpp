#include "main.h"
#include "game/game.h"

#include "game/custommodels.h"
#include "game/hooks.h"
#include "game/util.h"
#include "gui/gui.h"

#include <stdlib.h>
#include <string.h>

// 0x000a7560
BOOL GamePatchModelInfoReferences()
{
    for (int i = 0; i != 707; i++)
    {
        BYTE* address;
        BYTE opcode;
        if (g_gameVersion == 1)
        {
            address = (BYTE*)g_gameModelReferencePatchesUS[i].address;
            opcode = g_gameModelReferencePatchesUS[i].opcode;
        }
        else
        {
            address = (BYTE*)g_gameModelReferencePatchesEU[i].address;
            opcode = g_gameModelReferencePatchesEU[i].opcode;
        }
        if (opcode == *address)
        {
            if (opcode == 0x8b || opcode == 0x89 || opcode == 0x39)
            {
                UnFuck(address + 3, 4);
                *(void***)(address + 3) = g_gameModelInfoTable;
            }
            else if (opcode == 0xbe || opcode == 0xbf)
            {
                UnFuck(address + 1, 4);
                *(void***)(address + 1) = g_gameModelInfoTable;
            }
        }
    }
    g_gameUseCustomModelInfo = 1;
    return TRUE;
}

// 0x000a75f0
BOOL GameInitializeCustomModelInfo()
{
#if defined(MATCHING)
    // native clears both banks with one memset over the adjacent arrays
    memset(g_gameCustomModelPrefix, 0, 0xffff * 4);
#else
    memset(g_gameCustomModelPrefix, 0, sizeof(g_gameCustomModelPrefix));
    memset(g_gameCustomModelInfo, 0, sizeof(g_gameCustomModelInfo));
#endif
    // GTA SA virtual address: original model-info array 0x00a9b0c8, exactly 20000 entries
    memcpy(g_gameModelInfoTable, (const void*)0xa9b0c8, 20000 * 4);
    GamePatchModelInfoReferences();
    GameInstallModelInfoHook();
    return TRUE;
}

// 0x000a7630
void* __stdcall GameGetModelInfo(int model)
{
    if (g_gameUseCustomModelInfo)
        return g_gameModelInfoTable[model];
    if (model >= 0 && model <= 20000)
        return ((void**)0xa9b0c8)[model];
    return 0;
}

// 0x000a7670
void* GameClonePedModelInfo(int base, int model)
{
    void* copy = calloc(0x44, 1);
    void* source = GameGetModelInfo(base);
    if (source && GameIsPedModel(base))
    {
        memcpy(copy, source, 0x44);
        g_gameModelInfoTable[model] = copy;
        return copy;
    }
    // Native validation failure leaks the allocation.
    return 0;
}

// 0x000a76c0
void* GameCloneObjectModelInfo(int base, int model)
{
    void* existing = g_gameModelInfoTable[model];
    if (existing)
        return existing;
    void* copy = calloc(0x20, 1);
    void* source = GameGetModelInfo(base);
    if (source && GameIsObjectModelInfo(source))
    {
        memcpy(copy, source, 0x20);
        g_gameModelInfoTable[model] = copy;
        return copy;
    }
    return 0;
}

// 0x000a7720
void GameFreeModelInfo(int model)
{
    void* info = g_gameModelInfoTable[model];
    if (info)
    {
        free(info);
        g_gameModelInfoTable[model] = 0;
    }
}

// 0x000a7750
bool GameAttachModelTxd(int model, const char* name, const char* path)
{
    int index = GameTxdFind(name);
    if (index != -1)
        GameSetModelTxd(model, index);
    else
    {
        index = GameTxdAdd(name);
        if (GameFileExists(path))
        {
            GameTxdLoad(index, path);
            GameSetModelTxd(model, index);
        }
        else
            return false;
    }
    GameTxdPush();
    GameTxdSetCurrent(index);
    return true;
}

// 0x000a77c0
BOOL GameRegisterCustomPed(int base, int model, const char* name, const char* dff, const char* txd)
{
    if (GameClonePedModelInfo(base, model) && GameAttachModelTxd(model, name, txd))
    {
        void* clump = GameLoadPedDff(dff);
        if (clump)
        {
            GamePublishPedClump(model, clump);
            return TRUE;
        }
    }
    return FALSE;
}

// 0x000a7820
BOOL GameRegisterCustomObject(int base, int model, const char* name, const char* dff, const char* txd)
{
    g_gameLoadingCustomModel = model;
    if (GameCloneObjectModelInfo(base, model))
    {
        if (GameAttachModelTxd(model, name, txd))
        {
            if (GameLoadObjectDff(dff, model))
                return TRUE;
            if (g_pChat)
                g_pChat->AddDebugMessage("[error] Failed to load model ID: %d", model);
        }
        else
        {
            if (g_pChat)
                g_pChat->AddDebugMessage("[error] Failed to load texture for model ID: %d", model);
        }
    }
    return FALSE;
}

// 0x000a78b0
DWORD __cdecl GameReadCustomCollision(void* stream, DWORD length)
{
    if (length > 0x40000)
        return 0;
    BYTE* data = (BYTE*)calloc(1, length);
    GameReadStream(stream, data, length);
    if (*(DWORD*)data != 0x334c4f43)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customCollisionWrongType);
        free(data);
        return 0;
    }
    void* collision = GameCreateCollisionModel();
    if (collision)
    {
        if (GameLoadCollisionData(data, length, collision))
        {
            GameSetModelCollision(g_gameLoadingCustomModel, collision);
            free(data);
            return 1;
        }
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customCollisionLoadFailed);
    }
    else if (g_pChat)
        g_pChat->AddDebugMessage(g_customCollisionAllocationFailed);
    free(data);
    return 0;
}

// 0x000a7980
void GameRegisterCustomCollisionPlugin()
{
    GameRwRegisterClumpPlugin(0x253f2ff);
    GameRwRegisterClumpPluginStream(0x253f2ff, (DWORD)GameReadCustomCollision);
}
