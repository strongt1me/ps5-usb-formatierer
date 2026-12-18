#!/usr/bin/env bash
# Ruhemodus: Die PS5 verwirft den Socket, auf dem der Formatierer wartet (accept meldet dann Fehler 163, Slim 18.12.2026). Er
# öffnet einen neuen auf demselben Port. Hat inzwischen ein anderer Formatierer übernommen, endet er und lässt dessen
# "running" liegen. Nachgestellt mit USBFMT_DROP_LISTENER=<ms>[:<ms>] (server.c).
set -u
cd "$(dirname "$0")/.."
W=$(mktemp -d)
P=18260
PIDS=
trap 'kill $PIDS 2>/dev/null; rm -rf "$W"' EXIT
bash test/host_build.sh "$W/srv" -DSERVER_PORT=$P || exit 1
fails=0
chk() { if [ "$2" = "$3" ]; then echo "OK      $1 ($2)"; else echo "FEHLER  $1: $2 statt $3"; fails=$((fails+1)); fi; }
up() { for _ in $(seq 100); do curl -s -o /dev/null "http://127.0.0.1:$1/api/info" && return 0; sleep 0.1; done; return 1; }
code() { curl -s -o /dev/null -w '%{http_code}' "http://127.0.0.1:$1/api/info"; }
export USBFMT_DATA="$W/data"

# 1. Der Socket fällt nach 1,5 s weg: wieder erreichbar, auf demselben Port, derselbe Prozess
USBFMT_DROP_LISTENER=1500 "$W/srv" >"$W/a.log" 2>&1 &
A=$!
PIDS="$A"
up $P
chk "vorher erreichbar" "$(code $P)" 200
sleep 2.5
chk "nach dem Wegfall wieder erreichbar" "$(code $P)" 200
chk "Meldung: Port nimmt nichts mehr an" "$(grep -c "Port $P nimmt keine Verbindungen mehr an" "$W/a.log")" 1
chk "Meldung: wieder bereit auf $P" "$(grep -c "wieder bereit auf Port $P" "$W/a.log")" 1
chk "derselbe Prozess läuft weiter" "$(kill -0 $A 2>/dev/null && echo ja)" ja
chk "kein zweiter Port belegt" "$(code $((P + 1)))" 000
kill -TERM $A
wait $A 2>/dev/null

# 2. Während der Socket weg ist, startet ein zweiter Formatierer (wie die Kachel auf der Slim): Der erste endet, der zweite bleibt
#    und behält seine "running"-Datei
USBFMT_DROP_LISTENER=1000:4000 "$W/srv" >"$W/b.log" 2>&1 &
B=$!
PIDS="$B"
up $P
sleep 1.6
chk "Port frei, solange der Socket weg ist" "$(code $P)" 000
"$W/srv" >"$W/c.log" 2>&1 &
C=$!
PIDS="$B $C"
up $P
chk "der zweite übernimmt den Port" "$(code $P)" 200
for _ in $(seq 80); do kill -0 $B 2>/dev/null || break; sleep 0.1; done
chk "der erste ist beendet" "$(kill -0 $B 2>/dev/null && echo läuft || echo beendet)" beendet
wait $B
chk "der erste endet ohne Fehler" "$?" 0
chk "der erste sagt, warum" "$(grep -c "Ein anderer Formatierer hat inzwischen übernommen" "$W/b.log")" 1
chk "der zweite antwortet weiter" "$(code $P)" 200
chk "running gehört dem zweiten" "$(grep -o 'pid [0-9]*' "$W/data/running")" "pid $C"
kill -TERM $C
wait $C 2>/dev/null
echo
[ $fails -eq 0 ] && echo "Alle Tests bestanden." || echo "$fails Test(s) fehlgeschlagen."
exit $((fails > 0))
