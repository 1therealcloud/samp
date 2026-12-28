#ifndef FILEHOOKS_H
#define FILEHOOKS_H

#include <windows.h>

#include <static_assert.h>

#pragma pack(push, 1)
struct ARCH_FILE_RECORD
{
    HANDLE hHandle;
    DWORD dwReadPosition, dwFileSize;
    BYTE *pbyteDataStart, *pbyteDataCurrent;
};
#pragma pack(pop)
STATIC_ASSERT(sizeof(ARCH_FILE_RECORD) == 20);
// 0x0016bf60
extern ARCH_FILE_RECORD OpenArchRecords[50];
// 0x0016be98
extern BOOL bArchRecordSlotState[50];
// 0x0016c378
extern BOOL bFileHooksInstalled;
// 0x0016c34c
extern BYTE* Real_GetFileSize;
// 0x0016c350
extern BYTE* Real_SetFilePointer;
// 0x0016c354
extern BYTE* Real_CreateFileA;
// 0x0016c35c
extern BYTE* Real_ReadFile;
// 0x0016c360
extern BYTE* Real_CloseHandle;
// 0x0016c364
extern BYTE* Real_GetFileType;
// 0x0016c368
extern BYTE* Real_ShowCursor;
// 0x00062720
void InstallFileSystemHooks();
// 0x000623f0
void ArchiveInstallCursorHook();
// 0x00062810
void UninstallFileSystemHooks();
// 0x000623e0
int WINAPI Arch_ShowCursor(BOOL visible);
// 0x00140338
extern DWORD iCustomHandle;
// 0x00062000
BOOL IsCustomFileHandle(DWORD handle);
// 0x00062020
int FindUnusedArchRecordIndex();
// 0x00062040
int FindArchRecordIndexFromHandle(HANDLE handle);
// 0x00062070
HANDLE CreateArchRecord(DWORD index);
// This native helper removes ONE trailing space in place, despite the const
// filename type in CreateFileA. Leading separator at byte zero is not skipped.
// 0x00062410
char* FileNameOnly(char* path);
// 0x000624d0
char* strtolower(char* name);
// Additional observed callback; native installer62720 does not install this entry.
// 0x0016c358
extern BYTE* g_archiveRealCreateFileAValidation;
// Three-byte prefix check only: no terminator requirement.
// 0x00061df0
BOOL IsCheckableFile(const char* extension);
// Signed byte accumulation and arithmetic shifts, not unsigned Jenkins hashing.
// 0x00061f90
DWORD GetFileNameHash(const char* name);
// Removes one trailing space, then finds the last non-leading dot.
// 0x00062470
char* ExtensionOnly(char* path);
// Observed digest comparison has no enforcement or published result.
// 0x00061e50
void CheckFileHash(DWORD hash, HANDLE file);
// 0x000626b0
HANDLE WINAPI Arch_CreateFileAWithValidation(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile);
// 0x000625d0
HANDLE WINAPI Arch_CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition, DWORD flags, HANDLE templateFile);
// 0x00062270
DWORD WINAPI Arch_GetFileSize(HANDLE file, PDWORD high);
// 0x00062360
BOOL WINAPI Arch_CloseHandle(HANDLE file);
// 0x000623a0
DWORD WINAPI Arch_GetFileType(HANDLE file);

// Takes the receiver in ECX and no stack arguments.
// 0x00061ff0
void __fastcall NativeIncrementDword0055(void* object);

#endif // FILEHOOKS_H
