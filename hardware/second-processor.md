# The 32016 Second Processor

Acorn's 32016 Second Processor for the BBC Micro, the small "cheese wedge" box
that everything else in these notes was run on, in Beebium's emulation. The
Cambridge Workstation's larger board is in [workstation-board.md](workstation-board.md).

## Its clock

The board was sold at 6 MHz, and Beebium's `--tube-32016` runs it at that. One real
board, Rob Smallshire's, is probably 10 MHz: it has an NS32016D-10 (revision R, date
code 8628), an NS32081D-10, an NS32201D-10 (its timing controller), a 20 MHz crystal
and RAM of speed -15, with link LK13 open and LK4 closed. Its clock hasn't been
measured. Its own EPROMs, HN4827128G-25 dated 8434, hold Pandora 0.61. Whether Acorn
sold such boards, or this one was changed, isn't known. (econet-boot.)

### How hot its chips run

Rob Smallshire measured that board's chips with an infrared thermometer, on the
package near the gold cap for the ceramic ones, with the board idle at Panos's `->`
prompt in a room at 20.5 °C. First with the case's lid off, after an hour, each
figure ±1 °C over five readings; then after 30 minutes with the lid on, one reading
each, the lid being put back for a minute between chips:

| Chip | Package | Lid off | Lid on | Rise |
|---|---|---|---|---|
| NS32201D-10, the timing controller | ceramic | **59 °C** | **61 °C** | 2 °C |
| NS32081D-10, the floating-point unit | ceramic | 46 °C | 54 °C | 8 °C |
| Ferranti Tube ULA | plastic DIP | 46 °C | 54 °C | 8 °C |
| NS32016D-10, the CPU | ceramic | 41 °C | 50 °C | 9 °C |
| TMS4256-15NL, the RAM | plastic | 39 °C | 44 °C | 5 °C |
| the inside of the lid | plastic | | 33 °C | |

The air inside the case is at least 33 °C, the lid's temperature, and probably
more, as the lid is cooled by the room. The timing controller is the hottest both
ways, though it rose least; whether it had settled, in 30 minutes, isn't known.
No board at 6 MHz has been measured to compare.

**They are well within National's limits**, which are for the air around each chip,
not for its package. All three National chips are rated for an ambient temperature
(TA) of 0 to 70 °C, and the air in the case is nearer 33 °C. None of their datasheets
gives a limit for the package's surface, which is what was measured.

| Chip | Operating range | Power | Source |
|---|---|---|---|
| NS32016-10 | TA 0 to 70 °C; "temperature under bias" 0 to 70 °C | 1.5 W at most; supply current 200 mA typical, 300 mA at most | "NS32016-10 High-Performance Microprocessor", preliminary, undated, in National's 1988 Series 32000 databook, section 4.2, page 2-409 |
| NS32081-10 | the same | 1.5 W at most; 200 mA typical, 300 mA at most | "NS32081-10/NS32081-15 Floating-Point Unit", National, July 1988, sections 4.2 and 4.3 |
| NS32201-10 | TA 0 to 70 °C | 3,030 mW in free air at 25 °C for the ceramic package, falling by 20.2 mW for each °C, to 2,121 mW at 70 °C; 180 mA typical, 260 mA at most, from the 1984 databook | "NS32201-6/NS32201-8/NS32201-10 Timing Control Unit", National's 1986 Series 32000 databook, section 2.2, page 4-40; the same in the 1984 databook |

The `D` in each part number is the ceramic package. The storage range is -65 to
150 °C for all three. The datasheets give no thermal resistance, but the NS32201's
rate of derating implies about 50 °C/W from its chip to the air: that is worked out
here, not stated. No datasheet has been found for the TMS4256 or the Tube ULA. RAM of
that kind was usually rated 0 to 70 °C ambient, but that is unchecked. The
datasheets were read by the ns32k-research project.

For the whole machine, the Cambridge Workstation's service manual gives an operating
range of 0 to 37 °C (*Manual*). The Second Processor's service manual says only not to
use it in extreme heat or block its ventilation (*Manual*).

## How much memory

The board was sold with 1 MB, and has been described with 256 KB. Beebium offers
128 KB, 256 KB, 512 KB and 1 MB, the sizes its developers took the board to allow.
Pandora's banner gives the size it found.

**640 KB has been seen too.** A Stardot member, fordp, remembers a 32016 Second
Processor with 640 KB: a prototype, whose memory "was in no way standard"
([post](https://stardot.org.uk/forums/viewtopic.php?p=500341#p500341)). Of two
machines with different amounts of memory, chips were swapped until each had 640
KB. He explains it as "256K chips in the lower bank and 64K chips in the upper bank"
([post](https://stardot.org.uk/forums/viewtopic.php?p=500363#p500363)).

[cpu-ns32k.net](https://www.cpu-ns32k.net/Acorn.html) has a photograph of what is
probably the same board, credited to fordp (figure 5): "a prototyp of the 32016
Second Processor", whose "upper row of DRAM chips uses 256-kbit devices from Hitachi
and the lower row uses 64-kbit devices from Fujitsu", 640 KB in all.

The arithmetic fits a board of two banks of sixteen chips by one bit: sixteen 256K
chips make 512 KB, and sixteen 64K chips 128 KB, so 640 KB in all; two banks of 64K
chips make 256 KB, and two of 256K chips 1 MB. Where the smaller bank would appear,
and whether it would repeat, hasn't been worked out from the board's circuit
diagram, and nothing here has been tried. (From memory on Stardot, and a
photograph.)
