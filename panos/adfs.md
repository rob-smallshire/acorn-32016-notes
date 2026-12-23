# ADFS: use version 1.40

Everything on this page was found by the ns32k-probe project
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
OSFILE ([speed.md](speed.md)). `SaveFile` probably does too, but that hasn't been traced
([calling-panos-from-c.md](calling-panos-from-c.md)). Reading and writing a byte at a time with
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
[files.md](files.md)).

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
