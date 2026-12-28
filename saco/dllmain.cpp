#include "archive/ArchiveFS.h"
#include "filehooks.h"
#include "game/hooks.h"
#include "main.h"

#include <process.h>
#include <string.h>

BYTE g_hookHudAspectFix = 1;
// 0x00155488
DWORD g_unused155488 = 0xff00ff;
// 0x0015548c
DWORD g_clientIntegrityFrameMarker = 69;

extern CArchiveFS* g_pArchive;
extern HMODULE g_clientModule;

extern DWORD g_clientStartupMarker;
