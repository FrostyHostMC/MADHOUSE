# DEP holds libarchive, liblzma and zlib built with the SDK (see README.md)
ifndef PS5_PAYLOAD_SDK
$(error PS5_PAYLOAD_SDK is undefined)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
DEP ?= deps
W := -Wall -Wno-misleading-indentation -Wno-format-truncation
# the unpacker for Unreal's compressed files: ooz by Powzix, without its command line (GPL-3.0)
OOZF := -O2 -std=c++11 -w -fpermissive -fno-exceptions -fno-rtti -fno-strict-aliasing -fno-threadsafe-statics
ooz.o: ooz/kraken.cpp ooz/win.h
	$(CXX) $(OOZF) -msse4.1 -c -o $@ $<
madhouse.elf: ooz.o main.c ucmerge.h uetex.h ozpack.h ooz/kraken.cpp ooz/win.h pads.h belong.h kinds.h uecheck.h glacier.h glent.h sound.h win.h winmod.h imgv3.h iso.h discs.h cod.h codx.h logs.h core.h arc.h merge.h fit.h ins.h port.h side.h zdir.h sample.h net2.h tls_config.h dll.h plug.h scripts.h start.h follow.h roots.h util.h assets.h ps4.h far.h ue/uefind.c ue/fx.c ue/map/automap.c ue/map/automap.h ue/pe/sig.h ue/pe/gmap.h pcmod.h
	$(CC) -O2 $(W) -I$(DEP)/ps5/include -DMBEDTLS_CONFIG_FILE='"tls_config.h"' -I. -o $@ main.c ooz.o ue/uefind.c ue/fx.c ue/map/automap.c -L$(DEP)/ps5/lib -larchive -llzma -lz -lmbedtls -lmbedx509 -lmbedcrypto -lSceAudioOut -lSceUserService -lSceSystemService -lSceHttp -lSceSsl -lSceNet -lSceAppInstUtil -lpthread
	$(STRIP) $@
assets.h: link/mhlink.elf.xz pads/madds4.elf.xz index.src.html screen.js keysay.js style.css icon0.png notify.png embed.py word.py hero.png home_b.png home_f.png cover_b.png cover_f.png cyl.png cut.png tick.wav spin.wav shot.wav open.wav lofi1.m4a lofi2.m4a lofi3.m4a tick.m4a spin.m4a shot.m4a open.m4a tick.mp4 spin.mp4 shot.mp4 open.mp4 pic0.dds.xz pic1.dds.xz font.woff2 head.woff2 ue/madhouse-ue.elf ue/gta4.dll.xz ue/pe/lib/cpplib.xz main.c
	python3 embed.py
# MADHOUSE Link, the part that connects phones and PCs. LINKDEP holds libdatachannel, Mbed TLS and Opus built with the SDK (link/README.md)
link/mhlink.elf.xz: link/link.cpp
	sh link/build.sh ps5 && xz -9e -k -f link/mhlink.elf
pads/madds4.elf.xz: $(wildcard pads/*.c pads/*.h)
	sh pads/build.sh && xz -9e -k -f pads/madds4.elf
mock: main.c ucmerge.h uetex.h ozpack.h ooz/kraken.cpp ooz/win.h pads.h belong.h kinds.h uecheck.h glacier.h glent.h sound.h win.h winmod.h imgv3.h iso.h discs.h cod.h codx.h logs.h core.h arc.h merge.h fit.h ins.h port.h side.h zdir.h sample.h dll.h plug.h scripts.h start.h follow.h roots.h util.h assets.h far.h ue/uefind.c ue/fx.c ue/map/automap.c ue/pe/sig.h pcmod.h
	c++ $(OOZF) -msse4.1 -g -c -o ooz-host.o ooz/kraken.cpp
	cc -D_GNU_SOURCE -DMOCK $(XT) -DROOTFS='"/tmp/ps5"' -g -O1 -fsanitize=address,undefined $(W) -I$(DEP)/host/include -DMBEDTLS_CONFIG_FILE='"tls_config.h"' -I. -o $@ main.c ooz-host.o ue/uefind.c ue/fx.c ue/map/automap.c -L$(DEP)/host/lib -larchive -llzma -lz -lmbedtls -lmbedx509 -lmbedcrypto -lm -lpthread
# Windows' way of calling isn't in the console's compiler target, so these are built for FreeBSD, which passes everything else the same way
PE := ue/pe/d3d.o ue/pe/unreal.o ue/pe/pe64.o ue/pe/win64.o ue/pe/except.o ue/pe/x64.o
PEF := --target=x86_64-unknown-freebsd11 -fPIC -fno-stack-protector -mcmodel=small -isystem $(PS5_PAYLOAD_SDK)/target/include -O2 -march=znver2 -std=gnu11 -Wall -Wno-misleading-indentation -Wno-incompatible-pointer-types -Wno-unreachable-code-generic-assoc
ue/pe/%.o: ue/pe/%.c ue/pe/pe.h ue/pe/sig.h ue/pe/gmap.h ue/hookcode.h ue/engine.h ue/box.h
	clang $(PEF) -c -o $@ $<
ue/pe/x64.o: ue/pe/x64.S
	clang $(PEF) -c -o $@ $<
ue/engine.o: ue/engine.c ue/engine.h ue/uefind.h ue/box.h ue/ue4ss.inc ue/u4names.h ue/hookcode.h ue/unity.inc ue/gta4.inc ue/x86win.inc ue/x86cpu.h ue/x86imp.inc ue/crash.inc
	clang $(PEF) -Wno-unused-function -DLUA_USE_POSIX -DASCII_CTYPE -c -o $@ $<
UE := $(PE) ue/engine.o ue/ue_ps5.c ue/box.c ue/menu.c ue/gfx.c ue/fx.c ue/uefind.c ue/thunks.S
ue/prelude_gen.c: ue/cs/gta4.lua ue/cs/gta4_sigs.txt ue/cs/gta4_other.txt ue/prelude.lua ue/cs/cil.lua ue/cs/bcl.lua ue/cs/unity.lua ue/cs/loaders.lua ue/gen.py
	python3 ue/gen.py $@ prelude=ue/prelude.lua cil=ue/cs/cil.lua bcl=ue/cs/bcl.lua unity=ue/cs/unity.lua loaders=ue/cs/loaders.lua gta4=ue/cs/gta4.lua gta4s=ue/cs/gta4_sigs.txt gta4o=ue/cs/gta4_other.txt
ue/lua_ps5.o: ue/lua/onelua.c
	$(CC) -O2 -std=gnu11 -w -DMAKE_LIB -DLUA_USE_POSIX -c -o $@ $<
ue/madhouse-ue.elf: $(UE) ue/pe/pe.h ue/pe/sig.h ue/pe/gmap.h ue/unity.inc ue/gta4.inc ue/x86win.inc ue/x86cpu.h ue/x86imp.inc ue/hookcode.h ue/crash.inc ue/ue4ss.inc ue/u4names.h ue/engine.h ue/box.h ue/gfx.h ue/gfx_fx.h ue/gfx_shader.h ue/menu_font.h ue/uefind.h ue/prelude_gen.c ue/lua_ps5.o
	$(CC) -O2 -std=gnu11 $(W) -o $@ $(UE) ue/prelude_gen.c ue/lua_ps5.o -lpthread
	$(STRIP) $@
# only needed after changing the shader; wants clang and LLVM 18 with the AMDGPU target
gpu:
	python3 ue/gpu/build.py
.PHONY: gpu
# the PS4 version: make ps4 PS4_PAYLOAD_SDK=... (DEP/ps4 holds the same libraries, built with that SDK)
ps4: assets.h
	$(PS4_PAYLOAD_SDK)/bin/orbis-clang++ $(OOZF) -march=btver2 -c -o ooz-ps4.o ooz/kraken.cpp
	$(PS4_PAYLOAD_SDK)/bin/orbis-clang -O2 -march=btver2 $(W) -DMH_PS4 -DMH_NOSMP -I$(DEP)/ps4/include -DMBEDTLS_CONFIG_FILE='"tls_config.h"' -I. -o madhouse-ps4.elf main.c ooz-ps4.o ue/uefind.c ue/fx.c ue/map/automap.c -L$(DEP)/ps4/lib -larchive -llzma -lz -lmbedall -lSceUserService -lSceSystemService -lSceHttp -lSceSsl -lSceNet -lSceAppInstUtil -lpthread
	$(PS4_PAYLOAD_SDK)/bin/orbis-strip madhouse-ps4.elf
.PHONY: ps4
