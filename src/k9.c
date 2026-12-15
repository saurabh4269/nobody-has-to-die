/* Nobody Has To Die (kill -9). The player's command, k9.
 *
 *   k9 levels            list the levels
 *   k9 start <n>         set up level n (tears down the previous one)
 *   k9 brief             show the current level's briefing again
 *   k9 map               show the level's units, read live from /proc
 *   k9 check             decide from real system state whether the level is won
 *   k9 hint              next hint for the current level
 *   k9 stop              tear the level down
 *
 * The game only ever signals processes it started itself: the units recorded in /tmp/k9/run
 * and the slm instance recorded in /tmp/k9/state/slm.pid.
 */
#include "game.h"
#include "k9msg.h"

#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifdef __QNXNTO__
#include <sched.h>
#include <sys/neutrino.h>
#include <sys/states.h>
#endif

/* ------------------------------------------------------------------ output */

static FILE *g_checklog;   /* while k9 check runs: a plain copy of every [ok]/[--] line for the live view */

static void vsay(const char *tag, const char *color, const char *fmt, va_list ap)
{
    va_list ap2;
    va_copy(ap2, ap);
    printf("  %s%s%s ", color, tag, C_RESET);
    vprintf(fmt, ap);
    putchar('\n');
    if (g_checklog) {
        fprintf(g_checklog, "%s ", tag);
        vfprintf(g_checklog, fmt, ap2);
        fputc('\n', g_checklog);
    }
    va_end(ap2);
}
void say_ok(const char *fmt, ...)   { va_list ap; va_start(ap, fmt); vsay("[ok]", C_GREEN, fmt, ap); va_end(ap); }
void say_no(const char *fmt, ...)   { va_list ap; va_start(ap, fmt); vsay("[--]", C_YELLOW, fmt, ap); va_end(ap); }
void say_bad(const char *fmt, ...)  { va_list ap; va_start(ap, fmt); vsay("[!!]", C_RED, fmt, ap); va_end(ap); }
void say_info(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vsay("[..]", C_CYAN, fmt, ap); va_end(ap); }

static void rule(void) { printf("%s", C_DIM); for (int i = 0; i < 74; i++) putchar('-'); printf("%s\n", C_RESET); }

/* ------------------------------------------------------------------ state */

void game_record(const char *key, const char *value)
{
    char p[160];
    k9_mkdirs(K9_STATE);
    snprintf(p, sizeof p, K9_STATE "/%s", key);
    k9_write_str(p, value);
}

char *game_recall(const char *key, char *buf, size_t len)
{
    char p[160];
    snprintf(p, sizeof p, K9_STATE "/%s", key);
    return k9_read_str(p, buf, len);
}

/* A level number, strictly: "3" is level 3; "abc", "3x", "" and out-of-range values are not. Returns 0 if not. */
static int parse_level(const char *s)
{
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    return (errno || end == s || *end || v < 1 || v > 999) ? 0 : (int)v;
}

static int current_level(void)
{
    char b[16];
    return game_recall("level", b, sizeof b) ? parse_level(b) : 0;   /* a damaged state file reads as "no level" */
}

static const level_t *level_by_id(int id)
{
    for (int i = 0; i < k9_nlevels; i++) if (k9_levels[i]->id == id) return k9_levels[i];
    return NULL;
}

static int is_solved(int id)
{
    char key[32], b[16];
    snprintf(key, sizeof key, "solved.%d", id);
    return game_recall(key, b, sizeof b) != NULL;
}

/* ------------------------------------------------------------------ processes */

pid_t game_spawn(const char *const argv[], int detach)
{
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        if (detach) {
            setsid();
            int fd = open("/dev/null", O_RDWR);
            if (fd >= 0) { dup2(fd, 0); dup2(fd, 1); dup2(fd, 2); if (fd > 2) close(fd); }
        }
        execv(argv[0], (char *const *)argv);
        _exit(127);
    }
    return pid;
}

static void nap_ms(int ms)
{
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

void game_nap_ms(int ms) { nap_ms(ms); }

pid_t game_start_unit(const char *name, const char *const args[])
{
    const char *argv[16];
    char path[96];
    snprintf(path, sizeof path, K9_BIN "/%s", name);
    int n = 0;
    argv[n++] = path;
    for (int i = 0; args && args[i] && n < 15; i++) argv[n++] = args[i];
    argv[n] = NULL;
    if (game_spawn(argv, 1) < 0) return -1;
    if (game_wait_unit(name, 10) != 0) { fprintf(stderr, "k9: unit %s did not start\n", name); return -1; }
    return k9_unit_pid(name);
}

int game_unit_alive_gen1(const char *name)
{
    return k9_unit_pid(name) > 0 && k9_unit_gen(name) == 1;
}

char *game_unit_file(const char *name, const char *ext, char *buf, size_t len)
{
    char p[128];
    k9_unit_path(p, sizeof p, name, ext);
    return k9_read_str(p, buf, len);
}

int game_unit_file_int(const char *name, const char *ext, int dflt)
{
    char b[32];
    return game_unit_file(name, ext, b, sizeof b) ? atoi(b) : dflt;
}

int game_wait_file_contains(const char *path, const char *needle, int seconds)
{
    for (int i = 0; i < seconds * 10; i++) {
        if (k9_file_contains(path, needle)) return 0;
        nap_ms(100);
    }
    return -1;
}

int game_wait_path(const char *path, int seconds)
{
    for (int i = 0; i < seconds * 10; i++) {
        if (access(path, F_OK) == 0) return 0;
        nap_ms(100);
    }
    return -1;
}

int game_wait_unit(const char *name, int seconds)
{
    for (int i = 0; i < seconds * 10; i++) {
        if (k9_unit_pid(name) > 0) return 0;
        nap_ms(100);
    }
    return -1;
}

int game_copy_asset(const char *slug, const char *file)
{
    char src[200], dst[200];
    snprintf(src, sizeof src, K9_SHARE "/%s/%s", slug, file);
    snprintf(dst, sizeof dst, K9_LAB "/%s", file);
    return k9_copy(src, dst);
}

pid_t game_slm_pid(void)
{
    char b[16];
    if (!game_recall("slm.pid", b, sizeof b)) return 0;
    pid_t pid = atoi(b);
    k9_proc_t pi;
    if (pid <= 0 || k9_proc_info(pid, &pi) != 0 || strcmp(pi.name, "slm") != 0) return 0;
    return pid;
}

pid_t game_slm_start(const char *config, const char *const extra[])
{
    const char *argv[24];
    int n = 0;
    argv[n++] = K9_BIN "/slm";
    for (int i = 0; extra && extra[i] && n < 20; i++) argv[n++] = extra[i];
    argv[n++] = config;
    argv[n] = NULL;

    pid_t before[8];
    int nb = k9_find_by_name("slm", before, 8);
    if (nb > 0) { fprintf(stderr, "k9: an slm is already running (pid %d); run 'k9 stop' first\n", (int)before[0]); return -1; }

    pid_t child = game_spawn(argv, 1);
    if (child < 0) return -1;
    if (game_wait_path("/dev/slm", 10) != 0) { fprintf(stderr, "k9: slm did not come up\n"); return -1; }
    pid_t pids[4];
    int np = k9_find_by_name("slm", pids, 4);
    pid_t pid = np > 0 ? pids[0] : child;
    char b[16];
    snprintf(b, sizeof b, "%d", (int)pid);
    game_record("slm.pid", b);
    return pid;
}

int game_slm_query(const char *query, char *out, size_t len)
{
    char cmd[160];
    snprintf(cmd, sizeof cmd, K9_BIN "/slmctl \"%s\" 2>&1", query);
    return k9_run_capture(cmd, out, len);
}

int game_list_has(const char *list, const char *word)
{
    size_t wl = strlen(word);
    for (const char *p = list; (p = strstr(p, word)); p += wl) {
        int left_ok = (p == list) || strchr(" \t\n\r,:", p[-1]);
        int right_ok = strchr(" \t\n\r,:", p[wl]) != NULL;   /* includes the terminating NUL */
        if (left_ok && right_ok) return 1;
    }
    return 0;
}

/* Kill only what this game started: the recorded slm and the recorded units. */
static void teardown(void)
{
    pid_t slm = game_slm_pid();
    if (slm > 0) {
        kill(slm, SIGTERM);
        for (int i = 0; i < 50 && game_slm_pid() > 0; i++) nap_ms(100);
        if (game_slm_pid() > 0) kill(slm, SIGKILL);
    }
    glob_t g;
    if (glob(K9_RUN "/*.pid", 0, NULL, &g) == 0) {
        for (size_t i = 0; i < g.gl_pathc; i++) {
            char name[K9_NAME_MAX + 8];
            const char *b = strrchr(g.gl_pathv[i], '/') + 1;
            snprintf(name, sizeof name, "%.*s", (int)(strlen(b) - 4), b);
            pid_t pid = k9_unit_pid(name);
            if (pid > 0) kill(pid, SIGKILL);
        }
        globfree(&g);
    }
    for (int i = 0; i < 20; i++) {
        pid_t pids[4];
        if (access("/dev/slm", F_OK) != 0 && k9_find_by_name("slm", pids, 4) == 0) break;
        nap_ms(100);
    }
    k9_rm_rf(K9_RUN);
    k9_rm_rf(K9_LAB);
    char b[8];
    if (game_recall("level", b, sizeof b)) {
        unlink(K9_STATE "/level");
        unlink(K9_STATE "/slm.pid");
        unlink(K9_STATE "/hints");
    }
}

/* ------------------------------------------------------------------ map */

typedef struct {
    const char *name;
    pid_t pid;
    int   gen;
    int   prio;
    char  state[16];
    char  parent[64];
    char  blocked[64];     /* name of the process this unit's thread 1 is SEND/REPLY-blocked on */
} unit_view_t;

/* One unit, as the kernel sees it right now (from /proc). */
static void unit_view(const char *name, unit_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->name = name;
    v->pid = !strcmp(name, "slm") ? game_slm_pid() : k9_unit_pid(name);
    v->gen = !strcmp(name, "slm") ? 0 : k9_unit_gen(name);
    if (v->pid <= 0) { v->pid = 0; snprintf(v->state, sizeof v->state, "DOWN"); return; }
    k9_proc_t pi, pp;
    k9_proc_info(v->pid, &pi);
    const char *parent = (k9_proc_info(pi.parent, &pp) == 0 && pp.name[0]) ? pp.name : "?";
    if (!strncmp(parent, "procnto", 7)) parent = "procnto";
    snprintf(v->parent, sizeof v->parent, "%s", parent);
    k9_thread_t th[8];
    int nt = k9_proc_threads(v->pid, th, 8);
    snprintf(v->state, sizeof v->state, "%s", nt ? k9_state_name(th[0].state) : "?");
    v->prio = nt ? th[0].priority : 0;
    if (nt && th[0].blocked_pid > 0) {
        k9_proc_t bp;
        snprintf(v->blocked, sizeof v->blocked, "%s", (k9_proc_info(th[0].blocked_pid, &bp) == 0) ? bp.name : "?");
    }
}

static void print_unit_row(const char *name)
{
    unit_view_t v;
    unit_view(name, &v);
    char gens[12] = "-";
    if (v.gen) snprintf(gens, sizeof gens, "%d", v.gen);
    if (!v.pid) {
        printf("  %s%-10s%s %7s %4s  %s%-12s%s\n", C_BOLD, name, C_RESET, "--", gens, C_RED, "not running", C_RESET);
        return;
    }
    char link[72] = "";
    if (v.blocked[0]) snprintf(link, sizeof link, "-> %s", v.blocked);
    printf("  %s%-10s%s %7d %4s  %s%-12s%s %-10s %3d  %s\n", C_BOLD, name, C_RESET, (int)v.pid, gens,
           C_GREEN, v.state, C_RESET, v.parent, v.prio, link);
}

/* ------------------------------------------------------------------ live view stream */

static void json_str(FILE *f, const char *s)
{
    fputc('"', f);
    for (; s && *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') fprintf(f, "\\%c", c);
        else if (c == '\n') fputs("\\n", f);
        else if (c == 0x1b) continue;
        else if (c < 0x20) fprintf(f, "\\u%04x", c);
        else fputc(c, f);
    }
    fputc('"', f);
}

/* Run fn() with stdout captured into buf (used to reuse map_extra() text in the live view). */
static void capture_stdout(void (*fn)(void), char *buf, size_t len)
{
    buf[0] = 0;
    if (!fn) return;
    fflush(stdout);
    int saved = dup(1);
    int fd = open(K9_STATE "/extra.tmp", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0 || saved < 0) { if (fd >= 0) close(fd); if (saved >= 0) close(saved); return; }
    dup2(fd, 1);
    close(fd);
    fn();
    fflush(stdout);
    dup2(saved, 1);
    close(saved);
    k9_read_str(K9_STATE "/extra.tmp", buf, len);
}

static void stream_frame(FILE *out, unsigned seq)
{
    int id = current_level();
    const level_t *lv = level_by_id(id);
    fprintf(out, "K9 {\"seq\":%u,\"level\":%d", seq, lv ? lv->id : 0);
    if (lv) {
        char res[16] = "NOT YET", check[2048] = "", extra[1024] = "";
        game_recall("result", res, sizeof res);
        k9_read_str(K9_STATE "/check.txt", check, sizeof check);
        int saved_color = k9_color;
        k9_color = 0;
        capture_stdout(lv->map_extra, extra, sizeof extra);
        k9_color = saved_color;
        fputs(",\"title\":", out); json_str(out, lv->title);
        fputs(",\"idea\":", out); json_str(out, lv->idea);
        fputs(",\"goal\":", out); json_str(out, lv->goal);
        fputs(",\"result\":", out); json_str(out, res);
        fputs(",\"check\":", out); json_str(out, check);
        fputs(",\"extra\":", out); json_str(out, extra);
        fputs(",\"units\":[", out);
        for (int i = 0; i < K9_MAX_UNITS && lv->units[i]; i++) {
            unit_view_t v;
            unit_view(lv->units[i], &v);
            fprintf(out, "%s{\"name\":", i ? "," : "");
            json_str(out, v.name);
            fprintf(out, ",\"pid\":%d,\"gen\":%d,\"prio\":%d,\"state\":", (int)v.pid, v.gen, v.prio);
            json_str(out, v.state);
            fputs(",\"parent\":", out); json_str(out, v.parent);
            fputs(",\"blocked\":", out); json_str(out, v.blocked);
            fputc('}', out);
        }
        fputc(']', out);
    }
    fputs("}\n", out);
    fflush(out);
}

/* k9 stream [device]: write the live level state as one JSON line every half second, for the
 * host-side view (tools/k9view). Default device /dev/ser2 (QEMU's second serial port); "-" = stdout. */
static int cmd_stream(int argc, char **argv)
{
    const char *dev = argc > 0 ? argv[0] : "/dev/ser2";
    int once = argc > 1 && !strcmp(argv[1], "--once");
    FILE *out = !strcmp(dev, "-") ? stdout : fopen(dev, "w");
    if (!out) { fprintf(stderr, "k9 stream: %s: %s\n", dev, strerror(errno)); return 1; }
    for (unsigned seq = 1;; seq++) {
        stream_frame(out, seq);
        if (once) return 0;
        nap_ms(500);
    }
}

static void cmd_map_table(const level_t *lv)
{
    printf("  %s%-10s %7s %4s  %-12s %-10s %3s  %s%s\n", C_DIM, "UNIT", "PID", "GEN", "STATE", "PARENT", "PRI", "BLOCKED ON", C_RESET);
    for (int i = 0; i < K9_MAX_UNITS && lv->units[i]; i++) print_unit_row(lv->units[i]);
}

/* The board: each unit is a little window (title = name, body = kernel state), Photon style in
 * text. An arrow between neighbours means "waiting on". Other links are listed under the board. */
#define BOX_W   18      /* outer width of a box */
#define BOX_GAP 4
#define PER_ROW 4

static const char *state_color(const unit_view_t *v)
{
    if (!v->pid) return C_RED;
    if (!strcmp(v->state, "REPLY") || !strcmp(v->state, "SEND")) return C_YELLOW;
    if (!strcmp(v->state, "RECEIVE")) return C_CYAN;
    if (!strcmp(v->state, "READY") || !strcmp(v->state, "RUNNING")) return C_GREEN;
    return "";
}

static void box_title(const unit_view_t *v)
{
    char t[BOX_W + 1];
    int n = snprintf(t, sizeof t, "+- %s ", v->name);
    printf("%s%s%s", v->pid ? C_BOLD : C_DIM, t, C_RESET);
    for (int i = n; i < BOX_W - 1; i++) putchar('-');
    putchar('+');
}

static void box_line(const char *color, const char *text)
{
    printf("| %s%-*.*s%s |", color, BOX_W - 4, BOX_W - 4, text, C_RESET);
}

static void box_bottom(void)
{
    putchar('+');
    for (int i = 0; i < BOX_W - 2; i++) putchar('-');
    putchar('+');
}

static void cmd_map_board(const level_t *lv)
{
    unit_view_t v[K9_MAX_UNITS];
    int n = 0;
    for (; n < K9_MAX_UNITS && lv->units[n]; n++) unit_view(lv->units[n], &v[n]);
    for (int row = 0; row < n; row += PER_ROW) {
        int end = row + PER_ROW < n ? row + PER_ROW : n;
        for (int line = 0; line < 5; line++) {
            printf("  ");
            for (int i = row; i < end; i++) {
                char text[40];
                switch (line) {
                case 0: box_title(&v[i]); break;
                case 1: box_line(state_color(&v[i]), v[i].pid ? v[i].state : "DOWN"); break;
                case 2:
                    if (v[i].pid) snprintf(text, sizeof text, "pid %d", (int)v[i].pid); else snprintf(text, sizeof text, "not running");
                    box_line("", text);
                    break;
                case 3:
                    if (v[i].pid && v[i].gen) snprintf(text, sizeof text, "gen %d  pri %d", v[i].gen, v[i].prio);
                    else if (v[i].pid) snprintf(text, sizeof text, "pri %d", v[i].prio);
                    else text[0] = 0;
                    box_line("", text);
                    break;
                case 4: box_bottom(); break;
                }
                if (i + 1 < end) {
                    const char *gap = "    ";
                    if (line == 1 && v[i].pid && !strcmp(v[i].blocked, v[i + 1].name)) gap = "===>";
                    else if (line == 1 && v[i + 1].pid && !strcmp(v[i + 1].blocked, v[i].name)) gap = "<===";
                    printf("%s%s%s", strchr(gap, '=') ? C_YELLOW : "", gap, C_RESET);
                }
            }
            putchar('\n');
        }
    }
    /* links the arrows can't show: waiting on a non-neighbour, and supervision */
    char sup[160] = "";
    for (int i = 0; i < n; i++) {
        if (!v[i].pid) continue;
        if (v[i].blocked[0]) {
            int neighbour = (i + 1 < n && (i + 1) % PER_ROW && !strcmp(v[i].blocked, v[i + 1].name)) ||
                            (i > 0 && i % PER_ROW && !strcmp(v[i].blocked, v[i - 1].name));
            if (!neighbour) printf("  %s%s ===> %s%s  (%s-blocked: waiting on it)\n", C_YELLOW, v[i].name, v[i].blocked, C_RESET, v[i].state);
        }
        if (!strcmp(v[i].parent, "slm")) {
            size_t l = strlen(sup);
            snprintf(sup + l, sizeof sup - l, "%s%s", l ? ", " : "", v[i].name);
        }
    }
    if (sup[0]) printf("  %sslm supervises:%s %s\n", C_DIM, C_RESET, sup);
}

static int cmd_map(int table)
{
    int id = current_level();
    const level_t *lv = level_by_id(id);
    if (!lv) { printf("  No level running. Try: k9 levels, then k9 start 1\n"); return 2; }
    char res[16] = "NOT YET";
    game_recall("result", res, sizeof res);
    const char *rc = !strcmp(res, "WON") ? C_GREEN : !strcmp(res, "LOST") ? C_RED : C_YELLOW;
    printf("\n  %skill -9%s  |  LEVEL %d  %s%s%s   %s[%s]%s\n", C_RED, C_RESET, lv->id, C_BOLD, lv->title, C_RESET,
           C_DIM, lv->idea, C_RESET);
    printf("  GOAL: %s   %s[ %s ]%s\n", lv->goal, rc, res, C_RESET);
    rule();
    if (table) cmd_map_table(lv); else cmd_map_board(lv);
    rule();
    if (lv->map_extra) lv->map_extra();
    printf("  %s%s%s\n\n", C_DIM, table ? "GEN counts how many times a unit has started. STATE is thread 1's kernel state."
                                           : "Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details", C_RESET);
    return 0;
}

/* ------------------------------------------------------------------ commands */

static void cmd_levels(void)
{
    int cur = current_level();
    printf("\n  %sNobody Has To Die%s  levels\n", C_BOLD, C_RESET);
    rule();
    for (int i = 0; i < k9_nlevels; i++) {
        const level_t *lv = k9_levels[i];
        printf("  %s %d  %-18s %s%s%s%s\n", is_solved(lv->id) ? "[x]" : "[ ]", lv->id, lv->title, C_DIM, lv->idea, C_RESET,
               lv->id == cur ? "   <- current" : "");
    }
    rule();
    printf("  Start one with: k9 start <n>\n\n");
}

static void cmd_brief(const level_t *lv)
{
    printf("\n  %sLEVEL %d: %s%s\n", C_BOLD, lv->id, lv->title, C_RESET);
    rule();
    printf("%s\n", lv->briefing);
    if (lv->rules) printf("\n  %sRules%s\n%s\n", C_BOLD, C_RESET, lv->rules);
    rule();
    printf("  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)\n\n");
}

static int cmd_start(int id)
{
    const level_t *lv = level_by_id(id);
    if (!lv) { fprintf(stderr, "k9: no level %d (see k9 levels)\n", id); return 2; }
    teardown();
    k9_mkdirs(K9_RUN);
    k9_mkdirs(K9_LAB);
    k9_mkdirs(K9_STATE);
    char b[16];
    snprintf(b, sizeof b, "%d", id);
    game_record("level", b);
    game_record("result", "NOT YET");
    unlink(K9_STATE "/check.txt");
    printf("  setting up level %d...\n", id);
    if (lv->setup() != 0) {
        fprintf(stderr, "k9: level %d failed to set up\n", id);
        return 1;
    }
    cmd_brief(lv);
    return 0;
}

static void cmd_hint(const level_t *lv)
{
    char b[16];
    int n = game_recall("hints", b, sizeof b) ? atoi(b) : 0;
    int total = 0;
    while (total < MAX_HINTS && lv->hints[total]) total++;
    if (n >= total) n = total - 1;
    for (int i = 0; i <= n; i++) printf("  %shint %d/%d%s  %s\n", C_CYAN, i + 1, total, C_RESET, lv->hints[i]);
    snprintf(b, sizeof b, "%d", n + 1);
    game_record("hints", b);
}

static int cmd_check(const level_t *lv)
{
    printf("\n  %sCHECK level %d: %s%s   (reading live system state)\n", C_BOLD, lv->id, lv->title, C_RESET);
    rule();
    k9_mkdirs(K9_STATE);
    g_checklog = fopen(K9_STATE "/check.tmp", "w");
    check_result_t r = lv->check();
    if (g_checklog) { fclose(g_checklog); g_checklog = NULL; rename(K9_STATE "/check.tmp", K9_STATE "/check.txt"); }
    game_record("result", r == CHECK_WIN ? "WON" : r == CHECK_LOST ? "LOST" : "NOT YET");
    rule();
    if (r == CHECK_WIN) {
        char key[32];
        snprintf(key, sizeof key, "solved.%d", lv->id);
        game_record(key, "1");
        printf("  %sRESULT: WIN%s  level %d complete.", C_GREEN, C_RESET, lv->id);
        if (level_by_id(lv->id + 1)) printf("  Next: k9 start %d", lv->id + 1);
        printf("\n\n");
        return 0;
    }
    if (r == CHECK_LOST) {
        printf("  %sRESULT: LOST%s  this attempt can't be won any more. Try again: k9 start %d\n\n", C_RED, C_RESET, lv->id);
        return 3;
    }
    printf("  %sRESULT: NOT YET%s  (k9 hint if you are stuck)\n\n", C_YELLOW, C_RESET);
    return 1;
}

static void cmd_intro(void)
{
    printf("\n%s", C_RED);
    printf("   _    _ _ _         ___  \n"
           "  | | _(_) | |       / _ \\ \n"
           "  | |/ / | | |  ___ | (_) |\n"
           "  |   <| | | | |___| \\__, |\n"
           "  |_|\\_\\_|_|_|        /_/ \n");
    printf("%s\n  %sNobody Has To Die.%s Every piece on the board is a real QNX process.\n", C_RESET, C_BOLD, C_RESET);
    printf("  You win by understanding the system, not by killing it harder.\n\n");
    printf("  k9 levels    list the levels\n  k9 start 1   begin\n  k9 help      all commands\n\n");
}

/* k9 predict <unit>...: record which units the player expects to restart, before acting. */
static int cmd_predict(const level_t *lv, int argc, char **argv)
{
    char cur[160];
    if (!lv->uses_predict) { printf("  This level doesn't ask for a prediction.\n"); return 2; }
    if (argc == 0) {
        printf("  prediction: %s\n", game_recall("predict", cur, sizeof cur) ? cur : "(none)");
        return 0;
    }
    for (int i = 0; i < K9_MAX_UNITS && lv->units[i]; i++) {
        if (strcmp(lv->units[i], "slm") && k9_unit_gen(lv->units[i]) > 1) {
            printf("  Too late: %s has already restarted. Predictions are made before acting (k9 restart).\n", lv->units[i]);
            return 1;
        }
    }
    /* keep the level's unit order, so predictions compare as plain strings */
    char out[160] = "";
    int n = 0;
    for (int i = 0; i < K9_MAX_UNITS && lv->units[i]; i++) {
        for (int j = 0; j < argc; j++) {
            if (!strcmp(argv[j], lv->units[i]) && strcmp(argv[j], "slm")) {
                if (n++) strcat(out, " ");
                strcat(out, argv[j]);
                break;
            }
        }
    }
    for (int j = 0; j < argc; j++) {
        int known = 0;
        for (int i = 0; i < K9_MAX_UNITS && lv->units[i]; i++) known |= !strcmp(argv[j], lv->units[i]);
        if (!known) { printf("  '%s' is not a unit of this level\n", argv[j]); return 2; }
    }
    game_record("predict", out);
    printf("  prediction recorded: these units will restart: %s%s%s\n", C_BOLD, out, C_RESET);
    printf("  (everything else keeps its process.) Now make your change, then: k9 check\n");
    return 0;
}

/* k9 send <unit> <text>: send one message to a unit's channel and print the reply.
 * The message is sent at whatever priority k9 runs at (try: on -p 40 k9 send ...). */
static int is_unit(const level_t *lv, const char *name)
{
    for (int i = 0; i < K9_MAX_UNITS && lv->units[i]; i++) if (!strcmp(lv->units[i], name)) return 1;
    return 0;
}

static int cmd_send(const level_t *lv, int argc, char **argv)
{
#ifdef __QNXNTO__
    if (argc < 1) { fprintf(stderr, "usage: k9 send <unit> [text]\n"); return 2; }
    if (!is_unit(lv, argv[0])) { fprintf(stderr, "k9: '%s' is not a unit of this level (k9 map lists them)\n", argv[0]); return 2; }
    int coid = k9_unit_connect(argv[0]);
    if (coid == -1) { fprintf(stderr, "k9: can't connect to %s (is it running?)\n", argv[0]); return 1; }
    k9_msg_t m = { .type = K9_MSG_TYPE, .op = K9_OP_OPEN };
    snprintf(m.text, sizeof m.text, "%s", argc > 1 ? argv[1] : "hello");
    k9_reply_t r = { 0 };
    struct sched_param sp;
    SchedGet(0, 0, &sp);
    printf("  k9 send: sending \"%s\" to %s at priority %d ...\n", m.text, argv[0], sp.sched_curpriority);
    if (MsgSend(coid, &m, sizeof m, &r, sizeof r) == -1) { perror("k9: MsgSend"); return 1; }
    printf("  %s replied: %s\n", argv[0], r.text);
    return r.status ? 1 : 0;
#else
    (void)lv; (void)argc; (void)argv;
    return 1;
#endif
}

static void usage(void)
{
    printf("\n  %sNobody Has To Die%s   every piece is a real QNX process.\n\n", C_BOLD, C_RESET);
    printf("  k9 levels         list the levels\n"
           "  k9 start <n>      start level n\n"
           "  k9 brief          the current level's briefing\n"
           "  k9 map [--table]  the level's units, live from /proc\n"
           "  k9 hint           a hint (ask again for the next one)\n"
           "  k9 check          check the level from real system state\n"
           "  k9 predict <u..>  (some levels) record which units you expect to restart\n"
           "  k9 send <u> <t>   send a message to a unit and print its reply\n"
           "  k9 restart        restart the current level\n"
           "  k9 stop           stop the level's processes\n\n"
           "  Real tools work too: pidin, slay, kill, slmctl, slog2info, ls /dev/name/local\n\n");
}

int main(int argc, char **argv)
{
    const char *nc = getenv("K9_COLOR");
    if ((nc && !strcmp(nc, "0")) || getenv("NO_COLOR")) k9_color = 0;
    setvbuf(stdout, NULL, _IOLBF, 0);

    if (argc < 2 || !strcmp(argv[1], "help") || !strcmp(argv[1], "-h")) { usage(); return 0; }
    const char *cmd = argv[1];
    if (!strcmp(cmd, "levels")) { cmd_levels(); return 0; }
    if (!strcmp(cmd, "intro")) { cmd_intro(); return 0; }
    if (!strcmp(cmd, "start")) {
        if (argc < 3) { fprintf(stderr, "usage: k9 start <n>\n"); return 2; }
        int id = parse_level(argv[2]);
        if (!id) { fprintf(stderr, "k9: '%s' is not a level number (see k9 levels)\n", argv[2]); return 2; }
        return cmd_start(id);
    }
    if (!strcmp(cmd, "stop")) { teardown(); printf("  level stopped.\n"); return 0; }
    if (!strcmp(cmd, "map")) return cmd_map(argc > 2 && (!strcmp(argv[2], "--table") || !strcmp(argv[2], "-t")));
    if (!strcmp(cmd, "stream")) return cmd_stream(argc - 2, argv + 2);

    static const char *const level_cmds[] = { "brief", "hint", "check", "restart", "predict", "send", NULL };
    int known = 0;
    for (int i = 0; level_cmds[i]; i++) known |= !strcmp(cmd, level_cmds[i]);
    if (!known) { fprintf(stderr, "k9: unknown command '%s'\n", cmd); usage(); return 2; }

    const level_t *lv = level_by_id(current_level());
    if (!lv) { printf("  No level running. Try: k9 levels, then k9 start 1\n"); return 2; }
    if (!strcmp(cmd, "brief")) { cmd_brief(lv); return 0; }
    if (!strcmp(cmd, "hint")) { cmd_hint(lv); return 0; }
    if (!strcmp(cmd, "check")) return cmd_check(lv);
    if (!strcmp(cmd, "restart")) return cmd_start(lv->id);
    if (!strcmp(cmd, "predict")) return cmd_predict(lv, argc - 2, argv + 2);
    return cmd_send(lv, argc - 2, argv + 2);   /* the only one left */
}
