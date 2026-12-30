#!/bin/bash
# Builds what MADHOUSE Link needs into LINKDEP, for the PS5. Put these there first: libdatachannel with its submodules as ldc,
# Mbed TLS 3.6.8 as mbedtls-3.6.8, Opus 1.5.2 as opus-1.5.2. PS5_PAYLOAD_SDK: v0.45, with a crt1.o that knows your firmware.
set -e; W=$LINKDEP; cd $W; MB=$W/mbedtls-3.6.8
cat > mbcfg.h <<'C'
#include "mbedtls/mbedtls_config.h"
#undef MBEDTLS_PSA_CRYPTO_STORAGE_C
#undef MBEDTLS_PSA_ITS_FILE_C
#undef MBEDTLS_NET_C
#undef MBEDTLS_TIMING_C
#undef MBEDTLS_SELF_TEST
#undef MBEDTLS_SSL_PROTO_TLS1_3
#define MBEDTLS_SSL_DTLS_SRTP
#define MBEDTLS_THREADING_C
#define MBEDTLS_THREADING_PTHREAD
C
build() { T=$1; CM=$2; X=$3; O=$W/$T; mkdir -p $O
 $CM -S $MB -B $O/mb $X -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTING=OFF -DENABLE_PROGRAMS=OFF -DMBEDTLS_FATAL_WARNINGS=OFF -DCMAKE_INSTALL_PREFIX=$O/i -DCMAKE_C_FLAGS="-I$W -I$O/i/include -DMBEDTLS_CONFIG_FILE='\"mbcfg.h\"' $4" >/dev/null; cmake --build $O/mb -j8 --target install 2>&1 | grep -E "error|Error" || true
 $CM -S $W/ldc -B $O/dc $X -DCMAKE_INCLUDE_PATH=$O/i/include -DCMAKE_BUILD_TYPE=Release -DUSE_MBEDTLS=ON -DNO_WEBSOCKET=ON -DNO_EXAMPLES=ON -DNO_TESTS=ON -DBUILD_SHARED_LIBS=OFF -DBUILD_SHARED_DEPS_LIBS=OFF -DCMAKE_PREFIX_PATH=$O/i -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=BOTH -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=BOTH -DMbedTLS_DIR=$O/i/lib/cmake/MbedTLS -DCMAKE_C_FLAGS="-I$W -I$O/i/include -DMBEDTLS_CONFIG_FILE='\"mbcfg.h\"' $4" -DCMAKE_CXX_FLAGS="-I$W -I$O/i/include -DMBEDTLS_CONFIG_FILE='\"mbcfg.h\"' $4" 2>&1 | tail -4; cmake --build $O/dc -j8 2>&1 | grep -E "error|Error|undefined" | head -20; find $O -name "*.a" | xargs ls -la | awk '{print $5,$9}'; }

echo ==== PS5; build ps5 $PS5_PAYLOAD_SDK/bin/prospero-cmake "" "-march=znver2"

$PS5_PAYLOAD_SDK/bin/prospero-cmake -S opus-1.5.2 -B ps5/op -DCMAKE_BUILD_TYPE=Release -DOPUS_BUILD_TESTING=OFF -DOPUS_BUILD_PROGRAMS=OFF -DOPUS_DISABLE_INTRINSICS=ON && cmake --build ps5/op -j8
