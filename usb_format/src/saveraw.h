/* Rohe Sicherung der Spielstände - 1:1 das Verfahren des PS5 Cooling Center (savebackup.c), im selben Ordner und Format,
 * damit beide Programme die Sicherungen des anderen sehen und zurückspielen.
 *
 * Kopiert werden die Spielstände so, wie die Konsole sie hält (verschlüsselte Abbilder, nichts wird entschlüsselt). Sie sind an
 * diese Konsole und ihre Benutzer gebunden: Zurückspielen nur auf derselben Konsole (Modell + letzte vier Zeichen der Seriennummer).
 *
 *   <Laufwerk>/PS5-Sicherung/Spielstaende/<UTC-Zeit>[_<Zusatz>]/
 *       manifest.json        jede Datei mit Größe und SHA-256
 *       pruefsummen.sha256   dasselbe im Format von sha256sum
 *       home/<uid>/…         die Dateien unter denselben Namen wie auf der Konsole
 *       system/<uid>/…       die Spielstand-Datenbanken (nur aufgehoben, nie zurückgeschrieben)
 *
 * Angelegt unter der Marke ".ps5cc-unfertig" im Ordner, die erst geht, wenn alles geschrieben, zurückgelesen und geprüft ist.
 * <Laufwerk> ist /data für die interne Platte, sonst der Einhängepunkt des Laufwerks. */
#ifndef SAVERAW_H
#define SAVERAW_H

#include <stddef.h>
#include <stdint.h>

#include "cJSON.h"

#define SAVERAW_DIR "PS5-Sicherung/Spielstaende"

/* ein Titel eines Benutzers; area 0: PS4 (savedata), 1: PS5 (savedata_prospero) */
typedef struct { char uid[9]; char id[10]; int area; } saveraw_sel_t;

/* Ein Lauf: der Aufrufer setzt stop/progress/nocancel/ctx, der Lauf füllt den Rest */
typedef struct saveraw_run {
    int  (*stop)(void *ctx);                                                        /* != 0: abbrechen */
    void (*progress)(void *ctx, const char *phase, uint64_t done, uint64_t total);  /* phase: deutscher Text (für T()) */
    void (*nocancel)(void *ctx);   /* ab hier nimmt der Lauf keinen Abbruch mehr an (Ersetzen auf der Konsole) */
    void *ctx;
    /* Ergebnis */
    char     path[400];    /* die angelegte bzw. geprüfte Sicherung */
    char     undo[400];    /* die Sicherung des Stands davor (Zurückspielen) */
    char     note[700];    /* Hinweis trotz Erfolg */
    unsigned files, ok_files, bad_files;
    uint64_t bytes;
    /* intern */
    int         no_cancel;
    const char *phase;
    uint64_t    work_total, work_done;
} saveraw_run_t;

/* Kennungen prüfen: Benutzer (8 Hex-Ziffern klein), Titel (4 Großbuchstaben + 5 Ziffern) */
int saveraw_uid_ok(const char *s);
int saveraw_tid_ok(const char *s);

/* "<Modell> ••••<letzte 4 der Seriennummer>" - wie das Cooling Center */
void saveraw_console_id(char *out, size_t n);

/* Bereich eines Titels für den Benutzer (0 PS4, 1 PS5) oder -1 */
int saveraw_title_area(const char *uid, const char *id);
/* Gibt es den Benutzer auf der Konsole? */
int saveraw_user_exists(const char *uid);

/* Sicherung der Titel sel (mit den Spielstand-Datenbanken der Benutzer users) unter base/PS5-Sicherung/Spielstaende.
 * 0 (r->path = Ordner), ECANCELED, sonst ein errno; Grund in err */
int saveraw_backup(saveraw_run_t *r, const char *base, const saveraw_sel_t *sel, unsigned nsel, char (*users)[9],
                   unsigned nusers, char *err, size_t errsz);
/* Stand eines Titels vor dem Einspielen einer ZIP-Datei: eigene Sicherung "<Zeit>_vor-Einspielen_<Titel>", Art undo, samt der
 * Spielstand-Datenbank des Benutzers (das Einspielen schreibt eine Zeile hinein) - wie das Cooling Center. 0 (r->undo = Ordner),
 * 1 = der Titel hat auf der Konsole keinen Stand (nichts gesichert), ECANCELED, sonst Fehler mit Grund in err */
int saveraw_undo_import(saveraw_run_t *r, const char *base, const char *uid, const char *id, int area, char *err, size_t errsz);
/* jede Datei einer Sicherung lesen und mit ihrer Prüfsumme vergleichen */
int saveraw_verify(saveraw_run_t *r, const char *dir, char *err, size_t errsz);
/* einen Titel eines Benutzers aus der Sicherung dir zurückspielen; base: Laufwerk der Sicherung (dort kommt die Sicherung des
 * Stands davor hin). Vorher saveraw_restore_check. */
int saveraw_restore(saveraw_run_t *r, const char *dir, const char *base, const char *uid, const char *id, char *err, size_t errsz);

/* Ordner einer fertigen Sicherung auf einem der Laufwerke bases (Name für Name verglichen, nie zerlegt): 0, *loc = Index; sonst -1 */
int saveraw_resolve(const char *path, const char *const *bases, int nbases, char *dir, size_t dirsz, int *loc);
/* Darf der Titel aus der Sicherung zurückgespielt werden (fertig, von dieser Konsole, Benutzer da, Titel enthalten)?
 * 0, sonst ein HTTP-Status mit Grund in err */
int saveraw_restore_check(const char *dir, const char *uid, const char *id, char *err, size_t errsz);

/* Die Spielstände von ProsperoEden (gewöhnliche Dateien unter /data/prosperoeden) gelten als ein Titel eines erfundenen
 * Benutzers, wie im PS5 Cooling Center: sichern und zurückspielen ja, "Als ZIP" nicht. Name des Benutzers und Kennzeichen
 * sind "ProsperoEden" (bis 2.6.77: Benutzer "ProsperoEden (Switch-Emulator)", Kennzeichen "Switch" - so gelesen wie neu) */
#define SAVERAW_PE_UID  "00000000"
#define SAVERAW_PE_ID   "PPSA99008"
#define SAVERAW_PE_NAME "ProsperoEden"
#define SAVERAW_PE_KEY  "prosperoeden"   /* Schlüssel in der Liste der Spielstände */
/* 1 und Größe, Dateizahl, neueste Änderung, wenn es den Ordner mit den Spielständen gibt; sonst 0 */
int saveraw_pe_measure(uint64_t *bytes, unsigned *files, long long *mtime);

/* alle Titel aller Benutzer (ohne Apps); liefert ihre Zahl, die ersten max stehen in out */
unsigned saveraw_titles_all(saveraw_sel_t *out, unsigned max);

/* die neuesten fertigen Sicherungen (höchstens 40) auf den Laufwerken bases, neueste zuerst; je Eintrag "loc" = Index in bases.
 * *unfinished = Zahl der Ordner, die noch die Marke tragen (ein Strom-Aus mitten im Sichern) */
cJSON *saveraw_list(const char *const *bases, int nbases, unsigned *unfinished);

#endif
