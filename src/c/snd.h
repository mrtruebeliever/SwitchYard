#pragma once
#include <pebble.h>

typedef enum { S_CHUFF, S_CHUFF2, S_MENU, S_OK, S_FLIP, S_FLOP, S_LOCKED, S_WHISTLE, S_EXPRESS, S_GHOST, S_MOO, S_WRONG, S_CRASH,
               S_STAR1, S_STAR2, S_STAR3, S_WIN, S_LOSE, S_TITLE, S_HIGH, S_COUNT } Sfx;

extern uint8_t g_volume;   // 0 off .. 3 loud
extern bool g_vibes;

void sfx(Sfx s);           // a small sound never cuts off a big one
void snd_bell(int animal); // every station has its own bell
void snd_stop(void);
void buzz(int ms);
