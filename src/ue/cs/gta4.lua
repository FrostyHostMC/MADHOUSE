-- MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE.
-- Script mods for GTA IV on PS5: .NET scripts written for ScriptHookDotNet, and Lua scripts. Each script gets a thread of its own that can
-- Wait(), and calls the game's functions by name, just like on PC. gta4.inc does the calling.
local reg = ...; local cil, gta, mh, guarded = reg["mh.cil"], reg.gta, reg["mh.host"], reg["mh.guarded"]
local B, mk, throw, R = cil.B, cil.mk, cil.throw, cil.R
local call, has = gta.call, gta.has
local Mods, threads, cur = {}, {}, nil
local yield = coroutine.yield

-- the game's functions, by the names PC scripts use. SIGS: NAME=returns+values ...; capital letters are written back by the game ------------
local SIG, PAS = {}, {}
local function pascal(n) return (n:gsub("_?([^_]+)", function(w) return w:sub(1, 1) .. w:sub(2):lower() end)) end
local function addsigs(t) for n, s in t:gmatch("([%w_]+)=([^\n]*)") do local l = {}; for x in s:gmatch("%S+") do l[#l + 1] = x end; SIG[n] = l; PAS[pascal(n)] = n end end
local function natname(n) local x = PAS[n]; if x then return x end; if SIG[n] then return n end
  local s = n:gsub("(%l)(%u)", "%1_%2"):gsub("(%u)(%u%l)", "%1_%2"):gsub("(%a)(%d)", "%1_%2"):upper(); if has(s) then PAS[n] = s; return s end
  s = n:gsub("(%l)(%u)", "%1_%2"):gsub("(%u)(%u%l)", "%1_%2"):upper(); if has(s) then PAS[n] = s; return s end; if n:upper() == n and has(n) then return n end end

-- .NET scripts ------------------------------------------------------------------------------------------------------------------------------------
local KIND = { ["System.Int32"] = "i", ["System.Single"] = "f", ["System.Boolean"] = "b", ["System.String"] = "s" }
local CAP = { i = "I", f = "F", b = "B", s = "S" }
local OTHER = {}                                  -- names ScriptHook spells its own way
local function bindnative(x)
  local n = OTHER[x.name] or natname(x.name); if not n then return function() throw("System.MissingMethodException", "this version of the game has no " .. x.name) end end
  local h = gta.hash(n); local r = KIND[x.sig.ret.n] or "v"; local k, outs = {}, {}
  for i, t in ipairs(x.sig.p) do if t.k == "ref" then local c = CAP[KIND[t.el.n]] or t.el.n == "GTA.Vector3" and "V" or "I"; k[i] = c; outs[#outs + 1] = { i, c == "V" } else k[i] = KIND[t.n] or "i" end end
  k = table.concat(k); local np = #k; if #outs == 0 then return function(...) return (call(h, r, k, ...)) end end
  return function(...) local a = { ... }; local v = { ... }; for _, o in ipairs(outs) do if o[2] then v[o[1]] = 0 else local z = a[o[1]].v; v[o[1]] = z end end
    local g = table.pack(call(h, r, k, table.unpack(v, 1, np))); local at = r == "v" and 1 or 2
    for _, o in ipairs(outs) do if o[2] then local s = a[o[1]]; s = s.v or s; s.X, s.Y, s.Z = g[at], g[at + 1], g[at + 2]; at = at + 3 else local z = g[at]; if z == true then z = 1 elseif z == false then z = 0 end; a[o[1]].v = z; at = at + 1 end end
    if r ~= "v" then return g[1] end end
end
B["Scripting"] = { m = {}, isa = {}, name = "Scripting", g = setmetatable({}, { __index = function(_, k) if k:find("/", 1, true) then return nil end; return function(x, ...) local f = x.gf; if not f then f = bindnative(x); x.gf = f end; return f(...) end end }) }

local VK = {}                                     -- a Windows key number -> the name MADHOUSE shows for it
local names = reg["mh.keyname"]; for v, n in pairs(names) do VK[v] = n end
for v, n in pairs { [16] = "SHIFT", [17] = "CONTROL", [18] = "ALT", [160] = "SHIFT", [161] = "SHIFT", [162] = "CONTROL", [163] = "CONTROL", [164] = "ALT", [165] = "ALT" } do VK[v] = n end
local MOUSE = { [1] = 2048, [2] = 1024 }          -- the mouse buttons shoot and aim, so they are R2 and L2
local function kid(v) local k, m = v & 0xFFFF, v >> 16 & 7; local n = VK[k]; if not n then return nil end; if m == 0 then return n end; local l = {}; if m & 4 ~= 0 then l[#l + 1] = "ALT" end; if m & 2 ~= 0 then l[#l + 1] = "CONTROL" end; if m & 1 ~= 0 then l[#l + 1] = "SHIFT" end; l[#l + 1] = n; return table.concat(l, "+") end
local function key(mod, v) if MOUSE[v] then local b = mh.pad() or 0; return false, b & MOUSE[v] ~= 0, false end; local id = kid(v); if not id then return false, false, false end; return reg["mh.key"](mod.name, id) end
local function watch(mod, v) if v & 0xFFFF == 0 or MOUSE[v] or not kid(v) then return end; if not mod.keys[v] then mod.keys[v] = true; key(mod, v) end end
local function mine(t) return t and t.mod or { name = "?", keys = {} } end

local H = { Home = function() return cur and cur.mod.home or "Mods/" end, Addr = function(x, w, h) return gta.addr(w, h) end, Log = function(x, s) mh.log(mine(cur).name .. ": " .. tostring(s or "")) end, File = function() return cur and cur.file or "script" end, Key = function(x, v) return (select(2, key(mine(cur), v))) end,
  Watch = function(x, v) watch(mine(cur), v) end, Got = function(x, v) watch(mine(cur), v); return v end, Wait = function(x, ms) yield(mh.now() + ms / 1000) end, Stop = function() if cur then cur.stop = true end; if coroutine.isyieldable() then yield(math.huge) end end,
  Pool = function(x, n) local l = gta.list(n); local a = cil.newarr(mk("System.Int32"), #l); for i, v in ipairs(l) do a[i - 1] = v end; return a end,
  Engine = function(x, h) local ok, v = pcall(call, "IS_CAR_ENGINE_RUNNING", "b", "i", h); if ok then return v end; return call("GET_CAR_SPEED", "v", "iF", h, 0.0) > 0.5 end,
  Read = function(x, f) return mh.get(f) end, Write = function(x, f, s) return mh.put(f, s or "") and true or false end }
function H.Native(x, n, a, r)
  local k, v = {}, {}; for i = 0, a.n - 1 do local p = a[i]; if p == nil then k[i + 1] = "i"; v[i + 1] = 0 else local t = p.t; local c = t == 1 and "f" or t == 2 and "s" or t == 3 and "v" or "i"; if t == 3 then k[i + 1] = "V"; v[i + 1] = 0 elseif p.ptr ~= 0 and p.ptr then k[i + 1] = CAP[c]; v[i + 1] = t == 1 and p.f or p.i else k[i + 1] = c; v[i + 1] = t == 1 and p.f or t == 2 and p.s or p.i end end end
  local rk = r == nil and "v" or r.t == 1 and "f" or r.t == 2 and "s" or r.t == 3 and "V" or "i"; local g = table.pack(call(n, rk, table.concat(k), table.unpack(v, 1, a.n))); local at = 1
  if rk == "f" then r.f = g[1]; at = 2 elseif rk == "s" then r.s = g[1]; at = 2 elseif rk == "V" then r.f, r.g, r.h = g[1], g[2], g[3]; at = 4 elseif rk == "i" then r.i = g[1]; at = 2 end
  for i, c in ipairs(k) do local p = a[i - 1]; if c == "I" then p.i = g[at]; at = at + 1 elseif c == "F" then p.f = g[at]; at = at + 1 elseif c == "S" then p.s = g[at]; at = at + 1 elseif c == "V" then p.f, p.g, p.h = g[at], g[at + 1], g[at + 2]; at = at + 3 end end
end
B["Host"] = { m = {}, isa = {}, name = "Host", g = H }
cil.X = { zero = function() end, isstruct = function() return false end, isinst = function() return false end, call = function(o, x) throw("System.MissingMethodException", x.pn .. "." .. x.name .. " isn't available here") end, bind = function(x) return function() throw("System.NotSupportedException", x.t.n .. "." .. x.name .. " isn't available here") end end }

local TE = "System.Text.Encoding"; local enc; enc = cil.cls(TE, nil, "", { GetString = function(e, a, i, n) i = i or 0; local t = {}; for z = i, i + (n or a.n - i) - 1 do t[#t + 1] = string.char(a[z] & 255) end; return table.concat(t) end, GetBytes = function(e, s) local a = cil.newarr(mk("System.Byte"), #s); for i = 1, #s do a[i - 1] = s:byte(i) end; return a end })
for _, n in ipairs { "ASCII", "Default", "UTF8", "Unicode", "UTF7", "UTF32", "BigEndianUnicode" } do enc.m["get_" .. n] = function() return setmetatable({}, enc.mt) end end; enc.m.GetEncoding = enc.m.get_UTF8

-- threads ---------------------------------------------------------------------------------------------------------------------------------------------
local function spawn(mod, title, file, f) local t = { mod = mod, title = title, file = file, at = 0, bad = 0 }; t.co = coroutine.create(function() return f(t) end); threads[#threads + 1] = t; return t end
local function err(t, e) t.bad = t.bad + 1; if t.bad <= 5 then mh.log(t.title .. ": " .. (type(e) == "table" and cil.errtext(e) or tostring(e))) end; if t.bad == 40 then t.stop = true; mh.log(t.title .. " kept failing, so it was stopped"); mh.notify("MADHOUSE: " .. t.title .. " stopped working. Save a report to see why.") end end
local function step(t) cur = t; local r = table.pack(coroutine.resume(t.co)); cur = nil
  if not r[1] then t.dead = true; err(t, type(r[2]) == "table" and r[2] or debug.traceback(t.co, tostring(r[2]))) elseif coroutine.status(t.co) == "dead" then t.dead = true else t.at = r[2] or 0 end end

local SC, api
local function based(c, n) while c do if c.name == n then return true end; c = c.base end; return false end
-- the keys a script compares against are written in its code; finding them lets MADHOUSE list them before they are ever pressed
local function scankeys(A, mod)
  for i, t in ipairs(A.tdefs) do if i > 1 and not t.n:find("`", 1, true) then local c = cil.class(t); for _, m in ipairs(c and c.own or {}) do local hit; for _, p in ipairs(m.sig.p) do if p.n == "GTA.KeyEventArgs" then hit = true end end
    if hit and m.call then local ok, I = pcall(cil.decode, A, m); if ok then for j, x in ipairs(I) do if x.op == "ldc" and type(x.v) == "number" and x.v > 4 and x.v < 255 then local n = I[j + 1]; local o = n and n.op or ""
          if o:find("^b[enlg]") or o == "ceq" then watch(mod, x.v) elseif o == "sub" and I[j + 2] and I[j + 2].op == "switch" then local s = I[j + 2]; local d = I[j + 3] and (I[j + 3].op == "br" and I[j + 3].v or I[j + 3].at); for z, to in ipairs(s.v) do if to ~= d then watch(mod, x.v + z - 1) end end end end end end end end end end
end
local function netstart(mod, A, file)
  local n = 0
  for i, t in ipairs(A.tdefs) do if i > 1 then local ok, c = pcall(cil.class, t); if ok and c and c.flags & 0x80 == 0 and based(c, "GTA.Script") and c.m[".ctor/0"] then n = n + 1
      spawn(mod, t.n, file, function(th) cil.cinit(c); local o = cil.alloc(c); c.m[".ctor/0"].call(o); th.o = o; local go, dokey, draws, draw, each, kids = SC.m["Go/0"].call, SC.m["Key/2"].call, SC.m["Draws/0"].call, SC.m["Draw/0"].call, SC.m["Each/0"].call, SC.m["DrawKids/0"].call
        th.draw = function() if R.truth(draws(o)) then draw(o) end; kids(o); each(o) end; mh.log(t.n .. " is running"); mod.ran = true; yield(0)
        while not th.stop do while th.q and th.q[1] do local e = table.remove(th.q, 1); if mh.now() - e[3] < 1 then dokey(o, e[1], e[2]) end end
          local ok2, e = pcall(go, o); if not ok2 then err(th, e) elseif not R.truth(e) then return end; yield(0) end end) end end end
  if n == 0 then mh.log(mod.name .. ": " .. A.name .. " has no scripts in it") else pcall(scankeys, A, mod) end; return n
end
local function loadnet(data, name)
  if not api then local d = mh.get("files/gta4.dll"); if not d then return nil, "MADHOUSE's .NET part is missing; press Play from MADHOUSE once" end; api = cil.load(d, "ScriptHookDotNet"); cil.defs["Scripting"], cil.defs["Host"] = nil, nil; SC = cil.class(mk("GTA.Script")) end
  return cil.load(data, name) end

-- Lua scripts ----------------------------------------------------------------------------------------------------------------------------------------------
local LUA = {}                                    -- a native as a Lua function: values in, the game's answers out
local function luanative(n)
  local f = LUA[n]; if f then return f end; local h, sigs = gta.hash(n), SIG[n]
  f = function(...)
    local a, na = { ... }, select("#", ...); local s
    if sigs then for _, x in ipairs(sigs) do local ins = #x:sub(2):gsub("%u", ""); if #x - 1 == na or ins == na then s = x; if #x - 1 ~= na and ins ~= #x - 1 then local b, z = {}, 0; for i = 2, #x do if x:sub(i, i):find("%l") then z = z + 1; b[i - 1] = a[z] end end; a, na = b, #x - 1 end; break end end end
    if not s then s = "i"; for i = 1, na do local v = a[i]; s = s .. (math.type(v) == "float" and "f" or type(v) == "string" and "s" or type(v) == "boolean" and "b" or "i") end end
    -- what a list can't say for sure, the script's own value does: text is text, and 0.5 was never a whole number
    if s:find("i", 2, true) then local part = false; for i = 1, na do if s:byte(i + 1) == 105 and math.type(a[i]) == "float" and a[i] % 1 ~= 0 then part = true end end
      s = s:sub(1, 1) .. s:sub(2):gsub("()i", function(at) local v = a[at]; if type(v) == "string" then return "s" elseif part and math.type(v) == "float" then return "f" end end) end
    for i = 1, na do local k = s:sub(i + 1, i + 1); local v = a[i]; if type(v) == "boolean" and k ~= "b" and k ~= "B" then a[i] = v and 1 or 0 elseif k == "i" and math.type(v) == "float" then a[i] = math.floor(v) elseif type(v) == "table" then a[i] = v.a or v[1] or 0 end end
    return call(h, s:sub(1, 1), s:sub(2), table.unpack(a, 1, na)) end
  LUA[n] = f; return f
end
local function screen() return 1280, 720 end
local function rgba(c) return c >> 16 & 255, c >> 8 & 255, c & 255, c >> 24 & 255 end
local function ntext(x, y, s, c, size) local w, h = screen(); size = size and size > 0 and size or 16; local r, g, b, a = rgba(c or 0xFFFFFFFF); local k = size / h
  call("SET_TEXT_FONT", "v", "i", 0); call("SET_TEXT_SCALE", "v", "ff", k * 9, k * 14); call("SET_TEXT_COLOUR", "v", "iiii", r, g, b, a); call("SET_TEXT_PROPORTIONAL", "v", "b", true); call("SET_TEXT_EDGE", "v", "biiii", false, 0, 0, 0, 0); call("SET_TEXT_DROPSHADOW", "v", "biiii", true, 0, 0, 0, a); call("SET_TEXT_WRAP", "v", "ff", 0.0, 1.0)
  call("DISPLAY_TEXT_WITH_LITERAL_STRING", "v", "ffss", x / w, y / h, "STRING", tostring(s)) end
local XB = { [1] = 1, [2] = 2, [4] = 4, [8] = 8, [0x10] = 16384, [0x20] = 32768, [0x40] = 4096, [0x80] = 8192, [0x100] = 256, [0x200] = 512, [0x1000] = 16, [0x2000] = 32, [0x4000] = 64, [0x8000] = 128 }
local function luaenv(mod, dir)
  local E = {}; E._G = E; local nothing = function() end; local no = function() return false end
  local function make(f, ...) local a = table.pack(...); local t = spawn(mod, mod.title or mod.name, dir, function() return f(table.unpack(a, 1, a.n)) end); mod.id = (mod.id or 0) + 1; mod.th = mod.th or {}; mod.th[mod.id] = t; return mod.id end
  local function wait(ms) ms = tonumber(ms) or 0; yield(ms <= 0 and 0 or mh.now() + ms / 1000) end
  local function say(...) local t = table.pack(...); for i = 1, t.n do t[i] = tostring(t[i]) end; mh.log(mod.name .. ": " .. table.concat(t, "\t", 1, t.n)) end
  E.print = say; E.MOD_DIR, E.SCRIPT_NAME = dir:gsub("/$", ""), mod.name
  E.Thread = { Create = make, Wait = wait, Stop = function(id) local t = mod.th and mod.th[id]; if t and not t.dead then t.dead = true; return true end; return false end, Count = function() local n = 0; for _, t in pairs(mod.th or {}) do if not t.dead then n = n + 1 end end; return n end }
  E.Citizen = { CreateThread = make, Wait = wait, Trace = say }; E.CreateThread = make; E.Wait = wait
  E.Console = { Print = say, MsgBox = say }; E.Log = { Print = say, Write = say }
  E.Color = { RGB = function(r, g, b) return 0xFF000000 | (r // 1 & 255) << 16 | (g // 1 & 255) << 8 | (b // 1 & 255) end, RGBA = function(r, g, b, o) return ((o or 100) * 255 // 100 & 255) << 24 | (r // 1 & 255) << 16 | (g // 1 & 255) << 8 | (b // 1 & 255) end }
  local nope = function() return nil end
  E.Draw = { ScreenSize = screen, Text = ntext, TextSize = function(s, size) size = size and size > 0 and size or 16; return #tostring(s) * size * 0.46, size * 1.1 end, LoadFont = no, Rect = function(x, y, w, h, c) local W, HH = screen(); local r, g, b, a = rgba(c or 0xFF000000); call("DRAW_RECT", "v", "ffffiiii", (x + w / 2) / W, (y + h / 2) / HH, w / W, h / HH, r, g, b, a) end, Image = nothing, ImageSize = nope, LoadImage = no, UnloadImage = nothing, ImageButton = function() return false, false end, IsHovered = no, Clicked = no }
  E.Input = { IsKeyDown = function(v) watch(mod, v); return (select(2, key(mod, v))) or false end, MousePos = function() return 640, 360 end, IsMouseDown = function(b) return (select(2, key(mod, b == 2 and 2 or 1))) end, MouseClicked = function() return false, 0, 0 end, MouseWheel = function() return 0 end }
  E.Gamepad = { IsButtonDown = function(m) local b = mh.pad() or 0; for x, y in pairs(XB) do if m & x ~= 0 and b & y == 0 then return false end end; return m ~= 0 end }
  for _, n in ipairs { "SetMenuOpen", "SetMenuKeys", "SetToggleKeys", "SetMouseCapture", "SetMousePos" } do E.Input[n] = nothing end; for _, n in ipairs { "SetMenuButtons", "SetToggleButtons" } do E.Gamepad[n] = nothing end
  local function raw(v) if math.type(v) == "float" then return string.pack("<f", v) elseif type(v) == "boolean" then return string.pack("<i4", v and 1 or 0) elseif type(v) == "number" then return string.pack("<i4", v) end; return v end
  E.natives = setmetatable({}, { __index = function(t, k) local n = natname(k); local f = n and has(n) and luanative(n); t[k] = f or nil; return f or nil end })
  E.Native = { Call = function(n, ...) local f = E.natives[n]; if not f then return nil end; return raw((f(...))) end, CallOut = function(n, c, ...) local f = E.natives[n]; if not f then return nil end; local r = table.pack(f(...)); for i = 1, r.n do r[i] = raw(r[i]) end; return table.unpack(r, 1, r.n) end, Available = function(n) return has(n) end, Info = nope, Address = function(n) return has(n) and 1 or 0 end, Probe = function(n, ...) local f = E.natives[n]; if not f then return true, nil end; local ok, v = pcall(f, ...); return not ok, raw(v) end, Register = function() return nil, "not here" end }
  -- bodies: Cut(ped, bone) takes off everything past a bone, Only(ped, bone) leaves nothing but that. Both hold while the script calls
  -- Keep(ped, id) at least once a second; it says false once that body is gone. Bone(ped, bone) says where a bone is right now.
  E.Body = { Cut = function(p, b) return gta.cut(p, b, false) end, Only = function(p, b) return gta.cut(p, b, true) end, Keep = function(p, id) return gta.renew(p, id) end, Mend = function(id) gta.mend(id) end, Bone = function(p, b) return gta.bone(p, b) end }
  E.People, E.Cars, E.Things = function() return gta.list(0) end, function() return gta.list(1) end, function() return gta.list(2) end
  E.Script = { TimeMs = function() return mh.now() * 1000 end, DeclareModFile = no, IsTickFallback = no }
  E.Vehicle = setmetatable({}, { __index = function() return nope end }); E.Memory = E.Vehicle
  E.IsKeyPressed = E.Input.IsKeyDown; E.IsGameKeyboardKeyPressed = E.Input.IsKeyDown; E.IsKeyboardKeyPressed = E.Input.IsKeyDown
  local function edge(v) watch(mod, v); local q = cur and cur.q or {}; for i, e in ipairs(q) do if e[1] == v and e[2] == 1 then table.remove(q, i); return mh.now() - e[3] < 1 end end; return false end; E.IsGameKeyboardKeyJustPressed, E.IsKeyboardKeyJustPressed = edge, edge
  E.require = function(n) mod.got = mod.got or {}; if mod.got[n] ~= nil then return mod.got[n] end; local c, m = mh.loadfile(dir .. n:gsub("%.", "/") .. ".lua"); if not c then error("module '" .. n .. "' not found: " .. tostring(m), 2) end; debug.setupvalue(c, 1, E); local r = c(n); if r == nil then r = true end; mod.got[n] = r; return r end
  E.load = function(s, n, m, e) return load(s, n, m, e or E) end; E.loadfile = function(p, m, e) local c, x = mh.loadfile(p:find("^[Mm]ods/") and p or dir .. p); if c then debug.setupvalue(c, 1, e or E) end; return c, x end; E.dofile = function(p) local c, x = E.loadfile(p); if not c then error(x, 2) end; return c() end
  return setmetatable(E, { __index = function(t, k) local v = _G[k]; if v ~= nil then return v end; if type(k) ~= "string" then return nil end; local n = natname(k); if n and has(n) then v = luanative(n); rawset(t, k, v); return v end end })
end
local function luastart(mod, dir, files, title, body)
  local E = luaenv(mod, dir); mod.title = title or mod.name
  spawn(mod, mod.title, dir, function() for _, f in ipairs(files) do local c, m = mh.loadfile(dir .. f); if not c then error(f .. ": " .. tostring(m), 0) end; debug.setupvalue(c, 1, E); c() end; mod.ran = true; mh.log(mod.title .. " is running"); if body and rawget(E, "main") then E.main() elseif body and rawget(E, "tick") then while true do E.tick(); yield(0) end end end)
end
local function manifest(t)                        -- name 'x', autostart = true, client_scripts { ... }
  local m = {}; local E = setmetatable({}, { __newindex = function(_, k, v) m[k] = v end, __index = function(_, k) return function(v) m[k] = v end end }); local c, e = load(t, "=manifest", "t", E); if c then c, e = pcall(c) end; return m, not c and e or nil end

-- starting everything ---------------------------------------------------------------------------------------------------------------------------------------
local OURS = { "^scripthook", "^slimdx", "^dinput8", "^dsound", "^xlive", "^mscor", "^system%.", "^gtaiv%." }
local function ours(n) n = n:lower(); for _, p in ipairs(OURS) do if n:find(p) then return true end end end
local function walk(d, f, depth) local l = mh.list(d); table.sort(l, function(a, b) return a.name < b.name end); for _, e in ipairs(l) do if e.dir then if depth < 8 then walk(d .. e.name .. "/", f, depth + 1) end else f(d .. e.name, e.name, d) end end end
local function start()
  for _, d in ipairs(mh.list("Mods/")) do if d.dir then local mod = { name = d.name, home = "Mods/" .. d.name .. "/", keys = {} }; Mods[#Mods + 1] = mod; local nets, luas, man = {}, {}, {}
      walk(mod.home, function(p, n, dir) local l = n:lower(); if l == "manifest.lua" then man[#man + 1] = dir elseif (l:find("%.net%.dll$") or l:find("%.dll$") or l:find("%.net$")) and not ours(l) then nets[#nets + 1] = { p, n } elseif l:find("%.lua$") then luas[#luas + 1] = { p, n, dir } end end, 0)
      table.sort(nets, function(a, b) return (a[1]:lower():find("%.net%.dll$") and 1 or 0) < (b[1]:lower():find("%.net%.dll$") and 1 or 0) end)   -- libraries first, then the scripts that use them
      for _, x in ipairs(nets) do local ok, A, e = pcall(loadnet, mh.get(x[1]), x[2]); if ok and A then local ok2, e2 = pcall(netstart, mod, A, x[1]); if not ok2 then mh.log(mod.name .. ": " .. x[2] .. " can't start: " .. (type(e2) == "table" and cil.errtext(e2) or tostring(e2))) end
        else local why = ok and e or type(A) == "table" and cil.errtext(A) or A; mh.log(mod.name .. ": " .. x[2] .. (why == "native" and " is Windows machine code, which this version of the game can't run" or " can't be read: " .. tostring(why))) end end
      for _, dir in ipairs(man) do local m, e = manifest(mh.get(dir .. "manifest.lua") or ""); if e then mh.log(mod.name .. ": its manifest has a mistake: " .. tostring(e)) end; local f = m.client_scripts or m.client_script or m.main or "main.lua"; if type(f) == "string" then f = { f } end; luastart(mod, dir, f, m.name) end
      if #man == 0 then local top = {}; for _, x in ipairs(luas) do if x[2]:lower() == "main.lua" then top[#top + 1] = x[3] end end      -- next to a main.lua, the rest is its own business
        local function under(x) for _, d in ipairs(top) do if x[2]:lower() ~= "main.lua" and x[3]:sub(1, #d) == d then return true end end end
        for _, x in ipairs(luas) do local sub = x[3]:sub(#mod.home + 1):lower(); if x[2]:lower() == "main.lua" or not under(x) and ( #luas == 1 or not (sub:find("lib") or sub:find("module"))) then luastart(mod, x[3], { x[2] }, x[2]:lower() == "main.lua" and mod.name or x[2]:gsub("%.lua$", ""), true) end end end end end
end
-- plugins that are Windows code but whose job is done here: the plugin's name in the mod's folder starts ours
local STAND = { { "dismember", "Dismemberment" }, { "fusionfix", "FusionFix" } }
local function standins()
  for _, mod in ipairs(Mods) do if not mod.ran then walk(mod.home, function(p, n, dir) local l = n:lower(); if not l:find("%.asi$") then return end
    for _, x in ipairs(STAND) do local text = l:find(x[1], 1, true) and reg["stand." .. x[1]]; if text and not mod[x[1]] then mod[x[1]] = true; local E = luaenv(mod, dir); local set = {}
      for _, f in ipairs(mh.list(dir)) do if f.name:lower():find("%.ini$") then for k, v in (mh.get(dir .. f.name) or ""):gmatch("([%w_]+)[ \t]*=[ \t]*([^\r\n;]*)") do set[k] = v end end end; rawset(E, "SETTINGS", set)
      local need = E.require; rawset(E, "require", function(m) local c = reg["stand." .. x[1] .. "_" .. m]; if c then return assert(load(c, "=" .. m, "t", E))() end; return need(m) end)
      mod.title = x[2]; mod.ran = true; mh.log(x[2] .. ": MADHOUSE's own version is running"); spawn(mod, x[2], dir, function() assert(load(text, "=" .. x[2], "t", E))(); if rawget(E, "main") then return E.main() end; while rawget(E, "tick") do E.tick(); yield(0) end end) end end end, 0) end end
end
local begun, told, frames = false, false, 0
reg["mh.each"] = function()
  if not begun then begun = true; addsigs(reg["gta.sigs"]); for a, b in reg["gta.other"]:gmatch("(%w+)=([%w_]+)") do OTHER[a] = b end; guarded(start); guarded(standins); return end
  local now = mh.now(); frames = frames + 1
  for i = #threads, 1, -1 do if threads[i].dead or threads[i].stop then table.remove(threads, i) end end
  -- a press waits in line for each script, so one that is asleep in Wait() doesn't miss it
  for _, m in ipairs(Mods) do for v in pairs(m.keys) do local down, _, up = key(m, v); if down or up then for _, t in ipairs(threads) do if t.mod == m then t.q = t.q or {}; t.q[#t.q + 1] = { v, down and 1 or 0, now }; if #t.q > 16 then table.remove(t.q, 1) end end end end end end
  local l = { table.unpack(threads) }; for _, t in ipairs(l) do if not t.dead and not t.stop and now >= t.at then step(t) end; if t.draw and not t.dead then cur = t; local ok, e = pcall(t.draw); cur = nil; if not ok then err(t, e) end end end
  if not told and frames > 30 then told = true; local r = {}; for _, m in ipairs(Mods) do if m.ran then r[#r + 1] = m.title or m.name end end; if #r > 0 then mh.notify("MADHOUSE: " .. table.concat(r, ", ") .. " running. Buttons are listed in MADHOUSE.") end end
end
