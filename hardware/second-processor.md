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
Whether these are within the chips' limits hasn't been checked against their
datasheets, and no board at 6 MHz has been measured to compare.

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
