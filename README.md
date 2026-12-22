# Switch Yard

A railway puzzle game for the Pebble Time 2 (emery) and the round Pebble Round 2
(gabbro). Little trains with faces roll out of the tunnel, and every animal has
to get to its own station. Set the switches in time.

![Switch Yard](store/banner-720x320.png)

## Controls

| Button | In the game | In menus and on the map |
|---|---|---|
| **UP** | top switch or signal | previous |
| **SELECT** | middle one | choose |
| **DOWN** | bottom one | next |
| **BACK** | pause | back |

The blue sign next to a switch shows which button works it. With only one switch,
any button will do. You can also tap a switch.

## Gameplay

- 24 levels in four worlds (meadow, seaside, mountains, city at night) and an
  endless line with a high score. Every level is its own track plan.
- The yellow arrow shows where the train will go. It flashes red when it is wrong
  for the train that is coming. Above the tunnel you see who is next.
- **Wrong station:** the train bounces back to its tunnel and comes again. That
  costs a heart. Three hearts left = three stars.
- A switch is locked while a train is on it (grey arrow). Except under a **long
  train**: press then, and you pull it apart. Wait for the red light on the last
  wagon.
- **Signal:** red is wait, green is go. Two trains on the crossing collide.
- **Ghost train:** only shows its colour when it leaves, and now and then after.
- **Options:** EASY (slower trains, no hearts lost, switches always safe), sound,
  vibration.

The game was tried on a Pebble Time 2. The Pebble Round 2 version has only been
tested in the emulator; that watch has no speaker, so it is silent there.

## Building

```sh
pebble build
python3 tools/release.py                   # build/SwitchYard-release.pbw, for the store
GAME_MUTE=1 pebble build                   # for the emulator, which has no speaker
GAME_MUTE=1 GAME_TEST=1 GAME_OPEN=1 GAME_FAST=1 pebble build   # a robot plays every level
python3 tools/plan.py /tmp/plan.png        # all track plans in one picture, with checks
python3 tools/gen_levels.py                # track plans and timetables -> src/c/levels.h
python3 tools/gen_art.py                   # all pictures
tools/run_sim.sh                           # plays every level: can it be done with three stars?
tools/pc/run.sh emery wait:3000 shot:a     # the whole game on the computer, without emulator
```

Always build a release without those flags.

All track plans and timetables are in `tools/levels.py`; drawing and movement use
the same curves.

More pictures and the store text are in [store/](store/). Dutch version of this
page: [README.nl.md](README.nl.md).

## License

MIT, see [LICENSE](LICENSE).
