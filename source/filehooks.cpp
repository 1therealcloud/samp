#include "filehooks.h"

#include "archive/ArchiveFS.h"
#include "filechecks.h"
#include "game/game.h"
#include "md5.h"

#include <windows.h>
#include <detours.h>

#include <ctype.h>
#include <string.h>

extern CGame* pGame;

// 0x00140338
DWORD iCustomHandle = 0xff000001;
// 0x0014033c
DWORD g_archiveTrackedNameDigests[3][5] = {{0x11c714fd, 0x0a46694e, 0x7aec2920, 0x2100e2e4, 0x94f7372e},
                                           {0x0b85a2ad, 0x344bdae1, 0xa19471d5, 0x7d49d3e9, 0x7dde6cbe},
                                           {0x7c425b89, 0xf67763c0, 0xa2e49f0e, 0x93ebf8d2, 0x0e842901}};
// 0x0016be98
BOOL bArchRecordSlotState[50] = {0};
// 0x0016bf60
ARCH_FILE_RECORD OpenArchRecords[50] = {0};
// 0x0016c348
DWORD g_unused16C348 = 0;
// 0x0016c34c
BYTE* Real_GetFileSize = 0;
// 0x0016c350
BYTE* Real_SetFilePointer = 0;
// 0x0016c354
BYTE* Real_CreateFileA = 0;
// 0x0016c358
BYTE* g_archiveRealCreateFileAValidation = 0;
// 0x0016c35c
BYTE* Real_ReadFile = 0;
// 0x0016c360
BYTE* Real_CloseHandle = 0;
// 0x0016c364
BYTE* Real_GetFileType = 0;
// 0x0016c368
BYTE* Real_ShowCursor = 0;
// 0x0016c36c
DWORD g_unused16C36C = 0;
// 0x0016c370
DWORD g_unused16C370 = 0;
// 0x0016c374
DWORD g_unused16C374 = 0;
// 0x0016c378
BOOL bFileHooksInstalled = 0;

// 0x00061df0
BOOL IsCheckableFile(const char* extension)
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
void CheckFileHash(DWORD hash, HANDLE file)
{
    BOOL WINAPI Arch_ReadFile(HANDLE file, LPVOID buffer, DWORD requested, LPDWORD read, LPOVERLAPPED overlapped);
    DWORD WINAPI Arch_SetFilePointer(HANDLE file, LONG distance, PLONG high, DWORD method);
    DWORD index = pFileSystem->GetFileIndex((DWORD)0xa848b69a);
    if (index == 0xffffffff)
        return;
    BYTE* data = pFileSystem->GetFileData(index);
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
DWORD GetFileNameHash(const char* name)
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
BOOL IsCustomFileHandle(DWORD handle)
{
    return handle >= 0xff000001 && handle < 0xff000101;
}

// 0x00062020
int FindUnusedArchRecordIndex()
{
    for (int i = 0; i != 50; i++)
        if (bArchRecordSlotState[i] == FALSE)
            return i;
    return -1;
}

// 0x00062040
int FindArchRecordIndexFromHandle(HANDLE handle)
{
    for (int i = 0; i != 50; i++)
        if (bArchRecordSlotState[i] == TRUE && OpenArchRecords[i].hHandle == handle)
            return i;
    return -1;
}

// 0x00062070
HANDLE CreateArchRecord(DWORD index)
{
    int slot = FindUnusedArchRecordIndex();
    if (slot == -1)
        return 0;
    bArchRecordSlotState[slot] = TRUE;
    OpenArchRecords[slot].hHandle = (HANDLE)iCustomHandle;
    iCustomHandle += 2;
    OpenArchRecords[slot].dwReadPosition = 0;
    OpenArchRecords[slot].dwFileSize = pFileSystem->GetFileSize(index);
    OpenArchRecords[slot].pbyteDataStart = pFileSystem->GetFileData(index);
    OpenArchRecords[slot].pbyteDataCurrent = OpenArchRecords[slot].pbyteDataStart;
    return OpenArchRecords[slot].hHandle;
}

// 0x000620f0
BOOL WINAPI Arch_ReadFile(HANDLE file, LPVOID buffer, DWORD requested, LPDWORD read, LPOVERLAPPED overlapped)
{
    HANDLE event = 0;
    int slot;
    if (IsCustomFileHandle((DWORD)file) && (slot = FindArchRecordIndexFromHandle(file)) != -1)
    {
        DWORD size = OpenArchRecords[slot].dwFileSize;
        if (overlapped)
        {
            OpenArchRecords[slot].dwReadPosition = overlapped->Offset;
            OpenArchRecords[slot].pbyteDataCurrent = (BYTE*)((DWORD)OpenArchRecords[slot].pbyteDataStart + overlapped->Offset);
            event = overlapped->hEvent;
        }
        if (OpenArchRecords[slot].dwReadPosition >= size)
        {
            if (read)
                *read = 0;
            if (event)
                SetEvent(event);
            SetLastError(ERROR_HANDLE_EOF);
            return TRUE;
        }
        DWORD end = OpenArchRecords[slot].dwReadPosition + requested;
        if (end >= size)
        {
            DWORD count = requested - (end - size);
            memcpy(buffer, OpenArchRecords[slot].pbyteDataCurrent, count);
            OpenArchRecords[slot].pbyteDataCurrent += count;
            OpenArchRecords[slot].dwReadPosition += count;
            if (read)
                *read = count;
            if (event)
                SetEvent(event);
            SetLastError(ERROR_HANDLE_EOF);
            return TRUE;
        }
        memcpy(buffer, OpenArchRecords[slot].pbyteDataCurrent, requested);
        OpenArchRecords[slot].pbyteDataCurrent += requested;
        OpenArchRecords[slot].dwReadPosition += requested;
        if (read)
            *read = requested;
        if (event)
            SetEvent(event);
        return TRUE;
    }
    typedef BOOL(WINAPI * Original)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
    return ((Original)Real_ReadFile)(file, buffer, requested, read, overlapped);
}

// 0x00062270
DWORD WINAPI Arch_GetFileSize(HANDLE file, PDWORD high)
{
    int slot;
    if (IsCustomFileHandle((DWORD)file) && (slot = FindArchRecordIndexFromHandle(file)) != -1)
    {
        if (high)
            *high = 0;
        return OpenArchRecords[slot].dwFileSize;
    }
    typedef DWORD(WINAPI * Original)(HANDLE, PDWORD);
    return ((Original)Real_GetFileSize)(file, high);
}

// 0x000622c0
DWORD WINAPI Arch_SetFilePointer(HANDLE file, LONG distance, PLONG high, DWORD method)
{
    int slot;
    if (IsCustomFileHandle((DWORD)file) && (slot = FindArchRecordIndexFromHandle(file)) != -1)
    {
        if (method == FILE_BEGIN)
        {
            OpenArchRecords[slot].dwReadPosition = distance;
            OpenArchRecords[slot].pbyteDataCurrent = (BYTE*)((DWORD)OpenArchRecords[slot].pbyteDataStart + (DWORD)distance);
        }
        else if (method == FILE_CURRENT)
        {
            OpenArchRecords[slot].dwReadPosition += distance;
            OpenArchRecords[slot].pbyteDataCurrent = (BYTE*)((DWORD)OpenArchRecords[slot].pbyteDataCurrent + (DWORD)distance);
        }
        else if (method == FILE_END)
        {
            OpenArchRecords[slot].dwReadPosition = OpenArchRecords[slot].dwFileSize;
            OpenArchRecords[slot].pbyteDataCurrent = (BYTE*)((DWORD)OpenArchRecords[slot].pbyteDataStart + OpenArchRecords[slot].dwFileSize);
        }
        return OpenArchRecords[slot].dwReadPosition;
    }
    typedef DWORD(WINAPI * Original)(HANDLE, LONG, PLONG, DWORD);
    return ((Original)Real_SetFilePointer)(file, distance, high, method);
}

// 0x00062360
BOOL WINAPI Arch_CloseHandle(HANDLE file)
{
    int slot;
    if (IsCustomFileHandle((DWORD)file) && (slot = FindArchRecordIndexFromHandle(file)) != -1)
    {
        bArchRecordSlotState[slot] = FALSE;
        return TRUE;
    }
    typedef BOOL(WINAPI * Original)(HANDLE);
    return ((Original)Real_CloseHandle)(file);
}

// 0x000623a0
DWORD WINAPI Arch_GetFileType(HANDLE file)
{
    int slot;
    if (IsCustomFileHandle((DWORD)file) && (slot = FindArchRecordIndexFromHandle(file)) != -1)
        return FILE_TYPE_DISK;
    typedef DWORD(WINAPI * Original)(HANDLE);
    return ((Original)Real_GetFileType)(file);
}

// 0x000623e0
int WINAPI Arch_ShowCursor(BOOL visible)
{
    return visible ? 0 : -1;
}

// 0x000623f0
void ArchiveInstallCursorHook()
{
    Real_ShowCursor = DetourFunction(DetourFindFunction("user32.dll", "ShowCursor"), (BYTE*)Arch_ShowCursor);
}

// 0x00062410
char* FileNameOnly(char* path)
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
char* ExtensionOnly(char* path)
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
char* strtolower(char* name)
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
    if (digest[0] == g_archiveTrackedNameDigests[0][0] && digest[1] == g_archiveTrackedNameDigests[0][1] && digest[2] == g_archiveTrackedNameDigests[0][2] &&
        digest[3] == g_archiveTrackedNameDigests[0][3] && digest[4] == g_archiveTrackedNameDigests[0][4] && pGame)
        ++pGame->m_dwTrackedNameDigestMatches;
    if (digest[0] == g_archiveTrackedNameDigests[1][0] && digest[1] == g_archiveTrackedNameDigests[1][1] && digest[2] == g_archiveTrackedNameDigests[1][2] &&
        digest[3] == g_archiveTrackedNameDigests[1][3] && digest[4] == g_archiveTrackedNameDigests[1][4] && pGame)
        ++pGame->m_dwTrackedNameDigestMatches;
    if (digest[0] == g_archiveTrackedNameDigests[2][0] && digest[1] == g_archiveTrackedNameDigests[2][1] && digest[2] == g_archiveTrackedNameDigests[2][2] &&
        digest[3] == g_archiveTrackedNameDigests[2][3] && digest[4] == g_archiveTrackedNameDigests[2][4] && pGame)
        ++pGame->m_dwTrackedNameDigestMatches;
}

// 0x000625d0
HANDLE WINAPI Arch_CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile)
{
    DWORD index = pFileSystem->GetFileIndex(FileNameOnly((char*)name));
    if (index != 0xffffffff)
    {
        HANDLE handle = CreateArchRecord(index);
        char fileName[264];
        DWORD digest[5];
        strcpy(fileName, FileNameOnly((char*)name));
        strtolower(fileName);
        ArchiveComputeNameDigest(fileName, strlen(fileName), digest);
        ArchivePublishNameDigest(digest);
        return handle;
    }
    typedef HANDLE(WINAPI * Original)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
    return ((Original)Real_CreateFileA)(name, access, share, security, disposition, flags, templateFile);
}

// 0x000626b0
HANDLE WINAPI Arch_CreateFileAWithValidation(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile)
{
    typedef HANDLE(WINAPI * Original)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
    HANDLE file = ((Original)g_archiveRealCreateFileAValidation)(name, access, share, security, disposition, flags, templateFile);
    if (IsCheckableFile(ExtensionOnly((char*)name)))
        CheckFileHash(GetFileNameHash(strtolower(FileNameOnly((char*)name))), file);
    return file;
}

// 0x00062720
void InstallFileSystemHooks()
{
    if (bFileHooksInstalled)
        return;
    memset(OpenArchRecords, 0, 1000);
    memset(bArchRecordSlotState, 0, 200);
    Real_CreateFileA = DetourFunction(DetourFindFunction("kernel32.dll", "CreateFileA"), (BYTE*)Arch_CreateFileA);
    Real_ReadFile = DetourFunction(DetourFindFunction("kernel32.dll", "ReadFile"), (BYTE*)Arch_ReadFile);
    Real_GetFileSize = DetourFunction(DetourFindFunction("kernel32.dll", "GetFileSize"), (BYTE*)Arch_GetFileSize);
    Real_SetFilePointer = DetourFunction(DetourFindFunction("kernel32.dll", "SetFilePointer"), (BYTE*)Arch_SetFilePointer);
    Real_CloseHandle = DetourFunction(DetourFindFunction("kernel32.dll", "CloseHandle"), (BYTE*)Arch_CloseHandle);
    Real_GetFileType = DetourFunction(DetourFindFunction("kernel32.dll", "GetFileType"), (BYTE*)Arch_GetFileType);
    bFileHooksInstalled = TRUE;
}

// 0x00062810
void UninstallFileSystemHooks()
{
    if (!bFileHooksInstalled)
        return;
    DetourRemove(Real_CreateFileA, (BYTE*)Arch_CreateFileA);
    DetourRemove(Real_ReadFile, (BYTE*)Arch_ReadFile);
    DetourRemove(Real_GetFileSize, (BYTE*)Arch_GetFileSize);
    DetourRemove(Real_SetFilePointer, (BYTE*)Arch_SetFilePointer);
    DetourRemove(Real_CloseHandle, (BYTE*)Arch_CloseHandle);
    DetourRemove(Real_GetFileType, (BYTE*)Arch_GetFileType);
    DetourRemove(Real_ShowCursor, (BYTE*)Arch_ShowCursor);
    bFileHooksInstalled = FALSE;
}
