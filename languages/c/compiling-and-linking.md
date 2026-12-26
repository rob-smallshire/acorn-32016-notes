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
- The options `-aof`, `-error` and `-help` do not do what the manual says
  ([manual-errata.md](manual-errata.md)).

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
