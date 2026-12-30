# Acorn C's language and library, as they are

**This page is about Acorn's C, cc 1.6, and its library.** The language is
cc 1.6's. [PCC for Panos](../pcc/pcc.md) links with the same library, so the
library's quirks can matter to its programs too, except in the streams, `free`,
`realloc` and the start of a program, which PCC's own library replaces.

What cc 1.6 and its library do where a program written for another C might
expect otherwise. The outright faults are in [compiler-faults.md](compiler-faults.md),
and Panos's own procedures, which a C program can call, are in
[../../panos/calling-panos-from-c.md](../../panos/calling-panos-from-c.md).

## The language

- **Kernighan and Ritchie's first edition, and nothing later**: no prototypes, no
  `enum`, no `void *`, no `const`, nor any other ANSI syntax. Functions are
  defined in the old way:

  ```c
  int f(a,b)
  short a,b;
  { ... }
  ```

- **Plain `char` is unsigned**: after `c = 255`, `c < 0` is false. A `char`
  cannot hold a -1 sentinel such as `EOF`.
- **`>>` on a negative `int` is a logical shift**: `-8 >> 1` is 2147483644. C
  allows that, but programs often assume otherwise. Divide instead, or shift the
  complement and complement the result, as ITF's `arithmetic_shift` does.
- `int`, `long` and pointers are 32 bits, and `short` is 16.
- Division truncates towards zero.
- Structures can be assigned, passed by value and returned by a function.
- A function may be called with fewer arguments than it declares without upsetting
  the stack, so `printw(fmt,a,b,c,d)` can stand in for a function with a variable
  number of them.
- An initialiser over 32767 in an array of `unsigned short` gives `Warning:
  Trunction at line N`. The values seemed to be right: a table of pictures stored
  so drew correctly. Use `unsigned int` for such tables, and the warning goes.
- `sizeof` is not allowed in an array's dimension, and `+ =` with a space is an
  error, as the manual says.

## The library

- **It is thin.** There is no `time`, `memset`, `memcpy`, `bzero`, `index` or
  `signal`, and no `string.h` or `stdlib.h` (*Beebium*). Write the few that are
  needed. Functions that return `int` need no declaration; declare
  `char *malloc();` and the like yourself.
- `assert-h` and `setjmp-h` were cut to seven characters by DFS when the compiler
  was shipped: include them as `<asser.h>` and `<setjm.h>`. There is no
  `errno-h`.
- `tan` and `pow` are there, though the manual does not list them.
- **`rand()` gives only 14 bits**: in 20,000 calls, 0 to 16383. ANSI C later
  promised at least 32767, and a ported program may count on 15 bits. The first
  results are 4209, 9631, 2528, 12570, and `srand(1)` starts the same sequence again
  (panos-pcc, [issue 35](https://github.com/rob-smallshire/acorn-32016-notes/issues/35)).
- **`printf`'s `%lX` is wrong**: it prints the number in decimal followed by a
  letter X, so `%06lX` of `0xC5F` gives `003167X`. `%lx` is right, but prints
  capitals (`C5F`), as does `%x`. `%ld` and `%04X` are right. (CambZ.)
- `%g` leaves out the zero before the point, and keeps a point with nothing after
  it: `0.5` is `.5`, and `1e6` is `1.e+06` (drdpj).
- `scanf` accepts `%hd`.
- `getenv` reads Panos's global variables.
- `argv[0]` is the program's path as typed, without `-rif`: `chess` in the current
  directory, `dfs::0.chess` from a floppy. So a program can find a data file
  beside itself.
- **`getchar()` waits for a whole line**, which Panos echoes and lets the user
  edit, COPY included. Single keys are in [../../panos/keyboard.md](../../panos/keyboard.md).
  Run from a command file, a program's standard input is the command file
  ([../../panos/commands.md](../../panos/commands.md)).
- **Standard output shows control characters** instead of sending them:
  `putchar(22)` prints `[16]`. To send VDU codes, write to the device `rawvdu:`
  ([../../panos/screen.md](../../panos/screen.md)).
- **stdio is slow for files.** `fread` and `getc` take about 0.9 ms a byte
  however the read is split up, where Panos's `LoadFile` takes a fifth of that
  ([../../panos/speed.md](../../panos/speed.md)).
- **`fopen` of a disc file fails in a program run from a command file**, and
  with a `.key` line in the command file the library's start-up code writes a zero
  into Panos's own code
  ([../../panos/commands.md](../../panos/commands.md#with-key-the-c-library-writes-a-zero-into-panos-before-main)).

## Printing numbers with many digits

**`printf`, `ecvt` and `gcvt` are wrong after about 15 digits**, and stop the program
for the largest numbers. Built with cc 1.6 and `link NAME c,pas`, with each number set
by its bits so that the compiler's reading of constants plays no part:

| Number | `%.17g` | `%.16e` | Right, as `%.17g` |
|---|---|---|---|
| 1e300 | `0.9999999999999998e+N0` | `0.9999999999999998e+301` | 1.0000000000000001e+300 |
| -1e-300 | `-9.9999999999999786e-N1` | `-9.9999999999999786e-301` | -1e-300 |
| 123456789.125 | `123456789.12499999` | `1.2345678912499999e+08` | 123456789.125 |
| 1048576 | `1048575.9999999999` | `1.0485759999999999e+06` | 1048576 |
| 0.1 | `.1` | `1.0000000000000000e-01` | 0.10000000000000001 |

The last three are exact in binary. `ecvt` and `gcvt`, called for 17 digits, gave the
same wrong digits. It matters to a program that writes a number with 17 digits so as
to read back the same value. Three more faults show:

- **The largest double, 1.7976931348623157e+308, stops the program** with
  "Real overflow", for each of `%g`, `%e` and `%.17g`.
- **`%g` and `gcvt` write an exponent of three digits wrongly**: `e+N0` for 300,
  `e-N1` for -301. `N` is the character 30 after `0`, so the tens seem to be written
  as one digit. Only these two exponents were seen, but every one from 100 up would
  be affected.
- **`%.16e` of 1e300 is ten times too large.** `ecvt` gives the digits
  `09999999999999998`, with a zero first, and puts the point at 301.

`%.15g` gave the right digits for 123456789.125 and 1048576, but not for -1e-300.
Measured on Panos 1.40 in Beebium 0.30.0. (panos-pcc.)

**Way round:** none has been tried with Acorn's library. PCC's library has its own
conversion, so PCC's programs don't have these faults.
([issue 35](https://github.com/rob-smallshire/acorn-32016-notes/issues/35))

## The maths functions

Built with cc 1.6 and `link NAME c,pas`, with each argument set by its bits, and each
result printed as the bits of the `double`. Measured on Panos 1.40 in Beebium 0.30.0.
(panos-pcc.)

### `floor` and `ceil` return `int`

Acorn's `math.h` on the Panos 1.40 disc ("Specs for C-callable mathematical
functions", 1.1.0, 28-Sep-84) declares them as `int`, unlike ANSI C:

```c
extern int    ceil();
extern int    floor();
```

Included, or declared like that, they are right:

| x | `floor(x)` | `ceil(x)` |
|---|---|---|
| 2.5 | 2 | 3 |
| 0.75 | 0 | 1 |
| -1.0 | -1 | -1 |
| -2.75 | -3 | -2 |
| -4.5 | -5 | -4 |
| -8.0 | -8 | -8 |

`d = floor(x)` with a `double d` is right too, as the compiler converts the `int`.
**Declared `double`, as in later C, they give 0**, or whatever was left in F0: the
code of `C_FLOOR` leaves an integer in R0, and a caller expecting a `double` reads F0
and F1, which `floor` hasn't touched.

```
floor   ENTER   [], 0
        FLOORLD 12(FP), R0
        EXIT    []
        RXP     0
```

`ceil`, in `C_MATH`, calls `floor` with the number negated, and negates R0. As the
result is an `int`, `floor(3e9)` and `ceil(3e9)` stop the program with "Real
overflow", though a `double` could hold the result. And a program written for a
`double` result can change its meaning without a message even with `math.h`:
`floor(x) / 2` becomes a division of integers, so `floor(7.5) / 2` is 3, not 3.5.
That follows from the declaration and hasn't been tried.
([issue 44](https://github.com/rob-smallshire/acorn-32016-notes/issues/44),
correcting issue 36, which declared them `double`; [fesh0r](https://github.com/fesh0r)
pointed out the mistake.)

**Rob Smallshire's reading:** returning `int` was a poor choice on Acorn's part. It
limits the numbers that can be floored, it stops the program for a result a `double`
could hold, and it changes the meaning of ported code without a sign: a Unix program
that declares `floor` as `double` silently gets rubbish.

### `sqrt` and `pow` are wrong for simple whole numbers

| Call | Result | Right |
|---|---|---|
| `sqrt(4.0)` | 1.9999999999999996 | 2 |
| `(int) sqrt(4.0)` | **1** | 2 |
| `sqrt(2.0)` | 1.414213562373095 | 1.4142135623730951 |
| `pow(2.0, 10.0)` | 1024.0000000000007 | 1024 |
| `pow(3.0, 3.0)` | 27.00000000000001 | 27 |
| `pow(-2.0, 3.0)` | **0** | -8 |

`sqrt` of 9 and 144, and `pow(10.0, 2.0)`, were right. A negative number to a whole
power gave 0 in the one case tried; `C_POW` begins by comparing its first argument
with 0. From the disassembly of `C_SQRT`, `sqrt` finds the root of the fraction and,
for an odd exponent, multiplies it by a constant, so the result is rounded twice.

### Out of range

| Call | Result | |
|---|---|---|
| `log(0.0)` | 0 | not a large negative number |
| `sqrt(-1.0)` | 0 | |
| `exp(800.0)` | 1.7976931348623155e+308 | one below the largest double |
| `sin(1e15)` | 1.7976931348623155e+308 | about 0.858 is right |

Whether these set `errno` wasn't checked. `sin` was good up to 10,000, the largest
argument tried apart from 1e15.

### Accuracy of the rest

The largest error in 40 to 80 random arguments each, against 200-bit arithmetic, in
units in the last place; a result rounded perfectly is out by at most 0.5. These were
measured from programs built with PCC, calling the same functions in `c-lib`.

| | Largest error | | Largest error |
|---|---|---|---|
| `sin` | 1.2 | `sinh` | 1.4 |
| `cos` | 1.1 | `cosh` | 1.5 |
| `tan` | 1.6 | `tanh` | 0.8 |
| `asin` | 1.6 | `exp` | 1.3 |
| `acos` | 1.6 | `log` | 1.4 |
| `atan` | 1.1 | `log10` | 0.7 |
| `atan2` | 2.8 | `sqrt` | 1.3 |
| **`pow`** | **12.3** | | |

`fabs(-2.5)` was right.

**Way round:** none has been tried with Acorn's library. PCC's library is getting
its own versions of all of these.
([issue 36](https://github.com/rob-smallshire/acorn-32016-notes/issues/36))

## `malloc`, `free` and `realloc`

Found by the PCC port, in `c-lib`: "measured" means on Panos 1.40 in Beebium, with 1
MB, and "read" means from a disassembly of the library. (panos-pcc.)

- **`free(NULL)` damages the heap, and the next `malloc` hangs.** ANSI C later made
  `free(NULL)` do nothing, and ported programs count on it. Here `free` takes 8 from
  the address without a check, and links the "block" at -8 into its list of free
  blocks (read, `C_ALLOC`). Measured:

  ```c
  a = malloc(8); printf("a %x\n", a);
  free((char *)0); printf("freed\n");
  p = malloc(8);          /* never returns */
  ```

  It prints `a 39790` and `freed`, and then hangs. Without the `free` the program
  goes on normally.
- **`realloc(NULL, n)` does the same**, as `realloc` always calls `malloc` for the
  new block, copies, and passes the old address to `free` (read; not run by itself).
  It also copies as many bytes as the *new* size, so a block that grows is read
  past its end (read).
- **Blocks of 8192 bytes waste a third of memory.** `malloc` adds a header of 8
  bytes, and gets memory from Panos in multiples of 4096 bytes (read, `C_MORECORE`).
  So a request for 8192 bytes takes 12,288 from Panos, and the 4,088 left over serve
  only smaller requests. Measured, calling `malloc` until it failed:

  | Size | Blocks | Total |
  |---|---|---|
  | 8192 | 64 | 524,288 bytes |
  | 8176 | 96 | 784,896 bytes |

**Way round:** test for `NULL` before calling `free` or `realloc`. For a ported
program, wrappers in a header do it everywhere:

```c
#define free(p) my_free(p)
#define realloc(p, n) my_realloc(p, n)
```

where `my_realloc` calls `malloc` for a `NULL` pointer. Make large chunks at least 8
bytes less than a multiple of 4096, such as 8184 or 4088.

**`malloc` can leave Panos with no memory.** `C_MORECORE`, through which `malloc`
gets memory from Panos, goes on until Panos's `Allocate` fails, and `free` never
gives anything back to Panos. After calling `malloc` until it returned `NULL`, first
with large blocks and then with small ones, a program could not allocate 16 KB from
Panos, even after freeing all its small blocks. Panos then has nothing for itself:
opening a file in `store:`, for one, takes 16 KB
([../../panos/file-faults.md](../../panos/file-faults.md#the-device-store)), and with its
heap full Panos can write over memory
([../../panos/library-faults.md](../../panos/library-faults.md#with-the-heap-full-strings-are-written-over-the-start-of-memory)),
though that hasn't been seen to follow from `malloc`.

**Way round:** a module of the program's own named `C_MORECORE` takes the place of
the library's. It can check that `Allocate` still gives a reserve, give that back
with `Deallocate`, and otherwise return 0, so that `malloc` returns `NULL`. This
worked, at the cost of the reserve. (panos-pcc.)
([issue 32](https://github.com/rob-smallshire/acorn-32016-notes/issues/32))
([issue 30](https://github.com/rob-smallshire/acorn-32016-notes/issues/30))

## `calloc` and the string functions are slow

**`calloc` clears memory at about 12 µs a byte**, some 74 cycles: 98 ms for 8,000
bytes, so 1.2 s for 100 KB. `malloc` followed by an unrolled loop of double-word
stores took 12 ms for the same 8,000 bytes, quicker than any of the 32016's string
instructions.

`strlen`, `strcpy` and `strcmp` aren't as bad, but a loop around the 32016's string
instructions was two to four times as fast for all but the shortest strings. Times in
µs for one call, with the loop around it:

| Length | `strlen` | `SKPSB` until zero | `strcpy` | `MOVSB` until zero | `strcmp`, equal | `CMPSB` until zero |
|---|---|---|---|---|---|---|
| 0 | 60 | 80 | 80 | 100 | 60 | 100 |
| 7 | 160 | 120 | 220 | 120 | 280 | 140 |
| 16 | 260 | 160 | 460 | 180 | 560 | 220 |
| 64 | 900 | 420 | 1560 | 420 | 2000 | 540 |

Measured on Panos 1.40 in Beebium 0.30.0, a B+ with the 6 MHz 32016 and 1 MB, calling
`c-lib` from C compiled by PCC. The clock counts hundredths of a second, so each figure
is the mean of 500 calls, or 1,000 for `calloc`. Not timed on a real machine, and the
code of `c-lib` hasn't been read. (panos-pcc.)

**Way round:** use `malloc` and clear the memory with a loop of double words, as
timed above. PCC's library is to have its own `calloc`, `strlen`, `strcpy` and
`strcmp` from version 0.9.2.
([issue 46](https://github.com/rob-smallshire/acorn-32016-notes/issues/46))
