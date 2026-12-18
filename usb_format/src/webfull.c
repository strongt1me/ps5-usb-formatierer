/* The browser app over the whole TV, switched with the square button.
 *
 * Taken over from PS5 Cooling & System Center (same author, GPL-3.0, src/webfull.c, 17.12.2026). Patterns, target values and the order of the
 * steps are the same on purpose: both programs change the same places of the same menu, and each must recognise what the other one wrote.
 * The comments stay in English so that the two files can be compared. What talks to the console is in webfull_ps5.c.
 *
 * The console's browser is a card of the system menu (SceShellUI). How large a card may be, and what the square button does, stands in the
 * menu's own scripts: Hermes bytecode (version 89), loaded into the memory of SceShellUI. Two of them matter here:
 *   "link"     the control centre (NPXS40003): turns the link this app sends into a card; 1540 x 810, limited to 1752 in width
 *   "browser"  the browser card (NPXS40036): its square button switches between the normal size and a small card
 * This file changes a few numbers in them. Only in memory: a restart of the menu, of the console, or the rest mode brings the originals back,
 * and the next opening looks and changes again. Read off the scripts of FW 12.00 on 17.12.2026.
 *
 *   WIDTH, HEIGHT   the size of a card that a link opens. Only while a page is being opened over the whole TV, put back as soon as the page
 *                   asks for itself: other links of the menu must open as always.
 *   MAX_W, MAX_H    the limits for a card, in both scripts. They only let more through, nothing else becomes larger by them.
 *   BOTH            the menu refuses a link that asks for "no title bar" and "square button" at once. The refusal jumps past the card; the
 *                   changed jump leads to the next instruction.
 *   TOGGLE          the function of the square button. Its second size was {preset: 'DEFAULT'}, a small card; now it is {width: 1920,
 *                   height: 1080}, an object the script already has among its constants. And it takes the browser's title bar away over the
 *                   whole TV and brings it back in the window, which is the card's own state "hideHeader". The change
 *                   happens in place, the page is not loaded again.
 *
 * Nothing is written unless every place was found exactly once and still reads as expected; then all of it in one pause of the menu of a few
 * milliseconds. Another program's memory is open to the system's debugger only, so the app takes its identity for that moment, under the lock
 * for all such changes (as it takes the save-data service's for a mount, plat_save_service_enter). Without the places the page opens as it did before: in
 * the normal card, without the square button.
 *
 * The idea of a fullscreen browser on the PS5 comes from owendswang (ps5-web-browser-fullscreen). How the scripts are found and changed, and
 * the patterns for WIDTH, HEIGHT, MAX_W and MAX_H, follow BFpilot 0.5.2 (MIT, third_party/bfpilot/LICENSE). The square button that switches in
 * place is the Cooling Center's own. BFpilot's changes and these do not get in each other's way: the same places get the same values, and BFpilot's own
 * change of the square button (its pages select with it) is left alone - a link with "enableSplitScreen" does not pass it.
 */

#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "webfull.h"

/* as the other messages of the formatter: standard output, which ends up in the kernel log. The last few are kept for the diagnosis
   (webfull_report): from a formatter sent by the PC, its output goes nowhere one can read */
#define SAID_MAX 6
static char g_said[SAID_MAX][200];
static int g_says;
static pthread_mutex_t g_said_lock = PTHREAD_MUTEX_INITIALIZER;

static void __attribute__((format(printf, 1, 2)))
SAY(const char *fmt, ...) {
  char line[180], when[16] = "";
  va_list a;
  va_start(a, fmt);
  vsnprintf(line, sizeof(line), fmt, a);
  va_end(a);
  printf("[usbfmt] %s\n", line);
  fflush(stdout);
  const time_t now = time(NULL);
  struct tm tm;
  if(localtime_r(&now, &tm)) strftime(when, sizeof(when), "%H:%M:%S", &tm);
  pthread_mutex_lock(&g_said_lock);
  snprintf(g_said[g_says++ % SAID_MAX], sizeof(g_said[0]), "%s %s", when, line);
  pthread_mutex_unlock(&g_said_lock);
}

void
webfull_report(char *out, size_t n) {
  size_t used = 0;
  out[0] = 0;
  pthread_mutex_lock(&g_said_lock);
  for(int i = g_says > SAID_MAX ? g_says - SAID_MAX : 0; i < g_says && used + 1 < n; i++) {
    const int w = snprintf(out + used, n - used, "%s%s", used ? "\n" : "", g_said[i % SAID_MAX]);
    if(w < 0) break;
    used += (size_t)w < n - used ? (size_t)w : n - used - 1;
  }
  pthread_mutex_unlock(&g_said_lock);
}

#define BUNDLE_STEP      0x100000u           /* the menu loads each script 16 KiB into a 1 MiB step of its heap */
#define BUNDLE_OFFSET    0x4000u
#define EMPTY_STEPS      32                  /* so many steps without data: the rest was never used */
#define BUNDLES_MAX      64
#define SCRIPT_MAX       (32u << 20)
#define READ_BYTES       (256u * 1024u)
#define READ_OVERLAP     128u                /* more than the longest pattern */
#ifndef PAGE_WAIT_MS
#define PAGE_WAIT_MS     8000                /* the page asks for itself after 0.5 to 0.85 s (measured) */
#endif
/* In the window nothing is large that must go back, only the card is looked at once more: no reason to hold up the next opening, a job or the
   button in the header for long when the page does not come (the card closed at once) */
#define WINDOW_WAIT_MS   (PAGE_WAIT_MS < 3000 ? PAGE_WAIT_MS : 3000)
#ifndef STOP_WAIT_MS
#define STOP_WAIT_MS     2000                /* the menu stands still within a few ms of being asked */
#define STOP_LATE_MS     30000               /* if not: so long it is still waited for, only to let it go again */
#endif
#ifndef SHUTDOWN_WAIT_MS
#define SHUTDOWN_WAIT_MS 1000
#endif
#define LOCK_WAIT_MS     1000                /* the lock for another identity: a tile install holds it for up to 40 s */
#define BACK_TRIES       20                  /* to put the sizes back */
#ifndef BACK_PAUSE_MS
#define BACK_PAUSE_MS    500
#endif
#define ANY (-1)

#define TV_W 1920
#define TV_H 1080

/* A number inside a short stretch of code. Operands that differ from one firmware to the next are ANY. */
enum { WIDTH, HEIGHT, MAX_W, MAX_H, BOTH, PATTERNS };
typedef struct {
  uint8_t  at, width, size;
  uint16_t from, to;
  int16_t  code[24];
} pattern_t;

static const pattern_t g_pattern[PATTERNS] = {
  /* width = size === "s" ? 464 : 1540 */
  [WIDTH] = {12, 2, 17, 1540, TV_W,
    {0x84, 0x6a, ANY, 1, 0x6d, ANY, 0xd0, 1, 0, 0, 0x6d, ANY, ANY, ANY, 0, 0, 0x85}},
  /* {width, height: 810} into {selected: ...} */
  [HEIGHT] = {6, 2, 24, 810, TV_H,
    {0x3d, ANY, ANY, ANY, 0x6d, ANY, ANY, ANY, 0, 0, 0x3d, ANY, ANY, ANY, 3, ANY, 0x3e, ANY, ANY, ANY, ANY, 3, ANY, 0x3d}},
  /* if(width > 1752) width = 1752 */
  [MAX_W] = {8, 2, 24, 1752, TV_W,
    {0x6a, ANY, 1, 0x6a, ANY, 3, 0x6d, ANY, ANY, ANY, 0, 0, 0xa6, 0x43, ANY, ANY, 8, 0, ANY, 0x98, 0x3a, 0, ANY, 0x30}},
  /* if(height > parameter 2) ...; parameter 1 is the height itself: never true */
  [MAX_H] = {5, 1, 24, 2, 1,
    {0x6a, ANY, 1, 0x6a, ANY, ANY, 0x6d, ANY, 0x72, 1, 0, 0, 0xa6, 0x43, ANY, ANY, 8, 0, ANY, 0x98, 0x3a, 0, ANY, 0x30}},
  /* if(hideHeader && enableSplitScreen) -> the refusal, 157 bytes on; 6 is the instruction behind the jump */
  [BOTH] = {4, 1, 22, 157, 6,
    {0x90, 9, ANY, 0x8f, ANY, 0, 0, 0, ANY, 3, ANY, 0x71, ANY, ANY, ANY, 0x3d, ANY, ANY, ANY, 3, ANY, 0x3e}},
};

/* The whole function behind the square button, toggleCardSize, as the menu brings it ... */
#define TOGGLE_SIZE 121
static const int16_t g_toggle_was[TOGGLE_SIZE] = {
  0x29, 0, 0, 0x2e, 1, 0, 0, 0x34, 1, 1, 1, ANY, 0x35, 1, 1, 2, ANY, ANY,                              /* size = this.state.cardSize       */
  0x29, 2, 2, 0x2e, 2, 2, ANY, 0x34, 2, 2, 3, ANY, 0x35, 4, 2, 4, ANY, ANY,                            /* normal = sizes.sizeM             */
  0x34, 3, 1, 5, ANY, 0x34, 2, 4, 5, ANY, 0xbc, 18, 3, 2,                                              /* if(size.width !== normal.width)  */
  0x34, 2, 1, 6, ANY, 0x34, 1, 4, 6, ANY, 0xba, 26, 2, 1,                                              /*   or the height                  */
  0x2e, 3, 0, 0, 0x35, 2, 3, 7, ANY, ANY, 0x71, 1, ANY, ANY, 0x52, 1, 2, 3, 4, 1, 0x8c, 33,            /* this.resize(normal, message)     */
  0x2e, 3, 0, 0, 0x35, 2, 3, 7, ANY, ANY, 3, 1, 0x71, 0, ANY, ANY, 0x3e, 1, 0, ANY, ANY,               /* else this.resize(                */
  0x71, 0, ANY, ANY, 0x52, 0, 2, 3, 1, 0,                                                              /*   {preset: 'DEFAULT'}, message)  */
  0x74, 0, 0x5a, 0
};
/* ... and as this app writes it. The registers are the old ones (0 to 4), and so are the places where the menu remembers how it last found a
   word (the number before the word): 6 was the height's, which lies in another kind of object than setState, so the menu does not mix them up. */
#define TOGGLE_NEW 104
static const int16_t g_toggle_now[TOGGLE_NEW] = {
  0x29, 0, 0, 0x2e, 3, 0, 0, 0x34, 1, 3, 1, ANY, 0x35, 1, 1, 2, ANY, ANY,                              /* size = this.state.cardSize       */
  0x29, 2, 2, 0x2e, 2, 2, ANY, 0x34, 2, 2, 3, ANY, 0x35, 4, 2, 4, ANY, ANY,                            /* normal = sizes.sizeM             */
  0x34, 1, 1, 5, ANY, 0x34, 2, 4, 5, ANY, 0x0f, 2, 1, 2,                                               /* tv = size.width === normal.width */
  3, 1, 0x3e, 1, 2, ANY, ANY, 0x34, 0, 3, 6, ANY, 0x51, 1, 0, 3, 1,                                    /* this.setState({hideHeader: tv})  */
  0x35, 0, 3, 7, ANY, ANY, 0x8e, 9, 2, 0x71, 1, ANY, ANY, 0x8c, 14,                                    /* if(!tv) this.resize(normal, message) */
  1, 4, 2, 0, 2, 0, ANY, ANY, ANY, ANY, 0x74, 1,                                                       /* else this.resize({width: 1920, height: 1080}) */
  0x52, 0, 0, 3, 4, 1, 0x74, 0, 0x5a, 0
};
/* where the words of the new function come from in the old one */
static const uint8_t g_toggle_same[][3] = {             /* new place, old place, bytes */
  {11, 11, 1}, {16, 16, 2}, {24, 24, 1}, {29, 29, 1}, {34, 34, 2}, {40, 40, 1}, {45, 40, 1}, {71, 72, 2}, {78, 76, 2}
};
#define AT_HIDE_HEADER 55
#define AT_SET_STATE   61
#define AT_KEYS        88
#define AT_VALUES      90
#define WORDS_NEAR     0x4000u               /* the browser card's other functions lie within so many bytes behind this one */

/* The places: in each copy of the link script WIDTH, HEIGHT, MAX_W, MAX_H and BOTH, in each copy of the browser script MAX_W, MAX_H and the
   square button's function. Usually there is one copy of each. The menu loads the browser card's script anew from time to time, with the
   card: at the same place, or at another one while the old copy stays in its memory (Slim, FW 12.00, 18.12.2026: the second opening after a
   start of the app had the console's own square button again). So every opening searches anew, every copy found is changed, and once the
   page is open the search is made once more. */
#define COPIES_MAX 8                         /* more: it cannot be told which one is used, nothing is changed */
#define PLACES_MAX (COPIES_MAX * 8)
enum { TEMPORARY, ALWAYS, FOR_SQUARE };      /* when a place is changed: while a page opens large, always, only with the square button */
typedef struct {
  webfull_edit_t e;
  int8_t  pattern;                           /* g_pattern, or -1 for the square button's function */
  uint8_t when;
} place_t;

static struct {
  int pid;                                   /* 0: nothing found yet */
  int square;                                /* the square button can switch */
  int count, links, browsers;                /* places, and the copies of the two scripts they lie in */
  place_t place[PLACES_MAX];
} g_found;                                   /* only the one who holds g_busy touches it */
static int g_square_pid;                     /* the menu whose browser card was changed: when it has no copy of the card's script at the
                                                moment, it loads one with the card, and that one is changed once the page is open */

static int g_busy;                           /* a page is being opened, or its sizes are still to be put back */
static int g_attached;                       /* the menu is held, or about to be: the app must not end now */
static int g_closing;                        /* the app ends */
static int g_no_attach;                      /* its end waits no longer: the menu must not be taken any more, not even to put the sizes back */
static int g_seen;                           /* the page that was opened asked for itself */
static int g_large;                          /* the sizes are large, or may be: they are to be put back */
static unsigned long long g_token;

static uint64_t
mono_ms(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (uint64_t)t.tv_sec * 1000 + (uint64_t)t.tv_nsec / 1000000;
}


/* --------------------------------------------------------- holding the menu */

static void
release_identity(void) {
  (void)webfull_identity(WEBFULL_OWN);
  webfull_unlock();
}

/* Until the menu stands still for the stop that the attaching asked for. Another signal can come first: the menu gets it and runs on. */
static int
wait_stopped(int pid, int *held, int wait_ms) {
  const uint64_t until = mono_ms() + (uint64_t)wait_ms;
  for(;;) {
    int sig = 0, rc;
    if(*held) {
      if((rc = webfull_trace_continue(pid, *held)) == 0) { *held = 0; continue; }
      if(rc == -ESRCH) return rc;
    } else {
      if((rc = webfull_trace_wait(pid, &sig)) < 0) return rc;
      if(rc > 0 && sig == WEBFULL_STOP) return 0;
      if(rc > 0) { *held = sig; continue; }
    }
    if(mono_ms() >= until) return -ETIMEDOUT;
    usleep(500);
  }
}

static int
change_stopped(int pid, const webfull_edit_t *list, int count) {
  for(int i = 0; i < count; i++) {
    uint8_t now[sizeof(list[0].from)];
    int rc = webfull_trace_copy(0, pid, list[i].at, now, list[i].len);
    if(rc) return rc;
    if(memcmp(now, list[i].from, list[i].len)) return -ESTALE;
  }
  for(int i = 0; i < count; i++) {
    uint8_t to[sizeof(list[0].to)];
    memcpy(to, list[i].to, sizeof(to));
    int rc = webfull_trace_copy(1, pid, list[i].at, to, list[i].len);
    if(rc) return rc;
  }
  return 0;
}

/* Stops the menu, changes all of list - or nothing when a place no longer holds its old bytes - and lets it run on, whatever happened. A
   menu that did not stop in time is still waited for: it can only be let go once it has. back: the change puts the sizes back, also while
   the app ends. */
static int
menu_change(int pid, const webfull_edit_t *list, int count, int back) {
  int rc = webfull_identity(WEBFULL_DEBUGGER);
  if(rc == 0) {
    __atomic_store_n(&g_attached, 1, __ATOMIC_SEQ_CST);                      /* first this, then the question whether the app ends */
    if(__atomic_load_n(&g_no_attach, __ATOMIC_SEQ_CST) || (__atomic_load_n(&g_closing, __ATOMIC_SEQ_CST) && !back)) rc = -ECANCELED;
    else if((rc = webfull_trace_attach(pid)) == 0) {
      int held = 0, still = wait_stopped(pid, &held, STOP_WAIT_MS);
      rc = still ? still : change_stopped(pid, list, count);
      if(still == -ETIMEDOUT) still = wait_stopped(pid, &held, STOP_LATE_MS);
      for(int t = 0; still == 0 && t < STOP_LATE_MS; t += 10) {
        still = webfull_trace_detach(pid);
        if(still == 0 || still == -ESRCH) break;
        still = 0;
        usleep(10 * 1000);
      }
      if(still == -ETIMEDOUT)
        SAY("Vollbild im Browser: Das Menü der Konsole hat nicht geantwortet. Reagiert es nicht mehr, starte die Konsole neu.");   /* nicht übersetzt */
    }
    __atomic_store_n(&g_attached, 0, __ATOMIC_SEQ_CST);
  }
  const int again = webfull_identity(WEBFULL_READER);
  return rc ? rc : again;
}


/* -------------------------------------------------------- finding the places */

static unsigned
number(const uint8_t *p, int width) {
  return width == 1 ? p[0] : p[0] | (unsigned)p[1] << 8;
}

static uint32_t
rd32(const uint8_t *p) {
  return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static int
pattern_fits(const pattern_t *s, const uint8_t *p) {
  for(int i = 0; i < s->size; i++)
    if(s->code[i] != ANY && s->code[i] != p[i]) return 0;
  const unsigned v = number(p + s->at, s->width);
  return v == s->from || v == s->to;
}

static int
code_fits(const int16_t *code, int size, const uint8_t *p) {
  for(int i = 0; i < size; i++)
    if(code[i] != ANY && code[i] != p[i]) return 0;
  return 1;
}

static int
toggle_fits(const uint8_t *p) {
  return code_fits(g_toggle_was, TOGGLE_SIZE, p) || code_fits(g_toggle_now, TOGGLE_NEW, p);
}

typedef struct {
  uint64_t at[PATTERNS], toggle;
  int      count[PATTERNS], toggles;
} hits_t;

static int
search_script(int pid, uint64_t script, uint32_t size, uint8_t *buf, hits_t *h) {
  memset(h, 0, sizeof(*h));
  uint8_t first[256] = {0};                  /* most bytes begin no pattern */
  for(int s = 0; s < PATTERNS; s++) first[g_pattern[s].code[0]] = 1;
  first[g_toggle_was[0]] = 1;
  for(uint32_t done = 0; done < size;) {
    const uint32_t want = size - done < READ_BYTES ? size - done : READ_BYTES;
    int rc = webfull_menu_read(pid, script + done, buf, want);
    if(rc) return rc;
    const int last = done + want == size;
    const uint32_t stop = last ? want : want - READ_OVERLAP;
    for(uint32_t i = 0; i < stop; i++) {
      if(!first[buf[i]]) continue;
      for(int s = 0; s < PATTERNS; s++)
        if(buf[i] == g_pattern[s].code[0] && i + g_pattern[s].size <= want && pattern_fits(&g_pattern[s], buf + i)) {
          h->at[s] = script + done + i;
          h->count[s]++;
        }
      if(buf[i] == g_toggle_was[0] && i + TOGGLE_SIZE <= want && toggle_fits(buf + i)) {
        h->toggle = script + done + i;
        h->toggles++;
      }
    }
    if(last) break;
    done += stop;
  }
  return 0;
}

/* Where the parts of a script lie that the code refers to by number: its strings, and the keys and values of the objects it creates. */
typedef struct {
  uint64_t strings, text, keys, values;
  uint32_t strings_count, text_size, keys_size, values_size;
} script_t;

static int
script_parts(int pid, uint64_t script, uint32_t size, script_t *t) {
  uint8_t h[128];
  int rc = webfull_menu_read(pid, script, h, sizeof(h));
  if(rc) return rc;
  static const uint8_t magic[12] = {0xc6, 0x1f, 0xbc, 0x03, 0xc1, 0x03, 0x19, 0x1f, 89, 0, 0, 0};
  if(memcmp(h, magic, sizeof(magic))) return -ENOTSUP;
  /* functions, kinds of strings, hashes of names, strings, long strings, their text, arrays, keys, values: one behind the other */
  const uint64_t part[9] = {16ull * rd32(h + 40), 4ull * rd32(h + 44), 4ull * rd32(h + 48), 4ull * rd32(h + 52), 8ull * rd32(h + 56),
                            rd32(h + 60), rd32(h + 80), rd32(h + 84), rd32(h + 88)};
  uint64_t start[9], at = sizeof(h);
  for(int i = 0; i < 9; i++) {
    start[i] = at;
    at = (at + part[i] + 3) & ~3ull;
  }
  if(at > size) return -ENOTSUP;
  t->strings = script + start[3]; t->strings_count = (uint32_t)(part[3] / 4);
  t->text    = script + start[5]; t->text_size = (uint32_t)part[5];
  t->keys    = script + start[7]; t->keys_size = (uint32_t)part[7];
  t->values  = script + start[8]; t->values_size = (uint32_t)part[8];
  return 0;
}

/* Is string number id of the script this word? */
static int
string_is(int pid, const script_t *t, unsigned id, const char *word) {
  uint8_t e[4];
  char now[32];
  const size_t n = strlen(word);
  if(id >= t->strings_count || webfull_menu_read(pid, t->strings + 4ull * id, e, sizeof(e))) return 0;
  const uint32_t v = rd32(e), at = (v >> 1) & 0x7fffff, len = v >> 24;
  if((v & 1) || len != n || n > sizeof(now) || at + len > t->text_size) return 0;
  return webfull_menu_read(pid, t->text + at, now, n) == 0 && !memcmp(now, word, n);
}

/* Where what lies in a part of the script that the code can point at (it has 16 bits for that), or -1. The first byte holds a kind in its
   upper half and a count in the lower: any count from 2 on will do, the code reads the first two. */
static int
part_find(int pid, uint64_t part, uint32_t size, uint8_t *buf, const uint8_t *what, uint32_t len) {
  if(size > 0x10000u + len) size = 0x10000u + len;
  if(size < len || webfull_menu_read(pid, part, buf, size)) return -1;
  for(uint32_t i = 0; i + len <= size && i <= 0xffff; i++)
    if((buf[i] & 0xf0) == (what[0] & 0xf0) && (buf[i] & 15) >= 2 && !memcmp(buf + i + 1, what + 1, len - 1)) return (int)i;
  return -1;
}

/* The number by which the code near at asks for this word: op is the instruction that reads it, with a number of width bytes. -1: nowhere. */
static int
word_near(int pid, const script_t *t, uint64_t at, uint64_t end, uint8_t *buf, uint8_t op, int width, const char *word) {
  const uint32_t len = end - at < WORDS_NEAR ? (uint32_t)(end - at) : WORDS_NEAR;
  if(webfull_menu_read(pid, at, buf, len)) return -1;
  int no = -1;                                            /* many instructions ask for the same word */
  for(uint32_t i = 0; i + 4 + (uint32_t)width <= len; i++) {
    if(buf[i] != op) continue;
    const int id = (int)number(buf + i + 4, width);
    if(id == no) continue;
    if(string_is(pid, t, (unsigned)id, word)) return id;
    no = id;
  }
  return -1;
}

/* The edit for the square button. 0, or below 0 when anything about the function is not as it was read on FW 12.00. */
static int
toggle_edit(int pid, uint64_t script, uint32_t size, uint64_t function, uint8_t *buf, webfull_edit_t *e) {
  uint8_t c[TOGGLE_SIZE];
  script_t t;
  int rc = webfull_menu_read(pid, function, c, sizeof(c));
  if(rc == 0) rc = script_parts(pid, script, size, &t);
  if(rc) return rc;
  e->at = function;
  e->len = TOGGLE_NEW;
  memcpy(e->from, c, TOGGLE_NEW);
  if(code_fits(g_toggle_now, TOGGLE_NEW, c)) {            /* changed by an earlier run of the app already */
    memcpy(e->to, c, TOGGLE_NEW);
    return string_is(pid, &t, number(c + AT_HIDE_HEADER, 2), "hideHeader") && string_is(pid, &t, c[AT_SET_STATE], "setState") ? 0 : -ENOTSUP;
  }
  const uint8_t width = c[40], height = c[54];
  if(c[45] != width || c[59] != height || c[94] != c[72] || c[95] != c[73] || !string_is(pid, &t, width, "width") ||
     !string_is(pid, &t, height, "height") || !string_is(pid, &t, c[11], "state") || !string_is(pid, &t, number(c + 16, 2), "cardSize") ||
     !string_is(pid, &t, number(c + 34, 2), "sizeM") || !string_is(pid, &t, number(c + 72, 2), "resize") ||
     !string_is(pid, &t, number(c + 100, 2), "DEFAULT") || !string_is(pid, &t, number(c + 105, 2), "preset"))
    return -ENOTSUP;
  /* {width: 1920, height: 1080}: two short string numbers, two whole numbers */
  const uint8_t key[3] = {0x62, width, height};
  const uint8_t value[9] = {0x72, TV_W & 0xff, TV_W >> 8, 0, 0, TV_H & 0xff, TV_H >> 8, 0, 0};
  const int k = part_find(pid, t.keys, t.keys_size, buf, key, sizeof(key));
  const int v = part_find(pid, t.values, t.values_size, buf, value, sizeof(value));
  const int hide = word_near(pid, &t, function, script + size, buf, 0x35, 2, "hideHeader");
  const int set  = word_near(pid, &t, function, script + size, buf, 0x34, 1, "setState");
  if(k < 0 || v < 0 || hide < 0 || set < 0) return -ENOTSUP;
  for(int i = 0; i < TOGGLE_NEW; i++) e->to[i] = (uint8_t)g_toggle_now[i];
  for(unsigned i = 0; i < sizeof(g_toggle_same) / sizeof(g_toggle_same[0]); i++)
    memcpy(e->to + g_toggle_same[i][0], c + g_toggle_same[i][1], g_toggle_same[i][2]);
  e->to[AT_HIDE_HEADER] = (uint8_t)hide; e->to[AT_HIDE_HEADER + 1] = (uint8_t)(hide >> 8);
  e->to[AT_SET_STATE]   = (uint8_t)set;
  e->to[AT_KEYS]        = (uint8_t)k;    e->to[AT_KEYS + 1]        = (uint8_t)(k >> 8);
  e->to[AT_VALUES]      = (uint8_t)v;    e->to[AT_VALUES + 1]      = (uint8_t)(v >> 8);
  return 0;
}

static void
number_edit(webfull_edit_t *e, const pattern_t *s, uint64_t at) {
  memset(e, 0, sizeof(*e));
  e->at = at + s->at;
  e->len = s->width;
  e->from[0] = (uint8_t)s->from; e->from[1] = (uint8_t)(s->from >> 8);
  e->to[0]   = (uint8_t)s->to;   e->to[1]   = (uint8_t)(s->to >> 8);
}

static void
add_place(place_t *list, int *count, int pattern, uint64_t at, int when) {
  place_t *p = &list[(*count)++];
  number_edit(&p->e, &g_pattern[pattern], at);
  p->pattern = (int8_t)pattern;
  p->when = (uint8_t)when;
}

/* Looks through the scripts of the menu. 0 when the page can fill the TV; g_found.square says whether the button can switch, too. Every copy
   of a script must fit: which one the menu uses cannot be told. */
static int
find_places(int pid) {
  uint64_t start = 0, end = 0;
  g_found.pid = 0;
  g_found.square = 0;
  int rc = webfull_identity(WEBFULL_OWN);
  if(rc == 0) rc = webfull_menu_heap(pid, &start, &end);
  if(rc == 0) rc = webfull_identity(WEBFULL_READER);
  if(rc) return rc;
  uint8_t *buf = malloc(READ_BYTES);
  if(!buf) return -ENOMEM;
  place_t place[PLACES_MAX];
  memset(place, 0, sizeof(place));
  int count = 0, scripts = 0, empty = 0, links = 0, sizes = 1, both = 1, browsers = 0, toggles = 1;
  const uint64_t t0 = mono_ms();
  for(uint64_t step = (start + BUNDLE_STEP - 1) & ~(uint64_t)(BUNDLE_STEP - 1);
      step + BUNDLE_STEP <= end && empty < EMPTY_STEPS && scripts < BUNDLES_MAX; step += BUNDLE_STEP) {
    uint8_t head[64];
    if((rc = webfull_menu_read(pid, step + BUNDLE_OFFSET, head, sizeof(head))) != 0) break;
    int blank = 1;
    for(unsigned i = 0; i < sizeof(head); i++) blank &= head[i] == 0;
    empty = blank ? empty + 1 : 0;
    const uint32_t off = rd32(head + 28), size = rd32(head + 36);
    if(memcmp(head, "RNPSHEDR", 8) || off < sizeof(head) || off > 0x10000 || size < 128 || size > SCRIPT_MAX) continue;
    scripts++;
    const uint64_t script = step + BUNDLE_OFFSET + off;
    hits_t h;
    if((rc = search_script(pid, script, size, buf, &h)) != 0) break;
    if(h.count[WIDTH]) {                                  /* only the link script has this one */
      if(++links > COPIES_MAX || h.count[WIDTH] != 1 || h.count[HEIGHT] != 1 || h.count[MAX_W] != 1 || h.count[MAX_H] != 1) sizes = 0;
      else {
        for(int s = WIDTH; s <= MAX_H; s++) add_place(place, &count, s, h.at[s], s <= HEIGHT ? TEMPORARY : ALWAYS);
        if(h.count[BOTH] == 1) add_place(place, &count, BOTH, h.at[BOTH], FOR_SQUARE);
        else both = 0;
      }
    }
    if(h.toggles) {                                       /* and only the browser script this one */
      place_t *t = &place[count];
      if(++browsers > COPIES_MAX || h.toggles != 1 || h.count[MAX_W] != 1 || h.count[MAX_H] != 1 ||
         toggle_edit(pid, script, size, h.toggle, buf, &t->e) != 0)
        toggles = 0;
      else {
        t->pattern = -1;
        t->when = FOR_SQUARE;
        count++;
        add_place(place, &count, MAX_W, h.at[MAX_W], FOR_SQUARE);
        add_place(place, &count, MAX_H, h.at[MAX_H], FOR_SQUARE);
      }
    }
  }
  free(buf);
  if(rc == 0 && (!links || !sizes)) rc = -ENOTSUP;
  /* without a copy of the card's script now, it is enough that this menu had one that could be changed: it loads it with the card */
  const int square = rc == 0 && both && toggles && (browsers || g_square_pid == pid);
  SAY("Vollbild im Browser: %d Skripte des Menüs in %llu ms durchsucht (Fensterlink %d, Browserkarte %d), Fenstergröße %s, Quadrat-Taste %s.",   /* nicht übersetzt */
      scripts, (unsigned long long)(mono_ms() - t0), links, browsers, rc == 0 ? "gefunden" : "nicht gefunden", square ? "gefunden" : "nicht gefunden");
  if(rc) return rc;
  memcpy(g_found.place, place, sizeof(place));
  g_found.count = count;
  g_found.links = links;
  g_found.browsers = browsers;
  g_found.square = square;
  g_found.pid = pid;
  if(square && browsers) g_square_pid = pid;
  return 0;
}


/* ------------------------------------------------------- changing the places */

/* Reads the place with everything around it: an address that the menu uses for something else by now is never written. now: its bytes. */
static int
place_now(const place_t *p, uint8_t *now) {
  uint8_t c[TOGGLE_SIZE];
  const pattern_t *s = p->pattern < 0 ? NULL : &g_pattern[p->pattern];
  const unsigned at = s ? s->at : 0, size = s ? s->size : TOGGLE_SIZE;
  int rc = webfull_menu_read(g_found.pid, p->e.at - at, c, size);
  if(rc) return rc;
  if(s ? !pattern_fits(s, c) : !toggle_fits(c)) return -ESTALE;
  memcpy(now, c + at, p->e.len);
  return memcmp(now, p->e.from, p->e.len) && memcmp(now, p->e.to, p->e.len) ? -ESTALE : 0;
}

/* Brings the menu into the state wanted: the sizes a link opens with (large when full), and unless only_sizes everything else changed. How
   many places were written, or below 0. */
static int
set_places(int full, int only_sizes) {
  webfull_edit_t list[PLACES_MAX];
  uint8_t now[sizeof(list[0].from)];
  int count = 0, rc;
  for(int i = 0; i < g_found.count; i++) {
    const place_t *p = &g_found.place[i];
    if((only_sizes && p->when != TEMPORARY) || (p->when == FOR_SQUARE && !g_found.square)) continue;
    const uint8_t *want = p->when == TEMPORARY && !full ? p->e.from : p->e.to;
    if((rc = place_now(p, now)) == -ESTALE && only_sizes) continue;      /* that copy was loaded anew or is gone: as delivered */
    if(rc) return rc;
    if(!memcmp(now, want, p->e.len)) continue;
    list[count] = p->e;
    memcpy(list[count].from, now, p->e.len);
    memcpy(list[count].to, want, p->e.len);
    count++;
  }
  if(full) g_large = 1;
  if(count == 0) return 0;
  if((rc = menu_change(g_found.pid, list, count, only_sizes)) != 0) return rc;
  for(int i = 0; i < count; i++) {                        /* and what stands there now */
    if((rc = webfull_menu_read(g_found.pid, list[i].at, now, list[i].len)) != 0) return rc;
    if(memcmp(now, list[i].to, list[i].len)) return -EIO;
  }
  return count;
}

/* The sizes a link opens with as delivered again. Other links of the menu would open too large otherwise, so it is tried for a while. */
static int
put_sizes_back(void) {
  int rc = 0;
  for(int i = 0; i < BACK_TRIES; i++) {
    const int closing = __atomic_load_n(&g_closing, __ATOMIC_ACQUIRE);
    const int pid = webfull_menu_pid();
    if(pid >= 0 && pid != g_found.pid) return 0;                             /* another menu: nothing in it is changed */
    if(pid < 0) rc = -EAGAIN;                                                /* could not look: not the same as gone */
    else if((rc = webfull_lock(LOCK_WAIT_MS)) == 0) {
      rc = webfull_identity(WEBFULL_READER);
      if(rc == 0) rc = set_places(0, 1);
      release_identity();
    }
    if(rc >= 0) return 0;
    if(closing && i) break;
    usleep(closing ? 20 * 1000 : BACK_PAUSE_MS * 1000);
  }
  SAY("Vollbild im Browser: Die normale Fenstergröße ließ sich im Menü der Konsole nicht zurückstellen (%d).", rc);   /* nicht übersetzt */
  return rc;
}

/* Under the lock: the places found and changed as the page needs them. Searched anew for every opening (0.2 s on the Slim): what was
   found the last time may be a copy that the menu does not use any more. */
static int
prepare_locked(int pid, int full) {
  int rc = webfull_identity(WEBFULL_READER);
  if(rc) return rc;
  for(int tries = 0;; tries++) {
    if((rc = find_places(pid)) != 0) return rc;
    if(!full && !g_found.square) {
      (void)set_places(0, 1);                             /* nothing is written unless an earlier run left the sizes large */
      return -ENOTSUP;                                    /* nothing to gain over the console's own way to open the browser */
    }
    rc = set_places(full, 0);
    if(rc != -ESTALE || tries) return rc < 0 ? rc : 0;    /* -ESTALE: the menu loaded a script anew between the search and the change */
  }
}

/* Once the page is open: the card's script as the menu has it now. If it loaded it anew with the card, its square button is the console's own
   (to a small card, the title bar stays away); the search finds that copy too, and what is not changed yet is changed. How many places were
   written, or below 0. */
static int
square_again(void) {
  const int menu = g_found.pid;                                              /* a failed search sets g_found.pid to 0 */
  int rc = 0;
  for(int i = 0; i < 3; i++) {
    if(__atomic_load_n(&g_closing, __ATOMIC_ACQUIRE)) return -ECANCELED;
    const int pid = webfull_menu_pid();
    if(pid >= 0 && pid != menu) return 0;                                    /* another menu: it is changed at the next opening */
    if(pid < 0) rc = -EAGAIN;
    else if((rc = webfull_lock(LOCK_WAIT_MS)) == 0) {
      rc = webfull_identity(WEBFULL_READER);
      if(rc == 0) rc = find_places(pid);
      if(rc == 0) rc = g_found.square ? set_places(0, 0) : -ENOTSUP;
      release_identity();
    }
    if(rc >= 0 || rc == -ENOTSUP) return rc;
    usleep(BACK_PAUSE_MS * 1000);
  }
  return rc;
}

static int
prepare(int full) {
  const int pid = webfull_menu_pid();
  if(pid <= 0) return -ESRCH;
  int rc = webfull_lock(LOCK_WAIT_MS);
  if(rc) return rc;
  rc = prepare_locked(pid, full);
  release_identity();
  return rc;
}


/* ------------------------------------------------------------- the opening */

/* s percent-encoded behind the n characters of out; the new length, or cap when it does not fit. */
static size_t
percent(char *out, size_t cap, size_t n, const char *s) {
  for(; *s; s++) {
    const unsigned char c = (unsigned char)*s;
    if(n + 4 > cap) return cap;
    if((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || strchr("-_.~", c)) out[n++] = (char)c;
    else n += (size_t)snprintf(out + n, cap - n, "%%%02X", c);
  }
  out[n] = 0;
  return n;
}

static int
open_link(const char *url, int full, int square) {
  char param[320], uri[1280];
  /* only this app's own addresses come here (server.c): nothing in them needs escaping in JSON */
  if(strpbrk(url, "\"\\") ||
     snprintf(param, sizeof(param), "{\"url\":\"%s\",\"size\":\"m\",\"enableSplitScreen\":%s,\"hideHeader\":%s}", url,
              square ? "true" : "false", full ? "true" : "false") >= (int)sizeof(param))
    return -EINVAL;
  size_t n = (size_t)snprintf(uri, sizeof(uri), "pscontrolcenter:main?target=action-card&type=ActionCardWebBrowser&mode=selected&anchor=");
  n = percent(uri, sizeof(uri), n, "{\"vertical\":\"center\",\"horizontal\":\"center\"}");
  if(n < sizeof(uri)) n += (size_t)snprintf(uri + n, sizeof(uri) - n, "&param=");
  if(n < sizeof(uri)) n = percent(uri, sizeof(uri), n, param);
  if(n >= sizeof(uri)) return -EINVAL;
  return webfull_open_link(uri) == 0 ? 0 : -ECONNREFUSED;
}

/* Waits for the page, then puts the sizes back and looks at the card's script once more. Without a page (arg) only the sizes. */
static void *
back_thread(void *arg) {
  int waited = 0;
  if(arg) {
    (void)put_sizes_back();
    __atomic_store_n(&g_busy, 0, __ATOMIC_RELEASE);
    return NULL;
  }
  const int limit = g_large ? PAGE_WAIT_MS : WINDOW_WAIT_MS;
  while(!__atomic_load_n(&g_seen, __ATOMIC_ACQUIRE) && !__atomic_load_n(&g_closing, __ATOMIC_ACQUIRE) && waited < limit) {
    usleep(50 * 1000);
    waited += 50;
  }
  const int seen = __atomic_load_n(&g_seen, __ATOMIC_ACQUIRE), large = g_large, square = g_found.square;
  const int rc = large ? put_sizes_back() : 0;
  if(large && seen) SAY("Vollbild im Browser: Seite nach %d ms geöffnet, Fenstergröße zurückgestellt (%d).", waited, rc);   /* nicht übersetzt */
  else if(large) SAY("Vollbild im Browser: Die Seite hat sich nach %d ms noch nicht gemeldet, Fenstergröße zurückgestellt (%d).", waited, rc);   /* nicht übersetzt */
  if(seen && square) {
    const int again = square_again();
    SAY("Vollbild im Browser: Quadrat-Taste nach dem Öffnen geprüft, Browserkarte %d, %d Stellen neu umgestellt.", g_found.browsers, again);   /* nicht übersetzt */
  }
  __atomic_store_n(&g_busy, 0, __ATOMIC_RELEASE);
  return NULL;
}

int
webfull_open(const char *url, unsigned long long token, int full) {
  if(!url || __atomic_load_n(&g_closing, __ATOMIC_ACQUIRE)) return -EINVAL;
  if(__atomic_exchange_n(&g_busy, 1, __ATOMIC_ACQ_REL)) return __atomic_load_n(&g_seen, __ATOMIC_ACQUIRE) ? -EALREADY : -EBUSY;
  __atomic_store_n(&g_token, token, __ATOMIC_RELEASE);
  __atomic_store_n(&g_seen, 0, __ATOMIC_RELEASE);
  g_large = 0;
  int rc = prepare(full);
  if(rc == 0) rc = open_link(url, full, g_found.square);
  if(rc) SAY("Vollbild im Browser: Das Menü der Konsole ließ sich nicht umstellen (%d).", rc);   /* nicht übersetzt */
  /* afterwards: sizes to put back, or a page with the square button whose card is looked at once it is open */
  if(!g_large && (rc || !g_found.square)) {
    __atomic_store_n(&g_busy, 0, __ATOMIC_RELEASE);
    return rc;
  }
  /* the thread has g_busy from here on */
  void *const no_page = rc ? &g_large : NULL;
  pthread_t th;
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
  pthread_attr_setstacksize(&attr, 256 * 1024);          /* as the formatter's other threads: the console's default is 64 KiB */
  const int made = pthread_create(&th, &attr, back_thread, no_page);
  pthread_attr_destroy(&attr);
  if(made != 0) back_thread(no_page);
  return rc;
}

void
webfull_page_seen(const char *query) {
  if(!query || !__atomic_load_n(&g_busy, __ATOMIC_ACQUIRE) || __atomic_load_n(&g_seen, __ATOMIC_ACQUIRE)) return;
  char mark[32];
  const int n = snprintf(mark, sizeof(mark), "t=%llu", __atomic_load_n(&g_token, __ATOMIC_ACQUIRE));
  for(const char *p = query; (p = strstr(p, mark)) != NULL; p += n)
    if((p == query || p[-1] == '&') && (p[n] == 0 || p[n] == '&')) {
      __atomic_store_n(&g_seen, 1, __ATOMIC_RELEASE);
      return;
    }
}

int
webfull_busy(void) {
  return __atomic_load_n(&g_busy, __ATOMIC_ACQUIRE);
}

void
webfull_forbid(void) {
  __atomic_store_n(&g_no_attach, 1, __ATOMIC_SEQ_CST);
}

int
webfull_held(void) {
  return __atomic_load_n(&g_attached, __ATOMIC_SEQ_CST);
}

void
webfull_shutdown(void) {
  __atomic_store_n(&g_closing, 1, __ATOMIC_SEQ_CST);
  /* a menu that is held while its debugger ends would end with it: that is waited for, whatever it takes */
  for(int t = 0; t < SHUTDOWN_WAIT_MS && __atomic_load_n(&g_busy, __ATOMIC_ACQUIRE); usleep(10 * 1000))
    if(!__atomic_load_n(&g_attached, __ATOMIC_SEQ_CST)) t += 10;
  /* whoever still waits for the lock finds this and leaves the menu alone; who took the menu just before is waited for */
  __atomic_store_n(&g_no_attach, 1, __ATOMIC_SEQ_CST);
  while(__atomic_load_n(&g_attached, __ATOMIC_SEQ_CST)) usleep(10 * 1000);
}

#ifdef WEBFULL_TEST
void
webfull_test_wait(void) {
  while(__atomic_load_n(&g_busy, __ATOMIC_ACQUIRE)) usleep(1000);
}

void
webfull_test_reset(void) {
  webfull_test_wait();
  memset(&g_found, 0, sizeof(g_found));
  g_square_pid = 0;
  g_closing = g_no_attach = g_seen = 0;
  g_token = 0;
}
#endif
