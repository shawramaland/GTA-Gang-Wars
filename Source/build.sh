#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
cc=${CC:-i686-w64-mingw32-gcc-posix}
cxx=${CXX:-i686-w64-mingw32-g++-posix}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mh=vendor/minhook
for file in buffer hook trampoline hde/hde32; do
  "$cc" -O2 -DNDEBUG -c "$mh/src/$file.c" -o "$tmp/${file##*/}.o"
done
mkdir -p '../Install/GTA III' '../Install/Vice City'
cp "$mh/LICENSE.txt" ../Install/MinHook-LICENSE.txt
build_game() {
  "$cxx" -std=c++17 -Wall -Wextra -O2 -DNDEBUG -D"$1" -I"$mh/include" -shared -static \
    -static-libgcc -static-libstdc++ -Wl,--kill-at,--no-insert-timestamp,--exclude-all-symbols -s \
    Classic.cpp "$tmp"/*.o -luser32 -lkernel32 -o "../Install/$2.asi"
  cp WarZones.ini "../Install/$2.ini"
}
build_game WZ_III 'GTA III/GTAIIIWarZones'
build_game WZ_VC 'Vice City/ViceCityWarZones'
