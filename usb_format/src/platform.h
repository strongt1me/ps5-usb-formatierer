#ifndef PLATFORM_H
#define PLATFORM_H

#include <stddef.h>
#include <stdint.h>

#include "library.h"
#include "mkfs.h"

#define MAX_DEVS   16
#define MAX_MOUNTS 4

typedef struct {
    char     path[96];
    char     fstype[16];
} mountinfo_t;

typedef struct {
    char        name[16];   /* z.B. "da0" */
    char        model[96];  /* Hersteller + Modell laut Laufwerk, z.B. "SanDisk Ultra" (kann leer sein) */
    char        path[256];  /* Geraete- bzw. Image-Pfad */
    uint64_t    size;       /* Bytes */
    uint32_t    ss;         /* Sektorgroesse */
    char        format[16]; /* aktuelles Dateisystem laut fs_probe, z.B. "exFAT", "leer", "unbekannt" */
    char        label[48];  /* Bezeichnung des Dateisystems (kann leer sein) */
    char        scheme[4];  /* Partitionstabelle: "MBR", "GPT" oder "" */
    char        ident[64];  /* Seriennummer laut GEOM <ident> (kann leer sein) - erkennt den Stick wieder */
    uint64_t    part_end;   /* Ende der ersten Partition in Bytes, 0 = keine */
    int         nmounts;
    mountinfo_t mounts[MAX_MOUNTS];
    int         locked;     /* ausserhalb von /mnt/usb* eingehaengt -> wird nicht angefasst */
} usbdev_t;

int  plat_scan(usbdev_t *out, int max);
/* Kennung des Laufwerksstands: ändert sich, sobald ein Laufwerk dazukommt, weggeht oder ein- bzw. ausgehängt wird. Fasst die
 * Laufwerke selbst nicht an - die Weboberfläche fragt sie alle paar Sekunden mit dem Status ab. */
uint32_t plat_drives_sig(void);
int  plat_open_rw(const usbdev_t *d, char *err, size_t errlen);   /* fd oder -1 */
int  plat_open_ro(const usbdev_t *d, char *err, size_t errlen);   /* nur lesen, auch eingebunden; fd oder -1 */

/* Weitere Spiele-Orte für die Bibliothek (wie ShadowMountPlus), NULL am Ende; Paare "Pfad", "usb"|"dir" */
const char *const *plat_library_roots(void);

/* Titel-IDs zu Abbild-Pfaden von ShadowMountPlus: über die API, nur wenn die nicht antwortet (ShadowMountPlus vor
 * 1.7) aus debug.log; *h mit free() freigeben */
void plat_library_hints(lib_hint_t **h, int *n);

/* POST an die API von ShadowMountPlus (PS5: 127.0.0.1:10101; Host-Tests: USBFMT_SMP_PORT). Antwortkörper (free())
 * und HTTP-Status, oder NULL, wenn ShadowMountPlus nicht erreichbar ist. */
char *plat_smp_post(const char *path, const char *body, int *http, size_t *len);
/* dasselbe als GET (Spielbilder; der Körper sind Bytes) */
char *plat_smp_get(const char *path, int *http, size_t *len);

/* Rückstand des Kernel-Logs für den Diagnose-Bericht (PS5: klogsrv auf 127.0.0.1:3232, höchstens ~1 s und n-1 Bytes;
 * Host-Tests: Datei USBFMT_KLOG). Länge, 0 = nicht erreichbar. out ist nullterminiert. */
size_t plat_kernel_log(char *out, size_t n);
/* geladene Kernel-Erweiterungen für den Diagnose-Bericht, z. B. "kstuff, etaHEN" (leer: keine erkannt) */
void plat_kernel_ext(char *out, size_t n);

/* Für Sticks, die die PS5 eingebunden hat: meldet den Stick per Software neu an (USB_DEVICEENUMERATE) - geht das
 * nicht, wartet sie, bis der Benutzer ihn abzieht und wieder einsteckt. Die PS5 gibt ihn dabei selbst frei; beim
 * Wiederauftauchen wird er exklusiv geöffnet, bevor die PS5 ihn erneut einbinden kann.
 * Liefert den fd (Lesen/Schreiben, exklusiv) und in out die Daten nach dem Einstecken (der Name kann sich
 * ändern), sonst -1 und Fehlertext. *cancel wird regelmäßig geprüft. */
int  plat_wait_replug(const usbdev_t *d, usbdev_t *out, progress_fn progress, volatile int *cancel,
                      char *err, size_t errlen);
void plat_notify(const char *msg);
void plat_local_ip(char *buf, size_t len);
void plat_throttle(void);   /* nur fuer Tests auf dem Host: kuenstlich verlangsamen */

/* NTFS/ext4: schreibt das Dateisystem mit mkntfs bzw. mke2fs in die gerade angelegte erste Partition
 * (start/count in Sektoren; gpt: GPT statt MBR, die Partition heißt dann daNp1 statt daNs1).
 * 0 = ok und summary gefüllt, sonst Fehlertext in err. */
int  plat_external_mkfs(const usbdev_t *d, int fs, const char *label, uint32_t cluster, uint64_t start,
                        uint64_t count, int gpt, progress_fn progress, char *summary, size_t sumlen,
                        char *err, size_t errlen);

/* Ordner für Einstellungen und Merker (PS5: /data/usb_format) */
const char *plat_data_dir(void);

/* Ordner mit den Sandboxen laufender Titel (PS5: /mnt/sandbox, je Titel "PPSA12345_000"); NULL = keiner */
const char *plat_sandbox_dir(void);

/* Öffnet den PS5-Browser mit url. 0 = ok, sonst Fehlertext in err. */
int  plat_open_browser(const char *url, char *err, size_t errlen);

/* Schließt den PS5-Browser (langes ○ in der Weboberfläche): Die Shell holt den Startbildschirm nach vorn wie die PS-Taste.
 * Läuft kurz verzögert im Hintergrund, damit die Antwort den Browser noch erreicht. 0 = auf dem Weg, sonst Fehlertext in err. */
int  plat_close_browser(char *err, size_t errlen);

/* Ordner mit den Benutzern und ihren Spielständen (PS5: /user/home); NULL = keiner (Host ohne USBFMT_SAVES) */
const char *plat_saves_dir(void);

/* Systemordner der PS5 mit den Spielstand-Datenbanken (PS5: /system_data; Host: USBFMT_SYSDATA, NULL ohne) */
const char *plat_sys_data_dir(void);

/* Ordner von ProsperoEden (PS5: /data/prosperoeden; Host: USBFMT_PROSPEROEDEN, NULL ohne) */
const char *plat_prosperoeden_dir(void);

/* Konto-ID (ACCOUNT_ID) des Benutzers mit diesem Anzeigenamen aus der Registry der PS5 (Host: USBFMT_ACCOUNTS
 * "Name=hex;Name2=hex"). 0 = gefunden */
int  plat_account_id(const char *username, uint64_t *id);

/* Kennung eines Sony-Dienstes für den ganzen Prozess annehmen (Spielstände: authid 0x4800000000000010, uid 0, alle Rechte)
 * und eine Sperre halten, bis plat_save_service_leave alles zurückgibt. 0 = ok, sonst -1 (dann nichts gehalten).
 * Host: nur die Sperre. */
int  plat_save_service_enter(uint64_t authid);
void plat_save_service_leave(void);
/* Vor dem Programmende: höchstens wait_ms warten, bis niemand mehr eine fremde Kennung trägt, und die Sperre dann behalten - ab da
 * nimmt auch keiner mehr eine an. 1 = der Prozess endet mit seiner eigenen, 0 = sie wurde nicht frei */
int  plat_identity_hold(int wait_ms);

/* Symbol einer Sony-Bibliothek zur Laufzeit suchen (PS5); Host: NULL */
void *plat_dynsym(const char *module, const char *symbol);

/* Systemsprache der PS5 als LANG_* (i18n.h); -1, wenn unbekannt oder keine der fünf Sprachen (Host: USBFMT_SYSLANG,
 * ohne sie Deutsch) */
int  plat_system_lang(void);

/* Startzeit des Systems (Unix-Sekunden, kern.boottime); 0 = unbekannt (Host: USBFMT_BOOTTIME). Unterscheidet beim
 * nächsten Start "PS5 neu gestartet" von "Formatierer abgestürzt". */
long long plat_boot_time(void);

/* Firmware der PS5 als "9.00"; leer, wenn unbekannt (Host: USBFMT_FW) */
void plat_fw_version(char *out, size_t n);

/* Liegt path auf einem FAT32-Datenträger (einzelne Dateien höchstens 4 GB)? (Host: USBFMT_TARGET_FAT32 gesetzt) */
int  plat_path_fat32(const char *path);

/* Modell der Konsole (sceKernelGetHwModelName, sonst "PlayStation 5") und die letzten vier Zeichen der Seriennummer als
 * "••••XXXX" (leer, wenn unbekannt) - genau wie das PS5 Cooling Center, dessen Sicherungen sich daran der Konsole zuordnen
 * (Host: USBFMT_MODEL, USBFMT_SERIAL) */
void plat_console_info(char *model, size_t mn, char *masked, size_t sn);

/* Ist das Laufwerk eines Pfads unter /mnt/usbN bzw. /mnt/extN noch eingehängt? 1 für alle anderen Pfade. Ein abgezogener Stick
 * lässt seinen Einhängepunkt als leeren Ordner der Systempartition zurück (Host: immer 1) */
int  plat_path_drive_present(const char *path);

#endif
