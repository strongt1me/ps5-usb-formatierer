/* The browser app over the whole TV, and the square button that switches it. See webfull.c. */
#ifndef WEBFULL_H
#define WEBFULL_H

#include <stddef.h>
#include <stdint.h>

/* Opens url (an address of this app's page that carries t=<token>) in the console's browser through the menu's own link: full 1 over the whole
   TV, 0 as the usual card with the browser's title bar. Where the menu allows it, the square button switches between the two. 0 = asked. Below 0 nothing was opened and the menu is as before: -ENOTSUP the menu of this firmware looks different, -EBUSY the page is
   being opened right now, -EALREADY it is open and only the sizes are still to be put back, -EAGAIN another task of the app holds the lock it needs, anything else the console refused. */
int webfull_open(const char *url, unsigned long long token, int full);

/* The page was asked for with this query (server.c): the menu has read the sizes by then, they are put back. */
void webfull_page_seen(const char *query);

/* The app is about to end: puts the sizes back now, starts no change any more, and waits: a second at most for the sizes, but always until
   the menu runs freely. The menu ends with a program that ends while it holds it. */
void webfull_shutdown(void);

/* 1 from the opening until the sizes are put back and the card is looked at once more (about a second, 20 at the most): the program takes
   another identity in that time. */
int webfull_busy(void);

/* The last messages about the menu, one per line, with the time: for /api/diag. */
void webfull_report(char *out, size_t n);

/* From here on the menu is not taken any more. For a signal handler that ends the process at once: first this, then webfull_held(). */
void webfull_forbid(void);

/* 1 while the menu is held: whoever ends the process waits for it. For a signal handler, too. */
int webfull_held(void);

/* One place of the menu to change: len bytes at address at. */
typedef struct {
  uint64_t at;
  uint8_t  len, from[104], to[104];
} webfull_edit_t;

/* ---- What webfull.c needs of the console: webfull_ps5.c, in the test played by test/webfull_test.c */

enum { WEBFULL_OWN, WEBFULL_READER, WEBFULL_DEBUGGER };   /* whose identity the program has (webfull_identity) */
#define WEBFULL_STOP 17                                   /* SIGSTOP as the console counts: the stop that attaching asks for */

int  webfull_menu_pid(void);                              /* 0: it does not run. Below 0: could not look */
/* The menu's largest private memory range: its scripts are loaded there. */
int  webfull_menu_heap(int pid, uint64_t *start, uint64_t *end);
/* Reads the menu's memory without stopping it. As READER only. */
int  webfull_menu_read(int pid, uint64_t at, void *out, size_t len);
/* The lock for changes of the program's identity, which is the whole process's. 0, or -EAGAIN after wait_ms. */
int  webfull_lock(int wait_ms);
void webfull_unlock(void);
int  webfull_identity(int who);                           /* only under the lock */
/* The steps of a debugger, each as DEBUGGER only. */
int  webfull_trace_attach(int pid);
int  webfull_trace_continue(int pid, int sig);
int  webfull_trace_detach(int pid);
int  webfull_trace_wait(int pid, int *sig);               /* 0: nothing new. 1: it stands still, *sig says for which signal. Below 0: gone */
int  webfull_trace_copy(int write, int pid, uint64_t at, void *data, size_t len);
int  webfull_open_link(const char *uri);

#ifdef WEBFULL_TEST
void webfull_test_reset(void);
void webfull_test_wait(void);          /* until the sizes are put back */
#endif

#endif
