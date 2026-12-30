#include "screens/registry.h"

#include "screens/cardgame.h"
#include "screens/romlistscreen.h"

static Screen *createList(ReturnCallback rcb, HighScoreCallback hscb, uint32_t highscore, uint8_t option) {
    return new RomListScreen(nesGames, rcb, hscb, highscore, option);
}

// The program starts with the list of games on the card
const ScreenInfo screenRegistry[] = {
    {NESSCREEN, "NES", "From SD card", 0, createList, 0, {}, false, 0xc0304c},
};
const uint8_t screenCount = 1, homeScreenCount = 1;

int8_t findScreen(uint8_t screenId) {
    return screenId == NESSCREEN ? 0 : -1;
}
