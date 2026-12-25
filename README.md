# Notes on the Acorn 32016 Second Processor

Notes on the software of Acorn's 32016 Second Processor for the BBC Micro: the
Panos operating system, the Acorn C compiler, the Modula-2 and Pascal compilers,
and in time the other programs. They record the faults, shortcomings and quirks
found while porting programs to Panos, each with a way round it, and the methods
and tools that made the ports, so that the next porter need not find them again.

## What was measured, and on what

Unless an entry says otherwise, it was measured on **Panos 1.40** and Acorn's C
compiler, which calls itself **"cc version 1.6"**, running on the emulation of the
32016 Second Processor in [Beebium](https://pypi.org/project/beebium/) 0.27
(preset `model-b-plus-32016-copro`). Nothing has yet been tried on a real machine,
though one timing was compared with a real Master and a 32016 and agreed within 2%.

Each finding says where it came from:

- unmarked: measured by the [Cambridge Chess](https://github.com/rob-smallshire/cambridge-chess)
  port, with the programs in [`probes/`](probes/);
- **(CambZ)**: measured by the [CambZ](https://github.com/rob-smallshire/cambz) project, a port of the InfoTaskForce Z-machine
  interpreter to Panos;
- ***Beebium***: found by Beebium's developers, usually by reading the generated code
  or tracing in the emulator's coprocessor debugger;
- **(ns32k-probe)**: found by the [ns32k-probe](https://github.com/rob-smallshire/ns32k-probe) project with its
  programs, on Beebium 0.28.1 unless the entry says otherwise;
- **(panos-pcc)**: found by the [panos-pcc-ns32k](https://github.com/rob-smallshire/panos-pcc-ns32k)
  project, which is retargeting the Portable C Compiler to Panos, on Panos 1.40 in
  Beebium;
- **(drdpj)**: found by [drdpj](https://github.com/drdpj): in Panos, mostly by
  decompiling Panos 1.40 and calling its code in Beebium's emulated 32016, not yet
  tried from C; in the compilers, by running programs on Panos 1.40 in Beebium, or
  by reading the compilers' code. None yet on a real machine;
- ***Manual***: taken from Acorn's manuals and not tested.

## The faults most likely to bite

In the order a port is likely to meet them:

1. **An `unsigned short` of `0x8000` or more is taken as negative** when passed as an
   argument, switched on, compared in a condition or returned as an `int`. Wrong
   answers, no warning. [c/compiler-faults.md](c/compiler-faults.md)
2. **A narrowing cast does nothing**: `(unsigned char)256` is 256.
   [c/compiler-faults.md](c/compiler-faults.md)
3. **The compiler hangs on a cast in an array dimension or a case label**, and its
   second pass fails on a handful of ordinary constructs.
   [c/compiler-faults.md](c/compiler-faults.md)
4. **The linker ignores case**, and Panos's library has many names: `expand`, `stop`
   and `name` clash with Panos's own. [c/compiling-and-linking.md](c/compiling-and-linking.md)
5. **Large source files exhaust the compiler's memory**: keep modules to about 20 KB.
   [c/compiler-faults.md](c/compiler-faults.md)
6. **Run from a command file, `fopen` of a disc file fails** or Panos panics. With
   a `.key` line, the C library writes a zero into Panos's code before `main`.
   [panos/commands.md](panos/commands.md)
7. **Floppies are DFS**: seven-character names, one letter for each file type, 31
   files. [panos/files.md](panos/files.md)
8. **Every byte of file and screen I/O crosses the Tube**, and Acorn's stdio reads a
   file a byte at a time. [panos/speed.md](panos/speed.md)
9. **An ordinary ADFS loses the end of a file** loaded into the 6 MHz 32016, and can hang saving
   to a hard disc: use ADFS 1.40. [panos/adfs.md](panos/adfs.md)
10. **Panos 1.40 accepts no year after 1999**, and a Master starts it in 1926: set
    the date to the 1980s or 1990s before making files. [panos/files.md](panos/files.md#dates)
11. **A global array of records can get too little room**, and storing in its last
    elements changes the next variable, when the record's size isn't a multiple of 4.
    [c/compiler-faults.md](c/compiler-faults.md#a-global-array-of-records-can-get-too-little-room)
12. **`free(NULL)` damages the heap**, and the next `malloc` hangs; so does
    `realloc(NULL, n)`. [c/language-and-library.md](c/language-and-library.md#malloc-free-and-realloc)

## Contents

### Acorn C

- [c/compiler-faults.md](c/compiler-faults.md): faults of cc 1.6 that give wrong
  code, and constructs that stop it, with the rewrites that avoid them.
- [c/language-and-library.md](c/language-and-library.md): the dialect and the
  library as they are, quirks included.
- [c/calling-convention.md](c/calling-convention.md): how cc 1.6 passes arguments
  and results, for mixing C with other code: the caller removes the arguments,
  unlike in Acorn's standard (panos-pcc).
- [c/compiling-and-linking.md](c/compiling-and-linking.md): `cc` and `link`, name
  clashes, modules, where headers are looked for.
- [c/manual-errata.md](c/manual-errata.md): where the *32000 C Reference Manual*
  and the compiler disagree.

### Panos

- [panos/commands.md](panos/commands.md): the commands a build needs, command
  files, result codes, and what goes wrong in a command file.
- [panos/files.md](panos/files.md): file names on DFS, ADFS and Econet, DFS
  floppies, dates, and how Panos reaches a filing system.
- [panos/calling-panos-from-c.md](panos/calling-panos-from-c.md): Panos's own
  procedures from C: the clock, OSBYTE, loading and saving whole files.
- [panos/library-faults.md](panos/library-faults.md): faults in Panos's own
  procedures: the heap, global strings, error messages, streams, printers, events,
  running and loading programs, reading arguments (drdpj).
- [panos/file-faults.md](panos/file-faults.md): faults in Panos's wildcards,
  directories, streams on files and `store:` (drdpj).
- [panos/keyboard.md](panos/keyboard.md): single keys, cursor and function keys,
  ESCAPE.
- [panos/screen.md](panos/screen.md): VDU codes from C, MODE 0, drawing with
  redefined characters.
- [panos/speed.md](panos/speed.md): what the Tube costs, and how to time a program.
- [panos/adfs.md](panos/adfs.md): why ADFS 1.40, what other versions lose, and how to
  run 1.40 on a Master.
- [panos/adfs-findings.md](panos/adfs-findings.md): the experiments behind it, in full.

### Modula-2

- [modula-2/faults.md](modula-2/faults.md): faults in the compiler `m2c`, which can
  stop on a correct module, and the linker `m2l` (drdpj).

### Pascal

- [pascal/faults.md](pascal/faults.md): faults in Acorn's Pascal compiler, 3.5
  (drdpj).

### Hardware

- [hardware/32016-second-processor.md](hardware/32016-second-processor.md): the
  32016 Second Processor itself, and how much memory it can have, 640 KB included.
- [hardware/acw-32016-board.md](hardware/acw-32016-board.md): how the Cambridge
  Workstation's 4 MB 32016 board differs from the 1 MB Second Processor (*Manual*).
- [hardware/acw/](hardware/acw/): the Workstation's circuit diagrams, from its
  service manual. **Acorn's copyright, not covered by this repository's licences.**

### Guides

- [guides/porting-a-c-program.md](guides/porting-a-c-program.md): the method, step by
  step, as used for Cambridge Chess. Start here.
- [guides/driving-panos-with-beebium.md](guides/driving-panos-with-beebium.md): how
  an agent or a script compiles, runs and photographs programs on an emulated
  machine.
- [guides/discs-and-archives.md](guides/discs-and-archives.md): making DFS floppies
  and an Econet archive on a modern machine with oaknut.

### Tools and probes

- [tools/](tools/): CambZ's tools that find and fix cc 1.6's silent faults in a
  program's source, and press keys and take pictures on Beebium; and ns32k-probe's
  `adfs-tube.py`, which tests ADFS over the Tube on Beebium.
- [probes/](probes/): small programs that each test one thing about the compiler
  or the machine.

## Adding to the notes

Give each finding its symptom (with the exact message, which is what a reader will
search for), a small example, the cause if known, the way round it, and where it was
measured. Write a probe for it if you can. [CHANGELOG.md](CHANGELOG.md) records what
has been added.

## Licence

The writing is under [CC BY 4.0](LICENSE-CC-BY-4.0.txt) and the code under the
MIT License: see [LICENSE](LICENSE). The exception is the circuit diagrams in
[hardware/acw/](hardware/acw/), which are copyright Acorn Computers Limited and
are not covered by either licence.
