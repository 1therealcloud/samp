#if defined(MATCHING)
#define MATCHING_NO_NETWORK_IDS
#endif
#include "filehooks.h"

#include "archive/ArchiveFS.h"
#include "filechecks.h"
#include "main.h"
#include "md5.h"

#include <detours.h>

#include <ctype.h>
#include <string.h>
// 0x00140338
DWORD g_archiveNextHandle = 0xff000001;
// 0x0014033c
DWORD g_archiveTrackedNameDigests[3][5] = {{0x11c714fd, 0x0a46694e, 0x7aec2920, 0x2100e2e4, 0x94f7372e},
                                           {0x0b85a2ad, 0x344bdae1, 0xa19471d5, 0x7d49d3e9, 0x7dde6cbe},
                                           {0x7c425b89, 0xf67763c0, 0xa2e49f0e, 0x93ebf8d2, 0x0e842901}};
// 0x0016be98
BOOL g_archiveRecordUsed[50] = {0};
// 0x0016bf60
ArchiveFileRecord g_archiveOpenRecords[50] = {0};
#if defined(MATCHING)
// 0x0016c348
DWORD g_unused16C348 = 0;
#endif
// 0x0016c34c
BYTE* g_archiveRealGetFileSize = 0;
// 0x0016c350
BYTE* g_archiveRealSetFilePointer = 0;
// 0x0016c354
BYTE* g_archiveRealCreateFileA = 0;
// 0x0016c358
BYTE* g_archiveRealCreateFileAValidation = 0;
// 0x0016c35c
BYTE* g_archiveRealReadFile = 0;
// 0x0016c360
BYTE* g_archiveRealCloseHandle = 0;
// 0x0016c364
BYTE* g_archiveRealGetFileType = 0;
// 0x0016c368
BYTE* g_archiveRealShowCursor = 0;
#if defined(MATCHING)
// 0x0016c36c
DWORD g_unused16C36C = 0;
// 0x0016c370
DWORD g_unused16C370 = 0;
// 0x0016c374
DWORD g_unused16C374 = 0;
#endif
// 0x0016c378
BOOL g_archiveHooksInstalled = 0;

// 0x00061df0
BOOL ArchiveIsIdeOrIplExtension(const char* extension)
{
    if ((*extension++ & 0xdf) != 'I')
        return FALSE;
    BYTE letter = *extension;
    if (((char)letter | 0x20) + 7 != 'k')
    {
        if ((letter & 0xdf) - 0x11 == '?')
        {
            if ((extension[1] | 0x20) - 'k' == 1)
                return TRUE;
        }
        return FALSE;
    }
    if ((unsigned)((BYTE)extension[1] & 0xdf) - 'E' == 0)
        return TRUE;
    return FALSE;
}

// 0x00061e50
void ArchiveCheckFileDigest(DWORD hash, HANDLE file)
{
    BOOL WINAPI Arch_ReadFile(HANDLE file, LPVOID buffer, DWORD requested, LPDWORD read, LPOVERLAPPED overlapped);
    DWORD WINAPI Arch_SetFilePointer(HANDLE file, LONG distance, PLONG high, DWORD method);
    DWORD index = g_pArchive->GetFileIndex((DWORD)0xa848b69a);
    if (index == 0xffffffff)
        return;
    BYTE* data = g_pArchive->GetFileData(index);
    BYTE count = *data++;
    BYTE node = 0;
    BYTE* record;
    bool found = false;
    while (!found)
    {
        if (node >= count)
            return;
        record = data + node * 8;
        if (*(LONG*)record == (LONG)hash)
            found = true;
        else
            if (*(LONG*)record < (LONG)hash)
                node = record[5];
            else
                node = record[4];
    }
    BYTE digestIndex = record[6];
    if (digestIndex >= count)
        return;
    // Retain the native comparison reads even though no action follows.
    BYTE* expected = data + 8 * ((DWORD)count + (DWORD)digestIndex * 2);
    MD5Context context;
    MD5Init(&context);
    BYTE buffer[1024], digest[16];
    DWORD read;
    while (Arch_ReadFile(file, buffer, 1024, &read, 0))
    {
        if (!read)
            break;
        MD5Update(&context, buffer, read);
    }
    MD5Final(digest, &context);
    LONG high = 0;
    Arch_SetFilePointer(file, 0, &high, FILE_BEGIN);
    for (BYTE i = 0; i < 16; ++i)
        if (digest[i] != expected[i])
            break;
}

// 0x00061f90
DWORD ArchiveHashLowercaseName(const char* name)
{
    DWORD hash = 0;
    const char* end = name + strlen(name);
    while (name < end)
    {
        char c = *name;
        hash += (c > 'Z' || c < 'A') ? c : (c | 0x20);
        hash *= 0x401;
        hash ^= (DWORD)((LONG)hash >> 6);
        ++name;
    }
    hash *= 9;
    hash ^= (DWORD)((LONG)hash >> 11);
    return hash * 0x8001;
}

// 0x00061ff0
void __fastcall NativeIncrementDword0055(void* object)
{
    ++*(DWORD*)((BYTE*)object + 0x55);
}

// 0x00062000
BOOL ArchiveIsCustomHandle(DWORD handle)
{
    return handle >= 0xff000001 && handle < 0xff000101;
}

// 0x00062020
int ArchiveFindUnusedRecord()
{
    for (int i = 0; i != 50; i++)
        if (g_archiveRecordUsed[i] == FALSE)
            return i;
    return -1;
}

// 0x00062040
int ArchiveFindRecord(HANDLE handle)
{
    for (int i = 0; i != 50; i++)
        if (g_archiveRecordUsed[i] == TRUE && g_archiveOpenRecords[i].handle == handle)
            return i;
    return -1;
}

// 0x00062070
HANDLE ArchiveCreateRecord(DWORD index)
{
    int slot = ArchiveFindUnusedRecord();
    if (slot == -1)
        return 0;
    g_archiveRecordUsed[slot] = TRUE;
    g_archiveOpenRecords[slot].handle = (HANDLE)g_archiveNextHandle;
    g_archiveNextHandle += 2;
    g_archiveOpenRecords[slot].position = 0;
    g_archiveOpenRecords[slot].size = g_pArchive->GetFileSize(index);
    g_archiveOpenRecords[slot].start = g_pArchive->GetFileData(index);
    g_archiveOpenRecords[slot].current = g_archiveOpenRecords[slot].start;
    return g_archiveOpenRecords[slot].handle;
}

// 0x000620f0
BOOL WINAPI Arch_ReadFile(HANDLE file, LPVOID buffer, DWORD requested, LPDWORD read, LPOVERLAPPED overlapped)
{
    HANDLE event = 0;
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
    {
        DWORD size = g_archiveOpenRecords[slot].size;
        if (overlapped)
        {
            g_archiveOpenRecords[slot].position = overlapped->Offset;
            g_archiveOpenRecords[slot].current = (BYTE*)((DWORD)g_archiveOpenRecords[slot].start + overlapped->Offset);
            event = overlapped->hEvent;
        }
        if (g_archiveOpenRecords[slot].position >= size)
        {
            if (read)
                *read = 0;
            if (event)
                SetEvent(event);
            SetLastError(ERROR_HANDLE_EOF);
            return TRUE;
        }
        DWORD end = g_archiveOpenRecords[slot].position + requested;
        if (end >= size)
        {
            DWORD count = requested - (end - size);
            memcpy(buffer, g_archiveOpenRecords[slot].current, count);
            g_archiveOpenRecords[slot].current += count;
            g_archiveOpenRecords[slot].position += count;
            if (read)
                *read = count;
            if (event)
                SetEvent(event);
            SetLastError(ERROR_HANDLE_EOF);
            return TRUE;
        }
        memcpy(buffer, g_archiveOpenRecords[slot].current, requested);
        g_archiveOpenRecords[slot].current += requested;
        g_archiveOpenRecords[slot].position += requested;
        if (read)
            *read = requested;
        if (event)
            SetEvent(event);
        return TRUE;
    }
    typedef BOOL(WINAPI * Original)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
    return ((Original)g_archiveRealReadFile)(file, buffer, requested, read, overlapped);
}

// 0x00062270
DWORD WINAPI Arch_GetFileSize(HANDLE file, PDWORD high)
{
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
    {
        if (high)
            *high = 0;
        return g_archiveOpenRecords[slot].size;
    }
    typedef DWORD(WINAPI * Original)(HANDLE, PDWORD);
    return ((Original)g_archiveRealGetFileSize)(file, high);
}

// 0x000622c0
DWORD WINAPI Arch_SetFilePointer(HANDLE file, LONG distance, PLONG high, DWORD method)
{
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
    {
        if (method == FILE_BEGIN)
        {
            g_archiveOpenRecords[slot].position = distance;
            g_archiveOpenRecords[slot].current = (BYTE*)((DWORD)g_archiveOpenRecords[slot].start + (DWORD)distance);
        }
        else if (method == FILE_CURRENT)
        {
            g_archiveOpenRecords[slot].position += distance;
            g_archiveOpenRecords[slot].current = (BYTE*)((DWORD)g_archiveOpenRecords[slot].current + (DWORD)distance);
        }
        else if (method == FILE_END)
        {
            g_archiveOpenRecords[slot].position = g_archiveOpenRecords[slot].size;
            g_archiveOpenRecords[slot].current = (BYTE*)((DWORD)g_archiveOpenRecords[slot].start + g_archiveOpenRecords[slot].size);
        }
        return g_archiveOpenRecords[slot].position;
    }
    typedef DWORD(WINAPI * Original)(HANDLE, LONG, PLONG, DWORD);
    return ((Original)g_archiveRealSetFilePointer)(file, distance, high, method);
}

// 0x00062360
BOOL WINAPI Arch_CloseHandle(HANDLE file)
{
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
    {
        g_archiveRecordUsed[slot] = FALSE;
        return TRUE;
    }
    typedef BOOL(WINAPI * Original)(HANDLE);
    return ((Original)g_archiveRealCloseHandle)(file);
}

// 0x000623a0
DWORD WINAPI Arch_GetFileType(HANDLE file)
{
    int slot;
    if (ArchiveIsCustomHandle((DWORD)file) && (slot = ArchiveFindRecord(file)) != -1)
        return FILE_TYPE_DISK;
    typedef DWORD(WINAPI * Original)(HANDLE);
    return ((Original)g_archiveRealGetFileType)(file);
}

// 0x000623e0
int WINAPI Arch_ShowCursor(BOOL visible)
{
    return visible ? 0 : -1;
}

// 0x000623f0
void ArchiveInstallCursorHook()
{
    g_archiveRealShowCursor = DetourFunction(DetourFindFunction("user32.dll", "ShowCursor"), (BYTE*)Arch_ShowCursor);
}

// 0x00062410
char* ArchiveFileNameOnly(char* path)
{
    if (path[strlen(path) - 1] == ' ')
        path[strlen(path) - 1] = 0;
    char* search = path + strlen(path);
    while (search != path)
    {
        if (*search == '/' || *search == '\\')
            return search + 1;
        --search;
    }
    return path;
}

// 0x00062470
char* ArchiveFileExtension(char* path)
{
    if (path[strlen(path) - 1] == ' ')
        path[strlen(path) - 1] = 0;
    char* search = path + strlen(path);
    while (search != path)
    {
        if (*search == '.')
            return search + 1;
        --search;
    }
    return path;
}

// 0x000624d0
char* ArchiveLowercaseName(char* name)
{
    char* start = name;
    while (*name)
    {
        *name = (char)tolower(*name);
        ++name;
    }
    return start;
}

// 0x00062500
void ArchivePublishNameDigest(const DWORD* digest)
{
    if (digest[0] == g_archiveTrackedNameDigests[0][0] && digest[1] == g_archiveTrackedNameDigests[0][1] && digest[2] == g_archiveTrackedNameDigests[0][2] && digest[3] == g_archiveTrackedNameDigests[0][3] && digest[4] == g_archiveTrackedNameDigests[0][4] && g_pGame)
        ++g_pGame->m_nTrackedNameDigestMatches;
    if (digest[0] == g_archiveTrackedNameDigests[1][0] && digest[1] == g_archiveTrackedNameDigests[1][1] && digest[2] == g_archiveTrackedNameDigests[1][2] && digest[3] == g_archiveTrackedNameDigests[1][3] && digest[4] == g_archiveTrackedNameDigests[1][4] && g_pGame)
        ++g_pGame->m_nTrackedNameDigestMatches;
    if (digest[0] == g_archiveTrackedNameDigests[2][0] && digest[1] == g_archiveTrackedNameDigests[2][1] && digest[2] == g_archiveTrackedNameDigests[2][2] && digest[3] == g_archiveTrackedNameDigests[2][3] && digest[4] == g_archiveTrackedNameDigests[2][4] && g_pGame)
        ++g_pGame->m_nTrackedNameDigestMatches;
}

// 0x000625d0
HANDLE WINAPI Arch_CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile)
{
    DWORD index = g_pArchive->GetFileIndex(ArchiveFileNameOnly((char*)name));
    if (index != 0xffffffff)
    {
        HANDLE handle = ArchiveCreateRecord(index);
        char fileName[264];
        DWORD digest[5];
        strcpy(fileName, ArchiveFileNameOnly((char*)name));
        ArchiveLowercaseName(fileName);
        ArchiveComputeNameDigest(fileName, strlen(fileName), digest);
        ArchivePublishNameDigest(digest);
        return handle;
    }
    typedef HANDLE(WINAPI * Original)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
    return ((Original)g_archiveRealCreateFileA)(name, access, share, security, disposition, flags, templateFile);
}

// 0x000626b0
HANDLE WINAPI Arch_CreateFileAWithValidation(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile)
{
    typedef HANDLE(WINAPI * Original)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
    HANDLE file = ((Original)g_archiveRealCreateFileAValidation)(name, access, share, security, disposition, flags, templateFile);
    if (ArchiveIsIdeOrIplExtension(ArchiveFileExtension((char*)name)))
        ArchiveCheckFileDigest(ArchiveHashLowercaseName(ArchiveLowercaseName(ArchiveFileNameOnly((char*)name))), file);
    return file;
}

// 0x00062720
void ArchiveInstallFileHooks()
{
    if (g_archiveHooksInstalled)
        return;
    memset(g_archiveOpenRecords, 0, 1000);
    memset(g_archiveRecordUsed, 0, 200);
    g_archiveRealCreateFileA = DetourFunction(DetourFindFunction("kernel32.dll", "CreateFileA"), (BYTE*)Arch_CreateFileA);
    g_archiveRealReadFile = DetourFunction(DetourFindFunction("kernel32.dll", "ReadFile"), (BYTE*)Arch_ReadFile);
    g_archiveRealGetFileSize = DetourFunction(DetourFindFunction("kernel32.dll", "GetFileSize"), (BYTE*)Arch_GetFileSize);
    g_archiveRealSetFilePointer = DetourFunction(DetourFindFunction("kernel32.dll", "SetFilePointer"), (BYTE*)Arch_SetFilePointer);
    g_archiveRealCloseHandle = DetourFunction(DetourFindFunction("kernel32.dll", "CloseHandle"), (BYTE*)Arch_CloseHandle);
    g_archiveRealGetFileType = DetourFunction(DetourFindFunction("kernel32.dll", "GetFileType"), (BYTE*)Arch_GetFileType);
    g_archiveHooksInstalled = TRUE;
}

// 0x00062810
void ArchiveRemoveHooks()
{
    if (!g_archiveHooksInstalled)
        return;
    DetourRemove(g_archiveRealCreateFileA, (BYTE*)Arch_CreateFileA);
    DetourRemove(g_archiveRealReadFile, (BYTE*)Arch_ReadFile);
    DetourRemove(g_archiveRealGetFileSize, (BYTE*)Arch_GetFileSize);
    DetourRemove(g_archiveRealSetFilePointer, (BYTE*)Arch_SetFilePointer);
    DetourRemove(g_archiveRealCloseHandle, (BYTE*)Arch_CloseHandle);
    DetourRemove(g_archiveRealGetFileType, (BYTE*)Arch_GetFileType);
    DetourRemove(g_archiveRealShowCursor, (BYTE*)Arch_ShowCursor);
    g_archiveHooksInstalled = FALSE;
}
