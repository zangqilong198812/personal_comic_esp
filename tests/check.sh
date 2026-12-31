#!/bin/sh
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
c++ -O2 -std=c++17 -I"$(brew --prefix opus)/include/opus" tests/segments.cpp -L"$(brew --prefix opus)/lib" -lopus -o "$d/test"
c++ -std=c++17 tests/button.cpp -o "$d/button"
"$d/button"
cd "$d"
./test
i=0
for seconds in 10 300 7; do
  i=$((i+1))
  ffmpeg -v error -xerror -i "test-$i.opus" -ar 16000 -f s16le decoded.raw -y
  test "$(wc -c < decoded.raw)" -eq "$((seconds*32000))"
  echo "$seconds seconds OK"
done
ls -l *.opus
