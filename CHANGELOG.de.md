# Changelog

Alle nennenswerten Änderungen am PS5 USB-Formatierer. Das Format folgt [Keep a Changelog](https://keepachangelog.com/de/1.1.0/),
die Versionsnummern folgen [Semantic Versioning](https://semver.org/lang/de/). Die Dateien zu jeder Version liegen unter
[Releases](https://github.com/strongt1me/ps5-usb-formatierer/releases). English version: [CHANGELOG.md](CHANGELOG.md).

## [Unveröffentlicht]

## [2.6.87] – 2026-12-25

### Geändert

- Gebaut mit dem PS5-Payload-SDK, Stand 18.12.2026: Der Formatierer unterstützt jetzt auch Firmware 14.42 (vom SDK unterstützt: 1.00 bis 14.42). Die mitgelieferten Werkzeuge für NTFS und ext4 (mkntfs, mke2fs) sind damit neu gebaut und unterstützen sie ebenfalls.

## [2.6.86] – 2026-12-23

### Geändert

- Webseite und PS5-App: Nach 2 Minuten ohne Eingabe fragt die Seite den Status des Formatierers nur noch alle 15 statt alle 3 Sekunden ab. Die nächste Eingabe fragt sofort wieder ab.

### Behoben

- Webseite und PS5-App: Nach dem Formatieren zeigte die Seite das Laufwerk weiter als nicht eingebunden, und „Spiele kopieren …“ und „Spiele verschieben …“ fehlten. Die PS5 bindet ein Laufwerk erst einige Sekunden später wieder ein; die Seite merkt jetzt von selbst, wenn ein Laufwerk eingebunden, angesteckt oder entfernt wird, und lädt Laufwerke und Spiele neu. Beide Knöpfe sind jetzt immer zu sehen: ohne ein weiteres eingebundenes Laufwerk grau, mit einem Hinweis, was fehlt.
- PS5: Der Startcode des PS5-Payload-SDK las beim Ende des Formatierers und seiner Werkzeuge für NTFS und ext4 aus schon freigegebenem Speicher. Sie sind jetzt mit der Korrektur aus dem Original-SDK gebaut (dazu zwei Puffer-Korrekturen, die der Formatierer nicht nutzt); der Vorabversion SDK 0.52 fehlten sie noch.

## [2.6.85] – 2026-12-23

### Geändert

- Gebaut mit dem PS5-Payload-SDK 0.52: Der Formatierer läuft jetzt auch auf Firmware 14.23 und 14.40 (vom SDK unterstützt: 1.00 bis 14.40). Die mitgelieferten Werkzeuge für NTFS und ext4 (mkntfs, mke2fs) sind damit neu gebaut, sodass auch das Formatieren mit diesen Dateisystemen dort klappt.

## [2.6.84] – 2026-12-19

### Geändert

- Diagnosebericht (`/api/diag`): nennt jetzt auch die letzten Meldungen zum Umstellen des PS5-Menüs für das Vollbild.

### Behoben

- PS5-Browser: Wurde die Seite erneut geöffnet, ohne den Formatierer neu zu starten, verhielt sich die □-Taste manchmal wie die der Konsole: erst normale Größe ohne Titelleiste, dann eine kleine Karte. Das Menü der Konsole lädt die Browserkarte ab und zu neu, und der Formatierer änderte weiter die alte Kopie. Jetzt sucht er bei jedem Öffnen neu und noch einmal, wenn die Seite offen ist, und ändert jede Kopie, die er findet.
- Nach dem Ruhemodus nahm der Formatierer keine Verbindungen mehr an, lief aber im Hintergrund weiter. Die Kachel startete dann einen zweiten. Jetzt prüft er seinen Port gleich nach dem Aufwachen und öffnet ihn neu. Hat inzwischen ein anderer Formatierer übernommen, beendet er sich und vermerkt das im Diagnosebericht.

## [2.6.83] – 2026-12-18

### Hinzugefügt

- PS5-Browser: Ein Knopf „Vollbild“ in der Kopfzeile wechselt zwischen Browserfenster und ganzem Bildschirm. Die letzte Wahl wird gemerkt, und die Kachel auf der Startseite öffnet die Seite dann genauso. Auch die □-Taste schaltet um, ohne die Seite neu zu laden. Während eines Auftrags tut der Knopf nichts, und wenn die Konsole es nicht unterstützt, verschwindet er. Getestet auf Firmware 12.00.

### Geändert

- Weboberfläche: Die Spieleliste wird nur noch neu gezeichnet, wenn sich etwas geändert hat. Bisher baute sie sich etwa jede Sekunde neu auf, solange Laufwerke durchsucht und Ordnergrößen gezählt wurden – das machte den PS5-Browser bei langen Listen träge. Auch das Sortieren langer Listen geht schneller.
- Schneller bei vielen Spielen: Die Suche nach zugehörigen Dateien durchsucht dieselben Ordner nicht mehr doppelt, und das Vorbereiten des Löschens vieler Spiele macht weniger Arbeit.

### Behoben

- **Wichtig:** Spiele kopieren: Wurde ein abgebrochenes Kopieren fortgesetzt und waren im Original inzwischen Dateien gelöscht oder umbenannt, blieben die alten Dateien in der Kopie und landeten im fertigen Spiel, obwohl die Meldung „kopiert und geprüft“ lautete. Sie werden jetzt vor dem Fortsetzen entfernt.
- Image-Sicherung von FAT32-Laufwerken, deren zwei Belegungstabellen nicht gleich gehalten werden (selten): Der Formatierer las immer die erste Tabelle, auch wenn nur die zweite galt. Dann konnten Dateien in der Sicherung fehlen. Jetzt liest er die gültige Tabelle.
- Image-Sicherung als Download: Vor dem Lesen prüft der Formatierer noch einmal, ob dasselbe Laufwerk steckt. Ein zwischen Auftrag und Download getauschtes Laufwerk wurde bisher unbemerkt gesichert.
- Spielstände einspielen: Ließ sich die Spielstand-Datenbank weder schreiben noch zurücklegen, holt der nächste Start des Formatierers das jetzt nach. Bisher wurde die Aufzeichnung dafür gelöscht.
- Wird der Formatierer beendet, kann eine noch offene Anfrage keinen neuen Auftrag mehr starten.
- Beendet ein anderes Programm den Formatierer, während er einen Spielstand ein- oder aushängt, schließt er diesen Schritt jetzt erst ab. Bisher endete er mittendrin mit veränderten Systemrechten.
- Weboberfläche: Beim Sortieren nach Titel-ID standen Spiele ohne ID am Anfang statt am Ende. „Aktualisieren“ zählt jetzt auch die Größe der Ordner-Spiele neu.
- PC-Programm: Wer den Kopierdialog oder das Update-Fenster schloss, während es noch arbeitete, bekam ein Fehlerfenster („invalid command name“).
- PC-Programm: Ränder und Zeilenlängen der Dialoge folgen jetzt der Bildschirmskalierung von Windows; bei 150 % und mehr wirken sie nicht mehr gedrängt.
- PC-Programm: Kann der Helfer nicht starten, weil er keinen geeigneten Ordner findet oder seine Ergebnisdatei nicht anlegen kann, steht das jetzt in der Meldung statt nur einer Nummer.

## [2.6.82] – 2026-12-17

### Behoben

- **Wichtig:** Spiele kopieren, Spielstände als ZIP sichern und Prüfsummenlisten für Spielordner anlegen: Fiel ein Laufwerk aus, während der Formatierer den Inhalt eines Ordners las, galt der Ordner als vollständig. Die Dateien danach fehlten, die Meldung lautete trotzdem „kopiert und geprüft“ – und die Originale ließen sich anschließend löschen. Jetzt bricht der Auftrag mit einer Fehlermeldung ab, und nichts Unvollständiges bleibt als fertig stehen.
- Spiele kopieren, PKG-Dateien löschen, Spielstände ändern, die Kachel anmelden und ein eingebundenes Laufwerk formatieren wurden mit „Es läuft gerade ein Spiel oder eine App“ abgelehnt, obwohl das Spiel beendet war: Die PS5 lässt davon manchmal einen fast leeren Ordner stehen, und das blieb so bis zum nächsten Neustart. Solche Reste gelten nicht mehr als laufendes Spiel.
- Nach dem Sichern oder Einspielen eines Spielstands als ZIP hinterließ der Formatierer beim Beenden einen um eins zu niedrigen internen Zählerstand der PS5 für das Wurzelverzeichnis. Jetzt geht die Zählung auf. Möglich, aber nicht belegt ist, dass eine Konsole deshalb nach „Neustart“ ausblieb.
- Spieleliste: Die zweite Kopie eines `.ffpfs`- oder `.ffpfsc`-Abbilds stand ohne Titel-ID in der Liste und ließ sich im Formatierer nicht löschen, weil ShadowMountPlus doppelte Spiele übergeht und nur die PS5 selbst diese Abbilder öffnen kann. Jetzt übernimmt die Kopie ID und Namen vom Original, wenn Dateiname, Größe und Stichproben des Inhalts übereinstimmen.
- Dialoge waren im Browser der PS5 bei vergrößerter Oberfläche viel zu niedrig, dadurch waren die Knöpfe unten abgeschnitten. Jetzt nutzen sie die ganze Höhe des Fensters, und die Knöpfe bleiben auch bei langem Inhalt immer sichtbar. Lange Dialoge öffnen sich am Anfang statt irgendwo weiter unten.

## [2.6.81] – 2026-12-08

### Behoben

- Zwei baugleiche Sticks (gleiche Seriennummer und Größe), die die PS5 nicht eingebunden hat, standen unter demselben Namen (`usb1`). Jetzt bekommt jeder seine eigene Nummer und behält sie, wenn die PS5 den anderen einbindet, und Meldungen nach dem Abziehen und Einstecken während eines Auftrags nennen den Stick selbst, nicht einen abgezogenen Zwilling.
- ○ lange gedrückt halten zum Schließen: Antwortete die PS5-Oberfläche auf eine Anfrage nicht, wurden weitere Anfragen bis zum Neustart des Formatierers übergangen. Nach 10 Sekunden geht eine neue Anfrage wieder durch.
- Weboberfläche: Im PS5-Browser war die Sprachauswahl in der Kopfzeile größer als die Knöpfe daneben – jetzt hat sie dieselbe Schrift und Höhe, und der Regler „Größe“ vergrößert beides gleich. Auf schmalen Handy-Bildschirmen brechen die Reiter in eine zweite Zeile um, statt seitwärts zu rollen („Formatieren“ war halb abgeschnitten), und das Suchfeld über der Spieleliste nimmt die volle Breite ein. Die Symbole in Knöpfen sind für Bildschirmleser ausgeblendet; diese lesen nur noch den Knopftext vor.
- Weboberfläche und PC-Programm: Die Sichern-Knöpfe tragen auf Englisch, Italienisch und Spanisch jetzt ein Tätigkeitswort, das zum Text daneben passt – bei Laufwerks-Abbildern „Back up“, „Salva“ und „Guardar“ (wie „Salva immagine in“ und „Guardar imagen en“), bei Spielständen „Back up“, „Esegui backup“ und „Copiar“ (wie in der Anleitung). Vorher stand teils „Backup“ oder „Copia“ da, und das PC-Programm nutzte die Wörter für Abbilder auch am Spielstand-Knopf.
- PC-Programm: In den Listen für Spiele, Abbilder, unfertige Sicherungen und PKG wurde die rechte Spalte (Größe, Datum) bei langen Einträgen abgeschnitten – jetzt wird sie passend breit. Im Partitionseditor waren lange Dateisystemnamen wie „HFS+ (Mac OS Extended)“ abgeschnitten, und eine lange Bezeichnung quetschte die Spalten Einheit und Typ zusammen, und in der Partitionsleiste konnte eine Beschriftung bei Bildschirmskalierung in die nächste Partition ragen – passt sie nicht, wird sie jetzt gekürzt („HFS+ 8 GB“, sonst nur die Nummer). Der interne PS5-Speicher hieß in allen Sprachen „intern“; jetzt steht dort wie in der Weboberfläche die Übersetzung (englisch „internal“).
- README: Die Bilder zeigen wieder die aktuelle Oberfläche, und die Bilder des PC-Programms haben keine schwarzen Ränder mehr.

## [2.6.80] – 2026-12-08

### Geändert

- Weboberfläche im PS5-Browser: ○ schließt die App nicht mehr sofort. Ein kurzer Druck schließt einen offenen Dialog, sonst fragt er „App schließen?“; ○ lange gedrückt halten schließt die App – der Formatierer holt dazu den Startbildschirm nach vorn wie die PS-Taste (wie im PS5 Cooling & System Center). Der Formatierer läuft im Hintergrund weiter. Nach „Formatierer ausschalten“ schließt ○ den Browser wie bisher sofort. „Zurück zum Formatierer“ in der Anleitung geht im PS5-Browser jetzt im Verlauf zurück, statt die Oberfläche neu aufzurufen.
- Laufwerke, die die PS5 nicht eingebunden hat (etwa ein NTFS-Stick oder ein noch leerer Stick), heißen jetzt ebenfalls `usb0`, `usb1` … statt Gerätename (`da2`) – in der Laufwerksliste, in Meldungen und im Verlauf, in der Weboberfläche und im PC-Programm. Sie bekommen die kleinste Nummer, die kein anderes Laufwerk nutzt, und behalten sie, bis ein eingebundenes Laufwerk sie braucht. Ihre eigene Nummer vergibt die PS5 erst beim Einbinden – danach kann sich die Nummer ändern.

### Behoben

- PC-Programm: 2.6.79 prüfte die Erreichbarkeit der PS5 mit einer Verbindung zu ihrem ELF-Loader (Port 9021) – für den Loader ist jede solche Verbindung ein leerer Ladeversuch, und solange kein Formatierer lief, geschah das bei jeder Abfrage. Jetzt fragt es die PS5 über ihr Suchprotokoll (DDP, UDP 9302), das auch im Ruhemodus antwortet; den ELF-Loader spricht es nur zum Senden der ELF an.

## [2.6.79] – 2026-12-08

### Behoben

- PC-Programm und `tools/ps5_deploy.py`: Auf einer PS5, die Verbindungen zu geschlossenen Ports stumm verwirft, statt sie abzulehnen, meldete „ELF senden“ „antwortet nicht (Port 8190)“, und `update` brach mit „Zustand unklar“ ab, obwohl kein Formatierer lief – die ELF wurde nicht gesendet. Ein Port, der die Verbindung nicht annimmt, gilt jetzt als frei; ob die PS5 selbst erreichbar ist, zeigt ihr ELF-Loader (Port 9021). Der Formatierer auf der PS5 war nicht betroffen.

## [2.6.78] – 2026-12-08

### Hinzugefügt

- Die Anleitung (mit Hilfe bei Problemen) liegt jetzt jedem Release als PDF in allen fünf Sprachen der App bei: `USB-Formatierer-Guide-de.pdf`, `-en`, `-it`, `-es` und `-fr`.

### Geändert

- **Wichtig:** **Der Formatierer läuft jetzt auf Port 8190 statt 8090** – die Adresse ist `http://<PS5-IP>:8190`; Lesezeichen bitte anpassen. Nutzt ein anderes Programm auf der PS5 schon 8190, nimmt er den nächsten freien Port (8191, dann 8192 und so weiter bis 8199), statt nicht zu starten; die Meldung „bereit“ nennt die Adresse mit dem Port. **Auch das PC-Programm aktualisieren:** Ältere Fassungen suchen nur auf Port 8090 und finden den neuen Formatierer nicht. Läuft auf der PS5 noch ein alter Formatierer, ihn vorher ausschalten („Formatierer ausschalten“ in seiner Weboberfläche oder die PS5 neu starten) – sonst läuft er auf 8090 neben dem neuen weiter. Die App-Kachel, das PC-Programm (Verbinden und Suche im Netz) und `tools/ps5_deploy.py` suchen ihn auf 8190 bis 8199; läuft auf einem dieser Ports schon ein Formatierer, startet kein zweiter. Seine Antworten tragen die Kopfzeile `X-USB-Formatter`, daran ist er von anderen Programmen zu unterscheiden.
- Spielstände: ProsperoEden steht jetzt einfach als „ProsperoEden“ in der Liste – als Benutzername und als Kennzeichen, wie im PS5 Cooling & System Center. Rohe Sicherungen von 2.6.77 werden genauso angezeigt.

### Behoben

- Laufwerksnamen wie auf der PS5 (`usb0`, `usb1`) stehen jetzt auch bei Image-Sicherungen, unfertigen Sicherungen und Sicherungszielen auf einem gerade nicht eingesteckten Laufwerk sowie im Verlauf und in den Image-Listen des PC-Programms – dort stand noch der Gerätename (`da1`). Einträge im Verlauf von vor 2.6.75 behalten den alten Namen; er wurde damals nicht festgehalten.

## [2.6.77] – 2026-12-07

### Hinzugefügt

- Spielstände: Die Spielstände von ProsperoEden (`/data/prosperoeden`) stehen als ein Eintrag „ProsperoEden“ in der Liste, wie im PS5 Cooling & System Center. Sie werden mit der rohen Sicherung im selben Format gesichert und zurückgespielt (erfundener Benutzer `00000000`, Titel `PPSA99008`), samt Stand davor und Prüfung danach; „alles sichern“ nimmt sie mit. „Als ZIP“ wird für sie abgelehnt – es sind gewöhnliche Dateien.

### Geändert

- Wird eine PS5-Spielstand-ZIP über einen Spielstand eingespielt, den der Benutzer schon hat, entsteht er jetzt in einer Kopie des Abbilds der Konsole statt in einem frisch angelegten – so wie Garlic SaveMgr 2.0 es vorsieht: Neuere Spiele lehnen ein frisch formatiertes Abbild als beschädigt ab. Größe, Kopf und Blockzahlen bleiben die des vorhandenen Spielstands (auch bei Copy-on-write-Abbildern); `param.sfo` und die Spielstand-Datenbank bekommen dessen Blockzahlen. Ein neues Abbild wird nur noch angelegt, wenn der Benutzer den Spielstand noch nicht hat oder die Dateien nicht hineinpassen.

## [2.6.76] – 2026-12-05

### Hinzugefügt

- „Als ZIP …“ liest je Spielstand eine ZIP-Datei aus (mit dem echten `sce_sys/param.sfo`, bei PS5-Spielständen mit `chives.json` – dasselbe Format wie Cooling Center und Garlic SaveMgr), nach `PS5-Sicherung/Spielstand-ZIP` oder als Download im Browser, für eine andere Konsole oder einen anderen Benutzer. Vorhandene Dateien werden nie überschrieben; ein abgebrochener oder gescheiterter Lauf entfernt seine ZIP-Dateien wieder. ZIP-Sicherungen älterer Fassungen (`game_saves`) erscheinen weiter unter „ZIP-Dateien“.
- Unfertige Sicherungen (Kennzeichen `.ps5cc-unfertig`, etwa nach einem Stromausfall) werden gezählt und erwähnt, aber nicht angeboten.
- Spielstände sichern, prüfen, zurückspielen, als ZIP auslesen und einspielen lässt sich abbrechen.

### Geändert

- Spielstände werden genau wie im PS5 Cooling & System Center gesichert: „Sichern …“ kopiert die gewählten Titel unverändert und verschlüsselt nach `PS5-Sicherung/Spielstaende/<Datum_Zeit>` (USB-Laufwerk oder intern) mit `manifest.json` und `pruefsummen.sha256`; jede Datei wird zurückgelesen und mit ihrer Prüfsumme verglichen. Beide Programme sehen und nutzen die Sicherungen des anderen. Eine solche Sicherung passt nur zu der Konsole, auf der sie entstand.
- „Wiederherstellen …“ zeigt Sicherungen („Sicherungen“) und ZIP-Dateien („ZIP-Dateien“) zusammen: Titel einer Sicherung lassen sich auf derselben Konsole zurückspielen, „Prüfen“ vergleicht jede Datei einer Sicherung mit ihrer Prüfsumme, ohne etwas zu ändern. Sicherungen einer anderen Konsole sind gekennzeichnet und lassen sich dort nicht zurückspielen.
- Vor dem Zurückspielen einer Sicherung und vor dem Einspielen einer ZIP wird der jetzige Stand des Titels als eigene Sicherung abgelegt („Stand vor dem Zurückspielen“ / „Stand vor dem Einspielen“) – auf dem Laufwerk der Sicherung, am Ort der ZIP-Datei bzw. am beim Hochladen gewählten Ort. Lässt er sich nicht sichern, wird nichts geändert; beim Zurückspielen werden Dateien entfernt, die es in der Sicherung nicht gab.
- Weboberfläche und PC-Programm sprechen bei ZIP-Dateien von „Einspielen“; der Verlauf nennt die neuen Aufträge.

### Behoben

- Der Name eines Laufwerks (usb0, usb1 …) wird je Stick (Seriennummer und Größe) gemerkt statt je Gerätename, sodass ein anderer Stick am selben Anschluss nicht mehr den alten Namen zeigt. Die Orte in der Sicherungsliste tragen den Namen, und Meldungen nennen das Laufwerk als usb0, auch während es für den Auftrag ausgehängt ist.

## [2.6.75] – 2026-12-05

### Geändert

- Laufwerke heißen jetzt usb0, usb1 … (wie auf der PS5) statt da0, da1 … – in der Weboberfläche, im PC-Programm und in den Meldungen. Ein nicht eingebundenes Laufwerk zeigt weiter seinen Gerätenamen.

## [2.6.74] – 2026-12-01

### Behoben

- PC-Programm: „Abbrechen“ während einer Image-Sicherung auf die PS5 und „Fortsetzen …“ einer Teilsicherung zeigten nur „Unerwarteter Fehler“ – die Sicherung ließ sich vom PC aus weder abbrechen noch fortsetzen. Beides geht wieder.
- Echtheitsprüfung: Bei gefälschten Sticks, deren Adresse bei einer Zweierpotenz überläuft, die aber noch weniger Speicher haben, war die gemeldete „echte“ Größe zu groß und umfasste einen Bereich, der Daten verschluckt. Die echte Größe reicht jetzt nie über die erste verlorene Stelle hinaus (Schnelltest und vollständige Prüfung). Läuft die Adresse an einer ungewöhnlichen Grenze über (keine Zweierpotenz), trifft der Schnelltest sie jetzt genau, statt ein Vielfaches davon zu melden.
- „Reparieren“ (exFAT) behebt Fehler oft, indem es beschädigte Einträge entfernt – ein Ordner verschwindet dann samt Inhalt. Das steht jetzt in der Meldung statt nur „Fehler gefunden und behoben“; auch die Anleitung nennt es.
- Image zurückschreiben: Wird es mittendrin abgebrochen oder scheitert es, wird der Anfang des Ziels gelöscht – weder PS5 noch PC binden dann ein halb überschriebenes Laufwerk mit kaputtem Inhalt ein. Ein Abbruch erst beim abschließenden Nachlesen meldet, dass das Image vollständig geschrieben ist (bisher: „nur teilweise beschrieben“).
- PS5: Bevor ein Stick per Software abgezogen wird, werden ausstehende Schreibdaten erst darauf geschrieben.
- FAT32 umbenennen mit beschädigtem Bootsektor: Läge der Eintrag außerhalb der Partition, wird jetzt wirklich nichts geändert (bisher war die Bezeichnung im Bootsektor schon umgeschrieben).
- Formatierer auf der PS5: Er konnte mitten in einem Spielstand-Auftrag enden, wenn ein Browser oder das PC-Programm im falschen Augenblick die Verbindung trennte. Ein Spielstand-Download startet nicht mehr, sobald das Beenden angenommen ist, und der Verlaufseintrag steht, bevor ein Auftrag „fertig“ meldet.
- Weboberfläche: Auch lesende Anfragen an den Formatierer von fremden Webseiten werden abgelehnt (bisher nur ändernde), und seine Antworten lassen sich nicht mehr in fremde Seiten einbetten.
- Weboberfläche: „Aufräumen …“ gibt es auch, wenn kein Spiel mehr auf dem Laufwerk liegt (übrig gebliebene Prüfsummen, Backport-Ordner, alte Spielstände). Der Dialog benennt alte Spielstände richtig, und beim Einspielen einer hochgeladenen Datei steht nicht mehr, es lasse sich nicht rückgängig machen – der bisherige Stand wird vorher bei den Sicherungen abgelegt.
- PC-Programme: Beim Schließen des Fensters steht jetzt ehrlich, dass ein abbrechbarer Auftrag (Prüfen, Tempo, Image sichern/wiederherstellen) abgebrochen wird; bisher hieß es, er laufe weiter. Ein gescheitertes „Abbrechen“ (z. B. WLAN-Aussetzer) lässt sich wiederholen, und die Kopier-Warteschlange wird erst geleert, wenn die PS5 es angenommen hat.
- PC-Programme: Kann ein Auftrag der Warteschlange aus einem allgemeinen Grund nicht starten (ein Spiel läuft, Verbindung weg), hält die Warteschlange an und behält ihre Einträge. Eine verlorene Verbindung und eine nicht ladbare Spieleliste werden angezeigt statt „Verbunden“ bzw. „werden gesucht …“. Lehnt die PS5 das Hochladen eines Images ab, steht ihr Grund da statt „[WinError 10054]“; scheitert eine Sicherung beim Herunterladen, die Meldung der PS5.
- PC-Programme: Sehr große, langsame Laufwerke gelten nicht mehr nach 30 Minuten auf demselben Prozentwert als „hängend“. Image-Dateien auf verbundenen Netz- oder subst-Laufwerken funktionieren (der Pfad wird vor der Rechteabfrage aufgelöst); ein Temp-Ordner hinter einer Verknüpfung endet nicht mehr in „Helfer unerwartet beendet“. Umbenennen und Sichern sagen vorher, dass das Laufwerk dafür abgemeldet wird.
- PC-Programme: Antworten der PS5 sind in der Größe begrenzt, Weiterleitungen werden nicht befolgt, Spielbilder vor der Anzeige geprüft und vorgeschlagene Dateinamen bereinigt. Das AppImage ersetzt sich nur selbst, wenn GitHub eine SHA-256-Prüfsumme liefert; sonst bietet es den Download an.
- Windows-Helfer: Lässt sich das Windows-Laufwerk nicht feststellen, wird gar kein Laufwerk angeboten; zwischen wiederholten ext4-Versuchen wird der Datenträger erneut geprüft; eine umgeleitete Ausgabedatei wird über ihr Handle entfernt.
- Anleitung und README: Lizenzen von SQLite, cJSON, libdeflate und des QR-Codes ergänzt; „Jetzt aktualisieren“ des AppImage, die Sammel-ZIP beim Herunterladen mehrerer Spielstände, alte Spielstände in „Aufräumen“, der Reiter Spielstände, das Verwalten von Images (prüfen, löschen, Teilsicherung behalten oder verwerfen) und was sich abbrechen lässt, stimmen jetzt; Knopfnamen wie in der Oberfläche.
- Veröffentlichungs-Werkzeuge: Ein Release verlangt jetzt grüne CI-Läufe zum Commit, der Layout-Test läuft in der CI wirklich, und das PS5-Update lädt zuerst unter einem Zweitnamen hoch.

## [2.6.73] – 2026-11-30

### Behoben

- Formatieren: Eine Größe oder Zuordnungseinheit, die nicht zum Dateisystem passt (zu viele Cluster für FAT32, exFAT-Cluster kleiner als ein Sektor, FAT32 auf mehr als 2 TiB …), wird jetzt abgelehnt, bevor etwas geschrieben wird. Bisher war die alte Partitionstabelle schon gelöscht, wenn die Meldung kam – auf der PS5 und im Partitions-Editor der PC-Programme.
- Image-Sicherung: Das Fortsetzen prüft den gespeicherten Zwischenstand, bevor es ihn verwendet; beschädigte GPT-Werte auf dem Laufwerk führen nicht mehr zu Überläufen.
- Neu-Anmelden eines Sticks ohne Seriennummer an der PS5: Außer der Größe muss auch die Kennung aus seinem Inhalt (Datenträger-Signatur, Seriennummer des Dateisystems) passen – ein zweiter, gleich großer Stick, der währenddessen eingesteckt wird, wird nicht genommen.
- Spielstände: Eine nach einem abgebrochenen Einspielen liegen gebliebene Aufzeichnung setzt die Spielstand-Datenbank nicht mehr später noch einmal zurück; eine seitdem geänderte Datenbank bleibt unangetastet (mit Hinweis). Ein unterbrochenes Einspielen wird nur zu Ende geführt, wenn wirklich der neue Spielstand an seinem Platz liegt. Die Fehlermeldung sagt nicht mehr „alles ist wieder so wie vorher“, wenn der alte Spielstand nicht ganz zurückgelegt werden konnte, und ein daneben liegender alter Spielstand wird aufgehoben statt gelöscht.
- Spiele verschieben: Liegen gebliebene Zwischenordner werden nur genutzt, wenn sie echte Ordner sind, nie Verknüpfungen an einen anderen Ort. „Verwerfen“ einer Teilsicherung kann über eine Verknüpfung keine fertige Sicherung mehr löschen. Löschen oder Verwerfen einer Sicherung kann sich nicht mehr mit einem gleichzeitig startenden Auftrag überschneiden. „Aufräumen“ hält einen Ordner im Zweifel (zu tief, nicht lesbar) für belegt.
- Weboberfläche: Der Controller-Fokus bleibt in der Spieleliste, während sie neu gezeichnet wird (Größen, Bibliothekssuche), auch nach dem Schließen der Spiel-Details. Eine nach dem Neuladen wiederhergestellte Kopier-Warteschlange behält nur Einträge mit eindeutig erkannten Laufwerken; ein von Hand gestarteter Auftrag schiebt sich nicht mehr zwischen zwei Einträge der Warteschlange; „Ältere Version auswählen“ wählt nur sichtbare Spiele; der Update-Hinweis lässt sich an der PS5 mit dem Controller öffnen; ein Sprachwechsel aktualisiert alle Texte.
- Anleitung: Abbrechen beim Kopieren lässt die Teilkopie liegen (dieselbe Auswahl noch einmal kopieren setzt fort) – die Anleitung sagte das Gegenteil; Kopieren, Warteschlange, Prüfsummen, „Spiele prüfen“ und „Aufräumen“ sind jetzt beschrieben.
- PC-Programme: Auf einen Helfer, der nicht mehr reagiert, wird gewartet, und solange er weiterläuft, startet auf diesem Laufwerk kein neuer Auftrag (bisher gab das Programm frei, während er womöglich noch schrieb); Schließen des Fensters bei offener Administrator-Abfrage fragt nach; Fehler beim Aktualisieren sind übersetzt, und ein unerwarteter Fehler lässt das Aktualisieren nicht mehr hängen; eine beschädigte Verlaufsdatei kann einen gelungenen Auftrag nicht mehr als Fehler erscheinen lassen.
- „Abbrechen“ gilt nur noch dem Auftrag, für den es gedrückt wurde: Weboberfläche und PC-Programme schicken seine Nummer mit, und ein schon beendeter Auftrag wird nicht mehr stellvertretend abgebrochen – nicht der nächste aus der Kopier-Warteschlange oder einem anderen Browser.
- Kopieren oder Verschieben auf ein USB-Laufwerk wird abgelehnt, wenn seit dem Laden der Liste unter demselben Namen ein anderer Stick steckt.
- Alte Spielstände, die ein Einspielen neben dem jetzigen aufheben musste, erscheinen jetzt unter „Aufräumen“ beim internen Speicher und lassen sich dort löschen.
- „Kachel neu anmelden“ klappt auch direkt nach dem neuen Kopieren des App-Ordners: Führt ShadowMountPlus die App noch nicht, löst es einen Suchlauf aus, statt abzulehnen.
- Ein unbenanntes HFS+-Laufwerk bzw. eine GPT-Partition bekommt den Standardnamen in der gewählten Sprache statt immer auf Deutsch.

## [2.6.72] – 2026-11-20

### Behoben

- Spielstände: Ein durch Absturz oder Stromausfall unterbrochenes Einspielen wird nicht mehr zurückgenommen, solange ein Spiel läuft, und nicht mehr über einen Spielstand, den das Spiel seitdem benutzt hat (es wird dann zu Ende geführt). Misslingt das Zurücklegen einer Datei, meldet der Formatierer das und versucht es beim nächsten Start erneut, statt Erfolg zu melden; nach einem abgebrochenen Datenbank-Schritt kommt auch die vorherige Spielstand-Datenbank zurück.
- Spielstände: Ein PS4-Spielstand findet seine Besitzer-Vorlage jetzt auch unter den eigenen PS4-Spielständen des Spiels, wenn der Benutzer viele PS5-Spielstände hat.
- Spielstände: Beenden des Formatierers wird abgelehnt, solange ein Spielstand-Download läuft; eine Auswahl, die zu groß für eine ZIP ist, wird vor dem Download gemeldet; das Hochladen einer Spielstand-ZIP lässt sich schon während der Übertragung abbrechen; zwei Sicherungen desselben Spielstands in einer Reihe werden als Konflikt gemeldet (HTTP 409).
- Weboberfläche: Nach dem Hochladen mehrerer Spielstand-ZIPs bleibt die Zusammenfassung je Datei stehen, statt vom Ergebnis der letzten Datei ersetzt zu werden.
- Spielstände: Halb angelegte neue Dateien eines Einspielens, das vor seiner Aufzeichnung abbrach (`*.usbfmt-neu`), werden beim nächsten Start entfernt; die Prüfung auf doppelte Spielstände einer Reihe reicht jetzt für über 300 Spielstände und lehnt ab, statt still auszulassen, wenn sie voll ist.
- Ein Gerät mit vielen langsamen oder ruhenden Verbindungen sperrt die anderen nicht mehr aus: bis zu 24 Verbindungen, höchstens 8 je Gerät; ein Image-Hochladen wird sofort abgelehnt, solange ein anderer Auftrag läuft.
- PC-Programme: Das Wiederherstellen mehrerer Spielstand-ZIPs hängt nicht mehr, wenn der Formatierer auf der PS5 zwischendurch neu gestartet wird; die Update-Prüfung bleibt nicht mehr still stehen, wenn ein Download abreißt.

## [2.6.71] – 2026-11-20

### Geändert

- Gebaut mit dem PS5-Payload-SDK 0.50: Der Formatierer läuft jetzt auch auf Firmware 14.20 und 14.22 (vom SDK unterstützt: 1.00 bis 14.22).
- GitHub auf Englisch: `CHANGELOG.md` ist jetzt englisch, das deutsche Changelog heißt `CHANGELOG.de.md`; die Release-Hinweise zeigen Englisch zuerst, Deutsch zum Aufklappen. „Was ist neu“ in der Weboberfläche und den PC-Programmen lädt die passende Datei.

## [2.6.70] – 2026-11-19

### Geändert

- Spielstände werden jetzt wie im PS5 Cooling Center verarbeitet, damit sie nach dem Einspielen in PS5- und PS4-Spielen funktionieren – auch für einen anderen Benutzer oder auf einer anderen PS5:
  - Sichern: Die PS5 öffnet eine Kopie des Spielstands; die ZIP enthält seine Dateien (mit dem echten `param.sfo`) und bei PS5-Spielständen `chives.json` – dasselbe Format wie das Cooling Center und Garlic SaveMgr, deren ZIP-Dateien sich auch einspielen lassen.
  - Einspielen: Die PS5 legt ein neues Abbild an (PS4: mit neuem Schlüssel), setzt Konto, Benutzer und Besitzerwert auf den gewählten Benutzer, prüft alles und trägt den Spielstand in ihre Spielstand-Datenbank ein (die vorher gesichert wird). Bei einem Fehler bleibt alles wie vorher.
  - Weboberfläche und PC-Programm fragen beim Einspielen, für welchen Benutzer.
  - Wie im Cooling Center: Wird ein Spielstand eines Spiels gewählt, werden alle Spielstände dieses Spiels gesichert (etwa `SaveData` und `sce_sdmemory`), je einer als eigene ZIP. Vor dem Einspielen wird der jetzige Stand des Spiels intern gesichert (`…vorher-<Datum>.zip`, die drei neuesten bleiben, in der Liste „Wiederherstellen“); lässt er sich nicht sichern, wird nichts eingespielt.
  - Wie im Cooling Center außerdem: Spielstände von Apps (etwa YouTube) bleiben unberührt; direkt vor dem Ersetzen wird noch einmal geprüft, ob ein Spiel gestartet wurde, und ob die Spielstand-Datenbank in Ordnung ist; scheitert beim Sichern ein Spielstand eines Spiels, werden die schon geschriebenen Sicherungen dieses Spiels zurückgenommen; zweimal derselbe Spielstand in einem Auftrag wird abgelehnt; mehrere ZIP-Dateien lassen sich auf einmal hochladen (der Stand davor wird je Spiel nur einmal gesichert).
  - Wie im Cooling Center 1.88.0: Ein durch Strom, Absturz oder Neustart abgebrochenes Ersetzen wird beim nächsten Start (und vor dem nächsten Einspielen) zu Ende geführt oder zurückgenommen (Aufzeichnung `save_import.journal`); die Datenbank wird nur zurückgelegt, wenn wirklich geschrieben wurde; in der ZIP steht keine Konto-ID mehr (das Einspielen trägt die des Zielbenutzers ein); die Kennung des Spielstand-Dienstes gilt nur noch für das Ein- und Aushängen; je Benutzer bleiben die zehn neuesten Kopien der Spielstand-Datenbank; lässt sich ein alter Spielstand vor dem Ersetzen nicht auslesen, wird er roh gesichert (Ordner `roh`).
  - Über das Cooling Center hinaus: Den Besitzerwert liest das Einspielen bei neueren PS5-Spielständen aus dem Kopf des Abbilds (dort steht ihr echtes `param.sfo`), so dient der eigene Spielstand des Spiels als Vorlage statt eines fremden; ein Hinweis, der für mehrere Spielstände gilt, steht nur noch einmal in der Meldung.
  - Sichern und Herunterladen lehnen bei laufendem Spiel ab. Sicherungen im alten Format (verschlüsselter Container mit `metadata.json`) werden nicht mehr angeboten; die Reparatur der Zeitstempel (`/api/saves/times`, `tools/ps5_fix_save_times.py`) entfällt.

## [2.6.69] – 2026-11-19

### Hinzugefügt

- Quelle für den PS5 Payload Manager von itsPLK: `https://github.com/strongt1me/ps5-usb-formatierer/releases/latest/download/payload-manager.json` unter Settings → Manage Sources → Add Source eintragen, dann lässt sich die ELF dort laden und aktualisieren (mit SHA-256-Prüfung).

### Behoben

- Kopieren und Aufräumen folgen keinen Verknüpfungen mehr: Ein Zwischenordner `.usbfmt-move` oder ein Backport-Ordner, der auf einen anderen Ort zeigt, konnte dort Dateien löschen.
- Aufräumen: sehr lange Backport-Pfade werden nicht mehr gekürzt (das hätte einen anderen Ordner treffen können); mehr als 256 Einträge auf einmal werden abgelehnt statt still ausgelassen.
- Image-Sicherung: Ein NTFS- oder FAT16-Laufwerk ohne Partitionstabelle wird vollständig gesichert; bisher konnte ein Teil am Ende fehlen. Ebenso exFAT mit zwei FATs oder beschädigter Clusterzahl.
- Umbenennen bei FAT32 mit anderer Sektorgröße als das Laufwerk schreibt die Bezeichnung nicht mehr in die FAT; bei beschädigtem Dateisystem wird nie außerhalb der Partition geschrieben.
- PS5-App: Spiele prüfen und die Spieleliste blockieren die Bibliothek nicht mehr minutenlang; kein Speicherleck mehr beim Abfragen der Spielgrößen; Fehlermeldungen beim Hochladen eines Images kommen an, statt als Verbindungsabbruch.
- Weboberfläche: Formatieren warnt auch bei einem gerade erschienenen Laufwerk, dessen Spiele noch nicht gelesen sind; ein offenes Umbenennen-Feld kann nach einem Laufwerkswechsel keinen anderen Stick mehr umbenennen; hängende Antworten legen die Seite nicht mehr lahm; der PS5-Controller behält bei den Spielständen seine Stelle.
- PC-Programm: Umbenennen, Prüfen/Reparieren und Auswerfen treffen immer das Laufwerk aus dem Dialog; vor dem Formatieren oder Zurückspielen wird geprüft, ob noch dieselbe Karte bzw. derselbe Stick steckt; mit zwei Fenstern zeigt jedes die PS5, mit der es wirklich verbunden ist; eine vorhandene Sicherung wird nicht mehr ohne Rückfrage ersetzt; unter Linux friert das Fenster beim Abfragen des dunklen Modus nicht mehr ein.

## [2.6.68] – 2026-11-13

### Hinzugefügt

- Diagnosebericht: Endete der Formatierer ohne Stopp-Befehl, erkennt der nächste Start, warum – PS5 neu gestartet oder ausgeschaltet, Ruhemodus bzw. Uhr gestellt, oder abgestürzt bzw. von außen beendet (Abschnitt „Unexpected ends“, auch in `tools/ps5_deploy.py status`).

## [2.6.67] – 2026-11-13

### Geändert

- PS5-App: Eine in der App selbst gewählte Sprache bleibt wieder dauerhaft eingestellt (in 2.6.66 galt sie nur bis zum nächsten Start); ohne eigene Wahl gilt die Systemsprache der PS5, sonst Englisch.
- Weboberfläche lädt schneller: Seite und Hilfe kommen gepackt (etwa 103 statt 338 KB bzw. 46 statt 172 KB) und werden nur neu geladen, wenn sie sich geändert haben.
- Weboberfläche fragt im Leerlauf nur noch eine Adresse ab (Status samt Einstellungen) und pausiert, solange die Seite nicht zu sehen ist; den Controller fragt sie am PC bzw. Handy erst ab, wenn einer angeschlossen ist.

## [2.6.66] – 2026-11-12

### Geändert

- PS5-App: Beim Start gilt die Systemsprache der PS5; gibt es sie in der App nicht, Englisch (vorher Deutsch). Eine in der App gewählte Sprache gilt bis zum nächsten Start des Formatierers.

## [2.6.65] – 2026-11-01

### Hinzugefügt

- Changelog auf Englisch (CHANGELOG.en.md).
- „Was ist neu“ in den PC-Programmen zeigt die Änderungen aller Versionen seit der installierten; in der Weboberfläche zeigt sie ein Klick auf „Neue Version … verfügbar“ ebenfalls an.

## [2.6.64] – 2026-10-31

### Entfernt

- Weboberfläche: Reiterwechsel mit L1/R1 – er funktionierte auf der PS5 nicht. L2/R2 scrollen weiterhin.

## [2.6.63] – 2026-10-31

### Geändert

- Weboberfläche: „Formatierer stoppen“ heißt jetzt „Formatierer ausschalten“ (Knopf, Dialog und Meldung, alle Sprachen).

### Entfernt

- Hilfe: Hinweis auf den Reiterwechsel mit L1/R1.

## [2.6.62] – 2026-10-31

### Hinzugefügt

- Kennzeichen „eingehängt“ in der Spieleliste, Filter „Nur eingehängte“ (Weboberfläche) und Sortierung „Eingehängt“ (Programm).
- „Aushängen und fortfahren“, wenn „Kachel neu anmelden“ an einem eingehängten Spiel scheitert.
- Weboberfläche an der PS5: L1/R1 wechseln den Reiter.
- PS5-Benachrichtigung „beendet“ nennt die Quelle des Befehls; jeder Stopp wird in `/data/usb_format/quit.log` festgehalten.
- Diagnose-Bericht mit den letzten Stopp-Befehlen und auffälligen Zeilen aus dem Kernel-Log.
- Linux-AppImage: „Jetzt aktualisieren“ lädt nur die geänderten Teile (zsync, auch mit AppImageUpdate nutzbar).

### Geändert

- Weboberfläche: „Beenden“ heißt „Formatierer stoppen“; der Dialog erklärt, dass zum Schließen der App die PS-Taste reicht.
- ShadowMountPlus-Meldung „ein Spiel ist noch eingehängt“ wird verständlich statt als englischer Fehler angezeigt.

## [2.6.61] – 2026-10-30

### Hinzugefügt

- Weboberfläche an der PS5: L2/R2 scrollen die Seite, je fester gedrückt, desto schneller.

### Geändert

- Spiele und PKG: das erste Laufwerk mit Spielen ist vorgewählt; leere Listen sagen, was zu tun ist; Kopieren, Verschieben und Löschen erscheinen erst beim Anhaken.
- Formatieren wird erst rot, wenn ein Laufwerk gewählt ist; eine für Spiele vorgewählte SSD wird nie übernommen.
- Spielstände: kürzere Angaben und Datum in der Schreibweise der Sprache.
- Werkzeuge: alle Knöpfe in einer Reihe, darunter der Grund, wenn sie gesperrt sind.
- Das Fenster bleibt in allen Betriebsarten und Reitern gleich groß.

### Behoben

- Die Erklärung zu fPKG/PKG verschwand, sobald Pakete geladen waren.

## [2.6.60] – 2026-10-30

### Hinzugefügt

- Spiel-Einzelheiten zeigen, ob ShadowMountPlus das Spiel eingehängt hat, dazu Patch und DLCs – mit Aus-/Einhängen und Entfernen von Patch bzw. DLCs.
- Doppelte Spiele: „Ältere Version deaktivieren …“ bzw. „Überzählige Kopie deaktivieren …“ (Endung `.off` statt Löschen).
- Nach dem Auswerfen steht „kann abgezogen werden“; ein wieder eingesteckter Stick erscheint von selbst.

### Geändert

- Weboberfläche: mehr Abstand der Auswahlkästchen zum Rand, ruhigere Liste beim Aktivieren/Deaktivieren.

## [2.6.59] – 2026-10-29

### Hinzugefügt

- „Aktivieren / Deaktivieren …“: Abbilder (`.ffpfs`, `.ffpfsc`, `.ffpkg`, `.exfat`) bekommen bzw. verlieren die Endung `.off`, ShadowMountPlus bindet sie dann nicht mehr ein. Deaktivierte Spiele werden als solche angezeigt.

### Geändert

- Deaktivierte Kopien zählen nicht als doppelte Spiele; Prüfen, Prüfsummen, Kopieren, Löschen und Aufräumen berücksichtigen sie.

## [2.6.58] – 2026-10-29

### Behoben

- PS5-USB-Formatierer: Absturz beim Laden der Spielbilder ohne Verbindung zur PS5 (deshalb fehlten in 2.6.57 die Linux-Fassungen).

## [2.6.57] – 2026-10-29

### Geändert

- Spielbilder: auch große Bilder in UFS2-Abbildern werden angezeigt; Spiele ohne Bild werden nicht bei jedem Neuaufbau erneut angefragt.
- Auswerfen: Hinweis „braucht ShadowMountPlus 1.7“ nur noch, wenn das feststeht; ein später gestartetes ShadowMountPlus wird erkannt.

### Behoben

- PS5-USB-Formatierer: Einstellungen gingen bei kaputter oder gesperrter Einstellungsdatei verloren; nach dem Wechsel der PS5 galten deren Angaben nicht.

### Sicherheit

- „Inhalt vergleichen“ ist robust gegen manipulierte Abbilder: erkennt Ordner- und FAT-Schleifen, lässt sich abbrechen und begrenzt Speicher und Umfang.

## [2.6.56] – 2026-10-29

### Hinzugefügt

- „Auswerfen“ meldet ein Laufwerk über ShadowMountPlus 1.7 sicher ab.
- Spielbilder in der Spieleliste (Vorschau von ShadowMountPlus oder `icon0.png`, auch aus Abbildern).
- ShadowMountPlus-Version in der Fußzeile; Funktionen, die 1.7 brauchen, sind ohne es gesperrt.
- Tempo-Verlauf je Datenträger als kleine Kurve, deutliche Einbrüche rot markiert.
- Diagnose- und Fehlerbericht mit Firmware, ShadowMountPlus-Version und Kernel-Erweiterungen.

### Geändert

- Das ShadowMountPlus-Protokoll (`debug.log`) wird nur noch gelesen, wenn dessen API nicht antwortet.

## [2.6.55] – 2026-10-29

### Hinzugefügt

- Hinweis auf möglichen Verschleiß, wenn ein Stick deutlich langsamer liest als früher.
- „Inhalt vergleichen“ vergleicht auch ein Abbild (exFAT, UFS2) mit einem Spielordner.

### Geändert

- Gebaut mit dem PS5-Payload-SDK 0.45 (Firmware 14.00/14.10).
- Linux-Fassungen laufen weiterhin ab glibc 2.35.

### Behoben

- Spielordner mit `eboot2.bin` (ShadowMountPlus 1.7) galten als „unvollständig“.

## [2.6.54] – 2026-10-29

### Geändert

- Die Projektlizenz liegt den Windows-Programmen und AppImages bei.

### Behoben

- Einstellungen von „Am PC – frei formatieren“ gingen seit 2.6.52 verloren.
- Hilfe: Tastenkürzel und Namen der Betriebsarten richtiggestellt.
- „Inhalt vergleichen“ lehnt zweimal dasselbe Spiel ab; die Windows-Warteschlange findet ihr Ziel nach einem Betriebsartwechsel; CSV-Verlauf in Ortszeit.

## [2.6.53] – 2026-10-29

### Behoben

- Weboberfläche: Suchfeld, Häkchen, Größenangaben und Dialogknöpfe sehen im PS5-Browser richtig aus.
- PC-Programme: Bildlaufleisten nur bei Bedarf; „Suche …“ statt „kein USB-Datenträger gefunden“ während der Suche.

## [2.6.52] – 2026-10-29

### Behoben

- Zwei Fenster desselben Programms überschreiben sich nicht mehr gegenseitig die Einstellungen.
- Baugleiche Sticks ohne Seriennummer werden nach dem Neuladen nicht still ausgewählt.
- Linux: btrfs-Partitionen werden erkannt und ausgehängt.
- Windows: Ein Image, das über `subst` oder eine lokale Freigabe auf dem Ziel-Stick liegt, wird erkannt.

## [2.6.51] – 2026-10-29

### Behoben

- Aufräumen meldete während des Einlesens bzw. in sehr vollen Ordnern Dateien fälschlich als verwaist.
- Kopieren, Prüfen und Aufräumen scheiterten mit mehr als etwa 56 Einträgen.
- Ein abgebrochener Spielstand-Upload ließ eine Datei geöffnet.
- Eine präparierte Image-Datei mit unsinniger Größe brachte den Formatierer zum Absturz.
- Warteschlange: Ziel wird über die Seriennummer gefunden; die Web-Warteschlange blieb auf „läuft“ hängen.
- Windows-App: Kopierdialog fror bei langsamer PS5 ein; Fehler beim Schließen während einer Abfrage.
- Linux: Der Helfer prüft direkt vor dem Schreiben erneut, ob derselbe Datenträger steckt.
- PS5-Suche unter Linux durchsucht alle Netzwerkkarten.

## [2.6.50] – 2026-10-29

### Hinzugefügt

- „Inhalt vergleichen“ prüft zwei Kopien desselben Spiels Byte für Byte.
- Ordner-Spiele ohne `eboot.bin` oder Titelbild werden als „unvollständig“ gekennzeichnet.
- Ziel-Auswahl zeigt das zuletzt gemessene Lesetempo.
- Verlauf als CSV speichern.

### Geändert

- Windows-App: Die Kopier-Warteschlange übersteht einen Neustart.

## [2.6.49] – 2026-10-28

### Hinzugefügt

- Weboberfläche: Wahrscheinliche Kopien (gleiche Version und Größe) werden erkannt.

### Geändert

- Weboberfläche: Die Kopier-Warteschlange übersteht ein Neuladen der Seite.
- Ziel-Auswahl zeigt „zu wenig Platz“ und die FAT32-Grenze direkt beim Laufwerk.

## [2.6.48] – 2026-10-28

### Hinzugefügt

- „Aufräumen“ findet verwaiste Prüfsummen, Dump-Infos, Backport-Ordner und leere Spielordner.
- Prüfsummenlisten für Ordner-Spiele (`<Name>.manifest.sha256`).
- Warteschlange für Kopieraufträge.
- Weboberfläche: Diagnose-Bericht in der Fußzeile.

### Geändert

- Tempo und Restzeit beginnen bei jedem Schritt neu.

## [2.6.47] – 2026-10-28

### Hinzugefügt

- Teilkopien abgebrochener Kopiervorgänge werden angezeigt und lassen sich verwerfen.
- „Prüfsumme erstellen“ legt neben Abbildern eine `.sha256` an.
- Spiel-Einzelheiten per Klick bzw. Doppelklick.
- „Ältere Version auswählen“ bei doppelten Spielen.

### Behoben

- Weboberfläche: Knopfleisten ragten bei schmaler Anzeige über den Rand.

## [2.6.46] – 2026-10-27

### Hinzugefügt

- Abgebrochenes Kopieren lässt sich fortsetzen.
- „Spiele prüfen“ prüft Abbilder gegen ihre `.sha256`.
- Durchsuchbare Spieleliste in der Weboberfläche; Dialoge zeigen den freien Platz danach.
- Windows-App: `fehler.log` und „Bericht kopieren“ (Strg+Umschalt+B).

## [2.6.45] – 2026-10-27

### Behoben

- Die Windows-Programme fehlten am Release 2.6.44 (CI-Test); Inhalt sonst wie 2.6.44.

## [2.6.44] – 2026-10-27

### Behoben

- Windows: weitere Absicherung gegen Abstürze bei aufgeklappter Auswahlliste in Dialogen.

## [2.6.43] – 2026-10-27

### Geändert

- Weboberfläche: Reiter „Spiele“ in den Fremdsprachen großgeschrieben.

## [2.6.42] – 2026-10-27

### Behoben

- Windows: Absturz (`KeyError: 'popdown'`) bei aufgeklappter Laufwerksliste im Kopierdialog.

## [2.6.41] – 2026-10-26

### Hinzugefügt

- Vorabprüfung vor dem Kopieren: zu kleines Ziel oder FAT32-Grenze werden sofort gemeldet.
- PKG-Dateien im Vergleich mit der PS5: neuer, schon installiert oder älter; nötige Firmware.
- Kopiertempo unter dem Fortschrittsbalken; Löschen von PKG-Dateien lässt sich abbrechen.

## [2.6.40] – 2026-10-26

### Behoben

- Spielstände wiederherstellen: eine Anfrage mit Pfad ohne Schrägstrich konnte den Formatierer zum Absturz bringen.
- Das Kopf-Kästchen wählt nur die neueste Version je Spielstand; der alte PS4-Schlüssel wird bei Fehlern wiederhergestellt.
- Ausgeblendete Spielstände anderer Benutzer werden nicht mitgesichert.
- Formatieren schreibt den Bootsektor zuletzt.
- Speicherleck, Thread-Sicherheit und weitere kleinere Fehler.

## [2.6.39] – 2026-10-26

### Geändert

- Windows-Programm: breitere Spielstände-Liste.

## [2.6.38] – 2026-10-26

### Hinzugefügt

- PKG-Reiter: Spielname, Version, Art und nötige Firmware aus den Paketen.
- „Kopieren nach …“ für PKG-Dateien.

### Behoben

- Teilweise gescheitertes Löschen wird als solches gemeldet.
- Zugehörige Dateien bleiben stehen, solange eine andere Kopie sie nutzt.
- Windows-Programm: Listen nach Theme-/Sprachwechsel, Größen der Ordner-Spiele, Einfrieren bei Netzabfragen.

## [2.6.37] – 2026-10-25

### Geändert

- Reiter je nach Auswahl: interner Speicher zeigt Spiele, PKG und Spielstände; Laufwerke zusätzlich Werkzeuge und Formatieren.

## [2.6.36] – 2026-10-25

### Geändert

- Bei gewähltem internem Speicher gibt es keinen Reiter „Formatieren“.
- Zugehörige Dateien werden einmal je Suche ermittelt (schneller).

### Behoben

- Absturz beim Fortsetzen einer Image-Sicherung (Zugriff auf freigegebenen Speicher).

## [2.6.35] – 2026-10-25

### Hinzugefügt

- „Spiele kopieren …“ – wie Verschieben, die Originale bleiben.

## [2.6.34] – 2026-10-25

### Geändert

- Reiter „Spielstände“ heißt „Spielstände auf der PS5“.

## [2.6.33] – 2026-10-25

### Behoben

- PS4-Pakete wurden in 2.6.32 fälschlich als fPKG angezeigt.

## [2.6.32] – 2026-10-25

### Hinzugefügt

- Unterscheidung von fPKG und PKG bei PS4-Paketen (in 2.6.33 zurückgenommen).

## [2.6.31] – 2026-10-25

### Behoben

- Fortschrittsbalken der PC-Suche blieb bei schlafenden Platten stehen.

## [2.6.30] – 2026-10-25

### Geändert

- Backport-Ordner werden wie bei ShadowMountPlus gefunden und beim Kopieren und Verschieben mitgenommen.

## [2.6.29] – 2026-10-25

### Hinzugefügt

- Spiele im internen Speicher und auf `/mnt/extN` kopieren, verschieben und löschen – samt zugehöriger Dateien.

## [2.6.28] – 2026-10-25

### Hinzugefügt

- PKG-Dateien verschieben und löschen.

### Behoben

- Fortschrittsbalken blieb bei 0 %, während eine schlafende Platte anlief.

## [2.6.27] – 2026-10-24

### Hinzugefügt

- Windows-Programm mit Reitern wie die Weboberfläche (Spiele, PKG, Spielstände, Werkzeuge, Formatieren).
- Werkzeuge an der PS5 auch im PC-Programm: Tempo messen, Prüfen & reparieren, Umbenennen, Image-Sicherung.

## [2.6.26] – 2026-10-24

### Hinzugefügt

- PKG-Reiter liest den Paketkopf: PKG/fPKG bei PS5-Paketen, Titel-ID und Update bei PS4-Paketen.

## [2.6.25] – 2026-10-24

### Hinzugefügt

- Neue Oberfläche in Reitern mit Formatieren im roten Warnrahmen.
- Typ-Kennzeichen der Spiele (Dump-Ordner, exFAT, ffpfs, ffpfsc, ffpkg).
- PKG-Reiter mit allen `.pkg`-Dateien des Laufwerks.
- Image-Sicherung fortsetzen und unvollständige Sicherungen verwerfen.

### Geändert

- Überarbeitete Spieleliste; Größen der Ordner-Spiele werden im Hintergrund ermittelt.

## [2.6.24] – 2026-10-24

### Geändert

- Verschieben-Dialog: Hinweis, wenn ShadowMountPlus das Löschen eines Originals ablehnt; neutrale Farbe.

## [2.6.23] – 2026-10-24

### Hinzugefügt

- „Spiele verschieben …“ zwischen Laufwerken, mit SHA-256-Prüfung jeder Datei.

## [2.6.22] – 2026-10-24

### Hinzugefügt

- Weboberfläche: Spieleliste nach Name, Größe oder Titel-ID sortieren; Größe von Ordner-Spielen.

## [2.6.21] – 2026-10-24

### Geändert

- Prüfbericht nach dem Formatieren ohne Warnfarbe.

## [2.6.20] – 2026-10-24

### Hinzugefügt

- Prüfbericht nach dem Formatieren mit einzelnen Ergebnissen.
- Nachkontrolle des frisch geschriebenen exFAT-Dateisystems.

## [2.6.19] – 2026-10-24

### Hinzugefügt

- Spielstände: Vorversionen der Sicherung (die neueste und zwei davor bleiben).
- Liste zeigt den Stand der Sicherung; Wiederherstellen vergleicht mit dem aktuellen Stand.

## [2.6.18] – 2026-10-24

### Behoben

- Die Restzeit-Zeile blieb nach dem Auftrag stehen.

## [2.6.17] – 2026-10-23

### Geändert

- Durchgehender Fortschrittsbalken bei Echtheitsprüfung, Tempomessung und vollständigem Formatieren.
- Spiele löschen nennt das Spiel.

## [2.6.16] – 2026-10-23

### Geändert

- Fortschritt der Image-Sicherung nach belegten Bytes; Menge und Restzeit unter dem Balken.

## [2.6.15] – 2026-10-23

### Geändert

- Spielstände: Container eines Spiels werden erst beim Aufklappen gezeigt.

## [2.6.14] – 2026-10-23

### Behoben

- Setzen der Änderungszeit von Spielständen probiert mehrere Systemaufrufe.

## [2.6.13] – 2026-10-23

### Behoben

- Zeitstempel-Reparatur für Spielstände funktioniert auf der PS5.

## [2.6.12] – 2026-10-23

### Hinzugefügt

- `POST /api/saves/times` und `tools/ps5_fix_save_times.py` zum Angleichen bereits wiederhergestellter Spielstände.

### Behoben

- Wiederherstellen von Spielständen setzte die Änderungszeit neu, sodass Spiele den Spielstand nicht mehr laden konnten.

## [2.6.11] – 2026-10-23

### Hinzugefügt

- Wiederherstellen zeigt, wo eine Sicherung liegt.

## [2.6.10] – 2026-10-23

### Geändert

- Spielstände nach Spiel gruppiert.

## [2.6.9] – 2026-10-23

### Hinzugefügt

- PS4-Spielstände sichern und wiederherstellen.

### Geändert

- Die Systemkopie `sce_bu` wird nicht mehr aufgelistet.

## [2.6.8] – 2026-10-22

### Hinzugefügt

- Sichern und Wiederherstellen von Spielständen lassen sich abbrechen.
- Kennzeichen PS5/PS4 je Spielstand.

## [2.6.7] – 2026-10-22

### Geändert

- Echter Fortschritt beim Sichern und Wiederherstellen von Spielständen.

## [2.6.6] – 2026-10-22

### Hinzugefügt

- Spielnamen in der Spielstände-Liste, Mehrfachauswahl und Sichern auf die PS5 oder ein USB-Laufwerk.
- Wiederherstellen aus gefundenen Sicherungen oder einer hochgeladenen ZIP.

### Behoben

- Sichern im PS5-Browser tat nichts; zusätzliche Fehlerseite beim Download.

## [2.6.5] – 2026-10-22

### Hinzugefügt

- PS5-Spielstände sichern und wiederherstellen (Seite „Spielstände“).

### Geändert

- Windows-Programm baut sich in unter einer Sekunde auf.

## [2.6.4] – 2026-10-21

### Hinzugefügt

- „Zuletzt: …“ am Laufwerk zeigt den letzten Auftrag.

### Behoben

- Bei unumkehrbaren Fragen ist „Abbrechen“ vorgewählt.
- Tastenkürzel wirken nicht mehr während eines Auftrags oder bei offenem Dialog.
- „Image prüfen“ hielt fremde `.sha256` für beschädigt.

## [2.6.3] – 2026-10-21

### Hinzugefügt

- Auftragsverlauf auf der PS5 und in den PC-Programmen.
- `SHA256SUMS` an jedem Release.

## [2.6.2] – 2026-10-21

### Hinzugefügt

- „Was ist neu“ mit Download der passenden Datei.
- Update-Hinweis in der Weboberfläche.
- Linux als AppImage und für ARM64.

## [2.6.1] – 2026-10-20

### Hinzugefügt

- Sicherungen auf der PS5 verwalten (prüfen, löschen).
- Suche und Sortierung in der Spieleliste; Tastenkürzel; Kurzinfos an Knöpfen.

### Geändert

- Design „Automatisch“ folgt dem System auch im laufenden Betrieb.

## [2.6.0] – 2026-10-20

### Hinzugefügt

- Neue Oberfläche der PC-Programme in Hell und Dunkel, mit Seitenleiste und Laufwerkskarten.
- „Image prüfen“ ohne Zurückschreiben; Sicherungen auf der PS5 löschen.
- Hinweis auf neue Versionen.

### Behoben

- Fehler beim Wechsel von „Am PC – für PS5“ nach „Am PC – frei“.

## [2.5.11] – 2026-10-19

### Hinzugefügt

- Image-Sicherung von schreibgeschützten Sticks und SD-Karten.

## [2.5.10] – 2026-10-19

### Geändert

- PS5-USB-Formatierer: Spieleliste mit Kästchen; größeres Fenster.

## [2.5.9] – 2026-10-19

### Behoben

- Schreibfehler beim Zurückschreiben wurden als Erfolg gemeldet.
- Einfrieren beim Öffnen von „Sichern …“/„Wiederherstellen …“.
- „Kachel neu anmelden“ konnte hängen bleiben.

### Sicherheit

- Windows prüft direkt vor dem Schreiben erneut, dass der gewählte Datenträger steckt.
- Images mit anderer Sektorgröße und Images auf dem Datenträger selbst werden abgelehnt.

## [2.5.8] – 2026-10-19

### Hinzugefügt

- „Kachel neu anmelden“, damit die PS5 nach einem Update die richtige Version zeigt.

## [2.5.7] – 2026-10-18

### Hinzugefügt

- Versionsabgleich mit der PS5 und Angebot, die neue Fassung zu senden.

### Geändert

- Image-Sicherung etwa sechsmal schneller (SHA-NI, zstd auf bis zu vier Kernen).
- Weboberfläche: Design und Beenden oben.

## [2.5.6] – 2026-10-18

### Hinzugefügt

- Fortschrittsbalken beim Einlesen der Datenträger, bei der PS5-Suche und nach „ELF senden“.

### Geändert

- Modi heißen „An der PS5“, „Am PC – für PS5“ und „Am PC – frei“.

## [2.5.5] – 2026-10-18

### Behoben

- Weboberfläche: Kopfzeile bricht bei wenig Platz sauber um.

## [2.5.4] – 2026-10-18

### Geändert

- Weboberfläche: Sprachauswahl oben im Kopf.

## [2.5.3] – 2026-10-18

### Hinzugefügt

- Versionsanzeige in allen Programmen und an der App-Kachel.

### Geändert

- mkntfs 2026.9.28 und mke2fs 1.47.4.

## [2.5.2] – 2026-10-17

### Hinzugefügt

- Image-Sicherung im PC-Programm für Sticks an der PS5, auch auf den PC und vom PC.
- Dialog „Auftrag nicht gestartet“ mit Grund.

## [2.5.1] – 2026-10-17

### Geändert

- Image-Sicherung überspringt leere Bereiche (z. B. 8 statt 53 Sekunden für einen fast leeren Stick).

### Sicherheit

- Bei laufendem Spiel werden eingebundene Laufwerke nicht mehr abgemeldet.

## [2.5.0] – 2026-10-17

### Hinzugefügt

- Image-Sicherung: ganze Laufwerke als `.img.zst` sichern und wiederherstellen, an der PS5 und am PC.

## [2.4.9] – 2026-10-17

### Geändert

- Nur Dokumentation: README um „ELF senden“, PS5-Suche und Verwechslungsschutz ergänzt.

## [2.4.8] – 2026-10-17

### Behoben

- Partitions-Editor: nur noch eine startfähige Partition; unmögliche Dateisysteme werden vor dem Löschen abgelehnt.
- Umbenennen nur bei genau einem Laufwerk auf dem Datenträger.
- Echtheitsprüfung: tote Sticks als „defekt“, gefälschte Sticks mit Fehlern hinter der Grenze erkannt.

## [2.4.7] – 2026-10-17

### Behoben

- „ELF senden“ meldete Erfolg, obwohl die neue Fassung nicht startete.
- PS5-Suche unter Linux wieder schnell.
- Folgeaktionen nach einer Prüfung gelten immer dem geprüften Stick.

## [2.4.6] – 2026-10-17

### Hinzugefügt

- „ELF senden“ schickt den eingebauten Formatierer an die PS5 und ersetzt eine ältere Fassung.

## [2.4.5] – 2026-10-17

### Geändert

- PS5-Suche findet die PS5 auch hinter NAT (WSL, virtuelle Maschinen).

## [2.4.4] – 2026-10-17

### Hinzugefügt

- „Spiele löschen …“ als Knopf in der PS5-App.
- Seriennummer-Abgleich gegen vertauschte baugleiche Sticks.
- Entwickler-Fußzeile.

### Behoben

- Linux: Programme starteten nicht, wenn `xrandr` installiert ist.
- FAT32-Bezeichnung mit Umlauten verhinderte die Verbindung zur PS5.

## [2.4.3] – 2026-10-16

### Behoben

- Umstecken an der PS5 zuverlässiger; NTFS/ext4 auf langsamen Sticks melden keinen vorschnellen Fehler.
- PC-Programme erreichen die PS5 auch mit eingetragenem Proxy.
- Dateisystem-Auswahl entspricht genau dem, was der Helfer kann.

## [2.4.2] – 2026-10-16

### Behoben

- Eingelöteter eMMC-Speicher wird nicht mehr als SD-Karte angeboten.
- Abbrechen vor dem ersten Schreiben ließ trotzdem formatieren.
- MBR-Partitionen über 2 TB und HFS+ auf großen Partitionen.

## [2.4.1] – 2026-10-16

### Entfernt

- README: Hinweis auf eine geplante Mac-Fassung.

## [2.4.0] – 2026-10-16

### Hinzugefügt

- Linux-Fassung beider PC-Programme.

### Behoben

- Windows: ext2/3/4 nach neu angelegter FAT16-/NTFS-Partition scheiterte manchmal.

## [2.3.1] – 2026-10-15

### Geändert

- Kürzerer Warnhinweis oben; Lizenz GPL-3.0; neue README in fünf Sprachen.

## [2.3.0] – 2026-10-15

### Hinzugefügt

- Fünf Sprachen (Deutsch, Englisch, Italienisch, Spanisch, Französisch).
- Anleitung mit Knopf „Hilfe“.
- „Am PC Standard“ und eigenes Programm `USB-Formatierer.exe` mit allen Dateisystemen.
- Expertenmodus für mehrere Partitionen.

## [2.2.1] – 2026-10-15

### Behoben

- Windows-Programm: der PC-Modus aus 2.2.0 funktionierte nicht.

## [2.2.0] – 2026-10-15

### Hinzugefügt

- „USB an diesem PC“ im Windows-Programm.
- Spiele löschen über ShadowMountPlus.
- Gefälschte Sticks werden gemerkt und nur im echten Bereich formatiert.

### Sicherheit

- Server parallel und robust gegen langsame Verbindungen; Content-Security-Policy; Prüfsumme des Windows-Helfers.

## [2.1.7] – 2026-10-13

### Geändert

- Windows-Programm: Fortschrittsbalken wächst sichtbar mit; anderswo gestartete Aufträge werden angezeigt.

## [2.1.6] – 2026-10-13

### Geändert

- Fortschritt wird in jedem offenen Browser angezeigt.

## [2.1.5] – 2026-10-13

### Geändert

- Auswahlfelder mit eigenem, dezentem Pfeil.

## [2.1.4] – 2026-10-13

### Geändert

- Hauptkarte leicht durchsichtig und weichgezeichnet.

## [2.1.3] – 2026-10-13

### Geändert

- Hauptkarte ohne Bild und leicht durchsichtig.

## [2.1.2] – 2026-10-13

### Geändert

- Hauptkarte ohne Hintergrundbild.

## [2.1.1] – 2026-10-13

### Geändert

- Echtheitstest schneller (höchstens 128 Stichproben), mit Restzeit.

## [2.1.0] – 2026-10-13

### Hinzugefügt

- Weboberfläche in zwei Spalten; Größenregler.
- `.ffpfs`/`.ffpfsc`-Spiele mit Titel-ID und Namen.

## [2.0.0] – 2026-10-13

### Hinzugefügt

- Weboberfläche mit Reitern und Laufwerkskarten.
- Spiele und PKG-Dateien anzeigen, doppelte Spiele erkennen.
- Echtheitstest, Tempo messen, vollständig formatieren, Ordner-Vorlage, Umbenennen.
- exFAT prüfen und reparieren; GPT ab 2 TB.

### Behoben

- App-Starter baut die Sandbox sauber ab.

[Unveröffentlicht]: https://github.com/strongt1me/ps5-usb-formatierer/compare/v2.6.87...HEAD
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
