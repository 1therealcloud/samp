# linux server and npc, gcc 3.4.6
# docker build -t samp docker
# docker run --rm -v .:/src samp

FROM --platform=linux/386 debian/eol:squeeze

RUN echo 'deb [trusted=yes] http://archive.debian.org/debian squeeze main' > /etc/apt/sources.list \
	&& apt-get -o Acquire::Check-Valid-Until=false update \
	&& apt-get -y --force-yes install binutils libc6=2.11.3-4 libc-bin=2.11.3-4 libc6-dev=2.11.3-4 libstdc++6 make wget

# gcc 3.4 is from etch, squeeze does not have it
RUN mkdir /deb && cd /deb \
	&& for p in gcc-3.4-base cpp-3.4 gcc-3.4 g++-3.4 libstdc++6-dev; do \
		wget -q http://archive.debian.org/debian/pool/main/g/gcc-3.4/${p}_3.4.6-5_i386.deb || exit 1; \
	done \
	&& dpkg -i --force-all *.deb

# built in a copy, a windows folder is slow and not case sensitive
CMD set -e; \
	for v in main main037; do \
		mkdir -p /build/$v; \
		cd /src/$v; \
		tar cf - --exclude='*.o' --exclude=samp03svr --exclude=samp-npc bot lzma raknet saco server ttmath | tar xf - -C /build/$v; \
		make -j8 -C /build/$v/server; \
		make -j8 -C /build/$v/bot; \
		cp /build/$v/server/samp03svr server/; \
		cp /build/$v/bot/samp-npc bot/; \
	done
