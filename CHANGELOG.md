# Changes

## 2027-01-02, the ADFS fix works on the real Master

- [filing-systems/econet.md](filing-systems/econet.md): the fixed Panos started from
  Econet on the real Master with ADFS plugged in, 3 of 3; in Beebium it behaves as
  Acorn's with drives, but for two differences with ADFS floppies on a Master
  (panos-modula2-fixed).
- [filing-systems/adfs.md](filing-systems/adfs.md): on a Master, a DFS disc in drive 0
  as Panos 1.40 starts leaves it with no `adfs:`.

## 2027-01-02, `*FADFS` works on the real Master

- [filing-systems/econet.md](filing-systems/econet.md): `*FADFS` before `*NET` and
  `*Panos` let Acorn's Panos start on the real Master with ADFS plugged in; the file
  server's log shows the hang comes after Panos has loaded (panos-modula2-fixed).
  The fix in Panos itself is still tried only in emulation.
- [README.md](README.md), [guides/discs-and-archives.md](guides/discs-and-archives.md),
  [hardware/host.md](hardware/host.md): `*FADFS` as the way round.

## 2027-01-02, a fix for the ADFS reads, in emulation

- [filing-systems/econet.md](filing-systems/econet.md): a change to Panos's
  `IsPresent` that offers `fadfs` to the ROMs stops ADFS reading the disc, and starts
  Panos on a Master about half a minute sooner, in Beebium; not yet published or
  tried on a real machine (panos-modula2-fixed).

## 2027-01-02, how Panos uses the host's filing systems

From the panos-modula2-fixed project, reading Panos 1.40's source and in Beebium:

- [filing-systems/econet.md](filing-systems/econet.md): why selecting ADFS as Panos
  starts reads the disc, why `*CONFIGURE NODIR` doesn't help, and `*FADFS` as a way
  round not yet tried on the real Master.
- [filing-systems/names.md](filing-systems/names.md): the four filing systems Panos
  knows, WDFS and MMFS, and where a path is taken apart.
- [filing-systems/dfs.md](filing-systems/dfs.md): why Panos from a DFS floppy seems
  to want both drives.
- [pandora/pandora.md](pandora/pandora.md): Pandora names no filing system.
- [README.md](README.md): a new marker, (panos-modula2-fixed).

## 2027-01-01, the Level 3 server without workarounds

From Rob Smallshire's real Master 128 and 32016 board:

- [filing-systems/econet.md](filing-systems/econet.md): with Beebium's faults fixed,
  Panos starts from Acorn's Level 3 File Server with no relay or other workaround, and
  in emulation the server no longer hangs at new year. The fixes aren't in a Beebium release yet.
  Panos 1.4f1 started too, with Acorn's original Pandora 2.00 (econet-boot).

## 2027-01-01, the chips with the lid on

- [hardware/second-processor.md](hardware/second-processor.md): after 30 minutes with
  the lid on, the chips were 2 to 9 °C hotter, the timing controller at 61 °C, and the
  inside of the lid at 33 °C.
- The same page: National's limits for the NS32016, NS32081 and NS32201, 0 to 70 °C
  ambient, which the readings are well within; none for the TMS4256 or the ULA.

## 2027-01-01, the ADFS hang is most likely to bite

- [README.md](README.md): a Master's ADFS hanging Panos as it starts from Econet is
  now number 1 of the faults most likely to bite, as it is met first; the others
  move down one.
- [README.md](README.md): no longer says that nothing has been tried on a real
  machine.

## 2027-01-01, how hot the chips run

- [hardware/second-processor.md](hardware/second-processor.md): temperatures of the
  chips on Rob Smallshire's 10 MHz board; the NS32201 timing controller is the
  hottest, at 59 °C, in a room at 20.5 °C after an hour idle at Panos's prompt, with
  the lid off.

## 2027-01-01, Panos starts reliably from the Level 3 server

From Rob Smallshire's real Master 128 and 32016 board:

- [filing-systems/econet.md](filing-systems/econet.md): with ADFS unplugged, Panos
  started from Acorn's Level 3 File Server in 3 of 3 more tries (econet-boot). That
  server needs restarting after new year, because of a fault in Beebium's clock.
- [pandora/pandora.md](pandora/pandora.md): those tries used drdpj's fixed Pandora with
  a `2.00f1` banner.

## 2027-01-01, PiEconetBridge and the Level 3 server

From Rob Smallshire's attempts to start Panos from an Econet file server:

- [filing-systems/econet.md](filing-systems/econet.md): with ADFS unplugged, Panos
  started from PiEconetBridge in 4 of 11 tries, the others stalling on the last
  packet of a block; Acorn's Level 3 File Server, through a Piconet with a relay that
  paces the packets, works instead (econet-boot).
- [pandora/pandora.md](pandora/pandora.md): drdpj's fixed Pandora 2.00 runs Panos on
  a real board.

## 2027-01-01, the Master's ADFS hangs Panos

From Rob Smallshire's attempts to start Panos from an Econet file server:

- [filing-systems/econet.md](filing-systems/econet.md): the stall after the banner on
  a real Master was its ADFS, which Panos selects as it starts; `*UNPLUG 13` cured
  it. Why ADFS hangs isn't known. The stall while loading from PiEconetBridge is
  still open (econet-boot).
- [guides/discs-and-archives.md](guides/discs-and-archives.md),
  [hardware/host.md](hardware/host.md): the way round.
- [hardware/second-processor.md](hardware/second-processor.md): more of that board's
  parts.

## 2026-12-31, the stall on a real machine

From Rob Smallshire's attempts to start Panos from an Econet file server:

- [filing-systems/econet.md](filing-systems/econet.md): the real board is probably
  10 MHz, not 6. The stall after the banner happens with Acorn's Level 3 server too,
  and with ANFS 4.25 and a slowed 4.26, and the Master stops answering the network;
  emulation at 10 MHz still starts Panos. No cause found (econet-boot).
- [hardware/second-processor.md](hardware/second-processor.md): a section on its
  clock, with that board's parts.

## 2026-12-31, Panos from an Econet file server

From Rob Smallshire's attempts to start Panos from an Econet file server:

- [filing-systems/econet.md](filing-systems/econet.md): a new page. In Beebium,
  Panos started with Pandora 0.61 and 2.00, and stalled every time with 1.00, the
  32016 stuck reporting an exception. On a real Master with Pandora 0.61 it stalls,
  for reasons not found; ns32k-probe's board, which loads without fault, differs in
  both its Pandora and its file server. ANFS's copy loop is used only for OSGBPB 5
  and 6 (econet-boot).
- [pandora/pandora.md](pandora/pandora.md): versions 0.61 and 1.00, and the stall
  with 1.00 as its first fault, cause not known.
- [filing-systems/adfs-findings.md](filing-systems/adfs-findings.md),
  [guides/discs-and-archives.md](guides/discs-and-archives.md): pointers to it.
- [README.md](README.md): a new marker, (econet-boot).

## 2026-12-30, slow `calloc`

From the panos-pcc-ns32k project, issue 46:

- [languages/c/language-and-library.md](languages/c/language-and-library.md): `c-lib`'s
  `calloc` clears memory at 12 µs a byte, and its `strlen`, `strcpy` and `strcmp` are
  two to four times slower than loops of string instructions (panos-pcc).
- [panos/speed.md](panos/speed.md): a pointer to it.

## 2026-12-29, a negative real number loses its minus

From the panos-pcc-ns32k project, issue 45:

- [languages/c/compiler-faults.md](languages/c/compiler-faults.md): in a function,
  `static double w = -0.5;` compiles without a message and gives 0.5; the crash for
  a negative real initialiser needs only a string constant elsewhere (panos-pcc).

## 2026-12-29, an apostrophe in a command's arguments

From drdpj, issue 43:

- [panos/commands.md](panos/commands.md): `say it isn't here` to a command file
  without `.key` gives "Missing trailing quote"; quote the whole text (drdpj).
- [panos/library-faults.md](panos/library-faults.md): the cause, in DecodeArg's
  reading of `/L` arguments (drdpj).

## 2026-12-29, `floor` and `ceil` return `int`

Issue 44, correcting issue 36:

- [languages/c/language-and-library.md](languages/c/language-and-library.md):
  `floor` and `ceil` are right when declared `int`, as Acorn's `math.h` has them;
  only declared `double` do they give 0.
  `floor(x) / 2` then divides integers (from the declaration, not tried).
  Credit to fesh0r for the correction, and Rob Smallshire's reading of Acorn's choice.
- [README.md](README.md): number 12 of the faults most likely to bite says so.

## 2026-12-28, code in the host

From the panos-micropython project, issue 40:

- [panos/host-code.md](panos/host-code.md): a new page: the host's memory through
  OSWORD 5 and 6; running 6502 code through USERV with OSWORD `&E0`; the Tube's
  convention for a block's lengths, stale bytes and a hang over 128 bytes; how fast
  each is; and what Panos leaves free in a B+ (panos-micropython).
- [hardware/host.md](hardware/host.md): a pointer to it.

## 2026-12-28, names defined twice

From the panos-pcc-ns32k project, issue 42:

- [languages/c/compiling-and-linking.md](languages/c/compiling-and-linking.md): a
  name defined in two modules is reported only if a third uses it, and the link map
  then names just one (panos-pcc).

## 2026-12-28, a failed write to `store:`

From drdpj, issue 41:

- [panos/file-faults.md](panos/file-faults.md): a write to `store:` that fails with
  memory nearly full leaves the file pointing at freed store, and Panos stops when
  the file is deleted (drdpj).

## 2026-12-28, a name of 16 letters in `store:`

From drdpj, issue 39:

- [panos/file-faults.md](panos/file-faults.md): a file in `store:` renamed to 16
  characters is lost when it is opened for output (drdpj).

## 2026-12-28, `rawkb:` and RETURN

From the panos-micropython project, issue 38:

- [panos/keyboard.md](panos/keyboard.md): `rawkb:` gave nothing until RETURN with
  PCC's library, and CambZ's probe couldn't have shown otherwise; OSBYTE 129 is the
  way to read single keys (panos-micropython).

## 2026-12-28, the linker's options

From the panos-micropython project, issue 37:

- [languages/c/compiling-and-linking.md](languages/c/compiling-and-linking.md): the
  options of `link` 1.12; a large program needs `-biglink`; `-map` writes a link
  map; and two modules of the same name in one library stop the link
  (panos-micropython).

## 2026-12-28, the maths functions

From the panos-pcc-ns32k project, issue 36:

- [languages/c/language-and-library.md](languages/c/language-and-library.md):
  `floor` and `ceil` never return their result; `sqrt` and `pow` are wrong for
  simple whole numbers, `pow(-2.0, 3.0)` being 0; what happens out of range; and the
  accuracy of the rest (panos-pcc).
- [README.md](README.md): `floor` and `ceil` added to the faults most likely to bite.

## 2026-12-28, printing numbers, and `rand`

From the panos-pcc-ns32k project, issue 35:

- [languages/c/language-and-library.md](languages/c/language-and-library.md):
  `printf`, `ecvt` and `gcvt` are wrong after about 15 digits, stop the program for
  the largest double, write exponents of three digits wrongly, and make 1e300 ten
  times too large with `%.16e`; and `rand` gives only 14 bits (panos-pcc).

## 2026-12-28, the format of a program image

From the panos-pcc-ns32k project:

- [panos/library-faults.md](panos/library-faults.md): a link to the description of
  the `-rif` format, from panlink; the condition handler before each module's link
  base; and real images giving the Loader's wrong messages (panos-pcc).

## 2026-12-26, Beebium's own ADFS runs

From beebium-83, for Beebium's tube developer:

- [filing-systems/adfs-findings.md](filing-systems/adfs-findings.md): their runs at
  6 MHz with ADFS 1.30 and 1.40 on a B+, which agree with ns32k-probe's; saves to an
  ADFS floppy with 1.30 at 6, 8 and 10 MHz; and a whole Panos installation under 1.30
  at 10 MHz (*Beebium*).

## 2026-12-26, ADFS 1.40 at 8 and 10 MHz

From beebium-83:

- [filing-systems/adfs.md](filing-systems/adfs.md): ADFS 1.40 is lossless in
  Beebium on the Workstation's board at 8 and 10 MHz, as 1.30 is; Panos 1.40 runs
  under the Workstation's OS 2.10 with ADFS 1.30; and no other ADFS, and no Model B
  or Master host, has been tried at those clocks (*Beebium*).

## 2026-12-26, linking with Panos's library first, and two procedures

From the panos-pcc-ns32k project, a later comment on issue 32:

- [languages/c/compiling-and-linking.md](languages/c/compiling-and-linking.md): a
  simpler way round for the object that says case matters: `link prog panos,c,pas`.
- [panos/calling-panos-from-c.md](panos/calling-panos-from-c.md): `Name` and
  `FileName` take a buffer and its size and return the length, not as the
  *Programmer's Reference Manual* has them; and `BinaryTime` and `Time` give
  `F0606E00` until the clock is set.

## 2026-12-26, PCC for Panos

From the panos-pcc-ns32k project:

- [languages/pcc/pcc.md](languages/pcc/pcc.md): PCC for Panos, released as 0.3.0,
  a different compiler from Acorn's cc 1.6: how they differ, which of these notes
  apply to it, and calling Panos with its `panos.h` (panos-pcc).
- Each page in `languages/c/` now says that it is about Acorn's cc 1.6, and how far
  it applies to PCC.
- [panos/calling-panos-from-c.md](panos/calling-panos-from-c.md): its declarations
  are labelled as Acorn C's, with a pointer to PCC's way, and a link to the
  *Programmer's Reference Manual*.
- [README.md](README.md): which of the faults most likely to bite are cc 1.6's.

## 2026-12-26, the old paths removed

The short pages left at the old paths are removed, now that Cambridge Chess, CambZ
and panos-pcc-ns32k link to the new ones. Links in this file follow the new layout.

## 2026-12-26, the Workstation's board in Beebium

From beebium-a8:

- [guides/driving-panos-with-beebium.md](guides/driving-panos-with-beebium.md):
  Beebium 0.30.0's preset for the Workstation's board,
  `model-b-plus-large-32016-copro`, with ADFS 1.30 at 10 MHz and 4 MB; the ROMs of
  the 6 MHz preset; and the flags and settings for both boards (*Beebium*).
- [hardware/workstation-board.md](hardware/workstation-board.md) and
  [hardware/host.md](hardware/host.md): pointers to it.

## 2026-12-26, a new layout

The notes are rearranged by what each part is about:

- `hardware/`: [hardware/second-processor.md](hardware/second-processor.md) and
  [hardware/workstation-board.md](hardware/workstation-board.md), renamed, and a new
  [hardware/host.md](hardware/host.md), gathering what the notes know of the host
  BBC Micro.
- `pandora/`: a new [pandora/pandora.md](pandora/pandora.md), gathering what the
  notes know of the 32016's ROM, ready for its faults.
- `panos/`: as before, without the filing systems; dates have a page of their own,
  [panos/dates.md](panos/dates.md).
- `languages/`: `c/`, `pascal/` and `modula-2/` moved in.
- `filing-systems/`: `panos/files.md` divided into
  [filing-systems/names.md](filing-systems/names.md) and
  [filing-systems/dfs.md](filing-systems/dfs.md), and the ADFS pages moved in.

Each old path keeps a short page pointing to the new one, so links from elsewhere
still work.

## 2026-12-26, the TV field pulse

From drdpj, issue 34:

- [panos/library-faults.md](panos/library-faults.md): the TV field pulse (event 4)
  is never counted, so each pulse takes a place in the queue and X is always 0;
  measured on 1.40 in Beebium (drdpj).

## 2026-12-26, a long file name overwrites the stack

From drdpj, issue 33:

- [panos/file-faults.md](panos/file-faults.md): opening or deleting a file whose
  last part is about 80 characters or more overwrites the stack, and can crash Panos
  instead of giving "Bad name"; measured at the prompt with `.obey` and from C, on
  1.40 and 1.42 (drdpj).
- [panos/commands.md](panos/commands.md): a pointer to it from the fault with names
  over 124 characters.

## 2026-12-25, the linker and Panos's memory

From the panos-pcc-ns32k project, issue 32:

- [languages/c/compiling-and-linking.md](languages/c/compiling-and-linking.md): an object whose header
  says case matters, importing `Allocate`, stops the linker finding `ALLOCATE` for
  `pas-lib`.
- [languages/c/language-and-library.md](languages/c/language-and-library.md): `malloc` takes memory from
  Panos until none is left and never gives it back, and a `C_MORECORE` of one's own
  that keeps a reserve.
- [panos/file-faults.md](panos/file-faults.md): opening a file in `store:` takes
  16 KB.

## 2026-12-25, ADFS at 8 and 10 MHz

- [filing-systems/adfs.md](filing-systems/adfs.md): ADFS 1.30, which the Workstation shipped with, is
  lossless in Beebium on the Workstation's board at 8 and 10 MHz, though it loses data
  at 6 MHz; with Rob Smallshire's reading, that ADFS was written for 10 MHz and 1.40
  was a patch for the 6 MHz boards (*Beebium*).

## 2026-12-25, two clocks

- [hardware/workstation-board.md](hardware/workstation-board.md): Workstation boards
  were set up for 8 MHz, with a 16 MHz crystal and no wait states, as well as for
  the 10 MHz they were designed for; from photographs of the Centre for Computing History's machine at
  cpu-ns32k.net.
- [hardware/second-processor.md](hardware/second-processor.md): a
  photograph of the 640 KB prototype.

## 2026-12-25, links and memory

- [hardware/workstation-board.md](hardware/workstation-board.md): the links as read from
  the photograph: S12 at B, so refresh every 64 clocks; no shunts on S1 to S8,
  and one at MLW1; and a report of an 8 MHz Workstation.
- A new page, [hardware/second-processor.md](hardware/second-processor.md):
  the memory sizes of the 32016 Second Processor, and a remembered 640 KB prototype.

## 2026-12-25, a photograph

- [hardware/workstation-board.md](hardware/workstation-board.md): what a photograph of
  a Workstation board confirms: the 20 MHz crystal, an empty socket for the MMU, 4
  MB and Pandora 2.00. It is too coarse to show the links.

## 2026-12-25, hardware

- A new section on hardware: how the Cambridge Workstation's 4 MB 32016 board
  differs from the 1 MB Second Processor, from Acorn's ACW 443 Service Manual
  (*Manual*, read by *Beebium*'s developers); and the Workstation's circuit
  diagrams, rejoined from the manual's scans, which are Acorn's copyright.

## 2026-12-25

From the panos-pcc-ns32k project, issues 29 to 31:

- A new page, [languages/c/calling-convention.md](languages/c/calling-convention.md): cc 1.6's caller
  removes the arguments, unlike Acorn's standard, and how it passes structures and
  results.
- [languages/c/language-and-library.md](languages/c/language-and-library.md): `free(NULL)` and
  `realloc(NULL, n)` damaging the heap, `realloc` reading past the old block, and
  blocks of 8192 bytes wasting a third of memory.
- [panos/commands.md](panos/commands.md): with `.key` in a command file, the C
  library's `C_INIT` writes a zero into Panos before `main`, perhaps the cause of
  `fopen` failing in command files.

## 2026-12-24, later

From drdpj's issues 23 to 28:

- [panos/library-faults.md](panos/library-faults.md): a network printer's name
  hanging a machine without Econet, and printing ignoring ESCAPE; the BBC Micro's
  events lost without a sign when the queue is full; `SelectInput` and
  `SelectOutput` forgetting the old stream; and small faults in dates, Handler, the
  Loader, `DecodeArg` and `Dump`.
- [panos/file-faults.md](panos/file-faults.md): another fault of `Wild.Replace`, and
  three of `store:`.
- [languages/c/compiler-faults.md](languages/c/compiler-faults.md): a value used as an index remembered
  after a store changes it, global arrays of records given too little room, real
  numbers rounded down when stored in an `int`, small and large real constants, and
  negative real numbers in initialisers; and `%g` in
  [languages/c/language-and-library.md](languages/c/language-and-library.md).
- A first page on Pascal, [languages/pascal/faults.md](languages/pascal/faults.md): `<=` and `>=`
  between sets always true as values.
- [languages/modula-2/faults.md](languages/modula-2/faults.md): `m2c` stopping with "Assertion failed"
  on `ADR (x [i])`, and two faults in the code it writes.

## 2026-12-24

From drdpj's issues 8 to 22, most found by decompiling Panos 1.40:

- [panos/library-faults.md](panos/library-faults.md), now with a contents list: a
  failed `SetGlobalString` losing the old value; misnumbered Loader messages and a
  `%` in a name; Handler always resuming a program; `XRun` never returning and
  `Invoke` failing; the Loader running partly linked programs; faults in
  `DecodeArg`; `XGetGlobalStringName` and `XInitDirRead` losing their last argument.
- A new page, [panos/file-faults.md](panos/file-faults.md): `Wild.Replace`
  overwriting memory, the `File` module's directory reading, `SBlockRead` copying
  without end and other faults of streams on files, and the device `store:`.
- [panos/files.md](panos/dates.md): why Panos takes no year after 1999, a
  Master starting it in 1926, and Econet dates stopping in 1996.
- [panos/commands.md](panos/commands.md): faults in the command interpreter.
- A first page on Modula-2, [languages/modula-2/faults.md](languages/modula-2/faults.md): `m2l` crashing
  after it has linked.

## 2026-12-23

- A new page, [panos/library-faults.md](panos/library-faults.md): faults in Panos
  1.40's own procedures, found by decompiling it (drdpj, issues 1 to 7):
  `DeallocateTop` damaging the heap; strings written at `NIL` and the null stream
  opened when the heap is full; `CloseStream` and the control and error streams;
  the console streams and device types; ESCAPE leaving the printer off; and small
  faults in Convert, Store, Debug and Strings. Pointers to it from the pages on
  calling Panos from C, the keyboard, the screen and files.

## 2026-12-22, ADFS

- Every ADFS but 1.40 corrupts the end of a file loaded into the 32016, from a floppy as from a hard disc, and
  hangs saving whole sectors to a hard disc; how to run ADFS 1.40 on a Master (ns32k-probe, on Beebium).
- The findings in full, with every result, the hang traced to a deadlock between registers 3 and 4, and what is
  still open; and the tool that ran them, `adfs-tube.py` (ns32k-probe).

## 2026-12-22, later

- Page mode does not work under Panos (CambZ).
- Beebium 0.28.0's `eject()` waits for the drive to stop; wait for it before
  `insert()` (CambZ).

## 2026-12-22

- `copy` joins files, across devices (CambZ).
- A command file's `.key` can declare several arguments (CambZ).
- `delete` without `-noconfirm` asks about each file and takes later typed lines
  as answers (CambZ).
- MODE 3's gaps between rows stripe inverse text; MODE 0 has none (CambZ).
- How to write the last cell of a text window without scrolling it, and trying
  VDU sequences with `copy FILE -to rawvdu:` (CambZ).
- The console's `screen` over pictures, and changing floppies from a Python client
  (CambZ).

## 2026-12-21, create

- `create -dir -force` deletes an existing directory first, and fails if it holds
  files; installers should leave out `-force` (CambZ).

## 2026-12-21, tools

- CambZ's tools, under the MIT License: `audit-acorn-c.py` and `fix-acorn-c.py`,
  which find and fix cc 1.6's silent faults, and `press.py` and `snap.py` for
  Beebium; and its probes `keys.c` and `narrow.c`.

## 2026-12-21, later

- The console's `put` and `get` before Beebium 0.27.1 work only on its own floppy
  (CambZ). This replaces an earlier note that `get` needed retrying, which was
  wrong.

## 2026-12-21

- First edition. Gathered from the notes of the Cambridge Chess and CambZ ports:
  the faults of cc 1.6, the C library, compiling and linking, the errata of the
  *32000 C Reference Manual*; Panos's commands and command files, filing systems,
  keyboard, screen, procedures callable from C, and speed; guides to porting a C
  program, driving Panos with Beebium, and making discs and archives; and the
  probes of the Cambridge Chess port.
