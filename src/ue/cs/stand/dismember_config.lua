-- DISMEMBERMENT for GTA IV (Xbox 360 port on PS5). Change a value, save, restart the game.
return {
  LEVEL        = "real",   -- "real" (the weapon and the distance decide), "brutal" (more often) or "insane" (nearly every hit)
  PIECES       = true,     -- the lost limb drops as a real part you can see fall
  MAX_PIECES   = 5,        -- how many lie around at once; the oldest goes first
  PIECE_LIFE   = 45,       -- seconds
  LIVING       = true,     -- people can lose an arm or a leg while alive, and bleed out
  STORY_SAFE   = true,     -- mission characters only lose something when the hit kills them
  PLAYER       = false,    -- Niko too
  CORPSES      = true,     -- shoot bodies on the ground apart
  BLOOD        = 1.0,      -- how much blood; 2 = double
  DISTANCE     = 70,       -- metres around you
}
