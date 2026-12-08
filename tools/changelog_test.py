"""Test für tools/changelog.py an Kopien beider Changelogs: Prüfung erkennt Formfehler, Schneiden beim Release
(Unveröffentlicht -> Version, Linkverweise), Release-Text, zweiter Versuch ändert nichts"""
import os
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import changelog as C  # noqa: E402

REAL = C.ROOT
fails = 0


def check(name, ok, extra=""):
    global fails
    print(("OK      " if ok else "FEHLER  ") + name + ("" if ok else f"  [{extra}]"))
    fails += not ok


def setup(version=None):
    d = tempfile.mkdtemp(prefix="changelog-")
    for lang in C.FILES:
        shutil.copy(os.path.join(REAL, C.FILES[lang][0]), d)
    shutil.copy(os.path.join(REAL, "VERSION"), d)
    if version:
        with open(os.path.join(d, "VERSION"), "w") as f:
            f.write(version + "\n")
    C.ROOT = d
    return d


def edit(lang, old, new):
    p = C.path(lang)
    t = C.read(p)
    assert old in t, old
    with open(p, "w", encoding="utf-8", newline="\n") as f:
        f.write(t.replace(old, new, 1))


def write(lang, text):
    with open(C.path(lang), "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


try:
    setup()
    check("echte Dateien fehlerfrei", C.check() == [], C.check())

    cur = C.read(os.path.join(REAL, "VERSION")).strip()
    for name, lang, old, new, want in [
        ("unbekannte Rubrik", "de", "### Entfernt\n", "### Weg\n", "unbekannte Rubrik"),
        ("falsche Reihenfolge der Rubriken", "de", "### Geändert\n\n- Weboberfläche: „Formatierer stoppen“",
         "### Sicherheit\n\n- x\n\n### Geändert\n\n- Weboberfläche: „Formatierer stoppen“", "Reihenfolge"),
        ("Fließtext statt Punkte", "en", "### Removed\n\n- Web", "### Removed\n\nText\n- Web", "Aufzählungspunkte"),
        ("fehlender Linkverweis", "en", f"[{cur}]: https", f"[x{cur}]: https", f"Linkverweis [{cur}]"),
        ("Rubriken der Sprachen verschieden", "en", "### Removed\n\n- Web", "### Fixed\n\n- Web", "verschieden"),
        ("Datum fehlt", "de", f"## [{cur}] – ", f"## [{cur}]  ", "Überschrift"),
    ]:
        setup()
        edit(lang, old, new)
        errs = C.check()
        check("erkannt: " + name, any(want in e for e in errs), errs)

    setup()
    t = C.read(C.path("en"))
    write("en", t.replace(f"## [{cur}] – ", "## [0.0.1] – ", 1))
    check("erkannt: Versionen der Sprachen verschieden", any("dieselben Versionen" in e or "absteigend" in e
                                                            for e in C.check()), C.check())

    # Release schneiden
    new = "%d.%d.%d" % (*map(int, cur.split(".")[:2]), int(cur.split(".")[2]) + 1)
    setup(new)
    edit("de", "## [Unveröffentlicht]\n", "## [Unveröffentlicht]\n\n### Behoben\n\n- Testpunkt B\n\n### Hinzugefügt\n\n- Testpunkt A\n")
    edit("en", "## [Unreleased]\n", "## [Unreleased]\n\n### Fixed\n\n- Test item B\n\n### Added\n\n- Test item A\n")
    old_de = C.unreleased("de")
    body = C.release_body(new, "Zusatztext")
    check("Release-Text: englische Rubriken in fester Reihenfolge, Zusatz, Updating, Deutsch aufklappbar",
          body.index("## Added") < body.index("## Fixed") < body.index("Zusatztext") < body.index("## Updating")
          < body.index("<summary>Deutsch</summary>") < body.index("#### Hinzugefügt") < body.index("#### Behoben")
          < body.index("#### Aktualisieren"), body)
    for lang in C.FILES:
        write(lang, C.cut(lang, new, "2099-01-02"))
    errs = C.check()
    check("nach dem Schneiden fehlerfrei", errs == [], errs)
    de = C.read(C.path("de"))
    check("neue Version unter leerem Unveröffentlicht", de.index("## [Unveröffentlicht]\n\n## [" + new + "] – 2099-01-02")
          >= 0 and C.unreleased("de") == [], de[:600])
    check("Inhalt wanderte mit", C.unreleased("de", new) == old_de, C.unreleased("de", new))
    check("Linkverweise angepasst", f"[Unveröffentlicht]: https://github.com/{C.REPO}/compare/v{new}...HEAD\n"
          f"[{new}]: https://github.com/{C.REPO}/releases/tag/v{new}\n[{cur}]:" in de)
    check("Release-Text beim zweiten Versuch aus der Version", C.release_body(new, "Zusatztext") == body)
    for lang in C.FILES:
        before = C.read(C.path(lang))
        check(f"zweites Schneiden ändert nichts ({lang})", C.cut(lang, new, "2099-01-03") == before)

    # wichtige Punkte: im Release-Text als Hinweis-Kasten vor den Rubriken, nicht mehr in ihrer Rubrik. Zwei eigene
    # Punkte, damit der Kasten immer eine Liste ist - egal, ob Unveröffentlicht gerade selbst wichtige Punkte hat
    check("ein wichtiger Punkt: Absatz im Kasten", C.alert(["eins\nzwei"]) == "> [!IMPORTANT]\n> eins\n> zwei",
          C.alert(["eins\nzwei"]))
    check("mehrere: Liste im Kasten", C.alert(["a\nb", "c"]) == "> [!IMPORTANT]\n> - a\n>   b\n> - c",
          C.alert(["a\nb", "c"]))
    setup()
    edit("de", "## [Unveröffentlicht]\n",
         "## [Unveröffentlicht]\n\n### Behoben\n\n- **Wichtig:** Testpunkt W\n  zweite Zeile\n- **Wichtig:** Testpunkt V\n"
         "- Testpunkt B\n")
    edit("en", "## [Unreleased]\n", "## [Unreleased]\n\n### Fixed\n\n- **Important:** Test item W\n  second line\n"
         "- **Important:** Test item V\n- Test item B\n")
    body = C.release_body(new)
    en_part, de_part = body.split("<summary>Deutsch</summary>")
    check("wichtiger Punkt (en) als Kasten vor den Rubriken",
          "> [!IMPORTANT]\n> - " in en_part and "\n> - Test item W\n>   second line" in en_part
          and en_part.index("> [!IMPORTANT]") < en_part.index("## Fixed"), en_part[:400])
    check("wichtiger Punkt (de) als Kasten im deutschen Teil",
          "> [!IMPORTANT]\n> - " in de_part and "\n> - Testpunkt W\n>   zweite Zeile" in de_part
          and de_part.index("> [!IMPORTANT]") < de_part.index("#### Behoben"), de_part[:400])
    check("Kennzeichen und Doppel weg, übrige Punkte bleiben",
          "**Important:**" not in body and "**Wichtig:**" not in body and body.count("Test item W") == 1
          and "- Test item B" in body and "- Testpunkt B" in body, body[:600])
    check("mit wichtigen Punkten fehlerfrei", C.check() == [], C.check())
    edit("en", "- **Important:** Test item W", "- Test item W")
    check("erkannt: verschieden viele wichtige Punkte", any("wichtige Punkte" in e for e in C.check()), C.check())
    edit("en", "- Test item W", "- **Wichtig:** Test item W")
    check("erkannt: Kennzeichen der anderen Sprache", any("andere Sprache" in e for e in C.check()), C.check())
finally:
    C.ROOT = REAL

print(f"\n{'alles bestanden' if not fails else str(fails) + ' fehlgeschlagen'}")
sys.exit(1 if fails else 0)
