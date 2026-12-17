<div align="center">

🌐 [Deutsch](README.de.md) · [English](README.md) · [Italiano](README.it.md) · [Español](README.es.md) · **Français**

<img src="docs/images/logo.png" width="140" alt="Formateur USB">

# Formateur USB

**Formatez clés et disques USB – directement sur la PS5 ou sur le PC.**<br>
Avec test d'authenticité et de vitesse, sauvegarde image, gestion des jeux, tous les systèmes de fichiers courants et vos propres partitions.

[![Version](https://img.shields.io/badge/Version-2.6.82-185fa5?style=for-the-badge)](../../releases/latest)
[![Licence](https://img.shields.io/badge/Licence-GPL--3.0-6e7781?style=for-the-badge)](LICENSE)
[![Plateforme](https://img.shields.io/badge/Plateforme-PS5%20%7C%20Windows%20%7C%20Linux-0070d1?style=for-the-badge)](#-téléchargement)
[![Firmware](https://img.shields.io/badge/Firmware-1.00%20%E2%80%93%2014.22-8250df?style=for-the-badge)](#-téléchargement)
[![Langues](https://img.shields.io/badge/Langues-DE%20%7C%20EN%20%7C%20IT%20%7C%20ES%20%7C%20FR-3b6d11?style=for-the-badge)](#-fonctions)

[Fonctions](#-fonctions) · [Téléchargement](#-téléchargement) · [Démarrage rapide](#-démarrage-rapide) · [Aperçus](#-aperçus) · [Compiler](#-compiler) · [Licences](#-licences)

<img src="docs/images/fr/web.webp" width="900" alt="Interface web du Formateur USB">

</div>

## ✨ Fonctions

<table>
<tr>
<td width="33%" valign="top">

### 🎮 Conçu pour la PS5
exFAT avec 64 Ko – idéal pour ShadowMountPlus. Crée tout de suite les dossiers `homebrew`, `etaHEN/games` et `pkg`. Se lance depuis sa propre vignette.

</td>
<td width="33%" valign="top">

### 🔌 Sans débrancher
Le formateur déconnecte par logiciel les lecteurs montés et les reprend avant que la PS5 ne les remonte.

</td>
<td width="33%" valign="top">

### 🕹️ Les jeux en un coup d'œil
Jeux (dossiers et images avec ID de titre), fichiers PKG et occupation : copier, déplacer, vérifier et supprimer – avec détection des doublons et nettoyage. Détails sous le tableau.

</td>
</tr>
<tr>
<td valign="top">

### 🛡️ Test d'authenticité
Détecte les clés à capacité contrefaite et, si vous le souhaitez, ne formate que la zone réelle. Mesure les vitesses de lecture et d'écriture.

</td>
<td valign="top">

### 🧩 Tous les systèmes de fichiers
exFAT, FAT32 (même au-delà de 32 Go), NTFS, FAT16, ext4/ext3/ext2 et HFS+ – unité d'allocation au choix.

</td>
<td valign="top">

### 🗂️ Mode expert
Plusieurs partitions en MBR (jusqu'à 4) ou GPT (jusqu'à 16) : système de fichiers, taille, type, nom, amorçable.

</td>
</tr>
<tr>
<td valign="top">

### 🩺 Vérifier et réparer
Vérifie et répare exFAT, renomme les lecteurs sans perte de données, formatage complet qui écrit et vérifie chaque secteur.

</td>
<td valign="top">

### 🌍 Cinq langues
Deutsch, English, Italiano, Español et Français – avec un guide détaillé derrière le bouton « Aide ».

</td>
<td valign="top">

### 📱 Utilisable partout
Navigateur de la PS5, téléphone ou PC (code QR) et deux programmes PC pour Windows et Linux. Thème clair ou sombre, taille réglable, en plein écran sur le téléviseur.

</td>
</tr>
<tr>
<td valign="top">

### 📤 Envoyer l'ELF
Le programme PC envoie le formateur intégré à la PS5 d'un clic (port 9021) – et remplace une ancienne version déjà lancée.

</td>
<td valign="top">

### 📡 Trouve la PS5
Les programmes PC trouvent seuls la PS5 sur le réseau domestique – même depuis WSL ou une machine virtuelle.

</td>
<td valign="top">

### 🔒 Pas de confusion
Contrôle du numéro de série : si une autre clé du même modèle est branchée entre-temps, rien n'est formaté. Après le résultat « contrefaite » ou « défectueuse », l'ancien système de fichiers à moitié écrasé est supprimé.

</td>
</tr>
<tr>
<td colspan="3" valign="top">

### 💾 Sauvegarder et restaurer des images
Sauvegarde un lecteur entier en <code>.img.zst</code> – en exFAT et FAT32 seulement les zones occupées, compressées avec zstd, avec un <code>.sha256</code>. Sur la PS5 vers le stockage interne, un autre lecteur USB ou en téléchargement ; sur le PC dans n'importe quel dossier, même depuis des clés et cartes SD verrouillées en écriture. Réécriture avec vérification ensuite – aussi par envoi depuis un téléphone ou un PC. <code>zstd -d</code> en fait une image ordinaire.

### 🎮 Sauvegardes : copier et restaurer
Affiche les sauvegardes PS5 et PS4 avec le nom du jeu et l'utilisateur. « Sauvegarder » fonctionne exactement comme le PS5 Cooling &amp; System Center : copie chiffrée et inchangée dans <code>PS5-Sicherung/Spielstaende</code> sur un lecteur USB ou en interne, chaque fichier est relu et vérifié – les deux programmes voient les copies de l'autre. On peut en restaurer des titres sur la même console et vérifier une copie à tout moment. « En ZIP » exporte un ZIP par sauvegarde (même format que Cooling Center et Garlic SaveMgr) pour une autre console ou un autre utilisateur, dans <code>PS5-Sicherung/Spielstand-ZIP</code> ou en téléchargement. L'import de ZIP fonctionne pour n'importe quel utilisateur, même sur une autre PS5 : le formateur crée une nouvelle image de sauvegarde, définit le compte et le propriétaire et l'inscrit dans la base de données des sauvegardes de la PS5 (les ZIP de Garlic SaveMgr aussi). Avant chaque restauration et import, l'état actuel est conservé comme copie à part, un jeu en cours bloque les modifications et tout peut être annulé.

</td>
</tr>
<tr>
<td valign="top">

### 🕓 Historique
Les dernières tâches et leur résultat – sur la PS5 et sur le PC. Chaque lecteur indique ce qui lui est arrivé en dernier.

</td>
<td valign="top">

### 🔔 Toujours à jour
Avis de nouvelles versions dans l'interface web et les programmes PC ; « Nouveautés » avec le téléchargement du bon fichier et de sa somme de contrôle.

</td>
<td valign="top">

### ⌨️ Raccourcis
Programmes PC : F1 guide, F5 relire, Ctrl+1 … 5 pages, Ctrl+F rechercher des jeux, Ctrl+H historique.

</td>
</tr>
</table>

<details>
<summary><b>🕹️ Les jeux en un coup d'œil – tous les détails</b></summary>

- **Copier et déplacer** des jeux entre lecteurs et le stockage interne de la PS5, avec leur dossier backport et leurs sommes de contrôle ; les fichiers PKG peuvent aussi être déplacés et supprimés.
- **Avant la copie**, la destination est vérifiée (espace libre ; FAT32 et fichiers de plus de 4 Go) ; les dialogues indiquent l'espace libre restant.
- **Les copies interrompues** reprennent là où elles s'étaient arrêtées (même sélection) ; les copies partielles restantes sont affichées et peuvent être abandonnées. Plusieurs copies peuvent être mises en file d'attente.
- **Les fichiers PKG** indiquent la version du jeu et le firmware requis par rapport à ce qui est installé sur la PS5.
- **Les doublons** sont détectés et indiquent quelle version est la plus ancienne ; « Sélectionner la version plus ancienne » la présélectionne. « Supprimer des jeux … » retire les jeux avec leur vignette.
- **Vérifier les jeux** compare les images avec leur fichier .sha256 ; « Créer la somme de contrôle » en écrit une pour les images qui n'en ont pas. Les jeux en dossier reçoivent une liste de sommes (`<nom>.manifest.sha256`) qui signale les fichiers modifiés, manquants et nouveaux.
- **Nettoyer** trouve les restes (sommes ou dossiers backport sans jeu, dossiers de jeux vides, sur le stockage interne aussi les anciennes sauvegardes qu'une restauration a dû conserver) et ne supprime que ce qui est coché.
- **Recherche et détails :** la liste des jeux peut être filtrée ; un clic sur un jeu affiche ses détails.
- **Diagnostic :** l'app Windows écrit les erreurs inattendues dans un journal et propose « Copier le rapport » (Ctrl+Maj+B) ; la page web propose un rapport de diagnostic à copier.

</details>

## 📦 Téléchargement

Tous les fichiers se trouvent dans la [dernière version](../../releases/latest). Les changements de chaque version : [CHANGELOG.md](CHANGELOG.md) (en anglais).

| Fichier | Rôle |
|---|---|
| `PPSA86920.zip` | **Vignette de l'app pour la PS5 :** décompressez et copiez le dossier `PPSA86920` dans `/data/homebrew/` (par ex. via FTP). ShadowMountPlus enregistre l'app. |
| `usb_format.elf` | **Le formateur (payload).** L'app le lance elle-même, le programme PC l'envoie via « Envoyer l'ELF » ; sinon, envoyez-le à la main au chargeur ELF (port 9021). |
| `PS5-USB-Formatierer.exe` | **Programme Windows avec fonctions PS5 :** « Sur la PS5 » (via le réseau), « Sur le PC – pour la PS5 », « Sur le PC – formatage libre » – avec l'ELF intégré. |
| `USB-Formatierer.exe` | **Programme Windows sans fonctions PS5 :** tous les systèmes de fichiers, partitions et mode expert. |
| `PS5-USB-Formatierer-x86_64.AppImage`<br>`USB-Formatierer-x86_64.AppImage` | **Les deux mêmes programmes pour Linux** en AppImage : le rendre exécutable (`chmod +x`) et le lancer – aucune installation. Pour ARM64 (p. ex. Raspberry Pi 4/5), les fichiers avec `aarch64`. |
| `PS5-USB-Formatierer-linux-x86_64.tar.gz`<br>`USB-Formatierer-linux-x86_64.tar.gz` | Les mêmes programmes Linux en archive : décompresser et lancer (aussi en `aarch64`). |
| `USB-Formatierer-Guide-fr.pdf`<br>(aussi `-de`, `-en`, `-it`, `-es`) | **Le guide en PDF** dans les cinq langues – avec l'aide en cas de problème. |
| `SHA256SUMS` | **Sommes de contrôle de tous les fichiers** pour vérifier les téléchargements : `sha256sum -c --ignore-missing SHA256SUMS` (Windows : `certutil -hashfile <fichier> SHA256`). |

**Prérequis :** une PS5 avec un jailbreak actif et un chargeur ELF (firmware 1.00 à 14.22 grâce au PS5 Payload SDK 0.50, testé avec 12.00) ; ShadowMountPlus pour la vignette de l'app et la suppression des jeux. Windows 10 ou 11 (64 bits) ; pour formater sur le PC, Windows demande une fois les droits d'administrateur. Linux (x86_64 ou ARM64) : pour formater, le système demande le mot de passe administrateur (pkexec/polkit) ; NTFS, FAT16 et ext sont écrits par les outils système de `ntfs-3g`, `dosfstools` et `e2fsprogs`.

## 🚀 Démarrage rapide

1. **Installer :** copiez le dossier `PPSA86920` du ZIP dans `/data/homebrew/` sur la PS5.
2. **Lancer :** chargez le jailbreak et ouvrez la vignette **USB-Formatierer**. L'interface s'affiche dans le navigateur de la PS5 – via le code QR ou à l'adresse `http://<IP-PS5>:8190` aussi sur téléphone ou PC (si le port est pris : 8191 à 8199 – la notification « prêt » indique l'adresse). Sans vignette : dans le programme PC « PS5-USB-Formatierer », cliquez sur **Envoyer l'ELF**.
3. **Formater :** choisissez un lecteur, réglez le système de fichiers et le nom, appuyez sur **Formater** – c'est fait.

> [!IMPORTANT]
> **Nouveau port : 8190 au lieu de 8090.** Jusqu'à la version 2.6.77, le formateur utilisait le port 8090. Mettez à jour vos favoris ainsi que le programme PC – les versions antérieures ne cherchent que sur le 8090. Éteignez un ancien formateur encore en marche avant d'envoyer la nouvelle version (ou redémarrez la PS5).

> [!WARNING]
> Pendant l'utilisation, ne débranchez ni ne rebranchez aucun support USB sur la PS5. Elle les rattache aux jeux et applications en cours – ceux-ci ne redémarrent souvent qu'après un redémarrage de la console. Ne débranchez que si le formateur vous le demande expressément.

Le bouton **Aide** ouvre le guide détaillé en cinq langues – dans l'interface web et dans les programmes PC ; chaque version le contient aussi en PDF.

## 🖼️ Aperçus

<table>
<tr>
<td width="50%" align="center"><img src="docs/images/fr/ps5.webp" alt="Navigateur de la PS5"><br><sub><b>Dans le navigateur de la PS5 sur le téléviseur</b></sub></td>
<td width="50%" align="center"><img src="docs/images/fr/dialog.webp" alt="Confirmation"><br><sub><b>Confirmation – si le lecteur contient des jeux, il faut le confirmer expressément</b></sub></td>
</tr>
<tr>
<td align="center"><img src="docs/images/fr/light.webp" alt="Thème clair"><br><sub><b>Thème clair – clé contrefaite détectée, seule la zone réelle est utilisée</b></sub></td>
<td align="center"><img src="docs/images/fr/help.webp" alt="Guide"><br><sub><b>Guide en cinq langues derrière le bouton « Aide »</b></sub></td>
</tr>
<tr>
<td colspan="2" align="center"><img src="docs/images/fr/backup.webp" alt="Sauvegarder et restaurer des images" width="640"><br><sub><b>Sauvegarder et restaurer des images – en interne, sur un autre lecteur USB ou en téléchargement</b></sub></td>
</tr>
<tr>
<td align="center"><img src="docs/images/fr/win_ps5.webp" alt="Windows : Sur la PS5" width="420"><br><sub><b>Windows : Sur la PS5 – trouve seul la PS5, « Envoyer l'ELF » y envoie le formateur</b></sub></td>
<td align="center"><img src="docs/images/fr/win_std.webp" alt="Windows : Formateur USB" width="420"><br><sub><b>Windows : Formateur USB – tous les systèmes de fichiers</b></sub></td>
</tr>
<tr>
<td colspan="2" align="center"><img src="docs/images/fr/win_expert.webp" alt="Mode expert" width="520"><br><sub><b>Mode expert – vos propres partitions avec exFAT, NTFS, HFS+ et ext4</b></sub></td>
</tr>
</table>

## 🛠️ Compiler

| Partie | Comment faire |
|---|---|
| Payload et lanceur de l'app | WSL/Linux avec [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) : `make -C usb_format all app PS5_PAYLOAD_SDK=…` (`app` nécessite `ps5-native-tool`, voir `usb_format/app/build_title.sh`) |
| Dossier de l'app | `usb_format/dump/build.ps1` (.NET 10) |
| Programmes Windows | `windows/build_exe.bat` (outils : `pip install -r windows/requirements-build.txt`) – compile aussi l'assistant `usbfmt_win.exe` et `mke2fs.exe` |
| Programmes Linux | `windows/build_linux.sh [usb_format.elf]` (Python 3 avec tkinter, PyInstaller et Pillow, gcc) – compile aussi l'assistant `usbfmt_linux`. La CI (`.github/workflows/linux.yml`) compile et teste tout sous Ubuntu, y compris sur des périphériques loop. |
| Tests | Linux/WSL : `usb_format/test/*.sh`, interface web : `node usb_format/test/web_logic_test.js usb_format/web/index.html` |
| Mettre à jour sa propre PS5 | `python tools/ps5_deploy.py update --host <IP-PS5>` – dossier de l'app (sauvegardé avant) et formateur ; ensuite `… tile` pour la vignette |
| Traductions | `usb_format/i18n/*.json` (`tools/i18n_gen.py`, `tools/web_i18n.py`) et `windows/i18n_app.json` (`windows/i18n_check.py`) |

## 📄 Licences

Le Formateur USB est distribué sous [GNU General Public License 3.0](LICENSE). Le code tiers inclus conserve sa propre licence :

- `usb_format/third_party/exfatprogs` – exfatprogs 1.4.3, **GPL-2.0-or-later** (fsck.exfat est intégré au formateur, `usb_format.elf` relève donc aussi de la GPL)
- `usb_format/tools/bin` – mkntfs (ntfs-3g) et mke2fs (e2fsprogs), GPL, voir `THIRD_PARTY_NOTICES.txt`
- `windows/mke2fs` – mke2fs d'e2fsprogs 1.47.4 pour ext2/3/4 sur le PC, GPL, voir `NOTICE.txt`
- `usb_format/app/sce_module/libc.prx` – GPL-3.0-or-later, voir `NOTICE.txt`
- `usb_format/third_party/zstd` – zstd 1.5.7 (Meta Platforms) pour la sauvegarde image, **licence BSD** (ou GPL-2.0), voir `LICENSE` sur place
- `usb_format/third_party/sqlite3` – SQLite 3.46.0 pour la base de données des sauvegardes de la PS5, **domaine public**
- `usb_format/third_party/cjson` – cJSON 1.7.19 pour `chives.json`, **MIT**, voir `cJSON.h` sur place
- `usb_format/third_party/libdeflate` – libdeflate 1.26 (décompression et CRC-32 uniquement) pour les fichiers ZIP d'autres outils, **MIT**, voir `COPYING` sur place
- `usb_format/src/webfull.c` – plein écran dans le navigateur de la PS5 : méthode de recherche et motifs d'après BFpilot 0.5.2 (ItsBlurf), **MIT**, voir `usb_format/third_party/bfpilot/LICENSE` ; l'idée vient d'owendswang ([ps5-web-browser-fullscreen](https://github.com/owendswang/ps5-web-browser-fullscreen))
- `usb_format/web/index.html` – code QR construit d'après Project Nayuki, **MIT**

Utilisation à vos risques – sauvegardez d'abord vos données importantes.

<div align="center"><sub>Développé par <a href="https://github.com/strongt1me">strongt1me</a> · pour la communauté PS5</sub></div>
