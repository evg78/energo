#!/bin/bash
set -e; cd "$(dirname "$0")/.."
python3 tools/pack.py >/dev/null
SDK=${SDK:-/home/claude/pb/sdk/SDK-B288/usr}; R=$SDK/arm-obreey-linux-gnueabi/sysroot; DEP=${DEP:-/home/claude/pb/deps/out}; INC="-Ibuild -Isrc -I$DEP/include"
case "$1" in
host) sed 's/%progbits/@progbits/' build/data.S > build/datah.S; g++ -std=gnu++14 -O1 -g -Wall -Wno-unused-function -Wno-format-truncation ${SAN} -Isim $INC $(pkg-config --cflags freetype2) src/*.cpp sim/sim.cpp build/datah.S -o build/kombain_host $(pkg-config --libs freetype2) -lz -lpthread -ldl;;
arm) export LD_LIBRARY_PATH=$SDK/lib; $SDK/bin/arm-obreey-linux-gnueabi-g++ -std=gnu++14 -O2 -Wall -Wno-unused-function -fvisibility=hidden -fvisibility-inlines-hidden -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--exclude-libs,ALL -Wl,--version-script=tools/hide.map -s $INC -I$R/usr/local/include -I$R/usr/include/freetype2 -DKB_STATIC src/*.cpp build/data.S -o build/kombain.app -L$R/usr/local/lib -linkview $DEP/lib/libcurl.a $DEP/lib/libmbedtls.a $DEP/lib/libmbedx509.a $DEP/lib/libmbedcrypto.a $DEP/lib/libeverest.a $DEP/lib/libp256m.a $R/usr/lib/libz.a -lrt -lpthread -ldl -static-libstdc++ -static-libgcc -Wl,-rpath-link,$R/usr/lib:$R/usr/local/lib; ls -la build/kombain.app;;
armsim) export LD_LIBRARY_PATH=$SDK/lib; mkdir -p build/armlib; $SDK/bin/arm-obreey-linux-gnueabi-g++ -std=gnu++14 -O2 -shared -fPIC -Isim -I$R/usr/include/freetype2 sim/sim.cpp -o build/armlib/libinkview.so -lfreetype;;
esac
