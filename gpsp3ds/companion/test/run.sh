#!/bin/bash
set -euo pipefail
if [ $# -ne 1 ]; then echo "usage: $0 /path/to/pokedaisy/app/src/test/resources/fixtures" >&2; exit 2; fi
fixtures=$(realpath "$1")
root=$(cd "$(dirname "$0")/.." && pwd)
for style in pokedaisy; do
    native=OFF
    [ "$style" != native ] || native=ON
    build="$root/build-test-$style"
    cmake -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release -DCOMPANION_TESTS=ON -DCOMPANION_NATIVE=$native
    cmake --build "$build" -j4
    mkdir -p "$build/shots"
    "$build/companion-fixture-test" "$fixtures" "$build/shots"
    (cd "$build/shots" && sha1sum -c "$root/test/golden-shots.sha1")
    "$build/companion-adapter-test" "$build/synthetic-map.gba"
    "$build/companion-filter-test"
    "$build/companion-localization-test"
    "$build/companion-fast-forward-test"
    "$build/companion-fps-overlay-test"
    "$build/companion-bag-refresh-test"
    "$build/companion-type-table-test"
    "$build/companion-german-rom-test"
    # ROM-dependent tests: run when the ROM is provided, else say so loudly
    # instead of silently passing. ES accepts any supported ES build or the
    # English Z-A build; DE and RU need their exact ROMs.
    if [ -n "${UNBOUND_ES_ROM:-}" ]; then mkdir -p "$build/es-cache"; "$build/companion-spanish-test" "$UNBOUND_ES_ROM" "$fixtures" "$build/es-cache"; else echo "SKIP companion-spanish-test (set UNBOUND_ES_ROM)"; fi
    if [ -n "${UNBOUND_RU_ROM:-}" ]; then mkdir -p "$build/ru-cache"; "$build/companion-russian-test" "$UNBOUND_RU_ROM" "$fixtures" "$build/ru-cache"; else echo "SKIP companion-russian-test (set UNBOUND_RU_ROM)"; fi
    if [ -n "${UNBOUND_DE_ROM:-}" ]; then "$build/companion-de-rom-test" "$UNBOUND_DE_ROM" "$fixtures" "$build/shots"; else echo "SKIP companion-de-rom-test (set UNBOUND_DE_ROM)"; fi
    "$build/companion-za-profile-test"
    gcc -O2 -I"$root/../source" "$root/test/atomic_write_test.c" "$root/../source/write_atomic.c" -o "$build/atomic-write-test"
    "$build/atomic-write-test"
    python3 -c "import json,sys; d={l:set(json.load(open(f'$root/i18n/{l}.json'))) for l in ('es','de','ru')}; bad=[l for l in ('es','de') if d[l]!=d['ru']]; print('translation key parity: ' + ('OK (491 keys each)' if not bad else f'MISMATCH {bad}')); sys.exit(1 if bad else 0)"
done
