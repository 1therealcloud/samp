# Microsoft Developer Studio Project File - Name="server" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

CFG=server - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "server.mak".
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "server - Win32 Release" (based on "Win32 (x86) Console Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe
# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /D "SAMPSRV" /FR /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /D "_MBCS" /D "SAMPSRV" /FR /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib wsock32.lib /nologo /subsystem:console /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib wsock32.lib /nologo /subsystem:console /machine:I386 /out:"Release/samp-server.exe"
# Begin Target

# Name "server - Win32 Release"
# Begin Group "amx"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\amx\amx.c
# End Source File
# Begin Source File

SOURCE=.\amx\amxcons.c
# End Source File
# Begin Source File

SOURCE=.\amx\amxcore.c
# End Source File
# Begin Source File

SOURCE=.\amx\amxDGram.c
# End Source File
# Begin Source File

SOURCE=.\amx\amxfile.c
# End Source File
# Begin Source File

SOURCE=.\amx\amxfloat.c
# End Source File
# Begin Source File

SOURCE=.\amx\amxstring.c
# End Source File
# Begin Source File

SOURCE=.\amx\amxtime.c
# End Source File
# Begin Source File

SOURCE=.\amx\amx.h
# End Source File
# Begin Source File

SOURCE=.\amx\osdefs.h
# End Source File
# Begin Source File

SOURCE=.\amx\sclinux.h
# End Source File
# End Group
# Begin Group "scripting"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\filterscripts.cpp
# End Source File
# Begin Source File

SOURCE=.\format.cpp
# End Source File
# Begin Source File

SOURCE=.\gamemodes.cpp
# End Source File
# Begin Source File

SOURCE=.\scrcore.cpp
# End Source File
# Begin Source File

SOURCE=.\scrcustom.cpp
# End Source File
# Begin Source File

SOURCE=.\scrtimers.cpp
# End Source File
# Begin Source File

SOURCE=.\filterscripts.h
# End Source File
# Begin Source File

SOURCE=.\format.h
# End Source File
# Begin Source File

SOURCE=.\gamemodes.h
# End Source File
# Begin Source File

SOURCE=.\scrtimers.h
# End Source File
# End Group
# Begin Group "raknet"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\raknet\AES128.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\AsynchronousFileIO.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\BitStream.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\CheckSum.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\DataBlockEncryptor.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\DistributedNetworkObject.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\DistributedNetworkObjectManager.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\DistributedNetworkObjectStub.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\EncodeClassName.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\ExtendedOverlappedPool.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\GetTime.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\HuffmanEncodingTree.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\HuffmanEncodingTreeFactory.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\InternalPacketPool.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\NetworkObject.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\NetworkTypes.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\PacketPool.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\RakClient.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\RakNetStatistics.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\RakNetworkFactory.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\RakPeer.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\RakServer.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\rand.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\ReliabilityLayer.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\RPCNode.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\SHA1.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\SimpleMutex.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\SocketLayer.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\StringCompressor.cpp
# End Source File
# Begin Source File

SOURCE=..\raknet\AES128.h
# End Source File
# Begin Source File

SOURCE=..\raknet\ArrayList.h
# End Source File
# Begin Source File

SOURCE=..\raknet\AsynchronousFileIO.h
# End Source File
# Begin Source File

SOURCE=..\raknet\BigTypes.h
# End Source File
# Begin Source File

SOURCE=..\raknet\BinarySearchTree.h
# End Source File
# Begin Source File

SOURCE=..\raknet\BitStream.h
# End Source File
# Begin Source File

SOURCE=..\raknet\CheckSum.h
# End Source File
# Begin Source File

SOURCE=..\raknet\ClientContextStruct.h
# End Source File
# Begin Source File

SOURCE=..\raknet\DataBlockEncryptor.h
# End Source File
# Begin Source File

SOURCE=..\raknet\DistributedNetworkObject.h
# End Source File
# Begin Source File

SOURCE=..\raknet\DistributedNetworkObjectHeader.h
# End Source File
# Begin Source File

SOURCE=..\raknet\DistributedNetworkObjectManager.h
# End Source File
# Begin Source File

SOURCE=..\raknet\DistributedNetworkObjectStub.h
# End Source File
# Begin Source File

SOURCE=..\raknet\EncodeClassName.h
# End Source File
# Begin Source File

SOURCE=..\raknet\ExtendedOverlappedPool.h
# End Source File
# Begin Source File

SOURCE=..\raknet\GetTime.h
# End Source File
# Begin Source File

SOURCE=..\raknet\HuffmanEncodingTree.h
# End Source File
# Begin Source File

SOURCE=..\raknet\HuffmanEncodingTreeFactory.h
# End Source File
# Begin Source File

SOURCE=..\raknet\HuffmanEncodingTreeNode.h
# End Source File
# Begin Source File

SOURCE=..\raknet\InternalPacket.h
# End Source File
# Begin Source File

SOURCE=..\raknet\InternalPacketPool.h
# End Source File
# Begin Source File

SOURCE=..\raknet\LinkedList.h
# End Source File
# Begin Source File

SOURCE=..\raknet\MTUSize.h
# End Source File
# Begin Source File

SOURCE=..\raknet\Multiplayer.h
# End Source File
# Begin Source File

SOURCE=..\raknet\NetworkObject.h
# End Source File
# Begin Source File

SOURCE=..\raknet\NetworkTypes.h
# End Source File
# Begin Source File

SOURCE=..\raknet\PacketEnumerations.h
# End Source File
# Begin Source File

SOURCE=..\raknet\PacketPool.h
# End Source File
# Begin Source File

SOURCE=..\raknet\PacketPriority.h
# End Source File
# Begin Source File

SOURCE=..\raknet\Queue.h
# End Source File
# Begin Source File

SOURCE=..\raknet\QueueLinkedList.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RakClient.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RakClientInterface.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RakNetStatistics.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RakNetworkFactory.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RakPeer.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RakPeerInterface.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RakServer.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RakServerInterface.h
# End Source File
# Begin Source File

SOURCE=..\raknet\Rand.h
# End Source File
# Begin Source File

SOURCE=..\raknet\ReliabilityLayer.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RPCNode.h
# End Source File
# Begin Source File

SOURCE=..\raknet\RSACrypt.h
# End Source File
# Begin Source File

SOURCE=..\raknet\SHA1.h
# End Source File
# Begin Source File

SOURCE=..\raknet\SimpleMutex.h
# End Source File
# Begin Source File

SOURCE=..\raknet\SocketLayer.h
# End Source File
# Begin Source File

SOURCE=..\raknet\StringCompressor.h
# End Source File
# Begin Source File

SOURCE=..\raknet\Types.h
# End Source File
# End Group
# Begin Source File

SOURCE=.\console.cpp
# End Source File
# Begin Source File

SOURCE=.\main.cpp
# End Source File
# Begin Source File

SOURCE=.\netgame.cpp
# End Source File
# Begin Source File

SOURCE=.\netrpc.cpp
# End Source File
# Begin Source File

SOURCE=.\pickuppool.cpp
# End Source File
# Begin Source File

SOURCE=.\player.cpp
# End Source File
# Begin Source File

SOURCE=.\playerpool.cpp
# End Source File
# Begin Source File

SOURCE=.\query.cpp
# End Source File
# Begin Source File

SOURCE=.\runutil.cpp
# End Source File
# Begin Source File

SOURCE=.\vehicle.cpp
# End Source File
# Begin Source File

SOURCE=.\vehiclepool.cpp
# End Source File
# Begin Source File

SOURCE=.\console.h
# End Source File
# Begin Source File

SOURCE=.\main.h
# End Source File
# Begin Source File

SOURCE=.\netgame.h
# End Source File
# Begin Source File

SOURCE=.\netrpc.h
# End Source File
# Begin Source File

SOURCE=.\pickuppool.h
# End Source File
# Begin Source File

SOURCE=.\player.h
# End Source File
# Begin Source File

SOURCE=.\playerpool.h
# End Source File
# Begin Source File

SOURCE=.\query.h
# End Source File
# Begin Source File

SOURCE=.\runutil.h
# End Source File
# Begin Source File

SOURCE=.\system.h
# End Source File
# Begin Source File

SOURCE=.\vehicle.h
# End Source File
# Begin Source File

SOURCE=.\vehiclepool.h
# End Source File
# End Target
# End Project
