#!/usr/bin/env bash
# /api/open: öffnet den Browser nur auf eine gültige JSON-POST-Anfrage (so wie sie app/eboot.c schickt).
set -u
cd "$(dirname "$0")/.."
W=$(mktemp -d)
PID=
trap 'kill $PID 2>/dev/null; rm -rf "$W"' EXIT
bash test/host_build.sh "$W/srv" -DSERVER_PORT=18092 || exit 1
export USBFMT_DATA="$W/cfg"
mkdir -p "$W/cfg"
"$W/srv" >"$W/log" 2>&1 &
PID=$!
sleep 0.5
fails=0
code() { curl -s -o /dev/null -w '%{http_code}' "$@"; }
chk() { if [ "$2" = "$3" ]; then echo "OK      $1 ($2)"; else echo "FEHLER  $1: $2 statt $3"; fails=$((fails+1)); fi; }

# exakt die Anfrage des App-Starters, als Rohbytes
REQ=$'POST /api/open HTTP/1.1\r\nHost: 127.0.0.1:8190\r\nContent-Type: application/json\r\nContent-Length: 2\r\nConnection: close\r\n\r\n{}'
RESP=$(printf '%s' "$REQ" | sed 's/8190/18092/' | timeout 3 bash -c 'exec 3<>/dev/tcp/127.0.0.1/18092; cat >&3; cat <&3')
chk "Anfrage des App-Starters" "$(echo "$RESP" | head -1 | tr -d '\r')" "HTTP/1.1 200 OK"
chk "Browser geöffnet" "$(grep -c '\[Browser\] http://127.0.0.1:18092/' "$W/log")" 1
chk "fremde Webseite (Origin) abgelehnt" "$(code -H 'Content-Type: application/json' -H 'Origin: http://boese.example' -d '{}' http://127.0.0.1:18092/api/open)" 403
chk "Formular-POST abgelehnt" "$(code -d 'x=1' http://127.0.0.1:18092/api/open)" 415
chk "GET abgelehnt" "$(code http://127.0.0.1:18092/api/open)" 405
chk "Browser nur einmal geöffnet" "$(grep -c '\[Browser\]' "$W/log")" 1
# lesende Anfragen: von der eigenen Seite und ohne Herkunftsangabe (PS5-Browser, Programme) erlaubt, von fremden Seiten nicht
B=http://127.0.0.1:18092
chk "GET ohne Herkunftsangabe (Programm, alter Browser)" "$(code $B/api/status)" 200
chk "GET von der eigenen Seite (Sec-Fetch-Site: same-origin)" "$(code -H 'Sec-Fetch-Site: same-origin' $B/api/status)" 200
chk "GET bei direkter Eingabe (Sec-Fetch-Site: none)" "$(code -H 'Sec-Fetch-Site: none' $B/api/status)" 200
chk "GET von fremder Webseite (Sec-Fetch-Site: cross-site) abgelehnt" "$(code -H 'Sec-Fetch-Site: cross-site' $B/api/status)" 403
chk "GET von anderem Port derselben Adresse (same-site) abgelehnt" "$(code -H 'Sec-Fetch-Site: same-site' "$B/api/library?refresh=1")" 403
chk "GET mit fremder Origin abgelehnt" "$(code -H 'Origin: http://boese.example' $B/api/devices)" 403
chk "die Seite selbst lässt sich von überall öffnen (Verknüpfung)" "$(code -H 'Sec-Fetch-Site: cross-site' $B/)" 200
chk "Antworten lassen sich nicht in fremde Seiten einbetten (CORP)" \
    "$(curl -s -D - -o /dev/null $B/avatar.png | tr -d '\r' | grep -ci '^Cross-Origin-Resource-Policy: same-origin$')" 1

# /api/browser/close (langes ○): nur vom Browser der PS5 selbst - über 127.0.0.1 oder die eigene Adresse
J='Content-Type: application/json'
chk "Browser schließen: von der PS5 selbst" "$(code -H "$J" -d '{}' $B/api/browser/close)" 200
chk "Browser schließen: weitergegeben" "$(grep -c '\[Browser schließen\]' "$W/log")" 1
chk "Browser schließen: fremde Webseite (Origin) abgelehnt" "$(code -H "$J" -H 'Origin: http://boese.example' -d '{}' $B/api/browser/close)" 403
chk "Browser schließen: GET abgelehnt" "$(code $B/api/browser/close)" 405
OWN=$(hostname -I 2>/dev/null | tr ' ' '\n' | grep -m1 -E '^[0-9]+(\.[0-9]+){3}$') n=1   # IPv4: eine IPv6-Adresse müsste in [] stehen
if [ -n "$OWN" ]; then
    chk "Browser schließen: über die eigene Adresse ($OWN)" "$(code -H "$J" -d '{}' "http://$OWN:18092/api/browser/close")" 200
    n=2
fi
chk "Browser schließen: sonst nichts weitergegeben" "$(grep -c '\[Browser schließen\]' "$W/log")" $n
kill $PID; wait $PID 2>/dev/null
USBFMT_BROWSER_CLOSE=fail "$W/srv" >"$W/log2" 2>&1 &
PID=$!
sleep 0.5
chk "Browser schließen abgelehnt: 503" "$(curl -s -o "$W/body" -w '%{http_code}' -H "$J" -d '{}' $B/api/browser/close)" 503
grep -q "PS-Taste" "$W/body" && echo "OK      Fehlertext nennt die PS-Taste" || { echo "FEHLER  Fehlertext: $(cat "$W/body")"; fails=$((fails+1)); }

# /api/fullscreen: die Seite über den ganzen Fernseher (webfull.c selbst: test/webfull_test.sh)
restart() { kill $PID; wait $PID 2>/dev/null; env "$@" "$W/srv" >"$W/log3" 2>&1 & PID=$!; sleep 0.5; }
fs() { curl -s -o "$W/body" -w '%{http_code}' -H "$J" -d "$1" $B/api/fullscreen; }
full() { curl -s $B/api/settings | grep -o '"fullscreen":[a-z]*'; }
restart USBFMT_WEBFULL=ok
chk "Vollbild: anfangs aus" "$(full)" '"fullscreen":false'
chk "Öffnen ohne Vollbild: im Fenster, aber über das Menü (Quadrat-Taste)" \
    "$(code -H "$J" -d '{}' $B/api/open) $(grep -c '\[Browser\]' "$W/log3") $(grep -c '\[Fenster\]' "$W/log3") $(grep -c '\[Vollbild\]' "$W/log3")" "200 0 1 0"
chk "Vollbild: fremde Webseite (Origin) abgelehnt" "$(code -H "$J" -H 'Origin: http://boese.example' -d '{"full":true}' $B/api/fullscreen)" 403
chk "Vollbild: GET abgelehnt" "$(code $B/api/fullscreen)" 405
chk "Vollbild: ohne Angabe abgelehnt" "$(fs '{}')" 400
chk "Vollbild: bisher nichts geöffnet, nichts gespeichert" "$(grep -c '\[Vollbild\]' "$W/log3") $(full)" '0 "fullscreen":false'
chk "Vollbild öffnen" "$(fs '{"full":true}')" 200
chk "Adresse mit Kennzahl" "$(grep -cE '^\[Vollbild\] http://127\.0\.0\.1:18092/\?t=[0-9]+$' "$W/log3")" 1
T=$(sed -n 's/^\[Vollbild\].*?//p' "$W/log3")
curl -s -o /dev/null "$B/?$T"; curl -s -o /dev/null "$B/"
chk "die geöffnete Seite wird erkannt" "$(grep -c "^\[Seite da\] $T\$" "$W/log3") $(grep -c '^\[Seite da\]' "$W/log3")" "1 1"
chk "Vollbild gemerkt" "$(full)" '"fullscreen":true'
restart USBFMT_WEBFULL=ok
chk "Vollbild gilt auch nach einem Neustart" "$(full)" '"fullscreen":true'
chk "die Kachel öffnet über den ganzen Fernseher" "$(code -H "$J" -d '{}' $B/api/open) $(grep -c '\[Browser\]' "$W/log3") $(grep -c '\[Vollbild\]' "$W/log3")" "200 0 1"
chk "andere Einstellungen lassen das Vollbild stehen" "$(code -H "$J" -d '{"theme":"dark"}' $B/api/settings) $(full)" '200 "fullscreen":true'
restart USBFMT_WEBFULL=busy
chk "Kachel zweimal angetippt: kein zweiter Browser" "$(code -H "$J" -d '{}' $B/api/open) $(grep -c '\[Browser\]' "$W/log3")" "200 0"
chk "Vollbild: Seite kommt gerade" "$(fs '{"full":true}')" 409
restart USBFMT_WEBFULL=refused
chk "Menü lehnt ab: die Kachel öffnet wie sonst" "$(code -H "$J" -d '{}' $B/api/open) $(grep -c '\[Browser\]' "$W/log3")" "200 1"
chk "Menü lehnt ab: 503" "$(fs '{"full":true}')" 503
restart USBFMT_WEBFULL=
chk "Firmware kann es nicht: die Kachel öffnet wie sonst" "$(code -H "$J" -d '{}' $B/api/open) $(grep -c '\[Browser\]' "$W/log3")" "200 1"
chk "Firmware kann es nicht: 501" "$(fs '{"full":true}')" 501
chk "zurück ins Fenster geht trotzdem, und wird gemerkt" "$(fs '{"full":false}') $(grep -c '\[Browser\]' "$W/log3") $(full)" '200 2 "fullscreen":false'
# nie zugleich mit einem Auftrag: für das Menü nimmt der ganze Prozess kurz eine andere Kennung an
truncate -s 256M "$W/a.img"
restart USBFMT_WEBFULL=ok USBFMT_WEBFULL_MS=1500 USBFMT_IMAGES="$W/a.img" USBFMT_SLOW=1
size=$(stat -c %s "$W/a.img")
speed() { curl -s -o "$W/job" -w '%{http_code}' -H "$J" -d "{\"device\":\"da0\",\"size\":$size}" "$B/api/speed?lang=de"; }
fs '{"full":true}' >"$W/first" & F=$!
sleep 0.5
chk "während des Umstellens startet kein Auftrag" "$(speed) $(grep -c 'Seite wird gerade geöffnet' "$W/job")" "409 1"
chk "zweites Umstellen abgelehnt" "$(code -H "$J" -d '{"full":false}' $B/api/fullscreen)" 409
wait $F
chk "das erste ist durch" "$(cat "$W/first")" 200
chk "danach startet ein Auftrag" "$(speed)" 202
chk "während eines Auftrags kein Umstellen" "$(code -H "$J" -d '{"full":false}' $B/api/fullscreen) $(grep -c '^\[Fenster\]' "$W/log3")" "409 0"
chk "die Kachel öffnet die Seite auch dann, auf dem üblichen Weg" "$(code -H "$J" -d '{}' $B/api/open) $(grep -c '\[Browser\]' "$W/log3") $(grep -c '\[Vollbild\]' "$W/log3")" "200 1 1"
chk "die Wahl bleibt dabei" "$(full)" '"fullscreen":true'
# auch nicht, solange nach dem Öffnen die Größe im Menü noch zurückgestellt wird (webfull_busy)
restart USBFMT_WEBFULL=back USBFMT_IMAGES="$W/a.img"
chk "während des Zurückstellens startet kein Auftrag" "$(speed) $(grep -c 'Seite wird gerade geöffnet' "$W/job")" "409 1"
# SIGTERM (von außen beendet): geordnet zu Ende, aber "running" bleibt liegen - der nächste Start hält es fest
chk "Laufmerker liegt" "$(test -f "$USBFMT_DATA/running" && echo ja)" ja
kill -TERM $PID; wait $PID; rc=$?
chk "SIGTERM: geordnet beendet, Laufmerker bleibt" "$rc $(test -f "$USBFMT_DATA/running" && echo ja)" "0 ja"
PID=
# ... und erst, wenn der Prozess keine fremde Kennung mehr trägt; ein zweites Signal wartet darauf nicht
env USBFMT_SVC_HELD_MS=1500 "$W/srv" >"$W/log4" 2>&1 & PID=$!; sleep 0.5
T0=$(date +%s%N); kill -TERM $PID; wait $PID; rc=$?; MS=$(( ($(date +%s%N) - T0) / 1000000 ))
chk "SIGTERM: wartet auf die eigene Kennung" "$rc $(grep -c 'Kennung frei' "$W/log4") $([ $MS -ge 1400 ] && echo gewartet)" "0 1 gewartet"
env USBFMT_SVC_HELD_MS=20000 "$W/srv" >"$W/log5" 2>&1 & PID=$!; sleep 0.5
T0=$(date +%s%N); kill -TERM $PID; sleep 1; kill -TERM $PID; wait $PID; rc=$?; MS=$(( ($(date +%s%N) - T0) / 1000000 ))
chk "zweites SIGTERM beendet sofort" "$rc $(grep -c 'Kennung frei' "$W/log5") $([ $MS -lt 5000 ] && echo sofort)" "143 0 sofort"
PID=

echo
[ $fails -eq 0 ] && echo "Alle Tests bestanden." || echo "$fails Test(s) fehlgeschlagen."
exit $((fails > 0))
