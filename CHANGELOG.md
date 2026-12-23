# Changes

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
