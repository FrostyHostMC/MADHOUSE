-- MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE.
-- Runs .NET script mods (C# DLLs) without Windows or .NET: reads the DLL's own instructions and turns each method into Lua
-- the first time it is called. Nothing here knows any game or mod. The game side is a connector (X), see unity.lua.
local cil = { classes = {}, byname = {}, asms = {}, X = nil }
local unpack_, sub, byte, fmt = string.unpack, string.sub, string.byte, string.format
local B = {}; cil.B = B                       -- built-in .NET classes, filled by bcl.lua

-- the file --------------------------------------------------------------------
local TN = { [0] = "Module", "TypeRef", "TypeDef", "FieldPtr", "Field", "MethodPtr", "Method", "ParamPtr", "Param", "InterfaceImpl", "MemberRef", "Constant", "CustomAttribute", "FieldMarshal", "DeclSecurity", "ClassLayout", "FieldLayout", "StandAloneSig", "EventMap", "EventPtr", "Event", "PropertyMap", "PropertyPtr", "Property", "MethodSemantics", "MethodImpl", "ModuleRef", "TypeSpec", "ImplMap", "FieldRVA", "ENCLog", "ENCMap", "Assembly", "AssemblyProcessor", "AssemblyOS", "AssemblyRef", "AssemblyRefProcessor", "AssemblyRefOS", "File", "ExportedType", "ManifestResource", "NestedClass", "GenericParam", "MethodSpec", "GenericParamConstraint" }
local CODED = { TypeDefOrRef = { 2, 2, 1, 27 }, HasConstant = { 2, 4, 8, 23 }, HasCustomAttribute = { 5, 6, 4, 1, 2, 8, 9, 10, 0, 14, 23, 20, 17, 26, 27, 32, 35, 38, 39, 40, 42, 44, 43 }, HasFieldMarshal = { 1, 4, 8 }, HasDeclSecurity = { 2, 2, 6, 32 }, MemberRefParent = { 3, 2, 1, 26, 6, 27 }, HasSemantics = { 1, 20, 23 }, MethodDefOrRef = { 1, 6, 10 }, MemberForwarded = { 1, 4, 6 }, Implementation = { 2, 38, 35, 39 }, CustomAttributeType = { 3, 0, 0, 6, 10, 0 }, ResolutionScope = { 2, 0, 26, 35, 1 }, TypeOrMethodDef = { 1, 2, 6 } }
local SCHEMA = { [0] = "2sggg", "cResolutionScope;ss", "4sscTypeDefOrRef;i4;i6;", "i4;", "2sb", "i6;", "422sbi8;", "i8;", "22s", "i2;cTypeDefOrRef;", "cMemberRefParent;sb", "2cHasConstant;b", "cHasCustomAttribute;cCustomAttributeType;b", "cHasFieldMarshal;b", "2cHasDeclSecurity;b", "24i2;", "4i4;", "b", "i2;i20;", "i20;", "2scTypeDefOrRef;", "i2;i23;", "i23;", "2sb", "2i6;cHasSemantics;", "i2;cMethodDefOrRef;cMethodDefOrRef;", "s", "b", "2cMemberForwarded;si26;", "4i4;", "44", "4", "422224bss", "4", "444", "22224bssb", "4i35;", "444i35;", "4sb", "44sscImplementation;", "44scImplementation;", "i2;i2;", "22cTypeOrMethodDef;s", "cMethodDefOrRef;b", "i42;cTypeDefOrRef;" }
local function open(data, label)
  if sub(data, 1, 2) ~= "MZ" then return nil, "not a DLL" end
  local pe = unpack_("<I4", data, 0x3D) + 1; if sub(data, pe, pe + 3) ~= "PE\0\0" then return nil, "not a DLL" end
  local nsec, optn = unpack_("<I2", data, pe + 6), unpack_("<I2", data, pe + 20); local opt = pe + 24; local magic = unpack_("<I2", data, opt)
  local dir = opt + (magic == 0x20B and 112 or 96) + 14 * 8; if optn < 112 or dir + 8 > opt + optn then return nil, "native" end; local crva = unpack_("<I4", data, dir); if crva == 0 then return nil, "native" end
  local secs = {}; for i = 0, nsec - 1 do local s = opt + optn + i * 40; local vs, va, rs, ro = unpack_("<I4I4I4I4", data, s + 8); secs[i + 1] = { va = va, n = math.max(vs, rs), ro = ro } end
  local function at(rva) for _, s in ipairs(secs) do if rva >= s.va and rva < s.va + s.n then return rva - s.va + s.ro + 1 end end end
  local c = at(crva); local md = at(unpack_("<I4", data, c + 8)); if not md or unpack_("<I4", data, md) ~= 0x424A5342 then return nil, "damaged" end
  local vl = unpack_("<I4", data, md + 12); local p = md + 16 + vl; local ns = unpack_("<I2", data, p + 2); p = p + 4; local st = {}
  for _ = 1, ns do local o, n = unpack_("<I4I4", data, p); local nm = unpack_("z", data, p + 8); st[nm] = { md + o, n }; p = p + 8 + ((#nm + 4) & ~3) end
  local T = st["#~"] or st["#-"]; if not T then return nil, "damaged" end; local t = T[1]; local heap = byte(data, t + 6); local valid = unpack_("<I8", data, t + 8); p = t + 24; local rows = {}
  for i = 0, 63 do if valid >> i & 1 == 1 then rows[i] = unpack_("<I4", data, p); p = p + 4 else rows[i] = 0 end end
  local A = { data = data, at = at, st = st, rows = rows, name = label, tab = {}, cache = {} }
  local sS, sG, sB = heap & 1 ~= 0 and "I4" or "I2", heap & 2 ~= 0 and "I4" or "I2", heap & 4 ~= 0 and "I4" or "I2"
  for i = 0, 44 do if rows[i] > 0 then local f, k, s = "<", {}, SCHEMA[i]; local q = 1
      while q <= #s do local ch = sub(s, q, q); q = q + 1
        if ch == "2" or ch == "4" then f = f .. "I" .. ch; k[#k + 1] = 0 elseif ch == "s" then f = f .. sS; k[#k + 1] = "s" elseif ch == "g" then f = f .. sG; k[#k + 1] = 0 elseif ch == "b" then f = f .. sB; k[#k + 1] = 0
        else local e = s:find(";", q, true); local w = sub(s, q, e - 1); q = e + 1
          if ch == "i" then f = f .. (rows[tonumber(w)] < 65536 and "I2" or "I4"); k[#k + 1] = 0 else local cd = CODED[w]; local mx = 0; for z = 2, #cd do mx = math.max(mx, rows[cd[z]]) end; f = f .. (mx < 1 << (16 - cd[1]) and "I2" or "I4"); k[#k + 1] = cd end end end
      A.tab[i] = { p, string.packsize(f), f, k, rows[i] }; p = p + string.packsize(f) * rows[i] end end
  local str0 = st["#Strings"][1]; local strs = {}; function A.str(o) local s = strs[o]; if not s then s = unpack_("z", data, str0 + o); strs[o] = s end; return s end
  function A.row(i, n) local tb = A.tab[i]; if not tb or n < 1 or n > tb[5] then return nil end; local r = { unpack_(tb[3], data, tb[1] + (n - 1) * tb[2]) }
    for z, k in ipairs(tb[4]) do if k == "s" then r[z] = A.str(r[z]) elseif k ~= 0 then local v = r[z]; r[z] = { k[(v & ((1 << k[1]) - 1)) + 2], v >> k[1] } end end; return r end
  local function clen(q) local b = byte(data, q); if b < 0x80 then return b, q + 1 elseif b < 0xC0 then return (b & 0x3F) << 8 | byte(data, q + 1), q + 2 else return (b & 0x1F) << 24 | byte(data, q + 1) << 16 | byte(data, q + 2) << 8 | byte(data, q + 3), q + 4 end end
  A.clen = clen; local blob0 = st["#Blob"] and st["#Blob"][1]; function A.blob(o) local n, q = clen(blob0 + o); return q, n end
  function A.us(o) local n, q = clen(st["#US"][1] + o); local u, e = {}, q + n - 1; while q + 1 <= e do local c1 = unpack_("<I2", data, q); q = q + 2; if c1 >= 0xD800 and c1 < 0xDC00 and q + 1 <= e then local c2 = unpack_("<I2", data, q); if c2 >= 0xDC00 and c2 < 0xE000 then q = q + 2; c1 = 0x10000 + ((c1 - 0xD800) << 10) + (c2 - 0xDC00) end end; u[#u + 1] = utf8.char(c1) end; return table.concat(u) end
  A.refs = {}; for i = 1, rows[35] do A.refs[i] = A.row(35, i)[7] end; local as = A.row(32, 1); A.name = as and as[8] or label
  A.entry = c; return A
end

-- types -------------------------------------------------------------------------
-- { n = full name, vt = value type?, a = generic arguments, el = element (arrays, refs), k = kind }
local types = {}
local function mk(n, vt, a, k, el) local key = (k or "") .. n; if a then local s = {}; for i, x in ipairs(a) do s[i] = x.key end; key = key .. "<" .. table.concat(s, ",") .. ">" end; if el then key = key .. "[" .. el.key .. "]" end
  local t = types[key]; if not t then t = { n = n, vt = vt, a = a, k = k, el = el, key = key }; types[key] = t elseif vt then t.vt = true end; return t end
cil.mk = mk
local PRIM = { "Void", "Boolean", "Char", "SByte", "Byte", "Int16", "UInt16", "Int32", "UInt32", "Int64", "UInt64", "Single", "Double", "String", [0x16] = "TypedReference", [0x18] = "IntPtr", [0x19] = "UIntPtr", [0x1C] = "Object" }
local NUM = { ["System.Boolean"] = "i4", ["System.Char"] = "i4", ["System.SByte"] = "i4", ["System.Byte"] = "i4", ["System.Int16"] = "i4", ["System.UInt16"] = "i4", ["System.Int32"] = "i4", ["System.UInt32"] = "i4", ["System.Int64"] = "i8", ["System.UInt64"] = "i8", ["System.IntPtr"] = "i8", ["System.UIntPtr"] = "i8", ["System.Single"] = "r", ["System.Double"] = "r" }
cil.NUM = NUM; for _, v in pairs(PRIM) do mk("System." .. v, NUM["System." .. v] ~= nil) end; local OBJ = types["System.Object"]; cil.types = types
local typeof_tok, class_of
local function rdtype(A, q, tv, mv)
  local b = byte(A.data, q); q = q + 1
  if PRIM[b] then return types["System." .. PRIM[b]], q end
  if b == 0x11 or b == 0x12 then local v; v, q = A.clen(q); local t = typeof_tok(A, ({ [0] = 2, 1, 27 })[v & 3], v >> 2, tv, mv); if b == 0x11 then t.vt = true end; return t, q end
  if b == 0x1D then local e; e, q = rdtype(A, q, tv, mv); return mk("System.Array", false, nil, "arr", e), q end
  if b == 0x14 then local e, r, n; e, q = rdtype(A, q, tv, mv); r, q = A.clen(q); n, q = A.clen(q); for _ = 1, n do _, q = A.clen(q) end; n, q = A.clen(q); for _ = 1, n do _, q = A.clen(q) end; return mk("System.Array", false, nil, "arr" .. r, e), q end
  if b == 0x10 or b == 0x0F then local e; e, q = rdtype(A, q, tv, mv); return mk("&", true, nil, "ref", e), q end
  if b == 0x13 then local v; v, q = A.clen(q); return tv and tv[v + 1] or mk("!" .. v, false), q end
  if b == 0x1E then local v; v, q = A.clen(q); return mv and mv[v + 1] or mk("!!" .. v, false), q end
  if b == 0x15 then local base, n; base, q = rdtype(A, q, tv, mv); n, q = A.clen(q); local a = {}; for i = 1, n do a[i], q = rdtype(A, q, tv, mv) end; return mk(base.n, base.vt, a), q end
  if b == 0x1F or b == 0x20 then local _; _, q = A.clen(q); return rdtype(A, q, tv, mv) end
  if b == 0x45 or b == 0x41 then return rdtype(A, q, tv, mv) end
  if b == 0x1B then local _, n; _, q = A.clen(q + 0); n, q = A.clen(q); local t; for _ = 0, n do t, q = rdtype(A, q, tv, mv) end; return types["System.IntPtr"], q end
  error("a type this reader doesn't know (" .. b .. ")")
end
local function rdsig(A, o, tv, mv) local q = A.blob(o); local cc = byte(A.data, q); q = q + 1; local gn = 0; if cc & 0x10 ~= 0 then gn, q = A.clen(q) end; local n; n, q = A.clen(q); local r; r, q = rdtype(A, q, tv, mv); local p = {}; for i = 1, n do p[i], q = rdtype(A, q, tv, mv) end; return { this = cc & 0x20 ~= 0, gen = gn, ret = r, p = p } end
function typeof_tok(A, tab, n, tv, mv)
  if tab == 27 then local q = A.blob(A.row(27, n)[1]); return (rdtype(A, q, tv, mv)) end
  local ck = tab << 24 | n; local t = A.cache[ck]; if t then return t end
  local nm, vt; if tab == 1 then local r = A.row(1, n); nm = (r[3] ~= "" and r[3] .. "." or "") .. r[2]; if r[1][1] == 1 and r[1][2] > 0 then nm = typeof_tok(A, 1, r[1][2]).n .. "+" .. r[2] end; local b = B[nm]; vt = b and b.struct or false
  else local r = A.row(2, n); nm = A.nest[n] and typeof_tok(A, 2, A.nest[n]).n .. "+" .. r[2] or (r[3] ~= "" and r[3] .. "." or "") .. r[2]; local e = r[4]; if e[2] > 0 and e[1] ~= 27 then local bn = typeof_tok(A, e[1], e[2]).n; vt = bn == "System.ValueType" or bn == "System.Enum" end end
  t = mk(nm, vt); if vt then t.vt = true end; A.cache[ck] = t; return t
end
cil.typeof_tok = typeof_tok

-- classes a mod defines -----------------------------------------------------------
local Obj = {}; Obj.__index = nil; cil.Obj = Obj
local function sigkey(n, p, r) local s = {}; for i, x in ipairs(p) do s[i] = x.key end; local k = n .. "(" .. table.concat(s, ",") .. ")"; if r and (n == "op_Implicit" or n == "op_Explicit") then k = k .. r.key end; return k end   -- conversions may differ only in what they give back
local defs = {}; cil.defs = defs                 -- name -> { A, row }
function cil.load(data, label)
  local A, e = open(data, label); if not A then return nil, e end
  A.nest = {}; for i = 1, A.rows[41] do local r = A.row(41, i); A.nest[r[1]] = r[2] end
  A.impl, A.mimpl, A.gpar = {}, {}, {}; for i = 1, A.rows[9] do local r = A.row(9, i); A.impl[r[1]] = A.impl[r[1]] or {}; table.insert(A.impl[r[1]], r[2]) end
  for i = 1, A.rows[25] do local r = A.row(25, i); A.mimpl[r[1]] = A.mimpl[r[1]] or {}; table.insert(A.mimpl[r[1]], r) end
  A.sema = {}; A.tdefs = {}; for i = 1, A.rows[2] do local t = typeof_tok(A, 2, i); A.tdefs[i] = t; defs[t.n] = { A = A, i = i } end; A.fconst = {}; for i = 1, A.rows[11] do local r = A.row(11, i); if r[2][1] == 4 then A.fconst[r[2][2]] = { r[1] & 0xFF, r[3] } end end
  cil.asms[#cil.asms + 1] = A; return A
end
local compile
local function method_body(c, m)                 -- m: { A, i, name, sig, static, ... }; returns a Lua function
  local f; f = function(...) local ok, g = pcall(compile, c, m); if not ok then local why = tostring(type(g) == "table" and g.msg or g); g = function() cil.throw("System.NotSupportedException", c.t.n .. "." .. m.name .. ": " .. why) end; cil.note(c.t.n .. "." .. m.name .. " can't run: " .. why) end; m.f = g; return g(...) end; m.f = f
  return function(...) return m.f(...) end
end
local zero
function cil.class(t)                            -- the runtime class for a type a mod defines, nil for anything else
  local c = cil.classes[t.key]; if c then return c end; local d = defs[t.n]; if not d then return nil end
  local A, i = d.A, d.i; local r = A.row(2, i); c = { t = t, A = A, i = i, name = t.n, flags = r[1], vt = {}, m = {}, f = {}, s = {}, stat = {}, tv = t.a, struct = t.vt, iface = r[1] & 0x20 ~= 0, isa = {} }; cil.classes[t.key] = c
  local tn = A.rows[2]; local nx = i < tn and A.row(2, i + 1); local f1, m1 = nx and nx[5] or A.rows[4] + 1, nx and nx[6] or A.rows[6] + 1
  if r[4][2] > 0 then c.bt = typeof_tok(A, r[4][1], r[4][2], t.a); c.base = cil.class(c.bt); c.bb = not c.base and B[c.bt.n] or c.base and c.base.bb; c.xt = not c.base and not B[c.bt.n] and c.bt or c.base and c.base.xt end
  if c.bt and c.bt.n == "System.Enum" then c.enum = true end
  if c.base then for k, v in pairs(c.base.vt) do c.vt[k] = v end; for k, v in pairs(c.base.m) do c.m[k] = v end; for _, x in ipairs(c.base.f) do c.f[#c.f + 1] = x end; for k in pairs(c.base.isa) do c.isa[k] = true end end
  c.isa[t.key] = true; c.isa[t.n] = true; if c.bt then c.isa[c.bt.key] = true; c.isa[c.bt.n] = true end
  c.ifs = {}; for _, e in ipairs(A.impl[i] or {}) do local it = typeof_tok(A, e[1], e[2], t.a); c.isa[it.key] = true; c.isa[it.n] = true; c.ifs[#c.ifs + 1] = it; local ic = cil.class(it); if ic then for k in pairs(ic.isa) do c.isa[k] = true end end end
  for x = r[5], f1 - 1 do local fr = A.row(4, x); local q = A.blob(fr[3]); local ft = rdtype(A, q + 1, t.a); local fd = { n = fr[2], t = ft, i = x, flags = fr[1] }; if fr[1] & 0x10 ~= 0 then c.s[fr[2]] = fd; c.s[#c.s + 1] = fd else c.f[#c.f + 1] = fd end end
  c.own = {}; for x = r[6], m1 - 1 do local mr = A.row(6, x); local gp = rdsig(A, mr[5], t.a); local m = { A = A, i = x, name = mr[4], sig = gp, static = mr[3] & 0x10 ~= 0, rva = mr[1], virt = mr[3] & 0x40 ~= 0, c = c, abs = mr[3] & 0x400 ~= 0, flags = mr[3], po = mr[6] }
    c.own[#c.own + 1] = m; c.m[x] = m; local k = sigkey(m.name, gp.p, gp.ret); if not m.abs then m.call = method_body(c, m) end; m.key = k; if gp.gen == 0 then c.m[k] = m; c.m[m.name] = m; c.m[m.name .. "/" .. #gp.p] = m; if m.call and not m.static then c.vt[k] = m.call; c.vt[m.name .. "/" .. #gp.p] = m.call end else c.m["<" .. m.name .. "/" .. #gp.p] = m; if m.virt then c.vt["<" .. m.name .. "/" .. #gp.p] = m end end end
  for _, x in ipairs(A.mimpl[i] or {}) do local body = x[2][1] == 6 and c.m[x[2][2]]; if body and body.call then local d1 = x[3]; local nm, sg, pt; if d1[1] == 10 then local mr = A.row(10, d1[2]); nm = mr[2]; pt = typeof_tok(A, mr[1][1], mr[1][2], t.a); sg = rdsig(A, mr[3], pt.a) else local mr = A.row(6, d1[2]); nm = mr[4]; sg = rdsig(A, mr[5], t.a) end; if nm then c.vt[sigkey(nm, sg.p)] = body.call; c.vt[(pt and pt.n or "") .. "." .. nm .. "/" .. #sg.p] = body.call; c.vt[nm .. "/" .. #sg.p] = c.vt[nm .. "/" .. #sg.p] or body.call end end end
  c.mt = { __index = function(_, k) if k == "cls" then return c end end, cls = c, __tostring = function(o) return cil.tostr(o) end }; return c
end
local function cinit(c)
  if c.ready then return end; c.ready = true; if c.base then cinit(c.base) end; for _, f in ipairs(c.s) do c.stat[f.n] = zero(f.t); local k = c.A.fconst[f.i]; if k then c.stat[f.n] = cil.const(c.A, k) end end
  local m = c.m[".cctor()"]; if m and m.c == c then local ok, e = pcall(m.call); if not ok then cil.note(c.name .. " start-up: " .. cil.errtext(e)) end end
end
cil.cinit = cinit
function cil.const(A, k) local q, n = A.blob(k[2]); local d = A.data; local e = k[1]
  if e == 14 then if n == 1 and byte(d, q) == 255 then return nil end; local u = {}; for i = 0, n - 2, 2 do u[#u + 1] = utf8.char((unpack_("<I2", d, q + i))) end; return table.concat(u) end
  local f = ({ [2] = "I1", [3] = "<I2", [4] = "i1", [5] = "I1", [6] = "<i2", [7] = "<I2", [8] = "<i4", [9] = "<i4", [10] = "<i8", [11] = "<i8", [12] = "<f", [13] = "<d" })[e]; if f then return (unpack_(f, d, q)) end end
function cil.alloc(c) local o = setmetatable({}, c.mt); for i = 1, #c.f do local f = c.f[i]; local z = zero(f.t); if z ~= nil then o[f.n] = z end end; return o end
function zero(t)
  local n = NUM[t.n]; if n then return n == "r" and 0.0 or 0 end; if not t.vt or t.k then return nil end
  local c = cil.class(t); if c then if c.enum then return 0 end; return cil.alloc(c) end; local b = B[t.n]; if b then if b.zero then return b.zero(t) end; return nil end; if cil.X then return cil.X.zero(t) end
end
cil.zero = zero
local function copy(v) if type(v) ~= "table" then return v end; local mt = getmetatable(v); if mt and mt.live then return mt.live() end; if mt and (mt.cls and mt.cls.struct or mt.struct) then local o = {}; for k, x in next, v do o[k] = type(x) == "table" and copy(x) or x end; return setmetatable(o, mt) end; return v end
cil.copy = copy
local function assign(a, b) if type(a) ~= "table" then return end; if type(b) == "table" and getmetatable(b) and getmetatable(b).live then b = getmetatable(b).live() end; for k in next, a do a[k] = nil end; if type(b) == "table" then for k, x in next, b do a[k] = type(x) == "table" and copy(x) or x end end end
local function isstruct(t) if not t.vt or t.k or NUM[t.n] then return false end; local c = cil.class(t); if c then return not c.enum end; local b = B[t.n]; if b then return b.struct and not b.prim end; return cil.X and cil.X.isstruct(t) or false end
cil.isstruct = isstruct

-- boxes, arrays, references --------------------------------------------------------
local Box = { __tostring = function(b) return cil.tostr(b) end }; cil.Box = Box
local function box(t, v) if t.n == "System.Nullable`1" then if v == nil or v.has == 0 then return nil end; return box(t.a[1], v.value) end; if not t.vt or v == nil then return v end; if type(v) == "table" then return copy(v) end; return setmetatable({ t = t, v = v }, Box) end
local function unbox(v) if getmetatable(v) == Box then return v.v end; return v end; cil.box, cil.unbox = box, unbox
local Arr = {}; cil.Arr = Arr
local function newarr(t, n) if n < 0 then cil.throw("System.OverflowException", "negative size") end; local a = setmetatable({ n = n, t = t }, Arr); local z = zero(t); if z ~= nil then if type(z) == "table" then for i = 0, n - 1 do a[i] = zero(t) end else for i = 0, n - 1 do a[i] = z end end end; return a end
cil.newarr = newarr
local function aidx(a, i) if a == nil then cil.throw("System.NullReferenceException") end; if i < 0 or i >= a.n then cil.throw("System.IndexOutOfRangeException", "Index was outside the bounds of the array.") end; return a[i] end
local FR = { __index = function(r, k) if k == "v" then return rawget(r, 1)[rawget(r, 2)] end end, __newindex = function(r, k, v) if k == "v" then rawget(r, 1)[rawget(r, 2)] = v else rawset(r, k, v) end end }
local function fref(o, k) if o == nil then cil.throw("System.NullReferenceException") end; return setmetatable({ o, k }, FR) end; cil.fref = fref
local XR = { __index = function(r, k) if k == "v" then return rawget(r, 1)() end end, __newindex = function(r, k, v) rawget(r, 2)(v) end }
local function xref(g, s) return setmetatable({ g, s }, XR) end

-- exceptions ----------------------------------------------------------------------
function cil.throw(n, msg) local b = B[n] or B["System.Exception"]; local o = b.new and b.new(msg) or setmetatable({ _msg = msg }, b.mt); error(o, 0) end
local function wrapex(e) if type(e) == "table" then return e end; local s = tostring(e); if s:find("held the game up", 1, true) then error(e, 0) end; local n = (s:find("attempt to index a nil", 1, true) or s:find("attempt to call a nil", 1, true) or s:find("nil value", 1, true)) and "System.NullReferenceException" or s:find("attempt to perform 'n", 1, true) and "System.DivideByZeroException" or "System.Exception"; local b = B[n]; return b.new(n == "System.NullReferenceException" and "Object reference not set to an instance of an object" .. " (" .. s .. ")" or s) end
cil.wrapex = wrapex
function cil.errtext(e) if type(e) == "table" then local mt = getmetatable(e); local n = mt and (mt.cls and mt.cls.name or mt.name) or "error"; return n .. ": " .. tostring(e._msg) .. (e._at and "\n  in " .. e._at or "") end; return tostring(e) end

-- is this object of that type ------------------------------------------------------
local function isinst(o, t)
  if o == nil then return false end; if t == OBJ then return true end; local ty = type(o); if ty == "string" then return t.n == "System.String" or B["System.String"].isa[t.n] or false end
  if ty == "function" or ty == "userdata" then return cil.X and cil.X.isinst(o, t) or false end; local mt = getmetatable(o)
  if mt == Box then return o.t == t or o.t.n == t.n or (t.n == "System.Nullable`1" and t.a[1] == o.t) or t.n == "System.ValueType" or t.n == "System.IConvertible" or t.n == "System.IComparable" or t.n == "System.IFormattable" or (t.n == "System.Enum" and cil.class(o.t) and cil.class(o.t).enum) or false end
  if mt == Arr or mt == cil.ArrX and mt then return t.n == "System.Array" and (not t.el or t.el == o.t or not o.t.vt) or B["System.Array"].isa[t.n] or false end
  local c = mt and mt.cls; if c then if c.isa[t.key] or (t.a == nil and c.isa[t.n]) then return true end; if t.a and c.isa[t.n] then for k in pairs(c.isa) do if k:sub(1, #t.n + 1) == t.n .. "<" then return cil.variance(k, t) end end; return true end; if c.bb and c.bb.isa and c.bb.isa[t.n] then return true end; if c.xt and cil.X then return cil.X.subtype(c.xt, t) end; return false end
  if mt == cil.Dele then return mt.isa[t.n] or cil.isdelegate(t) end; if mt and mt.isa then return mt.isa[t.n] or mt.name == t.n or false end; return false
end
function cil.variance() return true end; cil.isinst = isinst

-- calling ---------------------------------------------------------------------------
local function blookup(b, name, np) while b do local m = b.m and (b.m[name .. "/" .. np] or b.m[name]); if m then return m end; b = b.base and B[b.base] end end; cil.blookup = blookup
local function mclass(o) if o == nil then return nil end; local ty = type(o); if ty == "string" then return B["System.String"] end; if ty == "table" then local mt = getmetatable(o); if mt == Box then return B[o.t.n] or B["System.Object"], o.t elseif mt == Arr or mt == cil.ArrX and mt then return B["System.Array"] elseif mt then return mt.cls and nil or mt.b, nil end end end
local function vcall(o, key, short, name, np, x, ...)   -- by the object's own class; x: how the call site names it
  if o == nil then cil.throw("System.NullReferenceException", "nothing to call " .. name .. " on") end
  local mt = getmetatable(o); local c = type(o) == "table" and mt and mt.cls
  if c then local f = c.vt[key] or c.vt[x.pn .. "." .. short] or c.vt[short]; if f then return f(o, ...) end; f = c.bb and blookup(c.bb, name, np) or blookup(B["System.Object"], name, np); if f then return f(o, ...) end; if c.xt and cil.X then return cil.X.call(o, x, ...) end
    cil.throw("System.MissingMethodException", c.name .. "." .. name) end
  if type(o) == "userdata" or (mt and mt.ext) then return cil.X.call(o, x, ...) end
  local b, bt = mclass(o); local f = b and blookup(b, name, np) or blookup(B["System.Object"], name, np)
  if bt then local ec = cil.class(bt); if ec and not ec.enum and ec.vt[key] then return ec.vt[key](o.v, ...) end end
  if f then return f(o, ...) end; cil.throw("System.MissingMethodException", x.pn .. "." .. name .. " isn't available here")
end
cil.vcall = vcall
local function resolve(A, tok, tv, mv)           -- a method token: { t = declaring type, name, sig, margs, def = VM method }
  local tab, n = tok >> 24, tok & 0xFFFFFF; local ck; if not tv and not mv then ck = "m" .. tok; if A.cache[ck] then return A.cache[ck] end end; local r, ma
  if tab == 0x2B then local s = A.row(43, n); local q = A.blob(s[2]); local c; c, q = A.clen(q + 1); ma = {}; for i = 1, c do ma[i], q = rdtype(A, q, tv, mv) end; tab, n = s[1][1], s[1][2] end
  if tab == 6 then local mr = A.row(6, n); local lo, hi = 1, A.rows[2]; while lo < hi do local mid = (lo + hi + 1) // 2; if A.row(2, mid)[6] <= n then lo = mid else hi = mid - 1 end end; local t = typeof_tok(A, 2, lo); r = { t = t, name = mr[4], sig = rdsig(A, mr[5], tv, ma), i = n, ma = ma, A = A }
    local gp = A.gcount and A.gcount[lo]; if tv and A.isgen(lo) then r.t = mk(t.n, t.vt, tv) end
  else local mr = A.row(10, n); local pt = mr[1]; local t; if pt[1] == 6 then local z = resolve(A, 6 << 24 | pt[2], tv, mv); t = z.t elseif pt[1] == 26 then t = OBJ else t = typeof_tok(A, pt[1], pt[2], tv, mv) end; r = { t = t, name = mr[2], sig = rdsig(A, mr[3], t.a, ma), ma = ma, A = A, psig = mr[3] } end
  r.pn = r.t.n; r.key = sigkey(r.name, r.sig.p, r.sig.ret); r.short = r.name .. "/" .. #r.sig.p; if ck then A.cache[ck] = r end; return r
end
local function findm(x) local c = cil.class(x.t); if not c then return nil end; if x.ma then local g = (x.i and c.m[x.i]) or c.m["<" .. x.short]; if not g then return nil, c end; local k = {}; for i, a in ipairs(x.ma) do k[i] = a.key end; k = table.concat(k, ","); g.inst = g.inst or {}; local m = g.inst[k]; if not m then m = setmetatable({ mv = x.ma, sig = rdsig(g.A, g.A.row(6, g.i)[5], g.c.tv, x.ma) }, { __index = g }); m.call = method_body(g.c, m); g.inst[k] = m end; return m, c end
  local m = x.i and c.m[x.i] or c.m[x.key] or c.m[x.short]; return m, c end
local function num1(t, v) if t.n == "System.Boolean" then if v == true then return 1 elseif not v then return 0 end end; return v end; cil.num1 = num1
local isbool = types["System.Boolean"]
local function binder(x, virt, ctor)             -- a Lua function that performs this call
  local m, c = findm(x); local np = #x.sig.p
  if c and m then
    if ctor then return function(...) cinit(c); local o = cil.alloc(c); m.call(o, ...); return o end end
    if virt and (m.virt or c.iface) then if x.ma then return function(o, ...) if o == nil then cil.throw("System.NullReferenceException") end; local oc = getmetatable(o).cls; local g = oc and oc.vt["<" .. x.short]; if g and g ~= m then local y = setmetatable({ t = oc.t, i = g.i }, { __index = x }); return (findm(y)).call(o, ...) end; return m.call(o, ...) end end; local key, short, name = x.key, x.short, x.name; return function(o, ...) if type(o) == "table" then local oc = getmetatable(o).cls; local f = oc and oc.vt[key]; if f then return f(o, ...) end end; return vcall(o, key, short, name, np, x, ...) end end
    if m.static then return function(...) cinit(c); return m.call(...) end end
    if virt then return function(o, ...) if o == nil then cil.throw("System.NullReferenceException", x.name) end; return m.call(o, ...) end end; return m.call
  end
  if c and ctor and x.name == ".ctor" and np == 0 then return function() cinit(c); return cil.alloc(c) end end
  local rb = x.sig.ret == isbool; local tn = x.t.n; local b = x.t.k and x.t.k:sub(1, 3) == "arr" and B["System.Array"] or B[tn]
  if x.t.k == "arr2" or x.t.k == "arr3" then local rk = tonumber(x.t.k:sub(4)); if ctor then return function(...) local d = { ... }; local n = 1; for i = 1, rk do n = n * d[i] end; local a = newarr(x.t.el, n); a.d = d; return a end end
    local function at(a, d) local i = 0; for z = 1, rk do if d[z] < 0 or d[z] >= a.d[z] then cil.throw("System.IndexOutOfRangeException") end; i = i * a.d[z] + d[z] end; return i end
    if x.name == "Get" then return function(a, ...) return copy(a[at(a, { ... })]) end elseif x.name == "Set" then return function(a, ...) local d = { ... }; a[at(a, d)] = d[rk + 1] end elseif x.name == "Address" then return function(a, ...) local i = at(a, { ... }); if isstruct(x.t.el) then return a[i] end; return fref(a, i) end end end
  if b then
    if ctor then local f = b.ctor; if not f then return function() cil.throw("System.NotSupportedException", tn .. " isn't available here") end end; return function(...) return f(x, ...) end end
    if x.name == '.ctor' and b.struct and b.ctor then return function(o, ...) assign(o, b.ctor(x, ...)) end end
    local gm = b.g and (b.g[x.short] or b.g[x.name]); if gm then return function(...) local v = gm(x, ...); if rb then return num1(isbool, v) end; return v end end
    if not x.sig.this then local f = blookup(b, x.name, np); if f then if rb then return function(...) return num1(isbool, f(...)) end end; return f end
      return function() cil.throw("System.MissingMethodException", tn .. "." .. x.name .. " isn't available here") end end
    local key, short, name = x.key, x.short, x.name; local direct = not virt and blookup(b, name, np)
    if direct then if rb then return function(...) return num1(isbool, direct(...)) end end; return direct end
    return function(o, ...) local v = vcall(o, key, short, name, np, x, ...); if v == true then return 1 elseif v == false then return 0 end; return v end
  end
  local X = cil.X; if not X then return function() cil.throw("System.NotSupportedException", tn .. " belongs to a game this script can't reach") end end
  local f = X.bind(x, virt, ctor); return function(...) local v = f(...); if v == true then return 1 elseif v == false then return 0 end; return v end
end
cil.binder = binder
local function field(A, tok, tv, mv) local tab, n = tok >> 24, tok & 0xFFFFFF
  if tab == 4 then local fr = A.row(4, n); local lo, hi = 1, A.rows[2]; while lo < hi do local mid = (lo + hi + 1) // 2; if A.row(2, mid)[5] <= n then lo = mid else hi = mid - 1 end end; local t = typeof_tok(A, 2, lo); if tv and A.isgen(lo) then t = mk(t.n, t.vt, tv) end; return { t = t, n = fr[2], ft = rdtype(A, A.blob(fr[3]) + 1, tv, mv), i = n } end
  local mr = A.row(10, n); local t = typeof_tok(A, mr[1][1], mr[1][2], tv, mv); return { t = t, n = mr[2], ft = rdtype(A, A.blob(mr[3]) + 1, t.a, mv) } end

-- one method: instructions -> Lua ------------------------------------------------------
local OPS = {}; do local function d(s) for c, n, a in s:gmatch("(%x+):([%w%.]+)/?(%w*)") do OPS[tonumber(c, 16)] = { n, a } end end
  d "00:nop 01:nop 02:ldarg/0 03:ldarg/1 04:ldarg/2 05:ldarg/3 06:ldloc/0 07:ldloc/1 08:ldloc/2 09:ldloc/3 0a:stloc/0 0b:stloc/1 0c:stloc/2 0d:stloc/3 0e:ldarg/b 0f:ldarga/b 10:starg/b 11:ldloc/b 12:ldloca/b 13:stloc/b 14:ldnull 15:ldc/m 16:ldc/0 17:ldc/1 18:ldc/2 19:ldc/3 1a:ldc/4 1b:ldc/5 1c:ldc/6 1d:ldc/7 1e:ldc/8 1f:ldc/sb 20:ldc/i 21:ldc8/l 22:ldcr/f 23:ldcr/d 25:dup 26:pop 27:jmp/t 28:call/t 29:calli/t 2a:ret 2b:br/sb 2c:brfalse/sb 2d:brtrue/sb 2e:beq/sb 2f:bge/sb 30:bgt/sb 31:ble/sb 32:blt/sb 33:bne.un/sb 34:bge.un/sb 35:bgt.un/sb 36:ble.un/sb 37:blt.un/sb 38:br/i 39:brfalse/i 3a:brtrue/i 3b:beq/i 3c:bge/i 3d:bgt/i 3e:ble/i 3f:blt/i 40:bne.un/i 41:bge.un/i 42:bgt.un/i 43:ble.un/i 44:blt.un/i 45:switch/s 46:ldind/x 47:ldind/x 48:ldind/x 49:ldind/x 4a:ldind/x 4b:ldind/x 4c:ldind/x 4d:ldind/x 4e:ldind/r 4f:ldind/r 50:ldind/o 51:stind 52:stind 53:stind 54:stind 55:stind 56:stind 57:stind 58:add 59:sub 5a:mul 5b:div 5c:div.un 5d:rem 5e:rem.un 5f:and 60:or 61:xor 62:shl 63:shr 64:shr.un 65:neg 66:not 67:conv.i1 68:conv.i2 69:conv.i4 6a:conv.i8 6b:conv.r4 6c:conv.r8 6d:conv.u4 6e:conv.u8 6f:callvirt/t 70:cpobj/t 71:ldobj/t 72:ldstr/t 73:newobj/t 74:castclass/t 75:isinst/t 76:conv.r.un 79:unbox/t 7a:throw 7b:ldfld/t 7c:ldflda/t 7d:stfld/t 7e:ldsfld/t 7f:ldsflda/t 80:stsfld/t 81:stobj/t 82:conv.i1 83:conv.i2 84:conv.i4 85:conv.i8 86:conv.u1 87:conv.u2 88:conv.u4 89:conv.u8 8a:conv.i 8b:conv.u 8c:box/t 8d:newarr/t 8e:ldlen 8f:ldelema/t 90:ldelem/x 91:ldelem/x 92:ldelem/x 93:ldelem/x 94:ldelem/x 95:ldelem/x 96:ldelem/x 97:ldelem/x 98:ldelem/r 99:ldelem/r 9a:ldelem/o 9b:stelem 9c:stelem 9d:stelem 9e:stelem 9f:stelem a0:stelem a1:stelem a2:stelem a3:ldelemt/t a4:stelemt/t a5:unbox.any/t b3:conv.i1 b4:conv.u1 b5:conv.i2 b6:conv.u2 b7:conv.i4 b8:conv.u4 b9:conv.i8 ba:conv.u8 d0:ldtoken/t d1:conv.u2 d2:conv.u1 d3:conv.i d4:conv.i d5:conv.u d6:add d7:add d8:mul d9:mul da:sub db:sub dc:endfinally dd:leave/i de:leave/sb df:stind e0:conv.u"
  d "fe01:ceq fe02:cgt fe03:cgt.un fe04:clt fe05:clt.un fe06:ldftn/t fe07:ldvirtftn/t fe09:ldarg/w fe0a:ldarga/w fe0b:starg/w fe0c:ldloc/w fe0d:ldloca/w fe0e:stloc/w fe0f:localloc fe11:endfilter fe12:pre/b fe13:pre fe14:pre fe15:initobj/t fe16:constrained/t fe17:cpblk fe18:initblk fe19:pre/b fe1a:rethrow fe1c:sizeof/t fe1d:refanytype fe1e:pre" end
local function decode(A, m)
  local d, p = A.data, A.at(m.rva); local h = byte(d, p); local n, ms, lt, eh = 0, 8, 0, {}
  if h & 3 == 2 then n = h >> 2; p = p + 1 else local fl = unpack_("<I2", d, p); ms, n, lt = unpack_("<I2I4I4", d, p + 2); p = p + 12
    if fl & 8 ~= 0 then local q = p + n; q = q + (-(q - 1) & 3); while true do local k = byte(d, q); if k & 0x40 ~= 0 then local z = unpack_("<I3", d, q + 1); for i = q + 4, q + z - 24, 24 do eh[#eh + 1] = { unpack_("<I4I4I4I4I4I4", d, i) } end; q = q + z else local z = byte(d, q + 1); for i = q + 4, q + z - 12, 12 do local a, b1, c1, d1, e1, f1 = unpack_("<I2I2I1I2I1I4", d, i); eh[#eh + 1] = { a, b1, c1, d1, e1, f1 } end; q = q + z end; if k & 0x80 == 0 then break end; q = q + (-(q - 1) & 3) end end end
  local I, q, e = {}, p, p + n
  while q < e do local at = q - p; local c = byte(d, q); q = q + 1; if c == 0xFE then c = 0xFE00 | byte(d, q); q = q + 1 end; local o = OPS[c]; if not o then error(fmt("instruction %x", c)) end; local a, v = o[2], nil
    if a == "" then v = nil elseif a == "b" then v = byte(d, q); q = q + 1 elseif a == "sb" then v = unpack_("i1", d, q); q = q + 1 elseif a == "w" then v = unpack_("<I2", d, q); q = q + 2 elseif a == "i" then v = unpack_("<i4", d, q); q = q + 4 elseif a == "t" then v = unpack_("<I4", d, q); q = q + 4 elseif a == "l" then v = unpack_("<i8", d, q); q = q + 8 elseif a == "f" then v = unpack_("<f", d, q); q = q + 4 elseif a == "d" then v = unpack_("<d", d, q); q = q + 8 elseif a == "m" then v = -1
    elseif a == "s" then local k = unpack_("<I4", d, q); q = q + 4; v = {}; local b0 = q + 4 * k - p; for i = 1, k do v[i] = b0 + unpack_("<i4", d, q); q = q + 4 end elseif a == "x" or a == "r" or a == "o" then v = a else v = tonumber(a) end
    if (a == "sb" or a == "i") and (o[1]:sub(1, 1) == "b" or o[1] == "leave") then v = q - p + v end; I[#I + 1] = { at = at, op = o[1], v = v, nx = q - p } end
  return I, lt, eh, ms
end
cil.decode = decode
local function i4(x) return (x + 0x80000000 & 0xFFFFFFFF) - 0x80000000 end
local R = { copy = copy, assign = assign, isinst = isinst, wrapex = wrapex, box = box, unbox = unbox, newarr = newarr, aidx = aidx, fref = fref, xref = xref, i4 = i4 }; cil.R = R
function R.idiv(a, b) if b == 0 then cil.throw("System.DivideByZeroException", "Attempted to divide by zero.") end; local q = a // b; if q < 0 and q * b ~= a then q = q + 1 end; return q end
function R.irem(a, b) if b == 0 then cil.throw("System.DivideByZeroException", "Attempted to divide by zero.") end; return math.fmod(a, b) end
function R.toint(x, bits) if math.type(x) ~= "integer" then if x ~= x or x >= 2^63 or x < -2^63 then return bits == 64 and math.mininteger or -0x80000000 end; x = math.tointeger(x < 0 and math.ceil(x) or math.floor(x)) end; if bits == 64 then return x end; return x end
function R.r4(x) if x ~= x or x == math.huge or x == -math.huge then return x end; local ok, s = pcall(string.pack, "<f", x); return ok and (string.unpack("<f", s)) or x end
function R.cast(o, t) if o == nil or isinst(o, t) then return o end; cil.throw("System.InvalidCastException", "Specified cast is not valid. (" .. t.n .. ")") end
function R.eq(a, b) if a == b then return true end; if type(a) == "userdata" and type(b) == "userdata" then return cil.X.same(a, b) end; return false end
function R.throw(o) if o == nil then cil.throw("System.NullReferenceException") end; error(o, 0) end
function R.unboxany(o, t) if t.n == "System.Nullable`1" then if o == nil then return zero(t) end; return setmetatable({ has = 1, value = unbox(o) }, B["System.Nullable`1"].mt) end; if not t.vt then return R.cast(o, t) end; if o == nil then cil.throw("System.NullReferenceException") end; if getmetatable(o) == Box then return o.v end; if type(o) == "userdata" and cil.X then return cil.X.unbox(o) end; return copy(o) end
function R.ref(r, t) if isstruct(t) then return copy(r) end; return r.v end
function R.stref(r, t, v) if isstruct(t) then assign(r, v) else r.v = v end end
function R.ldtok(A, tok, tv, mv) local tab = tok >> 24; if tab == 4 then return { fld = field(A, tok, tv, mv), A = A } elseif tab == 1 or tab == 2 or tab == 27 then return { tt = typeof_tok(A, tab, tok & 0xFFFFFF, tv, mv) } elseif tab == 10 then local mr = A.row(10, tok & 0xFFFFFF); if byte(A.data, A.blob(mr[3])) == 6 then return { fld = field(A, tok, tv, mv), A = A } end end; return { mth = resolve(A, tok, tv, mv) } end
function R.cons(r, t, isref) if isstruct(t) then return r end; local v = r.v; if t.vt then return box(t, v) end; return v end
function R.truth(v) return v ~= nil and v ~= 0 and v ~= false end
local function un(ty, x) return ty == "i8" and x or "(" .. x .. "&0xFFFFFFFF)" end

function compile(c, m)
  local A, tv, mv = m.A, c.tv, m.mv; A.isgen = A.isgen or (function() local g = {}; for i = 1, A.rows[42] do local r = A.row(42, i); if r[3][1] == 2 then g[r[3][2]] = true end end; return function(i) return g[i] or false end end)()
  if m.rva == 0 then if m.flags & 0x2000 ~= 0 then return function() cil.throw("System.DllNotFoundException", m.name .. " is a Windows function") end end; return function() cil.throw("System.MissingMethodException", m.name) end end
  local I, lt, eh = decode(A, m); local lts = {}; if lt ~= 0 then local q = A.blob(A.row(17, lt & 0xFFFFFF)[1]); local n; n, q = A.clen(q + 1); for i = 1, n do lts[i], q = rdtype(A, q, tv, mv) end end
  local ats = {}; if not m.static then ats[1] = c.struct and mk("&", true, nil, "ref", c.t) or c.t end; for _, x in ipairs(m.sig.p) do ats[#ats + 1] = x end
  local C, cn = {}, 0; local function K(v) cn = cn + 1; C[cn] = v; return "C[" .. cn .. "]" end
  local kc = {}; local function Kt(t) local k = kc[t]; if not k then k = K(t); kc[t] = k end; return k end
  local byat, tgt = {}, { [0] = true }; for i, x in ipairs(I) do byat[x.at] = i end
  local la, aa = {}, {}; for _, x in ipairs(I) do if x.op == "ldloca" then la[x.v + 1] = true elseif x.op == "ldarga" then aa[x.v + 1] = true elseif x.op == "switch" then for _, t in ipairs(x.v) do tgt[t] = true end; tgt[x.nx] = true elseif x.op:sub(1, 1) == "b" and x.op ~= "box" or x.op == "leave" then tgt[x.v] = true; tgt[x.nx] = true elseif x.op == "ret" or x.op == "throw" or x.op == "endfinally" or x.op == "rethrow" then tgt[x.nx] = true end end
  for _, e in ipairs(eh) do tgt[e[2]] = true; tgt[e[2] + e[3]] = true; tgt[e[4]] = true; tgt[e[4] + e[5]] = true; if e[1] == 1 then tgt[e[6]] = true end end
  -- how deep the stack gets, to name its slots; everything lives in locals, or one table when there are too many
  local mxs = 0; local out, ind = {}, 0; local big; local function S(n) if n > mxs then mxs = n end; return big and "Z[" .. n .. "]" or "s" .. n end
  big = #lts + #ats + 60 > 170; local function LV(i) return big and "Z[" .. (1000 + i) .. "]" or "l" .. i end; local function AV(i) return big and "Z[" .. (5000 + i) .. "]" or "a" .. i end
  local sl, sa = {}, {}; for i, t in ipairs(lts) do sl[i] = isstruct(t) end; for i, t in ipairs(ats) do sa[i] = isstruct(t) end
  local function cellL(i) return la[i] and not sl[i] end; local function cellA(i) return aa[i] and not sa[i] and not (ats[i].k == "ref") end
  local entry = {}; local function E(s) out[#out + 1] = s end
  local function sty(t) if t.k == "ref" then return "p" end; local n = NUM[t.n]; if n then return n end; if t.vt then local cc = cil.class(t); if cc and cc.enum then for _, f in ipairs(cc.f) do return NUM[f.t.n] or "i4" end end; if not isstruct(t) and not B[t.n] then return "i4" end; return "v" end; return "o" end
  local function merge(at, st) if not entry[at] then local n = {}; for i, x in ipairs(st) do n[i] = x end; entry[at] = n end end
  local function lbl(n) return "L" .. n end
  local function region(lo, hi, st0, outer, skip)   -- emit code [lo,hi) as one block; jumps out of it return the target
    local i = byat[lo]; local st = st0 or entry[lo] or {}; local dead = false; local cons, consm
    local function push(ty, ex) st[#st + 1] = ty; E(S(#st) .. "=" .. ex) end; local function pop() local n = #st; if n == 0 then error("stack") end; local t = st[n]; st[n] = nil; return S(n), t end
    local function jump(t, cond) merge(t, st); local s = t >= lo and t < hi and not (skip and skip[t]) and "goto " .. lbl(t) or "do return " .. t .. " end"; if cond then E("if " .. cond .. " then " .. s .. " end") else E(s) end end
    while i and I[i] and I[i].at < hi do local x = I[i]; local at, op, v = x.at, x.op, x.v
      if tgt[at] then if not dead and entry[at] == nil then merge(at, st) end; local en = entry[at]; if dead or en then st = {}; for z, y in ipairs(en or {}) do st[z] = y end end; dead = false; E("::" .. lbl(at) .. "::") end
      -- a protected block starts here?
      local pick; for _, e in ipairs(eh) do if e[2] == at and not e.busy and e[2] + e[3] <= hi and (not pick or e[3] > pick[3] or (e[3] == pick[3])) then pick = (not pick or e[3] >= pick[3]) and e or pick end end
      if pick then local len = pick[3]; local group = {}; for _, e in ipairs(eh) do if e[2] == at and e[3] == len and not e.busy and (pick[1] == 2 or pick[1] == 4 or pick[1] == 0 or pick[1] == 1) then group[#group + 1] = e end end
        if pick[1] == 2 or pick[1] == 4 then group = { pick } else for z = #group, 1, -1 do if group[z][1] == 2 or group[z][1] == 4 then table.remove(group, z) end end end
        for _, e in ipairs(group) do e.busy = true end; local stop = at + len; for _, e in ipairs(group) do stop = math.max(stop, e[4] + e[5]) end
        E("do local ok,r=pcall(function() ::" .. lbl(at) .. "::"); tgt[at] = false; region(at, at + len, st, true); tgt[at] = true; E("end)")
        local leave = {}; local function gather(a0, b0) for z = byat[a0], #I do if I[z].at >= b0 then break end; if I[z].op == "leave" or (I[z].op:sub(1, 1) == "b" and I[z].op ~= "box") then local t = I[z].v; if t < a0 or t >= b0 then leave[t] = true end end end end
        gather(at, at + len); local e1 = group[1]
        if e1[1] == 2 or e1[1] == 4 then E("local fk,fe=pcall(function()"); entry[e1[4]] = {}; region(e1[4], e1[4] + e1[5], {}, true); E("end) if not fk then error(fe,0) end if not ok then error(r,0) end")
        else E("if not ok then local ex=R.wrapex(r) local hit"); for _, e in ipairs(group) do gather(e[4], e[4] + e[5]); if e[1] == 0 then local ct = typeof_tok(A, e[6] >> 24, e[6] & 0xFFFFFF, tv, mv); E("if not hit and (" .. (ct.n == "System.Exception" and "true" or "R.isinst(ex," .. Kt(ct) .. ")") .. ") then hit=true r=(function()") ; E(S(1) .. "=ex"); entry[e[4]] = { "o" }; region(e[4], e[4] + e[5], { "o" }, true); E("end)() end")
            else E("if not hit then local fl=(function() " .. S(1) .. "=ex"); entry[e[6]] = { "o" }; region(e[6], e[4], { "o" }, true); E("end)() if fl and fl~=0 then hit=true r=(function() " .. S(1) .. "=ex"); entry[e[4]] = { "o" }; region(e[4], e[4] + e[5], { "o" }, true); E("end)() end end") end end; E("if not hit then error(r,0) end end") end
        for t in pairs(leave) do merge(t, {}); if t >= lo and t < hi and not (t >= at and t < stop) then E("if r==" .. t .. " then goto " .. lbl(t) .. " end") else E("if r==" .. t .. " then return r end") end end; E("end"); for _, e in ipairs(group) do e.busy = false; e.done = true end
        for _, e in ipairs(group) do e.busy = true end; dead = true; st = {}; i = byat[stop]; if not i then break end; tgt[stop] = true; goto continue end
      if dead then i = i + 1; goto continue end
      local a, ta, b, tb
      if op == "nop" or op == "pre" then elseif op == "ldarg" then local k = v + 1; push(sty(ats[k]), cellA(k) and AV(k) .. ".v" or sa[k] and "R.copy(" .. AV(k) .. ")" or AV(k)) elseif op == "ldloc" then local k = v + 1; push(sty(lts[k]), cellL(k) and LV(k) .. ".v" or sl[k] and "R.copy(" .. LV(k) .. ")" or LV(k))
      elseif op == "stloc" then a = pop(); local k = v + 1; if cellL(k) then E(LV(k) .. ".v=" .. a) elseif sl[k] and la[k] then E("R.assign(" .. LV(k) .. "," .. a .. ")") else local tn = lts[k].n; E(LV(k) .. "=" .. a) end elseif op == "starg" then a = pop(); local k = v + 1; if cellA(k) then E(AV(k) .. ".v=" .. a) else E(AV(k) .. "=" .. a) end
      elseif op == "ldloca" then push("p", LV(v + 1)) elseif op == "ldarga" then push("p", AV(v + 1)) elseif op == "ldnull" then push("o", "nil") elseif op == "ldc" then push("i4", tostring(v)) elseif op == "ldc8" then push("i8", v == math.mininteger and "math.mininteger" or tostring(v)) elseif op == "ldcr" then push("r", v ~= v and "(0/0)" or v == math.huge and "math.huge" or v == -math.huge and "(-math.huge)" or fmt("%.17g", v):find("[%.en]") and fmt("%.17g", v) or fmt("%.17g", v) .. ".0")
      elseif op == "ldstr" then push("o", fmt("%q", A.us(v & 0xFFFFFF)):gsub("\\\n", "\\n")) elseif op == "dup" then local t = st[#st]; push(t, t == "v" and "R.copy(" .. S(#st) .. ")" or S(#st)); if t == "v" then st[#st] = "v" end elseif op == "pop" then pop()
      elseif op == "add" or op == "sub" or op == "mul" then b, tb = pop(); a, ta = pop(); local o = ({ add = "+", sub = "-", mul = "*" })[op]; if ta == "i4" and tb == "i4" then push("i4", "(" .. a .. o .. b .. "+0x80000000&0xFFFFFFFF)-0x80000000") else push(ta == "r" and "r" or ta == "i4" and tb or ta, a .. o .. b) end
      elseif op == "div" then b, tb = pop(); a, ta = pop(); if ta == "r" or tb == "r" then push("r", a .. "/" .. b) else push(ta, "R.idiv(" .. a .. "," .. b .. ")") end elseif op == "rem" then b = pop(); a, ta = pop(); if ta == "r" then push("r", "math.fmod(" .. a .. "," .. b .. ")") else push(ta, "R.irem(" .. a .. "," .. b .. ")") end
      elseif op == "div.un" or op == "rem.un" then b = pop(); a, ta = pop(); if ta == "i4" then push("i4", "R.i4(" .. (op == "div.un" and "R.idiv(" or "R.irem(") .. un(ta, a) .. "," .. un(ta, b) .. "))") else push(ta, (op == "div.un" and "math.udiv" or "math.urem") .. "(" .. a .. "," .. b .. ")") end
      elseif op == "and" or op == "or" or op == "xor" then b, tb = pop(); a, ta = pop(); push(ta == "i4" and tb or ta, a .. ({ ["and"] = "&", ["or"] = "|", xor = "~" })[op] .. b) elseif op == "shl" then b = pop(); a, ta = pop(); push(ta, ta == "i4" and "R.i4(" .. a .. "<<(" .. b .. "&31))" or a .. "<<(" .. b .. "&63)")
      elseif op == "shr" then b = pop(); a, ta = pop(); push(ta, a .. "//(1<<(" .. b .. "&" .. (ta == "i4" and 31 or 62) .. "))") elseif op == "shr.un" then b = pop(); a, ta = pop(); push(ta, ta == "i4" and "R.i4((" .. a .. "&0xFFFFFFFF)>>(" .. b .. "&31))" or a .. ">>(" .. b .. "&63)")
      elseif op == "neg" then a, ta = pop(); push(ta, ta == "i4" and "R.i4(-" .. a .. ")" or "-" .. a) elseif op == "not" then a, ta = pop(); push(ta, "~" .. a)
      elseif op:sub(1, 5) == "conv." then a, ta = pop(); local k = op:sub(6); if k == "r4" then push("r", ta == "r" and "R.r4(" .. a .. ")" or "R.r4(" .. a .. "+0.0)") elseif k == "r8" then push("r", a .. "+0.0") elseif k == "r.un" then push("r", un(ta, a) .. "+0.0") elseif k == "i8" or k == "i" then push("i8", ta == "r" and "R.toint(" .. a .. ",64)" or a) elseif k == "u8" or k == "u" then push("i8", ta == "r" and "R.toint(" .. a .. ",64)" or ta == "i4" and "(" .. a .. "&0xFFFFFFFF)" or a)
        else local z = ta == "r" and "R.toint(" .. a .. ",32)" or a; if k == "i4" or k == "u4" then push("i4", "R.i4(" .. z .. ")") elseif k == "u1" then push("i4", z .. "&0xFF") elseif k == "u2" then push("i4", z .. "&0xFFFF") elseif k == "i1" then push("i4", "((" .. z .. "+128)&0xFF)-128") else push("i4", "((" .. z .. "+32768)&0xFFFF)-32768") end end
      elseif op == "br" then jump(v); dead = true elseif op == "leave" then st = {}; jump(v); dead = true elseif op == "brtrue" or op == "brfalse" then a, ta = pop(); if ta == "o" or ta == "v" or ta == "p" or ta == "i4" or ta == "i8" then jump(v, (op == "brfalse" and "not " or "") .. "R.truth(" .. a .. ")") else jump(v, a .. (op == "brtrue" and "~=" or "==") .. "0") end
      elseif op == "switch" then a = pop(); for z, t in ipairs(v) do jump(t, a .. "==" .. (z - 1)) end
      elseif op:sub(1, 1) == "b" and op ~= "box" or op:sub(1, 2) == "cg" or op:sub(1, 2) == "cl" or op == "ceq" then
        b, tb = pop(); a, ta = pop(); local k = op:match("^[bc](%a+)"); if op:sub(1, 1) == "b" then k = op:match("^b(%a+)") end; local u = op:sub(-3) == ".un"; local ex
        if k == "eq" or k == "ne" then ex = (ta == "o" and tb == "o") and "R.eq(" .. a .. "," .. b .. ")" or "(" .. a .. "==" .. b .. ")"; if k == "ne" then ex = "not " .. ex end
        elseif u and ta == "o" then ex = "(" .. a .. "~=" .. b .. ")" else local o = ({ gt = ">", lt = "<", ge = ">=", le = "<=" })[k]; if u and ta == "i4" then ex = "(" .. un(ta, a) .. o .. un(tb, b) .. ")" elseif u and ta == "i8" then ex = ({ gt = "math.ult(" .. b .. "," .. a .. ")", lt = "math.ult(" .. a .. "," .. b .. ")", ge = "not math.ult(" .. a .. "," .. b .. ")", le = "not math.ult(" .. b .. "," .. a .. ")" })[k] elseif u and ta == "r" then ex = "not (" .. a .. ({ gt = "<=", lt = ">=", ge = "<", le = ">" })[k] .. b .. ")" else ex = "(" .. a .. o .. b .. ")" end end
        if op:sub(1, 1) == "b" then jump(v, ex) else push("i4", ex .. " and 1 or 0") end
      elseif op == "ldind" then a = pop(); push(v == "r" and "r" or v == "o" and "o" or "i4", a .. ".v") elseif op == "stind" then b = pop(); a = pop(); E(a .. ".v=" .. b) elseif op == "ldobj" then a = pop(); local t = typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv); push(sty(t), "R.ref(" .. a .. "," .. Kt(t) .. ")") elseif op == "stobj" then b = pop(); a = pop(); E("R.stref(" .. a .. "," .. Kt(typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv)) .. "," .. b .. ")") elseif op == "cpobj" then b = pop(); a = pop(); local t = Kt(typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv)); E("R.stref(" .. a .. "," .. t .. ",R.ref(" .. b .. "," .. t .. "))")
      elseif op == "initobj" then a = pop(); local t = typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv); E("R.stref(" .. a .. "," .. Kt(t) .. "," .. K(function() return zero(t) end) .. "())") elseif op == "constrained" then cons = typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv); i = i + 1; goto continue
      elseif op == "call" or op == "callvirt" or op == "newobj" then
        local r = resolve(A, v, tv, mv); local n = #r.sig.p; local args = {}; for z = n, 1, -1 do local s1 = pop(); args[z] = s1 end; local this; if op ~= "newobj" and r.sig.this then this = pop(); if cons then this = "R.cons(" .. this .. "," .. Kt(cons) .. ")" elseif r.t.vt and not isstruct(r.t) and not (r.t.n == "System.Nullable`1") then this = this .. ".v" end; table.insert(args, 1, this) end
        local vt = op == "callvirt"; local ct = cons; cons = nil
        if op == "newobj" and (r.t.k == nil) and cil.isdelegate(r.t) then push("o", "R.dele(" .. Kt(r.t) .. "," .. args[1] .. "," .. args[2] .. ")")
        elseif cil.isdelegate(r.t) and r.name == "Invoke" then local ex = "R.invoke(" .. table.concat(args, ",") .. ")"; if r.sig.ret.n == "System.Void" then E(ex) else push(sty(r.sig.ret), ex) end
        else if ct and isstruct(ct) and cil.class(ct) then vt = true end; local slot = cn + 1; cn = slot; local cv, nw = vt, op == "newobj"; C[slot] = function(...) local f = binder(r, cv, nw); C[slot] = f; return f(...) end; local ex = "C[" .. slot .. "](" .. table.concat(args, ",") .. ")"
          if op == "newobj" then push(r.t.vt and "v" or "o", ex) elseif r.sig.ret.n == "System.Void" then E(ex) else push(sty(r.sig.ret), ex) end end
      elseif op == "ldftn" or op == "ldvirtftn" then local r = resolve(A, v, tv, mv); if op == "ldvirtftn" then pop() end; local f, fv; local vv = op == "ldvirtftn"; push("o", K({ fn = function(...) f = f or binder(r, vv, false); return f(...) end, static = not r.sig.this, r = r }))
      elseif op == "ret" then if m.sig.ret.n == "System.Void" then E("do return end") else a = pop(); E("do return " .. a .. " end") end; dead = true
      elseif op == "throw" then a = pop(); E("R.throw(" .. a .. ")"); dead = true elseif op == "rethrow" then E("error(ex,0)"); dead = true elseif op == "endfinally" then E("do return end"); dead = true elseif op == "endfilter" then a = pop(); E("do return " .. a .. " end"); dead = true
      elseif op == "ldfld" or op == "ldflda" or op == "stfld" then local f = field(A, v, tv, mv); if op == "stfld" then b = pop() end; a, ta = pop(); local vm = cil.class(f.t) or B[f.t.n]; local nm = "[" .. fmt("%q", f.n) .. "]"
        if vm then if op == "ldfld" then push(sty(f.ft), isstruct(f.ft) and "R.copy(" .. a .. nm .. ")" or a .. nm) elseif op == "stfld" then E(a .. nm .. "=" .. b) elseif isstruct(f.ft) then push("p", a .. nm) else push("p", "R.fref(" .. a .. "," .. fmt("%q", f.n) .. ")") end
        else local g, s1 = cil.X and cil.X.field(f), nil; local kk = K(cil.X and cil.X.field(f) or { get = function() cil.throw("System.NotSupportedException", f.t.n) end }); if op == "ldfld" then push(sty(f.ft), kk .. ".get(" .. a .. ")") elseif op == "stfld" then E(kk .. ".set(" .. a .. "," .. b .. ")") elseif isstruct(f.ft) then push("p", kk .. ".addr(" .. a .. ")") else push("p", kk .. ".ref(" .. a .. ")") end end
      elseif op == "ldsfld" or op == "ldsflda" or op == "stsfld" then local f = field(A, v, tv, mv); local cc = cil.class(f.t); if op == "stsfld" then b = pop() end
        if cc then local o = K(setmetatable({}, { __index = function(_, k) cinit(cc); return cc.stat[k] end, __newindex = function(_, k, y) cinit(cc); cc.stat[k] = y end })); local nm = "[" .. fmt("%q", f.n) .. "]"; if op == "ldsfld" then push(sty(f.ft), isstruct(f.ft) and "R.copy(" .. o .. nm .. ")" or o .. nm) elseif op == "stsfld" then E(o .. nm .. "=" .. b) elseif isstruct(f.ft) then push("p", o .. nm) else push("p", "R.fref(" .. o .. "," .. fmt("%q", f.n) .. ")") end
        elseif B[f.t.n] then local kk = K({ f = function() local s = B[f.t.n].s; local y = s and s[f.n]; if type(y) == "function" then return y(f.t) end; return y end }); if op == "stsfld" then E("") else push(op == "ldsflda" and "p" or sty(f.ft), op == "ldsflda" and "{v=" .. kk .. ".f()}" or kk .. ".f()") end
        else local kk = K(cil.X and cil.X.field(f, true) or { get = function() cil.throw("System.NotSupportedException", f.t.n) end }); if op == "ldsfld" then push(sty(f.ft), kk .. ".get()") elseif op == "stsfld" then E(kk .. ".set(nil," .. b .. ")") elseif isstruct(f.ft) then push("p", kk .. ".get()") else push("p", kk .. ".ref()") end end
      elseif op == "box" then a = pop(); push("o", "R.box(" .. Kt(typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv)) .. "," .. a .. ")") elseif op == "unbox.any" then a = pop(); local t = typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv); push(sty(t), "R.unboxany(" .. a .. "," .. Kt(t) .. ")") elseif op == "unbox" then a = pop(); local t = typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv); push("p", isstruct(t) and a or "{v=R.unbox(" .. a .. ")}")
      elseif op == "castclass" then a = pop(); push("o", "R.cast(" .. a .. "," .. Kt(typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv)) .. ")") elseif op == "isinst" then a = pop(); local t = Kt(typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv)); push("o", "R.isinst(" .. a .. "," .. t .. ") and " .. a .. " or nil")
      elseif op == "newarr" then a = pop(); push("o", "R.newarr(" .. Kt(typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv)) .. "," .. a .. ")") elseif op == "ldlen" then a = pop(); push("i4", "#" .. a) elseif op == "ldelem" or op == "ldelemt" then b = pop(); a = pop(); local ty = v == "r" and "r" or v == "o" and "o" or "i4"; if op == "ldelemt" then local t = typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv); ty = sty(t); push(ty, isstruct(t) and "R.copy(R.aidx(" .. a .. "," .. b .. "))" or "R.aidx(" .. a .. "," .. b .. ")") else push(ty, "R.aidx(" .. a .. "," .. b .. ")") end
      elseif op == "stelem" or op == "stelemt" then local z = pop(); b = pop(); a = pop(); E("R.aidx(" .. a .. "," .. b .. ") " .. a .. "[" .. b .. "]=" .. z) elseif op == "ldelema" then b = pop(); a = pop(); local t = typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv); if isstruct(t) then push("p", "R.aidx(" .. a .. "," .. b .. ")") else push("p", "R.fref(" .. a .. "," .. b .. ")") end
      elseif op == "ldtoken" then push("v", K(R.ldtok(A, v, tv, mv))) elseif op == "sizeof" then local t = typeof_tok(A, v >> 24, v & 0xFFFFFF, tv, mv); push("i4", tostring(({ ["System.Byte"] = 1, ["System.SByte"] = 1, ["System.Boolean"] = 1, ["System.Int16"] = 2, ["System.UInt16"] = 2, ["System.Char"] = 2, ["System.Int64"] = 8, ["System.UInt64"] = 8, ["System.Double"] = 8 })[t.n] or 4))
      else error("instruction " .. op) end
      cons = nil; i = i + 1
      ::continue::
    end
    if not dead and I[i or 0] then E("do return " .. hi .. " end") end
  end
  region(0, I[#I].nx, {}, false); local body = table.concat(out, "\n")
  local na = #ats; local pa, dl = {}, {}; for z = 1, na do pa[z] = "p" .. z end; local hd = "local C,R,cell=... return function(" .. table.concat(pa, ",") .. ")\n"
  if big then hd = hd .. "local Z={}\n" else local n = {}; for z = 1, mxs do n[z] = "s" .. z end; if #n > 0 then hd = hd .. "local " .. table.concat(n, ",") .. "\n" end; n = {}; for z = 1, #lts do n[z] = "l" .. z end; if #n > 0 then hd = hd .. "local " .. table.concat(n, ",") .. "\n" end; n = {}; for z = 1, na do n[z] = "a" .. z end; if na > 0 then hd = hd .. "local " .. table.concat(n, ",") .. "\n" end end
  for z = 1, na do hd = hd .. AV(z) .. "=" .. (cellA(z) and "{v=p" .. z .. "}" or "p" .. z) .. "\n" end
  for z, t in ipairs(lts) do local k = zero(t); if cellL(z) then hd = hd .. LV(z) .. "={v=" .. (k == nil and "nil" or type(k) == "table" and K(function() return zero(t) end) .. "()" or tostring(k)) .. "}\n" elseif k ~= nil then hd = hd .. LV(z) .. "=" .. (type(k) == "table" and K(function() return zero(t) end) .. "()" or tostring(k)) .. "\n" end end
  local src = hd .. body .. "\nend"; local f, e = load(src, "=" .. c.t.n .. "." .. m.name, "t"); if not f then if cil.debug then print(src) end; error(e, 0) end; return f(C, R)
end
function cil.attrs(A, tab, n)                   -- { { n = class, a = values, named = values } }; types come as types, enums as numbers
  local r = {}; for i = 1, A.rows[12] do local x = A.row(12, i); if x[1][1] == tab and x[1][2] == n then local ok, at = pcall(function()
    local c = resolve(A, x[2][1] << 24 | x[2][2]); local q, len = A.blob(x[3]); local e = q + len; q = q + 2; local d = A.data; local out = { n = c.t.n, a = {}, named = {} }
    local function str() if byte(d, q) == 255 then q = q + 1; return nil end; local l; l, q = A.clen(q); local v = sub(d, q, q + l - 1); q = q + l; return v end
    local FM = { ["System.Boolean"] = "B", ["System.Char"] = "<I2", ["System.SByte"] = "b", ["System.Byte"] = "B", ["System.Int16"] = "<i2", ["System.UInt16"] = "<I2", ["System.Int32"] = "<i4", ["System.UInt32"] = "<I4", ["System.Int64"] = "<i8", ["System.UInt64"] = "<I8", ["System.Single"] = "<f", ["System.Double"] = "<d" }
    local TAG = { [2] = "System.Boolean", [3] = "System.Char", [4] = "System.SByte", [5] = "System.Byte", [6] = "System.Int16", [7] = "System.UInt16", [8] = "System.Int32", [9] = "System.UInt32", [10] = "System.Int64", [11] = "System.UInt64", [12] = "System.Single", [13] = "System.Double", [14] = "System.String", [0x50] = "System.Type", [0x51] = "System.Object" }
    local val; local function tagged() local g = byte(d, q); q = q + 1; if g == 0x1D then return mk("System.Array", false, nil, "arr", tagged()) elseif g == 0x55 then str(); return types["System.Int32"] end; return mk(TAG[g] or "System.Int32") end
    function val(t) if t.k == "arr" then local z; z, q = unpack_("<i4", d, q); if z < 0 then return nil end; local l = { n = z }; for j = 1, z do l[j] = val(t.el) end; return l end; if t.n == "System.String" then return str() elseif t.n == "System.Type" then local s = str(); return s and mk((s:match("^[^,]+"))) elseif t.n == "System.Object" then return val(tagged()) end; local v; v, q = unpack_(FM[t.n] or "<i4", d, q); return v end
    for j, t in ipairs(c.sig.p) do out.a[j] = val(t) end; out.np = #c.sig.p; if q + 1 < e then local z; z, q = unpack_("<I2", d, q); for _ = 1, z do q = q + 1; local t = tagged(); local nm = str(); out.named[nm] = val(t) end end; return out end); if ok then r[#r + 1] = at end end end; return r end
function cil.pnames(m) local A, r = m.A, {}; local n = A.rows[6]; local nx = m.i < n and A.row(6, m.i + 1)[6] or A.rows[8] + 1; for i = m.po, nx - 1 do local x = A.row(8, i); r[x[2]] = x[3] end; return r end
cil.compile_ = compile; cil.resolve, cil.findm, cil.field, cil.rdtype, cil.rdsig, cil.open, cil.sigkey = resolve, findm, field, rdtype, rdsig, open, sigkey
Arr.__len = function(a) return a.n end
math.udiv = function(a, b) if b == 0 then cil.throw("System.DivideByZeroException") end; if b < 0 then return math.ult(a, b) and 0 or 1 end; if a >= 0 then return a // b end; local q = ((a >> 1) // b) << 1; if not math.ult(a - q * b, b) then q = q + 1 end; return q end
math.urem = function(a, b) return a - math.udiv(a, b) * b end
local reg = ...; if type(reg) == "table" then reg["mh.cil"] = cil; cil.host = reg["mh.host"] end
return cil
