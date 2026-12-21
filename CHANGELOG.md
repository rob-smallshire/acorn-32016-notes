# Changes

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
