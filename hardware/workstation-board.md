# The Cambridge Workstation's 32016 board

The Acorn Cambridge Workstation (ACW 443) has a 4 MB 32016 processor board. **It
isn't the 1 MB 32016 Second Processor with more memory, but a different board.** It
has the same chips, the same Tube wiring and the same Pandora ROM, but a different
clock, address decoding, wait states and configuration port. This page lists the
differences, with what each means for a program.

The source is Acorn's *ACW 443 Service Manual* (0420,001, Issue 1, January 1987),
read by Beebium's developers: its text and its circuit diagram 0118,100/C, "Large
32016 Second Processor", which is in [acw/](acw/) with its caveats. **Nothing here
has been measured on a real board.** The column for the 1 MB Second Processor comes
from Beebium's documents and its emulation, not from that board's circuit diagram.
Confidence is **high** where the diagram and the text agree or the diagram is plain,
and **medium** where one source is clear and nothing confirms it. (*Manual*, read by
*Beebium*'s developers.) [Photographs of two boards](#photographs-of-two-boards)
confirm some points, and show that **boards were set up for 8 MHz as well as 10
MHz**.

Cambridge Chess and the other ports here were run only on the 1 MB board, in
Beebium. Nothing has yet been tried on a Workstation. From release 0.30.0 Beebium
emulates this board too, with the preset `model-b-plus-large-32016-copro`
([../guides/driving-panos-with-beebium.md](../guides/driving-panos-with-beebium.md#the-machine)).

## The differences at a glance

| | 1 MB Second Processor | Workstation board | Confidence |
|---|---|---|---|
| CPU clock | 6 MHz, from a 12 MHz crystal | Designed for 10 MHz, from a 20 MHz crystal; also set up for 8 MHz, from a 16 MHz crystal | High: one board of each is photographed |
| CPU clocks for each 2 MHz host cycle | 3 | 4 at 8 MHz, 5 at 10 MHz | High |
| Wait states | None | None at 8 MHz; one on every bus cycle at 10 MHz, by link MLW1A | High that the link does this; medium for MLW1A on the 10 MHz board, whose shunt's position can't be read. The manual: "Link if Xtal is > 16Mhz" |
| RAM | 128 KB to 1 MB | 512 KB to 4 MB, in 512 KB steps; 4 MB as sold | High; both boards photographed have all 128 chips |
| Where RAM appears | Repeated through the bottom 8 MB, 000000 to 7FFFFF | Once, 000000 to 3FFFFF | High |
| 400000 to EFFFFF | RAM, then devices, again | Nothing | High |
| Devices | Repeated through the top 8 MB | Only in the top 1 MB: ROM at F00000, links at F90000, Tube at FFFFF0 | High |
| ROM while booting | Only where A19 is low | At every address | High |
| Configuration bits driven | 2 | 8 | High |
| Interrupt acknowledge and end-of-interrupt cycles | Don't select the Tube | Select it, and read register 1's status | High |
| Refresh interval | 64 clocks | 64 clocks, link S12 at B | High for the 10 MHz board, medium for the 8 MHz one |
| FPU, MMU | NS32081 fitted, no MMU | The same, with an empty socket for the MMU | High: the 10 MHz board's socket is empty |
| Pandora | V2.00 | The same part numbers | High; both boards' EPROMs are labelled 2.00 |

## What a program would notice

- **It runs faster, by an amount that depends on the board.** A bus cycle takes 4
  clocks of 167 ns, 667 ns, on the 1 MB board. At 8 MHz with no wait states it is 4
  clocks of 125 ns, 500 ns; at 10 MHz with one wait state, 5 clocks of 100 ns, also
  500 ns. So memory traffic gains about a third on either, and work in registers
  gains 8/6 or 10/6. The Tube, and so every byte of file and screen I/O
  ([../panos/speed.md](../panos/speed.md)), is paced by the BBC Micro's side and
  should gain little. These are estimates from the table, not measurements.
- **Memory doesn't repeat.** On the 1 MB board an address past the end of RAM finds
  RAM again, so a stray pointer reads or damages real data. On the Workstation, above
  4 MB a write is lost and a read finds nothing driving the bus. A program that
  works by accident on one board can fail on the other.
- **The configuration byte has eight bits.** Links S1 to S8 are read at F90000; each
  has a pull-up, so an open link reads 1, and **a fitted link means the part is
  absent**. S1 (bit 0) fitted means no FPU, S2 (bit 1) fitted no MMU; S3 to S8 are
  reserved. The manual's rule gives FD for a board with an FPU and no MMU, but
  neither board photographed shows a shunt on S1 to S8, so both would read FF.
  That they were built so is likelier than that both lost their shunts (medium). Pandora V2.00 never reads the links, so only
  software that does would notice.
- **ADFS 1.30, which the Workstation shipped with, was lossless on this board in
  emulation**, at 8 and at 10 MHz, though it loses data on the 6 MHz Second Processor
  ([../filing-systems/adfs.md](../filing-systems/adfs.md#on-the-workstations-8-and-10-mhz-board-130-is-lossless-in-emulation)).
- **Pandora's banner** gives the size it found: the manual shows
  `PANDORA 32000 2.00           4096 KB`.

## The memory map after booting

| Address | Device |
|---|---|
| 000000 to 3FFFFF | RAM |
| 400000 to EFFFFF | Nothing (the manual reserves 400000 to 7FFFFF for more RAM, and 800000 to EFFFFF for I/O) |
| F00000 to F0FFFF, and F80000 to F8FFFF | Pandora ROM, its 32 KB repeated |
| F10000 to F1FFFF, and F90000 to F9FFFF | Configuration links |
| F70000 to F7FFFF, and FF0000 to FFFFFF | Tube, its sixteen bytes repeated |

The top megabyte is decoded by IC7, a 74LS138, enabled only when A20 to A23 are all
high, with A16 to A18 choosing the device. A19 isn't decoded, so each device appears
twice. The manual gives the ROM as F00000 to F3FFFF, but the diagram selects it only
to F0FFFF; as Pandora is 32 KB, nothing should depend on the difference.

## The RAM

- 128 chips of 256K by 1, 150 ns, in eight banks of sixteen, 512 KB each, chosen by
  A19 to A21. No parity.
- Production machines had 4 MB. The sockets fill in 512 KB steps, and the memory
  test offers eight sizes from 0.5 to 4 MB.
- There is no way to more than 4 MB: every socket and every CAS line is used, and
  there is no expansion connector.
- An empty bank below 4 MB reads as all ones or all zeros in each byte, depending on
  links to pull-up resistors whose setting isn't stated.

## Photographs of two boards

### A 10 MHz board, at Chris's Acorns

The best photograph of a loose board, at [Chris's Acorns](https://chrisacorns.computinghistory.org.uk/8bit_Upgrades/Acorn_Large320162ndprocA_HR.jpg),
has the silk screen "LARGE 32016 2ND PROCESSOR". It is 1318 by 919 pixels. It
shows:

- **a 20 MHz crystal**, marked "20MHz AEL 4022", so the CPU runs at 10 MHz;
- **the MMU's socket, IC16, fitted and empty**: 48 contacts with the board's tracks
  showing through;
- **all 128 memory chips**, so 4 MB;
- **one EPROM labelled "PANDORA 2.00 H"**, the high half of Pandora V2.00;
- the CPU, and two gold-lidded ceramic chips at what look like IC2 and IC32, the FPU
  and the TCU;
- a smaller socket beside the CPU that looks empty, which fits IC182, the PROM
  needed only with early MMUs; its label can't be read.

Its links' shunts are a few pixels across:

- **S12**, marked A B C (upside down in the photograph), at the bottom edge beside
  IC33, has its shunt at **B**: 64 clocks, as the text and the diagram suggest. Two
  separate readings agree.
- **S1 to S8**, the red two-column header at the bottom, left of a blue resistor
  pack, has no shunt that can be seen, so the byte would read FF.
- **MLW1** has a shunt, in a position that can't be read. As the manual wants none at
  MLW1B, it is probably at MLW1A, the wait state a 20 MHz crystal needs.

The positions of S14 to S16 can't be read, and nor can the chips' revisions.

### An 8 MHz board, at the Centre for Computing History

[cpu-ns32k.net](https://www.cpu-ns32k.net/Acorn.html) has photographs of the
Workstation at the Centre for Computing History in Cambridge, taken in 2016
(figures 10 and 11). Its author writes that the ACW's 32016 "was limited to 8 MHz
instead of the possible 10 MHz", and guesses at cost, heat, or the difficulty of
driving 128 DRAMs at 10 MHz. The close-up of the processor's end shows:

- **a crystal marked "16.000 MHZ"**, so the CPU runs at 8 MHz;
- a label "TESTED", dated 25/9/85, and "SERIAL NO. PP 042";
- EPROMs labelled "2.00 HI" and "2.00 LO", on 27128s;
- heat sinks on the CPU, FPU and TCU.

Beebium's developers also read: no shunt on MLW1, so no wait states, as the
manual's rule wants for a crystal of 16 MHz; no shunt on S1 to S8; and S12 with C
open and B the best fit (medium).

So both clocks follow the manual's rule for MLW1.

**Nothing shows that the board was capped at 8 MHz.** The manual says the design
runs at 10 MHz, with 150 ns memory and a single wait state (PDF page 89), and its
link notes cover both crystals: MLW1A "if Xtal is > 16Mhz", and a refresh setting
given "at 8 Mhtz" (page 99). So 8 MHz looks like a setting of the same board, and in
principle a 16 MHz board could be set up for 10 MHz with a 20 MHz crystal and the
shunt at MLW1A, provided its CPU, FPU and TCU are 10 MHz parts. The 8 MHz board's
heat sinks hide its chips' markings, so whether they are isn't known; the parts list
names 10 MHz parts. Whether 8 MHz boards were the earlier ones, as the date and the
serial number might suggest, isn't known either. (Read
from the photographs; *Manual* for what each part is.)

## Still unknown

A sharper photograph of a board, or loop timings from a working machine, would
settle these:

1. Whether every board had S12 at B.
2. Where MLW1's shunt is on the 10 MHz board.
3. Whether S1 to S8 left the factory empty, or with S2 fitted as the manual's rule
   suggests.
4. The revisions of the CPU and FPU.
5. Which machines had 8 MHz boards and which 10 MHz, whether the change came with
   a date or a serial number, and whether the 8 MHz boards have 10 MHz chips. The lead to the 8 MHz board came from fesh0r, on
   [Stardot](https://stardot.org.uk/forums/viewtopic.php?p=500461#p500461).

Beebium's own note, `docs/discussion/acw-32016-board.md` in its source, has the full
evidence for each point: refresh, the clock pause, interrupts and reset, with
references to the manual's pages and the parts on the diagram.
