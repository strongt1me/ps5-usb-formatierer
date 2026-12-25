# Changelog

All notable changes to the PS5 USB Formatter. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
version numbers follow [Semantic Versioning](https://semver.org/). The files for every version are under
[Releases](https://github.com/strongt1me/ps5-usb-formatierer/releases). Deutsche Fassung: [CHANGELOG.de.md](CHANGELOG.de.md).

## [Unreleased]

## [2.6.87] – 2026-12-25

### Changed

- Built with the PS5 Payload SDK as of 2026-12-18: the formatter now also supports firmware 14.42 (SDK support: 1.00 to 14.42). The bundled tools for NTFS and ext4 (mkntfs, mke2fs) were rebuilt with it, so they support it too.

## [2.6.86] – 2026-12-23

### Changed

- Web page and PS5 app: after 2 minutes without any input, the page asks the formatter for its status only every 15 seconds instead of every 3. The next input asks again right away.

### Fixed

- Web page and PS5 app: after formatting, the page kept showing the drive as not mounted, and “Copy games …” and “Move games …” were missing. The PS5 mounts a drive again only a few seconds later; the page now notices by itself when a drive is mounted, plugged in or removed, and reloads drives and games. Both buttons are now always shown: without another mounted drive they are greyed out, with a note saying what is missing.
- PS5: the start code of the PS5 Payload SDK read memory that had already been freed whenever the formatter or its tools for NTFS and ext4 ended. They are now built with the fix from the original SDK (also two buffer fixes there that the formatter does not use); the SDK 0.52 pre-release did not have them yet.

## [2.6.85] – 2026-12-23

### Changed

- Built with PS5 Payload SDK 0.52: the formatter now also runs on firmware 14.23 and 14.40 (SDK support: 1.00 to 14.40). The bundled tools for NTFS and ext4 (mkntfs, mke2fs) were rebuilt with it, so formatting with these file systems works there too.

## [2.6.84] – 2026-12-19

### Changed

- Diagnosis report (`/api/diag`): it now also lists the last messages about switching the PS5 menu for the full screen.

### Fixed

- PS5 browser: when the page was opened again without restarting the formatter, the □ button sometimes behaved like the console's own button: first to the normal size without the title bar, then to a small card. The console's menu reloads the browser card from time to time, and the formatter kept changing the old copy. It now searches again at every opening and once more after the page has opened, and changes every copy it finds.
- After rest mode the formatter no longer accepted any connections but kept running in the background. The home screen tile then started a second one. It now checks its port right after waking up and opens it again. If another formatter has taken over in the meantime, it ends itself and notes this in the diagnosis report.

## [2.6.83] – 2026-12-18

### Added

- PS5 browser: a “Full screen” button in the header switches the page between the browser window and the full screen. The last choice is remembered, and the home screen tile then opens the page that way. The □ button switches too, without reloading the page. While a job is running the button does nothing, and if the console does not support it, the button disappears. Tested on firmware 12.00.

### Changed

- Web interface: the game list is only redrawn when something has changed. Until now it was rebuilt every second or so while drives were being searched and folder sizes were being counted, which made the PS5 browser sluggish with long lists. Sorting long lists is faster too.
- Faster with many games: looking up the files that belong to a game no longer searches the same folders twice, and preparing the deletion of many games takes less work.

### Fixed

- **Important:** Copying games: if an interrupted copy was continued and files had been deleted or renamed in the original since then, the old files stayed in the copy and ended up in the finished game, although the message said “copied and verified”. They are now removed before the copy continues.
- Image backup of FAT32 drives whose two allocation tables are not kept in sync (rare): the formatter always read the first table, even if only the second one was valid. Files could then be missing from the backup. It now reads the valid table.
- Image backup as a download: the formatter checks again that the same drive is still connected before it starts reading. A drive swapped between the request and the download was backed up without notice.
- Restoring saves: if the save database could neither be written nor put back, the next start of the formatter now puts it back. Until now the note needed for that was deleted.
- When the formatter is stopped, a request that is still open can no longer start a new job.
- If another program stops the formatter while it is mounting or unmounting a save, it now finishes that step first. Until now it ended with changed system rights in the middle of it.
- Web interface: sorting by title ID put games without an ID first instead of last. “Refresh” now also counts the size of folder games again.
- PC program: closing the copy dialog or the update window while it was still working showed an error window (“invalid command name”).
- PC program: the margins and line lengths of dialogs now follow the Windows display scaling, so dialogs no longer look cramped at 150 % and more.
- PC program: if the helper cannot start because it finds no suitable folder or cannot create its result file, the message now says so instead of only showing a code.

## [2.6.82] – 2026-12-17

### Fixed

- **Important:** Copying games, backing up saves as a ZIP and creating checksum lists for game folders: if a drive failed while the formatter was reading the contents of a folder, the folder counted as complete. The files after that point were missing, but the message still said “copied and verified” – and the originals could then be deleted. The job now stops with an error message and nothing incomplete is kept as finished.
- Copying games, deleting PKG files, changing saves, registering the tile and formatting a mounted drive were refused with “A game or an app is running” although the game had been closed: the PS5 sometimes leaves an almost empty folder behind, and it stayed that way until the next restart. Such leftovers no longer count as a running game.
- After backing up or restoring a save as a ZIP, the formatter left the PS5's internal usage count of the root folder one too low when it ended. The count now comes out even. It is possible, but not proven, that this kept a console from coming back up after “Restart”.
- Game list: a second copy of a `.ffpfs` or `.ffpfsc` image was listed without its title ID and could not be deleted in the formatter, because ShadowMountPlus ignores duplicates and only the PS5 itself can open these images. The copy now takes the ID and name from the original if file name, size and samples of the content match.
- Dialogs in the PS5 browser were much too low when the interface was enlarged, so their buttons were cut off at the bottom. Dialogs now use the full height of the window, and the buttons always stay visible, even with long content. Long dialogs open at the top instead of somewhere further down.

## [2.6.81] – 2026-12-08

### Fixed

- Two identical sticks (same serial number and size) that the PS5 has not mounted were shown under the same name (`usb1`). Each now gets its own number and keeps it when the PS5 mounts the other one, and messages after unplugging and replugging during a job name the stick itself, not a twin that was removed.
- Holding ○ to close the app: if the PS5 shell did not answer a close request, later requests were ignored until the formatter restarted. After 10 seconds a new request goes through.
- Web interface: in the PS5 browser the language menu in the header was larger than the buttons next to it – it now has the same font and height, and the “Size” setting scales both alike. On narrow phone screens the tabs wrap into a second line instead of scrolling sideways (“Format” was cut in half), and the search field above the game list takes the full width. Button icons are hidden from screen readers, which read only the button text.
- Web interface and PC program: the backup buttons in English, Italian and Spanish now use a verb that matches the text around them – for drive images “Back up”, “Salva” and “Guardar” (as in “Salva immagine in” and “Guardar imagen en”), for saves “Back up”, “Esegui backup” and “Copiar” (as in the guide). Before, some read “Backup” or “Copia”, and the PC program used the words for images on the saves button as well.
- PC program: in the game, image, unfinished backup and PKG lists the right-hand column (size, date) was cut off for long entries – it now widens to fit. In the partition editor long file system names such as “HFS+ (Mac OS Extended)” were cut off and a long volume label squeezed the unit and type columns, and in the partition bar a label could run into the next partition with display scaling – a label that does not fit is now shortened (“HFS+ 8 GB”, otherwise just the number). The internal PS5 storage was labelled with the German word “intern” in every language; it now reads “internal” as in the web interface.
- README: the screenshots show the current interface again, and the screenshots of the PC program no longer have black borders.

## [2.6.80] – 2026-12-08

### Changed

- Web interface in the PS5 browser: ○ no longer closes the app straight away. A short press closes an open dialog, otherwise it asks “Close the app?”; holding ○ down closes the app – the formatter brings the home screen to the front, like the PS button (as in the PS5 Cooling & System Center). The formatter keeps running in the background. After “Turn off formatter”, ○ closes the browser at once as before. “Back to the formatter” in the guide now goes back in the PS5 browser's history instead of opening the interface again.
- Drives the PS5 has not mounted (for example an NTFS stick, or a stick that is still empty) are now also shown as `usb0`, `usb1` … instead of the device name (`da2`) – in the drive list, in messages and in the history, in the web interface and in the PC program. They get the lowest number that no other drive is using and keep it until a mounted drive needs it. The PS5 assigns its own number only when it mounts the drive, so after mounting the number can change.

### Fixed

- PC program: 2.6.79 checked whether the PS5 can be reached by connecting to its ELF loader (port 9021) – for the loader every such connection is an empty load attempt, and while no formatter was running it happened on every query. It now asks the PS5 over its discovery protocol (DDP, UDP 9302), which answers in rest mode too; the ELF loader is only contacted to send the ELF.

## [2.6.79] – 2026-12-08

### Fixed

- PC program and `tools/ps5_deploy.py`: on a PS5 that silently drops connections to closed ports instead of refusing them, “Send ELF” reported “is not responding (port 8190)” and `update` stopped with “state unclear”, although no formatter was running – the ELF was not sent. A port that does not take the connection now counts as free; whether the PS5 itself can be reached is shown by its ELF loader (port 9021). The formatter on the PS5 was not affected.

## [2.6.78] – 2026-12-08

### Added

- The guide (manual with troubleshooting FAQ) is now attached to every release as a PDF in all five languages of the app: `USB-Formatierer-Guide-en.pdf`, `-de`, `-it`, `-es` and `-fr`.

### Changed

- **Important:** **The formatter now runs on port 8190 instead of 8090** – the address is `http://<PS5-IP>:8190`; please update bookmarks. If another program on the PS5 already uses 8190, it takes the next free port (8191, then 8192 and so on up to 8199) instead of not starting; the “ready” notification shows the address with the port. **Update the PC program as well:** older versions only look on port 8090 and do not find the new formatter. If an old formatter is still running on the PS5, turn it off first (“Turn off formatter” in its web interface, or restart the PS5) – otherwise it keeps running on 8090 next to the new one. The app tile, the PC program (connect and network search) and `tools/ps5_deploy.py` look for it on 8190 to 8199; if a formatter is already running on one of these ports, no second one starts. Its answers carry the header `X-USB-Formatter`, so it can be told apart from other programs.
- Save games: ProsperoEden is now listed simply as “ProsperoEden” – as user name and as tag, like in the PS5 Cooling & System Center. Raw backups made with 2.6.77 are shown the same way.

### Fixed

- Drive names like on the PS5 (`usb0`, `usb1`) now also appear for image backups, unfinished backups and backup targets on a drive that is not plugged in at the moment, and in the history and the image lists of the PC program – they still showed the device name (`da1`). Entries in the history from before 2.6.75 keep the old name; it was not recorded back then.

## [2.6.77] – 2026-12-07

### Added

- Save games: the save data of ProsperoEden (`/data/prosperoeden`) appear as one entry “ProsperoEden”, as in the PS5 Cooling & System Center. They are backed up and restored with the raw backup in the same format (made-up user `00000000`, title `PPSA99008`), including the state before and the check afterwards; “Back up all” takes them along. “As ZIP” is refused for them – they are ordinary files.

### Changed

- Importing a PS5 save ZIP over a save the user already has now rebuilds it inside a copy of the console's own save image instead of a freshly created one, as Garlic SaveMgr 2.0 intends: newer games reject a freshly formatted image as corrupted. Size, header and block counts stay those of the existing save (also for copy-on-write images); `param.sfo` and the save database get its block counts. A new image is only created when the user does not have the save yet or the files do not fit.

## [2.6.76] – 2026-12-05

### Added

- "As ZIP …" exports one ZIP file per save (with the real `sce_sys/param.sfo`, `chives.json` for PS5 saves – the same format as Cooling Center and Garlic SaveMgr) to `PS5-Sicherung/Spielstand-ZIP` or as a browser download, for another console or user. Existing files are never overwritten; a cancelled or failed run removes its ZIP files again. ZIP backups of older versions (`game_saves`) still appear under "ZIP files".
- Unfinished backups (marker `.ps5cc-unfertig`, e.g. after a power cut) are counted and pointed out, but not offered.
- Backing up, checking, restoring, exporting and importing saves can be cancelled.

### Changed

- Save games are backed up exactly like the PS5 Cooling & System Center does it: "Back up …" copies the selected titles unchanged and encrypted to `PS5-Sicherung/Spielstaende/<date_time>` (USB drive or internal) with `manifest.json` and `pruefsummen.sha256`; every file is read back and compared with its checksum. Both programs see and use each other's backups. Such a backup fits only the console it was made on.
- "Restore …" lists the backups ("Backups") and the ZIP files ("ZIP files") together: titles of a backup can be restored on the same console, "Check" compares every file of a backup against its checksum without changing anything. Backups of another console are marked and cannot be restored there.
- Before restoring a backup or importing a ZIP, the current state of the title is kept as a backup of its own ("State before restore" / "State before import") – on the drive of the backup, at the ZIP's location or at the location chosen for an upload. If it cannot be saved, nothing is changed; files that the backup does not contain are removed on restore.
- Web interface and PC program use the new terms ("Import", "Imported") for ZIP files; the job history names the new jobs.

### Fixed

- A drive's name (usb0, usb1 …) is remembered per stick (serial number and size) instead of per device name, so another stick on the same port no longer shows the old name. Locations in the backup list carry the name, and messages name the drive as usb0 even while it is unmounted for the job.

## [2.6.75] – 2026-12-05

### Changed

- Drives are now shown as usb0, usb1 … (the names the PS5 uses) instead of da0, da1 … in the web interface, the PC program and the messages. A drive that is not mounted still shows its device name.

## [2.6.74] – 2026-12-01

### Fixed

- PC program: "Cancel" during an image backup to the PS5 and "Resume …" for a partial backup only showed "Unexpected error" – the backup could not be cancelled or resumed from the PC. Both work again.
- Authenticity check: on fake sticks whose address wraps around at a power of two but that hold even less memory, the reported "real" size was too large and included an area that swallows data. The real size now never reaches beyond the first lost spot (quick and full check). If the address wraps around at an unusual boundary (not a power of two), the quick check now finds it exactly instead of reporting a multiple of it.
- "Repair" (exFAT) often fixes errors by removing damaged entries – a folder then disappears with everything in it. The result now says so instead of only "errors found and fixed"; the guide mentions it too.
- Restoring an image: if it is cancelled or fails part-way, the beginning of the target is erased, so neither the PS5 nor the PC mounts a half-overwritten drive with broken content. Cancelling during the final read-back says that the image was written completely (before: "only partially written").
- PS5: before a stick is unplugged by software, pending writes are flushed to it first.
- Renaming FAT32 with a damaged boot sector: if the entry would lie outside the partition, really nothing is changed now (before, the label in the boot sector was already rewritten).
- PS5 formatter: it could end in the middle of a save job when a browser or the PC program disconnected at the wrong moment. A save download no longer starts once quitting has been accepted, and the history entry is written before a job reports "done".
- Web interface: read requests to the formatter coming from other websites are rejected as well (so far only changing ones), and its responses can no longer be embedded in other pages.
- Web interface: "Clean up …" is also offered when no game is left on the drive (leftover checksums, backport folders, old saves). The dialog names old saves correctly, and restoring an uploaded save no longer claims it cannot be undone – the previous state is stored with the backups first.
- PC programs: closing the window now says truthfully that a cancellable job (check, speed, image backup/restore) is cancelled; before it claimed the job would continue. A failed "Cancel" (e.g. Wi-Fi dropout) can be repeated, and the copy queue is only cleared once the PS5 has accepted it.
- PC programs: if a queued copy cannot start for a general reason (a game is running, connection lost), the queue stops and keeps its entries. A lost connection and a game list that could not be loaded are shown instead of "Connected" / "searching …". A rejected image upload shows the PS5's reason instead of "[WinError 10054]"; a failed backup download shows the PS5's message.
- PC programs: very large slow drives are no longer taken for "not responding" after 30 minutes on the same percent. Image files on mapped network or subst drives work (the path is resolved before the administrator prompt); a temp folder behind a link no longer ends in "helper ended unexpectedly". Rename and back up now say beforehand that the drive is disconnected for it.
- PC programs: responses from the PS5 are limited in size, redirects are not followed, game pictures are checked before display and suggested file names are cleaned. The AppImage only replaces itself when GitHub supplies a SHA-256 checksum; otherwise it offers the download.
- Windows helper: if the Windows drive cannot be determined, no drive is offered at all; between repeated ext4 attempts the drive is checked again; a redirected output file is removed through its handle.
- Guide and README: licences of SQLite, cJSON, libdeflate and the QR code added; "Update now" of the AppImage, the collected ZIP when downloading several saves, old saves in "Clean up", the saves tab, managing images (check, delete, keep or discard a partial backup) and what can be cancelled are described correctly; button names match the interface.
- Release tooling: a release now requires green CI runs for the commit, the layout test really runs in CI, and the PS5 update uploads under a temporary name first.

## [2.6.73] – 2026-11-30

### Fixed

- Formatting: a size or allocation unit that does not fit the file system (too many clusters for FAT32, an exFAT cluster smaller than a sector, FAT32 on more than 2 TiB …) is now rejected before anything is written. Until now the old partition table was already deleted when the error appeared – on the PS5 and in the PC programs' partition editor.
- Image backup: resuming checks the saved state before using it; damaged GPT values on the drive no longer cause overflows.
- Re-registering a stick without a serial number on the PS5: besides the size, the drive ID from its contents (disk signature, volume serial number) must match, so a second stick of the same size plugged in meanwhile is not taken.
- Saves: a recovery record left over after an aborted import can no longer reset the save database again later; a database that has changed since is left alone (with a note). The record of an interrupted import is only completed when the new save really is in place. The error message no longer says "everything is as before" when the old save could not be fully put back, and an old save left next to it is kept instead of deleted.
- Moving games: leftover staging folders are only used if they are real folders, never links pointing elsewhere. "Discard" of a partial backup can no longer delete a finished backup through a link. Deleting or discarding a backup cannot overlap with a job that starts at the same moment. "Clean up" treats a folder as occupied when in doubt (too deep, unreadable).
- Web interface: the controller focus stays on the game list while it is redrawn (sizes, library scan), also after closing the game details. A copy queue restored after reloading only keeps entries whose drives are clearly identified; a job started by hand no longer slips in between queue items; "Select older version" only selects visible games; the update notice can be opened with the controller on the PS5; switching the language updates all texts.
- Help: cancelling a copy keeps the partial copy (copying the same selection again resumes it) – the guide said the opposite; copying, the queue, checksums, "Check games" and "Clean up" are now described.
- PC programs: a helper that no longer responds is waited for and no new job starts on that drive while it keeps running (before, the program unlocked while it might still write); closing the window while the administrator prompt is open asks first; update errors are translated and an unexpected error no longer leaves the update stuck; a damaged history file can no longer turn a successful job into an error.
- "Cancel" now applies only to the job it was pressed for: the web interface and the PC programs send its number, and a job that has already finished is no longer cancelled in its place – not the next one from the copy queue or another browser.
- Copying or moving to a USB drive is refused if a different stick has been plugged in under the same name since the list was loaded.
- Old saves that an import had to keep next to the current one now appear in "Clean up" for the internal storage and can be deleted there.
- "Re-register tile" also works right after the app folder was copied anew: if ShadowMountPlus does not list the app yet, it starts a scan instead of refusing.
- An unnamed HFS+ volume or GPT partition gets its default name in the chosen language instead of always in German.

## [2.6.72] – 2026-11-20

### Fixed

- Saves: an import interrupted by a crash or power loss is no longer rolled back while a game is running, and no longer over a save the game has used since then (it is completed instead). If putting a file back fails, the formatter says so and tries again at the next start instead of reporting success; after an aborted database step the previous save database is restored too.
- Saves: a PS4 import now also finds its owner template among the game's own PS4 saves when the user has many PS5 saves.
- Saves: quitting the formatter is refused while a save download is running; a selection too large for one ZIP is reported before the download starts; the upload of a save ZIP can be cancelled already while it is being received; two backups of the same save in one batch are reported as a conflict (HTTP 409).
- Web interface: after uploading several save ZIPs, the summary per file stays visible instead of being replaced by the last file's result.
- Saves: half-created new files of an import that was interrupted before its recovery record (`*.usbfmt-neu`) are removed at the next start; the duplicate check of a batch now covers over 300 saves and refuses instead of silently skipping when full.
- One device with many slow or idle connections can no longer lock out the others: up to 24 connections, at most 8 per device; an image upload is refused right away while another job runs.
- PC programs: restoring several save ZIPs no longer hangs if the formatter on the PS5 is restarted meanwhile; the update check no longer stops silently when a download is cut off.

## [2.6.71] – 2026-11-20

### Changed

- Built with PS5 Payload SDK 0.50: the formatter now also runs on firmware 14.20 and 14.22 (SDK support: 1.00 to 14.22).
- GitHub in English: `CHANGELOG.md` is now English, the German changelog is `CHANGELOG.de.md`; release notes show English first with German to expand. “What's new” in the web interface and the PC programs loads the matching file.

## [2.6.70] – 2026-11-19

### Changed

- Saves are now handled like in the PS5 Cooling Center, so they work in PS5 and PS4 games after importing – also for another user or on another PS5:
  - Backup: the PS5 opens a copy of the save; the ZIP holds its files (with the real `param.sfo`) and, for PS5 saves, `chives.json` – the same format as the Cooling Center and Garlic SaveMgr, whose ZIP files can be imported too.
  - Import: the PS5 creates a new image (PS4: with a new key), sets account, user and owner value to the chosen user, checks everything and adds the save to its save database (backed up first). On any error everything stays as it was.
  - The web interface and the PC program ask which user to import for.
  - As in the Cooling Center: choosing one save of a game backs up all saves of that game (such as `SaveData` and `sce_sdmemory`), each as its own ZIP. Before importing, the game's current state is backed up internally (`…vorher-<date>.zip`, the three newest are kept, in the “Restore” list); if that fails, nothing is imported.
  - Also as in the Cooling Center: saves of apps (such as YouTube) are left alone; right before replacing, the formatter checks once more whether a game was started and whether the save database is in order; if one save of a game fails during backup, the backups of that game already written are taken back; the same save twice in one job is refused; several ZIP files can be uploaded at once (the previous state is backed up only once per game).
  - As in Cooling Center 1.88.0: a replacement cut off by power loss, a crash or a restart is finished or undone at the next start (and before the next import) (record `save_import.journal`); the database is only put back when something was really written; the ZIP no longer contains the account ID (the import writes the target user's); the save service identity is used only for mounting and unmounting; the ten newest copies of each user's save database are kept; if an old save cannot be read out before it is replaced, a raw copy is kept (folder `roh`).
  - Beyond the Cooling Center: for newer PS5 saves, the import reads the owner value from the image header (where their real `param.sfo` lives), so the game's own save serves as the template instead of another one; a note that applies to several saves appears only once in the message.
  - Backup and download refuse while a game is running. Backups in the old format (encrypted container with `metadata.json`) are no longer offered; the timestamp repair (`/api/saves/times`, `tools/ps5_fix_save_times.py`) is gone.

## [2.6.69] – 2026-11-19

### Added

- Source for itsPLK's PS5 Payload Manager: add `https://github.com/strongt1me/ps5-usb-formatierer/releases/latest/download/payload-manager.json` under Settings → Manage Sources → Add Source to download and update the ELF there (with SHA-256 check).

### Fixed

- Copying and cleanup no longer follow links: a `.usbfmt-move` staging folder or a backports folder pointing elsewhere could delete files there.
- Cleanup: very long backport paths are no longer truncated (that could have hit a different folder); more than 256 entries at once are refused instead of silently skipped.
- Image backup: an NTFS or FAT16 drive without a partition table is backed up completely; previously part of the end could be missing. The same for exFAT with two FATs or a damaged cluster count.
- Renaming a FAT32 volume whose sector size differs from the drive no longer writes the label into the FAT; with a damaged file system nothing is ever written outside the partition.
- PS5 app: verifying games and the game list no longer block the library for minutes; no more memory leak when polling game sizes; errors while uploading an image arrive instead of a connection reset.
- Web interface: formatting also warns for a drive that just appeared and whose games have not been read yet; an open rename box can no longer rename a different stick after the drive changed; stalled replies no longer freeze the page; the PS5 controller keeps its place in the save games list.
- PC program: rename, check/repair and eject always use the drive from the dialog; before formatting or restoring it checks that the same card or stick is still inserted; with two windows each shows the PS5 it is really connected to; an existing backup is no longer replaced without asking; on Linux the window no longer freezes while checking dark mode.

## [2.6.68] – 2026-11-13

### Added

- Diagnostic report: if the formatter ended without a stop command, the next start detects why – the PS5 was restarted or switched off, went into rest mode or had its clock set, or the formatter crashed or was killed (section "Unexpected ends", also in `tools/ps5_deploy.py status`).

## [2.6.67] – 2026-11-13

### Changed

- PS5 app: a language chosen in the app stays set again (in 2.6.66 it only applied until the next start); without a choice the PS5 system language applies, otherwise English.
- The web interface loads faster: page and help are sent compressed (about 103 instead of 338 KB and 46 instead of 172 KB) and are only reloaded when they have changed.
- While idle, the web interface polls a single address (status including settings) and pauses while the page is not visible; on a PC or phone it polls the controller only once one is connected.

## [2.6.66] – 2026-11-12

### Changed

- PS5 app: at start the PS5 system language is used; if the app does not have it, English (previously German). A language chosen in the app applies until the formatter starts again.

## [2.6.65] – 2026-11-01

### Added

- Changelog in English (CHANGELOG.en.md).
- "What's new" in the PC programs shows the changes of every version since the installed one; in the web interface a click on "New version … available" shows them as well.

## [2.6.64] – 2026-10-31

### Removed

- Web interface: tab switching with L1/R1 – it did not work on the PS5. L2/R2 still scroll.

## [2.6.63] – 2026-10-31

### Changed

- Web interface: "Stop formatter" is now called "Turn off formatter" (button, dialog and message, all languages).

### Removed

- Help: note about tab switching with L1/R1.

## [2.6.62] – 2026-10-31

### Added

- "Mounted" badge in the game list, filter "Only mounted" (web interface) and sort order "Mounted" (program).
- "Unmount and continue" when "Re-register tile" fails because of a mounted game.
- Web interface on the PS5: L1/R1 switch tabs.
- The PS5 notification "stopped" names the source of the command; every stop is logged to `/data/usb_format/quit.log`.
- Diagnostic report with the last stop commands and notable kernel log lines.
- Linux AppImage: "Update now" downloads only the changed parts (zsync, also usable with AppImageUpdate).

### Changed

- Web interface: "Quit" is called "Stop formatter"; the dialog explains that the PS button is enough to close the app.
- The ShadowMountPlus message "a game is still mounted" is shown in plain words instead of an English error.

## [2.6.61] – 2026-10-30

### Added

- Web interface on the PS5: L2/R2 scroll the page, the harder you press, the faster.

### Changed

- Games and PKG: the first drive with games is preselected; empty lists say what to do; copy, move and delete appear only once something is ticked.
- Formatting turns red only once a drive is selected; an SSD preselected for games is never taken over.
- Save data: shorter texts and dates in the format of the language.
- Tools: all buttons in one row, below them the reason when they are disabled.
- The window keeps its size in all modes and tabs.

### Fixed

- The fPKG/PKG explanation disappeared as soon as packages were loaded.

## [2.6.60] – 2026-10-30

### Added

- Game details show whether ShadowMountPlus has mounted the game, plus patch and DLCs – with unmount/mount and removal of patch or DLCs.
- Duplicate games: "Deactivate older version …" or "Deactivate surplus copy …" (`.off` extension instead of deleting).
- After ejecting, the drive shows "can be unplugged"; a stick plugged back in appears by itself.

### Changed

- Web interface: more space between the checkboxes and the edge, calmer list when activating/deactivating.

## [2.6.59] – 2026-10-29

### Added

- "Activate / Deactivate …": images (`.ffpfs`, `.ffpfsc`, `.ffpkg`, `.exfat`) get or lose the `.off` extension, so ShadowMountPlus no longer mounts them. Deactivated games are shown as such.

### Changed

- Deactivated copies do not count as duplicate games; verify, checksums, copy, delete and clean-up take them into account.

## [2.6.58] – 2026-10-29

### Fixed

- PS5 USB Formatter: crash while loading game pictures without a connection to the PS5 (this is why 2.6.57 lacked the Linux builds).

## [2.6.57] – 2026-10-29

### Changed

- Game pictures: large pictures in UFS2 images are shown too; games without a picture are not requested again on every refresh.
- Eject: the note "needs ShadowMountPlus 1.7" appears only when that is certain; a ShadowMountPlus started later is detected.

### Fixed

- PS5 USB Formatter: settings were lost with a broken or locked settings file; after switching to another PS5 its details did not apply.

### Security

- "Compare contents" is robust against manipulated images: detects directory and FAT loops, can be cancelled and limits memory and scope.

## [2.6.56] – 2026-10-29

### Added

- "Eject" safely unregisters a drive via ShadowMountPlus 1.7.
- Game pictures in the game list (ShadowMountPlus preview or `icon0.png`, also from images).
- ShadowMountPlus version in the footer; functions that need 1.7 are disabled without it.
- Speed history per drive as a small chart, clear drops marked red.
- Diagnostic and error reports with firmware, ShadowMountPlus version and kernel extensions.

### Changed

- The ShadowMountPlus log (`debug.log`) is read only when its API does not answer.

## [2.6.55] – 2026-10-29

### Added

- Note about possible wear when a stick reads clearly slower than before.
- "Compare contents" also compares an image (exFAT, UFS2) with a game folder.

### Changed

- Built with PS5 Payload SDK 0.45 (firmware 14.00/14.10).
- The Linux builds still run from glibc 2.35 on.

### Fixed

- Game folders with `eboot2.bin` (ShadowMountPlus 1.7) counted as "incomplete".

## [2.6.54] – 2026-10-29

### Changed

- The project licence is included with the Windows programs and AppImages.

### Fixed

- Settings of "On the PC – free formatting" were lost since 2.6.52.
- Help: keyboard shortcuts and mode names corrected.
- "Compare contents" rejects the same game twice; the Windows queue finds its target after a mode switch; CSV history in local time.

## [2.6.53] – 2026-10-29

### Fixed

- Web interface: search field, checkmarks, sizes and dialog buttons look right in the PS5 browser.
- PC programs: scroll bars only when needed; "Searching …" instead of "no USB drive found" while searching.

## [2.6.52] – 2026-10-29

### Fixed

- Two windows of the same program no longer overwrite each other's settings.
- Identical sticks without a serial number are not silently selected after reloading.
- Linux: btrfs partitions are detected and unmounted.
- Windows: an image that lies on the target stick via `subst` or a local share is detected.

## [2.6.51] – 2026-10-29

### Fixed

- Clean-up wrongly reported files as orphaned while loading or in very full folders.
- Copy, verify and clean-up failed with more than about 56 entries.
- A cancelled save data upload left a file open.
- A crafted image file with a nonsensical size crashed the formatter.
- Queue: the target is found by serial number; the web queue got stuck on "running".
- Windows app: the copy dialog froze with a slow PS5; error when closing during a request.
- Linux: the helper checks again right before writing that the same drive is still plugged in.
- PS5 search on Linux scans all network adapters.

## [2.6.50] – 2026-10-29

### Added

- "Compare contents" checks two copies of the same game byte by byte.
- Folder games without `eboot.bin` or title picture are marked "incomplete".
- Target selection shows the last measured read speed.
- Save the history as CSV.

### Changed

- Windows app: the copy queue survives a restart.

## [2.6.49] – 2026-10-28

### Added

- Web interface: probable copies (same version and size) are detected.

### Changed

- Web interface: the copy queue survives reloading the page.
- Target selection shows "not enough space" and the FAT32 limit right next to the drive.

## [2.6.48] – 2026-10-28

### Added

- "Clean up" finds orphaned checksums, dump infos, backport folders and empty game folders.
- Checksum lists for folder games (`<Name>.manifest.sha256`).
- Queue for copy jobs.
- Web interface: diagnostic report in the footer.

### Changed

- Speed and remaining time restart with every step.

## [2.6.47] – 2026-10-28

### Added

- Partial copies of cancelled copy jobs are shown and can be discarded.
- "Create checksum" puts a `.sha256` next to images.
- Game details by click or double-click.
- "Select older version" for duplicate games.

### Fixed

- Web interface: button bars stuck out over the edge on narrow screens.

## [2.6.46] – 2026-10-27

### Added

- A cancelled copy can be resumed.
- "Verify games" checks images against their `.sha256`.
- Searchable game list in the web interface; dialogs show the free space afterwards.
- Windows app: `fehler.log` and "Copy report" (Ctrl+Shift+B).

## [2.6.45] – 2026-10-27

### Fixed

- The Windows programs were missing from release 2.6.44 (CI test); otherwise the same as 2.6.44.

## [2.6.44] – 2026-10-27

### Fixed

- Windows: further protection against crashes with an open drop-down list in dialogs.

## [2.6.43] – 2026-10-27

### Changed

- Web interface: tab "Games" capitalised in the other languages.

## [2.6.42] – 2026-10-27

### Fixed

- Windows: crash (`KeyError: 'popdown'`) with an open drive list in the copy dialog.

## [2.6.41] – 2026-10-26

### Added

- Pre-check before copying: a target that is too small or the FAT32 limit are reported right away.
- PKG files compared with the PS5: newer, already installed or older; required firmware.
- Copy speed below the progress bar; deleting PKG files can be cancelled.

## [2.6.40] – 2026-10-26

### Fixed

- Restoring save data: a request with a path without slash could crash the formatter.
- The header checkbox selects only the newest version of each save; the old PS4 key is restored on errors.
- Hidden save data of other users is not backed up.
- Formatting writes the boot sector last.
- Memory leak, thread safety and other minor bugs.

## [2.6.39] – 2026-10-26

### Changed

- Windows program: wider save data list.

## [2.6.38] – 2026-10-26

### Added

- PKG tab: game name, version, type and required firmware from the packages.
- "Copy to …" for PKG files.

### Fixed

- A partially failed deletion is reported as such.
- Related files stay as long as another copy uses them.
- Windows program: lists after a theme/language change, sizes of folder games, freezing on network requests.

## [2.6.37] – 2026-10-25

### Changed

- Tabs depend on the selection: internal storage shows games, PKG and save data; drives also show tools and formatting.

## [2.6.36] – 2026-10-25

### Changed

- With internal storage selected there is no "Format" tab.
- Related files are determined once per search (faster).

### Fixed

- Crash when resuming an image backup (access to freed memory).

## [2.6.35] – 2026-10-25

### Added

- "Copy games …" – like moving, but the originals stay.

## [2.6.34] – 2026-10-25

### Changed

- Tab "Save data" is called "Save data on the PS5".

## [2.6.33] – 2026-10-25

### Fixed

- PS4 packages were wrongly shown as fPKG in 2.6.32.

## [2.6.32] – 2026-10-25

### Added

- Distinction between fPKG and PKG for PS4 packages (withdrawn in 2.6.33).

## [2.6.31] – 2026-10-25

### Fixed

- The progress bar of the PC search stopped with sleeping disks.

## [2.6.30] – 2026-10-25

### Changed

- Backport folders are found like ShadowMountPlus does and are taken along when copying and moving.

## [2.6.29] – 2026-10-25

### Added

- Copy, move and delete games on internal storage and on `/mnt/extN` – including related files.

## [2.6.28] – 2026-10-25

### Added

- Move and delete PKG files.

### Fixed

- The progress bar stayed at 0 % while a sleeping disk spun up.

## [2.6.27] – 2026-10-24

### Added

- Windows program with tabs like the web interface (games, PKG, save data, tools, format).
- Tools on the PS5 also in the PC program: measure speed, check & repair, rename, image backup.

## [2.6.26] – 2026-10-24

### Added

- PKG tab reads the package header: PKG/fPKG for PS5 packages, title ID and update for PS4 packages.

## [2.6.25] – 2026-10-24

### Added

- New interface with tabs, formatting inside a red warning frame.
- Type badges for games (dump folder, exFAT, ffpfs, ffpfsc, ffpkg).
- PKG tab with all `.pkg` files of the drive.
- Resume image backups and discard incomplete ones.

### Changed

- Reworked game list; sizes of folder games are determined in the background.

## [2.6.24] – 2026-10-24

### Changed

- Move dialog: note when ShadowMountPlus refuses to delete an original; neutral colour.

## [2.6.23] – 2026-10-24

### Added

- "Move games …" between drives, with a SHA-256 check of every file.

## [2.6.22] – 2026-10-24

### Added

- Web interface: sort the game list by name, size or title ID; size of folder games.

## [2.6.21] – 2026-10-24

### Changed

- Check report after formatting without warning colour.

## [2.6.20] – 2026-10-24

### Added

- Check report after formatting with individual results.
- Follow-up check of the freshly written exFAT file system.

## [2.6.19] – 2026-10-24

### Added

- Save data: previous versions of the backup (the newest and two before it are kept).
- The list shows the backup state; restoring compares with the current state.

## [2.6.18] – 2026-10-24

### Fixed

- The remaining-time line stayed after the job.

## [2.6.17] – 2026-10-23

### Changed

- Continuous progress bar for authenticity check, speed test and full formatting.
- Deleting games names the game.

## [2.6.16] – 2026-10-23

### Changed

- Progress of the image backup by used bytes; amount and remaining time below the bar.

## [2.6.15] – 2026-10-23

### Changed

- Save data: the containers of a game are shown only when expanded.

## [2.6.14] – 2026-10-23

### Fixed

- Setting the modification time of save data tries several system calls.

## [2.6.13] – 2026-10-23

### Fixed

- The timestamp repair for save data works on the PS5.

## [2.6.12] – 2026-10-23

### Added

- `POST /api/saves/times` and `tools/ps5_fix_save_times.py` to align save data that was already restored.

### Fixed

- Restoring save data reset the modification time, so games could no longer load the save.

## [2.6.11] – 2026-10-23

### Added

- Restore shows where a backup is stored.

## [2.6.10] – 2026-10-23

### Changed

- Save data grouped by game.

## [2.6.9] – 2026-10-23

### Added

- Back up and restore PS4 save data.

### Changed

- The system copy `sce_bu` is no longer listed.

## [2.6.8] – 2026-10-22

### Added

- Backing up and restoring save data can be cancelled.
- PS5/PS4 badge for each save.

## [2.6.7] – 2026-10-22

### Changed

- Real progress when backing up and restoring save data.

## [2.6.6] – 2026-10-22

### Added

- Game names in the save data list, multiple selection and backup to the PS5 or a USB drive.
- Restore from found backups or an uploaded ZIP.

### Fixed

- Backing up did nothing in the PS5 browser; extra error page when downloading.

## [2.6.5] – 2026-10-22

### Added

- Back up and restore PS5 save data ("Save data" page).

### Changed

- The Windows program builds its window in under a second.

## [2.6.4] – 2026-10-21

### Added

- "Last: …" at the drive shows the last job.

### Fixed

- For irreversible questions "Cancel" is preselected.
- Keyboard shortcuts no longer work during a job or with an open dialog.
- "Verify image" considered foreign `.sha256` files damaged.

## [2.6.3] – 2026-10-21

### Added

- Job history on the PS5 and in the PC programs.
- `SHA256SUMS` on every release.

## [2.6.2] – 2026-10-21

### Added

- "What's new" with download of the matching file.
- Update note in the web interface.
- Linux as AppImage and for ARM64.

## [2.6.1] – 2026-10-20

### Added

- Manage backups on the PS5 (verify, delete).
- Search and sorting in the game list; keyboard shortcuts; tooltips on buttons.

### Changed

- Theme "Automatic" follows the system even while running.

## [2.6.0] – 2026-10-20

### Added

- New interface of the PC programs in light and dark, with sidebar and drive cards.
- "Verify image" without writing back; delete backups on the PS5.
- Note about new versions.

### Fixed

- Error when switching from "On the PC – for PS5" to "On the PC – free".

## [2.5.11] – 2026-10-19

### Added

- Image backup of write-protected sticks and SD cards.

## [2.5.10] – 2026-10-19

### Changed

- PS5 USB Formatter: game list with checkboxes; larger window.

## [2.5.9] – 2026-10-19

### Fixed

- Write errors when writing back were reported as success.
- Freezing when opening "Back up …"/"Restore …".
- "Re-register tile" could hang.

### Security

- Windows checks again right before writing that the selected drive is plugged in.
- Images with a different sector size and images on the drive itself are rejected.

## [2.5.8] – 2026-10-19

### Added

- "Re-register tile", so that the PS5 shows the right version after an update.

## [2.5.7] – 2026-10-18

### Added

- Version check against the PS5 and offer to send the new build.

### Changed

- Image backup about six times faster (SHA-NI, zstd on up to four cores).
- Web interface: theme and quit at the top.

## [2.5.6] – 2026-10-18

### Added

- Progress bars while reading the drives, during the PS5 search and after "Send ELF".

### Changed

- The modes are called "At the PS5", "On the PC – for PS5" and "On the PC – free".

## [2.5.5] – 2026-10-18

### Fixed

- Web interface: the header wraps cleanly when space is short.

## [2.5.4] – 2026-10-18

### Changed

- Web interface: language selection at the top of the header.

## [2.5.3] – 2026-10-18

### Added

- Version display in all programs and on the app tile.

### Changed

- mkntfs 2026.9.28 and mke2fs 1.47.4.

## [2.5.2] – 2026-10-17

### Added

- Image backup in the PC program for sticks at the PS5, also to and from the PC.
- Dialog "Job not started" with the reason.

## [2.5.1] – 2026-10-17

### Changed

- Image backup skips empty areas (e.g. 8 instead of 53 seconds for an almost empty stick).

### Security

- While a game is running, mounted drives are no longer unregistered.

## [2.5.0] – 2026-10-17

### Added

- Image backup: back up whole drives as `.img.zst` and restore them, on the PS5 and on the PC.

## [2.4.9] – 2026-10-17

### Changed

- Documentation only: README extended with "Send ELF", PS5 search and mix-up protection.

## [2.4.8] – 2026-10-17

### Fixed

- Partition editor: only one bootable partition; impossible file systems are rejected before anything is deleted.
- Rename only with exactly one volume on the drive.
- Authenticity check: dead sticks as "defective", fake sticks with errors beyond the limit detected.

## [2.4.7] – 2026-10-17

### Fixed

- "Send ELF" reported success although the new build did not start.
- PS5 search on Linux fast again.
- Follow-up actions after a check always apply to the checked stick.

## [2.4.6] – 2026-10-17

### Added

- "Send ELF" sends the built-in formatter to the PS5 and replaces an older build.

## [2.4.5] – 2026-10-17

### Changed

- The PS5 search also finds the PS5 behind NAT (WSL, virtual machines).

## [2.4.4] – 2026-10-17

### Added

- "Delete games …" as a button in the PS5 app.
- Serial number check against swapped identical sticks.
- Developer footer.

### Fixed

- Linux: the programs did not start when `xrandr` is installed.
- A FAT32 label with umlauts prevented the connection to the PS5.

## [2.4.3] – 2026-10-16

### Fixed

- Re-plugging at the PS5 more reliable; NTFS/ext4 on slow sticks no longer report a premature error.
- The PC programs reach the PS5 with a configured proxy too.
- The file system choice matches exactly what the helper can do.

## [2.4.2] – 2026-10-16

### Fixed

- Soldered eMMC storage is no longer offered as an SD card.
- Cancelling before the first write still formatted.
- MBR partitions above 2 TB and HFS+ on large partitions.

## [2.4.1] – 2026-10-16

### Removed

- README: note about a planned Mac version.

## [2.4.0] – 2026-10-16

### Added

- Linux version of both PC programs.

### Fixed

- Windows: ext2/3/4 after a newly created FAT16/NTFS partition sometimes failed.

## [2.3.1] – 2026-10-15

### Changed

- Shorter warning at the top; licence GPL-3.0; new README in five languages.

## [2.3.0] – 2026-10-15

### Added

- Five languages (German, English, Italian, Spanish, French).
- Manual with a "Help" button.
- "On the PC standard" and a separate program `USB-Formatierer.exe` with all file systems.
- Expert mode for multiple partitions.

## [2.2.1] – 2026-10-15

### Fixed

- Windows program: the PC mode of 2.2.0 did not work.

## [2.2.0] – 2026-10-15

### Added

- "USB on this PC" in the Windows program.
- Delete games via ShadowMountPlus.
- Fake sticks are remembered and formatted only in their real area.

### Security

- Server parallel and robust against slow connections; Content Security Policy; checksum of the Windows helper.

## [2.1.7] – 2026-10-13

### Changed

- Windows program: the progress bar grows visibly; jobs started elsewhere are shown.

## [2.1.6] – 2026-10-13

### Changed

- Progress is shown in every open browser.

## [2.1.5] – 2026-10-13

### Changed

- Drop-down fields with their own subtle arrow.

## [2.1.4] – 2026-10-13

### Changed

- Main card slightly transparent and blurred.

## [2.1.3] – 2026-10-13

### Changed

- Main card without picture and slightly transparent.

## [2.1.2] – 2026-10-13

### Changed

- Main card without background picture.

## [2.1.1] – 2026-10-13

### Changed

- Authenticity test faster (at most 128 samples), with remaining time.

## [2.1.0] – 2026-10-13

### Added

- Web interface in two columns; size slider.
- `.ffpfs`/`.ffpfsc` games with title ID and name.

## [2.0.0] – 2026-10-13

### Added

- Web interface with tabs and drive cards.
- Show games and PKG files, detect duplicate games.
- Authenticity test, speed test, full formatting, folder template, rename.
- Check and repair exFAT; GPT from 2 TB.

### Fixed

- The app launcher tears down the sandbox cleanly.

[Unreleased]: https://github.com/strongt1me/ps5-usb-formatierer/compare/v2.6.87...HEAD
[2.6.87]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.87
[2.6.86]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.86
[2.6.85]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.85
[2.6.84]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.84
[2.6.83]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.83
[2.6.82]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.82
[2.6.81]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.81
[2.6.80]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.80
[2.6.79]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.79
[2.6.78]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.78
[2.6.77]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.77
[2.6.76]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.76
[2.6.75]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.75
[2.6.74]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.74
[2.6.73]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.73
[2.6.72]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.72
[2.6.71]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.71
[2.6.70]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.70
[2.6.69]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.69
[2.6.68]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.68
[2.6.67]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.67
[2.6.66]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.66
[2.6.65]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.65
[2.6.64]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.64
[2.6.63]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.63
[2.6.62]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.62
[2.6.61]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.61
[2.6.60]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.60
[2.6.59]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.59
[2.6.58]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.58
[2.6.57]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.57
[2.6.56]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.56
[2.6.55]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.55
[2.6.54]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.54
[2.6.53]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.53
[2.6.52]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.52
[2.6.51]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.51
[2.6.50]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.50
[2.6.49]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.49
[2.6.48]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.48
[2.6.47]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.47
[2.6.46]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.46
[2.6.45]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.45
[2.6.44]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.44
[2.6.43]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.43
[2.6.42]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.42
[2.6.41]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.41
[2.6.40]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.40
[2.6.39]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.39
[2.6.38]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.38
[2.6.37]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.37
[2.6.36]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.36
[2.6.35]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.35
[2.6.34]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.34
[2.6.33]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.33
[2.6.32]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.32
[2.6.31]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.31
[2.6.30]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.30
[2.6.29]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.29
[2.6.28]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.28
[2.6.27]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.27
[2.6.26]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.26
[2.6.25]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.25
[2.6.24]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.24
[2.6.23]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.23
[2.6.22]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.22
[2.6.21]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.21
[2.6.20]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.20
[2.6.19]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.19
[2.6.18]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.18
[2.6.17]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.17
[2.6.16]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.16
[2.6.15]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.15
[2.6.14]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.14
[2.6.13]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.13
[2.6.12]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.12
[2.6.11]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.11
[2.6.10]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.10
[2.6.9]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.9
[2.6.8]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.8
[2.6.7]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.7
[2.6.6]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.6
[2.6.5]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.5
[2.6.4]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.4
[2.6.3]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.3
[2.6.2]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.2
[2.6.1]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.1
[2.6.0]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.6.0
[2.5.11]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.11
[2.5.10]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.10
[2.5.9]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.9
[2.5.8]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.8
[2.5.7]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.7
[2.5.6]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.6
[2.5.5]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.5
[2.5.4]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.4
[2.5.3]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.3
[2.5.2]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.2
[2.5.1]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.1
[2.5.0]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.5.0
[2.4.9]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.9
[2.4.8]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.8
[2.4.7]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.7
[2.4.6]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.6
[2.4.5]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.5
[2.4.4]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.4
[2.4.3]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.3
[2.4.2]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.2
[2.4.1]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.1
[2.4.0]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.4.0
[2.3.1]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.3.1
[2.3.0]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.3.0
[2.2.1]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.2.1
[2.2.0]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.2.0
[2.1.7]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.1.7
[2.1.6]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.1.6
[2.1.5]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.1.5
[2.1.4]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.1.4
[2.1.3]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.1.3
[2.1.2]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.1.2
[2.1.1]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.1.1
[2.1.0]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.1.0
[2.0.0]: https://github.com/strongt1me/ps5-usb-formatierer/releases/tag/v2.0.0
