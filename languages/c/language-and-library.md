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
