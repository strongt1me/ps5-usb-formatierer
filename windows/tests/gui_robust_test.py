"""Oberfläche bleibt bedienbar, wenn die Auswahlliste eines Combobox aufgeklappt ist (Tk meldet dafür beim Abfragen von
Fokusfang und Fokus einen KeyError "popdown"): Taktgeber des Programms, Tastenkürzel, Meldungsfenster und der
Fehlerdialog dürfen dann nicht scheitern. Ohne Anzeige wird übersprungen.
Aufruf: python tests/gui_robust_test.py"""
import sys as _sys
for _s in (_sys.stdout, _sys.stderr):   # CI-Rechner geben oft in cp1252 aus: Umlaute und Ersatzzeichen dürfen nie zum Absturz führen
    try:
        _s.reconfigure(encoding="utf-8", errors="replace")
    except (AttributeError, ValueError):
        pass
import os
import sys
import tempfile
import tkinter as tk
from tkinter import ttk

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, HERE)
W = tempfile.mkdtemp(prefix="gui-robust-")
os.environ["XDG_CONFIG_HOME"] = os.environ["APPDATA"] = W
os.environ["USBFMT_NO_UPDATE_CHECK"] = "1"

fails = 0


def ok(text):
    print("OK      " + text)


def bad(text, why=""):
    global fails
    fails += 1
    print("FEHLER  " + text + (" - " + str(why) if why else ""))


try:
    root = tk.Tk()
except tk.TclError as e:
    print("ÜBERSPRUNGEN (keine Anzeige): %s" % e)
    sys.exit(0)
root.withdraw()

import ui_msgbox  # noqa: E402
import ui_theme  # noqa: E402

# 1. Helfer direkt: Dialog mit Fangs und aufgeklappter Liste
dlg = tk.Toplevel(root)
box = ttk.Combobox(dlg, values=["a", "b"], state="readonly")
box.pack()
dlg.update()
dlg.grab_set()
root.update()
root.tk.call("ttk::combobox::Post", str(box))
root.update()
try:
    root.grab_current()
    print("HINWEIS  Tk wirft hier keinen KeyError (andere Tk-Fassung) - der Test prüft nur noch die Helfer")
except KeyError:
    pass
try:
    g = ui_theme.grab_of(root, True)
    f = ui_theme.focus_of(root)
    ok("grab_of/focus_of mit aufgeklappter Liste: kein Fehler (grab=%r, fokus=%r)" % (bool(g), f))
    if not g:
        bad("grab_of meldet bei aufgeklappter Liste keinen offenen Dialog")
except Exception as e:
    bad("Helfer werfen bei aufgeklappter Liste", repr(e))

# 2. Meldungsfenster bei aufgeklappter Liste (Enter über focus_of)
state = {"done": False}


def press_enter():
    state["tries"] = state.get("tries", 0) + 1
    tops = [w for w in root.winfo_children() + dlg.winfo_children() if isinstance(w, tk.Toplevel) and w is not dlg]
    if state["tries"] > 40:   # nie hängen bleiben: Meldungsfenster nicht gefunden
        for w in tops:
            w.destroy()
        return
    if tops:
        def buttons(w):
            for c in w.winfo_children():
                if isinstance(c, ttk.Button):
                    yield c
                yield from buttons(c)
        btn = next(buttons(tops[-1]), None)   # OK-Knopf direkt auslösen (ein Tastendruck ohne Fokus kommt nicht an)
        if btn is not None:
            btn.invoke()
            state["done"] = True
        else:
            tops[-1].destroy()
    else:
        root.after(100, press_enter)


root.after(300, press_enter)
try:
    ui_msgbox.showerror("Test", "Meldung bei aufgeklappter Liste", parent=dlg)
    ok("Meldungsfenster bei aufgeklappter Liste: öffnet und schließt")
except Exception as e:
    bad("Meldungsfenster scheitert bei aufgeklappter Liste", repr(e))
if not state["done"]:
    bad("Meldungsfenster wurde nicht bedient")
dlg.destroy()

# 3. Fehlerdialog darf selbst nie werfen
gone = tk.Toplevel(root)
gone.destroy()   # Fenster schon weg: der Dialog kann nicht erscheinen, report_error muss das abfangen
try:
    ui_theme.report_error(gone, "Test", "Fehler ohne Fenster")
    ok("report_error ohne gültiges Fenster: kein zweiter Fehler")
except Exception as e:
    bad("report_error wirft selbst", repr(e))

# 3b. Fehlerbericht: Fehler kommt in fehler.log, der Dialog bietet "Bericht kopieren", der Bericht enthält Version und Fehler
import pc_common  # noqa: E402

probe = tk.Toplevel(root)
box2 = ttk.Combobox(probe, values=["a"], state="readonly")
box2.pack()
probe.update()


def press_copy():
    tops = [w for w in root.winfo_children() + probe.winfo_children() if isinstance(w, tk.Toplevel)]
    btns = []

    def walk(w):
        for c in w.winfo_children():
            if isinstance(c, ttk.Button):
                btns.append(c)
            walk(c)
    for t in tops:
        walk(t)
    copy = [b for b in btns if str(b.cget("text")) == uf_text("Bericht kopieren")]
    ok_btn = [b for b in btns if str(b.cget("text")) == uf_text("OK")]
    state["copy_seen"] = state.get("copy_seen", 0) + 1
    if state["copy_seen"] > 60:
        for t in tops:
            t.destroy()
        return
    if copy and "copied" not in state:
        state["copied"] = True
        root.after(150, press_copy)   # danach die Bestätigung schließen (modal: Aufruf blockiert bis dahin)
        copy[0].invoke()
    elif "copied" in state and ok_btn:
        ok_btn[0].invoke()
    else:
        root.after(100, press_copy)


from i18n import _ as uf_text  # noqa: E402

root.after(300, press_copy)
try:
    try:
        raise ValueError("Testfehler fuer den Bericht")
    except ValueError:
        info = sys.exc_info()
    ui_theme.report_error(probe, "Test", "Unerwarteter Fehler: Test", info, "GuiRobustTest", "Betriebsart: test")
    log = open(pc_common.error_log_file("GuiRobustTest"), encoding="utf-8").read()
    clip = root.clipboard_get()
    check_ok = "Testfehler fuer den Bericht" in log and "Testfehler fuer den Bericht" in clip and "GuiRobustTest" in clip and "Betriebsart: test" in clip
    ok("Fehlerbericht: fehler.log und Zwischenablage enthalten Version, Angaben und Fehler") if check_ok else bad("Fehlerbericht", clip[:200])
except Exception as e:
    bad("Fehlerbericht wirft", repr(e))
probe.destroy()

# 4. Programm: Taktgeber und Tastenkürzel bei aufgeklappter Liste
import usb_formatierer as uf  # noqa: E402
import i18n  # noqa: E402

if os.environ.get("GUI_TEST_LANG"):   # z. B. en: wie auf dem CI-Rechner prüfen
    i18n.set_lang(os.environ["GUI_TEST_LANG"])

root.destroy()
app = uf.App()
app.update()
top = tk.Toplevel(app)
box = ttk.Combobox(top, values=["a", "b"], state="readonly")
box.pack()
top.update()
top.grab_set()
app.tk.call("ttk::combobox::Post", str(box))
app.update()
try:
    app._follow_system()
    app.after_cancel(app._sys_id)
    ok("Designprüfung (Taktgeber) bei aufgeklappter Liste: kein Fehler")
except Exception as e:
    bad("Taktgeber scheitert", repr(e))
try:
    r = app._key_ok()
    ok("Tastenkürzel-Prüfung bei aufgeklappter Liste: kein Fehler (%s)" % ("gesperrt" if not r else "frei"))
except Exception as e:
    bad("Tastenkürzel-Prüfung scheitert", repr(e))
top.destroy()
app.update()

# 5. Kopierdialog (Knöpfe über den übersetzten Text suchen: auf dem CI-Rechner läuft die Oberfläche englisch): Vorabprüfung meldet "passt nicht" - Hinweiszeile erscheint, "Kopieren" zeigt die Meldung und bleibt offen
dev = {"name": "da0", "model": "Quelle", "size": 1 << 30, "mounts": [{"free": 1 << 20}]}
dst = {"name": "da1", "model": "Ziel", "size": 1 << 30, "mounts": [{"free": 1 << 20}]}
seen = {}


def walk(w):
    for c in w.winfo_children():
        yield c
        yield from walk(c)


def drive(step=0):
    tops = [w for w in app.winfo_children() if isinstance(w, tk.Toplevel)]
    if step > 60:   # nie hängen bleiben
        for w in tops:
            w.destroy()
        return
    if not tops:
        app.after(100, drive, step + 1)
        return
    win = tops[0]
    kids = list(walk(win))
    texts = {str(c.cget("text")): c for c in kids if isinstance(c, (ttk.Label, ttk.Button))}
    inner = [w for w in kids if isinstance(w, tk.Toplevel)]
    if inner:   # Meldungsfenster der Vorabprüfung: bestätigen
        btn = next((c for c in walk(inner[-1]) if isinstance(c, ttk.Button)), None)
        seen["msg"] = True
        app.after(300, drive, step + 1)   # vor dem Klick planen: ein modaler Dialog blockiert den Aufruf bis zum Schließen
        (btn.invoke() if btn else inner[-1].destroy())
        return
    if "note" not in seen:
        if any("Zu wenig Platz" in t for t in texts):
            seen["note"] = True
        else:
            app.after(100, drive, step + 1)
            return
    if "msg" not in seen:
        app.after(500, drive, step + 1)   # "Kopieren" zeigt eine modale Meldung: der nächste Schritt muss schon geplant sein
        texts[uf._("Kopieren")].invoke()
        return
    seen["still_open"] = win.winfo_exists()
    texts[uf._("Abbrechen")].invoke()


app.after(300, drive)
app.after(40000, lambda: [w.destroy() for w in app.winfo_children() if isinstance(w, tk.Toplevel)])   # Wächter
try:
    r = uf.ask_move(app, dev, [dst], ["Spiel"], check=lambda t, ex: ("Zu wenig Platz auf dem Ziel", ""))
    if seen.get("note") and seen.get("msg") and seen.get("still_open") and r is None:
        ok("Kopierdialog: Hinweiszeile, Meldung beim Kopieren, Dialog bleibt offen, Abbrechen liefert nichts")
    else:
        bad("Kopierdialog", "%r %r" % (seen, r))
except Exception as e:
    bad("Kopierdialog wirft", repr(e))

# 6. Schließen, während die Rechteabfrage (UAC/pkexec) eines Auftrags am PC offen ist: pc_job und formatting sind dann
# noch nicht gesetzt - trotzdem muss das Programm nachfragen
import threading  # noqa: E402
import time  # noqa: E402

gate = threading.Event()


class WaitingJob:
    """wie PcJob, aber der Start wartet auf gate - wie eine offene Rechteabfrage"""
    cancellable = False

    def __init__(self, args, hwnd=None):
        gate.wait(30)

    def follow(self, on_progress):
        return True, "fertig", {}

    def cancel(self):
        pass


for _i in range(600):   # eine Suche nach der PS5 vom Programmstart darf nicht mehr laufen
    if not app.busy:
        break
    app.update()
    time.sleep(0.05)
asked = []
saved = (uf.PcJob, uf.pc_list, uf.messagebox.askyesno)
uf.PcJob, uf.pc_list = WaitingJob, lambda progress=None: []
uf.messagebox.askyesno = lambda *a, **k: asked.append(a[1] if len(a) > 1 else k.get("message", "")) or False
try:
    app._pc_run("speed", ["speed", "9", "1"])
    app.update()
    app._on_close()   # "Nein": das Fenster bleibt offen
    still_open = bool(app.winfo_exists())
    gate.set()
    for _i in range(300):   # den Auftrag zu Ende laufen lassen
        app.update()
        if not app.busy:
            break
        time.sleep(0.02)
    if (asked and uf._("Der Auftrag läuft am PC im Hintergrund weiter.") in asked[0] and still_open
            and not app.pc_starting and not app.busy):
        ok("Schließen während der Rechteabfrage eines PC-Auftrags: fragt nach, Fenster bleibt offen")
    else:
        bad("Schließen während der Rechteabfrage eines PC-Auftrags", "%r %r %r %r" % (asked, still_open, app.pc_starting,
                                                                                     app.busy))
except Exception as e:
    bad("Schließen während der Rechteabfrage wirft", repr(e))
finally:
    gate.set()
    uf.PcJob, uf.pc_list, uf.messagebox.askyesno = saved

# 7. Dreifach-Rückfrage (Ja/Nein/Abbrechen) des eigenen Meldungsfensters: Knöpfe und Esc liefern True/False/None
def answer(how, step=0):
    tops = [w for w in app.winfo_children() if isinstance(w, tk.Toplevel)]
    if not tops:
        if step < 60:
            app.after(50, answer, how, step + 1)
        return
    win = tops[-1]
    if how == "esc":
        win.event_generate("<Escape>")
        return
    btn = next((c for c in walk(win) if isinstance(c, ttk.Button) and str(c.cget("text")) == uf._(how)), None)
    btn.invoke() if btn else win.destroy()


got = []
for how in ("Ja", "Nein", "Abbrechen", "esc"):
    app.after(100, answer, how)
    got.append(uf.messagebox.askyesnocancel("Test", "Frage", parent=app))
if got == [True, False, None, None]:
    ok("askyesnocancel: Ja/Nein/Abbrechen/Esc liefern True/False/None/None")
else:
    bad("askyesnocancel", got)


# 8. Abbrechen einer Image-Sicherung auf die PS5 und "Fortsetzen" einer Teilsicherung: alle drei Antworten der
# Rückfrage; gescheitertes Abbrechen gibt den Knopf wieder frei und behält die Warteschlange
class FakeApi:
    base = "fake"
    busy_job = 0

    def __init__(self):
        self.calls, self.fail_cancel = [], False

    def cancel(self, keep=False):
        self.calls.append(("cancel", keep))
        if self.fail_cancel:
            raise ConnectionError("timed out")
        return {}

    def resume_backup(self, dev, path, thorough):
        self.calls.append(("resume", path, thorough))
        return {}

    def status(self):
        return {"busy": False, "done": True, "ok": True, "percent": 100, "step": "", "job": 1, "message": "fertig",
                "result": {}}

    def devices(self, timeout=4):
        return {"devices": [], "history": []}

    def library(self):
        return {"titles": []}

    def get(self, path, timeout=8):
        return {}

    def __getattr__(self, name):   # alles andere: leere Antwort
        return lambda *a, **k: {}


def pump(sec, until=None):
    end = time.time() + sec
    while time.time() < end and not (until and until()):
        app.update()
        time.sleep(0.02)


shown = []
saved8 = {n: getattr(uf.messagebox, n) for n in ("askyesnocancel", "showinfo", "showerror", "showwarning")}
for n in ("showinfo", "showerror", "showwarning"):
    setattr(uf.messagebox, n, (lambda n: lambda title, msg, **k: shown.append((n, msg)))(n))
fake = FakeApi()
old_api, old_mode = app.api, app.mode_var.get()
try:
    app.api = fake
    app.mode_var.set("ps5")
    app.busy = app.formatting = False
    app.pc_job = None
    app.ps5_flags = {"kind": "backup", "cancellable": True}
    app._img_to_pc = False
    app.cancel_btn.state(["!disabled"])
    for ans, want in ((None, []), (True, [("cancel", True)]), (False, [("cancel", False)])):
        fake.calls.clear()
        app.cancel_btn.state(["!disabled"])
        uf.messagebox.askyesnocancel = lambda *a, ans=ans, **k: ans
        app._cancel()
        pump(2, lambda: fake.calls == want and want)
        pump(0.2)
        disabled = app.cancel_btn.instate(["disabled"])
        if fake.calls == want and disabled == bool(want):
            ok("Image-Sicherung abbrechen, Antwort %r: %s" % (ans, want or "läuft weiter"))
        else:
            bad("Image-Sicherung abbrechen, Antwort %r" % ans, (fake.calls, disabled))
    # Abbrechen scheitert (WLAN-Aussetzer): Knopf wieder frei, Meldung im Fenster, Warteschlange bleibt
    item = {"pkg": False, "keys": ["k1"], "device": "da1", "ident": "", "size": 0, "place": True, "verify": False,
            "extras": False, "label": "Spiel → da1"}
    app.copy_queue[:] = [dict(item)]
    app.queue_running = True
    app.ps5_flags = {"kind": "move", "cancellable": True}
    fake.fail_cancel, shown[:] = True, []
    app.cancel_btn.state(["!disabled"])
    app._cancel()
    pump(3, lambda: shown)
    pump(0.2)
    if (shown and shown[0][0] == "showwarning" and "timed out" in shown[0][1] and not app.cancel_btn.instate(["disabled"])
            and len(app.copy_queue) == 1):
        ok("Abbrechen scheitert: Meldung, Knopf wieder frei, Warteschlange bleibt")
    else:
        bad("Abbrechen scheitert", (shown, app.cancel_btn.instate(["disabled"]), app.copy_queue))
    fake.fail_cancel = False
    app._cancel()
    pump(3, lambda: not app.copy_queue)
    if not app.copy_queue:
        ok("Abbrechen angenommen: der Rest der Warteschlange entfällt")
    else:
        bad("Abbrechen angenommen: Warteschlange", app.copy_queue)
    app.queue_running = False

    # Teilsicherung fortsetzen: Ja = mit Prüfung, Nein = ohne, Abbrechen = nichts
    dev = {"name": "da0", "model": "Stick", "size": 1 << 30, "ident": "S1", "mounts": [], "locked": False}
    part = {"path": "/data/x.img.zst.part", "done": 1 << 20, "used": 2 << 20}
    app._selected_device = lambda: dev
    app._part_selected = lambda: part
    app._part_pct = lambda p: 50
    for ans, want in ((None, []), (True, [("resume", part["path"], True)]), (False, [("resume", part["path"], False)])):
        fake.calls.clear()
        shown[:] = []
        uf.messagebox.askyesnocancel = lambda *a, ans=ans, **k: ans
        app._part_resume()
        pump(5, lambda: not app.busy and (shown or not want))
        if fake.calls == want and (not want or shown):
            ok("Teilsicherung fortsetzen, Antwort %r: %s" % (ans, want or "nichts gestartet"))
        else:
            bad("Teilsicherung fortsetzen, Antwort %r" % ans, (fake.calls, shown))
    del app._selected_device, app._part_selected, app._part_pct

    # 9. Warteschlange: allgemeiner Fehler beim Start (Verbindung weg, HTTP 409) hält an und behält die Einträge;
    # ein Fehler des Eintrags selbst (404) verbraucht nur ihn
    for err, keep in ((ConnectionError("weg"), 2), (uf.ApiError("Ein Spiel läuft", code=409), 2),
                      (uf.ApiError("nicht gefunden", code=404), 0)):
        def move(*a, err=err):
            raise err
        fake.move_games = move
        app.copy_queue[:] = [dict(item), dict(item, label="Zwei")]
        shown[:] = []
        app.busy = False
        app._queue_start()
        pump(8, lambda: not app.queue_running)
        if not app.queue_running and len(app.copy_queue) == keep and shown:
            ok("Warteschlange bei %r: %s" % (err, "angehalten, Einträge bleiben" if keep else "Eintrag verbraucht, weiter"))
        else:
            bad("Warteschlange bei %r" % err, (app.queue_running, app.copy_queue, shown))
    del fake.move_games

    # 10. Schließen bei einem abbrechbaren Auftrag in "Am PC – frei": ehrliche Rückfrage, Abbruch erst nach "Ja"
    class CancelJob:
        cancellable, op, cancelled = True, "restore", False

        def cancel(self):
            self.cancelled = True

    asked10 = []
    sp = app.std_panel
    sp.job = CancelJob()
    uf.messagebox.askyesno = lambda title, msg, **k: asked10.append(msg) or False
    try:
        closed = sp.may_close()
        if (not closed and not sp.job.cancelled and asked10 and uf._("Der Auftrag am PC wird beim Schließen abgebrochen.")
                in asked10[0] and uf._("Der Datenträger ist danach nicht nutzbar, bis er erneut wiederhergestellt oder formatiert wird.") in asked10[0]):
            ok("Schließen bei laufendem Wiederherstellen am PC: sagt, dass abgebrochen wird; Nein bricht nichts ab")
        else:
            bad("Schließen bei laufendem Wiederherstellen am PC", (closed, sp.job.cancelled, asked10))
    finally:
        sp.job = None
        uf.messagebox.askyesno = saved[2]
except Exception as e:
    import traceback
    traceback.print_exc()
    bad("Abbrechen/Fortsetzen/Warteschlange wirft", repr(e))
finally:
    for n, f in saved8.items():
        setattr(uf.messagebox, n, f)
    app.copy_queue.clear()
    app.queue_running = False
    app.api = old_api
    app.mode_var.set(old_mode)
    app.busy = app.formatting = False
# 9. Dialog schließen, während sein Zeitgeber noch läuft: Tk zeigte dann ein Fehlerfenster ("invalid command name ...poll")
app.tk.eval("set ::bgerrs {}; rename bgerror _bgerror_alt; proc bgerror {msg} {lappend ::bgerrs $msg}" if app.tk.eval("info commands bgerror")
            else "set ::bgerrs {}; proc bgerror {msg} {lappend ::bgerrs $msg}")
try:
    def close_soon(step=0):
        tops = [w for w in app.winfo_children() if isinstance(w, tk.Toplevel)]
        if tops and tops[-1].winfo_viewable():
            tops[-1].event_generate("<Escape>")
            if tops[-1].winfo_exists():
                tops[-1].destroy()
        elif step < 60:
            app.after(20, close_soon, step + 1)

    dev9 = {"name": "da0", "model": "A", "size": 64 * 10 ** 9, "mounts": [{"path": "/mnt/usb0", "free": 10 ** 10, "total": 6 * 10 ** 10}]}
    app.after(20, close_soon)
    res9 = uf.ask_move(app, dev9, [dict(dev9, name="da1")], ["Spiel"], copy_only=True,
                       check=lambda target, ex: time.sleep(0.6) or ("", ""))
    pump(1.2)
    errs = app.tk.eval("set ::bgerrs")
    ok("Kopierdialog während der Vorabprüfung geschlossen: kein Tk-Fehler") if res9 is None and not errs else bad("Kopierdialog schließen", (res9, errs))

    import pc_common  # noqa: E402
    import zsync_update  # noqa: E402
    saved9 = zsync_update.update
    zsync_update.update = lambda *a, **k: time.sleep(0.6) or (1, 2)
    zsync_update_replace, zsync_update.replace_appimage = zsync_update.replace_appimage, lambda *a: None
    try:
        w9 = tk.Toplevel(app)
        b9, l9 = ttk.Button(w9), ttk.Label(w9)
        pc_common._zsync_run(w9, b9, l9, ("z", "f", os.path.join(W, "x.AppImage")), {"version": "9.9.9"}, ("x",))
        pump(0.2)
        w9.destroy()
        pump(1.0)
    finally:
        zsync_update.update, zsync_update.replace_appimage = saved9, zsync_update_replace
    errs = app.tk.eval("set ::bgerrs")
    ok("Update-Fenster während des Ladens geschlossen: kein Tk-Fehler") if not errs else bad("Update-Fenster schließen", errs)
except Exception as e:
    import traceback
    traceback.print_exc()
    bad("Dialog schließen wirft", repr(e))

# 10. Abstände wachsen mit der Bildschirmskalierung, 0 bleibt 0
sc = ui_theme._state["scale"]
try:
    ui_theme._state["scale"] = 2.0
    ok("Abstände: skaliert, 0 bleibt 0") if ui_theme.pad((16, 0)) == (32, 0) and ui_theme.pad(4) == 8 else bad("Abstände", ui_theme.pad((16, 0)))
finally:
    ui_theme._state["scale"] = sc

try:
    app.destroy()
except tk.TclError:   # schon zu (ohne Nachfrage geschlossen - oben als Fehler gemeldet)
    pass

print("Alle Oberflächen-Robustheitstests bestanden." if not fails else "%d Fehler" % fails)
sys.exit(1 if fails else 0)
