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
#include "net/samprpc.h"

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

extern CCustomModels* g_customModels;
// 0x00156b44
CCustomModels* g_customDownloadManager = 0;

// 0x0000b990
void CCustomModels::ClearTransferStorage()
{
    memset(&directDownload, 0, sizeof(directDownload));
    for (int i = 0; i < sizeof(workers); ++i)
        ((BYTE*)workers)[i] = 0;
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
    if (initialized)
        return;
    GameInitializeCustomModelInfo();
    GameRegisterCustomCollisionPlugin();
    _snprintf(localDirectory, 260, "%s\\local", ClientGetCacheDirectory());
    char host[26];
    memset(host, 0, sizeof(host));
    SanitizeCacheHost(host, 25, g_pNetGame->hostOrIp);
    _snprintf(cacheDirectory, 260, "%s\\%s.%d", ClientGetCacheDirectory(), host, g_pNetGame->serverPort);
    if (!GameFileExists(cacheDirectory))
        CreateDirectoryA(cacheDirectory, 0);
    initialized = 1;
    transferState = 2;
}

// 0x0000bb10
bool CCustomModels::IsDffCached(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s/0x%X.dff", cacheDirectory, hash);
    if (GameFileExists(path))
        return true;
    _snprintf(path, 260, "%s/0x%X.dff", localDirectory, hash);
    return GameFileExists(path) ? true : false;
}

// 0x0000bba0
bool CCustomModels::IsTxdCached(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s/0x%X.txd", cacheDirectory, hash);
    if (GameFileExists(path))
        return true;
    _snprintf(path, 260, "%s/0x%X.txd", localDirectory, hash);
    return GameFileExists(path) ? true : false;
}

// 0x0000bc30
void CCustomModels::WriteDownload(CustomModelDownload* download, const void* data, DWORD length)
{
    if (!download)
        download = &directDownload;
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
        if (workers[i].download.file == file)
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
        workers[i].stop = 1;
    workersStarted = 0;
}

// 0x0000bd40
bool CCustomModels::PauseReadyWorker()
{
    if (!workersStarted)
        return false;
    int i = 0;
    CustomModelWorker* worker = workers;
    for (; i < 6; ++i, ++worker)
    {
        BYTE active = worker->enabled;
        if (active && !worker->active)
        {
            BYTE paused = worker->paused;
            if (!paused)
            {
                workers[i].paused = 1;
                return true;
            }
        }
    }
    return false;
}

// 0x0000bd90
void CCustomModels::ResumeReadyWorker()
{
    if (!workersStarted)
        return;
    int i = 0;
    CustomModelWorker* worker = workers;
    for (; i < 6; ++i, ++worker)
    {
        BYTE active = worker->enabled;
        if (active && !worker->active)
        {
            BYTE paused = worker->paused;
            if (paused)
            {
                workers[i].paused = 0;
                return;
            }
        }
    }
}

// 0x0000bde0
int CCustomModels::CountReadyWorkers()
{
    int count = 0;
    for (int i = 0; i < 6; ++i)
    {
        CustomModelWorker* worker = &workers[i];
        if (worker->enabled && !worker->active && !worker->paused)
            ++count;
    }
    return count;
}

// 0x0000beb0
DWORD CCustomModels::CountEnabledActiveWorkers()
{
    DWORD count = 0;
    for (int i = 0; i < 6; ++i)
        if (workers[i].enabled && workers[i].active)
            ++count;
    return count;
}

// 0x0000bf40
DWORD CCustomModels::CountEnabledPausedWorkers()
{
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
    ModelTrace("txd 0x%X: root %u, %u bytes\n", hash, file.root->GetType(), file.root->GetLength());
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
    _snprintf(path, 260, "%s\\0x%X.dff", cacheDirectory, hash);
    return DeleteFileA(path);
}

// 0x0000c140
BOOL CCustomModels::DeleteCachedTxd(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, "%s\\0x%X.txd", cacheDirectory, hash);
    return DeleteFileA(path);
}

// 0x0000c180
BOOL CCustomModels::DeleteTemporaryFile(const char* filename)
{
    char path[264];
    _snprintf(path, 260, "%s\\%s", cacheDirectory, filename);
    return DeleteFileA(path);
}

// 0x0000c1c0
BOOL CCustomModels::LoadPedModel(DWORD base, DWORD model, DWORD dffHash, DWORD txdHash)
{
    char name[28], txd[264], dff[264];
    sprintf(name, "%X", txdHash);
    sprintf(dff, "%s\\0x%X.dff", cacheDirectory, dffHash);
    if (!GameFileExists(dff))
    {
        sprintf(dff, "%s\\0x%X.dff", localDirectory, dffHash);
        if (!GameFileExists(dff))
            return FALSE;
    }
    sprintf(txd, "%s\\0x%X.txd", cacheDirectory, txdHash);
    if (!GameFileExists(txd))
    {
        sprintf(txd, "%s\\0x%X.txd", localDirectory, txdHash);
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
    sprintf(dff, "%s\\0x%X.dff", cacheDirectory, dffHash);
    if (!GameFileExists(dff))
    {
        sprintf(dff, "%s\\0x%X.dff", localDirectory, dffHash);
        if (!GameFileExists(dff))
            return FALSE;
    }
    sprintf(txd, "%s\\0x%X.txd", cacheDirectory, txdHash);
    if (!GameFileExists(txd))
    {
        sprintf(txd, "%s\\0x%X.txd", localDirectory, txdHash);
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
    expectedRecordCount = count;
    if (records.GetCount() == count)
    {
        recordsComplete = 1;
        RefreshCachedResources();
        if (!transferState)
            transferState = 2;
    }
}

// 0x0000d070
void CCustomModels::ProcessCompressedChunk(BYTE stage, DWORD unpackedLength, const void* data, DWORD length)
{
    BYTE properties[5] = {0x5d, 0, 0, 1, 0}, output[4096];
    DWORD outputLength = 4096;
    if (unpackedLength > 4096)
        return;
    DWORD& received = compressedLength;
    if (received + length > 4096)
        return;
    memcpy(compressed + received, data, length);
    received += length;
    if (stage == 2)
    {
        int result = LzmaUncompress(output, (size_t*)&outputLength, compressed, (size_t*)&received, properties, 5);
        if (result != 0 && result != 6)
        {
            AbortDownload(0, 5001, 0);
            received = 0;
            return;
        }
        WriteDownload(0, output, unpackedLength);
        unpackedBytes += unpackedLength;
        compressedBytes += compressedLength;
        compressedLength = 0;
    }
    else if (stage != 1)
        AbortDownload(0, 5002, 0);
}

// 0x0000d1c0
BOOL CCustomModels::BeginDirectDownload(BYTE type, DWORD hash)
{
    if (!FillDownloadInfo(type, hash, &directDownload))
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("Can't fill download info for CRC: 0x%X", hash);
        return FALSE;
    }
    compressedLength = 0;
    directDownload.file = fopen(directDownload.temporaryPath, "wb");
    if (!directDownload.file)
        return FALSE;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(directDownload.type, directDownload.hash, 0, 0, directDownload.total, -1, 0);
    transferState = 1;
    return TRUE;
}

// 0x0000d270
BOOL CCustomModels::RequestResource(DWORD index, BYTE type, DWORD hash, DWORD size)
{
    (void)index;
    (void)size;
    if (!g_pNetGame)
        return FALSE;
    if (!g_renderDownloadWindow->IsShown())
        g_renderDownloadWindow->Show(MarkResourceRequests());
    RakNet::BitStream stream;
    stream.Write(hash);
    if (type == 1)
        g_pNetGame->GetRakClient()->RPC(RPC_RequestDFF, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    else if (type == 2)
        g_pNetGame->GetRakClient()->RPC(RPC_RequestTXD, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    transferState = 1;
    PauseReadyWorker();
    return TRUE;
}

// 0x0000d390
void CCustomModels::Process()
{
    if (transferState != 2 || requestsFinished || !recordsComplete)
        return;
    if (workersStarted && !CountReadyWorkers())
        return;
    DWORD count = records.GetCount(), index = 0;
    if (count)
        do
        {
            CustomModelRecord* entry = index < count ? records.items[index] : 0;
            if (entry && entry->failed != 1 && (entry->type == 1 || (entry->type == 2 && (entry->virtualWorld == virtualWorld || entry->virtualWorld == 0xffffffff))))
            {
                if (!entry->dffCached)
                {
                    if (IsDffCached(entry->dffHash))
                        entry->dffCached = 1;
                    else if (!IsDffRequested(entry->dffHash))
                    {
                        RequestResource(index, 1, entry->dffHash, entry->dffSize);
                        entry->dffRequested = 1;
                        return;
                    }
                }
                if (!entry->txdCached)
                {
                    if (IsTxdCached(entry->txdHash))
                        entry->txdCached = 1;
                    else if (!IsTxdRequested(entry->txdHash))
                    {
                        RequestResource(index, 2, entry->txdHash, entry->txdSize);
                        entry->txdRequested = 1;
                        return;
                    }
                }
            }
            count = records.GetCount();
        }
        while (++index != count);
    if (recordsComplete && MarkResourceRequests() <= 0)
    {
        requestsFinished = 1;
        RakNet::BitStream stream;
        stream.Write(true);
        if (g_pNetGame)
            g_pNetGame->GetRakClient()->RPC(RPC_FinishedRequests, &stream, (PacketPriority)1, (PacketReliability)9, 0, false);
    }
}

// 0x0000c6e0
bool CCustomModels::IsDffRequested(DWORD hash)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; ++i)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry && entry->dffHash == hash && entry->dffRequested)
            return true;
    }
    return false;
}

// 0x0000c720
bool CCustomModels::IsTxdRequested(DWORD hash)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; ++i)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry && entry->txdHash == hash && entry->txdRequested)
            return true;
    }
    return false;
}

// 0x0000c760
void CCustomModels::AbortDownload(CustomModelDownload* download, int error, const char* detail)
{
    if (!download)
        download = &directDownload;
    if (download->file)
    {
        fclose((FILE*)download->file);
        download->file = 0;
        DeleteFileA(download->temporaryPath);
    }
    CustomModelRecord* record = records.Get(download->index);
    if (record)
        record->failed = 1;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, error, detail);
    transferState = 2;
}

// 0x0000c7e0
int CCustomModels::FindResourceIndex(BYTE type, DWORD hash)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; ++i)
    {
        CustomModelRecord* record = records.Get(i);
        if (!record)
            continue;
        if ((type == 1 && record->dffHash == hash) || (type == 2 && record->txdHash == hash))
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
    CustomModelRecord* record = records.Get(index);
    memset(download, 0, sizeof(CustomModelDownload));
    download->index = index;
    download->type = type;
    download->downloaded = 0;
    download->crc = 0;
    if (type == 1)
    {
        download->hash = record->dffHash;
        download->total = record->dffSize;
    }
    else if (type == 2)
    {
        download->hash = record->txdHash;
        download->total = record->txdSize;
    }
    _snprintf(download->temporaryPath, 260, "%s/%05d_%X.temp", cacheDirectory, index, download->hash);
    return true;
}
// 0x0000c8e0
int CCustomModels::CountMissingResources()
{
    if (!recordsComplete)
        return -1;
    DWORD count = records.GetCount();
    DWORD i = 0, missing = 0;
    for (; i != count; ++i)
    {
        CustomModelRecord* record = records.Get(i);
        if (!record || record->failed)
            continue;
        if (record->type == 1 || (record->type == 2 && (record->virtualWorld == virtualWorld || record->virtualWorld == 0xffffffff)))
            if (!record->dffCached || !record->txdCached)
                ++missing;
    }
    return (int)missing;
}

// 0x0000c950
bool CCustomModels::HasEarlierResourceRequest(int endIndex, DWORD hash)
{
    if (!recordsComplete)
        return false;
    for (int i = 0; i < endIndex; ++i)
    {
        CustomModelRecord* entry = records.Get(i);
        if (!entry)
            continue;
        if ((entry->dffHash == hash && entry->dffMarked) || (entry->txdHash == hash && entry->txdMarked))
            return true;
    }
    return false;
}

// 0x0000c9b0
int CCustomModels::MarkResourceRequests()
{
    if (!recordsComplete)
        return -1;
    DWORD index = 0, pending = 0, count = records.GetCount();
    if (count)
    {
        do
        {
            CustomModelRecord* entry = records.Get(index);
            if ((entry->type == 1 || (entry->type == 2 && (entry->virtualWorld == virtualWorld || entry->virtualWorld == 0xffffffff))) && !entry->failed)
            {
                if (!entry->dffCached)
                {
                    entry->dffMarked = 1;
                    if (!HasEarlierResourceRequest((int)index, entry->dffHash))
                        ++pending;
                }
                if (!entry->txdCached)
                {
                    entry->txdMarked = 1;
                    if (!HasEarlierResourceRequest((int)index, entry->txdHash))
                        ++pending;
                }
            }
            count = records.GetCount();
        }
        while (++index != count);
    }
    return (int)pending;
}

// 0x0000ca40
bool CCustomModels::HasResourceHash(DWORD hash)
{
    if (!recordsComplete)
        return true;
    int count = (int)records.GetCount();
    for (int i = 0; i < count; ++i)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry && (entry->dffHash == hash || entry->txdHash == hash))
            return true;
    }
    return false;
}

// 0x0000ca90
void CCustomModels::PurgeUnusedCache()
{
    char temp[264], dff[264], txd[264];
    const char* directory = cacheDirectory;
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
    if (!recordsComplete)
        return;
    DWORD count = records.GetCount(), index = 0;
    if (count)
        do
        {
            CustomModelRecord* entry = records.Get(index);
            if (entry->type == 1 || (entry->type == 2 && (entry->virtualWorld == virtualWorld || entry->virtualWorld == 0xffffffff)))
            {
                if (!entry->dffCached && IsDffCached(entry->dffHash))
                    entry->dffCached = 1;
                if (!entry->txdCached && IsTxdCached(entry->txdHash))
                    entry->txdCached = 1;
            }
            count = records.GetCount();
        }
        while (++index != count);
    PurgeUnusedCache();
}

// 0x0000cc80
bool CCustomModels::IsPedEntry(int model)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; i++)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry->model == model && entry->type == 1)
            return true;
    }
    return false;
}

// 0x0000ccc0
bool CCustomModels::IsObjectEntry(int model)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; i++)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry->model == model && entry->type == 2)
            return true;
    }
    return false;
}
// 0x0000cd00
BYTE CCustomModels::GetLoadedFlag(int model)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; i++)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry->model == model)
            return entry->loaded;
    }
    return 0;
}

// The reference entry is exactly RET4; this empty behavior is native.
// 0x0000cd40
void CCustomModels::ReleaseObjectEntry(int model)
{
    // compiles to nothing, but the original comes out after the record array instances
    records.Get(model);
}

// 0x0000cd50
void CCustomModels::ProcessDelayedReleases()
{
    DWORD count = records.GetCount(), index = 0;
    if (count)
        do
        {
            CustomModelRecord* entry = records.Get(index);
            if (entry->loaded && entry->releasePending)
            {
                DWORD delay = entry->releaseDelay;
                if (!delay)
                {
                    GameCleanupModelAndTxd(entry->model);
                    entry->releasePending = 0;
                    entry->loaded = 0;
                }
                else
                    entry->releaseDelay = delay - 1;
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
            CustomModelRecord* entry = records.Get(index);
            if (entry && entry->model == model && entry->type == 2)
                return entry->dffHash;
        }
        while (++index != count);
    return 0;
}

// 0x0000cdf0
DWORD CCustomModels::GetObjectTextureHash(int model)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; ++i)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry && entry->model == model && entry->type == 2)
            return entry->txdHash;
    }
    return 0;
}

// 0x0000ce30
BOOL CCustomModels::DoesExist(int model)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; i++)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry->model == model && entry->type == 1)
        {
            if (!LoadPedModel(entry->baseModel, entry->model, entry->dffHash, entry->txdHash))
                return FALSE;
            entry->releasePending = 0;
            entry->loaded = 1;
            return TRUE;
        }
    }
    return FALSE;
}

// 0x0000ce90
BOOL CCustomModels::LoadObjectEntry(int model)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; i++)
    {
        CustomModelRecord* entry = records.Get(i);
        // This method alone has the observed null-record guard.
        if (entry && entry->model == model && entry->type == 2)
        {
            if (!entry->dffCached || !entry->txdCached)
                return FALSE;
            if (!LoadObjectModel(entry->baseModel, entry->model, entry->dffHash, entry->txdHash))
                return FALSE;
            entry->releasePending = 0;
            entry->loaded = 1;
            return TRUE;
        }
    }
    return FALSE;
}

// 0x0000cf00
BYTE CCustomModels::GetObjectFirstHour(int model)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; ++i)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry && entry->model == model && entry->type == 2)
            return entry->firstHour;
    }
    return 0;
}

// 0x0000cf40
BYTE CCustomModels::GetObjectLastHour(int model)
{
    DWORD count = records.GetCount();
    for (DWORD i = 0; i != count; ++i)
    {
        CustomModelRecord* entry = records.Get(i);
        if (entry && entry->model == model && entry->type == 2)
            return entry->lastHour;
    }
    return 0;
}

// 0x0000d550
DWORD CCustomModels::AddRecord(DWORD index, const CustomModelRecord* record)
{
    CustomModelRecord* copy = (CustomModelRecord*)calloc(1, sizeof(CustomModelRecord));
    int base = record->baseModel;
    if (base < 0 || base > 20000)
        return 0xffffffff;
    memcpy(copy, record, sizeof(CustomModelRecord));
    records.Set(index, copy);
    return index;
}

// 0x0000d5a0
DWORD CCustomModels::DeleteRecord(DWORD index)
{
    CustomModelRecord* record = records.Get(index);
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
    initialized = 0;
    memset(cacheDirectory, 0, sizeof(cacheDirectory));
    transferState = 0;
    recordsComplete = 0;
    stopRequested = 0;
    requestsFinished = 0;
    expectedRecordCount = 0;
    virtualWorld = 0;
    ClearTransferStorage();
    unpackedBytes = 0;
    compressedBytes = 0;
    workersStarted = 0;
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
        download = &directDownload;
    CustomModelRecord* record = records.Get(download->index);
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
        record->failed = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 100, 0);
        transferState = 2;
        return;
    }
    if (download->crc != download->hash)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("[error] file 0x%X bad checksum (0x%X). Deleting..", download->hash, download->crc);
        DeleteFileA(download->temporaryPath);
        record->failed = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 101, 0);
        transferState = 2;
        return;
    }
    char destination[264];
    if (download->type == 1)
    {
        if (!VerifyDff(download->temporaryPath, download->hash))
        {
            DeleteFileA(download->temporaryPath);
            record->failed = 1;
            if (g_renderDownloadWindow)
                g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 102, 0);
            transferState = 2;
            return;
        }
    }
    else if (download->type == 2)
    {
        if (!VerifyTxd(download->temporaryPath, download->hash))
        {
            DeleteFileA(download->temporaryPath);
            record->failed = 1;
            if (g_renderDownloadWindow)
                g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 103, 0);
            transferState = 2;
            return;
        }
    }
    else
    {
        DeleteFileA(download->temporaryPath);
        record->failed = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 104, 0);
        transferState = 2;
        return;
    }
    if (download->type == 1)
        _snprintf(destination, 260, "%s/0x%X.dff", cacheDirectory, download->hash);
    else if (download->type == 2)
        _snprintf(destination, 260, "%s/0x%X.txd", cacheDirectory, download->hash);
    MoveFileA(download->temporaryPath, destination);
    if (download->type == 1)
        record->dffCached = 1;
    else if (download->type == 2)
        record->txdCached = 1;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 4, download->downloaded, 0, -1, 0);
    transferState = 2;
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
    curl_easy_setopt(curl, (CURLoption)10102, "");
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
        if (workers[i].enabled)
            continue;
        workers[i].thread = (DWORD)_beginthread(CustomModelDownloadThread, 0, &workers[i]);
        if (workers[i].thread == 0xffffffff)
        {
            workers[i].enabled = 0;
            workers[i].failed = 1;
            workers[i].result = 0xffffffff;
            return false;
        }
        workers[i].id = i + 1;
        workers[i].enabled = 1;
        workers[i].stop = 0;
        workers[i].active = 0;
        workers[i].failed = 0;
        workers[i].result = 0xffffffff;
        memset(workers[i].url, 0, 257);
        memset(&workers[i].download, 0, sizeof(CustomModelDownload));
    }
    workersStarted = 1;
    return true;
}

// 0x0000e0a0
void CCustomModels::QueueUrl(CustomModelDownload* download, const char* url)
{
    if (g_pChat && g_pConfig && g_pConfig->GetIntValue("logurls"))
        g_pChat->AddInfoMessage("[url 0x%X]: %s", download->hash, url);
    g_customDownloadManager = this;
    if (!workersStarted)
        StartWorkers();
    for (int i = 0; i < 6; ++i)
    {
        if (workers[i].enabled && !workers[i].active)
        {
            workers[i].download = *download;
            strncpy(workers[i].url, url, 256);
            workers[i].active = 1;
            workers[i].paused = 0;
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
    compressedLength = 0;
    download.file = fopen(download.temporaryPath, "wb");
    if (!download.file)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage("DownloadRedirect: Can't open temp file for writing!");
        return;
    }
    QueueUrl(&download, url);
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download.type, download.hash, 0, 0, download.total, -1, 0);
    transferState = 1;
    if (CountReadyWorkers() > 0)
        transferState = 2;
}
