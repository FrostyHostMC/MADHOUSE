# The .NET side for GTA IV scripts

`gta4.dll.xz` is built from these files. `gen.cs` is ScriptHookDotNet's own C++/CLI source by Hazard, turned into C# by a converter (MIT, see `licenses/ScriptHookDotNet.txt`). `sup.cs` holds the parts that had to be written new: the script base class, native calls, and drawing with the game's own text. `shims.cs` has the few .NET drawing and key types that scripts use. `shn.cs` and `host.cs` only declare what the engine answers itself.

```sh
csc -nostdlib -r:mscorlib.dll -target:library -optimize+ -unsafe -out:api.dll gen.cs sup.cs shims.cs shn.cs host.cs
xz -6 -c api.dll > ../gta4.dll.xz
```
