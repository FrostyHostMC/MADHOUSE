-- The scripting surface UE4SS mods expect, on top of the engine's small core.
local reg = ...
local mh = __mh; __mh = nil
local unpack = table.unpack
reg["mh.host"] = mh
UE4SS = { GetVersion = function() return 3, 0, 1 end }
UnrealVersion = {
  GetMajor = function() return 5 end, GetMinor = function() return 4 end,
  IsEqual = function(a, b) return a == 5 and b == 4 end,
  IsAtLeast = function(a, b) return a < 5 or (a == 5 and b <= 4) end,
  IsAtMost = function(a, b) return a > 5 or (a == 5 and b >= 4) end,
  IsBelow = function(a, b) return a > 5 or (a == 5 and b > 4) end,
  IsAbove = function(a, b) return a < 5 or (a == 5 and b < 4) end }

-- text ------------------------------------------------------------------
local FS = {}; FS.__index = FS
FS.__tostring = function(s) return s.v end
FS.__len = function(s) return #s.v end
FS.__eq = function(a, b) return a.v == b.v end
FS.__concat = function(a, b) return tostring(a) .. tostring(b) end
function FS:ToString() return self.v end
function FS:Len() return #self.v end
function FS:IsEmpty() return self.v == "" end
function FS:type() return "FString" end
function FS:StartsWith(p) p = tostring(p); return self.v:lower():sub(1, #p) == p:lower() end
function FS:EndsWith(p) p = tostring(p); return p == "" or self.v:lower():sub(-#p) == p:lower() end
function FS:ToUpper() return FString(self.v:upper()) end; function FS:ToLower() return FString(self.v:lower()) end
function FS:Append(p) self.v = self.v .. tostring(p) end; function FS:Clear() self.v = "" end
function FS:Empty() self.v = "" end; function FS:Find(s) return (self.v:find(tostring(s), 1, true)) end
function FString(s) return setmetatable({ v = tostring(s) }, FS) end
reg["mh.fstring"] = FString; FAnsiString, FUtf8String = FString, FString
local rawtype = type
function print(...)
  local t = table.pack(...); for i = 1, t.n do t[i] = tostring(t[i]) end
  mh.log(table.concat(t, "\t", 1, t.n))
end

println = print
function LoadExport() return nil end      -- console programs don't export names

-- files: every path lands in this game's own folder ------------------------
local File = {}; File.__index = File; File.__name = "FILE*"
local function solid(f) if #f.out > 0 then f.d = f.d .. table.concat(f.out); f.out = {} end end
local function live(f) if type(f) ~= "table" or getmetatable(f) ~= File then error("file expected", 3) end; if f.shut then error("attempt to use a closed file", 3) end; return f end
function mh.open(p, m)
  m = m or "r"; if not m:match("^[rwa]%+?b?$") then error("invalid mode", 2) end
  local c, plus, d = m:sub(1, 1), m:find("+", 1, true), mh.get(p)
  if c == "r" and not d then return nil, p .. ": No such file or directory", 2 end
  if c == "w" then d = "" end; if c ~= "r" and not mh.put(p, d or "") then return nil, p .. ": can't be written", 5 end
  return setmetatable({ p = p, d = d or "", out = {}, at = 1, r = c == "r" or plus, w = c ~= "r" or plus, a = c == "a" }, File)
end
function File:flush() live(self); if self.dirty then solid(self); self.dirty = nil; if not mh.put(self.p, self.d) then return nil, self.p .. ": can't be written", 5 end end; return self end
function File:close() local ok, e, n = File.flush(self); self.shut = true; self.d = ""; if ok then return true end; return ok, e, n end
File.__gc = function(f) if not f.shut then File.close(f) end end; File.__close = File.__gc
File.__tostring = function(f) return f.shut and "file (closed)" or "file (" .. f.p .. ")" end
function File:setvbuf() live(self); return true end
function File:write(...)
  live(self); if not self.w then return nil, "Bad file descriptor", 9 end
  for i = 1, select("#", ...) do
    local s = select(i, ...); if type(s) == "number" then s = tostring(s) elseif type(s) ~= "string" then error("bad argument #" .. i .. " to 'write' (string expected, got " .. type(s) .. ")", 2) end
    if self.a then self.at = nil end
    if not self.at then self.out[#self.out + 1] = s
    else solid(self); if self.at > #self.d then self.d = self.d .. ("\0"):rep(self.at - 1 - #self.d); self.out[1] = s; self.at = nil else self.d = self.d:sub(1, self.at - 1) .. s .. self.d:sub(self.at + #s); self.at = self.at + #s end end
    self.dirty = true
  end
  return self
end
function File:seek(w, o)
  live(self); w = w or "cur"; o = o or 0; if w ~= "set" and w ~= "cur" and w ~= "end" then error("invalid option '" .. tostring(w) .. "'", 2) end
  solid(self); local b = w == "set" and 0 or w == "end" and #self.d or (self.at or #self.d + 1) - 1; if b + o < 0 then return nil, "Invalid argument", 22 end; self.at = b + o + 1; return b + o
end
local function one(f, k)
  local d, at = f.d, f.at
  if type(k) == "number" then if k == 0 then return at <= #d and "" or nil end; if at > #d then return nil end; f.at = at + k; if f.at > #d + 1 then f.at = #d + 1 end; return d:sub(at, at + k - 1) end
  k = tostring(k):gsub("^%*", ""):sub(1, 1)
  if k == "a" then f.at = math.max(at, #d + 1); return d:sub(at) end
  if k == "n" then local _, e, t = d:find("^%s*([+-]?%w[%w%.]*[eEpP][+-]%d+)", at); if not t then _, e, t = d:find("^%s*([+-]?[%w%.]+)", at) end; local n = t and tonumber(t); if n then f.at = e + 1 end; return n end
  if k ~= "l" and k ~= "L" then error("bad argument #1 to 'read' (invalid format)", 3) end
  if at > #d then return nil end; local e = d:find("\n", at, true); f.at = (e or #d) + 1; return d:sub(at, e and (k == "L" and e or e - 1) or #d)
end
function File:read(...)
  live(self); if not self.r then return nil, "Bad file descriptor", 9 end; solid(self); self.at = self.at or #self.d + 1
  local n = select("#", ...); if n == 0 then return one(self, "l") end; local t = {}
  for i = 1, n do t[i] = one(self, (select(i, ...))); if t[i] == nil then return table.unpack(t, 1, i) end end; return table.unpack(t, 1, n)
end
function File:lines(...) live(self); local k = table.pack(...); return function() if self.shut then error("file is already closed", 2) end; return self:read(table.unpack(k, 1, k.n)) end end
io.open = mh.open
local iotype = io.type; io.type = function(f) if rawtype(f) == "table" and getmetatable(f) == File then return f.shut and "closed file" or "file" end; return iotype(f) end
io.lines = function(p, ...) local f, e = mh.open(p, "r"); if not f then error(e, 2) end; local it = f:lines(...); return function() local r = table.pack(it()); if r[1] == nil then f:close() end; return table.unpack(r, 1, r.n) end end
io.popen = nil; io.tmpfile = nil
os.remove, os.rename = mh.remove, mh.rename
os.execute = function() return nil, "not available on this console", 1 end
os.getenv = function() return nil end
os.exit = function() error("a script tried to close the game", 2) end
os.clock = mh.now
package.loadlib = mh.u4lib; package.cpath = ""
loadfile = function(p, m, env)
  local f, e = mh.loadfile(p); if f and env then debug.setupvalue(f, 1, env) end; return f, e
end
dofile = function(p) local f, e = mh.loadfile(p); if not f then error(e, 2) end; return f() end
function IterateGameDirectories() return setmetatable({}, { __index = function() return nil end }) end

-- time and threads: everything runs at one safe moment of the frame ---------
local now, queue, timers, nexth = mh.now, {}, {}, 1
function ExecuteInGameThread(f) queue[#queue + 1] = f end
ExecuteAsync = ExecuteInGameThread
local function timer(ms, f, every)
  local h = nexth; nexth = h + 1
  timers[h] = { at = now() + ms / 1000, ms = ms / 1000, f = f, every = every }; return h
end
function ExecuteWithDelay(ms, f) return timer(ms, f) end
ExecuteInGameThreadWithDelay = function(a, b, c) if c then timers[a] = { at = now() + b / 1000, ms = b / 1000, f = c }; if a >= nexth then nexth = a + 1 end; return a end; return timer(a, b) end
RetriggerableExecuteInGameThreadWithDelay = ExecuteInGameThreadWithDelay
function LoopAsync(ms, f) return timer(ms, f, true) end
LoopInGameThreadWithDelay = LoopAsync
local frames = {}
function ExecuteInGameThreadAfterFrames(n, f) local h = nexth; nexth = h + 1; frames[h] = { n = n, f = f }; return h end
function LoopInGameThreadAfterFrames(n, f) local h = nexth; nexth = h + 1; frames[h] = { n = n, k = n, f = f }; return h end
function MakeActionHandle() local h = nexth; nexth = h + 1; return h end
function ClearAllDelayedActions() for h in pairs(timers) do timers[h] = nil end; for h in pairs(frames) do frames[h] = nil end end
function CancelDelayedAction(h) local had = timers[h] or frames[h]; timers[h] = nil; frames[h] = nil; return had ~= nil end
ClearDelayedAction = CancelDelayedAction
function IsValidDelayedActionHandle(h) return timers[h] ~= nil or frames[h] ~= nil end
IsDelayedActionActive = IsValidDelayedActionHandle
function IsInGameThread() return true end
EngineTickAvailable, ProcessEventAvailable = true, true
-- the console a PC player types in doesn't exist here; a mod that offers commands goes on without them
local cmds, told = {}, false
function RegisterConsoleCommandHandler(n, f) cmds[tostring(n):lower()] = f; if not told then told = true; mh.log("a mod has typed commands (" .. tostring(n) .. "). The PS5 has nowhere to type them") end end
RegisterConsoleCommandGlobalHandler = RegisterConsoleCommandHandler
for _, n in ipairs { "RegisterProcessConsoleExecPreHook", "RegisterProcessConsoleExecPostHook", "RegisterULocalPlayerExecPreHook", "RegisterULocalPlayerExecPostHook", "RegisterCallFunctionByNameWithArgumentsPreHook", "RegisterCallFunctionByNameWithArgumentsPostHook" } do if _G[n] == nil then _G[n] = function() end end end
for _, n in ipairs { "RestartMod", "RestartCurrentMod", "UninstallMod", "UninstallCurrentMod" } do _G[n] = function() mh.log(n .. " isn't done while the game runs; restart the game instead") end end
local tid = setmetatable({}, { __index = { ToString = function() return "1" end }, __tostring = function() return "1" end })
function GetGameThreadId() return tid end; GetCurrentThreadId, GetMainModThreadId, GetAsyncThreadId = GetGameThreadId, GetGameThreadId, GetGameThreadId
function IsInMainModThread() return true end; function IsInAsyncThread() return false end
-- a paused one keeps the time it had left
local function left(x) return x.hold or x.at and x.at - now() or 0 end
function PauseDelayedAction(h) local x = timers[h]; if not x or x.hold then return false end; x.hold, x.at = math.max(0, x.at - now()), math.huge; return true end
function UnpauseDelayedAction(h) local x = timers[h]; if not x or not x.hold then return false end; x.at, x.hold = now() + x.hold, nil; return true end
function ResetDelayedActionTimer(h) local x = timers[h]; if not x then return false end; if x.hold then x.hold = x.ms else x.at = now() + x.ms end; return true end
function SetDelayedActionTimer(h, ms) local x = timers[h]; if not x then return false end; x.ms = ms / 1000; return ResetDelayedActionTimer(h) end
function IsDelayedActionPaused(h) local x = timers[h]; return x ~= nil and x.hold ~= nil end
function GetDelayedActionRate(h) local x = timers[h]; return x and math.floor(x.ms * 1000 + .5) or -1 end
function GetDelayedActionTimeRemaining(h) local x = timers[h]; return x and math.max(0, math.floor(left(x) * 1000 + .5)) or -1 end
function GetDelayedActionTimeElapsed(h) local x = timers[h]; return x and math.max(0, math.floor((x.ms - left(x)) * 1000 + .5)) or -1 end
EGameThreadMethod = { EngineTick = 0, ProcessEvent = 1 }

-- objects -------------------------------------------------------------------
local U = __UObject; __UObject = nil
local function find(p) return StaticFindObject(p) end
local function lib(n) return find("/Script/Engine.Default__" .. n) end
function U:GetWorld()
  local o = self
  while o:IsValid() do if o:GetClass():GetFName():ToString() == "World" then return o end; o = o:GetOuter() end
  local ok, w = pcall(function() return find("/Script/Engine.Default__GameplayStatics"):GetPlayerController(self, 0) end)
  local e = FindFirstOf("GameViewportClient"); return e:IsValid() and e.World or CreateInvalidObject()
end
-- World:SpawnActor(class, location, rotation), as UE4SS offers it on a world
function U:SpawnActor(class, at, rot)
  local r = rot or {}; local d = math.pi / 360; local p, y, z = (r.Pitch or 0) * d, (r.Yaw or 0) * d, (r.Roll or 0) * d
  local sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(z), math.cos(z)
  local t = { Rotation = { X = cr * sp * sy - sr * cp * cy, Y = -cr * sp * cy - sr * cp * sy, Z = cr * cp * sy - sr * sp * cy, W = cr * cp * cy + sr * sp * sy },
    Translation = at and { X = at.X, Y = at.Y, Z = at.Z } or { X = 0.0, Y = 0.0, Z = 0.0 }, Scale3D = { X = 1.0, Y = 1.0, Z = 1.0 } }
  local gs = lib("GameplayStatics"); local a = gs:BeginDeferredActorSpawnFromClass(self, class, t, 1, nil)
  if not a:IsValid() then return a end; return gs:FinishSpawningActor(a, t)
end
function U:GetLevel()
  local o = self
  while o:IsValid() do if o:GetClass():GetFName():ToString() == "Level" then return o end; o = o:GetOuter() end
  return CreateInvalidObject()
end
-- enums, classes and data tables
function U:ForEachName(f) for _, e in ipairs(self:mh_enum()) do if f(e[1], e[2]) == true then return end end end
function U:GetNameByValue(v) for _, e in ipairs(self:mh_enum()) do if e[2] == v then return e[1] end end; return FName("None") end
function U:GetEnumNameByIndex(i) local e = self:mh_enum()[i + 1]; if e then return e[1], e[2] end; return FName("None"), -1 end
function U:IsChildOf(c) local a, o = c:GetAddress(), self; while o and o:IsValid() do if o:GetAddress() == a then return true end; o = o:GetSuperStruct() end; return false end
function U:GetRowStruct() return self.RowStruct end
function U:FindRow(n) return self:mh_rows(rawtype(n) == "string" and n or n:ToString()) end
function U:ForEachRow(f) for _, r in ipairs(self:mh_rows()) do if f(r[1], r[2]) == true then return end end end
function U:GetRowNames() local l = {}; for i, r in ipairs(self:mh_rows()) do l[i] = r[1] end; return l end
function U:GetRowMap() local l = {}; for _, r in ipairs(self:mh_rows()) do l[r[1]] = r[2] end; return l end
function U:GetAllRows() local l = {}; for i, r in ipairs(self:mh_rows()) do l[i] = { Name = r[1], Data = r[2] } end; return l end
function U:CallFunction(f, ...) return f(self, ...) end
function U:Reflection() local s = self; return { GetProperty = function(_, n) return s:GetProperty(n) end } end
function U:ProcessConsoleExec(cmd) lib("KismetSystemLibrary"):ExecuteConsoleCommand(self, tostring(cmd), nil); return true end
function U:GetFunctionFlags() return self:mh_ff() end; function U:SetFunctionFlags(v) self:mh_ff(v) end
function __Delegate:type() return "MulticastDelegateProperty" end
function __Delegate:Broadcast(...) for _, b in ipairs(self:GetBindings() or {}) do b.Object[b.FunctionName:ToString()](b.Object, ...) end end
local function softpath(s) return tostring(lib("KismetSystemLibrary"):Conv_SoftObjectReferenceToString(s)) end
function __Raw:GetAssetPathName() return FName((softpath(self):gsub(":.*", ""))) end
function __Raw:GetSubPathString() return softpath(self):match(":(.*)") or "" end
__Delegate, __Raw = nil, nil
function StaticConstructObject(class, outer) return lib("GameplayStatics"):SpawnObject(class, outer) end
function LoadAsset(path)
  local had = find(path); if had:IsValid() then return had end
  if not path:find(".", 1, true) then path = path .. "." .. (path:match("([^/]+)$") or "") end
  local k = lib("KismetSystemLibrary")
  return k:LoadAsset_Blocking(k:Conv_SoftObjPathToSoftObjRef(k:MakeSoftObjectPath(path)))
end
function LoadClass(path) return LoadAsset(path) end
function FindObject(a, b, c)
  local class, name = a, b
  if rawtype(a) ~= "string" and rawtype(b) == "userdata" then return find(tostring(c)) end
  local all = rawtype(class) == "string" and FindAllOf(class) or (class and FindAllOf(class:GetFName():ToString())) or {}
  for _, o in ipairs(all) do if not name or o:GetFName():ToString() == tostring(name) then return o end end
  return CreateInvalidObject()
end
function FindObjects(n, class, name)
  local r, cn = {}, rawtype(class) == "string" and class or class:GetFName():ToString()
  for _, o in ipairs(FindAllOf(cn) or {}) do
    if not name or o:GetFName():ToString() == tostring(name) then r[#r + 1] = o; if n and n > 0 and #r >= n then break end end
  end
  return r
end
EFindName = { FNAME_Find = 0, FNAME_Add = 1, FNAME_Replace_Not_Safe_For_Threading = 2 }
NAME_None = FName("None")
EObjectFlags = { RF_NoFlags = 0, RF_Public = 1, RF_Standalone = 2, RF_MarkAsNative = 4, RF_Transactional = 8, RF_ClassDefaultObject = 0x10, RF_ArchetypeObject = 0x20, RF_Transient = 0x40, RF_MarkAsRootSet = 0x80, RF_NeedInitialization = 0x200, RF_NeedLoad = 0x400, RF_NeedPostLoad = 0x1000, RF_BeginDestroyed = 0x8000, RF_FinishDestroyed = 0x10000, RF_WasLoaded = 0x80000, RF_LoadCompleted = 0x200000 }
EInternalObjectFlags = { None = 0, ReachableInCluster = 0x800000, ClusterRoot = 0x1000000, Native = 0x2000000, Async = 0x4000000, AsyncLoading = 0x8000000, Unreachable = 0x10000000, PendingKill = 0x20000000, RootSet = 0x40000000, Garbage = 0x200000 }
PropertyTypes = setmetatable({}, { __index = function(_, k) return { Name = k } end })

-- hooks -----------------------------------------------------------------------
local hooks, hookid = {}, 0
function RegisterHook(name, pre, post)
  local f = find(name); if not f:IsValid() then error("RegisterHook: the game has no function " .. tostring(name), 2) end
  local n = mh.hook(f); local h = hooks[n]; if not h then h = {}; hooks[n] = h end
  -- native functions run the first callback before the call, Blueprint ones after it, as UE4SS does
  local a, b = hookid + 1, hookid + 2; hookid = b
  if not post and name:sub(1, 8) ~= "/Script/" then post, pre = pre, nil end
  if pre then h[#h + 1] = { id = a, f = pre, post = false } end
  if post then h[#h + 1] = { id = b, f = post, post = true } end
  return a, b
end
function UnregisterHook(name, a, b)
  for _, h in pairs(hooks) do for i = #h, 1, -1 do if h[i].id == a or h[i].id == b then table.remove(h, i) end end end
end
local function guarded(f, ...)
  local r = table.pack(xpcall(f, debug.traceback, ...))
  if not r[1] then mh.log("script error: " .. tostring(r[2])); return nil end
  return unpack(r, 2, r.n)
end
reg["mh.guarded"] = guarded
local PV = {}; PV.__index = PV
function PV:get() return self.o end; PV.Get = PV.get; function PV:set() end; PV.Set = PV.set
function PV:type() return "RemoteUnrealParam" end
reg["mh.onhook"] = function(n, post, ctx, ...)
  local h = hooks[n]; if not h or #h == 0 then return end
  local self = setmetatable({ o = ctx }, PV)
  for _, x in ipairs({ unpack(h) }) do
    if x.post == post then
      local r = guarded(x.f, self, ...)
      if post and r ~= nil then local t = table.pack(...); local last = t[t.n]; if last then pcall(last.set, last, r) end end
    end
  end
end
RegisterCustomEvent = function() end
UnregisterCustomEvent = function() end
local newobj = {}
function NotifyOnNewObject(class, f) newobj[#newobj + 1] = { path = class, f = f }; mh.watch(true) end
reg["mh.onnew"] = function(class, o)
  for i = #newobj, 1, -1 do local w = newobj[i]
    if not (w.class and w.class:IsValid()) then w.class = find(w.path) end
    if w.class:IsValid() and o:IsValid() and o:IsA(w.class) and guarded(w.f, o) == true then table.remove(newobj, i) end
  end
end
local onmap, onstate, onbegin = {}, {}, {}
local function adder(t) return function(f) t[#t + 1] = f end end
RegisterLoadMapPreHook, RegisterLoadMapPostHook = function() end, adder(onmap)
RegisterInitGameStatePreHook, RegisterInitGameStatePostHook = function() end, adder(onstate)
RegisterBeginPlayPreHook, RegisterEndPlayPreHook, RegisterEndPlayPostHook = function() end, function() end, function() end
-- tools for making mods on a PC: they write large files and do nothing for the game
for _, n in ipairs { "GenerateSDK", "DumpAllObjects", "DumpUSMAP", "DumpJMAP", "DumpStaticMeshes", "DumpAllActors", "GenerateUHTCompatibleHeaders", "GenerateLuaTypes", "CreateLogicModsDirectory" } do _G[n] = function() mh.log(n .. " is a tool for the PC and was skipped") end end
RegisterBeginPlayPostHook = function(f) NotifyOnNewObject("/Script/Engine.Actor", function(o) f(setmetatable({ o = o }, PV)) end) end
for _, n in ipairs { "ConsoleCommandHandler", "ConsoleCommandGlobalHandler", "ProcessConsoleExecPreHook", "ProcessConsoleExecPostHook", "CallFunctionByNameWithArgumentsPreHook", "CallFunctionByNameWithArgumentsPostHook", "ULocalPlayerExecPreHook", "ULocalPlayerExecPostHook" } do _G["Register" .. n] = function() end end
RegisterCustomProperty = function() error("custom properties aren't supported", 2) end

-- keyboard keys on a controller -----------------------------------------------
Key = { LEFT_MOUSE_BUTTON = 1, RIGHT_MOUSE_BUTTON = 2, MIDDLE_MOUSE_BUTTON = 4, BACKSPACE = 8, TAB = 9, CLEAR = 12, RETURN = 13, PAUSE = 19, CAPS_LOCK = 20, ESCAPE = 27, SPACE = 32, PAGE_UP = 33, PAGE_DOWN = 34, END = 35, HOME = 36, LEFT_ARROW = 37, UP_ARROW = 38, RIGHT_ARROW = 39, DOWN_ARROW = 40, INS = 45, DEL = 46, MULTIPLY = 106, ADD = 107, SUBTRACT = 109, DECIMAL = 110, DIVIDE = 111, NUM_LOCK = 144, SCROLL_LOCK = 145, OEM_ONE = 186, OEM_PLUS = 187, OEM_COMMA = 188, OEM_MINUS = 189, OEM_PERIOD = 190, OEM_TWO = 191, OEM_THREE = 192, OEM_FOUR = 219, OEM_FIVE = 220, OEM_SIX = 221, OEM_SEVEN = 222 }
for i, n in ipairs { "ZERO", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE" } do Key[n] = 47 + i; Key["NUM_" .. n] = 95 + i end
for i = 0, 25 do Key[string.char(65 + i)] = 65 + i end
for i = 1, 24 do Key["F" .. i] = 111 + i end
ModifierKey = { SHIFT = 16, CONTROL = 17, ALT = 18 }
ModifierKeys = ModifierKey
local keyname = {}; for k, v in pairs(Key) do keyname[v] = k end
reg["mh.keyname"] = keyname
local modname = { [16] = "SHIFT", [17] = "CONTROL", [18] = "ALT" }
local BTN = { Up = 1, Down = 2, Left = 4, Right = 8, Cross = 16, Circle = 32, Square = 64, Triangle = 128, L1 = 256, R1 = 512, L2 = 1024, R2 = 2048, L3 = 4096, R3 = 8192, Options = 16384 }
-- A finger resting on the touchpad is a signal games don't use, so nothing the game does is overridden.
local order = { "Triangle", "Square", "Circle", "Cross", "Up", "Right", "Down", "Left", "R1", "R2", "L2", "R3", "L3" }
local slots = {}
for _, b in ipairs(order) do slots[#slots + 1] = "Touch+" .. b end
for _, b in ipairs(order) do slots[#slots + 1] = "Touch+L1+" .. b end
for _, b in ipairs(order) do if b ~= "R1" then slots[#slots + 1] = "Touch+R1+" .. b end end
local direct = { UP_ARROW = "Up", DOWN_ARROW = "Down", LEFT_ARROW = "Left", RIGHT_ARROW = "Right", RETURN = "Cross", ESCAPE = "Circle", BACKSPACE = "Circle" }
local binds, chosen, used, dirty, current = {}, {}, {}, false, "?"
local function parse(c)
  if c == "off" then return { need = 0, name = "off", off = true } end
  local need, touch = 0, false
  for part in tostring(c):gmatch("[^+]+") do if part == "Touch" then touch = true elseif BTN[part] then need = need | BTN[part] else return nil end end
  if need == 0 then return nil end; return { need = need, touch = touch, name = c }
end
local function loadkeys()
  local f = mh.open("keys.txt", "r"); if not f then return end
  for l in f:lines() do local m, k, c = l:match("^([^|]*)|([^|]*)|([^|\r]*)")
    if m and parse(c) then chosen[m .. "|" .. k] = c; if c:find("Touch", 1, true) then used[c] = true end end end
  f:close()
end
local function savekeys()
  local seen, out = {}, {}
  local was = mh.open("keys.txt", "r")      -- plugins add theirs to the same list
  if was then for l in was:lines() do local m, k, c = l:match("^([^|]*)|([^|]*)|([^|\r]*)"); if m and not chosen[m .. "|" .. k] and parse(c) then chosen[m .. "|" .. k] = c end end; was:close() end
  for _, b in ipairs(binds) do local id = b.mod .. "|" .. b.id
    if not seen[id] then seen[id] = true; out[#out + 1] = id .. "|" .. (b.combo and b.combo.name or "none") end end
  for id, c in pairs(chosen) do if not seen[id] then out[#out + 1] = id .. "|" .. c end end
  local f = mh.open("keys.txt", "w"); if f then f:write(table.concat(out, "\n"), "\n"); f:close() end
end
-- The player's choice for this mod comes first, then the choice for every mod in the game, then the next free one.
local function assign(mod, id)
  local key = mod .. "|" .. id
  if not chosen[key] and chosen["*|" .. id] then return parse(chosen["*|" .. id]) end
  if not chosen[key] then for _, s in ipairs(slots) do if not used[s] then used[s] = true; chosen[key] = s; break end end end
  return chosen[key] and parse(chosen[key])
end
-- What a mod writes on the screen names a PC's keys or an Xbox pad. The player holds a PlayStation one, so the text says what to press here.
local alias = { INSERT = "INS", DELETE = "DEL", ENTER = "RETURN", ESC = "ESCAPE", PAGEUP = "PAGE_UP", PGUP = "PAGE_UP", PAGEDOWN = "PAGE_DOWN", PGDN = "PAGE_DOWN", CTRL = "CONTROL", SPACEBAR = "SPACE", NUMPAD0 = "NUM_ZERO", NUMPAD1 = "NUM_ONE", NUMPAD2 = "NUM_TWO", NUMPAD3 = "NUM_THREE", NUMPAD4 = "NUM_FOUR", NUMPAD5 = "NUM_FIVE", NUMPAD6 = "NUM_SIX", NUMPAD7 = "NUM_SEVEN", NUMPAD8 = "NUM_EIGHT", NUMPAD9 = "NUM_NINE" }
local xbox = { LB = "L1", RB = "R1", LT = "L2", RT = "R2", LS = "L3", RS = "R3" }
local xface = { A = "Cross", B = "Circle", X = "Square", Y = "Triangle" }
local says = { press = true, hold = true, tap = true, hit = true, pressing = true, holding = true }
local function told(c) return (c:gsub("Touch", "Touchpad"):gsub("%+", " + ")) end
local function words(mod, s)
  if #s > 600 or not s:find("%a") then return s end
  local pad_ = s:find("%f[%w][LR][BT]%f[%W]") or s:find("[Cc]ontroller") or s:find("[Gg]amepad")
  local function one(v, gap, o, k, c)
    if not says[v:lower()] then return end
    local parts, pad = {}, true; for p in k:gmatch("[^+]+") do parts[#parts + 1] = p; if not xbox[p] then pad = false end end
    if #parts == 0 or #parts > 3 then return end
    if pad then for i, p in ipairs(parts) do parts[i] = xbox[p] end; return v .. gap .. o .. table.concat(parts, " + ") .. c end
    local last = parts[#parts]; if last ~= last:upper() and not alias[last:upper()] and not (o ~= "" and c ~= "") then return end
    if not pad_ and #last == 1 and (last == "A" or last == "I") and o == "" and s:find(gap .. last .. " +%l", 1) then return end       -- "press a button"
    for i, p in ipairs(parts) do p = p:upper(); parts[i] = alias[p] or p end
    if #parts > 1 then local n = table.remove(parts); table.sort(parts); parts[#parts + 1] = n end
    local id = table.concat(parts, "+"); local got = chosen[mod .. "|" .. id] or chosen["*|" .. id]
    if got and got ~= "off" and parse(got) then return v .. gap .. o .. told(got) .. c end
    if #parts == 1 and xface[id] and pad_ then return v .. gap .. o .. xface[id] .. c end
  end
  local tail = "([%[%(<'\"]?)([%w_]+[%w_%+]*)([%]%)>'\"]?)"; s = s:gsub("(%a+)( +the +)" .. tail, one); return (s:gsub("(%a+)( +)" .. tail, one))
end
reg["mh.words"] = words
-- A mod that listens to all four arrows is driving a menu: those keys go straight to the d-pad.
local function settle()
  dirty = false; local menu = {}
  for _, b in ipairs(binds) do menu[b.mod] = menu[b.mod] or {}; menu[b.mod][b.id] = true end
  for _, b in ipairs(binds) do if not b.combo then local m = menu[b.mod]
    if direct[b.id] and m.UP_ARROW and m.DOWN_ARROW and not chosen[b.mod .. "|" .. b.id] and not chosen["*|" .. b.id] then chosen[b.mod .. "|" .. b.id] = direct[b.id] end
    b.combo = assign(b.mod, b.id) end end
  savekeys()
end
local function modof()
  for i = 2, 12 do local d = debug.getinfo(i, "S"); if not d then break end
    local m = d.source:match("^@Mods/([^/]+)/"); if m then return m end end
  return current
end
function RegisterKeyBind(key, a, b)
  local mods, f = {}, b; if rawtype(a) == "function" then f = a else mods = a or {} end
  if rawtype(key) ~= "number" or rawtype(f) ~= "function" then error("RegisterKeyBind: expected a key and a function", 2) end
  local names = {}; for _, m in ipairs(mods) do names[#names + 1] = modname[m] or tostring(m) end; table.sort(names)
  names[#names + 1] = keyname[key] or ("KEY_" .. key)
  binds[#binds + 1] = { mod = modof(), id = table.concat(names, "+"), f = f }; dirty = true
end
RegisterKeyBindAsync = RegisterKeyBind
if FText then local real = FText; FText = function(s, ...) if rawtype(s) == "string" then local ok, t = pcall(words, modof(), s); if ok then s = t end end; return real(s, ...) end end
function IsKeyBindRegistered(key, mods)
  local n = keyname[key]; for _, b in ipairs(binds) do if b.id == n or b.id:match("%+" .. (n or "?") .. "$") then return true end end; return false
end
local before, state = 0, { pressed = 0, now = 0, prev = 0, touch = false, best = 0 }
local function count(v) local n = 0; for i = 0, 15 do if v >> i & 1 == 1 then n = n + 1 end end; return n end
local function buttons()
  local now_, touch = mh.pad(); if not now_ then now_, touch = 0, false end
  local prev = before; local pressed = now_ & ~before; before = now_
  local menu = reg["mh.menu"]
  if menu and touch then for _, b in ipairs { "Up", "Down", "Left", "Right", "Cross" } do if pressed & BTN[b] ~= 0 then menu(b); pressed = pressed & ~BTN[b] end end end
  state.pressed, state.now, state.prev, state.ptouch, state.touch = pressed, now_, prev, state.touch, touch
  local best, list = 0, {}
  if pressed ~= 0 then for _, b in ipairs(binds) do local c = b.combo
    if c and not c.off and c.touch == touch and now_ & c.need == c.need and pressed & c.need ~= 0 then
      local n = count(c.need)
      if n > best then best, list = n, {} end; if n == best then list[#list + 1] = b end
    end end end
  state.best = best
  for _, b in ipairs(list) do if b.f then guarded(b.f) end end
end
-- what is held and what was pressed this frame, for mods with rows in a game's own menu
function MadhousePad() return state.now, state.touch and 0 or state.pressed end
-- C# mods ask about a key instead of waiting for it: pressed just now, held, let go just now
local asked, HOLD = {}, { SHIFT = "Touch+R1", CONTROL = "Touch+L1", ALT = "Touch+L2" }
reg["mh.key"] = function(mod, id)
  local k = mod .. "|" .. id; local b = asked[k]
  if not b then b = { mod = mod, id = id }; asked[k] = b; binds[#binds + 1] = b; dirty = true; if HOLD[id] and not chosen[k] and not chosen["*|" .. id] then chosen[k] = HOLD[id] end end
  local c = b.combo; if not c or c.off then return false, false, false end
  local held = c.touch == state.touch and state.now & c.need == c.need; local was = c.touch == state.ptouch and state.prev & c.need == c.need
  return held and state.pressed & c.need ~= 0 and count(c.need) >= state.best, held, was and not held
end

-- every frame --------------------------------------------------------------------
local world, checkw, started = nil, 0, false
local bundled = { cheatmanagerenablermod = 1, consolecommandsmod = 1, consoleenablermod = 1, splitscreenmod = 1, linetracemod = 1, bpml_genericfunctions = 1, bpmodloadermod = 1, keybinds = 1, actordumpermod = 1, jsbluaprofilermod = 1, shared = 1, eventviewermod = 1 }
-- Blueprint mods: every level gets the mod's own actor, as the loader for the PC does it
local blue, bluesaid = {}, {}
local function bluemods(w)
  for _, n in ipairs(blue) do
    local path = "/Game/Mods/" .. n .. "/ModActor.ModActor_C"
    local ok, e = pcall(function()
      local c = LoadAsset(path); if not c:IsValid() then error("its actor " .. path .. " isn't in the pak, or this game can't read it", 0) end
      local a = w:SpawnActor(c, {}, {}); if not a:IsValid() then error("the game didn't take its actor", 0) end
      for _, f in ipairs { "PreBeginPlay", "PostBeginPlay" } do local ev = a[f]; if ev and ev:IsValid() then ev(a) end end
    end)
    local m = n .. (ok and " (Blueprint mod) is running" or " (Blueprint mod) didn't start: " .. tostring(e)); if bluesaid[n] ~= m then bluesaid[n] = m; mh.log(m) end
  end
end
-- mods cut their own folder out of where their script lies, the way a PC writes it
local pcdebug = setmetatable({ getinfo = function(a, b, c)
  if rawtype(a) == "number" then a = a + 1 end
  local r = debug.getinfo(a, b, c)
  if r and r.source and r.source:sub(1, 6) == "@Mods/" then r.source = "@C:\\Game\\ue4ss\\" .. r.source:sub(2):gsub("/", "\\"); r.short_src = r.source:sub(2, 61) end
  return r
end }, { __index = debug })
-- scripts list a folder by asking Windows' command line for it. That one question can be answered here
io.popen = function(cmd)
  local c = tostring(cmd):gsub("%s*%d?>+%s*&?%w*", ""); local verb = c:match("^%s*(%w+)"); verb = verb and verb:lower()
  if verb ~= "dir" and verb ~= "ls" then return nil, "commands can't run on a console" end
  local p = c:match('"([^"]*)"') or c:gsub("^%s*%w+", ""):gsub("%s[/-]%S+", ""):match("^%s*(.-)%s*$"); p = p:gsub("\\", "/")
  local l = c:lower(); local dirs, nodirs = l:find("/a:?d") or l:find("/ad"), l:find("/a:?%-d")
  local d, pat = p, "*"; if p:find("[*?][^/]*$") then d, pat = p:match("^(.-)([^/]*)$") end
  pat = "^" .. pat:lower():gsub("[%^%$%(%)%%%.%[%]%+%-]", "%%%0"):gsub("%*%%%.%*", "*"):gsub("%*", ".*"):gsub("%?", ".") .. "$"
  local out, i = {}, 0
  for _, e in ipairs(mh.list(d) or {}) do if e.name:lower():find(pat) and not (dirs and not nodirs and not e.dir) and not (nodirs and e.dir) then out[#out + 1] = e.name end end
  table.sort(out, function(a, b) return a:lower() < b:lower() end)
  local h = {}; function h:lines() return function() i = i + 1; return out[i] end end; function h:close() return true end
  function h:read(f) f = tostring(f or "l"):gsub("%*", ""); if f:sub(1, 1) == "a" then local s = table.concat(out, "\n", i + 1); if #out > i then s = s .. "\n" end; i = #out; return s end; i = i + 1; return out[i] end
  return h
end
local function startmods()
  loadkeys(); local ran = {}
  for _, d in ipairs(mh.list("Mods/")) do
    if d.dir and not bundled[d.name:lower()] then
      local bf = mh.open("Mods/" .. d.name .. "/blueprint.txt", "r"); if bf then blue[#blue + 1] = bf:read("a"); bf:close() end
      local base = "Mods/" .. d.name .. "/Scripts/"; local f = mh.open(base .. "main.lua", "r")
      if f then f:close(); current = d.name
        local loaded = {}
        for k, v in pairs(package.loaded) do loaded[k] = v end
        local env = setmetatable({}, { __index = _G }); env._G = env
        env.debug = pcdebug
        env.ModRef = { type = function() return "ModRef" end, SetSharedVariable = function(_, k, v) reg["sv." .. k] = v end, GetSharedVariable = function(_, k) return reg["sv." .. k] end }
        env.package = { loadlib = mh.u4lib, path = base .. "?.lua", cpath = "", loaded = loaded, preload = {}, config = package.config }
        env.require = function(n)
          if loaded[n] ~= nil then return loaded[n] end
          local e
          for _, p in ipairs { base .. n:gsub("%.", "/") .. ".lua", "Mods/shared/" .. n:gsub("%.", "/") .. ".lua", "Mods/shared/" .. n .. "/" .. n .. ".lua" } do
            local c, m = mh.loadfile(p); if c then debug.setupvalue(c, 1, env); local r = c(n, p); if r == nil then r = loaded[n] == nil and true or loaded[n] end; loaded[n] = r; return r end
            if m and not m:find("^cannot open") then error(m, 2) end; e = m end
          if n == "UEHelpers" then loaded[n] = reg.helpers; return reg.helpers end
          error("module '" .. n .. "' not found: " .. tostring(e), 2)
        end
        env.loadfile = function(p, m, e2) local c, e = mh.loadfile(p); if c then debug.setupvalue(c, 1, e2 or env) end; return c, e end
        env.dofile = function(p) local c, e = env.loadfile(p); if not c then error(e, 2) end; return c() end
        env.load = function(s, n, m, e2) return load(s, n, m, e2 or env) end
        mh.u4lua(d.name)      -- its C++ part, and any other that listens, adds functions now
        local c, e = env.loadfile(base .. "main.lua")
        if not c then mh.log(d.name .. " can't start: " .. tostring(e)) else
          local ok, err = xpcall(c, debug.traceback)
          mh.log(d.name .. (ok and " is running" or " stopped: " .. tostring(err))); if ok then ran[#ran + 1] = d.name end
        end
      end
    end
  end
  for _, k in ipairs(mh.u4keys()) do current = k[1]; RegisterKeyBind(k[2], k[3], k[4]) end      -- keys C++ mods asked for
  if #blue > 0 then table.insert(onmap, 1, function(_, p) bluemods(p:get()) end) end
  if #ran > 0 then mh.notify("MADHOUSE: " .. table.concat(ran, ", ") .. " running. Buttons are listed in MADHOUSE.") end
end
reg["mh.onframe"] = function()
  if not started then started = true; startmods() end
  if dirty then settle() end
  if #queue > 0 then local q = queue; queue = {}; for _, f in ipairs(q) do guarded(f) end end
  local t, due = now(), nil
  for h, x in pairs(timers) do if t >= x.at then due = due or {}; due[#due + 1] = h end end
  if due then table.sort(due); for _, h in ipairs(due) do local x = timers[h]
    if x then if x.every then x.at = t + x.ms else timers[h] = nil end
      if guarded(x.f) == true and x.every and timers[h] == x then timers[h] = nil end end end end
  local fr; for h, x in pairs(frames) do x.n = x.n - 1; if x.n <= 0 then fr = fr or {}; fr[#fr + 1] = h end end
  if fr then for _, h in ipairs(fr) do local x = frames[h]; if x then if x.k then x.n = x.k else frames[h] = nil end; if guarded(x.f) == true then frames[h] = nil end end end end
  buttons()
  if reg["mh.each"] then reg["mh.each"](); return end
  guarded(reg.setvars); guarded(reg.split)
  if (#onmap > 0 or #onstate > 0) and t > checkw then checkw = t + 0.25
    local v = reg.view; if not (v and v:IsValid()) then v = FindFirstOf("GameViewportClient"); reg.view = v end
    local w = v:IsValid() and v.World; if w and w:IsValid() then local a = w:GetAddress()
      if world ~= a then world = a; local p = setmetatable({ o = w }, PV); for _, f in ipairs(onmap) do guarded(f, p, p) end; for _, f in ipairs(onstate) do guarded(f, p) end end end end
end

local H = {}
-- graphics settings: from the Picture tab and from PC mods that ship an Engine.ini -------------
local want, first, setdone, setnext, settext = {}, {}, {}, 0, nil
local function slurp(p) local f = mh.open(p, "r"); if not f then return "" end; local s = f:read("a") or ""; f:close(); return s end
local function readvar(k, n)
  local ok, v = pcall(function() return k:GetConsoleVariableStringValue(n):ToString() end)
  if ok and v ~= "" then return v end
  ok, v = pcall(function() return k:GetConsoleVariableFloatValue(n) end); return ok and rawtype(v) == "number" and tostring(v) or nil
end
local function same(a, b) if a == b then return true end; local x, y = tonumber(a), tonumber(b); return x ~= nil and y ~= nil and math.abs(x - y) < 1e-3 end
local function setvars()
  local t = now(); if t < setnext then return end; setnext = t + 3
  local txt = slurp("files/cvars.txt") .. "\n" .. slurp("files/display.txt")
  if txt ~= settext then settext = txt; setdone = {}; want = {}
    for l in txt:gmatch("[^\r\n]+") do local n, v = l:match("^cvar%s+([%w_%.]+)=([%w_%.%-%+,]+)%s*$"); if n then want[n:lower()] = { n = n, v = v } end end
    for k, f in pairs(first) do if not want[k] then want[k] = { n = f.n, v = f.v, back = true } end end end
  if not next(want) then return mh.lifted(false) end
  local w = H.GetWorld(); if not w:IsValid() then return end
  local k = lib("KismetSystemLibrary"); if not k:IsValid() then return end
  for id, x in pairs(want) do
    local cur = readvar(k, x.n)
    if not (cur and same(cur, x.v)) and (setdone[id] or 0) < 4 then
      if cur and not first[id] and not x.back then first[id] = { n = x.n, v = cur } end
      k:ExecuteConsoleCommand(w, x.n .. " " .. x.v, nil); setdone[id] = (setdone[id] or 0) + 1
      local after = readvar(k, x.n); if after and same(after, x.v) then setdone[id] = setdone[id] == 1 and 1 or 2 end   -- it sticks, so set it again whenever the game changes it
      if setdone[id] == 1 or setdone[id] == 4 then mh.log(("setting %s: %s -> %s%s"):format(x.n, tostring(cur), x.v, after == nil and " (this game doesn't have it)" or same(after, x.v) and "" or ", but the game kept " .. after)) end
    end
    if x.back and cur and same(cur, x.v) then want[id] = nil; first[id] = nil end
  end
  local cap, cur = want["t.maxfps"]; if cap and not cap.back then cur = readvar(k, "t.MaxFPS") end; mh.lifted(cur ~= nil and same(cur, cap.v))
end
reg.setvars = setvars

-- split screen: Unreal itself knows how to run a second player and share the picture. This asks it to, and gives the second player a body ---
local sp = { next = 0, made = 0, body = 0 }
local function say(k, s) if sp[k] ~= s then sp[k] = s; mh.log("split screen: " .. s); if k ~= "s" then mh.notify("Split screen: " .. s) end end end
local function alive(o) return o ~= nil and rawtype(o) ~= "number" and o.IsValid and o:IsValid() end
local function try(f, ...) local ok, r = pcall(f, ...); if ok then return r end; return nil, r end
-- what kind of property this is, the way UE4SS hands it out: an object with a name
if __Property then local kinds, K = {}, {}; K.__index = K
  function K:GetFName() self.f = self.f or FName(self.n); return self.f end; function K:GetName() return self.n end
  function K:GetFullName() return "Class /Script/CoreUObject." .. self.n end; function K:IsValid() return true end; function K:type() return "FFieldClass" end
  function __Property:GetClass() local n = self:GetType(); local k = kinds[n]; if not k then k = setmetatable({ n = n }, K); kinds[n] = k end; return k end
  function __Property:GetFullName() return self:GetType() .. " " .. self:GetFName():ToString() end
  __Property = nil end
local function cls(o) local c = o:GetClass(); return alive(c) and c or nil end
-- another character that is already there and shares its parent class with the first player's: a companion, a second hero
local function other(p1)
  local c1 = cls(p1); if not c1 then return end; local up = try(function() return c1:GetSuperStruct() end); if not alive(up) then return end
  local un = up:GetFName():ToString(); if un == "Character" or un == "Pawn" or un == "Actor" then return end
  local best; for _, o in ipairs(FindAllOf(un) or {}) do local c = cls(o)
    if o:GetAddress() ~= p1:GetAddress() and c and c:GetAddress() ~= c1:GetAddress() and not o:GetFullName():find("Default__", 1, true) and alive(o:GetWorld()) then best = best or o end end
  return best
end
local function splitscreen()
  local t = now(); if t < sp.next then return end; sp.next = t + 1
  local how, who = (settext or ""):match("%f[%w]split (%a+) (%a+)"); if not how and not sp.on then return end
  local w = H.GetWorld(); if not alive(w) then return end; local gs = lib("GameplayStatics"); if not alive(gs) then return end
  local two = try(function() return gs:GetPlayerController(w, 1) end)
  if not how then sp.on = nil; if mh.net then mh.net(false); sp.net = nil end; if alive(two) then try(function() gs:RemovePlayer(two, true) end) end; sp.made, sp.body, sp.given = 0, 0, nil; mh.log("split screen: off"); return end
  local p1 = H.GetPlayer(); if not alive(p1) then return end; sp.on = how
  if mh.net then if not sp.net then sp.net = true; if not mh.net(true) then mh.log("split screen: no safety net here") end else mh.net() end end
  if sp.how ~= how then sp.how = how; local m = H.GetGameMapsSettings(); if alive(m) then try(function() m.bUseSplitscreen = true end); try(function() m.TwoPlayerSplitscreenLayout = how == "side" and 1 or 0 end) end; try(function() gs:SetForceDisableSplitscreen(w, false) end)
    local v = H.GetGameViewportClient(); if alive(v) then try(function() v.MaxSplitscreenPlayers = 4 end) end end
  if not alive(two) then
    if sp.made >= 5 then return say("said", "this game doesn't take a second player") end; sp.made = sp.made + 1; sp.given = nil; sp.body = 0
    local r, e = try(function() return gs:CreatePlayer(w, 1, true) end); if not alive(r) then say("s", "no second player yet" .. (e and " (" .. tostring(e) .. ")" or "")); return end
    say("s", "the second player is in"); two = r
  end
  local b = two.Pawn; local kind = alive(b) and cls(b) and cls(b):GetFName():ToString() or ""
  if alive(b) and not kind:find("Spectator") then sp.body = 0; if sp.given ~= b:GetAddress() then sp.given = b:GetAddress(); try(function() two:SetViewTargetWithBlend(b, 0, 0, 0, false) end); say("ok", "player 2 is " .. kind) end; return end
  if sp.body >= 5 then return say("said", "the game gives player 2 no character") end; sp.body = sp.body + 1
  local body = who == "other" and other(p1) or nil
  if body then local c = body.Controller; if alive(c) then try(function() c:UnPossess() end) end
  else local at = p1:K2_GetActorLocation(); local rot = p1:K2_GetActorRotation(); body = try(function() return w:SpawnActor(cls(p1), { X = at.X + 120, Y = at.Y + 60, Z = at.Z + 30 }, { Pitch = 0, Yaw = rot.Yaw, Roll = 0 }) end) end
  if alive(body) then try(function() two:Possess(body) end) else say("s", "no body for player 2 (try " .. sp.body .. ")") end
end
reg.split = splitscreen

-- UEHelpers, for mods that don't bring their own copy --------------------------------
reg.helpers = H
function H.GetUEHelpersVersion() return 4 end
for _, n in ipairs { "GameplayStatics", "KismetSystemLibrary", "KismetMathLibrary", "KismetStringLibrary", "KismetTextLibrary" } do H["Get" .. n] = function() return lib(n) end end
H.GetGameMapsSettings = function() return find("/Script/EngineSettings.Default__GameMapsSettings") end
H.GetEngine = function() return FindFirstOf("Engine") end
H.GetGameViewportClient = function() return FindFirstOf("GameViewportClient") end
H.GetGameInstance = function() return FindFirstOf("GameInstance") end
H.GetWorld = function() local v = H.GetGameViewportClient(); return v:IsValid() and v.World or CreateInvalidObject() end
H.GetPlayerController = function() local w = H.GetWorld(); if not w:IsValid() then return CreateInvalidObject() end; return lib("GameplayStatics"):GetPlayerController(w, 0) end
H.GetPlayer = function() local c = H.GetPlayerController(); return c:IsValid() and c.Pawn or CreateInvalidObject() end
H.GetWorldContextObject = H.GetPlayerController
H.FindOrAddFName = FName; H.FindFName = FName; H.AddFName = FName
