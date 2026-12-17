"""PC-Programme ohne Oberfläche: Hinweis auf neue Versionen (Auswertung der GitHub-Antwort, passende Datei je
System, Release-Hinweise als Text, Abruf über eine file:-Adresse, Fenster "Was ist neu" falls ein Bildschirm da ist) und "Image prüfen" über den Helfer ohne Administratorrechte (PlainJob) - heile, beschädigte,
abgeschnittene Datei und eine falsche .sha256 daneben.

    python windows/tests/pc_tools_test.py <test-helfer>   (usbfmt_win_test.exe bzw. usbfmt_linux mit -DUSBFMT_TEST)

Das Image legt der Test-Helfer selbst an (--image: Abbild-Datei statt Datenträger)."""
import hashlib
import json
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.environ["USBFMT_NO_UPDATE_CHECK"] = ""
import pc_common  # noqa: E402

HELPER = os.path.abspath(sys.argv[1])
fails = 0


def check(name, ok, extra=""):
    global fails
    print(("OK      " if ok else "FEHLER  ") + name + ("" if ok else f"  [{extra}]"))
    fails += 0 if ok else 1


# ---------------------------------------------------------------- neue Version?
cur = pc_common.version_tuple(pc_common.APP_VERSION)
check("eigene Version lesbar", cur is not None, pc_common.APP_VERSION)
newer = f"{cur[0]}.{cur[1]}.{cur[2] + 1}"
url = pc_common.REPO_URL + f"/releases/tag/v{newer}"
nr = pc_common.newer_release
dl = f"{pc_common.REPO_URL}/releases/download/v{newer}/"
names = ["PS5-USB-Formatierer.exe", "USB-Formatierer.exe", "PS5-USB-Formatierer-x86_64.AppImage",
         "PS5-USB-Formatierer-linux-x86_64.tar.gz", "USB-Formatierer-linux-aarch64.tar.gz", "usb_format.elf"]
rel = {"tag_name": "v" + newer, "html_url": url, "body": "## Neu\n\n- **schneller**\n- [Hilfe](x)",
       "assets": [{"name": n, "browser_download_url": dl + n, "digest": "sha256:" + hashlib.sha256(n.encode()).hexdigest()}
                  for n in names[:-1]]
       + [{"name": names[-1], "browser_download_url": dl + names[-1], "digest": "md5:1234"},
          {"name": "Boese.exe", "browser_download_url": "https://boese.example/Boese.exe"}, "kaputt"]}
found = nr(rel)
check("neuere Version erkannt", found and found["version"] == newer and found["url"] == url, found)
check("nur Dateien dieses Releases übernommen", found and sorted(found["assets"]) == sorted(names), found)
check("Prüfsummen von GitHub übernommen, ungültige weggelassen", found
      and found["digests"].get(names[0]) == hashlib.sha256(names[0].encode()).hexdigest()
      and names[-1] not in found["digests"] and len(found["digests"]) == len(names) - 1, found and found["digests"])
check("Release-Hinweise übernommen", found and found["notes"].startswith("## Neu"), found)
check("Hinweise als Text", pc_common.plain_notes(found["notes"]) == "Neu\n\n• schneller\n• Hilfe",
      pc_common.plain_notes(found["notes"]))
pick = pc_common.release_file
if pc_common.IS_WIN:
    check("Windows: passende .exe", pick(found, "USB-Formatierer") == ("USB-Formatierer.exe", dl + "USB-Formatierer.exe"))
else:
    arch = pc_common.machine()
    want = "PS5-USB-Formatierer-x86_64.AppImage" if arch == "x86_64" else None
    check("Linux: AppImage vor dem Archiv", (pick(found, "PS5-USB-Formatierer") or (None,))[0] == want,
          pick(found, "PS5-USB-Formatierer"))
    check("Linux: Archiv, wenn kein AppImage", (pick(found, "USB-Formatierer") or (None,))[0]
          == (None if arch != "aarch64" else "USB-Formatierer-linux-aarch64.tar.gz"), pick(found, "USB-Formatierer"))
check("keine passende Datei: None", pick({"assets": {}}, "USB-Formatierer") is None)
check("gleiche Version: nichts", nr({"tag_name": "v" + pc_common.APP_VERSION, "html_url": url}) is None)
check("ältere Version: nichts", nr({"tag_name": "v0.9.9", "html_url": url}) is None)
check("Vorabversion: nichts", nr({"tag_name": "v" + newer, "prerelease": True}) is None)
check("Unsinn: nichts", nr({"tag_name": "neu"}) is None and nr([]) is None and nr({}) is None)
check("fremder Link wird nicht geöffnet",
      nr({"tag_name": "v" + newer, "html_url": "https://boese.example/x"})["url"] == url
      and nr({"tag_name": "v" + newer, "html_url": pc_common.REPO_URL + "/releases/../../anderes"})["url"] == url)
bad = nr({"tag_name": "v" + newer, "body": 5, "assets": 7})
check("Unsinn in Hinweisen/Dateien: leer", bad and bad["notes"] == "" and bad["assets"] == {}, bad)
check("zweistellig verglichen (2.10.0 > 2.9.9)", nr({"tag_name": "v2.10.0"}, current="2.9.9") is not None)

# Changelog: alle Versionen seit der installierten
cur_s = pc_common.APP_VERSION
top = f"{cur[0]}.{cur[1]}.{cur[2] + 2}"
older = f"{cur[0]}.{cur[1]}.{cur[2] - 1}" if cur[2] else "0.0.1"
log = (f"# Changelog\n\nText\n\n## [Unreleased]\n\n### Added\n\n- noch nicht\n\n## [{top}] – 2099-01-02\n\n### Fixed\n\n"
       f"- neuester\n\n## [{newer}] – 2099-01-01\n\n### Added\n\n- dazwischen\n\n## [{cur_s}] – 2026-01-01\n\n### Added\n\n"
       f"- installiert\n\n## [{older}] – 2025-01-01\n\n### Added\n\n- alt\n\n[Unreleased]: https://x\n[{top}]: https://y\n")
since = pc_common.changes_since(log, cur_s, top)
check("Changelog: nur Versionen nach der installierten bis zur neuen, neueste zuerst",
      since.startswith(f"## {top} – 2099-01-02") and "dazwischen" in since and since.index("neuester") < since.index("dazwischen")
      and "installiert" not in since and "alt" not in since and "noch nicht" not in since and "https://" not in since, since)
check("Changelog: nur bis zur angebotenen Version", "neuester" not in pc_common.changes_since(log, cur_s, newer))
check("Changelog: Unsinn ergibt nichts", pc_common.changes_since("kaputt", cur_s, top) == ""
      and pc_common.changes_since(log, "neu", top) == "" and pc_common.changes_since(None, cur_s, top) == "")
check("Changelog als Text: Überschriften ohne Klammern",
      pc_common.note_lines(since)[0] == (f"{top} – 2099-01-02", True), pc_common.note_lines(since)[:2])
saved_lang = pc_common.lang()
import i18n  # noqa: E402
for code, want in (("de", "DE"), ("it", "EN"), ("en", "EN")):
    i18n.set_lang(code)
    check(f"Was ist neu in Sprache {code}: Changelog {want}",
          pc_common.update_notes({"changes": {"de": "DE", "en": "EN"}, "notes": "R"}) == want)
check("ohne Changelog: Release-Hinweise", pc_common.update_notes({"changes": {}, "notes": "R"}) == "R"
      and pc_common.update_notes({"notes": "R"}) == "R")
i18n.set_lang(saved_lang)

work = tempfile.mkdtemp(prefix="pctools-")
try:
    feed = os.path.join(work, "latest.json")
    with open(feed, "w", encoding="utf-8") as f:
        json.dump(dict(rel, draft=False, prerelease=False), f)
    for name, text in (("CHANGELOG.de.md", log.replace("dazwischen", "dazwischen (de)")), ("CHANGELOG.md", log)):
        with open(os.path.join(work, name), "w", encoding="utf-8") as f:
            f.write(text)
    os.environ["USBFMT_UPDATE_URL"] = pathlib.Path(feed).as_uri()
    os.environ["USBFMT_CHANGELOG_URL"] = pathlib.Path(work).as_uri() + "/{file}"
    pc_common.start_update_check()
    for _ in range(100):
        with pc_common._update_lock:
            if pc_common._update["state"] == "done":
                break
        time.sleep(0.05)
    got = pc_common._update["found"] or {}
    check("Abruf: neue Version gefunden", {k: v for k, v in got.items() if k != "changes"} == found, pc_common._update)
    check("Abruf: Changelogs beider Sprachen seit der installierten Version",
          "dazwischen (de)" in got.get("changes", {}).get("de", "") and "dazwischen" in got.get("changes", {}).get("en", "")
          and "neuester" not in got.get("changes", {}).get("en", "x")
          and "installiert" not in got.get("changes", {}).get("en", "x"), got.get("changes"))
    pc_common._update.update(state=None, found=None)
    os.environ["USBFMT_CHANGELOG_URL"] = pathlib.Path(work).as_uri() + "/fehlt-{file}"
    pc_common.start_update_check()
    for _ in range(100):
        if pc_common._update["state"] == "done":
            break
        time.sleep(0.05)
    got = pc_common._update["found"] or {}
    check("Abruf ohne Changelog: Release-Hinweise bleiben", got.get("changes") == {} and pc_common.update_notes(got)
          == found["notes"], got)
    pc_common._update.update(state=None, found=None)
    os.environ["USBFMT_UPDATE_URL"] = pathlib.Path(os.path.join(work, "fehlt.json")).as_uri()
    pc_common.start_update_check()
    for _ in range(100):
        if pc_common._update["state"] == "done":
            break
        time.sleep(0.05)
    check("Abruf scheitert: still, kein Hinweis", pc_common._update == {"state": "done", "found": None}, pc_common._update)
    os.environ["USBFMT_NO_UPDATE_CHECK"] = "1"
    pc_common._update.update(state=None, found=None)
    pc_common.start_update_check()
    check("abschaltbar (USBFMT_NO_UPDATE_CHECK)", pc_common._update["state"] is None)

    # ---------------------------------------------------------------- "Jetzt aktualisieren" (zsync)
    import zsync_update  # noqa: E402
    i18n.set_lang("en")
    try:
        zsync_update.parse(b"kaputt")
        zmsg = ""
    except zsync_update.ZsyncError as e:
        zmsg = str(e)
    i18n.set_lang(saved_lang)
    check("zsync-Fehler in der Sprache der Oberfläche", zmsg == "zsync: no header", zmsg)

    class FakeWidget:
        """statt der Tk-Fenster: merkt sich configure() und die nächste geplante Abfrage (after)"""
        def __init__(self):
            self.cfg, self.later = {}, []
            self.master = self   # die nächste Abfrage plant das Programm am Hauptfenster

        def configure(self, **kw):
            self.cfg.update(kw)

        def after(self, ms, fn, *a):
            self.later.append((fn, a))

        def winfo_exists(self):
            return True

        def destroy(self):
            pass

    def boom(*a, **k):
        raise RuntimeError("Testfehler")

    saved_update, zsync_update.update = zsync_update.update, boom
    zwin, zbtn, zlbl = FakeWidget(), FakeWidget(), FakeWidget()
    try:
        pc_common._zsync_run(zwin, zbtn, zlbl, ("z", "f", os.path.join(work, "t.AppImage")), {"version": newer},
                             ("t.AppImage", "f"))
        for _ in range(200):   # Abfragen der Warteschlange wie Tk nacheinander ausführen
            if "Testfehler" in str(zlbl.cfg.get("text", "")) or not zwin.later:
                break
            fn, a = zwin.later.pop(0)
            time.sleep(0.02)
            fn(*a)
    finally:
        zsync_update.update = saved_update
    ztext = str(zlbl.cfg.get("text", ""))
    check("zsync: unerwarteter Fehler im Thread wird gemeldet, Knopf wieder frei",
          "Aktualisieren fehlgeschlagen" in ztext and "Unerwarteter Fehler: Testfehler" in ztext
          and zbtn.cfg.get("state") == "normal", (ztext, zbtn.cfg))

    # ---------------------------------------------------------------- Fenster "Was ist neu" (nur mit Bildschirm)
    try:
        import tkinter as tk
        root = tk.Tk()
    except Exception as e:   # kein Bildschirm (CI ohne Xvfb)
        print("        Fenster \"Was ist neu\" übersprungen:", e)
    else:
        pc_common.setup_window(root, "dark")
        win = pc_common.update_dialog(root, found, "PS5-USB-Formatierer")
        root.update()
        texts = []

        def walk(w):
            for ch in w.winfo_children():
                if ch.winfo_class() == "TEntry":
                    texts.append(ch.get())
                    continue
                try:
                    texts.append(str(ch.cget("text")))
                except tk.TclError:
                    if isinstance(ch, tk.Text):
                        texts.append(ch.get("1.0", "end"))
                walk(ch)
        walk(win)
        joined = "\n".join(texts)
        check("Fenster: Version, Hinweise, Knöpfe", newer in joined and "• schneller" in joined
              and "Release-Seite öffnen" in joined and "Schließen" in joined, texts)
        target = pc_common.release_file(found, "PS5-USB-Formatierer")
        check("Fenster: Knopf für die passende Datei", (target is None) or ("Herunterladen (" + target[0] + ")") in joined,
              texts)
        check("Fenster: Prüfsumme der angebotenen Datei", (target is None)
              or hashlib.sha256(target[0].encode()).hexdigest() in texts, texts)
        win.destroy()
        root.destroy()

    # ---------------------------------------------------------------- Auftragsverlauf am PC
    os.environ["APPDATA" if pc_common.IS_WIN else "XDG_CONFIG_HOME"] = os.path.join(work, "cfg")
    pc_common.record_job(["format", "4", "1000"], True, "vorher", None)
    check("ohne enable_history: nichts geschrieben", not os.path.exists(os.path.join(work, "cfg")))
    pc_common.enable_history("VerlaufTest")
    dev = {"disk": 4, "size": 64 * 10 ** 9, "model": "UDisk", "volumes": [{"label": "ALT"}]}
    t0 = time.time() - 3
    pc_common.record_job(["format", "4", str(dev["size"]), "exfat", "NEU", "serial=x"], True, "formatiert", dev, t0)
    pc_common.record_job(["speed", "4", str(dev["size"])], False, "Abgebrochen.", dev, t0, cancelled=True)
    pc_common.record_job(["verify", os.path.join(work, "a.img.zst")], False, "beschädigt", None, t0)
    h = pc_common.history_load()
    check("Verlauf: neueste zuerst", [e["kind"] for e in h] == ["verify", "speed", "format"], h)
    f = h[2] if len(h) == 3 else {}
    check("Formatieren: Dateisystem, neue Bezeichnung, Laufwerk, Dauer",
          (f.get("fs"), f.get("label"), f.get("model"), f.get("size"), f.get("ok"), f.get("secs", 0) >= 3)
          == ("exFAT", "NEU", "UDisk", dev["size"], True, True), f)
    check("abgebrochen / fehlgeschlagen unterschieden",
          len(h) == 3 and h[1]["cancelled"] and not h[0]["cancelled"] and h[0]["file"] == "a.img.zst", h)
    dev2 = dict(dev, serial="S2")
    pc_common.record_job(["label", "4", str(dev["size"]), "ZWEI"], True, "umbenannt", dev2, t0)
    h = pc_common.history_load()
    lj = pc_common.last_job
    check("Zuletzt: über die Seriennummer", (lj(h, "UDisk", dev["size"], "S2") or {}).get("kind") == "label"
          and h[0].get("ident") == "S2", h[:1])
    check("Zuletzt: ohne Seriennummer über Modell und Größe (neuester Laufwerks-Auftrag)",
          (lj(h, "UDisk", dev["size"], "") or {}).get("kind") == "label"
          and (lj(h[1:], "UDisk", dev["size"], "") or {}).get("kind") == "speed", h[:3])
    check("Zuletzt: anderer Stick / Image prüfen zählt nicht", lj(h[:1], "UDisk", dev["size"], "S9") is None
          and lj(h, "SanDisk", dev["size"], "S9") is None and lj(h, "", 0, "") is None)
    txt = pc_common.last_job_text(h[2])
    check("Zuletzt: Text", txt.startswith("Zuletzt: Tempo messen – abgebrochen, "), txt)
    with open(pc_common._history["path"], "a", encoding="utf-8") as fh:
        fh.write("kaputt\n[1]\n")
    for i in range(120):
        pc_common.record_job(["speed", "4", "1"], True, f"lauf {i}", dev)
    h = pc_common.history_load()
    check("höchstens 100 Einträge, kaputte Zeilen fallen weg", len(h) == 100 and h[0]["msg"] == "lauf 119"
          and all(isinstance(e, dict) for e in h), (len(h), h[:1]))
    try:
        import tkinter as tk
        root = tk.Tk()
    except Exception as e:   # kein Bildschirm (CI ohne Xvfb)
        print("        Fenster \"Verlauf\" übersprungen:", e)
    else:
        pc_common.setup_window(root, "light")
        errors = []
        root.report_callback_exception = lambda *a: errors.append(a[1])
        cleared = []
        win = pc_common.history_dialog(root, [("PC", h[:3]), ("PS5", [{"t": int(time.time()) + 5, "kind": "tile",
                                                                       "ok": True, "secs": 4, "msg": "Kachel"}])],
                                       lambda: cleared.append(1) or [("PC", []), ("PS5", [])])
        root.update()
        tree = [w for w in win.winfo_children()[0].winfo_children() if w.winfo_class() == "Treeview"][0]
        first = tree.item(tree.get_children()[0], "values")
        check("Fenster: 4 Zeilen, PS5-Eintrag (neuester) oben", len(tree.get_children()) == 4 and first[1] == "PS5"
              and first[2] == "Kachel neu anmelden", (len(tree.get_children()), first))
        for iid in reversed(tree.get_children()):   # jede Zeile wählen, zuletzt die oberste (PS5, 4 s)
            tree.selection_set(iid)
            root.update()
        texts = [str(w.cget("text")) for w in win.winfo_children()[0].winfo_children() if w.winfo_class() == "TLabel"]
        check("Fenster: Meldung und Dauer des gewählten Eintrags", not errors and "Kachel\nDauer: 4 s" in texts,
              (errors, texts))
        win.destroy()
        root.destroy()
        # Rückfragen: bei Warnungen bzw. default="cancel" ist "Nein/Abbrechen" vorgewählt; Enter löst den Knopf mit dem
        # Fokus aus (früher immer "Ja" - Enter hätte Spiele gelöscht)
        import ui_msgbox
        check("Rückfrage: Vorwahl", (ui_msgbox._second("warning", None), ui_msgbox._second("question", "cancel"),
                                     ui_msgbox._second("question", None), ui_msgbox._second("warning", "ok"))
              == (1, 1, 0, 0))
        root = tk.Tk()
        pc_common.setup_window(root, "light")
        root.geometry("400x300+50+50")
        root.update()

        def press(tab=False):
            dlg = [w for w in root.winfo_children() if isinstance(w, tk.Toplevel)][0]
            btn = dlg.focus_lastfor()   # Fokus innerhalb des Dialogs (auch ohne Fokus des Betriebssystems)
            if tab:   # Fokus auf den anderen Knopf, dann Enter
                btn = [w for w in btn.master.winfo_children() if w is not btn][0]
            btn.focus_force()   # Tk schickt Tastendrücke an den Fokus - ohne ihn käme Enter nirgends an
            btn.event_generate("<Return>", when="tail")
        answers = []
        for kw, tab in (({"icon": "warning"}, False), ({}, False), ({"icon": "warning"}, True)):
            root.after(400, press, tab)
            answers.append(ui_msgbox.askokcancel("T", "Text", parent=root, **kw))
        check("Rückfrage: Enter = vorgewählt bzw. Knopf mit Fokus", answers == [False, True, True], answers)
        root.destroy()
    pc_common.history_clear()
    check("Verlauf geleert", pc_common.history_load() == [])
    pc_common._history["path"] = None

    # ---------------------------------------------------------------- Image prüfen ohne Administratorrechte
    raw, img = os.path.join(work, "stick.img"), os.path.join(work, "stick.img.zst")
    size = 96 * 1024 * 1024
    with open(raw, "wb") as f:
        f.truncate(size)

    def helper(*args):
        r = subprocess.run([HELPER, "--lang", "de", "--image", raw, *args], capture_output=True, text=True,
                           encoding="utf-8", errors="replace")
        return [line for line in r.stdout.splitlines() if line.startswith("R\t")][-1:]

    check("Testabbild formatiert", helper("format", "9", str(size), "exfat", "PRUEFEN")[0].startswith("R\t1"))
    check("Testabbild gesichert", helper("backup", "9", str(size), img)[0].startswith("R\t1") and os.path.isfile(img))
    pc_common.find_helper = lambda: HELPER

    def verify(path):
        job = pc_common.PlainJob(["verify", path])
        steps = []
        res = job.follow(lambda pct, step: steps.append((pct, step)))
        return res, steps, job

    (ok, msg, info), steps, job = verify(img)
    sha = hashlib.sha256(open(img, "rb").read()).hexdigest()
    check("heile Datei: in Ordnung", ok and info.get("checked") is True and info.get("side") == "ok"
          and info.get("sha256") == sha, (ok, msg, info))
    check("Meldung nennt die Prüfsumme", "Prüfsumme" in msg and ".sha256" in msg, msg)
    check("Fortschritt gemeldet", any(s == "Image prüfen" for _p, s in steps), steps[:3])
    check("Arbeitsordner aufgeräumt", not os.path.exists(job.tmpdir))

    bad = os.path.join(work, "kaputt.img.zst")
    data = bytearray(open(img, "rb").read())
    mid = len(data) // 2
    data[mid:mid + 4] = b"\xff\x00\xff\x00"
    open(bad, "wb").write(data)
    (ok, msg, info), _s, _j = verify(bad)
    check("beschädigte Datei erkannt", not ok and "fehlerhaft" in msg, msg)

    cut = os.path.join(work, "halb.img.zst")
    open(cut, "wb").write(open(img, "rb").read()[: os.path.getsize(img) // 2])
    (ok, msg, info), _s, _j = verify(cut)
    check("abgeschnittene Datei erkannt", not ok and "unvollständig" in msg, msg)

    other = os.path.join(work, "anders.img.zst")
    shutil.copy(img, other)
    with open(other + ".sha256", "w") as f:
        f.write("0" * 64 + "  anders.img.zst\n")
    (ok, msg, info), _s, _j = verify(other)
    check("falsche .sha256 erkannt", not ok and info.get("side") == "bad", (ok, msg, info))
    with open(other + ".sha256", "w", encoding="utf-8") as f:   # anderes Werkzeug (BSD/certutil-Stil): nicht "beschädigt"
        f.write("SHA256 (anders.img.zst) = " + "a" * 64 + "\n")
    (ok, msg, info), _s, _j = verify(other)
    check(".sha256 in fremdem Format: nicht als beschädigt gemeldet", ok and info.get("side") == "none", (ok, msg, info))
    with open(other + ".sha256", "w", encoding="utf-8-sig") as f:   # mit BOM (z. B. PowerShell) - wird gelesen
        f.write("0" * 64 + "  anders.img.zst\n")
    (ok, msg, info), _s, _j = verify(other)
    check(".sha256 mit BOM gelesen", not ok and info.get("side") == "bad", (ok, msg, info))
    os.remove(other + ".sha256")
    (ok, msg, info), _s, _j = verify(other)
    check("ohne .sha256: in Ordnung", ok and info.get("side") == "none", (ok, msg, info))

    (ok, msg, info), _s, _j = verify(os.path.join(work, "fehlt.img.zst"))
    check("fehlende Datei: Fehler statt Absturz", not ok and msg, msg)

    # ---------------------------------------------------------------- Helfer meldet nichts mehr (pkexec-Weg, ohne root)
    import pc_linux  # noqa: E402

    def stalled_job(obey):
        """LinuxJob ohne pkexec: statt des Helfers ein Python-Prozess, der nie etwas meldet und auf die Abbruch-Datei
        wartet; obey: endet dann, sonst läuft er weiter (wie ein Helfer, der in einem Gerätezugriff hängt)"""
        job = object.__new__(pc_linux.LinuxJob)
        job.tmpdir = tempfile.mkdtemp(prefix="haengt-", dir=work)
        job.out, job.cancel_file = os.path.join(job.tmpdir, "auftrag.txt"), os.path.join(job.tmpdir, "abbruch")
        job.cancellable, job.disk, job.STALL_S, job.STOP_WAIT_S = False, "sdz", 0.5, 3
        code = ("import os, sys, time\n"
                "while not os.path.exists(sys.argv[1]): time.sleep(0.05)\n"
                "time.sleep(0 if sys.argv[2] == 'ja' else 120)\n")
        job.proc = subprocess.Popen([sys.executable, "-c", code, job.cancel_file, "ja" if obey else "nein"])
        return job

    def refused(args):
        try:
            pc_common.check_lingering(args)
            return False
        except RuntimeError:
            return True

    steps = []
    job = stalled_job(True)
    ok, msg, info = job.follow(lambda pct, step: steps.append(step))
    check("hängender Helfer endet nach dem Abbruch: Meldung, Arbeitsordner weg, nichts gesperrt",
          not ok and "30 Minuten" in msg and "Hintergrund" not in msg and not os.path.exists(job.tmpdir)
          and any("reagiert nicht" in s for s in steps) and not refused(["format", "sdz", "1"]), (msg, steps))
    job = stalled_job(False)
    ok, msg, info = job.follow(lambda pct, step: None)
    check("hängender Helfer endet nicht: Meldung, Abbruch-Datei bleibt, nur dieser Datenträger gesperrt",
          not ok and "Hintergrund" in msg and os.path.exists(job.cancel_file) and refused(["format", "sdz", "1"])
          and not refused(["speed", "sdy", "1"]), (msg, os.path.isdir(job.tmpdir) and os.listdir(job.tmpdir)))
    saved_pk, saved_fh = pc_linux.pkexec_path, pc_common.find_helper
    pc_linux.pkexec_path = pc_common.find_helper = lambda: None   # fehlte die Sperre: nie eine echte Rechteabfrage
    blocked = []
    try:
        for start in ([lambda: pc_linux.LinuxJob(["layout", "sdz", "1"], helper="-", digest="-")]
                      + ([lambda: pc_common._WinJob(["layout", "sdz", "1"])] if pc_common.IS_WIN else [])):
            try:
                start()
                blocked.append("gestartet")
            except RuntimeError as e:
                blocked.append("früherer Auftrag" in str(e))
            except Exception as e:   # z. B. os.geteuid unter Windows: die Sperre hat nicht gegriffen
                blocked.append(repr(e))
    finally:
        pc_linux.pkexec_path, pc_common.find_helper = saved_pk, saved_fh
    check("neuer Auftrag auf diesem Datenträger wird abgelehnt (pkexec- und UAC-Weg)", all(b is True for b in blocked),
          blocked)
    job.proc.kill()
    for _ in range(100):
        if not os.path.exists(job.tmpdir):
            break
        time.sleep(0.1)
    check("nach seinem Ende: aufgeräumt und wieder frei", not os.path.exists(job.tmpdir)
          and not refused(["format", "sdz", "1"]))
finally:
    shutil.rmtree(work, ignore_errors=True)

# Ende des Helfers ohne Ergebnis: verständlicher Text statt einer nackten Zahl
_job = pc_linux.LinuxJob.__new__(pc_linux.LinuxJob)
check("Helfer-Ende 98 (Linux): kein Ordner zum Ausführen", "noexec" in _job._exit_text(98) and "98" not in _job._exit_text(98), _job._exit_text(98))
check("Helfer-Ende 10005 (Windows): Windows-Fehler 5", pc_common._helper_exit_text(10005).rstrip(".)").endswith(" 5"), pc_common._helper_exit_text(10005))
check("Helfer-Ende 3 (Windows): unerwartet, mit Code", "3" in pc_common._helper_exit_text(3))
check("Helfer-Ende 0xC0000005 (Absturz): als Code gezeigt", str(0xC0000005) in pc_common._helper_exit_text(0xC0000005))

print(f"{fails} fehlgeschlagen" if fails else "PC-Werkzeuge: alle Prüfungen bestanden")
sys.exit(1 if fails else 0)
