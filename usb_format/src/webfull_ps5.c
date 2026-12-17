/* What webfull.c needs of the console: the menu's process and memory, the steps of a debugger, the link that opens a card.
 * Taken over from PS5 Cooling & System Center (src/webfull.c); the comments stay in English so that the two can be compared. */
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/ptrace.h>
#include <sys/syscall.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <ps5/kernel.h>

#include "platform_ps5.h"
#include "webfull.h"

_Static_assert(SIGSTOP == WEBFULL_STOP, "SIGSTOP");

#define AUTHID_READER   0x4800000000000006ULL    /* as the SDK's mdbg_copyout() takes it */
#define AUTHID_DEBUGGER 0x4800000000010003ULL
#define SYS_MDBG        0x23d

int
webfull_menu_pid(void) {
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
  for(int attempt = 0; attempt < 3; attempt++) {
    size_t size = 0;
    if(sysctl(mib, 4, NULL, &size, NULL, 0) != 0 || size == 0) return -1;
    size += size / 8 + sizeof(struct kinfo_proc);       /* processes that start meanwhile */
    char *table = malloc(size);
    if(!table) return -1;
    if(sysctl(mib, 4, table, &size, NULL, 0) != 0) { free(table); continue; }
    int pid = 0;
    const size_t need = offsetof(struct kinfo_proc, ki_comm) + sizeof(((struct kinfo_proc *)0)->ki_comm);
    for(size_t off = 0; off + need <= size;) {
      const struct kinfo_proc *ki = (const struct kinfo_proc *)(const void *)(table + off);
      if(ki->ki_structsize < (int)need) break;
      if(!strncmp(ki->ki_comm, "SceShellUI", sizeof(ki->ki_comm))) { pid = (int)ki->ki_pid; break; }
      off += (size_t)ki->ki_structsize;
    }
    free(table);
    return pid;
  }
  return -1;
}

int
webfull_menu_heap(int pid, uint64_t *start, uint64_t *end) {
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, pid};
  size_t size = 0;
  if(sysctl(mib, 4, NULL, &size, NULL, 0) < 0) return -errno;
  size += size / 4 + 4096;                   /* the menu goes on mapping while it is asked */
  char *map = malloc(size);
  if(!map) return -ENOMEM;
  if(sysctl(mib, 4, map, &size, NULL, 0) < 0) { int e = errno; free(map); return -e; }
  *start = *end = 0;
  const size_t need = offsetof(struct kinfo_vmentry, kve_protection) + sizeof(int);
  for(size_t off = 0; off + need <= size;) {
    const struct kinfo_vmentry *e = (const struct kinfo_vmentry *)(const void *)(map + off);
    if(e->kve_structsize < (int)need) break;
    if((e->kve_type == KVME_TYPE_DEFAULT || e->kve_type == KVME_TYPE_SWAP) &&
       e->kve_protection == (KVME_PROT_READ | KVME_PROT_WRITE) && e->kve_end - e->kve_start > *end - *start) {
      *start = e->kve_start;
      *end   = e->kve_end;
    }
    off += (size_t)e->kve_structsize;
  }
  free(map);
  return *end ? 0 : -ENOENT;
}

int
webfull_lock(int wait_ms) {
  for(int t = 0; !plat_identity_trylock(); t += 10) {
    if(t >= wait_ms) return -EAGAIN;
    usleep(10 * 1000);
  }
  return 0;
}

void
webfull_unlock(void) {
  plat_identity_unlock();
}

/* Only under the lock. Only the authority id changes: user, folders and rights stay as they are. OWN must not fail: it is tried for a while. */
int
webfull_identity(int who) {
  static uint64_t own;
  const int self = getpid();
  int rc = 0;
  if(who != WEBFULL_OWN) {
    plat_kernel_lock();
    if(!own && !(own = kernel_get_ucred_authid(self))) rc = -EPERM;
    else if(kernel_set_ucred_authid(self, who == WEBFULL_READER ? AUTHID_READER : AUTHID_DEBUGGER) != 0) rc = -EPERM;
    plat_kernel_unlock();
    return rc;
  }
  for(int i = 0; own && i < 20; i++) {
    if(i) usleep(5 * 1000);
    plat_kernel_lock();
    rc = kernel_set_ucred_authid(self, own) == 0 ? 0 : -EPERM;
    plat_kernel_unlock();
    if(rc == 0) own = 0;                     /* otherwise the next call tries again */
  }
  return rc;
}

/* Reads the menu's memory without stopping it. The call behind the SDK's mdbg_copyout(), which would change the whole app's identity there
   and back for each read. As READER only. */
int
webfull_menu_read(int pid, uint64_t at, void *out, size_t len) {
  uint64_t what[8] = {1, 0x12};                                              /* 0x12: copy out of the process */
  struct { int32_t pid, pad; uint64_t at, buf, left; } io = {pid, 0, at, (uint64_t)(uintptr_t)out, len};
  memset(out, 0, len);                       /* what was not read is no pattern */
  for(;;) {
    struct { int32_t status, pad; uint64_t done, more[4]; } res = {0};
    errno = 0;
    if((int)__syscall(SYS_MDBG, what, &io, &res) == -1) return -(errno ? errno : EIO);
    if(res.status == 0 || res.done == 0 || res.done >= io.left) return 0;      /* as the SDK does */
    io.at += res.done;
    io.buf += res.done;
    io.left -= res.done;
  }
}

static int
trace(int request, int pid, void *addr, int data) {
  errno = 0;
  return __syscall(SYS_ptrace, request, pid, addr, data) ? -(errno ? errno : EIO) : 0;
}

/* The steps of a debugger, each as DEBUGGER only. */
int webfull_trace_attach(int pid)            { return trace(PT_ATTACH, pid, NULL, 0); }
int webfull_trace_continue(int pid, int sig) { return trace(PT_CONTINUE, pid, (void *)1, sig); }
int webfull_trace_detach(int pid)            { return trace(PT_DETACH, pid, (void *)1, 0); }

int
webfull_trace_wait(int pid, int *sig) {
  int st = 0;
  const int rc = waitpid(pid, &st, WNOHANG);
  if(rc < 0) return errno == EINTR ? 0 : -ESRCH;
  if(rc == 0) return 0;
  if(!WIFSTOPPED(st)) return -ESRCH;
  *sig = WSTOPSIG(st);
  return 1;
}

int
webfull_trace_copy(int write, int pid, uint64_t at, void *data, size_t len) {
  struct ptrace_io_desc io = {.piod_op = write ? PIOD_WRITE_D : PIOD_READ_D, .piod_offs = (void *)(uintptr_t)at, .piod_addr = data,
                              .piod_len = len};
  int rc = trace(PT_IO, pid, &io, 0);
  return rc ? rc : io.piod_len == len ? 0 : -EIO;
}

int
webfull_open_link(const char *uri) {
  return plat_open_link(uri);
}
