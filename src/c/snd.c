#include "snd.h"
#include "player.h"

// Pitches stay at A4 (69) and up: a watch speaker barely moves air below
// about 400 Hz. GAME_MUTE=1 pebble build never touches the speaker, for the
// emulator, which has none.

uint8_t g_volume = 2;
bool g_vibes = true;

#define SI SpeakerWaveformSine
#define SQ SpeakerWaveformSquare
#define TR SpeakerWaveformTriangle
#define SW SpeakerWaveformSawtooth
#define A(name, ...) static const SpeakerNote name[] = {__VA_ARGS__}

// {midi note, waveform, ms, velocity 0-127 (0 = rest), 0}
A(CHUFF, {70, SW, 12, 26, 0}, {69, SQ, 14, 16, 0});
A(CHUFF2, {72, SW, 10, 20, 0}, {71, SQ, 12, 12, 0});
A(MENU, {84, SQ, 30, 60, 0});
A(OK, {84, SQ, 50, 80, 0}, {91, SQ, 90, 80, 0});
A(FLIP, {76, SQ, 14, 90, 0}, {0, SI, 24, 0, 0}, {88, SQ, 24, 90, 0});
A(FLOP, {88, SQ, 14, 90, 0}, {0, SI, 24, 0, 0}, {76, SQ, 24, 90, 0});
A(LOCKED, {72, SQ, 30, 60, 0}, {0, SI, 20, 0, 0}, {72, SQ, 30, 60, 0});
A(WHISTLE, {86, TR, 90, 70, 0}, {89, TR, 60, 80, 0}, {0, SI, 30, 0, 0}, {89, TR, 200, 80, 0}, {88, TR, 60, 50, 0});
A(EXPRESS, {88, SQ, 60, 70, 0}, {93, SQ, 60, 70, 0}, {88, SQ, 60, 70, 0}, {93, SQ, 60, 70, 0}, {96, SQ, 160, 70, 0});
A(GHOST, {81, SI, 80, 60, 0}, {82, SI, 80, 80, 0}, {84, SI, 90, 90, 0}, {86, SI, 90, 90, 0}, {84, SI, 90, 80, 0}, {82, SI, 90, 70, 0}, {81, SI, 160, 50, 0});
A(MOO, {72, SW, 60, 70, 0}, {76, SW, 90, 90, 0}, {75, SW, 160, 90, 0}, {74, SW, 120, 80, 0}, {71, SW, 90, 60, 0});
A(WRONG, {81, TR, 50, 90, 0}, {76, TR, 50, 90, 0}, {84, TR, 60, 90, 0}, {79, TR, 60, 90, 0}, {74, TR, 70, 80, 0}, {70, TR, 160, 80, 0});
A(CRASH, {72, SW, 30, 100, 0}, {79, SQ, 30, 100, 0}, {70, SW, 40, 100, 0}, {0, SI, 30, 0, 0}, {88, TR, 60, 90, 0}, {82, TR, 60, 90, 0}, {76, TR, 60, 90, 0}, {70, TR, 180, 80, 0});
A(STAR1, {84, SQ, 60, 80, 0}, {88, SQ, 120, 80, 0});
A(STAR2, {86, SQ, 60, 80, 0}, {91, SQ, 120, 80, 0});
A(STAR3, {88, SQ, 60, 90, 0}, {91, SQ, 60, 90, 0}, {96, SQ, 240, 90, 0});
// "all aboard": the tune when every train is home
A(WIN, {79, SQ, 90, 80, 0}, {79, SQ, 90, 80, 0}, {84, SQ, 180, 90, 0}, {83, SQ, 90, 80, 0}, {84, SQ, 90, 80, 0}, {88, SQ, 180, 90, 0}, {86, SQ, 90, 80, 0}, {84, SQ, 90, 80, 0},
       {86, SQ, 90, 85, 0}, {88, SQ, 90, 85, 0}, {91, SQ, 360, 95, 0}, {91, TR, 160, 40, 0});
A(LOSE, {79, TR, 160, 80, 0}, {77, TR, 160, 80, 0}, {76, TR, 160, 80, 0}, {74, TR, 160, 70, 0}, {72, TR, 420, 70, 0});
A(TITLE, {76, SQ, 110, 60, 0}, {79, SQ, 110, 60, 0}, {84, SQ, 110, 70, 0}, {79, SQ, 110, 60, 0}, {86, SQ, 110, 70, 0}, {84, SQ, 110, 60, 0}, {79, SQ, 220, 60, 0},
         {76, SQ, 110, 60, 0}, {79, SQ, 110, 60, 0}, {84, SQ, 110, 70, 0}, {88, SQ, 110, 70, 0}, {86, SQ, 110, 70, 0}, {83, SQ, 110, 60, 0}, {84, SQ, 330, 70, 0});
A(HIGH, {84, SQ, 80, 90, 0}, {88, SQ, 80, 90, 0}, {91, SQ, 80, 90, 0}, {96, SQ, 80, 90, 0}, {91, SQ, 80, 90, 0}, {96, SQ, 80, 90, 0}, {100, SQ, 360, 90, 0});

typedef struct { const SpeakerNote *n; uint8_t count, level; } Def;
#define D(a, level) {a, ARRAY_LENGTH(a), level}
// level: a sound with a lower level never cuts off one with a higher level
static const Def DEFS[S_COUNT] = {
  [S_CHUFF] = D(CHUFF, 0), [S_CHUFF2] = D(CHUFF2, 0), [S_MENU] = D(MENU, 1), [S_OK] = D(OK, 1), [S_FLIP] = D(FLIP, 2), [S_FLOP] = D(FLOP, 2),
  [S_LOCKED] = D(LOCKED, 2), [S_WHISTLE] = D(WHISTLE, 1), [S_EXPRESS] = D(EXPRESS, 1), [S_GHOST] = D(GHOST, 1), [S_MOO] = D(MOO, 2),
  [S_WRONG] = D(WRONG, 4), [S_CRASH] = D(CRASH, 4), [S_STAR1] = D(STAR1, 5), [S_STAR2] = D(STAR2, 5), [S_STAR3] = D(STAR3, 5),
  [S_WIN] = D(WIN, 5), [S_LOSE] = D(LOSE, 5), [S_TITLE] = D(TITLE, 1), [S_HIGH] = D(HIGH, 5),
};

static uint32_t now_ms(void) {
  time_t s;
  uint16_t ms;
  time_ms(&s, &ms);
  return (uint32_t)s * 1000 + ms;
}

static uint32_t s_until;
static uint8_t s_level;

static bool enabled(void) {
#ifdef GAME_MUTE
  return false;
#else
  return g_volume && !quiet_time_is_active() && !speaker_is_muted();
#endif
}

static const uint8_t V[4] = {0, 28, 56, 80};

static void play(const Def *d) {
  uint32_t now = now_ms();
  if (!enabled()) return;
  if ((int32_t)(s_until - now) > 0 && d->level < s_level) return;
  uint32_t len = 0;
  for (int i = 0; i < d->count; i++) len += d->n[i].duration_ms;
  s_until = now + len;
  s_level = d->level;
  player_notes(d->n, d->count, V[g_volume & 3], V[g_volume & 3], 1);
}

void sfx(Sfx s) { play(&DEFS[s]); }

void snd_bell(int animal) {
  static const uint8_t TONE[6] = {84, 86, 88, 91, 93, 96};
  static SpeakerNote n[4];   // must stay while it plays
  int m = TONE[animal % 6];
  n[0] = (SpeakerNote){m, SI, 90, 110, 0};
  n[1] = (SpeakerNote){m, SI, 60, 60, 0};
  n[2] = (SpeakerNote){m, SI, 110, 110, 0};
  n[3] = (SpeakerNote){m, SI, 180, 45, 0};
  play(&(Def){n, 4, 3});
}

void snd_stop(void) {
  s_until = now_ms();
  player_stop();
}

void buzz(int ms) {
  if (!g_vibes || quiet_time_is_active()) return;
  static uint32_t seg[1];
  seg[0] = ms;
  vibes_enqueue_custom_pattern((VibePattern){.durations = seg, .num_segments = 1});
}
