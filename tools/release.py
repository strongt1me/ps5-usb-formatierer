"""Release in einem Ablauf (unter Windows mit WSL): Version anheben, ELF/App/Dump und Helfer bauen, Version prüfen,
README-Bilder erneuern - und erst mit --publish einchecken, taggen, hochladen und das GitHub-Release anlegen.

    python tools/release.py 2.5.12                       vorbereiten (Version, Bauen, Prüfen, Bilder), nichts einchecken
    python tools/release.py 2.5.12 --title "Kurztext" --publish --skip-build --skip-images
                                                         danach: Changelog schneiden, Commit, Tag, Push, Release mit
                                                         ELF, Kachel-ZIP und payload-manager.json

Veröffentlicht wird nur, wenn der Stand davor (HEAD) auf origin/main liegt und seine Push-Läufe "Windows" und "Linux"
grün sind (--no-ci-check übergeht das bewusst); mit --skip-build müssen ELF und App jünger sein als ihre Quellen.
Bricht ein Lauf nach dem Tag ab, holt derselbe Aufruf noch einmal Push und GitHub-Release nach.

Die Änderungen stehen vorher im Abschnitt "Unreleased" von CHANGELOG.md und "Unveröffentlicht" von CHANGELOG.de.md
(tools/changelog.py prüft beide). Beim Veröffentlichen werden sie zur neuen Version; der Text des GitHub-Releases entsteht
daraus (englisch, Deutsch aufklappbar) samt Abschnitt "Aktualisieren" - --notes fügt nur freien Zusatztext ein.
payload-manager.json (Quelle für den Payload Manager) entsteht dabei mit Adresse, Version, Datum und Prüfsumme der
neuen ELF und hängt am Release - ebenso die Anleitung als PDF je Sprache (tools/guide_pdf.py, aus der aktuellen Hilfe).

Die Windows-Programme und die Linux-Fassungen (Archive und AppImages, x86_64 und aarch64) baut und hängt die CI an
das Release (release: published), danach die SHA256SUMS (checksums.yml). Die eigene PS5 danach mit
tools/ps5_deploy.py update (und tile) auf denselben Stand bringen.
Voraussetzungen: WSL-Distribution Ubuntu-26.04 (sonst USBFMT_WSL_DISTRO) mit LLVM 21 und dem ps5-payload-sdk
(PS5_PAYLOAD_SDK, sonst ~/ps5-build/sdk1442/ps5-payload-sdk - 0.52 mit dem Startcode des Original-SDK, usb_format/tools/build_sdk_fix.sh), PowerShell 7 (pwsh) und .NET-10-SDK für den Dump, Python
mit Pillow, Microsoft Edge für die Bilder der Weboberfläche, gh (angemeldet) zum Veröffentlichen.
Nie gleichzeitig mit den Host-Tests laufen lassen: beide brauchen Port 8190."""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.request
import zipfile

import changelog   # tools/changelog.py
import guide_pdf   # tools/guide_pdf.py
import hidden_desktop   # tools/hidden_desktop.py

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
USB = os.path.join(ROOT, "usb_format")
READMES = ["README.md", "README.de.md", "README.it.md", "README.es.md", "README.fr.md"]
REPO = "strongt1me/ps5-usb-formatierer"
LANGS = ("de", "en", "it", "es", "fr")
DEFAULT_SDK = "$HOME/ps5-build/sdk1442/ps5-payload-sdk"   # v0.52 + FW 14.42 und 3 Korrekturen (build_sdk_fix.sh) = Original-SDK dfcd88c, FW 1.00 bis 14.42
WSL_DISTRO = os.environ.get("USBFMT_WSL_DISTRO", "Ubuntu-26.04")   # nicht die Standard-Distribution: die kann eine andere sein
ELF_MAX = 8 * 1024 * 1024


def step(text):
    print(f"\n== {text}", flush=True)


def fail(text):
    print(f"FEHLER: {text}", file=sys.stderr)
    sys.exit(1)


def run(cmd, cwd=ROOT, check=True, capture=False):
    r = subprocess.run(cmd, cwd=cwd, text=True, encoding="utf-8", errors="replace",
                       stdout=subprocess.PIPE if capture else None, stderr=subprocess.STDOUT if capture else None)
    if check and r.returncode:
        if capture:
            print(r.stdout[-3000:])
        fail(f"{' '.join(cmd)} endete mit {r.returncode}")
    return r.stdout if capture else r.returncode


def wsl_path(p):
    p = os.path.abspath(p)
    return "/mnt/" + p[0].lower() + p[2:].replace("\\", "/")


def wsl(script, check=True, capture=False):
    return run(["wsl", "-d", WSL_DISTRO, "-e", "bash", "-lc", script], check=check, capture=capture)


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def write(path, text):
    """schreiben - mit kurzen Wiederholungen: Virenscanner/Indexdienst sperren frisch geänderte Dateien manchmal kurz"""
    for attempt in range(6):
        try:
            with open(path, "w", encoding="utf-8", newline="\n") as f:
                f.write(text)
            return
        except OSError:
            if attempt == 5:
                raise
            time.sleep(0.5)


def content_version(v):
    """2.5.12 -> 02.005.012 (contentVersion der App-Kachel)"""
    a, b, c = (int(x) for x in v.split("."))
    return f"{a:02d}.{b:03d}.{c:03d}"


# ------------------------------------------------------------------ Schritte

def preflight(version, publish):
    """Rückgabe: True, wenn ein abgebrochener Lauf wieder aufgesetzt wird (Tag liegt schon auf HEAD, GitHub-Release fehlt)"""
    step("Vorprüfung")
    if not re.fullmatch(r"\d+\.\d+\.\d+", version):
        fail("Version bitte als X.Y.Z angeben")
    branch = run(["git", "rev-parse", "--abbrev-ref", "HEAD"], capture=True).strip()
    if branch != "main":
        fail(f"nicht auf main (sondern {branch})")
    tag = "v" + version
    resume = False
    if run(["git", "tag", "-l", tag], capture=True).strip():
        # ein früherer Lauf kann nach dem Tag abgebrochen sein (Push oder Release gescheitert): dann nur nachholen
        head = run(["git", "rev-parse", "HEAD"], capture=True).strip()
        on_head = run(["git", "rev-parse", tag + "^{commit}"], capture=True).strip() == head
        if not publish or not on_head:
            fail(f"Tag {tag} gibt es schon" + ("" if on_head else " (und er liegt nicht auf HEAD)"))
        if not shutil.which("gh"):
            fail("gh (GitHub CLI) fehlt")
        r = subprocess.run(["gh", "release", "view", tag, "--repo", REPO], capture_output=True, text=True, encoding="utf-8",
                           errors="replace")
        if r.returncode == 0:
            fail(f"Tag {tag} und das GitHub-Release gibt es schon - nichts nachzuholen (Dateien prüfen: --check)")
        if "not found" not in (r.stderr or "").lower():
            fail(f"gh release view {tag}: {(r.stderr or '').strip()}")
        resume = True
        print(f"Tag {tag} liegt schon auf HEAD, das GitHub-Release fehlt - Push und Release werden nachgeholt")
    old = read(os.path.join(ROOT, "VERSION")).strip()
    if old != version:   # beim ersten Lauf muss alles eingecheckt sein - danach liegen die eigenen Änderungen an
        if run(["git", "status", "--porcelain"], capture=True).strip():
            fail("Arbeitskopie nicht sauber - erst einchecken oder wegräumen")
        if tuple(map(int, version.split("."))) <= tuple(map(int, old.split("."))):
            fail(f"{version} ist nicht neuer als {old}")
    if publish and not shutil.which("gh"):
        fail("gh (GitHub CLI) fehlt")
    if publish and not guide_pdf.browser():
        fail("kein Browser für die Anleitung als PDF (Edge, Chrome oder Chromium; USBFMT_BROWSER)")
    if publish:
        run(["git", "fetch", "-q", "origin", "main"])
        behind = run(["git", "rev-list", "--count", "HEAD..origin/main"], capture=True).strip()
        if behind not in ("", "0"):
            fail(f"origin/main ist {behind} Commit(s) weiter - erst holen (git pull), sonst scheitert der Push nach dem Tag")
    print(f"main, {old} -> {version}")
    return resume


# Push-Läufe, die vor dem Veröffentlichen grün sein müssen (Namen wie in .github/workflows/*.yml)
CI_WORKFLOWS = ("Windows", "Linux")


def push_runs(sha):
    """jeweils der neueste Push-Lauf je Workflow aus CI_WORKFLOWS zu einem Commit (None: keiner)"""
    runs = gh_json(["run", "list", "--repo", REPO, "--commit", sha, "--event", "push", "--limit", "50",
                    "--json", "databaseId,workflowName,status,conclusion,event,createdAt"]) or []
    newest = {}
    for r in runs:
        if r.get("event") != "push" or r.get("workflowName") not in CI_WORKFLOWS:
            continue
        if r["workflowName"] not in newest or r["createdAt"] > newest[r["workflowName"]]["createdAt"]:
            newest[r["workflowName"]] = r
    return {w: newest.get(w) for w in CI_WORKFLOWS}


def run_problems(state):
    """die nicht grünen Läufe als Text (leer: alle erfolgreich abgeschlossen)"""
    out = []
    for w, r in state.items():
        if not r:
            out.append(f"{w}: kein Push-Lauf zu diesem Commit")
        elif r["status"] != "completed":
            out.append(f"{w}: läuft noch ({r['status']})")
        elif r["conclusion"] != "success":
            out.append(f"{w}: {r['conclusion']} (Log: gh run view {r['databaseId']} --log-failed --repo {REPO})")
    return out


def ci_check(sha):
    """vor dem Veröffentlichen: der Stand ist auf origin/main gepusht und seine Push-Läufe sind grün"""
    step(f"CI zum Stand {sha[:10]}")
    if subprocess.run(["git", "merge-base", "--is-ancestor", sha, "origin/main"], cwd=ROOT).returncode:
        fail(f"{sha[:10]} ist nicht auf origin/main gepusht - erst pushen und die Läufe {' und '.join(CI_WORKFLOWS)} "
             "abwarten (oder bewusst --no-ci-check)")
    try:
        problems = run_problems(push_runs(sha))
    except RuntimeError as e:
        fail(f"CI-Läufe nicht abfragbar: {e}")
    if problems:
        fail(f"CI zu {sha[:10]} nicht grün: " + "; ".join(problems) + " - abwarten bzw. beheben (oder bewusst --no-ci-check)")
    print(f"{' und '.join(CI_WORKFLOWS)}: erfolgreich")


# was ELF und App bestimmt (relativ zu usb_format; True: mit Unterordnern). src/win, src/pc und src/linux gehören zu den
# PC-Helfern, nicht zur ELF - der Windows-Helfer schreibt beim Bauen src/win/mke2fs_hash.h neu.
BUILD_INPUTS = (("src", True), ("web", False), ("i18n", False), ("third_party", True), ("Makefile", False))
NOT_ELF = (os.path.join("src", "win"), os.path.join("src", "pc"), os.path.join("src", "linux"))


def check_build_current():
    """--skip-build beim Veröffentlichen: usb_format.elf und app/eboot.bin dürfen nicht älter sein als ihre Quellen"""
    step("Gebaute ELF und App aktuell?")
    outs = [os.path.join(USB, "usb_format.elf"), os.path.join(USB, "app", "eboot.bin")]
    missing = [os.path.relpath(p, USB) for p in outs if not os.path.isfile(p)]
    if missing:
        fail("fehlt: " + ", ".join(missing) + " - ohne --skip-build veröffentlichen (dann wird gebaut)")
    built = min(os.path.getmtime(p) for p in outs)
    paths = []
    for name, deep in BUILD_INPUTS:
        p = os.path.join(USB, name)
        if os.path.isfile(p):
            paths.append(p)
        elif deep:
            paths += [os.path.join(b, f) for b, _d, fs in os.walk(p) for f in fs]
        elif os.path.isdir(p):
            paths += [os.path.join(p, f) for f in os.listdir(p) if os.path.isfile(os.path.join(p, f))]
    paths = [p for p in paths if not os.path.relpath(p, USB).startswith(NOT_ELF)]
    newer = sorted(os.path.relpath(p, USB) for p in paths if os.path.getmtime(p) > built)
    if newer:
        fail(f"usb_format.elf/app/eboot.bin sind älter als {len(newer)} Quelldatei(en), z. B. " + ", ".join(newer[:6]) +
             " - ohne --skip-build veröffentlichen (dann wird neu gebaut)")
    print(f"ELF und App jünger als alle {len(paths)} Quelldateien")


def bump(version):
    step(f"Version {version} eintragen")
    write(os.path.join(ROOT, "VERSION"), version + "\n")
    for name in READMES:
        p = os.path.join(ROOT, name)
        t, n = re.subn(r"(img\.shields\.io/badge/[^)\s]*?-)\d+\.\d+\.\d+(-[0-9a-f]{6})", rf"\g<1>{version}\g<2>", read(p))
        if n != 1:
            fail(f"{name}: Versions-Abzeichen nicht eindeutig gefunden ({n})")
        write(p, t)
    p = os.path.join(USB, "app", "sce_sys", "param.json")
    t, n = re.subn(r'("contentVersion"\s*:\s*")[\d.]+(")', rf"\g<1>{content_version(version)}\g<2>", read(p))
    if n != 1:
        fail("param.json: contentVersion nicht gefunden")
    write(p, t)
    print("VERSION, 5 READMEs, app/sce_sys/param.json")


def build(version):
    step("PS5-Formatierer (ELF) und App bauen (WSL)")
    sdk = os.environ.get("PS5_PAYLOAD_SDK", DEFAULT_SDK)
    if not wsl(f'[ -f "{sdk}/target/include/stdio.h" ] && [ -f "{sdk}/target/lib/crt1.o" ] && echo ja', capture=True,
               check=False).strip().endswith("ja"):
        fail(f"ps5-payload-sdk fehlt oder ist unvollständig (WSL-Distribution {WSL_DISTRO}, {sdk}) - andere Distribution "
             "über USBFMT_WSL_DISTRO, anderer Ordner über PS5_PAYLOAD_SDK")
    # immer von vorn: das Makefile kennt die Fremd-Header nicht als Abhängigkeit - nie alte Objekte in der Release-ELF
    wsl(f'cd "{wsl_path(USB)}" && make PS5_PAYLOAD_SDK="{sdk}" clean && make PS5_PAYLOAD_SDK="{sdk}" all app')
    elf = os.path.join(USB, "usb_format.elf")
    data = open(elf, "rb").read()
    if len(data) > ELF_MAX:
        fail(f"usb_format.elf ist {len(data)} Bytes groß (höchstens 8 MB)")
    if version.encode() not in data:
        fail("usb_format.elf enthält die neue Version nicht")
    print(f"usb_format.elf {len(data) / 1e6:.2f} MB")
    step("Dump-Ordner PPSA86920")
    run(["pwsh", "-NoProfile", "-File", os.path.join(USB, "dump", "build.ps1")])
    step("Windows-Helfer")
    run(["pwsh", "-NoProfile", "-File", os.path.join(ROOT, "windows", "build_helper.ps1")])
    step("Version über /api/info prüfen")
    out = wsl(f'cd "{wsl_path(USB)}" && bash test/format_settings_test.sh', capture=True, check=False)
    if f"Version {version}" not in out or "FEHLER" in out:
        print(out[-2000:])
        fail("format_settings_test")
    print(f"/api/info meldet {version}")


def linux_ui():
    """Oberflächentest der Linux-Fassung in WSL unter Xvfb (unsichtbar, wie in der CI) - vor dem Tag: ein Fehler hier
    ließe sonst erst die CI scheitern und das Release ohne Linux-Dateien zurück (so geschehen bei 2.6.57)"""
    step("Linux-Oberfläche (Xvfb)")
    if not wsl('command -v xvfb-run >/dev/null && python3 -c "import tkinter" 2>/dev/null && echo ja', capture=True,
               check=False).strip().endswith("ja"):
        fail(f"kein Xvfb bzw. tkinter in WSL (wsl -d {WSL_DISTRO} sudo apt-get install -y xvfb python3-tk) - mit --skip-ui-test "
             "überspringen, wenn das gewollt ist")
    out = wsl(f'cd "{wsl_path(USB)}" && bash src/linux/build.sh /tmp/usbfmt_linux_test -DUSBFMT_TEST >/dev/null && '
              f'mkdir -p /tmp/usbfmt_ui_shots && cd .. && timeout 900 xvfb-run -a -s "-screen 0 1600x1200x24" '
              f'python3 windows/tests/linux_ui_test.py /tmp/usbfmt_linux_test /tmp/usbfmt_ui_shots 2>&1 | tail -15',
              capture=True, check=False)
    # genau prüfen: "10 fehlgeschlagen" enthält auch "0 fehlgeschlagen"
    m = re.search(r"^(\d+) bestanden, (\d+) fehlgeschlagen\s*$", out, re.M)
    if not m or int(m.group(2)) or not int(m.group(1)):
        print(out[-3000:])
        fail("Linux-Oberflächentest")
    print(next((ln for ln in out.splitlines() if "bestanden" in ln), "bestanden"))


def images():
    step("README-Bilder")
    tools = os.path.join(ROOT, "tools", "readme")
    raw = os.path.join(tempfile.gettempdir(), "usbfmt_readme_raw")
    os.makedirs(raw, exist_ok=True)
    wsl(f'bash "{wsl_path(os.path.join(tools, "preview_server.sh"))}"')
    proxy = subprocess.Popen([sys.executable, "-I", os.path.join(tools, "readme_proxy.py")])
    try:
        for _ in range(50):
            try:
                with urllib.request.urlopen("http://127.0.0.1:8095/api/info", timeout=2) as r:
                    print("Testserver:", json.loads(r.read())["version"])
                    break
            except OSError:
                time.sleep(0.2)
        else:
            fail("Vorschau-Proxy antwortet nicht")
        run(["pwsh", "-NoProfile", "-File", os.path.join(tools, "readme_web_shots.ps1"), "-Out", raw])
        for lang in LANGS:   # Fenster auf einem unsichtbaren Desktop: nichts geht über den Bildschirm
            log = os.path.join(raw, f"win_shots_{lang}.log")
            code = hidden_desktop.run([sys.executable, os.path.join(tools, "readme_win_shots.py"), lang, raw], log)
            print(read(log).rstrip())
            if code:
                fail(f"Fensterbilder {lang} (Exit {code})")
        run([sys.executable, os.path.join(tools, "readme_images.py"), raw])
    finally:
        proxy.terminate()
        try:
            req = urllib.request.Request("http://127.0.0.1:8190/api/quit", data=b'{"from":"release"}',
                                         headers={"Content-Type": "application/json"})
            urllib.request.urlopen(req, timeout=5).close()
        except OSError:
            pass


def package(version, out):
    """Release-Dateien: PPSA86920.zip (Dump-Ordner, passend zur gebauten App), usb_format.elf und die Anleitung als PDF
    je Sprache (aus der aktuellen Hilfe) - in dieser Reihenfolge"""
    dump = os.path.join(USB, "dump", "out", "PPSA86920")
    sha = lambda p: hashlib.sha256(open(p, "rb").read()).hexdigest()  # noqa: E731
    if sha(os.path.join(dump, "eboot.bin")) != sha(os.path.join(USB, "app", "eboot.bin")):
        fail("Dump-Ordner passt nicht zur gebauten App (eboot.bin) - ohne --skip-build neu bauen")
    # die Kachel startet die in eboot.bin eingebettete ELF: sie muss die sein, die als Release-Datei hochgeht (sonst startete
    # die Kachel z. B. nach einem "make all" ohne neue App eine ältere ELF mit demselben Versionstext)
    if open(os.path.join(USB, "usb_format.elf"), "rb").read() not in open(os.path.join(USB, "app", "eboot.bin"), "rb").read():
        fail("app/eboot.bin enthält nicht die aktuelle usb_format.elf - ohne --skip-build neu bauen")
    if f'"contentVersion": "{content_version(version)}"' not in read(os.path.join(dump, "sce_sys", "param.json")):
        fail("Dump-Ordner hat nicht die neue contentVersion")
    zpath = os.path.join(out, "PPSA86920.zip")
    with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED) as z:
        for base, _dirs, files in os.walk(dump):
            for f in sorted(files):
                p = os.path.join(base, f)
                z.write(p, "PPSA86920/" + os.path.relpath(p, dump).replace(os.sep, "/"))
    elf = os.path.join(out, "usb_format.elf")
    shutil.copy2(os.path.join(USB, "usb_format.elf"), elf)
    try:
        guides = guide_pdf.build(out)
    except (RuntimeError, ValueError, OSError, subprocess.TimeoutExpired) as e:
        fail(f"Anleitung als PDF: {e}")
    return [zpath, elf] + guides


def changelog_ready(version):
    """vor dem Veröffentlichen: beide Unveröffentlicht-Abschnitte (bzw. schon geschnittene Abschnitte der Version)
    gefüllt, mit denselben Rubriken"""
    de, en = changelog.unreleased("de", version), changelog.unreleased("en", version)
    if not de or not en:
        fail("Abschnitt „Unreleased“ in CHANGELOG.md bzw. „Unveröffentlicht“ in CHANGELOG.de.md ist leer - "
             "dort zuerst die Änderungen eintragen")
    kinds = lambda lang, s: [changelog.FILES[lang][2].index(k) for k, _ in s]  # noqa: E731
    if kinds("de", de) != kinds("en", en):
        fail("CHANGELOG.md und CHANGELOG.de.md: Unveröffentlicht hat nicht dieselben Rubriken")


PAYLOAD_MANAGER = "payload-manager.json"   # Quelle für den Payload Manager von itsPLK, hängt an jedem Release:
# https://github.com/strongt1me/ps5-usb-formatierer/releases/latest/download/payload-manager.json


def payload_manager_json(version, elf, date):
    """Inhalt von payload-manager.json: ELF mit fester Tag-Adresse, Version, Datum und SHA-256 der hochgeladenen Datei
    (der Payload Manager prüft jeden Download damit)"""
    item = {
        "id": "usb-formatierer",   # bleibt über Versionen gleich: Favoriten und Autoload hängen daran
        "name": "USB Formatter",
        "filename": "usb_format.elf",
        "url": f"https://github.com/{REPO}/releases/download/v{version}/usb_format.elf",
        "description": "Format USB sticks and drives directly on the PS5 (exFAT with 64 KB, ideal for ShadowMountPlus, "
                       "and all common file systems). Web interface with authenticity and speed tests, image backup and "
                       "game management.",
        "version": f"v{version}",
        "last_update": date,
        "category": "Utilities & Tools",
        "checksum": hashlib.sha256(elf).hexdigest(),
        "author": "strongt1me",
        "details_url": f"https://raw.githubusercontent.com/{REPO}/main/README.md",
        "source": f"https://github.com/{REPO}/releases",
    }
    return json.dumps({"name": "USB Formatter", "payloads": [item]}, indent=2, ensure_ascii=False) + "\n"


# was der Release-Commit enthalten darf - alles andere gehört in einen eigenen Commit davor
RELEASE_PATHS = ("VERSION", "README", "usb_format/app/sce_sys/param.json", "docs/images/", "CHANGELOG.md", "CHANGELOG.de.md")


def publish(version, title, notes, message, resume=False):
    """Rückgabe: SHA des Release-Commits. resume: Commit und Tag gibt es schon (abgebrochener Lauf) - nur Push und Release"""
    tag = "v" + version
    out = tempfile.mkdtemp(prefix="usbfmt-release-")
    tagged, done = resume, False
    try:
        # erst alles prüfen, dann einchecken: ein öffentlicher Tag ohne Release ließe sich nicht einfach wiederholen
        step("Release-Dateien prüfen")
        files = package(version, out)
        elf = open(os.path.join(USB, "usb_format.elf"), "rb").read()
        if version.encode() not in elf or len(elf) > ELF_MAX:
            fail("usb_format.elf hat nicht die neue Version oder ist zu groß - ohne --skip-build neu bauen")
        if subprocess.run(["gh", "auth", "status"], capture_output=True).returncode:
            fail("gh ist nicht angemeldet (gh auth login)")
        changed = [line[3:] for line in run(["git", "status", "--porcelain"], capture=True).splitlines() if line]
        if resume and changed:
            fail("Arbeitskopie nicht sauber - beim Nachholen kommt nichts mehr in den Release-Commit: " + ", ".join(changed))
        stray = [p for p in changed if not p.strip('"').startswith(RELEASE_PATHS)]
        if stray:
            fail("nicht zum Release gehörende Änderungen - erst einchecken oder wegräumen: " + ", ".join(stray))
        print(f"{len(files)} Dateien, ELF {len(elf) / 1e6:.2f} MB, gh angemeldet")
        step("Changelog")
        body = os.path.join(out, "notes.md")
        write(body, changelog.release_body(version, read(notes) if notes else ""))   # geht auch nach dem Schneiden
        if resume:
            date = run(["git", "log", "-1", "--format=%cs", tag], capture=True).strip()   # Datum des Release-Commits
            print(f"Changelog schon geschnitten ({version}, {date})")
        else:
            date = time.strftime("%Y-%m-%d")
            for lang in changelog.FILES:
                write(changelog.path(lang), changelog.cut(lang, version, date))
            errors = changelog.check()
            if errors:
                fail("Changelog nach dem Eintragen fehlerhaft: " + "; ".join(errors))
            print(f"Unveröffentlicht -> {version} ({date}) in CHANGELOG.md und CHANGELOG.de.md")
        pm = os.path.join(out, PAYLOAD_MANAGER)
        write(pm, payload_manager_json(version, open(files[1], "rb").read(), date))
        files.append(pm)
        if resume:
            step("Push (Commit und Tag gibt es schon)")
        else:
            step("Einchecken, Tag, Push")
            run(["git", "add", "-A"])
            if message:
                run(["git", "commit", "-q", "--allow-empty", "-F", message])
            else:
                run(["git", "commit", "-q", "--allow-empty", "-m", f"{version}: {title}"])
            run(["git", "tag", tag])
            tagged = True
        # main und Tag in einem Schritt: entweder beide auf GitHub oder keiner (schon gepusht: nichts zu tun)
        run(["git", "push", "--atomic", "-q", "origin", "main", tag])
        step("GitHub-Release")
        run(["gh", "release", "create", tag, "--repo", REPO, "--title", f"USB Formatter {version}",
             "--notes-file", body, *files])
        done = True
    finally:
        if tagged and not done:
            # nach dem Tag: Release-Text und payload-manager.json behalten - ein erneuter Aufruf holt das Release nach
            print(f"\nAbbruch nach dem Tag {tag} - Release-Dateien bleiben in {out} (notes.md, {PAYLOAD_MANAGER}). "
                  "Derselbe Aufruf noch einmal - mit --skip-build --skip-images, damit die Arbeitskopie sauber bleibt - "
                  "holt Push und GitHub-Release nach.", file=sys.stderr)
        else:
            shutil.rmtree(out, ignore_errors=True)
    print("Die CI baut jetzt die Windows-Programme und die Linux-Fassungen und hängt sie an das Release.")
    print("PS5 aktualisieren: python tools/ps5_deploy.py update --host <ps5> (danach ggf. tile)")
    return run(["git", "rev-parse", "HEAD"], capture=True).strip()


# Dateien, die nach den CI-Läufen am Release hängen müssen
EXPECTED_ASSETS = ["usb_format.elf", "PPSA86920.zip", PAYLOAD_MANAGER, "SHA256SUMS", "PS5-USB-Formatierer.exe", "USB-Formatierer.exe"] + [
    f"{n}-{a}.AppImage{z}" for n in ("PS5-USB-Formatierer", "USB-Formatierer") for a in ("x86_64", "aarch64")
    for z in ("", ".zsync")] + [
    f"{n}-linux-{a}.tar.gz" for n in ("PS5-USB-Formatierer", "USB-Formatierer") for a in ("x86_64", "aarch64")] + guide_pdf.names()


def gh_json(args):
    r = subprocess.run(["gh", *args], capture_output=True, text=True, encoding="utf-8")
    if r.returncode:
        raise RuntimeError(r.stderr.strip() or "gh fehlgeschlagen")
    return json.loads(r.stdout or "null")


def wait_release(version, timeout=40 * 60, retries=2):
    """Wartet auf die Release-Läufe der CI, startet einen gescheiterten höchstens `retries`-mal neu (meist ein Netzfehler beim
    Laden von Quellen) und vergleicht danach die angehängten Dateien mit EXPECTED_ASSETS. Rückgabe: True, wenn alles da ist."""
    tag = "v" + version
    step(f"CI-Läufe zu {tag} abwarten")
    end, tries = time.time() + timeout, {}
    while time.time() < end:
        runs = [r for r in gh_json(["run", "list", "--repo", REPO, "--event", "release", "--limit", "20", "--json",
                                    "databaseId,status,conclusion,workflowName,headBranch"]) if r["headBranch"] == tag]
        if runs and all(r["status"] == "completed" for r in runs):
            bad = [r for r in runs if r["conclusion"] != "success"]
            if not bad:
                break
            for r in bad:
                n = tries.get(r["databaseId"], 0)
                if n >= retries:
                    print(f"{r['workflowName']}: nach {retries} Neustarts weiter fehlgeschlagen - Log: gh run view {r['databaseId']} --log-failed")
                    return False
                tries[r["databaseId"]] = n + 1
                print(f"{r['workflowName']}: fehlgeschlagen - Neustart {n + 1}/{retries}")
                run(["gh", "run", "rerun", str(r["databaseId"]), "--failed", "--repo", REPO])
        time.sleep(30)
    else:
        print("Zeitüberschreitung beim Warten auf die CI")
        return False
    for _ in range(30):   # Prüfsummen-Lauf (workflow_run) nach den Bau-Läufen abwarten: SHA256SUMS muss alle Dateien nennen
        have = {a["name"] for a in gh_json(["release", "view", tag, "--repo", REPO, "--json", "assets"])["assets"]}
        missing = [n for n in EXPECTED_ASSETS if n not in have]
        listed = set()
        if "SHA256SUMS" in have:
            r = subprocess.run(["gh", "release", "download", tag, "--repo", REPO, "-p", "SHA256SUMS", "-O", "-"],
                               capture_output=True, text=True, encoding="utf-8")
            sums = {ln.split("  ", 1)[1].strip(): ln.split("  ", 1)[0] for ln in r.stdout.splitlines() if "  " in ln}
            listed = set(sums)
        unlisted = [n for n in EXPECTED_ASSETS if n != "SHA256SUMS" and n not in listed]
        if not missing and not unlisted:
            break
        time.sleep(20)
    if missing:
        print("Am Release fehlen: " + ", ".join(missing))
        return False
    if unlisted:
        print("SHA256SUMS nennt nicht: " + ", ".join(unlisted))
        return False
    print(f"Alle {len(EXPECTED_ASSETS)} erwarteten Dateien hängen am Release.")
    r = subprocess.run(["gh", "release", "download", tag, "--repo", REPO, "-p", PAYLOAD_MANAGER, "-O", "-"],
                       capture_output=True, text=True, encoding="utf-8")
    try:
        item = json.loads(r.stdout)["payloads"][0]
    except (ValueError, KeyError, IndexError):
        item = {}
    if item.get("version") != tag or item.get("checksum") != sums.get("usb_format.elf") or tag not in item.get("url", ""):
        print(f"{PAYLOAD_MANAGER} passt nicht zur usb_format.elf des Releases (Version, Adresse oder Prüfsumme)")
        return False
    print(f"{PAYLOAD_MANAGER} passt zur usb_format.elf des Releases.")
    return True


def wait_push(sha, timeout=60 * 60):
    """Push-Läufe (CI_WORKFLOWS) zum Release-Commit abwarten - rot heißt: main ist kaputt, auch wenn das Release vollständig
    ist. Nichts wird zurückgenommen. Rückgabe: True, wenn alle grün sind."""
    step(f"Push-Läufe zum Release-Commit {sha[:10]} abwarten")
    end = time.time() + timeout
    while True:
        try:
            state = push_runs(sha)
        except RuntimeError as e:
            print(f"CI-Läufe nicht abfragbar: {e}")
            state = None
        if state and all(r and r["status"] == "completed" for r in state.values()):
            break
        if time.time() > end:
            print("Zeitüberschreitung beim Warten auf die Push-Läufe" + (": " + "; ".join(run_problems(state)) if state else ""))
            return False
        time.sleep(30)
    problems = run_problems(state)
    if problems:
        print(f"ROT - Push-Läufe zum Release-Commit {sha[:10]}: " + "; ".join(problems))
        return False
    print(f"{' und '.join(CI_WORKFLOWS)} zum Release-Commit: erfolgreich")
    return True


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("version", help="neue Version X.Y.Z")
    ap.add_argument("--title", help="Kurztext für den Commit (\"X.Y.Z: <Kurztext>\")")
    ap.add_argument("--message", help="Datei mit der ganzen Commit-Nachricht (statt --title)")
    ap.add_argument("--notes", help="Markdown-Datei mit freiem Zusatztext für das GitHub-Release (optional; die "
                    "Änderungen kommen aus dem Changelog)")
    ap.add_argument("--skip-build", action="store_true", help="nicht bauen (schon gebaut)")
    ap.add_argument("--skip-images", action="store_true", help="README-Bilder nicht erneuern")
    ap.add_argument("--skip-ui-test", action="store_true", help="Linux-Oberflächentest (Xvfb in WSL) auslassen")
    ap.add_argument("--publish", action="store_true", help="einchecken, taggen, pushen und das Release anlegen")
    ap.add_argument("--no-wait", action="store_true", help="nach --publish nicht auf die CI warten")
    ap.add_argument("--no-ci-check", action="store_true", help="bewusst veröffentlichen, ohne dass die Push-Läufe "
                    "(Windows, Linux) zum jetzigen Stand grün sind")
    ap.add_argument("--check", action="store_true", help="nur die CI-Läufe und Dateien eines veröffentlichten Releases prüfen")
    a = ap.parse_args()
    a.notes = os.path.abspath(a.notes) if a.notes else a.notes
    a.message = os.path.abspath(a.message) if a.message else a.message
    if a.check:
        ok = wait_release(a.version)
        sha = run(["git", "rev-parse", "-q", "--verify", f"v{a.version}^{{commit}}"], capture=True, check=False).strip()
        if sha:   # Tag hier bekannt: auch die Push-Läufe seines Commits
            ok = wait_push(sha) and ok
        sys.exit(0 if ok else 1)
    if a.notes and not os.path.isfile(a.notes):
        fail(f"--notes: {a.notes} fehlt")
    if a.publish and not (a.title or a.message):
        fail("--publish braucht --title oder --message")
    if a.publish:
        changelog_ready(a.version)
    resume = preflight(a.version, a.publish)
    if a.publish and not a.no_ci_check:   # beim Nachholen liegt der Release-Commit schon auf HEAD: der Stand davor zählt
        ci_check(run(["git", "rev-parse", "HEAD^" if resume else "HEAD"], capture=True).strip())
    if a.publish and a.skip_build:   # vor bump(): das schreibt VERSION und param.json neu
        check_build_current()
    bump(a.version)
    if not a.skip_build:
        build(a.version)
    if not a.skip_ui_test:
        linux_ui()
    if not a.skip_images:
        images()
    step("Geändert")
    print(run(["git", "status", "--short"], capture=True) or "(nichts)")
    if a.publish:
        sha = publish(a.version, a.title, a.notes, a.message, resume)
        if not a.no_wait:
            release_ok = wait_release(a.version)
            push_ok = wait_push(sha)
            if not release_ok:
                fail("Release unvollständig - siehe oben")
            if not push_ok:
                fail(f"Push-Läufe zum Release-Commit {sha[:10]} nicht grün - das Release bleibt bestehen, main bitte reparieren")
    else:
        print("Vorbereitet - nichts eingecheckt. Prüfen, dann mit --title --publish --skip-build --skip-images "
              "veröffentlichen.")


if __name__ == "__main__":
    main()
