/* Nur für Tests: lässt readdir() in einem Ordner nach zwei Einträgen mit EIO abbrechen, wie ein Stick, der mitten im Lesen ausfällt.
 * Einbinden: test/host_build.sh <ausgabe> -Wl,--wrap=readdir test/readdir_fail.c
 * Schalten: in der Datei $USBFMT_READDIR_FAIL steht das Ende des Ordnerpfads (Datei fehlt oder ist leer: alles normal). */
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct dirent *__real_readdir(DIR *d);
struct dirent *__wrap_readdir(DIR *d);

static int should_fail(DIR *d) {
    const char *sw = getenv("USBFMT_READDIR_FAIL");
    FILE *f = sw ? fopen(sw, "r") : NULL;
    char want[512] = "", link[64], path[1024];
    if (!f) return 0;
    if (!fgets(want, sizeof(want), f)) want[0] = 0;
    fclose(f);
    want[strcspn(want, "\n")] = 0;
    snprintf(link, sizeof(link), "/proc/self/fd/%d", dirfd(d));
    const ssize_t n = readlink(link, path, sizeof(path) - 1);
    const size_t w = strlen(want);
    if (n <= 0 || !w || (size_t)n < w) return 0;
    path[n] = 0;
    return !strcmp(path + n - w, want);
}

struct dirent *__wrap_readdir(DIR *d) {
    static __thread DIR *last;
    static __thread int given;
    const int saved = errno;
    const int fail = should_fail(d);
    errno = saved;
    if (d != last) { last = d; given = 0; }
    struct dirent *e = NULL;
    if (!fail) return __real_readdir(d);
    while (given < 2 && (e = __real_readdir(d)) != NULL) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) return e;
        given++;
        return e;
    }
    errno = EIO;
    return NULL;
}
