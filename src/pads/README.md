# MADDS4

The controller part of MADHOUSE: DualShock 4 and other Bluetooth controllers in PS5 games. It shares the console's Bluetooth chip with the system and shows each controller to the PS5 as a DualSense. No game is patched.

Based on **AnyPad PS5 0.9.5-beta** by **elmonomalva0** (GPL-3.0-or-later, [source](https://codeberg.org/elmonomalva0/Any-Pad-ps5)). The files keep their license, see `LICENSE`. Changed in December 2026 for MADHOUSE:

- It has no page or home screen icon of its own. MADHOUSE talks to it on 127.0.0.1:6658, and nothing else can reach it.
- Its files are in `/data/madhouse/madds4`.
- Messages are in English and name MADDS4.

Build: set `PS5_PAYLOAD_SDK` and run `sh build.sh`.
