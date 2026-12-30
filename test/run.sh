#!/bin/sh
# The tests that need no board, a few seconds. Needs nothing but clang++ (or CXX=g++).
#   test/run.sh          everything
#   test/run.sh cell     only test_cell.cpp
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-clang++}"
OUT=$(mktemp -d "${TMPDIR:-/tmp}/smokecell-test.XXXXXX")
trap 'rm -rf "$OUT"' EXIT
FLAGS="-std=c++17 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all"
fail=0
names=""
# All at once: they share nothing. Each one's exit code tells how it went.
for f in test/test_*.cpp; do
  name=$(basename "$f" .cpp); name=${name#test_}
  if [ $# -gt 0 ] && [ "$1" != "$name" ]; then continue; fi
  names="$names $name"
  ( if $CXX $FLAGS -I lib/SmokeCell/src -I src -I test -I test/fake "$f" lib/SmokeCell/src/*.cpp -o "$OUT/$name" && "$OUT/$name"; then touch "$OUT/$name.ok"; fi ) > "$OUT/$name.txt" 2>&1 &
done
wait
for name in $names; do
  cat "$OUT/$name.txt"
  [ -f "$OUT/$name.ok" ] || { echo "FAIL $name"; fail=1; }
done
[ -n "$names" ] || { echo "no such test"; exit 1; }
if [ $fail = 0 ]; then echo "ALL PASSED"; else echo "SOMETHING FAILED"; fi
exit $fail
