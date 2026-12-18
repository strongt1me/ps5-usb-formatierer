#ifndef SERVER_H
#define SERVER_H

#include <stddef.h>

#ifndef SERVER_PORT
#define SERVER_PORT 8190
#endif
/* Ist SERVER_PORT von einem anderen Programm belegt, nimmt der Formatierer den nächsten freien bis SERVER_PORT_LAST
 * (8190 bis 8199; bis 2.6.77 war es nur 8090). Starter, PC-Programm und tools/ps5_deploy.py suchen ihn auf denselben
 * Ports (über /api/info). */
#define SERVER_PORT_LAST (SERVER_PORT + 9)

extern int server_port;   /* tatsächlich benutzter Port (main.c setzt ihn nach server_listen) */

/* Version aus der Datei VERSION im Projekt (Makefile bzw. test/host_build.sh), über /api/info gemeldet */
#ifndef USBFMT_VERSION
#define USBFMT_VERSION "unbekannt"
#endif

int  server_listen(int port);   /* Socket oder -1, wenn der Port belegt ist */
int  server_socket(int port);   /* nur der Socket (bind, listen), ohne Einstellungen zu laden: zum Wiederöffnen; -1 und errno */
/* Blockiert, bis /api/quit oder server_stop aufgerufen wird. Verwirft die PS5 den Socket (Ruhemodus, Netzwerkwechsel), holt
 * reopen einen neuen; liefert es -1, endet der Server, und server_serve gibt 1 zurück (sonst 0) */
int  server_serve(int sock, int (*reopen)(void));
int  server_job_running(void);  /* ein Auftrag oder ein Spielstand-Download läuft */
void server_stop(void);         /* server_serve bald verlassen; auch aus einem Signal-Handler */
/* nach server_serve: Benachrichtigung "beendet" mit Herkunft des Stopp-Befehls (Weboberfläche, PC-Programm ...) */
void server_quit_message(char *out, size_t n);
#endif
