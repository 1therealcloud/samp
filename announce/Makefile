# SA-MP announce, linux build
# Reproduces the cpp5 binary with Red Hat gcc 3.2.2-5

CXX = g++
CFLAGS = -w

OBJS = announce.o httpclient.o runutil.o

announce: $(OBJS)
	$(CXX) -o $@ $(OBJS)

%.o: %.cpp
	$(CXX) -c $(CFLAGS) $< -o $@

clean:
	rm -f announce $(OBJS)
