/* kill -9: shared helpers. File bookkeeping and /proc inspection.
 *
 * The /proc code uses the same interface pidin uses: open /proc/<pid>/as and
 * devctl() DCMD_PROC_INFO (process), DCMD_PROC_MAPDEBUG_BASE (executable path)
 * and DCMD_PROC_TIDSTATUS (each thread's state, priority and blocked-on info).
 */
#include "k9.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef __QNXNTO__
#include <devctl.h>
#include <sys/procfs.h>
#include <sys/states.h>
#include <sys/neutrino.h>
#endif

int k9_color = 1;

int k9_mkdirs(const char *path)
{
    char tmp[256];
    snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') { *p = 0; mkdir(tmp, 0777); *p = '/'; }
    }
    return (mkdir(tmp, 0777) == 0 || errno == EEXIST) ? 0 : -1;
}

int k9_read_int(const char *path, int dflt)
{
    char buf[32];
    if (!k9_read_str(path, buf, sizeof buf)) return dflt;
    return atoi(buf);
}

int k9_write_int(const char *path, int v)
{
    char buf[32];
    snprintf(buf, sizeof buf, "%d\n", v);
    return k9_write_str(path, buf);
}

int k9_write_str(const char *path, const char *s)
{
    char tmp[300];
    snprintf(tmp, sizeof tmp, "%s.tmp%d", path, (int)getpid());
    FILE *f = fopen(tmp, "w");
    if (!f) return -1;
    fputs(s, f);
    fclose(f);
    return rename(tmp, path);
}

char *k9_read_str(const char *path, char *buf, size_t len)
{
    FILE *f = fopen(path, "r");
    if (!f) return NULL;
    size_t n = fread(buf, 1, len - 1, f);
    fclose(f);
    buf[n] = 0;
    while (n && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
    return buf;
}

int k9_append(const char *path, const char *fmt, ...)
{
    FILE *f = fopen(path, "a");
    if (!f) return -1;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fclose(f);
    return 0;
}

int k9_copy(const char *src, const char *dst)
{
    FILE *in = fopen(src, "r");
    if (!in) return -1;
    FILE *out = fopen(dst, "w");
    if (!out) { fclose(in); return -1; }
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0) fwrite(buf, 1, n, out);
    fclose(in);
    fclose(out);
    return 0;
}

int k9_file_contains(const char *path, const char *needle)
{
    char buf[8192];
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    return strstr(buf, needle) != NULL;
}

int k9_run_capture(const char *cmd, char *out, size_t len)
{
    FILE *p = popen(cmd, "r");
    if (!p) { if (out && len) out[0] = 0; return -1; }
    size_t n = 0;
    if (out && len) {
        size_t r;
        while (n < len - 1 && (r = fread(out + n, 1, len - 1 - n, p)) > 0) n += r;
        out[n] = 0;
    } else {
        char sink[256];
        while (fread(sink, 1, sizeof sink, p) > 0) {}
    }
    int st = pclose(p);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

void k9_rm_rf(const char *path)
{
    DIR *d = opendir(path);
    if (!d) { unlink(path); return; }
    struct dirent *e;
    char sub[512];
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        snprintf(sub, sizeof sub, "%s/%s", path, e->d_name);
        struct stat st;
        if (lstat(sub, &st) == 0 && S_ISDIR(st.st_mode)) k9_rm_rf(sub);
        else unlink(sub);
    }
    closedir(d);
    rmdir(path);
}

void k9_unit_path(char *buf, size_t len, const char *name, const char *ext)
{
    snprintf(buf, len, K9_RUN "/%s.%s", name, ext);
}

int k9_unit_gen(const char *name)
{
    char p[128];
    k9_unit_path(p, sizeof p, name, "gen");
    return k9_read_int(p, 0);
}

pid_t k9_unit_pid(const char *name)
{
    char p[128];
    k9_unit_path(p, sizeof p, name, "pid");
    pid_t pid = k9_read_int(p, 0);
    if (pid <= 0) return 0;
    k9_proc_t pi;
    if (k9_proc_info(pid, &pi) != 0) return 0;
    if (strcmp(pi.name, name) != 0) return 0;   /* pid recycled by something else */
    return pid;
}

int k9_unit_connect(const char *name)
{
#ifdef __QNXNTO__
    char p[128], buf[64];
    k9_unit_path(p, sizeof p, name, "chid");
    if (!k9_read_str(p, buf, sizeof buf)) return -1;
    int pid = 0, chid = -1;
    if (sscanf(buf, "%d %d", &pid, &chid) != 2 || k9_unit_pid(name) != pid) return -1;
    return ConnectAttach(0, pid, chid, _NTO_SIDE_CHANNEL, 0);
#else
    (void)name;
    return -1;
#endif
}

/* ------------------------------------------------------------------ /proc */

#ifdef __QNXNTO__

static int open_as(pid_t pid)
{
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/as", (int)pid);
    return open(path, O_RDONLY);
}

int k9_proc_info(pid_t pid, k9_proc_t *out)
{
    memset(out, 0, sizeof *out);
    int fd = open_as(pid);
    if (fd < 0) return -1;
    procfs_info info;
    if (devctl(fd, DCMD_PROC_INFO, &info, sizeof info, NULL) != EOK) { close(fd); return -1; }
    out->pid = info.pid;
    out->parent = info.parent;
    out->uid = info.uid;
    out->euid = info.euid;
    out->nthreads = (int)info.num_threads;
    out->base_priority = info.priority;
    out->usr1_pending = sigismember(&info.sig_pending, SIGUSR1) == 1;

    struct { procfs_debuginfo info; char buf[256]; } map;
    memset(&map, 0, sizeof map);
    map.info.vaddr = info.base_address;
    if (devctl(fd, DCMD_PROC_MAPDEBUG_BASE, &map, sizeof map, NULL) == EOK) {
        const char *b = strrchr(map.info.path, '/');
        snprintf(out->name, sizeof out->name, "%s", b ? b + 1 : map.info.path);
    } else if (pid == 1) {
        snprintf(out->name, sizeof out->name, "procnto");
    }
    close(fd);
    return 0;
}

int k9_proc_threads(pid_t pid, k9_thread_t *out, int max)
{
    int fd = open_as(pid);
    if (fd < 0) return 0;
    int n = 0;
    for (int tid = 1; n < max; tid++) {
        procfs_status st;
        memset(&st, 0, sizeof st);
        st.tid = tid;
        if (devctl(fd, DCMD_PROC_TIDSTATUS, &st, sizeof st, NULL) != EOK) break;
        if ((int)st.tid < tid) break;
        tid = st.tid;  /* the kernel returns the next existing thread >= tid */
        k9_thread_t *t = &out[n++];
        memset(t, 0, sizeof *t);
        t->tid = st.tid;
        t->state = st.state;
        t->priority = st.priority;
        t->real_priority = st.real_priority;
        t->usr1_pending = sigismember(&st.sig_pending, SIGUSR1) == 1;
        if (st.state == STATE_SEND || st.state == STATE_REPLY) {
            t->blocked_pid = st.blocked.connect.pid;
            t->blocked_chid = st.blocked.connect.chid;
        } else if (st.state == STATE_RECEIVE) {
            t->blocked_chid = st.blocked.channel.chid;
        }
    }
    close(fd);
    return n;
}

const char *k9_state_name(int s)
{
    switch (s) {
    case STATE_DEAD: return "DEAD";
    case STATE_RUNNING: return "RUNNING";
    case STATE_READY: return "READY";
    case STATE_STOPPED: return "STOPPED";
    case STATE_SEND: return "SEND";
    case STATE_RECEIVE: return "RECEIVE";
    case STATE_REPLY: return "REPLY";
    case STATE_WAITPAGE: return "WAITPAGE";
    case STATE_SIGSUSPEND: return "SIGSUSPEND";
    case STATE_SIGWAITINFO: return "SIGWAITINFO";
    case STATE_NANOSLEEP: return "NANOSLEEP";
    case STATE_MUTEX: return "MUTEX";
    case STATE_CONDVAR: return "CONDVAR";
    case STATE_JOIN: return "JOIN";
    case STATE_INTR: return "INTR";
    case STATE_SEM: return "SEM";
    default: return "OTHER";
    }
}

#else  /* host build stubs, so the CLI's pure logic can be compiled and unit-tested on a dev box */

int k9_proc_info(pid_t pid, k9_proc_t *out) { (void)pid; memset(out, 0, sizeof *out); return -1; }
int k9_proc_threads(pid_t pid, k9_thread_t *out, int max) { (void)pid; (void)out; (void)max; return 0; }
const char *k9_state_name(int s) { (void)s; return "?"; }

#endif

int k9_find_by_name(const char *name, pid_t *pids, int max)
{
    DIR *d = opendir("/proc");
    if (!d) return 0;
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) && n < max) {
        char *end;
        long pid = strtol(e->d_name, &end, 10);
        if (*end || pid <= 1) continue;
        k9_proc_t pi;
        if (k9_proc_info((pid_t)pid, &pi) == 0 && !strcmp(pi.name, name)) pids[n++] = (pid_t)pid;
    }
    closedir(d);
    return n;
}
