#!/usr/bin/env bash
# Baut eine Kopie des PS5-Payload-SDK 0.52 mit dem Startcode (target/lib/crt1.o) des Original-SDK vom 18.12.2026 (dfcd88c):
# Firmware 14.42 und drei Korrekturen, die 0.52 noch fehlen (patches/sdk-0.52-crt-fixes.patch). Die wichtigste: Beim normalen
# Ende jedes Payloads las der Startcode beim Schließen der Bibliotheken aus schon freigegebenem Speicher.
#
# Aufruf in WSL/Linux:
#   tools/build_sdk_fix.sh <sdk-0.52.zip (Quellen)> <ps5-payload-sdk 0.52 (fertiges SDK)> <Zielordner>
#   z. B. tools/build_sdk_fix.sh sdk-0.52.zip ~/ps5-build/sdk052/ps5-payload-sdk ~/ps5-build/sdk1442/ps5-payload-sdk
#
# Zur Kontrolle wird der Startcode zuerst unverändert gebaut: Er muss bytegleich mit dem des fertigen SDK sein (gebaut mit
# Ubuntu clang 22.1.2 - in WSL: apt-get install --no-install-recommends clang-22 lld-22; ohne llvm-22, damit
# prospero-clang weiter das bisherige LLVM nimmt). So unterscheidet sich das Ergebnis nur durch diese vier Änderungen.
set -euo pipefail
[ $# -eq 3 ] || { sed -n '2,9p' "$0"; exit 2; }
SRC_ZIP=$(readlink -f "$1"); BIN=$(readlink -f "$2"); OUT=$3
PATCH="$(cd "$(dirname "$0")" && pwd)/patches/sdk-0.52-crt-fixes.patch"
CC=$(command -v "${CC:-clang-22}") || { echo "clang-22 fehlt"; exit 1; }
LD=$(command -v "${LD:-ld.lld-22}") || { echo "ld.lld-22 fehlt"; exit 1; }
[ -f "$BIN/target/lib/crt1.o" ] || { echo "$BIN ist kein fertiges ps5-payload-sdk"; exit 1; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
unzip -q "$SRC_ZIP" -d "$work"
src="$work/sdk-0.52"
[ -f "$src/crt/rtld.c" ] || { echo "$SRC_ZIP enthält keine Quellen von sdk-0.52"; exit 1; }

make -s -C "$src/crt" crt1.o CC="$CC" LD="$LD" >/dev/null
cmp -s "$src/crt/crt1.o" "$BIN/target/lib/crt1.o" ||
    { echo "Der unveränderte Startcode weicht vom fertigen SDK ab (anderer Compiler als clang 22.1.2?) - abgebrochen"; exit 1; }
echo "unveränderter Startcode: bytegleich mit dem fertigen SDK"

patch -s -d "$src" -p1 <"$PATCH"
make -s -C "$src/crt" clean
make -s -C "$src/crt" crt1.o CC="$CC" LD="$LD" >/dev/null

rm -rf "$OUT"
mkdir -p "$(dirname "$OUT")"
cp -a "$BIN" "$OUT"
cp "$src/crt/crt1.o" "$OUT/target/lib/crt1.o"
echo "korrigierter Startcode: $(sha256sum "$OUT/target/lib/crt1.o" | cut -c1-64)"
echo "SDK mit Korrekturen: $OUT"
