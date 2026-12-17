<div align="center">

🌐 **Deutsch** · [English](README.md) · [Italiano](README.it.md) · [Español](README.es.md) · [Français](README.fr.md)

<img src="docs/images/logo.png" width="140" alt="USB-Formatierer">

# USB-Formatierer

**USB-Sticks und -Festplatten formatieren – direkt an der PS5 oder am PC.**<br>
Mit Echtheits- und Tempotest, Image-Sicherung, Spieleverwaltung, allen gängigen Dateisystemen und eigenen Partitionen.

[![Version](https://img.shields.io/badge/Version-2.6.82-185fa5?style=for-the-badge)](../../releases/latest)
[![Lizenz](https://img.shields.io/badge/Lizenz-GPL--3.0-6e7781?style=for-the-badge)](LICENSE)
[![Plattform](https://img.shields.io/badge/Plattform-PS5%20%7C%20Windows%20%7C%20Linux-0070d1?style=for-the-badge)](#-download)
[![Firmware](https://img.shields.io/badge/Firmware-1.00%20%E2%80%93%2014.22-8250df?style=for-the-badge)](#-download)
[![Sprachen](https://img.shields.io/badge/Sprachen-DE%20%7C%20EN%20%7C%20IT%20%7C%20ES%20%7C%20FR-3b6d11?style=for-the-badge)](#-funktionen)

[Funktionen](#-funktionen) · [Download](#-download) · [Schnellstart](#-schnellstart) · [Ansichten](#-ansichten) · [Selbst bauen](#-selbst-bauen) · [Lizenzen](#-lizenzen)

<img src="docs/images/de/web.webp" width="900" alt="Weboberfläche des USB-Formatierers">

</div>

## ✨ Funktionen

<table>
<tr>
<td width="33%" valign="top">

### 🎮 Für die PS5 gemacht
exFAT mit 64 KB – ideal für ShadowMountPlus. Ordner `homebrew`, `etaHEN/games` und `pkg` gleich mit anlegen. Start über eine eigene App-Kachel.

</td>
<td width="33%" valign="top">

### 🔌 Ohne Abziehen
Eingebundene Laufwerke meldet der Formatierer per Software ab und übernimmt sie, bevor die PS5 sie wieder einbindet.

</td>
<td width="33%" valign="top">

### 🕹️ Spiele im Blick
Spiele (Ordner und Abbilder mit Titel-ID), PKG-Dateien und Belegung: kopieren, verschieben, prüfen und löschen – mit Erkennung doppelter Spiele und Aufräumen. Einzelheiten unter der Tabelle.

</td>
</tr>
<tr>
<td valign="top">

### 🛡️ Echtheitstest
Erkennt Sticks mit gefälschter Größe und formatiert auf Wunsch nur den echten Bereich. Lese- und Schreibtempo messen.

</td>
<td valign="top">

### 🧩 Alle Dateisysteme
exFAT, FAT32 (auch über 32 GB), NTFS, FAT16, ext4/ext3/ext2 und HFS+ – Zuordnungseinheit frei wählbar.

</td>
<td valign="top">

### 🗂️ Expertenmodus
Mehrere Partitionen mit MBR (bis 4) oder GPT (bis 16): Dateisystem, Größe, Typ, Bezeichnung, startfähig.

</td>
</tr>
<tr>
<td valign="top">

### 🩺 Prüfen & reparieren
exFAT prüfen und reparieren, Laufwerke umbenennen ohne Datenverlust, vollständig formatieren mit Prüfung jeder Stelle.

</td>
<td valign="top">

### 🌍 Fünf Sprachen
Deutsch, English, Italiano, Español und Français – mit ausführlicher Anleitung hinter dem Knopf „Hilfe“.

</td>
<td valign="top">

### 📱 Überall bedienbar
PS5-Browser, Handy oder PC (QR-Code) und zwei PC-Programme für Windows und Linux. Hell oder dunkel, Größe einstellbar, am Fernseher auch im Vollbild.

</td>
</tr>
<tr>
<td valign="top">

### 📤 ELF senden
Das PC-Programm schickt den eingebauten Formatierer auf Knopfdruck an die PS5 (Port 9021) – und ersetzt eine dort laufende ältere Fassung.

</td>
<td valign="top">

### 📡 Findet die PS5
Die PC-Programme finden die PS5 im Heimnetz von selbst – auch aus WSL oder einer virtuellen Maschine heraus.

</td>
<td valign="top">

### 🔒 Schutz vor Verwechslung
Seriennummer-Abgleich: Steckt inzwischen ein baugleicher anderer Stick, wird nichts formatiert. Nach dem Befund „gefälscht“ oder „defekt“ wird das halb überschriebene alte Dateisystem entfernt.

</td>
</tr>
<tr>
<td colspan="3" valign="top">

### 💾 Image sichern & wiederherstellen
Ganzes Laufwerk als <code>.img.zst</code> sichern – bei exFAT und FAT32 nur belegte Bereiche, gepackt mit zstd, mit <code>.sha256</code>. An der PS5 nach intern, auf ein anderes USB-Laufwerk oder als Download; am PC in jeden Ordner, auch von Sticks und SD-Karten mit eingeschaltetem Schreibschutz. Zurückschreiben mit Prüfung danach – auch per Hochladen vom Handy oder PC. Die Datei lässt sich mit <code>zstd -d</code> zu einem gewöhnlichen Image entpacken.

### 🎮 Spielstände sichern & wiederherstellen
Zeigt PS5- und PS4-Spielstände mit Spielname und Benutzer. „Sichern“ arbeitet genau wie das PS5 Cooling &amp; System Center: verschlüsselte, unveränderte Kopie nach <code>PS5-Sicherung/Spielstaende</code> auf einem USB-Laufwerk oder intern, jede Datei wird zurückgelesen und geprüft – beide Programme sehen die Sicherungen des anderen. Daraus lassen sich Titel auf derselben Konsole zurückspielen, eine Sicherung kann jederzeit geprüft werden. „Als ZIP“ exportiert je Spielstand eine ZIP-Datei (gleiches Format wie Cooling Center und Garlic SaveMgr) für eine andere Konsole oder einen anderen Benutzer, nach <code>PS5-Sicherung/Spielstand-ZIP</code> oder als Download. Das Einspielen von ZIP-Dateien geht für jeden Benutzer, auch auf einer anderen PS5: Der Formatierer legt ein neues Spielstand-Abbild an, setzt Konto und Besitzer und trägt es in die Spielstand-Datenbank der PS5 ein (auch ZIP-Dateien von Garlic SaveMgr). Vor jedem Zurückspielen und Einspielen wird der jetzige Stand als eigene Sicherung abgelegt, ein laufendes Spiel verhindert Änderungen, und alles lässt sich abbrechen.

</td>
</tr>
<tr>
<td valign="top">

### 🕓 Verlauf
Die letzten Aufträge mit Ergebnis – auf der PS5 und am PC. Jedes Laufwerk zeigt, was zuletzt mit ihm passiert ist.

</td>
<td valign="top">

### 🔔 Immer aktuell
Hinweis auf neue Versionen in der Weboberfläche und den PC-Programmen; „Was ist neu“ mit Download der passenden Datei und ihrer Prüfsumme.

</td>
<td valign="top">

### ⌨️ Tastenkürzel
PC-Programme: F1 Anleitung, F5 neu einlesen, Strg+1 … 5 Seiten, Strg+F Spiele suchen, Strg+H Verlauf.

</td>
</tr>
</table>

<details>
<summary><b>🕹️ Spiele im Blick – alle Einzelheiten</b></summary>

- **Kopieren & Verschieben** von Spielen zwischen Laufwerken und dem internen PS5-Speicher, samt Backport-Ordner und Prüfsummen; PKG-Dateien lassen sich ebenfalls verschieben und löschen.
- **Vor dem Kopieren** wird das Ziel geprüft (freier Platz; FAT32 und Dateien über 4 GB); die Dialoge zeigen den danach freien Platz.
- **Abgebrochene Kopien** laufen an der Stelle weiter (dieselbe Auswahl noch einmal); übrig gebliebene Teilkopien werden angezeigt und lassen sich verwerfen. Mehrere Kopieraufträge lassen sich einreihen.
- **PKG-Dateien** zeigen Spielversion und benötigte Firmware im Vergleich mit dem, was auf der PS5 installiert ist.
- **Doppelte Spiele** werden erkannt und zeigen, welche Version älter ist; „Ältere Version auswählen“ markiert sie vor. „Spiele löschen …“ entfernt Spiele samt Kachel.
- **Spiele prüfen** vergleicht Abbilder mit ihrer .sha256-Datei; „Prüfsumme erstellen“ schreibt eine für Abbilder ohne. Ordner-Spiele bekommen eine Prüfsummenliste (`<Name>.manifest.sha256`), die geänderte, fehlende und neue Dateien meldet.
- **Aufräumen** findet Reste (Prüfsummen oder Backport-Ordner ohne Spiel, leere Spielordner, intern auch alte Spielstände, die ein Einspielen aufheben musste) und löscht nur, was angehakt ist.
- **Suche und Details:** Die Spieleliste lässt sich durchsuchen; ein Klick auf ein Spiel zeigt seine Details.
- **Diagnose:** Die Windows-App schreibt unerwartete Fehler in ein Protokoll und bietet „Bericht kopieren“ (Strg+Umschalt+B); die Webseite bietet einen kopierbaren Diagnosebericht.

</details>

## 📦 Download

Alle Dateien gibt es beim [neuesten Release](../../releases/latest). Was sich in jeder Version geändert hat: [CHANGELOG.de.md](CHANGELOG.de.md).

| Datei | Wofür |
|---|---|
| `PPSA86920.zip` | **App-Kachel für die PS5:** entpacken und den Ordner `PPSA86920` nach `/data/homebrew/` kopieren (z. B. per FTP). ShadowMountPlus meldet die App an. |
| `usb_format.elf` | **Der Formatierer (Payload).** Die App startet ihn selbst, das PC-Programm schickt ihn per „ELF senden“; sonst von Hand an den ELF-Loader (Port 9021). |
| `PS5-USB-Formatierer.exe` | **Windows-Programm mit PS5-Funktionen:** „An der PS5“ (übers Netz), „Am PC – für die PS5“, „Am PC – frei formatieren“ – mit eingebauter ELF. |
| `USB-Formatierer.exe` | **Windows-Programm ohne PS5-Funktionen:** alle Dateisysteme, Partitionen und Expertenmodus. |
| `PS5-USB-Formatierer-x86_64.AppImage`<br>`USB-Formatierer-x86_64.AppImage` | **Dieselben beiden Programme für Linux** als AppImage: ausführbar machen (`chmod +x`) und starten – keine Installation. Für ARM64 (z. B. Raspberry Pi 4/5) die Dateien mit `aarch64`. |
| `PS5-USB-Formatierer-linux-x86_64.tar.gz`<br>`USB-Formatierer-linux-x86_64.tar.gz` | Dieselben Linux-Programme als Archiv: entpacken und starten (auch als `aarch64`). |
| `USB-Formatierer-Guide-de.pdf`<br>(auch `-en`, `-it`, `-es`, `-fr`) | **Die Anleitung als PDF** in allen fünf Sprachen – mit Hilfe bei Problemen. |
| `SHA256SUMS` | **Prüfsummen aller Dateien** zum Kontrollieren der Downloads: `sha256sum -c --ignore-missing SHA256SUMS` (Windows: `certutil -hashfile <Datei> SHA256`). |

**Voraussetzungen:** PS5 mit laufendem Jailbreak und ELF-Loader (Firmware 1.00 bis 14.22 dank PS5-Payload-SDK 0.50, getestet mit 12.00), für die App-Kachel und das Löschen von Spielen ShadowMountPlus. Windows 10 oder 11 (64 Bit); zum Formatieren am PC fragt Windows einmal nach Administratorrechten. Linux (x86_64 oder ARM64): zum Formatieren fragt das System nach dem Administrator-Passwort (pkexec/polkit); NTFS, FAT16 und ext schreiben die Systemwerkzeuge aus `ntfs-3g`, `dosfstools` und `e2fsprogs`.

## 🚀 Schnellstart

1. **Installieren:** Ordner `PPSA86920` aus dem ZIP nach `/data/homebrew/` auf die PS5 kopieren.
2. **Starten:** Jailbreak laden und die Kachel **USB-Formatierer** öffnen. Die Oberfläche erscheint im PS5-Browser – per QR-Code oder unter `http://<PS5-IP>:8190` auch am Handy oder PC (ist der Port belegt: 8191 bis 8199 – die Meldung „bereit“ nennt die Adresse). Ohne Kachel: im PC-Programm „PS5-USB-Formatierer“ auf **ELF senden** klicken.
3. **Formatieren:** Laufwerk wählen, Dateisystem und Bezeichnung festlegen, **Formatieren** – fertig.

> [!IMPORTANT]
> **Neuer Port: 8190 statt 8090.** Bis Version 2.6.77 lief der Formatierer auf Port 8090. Lesezeichen anpassen und auch das PC-Programm aktualisieren – ältere Fassungen suchen nur auf 8090. Einen noch laufenden alten Formatierer vor dem Senden der neuen Fassung ausschalten (oder die PS5 neu starten).

> [!WARNING]
> Während der Nutzung keine USB-Datenträger an der PS5 abziehen oder neu anschließen. Die PS5 bindet sie in laufende Spiele und Apps ein – danach starten diese oft erst nach einem Neustart der Konsole wieder. Abziehen nur, wenn der Formatierer ausdrücklich dazu auffordert.

Die ausführliche Anleitung in fünf Sprachen öffnet der Knopf **Hilfe** – in der Weboberfläche und in den PC-Programmen; als PDF liegt sie jedem Release bei.

## 🖼️ Ansichten

<table>
<tr>
<td width="50%" align="center"><img src="docs/images/de/ps5.webp" alt="PS5-Browser"><br><sub><b>Im PS5-Browser am Fernseher</b></sub></td>
<td width="50%" align="center"><img src="docs/images/de/dialog.webp" alt="Sicherheitsabfrage"><br><sub><b>Sicherheitsabfrage – liegen Spiele darauf, muss man es ausdrücklich bestätigen</b></sub></td>
</tr>
<tr>
<td align="center"><img src="docs/images/de/light.webp" alt="Helles Design"><br><sub><b>Helles Design – gefälschter Stick erkannt, nur der echte Bereich wird genutzt</b></sub></td>
<td align="center"><img src="docs/images/de/help.webp" alt="Anleitung"><br><sub><b>Anleitung in fünf Sprachen hinter dem Knopf „Hilfe“</b></sub></td>
</tr>
<tr>
<td colspan="2" align="center"><img src="docs/images/de/backup.webp" alt="Image sichern &amp; wiederherstellen" width="640"><br><sub><b>Image sichern und wiederherstellen – nach intern, auf ein anderes USB-Laufwerk oder als Download</b></sub></td>
</tr>
<tr>
<td align="center"><img src="docs/images/de/win_ps5.webp" alt="Windows: An der PS5" width="420"><br><sub><b>Windows: An der PS5 – findet die PS5 selbst, „ELF senden“ schickt den Formatierer hin</b></sub></td>
<td align="center"><img src="docs/images/de/win_std.webp" alt="Windows: USB-Formatierer" width="420"><br><sub><b>Windows: USB-Formatierer – alle Dateisysteme</b></sub></td>
</tr>
<tr>
<td colspan="2" align="center"><img src="docs/images/de/win_expert.webp" alt="Expertenmodus" width="520"><br><sub><b>Expertenmodus – eigene Partitionen mit exFAT, NTFS, HFS+ und ext4</b></sub></td>
</tr>
</table>

## 🛠️ Selbst bauen

| Teil | So geht's |
|---|---|
| Payload und App-Starter | WSL/Linux mit [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk): `make -C usb_format all app PS5_PAYLOAD_SDK=…` (`app` braucht `ps5-native-tool`, siehe `usb_format/app/build_title.sh`) |
| App-Ordner | `usb_format/dump/build.ps1` (.NET 10) |
| Windows-Programme | `windows/build_exe.bat` (Werkzeuge: `pip install -r windows/requirements-build.txt`) – baut auch den Helfer `usbfmt_win.exe` und `mke2fs.exe` |
| Linux-Programme | `windows/build_linux.sh [usb_format.elf]` (Python 3 mit tkinter, PyInstaller und Pillow, gcc) – baut auch den Helfer `usbfmt_linux`. Die CI (`.github/workflows/linux.yml`) baut und testet alles unter Ubuntu, auch an Loop-Geräten. |
| Tests | Linux/WSL: `usb_format/test/*.sh`, Weboberfläche: `node usb_format/test/web_logic_test.js usb_format/web/index.html` |
| Eigene PS5 aktualisieren | `python tools/ps5_deploy.py update --host <PS5-IP>` – App-Ordner (vorher gesichert) und Formatierer; danach `… tile` für die Kachel |
| Übersetzungen | `usb_format/i18n/*.json` (`tools/i18n_gen.py`, `tools/web_i18n.py`) und `windows/i18n_app.json` (`windows/i18n_check.py`) |

## 📄 Lizenzen

Der USB-Formatierer steht unter der [GNU General Public License 3.0](LICENSE). Enthaltener Fremdcode behält seine eigene Lizenz:

- `usb_format/third_party/exfatprogs` – exfatprogs 1.4.3, **GPL-2.0-or-later** (fsck.exfat ist in den Formatierer eingebunden, damit unterliegt auch `usb_format.elf` der GPL)
- `usb_format/tools/bin` – mkntfs (ntfs-3g) und mke2fs (e2fsprogs), GPL, siehe `THIRD_PARTY_NOTICES.txt`
- `windows/mke2fs` – mke2fs aus e2fsprogs 1.47.4 für ext2/3/4 am PC, GPL, siehe `NOTICE.txt`
- `usb_format/app/sce_module/libc.prx` – GPL-3.0-or-later, siehe `NOTICE.txt`
- `usb_format/third_party/zstd` – zstd 1.5.7 (Meta Platforms) für die Image-Sicherung, **BSD-Lizenz** (wahlweise GPL-2.0), siehe `LICENSE` dort
- `usb_format/third_party/sqlite3` – SQLite 3.46.0 für die Spielstand-Datenbank der PS5, **gemeinfrei**
- `usb_format/third_party/cjson` – cJSON 1.7.19 für `chives.json`, **MIT**, siehe `cJSON.h` dort
- `usb_format/third_party/libdeflate` – libdeflate 1.26 (nur Entpacken und CRC-32) für ZIP-Dateien anderer Werkzeuge, **MIT**, siehe `COPYING` dort
- `usb_format/src/webfull.c` – Vollbild im PS5-Browser: Suchverfahren und Muster nach BFpilot 0.5.2 (ItsBlurf), **MIT**, siehe `usb_format/third_party/bfpilot/LICENSE`; die Idee stammt von owendswang ([ps5-web-browser-fullscreen](https://github.com/owendswang/ps5-web-browser-fullscreen))
- `usb_format/web/index.html` – QR-Code nach dem Aufbau von Project Nayuki, **MIT**

Benutzung auf eigene Gefahr – wichtige Daten vorher sichern.

<div align="center"><sub>Entwickelt von <a href="https://github.com/strongt1me">strongt1me</a> · für die PS5-Community</sub></div>
