#!/bin/sh
# Builds and runs the tests of the NES emulator on this computer. Needs a C++ compiler.
# Usage: run.sh [folder for screenshots]
set -e
cd "$(dirname "$0")/.."
BUILD=$(mktemp -d)
trap 'rm -rf "$BUILD"' EXIT
FLAGS="-std=c++17 -O1 -g -Wall -fsanitize=address,undefined -fno-sanitize-recover=all"
SAVES="-DSAVE_AREA_SIZE=65536 -DGAME_SAVE_AREA_SIZE=1114112 -DROM_AREA_SIZE=5111808"
INCLUDES="-Isrc -Iassets -Isdk/tests/host -Isdk/src -Isdk/assets -Isdk/third_party"
ENGINE="sdk/src/engine/assets.cpp sdk/src/engine/batterysave.cpp sdk/src/engine/font.cpp sdk/src/engine/framebuffer.cpp sdk/src/engine/gamesave.cpp sdk/src/engine/image.cpp sdk/src/engine/sound.cpp sdk/src/engine/text.cpp sdk/src/engine/theme.cpp"

wait_all() {
    result=0
    for pid in "$@"; do
        wait "$pid" || result=1
    done
    return $result
}

${CXX:-c++} $FLAGS -Isrc -Isdk/src tests/nes_test.cpp src/nes/*.cpp -o "$BUILD/nes_test" &
PIDS="$!"
for file in ff ffunicode; do
    ${CC:-cc} -O1 -g -DFF_USE_MKFS=1 -c sdk/third_party/fatfs/$file.c -o "$BUILD/$file.o" &
    PIDS="$PIDS $!"
done
for file in drivers/sdcard engine/storage; do
    ${CXX:-c++} $FLAGS -DFF_USE_MKFS=1 $INCLUDES -c sdk/src/$file.cpp -o "$BUILD/$(basename $file).o" &
    PIDS="$PIDS $!"
done
${CXX:-c++} $FLAGS $SAVES -DFF_USE_MKFS=1 $INCLUDES -c tests/list_test.cpp -o "$BUILD/list_test.o" &
PIDS="$PIDS $!"
wait_all $PIDS
${CXX:-c++} $FLAGS "$BUILD/list_test.o" "$BUILD/sdcard.o" "$BUILD/storage.o" "$BUILD/ff.o" "$BUILD/ffunicode.o" -o "$BUILD/list_test"

"$BUILD/nes_test" > "$BUILD/nes.log" 2>&1 & PIDS="$!"
"$BUILD/list_test" > "$BUILD/list.log" 2>&1 & PIDS="$PIDS $!"
result=0
wait_all $PIDS || result=1
tail -n 3 "$BUILD/nes.log" "$BUILD/list.log"
[ $result = 0 ]
echo "All tests of the NES passed"

if [ -n "$1" ]; then
    mkdir -p "$1"
    "$BUILD/list_test" "$1"
fi
