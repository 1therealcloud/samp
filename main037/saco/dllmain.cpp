#include "archive/ArchiveFS.h"
#include "filehooks.h"
#include "game/hooks.h"
#include "main.h"

#include <process.h>
#include <string.h>

BYTE byteHudAspectFix = 1;
// 0x00155488
DWORD dwDllUnused = 0xff00ff;
// 0x0015548c
DWORD dwIntegrityFrameMarker = 69;

extern CArchiveFS* pFileSystem;
extern HMODULE hInstance;

extern DWORD dwStartupMarker;
