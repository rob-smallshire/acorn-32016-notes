# Starting Panos from an Econet file server

A BBC Micro with a 32016 can start Panos from an Econet file server, with no local
drives: [../guides/discs-and-archives.md](../guides/discs-and-archives.md#the-econet-archive)
says how the files are laid out, and it has worked in Beebium with Acorn's Level 3
file server. These notes are from trying it with a modern file server,
PiEconetBridge, on a Master 128 with ANFS 4.26, in emulation and on a real machine.
On a Master whose ADFS is plugged in, it can hang just after Panos's banner
([below](#a-master-with-adfs-can-hang-as-panos-starts)). (econet-boot.)

## In emulation

Beebium, as built on 2026-12-31 (commit `861beef2`, not checked against the binary):
a Master 128 with ANFS 4.26 and `--tube-32016` (6 MHz, 1 MB), reaching PiEconetBridge
2.1 over AUN. Panos 1.40 was the one in the preset `model-b-plus-32016-copro`, with its
files made `WR/R` and the `A0:` names in `!Panos` changed to `nfs:`. It was started
with `*Panos`.

**The file server had to be changed** to send data in packets of 1280 bytes instead
of 4096. Unchanged, Panos didn't load in this set-up: "No reply" while loading
`PanosData`.

| Pandora | Result |
|---|---|
| 2.00 | reached the `->` prompt, 3 of 3 |
| 0.61 | reached the `->` prompt, 3 of 3 |
| 1.00 | **stalled while loading, 6 of 6** |

Panos 1.4f1, a third party's modified Panos, behaved like 1.40 with the two that
worked. ANFS was not changed for any of these.

### The stall with Pandora 1.00

It stopped at a different place each time: once after asking for `!Config` (128
bytes, one packet), and otherwise during `PanosData`, after 1, 3, 4, 8 and 9 dots.
Two of the stalls were examined:

- **The 32016 had taken an exception and couldn't report it.** Its Tube register 1
  to the host was full (24 bytes) with the start of a message: `*** Exception (NMI) `
  in one run, `*** Exception (ABT) ` in the other, after a return and line feeds. The
  32016 was stopped at `PC=F001EE`, `PSR=0000`, `R1=F014C1`, `R2=23`, `MOD=C0`,
  `SB=0FFD1E`, unchanged between samples. Register 3, host to parasite, held 2 unread
  bytes.
- **The host was waiting for register 4 to empty**, looping at `&0462` to `&0467` in
  its Tube code with interrupts off. Register 4 held `&26`. The return address on the
  stack, `&8610`, is in ANFS's `tx_calc_transfer`, called from `port_match_found`:
  ANFS was claiming the Tube, from its NMI handler, for the next packet to arrive.
- From ANFS's receive pointers in zero page, the stalls came part-way through a
  block of 10240 bytes, about 2560 and 6400 bytes in. That is a reading of the
  pointers, not a trace.

**Not known:** whether this is a fault of Pandora 1.00 or of Beebium. That 1.00
mishandles an NMI during a Tube transfer from the network is a guess: its NMI code
wasn't disassembled, and the first wrong step wasn't found. Pandora 1.00 hasn't been
tried on a real machine.

## A Master with ADFS can hang as Panos starts

**On a real Master 128 with no disc drives, Panos stalled just after its banner
unless the Master's ADFS was first selected with `*FADFS`, or unplugged.** Either way,
Panos 1.40 started from an Econet file server and reached `->`. DFS was left plugged in and didn't matter.

**Way round, leaving ADFS in:** select ADFS with `*FADFS` before starting Panos,
which stops it reading the disc when Panos selects it
([below](#why-selecting-adfs-reads-the-disc)):

```
*FADFS
*NET
*I AM user
*LIB $.Library
*Panos
```

`*I AM` and `*LIB` are as for any start from the server; the library's name is the
one on that server.

On 2027-01-02, on the real Master (MOS 3.20, ADFS 1.50) with Acorn's Panos 1.40 from
the Level 3 File Server, Panos hung without `*FADFS` and reached `->` with it: each
tried once. It is needed again after each CTRL-BREAK, which undoes it (seen in
emulation). ([Issue 140](https://github.com/drdpj/panos-modula2-fixed/issues/140#issuecomment-8306441818), panos-modula2-fixed.)

**Way round, unplugging ADFS:** `*UNPLUG 13` and then CTRL-BREAK, ADFS being in slot 13 (D). The
number is decimal: `*UNPLUG D` gives "Bad command". `*INSERT 13` and CTRL-BREAK undo
it. `*CONFIGURE NODIR` doesn't help, [as explained below](#why-selecting-adfs-reads-the-disc):
the Master that stalled had `NoDir`, `Hard` and `FDrive 0`. First done on 2026-12-31; 3 of 3 more tries worked on 2027-01-01 ([from the
Level 3 server](#pieconetbridge-can-stall-a-load)).

**Why it is ADFS.** Panos selects ADFS as it starts, even when it was loaded from
Econet. Traced in Beebium (Pandora 0.61, ANFS 4.25): about 12 ms after its OSGBPB 6,
Panos calls OSBYTE `&8F` with X=`&12`, Y=8, to select filing system 8, ADFS; then
OSARGS and some other OSBYTEs; then the same OSBYTE with Y=5 to go back to the
network. On the real Master, `*FX143,18,8` typed at the `*` prompt, with no Panos,
hung it in a similar way. So the OSGBPB 6 was the last thing seen on the network,
which made it look like a fault of Econet or the Tube.

In the stall, CAPS LOCK and ESCAPE did nothing, and the Master didn't answer Econet's
requests for its machine type (two stalls checked; at BASIC's prompt it answered all
21 of 21). These were ruled out, as each still stalled with ADFS plugged in: PiEconetBridge
and Acorn's Level 3 File Server 1.26; ANFS 4.26, 4.26 with a slower copy loop, and
4.25; Pandora 0.61 in its own EPROMs and in OneROMs; and drdpj's fixed Pandora 2.00,
[pandora-adfs-fix](https://github.com/drdpj/pandora-adfs-fix). So this says nothing
for or against that fix.

### Why selecting ADFS reads the disc

"Read" means from the Modula-2 source of Panos 1.40 in drdpj's
[panos-modula2-fixed](https://github.com/drdpj/panos-modula2-fixed), whose procedures
give Acorn's addresses, or from ADFS's ROMs; "measured" means in Beebium 0.31.0.
(panos-modula2-fixed.)

- **Panos tries each filing system as it starts.** `AddAllDevices` (in `IOSupport`,
  Acorn's `07414`) adds `wdfs:`, `dfs:`, `nfs:` and `adfs:` in that order, and for
  each, `IsPresent` (in `HostFiles`, `08C8B`) selects it with OSBYTE 143, X=18, then
  asks OSARGS which filing system is active (read).
- **ADFS reads the disc when selected like that.** On service call 18, with its
  workspace as a CTRL-BREAK leaves it (drive 0, the library at the root), ADFS 1.30,
  1.50 and 2.03 look for a directory matching `:0.LIB*`, which reads the disc. They
  don't if the current drive is `&FF` (read, from the ROMs).
- **`*CONFIGURE NODIR` doesn't stop it,** as 1.50 and 2.03 look at that only on a
  reset (service call 3), not on 18 (read). `*FX143,18,8` wrote 68 commands to the
  1770 disc controller with every mix of `HARD` or `FLOPPY` and `DIR` or `NODIR`, on
  MOS 3.20 and 3.50, with the drives empty (measured).
- **After `*FADFS`, it doesn't.** `*FADFS` writes no commands to the 1770, and
  selecting ADFS by OSBYTE 143 afterwards writes none either. Panos 1.40 started from
  a DFS floppy on a Master with MOS 3.20 caused 68 commands from ADFS, and none if
  `*FADFS` and then `*DISC` was typed first (measured).
- **On a B+ it depends on the slots.** With ADFS 1.30 in a higher slot than DFS and no
  hard disc, Panos caused no commands; with the two swapped, 68 (measured). In the
  higher slot ADFS probably starts at the reset and is left with no drive selected;
  that is an inference.

**Why that hangs, not known for certain.** A real 1770 with no drive gets no index
pulses, and ADFS's wait for a command to finish has no time limit (`&BCC2` in 1.30,
`&BCE5` in 1.50). That is an inference: Beebium ends a command at once on an empty
drive, so it can't show the hang. The other guess, below, is still open too.

**So `*FADFS` is a way round**, and [above](#a-master-with-adfs-can-hang-as-panos-starts)
it is shown to work on the real Master. The file server's log of the two runs shows
that the hang comes after Panos has loaded, not in a transfer: both sent about
129,000 bytes in 23 s, all of `PanosData` (123,608 bytes) included. In the run that
hung, the Master then sent nothing for 57 s, until what looks like a reset; in the one
that worked, there was 0.7 s of quiet and then about 66,000 bytes more. Nothing was
measured inside the Master, so why ADFS never returns is still an inference. An ADFS
1.40 hard disc on a B+ still worked from Panos after `*FADFS`: `cat`, `copy` and
`.swd` (measured). On a machine with no ADFS, `*FADFS` typed by hand would go on to the
current filing system, which may look for a file of that name (inferred from the
fix below).

**A fix in Panos works, on the real Master too**, doing the same as `*FADFS`
([described in issue 140](https://github.com/drdpj/panos-modula2-fixed/issues/140#issuecomment-8301214494);
the fix first suggested in the issue is the one given up below). It hasn't been
published yet. Its `IsPresent` no longer selects ADFS
with OSBYTE 143, X=18: it puts the text `fadfs` in the host's memory with OSWORD 6,
and offers it to the ROMs as an unknown command (OSBYTE 143, X=4). A first version
that gave `*FADFS` as a command took 57 s to start instead of 39 on a B+ with ANFS,
no file server and no ADFS, as the command went on to NFS. Measured in Beebium
0.31.0, starting from a DFS floppy with a 10 MHz 32016:

| Machine | Commands to the 1770, 1.40 → fixed | Seconds to `->`, 1.40 → fixed |
|---|---|---|
| Master, MOS 3.20, drives empty | 68 → 0 | 77 → 43 |
| Master, MOS 3.50, drives empty | not counted | 78 → 43 |
| B+, ADFS 1.30, DFS in the higher slot | 68 → 0 | 74 → 40 |
| B+, DFS only | | 39 → 39 |
| B+, DFS and ANFS 4.18, no ADFS | | 39 → 40 |

So on a Master it also starts Panos about half a minute sooner, in emulation. With
the fix, an ADFS 1.40 hard disc on a 6 MHz B+ still worked as `adfs:`, and with no
ADFS, `adfs:` gave "Bad filing system name" as before. (From
[issue 140 of panos-modula2-fixed](https://github.com/drdpj/panos-modula2-fixed/issues/140).)

On 2027-01-02 the fixed Panos (its banner says 1.4f1) started from the Level 3 File
Server on the real Master, with ADFS plugged in and no `*FADFS`, in 3 of 3 tries,
each after a CTRL-BREAK. The Master had MOS 3.20 and ADFS 1.50 and no drives of any
kind. Acorn's 1.40 had hung the same way that day, in one try. The server's log shows
the same 197,124 bytes for each start and no failed transfer
([issue 140](https://github.com/drdpj/panos-modula2-fixed/issues/140#issuecomment-8306917116), panos-modula2-fixed).

In Beebium, with drives connected, the fixed Panos behaved as Acorn's on a B+ with an
ADFS 1.40 hard disc (started from DFS and from the hard disc), a B+ with ADFS 1.30
floppies, and a Master with an ADFS 1.50 hard disc. Two differences, on a Master
with ADFS 1.50 floppies (measured):

- With a DFS disc in drive 0 as Panos starts, Acorn's 1.40 has no `adfs:` for the
  whole session, "Bad filing system name: adfs", even after an ADFS disc is put in.
  The fixed Panos has `adfs:` once there is an ADFS disc in drive 0. The B+ with ADFS
  1.30 didn't do this.
- With the fixed Panos and drive 0 empty or holding a DFS disc, `adfs::1.$` is "not
  found", though `*CAT :1` works in ADFS itself after `*FADFS`. Not looked into.

Not tried: `adfs:` on the Master with no drives, which may still hang (inferred);
real drives; and a Master with an ADFS floppy already in drive 0 as Panos starts.

**The other guess:** ADFS 1.30 and 1.50 look for a hard disc by writing
`&5A` and then `&A5` to `&FC40`, reading each back. If that passes when it shouldn't,
for example with nothing driving the 1 MHz bus, ADFS would think a disc was there,
and it waits for the SCSI bus with no time limit. That is a guess from the code:
`&FC40` hasn't been read on the real machine, what is on its 1 MHz bus isn't known,
though its MOS (3.20) and ADFS (1.50) are now known. In Beebium, `*CONFIGURE HARD` with no
SCSI disc didn't hang. `*CONFIGURE FLOPPY` hasn't been tried on the real machine.

The board was an external Second Processor, probably 10 MHz
([../hardware/second-processor.md](../hardware/second-processor.md#its-clock)). The
start that worked was with ANFS 4.25 and, as far as is known, drdpj's fixed Pandora
2.00, both in OneROMs. With its own EPROMs (Pandora 0.61) and ADFS unplugged, it
hasn't been tried.

## PiEconetBridge can stall a load

**From PiEconetBridge, Panos starts on a real Master only some of the time.** In each
failure the last data packet of a block was refused 6 times as "not listening", and
the short reply that ends the transfer was never sent.

| Date | ADFS | Starts | Reached `->` | Last packets refused | Earlier packets refused |
|---|---|---|---|---|---|
| 2026-12-31 | plugged in | 16 | 0: 12 stalled like this, 4 [hung in ADFS](#a-master-with-adfs-can-hang-as-panos-starts) | 12 of 149 | 0 of about 850 |
| 2027-01-01 | unplugged | 11 | 4 | 7 of 198 | 0 of about 975 |

On 2027-01-01 the 7 failures were 1 in `Library.Panos`, 5 in `PanosData` before the
banner, and 1 after the banner, which gave a "no reply" error. None hung in ADFS.
The set-up was a Master 128 with ANFS 4.25 and ADFS unplugged, the probably-10 MHz
board with drdpj's fixed Pandora 2.00 in OneROMs, Panos 1.40, and PiEconetBridge
2.1 (`57243a1`) with `FS_MAX_BULK_SIZE` changed from `&1000` to `&500`. The counts
are from the server's log.

**Not known for certain:** the cause. The likely one is that the bridge misses the
Master's final acknowledgement, sends the packet again to a port the Master has
already closed, and then drops it without sending the rest of its queue. That is an
inference; it is reported as
[PiEconetBridge issue 51](https://github.com/cr12925/PiEconetBridge/issues/51). A
possible fix has been compiled but not run.

**Way round:** Acorn's Level 3 File Server 1.26, run in Beebium and reaching the real
Econet through a Piconet. With ADFS unplugged, no start from it is known to have failed:

| Date | Panos | Pandora | Beebium | Reached `->` |
|---|---|---|---|---|
| 2026-12-31 | 1.40 | pandora-adfs-fix | 0.29.0, worked round | 1 of 1 |
| 2027-01-01 | 1.40 | pandora-adfs-fix, `2.00f1` | 0.29.0, worked round | 3 of 3 |
| 2027-01-01 | 1.40 | pandora-adfs-fix, `2.00f1` | with the first three fixes below | 3 of 3 |
| 2027-01-01 | 1.4f1 | Acorn's 2.00 | with the first four | at least 1; tries weren't counted |

The last of these went on to run a game, Class Warfare, loaded from the same server.

**Beebium 0.30.0 and earlier aren't good enough as they are.** These faults are fixed
in its source as of 2027-01-01, but not yet in a release:

- It cut long writes to the Piconet short
  ([issue 394](https://github.com/rob-smallshire/beebium/issues/394)).
- It told the file server that a packet had arrived before the Piconet had reported
  on it, so the next overlapped it
  ([issue 398](https://github.com/rob-smallshire/beebium/issues/398)). Until this was
  fixed, loads into the 32016 failed 5 of 5 without a relay to space the packets out.
- Its clock module made the Level 3 server hang at new year
  ([issue 395](https://github.com/rob-smallshire/beebium/issues/395)). That fix has
  been tried only in emulation.
- A request that reached it while the file server wasn't ready was lost, and the
  Master showed "No reply"
  ([issue 400](https://github.com/rob-smallshire/beebium/issues/400)). This didn't
  stop Panos starting, but lost 4 saves in an 80-minute run of ns32k-probe. The last
  row's build had a first version of the fix; with the final one, 776 saves from the
  real Master all worked, 95 of them after a delay of up to 0.58 s.

Emulated at 10 MHz (ANFS 4.25, Panos 1.40), Beebium reached `->` with Pandora 0.61
(2 of 2), 2.00 (1 of 1) and pandora-adfs-fix (1 of 1). ns32k-probe's real 6 MHz board,
with Pandora 2.00, loads its programs over Econet from a file server running on RISC
OS without fault.

## ANFS's copy loop

[adfs-findings.md](adfs-findings.md#what-is-still-open) asked when ANFS's copy loop is
used, as it is faster than Pandora's 29 µs a byte on paper. In ANFS 4.26 it is at
`&A32A`, with its delay, `LDY #6`, at `&A331`: by its cycles, 24.5 µs a byte, in Tube
transfer 1. The same `LDY #6` is in 4.08.53, 4.18, 4.21 (one variant), 4.24, 4.25 and
4.26, read from the [acornaeology](https://github.com/acornaeology/acorn-nfs)
disassemblies.

By the disassembly, it returns the results of OSGBPB 5 and 6: the disc's title and
boot option, and the current directory. Files themselves come through an NMI handler,
paced by the network. So the loop moves only a few bytes, which fits ns32k-probe's
real board having loaded many programs from Econet without a fault.

With Pandora 0.61, emulated Panos still reached `->` with the loop changed to 17 µs
and to 12 µs a byte, once each, and to 34.5 µs. Whether any bytes were lost wasn't
checked, so this shows only that Panos started.
