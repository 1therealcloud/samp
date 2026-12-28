//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2017 SA:MP team
//
//----------------------------------------------------------

#ifndef SAMPSRV_FILECHECKS_H
#define SAMPSRV_FILECHECKS_H

DWORD CheckSum(DWORD dwSeed, const void *pData, DWORD dwLength);
int FileCheckSum(char *szFilename, DWORD *pdwCheckSum);

#endif
