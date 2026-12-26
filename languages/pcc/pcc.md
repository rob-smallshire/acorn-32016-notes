# PCC for Panos

[PCC for Panos](https://github.com/rob-smallshire/panos-pcc-ns32k) is the Portable
C Compiler, retargeted to the 32016 and Panos. **It is a different compiler from
Acorn's C, cc 1.6**, and takes ANSI C. Version 0.3.0 is
[released](https://github.com/rob-smallshire/panos-pcc-ns32k/releases/latest). It
comes in two forms:

- **`pcc`**, which runs on Panos in 1 MB. It comes on a pair of DFS floppies, an
  ADFS floppy of 640 KB, or as a zip for an Econet file server.
- **`panos-pcc`**, a cross-compiler for macOS and Linux. It makes Acorn objects, and
  linking them still needs Acorn's `link` on Panos.

It uses the assembler panasm, and Acorn's linker and its C and Pascal libraries,
with a library of its own, `PanosLib:pcc`. It has been tried only in Beebium, not on
a real machine. (panos-pcc.)

## How it differs from Acorn C

| | Acorn C | PCC for Panos |
|---|---|---|
| The command | `cc` ("cc version 1.6") | `pcc` on Panos, `panos-pcc` elsewhere |
| The language | Kernighan and Ritchie's first edition, with Acorn's quirks | ANSI C, with prototypes |
| Declaring a Panos procedure | `extern int LoadFile() asm;` | `#include <panos.h>`, or a prototype with `__attribute__((stdcall))`; not `asm` |
| Linking | `link prog c,pas` | `link prog,PanosLib:pcc.* c,pas` |
| Linking, when it calls Panos | the same | `link prog,PanosLib:pcc.* panos,c,pas` |

The two compilers call C functions in the same way, so objects from both can be
linked into one program
([../c/calling-convention.md](../c/calling-convention.md)). (panos-pcc.)

## Which of these notes apply to it

- **The faults of cc 1.6's code**, in
  [../c/compiler-faults.md](../c/compiler-faults.md), are about Acorn's compiler.
  They say nothing about PCC, and a PCC program needn't be rewritten to avoid them.
- **Acorn's C library** is linked into PCC's programs too, so its faults in
  [../c/language-and-library.md](../c/language-and-library.md) can still matter.
  The exceptions are the streams, `free`, `realloc` and the start of a program,
  module `C_INIT`, which PCC's library replaces. So a PCC program is free of the
  fault of `free(NULL)`, and of the zero written into Panos when a C program is run
  from a command file with `.key`
  ([../../panos/commands.md](../../panos/commands.md#with-key-the-c-library-writes-a-zero-into-panos-before-main)).
  (panos-pcc.)
- **Acorn's linker** is the same for both, so what
  [../c/compiling-and-linking.md](../c/compiling-and-linking.md) says about `link`
  applies: it ignores case, and an object that says case matters can hide a Panos
  name.
- **Panos's own faults**, in [../../panos/](../../panos/), apply to both.

## Calling Panos

Include `panos.h`, which declares Panos's procedures, as the
[*Panos Programmer's Reference Manual*](https://chrisacorns.computinghistory.org.uk/docs/Acorn/Sci/AcornScientific_PRM.pdf)
describes them, and link with `panos` before `c` and `pas`:

```c
#include <panos.h>

if (GetGlobalString(value, sizeof value, &length, name, strlen(name)) < 0)
    return 1;
```

```
link version,PanosLib:pcc.* panos,c,pas
```

The linker warns that `Panos-lib` "has been specified more than once", which is
harmless.

- [`panos.h`](https://github.com/rob-smallshire/panos-pcc-ns32k/blob/master/lib/include/panos.h)
  has prototypes for the 131 procedures of the manual, without the X versions. They
  are made from
  [`panos-api.txt`](https://github.com/rob-smallshire/panos-pcc-ns32k/blob/master/lib/panos/panos-api.txt),
  which is close to the manual's own notation and has the X versions too. The
  project's `tools/make-panos-h.py` prints the prototype of any of them.
- The arguments of all 265 were compared with Panos 1.40's own table, and agree.
  About 45 have been called on Panos.
- **`panos.h` is newer than release 0.3.0**, whose downloads don't have it. It is
  in the project's source on GitHub.
- Without the header, declare a procedure with `__attribute__((stdcall))` on its
  prototype, not with `asm`:

  ```c
  int SaveFile(const char *name, size_t length, size_t size, const char *data) __attribute__((stdcall));
  ```

- **Call them by name, not through a pointer.** PCC can't yet define a function of
  its own in that way, so a program can't give Panos a procedure that Panos calls
  with arguments, such as for `Expand`, `PhysicalDirRead` or an event handler.

The project's [Calling Panos](https://github.com/rob-smallshire/panos-pcc-ns32k#calling-panos)
has a whole example and the rules for results, strings and records. (panos-pcc.)

[../../panos/calling-panos-from-c.md](../../panos/calling-panos-from-c.md) has the
procedures found useful, with Acorn C's declarations.
