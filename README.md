# SSI

[![sampctl](https://img.shields.io/badge/sampctl-SSI-2f2f2f.svg?style=for-the-badge)](https://github.com/imshooter/SSI)

> [!NOTE]
> Experimental version, already running in production. Made with Claude Opus 5.5.

SSI is a set of Pawn libraries for open.mp, built the way YSI is, with a core that runs on SA-MP too: collections, iterators, hooks, inline functions, async tasks to `await`, commands, groups and more. Each library is one include that works on its own, and the libraries talk to each other through events, so one can answer another without depending on it.

## Installation

Simply install to your project:

```bash
sampctl package install imshooter/SSI
```

Or copy the `SSI`, `SSI_Extra`, `SSI_Player`, `SSI_Vehicle`, `SSI_Visual` and `SSI_World` folders into the include folder of your compiler, such as `qawno/include`.

Include in your code and begin using the library:

```pawn
#include <SSI\collection>
```

A file that declares hooks includes `SSI\hooks` after every other include. See [Installation](https://github.com/imshooter/SSI/wiki/Installation) for the requirements of each library.

## Libraries

### SSI

| Library | Description |
| --- | --- |
| [amx](https://github.com/imshooter/SSI/wiki/SSI-amx) | Access to the memory of the script beyond its data, for the libraries that read or write code at run time: the code as the server relocated it, and the header with its table of publics. |
| [async](https://github.com/imshooter/SSI/wiki/SSI-async) | Async tasks, the tasks of PawnPlus without a plugin: values that arrive later, and functions that wait for them in the middle of their code. |
| [bench](https://github.com/imshooter/SSI/wiki/SSI-bench) | Benchmarks, the companions of `SSI\test`: functions declared with `bench` that the script times when it starts. |
| [bits](https://github.com/imshooter/SSI/wiki/SSI-bits) | Sets of bits, as y_bit keeps them: one bit for each id up to a size, 32 to a cell. |
| [collection](https://github.com/imshooter/SSI/wiki/SSI-collection) | Collections: the structures of these libraries under one name, as y_iterate keeps every iterator under `Iterator:`. |
| [command](https://github.com/imshooter/SSI/wiki/SSI-command) | Commands, as Pawn.CMD and y_commands keep them: a function for each command, found by its name when a player types it. |
| [cooldown](https://github.com/imshooter/SSI/wiki/SSI-cooldown) | Cooldowns keep, for each id, how long it waits before it may do something again. |
| [dictionary](https://github.com/imshooter/SSI/wiki/SSI-dictionary) | Dictionaries hold a value for each key. |
| [extra](https://github.com/imshooter/SSI/wiki/SSI-extra) | Extra data: values kept on the ids of something else, with a row of cells for each id and a column for each name. |
| [group](https://github.com/imshooter/SSI/wiki/SSI-group) | Groups of players, as y_groups keeps them: a name, its members and what they may do. |
| [hooks](https://github.com/imshooter/SSI/wiki/SSI-hooks) | Hooks, as in y_hooks: any number of functions for one callback, and hooks that replace a native or a function. |
| [inline](https://github.com/imshooter/SSI/wiki/SSI-inline) | Inline functions: a function written inside another, that reads and changes the arguments of the outer function and the locals it had where the inline is written, and can be called after the outer function returned, as by a timer. |
| [iterator](https://github.com/imshooter/SSI/wiki/SSI-iterator) | The ids the server hands out, in collections this script walks with `foreach`, as y_foreach keeps its iterators. |
| [queue](https://github.com/imshooter/SSI/wiki/SSI-queue) | Queues hand out the rows of an array and take them back first in, first out. |
| [reset](https://github.com/imshooter/SSI/wiki/SSI-reset) | One place to put the data of a player back to its start. |
| [schedule](https://github.com/imshooter/SSI/wiki/SSI-schedule) | Schedules hold a time for each id. |
| [server](https://github.com/imshooter/SSI/wiki/SSI-server) | The includes of the server. |
| [string](https://github.com/imshooter/SSI/wiki/SSI-string) | Strings changed in place and compared, beyond the natives of the server. |
| [task](https://github.com/imshooter/SSI/wiki/SSI-task) | Functions that run on their own every so many milliseconds, as the tasks of y_timers. |
| [test](https://github.com/imshooter/SSI/wiki/SSI-test) | Tests, as in y_testing: functions declared with `test` that the script runs one after another when it starts, with checks that print what failed and where. |
| [unique](https://github.com/imshooter/SSI/wiki/SSI-unique) | Unique names: every `#include <SSI\unique>` moves on to a new suffix of two characters, and `SSI_UNIQUE<prefix...suffix>` writes the current one where the `...` is. |
| [va](https://github.com/imshooter/SSI/wiki/SSI-va) | Variable arguments: `___(n)` passes on the arguments a function got, from its `n`th on, anywhere among the arguments of a call, as y_va's `___`. |
| [version](https://github.com/imshooter/SSI/wiki/SSI-version) | The version shared by the SSI libraries and their startup banner. |

### SSI_Extra

| Library | Description |
| --- | --- |
| [async-argon2](https://github.com/imshooter/SSI/wiki/SSI_Extra-async-argon2) | Passwords hashed and checked with Argon2id through the async_crypto plugin, waited for with `await`. |
| [async-bcrypt](https://github.com/imshooter/SSI/wiki/SSI_Extra-async-bcrypt) | Passwords hashed and checked with bcrypt, waited for with `await`. |
| [async-dialog](https://github.com/imshooter/SSI/wiki/SSI_Extra-async-dialog) | Dialogs waited for with `await`, as PawnPlus's pp-dialogs. |
| [async-mysql](https://github.com/imshooter/SSI/wiki/SSI_Extra-async-mysql) | Queries of the mysql component waited for with `await`. |
| [async-object](https://github.com/imshooter/SSI/wiki/SSI_Extra-async-object) | Dynamic objects waited for with `await`: until one arrives, until a player finishes editing one, or until a player selects one. |
| [async-pawnplus](https://github.com/imshooter/SSI/wiki/SSI_Extra-async-pawnplus) | Tasks of PawnPlus waited for as async tasks, for a script that has both. |
| [async-pg](https://github.com/imshooter/SSI/wiki/SSI_Extra-async-pg) | Queries of the omp-postgresql component waited for with `await`, with every value sent apart from the query, so nothing is ever escaped. |
| [inline-timers](https://github.com/imshooter/SSI/wiki/SSI_Extra-inline-timers) | Timers that call an inline. |

### SSI_Player

| Library | Description |
| --- | --- |
| [animation-preload](https://github.com/imshooter/SSI/wiki/SSI_Player-animation-preload) | Animation libraries loaded ahead. |
| [fps](https://github.com/imshooter/SSI/wiki/SSI_Player-fps) | Frames per second of each player's game. |

### SSI_Vehicle

| Library | Description |
| --- | --- |
| [colour](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-colour) | The 128 paint colours of the game, from `carcols.dat`, as RGBA for drawing a swatch of them. |
| [components](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-components) | The tuning parts of the game: their type, name, price, shop and pair, and which vehicle models take each one. |
| [forklift](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-forklift) | Crates a forklift lifts, carries and stacks. |
| [freight](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-freight) | Freight that rides in the back of a vehicle, each piece in a slot of a grid set for that vehicle. |
| [math](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-math) | The geometry of a vehicle in the world: its speed, whether it lies on its roof, and where a point of its body, its bonnet, boot or a wheel is as it leans and turns. |
| [model](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-model) | Name, category and flags of every vehicle model, read by model id. |
| [neon](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-neon) | Neon under a vehicle: two tubes of a colour along its sides, or one down the middle of a model narrower than `VEHICLE_NEON_NARROW`, such as a motorbike. |
| [objective](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-objective) | Marks the vehicle a player was sent to: with the yellow arrow while it is near them, and with a blip on the radar, which follows it, while it is too far to be seen. |
| [parts](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-parts) | The parts of a vehicle one at a time: some parameters, a door, window, tyre, lamp or panel is set while the others keep what the game has. |
| [speed-camera](https://github.com/imshooter/SSI/wiki/SSI_Vehicle-speed-camera) | Speed cameras: a pole by the road and a sphere of streamer area around it. |

### SSI_Visual

| Library | Description |
| --- | --- |
| [bar](https://github.com/imshooter/SSI/wiki/SSI_Visual-bar) | Bars of a player that fill from one side as a value goes from its minimum to its maximum, as the health and armour of the game do. |
| [screen-aspect](https://github.com/imshooter/SSI/wiki/SSI_Visual-screen-aspect) | The shape and size of the screen of a player, for textdraws that keep their own shape on any screen. |

### SSI_World

| Library | Description |
| --- | --- |
| [map-file](https://github.com/imshooter/SSI/wiki/SSI_World-map-file) | Loads a map file kept in scriptfiles, so a map is changed without touching the gamemode. |
| [zone](https://github.com/imshooter/SSI/wiki/SSI_World-zone) | The named zones of the map of San Andreas, the ones the story mode writes at the corner of the screen. |

## Documentation

The [wiki](https://github.com/imshooter/SSI/wiki) has a page for each library, with a quick start and every function, macro and event it declares. Each folder also has a `.md` file next to each include that links to its page. The `demo` folder holds the pictures and animations of the libraries, recorded in the game, and the scripts that draw them.

* [Installation](https://github.com/imshooter/SSI/wiki/Installation)
* [Conventions](https://github.com/imshooter/SSI/wiki/Conventions)
* [Troubleshooting](https://github.com/imshooter/SSI/wiki/Troubleshooting)

## Testing

The `tests` folder holds a game mode for each library that has tests, written with `SSI\test`. Compile one with the root of this repository and the open.mp includes in the include path, then run it on a server that allows at least one bot and loads the plugins the library needs:

```bash
pawncc tests/bits.pwn -i. -i<open.mp includes>
```

The test prints every failed check and a summary, then closes the server.

## License

SSI is released under the [MIT License](LICENSE), apart from `SSI_Vehicle\model`. Its model data comes from y_vehicledata of YSI, so that file stays under the [Mozilla Public License 1.1](LICENSE-MPL), with the notice of YSI at its top.

## Thanks to

* [@Y-Less](https://github.com/Y-Less) for YSI, the model for the layout of this repository and for many of its interfaces, and for the vehicle data of y_vehicledata.
* [@IS4Code](https://github.com/IS4Code) for PawnPlus, whose tasks and `await` are the model of `SSI\async`.
* [@hreesang](https://github.com/hreesang) for samp-pp-dialogs, the model of `SSI_Extra\async-dialog`.
* [@Southclaws](https://github.com/Southclaws) for samp-object-loader, the idea `SSI_World\map-file` follows.
