# DEP holds libarchive, liblzma and zlib built with the SDK (see README.md)
ifndef PS5_PAYLOAD_SDK
$(error PS5_PAYLOAD_SDK is undefined)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
DEP ?= deps
W := -Wall -Wno-misleading-indentation -Wno-format-truncation
madhouse.elf: main.c core.h arc.h merge.h fit.h side.h zdir.h sample.h scripts.h start.h follow.h roots.h util.h assets.h ue/uefind.c ue/fx.c
	$(CC) -O2 $(W) -I$(DEP)/ps5/include -o $@ main.c ue/uefind.c ue/fx.c -L$(DEP)/ps5/lib -larchive -llzma -lz -lSceUserService -lSceSystemService -lSceHttp -lSceSsl -lSceNet -lSceAppInstUtil -lpthread
	$(STRIP) $@
assets.h: index.src.html style.css icon0.png embed.py word.py hero.png home_b.png home_f.png cover_b.png cover_f.png cyl.png cut.png tick.wav spin.wav shot.wav open.wav pic0.dds.xz pic1.dds.xz font.woff2 head.woff2 ue/madhouse-ue.elf main.c
	python3 embed.py
mock: main.c core.h arc.h merge.h fit.h side.h zdir.h sample.h scripts.h start.h follow.h roots.h util.h assets.h ue/uefind.c ue/fx.c
	cc -D_GNU_SOURCE -DMOCK -DROOTFS='"/tmp/ps5"' -g -O1 -fsanitize=address,undefined $(W) -I$(DEP)/host/include -o $@ main.c ue/uefind.c ue/fx.c -L$(DEP)/host/lib -larchive -llzma -lz -lm -lpthread
UE := ue/ue_ps5.c ue/box.c ue/engine.c ue/gfx.c ue/fx.c ue/uefind.c ue/thunks.S
ue/prelude_gen.c: ue/prelude.lua
	python3 -c "s=open('ue/prelude.lua','rb').read();open('ue/prelude_gen.c','w').write('const char eng_prelude[]={'+','.join(map(str,s))+',0};const unsigned eng_prelude_len=%d;'%len(s))"
ue/lua_ps5.o: ue/lua/onelua.c
	$(CC) -O2 -std=gnu11 -w -DMAKE_LIB -DLUA_USE_POSIX -c -o $@ $<
ue/madhouse-ue.elf: $(UE) ue/engine.h ue/box.h ue/gfx.h ue/gfx_fx.h ue/gfx_shader.h ue/uefind.h ue/prelude_gen.c ue/lua_ps5.o
	$(CC) -O2 -std=gnu11 $(W) -o $@ $(UE) ue/prelude_gen.c ue/lua_ps5.o -lpthread
	$(STRIP) $@
# only needed after changing the shader; wants clang and LLVM 18 with the AMDGPU target
gpu:
	python3 ue/gpu/build.py
.PHONY: gpu
