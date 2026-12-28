# Porting a C program to Panos: the method

How [Cambridge Chess](https://github.com/rob-smallshire/cambridge-chess) was made
from a 1987 Unix chess program, written as a method to repeat with another. CambZ,
a port of the InfoTaskForce Z-machine interpreter, followed the same steps. It
assumes the reader is an agent with a shell, one of those repositories as a model,
and no real BBC Micro. Read with it:

- [driving-panos-with-beebium.md](driving-panos-with-beebium.md): the emulator,
  its console, and building on it from a script;
- [../languages/c/compiler-faults.md](../languages/c/compiler-faults.md) and the other notes on C;
- [discs-and-archives.md](discs-and-archives.md): DFS floppies and the Econet archive.

Paths below such as `tools/check-host.sh` are in the Cambridge Chess repository.

## The target

| | |
|---|---|
| Machine | a BBC Micro (any with a Tube) and an Acorn 32016 Second Processor, or a Cambridge Co-Processor; probably a Cambridge Workstation |
| Processor | NS32016 at 6 MHz, with 1 MB |
| System | Panos 1.40 |
| Compiler | Acorn's "cc version 1.6": Kernighan and Ritchie C, from 1985 |
| Display | the BBC Micro's, through the Tube: text, and graphics by VDU codes |
| Files | DFS floppies, an ADFS hard disc, or an Econet file server |

Programs that suit it are small, written in C before ANSI or easily taken back to
it, and use a terminal or nothing. Board games, puzzles and text adventures from
Usenet's source groups are good candidates. Prefer K&R source: CambZ chose ITF 4.02
over later, ANSI interpreters for that reason.

## The layout to copy

```
original/        the program as found, never edited, and PROVENANCE.md (where from, licence)
src/             the port: modules, a shared header, version.h
panos/           command files (-cmd) and the readmes that go on the discs
tools/           build, check, disc and picture scripts
probes/          small programs that test one thing about the compiler or machine
PORTING.md       what was changed in the program, and why
Makefile         the same source built on the host, for testing
pyproject.toml   uv project: Beebium, oaknut-disc, Pillow
```

Commit `original/` first, alone, so that `git diff` shows the port's changes. CambZ
then copied it unchanged to `src/` in a commit of its own, and marks its changes in
the source with `CambZ:`.

If the original supports many platforms, remove the code for the others
mechanically with `unifdef`, as CambZ did (`unifdef -UUNIX -UMSDOS ...`): its source
went from 316 KB to 200 KB, easier to read and to fit on a floppy.

## Step 1: build it on the host, and make it repeatable

Before going near Panos, make the program build and test on the host, in the dialect
Panos will need:

```make
CFLAGS = -std=gnu89 -funsigned-char -w -O1 -g -fsanitize=address,undefined -DHOST
```

- `-std=gnu89` accepts K&R function definitions, and `-funsigned-char` makes `char`
  unsigned, as on Panos. `HOST` is the macro for code that differs (the terminal,
  the clock, file names); everything else must be shared.
- **Don't let the host build use prototypes.** Panos has none, so if the source
  declares them under `__STDC__`, turn that off, or the host builds a different
  program. (CambZ.)
- **The sanitizers find the original's faults.** In 1987 code they found
  out-of-bounds writes, a string one byte too long for its buffer, and a search that
  ran off its arrays. Each would have been a mystery crash on the 32016. Fix them in
  the port and list them in `PORTING.md`.
- **Add a batch mode** that runs without the display, the clock, or anything random,
  and prints results that depend only on its arguments. Chess has two:
  `chess bench DEPTH [GAME]` (search one position, print each depth's best line,
  score and node count) and `chess play DEPTH MOVES` (play itself). CambZ's `-b`
  fixes its random seed, turns off `[MORE]` and echoes input, and `-i FILE` reads
  the commands from a file. Chess's node count is the important part: equal counts
  mean the two compilers produced the same program, not just the same answer.

`tools/check-host.sh` builds, runs the batch modes, checks a known answer
(`move g5f7  score 790  nodes 2258`) and saves the output for comparison with Panos.
On macOS the system compiler may need `CC="/usr/bin/clang -isysroot $(xcrun --sdk
macosx --show-sdk-path)"`.

## Step 2: take the C back to 1985

Go through [../languages/c/compiler-faults.md](../languages/c/compiler-faults.md) and
[../languages/c/language-and-library.md](../languages/c/language-and-library.md) against the program.
The usual changes:

- **No ANSI**: no prototypes, no `enum`, no `void *`, no `const`. K&R definitions.
- **`unsigned short` is sign-extended** when passed, switched on, compared in a
  condition or returned as an `int`. Cast to `(int)` at every such place. **A
  narrowing cast does nothing**: `(unsigned char)(x >> 8)` keeps all of `x >> 8`, so
  mask instead. These faults give wrong answers, not crashes; only the comparison
  with the host finds them, and [`fix-acorn-c.py`](../tools/) finds most of them.
- **No casts in array sizes or case labels**, no value of `n--` on an `unsigned
  short`, no `#define TRUE (!FALSE)`.
- **`char` is unsigned** and **`>>` of a negative number is a logical shift.**
- **The library is thin**: no `memset`, `memcpy`, `bzero`, `index`, `time`,
  `signal`, no `string.h` or `stdlib.h`. Write the few needed (chess's `clear64`),
  and declare `char *malloc();` and the like.
- **The linker ignores case and Panos has many names**
  ([../languages/c/compiling-and-linking.md](../languages/c/compiling-and-linking.md)). Rename the
  program's.
- **File names** are `name-type`, and on a DFS floppy `name` has at most seven
  characters ([../filing-systems/dfs.md](../filing-systems/dfs.md)). Rename modules to fit, and
  choose data names that work everywhere: chess's book is `chess-dat`. To find a
  data file beside the program, use `argv[0]`.

## Step 3: replace the terminal, the keyboard and the clock

Curses, termcap and `time()` do not exist.

- **The screen**: Cambridge Chess's `src/scrn.c` provides, in 280 lines, the curses
  calls it made (`move`, `printw`, `clrtoeol`, `refresh`, `standout`, ...). It writes
  VDU codes to `rawvdu:`, keeps the screen as it should be and as it is, and
  `refresh` sends only the difference ([../panos/screen.md](../panos/screen.md)).
  CambZ uses VDU text windows for the Z-machine's windows.
- **The keyboard**: `getchar()` reads a line, echoed and edited by Panos. For single
  keys, use OSBYTE 129; `rawkb:` may wait for RETURN ([../panos/keyboard.md](../panos/keyboard.md)).
- **The clock** is Panos's `BinaryTime`, in centiseconds
  ([../panos/calling-panos-from-c.md](../panos/calling-panos-from-c.md)).
- **Files**: read them whole with `LoadFile` rather than stdio, which is slow and
  fails under a command file ([../panos/speed.md](../panos/speed.md),
  [../panos/commands.md](../panos/commands.md)).

Keep the host versions behind `#ifdef HOST` (chess's `scrn.c` drives an ANSI
terminal there), and in batch mode use the plain routines on Panos too, so that the
two builds' transcripts stay comparable.

## Step 4: split it into modules

The compiler runs out of memory on a large file: in 1 MB it managed about 47 KB of
source and failed at 51 KB. Split well below that, about 20 KB a module:

- One header declares everything shared, `extern`; one module defines the variables.
- Keep the functions in their original order and style, so the port can still be
  read against the original.
- Avoid module names that the library uses, such as `file` and `io`, and give a
  data-only module one function.
- If a module that is small enough still fails, `tools/bisect-cc.py` compiles the
  declarations with each function in turn, on a running machine, to find the one at
  fault.

## Step 5: the command files

Two command files go on the source floppy: `install-cmd`, which copies the source
to a hard disc, and `build-cmd`, which compiles and links it there
([../panos/commands.md](../panos/commands.md) shows chess's `install`). They are
the whole build on Panos, so a person with a real machine can do it, and the
scripts in `tools/` only type them.

Chess's `build-cmd`, run in the directory it was installed to:

```
$ . Build CHESS from the source in the current directory, which should be
$ . on a hard disc or a file server. It stops at the first error.
$ cc chess
$ cc moves
...
$ cc shapes
$ link chess,moves,think,ui,scrn,squares,pieces,title,shapes c,pas
$ .echo CHESS is built. Type: chess
```

- **Compile on a hard disc or file server**, never on a floppy.
- The output is named after the first module: `chess-rif`, run by typing `chess`.
- **Don't run the program from a command file** if it opens files with `fopen`,
  above all one with a `.key` line, and don't give a command file the leaf name of a
  file the program loads ([../panos/commands.md](../panos/commands.md)).

## Step 6: compile it in Panos, and compare

`tools/build-panos.sh` ([driving-panos-with-beebium.md](driving-panos-with-beebium.md))
makes the source floppy, installs and builds as a person would, and fetches
`chess-rif`. Then `tools/check-panos.sh` runs the batch modes on a fresh machine
from the game floppy, and `diff`s the moves, scores and node counts against the
host's. CambZ's compares five test transcripts byte for byte.

When they differ, the compiler is usually at fault, not the program. Narrow it down
with the batch mode at small depths, find the first difference, then write a probe
with the suspect construct and compare it with the host. Add each fault found to
these notes, with its probe.

Check speed at real speed too (`SPEED=1`): chess's time control needed a
recommended response time of 30 seconds where the original's default was 400.

## Step 7: make the discs and the archive

[discs-and-archives.md](discs-and-archives.md): a floppy to play from, a floppy to
build from, and a zip archive to unpack onto an Econet file server, each with a short
`readme-txt` saying what to type, with the version.

## Step 8: version, CI and release

- `src/version.h` holds `#define VERSION "2026.1"`, used in the program and copied
  to the source disc. `.bumpversion.toml` keeps it, `pyproject.toml`, `uv.lock` and
  the readmes in step: `uvx bump-my-version bump n` makes a commit and tag `v2026.2`.
- `.github/workflows/build.yml` checks that generated sources are up to date, runs
  the host check, the Panos build and the Panos check, and on a tag publishes the
  discs and the archive as a release
  ([driving-panos-with-beebium.md](driving-panos-with-beebium.md)).

## Making it look like a BBC Micro program

Chess began with the original's letters on a text screen, then gained a board drawn
with redefined characters in MODE 0 and a title screen
([../panos/screen.md](../panos/screen.md)). Do that after the port works and is
checked, and keep the text display as an option (`chess text`): the batch modes and
the comparison do not depend on it.

## A checklist

1. `original/` committed, with provenance and licence.
2. Host build with `-std=gnu89 -funsigned-char`, sanitizers and `-DHOST`; batch
   mode; a known answer.
3. K&R C; `(int)` casts on `unsigned short` arguments, switches, conditions and
   returns; masks instead of narrowing casts; plain constants in array sizes and
   case labels; no missing library functions; no name clashes; short file names.
4. The screen on `rawvdu:`, the keyboard, and `BinaryTime`; files read with
   `LoadFile`.
5. Modules of 20 KB or so, with one shared header.
6. `install-cmd` and `build-cmd`; build on the hard disc.
7. Host and Panos batch output identical.
8. Timing at real speed; defaults that suit a 6 MHz machine.
9. Discs, archive, readmes, version, CI, release.
10. Pictures of every screen, looked at.
