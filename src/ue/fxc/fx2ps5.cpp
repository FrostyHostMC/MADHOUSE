// MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE.
// a ReShade .fx file -> PS5 graphics code, one line per pass
#include "effect_parser.hpp"
#include "effect_codegen.hpp"
#include "effect_preprocessor.hpp"
#include "psbc_compile.h"
#include <spirv.hpp>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <map>
#include <cstring>
int main(int c, char **v) {
  int bad = 0, passes = 0; for (int f = 1; f < c; f++) { std::string file = v[f], name = std::filesystem::path(file).filename().string();
    reshadefx::preprocessor pp; pp.add_include_path(getenv("FX_INCLUDE") ? getenv("FX_INCLUDE") : "."); pp.add_include_path(std::filesystem::path(file).parent_path());
    for (auto &m : std::map<std::string, std::string>{{"__RESHADE__", "60900"}, {"__RESHADE_PERFORMANCE_MODE__", "0"}, {"__RENDERER__", "0xb000"}, {"__APPLICATION__", "0"}, {"__VENDOR__", "0x1002"}, {"__DEVICE__", "0"}, {"BUFFER_WIDTH", "3840"}, {"BUFFER_HEIGHT", "2160"}, {"BUFFER_RCP_WIDTH", "(1.0 / BUFFER_WIDTH)"}, {"BUFFER_RCP_HEIGHT", "(1.0 / BUFFER_HEIGHT)"}, {"BUFFER_COLOR_SPACE", "1"}, {"BUFFER_COLOR_FORMAT", "28"}, {"BUFFER_COLOR_BIT_DEPTH", "8"}, {"BUFFER_COLOR_DEPTH", "8"}}) pp.add_macro_definition(m.first, m.second);
    reshadefx::parser ps; ps.set_codegen_spirv(true, false, false, false, false);
    pp.append_string("#define tex2Doffset(s, coords, offset) tex2D(s, coords, offset)\n#define tex2Dlodoffset(s, coords, offset) tex2Dlod(s, coords, offset)\n#define tex2Dgather(s, t, c) tex2Dgather##c(s, t)\n#define tex2Dgatheroffset(s, t, o, c) tex2Dgather##c(s, t, o)\n#define tex2Dgather0 tex2DgatherR\n#define tex2Dgather1 tex2DgatherG\n#define tex2Dgather2 tex2DgatherB\n#define tex2Dgather3 tex2DgatherA\n");
    if (!pp.append_file(file) || !ps.parse(pp.output())) { std::string e = pp.errors() + ps.errors(); printf("NOREAD %s %s\n", name.c_str(), e.substr(0, 200).c_str()); bad++; continue; }
    auto &m = ps.output()->module(); int ok = 0, n = 0; size_t size = 0; std::string why;
    for (auto &t : m.techniques) for (auto &p : t.passes) { std::string e = p.cs_entry_point.empty() ? p.ps_entry_point : p.cs_entry_point; if (e.empty()) continue; n++; passes++; std::string code, a, er;
      if (!ps.output()->assemble_code_for_entry_point(e, code, a, er)) { why = "assemble: " + er; continue; }
      std::vector<uint32_t> w(code.size() / 4); memcpy(w.data(), code.data(), w.size() * 4); std::map<uint32_t, uint32_t> set; std::string ent = e;
      for (size_t i = 5; i < w.size(); i += w[i] >> 16) { uint32_t op = w[i] & 0xffff; if (!(w[i] >> 16)) break; if (op == spv::OpDecorate && w[i + 2] == spv::DecorationDescriptorSet) { set[w[i + 1]] = w[i + 3]; w[i + 3] = 0; } if (op == spv::OpEntryPoint) ent = (const char *)&w[i + 3]; }
      for (size_t i = 5; i < w.size(); i += w[i] >> 16) { if (!(w[i] >> 16)) break; if ((w[i] & 0xffff) == spv::OpDecorate && w[i + 2] == spv::DecorationBinding) { uint32_t s = set[w[i + 1]]; w[i + 3] += s == 1 ? 1 : s == 2 ? 17 : 0; } }
      PsbcCompileOptions o{PSBC_TARGET_PS5, p.cs_entry_point.empty() ? PSBC_STAGE_FRAGMENT : PSBC_STAGE_COMPUTE, ent.c_str(), true}; PsbcShaderOutput out{}; PsbcResult r = psbc_compile_shader(w.data(), w.size() * 4, &o, &out);
      if (r) { why = psbc_result_string(r); continue; } ok++; size += out.size; if (getenv("DUMP")) std::ofstream(std::string(getenv("DUMP")) + "/" + e + ".sb", std::ios::binary).write((char *)out.data, out.size); psbc_free_output(&out); }
    printf("%s %s passes %d/%d, %zu bytes %s\n", ok == n && n ? "OK" : "PART", name.c_str(), ok, n, size, why.c_str()); bad += !(ok == n && n); }
  return bad != 0;
}
