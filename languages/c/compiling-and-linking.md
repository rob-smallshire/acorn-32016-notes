# Compiling and linking C on Panos

**The commands here are Acorn C's, `cc`.** The linker, `link`, is Acorn's, and
[PCC for Panos](../pcc/pcc.md) uses it too, so what is said about linking applies to
both.

## The commands

```
-> cc chess                      compiles chess-c to chess-aof
-> link chess,moves,think c,pas  links the objects into chess-rif
-> chess                         runs chess-rif
```

- `link` takes the objects, then the libraries. **A C program needs both `c`
  and `pas`** (*Beebium*).
- **The program is named after the first module** in the `link` command. CambZ
  renamed ITF's `infocom.c`, which has `main`, to `cambz.c` to get `cambz-rif`.
- The prompt comes back after a failure as after a success. Look at
  `show var cli$resultcode`: `16_0` is success, `16_8FFFFE00` a failed compile,
  `16_8FFFFFC0` a failed link. A command file stops at the first failure by
  itself.
- The compiler's errors look like this:

  ```
  "dfs::0.chess-c", line 12:
  <the line>
  <a caret under the fault>
  <the message>
  1 error detected
  ```

- `-nodiags` made Cambridge Chess 2 KB smaller and no faster.
- `cc`'s options `-aof`, `-error` and `-help` do not do what the manual says
  ([manual-errata.md](manual-errata.md)). `link`'s are below.

## The linker's options

The linker on the Panos 1.40 disc calls itself "Acorn 32000 Linker V1.12/02".
`link -help` prints its options:

```
  -HELP                          : print this text
  -IDentify                      : show Linker version information
  -Via        paramfile  (-lnk)  : file of object file names
  [-Object]   file-list  (-aof)  : file(s) to be linked normally
  -Force      file-list  (-aof)  : file(s) to be force-loaded
  [-Library]  file-list  (-lib)  : library file(s)
  -[SHORT]Map [filename  (-map)] : produce [symbols only] link map
  -Biglink                       : maximise linker workspace
  -Absolute                      : select absolute image mode
  -BASE       address            : set absolute image base (default 16_200)
  -Image      filename   (-rif)  : specify name of image explicitly
  -ERRor      errorstream        : redirect error messages
  -[NO]LIBList                   : scan Link$Lib_list for libraries
  -[NO]TRANslib                  : translate library names if needed
```

Of these, `-biglink` and `-map` have been tried; the others haven't.

**A large program needs `-biglink`.** MicroPython's core, one object and a library of
137 objects (303,383 bytes), failed to link without it:

```
link micropy mpy,PanosLib:pcc,c,pas
** Linker fails: insufficient memory available (use of -BIGLINK option may help)
```

`cli$resultcode` was then `16_8FFFFFC0`. With `-biglink` the same files linked. The
limit is near that size: an earlier build, with 308,311 bytes of library, linked
without it, and so did a smaller configuration of about 268 KB.

**`-map` writes a link map**, `micropy-map` beside `micropy-rif`, 2,460 lines for that
program. It has the areas, each module with the program that made it, its MOD number,
its link, program and static bases and its areas, and then a line for each symbol:

```
"mp_execute_bytecode"   code  pure           00031CC0  "vm"
```

The offsets are within the image's sections, so finding a function in memory also
needs the address where Panos loaded the image.

**Two modules with the same name in one library stop the link:**

```
* Fatal error: file "mpy-lib" contains duplicated module "modos"
+++ Error -64
```

Two of MicroPython's sources had the same leaf name in different directories
(`extmod/modos.c` and the port's own `modos.c`), and so gave the same module name.
**Way round:** give every source file a leaf name of its own. Renaming one of them
fixed it.

Measured on Panos 1.40 in Beebium 0.30.0, with objects from PCC; not on a real
machine. (panos-micropython.)
([issue 37](https://github.com/rob-smallshire/acorn-32016-notes/issues/37))

## Where to compile

**Compile on a hard disc or a file server, never on a floppy.** The compiler
writes a temporary file, which on a DFS floppy cannot grow past the file stored
after it: "program failure in module pass 1 ... event 1 8". Copy the source to
the hard disc first, as Cambridge Chess's `install` command file does.

Compiling works with the source on an Econet file server and no local drives at
all. Cambridge Chess's build took 17 minutes that way, against under 10 from a
hard disc, with both machines emulated at real speed. Panos makes the
directories it needs there, such as `_aof` and `_tmp`.

## Where headers are found

**`#include "file.h"` is looked for in the current directory**, not beside the
source. `cc dfs::0.x`, run from elsewhere, does not find `dfs::0.h.defs`. Any of
these works:

- `set dir dfs::0`, then `cc x`;
- `set var C$include "A0:$.PanosLib,dfs::0"`;
- `#include "dfs::0.h.defs"`.

Simplest is to build in the directory that holds the source.

## Modules

- **Keep each module to about 20 KB** of source: the compiler runs out of memory
  on large files ([compiler-faults.md](compiler-faults.md)). Put everything shared
  in one header, declared `extern`, and define the variables in one module.
- **The library has modules named `File` and `IO`.** CambZ's `file.c` and
  `io.c` displaced them, and the link failed with "no definition found for code
  symbol FindInput" and the like. Name modules distinctively: CambZ's are
  `czfile.c` and `czio.c`.
- **A module with only data cannot refer to other modules**: "Fatal error: unused
  link table entries in module globals". A table of pointers to other modules'
  functions needs one function in its module, which can do nothing. (CambZ.)
- On a DFS floppy a module's name has at most seven characters
  ([../../filing-systems/dfs.md](../../filing-systems/dfs.md)).

## Names

**The linker ignores case, and Panos's library defines many names.** A function or
global of the program's with the same name as one of Panos's, in any case, gives
"makes unqualified reference to symbol Stop which is multiply defined". Those met
so far:

| Program's name | Panos's |
|---|---|
| `expand` | `Expand` |
| `stop` | `Stop` |
| `name` | `Name` |
| `filename` | `FileName` |
| `allocate`, `deallocate` | `Allocate`, `Deallocate` |
| `call` | `Call` |
| `osbyte` | `OSByte` |

Rename the program's. CambZ does it with `#define stop cz_stop` and the like in
its shared header, which leaves the source as it was.

### A name defined twice goes unreported if only its two modules use it

The linker reports a name "multiply defined" only if a **third** module uses it. If
two modules of a program both define a procedure `twice`, and only they call it, the
program links without a message, and `CLI$ResultCode` is 0. Each module's calls go to
its own `twice`: module 1's link table has the descriptor of module 1's procedure.
The map's list of symbols has `twice` once, as module `"b"`'s, though `"a"` has
another that is in use.

Likewise, a C program with its own `puts`, which also needs the library's module with
`puts` for `printf`, links without a message as long as only the module with the new
`puts` calls it. As soon as another module of the program does, it is refused.

So two C functions given the same name by mistake can go unnoticed, and a link map
isn't proof that a name is defined only once. Measured with `link` 1.12 on Panos 1.40
in Beebium. (panos-pcc.)

**Way round:** none has been tried.
([issue 42](https://github.com/rob-smallshire/acorn-32016-notes/issues/42))

### An object that says case matters can hide a Panos name

The header of an object has a flag saying that case matters in its names: bit 1 of
the flags, the sixth byte of a packed object. cc 1.6 doesn't set it, and nor do
Acorn's libraries, so this concerns only objects from other compilers and
assemblers. If a module with the flag set imports Panos's `Allocate`, then
`link prog c,pas` fails:

```
* Error: no definition found for code symbol "ALLOCATE", referenced from
         module "LL_HEAP" in file "adfs::0.$.PanosLib.pas-lib"
```

Every C program needs `pas-lib`, whose module `LL_HEAP` calls `ALLOCATE`. With the
flag cleared in that one object, and nothing else changed, the program linked and
ran. Importing the name as `ALLOCATE` with the flag set didn't help: then neither
spelling was found. The linker seems to keep the first spelling it meets, with that
module's flag, and to compare later ones with it exactly; its code hasn't been read.

**Way round:** name Panos's library before `pas` in the link command:

```
link prog panos,c,pas
```

With the flag set in an object that imports `FindInput`, `Allocate` and
`SetFileOffset`, `link prog c,pas` failed for `FINDINPUT`, `ALLOCATE` and
`SETFILEOFFSET`, referenced from `LL_IOLIB` and `LL_HEAP` in `pas-lib`. With
`panos,c,pas` or `c,panos,pas` it linked, and with `panos,c,pas` the program ran and
worked. `c,pas,panos` still fails, so `panos` must come before `pas`. The objects
need no change. The linker warns that `Panos-lib` "has been specified more than
once", which is harmless. Measured on Panos 1.40 in Beebium 0.30.0.

The other way round is to clear the flag in any object that imports a Panos
procedure which Acorn's libraries spell differently. (panos-pcc.)
([issue 32](https://github.com/rob-smallshire/acorn-32016-notes/issues/32))
