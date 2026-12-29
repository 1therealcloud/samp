/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		recording.h
	desc:
		Converter for the recordings of the older versions, header file.

*/

#ifndef SAMPBOT_RECORDING_H
#define SAMPBOT_RECORDING_H

#define RECORDING_VERSION		1000

BOOL ConvertRecording(char *szFileName, DWORD dwSize, int iType);

#endif
