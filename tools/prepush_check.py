"""Pre-Push-Prüfung (.githooks/pre-push): Ein Push nach main darf VERSION nicht vor dem Release-Commit erhöhen.
Die neue Version kommt mit release.py --publish in einem Commit zusammen mit dem geschnittenen Changelog; vorher gepusht
scheitern in der CI die Changelog- und ELF-Versionsprüfungen, und alle Schritte danach fallen aus (so bei 2.6.81).

Git ruft den Hook mit Zeilen "<lokale ref> <lokaler sha> <entfernte ref> <entfernter sha>" auf stdin auf.
Einrichten (einmal je Klon): git config core.hooksPath .githooks"""
import re
import subprocess
import sys

ZERO = "0" * 40


def show(sha, path):
    r = subprocess.run(["git", "show", f"{sha}:{path}"], capture_output=True, text=True, encoding="utf-8")
    return r.stdout if r.returncode == 0 else None


def problem(sha):
    """Fehlertext für den Stand sha oder None"""
    version, log = show(sha, "VERSION"), show(sha, "CHANGELOG.md")
    if version is None or log is None:
        return None
    m = re.search(r"^## \[(\d+\.\d+\.\d+)\]", log, re.M)
    if m and m.group(1) != version.strip():
        return (f"VERSION sagt {version.strip()}, die neueste Version im Changelog ist {m.group(1)}. Die neue Version "
                "gehört in den Release-Commit (python tools/release.py X.Y.Z --publish ...) - den Versionssprung bis "
                "dahin nicht einchecken (git checkout HEAD -- VERSION README*.md usb_format/app/sce_sys/param.json).")
    return None


def main():
    sys.stderr.reconfigure(encoding="utf-8")   # Git zeigt die Meldung als UTF-8 an (sonst verstümmelte Umlaute)
    bad = 0
    for line in sys.stdin:
        parts = line.split()
        if len(parts) != 4 or parts[2] != "refs/heads/main" or parts[1] == ZERO:
            continue
        err = problem(parts[1])
        if err:
            print(f"Push nach main abgelehnt ({parts[1][:10]}): {err}", file=sys.stderr)
            bad = 1
    return bad


if __name__ == "__main__":
    sys.exit(main())
