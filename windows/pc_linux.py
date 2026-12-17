"""Linux-Teil für USB-Datenträger am PC: den Helfer usbfmt_linux mit Root-Rechten starten (pkexec - das System
fragt nach dem Passwort) und seine Ausgabedatei mitlesen. Gegenstück zur UAC-Abfrage unter Windows (pc_common).

Der Helfer liegt (PyInstaller) in einem Ordner, in den der Benutzer schreiben kann. Damit ihn niemand zwischen Prüfung
und Start austauscht, kopiert ein kurzes Startskript ihn als root in einen eigenen Ordner, den nur root lesen kann,
prüft dort die Prüfsumme und startet erst dann diese Kopie."""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time

from i18n import _, lang

# als root: kopieren, Prüfsumme der Kopie prüfen, starten; Exit 99 = verändert, 98 = Kopie scheiterte.
# Befehle ohne festen Pfad (liegen je nach Verteilung in /bin oder /usr/bin) - pkexec setzt einen sicheren PATH. Shell-Skript, nicht übersetzt.
_START = r'''
PATH=/usr/sbin:/usr/bin:/sbin:/bin
d=
for base in /var/lib /var/tmp /root /tmp /run; do   # erster root-Ordner, in dem Programme laufen dürfen (kein noexec)
    [ -d "$base" ] || continue
    if command -v findmnt >/dev/null 2>&1 && findmnt -no OPTIONS --target "$base" | grep -qw noexec; then continue; fi
    d=$(mktemp -d "$base/usbfmt-root.XXXXXX") && break
done
[ -n "$d" ] || exit 98
trap 'rm -rf "$d"' EXIT
cp -- "$1" "$d/h" && chmod 700 "$d/h" || exit 98
want=$2
shift 2
if [ -n "$want" ]; then
    got=$(sha256sum "$d/h" | cut -d' ' -f1)
    [ "$got" = "$want" ] || exit 99
fi
"$d/h" "$@"
'''

EXIT_DENIED = (126, 127)   # pkexec: Abfrage abgebrochen bzw. nicht berechtigt


def pkexec_path():
    for p in ("/usr/bin/pkexec", "/bin/pkexec"):
        if os.path.isfile(p):
            return p
    return shutil.which("pkexec")


class LinuxJob:
    """Startet den Helfer mit Root-Rechten (pkexec) und liest seine Ausgabedatei mit"""
    STALL_S = 30 * 60   # so lange ohne neue Ausgabe: Helfer gilt als hängend
    STOP_WAIT_S = 10 * 60   # danach so lange warten, bis er sich wirklich beendet (sonst: linger)

    def __init__(self, args, hwnd=None, helper=None, digest=""):
        # (Kreisbezug: pc_common lädt dieses Modul)
        from pc_common import TEMP_PREFIX, check_lingering, find_helper, helper_digest, job_disk
        check_lingering(args)   # dort läuft noch ein aufgegebener Helfer: nichts Neues starten
        self.disk = job_disk(args)
        exe = helper or find_helper()
        if not exe:
            raise RuntimeError(_("Der Helfer {name} fehlt neben dem Programm.", name="usbfmt_linux"))
        digest = digest or helper_digest()
        if getattr(sys, "frozen", False) and not digest:   # ausgeliefert, aber ohne Prüfsumme: nicht ungeprüft als root starten
            raise RuntimeError(_("Der Helfer {name} wurde verändert – aus Sicherheitsgründen nicht gestartet. Bitte das "
                                 "Programm neu herunterladen.", name="usbfmt_linux"))
        # eigener Ordner (nur für diesen Benutzer): die Ausgabedatei legt der Helfer als root darin an
        # im aufgelösten Temp-Ordner: liegt er hinter einem Symlink, lehnt der Helfer die Pfade sonst ab (Exit 10/11)
        self.tmpdir = tempfile.mkdtemp(prefix=TEMP_PREFIX + "-", dir=os.path.realpath(tempfile.gettempdir()))
        self.out = os.path.join(self.tmpdir, "auftrag.txt")
        self.cancel_file = os.path.join(self.tmpdir, "abbruch")
        self.cancellable = False
        hargs = ["--out", self.out, "--cancel", self.cancel_file, "--lang", lang()] + list(args)
        if os.geteuid() == 0:   # schon root (z. B. per sudo gestartet): keine Abfrage nötig
            cmd = ["/bin/sh", "-c", _START, "sh", exe, digest] + hargs
        else:
            pk = pkexec_path()
            if not pk:
                self._cleanup()
                raise PermissionError(_("pkexec fehlt – bitte das Paket polkit (pkexec) installieren. Ohne "
                                        "Administratorrechte lässt Linux keine Datenträger bearbeiten."))
            cmd = [pk, "/bin/sh", "-c", _START, "sh", exe, digest] + hargs
        try:
            self.proc = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                         stderr=subprocess.DEVNULL, close_fds=True)
        except OSError as e:
            self._cleanup()
            raise OSError(_("Helfer konnte nicht gestartet werden: {e}", e=e)) from None

    def _cleanup(self):
        for p in (getattr(self, "out", ""), getattr(self, "cancel_file", "")):
            try:
                os.remove(p)
            except OSError:
                pass
        try:
            os.rmdir(self.tmpdir)
        except OSError:
            pass

    def cancel(self):
        self.cancel_requested = True   # für den Verlauf: "abgebrochen" statt "fehlgeschlagen"
        try:
            open(self.cancel_file, "w").close()
        except OSError:
            pass

    def running(self):
        return self.proc.poll() is None

    def _exit_text(self, code):
        if code in EXIT_DENIED:
            return _("Ohne Administratorrechte lässt Linux keine Datenträger bearbeiten.")
        if code == 99:
            return _("Der Helfer wurde verändert – aus Sicherheitsgründen nicht gestartet. Bitte das Programm neu "
                     "herunterladen.")
        if code == 98:   # _START: kein Ordner, in dem root Programme ausführen darf, oder die Kopie des Helfers scheiterte
            return _("Der Helfer konnte nicht in einen geschützten Ordner kopiert werden – nicht gestartet. In /var/lib, /var/tmp, "
                     "/root, /tmp oder /run muss Platz frei und das Ausführen von Programmen erlaubt sein (nicht „noexec“).")
        if code == 10:
            return _("Der Helfer konnte seine Ergebnisdatei nicht anlegen (Code {code}).", code=code)
        return _("Der Helfer wurde unerwartet beendet (Code {code}).", code=code)

    def follow(self, on_progress):
        """Bis zum Ende mitlesen; liefert (ok, meldung, json)"""
        pos, result, last_change = 0, None, time.time()
        stalled = False
        try:
            while result is None:
                alive = self.running()
                try:
                    with open(self.out, "rb") as f:
                        f.seek(pos)
                        data = f.read()
                except OSError:
                    data = b""
                end = data.rfind(b"\n") + 1
                pos += end
                if end:
                    last_change = time.time()
                # nur an \n trennen - splitlines() trennte auch an U+2028 & Co. mitten in einer Meldung
                for line in data[:end].decode("utf-8", "replace").replace("\r\n", "\n").rstrip("\n").split("\n"):
                    parts = line.split("\t")
                    if parts[0] == "P" and len(parts) >= 3:
                        try:
                            on_progress(int(parts[1]), parts[2])
                        except ValueError:
                            pass
                    elif parts[0] == "R" and len(parts) >= 4:
                        try:
                            info = json.loads(parts[3])
                        except ValueError:
                            info = {}
                        result = (parts[1] == "1", parts[2], info if isinstance(info, dict) else {})
                if result is None and not alive:
                    result = (False, self._exit_text(self.proc.returncode), {})
                elif result is None and time.time() - last_change > self.STALL_S:
                    # pkexec läuft als root - beenden darf ihn nur er selbst: abbrechen lassen und warten, bis er sich
                    # wirklich beendet; sonst schriebe er womöglich weiter, während schon ein neuer Auftrag läuft
                    from pc_common import wait_stopped
                    self.cancel()
                    self.cancel_requested = False   # hängt: "fehlgeschlagen", nicht "abgebrochen"
                    result = (False, wait_stopped(self, on_progress, self.STOP_WAIT_S), {})
                    stalled = True
                elif result is None:
                    time.sleep(0.3)
        finally:
            try:   # nach einem regulären Ende länger warten, bevor er als "läuft noch" gilt (wie unter Windows)
                self.proc.wait(timeout=5 if stalled else 60)
            except subprocess.TimeoutExpired:
                pass
            if self.running():   # endet nicht: Abbruch-Datei liegen lassen, bis er sich beendet (pc_common.linger)
                from pc_common import linger
                linger(self, self._cleanup)
            else:
                self._cleanup()
        return result
