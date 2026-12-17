/* Nur für die PS5-Dateien (platform_ps5.c, webfull_ps5.c) */
#ifndef PLATFORM_PS5_H
#define PLATFORM_PS5_H

/* Die kernel_*-Funktionen des SDK teilen sich eine Verbindung in den Kernel und vertragen keine zwei Aufrufer zugleich:
 * jeder Zugriff unter dieser Sperre. Darunter nichts aufrufen, was warten könnte. */
void plat_kernel_lock(void);
void plat_kernel_unlock(void);

/* Sperre für Wechsel der Kennung; die gilt für den ganzen Prozess (Spielstand-Dienst, Menü der Konsole). 1 = bekommen */
int  plat_identity_trylock(void);
void plat_identity_unlock(void);

/* Link an das Menü der Konsole (sceShellUIUtilLaunchByUri), im Namen des aktiven Benutzers. 0 = angenommen */
int  plat_open_link(const char *uri);

#endif
