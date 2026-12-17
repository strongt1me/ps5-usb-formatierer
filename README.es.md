<div align="center">

🌐 [Deutsch](README.de.md) · [English](README.md) · [Italiano](README.it.md) · **Español** · [Français](README.fr.md)

<img src="docs/images/logo.png" width="140" alt="Formateador USB">

# Formateador USB

**Formatea pendrives y discos USB – directamente en la PS5 o en el PC.**<br>
Con prueba de autenticidad y velocidad, copia de imagen, gestión de juegos, todos los sistemas de archivos habituales y particiones propias.

[![Versión](https://img.shields.io/badge/Versi%C3%B3n-2.6.83-185fa5?style=for-the-badge)](../../releases/latest)
[![Licencia](https://img.shields.io/badge/Licencia-GPL--3.0-6e7781?style=for-the-badge)](LICENSE)
[![Plataforma](https://img.shields.io/badge/Plataforma-PS5%20%7C%20Windows%20%7C%20Linux-0070d1?style=for-the-badge)](#-descarga)
[![Firmware](https://img.shields.io/badge/Firmware-1.00%20%E2%80%93%2014.22-8250df?style=for-the-badge)](#-descarga)
[![Idiomas](https://img.shields.io/badge/Idiomas-DE%20%7C%20EN%20%7C%20IT%20%7C%20ES%20%7C%20FR-3b6d11?style=for-the-badge)](#-funciones)

[Funciones](#-funciones) · [Descarga](#-descarga) · [Primeros pasos](#-primeros-pasos) · [Capturas](#-capturas) · [Compilar](#-compilar) · [Licencias](#-licencias)

<img src="docs/images/es/web.webp" width="900" alt="Interfaz web del Formateador USB">

</div>

## ✨ Funciones

<table>
<tr>
<td width="33%" valign="top">

### 🎮 Hecho para la PS5
exFAT con 64 KB – ideal para ShadowMountPlus. Crea al momento las carpetas `homebrew`, `etaHEN/games` y `pkg`. Se inicia desde su propio icono.

</td>
<td width="33%" valign="top">

### 🔌 Sin desconectar
El formateador desconecta por software las unidades montadas y las toma antes de que la PS5 vuelva a montarlas.

</td>
<td width="33%" valign="top">

### 🕹️ Juegos a la vista
Juegos (carpetas e imágenes con ID de título), archivos PKG y ocupación: copiar, mover, comprobar y borrar – con detección de duplicados y limpieza. Detalles debajo de la tabla.

</td>
</tr>
<tr>
<td valign="top">

### 🛡️ Prueba de autenticidad
Detecta pendrives con capacidad falsificada y, si quieres, formatea solo la zona real. Mide la velocidad de lectura y escritura.

</td>
<td valign="top">

### 🧩 Todos los sistemas de archivos
exFAT, FAT32 (también de más de 32 GB), NTFS, FAT16, ext4/ext3/ext2 y HFS+ – con la unidad de asignación que quieras.

</td>
<td valign="top">

### 🗂️ Modo experto
Varias particiones con MBR (hasta 4) o GPT (hasta 16): sistema de archivos, tamaño, tipo, etiqueta, arrancable.

</td>
</tr>
<tr>
<td valign="top">

### 🩺 Comprobar y reparar
Comprueba y repara exFAT, renombra unidades sin perder datos, formateo completo que escribe y comprueba cada sector.

</td>
<td valign="top">

### 🌍 Cinco idiomas
Deutsch, English, Italiano, Español y Français – con una guía detallada tras el botón «Ayuda».

</td>
<td valign="top">

### 📱 Úsalo donde quieras
Navegador de la PS5, móvil o PC (código QR) y dos programas de PC para Windows y Linux. Tema claro u oscuro, tamaño ajustable, en el televisor también a pantalla completa.

</td>
</tr>
<tr>
<td valign="top">

### 📤 Enviar ELF
El programa de PC envía el formateador integrado a la PS5 con un clic (puerto 9021) – y sustituye una versión anterior que esté en marcha.

</td>
<td valign="top">

### 📡 Encuentra la PS5
Los programas de PC encuentran solos la PS5 en la red doméstica – también desde WSL o una máquina virtual.

</td>
<td valign="top">

### 🔒 Sin confusiones
Comprobación del número de serie: si mientras tanto hay otro pendrive del mismo modelo conectado, no se formatea nada. Tras el resultado «falsificado» o «defectuoso» se elimina el antiguo sistema de archivos medio sobrescrito.

</td>
</tr>
<tr>
<td colspan="3" valign="top">

### 💾 Guardar y restaurar imágenes
Guarda una unidad entera como <code>.img.zst</code> – en exFAT y FAT32 solo las áreas ocupadas, comprimidas con zstd, con <code>.sha256</code>. En la PS5 en el almacenamiento interno, en otra unidad USB o como descarga; en el PC en cualquier carpeta, también desde memorias y tarjetas SD con el interruptor de protección activado. Vuelve a escribirla con comprobación posterior – también subiéndola desde el móvil o el PC. Con <code>zstd -d</code> el archivo se convierte en una imagen normal.

### 🎮 Partidas guardadas: copiar y restaurar
Muestra las partidas guardadas de PS5 y PS4 con nombre del juego y usuario. «Copiar» funciona exactamente como el PS5 Cooling &amp; System Center: copia cifrada y sin cambios en <code>PS5-Sicherung/Spielstaende</code> en una unidad USB o internamente, cada archivo se vuelve a leer y se comprueba – ambos programas ven las copias del otro. De ahí se restauran títulos en la misma consola y se puede comprobar una copia en cualquier momento. «Como ZIP» exporta un ZIP por partida (mismo formato que Cooling Center y Garlic SaveMgr) para otra consola u otro usuario, a <code>PS5-Sicherung/Spielstand-ZIP</code> o como descarga. La importación de ZIP funciona para cualquier usuario, también en otra PS5: el formateador crea una nueva imagen de la partida, pone la cuenta y el propietario y la añade a la base de datos de partidas de la PS5 (también los ZIP de Garlic SaveMgr). Antes de cada restauración e importación el estado actual se conserva como copia propia, un juego en marcha impide cambios y todo se puede cancelar.

</td>
</tr>
<tr>
<td valign="top">

### 🕓 Historial
Las últimas tareas con su resultado, en la PS5 y en el PC. Cada unidad muestra lo último que se hizo con ella.

</td>
<td valign="top">

### 🔔 Siempre al día
Aviso de nuevas versiones en la interfaz web y en los programas de PC; «Novedades» con la descarga del archivo adecuado y su suma de comprobación.

</td>
<td valign="top">

### ⌨️ Atajos
Programas de PC: F1 guía, F5 volver a leer, Ctrl+1 … 5 páginas, Ctrl+F buscar juegos, Ctrl+H historial.

</td>
</tr>
</table>

<details>
<summary><b>🕹️ Juegos a la vista – todos los detalles</b></summary>

- **Copiar y mover** juegos entre unidades y el almacenamiento interno de la PS5, con su carpeta de backport y sumas de comprobación; los archivos PKG también se pueden mover y borrar.
- **Antes de copiar** se comprueba el destino (espacio libre; FAT32 y archivos de más de 4 GB); los diálogos muestran el espacio que queda libre.
- **Las copias interrumpidas** continúan donde se quedaron (misma selección otra vez); las copias parciales que quedan se muestran y se pueden descartar. Se pueden poner varias copias en cola.
- **Los archivos PKG** muestran la versión del juego y el firmware necesario frente a lo instalado en la PS5.
- **Los duplicados** se detectan y muestran qué versión es más antigua; «Seleccionar la versión más antigua» la preselecciona. «Borrar juegos …» quita los juegos junto con su icono.
- **Comprobar juegos** compara las imágenes con su archivo .sha256; «Crear suma de comprobación» escribe una para las imágenes que no la tienen. Los juegos en carpeta reciben una lista de sumas (`<nombre>.manifest.sha256`) que indica archivos cambiados, faltantes y nuevos.
- **Limpiar** encuentra restos (sumas o carpetas de backport sin juego, carpetas de juegos vacías, en el almacenamiento interno también partidas antiguas que una restauración tuvo que conservar) y borra solo lo marcado.
- **Búsqueda y detalles:** la lista de juegos se puede buscar; un clic en un juego muestra sus detalles.
- **Diagnóstico:** la app de Windows escribe los errores inesperados en un registro y ofrece «Copiar informe» (Ctrl+Mayús+B); la página web ofrece un informe de diagnóstico copiable.

</details>

## 📦 Descarga

Todos los archivos están en la [última versión](../../releases/latest). Los cambios de cada versión: [CHANGELOG.md](CHANGELOG.md) (en inglés).

| Archivo | Para qué |
|---|---|
| `PPSA86920.zip` | **Icono de la app para la PS5:** descomprime y copia la carpeta `PPSA86920` en `/data/homebrew/` (por ejemplo, por FTP). ShadowMountPlus registra la app. |
| `usb_format.elf` | **El formateador (payload).** La app lo inicia sola, el programa de PC lo envía con «Enviar ELF»; si no, envíalo a mano al cargador ELF (puerto 9021). |
| `PS5-USB-Formatierer.exe` | **Programa de Windows con funciones de PS5:** «En la PS5» (por red), «En el PC – para la PS5», «En el PC – formateo libre» – con el ELF integrado. |
| `USB-Formatierer.exe` | **Programa de Windows sin funciones de PS5:** todos los sistemas de archivos, particiones y modo experto. |
| `PS5-USB-Formatierer-x86_64.AppImage`<br>`USB-Formatierer-x86_64.AppImage` | **Los mismos dos programas para Linux** como AppImage: hazlo ejecutable (`chmod +x`) e inícialo; sin instalación. Para ARM64 (p. ej. Raspberry Pi 4/5), los archivos con `aarch64`. |
| `PS5-USB-Formatierer-linux-x86_64.tar.gz`<br>`USB-Formatierer-linux-x86_64.tar.gz` | Los mismos programas de Linux como archivo comprimido: descomprimir y ejecutar (también como `aarch64`). |
| `USB-Formatierer-Guide-es.pdf`<br>(también `-de`, `-en`, `-it`, `-fr`) | **La guía en PDF** en los cinco idiomas, con la solución de problemas. |
| `SHA256SUMS` | **Sumas de comprobación de todos los archivos** para verificar las descargas: `sha256sum -c --ignore-missing SHA256SUMS` (Windows: `certutil -hashfile <archivo> SHA256`). |

**Requisitos:** una PS5 con jailbreak activo y cargador ELF (firmware 1.00 a 14.22 gracias al PS5 Payload SDK 0.50, probado con 12.00); ShadowMountPlus para el icono de la app y para borrar juegos. Windows 10 u 11 (64 bits); para formatear en el PC, Windows pide una vez permisos de administrador. Linux (x86_64 o ARM64): para formatear, el sistema pide la contraseña de administrador (pkexec/polkit); NTFS, FAT16 y ext los escriben las herramientas del sistema de `ntfs-3g`, `dosfstools` y `e2fsprogs`.

## 🚀 Primeros pasos

1. **Instalar:** copia la carpeta `PPSA86920` del ZIP en `/data/homebrew/` de la PS5.
2. **Iniciar:** carga el jailbreak y abre el icono **USB-Formatierer**. La interfaz aparece en el navegador de la PS5 – con el código QR o en `http://<IP-PS5>:8190` también en el móvil o el PC (si el puerto está ocupado: del 8191 al 8199 – la notificación «listo» indica la dirección). Sin icono: en el programa de PC «PS5-USB-Formatierer» haz clic en **Enviar ELF**.
3. **Formatear:** elige la unidad, ajusta el sistema de archivos y la etiqueta, pulsa **Formatear** – listo.

> [!IMPORTANT]
> **Nuevo puerto: 8190 en lugar de 8090.** Hasta la versión 2.6.77 el formateador usaba el puerto 8090. Actualiza los marcadores y también el programa para PC: las versiones anteriores solo buscan en el 8090. Apaga un formateador antiguo que siga ejecutándose antes de enviar la nueva versión (o reinicia la PS5).

> [!WARNING]
> Mientras se usa, no desconectes ni vuelvas a conectar unidades USB en la PS5. La PS5 las vincula a los juegos y aplicaciones en ejecución – después, a menudo solo vuelven a iniciarse tras reiniciar la consola. Desconecta solo cuando el formateador te lo pida expresamente.

El botón **Ayuda** abre la guía detallada en cinco idiomas – en la interfaz web y en los programas de PC; cada versión la incluye también en PDF.

## 🖼️ Capturas

<table>
<tr>
<td width="50%" align="center"><img src="docs/images/es/ps5.webp" alt="Navegador de la PS5"><br><sub><b>En el navegador de la PS5 en el televisor</b></sub></td>
<td width="50%" align="center"><img src="docs/images/es/dialog.webp" alt="Confirmación"><br><sub><b>Confirmación – si la unidad tiene juegos, hay que confirmarlo expresamente</b></sub></td>
</tr>
<tr>
<td align="center"><img src="docs/images/es/light.webp" alt="Tema claro"><br><sub><b>Tema claro – pendrive falsificado detectado, solo se usa la zona real</b></sub></td>
<td align="center"><img src="docs/images/es/help.webp" alt="Guía"><br><sub><b>Guía en cinco idiomas tras el botón «Ayuda»</b></sub></td>
</tr>
<tr>
<td colspan="2" align="center"><img src="docs/images/es/backup.webp" alt="Guardar y restaurar imágenes" width="640"><br><sub><b>Guardar y restaurar imágenes – en el almacenamiento interno, en otra unidad USB o como descarga</b></sub></td>
</tr>
<tr>
<td align="center"><img src="docs/images/es/win_ps5.webp" alt="Windows: En la PS5" width="420"><br><sub><b>Windows: En la PS5 – encuentra sola la PS5, «Enviar ELF» le envía el formateador</b></sub></td>
<td align="center"><img src="docs/images/es/win_std.webp" alt="Windows: Formateador USB" width="420"><br><sub><b>Windows: Formateador USB – todos los sistemas de archivos</b></sub></td>
</tr>
<tr>
<td colspan="2" align="center"><img src="docs/images/es/win_expert.webp" alt="Modo experto" width="520"><br><sub><b>Modo experto – particiones propias con exFAT, NTFS, HFS+ y ext4</b></sub></td>
</tr>
</table>

## 🛠️ Compilar

| Parte | Cómo |
|---|---|
| Payload e inicio de la app | WSL/Linux con [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk): `make -C usb_format all app PS5_PAYLOAD_SDK=…` (`app` necesita `ps5-native-tool`, ver `usb_format/app/build_title.sh`) |
| Carpeta de la app | `usb_format/dump/build.ps1` (.NET 10) |
| Programas de Windows | `windows/build_exe.bat` (herramientas: `pip install -r windows/requirements-build.txt`) – compila también el ayudante `usbfmt_win.exe` y `mke2fs.exe` |
| Programas de Linux | `windows/build_linux.sh [usb_format.elf]` (Python 3 con tkinter, PyInstaller y Pillow, gcc) – compila también el ayudante `usbfmt_linux`. La CI (`.github/workflows/linux.yml`) compila y prueba todo en Ubuntu, también con dispositivos loop. |
| Pruebas | Linux/WSL: `usb_format/test/*.sh`, interfaz web: `node usb_format/test/web_logic_test.js usb_format/web/index.html` |
| Actualizar tu propia PS5 | `python tools/ps5_deploy.py update --host <IP-PS5>` – carpeta de la app (copiada antes) y formateador; después `… tile` para el icono |
| Traducciones | `usb_format/i18n/*.json` (`tools/i18n_gen.py`, `tools/web_i18n.py`) y `windows/i18n_app.json` (`windows/i18n_check.py`) |

## 📄 Licencias

El Formateador USB se distribuye bajo la [GNU General Public License 3.0](LICENSE). El código de terceros incluido conserva su propia licencia:

- `usb_format/third_party/exfatprogs` – exfatprogs 1.4.3, **GPL-2.0-or-later** (fsck.exfat está integrado en el formateador, por lo que `usb_format.elf` también está sujeto a la GPL)
- `usb_format/tools/bin` – mkntfs (ntfs-3g) y mke2fs (e2fsprogs), GPL, ver `THIRD_PARTY_NOTICES.txt`
- `windows/mke2fs` – mke2fs de e2fsprogs 1.47.4 para ext2/3/4 en el PC, GPL, ver `NOTICE.txt`
- `usb_format/app/sce_module/libc.prx` – GPL-3.0-or-later, ver `NOTICE.txt`
- `usb_format/third_party/zstd` – zstd 1.5.7 (Meta Platforms) para la copia de imagen, **licencia BSD** (o GPL-2.0), ver `LICENSE` allí
- `usb_format/third_party/sqlite3` – SQLite 3.46.0 para la base de datos de partidas de la PS5, **dominio público**
- `usb_format/third_party/cjson` – cJSON 1.7.19 para `chives.json`, **MIT**, ver `cJSON.h` allí
- `usb_format/third_party/libdeflate` – libdeflate 1.26 (solo descompresión y CRC-32) para archivos ZIP de otras herramientas, **MIT**, ver `COPYING` allí
- `usb_format/src/webfull.c` – pantalla completa en el navegador de la PS5: método de búsqueda y patrones según BFpilot 0.5.2 (ItsBlurf), **MIT**, ver `usb_format/third_party/bfpilot/LICENSE`; la idea es de owendswang ([ps5-web-browser-fullscreen](https://github.com/owendswang/ps5-web-browser-fullscreen))
- `usb_format/web/index.html` – código QR construido según Project Nayuki, **MIT**

Uso bajo tu propia responsabilidad – haz antes una copia de seguridad de los datos importantes.

<div align="center"><sub>Desarrollado por <a href="https://github.com/strongt1me">strongt1me</a> · para la comunidad de PS5</sub></div>
