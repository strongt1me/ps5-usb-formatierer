"""Anleitung (usb_format/web/help.html, mit "Hilfe bei Problemen") als PDF je Sprache der App. tools/release.py hängt
sie an jedes Release; die CI erzeugt sie zur Probe.

    python tools/guide_pdf.py <ordner> [sprache ...]      ohne Sprache: alle fünf

Gedruckt wird mit einem Chromium-Browser ohne Fenster: Microsoft Edge (Windows), sonst Chrome/Chromium (auch der von
Playwright); USBFMT_BROWSER gibt ihn fest vor. Jede Sprache bekommt eine eigene Kopie der Hilfe: nur ihr Teil, alle
Fragen aufgeklappt.
"""
import glob
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HELP = os.path.join(ROOT, "usb_format", "web", "help.html")
LANGS = ("de", "en", "it", "es", "fr")
NAME = "USB-Formatierer-Guide-{}.pdf"


def names(langs=LANGS):
    return [NAME.format(lang) for lang in langs]


def browser():
    """Pfad eines Chromium-Browsers, der ohne Fenster als PDF drucken kann, sonst None"""
    if os.environ.get("USBFMT_BROWSER"):
        return os.environ["USBFMT_BROWSER"]
    cands = []
    for base in (os.environ.get("ProgramFiles(x86)"), os.environ.get("ProgramFiles"), os.environ.get("LOCALAPPDATA")):
        if base:
            cands += [os.path.join(base, "Microsoft", "Edge", "Application", "msedge.exe"),
                      os.path.join(base, "Google", "Chrome", "Application", "chrome.exe")]
    for n in ("microsoft-edge", "google-chrome", "chromium", "chromium-browser"):
        if shutil.which(n):
            cands.append(shutil.which(n))
    cands += sorted(glob.glob(os.path.expanduser("~/.cache/ms-playwright/chromium-*/chrome-linux*/chrome")), reverse=True)
    return next((c for c in cands if os.path.isfile(c)), None)


def single(html, lang):
    """help.html nur mit der Sprache lang: die anderen Teile entfernt, ihrer sichtbar, alle Fragen (details) offen"""
    arts = list(re.finditer(r'(?s)<article\b[^>]*\bdata-l="([a-z]{2})"[^>]*>.*?</article>', html))
    if sorted(m.group(1) for m in arts) != sorted(LANGS):
        raise ValueError("help.html: erwartet je ein <article data-l=…> für " + ", ".join(LANGS))
    m = next(a for a in arts if a.group(1) == lang)
    t = re.search(r'data-title="([^"]*)"', m.group(0))
    if not t:
        raise ValueError(f'help.html: <article data-l="{lang}"> ohne data-title')
    title = t.group(1)
    art = re.sub(r"^<article\b[^>]*>", lambda t: re.sub(r'\s*class="[^"]*"', "", t.group(0)).replace(
        "<article", '<article class="on"', 1), m.group(0))
    art = re.sub(r"<details(?![^>]*\bopen\b)", "<details open", art)
    out = html[:arts[0].start()] + art + html[arts[-1].end():]
    out = re.sub(r'<html lang="[a-z]*" data-default-lang="[a-z]*">', f'<html lang="{lang}" data-default-lang="{lang}">', out,
                 count=1)
    out = re.sub(r"<title>[^<]*</title>", lambda _m: f"<title>{title}</title>", out, count=1)
    if f'data-default-lang="{lang}"' not in out:
        raise ValueError("help.html: <html lang=… data-default-lang=…> nicht gefunden")
    return out


def pages(data):
    return len(re.findall(rb"/Type\s*/Page(?![a-zA-Z])", data))


def build(out_dir, langs=LANGS, exe=None):
    """PDFs der Anleitung nach out_dir; Rückgabe: ihre Pfade. ValueError/RuntimeError, wenn etwas nicht stimmt."""
    exe = exe or browser()
    if not exe:
        raise RuntimeError("kein Browser zum Drucken (Edge, Chrome oder Chromium; USBFMT_BROWSER)")
    with open(HELP, encoding="utf-8") as f:
        html = f.read()
    os.makedirs(out_dir, exist_ok=True)
    work = tempfile.mkdtemp(prefix="usbfmt-guide-")
    made = []
    try:
        for lang in langs:
            src = os.path.join(work, f"help-{lang}.html")
            with open(src, "w", encoding="utf-8", newline="\n") as f:
                f.write(single(html, lang))
            pdf = os.path.abspath(os.path.join(out_dir, NAME.format(lang)))
            if os.path.exists(pdf):
                os.remove(pdf)
            cmd = [exe, "--headless=new", "--disable-gpu", "--no-first-run", "--no-default-browser-check",
                   "--disable-extensions", "--disable-sync", f"--user-data-dir={os.path.join(work, 'profile-' + lang)}",
                   "--no-pdf-header-footer", "--print-to-pdf-no-header", "--run-all-compositor-stages-before-draw",
                   "--virtual-time-budget=10000", f"--print-to-pdf={pdf}", pathlib.Path(src).as_uri()]
            # ohne Sandbox: als root startet Chromium sonst nicht, und die GitHub-Runner (Ubuntu 24.04) verbieten die
            # Benutzer-Namensräume, die sie braucht (Edge bricht dort mit "msedge-sandbox ... mode 4755" ab). Gedruckt
            # wird nur die eigene, lokale Hilfe ohne Netz.
            if sys.platform.startswith("linux") and (os.geteuid() == 0 or os.environ.get("GITHUB_ACTIONS") == "true"):
                cmd.insert(1, "--no-sandbox")
            r = subprocess.run(cmd, capture_output=True, text=True, errors="replace", timeout=300)
            data = open(pdf, "rb").read() if os.path.isfile(pdf) else b""
            if not data.startswith(b"%PDF") or len(data) < 20000:
                raise RuntimeError(f"{NAME.format(lang)}: kein brauchbares PDF ({len(data)} Bytes, Exit {r.returncode}) "
                                   + (r.stderr or "")[-500:])
            n = pages(data)
            if n and n < 3:
                raise RuntimeError(f"{NAME.format(lang)}: nur {n} Seite(n) - fehlt Inhalt?")
            print(f"{NAME.format(lang)}: {n or '?'} Seiten, {len(data) / 1e3:.0f} KB")
            made.append(pdf)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return made


if __name__ == "__main__":
    if len(sys.argv) < 2 or sys.argv[1].startswith("-"):
        print(__doc__)
        sys.exit(2)
    bad = [x for x in sys.argv[2:] if x not in LANGS]
    if bad:
        print("unbekannte Sprache:", ", ".join(bad), "- möglich:", ", ".join(LANGS))
        sys.exit(2)
    try:
        build(sys.argv[1], tuple(sys.argv[2:]) or LANGS)
    except (RuntimeError, ValueError, OSError, subprocess.TimeoutExpired) as e:
        print("FEHLER:", e)
        sys.exit(1)
