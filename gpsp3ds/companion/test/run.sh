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
    "$build/companion-adapter-test" "$build/synthetic-map.gba"
    "$build/companion-filter-test"
    "$build/companion-localization-test"
    "$build/companion-fast-forward-test"
    "$build/companion-fps-overlay-test"
    "$build/companion-bag-refresh-test"
    "$build/companion-type-table-test"
    "$build/companion-german-rom-test"
    if [ -n "${UNBOUND_DE_ROM:-}" ]; then "$build/companion-de-rom-test" "$UNBOUND_DE_ROM" "$fixtures" "$build/shots"; fi
    "$build/companion-za-profile-test"
    gcc -O2 -I"$root/../source" "$root/test/atomic_write_test.c" "$root/../source/write_atomic.c" -o "$build/atomic-write-test"
    "$build/atomic-write-test"
done
