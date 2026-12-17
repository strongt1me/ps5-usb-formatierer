<div align="center">

🌐 [Deutsch](README.de.md) · **English** · [Italiano](README.it.md) · [Español](README.es.md) · [Français](README.fr.md)

<img src="docs/images/logo.png" width="140" alt="USB Formatter">

# USB Formatter

**Format USB sticks and drives – directly on the PS5 or on your PC.**<br>
With authenticity and speed tests, image backup, game management, all common file systems and custom partitions.

[![Version](https://img.shields.io/badge/Version-2.6.82-185fa5?style=for-the-badge)](../../releases/latest)
[![Licence](https://img.shields.io/badge/Licence-GPL--3.0-6e7781?style=for-the-badge)](LICENSE)
[![Platform](https://img.shields.io/badge/Platform-PS5%20%7C%20Windows%20%7C%20Linux-0070d1?style=for-the-badge)](#-download)
[![Firmware](https://img.shields.io/badge/Firmware-1.00%20%E2%80%93%2014.22-8250df?style=for-the-badge)](#-download)
[![Languages](https://img.shields.io/badge/Languages-DE%20%7C%20EN%20%7C%20IT%20%7C%20ES%20%7C%20FR-3b6d11?style=for-the-badge)](#-features)

[Features](#-features) · [Download](#-download) · [Quick start](#-quick-start) · [Screenshots](#-screenshots) · [Building](#-building) · [Licences](#-licences)

<img src="docs/images/en/web.webp" width="900" alt="Web interface of the USB Formatter">

</div>

## ✨ Features

<table>
<tr>
<td width="33%" valign="top">

### 🎮 Made for the PS5
exFAT with 64 KB – ideal for ShadowMountPlus. Creates the folders `homebrew`, `etaHEN/games` and `pkg` right away. Starts from its own app tile.

</td>
<td width="33%" valign="top">

### 🔌 No unplugging
The formatter detaches mounted drives by software and takes them over before the PS5 mounts them again.

</td>
<td width="33%" valign="top">

### 🕹️ Games at a glance
Games (folders and images with title ID), PKG files and usage: copy, move, check and delete – with duplicate detection and clean-up. Details below the table.

</td>
</tr>
<tr>
<td valign="top">

### 🛡️ Authenticity test
Detects sticks with a fake capacity and, if you like, formats only the real area. Measures read and write speed.

</td>
<td valign="top">

### 🧩 All file systems
exFAT, FAT32 (even above 32 GB), NTFS, FAT16, ext4/ext3/ext2 and HFS+ – with any allocation unit.

</td>
<td valign="top">

### 🗂️ Expert mode
Several partitions with MBR (up to 4) or GPT (up to 16): file system, size, type, label, bootable.

</td>
</tr>
<tr>
<td valign="top">

### 🩺 Check & repair
Check and repair exFAT, rename drives without losing data, full format that writes and verifies every sector.

</td>
<td valign="top">

### 🌍 Five languages
Deutsch, English, Italiano, Español and Français – with a detailed guide behind the “Help” button.

</td>
<td valign="top">

### 📱 Use it anywhere
PS5 browser, phone or PC (QR code) and two PC programs for Windows and Linux. Light or dark theme, adjustable size, full screen on the TV.

</td>
</tr>
<tr>
<td valign="top">

### 📤 Send ELF
The PC program sends the built-in formatter to the PS5 at the push of a button (port 9021) – and replaces an older version running there.

</td>
<td valign="top">

### 📡 Finds the PS5
The PC programs find the PS5 on your home network by themselves – even from WSL or a virtual machine.

</td>
<td valign="top">

### 🔒 No mix-ups
Serial number check: if a different stick of the same model is plugged in meanwhile, nothing is formatted. After a “fake” or “defective” result, the half-overwritten old file system is removed.

</td>
</tr>
<tr>
<td colspan="3" valign="top">

### 💾 Back up & restore images
Back up a whole drive as <code>.img.zst</code> – for exFAT and FAT32 only used areas, compressed with zstd, with a <code>.sha256</code>. On the PS5 to internal storage, another USB drive or as a download; on the PC to any folder, even from sticks and SD cards with the write-protect switch on. Write it back with a check afterwards – also by uploading from a phone or PC. <code>zstd -d</code> turns the file into an ordinary image.

### 🎮 Back up & restore save games
Lists PS5 and PS4 save games with game name and user. “Back up” works exactly like the PS5 Cooling &amp; System Center: an encrypted, unchanged copy in <code>PS5-Sicherung/Spielstaende</code> on a USB drive or internally, every file read back and checked – both programs see each other’s backups. Restore titles from it on the same console and verify a backup at any time. “As ZIP” exports one ZIP per save (same format as Cooling Center and Garlic SaveMgr) for another console or user, to <code>PS5-Sicherung/Spielstand-ZIP</code> or as a download. Importing ZIPs works for any user, also on another PS5: the formatter creates a new save image, sets account and owner and enters it in the PS5's save database (Garlic SaveMgr ZIPs too). Before every restore or import the current state is kept as its own backup, a running game blocks changes, and all of it can be cancelled.

</td>
</tr>
<tr>
<td valign="top">

### 🕓 History
The latest tasks and their results – on the PS5 and on the PC. Every drive shows what last happened to it.

</td>
<td valign="top">

### 🔔 Always up to date
Notice about new versions in the web interface and the PC programs; “What's new” with a download of the right file and its checksum.

</td>
<td valign="top">

### ⌨️ Shortcuts
PC programs: F1 guide, F5 reload, Ctrl+1 … 5 pages, Ctrl+F search games, Ctrl+H history.

</td>
</tr>
</table>

<details>
<summary><b>🕹️ Games at a glance – all details</b></summary>

- **Copy & move** games between drives and the internal PS5 storage, with their backport folder and checksums; PKG files can be moved and deleted too.
- **Before copying** the target is checked (free space; FAT32 and files over 4 GB); the dialogs show the free space left afterwards.
- **Interrupted copies** resume where they stopped (same selection again); leftover partial copies are shown and can be discarded. Several copy jobs can be queued.
- **PKG files** show their game version and required firmware compared with what is installed on the PS5.
- **Duplicates** are detected and show which version is older; “Select older version” pre-selects it. “Delete games …” removes games including their tile.
- **Check games** compares images with their .sha256 file; “Create checksum” writes one for images that have none. Folder games get a checksum list (`<name>.manifest.sha256`) that reports changed, missing and new files.
- **Clean up** finds leftovers (checksums or backport folders without a game, empty game folders, on internal storage also old saves a restore had to keep) and deletes only what you tick.
- **Search and details:** the game list can be searched; a click on a game shows its details.
- **Diagnostics:** the Windows app writes unexpected errors to a log and offers “Copy report” (Ctrl+Shift+B); the web page offers a copyable diagnostic report.

</details>

## 📦 Download

All files are in the [latest release](../../releases/latest). What changed in each version: [CHANGELOG.md](CHANGELOG.md) ([Deutsch](CHANGELOG.de.md)).

| File | Purpose |
|---|---|
| `PPSA86920.zip` | **App tile for the PS5:** unzip and copy the folder `PPSA86920` to `/data/homebrew/` (e.g. via FTP). ShadowMountPlus registers the app. |
| `usb_format.elf` | **The formatter (payload).** The app starts it by itself, the PC program sends it via “Send ELF”; otherwise send it to the ELF loader manually (port 9021). |
| `PS5-USB-Formatierer.exe` | **Windows program with PS5 features:** “On the PS5” (over the network), “On the PC – for the PS5”, “On the PC – format freely” – with the ELF built in. |
| `USB-Formatierer.exe` | **Windows program without PS5 features:** all file systems, partitions and expert mode. |
| `PS5-USB-Formatierer-x86_64.AppImage`<br>`USB-Formatierer-x86_64.AppImage` | **The same two programs for Linux** as AppImage: make it executable (`chmod +x`) and start – no installation. For ARM64 (e.g. Raspberry Pi 4/5) use the files with `aarch64`. |
| `PS5-USB-Formatierer-linux-x86_64.tar.gz`<br>`USB-Formatierer-linux-x86_64.tar.gz` | The same Linux programs as an archive: unpack and start (also as `aarch64`). |
| `USB-Formatierer-Guide-en.pdf`<br>(also `-de`, `-it`, `-es`, `-fr`) | **The guide as a PDF** in all five languages – with troubleshooting. |
| `SHA256SUMS` | **Checksums of all files** to check the downloads: `sha256sum -c --ignore-missing SHA256SUMS` (Windows: `certutil -hashfile <file> SHA256`). |

**Requirements:** a PS5 with a running jailbreak and ELF loader (firmware 1.00 to 14.22 thanks to PS5 Payload SDK 0.50, tested with 12.00); ShadowMountPlus for the app tile and for deleting games. Windows 10 or 11 (64-bit); for formatting on the PC, Windows asks once for administrator rights. Linux (x86_64 or ARM64): for formatting, the system asks for the administrator password (pkexec/polkit); NTFS, FAT16 and ext are written by the system tools from `ntfs-3g`, `dosfstools` and `e2fsprogs`.

## 🚀 Quick start

1. **Install:** copy the folder `PPSA86920` from the ZIP to `/data/homebrew/` on the PS5.
2. **Start:** load the jailbreak and open the **USB-Formatierer** tile. The interface appears in the PS5 browser – via QR code or at `http://<PS5-IP>:8190` also on your phone or PC (if the port is taken: 8191 to 8199 – the “ready” notification shows the address). Without the tile: click **Send ELF** in the “PS5-USB-Formatierer” PC program.
3. **Format:** choose a drive, set the file system and label, press **Format** – done.

> [!IMPORTANT]
> **New port: 8190 instead of 8090.** Up to version 2.6.77 the formatter ran on port 8090. Update bookmarks and update the PC program as well – older versions only look on 8090. Turn off an old formatter that is still running before sending the new version (or restart the PS5).

> [!WARNING]
> Do not unplug or reconnect USB drives on the PS5 while it is in use. The PS5 attaches them to running games and apps – afterwards these often only start again after restarting the console. Only unplug when the formatter explicitly asks you to.

The **Help** button opens the detailed guide in five languages – in the web interface and in the PC programs; every release also includes it as a PDF.

## 🖼️ Screenshots

<table>
<tr>
<td width="50%" align="center"><img src="docs/images/en/ps5.webp" alt="PS5 browser"><br><sub><b>In the PS5 browser on the TV</b></sub></td>
<td width="50%" align="center"><img src="docs/images/en/dialog.webp" alt="Confirmation"><br><sub><b>Confirmation – games on the drive must be confirmed explicitly</b></sub></td>
</tr>
<tr>
<td align="center"><img src="docs/images/en/light.webp" alt="Light theme"><br><sub><b>Light theme – fake stick detected, only the real area is used</b></sub></td>
<td align="center"><img src="docs/images/en/help.webp" alt="Guide"><br><sub><b>Guide in five languages behind the “Help” button</b></sub></td>
</tr>
<tr>
<td colspan="2" align="center"><img src="docs/images/en/backup.webp" alt="Back up &amp; restore images" width="640"><br><sub><b>Back up and restore images – to internal storage, another USB drive or as a download</b></sub></td>
</tr>
<tr>
<td align="center"><img src="docs/images/en/win_ps5.webp" alt="Windows: On the PS5" width="420"><br><sub><b>Windows: On the PS5 – finds the PS5 by itself, “Send ELF” sends the formatter over</b></sub></td>
<td align="center"><img src="docs/images/en/win_std.webp" alt="Windows: USB Formatter" width="420"><br><sub><b>Windows: USB Formatter – all file systems</b></sub></td>
</tr>
<tr>
<td colspan="2" align="center"><img src="docs/images/en/win_expert.webp" alt="Expert mode" width="520"><br><sub><b>Expert mode – custom partitions with exFAT, NTFS, HFS+ and ext4</b></sub></td>
</tr>
</table>

## 🛠️ Building

| Part | How to |
|---|---|
| Payload and app starter | WSL/Linux with [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk): `make -C usb_format all app PS5_PAYLOAD_SDK=…` (`app` needs `ps5-native-tool`, see `usb_format/app/build_title.sh`) |
| App folder | `usb_format/dump/build.ps1` (.NET 10) |
| Windows programs | `windows/build_exe.bat` (tools: `pip install -r windows/requirements-build.txt`) – also builds the helper `usbfmt_win.exe` and `mke2fs.exe` |
| Linux programs | `windows/build_linux.sh [usb_format.elf]` (Python 3 with tkinter, PyInstaller and Pillow, gcc) – also builds the helper `usbfmt_linux`. The CI (`.github/workflows/linux.yml`) builds and tests everything on Ubuntu, including on loop devices. |
| Tests | Linux/WSL: `usb_format/test/*.sh`, web interface: `node usb_format/test/web_logic_test.js usb_format/web/index.html` |
| Update your own PS5 | `python tools/ps5_deploy.py update --host <PS5-IP>` – app folder (backed up first) and formatter; then `… tile` for the tile |
| Translations | `usb_format/i18n/*.json` (`tools/i18n_gen.py`, `tools/web_i18n.py`) and `windows/i18n_app.json` (`windows/i18n_check.py`) |

## 📄 Licences

The USB Formatter is licensed under the [GNU General Public License 3.0](LICENSE). Included third-party code keeps its own licence:

- `usb_format/third_party/exfatprogs` – exfatprogs 1.4.3, **GPL-2.0-or-later** (fsck.exfat is built into the formatter, so `usb_format.elf` is covered by the GPL as well)
- `usb_format/tools/bin` – mkntfs (ntfs-3g) and mke2fs (e2fsprogs), GPL, see `THIRD_PARTY_NOTICES.txt`
- `windows/mke2fs` – mke2fs from e2fsprogs 1.47.4 for ext2/3/4 on the PC, GPL, see `NOTICE.txt`
- `usb_format/app/sce_module/libc.prx` – GPL-3.0-or-later, see `NOTICE.txt`
- `usb_format/third_party/zstd` – zstd 1.5.7 (Meta Platforms) for the image backup, **BSD licence** (or GPL-2.0), see `LICENSE` there
- `usb_format/third_party/sqlite3` – SQLite 3.46.0 for the PS5's save database, **public domain**
- `usb_format/third_party/cjson` – cJSON 1.7.19 for `chives.json`, **MIT**, see `cJSON.h` there
- `usb_format/third_party/libdeflate` – libdeflate 1.26 (unpacking and CRC-32 only) for ZIP files from other tools, **MIT**, see `COPYING` there
- `usb_format/src/webfull.c` – full screen in the PS5 browser: search method and patterns follow BFpilot 0.5.2 (ItsBlurf), **MIT**, see `usb_format/third_party/bfpilot/LICENSE`; the idea comes from owendswang ([ps5-web-browser-fullscreen](https://github.com/owendswang/ps5-web-browser-fullscreen))
- `usb_format/web/index.html` – QR code based on Project Nayuki's design, **MIT**

Use at your own risk – back up important data first.

<div align="center"><sub>Developed by <a href="https://github.com/strongt1me">strongt1me</a> · for the PS5 community</sub></div>
