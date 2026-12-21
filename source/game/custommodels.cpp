#include "game/custommodels.h"

#include "config.h"
#include "filechecks.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/modelfile.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/netgame.h"
#include "net/netrpc.h"

#include <Alloc.h>
#include <BitStream.h>
#include <LzmaDec.h>
#include <LzmaLib.h>
#include <RakClientInterface.h>
#if defined(DL_BUILD)
#define CURL_STATICLIB
#include <curl/curl.h>
#endif // DL_BUILD

#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <static_assert.h>
#if !defined(MATCHING)
// 0x00117d30
const char g_customDownloadWriteMode[] = "wb";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_customDownloadWriteMode@@3QBDB=??_C@_02GMLFBBN@wb?$AA@")
#define g_customDownloadWriteMode "wb"
#endif
#if !defined(MATCHING)
// 0x00118e1c
const char g_customDownloadReadMode[] = "rb";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_customDownloadReadMode@@3QBDB=??_C@_02JDPG@rb?$AA@")
#define g_customDownloadReadMode "rb"
#endif
#if !defined(MATCHING)
// 0x0011ed68
const char g_customCollisionAllocationFailed[] = "[Error] model loader failed to allocated a new col.";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_customCollisionAllocationFailed@@3QBDB=??_C@_0DE@GEKLAHPO@?$FLError?$FN?5model?5loader?5failed?5to?5a@")
#define g_customCollisionAllocationFailed "[Error] model loader failed to allocated a new col."
#endif
#if !defined(MATCHING)
// 0x0011ed9c
const char g_customCollisionLoadFailed[] = "[Error] model loader failed to load col.";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_customCollisionLoadFailed@@3QBDB=??_C@_0CJ@MFNDGHHO@?$FLError?$FN?5model?5loader?5failed?5to?5l@")
#define g_customCollisionLoadFailed "[Error] model loader failed to load col."
#endif
#if !defined(MATCHING)
// 0x0011edc8
const char g_customCollisionWrongType[] = "[Error] not a COL3 collision";
#else
// the original only has the pooled literal
#pragma comment(linker, "/alternatename:?g_customCollisionWrongType@@3QBDB=??_C@_0BN@FDMFBEEK@?$FLError?$FN?5not?5a?5COL3?5collision?$AA@")
#define g_customCollisionWrongType "[Error] not a COL3 collision"
#endif


extern CCustomModels* g_customModels;
// 0x00156b44
CCustomModels* g_customDownloadManager = 0;

#if defined(DL_BUILD)
#endif // DL_BUILD
#if !defined(MATCHING)
// 0x00117d60
const int g_customRequestDffRpc = 181;
#endif
#if !defined(MATCHING)
// 0x00117d5c
const int g_customRequestTxdRpc = 182;
#endif
#if !defined(MATCHING)
// 0x00117d64
const int g_customRequestsCompleteRpc = 184;
#endif

// 0x0000b990
void CCustomModels::ClearTransferStorage()
{
    memset(nativeState + 0x21a, 0, 0x11e);
    for (int i = 0; i < 0xd20; ++i)
        nativeState[0x133d + i] = 0;
}

// 0x0000b9c0
DWORD CCustomModels::SanitizeCacheHost(char* output, DWORD capacity, const char* host)
{
    DWORD length = strlen(host);
    DWORD i = 0, written = 0;
    for (; i != length; i++)
    {
        if (!capacity)
            break;
        char c = host[i];
        if (c == '.' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
        {
            output[written] = c;
            capacity--;
            written++;
        }
    }
    output[written] = 0;
    return written;
}

// 0x0000ba40
void CCustomModels::Initialize()
{
    if (nativeState[0])
        return;
    GameInitializeCustomModelInfo();
    GameRegisterCustomCollisionPlugin();
    _snprintf((char*)nativeState + 0x106, 260, "%s\\local", ClientGetCacheDirectory());
    char host[26];
    memset(host, 0, sizeof(host));
    SanitizeCacheHost(host, 25, (const char*)((CNetGame*)g_pNetGame)->nativeState + 0x30);
    _snprintf((char*)nativeState + 1, 260, "%s\\%s.%d", ClientGetCacheDirectory(), host, *(int*)(((CNetGame*)g_pNetGame)->nativeState + 0x235));
    if (!GameFileExists((char*)nativeState + 1))
        CreateDirectoryA((char*)nativeState + 1, 0);
    nativeState[0] = 1;
    *(DWORD*)(nativeState + 0x20b) = 2;
}

// 0x0000bb10
bool CCustomModels::IsDffCached(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s/0x%X.dff", (char*)this + 9, hash);
    if (GameFileExists(path))
        return true;
    _snprintf(path, 260, "%s/0x%X.dff", (char*)this + 0x10e, hash);
    return GameFileExists(path) ? true : false;
}

// 0x0000bba0
bool CCustomModels::IsTxdCached(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s/0x%X.txd", (char*)this + 9, hash);
    if (GameFileExists(path))
        return true;
    _snprintf(path, 260, "%s/0x%X.txd", (char*)this + 0x10e, hash);
    return GameFileExists(path) ? true : false;
}

// 0x0000bc30
void CCustomModels::WriteDownload(CustomModelDownload* download, const void* data, DWORD length)
{
    if (!download)
        download = (CustomModelDownload*)(nativeState + 0x21a);
    if (!download->file)
        return;
    download->crc = CustomModelCrc(download->crc, data, length);
    fwrite(data, 1, length, (FILE*)download->file);
    download->downloaded += length;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 1, download->downloaded, 0, -1, 0);
}

// 0x0000bca0
int CCustomModels::FindWorkerByFile(void* file)
{
    for (int i = 0; i != 6; ++i)
        if (*(void**)(nativeState + 0x144f + i * 0x230) == file)
            return i;
    return -1;
}

// 0x0000bcd0
DWORD __cdecl CustomModelDownloadWrite(void* data, DWORD size, DWORD count, void* download)
{
    CCustomModels* manager = g_customDownloadManager;
    if (manager && download)
        manager->WriteDownload((CustomModelDownload*)download, data, size * count);
    return size * count;
}

// 0x0000bd10
void CCustomModels::StopWorkers()
{
    for (int i = 0; i < 6; ++i)
        nativeState[0x1344 + i * 0x230] = 1;
    nativeState[0x133c] = 0;
}

// 0x0000bd40
bool CCustomModels::PauseReadyWorker()
{
    BYTE* state = (BYTE*)this;
    if (!state[0x1344])
        return false;
    int i = 0;
    BYTE* worker = nativeState + 0x1341;
    for (; i < 6; ++i, worker += 0x230)
    {
        BYTE active = worker[2];
        if (active && !worker[0])
        {
            BYTE paused = worker[1];
            if (!paused)
            {
                nativeState[0x1342 + i * 0x230] = 1;
                return true;
            }
        }
    }
    return false;
}

// 0x0000bd90
void CCustomModels::ResumeReadyWorker()
{
    if (!nativeState[0x133c])
        return;
    int i = 0;
    BYTE* worker = nativeState + 0x1341;
    for (; i < 6; ++i, worker += 0x230)
    {
        BYTE active = worker[2];
        if (active && !worker[0])
        {
            BYTE paused = worker[1];
            if (paused)
            {
                nativeState[0x1342 + i * 0x230] = 0;
                return;
            }
        }
    }
}

// 0x0000bde0
int CCustomModels::CountReadyWorkers()
{
    BYTE* state = (BYTE*)this;
    int count = 0;
    for (int i = 0; i < 6; ++i)
    {
        BYTE* worker = state + 0x1349 + i * 0x230;
        if (worker[2] && !worker[0] && !worker[1])
            ++count;
    }
    return count;
}

// 0x0000beb0
DWORD CCustomModels::CountEnabledActiveWorkers()
{
    CustomModelWorker* workers = (CustomModelWorker*)(nativeState + 0x133d);
    DWORD count = 0;
    for (int i = 0; i < 6; ++i)
        if (workers[i].enabled && workers[i].active)
            ++count;
    return count;
}

// 0x0000bf40
DWORD CCustomModels::CountEnabledPausedWorkers()
{
    CustomModelWorker* workers = (CustomModelWorker*)(nativeState + 0x133d);
    DWORD count = 0;
    for (int i = 0; i < 6; ++i)
        if (workers[i].enabled && workers[i].paused)
            ++count;
    return count;
}

// 0x0000bfd0
bool CCustomModels::VerifyTxd(const char* filename, DWORD hash)
{
    CTxdFile file;
    if (!file.LoadFile(filename))
    {
        g_pChat->AddInfoMessage("[warning] Could not verify 0x%X.txd. Error(%d) Deleting..", hash, file.GetError());
        return false;
    }
    if (file.GetTextureCount() > 1024)
    {
        g_pChat->AddInfoMessage("[warning] Too many textures in 0x%X.txd. (%u) Deleting..", hash, file.GetTextureCount());
        return false;
    }
#if defined(MATCHING)
    // the original also emits the CModelFileChunk getters here, their user is unknown
    if (0)
        file.root->GetType(), file.root->GetLength();
#endif
    return true;
}

// 0x0000c0b0
DWORD CCustomModels::ParseCacheHash(const char* filename)
{
    if (filename[0] != '0' || filename[1] != 'x')
        return 0;
    char digits[12];
    strncpy(digits, filename + 2, 8);
    return strtoul(digits, 0, 16);
}

// Cache mutation and manifest completion stay with the same manager class.
// 0x0000c100
BOOL CCustomModels::DeleteCachedDff(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s\\0x%X.dff", (char*)this + 9, hash);
    return DeleteFileA(path);
}

// 0x0000c140
BOOL CCustomModels::DeleteCachedTxd(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s\\0x%X.txd", (char*)this + 9, hash);
    return DeleteFileA(path);
}

// 0x0000c180
BOOL CCustomModels::DeleteTemporaryFile(const char* filename)
{
    char path[264];
    _snprintf(path, 260, "%s\\%s", (char*)this + 9, filename);
    return DeleteFileA(path);
}

// 0x0000c1c0
BOOL CCustomModels::LoadPedModel(DWORD base, DWORD model, DWORD dffHash, DWORD txdHash)
{
    char name[28], txd[264], dff[264];
    sprintf(name, "%X", txdHash);
    sprintf(dff, "%s\\0x%X.dff", (char*)nativeState + 1, dffHash);
    if (!GameFileExists(dff))
    {
        sprintf(dff, "%s\\0x%X.dff", (char*)nativeState + 0x106, dffHash);
        if (!GameFileExists(dff))
            return FALSE;
    }
    sprintf(txd, "%s\\0x%X.txd", (char*)nativeState + 1, txdHash);
    if (!GameFileExists(txd))
    {
        sprintf(txd, "%s\\0x%X.txd", (char*)nativeState + 0x106, txdHash);
        if (!GameFileExists(txd))
            return FALSE;
    }
    if (!GameRegisterCustomPed(base, model, name, dff, txd))
        return FALSE;
    return TRUE;
}

// 0x0000c2e0
BOOL CCustomModels::LoadObjectModel(DWORD base, DWORD model, DWORD dffHash, DWORD txdHash)
{
    char name[28], txd[264], dff[264];
    sprintf(name, "%X", txdHash);
    sprintf(dff, "%s\\0x%X.dff", (char*)nativeState + 1, dffHash);
    if (!GameFileExists(dff))
    {
        sprintf(dff, "%s\\0x%X.dff", (char*)nativeState + 0x106, dffHash);
        if (!GameFileExists(dff))
            return FALSE;
    }
    sprintf(txd, "%s\\0x%X.txd", (char*)nativeState + 1, txdHash);
    if (!GameFileExists(txd))
    {
        sprintf(txd, "%s\\0x%X.txd", (char*)nativeState + 0x106, txdHash);
        if (!GameFileExists(txd))
            return FALSE;
    }
    if (!GameRegisterCustomObject(base, model, name, dff, txd))
        return FALSE;
    return TRUE;
}

STATIC_ASSERT(sizeof(SizeT) == 4);
// 0x0000d030
void CCustomModels::SetExpectedRecordCount(DWORD count)
{
    *(DWORD*)(nativeState + 0x213) = count;
    if (records.GetCount() == count)
    {
        nativeState[0x217] = 1;
        RefreshCachedResources();
        if (!*(DWORD*)(nativeState + 0x20b))
            *(DWORD*)(nativeState + 0x20b) = 2;
    }
}

#if defined(MATCHING)
extern "C" void _chkstk();
// 0x0000d070
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CCustomModels::ProcessCompressedChunk(BYTE stage, DWORD unpackedLength, const void* data, DWORD length)
{
    // clang-format off
    __asm {
        mov eax, 0x100c
        call _chkstk
        mov eax, dword ptr [esp + 0x1014]
        push ebp
        mov ebp, ecx
        mov ecx, 0x1000
        cmp eax, ecx
        mov byte ptr [esp + 4], 0x5d
        mov byte ptr [esp + 5], 0
        mov byte ptr [esp + 6], 0
        mov byte ptr [esp + 7], 1
        mov byte ptr [esp + 8], 0
        mov dword ptr [esp + 0xc], ecx
        ja Ld1a8
        mov eax, dword ptr [ebp + 0x1340]
        mov edx, dword ptr [esp + 0x1020]
        push ebx
        lea ebx, [ebp + 0x1340]
        push esi
        lea esi, [eax + edx]
        cmp esi, ecx
        ja Ld1a6
        mov esi, dword ptr [esp + 0x1024]
        push edi
        lea edi, [eax + ebp + 0x340]
        mov ecx, edx
        mov eax, ecx
        shr ecx, 2
        rep movsd
        mov ecx, eax
        mov al, byte ptr [esp + 0x1020]
        and ecx, 3
        rep movsb
        mov esi, dword ptr [ebx]
        add esi, edx
        cmp al, 2
        mov dword ptr [ebx], esi
        pop edi
        jne Ld192
        push 5
        lea ecx, [esp + 0x10]
        push ecx
        push ebx
        lea edx, [ebp + 0x340]
        push edx
        lea eax, [esp + 0x24]
        push eax
        lea ecx, [esp + 0x2c]
        push ecx
        call LzmaUncompress
        test eax, eax
        je Ld14c
        cmp eax, 6
        je Ld14c
        push 0
        push 0x1389
        push 0
        mov ecx, ebp
        call CCustomModels::AbortDownload
        pop esi
        mov dword ptr [ebx], 0
        pop ebx
        pop ebp
        add esp, 0x100c
        ret 0x10
    Ld14c:
        mov esi, dword ptr [esp + 0x1020]
        push esi
        lea edx, [esp + 0x1c]
        push edx
        push 0
        mov ecx, ebp
        call CCustomModels::WriteDownload
        mov edx, dword ptr [ebp + 0x2065]
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [ebp + 0x2069]
        add edx, esi
        pop esi
        add ecx, eax
        mov dword ptr [ebx], 0
        pop ebx
        mov dword ptr [ebp + 0x2065], edx
        mov dword ptr [ebp + 0x2069], ecx
        pop ebp
        add esp, 0x100c
        ret 0x10
    Ld192:
        cmp al, 1
        je Ld1a6
        push 0
        push 0x138a
        push 0
        mov ecx, ebp
        call CCustomModels::AbortDownload
    Ld1a6:
        pop esi
        pop ebx
    Ld1a8:
        pop ebp
        add esp, 0x100c
        ret 0x10
    }
    // clang-format on
    // c version, never run: keeps the inline helpers it references emitted
    if (0)
    {
        BYTE properties[5] = {0x5d, 0, 0, 1, 0}, output[4096];
        DWORD outputLength = 4096;
        if (unpackedLength > 4096)
            goto c_end;
        DWORD& compressed = *(DWORD*)(nativeState + 0x1338);
        if (compressed + length > 4096)
            goto c_end;
        memcpy(nativeState + 0x338 + compressed, data, length);
        compressed += length;
        if (stage == 2)
        {
            int result = LzmaUncompress(output, (size_t*)&outputLength, nativeState + 0x338, (size_t*)&compressed, properties, 5);
            if (result != 0 && result != 6)
            {
                AbortDownload(0, 5001, 0);
                compressed = 0;
                goto c_end;
            }
            WriteDownload(0, output, unpackedLength);
            DWORD packed = compressed;
            compressed = 0;
            *(DWORD*)(nativeState + 0x205d) += unpackedLength;
            *(DWORD*)(nativeState + 0x2061) += packed;
        }
        else if (stage != 1)
            AbortDownload(0, 5002, 0);
    c_end:;
    }
}
#else
// 0x0000d070
void CCustomModels::ProcessCompressedChunk(BYTE stage, DWORD unpackedLength, const void* data, DWORD length)
{
    BYTE properties[5] = {0x5d, 0, 0, 1, 0}, output[4096];
    DWORD outputLength = 4096;
    if (unpackedLength > 4096)
        return;
    DWORD& compressed = *(DWORD*)(nativeState + 0x1338);
    if (compressed + length > 4096)
        return;
    memcpy(nativeState + 0x338 + compressed, data, length);
    compressed += length;
    if (stage == 2)
    {
        int result = LzmaUncompress(output, (size_t*)&outputLength, nativeState + 0x338, (size_t*)&compressed, properties, 5);
        if (result != 0 && result != 6)
        {
            AbortDownload(0, 5001, 0);
            compressed = 0;
            return;
        }
        WriteDownload(0, output, unpackedLength);
        DWORD packed = compressed;
        compressed = 0;
        *(DWORD*)(nativeState + 0x205d) += unpackedLength;
        *(DWORD*)(nativeState + 0x2061) += packed;
    }
    else if (stage != 1)
        AbortDownload(0, 5002, 0);
}
#endif

// 0x0000d1c0
BOOL CCustomModels::BeginDirectDownload(BYTE type, DWORD hash)
{
    if (!FillDownloadInfo(type, hash, (CustomModelDownload*)(nativeState + 0x21a)))
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("Can't fill download info for CRC: 0x%X", hash);
        return FALSE;
    }
    *(DWORD*)(nativeState + 0x1338) = 0;
    ((CustomModelDownload*)(nativeState + 0x21a))->file = fopen(((CustomModelDownload*)(nativeState + 0x21a))->temporaryPath, g_customDownloadWriteMode);
    if (!((CustomModelDownload*)(nativeState + 0x21a))->file)
        return FALSE;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(((CustomModelDownload*)(nativeState + 0x21a))->type, ((CustomModelDownload*)(nativeState + 0x21a))->hash, 0, 0, ((CustomModelDownload*)(nativeState + 0x21a))->total, -1, 0);
    *(DWORD*)(nativeState + 0x20b) = 1;
    return TRUE;
}

// 0x0000d270
BOOL CCustomModels::RequestResource(DWORD index, BYTE type, DWORD hash, DWORD size)
{
    (void)index;
    (void)size;
    if (!g_pNetGame)
        return FALSE;
    if (!*(DWORD*)(g_renderDownloadWindow->nativeState + 0x30))
        g_renderDownloadWindow->Show(MarkResourceRequests());
    RakNet::BitStream stream;
    stream.Write(hash);
    if (type == 1)
        ((CNetGame*)g_pNetGame)->GetRakClient()->RPC((int*)&g_customRequestDffRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    else if (type == 2)
        ((CNetGame*)g_pNetGame)->GetRakClient()->RPC((int*)&g_customRequestTxdRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    *(DWORD*)((BYTE*)this + 0x213) = 1;
    PauseReadyWorker();
    return TRUE;
}

// 0x0000d390
void CCustomModels::Process()
{
    BYTE* state = (BYTE*)this;
    if (*(DWORD*)(state + 0x213) != 2 || state[0x220] || !state[0x21f])
        return;
    if (state[0x1344] && !CountReadyWorkers())
        return;
    DWORD count = *(DWORD*)(state + 4), index = 0;
    if (count)
        do
        {
            BYTE* entry = index < count ? (*(BYTE***)state)[index] : 0;
            if (entry && entry[6] != 1 && (entry[7] == 1 || (entry[7] == 2 && (*(DWORD*)(entry + 8) == *(DWORD*)(state + 0x217) || *(DWORD*)(entry + 8) == 0xffffffff))))
            {
                if (!entry[0])
                {
                    if (IsDffCached(*(DWORD*)(entry + 0x46)))
                        entry[0] = 1;
                    else if (!IsDffRequested(*(DWORD*)(entry + 0x46)))
                    {
                        RequestResource(index, 1, *(DWORD*)(entry + 0x46), *(DWORD*)(entry + 0x4e));
                        entry[4] = 1;
                        return;
                    }
                }
                if (!entry[1])
                {
                    if (IsTxdCached(*(DWORD*)(entry + 0x4a)))
                        entry[1] = 1;
                    else if (!IsTxdRequested(*(DWORD*)(entry + 0x4a)))
                    {
                        RequestResource(index, 2, *(DWORD*)(entry + 0x4a), *(DWORD*)(entry + 0x52));
                        entry[5] = 1;
                        return;
                    }
                }
            }
            count = *(DWORD*)(state + 4);
        }
        while (++index != count);
    if (state[0x21f] && MarkResourceRequests() <= 0)
    {
        state[0x220] = 1;
        RakNet::BitStream stream;
        stream.Write(true);
        if (g_pNetGame)
            (*(RakClientInterface**)(((CNetGame*)g_pNetGame)->nativeState + 0x2c))->RPC((int*)&g_customRequestsCompleteRpc, &stream, (PacketPriority)1, (PacketReliability)9, 0, false);
    }
}

// 0x0000c6e0
bool CCustomModels::IsDffRequested(DWORD hash)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (entry && *(DWORD*)(entry + 0x46) == hash && entry[4])
            return true;
    }
    return false;
}

// 0x0000c720
bool CCustomModels::IsTxdRequested(DWORD hash)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (entry && *(DWORD*)(entry + 0x4a) == hash && entry[5])
            return true;
    }
    return false;
}

// 0x0000c760
void CCustomModels::AbortDownload(CustomModelDownload* download, int error, const char* detail)
{
    if (!download)
        download = (CustomModelDownload*)(nativeState + 0x21a);
    if (download->file)
    {
        fclose((FILE*)download->file);
        download->file = 0;
        DeleteFileA(download->temporaryPath);
    }
    BYTE* record = (BYTE*)records.Get(download->index);
    if (record)
        record[6] = 1;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, error, detail);
    *(DWORD*)(nativeState + 0x20b) = 2;
}

// 0x0000c7e0
int CCustomModels::FindResourceIndex(BYTE type, DWORD hash)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* record = (BYTE*)records.Get(i);
        if (!record)
            continue;
        if ((type == 1 && *(DWORD*)(record + 0x46) == hash) || (type == 2 && *(DWORD*)(record + 0x4a) == hash))
            return (int)i;
    }
    return -1;
}

// 0x0000c830
bool CCustomModels::FillDownloadInfo(BYTE type, DWORD hash, CustomModelDownload* download)
{
    int index = FindResourceIndex(type, hash);
    if (index < 0)
        return false;
    BYTE* record = (BYTE*)records.Get(index);
    memset(download, 0, 0x11e);
    download->index = index;
    download->type = type;
    download->downloaded = 0;
    download->crc = 0;
    if (type == 1)
    {
        download->hash = *(DWORD*)(record + 0x46);
        download->total = *(DWORD*)(record + 0x4e);
    }
    else if (type == 2)
    {
        download->hash = *(DWORD*)(record + 0x4a);
        download->total = *(DWORD*)(record + 0x52);
    }
    _snprintf(download->temporaryPath, 260, "%s/%05d_%X.temp", (char*)this + 9, index, download->hash);
    return true;
}
// 0x0000c8e0
int CCustomModels::CountMissingResources()
{
    if (!nativeState[0x217])
        return -1;
    DWORD count = records.GetCount();
    DWORD i = 0, missing = 0;
    for (; i != count; ++i)
    {
        BYTE* record = (BYTE*)records.Get(i);
        if (!record || record[6])
            continue;
        if (record[7] == 1 || (record[7] == 2 && (*(DWORD*)(record + 8) == *(DWORD*)(nativeState + 0x20f) || *(DWORD*)(record + 8) == 0xffffffff)))
            if (!record[0] || !record[1])
                ++missing;
    }
    return (int)missing;
}

// 0x0000c950
bool CCustomModels::HasEarlierResourceRequest(int endIndex, DWORD hash)
{
    if (!nativeState[0x217])
        return false;
    for (int i = 0; i < endIndex; ++i)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (!entry)
            continue;
        if ((*(DWORD*)(entry + 0x46) == hash && entry[2]) || (*(DWORD*)(entry + 0x4a) == hash && entry[3]))
            return true;
    }
    return false;
}

// 0x0000c9b0
int CCustomModels::MarkResourceRequests()
{
    BYTE* state = (BYTE*)this;
    if (!state[0x21f])
        return -1;
    DWORD index = 0, pending = 0, count = *(DWORD*)(state + 4);
    if (count)
    {
        do
        {
            BYTE* entry = (BYTE*)records.Get(index);
            if ((entry[7] == 1 || (entry[7] == 2 && (*(DWORD*)(entry + 8) == *(DWORD*)(state + 0x217) || *(DWORD*)(entry + 8) == 0xffffffff))) && !entry[6])
            {
                if (!entry[0])
                {
                    entry[2] = 1;
                    if (!HasEarlierResourceRequest((int)index, *(DWORD*)(entry + 0x46)))
                        ++pending;
                }
                if (!entry[1])
                {
                    entry[3] = 1;
                    if (!HasEarlierResourceRequest((int)index, *(DWORD*)(entry + 0x4a)))
                        ++pending;
                }
            }
            count = *(DWORD*)(state + 4);
        }
        while (++index != count);
    }
    return (int)pending;
}

// 0x0000ca40
bool CCustomModels::HasResourceHash(DWORD hash)
{
    if (!nativeState[0x217])
        return true;
    int count = (int)records.GetCount();
    for (int i = 0; i < count; ++i)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (entry && (*(DWORD*)(entry + 0x46) == hash || *(DWORD*)(entry + 0x4a) == hash))
            return true;
    }
    return false;
}

// 0x0000ca90
void CCustomModels::PurgeUnusedCache()
{
    char temp[264], dff[264], txd[264];
    const char* directory = (char*)this + 9;
    _snprintf(temp, 260, "%s/*.temp", directory);
    _snprintf(dff, 260, "%s/*.dff", directory);
    _snprintf(txd, 260, "%s/*.txd", directory);
    WIN32_FIND_DATAA file;
    HANDLE search = FindFirstFileA(temp, &file);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                DeleteTemporaryFile(file.cFileName);
        }
        while (FindNextFileA(search, &file));
        FindClose(search);
    }
    search = FindFirstFileA(dff, &file);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                DWORD hash = ParseCacheHash(file.cFileName);
                if (hash && !HasResourceHash(hash))
                    DeleteCachedDff(hash);
            }
        }
        while (FindNextFileA(search, &file));
        FindClose(search);
    }
    search = FindFirstFileA(txd, &file);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                DWORD hash = ParseCacheHash(file.cFileName);
                if (hash && !HasResourceHash(hash))
                    DeleteCachedTxd(hash);
            }
        }
        while (FindNextFileA(search, &file));
        FindClose(search);
    }
}

// 0x0000cbf0
void CCustomModels::RefreshCachedResources()
{
    if (!nativeState[0x217])
        return;
    DWORD count = records.GetCount(), index = 0;
    if (count)
        do
        {
            BYTE* entry = (BYTE*)records.Get(index);
            if (entry[7] == 1 || (entry[7] == 2 && (*(DWORD*)(entry + 8) == *(DWORD*)(nativeState + 0x20f) || *(DWORD*)(entry + 8) == 0xffffffff)))
            {
                if (!entry[0] && IsDffCached(*(DWORD*)(entry + 0x46)))
                    entry[0] = 1;
                if (!entry[1] && IsTxdCached(*(DWORD*)(entry + 0x4a)))
                    entry[1] = 1;
            }
            count = records.GetCount();
        }
        while (++index != count);
    PurgeUnusedCache();
}

// 0x0000cc80
bool CCustomModels::IsPedEntry(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (*(int*)(entry + 0x10) == model && entry[7] == 1)
            return true;
    }
    return false;
}

// 0x0000ccc0
bool CCustomModels::IsObjectEntry(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (*(int*)(entry + 0x10) == model && entry[7] == 2)
            return true;
    }
    return false;
}
// 0x0000cd00
BYTE CCustomModels::GetLoadedFlag(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (*(int*)(entry + 0x10) == model)
            return entry[0x58];
    }
    return 0;
}

// The reference entry is exactly RET4; this empty behavior is native.
// 0x0000cd40
void CCustomModels::ReleaseObjectEntry(int model)
{
#if defined(MATCHING)
    // compiles to nothing, but the original comes out after the record array instances
    records.Get(model);
#else
    (void)model;
#endif
}

// 0x0000cd50
void CCustomModels::ProcessDelayedReleases()
{
    DWORD count = records.GetCount(), index = 0;
    if (count)
        do
        {
            BYTE* entry = (BYTE*)records.Get(index);
            if (entry[0x58] && entry[0x59])
            {
                DWORD delay = *(DWORD*)(entry + 0x5a);
                if (!delay)
                {
                    GameCleanupModelAndTxd(*(int*)(entry + 0x10));
                    entry[0x59] = 0;
                    entry[0x58] = 0;
                }
                else
                    *(DWORD*)(entry + 0x5a) = delay - 1;
            }
            count = records.GetCount();
        }
        while (++index != count);
}

// 0x0000cdb0
DWORD CCustomModels::GetObjectDffHash(int model)
{
    DWORD count = records.GetCount(), index = 0;
    if (count)
        do
        {
            BYTE* entry = (BYTE*)records.Get(index);
            if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
                return *(DWORD*)(entry + 0x46);
        }
        while (++index != count);
    return 0;
}

// 0x0000cdf0
DWORD CCustomModels::GetObjectTextureHash(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
            return *(DWORD*)(entry + 0x4a);
    }
    return 0;
}

// 0x0000ce30
BOOL CCustomModels::DoesExist(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (*(int*)(entry + 0x10) == model && entry[7] == 1)
        {
            if (!LoadPedModel(*(DWORD*)(entry + 0xc), *(DWORD*)(entry + 0x10), *(DWORD*)(entry + 0x46), *(DWORD*)(entry + 0x4a)))
                return FALSE;
            entry[0x59] = 0;
            entry[0x58] = 1;
            return TRUE;
        }
    }
    return FALSE;
}

// 0x0000ce90
BOOL CCustomModels::LoadObjectEntry(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        // This method alone has the observed null-record guard.
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
        {
            if (!entry[0] || !entry[1])
                return FALSE;
            if (!LoadObjectModel(*(DWORD*)(entry + 0xc), *(DWORD*)(entry + 0x10), *(DWORD*)(entry + 0x46), *(DWORD*)(entry + 0x4a)))
                return FALSE;
            entry[0x59] = 0;
            entry[0x58] = 1;
            return TRUE;
        }
    }
    return FALSE;
}

// 0x0000cf00
BYTE CCustomModels::GetObjectFirstHour(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
            return entry[0x56];
    }
    return 0;
}

// 0x0000cf40
BYTE CCustomModels::GetObjectLastHour(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)records.Get(i);
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
            return entry[0x57];
    }
    return 0;
}

// 0x0000d550
DWORD CCustomModels::AddRecord(DWORD index, const void* record)
{
    void* copy = calloc(1, 94);
    int base = *(const int*)((const BYTE*)record + 0xc);
    if (base < 0 || base > 20000)
        return 0xffffffff;
    memcpy(copy, record, 94);
    records.Set(index, (CustomModelRecord*)copy);
    return index;
}

// 0x0000d5a0
DWORD CCustomModels::DeleteRecord(DWORD index)
{
    void* record = records.Get(index);
    if (record)
    {
        free(record);
        records.Remove(index);
        return index;
    }
    return 0xffffffff;
}

// 0x0000d890
CCustomModels::CCustomModels()
{
    nativeState[0] = 0;
    memset(nativeState + 1, 0, 261);
    *(DWORD*)(nativeState + 0x20b) = 0;
    nativeState[0x217] = 0;
    nativeState[0x219] = 0;
    nativeState[0x218] = 0;
    *(DWORD*)(nativeState + 0x213) = 0;
    *(DWORD*)(nativeState + 0x20f) = 0;
    ClearTransferStorage();
    *(DWORD*)(nativeState + 0x205d) = 0;
    *(DWORD*)(nativeState + 0x2061) = 0;
    nativeState[0x133c] = 0;
}

// 0x0000da80
bool CCustomModels::VerifyDff(const char* filename, DWORD hash)
{
    CDffFile file;
    if (!file.LoadFile(filename))
    {
        g_pChat->AddInfoMessage("[warning] Could not validate 0x%X.dff. Error(%d) Deleting..", hash, file.error);
        return false;
    }
    if (!file.ReadFrames())
    {
        g_pChat->AddInfoMessage("[warning] Could not validate 0x%X.dff. Error(%d:0x%X) Deleting..", hash, file.error, file.detail);
        return false;
    }
    if (!file.ReadGeometries())
    {
        g_pChat->AddInfoMessage("[warning] Could not validate 0x%X.dff. Error(%d:0x%X) Deleting..", hash, file.error, file.detail);
        return false;
    }
    return true;
}

// 0x0000dbd0
void CCustomModels::FinishDownload(CustomModelDownload* download)
{
    if (!download)
        download = (CustomModelDownload*)(nativeState + 0x21a);
    BYTE* record = (BYTE*)records.Get(download->index);
    if (download->file)
    {
        fclose((FILE*)download->file);
        download->file = 0;
    }
    if (download->downloaded != download->total)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("[error] file 0x%X bad length got:%u expected:%u. Deleting..", download->hash, download->downloaded, download->total);
        DeleteFileA(download->temporaryPath);
        record[6] = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 100, 0);
        *(DWORD*)(nativeState + 0x20b) = 2;
        return;
    }
    if (download->crc != download->hash)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("[error] file 0x%X bad checksum (0x%X). Deleting..", download->hash, download->crc);
        DeleteFileA(download->temporaryPath);
        record[6] = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 101, 0);
        *(DWORD*)(nativeState + 0x20b) = 2;
        return;
    }
    char destination[264];
    if (download->type == 1)
    {
        if (!VerifyDff(download->temporaryPath, download->hash))
        {
            DeleteFileA(download->temporaryPath);
            record[6] = 1;
            if (g_renderDownloadWindow)
                g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 102, 0);
            *(DWORD*)(nativeState + 0x20b) = 2;
            return;
        }
    }
    else if (download->type == 2)
    {
        if (!VerifyTxd(download->temporaryPath, download->hash))
        {
            DeleteFileA(download->temporaryPath);
            record[6] = 1;
            if (g_renderDownloadWindow)
                g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 103, 0);
            *(DWORD*)(nativeState + 0x20b) = 2;
            return;
        }
    }
    else
    {
        DeleteFileA(download->temporaryPath);
        record[6] = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 104, 0);
        *(DWORD*)(nativeState + 0x20b) = 2;
        return;
    }
    if (download->type == 1)
        _snprintf(destination, 260, "%s/0x%X.dff", (char*)this + 9, download->hash);
    else if (download->type == 2)
        _snprintf(destination, 260, "%s/0x%X.txd", (char*)this + 9, download->hash);
    MoveFileA(download->temporaryPath, destination);
    if (download->type == 1)
        record[0] = 1;
    else if (download->type == 2)
        record[1] = 1;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 4, download->downloaded, 0, -1, 0);
    *(DWORD*)(nativeState + 0x20b) = 2;
}

// 0x0000de60
BOOL __cdecl CustomModelFetchUrl(CustomModelWorker* worker, const char* proxy)
{
    CURL* curl = curl_easy_init();
    if (!curl)
        return FALSE;
    worker->failed = 0;
    worker->result = 0;
    curl_easy_setopt(curl, (CURLoption)10002, worker->url);
    curl_easy_setopt(curl, (CURLoption)10102, g_netEmptyShoppingSubsection);
    curl_easy_setopt(curl, (CURLoption)10018, "SAMP/0.3");
    curl_easy_setopt(curl, (CURLoption)43, 1L);
    curl_easy_setopt(curl, (CURLoption)20011, CustomModelDownloadWrite);
    curl_easy_setopt(curl, (CURLoption)10001, &worker->download);
    curl_easy_setopt(curl, (CURLoption)45, 1L);
    if (proxy && strlen(proxy))
        curl_easy_setopt(curl, (CURLoption)10004, proxy);
    CURLcode result = curl_easy_perform(curl);
    if (result)
    {
        worker->failed = 1;
        worker->result = result;
    }
    curl_easy_cleanup(curl);
    if (worker->failed)
    {
        const char* detail = curl_easy_strerror(result);
        g_customDownloadManager->AbortDownload(&worker->download, (int)worker->result, detail);
    }
    else
        g_customDownloadManager->FinishDownload(&worker->download);
    return TRUE;
}

// 0x0000df90
void __cdecl CustomModelDownloadThread(void* argument)
{
#if defined(DL_BUILD)
    const char* proxy = CustomModelGetProxy();
    curl_global_init(3);
    CustomModelWorker* worker = (CustomModelWorker*)argument;
    while (!worker->stop)
    {
        if (worker->active)
        {
            CustomModelFetchUrl(worker, proxy);
            worker->active = 0;
        }
        Sleep(1);
    }
    curl_global_cleanup();
    worker->enabled = 0;
#else  // DL_BUILD
    (void)argument;
#endif // DL_BUILD
}

// 0x0000dff0
bool CCustomModels::StartWorkers()
{
    for (int i = 0; i < 6; ++i)
    {
        if (((CustomModelWorker*)(nativeState + 0x133d))[i].enabled)
            continue;
        ((CustomModelWorker*)(nativeState + 0x133d))[i].thread = (DWORD)_beginthread(CustomModelDownloadThread, 0, &((CustomModelWorker*)(nativeState + 0x133d))[i]);
        if (((CustomModelWorker*)(nativeState + 0x133d))[i].thread == 0xffffffff)
        {
            ((CustomModelWorker*)(nativeState + 0x133d))[i].enabled = 0;
            ((CustomModelWorker*)(nativeState + 0x133d))[i].failed = 1;
            ((CustomModelWorker*)(nativeState + 0x133d))[i].result = 0xffffffff;
            return false;
        }
        ((CustomModelWorker*)(nativeState + 0x133d))[i].id = i + 1;
        ((CustomModelWorker*)(nativeState + 0x133d))[i].enabled = 1;
        ((CustomModelWorker*)(nativeState + 0x133d))[i].stop = 0;
        ((CustomModelWorker*)(nativeState + 0x133d))[i].active = 0;
        ((CustomModelWorker*)(nativeState + 0x133d))[i].failed = 0;
        ((CustomModelWorker*)(nativeState + 0x133d))[i].result = 0xffffffff;
        memset(((CustomModelWorker*)(nativeState + 0x133d))[i].url, 0, 257);
        memset(&((CustomModelWorker*)(nativeState + 0x133d))[i].download, 0, 0x11e);
    }
    nativeState[0x133c] = 1;
    return true;
}

// 0x0000e0a0
void CCustomModels::QueueUrl(CustomModelDownload* download, const char* url)
{
    if (g_pChat && g_pConfig && g_pConfig->GetIntValue("logurls"))
        g_pChat->AddInfoMessage("[url 0x%X]: %s", download->hash, url);
    g_customDownloadManager = this;
    if (!nativeState[0x133c])
        StartWorkers();
    for (int i = 0; i < 6; ++i)
    {
        if (((CustomModelWorker*)(nativeState + 0x133d))[i].enabled && !((CustomModelWorker*)(nativeState + 0x133d))[i].active)
        {
            ((CustomModelWorker*)(nativeState + 0x133d))[i].download = *download;
            strncpy(((CustomModelWorker*)(nativeState + 0x133d))[i].url, url, 256);
            ((CustomModelWorker*)(nativeState + 0x133d))[i].active = 1;
            ((CustomModelWorker*)(nativeState + 0x133d))[i].paused = 0;
            return;
        }
    }
    if (g_pChat)
        g_pChat->AddDebugMessage("[error] AddURLRequest: No free slots!");
}

// 0x0000e180
void CCustomModels::BeginUrlDownload(BYTE type, DWORD hash, const char* url)
{
    CustomModelDownload download;
    if (!FillDownloadInfo(type, hash, &download))
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("DownloadRedirect: Can't fill download info!");
        return;
    }
    *(DWORD*)(nativeState + 0x1338) = 0;
    download.file = fopen(download.temporaryPath, g_customDownloadWriteMode);
    if (!download.file)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("DownloadRedirect: Can't open temp file for writing!");
        return;
    }
    QueueUrl(&download, url);
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download.type, download.hash, 0, 0, download.total, -1, 0);
    *(DWORD*)(nativeState + 0x20b) = 1;
    if (CountReadyWorkers() > 0)
        *(DWORD*)(nativeState + 0x20b) = 2;
}
