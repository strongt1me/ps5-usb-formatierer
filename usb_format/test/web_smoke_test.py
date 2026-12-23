#!/usr/bin/env python3
"""Weboberfläche im echten Browser (Playwright/Chromium) gegen den Host-Server: alle Reiter und die wichtigsten Dialoge werden
durchgeklickt; jeder JavaScript-Fehler (pageerror, console.error) lässt den Test scheitern.
Geprüft: Spiele (Suche, Sortierung, Duplikate mit älterer Version), Kopierdialog (Platz/FAT32-Hinweis, "Danach frei"), Spiele prüfen
(Prüfsumme), PKG (Version/Firmware-Hinweise), Werkzeuge, Formatieren, Spielstände, schmale Anzeige ohne Seitwärtsrollen.
Aufruf: python3 test/web_smoke_test.py <server-programm>     (Port 18124; pip install playwright && playwright install chromium)"""
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import urllib.request

try:
    from playwright.sync_api import sync_playwright
except ImportError:
    print("ÜBERSPRUNGEN (playwright nicht installiert)")
    sys.exit(0)

HERE = os.path.dirname(os.path.abspath(__file__))
SERVER = os.path.abspath(sys.argv[1])
PORT = 18124
URL = "http://127.0.0.1:%d" % PORT
PS5_UA = ("Mozilla/5.0 (PlayStation; PlayStation 5/12.00) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/17.0 "
          "Safari/605.1.15")   # Kennung des PS5-Browsers (FW 12.00): die Seite schaltet damit auf die Fernseh-Bedienung
W = tempfile.mkdtemp(prefix="websmoke-")
fails = []
errors = []


def ok(t):
    print("OK      " + t)


def bad(t, why=""):
    fails.append(t)
    print("FEHLER  " + t + (" - " + str(why) if why else ""))


def check(cond, good, why_bad="", fail=None):
    """cond wahr: OK-Zeile, sonst Fehler (ok() liefert None - darum kein 'and ... or ...')"""
    if cond:
        ok(good)
    else:
        bad(fail or good, why_bad)


# ---------------------------------------------------------------- Testdaten
os.makedirs(W + "/mnt/usb0/homebrew", exist_ok=True)
os.makedirs(W + "/mnt/usb1", exist_ok=True)
H = W + "/mnt/usb0/homebrew"


def game(path, tid, name, version=None, complete=True):
    os.makedirs(path + "/sce_sys", exist_ok=True)
    if complete:   # Pflichtdateien; ohne sie gilt ein Ordner-Spiel als unvollständig
        open(path + "/eboot.bin", "wb").write(b"ELF")
        open(path + "/sce_sys/icon0.png", "wb").write(b"PNG")
    j = {"titleId": tid, "localizedParameters": {"defaultLanguage": "en-US", "en-US": {"titleName": name}}}
    if version:
        j["contentVersion"] = version
    open(path + "/sce_sys/param.json", "w").write(json.dumps(j))
    open(path + "/data.bin", "wb").write(os.urandom(50000))


game(H + "/Neu", "PPSA00001", "Alpha Spiel", "01.005.000")
game(H + "/Alt", "PPSA00001", "Alpha Spiel", "01.003.000", complete=False)   # Duplikat mit älterer Version, ohne eboot.bin
game(H + "/Beta", "PPSA00002", "Beta Spiel", "01.000.000")
game(H + "/Gross", "PPSA00003", "Grosses Spiel", "01.000.000")
with open(H + "/Gross/riesig.bin", "wb") as f:
    f.truncate(5 << 30)                                           # 5 GB (dünn besetzt): für FAT32 zu groß
open(H + "/gut.ffpfs", "wb").write(os.urandom(2000000))
import hashlib  # noqa: E402
open(H + "/ohne.ffpfs", "wb").write(os.urandom(1000000))
open(H + "/weg.ffpfs.sha256", "w").write("verwaist\n")      # Prüfsumme ohne Abbild
os.makedirs(H + "/LeerOrdner/unter", exist_ok=True)            # leerer Spielordner
os.makedirs(W + "/mnt/usb1/.usbfmt-move/deadbeef", exist_ok=True)
open(W + "/mnt/usb1/.usbfmt-move/deadbeef/teil.bin", "wb").write(os.urandom(200000))   # liegengebliebene Teilkopie
open(H + "/gut.ffpfs.sha256", "w").write(hashlib.sha256(open(H + "/gut.ffpfs", "rb").read()).hexdigest() + "\n")


def cnt(entry_id, payload, ctype):
    h = bytearray(0x400)
    h[0:4] = b"\x7fCNT"
    struct.pack_into(">I", h, 0x10, 1)
    struct.pack_into(">I", h, 0x18, 0x100)
    struct.pack_into(">I", h, 0x70, 0x10)
    struct.pack_into(">I", h, 0x74, ctype)
    struct.pack_into(">6I", h, 0x100, entry_id, 0, 0, 0, 0x400, len(payload))
    return bytes(h) + payload


def ps5pkg(name, j):
    meta = cnt(0x2000, ("﻿" + json.dumps(j)).encode(), 0x20)
    fih = bytearray(0x1000)
    fih[0:4] = b"\x7fFIH"
    struct.pack_into("<Q", fih, 0x58, 0x1000)
    open(W + "/mnt/usb0/" + name, "wb").write(bytes(fih) + meta)


loc = {"defaultLanguage": "en-US", "en-US": {"titleName": "Alpha Spiel"}}
ps5pkg("neuer.pkg", {"titleId": "PPSA00001", "contentVersion": "01.010.000", "requiredSystemSoftwareVersion": "0x0900000000000000", "localizedParameters": loc})
ps5pkg("aelter.pkg", {"titleId": "PPSA00001", "contentVersion": "01.001.000", "targetContentVersion": "01.000.000", "requiredSystemSoftwareVersion": "0x0800000000000000", "localizedParameters": loc})
subprocess.run([sys.executable, HERE + "/saves_fixture.py", W], stdout=subprocess.DEVNULL, check=True)
for n in ("a", "b"):
    with open("%s/%s.img" % (W, n), "wb") as f:
        f.truncate(64 << 20)

env = dict(os.environ, USBFMT_IMAGES="%s/a.img:%s/b.img" % (W, W), USBFMT_MOUNTED="@%s/mounted" % W, USBFMT_MOUNTROOT=W + "/mnt",
           USBFMT_DATA=W + "/cfg", USBFMT_FW="8.20", USBFMT_TARGET_FAT32="1", USBFMT_SAVES=W + "/home",
           USBFMT_SYSDATA=W + "/sys", USBFMT_SAVEMNT_STORE=W + "/store", USBFMT_ACCOUNTS="Alex=1122334455667788;Sam=aabbccdd00112233",
           USBFMT_INTERNAL=W + "/data/homebrew", USBFMT_INTERNAL_BASE=W + "/data")
os.makedirs(W + "/data/homebrew", exist_ok=True)


def mounted(v):
    """welche Laufwerke die PS5 eingebunden hat (je Abbild 1 oder 0) - auch im laufenden Test"""
    with open(W + "/mounted.neu", "w") as fh:
        fh.write(v)
    os.replace(W + "/mounted.neu", W + "/mounted")


mounted("1,1")
srv = subprocess.Popen([SERVER], env=env, stdout=open(W + "/log", "w"), stderr=subprocess.STDOUT)
try:
    for _ in range(60):
        try:
            urllib.request.urlopen(URL + "/api/info", timeout=1).read()
            break
        except OSError:
            time.sleep(0.2)
    for _ in range(60):
        lib = json.load(urllib.request.urlopen(URL + "/api/library?refresh=1"))
        if not lib["scanning"]:
            break
        time.sleep(0.2)

    with sync_playwright() as pw:
        browser = pw.chromium.launch()
        ctx = browser.new_context(locale="de-DE", viewport={"width": 1100, "height": 1000})
        page = ctx.new_page()
        page.on("pageerror", lambda e: errors.append("pageerror: %s" % e))
        # abgewiesene Abfrage bei GitHub (Update-Hinweis, Abruf-Limit): meldet der Browser selbst, die Seite fängt sie ab - kein Fehler der Seite
        page.on("console", lambda m: errors.append("console.error: %s (%s)" % (m.text, m.location.get("url", "")))
                if m.type == "error" and "api.github.com" not in m.location.get("url", "") else None)
        page.on("response", lambda r: print("HTTP %d %s" % (r.status, r.url)) if r.status >= 400 else None)
        page.goto(URL)
        page.wait_for_selector("#devs .dev", timeout=15000)
        ok("Seite lädt, Laufwerke erscheinen")

        def dev(name):
            page.locator("#devs .dev", has_text=name).first.click()
            page.wait_for_timeout(700)

        def tab(name):
            page.click('[data-tab="%s"]' % name)
            page.wait_for_timeout(500)

        def dlg_text():
            page.wait_for_selector("#dlg[open], #dlg:not([hidden])", timeout=5000)
            return page.inner_text("#dlg")

        def close_result():
            """Ergebnisfenster eines Auftrags abwarten und mit OK schließen (kommt erst, wenn der Auftrag fertig ist)"""
            try:
                page.wait_for_selector("#dlg:not([hidden])", timeout=12000)
            except Exception:
                return
            page.locator("#dlg button:visible").last.click()
            page.wait_for_timeout(400)

        def dlg_click(label):
            page.locator("#dlg button", has_text=label).first.click()
            page.wait_for_timeout(400)

        dev("usb0")
        page.wait_for_selector("#content .game", timeout=10000)
        names = page.locator("#content .game").all_inner_texts()
        if len(names) >= 5:
            ok("Spiele-Reiter: %d Einträge" % len(names))
        else:
            bad("Spiele-Reiter", names)

        # Suche
        page.fill('#content input[type=search]', "Beta")
        page.wait_for_timeout(300)
        n = page.locator("#content .game").count()
        check(n == 1, "Suche „Beta“: ein Treffer", n, "Suche")
        page.fill('#content input[type=search]', "zzzzgibtsnicht")
        page.wait_for_timeout(300)
        check("Keine Treffer" in page.inner_text("#content"), "Suche ohne Treffer: Hinweis", "", "Keine Treffer")
        page.fill('#content input[type=search]', "")
        page.wait_for_timeout(300)

        # Sortierung
        page.select_option('#content select', "id")
        page.wait_for_timeout(300)
        first = page.locator("#content .game").first.inner_text()
        ok("Sortierung nach Titel-ID wählbar (%s …)" % first.split("\n")[0])

        # Duplikat mit älterer Version
        txt = page.inner_text("#content")
        check("ältere Version 01.003.000" in txt and "neueste Version 01.005.000" in txt, "Duplikate: ältere Version gekennzeichnet", txt[-400:], "Duplikate")
        check(page.locator("#content .game .chip.fake", has_text="unvollständig").count() == 1, "unvollständiges Spiel (ohne eboot.bin) gekennzeichnet, nur dieses",
              page.locator("#content .game .chip.fake").count())
        page.locator("#content button:has-text('Inhalt vergleichen')").first.click()
        t = ""
        for _ in range(60):   # Ergebnis als Fenster oder als Meldung über der Liste
            t = page.inner_text("body")
            if "Inhalt verschieden" in t:
                break
            page.wait_for_timeout(250)
        check("Inhalt verschieden" in t, "Duplikate: Inhalt vergleichen meldet den Unterschied", page.inner_text("#msg")[:200])
        if page.locator("#dlg:not([hidden])").count():
            close_result()

        # Kopierdialog mit FAT32-Hinweis
        page.click("#content button.tool:has-text('Spiele kopieren')")
        page.wait_for_timeout(300)
        page.locator("#content label.game.pick", has_text="Grosses Spiel").click()
        page.click("#content .pickbar button.solid")
        t = dlg_text()
        for _ in range(30):
            t = page.inner_text("#dlg")
            if "FAT32" in t:
                break
            page.wait_for_timeout(200)
        check("FAT32" in t and "riesig.bin" in t, "Kopierdialog: FAT32-Hinweis nennt die Datei über 4 GB", t, "FAT32-Hinweis")
        dlg_click("Abbrechen")
        page.locator("#content label.game.pick", has_text="Grosses Spiel").click()   # abwählen
        page.locator("#content label.game.pick", has_text="Beta").click()
        page.click("#content .pickbar button.solid")
        for _ in range(30):
            t = page.inner_text("#dlg")
            if "Danach frei" in t:
                break
            page.wait_for_timeout(200)
        check("Danach frei auf dem Ziel" in t, "Kopierdialog: „Danach frei“ wird angezeigt", t, "Danach frei")
        dlg_click("Abbrechen")
        page.click("#content .pickbar button:has-text('Abbrechen')")
        page.wait_for_timeout(300)

        # Spiele prüfen
        page.click("#content button.tool:has-text('Spiele prüfen')")
        page.wait_for_timeout(300)
        page.locator("#content label.game.pick", has_text="gut").click()
        page.click("#content .pickbar button.solid")
        dlg_text()
        dlg_click("Prüfen")
        for _ in range(60):
            if "stimmt" in page.inner_text("body"):
                break
            page.wait_for_timeout(250)
        check("stimmt" in page.inner_text("body"), "Spiele prüfen: Prüfsumme stimmt", page.inner_text("body")[-300:], "Spiele prüfen")
        for _ in range(5):   # Ergebnisfenster schließen
            if page.locator("#dlg.overlay:not([hidden])").count() and page.locator("#dlg button").count():
                page.locator("#dlg button").last.click()
                page.wait_for_timeout(400)

        # Spiel-Einzelheiten (Klick auf die Zeile)
        page.locator("#content .game", has_text="Beta").first.click()
        t = dlg_text()
        check("PPSA00002" in t and "Version" in t and "01.000.000" in t and "Größte Einträge" in t, "Klick auf ein Spiel: Einzelheiten mit Titel-ID, Version und Einträgen", t[:200])
        dlg_click("Schließen")

        # Controller: beim Neuaufbau der Liste (Größen laden, Spielesuche) bleibt der Fokus auf der Spielzeile - auch, wenn das
        # während des Einzelheiten-Dialogs geschieht
        page.locator("#content .game.info", has_text="Beta").first.focus()
        key = page.evaluate("() => document.activeElement.dataset.key || ''")
        page.evaluate("renderContent()")
        check(key and page.evaluate("k => document.activeElement.dataset.key === k && document.getElementById('content').contains(document.activeElement)", key),
              "Neuaufbau der Liste: Fokus bleibt auf der Spielzeile", key)
        page.keyboard.press("Enter")
        dlg_text()
        page.evaluate("renderContent()")
        dlg_click("Schließen")
        check(page.evaluate("k => document.activeElement.dataset.key === k", key), "Dialog zu: Fokus zurück auf der neu aufgebauten Spielzeile",
              page.evaluate("() => document.activeElement.outerHTML.slice(0, 80)"))

        # ältere Version vorwählen - bei aktiver Suche wird sie zurückgesetzt, damit die Auswahl zu sehen ist
        page.fill('#content input[type=search]', "Beta")
        page.wait_for_timeout(300)
        page.locator("#content button:has-text('Ältere Version auswählen')").first.click()
        page.wait_for_timeout(400)
        check("1 ausgewählt" in page.inner_text("#content") and page.input_value('#content input[type=search]') == ""
              and page.locator("#content label.game.pick input:checked").count() == 1,
              "Duplikate: ältere Version ist vorgewählt und zu sehen (Löschen-Auswahl, Suche zurückgesetzt)", page.inner_text("#content")[:200])
        page.click("#content .pickbar button:has-text('Abbrechen')")
        page.wait_for_timeout(300)

        # Prüfsumme anlegen
        page.click("#content button.tool:has-text('Prüfsumme erstellen')")
        page.wait_for_timeout(300)
        page.locator("#content label.game.pick", has_text="ohne").click()
        page.click("#content .pickbar button.solid")
        dlg_text()
        dlg_click("Anlegen")
        for _ in range(60):
            if os.path.exists(H + "/ohne.ffpfs.sha256"):
                break
            page.wait_for_timeout(250)
        page.wait_for_timeout(500)
        check(os.path.exists(H + "/ohne.ffpfs.sha256") and hashlib.sha256(open(H + "/ohne.ffpfs", "rb").read()).hexdigest() in open(H + "/ohne.ffpfs.sha256").read(),
              "Prüfsumme erstellen: .sha256 neben dem Abbild, Summe stimmt")
        close_result()

        # Prüfsumme für ein Ordner-Spiel (Liste neben dem Ordner)
        page.click("#content button.tool:has-text('Prüfsumme erstellen')")
        page.wait_for_timeout(300)
        page.locator("#content label.game.pick", has_text="Beta").click()
        page.click("#content .pickbar button.solid")
        dlg_text()
        dlg_click("Anlegen")
        for _ in range(60):
            if os.path.exists(H + "/Beta.manifest.sha256"):
                break
            page.wait_for_timeout(250)
        check(os.path.exists(H + "/Beta.manifest.sha256") and "data.bin" in open(H + "/Beta.manifest.sha256").read(), "Ordner-Spiel: Prüfsummenliste neben dem Ordner angelegt")
        close_result()

        # Aufräumen: verwaiste Prüfsumme und leerer Ordner werden angeboten, gelöscht wird nur, was angehakt ist
        page.click("#content button.tool:has-text('Aufräumen')")
        t = dlg_text()
        check("weg.ffpfs.sha256" in t and "LeerOrdner" in t and "Beta.manifest.sha256" not in t, "Aufräumen: Verwaistes aufgelistet, Zugehöriges nicht", t[:300])
        page.locator("#dlg label.chk", has_text="weg.ffpfs.sha256").locator("input").check()
        dlg_click("Ausgewählte löschen")
        for _ in range(60):
            if not os.path.exists(H + "/weg.ffpfs.sha256"):
                break
            page.wait_for_timeout(250)
        check(not os.path.exists(H + "/weg.ffpfs.sha256") and os.path.isdir(H + "/LeerOrdner"), "Aufräumen: nur das Angehakte gelöscht")
        close_result()

        # Teilkopie anzeigen und verwerfen (liegt auf da1)
        dev("usb1")
        txt = page.inner_text("#content")
        check("Teilkopie eines abgebrochenen Kopierens" in txt, "Teilkopie wird auf dem Laufwerk gemeldet", txt[:200])
        page.locator("#content button:has-text('Teilkopie verwerfen')").first.click()
        dlg_text()
        dlg_click("Verwerfen")
        for _ in range(60):
            if not os.path.exists(W + "/mnt/usb1/.usbfmt-move"):
                break
            page.wait_for_timeout(250)
        check(not os.path.exists(W + "/mnt/usb1/.usbfmt-move"), "Teilkopie verwerfen: Zwischenordner ist weg")
        close_result()
        dev("usb0")

        # Warteschlange: zwei Kopieraufträge einstellen, dann nacheinander abarbeiten lassen
        for nm in ("Beta", "ohne"):
            page.click("#content button.tool:has-text('Spiele kopieren')")
            page.wait_for_timeout(300)
            page.locator("#content label.game.pick", has_text=nm).click()
            page.click("#content .pickbar button.solid")
            dlg_text()
            for _ in range(30):
                if page.locator("#dlg .note").count() and "Danach frei" in page.inner_text("#dlg"):
                    break
                page.wait_for_timeout(200)
            dlg_click("In die Warteschlange")
            page.wait_for_timeout(400)
        check("2 Aufträge" in page.inner_text("#queue") or "2 jobs" in page.inner_text("#queue"), "Warteschlange: zwei Aufträge eingestellt", page.inner_text("#queue"))
        page.reload()   # die eingestellten Aufträge überstehen ein Neuladen der Seite
        page.wait_for_selector("#queue:not([hidden])", timeout=15000)
        check("2 Aufträge" in page.inner_text("#queue") or "2 jobs" in page.inner_text("#queue"), "Warteschlange: nach dem Neuladen noch da", page.inner_text("#queue"))
        dev("usb0")
        page.locator("#queue button", has_text="Warteschlange starten").click()
        for _ in range(120):
            if page.locator("#dlg:not([hidden])").count() and "Warteschlange abgearbeitet" in page.inner_text("#dlg"):
                break
            page.wait_for_timeout(500)
        t = page.inner_text("#dlg") if page.locator("#dlg:not([hidden])").count() else ""
        check("Warteschlange abgearbeitet" in t, "Warteschlange: beide Aufträge nacheinander abgearbeitet, ein Bericht am Ende", t[:200])
        check(os.path.isdir(W + "/mnt/usb1/homebrew/Beta") and os.path.exists(W + "/mnt/usb1/homebrew/ohne.ffpfs"), "Warteschlange: Spiele liegen am Ziel (da1)")
        close_result()
        check(page.locator("#queue:not([hidden])").count() == 0, "Warteschlange danach leer und ausgeblendet")

        # Ziel-Auswahl: zu kleine Ziele und FAT32 werden benannt, vorgewählt wird das erste, auf das es passt
        r = page.evaluate("""() => { const sel = document.createElement("select");
          fillTargets(sel, [{ name: "x1", model: "A", format: "exFAT", mounts: [{ total: 100, free: 10 }] },
                            { name: "x2", model: "B", format: "FAT32", mounts: [{ total: 1000, free: 900 }] }], 50);
          return [sel.selectedIndex, Array.from(sel.options).map(o => o.text)]; }""")
        check(r[0] == 1 and "4 GB" in r[1][1] and "4 GB" not in r[1][0] and r[1][0] != r[1][1].split(" · FAT32")[0],
              "Ziel-Auswahl: zu kleines Ziel gekennzeichnet, FAT32 benannt, passendes vorgewählt", r)

        # Ziel-Auswahl mit gemessenem Lesetempo
        r = page.evaluate("""() => { jobHistory.unshift({ kind: "speed", ok: true, mbps: 25, model: "A", size: 5 });
          const sel = document.createElement("select");
          fillTargets(sel, [{ name: "x1", model: "A", size: 5, format: "exFAT", mounts: [{ total: 100, free: 90 }] }], 0);
          jobHistory.shift();
          return sel.options[0].text; }""")
        check("25 MB/s" in r and "langsam" in r, "Ziel-Auswahl: zuletzt gemessenes Lesetempo, langsam gekennzeichnet", r)
        # Verlauf als CSV
        r = page.evaluate("""() => historyCsv([{ t: 0, kind: "speed", ok: true, device: "da0", model: "M;1", mbps: 88, msg: 'a "b"' }])""")
        check(r.startswith("\ufefftime;kind;result") and '"M;1"' in r and '"a ""b"""' in r and ";88;" in r, "Verlauf als CSV: Kopf, Trennzeichen und Anführungszeichen richtig", r[:200])
        page.click("#history")
        t = dlg_text()
        with page.expect_download() as dl:
            dlg_click("Als Datei speichern")
        check(dl.value.suggested_filename.endswith(".csv"), "Verlauf: Knopf speichert eine CSV-Datei", dl.value.suggested_filename)
        dlg_click("Schließen")

        # Diagnose-Bericht (Fußzeile)
        page.click("#diag")
        t = dlg_text()
        val = page.locator("#dlg textarea").input_value()
        check("PS5-USB-Formatierer" in val and "Drives:" in val and "usb0" in val and "Last jobs:" in val and "Browser:" in val and "serial" not in val.lower(),
              "Diagnose-Bericht: Version, Laufwerke, Aufträge, Browser (ohne Seriennummern)", val[:200])
        dlg_click("Schließen")

        # PKG-Hinweise
        tab("pkg")
        hints = " | ".join(page.locator(".pkghint").all_inner_texts())
        check("braucht Firmware 9.00, die PS5 hat 8.20" in hints and "neuer als die installierte Version" in hints and "älter als die installierte Version" in hints,
              "PKG-Reiter: Firmware- und Versionshinweise", hints, "PKG-Hinweise")

        # Werkzeuge, Formatieren, Spielstände
        tab("tools")
        check(page.is_visible("#tp-tools"), "Werkzeuge-Reiter öffnet", "", "Werkzeuge")
        if page.locator('[data-tab="format"]').is_visible():
            tab("format")
            check(page.is_visible("#tp-format"), "Formatieren-Reiter öffnet", "", "Formatieren")
        page.locator("#devs .dev", has_text="intern").first.click()
        page.wait_for_timeout(700)
        if page.locator('[data-tab="saves"]').is_visible():
            tab("saves")
            page.wait_for_timeout(1500)
            check(page.locator("#savespane .game, #savespane label").count() > 0, "Spielstände-Reiter zeigt Einträge", page.inner_text("#savespane")[:200], "Spielstände leer")

            # wie im Cooling Center: Sichern (roh) → Prüfen → Zurückspielen, Als ZIP → Einspielen für einen gewählten Benutzer
            def job_result(title, sec=40):
                t = ""
                for _ in range(sec * 4):
                    if page.locator("#dlg:not([hidden])").count():
                        t = page.inner_text("#dlg")
                        if title in t:
                            break
                    page.wait_for_timeout(250)
                close_result()
                return t

            page.locator("#saveslist label", has_text="Zweites Spiel").first.click()
            page.wait_for_timeout(200)
            page.click("#bsavedown")
            t = dlg_text()
            check("verschlüsselt" in t and "Spielstaende" in t, "Sichern: Dialog wie im Cooling Center (verschlüsselt, Ordner Spielstaende)", t[:300])
            dlg_click("Sichern")
            t = job_result("Spielstände gesichert")
            check("zurückgelesen und geprüft" in t, "Sichern: rohe Sicherung geschrieben und geprüft", t[:300], "rohes Sichern")
            raw = [d for d in os.listdir(W + "/mnt/usb0/PS5-Sicherung/Spielstaende")] if os.path.isdir(W + "/mnt/usb0/PS5-Sicherung/Spielstaende") else []
            check(len(raw) == 1 and os.path.isfile(W + "/mnt/usb0/PS5-Sicherung/Spielstaende/%s/manifest.json" % (raw or ["-"])[0]),
                  "Sichern: Ordner mit manifest.json auf dem Laufwerk (zuerst ein Laufwerk, nicht intern)", raw)
            page.wait_for_timeout(1500)
            check("gesichert am" in page.inner_text("#saveslist"), "Liste: Spielstand zeigt „gesichert am“ (rohe Sicherung zählt)", page.inner_text("#saveslist")[:300])

            page.click("#bsaverestore")
            t = dlg_text()
            check("Sicherungen" in t and "Zweites Spiel" in t, "Wiederherstellen: Abschnitt „Sicherungen“ mit dem Spiel", t[:400])
            page.locator("#dlg button", has_text="Prüfen").first.click()
            t = job_result("Sicherung geprüft")
            check("Prüfsummen überein" in t, "Prüfen: alle Dateien stimmen", t[:300], "Prüfen")

            page.click("#bsaverestore")
            dlg_text()
            page.locator("#dextra .chev").first.click()
            page.locator("#dextra label.chk", has_text="Zweites Spiel").nth(1).click()
            check(page.is_enabled("#dyes"), "Wiederherstellen: Titel einer Sicherung wählbar", "")
            dlg_click("Wiederherstellen")
            t = job_result("Spielstände zurückgespielt")
            check("Zurückgespielt: 1 Titel" in t and "vor-Zurueckspielen" in t, "Zurückspielen: ein Titel, Stand davor aufgehoben", t[:300], "Zurückspielen")

            page.wait_for_timeout(1000)
            if not page.locator("#saveslist input:checked").count():
                page.locator("#saveslist label", has_text="Zweites Spiel").first.click()
            page.click("#bsavezip")
            dlg_text()
            page.select_option("#dextra select", index=1)   # erster Ort auf der Konsole (nicht der Browser)
            dlg_click("Auslesen")
            t = job_result("ZIP-Dateien geschrieben")
            check("eine je Spielstand" in t, "Als ZIP: eine ZIP-Datei je Spielstand", t[:300], "Als ZIP")

            page.click("#bsaverestore")
            t = dlg_text()
            check("ZIP-Dateien" in t and "Als ZIP ausgelesen" in t and "Stand vor dem Zurückspielen" in t,
                  "Wiederherstellen: ZIP-Dateien und der Stand vor dem Zurückspielen erscheinen", t[:500])
            page.locator("#dextra label.chk:visible", has_text="Zweites Spiel").last.click()
            page.wait_for_timeout(200)
            check(not page.is_enabled("#dyes") and "keinem Benutzer" in page.inner_text("#dlg"),
                  "Einspielen: ZIP ohne Benutzer verlangt die Wahl des Benutzers", page.inner_text("#dlg")[-300:])
            page.select_option("#saveuserpick", "1c3f8a0e")
            page.wait_for_timeout(200)
            check(page.is_enabled("#dyes"), "Einspielen: nach der Wahl des Benutzers möglich", "")
            dlg_click("Wiederherstellen")
            t = job_result("Spielstand eingespielt")
            check("vor-Einspielen" in t, "Einspielen: Stand davor als eigene Sicherung aufgehoben", t[:300], "Einspielen")
        else:
            bad("Spielstände-Reiter bei internem Speicher nicht sichtbar")

        # schmale Anzeige: kein Seitwärtsrollen
        page.set_viewport_size({"width": 375, "height": 800})
        page.wait_for_timeout(400)
        wide = page.evaluate("document.documentElement.scrollWidth > document.documentElement.clientWidth + 1")
        check(not wide, "375 px Breite: kein Seitwärtsrollen", "", "Seitwärtsrollen bei 375 px")
        ctx.close()

        # Layout in allen Sprachen und drei Breiten: nichts darf abgeschnitten oder über den Rand hinaus ragen
        FIND_CLIPPED = """() => {
          const bad = [], vw = document.documentElement.clientWidth;
          for (const e of document.querySelectorAll('button, [role=tab], .dev, select, input, label.chk, .stat')) {
            const r = e.getBoundingClientRect();
            if (!r.width || !r.height || e.closest('[hidden]') || getComputedStyle(e).visibility === 'hidden') continue;
            let sc = false;   // in einem waagerecht rollbaren Bereich (Reiterleiste) ist Überstehen gewollt
            for (let p = e.parentElement; p && p !== document.body; p = p.parentElement) { const ox = getComputedStyle(p).overflowX; if (ox === 'auto' || ox === 'scroll') { sc = true; break; } }
            if (sc) continue;
            const name = (e.innerText || e.value || e.className || e.tagName).toString().trim().slice(0, 40);
            if (r.right > vw + 1 || r.left < -1) bad.push('über den Rand: ' + name);
            else if (e.tagName === 'BUTTON' && e.scrollWidth > e.clientWidth + 2) bad.push('Text abgeschnitten: ' + name);
          }
          if (document.documentElement.scrollWidth > vw + 1) bad.push('Seitwärtsrollen');
          return bad;
        }"""
        problems = []
        for loc, code in (("de-DE", "de"), ("en-US", "en"), ("it-IT", "it"), ("es-ES", "es"), ("fr-FR", "fr")):
            for width in (375, 768, 1100):
                c2 = browser.new_context(locale=loc, viewport={"width": width, "height": 900})
                pg = c2.new_page()
                pg.on("pageerror", lambda e: errors.append("pageerror: %s" % e))
                pg.goto(URL)
                pg.wait_for_selector("#devs .dev", timeout=15000)
                for devname in ("usb0", "intern"):
                    pg.locator("#devs .dev", has_text=devname).first.click()
                    pg.wait_for_timeout(500)
                    for tb in ("games", "pkg", "tools", "format", "saves"):
                        loc_tab = pg.locator('[data-tab="%s"]' % tb)
                        if not loc_tab.count() or not loc_tab.is_visible():
                            continue
                        loc_tab.click()
                        pg.wait_for_timeout(350)
                        for item in pg.evaluate(FIND_CLIPPED):
                            problems.append("%s %d px %s/%s: %s" % (code, width, devname, tb, item))
                c2.close()
        check(not problems, "Layout: in 5 Sprachen und 3 Breiten nichts abgeschnitten oder über den Rand", "; ".join(sorted(set(problems))[:6]))

        # Bedienung nur mit der Tastatur (wie mit dem Controller): jeder sichtbare Knopf ist per Tab erreichbar, Dialoge fangen den Fokus, Esc schließt
        c3 = browser.new_context(locale="de-DE", viewport={"width": 1100, "height": 1000})
        pg = c3.new_page()
        pg.on("pageerror", lambda e: errors.append("pageerror: %s" % e))
        pg.goto(URL)
        pg.wait_for_selector("#devs .dev", timeout=15000)
        pg.locator("#devs .dev", has_text="usb0").first.click()
        pg.wait_for_timeout(700)
        want = pg.evaluate("""() => [...document.querySelectorAll('button, select, input, [role=tab], [role=button], a[href]')]
            .filter(e => { const r = e.getBoundingClientRect(); return r.width && r.height && !e.disabled && !e.closest('[hidden]') && getComputedStyle(e).visibility !== 'hidden'; })
            .length""")
        seen = set()
        pg.evaluate("document.body.focus()")
        for _ in range(want * 2 + 20):
            pg.keyboard.press("Tab")
            info = pg.evaluate("() => { const a = document.activeElement; return a ? a.tagName + '|' + (a.dataset.tab || a.dataset.key || a.id || (a.innerText || a.value || '').slice(0, 30)) : ''; }")
            seen.add(info)
        check(len(seen) >= want * 0.8, "Tastatur: per Tab erreichbar (%d verschiedene Ziele, %d sichtbare Bedienelemente)" % (len(seen), want), sorted(seen)[:8])
        # Dialog nur mit Tastatur: Zeile mit Enter öffnen, Fokus liegt im Dialog, Esc schließt
        pg.locator("#content .game.info").first.focus()
        pg.keyboard.press("Enter")
        pg.wait_for_selector("#dlg:not([hidden])", timeout=5000)
        in_dlg = pg.evaluate("() => document.getElementById('dlg').contains(document.activeElement)")
        check(in_dlg, "Tastatur: Einzelheiten-Dialog mit Enter geöffnet, Fokus liegt im Dialog")
        pg.keyboard.press("Escape")
        pg.wait_for_timeout(400)
        check(pg.locator("#dlg:not([hidden])").count() == 0, "Tastatur: Esc schließt den Dialog")
        c3.close()

        # PS5-Browser (Kennung PlayStation): ○ kommt dort als Escape und schlösse sonst sofort den Browser - ein kurzer Druck
        # fragt nach bzw. schließt die Nachfrage, ein langer (1 s) schließt die App über den Formatierer (/api/browser/close)
        c4 = browser.new_context(locale="de-DE", viewport={"width": 1540, "height": 700}, user_agent=PS5_UA)
        pg = c4.new_page()
        pg.on("pageerror", lambda e: errors.append("pageerror (PS5): %s" % e))
        closes = []
        pg.on("request", lambda r: closes.append(r.method) if r.url.endswith("/api/browser/close") or "/api/browser/close?" in r.url else None)
        pg.goto(URL)
        pg.wait_for_selector("#devs .dev", timeout=15000)
        pg.evaluate("""() => { window.escSeen = [];   /* nach den Handlern der Seite: wurde der Druck abgefangen? */
            window.addEventListener('keydown', e => { if (e.key === 'Escape') window.escSeen.push(e.defaultPrevented); }); }""")
        pg.keyboard.press("Escape")
        pg.wait_for_selector("#dlg:not([hidden])", timeout=5000)
        check(pg.inner_text("#dtitle") == "App schließen?" and pg.evaluate("window.escSeen") == [True]
              and "gedrückt halten" in pg.inner_text("#dlg"),
              "PS5-Browser: erstes ○ abgefangen, Nachfrage „App schließen?“ nennt das Halten",
              [pg.inner_text("#dtitle"), pg.evaluate("window.escSeen")])
        pg.wait_for_timeout(400)   # ein neuer Druck, keine Wiederholung beim Halten (die prüft test/web_logic_test.js)
        pg.keyboard.press("Escape")
        pg.wait_for_timeout(300)
        seen = pg.evaluate("window.escSeen")
        check(seen == [True, True] and pg.locator("#dlg:not([hidden])").count() == 0,
              "PS5-Browser: kurzes ○ bei offener Nachfrage abgefangen, schließt nur sie", seen)
        pg.wait_for_timeout(1200)
        check(not closes, "PS5-Browser: kurze Drücke schließen die App nicht", closes)
        pg.keyboard.press("Escape")
        pg.wait_for_selector("#dlg:not([hidden])", timeout=5000)
        pg.locator("#dlg button:visible", has_text="OK").first.click()
        pg.wait_for_timeout(300)
        check(pg.locator("#dlg:not([hidden])").count() == 0, "PS5-Browser: „OK“ schließt die Nachfrage")
        pg.wait_for_timeout(400)
        with pg.expect_request(lambda r: "/api/browser/close" in r.url, timeout=5000):
            pg.keyboard.down("Escape")   # gehalten: das Loslassen kam vorher schon an, also zählt das Halten
            pg.wait_for_timeout(1300)
        pg.keyboard.up("Escape")
        pg.wait_for_timeout(300)
        check(closes == ["POST"] and "geschlossen" in pg.inner_text("#msg") and pg.locator("#dlg:not([hidden])").count() == 0,
              "PS5-Browser: langes ○ schließt die App über den Formatierer, Nachfrage zu", [closes, pg.inner_text("#msg")])
        # Dialoge im niedrigen Fenster der PS5 (1540 x 700): Knöpfe immer ganz zu sehen, auch bei 160 % und langem Text
        for zoom in (100, 160, 200):
            for lines in (2, 60):
                m = pg.evaluate("""([zoom, lines]) => {
                    document.documentElement.style.setProperty('--ui-zoom', String(zoom / 100));
                    const x = document.createElement('div');
                    for (let i = 0; i < lines; i++) { const p = document.createElement('p'); p.textContent = 'Zeile ' + i; x.appendChild(p); }
                    dialog({ title: 'Test', cls: 'plain', text: 'Text', extra: x, yes: 'Deaktivieren' });
                    const d = document.querySelector('#dlg .dialog'), box = d.getBoundingClientRect();
                    const seen = ['dno', 'dyes'].map(id => {
                        const b = document.getElementById(id), r = b.getBoundingClientRect();
                        const hit = [[r.left + 6, r.top + 6], [r.right - 6, r.bottom - 6]].every(([px, py]) => b.contains(document.elementFromPoint(px, py)));
                        return hit && r.top >= box.top && r.bottom <= box.bottom && r.bottom <= innerHeight;
                    });
                    const top = d.scrollTop === 0 && document.getElementById('dtitle').getBoundingClientRect().top >= box.top;
                    const limit = d.parentElement.clientHeight - 32, scrolls = d.scrollHeight > d.clientHeight + 1;
                    d.scrollTop = 1e6;
                    const last = x.lastChild.getBoundingClientRect(), bar = document.getElementById('dyes').getBoundingClientRect();
                    const r = { seen, top, h: Math.round(box.height), limit, scrolls, end: last.bottom <= bar.top + 1 };
                    closeDialog(false);
                    return r;
                }""", [zoom, lines])
                check(m["seen"] == [True, True] and m["top"] and m["h"] <= m["limit"] + 1 and m["end"]
                      and (not m["scrolls"] or m["h"] >= m["limit"] - 1),   # gescrollt wird erst, wenn die Fensterhöhe ausgeschöpft ist
                      "PS5-Browser: Dialog bei %d %% mit %d Zeilen - beginnt oben, Knöpfe ganz zu sehen, Höhe ausgenutzt" % (zoom, lines), m)
        css = pg.evaluate("""() => Array.from(document.styleSheets).flatMap(s => Array.from(s.cssRules))
            .filter(r => r.selectorText === '.dialog' && r.style.maxHeight).map(r => r.style.maxHeight)""")
        check(css == ["100%"], "Dialoghöhe in Prozent: vh rechnet WebKit (PS5) bei zoom anders als Chromium", css)
        pg.evaluate("document.documentElement.style.setProperty('--ui-zoom', '1')")
        pg.wait_for_timeout(200)
        n0 = pg.evaluate("history.length")   # zählt eine leere Startseite des Browsers mit
        pg.click("#help")
        pg.wait_for_selector("article.on .toc a", timeout=10000)
        check("back=1" in pg.url, "PS5-Browser: Anleitung mit back=1 geöffnet", pg.url)
        pg.click("#back")
        pg.wait_for_selector("#devs .dev", timeout=15000)
        # zurück im Verlauf: die Anleitung bleibt als Eintrag davor stehen (+1); ein neuer Aufruf der Oberfläche wäre +2
        check(pg.url.rstrip("/") == URL and pg.evaluate("history.length") == n0 + 1,
              "PS5-Browser: „Zurück zum Formatierer“ geht im Verlauf zurück (kein neuer Eintrag)", [pg.url, n0, pg.evaluate("history.length")])
        c4.close()

        # Die PS5 bindet ein Laufwerk erst einige Sekunden nach dem Formatieren wieder ein. Die Seite muss das ohne "Aktualisieren"
        # merken - sonst fehlt es als Ziel zum Kopieren und Verschieben (gemeldet mit 2.6.85)
        game(W + "/data/homebrew/Intern", "PPSA00009", "Internes Spiel", "01.000.000")
        mounted("0,0")
        for i in range(60):
            lib = json.load(urllib.request.urlopen(URL + "/api/library" + ("" if i else "?refresh=1")))
            if not lib["scanning"]:
                break
            time.sleep(0.2)
        c5 = browser.new_context(locale="de-DE", viewport={"width": 1100, "height": 1000}, user_agent=PS5_UA)
        pg = c5.new_page()
        pg.on("pageerror", lambda e: errors.append("pageerror: %s" % e))
        asked = []
        pg.on("request", lambda r: asked.append(r.url) if "/api/devices" in r.url else None)
        pg.goto(URL)
        pg.wait_for_selector("#devs .dev", timeout=15000)
        pg.locator("#devs .dev", has_text="Interner PS5-Speicher").first.click()
        pg.wait_for_selector("#content .game", timeout=10000)
        copy, move = (pg.locator('#content button[data-key="%s"]' % k) for k in ("__copy", "__move"))
        HINT = "ein weiteres Laufwerk"
        check(copy.count() == 1 and move.count() == 1 and copy.is_disabled() and move.is_disabled() and HINT in pg.inner_text("#content"),
              "ohne zweites Laufwerk: Kopieren und Verschieben sichtbar, aber gesperrt, mit Hinweis", pg.inner_text("#content")[-300:])

        def by_itself(sel, good):
            try:
                pg.wait_for_selector(sel, timeout=12000)
                check((HINT in pg.inner_text("#content")) == (":disabled" in sel), good, pg.inner_text("#content")[-300:])
            except Exception:
                bad(good, pg.inner_text("#content")[-300:])

        pg.evaluate("""() => { const d = devices[0]; runJob("/api/speed", { device: d.name, size: d.size, ident: d.ident }); }""")
        pg.wait_for_function("() => busy", timeout=5000)
        pg.wait_for_function("() => !busy && !pollSettling", timeout=30000)
        pg.wait_for_timeout(1500)   # die Seite hat ihre Abfrage gleich nach dem Auftrag hinter sich
        mounted("1,1")              # erst jetzt bindet die PS5 die Laufwerke ein
        by_itself('#content button[data-key="__copy"]:enabled', "nach dem Auftrag eingebunden: Kopieren und Verschieben gehen ohne „Aktualisieren“")
        check(pg.locator("#devs .dev", has_text="eingebunden").count() >= 2, "nach dem Einbinden: Laufwerksliste zeigt „eingebunden“ von selbst",
              pg.inner_text("#devs")[:300])
        pg.wait_for_timeout(1000)
        n = len(asked)
        pg.wait_for_timeout(7000)
        check(len(asked) == n, "ohne Änderung fragt die Seite die Laufwerke nicht laufend ab", asked[n:])
        # ohne Eingabe seltener nachsehen, die nächste Eingabe fragt sofort
        polls = []
        pg.on("request", lambda r: polls.append(time.time()) if "/api/status" in r.url else None)
        pg.wait_for_timeout(7500)
        busy_n = len(polls)
        pg.evaluate("() => { lastActive = Date.now() - IDLE_AFTER - 1000; lastWatch = Date.now(); }")
        del polls[:]
        pg.wait_for_timeout(10000)
        idle_n = len(polls)
        pg.wait_for_timeout(8500)
        idle_late = len(polls)
        pg.evaluate("() => { lastActive = Date.now() - IDLE_AFTER - 1000; lastWatch = Date.now(); }")
        del polls[:]
        t0 = time.time()
        pg.mouse.move(300, 300)
        pg.wait_for_timeout(1000)
        woke = polls[0] - t0 if polls else None
        pg.wait_for_timeout(6500)
        check(busy_n >= 2 and idle_n == 0 and idle_late == 1 and woke is not None and woke < 1 and len(polls) >= 3,
              "Statusabfrage: bei Benutzung alle 3 s, ohne Eingabe alle 15 s, nach einer Eingabe sofort",
              [busy_n, idle_n, idle_late, woke, len(polls)])
        mounted("0,0")              # ohne Auftrag wieder weg
        by_itself('#content button[data-key="__copy"]:disabled', "Laufwerk weg: Kopieren und Verschieben von selbst wieder gesperrt, mit Hinweis")
        c5.close()
        browser.close()

    if errors:
        bad("JavaScript-Fehler im Browser", "; ".join(sorted(set(errors))[:5]))
    else:
        ok("keine JavaScript-Fehler")
    check(srv.poll() is None, "Server läuft weiter", "", "Server abgestürzt")
finally:
    srv.terminate()
    shutil.rmtree(W, ignore_errors=True)

print("Alle Web-Oberflächen-Tests bestanden." if not fails else "%d Fehler" % len(fails))
sys.exit(1 if fails else 0)
