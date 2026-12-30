# linux server, gcc 3.4.6
# the order of the files is the link order of samp03svr

CC = gcc-3.4
CXX = g++-3.4
CFLAGS = -O2 -c -w -Iamx/ -DLINUX -DSAMPSRV -DAMX_NODYNALOAD

SRC = mathutil.cpp labelpool.cpp ../lzma/Alloc.c ../raknet/BitStream.cpp ../raknet/CheckSum.cpp \
	../raknet/CommandParserInterface.cpp ../raknet/ConnectionGraph.cpp ../raknet/ConsoleServer.cpp \
	../raknet/DS_ByteQueue.cpp ../raknet/DS_HuffmanEncodingTree.cpp ../raknet/DS_Table.cpp \
	../raknet/DataBlockEncryptor.cpp ../raknet/DataCompressor.cpp \
	../raknet/DirectoryDeltaTransfer.cpp ../raknet/EmailSender.cpp ../raknet/FileList.cpp \
	../raknet/FileListTransfer.cpp ../raknet/FileOperations.cpp ../raknet/FullyConnectedMesh.cpp \
	../raknet/GetTime.cpp ../raknet/InternalPacketPool.cpp ../raknet/LightweightDatabaseClient.cpp \
	../raknet/LightweightDatabaseCommon.cpp ../raknet/lightweightdatabaseserver.cpp \
	../raknet/LinuxStrings.cpp ../raknet/LogCommandParser.cpp ../lzma/LzFind.c ../lzma/LzmaDec.c \
	../lzma/LzmaEnc.c ../lzma/LzmaLib.c ../raknet/NatPunchthrough.cpp \
	../raknet/NetworkIDGenerator.cpp ../raknet/NetworkTypes.cpp ../raknet/PacketConsoleLogger.cpp \
	../raknet/PacketFileLogger.cpp ../raknet/PacketLogger.cpp ../raknet/PluginInterface.cpp \
	../raknet/RPCMap.cpp ../raknet/RakClient.cpp ../raknet/RakNetCommandParser.cpp \
	../raknet/RakNetStatistics.cpp ../raknet/RakNetTransport.cpp ../raknet/RakNetworkFactory.cpp \
	../raknet/RakPeer.cpp ../raknet/rakserver.cpp ../raknet/RakSleep.cpp ../raknet/Rand.cpp \
	../raknet/ReliabilityLayer.cpp ../raknet/ReplicaManager.cpp ../raknet/Router.cpp \
	../raknet/DatagramEncryption.cpp ../raknet/SHA1.cpp ../raknet/SimpleMutex.cpp \
	../raknet/SocketLayer.cpp ../raknet/StringCompressor.cpp ../raknet/StringTable.cpp \
	../raknet/SystemAddressList.cpp ../raknet/TCPInterface.cpp ../raknet/TEABlockEncryptor.cpp \
	../raknet/TableSerializer.cpp ../raknet/TelnetTransport.cpp ../raknet/_findfirst.cpp actor.cpp \
	actorpool.cpp amx/amx.c amx/amxDGram.c amx/amxcons.c amx/amxcore.c amx/amxfile.c amx/amxfloat.c \
	amx/amxstring.c amx/amxtime.c ../saco/game/animation.cpp authkeys.cpp console.cpp \
	filechecks.cpp filterscripts.cpp format.cpp gamemodes.cpp gangzonepool.cpp amx/getch.c \
	httpclient.cpp main.cpp menu.cpp menupool.cpp netgame.cpp artwork.cpp netrpc.cpp object.cpp \
	objectpool.cpp pickuppool.cpp player.cpp playerlabels.cpp filetransfer.cpp playerobjects.cpp \
	playertextdraws.cpp playervars.cpp playerpool.cpp plugins.cpp amx/prefix.c query.cpp \
	../raknet/rijndael.cpp runutil.cpp vehicleinfo.cpp SAMapAndreas.cpp scrcore.cpp scrcustom.cpp \
	scrhttp.cpp scrsqlite.cpp scrtimers.cpp servervars.cpp sha256.cpp signer.cpp sqlite/sqlite3.c \
	textdrawpool.cpp vehicle.cpp vehiclepool.cpp whirlpool.cpp ../raknet/AsynchronousFileIO.cpp \
	../raknet/BitStream_NoTemplate.cpp ../raknet/EncodeClassName.cpp exceptions.cpp \
	../raknet/ExtendedOverlappedPool.cpp rcon.cpp rconrpc.cpp specialbuild.cpp \
	../raknet/SystemDatabaseClient.cpp ../raknet/SystemDatabaseServer.cpp

OBJ = $(addsuffix .o,$(basename $(notdir $(SRC))))

vpath %.c amx sqlite ../lzma
vpath %.cpp . ../raknet ../saco/game

# some raknet headers are included in another case
LINKS = ../raknet/RakPeer.h ../raknet/RakPeerInterface.h ../raknet/RakServerInterface.h \
	../raknet/SystemAddressList.h ../raknet/types.h

all: samp03svr

samp03svr: $(OBJ)
	$(CXX) -ldl -lpthread -o $@ $(OBJ)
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

Alloc.o LzFind.o LzmaDec.o LzmaEnc.o LzmaLib.o: CFLAGS += -D_7ZIP_ST
animation.o: CFLAGS += -I../saco

%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.cpp
	$(CXX) $(CFLAGS) $< -o $@

.PHONY: all
