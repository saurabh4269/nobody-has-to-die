/* kill -9: level definitions. Each check() reads real system state only. */
#include "game.h"

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef __QNXNTO__
#include <sys/states.h>
#endif

/* =====================================================================
 * Level 1: The Undying (slm supervision and respawn)
 * ===================================================================== */

static int l1_setup(void)
{
    if (game_copy_asset("undying", "slm.xml") != 0) return -1;
    /* -R: allow plenty of restarts, so a few kill -9s only bring beacon back. A long enough storm can still
     * exhaust slm's budget, which is why the L1 win also needs the last beacon to have exited on slm's SIGTERM. */
    static const char *const extra[] = { "-v", "-R", "1000/min", NULL };
    if (game_slm_start(K9_LAB "/slm.xml", extra) <= 0) return -1;
    if (game_wait_unit("beacon", 10) != 0) return -1;
    char b[16];
    snprintf(b, sizeof b, "%d", (int)game_slm_pid());
    game_record("l1.slm", b);
    return 0;
}

static check_result_t l1_check(void)
{
    char b[16], out[1024];
    pid_t slm = game_slm_pid();
    pid_t slm0 = game_recall("l1.slm", b, sizeof b) ? atoi(b) : -1;
    if (slm <= 0 || slm != slm0) {
        say_bad("the supervisor (slm) is gone. It was vital: you were told to change its mind, not to kill it.");
        return CHECK_LOST;
    }
    say_ok("slm is alive (pid %d, the same one the level started)", (int)slm);

    int gen = k9_unit_gen("beacon");
    pid_t pid = k9_unit_pid("beacon");
    if (pid > 0) {
        say_no("beacon is running (pid %d, generation %d)", (int)pid, gen);
        if (gen > 1) say_info("it has been started %d times. Something keeps bringing it back. Who is its parent? (pidin -p beacon -F \"%%a %%e %%N\")", gen);
        return CHECK_NOT_YET;
    }
    say_ok("no beacon process right now (it was started %d time%s)", gen, gen == 1 ? "" : "s");

    say_info("watching for a respawn for 3 seconds...");
    sleep(3);
    pid = k9_unit_pid("beacon");
    if (pid > 0) {
        say_no("beacon came back (pid %d, generation %d)", (int)pid, k9_unit_gen("beacon"));
        return CHECK_NOT_YET;
    }
    say_ok("still no beacon after 3 seconds");

    game_slm_query("inactive", out, sizeof out);
    if (!game_list_has(out, "beacon")) {
        say_no("slm does not list beacon as inactive (slmctl inactive)");
        return CHECK_NOT_YET;
    }
    say_ok("slm itself reports the beacon component as stopped (slmctl inactive)");
    char log[4096], *last;
    k9_read_str(K9_RUN "/beacon.log", log, sizeof log);
    last = strrchr(log, '\n');
    last = last ? last + 1 : log;
    if (!strstr(last, "stopping: SIGTERM")) {
        say_no("the last beacon did not shut down cleanly (it was killed, not stopped). slm gave up on it rather than being told.");
        return CHECK_NOT_YET;
    }
    say_ok("the last beacon got SIGTERM and shut down cleanly: it was stopped, not killed");
    return CHECK_WIN;
}

static const level_t level1 = {
    .id = 1, .slug = "undying", .goal = "Make beacon stop for good, without killing its supervisor.", .title = "The Undying", .idea = "slm supervision and respawn",
    .briefing =
        "  A unit called 'beacon' is running on this machine. Your job: make it stop. For good.\n"
        "\n"
        "  Start the obvious way. Find its pid (k9 map, or pidin) and kill -9 it.\n"
        "  Then look again.\n"
        "\n"
        "  Goal: no beacon process, and it stays gone.",
    .rules =
        "  - The supervisor (slm) is vital. If it dies, you lose.\n"
        "  - The lab copy of the supervisor's config is in /tmp/k9/lab/slm.xml (read it).",
    .hints = {
        "kill -9 really does kill it. Run 'k9 map' afterwards and compare PID and GEN.",
        "Who starts the beacon? 'pidin -F \"%a %b %N\"' prints pid, parent pid and name. Look up the parent.",
        "The parent is slm, QNX's System Launch and Monitor. It restarts components that die. "
        "Read /tmp/k9/lab/slm.xml and 'use slmctl'.",
        "Ask the supervisor instead of fighting it: slmctl \"stop beacon\". Then 'slmctl inactive' and k9 check.",
    },
    .units = { "slm", "beacon" },
    .setup = l1_setup,
    .check = l1_check,
};

/* =====================================================================
 * Level 2: Domino (slm dependency graph)
 * ===================================================================== */

static const char *const l2_units[] = { "store", "cache", "web", "report", "audit", NULL };

static int l2_setup(void)
{
    if (game_copy_asset("domino", "slm.xml") != 0 || game_copy_asset("domino", "cache.conf") != 0) return -1;
    static const char *const extra[] = { "-v", "-R", "1000/min", NULL };
    if (game_slm_start(K9_LAB "/slm.xml", extra) <= 0) return -1;
    for (int i = 0; l2_units[i]; i++) if (game_wait_unit(l2_units[i], 15) != 0) return -1;
    char b[16];
    snprintf(b, sizeof b, "%d", (int)game_slm_pid());
    game_record("l2.slm", b);
    return 0;
}

static check_result_t l2_check(void)
{
    char b[256];
    pid_t slm = game_slm_pid();
    pid_t slm0 = game_recall("l2.slm", b, sizeof b) ? atoi(b) : -1;
    if (slm <= 0 || slm != slm0) { say_bad("slm is gone or was replaced. The supervisor is vital."); return CHECK_LOST; }
    say_ok("slm is alive (pid %d)", (int)slm);

    /* which units have restarted since the level began? (from their own generation counters) */
    char changed[128] = "";
    int nchanged = 0, missing = 0;
    for (int i = 0; l2_units[i]; i++) {
        int gen = k9_unit_gen(l2_units[i]);
        if (k9_unit_pid(l2_units[i]) <= 0) missing++;
        if (gen > 1) {
            strcat(changed, nchanged ? " " : "");
            strcat(changed, l2_units[i]);
            nchanged++;
        }
    }
    char pred[128];
    int have_pred = game_recall("predict", pred, sizeof pred) != NULL;
    if (missing) {
        say_no("%d unit%s not running yet (slm may still be restarting things). Look again in a moment.", missing, missing == 1 ? " is" : "s are");
        return CHECK_NOT_YET;
    }
    char ver[16] = "?";
    game_unit_file("cache", "version", ver, sizeof ver);
    if (nchanged == 0) {
        say_no("cache is running config %s (you need v2), and nothing has restarted yet", ver);
        if (!have_pred) say_info("before you change anything: record your prediction with k9 predict <units that will restart>");
        else say_ok("your prediction is on record: %s", pred);
        return CHECK_NOT_YET;
    }
    if (!have_pred) {
        say_bad("units restarted (%s) but no prediction was recorded first. Predict, then act.", changed);
        return CHECK_LOST;
    }
    say_ok("prediction on record: %s", pred);
    say_info("units that actually restarted (generation > 1): %s", changed);
    if (game_list_has(changed, "store") || game_list_has(changed, "audit")) {
        say_bad("store or audit restarted. The blast radius was bigger than it had to be.");
        return CHECK_LOST;
    }
    if (strcmp(ver, "v2") != 0) {
        say_no("cache restarted but is still running config %s. Did you edit /tmp/k9/lab/cache.conf first?", ver);
        if (strcmp(pred, changed) == 0) return CHECK_NOT_YET;
        say_bad("and your prediction (%s) did not match what restarted (%s)", pred, changed);
        return CHECK_LOST;
    }
    say_ok("cache is running config v2");
    if (strcmp(pred, changed) != 0) {
        say_bad("your prediction (%s) does not match what slm actually restarted (%s)", pred, changed);
        say_info("read the <SLM:depend state=...> lines in /tmp/k9/lab/slm.xml: session vs stateless");
        return CHECK_LOST;
    }
    say_ok("your prediction matched reality exactly: %s", changed);
    say_ok("store and audit kept their original processes");
    return CHECK_WIN;
}

static void l2_map(void)
{
    char v[16] = "?";
    game_unit_file("cache", "version", v, sizeof v);
    char pred[128];
    printf("  cache config: %s   (lab file: /tmp/k9/lab/cache.conf)\n", v);
    printf("  prediction:   %s\n", game_recall("predict", pred, sizeof pred) ? pred : "(none yet: k9 predict <units>)");
    printf("  dependencies: slmctl \"needs cache\", slmctl \"usedby cache\", or read /tmp/k9/lab/slm.xml\n");
}

static const level_t level2 = {
    .id = 2, .slug = "domino", .goal = "Get cache onto config v2, after predicting exactly which units will restart.", .title = "Domino", .idea = "slm dependencies: who restarts with whom",
    .briefing =
        "  Five units run under slm: store, cache, web, report, audit. The cache is running an old\n"
        "  config (v1). Get it onto v2, and touch as little as possible.\n"
        "\n"
        "  The catch: before you change anything, write down which units you expect to restart:\n"
        "      k9 predict cache ...\n"
        "  Then make the change. The level is won only if reality matches your prediction.",
    .rules =
        "  - Edit /tmp/k9/lab/cache.conf (the cache reads it when it starts).\n"
        "  - store and audit must keep running untouched.\n"
        "  - slm is vital.",
    .hints = {
        "The cache reads its version from /tmp/k9/lab/cache.conf when it starts. Change it with: "
        "sed -i s/v1/v2/ /tmp/k9/lab/cache.conf",
        "A config change needs a restart of the cache. slm restarts components for you: slmctl \"restart cache\".",
        "Who else goes down with the cache? slmctl \"usedby cache\" lists its dependents. "
        "Then read each <SLM:depend> line in /tmp/k9/lab/slm.xml.",
        "state=\"session\" dependents are stopped and restarted with their prerequisite; state=\"stateless\" ones "
        "are left alone. So: k9 predict cache web, then slmctl \"restart cache\".",
    },
    .units = { "slm", "store", "cache", "web", "report", "audit" },
    .setup = l2_setup,
    .check = l2_check,
    .map_extra = l2_map,
    .uses_predict = 1,
};

/* =====================================================================
 * Level 3: Gridlock (Send/Receive/Reply, signals and _NTO_CHF_UNBLOCK)
 * ===================================================================== */

static const char *const l3_units[] = { "ui", "router", "planner", "relay", "driver", NULL };

static int l3_setup(void)
{
    static const char *const a_driver[] = { "--wedge", "--unblock", NULL };
    static const char *const a_relay[] = { "--next", "driver", NULL };
    static const char *const a_planner[] = { "--next", "relay", "--unblock", NULL };
    static const char *const a_router[] = { "--next", "planner", "--unblock", NULL };
    static const char *const a_ui[] = { "--to", "router", NULL };
    if (game_start_unit("driver", a_driver) <= 0) return -1;
    if (game_start_unit("relay", a_relay) <= 0) return -1;
    if (game_start_unit("planner", a_planner) <= 0) return -1;
    if (game_start_unit("router", a_router) <= 0) return -1;
    if (game_start_unit("ui", a_ui) <= 0) return -1;
    /* wait until the request has travelled the whole chain and the driver is holding it */
    return game_wait_file_contains(K9_RUN "/driver.log", "never answers", 10);
}

/* Count SIGUSR1s: the ones a unit's handler ran for, plus the ones still pending in the kernel
 * (a thread REPLY-blocked on an _NTO_CHF_UNBLOCK server keeps the signal pending). */
static int l3_signals(char *who, size_t len)
{
    int total = 0;
    who[0] = 0;
    for (int i = 0; l3_units[i]; i++) {
        char p[128], text[1024];
        int n = 0;
        k9_unit_path(p, sizeof p, l3_units[i], "signals");
        if (k9_read_str(p, text, sizeof text)) for (char *c = text; (c = strstr(c, "SIGUSR1")); c++) n++;
        pid_t pid = k9_unit_pid(l3_units[i]);
        if (pid > 0) {
            k9_proc_t pi;
            k9_thread_t th[4];
            int nt = k9_proc_threads(pid, th, 4);
            for (int t = 0; t < nt; t++) n += th[t].usr1_pending;
            if (k9_proc_info(pid, &pi) == 0) n += pi.usr1_pending;
        }
        if (n) {
            size_t l = strlen(who);
            snprintf(who + l, len - l, "%s%s x%d", l ? ", " : "", l3_units[i], n);
        }
        total += n;
    }
    return total;
}

static check_result_t l3_check(void)
{
    for (int i = 0; l3_units[i]; i++) {
        if (!game_unit_alive_gen1(l3_units[i])) {
            say_bad("casualty: %s is dead or was restarted. Nobody had to die here.", l3_units[i]);
            return CHECK_LOST;
        }
    }
    say_ok("all five units alive, none restarted");
    char who[128], reply[128];
    int sigs = l3_signals(who, sizeof who);
    int got = game_unit_file("ui", "reply", reply, sizeof reply) != NULL;
    if (sigs == 0 && !got) {
        say_no("ui is still waiting for its answer, and no signal has been sent yet");
        return CHECK_NOT_YET;
    }
    if (sigs > 1) {
        say_bad("%d SIGUSR1s were delivered (%s). You had one.", sigs, who);
        return CHECK_LOST;
    }
    if (!got) {
        say_bad("your one signal went to %s, and ui is still REPLY-blocked. Who was that unit blocked on, and what are that server's channel flags?", who);
        return CHECK_LOST;
    }
    say_ok("exactly one SIGUSR1 was used (%s)", who);
    say_ok("ui got its reply: \"%s\"", reply);
    return CHECK_WIN;
}

static void l3_map(void)
{
    printf("  channels:  ");
    for (int i = 1; l3_units[i]; i++) {
        char f[40] = "?";
        game_unit_file(l3_units[i], "chan", f, sizeof f);
        printf("%s%s=%s", i > 1 ? "  " : "", l3_units[i], !strcmp(f, "0") ? "plain" : "UNBLOCK");
    }
    char who[128], reply[128];
    int sigs = l3_signals(who, sizeof who);
    printf("\n  signals used: %d of 1%s%s%s\n", sigs, sigs ? " (" : "", sigs ? who : "", sigs ? ")" : "");
    printf("  ui's answer:  %s\n", game_unit_file("ui", "reply", reply, sizeof reply) ? reply : "(still waiting)");
}

static const level_t level3 = {
    .id = 3, .slug = "gridlock", .goal = "Get ui its answer with ONE SIGUSR1 and no casualties.", .title = "Gridlock", .idea = "Send/Receive/Reply and _NTO_CHF_UNBLOCK",
    .briefing =
        "  'ui' asked a question an hour ago and is still waiting. Somewhere down the line, a\n"
        "  driver is waiting for hardware that will never answer.\n"
        "\n"
        "  Get ui an answer. Nobody dies: no kill -9, no restarts.\n"
        "  You get exactly ONE non-lethal signal:  kill -USR1 <pid>\n"
        "  (every unit handles SIGUSR1 and survives it).",
    .rules =
        "  - One SIGUSR1, to one unit. A second signal loses the level.\n"
        "  - Any unit dying or restarting loses the level.\n"
        "  - Channel flags are shown on the map (k9 map). Unit logs: /tmp/k9/run/<unit>.log",
    .hints = {
        "pidin shows each thread's state. REPLY means: I sent a message and I'm waiting for the reply. "
        "The Blocked column is the pid I'm waiting on.",
        "Follow the chain from ui: ui -> router -> planner -> relay -> driver. Who is waiting on whom?",
        "A signal makes a REPLY-blocked MsgSend() return EINTR, unless the *server* created its channel with "
        "_NTO_CHF_UNBLOCK. Then the server just gets an unblock pulse, and these servers ignore it.",
        "Find the one client in the chain whose server's channel is 'plain' (no UNBLOCK). The relay's channel is "
        "plain, and planner is waiting on relay: kill -USR1 <planner's pid>.",
    },
    .units = { "ui", "router", "planner", "relay", "driver" },
    .setup = l3_setup,
    .check = l3_check,
    .map_extra = l3_map,
};

/* =====================================================================
 * Level 4: Borrowed Crown (priority inheritance through message passing)
 * ===================================================================== */

static int l4_setup(void)
{
    static const char *const a_vault[] = { "--prio", "10", "--need", "40", NULL };
    return game_start_unit("vault", a_vault) > 0 ? 0 : -1;
}

static check_result_t l4_check(void)
{
    pid_t pid = k9_unit_pid("vault");
    if (pid <= 0 || k9_unit_gen("vault") != 1) { say_bad("the vault died or was restarted"); return CHECK_LOST; }
    char opened[64], last[64], tampered[16];
    if (game_unit_file("vault", "tampered", tampered, sizeof tampered))
        say_info("someone changed the vault's own priority (it caught itself idling at %s). Notice what that did to the "
                 "priority your request was handled at.", tampered);
    if (!game_unit_file("vault", "opened", opened, sizeof opened)) {
        if (game_unit_file("vault", "last", last, sizeof last)) {
            int cur = 0;
            sscanf(last, "%d", &cur);
            say_no("the vault is still locked. Your last request was handled at priority %d; it needs 40.", cur);
        } else {
            say_no("the vault is still locked (no request yet: try k9 send vault open)");
        }
        return CHECK_NOT_YET;
    }
    int cur = 0, idle = 0, sender = 0;
    sscanf(opened, "%d %d %d", &cur, &idle, &sender);
    say_ok("the vault opened: the kernel ran its thread at priority %d while it handled a request sent at priority %d", cur, sender);
    say_ok("the priority came from the client: a QNX server runs a message at its sender's priority");
    return CHECK_WIN;
}

static void l4_map(void)
{
    char last[64];
    if (game_unit_file("vault", "last", last, sizeof last)) {
        int cur = 0, b = 0;
        sscanf(last, "%d %d", &cur, &b);
        printf("  last request was handled at priority %d (vault base %d)\n", cur, b);
    } else {
        printf("  no request yet\n");
    }
    printf("  send a request:  k9 send vault open      (it sends at the priority k9 itself runs at)\n");
}

static const level_t level4 = {
    .id = 4, .slug = "crown", .goal = "Open the vault: it must handle your request at priority 40 or higher.", .title = "Borrowed Crown", .idea = "priority inheritance through messages",
    .briefing =
        "  The vault runs at priority 10. It opens only for a request that it handles while running\n"
        "  at priority 40 or higher, and it asks the kernel, not you, what priority that is.\n"
        "\n"
        "  Open the vault.",
    .rules =
        "  - Send requests with: k9 send vault open\n"
        "  - Anything else goes. (Tempted to just raise the vault's priority with slay -P? Try it.)",
    .hints = {
        "Try it: k9 send vault open. Read what the vault says about the priority it ran at. "
        "Then try raising the vault itself (slay -P 40 vault) and send again. What changed?",
        "In QNX, a server thread that receives a message runs at the priority of the client that sent it.",
        "So the request has to come from a client running at 40. The 'on' utility can launch a command at a given "
        "priority: use on",
        "on -p 40 k9 send vault open",
    },
    .units = { "vault" },
    .setup = l4_setup,
    .check = l4_check,
    .map_extra = l4_map,
};

/* =====================================================================
 * Level 5: Two Owners (resource managers and the pathname space)
 * ===================================================================== */

static int l5_setup(void)
{
    static const char *const none[] = { NULL };
    if (game_start_unit("thermod", none) <= 0) return -1;
    if (game_wait_path("/dev/k9/thermo", 10) != 0) return -1;
    if (game_start_unit("display", none) <= 0) return -1;
    return game_wait_file_contains(K9_RUN "/display.status", "reads=", 5);
}

static void l5_status(int *fresh_streak, int *errors, char *last, size_t len)
{
    char st[256] = "";
    game_unit_file("display", "status", st, sizeof st);
    char *p;
    *fresh_streak = (p = strstr(st, "fresh_streak=")) ? atoi(p + 13) : 0;
    *errors = (p = strstr(st, "errors=")) ? atoi(p + 7) : 0;
    snprintf(last, len, "%s", (p = strstr(st, "last=")) ? p + 5 : "?");
}

static check_result_t l5_check(void)
{
    if (!game_unit_alive_gen1("display")) { say_bad("the display died or was restarted"); return CHECK_LOST; }
    int streak, errors;
    char last[128];
    l5_status(&streak, &errors, last, sizeof last);
    if (errors) {
        say_bad("the display failed %d read%s of /dev/k9/thermo: an outage. The path was left without an owner.", errors, errors == 1 ? "" : "s");
        return CHECK_LOST;
    }
    say_ok("the display has never failed a read");
    pid_t v1 = k9_unit_pid("thermod"), v2 = k9_unit_pid("thermod2");
    if (v2 <= 0) {
        say_no("thermod2 (the fixed driver) is not running");
        return CHECK_NOT_YET;
    }
    say_ok("thermod2 is running (pid %d)", (int)v2);
    if (streak < 3) {
        say_no("the display's last reading: %s (needs 3 FRESH readings in a row, has %d)", last, streak);
        return CHECK_NOT_YET;
    }
    say_ok("the display is reading fresh data from v2 (%d in a row)", streak);
    if (v1 > 0) {
        say_no("the wedged thermod v1 (pid %d) is still running. Retire it.", (int)v1);
        return CHECK_NOT_YET;
    }
    say_ok("thermod v1 is gone");
    return CHECK_WIN;
}

static void l5_map(void)
{
    int streak, errors;
    char last[128];
    l5_status(&streak, &errors, last, sizeof last);
    printf("  display: last reading \"%s\"   failed reads: %d\n", last, errors);
    printf("  who owns the path?  ls -l /dev/k9   pidin -p display fds\n");
}

static const level_t level5 = {
    .id = 5, .slug = "owners", .goal = "Swap thermod for thermod2 with zero failed reads on the display.", .title = "Two Owners", .idea = "resource managers own the pathname space",
    .briefing =
        "  /dev/k9/thermo is not a file. It is served by a process: the driver 'thermod'.\n"
        "  The display reads it once a second, and right now it reads STALE: the driver is wedged.\n"
        "  A fixed driver is installed as 'thermod2' (start it with: thermod2 &).\n"
        "\n"
        "  Swap the drivers with ZERO failed reads on the display, and retire the wedged one.",
    .rules =
        "  - The display must never fail a read (it logs every failure).\n"
        "  - Don't touch the display.",
    .hints = {
        "Kill thermod and the display's next open() fails: nobody owns /dev/k9/thermo any more.",
        "Can two processes register the same path? Start thermod2 and see what ls /dev/k9 and the display say.",
        "When several resource managers attach the same path, the newest one is asked first. So: thermod2 &, wait for "
        "FRESH on k9 map, then retire the old one.",
        "thermod2 &   then   k9 map   then   slay thermod   then   k9 check",
    },
    .units = { "thermod", "thermod2", "display" },
    .setup = l5_setup,
    .check = l5_check,
    .map_extra = l5_map,
};

/* =====================================================================
 * Level 6: Fire and Forget (pulses vs. messages)
 * ===================================================================== */

static int l6_setup(void)
{
    if (game_copy_asset("pulses", "slm.xml") != 0 || game_copy_asset("pulses", "alarm.conf") != 0) return -1;
    static const char *const extra[] = { "-v", "-R", "1000/min", NULL };
    if (game_slm_start(K9_LAB "/slm.xml", extra) <= 0) return -1;
    if (game_wait_unit("logger", 10) || game_wait_unit("alarm", 10) || game_wait_unit("sensor", 10)) return -1;
    char b[16];
    snprintf(b, sizeof b, "%d", (int)game_slm_pid());
    game_record("l6.slm", b);
    return game_wait_file_contains(K9_RUN "/logger.log", "slow disk", 10);
}

static check_result_t l6_check(void)
{
    char b[32];
    pid_t slm = game_slm_pid();
    pid_t slm0 = game_recall("l6.slm", b, sizeof b) ? atoi(b) : -1;
    if (slm <= 0 || slm != slm0) { say_bad("slm is gone or was replaced"); return CHECK_LOST; }
    if (!game_unit_alive_gen1("logger")) { say_bad("casualty: the logger died or was restarted"); return CHECK_LOST; }
    say_ok("slm and the logger are alive and untouched");
    pid_t alarm = k9_unit_pid("alarm");
    if (alarm <= 0) { say_no("alarm is not running (slm may be restarting it)"); return CHECK_NOT_YET; }
    char mode[16] = "?";
    game_unit_file("alarm", "mode", mode, sizeof mode);
    k9_thread_t th[4];
    int nt = k9_proc_threads(alarm, th, 4);
    int h0 = game_unit_file_int("alarm", "handled", 0);
    int p0 = game_unit_file_int("logger", "pulses", 0);
    say_info("watching the alarm for 3 seconds (the sensor fires 2 events a second)...");
    sleep(3);
    int h1 = game_unit_file_int("alarm", "handled", 0);
    int p1 = game_unit_file_int("logger", "pulses", 0);
    int alarm_now = k9_unit_pid("alarm") == alarm;
    nt = k9_proc_threads(alarm, th, 4);
    const char *st = nt ? k9_state_name(th[0].state) : "?";
    say_info("alarm (notify=%s) handled %d new event%s; it is in state %s", mode, h1 - h0, h1 - h0 == 1 ? "" : "s", st);
    if (!alarm_now) { say_no("alarm restarted while I was watching; check again"); return CHECK_NOT_YET; }
    if (h1 - h0 < 4) {
        say_no("the alarm is not keeping up with the sensor");
        return CHECK_NOT_YET;
    }
    say_ok("the alarm keeps up with the sensor");
    if (strcmp(mode, "pulse") != 0 || p1 == 0) {
        say_no("the logger has not received any pulses from the alarm yet (it may still be finishing a slow write)");
        return CHECK_NOT_YET;
    }
    say_ok("the logger has received %d pulses from the alarm (%d while I watched); the alarm never waits for it", p1, p1 - p0);
    return CHECK_WIN;
}

static void l6_map(void)
{
    char mode[16] = "?";
    game_unit_file("alarm", "mode", mode, sizeof mode);
    int sent = game_unit_file_int("sensor", "sent", 0);
    printf("  sensor sent %d event%s; alarm (notify=%s) handled %d; logger got %d pulses\n",
           sent, sent == 1 ? "" : "s", mode, game_unit_file_int("alarm", "handled", 0),
           game_unit_file_int("logger", "pulses", 0));
    printf("  config: /tmp/k9/lab/alarm.conf    supervisor: slmctl \"listall -v\"\n");
}

static const level_t level6 = {
    .id = 6, .slug = "pulses", .goal = "Make the alarm keep up with the sensor. Leave the logger alone.", .title = "Fire and Forget", .idea = "pulses: notify without waiting",
    .briefing =
        "  The sensor fires events at the alarm, twice a second. For every event, the alarm\n"
        "  notifies the logger. But the logger writes to a very slow disk before it replies...\n"
        "  and the alarm waits for that reply. Events are piling up.\n"
        "\n"
        "  Make the alarm keep up. Leave the logger alone.",
    .rules =
        "  - Don't kill or restart the logger.\n"
        "  - The alarm's config is /tmp/k9/lab/alarm.conf; it reads it when it starts.",
    .hints = {
        "pidin: what state is the alarm in, and who is it blocked on?",
        "MsgSend() waits for a reply. A pulse (MsgSendPulse) is a tiny, fire-and-forget message: the sender never blocks.",
        "Look at /tmp/k9/lab/alarm.conf. Change notify=send to notify=pulse.",
        "sed -i s/notify=send/notify=pulse/ /tmp/k9/lab/alarm.conf; slmctl \"restart alarm\"; k9 check",
    },
    .units = { "slm", "sensor", "alarm", "logger" },
    .setup = l6_setup,
    .check = l6_check,
    .map_extra = l6_map,
};

/* =====================================================================
 * Level 7: No Ability (procmgr abilities: root is split into pieces)
 * ===================================================================== */

static int l7_setup(void)
{
    if (game_copy_asset("ability", "slm.xml") != 0) return -1;
    static const char *const extra[] = { "-v", "-R", "1000/min", NULL };
    if (game_slm_start(K9_LAB "/slm.xml", extra) <= 0) return -1;
    if (game_wait_unit("porter", 10) != 0) return -1;
    return game_wait_file_contains(K9_RUN "/porter.io", "denied", 10);
}

static check_result_t l7_check(void)
{
    pid_t pid = k9_unit_pid("porter");
    if (pid <= 0) { say_no("porter is not running"); return CHECK_NOT_YET; }
    k9_proc_t pi;
    k9_proc_info(pid, &pi);
    char io[128] = "";
    game_unit_file("porter", "io", io, sizeof io);
    if (pi.uid == 0 || pi.euid == 0) {
        say_no("porter (pid %d) is running as root (uid %d from /proc). That works, and that is the problem.", (int)pid, (int)pi.uid);
        return CHECK_NOT_YET;
    }
    say_ok("porter (pid %d) runs as uid %d, not root (from /proc)", (int)pid, (int)pi.uid);
    if (!strstr(io, "granted")) {
        say_no("porter still cannot get I/O privileges (%s)", io);
        return CHECK_NOT_YET;
    }
    say_ok("porter got I/O privileges (ThreadCtl _NTO_TCTL_IO succeeded)");
    if (!strstr(io, "setuid0=denied")) {
        say_no("porter could become root (setuid(0) worked). It has more power than it needs.");
        return CHECK_NOT_YET;
    }
    say_ok("porter could NOT become root (setuid(0) refused): it has exactly what it needs");
    return CHECK_WIN;
}

static void l7_map(void)
{
    char io[128] = "(no report yet)";
    game_unit_file("porter", "io", io, sizeof io);
    printf("  porter reports: %s\n", io);
    printf("  porter's log:   /tmp/k9/run/porter.log     supervisor config: /tmp/k9/lab/slm.xml\n");
}

static const level_t level7 = {
    .id = 7, .slug = "ability", .goal = "Give porter I/O access as uid 100, and nothing more.", .title = "No Ability", .idea = "procmgr abilities: least privilege",
    .briefing =
        "  'porter' talks to I/O ports, which needs I/O privileges. It was started as an ordinary\n"
        "  user (uid 100), and it fails: Operation not permitted.\n"
        "\n"
        "  The lazy fix is to run it as root. Don't. Run porter as uid 100 with exactly the one\n"
        "  privilege it needs, and nothing more.",
    .rules =
        "  - porter must not run as root, and must not be able to become root.\n"
        "  - Launch it yourself once slm has stopped supervising it.",
    .hints = {
        "cat /tmp/k9/run/porter.log. What fails, and with which error?",
        "In QNX, root's powers are split into procmgr abilities (io, priority, setuid, ...). A non-root process can be "
        "granted one ability without becoming root. 'use on' shows the -A option.",
        "First take porter away from slm (slmctl \"stop porter\"), then start it yourself with on -u 100:100 -A ...",
        "slmctl \"stop porter\"; on -u 100:100 -A nonroot,allow,io porter &",
    },
    .units = { "slm", "porter" },
    .setup = l7_setup,
    .check = l7_check,
    .map_extra = l7_map,
};

/* =====================================================================
 * Level 8: Untrusted (pathtrust + the untrusted_exec ability)
 * ===================================================================== */

static int l8_setup(void)
{
    if (game_copy_asset("untrusted", "slm.xml") != 0) return -1;
    k9_mkdirs(K9_LAB "/plugins");
    static const char *const none[] = { NULL };
    if (game_start_unit("intruder", none) <= 0) return -1;
    if (game_wait_path(K9_LAB "/plugins/updater", 5) != 0) return -1;
    static const char *const extra[] = { "-v", "-R", "1000/min", NULL };
    if (game_slm_start(K9_LAB "/slm.xml", extra) <= 0) return -1;
    if (game_wait_unit("loader", 10) != 0) return -1;
    return game_wait_file_contains(K9_RUN "/plugins.log", "updater ran", 10);
}

/* How many times did <plugin> run for loader generation <gen>? (plugins append to plugins.log) */
static int l8_runs(const char *plugin, int gen)
{
    char text[16384], needle[64];
    if (!k9_read_str(K9_RUN "/plugins.log", text, sizeof text)) return 0;
    snprintf(needle, sizeof needle, "(loader gen %d,", gen);
    int n = 0;
    for (char *line = strtok(text, "\n"); line; line = strtok(NULL, "\n"))
        if (!strncmp(line, plugin, strlen(plugin)) && line[strlen(plugin)] == ' ' && strstr(line, needle)) n++;
    return n;
}

static check_result_t l8_check(void)
{
    if (!game_unit_alive_gen1("intruder")) {
        say_bad("the intruder was stopped. In real life you can't kill the attacker; you harden the loader.");
        return CHECK_LOST;
    }
    pid_t pid = k9_unit_pid("loader");
    if (pid <= 0) { say_no("the loader is not running"); return CHECK_NOT_YET; }
    int gen = k9_unit_gen("loader");
    say_info("watching the current loader (generation %d) for 5 seconds...", gen);
    sleep(5);
    if (k9_unit_pid("loader") != pid) { say_no("the loader restarted while I watched; check again"); return CHECK_NOT_YET; }
    int bad = l8_runs("updater", gen), good = l8_runs("indexer", gen);
    char st[256] = "";
    game_unit_file("loader", "status", st, sizeof st);
    say_info("loader says: %s", st);
    if (bad) {
        say_no("the planted program ran %d time%s from /tmp under this loader", bad, bad == 1 ? "" : "s");
        return CHECK_NOT_YET;
    }
    say_ok("the planted program has not run under this loader");
    if (!strstr(st, "Operation not permitted")) {
        say_no("but the loader isn't being refused either (is anything planted right now?)");
        return CHECK_NOT_YET;
    }
    say_ok("the kernel refused to run it: Operation not permitted (pathtrust)");
    if (!good) {
        say_no("the trusted plugin (indexer, in the boot image) isn't running either. Too much was taken away.");
        return CHECK_NOT_YET;
    }
    say_ok("the trusted plugin from the boot image still runs (%d time%s)", good, good == 1 ? "" : "s");
    return CHECK_WIN;
}

static void l8_map(void)
{
    char st[256] = "(no report yet)", cfg[256] = "";
    game_unit_file("loader", "status", st, sizeof st);
    printf("  loader: %s\n", st);
    k9_read_str("/proc/config", cfg, sizeof cfg);
    printf("  pathtrust: %s    plugins dir: %s/plugins\n", strstr(cfg, "pathtrust:1") ? "on (procnto -qt)" : "off", K9_LAB);
}

static const level_t level8 = {
    .id = 8, .slug = "untrusted", .goal = "Stop the loader running planted code. Its trusted plugin must keep running.",
    .title = "Untrusted", .idea = "pathtrust: only trusted filesystems may execute",
    .briefing =
        "  The loader runs plugins: one trusted plugin from the boot image, and anything it finds in\n"
        "  /tmp/k9/lab/plugins. Something keeps planting a program called 'updater' there, and the\n"
        "  loader happily runs it.\n"
        "\n"
        "  Make the loader unable to run what was planted, while its trusted plugin keeps working.",
    .rules =
        "  - The intruder is the outside world: you can't stop it (deleting its file won't last either).\n"
        "  - The loader is supervised by slm (config: /tmp/k9/lab/slm.xml).",
    .hints = {
        "cat /tmp/k9/run/plugins.log shows what ran, from where. One path is the boot image, one is the RAM disk.",
        "This image boots with pathtrust on (cat /proc/config). Only the boot image is a trusted filesystem; "
        "/tmp is not. So why can the loader still run from /tmp?",
        "Pathtrust only stops processes that lack the 'untrusted_exec' ability, and every process has it by default. "
        "Take it away from the loader with on -A.",
        "slmctl \"stop loader\"; on -A deny,all,inherit,untrusted_exec loader &",
    },
    .units = { "slm", "loader", "intruder" },
    .setup = l8_setup,
    .check = l8_check,
    .map_extra = l8_map,
};

const level_t *k9_levels[] = { &level1, &level2, &level3, &level4, &level5, &level6, &level7, &level8 };
const int k9_nlevels = sizeof k9_levels / sizeof k9_levels[0];
