#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}" DEVKITARM="${DEVKITARM:-/opt/devkitpro/devkitARM}" CTRULIB="${CTRULIB:-/opt/devkitpro/libctru}"
export PATH="$DEVKITPRO/tools/bin:$DEVKITARM/bin:$PATH"
# The mounted checkout belongs to the host user; this container is ephemeral.
# A linked worktree's .git file points at a host path that may not exist in
# here, which makes even `git config` fail; that is fine (version falls back
# to "unknown"), so never let it abort the build.
git config --global --add safe.directory "$PWD" 2>/dev/null || true
mkdir -p gpsp3ds/gen gpsp3ds/lib/lib gpsp3ds/out
# The core objects live in the repo root; always rebuild them from clean so
# a header change can never silently relink stale objects from another branch.
make platform=ctr clean >/dev/null 2>&1 || true
make platform=ctr PROFILE=1 -j"${JOBS:-$(nproc)}"
cp gpsp_libretro_ctr.a gpsp3ds/lib/lib/libgpsp.a
cd gpsp3ds
companion_icon=res/unbound-dual-hoopa-icon.png
picasso -o gen/uishader.shbin -h gen/uishader.shbin.h res/uishader.v.pica res/uishader.g.pica
(cd gen && raw2c uishader.shbin)
for style in pokedaisy; do
    native=OFF
    [ "$style" != native ] || native=ON
    cmake -S companion -B companion/build-$style -DCMAKE_TOOLCHAIN_FILE=/repo/gpsp3ds/companion/toolchain.cmake -DCMAKE_BUILD_TYPE=Release -DCOMPANION_NATIVE=$native
    cmake --build companion/build-$style -j"${JOBS:-$(nproc)}"
    cp companion/build-$style/libcompanion.a lib/lib/libcompanion-$style.a
    rm -f unbound-dual.smdh
    make -f gpsp3d.mk CORE=.. BUILD=build-$style TARGET=unbound-dual COMPANION_LIB=companion-$style APP_TITLE="Unbound Dual" APP_DESCRIPTION="Unbound Dual v0.2.1 UI Audit preview" ICON="$companion_icon" -j"${JOBS:-$(nproc)}"
    cp unbound-dual.3dsx out/
done

# CIA tools are pinned official releases, cached locally outside source packages.
python3 tools/companion-cia-tools.py
export PATH="$PWD/.cia-tools:$PATH"
mkdir -p build-cia-companion
bannertool makesmdh -s "Unbound Dual" -l "Unbound Dual v0.2.1 UI Audit preview" -p "gpSP / PokeDaisy" -f visible,allow3d,recordusage,extendedbanner -i "$companion_icon" -o build-cia-companion/app.icn
bannertool makebanner -i res/unbound-dual-home-banner-screenshots.png -a res/silent.wav -o build-cia-companion/banner.bnr
makerom -f cia -o out/unbound-dual.cia -rsf res/app.rsf -exefslogo -elf unbound-dual.elf -icon build-cia-companion/app.icn -banner build-cia-companion/banner.bnr -DAPP_TITLE="UnboundD" -DAPP_PRODUCT_CODE="CTR-UBCP" -DAPP_UNIQUE_ID=0xBAC82 -DAPP_SYSTEM_MODE=64MB -DAPP_SYSTEM_MODE_EXT=124MB -DAPP_ENCRYPTED=false -major 0 -minor 2 -micro 0
cp ../LICENSE ../COPYING ../NOTICE ../THIRD_PARTY_NOTICES.md out/
