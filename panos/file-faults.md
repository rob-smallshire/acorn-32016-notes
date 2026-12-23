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
