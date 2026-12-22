# SA-MP 0.1b-r2 linux server. Reproduces the cpp5 binary with Gentoo gcc 3.3.6-r1, glibc 2.4
# The object order is the link order of the original binary, do not sort it.

CC = gcc
CXX = g++
CFLAGS = -w -Iamx/ -DLINUX -DSAMPSRV

SERVER = console.o filterscripts.o format.o gamemodes.o main.o netgame.o netrpc.o pickuppool.o \
	player.o playerpool.o query.o runutil.o scrcore.o scrcustom.o scrtimers.o vehicle.o \
	vehiclepool.o
RAKNET = ../raknet/AES128.o ../raknet/AsynchronousFileIO.o ../raknet/BitStream.o \
	../raknet/CheckSum.o ../raknet/DataBlockEncryptor.o \
	../raknet/DistributedNetworkObject.o ../raknet/DistributedNetworkObjectManager.o \
	../raknet/DistributedNetworkObjectStub.o ../raknet/EncodeClassName.o \
	../raknet/ExtendedOverlappedPool.o ../raknet/GetTime.o \
	../raknet/HuffmanEncodingTree.o ../raknet/HuffmanEncodingTreeFactory.o \
	../raknet/InternalPacketPool.o ../raknet/NetworkObject.o ../raknet/NetworkTypes.o \
	../raknet/PacketPool.o ../raknet/RPCNode.o ../raknet/RakClient.o ../raknet/RakNetStatistics.o \
	../raknet/RakNetworkFactory.o ../raknet/RakPeer.o ../raknet/RakServer.o \
	../raknet/ReliabilityLayer.o ../raknet/SHA1.o \
	../raknet/SimpleMutex.o ../raknet/SocketLayer.o ../raknet/StringCompressor.o ../raknet/rand.o
AMX = amx/amx.o amx/amxDGram.o amx/amxcons.o amx/amxcore.o amx/amxfile.o amx/amxfloat.o \
	amx/amxstring.o amx/amxtime.o amx/getch.o amx/prefix.o

samp01b: $(SERVER) $(RAKNET) $(AMX)
	$(CXX) -o $@ -ldl -lpthread $(SERVER) $(RAKNET) $(AMX)

%.o: %.cpp
	$(CXX) -c $(CFLAGS) $< -o $@

%.o: %.c
	$(CC) -c $(CFLAGS) $< -o $@

clean:
	rm -f samp01b $(SERVER) $(RAKNET) $(AMX)
