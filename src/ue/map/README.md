# automap

Works out by itself which function of a PC game is which in the console version of the same game. It knows no game and holds no list.

```
cc -O2 -DAM_MAIN -o automap automap.c -lm
./automap PC_PROGRAM.exe eboot.bin > game.map
```

Both programs were built from the same source code by different compilers. automap starts with what both must share: texts, odd numbers, where fields sit in a structure, class names, and tables that put a name beside a function. From each pair it goes on to the functions those two call, the functions that call them, the rows they stand in and their neighbours. It only takes a pair when it is clearly the best for both sides. A map holds addresses only, nothing of the game.

Measured on programs whose names are known, built by Microsoft's compiler for the PC and by the PS5 SDK's compiler:

| Program | Known functions | Right | Wrong | Not paired |
|---|---|---|---|---|
| SQLite (C, hardly any text) | 276 | 225 | 3 | 48 |
| PROJ (C++) | 285 | 117 | 1 | 167 |

The two SQLite builds are 3.49.0 and 3.49.1. A console program with 298,000 functions takes about 35 seconds on a PC.

What it can't do: read a PC program that is packed or encrypted on disk, or find a function the compiler merged into its callers. The console's program has to be decrypted.

In the app since 0.9.26. `../pe` is the part that loads a 64-bit Windows plugin and sends its calls through the map. Give a third name to write the map in the form the app uses.
