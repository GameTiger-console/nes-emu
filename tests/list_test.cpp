// Runs the list of NES games on the microSD card on a computer, with a simulated card and
// flash, and plays games that were written for the test. Includes the source files it needs.

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

// The test looks at the inside of the screens
#define private public
#define protected public
#include "engine/assets.cpp"
#include "engine/batterysave.cpp"
#include "engine/cardsave.cpp"
#include "engine/font.cpp"
#include "engine/framebuffer.cpp"
#include "engine/gamesave.cpp"
#undef HEADER_MAGIC
#include "engine/image.cpp"
#include "engine/romstore.cpp"
#include "engine/sound.cpp"
#include "engine/text.cpp"
#include "engine/theme.cpp"
#include "../src/screens/nesgames.cpp"
#include "../src/screens/nesscreen.cpp"
#include "screens/romlistscreen.cpp"
#include "../src/nes/apu.cpp"
#include "../src/nes/cartridge.cpp"
#include "../src/nes/cpu.cpp"
#include "../src/nes/nes.cpp"
#include "../src/nes/ppu.cpp"
#undef private
#undef protected

#define CHECK(condition) \
    do { if(!(condition)) { fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #condition); exit(1); } } while(0)

#include "gameflash.h"
#include "nesrom.h"
#include "simcard.h"
#include "testsettings.h"
#include "../src/registry.cpp"
#include "../src/icons.cpp"

// Replaces engine/common.cpp
timetype getTime() { return 0; }
uint16_t getTimeDiffMS(timetype start) { return 0; }
size_t getFreeMemory() { return 64 * 1024; }
static uint32_t testTime;
uint32_t time_us_32() { return testTime; }

#define CARD_SECTORS (64 * 2048)

static Display display;
static int exits;
static std::string folder;

static void onReturn(int8_t, uint8_t option) {
    CHECK(option == 1);
    exits++;
}

static void writeFile(const char *path, const std::vector<uint8_t> &data) {
    FIL file;
    UINT size;
    CHECK(f_open(&file, path, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK);
    CHECK(f_write(&file, data.data(), data.size(), &size) == FR_OK && size == data.size());
    CHECK(f_close(&file) == FR_OK);
}

static void formatCard(uint32_t sectors = CARD_SECTORS) {
    static uint8_t work[4096];
    MKFS_PARM format = {FM_FAT | FM_FAT32, 0, 0, 0, 0};
    card.insert(CARD_LARGE, sectors);
    CHECK(openStorage() == STORAGE_UNKNOWN_FORMAT);
    CHECK(f_mkfs("", &format, work, sizeof(work)) == FR_OK && openStorage() == STORAGE_READY);
}

static void show(RomListScreen &screen, const char *name) {
    screen.draw(&display);
    if(!folder.empty())
        display.save((folder + "/romlist-" + name + ".ppm").c_str());
}

static bool shows(RomListScreen &screen, const char *message) {
    screen.draw(&display);
    return screen.state == RomListScreen::MESSAGE && strcmp(screen.message, message) == 0;
}

static void press(RomListScreen &screen, uint8_t key) {
    screen.keyPressed(key);
    screen.keyReleased(key);
    screen.draw(&display);
}

static void select(RomListScreen &screen, const char *title) {
    CHECK(screen.state == RomListScreen::LIST);
    for (int i = 0; i < screen.count; i++)
        if(strcmp(screen.entries[i].title, title) == 0) {
            screen.selected = i;
            return;
        }
    CHECK(!"title is in the list");
}

// Returns how many steps the copy took
static int waitForCopy(RomListScreen &screen) {
    int steps = 0;
    for (; screen.state == RomListScreen::COPYING; steps++) {
        screen.update(17);
        screen.draw(&display);
    }
    return steps;
}

static void leaveGame(RomListScreen &screen) {
    CHECK(screen.state == RomListScreen::PLAYING);
    screen.keyPressed(KEY_SELECT);
    for (int i = 0; i < 100 && screen.state == RomListScreen::PLAYING; i++) {
        screen.update(17);
        screen.draw(&display);
        screen.keyDown(KEY_SELECT);
    }
    screen.keyReleased(KEY_SELECT);
    CHECK(screen.state == RomListScreen::LIST && !display.hasPicture());
}

static NesScreen *nesScreen(RomListScreen &screen) {
    return static_cast<NesScreen*>(screen.game);
}

static void testNes() {
    formatCard();
    CHECK(f_mkdir("/roms") == FR_OK);
    exits = 0;
    {
        RomListScreen empty(nesGames, onReturn, NULL, 0, 1);
        CHECK(shows(empty, "No NES games in the folder roms"));
    }
    // Counts its starts in the memory of the cartridge, and shows Select in the memory
    NesRom rom(0, 1, 0, 2);
    rom.code({0x78, 0xee, 0x05, 0x60}).waitFor(0x80).waitFor(0x80).setPicture(0x3f00).store(0x2007, 0x20).store(0x2001, 0x08);
    const int loop = rom.address();
    rom.code({0xe6, 0x20, 0x4c, loop & 0xff, loop >> 8});
    writeFile("/roms/Counter.nes", rom.file);
    writeFile("/roms/Other.gb", std::vector<uint8_t>(0x8000, 'O'));
    NesRom strange(5), stopped;
    writeFile("/roms/Strange.nes", strange.file);
    stopped.code({0x02});
    writeFile("/roms/Stopped.nes", stopped.file);
    writeFile("/roms/Short.nes", std::vector<uint8_t>(rom.file.begin(), rom.file.end() - 1));
    writeFile("/roms/Text.nes", std::vector<uint8_t>(100, 'a'));

    RomListScreen screen(nesGames, onReturn, NULL, 0, 1);
    CHECK(screen.count == 5);
    const char *problems[][2] = {{"Strange", "This kind of cartridge does not work yet"}, {"Short", "The file is incomplete"}, {"Text", "This is not a NES game"}};
    for (auto &problem : problems) {
        select(screen, problem[0]);
        press(screen, KEY_A);
        CHECK(shows(screen, problem[1]));
        press(screen, KEY_SELECT);
    }
    for (int start = 1; start <= 3; start++) {
        select(screen, "Counter");
        press(screen, KEY_A);
        waitForCopy(screen);
        for (int i = 0; i < 20; i++) {
            screen.update(17);
            screen.draw(&display);
        }
        NesScreen *game = nesScreen(screen);
        CHECK(game->nes != NULL && game->prgRam[5] == start && display.hasPicture());
        // The picture has its place, and nothing else is drawn except for the battery
        CHECK(display.getPixel(23, 100).value == 0 && display.getPixel(24, 0).value == 0xffff && display.getPixel(279, 239).value == 0xffff && display.getPixel(280, 100).value == 0);
        display.fillRect(Rect2(0, 0, 320, 240), REDCOLOR);
        CHECK(display.getPixel(279, 5).value == 0xffff && display.getPixel(280, 5).value == REDCOLOR.value);
        // Each key is one button
        const uint8_t bits[KEY_COUNT] = {16, 32, 64, 128, 1, 2, 8, 4};
        for (uint8_t key = 0; key < KEY_COUNT; key++) {
            screen.keyPressed(key);
            CHECK(game->buttons == bits[key]);
            screen.keyReleased(key);
            CHECK(game->buttons == 0);
        }
        // The sound keeps a steady distance
        int16_t samples[128];
        for (int i = 0, left = 0; i < 1200; i++) {
            screen.update(17);
            for (left += SAMPLE_RATE * 100 / 5973; left >= 128; left -= 128)
                mixSound(samples, 128);
        }
        CHECK(stream->isPlaying && abs((int)stream->getLevel() - SOUND_LEVEL) < 250);
        if(start == 1)
            show(screen, "nes");
        leaveGame(screen);
        CHECK(stream == NULL);
    }
    FIL file;
    CHECK(f_open(&file, "/saves/Counter.nes.sav", FA_READ) == FR_OK && f_size(&file) == 8192 && f_close(&file) == FR_OK);

    // A game that stops says so, and Select goes back
    select(screen, "Stopped");
    press(screen, KEY_A);
    waitForCopy(screen);
    for (int i = 0; i < 3; i++) {
        screen.draw(&display);
        screen.update(17);
    }
    CHECK(strcmp(nesScreen(screen)->errorText, "The game has crashed") == 0 && !display.hasPicture());
    show(screen, "crash");
    press(screen, KEY_SELECT);
    screen.update(17);
    CHECK(screen.state == RomListScreen::LIST && exits == 0);
}

// Usage: list_test [folder for screenshots]
int main(int argc, char **argv) {
    if(!freopen("/dev/null", "w", stdout))
        return 1;
    folder = argc > 1 ? argv[1] : "";
    testNes();
    fprintf(stderr, "NES games from the SD card passed\n");
    return 0;
}
