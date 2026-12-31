# Benchmarks

The scripts behind the [Performance](https://github.com/imshooter/SSI/wiki/Performance) page of the wiki. Each one measures one library on one side, SSI, YSI, PawnPlus or Pawn.CMD, and is named after them: `collection_ysi_100000.pwn` measures y_iterate with 100000 ids.

## Running

Compile a script with the open.mp includes, SSI, YSI, PawnPlus and Pawn.CMD in the include path, and the same options as the results:

```bash
pawncc collection_ssi_4096.pwn -i<includes> -d3 -;+ -(+
```

Run it as the game mode of a server that allows three bots, for the command scripts. Load only what the script measures: PawnPlus for the scripts with `pawnplus` in their name, Pawn.CMD for `command_pawncmd`, and nothing else for the others. A plugin that is loaded makes the callbacks of every script slower. It prints one line for each operation and round, then closes the server:

```
[bench] SSI|collection|contains, 4096 ids|4.70
```

The fields are the side, the library, the operation and the time of one operation in nanoseconds. The Performance page gives the median of 15 rounds from three runs. A line with `CHECK` means the library did not do the work it was given, and its times do not count.

## Files

* `bench.inc` times the loops, takes away the cost of an empty loop and checks the work.
* `generate.py` writes every script. Run it after changing a benchmark, since the hooks and commands are written out a hundred or a thousand times.
