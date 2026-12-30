# linux npc client, gcc 3.4.6, no optimisation
# the order of the files is the link order of samp-npc

CC = gcc-3.4
CXX = g++-3.4
CFLAGS = -c -w -I../server/amx -DLINUX -DSAMPBOT

SRC = ../raknet/AsynchronousFileIO.cpp ../raknet/BitStream_NoTemplate.cpp ../raknet/EncodeClassName.cpp \
	../raknet/ExtendedOverlappedPool.cpp ../raknet/SystemDatabaseClient.cpp \
	../raknet/SystemDatabaseServer.cpp mathutil.cpp ../raknet/BitStream.cpp ../raknet/CheckSum.cpp \
	../raknet/CommandParserInterface.cpp ../raknet/ConnectionGraph.cpp ../raknet/ConsoleServer.cpp \
	../raknet/DS_ByteQueue.cpp ../raknet/DS_HuffmanEncodingTree.cpp ../raknet/DS_Table.cpp \
	../raknet/DataBlockEncryptor.cpp ../raknet/DataCompressor.cpp ../raknet/DirectoryDeltaTransfer.cpp \
	../raknet/EmailSender.cpp ../raknet/FileList.cpp ../raknet/FileListTransfer.cpp \
	../raknet/FileOperations.cpp ../raknet/FullyConnectedMesh.cpp ../raknet/GetTime.cpp \
	../raknet/InternalPacketPool.cpp ../raknet/LightweightDatabaseClient.cpp \
	../raknet/LightweightDatabaseCommon.cpp ../raknet/lightweightdatabaseserver.cpp \
	../raknet/LinuxStrings.cpp ../raknet/LogCommandParser.cpp ../raknet/NatPunchthrough.cpp \
	../raknet/NetworkIDGenerator.cpp ../raknet/NetworkTypes.cpp ../raknet/PacketConsoleLogger.cpp \
	../raknet/PacketFileLogger.cpp ../raknet/PacketLogger.cpp ../raknet/PluginInterface.cpp \
	../raknet/RPCMap.cpp ../raknet/RakClient.cpp ../raknet/RakNetCommandParser.cpp \
	../raknet/RakNetStatistics.cpp ../raknet/RakNetTransport.cpp ../raknet/RakNetworkFactory.cpp \
	../raknet/RakPeer.cpp ../raknet/rakserver.cpp ../raknet/RakSleep.cpp ../raknet/Rand.cpp \
	../raknet/ReliabilityLayer.cpp ../raknet/ReplicaManager.cpp ../raknet/Router.cpp \
	../raknet/DatagramEncryption.cpp ../raknet/SHA1.cpp ../raknet/SimpleMutex.cpp \
	../raknet/SocketLayer.cpp ../raknet/StringCompressor.cpp ../raknet/StringTable.cpp \
	../raknet/SystemAddressList.cpp ../raknet/TCPInterface.cpp ../raknet/TEABlockEncryptor.cpp \
	../raknet/TableSerializer.cpp ../raknet/TelnetTransport.cpp ../raknet/_findfirst.cpp \
	../server/amx/amx.c ../server/amx/amxDGram.c ../server/amx/amxcons.c ../server/amx/amxcore.c \
	../server/amx/amxfile.c ../server/amx/amxfloat.c ../server/amx/amxstring.c ../server/amx/amxtime.c \
	botmode.cpp format.cpp ../server/amx/getch.c main.cpp net/netgame.cpp net/netrpc.cpp \
	net/playerpool.cpp ../server/amx/prefix.c recording.cpp ../raknet/rijndael.cpp runutil.cpp \
	scrcore.cpp scrcustom.cpp net/scriptrpc.cpp scrtimers.cpp net/vehiclepool.cpp

OBJ = $(addsuffix .o,$(basename $(notdir $(SRC))))

vpath %.c ../server/amx
vpath %.cpp . net ../raknet

# some raknet headers are included in another case
LINKS = ../raknet/RakPeer.h ../raknet/RakPeerInterface.h ../raknet/RakServerInterface.h \
	../raknet/SystemAddressList.h ../raknet/types.h

all: samp-npc

samp-npc: $(OBJ)
	$(CXX) -o $@ -ldl -lpthread $(OBJ)
	strip $@

$(OBJ): | $(LINKS)

../raknet/RakPeer.h:
	ln -s rakpeer.h $@
../raknet/RakPeerInterface.h:
	ln -s rakpeerinterface.h $@
../raknet/RakServerInterface.h:
	ln -s rakserverinterface.h $@
../raknet/SystemAddressList.h:
	ln -s systemaddresslist.h $@
../raknet/types.h:
	ln -s Types.h $@

%.o: %.c
	$(CC) $(CFLAGS) -DAMX_NODYNALOAD $< -o $@

%.o: %.cpp
	$(CXX) $(CFLAGS) $< -o $@

.PHONY: all
