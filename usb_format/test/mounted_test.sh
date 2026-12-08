#!/usr/bin/env bash
# Von der PS5 eingebundene Sticks: ohne "replug" abgelehnt, mit "replug" (abziehen, einstecken) formatiert,
# Warten darauf lässt sich abbrechen. Freie Sticks werden direkt formatiert.
set -u
cd "$(dirname "$0")/.."
W=$(mktemp -d)
PID=
trap 'kill $PID $PID2 $PID3 $PID4 $PID5 2>/dev/null; rm -rf "$W"' EXIT
PID2= PID3= PID4= PID5=
bash test/host_build.sh "$W/srv" -DSERVER_PORT=18091 || exit 1
truncate -s 1G "$W/a.img" "$W/b.img"
USBFMT_IMAGES="$W/a.img:$W/b.img" USBFMT_MOUNTED="1,0" "$W/srv" >"$W/log" 2>&1 &
PID=$!
sleep 0.5
U=http://127.0.0.1:18091
fails=0
post() { curl -s -o "$W/body" -w '%{http_code}' -H 'Content-Type: application/json' -d "$1" "$U/api/$2"; }
expect() { if [ "$2" = "$3" ]; then echo "OK      $1 ($2): $(head -c 110 "$W/body")"; else echo "FEHLER  $1: $2 statt $3: $(cat "$W/body")"; fails=$((fails+1)); fi; }
wait_done() {  # wartet, bis die Formatierung fertig ist, und prüft das Ergebnis
    for _ in $(seq 1 50); do curl -s "$U/api/status" >"$W/body"; grep -q '"done":true' "$W/body" && break; sleep 0.2; done
    grep -q "\"ok\":$2" "$W/body" && echo "OK      $1: $(head -c 140 "$W/body")" \
        || { echo "FEHLER  $1: $(cat "$W/body")"; fails=$((fails+1)); }
}

expect "eingebundener Stick ohne replug abgelehnt" "$(post '{"device":"da0","fs":"exfat","size":1073741824}' format)" 409
grep -q "replug" "$W/body" && echo "OK      Hinweis nennt replug" \
    || { echo "FEHLER  Hinweis ohne replug: $(cat "$W/body")"; fails=$((fails+1)); }
expect "freier Stick angenommen" "$(post '{"device":"da1","fs":"exfat","size":1073741824}' format)" 202
wait_done "freier Stick formatiert" true
expect "eingebundener Stick mit replug angenommen" \
    "$(post '{"device":"da0","fs":"exfat","size":1073741824,"replug":true}' format)" 202
wait_done "eingebundener Stick nach Abziehen/Einstecken formatiert" true

# Abbrechen, während auf das Abziehen gewartet wird: zweite Instanz auf demselben Port, wartet bis zum Abbruch
kill $PID; wait $PID 2>/dev/null
USBFMT_IMAGES="$W/a.img:$W/b.img" USBFMT_MOUNTED="1,0" USBFMT_REPLUG=wait "$W/srv" >"$W/log2" 2>&1 &
PID2=$!
sleep 0.5
expect "replug-Auftrag angenommen" "$(post '{"device":"da0","fs":"exfat","size":1073741824,"replug":true}' format)" 202
sleep 0.3
curl -s "$U/api/status" >"$W/body"
grep -q "abziehen" "$W/body" && echo "OK      Status fordert zum Abziehen auf: $(head -c 120 "$W/body")" \
    || { echo "FEHLER  Status ohne Aufforderung: $(cat "$W/body")"; fails=$((fails+1)); }
expect "Abbrechen angenommen" "$(post '{}' cancel)" 200
wait_done "Abbruch beendet den Auftrag" false
grep -q "Abgebrochen" "$W/body" || { echo "FEHLER  keine Abbruch-Meldung"; fails=$((fails+1)); }

# Anzeigenamen: nie daN. Nicht eingebundene bekommen die kleinste freie Nummer, behalten sie unter anderem daN und weichen,
# wenn ein eingebundener Stick sie belegt
kill $PID2; wait $PID2 2>/dev/null
names() { curl -s "$U/api/devices" | python3 -c 'import json,sys; print(" ".join(x["name"] + "=" + x["usb"] for x in json.load(sys.stdin)["devices"]))'; }
same() { if [ "$2" = "$3" ]; then echo "OK      $1: $2"; else echo "FEHLER  $1: $2 statt $3"; fails=$((fails+1)); fi; }
truncate -s 64M "$W/n0.img" "$W/n1.img" "$W/n2.img"
USBFMT_IMAGES="$W/n0.img:$W/n1.img:$W/n2.img" USBFMT_MOUNTED="0,0,0" "$W/srv" >"$W/log3" 2>&1 &
PID3=$!
sleep 0.5
same "nicht eingebundene: usb0..usb2 statt daN" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
mv "$W/n0.img" "$W/n0.off"
same "erster Stick abgezogen: die anderen behalten ihre Namen unter neuem daN" "$(names)" "da0=usb1 da1=usb2"
mv "$W/n0.off" "$W/n0.img"
same "wieder eingesteckt: wieder usb0" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
kill $PID3; wait $PID3 2>/dev/null
USBFMT_IMAGES="$W/n0.img:$W/n1.img:$W/n2.img" USBFMT_MOUNTED="0,1,0" "$W/srv" >"$W/log3" 2>&1 &
PID3=$!
sleep 0.5
same "eingebundener (usb1) zwischen zwei freien" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
mv "$W/n0.img" "$W/n0.off"   # n1 rückt auf da0 (frei), n2 auf da1 - im Test jetzt als usb1 eingebunden
same "freier Stick weicht dem eingebundenen usb1" "$(names)" "da0=usb0 da1=usb1"
mv "$W/n0.off" "$W/n0.img"
same "danach ohne doppelte Namen" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
kill $PID3; wait $PID3 2>/dev/null

# Während eines Auftrags bleibt der Name eines kurz fehlenden Sticks belegt (Umstecken): ein neuer nimmt die nächste Nummer
rm -f "$W/n2.img"
USBFMT_IMAGES="$W/n0.img:$W/n1.img:$W/n2.img" USBFMT_MOUNTED="1,0,0" USBFMT_REPLUG=wait "$W/srv" >"$W/log4" 2>&1 &
PID4=$!
sleep 0.5
same "vor dem Auftrag" "$(names)" "da0=usb0 da1=usb1"
expect "replug-Auftrag für die Namensprüfung angenommen" \
    "$(post "{\"device\":\"da0\",\"fs\":\"exfat\",\"size\":$((64 << 20)),\"replug\":true}" format)" 202
sleep 0.3
mv "$W/n1.img" "$W/n1.off"; truncate -s 32M "$W/n2.img"
same "neuer Stick während des Auftrags: nicht der Name des fehlenden" "$(names)" "da0=usb0 da1=usb2"
expect "Abbrechen angenommen" "$(post '{}' cancel)" 200
wait_done "Auftrag abgebrochen" false
same "nach dem Auftrag behält er seinen Namen" "$(names)" "da0=usb0 da1=usb2"
kill $PID4; wait $PID4 2>/dev/null

# Zwei baugleiche Sticks (gleiche Seriennummer, gleiche Größe) bekommen zwei Namen, nicht einen gemeinsamen
truncate -s 64M "$W/t0.img" "$W/t1.img" "$W/t2.img"
for t in t0 t1 t2; do echo ZWILLING >"$W/$t.img.ident"; done
USBFMT_IMAGES="$W/t0.img:$W/t1.img:$W/t2.img" USBFMT_MOUNTED="0,0,0" "$W/srv" >"$W/log5" 2>&1 &
PID5=$!
sleep 0.5
same "Zwillinge, nicht eingebunden: drei Namen" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
same "Zwillinge, nächste Liste: unverändert" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
mv "$W/t2.img" "$W/t2.off"
same "Zwillinge, letzter abgezogen: die anderen bleiben" "$(names)" "da0=usb0 da1=usb1"
mv "$W/t2.off" "$W/t2.img"
same "Zwillinge, wieder eingesteckt" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
kill $PID5; wait $PID5 2>/dev/null
USBFMT_IMAGES="$W/t0.img:$W/t1.img:$W/t2.img" USBFMT_MOUNTED="0,1,0" "$W/srv" >"$W/log5" 2>&1 &
PID5=$!
sleep 0.5
same "Zwillinge, mittlerer eingebunden (usb1)" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
kill $PID5; wait $PID5 2>/dev/null

# Nach dem Neu-Anmelden unter dem daN eines abgezogenen Zwillings: Meldungen nennen weiter den eigenen Namen (usb0)
USBFMT_IMAGES="$W/t0.img:$W/t1.img:$W/t2.img" USBFMT_MOUNTED="1,0,0" USBFMT_REPLUG_AS=da2 "$W/srv" >"$W/log5" 2>&1 &
PID5=$!
sleep 0.5
same "Zwillinge, erster eingebunden" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
mv "$W/t2.img" "$W/t2.off"
same "Zwillinge, dritter abgezogen" "$(names)" "da0=usb0 da1=usb1"
expect "Zwilling mit replug angenommen" \
    "$(post "{\"device\":\"da0\",\"fs\":\"exfat\",\"size\":$((64 << 20)),\"replug\":true}" format)" 202
wait_done "Zwilling nach dem Neu-Anmelden als da2 formatiert" true
grep -q "usb0 erfolgreich formatiert" "$W/body" && echo "OK      Meldung nennt usb0, nicht den Namen des abgezogenen Zwillings" \
    || { echo "FEHLER  Meldung nennt nicht usb0: $(cat "$W/body")"; fails=$((fails+1)); }
kill $PID5; wait $PID5 2>/dev/null
mv "$W/t2.off" "$W/t2.img"

# Ein eingebundener Zwilling nimmt einem freien, der an seinem daN geblieben ist, den Namen nicht weg
truncate -s 32M "$W/p.img" "$W/q.img"   # p, q: andere Sticks (Seriennummer = Dateiname)
truncate -s 64M "$W/z0.img" "$W/z1.off"
echo ZWILLING2 >"$W/z0.img.ident"; echo ZWILLING2 >"$W/z1.img.ident"
USBFMT_IMAGES="$W/p.img:$W/q.img:$W/z0.img:$W/z1.img" USBFMT_MOUNTED="0,1,0" "$W/srv" >"$W/log5" 2>&1 &
PID5=$!
sleep 0.5
same "Zwilling frei neben zwei anderen" "$(names)" "da0=usb0 da1=usb1 da2=usb2"
mv "$W/p.img" "$W/p.off"; mv "$W/q.img" "$W/q.off"
same "die anderen abgezogen: der Zwilling behält usb2" "$(names)" "da0=usb2"
mv "$W/z1.off" "$W/z1.img"
same "zweiter Zwilling eingebunden: der erste behält usb2" "$(names)" "da0=usb2 da1=usb1"
kill $PID5; wait $PID5 2>/dev/null

echo
[ $fails -eq 0 ] && echo "Alle Tests bestanden." || echo "$fails Test(s) fehlgeschlagen."
exit $((fails > 0))
