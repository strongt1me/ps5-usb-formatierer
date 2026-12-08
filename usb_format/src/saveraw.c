/*
 * Rohe Sicherung der Spielstände (saveraw.h) - übernommen aus dem PS5 Cooling Center (savebackup.c, 04.10.2026 ff.), im selben
 * Ordner und Format, damit beide Programme die Sicherungen des anderen sehen, prüfen und zurückspielen.
 *
 * ── Wo ein Spielstand liegt (ein Benutzer = ein Ordner aus 8 Hex-Ziffern unter /user/home):
 *
 *   <Benutzer>/savedata/<CUSA…>/                      PS4-Titel: sdimg_<Name> + <Name>.bin
 *   <Benutzer>/savedata_prospero/<PPSA…>/             PS5-Titel: sdimg_<Name> und sdimg_sce_bu_… (die eigenen Kopien der Konsole)
 *   <Benutzer>/savedata_meta/user/<CUSA…>/            was die Spielstand-Liste der Konsole zeigt: Bilder …
 *   <Benutzer>/savedata_prospero_meta/user/<PPSA…>/   … und die .sfo-Dateien
 *   /system_data/savedata/<Benutzer>/db/user/savedata.db, game_setting.dat    die Spielstand-Datenbank der Konsole
 *
 * Ein Spielstand ist der Daten- plus der Meta-Ordner seines Titels. Die Datenbanken kommen als Aufzeichnung mit und werden nie
 * zurückgeschrieben: Sie beschreiben alle Titel auf einmal, eine alte würde alle zurückdrehen.
 *
 * ── Zurückspielen eines Titels, in dieser Reihenfolge:
 *   1. kein Spiel darf laufen, auch kein pausiertes (der Aufrufer prüft beim Start, hier noch einmal vor dem Ersetzen);
 *   2. die Sicherung muss fertig sein und jede Datei des Titels noch zu ihrer SHA-256 passen;
 *   3. der Benutzer muss auf dieser Konsole sein, die Sicherung von dieser Konsole stammen (Modell und Ende der Seriennummer);
 *   4. der JETZIGE Stand des Titels wird zuerst gesichert, als eigene Sicherung (Art "undo", gelistet wie jede andere);
 *   5. JEDE neue Datei kommt zuerst als "<Name>.ps5cc-neu" neben die alte, wird zurückgelesen und mit der SHA-256 der Sicherung
 *      verglichen und bekommt Rechte und Besitzer der alten. Bis hier ändert ein Fehler, ein Abbruch oder ein Strom-Aus nichts;
 *   6. nach einem letzten Blick auf laufende Spiele ersetzen die neuen Dateien die alten per rename, eine nach der anderen. Ab dem
 *      ersten rename wird kein Abbruch mehr angenommen. Dateien des Titels, die die Sicherung nicht hat, gehen (nur mit Sicherung
 *      davor); zuletzt wird alles auf der Konsole noch einmal mit der Sicherung verglichen.
 * Die Datenbank wird nicht angefasst.
 */
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sched.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "cJSON.h"
#include "i18n.h"
#include "libdeflate.h"
#include "platform.h"
#include "savedb.h"
#include "saves.h"
#include "saveraw.h"
#include "sha256.h"

#ifndef PATH_MAX
#define PATH_MAX 1024
#endif

#define SV_MARK         ".ps5cc-unfertig"
#define SV_MANIFEST     "manifest.json"
#define SV_SUMS         "pruefsummen.sha256"
#define SV_NEW_SUFFIX   ".ps5cc-neu"
#define SV_OWN_NEW      ".usbfmt-neu"       /* halb geschriebene Dateien eines Einspielens dieses Programms */
#define SV_BUF          (1u << 20)
#define SV_READ_CHUNK   (4u << 20)
#define SV_RESERVE      (64ull << 20)       /* ein Laufwerk nie ganz füllen */
#define SV_MAX_FILES    5000
#define SV_MAX_DEPTH    6
#define SV_REL_MAX      240
#define SV_MANIFEST_MAX (8u << 20)
#define SV_MAX_BACKUPS  40                  /* so viele (die neuesten) werden gelistet */
#define SV_NAMES_MAX    1024                /* Ordner, die dafür angesehen werden */

/* ProsperoEden (Titel PPSA99008, dazu PPSA99016: dasselbe Programm unter anderem Titel) hält seine Spielstände
 * als gewöhnliche Dateien, ein Ordner je Profil und Spiel, an einem Ort auf der internen Platte - für keinen Benutzer der Konsole.
 * Wie im Cooling Center (07.12.2026, gelernt aus Garlic SaveMgr 2.0) ist dieser Ort ein dritter Bereich eines erfundenen Benutzers
 * SV_PE_UID mit einem Titel SV_PE_ID: Sichern, Prüfen und Zurückspielen samt Stand davor gehen denselben Weg wie bei den Spielständen
 * der Konsole. Namen in einer Sicherung: home/00000000/prosperoeden/PPSA99008/<Profil>/<Spiel>/<Datei>. */
#define SV_PE_UID    SAVERAW_PE_UID
#define SV_PE_ID     SAVERAW_PE_ID
#define SV_PE_MIRROR "PPSA99016"
#define SV_PE_AREA   2
#define SV_PE_NAME   SAVERAW_PE_NAME
#define SV_PE_SAVES  "/user/nand/user/save/0000000000000000"   /* unter dem Ordner des Emulators */

/* die Arten von Spielständen: die zwei der Konsole und die des Emulators */
#define SV_AREAS 3
typedef struct { const char *data, *meta, *plat; } area_t;
static const area_t k_area[SV_AREAS] = {
    {"savedata", "savedata_meta/user", "PS4"},
    {"savedata_prospero", "savedata_prospero_meta/user", "PS5"},
    {"prosperoeden", "prosperoeden-meta", "ProsperoEden"},
};

typedef struct { char rel[SV_REL_MAX]; uint64_t size; uint8_t sha[32]; uint32_t crc; } frec_t;
typedef struct { frec_t *v; size_t n, cap; uint64_t bytes; int err; unsigned skipped; long long newest; } flist_t;

/* ── Orte ── */

static const char *save_home(void) {
    const char *h = plat_saves_dir();
    return h && h[0] ? h : "/nonexistent-saves";
}

/* /system_data/savedata (die Datenbank der PS4-Titel und game_setting.dat) */
static void save_sys(char *out, size_t n) {
    const char *s = plat_sys_data_dir();
    snprintf(out, n, "%s/savedata", s && s[0] ? s : "/nonexistent-sys");
}

/* ── Hilfen ── */

/* snprintf für Pfade: -1, wenn das Ergebnis nicht passte (abgeschnitten) */
static int pfmt(char *out, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
static int pfmt(char *out, size_t n, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int r = vsnprintf(out, n, fmt, ap);
    va_end(ap);
    return r < 0 || (size_t)r >= n ? -1 : 0;
}

int saveraw_uid_ok(const char *s) {
    if (!s || strlen(s) != 8) return 0;
    for (int i = 0; i < 8; i++)
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) return 0;
    return 1;
}

/* Titel: vier Großbuchstaben und fünf Ziffern, PPSA01650 oder CUSA00775 */
int saveraw_tid_ok(const char *s) {
    if (!s || strlen(s) != 9) return 0;
    for (int i = 0; i < 4; i++)
        if (s[i] < 'A' || s[i] > 'Z') return 0;
    for (int i = 4; i < 9; i++)
        if (s[i] < '0' || s[i] > '9') return 0;
    return 1;
}

static const char *err_text(int e) {
    switch (e) {
    case ENOSPC: return T("Das Ziel ist voll.");
    case EROFS: return T("Das Ziel lässt sich nicht beschreiben.");
    case EIO: return T("Lese- oder Schreibfehler (Laufwerk defekt oder Stecker locker?).");
    case ENXIO:
    case ENODEV: return T("Das Laufwerk ist nicht mehr da (abgezogen oder ausgeworfen).");
    case EACCES:
    case EPERM: return T("Keine Berechtigung.");
    case EEXIST: return T("Dort liegt schon etwas mit diesem Namen.");
    case ENOENT: return T("Eine Datei oder ein Ordner ist verschwunden.");
    case ENAMETOOLONG: return T("Ein Dateipfad ist zu lang.");
    case E2BIG: return T("Zu viele Dateien.");
    case ECANCELED: return T("Abgebrochen.");
    case ENOMEM: return T("Kein Speicher.");
    default: return strerror(e);
    }
}

static int cancelled(saveraw_run_t *r) {
    return !r->no_cancel && r->stop && r->stop(r->ctx);
}

static void job_phase(saveraw_run_t *r, const char *phase, uint64_t total) {
    r->phase = phase;
    r->work_total = total;
    r->work_done = 0;
    if (r->progress) r->progress(r->ctx, phase, 0, total);
}

static void job_work(saveraw_run_t *r, uint64_t n) {
    r->work_done += n;
    if (r->progress) r->progress(r->ctx, r->phase ? r->phase : "", r->work_done, r->work_total);
}

static void set_nocancel(saveraw_run_t *r) {
    r->no_cancel = 1;
    if (r->nocancel) r->nocancel(r->ctx);
}

/* Läuft ein Spiel? Dann wird nichts an den Spielständen gemacht: es könnte seinen Spielstand offen halten */
static int game_running(char *id, size_t n) {
    return saves_game_running(id, n);
}

static void hex_of(const uint8_t sha[32], char out[65]) { sha256_hex(sha, out); }

static int hex_eq(const char *a, const char *b) {
    if (!a || !b || strlen(a) != 64 || strlen(b) != 64) return 0;
    for (int i = 0; i < 64; i++)
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return 0;
    return 1;
}

static void drop_cache(int fd) {
#ifdef POSIX_FADV_DONTNEED
    if (fd >= 0) (void)posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED);
#else
    (void)fd;
#endif
}

/* Datei lesen: CRC-32 und SHA-256 (je nach Wunsch), mit Fortschritt; 0 oder -1 (Grund in err, errno gesetzt) */
static int digest_fd(saveraw_run_t *r, int fd, uint64_t size, uint32_t *crc, uint8_t sha[32], int progress, char *err, size_t errsz) {
    size_t bufsz = size < SV_READ_CHUNK ? (size ? (size_t)size : 1) : SV_READ_CHUNK;
    uint8_t *buf = malloc(bufsz);
    if (!buf) { snprintf(err, errsz, "%s", T("Kein Speicher.")); errno = ENOMEM; return -1; }
    sha256_t s;
    sha256_init(&s);
    uint32_t c = 0;
    uint64_t pos = 0;
    int rc = 0;
    while (pos < size) {
        if (cancelled(r)) { snprintf(err, errsz, "%s", T("Abgebrochen.")); errno = ECANCELED; rc = -1; break; }
        size_t want = size - pos < bufsz ? (size_t)(size - pos) : bufsz;
        ssize_t got = pread(fd, buf, want, (off_t)pos);
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) {
            if (got < 0) { const int e = errno; snprintf(err, errsz, T("Lesefehler beim Prüfen: %s"), err_text(e)); errno = e; }
            else { snprintf(err, errsz, "%s", T("Die Datei ist beim Prüfen kürzer als geschrieben.")); errno = EIO; }
            rc = -1;
            break;
        }
        if (crc) c = libdeflate_crc32(c, buf, (size_t)got);
        if (sha) sha256_update(&s, buf, (size_t)got);
        pos += (uint64_t)got;
        if (progress) job_work(r, (uint64_t)got);
        sched_yield();
    }
    free(buf);
    if (rc) return -1;
    if (crc) *crc = c;
    if (sha) sha256_final(&s, sha);
    return 0;
}

/* Ordner, die es gibt, bleiben wie sie sind; neue bekommen mode */
static int mkdir_p(const char *path, mode_t mode) {
    char tmp[PATH_MAX];
    if (snprintf(tmp, sizeof(tmp), "%s", path) >= (int)sizeof(tmp)) return ENAMETOOLONG;
    for (char *p = tmp + 1; *p; p++) {
        if (*p != '/') continue;
        *p = 0;
        if (mkdir(tmp, mode) != 0 && errno != EEXIST) return errno ? errno : EIO;
        *p = '/';
    }
    if (mkdir(tmp, mode) != 0 && errno != EEXIST) return errno ? errno : EIO;
    return 0;
}

/* einen Ordner entfernen, den dieser Lauf angelegt hat - zuerst die Tiefe, Verknüpfungen werden gelöscht, nie betreten */
static void rm_tree(char *path, size_t len, int depth) {
    if (depth > SV_MAX_DEPTH + 4) return;
    for (int pass = 0; pass < 4; pass++) {
        DIR *d = opendir(path);
        if (!d) break;
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            size_t n = strlen(e->d_name);
            if (len + 1 + n >= PATH_MAX) continue;
            path[len] = '/';
            memcpy(path + len + 1, e->d_name, n + 1);
            struct stat st;
            if (lstat(path, &st) == 0) {
                if (S_ISDIR(st.st_mode)) rm_tree(path, len + 1 + n, depth + 1);
                else unlink(path);
            }
            path[len] = 0;
        }
        closedir(d);
        if (rmdir(path) == 0) return;
    }
}

static void remove_own(const char *dir) {
    char path[PATH_MAX];
    if (snprintf(path, sizeof(path), "%s", dir) >= (int)sizeof(path)) return;
    rm_tree(path, strlen(path), 0);
}

static int is_pe(const char *uid) { return uid && !strcmp(uid, SV_PE_UID); }

/* der Ordner des Emulators (seine Spielstände muss es noch nicht geben); "" = keiner */
static const char *pe_base(void) {
    const char *b = plat_prosperoeden_dir();
    return b && b[0] ? b : "";
}

static int pe_present(void) {
    struct stat st;
    return pe_base()[0] && stat(pe_base(), &st) == 0 && S_ISDIR(st.st_mode);
}

/* die Ordner eines Titels auf der Konsole: Daten, dann Meta. Der Bereich des Emulators hat keinen Meta-Ordner (ein Name, den es nie
 * gibt) und gehört nur seinem erfundenen Benutzer und Titel */
static void title_dirs(const char *uid, int area, const char *id, char *data, size_t dl, char *meta, size_t ml) {
    if (area == SV_PE_AREA) {
        const int ok = is_pe(uid) && !strcmp(id, SV_PE_ID) && pe_base()[0];
        if (!ok || pfmt(data, dl, "%s%s", pe_base(), SV_PE_SAVES)) snprintf(data, dl, "%s/.ps5cc-keiner", save_home());
        snprintf(meta, ml, "%s/.ps5cc-keiner", save_home());
        return;
    }
    snprintf(data, dl, "%s/%s/%s/%s", save_home(), uid, k_area[area].data, id);
    snprintf(meta, ml, "%s/%s/%s/%s", save_home(), uid, k_area[area].meta, id);
}

/* gültiges UTF-8 übernehmen (ungültige Bytes fallen weg), nie ein Zeichen halb */
static void copy_utf8(char *out, size_t n, const char *in) {
    size_t o = 0;
    const unsigned char *p = (const unsigned char *)in;
    while (*p && o + 1 < n) {
        size_t l = *p < 0x80 ? 1 : (*p & 0xE0) == 0xC0 ? 2 : (*p & 0xF0) == 0xE0 ? 3 : (*p & 0xF8) == 0xF0 ? 4 : 0;
        int ok = l > 0 && !(l == 2 && *p < 0xC2);
        for (size_t k = 1; ok && k < l; k++) ok = (p[k] & 0xC0) == 0x80;
        if (!ok) { p++; continue; }
        if (o + l >= n) break;
        memcpy(out + o, p, l);
        o += l;
        p += l;
    }
    out[o] = 0;
}

/* Anzeigename eines Benutzers (username.dat: höchstens 39 Byte, Steuerzeichen werden Leerzeichen), sonst die uid */
static void user_name(const char *uid, char *out, size_t n) {
    if (is_pe(uid)) { snprintf(out, n, "%s", SV_PE_NAME); return; }
    char p[PATH_MAX];
    snprintf(p, sizeof(p), "%s/%s/username.dat", save_home(), uid);
    out[0] = 0;
    FILE *f = fopen(p, "rb");
    if (f) {
        char raw[40] = {0};
        size_t got = fread(raw, 1, sizeof(raw) - 1, f);
        fclose(f);
        raw[got] = 0;
        copy_utf8(out, n, raw);
        for (char *c = out; *c; c++)
            if ((unsigned char)*c < 0x20 || *c == 0x7f) *c = ' ';
    }
    if (!out[0]) snprintf(out, n, "%s", uid);
}

void saveraw_console_id(char *out, size_t n) {
    char model[256] = "", masked[48] = "";
    plat_console_info(model, sizeof(model), masked, sizeof(masked));
    snprintf(out, n, "%s %s", model, masked);
}

int saveraw_user_exists(const char *uid) {
    if (is_pe(uid)) return pe_present();
    if (!saveraw_uid_ok(uid)) return 0;
    char p[PATH_MAX];
    struct stat st;
    snprintf(p, sizeof(p), "%s/%s", save_home(), uid);
    return stat(p, &st) == 0 && S_ISDIR(st.st_mode);
}

int saveraw_title_area(const char *uid, const char *id) {
    if (!saveraw_uid_ok(uid) || !saveraw_tid_ok(id)) return -1;
    if (is_pe(uid)) return !strcmp(id, SV_PE_ID) && pe_present() ? SV_PE_AREA : -1;
    for (int a = 0; a < 2; a++) {
        char data[PATH_MAX], meta[PATH_MAX];
        struct stat st;
        title_dirs(uid, a, id, data, sizeof(data), meta, sizeof(meta));
        if (stat(data, &st) == 0 && S_ISDIR(st.st_mode)) return a;
    }
    return -1;
}

/* ── Dateilisten ── */

static int flist_add(flist_t *l, const char *rel, uint64_t size) {
    if (l->n >= SV_MAX_FILES) return E2BIG;
    if (strlen(rel) >= SV_REL_MAX) return ENAMETOOLONG;
    if (l->n == l->cap) {
        size_t cap = l->cap ? l->cap * 2 : 128;
        frec_t *v = realloc(l->v, cap * sizeof(*v));
        if (!v) return ENOMEM;
        l->v = v;
        l->cap = cap;
    }
    frec_t *f = &l->v[l->n++];
    memset(f, 0, sizeof(*f));
    snprintf(f->rel, sizeof(f->rel), "%s", rel);
    f->size = size;
    l->bytes += size;
    return 0;
}

static int has_suffix(const char *name, size_t n, const char *suf) {
    const size_t sl = strlen(suf);
    return n > sl && !strcmp(name + n - sl, suf);
}

/* abs durchgehen (an Ort und Stelle verlängert), reguläre Dateien unter den Namen von rel aufnehmen. Verknüpfungen und
 * besondere Dateien gehören nicht zu einem Spielstand */
static void walk_dir(flist_t *l, char *abs, size_t alen, char *rel, size_t rlen, int depth) {
    if (l->err) return;
    if (depth > SV_MAX_DEPTH) { l->err = ELOOP; return; }
    DIR *d = opendir(abs);
    if (!d) { l->err = errno ? errno : EIO; return; }
    int rd_errno = 0;
    while (!l->err) {
        /* readdir() liefert NULL am Ende und bei einem Fehler; nur errno unterscheidet: eine abgebrochene Liste darf nicht als
         * Ordner gelten, der dort endet - der Sicherung fehlte der Rest, und sie bestünde trotzdem jede Prüfung */
        errno = 0;
        struct dirent *e = readdir(d);
        if (!e) { rd_errno = errno; break; }
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        size_t n = strlen(e->d_name);
        if (has_suffix(e->d_name, n, SV_NEW_SUFFIX) || has_suffix(e->d_name, n, SV_OWN_NEW)) continue;   /* halb geschriebene eines abgebrochenen Laufs */
        if (alen + 1 + n >= PATH_MAX || rlen + 1 + n >= SV_REL_MAX) { l->err = ENAMETOOLONG; break; }
        abs[alen] = '/';
        memcpy(abs + alen + 1, e->d_name, n + 1);
        rel[rlen] = '/';
        memcpy(rel + rlen + 1, e->d_name, n + 1);
        struct stat st;
        if (lstat(abs, &st) != 0) l->err = errno ? errno : EIO;
        else if (S_ISDIR(st.st_mode)) walk_dir(l, abs, alen + 1 + n, rel, rlen + 1 + n, depth + 1);
        else if (S_ISREG(st.st_mode)) {
            int rc = flist_add(l, rel, (uint64_t)st.st_size);
            if (rc) l->err = rc;
            if ((long long)st.st_mtime > l->newest) l->newest = (long long)st.st_mtime;
        }
        else l->skipped++;
        abs[alen] = 0;
        rel[rlen] = 0;
    }
    closedir(d);
    if (!l->err && rd_errno) l->err = rd_errno;
}

/* ein Ordner, den es nicht gibt, bringt nichts: ein Titel kann ohne Meta-Ordner sein */
static void add_tree(flist_t *l, const char *abs_dir, const char *rel_dir) {
    char abs[PATH_MAX], rel[SV_REL_MAX];
    struct stat st;
    if (lstat(abs_dir, &st) != 0 || !S_ISDIR(st.st_mode)) return;
    if (snprintf(abs, sizeof(abs), "%s", abs_dir) >= (int)sizeof(abs) || snprintf(rel, sizeof(rel), "%s", rel_dir) >= (int)sizeof(rel)) {
        l->err = ENAMETOOLONG;
        return;
    }
    walk_dir(l, abs, strlen(abs), rel, strlen(rel), 0);
}

static void add_file(flist_t *l, const char *abs_file, const char *rel) {
    struct stat st;
    if (lstat(abs_file, &st) != 0 || !S_ISREG(st.st_mode)) return;
    int rc = flist_add(l, rel, (uint64_t)st.st_size);
    if (rc) l->err = rc;
}

/* Wo ein Name einer Sicherung auf der Konsole liegt, oder -1, wenn er kein Name ist, den eine Sicherung von Spielständen haben
 * kann. Nichts aus einer manifest.json wird benutzt, bevor es hier durch ist: kein "..", keine leeren Teile, nur die Ordner oben.
 * uid und id sagen, zu welchem Benutzer und Titel er gehört (id leer bei der Datenbank). */
static int rel_check(const char *rel, char uid[9], char id[10], int *area, int *is_meta) {
    char tmp[SV_REL_MAX];
    if (!rel || !rel[0] || strlen(rel) >= sizeof(tmp) || strchr(rel, '\\')) return -1;
    snprintf(tmp, sizeof(tmp), "%s", rel);
    char *part[16];
    int n = 0;
    char *p = tmp;
    for (;;) {
        char *slash = strchr(p, '/');
        if (slash) *slash = 0;
        if (!*p || !strcmp(p, ".") || !strcmp(p, "..") || n >= 16) return -1;
        part[n++] = p;
        if (!slash) break;
        p = slash + 1;
    }
    uid[0] = id[0] = 0;
    if (area) *area = 0;
    if (is_meta) *is_meta = 0;
    if (n >= 5 && !strcmp(part[0], "home") && saveraw_uid_ok(part[1])) {
        int a = -1, meta = 0, idx = 0;
        if (is_pe(part[1])) {   /* der erfundene Benutzer des Emulators hat nur seinen einen Bereich und Titel */
            if (strcmp(part[2], k_area[SV_PE_AREA].data) || strcmp(part[3], SV_PE_ID)) return -1;
            snprintf(uid, 9, "%s", part[1]);
            snprintf(id, 10, "%s", part[3]);
            if (area) *area = SV_PE_AREA;
            return 0;
        }
        if (!strcmp(part[2], "savedata")) { a = 0; idx = 3; }
        else if (!strcmp(part[2], "savedata_prospero")) { a = 1; idx = 3; }
        else if (n >= 6 && !strcmp(part[3], "user") && !strcmp(part[2], "savedata_meta")) { a = 0; meta = 1; idx = 4; }
        else if (n >= 6 && !strcmp(part[3], "user") && !strcmp(part[2], "savedata_prospero_meta")) { a = 1; meta = 1; idx = 4; }
        if (a < 0 || n <= idx + 1 || !saveraw_tid_ok(part[idx])) return -1;   /* eine Datei unter dem Titelordner */
        snprintf(uid, 9, "%s", part[1]);
        snprintf(id, 10, "%s", part[idx]);
        if (area) *area = a;
        if (is_meta) *is_meta = meta;
        return 0;
    }
    if (n == 5 && !strcmp(part[0], "system") && saveraw_uid_ok(part[1]) && !strcmp(part[2], "db") && !strcmp(part[3], "user") &&
        !strcmp(part[4], "savedata.db")) {
        snprintf(uid, 9, "%s", part[1]);
        return 0;
    }
    if (n == 6 && !strcmp(part[0], "system") && saveraw_uid_ok(part[1]) && !strcmp(part[2], "prospero") && !strcmp(part[3], "db") &&
        !strcmp(part[4], "user") && !strcmp(part[5], "savedata.db")) {
        snprintf(uid, 9, "%s", part[1]);
        return 0;
    }
    if (n == 3 && !strcmp(part[0], "system") && saveraw_uid_ok(part[1]) && !strcmp(part[2], "game_setting.dat")) {
        snprintf(uid, 9, "%s", part[1]);
        return 0;
    }
    return -1;
}

/* Größe aus einer manifest.json: eine Zahl, die eine Datei haben kann (nicht negativ, nicht riesig) */
static int json_size(const cJSON *n, uint64_t *out) {
    if (!cJSON_IsNumber(n)) return -1;
    double d = n->valuedouble;
    if (!(d >= 0.0 && d <= 9007199254740992.0)) return -1;
    *out = (uint64_t)d;
    return 0;
}

/* Pfad auf der Konsole zu einem Namen der Sicherung (rel_check bestanden) */
static void console_path(const char *rel, char *out, size_t n) {
    static const char pe_pre[] = "home/" SV_PE_UID "/prosperoeden/" SV_PE_ID "/";
    if (!strncmp(rel, pe_pre, sizeof(pe_pre) - 1)) {
        char root[PATH_MAX];
        title_dirs(SV_PE_UID, SV_PE_AREA, SV_PE_ID, root, sizeof(root), out, n);
        pfmt(out, n, "%s/%s", root, rel + sizeof(pe_pre) - 1);
    } else if (!strncmp(rel, "home/", 5)) snprintf(out, n, "%s/%s", save_home(), rel + 5);
    else {
        char sys[PATH_MAX];
        save_sys(sys, sizeof(sys));
        pfmt(out, n, "%s/%s", sys, rel + 7);   /* system/ */
    }
}

/* ── eine Datei ── */

#ifdef USBFMT_HOST
/* Prüfhilfe (nur Host-Bau): USBFMT_RAW_DAMAGE=<Teil des Namens> verändert eine eben geschriebene Datei vor dem Zurücklesen - ein
 * Laufwerk, das falsch schreibt, gibt es nicht auf Bestellung */
static void test_damage(const char *dst) {
    const char *w = getenv("USBFMT_RAW_DAMAGE");
    if (!w || !w[0] || !strstr(dst, w)) return;
    int fd = open(dst, O_RDWR);
    if (fd < 0) return;
    unsigned char b = 0;
    if (pread(fd, &b, 1, 0) == 1) { b ^= 0xFF; (void)!pwrite(fd, &b, 1, 0); }
    close(fd);
}
#endif

/* src nach dst (neue Datei) kopieren, dst vom Laufwerk zurücklesen und vergleichen: CRC-32 des von src Gelesenen mit der des
 * Geschriebenen. Die SHA-256 des Zurückgelesenen landet in rec->sha. 0 oder ein errno (Grund in err). mode_from: Rechte und
 * Besitzer übernimmt die Kopie von dieser Datei; sonst 0600 wie die Spielstand-Dateien der Konsole. */
static int copy_verified(saveraw_run_t *r, const char *src, const char *dst, frec_t *rec, const char *mode_from, char *err, size_t errsz) {
    err[0] = 0;
    int in = open(src, O_RDONLY);
    if (in < 0) { const int e = errno ? errno : EIO; snprintf(err, errsz, T("Lesen von %s: %s"), rec->rel, err_text(e)); return e; }
    struct stat st;
    const int fst = fstat(in, &st);
    if (fst != 0 || !S_ISREG(st.st_mode)) {
        const int e = fst != 0 ? (errno ? errno : EIO) : EINVAL;
        close(in);
        snprintf(err, errsz, T("Lesen von %s: %s"), rec->rel, err_text(e));
        return e;
    }
    int out = open(dst, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (out < 0) {
        const int e = errno ? errno : EIO;
        close(in);
        snprintf(err, errsz, T("Schreiben von %s: %s"), rec->rel, err_text(e));
        return e;
    }
    uint8_t *buf = malloc(SV_BUF);
    if (!buf) { close(in); close(out); unlink(dst); snprintf(err, errsz, "%s", T("Kein Speicher.")); return ENOMEM; }
    uint32_t crc = 0;
    uint64_t got = 0;
    int rc = 0;
    for (;;) {
        if (cancelled(r)) { rc = ECANCELED; snprintf(err, errsz, "%s", T("Abgebrochen.")); break; }
        ssize_t n = read(in, buf, SV_BUF);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) { rc = errno ? errno : EIO; snprintf(err, errsz, T("Lesen von %s: %s"), rec->rel, err_text(rc)); break; }
        if (n == 0) break;
        crc = libdeflate_crc32(crc, buf, (size_t)n);
        for (ssize_t off = 0; off < n;) {
            ssize_t w = write(out, buf + off, (size_t)(n - off));
            if (w < 0 && errno == EINTR) continue;
            if (w <= 0) { rc = w < 0 && errno ? errno : EIO; break; }
            off += w;
        }
        if (rc) { snprintf(err, errsz, T("Schreiben von %s: %s"), rec->rel, err_text(rc)); break; }
        got += (uint64_t)n;
        job_work(r, (uint64_t)n);
        sched_yield();
    }
    free(buf);
    struct stat st2;
    const int changed = fstat(in, &st2) != 0 || st2.st_size != st.st_size || st2.st_mtime != st.st_mtime;
    close(in);
    if (!rc && (got != (uint64_t)st.st_size || changed)) {
        rc = EIO;
        snprintf(err, errsz, T("%s hat sich während des Kopierens geändert."), rec->rel);
    }
    if (!rc && fsync(out) != 0) { rc = errno ? errno : EIO; snprintf(err, errsz, T("Schreiben von %s: %s"), rec->rel, err_text(rc)); }
    if (close(out) != 0 && !rc) { rc = errno ? errno : EIO; snprintf(err, errsz, T("Schreiben von %s: %s"), rec->rel, err_text(rc)); }
    if (rc) { unlink(dst); return rc; }
#ifdef USBFMT_HOST
    test_damage(dst);
#endif
    if (mode_from) {
        struct stat old;
        if (stat(mode_from, &old) == 0) {
            (void)chmod(dst, old.st_mode & 07777);
            (void)!chown(dst, old.st_uid, old.st_gid);
        }
    }
    /* vom Laufwerk zurücklesen */
    int fd = open(dst, O_RDONLY);
    if (fd < 0) { rc = errno ? errno : EIO; unlink(dst); snprintf(err, errsz, T("Prüfen von %s: %s"), rec->rel, err_text(rc)); return rc; }
    drop_cache(fd);
    uint32_t crc2 = 0;
    char derr[400];
    if (digest_fd(r, fd, got, &crc2, rec->sha, 1, derr, sizeof(derr)) != 0) {
        rc = errno ? errno : EIO;
        snprintf(err, errsz, "%s", derr);
    } else if (crc2 != crc) {
        rc = EIO;
        snprintf(err, errsz, T("Beim Zurücklesen weicht %s von dem ab, was gelesen wurde. Ist das Ziel defekt oder der Stecker locker?"), rec->rel);
    }
    close(fd);
    if (rc) { unlink(dst); return rc; }
    rec->size = got;
    rec->crc = crc;
    return 0;
}

/* ── Prüfsummen-Datei (Format von sha256sum) ── */

typedef struct { int fd, failed, err; char path[PATH_MAX], tmp[PATH_MAX], buf[65536]; size_t len; uint32_t crc; uint64_t total; } sums_t;

static int sums_flush(sums_t *s) {
    const char *p = s->buf;
    size_t left = s->len;
    s->crc = libdeflate_crc32(s->crc, s->buf, s->len);
    s->total += s->len;
    while (left && !s->failed) {
        ssize_t w = write(s->fd, p, left);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) { s->failed = 1; s->err = w < 0 ? errno : EIO; break; }
        p += w;
        left -= (size_t)w;
    }
    s->len = 0;
    return s->failed ? -1 : 0;
}

static int sums_put(sums_t *s, const char *p, size_t n) {
    if (s->failed) return -1;
    if (s->len + n > sizeof(s->buf) && sums_flush(s) != 0) return -1;
    memcpy(s->buf + s->len, p, n);
    s->len += n;
    return 0;
}

static sums_t *sums_open(const char *path, char *err, size_t errsz) {
    sums_t *s = calloc(1, sizeof(*s));
    if (!s) { snprintf(err, errsz, "%s", T("Kein Speicher.")); return NULL; }
    if (snprintf(s->path, sizeof(s->path), "%s", path) >= (int)sizeof(s->path) ||
        snprintf(s->tmp, sizeof(s->tmp), "%s.ps5cc-teil", path) >= (int)sizeof(s->tmp)) {
        snprintf(err, errsz, "%s", T("Ein Dateipfad ist zu lang."));
        free(s);
        return NULL;
    }
    unlink(s->tmp);
    s->fd = open(s->tmp, O_RDWR | O_CREAT | O_EXCL, 0666);   /* auch lesen: das Schließen liest zurück */
    if (s->fd < 0) {
        snprintf(err, errsz, T("Die Prüfsummen-Datei ließ sich nicht anlegen: %s"), err_text(errno));
        free(s);
        return NULL;
    }
    return s;
}

static int sums_add(sums_t *s, const uint8_t sha[32], const char *name) {
    /* die Regel von sha256sum: ein Name mit Backslash oder Zeilenumbruch bekommt sie maskiert und die Zeile vorn einen Backslash */
    const int esc = strchr(name, '\\') || strchr(name, '\n');
    char hex[65];
    sha256_hex(sha, hex);
    if (esc && sums_put(s, "\\", 1) != 0) return -1;
    if (sums_put(s, hex, 64) != 0 || sums_put(s, "  ", 2) != 0) return -1;
    for (const char *p = name; *p; p++) {
        int r = *p == '\\' ? sums_put(s, "\\\\", 2) : *p == '\n' ? sums_put(s, "\\n", 2) : sums_put(s, p, 1);
        if (r != 0) return -1;
    }
    return sums_put(s, "\n", 1);
}

static int sums_close(sums_t *s, char *err, size_t errsz) {
    int rc = sums_flush(s), e = s->err, differs = 0;
    if (!rc && fsync(s->fd) != 0) { rc = -1; e = errno; }
    if (!rc) {   /* von der Platte zurücklesen: eine Datei, die anders ankam, ließe ein späteres "sha256sum -c" scheitern */
        drop_cache(s->fd);
        uint32_t c = 0;
        uint64_t got = 0;
        char rb[4096];
        for (off_t at = 0;;) {
            ssize_t n = pread(s->fd, rb, sizeof(rb), at);
            if (n < 0 && errno == EINTR) continue;
            if (n < 0) { rc = -1; e = errno; break; }
            if (n == 0) break;
            c = libdeflate_crc32(c, rb, (size_t)n);
            got += (uint64_t)n;
            at += n;
        }
        if (!rc && (got != s->total || c != s->crc)) { rc = -1; differs = 1; }
    }
    if (close(s->fd) != 0 && !rc) { rc = -1; e = errno; }
    if (!rc && rename(s->tmp, s->path) != 0) { rc = -1; e = errno; }
    if (rc) {
        unlink(s->tmp);
        if (differs) snprintf(err, errsz, "%s", T("Die Prüfsummen-Datei kam beim Zurücklesen anders zurück, als sie geschrieben wurde."));
        else snprintf(err, errsz, T("Die Prüfsummen-Datei ließ sich nicht schreiben: %s"), err_text(e ? e : EIO));
    }
    free(s);
    return rc;
}

/* ── eine Sicherung schreiben ── */

typedef struct {
    char        base[128];   /* der Ort des Laufwerks: /data oder ein Einhängepunkt */
    char        kind[8];     /* "backup" oder "undo" */
    char        dir[400];    /* der Ordner der Sicherung, sobald angelegt */
    flist_t     files;
    const saveraw_sel_t *sel;
    unsigned    nsel;
    char      (*users)[9];
    unsigned    nusers;
    int         with_db;     /* die Spielstand-Datenbanken der Benutzer kommen mit (eine Sicherung, keine Kopie davor) */
} bk_t;

static int bk_collect(bk_t *b) {
    for (unsigned i = 0; i < b->nsel; i++) {
        char data[PATH_MAX], meta[PATH_MAX], rd[SV_REL_MAX], rm[SV_REL_MAX];
        const saveraw_sel_t *s = &b->sel[i];
        title_dirs(s->uid, s->area, s->id, data, sizeof(data), meta, sizeof(meta));
        snprintf(rd, sizeof(rd), "home/%s/%s/%s", s->uid, k_area[s->area].data, s->id);
        snprintf(rm, sizeof(rm), "home/%s/%s/%s", s->uid, k_area[s->area].meta, s->id);
        add_tree(&b->files, data, rd);
        add_tree(&b->files, meta, rm);
        if (b->files.err) return b->files.err;
    }
    char sys[PATH_MAX];
    save_sys(sys, sizeof(sys));
    for (unsigned u = 0; u < b->nusers && b->with_db; u++) {
        char abs[PATH_MAX], rel[SV_REL_MAX];
        pfmt(abs, sizeof(abs), "%s/%s/db/user/savedata.db", sys, b->users[u]);
        snprintf(rel, sizeof(rel), "system/%s/db/user/savedata.db", b->users[u]);
        add_file(&b->files, abs, rel);
        pfmt(abs, sizeof(abs), "%s/%s/game_setting.dat", sys, b->users[u]);
        snprintf(rel, sizeof(rel), "system/%s/game_setting.dat", b->users[u]);
        add_file(&b->files, abs, rel);
        if (b->files.err) return b->files.err;
    }
    return 0;
}

static void stamp_name(char *out, size_t n) {
    time_t t = time(NULL);
    struct tm tmv;
    gmtime_r(&t, &tmv);
    snprintf(out, n, "%04d-%02d-%02d_%02d-%02d-%02d", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
}

static void add_file_list(cJSON *arr, const frec_t *f) {
    char hx[65];
    hex_of(f->sha, hx);
    cJSON *fj = cJSON_CreateObject();
    cJSON_AddStringToObject(fj, "p", f->rel);
    cJSON_AddNumberToObject(fj, "s", (double)f->size);
    cJSON_AddStringToObject(fj, "h", hx);
    cJSON_AddItemToArray(arr, fj);
}

/* Sicherung von b->sel (und den Datenbanken der Benutzer) unter b->base schreiben. 0 mit b->dir, sonst das errno dessen, was
 * scheiterte (Grund in err); der Ordner wird bei jedem Fehler entfernt. tag gehört zum Namen des Ordners. */
static int bk_write(saveraw_run_t *r, bk_t *b, const char *tag, const char *phase, char *err, size_t errsz) {
    err[0] = 0;
    int rc = bk_collect(b);
    if (rc) { snprintf(err, errsz, T("Die Spielstände ließen sich nicht auflisten: %s"), err_text(rc)); return rc; }
    if (b->files.n == 0) { snprintf(err, errsz, "%s", T("Es gibt nichts zu sichern.")); return ENOENT; }

    char root[PATH_MAX];
    snprintf(root, sizeof(root), "%s/%s", b->base, SAVERAW_DIR);
    /* ein abgezogenes Laufwerk lässt seinen Einhängepunkt als Ordner der Systempartition zurück: darunter wird nichts angelegt */
    if (!plat_path_drive_present(root)) { snprintf(err, errsz, "%s", T("Das Laufwerk ist nicht mehr da (abgezogen oder ausgeworfen).")); return ENXIO; }
    rc = mkdir_p(root, 0755);
    if (rc) { snprintf(err, errsz, T("Der Zielordner ließ sich nicht anlegen: %s"), err_text(rc)); return rc; }
    struct statvfs sv;
    if (statvfs(root, &sv) != 0) {
        rc = errno ? errno : EIO;
        snprintf(err, errsz, T("Der Platz auf dem Ziel ließ sich nicht lesen: %s"), err_text(rc));
        return rc;
    }
    const uint64_t fr = sv.f_frsize ? sv.f_frsize : sv.f_bsize, avail = (uint64_t)sv.f_bavail * fr;
    if (avail < b->files.bytes + SV_RESERVE) {
        snprintf(err, errsz, T("Auf dem Ziel ist nicht genug Platz: nötig %llu MB, frei %llu MB."),
                 (unsigned long long)((b->files.bytes + SV_RESERVE) >> 20), (unsigned long long)(avail >> 20));
        return ENOSPC;
    }

    /* der Ordner, unter der Marke */
    char stamp[40];
    stamp_name(stamp, sizeof(stamp));
    for (int tries = 0; tries < 20; tries++) {
        if (tries) pfmt(b->dir, sizeof(b->dir), "%s/%s%s%s-%d", root, stamp, tag[0] ? "_" : "", tag, tries + 1);
        else pfmt(b->dir, sizeof(b->dir), "%s/%s%s%s", root, stamp, tag[0] ? "_" : "", tag);
        if (mkdir(b->dir, 0700) == 0) break;
        if (errno != EEXIST || tries == 19) {
            rc = errno ? errno : EIO;
            snprintf(err, errsz, T("Der Ordner der Sicherung ließ sich nicht anlegen: %s"), err_text(rc));
            b->dir[0] = 0;
            return rc;
        }
    }
    char mark[PATH_MAX];
    snprintf(mark, sizeof(mark), "%s/" SV_MARK, b->dir);
    int mfd = open(mark, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (mfd >= 0) close(mfd);

    job_phase(r, phase, b->files.bytes * 2);
    r->bytes = b->files.bytes;
    r->files = (unsigned)b->files.n;
    snprintf(r->path, sizeof(r->path), "%s", b->dir);

    for (size_t i = 0; i < b->files.n && !rc; i++) {
        frec_t *f = &b->files.v[i];
        char src[PATH_MAX], dst[PATH_MAX], dir[PATH_MAX];
        console_path(f->rel, src, sizeof(src));
        if (snprintf(dst, sizeof(dst), "%s/%s", b->dir, f->rel) >= (int)sizeof(dst)) { rc = ENAMETOOLONG; snprintf(err, errsz, "%s", T("Ein Dateipfad ist zu lang.")); break; }
        snprintf(dir, sizeof(dir), "%s", dst);
        char *slash = strrchr(dir, '/');
        if (slash) { *slash = 0; rc = mkdir_p(dir, 0700); }
        if (rc) { snprintf(err, errsz, T("Ein Ordner der Sicherung ließ sich nicht anlegen: %s"), err_text(rc)); break; }
        rc = copy_verified(r, src, dst, f, NULL, err, errsz);
    }

    /* die Datenbank der PS5-Titel (/system_data/savedata_prospero/<Benutzer>/db/user/savedata.db) ist eine andere Datei als die
     * oben (die der PS4-Titel): ein Abzug über SQLites eigene Sicherung (die Konsole schreibt vielleicht hinein), zurückgelesen und
     * gelistet wie der Rest. Nur eine Aufzeichnung: Zurückspielen schreibt nie eine Datenbank zurück. */
    const char *sysd = plat_sys_data_dir();
    for (unsigned u = 0; !rc && b->with_db && u < b->nusers && sysd && sysd[0]; u++) {
        char src[PATH_MAX], rel[SV_REL_MAX], dst[PATH_MAX], dir[PATH_MAX], e2[400];
        struct stat st;
        if (snprintf(src, sizeof(src), "%s/savedata_prospero/%s/db/user/savedata.db", sysd, b->users[u]) >= (int)sizeof(src) ||
            stat(src, &st) != 0 || !S_ISREG(st.st_mode))
            continue;
        snprintf(rel, sizeof(rel), "system/%s/prospero/db/user/savedata.db", b->users[u]);
        if (snprintf(dst, sizeof(dst), "%s/%s", b->dir, rel) >= (int)sizeof(dst)) { rc = ENAMETOOLONG; snprintf(err, errsz, "%s", T("Ein Dateipfad ist zu lang.")); break; }
        snprintf(dir, sizeof(dir), "%s", dst);
        char *sl = strrchr(dir, '/');
        if (sl) { *sl = 0; rc = mkdir_p(dir, 0700); }
        if (rc) { snprintf(err, errsz, T("Ein Ordner der Sicherung ließ sich nicht anlegen: %s"), err_text(rc)); break; }
        if (savedb_backup(src, dst, e2, sizeof(e2)) != 0) { rc = EIO; snprintf(err, errsz, T("Die Spielstand-Datenbank ließ sich nicht sichern: %s"), e2); break; }
        (void)chmod(dst, 0600);
        const int dfd = open(dst, O_RDONLY);
        struct stat ds;
        uint32_t dcrc = 0;
        uint8_t dsha[32];
        char derr[400];
        if (dfd < 0 || fstat(dfd, &ds) != 0) {
            rc = errno ? errno : EIO;
            snprintf(err, errsz, "%s", T("Die Kopie der Spielstand-Datenbank ließ sich nicht lesen."));
            if (dfd >= 0) close(dfd);
            unlink(dst);
            break;
        }
        drop_cache(dfd);
        const int dr = digest_fd(r, dfd, (uint64_t)ds.st_size, &dcrc, dsha, 0, derr, sizeof(derr));
        const int derrno = errno;
        close(dfd);
        if (dr != 0) { rc = derrno == ECANCELED ? ECANCELED : EIO; snprintf(err, errsz, "%s", derr); unlink(dst); break; }
        const int fr2 = flist_add(&b->files, rel, (uint64_t)ds.st_size);
        if (fr2) { rc = fr2; snprintf(err, errsz, "%s", T("Zu viele Dateien.")); break; }
        memcpy(b->files.v[b->files.n - 1].sha, dsha, sizeof(dsha));
        b->files.v[b->files.n - 1].crc = dcrc;
    }

    if (!rc) {   /* ein Spiel, das während des Kopierens startete, hat vielleicht hineingeschrieben */
        char gid[32];
        if (game_running(gid, sizeof(gid))) {
            rc = EBUSY;
            snprintf(err, errsz, T("Währenddessen wurde ein Spiel gestartet (%s). %s"), gid,
                     !strcmp(b->kind, "undo") ? T("Es wurde nichts geändert.") : T("Es wurde keine Sicherung angelegt."));
        }
    }
    if (!rc) {   /* die Prüfsummen für einen PC, dann die manifest.json */
        char sums[PATH_MAX], serr[400];
        snprintf(sums, sizeof(sums), "%s/" SV_SUMS, b->dir);
        sums_t *s = sums_open(sums, serr, sizeof(serr));
        if (!s) { rc = EIO; snprintf(err, errsz, "%s", serr); }
        else {
            for (size_t i = 0; i < b->files.n; i++) sums_add(s, b->files.v[i].sha, b->files.v[i].rel);
            if (sums_close(s, serr, sizeof(serr)) != 0) { rc = EIO; snprintf(err, errsz, "%s", serr); }
            else (void)chmod(sums, 0600);
        }
    }
    if (!rc) {
        cJSON *rj = cJSON_CreateObject();
        cJSON_AddNumberToObject(rj, "format", 1);
        cJSON_AddStringToObject(rj, "kind", b->kind);
        cJSON_AddNumberToObject(rj, "created", (double)time(NULL));
        cJSON_AddStringToObject(rj, "app", "USB-Formatierer " USBFMT_VERSION);
        char cid[160];
        saveraw_console_id(cid, sizeof(cid));
        cJSON_AddStringToObject(rj, "console", cid);
        cJSON *users = cJSON_AddArrayToObject(rj, "users");
        for (unsigned u = 0; u < b->nusers; u++) {
            cJSON *uj = cJSON_CreateObject();
            char nm[64];
            user_name(b->users[u], nm, sizeof(nm));
            cJSON_AddStringToObject(uj, "uid", b->users[u]);
            cJSON_AddStringToObject(uj, "name", nm);
            cJSON_AddItemToArray(users, uj);
        }
        cJSON *titles = cJSON_AddArrayToObject(rj, "titles");
        for (unsigned i = 0; i < b->nsel; i++) {
            const saveraw_sel_t *s = &b->sel[i];
            cJSON *tj = cJSON_CreateObject();
            char nm[256];
            if (s->area == SV_PE_AREA) snprintf(nm, sizeof(nm), "ProsperoEden");
            else saves_title_name(s->id, nm, sizeof(nm));
            cJSON_AddStringToObject(tj, "uid", s->uid);
            cJSON_AddStringToObject(tj, "id", s->id);
            cJSON_AddStringToObject(tj, "platform", k_area[s->area].plat);
            cJSON_AddStringToObject(tj, "name", nm);
            char pre_d[SV_REL_MAX], pre_m[SV_REL_MAX];
            snprintf(pre_d, sizeof(pre_d), "home/%s/%s/%s/", s->uid, k_area[s->area].data, s->id);
            snprintf(pre_m, sizeof(pre_m), "home/%s/%s/%s/", s->uid, k_area[s->area].meta, s->id);
            cJSON *fl = cJSON_AddArrayToObject(tj, "files");
            uint64_t bytes = 0;
            for (size_t k = 0; k < b->files.n; k++) {
                const frec_t *f = &b->files.v[k];
                if (strncmp(f->rel, pre_d, strlen(pre_d)) && strncmp(f->rel, pre_m, strlen(pre_m))) continue;
                add_file_list(fl, f);
                bytes += f->size;
            }
            cJSON_AddNumberToObject(tj, "bytes", (double)bytes);
            cJSON_AddItemToArray(titles, tj);
        }
        cJSON *sys = cJSON_AddArrayToObject(rj, "system");
        for (size_t k = 0; k < b->files.n; k++)
            if (!strncmp(b->files.v[k].rel, "system/", 7)) add_file_list(sys, &b->files.v[k]);
        cJSON_AddNumberToObject(rj, "files", (double)b->files.n);
        cJSON_AddNumberToObject(rj, "bytes", (double)b->files.bytes);
        char *txt = cJSON_PrintUnformatted(rj);
        cJSON_Delete(rj);
        if (!txt) { rc = ENOMEM; snprintf(err, errsz, "%s", T("Kein Speicher.")); }
        else {
            char mpath[PATH_MAX], tmp[PATH_MAX + 16];
            snprintf(mpath, sizeof(mpath), "%s/" SV_MANIFEST, b->dir);
            snprintf(tmp, sizeof(tmp), "%s.ps5cc-teil", mpath);
            int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0600);
            const size_t len = strlen(txt);
            int ok = fd >= 0, eno = fd < 0 ? errno : 0;
            for (size_t off = 0; ok && off < len;) {
                ssize_t w = write(fd, txt + off, len - off);
                if (w < 0 && errno == EINTR) continue;
                if (w <= 0) { ok = 0; eno = w < 0 ? errno : EIO; }
                else off += (size_t)w;
            }
            if (ok && fsync(fd) != 0) { ok = 0; eno = errno; }
            if (fd >= 0 && close(fd) != 0 && ok) { ok = 0; eno = errno; }
            if (ok && rename(tmp, mpath) != 0) { ok = 0; eno = errno; }
            if (!ok) {
                unlink(tmp);
                rc = eno ? eno : EIO;
                snprintf(err, errsz, T("Die Liste der Sicherung ließ sich nicht schreiben: %s"), err_text(rc));
            }
            free(txt);
        }
    }
    if (!rc && unlink(mark) != 0) { rc = errno ? errno : EIO; snprintf(err, errsz, T("Die Sicherung ließ sich nicht abschließen: %s"), err_text(rc)); }
    if (rc) { remove_own(b->dir); b->dir[0] = 0; }
    return rc;
}

/* ── manifest.json ── */

static cJSON *manifest_load(const char *dir) {
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/" SV_MANIFEST, dir);
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    char *buf = malloc(SV_MANIFEST_MAX + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, SV_MANIFEST_MAX, f);
    const int big = !feof(f);
    fclose(f);
    buf[n] = 0;
    cJSON *j = big ? NULL : cJSON_Parse(buf);
    free(buf);
    cJSON *fmt = j ? cJSON_GetObjectItem(j, "format") : NULL;
    if (!cJSON_IsNumber(fmt) || fmt->valueint != 1) { cJSON_Delete(j); return NULL; }
    return j;
}

static int backup_complete(const char *dir) {
    char mark[PATH_MAX];
    struct stat st;
    pfmt(mark, sizeof(mark), "%s/" SV_MARK, dir);
    return lstat(mark, &st) != 0;
}

int saveraw_resolve(const char *path, const char *const *bases, int nbases, char *dir, size_t dirsz, int *loc) {
    if (!path || !*path) return -1;
    for (int d = 0; d < nbases; d++) {
        char root[PATH_MAX];
        snprintf(root, sizeof(root), "%s/%s", bases[d], SAVERAW_DIR);
        DIR *dp = opendir(root);
        if (!dp) continue;
        struct dirent *e;
        while ((e = readdir(dp)) != NULL) {
            if (e->d_name[0] == '.') continue;
            char full[PATH_MAX];
            if (snprintf(full, sizeof(full), "%s/%s", root, e->d_name) >= (int)sizeof(full) || strcmp(full, path)) continue;
            struct stat st;
            if (lstat(full, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
            snprintf(dir, dirsz, "%s", full);
            if (loc) *loc = d;
            closedir(dp);
            return 0;
        }
        closedir(dp);
    }
    return -1;
}

/* eine Datei der Sicherung lesen und ihre SHA-256 mit der aus der manifest.json vergleichen; 0, sonst Grund in err */
static int check_backup_file(saveraw_run_t *r, const char *dir, const char *rel, uint64_t size, const char *want_hex, char *err, size_t errsz) {
    char path[PATH_MAX];
    if (snprintf(path, sizeof(path), "%s/%s", dir, rel) >= (int)sizeof(path)) { snprintf(err, errsz, T("Pfad zu lang: %s"), rel); return -1; }
    int fd = open(path, O_RDONLY);
    if (fd < 0) { snprintf(err, errsz, T("%s fehlt in der Sicherung."), rel); return -1; }
    struct stat st;
    if (fstat(fd, &st) != 0 || (uint64_t)st.st_size != size) {
        close(fd);
        snprintf(err, errsz, T("%s hat nicht mehr die Größe, die die Sicherung nennt."), rel);
        return -1;
    }
    drop_cache(fd);
    uint8_t sha[32];
    char derr[400];
    const int rc = digest_fd(r, fd, size, NULL, sha, 1, derr, sizeof(derr));
    close(fd);
    if (rc != 0) { snprintf(err, errsz, "%s", derr); return -1; }
    char hx[65];
    hex_of(sha, hx);
    if (!hex_eq(hx, want_hex)) { snprintf(err, errsz, T("%s weicht von der Prüfsumme der Sicherung ab."), rel); return -2; }
    return 0;
}

/* ── Sichern ── */

int saveraw_backup(saveraw_run_t *r, const char *base, const saveraw_sel_t *sel, unsigned nsel, char (*users)[9],
                   unsigned nusers, char *err, size_t errsz) {
    bk_t b;
    memset(&b, 0, sizeof(b));
    snprintf(b.base, sizeof(b.base), "%s", base);
    snprintf(b.kind, sizeof(b.kind), "backup");
    b.sel = sel;
    b.nsel = nsel;
    b.users = users;
    b.nusers = nusers;
    b.with_db = 1;
    int rc = bk_write(r, &b, "", N_("Spielstände kopieren und prüfen"), err, errsz);
    if (rc == 0) {
        r->ok_files = (unsigned)b.files.n;
        r->files = (unsigned)b.files.n;
        r->bytes = b.files.bytes;
        snprintf(r->path, sizeof(r->path), "%s", b.dir);
    } else if (rc != ECANCELED && cancelled(r)) rc = ECANCELED;
    free(b.files.v);
    return rc;
}

static int title_has_files(const char *uid, int area, const char *id);

int saveraw_undo_import(saveraw_run_t *r, const char *base, const char *uid, const char *id, int area, char *err, size_t errsz) {
    err[0] = 0;
    if (!saveraw_uid_ok(uid) || !saveraw_tid_ok(id) || area < 0 || area > 1) { snprintf(err, errsz, "%s", T("Benutzer oder Titel sind falsch angegeben.")); return -1; }
    if (!title_has_files(uid, area, id)) return 1;   /* nichts da, das sich sichern ließe */
    saveraw_sel_t sel[1];
    char users[1][9];
    snprintf(sel[0].uid, sizeof(sel[0].uid), "%s", uid);
    snprintf(sel[0].id, sizeof(sel[0].id), "%s", id);
    sel[0].area = area;
    snprintf(users[0], sizeof(users[0]), "%s", uid);
    bk_t b;
    memset(&b, 0, sizeof(b));
    snprintf(b.base, sizeof(b.base), "%s", base);
    snprintf(b.kind, sizeof(b.kind), "undo");
    b.sel = sel;
    b.nsel = 1;
    b.users = users;
    b.nusers = 1;
    b.with_db = 1;   /* die Datenbank kommt mit: das Einspielen schreibt eine Zeile hinein */
    char tag[40];
    snprintf(tag, sizeof(tag), "vor-Einspielen_%s", id);
    int rc = bk_write(r, &b, tag, N_("Jetzigen Stand sichern"), err, errsz);
    if (rc == 0) snprintf(r->undo, sizeof(r->undo), "%s", b.dir);
    else if (rc != ECANCELED && cancelled(r)) rc = ECANCELED;
    free(b.files.v);
    return rc;
}

/* ── Prüfen ── */

int saveraw_verify(saveraw_run_t *r, const char *dir, char *err, size_t errsz) {
    cJSON *m = NULL;
    int rc = 0;
    err[0] = 0;
    snprintf(r->path, sizeof(r->path), "%s", dir);
    if (!backup_complete(dir) || !(m = manifest_load(dir))) {
        snprintf(err, errsz, "%s", T("Diese Sicherung ist nicht (mehr) da oder nicht fertig."));
        return ENOENT;
    }
    /* was zu lesen ist */
    flist_t fl = {0};
    cJSON *t, *f;
    cJSON_ArrayForEach(t, cJSON_GetObjectItem(m, "titles"))
        cJSON_ArrayForEach(f, cJSON_GetObjectItem(t, "files")) {
            cJSON *p = cJSON_GetObjectItem(f, "p"), *s = cJSON_GetObjectItem(f, "s");
            uint64_t fsz = 0;
            if (cJSON_IsString(p) && json_size(s, &fsz) == 0 && flist_add(&fl, p->valuestring, fsz)) break;
        }
    cJSON_ArrayForEach(f, cJSON_GetObjectItem(m, "system")) {
        cJSON *p = cJSON_GetObjectItem(f, "p"), *s = cJSON_GetObjectItem(f, "s");
        uint64_t fsz = 0;
        if (cJSON_IsString(p) && json_size(s, &fsz) == 0 && flist_add(&fl, p->valuestring, fsz)) break;
    }
    const size_t listed = fl.n;
    const uint64_t total = fl.bytes;
    free(fl.v);
    cJSON *head_count = cJSON_GetObjectItem(m, "files");
    if (listed == 0) { snprintf(err, errsz, "%s", T("Die Sicherung enthält keine Dateien.")); rc = ENOENT; goto out; }
    if (cJSON_IsNumber(head_count) && head_count->valuedouble != (double)listed) {
        snprintf(err, errsz, T("Die Liste der Sicherung stimmt nicht: Sie nennt %zu Dateien, in ihrem Kopf stehen %.0f."), listed, head_count->valuedouble);
        rc = EINVAL;
        goto out;
    }
    r->files = (unsigned)listed;
    r->bytes = total;
    job_phase(r, N_("Sicherung prüfen"), total);
    unsigned ok = 0, bad = 0;
    char first[640] = "";
    for (int pass = 0; pass < 2; pass++) {
        cJSON *list = NULL;
        if (pass == 0) {
            cJSON_ArrayForEach(t, cJSON_GetObjectItem(m, "titles")) {
                list = cJSON_GetObjectItem(t, "files");
                cJSON_ArrayForEach(f, list) {
                    if (cancelled(r)) break;
                    cJSON *p = cJSON_GetObjectItem(f, "p"), *s = cJSON_GetObjectItem(f, "s"), *h = cJSON_GetObjectItem(f, "h");
                    char u[9], id[10], e1[640];
                    uint64_t fsz = 0;
                    if (!cJSON_IsString(p) || json_size(s, &fsz) != 0 || !cJSON_IsString(h) || rel_check(p->valuestring, u, id, NULL, NULL) != 0) {
                        bad++;
                        if (!first[0]) snprintf(first, sizeof(first), "%s", T("Die Liste der Sicherung enthält einen unzulässigen Eintrag."));
                        continue;
                    }
                    if (check_backup_file(r, dir, p->valuestring, fsz, h->valuestring, e1, sizeof(e1)) == 0) ok++;
                    else { bad++; if (!first[0]) snprintf(first, sizeof(first), "%s", e1); }
                }
            }
        } else {
            cJSON_ArrayForEach(f, cJSON_GetObjectItem(m, "system")) {
                if (cancelled(r)) break;
                cJSON *p = cJSON_GetObjectItem(f, "p"), *s = cJSON_GetObjectItem(f, "s"), *h = cJSON_GetObjectItem(f, "h");
                char u[9], id[10], e1[640];
                uint64_t fsz = 0;
                if (!cJSON_IsString(p) || json_size(s, &fsz) != 0 || !cJSON_IsString(h) || rel_check(p->valuestring, u, id, NULL, NULL) != 0) {
                    bad++;
                    if (!first[0]) snprintf(first, sizeof(first), "%s", T("Die Liste der Sicherung enthält einen unzulässigen Eintrag."));
                    continue;
                }
                if (check_backup_file(r, dir, p->valuestring, fsz, h->valuestring, e1, sizeof(e1)) == 0) ok++;
                else { bad++; if (!first[0]) snprintf(first, sizeof(first), "%s", e1); }
            }
        }
    }
    r->ok_files = ok;
    r->bad_files = bad;
    if (cancelled(r)) rc = ECANCELED;
    else if (bad) {
        snprintf(err, errsz, T("%u von %u Dateien weichen ab oder fehlen. Erste: %s"), bad, ok + bad, first);
        rc = EIO;
    }
out:
    cJSON_Delete(m);
    return rc;
}

/* ── Zurückspielen ── */

typedef struct { char rel[SV_REL_MAX]; uint64_t size; char hex[65]; } mfile_t;

static int cmp_mfile_rel(const void *x, const void *y) {
    return strcmp((*(const mfile_t *const *)x)->rel, (*(const mfile_t *const *)y)->rel);
}

/* derselbe Name zweimal in der Liste eines Titels: zwei Zwischendateien hätten denselben Namen */
static int has_duplicate(const mfile_t *f, size_t n) {
    if (n < 2) return 0;
    const mfile_t **idx = malloc(n * sizeof(*idx));
    if (!idx) return 1;
    for (size_t i = 0; i < n; i++) idx[i] = &f[i];
    qsort(idx, n, sizeof(*idx), cmp_mfile_rel);
    int dup = 0;
    for (size_t i = 1; i < n && !dup; i++) dup = !strcmp(idx[i - 1]->rel, idx[i]->rel);
    free(idx);
    return dup;
}

/* mindestens eine reguläre Datei unter den Ordnern eines Titels? Ein leerer Ordner (was ein am ersten Datei gescheitertes
 * Zurückspielen hinterlässt) ist kein Stand, den man sichern müsste */
static int title_has_files(const char *uid, int area, const char *id) {
    char data[PATH_MAX], meta[PATH_MAX];
    title_dirs(uid, area, id, data, sizeof(data), meta, sizeof(meta));
    flist_t l = {0};
    add_tree(&l, data, "x");
    if (l.n == 0) add_tree(&l, meta, "x");
    const int has = l.n > 0 || l.err;   /* ein Ordner, der sich nicht lesen lässt, ist nicht "leer" */
    free(l.v);
    return has;
}

/* freier Platz dort, wo die Spielstände der Konsole liegen; UINT64_MAX, wenn das nicht zu erfragen ist */
static uint64_t console_free(void) {
#ifdef USBFMT_HOST
    const char *e = getenv("USBFMT_SV_FREE");
    if (e && *e) return strtoull(e, NULL, 10);
#endif
    struct statvfs sv;
    if (statvfs(save_home(), &sv) != 0) return UINT64_MAX;
    uint64_t fr = sv.f_frsize ? sv.f_frsize : sv.f_bsize;
    return (uint64_t)sv.f_bavail * fr;
}

/* Reste eines durch ein Strom-Aus abgebrochenen Laufs unter einem Ordner */
static void sweep_tmp(char *path, size_t len, int depth) {
    if (depth > SV_MAX_DEPTH + 2) return;
    DIR *d = opendir(path);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        size_t n = strlen(e->d_name);
        if (len + 1 + n >= PATH_MAX) continue;
        path[len] = '/';
        memcpy(path + len + 1, e->d_name, n + 1);
        struct stat st;
        if (lstat(path, &st) == 0) {
            if (S_ISDIR(st.st_mode)) sweep_tmp(path, len + 1 + n, depth + 1);
            else if (S_ISREG(st.st_mode) && has_suffix(e->d_name, n, SV_NEW_SUFFIX)) unlink(path);
        }
        path[len] = 0;
    }
    closedir(d);
}

/* die neben die alten geschriebenen Dateien wieder weg: die ersten n der Liste */
static void unstage(const mfile_t *f, size_t n) {
    for (size_t i = 0; i < n; i++) {
        char dest[PATH_MAX], tmp[PATH_MAX + 16];
        console_path(f[i].rel, dest, sizeof(dest));
        if (snprintf(tmp, sizeof(tmp), "%s" SV_NEW_SUFFIX, dest) < (int)sizeof(tmp)) unlink(tmp);
    }
}

/* Ordner, die dieser Lauf angelegt hat (es gab sie vorher nicht) und in die nichts kam: wieder weg, damit der Titel keine leeren
 * Ordner behält, die wie ein Stand aussehen. rmdir lehnt einen Ordner mit Inhalt ab. */
static void drop_new_dirs(const char *uid, const char *id, unsigned areas, const int had[SV_AREAS][2]) {
    for (int ar = 0; ar < SV_AREAS; ar++) {
        if (!(areas & (1u << ar))) continue;
        char data[PATH_MAX], meta[PATH_MAX];
        title_dirs(uid, ar, id, data, sizeof(data), meta, sizeof(meta));
        if (!had[ar][0]) rmdir(data);
        if (!had[ar][1]) rmdir(meta);
    }
}

int saveraw_restore_check(const char *dir, const char *uid, const char *id, char *err, size_t errsz) {
    if (!saveraw_uid_ok(uid) || !saveraw_tid_ok(id)) { snprintf(err, errsz, "%s", T("Benutzer oder Titel sind falsch angegeben.")); return 400; }
    if (saves_title_is_app(id)) { snprintf(err, errsz, "%s", T("Das ist eine App, kein Spiel. Bei Apps (zum Beispiel YouTube) ändert der Formatierer nichts.")); return 403; }
    if (!saveraw_user_exists(uid)) {
        snprintf(err, errsz, "%s", T("Diesen Benutzer gibt es an dieser Konsole nicht. Eine Sicherung lässt sich nur auf der Konsole zurückspielen, von der sie stammt."));
        return 404;
    }
    cJSON *m = NULL;
    if (!backup_complete(dir) || !(m = manifest_load(dir))) {
        cJSON_Delete(m);
        snprintf(err, errsz, "%s", T("Diese Sicherung ist nicht fertig oder nicht lesbar."));
        return 409;
    }
    cJSON *cj = cJSON_GetObjectItem(m, "console");
    char mine[160];
    saveraw_console_id(mine, sizeof(mine));
    const int same = cJSON_IsString(cj) && !strcmp(cj->valuestring, mine);   /* ohne Namen: nicht nachweislich von hier */
    int holds = 0;
    cJSON *tt;
    cJSON_ArrayForEach(tt, cJSON_GetObjectItem(m, "titles")) {
        cJSON *tu = cJSON_GetObjectItem(tt, "uid"), *ti = cJSON_GetObjectItem(tt, "id");
        if (cJSON_IsString(tu) && cJSON_IsString(ti) && !strcmp(tu->valuestring, uid) && !strcmp(ti->valuestring, id)) holds = 1;
    }
    cJSON_Delete(m);
    if (!holds) { snprintf(err, errsz, "%s", T("Dieser Titel ist in der Sicherung nicht enthalten.")); return 404; }
    if (!same) {
        snprintf(err, errsz, "%s", T("Diese Sicherung stammt von einer anderen Konsole. Die Spielstände sind an ihre Konsole gebunden und ließen sich hier nicht öffnen; es wird nichts zurückgespielt."));
        return 409;
    }
    return 0;
}

static void note_add(saveraw_run_t *r, const char *txt) {
    const size_t on = strlen(r->note);
    snprintf(r->note + on, sizeof(r->note) - on, "%s%s", on ? " · " : "", txt);
}

int saveraw_restore(saveraw_run_t *r, const char *dir, const char *base, const char *uid, const char *id, char *err, size_t errsz) {
    err[0] = 0;
    cJSON *m = NULL;
    mfile_t *files = NULL;
    size_t nfiles = 0, cap = 0, staged = 0;
    bk_t undo;
    memset(&undo, 0, sizeof(undo));
    saveraw_sel_t usel[SV_AREAS];
    char uusers[1][9];
    unsigned areas = 0;                    /* Bit 0: savedata (PS4), Bit 1: savedata_prospero (PS5), Bit 2: ProsperoEden */
    int had[SV_AREAS][2] = {{0, 0}};       /* [Bereich][Daten, Meta]: den Ordner gab es vor dem Lauf */
    int rc = 0;
    snprintf(r->path, sizeof(r->path), "%s", dir);
    r->undo[0] = r->note[0] = 0;
#define FAIL(code, ...) do { snprintf(err, errsz, __VA_ARGS__); rc = (code); goto out; } while (0)

    if (!backup_complete(dir) || !(m = manifest_load(dir))) FAIL(ENOENT, "%s", T("Diese Sicherung ist nicht (mehr) da oder nicht fertig."));

    /* 1: die Dateien des Titels laut manifest.json - jeder Eintrag, jeder Name geprüft */
    {
        cJSON *t;
        int found = 0;
        cJSON_ArrayForEach(t, cJSON_GetObjectItem(m, "titles")) {
            cJSON *u = cJSON_GetObjectItem(t, "uid"), *tid = cJSON_GetObjectItem(t, "id");
            if (!cJSON_IsString(u) || !cJSON_IsString(tid) || strcmp(u->valuestring, uid) || strcmp(tid->valuestring, id)) continue;
            found = 1;
            cJSON *f;
            cJSON_ArrayForEach(f, cJSON_GetObjectItem(t, "files")) {
                cJSON *p = cJSON_GetObjectItem(f, "p"), *sz = cJSON_GetObjectItem(f, "s"), *h = cJSON_GetObjectItem(f, "h");
                char fu[9], fid[10];
                int fa = 0;
                uint64_t fsize = 0;
                if (!cJSON_IsString(p) || json_size(sz, &fsize) != 0 || !cJSON_IsString(h) || strlen(h->valuestring) != 64 ||
                    rel_check(p->valuestring, fu, fid, &fa, NULL) != 0 || strcmp(fu, uid) || strcmp(fid, id) || fid[0] == 0)
                    FAIL(EINVAL, "%s", T("Die Liste der Sicherung enthält einen unzulässigen Eintrag. Es wurde nichts geändert."));
                if (nfiles >= SV_MAX_FILES) FAIL(E2BIG, "%s", T("Die Liste der Sicherung nennt für diesen Titel zu viele Dateien. Es wurde nichts geändert."));
                if (nfiles == cap) {
                    size_t nc = cap ? cap * 2 : 64;
                    mfile_t *g = realloc(files, nc * sizeof(*g));
                    if (!g) FAIL(ENOMEM, "%s", T("Kein Speicher."));
                    files = g;
                    cap = nc;
                }
                areas |= 1u << fa;
                snprintf(files[nfiles].rel, sizeof(files[nfiles].rel), "%s", p->valuestring);
                files[nfiles].size = fsize;
                snprintf(files[nfiles].hex, sizeof(files[nfiles].hex), "%s", h->valuestring);
                nfiles++;
            }
        }
        if (!found || nfiles == 0) FAIL(ENOENT, "%s", T("Dieser Titel ist in der Sicherung nicht enthalten."));
        if (has_duplicate(files, nfiles)) FAIL(EINVAL, "%s", T("Die Liste der Sicherung nennt eine Datei mehrfach. Es wurde nichts geändert."));
    }
    uint64_t total = 0;
    for (size_t i = 0; i < nfiles; i++) total += files[i].size;
    r->files = (unsigned)nfiles;
    r->bytes = total;

    /* 2: die Sicherung muss noch sein, was sie war */
    job_phase(r, N_("Sicherung prüfen"), total);
    for (size_t i = 0; i < nfiles; i++) {
        if (cancelled(r)) { rc = ECANCELED; goto out; }
        char e1[640];
        if (check_backup_file(r, dir, files[i].rel, files[i].size, files[i].hex, e1, sizeof(e1)) != 0) {
            if (cancelled(r)) { rc = ECANCELED; goto out; }
            FAIL(EIO, T("Die Sicherung ist beschädigt, es wurde nichts geändert. %s"), e1);
        }
    }

    /* 3: zuerst der jetzige Stand des Titels, als eigene Sicherung - was es davon gibt (ein Bereich kann fehlen, die Ordner leer sein) */
    {
        unsigned have_areas = 0;
        for (int ar = 0; ar < SV_AREAS; ar++)
            if ((areas & (1u << ar)) && title_has_files(uid, ar, id)) have_areas |= 1u << ar;
        if (have_areas) {
            for (int ar = 0; ar < SV_AREAS; ar++) {
                if (!(have_areas & (1u << ar))) continue;
                snprintf(usel[undo.nsel].uid, sizeof(usel[0].uid), "%s", uid);
                snprintf(usel[undo.nsel].id, sizeof(usel[0].id), "%s", id);
                usel[undo.nsel].area = ar;
                undo.nsel++;
            }
            undo.sel = usel;
            snprintf(uusers[0], 9, "%s", uid);
            undo.users = uusers;
            undo.nusers = 1;
            undo.with_db = 0;   /* die Datenbank gehört nicht in die Kopie davor */
            snprintf(undo.base, sizeof(undo.base), "%s", base);
            snprintf(undo.kind, sizeof(undo.kind), "undo");
            char tag[40], e1[640];
            snprintf(tag, sizeof(tag), "vor-Zurueckspielen_%s", id);
            const int u = bk_write(r, &undo, tag, N_("Jetzigen Stand sichern"), e1, sizeof(e1));
            snprintf(r->path, sizeof(r->path), "%s", dir);
            if (u == ECANCELED || (u && cancelled(r))) { rc = ECANCELED; goto out; }
            if (u != 0) FAIL(u, T("Der jetzige Stand ließ sich nicht sichern, es wurde nichts geändert. %s"), e1);
            snprintf(r->undo, sizeof(r->undo), "%s", undo.dir);
        } else {
            note_add(r, T("Auf der Konsole gab es für diesen Titel keinen Stand, deshalb auch keine Sicherung davor."));
        }
    }

    /* 4: inzwischen darf kein Spiel gestartet sein */
    {
        char gid[32];
        if (game_running(gid, sizeof(gid)))
            FAIL(EBUSY, T("Währenddessen wurde ein Spiel gestartet (%s). Es wurde nichts zurückgespielt; der jetzige Stand ist gesichert."), gid);
    }

    /* 5: Platz auf der Konsole. Alle neuen Dateien kommen neben die alten, bevor eine ersetzt wird: eine Weile gibt es beide */
    {
        const uint64_t avail = console_free();
        if (avail != UINT64_MAX && avail < total + SV_RESERVE)
            FAIL(ENOSPC, T("Auf der Konsole ist nicht genug Platz, um die Dateien neben die jetzigen zu schreiben: nötig %llu MB, frei %llu MB. Es wurde nichts geändert%s."),
                 (unsigned long long)((total + SV_RESERVE) >> 20), (unsigned long long)(avail >> 20), r->undo[0] ? T("; der jetzige Stand ist gesichert") : "");
    }

    /* 6: bereitstellen. Jede neue Datei neben ihre alte, gegen die manifest.json geprüft; noch wird nichts ersetzt */
    for (int ar = 0; ar < SV_AREAS; ar++) {
        if (!(areas & (1u << ar))) continue;
        char data[PATH_MAX], meta[PATH_MAX];
        struct stat st;
        title_dirs(uid, ar, id, data, sizeof(data), meta, sizeof(meta));
        had[ar][0] = stat(data, &st) == 0 && S_ISDIR(st.st_mode);
        had[ar][1] = stat(meta, &st) == 0 && S_ISDIR(st.st_mode);
        sweep_tmp(data, strlen(data), 0);
        sweep_tmp(meta, strlen(meta), 0);
    }
    r->files = (unsigned)nfiles;
    r->bytes = total;
    job_phase(r, N_("Zurückspielen"), total * 2);
    for (size_t i = 0; i < nfiles; i++) {
        char src[PATH_MAX], dest[PATH_MAX], tmp[PATH_MAX + 16], parent[PATH_MAX];
        snprintf(src, sizeof(src), "%s/%s", dir, files[i].rel);
        console_path(files[i].rel, dest, sizeof(dest));
        if (snprintf(tmp, sizeof(tmp), "%s" SV_NEW_SUFFIX, dest) >= (int)sizeof(tmp) || strlen(tmp) >= PATH_MAX) {
            unstage(files, staged);
            drop_new_dirs(uid, id, areas, had);
            FAIL(ENAMETOOLONG, "%s", T("Ein Dateipfad ist zu lang. Es wurde nichts geändert."));
        }
        if (cancelled(r)) {
            unstage(files, staged);
            drop_new_dirs(uid, id, areas, had);
            rc = ECANCELED;
            goto out;
        }
        snprintf(parent, sizeof(parent), "%s", dest);
        char *slash = strrchr(parent, '/');
        if (slash) *slash = 0;
        const int pe = is_pe(uid);
        int mr = mkdir_p(parent, pe ? 0777 : 0700);   /* die Ordner des Emulators: offen, wie er sie selbst anlegt (die der Konsole: 0700) */
        if (mr) {
            unstage(files, staged);
            drop_new_dirs(uid, id, areas, had);
            FAIL(mr, T("Ein Ordner der Konsole ließ sich nicht anlegen: %s Es wurde nichts geändert."), err_text(mr));
        }
        unlink(tmp);   /* ein Rest eines abgebrochenen Laufs */
        frec_t rec;
        memset(&rec, 0, sizeof(rec));
        snprintf(rec.rel, sizeof(rec.rel), "%s", files[i].rel);
        char e1[640];
        int cr = copy_verified(r, src, tmp, &rec, dest, e1, sizeof(e1));
        if (cr == 0 && pe) {
            /* eine Datei, die der Emulator jetzt nicht hat, bekommt den Besitzer seines Ordners unter /data und Lesen und Schreiben
             * für alle, damit er sie öffnen kann (sonst übernimmt copy_verified die Rechte der alten Datei) */
            struct stat old, pb;
            if (stat(dest, &old) != 0) {
                (void)chmod(tmp, 0666);
                if (stat(pe_base(), &pb) == 0) (void)!chown(tmp, pb.st_uid, pb.st_gid);
            }
        }
        if (cr == 0) {
            char hx[65];
            hex_of(rec.sha, hx);
            if (!hex_eq(hx, files[i].hex)) {
                cr = EIO;
                snprintf(e1, sizeof(e1), T("%s weicht nach dem Kopieren von der Sicherung ab."), files[i].rel);
                unlink(tmp);
            }
        }
        if (cr != 0) {
            unstage(files, staged);   /* die gescheiterte hat sich selbst entfernt */
            drop_new_dirs(uid, id, areas, had);
            if (cr == ECANCELED || cancelled(r)) { rc = ECANCELED; goto out; }
            FAIL(cr, T("Das Zurückspielen wurde abgebrochen, bevor etwas ersetzt wurde: %s Auf der Konsole ist alles beim Alten."), e1);
        }
        staged = i + 1;
    }

    /* 6b: das Schreiben kann von einem Stick Minuten dauern, und inzwischen kann ein Spiel gestartet sein: der letzte Blick vor dem
     * Punkt ohne Rückkehr */
    {
        char gid[32];
        if (game_running(gid, sizeof(gid))) {
            unstage(files, staged);
            drop_new_dirs(uid, id, areas, had);
            FAIL(EBUSY, T("Währenddessen wurde ein Spiel gestartet (%s). Es wurde nichts ersetzt; auf der Konsole ist alles beim Alten."), gid);
        }
    }

    /* 7: ersetzen. Ab hier kein Abbruch: mittendrin gestoppt bliebe ein Gemisch, und die Umbenennungen dauern Millisekunden */
    set_nocancel(r);
    for (size_t i = 0; i < nfiles; i++) {
        char dest[PATH_MAX], tmp[PATH_MAX + 16];
        console_path(files[i].rel, dest, sizeof(dest));
        snprintf(tmp, sizeof(tmp), "%s" SV_NEW_SUFFIX, dest);
        if (rename(tmp, dest) != 0) {
            const int e = errno ? errno : EIO;
            unstage(files + i, nfiles - i);
            if (i == 0) drop_new_dirs(uid, id, areas, had);   /* nichts ersetzt: auch keine leeren Ordner */
            FAIL(e, T("Das Zurückspielen wurde nach %zu von %zu Dateien unterbrochen: %s ließ sich nicht an seinen Platz setzen (%s). Der Stand davor liegt in der Sicherung vor dem Zurückspielen."),
                 i, nfiles, files[i].rel, err_text(e));
        }
    }

    /* 7b: Dateien des Titels, die die Sicherung nicht hat, gehen (sonst sähe das Spiel ein Gemisch aus Sicherung und Stand davor).
     * Nur, wenn dieser Stand vorher gesichert wurde, nur reguläre Dateien unter den eigenen Ordnern des Titels in den
     * zurückgespielten Bereichen, und nichts, wenn sich ein Ordner nicht vollständig lesen lässt. */
    if (r->undo[0]) {
        unsigned removed = 0, kept_extra = 0;
        for (int ar = 0; ar < SV_AREAS; ar++) {
            if (!(areas & (1u << ar))) continue;
            char data[PATH_MAX], meta[PATH_MAX], rd[SV_REL_MAX], rm[SV_REL_MAX];
            title_dirs(uid, ar, id, data, sizeof(data), meta, sizeof(meta));
            snprintf(rd, sizeof(rd), "home/%s/%s/%s", uid, k_area[ar].data, id);
            snprintf(rm, sizeof(rm), "home/%s/%s/%s", uid, k_area[ar].meta, id);
            flist_t now = {0};
            add_tree(&now, data, rd);
            add_tree(&now, meta, rm);
            if (now.err) { free(now.v); kept_extra++; continue; }
            for (size_t k = 0; k < now.n; k++) {
                int known = 0;
                for (size_t i = 0; i < nfiles && !known; i++) known = !strcmp(files[i].rel, now.v[k].rel);
                if (known) continue;
                char path[PATH_MAX];
                console_path(now.v[k].rel, path, sizeof(path));
                if (unlink(path) == 0) removed++;
                else kept_extra++;
            }
            free(now.v);
        }
        if (removed) {
            char t[300];
            snprintf(t, sizeof(t), T("%u Datei(en), die es in der Sicherung nicht gab, wurden entfernt; sie liegen in der Sicherung vor dem Zurückspielen."), removed);
            note_add(r, t);
        }
        if (kept_extra) {   /* dann ist die Konsole nicht genau die Sicherung: gesagt, nicht verschwiegen */
            char t[400];
            snprintf(t, sizeof(t), T("Achtung: Bei %u Datei(en) oder Ordnern, die es in der Sicherung nicht gab, ließ sich das Entfernen nicht abschließen; sie liegen noch neben dem zurückgespielten Stand."), kept_extra);
            note_add(r, t);
        }
    }

    /* 8: was jetzt auf der Konsole ist, gleicht der Sicherung */
    job_phase(r, N_("Ergebnis prüfen"), total);
    for (size_t i = 0; i < nfiles; i++) {
        char dest[PATH_MAX];
        console_path(files[i].rel, dest, sizeof(dest));
        int fd = open(dest, O_RDONLY);
        uint8_t sha[32];
        char derr[400];
        int bad = fd < 0;
        if (!bad) {
            drop_cache(fd);
            bad = digest_fd(r, fd, files[i].size, NULL, sha, 1, derr, sizeof(derr)) != 0;
            close(fd);
        }
        char hx[65] = "";
        if (!bad) { hex_of(sha, hx); bad = !hex_eq(hx, files[i].hex); }
        if (bad) FAIL(EIO, T("Nach dem Zurückspielen weicht %s von der Sicherung ab. Der Stand davor liegt in der Sicherung vor dem Zurückspielen."), files[i].rel);
    }
    r->ok_files = (unsigned)nfiles;
#undef FAIL
out:
    free(files);
    free(undo.files.v);
    cJSON_Delete(m);
    return rc;
}

/* ── Auflisten ── */

typedef struct { char name[64]; int d; } bname_t;

static int cmp_bname_newest_first(const void *x, const void *y) {
    const bname_t *a = x, *b = y;
    int c = strcmp(b->name, a->name);
    return c ? c : (a->d < b->d ? -1 : a->d > b->d ? 1 : 0);
}

static int cmp_backups_by_created(const void *x, const void *y) {
    cJSON *ca = cJSON_GetObjectItem(*(cJSON *const *)x, "created"), *cb = cJSON_GetObjectItem(*(cJSON *const *)y, "created");
    double a = cJSON_IsNumber(ca) ? ca->valuedouble : 0, b = cJSON_IsNumber(cb) ? cb->valuedouble : 0;
    return a < b ? 1 : a > b ? -1 : 0;
}

cJSON *saveraw_list(const char *const *bases, int nbases, unsigned *unfinished) {
    cJSON *arr = cJSON_CreateArray();
    if (unfinished) *unfinished = 0;
    if (!arr) return NULL;
    char mine[160];
    saveraw_console_id(mine, sizeof(mine));
    /* Die Ordner heißen nach ihrer UTC-Zeit: nach Namen sortiert ist nach Zeit sortiert; die manifest.json (bis Megabyte groß) wird
     * nur für die neuesten gelesen. Ordner mit der Marke (ein Strom-Aus mitten im Sichern) werden nur gezählt. */
    bname_t *bn = malloc(SV_NAMES_MAX * sizeof(*bn));
    unsigned nbn = 0;
    for (int d = 0; bn && d < nbases; d++) {
        char rootdir[PATH_MAX];
        snprintf(rootdir, sizeof(rootdir), "%s/%s", bases[d], SAVERAW_DIR);
        DIR *dp = opendir(rootdir);
        if (!dp) continue;
        struct dirent *e;
        while ((e = readdir(dp)) != NULL && nbn < SV_NAMES_MAX) {
            if (e->d_name[0] == '.' || strlen(e->d_name) >= sizeof(bn[0].name)) continue;
            snprintf(bn[nbn].name, sizeof(bn[nbn].name), "%s", e->d_name);
            bn[nbn].d = d;
            nbn++;
        }
        closedir(dp);
    }
    if (bn) qsort(bn, nbn, sizeof(*bn), cmp_bname_newest_first);
    cJSON *found[SV_MAX_BACKUPS];
    unsigned nfound = 0;
    for (unsigned i = 0; bn && i < nbn; i++) {
        char full[PATH_MAX];
        if (snprintf(full, sizeof(full), "%s/%s/%s", bases[bn[i].d], SAVERAW_DIR, bn[i].name) >= (int)sizeof(full)) continue;
        struct stat st;
        if (stat(full, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
        if (!backup_complete(full)) { if (unfinished) (*unfinished)++; continue; }
        if (nfound >= SV_MAX_BACKUPS) continue;
        cJSON *m = manifest_load(full);
        if (!m) continue;
        cJSON *b = cJSON_CreateObject();
        cJSON *cr = cJSON_GetObjectItem(m, "created");
        cJSON_AddNumberToObject(b, "created", cJSON_IsNumber(cr) ? cr->valuedouble : 0);
        cJSON_AddStringToObject(b, "path", full);
        cJSON_AddStringToObject(b, "name", bn[i].name);
        cJSON_AddNumberToObject(b, "loc", bn[i].d);
        cJSON *k = cJSON_GetObjectItem(m, "kind");
        cJSON_AddStringToObject(b, "kind", cJSON_IsString(k) ? k->valuestring : "backup");
        cJSON *by = cJSON_GetObjectItem(m, "bytes"), *fi = cJSON_GetObjectItem(m, "files");
        cJSON_AddNumberToObject(b, "bytes", cJSON_IsNumber(by) ? by->valuedouble : 0);
        cJSON_AddNumberToObject(b, "files", cJSON_IsNumber(fi) ? fi->valuedouble : 0);
        cJSON *cj = cJSON_GetObjectItem(m, "console"), *ap = cJSON_GetObjectItem(m, "app");
        cJSON_AddBoolToObject(b, "this_console", cJSON_IsString(cj) && !strcmp(cj->valuestring, mine));
        cJSON_AddStringToObject(b, "app", cJSON_IsString(ap) ? ap->valuestring : "");
        cJSON *bu = cJSON_AddArrayToObject(b, "users");
        cJSON *x;
        cJSON_ArrayForEach(x, cJSON_GetObjectItem(m, "users")) {
            cJSON *u = cJSON_GetObjectItem(x, "uid"), *nm = cJSON_GetObjectItem(x, "name");
            if (!cJSON_IsString(u)) continue;
            cJSON *uj = cJSON_CreateObject();
            cJSON_AddStringToObject(uj, "uid", u->valuestring);
            /* ProsperoEden immer mit seinem heutigen Namen (Sicherungen bis 2.6.77 nennen ihn anders) */
            cJSON_AddStringToObject(uj, "name", is_pe(u->valuestring) ? SV_PE_NAME : cJSON_IsString(nm) ? nm->valuestring : u->valuestring);
            cJSON_AddItemToArray(bu, uj);
        }
        cJSON *bt = cJSON_AddArrayToObject(b, "titles");
        cJSON_ArrayForEach(x, cJSON_GetObjectItem(m, "titles")) {
            cJSON *u = cJSON_GetObjectItem(x, "uid"), *tid = cJSON_GetObjectItem(x, "id");
            cJSON *nm = cJSON_GetObjectItem(x, "name"), *pl = cJSON_GetObjectItem(x, "platform"), *tb = cJSON_GetObjectItem(x, "bytes");
            if (!cJSON_IsString(u) || !cJSON_IsString(tid) || !saveraw_uid_ok(u->valuestring) || !saveraw_tid_ok(tid->valuestring)) continue;
            if (saves_title_is_app(tid->valuestring)) continue;   /* eine ältere Sicherung kann eine App enthalten: nicht angeboten */
            cJSON *tj = cJSON_CreateObject();
            cJSON_AddStringToObject(tj, "uid", u->valuestring);
            cJSON_AddStringToObject(tj, "id", tid->valuestring);
            char now_name[256];   /* der Name, wie er jetzt bekannt ist, sonst wie beim Sichern */
            saves_title_name(tid->valuestring, now_name, sizeof(now_name));
            cJSON_AddStringToObject(tj, "name", now_name[0] ? now_name : cJSON_IsString(nm) ? nm->valuestring : "");
            const int pe = is_pe(u->valuestring) && !strcmp(tid->valuestring, SV_PE_ID);   /* bis 2.6.77 Kennzeichen "Switch" */
            cJSON_AddStringToObject(tj, "platform", pe ? k_area[SV_PE_AREA].plat : cJSON_IsString(pl) ? pl->valuestring : "");
            cJSON_AddNumberToObject(tj, "bytes", cJSON_IsNumber(tb) ? tb->valuedouble : 0);
            cJSON_AddItemToArray(bt, tj);
        }
        cJSON_Delete(m);
        found[nfound++] = b;
    }
    free(bn);
    qsort(found, nfound, sizeof(found[0]), cmp_backups_by_created);
    for (unsigned i = 0; i < nfound; i++) cJSON_AddItemToArray(arr, found[i]);
    return arr;
}

/* ── ProsperoEden in der Liste der Spielstände ── */

int saveraw_pe_measure(uint64_t *bytes, unsigned *files, long long *mtime) {
    if (saveraw_title_area(SV_PE_UID, SV_PE_ID) != SV_PE_AREA) return 0;
    char data[PATH_MAX], meta[PATH_MAX];
    struct stat st;
    title_dirs(SV_PE_UID, SV_PE_AREA, SV_PE_ID, data, sizeof(data), meta, sizeof(meta));
    if (stat(data, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;
    flist_t l = {0};
    add_tree(&l, data, "pe");
    uint64_t b = 0;
    for (size_t i = 0; i < l.n; i++) b += l.v[i].size;
    if (bytes) *bytes = b;
    if (files) *files = (unsigned)l.n;
    if (mtime) *mtime = l.newest ? l.newest : (long long)st.st_mtime;
    free(l.v);
    return 1;
}

/* ── alle Titel ── */

unsigned saveraw_titles_all(saveraw_sel_t *out, unsigned max) {
    unsigned n = 0;
    DIR *hd = opendir(save_home());
    if (!hd) return 0;
    struct dirent *ue;
    unsigned users = 0;
    while ((ue = readdir(hd)) != NULL && users < 16) {
        if (!saveraw_uid_ok(ue->d_name)) continue;
        users++;
        for (int a = 0; a < 2; a++) {
            char dir[PATH_MAX];
            pfmt(dir, sizeof(dir), "%s/%s/%s", save_home(), ue->d_name, k_area[a].data);
            DIR *d = opendir(dir);
            if (!d) continue;
            struct dirent *e;
            while ((e = readdir(d)) != NULL) {
                if (!saveraw_tid_ok(e->d_name)) continue;
                char full[PATH_MAX];
                struct stat st;
                pfmt(full, sizeof(full), "%s/%s", dir, e->d_name);
                if (stat(full, &st) != 0 || !S_ISDIR(st.st_mode) || saves_title_is_app(e->d_name)) continue;
                if (n < max) {
                    pfmt(out[n].uid, sizeof(out[n].uid), "%s", ue->d_name);
                    pfmt(out[n].id, sizeof(out[n].id), "%s", e->d_name);
                    out[n].area = a;
                }
                n++;   /* mehr als max: der Aufrufer sagt es, nie still abgeschnitten */
            }
            closedir(d);
        }
    }
    closedir(hd);
    if (saveraw_title_area(SV_PE_UID, SV_PE_ID) == SV_PE_AREA) {   /* "alle" nimmt die Spielstände des Emulators mit */
        char data[PATH_MAX], meta[PATH_MAX];
        struct stat st;
        title_dirs(SV_PE_UID, SV_PE_AREA, SV_PE_ID, data, sizeof(data), meta, sizeof(meta));
        if (stat(data, &st) == 0 && S_ISDIR(st.st_mode)) {
            if (n < max) {
                pfmt(out[n].uid, sizeof(out[n].uid), "%s", SV_PE_UID);
                pfmt(out[n].id, sizeof(out[n].id), "%s", SV_PE_ID);
                out[n].area = SV_PE_AREA;
            }
            n++;
        }
    }
    return n;
}
