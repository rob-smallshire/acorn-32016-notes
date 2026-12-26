# Tools

Tools for porting C to Panos, written by the [CambZ](https://github.com/rob-smallshire/cambz) project, and one from the
ns32k-probe project, all run on a modern machine. They are under the MIT License ([../LICENSE](../LICENSE)).

## Finding and fixing cc 1.6's silent faults

Both read clang's syntax tree of each file, compiled as for the host
(`-std=gnu89 -funsigned-char -DHOST`), so they need `/usr/bin/clang`; on macOS they
find the SDK with `xcrun`. Give them the files: without arguments they look in
`src/*.c` beside the `tools/` directory they are in.

```sh
python3 tools/audit-acorn-c.py src/*.c                # list
python3 tools/fix-acorn-c.py --dry-run src/*.c        # list the edits
python3 tools/fix-acorn-c.py src/*.c                  # make them
```

- **`audit-acorn-c.py`** lists every place cc 1.6 may compile differently: an
  `unsigned short` passed to a parameter that is not one, a function whose address
  is taken and whose parameters are not `unsigned short`, a `switch` on an
  `unsigned short`, the value of `n++` or `n--` on one, a constant `/` or `%` with
  an unsigned side, a call through an array element, and `>>` of something signed.
  It changes nothing.
- **`fix-acorn-c.py`** rewrites the source so that cc 1.6 compiles it right and
  the host build does not change: `(int)` round each `unsigned short` compared
  where it matters, passed, switched on or returned as an `int`; a mask in each
  narrowing cast of something wider; and `SIGNED_WORD(x)` for each
  `(signed_word)x`. It edits only the `.c` files, never inside a macro, and lists
  the places it could not edit, for a person to look at. Run it until it finds
  nothing.

The faults themselves are in [../languages/c/compiler-faults.md](../languages/c/compiler-faults.md).
Run on Cambridge Chess before its fix, `fix-acorn-c.py --dry-run` found exactly the
two faulty comparisons.

What they expect of a program other than CambZ:

- **`SIGNED_WORD`** must be defined in the program's header, as CambZ defines it:

  ```c
  #define SIGNED_WORD(x) ((((int)(x) & 0xFFFF) ^ 0x8000) - 0x8000)
  ```

  The sign rewrite recognises only a cast written `(signed_word)`, ITF's name for
  `short`; any other cast to `short` is listed for editing by hand.
- **`--panos`** reads the code for Panos instead, defining `PANOS_CHECK` in place
  of `HOST`. clang does not know Acorn's `asm` declarations, so the program's
  headers must leave `asm` out when `PANOS_CHECK` is defined, as CambZ's
  `machine.h` does:

  ```c
  #ifdef PANOS_CHECK
  #define PANOS_ASM
  #else
  #define PANOS_ASM asm
  #endif
  extern int BinaryTime() PANOS_ASM;
  ```

  Run the tools both ways.
- The narrowing rewrite covers casts to `unsigned short`, `unsigned char` and
  `char`, written directly or through a typedef such as CambZ's `word` and `byte`.
  A cast to plain `short` is the sign rewrite's.

## Pressing keys and taking pictures on Beebium

For a machine driven by Beebium's console
([../guides/driving-panos-with-beebium.md](../guides/driving-panos-with-beebium.md)).
Both need the Beebium Python client, and find the machine at `BEEBIUM_TARGET`
(`host:port`) or else in `build/console/default.json` beside `tools/`, where
Cambridge Chess and CambZ keep the console's state. Copy them into the project's
own `tools/`.

- **`press.py ACTION...`** types text (`text:dfs::0.keys\r`), presses keys that
  type no character by their keyboard matrix positions (`key:up`, `key:copy`,
  `key:escape`, `key:delete`, `key:f0` to `key:f9`), and waits (`sleep:3`). Each key
  is held 0.01 real seconds: at speed 10, 0.1 s is long enough for the MOS to
  repeat it.
- **`snap.py FILE.png`** saves a picture of the screen.

To time a program, start the machine with the server rather than the console and
give its address as `BEEBIUM_TARGET`, so that no serial copy slows it
([../panos/speed.md](../panos/speed.md)).

## ADFS over the Tube

**`adfs-tube.py`** (ns32k-probe) runs the experiments of
[../filing-systems/adfs-findings.md](../filing-systems/adfs-findings.md) on Beebium: it starts a machine with a given host and ADFS, a
new SCSI disc or ADFS floppy and the 32016, then either saves and loads a file at Pandora's prompt and counts the wrong
bytes, or runs ns32k-probe's ADFSTST and prints its log. If a save hangs it prints both processors' registers.

```sh
python tools/adfs-tube.py saveload m350 fd --load-only
python tools/adfs-tube.py adfstst m320u140 hd path/to/ADFSTST
```

Run it with a Python that has the `beebium` and `oaknut` packages, such as the environment of Beebium's Python
client. `BEEBIUM_SERVER` names the server (by default `~/Code/beebium/build/src/server/beebium-server`) and
`BEEBIUM_ROMS` the ROM folder (by default `~/Code/beebium/roms`). `adfstst` also needs panasm, which it runs with
uv from `~/Code/panasm`. `python tools/adfs-tube.py --help` lists the hosts.
