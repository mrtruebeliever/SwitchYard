# Switch Yard

Wisselwachter voor de Pebble Time 2 (en Pebble Round 2). Treintjes met een gezicht rijden uit de
tunnel; elk dier moet naar zijn eigen station. Zet de wissels op tijd goed.

24 levels in vier werelden (weide, zee, bergen, stad bij nacht) en een eindeloze lijn met highscore.
Elk level is een eigen spoorplan. Er komt telkens één ding bij: meer wissels, lange treinen, een
rondje, twee tunnels, een kruising met een sein, een expres, een spooktrein.

## Spelen

| Knop | In het spel | In menu's en op de kaart |
| --- | --- | --- |
| **OMHOOG** | bovenste wissel of sein | vorige |
| **SELECT** | middelste | kiezen |
| **OMLAAG** | onderste | volgende |
| **TERUG** | pauze | terug |

- Het blauwe bordje bij een wissel toont welke knop erbij hoort. Is er maar één wissel, dan werkt elke knop.
- Op een wissel tikken kan ook. Links van 46 pixels doet aanraken niets (daar meet het scherm soms verkeerd).
- De gele pijl toont waar de trein heen gaat. Knippert hij rood, dan staat hij verkeerd voor de trein die eraan komt.
- Boven de tunnel zie je wie er als volgende komt.
- Verkeerd station: de trein stuitert terug naar zijn tunnel en komt opnieuw. Dat kost een hartje.
  Drie hartjes over = drie sterren.
- Onder een trein zit een wissel vast (grijze pijl). Behalve bij een **lange trein**: wie dan drukt, trekt hem
  uit elkaar. Wacht op het rode lampje van de laatste wagen.
- **Sein**: rood wachten, groen rijden. Twee treinen tegelijk op de kruising botsen.
- **Spooktrein**: laat zijn kleur alleen bij het vertrek zien en daarna af en toe.

Opties: **EASY** (tragere treinen, geen hartjes kwijt, wissels altijd veilig), geluid 0-3, trillen.

## Voor wie verder kijkt

Alle spoorplannen en dienstregelingen staan in `tools/levels.py`; tekening en beweging gebruiken dezelfde bochten.

```
python3 tools/plan.py /tmp/plan.png        # alle plannen op één plaatje, met controle op krappe bochten en overlap
python3 tools/gen_levels.py                # -> src/c/levels.h (ook bomen en huizen, om de sporen heen)
python3 tools/gen_art.py                   # alle tekeningen, src/c/art.h en de lijst in package.json
tools/run_sim.sh                           # speelt alle levels: haalbaar met 3 sterren, hoe moeilijk, geen dood punt
python3 tools/tune.py 12 13                # moeilijkheid bij andere tussentijden ('pace' in levels.py)
tools/pc/run.sh emery wait:3000 shot:a     # het hele spel op de pc, zonder emulator (opdrachten: tools/pc/pc.c)
GAME_MUTE=1 pebble build                   # voor de emulator, die heeft geen luidspreker
GAME_MUTE=1 GAME_TEST=1 GAME_OPEN=1 GAME_FAST=1 pebble build   # een robot speelt alle levels, vier keer zo snel
GAME_PERF=1 pebble build                   # logt tekentijd en vrij geheugen
python3 tools/release.py                   # build/SwitchYard-release.pbw
```
