#!/usr/bin/env bash
# Browser über den ganzen Fernseher (src/webfull.c) gegen ein nachgespieltes Menü der PS5: Stellen finden, ändern, nach dem Öffnen
# zurückstellen, Fehler auf jedem Schritt, Programmende, während das Menü festgehalten wird.
# Aufruf: test/webfull_test.sh [Ordner mit Skripten einer Konsole, 00.hbc ...]
set -eu
cd "$(dirname "$0")/.."
W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT
# shellcheck disable=SC2086
gcc -std=gnu11 -D_DEFAULT_SOURCE -DWEBFULL_TEST -DPAGE_WAIT_MS=400 -DSTOP_WAIT_MS=100 -DSTOP_LATE_MS=3000 -DBACK_PAUSE_MS=30 -DSHUTDOWN_WAIT_MS=120 \
    -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror ${HOST_CFLAGS:-} -o "$W/test" test/webfull_test.c src/webfull.c -lpthread
"$W/test" "$@"
