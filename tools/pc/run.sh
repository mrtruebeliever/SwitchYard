#!/bin/bash
# The whole game on the computer, without an emulator: tools/pc/run.sh emery|gabbro command ..   (commands: see pc.c)
# Pictures land in $OUT; FLAGS="-DGAME_TEST" adds build flags. NOBUILD=1 skips compiling.
D=$(cd "$(dirname "$0")/../.." && pwd); P=$1; shift; export OUT=${OUT:-${TMPDIR:-/tmp}/switchyard}; export RES=$OUT/res; mkdir -p "$RES"
if [ -z "$NOBUILD" ]; then
  python3 - "$D" "$RES" <<'PY' || exit 1
import json, os, sys, numpy as np
from PIL import Image
D, R = sys.argv[1:]; ids = []
for i, m in enumerate(json.load(open(D + '/package.json'))['pebble']['resources']['media']):
    ids.append('#define RESOURCE_ID_%s %d' % (m['name'], i + 1))
    for p in ('emery', 'gabbro'):
        f = D + '/resources/' + m['file']; g = f.replace('.png', '~%s.png' % p); f = g if os.path.exists(g) else f
        im = Image.open(f)
        if im.mode != 'P': continue
        a = np.array(im); pal = np.array(im.getpalette()[:48] + [0] * 48)[:48].reshape(16, 3) // 85; al = np.full(16, 3)
        if 'transparency' in im.info: al[im.info['transparency'] if isinstance(im.info['transparency'], int) else 0] = 0
        a = np.pad(a, ((0, 0), (0, a.shape[1] & 1))); h, w = a.shape
        with open('%s/%d_%s.raw' % (R, i + 1, p), 'wb') as o: o.write(bytes([im.width & 255, im.width >> 8, h & 255, h >> 8]) + bytes((al << 6 | pal[:, 0] << 4 | pal[:, 1] << 2 | pal[:, 2]).astype(np.uint8) * (al > 0)) + (a[:, ::2] << 4 | a[:, 1::2]).astype(np.uint8).tobytes())
open(R + '/res_ids.h', 'w').write('\n'.join(ids) + '\n')
PY
  gcc -g -O1 -Wall -Wno-unused-function -Wno-format-truncation -Wno-return-type -fsanitize=address,undefined $([ $P = gabbro ] && echo -DPBL_ROUND) -DGAME_MUTE $FLAGS -Dmain=game_main -I"$D/tools/pc" -I"$RES" "$D"/src/c/*.c "$D/tools/pc/pc.c" -lm -o "$OUT/game_$P" || exit 1
fi
"$OUT/game_$P" "$@"
for f in "$OUT"/*.ppm; do [ -e "$f" ] && python3 -c "import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[1][:-3] + 'png')" "$f" && rm "$f"; done; true
