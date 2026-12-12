#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
python3 tools/gen_lcd_font.py "$tmp/lcd_aa_generated.h"
node --check docs/codec.js
node --check docs/manager.js
node --check docs/lcd.js
node tests/benchmark_natural.js
node tests/benchmark_adaptive.js
node tests/benchmark_vbr.js
node tests/test_progress.mjs
node tests/make_fixture.js "$tmp"
python3 - "$tmp" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]);b=(p/'fixture.spb').read_bytes();(p/'testbank.h').write_text('static const uint8_t senpai_bank[]={'+','.join(map(str,b))+'};\n#define senpai_bank_size ((uint32_t)sizeof(senpai_bank))\n')
PY
cc -O2 -fsanitize=undefined -fno-sanitize-recover=undefined tests/host.c -o "$tmp/host"
"$tmp/host" "$tmp"
"$tmp/host" "$tmp" legacy
"$tmp/host" "$tmp" bitmap
"$tmp/host" "$tmp" scroll
"$tmp/host" "$tmp" aa
"$tmp/host" "$tmp" bad-scroll
"$tmp/host" "$tmp" bad-rank
"$tmp/host" "$tmp" vbr
"$tmp/host" "$tmp" exact
"$tmp/host" "$tmp" bad-vbr
cc -O2 -fsanitize=undefined -fno-sanitize-recover=undefined -Itests -I"$tmp" tests/transport.c -o "$tmp/transport"
"$tmp/transport"
cc -Wall -Wextra -Itests -I"$tmp" -c src/main.c -o "$tmp/main.o"
python3 tests/test_patch.py "$tmp"
python3 -m py_compile tools/build_local.py
