// Plays every level without a watch, to prove that they can be won and to measure how hard they are.
//   cd SwitchYard && for r in "" -DPBL_ROUND; do gcc -g -O1 -Wall -fsanitize=address,undefined $r -Isrc/c tools/sim.c src/c/rail.c -o /tmp/sim && /tmp/sim; done
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rail.h"

static int n_ev[16], verbose;
static uint32_t rs = 1;
static int rr(int n) { rs = rs * 1103515245u + 12345u; return (rs >> 16) % n; }
static const char *EV[] = {"spawn", "arrive", "in", "WRONG", "SPLIT", "CRASH", "flip", "LOCKED", "win", "lose", "cow"};
void rail_event(RailEvent e, int t, int x) {
  n_ev[e]++;
  if (verbose && e != RE_COW) printf("%6.2f %s train %d (%c) %d\n", R.step * STEP_MS / 1000., EV[e], t, t >= 0 ? "cfpebx"[R.tr[t].animal] : '-', x);
}

// A player with one pair of eyes: it sees a need, needs 'react' ms before the thumb presses, does one
// thing at a time and never presses more than three times a second.
typedef struct { int react, spread, slip; } Player;   // ms, +- ms, wrong per 1000 presses
static struct { int ctl, left, cool, presses; } P;

// What each button should do now: 1 = press. Urgency in steps (small = first).
static int32_t speed_of(const Train *t) { return t->type & T_EXPRESS ? R.speed * 17 / 10 : R.speed; }

// Steps from now until a train is on that crossing, over which edges it goes as things stand (best way)
static bool window(const Train *t, int edge, int at, int *in, int *out) {
  int e = t->hist[t->n - 1];
  int32_t d = -t->s, v = speed_of(t);
  for (int i = t->n - 1; i >= 0; i--) {
    if (i < t->n - 1) d -= R.len[t->hist[i]] * ONE;
    if (t->hist[i] == edge) {
      int32_t a = d + at * ONE;
      *in = (a - 10 * ONE) / v; *out = (a + (10 + rail_train_len(t)) * ONE) / v;
      return *out >= 0;
    }
  }
  d = -t->s;
  for (int i = 0; i < 7; i++) {
    int n = R.def->edge[e].to, k = R.def->node[n].kind;
    d += R.len[e] * ONE;
    if (k >= NODE_STATION) return false;
    e = k == NODE_JUNCTION ? R.out[n][rail_want(t, n)] : R.out[n][0];
    if (e == edge) {
      int32_t a = d + at * ONE;
      *in = (a - 10 * ONE) / v; *out = (a + (10 + rail_train_len(t)) * ONE) / v;
      return true;
    }
  }
  return false;
}

static int need(int ctl, int *urgent) {
  int n = R.def->ctl[ctl];
  *urgent = 1 << 28;
  if (R.def->node[n].kind == NODE_JUNCTION) {
    if (rail_locked(n)) return 0;
    for (int k = 0; k < MAX_TRAINS; k++) {   // a long train on it: hands off
      const Train *t = &R.tr[k];
      if (t->state != TR_RUN && t->state != TR_IN) continue;
      for (int i = 1; i < t->n; i++) {
        if (R.def->edge[t->hist[i]].from != n) continue;
        int32_t p = t->s;
        for (int j = t->n - 2; j >= i; j--) p += R.len[t->hist[j]] * ONE;
        if (p <= (rail_train_len(t) + 1) * ONE) return 0;
      }
    }
    int32_t best = 1 << 28;
    int want = -1;
    for (int k = 0; k < MAX_TRAINS; k++) {
      const Train *t = &R.tr[k];
      int32_t d;
      if (t->state != TR_RUN || (t->n == 1 && t->s < 20 * ONE)) continue;
      // through earlier junctions the way it should go
      int e = t->hist[t->n - 1];
      d = R.len[e] * ONE - t->s;
      for (int i = 0; i < 6; i++) {
        int m = R.def->edge[e].to, kd = R.def->node[m].kind;
        if (kd >= NODE_STATION) break;
        if (m == n) { if (d * 256 / speed_of(t) < best) { best = d * 256 / speed_of(t); want = rail_want(t, n); } break; }
        e = kd == NODE_JUNCTION ? R.out[m][rail_want(t, m)] : R.out[m][0];
        d += R.len[e] * ONE;
      }
    }
    if (R.queued && !(R.queue[0].type & T_GHOST) && R.since >= R.queue[0].wait - PREVIEW) {   // the sign above the tunnel shows who comes next
      int nr = 0, e = -1, a = R.queue[0].animal;
      for (int m = 0; m < R.def->nodes; m++) if (R.def->node[m].kind == NODE_TUNNEL && nr++ == R.queue[0].tunnel) e = R.out[m][0];
      int32_t v = R.queue[0].type & T_EXPRESS ? R.speed * 17 / 10 : R.speed, late = R.queue[0].wait - R.since;
      int32_t d = R.len[e] * ONE + (late > 0 ? late : 0) * v;
      for (int i = 0; i < 6; i++) {
        int m = R.def->edge[e].to, kd = R.def->node[m].kind;
        if (kd >= NODE_STATION) break;
        int w = kd == NODE_JUNCTION && R.dist[R.out[m][1]][a] < R.dist[R.out[m][0]][a];
        if (m == n) { if (d / v * 256 < best) { best = d / v * 256; want = w; } break; }
        e = R.out[m][w];
        d += R.len[e] * ONE;
      }
    }
    if (want < 0 || R.sw[n] == want) return 0;
    *urgent = best / 256;
    return 1;
  }
  // a signal: red when the first train before it would meet another one on a crossing
  int32_t near = 1 << 28;
  const Train *t = NULL;
  for (int k = 0; k < MAX_TRAINS; k++) {
    const Train *o = &R.tr[k];
    if (o->state != TR_RUN) continue;
    int e = o->hist[o->n - 1];
    int32_t d = R.len[e] * ONE - o->s;
    if (R.def->edge[e].to == n && d < near) { near = d; t = o; }
  }
  if (!t) return 0;
  int red = 0, wait = R.sw[n] ? 14 : 4;   // a train that stands still needs time to get going
  for (int c = 0; c < R.crosses; c++) {
    for (int side = 0; side < 2; side++) {
      int e1 = side ? R.cross[c].eb : R.cross[c].ea, s1 = side ? R.cross[c].sb : R.cross[c].sa;
      int e2 = side ? R.cross[c].ea : R.cross[c].eb, s2 = side ? R.cross[c].sa : R.cross[c].sb;
      int a0, a1, b0, b1;
      if (!window(t, e1, s1, &a0, &a1)) continue;
      if (e1 != R.out[n][0]) {   // only the line behind this signal
        int f = R.def->edge[R.out[n][0]].to; bool ok = false;
        for (int o = 0; o < 2; o++) if (R.out[f][o] == e1) ok = true;
        if (!ok) continue;
      }
      for (int k = 0; k <= MAX_TRAINS; k++) {
        Train next = {.state = TR_FREE};
        if (k == MAX_TRAINS && R.queued && R.since >= R.queue[0].wait - PREVIEW) {   // the sign above the tunnel; that a ghost comes is enough to know here
          int nr = 0;
          for (int m = 0; m < R.def->nodes; m++) if (R.def->node[m].kind == NODE_TUNNEL && nr++ == R.queue[0].tunnel) next.hist[0] = R.out[m][0];
          next.state = TR_RUN; next.n = 1; next.animal = R.queue[0].animal; next.type = R.queue[0].type; next.cars = next.type & T_LONG ? 4 : 2;
          int late = R.queue[0].wait - R.since;
          next.s = -(late > 0 ? late : 0) * speed_of(&next);
        }
        const Train *o = k == MAX_TRAINS ? &next : &R.tr[k];
        if (o == t || (o->state != TR_RUN && o->state != TR_IN)) continue;
        if (!window(o, e2, s2, &b0, &b1)) continue;
        if (a0 - 4 < b1 && b0 < a1 + wait + (P.left > 0 ? 10 : 10)) red = 1;
      }
    }
  }
  if (R.sw[n] == red) return 0;
  *urgent = red ? near / speed_of(t) : 60;
  if (red && near < 0) return 0;
  return 1;
}

static void think(const Player *p) {
  int best = -1, bu = 1 << 29, u;
  if (P.cool > 0) P.cool -= STEP_MS;
  for (int c = 0; c < R.def->ctls; c++) if (need(c, &u) && u < bu) { bu = u; best = c; }
  if (P.ctl >= 0 && !need(P.ctl, &u)) P.ctl = -1;               // no longer needed
  if (P.ctl < 0 && best >= 0) { P.ctl = best; P.left = p->react + (p->spread ? rr(2 * p->spread) - p->spread : 0); }
  if (P.ctl < 0) return;
  P.left -= STEP_MS;
  if (P.left > 0 || P.cool > 0) return;
  P.presses++;
  P.cool = 334;
  int c = P.ctl;
  if (p->slip && rr(1000) < p->slip) c = rr(R.def->ctls);
  rail_flip(c);
  P.ctl = -1;
}

static int gap_pc = 100, new_speed;   // for tools/tune.py
static int play(int level, bool easy, const Player *p, uint32_t seed, int max_s) {   // hearts left, -1 = never ended
  memset(&P, 0, sizeof P);
  P.ctl = -1;
  rs = seed * 7919 + 1;
  rail_load(level, easy, seed);
  if (gap_pc != 100) for (int i = 1; i < R.queued; i++) R.queue[i].wait = R.queue[i].wait * gap_pc / 100;
  if (new_speed) R.speed = new_speed * ONE * STEP_MS / 1000;
  for (int i = 0; i < max_s * 1000 / STEP_MS && !R.over; i++) {
    if (p) think(p);
    rail_step();
  }
  return R.over ? R.hearts : -1;
}

int main(int argc, char **argv) {
  int bad = 0, only = argc > 1 ? atoi(argv[1]) - 1 : -1;
  verbose = only >= 0;
  static const Player HUMAN = {300, 0, 0};
  if (argc > 3) {   // level gap% speed: how hard is that?
    verbose = 0; gap_pc = atoi(argv[2]); new_speed = atoi(argv[3]);
    int slow = 0, lost = 0;
    for (int r = 300; r <= 3000; r += 50) { Player q = {r, 0, 0}; if (play(only, false, &q, 1, 400) == 3) slow = r; else break; }
    for (int s = 0; s < 40; s++) { Player q = {750, 350, 40}; play(only, false, &q, s + 1, 400); lost += R.mistakes; }
    printf("%d %d\n", slow, lost * 100 / 40);
    return 0;
  }
  if (verbose && getenv("REACT")) { Player q = {atoi(getenv("REACT")), 0, 0}; if (getenv("GAP")) gap_pc = atoi(getenv("GAP")); printf("hearts %d\n", play(only, false, &q, 1, 400)); return 0; }
  if (verbose) { printf("hearts %d\n", play(only, false, &HUMAN, 1, 400)); return 0; }
  printf("level secs trains press/min  300ms | slowest player with 3 stars | casual player: hearts lost, wins | easy  random(dead end?)\n");
  for (int l = 0; l < N_LEVELS; l++) {
    int h = play(l, false, &HUMAN, 1, 400);
    double secs = R.step * STEP_MS / 1000.;
    int presses = P.presses, trains = R.total;
    if (h != 3) { bad++; }
    int slow = 0;
    for (int r = 300; r <= 6000; r += 50) { Player q = {r, 0, 0}; if (play(l, false, &q, 1, 400) == 3) slow = r; else break; }
    int lost = 0, wins = 0;
    for (int s = 0; s < 60; s++) {
      Player q = {750, 350, 40};
      int g = play(l, false, &q, s + 1, 400);
      lost += R.mistakes; wins += g > 0;
    }
    int eh = play(l, true, &HUMAN, 1, 600), em = R.mistakes, stuck = 0;
    if (eh != 3 || em) bad++;
    // somebody presses at random for a minute, then a good player takes over: it must still end
    for (int s = 0; s < 40; s++) {
      memset(&P, 0, sizeof P); P.ctl = -1; rs = s + 5; rail_load(l, true, s);
      for (int i = 0; i < 60 * 30 && !R.over; i++) { if (!rr(12)) rail_flip(rr(R.def->ctls)); rail_step(); }
      for (int i = 0; i < 400 * 30 && !R.over; i++) { think(&HUMAN); rail_step(); }
      if (!R.over && !stuck) for (int k = 0; k < MAX_TRAINS; k++) if (R.tr[k].state) printf("   stuck, seed %d: %c edge %d>%d s %d n %d wait %d; sw G %d\n", s, "cfpebx"[R.tr[k].animal], R.def->edge[R.tr[k].hist[R.tr[k].n-1]].from, R.def->edge[R.tr[k].hist[R.tr[k].n-1]].to, (int)R.tr[k].s / ONE, R.tr[k].n, R.tr[k].waiting, R.sw[R.def->ctl[R.def->ctls-1]]);
      stuck += !R.over;
    }
    if (stuck) bad++;
    printf("%3d  %5.0f %5d %8.1f   %s | %5d ms | %.2f %3d%% | %s %s\n", l + 1, secs, trains, presses * 60 / secs, h == 3 ? "3 stars" : h < 0 ? "STUCK" : "FAILS", slow,
      lost / 60., wins * 100 / 60, eh == 3 && !em ? "ok" : "FAILS", stuck ? "STUCK" : "ok");
  }
  for (int easy = 0; easy < 2; easy++) for (int r = 300; r <= 900; r += 200) {
    long sum = 0; int min = 1 << 20, max = 0, st = 0;
    for (int s = 0; s < 40; s++) {
      Player q = {r, r / 3, r > 300 ? 15 : 0};
      play(ENDLESS, easy, &q, s, 600);
      if (R.score < min) min = R.score;
      if (R.score > max) max = R.score;
      sum += R.score; st += !R.over;
    }
    printf("endless%s, %d ms: %ld trains on average (%d-%d), %d%% still going after 10 minutes\n", easy ? " easy" : "", r, sum / 40, min, max, st * 100 / 40);
  }
  printf(bad ? "%d PROBLEMS\n" : "all levels fine\n", bad);
  return bad != 0;
}
