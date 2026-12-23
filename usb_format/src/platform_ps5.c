/* PS5: USB-Massenspeicher sind /dev/daN (umass/CAM), Partitionen /dev/daNsM bzw. /dev/daNpM. */
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/disk.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <dev/usb/usb.h>
#include <dev/usb/usb_ioctl.h>

#include <ps5/kernel.h>
#include <ps5/nid.h>

#include "extfs.h"
#include "fsdetect.h"
#include "geom_xml.h"
#include "i18n.h"
#include "platform.h"
#include "platform_ps5.h"
#include "smpapi.h"

#define DATA_DIR "/data/usb_format"
#define TOOL_DIR DATA_DIR "/bin"

/* mkntfs (ntfs-3g) und mke2fs (e2fsprogs), für die PS5 übersetzt (tools/build_fstools.sh), werden eingebettet
 * und bei Bedarf nach TOOL_DIR geschrieben. Sie laufen über den ELF-Loader als eigener Prozess: Bei Fehlern
 * beenden sie sich mit exit(), was den Formatierer sonst mitreißen würde. */
__asm__(".section .rodata\n"
        ".global tool_mkntfs\n"
        "tool_mkntfs:\n"
        ".incbin \"tools/bin/mkntfs.elf\"\n"
        ".global tool_mkntfs_end\n"
        "tool_mkntfs_end:\n"
        ".global tool_mke2fs\n"
        "tool_mke2fs:\n"
        ".incbin \"tools/bin/mke2fs.elf\"\n"
        ".global tool_mke2fs_end\n"
        "tool_mke2fs_end:\n"
        ".previous\n");
extern const unsigned char tool_mkntfs[], tool_mkntfs_end[], tool_mke2fs[], tool_mke2fs_end[];

#define LOADER_PORT 9021

typedef struct {
    char useless1[45];
    char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

void plat_notify(const char *msg) {
    notify_request_t req;
    memset(&req, 0, sizeof(req));
    strncpy(req.message, msg, sizeof(req.message) - 1);
    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

void plat_throttle(void) {}

const char *plat_data_dir(void) { return DATA_DIR; }

const char *plat_sandbox_dir(void) { return "/mnt/sandbox"; }

/* Jeder Zugriff des SDK auf den Kernel (kernel_*): platform_ps5.h */
static pthread_mutex_t g_kernel_lock = PTHREAD_MUTEX_INITIALIZER;
void plat_kernel_lock(void) { pthread_mutex_lock(&g_kernel_lock); }
void plat_kernel_unlock(void) { pthread_mutex_unlock(&g_kernel_lock); }

void plat_fw_version(char *out, size_t n) {
    plat_kernel_lock();
    const uint32_t v = kernel_get_fw_version();   /* 0x09000000 = 9.00 */
    plat_kernel_unlock();
    if (v) snprintf(out, n, "%x.%02x", (unsigned)((v >> 24) & 0xff), (unsigned)((v >> 16) & 0xff));
    else if (n) out[0] = 0;
}

int plat_path_fat32(const char *path) {
    struct statfs sf;
    return statfs(path, &sf) == 0 && strstr(sf.f_fstypename, "msdos") != NULL;
}

/* wie das PS5 Cooling Center (sysinfo.c): fest aus libkernel_sys gebunden */
int sceKernelGetHwModelName(char *out);
int sceKernelGetHwSerialNumber(char *out);

void plat_console_info(char *model, size_t mn, char *masked, size_t sn) {
    char m[256] = {0}, s[256] = {0};
    if (sceKernelGetHwModelName(m) == 0 && m[0]) snprintf(model, mn, "%.127s", m);   /* das Cooling Center hält 128 Byte */
    else snprintf(model, mn, "PlayStation 5");
    if (sn) masked[0] = 0;
    if (sceKernelGetHwSerialNumber(s) == 0 && s[0]) {
        const size_t n = strlen(s);
        snprintf(masked, sn, "\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2%s", n > 4 ? s + n - 4 : s);   /* "••••" + Ende */
    }
}

int plat_path_drive_present(const char *path) {
    if (!path || (strncmp(path, "/mnt/usb", 8) && strncmp(path, "/mnt/ext", 8))) return 1;
    const char *e = strchr(path + 5, '/');
    const size_t l = e ? (size_t)(e - path) : strlen(path);
    char mnt[32];
    if (l >= sizeof(mnt)) return 0;
    memcpy(mnt, path, l);
    mnt[l] = 0;
    struct statfs sf;
    return statfs(mnt, &sf) == 0 && !strcmp(sf.f_mntonname, mnt);
}

/* Symbol aus einer Sony-Bibliothek suchen statt fest binden: Fehlt eines unter dem erwarteten Namen, bricht der
 * Lader sonst schon vor main() ab und der Payload stirbt ohne Meldung. Die Bibliothek bleibt gelinkt (geladen),
 * gesucht wird zur Laufzeit auf vier Wegen (wie im PS5 Temperatur Studio, dynsym.c). */
static void *dynsym(const char *module, const char *symbol) {
    void *mod = dlopen(module, RTLD_LAZY);  /* bereits geladen -> liefert nur das Handle */
    void *addr = mod ? dlsym(mod, symbol) : NULL;
    if (addr) return addr;

    pid_t pid = getpid();
    uint32_t handle = 0;
    char nid[12];
    nid_encode(symbol, nid);
    plat_kernel_lock();
    kernel_dynlib_handle(pid, module, &handle);
    intptr_t found = handle ? kernel_dynlib_dlsym(pid, handle, symbol) : 0;
    if (handle && found <= 0) found = kernel_dynlib_resolve(pid, handle, nid);
    plat_kernel_unlock();
    return found > 0 ? (void *)found : NULL;
}

void *plat_dynsym(const char *module, const char *symbol) { return dynsym(module, symbol); }

const char *plat_saves_dir(void) { return "/user/home"; }

const char *plat_sys_data_dir(void) { return "/system_data"; }

const char *plat_prosperoeden_dir(void) { return "/data/prosperoeden"; }

/* Benutzerkonten in der Registry (wie im PS5 Cooling Center, account.c): Platz 1..16, Schlüssel = (Platz-1)*65536 + Basis */
#define REG_ACCOUNT_NAME(s) ((s) - 1) * 65536 + 125829632
#define REG_ACCOUNT_ID(s)   ((s) - 1) * 65536 + 125830400

int plat_account_id(const char *username, uint64_t *id) {
    typedef int (*fn_str_t)(int, char *, size_t);
    typedef int (*fn_bin_t)(int, void *, size_t);
    fn_str_t get_str = (fn_str_t)dynsym("libSceRegMgr.sprx", "sceRegMgrGetStr");
    fn_bin_t get_bin = (fn_bin_t)dynsym("libSceRegMgr.sprx", "sceRegMgrGetBin");
    if (!get_str || !get_bin || !username || !username[0]) return -1;
    for (int slot = 1; slot <= 16; slot++) {
        char name[32];
        memset(name, 0, sizeof(name));
        if (get_str(REG_ACCOUNT_NAME(slot), name, sizeof(name)) != 0 || !name[0]) continue;
        name[sizeof(name) - 1] = 0;
        if (strcmp(name, username)) continue;
        uint64_t v = 0;
        if (get_bin(REG_ACCOUNT_ID(slot), &v, sizeof(v)) != 0) return -1;
        *id = v;
        return 0;
    }
    return -1;
}

/* Kennung des Spielstand-Dienstes (wie im PS5 Cooling Center, platform.c: ps5tm_platform_escalate_as) - hier wird der
 * vorige Stand gemerkt und danach genau wiederhergestellt, denn der Formatierer hat sonst keine eigene Kennung. */
static pthread_mutex_t g_svc_lock = PTHREAD_MUTEX_INITIALIZER;
static struct {
    uint64_t authid;
    uint8_t  caps[16], attrs[32];
    uid_t    uid, ruid, svuid;
    gid_t    rgid, svgid;
    intptr_t rootdir, jaildir;
} g_svc_old;

int plat_identity_trylock(void) { return pthread_mutex_trylock(&g_svc_lock) == 0; }
void plat_identity_unlock(void) { pthread_mutex_unlock(&g_svc_lock); }
int plat_identity_hold(int wait_ms) {
    for (int t = 0; !plat_identity_trylock(); t += 20) {
        if (t >= wait_ms) return 0;
        usleep(20 * 1000);
    }
    return 1;
}

/* unter plat_kernel_lock */
static void svc_restore(pid_t pid) {
    kernel_set_ucred_authid(pid, g_svc_old.authid);
    kernel_set_ucred_caps(pid, g_svc_old.caps);
    kernel_set_ucred_attrs(pid, g_svc_old.attrs);
    kernel_set_ucred_uid(pid, g_svc_old.uid);
    kernel_set_ucred_ruid(pid, g_svc_old.ruid);
    kernel_set_ucred_svuid(pid, g_svc_old.svuid);
    kernel_set_ucred_rgid(pid, g_svc_old.rgid);
    kernel_set_ucred_svgid(pid, g_svc_old.svgid);
    if (g_svc_old.rootdir) kernel_set_proc_rootdir(pid, g_svc_old.rootdir);
    if (g_svc_old.jaildir) kernel_set_proc_jaildir(pid, g_svc_old.jaildir);
}

/* unter beiden Sperren; -1 = alles wieder wie vorher */
static int svc_take(pid_t pid, uint64_t authid) {
    if (!kernel_get_proc_ucred(pid)) return -1;
    g_svc_old.authid = kernel_get_ucred_authid(pid);
    if (kernel_get_ucred_caps(pid, g_svc_old.caps) != 0 || kernel_get_ucred_attrs(pid, g_svc_old.attrs) != 0) return -1;
    g_svc_old.uid = kernel_get_ucred_uid(pid);
    g_svc_old.ruid = kernel_get_ucred_ruid(pid);
    g_svc_old.svuid = kernel_get_ucred_svuid(pid);
    g_svc_old.rgid = kernel_get_ucred_rgid(pid);
    g_svc_old.svgid = kernel_get_ucred_svgid(pid);
    g_svc_old.rootdir = kernel_get_proc_rootdir(pid);
    g_svc_old.jaildir = kernel_get_proc_jaildir(pid);
    int rc = 0;
    if (kernel_set_ucred_uid(pid, 0) != 0) rc = -1;
    if (kernel_set_ucred_ruid(pid, 0) != 0) rc = -1;
    if (kernel_set_ucred_svuid(pid, 0) != 0) rc = -1;
    if (kernel_set_ucred_rgid(pid, 0) != 0) rc = -1;
    if (kernel_set_ucred_svgid(pid, 0) != 0) rc = -1;
    const intptr_t rootvnode = kernel_get_root_vnode();
    if (rootvnode) {
        /* Der Kernel gibt beim Programmende für jedes der beiden Felder, das nicht leer ist, einen Verweis zurück; geschrieben wird hier
         * aber ohne einen zu nehmen. Deshalb jaildir leeren ("kein Jail", wie elfldr) statt die Wurzel einzutragen: Vorher war es leer,
         * svc_restore ließ die Wurzel stehen, und am Ende fehlte ihr ein Verweis. rootdir nur ändern, wenn es eine andere ist */
        if (g_svc_old.rootdir && g_svc_old.rootdir != rootvnode && kernel_set_proc_rootdir(pid, rootvnode) != 0) rc = -1;
        if (kernel_set_proc_jaildir(pid, 0) != 0) rc = -1;
    }
    if (kernel_set_ucred_authid(pid, authid) != 0) rc = -1;
    uint8_t caps[16];
    memset(caps, 0xff, sizeof(caps));
    if (kernel_set_ucred_caps(pid, caps) != 0) rc = -1;
    uint8_t attrs[32];   /* cr_sceAttr[0] = 0x80: das Merkmal für hohe Rechte; der Rest ausdrücklich 0 */
    memset(attrs, 0, sizeof(attrs));
    attrs[0] = 0x80;
    if (kernel_set_ucred_attrs(pid, attrs) != 0) rc = -1;
    if (rc != 0) svc_restore(pid);
    return rc;
}

int plat_save_service_enter(uint64_t authid) {
    pthread_mutex_lock(&g_svc_lock);
    plat_kernel_lock();
    const int rc = svc_take(getpid(), authid);
    plat_kernel_unlock();
    if (rc != 0) pthread_mutex_unlock(&g_svc_lock);
    return rc;
}

void plat_save_service_leave(void) {
    plat_kernel_lock();
    svc_restore(getpid());
    plat_kernel_unlock();
    pthread_mutex_unlock(&g_svc_lock);
}

/* Systemsprache (Einstellungen > Sprache): SCE_SYSTEM_SERVICE_PARAM_ID_LANG = 1, Werte nach Sony-Tabelle -
 * 1/18 Englisch (US/GB), 2/22 Französisch (FR/CA), 3/20 Spanisch (ES/Lateinamerika), 4 Deutsch, 5 Italienisch */
int plat_system_lang(void) {
    typedef int (*fn_param_t)(int, int *);
    typedef int (*fn_usinit_t)(void *);
    fn_usinit_t init = (fn_usinit_t)dynsym("libSceUserService.sprx", "sceUserServiceInitialize");
    if (init) init(NULL);   /* wie vor dem Browser (plat_open_browser); ein zweiter Aufruf schadet nicht */
    fn_param_t get = (fn_param_t)dynsym("libSceSystemService.sprx", "sceSystemServiceParamGetInt");
    int v = -1;
    if (!get || get(1, &v) != 0) return -1;
    switch (v) {
    case 4: return LANG_DE;
    case 1: case 18: return LANG_EN;
    case 5: return LANG_IT;
    case 3: case 20: return LANG_ES;
    case 2: case 22: return LANG_FR;
    default: return -1;
    }
}

/* Startzeit der PS5. FreeBSD verschiebt sie, wenn die Uhr gestellt wird (auch nach dem Ruhemodus) */
long long plat_boot_time(void) {
    struct timeval tv;
    size_t len = sizeof(tv);
    if (sysctlbyname("kern.boottime", &tv, &len, NULL, 0) != 0 || len != sizeof(tv)) return 0;
    return (long long)tv.tv_sec;
}

int plat_open_browser(const char *url, char *err, size_t errlen) {
    typedef int (*fn_usinit_t)(void *);
    typedef int (*fn_browser_t)(const char *, void *);
    static int user_ready;
    static pthread_mutex_t open_lock = PTHREAD_MUTEX_INITIALIZER;   /* Anfragen laufen parallel */

    fn_browser_t browser = (fn_browser_t)dynsym("libSceSystemService.sprx", "sceSystemServiceLaunchWebBrowser");
    if (!browser) {
        snprintf(err, errlen, "%s", T("sceSystemServiceLaunchWebBrowser nicht gefunden"));
        return -1;
    }
    pthread_mutex_lock(&open_lock);
    if (!user_ready) {
        fn_usinit_t init = (fn_usinit_t)dynsym("libSceUserService.sprx", "sceUserServiceInitialize");
        if (init) init(NULL);
        user_ready = 1;
    }
    int rc = browser(url, NULL);
    pthread_mutex_unlock(&open_lock);
    if (rc != 0) {
        snprintf(err, errlen, T("Browser ließ sich nicht öffnen (0x%08x)"), (unsigned)rc);
        return -1;
    }
    return 0;
}

/* Browser schließen wie das PS5 Cooling Center (○ lang gedrückt): Die Shell holt den Startbildschirm nach vorn wie die
 * PS-Taste und schließt dabei den Browser. window.close(), history.back() und sceSystemServiceNavigateToGoHome wirken
 * dort nicht (PS5-Tests 12/2026). libSceShellUIUtil ist über eine Attrappe gelinkt (Makefile, src/stubs), gesucht wird
 * wie üblich per dynsym. Der Aufruf läuft im Hintergrund: Die Shell kann sich Zeit lassen, die Antwort an den Browser
 * soll vorher hinaus. */
typedef struct {
    unsigned int size;
    uint32_t user_id;
} shellui_uri_param_t;
typedef int (*fn_shellui_init_t)(void);
typedef int (*fn_shellui_uri_t)(const char *, shellui_uri_param_t *);
static pthread_mutex_t close_lock = PTHREAD_MUTEX_INITIALIZER;
static unsigned g_close_gen;   /* Nummer des laufenden Aufrufs, 0 = keiner */
static time_t g_close_at;      /* dessen Start (monotone Uhr); hängt die Shell, gilt er nach 10 s als vorbei */

/* Aufruf gen ist fertig - ein abgelöster, der erst spät zurückkommt, gibt den neueren nicht frei */
static void close_done(unsigned gen) {
    pthread_mutex_lock(&close_lock);
    if (g_close_gen == gen) g_close_gen = 0;
    pthread_mutex_unlock(&close_lock);
}

static time_t mono_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec;
}

/* Link an das Menü der Konsole im Namen von Benutzer uid; Rückgabe des Menüs (0 = angenommen) */
static int shellui_launch(const char *uri, uint32_t uid) {
    static int state;   /* 0 = noch nicht vorbereitet, 1 = läuft gerade, 2 = fertig */
    fn_shellui_init_t init = (fn_shellui_init_t)dynsym("libSceShellUIUtil.sprx", "sceShellUIUtilInitialize");
    fn_shellui_uri_t launch = (fn_shellui_uri_t)dynsym("libSceShellUIUtil.sprx", "sceShellUIUtilLaunchByUri");
    int none = 0;
    if (init && __atomic_compare_exchange_n(&state, &none, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        int rc = init();
        if (rc != 0) printf("[usbfmt] sceShellUIUtilInitialize: 0x%08x\n", (unsigned)rc);
        __atomic_store_n(&state, 2, __ATOMIC_RELEASE);
    } else if (init) {   /* ein anderer Aufruf bereitet gerade vor: darauf warten, hängt er, nicht länger als 2 s */
        for (int i = 0; i < 200 && __atomic_load_n(&state, __ATOMIC_ACQUIRE) != 2; i++) usleep(10 * 1000);
    }
    shellui_uri_param_t prm = { sizeof(prm), uid };
    return launch ? launch(uri, &prm) : -1;
}

/* der Benutzer im Vordergrund, sonst der zuerst angemeldete; <= 0 = keiner */
static int active_user(void) {
    typedef int (*fn_usinit_t)(void *);
    typedef int (*fn_user_t)(int *);
    fn_usinit_t usinit = (fn_usinit_t)dynsym("libSceUserService.sprx", "sceUserServiceInitialize");
    if (usinit) usinit(NULL);   /* ein zweiter Aufruf schadet nicht (plat_system_lang) */
    int uid = -1;
    fn_user_t fg = (fn_user_t)dynsym("libSceUserService.sprx", "sceUserServiceGetForegroundUser");
    if (!fg || fg(&uid) != 0 || uid <= 0) {
        fn_user_t first = (fn_user_t)dynsym("libSceUserService.sprx", "sceUserServiceGetInitialUser");
        if (!first || first(&uid) != 0) uid = -1;
    }
    return uid;
}

int plat_open_link(const char *uri) {
    const int uid = active_user();
    if (uid <= 0) return -1;
    const int rc = shellui_launch(uri, (uint32_t)uid);
    if (rc != 0) printf("[usbfmt] ShellUI link: 0x%08x\n", (unsigned)rc);
    return rc == 0 ? 0 : -1;
}

static void *close_browser_thread(void *arg) {
    uint64_t a = (uint64_t)(uintptr_t)arg;   /* Aufrufnummer << 32 | Benutzer */
    uint32_t uid = (uint32_t)a;
    unsigned gen = (unsigned)(a >> 32);
    usleep(200 * 1000);
    int rc = shellui_launch("pshomeui:navigateToHome?bootCondition=psButton", uid);
    printf("[usbfmt] Browser schliessen (Startbildschirm, Benutzer 0x%08x): 0x%08x\n", (unsigned)uid, (unsigned)rc);
    fflush(stdout);
    close_done(gen);
    return NULL;
}

int plat_close_browser(char *err, size_t errlen) {
    if (!dynsym("libSceShellUIUtil.sprx", "sceShellUIUtilLaunchByUri")) {
        snprintf(err, errlen, "%s", T("Der Browser lässt sich auf dieser PS5 nicht schließen – bitte über die PS-Taste."));
        return -1;
    }
    const int uid = active_user();
    if (uid <= 0) {
        snprintf(err, errlen, "%s", T("Der Browser lässt sich gerade nicht schließen – bitte über die PS-Taste."));
        return -1;
    }
    static unsigned next_gen;
    unsigned gen = 0;
    pthread_mutex_lock(&close_lock);
    time_t now = mono_sec();
    int busy = g_close_gen && now - g_close_at < 10;
    if (!busy) {
        if (!++next_gen) next_gen = 1;
        gen = g_close_gen = next_gen;
        g_close_at = now;
    }
    pthread_mutex_unlock(&close_lock);
    if (busy) return 0;   /* läuft schon */
    pthread_t t;
    uint64_t arg = (uint64_t)gen << 32 | (uint32_t)uid;
    if (pthread_create(&t, NULL, close_browser_thread, (void *)(uintptr_t)arg) != 0) {
        close_done(gen);
        snprintf(err, errlen, "%s", T("Der Browser lässt sich gerade nicht schließen – bitte über die PS-Taste."));
        return -1;
    }
    pthread_detach(t);
    return 0;
}

static int is_whole_disk(const char *n) {
    if (strncmp(n, "da", 2) != 0 || !n[2]) return 0;
    for (n += 2; *n; n++)
        if (*n < '0' || *n > '9') return 0;
    return 1;
}

/* "/dev/da0s1" gehört zu "da0", "/dev/da10" nicht */
static int belongs_to(const char *from, const char *dev) {
    size_t n = strlen(dev);
    if (strncmp(from, "/dev/", 5) != 0) return 0;
    from += 5;
    if (strncmp(from, dev, n) != 0) return 0;
    return from[n] == '\0' || from[n] == 's' || from[n] == 'p';
}

/* Hersteller/Modell aus GEOM (kern.geom.confxml, Klasse DISK, Feld <descr>).
 * Der da-Treiber füllt es aus der SCSI-Inquiry; das Laufwerk selbst wird dafür nicht angesprochen. */
static void fill_models(usbdev_t *devs, int n) {
    size_t len = 0;
    if (n <= 0 || sysctlbyname("kern.geom.confxml", NULL, &len, NULL, 0) != 0 || !len) return;
    len += 8192;  /* kann zwischen den beiden Aufrufen wachsen */
    char *xml = malloc(len + 1);
    if (!xml) return;
    if (sysctlbyname("kern.geom.confxml", xml, &len, NULL, 0) == 0) {
        xml[len] = 0;
        for (int i = 0; i < n; i++) {
            geom_disk_descr(xml, devs[i].name, devs[i].model, sizeof(devs[i].model));
            geom_disk_ident(xml, devs[i].name, devs[i].ident, sizeof(devs[i].ident));
        }
    }
    free(xml);
}

/* Eingebundene Dateisysteme mit eigenem Puffer (getmntinfo() teilt einen statischen - nicht thread-sicher,
 * und Bibliothek-Suche, Aufträge und Anfragen fragen gleichzeitig). Aufrufer gibt *out frei. */
static int mounts_get(struct statfs **out) {
    *out = NULL;
    for (int tries = 0; tries < 3; tries++) {
        int n = getfsstat(NULL, 0, MNT_NOWAIT);
        if (n <= 0) return 0;
        n += 4;
        struct statfs *buf = calloc((size_t)n, sizeof(*buf));
        if (!buf) return 0;
        int got = getfsstat(buf, (long)((size_t)n * sizeof(*buf)), MNT_NOWAIT);
        if (got >= 0 && got < n) { *out = buf; return got; }
        free(buf);   /* inzwischen mehr geworden: neu zählen */
    }
    return 0;
}

/* FNV-1a über beide Texte; die Summe über alle Einträge hängt nicht von deren Reihenfolge ab */
static uint32_t sig_of(const char *a, const char *b) {
    uint32_t h = 2166136261u;
    for (; *a; a++) h = (h ^ (unsigned char)*a) * 16777619u;
    h = (h ^ '|') * 16777619u;
    for (; *b; b++) h = (h ^ (unsigned char)*b) * 16777619u;
    return h;
}

uint32_t plat_drives_sig(void) {
    uint32_t sum = 0;
    struct statfs *mnt = NULL;
    int n = mounts_get(&mnt);
    for (int i = 0; i < n; i++)
        if (!strncmp(mnt[i].f_mntonname, "/mnt/usb", 8) || !strncmp(mnt[i].f_mntonname, "/mnt/ext", 8))
            sum += sig_of(mnt[i].f_mntfromname, mnt[i].f_mntonname);
    free(mnt);
    DIR *dir = opendir("/dev");   /* auch Laufwerke, die die PS5 nicht einbindet (z. B. NTFS), samt Partitionen (da1s1) */
    struct dirent *e;
    while (dir && (e = readdir(dir)))
        if (e->d_name[0] == 'd' && e->d_name[1] == 'a' && e->d_name[2] >= '0' && e->d_name[2] <= '9') sum += sig_of(e->d_name, "");
    if (dir) closedir(dir);
    return sum;
}

int plat_scan(usbdev_t *out, int max) {
    struct statfs *mnt = NULL;
    int nmnt = mounts_get(&mnt);
    DIR *dir = opendir("/dev");
    struct dirent *e;
    int n = 0;

    if (!dir) { free(mnt); return -1; }
    while ((e = readdir(dir)) && n < max) {
        if (!is_whole_disk(e->d_name)) continue;

        usbdev_t *d = &out[n];
        memset(d, 0, sizeof(*d));
        snprintf(d->name, sizeof(d->name), "%s", e->d_name);
        snprintf(d->path, sizeof(d->path), "/dev/%s", e->d_name);

        int fd = open(d->path, O_RDONLY);
        if (fd < 0) continue;
        off_t media = 0;
        u_int sector = 0;
        int ok = ioctl(fd, DIOCGMEDIASIZE, &media) == 0 && ioctl(fd, DIOCGSECTORSIZE, &sector) == 0;
        if (ok && media > 0 && sector >= 512 && sector <= 4096) {
            fsinfo_t fi;   /* nur lesen, auch eingebunden */
            fs_probe(fd, sector, (uint64_t)media, &fi);
            snprintf(d->format, sizeof(d->format), "%s", fi.fs);
            snprintf(d->label, sizeof(d->label), "%s", fi.label);
            snprintf(d->scheme, sizeof(d->scheme), "%s", fi.scheme);
            d->part_end = fi.start ? fi.start + fi.size : 0;
        }
        close(fd);
        if (!ok || media <= 0 || sector < 512 || sector > 4096) continue;  /* kein Medium */
        d->size = (uint64_t)media;
        d->ss = sector;

        for (int i = 0; i < nmnt; i++) {
            if (!belongs_to(mnt[i].f_mntfromname, d->name)) continue;
            if (strncmp(mnt[i].f_mntonname, "/mnt/usb", 8) != 0) d->locked = 1;
            if (d->nmounts < MAX_MOUNTS) {
                mountinfo_t *m = &d->mounts[d->nmounts++];
                snprintf(m->path, sizeof(m->path), "%s", mnt[i].f_mntonname);
                snprintf(m->fstype, sizeof(m->fstype), "%s", mnt[i].f_fstypename);
            }
        }
        n++;
    }
    closedir(dir);
    free(mnt);
    fill_models(out, n);
    return n;
}

/* Bewusst kein eigenes Aushängen: Die PS5 spiegelt /mnt/usbN per nullfs in die Sandboxen von System-Apps.
 * Ein erzwungenes unmount() ließ diese Spiegel ins Leere zeigen, danach starteten Spiele/Apps nicht mehr
 * (CE-108255-1) bis zum Neustart. Formatiert wird nur, was die PS5 nicht eingebunden hat; eingebundene Sticks
 * gibt sie beim Abziehen selbst frei (plat_wait_replug). Ihre eigenen Freigabe-Funktionen
 * (sceUsbStorageRequestUnmap, sceShellCoreUtilRequestEjectDevice) lehnt der USB-Dienst für Payloads ab
 * (0x80f40002). */
int plat_open_rw(const usbdev_t *d, char *err, size_t errlen) {
    /* O_EXCL: GEOM verweigert das Öffnen, solange noch ein Dateisystem darauf hängt */
    int fd = open(d->path, O_RDWR | O_EXCL);
    if (fd < 0)
        snprintf(err, errlen, T("%s kann nicht geöffnet werden (%s). Ist der Stick noch in Benutzung?"),
                 d->path, strerror(errno));
    return fd;
}

/* Nur lesen geht auch, während die PS5 den Datenträger nutzt (Tempo messen) */
int plat_open_ro(const usbdev_t *d, char *err, size_t errlen) {
    int fd = open(d->path, O_RDONLY);
    if (fd < 0) snprintf(err, errlen, T("%s kann nicht gelesen werden (%s)"), d->path, strerror(errno));
    return fd;
}

/* Wie die Standard-Suchorte von ShadowMountPlus (USB-Laufwerke kommen aus plat_scan dazu) */
const char *const *plat_library_roots(void) {
    static const char *const roots[] = {"/data/homebrew", "dir", "/data/etaHEN/games", "dir",
                                        "/mnt/ext0", "usb", "/mnt/ext1", "usb", NULL};
    return roots;
}

/* ------------------------------------------------------------ Eingebundene Sticks: abziehen, einstecken */

#define REPLUG_WAIT_MS  (120 * 1000)
#define REPLUG_UNITS    32
#define REPLUG_ATTEMPTS 3

static long now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static int dev_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

static int unit_mounted(const char *name) {
    struct statfs *mnt = NULL;
    int n = mounts_get(&mnt), found = 0;
    for (int i = 0; i < n && !found; i++)
        found = belongs_to(mnt[i].f_mntfromname, name);
    free(mnt);
    return found;
}

/* Öffnet ein gerade erschienenes Gerät exklusiv. Die PS5 bindet die Partition danach nicht mehr ein: Das Einbinden
 * braucht selbst exklusiven Zugriff auf das Gerät darunter. -2 = die PS5 hat es schon eingebunden. */
static int grab(const char *path, const char *name) {
    for (int i = 0; i < 2000; i++) {  /* bis 2 s, falls der Knoten vor dem Gerät fertig ist */
        int fd = open(path, O_RDWR | O_EXCL);
        if (fd >= 0) return fd;
        /* nur "belegt" zählt als eingebunden - fehlt der Knoten noch kurz, kann in der Mount-Tabelle noch der
         * Eintrag der vorigen Instanz stehen (der AutoMounter räumt ihn erst nach dem Neu-Anmelden ab) */
        if ((errno == EBUSY || errno == EPERM) && unit_mounted(name)) return -2;
        if (!dev_exists(path)) return -1;
        usleep(1000);
    }
    return -1;
}

/* ---- Software-Abziehen: den Stick per USB_DEVICEENUMERATE neu anmelden lassen. Für die PS5 ist das wie Abziehen
 * und Einstecken (Kernel: "disconnected"/"detached", AutoMounter räumt Einbindung und Spiegel selbst ab). Angefasst
 * wird nur ein USB-Massenspeicher (Treiber umass), dessen Seriennummer eindeutig zu der des Laufwerks passt -
 * WLAN-Chip, Controller oder eine andere Platte nie. */

#define SOFT_BACK_MS 15000   /* so lange darf das Neu-Anmelden dauern, sonst von Hand abziehen */

static int disk_ident(const char *name, char *out, size_t n) {
    size_t len = 0;
    int ok = 0;
    out[0] = 0;
    if (sysctlbyname("kern.geom.confxml", NULL, &len, NULL, 0) != 0 || !len) return 0;
    len += 8192;
    char *xml = malloc(len + 1);
    if (!xml) return 0;
    if (sysctlbyname("kern.geom.confxml", xml, &len, NULL, 0) == 0) {
        xml[len] = 0;
        ok = geom_disk_ident(xml, name, out, n);
    }
    free(xml);
    return ok;
}

static int usb_mass_storage(int fd) {
    char drv[64] = "";
    struct usb_gen_descriptor gd;
    memset(&gd, 0, sizeof(gd));
    gd.ugd_data = drv;
    gd.ugd_maxlen = sizeof(drv) - 1;
    return ioctl(fd, USB_GET_IFACE_DRIVER, &gd) == 0 && strncmp(drv, "umass", 5) == 0;
}

static int usb_serial(int fd, char *out, size_t n) {
    struct usb_device_descriptor dd;
    static unsigned char buf[256];   /* nicht auf den Stapel (64-KiB-Threads) */
    struct usb_gen_descriptor gd;
    out[0] = 0;
    if (ioctl(fd, USB_GET_DEVICE_DESC, &dd) != 0 || !dd.iSerialNumber) return -1;
    memset(buf, 0, sizeof(buf));
    memset(&gd, 0, sizeof(gd));
    gd.ugd_data = buf;
    gd.ugd_maxlen = sizeof(buf);
    gd.ugd_lang_id = 0x0409;
    gd.ugd_string_index = dd.iSerialNumber;
    if (ioctl(fd, USB_GET_STRING_DESC, &gd) != 0) return -1;
    size_t o = 0;
    for (int i = 2; i + 1 < buf[0] && o + 1 < n; i += 2) out[o++] = buf[i + 1] ? '?' : (char)buf[i];
    out[o] = 0;
    return 0;
}

/* 0 = Neu-Anmeldung ausgelöst; -1 = nicht möglich (dann von Hand abziehen) */
static int soft_unplug(const char *disk) {
    char ident[96], node[64] = "", ser[96], p[64];
    int matches = 0;
    if (!disk_ident(disk, ident, sizeof(ident)) || strlen(ident) < 4) return -1;
    DIR *dir = opendir("/dev");
    struct dirent *e;
    while (dir && (e = readdir(dir))) {
        if (strncmp(e->d_name, "ugen", 4) != 0) continue;
        snprintf(p, sizeof(p), "/dev/%s", e->d_name);
        int fd = open(p, O_RDWR);
        if (fd < 0) continue;
        if (usb_mass_storage(fd) && usb_serial(fd, ser, sizeof(ser)) == 0 && (ident_clean(ser), strcmp(ser, ident) == 0)) {
            snprintf(node, sizeof(node), "%s", p);
            matches++;
        }
        close(fd);
    }
    if (dir) closedir(dir);
    if (matches != 1) return -1;   /* keine oder doppelte Seriennummer: lieber von Hand */
    int fd = open(node, O_RDWR), arg = 0;
    if (fd < 0) return -1;
    int rc = ioctl(fd, USB_DEVICEENUMERATE, &arg);
    close(fd);
    return rc == 0 ? 0 : -1;
}

/* Gerätezustand je daN: Nach dem Neu-Anmelden kann der Stick binnen Millisekunden unter demselben Namen
 * wieder da sein - erkannt wird er dann an der neuen Identität des Geräteknotens */
typedef struct { int exists; ino_t ino; dev_t rdev; } node_t;

static void node_get(const char *path, node_t *n) {
    struct stat st;
    n->exists = stat(path, &st) == 0;
    n->ino = n->exists ? st.st_ino : 0;
    n->rdev = n->exists ? st.st_rdev : 0;
}

static void snapshot(node_t *snap) {
    char path[32];
    for (int k = 0; k < REPLUG_UNITS; k++) {
        snprintf(path, sizeof(path), "/dev/da%d", k);
        node_get(path, &snap[k]);
    }
}

/* Kennung eines Sticks ohne Seriennummer aus dem, was ein Formatierer je Laufwerk zufällig vergibt: Datenträger-Signatur des MBR,
 * Seriennummer des Dateisystems der ersten Partition (exFAT, FAT32, NTFS) bzw. die Datenträger-GUID einer GPT. Nichts davon ändert
 * sich beim Einbinden (anders als etwa das VolumeDirty-Flag). 0 = Kennung in out, -1 = nichts Kennzeichnendes lesbar */
static int stick_fp(int fd, uint32_t ss, uint8_t out[24]) {
    static uint8_t buf[2][4096] __attribute__((aligned(4096)));   /* nur aus dem Auftrags-Faden (einer zugleich) */
    uint8_t *s0 = buf[0], *v = buf[1];
    memset(out, 0, 24);
    if (!ss || ss > 4096 || pread(fd, s0, ss, 0) != (ssize_t)ss || s0[510] != 0x55 || s0[511] != 0xAA) return -1;
    const uint8_t *vbr = NULL;
    if (!memcmp(s0 + 3, "EXFAT   ", 8) || !memcmp(s0 + 82, "FAT32   ", 8) || !memcmp(s0 + 3, "NTFS    ", 8)) vbr = s0;   /* ohne Tabelle */
    else if (s0[450] == 0xEE) {   /* GPT: Datenträger-GUID im Kopf (Sektor 1) */
        if (pread(fd, v, ss, ss) != (ssize_t)ss || memcmp(v, "EFI PART", 8)) return -1;
        memcpy(out, v + 56, 16);
    } else if (s0[450]) {
        memcpy(out, s0 + 440, 4);   /* Datenträger-Signatur */
        const uint64_t lba = (uint64_t)s0[454] | (uint64_t)s0[455] << 8 | (uint64_t)s0[456] << 16 | (uint64_t)s0[457] << 24;
        if (lba && pread(fd, v, ss, (off_t)(lba * ss)) == (ssize_t)ss) vbr = v;
    }
    if (vbr) {   /* Seriennummer des Dateisystems */
        if (!memcmp(vbr + 3, "EXFAT   ", 8)) memcpy(out + 4, vbr + 100, 4);
        else if (!memcmp(vbr + 82, "FAT32   ", 8)) memcpy(out + 4, vbr + 67, 4);
        else if (!memcmp(vbr + 3, "NTFS    ", 8)) memcpy(out + 4, vbr + 72, 8);
    }
    for (int i = 0; i < 24; i++) if (out[i]) return 0;
    return -1;
}

int plat_wait_replug(const usbdev_t *d, usbdev_t *out, progress_fn progress, volatile int *cancel,
                     char *err, size_t errlen) {
    char cur[sizeof(d->path)], path[32], name[16];
    node_t snap[REPLUG_UNITS], now;
    int soft = 1;   /* zuerst per Software; geht das nicht, zieht der Benutzer ab */
    snprintf(cur, sizeof(cur), "%s", d->path);
    /* ohne Seriennummer reicht "gleich groß" nicht (ein zweiter Stick derselben Packung, während des Wartens eingesteckt): dann
     * vorher die Kennung aus dem Inhalt merken und nur einen Stick mit derselben nehmen */
    uint8_t fp_before[24];
    int have_fp = 0;
    if (!d->ident[0]) {
        const int f = open(d->path, O_RDONLY);
        if (f >= 0) { have_fp = stick_fp(f, d->ss, fp_before) == 0; close(f); }
    }

    /* Was die PS5 noch nicht auf den Stick geschrieben hat (eben gelöschte oder umbenannte Spiele eines vorigen
     * Auftrags, FTP einer anderen Payload), ginge beim Abziehen verloren - das Software-Abziehen wirkt wie ein
     * Herausziehen. sync() stößt das Schreiben nur an, darum kurz warten. */
    sync();
    usleep(500 * 1000);

    for (int attempt = 0; attempt < REPLUG_ATTEMPTS; attempt++) {
        /* 1. Freigeben: Die PS5 gibt den Stick beim (Software-)Abziehen selbst frei, samt ihrer Spiegel */
        if (soft) {
            progress("Stick wird per Software neu angemeldet", 0);
            snapshot(snap);
            if (strncmp(cur, "/dev/", 5) != 0 || soft_unplug(cur + 5) != 0) soft = 0;
        }
        if (!soft) {
            progress(attempt ? N_("Die PS5 war schneller – Stick bitte noch einmal abziehen") : N_("Stick jetzt abziehen"),
                     0);
            long t0 = now_ms();
            while (dev_exists(cur)) {
                if (__atomic_load_n(cancel, __ATOMIC_RELAXED)) { snprintf(err, errlen, "%s", T("Abgebrochen.")); return -1; }
                if (now_ms() - t0 > REPLUG_WAIT_MS) {
                    snprintf(err, errlen, "%s", T("Der Stick wurde nicht abgezogen (2 Minuten gewartet)."));
                    return -1;
                }
                usleep(50 * 1000);
            }
            snapshot(snap);
            progress("Stick jetzt wieder einstecken", 0);
        }

        /* 2. Wieder da: jedes neu erschienene daN sofort exklusiv öffnen, passende Größe = unser Stick */
        long t0 = now_ms();
        int lost = 0, fallback = 0;
        while (!lost && !fallback) {
            if (__atomic_load_n(cancel, __ATOMIC_RELAXED)) { snprintf(err, errlen, "%s", T("Abgebrochen.")); return -1; }
            if (soft && now_ms() - t0 > SOFT_BACK_MS) { fallback = 1; break; }
            if (!soft && now_ms() - t0 > REPLUG_WAIT_MS) {
                snprintf(err, errlen, "%s", T("Der Stick wurde nicht wieder eingesteckt (2 Minuten gewartet)."));
                return -1;
            }
            for (int k = 0; k < REPLUG_UNITS && !lost; k++) {
                snprintf(path, sizeof(path), "/dev/da%d", k);
                node_get(path, &now);
                if (!now.exists) { snap[k].exists = 0; continue; }
                if (snap[k].exists && snap[k].ino == now.ino && snap[k].rdev == now.rdev) continue;
                snprintf(name, sizeof(name), "da%d", k);
                /* erst nur lesend nachsehen: ein Stick anderer Größe ist sicher nicht unserer - den nicht einmal kurz
                 * exklusiv öffnen, die PS5 könnte ihn genau dann einbinden wollen (lesend stört das nicht: exklusiv sperrt
                 * nur weitere Schreiber). Lässt er sich noch nicht öffnen, entscheidet grab() wie bisher. */
                int probe = open(path, O_RDONLY);
                if (probe >= 0) {
                    off_t pm = 0;
                    u_int ps = 0;
                    /* Größe 0: Gerät noch nicht bereit - dann nichts schließen, grab() wartet */
                    const int other = ioctl(probe, DIOCGMEDIASIZE, &pm) == 0 && ioctl(probe, DIOCGSECTORSIZE, &ps) == 0 &&
                                      pm > 0 && ps > 0 && ((uint64_t)pm != d->size || ps != d->ss);
                    close(probe);
                    if (other) { snap[k] = now; continue; }
                }
                int fd = grab(path, name);
                if (fd == -2) {          /* die PS5 war schneller: noch einmal freigeben lassen - wenn es unser Stick ist */
                    off_t media = 0;
                    u_int sector = 0;
                    int ro = open(path, O_RDONLY);
                    int ours = ro >= 0 && ioctl(ro, DIOCGMEDIASIZE, &media) == 0 &&
                               ioctl(ro, DIOCGSECTORSIZE, &sector) == 0 && (uint64_t)media == d->size && sector == d->ss;
                    if (ro >= 0) close(ro);
                    char id2[64];   /* gleiche Größe, aber andere Seriennummer: nicht unser Stick */
                    if (ours && d->ident[0] && disk_ident(name, id2, sizeof(id2)) && id2[0] && strcmp(id2, d->ident))
                        ours = 0;
                    snap[k] = now;
                    if (!ours) continue;   /* ein anderer Stick wurde eingebunden: in Ruhe lassen */
                    snprintf(cur, sizeof(cur), "%s", path);
                    lost = 1;
                    break;
                }
                const node_t before = snap[k];
                snap[k] = now;           /* diese Instanz nicht noch einmal versuchen */
                if (fd < 0) continue;
                off_t media = 0;
                u_int sector = 0;
                if (ioctl(fd, DIOCGMEDIASIZE, &media) != 0 || ioctl(fd, DIOCGSECTORSIZE, &sector) != 0 ||
                    (uint64_t)media != d->size || sector != d->ss) {
                    close(fd);           /* anderes Gerät */
                    continue;
                }
                if (unit_mounted(name)) {
                    /* noch ein Eintrag in der Mount-Tabelle - meist der der vorigen Instanz, den der AutoMounter gleich
                     * abräumt. Nicht aufgeben, gleich noch einmal versuchen (ist er wirklich von dieser Instanz, scheitert
                     * das exklusive Öffnen und grab() meldet "schneller eingebunden") */
                    close(fd);
                    snap[k] = before;
                    continue;
                }
                memset(out, 0, sizeof(*out));
                snprintf(out->name, sizeof(out->name), "%s", name);
                snprintf(out->path, sizeof(out->path), "%s", path);
                out->size = (uint64_t)media;
                out->ss = sector;
                fill_models(out, 1);
                /* direkt nach dem Erscheinen kann die Seriennummer im GEOM-Baum noch fehlen: kurz nachlesen */
                for (int t = 0; t < 20 && d->ident[0] && !out->ident[0]; t++) {
                    usleep(50 * 1000);
                    fill_models(out, 1);
                }
                /* gleich groß reicht nicht: ein anderer Stick gleicher Größe (z. B. aus einer Mehrfachpackung) hat eine
                 * andere Seriennummer, einer ohne Seriennummer ist ebenso wenig sicher unserer - nicht anfassen und
                 * weiter auf unseren warten */
                if (d->ident[0] && strcmp(d->ident, out->ident) != 0) {
                    close(fd);
                    continue;
                }
                if (have_fp) {   /* ohne Seriennummer: dieselbe Kennung aus dem Inhalt (s. oben) */
                    uint8_t fp_now[24];
                    if (stick_fp(fd, sector, fp_now) != 0 || memcmp(fp_before, fp_now, sizeof(fp_now)) != 0) {
                        close(fd);
                        continue;
                    }
                }
                return fd;
            }
            usleep(1000);
        }
        if (fallback) {   /* Software-Neuanmeldung hat nicht gegriffen: derselbe Versuch von Hand */
            soft = 0;
            attempt--;
        }
    }
    snprintf(err, errlen, T("Die PS5 hat den Stick %d-mal schneller eingebunden. Bitte erneut versuchen."),
             REPLUG_ATTEMPTS);
    return -1;
}

/* ------------------------------------------------------------ NTFS/ext4 über mkntfs/mke2fs */

/* Werkzeug ablegen, falls es fehlt oder sich unterscheidet */
static int ensure_tool(const char *path, const unsigned char *data, size_t len, char *err, size_t errlen) {
    struct stat st;
    if (stat(path, &st) == 0 && (size_t)st.st_size == len) {
        FILE *f = fopen(path, "rb");
        static unsigned char buf[65536];   /* nicht auf den Stapel: Threads haben auf der PS5 nur 64 KiB */
        size_t off = 0, n;
        int same = f != NULL;
        while (same && (n = fread(buf, 1, sizeof(buf), f)) > 0) {
            same = off + n <= len && memcmp(buf, data + off, n) == 0;
            off += n;
        }
        if (f) fclose(f);
        if (same && off == len) return 0;
    }
    mkdir(DATA_DIR, 0755);
    mkdir(TOOL_DIR, 0755);
    char tmp[256];
    snprintf(tmp, sizeof(tmp), "%s.part", path);
    FILE *f = fopen(tmp, "wb");
    int ok = f && fwrite(data, 1, len, f) == len;
    if (f && fclose(f) != 0) ok = 0;
    if (!ok || rename(tmp, path) != 0) {
        unlink(tmp);
        snprintf(err, errlen, T("%s ließ sich nicht ablegen: %s"), path, strerror(errno));
        return -1;
    }
    return 0;
}

/* Argumente für den ELF-Loader: Leerzeichen/Backslash mit '\' schützen (wird dort so getrennt),
 * das Ganze dann URL-kodieren (die Zeile wird dort dekodiert) */
static void loader_args(const extfs_cmd_t *c, char *out, size_t n) {
    static const char hex[] = "0123456789ABCDEF";
    size_t o = 0;
    for (int i = 1; i < c->argc && o + 4 < n; i++) {
        char arg[512];
        size_t a = 0;
        if (i > 1) arg[a++] = ' ';
        for (const char *s = c->argv[i]; *s && a + 3 < sizeof(arg); s++) {
            if (*s == ' ' || *s == '\\') arg[a++] = '\\';
            arg[a++] = *s;
        }
        for (size_t k = 0; k < a && o + 4 < n; k++) {
            unsigned char ch = (unsigned char)arg[k];
            if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
                ch == '-' || ch == '_' || ch == '.' || ch == '~' || ch == '/' || ch == ',' || ch == '=') {
                out[o++] = (char)ch;
            } else {
                out[o++] = '%';
                out[o++] = hex[ch >> 4];
                out[o++] = hex[ch & 15];
            }
        }
    }
    out[o] = 0;
}

int plat_external_mkfs(const usbdev_t *d, int fs, const char *label, uint32_t cluster, uint64_t start,
                       uint64_t count, int gpt, progress_fn progress, char *summary, size_t sumlen,
                       char *err, size_t errlen) {
    const char *tool = extfs_tool(fs);
    const unsigned char *data = fs == FS_NTFS ? tool_mkntfs : tool_mke2fs;
    size_t len = (size_t)((fs == FS_NTFS ? tool_mkntfs_end : tool_mke2fs_end) - data);
    char part[64], path[128], args[2048], line[512];
    struct stat st;
    (void)count;

    /* Nach dem Schließen liest GEOM die neue Partitionstabelle ein und legt /dev/daNs1 (MBR) bzw. daNp1 (GPT) an */
    snprintf(part, sizeof(part), "%s%s", d->path, gpt ? "p1" : "s1");
    progress("Partition suchen", 0);
    for (int i = 0; i < 50 && stat(part, &st) != 0; i++) usleep(200 * 1000);
    if (stat(part, &st) != 0) {
        snprintf(err, errlen, T("Die neue Partition %s ist nicht erschienen. Stick abziehen, neu einstecken und erneut "
                 "versuchen."), part);
        return -1;
    }

    snprintf(path, sizeof(path), TOOL_DIR "/%s.elf", tool);
    if (ensure_tool(path, data, len, err, errlen) != 0) return -1;

    extfs_cmd_t cmd;
    if (extfs_build(&cmd, fs, part, label, cluster, d->ss, start) != 0) {
        snprintf(err, errlen, "%s", T("Unbekanntes Dateisystem"));
        return -1;
    }
    loader_args(&cmd, args, sizeof(args));

    struct sockaddr_in sa = {0};
    sa.sin_family = AF_INET;
    sa.sin_port = htons(LOADER_PORT);
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0 || connect(s, (struct sockaddr *)&sa, sizeof(sa)) != 0) {
        if (s >= 0) close(s);
        snprintf(err, errlen, T("ELF-Loader (Port %d) nicht erreichbar – läuft der Jailbreak noch?"), LOADER_PORT);
        return -1;
    }
    struct timeval tv = {300, 0};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    char req[2400];
    int rl = snprintf(req, sizeof(req), "file:%s?args=%s\n", path, args);
    if (send(s, req, (size_t)rl, MSG_NOSIGNAL) != rl) {
        close(s);
        snprintf(err, errlen, T("%s ließ sich nicht starten"), tool);
        return -1;
    }
    shutdown(s, SHUT_WR);   /* Rückfragen des Werkzeugs bekommen sofort "Ende der Eingabe" */

    /* Ausgabe sammeln (Ende = Werkzeug beendet) und für den Fortschritt zeilenweise auswerten */
    static char out[65536];
    size_t olen = 0, ll = 0;
    progress(fs == FS_NTFS ? N_("NTFS schreiben (mkntfs)") : N_("ext4 schreiben (mke2fs)"), 5);
    /* mkntfs schreibt teils minutenlang ohne Ausgabe: eine Zeitüberschreitung beim Lesen heißt nicht, dass es fertig
     * ist - das Werkzeug liefe als eigener Prozess weiter, während schon der nächste Auftrag den Stick nimmt */
    const time_t until = time(NULL) + 60 * 60;
    int timed_out = 0;
    for (;;) {
        char buf[1024];
        ssize_t n = recv(s, buf, sizeof(buf), 0);
        if (n < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)) {
            if (time(NULL) < until) continue;
            timed_out = 1;
        }
        if (n <= 0) break;
        for (ssize_t i = 0; i < n; i++) {
            if (olen + 1 < sizeof(out)) out[olen++] = buf[i];
            char ch = buf[i];
            if (ch == '\n' || ch == '\r' || ch == '\b') {
                line[ll] = 0;
                int pct;
                const char *step = ll ? extfs_step(fs, line, &pct) : NULL;
                if (step) progress(step, pct);
                ll = 0;
            } else if (ll + 1 < sizeof(line)) {
                line[ll++] = ch;
            }
        }
    }
    close(s);
    out[olen] = 0;
    if (timed_out) {
        snprintf(err, errlen, T("%s antwortet seit einer Stunde nicht und läuft womöglich noch. Den Stick bitte nicht "
                                "abziehen, sondern die PS5 neu starten."), tool);
        return -1;
    }

    if (!extfs_succeeded(fs, out)) {
        /* Letzte sinnvolle Zeile als Fehlermeldung */
        char last[200] = "";
        char *sv = NULL;   /* strtok_r: strtok() hielte seinen Stand in einer Variable für alle Threads */
        for (char *p = strtok_r(out, "\r\n\b", &sv); p; p = strtok_r(NULL, "\r\n\b", &sv))
            if (strlen(p) > 3) snprintf(last, sizeof(last), "%s", p);
        snprintf(err, errlen, T("%s ist fehlgeschlagen%s%s"), tool, last[0] ? ": " : "", last);
        return -1;
    }

    /* Gegenprobe: Kopf des neuen Dateisystems lesen */
    static unsigned char head[4096] __attribute__((aligned(4096)));
    int fd = open(part, O_RDONLY);
    int ok = fd >= 0 && pread(fd, head, sizeof(head), 0) == (ssize_t)sizeof(head) && extfs_signature_ok(fs, head);
    if (fd >= 0) close(fd);
    if (!ok) {
        snprintf(err, errlen, T("%s meldete Erfolg, aber auf %s steht kein gültiges Dateisystem"), tool, part);
        return -1;
    }
    extfs_summary(fs, cluster, out, summary, sumlen);
    return 0;
}

/* ------------------------------------------------------------ Titel-IDs von ShadowMountPlus */

#define SMP_API_PORT 10101
#define SMP_MAX      (8 * 1024 * 1024)

static char *slurp_file(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    char *buf = NULL;
    *len = 0;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) == 0) {
        long n = ftell(f);
        rewind(f);
        if (n > 0 && n < SMP_MAX && (buf = malloc((size_t)n + 1))) { *len = fread(buf, 1, (size_t)n, f); buf[*len] = 0; }
    }
    fclose(f);
    return buf;
}

#define KLOG_PORT 3232   /* klogsrv: schickt beim Verbinden den Rückstand des Kernel-Logs, danach laufend Neues */

size_t plat_kernel_log(char *out, size_t n) {
    size_t got = 0;
    out[0] = 0;
    struct sockaddr_in sa = {0};
    sa.sin_family = AF_INET;
    sa.sin_port = htons(KLOG_PORT);
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return 0;
    struct timeval tv = {0, 300 * 1000};   /* Rückstand kommt sofort; 0,3 s Ruhe = fertig */
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    if (connect(s, (struct sockaddr *)&sa, sizeof(sa)) == 0) {
        struct timespec t0, now;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        while (got + 1 < n) {
            ssize_t r = recv(s, out + got, n - 1 - got, 0);
            if (r <= 0) break;
            got += (size_t)r;
            clock_gettime(CLOCK_MONOTONIC, &now);
            if (now.tv_sec - t0.tv_sec >= 1) break;
        }
    }
    close(s);
    out[got] = 0;
    return got;
}

char *plat_smp_post(const char *path, const char *body, int *http, size_t *len) {
    return smp_http_post(SMP_API_PORT, path, body, http, len);
}

char *plat_smp_get(const char *path, int *http, size_t *len) {
    return smp_http_get(SMP_API_PORT, path, http, len);
}

/* kstuff beantwortet seine Bereitschaftsabfrage (KEKCALL_CHECK: ein Systemaufruf mit gesetzten oberen Bits, ohne
 * kstuff ein gewöhnlicher Fehler) - so prüft es auch ShadowMountPlus; etaHEN erkennt man an seinem Datenordner */
static int kstuff_loaded(void) {
    register uint64_t r10 __asm__("r10") = 0;
    register uint64_t r8 __asm__("r8") = 0;
    register uint64_t r9 __asm__("r9") = 0;
    uint64_t result;
    unsigned char is_error;
    __asm__ __volatile__("syscall"
                         : "=a"(result), "=@ccc"(is_error), "+r"(r10), "+r"(r8), "+r"(r9)
                         : "a"(UINT64_C(0xffffffff00000027)), "D"(UINT64_C(0)), "S"(UINT64_C(0)), "d"(UINT64_C(0))
                         : "rcx", "r11", "memory");
    return !is_error && result == 0;
}

void plat_kernel_ext(char *out, size_t n) {
    struct stat sb;
    const int et = stat("/data/etaHEN", &sb) == 0 && S_ISDIR(sb.st_mode), ks = kstuff_loaded();
    snprintf(out, n, "%s%s%s", ks ? "kstuff" : "", ks && et ? ", " : "", et ? "etaHEN" : "");
}

void plat_library_hints(lib_hint_t **h, int *n) {
    static const char *const logs[] = {"/data/shadowmount/debug.log.1", "/data/shadowmount/debug.log"};
    size_t len;
    char *buf;
    *h = NULL;
    *n = 0;
    int http;
    if ((buf = plat_smp_post("/api/v1/games", "{}", &http, &len))) {
        if (http == 200) lib_parse_smp_games(buf, len, h, n);
        free(buf);
        if (http == 200) return;
    }
    /* ShadowMountPlus vor 1.7 (ohne API): nur dessen debug.log kennt die Titel-IDs eingebundener Abbilder */
    for (int i = 0; i < 2; i++)   /* älteres Protokoll zuerst: der jüngste Eintrag zu einem Pfad gewinnt */
        if ((buf = slurp_file(logs[i], &len))) { lib_parse_smp_log(buf, len, h, n); free(buf); }
}

void plat_local_ip(char *buf, size_t len) {
    struct ifaddrs *ifa = NULL;
    snprintf(buf, len, "PS5-IP");
    if (getifaddrs(&ifa) != 0) return;
    for (struct ifaddrs *i = ifa; i; i = i->ifa_next) {
        if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET) continue;
        struct sockaddr_in *sin = (struct sockaddr_in *)i->ifa_addr;
        if (ntohl(sin->sin_addr.s_addr) >> 24 == 127) continue;
        inet_ntop(AF_INET, &sin->sin_addr, buf, (socklen_t)len);
        break;
    }
    freeifaddrs(ifa);
}
