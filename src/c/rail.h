#pragma once
#include <stdint.h>
#include <stdbool.h>

// The railway itself: tracks, switches, signals and trains. No drawing and no
// Pebble calls, so tools/sim.c can play every level on a computer.

#define N_LEVELS 24
#define ENDLESS N_LEVELS       // the plan of the endless line, once for every world
#define N_ANIMALS 6
#define N_KINDS 6              // chick, frog, pig, elephant, bunny, fox

#define MAX_NODES 13
#define MAX_EDGES 12
#define MAX_TRAINS 8
#define MAX_POINTS 560
#define MAX_HIST 8
#define MAX_CARS 4             // the engine counts as one
#define STEP_MS 33             // one step of the simulation
#define PREVIEW 60             // steps before a train leaves that its sign shows above the tunnel
#define ONE 256                // distances are in 1/256 pixel
#define PT_STEP 3              // pixels between two points of a track

// Lengths of a train in pixels
#define ENGINE_LEN 26
#define WAGON_LEN 22

enum { NODE_TUNNEL, NODE_JUNCTION, NODE_SIGNAL, NODE_MERGE, NODE_PASS, NODE_STATION };  // station: NODE_STATION + animal
enum { T_LONG = 1, T_EXPRESS = 2, T_GHOST = 4 };
enum { NEW_NOTHING, NEW_SWITCH, NEW_THREE, NEW_LONG, NEW_LOOP, NEW_TWO, NEW_SIGNAL, NEW_EXPRESS, NEW_GHOST };

typedef struct { uint8_t kind; int16_t x, y; int8_t hx, hy; } NodeDef;    // heading, length 100
typedef struct { uint8_t from, to; int16_t c[8]; } EdgeDef;               // a Bezier curve
typedef struct { uint8_t animal : 3, type : 3, tunnel : 1; uint8_t gap; } TrainDef;  // gap in tenths of a second
typedef struct { uint8_t what, x, y; } DecorDef;                          // x and y halved
typedef struct {
  const NodeDef *node; const EdgeDef *edge; const TrainDef *train; const DecorDef *decor;
  uint8_t nodes, edges, trains, decors;
  uint8_t ctl[3]; int16_t badge[3][2]; uint8_t ctls;   // junctions and signals from top to bottom
  uint8_t world, evening, flip, speed, warn, news;
  uint8_t cow[2];                                      // edge + 1 where a cow stands, 0 = none
} LevelDef;
typedef struct { EdgeDef edge[7]; int16_t stop[6][2]; const DecorDef *decor; uint8_t decors; } MapDef;
extern const LevelDef LEVEL[N_LEVELS + 4];
extern const MapDef MAP[4];

typedef struct { int16_t x, y; } Pt;                   // 1/16 pixel

enum { TR_FREE, TR_RUN, TR_IN, TR_BOUNCE };            // on the way, driving into its station, flying back
enum { WHY_WRONG, WHY_SPLIT, WHY_CRASH };
typedef struct {
  uint8_t state, animal, type, tunnel, cars, why;
  uint8_t hist[MAX_HIST], n;    // edges, the newest last
  int32_t s;                    // the nose, along the newest edge
  int16_t v;                    // 1/256 pixel per step
  int16_t t;                    // steps in this state
  bool waiting, warned;
  uint16_t id;
} Train;

#define GHOST_SHOWS(tr) ((tr)->t < 45 || (tr)->t % 90 < 24)   // a ghost shows its colour when it leaves and now and then

typedef enum { RE_SPAWN, RE_ARRIVE, RE_IN, RE_WRONG, RE_SPLIT, RE_CRASH, RE_FLIP, RE_LOCKED, RE_WIN, RE_LOSE, RE_COW } RailEvent;
void rail_event(RailEvent e, int train, int extra);    // the owner of the railway writes this one

typedef struct {
  const LevelDef *def;
  Pt pt[MAX_POINTS]; int16_t first[MAX_EDGES + 1]; int16_t len[MAX_EDGES];   // len in pixels
  int8_t out[MAX_NODES][2];     // edges that leave a node, -1 = none
  uint8_t sw[MAX_NODES];        // which one is chosen; for a signal 1 = red
  int16_t loop;                 // pixels of track that trains can go round on, 0 = no loop
  int8_t owner[MAX_NODES];      // merges: the train that has the right of way
  struct { uint8_t ea, eb; int16_t sa, sb; } cross[4]; uint8_t crosses;
  uint16_t dist[MAX_EDGES][N_ANIMALS];  // from the start of this edge to that station, NOWAY = cannot
  Train tr[MAX_TRAINS];
  struct { uint8_t animal, type, tunnel; int16_t wait; } queue[24]; uint8_t queued;  // still to come, the first is next
  int16_t since;                // steps since the last departure
  uint8_t hearts, total, home, mistakes;
  bool easy, endless, over, won;
  int32_t speed;                // 1/256 pixel per step
  uint8_t cow_gone;             // bits
  uint16_t next_id;
  uint32_t seed, step;
  int32_t score;
} Rail;
#define NOWAY 0xFFFF
extern Rail R;

void rail_load(int level, bool easy, uint32_t seed);
void rail_curves(const EdgeDef *e, int n);             // only the tracks, for the world map
void rail_step(void);
bool rail_flip(int ctl);                               // button 0..2; false = locked under a train
Train *rail_on(int node);                             // the train that is on this junction
bool rail_locked(int node);                            // a train is on this junction
void rail_at(int edge, int32_t s, int *x16, int *y16);
bool rail_train_at(const Train *t, int32_t back, int *x16, int *y16);   // 'back' behind the nose; false = still in the tunnel or already inside
int rail_car_back(int car);                            // middle of that car behind the nose, pixels
int rail_train_len(const Train *t);
int rail_dir(int dx, int dy);                          // 0..31, 0 = right, 8 = down
int rail_ctl_of(int node);                             // which button, -1 = none
int rail_wrong_at(const Train *t, int *steps);         // the junction that will send it the wrong way, -1 = fine
int rail_want(const Train *t, int node);               // which way it must go at this junction: 0, 1, or -1 = both are fine
