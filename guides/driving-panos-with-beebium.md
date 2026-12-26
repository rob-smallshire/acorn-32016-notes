# Driving Panos with Beebium: compiling, running and photographing from a script

How a Claude session, or any script, compiled, ran, tested and photographed
programs on an emulated BBC Micro with a 32016 Second Processor, with no person at
the keyboard. The scripts named are in the
[Cambridge Chess](https://github.com/rob-smallshire/cambridge-chess) repository,
under `tools/`, unless they are marked as [CambZ](https://github.com/rob-smallshire/cambz)'s.

## The machine

[Beebium](https://pypi.org/project/beebium/) is a BBC Micro emulator built as a
server, `beebium-server`, which clients drive over gRPC. Its 32016 Second Processor
arrived in release 0.27.0. Two PyPI packages are needed:

| Package | What it is |
|---|---|
| `beebium-server` | the emulator, with its ROMs, presets and the Panos hard disc, as a binary wheel for Linux (glibc 2.41 or newer), macOS and Windows |
| `beebium[console,imaging]` | the Python client, the `beebium-console` command, and conversion of the screen to Pillow images |

The client needs protobuf 6.31.1 or newer and grpcio 1.76 or newer, though 0.27.0
declares lower minimums. A fresh environment gets the right ones; an old one may
fail at start-up with an import error.

The machine to use is the preset **`model-b-plus-32016-copro`** ("Model B+, 32016
Copro (6 MHz)"): a Model B+ with ADFS and DFS, a 32016 with 1 MB, the Pandora ROM,
and a 30 MB SCSI hard disc holding Panos 1.40 **and Acorn's C compiler** already
installed. Nothing has to be installed by hand. In release 0.30.0 its ROMs are
ADFS 1.40 in slot 11 and DFS 2.26 in slot 9.

**The Cambridge Workstation's board** has a preset of its own from release 0.30.0,
**`model-b-plus-large-32016-copro`** ("Model B+, Large 32016 Copro (10 MHz)"): the
same B+ and Panos disc, but with ADFS 1.30 in slot 11, and the Workstation's 32016
board at 10 MHz with 4 MB. It is a plain B+ with that board, not a whole ACW 443,
whose own ROMs and mouse board Beebium doesn't yet have. What the board changes is
in [../hardware/workstation-board.md](../hardware/workstation-board.md).

Either is started with `beebium-model-b-plus start --preset <id>`, or chosen under
New Machine in one of Beebium's graphical clients. The boards can also be given as
flags, with settings:

| Flag | Settings |
|---|---|
| `--tube-32016` | `clock` 6, 8 or 10; `ram`; `rom` |
| `--tube-acw-32016` | `clock` 8 or 10; `ram` 512 to 4096 KB, in steps of 512; `refresh` 64 or 128; `wait` `auto`, `on` or `off`. The preset is `clock=10:ram=4096:wait=auto` |

Beebium's `docs/coprocessors-getting-started.md` is its guide to them, and
`docs/32016-coprocessor.md`, under "The Cambridge Workstation's board", describes
the board's emulation. (*Beebium*.)

The server takes `--speed N` to run N times faster than a real machine. Ten is
reliable; `--speed 1` gives real time, for measuring. Building Cambridge Chess
takes about 3 minutes at speed 10 and under 10 at real speed. Beebium's timing
agrees with a real machine's within 2% ([../panos/speed.md](../panos/speed.md)).

## Installing it: a uv project

Make the port's repository a uv project which is not itself a package
(`[tool.uv] package = false` in `pyproject.toml`). Pin `beebium`, `beebium-server`
and `oaknut-disc` exactly, and name public PyPI as the default index, so that a
private index in a user's own uv configuration never ends up in `uv.lock`. Check
for that after every `uv lock`:

```
grep -oE 'https://[^/"]+' uv.lock | sort | uniq -c   # only pypi.org and files.pythonhosted.org
```

List Linux x86-64 and macOS arm64 in `required-environments`, so that the lock is
sure to have wheels for GitHub's runner and for a Mac.

Run every tool through `uv run --locked`, so that the first run installs them and
later runs check the lock. Chess's `tools/beebium.sh COMMAND...` runs a command with
Beebium on hand; set `BEEBIUM_DIRPATH` to a Beebium source tree with a built server
to use that instead, which is how a new Beebium feature can be tried before its
release. `tools/console.sh` is `beebium-console` through `tools/beebium.sh`.

## The console

`beebium-console` types lines at a running machine and prints what it answers, so
an agent can use the machine as it would a shell. The machine runs on between
commands until it is stopped. Its state (the target address, a transcript of
everything, and its floppy) is kept in `$BEEBIUM_CONSOLE_DIRPATH`, which chess's
`tools/beebium.sh` sets to `build/console`. Beebium's own `docs/console.md`
describes it fully.

### Commands

| Command | What it does |
|---|---|
| `launch --preset model-b-plus-32016-copro -- --speed 10 --floppy 0:/abs/path.ssd` | Starts the machine and prints its screen. Arguments after `--` go to the server. Give the floppy's path in full. |
| `run LINE [--prompt STR] [--timeout SECS]` | Types the line and RETURN, and prints what comes back up to the next prompt. Exit status 0 at the prompt, 2 if the time ran out, 1 on an error. |
| `read` | Prints what has arrived since, without typing. |
| `screen` | Prints the text on the screen now. More reliable than reading a downscaled picture by eye, which can mistake black text on a white bar for white on black (CambZ). |
| `escape`, `break` | Presses ESCAPE or Break; `break --ctrl` is a full reset. |
| `put HOSTFILE [--as NAME]` | Writes a file to the floppy in drive 0. `--as hello-c` (Panos form) or `--as c.hello` (DFS form). |
| `get GUESTNAME --to DIR` | Copies a file off the floppy. |
| `rm GUESTNAME` | Deletes a file from the floppy. |
| `stop` | Shuts the machine down. |

`--name NAME`, before the command, picks one of several machines.

### Rules learned the hard way

- **The timeout is in emulated seconds.** At speed 10, `--timeout 6000` is ten
  minutes of the machine's time but one of ours. Give compiles and links generous
  timeouts: the chess build used 6000.
- **The prompt comes back after a failure as after a success**, so the console's
  exit status says nothing about the command. Check after each one:

  ```sh
  console run "show var cli\$resultcode" | grep -q '"16_0"'    # 16_0 is success
  ```

  Chess's `tools/build-panos.sh` wraps every Panos command in this check. A failed
  compile leaves `16_8FFFFE00` and a failed link `16_8FFFFFC0`
  ([../languages/c/compiling-and-linking.md](../languages/c/compiling-and-linking.md) shows the
  compiler's error format).
- **ESCAPE ends a running program** (`console escape`). Panos says `Fatal event:
  Escape` and returns to its prompt, without tidying up: a text window or keyboard
  setting the program made stays in force ([../panos/keyboard.md](../panos/keyboard.md)).
- **After a plain Break, `*Panos` may answer `No!`.** Type `*DIR` first, or use
  `break --ctrl`.
- **Panos's prompt is `->`; the MOS's is `*`.** After `launch`, the machine is at
  the MOS: `run "*Panos" --prompt "->" --timeout 120` starts Panos.
- **One command at a time, and one machine per directory.** Two background jobs
  driving the same machine, or a test started while a build ran, stopped the build.
  Run long jobs one after another, and `stop` the machine before launching another.
- **Output arrives through the serial port**, as the MOS's `*FX3` copy, at 19200
  baud: about 1,900 bytes a second. That is plenty for compiler messages, but every
  byte a program draws with waits for the line, so anything timed or photographed
  for its speed should be run without it (see "Pictures of the screen" below). The
  console keeps the copy turned on even though Panos and each program turn it off.
- **Only text written through OSWRCH is seen.** Graphics, and anything a program
  draws, need a picture of the screen.
- **The console's floppy is the way in and out.** `put` source files, compile them,
  and `get` the result. A DFS floppy holds 31 files of names up to seven characters,
  and 200 KB at 80 tracks.
- **Before Beebium 0.27.1, `put`, `get` and `rm` work only on the console's own
  floppy**, `default.ssd` in its state directory for the default machine. With an
  image of any other name in drive 0 they refuse: "drive 0 holds default.dsd; eject
  it first". Launch with the
  console's own floppy, as Cambridge Chess's scripts do, or use 0.27.1 or later,
  whose console accepts any floppy in drive 0. (CambZ.)
- **Floppies can be changed mid-session** from a Python client script. From
  Beebium 0.28.0 `eject()` waits until the drive's motor has been off for
  `quiescence_ms` (500 by default) before the disc comes out, so an `insert()`
  straight after it fails with "Drive 1 already holds a disc; eject it first".
  Wait in between:

  ```python
  d = b.disc.drive(1)
  if not d.is_empty:              # a property, not a method
      d.eject()
      if not d.wait_for_eject(timeout=30):
          sys.exit("not ejected")
  d.insert(path)
  ```

  `eject(immediate=True)` skips the wait, and `cancel_eject()` abandons an eject
  that hasn't happened yet. (CambZ.)
- **Interactive programs** can be driven by `run` with `--prompt` set to the
  program's own prompt, but a full-screen program never prints a clean prompt. Give
  such a program a batch mode and drive its screen through the Python client.
- **`--prompt` matches only at the very end of the output.** For a program to signal
  "ready", print the word with no newline and `fflush`. Conversely, end a program's
  output with a newline: Panos's `->` is not recognised after other text on its line.
- **Single keys**, cursor and function keys included, cannot be typed with `run`,
  which types lines. Press them with the Python client by keyboard matrix position,
  as [`tools/press.py`](../tools/) does. Hold a key for about 0.01 real seconds at speed
  10: 0.1 s is a whole emulated second, long enough for the MOS to auto-repeat it.
- **Stop what you start.** A server left running goes on emulating. Leave servers you
  did not start alone: they may be another session's.

### A session, by hand

```sh
tools/console.sh launch --preset model-b-plus-32016-copro -- --speed 10 \
    --floppy "0:$PWD/build/console/default.ssd"
tools/console.sh run "*Panos" --prompt "->" --timeout 120
tools/console.sh put probes/probe3.c                 # becomes c.probe3
tools/console.sh run "cc dfs::0.probe3" --prompt "->" --timeout 600
tools/console.sh run "link dfs::0.probe3 c,pas" --prompt "->" --timeout 600
tools/console.sh run "dfs::0.probe3" --prompt "->"
tools/console.sh stop
```

This is how most of these notes were found: write a small probe, compile and run it,
and compare its output with the same program built on a modern machine. On a DFS
floppy, `#include "x.h"` is looked for in the current directory, so for a probe
with a header `set dir dfs::0` first
([../languages/c/compiling-and-linking.md](../languages/c/compiling-and-linking.md)).

## Pictures of the screen

Chess's `tools/screen.py` connects to the console's machine with the Python client
(the target address is in `build/console/default.json`), types lines with pauses,
and saves the screen as a PNG:

```sh
tools/beebium.sh python tools/screen.py build/board.png "dfs::0.chess" 40 30 30 e2e4 15
```

That types `dfs::0.chess`, waits 40 real seconds, types `30`, waits 30, and so on,
then captures. The core of it is:

```python
from beebium.client import Beebium
with Beebium.connect(target) as bbc:
    bbc.keyboard.type("e2e4\r")
    image = bbc.video.capture_frame().to_pil_image().convert("RGB")
```

The frame of MODE 0 is 640 by 256; the script doubles its height so that it looks
as on a monitor. **An agent can read the PNG and see the screen**, which is how
Cambridge Chess's board, title and lettering were checked and corrected. Look at
every picture taken: a test of the output text cannot see a stray pixel, a broken
serif or letters touching.

Keys typed this way do not go through the console, but a machine the console
launched still has its serial copy armed. **To time a program, start the machine
with the server rather than the console**, give its address to the client
(CambZ's `tools/press.py` and `tools/snap.py` take it as `BEEBIUM_TARGET`), and
type and photograph through the client alone. With `console run`, CambZ's title
took 34 s to draw; without the copy, 17.5 s.

## The build, as a script does it

Chess's `tools/build-panos.sh` does what a person with the source floppy would:

1. `tools/make-discs.sh source` makes the source floppy with oaknut's `disc`.
2. It is copied to `build/console/default.ssd`, the console's own floppy (the copy
   matters: the floppy is written to).
3. The machine is launched, Panos started and the date set to 1986.
4. `dfs::0.install` copies the source to the hard disc, and `build` runs the
   command file that compiles each module and links them.
5. The source is deleted from the floppy, to make room, and the program is copied
   back to it and fetched with `console get`.
6. The game floppy and the Econet archive are made around the program.

`tools/check-panos.sh` then launches a fresh machine with the game floppy, runs the
program's batch modes, compares the output with the host build's, and takes
pictures.

## In GitHub Actions

Chess's `.github/workflows/build.yml` runs all of this on every push and pull
request, on `ubuntu-26.04` (the server's Linux wheel needs glibc 2.41; actionlint
does not yet know the label, which is harmless). It takes about 8 minutes, and
uploads the discs, the transcripts and the pictures, so a failed run can be
diagnosed from them. On a tag `vYYYY.N` it also publishes a release; the tag must
match `src/version.h`.

GitHub does not start a run for a tag pushed in the same `git push` as the commit
that first adds a workflow. Push the tag on its own.
