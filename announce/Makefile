# SA-MP announce, linux build
# Reproduces the original binary with Debian gcc 3.4.6-5, squeeze binutils and glibc

CXX = g++-3.4
CFLAGS = -w

OBJS = announce.o httpclient.o runutil.o

announce: $(OBJS)
	$(CXX) -s -o $@ $(OBJS)

%.o: %.cpp
	$(CXX) -c $(CFLAGS) $< -o $@

clean:
	rm -f announce $(OBJS)
