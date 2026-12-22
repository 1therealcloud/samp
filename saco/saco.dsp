# Microsoft Developer Studio Project File - Name="saco" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=saco - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "saco.mak".
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "saco - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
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
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "C:\Program Files (x86)\Microsoft DirectX 9.0 SDK (Summer 2004)\Include" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib wsock32.lib /nologo /subsystem:windows /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib d3dx9.lib wsock32.lib /nologo /base:"0x77f00000" /subsystem:windows /dll /map:"Release/samp.map" /machine:I386 /out:"Release/samp.dll" /libpath:"C:\Program Files (x86)\Microsoft DirectX 9.0 SDK (Summer 2004)\Lib"
# Begin Target

# Name "saco - Win32 Release"
# Begin Group "net"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\events.cpp
# End Source File
# Begin Source File

SOURCE=.\httpclient.cpp
# End Source File
# Begin Source File

SOURCE=.\net\localplayer.cpp
# End Source File
# Begin Source File

SOURCE=.\net\netgame.cpp
# End Source File
# Begin Source File

SOURCE=.\net\netrpc.cpp
# End Source File
# Begin Source File

SOURCE=.\net\playerpool.cpp
# End Source File
# Begin Source File

SOURCE=.\net\remoteplayer.cpp
# End Source File
# Begin Source File

SOURCE=.\runutil.cpp
# End Source File
# Begin Source File

SOURCE=.\net\scriptrpc.cpp
# End Source File
# Begin Source File

SOURCE=.\net\vehiclepool.cpp
# End Source File
# Begin Source File

SOURCE=.\net\localplayer.h
# End Source File
# Begin Source File

SOURCE=.\net\netgame.h
# End Source File
# Begin Source File

SOURCE=.\net\netrpc.h
# End Source File
# Begin Source File

SOURCE=.\net\playerpool.h
# End Source File
# Begin Source File

SOURCE=.\net\remoteplayer.h
# End Source File
# Begin Source File

SOURCE=.\net\scriptrpc.h
# End Source File
# Begin Source File

SOURCE=.\net\vehiclepool.h
# End Source File
# Begin Source File

SOURCE=.\httpclient.h
# End Source File
# Begin Source File

SOURCE=.\runutil.h
# End Source File
# End Group
# Begin Group "d3dhook"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\d3dhook\IDirect3DDevice9Hook.cpp
# End Source File
# Begin Source File

SOURCE=.\d3dhook\IDirect3DDevice9Hook.h
# End Source File
# End Group
# Begin Group "client"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\anticheat.cpp
# End Source File
# Begin Source File

SOURCE=.\chatwindow.cpp
# End Source File
# Begin Source File

SOURCE=.\cmdprocs.cpp
# End Source File
# Begin Source File

SOURCE=.\cmdwindow.cpp
# End Source File
# Begin Source File

SOURCE=.\deathwindow.cpp
# End Source File
# Begin Source File

SOURCE=.\exceptions.cpp
# End Source File
# Begin Source File

SOURCE=.\filehooks.cpp
# End Source File
# Begin Source File

SOURCE=.\filesystem.cpp
# End Source File
# Begin Source File

SOURCE=.\helpdialog.cpp
# End Source File
# Begin Source File

SOURCE=.\label.cpp
# End Source File
# Begin Source File

SOURCE=.\netstats.cpp
# End Source File
# Begin Source File

SOURCE=.\newplayertags.cpp
# End Source File
# Begin Source File

SOURCE=.\playertags.cpp
# End Source File
# Begin Source File

SOURCE=.\scoreboard.cpp
# End Source File
# Begin Source File

SOURCE=.\subclass.cpp
# End Source File
# Begin Source File

SOURCE=.\anticheat.h
# End Source File
# Begin Source File

SOURCE=.\chatwindow.h
# End Source File
# Begin Source File

SOURCE=.\cmdprocs.h
# End Source File
# Begin Source File

SOURCE=.\cmdwindow.h
# End Source File
# Begin Source File

SOURCE=.\deathwindow.h
# End Source File
# Begin Source File

SOURCE=.\detours.h
# End Source File
# Begin Source File

SOURCE=.\filehooks.h
# End Source File
# Begin Source File

SOURCE=.\filesystem.h
# End Source File
# Begin Source File

SOURCE=.\helpdialog.h
# End Source File
# Begin Source File

SOURCE=.\label.h
# End Source File
# Begin Source File

SOURCE=.\netstats.h
# End Source File
# Begin Source File

SOURCE=.\newplayertags.h
# End Source File
# Begin Source File

SOURCE=.\outputdebugstring.h
# End Source File
# Begin Source File

SOURCE=.\playertags.h
# End Source File
# Begin Source File

SOURCE=.\resource.h
# End Source File
# Begin Source File

SOURCE=.\scoreboard.h
# End Source File
# End Group
# Begin Group "game"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\game\aimstuff.cpp
# End Source File
# Begin Source File

SOURCE=.\game\camera.cpp
# End Source File
# Begin Source File

SOURCE=.\game\cheats.cpp
# End Source File
# Begin Source File

SOURCE=.\game\debug.cpp
# End Source File
# Begin Source File

SOURCE=.\game\entity.cpp
# End Source File
# Begin Source File

SOURCE=.\game\game.cpp
# End Source File
# Begin Source File

SOURCE=.\game\hooks.cpp
# End Source File
# Begin Source File

SOURCE=.\game\keystuff.cpp
# End Source File
# Begin Source File

SOURCE=.\game\patches.cpp
# End Source File
# Begin Source File

SOURCE=.\game\playerped.cpp
# End Source File
# Begin Source File

SOURCE=.\game\scripting.cpp
# End Source File
# Begin Source File

SOURCE=.\game\util.cpp
# End Source File
# Begin Source File

SOURCE=.\game\vehicle.cpp
# End Source File
# Begin Source File

SOURCE=.\game\address.h
# End Source File
# Begin Source File

SOURCE=.\game\aimstuff.h
# End Source File
# Begin Source File

SOURCE=.\game\camera.h
# End Source File
# Begin Source File

SOURCE=.\game\common.h
# End Source File
# Begin Source File

SOURCE=.\game\debug.h
# End Source File
# Begin Source File

SOURCE=.\game\entity.h
# End Source File
# Begin Source File

SOURCE=.\game\game.h
# End Source File
# Begin Source File

SOURCE=.\game\keystuff.h
# End Source File
# Begin Source File

SOURCE=.\game\playerped.h
# End Source File
# Begin Source File

SOURCE=.\game\scripting.h
# End Source File
# Begin Source File

SOURCE=.\game\util.h
# End Source File
# Begin Source File

SOURCE=.\game\vehicle.h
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

SOURCE=.\main.cpp
# End Source File
# Begin Source File

SOURCE=.\main.h
# End Source File
# Begin Source File

SOURCE=.\exceptbox.rc
# End Source File
# End Target
# End Project
