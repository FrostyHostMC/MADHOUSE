-- What FusionFix adds to play that needs a script here: its jump ragdoll. The rest are the game's own switches.
local mode = tonumber((SETTINGS.PlayerJumpRagdollControl or "0")) or 0
if mode < 1 then return end
while true do
  local p = GetPlayerChar(GetPlayerId())
  if IsPlayerPlaying(GetPlayerId()) and not IsCharInAnyCar(p) and IsCharInAir(p) and not IsPedRagdoll(p) and IsButtonJustPressed(0, 0x11) then
    local x, y, z = GetCharVelocity(p); SwitchPedToRagdoll(p, 1500, 4000, 0, true, true, false); SetCharVelocity(p, x, y, z)
  end
  Wait(0)
end
