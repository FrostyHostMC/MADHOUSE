#!/bin/sh
# Builds MADHOUSE Link. LINKDEP holds libdatachannel (with Mbed TLS), its parts and Opus, built with the SDK. sh build.sh ps5|host
set -e; cd "$(dirname "$0")"; T=$1; O=$LINKDEP/$T
I="-I. -Ips -I$LINKDEP/ldc/include -I$LINKDEP/opus-1.5.2/include -DRTC_STATIC -DRTC_ENABLE_WEBSOCKET=0 -DRTC_ENABLE_MEDIA=1 -ffunction-sections -fdata-sections"
L="$O/dc/libdatachannel.a $O/dc/deps/libsrtp/libsrtp2.a $O/dc/deps/usrsctp/usrsctplib/libusrsctp.a $O/dc/deps/libjuice/libjuice.a $O/i/lib/libmbedtls.a $O/i/lib/libmbedx509.a $O/i/lib/libmbedcrypto.a $O/i/lib/libeverest.a $O/i/lib/libp256m.a $O/op/libopus.a"
if [ "$T" = host ]; then gcc -w -g -DMOCK -Ips -c fake.c -o /tmp/fake.o; g++ -std=c++20 -g -w -DMOCK $I link.cpp /tmp/fake.o $L -lm -lpthread -o /tmp/mhlink; else
B=/tmp/lk; mkdir -p $B; for f in capture pad diag ra_resolve user_service; do ${LINKSDK:-$PS5_PAYLOAD_SDK}/bin/prospero-clang -O2 -std=gnu11 -w -Ips -ffunction-sections -c ps/platform/ps5/$f.c -o $B/$f.o; done
${LINKSDK:-$PS5_PAYLOAD_SDK}/bin/prospero-clang++ -O2 -std=c++20 -w $I link.cpp $B/*.o $L -Wl,--gc-sections -lSceUserService -lpthread -o mhlink.elf; ${LINKSDK:-$PS5_PAYLOAD_SDK}/bin/prospero-strip mhlink.elf; fi
