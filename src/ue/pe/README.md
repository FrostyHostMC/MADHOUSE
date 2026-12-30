# The Windows plugin loader

Runs 64-bit `.asi` and `.dll` plugins inside a console game.

- `pe64.c` loads a plugin, stands in for the PC game's program, sets hooks and translates calls. `gmap.h` is the map it works with, `sig.h` reads what a function takes.
- `unreal.c` makes a stand-in for the PC program of an Unreal game, from what the console's game holds.
- `win64.c` is the part of Windows plugins stand on.
- `except.c` handles Windows and C++ exceptions, based on VIModLoader (GPL-3.0).
- `x64.S` holds the two ways of calling, one into the other.

How it works: the plugin gets a stretch of addresses as big as the PC program, with nothing in it that can run. Reading there shows the PC program's bytes, fetched from MADHOUSE. Calling there goes to the console's own function. A jump written over a function's start becomes a hook on the console's function. A variable is read and written where the console keeps it. Calls through a pointer into the game are watched and translated too.

`test/` has a test game that is built twice, plugins for it, and a bench that runs them on a Linux PC.
