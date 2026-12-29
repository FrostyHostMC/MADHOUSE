-- DISMEMBERMENT 1.1 for GTA IV on PS5, by StoneByte
-- Heads, arms and legs come off where you hit them. Made for the port of the Xbox 360 game, with MADHOUSE's Body functions.
local C = require("config")
local HEAD, NECK, PELVIS = 0x4B5, 0x4B4, 0x1A1
local LCLAV, LARM, LFORE, LHAND = 0x4C0, 0x4C1, 0x4C2, 0x4C3
local RCLAV, RARM, RFORE, RHAND = 0x4C6, 0x4C7, 0x4C8, 0x4C9
local LTHIGH, LCALF, LFOOT, RTHIGH, RCALF, RFOOT = 0x1A2, 0x1A3, 0x1A4, 0x1A6, 0x1A7, 0x1A8
-- a hit on this bone can take the body apart here; the first is the usual place
local WHERE = {
  [HEAD] = { HEAD }, [NECK] = { HEAD },
  [LARM] = { LFORE, LARM }, [LFORE] = { LFORE, LHAND }, [LHAND] = { LHAND }, [LCLAV] = { LARM },
  [RARM] = { RFORE, RARM }, [RFORE] = { RFORE, RHAND }, [RHAND] = { RHAND }, [RCLAV] = { RARM },
  [LTHIGH] = { LCALF, LTHIGH }, [LCALF] = { LCALF, LFOOT }, [LFOOT] = { LFOOT },
  [RTHIGH] = { RCALF, RTHIGH }, [RCALF] = { RCALF, RFOOT }, [RFOOT] = { RFOOT } }
local UP = { [LHAND] = LFORE, [LFORE] = LARM, [LARM] = 0, [RHAND] = RFORE, [RFORE] = RARM, [RARM] = 0, [LFOOT] = LCALF, [LCALF] = LTHIGH, [LTHIGH] = 0, [RFOOT] = RCALF, [RCALF] = RTHIGH, [RTHIGH] = 0, [HEAD] = 0 }
local LEG = { [LTHIGH] = 1, [LCALF] = 1, [LFOOT] = 1, [RTHIGH] = 1, [RCALF] = 1, [RFOOT] = 1 }
local NAME = { [HEAD] = "head", [LARM] = "left arm", [LFORE] = "left forearm", [LHAND] = "left hand", [RARM] = "right arm", [RFORE] = "right forearm", [RHAND] = "right hand", [LTHIGH] = "left leg", [LCALF] = "left lower leg", [LFOOT] = "left foot", [RTHIGH] = "right leg", [RCALF] = "right lower leg", [RFOOT] = "right foot" }
--                          points a hit is worth, up to how many metres it is worth that much
local GUN = { { { 10, 11 }, 100, 12 }, { { 16, 17 }, 100, 400 }, { { 14, 15 }, 60, 90 }, { { 9 }, 80, 40 }, { { 20 }, 80, 80 }, { { 12, 13, 52 }, 40, 45 }, { { 7 }, 36, 30 }, { { 3 }, 40, 5 } }
local BLAST, CAR = { 4, 6, 18, 51 }, { 49, 50 }
local LEVEL = ({ real = 1, brutal = 1.8, insane = 6 })[C.LEVEL] or 1
local bodies, pieces, clones, told, busy = {}, {}, {}, 0, nil
local rnd = math.random
local function say(s) if told < 60 then told = told + 1; print(s) end end
local function now() return Script.TimeMs() / 1000 end
local function by(p, l) for _, w in ipairs(l) do if HasCharBeenDamagedByWeapon(p, w) then return w end end end
local function where(p) return GetCharCoordinates(p) end
local function health(p) return GetCharHealth(p) end
local function dead(p) return IsCharDead(p) or health(p) < 100 end
local function spurt(p, bone, big) pcall(TriggerPtfxOnPedBone, big and "blood_gun_entry_arterial" or "blood_gun_entry", p, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, bone, (big and 1.6 or 1.0) * C.BLOOD) end
local function gone(b, bone) local q = bone; while q and q ~= 0 do if b.off[q] then return true end; q = UP[q] end end      -- it, or what it hangs on
local function drop(i) local x = table.remove(pieces, i); clones[x.p] = nil; Body.Mend(x.id or 0); if DoesCharExist(x.p) then DeleteChar(x.p) end end

-- The part that comes off: a second body in the same clothes, of which only that part can be seen.
local function piece(p, bone, dx, dy, push)
  if not C.PIECES or C.MAX_PIECES < 1 then return end; while #pieces >= C.MAX_PIECES do drop(1) end
  local model = GetCharModel(p); if not HasModelLoaded(model) then return end; local x, y, z = where(p); local look = {}
  for i = 0, 10 do look[i] = { GetCharDrawableVariation(p, i), GetCharTextureVariation(p, i) } end
  -- the game clears the spot where somebody appears, so nobody appears next to the victim
  local kind = GetPedType(p); if type(kind) ~= "number" or kind < 4 or kind > 30 then kind = 4 end; local q = CreateChar(kind, model, x, y, z + 60.0, true); if not q or q == 0 or not DoesCharExist(q) then return end; clones[q] = true
  for i, v in pairs(look) do SetCharComponentVariation(q, i, v[1], v[2]) end
  local id = Body.Only(q, bone); if not id then clones[q] = nil; DeleteChar(q); return end
  SetBlockingOfNonTemporaryEvents(q, true); SetCharHeading(q, GetCharHeading(p)); SetCharCoordinatesNoOffset(q, x + dx * .45, y + dy * .45, z + .1); UnlockRagdoll(q, true); SwitchPedToRagdoll(q, 20000, 20000, 0, 1, 1, 0); SetCharHealth(q, 0)
  SetCharVelocity(q, dx * push + (rnd() - .5), dy * push + (rnd() - .5), 1.5 + rnd() * push * .4); pieces[#pieces + 1] = { p = q, id = id, bone = bone, t = now(), drip = 0 }
end

local function off(p, bone, dx, dy, push)
  local b = bodies[p]; if not b then b = { p = p, off = {}, n = 0, t = now(), next = 0 }; bodies[p] = b end; if gone(b, bone) then return end
  local id, no = Body.Cut(p, bone); if not id then say("the " .. (NAME[bone] or bone) .. " can't come off: " .. tostring(no)); return end
  b.id = id; b.off[bone] = true; b.n = b.n + 1; b.t = now(); spurt(p, UP[bone] ~= 0 and UP[bone] or bone == HEAD and NECK or PELVIS, true); spurt(p, NECK == UP[bone] and NECK or bone, true)
  say(string.format("%s off%s", NAME[bone] or bone, dead(p) and "" or ", still alive")); piece(p, bone, dx, dy, push)
  if dead(p) then return true end
  if bone == HEAD then SetCharHealth(p, 0) else
    if LEG[bone] then b.leg = true; UnlockRagdoll(p, true); SwitchPedToRagdoll(p, 4000, 6000, 0, 1, 1, 0) elseif bone == RHAND or bone == RFORE or bone == RARM then ForceCharToDropWeapon(p) end
    b.bleed = (b.bleed or 0) + (UP[bone] == 0 and 14 or 7) end; return true
end

-- Somebody who was alive a moment ago and is dead now, by the player's hand: that shot counts for more. When the game doesn't say
-- where it hit, a likely place is taken.
local lived, hits, blind = {}, 0, 0
local function struck(p, me)
  local killed = lived[p] and dead(p); lived[p] = not dead(p)
  local hit, bone = GetCharLastDamageBone(p); if killed and not (hit and hit ~= 0 and WHERE[bone]) and HasCharBeenDamagedByChar(p, me, false) then blind = blind + 1; if blind <= 3 then print("killed, but the game names no place (" .. tostring(hit) .. ", " .. tostring(bone) .. ")") end; hit, bone = 1, rnd() < .45 and HEAD or ({ LFORE, RFORE, LCALF, RCALF, LARM, RARM })[rnd(6)] end local blast = by(p, BLAST); local car = not blast and by(p, CAR); if not (hit and hit ~= 0) and not blast and not car then return end
  local isdead = dead(p); local x, y, z = where(p); local mx, my, mz = where(me); local d = math.sqrt((x - mx) ^ 2 + (y - my) ^ 2 + (z - mz) ^ 2); local l = math.max(d, .1); local dx, dy = (x - mx) / l, (y - my) / l
  local may = isdead and C.CORPSES or C.LIVING and not (C.STORY_SAFE and IsPedAMissionPed(p)); local b = bodies[p]
  if may then
    if blast then local n = 0; local all = { HEAD, LARM, RARM, LFORE, RFORE, LTHIGH, RTHIGH, LCALF, RCALF }; if isdead then for _ = 1, 9 do local k = all[rnd(#all)]; if n < 2 + rnd(2) and rnd() < .6 * LEVEL then if off(p, k, dx, dy, 4) then n = n + 1 end end end end
    elseif car then local vx, vy, vz = GetCharVelocity(p); if math.sqrt(vx * vx + vy * vy + vz * vz) * 3.6 * math.min(LEVEL, 2) > 55 and isdead then local k = ({ LCALF, RCALF, LFORE, RFORE })[rnd(4)]; off(p, k, dx, dy, 3) end
    elseif WHERE[bone] then local power, w = 0, nil; for _, g in ipairs(GUN) do if by(p, g[1]) then w = g; break end end
      if not w then local _, held = GetCurrentCharWeapon(me); for _, g in ipairs(GUN) do for _, x in ipairs(g[1]) do if x == held then w = g end end end end
      if w then power = w[2] * math.min(1, (w[3] / l) ^ 1.5) * LEVEL end; if killed and power > 0 then power = power + 35 + rnd() * 55 end
      hits = hits + 1; if hits <= 25 then print(string.format('hit %s, gun %s, %.0f m, worth %.0f%s', NAME[WHERE[bone][1]] or bone, w and w[1][1] or 'unknown', d, power, killed and ', killed' or '')) end
      b = b or { p = p, off = {}, n = 0, t = now(), next = 0 }; bodies[p] = b; b.hurt = b.hurt or {}; local spot = WHERE[bone]; local k = spot[(#spot > 1 and power < 90 and 1) or (#spot > 1 and rnd() < .35 and 2) or 1]
      if gone(b, k) then k = nil end
      if k then b.hurt[k] = (b.hurt[k] or 0) + power; b.t = now(); if b.hurt[k] >= (k == HEAD and 90 or 100) * (isdead and .8 or 1) then off(p, k, dx, dy, power > 90 and 3.5 or 1.5) end end end end
  ClearCharLastDamageBone(p); ClearCharLastWeaponDamage(p)
end

local function look_after(t)
  for p, b in pairs(bodies) do
    if not DoesCharExist(p) then bodies[p] = nil
    elseif b.n == 0 then if t - b.t > 8 then bodies[p] = nil end
    else
      if not Body.Keep(p, b.id) then local id; for k in pairs(b.off) do id = Body.Cut(p, k) or id end; if id then b.id = id else bodies[p] = nil end end      -- the body was rebuilt, for example out of sight and back
      if t >= b.next and not dead(p) and b.bleed then b.next = t + .5; SetCharHealth(p, math.max(0, health(p) - math.floor(b.bleed / 2))); for k in pairs(b.off) do spurt(p, UP[k] ~= 0 and UP[k] or PELVIS) end
        if b.leg and not IsPedRagdoll(p) then SwitchPedToRagdoll(p, 4000, 6000, 0, 1, 1, 0) end
      elseif t >= b.next and dead(p) and t - b.t < 9 then b.next = t + .35 + (t - b.t) * .15; for k in pairs(b.off) do spurt(p, k == HEAD and NECK or UP[k] ~= 0 and UP[k] or PELVIS, t - b.t < 3) end end end end
  for i = #pieces, 1, -1 do local x = pieces[i]; if not DoesCharExist(x.p) then clones[x.p] = nil; table.remove(pieces, i) elseif t - x.t > C.PIECE_LIFE then drop(i)
    else if not Body.Keep(x.p, x.id) then x.id = Body.Only(x.p, x.bone); if not x.id then drop(i) end end; if x.id and t >= x.drip and t - x.t < 4 then x.drip = t + .3; spurt(x.p, x.bone) end end end
end

function main()
  if not Body then print("this needs MADHOUSE 0.9.13 or newer"); return end; print("DISMEMBERMENT 1.1 is on, " .. tostring(C.LEVEL)); local far = C.DISTANCE * C.DISTANCE; local bad = 0
  while true do
    local ok, e = pcall(function() local me = GetPlayerChar(GetPlayerId()); local t = now()
      if me and me ~= 0 and DoesCharExist(me) then local mx, my, mz = where(me)
        for _, p in ipairs(People()) do if not clones[p] and (p ~= me or C.PLAYER) and DoesCharExist(p) then local x, y, z = where(p); if (x - mx) ^ 2 + (y - my) ^ 2 + (z - mz) ^ 2 < far then struck(p, me) end end end end
      look_after(t) end)
    if ok then bad = 0; Wait(0) else bad = bad + 1; if bad <= 3 then print("error: " .. tostring(e)) end; Wait(math.min(5000, bad * 250)) end end
end
