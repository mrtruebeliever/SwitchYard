#include "view.h"
#include "art.h"

#define ACROSS(r, n) ((r) % (n))
static Bmp s_bg, s_engine, s_express, s_wagon, s_animals, s_station, s_hill, s_cow, s_owl;
static col s_pal_engine[N_ANIMALS + 1][16], s_pal_express[N_ANIMALS + 1][16], s_pal_wagon[N_ANIMALS + 1][16], s_pal_station[N_ANIMALS][16];
static uint8_t s_world, s_wet[2], s_wets;
static int s_road_len;

const col COAT[N_ANIMALS][3] = {
  {RGB(3, 3, 2), RGB(3, 3, 0), RGB(3, 2, 0)}, {RGB(1, 3, 1), RGB(0, 3, 0), RGB(0, 1, 0)}, {RGB(3, 2, 3), RGB(3, 1, 2), RGB(2, 0, 1)},
  {RGB(1, 2, 3), RGB(0, 1, 3), RGB(0, 0, 2)}, {RGB(3, 1, 3), RGB(2, 0, 3), RGB(1, 0, 2)}, {RGB(3, 2, 1), RGB(3, 1, 0), RGB(2, 0, 0)},
};
static const col GHOST_COAT[3] = {RGB(3, 3, 3), RGB(2, 3, 3), RGB(1, 2, 3)};

// ---------------------------------------------------------------------------
// Pictures
// ---------------------------------------------------------------------------
static void dye(const Bmp *b, const col *coat, col *out) {   // the three key colours become this coat
  for (int i = 0; i < 16; i++) {
    col c = b->pal[i];
    out[i] = c == RGB(3, 0, 3) ? coat[0] : c == RGB(2, 0, 2) ? coat[1] : c == RGB(1, 0, 1) ? coat[2] : c;
  }
}

void view_free(void) {
  Bmp *all[] = {&s_bg, &s_engine, &s_express, &s_wagon, &s_animals, &s_station, &s_hill, &s_cow, &s_owl};
  for (unsigned i = 0; i < ARRAY_LENGTH(all); i++) bmp_free(all[i]);
}

static void load_background(int w, bool flip) {
  static const uint32_t RES[4] = {RESOURCE_ID_WORLD0, RESOURCE_ID_WORLD1, RESOURCE_ID_WORLD2, RESOURCE_ID_WORLD3};
  view_free();   // first make room: this is the big one
  s_world = w;
  bmp_load(&s_bg, RES[w]);
  if (!s_bg.data) return;
  uint8_t *d = (uint8_t *)s_bg.data;
  memcpy(d + (H - 1) * s_bg.stride, d + (H - 2) * s_bg.stride, s_bg.stride);   // that row only listed the colours
  if (flip) {
    for (int y = 0; y < H; y++, d += s_bg.stride) {
      for (int a = 0, b = W / 2 - 1; a < b; a++, b--) { uint8_t t = d[a]; d[a] = d[b] >> 4 | d[b] << 4; d[b] = t >> 4 | t << 4; }
    }
  }
}

static bool wet_at(int x, int y) {
  if (x < 0 || y < 0 || x >= W || y >= H) return false;
  col c = s_bg.pal[get4(&s_bg, x, y)];
  for (int i = 0; i < 3; i++) if (WATER[s_world][i] && c == WATER[s_world][i]) return true;
  return false;
}

static void blob(int cx, int cy, int r, int idx) {
  for (int y = -r; y <= r; y++) {
    for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r / 2) put4(&s_bg, cx + x, cy + y, idx);
  }
}

// Gravel, sleepers and rails, and a wooden bridge wherever there is water below
static void bake_tracks(int edges) {
  static uint8_t wet[MAX_POINTS / 8 + 1];
  int k[8], n = R.first[edges];
  for (int i = 0; i < 8; i++) k[i] = near4(&s_bg, TRACK[s_world][i]);
  memset(wet, 0, sizeof(wet));
  for (int i = 0; i < n; i++) {
    int x = R.pt[i].x / 16, y = R.pt[i].y / 16;
    if (wet_at(x, y) || wet_at(x - 4, y) || wet_at(x + 4, y)) wet[i >> 3] |= 1 << (i & 7);
  }
#define WET(i) (wet[(i) >> 3] >> ((i) & 7) & 1)
  for (int i = 0; i < n; i++) if (WET(i)) blob(R.pt[i].x / 16 + 1, R.pt[i].y / 16 + 5, 7, k[7]);
  for (int pass = 0; pass < 4; pass++) {
    for (int e = 0; e < edges; e++) {
      for (int i = R.first[e]; i < R.first[e + 1]; i++) {
        int j = i + 1 < R.first[e + 1] ? i + 1 : i, h = j == i ? i - 1 : i;
        int x = R.pt[i].x, y = R.pt[i].y, dx = R.pt[j].x - R.pt[h].x, dy = R.pt[j].y - R.pt[h].y;   // length 48
        bool b = WET(i);
        if (pass == 0) blob(x / 16, y / 16, b ? 8 : 7, k[b ? 6 : 1]);
        if (pass == 1) blob(x / 16, y / 16, 6, k[b ? 5 : 0]);
        if (pass == 2 && (b || (i & 1))) {
          int r = b ? 24 : 20;   // quarter pixels
          for (int q = -r; q <= r; q += 2) {
            int px = (x + (b ? 0 : dx / 6) - dy * q / 12) / 16, py = (y + (b ? 0 : dy / 6) + dx * q / 12) / 16;
            put4(&s_bg, px, py, k[2]);
            if (!b) put4(&s_bg, px + (abs(dx) > abs(dy)), py + (abs(dx) <= abs(dy)), k[2]);
          }
        }
        if (pass == 3) {
          for (int f = 0; f < 3; f++) {
            for (int s = -1; s <= 1; s += 2) {
              int px = (x + dx * f / 3 - dy * s * 10 / 14 + 8) >> 4, py = (y + dy * f / 3 + dx * s * 10 / 14 + 8) >> 4;
              put4(&s_bg, px, py + 1, k[3]);
              put4(&s_bg, px, py, k[4]);
            }
          }
        }
      }
    }
  }
}

static void bake_things(const DecorDef *d, int n) {
  static const uint32_t RES[4] = {RESOURCE_ID_THINGS0, RESOURCE_ID_THINGS1, RESOURCE_ID_THINGS2, RESOURCE_ID_THINGS3};
  static const Cell *const CELL[4] = {THING0, THING1, THING2, THING3};
  Bmp t = {0};
  uint8_t map[16];
  bmp_load(&t, RES[s_world]);
  if (!t.data) return;
  for (int i = 0; i < 16; i++) map[i] = t.pal[i] & 0xC0 ? near4(&s_bg, t.pal[i]) : 255;
  for (; n--; d++) {
    const Cell *c = &CELL[s_world][d->what];
    int x0 = d->x * 2 - c->w / 2, y0 = d->y * 2 - c->h;
    for (int y = 0; y < c->h; y++) {
      for (int x = 0; x < c->w; x++) {
        int v = map[get4(&t, c->x + x, c->y + y)];
        if (v != 255) put4(&s_bg, x0 + x, y0 + y, v);
      }
    }
  }
  bmp_free(&t);
}

static void light_up(bool evening) {   // sunset, and the two colours of the water that take turns
  if (evening && s_world < 3) {
    for (int i = 0; i < 16; i++) {
      for (int j = 0; j < 12; j++) if (EVENING[s_world][j][0] && s_bg.pal[i] == EVENING[s_world][j][0]) { s_bg.pal[i] = EVENING[s_world][j][1]; break; }
    }
  }
}

static void load_trains(bool express) {
  bmp_load(&s_engine, RESOURCE_ID_ENGINE);
  bmp_load(&s_wagon, RESOURCE_ID_WAGON);
  if (express) bmp_load(&s_express, RESOURCE_ID_EXPRESS);
  bmp_load(&s_animals, RESOURCE_ID_ANIMALS);
  for (int a = 0; a <= N_ANIMALS; a++) {
    const col *c = a < N_ANIMALS ? COAT[a] : GHOST_COAT;
    dye(&s_engine, c, s_pal_engine[a]);
    dye(&s_wagon, c, s_pal_wagon[a]);
    if (express) dye(&s_express, c, s_pal_express[a]);
  }
}

static void find_water(void) {
  s_wets = 0;
  if (s_world == 1) { s_wet[0] = near4(&s_bg, RGB(1, 3, 3)); s_wet[1] = near4(&s_bg, RGB(0, 2, 3)); s_wets = 2; }
}

void view_no_express(void) { bmp_free(&s_express); }

void view_level(int level, bool fast) {
  const LevelDef *d = &LEVEL[level];
  load_background(d->world, d->flip);
  bool express = level >= ENDLESS;
  for (int i = 0; i < d->trains; i++) if (d->train[i].type & T_EXPRESS) express = true;
  if (s_bg.data) {
    bake_tracks(d->edges);
    bake_things(d->decor, d->decors);
    find_water();
    light_up(d->evening);
  }
  load_trains(express && fast);
  bmp_load(&s_station, RESOURCE_ID_STATION);
  bmp_load(&s_hill, RESOURCE_ID_HILL);
  bmp_load(&s_cow, RESOURCE_ID_COW);
  for (int a = 0; a < N_ANIMALS; a++) dye(&s_station, COAT[a], s_pal_station[a]);
  dye(&s_hill, HILL[s_world], s_hill.pal);
  fx_clear();
}

void view_map(int world) {
  const MapDef *m = &MAP[world];
  load_background(world, false);
  rail_curves(m->edge, 7);
  s_road_len = 0;
  for (int i = 0; i < 7; i++) s_road_len += R.len[i];
  if (s_bg.data) {
    bake_tracks(7);
    bake_things(m->decor, m->decors);
    find_water();
  }
  load_trains(false);
  fx_clear();
}

void view_back(int t) {
  col keep[2] = {0, 0};
  if (s_wets == 2) {   // glitter on the sea: the light spots come and go
    keep[0] = s_bg.pal[s_wet[0]];
    keep[1] = s_bg.pal[s_wet[1]];
    if (t / 14 % 3 == 2) s_bg.pal[s_wet[0]] = keep[1];
  }
  bg(&s_bg, 0, H);
  if (s_wets == 2) s_bg.pal[s_wet[0]] = keep[0];
  if (s_world == 2) {   // snowflakes
    for (int i = 0; i < 26; i++) {
      int x = (i * 71 + sin_s(t * 300 + i * 9000, 9) + t / 3) % W, y = (i * 47 + t * (1 + i % 3) / 2) % H;
      rect(x < 0 ? x + W : x, y, 1 + i % 2, 1 + i % 2, WHITE);
      if (i % 2) px(x, y + 2, RGB(2, 2, 3));
    }
  }
}

// ---------------------------------------------------------------------------
// Particles
// ---------------------------------------------------------------------------
#define N_FX 48
static struct { int16_t x, y, vx, vy; uint8_t life, all, kind; col c; } s_fx[N_FX];

void fx_clear(void) { memset(s_fx, 0, sizeof(s_fx)); }
void fx_add(int kind, int x, int y, int vx, int vy, int life, col c) {
  int k = 0;
  for (int i = 0; i < N_FX; i++) {
    if (!s_fx[i].life) { k = i; break; }
    if (s_fx[i].life < s_fx[k].life) k = i;
  }
  s_fx[k].x = x * 16; s_fx[k].y = y * 16; s_fx[k].vx = vx; s_fx[k].vy = vy;
  s_fx[k].life = s_fx[k].all = life; s_fx[k].kind = kind; s_fx[k].c = c;
}
void fx_burst(int kind, int x, int y, int n, col c) {
  static const col MIX[5] = {RGB(3, 0, 1), RGB(3, 3, 0), RGB(0, 3, 1), RGB(0, 2, 3), WHITE};
  for (int i = 0; i < n; i++) {
    int32_t a = i * 65536 / n + rnd(4000);
    int v = 14 + rnd(26);
    fx_add(kind, x, y, cos_s(a, v), sin_s(a, v) - (kind == P_CONFETTI ? 26 : 8), 16 + rnd(16), c ? c : MIX[rnd(5)]);
  }
}
void fx_step(void) {
  for (int i = 0; i < N_FX; i++) {
    if (!s_fx[i].life) continue;
    s_fx[i].life--;
    s_fx[i].x += s_fx[i].vx;
    s_fx[i].y += s_fx[i].vy;
    if (s_fx[i].kind == P_CONFETTI) { s_fx[i].vy += 3; s_fx[i].vx = s_fx[i].vx * 15 / 16; }
    if (s_fx[i].kind == P_SPARK) { s_fx[i].vx = s_fx[i].vx * 14 / 16; s_fx[i].vy = s_fx[i].vy * 14 / 16; }
  }
}
static const char *const HEART_ART[] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."};
void fx_draw(void) {
  for (int i = 0; i < N_FX; i++) {
    if (!s_fx[i].life) continue;
    int x = s_fx[i].x / 16, y = s_fx[i].y / 16, age = s_fx[i].all - s_fx[i].life;
    col c = s_fx[i].c;
    switch (s_fx[i].kind) {
      case P_SMOKE: {
        int r = 2 + age / 5;
        if (s_fx[i].life < 8) glow(x, y, r, r, c);
        else { ell(x, y + 1, r, r, RGB(2, 2, 2)); ell(x, y, r, r, c); }
        break;
      }
      case P_SPARK: { int r = 1 + s_fx[i].life / 8; hline(x - r, x + r, y, c); for (int k = -r; k <= r; k++) px(x, y + k, c); break; }
      case P_CONFETTI: rect(x, y, age / 3 % 2 ? 3 : 2, age / 3 % 2 ? 2 : 3, c); break;
      default: bits(HEART_ART, 6, x, y + 1, 1, BLACK); bits(HEART_ART, 6, x, y, 1, c); break;
    }
  }
}

// ---------------------------------------------------------------------------
// Small pieces
// ---------------------------------------------------------------------------
void view_head(int a, int cx, int cy, int scale) { spr(&s_animals, a % 3 * 22, a / 3 * 20, 22, 20, cx, cy, scale, false, 0); }

void view_star(int cx, int cy, int r, col c, col rim) {
  GPoint p[10];
  for (int k = 0; k < 2; k++) {
    int q = k ? r : r + 2 + r / 6;
    for (int i = 0; i < 10; i++) {
      int a = i * TRIG_MAX_ANGLE / 10, v = i & 1 ? q * 11 / 24 : q;
      p[i] = GPoint(cx + sin_s(a, v), cy - cos_s(a, v));
    }
    for (int i = 0; i < 10; i += 2) tri(p[i], p[(i + 1) % 10], p[(i + 9) % 10], k ? c : rim);
    for (int i = 1; i < 9; i += 2) tri(GPoint(cx, cy), p[i], p[(i + 2) % 10], k ? c : rim);
    tri(GPoint(cx, cy), p[9], p[1], k ? c : rim);
  }
}

void view_little_star(int cx, int cy, bool full) {
  static const char *const RIM[] = {"....###....", "...#####...", "..#######..", "###########", "###########", ".#########.", "..#######..", ".#########.", ".#########.", ".####.####.", "..##...##.."};
  static const char *const STAR[] = {"....#....", "...###...", "...###...", "#########", ".#######.", "..#####..", "..#####..", ".###.###.", ".#.....#."};
  bits(RIM, 11, cx, cy, 1, BLACK);
  bits(STAR, 9, cx, cy, 1, full ? RGB(3, 3, 0) : RGB(2, 2, 2));
}

// The sign of a button: triangle up, disc, triangle down
void view_badge(int ctl, int cx, int cy, bool hot) {
  int n = R.def ? R.def->ctls : 3, k = n == 1 ? 1 : n == 2 ? ctl * 2 : ctl;
  ell(cx, cy + 1, 10, 10, BLACK);
  ell(cx, cy, 9, 9, WHITE);
  ell(cx, cy, 7, 7, hot ? RGB(3, 0, 0) : RGB(0, 1, 3));
  if (k == 1) ell(cx, cy, 3, 3, WHITE);
  else for (int i = 0; i < 5; i++) hline(cx - i, cx + i, k ? cy + 3 - i : cy - 3 + i, WHITE);
}

int view_button_y(int ctl) {
  int n = R.def->ctls, k = n == 1 ? 1 : n == 2 ? ctl * 2 : ctl;
  return H / 2 + (k - 1) * (ROUND ? 52 : 56);
}

static void eye(int x, int y, int r, int lx, int ly, Mood m, bool shut) {
  ell(x, y, r + 1, r + 1, BLACK);
  ell(x, y, r, r, WHITE);
  if (m == MOOD_DIZZY) { for (int i = -2; i <= 2; i++) { px(x + i, y + i, BLACK); px(x + i, y - i, BLACK); } return; }
  if (m == MOOD_HAPPY || shut) { hline(x - r + 1, x + r - 1, y, BLACK); px(x - r + 1, y + 1, BLACK); px(x + r - 1, y + 1, BLACK); return; }
  rect(x - 1 + lx, y - 1 + ly, m == MOOD_SCARED ? 1 : 2, m == MOOD_SCARED ? 2 : 3, BLACK);
}

// One car on the rails at (x, y). type T_GHOST with animal N_ANIMALS = colourless
void view_train(int animal, int type, int car, int x, int y, int dir, int scale, Mood m) {
  int d = ((dir + 8) & 31) - 8;             // -8 = up, 0 = right, 8 = down
  bool flip = false;
  if (car) {
    // a wagon looks the same from both ends
    if (d > 8) d -= 16;
    if (d > 0) { d = -d; flip = true; }
    int k = d + 8;
    memcpy(s_wagon.pal, s_pal_wagon[animal], 16);
    spr(&s_wagon, k % 5 * 28, k / 5 * 34, 28, 34, x, y - 5 * scale / 256, scale, flip, 0);
    if (animal < N_ANIMALS) view_head(animal, x, y - 13 * scale / 256, scale);
    return;
  }
  if (d > 8) { d = 16 - d; flip = true; }
  int k = d + 8;
  bool fast = type & T_EXPRESS && s_express.data;
  Bmp *b = fast ? &s_express : &s_engine;
  memcpy(b->pal, fast ? s_pal_express[animal] : s_pal_engine[animal], 16);
  spr(b, k % 6 * 34, k / 6 * 42, 34, 42, x, y - 7 * scale / 256, scale, flip, 0);
  // the face: two big eyes on the front that look where it goes; from behind you do not see them
  int up = ((dir + 8) & 31) - 8;
  if (up < -5 || up > 21) return;
  int32_t a = dir * (TRIG_MAX_ANGLE / 32);
  int f = (fast ? 5 : 7) * scale / 256, e = 4 * scale / 256, h = (fast ? 9 : 11) * scale / 256, r = scale > 400 ? 6 : 3;
  int ex = x + cos_s(a, f), ey = y + sin_s(a, f) - h, lx = cos_s(a, 24) / 16, ly = sin_s(a, 24) / 16 - (sin_s(a, 16) < -4);
  bool shut = (x * 3 + y * 5) % 97 < 4;
  eye(ex - e, ey, r, lx, ly, m, shut);
  eye(ex + e, ey, r, lx, ly, m, shut);
  int mx = ex + cos_s(a, 3), my = ey + r + 3;
  if (m == MOOD_SCARED || m == MOOD_DIZZY) { rect(mx - 1, my, 4, 3, BLACK); rect(mx, my + 1, 2, 1, RGB(3, 0, 0)); }
  else { hline(mx - 2, mx + 2, my + 1, BLACK); px(mx - 3, my, BLACK); px(mx + 3, my, BLACK); if (m == MOOD_HAPPY) hline(mx - 1, mx + 1, my + 2, RGB(3, 0, 0)); }
}

void owl_load(void) { if (!s_owl.data) bmp_load(&s_owl, RESOURCE_ID_OWL); }
void owl_free(void) { bmp_free(&s_owl); }
void owl_draw(int cx, int cy, int pose, int t) {
  int hop = pose == 1 ? abs(sin_s(t * 4200, 7)) : abs(sin_s(t * 900, 2));
  ell(cx, cy + 28, 15, 3, BLACK);
  spr(&s_owl, pose * 52, 0, 52, 58, cx, cy - hop, 256, false, 0);
}

// ---------------------------------------------------------------------------
// The scene
// ---------------------------------------------------------------------------
static uint8_t s_flip[MAX_NODES], s_rattle[MAX_NODES], s_joy[MAX_NODES], s_cow_t[2];
static bool s_warn[MAX_NODES];
static int s_cow_x[2], s_cow_y[2];

void view_flipped(int node) { s_flip[node] = 8; }
void view_shake(int node) { s_rattle[node] = 10; }

static int on_x(int node) { return R.def->node[node].x; }
static int on_y(int node) { return R.def->node[node].y; }

static void part_at(const Train *t, int car, int *x, int *y, int *dir, int32_t *left) {
  int x0, y0, x1, y1, back = rail_car_back(car) * ONE;
  rail_train_at(t, back - 7 * ONE, &x0, &y0);
  rail_train_at(t, back + 7 * ONE, &x1, &y1);
  if (abs(x0 - x1) + abs(y0 - y1) < 40) {   // still in the tunnel: take the direction of the track there
    const NodeDef *n = &R.def->node[R.def->edge[t->hist[0]].from];
    *dir = rail_dir(n->hx, n->hy);
  } else {
    *dir = rail_dir(x0 - x1, y0 - y1);
  }
  rail_train_at(t, back, &x0, &y0);
  *x = (x0 + 8) >> 4;
  *y = (y0 + 8) >> 4;
  int32_t p = t->s - back;
  for (int i = t->n - 2; i >= 0; i--) p += R.len[t->hist[i]] * ONE;
  *left = p;   // how far this car is out of the tunnel
}

void view_event(RailEvent e, int k, int extra) {
  int x, y, d;
  int32_t l;
  Train *t = k >= 0 ? &R.tr[k] : NULL;
  switch (e) {
    case RE_ARRIVE:
      s_joy[extra] = 40;
      fx_burst(P_CONFETTI, on_x(extra), on_y(extra) - 26, 12, 0);
      for (int i = -1; i <= 1; i++) fx_add(P_HEART, on_x(extra) + i * 12, on_y(extra) - 30, i * 6, -16, 26, RGB(3, 0, 1));
      break;
    case RE_WRONG: case RE_SPLIT:
      part_at(t, 0, &x, &y, &d, &l);
      fx_burst(P_SPARK, x, y - 8, 10, RGB(3, 3, 0));
      break;
    case RE_CRASH:
      part_at(t, 0, &x, &y, &d, &l);
      fx_burst(P_SPARK, x, y - 8, 12, RGB(3, 3, 0));
      fx_burst(P_SMOKE, x, y - 4, 6, WHITE);
      break;
    case RE_COW: s_cow_t[extra] = 1; break;
    default: break;
  }
}

static void cow_spots(void) {
  for (int c = 0; c < 2; c++) {
    if (!R.def->cow[c]) continue;
    int e = R.def->cow[c] - 1, x, y;
    rail_at(e, R.len[e] * ONE * 6 / 10, &x, &y);
    s_cow_x[c] = x / 16;
    s_cow_y[c] = y / 16 - 6;
  }
}

static void draw_cows(int t) {
  for (int c = 0; c < 2; c++) {
    if (!R.def->cow[c]) continue;
    if (!(R.cow_gone >> c & 1)) {
      s_cow_t[c] = 0;
      spr(&s_cow, 0, 0, 26, 22, s_cow_x[c], s_cow_y[c] - (t / 20 % 6 == 0), 256, false, 0);
    } else if (s_cow_t[c] && s_cow_t[c] < 30) {   // hop, off the rails
      int q = s_cow_t[c]++, h = q * (28 - q) / 7;
      if (h < 0) h = 0;
      ell(s_cow_x[c] - q, s_cow_y[c] + 10 + q, 8, 2, BLACK);
      spr(&s_cow, h ? 26 : 0, 0, 26, 22, s_cow_x[c] - q, s_cow_y[c] + q - h, 256, false, 0);
    } else if (s_cow_t[c]) {
      spr(&s_cow, 0, 0, 26, 22, s_cow_x[c] - 30, s_cow_y[c] + 30 - (t / 9 % 3 == 0), 256, false, 0);
    }
  }
}

// A thick arrow over the rails that lies on the chosen branch
static void draw_arrow(int node, int t) {
  int e = R.out[node][R.sw[node]], grow = 26;
  bool hot = s_warn[node], lock = rail_locked(node);
  if (s_flip[node]) grow = 26 - s_flip[node] * 2 + (s_flip[node] < 4 ? s_flip[node] * 2 : 0);
  int jig = s_rattle[node] ? (s_rattle[node] & 2 ? 2 : -2) : 0;
  col c = hot ? (t / 4 & 1 ? RGB(3, 0, 0) : WHITE) : lock ? RGB(2, 2, 2) : RGB(3, 3, 0);
  int x, y, x2, y2;
  for (int pass = 0; pass < 2; pass++) {
    for (int s = 2; s <= grow; s += 2) {
      rail_at(e, s * ONE, &x, &y);
      ell(x / 16 + jig, y / 16, pass ? 2 : 4, pass ? 2 : 4, pass ? c : BLACK);
    }
    rail_at(e, (grow - 3) * ONE, &x, &y);
    rail_at(e, (grow + 3) * ONE, &x2, &y2);
    int32_t a = rail_dir(x2 - x, y2 - y) * (TRIG_MAX_ANGLE / 32);
    int q = pass ? 0 : 3, bx = x / 16 + jig - cos_s(a, q), by = y / 16 - sin_s(a, q), w = pass ? 7 : 11, l = pass ? 10 : 16;
    tri(GPoint(bx + cos_s(a, l), by + sin_s(a, l)), GPoint(bx - sin_s(a, w), by + cos_s(a, w)), GPoint(bx + sin_s(a, w), by - cos_s(a, w)), pass ? c : BLACK);
  }
}

static void draw_signal(int node, int ctl) {
  const NodeDef *n = &R.def->node[node];
  bool red = R.sw[node];
  col c = red ? RGB(3, 0, 0) : RGB(0, 3, 0);
  // a bar across the track
  line(n->x - n->hy * 9 / 100, n->y + n->hx * 9 / 100, n->x + n->hy * 9 / 100, n->y - n->hx * 9 / 100, 5, BLACK);
  line(n->x - n->hy * 8 / 100, n->y + n->hx * 8 / 100, n->x + n->hy * 8 / 100, n->y - n->hx * 8 / 100, 3, c);
  // the lamp stands on the other side of the button sign
  int side = R.def->badge[ctl][1] > n->y ? -1 : 1, x = n->x, y = n->y + side * 15 + (side < 0 ? 0 : 14);
  rect(x - 1, y - 4, 3, 8, BLACK);
  round_rect(x - 7, y - 26, 15, 24, 5, BLACK);
  round_rect(x - 6, y - 25, 13, 22, 4, RGB(1, 1, 1));
  ell(x, y - 19, 4, 4, red ? RGB(3, 0, 0) : RGB(1, 0, 0));
  ell(x, y - 9, 4, 4, red ? RGB(0, 1, 0) : RGB(0, 3, 0));
  px(x - 1, red ? y - 21 : y - 11, WHITE);
  if (s_flip[node]) ell(x, red ? y - 19 : y - 9, 6, 6, c);
}

typedef struct { int16_t x, y; uint8_t train, car, dir; bool clip; } Part;

static void draw_parts(int t) {
  static Part part[MAX_TRAINS * MAX_CARS];
  int n = 0;
  for (int k = 0; k < MAX_TRAINS; k++) {
    const Train *q = &R.tr[k];
    if (q->state != TR_RUN && q->state != TR_IN) continue;
    for (int car = 0; car < q->cars; car++) {
      int x, y, d;
      int32_t out;
      part_at(q, car, &x, &y, &d, &out);
      if (out < 0) continue;
      if (q->state == TR_IN && q->s - rail_car_back(car) * ONE > (R.len[q->hist[q->n - 1]] - 2) * ONE) continue;
      Part p = {x, y, k, car, d, out < 50 * ONE};
      int i = n++;
      for (; i > 0 && part[i - 1].y > y; i--) part[i] = part[i - 1];
      part[i] = p;
    }
  }
  if (s_world == 3) {   // headlights in the dark
    for (int i = 0; i < n; i++) {
      if (part[i].car || part[i].clip) continue;
      int32_t a = part[i].dir * (TRIG_MAX_ANGLE / 32);
      for (int k = 0; k < 3; k++) shine(part[i].x + cos_s(a, 20 + k * 7), part[i].y + sin_s(a, 20 + k * 7), 7 + k * 3, 6 + k * 2);
    }
  }
  for (int i = 0; i < n; i++) {
    const Part *p = &part[i];
    const Train *q = &R.tr[p->train];
    const NodeDef *mouth = &R.def->node[R.def->edge[q->hist[0]].from];
    bool hidden = q->type & T_GHOST && !GHOST_SHOWS(q);
    if (p->clip) {
      if (mouth->hx > 70) gfx_clip(mouth->x + 12, W);
      else if (mouth->hx < -70) gfx_clip(0, mouth->x - 12);
    }
    int bob = !q->waiting && (t / 4 + p->car) % 3 == 0;
    g_veil = hidden;
    view_train(hidden ? N_ANIMALS : q->animal, q->type, p->car, p->x, p->y - bob + (hidden ? sin_s(t * 1500 + p->car * 9000, 2) : 0), p->dir, 256,
               q->state == TR_IN ? MOOD_HAPPY : q->warned ? MOOD_SCARED : MOOD_OK);
    g_veil = false;
    if (q->type & T_LONG && p->car == q->cars - 1 && !hidden) {   // the red light at the end of a long train
      int32_t a = p->dir * (TRIG_MAX_ANGLE / 32);
      ell_o(p->x - cos_s(a, 11), p->y - 5 - sin_s(a, 11), 4, 4, t / 6 & 1 ? RGB(3, 0, 0) : RGB(3, 2, 2), BLACK);
    }
    if (p->clip) gfx_unclip();
    if (!p->car && q->state == TR_RUN && !p->clip && !q->waiting && t % (q->type & T_EXPRESS ? 5 : 9) == p->train)
      fx_add(P_SMOKE, p->x + cos_s(p->dir * 2048, 4), p->y - 20, -cos_s(p->dir * 2048, 5), -9, 22, WHITE);
    if (!p->car && q->waiting && t / 16 & 1) {   // "when can I go?"
      dots("?", p->x + 9, p->y - 34, 2, BLACK);
      dots("?", p->x + 8, p->y - 35, 2, WHITE);
    }
  }
}

static void draw_bouncing(void) {   // tumbling back to its tunnel
  for (int k = 0; k < MAX_TRAINS; k++) {
    const Train *q = &R.tr[k];
    if (q->state != TR_BOUNCE) continue;
    const NodeDef *home = &R.def->node[R.def->edge[q->hist[0]].from];
    for (int car = q->cars - 1; car >= 0; car--) {
      int x, y, d, s = q->t - car * 3;
      int32_t out;
      part_at(q, car, &x, &y, &d, &out);
      if (out < 0) continue;
      if (s < 0) s = 0;
      if (s > 40) continue;
      int fx = x + (home->x - x) * s / 40, fy = y + (home->y - y) * s / 40, up = s * (40 - s) * 70 / 400;
      if (fy - up < 14) up = fy - 14;
      ell(fx, fy + 2, 9, 3, BLACK);
      view_train(q->animal, q->type, car, fx, fy - up, (d + s) & 31, 256 + (s < 20 ? s : 40 - s) * 3, MOOD_DIZZY);
    }
  }
}

static void draw_hill(int node) {
  const NodeDef *n = &R.def->node[node];
  bool up = n->hy < -70 || n->hy > 70;
  spr(&s_hill, up ? 58 : 0, 0, 58, 46, n->x, n->y - 11, 256, n->hx < -70, 0);
}

static void draw_station(int node, int t) {
  const NodeDef *n = &R.def->node[node];
  int a = n->kind - NODE_STATION, joy = s_joy[node];
  memcpy(s_station.pal, s_pal_station[a], 16);
  int sc = joy ? 256 + sin_s(joy * 6000, joy / 2) : 256;
  spr(&s_station, 0, 0, 50, 50, n->x, n->y - 13, sc, false, 0);
  int hop = joy ? abs(sin_s(joy * 3277, 12)) : (t / 12 + node) % 8 == 0;
  view_head(a, n->x, n->y - 25 - hop, joy ? 300 : 256);
}

static void draw_next(int t) {   // who comes out of the tunnel next
  if (!R.queued || R.since < R.queue[0].wait - PREVIEW || R.over) return;
  int nr = 0;
  const NodeDef *n = R.def->node;
  for (int i = 0; i < R.def->nodes; i++) if (R.def->node[i].kind == NODE_TUNNEL && nr++ == R.queue[0].tunnel) n = &R.def->node[i];
  int in = R.since - (R.queue[0].wait - PREVIEW), r = in < 8 ? 6 + in * 9 / 8 : 15;
  int side = n->x < W / 2 - 20 ? 6 : n->x > W / 2 + 20 ? -6 : 22, x = n->x + side, y = n->y - 42 + (side == 22 ? 14 : 0) + (in > 40 && t / 3 & 1);
  if (side == 22) x += 14;
  if (y < 38) y = 38;
  if (ROUND) {   // keep it inside the circle
    int dx = x - CX, dy = y - H / 2, d = isqrt(dx * dx + dy * dy);
    if (d > 110) { x = CX + dx * 110 / d; y = H / 2 + dy * 110 / d; }
  } else {
    x = clamp(x, 18, W - 18);
  }
  tri(GPoint(x - 7, y + r - 5), GPoint(x + 7, y + r - 5), GPoint(x - (side > 0 ? 5 : -5), y + r + 8), BLACK);
  ell(x, y, r + 2, r + 2, BLACK);
  ell(x, y, r, r, WHITE);
  if (r < 14) return;
  if (R.queue[0].type & T_GHOST) dots_mid("?", x, y - 7, 2, RGB(2, 0, 3));
  else view_head(R.queue[0].animal, x, y, 256);
  if (R.queue[0].type & T_LONG) for (int i = 0; i < 3; i++) { rect(x - 13 + i * 9, y + 13, 8, 6, BLACK); rect(x - 12 + i * 9, y + 14, 6, 4, COAT[R.queue[0].animal][1]); }
  if (R.queue[0].type & T_EXPRESS) {
    tri(GPoint(x + 18, y - 17), GPoint(x + 8, y - 3), GPoint(x + 15, y - 3), BLACK); tri(GPoint(x + 11, y + 9), GPoint(x + 21, y - 6), GPoint(x + 13, y - 6), BLACK);
    tri(GPoint(x + 17, y - 14), GPoint(x + 11, y - 4), GPoint(x + 16, y - 4), RGB(3, 3, 0)); tri(GPoint(x + 13, y + 5), GPoint(x + 18, y - 5), GPoint(x + 13, y - 5), RGB(3, 3, 0));
  }
}

static void draw_hints(int t) {
  for (int c = 0; c < R.def->ctls; c++) {
    int bx = R.def->badge[c][0], by = R.def->badge[c][1], y = view_button_y(c), x = W - (ROUND && y != H / 2 ? 25 : 11);
    int n = (abs(x - bx) + abs(y - by)) / 9 + 1;
    for (int i = 1; i < n; i++) {
      int dx = bx + (x - bx) * (i * 9 - t % 9) / (n * 9), dy = by + (y - by) * (i * 9 - t % 9) / (n * 9);
      ell(dx, dy, 3, 3, BLACK);
      ell(dx, dy, 1, 1, WHITE);
    }
    tri(GPoint(W, y - 9), GPoint(W, y + 9), GPoint(W + 8, y), BLACK);
    view_badge(c, x + (t / 8 & 1), y, false);
  }
}

void view_play(int t, bool hints) {
  view_back(t);
  if (R.def->cow[0] && !s_cow_x[0]) cow_spots();
  memset(s_warn, 0, sizeof(s_warn));
  for (int k = 0; k < MAX_TRAINS; k++) {
    Train *q = &R.tr[k];
    int steps = 0, n;
    q->warned = false;
    if (q->state != TR_RUN || (q->type & T_GHOST) || (n = rail_wrong_at(q, &steps)) < 0) continue;
    if (steps * STEP_MS < R.def->warn * 100) q->warned = s_warn[n] = true;
  }
  for (int i = 0; i < R.def->nodes; i++) {
    int k = R.def->node[i].kind;
    if (k == NODE_TUNNEL && R.def->node[i].hy > -70) draw_hill(i);
    if (k == NODE_JUNCTION) draw_arrow(i, t);
  }
  draw_cows(t);
  draw_parts(t);
  for (int i = 0; i < R.def->nodes; i++) if (R.def->node[i].kind == NODE_TUNNEL && R.def->node[i].hy <= -70) draw_hill(i);
  for (int y = 0; y < H; y += 24) {   // the ones in front last
    for (int i = 0; i < R.def->nodes; i++) if (R.def->node[i].kind >= NODE_STATION && on_y(i) >= y && on_y(i) < y + 24) draw_station(i, t);
  }
  for (int c = 0; c < R.def->ctls; c++) {
    int n = R.def->ctl[c];
    if (R.def->node[n].kind == NODE_SIGNAL) draw_signal(n, c);
    view_badge(c, R.def->badge[c][0] + (s_rattle[n] & 2 ? 2 : 0), R.def->badge[c][1] - (s_flip[n] > 4 ? 2 : 0), s_warn[n] && t / 4 & 1);
  }
  fx_draw();
  draw_bouncing();
  draw_next(t);
  if (hints) draw_hints(t);
  for (int i = 0; i < MAX_NODES; i++) {
    if (s_flip[i]) s_flip[i]--;
    if (s_rattle[i]) s_rattle[i]--;
    if (s_joy[i]) s_joy[i]--;
  }
}

void view_reset(void) {
  memset(s_flip, 0, sizeof(s_flip));
  memset(s_rattle, 0, sizeof(s_rattle));
  memset(s_joy, 0, sizeof(s_joy));
  memset(s_cow_t, 0, sizeof(s_cow_t));
  s_cow_x[0] = 0;
}
