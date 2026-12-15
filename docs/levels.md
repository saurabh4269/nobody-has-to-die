# Nobody Has To Die: level design

Every level follows the same loop: **observe** (`k9 map`, `pidin`, `slog2info`, `/proc`, `/dev/name/local`)
→ **find the dependency** → **change one permitted thing** inside the lab (`/tmp/k9/lab`) →
**predict** the outcome (`k9 predict ...`, on levels that ask for it) → **check** (`k9 check`).

`k9 check` never looks at what the player typed. It reads real system state: process existence and
parentage from `/proc`, thread states and blocked-on links via `devctl(DCMD_PROC_TIDSTATUS)` (the same
data `pidin` shows), slm's view of its components, names under `/dev/name/local`, and facts the units
record about themselves (their own generation counter, the priority the kernel ran them at, the replies
they received). Every level has at least one tempting wrong move, and the test suite checks that the
wrong move does **not** win.

Only game-owned processes take part: the units (`k9u`, one binary, many roles) and the game's own `slm`
instance. Units have stable names (`beacon`, `router`...), so events are recorded by name, never by
recycled PID. `k9 start` refuses to signal anything that is not in the level's own run directory.

| # | Title | QNX idea taught | What the player sees | Tempting wrong move (must not win) | Permitted change | Win condition (`k9 check`, real state) |
|---|---|---|---|---|---|---|
| 1 | **The Undying** | `slm` supervision and respawn | `beacon` keeps blinking. `kill -9` it and it comes back with a new PID and a higher generation. `pidin` shows its parent is `slm`. | `kill -9 beacon` (it respawns); killing `slm` (the supervisor is vital: instant loss) | Tell the supervisor, not the process: `slmctl "stop beacon"` | No `beacon` process for a quiet period; the game's `slm` is alive with its original PID; slm itself reports the component stopped; the last beacon exited on slm's SIGTERM (stopped, not killed) |
| 2 | **Domino** | `slm` dependency graph: what restarts when a component restarts | `store ← cache ← web`, plus `audit ← store` and `report ← cache` (`stateless`, so report is left running). The cache runs a stale config (`v1`). | Restarting `store` (whole tree bounces); killing processes by hand | Edit the cache's args in the lab config and restart only that component through `slm`; first record a **prediction** of which units will restart with `k9 predict` | `cache` runs `v2`; the set of units whose generation changed equals the player's prediction; `store` and `audit` keep their original PIDs |
| 3 | **Gridlock** | Send/Receive/Reply blocking; signals vs. `_NTO_CHF_UNBLOCK` | `ui` has waited forever for an answer. `pidin` shows a chain of REPLY-blocked units: ui → router → planner → relay → driver, and the driver sleeps forever. Only relay's channel is plain; the others set `_NTO_CHF_UNBLOCK`. | `kill -9` anything (a casualty loses the level); signalling a unit whose server set `_NTO_CHF_UNBLOCK` (it stays blocked and the one signal is spent: LOST) | Send one *non-lethal* signal (`kill -USR1`) to the unit whose MsgSend the kernel is allowed to interrupt | `ui` received a real reply (not EINTR); every unit still alive with generation 1 |
| 4 | **Borrowed Crown** | Priority inheritance through message passing | The `vault` server runs at priority 10 and opens only for a request it handles at priority ≥ 40. `k9 send vault open` is refused: "handled at 10". | Raising the vault itself (`slay -P 40 vault`): verified in QEMU, a request from a priority-10 client is still handled at 10, because the server runs at the *sender's* priority | Send the request from a client running at priority 40 (`on -p 40 k9 send vault open`): the server thread inherits the client's priority | The vault asked the kernel (`/proc`, `DCMD_PROC_TIDSTATUS`) which priority its thread ran at while handling the request: ≥ 40, and the sender's priority (`_msg_info.priority`) was ≥ 40 |
| 5 | **Two Owners** | Resource managers and the pathname space | `display` reads `/dev/k9/thermo` once a second. The driver `thermod` (v1) is wedged and returns `STALE`. A fixed driver, `thermod2`, is installed in the image. | Killing `thermod` v1 first: the display sees `ENOENT`/errors, an outage is recorded | Start v2 so it registers the *same* path (the newest registration resolves first), wait until the display reads fresh data, then retire v1 | `display` logged ≥ 3 fresh readings from v2, **zero** failed reads during the whole level, v1 no longer running |
| 6 | **Fire and Forget** | Pulses vs. messages (non-blocking notify) | `alarm` must acknowledge `sensor` events but notifies `logger` with `MsgSend`; `logger` is busy, so `alarm` sits REPLY-blocked and events pile up. | Killing `logger` (casualty); restarting `alarm` with the same config (still blocks) | Change `notify=send` to `notify=pulse` in `/tmp/k9/lab/alarm.conf`, restart `alarm` | `alarm` is not REPLY-blocked; it has handled new events since the change; `logger` alive; pulses queued at `logger` |
| 7 | **No Ability** | procmgr abilities: root is split into abilities; a non-root process can be granted exactly the one it needs | `porter` runs as uid 100 and needs I/O privileges (`ThreadCtl(_NTO_TCTL_IO)`), which fail with `EPERM`. | Running `porter` as root (the check reads its uid from `/proc`); granting `io` plus `setuid` (porter can then become root again) | Relaunch it non-root with just the one ability: `on -u 100:100 -A nonroot,allow,io porter` | `porter` alive with uid ≠ 0 (from `/proc`); it reports I/O granted, and its own `setuid(0)` probe is refused |
| 8 | **Untrusted** | pathtrust (`procnto -qt`) and the `untrusted_exec` ability | `loader` runs its trusted plugin `indexer` from the image, plus anything in `/tmp/k9/lab/plugins`. An `intruder` keeps planting `updater` there, and the loader runs it. | Deleting the planted file (it is replanted within a second); denying `spawn` (the trusted plugin stops too); killing the intruder (it is part of the scenario: LOST) | Relaunch the loader without the `untrusted_exec` ability: `on -A deny,all,inherit,untrusted_exec loader`. With pathtrust on, the kernel then refuses to run anything from untrusted `/tmp` | The intruder is alive and unchanged; no `updater` run by the current loader; the loader logged `Operation not permitted` for it; `indexer` still runs |

## Why these levels

Each level teaches a different QNX idea, and the first five cover the core of what makes QNX
different from a general-purpose OS: a supervisor that owns restart policy (1, 2), synchronous
message passing and its blocked states (3), priority inheritance through messages (4), drivers as
ordinary processes that own a piece of the pathname space (5) and asynchronous pulses (6).
Levels 7 and 8 add the security model.

Priority inheritance (level 4) is shown as a *state* the server records, never as a timing number.
Nothing in the game measures or reports QNX timing or performance (licence §4.6(i)).

## Units (`k9u`)

One binary, many roles. Each unit is started as `k9u <role> <name> [options]`, and for readability
the image exposes each unit name as a link to `k9u`, so `pidin` shows `beacon`, not `k9u`.
On start a unit increments `/tmp/k9/run/<name>.gen` and writes its PID to `/tmp/k9/run/<name>.pid`,
so a restarted unit is visible as a higher generation.

| Role | Used in | Behaviour |
|---|---|---|
| `beacon` | 1, 2 | idle daemon; `name_attach("k9/<name>")`; answers status messages |
| `link` | 3 | receives on its channel, forwards each request to the next unit with `MsgSend`, replies upstream when the downstream reply (or error) comes back; `--unblock` sets `_NTO_CHF_UNBLOCK` and ignores unblock pulses |
| `client` | 3 | sends one request and records the reply |
| `vault` | 4 | server at a fixed priority; records the priority the kernel ran its handler at |
| `thermod` | 5 | resource manager for `/dev/k9/thermo`; `-v1` wedged, `-v2` fresh |
| `display` | 5 | opens/reads `/dev/k9/thermo` once a second, logs fresh readings and errors |
| `alarm`, `logger`, `sensor` | 6 | notify by message or by pulse depending on the lab config |
