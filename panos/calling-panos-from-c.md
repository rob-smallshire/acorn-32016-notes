# Calling Panos's own procedures from C

Panos's library is written for its own languages, and its procedures are
described in the
[*Panos Programmer's Reference Manual*](https://chrisacorns.computinghistory.org.uk/docs/Acorn/Sci/AcornScientific_PRM.pdf).
A C program can call them directly.

**The declarations on this page are Acorn C's, for cc 1.6.** With
[PCC for Panos](../languages/pcc/pcc.md#calling-panos), include its `panos.h`
instead, or declare a procedure with `__attribute__((stdcall))`, and link with
`panos` before `c` and `pas`. The procedures, their arguments and their faults are
the same for both. They are often better than the C library's equivalents: faster, and free
of its faults.

Panos's procedures have faults of their own, among them in the heap and in IO's
streams: see [library-faults.md](library-faults.md) before relying on them.

## Declaring them

With Acorn C, declare each one `asm`, presumably because they remove their own arguments and C's
functions don't ([../languages/c/calling-convention.md](../languages/c/calling-convention.md)). Nothing
more is needed in the `link` command than the usual `c,pas`:

```c
extern int BinaryTime() asm;
```

Results come back through pointers given first, before the arguments. A negative
result is an error.

A Panos `STRING` is passed as two arguments: its characters, then its length.

```c
r = LoadFile(name, strlen(name), size, buffer);
```

Beware the linker's names: it ignores case, so a function of the program's named
`osbyte` or `stop` clashes with Panos's `OSByte` or `Stop`
([../languages/c/compiling-and-linking.md](../languages/c/compiling-and-linking.md)).

## The clock: `BinaryTime`

Hundredths of a second, as a 64-bit number. A call takes about 1.7 ms.

**If the clock hasn't been set, `BinaryTime` and `Time` give the error `F0606E00`**,
"Time not set". That was seen on a Model B+, in Beebium 0.30.0 (panos-pcc). It is
also the error for any date after 1999 ([dates.md](dates.md)).
([issue 32](https://github.com/rob-smallshire/acorn-32016-notes/issues/32))

```c
extern int BinaryTime() asm;
struct { unsigned int low, high; } now;
BinaryTime(&now);      /* a negative result is an error */
```

## The host's OSBYTE: `OSByte`

Any OSBYTE call of the BBC Micro's MOS:

```c
extern int OSByte() asm;
unsigned int r1, r2;   /* the 6502's X and Y after the call */
int cbit;              /* its carry */
st = OSByte(&r1, &r2, &cbit, a, x, y);    /* OSBYTE a with X=x, Y=y; 0 on success */
```

The calls found useful so far:

| Call | Result |
|---|---|
| `128, 255, 0` | `r1` is the number of keys waiting |
| `129, cs & 255, cs >> 8` | waits up to `cs` centiseconds: `r1` the key and `r2` 0, or `r2` 255 if none came |
| `4, 1, 0` | cursor keys give 136 to 139 and COPY 135; `4, 0, 0` restores |
| `225, 128, 0` | function keys give 128 (f0) upwards; `225, 1, 0` restores |
| `229, 1, 0` | ESCAPE gives 27 instead of ending the program; `229, 0, 0` restores |
| `134, 0, 0` | `r1` the text cursor's column and `r2` its row, counted from the text window's corner (CambZ) |

The keyboard calls are described fully in [keyboard.md](keyboard.md). Restore
what you change before the program ends.

## Whole files: `LoadFile`, `SaveFile` and `GetFileInformation`

`LoadFile` (Programmer's Reference Manual 7.9) loads a whole file into memory with
one OSFILE on the host, as Panos's `copy` does. It is about five times as fast as
reading the same file with `fread` or `getc` ([speed.md](speed.md)):

```c
extern int LoadFile() asm;
r = LoadFile(name, strlen(name), size, buffer);   /* r < 0: an error */
```

`SaveFile` (7.10) writes a whole file from memory, replacing any file of the same
name:

```c
extern int SaveFile() asm;
r = SaveFile(name, strlen(name), (unsigned)length, buffer);
```

`GetFileInformation` gives, among other things, a file's length, so that a buffer
can be allocated before `LoadFile`. CambZ reads its story files and saves and
restores games with these three, and opens no file at all, which also avoids the
fault of `fopen` in a command file ([commands.md](commands.md)). (CambZ.)

## Where the manual is wrong: `Name` and `FileName`

The *Programmer's Reference Manual* (14.6 and 14.7) gives `Name` and `FileName` an
`INTEGER` result and then the `STRING`. In Panos 1.40 they are the same procedures
as `XName` and `XFileName`: two words of arguments, the buffer and its size, and the
result is the length. The arguments of every other procedure in the manual agree with
Panos's own table, apart from the two X procedures in
[library-faults.md](library-faults.md#two-x-procedures-never-get-their-last-argument).
Measured on Panos 1.40 in Beebium 0.30.0. (panos-pcc.)
([issue 32](https://github.com/rob-smallshire/acorn-32016-notes/issues/32))

## Not yet tried

- `BlockRead` and `SBlockRead` (Programmer's Reference Manual 6.17 and 6.22) read
  a block from a stream in one call. On a file, `SBlockRead` can copy memory without
  end after a write to an update stream, or after moving past the end of a small
  file ([file-faults.md](file-faults.md), drdpj).
- `DeclareEventHandler`, in module Handler (chapter 12), installs a handler for
  an event such as ESCAPE (*Beebium*).
- Whether `OS_RDCH` (SVC 5, *Panos Technical Reference* 2.1.6) has a name C can call.
