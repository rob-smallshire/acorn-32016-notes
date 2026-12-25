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
*Beebium*'s developers.) A [photograph of one board](#a-photograph-of-a-board)
confirms some points.

Cambridge Chess and the other ports here were run only on the 1 MB board, in
Beebium. Nothing has yet been tried on a Workstation.

## The differences at a glance

| | 1 MB Second Processor | Workstation board | Confidence |
|---|---|---|---|
| CPU clock | 6 MHz, from a 12 MHz crystal | 10 MHz, from a 20 MHz crystal | High; the photograph shows the 20 MHz crystal |
| CPU clocks for each 2 MHz host cycle | 3 | 5 | High |
| Wait states | None | One on every bus cycle, if link MLW1A is fitted | High that the link does this; medium that it is fitted, as the photograph shows a shunt at MLW1 and the manual wants none at MLW1B |
| RAM | 128 KB to 1 MB | 512 KB to 4 MB, in 512 KB steps; 4 MB as sold | High; the board photographed has all 128 chips |
| Where RAM appears | Repeated through the bottom 8 MB, 000000 to 7FFFFF | Once, 000000 to 3FFFFF | High |
| 400000 to EFFFFF | RAM, then devices, again | Nothing | High |
| Devices | Repeated through the top 8 MB | Only in the top 1 MB: ROM at F00000, links at F90000, Tube at FFFFF0 | High |
| ROM while booting | Only where A19 is low | At every address | High |
| Configuration bits driven | 2 | 8 | High |
| Interrupt acknowledge and end-of-interrupt cycles | Don't select the Tube | Select it, and read register 1's status | High |
| Refresh interval | 64 clocks | 64 clocks, link S12 at B | High for the board photographed: its shunt is at B, as the diagram and the text suggest |
| FPU, MMU | NS32081 fitted, no MMU | The same, with an empty socket for the MMU | High: the photograph shows the socket empty |
| Pandora | V2.00 | The same part numbers | High; a ROM in the photograph is labelled "PANDORA 2.00 H" |

## What a program would notice

- **It runs faster, but not by 10/6.** Each bus cycle probably takes 5 clocks of
  100 ns, 500 ns, against 4 clocks of 167 ns, 667 ns, on the 1 MB board. Work in
  registers should gain the whole 10/6, and memory traffic about a third. The Tube,
  and so every byte of file and screen I/O ([../panos/speed.md](../panos/speed.md)),
  is paced by the BBC Micro's side and should gain little. These are estimates from
  the table, not measurements.
- **Memory doesn't repeat.** On the 1 MB board an address past the end of RAM finds
  RAM again, so a stray pointer reads or damages real data. On the Workstation, above
  4 MB a write is lost and a read finds nothing driving the bus. A program that
  works by accident on one board can fail on the other.
- **The configuration byte has eight bits.** Links S1 to S8 are read at F90000; each
  has a pull-up, so an open link reads 1, and **a fitted link means the part is
  absent**. S1 (bit 0) fitted means no FPU, S2 (bit 1) fitted no MMU; S3 to S8 are
  reserved. The manual's rule gives FD for a board with an FPU and no MMU, but the
  board photographed has no shunts on S1 to S8, so would read FF. Its shunts may
  have been lost since it was made. Pandora V2.00 never reads the links, so only
  software that does would notice.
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

## A photograph of a board

The best photograph found, at [Chris's Acorns](https://chrisacorns.computinghistory.org.uk/8bit_Upgrades/Acorn_Large320162ndprocA_HR.jpg), is of a board with the silk
screen "LARGE 32016 2ND PROCESSOR". It is 1318 by 919 pixels. It shows:

- **a 20 MHz crystal**, marked "20MHz AEL 4022", so the CPU runs at 10 MHz;
- **the MMU's socket, IC16, fitted and empty**: 48 contacts with the board's tracks
  showing through;
- **all 128 memory chips**, so 4 MB;
- **one EPROM labelled "PANDORA 2.00 H"**, the high half of Pandora V2.00;
- the CPU, and two gold-lidded ceramic chips at what look like IC2 and IC32, the FPU
  and the TCU;
- a smaller socket beside the CPU that looks empty, which fits IC182, the PROM
  needed only with early MMUs; its label can't be read.

The links are harder, as their shunts are a few pixels across. Beebium's
developers, enlarging it further, read them so:

- **S12**, marked A B C (upside down in the photograph), at the bottom edge beside
  IC33, has its shunt at **B**: 64 clocks, as the text and the diagram suggest. Two
  separate readings agree.
- **S1 to S8**, the red two-column header at the bottom, left of a blue resistor
  pack, has no shunt that can be seen, so the byte would read FF.
- **MLW1** has a shunt, in a position that can't be read. As the manual wants none at
  MLW1B, it is probably at MLW1A.

The positions of S14 to S16 can't be read, and nor can the chips' revisions. (Read
from the photograph; *Manual* for what each part is.)

## Still unknown

A sharper photograph of a board, or loop timings from a working machine, would
settle these:

1. Whether every board had S12 at B, as the one photographed does.
2. Whether every board had MLW1A, the wait state on every cycle.
3. Whether S1 to S8 left the factory empty, or with S2 fitted as the manual's rule
   suggests.
4. The revisions of the CPU and FPU.
5. Whether all boards were 10 MHz. The manual mentions 8 MHz and a 16 MHz crystal in
   two link notes, and the Workstation at the Centre for Computing History is
   reported to be 8 MHz (fesh0r, on
   [Stardot](https://stardot.org.uk/forums/viewtopic.php?p=500461#p500461), citing
   [cpu-ns32k.net](https://www.cpu-ns32k.net/Acorn.html)).

Beebium's own note, `docs/discussion/acw-32016-board.md` in its source, has the full
evidence for each point: refresh, the clock pause, interrupts and reset, with
references to the manual's pages and the parts on the diagram.
