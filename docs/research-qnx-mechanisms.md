# QNX SDP 8.0 mechanisms: verified reference (slm, secpol, pathtrust, pidin, /tmp, name_attach)

Every fact below comes from the official QNX 8.0 docs (pages say "Page updated: November 05, 2026"
unless noted). "NOT FOUND" means the docs I read do not say it; don't treat those as facts.
Short URL prefixes used below:

- `U/` = `https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/`
- `S/` = `https://www.qnx.com/developers/docs/8.0/com.qnx.doc.security.system/topic/manual/`
- `L/` = `https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/`

---

## 1. slm (System Launch and Monitor)

Sources: `U/s/slm.html`, `U/s/slmctl.html`

### 1.1 slm command line

```
slm [-avV] [-b seconds] [-D debug_mode] [-n subsystem_path]
    [-p priority] [-P search_path] [-r recovery_mode]
    [-R frequency/sec|min|hour] [-s comp_name] [-t polling_interval]
    [-T total_wait] [-x comp_name] config_file
```

| Opt | Meaning | Default |
|---|---|---|
| `-a` | Adopt already-running processes. Works only if the component's `<SLM:args>` match the running process's args **exactly and in the same order** | off |
| `-b s` | Back-off before restarting an abnormally terminated component. It grows linearly: `-b 2` gives waits of 2 s, 4 s, 6 s... It resets after a successful start. Per-component override: `<SLM:repair backoff=..>` | 0 s |
| `-D mode` | When to use the `<SLM:debug>` arg list instead of `<SLM:args>`: `cmd` (only via `slmctl start -d`), `startup`, `always` | `cmd` |
| `-n path` | Control/query access point | `/dev/slm` |
| `-p prio` | Priority of the SLM server thread | 30 |
| `-P path` | Search path for executables when `<SLM:command>` isn't a full path | `$PATH` |
| `-r mode` | Global recovery mode on abnormal termination: `none`, `stop`, `restart` | `restart` |
| `-R n/unit` | Max recovery attempts per period. Units: `sec`, `min`, `hour`, e.g. `1/min` | `2/min` |
| `-s comp` | Component/module to launch at start. Pseudo-modules: `all`, `none` | `all` |
| `-t ms` | Polling interval for `waitfor` | 100 |
| `-T ms` | Total wait time | 50000 |
| `-v` | Verbosity to **slog2** (read with `slog2info`). Cumulative, up to 7 levels | warnings |
| `-V` | Log to the **console**. Cumulative | errors |
| `-x comp` | Component/module to terminate when slm terminates (`all`/`none`) | `all` |

- There is **no `-c` option**: the config file is a positional argument.
- "When you start SLM, you must make sure that slogger2 is running and specify a configuration file."
- Foreground vs. background or daemonizing: **NOT FOUND** on the page. Untested guess: start it with `&` in
  the startup script, like other long-lived servers.
- Config files can include other XML via external entities (`<!DOCTYPE SLM_system [<!ENTITY x SYSTEM 'f.xml'>]>` then `&x;`).
- SLM builds a DAG from the dependencies and raises an error on circular dependencies.

### 1.2 XML configuration: exact elements

Root is `<SLM:system>`. All elements are prefixed `SLM:`. Only `<SLM:command>` is mandatory in a component.

```xml
<SLM:component name="component_name">
    <SLM:ability> ability </SLM:ability>                 <!-- same syntax as on -A; repeatable -->
    <SLM:args> args </SLM:args>
    <SLM:cd> directory </SLM:cd>
    <SLM:command [launch="opt[ opt]..."]> executable_path </SLM:command>
    <SLM:debug> command_args </SLM:debug>
    <SLM:depend [state="session|stateless"]> component_name </SLM:depend>   <!-- one per dep -->
    <SLM:envvar [clear="none|login|all"]> VAR=value ... </SLM:envvar>
    <SLM:groups> gid_1[,gid_2]... </SLM:groups>
    <SLM:priority> priority_algorithm </SLM:priority>    <!-- e.g. 10r ; f=FIFO r=RR o=OTHER -->
    <SLM:repair [backoff=seconds]> default|none|stop|restart </SLM:repair>
    <SLM:rlimit> res:soft:hard[,res:soft:hard...] </SLM:rlimit>
    <SLM:runmask> mask </SLM:runmask>                     <!-- strtol() formats; e.g. 5 = CPUs 0,2 -->
    <SLM:stderr [iomode="w[+]|a[+]"]> file </SLM:stderr> <!-- default w+ -->
    <SLM:stdin [iomode="r[+]"]> file </SLM:stdin>
    <SLM:stdout [iomode="w|a"]> file </SLM:stdout>
    <SLM:stop [stop="none|signal"] [child="false|true"] [timeout="ms"]> signal </SLM:stop>
    <SLM:tty> file </SLM:tty>
    <SLM:type> security_type_name </SLM:type>            <!-- SECURITY POLICY type, not a "one-shot" type -->
    <SLM:user> uid | :gid | uid:gid </SLM:user>          <!-- names looked up in /etc/passwd, /etc/group -->
    <SLM:waitfor [wait="none|delay|pathname|exits|blocks"]
                 [polltime="poll_ms:timeout_ms"]> data </SLM:waitfor>
</SLM:component>

<SLM:module name="net-setup">
    <SLM:member>io-sock</SLM:member>      <!-- wildcards allowed: <SLM:member>devb-*</SLM:member> -->
</SLM:module>                             <!-- modules cannot contain depend elements -->
```

**Elements you asked about that DO NOT EXIST in 8.0:** `SLM:restart`, `respawn`, `SLM:sessionleader`,
`SLM:euid`, and a one-shot/transient `type`. Equivalents:

| Wanted | Use in 8.0 |
|---|---|
| restart/respawn policy | `<SLM:repair>` + `-r` / `-R` / `-b` / `backoff=` |
| session leader | `<SLM:command launch="session">` **plus** a `<SLM:tty>` child (both are required) |
| euid | `<SLM:user>uid:gid</SLM:user>` |
| one-shot | `<SLM:waitfor wait="exits">0</SLM:waitfor>` (exiting with the expected code counts as normal termination) |
| security type | `<SLM:type>foo_t</SLM:type>` |

**`launch=` options on `<SLM:command>`** (space-separated):
- `builtin`: run an SLM built-in instead of a binary: `chmod path mode`, `no_op`, `link existing new`,
  `mkdir path mode`, `pathmgr_symlink path symlink`, `pathmgr_unlink path`, `remove file`,
  `symlink path symlink`, `system command`, `unlink path`. Args go in `<SLM:args>`. Separate
  multiple arg sets with `;`, e.g. `<SLM:args>path1 symlink1; path2 symlink2</SLM:args>`.
- `critical`: spawn with POSIX_SPAWN_CRITICAL (if the process dies, the system crashes).
- `pathname`: pass the full path in argv[0] (needed by e.g. sshd).
- `session`: session leader (needs `<SLM:tty>`).

**`<SLM:waitfor wait=...>`** (how SLM decides a component is "up" before starting its dependents):

| wait | data | Note |
|---|---|---|
| `none` (default) | none | dependents start immediately |
| `delay` | ms | |
| `pathname` | path | polls for the path to appear |
| `exits` | expected exit code (default 0) | **a different exit code makes SLM restart the process** |
| `blocks` | thread ID | waits until that thread is RECEIVE-blocked |

`polltime="100:20000"` = poll every 100 ms, time out after 20 s. It applies to `pathname` and `exits`.

**`<SLM:stop>`**: defaults are `stop="signal"`, signal SIGTERM (accepts `15`, `TERM`, `SIGTERM`, case-insensitive),
`child="false"`, and `timeout="0"` (no timeout). After `timeout` ms SIGKILL is sent. `child="true"` uses
application groups to kill all of the process's children first.

**`<SLM:envvar clear=>`**: `none` (default, inherit SLM's env), `login` (keep only listed vars plus BAUD,
DISPLAY, HZ, PHOTON, SYSNAME, TERM, TZ, HOME, LOGNAME, PATH, SHELL, USERNAME), `all`.

### 1.3 Failure handling (what happens when a component dies)

- **Normal termination** happens only when (a) SLM stopped it (`slmctl stop comp`, or a dependency required it), or
  (b) the component has `waitfor wait="exits"` and exited with the expected code.
  **"All other process terminations are considered abnormal and cause SLM to restart the component's
  process."** So by default a component **is restarted**, even if it exits on its own with status 0 and has no `waitfor exits`.
- Rate limit: "If a process has died too frequently in a certain time period, SLM stops trying to restart
  the process even though the termination is abnormal." The period is set by `-R` (default `2/min`).
  The resulting state is **NOT FOUND**. `slmctl dead` lists DEAD components.
- Per-component action: `<SLM:repair>`:
  - `default`: use `-r` (default `restart`)
  - `none`: no recovery
  - `stop`: "stops any other components that depend on the component that failed"
  - `restart`: restart the failed component
  - `backoff=N`: wait N s, adding N s per failed retry
- Dependents (`<SLM:depend state=...>`, declared **on the dependent**, naming the prerequisite):
  - `session`: if the prerequisite must be stopped or restarted, **SLM first stops the dependent**.
  - `stateless`: the dependent is unaffected when the prerequisite stops or restarts.
  - Which of the two is the default: **NOT FOUND**.
  - The description says: "when a process fails, SLM determines any dependent processes to terminate and restart,
    when SLM starts the process again."
- A component won't start "until all the prerequisites are running and any waitfors are complete".

### 1.4 slmctl

```
slmctl [-n subsystem_path] "command [component]"...
```
Each command is one **quoted** string, and you can pass several. Examples from the docs:
```
slmctl "start console"
slmctl "start -d io-sock"
slmctl "stop ssh" "start network-init"
slmctl "active -p 1234"
```

| Control | Options | |
|---|---|---|
| `start [-dv]` | `-d` debug arg list | starts unstarted dependencies first and waits for them |
| `stop [-sv]` | `-s` ignore stateless deps | |
| `restart [-dsv]` | | sequence: stop dependents → stop comp → start comp → start dependents that can be started |

| Query | |
|---|---|
| `listall [-v]` | all components and their states |
| `active [-v] [-p pid]` / `inactive [-v]` | |
| `dead`, `initialized`, `starting`, `stopping`, `waiting` `[-v]` | components in that state |
| `needs [-v comp]` | what comp depends on |
| `usedby [-v comp]` | what depends on comp |

- Built-in pseudo-module `all` works, e.g. `write(slm, "start -v all", 12)`.
- slmctl talks to **`/dev/slm`** (or the `-n` path). You can also `open("/dev/slm", O_RDWR)`, `write()` a
  command string, and `read()` the reply.
- Query output: one component per line, `command  ACTIVE|INACTIVE  state [pid]`, where state is one of
  DEAD, INITIALIZED, STARTING, STOPPING, WAITING.
- Control commands print nothing to slmctl. Their output goes to stdout or the system logger at slm's `-v` level.
- **Loading a new config file at runtime: NOT FOUND** (no slmctl command for it).

### 1.5 Logging

- `-v` writes to slog2 (read with `slog2info`). `-V` writes to the console. slogger2 must be running.
- slog2 **buffer-set name** and the exact restart/death messages: **NOT FOUND**.

### 1.6 Doc example (network bring-up)

```xml
<SLM:system>
  <SLM:component name="io-sock">
    <SLM:command>/sbin/io-sock</SLM:command>
    <SLM:args>-m phy -m pci -m em</SLM:args>
    <SLM:waitfor wait="pathname">/dev/socket</SLM:waitfor>
  </SLM:component>
  <SLM:component name="if_up">
    <SLM:depend>io-sock</SLM:depend>
    <SLM:command>/sbin/if_up</SLM:command>
    <SLM:args>-p em0</SLM:args>
    <SLM:waitfor wait="exits"></SLM:waitfor>
  </SLM:component>
  <SLM:module name="net-setup"><SLM:member>io-sock</SLM:member><SLM:member>if_up</SLM:member></SLM:module>
</SLM:system>
```
The shell example is `<SLM:command launch="session">/bin/ksh</SLM:command><SLM:args>-l</SLM:args><SLM:tty>/dev/ser1</SLM:tty>`.

### 1.7 slm: 7.1 → 8.0 differences (diff of the 7.1 and 8.0 slm pages)

- Added in 8.0: the `-b` back-off option, the `<SLM:repair backoff=...>` attribute, the `<SLM:rlimit>` element, and `launch="critical"`.
- Removed in 8.0: `<SLM:partition>` (adaptive partitioning).
- Examples moved from io-pkt to io-sock. slmctl is unchanged in substance.
  (7.1: `https://www.qnx.com/developers/docs/7.1/com.qnx.doc.neutrino.utilities/topic/s/slm.html`)

---

## 2. Security policies (secpol)

Sources: `S/security_policies.html`, `S/using_security_policies.html`, `S/secpol_language.html`,
`S/using_security_policy_types.html`, `S/abilities.html`, `S/abilities_reference.html`,
`S/mkqnximage_secpol.html`, `S/tuning.html`, `S/debugging.html`, `U/s/secpolcompile.html`,
`U/s/secpolpush.html`, `U/s/secpol.html`, `U/s/secpollaunch.html`, `U/o/on.html`

### 2.1 What must be on the target

- Put the compiled policy in the IFS at **`/proc/boot/secpol.bin`**. This is the default path, and the secpolpush and secpol pages say it "must be located" there
  because other components reference it after the push.
- **No procnto option is needed to enable policies.** Running **`secpolpush`** "triggers policy enforcement". "It
  should be one of the first things that you do when you startup your system. ... Start up resource managers after
  you push the policy."
- "There is no default security policy." Without a policy, all type IDs are 0 and any process with `pathspace`
  can attach anywhere.
- "After you add security types to your system, a security policy is required to boot it." (`S/boot_system.html`)
  The page with the typed startup script adds: "You can't use it until the system has a security policy
  (if you try to boot you get errors)" (`S/using_security_policies.html`). The exact errno of `on -T` without a policy is NOT FOUND.
- Processes started from the startup script without a type "appear to have a type ID of 0 and are affected by
  some parts of a policy, [but] only have the set of abilities that QNX OS assigns by default."
  Transient commands (mount, waitfor) can run untyped. Anything long-lived should have a type.
- Optional procnto `-bl` (the default): calls to `procmgr_ability()` on locked abilities don't fail. With `-b~l` they fail with EPERM
  (`U/p/procnto.html`, `L/p/procmgr_ability.html`).
- Policy-enabled startup script from the docs:
```
[+script] startup-script = {
    secpolpush
    on -T slogger2_t slogger2 -U 20:20
    on -u 21:21 -T pipe_t pipe
    on -u 22:21 -T random_t random
    ...
    on -d -t /dev/con1 -T console_t ksh -l      # insecure console; dev only
}
```

### 2.2 Tools

| Tool | Runs on | Syntax / notes |
|---|---|---|
| `secpolcompile` | **Host only (Linux, Windows)**, license-checked | `secpolcompile [-em] [-p policy_id] [-o out.bin] file [file...]`. With no `-o` it only validates. Multiple inputs are concatenated. **`-m` = mutable**: "can be pushed to the microkernel multiple times". Without `-m` the policy is **immutable and, once pushed, cannot be changed**. `-p 0` loads a policy "without it appearing that one is loaded". `-e` writes a secpolgenerate event file. Exit codes 129-133 are license errors |
| `secpolpush` | target | `secpolpush [-r range_file] [compiled_policy]` (default `/proc/boot/secpol.bin`). Needs ability **`mac_policy`** |
| `secpol` | target | `secpol [-cdnqQv] [-i policy] [-t type] [-a ability] [-f filter]`. `-v` validate, `-Q` query the loaded policy ID (MSB set = immutable), `-t` type↔id. Filters for `-f` (3-letter prefixes are enough): `ability`, `all`, `capability`, `channel`, `connect`, `default`, `dynamic`, `noinherit`, `nonroot`, `reference`, `root`, `settype`, `unlock`. Example: `secpol -f capability -t user_1_t` |
| `secpolgenerate` | target | Learns the policy at runtime: `secpolgenerate -u -t 100` + `procmgr_symlink /proc/boot/libsecpol-gen.so.1 /proc/boot/libsecpol.so.1` + `secpolpush`. Outputs go to `/dev/secpolgenerate/{policy,errors,unused}`. Copy the policy with `ssh ... cat` or sftp, **not scp** (no meaningful file size) |
| `secpollaunch` | target | Setuid-root helper that launches a configured command with a different type. Config is `/proc/boot/secpollaunch-<caller_type>.cfg` |
| `on -T type` | target | Run a command as a type. `on -A ability-spec` for raw abilities |

**Re-pushing at runtime:** only possible if the policy was compiled with `-m`, and the pusher needs `mac_policy`.
**Whether already-running processes pick up changed abilities after a re-push: NOT FOUND.**
Docs: "You always want to use immutable policies for systems that are intended to be secure."

### 2.3 Policy language

Statements end with `;`. Comments start with `#`. Type names follow C-identifier rules. Undeclared types are a
compile error. Type IDs are numbered from 0 in declaration order.

```
type screen_t;                                   # declare a type
attribute secure;  type secure1_t, secure;       # group types (attributes have no type ID)
allow server self:ability {                      # grant procmgr abilities
    nonroot                                      # also grant when euid != 0 (default: root only!)
    mem_phys:0x1200000-0x24000000                # ranges: a-b, a, a- ; comma lists; dec/oct/hex
    setuid:4-6,23,96-
    settypeid:server1,server2                    # type-named range
    channel_connect:server3
    able_create
    gain_priv:pathspace                          # required if switching type gains privileges
};
allow server self:ability { unlock mem_phys:... };   # process may change this ability itself
allow mm_client mm_server:channel connect;       # connect to channels of type mm_server
allow_attach random_t /dev/random;               # may attach a path (resmgr_attach/name_attach)
allow_attach devb_t mount:/;                     # file-type prefix (_FTYPE_MOUNT); "mount+:" = both
allow_attach io_sock_t /dev/socket/* socket_t;   # set the channel's type; '*' wildcard, '...' subtree
allow_link type1_t /usr/lib/ldqnx-64.so.2;       # may create a procmgr symlink at the path
default_spawn_type type1_t type2_t;              # children of type1_t become type2_t unless set explicitly
derive_type type1 name type2;                    # secpol_transition_type(NULL,"name",0): type1 -> type2
allow default_rules self:ability spawn;          # default privileges for every type that has an allow rule
mount_point 1000:1001 rw-rw-r-- { /dev/random /dev/urandom };   # owner/perm/ACL on attach
range gpu_mem;                                   # named range, resolved at push (secpolpush -r)
ability network/bind/privport;                   # declare a custom ability
class file { read write delete execute };        # custom class (checked via libsecpol)
allow { t1 t2 } { t3 t4 }:channel connect;       # set expansion
```

- **Gotcha: rights are root-only by default.** Without `nonroot`, a non-root process of the type does not get the abilities.
- `self` means the object type equals the subject's type.
- Channels: "a process of any type is only allowed to connect to channels in other processes if the channel has
  the type default." A channel's type defaults to its creator's type, so **most connections need an explicit
  `allow X Y:channel connect;`** (or the `channel_connect:Y` ability).
- After a policy is installed, "it is not possible to attach any path that is not explicitly allowed, including
  procmgr symbolic links."
- `noinherit` and `default_priv` / `-ability` show up in the secpol utility's sample policy
  (`allow root_t self:ability { default_priv -mem_phys };`) but are not described on the language page.
- Minimal worked example from the docs:
```
type random_t;
type sshd_t;
allow_attach random_t /dev/random;
allow sshd_t random_t : channel connect;
```
  then on the host `secpolcompile -o secpol.bin policy.txt`, put the file in the IFS as `/proc/boot/secpol.bin`,
  run `secpolpush` in the startup script, then `on -T random_t -u 22:22 random`.

### 2.4 How a process gets a type

- `on -T type cmd`. This needs `settypeid` covering that type in the launcher (startup-script processes are root
  and untyped, which works in the doc examples).
- `<SLM:type>` in slm.
- `secpol_posix_spawnattr_settypeid()` + `posix_spawn()`, or `secpol_transition_type()` for itself. Both are
  governed by `settypeid` subranges.
- Inheritance: children inherit the parent's type unless changed, or unless `default_spawn_type` applies.
- `derive_type` lets code use a fixed name. Processes that call `secpol_transition_type(NULL,NULL,0)` show up as
  `<type>__run` in `pidin -f a_n`.
- `secpollaunch` with a per-type config:
```
[global]
    keep_env = TERM HOME
[ping]
    cmd = /system/other_bin/ping -c 1 %1
    type = ping_t
```
  Other keys: `dir`, `creds = uid:gid[:g1,..]|keep`, `set_env`, `umask` (022), `options = noaslr|preswitch|debug`,
  `launch_if = [!] path P | cmd|qcmd C`.
  Requirements: the system uses policies, the caller is non-root and can't switch to root, and the secpollaunch binary is setuid root.

### 2.5 Errors when something is denied

| Situation | errno | Source |
|---|---|---|
| Missing a procmgr ability (general) | `EPERM` | `L/p/procmgr_ability.html`, function pages |
| ChannelCreate() public channel without `public_channel` | `EPERM` | `L/c/channelcreate.html` |
| name_attach() without permission | `EPERM` | `L/n/name_attach.html` |
| resmgr_attach(): "Security policies are in use and there is no rule to permit the use of that path" | **`EACCES`** | `L/r/resmgr_attach.html` |
| posix_spawn() lacking `settypeid` or a subrange for the type ID | `EPERM` | `L/p/posix_spawn.html` |
| posix_spawn() with a type that doesn't exist or is not the source type in any allow / allow_attach / allow_link rule | **`ESECTYPEINVAL`** | `L/p/posix_spawn.html` |
| exec*() / spawn without `spawn` | `EPERM` | `L/e/execve.html` |
| procmgr symlink (`ln -sP`) not allowed by policy | shell shows "Permission denied" (EACCES) | `S/mkqnximage_secpol.html` |

Debugging: `/dev/secpolgenerate/errors` lists the missing rules, e.g. `allow random_t self:ability { io };`.
`secpolgenerate -v` writes the errors to stderr, and `-l` logs check errors to slog2.

### 2.6 Static procmgr abilities (8.0 Abilities Reference)

"Priv?" = privileged by default (root only). "No" = in the default non-root set.

| Ability | Priv? | Controls |
|---|---|---|
| able_create | Y | create custom ability IDs |
| able_priv | Y | enable / add subranges / inherit a denied privileged ability |
| channel_connect | Y | connect to channels of other processes with type ID ≠ 0 (subrange = type IDs) |
| child_newapp | Y | POSIX_SPAWN_NEWAPP |
| chroot | Y | chroot() |
| clockset | Y | set clock |
| confset | Y | set confstr (_CS_*) |
| connection | Y | pulse to a channel of a process with a different UID |
| cpumode | Y | CPU power mode |
| default_timer_tolerance | Y | |
| event | Y | procmgr_event_trigger() |
| **fork** | N | fork() |
| getid | Y | getpgid/getsid outside the session |
| high_resolution_timer | Y | |
| hyp | Y | hypervisor |
| interrupt | Y | InterruptAttachEvent/Thread |
| io | Y | ThreadCtl I/O privileges |
| **mac_policy** | Y | **change the enforced security policy (secpolpush)** |
| **map_fixed** | N | mmap MAP_FIXED |
| mem_add, mem_lock, mem_peer, mem_phys, mem_special | Y | memory ops |
| mountifs | Y | mount secondary IFS |
| msg_queue | Y | kernel message queues |
| **pathspace** | Y | procmgr symlinks, resmgr_attach() path registration |
| path_trust | Y | mark a filesystem trusted |
| **pgrp** | N | setpgrp |
| power | Y | |
| **priority** | Y | priority above the unprivileged max (default max unprivileged = 63; procnto `-P`, default 64) |
| privreg | Y | privileged registers |
| **prot_exec** | N | mmap an fd PROT_EXEC without PROT_WRITE |
| **prot_write_and_exec** | N | other PROT_EXEC mappings, mprotect |
| **public_channel** | N | ChannelCreate without _NTO_CHF_PRIVATE (**needed for name_attach and dispatch_create**) |
| rconstraint | N | not used |
| reboot | Y | sysmgr_reboot (also needed for POSIX_SPAWN_CRITICAL) |
| rlimit, rlimit_peer | Y | |
| rsrcdbmgr | Y | |
| runstate | Y | CPU offlining |
| runstate_burst | Y | no longer supported |
| sandbox | Y | not used |
| schedule | Y | get/set sched params of a process with a different UID |
| server_monitor | Y | |
| session | Y | procmgr_session |
| setgid, setuid | Y | subranges = IDs |
| settypeid | Y | specify a type on spawn / transition (subrange = type IDs) |
| **sigev_thread** | N | SIGEV_THREAD |
| **signal** | Y | signal a process with a **different** real/effective UID; hold/continue its threads |
| **spawn** | N | exec*/spawn*/posix_spawn |
| spawn_setgid, spawn_setuid | Y | |
| srandom | Y | |
| swap | Y | |
| trace | Y | kernel tracing |
| umask | Y | umask of a process with a different euid |
| **untrusted_exec** | N | execute from an untrusted filesystem (pathtrust) |
| wait | Y | wait for a child with a different UID |
| xprocess_able | Y | change another process's abilities |
| xprocess_debug | Y | write /proc/pid/as or ctl of another UID |
| xprocess_mem_read | Y | read /proc/pid/as (full pidin, core files) |
| xprocess_query | Y | read /proc/pid/* of another UID, thread names, etc. |

Custom abilities include `iofunc/chown|dup|exec|read`, `network/privport|rawsocket|reuseport|ipsec|admin|jailroot`,
`fsevmgr/qnxext`, `smmu/attach|target`, and `vfs/*`. Constants are `PROCMGR_AID_<UPPERCASE>` in `<sys/procmgr.h>`.
`on -A` syntax: `on -A root,deny,fork -A nonroot,allow,confset:2 cmd`.

### 2.7 secpol: 7.1 → 8.0 differences (8.0 Migration Guide, `https://www.qnx.com/developers/docs/8.0/com.qnx.doc.qnxsdp.migration/topic/security.html`)

- The `interruptevent` ability (PROCMGR_AID_INTERRUPTEVENT) is **discontinued**. Use `interrupt`.
- The **sandbox** feature and ability are discontinued (the ability is still listed as "Not used").
- New `secpol_resmgr_attach()` lets the policy (`mount_point` rules) set owner, mode, and ACLs on resmgr nodes.
- `runstate_burst` is listed as no longer supported.
- secpolcompile, secpolpush, and secpol syntax: no other differences found.

---

## 3. Pathtrust

Sources: `S/pathtrust.html`, `S/mkqnximage_pathtrust.html`, `U/p/procnto.html`, `L/m/mmap.html`, `L/e/execve.html`

- **Enable:** start procnto with **`-qt`** (`-q` string: `t` = pathtrust, `s` = ignore setuid/setgid bits everywhere).
  Check with `cat /proc/config`, which shows `pathtrust:0|1`.
- **Trusted by default:** only the primary IFS ("The primary IFS is implicitly trusted"). Other filesystems become
  trusted with `mount -o trusted ...`, which needs the `path_trust` ability in the mounting process (and in the devb-*
  that provides the filesystem). Example: `mount -t qnx6 -o ro,trusted /qtd /fs`. Show trusted mounts with `mount -f` or `df -g`.
- Whether **/dev/shmem** is trusted under `-qt` is **NOT FOUND** (not stated). By the "only the IFS" rule it is presumably untrusted.
- **What's blocked:** loading and executing native binaries, and loading libraries (including dlopen), from untrusted
  filesystems, **for processes that lack `untrusted_exec`**. `untrusted_exec` is **non-privileged, so it is in the default
  set**. You must deny it to see blocking: `on -A deny,all,inherit,untrusted_exec ksh`.
- **Error:** `EPERM` ("an underlying call to mmap() failed because it attempted to set PROT_EXEC for a region of
  memory covered by an untrusted memory-mapped file"). Shell output from the docs:
  `ksh: /data/echo: Operation not permitted`.
- Side effect: setuid/setgid bits on untrusted files are ignored (an implicit `nosuid`).
- Management utility: none dedicated. Use procnto `-qt`, `mount -o trusted`, `mount -f`, `df -g`, and abilities. For a demo: `mkqnximage --pathtrust=yes [--qtd=yes]`.
- Related procnto `-mX`: mmap/mprotect PROT_EXEC on a file without execute permission fails with `EACCES`.
- 7.1: procnto `-q t` and the `pathtrust` field in `/proc/config` exist identically in 7.1.

---

## 4. pidin (thread states / blocked-on / args)

Source: `U/p/pidin.html`

- Default format is `-F "%a %b %28n %p %J %B"`: pid, tid, name, prio, STATE, Blocked.
- `pidin threads` = `-F "%a %b %28n %h %J %B"` (adds the thread name).
- `pidin arg` (shorthand `arguments`) = `-F "%a %A"`. Unique prefixes are enough.
- `-p pid|name` shows one process. `-P pid` shows a process family. `-l` loops (`-d` tenths of a second).
- **`%B` Blocked column:**

| STATE | Blocked value |
|---|---|
| `RECEIVE` | **channel ID (chid)** in this process that the thread waits on |
| `REPLY` | **server process ID** |
| `SEND` | **server process ID** |
| `STOPPED` | process ID |
| `MUTEX` | mutex address, or `pid-tid #times` |
| `CONDVAR` / `SEM` | address |
| `JOIN` / `WAITTHREAD` | blocking thread ID |
| `NANOSLEEP`, `INTR`, `SIGSUSPEND`, `SIGWAITINFO`, `READY`, `RUNNING`, `DEAD`, `MQ_*`, `RWLOCK_*`, `WAITCTX` | thread ID |
| `WAITPAGE` | virtual address |

  With **`-v`**, REPLY/SEND/STOPPED also show the **client's coid, coid type (`s` for side channel), the server
  channel it's connected to, and the scoid**.
- Other useful formats:
  - `%I` pid-tid
  - `%J` state
  - `%_` **security type**: `pidin -f a_n` checks that every process has a type
  - `%k` abilities (`pidin abilities`)
  - `%[` channels with flags, queue lengths, and security type (`pidin channels`)
  - `%!` critical
  - `%h` thread name
  - `%T` thread count
- `pidin` shows zombies as `(Zombie)`. Full detail needs `xprocess_query` + `xprocess_mem_read`.
- Doc sample line: `16387   1 proc/boot/slogger2   10r RECEIVE     1`

---

## 5. /tmp and name_attach

- **/tmp:** there is no procnto option for /tmp. Buildfiles use a procmgr symlink to /dev/shmem:
  - Startup script: `procmgr_symlink /dev/shmem/ /tmp` (`https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.building/topic/config/temp_dir.html`)
  - Buildfile link entry: `[type=link] /tmp=/dev/shmem` (`.../com.qnx.doc.neutrino.building/topic/buildfiles/buildfile_structure.html`)
  - At runtime: `ln -sP /dev/shmem /tmp` (`https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.user_guide/topic/fsystems_RAM.html`)
- **/dev/shmem gotchas:** no directories (`mkdir` unsupported), no links, no file locking, no `.`/`..`. Files are
  S_IFNAM, so some utilities misbehave (gzip needs `-f`). "There's nothing to stop a file from consuming all free RAM".
  Overwriting a running executable likely crashes it (no EBUSY protection).
  Under a security policy, creating a procmgr symlink needs `pathspace` + `allow_link`.
- **name_attach():** yes, the name appears under **`/dev/name/local/<path>`** (`L/n/name_attach.html`).
  - The path must not start with `/` or contain `..` (EINVAL).
  - If the name exists, the call fails with EEXIST.
  - It needs `public_channel`. If the path is protected by a policy, it also needs `pathspace` and an
    `allow_attach <type> /dev/name/local/<name>;` rule (the docs' own example for secpolgenerate is
    `allow_attach secpolgenerate_t /dev/name/local/_tracelog;`, in `S/tuning.html`).
  - Errors: EPERM for a missing permission.
  - name_attach(NULL dpp) creates the channel with _NTO_CHF_COID_DISCONNECT | _NTO_CHF_UNBLOCK | _NTO_CHF_DISCONNECT
    set, so the server must handle those pulses.

---

## 6. Quick "NOT FOUND" list (don't assume these)

- slm daemonize/foreground behavior; runtime config reload; the slog2 buffer-set name and log text; the default `depend state`;
  the state after the restart limit is hit.
- `SLM:restart`, `respawn`, `SLM:sessionleader`, `SLM:euid`, one-shot/transient type: these don't exist.
- Whether running processes re-evaluate abilities after a mutable policy is re-pushed.
- Whether /dev/shmem is trusted under pathtrust.
