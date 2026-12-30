# Speed: what the Tube costs, and how to time a program

The 32016 has no disc and no screen of its own. Every file operation and every
character on the screen is a call to the BBC Micro's MOS, sent across the Tube and
carried out by its 2 MHz 6502. How much a program asks of the 6502, and in how many
calls, decides its speed far more than anything it does on the 32016. Acorn C's
standard library does not take that into account, and Panos's own library does.

Measured by the CambZ project at a real machine's speed on Beebium, on a machine
whose output was not being copied to the serial port (see the last section).

## Reading files

- **`fread` and `getc` read a DFS file at about 0.9 ms a byte**, 1.1 KB a second:
  12.3 s for a 13.6 KB file. It made no difference whether `fread` was asked for
  one item of the whole length, for single bytes, or for 1 KB at a time. The
  library seems to fetch each byte from the host on its own, with an OSBGET each:
  a guess, not traced.
- **Panos's `LoadFile`** loads the whole file with one OSFILE on the host: 2.7 s
  for the same file, about 5 KB a second, which is the floppy's own speed
  ([calling-panos-from-c.md](calling-panos-from-c.md)).
- `BlockRead` and `SBlockRead` read a block from a stream in one call; not yet
  tried.

So read files whole with `LoadFile`, not with stdio. For example, CambZ's
Adventure, 66 KB read with `fread` in blocks of 512 bytes, takes about 18 s to
load, which `LoadFile` could make about 13.

## Writing to the screen

- **Output to the screen is one OSWRCH a byte**, however it is written: `putc`,
  `fwrite` of a large block, or Panos's own stream calls.
- The 6502 spends about 0.1 ms on each byte of VDU codes, and more on one that
  prints a character in MODE 0 (*Beebium*).
- The two processors do not overlap: the host sits idle while the 32016 works out
  the next bytes. **Work out large output first and send it in one go.** CambZ's
  title, 24 KB of VDU codes stored compressed, took 17.5 s to draw while it was
  expanded and sent a byte at a time, `fwrite` in 1 KB blocks being no faster, and
  4.8 s when it was expanded in memory first and sent with one `fwrite`.
- Characters are far faster than plotting, and sending only what changed matters
  ([screen.md](screen.md)).
- Ordinary text, a few hundred bytes at a time, shows none of this.

## The 32016

- Cambridge Chess searches 30 to 100 positions a second.
- Compiling and linking its 117 KB program takes under 10 minutes from a hard disc
  at real speed, and 17 minutes from an Econet file server.
- Calling `BinaryTime` takes about 1.7 ms.
- Acorn's `calloc` clears memory at about 12 µs a byte, and its `strlen`, `strcpy`
  and `strcmp` are two to four times slower than the 32016's string instructions
  ([../languages/c/language-and-library.md](../languages/c/language-and-library.md#calloc-and-the-string-functions-are-slow)).

A program's defaults may need changing for the machine: Cambridge Chess needed a
response time of 30 seconds, where the original's default was 400.

## Timing a program

- **Beebium's timing can be trusted**: a depth-3 search by Cambridge Chess took
  23.73 s on Beebium at real speed and 23.28 s on a real BBC Master with a 32016.
- **Time on a machine whose output is not copied to the serial port.** Beebium's
  console reads a program's output from the MOS's serial copy (`*FX3`), at 19200
  baud: about 0.5 ms a byte, against the 0.2 ms the machine alone takes for a VDU
  byte. Every byte of a VDU sequence waits for the line too. That doubled CambZ's
  first figure for its title, and made Cambridge Chess's drawing of characters
  more than five times slower. Start the machine with the server and press keys with the Python
  client instead
  ([../guides/driving-panos-with-beebium.md](../guides/driving-panos-with-beebium.md)).
- **Time with the machine's own clock**, `BinaryTime`, or at least in emulated
  time. Beebium can run ten times faster than a real machine, so time measured on
  the host is meaningless unless the speed is 1.
