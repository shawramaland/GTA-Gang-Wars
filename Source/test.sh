#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for game in WZ_III WZ_VC; do
  echo "$game"
  for test in turf respect turfmap raid soldiers encounters cover streaming road ride street leisure wardrobe; do
    "${HOST_CXX:-g++}" -Wall -Wextra -Werror -std=c++17 -O2 -D"$game" "tests/$test.cpp" -o "$tmp/$game-$test"
    "$tmp/$game-$test"
  done
done
