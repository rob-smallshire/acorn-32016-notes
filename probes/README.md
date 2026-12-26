# Probes

Small programs that each test something about Acorn's C compiler, its library or
the machine. Each is written in the C that cc 1.6 accepts, so that it can be
compiled both on Panos and on a modern machine (`cc -std=gnu89 -funsigned-char`),
and the two outputs compared. How to compile and run one on Beebium is in
[../guides/driving-panos-with-beebium.md](../guides/driving-panos-with-beebium.md).

Those at the top level came from the Cambridge Chess port, those in `cambz/` from
the CambZ project.

| Probe | What it tests | Notes |
|---|---|---|
| `probe1.c` | a first survey: structures, `short` and `unsigned short`, argument passing, `OSWord` and `OSByte` | [../languages/c/language-and-library.md](../languages/c/language-and-library.md) |
| `probe2.c` | reading the clock with `BinaryTime` | [../panos/calling-panos-from-c.md](../panos/calling-panos-from-c.md) |
| `probe3.c` | `unsigned short` as arguments, in switches and as values. It prints its comparisons, so it misses the fault in conditions | [../languages/c/compiler-faults.md](../languages/c/compiler-faults.md) |
| `probe4.c` | control characters through standard output, `argv`, and line input | [../languages/c/language-and-library.md](../languages/c/language-and-library.md) |
| `probe5.c` | `rawvdu:`, calls with fewer arguments than declared, and the cost of `BinaryTime` | [../languages/c/language-and-library.md](../languages/c/language-and-library.md) |
| `probe6.c` | VDU 23 and PLOT in MODE 0, and their speed | [../panos/screen.md](../panos/screen.md) |
| `probe7.c` | redefining all of characters 128 to 255 without harm to 32 to 126 | [../panos/screen.md](../panos/screen.md) |
| `cambz/keys.c` | single keys: OSBYTE 128 and 129, cursor and function keys, `rawkb:`, ESCAPE as a key, and `getchar` after them. Each test prints `Tn ready>` and waits for a driver to press keys, as [`../tools/press.py`](../tools/press.py) can | [../panos/keyboard.md](../panos/keyboard.md) |
| `cambz/narrow.c` | narrowing casts as conditions, as values, assigned and in arithmetic; it prints what each should give, then what it gives | [../languages/c/compiler-faults.md](../languages/c/compiler-faults.md) |
| `manual/` | one program for each statement of the *32000 C Reference Manual* checked | [../languages/c/manual-errata.md](../languages/c/manual-errata.md) |

The programs in `manual/` are one or two lines each, named for what they test:
`asserh.c` and `asserth.c` the two spellings of the assert header, `setjh.c` and
`errnoh.c` the others, `enum.c`, `proto.c`, `sizedim.c` and `spaceop.c` constructs
the manual forbids, `starg.c` and `stret.c` structures as arguments and results,
`funptr.c` an initialised function pointer, `powf.c` and `tanf.c` the
mathematical functions, `fwidth.c` `getenv` and `printf`'s conversions, `swint.c`
a switch on a cast `unsigned short` and a right shift of a negative number, and
`unsch.c` an `unsigned char` argument.
