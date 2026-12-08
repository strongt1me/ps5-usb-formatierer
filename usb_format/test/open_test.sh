#!/usr/bin/env bash
# /api/open: öffnet den Browser nur auf eine gültige JSON-POST-Anfrage (so wie sie app/eboot.c schickt).
set -u
cd "$(dirname "$0")/.."
W=$(mktemp -d)
PID=
trap 'kill $PID 2>/dev/null; rm -rf "$W"' EXIT
bash test/host_build.sh "$W/srv" -DSERVER_PORT=18092 || exit 1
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
echo
[ $fails -eq 0 ] && echo "Alle Tests bestanden." || echo "$fails Test(s) fehlgeschlagen."
exit $((fails > 0))
