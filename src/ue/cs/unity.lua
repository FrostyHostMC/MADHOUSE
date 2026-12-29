-- MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE.
-- Connects C# script mods to a running Unity game. Everything is asked for by name while the game runs: nothing about any game is written here.
local reg = ...; local cil, il, mh, guarded = reg["mh.cil"], reg.il, reg["mh.host"], reg["mh.guarded"]
local B, mk, Box, Arr, cls, throw, R = cil.B, cil.mk, cil.Box, cil.Arr, cil.cls, cil.throw, cil.R
local X = {}; local U = { X = X, comps = {}, mods = {}, S = {} }; reg["mh.unitylib"] = U
local S = U.S                                     -- static calls answered here instead of by the game: S[class][method](x, ...)
local PRIMS = { [1] = "System.Void", [2] = "System.Boolean", [3] = "System.Char", [4] = "System.SByte", [5] = "System.Byte", [6] = "System.Int16", [7] = "System.UInt16", [8] = "System.Int32", [9] = "System.UInt32", [10] = "System.Int64", [11] = "System.UInt64", [12] = "System.Single", [13] = "System.Double", [14] = "System.String", [24] = "System.IntPtr", [25] = "System.UIntPtr", [28] = "System.Object" }

-- classes ------------------------------------------------------------------------------------------------------------------
-- tools that make DLLs for these games put "Il2Cpp" in front of the game's own names; the game doesn't have that
local function strip(n) local s = n:gsub("^Il2Cpp%.", ""):gsub("^Il2Cpp(%u)", "%1"); return s end
local K, I = {}, {}
local function lookup(n) local first, rest = n:match("^([^%+]+)%+?(.*)$"); if not first then return nil end; local ns, nm = first:match("^(.*)%.([^%.]+)$"); local k = il.find(ns or "", nm or first); for p in rest:gmatch("[^%+]+") do if not k then break end; k = il.nested(k, p) end; return k end
local function kls(n) local k = K[n]; if k == nil then k = lookup(n); if not k then local s = strip(n); if s ~= n then k = kls(s) end end; K[n] = k or false end; return k or nil end
U.kls = kls
local function info(k) local i = I[k]; if not i then local ns, n, p, d, vt, en, el = il.info(k); i = { k = k, n = n, parent = p, vt = vt, enum = en, el = el }; I[k] = i; i.full = el and info(el).full .. "[]" or d and info(d).full .. "+" .. n or (ns ~= "" and ns .. "." or "") .. n end; return i end
U.info = info
local function methods(k) local i = info(k); if not i.m then local m = {}; for _, x in ipairs(il.methods(k)) do x.k = k; m[x.n] = m[x.n] or {}; table.insert(m[x.n], x) end; i.m = m end; return i.m end
local function fields(k) local i = info(k); if not i.f then i.f = il.fields(k); for n, f in pairs(i.f) do f.n = n end end; return i.f end
U.methods, U.fields = methods, fields
local function findfield(k, n) while k do local f = fields(k)[n]; if f then return f end; k = info(k).parent end end
U.findfield = findfield
local function gname(t) if t.c == 0x1D and t.k and t.k ~= 0 then return info(t.k).full end; return PRIMS[t.c] and not (t.k and t.k ~= 0) and PRIMS[t.c] or t.k and t.k ~= 0 and info(t.k).full or t.n end   -- a type as the game has it
local function mname(t) if t.el then return t.k == "ref" and mname(t.el) or mname(t.el) .. "[]" end; return strip(t.n) end                                                               -- and as the mod has it
local function totype(t) if t.c == 0x1D and t.k and t.k ~= 0 and info(t.k).el then local e = info(t.k).el; return mk("System.Array", false, nil, "arr", mk(info(e).full, info(e).vt)) end; local n = gname(t); return mk(n, t.k and t.k ~= 0 and info(t.k).vt or cil.NUM[n] ~= nil) end
U.totype = totype
local function ktype(k) local i = info(k); if i.el then return mk("System.Array", false, nil, "arr", ktype(i.el)) end; return mk(i.full, i.vt) end; U.ktype = ktype
local OBJ = mk("System.Object", false)

-- structs are Lua tables with the game's own field names
local SM = {}
local function smt(k) local m = SM[k]; if not m then local n = info(k).full; m = { ext = true, struct = true, k = k, name = n, isa = { [n] = true, ["System.ValueType"] = true, ["System.Object"] = true }, __tostring = function(o) return cil.tostr(o) end }; SM[k] = m end; return m end
reg["il.struct"] = function(t, k) return setmetatable(t, smt(k)) end
reg["il.kof"] = function(t) local m = getmetatable(t); return m and m.k or 0 end
reg["il.box"] = function(v, k) return setmetatable({ t = ktype(k), v = v }, Box) end
local function live(get, set, k) return setmetatable({}, { ext = true, struct = true, k = k, name = info(k).full, isa = smt(k).isa, live = get, __index = function(_, n) return get()[n] end, __newindex = function(_, n, v) local s = get(); s[n] = v; set(s) end, __tostring = function(o) return cil.tostr(o) end }) end
function X.isstruct(t) local k = kls(t.n); if not k then return false end; local i = info(k); return i.vt and not i.enum and not cil.NUM[i.full] end
function X.zero(t)
  local k = kls(t.n); if not k then return nil end; local i = info(k); if not i.vt then return nil end; if i.enum then return 0 end
  local s = {}; for n, f in pairs(fields(k)) do if not f.s then local c = f.t.c; if c == 0x11 then s[n] = X.zero(totype(f.t)) elseif c == 12 or c == 13 then s[n] = 0.0 elseif c < 14 or c == 24 or c == 25 then s[n] = 0 end end end; return setmetatable(s, smt(k))
end

-- arrays from the game read and write the game's own memory
local AX = { arr = true, __index = function(a, i) local u = rawget(a, 0x7FFFFFFF); if i == "n" then return il.len(u) elseif i == "t" then return ktype(rawget(a, 0x7FFFFFFE)) elseif math.type(i) == "integer" then return il.at(u, i) end end, __newindex = function(a, i, v) il.at(rawget(a, 0x7FFFFFFF), i, v) end, __len = function(a) return il.len(rawget(a, 0x7FFFFFFF)) end, __tostring = function(o) return cil.tostr(o) end }
cil.ArrX = AX; reg["il.arr"] = function(u, ek) return setmetatable({ [0x7FFFFFFF] = u, [0x7FFFFFFE] = ek }, AX) end

-- something of ours on its way into the game: gives the value and, when it must be boxed, the class
local dcache, byid = setmetatable({}, { __mode = "k" }), {}
local NILT = {}
local function delegate(d, k)
  local i = info(k); if i.full == "System.Delegate" or i.full == "System.MulticastDelegate" or i.full == "System.Object" then k = kls(d.t.n) or k end
  local l = d.list; local a, b = l[1][1] or NILT, l[1][3] and l[1][3].r or l[1][2]; if type(a) ~= "table" then a = NILT; b = l[1][2] end; if #l > 1 then a, b = d, d end
  local c = dcache[a]; if not c then c = {}; dcache[a] = c end; c = c[k] or (function() c[k] = {}; return c[k] end)(); if not c[b] then local n, u = il.dele(k); byid[n] = { d = d, home = cil.home, A = cil.curasm }; c[b] = u end; return c[b]
end
local function toobj(v, k)
  local ty = type(v); if ty == "number" then return v, kls(math.type(v) == "integer" and "System.Int32" or "System.Single") elseif ty == "boolean" then return v, kls("System.Boolean") elseif ty ~= "table" then return nil end
  local mt = getmetatable(v); if mt == Box then return v.v, kls(v.t.n) end; if mt == AX then return rawget(v, 0x7FFFFFFF) end
  if mt == Arr then local ek = k ~= 0 and info(k).el or v.t.el and nil or kls(v.t.n) or kls("System.Object"); local a = il.newa(ek, v.n); for i = 0, v.n - 1 do if v[i] ~= nil then il.at(a, i, v[i]) end end; return a end
  if mt == cil.Dele then return delegate(v, k) end; if mt.ext then return mt.live and mt.live() or v, mt.k end
  if mt == B["System.Type"].mt then local c = kls(v.t.n); if not c then throw("System.TypeLoadException", "the game has no class " .. v.t.n) end; return il.tyob(c) end
  if k ~= 0 and mt.name == "System.Collections.Generic.List`1" and info(k).n == "List`1" then local o, m = il.new(k), methods(k); for _, c in ipairs(m[".ctor"]) do if #c.p == 0 then il.call(c.m, o) end end; for i = 0, v.n - 1 do il.call(m.Add[1].m, o, v[i]) end; return o end
  if mt.name and k ~= 0 and info(k).n:find("^I") and v.n and mt.name:find("List`1", 1, true) then local ek; for _, m in ipairs(il.methods(k)) do if m.r.k ~= 0 then ek = m.r.k end end; local a = il.newa(kls("System.Object"), v.n); for i = 0, v.n - 1 do il.at(a, i, v[i]) end; return a end
  if mt.cls then local r = rawget(v, "$"); if r then return r.tr end end; return nil
end
reg["il.toobj"] = toobj
reg["il.raise"] = function(n, msg, ob) local b = B[n]; if not (b and b.isa and b.isa["System.Exception"]) then b = B["System.Exception"]; msg = n .. ": " .. msg end; local o = b.new and b.new(msg) or setmetatable({ _msg = msg }, b.mt); rawset(o, "game", ob); return o end

-- picking the method a call means ---------------------------------------------------------------------------------------------
local function generic(m) if m.g then return true end; if m.r.c == 0x1E or m.r.c == 0x1D and m.r.k and m.r.k ~= 0 and info(m.r.k).full:find("^T[%w]*%[") then return true end; for _, p in ipairs(m.p) do if p.c == 0x1E then return true end end; return false end
local function score(m, want, skip)
  local s, z = 0, 0; for i, p in ipairs(m.p) do if i ~= skip then z = z + 1; local w = want[z]; if w then local a, b = gname(p), mname(w); if a == b then s = s + 4 elseif cil.NUM[b] and p.k and p.k ~= 0 and info(p.k).enum then s = s + 1 elseif cil.NUM[a] and cil.NUM[b] then s = s + (cil.NUM[a] == cil.NUM[b] and 1 or cil.NUM[a] == "r" and 0 or -4) elseif cil.NUM[a] or cil.NUM[b] or a == "System.String" or b == "System.String" and a ~= "System.Object" then if not ((cil.NUM[a] or p.c == 0x11) and not cil.NUM[b]) then s = s - 6 end elseif a:gsub("`.*", "") == b:gsub("`.*", "") then s = s + 3 elseif a == "System.Object" or p.c == 0x13 then s = s + 1 elseif kls(b) and p.k ~= 0 and il.isa(kls(b), p.k) then s = s + 2 else s = s - 2 end end; if (p.r or false) ~= (w and w.k == "ref" or false) then s = s - 8 end end end; return s
end
local function pick(k, name, want, static, gen)
  local top = k; while k do local l = methods(k)[name]; local best, bs = nil, -99
    if l then for _, m in ipairs(l) do if (m.s and true or false) == static then
        if gen then local at; for i, p in ipairs(m.p) do if gname(p) == "System.Type" and not at then at = i end end; if not generic(m) then local s; if at and #m.p == #want + 1 then s = score(m, want, at) + 1 elseif #m.p == #want then s = score(m, want); at = nil end; if s and s > bs then best, bs = { m = m, at = at }, s end end
        elseif #m.p == #want and not generic(m) then local s = score(m, want); if s > bs then best, bs = { m = m }, s end end end end end
    if best and bs > -6 * math.max(1, #want) then return best end; k = info(k).parent end
  if not static and not gen then k = top; while k do for n, l in pairs(methods(k)) do if n:sub(-#name - 1) == "." .. name then for _, m in ipairs(l) do if #m.p == #want then return { m = m } end end end end; k = info(k).parent end end
end
U.pick = pick
local function gone(x) throw("System.MissingMethodException", "this game has no " .. strip(x.t.n) .. "." .. x.name .. " with " .. #x.sig.p .. " value" .. (#x.sig.p == 1 and "" or "s")) end
-- DLLs made with those tools see the game's fields as get_ and set_ methods
local function asfield(k, x) local n = x.name:match("^[gs]et_(.+)$"); local f = n and findfield(k, n); if not f then return nil end; if x.name:sub(1, 1) == "g" then return function(o) return il.get(f.f, o) end end; return function(o, v) il.put(f.f, o, v) end end
local function perform(k, x, static)              -- the Lua function that carries out x on class k; remembered
  local c = x.xc; if not c then c = {}; x.xc = c end; local f = c[k]; if f then return f end
  local want = x.sig.p; local m = pick(k, x.name, want, static, x.ma ~= nil)
  if m then local id, at, n = m.m.m, m.at, #want
    if at then local T = x.ma[1]; f = function(o, ...) local a = { ... }; table.insert(a, at, cil.typeobj(T)); for i = n + 1, at, -1 do a[i] = i == at and cil.typeobj(T) or i > at and (select(i - 1, ...)) or a[i] end; return il.call(id, o, table.unpack(a, 1, n + 1)) end
    elseif m.m.p[1] then f = function(o, ...) return il.call(id, o, ...) end else f = function(o) return il.call(id, o) end end
  else f = asfield(k, x); if f and static then local g = f; f = function(_, v) return g(nil, v) end end end
  if not f then if static and x.name == "op_Implicit" then f = function(_, v) return v end else gone(x) end end
  c[k] = f; return f
end

-- calls ------------------------------------------------------------------------------------------------------------------------
local comps = U.comps
local MB = {}; U.MB = MB                          -- what a script component of a mod can do itself; the rest goes to its object in the game
local function inst(o, x, ...)
  if o == nil then throw("System.NullReferenceException", "nothing to call " .. x.name .. " on") end; local ty = type(o)
  if ty == "userdata" then
    if x.name == "GetEnumerator" and #x.sig.p == 0 and not x.t.n:find("^Il2Cpp") then return cil.mkenum(X.step(o)) end
    if x.ma then local c = cil.class(x.ma[1]); local g = U.G[x.name]; if g and (c or g.any) then local r = table.pack(g.f(o, c, x, ...)); if r.n > 0 then return r[1] end end; if (x.name == "Cast" or x.name == "TryCast") and #x.sig.p == 0 then if cil.isinst(o, x.ma[1]) then return o end; if x.name == "TryCast" then return nil end; throw("System.InvalidCastException", "Specified cast is not valid.") end end
    return perform(il.klass(o), x, false)(o, ...)
  end
  if ty == "table" then local mt = getmetatable(o); if mt == Box then local k = kls(o.t.n); if k then return perform(k, x, false)(o, ...) end elseif mt.ext then local n = strip(x.t.n); if x.name == "Equals" or x.name == "GetHashCode" and n:find("^System") then return cil.R.eq and (x.name == "Equals" and cil.eq(o, (...)) or cil.hash(o)) end; return perform(mt.k, x, false)(o, ...)
    elseif mt.cls then return U.oncomp(o, x, ...) elseif mt == Arr or mt == AX then local f = cil.blookup(B["System.Array"], x.name, #x.sig.p); if f then return f(o, ...) end elseif mt == cil.Dele and x.name == "Invoke" then return cil.invoke(o, ...) elseif mt.b then local f = mt.b.g and (mt.b.g[x.short] or mt.b.g[x.name]); if f then return f(x, o, ...) end; f = cil.blookup(mt.b, x.name, #x.sig.p); if f then return f(o, ...) end end end
  gone(x)
end
X.call = inst
local ctorfix = {}; U.ctorfix = ctorfix
function X.bind(x, virt, ctor)
  local n = strip(x.t.n)
  if ctor then local f = ctorfix[n]; if f then return function(...) return f(x, ...) end end; return function(...) local k = kls(n); if not k then throw("System.TypeLoadException", "this game has no " .. n) end
      if info(k).vt then local s = X.zero(x.t); if #x.sig.p == 0 and not methods(k)[".ctor"] then return s end; perform(k, x, false)(s, ...); return s end; if #x.sig.p == 0 and not methods(k)[".ctor"] then return il.new(k) end; local o = il.new(k); perform(k, x, false)(o, ...); return o end end
  if x.sig.this then if x.name == ".ctor" then return function(o, ...) if type(o) == "table" and getmetatable(o).cls then return end; return inst(o, x, ...) end end; return function(o, ...) return inst(o, x, ...) end end
  local own = S[n]; own = own and (own[x.short] or own[x.name] or own["*"]); local g = x.ma and U.SG[x.name]
  return function(...)
    if own then local r = table.pack(own(x, ...)); if r[1] ~= U.pass then return r[1] end end
    if g then local r = table.pack(g(x, cil.class(x.ma[1]), ...)); if r[1] ~= U.pass then return r[1] end end
    local k = kls(n); if not k then if x.name == "op_Implicit" then return (...) end; throw("System.TypeLoadException", "this game has no " .. n) end; return perform(k, x, true)(nil, ...) end
end
U.pass = {}
function X.invoke(d, ...) local k = il.klass(d); local i = info(k); if not i.inv then i.inv = methods(k).Invoke[1].m end; return il.call(i.inv, d, ...) end
function X.isdelegate(t) local k = kls(t.n); local p = k and info(k).parent; return p and info(p).full == "System.MulticastDelegate" or false end

-- fields
function X.field(f, static)
  local kk, fd; local function get() if fd == nil then kk = kls(f.t.n); fd = kk and findfield(kk, f.n) or false end; if not fd then throw("System.MissingFieldException", "this game has no " .. strip(f.t.n) .. "." .. f.n) end; return fd end
  local o1 = S[strip(f.t.n)]; o1 = o1 and o1["." .. f.n]
  if static then if o1 then return { get = o1, set = function() end, ref = function() return { v = o1() } end } end; return { get = function() return il.get(get().f, nil) end, set = function(_, v) il.put(get().f, nil, v) end, ref = function() return R.xref(function() return il.get(get().f, nil) end, function(v) il.put(get().f, nil, v) end) end } end
  local function host(o) if o == nil then throw("System.NullReferenceException", "nothing to read " .. f.n .. " from") end; return o end
  return { get = function(o) host(o); if type(o) == "table" then local v = o[f.n]; if v == nil and getmetatable(o).k == nil then return nil end; return cil.copy(v) end; return il.get(get().f, o) end,
    set = function(o, v) host(o); if type(o) == "table" then o[f.n] = v else il.put(get().f, o, v) end end,
    addr = function(o) host(o); if type(o) == "table" then return o[f.n] end; local d = get(); return live(function() return il.get(d.f, o) end, function(s) il.put(d.f, o, s) end, d.t.k) end,
    ref = function(o) host(o); if type(o) == "table" then return cil.fref(o, f.n) end; local d = get(); return R.xref(function() return il.get(d.f, o) end, function(v) il.put(d.f, o, v) end) end }
end

-- types
local function chain(k, n) while k do if info(k).full == n then return true end; k = info(k).parent end; return false end
local EXTRA = { ["BepInEx.BaseUnityPlugin"] = "UnityEngine.MonoBehaviour" }
function X.subtype(a, b) local bn = strip(b.n); local an = strip(a.n); if EXTRA[an] then if bn == an then return true end; an = EXTRA[an] end; if an == bn or bn == "System.Object" then return true end; local ka, kb = kls(an), kls(bn); if ka and kb and il.isa(ka, kb) then return true end; return ka and chain(ka, bn) or false end
function X.isinst(o, t) if type(o) ~= "userdata" then return false end; local k = il.klass(o); if not k then return false end; local n = strip(t.n); if t.k == "arr" then return info(k).el ~= nil end; if n == info(k).full or chain(k, n) then return true end; local kb = kls(n); if kb and il.isa(k, kb) then return true end; if n:find("^System%.Collections") then local m = methods(k); return m.GetEnumerator ~= nil and (n:find("IEnumerable", 1, true) ~= nil or m.get_Count ~= nil and n:find("I[CL]") ~= nil) end; return false end
function X.same(a, b) if type(a) ~= "userdata" or type(b) ~= "userdata" then return false end; return il.same(a, b) end
function X.id(o) return il.id(o) end
function X.typeof(o) return ktype(il.klass(o)) end
function X.unbox(o) return o end
function X.tostr(o) local k = type(o) == "userdata" and il.klass(o) or getmetatable(o).k; local ok, s = pcall(function() local m = pick(k, "ToString", {}, false); return il.call(m.m.m, o) end); return ok and s or info(k).full end
function X.exists(n) return kls(n) ~= nil end
function X.basetype(t) local k = kls(t.n); local p = k and info(k).parent; return p and ktype(p) or nil end
function X.new(t, ...) local n = select("#", ...); local p = {}; for i = 1, n do p[i] = cil.typeof((select(i, ...)) or "") end; return X.bind({ t = t, name = ".ctor", short = ".ctor/" .. n, sig = { p = p, this = true, ret = OBJ } }, false, true)(...) end
local function enums(t) local k = kls(t.n); if not k then return {} end; local i = info(k); if not i.en then i.en = {}; for n, f in pairs(fields(k)) do if f.s and f.lit then local v = il.get(f.f, nil); if type(v) == "table" then v = v.v end; i.en[#i.en + 1] = { n, v } end end; table.sort(i.en, function(a, b) return a[2] < b[2] or a[2] == b[2] and a[1] < b[1] end) end; return i.en end
function X.enumlist(t) local r = {}; for i, e in ipairs(enums(t)) do r[i] = e end; return r end
function X.enumname(t, v) local l = enums(t); for _, e in ipairs(l) do if e[2] == v then return e[1] end end; if v ~= 0 then local r, z = {}, v; for _, e in ipairs(l) do if e[2] ~= 0 and e[2] & (e[2] - 1) == 0 and z & e[2] == e[2] then r[#r + 1] = e[1]; z = z & ~e[2] end end; if z == 0 and #r > 0 then return table.concat(r, ", ") end end end
function X.reflect_field(t, n, mt) local k = kls(t.n); local f = k and findfield(k, n); if not f then return nil end; return setmetatable({ static = f.s, f = { n = n, ft = totype(f.t), t = t }, get = function(o) return il.get(f.f, not f.s and o or nil) end, set = function(o, v) il.put(f.f, not f.s and o or nil, v) end }, mt) end
function X.mi(m, mt) local p = {}; for i, a in ipairs(m.p) do p[i] = totype(a); if a.r then p[i] = mk("&", true, nil, "ref", p[i]) end end; local rt = totype(m.r); return setmetatable({ name = m.n, static = m.s, p = p, ret = rt, t = ktype(m.k), xm = m, call = function(...) if m.s then return cil.box(rt, il.call(m.m, nil, ...)) end; return cil.box(rt, il.call(m.m, ...)) end }, mt) end
function X.reflect_method(t, n, types, mt) local k = kls(t.n); while k do local l = methods(k)[n]; if l then if not types then for _, m in ipairs(l) do if not generic(m) then return X.mi(m, mt) end end; return X.mi(l[1], mt) end; for _, m in ipairs(l) do if #m.p == types.n then local ok = true; for i, p in ipairs(m.p) do local w = types[i - 1].t; ok = ok and gname(p) == mname(w) end; if ok then return X.mi(m, mt) end end end end; k = info(k).parent end end
local step1 = {}
function X.step(o)                                -- walks anything the game can walk
  local function S0(n) local x = step1[n]; if not x then x = { t = OBJ, name = n, sig = { p = {}, this = true, ret = OBJ } }; step1[n] = x end; return x end
  local e = o; local k = type(o) == "userdata" and il.klass(o) or getmetatable(o).k; if pick(k, "GetEnumerator", {}, false) then e = perform(k, S0 "GetEnumerator", false)(o) end; local ek = type(e) == "userdata" and il.klass(e) or getmetatable(e).k; local mn, cu = perform(ek, S0 "MoveNext", false), perform(ek, S0 "get_Current", false)
  return function() if not R.truth(mn(e)) then return false end; local v = cu(e); local m = type(v) == "table" and getmetatable(v); if m and m.ext and m.name:find("KeyValuePair`2", 1, true) then v = cil.kv(v.key, v.value) end; return true, v end
end
cil.X = X

-- the mod that is running decides which folder files land in ----------------------------------------------------------------------
local function enter(mod, f, ...) local h, a, c = cil.home, cil.curasm, U.cur; cil.home, cil.curasm, U.cur = mod.home, mod.A or a, mod; local r = table.pack(xpcall(f, function(e) if type(e) == "table" and not e._at then rawset(e, "_at", (debug.traceback("", 2):match("%[C%]:.-\n%s*(.-): in") or debug.traceback("", 2):match("\n%s*([%w_%.%+<>`]+:%d+)") or "?")) end; return e end, ...)); cil.home, cil.curasm, U.cur = h, a, c
  if not r[1] then local s = cil.errtext(r[2]); mod.err = mod.err or {}; local n = (mod.err[s] or 0) + 1; mod.err[s] = n; if n <= 3 then mh.log(mod.name .. ": " .. s .. (n == 3 and " (not repeating this)" or "")) end; if s:find("held the game up", 1, true) then mod.slow = (mod.slow or 0) + 1; if mod.slow >= 3 and not mod.off then mod.off = true; mh.log(mod.name .. " was stopped: it kept holding the game up") end end; return nil, true end; return r[2] end
U.enter = enter
reg["il.onhook"] = function(n, post, self, a)
  local d = byid[n]; if d then local m = d.mod or U.byhome[d.home] or { name = "?", home = d.home, A = d.A }; a.r = enter(m, cil.invoke, d.d, table.unpack(a, 1, 16)); return true, true, false end
  return U.patched(n, post, self, a)
end
U.byhome = {}; function U.patched() return false, false, false end

-- small helpers to reach the game from here
local UE = "UnityEngine."
local function gcall(class, name, o, ...) local x = { t = mk(class), name = name, sig = { p = {}, this = o ~= nil } }; for i = 1, select("#", ...) do local v = (select(i, ...)); x.sig.p[i] = v == nil and OBJ or type(v) == "boolean" and mk("System.Boolean", true) or cil.typeof(v) end; if o ~= nil then return inst(o, x, ...) end; local k = kls(class); if not k then gone(x) end; return perform(k, x, true)(nil, ...) end
U.gcall = gcall
local fast = {}; local function quick(class, name) local f = fast[class .. name]; if not f then f = perform(kls(class), { t = mk(class), name = name, sig = { p = {}, ret = OBJ } }, true); fast[class .. name] = f end; return f(nil) end; U.quick = quick
local eqx; local function alive(o) if o == nil then return false end; if type(o) == "table" then local r = rawget(o, "$"); return r == nil or not r.dead end; if not eqx then local k = kls(UE .. "Object"); for _, m in ipairs(methods(k).op_Implicit or {}) do eqx = m.m end; eqx = eqx or false end; return not eqx or R.truth(il.call(eqx, nil, o)) end
U.alive = alive

-- script components that mods add -------------------------------------------------------------------------------------------------
local function life(r, name, ...) local n = select("#", ...); local key = name .. (n == 0 and "()" or "/" .. n); local f = r.c.vt[key]; if f and not r.mod.off then return enter(r.mod, f, r.o, ...) end end
U.life = life
local function spawn(c, go, mod)
  cil.cinit(c); local o = cil.alloc(c); local r = { o = o, c = c, go = go, tr = gcall(UE .. "GameObject", "get_transform", go), mod = mod or U.cur, on = true, co = {}, inv = {} }; rawset(o, "$", r); comps[#comps + 1] = r
  local m = c.m[".ctor/0"] or c.m[".ctor()"]; if m then enter(r.mod, m.call, o) elseif c.m[".ctor/1"] then enter(r.mod, c.m[".ctor/1"].call, o, 0) end; life(r, "Awake"); if r.on then life(r, "OnEnable") end; return o
end
U.spawn = spawn
local function kill(r) if r.dead then return end; r.dead = true; if r.on then life(r, "OnDisable") end; life(r, "OnDestroy") end
local function on(go, c, all) local l = {}; for _, r in ipairs(comps) do if not r.dead and (r.c == c or r.c.isa[c.t.key]) and (go == nil or il.same(r.go, go)) then if not all then return r.o end; l[#l + 1] = r.o end end; if all then local a = cil.newarr(c.t, #l); for i, o in ipairs(l) do a[i - 1] = o end; return a end end
local function goof(o) if type(o) == "table" then return rawget(o, "$").go end; if chain(il.klass(o), UE .. "GameObject") then return o end; return gcall(UE .. "Component", "get_gameObject", o) end
U.goof = goof
-- <T> calls: ours when T is a mod's class
U.G = { AddComponent = { f = function(o, c) return spawn(c, goof(o)) end }, GetComponent = { f = function(o, c) return on(goof(o), c) end }, GetComponentInChildren = { f = function(o, c) return on(goof(o), c) end }, GetComponentInParent = { f = function(o, c) return on(goof(o), c) end }, GetComponents = { f = function(o, c) return on(goof(o), c, true) end }, GetComponentsInChildren = { f = function(o, c) return on(goof(o), c, true) end }, TryGetComponent = { any = true, f = function(o, c, x, r) local v; if c then v = on(goof(o), c) else v = perform(il.klass(o), { t = x.t, name = "GetComponent", ma = x.ma, sig = { p = {}, this = true, ret = OBJ } }, false)(o); if not alive(v) then v = nil end end; r.v = v; return v ~= nil end } }
local function anyof(x, c, ...) if c then return on(nil, c) end; return U.pass end; local function allof(x, c, ...) if c then return on(nil, c, true) end; return U.pass end
U.SG = { FindObjectOfType = anyof, FindFirstObjectByType = anyof, FindAnyObjectByType = anyof, FindObjectsOfType = allof, FindObjectsByType = allof, FindObjectsOfTypeAll = allof, Of = function(x) return cil.typeobj(x.ma[1]) end, RegisterTypeInIl2Cpp = function() end, ConvertDelegate = function(x, _, d) return d and setmetatable({ t = x.ma[1], list = d.list }, cil.Dele) end }

local WT = { b = { name = "wait", isa = {}, m = {} }, name = "wait", isa = {} }; WT.b.mt = WT
local function wait(f) return function(x, ...) return setmetatable({ w = f(...) }, WT) end end
ctorfix[UE .. "WaitForSeconds"] = wait(function(s) return { game = s } end); ctorfix[UE .. "WaitForSecondsRealtime"] = wait(function(s) return { real = s } end); ctorfix[UE .. "WaitForEndOfFrame"] = wait(function() return {} end); ctorfix[UE .. "WaitForFixedUpdate"] = wait(function() return {} end); ctorfix[UE .. "WaitUntil"] = wait(function(d) return { till = d } end); ctorfix[UE .. "WaitWhile"] = wait(function(d) return { whil = d } end)
local gt = 0.0
local function costart(list, e, mod, name) local co = setmetatable({ stack = { cil.step(e) }, mod = mod, e = e, name = name }, WT); list[#list + 1] = co; return co end
local function corun(co)                          -- one step; true when it is over
  local w = co.wait; if w then if w.till then if not R.truth(cil.invoke(w.till)) then return end elseif w.whil then if R.truth(cil.invoke(w.whil)) then return end elseif w.at then if gt < w.at then return end elseif w.rat then if mh.now() < w.rat then return end elseif w.co then if not w.co.done then return end elseif w.op then if not R.truth(inst(w.op, { t = OBJ, name = w.m, sig = { p = {}, this = true, ret = OBJ } })) == w.want then return end end; co.wait = nil end
  for _ = 1, 64 do local s = co.stack[#co.stack]; if not s then co.done = true; return true end; local ok, v = s()
    if not ok then co.stack[#co.stack] = nil; if #co.stack == 0 then co.done = true; return true end
    else if v == nil then return end; if type(v) == "table" and getmetatable(v) == WT then if v.stack then co.wait = { co = v } else local y = v.w; co.wait = y.game and { at = gt + y.game } or y.real and { rat = mh.now() + y.real } or (y.till or y.whil) and y or nil end; return
      elseif type(v) == "userdata" then local m = methods(il.klass(v)); if pick(il.klass(v), "get_isDone", {}, false) then co.wait = { op = v, m = "get_isDone", want = true }; return elseif pick(il.klass(v), "get_keepWaiting", {}, false) then co.wait = { op = v, m = "get_keepWaiting", want = false }; return elseif m.MoveNext then co.stack[#co.stack + 1] = X.step(v) else return end
      elseif type(v) == "table" and getmetatable(v).cls and getmetatable(v).cls.vt["MoveNext()"] then co.stack[#co.stack + 1] = cil.step(v) else return end end end
end
local function cos(list) local n = #list; for i = 1, n do local co = list[i]; if co and not co.stop and not co.done then co.busy = true; local _, bad = enter(co.mod, corun, co); co.busy = nil; if bad then co.done = true end end end; for i = #list, 1, -1 do if list[i].done or list[i].stop then table.remove(list, i) end end end
U.costart, U.loose = costart, {}
local function byname(o, r, n) local f = r.c.vt[n .. "()"]; if not f then for k, m in pairs(r.c.m) do if type(k) == "string" and k:match("^" .. n .. "%(") then f = m.call end end end; if not f then throw("System.ArgumentException", "no method called " .. tostring(n)) end; return f end
function MB.StartCoroutine(r, o, x, e, a) if type(e) == "string" then local n = e; e = byname(o, r, e)(o, a); local co = costart(r.co, e, r.mod, n); return co end; local co = costart(r.co, e, r.mod); if #r.co <= 256 then local _, bad = enter(r.mod, corun, co); if bad then co.done = true end end; return co end
function MB.StopCoroutine(r, o, x, e) for _, l in ipairs { r.co, U.loose } do for _, c in ipairs(l) do if c == e or c.e == e or c.name == e and e ~= nil then c.stop = true end end end end
function MB.StopAllCoroutines(r) for _, c in ipairs(r.co) do c.stop = true end end
function MB.Invoke(r, o, x, n, t) r.inv[#r.inv + 1] = { f = byname(o, r, n), n = n, at = gt + t } end; function MB.InvokeRepeating(r, o, x, n, t, e) r.inv[#r.inv + 1] = { f = byname(o, r, n), n = n, at = gt + t, ev = e } end
function MB.CancelInvoke(r, o, x, n) for i = #r.inv, 1, -1 do if n == nil or r.inv[i].n == n then table.remove(r.inv, i) end end end; function MB.IsInvoking(r, o, x, n) for _, v in ipairs(r.inv) do if n == nil or v.n == n then return true end end; return false end
function MB.get_enabled(r) return r.on end; function MB.set_enabled(r, o, x, v) v = R.truth(v); if v ~= r.on then r.on = v; life(r, v and "OnEnable" or "OnDisable") end end; function MB.get_isActiveAndEnabled(r) return r.on end
function MB.get_gameObject(r) return r.go end; function MB.get_transform(r) return r.tr end; function MB.ToString(r) return r.c.name end; function MB.GetInstanceID(r) return il.id(r.tr) & 0x7FFFFFFF end; function MB.get_destroyCancellationToken() return nil end; MB[".ctor"] = function() end
function MB.get_useGUILayout() return true end; function MB.set_useGUILayout() end; function MB.get_Pointer(r) return il.id(r.tr) end
function U.oncomp(o, x, ...)
  local r = rawget(o, "$"); local f = MB[x.name]; if f and r then return f(r, o, x, ...) end; if x.name == ".ctor" then return end; if not r then local c = getmetatable(o).cls; throw("System.InvalidOperationException", c.name .. " isn't attached to anything in the game") end
  if r.dead then throw("System.NullReferenceException", r.c.name .. " was destroyed") end; if x.ma then return inst(r.go, x, ...) end; return perform(il.klass(r.tr), x, false)(r.tr, ...)
end
local function isours(o) return type(o) == "table" and rawget(o, "$") ~= nil end
S[UE .. "Object"] = {
  op_Implicit = function(x, o) if o == nil then return false end; if isours(o) then return alive(o) and alive(o["$"].go) end; return U.pass end,
  op_Equality = function(x, a, b) if a == nil and b == nil then return true end; if isours(a) or isours(b) then if a == nil then return not alive(b) elseif b == nil then return not alive(a) end; return a == b end; return U.pass end,
  op_Inequality = function(x, a, b) if a == nil and b == nil then return false end; if isours(a) or isours(b) then if a == nil then return alive(b) elseif b == nil then return alive(a) end; return a ~= b end; return U.pass end,
  Destroy = function(x, o, t) if o == nil then return end; if isours(o) then if t and t > 0 then o["$"].die = gt + t else kill(o["$"]) end; return end; return U.pass end, DontDestroyOnLoad = function(x, o) if isours(o) then gcall(UE .. "Object", "DontDestroyOnLoad", nil, o["$"].go); return end; return U.pass end }
S[UE .. "Object"].DestroyImmediate = S[UE .. "Object"].Destroy
local log = function(p) return function(x, o) mh.log(p .. cil.tostr(o)) end end; S[UE .. "Debug"] = { Log = log "", LogWarning = log "warning: ", LogError = log "error: ", LogException = function(x, e) mh.log("error: " .. cil.errtext(e)) end, LogFormat = function(x, f, a) mh.log(cil.format(f, a)) end }; S[UE .. "MonoBehaviour"] = { print = log "" }

-- keys: every key a mod asks about becomes a button on the controller --------------------------------------------------------------
local KC = { [8] = "BACKSPACE", [9] = "TAB", [12] = "CLEAR", [13] = "RETURN", [19] = "PAUSE", [27] = "ESCAPE", [32] = "SPACE", [39] = "OEM_SEVEN", [44] = "OEM_COMMA", [45] = "OEM_MINUS", [46] = "OEM_PERIOD", [47] = "OEM_TWO", [59] = "OEM_ONE", [61] = "OEM_PLUS", [91] = "OEM_FOUR", [92] = "OEM_FIVE", [93] = "OEM_SIX", [96] = "OEM_THREE", [127] = "DEL", [266] = "DECIMAL", [267] = "DIVIDE", [268] = "MULTIPLY", [269] = "SUBTRACT", [270] = "ADD", [271] = "RETURN", [273] = "UP_ARROW", [274] = "DOWN_ARROW", [275] = "RIGHT_ARROW", [276] = "LEFT_ARROW", [277] = "INS", [278] = "HOME", [279] = "END", [280] = "PAGE_UP", [281] = "PAGE_DOWN", [300] = "NUM_LOCK", [301] = "CAPS_LOCK", [302] = "SCROLL_LOCK", [303] = "SHIFT", [304] = "SHIFT", [305] = "CONTROL", [306] = "CONTROL", [307] = "ALT", [308] = "ALT", [313] = "ALT", [323] = "LEFT_MOUSE_BUTTON", [324] = "RIGHT_MOUSE_BUTTON", [325] = "MIDDLE_MOUSE_BUTTON" }
for i, n in ipairs { "ZERO", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE" } do KC[47 + i] = n; KC[255 + i] = "NUM_" .. n end; for i = 0, 25 do KC[97 + i] = string.char(65 + i) end; for i = 1, 15 do KC[281 + i] = "F" .. i end
U.KC = KC
local function key(id) return reg["mh.key"](U.cur and U.cur.name or "?", id) end; U.key = key
local function kcode(v) if type(v) == "string" then local n = v:upper():gsub("^LEFT (%a+)$", "%1"):gsub("^RIGHT (%a+)$", "%1"):gsub(" ", "_"); n = ({ CTRL = "CONTROL", UP = "UP_ARROW", DOWN = "DOWN_ARROW", LEFT = "LEFT_ARROW", RIGHT = "RIGHT_ARROW", ENTER = "RETURN", DELETE = "DEL", INSERT = "INS" })[n] or n; for i, d in ipairs { "ZERO", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE" } do if n == tostring(i - 1) then n = d end end; return n end; if v >= 330 then return nil end; return KC[v] or v ~= 0 and "KEY_" .. v or nil end
U.kcode = kcode
local function kq(w) return function(x, v) local id = kcode(v); if not id then if type(v) == "number" and v >= 330 then return U.pass end; return false end; return (select(w, key(id))) end end
S[UE .. "Input"] = { GetKeyDown = kq(1), GetKey = kq(2), GetKeyUp = kq(3), get_inputString = function() return "" end }
local KB = cls("madhouse.Keyboard", nil, "", {}); local CT = cls("madhouse.Key", nil, "", { get_wasPressedThisFrame = function(c) return (key(c.id)) end, get_isPressed = function(c) return (select(2, key(c.id))) end, get_wasReleasedThisFrame = function(c) return (select(3, key(c.id))) end, ReadValue = function(c) return select(2, key(c.id)) and 1.0 or 0.0 end, get_displayName = function(c) return c.id end })
local function ctl(id) return setmetatable({ id = id }, CT.mt) end; local kbd = setmetatable({}, KB.mt); local function kid(n) n = n:gsub("^digit", ""):gsub("^left(%u)", function(a) return a end):gsub("^right(%u)", function(a) return a end); local u = n:upper(); u = ({ CTRL = "CONTROL", SHIFT = "SHIFT", ALT = "ALT", ENTER = "RETURN", DELETE = "DEL", INSERT = "INS", PAGEUP = "PAGE_UP", PAGEDOWN = "PAGE_DOWN", UPARROW = "UP_ARROW", DOWNARROW = "DOWN_ARROW", ARROW = "LEFT_ARROW", BACKQUOTE = "OEM_THREE", MINUS = "OEM_MINUS", EQUALS = "OEM_PLUS", COMMA = "OEM_COMMA", PERIOD = "OEM_PERIOD", SLASH = "OEM_TWO", SEMICOLON = "OEM_ONE", NUMPADENTER = "RETURN", NUMPADPLUS = "ADD", NUMPADMINUS = "SUBTRACT", NUMPADMULTIPLY = "MULTIPLY", NUMPADDIVIDE = "DIVIDE" })[u] or u; for i, d in ipairs { "ZERO", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE" } do if u == tostring(i - 1) then u = d elseif u == "NUMPAD" .. (i - 1) then u = "NUM_" .. d end end; return u end
setmetatable(KB.m, { __index = function(t, n) local k = n:match("^get_(%w+)Key$"); if k then if k == "leftArrow" then k = "LEFT_ARROW" elseif k == "rightArrow" then k = "RIGHT_ARROW" else k = kid(k) end; local f = function() return ctl(k) end; t[n] = f; return f end end })
KB.m.get_Item = function(_, v) if type(v) == "number" then v = X.enumname(mk(UE .. "InputSystem.Key", true), v) or "?" end; local n = ({ LeftArrow = "LEFT_ARROW", RightArrow = "RIGHT_ARROW" })[v] or kid(v:sub(1, 1):lower() .. v:sub(2)); return ctl(n) end
S[UE .. "InputSystem.Keyboard"] = { get_current = function() return kbd end }

-- menus that mods draw with OnGUI: collected as a list and shown as one the d-pad can walk ----------------------------------------------
local G = { items = {}, sel = 1, shown = nil }; U.gui = G
local ANY = { b = { name = "gui", isa = {}, m = setmetatable({}, { __index = function(_, n) return function(o, ...) if n:find("^get_") then return rawget(o, n:sub(5)) end; if n:find("^set_") then rawset(o, n:sub(5), (...)) end; return nil end end }) }, name = "gui", isa = {} }; ANY.b.mt = ANY; local function any(t) return setmetatable(t or {}, ANY) end
for _, n in ipairs { "GUIStyle", "GUILayoutOption", "GUISkin", "GUIStyleState" } do ctorfix[UE .. n] = function() return any() end end; ctorfix[UE .. "GUIContent"] = function(x, s) return any { text = type(s) == "string" and s or "" } end
local function txt(...) for i = 1, select("#", ...) do local v = (select(i, ...)); if type(v) == "string" then return v elseif type(v) == "table" and getmetatable(v) == ANY and rawget(v, "text") then return v.text end end; return "" end
local function item(kind, s, v) local n = #G.items + 1; G.items[n] = { kind = kind, s = s, v = v }; if kind ~= "label" then G.nsel = (G.nsel or 0) + 1; G.items[n].i = G.nsel; return G.nsel == G.sel end; return false end
local function nums(...) local r = {}; for i = 1, select("#", ...) do local v = (select(i, ...)); if type(v) == "number" then r[#r + 1] = v end end; return r end
local gui = { Label = function(x, ...) item("label", txt(...)) end, Button = function(x, ...) return item("button", txt(...)) and G.act == "press" end, RepeatButton = function(x, ...) return item("button", txt(...)) and G.act == "press" end,
  Toggle = function(x, ...) local v; for i = 1, select("#", ...) do if x.sig.p[i].n == "System.Boolean" then v = R.truth((select(i, ...))); break end end; local s = item("toggle", txt(...), v); if s and G.act == "press" then return not v end; return v end,
  HorizontalSlider = function(x, ...) local n = nums(...); local v, a, b = n[1] or 0, n[2] or 0, n[3] or 1; local s = item("slider", "", v); if s and (G.act == "left" or G.act == "right") then v = v + (b - a) / 20 * (G.act == "left" and -1 or 1); v = math.max(math.min(a, b), math.min(math.max(a, b), v)) end; return v end,
  TextField = function(x, ...) local s = txt(...); item("label", s); return s end, Box = function(x, ...) local s = txt(...); if s ~= "" then item("label", s) end end,
  Window = function(x, ...) local d, rect, id; for i = 1, select("#", ...) do local v = (select(i, ...)); if type(v) == "table" and getmetatable(v) == cil.Dele then d = v elseif type(v) == "table" and getmetatable(v).ext and not rect then rect = v elseif type(v) == "number" and not id then id = v end end; local t = txt(...); if t ~= "" then item("label", "-- " .. t .. " --") end; if d then cil.invoke(d, id or 0) end; return rect end,
  Toolbar = function(x, v, ...) return v end, SelectionGrid = function(x, v, ...) return v end, BeginScrollView = function(x, ...) for i = 1, select("#", ...) do local v = (select(i, ...)); if type(v) == "table" and getmetatable(v).ext and getmetatable(v).name == UE .. "Vector2" then return v end end; return cil.zero(x.sig.ret) end,
  ["*"] = function(x) local r = x.sig.ret; if r.n == "System.Void" then return end; if r.vt then return cil.zero(r) end; if r.n == "System.String" then return "" end; return any() end }
gui.TextArea, gui.PasswordField, gui.VerticalSlider, gui.ModalWindow = gui.TextField, gui.TextField, gui.HorizontalSlider, gui.Window; gui.get_color = function(x) return cil.zero(x.sig.ret) end
for _, n in ipairs { "GUI", "GUILayout", "GUILayoutUtility", "GUIUtility" } do S[UE .. n] = gui end; S[UE .. "Event"] = { get_current = function() return any { type = 7, rawType = 7, keyCode = 0, button = 0 } end }
local function screen(text)                       -- the text itself is drawn by the game's own user interface parts
  if G.dead then return end
  local ok, e = pcall(function()
    if not G.go or not alive(G.go) then local TX = kls(UE .. "UI.Text") and UE .. "UI.Text" or kls("TMPro.TextMeshProUGUI") and "TMPro.TextMeshProUGUI"; if not TX or not kls(UE .. "Canvas") then error("this game has no text parts to draw with", 0) end
      local GO = UE .. "GameObject"; local function new(n) return X.new(mk(GO), n) end; local function add(go, c) return gcall(GO, "AddComponent", go, cil.typeobj(mk(c))) end
      G.go = new("MADHOUSE menu"); gcall(UE .. "Object", "DontDestroyOnLoad", nil, G.go); local cv = add(G.go, UE .. "Canvas"); gcall(UE .. "Canvas", "set_renderMode", cv, 0); gcall(UE .. "Canvas", "set_sortingOrder", cv, 32000)
      local tg = new("text"); gcall(UE .. "Transform", "SetParent", gcall(GO, "get_transform", tg), gcall(GO, "get_transform", G.go), false); G.tx = add(tg, TX); G.TX = TX
      if TX == UE .. "UI.Text" then local f; for _, n in ipairs { "LegacyRuntime.ttf", "Arial.ttf" } do if not f then local ok2, v = pcall(gcall, UE .. "Resources", "GetBuiltinResource", nil, cil.typeobj(mk(UE .. "Font")), n); if ok2 and alive(v) then f = v end end end; if not f then local all = gcall(UE .. "Resources", "FindObjectsOfTypeAll", nil, cil.typeobj(mk(UE .. "Font"))); if all and all.n > 0 then f = all[0] end end; if not f then error("no font", 0) end; gcall(TX, "set_font", G.tx, f); gcall(TX, "set_fontSize", G.tx, 26); gcall(TX, "set_supportRichText", G.tx, true); gcall(TX, "set_horizontalOverflow", G.tx, 1); gcall(TX, "set_verticalOverflow", G.tx, 1) else gcall(TX, "set_fontSize", G.tx, 26.0) end
      local rt = gcall(TX, "get_rectTransform", G.tx); local function v2(a, b) return X.new(mk(UE .. "Vector2", true), a, b) end; for _, p in ipairs { { "set_anchorMin", 0.05, 0.05 }, { "set_anchorMax", 0.6, 0.95 }, { "set_offsetMin", 0.0, 0.0 }, { "set_offsetMax", 0.0, 0.0 } } do gcall(UE .. "RectTransform", p[1], rt, v2(p[2], p[3])) end end
    if text ~= G.shown then G.shown = text; gcall(G.TX, "set_text", G.tx, text); gcall(UE .. "GameObject", "SetActive", G.go, text ~= "") end end)
  if not ok then G.dead = true; mh.log("a mod wants to draw a menu, but " .. cil.errtext(e)); if G.go then pcall(gcall, UE .. "GameObject", "SetActive", G.go, false) end end
end
local function drawgui()
  local any_; for _, r in ipairs(comps) do if r.c.vt["OnGUI()"] then any_ = true end end; for _, m in ipairs(U.mods) do if m.gui then any_ = true end end; if not any_ then return end
  G.items, G.nsel = {}, 0; for _, r in ipairs({ table.unpack(comps) }) do if r.on and not r.dead then life(r, "OnGUI") end end; for _, m in ipairs(U.mods) do if m.gui and not m.off then enter(m, m.gui) end end; G.act = nil
  if #G.items == 0 then reg["mh.menu"] = nil; if G.shown and G.shown ~= "" then screen("") end; return end
  local n = G.nsel; if G.sel > n then G.sel = math.max(n, 1) end
  reg["mh.menu"] = n > 0 and function(b) if b == "Up" then G.sel = (G.sel - 2) % n + 1 elseif b == "Down" then G.sel = G.sel % n + 1 elseif b == "Left" then G.act = "left" elseif b == "Right" then G.act = "right" elseif b == "Cross" then G.act = "press" end end or nil
  local l, at = {}, 1; for i, it in ipairs(G.items) do local s = it.kind == "toggle" and it.s .. (it.v and ": on" or ": off") or it.kind == "slider" and "< " .. string.format("%.2f", it.v) .. " >" or it.s; if it.i == G.sel then at = i; s = "<color=#b48cff>> " .. s .. "</color>" elseif it.i then s = "   " .. s end; l[i] = s end
  local a = math.max(1, math.min(at - 13, #l - 27)); local out = table.concat(l, "\n", a, math.min(#l, a + 27)); if n > 0 then out = out .. "\n<color=#999999>Finger on the touchpad: d-pad to move, Cross to choose</color>" end; screen(out)
end

-- every frame -----------------------------------------------------------------------------------------------------------------------------
local fixed, checked = 0.0, 0.0; U.onupdate = {}
function U.frame()
  local now = mh.now(); local ok, t = pcall(quick, UE .. "Time", "get_time"); if ok then gt = t else gt = now end; local ok2, dt = pcall(quick, UE .. "Time", "get_deltaTime"); if not ok2 then dt = 0.016 end
  if now > checked then checked = now + 0.5; for _, r in ipairs(comps) do if not r.dead and not alive(r.go) then kill(r) end end end
  for i = #comps, 1, -1 do local r = comps[i]; if r.die and gt >= r.die then kill(r) end; if r.dead then table.remove(comps, i) end end
  local l = { table.unpack(comps) }; for _, r in ipairs(l) do if r.on and not r.started and not r.dead then r.started = true; local f = r.c.vt["Start()"]; if f then local e = enter(r.mod, f, r.o); if type(e) == "table" and getmetatable(e).cls then costart(r.co, e, r.mod) end end end end
  fixed = math.min(fixed + dt, 0.1); while fixed >= 0.02 do fixed = fixed - 0.02; for _, r in ipairs(l) do if r.on and not r.dead then life(r, "FixedUpdate") end end; for _, m in ipairs(U.mods) do if m.fixed and not m.off then enter(m, m.fixed) end end end
  for _, r in ipairs(l) do if r.on and not r.dead then life(r, "Update") end end; for _, m in ipairs(U.mods) do if m.update and not m.off then enter(m, m.update, dt) end end
  for _, r in ipairs(l) do if not r.dead then if #r.inv > 0 then for _, v in ipairs({ table.unpack(r.inv) }) do if gt >= v.at then if v.ev and v.ev > 0 then v.at = gt + v.ev else for i, z in ipairs(r.inv) do if z == v then table.remove(r.inv, i); break end end end; enter(r.mod, v.f, r.o) end end end; if #r.co > 0 then cos(r.co) end end end; if #U.loose > 0 then cos(U.loose) end
  for _, r in ipairs(l) do if r.on and not r.dead then life(r, "LateUpdate") end end; for _, m in ipairs(U.mods) do if m.late and not m.off then enter(m, m.late) end end
  drawgui(); if U.scenes then U.scenes() end
end
local begun; reg["mh.each"] = function() if not begun then begun = true; guarded(U.start) else guarded(U.frame) end end
