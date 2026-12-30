#!/bin/sh
# The tests that need no board. Needs nothing but clang++ (or CXX=g++).
#   test/run.sh          everything
#   test/run.sh cell     only test_cell.cpp
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-clang++}"
OUT=$(mktemp -d "${TMPDIR:-/tmp}/smokecell-test.XXXXXX")
trap 'rm -rf "$OUT"' EXIT
FLAGS="-std=c++17 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all"
fail=0
ran=0
for f in test/test_*.cpp; do
  name=$(basename "$f" .cpp); name=${name#test_}
  if [ $# -gt 0 ] && [ "$1" != "$name" ]; then continue; fi
  ran=$((ran + 1))
  if $CXX $FLAGS -I lib/SmokeCell/src -I src -I test "$f" lib/SmokeCell/src/*.cpp -o "$OUT/$name" && "$OUT/$name"; then :; else echo "FAIL $name"; fail=1; fi
done
[ "$ran" -gt 0 ] || { echo "no such test"; exit 1; }
if [ $fail = 0 ]; then echo "ALL PASSED"; else echo "SOMETHING FAILED"; fi
exit $fail
