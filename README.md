# NES for GameTiger

Plays NES games from the microSD card of the [GameTiger](https://github.com/codetiger/GameTiger) console, with its own emulator in `src/nes`. It is a program for the slot of the console: `nes.tiger` goes into the folder `apps` of the card, and the home screen shows it with its own name and icon.

The games go into the folder `roms` as `.nes` files. The program copies the chosen one into the flash behind itself, and saves the memory of cartridges with a battery in the folder `saves`. It needs firmware newer than v0.8.0.

## Building

```sh
git submodule update --init sdk
export PICO_SDK_PATH=/path/to/pico-sdk      # 2.3.1
./build.sh                                  # writes build/nes.tiger
sdk/tools/memory.sh build/gametiger_nes.elf 200
tests/run.sh                                # on the computer, with sanitizers
```

`build.sh` needs the Arm toolchain, CMake, and Python with Pillow and NumPy for the icons. A tag such as `v1.0.0` makes the workflow publish `nes.tiger` as a release.

## Parts

| Path | Contents |
|---|---|
| `src/nes` | The emulator: processor, picture, sound and cartridges |
| `src/screens/nesscreen.cpp` | The screen that runs a game, and its saves |
| `src/screens/nesgames.cpp` | Which files are NES games, and which cartridges work |
| `src/registry.cpp` | The program starts with the list of games from the SD card |
| `app.json`, `assets` | The name and icons for the home screen. `sdk/tools/icons.py` writes `assets/generated/listSprite.h` from `assets/icon.png`. |
| `sdk` | The engine of GameTiger, a submodule from [GameTiger-console/sdk](https://github.com/GameTiger-console/sdk) |

The tests play small games that `tests/nesrom.h` writes, so no game of others is needed.

## How it works

Copy `.nes` files to a folder called `roms` on the card. They have sound, and their saves end with `.nes.sav`, in the folder `saves`. Hold Select to leave a game.

The cartridge types (*mappers*) 0, 1, 2, 3, 4, 7, 11, 28, 34, 66, 71 and 206 work, which most games use. The program shows a message for all others. Games for the slower European consoles run too fast, and some of them do not start.

The emulator is in `src/nes`, and does not use any other part of the engine. It draws whole lines, with the scrolling and colors that were set when the line starts. So effects in the middle of a line are missing. To add a cartridge type, add it to `cartridge.cpp`: to the list `supported`, to `nesStartCartridge` and to `nesWriteCartridge`.

Its busiest functions run from the RAM (`OVERLAY_CODE`), which takes from the heap: `sdk/tools/memory.sh` in the CI checks that 220 KB stay free.

## License

MIT, see [LICENSE](LICENSE). The engine in `sdk` lists its components in `sdk/THIRD_PARTY.md`.
