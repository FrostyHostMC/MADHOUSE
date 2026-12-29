# ReShade effects to PS5 graphics code (not in the app yet)

`fx2ps5` reads a real ReShade `.fx` file and compiles every pass for the PS5's GPU. It is a test tool that runs on a PC. MADHOUSE itself still uses its built-in effects.

- **Reader:** [ReShade](https://github.com/crosire/reshade) by crosire (BSD 3-Clause)
- **Compiler:** [opengnm-psbc](https://github.com/PS4-OpenGNM/opengnm-psbc) by the OpenGNM contributors, built on Mesa (MIT). `psbc.patch` sets it to GFX1013 and handles arrays with a changing index.

Result on December 28, 2026: 52 of 53 effects from SweetFX and reshade-shaders compile. LLVM's disassembler was used as a second check on the output. Nothing here has run on a real PS5.

## Still to do
- Run the passes in a game: PS5 texture descriptors, extra textures, several passes, and a compute version of each pass
- Build the compiler into MADHOUSE, so effects are prepared on the console
- Depth effects, which need each game's depth picture

## Build
Clone ReShade, opengnm, opengnm-psbc, Vulkan-Headers and SPIRV-Headers next to each other, apply `psbc.patch`, build opengnm-psbc, then run `build.sh`. Set `FX_INCLUDE` to the folder with `ReShade.fxh`, and `DUMP` to a folder to keep the output.
