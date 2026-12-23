#include "rail.h"
#include <string.h>
#include <stdlib.h>
#include "levels.h"

Rail R;

// ---------------------------------------------------------------------------
// Tracks: Bezier curves become points at equal distances
// ---------------------------------------------------------------------------
static int32_t root(int32_t v) {
  int32_t r = 0, bit = 1 << 28;
  if (v <= 0) return 0;
  while (bit > v) bit >>= 2;
  for (; bit; bit >>= 2) {
    if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; } else r >>= 1;
  }
  return r;
}

void rail_curves(const EdgeDef *e, int n) {
  int p = 0;
  for (int k = 0; k < n; k++, e++) {
    int32_t lx = e->c[0] * 256, ly = e->c[1] * 256, need = PT_STEP * 256, pos = 0;
    R.first[k] = p;
    R.pt[p++] = (Pt){e->c[0] * 16, e->c[1] * 16};
    for (int i = 1; i <= 64; i++) {
      int32_t t = i, u = 64 - i, w0 = u * u * u, w1 = 3 * u * u * t, w2 = 3 * u * t * t, w3 = t * t * t;  // sum 2^18
      int32_t x = (w0 * e->c[0] + w1 * e->c[2] + w2 * e->c[4] + w3 * e->c[6]) / 1024;
      int32_t y = (w0 * e->c[1] + w1 * e->c[3] + w2 * e->c[5] + w3 * e->c[7]) / 1024;
      int32_t dx = x - lx, dy = y - ly, l = root(dx * dx + dy * dy);
      while (need <= pos + l && p < MAX_POINTS - 1) {
        int32_t f = l ? (need - pos) * 256 / l : 0;
        R.pt[p++] = (Pt){(lx + dx * f / 256) / 16, (ly + dy * f / 256) / 16};
        need += PT_STEP * 256;
      }
      pos += l;
      lx = x;
      ly = y;
    }
    R.len[k] = (p - 1 - R.first[k]) * PT_STEP;
  }
  R.first[n] = p;
}

void rail_at(int e, int32_t s, int *x16, int *y16) {
  if (s < 0) s = 0;
  int n = R.first[e + 1] - R.first[e], i = s / (PT_STEP * ONE), f = s % (PT_STEP * ONE);
  if (i >= n - 1) { i = n - 2; f = PT_STEP * ONE; }
  const Pt *a = &R.pt[R.first[e] + i];
  *x16 = a[0].x + (a[1].x - a[0].x) * f / (PT_STEP * ONE);
  *y16 = a[0].y + (a[1].y - a[0].y) * f / (PT_STEP * ONE);
}

int rail_dir(int dx, int dy) {
  static const int16_t C[9] = {256, 251, 237, 213, 181, 142, 98, 50, 0};
  int ax = abs(dx), ay = abs(dy), best = 0;
  int32_t top = -1;
  for (int i = 0; i <= 8; i++) {
    int32_t d = (int32_t)ax * C[i] + (int32_t)ay * C[8 - i];
    if (d > top) { top = d; best = i; }
  }
  if (dx < 0) best = 16 - best;
  if (dy < 0) best = -best;
  return best & 31;
}

#define KIND(n) (R.def->node[n].kind)
#define FROM(e) (R.def->edge[e].from)
#define TO(e) (R.def->edge[e].to)

int rail_ctl_of(int node) {
  for (int i = 0; i < R.def->ctls; i++) if (R.def->ctl[i] == node) return i;
  return -1;
}

static void find_crossings(void) {
  for (int a = 0; a < R.def->edges; a++) {
    for (int b = a + 1; b < R.def->edges; b++) {
      if (FROM(a) == FROM(b) || TO(a) == TO(b) || FROM(a) == TO(b) || TO(a) == FROM(b)) continue;
      int32_t best = 40 * 40;
      int bi = 0, bj = 0;
      for (int i = R.first[a]; i < R.first[a + 1]; i++) {
        for (int j = R.first[b]; j < R.first[b + 1]; j++) {
          int32_t dx = R.pt[i].x - R.pt[j].x, dy = R.pt[i].y - R.pt[j].y;
          if (dx > 40 || dx < -40 || dy > 40 || dy < -40) continue;
          if (dx * dx + dy * dy < best) { best = dx * dx + dy * dy; bi = i; bj = j; }
        }
      }
      if (best < 40 * 40 && R.crosses < 4) {
        R.cross[R.crosses].ea = a;
        R.cross[R.crosses].eb = b;
        R.cross[R.crosses].sa = (bi - R.first[a]) * PT_STEP;
        R.cross[R.crosses++].sb = (bj - R.first[b]) * PT_STEP;
      }
    }
  }
}

// ---------------------------------------------------------------------------
// Loading a level
// ---------------------------------------------------------------------------
static int rrnd(int n) {
  R.seed = R.seed * 1103515245u + 12345u;
  return (R.seed >> 16) % n;
}

static void endless_train(void) {
  static const uint8_t K[4] = {0, 2, 1, 3};  // chick, pig, frog, elephant
  int k = R.next_id + R.queued, type = 0;
  int a = K[rrnd(4)];
  if (R.queued && R.queue[R.queued - 1].animal == a && rrnd(3)) a = K[rrnd(4)];
  if (k > 6 && rrnd(100) < 22) type = T_LONG;
  else if (k > 14 && rrnd(100) < 22) type = T_EXPRESS;
  else if (k > 24 && rrnd(100) < 22) type = T_GHOST;
  int gap = R.easy ? 60 - k / 2 : 50 - k * 2 / 3;   // tenths of a second
  int low = R.easy ? 42 : 21;
  if (!R.easy && k > 80) low -= (k - 80) / 20 < 6 ? (k - 80) / 20 : 6;
  if (gap < low) gap = low;
  if (type == T_EXPRESS) gap += 4;
  if (R.queued && R.queue[R.queued - 1].type == T_LONG) gap += 10;
  R.queue[R.queued].animal = a;
  R.queue[R.queued].type = type;
  R.queue[R.queued].tunnel = 0;
  R.queue[R.queued++].wait = gap * 100 / STEP_MS;
}

static int32_t pace(int px_per_s) { return px_per_s * ONE * STEP_MS / 1000; }

static uint32_t after(int e) {                   // the tracks that follow this one, as bits
  uint32_t m = 0;
  for (int k = 0; k < 2; k++) if (R.out[TO(e)][k] >= 0) m |= 1u << R.out[TO(e)][k];
  return m;
}

void rail_load(int level, bool easy, uint32_t seed) {
  memset(&R, 0, sizeof(R));
  const LevelDef *d = R.def = &LEVEL[level];
  R.easy = easy;
  R.seed = seed;
  R.endless = level >= ENDLESS;
  R.hearts = 3;
  R.speed = pace(easy ? d->speed * 7 / 10 : d->speed);
  rail_curves(d->edge, d->edges);
  memset(R.out, -1, sizeof(R.out));
  memset(R.owner, -1, sizeof(R.owner));
  for (int e = 0; e < d->edges; e++) R.out[FROM(e)][R.out[FROM(e)][0] >= 0] = e;
  find_crossings();
  for (int n = 0; n < d->nodes; n++) R.sw[n] = KIND(n) == NODE_SIGNAL;  // signals start on red: safe
  memset(R.dist, 0xFF, sizeof(R.dist));
  for (int again = 1; again;) {
    again = 0;
    for (int e = 0; e < d->edges; e++) {
      for (int a = 0; a < N_ANIMALS; a++) {
        int best = KIND(TO(e)) == NODE_STATION + a ? 0 : NOWAY;
        for (int k = 0; k < 2; k++) {
          int o = R.out[TO(e)][k];
          if (o >= 0 && R.dist[o][a] < best) best = R.dist[o][a];
        }
        if (best != NOWAY && best + R.len[e] < R.dist[e][a]) { R.dist[e][a] = best + R.len[e]; again = 1; }
      }
    }
  }
  for (int e = 0; e < d->edges; e++) {           // which tracks lead back to themselves?
    uint32_t seen = after(e);
    for (int pass = 0; pass < d->edges; pass++) for (int i = 0; i < d->edges; i++) if (seen >> i & 1) seen |= after(i);
    if (seen >> e & 1) R.loop += R.len[e];
  }
  if (R.endless) {
    while (R.queued < 4) endless_train();
  } else {
    for (int i = 0; i < d->trains; i++) {
      R.queue[i].animal = d->train[i].animal;
      R.queue[i].type = d->train[i].type;
      R.queue[i].tunnel = d->train[i].tunnel;
      R.queue[i].wait = d->train[i].gap * (easy ? 130 : 100) / STEP_MS;
    }
    R.total = R.queued = d->trains;
  }
  R.queue[0].wait = 2200 / STEP_MS;
}

// ---------------------------------------------------------------------------
// Trains
// ---------------------------------------------------------------------------
int rail_train_len(const Train *t) { return ENGINE_LEN + (t->cars - 1) * WAGON_LEN; }
int rail_car_back(int car) { return car ? ENGINE_LEN + WAGON_LEN / 2 + (car - 1) * WAGON_LEN : ENGINE_LEN / 2; }

// The edge and the place on it, 'back' behind the nose
static int behind(const Train *t, int32_t back, int32_t *s) {
  int i = t->n - 1;
  int32_t p = t->s - back;
  while (p < 0 && i > 0) p += R.len[t->hist[--i]] * ONE;
  *s = p;
  return t->hist[i];
}

bool rail_train_at(const Train *t, int32_t back, int *x16, int *y16) {
  int32_t s;
  int e = behind(t, back, &s);
  rail_at(e, s, x16, y16);
  return s >= 0 && s <= R.len[e] * ONE;
}

// How far the nose is past the start of that edge, -1 = not been there
static int32_t past(const Train *t, int i) {
  int32_t p = t->s;
  for (int k = t->n - 2; k >= i; k--) p += R.len[t->hist[k]] * ONE;
  return p;
}

Train *rail_on(int node) {
  for (int k = 0; k < MAX_TRAINS; k++) {
    Train *t = &R.tr[k];
    if (t->state != TR_RUN && t->state != TR_IN) continue;
    for (int i = t->n - 1; i > 0; i--) {
      if (FROM(t->hist[i]) == node && past(t, i) <= (rail_train_len(t) + 1) * ONE) return t;
    }
  }
  return NULL;
}
bool rail_locked(int node) {
  Train *t = rail_on(node);
  return t && (R.easy || !(t->type & T_LONG));
}

static void send_again(const Train *t) {
  if (R.endless || R.queued >= 24) return;
  R.queue[R.queued].animal = t->animal;
  R.queue[R.queued].type = t->type;
  R.queue[R.queued].tunnel = t->tunnel;
  R.queue[R.queued++].wait = (3000 + rrnd(2000)) / STEP_MS;
}

static void bounce(Train *t, int why) {
  t->state = TR_BOUNCE;
  t->why = why;
  t->t = 0;
  t->waiting = false;
  send_again(t);
}

static void lose_heart(void) {
  R.mistakes++;
  if (!R.easy && R.hearts && !--R.hearts) {
    R.over = true;
    rail_event(RE_LOSE, -1, 0);
  }
}

bool rail_flip(int ctl) {
  if (R.over || ctl < 0 || ctl >= R.def->ctls) return false;
  int n = R.def->ctl[ctl];
  if (KIND(n) == NODE_JUNCTION) {
    Train *t = rail_on(n);
    if (t && rail_locked(n)) { rail_event(RE_LOCKED, t - R.tr, n); return false; }
    R.sw[n] ^= 1;
    rail_event(RE_FLIP, -1, n);
    if (t) {
      bounce(t, WHY_SPLIT);
      rail_event(RE_SPLIT, t - R.tr, n);
      lose_heart();
    }
    return true;
  }
  R.sw[n] ^= 1;
  rail_event(RE_FLIP, -1, n);
  return true;
}

static int next_edge(int e) {
  int n = TO(e);
  if (KIND(n) >= NODE_STATION) return -1;
  return KIND(n) == NODE_JUNCTION ? R.out[n][R.sw[n]] : R.out[n][0];
}

int rail_want(const Train *t, int node) {
  int a = R.out[node][0], b = R.out[node][1];
  return R.dist[b][t->animal] < R.dist[a][t->animal];
}

int rail_wrong_at(const Train *t, int *steps) {
  int e = t->hist[t->n - 1];
  int32_t d = R.len[e] * ONE - t->s;
  for (int i = 0; i < 6; i++) {
    int n = TO(e);
    if (KIND(n) >= NODE_STATION) return -1;
    if (KIND(n) == NODE_JUNCTION) {
      if (steps) *steps = d / (t->type & T_EXPRESS ? R.speed * 17 / 10 : R.speed);
      int o = R.out[n][R.sw[n]];
      return R.dist[o][t->animal] == NOWAY && R.dist[R.out[n][!R.sw[n]]][t->animal] != NOWAY ? n : -1;
    }
    e = R.out[n][0];
    d += R.len[e] * ONE;
  }
  return -1;
}

#define FOLLOW 22   // pixels between two trains: enough to turn a switch in between
// Room in front of the nose: a red signal, the right of way at a merge, or the tail of another train
static int32_t room(int me) {
  const Train *t = &R.tr[me];
  int e = t->hist[t->n - 1];
  int32_t ahead = R.len[e] * ONE - t->s, free = 200 * ONE;
  for (int hop = 0; hop < 4 && e >= 0 && ahead < 160 * ONE; hop++) {
    int n = TO(e);
    if (KIND(n) == NODE_SIGNAL && R.sw[n] && ahead - 5 * ONE < free && ahead > 0) { free = ahead - 5 * ONE; break; }
    if (KIND(n) == NODE_MERGE) {
      if (R.owner[n] < 0 && ahead < 34 * ONE) R.owner[n] = me;
      if (R.owner[n] != me && ahead - 26 * ONE < free && ahead > 20 * ONE) { free = ahead - 26 * ONE; break; }
    }
    e = next_edge(e);
    if (e >= 0) ahead += R.len[e] * ONE;
  }
  for (int k = 0; k < MAX_TRAINS; k++) {
    const Train *o = &R.tr[k];
    if (k == me || (o->state != TR_RUN && o->state != TR_IN)) continue;
    int32_t os;
    int oe = behind(o, rail_train_len(o) * ONE, &os);
    e = t->hist[t->n - 1];
    int32_t d = -t->s;
    for (int hop = 0; hop < 4 && e >= 0 && d < 100 * ONE; hop++) {
      if (e == oe && d + os > (hop ? -40 * ONE : 0)) {
        if (d + os - FOLLOW * ONE < free) free = d + os - FOLLOW * ONE;
        break;
      }
      d += R.len[e] * ONE;
      e = next_edge(e);
    }
  }
  return free;
}

// The tunnel is blocked by a train that waits: in the normal game the other tunnel does not wait for it
static void other_tunnel_first(void) {
  if (R.easy || R.queued < 2 || R.queue[1].tunnel == R.queue[0].tunnel || R.since < R.queue[0].wait + R.queue[1].wait) return;
  int late = R.queue[1].wait;
  uint8_t a = R.queue[0].animal, t = R.queue[0].type, n = R.queue[0].tunnel;
  R.queue[0] = R.queue[1];
  R.queue[0].wait = R.since + PREVIEW;   // first its sign
  R.queue[1].animal = a;
  R.queue[1].type = t;
  R.queue[1].tunnel = n;
  R.queue[1].wait = late;
}

static void spawn(void) {
  if (!R.queued || R.since < R.queue[0].wait) return;
  if (R.loop) {                                  // a full loop would stand still for ever: wait until there is room
    int len = ENGINE_LEN + (R.queue[0].type & T_LONG ? 3 : 1) * WAGON_LEN + FOLLOW, on = 0;
    for (int k = 0; k < MAX_TRAINS; k++) if (R.tr[k].state == TR_RUN) { len += rail_train_len(&R.tr[k]) + FOLLOW; on++; }
    if (on && len > R.loop - 30) return;
  }
  int edge = -1, slot = -1, n = 0;
  for (int i = 0; i < R.def->nodes; i++) if (KIND(i) == NODE_TUNNEL && n++ == R.queue[0].tunnel) edge = R.out[i][0];
  for (int k = 0; k < MAX_TRAINS; k++) {
    Train *t = &R.tr[k];
    if (t->state == TR_FREE) { slot = k; continue; }
    if (t->state == TR_BOUNCE) continue;
    int32_t s;
    if (behind(t, rail_train_len(t) * ONE, &s) == edge && s < FOLLOW * ONE) { other_tunnel_first(); return; }  // the mouth is not clear yet
  }
  if (slot < 0) return;
  Train *t = &R.tr[slot];
  memset(t, 0, sizeof(*t));
  t->state = TR_RUN;
  t->animal = R.queue[0].animal;
  t->type = R.queue[0].type;
  t->tunnel = R.queue[0].tunnel;
  t->cars = t->type & T_LONG ? 4 : 2;
  t->hist[0] = edge;
  t->n = 1;
  t->v = R.speed;
  t->id = R.next_id++;
  memmove(&R.queue[0], &R.queue[1], sizeof(R.queue[0]) * --R.queued);
  R.since = 0;
  if (R.endless) {
    while (R.queued < 4) endless_train();
    int px = R.easy ? 25 + t->id / 6 : 36 + t->id / 3, top = R.easy ? 34 : t->id < 100 ? 58 : t->id < 340 ? 58 + (t->id - 100) / 20 : 70;
    R.speed = pace(px > top ? top : px);
  }
  rail_event(RE_SPAWN, slot, 0);
}

static void move(int k) {
  Train *t = &R.tr[k];
  int32_t want = t->type & T_EXPRESS ? R.speed * 17 / 10 : R.speed, free = room(k);
  if (free < want * 6) want = free > 0 ? free / 6 : 0;
  t->waiting = want < ONE / 8;
  if (t->v < want) t->v += 26; else if (t->v > want + 60) t->v -= 60;
  if (t->v > want && t->v < want + 86) t->v = want;
  t->s += t->v;
  int e = t->hist[t->n - 1];
  if (t->s < R.len[e] * ONE) return;
  int n = TO(e);
  if (KIND(n) >= NODE_STATION) {
    if (KIND(n) - NODE_STATION == t->animal) {
      t->state = TR_IN;
      t->t = 0;
      R.home++;
      R.score++;
      rail_event(RE_ARRIVE, k, n);
    } else {
      t->s = R.len[e] * ONE;
      bounce(t, WHY_WRONG);
      rail_event(RE_WRONG, k, n);
      lose_heart();
    }
    return;
  }
  t->s -= R.len[e] * ONE;
  if (t->n == MAX_HIST) memmove(t->hist, t->hist + 1, --t->n);
  t->hist[t->n++] = KIND(n) == NODE_JUNCTION ? R.out[n][R.sw[n]] : R.out[n][0];
}

// Is a part of this train within 'r' pixels of that place?
static bool covers(const Train *t, int edge, int at, int r) {
  if (t->state != TR_RUN && t->state != TR_IN) return false;
  for (int i = 0; i < t->n; i++) {
    if (t->hist[i] != edge) continue;
    int32_t p = past(t, i) / ONE;
    if (p > at - r && p - rail_train_len(t) < at + r) return true;
  }
  return false;
}

void rail_step(void) {
  if (R.over) {
    for (int k = 0; k < MAX_TRAINS; k++) if (R.tr[k].state == TR_BOUNCE && ++R.tr[k].t > 46) R.tr[k].state = TR_FREE;
    return;
  }
  R.step++;
  R.since++;
  for (int n = 0; n < R.def->nodes; n++) {  // merges: is the owner past?
    int o = R.owner[n];
    if (o < 0) continue;
    const Train *t = &R.tr[o];
    bool gone = t->state != TR_RUN && t->state != TR_IN;
    // (in a loop the same train can be on its way back to this merge)
    for (int i = 1; i < t->n && TO(t->hist[t->n - 1]) != n; i++) {
      if (FROM(t->hist[i]) == n && past(t, i) > (rail_train_len(t) + 4) * ONE) gone = true;
    }
    if (gone) R.owner[n] = -1;
  }
  spawn();
  int busy = 0;
  for (int k = 0; k < MAX_TRAINS; k++) {
    Train *t = &R.tr[k];
    if (t->state == TR_FREE) continue;
    busy++;
    t->t++;
    if (t->state == TR_RUN) {
      move(k);
      for (int c = 0; c < 2; c++) {
        if (!R.def->cow[c] || (R.cow_gone >> c & 1) || t->hist[t->n - 1] != R.def->cow[c] - 1) continue;
        int32_t left = R.len[t->hist[t->n - 1]] * ONE * 6 / 10 - t->s;
        if (left < 24 * ONE) { R.cow_gone |= 1 << c; rail_event(RE_COW, k, c); }
      }
    } else if (t->state == TR_IN) {
      t->s += t->v < 160 ? 160 : t->v;
      if (t->s > (R.len[t->hist[t->n - 1]] + rail_train_len(t)) * ONE) { t->state = TR_FREE; rail_event(RE_IN, k, 0); }
    } else if (t->t > 46) {
      t->state = TR_FREE;
    }
    if (R.over) return;
  }
  for (int c = 0; c < R.crosses; c++) {
    int a = -1, b = -1;
    for (int k = 0; k < MAX_TRAINS; k++) {
      if (covers(&R.tr[k], R.cross[c].ea, R.cross[c].sa, 9)) a = k;
      if (covers(&R.tr[k], R.cross[c].eb, R.cross[c].sb, 9)) b = k;
    }
    if (a >= 0 && b >= 0 && a != b) {
      bounce(&R.tr[a], WHY_CRASH);
      bounce(&R.tr[b], WHY_CRASH);
      rail_event(RE_CRASH, a, b);
      lose_heart();
      return;
    }
  }
  if (!R.endless && !R.queued && !busy) {
    R.over = R.won = true;
    rail_event(RE_WIN, -1, 0);
  }
}
