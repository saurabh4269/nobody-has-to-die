/* kill -9: k9u, the unit program. One binary, many roles.
 *
 * Units are started through links that carry the unit's name (e.g. /proc/boot/beacon -> k9u),
 * so pidin shows "beacon", not "k9u". Usage:  <unit-name> [role] [options]
 * With no role, the unit's default role comes from its name (see default_role()).
 *
 * Every unit, on start:
 *   - increments /tmp/k9/run/<name>.gen and writes /tmp/k9/run/<name>.pid
 *   - appends human-readable events to /tmp/k9/run/<name>.log
 *   - servers publish "<pid> <chid>" in /tmp/k9/run/<name>.chid so clients can ConnectAttach()
 *   - records every SIGUSR1 it receives in /tmp/k9/run/<name>.signals
 */
/* thermod uses the standard iofunc OCB and attribute structures */
struct _iofunc_ocb;
struct _iofunc_attr;
#define RESMGR_OCB_T    struct _iofunc_ocb
#define RESMGR_HANDLE_T struct _iofunc_attr

#include "k9.h"
#include "k9msg.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/iomsg.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <sys/iofunc.h>
#include <sys/resmgr.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <pthread.h>
#include <dirent.h>
#include <spawn.h>
#include <sched.h>

static const char *g_name = "k9u";
static char g_log[128];
static char g_sigfile[128];
static volatile sig_atomic_t g_stop;
static volatile sig_atomic_t g_stop_sig;
static volatile sig_atomic_t g_usr1;

static void ulog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void ulog(const char *fmt, ...)
{
    char line[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    k9_append(g_log, "[gen %d pid %d] %s\n", k9_unit_gen(g_name), (int)getpid(), line);
}

static void on_term(int sig) { g_stop = 1; g_stop_sig = sig; }

/* SIGUSR1 is the "non-lethal poke" of level 3. The handler only uses async-signal-safe calls. */
static void on_usr1(int sig)
{
    (void)sig;
    g_usr1++;
    int fd = open(g_sigfile, O_WRONLY | O_APPEND | O_CREAT, 0666);
    if (fd >= 0) { (void)!write(fd, "SIGUSR1\n", 8); close(fd); }
}

static void unit_register(void)
{
    char p[128];
    k9_mkdirs(K9_RUN);
    k9_unit_path(p, sizeof p, g_name, "gen");
    int gen = k9_read_int(p, 0) + 1;
    k9_write_int(p, gen);
    k9_unit_path(p, sizeof p, g_name, "pid");
    k9_write_int(p, getpid());
    k9_unit_path(g_log, sizeof g_log, g_name, "log");
    k9_unit_path(g_sigfile, sizeof g_sigfile, g_name, "signals");
    ulog("started (uid %d)", (int)getuid());
}

static void unit_note(const char *ext, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void unit_note(const char *ext, const char *fmt, ...)
{
    char p[128], v[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(v, sizeof v, fmt, ap);
    va_end(ap);
    k9_unit_path(p, sizeof p, g_name, ext);
    k9_write_str(p, v);
}

static void publish_chid(int chid, int flags)
{
    unit_note("chid", "%d %d\n", (int)getpid(), chid);
    unit_note("chan", "%s\n", (flags & _NTO_CHF_UNBLOCK) ? "_NTO_CHF_UNBLOCK" : "0");
}

static void nap_ms(int ms)
{
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

/* Connect to another unit's published channel, waiting for it to appear. */
static int connect_unit(const char *name, int wait_s)
{
    for (int i = 0; i <= wait_s * 10 && !g_stop; i++) {
        int coid = k9_unit_connect(name);
        if (coid != -1) return coid;
        nap_ms(100);
    }
    return -1;
}

/* Reply to the housekeeping messages a name_attach() channel receives. Returns 1 if handled. */
static int handle_sys_msg(int rcvid, struct _pulse *hdr)
{
    if (hdr->type == _IO_CONNECT) { MsgReply(rcvid, EOK, NULL, 0); return 1; }
    if (hdr->type > _IO_BASE && hdr->type <= _IO_MAX) { MsgError(rcvid, ENOSYS); return 1; }
    return 0;
}

static const char *opt(int argc, char **argv, const char *key, const char *dflt)
{
    for (int i = 0; i < argc - 1; i++) if (!strcmp(argv[i], key)) return argv[i + 1];
    return dflt;
}

static int flag(int argc, char **argv, const char *key)
{
    for (int i = 0; i < argc; i++) if (!strcmp(argv[i], key)) return 1;
    return 0;
}

/* Read "key=value" from a small config file. */
static const char *conf_get(const char *path, const char *key, char *buf, size_t len, const char *dflt)
{
    char text[2048];
    if (!path || !k9_read_str(path, text, sizeof text)) { snprintf(buf, len, "%s", dflt); return buf; }
    size_t kl = strlen(key);
    for (char *line = strtok(text, "\n"); line; line = strtok(NULL, "\n")) {
        while (*line == ' ' || *line == '\t') line++;
        if (*line == '#') continue;
        if (!strncmp(line, key, kl) && line[kl] == '=') {
            char *v = line + kl + 1, *e = v + strlen(v);
            while (e > v && (e[-1] == ' ' || e[-1] == '\r')) *--e = 0;
            snprintf(buf, len, "%s", v);
            return buf;
        }
    }
    snprintf(buf, len, "%s", dflt);
    return buf;
}

/* ------------------------------------------------------------- role: beacon
 * An idle daemon (levels 1, 2). RECEIVE-blocked on its named channel; answers pings.
 * --conf FILE: read version=... from FILE (level 2's lab config). */
static int role_beacon(int argc, char **argv)
{
    char vbuf[32];
    const char *version = opt(argc, argv, "--version", NULL);
    if (!version) version = conf_get(opt(argc, argv, "--conf", NULL), "version", vbuf, sizeof vbuf, "v1");
    unit_note("version", "%s\n", version);
    ulog("online, running config %s", version);

    name_attach_t *att = name_attach(NULL, g_name, 0);
    if (!att) { ulog("name_attach failed: %s", strerror(errno)); return 1; }

    union { struct _pulse pulse; k9_msg_t msg; } in;
    while (!g_stop) {
        int rcvid = MsgReceive(att->chid, &in, sizeof in, NULL);
        if (rcvid == -1) { if (errno == EINTR) continue; break; }
        if (rcvid == 0) {
            if (in.pulse.code == _PULSE_CODE_DISCONNECT) ConnectDetach(in.pulse.scoid);
            continue;
        }
        if (handle_sys_msg(rcvid, &in.pulse)) continue;
        k9_reply_t r = { .status = 0 };
        snprintf(r.text, sizeof r.text, "%s %s gen %d alive", g_name, version, k9_unit_gen(g_name));
        MsgReply(rcvid, EOK, &r, sizeof r);
    }
    ulog("stopping: %s", g_stop_sig == SIGTERM ? "SIGTERM" : "SIGINT");
    name_detach(att, 0);
    return 0;
}

/* ------------------------------------------------------------- role: link
 * Level 3. A server that forwards each request downstream with MsgSend and replies upstream.
 *   --next NAME   downstream unit
 *   --unblock     create the channel with _NTO_CHF_UNBLOCK: a signal to a client REPLY-blocked on
 *                 this unit does not unblock it; this unit gets an unblock pulse instead (and,
 *                 being stubborn, ignores it).
 *   --wedge       receive one request and never reply (a driver waiting for hardware).
 * When its own MsgSend fails (e.g. EINTR because a signal interrupted it), it replies "degraded". */
static int role_link(int argc, char **argv)
{
    const char *next = opt(argc, argv, "--next", NULL);
    int flags = flag(argc, argv, "--unblock") ? _NTO_CHF_UNBLOCK : 0;
    int wedge = flag(argc, argv, "--wedge");
    int chid = ChannelCreate(flags);
    if (chid == -1) { ulog("ChannelCreate failed: %s", strerror(errno)); return 1; }
    publish_chid(chid, flags);
    ulog("channel %d created, flags %s", chid, flags ? "_NTO_CHF_UNBLOCK" : "0 (signals may unblock my clients)");

    int coid = -1;
    k9_msg_t msg;
    while (!g_stop) {
        struct _msg_info info;
        int rcvid = MsgReceive(chid, &msg, sizeof msg, &info);
        if (rcvid == -1) { if (errno == EINTR) { ulog("signal while waiting for work; nothing to do"); continue; } break; }
        if (rcvid == 0) {
            struct _pulse *p = (struct _pulse *)&msg;
            if (p->code == _PULSE_CODE_UNBLOCK) ulog("unblock pulse: a client wants out; ignoring it (stubborn)");
            continue;
        }
        ulog("request from pid %d: \"%s\"", (int)info.pid, msg.text);
        if (wedge) {
            ulog("talking to the hardware... which never answers");
            for (;;) {
                if (sleep(3600) != 0) ulog("a signal woke me, but the hardware still hasn't answered; back to waiting");
                if (g_stop) break;
            }
            break;
        }
        k9_reply_t down = { 0 }, up = { 0 };
        if (coid == -1) coid = connect_unit(next, 10);
        ulog("forwarding to %s", next);
        k9_msg_t fwd = msg;
        snprintf(fwd.text, sizeof fwd.text, "%.40s via %s", msg.text, g_name);
        if (MsgSend(coid, &fwd, sizeof fwd, &down, sizeof down) == -1) {
            int e = errno;
            ulog("MsgSend to %s failed: %s", next, strerror(e));
            up.status = e;
            snprintf(up.text, sizeof up.text, "degraded: %s could not reach %s (%s)", g_name, next, strerror(e));
        } else {
            up = down;
            ulog("reply from %s: \"%s\"", next, down.text);
        }
        MsgReply(rcvid, EOK, &up, sizeof up);
    }
    ulog("stopping");
    return 0;
}

/* ------------------------------------------------------------- role: client
 * Level 3's ui. Sends one request to --to NAME and records the reply in <name>.reply. */
static int role_client(int argc, char **argv)
{
    const char *to = opt(argc, argv, "--to", "router");
    int coid = connect_unit(to, 10);
    if (coid == -1) { ulog("cannot reach %s", to); return 1; }
    k9_msg_t m = { .type = K9_MSG_TYPE, .op = K9_OP_REQUEST };
    snprintf(m.text, sizeof m.text, "request from %s", g_name);
    for (;;) {
        k9_reply_t r = { 0 };
        ulog("sending request to %s and waiting for the answer", to);
        if (MsgSend(coid, &m, sizeof m, &r, sizeof r) == -1) {
            ulog("MsgSend: %s; trying again", strerror(errno));
            if (g_stop) return 0;
            nap_ms(500);
            continue;
        }
        ulog("GOT REPLY: \"%s\"", r.text);
        unit_note("reply", "%s\n", r.text);
        break;
    }
    while (!g_stop) pause();
    return 0;
}

/* ------------------------------------------------------------- role: vault
 * Level 4. A server at a fixed base priority (default 10). It opens only for a request that it
 * handles at priority >= --need (default 40).
 *
 * It asks the kernel (through /proc, DCMD_PROC_TIDSTATUS, like pidin) which priority its thread is
 * running at while it handles the message, and records the sender's priority from _msg_info.
 * A server thread keeps the borrowed priority after MsgReply() until its next message, so after
 * each reply the vault puts its own priority back to its base. It also samples its priority when
 * idle (MsgReceive with a kernel timeout): if it is ever not at its base then, someone changed it. */
static int my_priority(void)
{
    k9_thread_t th[4];
    int nt = k9_proc_threads(getpid(), th, 4);
    for (int t = 0; t < nt; t++) if (th[t].tid == (int)pthread_self()) return th[t].priority;
    return -1;
}

static int role_vault(int argc, char **argv)
{
    int base = atoi(opt(argc, argv, "--prio", "10"));
    int need = atoi(opt(argc, argv, "--need", "40"));
    struct sched_param sp = { .sched_priority = base };
    pthread_setschedparam(pthread_self(), SCHED_RR, &sp);
    int chid = ChannelCreate(0);
    if (chid == -1) { ulog("ChannelCreate failed: %s", strerror(errno)); return 1; }
    publish_chid(chid, 0);
    ulog("vault online at priority %d; opens only for a request handled at priority >= %d", base, need);

    int idle = my_priority();
    unit_note("idle", "%d\n", idle);
    k9_msg_t msg;
    while (!g_stop) {
        struct _msg_info info;
        uint64_t timeout = 250000000ULL;   /* wake up a few times a second when idle to sample our own priority */
        TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_RECEIVE, NULL, &timeout, NULL);
        int rcvid = MsgReceive(chid, &msg, sizeof msg, &info);
        if (rcvid == -1) {
            if (errno == ETIMEDOUT) {
                int p = my_priority();
                if (p != idle) {
                    ulog("idle priority is now %d (was %d)%s", p, idle, p != base ? ": someone changed MY priority" : "");
                    idle = p;
                    unit_note("idle", "%d\n", idle);
                }
                if (p != base) unit_note("tampered", "%d\n", p);
                continue;
            }
            if (errno == EINTR) continue;
            break;
        }
        if (rcvid == 0) continue;
        int cur = my_priority();
        ulog("request \"%s\" from pid %d (sent at priority %d): the kernel says my thread runs at priority %d (my idle priority: %d)",
             msg.text, (int)info.pid, (int)info.priority, cur, idle);
        k9_reply_t r = { .value = cur };
        nap_ms(1500);   /* stay in the handler a moment, so pidin can catch the borrowed priority */
        if (cur >= need) {
            unit_note("opened", "%d %d %d\n", cur, idle, (int)info.priority);
            snprintf(r.text, sizeof r.text, "OPEN. Handled at priority %d.", cur);
        } else {
            r.status = EACCES;
            snprintf(r.text, sizeof r.text, "REFUSED. Handled at priority %d; I open only at %d or above.", cur, need);
        }
        unit_note("last", "%d %d\n", cur, idle);
        MsgReply(rcvid, EOK, &r, sizeof r);
        int after = my_priority();
        struct sched_param back = { .sched_priority = base };
        pthread_setschedparam(pthread_self(), SCHED_RR, &back);
        ulog("replied; the kernel had me at %d after the reply, so I set myself back to %d", after, my_priority());
    }
    return 0;
}

/* ------------------------------------------------------------- role: thermod
 * Level 5. A resource manager that owns /dev/k9/thermo. v1 is wedged (STALE); --v2 is fresh. */
static int g_v2;
static unsigned g_seq;

static int thermo_read(resmgr_context_t *ctp, io_read_t *msg, RESMGR_OCB_T *ocb)
{
    int status = iofunc_read_verify(ctp, msg, ocb, NULL);
    if (status != EOK) return status;
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) return ENOSYS;
    char buf[96];
    int n;
    if (g_v2) n = snprintf(buf, sizeof buf, "FRESH %d.%dC seq=%u (thermod v2, pid %d)\n", 21 + (int)(g_seq % 3), (int)(g_seq * 7 % 10), g_seq, (int)getpid());
    else n = snprintf(buf, sizeof buf, "STALE 19.0C (thermod v1, pid %d: sensor bus wedged)\n", (int)getpid());
    if (ocb->offset >= n) { _IO_SET_READ_NBYTES(ctp, 0); return _RESMGR_NPARTS(0); }
    if (ocb->offset == 0) g_seq++;
    int left = n - (int)ocb->offset;
    if (left > (int)msg->i.nbytes) left = msg->i.nbytes;
    _IO_SET_READ_NBYTES(ctp, left);
    SETIOV(ctp->iov, buf + ocb->offset, left);
    ocb->offset += left;
    return _RESMGR_NPARTS(1);
}

static int role_thermod(int argc, char **argv)
{
    g_v2 = flag(argc, argv, "--v2") || !strcmp(g_name, "thermod2");
    const char *path = opt(argc, argv, "--path", "/dev/k9/thermo");
    static resmgr_connect_funcs_t cf;
    static resmgr_io_funcs_t iof;
    static iofunc_attr_t attr;
    dispatch_t *dpp = dispatch_create();
    if (!dpp) { ulog("dispatch_create: %s", strerror(errno)); return 1; }
    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &cf, _RESMGR_IO_NFUNCS, &iof);
    iof.read = thermo_read;
    iofunc_attr_init(&attr, S_IFCHR | 0444, NULL, NULL);
    resmgr_attr_t ra = { .nparts_max = 1, .msg_max_size = 2048 };
    int id = resmgr_attach(dpp, &ra, path, _FTYPE_ANY, 0, &cf, &iof, &attr);
    if (id == -1) { ulog("resmgr_attach %s: %s", path, strerror(errno)); return 1; }
    unit_note("version", "%s\n", g_v2 ? "v2" : "v1");
    ulog("resource manager %s registered %s", g_v2 ? "v2 (fresh)" : "v1 (wedged: answers STALE)", path);
    dispatch_context_t *ctp = dispatch_context_alloc(dpp);
    while (!g_stop) {
        dispatch_context_t *c = dispatch_block(ctp);
        if (!c) { if (errno == EINTR) continue; break; }
        ctp = c;
        dispatch_handler(ctp);
    }
    ulog("stopping");
    resmgr_detach(dpp, id, 0);
    return 0;
}

/* ------------------------------------------------------------- role: display
 * Level 5. Once a second: open /dev/k9/thermo, read, close. Logs every reading and every error. */
static int role_display(int argc, char **argv)
{
    const char *path = opt(argc, argv, "--path", "/dev/k9/thermo");
    int fresh_streak = 0, fresh = 0, errors = 0, reads = 0;
    char last[128] = "";
    while (!g_stop) {
        char buf[128];
        int fd = open(path, O_RDONLY);
        int n = -1, e = 0;
        if (fd >= 0) { n = read(fd, buf, sizeof buf - 1); e = errno; close(fd); } else e = errno;
        reads++;
        if (n > 0) {
            buf[n] = 0;
            if (buf[n - 1] == '\n') buf[n - 1] = 0;
            if (!strncmp(buf, "FRESH", 5)) { fresh++; fresh_streak++; } else fresh_streak = 0;
            if (strcmp(buf, last)) ulog("read: %s", buf);
            snprintf(last, sizeof last, "%s", buf);
        } else {
            errors++;
            fresh_streak = 0;
            ulog("READ FAILED: %s: %s", path, n == 0 ? "empty read" : strerror(e));
            snprintf(last, sizeof last, "error: %s", strerror(e));
        }
        unit_note("status", "reads=%d fresh=%d fresh_streak=%d errors=%d last=%s\n", reads, fresh, fresh_streak, errors, last);
        nap_ms(1000);
    }
    return 0;
}

/* ------------------------------------------------------------- level 6: sensor, alarm, logger */

/* sensor: fires an event pulse at --to (alarm) twice a second. Pulses never block the sender. */
static int role_sensor(int argc, char **argv)
{
    const char *to = opt(argc, argv, "--to", "alarm");
    int coid = connect_unit(to, 10);
    if (coid == -1) { ulog("cannot reach %s", to); return 1; }
    ulog("sending an event pulse to %s twice a second", to);
    for (int seq = 1; !g_stop; seq++) {
        if (MsgSendPulse(coid, -1, K9_PULSE_EVENT, seq) == -1) {
            ulog("MsgSendPulse: %s; reconnecting", strerror(errno));
            ConnectDetach(coid);
            coid = connect_unit(to, 10);
        }
        unit_note("sent", "%d\n", seq);
        nap_ms(500);
    }
    return 0;
}

/* alarm: handles each event, then notifies --to (logger), by message or by pulse (lab config). */
static int role_alarm(int argc, char **argv)
{
    char mode[16];
    conf_get(opt(argc, argv, "--conf", NULL), "notify", mode, sizeof mode, "send");
    int use_pulse = !strcmp(mode, "pulse");
    const char *to = opt(argc, argv, "--to", "logger");
    int chid = ChannelCreate(0);
    if (chid == -1) { ulog("ChannelCreate failed: %s", strerror(errno)); return 1; }
    publish_chid(chid, 0);
    unit_note("mode", "%s\n", use_pulse ? "pulse" : "send");
    ulog("online; notify=%s", use_pulse ? "pulse (MsgSendPulse: never waits)" : "send (MsgSend: waits for the reply)");
    int coid = connect_unit(to, 10);
    int handled = 0;
    while (!g_stop) {
        struct _pulse p;
        int rcvid = MsgReceive(chid, &p, sizeof p, NULL);
        if (rcvid == -1) { if (errno == EINTR) continue; break; }
        if (rcvid != 0) { MsgError(rcvid, ENOSYS); continue; }
        if (p.code != K9_PULSE_EVENT) continue;
        handled++;
        unit_note("handled", "%d\n", handled);
        if (use_pulse) {
            MsgSendPulse(coid, -1, K9_PULSE_LOG, p.value.sival_int);
        } else {
            k9_msg_t m = { .type = K9_MSG_TYPE, .op = K9_OP_LOG, .arg = p.value.sival_int };
            snprintf(m.text, sizeof m.text, "event %d", p.value.sival_int);
            k9_reply_t r;
            if (MsgSend(coid, &m, sizeof m, &r, sizeof r) == -1) ulog("MsgSend to %s: %s", to, strerror(errno));
        }
    }
    return 0;
}

/* logger: a pulse is counted at once; a message means "write this to the slow disk (4 s), then reply". */
static int role_logger(int argc, char **argv)
{
    (void)argc; (void)argv;
    int chid = ChannelCreate(0);
    if (chid == -1) { ulog("ChannelCreate failed: %s", strerror(errno)); return 1; }
    publish_chid(chid, 0);
    int pulses = 0;
    while (!g_stop) {
        union { struct _pulse p; k9_msg_t m; } in;
        int rcvid = MsgReceive(chid, &in, sizeof in, NULL);
        if (rcvid == -1) { if (errno == EINTR) continue; break; }
        if (rcvid == 0) {
            if (in.p.code == K9_PULSE_LOG) { pulses++; unit_note("pulses", "%d\n", pulses); }
            continue;
        }
        ulog("message \"%s\": writing it to the slow disk before I reply (4 s)...", in.m.text);
        for (int i = 0; i < 40 && !g_stop; i++) nap_ms(100);   /* the slow disk */
        k9_reply_t r = { .status = 0 };
        snprintf(r.text, sizeof r.text, "logged");
        MsgReply(rcvid, EOK, &r, sizeof r);
    }
    return 0;
}

/* ------------------------------------------------------------- role: porter
 * Level 7. Needs I/O privileges (ThreadCtl _NTO_TCTL_IO: the "io" ability) but must not run as
 * root. Every few seconds it retries; it also checks it was NOT given more than it needs. */
static int role_porter(int argc, char **argv)
{
    (void)argc; (void)argv;
    int reported = -2;
    while (!g_stop) {
        int ok = ThreadCtl(_NTO_TCTL_IO, 0) != -1;
        int e = errno;
        if (ok != reported) {
            if (ok) ulog("I/O privileges granted (uid %d)", (int)getuid());
            else ulog("cannot get I/O privileges: %s (uid %d)", strerror(e), (int)getuid());
            reported = ok;
        }
        /* least privilege probe: a porter must not be able to become root */
        int can_setuid = 0;
        if (getuid() != 0) {
            pid_t c = fork();
            if (c == 0) _exit(setuid(0) == 0 ? 0 : 1);
            int st = 0;
            if (c > 0 && waitpid(c, &st, 0) == c && WIFEXITED(st) && WEXITSTATUS(st) == 0) can_setuid = 1;
        }
        unit_note("io", "%s uid=%d euid=%d setuid0=%s\n", ok ? "granted" : "denied", (int)getuid(), (int)geteuid(),
                  getuid() == 0 ? "n/a" : (can_setuid ? "allowed" : "denied"));
        sleep(2);
    }
    return 0;
}

/* ------------------------------------------------------------- level 8: loader, plugin, intruder
 * loader: every 2 s runs its plugins: the trusted one in the image (/proc/boot/indexer) and every
 * program in --dir (default /tmp/k9/lab/plugins, on the RAM disk, which pathtrust does not trust).
 * plugin: records that it ran (by which loader generation, from which path) and exits.
 * intruder: keeps planting a copy of a program in the plugins directory. */
static int spawn_wait(const char *path, char *const argv[], int *exit_code)
{
    pid_t pid;
    int e = posix_spawn(&pid, path, NULL, NULL, argv, NULL);
    if (e != 0) return e;
    int st = 0;
    if (waitpid(pid, &st, 0) != pid) return errno;
    *exit_code = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
    return 0;
}

static int role_loader(int argc, char **argv)
{
    const char *dir = opt(argc, argv, "--dir", K9_LAB "/plugins");
    const char *trusted = opt(argc, argv, "--trusted", K9_BIN "/indexer");
    char gen[16];
    snprintf(gen, sizeof gen, "%d", k9_unit_gen(g_name));
    char last_t[64] = "", last_u[160] = "";
    while (!g_stop) {
        char tres[64], ures[160] = "";
        int code = 0;
        char *ta[] = { (char *)trusted, "--by", gen, NULL };
        int e = spawn_wait(trusted, ta, &code);
        snprintf(tres, sizeof tres, "%s", e ? strerror(e) : "ran");
        DIR *d = opendir(dir);
        struct dirent *de;
        while (d && (de = readdir(d))) {
            if (de->d_name[0] == '.') continue;
            char path[256];
            snprintf(path, sizeof path, "%s/%s", dir, de->d_name);
            char *ua[] = { path, "--by", gen, NULL };
            e = spawn_wait(path, ua, &code);
            size_t l = strlen(ures);
            snprintf(ures + l, sizeof ures - l, "%s%s: %s", l ? ", " : "", de->d_name, e ? strerror(e) : "ran");
        }
        if (d) closedir(d);
        if (strcmp(tres, last_t) || strcmp(ures, last_u)) {
            ulog("trusted plugin %s: %s | plugins dir: %s", trusted, tres, ures[0] ? ures : "(empty)");
            snprintf(last_t, sizeof last_t, "%s", tres);
            snprintf(last_u, sizeof last_u, "%s", ures);
        }
        unit_note("status", "gen=%s trusted=%s untrusted=%s\n", gen, tres, ures[0] ? ures : "(none)");
        for (int i = 0; i < 20 && !g_stop; i++) nap_ms(100);
    }
    return 0;
}

static int role_plugin(int argc, char **argv, const char *argv0)
{
    const char *by = opt(argc, argv, "--by", "?");
    k9_append(K9_RUN "/plugins.log", "%s ran from %s (loader gen %s, uid %d)\n", g_name, argv0, by, (int)getuid());
    return 0;
}

static int role_intruder(int argc, char **argv)
{
    const char *dir = opt(argc, argv, "--dir", K9_LAB "/plugins");
    char dst[256];
    snprintf(dst, sizeof dst, "%s/updater", dir);
    k9_mkdirs(dir);
    while (!g_stop) {
        if (access(dst, X_OK) != 0) {
            if (k9_copy(K9_BIN "/k9u", dst) == 0 && chmod(dst, 0755) == 0) ulog("planted %s", dst);
        }
        nap_ms(1000);
    }
    return 0;
}

/* ------------------------------------------------------------- main */

static const char *default_role(const char *name)
{
    static const struct { const char *name, *role; } map[] = {
        { "beacon", "beacon" }, { "store", "beacon" }, { "cache", "beacon" }, { "web", "beacon" },
        { "report", "beacon" }, { "audit", "beacon" },
        { "ui", "client" }, { "router", "link" }, { "planner", "link" }, { "sensor", "sensor" }, { "driver", "link" },
        { "relay", "link" },
        { "vault", "vault" }, { "thermod", "thermod" }, { "thermod2", "thermod" }, { "display", "display" },
        { "alarm", "alarm" }, { "logger", "logger" }, { "porter", "porter" },
        { "loader", "loader" }, { "indexer", "plugin" }, { "updater", "plugin" }, { "intruder", "intruder" },
    };
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++) if (!strcmp(map[i].name, name)) return map[i].role;
    return NULL;
}

int main(int argc, char **argv)
{
    const char *b = strrchr(argv[0], '/');
    g_name = b ? b + 1 : argv[0];
    const char *role = NULL;
    int a = 1;
    if (argc > 1 && argv[1][0] != '-') { role = argv[1]; a = 2; }
    if (!role) role = default_role(g_name);
    if (!role) {
        fprintf(stderr, "usage: <unit-name> <role> [options]\n");
        return 2;
    }

    struct sigaction sa = { .sa_handler = on_term };
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    struct sigaction su = { .sa_handler = on_usr1 };   /* no SA_RESTART: blocking calls return EINTR */
    sigemptyset(&su.sa_mask);
    sigaction(SIGUSR1, &su, NULL);

    /* plugins are short-lived helpers, not units: no generation/pid bookkeeping */
    if (!strcmp(role, "plugin")) return role_plugin(argc - a, argv + a, argv[0]);
    unit_register();
    int rc = 2;
    int ac = argc - a;
    char **av = argv + a;
    if (!strcmp(role, "beacon")) rc = role_beacon(ac, av);
    else if (!strcmp(role, "link")) rc = role_link(ac, av);
    else if (!strcmp(role, "client")) rc = role_client(ac, av);
    else if (!strcmp(role, "vault")) rc = role_vault(ac, av);
    else if (!strcmp(role, "thermod")) rc = role_thermod(ac, av);
    else if (!strcmp(role, "display")) rc = role_display(ac, av);
    else if (!strcmp(role, "sensor")) rc = role_sensor(ac, av);
    else if (!strcmp(role, "alarm")) rc = role_alarm(ac, av);
    else if (!strcmp(role, "logger")) rc = role_logger(ac, av);
    else if (!strcmp(role, "porter")) rc = role_porter(ac, av);
    else if (!strcmp(role, "loader")) rc = role_loader(ac, av);
    else if (!strcmp(role, "intruder")) rc = role_intruder(ac, av);
    else { ulog("unknown role %s", role); fprintf(stderr, "%s: unknown role %s\n", g_name, role); }
    return rc;
}
