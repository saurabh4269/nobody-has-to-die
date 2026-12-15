/* kill -9: game engine interface shared by the CLI (k9.c) and the level definitions (levels.c). */
#ifndef K9_GAME_H
#define K9_GAME_H

#include "k9.h"

#define MAX_HINTS 6

typedef enum { CHECK_NOT_YET = 0, CHECK_WIN = 1, CHECK_LOST = 2 } check_result_t;

typedef struct level {
    int         id;
    const char *slug;           /* e.g. "undying" */
    const char *title;          /* e.g. "The Undying" */
    const char *idea;           /* QNX mechanism taught, one line */
    const char *goal;           /* the goal in one plain sentence (goal bar of the live view) */
    const char *briefing;       /* story + goal, shown by k9 start / k9 brief */
    const char *rules;          /* what is allowed / forbidden */
    const char *hints[MAX_HINTS];
    const char *units[K9_MAX_UNITS];   /* unit names shown on the map, in order */
    int  (*setup)(void);               /* launch the level's processes; 0 ok */
    check_result_t (*check)(void);     /* print [ok]/[--] lines; decide from real system state */
    void (*map_extra)(void);           /* optional extra lines under the map */
    int  uses_predict;                 /* level asks for k9 predict before the change */
} level_t;

extern const level_t *k9_levels[];
extern const int k9_nlevels;

/* ---- engine services used by levels (k9.c) ---- */
void  say_ok(const char *fmt, ...)   __attribute__((format(printf, 1, 2)));
void  say_no(const char *fmt, ...)   __attribute__((format(printf, 1, 2)));
void  say_bad(const char *fmt, ...)  __attribute__((format(printf, 1, 2)));
void  say_info(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

int   game_copy_asset(const char *level_slug, const char *file);   /* /proc/boot/k9/<slug>/<file> -> lab */
pid_t game_spawn(const char *const argv[], int detach);            /* spawn and return pid */
int   game_wait_path(const char *path, int seconds);               /* 0 once the path exists */
int   game_wait_unit(const char *name, int seconds);               /* 0 once the unit's pid is alive */
pid_t game_slm_start(const char *config, const char *const extra_args[]);
pid_t game_slm_pid(void);                  /* pid recorded at level start, if still alive and still slm */
int   game_slm_query(const char *query, char *out, size_t len);   /* runs slmctl "<query>" */
int   game_list_has(const char *list, const char *word);           /* word appears as a whole token */
pid_t game_start_unit(const char *name, const char *const args[]); /* spawn /proc/boot/<name> args..., wait for it */
int   game_unit_alive_gen1(const char *name);                      /* alive and never restarted */
int   game_unit_file_int(const char *name, const char *ext, int dflt);
char *game_unit_file(const char *name, const char *ext, char *buf, size_t len);
int   game_wait_file_contains(const char *path, const char *needle, int seconds);
void  game_nap_ms(int ms);
void  game_record(const char *key, const char *value);             /* K9_STATE/<key> */
char *game_recall(const char *key, char *buf, size_t len);

#endif
