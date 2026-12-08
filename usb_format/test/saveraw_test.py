#!/usr/bin/env python3
"""Rohe Sicherung der Spielstände (src/saveraw.c) gegen den Host-Formatierer - Format und Verfahren des PS5 Cooling Center:
<Ort>/PS5-Sicherung/Spielstaende/<UTC-Zeit>/ mit manifest.json, pruefsummen.sha256 und der Marke .ps5cc-unfertig; Prüfen;
Zurückspielen nur auf derselben Konsole, mit Sicherung des Stands davor, über .ps5cc-neu + rename und Prüfung danach.
Aufruf: saveraw_test.py <host-binary> [port]   (gebaut mit -DSERVER_PORT=<port>, Standard 18132)"""
import hashlib
import http.client
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time

BIN = sys.argv[1]
PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 18132
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

fails = 0


def ok(name, extra=""):
    print("OK      " + name + (": " + extra if extra else ""))


def bad(name, extra=""):
    global fails
    fails += 1
    print("FEHLER  " + name + (": " + extra if extra else ""))


def check(name, cond, extra=""):
    (ok if cond else bad)(name, "" if cond else extra)


W = tempfile.mkdtemp(prefix="rawtest")
ROOT = os.path.join(W, "fx")
HOME = os.path.join(ROOT, "home")
SYS = os.path.join(ROOT, "sys")
STORE = os.path.join(ROOT, "store")
DATA = os.path.join(W, "data")          # interner Ort: das Elternverzeichnis (W)
SAND = os.path.join(W, "sandbox")
os.makedirs(DATA)
os.makedirs(SAND)
subprocess.check_output([sys.executable, os.path.join(HERE, "saves_fixture.py"), ROOT])
ALEX, SAM, JO = "1c3f8a0e", "2d4e9b1f", "3a5b7c9d"
CONSOLE = "CFI-1216A ••••1234"
BASE = os.path.join(W, "PS5-Sicherung", "Spielstaende")


def wr(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


# was eine Konsole außer den Abbildern hat: Meta-Ordner (Bilder, .sfo), game_setting.dat, die Datenbank der PS4-Titel
wr(os.path.join(HOME, ALEX, "savedata_prospero_meta", "user", "PPSA01234", "SAVEDATA00_icon0.png"), b"\x89PNG" + b"i" * 3000)
wr(os.path.join(HOME, ALEX, "savedata_prospero_meta", "user", "PPSA01234", "sub", "SAVEDATA00.sfo"), b"\0PSF" + b"s" * 500)
wr(os.path.join(HOME, ALEX, "savedata_meta", "user", "CUSA00001", "PS4DATA_icon0.png"), b"\x89PNG" + b"p" * 800)
wr(os.path.join(SYS, "savedata", ALEX, "game_setting.dat"), b"gs" * 100)
# eine Datei, deren Kopie der Host beim Zurücklesen verändert (USBFMT_RAW_DAMAGE): ein defektes Ziel
wr(os.path.join(HOME, ALEX, "savedata_prospero", "PPSA07890", "zzdamage.bin"), b"d" * 5000)

env = dict(os.environ, USBFMT_SAVES=HOME, USBFMT_SYSDATA=SYS, USBFMT_SAVEMNT_STORE=STORE, USBFMT_DATA=DATA, USBFMT_IMAGES="",
           USBFMT_SANDBOX=SAND, USBFMT_ACCOUNTS="Alex=1122334455667788;Sam=aabbccdd00112233", USBFMT_RAW_DAMAGE="zzdamage",
           USBFMT_MODEL="CFI-1216A", USBFMT_SERIAL="E00000001234", USBFMT_PROSPEROEDEN=os.path.join(W, "pe"))
srv = subprocess.Popen([BIN], env=env, stdout=open(os.path.join(W, "srv.log"), "w"), stderr=subprocess.STDOUT)


def cleanup():
    srv.send_signal(signal.SIGTERM)
    try:
        srv.wait(5)
    except subprocess.TimeoutExpired:
        srv.kill()
    # Meldungen der Sanitizer (HOST_CFLAGS=-fsanitize=...) stehen in der Serverausgabe
    log = open(os.path.join(W, "srv.log"), errors="replace").read()
    if "runtime error" in log or "Sanitizer" in log:
        bad("Sanitizer", log[-4000:])
    shutil.rmtree(W, ignore_errors=True)


def req(method, path, body=None):
    path += ("&" if "?" in path else "?") + "lang=de"
    c = http.client.HTTPConnection("127.0.0.1", PORT, timeout=120)
    h = {}
    if isinstance(body, (dict, list)):
        body = json.dumps(body).encode()
        h["Content-Type"] = "application/json"
    c.request(method, path, body=body, headers=h)
    r = c.getresponse()
    data = r.read()
    c.close()
    try:
        return r.status, json.loads(data)
    except ValueError:
        return r.status, {"raw": data[:300]}


def wait_job(timeout=120):
    end = time.time() + timeout
    while time.time() < end:
        st, j = req("GET", "/api/status")
        if st == 200 and not j.get("busy"):
            return j
        time.sleep(0.05)
    return None


def run_job(path, body):
    st, j = req("POST", path, body)
    res = wait_job() if st in (200, 202) else None
    return st, j, res or {}


for _ in range(100):
    try:
        if req("GET", "/api/info")[0] == 200:
            break
    except OSError:
        time.sleep(0.1)
else:
    print("FEHLER  Server startet nicht")
    sys.exit(1)


def listing():
    st, j = req("GET", "/api/saves/backups")
    return j


def sha(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()


def console_file(rel):
    """Pfad eines Namens der Sicherung auf der (nachgebildeten) Konsole"""
    if rel.startswith("home/"):
        return os.path.join(HOME, rel[5:])
    return os.path.join(SYS, "savedata", rel[7:])


try:
    # 1: leer, Konsolenkennung wie im Cooling Center
    j = listing()
    check("Liste ohne rohe Sicherungen", j.get("raw") == [] and j.get("raw_unfinished") == 0, str(j)[:300])
    check("Konsolenkennung 'Modell ••••1234'", j.get("console") == CONSOLE, repr(j.get("console")))

    # 2: Sichern (PS5- und PS4-Titel von Alex)
    st, r0, res = run_job("/api/saves/raw/backup", {"root": W, "titles": f"{ALEX}/PPSA01234\n{ALEX}/CUSA00001\n{ALEX}/PPSA01234"})
    check("Sichern angenommen", st == 202, f"{st} {r0}")
    check("Sichern erfolgreich", res.get("ok") is True and "2 Titel" in (res.get("message") or ""), str(res)[:400])
    dirs = sorted(os.listdir(BASE)) if os.path.isdir(BASE) else []
    check("ein Ordner mit UTC-Zeit", len(dirs) == 1 and re.fullmatch(r"\d{4}-\d\d-\d\d_\d\d-\d\d-\d\d", dirs[0] or ""), str(dirs))
    B1 = os.path.join(BASE, dirs[0]) if dirs else ""
    check("Marke entfernt", not os.path.exists(os.path.join(B1, ".ps5cc-unfertig")))
    m = json.load(open(os.path.join(B1, "manifest.json"), encoding="utf-8"))
    check("manifest.json: Kopf", m.get("format") == 1 and m.get("kind") == "backup" and m.get("console") == CONSOLE and
          isinstance(m.get("created"), (int, float)) and m.get("app", "").startswith("USB-Formatierer"), str({k: m.get(k) for k in ("format", "kind", "console", "app")}))
    check("manifest.json: Schlüsselreihenfolge wie das Cooling Center", list(m.keys()) == ["format", "kind", "created", "app", "console", "users", "titles", "system", "files", "bytes"], str(list(m.keys())))
    check("manifest.json: Benutzer", m.get("users") == [{"uid": ALEX, "name": "Alex"}], str(m.get("users")))
    tids = [(t["uid"], t["id"], t["platform"]) for t in m["titles"]]
    check("manifest.json: Titel ohne Doppel", tids == [(ALEX, "PPSA01234", "PS5"), (ALEX, "CUSA00001", "PS4")], str(tids))
    allfiles = [f for t in m["titles"] for f in t["files"]] + m["system"]
    rels = sorted(f["p"] for f in allfiles)
    want = [f"home/{ALEX}/savedata_prospero/PPSA01234/sdimg_SAVEDATA00", f"home/{ALEX}/savedata_prospero/PPSA01234/SAVEDATA00.bin",
            f"home/{ALEX}/savedata_prospero/PPSA01234/klein", f"home/{ALEX}/savedata_prospero_meta/user/PPSA01234/SAVEDATA00_icon0.png",
            f"home/{ALEX}/savedata_prospero_meta/user/PPSA01234/sub/SAVEDATA00.sfo", f"home/{ALEX}/savedata/CUSA00001/sdimg_PS4DATA",
            f"home/{ALEX}/savedata/CUSA00001/PS4DATA.bin", f"home/{ALEX}/savedata/CUSA00001/sdimg_sce_bu_PS4DATA",
            f"home/{ALEX}/savedata/CUSA00001/sce_bu_PS4DATA.bin", f"home/{ALEX}/savedata/CUSA00001/sdimg_ohneschluessel",
            f"home/{ALEX}/savedata_meta/user/CUSA00001/PS4DATA_icon0.png", f"system/{ALEX}/db/user/savedata.db",
            f"system/{ALEX}/game_setting.dat", f"system/{ALEX}/prospero/db/user/savedata.db"]
    check("alle Dateien beider Ordner samt Datenbanken", rels == sorted(want), str(sorted(set(rels) ^ set(want))))
    check("Zahlen im Kopf", m.get("files") == len(allfiles) and m.get("bytes") == sum(f["s"] for f in allfiles))
    good = True
    for f in allfiles:
        p = os.path.join(B1, f["p"])
        if not os.path.isfile(p) or sha(p) != f["h"] or os.path.getsize(p) != f["s"]:
            good = False
            bad("Datei der Sicherung", f["p"])
        elif not f["p"].startswith("system/") or "prospero" not in f["p"]:
            if sha(console_file(f["p"])) != f["h"]:
                good = False
                bad("gleich der Konsole", f["p"])
    check("jede Datei: Größe und SHA-256 stimmen", good)
    sums = open(os.path.join(B1, "pruefsummen.sha256"), encoding="utf-8").read().splitlines()
    check("pruefsummen.sha256 im Format von sha256sum", sorted(sums) == sorted(f"{f['h']}  {f['p']}" for f in allfiles), sums[:2])
    check("Rechte: Ordner 0700, Dateien 0600", (os.stat(B1).st_mode & 0o777) == 0o700 and
          (os.stat(os.path.join(B1, "manifest.json")).st_mode & 0o777) == 0o600 and
          (os.stat(os.path.join(B1, want[0])).st_mode & 0o777) == 0o600)

    # 3: Liste
    j = listing()
    raw = j.get("raw") or []
    check("Liste: eine Sicherung", len(raw) == 1 and raw[0]["path"] == B1 and raw[0]["kind"] == "backup" and raw[0]["this_console"] is True
          and raw[0]["loc"] == 0, str(raw)[:400])
    if raw:
        check("Liste: Titel mit Namen", [(t["id"], t["name"]) for t in raw[0]["titles"]] == [("PPSA01234", "Beispiel-Spiel: Die \"Rückkehr\""), ("CUSA00001", "PS4-Beispiel")],
              str(raw[0]["titles"]))

    # 4: Prüfen
    st, r0, res = run_job("/api/saves/raw/verify", {"path": B1})
    check("Prüfen: alles stimmt", st == 202 and res.get("ok") is True and "alle 14 Dateien" in (res.get("message") or ""), str(res)[:300])
    victim = os.path.join(B1, want[2])
    orig = open(victim, "rb").read()
    wr(victim, b"y" + orig[1:])
    st, r0, res = run_job("/api/saves/raw/verify", {"path": B1})
    check("Prüfen: veränderte Datei erkannt", res.get("ok") is False and "weicht von der Prüfsumme" in (res.get("message") or ""), str(res)[:300])
    # Zurückspielen aus einer beschädigten Sicherung: abgelehnt, nichts geändert
    before = open(console_file(want[0]), "rb").read()
    st, r0, res = run_job("/api/saves/raw/restore", {"path": B1, "titles": f"{ALEX}/PPSA01234"})
    check("Zurückspielen aus beschädigter Sicherung abgelehnt", res.get("ok") is False and "beschädigt" in (res.get("message") or ""), str(res)[:300])
    check("... ohne Sicherung davor", len(os.listdir(BASE)) == 1, str(os.listdir(BASE)))
    wr(victim, orig)
    st, r0 = req("POST", "/api/saves/raw/verify", {"path": B1 + "/../" + os.path.basename(B1)})
    check("Prüfen: fremder Pfad abgelehnt", st == 404, str(st))

    # 5: Zurückspielen - Konsole verändert, eine Datei dazu
    img = console_file(want[0])
    wr(img, b"NEU" + before[3:])
    extra = os.path.join(HOME, ALEX, "savedata_prospero", "PPSA01234", "neu_hinzu")
    wr(extra, b"x" * 77)
    st, r0, res = run_job("/api/saves/raw/restore", {"path": B1, "titles": f"{ALEX}/PPSA01234"})
    check("Zurückspielen erfolgreich", res.get("ok") is True and "Zurückgespielt: 1 Titel" in (res.get("message") or ""), str(res)[:400])
    check("... Abbild wieder wie gesichert", open(img, "rb").read() == before)
    check("... zusätzliche Datei entfernt", not os.path.exists(extra))
    check("... Hinweis auf die entfernte Datei", "1 Datei(en), die es in der Sicherung nicht gab" in (res.get("message") or ""), res.get("message"))
    left = [os.path.join(d, f) for d, _, fs in os.walk(os.path.join(HOME, ALEX)) for f in fs if f.endswith(".ps5cc-neu")]
    check("... keine .ps5cc-neu übrig", not left, str(left))
    undo = [d for d in os.listdir(BASE) if d.endswith("_vor-Zurueckspielen_PPSA01234")]
    check("... Sicherung des Stands davor", len(undo) == 1, str(os.listdir(BASE)))
    if undo:
        U = os.path.join(BASE, undo[0])
        mu = json.load(open(os.path.join(U, "manifest.json"), encoding="utf-8"))
        urels = sorted(f["p"] for t in mu["titles"] for f in t["files"])
        check("... Art undo, ohne Datenbank, mit dem veränderten Stand", mu["kind"] == "undo" and mu["system"] == [] and
              f"home/{ALEX}/savedata_prospero/PPSA01234/neu_hinzu" in urels and
              open(os.path.join(U, want[0]), "rb").read()[:3] == b"NEU", str(urels))
        j = listing()
        check("Liste: Sicherung davor erscheint als 'undo'", [b["kind"] for b in j["raw"]].count("undo") == 1, str([b["name"] for b in j["raw"]]))
        # die Sicherung davor lässt sich selbst zurückspielen
        st, r0, res = run_job("/api/saves/raw/restore", {"path": U, "titles": f"{ALEX}/PPSA01234"})
        check("Sicherung davor zurückspielen", res.get("ok") is True and open(img, "rb").read()[:3] == b"NEU" and os.path.exists(extra), str(res)[:300])
        run_job("/api/saves/raw/restore", {"path": B1, "titles": f"{ALEX}/PPSA01234"})

    # 6: Schutzregeln
    st, r0 = req("POST", "/api/saves/raw/restore", {"path": B1, "titles": f"{SAM}/PPSA07890"})
    check("Titel nicht in der Sicherung: 404", st == 404 and "nicht enthalten" in r0.get("error", ""), f"{st} {r0}")
    st, r0 = req("POST", "/api/saves/raw/restore", {"path": B1, "titles": "ffffffff/PPSA01234"})
    check("unbekannter Benutzer: 404", st == 404, f"{st} {r0}")
    st, r0 = req("POST", "/api/saves/raw/restore", {"path": B1, "titles": "../../x/PPSA01234"})
    check("falsche Angabe: 400", st == 400, f"{st} {r0}")
    other = os.path.join(BASE, "2020-01-01_00-00-00")
    shutil.copytree(B1, other)
    mo = json.load(open(os.path.join(other, "manifest.json"), encoding="utf-8"))
    mo["console"] = "CFI-1016A ••••9999"
    open(os.path.join(other, "manifest.json"), "w", encoding="utf-8").write(json.dumps(mo))
    st, r0 = req("POST", "/api/saves/raw/restore", {"path": other, "titles": f"{ALEX}/PPSA01234"})
    check("Sicherung einer anderen Konsole: 409", st == 409 and "anderen Konsole" in r0.get("error", ""), f"{st} {r0}")
    j = listing()
    check("Liste: fremde Konsole markiert", any(b["path"] == other and b["this_console"] is False for b in j["raw"]))
    shutil.rmtree(other)
    os.makedirs(os.path.join(SAND, "PPSA12345_000"))
    st, r0 = req("POST", "/api/saves/raw/restore", {"path": B1, "titles": f"{ALEX}/PPSA01234"})
    check("Spiel läuft: Zurückspielen 409", st == 409, f"{st} {r0}")
    st, r0 = req("POST", "/api/saves/raw/backup", {"root": W, "titles": f"{ALEX}/PPSA01234"})
    check("Spiel läuft: Sichern 409", st == 409, f"{st} {r0}")
    os.rmdir(os.path.join(SAND, "PPSA12345_000"))
    st, r0 = req("POST", "/api/saves/raw/backup", {"root": W, "titles": f"{ALEX}/PPSA88888"})
    check("App: 403", st == 403, f"{st} {r0}")
    st, r0 = req("POST", "/api/saves/raw/backup", {"root": "/tmp", "titles": f"{ALEX}/PPSA01234"})
    check("unbekanntes Ziel: 404", st == 404, f"{st} {r0}")
    unf = os.path.join(BASE, "2019-01-01_00-00-00")
    os.makedirs(unf)
    open(os.path.join(unf, ".ps5cc-unfertig"), "w").close()
    j = listing()
    check("unfertiger Ordner nur gezählt", j["raw_unfinished"] == 1 and all(b["path"] != unf for b in j["raw"]), str(j["raw_unfinished"]))
    st, r0 = req("POST", "/api/saves/raw/restore", {"path": unf, "titles": f"{ALEX}/PPSA01234"})
    check("unfertige Sicherung: 409", st == 409, f"{st} {r0}")
    shutil.rmtree(unf)

    # 7: defektes Ziel (eine Kopie weicht beim Zurücklesen ab): keine Sicherung, nichts bleibt liegen
    n0 = sorted(os.listdir(BASE))
    st, r0, res = run_job("/api/saves/raw/backup", {"root": W, "titles": f"{ALEX}/PPSA07890"})
    check("Zurücklesen weicht ab: Fehler", res.get("ok") is False and "Beim Zurücklesen weicht" in (res.get("message") or ""), str(res)[:300])
    check("... angefangener Ordner entfernt", sorted(os.listdir(BASE)) == n0, str(sorted(set(os.listdir(BASE)) ^ set(n0))))
    os.unlink(os.path.join(HOME, ALEX, "savedata_prospero", "PPSA07890", "zzdamage.bin"))

    # 8: alle Titel; ein Titel ohne Stand auf der Konsole (Ordner fehlt) wird zurückgespielt, ohne Sicherung davor
    time.sleep(1.1)   # neuer Zeitstempel
    st, r0, res = run_job("/api/saves/raw/backup", {"root": W, "all": True})
    check("alle Titel sichern", res.get("ok") is True, str(res)[:300])
    newest = sorted(d for d in os.listdir(BASE) if "_" in d and not d.endswith("PPSA01234"))[-1]
    B2 = os.path.join(BASE, newest)
    m2 = json.load(open(os.path.join(B2, "manifest.json"), encoding="utf-8"))
    ids2 = sorted((t["uid"], t["id"]) for t in m2["titles"])
    check("... alle Spiele aller Benutzer, keine Apps", ids2 == sorted([(ALEX, "PPSA01234"), (ALEX, "PPSA07890"), (ALEX, "PPSA09999"), (ALEX, "CUSA00001"),
                                                                       (SAM, "PPSA07890"), (SAM, "PPSA01234"), (JO, "PPSA00001")]), str(ids2))
    check("... Benutzer sortiert wie gefunden, je einmal", sorted(u["uid"] for u in m2["users"]) == sorted([ALEX, SAM, JO]), str(m2["users"]))
    samdir = os.path.join(HOME, SAM, "savedata_prospero", "PPSA07890")
    samimg = open(os.path.join(samdir, "sdimg_SAVEDATA01"), "rb").read()
    shutil.rmtree(samdir)
    nb = len(os.listdir(BASE))
    st, r0, res = run_job("/api/saves/raw/restore", {"path": B2, "titles": f"{SAM}/PPSA07890\n{ALEX}/CUSA00001"})
    check("zwei Titel zurückspielen", res.get("ok") is True and "Zurückgespielt: 2 Titel" in (res.get("message") or ""), str(res)[:400])
    check("... Titel ohne Stand: Hinweis", "keinen Stand" in (res.get("message") or ""), res.get("message"))
    check("... wieder da", open(os.path.join(samdir, "sdimg_SAVEDATA01"), "rb").read() == samimg)
    check("... nur eine Sicherung davor (PS4-Titel)", len(os.listdir(BASE)) == nb + 1, str(len(os.listdir(BASE)) - nb))

    # 9: Abbrechen während des Kopierens: nichts bleibt liegen
    big = os.path.join(HOME, JO, "savedata_prospero", "PPSA00001", "gross.bin")
    wr(big, os.urandom(1 << 20) * 200)
    n0 = sorted(os.listdir(BASE))
    st, r0 = req("POST", "/api/saves/raw/backup", {"root": W, "titles": f"{JO}/PPSA00001"})
    time.sleep(0.15)
    req("POST", "/api/cancel", {})
    res = wait_job() or {}
    check("Abbrechen: kein Erfolg, als Abbruch gemeldet", res.get("ok") is False and "Abgebrochen" in (res.get("message") or ""), str(res)[:200])
    check("... nichts liegen geblieben", sorted(os.listdir(BASE)) == n0, str(sorted(set(os.listdir(BASE)) ^ set(n0))))
    os.unlink(big)

    # 10: Verlauf
    st, h = req("GET", "/api/history")
    kinds = [e.get("kind") for e in (h.get("entries") or h.get("history") or [])] if isinstance(h, dict) else []
    check("Verlauf kennt die neuen Aufträge", {"save_raw_backup", "save_raw_verify", "save_raw_restore"} <= set(kinds), str(kinds[:12]))
    # 11: ProsperoEden wie im Cooling Center: ein erfundener Benutzer 00000000 mit einem Titel PPSA99008,
    # gewöhnliche Dateien unter <Emulator>/user/nand/user/save/0000000000000000 - sichern und zurückspielen ja, "Als ZIP" nicht
    PEU, PEI = "00000000", "PPSA99008"
    st, j = req("GET", "/api/saves")
    check("ProsperoEden fehlt: kein Eintrag", st == 200 and not any(x["key"] == "prosperoeden" for x in j["saves"]), str(j)[:200])
    st, r0 = req("POST", "/api/saves/raw/backup", {"root": W, "titles": f"{PEU}/{PEI}"})
    check("ProsperoEden fehlt: Sichern 404", st == 404, f"{st} {r0}")
    PE = os.path.join(W, "pe")
    PSAVE = os.path.join(PE, "user", "nand", "user", "save", "0000000000000000")
    prof, game = "0123456789abcdef0123456789abcdef", "0100000000010000"
    pf1, pf2 = os.path.join(PSAVE, prof, game, "save.dat"), os.path.join(PSAVE, prof, game, "sub", "slot1.bin")
    wr(pf1, b"S" * 4096)
    wr(pf2, b"T" * 1500)
    st, j = req("GET", "/api/saves")
    pe = [x for x in j.get("saves", []) if x["key"] == "prosperoeden"]
    check("Liste: ein Eintrag für ProsperoEden", len(pe) == 1 and pe[0]["uid"] == PEU and pe[0]["title_id"] == PEI and
          pe[0]["platform"] == "ProsperoEden" and pe[0]["size"] == 4096 + 1500 and pe[0]["username"] == "ProsperoEden", str(pe))
    st, r0 = req("POST", "/api/saves/backup", {"root": W, "keys": "prosperoeden"})
    check("Als ZIP: 403 mit Grund", st == 403 and "ProsperoEden" in r0.get("error", ""), f"{st} {r0}")
    st, r0 = req("GET", "/api/saves/download?keys=prosperoeden")
    check("Download als ZIP: 403", st == 403, f"{st} {r0}")
    st, r0 = req("POST", "/api/saves/raw/backup", {"root": W, "titles": f"{PEU}/PPSA01234"})
    check("anderer Titel des Emulators: 404", st == 404, f"{st} {r0}")

    time.sleep(1.1)
    nb = set(os.listdir(BASE))
    st, r0, res = run_job("/api/saves/raw/backup", {"root": W, "titles": f"{PEU}/{PEI}"})
    check("ProsperoEden sichern", res.get("ok") is True, str(res)[:300])
    new = sorted(set(os.listdir(BASE)) - nb)
    P1 = os.path.join(BASE, new[0]) if len(new) == 1 else ""
    mp = json.load(open(os.path.join(P1, "manifest.json"), encoding="utf-8")) if P1 else {}
    check("... Benutzer und Titel wie das Cooling Center", mp.get("users") == [{"uid": PEU, "name": "ProsperoEden"}] and
          [(t["uid"], t["id"], t["platform"], t["name"]) for t in mp.get("titles", [])] == [(PEU, PEI, "ProsperoEden", "ProsperoEden")],
          str({k: mp.get(k) for k in ("users", "titles")})[:400])
    prels = sorted(f["p"] for t in mp.get("titles", []) for f in t["files"])
    pre = f"home/{PEU}/prosperoeden/{PEI}/{prof}/{game}/"
    check("... Namen unter home/00000000/prosperoeden/PPSA99008, keine Datenbank", prels == [pre + "save.dat", pre + "sub/slot1.bin"] and
          mp.get("system") == [], str(prels) + str(mp.get("system")))
    if P1:
        check("... Inhalt gleich", sha(os.path.join(P1, pre + "save.dat")) == sha(pf1))
        st, r0, res = run_job("/api/saves/raw/verify", {"path": P1})
        check("... prüfen", res.get("ok") is True, str(res)[:200])

        # Zurückspielen: eine Datei verändert, eine fehlt, eine neue dazu
        wr(pf1, b"X" * 10)
        os.unlink(pf2)
        os.rmdir(os.path.dirname(pf2))
        pf3 = os.path.join(PSAVE, prof, game, "neu.dat")
        wr(pf3, b"n" * 20)
        nb = set(os.listdir(BASE))
        st, r0, res = run_job("/api/saves/raw/restore", {"path": P1, "titles": f"{PEU}/{PEI}"})
        check("ProsperoEden zurückspielen", res.get("ok") is True and "Zurückgespielt: 1 Titel" in (res.get("message") or ""), str(res)[:400])
        check("... Datei wieder wie gesichert", open(pf1, "rb").read() == b"S" * 4096)
        check("... fehlende Datei wieder da, offen für den Emulator (0666)", os.path.isfile(pf2) and (os.stat(pf2).st_mode & 0o777) == 0o666,
              oct(os.stat(pf2).st_mode) if os.path.exists(pf2) else "fehlt")
        check("... neue Datei entfernt", not os.path.exists(pf3))
        und = sorted(set(os.listdir(BASE)) - nb)
        check("... Sicherung davor", len(und) == 1 and und[0].endswith("_vor-Zurueckspielen_" + PEI), str(und))

        # alles sichern nimmt ProsperoEden mit
        time.sleep(1.1)
        nb = set(os.listdir(BASE))
        st, r0, res = run_job("/api/saves/raw/backup", {"root": W, "all": True})
        new = sorted(set(os.listdir(BASE)) - nb)
        ma = json.load(open(os.path.join(BASE, new[0], "manifest.json"), encoding="utf-8")) if len(new) == 1 else {}
        check("alle Titel sichern nimmt ProsperoEden mit", res.get("ok") is True and (PEU, PEI) in [(t["uid"], t["id"]) for t in ma.get("titles", [])] and
              any(u["uid"] == PEU for u in ma.get("users", [])), str(res)[:200])

        # eine Sicherung von 2.6.77 nannte den Benutzer "ProsperoEden (Switch-Emulator)" mit Kennzeichen "Switch": gelistet wie neu
        mpath = os.path.join(P1, "manifest.json")
        old = json.load(open(mpath, encoding="utf-8"))
        old["users"] = [{"uid": PEU, "name": "ProsperoEden (Switch-Emulator)"}]
        for t in old["titles"]:
            t["platform"] = "Switch"
        with open(mpath, "w", encoding="utf-8") as f:
            json.dump(old, f)
        ob = [b for b in (listing().get("raw") or []) if b["path"] == P1]
        check("ältere Sicherung: Benutzer und Kennzeichen ProsperoEden", len(ob) == 1 and
              ob[0]["users"] == [{"uid": PEU, "name": "ProsperoEden"}] and
              [(t["id"], t["platform"]) for t in ob[0]["titles"]] == [(PEI, "ProsperoEden")], str(ob)[:400])
    shutil.rmtree(PE)

finally:
    cleanup()

print(("== %d Fehler" % fails) if fails else "== alles bestanden")
sys.exit(1 if fails else 0)
