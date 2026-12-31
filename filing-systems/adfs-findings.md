# ADFS over the Tube: the findings in full

This is the full record of the experiments summarised in [adfs.md](adfs.md): what was tried, on what, every result,
and what is still open. They were made by the ns32k-probe project (**(ns32k-probe)**) on 2026-12-22, on the emulator
[Beebium](https://github.com/rob-smallshire/beebium) 0.28.1 (commit `017688be`). **Nothing here has yet been run on a
real machine.**

## The question

Acorn made a version of ADFS, 1.40, for the 32016 Second Processor. Compared with ADFS 1.30, every loop in it that
moves hard-disc data over the Tube has an added delay, and its floppy-disc driver is gone: in its place is the
message "MFM floppy drivers not installed". The ROM doesn't say why. So:

1. Do the other versions of ADFS lose data with a 32016, and where?
2. Is a BBC Master with its own ADFS, a 32016 and a SCSI hard disc a combination that doesn't work?
3. Can a floppy be made to fail, which might explain why 1.40 has no floppy driver?
4. Will the surviving copy of ADFS 1.40, which is for the BBC B and B+, run on a Master?

## What was expected

ns32k-probe's [PROBE5](https://github.com/rob-smallshire/ns32k-probe/blob/master/results/2026-12-11-cruxinc/20261215-cruxinc-probe5-findings.md)
measured, on a real board (an NS32016 at 6 MHz, Pandora 2.00, a BBC Master 128), how fast the BBC may send or take
bytes in each of Pandora's Tube transfers before bytes are lost. It then counted the cycles in ADFS 1.30's loops,
from the [acornaeology](https://github.com/acornaeology/acorn-adfs) disassembly, and compared them:

| ADFS 1.30 loop | Tube transfer | Its pace | Pandora needs | Predicted |
|---|---|---|---|---|
| Floppy, any sector | 0 or 1, a byte per NMI | 32 µs, set by the disc | 30 to send, 29 to take | works, with 2 to 3 µs to spare |
| Part of a sector, reading a file (&B9CF) | 1 | 30 µs | 29 | works, just |
| Part of a sector, writing a file (&B9CF) | 0 | 29.5 µs | 30 | fails, by one cycle |
| Hard disc, saving whole sectors (&8210) | 6, 256 bytes polled | about 10 µs | 11.5 | fails |
| Hard disc, loading whole sectors (&8228) | 7, 256 bytes polled | about 10 µs | 9 or less | works |
| Hard disc, loading the last part-sector (&8B97) | 1 | 26 µs | 29 | fails |

In ADFS 1.40 all of these hard-disc loops are 12 or 24 µs slower. ADFS 1.50 (MOS 3.20) and 2.03 (MOS 3.50) have the
same whole-sector and last-part-sector loops as 1.30. That was read from their code; it is not a measurement.

## How it was tested

**The emulator.** Beebium's 32016 Second Processor runs the real Pandora 2.00 ROM, and its timing was fitted to
ns32k-probe's measurements of the real board. Its own tests require PROBE5's limits to come out within 2.5 µs for
transfers 0 to 3, and within 1 µs for transfer 6. Its Tube register 3 behaves as hoglet measured on real ULAs: two
bytes deep, and a write to a full register is ignored. Beebium runs both processors cycle by cycle, but it has none
of a real machine's variation: its crystal, its drive speed and its disc data are exact.

**The hosts.** All have 1 MB on the 32016.

| Name | Machine | ADFS |
|---|---|---|
| `bplus130` | Model B+ 64K, 1770 DFS 2.26 in bank 14 | 1.30 in bank 11 |
| `bplus140` | the same | 1.40 in bank 11 |
| `m320` | Master 128, MOS 3.20 | 1.50, bank 13 |
| `m350` | Master 128, MOS 3.50 (preset `master-128-mos-3-50`) | 2.03, bank 13 |
| `m320u140`, `m350u140` | as `m320` and `m350` | 1.40 in sideways RAM bank 4, bank 13 unplugged (below) |

**The discs.** A new 10 MB SCSI hard disc on Acorn's host adapter (ADFS drive 0), or a new 640 KB ADFS floppy
(`L` format). Both were made by oaknut.

**Two experiments**, both with [tools/adfs-tube.py](../tools/adfs-tube.py):

- *SAVE and LOAD.* At Pandora's prompt: `*ADFS`, `*MOUNT 0`, `*SAVE BIG 20000 +4037`, `*LOAD BIG 60000`. The file
  is 16,439 random bytes: 64 whole sectors and 55 more. The saved file was read from the disc image afterwards, and the
  loaded one from the 32016's memory. With `--load-only`, the file was put on the disc beforehand and only loaded.
- *ADFSTST.* ns32k-probe's [ADFSTST](https://github.com/rob-smallshire/ns32k-probe/blob/master/docs/adfstst.md), run
  from a DFS disc in floppy drive 0, logging back to it with `*DISC`. With a floppy under test, the ADFS floppy was in
  drive 1 (ADFS drive 1) and there was no hard disc. ADFSTST first makes a reference file of the same 16,439 bytes,
  one byte at a time with OSBPUT, and checks it with OSBGET. Then, three rounds of: LOAD (OSFILE into the 32016),
  READ (OSGBPB reads 100 bytes inside a sector, then 600 bytes spanning three), and WRITE (OSGBPB writes the same parts
  to a new file, which OSBGET reads back). Last, once, SAVE (OSFILE from the 32016, read back by OSBGET). Each step
  counts the wrong bytes.

## Results

### SAVE and LOAD, 16,439 bytes

The last part-sector is the bytes from offset 16,384 to 16,438.

| Host | Disc | Saved | Loaded |
|---|---|---|---|
| `bplus140` | hard | right | right |
| `bplus130` | hard | **hangs** (three runs) | 48 wrong, 16,389 to 16,438 (`--load-only`) |
| `m320` | hard | **hangs** | 48 wrong, 16,389 to 16,438 (`--load-only`) |
| `m350` | hard | **hangs** | 50 wrong, 16,387 to 16,438 (`--load-only`) |
| `bplus130` | floppy | right | 51 wrong from 16,386 (`--load-only`); 39 wrong from 16,399 (after the save) |
| `m320` | floppy | right | 26 wrong from 16,388 (`--load-only`); 46 wrong from 16,392 |
| `m350` | floppy | right | 34 wrong from 16,403 (`--load-only`); 37 wrong from 16,401; 45 wrong from 16,392 |

Every wrong byte was in the last part-sector. Every whole sector was right, in every run.

### SAVE and LOAD, 262,144 bytes

A file of 1,024 whole sectors and nothing more, on a floppy, with `m350` and `bplus130`: saved and loaded with **no byte
wrong**.

### ADFSTST

Counts of wrong bytes. LOAD's whole sectors are 16,384 bytes and its part-sector 55; READ and WRITE are 100 and 600;
SAVE is 16,439. A dash means that the run didn't get that far.

| Host | Disc | Runs | LOAD whole | LOAD part-sector, by round | READ | WRITE | SAVE |
|---|---|---|---|---|---|---|---|
| `bplus140` | hard | 2 | 0 | 0, 0, 0 | 0, 0 | 0, 0 | 0 |
| `m320` | floppy | 2 | 0 | 38, 49, 53; 19, 33, 53 | 0, 0 | 0, 0 | 0 |
| `m350` | floppy | 3 | 0 | 32, 16, 43; 18, 40, 44; 53 (only round 1 recorded) | 0, 0 | 0, 0 | 0 |
| `m320` | hard | 2 | 0 | 52 in round 1, both runs | 0, 0 | **hangs** | — |
| `m350` | hard | 2 | 0 | 54; 44, in round 1 | 0, 0 | **hangs** | — |
| `m320u140` | hard | 3 | 0 | 0, 0, 0 | 0, 0 | 0, 0 | 0 |
| `m350u140` | hard | 1 | 0 | 0, 0, 0 | 0, 0 | 0, 0 | 0 |

The OSBPUT and OSBGET check of the reference file was right in every run. ADFSTST was not run on `bplus130` with a
floppy: with no hard disc, `*ADFS` on the B+ mounts floppy drive 0, which held the DFS disc, and stopped with "Disc
error 50". That was the arrangement of the test, not a finding.

## What the results show

**1. Every ADFS but 1.40 corrupts the end of a file loaded into the 32016.** This holds for 1.30, 1.50 and 2.03, with
a floppy and with a hard disc, as predicted from the 26 µs loop against Pandora's 29 µs. The loop copies the last
part-sector from ADFS's buffer in the BBC, so the disc doesn't matter. The first few bytes of the part-sector were
often right, and then most of the rest wrong. That fits the 32016 falling about 3 µs further behind with each byte, so
that where it first misses depends on the phase between the two clocks. That phase differs from run to
run, which is why the count varied from 16 to 54. A file whose length is a whole number of sectors has no part-sector
and loads correctly.

**2. With a hard disc, every ADFS but 1.40 hangs on saving whole sectors.** `*SAVE` hung with 1.30, 1.50 and 2.03, and
so did ADFSTST's WRITE, whose 600 bytes include whole sectors. So the answer to the second question is yes, in Beebium:
a Master with its own ADFS can't save to a hard disc from a 32016, and loses the end of every file it loads.

**3. The hang is a deadlock.** When `bplus130` hung, both processors were stopped and examined:

- The 32016 was in Pandora's loop for a 256-byte transfer to the BBC (&F00508 to &F0051E). That loop waits for room in
  register 3 before each byte. It had sent 233 bytes of the first sector (R1 was &200E8 and the sector ends at &20100),
  and was waiting for room to send the next.
- The BBC was in the Tube code that the MOS keeps in host RAM, in a loop at &069E that waits for room in register 4
  before sending a byte there. So it had left ADFS's loop of 256 reads of register 3, and gone on to the next step.

So the BBC read register 3 256 times while the 32016 sent only 233 bytes: 23 of its reads came before a byte was there.
Then each processor waits for the other. The 32016 doesn't read register 4 until it has finished its sector, and the BBC
doesn't read register 3 again. Neither loop has a time limit; in Beebium the hang lasted as long as it was watched, 20
to 30 emulated seconds. The 1.50 and 2.03 hangs were not examined;
their loops are the same as 1.30's.

**4. Floppies didn't fail anywhere else.** Whole floppy sectors are paced by the disc, at 32 µs a byte: 256 KB each way
had no byte wrong. ADFSTST's partial reads and writes with OSGBPB were right too, including the write that was predicted
to fail by one cycle. One cycle is 0.5 µs, finer than Beebium's error on these transfers, so that result says nothing
about a real machine. So Beebium gives no reason for 1.40 to drop its floppy driver: an ordinary ADFS fails a floppy only in
the part-sector loop, and 1.40 slowed that loop down anyway. The margin for whole floppy sectors is 2 to 3 µs, and only a
real machine, with its variation, can show whether that is enough.

**5. ADFS 1.40 cures all of it**, on a B+ and on a Master.

## ADFS 1.40 on a Master

The surviving ADFS 1.40 is the version for the BBC B and B+ (MD5 `e92d7422b48e82cf1e564f8fafbf62bc`). From the 1.30
disassembly, which 1.40 follows except in its delays and its missing floppy driver (ns32k-probe compared the two
instruction by instruction):

- Its SCSI interface is at &FC40 to &FC43 on the 1 MHz bus, which is the same on a Master.
- Its floppy driver used the 1770 at &FE80 to &FE87, where the B+ has it and the Master doesn't. That driver is gone
  from 1.40.
- It pages ROMs by writing to &FE30, as the Master does.
- Its workspace is at &1000 to &11FF in main memory. The Master's own ADFS uses hidden RAM at &C200. So 1.40 raises
  PAGE, which matters to BASIC but not to the 32016.

So it should work, and in Beebium it did, with MOS 3.20 and 3.50. Typed at Pandora's prompt, with the ROM as a file
`ADFS140` on a DFS disc:

```
*DISC
*SRLOAD ADFS140 8000 4 Q
*UNPLUG 13
```

then CTRL-BREAK. `*ROMS` then lists bank 4 as `Acorn*ADFS 40` and bank 13 as unplugged, and `*ADFS` selects 1.40.
ADFSTST then finds nothing wrong on a hard disc. `*UNPLUG` is kept in CMOS RAM, and `*INSERT 13` undoes it.

What went wrong on the way, so as not to repeat it:

- Beebium won't put a ROM in bank 4: on a Master that bank is sideways RAM. `--sideways slot=4:type=ram:image=...`
  loads the image into the RAM instead, which worked with MOS 3.20. With the `master-128-mos-3-50` preset the bank was
  empty at start-up, so `*SRLOAD` was used for both.
- `*SRLOAD` takes several seconds from a floppy. A `*UNPLUG` typed before its prompt comes back is lost. The first
  tries waited 5 seconds, which wasn't enough; whether `Q` is needed with the second processor on was not settled, as
  only those short waits were tried without it.
- While 1.40 is in charge there is no ADFS for floppies. The Master's DFS still reads DFS discs.

Acorn is said to have made a Master version of 1.40 too ([J.G. Harston's list of ADFS
versions](https://stardot.org.uk/forums/viewtopic.php?t=7878)). It hasn't been found.

## Earlier and later runs by Beebium's developers

Beebium's tube developer made runs of their own, before and after ns32k-probe's,
which agree with them. Their scripts were made for the purpose, and aren't in
Beebium's repository. Each run used a Model B+ 64K, MOS 2.00, DFS 2.26 on the 1770,
ADFS in slot 11 and Pandora 2.00. Files of random bytes were saved and loaded at
Pandora's prompt with `*SAVE` and `*LOAD`, and checked in the 32016's memory and on
the disc image. (*Beebium*.)

**2026-12-19, the 6 MHz Second Processor, 1 MB, a 10 MB SCSI hard disc** (build
`f2bc8cbe`, just before Beebium's `test_ns32016_hard_disc.py`):

| | ADFS 1.40 | ADFS 1.30 |
|---|---|---|
| Save of 32,823 bytes | right | hung; the file never reached the disc |
| Load of 16,384 bytes, whole sectors | right | right |
| Load of 55 bytes | right | 25 or 50 wrong |
| Load of 16,439 bytes | right | 18 wrong at the end, or 16,364 wrong |
| Saves of 16,384, 55 and 16,439 bytes | right | all hung |

Each 1.30 load was run once with an experimental option of the emulator for nested
NMIs turned on, and once with it off. The smaller numbers wrong are with it on. At
the hang the 32016 was about 24 bytes short of the end of a 256-byte page, and the
host was in its Tube code at `&06A1`. Only the 1.40 case was kept as a test.

**2026-12-25, saves to an ADFS floppy with 1.30** (build `d7614bcd`): a save of
49,374 bytes was right on the 6 MHz board, and on the Workstation's board at 8 and
10 MHz; so were fresh saves, saves over files, `*CDIR` and `*DIR` at 8 and 10 MHz.
Nothing was loaded back. One file came back wrong from offset `&1900` on every
board, and on a B+ with no second processor. That was a fault in Beebium's disc
images, writing back the bytes `F5 7E`, not the Tube. It was corrected before the
tests in [adfs.md](adfs.md#on-the-workstations-8-and-10-mhz-board-130-is-lossless-in-emulation).

**2026-12-25, a whole installation at 10 MHz** (build `f0180581`): Panos 1.40 was
installed from its seven floppies onto a 20 MB hard disc on the Workstation's board,
with ADFS 1.30, and its installation check passed.

None of these runs was on a Master: the Master's results above are ns32k-probe's
alone.

## How far to trust this

- **The failures of the last part-sector should be real.** The loop is 3 µs faster than the board measured, which is
  more than Beebium's error, and PROBE5 found the board's limits sharp: half a microsecond faster than the limit, 210
  to 1,163 bytes of 1,280 were wrong.
- **The hang should be real** if the real Tube treats register 3 as Beebium does, which follows hoglet's measurements.
  The loop is 1.5 µs faster than the board's limit, against Beebium's error of 1 µs for that transfer.
- **The passes near the edge prove little.** The OSGBPB write (0.5 µs short on paper) and whole floppy sectors (2 to 3
  µs to spare) depend on details that an emulator can't be trusted to get right.

## What is still open

- **A run on a real machine.** No real machine with a hard disc is available. A Master with an ADFS floppy and the real
  board can test the part-sector loss: `ADFSTST 0`, run from Econet ([ADFSTST's page](https://github.com/rob-smallshire/ns32k-probe/blob/master/docs/adfstst.md)).
  That would also test, on real hardware, the OSGBPB write and the margin for whole floppy sectors.
- **Why 1.40 has no floppy driver.** Harston's list says that the timing code took its place, but the delays take only
  a few bytes. A real machine might show that whole floppy sectors fail now and then.
- **ANFS 4.18 has a copy loop at 25 µs a byte** (transfer 1), also faster than Pandora's 29 µs on paper. The real board
  has loaded every one of ns32k-probe's programs from an Econet file server running on RISC OS, and saved their results, with no fault
  found. That was through a Master's ANFS, whose version isn't known. **Since answered in part:** by the disassembly,
  the loop returns only the results of OSGBPB 5 and 6, and files come through a handler paced by the network
  ([econet.md](econet.md#anfss-copy-loop), econet-boot).
- **Other boards.** The limits are those of a 6 MHz board. A faster 32016 would need less time between bytes: at
  10 MHz, by arithmetic, all of ADFS 1.30's loops would be slow enough.

## Repeating it

With Beebium built, and its Python client's environment (which has the `beebium` and `oaknut` packages):

```sh
python tools/adfs-tube.py saveload m350 fd --load-only     # the last part-sector, from a floppy
python tools/adfs-tube.py saveload bplus130 hd             # the hang, and both processors' registers
python tools/adfs-tube.py saveload m350 fd --size 0x40000  # 256 KB of whole sectors
python tools/adfs-tube.py adfstst m320u140 hd ADFSTST      # ADFS 1.40 on a Master; ADFSTST from ns32k-probe's build
```

Each run takes one to five minutes. [tools/README.md](../tools/README.md) says where the tool finds the server and the
ROMs.
