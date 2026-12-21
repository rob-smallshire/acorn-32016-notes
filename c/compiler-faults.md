# Faults in Acorn's C compiler, cc 1.6

The compiler is Acorn's "cc version 1.6" for Panos, which takes the C of
Kernighan and Ritchie's first edition. Its manual is the *32000 C Reference
Manual*, Issue 1, July 1985 ([manual-errata.md](manual-errata.md)).

The first two sections are faults that compile without a word and then give
wrong answers. They are the dangerous ones: only a comparison with the same
program built on another machine finds them. The rest stop the compiler.

## An `unsigned short` is taken as signed in arguments, switches, conditions and returns

```c
unsigned short us;
us = 0xFF00;
show(us);                       /* receives -256, not 65280 */
switch (us) { case 0xFF00: }    /* never taken */
if (us == 0xFF00) ...           /* false */
if (us > 0) ...                 /* false */
show(us == 0xFF00);             /* 1: right, as a value */
```

The compiler widens the value with `MOVXWD`, which extends the sign, where it
should use `MOVZWD` (*Beebium*, from the generated code). Only values of `0x8000`
and above are affected. It happens:

- where the value is passed as an argument, to a parameter that is not itself an
  `unsigned short` (an `unsigned char` argument is passed correctly);
- in a `switch`;
- in a comparison that is the condition of `if`, `while` or `for`, or an operand
  of `&&` or `||` within one (CambZ). The same comparison used as a value, as in
  `x = (us == 0xFF00)` or in `?:`, is right, which is why a probe that printed
  its comparisons missed it;
- in a `return` from a function returning `int` (*Beebium*). A function declared
  to return `unsigned short` is safe where its callers see the declaration.

Two `unsigned short` variables compared with each other agree, as both are
extended alike, and so does one compared with a plain constant below `0x8000`.
But a constant cast to `unsigned short` does not: with `us = 0xFFFF`,
`if (us != (unsigned short)0xFFFF)` is true, as the constant is folded to 65535
and the variable extended to -1 (CambZ).

Assignment, arithmetic, `>>`, `&`, `if (us)`, `!us` and array indexing are right.

**Cast it to `int`**, which cures every case: `show((int)us)`,
`switch ((int)us)`, `if ((int)us > 0)`, `return((int)us)`. Arguments to `printf`
need it too.

Examples: Cambridge Chess stores a kingside castle as the move `0xFF00`, and
`while (prvar[ply] > 0)` stopped its line of play at a castle until it had the
cast. CambZ's page table, whose end is marked `0xFFFF`, broke at once with
"Internal Error #21".

## A narrowing cast does nothing

No cast to a narrower type truncates or sign-extends anything, whether its
result is used as a condition or as a value (CambZ):

```c
unsigned short g = 256, us = 0xFFFF;
int r = 0x1234, i = 0x11234;

(unsigned char)g             /* 256, not 0 */
(unsigned char)r + 1         /* 0x1235, not 0x35 */
(unsigned short)i            /* 70196, not 0x1234 */
if ((unsigned char)g == 0)   /* false */
(int)(short)us               /* 65535, not -1 */
(short)us / 2                /* 32767, not 0 */
```

Only storing the value into a `char` or `short` variable narrows it. A probe:
[`probes/cambz/narrow.c`](../probes/cambz/narrow.c).

Mask instead: `(unsigned char)(e & 0xFF)` and `(unsigned short)(e & 0xFFFF)`,
and for a signed 16-bit value `(((int)e & 0xFFFF) ^ 0x8000) - 0x8000`. Or assign
to a variable of the narrow type first. Look out for `(unsigned char)(x >> 8)`,
and for `(short)(a + b)` relied on to wrap at 16 bits. The Z-machine does all
its 16-bit arithmetic as `(word)(...)`, so CambZ needed every one masked.

## Finding these in a program

The CambZ project wrote two tools, now in [`../tools/`](../tools/), that read
clang's syntax tree of the host build, compiled with `-std=gnu89 -funsigned-char`:

- `audit-acorn-c.py` lists every place cc 1.6 may compile differently: the
  `unsigned short` faults, narrowing casts, the pass 2 faults below, and right
  shifts that may be of negative numbers;
- `fix-acorn-c.py` rewrites the source with the casts and masks above, changing
  nothing on the host. With `--dry-run` it lists them.

Run on Cambridge Chess before its fix, `fix-acorn-c.py --dry-run` found exactly
the two faulty comparisons.

## A cast in an array's dimension or a case label makes the compiler hang

```c
unsigned short a[8+1];                        /* compiles */
unsigned short b[((unsigned char)0x08)+1];    /* never finishes */
int c[(int)8];                                /* nor this */
case ((unsigned char)1):                      /* nor this */
```

Any cast in a dimension or a case label does it. Pass 1 of the compiler follows
a null pointer in the expression tree and recurses with no end and no check on
its stack (*Beebium*, in the debugger), so a real machine should hang the same
way. The compiler runs on with no output until ESCAPE stops it.

Give array sizes and case labels plain constants. A program whose constants are
written as `((word)0x0400)` needs a twin of each without the cast, as CambZ's
`MAX_PARAMS_N` is of `MAX_PARAMS`, for its dimensions and labels. (CambZ.)

## Constructs that make pass 2 fail

These give "LLBE fails -- program failure in module pass2/..., please submit a
CSR", or "Heap failure -- Cannot extend heap". All were found by the CambZ
project:

| Construct | Message | Instead |
|---|---|---|
| the value of `n++` or `n--` on an `unsigned short`: `c = n--`, `while (n--)`, `if (n--)`, `a[i]++` as an operand | `pass2/Amap` | `while (n != 0) { --n; ... }`. `--n`, and `n--` as a statement of its own, are right, as is `n++` on a `short`, an `unsigned char` or through a pointer |
| a constant `/` or `%` with an unsigned side: `((unsigned short)6)/3`, `((unsigned)6)%3`, `6/((unsigned short)3)` | `pass2/C-op` | a plain constant. `*`, `-`, shifts and the same division at run time are right |
| a call straight through an array of function pointers: `(*t[i])()`, even `(*t[1])()` | `pass2/Not in use`, `pass2/Register not claimed`, or heap failure | `{ proc_ptr f = t[i]; (*f)(x); }`. A call through a pointer variable, a global or a structure member is right |
| a static initialiser that is a constant expression using `!` or `==`, followed by another initialised variable | `pass2/Adump/3` for `!`, `pass2/Adump/2` for `==`; `pass2/Stack` in a larger file | a plain constant |

The initialiser fault in detail:

```c
char a = 1; int b = 80;           /* compiles */
char c = (!0); int d = 80;        /* pass2/Adump/3 */
char e = (1==1); int f = 80;      /* pass2/Adump/2 */
int g = (!0); int h = 80;         /* fails too */
char i = (!0);                    /* compiles, if it is the last initialised */
```

So the 1980s favourite `#define TRUE (!FALSE)` breaks initialisers: define
`TRUE` as `1`.

## "program failure in module pass 1 ... please submit a CSR"

This is not a complaint about the program. The event numbers tell its two
causes apart (*Beebium*):

- **`event 0 1 0`: out of memory.** Split the source. On a machine with 1 MB,
  Cambridge Chess compiled up to about 47 KB of source in one file and failed at
  51 KB; with 512 KB the limit was below 27 KB. A 64 KB file of comments
  compiles, so it is the program that counts and not the size of the file: more
  than 20 bytes of memory for each byte of source. Keep modules to about 20 KB.
- **`event 1 8-...`: the disc is full**, or rather the compiler's temporary
  file could not grow because another file lies just after it on a DFS floppy.
  Compile on a hard disc or a file server ([../panos/files.md](../panos/files.md)).

When a module small enough still fails, Cambridge Chess's
[`tools/bisect-cc.py`](https://github.com/rob-smallshire/cambridge-chess/blob/master/tools/bisect-cc.py)
compiles the declarations with each function in turn, on a running machine, to
find the one at fault.

## "declaration syntax fault" for a variable with a type's name

```c
/* header is a typedef */
f()
{
    unsigned char header[4];     /* declaration syntax fault */
}
```

A variable in a block may not have the name of a `typedef`, and the variable's
uses then fail as well. Standard C lets the variable hide the type, so clang does
not object. Rename the variable. (CambZ.)

## The preprocessor expands `#define` lines that `#ifndef` skips

```c
#define GET_CH panos_get_ch
...
#ifndef GET_CH
#define GET_CH getchar      /* skipped, but expanded all the same */
#endif
```

cpp expands the macros in a `#define` line even inside a skipped region, so the
skipped line became `#define panos_get_ch getchar`. As `getchar` is a
function-like macro in `stdio.h`, used there without its arguments, the compile
stopped with "number of macro actual parameters does not agree with definition".

A `#define` that may be skipped must not name a function-like macro without its
arguments. CambZ made the default a function, `default_get_ch`, to name instead.
(CambZ.)

## After one failure, others

After any of the failures above, or a hang stopped with ESCAPE, later compiles on
the same machine may fail strangely: "internal error", "Heap failure -- Cannot
extend heap", or a hang, though the same file compiles on a fresh machine. Test
each suspect on a fresh machine.

The cause is not known. Panos may not take back the memory of a program that
failed, or the compiler may leave something behind. A test to tell them apart,
not yet run: make one compile fail, then look for files left on the disc, run a
large program other than the compiler, and compile a file known to be good. If
the other program runs out of heap too, it is Panos; if only the compiler goes
wrong, it is the compiler. (CambZ.)
