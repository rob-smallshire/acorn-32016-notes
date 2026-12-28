# Running code in the host from Panos

A Panos program can read and write the BBC Micro's memory, and run 6502 code of its
own there, through Panos's `OSWord`. Measured by the panos-micropython project, from
MicroPython and from C, on Panos 1.40 in Beebium 0.30.0, preset
`model-b-plus-32016-copro`: a B+ with MOS 2.00, DFS 2.26, ADFS 1.40 and the 6 MHz
32016. Nothing has been tried on a real machine. (panos-micropython.)

## The host's memory: OSWORD 5 and 6

OSWORD 5 reads a byte of the host's memory and OSWORD 6 writes one. The address is 32
bits, with `&FFFF` as its top half for the host's own memory. Thirty-one bytes
written at `&0A00` read back the same.

## Running 6502 code: OSWORD `&E0` and USERV

OSWORD `&E0` reaches the host's USERV, the vector at `&0200`. Under MOS 2.00 it held
`&E40E`, the MOS's default. Pointed at 6502 code in the host, the vector runs that
code with X and Y pointing at the parameter block, and A holding `&E0`.

Panos passes the block of an OSWORD of `&80` and above by the Acorn Tube convention:

- **`block[0]` bytes go to the host, and `block[1]` bytes come back**, both counting
  the two length bytes. With lengths 12 and 6, only the first 6 bytes came back.
- **Bytes not sent keep their old values.** The host's buffer isn't cleared between
  calls, so bytes beyond `block[0]` have the values of the previous call, and come
  back to the caller if `block[1]` asks for them.
- **A length over 128 hangs the machine.** With `block[0]` at 130 the emulated BBC
  locked up. Neither Panos nor the Tube's host code checks the lengths.

**Way round:** keep both lengths to 128 at most, and send every byte the host's code
reads.

The handler used to see this, assembled with BeebAsm at `&0A00`, adds 1 to each byte
after the two lengths, up to the length to send back:

```
ORG &0A00
.start
    CMP #&E0
    BNE done            \ not ours: OSWORD &E1-&FF, or another user call
    STX &70
    STY &71
    LDY #1
    LDA (&70),Y         \ the number of bytes to send back
    STA &72
    LDY #2
.loop
    CPY &72
    BCS done
    LDA (&70),Y
    CLC
    ADC #1
    STA (&70),Y
    INY
    BNE loop
.done
    RTS
.end
```

The MicroPython script that wrote it into the host, pointed USERV at it, called it and
put USERV back is in [issue 40](https://github.com/rob-smallshire/acorn-32016-notes/issues/40).

## How fast

Timed with the host's centisecond clock, OSWORD 1, from MicroPython, so each call
includes the interpreter's own time:

| Method | Rate |
|---|---|
| OSWORD 6, one byte a call | about 27 ms a byte |
| OSWORD `&E0`, 128 bytes to the host | 9 ms a call, about 14 KB a second |
| OSWORD `&E0`, 128 bytes back | 10.5 ms a call, about 12 KB a second |
| OSWORD `&E0`, 128 bytes each way | 12.5 ms a call |

So code in the host, given a block at a time, moves data hundreds of times as fast as
OSWORD 6 does a byte at a time.

## What Panos leaves free in the host

From a C program:

- **OSHWM is `&2500`, and HIMEM `&4000`** in Panos's MODE 3. OSBYTE `&85` gives
  HIMEM `&3000` for MODE 1 and `&8000` for the shadow MODE 129, so a shadow mode
  frees `&2500` to `&7FFF`.
- **Zero page `&70` to `&8F` was untouched** by Panos's own traffic, across a file
  written, read and deleted. So were `&10` to `&6F`, and page `&0C`, which was all
  zero. What changed was `&03` to `&0F` and the MOS's area from `&B0`, parts of pages
  `&02` and `&03`, `&0700` to `&070A` (the Tube's host code), parts of page `&09`,
  and `&0FFB` and `&0FFF`.
- **The B+'s 12 KB of private RAM**, paged in at `&8000` to `&AFFF` by bit 7 of
  ROMSEL (`&FE30`, with the MOS's copy at `&F4`), read as all zero. Nothing under
  Panos seemed to use it.
- **Code in the private RAM can reach the shadow screen.** After `VDU 22,129` from
  Panos, code run from `&A000` read and wrote the shadow screen at `&3000`, and the
  screen showed what was written. Code in main memory, OSWORD 5 included, still saw
  main memory there.

These are from one B+ under MOS 2.00. A Master's memory is laid out differently, and
hasn't been tried.
([issue 40](https://github.com/rob-smallshire/acorn-32016-notes/issues/40))
