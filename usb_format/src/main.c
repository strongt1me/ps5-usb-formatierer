/*
 * usb_format - formatiert USB-Sticks an der PS5 als exFAT (64 KB) oder FAT32.
 * Bedienung über Browser (http://<PS5-IP>:8190; ist der Port von einem anderen Programm belegt, der nächste freie bis
 * 8199) oder das Windows-Programm.
 */
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "i18n.h"
#include "platform.h"
#include "saves.h"
#include "server.h"
#include "webfull.h"

#define ENDS_LOG_MAX (16 * 1024)
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

static void stamp(time_t t, char *out, size_t n) {
    struct tm tm;
    snprintf(out, n, "?");
    if (localtime_r(&t, &tm)) strftime(out, n, "%Y-%m-%d %H:%M:%S", &tm);
}

/* Lag <datenordner>/running beim Start noch da, endete der letzte Lauf nicht sauber. Warum, steht danach als Zeile in
 * ends.log ("start  version  ended: ...  (noticed ...)"), die der Diagnose-Bericht zeigt:
 *  - Stopp-Befehl nach dem Start in quit.log: beim Beenden unterbrochen
 *  - andere Startzeit der PS5 und kleinere Prozessnummer: die PS5 wurde neu gestartet oder ausgeschaltet (sie zählt
 *    ab dem Start hoch; bei gleicher Startzeit ist der Zähler nur übergelaufen)
 *  - andere Startzeit, größere Prozessnummer: Neustart, Ruhemodus oder gestellte Uhr (FreeBSD verschiebt dann
 *    kern.boottime) - nicht zu trennen, die PS5 vergibt nach dem Start nur langsam neue Prozessnummern
 *  - gleiche Startzeit: abgestürzt oder von außen beendet (ein anderer Payload, Speichermangel)
 * Ohne Prozessnummer (running-Datei älterer Fassungen) entscheidet nur die Startzeit der PS5. */
static void note_last_end(void) {
    char path[256], run[160] = "", quit[400] = "", line[400];
    snprintf(path, sizeof(path), "%s/running", plat_data_dir());
    FILE *f = fopen(path, "r");
    if (!f) return;
    if (!fgets(run, sizeof(run), f)) run[0] = 0;
    fclose(f);
    run[strcspn(run, "\r\n")] = 0;
    if (strlen(run) < 19) return;
    snprintf(path, sizeof(path), "%s/quit.log", plat_data_dir());
    if ((f = fopen(path, "r"))) {
        while (fgets(line, sizeof(line), f)) snprintf(quit, sizeof(quit), "%s", line);
        fclose(f);
    }
    char *b = strstr(run, "  boot "), *p = strstr(run, "  pid ");
    long long was = b ? strtoll(b + 7, NULL, 10) : 0, now_boot = plat_boot_time();
    long old_pid = p ? strtol(p + 6, NULL, 10) : 0, pid = (long)getpid();
    if (b) *b = 0;   /* in ends.log nur "zeit  version" */
    if (p) *p = 0;
    int known = was && now_boot, moved = known && llabs(now_boot - was) > 120;
    struct tm st = {0};   /* running älterer Fassungen: Startzeit des Laufs gegen die Startzeit der PS5 */
    if (!was && now_boot && old_pid <= 0 && sscanf(run, "%d-%d-%d %d:%d:%d", &st.tm_year, &st.tm_mon, &st.tm_mday,
                                                     &st.tm_hour, &st.tm_min, &st.tm_sec) == 6) {
        st.tm_year -= 1900;
        st.tm_mon -= 1;
        st.tm_isdst = -1;
        time_t t = mktime(&st);
        if (t != (time_t)-1) { known = 1; moved = (long long)t + 120 < now_boot; }
    }
    const char *why;
    /* gleiche Uhr, gleiches Format: als Text vergleichbar. Echt später: in derselben Sekunde gestoppt und neu gestartet
     * (tools/ps5_deploy.py update), gehört der Befehl zum Lauf davor */
    if (strlen(quit) >= 19 && strncmp(quit, run, 19) > 0)
        why = "stop command, but did not finish";
    else if (old_pid > 0 && pid < old_pid && (moved || !known))   /* gleiche Startzeit: Zähler nur übergelaufen */
        why = "PS5 restarted or switched off";
    else if (moved)   /* größere Prozessnummer beweist nichts: die PS5 vergibt nach dem Start nur langsam neue */
        why = old_pid > 0 ? "PS5 restarted, switched off, in rest mode or its clock was set"
                          : "PS5 restarted, switched off or in rest mode";
    else if (old_pid > 0 || known)
        why = "crashed or killed (PS5 kept running)";
    else
        why = "unknown (no PS5 start time)";
    char now[32];
    stamp(time(NULL), now, sizeof(now));
    snprintf(path, sizeof(path), "%s/ends.log", plat_data_dir());
    struct stat sb;
    if (stat(path, &sb) == 0 && sb.st_size > ENDS_LOG_MAX) {
        char old[264];
        snprintf(old, sizeof(old), "%s.1", path);
        rename(path, old);
    }
    if ((f = fopen(path, "a"))) {
        fprintf(f, "%s  ended: %s  (noticed %s)\n", run, why, now);
        fclose(f);
    }
}

/* <datenordner>/running: liegt da, solange der Formatierer läuft (Startzeit, Version, Startzeit der PS5,
 * Prozessnummer). Ist sein Port zu und die Datei noch da, beendet er sich gerade oder ist abgestürzt - quit.log sagt,
 * welches (tools/ps5_deploy.py status); beim nächsten Start hält note_last_end() fest, wie er endete. */
static char g_started[32];   /* Startzeit dieses Laufs, wie in running */

static void mark_running(int on) {
    char path[256];
    snprintf(path, sizeof(path), "%s/running", plat_data_dir());
    if (!on) { unlink(path); return; }
    mkdir(plat_data_dir(), 0755);
    FILE *f = fopen(path, "w");
    if (!f) return;
    char when[32];
    stamp(time(NULL), when, sizeof(when));
    snprintf(g_started, sizeof(g_started), "%s", when);
    long long boot = plat_boot_time();
    if (boot) fprintf(f, "%s  %s  boot %lld  pid %ld\n", when, USBFMT_VERSION, boot, (long)getpid());
    else fprintf(f, "%s  %s  pid %ld\n", when, USBFMT_VERSION, (long)getpid());
    fclose(f);
}

/* Ein anderer Formatierer hat übernommen, während dieser nach dem Ruhemodus taub war. Der hat beim Start "crashed or killed" nach
 * ends.log geschrieben - dieser Lauf lief aber noch und endet erst jetzt, von selbst: dazuschreiben. */
static void note_gave_way(void) {
    char path[256], now[32];
    snprintf(path, sizeof(path), "%s/ends.log", plat_data_dir());
    stamp(time(NULL), now, sizeof(now));
    FILE *f = fopen(path, "a");
    if (!f) return;
    fprintf(f, "%s  %s  ended: still running, gave way to the newer start (port lost in rest mode)  (noticed %s)\n",
            g_started[0] ? g_started : "?", USBFMT_VERSION, now);
    fclose(f);
}

/* Wer hält den belegten Port? 1 = ein Formatierer (Kennzeile X-USB-Formatter, oder seine /api/info nennt "port" und
 * "version"), 0 = niemand mehr (gerade frei geworden, z. B. endet der vorige Lauf), -1 = ein anderes Programm oder
 * keine lesbare Antwort in 3 s */
static int port_owner(int port) {
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons((uint16_t)port);
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return -1;
    struct timeval tv = {3, 0};
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    if (connect(s, (struct sockaddr *)&sa, sizeof(sa)) != 0) {
        int refused = errno == ECONNREFUSED;
        close(s);
        return refused ? 0 : -1;
    }
    static const char req[] = "GET /api/info HTTP/1.0\r\nHost: 127.0.0.1\r\nConnection: close\r\n\r\n";
    char buf[2048];
    size_t got = 0;
    /* MSG_NOSIGNAL: läuft gerade ein Auftrag, kann savemnt.c SIGPIPE kurz wieder scharf geschaltet haben (reopen_listener) */
    if (send(s, req, sizeof(req) - 1, MSG_NOSIGNAL) == (ssize_t)(sizeof(req) - 1)) {
        ssize_t r;
        while (got + 1 < sizeof(buf) && (r = recv(s, buf + got, sizeof(buf) - 1 - got, 0)) > 0) got += (size_t)r;
    }
    close(s);
    if (got >= sizeof(buf)) got = sizeof(buf) - 1;   /* kann nicht vorkommen (recv liefert höchstens das Verlangte) */
    buf[got] = 0;
    if (strncmp(buf, "HTTP/1.", 7) != 0) return -1;
    /* an der Kennzeile erkennen (zur Sicherheit auch an der Content-Security-Policy oder an /api/info) - auch wenn er
     * gerade "zu viele Anfragen" (503) meldet, ist es ein Formatierer */
    if (strstr(buf, "X-USB-Formatter:") || strstr(buf, "connect-src 'self' https://api.github.com")) return 1;
    return strstr(buf, " 200 ") && strstr(buf, "\"port\":") && strstr(buf, "\"version\":") ? 1 : -1;
}

/* Port belegen: SERVER_PORT, ist der von einem anderen Programm belegt, der nächste freie bis SERVER_PORT_LAST.
 * Läuft unter einem davon schon ein Formatierer, startet kein zweiter. Socket oder -1 (Meldung in msg). */
static int listen_somewhere(char *msg, size_t n) {
    /* erst alle fragen: Läuft einer auf 8191, weil 8190 damals belegt war, und ist 8190 inzwischen frei, startete sonst
     * ein zweiter auf 8190 - zwei Formatierer an denselben Laufwerken */
    for (int port = SERVER_PORT; port <= SERVER_PORT_LAST; port++) {
        if (port_owner(port) > 0) {
            snprintf(msg, n, T("USB-Formatierer läuft schon (Port %d)"), port);
            return -1;
        }
    }
    for (int port = SERVER_PORT; port <= SERVER_PORT_LAST; port++) {
        for (int tries = 0; tries < 4; tries++) {
            int s = server_listen(port);
            if (s >= 0) {
                server_port = port;
                return s;
            }
            int who = port_owner(port);
            if (who > 0) {
                snprintf(msg, n, T("USB-Formatierer läuft schon (Port %d)"), port);
                return -1;
            }
            if (who < 0) break;    /* fremdes Programm: nächster Port */
            usleep(500 * 1000);    /* eben frei geworden: noch einmal derselbe */
        }
    }
    snprintf(msg, n, T("USB-Formatierer: Die Ports %d bis %d sind alle belegt"), SERVER_PORT, SERVER_PORT_LAST);
    return -1;
}

/* Nach dem Ruhemodus (oder einem Netzwerkwechsel) verwirft die PS5 den Socket, auf dem der Formatierer wartet. Ohne neuen
 * lief er taub weiter, und die Kachel startete einen zweiten (Slim, 18.12.2026). Am liebsten wieder derselbe Port. Läuft
 * inzwischen ein anderer Formatierer, endet dieser hier: -1. Mitten in einem Auftrag erst, wenn der fertig ist. */
static volatile sig_atomic_t g_stopped;
static int g_gave_way;   /* reopen_listener hat einem anderen Formatierer Platz gemacht: "running" gehört ihm */
static int reopen_listener(void) {
    int err = 0;   /* warum sich der Port zuletzt nicht öffnen ließ (errno von server_socket) */
    for (int round = 0; !g_stopped; round++) {
        int other = 0;
        for (int port = SERVER_PORT; port <= SERVER_PORT_LAST && !other; port++) other = port_owner(port) > 0;
        if (!other) {
            /* Wie listen_somewhere: Lässt sich der Port nicht binden, erst fragen, wer ihn hat. Ein Formatierer, der ihn eben
             * genommen hat (die Kachel startete ihn, während dieser taub war), zählt wie oben. Ausweichen nur vor einem fremden
             * Programm - sonst liefen zwei Formatierer nebeneinander, auf 8190 und 8191, an denselben Laufwerken. */
            int s = server_socket(server_port);
            if (s >= 0) return s;
            err = errno;
            const int who = port_owner(server_port);
            if (who > 0) other = 1;
            else if (who < 0) {
                for (int port = SERVER_PORT; port <= SERVER_PORT_LAST && !other; port++) {
                    if (port == server_port || port_owner(port) != 0 || (s = server_socket(port)) < 0) continue;
                    for (int p = SERVER_PORT; p <= SERVER_PORT_LAST && !other; p++)   /* derweil einer gestartet? */
                        other = p != port && port_owner(p) > 0;
                    if (!other) {
                        server_port = port;
                        return s;
                    }
                    close(s);
                }
            }
        }
        if (other && !server_job_running()) {
            printf("[usbfmt] %s\n", "Ein anderer Formatierer hat inzwischen übernommen - dieser endet.");   /* nicht übersetzt */
            fflush(stdout);
            g_gave_way = 1;
            return -1;
        }
        if (round % 30 == 0) {
            if (other) printf("[usbfmt] Ein anderer Formatierer hat übernommen - dieser endet, sobald sein Auftrag fertig ist\n");   /* nicht übersetzt */
            else printf("[usbfmt] Port %d lässt sich noch nicht wieder öffnen (Fehler %d) - neuer Versuch\n", server_port, err);   /* nicht übersetzt */
            fflush(stdout);
        }
        sleep(1);
    }
    return -1;
}

/* SIGTERM/SIGINT: Das Menü der PS5 endet mit einem Programm, das es gerade festhält (webfull.c, einige Millisekunden lang). Deshalb
 * nur den Server beenden und in main() darauf warten. Ein zweites Signal beendet sofort, außer das Menü steht gerade. */
static void on_stop(int sig) {
    if (g_stopped) {
        webfull_forbid();   /* erst verbieten, dann fragen: sonst nähme es ein anderer Thread genau dazwischen */
        if (!webfull_held()) {
            signal(sig, SIG_DFL);
            raise(sig);
        }
        return;
    }
    g_stopped = 1;
    server_stop();
}

int main(void) {
    char ip[64], msg[320];
    int s;

    signal(SIGPIPE, SIG_IGN);
    /* zur Sicherheit: ein unbekannter Systemaufruf (Bereitschaftsabfrage von kstuff, platform_ps5.c) darf den Server
     * nie beenden - FreeBSD kürzt die Nummer zwar auf 32 Bit, ein anderer Kernel schickte sonst SIGSYS */
    signal(SIGSYS, SIG_IGN);
    /* Meldungen in der Systemsprache der PS5, gibt es sie nicht: Englisch (eine in der App gewählte setzt server_listen) */
    i18n_default(plat_system_lang());

    if ((s = listen_somewhere(msg, sizeof(msg))) < 0) {
        printf("%s\n", msg);
        plat_notify(msg);
        return 1;
    }

    plat_local_ip(ip, sizeof(ip));
    snprintf(msg, sizeof(msg), T("USB-Formatierer bereit: http://%s:%d"), ip, server_port);
    printf("%s\n", msg);
    fflush(stdout);
    plat_notify(msg);
    note_last_end();
    {   /* ein Tausch von Spielständen, den ein abgebrochener Lauf nicht beendet hat, zu Ende bringen oder zurücknehmen; dann aufräumen */
        char rep[600];
        if (saves_import_recover(rep, sizeof(rep)) != 0 && rep[0]) {
            printf("%s\n", rep);
            fflush(stdout);
            plat_notify(rep);
        }
        (void)saves_cleanup_stale();
        saves_housekeeping();
    }
    mark_running(1);

    signal(SIGTERM, on_stop);
    signal(SIGINT, on_stop);
    const int replaced = server_serve(s, reopen_listener);
    webfull_shutdown();      /* vor jedem weiteren Schritt: das Menü der PS5 muss frei laufen, wenn der Prozess endet */
    /* Endete der Prozess mitten im Ein- oder Aushängen eines Spielstands, behielte er die fremde Kennung und, wenn er sie umstellen
     * musste, ein Wurzelverzeichnis ohne eigenen Verweis. Das dauert Sekunden; hängt der Dienst, geht es nach 30 s trotzdem weiter */
    (void)plat_identity_hold(30 * 1000);
    if (g_stopped) return 0; /* von außen beendet: "running" bleibt liegen, der nächste Start hält es fest (note_last_end) */
    if (replaced || g_gave_way) {   /* "running" gehört jetzt dem anderen Formatierer - auch wenn derweil /api/quit kam */
        note_gave_way();
        return 0;
    }
    mark_running(0);
    server_quit_message(msg, sizeof(msg));
    plat_notify(msg);
    return 0;
}
