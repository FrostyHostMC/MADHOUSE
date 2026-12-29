# MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE.
# usage: RESHADE=... PSBC=... SPIRV=... ./build.sh   (see README.md)
set -e; R=$RESHADE/source; B=$PSBC; mkdir -p o
make -C $B -j$(nproc) libpsbc
for f in effect_lexer effect_preprocessor effect_parser_exp effect_parser_stmt effect_expression effect_symbol_table effect_codegen_spirv; do [ -f o/$f.o ] || clang++ -std=c++20 -w -Wno-c++11-narrowing -O2 -I$R -I$SPIRV/include/spirv/unified1 -c $R/$f.cpp -o o/$f.o & done; wait
clang++ -std=c++20 -w -Wno-c++11-narrowing -O2 -I$R -I$B/libpsbc -I$SPIRV/include/spirv/unified1 fx2ps5.cpp o/*.o -Wl,--start-group $B/libpsbc.a -Wl,--end-group -lpthread -ldl -lm -o fx2ps5
