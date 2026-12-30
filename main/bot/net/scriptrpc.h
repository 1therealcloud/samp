/*

	SA:MP Multiplayer Modification
	Copyright 2004-2009 SA:MP Team

	file:
		net/scriptrpc.h
	desc:
		RPC handlers of the script functions, header file.

*/

#ifndef SAMPBOT_SCRIPTRPC_H
#define SAMPBOT_SCRIPTRPC_H

// not sent by the server any more
#define RPC_ScrSetVehicleVirtualWorld	"\x31" // 49

void RegisterScriptRPCs(RakClientInterface * pRakClient);
void UnRegisterScriptRPCs(RakClientInterface * pRakClient);

#endif
