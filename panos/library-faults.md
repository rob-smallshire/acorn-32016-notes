# Faults in Panos's own procedures

Faults and quirks in the procedures of Panos 1.40 itself. A C program meets
them when it calls Panos directly ([calling-panos-from-c.md](calling-panos-from-c.md)),
and may meet some through the C library, which is built on them. Faults in files,
wildcards and streams on files are in [file-faults.md](file-faults.md).

All of them were found by [drdpj](https://github.com/drdpj), nearly all by
decompiling Panos 1.40 to C. Acorn's own code was then called directly in Beebium's
emulated 32016, with the machine and some other modules replaced by scripted
stand-ins; an entry checked another way says so. **None has been tried from a C
program or on a real machine.** The hexadecimal addresses in brackets are offsets in
the 1.40 program image. Each entry links to the issue that reported it, which has the
details.

- [The store](#the-store)
- [Global strings](#global-strings)
- [Errors and their messages](#errors-and-their-messages)
- [Time and date: no year after 1999](#time-and-date-no-year-after-1999)
- [IO's streams](#ios-streams)
- [The console driver: ESCAPE while typing a line leaves the printer off](#the-console-driver-escape-while-typing-a-line-leaves-the-printer-off)
- [The printers: `lp:`, `rawlp:` and `printer:`](#the-printers-lp-rawlp-and-printer)
- [The BBC Micro's events: lost without a sign when the queue is full](#the-bbc-micros-events-lost-without-a-sign-when-the-queue-is-full)
- [Handler: events and errors](#handler-events-and-errors)
- [Program: running other programs](#program-running-other-programs)
- [The Loader: loading and linking `-rif` files](#the-loader-loading-and-linking--rif-files)
- [DecodeArg: reading a command's arguments](#decodearg-reading-a-commands-arguments)
- [Command: the command interpreter](#command-the-command-interpreter)
- [Two X procedures never get their last argument](#two-x-procedures-never-get-their-last-argument)
- [Convert](#convert)
- [Internal modules](#internal-modules)

## The store

### `DeallocateTop` can damage the heap, and memory is then allocated twice

`DeallocateTop` gives back the end of a block. In one case it changes the wrong word
in the heap's chain: blocks still in use drop out of the heap, and their memory can
be allocated again. It happens when all of these are true:

- the part given back is small, 20 bytes or less;
- the block after it is free;
- there is also a free block somewhere before it, with used blocks between.

For example: allocate A, B and C of 40 bytes each, with the heap free after C, and
deallocate A. `DeallocateTop` the last 8 bytes of C. Deallocating B or C now gives
error `F0202E07`, "not allocated", and allocating 80 bytes returns a block that
overlaps B and C, which are still in use.

The free block after the split moves down, so the free block before it should have
its link to the next *free* block changed. The code at `02697` changes its link to
the next block instead.

**Way round:** don't use `DeallocateTop` for small pieces. Keep the whole block until
it can be given back with `Deallocate`.
([issue 1](https://github.com/rob-smallshire/acorn-32016-notes/issues/1))

### With the heap full, strings are written over the start of memory

Panos's internal string module (module 9) allocates a string and doesn't check that
the allocation worked (`0174C`). With the heap full the address is `NIL`,
`80000000`, and the string is written there, clearing it from its end to its start.
The upper bits of an address are ignored, so in Beebium this is address 0. With the
heap full, the procedure that copies a string into a new one (`0180C`) returned
`80000000`, and the 16 bytes at address 0 then held the copied text.

Panos uses these procedures itself. `FindInput` copies the stream's name (`0E138`),
so opening `test:hello` with the heap full left `test:hello` at address 0. What
address 0 holds on a running system, and what a real 32016 does, haven't been
checked.

**Way round:** leave some of the heap free before calling Panos.
([issue 3](https://github.com/rob-smallshire/acorn-32016-notes/issues/3))

### Smaller faults

- The procedure that gives back every block with a tag (`024F2`) compares one of
  Panos's own tags with the program's highest tag, which is the wrong limit.
- When the heap is found to be damaged, the message prints as `Store failure!!N`,
  with no new line after it. The text has a `!` where the `*` of `*N` should be
  (`01CF0`).

([issue 7](https://github.com/rob-smallshire/acorn-32016-notes/issues/7))

## Global strings

### A `SetGlobalString` that fails loses the old value

`SetGlobalString` deletes the old value first (`0AA19`), and only then looks for
room for the new one (`0AA5E`, from `0ACD1`). If that fails it returns `F0909E03`,
"Global string table is full", and the name no longer exists:

| Call | Result |
|---|---|
| Set `keep` to `old value` | 0 |
| Set `keep` to a string of 256 characters | `F0909E03` |
| Get `keep` | "Global string 'keep' not found" |

It fails when the table has too little room left, and also when the name or the
value has more than 255 characters, with the same error although the table isn't
full.

**Way round:** keep a copy of the old value, and set it again if the call fails.
Keep names and values to 255 characters.

### Names beginning with characters 128 to 255

Panos stores some common beginnings of names as one character: 128 for `Context$`,
then `File$dfs:-`, `File$`, `Program$`, `Alias$`, `CLI$`, and 134 for `Link$Lib`.
Nothing stops a program from setting a name that begins with such a character
itself:

- with 128 to 134, the name is the same as one with that beginning: `<128>x` is
  `Context$x`;
- with 135 or more, `GetGlobalStringName` looks past the end of its table
  (`0A8AD`). For a name beginning with character 144 it returned `F0910E01`, "User
  string result buffer is too small", with plenty of room, so a program that lists
  the strings until it gets an error stops there. What comes back depends on what
  follows the table in memory.

**Way round:** begin names with an ordinary character.
([issue 8](https://github.com/rob-smallshire/acorn-32016-notes/issues/8))

## Errors and their messages

The texts of Panos's error messages come from the file `!PError` (version 1.40/01,
3 July 1986), which Panos reads once, when it starts, from the current directory
or else from `$`.

### Loader errors 5 to 7 are one message out

`!PError` has two lines numbered `0404`, so the second is never used and every later
Loader line has a number one too low:

| Error | Message given | Message meant |
|---|---|---|
| `F0404E05` | Cannot run system image | Inappropriate file type for Run |
| `F0404E06` | Cannot run device driver image | Cannot run system image |
| `F0404E07` | Error 16_7 | Cannot run device driver image |

The messages given were seen by calling `GetErrorMessage`. Those meant are worked
out from the order of the lines, and agree with the code for error 5, which `03B1B`
returns when what it was asked to load isn't an ordinary file. The Loader does make
an error 7 (`04573`), though the file has no line for it.

Real images show it too. Run on Panos 1.40 in Beebium 0.30.0, an image whose purpose
word says it is a system image (3) gave "Cannot run device driver image", and a
device driver (2) gave "Error 16_7" (panos-pcc).

**Way round:** renumber the last three Loader lines of `!PError` to `0405`, `0406`
and `0407`. Not yet tried on a running system.

### A `%` in a name cuts the message short

A `%` in a message's text stands for the information kept with the error, usually
a name. But `%` in that information also divides it into pieces, for texts with
more than one `%`, and no text in 1.40's file has two. So for a file called
`50%off` the message is `File '50' not found`. `GetErrorInformation` gives the
whole name.

### Also useful to know

- The information is kept for only the last five errors. Bits 28 to 30 of the error
  number say which, 1 to 5, or 7 for none, so the same error can have different
  numbers, such as `90303E03` and `A0303E03`. Compare errors without those bits.
- If the information has since been replaced, `GetErrorInformation` returns 0 and an
  empty string, and the message has `<unknown>` in its place.

([issue 9](https://github.com/rob-smallshire/acorn-32016-notes/issues/9))

## Time and date: no year after 1999

Panos 1.40 accepts only the years 1910 to 1999, and Econet dates stop in 1996: see
[dates.md](dates.md), which has the details.
([issue 10](https://github.com/rob-smallshire/acorn-32016-notes/issues/10))

A day of 0 is accepted in a date (`00C75`). ([issue 27](https://github.com/rob-smallshire/acorn-32016-notes/issues/27))

## IO's streams

### When memory runs out, `FindInput`, `FindOutput` and `FindUpdate` open the null stream

IO's null stream stands for "nothing is selected", and using it should give an
error: with nothing selected, `CurrentByte` gives `F0303E02`. If there is no room in
the heap for another stream, `FindInput` and the others return the null stream as if
it were a new one, with no error, and open the device on it. In the test, 168
streams with short names filled the heap. After the last `FindInput`, `CurrentByte`
with nothing selected returned a byte from that device.

So a program running out of room sees no error, and any later use of an unselected
stream goes to the wrong device. The procedure that finds a free stream (`0DDF5`)
returns the null stream when there is none. Its caller (`0E0EE`) checks for `NIL`,
which never comes, so error 6, "no streams", can't be reached.

**Way round:** close streams when they are finished with, and leave some of the
heap free.
([issue 2](https://github.com/rob-smallshire/acorn-32016-notes/issues/2))

### `CloseStream` leaves a closed stream selected as the control or error stream

`CloseStream` deselects a stream that is the selected input or output, but not one
that is the control or error stream (`0E1BB`). After `SetErrorStream(s)` and
`CloseStream(s)`, `ErrorStream` still returns `s`, with no error, and using it gives
`F0303E02`, a bad stream.

It can do harm later too. A handle is the address of the stream's record, and a
closed stream's record is used again. The next stream opened can get the same
handle, and so become the error stream without being selected.

**Way round:** before closing such a stream, call `SetControlStream` or
`SetErrorStream` with another.
([issue 4](https://github.com/rob-smallshire/acorn-32016-notes/issues/4))

### `SelectInput` and `SelectOutput` forget the old stream when they refuse a new one

Given a stream of the wrong kind, they return an error but have already cleared the
selection (`0E1F6`). **Tried on Panos 1.40 in Beebium:** after `SelectInput` was
given an output stream and returned `F0303E05`, `InputStream` returned `F0303E01`.

**Way round:** after a failed `SelectInput` or `SelectOutput`, select the old stream
again. ([issue 27](https://github.com/rob-smallshire/acorn-32016-notes/issues/27))

### Quirks of the console streams and device types

These aren't all faults, but a port may meet them.

- **After an error in reading, a console stream can't be read again.** ESCAPE counts
  as an error (`F0303E17`), and so does CTRL-D, the end of the file (`F0303E09`).
  Every later read of that stream gives `F0303E05`: close it and open another. The
  one exception is an end of file found by `CurrentByte`, which can be found again.
- **A block write to an input stream such as `kb:`, or a block read from an output
  stream, gives `F0303E05`** and a count of 0.
- **`StreamType` and `DeviceType` disagree about the screen.** `DeviceType` gives
  fixed numbers for `tt:`, `vdu:`, `rawvdu:` and `bbc:`: 80 columns and 24 rows,
  in any mode. `StreamType` asks the host with OSBYTE 160 and gives the *last*
  column and row of the text window, counted from 0, so add 1 to each.
- **`FullDeviceType` fills ten words, but for the console and null devices six of
  them are never set**, and hold whatever was on the stack. For the names `input:`,
  `output:`, `control:` and `error:` it changes only the first three words.
- **A tab with no tab stops set writes spaces up to column 256.** Every column from
  256 on counts as a stop, and there may be no others.
- **CTRL-L (12) doesn't clear the screen on `tt:` or `vdu:`.** It starts a new line
  and writes `[0C]`. Use `rawvdu:` ([screen.md](screen.md)).
- **An alias for a device is a global string.** `Context$fred` with the value
  `adfs:$.fred.` makes `fred:report` mean `adfs:$.fred.report`. An alias can lead to
  another, up to ten deep, and a circle gives an error.

([issue 5](https://github.com/rob-smallshire/acorn-32016-notes/issues/5))

## The console driver: ESCAPE while typing a line leaves the printer off

While the console driver reads a line, it turns off output to the printer with
OSBYTE 3 and the value 4. At the end of the line it puts back the old value, except
when ESCAPE ends the line (`14B6F`). The host is then left with 4 as its OSBYTE 3
setting, and VDU 2 has no effect. This was seen in the OSBYTE calls the driver made,
not with a printer.

**Way round:** after ESCAPE, call OSBYTE 3 with the value wanted, usually 0
([calling-panos-from-c.md](calling-panos-from-c.md)).
([issue 6](https://github.com/rob-smallshire/acorn-32016-notes/issues/6))

## The printers: `lp:`, `rawlp:` and `printer:`

Faults in modules 42 and 43, the printer devices.

- **A printer name with `#` hangs Panos if the BBC Micro has no Econet.** A `#` asks
  for a printer on a network, as in `lp#Spool:`. Panos sends a packet with OSWORD 16
  and then calls OSBYTE 50 until bit 7 of the answer is clear (`137F3` to `1380D`).
  With no network filing system nothing answers that call, X comes back as 255, and
  the loop never ends. **Tried on Panos 1.40 in Beebium:** on a Model B with DFS and
  ADFS but no NFS, `copy Hello-mod lp#Spool:` had not given the prompt back after 60
  seconds of the machine's time.
- **Printing looks for ESCAPE, but does nothing about it.** While it prints its
  buffer (`1404B`), the driver calls OSBYTE 0 after each 20 characters and compares
  the result with 0, but both outcomes go to the same place (`140D4` to `140E0`). It
  also tests for exactly 20 (`140B9`), and the spaces of an expanded tab are counted
  before the test, so a tab can take the count past 20. After that it never matches,
  and the call isn't made again until Panos is restarted.

**Way round:** give a network printer's name only on a machine with Econet, and
don't count on ESCAPE to stop printing.
([issue 23](https://github.com/rob-smallshire/acorn-32016-notes/issues/23))

A network printer that isn't there gives no error either: the result of the call is
compared with 0 as a number without a sign, so it is never less (`13BFF`).
([issue 27](https://github.com/rob-smallshire/acorn-32016-notes/issues/27))

## The BBC Micro's events: lost without a sign when the queue is full

Faults in module 29 (at `0B1EC`), which takes the BBC Micro's events.

- **A full queue isn't noticed, and new events overwrite the oldest.** Events that
  can't be dealt with at once go in a queue. Before one is added, the number of free
  places is checked (`0B23A`):

  ```
  CMPQD 1, 48(SB)
  BLO   store it
  ```

  The number of free places is only the lower half of that long word; the upper
  half is the size of the queue, so the word is always more than 1. The count goes
  on down past 0, and new events are written over those not yet dealt with. The code
  for the last free place and for counting lost events is never reached, so **a
  program never gets event 128, "events lost"**. `CMPQW` would put it right.
  **Tried on Panos 1.40 in Beebium:** a program declared a handler for the ADC's
  event (3), turned it on with OSBYTE 16, and stayed in its handler while more came.
  The queue's size was 16, and its free places went from 16 down to 0, then 65535.
- **Every event that is turned on is queued, wanted or not.** Panos asks Handler
  whether anything waits for the event. The answer is stored at `22(SP)` while three
  registers are still on the stack (`0B217`), and read at `22(SP)` after they have
  been taken off (`0B235`). So the byte read is part of the event's number, and
  always 0.
- **"Events lost" and "other event" are the wrong way round.** In Handler, event 128
  (events lost) is number 10 inside Panos, and 255 (any other) is 11. Module 29 uses
  10 for any event above 9 (`0B1F6`), and 11 for events that are lost (`0B269`).
- **One call leaves 4 bytes on the stack.** The procedure at `0B988`, which calls a
  program's procedure for a file with its information, takes 16 bytes of parameters
  off the stack, but has 20 (`0B9D1`). The next procedure that ends with `EXIT` puts
  it right, so it doesn't show.

**Way round:** keep event handlers short, and turn on only the events wanted, as a
program can't learn that it has missed some.
([issue 26](https://github.com/rob-smallshire/acorn-32016-notes/issues/26))

### The TV field pulse is never counted, and fills the queue

The TV field pulse (event 4) comes 50 times a second. Module 29 has code to put it
in the queue only once, and to count those that come before the program takes it.
The count should be given to the handler as X. In 1.40 the count never leaves 0
(`Event` in `TrapHandler`, `0B1EC`): one is added only if it isn't 0 already, and
nothing else adds to it.

```
CMPQD 0, 68(SB)
BEQ   put it in the queue
ADDQD 1, 68(SB)
```

So each pulse takes a place in the queue, and X is always 0. Acorn's 1.42 adds one
first, and puts the event in the queue only if the count is then 1.

**Measured** on Acorn's 1.40 in Beebium 0.30.0 with 1 MB. A program declared a
handler for event 4, and the first time it was called it stayed busy until 40
pulses had come, counted with `ControlEventVariable`. Of 63 pulses, the handler was
called 63 times, and the largest X it was given was 0. It should have been called
once for all those that came while it was busy, with their number as X. That is what
the code is evidently for; no manual was checked. Not tried on 1.42 or on a real
machine.

**Way round:** count the pulses with a variable, using `ControlEventVariable` with
action 1, as that count is right.
([issue 34](https://github.com/rob-smallshire/acorn-32016-notes/issues/34))

## Handler: events and errors

Faults in module 32.

- **"Cannot resume program" can never happen.** Before a program goes on after an
  error, Handler should check that its program counter, stack pointer, frame pointer
  and module are all known (`0CF10`). It finds which are missing with `ANDD` and then
  branches with `BNE`, but `ANDD` doesn't set the Z flag, so the branch uses the flag
  of an earlier `CMPQD`, and the program always goes on. Tried with nine values of
  the validity word, most with something missing: it resumed every time. The code,
  at `0CF13`:

  ```
  MOVD 0(12(FP)), R0
  COMD R0, R0
  ANDD H'17, R0
  BNE  *+4
  ```

  A `CMPQD 0, R0` before the branch would fix it.
- **A new program's event status isn't set.** A program that is called gets a new
  frame for its events (`0D2F3`), but the two words holding each event's status are
  left as whatever was in the heap. So until the program has called
  `SetEventStatus` for an event, `EventStatus` can give the wrong answer for it.
  The events themselves carry on as they were.
- **`DeclareEventHandler` with a wrong action loses 12 bytes of store.** The
  handler's record is allocated before the action is checked (`0D625`, `0D680`), and
  isn't given back.

([issue 15](https://github.com/rob-smallshire/acorn-32016-notes/issues/15))

- **`ControlEventVariable` checks the address before the action** (`0D4BC`), so a
  wrong action can give the error for an address. ([issue 27](https://github.com/rob-smallshire/acorn-32016-notes/issues/27))

## Program: running other programs

Faults in module 37.

- **`XRun` never returns after a program that ends well.** If `Run` gives an
  error, `XRun` signals it as it should. If not, it goes on to `10E8B`, the
  compiler's check for a function that ends without a `RETURN`, which stops the
  caller. The Modula-2 source of 0.12 has the same procedure, its `RETURN` missing
  too. Called directly, `XRun` stopped each time the program had ended well. `Run`
  and the other X procedures are fine: **use `Run`**.
- **`Execute`, `CallRunOrObey` and `Invoke` can fail without running the program.**
  For a name with no extension, the procedure that looks for `name-cmd` and
  `name-rif` (`10F3E`) takes a result from its caller, treats a negative one as an
  error and returns it (`11036`), but the caller (`11083`) never sets it. With the
  stack filled with `16_80000000`, `Invoke` returned `16_80A00000` and ran nothing.
  After several ordinary calls it was 0 or positive and all was well, so this may be
  rare. Clearing that word at the start of `Execute` would fix it.
- **`CallProcedure` and `Call` aren't written.** They always give "Dynamic Call
  mechanism is not implemented" (`10DAD`).

([issue 17](https://github.com/rob-smallshire/acorn-32016-notes/issues/17))

## The Loader: loading and linking `-rif` files

Faults in module 19. Acorn's code did each of these in the emulator.

- **A program can be run although it is only partly linked.** Besides its link
  tables, a `-rif` file lists places in its constants and variables to relocate. The
  procedure that does them (`03F26`) returns an error if one needs a name that isn't
  found, or is wrong in another way, but its caller overwrites the result without
  looking at it (`04437`, then `04447`). The rest of the list isn't done, and the
  program starts. In a test the first place needed a procedure that doesn't exist:
  the program ran, and the next place still had its value from the file. The same
  missing name in a link table gives the proper error, `0402`. The 1984 source (0.12)
  does check here.
- **A procedure used as data gets the wrong address.** A name that should be data
  but is a procedure's should have the address where the procedure's code begins.
  The instruction at `039AD` is `ADDD 8(R0), R0`, but the module is in R6, so it
  should be `ADDD 8(R6), R0`: it adds a word from the start of memory instead of the
  start of the module's code. In a test the address came out as `11`, not `61011`.
  None of the 36 programs tried uses this.
- **`DeclareData` and `DeclareProc` overwrite the stack if the module's name has
  more than 255 characters.** It is copied to a buffer of 256 bytes without a check
  (`03674`). With 300 characters the call never came back.
- **A procedure whose own name begins with X can't be found by that name.** An X is
  always taken to mean the version that signals its errors (`0381B`). After
  `DeclareProc` for `Xylo`, a program that wants `Xylo` gets error `0402`, and
  `XXylo` finds the signalling one.
- **The names in an image are checked only where they begin** (`03C54`). One can go
  on past the end of the names, and if an image has no names at all, nothing is
  checked. ([issue 27](https://github.com/rob-smallshire/acorn-32016-notes/issues/27))

Also useful to know:

- A word in the header, at offset 64, says what an image is for: 0 a program, 1 a
  program that ESCAPE doesn't end, 2 a device driver, 3 a system image. The last two
  can't be run. In 0.12 the word was reserved.
- A program in `store:` is run where it is: its code stays in the file, and only its
  constants and variables are copied.
- A program can put a procedure of its own in place of one of Panos's, for the
  programs it runs: `DeclareProc` with the same module and name, as those are looked
  in first.
- **The word before each module's link base is its condition handler**, and the
  Loader reads it for every module. A linker must put it there (panos-pcc).
- The format of a `-rif` image is described in full in
  [Acorn's relocatable image format](https://github.com/rob-smallshire/panlink/blob/master/docs/acorn-relocatable-image-format.md),
  from panlink, a linker for modern computers whose images are the same, byte for
  byte, as those of Acorn's `link` 1.12 for the 19 programs compared. Images written
  by hand from that description, using all seven kinds of relocation, ran on Panos
  1.40 in Beebium 0.30.0. Nothing has been tried on a real machine. (panos-pcc.)

([issue 20](https://github.com/rob-smallshire/acorn-32016-notes/issues/20))

## DecodeArg: reading a command's arguments

Faults in module 35, which commands use to read their arguments against a key
string. The examples give a key string, then what the user types.

Ones a user could meet:

- **A `/L` argument can be cut short.** Its text should go on up to the next name of
  a keyword, but a `-` inside a word counts too (`0F499`). With `Opt/L LISt/S`,
  `make a-list of it` stops at `make a`, `-list` is taken as the switch, and then
  there is an error, as `of` can't be attached to a keyword.
- **An apostrophe or a `"` inside a word starts a quotation in a `/L` argument.**
  To find where the text ends, the same code (`0F499`) takes any `'` or `"` as the
  start of a quoted word, not only one that begins a word. Without a second one,
  there is the error "Missing trailing quote" (`80E0EE13`): `I don't know` with
  `a/l`. With a second, the text between is taken as quoted: with `a/l,b/k`,
  `Don't -b x isn't` gives all of it to `a`. `/R` arguments and plain ones allowed
  `don't`. Measured on Panos 1.40 in Beebium 0.30.0, 1 MB, at the prompt and from a
  C program calling `DecodeInit`; not tried on 1.42 or a real machine. A command
  file without `.key` is affected, as its arguments are one `/L`
  ([commands.md](commands.md#an-apostrophe-in-a-command-files-arguments)).
  ([issue 43](https://github.com/rob-smallshire/acorn-32016-notes/issues/43))
- **An option can become impossible to give by its whole name.** The search stops
  with "ambiguous" at the second name a word is short for, even if a later one is
  exactly that word (`0E729`). With `FOrce/S FOrmat/S FO/S`, `-fo` is ambiguous; with
  `FO/S` first, it works.
- **An unknown argument's name is lost from the message.** When a value is asked
  for, any error has its information replaced by the text of the value (`0E829`, and
  for example `10423`). For "Keyword '-nosuch' not known" there is no value, and the
  pointer to its text was never set: the name was lost, and other errors were given a
  few stray bytes, or the value from the call before, as their information.
- **A comma at the end gives the wrong message.** `1,` with `a/?` gives "Cannot
  attach '' to a keyword" (24), not "Missing argument after comma" (38), which is
  there and is used for `1,-b` (`0F85C`). The word for the message is NIL, so its text
  comes from address 0. `- b` with `a b/S` does the same with error 30.

Checks that don't work:

- **`/R/3` is accepted.** "/R can only have one argument" (39) can never happen: the
  check looks at the keyword's type before it has been set (`0ED64`).
- **`no` works for every keyword,** not only those with `/N`. The option is stored
  (`0EE70`) but nothing reads it: with just `Name`, `-noname` is accepted.

Store that isn't given back, each time the same arguments are decoded and ended: the
extension of a `/E` keyword, such as the `-mod` in `Source/E-mod` (`0FAD0`); a copy of
the word for each `-noname` (`0F5D9`); the string of a quantity, such as the `3` in
`a/3` (`0ED2A`); and each default value the user replaces (`0F0C4`). After an error
in the key string, the keyword being read is lost too. This matters only to a program
that decodes arguments many times.

([issue 16](https://github.com/rob-smallshire/acorn-32016-notes/issues/16))

Two more places lose store: the word that begins a text for `/L` or `/R` (`0F499`),
and one of two arrays if there is room for only that one (`0F14B`). And getting a
string argument into an array with no elements writes a zero byte there (`0E8A9`).
([issue 27](https://github.com/rob-smallshire/acorn-32016-notes/issues/27))

## Command: the command interpreter

Faults in module 39 (a long name to `.obey` hanging Panos, errors in `<name>`
ignored, a command file's result never set, and an alias that runs part of itself)
are in [commands.md](commands.md#faults-in-the-command-interpreter).
([issue 18](https://github.com/rob-smallshire/acorn-32016-notes/issues/18))

## Two X procedures never get their last argument

Programs reach Panos's procedures through a piece of code that passes their
arguments on, taking the number of words from a table. Two entries are one too
small, so the last argument is never passed on and the procedure uses whatever is on
the stack in its place. The versions without the X are right.

| Procedure | Words of arguments | In the table |
|---|---|---|
| `GlobalString.XGetGlobalStringName` | 4 | 3 |
| `File.XInitDirRead` | 7 | 6 |

- **`XGetGlobalStringName` can't be used.** Its last argument is the number of the
  string. Asked for the first two strings, it signalled "Global string '<unknown>' not
  found" each time; `GetGlobalStringName` finds them.
- **`XInitDirRead` gets the wrong length for the extension**, which may not show if
  the extension is empty.
- **4 bytes are left on the caller's stack** after `XInitDirRead`, as the same number
  is used to put SP right. A procedure that ends with `EXIT` doesn't notice.

**Way round:** call `GetGlobalStringName` and `InitDirRead`, and look at the result.

The table has a byte for each procedure, at `18F74` in the 1.40 program image; these
are entries 240 and 169, and the procedures end in `RXP 16` and `RXP 28`. The code
that reads the table is in module 29, just before `0B87E`. **Checked differently from
the rest of this page:** with small programs in 32016 code on Panos 1.40, in Beebium.
The one for `XInitDirRead` ended with the change in SP as its result, which was -4.
Not yet tried on a real machine.
([issue 21](https://github.com/rob-smallshire/acorn-32016-notes/issues/21))

## Convert

- A number can have two bases: `10_16_FF` is accepted as 255. There is a check for a
  second base, but it never works (`106FF`).
- If the string is too short for the number, `CardinalToString` returns an error,
  but `IntegerToString` stops the program with a range error.

([issue 7](https://github.com/rob-smallshire/acorn-32016-notes/issues/7))

## Internal modules

- **Debug:** in its strings, `*"` prints `'` and `*'` prints `"`, the wrong way
  round.
- **Strings:** the procedure that takes out part of a string (`01C26`) checks both
  its arrays one place too late. One element past the end of either can be read or
  written before the program is stopped.

([issue 7](https://github.com/rob-smallshire/acorn-32016-notes/issues/7))

- **Dump** ignores an error in closing its file, so the end of a dump can be missing
  without any sign (`16E73`). ([issue 27](https://github.com/rob-smallshire/acorn-32016-notes/issues/27))
