# ADFS: use version 1.40

On the 6 MHz 32016 Second Processor, that is. On the Cambridge Workstation's faster
board, ADFS 1.30 was lossless in emulation: see
[the last section](#on-the-workstations-8-and-10-mhz-board-130-is-lossless-in-emulation).

Everything else on this page was found by the ns32k-probe project
(**(ns32k-probe)**), with its program
[ADFSTST](https://github.com/rob-smallshire/ns32k-probe/blob/master/docs/adfstst.md), on Beebium 0.28.1's
32016 Second Processor. Beebium's Tube timing was fitted to measurements of a real board, but **nothing here
has been tried on a real machine yet**. [adfs-findings.md](adfs-findings.md) has every result, how they were got, and what is
still open.

## The symptom

**A file loaded from ADFS has wrong bytes at its end**, and nothing reports an error. A program may crash or
misbehave, or a data file may be corrupt, though it looks right in the catalogue. Only the bytes after the
file's last whole sector are wrong: a file of 16,439 bytes (64 sectors of 256, and 55 more) had 16 to 54 of its last 55
bytes wrong, a different number on each load. A file whose length is a whole number of sectors loads correctly.

**With a hard disc, a save can hang**: it never comes back, and nothing is shown. The file is probably
incomplete.

Pandora's `*LOAD` and `*SAVE` move a whole file at once like this, and so does Panos's `LoadFile`, with one
OSFILE ([../panos/speed.md](../panos/speed.md)). `SaveFile` probably does too, but that hasn't been traced
([../panos/calling-panos-from-c.md](../panos/calling-panos-from-c.md)). Reading and writing a byte at a time with
OSBGET and OSBPUT went right every time: each byte crosses the Tube in a call of its own, and ADFS's buffer stays in
the BBC.

## The cause

When ADFS moves a block of a file over the Tube, it sends or takes a byte at a fixed pace, without waiting for
the 32016. The 32016 and Pandora are slower than that pace in two places:

| ADFS loop | Its pace | What Pandora needs | Result |
|---|---|---|---|
| The last part-sector of a load, copied from ADFS's buffer | 26 µs a byte | 29 µs | wrong bytes, floppy or hard disc |
| Whole sectors of a save to a hard disc | 10 µs a byte | 11.5 µs | the save hangs |

Whole floppy sectors are paced by the disc, at 32 µs a byte, and come through: 256 KB went both ways
without a wrong byte. So do whole sectors loaded from a hard disc. Pandora's limits are those that
[PROBE5](https://github.com/rob-smallshire/ns32k-probe/blob/master/results/2026-12-11-cruxinc/20261215-cruxinc-probe5-findings.md)
measured on a real board.

Every ordinary ADFS has these loops: 1.30 on the BBC B and B+, 1.50 in the Master's MOS 3.20, and 2.03 in
MOS 3.50. All three gave the same results.

## The way round it

**Use ADFS 1.40**, which Acorn made for the 32016. Its Tube loops are slower, and in Beebium nothing was lost
with it. It has **no floppy driver**: for floppies under Panos, use DFS, as Panos's own discs do (see
[dfs.md](dfs.md)).

The surviving ROM is the BBC B and B+ version. Beebium's preset `model-b-plus-32016-copro` has it already.
**On a Master**, it worked in Beebium in place of the Master's own ADFS, with MOS 3.20 and 3.50. With the ROM
in a file `ADFS140` on a DFS disc:

```
*SRLOAD ADFS140 8000 4 Q
*UNPLUG 13
```

then CTRL-BREAK. Wait for `*SRLOAD`'s prompt before typing `*UNPLUG`: it takes several seconds. `*INSERT 13`
puts the Master's ADFS back. 1.40 keeps its workspace at &1000 in main memory, where the Master's ADFS uses hidden
RAM, so PAGE goes up. That doesn't matter to the 32016.

Without ADFS 1.40, **keep files on a DFS floppy or an Econet file server**, or **make every file's length a
whole number of sectors**. Padding with zeros to a multiple of 256 bytes avoids the wrong bytes, but not the hang
when saving to a hard disc. A real board has loaded and saved many files through Econet, of many lengths, with no
fault found: ns32k-probe's programs and their results.

## On the Workstation's 8 and 10 MHz board, 1.30 is lossless in emulation

The Cambridge Workstation's 4 MB 32016 board ([../hardware/workstation-board.md](../hardware/workstation-board.md))
runs at 8 or 10 MHz, and the Workstation shipped with ADFS 1.30, according to the
parts list in its service manual. In Beebium, 1.30 on that board is lossless at both
clocks, with one wait state at 10 MHz and none at 8, as the board's link rule has
it:

- a `*SAVE` of 48 KB (`&C037` bytes) from Pandora to a SCSI hard disc loads back
  byte for byte the same, both in the 32016's memory and on the disc image;
- on an ADFS 640 KB floppy, two saves of about 40 KB and 49 KB, a directory with four
  files, `*CAT`, a delete and `*COMPACT`, with everything loaded back, all come out
  right;
- Panos 1.40's own installation check passes.

Seven tests, run three times each at both clocks, all passed. On the same emulator
1.30 at 6 MHz loses data on the hard disc, as the loop timings above predict and as
owners of real boards have reported, and 1.40 cures it.

**ADFS 1.40 is lossless at 8 and 10 MHz too.** Earlier runs by hand, on a
development build between Beebium 0.29.0 and 0.30.0, saved a 16,439-byte file from
Pandora to a hard disc and loaded it back, on a B+:

| Board | ADFS 1.30 | ADFS 1.40 |
|---|---|---|
| Workstation, 10 MHz | no loss | no loss |
| Workstation, 8 MHz | no loss | no loss |
| Second Processor, 6 MHz | the save hadn't finished after 20 emulated seconds | no loss |

Those runs kept no test. They are recorded in Beebium's
`docs/discussion/acw-32016-board.md`, under "The machine around the board". There,
too, the Panos 1.40 hard disc started, ran a compiled program and passed its
installation check under OS 2.10, the Workstation's own MOS, with ADFS 1.30 at 10 and
at 8 MHz.

**No other ADFS has been tried at 8 or 10 MHz.** ADFS 1.50 and 2.03, of the
Master, haven't been, and nor has a Model B or a Master as the host at those clocks.

So on the Workstation's board, 1.30 is the better choice: it has the floppy driver
that 1.40 lacks.

**This is emulation only.** The 8 and 10 MHz figures are inferred from the 6 MHz
board's measurements, not measured: the instruction timings, counted in CPU clocks,
still hold, but the Tube's penalty is taken as the measured 150 ns rounded up to
whole clocks, and no wait state is added beyond the link's. A run on a real 8 or 10
MHz board would settle it. The tests are
`clients/beebium-python-client/tests/ns32016/test_ns32016_acw_adfs_1_30.py` in
Beebium's source, and its `docs/32016-coprocessor.md`, under "Where fidelity stops",
gives the limits of the emulation at those clocks. (*Beebium*.)

**Rob Smallshire's reading:** this is good evidence that Acorn wrote ADFS for the
32016 at its design clock of 10 MHz, and that 1.40's slower transfers were a patch
for the 6 MHz boards that were actually sold. It is an interpretation, resting on
emulation.

## On a Master, a DFS disc in drive 0 can leave Panos with no `adfs:`

On a Master with ADFS 1.50 floppies, if drive 0 holds a DFS disc as Panos 1.40
starts, `adfs:` gives "Bad filing system name: adfs" for the whole session, even
after an ADFS disc is put in. A B+ with ADFS 1.30 didn't do this. Measured in Beebium
0.31.0; a Panos fixed to select ADFS differently doesn't do it
([econet.md](econet.md#why-selecting-adfs-reads-the-disc), panos-modula2-fixed).
