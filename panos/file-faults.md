# Faults in Panos's files and streams on them

Faults in the parts of Panos 1.40 that deal with files: wildcards, the `File`
module, streams on files, and the device `store:`. A C program meets them when it
calls Panos directly ([calling-panos-from-c.md](calling-panos-from-c.md)), and may
meet some through the C library, which is built on them, or through commands such as
`copy` that use them. [library-faults.md](library-faults.md) has the faults in the
rest of Panos.

Like those, they were found by [drdpj](https://github.com/drdpj) by decompiling
Panos 1.40 to C and calling Acorn's own code in Beebium's emulated 32016, with the
machine and some other modules replaced by scripted stand-ins. **None has been tried
from a C program or on a real machine.** The hexadecimal addresses in brackets are
offsets in the 1.40 program image. Each entry links to the issue that reported it.

## Wildcards: `Wild.Replace`

`Wild.Replace` makes a new name from an old one: `Hello*`, `Hello1` and `Bye*` make
`Bye1`. `File.FileReplace` uses it, for commands that copy or rename with patterns.

### If the last `*` stands for nothing, memory is overwritten

This is an ordinary case: the pattern `Hello*` with a file called `Hello`. The result
is wrong, and memory after the array for the new name is overwritten. With an array
of 60 bytes:

| Old pattern | Name | New pattern | Length returned | Array afterwards |
|---|---|---|---|---|
| `Hello*` | `Hello1` | `Bye*` | 4 (right) | `Bye1` |
| `Hello*` | `Hello` | `Bye*` | 4 (should be 3) | `Bye`, then zeros to at least 200 bytes from its start |
| `$.a.Hello*` | `$.a.Hello` | `$.b.Bye*` | 8 (should be 7) | `$.b.Bye`, then zeros in the same way |

It returns 0, so the caller isn't told. An array of 8 bytes fares the same. How much
is overwritten, and with what, depends on what was on the stack: another call went on
until the test stopped it.

The matcher (`16574`) records where each `*` began and how many characters it stood
for, and stops at the end of the name. A `*` left over at the end of the pattern is
accepted (`1667F`), but no record is made for it. `Replace` (`166F3`) then works out
the length by taking away the number of records rather than of `*`s, so it is one
too many, and copies the characters for each `*` of the new pattern (`16829` to
`16861`) using, for the last, a record that was never set. Its check for room used
the wrong length, so doesn't help. **A fix:** after the match, make a record of
length 0 for a `*` left over.

### A `?` after a `*` gets the wrong character

The code at `16899` looks at the record before the right one:

| Old pattern | Name | New pattern | Result | Should be |
|---|---|---|---|---|
| `*?` | `xyz` | `*?` | `xy` and a zero byte | `xyz` |
| `a*b?` | `a12bZ` | `c*d?` | `c12d` and a zero byte | `c12dZ` |

**Way round:** avoid copying or renaming with a pattern whose last `*` may stand for
nothing, or with a `?` after a `*`.
([issue 11](https://github.com/rob-smallshire/acorn-32016-notes/issues/11))

### A new name that just fits gets a zero byte after the array

If the new name fills the array exactly, `Replace` writes a zero byte after its end
(`166F3`). Give it an array a byte longer than the name can be.
([issue 27](https://github.com/rob-smallshire/acorn-32016-notes/issues/27))

## The `File` module: directories and names

Smaller faults in module 21.

- **A directory read that is interrupted loses memory.** If an event is waiting,
  `PhysicalDirRead` and the others stop at once and return its error. The rest of
  the driver's list of files, 48 bytes for each, is never given back (`04E30`,
  `04ECA`).
- **Reading a directory doesn't check that the heap had room.** `Storage.Allocate`
  gives the address `80000000` when there is none, and a record is written there.
  This affects `InitDirRead`, `Expand` and `ExpandWithInfo` (`05617`, `05E51`).
  From reading the code, not tried.
- **Capitals matter in one place.** Names are compared without regard to capitals
  everywhere else, but on a device that doesn't keep extensions in directories of
  their own, the extension is compared exactly (`05D82`). So `*-txt` doesn't find
  `README-TXT` there. ADFS isn't affected.
- **`InitDirRead` accepts a directory name ending with `-`, and then gets it wrong
  on ADFS.** For a directory `Src`, reading `$.Src-` gives an error if there are any
  files with extensions in it, and asking for one extension says there are no files.
- **`IsWild` with a count of 0 doesn't stop.** It takes the last character as the
  count less 1, so it goes on until it finds a zero byte or a wild character
  (`06D21`).

([issue 12](https://github.com/rob-smallshire/acorn-32016-notes/issues/12))

## A long name overwrites the stack

To open a file, Panos copies the last part of its path to an array of 15 characters
on the stack (`SplitLeaf` in `HostFiles`, at `0890A`). Nothing checks that it fits.
The filing system then refuses the name, but by then the stack has been overwritten.
From about 88 characters that reaches the saved registers and the return address.
After a trap, the registers in the error message held the letters of the name.

So **opening or deleting a file whose name has a last part of about 80 characters or
more can crash Panos**, where it should say "Bad name". It is the same from a program
and at the prompt.

Unlike most of this page, this was measured, not only read: on Acorn's Panos 1.40 in
Beebium 0.30.0 with 1 MB, on ADFS, with names of files that weren't there.

- At the prompt, `.obey` with a name of 90 `a`s gave "Address translation trap".
  With 60, 80, 95 and 100 to 120 it gave "Bad name".
- With `b`s, it failed at each length from 88 to 93. Once it gave "Panic:
  Store.SystemDeallocate fails", and once it went to the BBC Micro's prompt.
- A C program that opened or deleted files with names of 11 to 120 characters, one
  after another, stopped with an address translation trap.
- Which lengths fail depends on what is on the stack. Acorn's 1.42 has the same
  fault, and failed with 80 and with 95 to 120. A build from drdpj's reconstructed
  source, with some unused code added, failed at 100.

`.run` with 120 characters, and `copy` with 100, gave the right error. Names much
longer than 124 characters typed to `.obey` or `.run` meet a different fault: see
[commands.md](commands.md#faults-in-the-command-interpreter). It hasn't been tried
on a real machine. drdpj has corrected it in
[panos-modula2-fixed](https://github.com/drdpj/panos-modula2-fixed).

**Way round:** keep the names of command files short. In a program, checking the
length of the last part before giving a name to Panos should avoid it, as no DFS or
ADFS name is longer than 10 characters, but that hasn't been tried.
([issue 33](https://github.com/rob-smallshire/acorn-32016-notes/issues/33))

## Streams on files

The stream procedures for files, in module 31.

### `SBlockRead` can copy memory without end

`SBlockRead` first copies what is left in the stream's buffer, which it works out as
the number of bytes read from the file less the position in the buffer (`0C451` to
`0C457`). **If the position is the larger, the result is negative, and is then used
as a count of bytes to copy.** Two ways there were found, and in both the call never
came back and the test had to stop it:

| Stream | Steps |
|---|---|
| `FindUpdate`, on an empty file | write 3 bytes, then read 10 with `SBlockRead` |
| `FindInput`, on a file of 300 bytes | `SetFileOffset` to 900, then read 10 with `SBlockRead` |

- **Writing at the end of an update stream** is the likelier. The bytes written are
  in the buffer, but aren't counted as read from the file. `SetFileOffset` or
  `SFlushOutput` before the read avoids it.
- **Moving past the end** matters only for a file of 1 to 2,048 bytes open for
  input, which is held in memory whole.

`SReadByte` isn't affected: it compares properly, and gives the error for the end
of the file. **A fix:** use 0 when the position is past the bytes read.
([issue 13](https://github.com/rob-smallshire/acorn-32016-notes/issues/13))

### Smaller faults

- **`SFlushOutput` moves an update stream on.** It writes back everything in the
  buffer, what was only read included, and carries on from the end of that. Open a
  file of 3,000 bytes with `FindUpdate` and read one byte: the offset is 1. After
  `SFlushOutput` it is 512 (`0C371` to `0C39C`).
- **Moving an update stream to the end of its file gives an error, though it has
  moved.** `SetFileOffset` fills the buffer after it moves, and there is nothing to
  fill it with, so it returns `F0303E09`, the end of the file, unless the end was
  already in the buffer (`0C74B`). This is the usual way to add to a file: ignore
  that error there.
- **After an error, `SBlockRead` can say it read everything.** On a stream that is
  only for output it returns `F0303E05`, but leaves the count of bytes done at the
  number asked for.
- **`BytesOutstanding` can be negative.** For a file of 300 bytes open for input,
  moving to 900 and then asking gives `FFFFFDA8` (`0C771`).

([issue 14](https://github.com/rob-smallshire/acorn-32016-notes/issues/14))

## The device `store:`

`store:` keeps files in memory (module 48). Acorn's code did each of these in the
emulator.

- **A file that is open can be deleted, or replaced by opening its name for
  output.** Nothing checks whether it is open (`152AF`, and `1571B` for output);
  opening for update does check (`1556F`). The stream keeps the address of the old
  record and data, which are back in the heap. In a test a file was opened for
  input and deleted, and another saved: the stream then read the other file's
  contents. Closing a stream that writes would change the freed record too.
- **`SBlockRead` never comes back from reading at the end of a file that has spare
  room.** A file being written gets its store in pieces of up to 16,384 bytes. In
  the loop at `16364`, if the stream is at the end of the file but the piece goes
  on, no bytes are copied and the loop starts again. To see it, open a file for
  update, write 5 bytes, go back to offset 2, and read 10. A file closed after it
  was written has its last piece end where the file does, so is safe.
- **Loading a file that is still being written can overwrite memory.** The check
  for room (`15A32`) uses the length the file had when last closed, 0 for a new
  one, but the copying (`15AEA`) uses the whole size of each piece. With pieces of
  384 bytes, for the test, loading a file of 5 bytes into a buffer of 8 changed
  384. In Panos itself the pieces are up to 16,384 bytes.
- **A directory can be renamed to a name inside itself**, such as `Dir` to
  `Dir.In`, with no error. Then neither name can be found, and the store isn't given
  back. The messages have one for this, `0f21`, but it isn't used here.
- **A new directory is locked.** `CreateDirectory` sets its attributes to 0
  (`1536C`), and for this device the lock bit is kept the other way round. So it
  can't be deleted or renamed until its attributes are changed.
- **`^` isn't understood in a path that begins with `$` or `&`.** `Dir.^.a` finds
  `a`, but `$.Dir.^.a` gives an error, as such paths skip the call that takes out
  each `^` (`15834`).
- **Renaming to a name of more than 16 characters is a range error**, which stops
  the program. Creating a file with such a name gives the proper error (`0f13`),
  but the store allocated for it is never given back.

Not a fault, but unexpected: a block read that ends exactly at the end of the file
gives the end-of-file error, though all of it was read.
([issue 19](https://github.com/rob-smallshire/acorn-32016-notes/issues/19))

Three more, of which the first two were **tried on Panos 1.40 in Beebium**:

- **With ten files open, `FindOutput` gives an error but leaves the file** (`151F9`).
  The eleventh returned `F0F0FE17`, and `GetFileInformation` then found the new,
  empty file.
- **A stream can be moved past the end of its file** (`161F6`). With a file of 1
  byte, `SetFileOffset` to 100 gave no error, and `BytesOutstanding` then said
  `FFFFFF9D`. If the stream can write, what lies between is whatever was in memory.
- **`CreateDirectory` returns the clock's error if the time isn't set**, though it
  has made the directory (`1536C`).

([issue 27](https://github.com/rob-smallshire/acorn-32016-notes/issues/27))

**A file renamed to 16 characters is lost when it is opened for output.** A new file
in `store:` can have a name of at most 15 characters, but renaming (`158A4`) lets 16
through, as that is the size of the field. `FindOutput` deletes the old file first
(in `Open`, `1564A`), and only then makes the new one, which `Create` (`151F9`)
refuses. Tried from C on Panos 1.40 in Beebium 0.30.0:

| Call | Result |
|---|---|
| make `store:short`, 5 bytes | |
| `RenameFile` to `store:abcdefghijklmnop` | 0 |
| `FindInput`, `BytesOutstanding` | 0, and 5 bytes |
| `FindOutput("store:abcdefghijklmnop")` | `80F0FE13`, `BadFileName` |
| `FindInput` | `80F0FE03`: the file isn't found |

Not tried on 1.42 or on a real machine.

**Way round:** use names of 15 characters at most in `store:`.
([issue 39](https://github.com/rob-smallshire/acorn-32016-notes/issues/39))

**A write that fails with memory nearly full makes Panos stop when the file is
deleted**: "Panic: Store.SystemDeallocate fails". If something else has that store by
then, it may be damaged instead. A file grows by an extent, of 16 bytes and the data.
`NewExtent` (`1515C`) asks for 16,400 bytes, or as many as the largest free block
has. If that is 16 or fewer, there is no room for data, so it gives the block back and
returns the error `0f06`, but leaves the block's address in the file's list.
`FreeExtents` (`151DA`) then follows it. Tried from C on Panos 1.40 in Beebium 0.30.0:

1. `FindOutput("store:short")`, which gives the file its first extent.
2. Take all of the heap, then free a few blocks of 12 bytes that aren't side by side.
3. `SBlockWrite` of 20,000 bytes: `80F0FE06`. `CloseStream` gives 0.
4. Free the heap.
5. `DeleteFile("store:short")`: Panos stops with the message above.

Not tried on 1.42 or on a real machine.

**Way round:** after an error in writing to `store:` when memory was short, don't
delete the file or write to it again.
([issue 41](https://github.com/rob-smallshire/acorn-32016-notes/issues/41))

Not a fault, but worth knowing when memory is short: **opening a file in `store:`
takes 16 KB** of Panos's heap. With 19,712 bytes left, `FindOutput("store:abc")`
left 3,328: 16,384 bytes exactly, the size of the largest piece a file being written
gets.
(panos-pcc.) ([issue 32](https://github.com/rob-smallshire/acorn-32016-notes/issues/32))
