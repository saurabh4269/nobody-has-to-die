/* Nobody Has To Die (kill -9). Shared definitions for the CLI (k9) and the units (k9u). */
#ifndef K9_H
#define K9_H

#include <stdio.h>
#include <sys/types.h>

#define K9_ROOT   "/tmp/k9"
#define K9_RUN    K9_ROOT "/run"      /* units write <name>.pid / <name>.gen / <name>.log here */
#define K9_LAB    K9_ROOT "/lab"      /* the player's editable copy of the level's config */
#define K9_STATE  K9_ROOT "/state"    /* current level, solved levels, predictions */
/* Both can be set at build time for a target without our boot image (see HARDWARE-BRINGUP.md):
 *   make pi5 K9_BIN=/data/k9/bin K9_SHARE=/data/k9/share */
#ifndef K9_SHARE
#define K9_SHARE  "/usr/share/k9"     /* read-only level assets shipped in the image */
#endif
#ifndef K9_BIN
#define K9_BIN    "/proc/boot"        /* where unit links (beacon, router, ...) live */
#endif

#define K9_MAX_UNITS   12
#define K9_NAME_MAX    24

/* ---- small file helpers (k9lib.c) ---- */
int   k9_mkdirs(const char *path);
int   k9_read_int(const char *path, int dflt);
int   k9_write_int(const char *path, int v);
int   k9_write_str(const char *path, const char *s);
char *k9_read_str(const char *path, char *buf, size_t len);  /* NULL if missing; strips trailing \n */
int   k9_append(const char *path, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
int   k9_copy(const char *src, const char *dst);
int   k9_file_contains(const char *path, const char *needle);
int   k9_run_capture(const char *cmd, char *out, size_t len); /* popen helper, returns exit status */
void  k9_rm_rf(const char *path);

/* ---- unit bookkeeping ---- */
void  k9_unit_path(char *buf, size_t len, const char *name, const char *ext);
int   k9_unit_gen(const char *name);           /* 0 if never started */
pid_t k9_unit_pid(const char *name);           /* recorded pid if that pid is alive and runs a unit of that name, else 0 */
int   k9_unit_connect(const char *name);       /* ConnectAttach to the unit's published channel; -1 if not available */

/* ---- /proc inspection (what pidin shows; k9lib.c) ---- */
typedef struct {
    pid_t pid, parent;
    uid_t uid, euid;
    int   nthreads;
    int   base_priority;
    int   usr1_pending;   /* SIGUSR1 pending at process level */
    char  name[64];       /* basename of the executable path, as pidin prints it */
} k9_proc_t;

typedef struct {
    int   tid;
    int   state;          /* STATE_* from <sys/states.h> */
    int   priority;       /* current (possibly inherited) priority */
    int   real_priority;  /* base priority */
    pid_t blocked_pid;    /* for SEND/REPLY: the server pid; 0 otherwise */
    int   blocked_chid;   /* for RECEIVE: chid; for SEND/REPLY: server chid */
    int   usr1_pending;   /* SIGUSR1 is pending on this thread (delivered but not yet acted on) */
} k9_thread_t;

int  k9_proc_info(pid_t pid, k9_proc_t *out);                    /* 0 ok, -1 gone */
int  k9_proc_threads(pid_t pid, k9_thread_t *out, int max);      /* number of threads read */
const char *k9_state_name(int state);
int  k9_find_by_name(const char *name, pid_t *pids, int max);    /* scan /proc for processes whose name matches */

/* ---- terminal ---- */
extern int k9_color;
#define C(code) (k9_color ? "\033[" code "m" : "")
#define C_RESET  C("0")
#define C_BOLD   C("1")
#define C_DIM    C("2")
#define C_RED    C("31")
#define C_GREEN  C("32")
#define C_YELLOW C("33")
#define C_BLUE   C("34")
#define C_MAG    C("35")
#define C_CYAN   C("36")

#endif
