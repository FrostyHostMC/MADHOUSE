# Game maps

A map says where a function or a variable of a game's PC version is in its PS5 version. It holds addresses, what each function takes, and 32 places of 8 bytes each to recognise the version. Nothing else of the game is in it.

MADHOUSE looks here by itself when a Windows plugin is on and the game has no map yet. The name is `TITLEID-SIZE.map`, where SIZE is the size of the game's `eboot.bin` in bytes.

To add one: make it in MADHOUSE (send your PC `.exe` to the game's page), press **Save map**, and open a pull request or post it on [Discord](https://discord.gg/j3BX7GkHWm). Please don't send `.exe` or `eboot.bin` files.
