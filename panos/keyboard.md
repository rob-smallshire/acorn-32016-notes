# The keyboard from C under Panos

What a C program can do with the keyboard under Panos 1.40, beyond the line input
of `getchar()`. Measured by the CambZ project with its probe
[`keys.c`](../probes/cambz/keys.c), on Beebium
at speed 10, and used by CambZ for the Z-machine's input.

## Lines

`getchar()` waits for a whole line, which Panos echoes and lets the user edit, COPY
included. Echoed text goes wherever the cursor is, so a program that draws should
put the line in a text window (VDU 28) of its own
([screen.md](screen.md)).

## Single keys

**Use the host's OSBYTE 129** to read single keys, without echo and without RETURN.
`getchar()` from the ordinary keyboard still works after it.

- **The host's OSBYTE 129**, which is BBC BASIC's `INKEY`, through Panos's
  `OSByte` ([calling-panos-from-c.md](calling-panos-from-c.md)). It reads a key,
  waiting at most a given number of centiseconds, and it is the only way found to
  wait for a key with a time limit.
- **The device `rawkb:`**, opened with `fopen` and read with `getc`, gives keys
  untranslated and unechoed, but **may not give them until RETURN** is pressed. It
  cannot time out. See [below](#rawkb-may-wait-for-return).

```c
extern int OSByte() asm;
unsigned int r1, r2; int cbit;
OSByte(&r1, &r2, &cbit, 129, cs & 255, cs >> 8);
if (r2 == 0) key = r1;             /* else no key came within cs centiseconds */
```

## What was measured

| Test | Call | Result |
|---|---|---|
| Keys waiting | `OSByte(..., 128, 255, 0)` | `r1` is the number of keys in the keyboard buffer: 1 after one key was typed, 2 after two |
| Read a key | `OSByte(..., 129, cs & 255, cs >> 8)` | A key: `r1` is its code and `r2` is 0. No key within `cs` centiseconds: `r2` is 255. A time limit of 100 took 100 cs by `BinaryTime`. Keys typed before the call are returned at once |
| Cursor keys as codes | `OSByte(..., 4, 1, 0)`, then 129 | left 136, right 137, down 138, up 139, COPY 135, as on a BBC Micro. `OSByte(..., 4, 0, 0)` restores editing |
| Function keys as codes | `OSByte(..., 225, 128, 0)`, then 129 | f0 128, f1 129, and so on. `OSByte(..., 225, 1, 0)` restores them |
| ESCAPE as a key | `OSByte(..., 229, 1, 0)`, then 129 | ESCAPE gave 27, and the program went on. `OSByte(..., 229, 0, 0)` restores it |
| `rawkb:` | `fopen("rawkb:","r")`, `getc` | `x`, `y` and RETURN gave 120, 121 and 13. Nothing was echoed. The three keys were typed together, so this doesn't show whether each came before RETURN |
| `getchar()` afterwards | | "hello" and RETURN gave 5 characters and 10, echoed |

With `225, 128`, f8 and f9 give 136 and 137, the same codes as the left and right
cursor keys. CambZ uses `225, 192` instead, so that f0 to f9 give 192 to 201.

### `rawkb:` may wait for RETURN

CambZ's probe typed `x`, `y` and RETURN together, so how long each `getc` took
couldn't show whether `rawkb:` waits for RETURN. A later test says it does, at least
with PCC's library. In the MicroPython port, built with PCC and linked with
`PanosLib:pcc,panos,c,pas`, `getc` on `fopen("rawkb:","r")` returned nothing until
RETURN was pressed, and then gave the keys typed before it, one for each `getc`.
`setvbuf(stream, NULL, _IONBF, 0)` changed nothing. A program read a key, started a
sound with OSWORD 7, and read another; after `x` and 3 emulated seconds there was no
sound, and after RETURN the sound began.

PCC's library has streams of its own, so this doesn't settle what Acorn's library
does. Neither has been tried with keys typed one at a time. Measured on Panos 1.40 in
Beebium 0.30.0, on the 6 MHz and the Workstation's boards. (panos-micropython.)

**Way round:** read single keys with OSBYTE 129, as CambZ does, and as the port now
does, with OSBYTE `229, 1` only while it waits, so that ESCAPE comes back as a key.
([issue 38](https://github.com/rob-smallshire/acorn-32016-notes/issues/38))

## ESCAPE

**Unless OSBYTE `229, 1` has made it a key, ESCAPE ends the program**, even while
it waits in OSBYTE 129: no 27 comes back. Panos prints

```
+++ Fatal event: Escape
+++ Detected by module Event
```

and returns to its prompt **without tidying up**: a text window, and OSBYTE 4 and
225, stay as the program set them. The message is the default handler of Panos's
event 6. A program can install its own with `DeclareEventHandler` in module
Handler (*Panos Programmer's Reference Manual*, chapter 12), found by Beebium's
developers but not tried; call `SetEventStatus` for the event first, as a new
program's status words are not set ([library-faults.md](library-faults.md), drdpj). CambZ makes ESCAPE an ordinary key with `229, 1` while it
runs, and restores it at exit.

Two more effects of ESCAPE, found by decompiling Panos and not yet tried from C
([library-faults.md](library-faults.md), drdpj): it leaves a console stream that
can't be read again, as CTRL-D does, so close it and open another; and ESCAPE while
Panos's console driver reads a line leaves the host's OSBYTE 3 at 4, printer off.

**A program that changes OSBYTE 4, 225 or 229 must restore them before it ends**,
or Panos's own line editor and ESCAPE will behave differently after it.

## Not yet measured

- ESCAPE while reading `rawkb:`.
- Whether `OS_RDCH` (SVC 5, *Panos Technical Reference* 2.1.6) has a name C can call.
