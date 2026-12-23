#include "snd.h"
#include "view.h"
#include "glance.h"
#include "player.h"

// Scenes: title, options, world map, a card with something new, the game, pause, the end of a level.

#define TICK_MS 33
#define SEC(s) ((int)((s) * 1000 / TICK_MS))

enum { SC_TITLE, SC_MAP, SC_CARD, SC_PLAY, SC_WIN, SC_LOSE };
static Window *s_window;
static Layer *s_layer;
static AppTimer *s_timer;
static int g_t, s_idle, s_scene, s_sub;       // g_t: ticks, s_sub: ticks in this scene
static bool s_paused, s_options;
static int s_pick, s_level;                   // chosen line in a menu; level 0..23, or ENDLESS + the world
static int s_wipe, s_next, s_next_level;      // the black circle that closes and opens
static uint32_t s_clock;
static int s_owed;                            // milliseconds of railway time still to play
static int s_gleam;                           // the score counter jumps
static bool s_record;
static int32_t s_road, s_road_to;             // the engine on the world map
static bool s_ride;
static Bmp s_logo;

// ---- saving ---------------------------------------------------------------
#define PK_SAVE 1
#define SAVE_VER 1
static struct { uint8_t ver, volume, vibes, easy, stars[N_LEVELS], open; int16_t high, high_easy; } s_save;

static void save_store(void) {
  s_save.volume = g_volume;
  s_save.vibes = g_vibes;
  persist_write_data(PK_SAVE, &s_save, sizeof(s_save));
}
static void save_load(void) {
  if (persist_read_data(PK_SAVE, &s_save, sizeof(s_save)) != (int)sizeof(s_save) || s_save.ver != SAVE_VER) {
    memset(&s_save, 0, sizeof(s_save));
    s_save.ver = SAVE_VER;
    s_save.volume = 2;
    s_save.vibes = 1;
  }
#ifdef GAME_OPEN
  s_save.open = N_LEVELS - 1;
#endif
  if (s_save.open >= N_LEVELS) s_save.open = N_LEVELS - 1;
  g_volume = s_save.volume & 3;
  g_vibes = s_save.vibes;
}
static int stars_all(void) {
  int n = 0;
  for (int i = 0; i < N_LEVELS; i++) n += s_save.stars[i];
  return n;
}

static uint32_t now_ms(void) {
  time_t s;
  uint16_t ms;
  time_ms(&s, &ms);
  return (uint32_t)s * 1000 + ms;
}

// ---------------------------------------------------------------------------
// Going from one scene to the next
// ---------------------------------------------------------------------------
static int road_at(int level) {   // how far along the road of its world the stop of this level is
  int d = 0;
  for (int i = 0; i <= level % 6; i++) d += R.len[i];
  return d * ONE;
}

static bool s_away;                                // a notification is over the game
static void enter(int scene, int level) {
  bool demo = s_scene == SC_TITLE;
  s_scene = scene;
  s_sub = 0;
  if (scene != SC_TITLE || !demo) s_pick = 0;    // the next demo leaves the menu alone
  s_paused = s_options = false;
  s_owed = 0;
  s_record = false;
  owl_free();
  if (scene == SC_TITLE) {
    static const uint8_t SHOW[4] = {4, 11, 14, 19};   // a plan of each world without signals plays by itself
    s_level = SHOW[rnd(s_save.open / 6 + 1)];
    rail_load(s_level, true, rand());
    view_reset();
    view_level(s_level, false);   // the logo needs the room
    if (g_t > 5) sfx(S_TITLE);
  } else if (scene == SC_MAP) {
    s_level = level;
    memset(&R, 0, sizeof(R));
    view_map(level / 6);
    s_road_to = road_at(level);
    s_road = s_ride ? level % 6 ? road_at(level - 1) : 0 : s_road_to;   // after a level the engine rides on to the next stop
    s_ride = false;
  } else {
    s_level = level;
    rail_load(level, s_save.easy, rand());
    view_reset();
    view_level(level, true);
    if (LEVEL[level].news && scene == SC_CARD) owl_load(); else { s_scene = SC_PLAY; s_paused = s_away; }
  }
}

static void go(int scene, int level) {
  if (s_wipe) return;
  s_wipe = 16;
  s_next = scene;
  s_next_level = level;
}

static void finish(bool won) {
  s_scene = won ? SC_WIN : SC_LOSE;
  s_sub = 0;
  s_pick = 0;
  view_no_express();
  owl_load();
  if (won) {
    int st = R.easy ? (R.mistakes == 0 ? 3 : R.mistakes <= 2 ? 2 : 1) : R.hearts;
    if (st > s_save.stars[s_level]) s_save.stars[s_level] = st;
    if (s_level >= s_save.open && s_save.open < N_LEVELS - 1) s_save.open = s_level + 1;
    sfx(S_WIN);
  } else if (R.endless) {
    int16_t *best = R.easy ? &s_save.high_easy : &s_save.high;
    if (R.score > *best) { *best = R.score; s_record = true; }
    sfx(s_record ? S_HIGH : S_LOSE);
  } else {
    sfx(S_LOSE);
  }
  save_store();
}

static void leave_game(void) {   // back to the map or the title; an endless ride counts, however it ends
  if (R.endless) {
    int16_t *best = R.easy ? &s_save.high_easy : &s_save.high;
    if (R.score > *best) { *best = R.score; save_store(); }
    go(SC_TITLE, 0);
  } else {
    go(SC_MAP, s_level);
  }
}

// ---------------------------------------------------------------------------
// The railway tells what happens
// ---------------------------------------------------------------------------
void rail_event(RailEvent e, int train, int extra) {
  view_event(e, train, extra);
  if (e == RE_FLIP) view_flipped(extra);
  if (e == RE_LOCKED) view_shake(extra);
  if (e == RE_ARRIVE) s_gleam = 10;
  if (s_scene == SC_TITLE) return;   // the title only shows
  switch (e) {
    case RE_SPAWN: sfx(R.tr[train].type & T_EXPRESS ? S_EXPRESS : R.tr[train].type & T_GHOST ? S_GHOST : S_WHISTLE); break;
    case RE_ARRIVE: snd_bell(R.tr[train].animal); buzz(20); break;
    case RE_WRONG: case RE_SPLIT: sfx(S_WRONG); buzz(90); break;
    case RE_CRASH: sfx(S_CRASH); buzz(140); break;
    case RE_FLIP: sfx(R.sw[extra] ? S_FLIP : S_FLOP); buzz(15); break;
    case RE_LOCKED: sfx(S_LOCKED); break;
    case RE_COW: sfx(S_MOO); break;
    default: break;
  }
}

// Nobody plays: every train gets its switch in time (title screen, and tests with GAME_TEST)
static void autopilot(void) {
  for (int c = 0; c < R.def->ctls; c++) {
    int n = R.def->ctl[c], best = 1 << 30, want = -1;
    if (R.def->node[n].kind == NODE_SIGNAL) {   // red while another train is near the crossing
      bool red = false;
      for (int k = 0; k < MAX_TRAINS; k++) {
        const Train *t = &R.tr[k];
        if (t->state != TR_RUN && t->state != TR_IN) continue;
        for (int i = 0; i < R.crosses; i++) for (int s = 0; s < 2; s++) {
          int mine = s ? R.cross[i].ea : R.cross[i].eb, other = s ? R.cross[i].eb : R.cross[i].ea, at = s ? R.cross[i].sb : R.cross[i].sa;
          bool behind_signal = R.def->edge[mine].from == n || (R.out[n][0] >= 0 && R.def->edge[R.out[n][0]].to == R.def->edge[mine].from);
          if (!behind_signal) continue;
          for (int q = 0; q < t->n; q++) if (t->hist[q] == other && t->s / ONE < at + 130) red = true;
          if (R.def->edge[t->hist[t->n - 1]].to == R.def->edge[other].from && R.def->edge[t->hist[t->n - 1]].to != n) red = true;
        }
      }
      if (R.sw[n] != red && g_t % 8 == 0) rail_flip(c);
      continue;
    }
    if (rail_on(n)) continue;
    for (int k = 0; k < MAX_TRAINS; k++) {
      const Train *t = &R.tr[k];
      if (t->state != TR_RUN) continue;
      int e = t->hist[t->n - 1], d = R.len[e] - t->s / ONE;
      for (int i = 0; i < 6; i++) {
        int m = R.def->edge[e].to, kd = R.def->node[m].kind;
        if (kd >= NODE_STATION) break;
        if (m == n) { if (d < best) { best = d; want = rail_want(t, n); } break; }
        e = kd == NODE_JUNCTION ? R.out[m][rail_want(t, m)] : R.out[m][0];
        d += R.len[e];
      }
    }
    if (want >= 0 && best < 60 && R.sw[n] != want) rail_flip(c);
  }
}

// ---------------------------------------------------------------------------
// Drawing: signs and menus over the scene
// ---------------------------------------------------------------------------
#define CREAM RGB(3, 3, 2)
#define NAVY RGB(0, 0, 1)
#define BLUE RGB(0, 1, 3)
#define YELLOW RGB(3, 3, 0)
#define ORANGE RGB(3, 1, 0)

static void panel(int y, int h, int w) {
  round_rect(CX - w / 2 - 2, y - 2, w + 4, h + 6, 12, BLACK);
  round_rect(CX - w / 2, y, w, h, 11, BLUE);
  round_rect(CX - w / 2 + 4, y + 4, w - 8, h - 8, 8, CREAM);
}

static void number(char *out, int v) { snprintf(out, 12, "%d", v); }

static void line_item(const char *s, int y, bool on, int w) {
  int push = on ? sin_s(g_t * 3000, 2) : 0;
  round_rect(CX - w / 2 - 2, y - 2, w + 4, 26, 11, BLACK);
  round_rect(CX - w / 2, y, w, 21, 10, on ? YELLOW : BLUE);
  hline(CX - w / 2 + 9, CX + w / 2 - 10, y + 2, on ? WHITE : RGB(1, 2, 3));
  dots_mid(s, CX + 1, y + 4, 2, on ? NAVY : WHITE);
  if (on) view_train(2, 0, 0, CX - w / 2 - 4 + push, y + 18, 0, 256, MOOD_HAPPY);
}

static const char *const HEART[] = {".##...##.", "####.####", "#########", "#########", ".#######.", "..#####..", "...###...", "....#...."};
static void heart(int cx, int cy, bool full) {
  for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (i || j) bits(HEART, 8, cx + i, cy + j, 1, BLACK);
  bits(HEART, 8, cx, cy, 1, full ? RGB(3, 0, 1) : RGB(1, 1, 1));
  if (full) rect(cx - 3, cy - 2, 2, 2, WHITE);
}

static void draw_hud(void) {
  char s[12];
  int y = ROUND ? 16 : 11, x = ROUND ? CX - 44 : 11;
  if (R.easy) {
    view_star(x + 4, y, 7, YELLOW, BLACK);
  } else {
    for (int i = 0; i < 3; i++) heart(x + i * 13, y, i < R.hearts);
  }
  number(s, R.endless ? (int)R.score : R.total - R.home);
  int w = dots_width(s, 2), r = ROUND ? CX + 54 : W - 6;
  txt(s, r - w / 2, y - 6 - (s_gleam > 5 ? 2 : 0), 2, s_gleam ? YELLOW : WHITE);
  // a little engine in front of the number
  int ex = r - w - 13;
  rect(ex - 9, y - 6, 9, 12, BLACK); rect(ex - 1, y - 2, 11, 8, BLACK); rect(ex + 4, y - 6, 4, 5, BLACK); rect(ex - 10, y + 5, 21, 3, BLACK);
  rect(ex - 8, y - 5, 7, 9, ORANGE); rect(ex - 1, y - 1, 10, 5, ORANGE); rect(ex + 5, y - 5, 2, 4, YELLOW); rect(ex - 6, y - 3, 3, 3, WHITE);
  for (int i = 0; i < 3; i++) rect(ex - 8 + i * 6, y + 4, 4, 3, RGB(2, 2, 2));
}

static void level_name(char *s, int level) { s[0] = '1' + level / 6; s[1] = '-'; s[2] = '1' + level % 6; s[3] = 0; }

static void draw_title(void) {
  view_play(g_t, false);
  if (!s_logo.data) bmp_load(&s_logo, RESOURCE_ID_LOGO);
  int drop = s_sub < 12 ? (12 - s_sub) * (12 - s_sub) : s_sub < 20 ? sin_s((s_sub - 12) * 8192, 3) : 0;
  spr(&s_logo, 0, 0, 176, 70, CX, (ROUND ? 54 : 40) - drop, 256, false, 0);
  if (s_scene != SC_TITLE || s_wipe == 9) bmp_free(&s_logo);
  static const char *const ITEM[3] = {"PLAY", "ENDLESS", "OPTIONS"};
  if (s_options) return;
  for (int i = 0; i < 3; i++) line_item(ITEM[i], H - (ROUND ? 122 : 92) + i * 30, i == s_pick, 124);
}

static void draw_options(void) {
  char s[4][16];
  static const char *const VOL[4] = {"SOUND: OFF", "SOUND: 1", "SOUND: 2", "SOUND: 3"};
  darken(0, H);
  strcpy(s[0], s_save.easy ? "EASY: ON" : "EASY: OFF");
  strcpy(s[1], VOL[g_volume & 3]);
  strcpy(s[2], g_vibes ? "BUZZ: ON" : "BUZZ: OFF");
  strcpy(s[3], "BACK");
  int y = H / 2 - 74;
  for (int i = 0; i < 4; i++) line_item(s[i], y + i * 31, i == s_pick, 140);
  if (s_pick == 0) {
    txt(s_save.easy ? "SLOW TRAINS" : "THREE HEARTS", CX, y + 128, 2, WHITE);
    txt(s_save.easy ? "NO HEARTS LOST" : "PER LEVEL", CX, y + 146, 2, WHITE);
  }
}

static void draw_map(void) {
  static const char *const NAME[4] = {"MEADOW", "SEASIDE", "MOUNTAINS", "NIGHT CITY"};
  int w = s_level / 6;
  const MapDef *m = &MAP[w];
  char s[12];
  view_back(g_t);
  for (int i = 0; i < 6; i++) {
    int l = w * 6 + i, x = m->stop[i][0], y = m->stop[i][1];
    bool open = l <= s_save.open, now = l == s_level;
    int r = now ? 14 + abs(sin_s(g_t * 1500, 2)) : 12;
    ell(x, y + 2, r + 2, r + 2, BLACK);
    ell(x, y, r, r, WHITE);
    ell(x, y, r - 3, r - 3, !open ? RGB(2, 2, 2) : s_save.stars[l] ? RGB(0, 2, 0) : RGB(3, 0, 0));
    if (open) {
      number(s, i + 1);
      dots_mid(s, x + 1, y - 6, 2, WHITE);
    } else {   // a padlock
      ell(x, y - 3, 4, 4, BLACK); ell(x, y - 3, 2, 2, RGB(2, 2, 2)); rect(x - 5, y - 2, 11, 8, BLACK); rect(x, y, 1, 3, WHITE);
    }
    if (open) for (int k = 0; k < 3; k++) view_little_star(x - 11 + k * 11, y + 17 + (k == 1 ? 2 : 0), k < s_save.stars[l]);
  }
  // the engine rides along the road
  int e = 0, x, y, x2, y2;
  int32_t p = s_road;
  while (e < 6 && p >= R.len[e] * ONE) p -= R.len[e++] * ONE;
  rail_at(e, p, &x, &y);
  rail_at(e, p < 6 * ONE ? p + 6 * ONE : p - 6 * ONE, &x2, &y2);
  int d = p < 6 * ONE ? rail_dir(x2 - x, y2 - y) : rail_dir(x - x2, y - y2);
  bool rides = s_road != s_road_to;
  if (s_road > s_road_to) d = (d + 16) & 31;
  view_train(w == 0 ? 5 : w == 1 ? 0 : w == 2 ? 2 : 1, 0, 0, x / 16, y / 16 - (rides ? 0 : 19) - (rides && g_t / 3 & 1), rides ? d : 0, 256, rides ? MOOD_OK : MOOD_HAPPY);
  fx_draw();
  int ty = ROUND ? 14 : 4, tw = dots_width(NAME[w], 2) + 22;
  round_rect(CX - tw / 2 - 2, ty - 2, tw + 4, 26, 11, BLACK);
  round_rect(CX - tw / 2, ty, tw, 21, 10, ORANGE);
  dots_mid(NAME[w], CX + 1, ty + 4, 2, WHITE);
  snprintf(s, sizeof(s), "%d/%d", stars_all(), N_LEVELS * 3);
  int sw = dots_width(s, 2), sx = ROUND ? CX + 8 : W - sw / 2 - 6, sy = ROUND ? 43 : 34;
  view_little_star(sx - sw / 2 - 9, sy + 7, true);
  txt(s, sx, sy, 2, WHITE);
}

static void draw_card(void) {
  static const char *const WHAT[9][2] = {{"", ""}, {"PRESS TO TURN", "THE SWITCH"}, {"ONE BUTTON", "FOR EACH SWITCH"}, {"WAIT FOR THE", "RED TAIL LIGHT"},
    {"WRONG WAY? IT", "COMES BACK HERE"}, {"TRAINS FROM", "TWO TUNNELS"}, {"RED: WAIT", "GREEN: GO"}, {"THE EXPRESS", "IS VERY FAST"}, {"A GHOST! WHAT", "COLOR WAS IT?"}};
  int n = LEVEL[s_level].news, h = ROUND ? 112 : 116, slide = s_sub < 10 ? (10 - s_sub) * (10 - s_sub) * 2 : 0, y = H / 2 - h / 2 + 8 + slide, w = ROUND ? 212 : 194, t = g_t;
  int x = CX + 38, py = y + 46;
  view_play(t, false);
  darken(0, H);
  panel(y, h, w);
  owl_draw(CX - w / 2 + 38, y + 24, 0, t);
  switch (n) {
    case NEW_SWITCH: view_badge(0, x, py - 14 - (t / 10 & 1) * 3, t / 10 & 1); break;
    case NEW_THREE: for (int i = 0; i < 3; i++) view_badge(i, x - 26 + i * 26, py - 10 - (t / 8 % 3 == i) * 4, t / 8 % 3 == i); break;
    case NEW_LONG: case NEW_EXPRESS: case NEW_GHOST: {
      int type = n == NEW_LONG ? T_LONG : n == NEW_EXPRESS ? T_EXPRESS : T_GHOST, a = n == NEW_LONG ? 0 : n == NEW_EXPRESS ? 3 : t / 40 % 3 ? N_ANIMALS : 1, bob = t / 4 & 1;
      int x0 = x + (n == NEW_LONG ? 34 : 18) + (n == NEW_EXPRESS ? sin_s(t * 2600, 8) : 0);
      g_veil = a == N_ANIMALS;
      for (int c = n == NEW_LONG ? 3 : 1; c >= 0; c--) view_train(a, type, c, x0 - c * 23, py - ((bob + c) & 1), 0, 256, MOOD_OK);
      g_veil = false;
      if (n == NEW_LONG) ell_o(x0 - 82, py - 6, 5, 5, t / 6 & 1 ? RGB(3, 0, 0) : RGB(3, 2, 2), BLACK);
      break;
    }
    case NEW_LOOP: {
      ell(x, py - 12, 28, 18, BLACK); ell(x, py - 12, 26, 16, RGB(3, 2, 1)); ell(x, py - 12, 17, 8, BLACK); ell(x, py - 12, 15, 6, CREAM);
      int32_t a = -t * 900;
      view_train(5, 0, 0, x + cos_s(a, 22), py - 10 + sin_s(a, 12), (((-a) >> 11) * -1 + 24) & 31, 200, MOOD_OK);
      break;
    }
    case NEW_TWO: for (int i = 0; i < 2; i++) { view_head(i ? 2 : 0, x - 18 + i * 36, py - 14 - (t / 8 % 2 == i) * 5, 330); } break;
    case NEW_SIGNAL: {
      bool red = t / 24 & 1;
      round_rect(x - 27, py - 26, 54, 27, 9, BLACK); round_rect(x - 25, py - 24, 50, 23, 8, RGB(1, 1, 1));
      ell(x - 12, py - 13, 8, 8, red ? RGB(3, 0, 0) : RGB(1, 0, 0)); ell(x + 12, py - 13, 8, 8, red ? RGB(0, 1, 0) : RGB(0, 3, 0));
      break;
    }
  }
  for (int i = 0; i < 2; i++) {
    int k = dots_width(WHAT[n][i], 2) > w - 12 ? 1 : 2;
    dots_mid(WHAT[n][i], CX, y + h - 48 + i * 18 + (k == 1 ? 4 : 0), k, i ? NAVY : ORANGE);
  }
}

static void draw_end(void) {
  char s[24];
  bool won = s_scene == SC_WIN;
  int h = won ? 116 : R.endless ? 126 : 112, w = 172, slide = s_sub < 10 ? (10 - s_sub) * (10 - s_sub) * 3 : 0, y = H / 2 - h / 2 + 10 + slide;
  view_play(g_t, false);
  darken(0, H);
  panel(y, h, w);
  if (won) {
    int st = R.easy ? (R.mistakes == 0 ? 3 : R.mistakes <= 2 ? 2 : 1) : R.hearts;
    owl_draw(CX, y - 14, 1, g_t);
    level_name(s, s_level);
    dots_mid(s_level == N_LEVELS - 1 ? "ALL HOME!" : "WELL DONE!", CX, y + 18, 2, ORANGE);
    for (int k = 0; k < 3; k++) {
      int age = s_sub - 14 - k * 11, r = age < 0 ? 0 : age < 6 ? 8 + age * 3 : age < 9 ? 24 - (age - 5) * 2 : 17;
      int x = CX - 46 + k * 46, yy = y + 60 - (k == 1 ? 5 : 0);
      view_star(x, yy, 16, RGB(2, 2, 2), RGB(1, 1, 1));
      if (k < st && r) view_star(x, yy, r, YELLOW, NAVY);
    }
  } else {
    owl_draw(CX, y - 14, s_record ? 1 : 2, g_t);
    dots_mid(R.endless ? s_record ? "NEW RECORD!" : "THE END" : "OH NO!", CX, y + 18, 2, ORANGE);
    if (R.endless) {
      number(s, R.score);
      dots_mid(s, CX, y + 38, 5, BLUE);
      snprintf(s, sizeof(s), "BEST %d", R.easy ? s_save.high_easy : s_save.high);
      dots_mid(s, CX, y + 77, 2, NAVY);
    } else {
      for (int i = 0; i < 3; i++) heart(CX - 22 + i * 22, y + 46, false);
      dots_mid("TRY AGAIN!", CX, y + 60, 2, NAVY);
    }
  }
  fx_draw();
  if (s_sub > 24) {   // SELECT goes on
    round_rect(CX - 40, y + h - 28, 80, 20, 9, g_t / 10 & 1 ? YELLOW : RGB(3, 2, 0));
    dots_mid(won ? "NEXT" : "AGAIN", CX + 1, y + h - 25, 2, NAVY);
  }
}

static void draw_pause(void) {
  static const char *const ITEM[3] = {"GO ON", "AGAIN", "MAP"};
  darken(0, H);
  txt("PAUSE", CX, H / 2 - 74, 3, WHITE);
  for (int i = 0; i < 3; i++) line_item(R.endless && i == 2 ? "STOP" : ITEM[i], H / 2 - 38 + i * 32, i == s_pick, 124);
}

static void layer_update(Layer *layer, GContext *ctx) {
#ifdef GAME_PERF
  static int sum, frames;
  uint32_t t0 = now_ms();
#endif
  if (!gfx_begin(ctx)) return;
  switch (s_scene) {
    case SC_TITLE: draw_title(); break;
    case SC_MAP: draw_map(); break;
    case SC_CARD: draw_card(); break;
    case SC_PLAY:
      view_play(g_t, s_sub < SEC(4.5) && !s_paused);
      draw_hud();
      if (s_sub < SEC(1.8) && !s_paused) {
        char s[12];
        level_name(s, s_level);
        int x = s_sub < 8 ? CX - (8 - s_sub) * (8 - s_sub) * 4 : s_sub > SEC(1.8) - 8 ? CX + (s_sub - SEC(1.8) + 8) * (s_sub - SEC(1.8) + 8) * 4 : CX;
        txt(R.endless ? "GO!" : s, x, H / 2 - 14, 4, YELLOW);
      }
      break;
    default: draw_end(); break;
  }
  if (s_paused) draw_pause();
  if (s_options) draw_options();
  if (s_wipe) {
    int k = s_wipe > 8 ? s_wipe - 8 : 8 - s_wipe;
    iris(CX, H / 2, k * (ROUND ? 18 : 20));
  }
  gfx_end(ctx);
#ifdef GAME_PERF
  sum += now_ms() - t0;
  if (++frames == 100) {
    APP_LOG(APP_LOG_LEVEL_INFO, "scene %d level %d: %d ms to draw, heap free %d", s_scene, s_level, sum / 100, (int)heap_bytes_free());
    sum = frames = 0;
  }
#endif
}

// Drawing takes long: the sound must not run dry meanwhile.
static void layer_paint(Layer *layer, GContext *ctx) {
  player_poll();
  layer_update(layer, ctx);
  player_poll();
}

// ---------------------------------------------------------------------------
// The clock
// ---------------------------------------------------------------------------
static void chuff(void) {   // the rhythm follows the trains
  static int beat, k;
  int on = 0;
  for (int i = 0; i < MAX_TRAINS; i++) if (R.tr[i].state == TR_RUN && !R.tr[i].waiting && R.tr[i].v > on) on = R.tr[i].v;
  beat += on;
  if (beat < 13 * ONE) return;
  beat = 0;
  sfx(++k & 1 ? S_CHUFF : S_CHUFF2);
}

static void tick(void *ctx) {
  uint32_t start = now_ms();
  int ms = s_clock ? (int)(start - s_clock) : TICK_MS;
  s_clock = start;
  s_timer = NULL;
  s_idle++;
  g_t++;
  if (s_gleam) s_gleam--;
  if (s_wipe) {
    s_wipe--;
    if (s_wipe == 8) enter(s_next, s_next_level);
  }
  if (!s_paused && !s_options) {
    s_sub++;
    fx_step();
    if (s_scene == SC_PLAY || s_scene == SC_TITLE) {
#ifdef GAME_FAST
      s_owed += 3 * TICK_MS;
#endif
      s_owed += clamp(ms, 0, 120);   // real time decides how far the trains go
      for (; s_owed >= STEP_MS && s_scene != SC_WIN && s_scene != SC_LOSE; s_owed -= STEP_MS) {
        if (s_scene == SC_TITLE) autopilot();
#ifdef GAME_TEST
        else autopilot();
#endif
        rail_step();
        if (R.over && s_scene == SC_PLAY && s_sub > 0) {
          static int wait;
          if (++wait > (R.won ? 14 : 44)) { wait = 0; finish(R.won); }
        }
        if (R.over && s_scene == SC_TITLE && !s_wipe) go(SC_TITLE, 0);
      }
      if (s_scene == SC_PLAY && !R.over) chuff();
    }
    if (s_scene == SC_WIN) {
      int st = R.easy ? (R.mistakes == 0 ? 3 : R.mistakes <= 2 ? 2 : 1) : R.hearts, k = (s_sub - 17) / 11;
      if (s_sub >= 17 && (s_sub - 17) % 11 == 0 && k < st) {
        fx_burst(P_SPARK, CX - 46 + k * 46, H / 2 + 10, 10, YELLOW);
        if (k) { sfx(S_STAR1 + k); buzz(30); }
      }
      if (s_sub % 26 == 5) fx_burst(P_CONFETTI, 30 + rnd(W - 60), 40 + rnd(50), 14, 0);
    }
    if (s_record && s_scene == SC_LOSE && s_sub % 26 == 5) fx_burst(P_CONFETTI, 30 + rnd(W - 60), 40 + rnd(50), 14, 0);
    if (s_scene == SC_MAP && !s_wipe && s_road != s_road_to) {
      int32_t d = s_road_to - s_road, v = clamp(ms, 0, 100) * 170 * ONE / 1000;
      s_road += abs(d) <= v ? d : d > 0 ? v : -v;
      if (g_t % 5 == 0) sfx(g_t / 5 & 1 ? S_CHUFF : S_CHUFF2);
    }
#ifdef GAME_TEST
    if (s_scene == SC_CARD && s_sub > 50) { s_scene = SC_PLAY; s_sub = 0; owl_free(); }
    if (s_scene == SC_WIN && s_sub > 60) {
      APP_LOG(APP_LOG_LEVEL_INFO, "level %d: hearts %d, heap free %d", s_level + 1, R.hearts, (int)heap_bytes_free());
      go(SC_CARD, (s_level + 1) % N_LEVELS);
    }
    if (s_scene == SC_LOSE && s_sub > 60) { APP_LOG(APP_LOG_LEVEL_INFO, "level %d LOST, score %d", s_level + 1, (int)R.score); go(SC_CARD, (s_level + 1) % N_LEVELS); }
#endif
  }
  if (s_scene == SC_PLAY && !s_paused && g_t % 60 == 0) light_enable_interaction();
  layer_mark_dirty(s_layer);
#ifndef GAME_TEST
  if (s_idle > SEC(s_scene == SC_PLAY && !s_paused ? 420 : 150)) { window_stack_pop_all(true); return; }   // nobody there: save the battery
#endif
  s_timer = app_timer_register(clamp(TICK_MS - (int)(now_ms() - start), 2, TICK_MS), tick, NULL);
}

// ---------------------------------------------------------------------------
// Buttons and touch
// ---------------------------------------------------------------------------
static void choose(void) {   // the chosen line of the menu that is on the screen
  sfx(S_OK);
  if (s_paused) {
    if (s_pick == 0) s_paused = false;
    else if (s_pick == 1) { if (R.endless) { int16_t *b = R.easy ? &s_save.high_easy : &s_save.high; if (R.score > *b) *b = R.score; save_store(); } go(SC_PLAY, s_level); }
    else leave_game();
  } else if (s_options) {
    if (s_pick == 0) s_save.easy = !s_save.easy;
    if (s_pick == 1) { g_volume = (g_volume + 1) & 3; sfx(S_WHISTLE); }
    if (s_pick == 2) { g_vibes = !g_vibes; buzz(60); }
    if (s_pick == 3) { s_options = false; s_pick = 2; }
    save_store();
  } else if (s_scene == SC_TITLE) {
    if (s_pick == 0) {
      int l = 0;   // the first level without a star, or the last one that is open
      while (l < s_save.open && s_save.stars[l]) l++;
      go(SC_MAP, l);
    }
    if (s_pick == 1) go(SC_PLAY, ENDLESS + rnd(s_save.open / 6 + 1));
    if (s_pick == 2) { s_options = true; s_pick = 0; }
  }
}

static void to_level(int l) {   // on the world map
  if (s_wipe) return;
  if (l < 0 || l > s_save.open) { sfx(S_LOCKED); return; }
  sfx(S_MENU);
  if (l / 6 != s_level / 6) { go(SC_MAP, l); return; }
  s_level = l;
  s_road_to = road_at(l);
}

static void next_after_win(void) {
  if (s_level == N_LEVELS - 1) go(SC_TITLE, 0); else { s_ride = true; go(SC_MAP, s_level + 1); }
}

static int button_ctl(ButtonId b) {   // which switch belongs to this button
  int k = b == BUTTON_ID_UP ? 0 : b == BUTTON_ID_SELECT ? 1 : 2, n = R.def->ctls;
  return n == 1 ? 0 : n == 2 ? (k == 0 ? 0 : k == 2 ? 1 : -1) : k;
}

static void raw_down(ClickRecognizerRef r, void *ctx) {
  ButtonId b = click_recognizer_get_button_id(r);
  int step = b == BUTTON_ID_UP ? -1 : b == BUTTON_ID_DOWN ? 1 : 0;
  s_idle = 0;
  if (s_wipe > 4) return;
  if (s_paused || s_options || s_scene == SC_TITLE) {
    int n = s_options ? 4 : 3;
    if (!step) { choose(); return; }
    s_pick = (s_pick + step + n) % n;
    sfx(S_MENU);
    return;
  }
  switch (s_scene) {
    case SC_MAP:
      if (step) to_level(s_level + step); else { sfx(S_OK); go(SC_CARD, s_level); }
      break;
    case SC_CARD:
      if (s_sub < 12) break;
      sfx(S_OK);
      s_scene = SC_PLAY;
      s_sub = 0;
      owl_free();
      break;
    case SC_PLAY: rail_flip(button_ctl(b)); break;
    default:
      if (s_sub < 24) break;
      sfx(S_OK);
      if (s_scene == SC_WIN) next_after_win(); else go(SC_PLAY, s_level);
      break;
  }
}
static void raw_up(ClickRecognizerRef r, void *ctx) {}

static void back_click(ClickRecognizerRef r, void *ctx) {
  s_idle = 0;
  if (s_wipe) return;
  if (s_options) { s_options = false; s_pick = 2; save_store(); return; }
  if (s_paused) { leave_game(); return; }
  switch (s_scene) {
    case SC_TITLE: window_stack_pop(true); break;
    case SC_MAP: go(SC_TITLE, 0); break;
    case SC_CARD: go(SC_MAP, s_level); break;
    case SC_PLAY: s_paused = true; s_pick = 0; snd_stop(); break;
    case SC_WIN: next_after_win(); break;
    default: if (R.endless) go(SC_TITLE, 0); else go(SC_MAP, s_level); break;
  }
}

static void click_config(void *ctx) {
  window_raw_click_subscribe(BUTTON_ID_UP, raw_down, raw_up, NULL);
  window_raw_click_subscribe(BUTTON_ID_SELECT, raw_down, raw_up, NULL);
  window_raw_click_subscribe(BUTTON_ID_DOWN, raw_down, raw_up, NULL);
  window_single_click_subscribe(BUTTON_ID_BACK, back_click);
}

// The panel can report the wrong height near the left edge, so nothing listens there.
static void touch_handler(const TouchEvent *e, void *ctx) {
  s_idle = 0;
  if (e->type != TouchEvent_Touchdown || e->x < 46 || s_wipe > 4) return;
  light_enable_interaction();
  int x = e->x, y = e->y;
  if (s_paused || s_options || s_scene == SC_TITLE) {
    int y0 = s_paused ? H / 2 - 38 : s_options ? H / 2 - 74 : H - (ROUND ? 122 : 92), dy = s_paused ? 32 : s_options ? 31 : 30, n = s_options ? 4 : 3;
    if (y < y0 - 4 || (y - y0 + 4) / dy >= n || x > W - 24) return;
    s_pick = (y - y0 + 4) / dy;
    choose();
    return;
  }
  switch (s_scene) {
    case SC_MAP:
      for (int i = 0; i < 6; i++) {
        int dx = x - MAP[s_level / 6].stop[i][0], dy = y - MAP[s_level / 6].stop[i][1], l = s_level / 6 * 6 + i;
        if (dx * dx + dy * dy > 20 * 20) continue;
        if (l == s_level && s_road == s_road_to) { sfx(S_OK); go(SC_CARD, l); } else to_level(l);
        return;
      }
      break;
    case SC_CARD:
      if (s_sub < 12) break;
      s_scene = SC_PLAY;
      s_sub = 0;
      owl_free();
      break;
    case SC_PLAY: {
      int best = 38 * 38, c = -1;   // the switch (or its sign) closest to the finger
      for (int i = 0; i < R.def->ctls; i++) {
        const NodeDef *n = &R.def->node[R.def->ctl[i]];
        int a = (x - n->x) * (x - n->x) + (y - n->y) * (y - n->y), dx = x - R.def->badge[i][0], dy = y - R.def->badge[i][1], b = dx * dx + dy * dy;
        if (b < a) a = b;
        if (a < best) { best = a; c = i; }
      }
      if (c >= 0) rail_flip(c);
      break;
    }
    default:
      if (s_sub < 24 || y < H / 2) break;
      sfx(S_OK);
      if (s_scene == SC_WIN) next_after_win(); else go(SC_PLAY, s_level);
      break;
  }
}

static void focus_handler(bool in_focus) {
  s_away = !in_focus;
  if (in_focus) { s_clock = 0; return; }
  if (s_scene == SC_PLAY && !s_paused) { s_paused = true; s_pick = 0; }
  snd_stop();
}

// ---- app ------------------------------------------------------------------
static void init(void) {
  srand(time(NULL));
  save_load();
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_click_config_provider(s_window, click_config);
  Layer *root = window_get_root_layer(s_window);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, layer_paint);
  layer_add_child(root, s_layer);
#if defined(GAME_TEST) && !defined(GAME_LEVEL)
#define GAME_LEVEL 1
#endif
#ifdef GAME_LEVEL
  enter(SC_CARD, GAME_LEVEL - 1);
#else
  enter(SC_TITLE, 0);
#endif
  app_focus_service_subscribe(focus_handler);
  touch_service_subscribe(touch_handler, NULL);
  window_stack_push(s_window, true);
  s_timer = app_timer_register(TICK_MS, tick, NULL);
  sfx(S_TITLE);
}
// The line under the name in the app menu.
static void glance_update(void) {
  char b[40] = "";
  int stars = 0, left = 0;
  for (int i = 0; i < N_LEVELS; i++) { stars += s_save.stars[i]; left += !s_save.stars[i]; }
  int high = s_save.easy ? s_save.high_easy : s_save.high;
  if (high && (!left || !stars)) snprintf(b, sizeof(b), "Endless: %d", high);
  else if (stars) snprintf(b, sizeof(b), "%d/%d stars", stars, N_LEVELS * 3);
  glance_set(b);
}

static void deinit(void) {
  player_end();
  if (s_timer) app_timer_cancel(s_timer);
  touch_service_unsubscribe();
  app_focus_service_unsubscribe();
  if (R.def && R.endless && s_scene == SC_PLAY) {
    int16_t *best = R.easy ? &s_save.high_easy : &s_save.high;
    if (R.score > *best) *best = R.score;
  }
  save_store();
  glance_update();
  view_free();
  bmp_free(&s_logo);
  layer_destroy(s_layer);
  window_destroy(s_window);
}
int main(void) { init(); app_event_loop(); deinit(); }
