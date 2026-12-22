#pragma once
#include "gfx.h"
#include "rail.h"

// Everything of the railway world on the screen.
typedef enum { MOOD_OK, MOOD_SCARED, MOOD_HAPPY, MOOD_DIZZY, MOOD_SAD } Mood;

extern const col COAT[N_ANIMALS][3];   // light, middle, dark

void view_level(int level, bool fast); // loads the pictures for R, call after rail_load(); fast: with the express
void view_no_express(void);            // makes room for the owl on the last screen
void view_map(int world);              // the world map with its road
void view_free(void);
void view_reset(void);                 // forget the movements of the round before
void view_play(int t, bool hints);     // the whole scene; hints: which button belongs to which switch
void view_back(int t);                 // only the background with the moving water
void view_event(RailEvent e, int train, int extra);
void view_flipped(int node);
void view_shake(int node);
void view_train(int animal, int type, int car, int x, int y, int dir, int scale, Mood m);  // (x, y) = on the rails
void view_head(int animal, int cx, int cy, int scale);
void view_star(int cx, int cy, int r, col c, col rim);
void view_little_star(int cx, int cy, bool full);
void view_badge(int ctl, int cx, int cy, bool hot);
int view_button_y(int ctl);            // where the real button is, next to the screen
void owl_load(void);
void owl_free(void);
void owl_draw(int cx, int cy, int pose, int t);

enum { P_SMOKE, P_SPARK, P_CONFETTI, P_HEART };
void fx_add(int kind, int x, int y, int vx, int vy, int life, col c);  // speed in 1/16 pixel per step
void fx_burst(int kind, int x, int y, int n, col c);
void fx_step(void);
void fx_draw(void);
void fx_clear(void);
