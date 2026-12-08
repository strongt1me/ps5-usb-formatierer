#!/usr/bin/env bash
# Port belegt: Hält ein anderes Programm SERVER_PORT, nimmt der Formatierer den nächsten freien (bis SERVER_PORT + 9,
# auf der PS5 8190 bis 8199); läuft dort schon ein Formatierer, startet kein zweiter. Dazu die Suche des PC-Programms
# (windows/ps5_discovery.py) und des Deploy-Werkzeugs (tools/ps5_deploy.py).
set -u
cd "$(dirname "$0")/.."
W=$(mktemp -d)
P=18240
PORTS="range($P, $P + 10)"   # wie im Formatierer: SERVER_PORT bis SERVER_PORT_LAST
PIDS=
trap 'kill $PIDS 2>/dev/null; rm -rf "$W"' EXIT
bash test/host_build.sh "$W/srv" -DSERVER_PORT=$P || exit 1
fails=0
chk() { if [ "$2" = "$3" ]; then echo "OK      $1 ($2)"; else echo "FEHLER  $1: $2 statt $3"; fails=$((fails+1)); fi; }

# fremde Webserver auf den angegebenen Ports (antworten auf alles mit 404). Mit & gestartet: exec, damit $! der
# Python-Prozess ist (sonst träfe kill nur die Subshell, und die Ports blieben belegt)
foreign() {
    exec python3 - "$@" <<'PYEOF'
import http.server, sys, threading
class H(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        self.send_response(404); self.send_header("Content-Length", "5"); self.end_headers(); self.wfile.write(b"fremd")
    do_POST = do_GET
    def log_message(self, *a): pass
srv = [http.server.HTTPServer(("0.0.0.0", int(p)), H) for p in sys.argv[1:]]
for s in srv[1:]:
    threading.Thread(target=s.serve_forever, daemon=True).start()
srv[0].serve_forever()
PYEOF
}

# ein fremder Webserver auf dem ersten Port
foreign "$P" >"$W/fremd.log" 2>&1 &
PIDS="$!"
for _ in $(seq 50); do curl -s -o /dev/null "http://127.0.0.1:$P/" && break; sleep 0.1; done

mkdir -p "$W/a" "$W/b"
export USBFMT_DATA="$W/data"
(cd "$W/a" && exec "$W/srv") >"$W/a.log" 2>&1 &
PIDS="$PIDS $!"
for _ in $(seq 100); do curl -s -o /dev/null "http://127.0.0.1:$((P + 1))/api/info" && break; sleep 0.1; done
chk "Port $P fremd belegt: Formatierer nimmt $((P + 1))" \
    "$(curl -s "http://127.0.0.1:$((P + 1))/api/info" | python3 -c 'import json,sys; print(json.load(sys.stdin)["port"])')" $((P + 1))
chk "Meldung \"bereit\" nennt den benutzten Port" "$(grep -q "bereit: http://.*:$((P + 1))\$" "$W/a.log" && echo ja)" ja
chk "Kennzeile X-USB-Formatter" \
    "$(curl -s -D - -o /dev/null "http://127.0.0.1:$((P + 1))/api/info" | tr -d '\r' | grep -c '^X-USB-Formatter: 1$')" 1
chk "der fremde Server bleibt unberührt" "$(curl -s "http://127.0.0.1:$P/")" fremd

# zweiter Start: erkennt den laufenden Formatierer und startet nicht noch einmal (auch nicht auf P+2)
(cd "$W/b" && exec timeout 30 "$W/srv") >"$W/b.log" 2>&1
chk "zweiter Start endet mit Fehler" "$?" 1
chk "zweiter Start meldet den laufenden" "$(grep -q "läuft schon (Port $((P + 1)))" "$W/b.log" && echo ja)" ja
chk "kein Formatierer auf $((P + 2))" "$(curl -s -o /dev/null -w '%{http_code}' "http://127.0.0.1:$((P + 2))/api/info")" 000

# Suche des PC-Programms und des Deploy-Werkzeugs, solange der fremde Server noch läuft
chk "PC-Programm: port_state erkennt den fremden Server" "$(python3 -c "
import sys; sys.path.insert(0, '../windows')
import ps5_discovery as d
print(d.port_state('127.0.0.1', $P), d.port_state('127.0.0.1', $((P + 1))), d.port_state('127.0.0.1', $((P + 2))))")" "other ours free"
chk "Deploy-Werkzeug: Zustände der Ports" "$(python3 -c "
import sys; sys.path.insert(0, '../tools')
import ps5_deploy as d
d.API_PORT, d.API_PORTS = $P, $PORTS
st = d.port_states('127.0.0.1')
print(st[$P], st[$((P + 1))], d.find_port('127.0.0.1'), d.api('127.0.0.1', '/api/info')['port'])")" "other ours $((P + 1)) $((P + 1))"
# eine PS5, die Verbindungen zu geschlossenen Ports stumm verwirft, statt sie abzulehnen (192.0.2.94, geht nicht ins
# Netz): Die Ports gelten als frei, nicht als "still" - sonst bräche update mit "Zustand unklar" ab
chk "Deploy-Werkzeug: verworfene Verbindungen heißen frei" "$(python3 -c "
import socket, sys, time; sys.path.insert(0, '../tools')
import ps5_deploy as d
real = socket.create_connection
def cc(addr, *a, **k):
    if addr[0] == '192.0.2.94':
        raise TimeoutError('timed out')
    return real(addr, *a, **k)
socket.create_connection = cc
t = time.time()
st = d.port_states('192.0.2.94')
print(sorted(set(st.values())), d.api('192.0.2.94', '/api/info'), time.time() - t < 3)")" "['free'] None True"

# der fremde Server endet, P ist wieder frei: ein dritter Start darf trotzdem nicht auf P starten (sonst liefen zwei)
kill "${PIDS%% *}" 2>/dev/null
for _ in $(seq 50); do curl -s -o /dev/null "http://127.0.0.1:$P/" || break; sleep 0.1; done
mkdir -p "$W/c"
(cd "$W/c" && exec timeout 30 "$W/srv") >"$W/c.log" 2>&1
chk "dritter Start (Port $P wieder frei) endet mit Fehler" "$?" 1
chk "dritter Start meldet den laufenden auf $((P + 1))" "$(grep -q "läuft schon (Port $((P + 1)))" "$W/c.log" && echo ja)" ja
chk "auf Port $P startete keiner" "$(curl -s -o /dev/null -w '%{http_code}' "http://127.0.0.1:$P/api/info")" 000

# Suche des PC-Programms (P frei, Formatierer auf P+1)
chk "PC-Programm: locate findet $((P + 1))" "$(python3 -c "
import sys; sys.path.insert(0, '../windows')
import ps5_discovery as d
print(d.locate('127.0.0.1', $PORTS))")" $((P + 1))

# alle belegt: fremde Server auf P bis P+9 - der Formatierer meldet es und endet
kill $PIDS 2>/dev/null
wait 2>/dev/null
foreign $(seq $P $((P + 9))) >"$W/fremd2.log" 2>&1 &
PIDS="$!"
for _ in $(seq 50); do curl -s -o /dev/null "http://127.0.0.1:$((P + 9))/" && break; sleep 0.1; done
mkdir -p "$W/d"
(cd "$W/d" && exec timeout 60 "$W/srv") >"$W/d.log" 2>&1
chk "alle Ports belegt: Start endet mit Fehler" "$?" 1
chk "alle Ports belegt: Meldung nennt den Bereich" \
    "$(grep -q "Die Ports $P bis $((P + 9)) sind alle belegt" "$W/d.log" && echo ja)" ja
echo
[ $fails -eq 0 ] && echo "Alle Tests bestanden." || echo "$fails Test(s) fehlgeschlagen."
exit $((fails > 0))
