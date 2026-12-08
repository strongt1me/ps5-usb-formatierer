"""Logik der Windows-App ohne Fenster: Versionsvergleich, Duplikat-Kennzeichnung, Vorabprüfung (Fehlertext und "Danach frei"),
Paket-Hinweise und - gegen einen laufenden Testserver (Host-Fassung, optional) - die API-Aufrufe move_check und verify_games.
Aufruf: python tests/app_logic_test.py [host:port des Testservers]"""
import sys as _sys
for _s in (_sys.stdout, _sys.stderr):   # CI-Rechner geben oft in cp1252 aus: Umlaute und Ersatzzeichen dürfen nie zum Absturz führen
    try:
        _s.reconfigure(encoding="utf-8", errors="replace")
    except (AttributeError, ValueError):
        pass
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, HERE)
W = tempfile.mkdtemp(prefix="app-logic-")
os.environ["XDG_CONFIG_HOME"] = os.environ["APPDATA"] = W

import usb_formatierer as uf  # noqa: E402

fails = 0


def check(cond, text, why=""):
    global fails
    if cond:
        print("OK      " + text)
    else:
        fails += 1
        print("FEHLER  " + text + (" - " + str(why) if why else ""))


check(uf.ver_key("01.010.000") > uf.ver_key("01.009.999") and uf.ver_key("9.00") < uf.ver_key("12.00") and uf.ver_key("") == (),
      "ver_key: Abschnitte werden als Zahlen verglichen")

data = {"titles": [{"path": "/a", "version": "01.005.000"}, {"path": "/b", "version": "01.003.000"}, {"path": "/c", "version": ""},
                   {"path": "/d", "version": "01.000.000"}, {"path": "/e", "version": "01.000.000"}],
        "duplicates": [{"paths": ["/a", "/b"]}, {"paths": ["/d", "/e"]}, {"paths": ["/c", "/a"]}]}
m = uf.dup_marks(data)
check(m["/b"] == ("older", "01.003.000") and m["/d"] == ("dup", "01.000.000") and m["/e"] == ("dup", "01.000.000"),
      "dup_marks: ältere Version und gleiche Versionen")
m2 = uf.dup_marks({"titles": data["titles"][:2], "duplicates": [data["duplicates"][0]]})
check(m2["/a"][0] == "newest" and m2["/b"][0] == "older", "dup_marks: neueste und ältere Version", m2)
check(uf.dup_marks({}) == {}, "dup_marks: ohne Angaben leer")

bad, info = uf.move_check_text({"fits": False, "need": 100, "reserve": 10, "free": 50, "fat32": True, "big": ["riesig.bin"]})
check("riesig.bin" in bad and bad.count(".") >= 2 and info == "", "move_check_text: Platz und FAT32 zusammen, kein Hinweis", (bad, info))
bad, info = uf.move_check_text({"fits": True, "need": 1 << 20, "reserve": 0, "free": 10 << 20, "fat32": False, "big": []})
check(bad == "" and "9" in info, "move_check_text: passt – Hinweis nennt den freien Platz danach", (bad, info))

# Ziel-Auswahl: Lesetempo aus dem Verlauf, zu wenig Platz, FAT32
hist = [{"kind": "format", "mbps": 0, "model": "A", "size": 5}, {"kind": "speed", "mbps": 25, "model": "A", "size": 5},
        {"kind": "speed", "mbps": 300, "ident": "S1", "model": "B", "size": 9}]
small = {"name": "da1", "model": "A", "size": 5, "format": "FAT32", "mounts": [{"free": 100}]}
fast = {"name": "da2", "model": "B", "size": 9, "ident": "S1", "format": "exFAT", "mounts": [{"free": 10 << 30}]}
check(uf.read_mbps(small, hist) == 25 and uf.read_mbps(fast, hist) == 300 and uf.read_mbps({"name": "x"}, hist) == 0,
      "read_mbps: über Seriennummer bzw. Modell und Größe, Einträge ohne Tempo übersprungen")
t1, fits1 = uf.target_label(small, need=1000, history=hist)
t2, fits2 = uf.target_label(fast, need=1000, history=hist)
check(not fits1 and "25 MB/s" in t1 and "langsam" in t1 and "zu wenig Platz" in t1 and "4 GB" in t1, "target_label: zu klein, langsam, FAT32", t1)
check(fits2 and "300 MB/s" in t2 and "langsam" not in t2 and "4 GB" not in t2, "target_label: passt, schnell", t2)

# Verlauf als CSV und Namen aller Auftragsarten
import pc_common  # noqa: E402
csv_text = pc_common.history_csv([("PC", [{"t": 1, "kind": "format", "ok": True, "model": "M;1", "msg": 'a "b"'}]),
                                  ("PS5", [{"t": 2, "kind": "speed", "ok": False, "mbps": 88, "device": "da0"}])])
lines = csv_text.lstrip("\ufeff").split("\r\n")
check(csv_text.startswith("\ufefftime;where;kind") and lines[1].split(";")[1:4] == ["PS5", "speed", "failed"] and '"M;1"' in lines[2]
      and '"a ""b"""' in lines[2] and ";88;" in lines[1], "history_csv: neueste zuerst, Semikolon, Anführungszeichen", csv_text[:200])
check(all(pc_common.history_kind(k) != k for k in ("move", "game_verify", "game_checksum", "partial_discard", "orphan_delete",
                                                    "game_compare", "pkg_delete", "save_backup", "save_restore",
                                                    "save_raw_backup", "save_raw_verify", "save_raw_restore")),
      "history_kind: alle Auftragsarten des Formatierers haben einen Namen")

# Tempo-Verlauf je Datenträger (neueste Einträge zuerst, wie im Verlauf)
hist2 = [{"kind": "speed", "mbps": 60, "ident": "A", "model": "Stick", "size": 8},
         {"kind": "format", "mbps": 0, "ident": "A"},
         {"kind": "speed", "mbps": 120, "ident": "A", "model": "Stick", "size": 8},
         {"kind": "speed", "mbps": 118, "ident": "A", "model": "Stick", "size": 8},
         {"kind": "speed", "mbps": 300, "ident": "B", "model": "SSD", "size": 9},
         {"kind": "speed", "mbps": 30, "model": "Alt", "size": 4},
         {"kind": "speed", "mbps": 31, "model": "Alt", "size": 4}]
tr = {g["name"]: g for g in pc_common.speed_trends(hist2)}
check(set(tr) == {"Stick", "Alt"} and tr["Stick"]["vals"] == [118, 120, 60] and tr["Stick"]["drop"] and not tr["Alt"]["drop"],
      "speed_trends: je Datenträger älteste zuerst, nur ab zwei Messungen, Einbruch erkannt", tr)
check(pc_common.system_report({"fw": "12.00", "kext": "kstuff", "smp": {"version": "1.7", "caps": ["storage_eject", "x"]}})
      == "PS5: Firmware 12.00 · ShadowMountPlus 1.7 (2 capabilities, eject) · Kernel: kstuff"
      and "not reachable" in pc_common.system_report({"fw": "9.00", "smp": None}) and pc_common.system_report(None) == "PS5: -",
      "system_report: Firmware, ShadowMountPlus und Kernel-Erweiterungen für den Fehlerbericht")

# Inhalt vergleichen: welche Paare der Server vergleichen kann
F, EX, UFS, PFS = {"kind": "Ordner"}, {"kind": "exFAT"}, {"kind": "UFS2"}, {"kind": "PFS"}
check(uf.comparable(F, F) and uf.comparable(PFS, EX) and uf.comparable(F, EX) and uf.comparable(UFS, F) and not uf.comparable(F, PFS)
      and not uf.comparable({"kind": "?"}, F), "comparable: Ordner/Abbild gemischt nur mit exFAT- oder UFS2-Abbild")

# Verschleiß: Lesetempo kommt in den Verlauf, eine deutlich langsamere Messung desselben Datenträgers bringt einen Hinweis
pc_common.enable_history("wear-test")
stick = {"disk": 4, "model": "M", "size": 8 << 30, "serial": "S9", "volumes": []}
other = dict(stick, serial="S8")
for mbps in (100, 110, 95):
    check(pc_common.record_job(["speed", "4", str(stick["size"])], True, "gemessen", stick, info={"read": mbps}) == "",
          "record_job: ähnliches Tempo ohne Hinweis (%d MB/s)" % mbps)
check(pc_common.history_load()[0].get("mbps") == 95, "record_job: Lesetempo im Verlauf", pc_common.history_load()[0])
check(pc_common.record_job(["speed", "4", str(stick["size"])], True, "gemessen", other, info={"read": 30}) == "",
      "record_job: anderer Stick (andere Seriennummer) ohne Hinweis")
note = pc_common.record_job(["speed", "4", str(stick["size"])], True, "gemessen", stick, info={"read": 40})
check("100 MB/s" in note and "verschlissen" in note and "verschlissen" in pc_common.history_load()[0]["msg"],
      "record_job: deutlich langsamer als der Median früherer Messungen - Hinweis in Meldung und Verlauf", note)
check(pc_common.slower_note([{"mbps": 8, "ident": "A"}], {"mbps": 4, "ident": "A"}) == "",
      "slower_note: langsame Sticks schwanken - unter 5 MB/s Unterschied kein Hinweis")
check(pc_common.record_job(["speed", "4", "1"], False, "Abgebrochen.", stick, info={"read": 1}) == ""
      and "mbps" not in pc_common.history_load()[0], "record_job: fehlgeschlagene Messung ohne Tempo und ohne Hinweis")

# Beschädigter Verlauf: falsche Typen, NaN/Unendlich, kaputte Bytes, zu tief verschachtelt - record_job nach einem
# gelungenen Auftrag darf daran nie scheitern ("Unerwarteter Fehler" statt Erfolgsmeldung)
check(pc_common.history_entry({"kind": "speed", "mbps": float("nan"), "size": "8", "t": 5, "secs": True, "ident": None})
      == {"kind": "speed", "t": 5} and pc_common.history_entry({"kind": 3}) is None and pc_common.history_entry([1]) is None
      and pc_common.history_entry({"kind": "format", "t": 1 << 40, "mbps": -1, "model": "M"}) == {"kind": "format", "model": "M"},
      "history_entry: Felder mit falschem Typ oder unsinnigem Wert fallen weg")
with open(pc_common._history["path"], "ab") as fh:
    fh.write(b'{"kind": "speed", "mbps": "schnell", "size": "gross", "ident": ["S9"], "t": 1e99, "secs": NaN}\n'
             b'{"kind": "speed", "mbps": Infinity, "size": [1], "model": 5, "ident": "S9"}\n'
             b'{"kind": "speed", "mbps": true, "size": -3, "ident": "S9"}\n'
             b'{"kind": 7}\n\xff\xfe kaputte Bytes\n' + b"[" * 100000 + b"\n")
try:
    note = pc_common.record_job(["speed", "4", str(stick["size"])], True, "gemessen", stick, info={"read": 97})
    h = pc_common.history_load()
    nums_ok = all(isinstance(e.get(k, 0), (int, float)) and not isinstance(e.get(k, 0), bool)
                  for e in h for k in ("t", "secs", "size", "mbps"))
    check(isinstance(note, str) and h[0].get("mbps") == 97 and nums_ok and all(isinstance(e.get("ident", ""), str) for e in h)
          and len(h) == 10, "record_job: beschädigter Verlauf wird bereinigt statt den Erfolg zum Fehler zu machen", h)
except Exception as e:   # genau das darf nicht passieren
    check(False, "record_job: beschädigter Verlauf wird bereinigt statt den Erfolg zum Fehler zu machen", repr(e))

# "Abbrechen" nennt den Auftrag, den der Status zuletzt als laufend meldete - und keinen, wenn keiner lief
calls = []
fake = uf.Api.__new__(uf.Api)
fake._call = lambda path, body=None, timeout=4: calls.append((path, body)) or (
    {"busy": True, "job": 42} if path == "/api/status" and len(calls) == 1 else {"busy": False, "job": 42} if path == "/api/status" else {})
fake.status()
fake.cancel()
fake.status()
fake.cancel(keep=True)
check(calls[1] == ("/api/cancel", {"job": 42}) and calls[3] == ("/api/cancel", {"keep": True}),
      "Abbrechen: mit der Nummer des laufenden Auftrags, ohne Nummer, wenn keiner läuft", calls)

hints = uf.pkg_hints({"fwhigh": True, "minfw": "9.00", "vs": "older", "inst": "01.005.000", "cat": "update"}, "8.20")
check([k for k, _t in hints] == ["bad", "warn"], "pkg_hints: Firmware zu alt und ältere Version", hints)
check(uf.pkg_hints({"cat": "dlc", "fwhigh": False}, "8.20") == [], "pkg_hints: Zusatzinhalt ohne Hinweise")

if len(sys.argv) > 1:   # laufender Testserver: die neuen Aufrufe der App wirklich abschicken
    host = sys.argv[1].split(":")[0]
    uf.API_PORT = int(sys.argv[1].split(":")[1]) if ":" in sys.argv[1] else uf.API_PORT
    api = uf.Api(host)
    lib = api._call("/api/library")
    keys = {t["path"].rsplit("/", 1)[-1]: t["key"] for t in lib["titles"]}
    r = api.move_check("da1", keys=[keys["Beta"]])
    check(r.get("fits") is True and "need" in r and "free" in r, "move_check gegen den Server", r)
    check(uf.move_check_text(r)[1] != "", "move_check_text mit der Serverantwort: Hinweis vorhanden")
    api.verify_games([keys["gut.ffpfs"]])
    import time
    for _ in range(100):
        st = api._call("/api/status")
        if not st.get("busy"):
            break
        time.sleep(0.2)
    check(st.get("ok") and "stimmt" in st.get("message", ""), "verify_games: Prüfsumme stimmt", st.get("message"))

    # neue Aufrufe: Einzelheiten, Prüfsumme anlegen, Teilkopie verwerfen (der Testserver hat dafür ohne.ffpfs und eine Teilkopie auf da1)
    lib = api._call("/api/library")
    keys = {t["path"].rsplit("/", 1)[-1]: t["key"] for t in lib["titles"]}
    info = api.game_info(keys["Beta"])
    check(info.get("id") == "PPSA00002" and "entries" in info and "checksum" in info, "game_info gegen den Server", info)
    if "ohne.ffpfs" in keys:
        api.checksum_games([keys["ohne.ffpfs"]])
        for _ in range(100):
            st = api._call("/api/status")
            if not st.get("busy"):
                break
            time.sleep(0.2)
        check(st.get("ok") and "angelegt" in st.get("message", ""), "checksum_games: Prüfsumme angelegt", st.get("message"))
    if lib.get("partials"):
        dev = lib["partials"][0]["device"]
        api.discard_copy_partial(dev)
        for _ in range(100):
            st = api._call("/api/status")
            if not st.get("busy"):
                break
            time.sleep(0.2)
        lib2 = api._call("/api/library?refresh=1")
        check(st.get("ok") and not lib2.get("partials"), "discard_copy_partial: Teilkopie verworfen", st.get("message"))

# zwei Fenster desselben Programms: keines überschreibt die Änderungen des anderen
APP = "merge-test"
pc_common.save_settings(APP, {})
a = pc_common.load_settings(APP)
pc_common._settings_base.pop(APP, None)   # zweites Fenster: eigener Ladestand (im selben Prozess nachgestellt)
b = pc_common.load_settings(APP)
base_b = pc_common._settings_base[APP]
pc_common._settings_base[APP] = {}        # Fenster A hat {} geladen
a["host"] = "192.168.1.5"
a["copy_queue"] = [{"keys": ["1"], "device": "da1"}]
pc_common.save_settings(APP, a)
pc_common._settings_base[APP] = base_b    # Fenster B (hat ebenfalls {} geladen) ändert nur die Sprache
b["lang"] = "en"
pc_common.save_settings(APP, b)
now = pc_common.load_settings(APP)
check(now.get("host") == "192.168.1.5" and now.get("lang") == "en" and now.get("copy_queue"), "save_settings: Änderungen zweier Fenster bleiben beide erhalten", now)
check(b.get("host") == "192.168.1.5", "save_settings: das speichernde Fenster bekommt die Änderung des anderen mit", b)
b.pop("copy_queue")
pc_common.save_settings(APP, b)
check("copy_queue" not in pc_common.load_settings(APP), "save_settings: hier gelöschter Schlüssel bleibt gelöscht")

# verschachtelt: das Bedienfeld "Am PC – frei" hält einen Verweis auf settings["standard"] - der muss nach jedem Speichern gelten
APP2 = "merge-test-2"
pc_common.save_settings(APP2, {})
s = pc_common.load_settings(APP2)
panel = s.setdefault("standard", {})
s["page"] = "games"
pc_common.save_settings(APP2, s)           # anderes Speichern (Reiterwechsel)
panel["fs"] = "ntfs"                       # danach ändert das Bedienfeld seine Einstellung
pc_common.save_settings(APP2, s)
check(s["standard"] is panel and pc_common.load_settings(APP2).get("standard", {}).get("fs") == "ntfs",
      "save_settings: verschachtelte Einstellung bleibt dasselbe Objekt und wird gespeichert", pc_common.load_settings(APP2))
# zwei Fenster ändern verschiedene Schlüssel im selben verschachtelten Wörterbuch
pc_common.save_settings(APP2, {"standard": {"fs": "exfat", "label": ""}})
x = pc_common.load_settings(APP2)
base_x = pc_common._settings_base[APP2]
y = pc_common.load_settings(APP2)
pc_common._settings_base[APP2] = base_x
x["standard"]["fs"] = "fat32"
pc_common.save_settings(APP2, x)
pc_common._settings_base[APP2] = {"standard": {"fs": "exfat", "label": ""}}
y["standard"]["label"] = "STICK"
pc_common.save_settings(APP2, y)
now = pc_common.load_settings(APP2)["standard"]
check(now.get("fs") == "fat32" and now.get("label") == "STICK", "save_settings: Änderungen zweier Fenster im selben Bereich bleiben beide", now)

# kaputte bzw. unlesbare Datei: Zusammenführen hieße sonst "anderes Fenster hat alles gelöscht"
APP3 = "merge-test-3"
pc_common.save_settings(APP3, {"host": "1.2.3.4", "lang": "de", "standard": {"fs": "ntfs"}})
s3 = pc_common.load_settings(APP3)
with open(pc_common.settings_file(APP3), "w", encoding="utf-8") as f:
    f.write("{kaputt")
s3["lang"] = "en"
pc_common.save_settings(APP3, s3)
now = pc_common.load_settings(APP3)
check(now.get("host") == "1.2.3.4" and now.get("lang") == "en" and now.get("standard", {}).get("fs") == "ntfs",
      "save_settings: kaputte Datei löscht beim Speichern keine Einstellungen", now)
# Schreiben scheitert (Datei gesperrt): die Änderung geht beim nächsten Speichern nicht verloren
real_replace = pc_common.os.replace


def locked(*_a):
    raise PermissionError("gesperrt")


pc_common.os.replace = locked
pc_common.time_sleep, pc_common.time.sleep = pc_common.time.sleep, lambda _s: None
now["lang"] = "fr"
pc_common.save_settings(APP3, now)
pc_common.os.replace, pc_common.time.sleep = real_replace, pc_common.time_sleep
pc_common.save_settings(APP3, now)
check(pc_common.load_settings(APP3).get("lang") == "fr", "save_settings: nach gescheitertem Schreiben bleibt die Änderung",
      pc_common.load_settings(APP3))

# verbundenes Fenster: die Adresse der PS5 bleibt hier, auch wenn ein anderes Fenster eine andere gespeichert hat
APP4 = "merge-test-4"
pc_common.save_settings(APP4, {"host": "10.0.0.1", "lang": "de"})
c = pc_common.load_settings(APP4)
base_c = pc_common._settings_base[APP4]
d = pc_common.load_settings(APP4)
d["host"] = "10.0.0.2"
pc_common.save_settings(APP4, d)           # anderes Fenster verbindet sich mit einer anderen PS5
pc_common._settings_base[APP4] = base_c
c["lang"] = "en"
pc_common.save_settings(APP4, c, keep=("host",))
now = pc_common._read_settings(APP4)      # nur lesen - load_settings setzte den Ladestand dieses Fensters neu
check(c.get("host") == "10.0.0.1" and now.get("host") == "10.0.0.2" and now.get("lang") == "en",
      "save_settings: keep behält die Adresse im Speicher, die Datei behält die des anderen Fensters", (c, now))
pc_common.save_settings(APP4, c)           # getrennt: jetzt gilt wieder die Datei
check(c.get("host") == "10.0.0.2", "save_settings: ohne keep kommt die Adresse aus der Datei", c)

# Datenträger am PC: geänderte Karte im selben Leser (gleiche Nummer, Größe, Seriennummer) fällt auf
card = {"disk": 3, "size": 64 << 30, "serial": "READER1", "model": "Leser",
        "volumes": [{"letters": "E:", "label": "PS5", "fs": "exFAT", "total": 64 << 30, "free": 1 << 30}]}
other = dict(card, volumes=[dict(card["volumes"][0], label="FOTOS", fs="FAT32")])
check(pc_common.pc_fingerprint(card) == pc_common.pc_fingerprint(dict(card, volumes=[dict(card["volumes"][0], free=5)]))
      and pc_common.pc_fingerprint(card) != pc_common.pc_fingerprint(other)
      and pc_common.pc_find_same([other], card) is other,
      "pc_fingerprint: andere Karte gleicher Größe im selben Leser fällt auf, belegter Platz zählt nicht")

# Falsche oder kaputte Gegenstelle: Bilder vor Tk prüfen, Dateinamen säubern, keine Weiterleitungen, Größengrenze
def png(w, h, extra=b""):
    return b"\x89PNG\r\n\x1a\n" + b"\x00\x00\x00\x0dIHDR" + w.to_bytes(4, "big") + h.to_bytes(4, "big") + b"\x08\x06\0\0\0" + extra


check(uf.png_ok(png(64, 64)) and uf.png_ok(png(4096, 1)), "png_ok: gültiger Kopf bis 4096 Pixel")
check(not uf.png_ok(png(5000, 10)) and not uf.png_ok(png(0, 10)) and not uf.png_ok(b"GIF89a" + bytes(30))
      and not uf.png_ok(png(10, 10, bytes(uf.ICON_MAX))) and not uf.png_ok(b"\x89PNG\r\n\x1a\n") and not uf.png_ok(None),
      "png_ok: zu große Maße, Maß 0, kein PNG, zu große Datei, abgeschnitten")
check(uf.safe_file_name("CUSA1_..\\..\\Windows/evil.zip", "x.zip") == "evil.zip", "safe_file_name: nur der Dateiname")
check(uf.safe_file_name('a<b>c:d"e|f?g*h\x01.zip', "x.zip") == "a_b_c_d_e_f_g_h_.zip", "safe_file_name: verbotene Zeichen ersetzt")
check(uf.safe_file_name("CON.zip", "x.zip") == "_CON.zip" and uf.safe_file_name("lpt1", "x.zip") == "_lpt1",
      "safe_file_name: Gerätenamen entschärft")
check(uf.safe_file_name(" .. ", "x.zip") == "x.zip" and uf.safe_file_name("name. ", "x.zip") == "name",
      "safe_file_name: leer -> Vorgabe, kein Punkt/Leerzeichen am Ende")
long = uf.safe_file_name("A" * 300 + ".zip", "x.zip")
check(len(long) <= 120 and long.endswith(".zip"), "safe_file_name: lange Namen gekürzt, Endung bleibt", len(long))

import http.server  # noqa: E402
import socket  # noqa: E402
import struct  # noqa: E402
import threading  # noqa: E402

hits = []


class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def do_GET(self):
        hits.append(self.path)
        if self.path.startswith("/api/status"):   # Weiterleitung auf eine andere Seite
            self.send_response(302)
            self.send_header("Location", "/elsewhere")
            self.send_header("Content-Length", "0")
            self.end_headers()
        elif self.path.startswith("/api/info"):   # riesige Antwort
            body = b'{"version": "' + b"x" * 5000 + b'"}'
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        else:
            body = b'{"ok": true}'
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)


srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
threading.Thread(target=srv.serve_forever, daemon=True).start()
api = uf.Api("127.0.0.1")
api.base = "http://127.0.0.1:%d" % srv.server_address[1]
try:
    api.status()
    check(False, "Weiterleitung: wird nicht befolgt")
except uf.ApiError as e:
    check(e.code == 302 and not any(h.startswith("/elsewhere") for h in hits), "Weiterleitung: wird nicht befolgt (HTTP 302 als Fehler)", e)
except Exception as e:
    check(False, "Weiterleitung: wird nicht befolgt", repr(e))
old_max = uf.JSON_MAX
uf.JSON_MAX = 1000
try:
    api.info()
    check(False, "Antwortgröße: zu große JSON-Antwort wird abgelehnt")
except ConnectionError as e:
    check(uf._("Die Antwort der PS5 ist zu groß.") in str(e), "Antwortgröße: zu große JSON-Antwort wird abgelehnt", e)
finally:
    uf.JSON_MAX = old_max
check(api.get("/api/x") == {"ok": True}, "Antwortgröße: normale Antwort kommt an")
# Schließen während eines Downloads (abort gesetzt): aufhören, die eigene halbe Datei nicht liegen lassen
stop = threading.Event()
stop.set()
part = os.path.join(W, "sicherung.img.zst.part")
try:
    api.download("t", part, stop)
    check(False, "Download abgebrochen: hört auf")
except ConnectionError:
    check(not os.path.exists(part), "Download abgebrochen: hört auf und entfernt die .part-Datei")
zpath = os.path.join(W, "saves.zip")
try:
    api.download_save(["a"], zpath, stop)
    check(False, "ZIP-Download abgebrochen: hört auf")
except ConnectionError:
    check(not os.path.exists(zpath + ".part") and not os.path.exists(zpath), "ZIP-Download abgebrochen: keine .part-Datei")
srv.shutdown()
srv.server_close()

# Hochladen: Die PS5 sagt sofort ab und schließt die Verbindung, während noch gesendet wird - gemeldet wird ihr Grund
lsock = socket.socket()
lsock.bind(("127.0.0.1", 0))
lsock.listen(1)


def refuse():
    c, _a = lsock.accept()
    buf = b""
    while b"\r\n\r\n" not in buf:
        buf += c.recv(4096)
    body = '{"error": "Es läuft bereits ein Auftrag"}'.encode("utf-8")
    c.sendall(b"HTTP/1.1 409 Conflict\r\nContent-Type: application/json\r\nContent-Length: %d\r\nConnection: close\r\n\r\n"
              % len(body) + body)
    c.settimeout(0.5)
    end = time.time() + 1   # kurz weiterlesen (wie drain_body), dann hart schließen (RST)
    try:
        while time.time() < end and c.recv(65536):
            pass
    except OSError:
        pass
    c.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
    c.close()


import time  # noqa: E402

threading.Thread(target=refuse, daemon=True).start()
big = os.path.join(W, "gross.img.zst")
with open(big, "wb") as f:
    f.truncate(256 << 20)
api.base = "http://127.0.0.1:%d" % lsock.getsockname()[1]
try:
    api.upload({"name": "da0", "size": 1 << 30, "mounts": []}, big)
    check(False, "Hochladen: sofortige Absage der PS5")
except uf.ApiError as e:
    check("bereits ein Auftrag" in str(e) and e.code == 409, "Hochladen: sofortige Absage zeigt den Grund der PS5", e)
except Exception as e:
    check(False, "Hochladen: sofortige Absage zeigt den Grund der PS5", repr(e))
lsock.close()
try:
    os.remove(big)
except OSError:
    pass

# Suche des Formatierers, wenn die PS5 Verbindungen zu geschlossenen Ports stumm verwirft, statt sie abzulehnen (so
# eine PS5 im Test: 192.0.2.94, nichts davon geht ins Netz): Das heißt "kein Formatierer", sofern die PS5 selbst
# antwortet (DDP) - sonst ist sie nicht erreichbar, und der Zustand bleibt unklar. Den ELF-Loader (9021) fasst die
# Suche nie an: Jede Verbindung wäre für ihn ein leerer Ladeversuch
import ps5_discovery  # noqa: E402

PS5 = "192.0.2.94"
real_cc = socket.create_connection
real_answers = ps5_discovery.ps5_answers
quiet = socket.socket()   # nimmt an, antwortet aber nie
quiet.bind(("127.0.0.1", 0))
quiet.listen(16)
net = {"ps5": True, "quiet": None, "loader": 0}


def fake_cc(addr, timeout=None, *a, **k):
    if addr[0] != PS5:
        return real_cc(addr, timeout, *a, **k)
    port = addr[1]
    if port == uf.LOADER_PORT:
        net["loader"] += 1
    if port == net["quiet"]:
        return real_cc(("127.0.0.1", quiet.getsockname()[1]), timeout)
    raise TimeoutError("timed out")   # wie die PS5: das SYN verschwindet, keine Ablehnung


old_port, uf.API_PORT = uf.API_PORT, ps5_discovery.API_PORTS[0]
socket.create_connection = fake_cc
ps5_discovery.ps5_answers = lambda ip, *a, **k: ip == PS5 and net["ps5"]
try:
    check(ps5_discovery.port_state(PS5, 8190) == "free", "verworfene Verbindung: Port gilt als frei, nicht als still")
    net["quiet"] = 8190
    check(ps5_discovery.port_state(PS5, 8190) == "silent", "nimmt an, antwortet aber nicht: still")
    net["quiet"] = None
    t = time.time()
    try:
        uf.Api(PS5).status()
        check(False, "alle Ports verworfen, PS5 antwortet: kein Formatierer (Refused)")
    except uf.Refused as e:
        check(PS5 in str(e) and time.time() - t < 3, "alle Ports verworfen, PS5 antwortet: kein Formatierer (Refused)", e)
    except Exception as e:
        check(False, "alle Ports verworfen, PS5 antwortet: kein Formatierer (Refused)", repr(e))
    net["ps5"] = False
    try:
        uf.Api(PS5).status()
        check(False, "PS5 gar nicht erreichbar: Zustand unklar (kein Refused)")
    except uf.Refused as e:
        check(False, "PS5 gar nicht erreichbar: Zustand unklar (kein Refused)", repr(e))
    except ConnectionError:
        check(True, "PS5 gar nicht erreichbar: Zustand unklar (kein Refused)")
    check(net["loader"] == 0, "die Suche fasst den ELF-Loader (Port 9021) nie an", net["loader"])
finally:
    socket.create_connection = real_cc
    ps5_discovery.ps5_answers = real_answers
    uf.API_PORT = old_port
    quiet.close()

# ps5_answers selbst: eine PS5, die per DDP antwortet (hier ein UDP-Gegenüber auf 127.0.0.1), und eine Adresse ohne
ddp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
ddp.bind(("127.0.0.1", 0))


def ddp_reply():
    try:
        data, addr = ddp.recvfrom(2048)
        if data.startswith(b"SRCH"):
            ddp.sendto(b"HTTP/1.1 200 Ok\nhost-type:PS5\nhost-name:PS5-Test\n", addr)
    except OSError:
        pass


threading.Thread(target=ddp_reply, daemon=True).start()
t = time.time()
check(ps5_discovery.ps5_answers("127.0.0.1", timeout=2, port=ddp.getsockname()[1]) and time.time() - t < 1,
      "ps5_answers: antwortende PS5 erkannt, ohne die volle Zeit abzuwarten")
ddp.close()
free = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
free.bind(("127.0.0.1", 0))
free_port = free.getsockname()[1]
free.close()
check(not ps5_discovery.ps5_answers("127.0.0.1", timeout=0.6, port=free_port), "ps5_answers: keine Antwort heißt nicht erreichbar")
# Antwort von einer anderen Adresse (hier 127.0.0.2) zählt nicht: gefragt war 127.0.0.1
ddp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
ddp.bind(("127.0.0.1", 0))
other = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
other.bind(("127.0.0.2", 0))


def ddp_reply_other():
    try:
        for _ in range(2):
            _data, addr = ddp.recvfrom(2048)
            other.sendto(b"HTTP/1.1 200 Ok\nhost-type:PS5\nhost-name:PS5-Fremd\n", addr)
    except OSError:
        pass


threading.Thread(target=ddp_reply_other, daemon=True).start()
check(not ps5_discovery.ps5_answers("127.0.0.1", timeout=0.6, port=ddp.getsockname()[1]),
      "ps5_answers: Antwort einer anderen Adresse zählt nicht")
ddp.close()
other.close()

print("Alle App-Logik-Tests bestanden." if not fails else "%d Fehler" % fails)
sys.exit(1 if fails else 0)
