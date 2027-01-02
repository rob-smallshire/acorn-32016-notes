# Notes on the Acorn 32016 Second Processor

Notes on the software of Acorn's 32016 Second Processor for the BBC Micro: the
Pandora ROM, the Panos operating system, Acorn's C compiler and PCC for Panos, the
Modula-2 and Pascal compilers, and in time the other programs. They record the faults,
shortcomings and quirks found while porting programs to Panos, each with a way
round it, and the methods and tools that made the ports, so that the next porter
need not find them again.

## What was measured, and on what

Unless an entry says otherwise, it was measured on **Panos 1.40** and Acorn's C
compiler, which calls itself **"cc version 1.6"**, running on the emulation of the
32016 Second Processor in [Beebium](https://pypi.org/project/beebium/) 0.27
(preset `model-b-plus-32016-copro`). A few entries come from real machines, and say
so: ns32k-probe's measurements of a real board's Tube transfers, the starts from
Econet on a real Master (econet-boot), and one timing of Cambridge Chess, which
agreed with Beebium within 2%.

Each finding says where it came from:

- unmarked: measured by the [Cambridge Chess](https://github.com/rob-smallshire/cambridge-chess)
  port, with the programs in [`probes/`](probes/);
- **(CambZ)**: measured by the [CambZ](https://github.com/rob-smallshire/cambz) project, a port of the InfoTaskForce Z-machine
  interpreter to Panos;
- ***Beebium***: found by Beebium's developers, usually by reading the generated code
  or tracing in the emulator's coprocessor debugger;
- **(ns32k-probe)**: found by the [ns32k-probe](https://github.com/rob-smallshire/ns32k-probe) project with its
  programs, on Beebium 0.28.1 unless the entry says otherwise;
- **(panos-pcc)**: found by the [PCC for Panos](https://github.com/rob-smallshire/panos-pcc-ns32k)
  project, which has retargeted the Portable C Compiler to Panos
  ([languages/pcc/pcc.md](languages/pcc/pcc.md)), on Panos 1.40 in Beebium;
- **(panos-micropython)**: found by the
  [panos-micropython](https://github.com/rob-smallshire/panos-micropython) project,
  a port of MicroPython to Panos compiled with PCC, on Panos 1.40 in Beebium;
- **(drdpj)**: found by [drdpj](https://github.com/drdpj): in Panos, mostly by
  decompiling Panos 1.40 and calling its code in Beebium's emulated 32016, not yet
  tried from C; in the compilers, by running programs on Panos 1.40 in Beebium, or
  by reading the compilers' code. None yet on a real machine;
- **(panos-modula2-fixed)**: found by a project fixing Panos 1.40's faults in its
  Modula-2 source, drdpj's [panos-modula2-fixed](https://github.com/drdpj/panos-modula2-fixed),
  by reading that source and in Beebium;
- **(econet-boot)**: found while Rob Smallshire was trying to start Panos from an Econet
  file server, on a real Master 128 and in Beebium;
- ***Manual***: taken from Acorn's manuals and not tested.

## The faults most likely to bite

In the order a port is likely to meet them. Numbers 2, 3, 4, 6 and 12 are faults of
Acorn's C compiler, cc 1.6, not of [PCC for Panos](languages/pcc/pcc.md). PCC's own
library replaces the parts of Acorn's that have the `.key` fault in 7 and the faults
in 14, and is getting its own maths functions for 13.

1. **A Master with ADFS can hang as Panos starts from Econet**, just after the banner,
   as Panos selects ADFS and ADFS reads the disc. On a Master with no disc drives,
   `*FADFS` before `*NET` and `*Panos` cured it, as did `*UNPLUG 13`.
   [filing-systems/econet.md](filing-systems/econet.md#a-master-with-adfs-can-hang-as-panos-starts)
2. **An `unsigned short` of `0x8000` or more is taken as negative** when passed as an
   argument, switched on, compared in a condition or returned as an `int`. Wrong
   answers, no warning. [languages/c/compiler-faults.md](languages/c/compiler-faults.md)
3. **A narrowing cast does nothing**: `(unsigned char)256` is 256.
   [languages/c/compiler-faults.md](languages/c/compiler-faults.md)
4. **The compiler hangs on a cast in an array dimension or a case label**, and its
   second pass fails on a handful of ordinary constructs.
   [languages/c/compiler-faults.md](languages/c/compiler-faults.md)
5. **The linker ignores case**, and Panos's library has many names: `expand`, `stop`
   and `name` clash with Panos's own. [languages/c/compiling-and-linking.md](languages/c/compiling-and-linking.md)
6. **Large source files exhaust the compiler's memory**: keep modules to about 20 KB.
   [languages/c/compiler-faults.md](languages/c/compiler-faults.md)
7. **Run from a command file, `fopen` of a disc file fails** or Panos panics. With
   a `.key` line, the C library writes a zero into Panos's code before `main`.
   [panos/commands.md](panos/commands.md)
8. **Floppies are DFS**: seven-character names, one letter for each file type, 31
   files. [filing-systems/dfs.md](filing-systems/dfs.md)
9. **Every byte of file and screen I/O crosses the Tube**, and Acorn's stdio reads a
   file a byte at a time. [panos/speed.md](panos/speed.md)
10. **An ordinary ADFS loses the end of a file** loaded into the 6 MHz 32016, and can
    hang saving to a hard disc: use ADFS 1.40. [filing-systems/adfs.md](filing-systems/adfs.md)
11. **Panos 1.40 accepts no year after 1999**, and a Master starts it in 1926: set
    the date to the 1980s or 1990s before making files. [panos/dates.md](panos/dates.md)
12. **A global array of records can get too little room**, and storing in its last
    elements changes the next variable, when the record's size isn't a multiple of 4.
    [languages/c/compiler-faults.md](languages/c/compiler-faults.md#a-global-array-of-records-can-get-too-little-room)
13. **`floor` and `ceil` return `int`**, and give 0 if declared `double` without
    Acorn's `math.h`; and `(int) sqrt(4.0)` is 1.
    [languages/c/language-and-library.md](languages/c/language-and-library.md#the-maths-functions)
14. **`free(NULL)` damages the heap**, and the next `malloc` hangs; so does
    `realloc(NULL, n)`. [languages/c/language-and-library.md](languages/c/language-and-library.md#malloc-free-and-realloc)

## Contents

### Hardware

- [hardware/second-processor.md](hardware/second-processor.md): the 6 MHz 32016
  Second Processor, the "cheese wedge", and how much memory it can have, 640 KB
  included.
- [hardware/workstation-board.md](hardware/workstation-board.md): how the Cambridge
  Workstation's 4 MB 32016 board differs from the 1 MB Second Processor (*Manual*).
- [hardware/acw/](hardware/acw/): the Workstation's circuit diagrams, from its
  service manual. **Acorn's copyright, not covered by this repository's licences.**
- [hardware/host.md](hardware/host.md): the host BBC Micro's side: the Tube, the
  host's ROMs, and the Master.

### Pandora

- [pandora/pandora.md](pandora/pandora.md): the 32016's own ROM, versions 2.00, 1.00
  and 0.61: its banner, where it is, its Tube transfers, and its faults.

### Panos

- [panos/commands.md](panos/commands.md): the commands a build needs, command
  files, result codes, and what goes wrong in a command file.
- [panos/calling-panos-from-c.md](panos/calling-panos-from-c.md): Panos's own
  procedures from C: the clock, OSBYTE, loading and saving whole files.
- [panos/library-faults.md](panos/library-faults.md): faults in Panos's own
  procedures: the heap, global strings, error messages, streams, printers, events,
  running and loading programs, reading arguments (drdpj).
- [panos/file-faults.md](panos/file-faults.md): faults in Panos's wildcards,
  directories, file names, streams on files and `store:` (drdpj).
- [panos/dates.md](panos/dates.md): no year after 1999, 1926 on a Master, and
  Econet dates that stop in 1996.
- [panos/keyboard.md](panos/keyboard.md): single keys, cursor and function keys,
  ESCAPE.
- [panos/screen.md](panos/screen.md): VDU codes from C, MODE 0, drawing with
  redefined characters.
- [panos/speed.md](panos/speed.md): what the Tube costs, and how to time a program.
- [panos/host-code.md](panos/host-code.md): the host's memory, and running 6502 code
  in the host with OSWORD `&E0` (panos-micropython).

### Languages on Panos

Two C compilers run on Panos, and they are different: Acorn's cc 1.6, of 1985, and
PCC for Panos, of 2026. Each page says which it is about.

Acorn C:

- [languages/c/compiler-faults.md](languages/c/compiler-faults.md): faults of cc 1.6
  that give wrong code, and constructs that stop it, with the rewrites that avoid
  them.
- [languages/c/language-and-library.md](languages/c/language-and-library.md): the
  dialect and the library as they are, quirks included.
- [languages/c/calling-convention.md](languages/c/calling-convention.md): how cc 1.6
  passes arguments and results, for mixing C with other code: the caller removes the
  arguments, unlike in Acorn's standard (panos-pcc).
- [languages/c/compiling-and-linking.md](languages/c/compiling-and-linking.md): `cc`
  and `link`, name clashes, modules, where headers are looked for.
- [languages/c/manual-errata.md](languages/c/manual-errata.md): where the *32000 C
  Reference Manual* and the compiler disagree.

PCC for Panos:

- [languages/pcc/pcc.md](languages/pcc/pcc.md): the Portable C Compiler for Panos,
  which takes ANSI C: how it differs from Acorn C, which of these notes apply to it,
  and calling Panos with its `panos.h` (panos-pcc).

Modula-2 and Pascal:

- [languages/modula-2/faults.md](languages/modula-2/faults.md): faults in the
  compiler `m2c`, which can stop on a correct module, and the linker `m2l` (drdpj).
- [languages/pascal/faults.md](languages/pascal/faults.md): faults in Acorn's Pascal
  compiler, 3.5 (drdpj).

### Filing systems

- [filing-systems/names.md](filing-systems/names.md): file names on DFS, ADFS and
  Econet, the DFS letter for each type, and how Panos reaches a filing system.
- [filing-systems/dfs.md](filing-systems/dfs.md): DFS floppies: seven-character
  names, 31 files a side, and not compiling on one.
- [filing-systems/adfs.md](filing-systems/adfs.md): why ADFS 1.40, what other
  versions lose, and how to run 1.40 on a Master.
- [filing-systems/adfs-findings.md](filing-systems/adfs-findings.md): the
  experiments behind it, in full.
- [filing-systems/econet.md](filing-systems/econet.md): starting Panos from an Econet
  file server: a Master's ADFS can hang it, a stall with Pandora 1.00 in Beebium, and
  PiEconetBridge (econet-boot).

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
