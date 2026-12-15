# README dry run: the README's exact Run, Live view and Critter Garden commands.
# Run on a fresh `git clone --no-local` of commit f7238f7 (2026-12-15), image built with `make` (QNX SDP 8.0 qcc), booted in QEMU x86_64.
# Made by: a script that starts each QEMU command line from README.md, types the commands shown, and fetches the viewer page and /state

=== README Run: qemu-system-x86_64 -cpu max -m 1024 -smp 2 -nographic -no-reboot -kernel build/kill9.ifs
cSeaBIOS (version rel-1.17.0-0-gb52ca86e094d-prebuilt.qemu.org)


iPXE (http://ipxe.org) 00:03.0 CA00 PCI2.10 PnP PMM+3EFD1D60+3EF31D60 CA00
Press Ctrl-B to configure iPXE (PCI 00:03.0)...
                                                                               


Booting from ROM..
non UEFI or UEFI+CSM boot
ACPI table not found (0x4746434d)
System behaves poorly without PCID support.
overriding mask for controller 2, vector_base 0
CPU 0 lapic timer does not support TSC-deadline
syspage::hypinfo::flags=0x100000000000000
CPU 1 lapic timer does not support TSC-deadline
Nobody Has To Die -- booting QNX
io-blk: Overriding cache= with minimum value 524288
Path=0 - 
 target=0 lun=0     Direct-Access(0) - ram  Rev: 

   _    _ _ _         ___  
  | | _(_) | |       / _ \ 
  | |/ / | | |  ___ | (_) |
  |   <| | | | |___| \__, |
  |_|\_\_|_|_|        /_/ 

  Nobody Has To Die. Every piece on the board is a real QNX process.
  You win by understanding the system, not by killing it harder.

  k9 levels    list the levels
  k9 start 1   begin
  k9 help      all commands

k9:/tmp# export K9_COLOR=0
k9:/tmp# k9 levels

  Nobody Has To Die  levels
--------------------------------------------------------------------------
  [ ] 1  The Undying        slm supervision and respawn
  [ ] 2  Domino             slm dependencies: who restarts with whom
  [ ] 3  Gridlock           Send/Receive/Reply and _NTO_CHF_UNBLOCK
  [ ] 4  Borrowed Crown     priority inheritance through messages
  [ ] 5  Two Owners         resource managers own the pathname space
  [ ] 6  Fire and Forget    pulses: notify without waiting
  [ ] 7  No Ability         procmgr abilities: least privilege
  [ ] 8  Untrusted          pathtrust: only trusted filesystems may execute
--------------------------------------------------------------------------
  Start one with: k9 start <n>

k9:/tmp# k9 start 1
  setting up level 1...

  LEVEL 1: The Undying
--------------------------------------------------------------------------
  A unit called 'beacon' is running on this machine. Your job: make it stop. For good.

  Start the obvious way. Find its pid (k9 map, or pidin) and kill -9 it.
  Then look again.

  Goal: no beacon process, and it stays gone.

  Rules
  - The supervisor (slm) is vital. If it dies, you lose.
  - The lab copy of the supervisor's config is in /tmp/k9/lab/slm.xml (read it).
--------------------------------------------------------------------------
  k9 map  (what is running)   k9 hint  (stuck?)   k9 check  (did I win?)

k9:/tmp# k9 map

  kill -9  |  LEVEL 1  The Undying   [slm supervision and respawn]
  GOAL: Make beacon stop for good, without killing its supervisor.   [ NOT YET ]
--------------------------------------------------------------------------
  +- slm ----------+    +- beacon -------+
  | RECEIVE        |    | RECEIVE        |
  | pid 45066      |    | pid 49163      |
  | pri 30         |    | gen 1  pri 10  |
  +----------------+    +----------------+
  slm supervises: beacon
--------------------------------------------------------------------------
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details

k9:/tmp# kill -9 $(cat /tmp/k9/run/beacon.pid)
k9:/tmp# k9 map

  kill -9  |  LEVEL 1  The Undying   [slm supervision and respawn]
  GOAL: Make beacon stop for good, without killing its supervisor.   [ NOT YET ]
--------------------------------------------------------------------------
  +- slm ----------+    +- beacon -------+
  | RECEIVE        |    | RECEIVE        |
  | pid 45066      |    | pid 73737      |
  | pri 30         |    | gen 2  pri 10  |
  +----------------+    +----------------+
  slm supervises: beacon
--------------------------------------------------------------------------
  Boxes: kernel state of thread 1, live from /proc.  ===> waiting on.  k9 map --table: details

k9:/tmp# 
=== README Live view: qemu-system-x86_64 -cpu max -m 1024 -smp 2 -nographic -no-reboot -kernel build/kill9.ifs -serial mon:stdio -serial tcp:127.0.0.1:5590,server=on,wait=off + python3 tools/k9view/k9view.py
/state: {"level": 3, "title": "Gridlock", "result": "NOT YET"} ['ui:REPLY', 'router:REPLY', 'planner:REPLY', 'relay:REPLY', 'driver:NANOSLEEP'] | page /: 200 http://127.0.0.1:5591/
=== README Critter Garden: qemu-system-x86_64 -cpu max -m 1024 -smp 2 -nographic -no-reboot -kernel build/kill9.ifs -serial mon:stdio -serial tcp:127.0.0.1:5590,server=on,wait=off + python3 ui/v2/serve.py
/state: {"level": 3, "title": "Gridlock", "result": "NOT YET"} ['ui:REPLY', 'router:REPLY', 'planner:REPLY', 'relay:REPLY', 'driver:NANOSLEEP'] | page /: 200 http://127.0.0.1:5591/index.html?live
