# The host BBC Micro

The 32016 has no disc, screen or keyboard of its own. Its host, a BBC Micro, Model
B+ or Master, does all of that, and the two talk across the Tube. This page gathers
what the notes know about the host's side. Each point is told in full on the page
it links to.

## The Tube

- **Every file operation and every character on the screen is a MOS call** made
  from the 32016 and run by the Tube host code at `&0400` on the BBC Micro
  ([../filing-systems/names.md](../filing-systems/names.md#how-panos-reaches-a-filing-system),
  *Beebium*, traced).
- **The host's 2 MHz 6502 sets the pace.** Output to the screen is one OSWRCH a
  byte, and the 6502 spends about 0.1 ms on each. The two processors don't overlap
  ([../panos/speed.md](../panos/speed.md)).
- **Pandora moves a block at a fixed pace**, and a host loop that sends or takes
  bytes faster than that loses some
  ([../filing-systems/adfs.md](../filing-systems/adfs.md#the-cause)).

## The host's ROMs

- **ADFS:** 1.30 on the B and B+, 1.50 in the Master's MOS 3.20, and 2.03 in MOS
  3.50 all lose the end of a file loaded into the 6 MHz 32016, and can hang saving
  to a hard disc. Use ADFS 1.40. It also runs on a Master, in place of the Master's
  own ADFS ([../filing-systems/adfs.md](../filing-systems/adfs.md#the-way-round-it)).
- **DFS:** Panos's floppies are DFS, and ADFS 1.40 has no floppy driver
  ([../filing-systems/dfs.md](../filing-systems/dfs.md)).
- **Panos selects the host's filing system** with OSBYTE 143 only when an
  operation names another one, and doesn't switch back
  ([../filing-systems/names.md](../filing-systems/names.md#how-panos-reaches-a-filing-system)).

## The Master

- **Panos starts in 1926 on a Master**: it takes the year from the Master's clock
  as two digits ([../panos/dates.md](../panos/dates.md)).
- ADFS 1.40 worked in Beebium on a Master with MOS 3.20 and 3.50, loaded into
  sideways RAM ([../filing-systems/adfs.md](../filing-systems/adfs.md#the-way-round-it)).
- ns32k-probe's measurements of a real board were made with a BBC Master 128
  ([../filing-systems/adfs-findings.md](../filing-systems/adfs-findings.md#what-was-expected)).
- **A Master with no discs can hang as Panos starts from Econet**, as Panos selects
  ADFS: `*FADFS` before `*NET` and `*Panos` cured it, as did `*UNPLUG 13` and
  CTRL-BREAK
  ([../filing-systems/econet.md](../filing-systems/econet.md#a-master-with-adfs-can-hang-as-panos-starts),
  econet-boot).

## Reaching the host from a program

- The keyboard through the host's OSBYTE 129, and cursor keys, function keys and
  ESCAPE through OSBYTE 4, 225 and 229, which a program must restore before it ends
  ([../panos/keyboard.md](../panos/keyboard.md)).
- VDU codes sent straight to the host, and what the host's screen modes allow
  ([../panos/screen.md](../panos/screen.md)).
- Panos's `OSByte` procedure, from C
  ([../panos/calling-panos-from-c.md](../panos/calling-panos-from-c.md)).
- The host's memory, and 6502 code of a program's own run through USERV with
  OSWORD `&E0`, with the Tube's limit of 128 bytes a block and what Panos leaves
  free in the host ([../panos/host-code.md](../panos/host-code.md)).

## Emulated

Beebium's preset `model-b-plus-32016-copro` is a Model B+ with ADFS and DFS, the
Pandora ROM and a 30 MB SCSI hard disc. From release 0.30.0,
`model-b-plus-large-32016-copro` is the same B+ with ADFS 1.30 and the Workstation's
10 MHz board
([../guides/driving-panos-with-beebium.md](../guides/driving-panos-with-beebium.md#the-machine)).
