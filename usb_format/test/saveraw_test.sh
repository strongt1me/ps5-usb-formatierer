#!/usr/bin/env bash
# Rohe Sicherung der Spielstände (Format des PS5 Cooling Center) gegen den Host-Formatierer.
# Aufruf: test/saveraw_test.sh   (baut selbst, Port 18132)
set -u
cd "$(dirname "$0")/.."
W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT
bash test/host_build.sh "$W/srv" -DSERVER_PORT=18132 || exit 1
python3 test/saveraw_test.py "$W/srv" 18132
