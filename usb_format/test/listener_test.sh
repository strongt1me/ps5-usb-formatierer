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
chk "ends.log: der erste lief noch" "$(grep -c "still running, gave way to the newer start" "$W/data/ends.log")" 1
kill -TERM $C
wait $C 2>/dev/null

# 3. Still weg (poll meldet nichts, wie im Cooling Center beobachtet): Die Probe im Leerlauf findet es, derselbe Port wieder
rm -f "$W/data/running"
USBFMT_DROP_LISTENER=still:1000 "$W/srv" >"$W/d.log" 2>&1 &
D=$!
PIDS="$D"
up $P
sleep 1.5
chk "still weg: Port zu" "$(code $P)" 000
for _ in $(seq 140); do grep -q "wieder bereit auf Port $P" "$W/d.log" && break; sleep 0.1; done
chk "still weg: innerhalb von 14 s bemerkt" "$(grep -c "nimmt keine Verbindungen mehr an (Fehler $(python3 -c 'import errno; print(errno.ECONNREFUSED)'))" "$W/d.log")" 1
chk "still weg: wieder erreichbar" "$(code $P)" 200
kill -TERM $D
wait $D 2>/dev/null

# 4. Still weg, und ein zweiter Formatierer nimmt den Port: Die Probe kommt bei ihm an statt hier - der erste endet trotzdem
rm -f "$W/data/running"
USBFMT_DROP_LISTENER=still:1000 "$W/srv" >"$W/e.log" 2>&1 &
E=$!
PIDS="$E"
up $P
sleep 1.5
"$W/srv" >"$W/f.log" 2>&1 &
F=$!
PIDS="$E $F"
up $P
chk "still weg, zweiter übernimmt den Port" "$(code $P)" 200
for _ in $(seq 160); do kill -0 $E 2>/dev/null || break; sleep 0.1; done
chk "der stille erste ist beendet" "$(kill -0 $E 2>/dev/null && echo läuft || echo beendet)" beendet
chk "er erkannte den fremden Besitzer" "$(grep -c "nimmt keine Verbindungen mehr an (Fehler $(python3 -c 'import errno; print(errno.EADDRINUSE)'))" "$W/e.log")" 1
chk "der zweite antwortet weiter" "$(code $P)" 200
kill -TERM $F
wait $F 2>/dev/null

# 5. Während der Socket weg ist, nimmt ein fremdes, stummes Programm den Port: ausweichen auf den nächsten, kein Ende
rm -f "$W/data/running"
USBFMT_DROP_LISTENER=1000:3000 "$W/srv" >"$W/g.log" 2>&1 &
G=$!
PIDS="$G"
up $P
sleep 1.6
python3 -c "import socket,time; s=socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1); s.bind(('0.0.0.0', $P)); s.listen(8); time.sleep(40)" &
X=$!
PIDS="$G $X"
for _ in $(seq 250); do grep -q "wieder bereit auf Port" "$W/g.log" && break; sleep 0.1; done
chk "fremdes Programm: ausgewichen auf $((P + 1))" "$(grep -c "wieder bereit auf Port $((P + 1))" "$W/g.log")" 1
chk "fremdes Programm: dort erreichbar" "$(code $((P + 1)))" 200
chk "fremdes Programm: läuft weiter" "$(kill -0 $G 2>/dev/null && echo ja)" ja
kill $X 2>/dev/null
kill -TERM $G
wait $G 2>/dev/null
echo
[ $fails -eq 0 ] && echo "Alle Tests bestanden." || echo "$fails Test(s) fehlgeschlagen."
exit $((fails > 0))
